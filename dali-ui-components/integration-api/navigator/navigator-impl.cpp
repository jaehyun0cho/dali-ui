/*
 * Copyright (c) 2026 Samsung Electronics Co., Ltd.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *
 */

// CLASS HEADER
#include <dali-ui-components/integration-api/navigator/navigator-impl.h>
#include <dali-ui-components/internal/dialog/dialog-presentation-session.h>

// EXTERNAL INCLUDES
#include <dali-ui-foundation/extension-api/focus-manager.h>
#include <dali-ui-foundation/extension-api/view.h>
#include <dali-ui-foundation/integration-api/view-integ.h>
#include <dali-ui-foundation/public-api/configuration/ui-config.h>
#include <dali-ui-foundation/public-api/focus-manager/focus-manager.h>
#include <dali-ui-foundation/public-api/layouts/absolute-layout-manager.h>
#include <dali-ui-foundation/public-api/layouts/layout-types.h>
#include <dali-ui-foundation/public-api/views/text-controls/input-editor.h>
#include <dali-ui-foundation/public-api/views/text-controls/input-field.h>
#include <dali/devel-api/actors/actor-devel.h>
#include <dali/devel-api/object/type-registry-helper.h>
#include <dali/devel-api/object/type-registry.h>
#include <dali/integration-api/adaptor-framework/adaptor.h>
#include <dali/integration-api/debug.h>
#include <dali/integration-api/scene.h>
#include <dali/public-api/actors/actor.h>
#include <dali/public-api/actors/layer.h>
#include <dali/public-api/adaptor-framework/key.h>
#include <dali/public-api/adaptor-framework/window.h>
#include <dali/public-api/common/unique-ptr.h>
#include <dali/public-api/object/property.h>
#include <algorithm>

// INTERNAL INCLUDES
#include <dali-ui-components/integration-api/dialog/dialog-container-impl.h>

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace Integration
{
using Internal::DialogPresentationSession;
using Internal::NavigatorModalBridge;
namespace
{
constexpr float TRANSITION_DURATION = 0.25f; // seconds

// How many transitions that callbacks start, each in the finish of the one before, an operation finishes before it
// goes on.
constexpr uint32_t MAX_SETTLED_TRANSITIONS = 16u;

NavigationTransitionSpec::AnimatorSignalType& SelectAnimatorSignal(NavigationTransitionSpec& spec, bool byPop, bool isIncoming)
{
  if(isIncoming)
  {
    return byPop ? spec.PopEnterSignal() : spec.EnterSignal();
  }
  return byPop ? spec.PopExitSignal() : spec.ExitSignal();
}

NavigationTransitionSpec::SnapSignalType& SelectSnapSignal(NavigationTransitionSpec& spec, bool isIncoming)
{
  return isIncoming ? spec.SnapIncomingSignal() : spec.SnapOutgoingSignal();
}

// Navigation is refused while a scope with refuse set exists. A scope ends with the value from before it, so one
// inside another leaves the outer one in force.
class ScopedTransitionCallback
{
public:
  explicit ScopedTransitionCallback(bool& active, bool refuse = true)
  : mActive(active),
    mPrevious(active)
  {
    if(refuse) mActive = true;
  }

  ~ScopedTransitionCallback()
  {
    mActive = mPrevious;
  }

private:
  bool& mActive;
  bool  mPrevious;
};

// The Window in which a Navigator is giving the focus or the keys back to a View at this moment, or null. The View and the
// listeners of FocusManager are told meanwhile, see TakesFocusGivenBack(). An operation that they start ends it.
thread_local const Dali::Window* gGivingBackIn = nullptr;

class ScopedGivingBack
{
public:
  explicit ScopedGivingBack(const Dali::Window& window)
  : mPrevious(gGivingBackIn)
  {
    gGivingBackIn = &window;
  }

  ~ScopedGivingBack()
  {
    gGivingBackIn = mPrevious;
  }

private:
  const Dali::Window* mPrevious;
};

// The Navigator that is the key-input target for one key only, to pass it on, see PassKeyOn(), if any.
Dali::WeakHandle<Ui::Navigator>& PassingNavigator()
{
  thread_local Dali::WeakHandle<Ui::Navigator> instance;
  return instance;
}

using FocusMove    = Internal::NavigatorFocusMove;
using FocusPlace   = Internal::NavigatorFocusPlace;
using OutsideFocus = Internal::NavigatorModalData::OutsideFocus;
using Override     = Internal::NavigatorModalData::Override;
using HeldShowing  = Internal::NavigatorModalData::HeldShowing;

// The properties that keep an item, and the Views inside it, from taking focus.
constexpr Dali::Property::Index INERT_PROPERTIES[] = {Dali::Actor::Property::ALLOW_DESCENDANT_FOCUS, Dali::Actor::Property::FOCUSABLE};

// True if view is item or one of its descendants.
bool IsWithin(Dali::Actor view, Dali::Actor item)
{
  while(view && view != item)
  {
    view = view.GetParent();
  }
  return static_cast<bool>(view);
}

// True if actor is in a Window, and neither hidden itself nor inside a hidden View. A Window that is minimized hides its
// Scene, but the user comes back to the same Views, so that does not count.
bool IsShown(Dali::Actor actor)
{
  return actor && actor.IsConnectedToScene() && actor.IsEffectivelyVisible();
}

// The Navigators that took the keys away from a View, inside them or behind their Dialog, the last one at the end, until a View
// of their Window has them again. Meanwhile the keys go on from there, see PassKeyOn().
std::vector<Dali::WeakHandle<Ui::Navigator>>& KeyTakers()
{
  thread_local std::vector<Dali::WeakHandle<Ui::Navigator>> instance;
  return instance;
}

// Notes that navigator has taken the keys away from a View.
void NoteKeyTaker(Ui::Navigator navigator)
{
  auto& takers = KeyTakers();
  takers.erase(std::remove_if(takers.begin(), takers.end(), [&navigator](const auto& taker)
  { return !taker.GetHandle() || taker.GetHandle() == navigator; }),
               takers.end());
  takers.push_back(navigator);
}

// A View in window has the keys again: no Navigator there counts any more, nor one that is hidden meanwhile.
void ForgetKeyTakers(const Dali::Window& window)
{
  auto& takers = KeyTakers();
  takers.erase(std::remove_if(takers.begin(), takers.end(), [&window](const auto& taker)
  { return !taker.GetHandle() || Dali::Window::Get(taker.GetHandle()) == window; }),
               takers.end());
}

// The Navigator in window that took the keys away last. One that is shown inside its current view comes before it.
Ui::Navigator FindKeyTaker(const Dali::Window& window)
{
  Ui::Navigator last;
  for(auto& taker : KeyTakers())
  {
    Ui::Navigator navigator = taker.GetHandle();
    if(IsShown(navigator) && Dali::Window::Get(navigator) == window && !IsWithin(last, navigator.GetCurrentView())) last = navigator;
  }
  return last;
}

// A touch in progress gives no View inside item the focus any more, and with it the keys.
void CancelTouchFocus(Ui::Navigator navigator, Ui::View item)
{
  if(Dali::Ui::Extension::FocusManager::CancelTouchFocus(item)) NoteKeyTaker(navigator);
}

// True if view is shown inside item, in the view that is current in each Navigator between them. One that has gone on to
// another view can still show the old one, until its transition finishes.
bool IsCurrentWithin(Dali::Actor view, Dali::Actor item)
{
  if(!IsShown(view)) return false;
  while(view && view != item)
  {
    Dali::Actor   parent    = view.GetParent();
    Ui::Navigator navigator = Ui::Navigator::DownCast(parent);
    if(navigator && navigator.GetCurrentView() != view) return false;
    view = parent;
  }
  return static_cast<bool>(view);
}

// The keyboard focus of the Window that holds actor; empty off-scene. A Window in the background has none: the View
// that had it when the Window went there counts, until Navigator has moved the focus on or that View leaves the Window.
Ui::View GetWindowFocus(const Internal::NavigatorModalData& data, Dali::Actor actor)
{
  Dali::Window window  = Dali::Window::Get(actor);
  auto         manager = window ? Ui::FocusManager::Get() : Ui::FocusManager();
  if(!manager) return Ui::View();
  Ui::View focused = manager.GetCurrentFocusView(window);
  if(focused || window.IsFocused()) return focused;
  Ui::View lost = data.lostFocus.GetHandle();
  return lost && lost.IsConnectedToScene() ? lost : Ui::View();
}

bool IsIndicated(Ui::View view)
{
  return view && view.GetState().Contains(Ui::ViewState::FOCUS_INDICATED);
}

// Notes whether the user works with keys, or touches the screen.
void LearnUser(Internal::NavigatorModalData& data, bool keyUser)
{
  data.keyUser        = keyUser;
  data.keyUndelivered = false;
}

// A key tells of a user who works with keys as soon as it comes, because its handler can start an operation. If the key
// was never delivered, as an application or the transition of another Navigator took it, that ends.
void ForgetUndeliveredKey(Internal::NavigatorModalData& data)
{
  if(data.keyUndelivered) LearnUser(data, false);
}

// view, and the Navigators around it.
FocusPlace PlaceOf(Ui::View view)
{
  FocusPlace place;
  place.view = view;
  for(Dali::Actor actor = view; actor; actor = actor.GetParent())
  {
    Ui::Navigator navigator = Ui::Navigator::DownCast(actor);
    if(navigator && navigator != view) place.navigators.push_back(navigator);
  }
  return place;
}

// The Navigator whose current view is shown where the View of place was: the innermost one that is still in the Window, or
// the outermost one around it that shows another view by now, inside item if there is one. Empty if none is left.
Ui::Navigator FindShownNavigator(const FocusPlace& place, Dali::Actor item)
{
  Ui::Navigator shown;
  for(auto& navigator : place.navigators)
  {
    shown = navigator.GetHandle();
    if(IsShown(shown)) break;
    shown.Reset();
  }
  for(Dali::Actor actor = shown; actor && actor != item; actor = actor.GetParent())
  {
    Ui::Navigator around = Ui::Navigator::DownCast(actor.GetParent());
    if(around && around.GetCurrentView() != actor) shown = around;
  }
  return shown;
}

// True if somebody is to have the focus again: the View, or a view of a Navigator that was around it.
bool IsSet(const FocusPlace& place)
{
  return place.view.GetHandle() || std::any_of(place.navigators.begin(), place.navigators.end(), [](const auto& navigator)
  { return static_cast<bool>(navigator.GetHandle()); });
}

// True if the Views inside actor can have the focus, as far as actor and the Views around it decide.
bool LetsFocusIn(Dali::Actor actor)
{
  if(!IsShown(actor)) return false;
  for(; actor; actor = actor.GetParent())
  {
    Ui::View view = Ui::View::DownCast(actor);
    if(view && (!view.IsEnabled() || !view.IsAllowDescendantFocusEnabled())) return false;
  }
  return true;
}

// True if view is in a Dialog of another Navigator that is shown in front of navigator.
bool IsInDialogInFront(Dali::Actor view, Dali::Actor navigator)
{
  bool inDialog = false;
  for(Dali::Actor branch = view; branch; branch = branch.GetParent())
  {
    inDialog           = inDialog || Ui::DialogContainer::DownCast(branch);
    Dali::Actor parent = branch.GetParent();
    Dali::Actor other  = navigator;
    while(other && other.GetParent() != parent) other = other.GetParent();
    if(!parent || !other) continue;
    // Below their nearest common parent, the branch that comes later is drawn in front.
    constexpr auto ORDER = Dali::DevelActor::Property::SIBLING_ORDER;
    return inDialog && branch.GetProperty<int>(ORDER) > other.GetProperty<int>(ORDER);
  }
  return false;
}

// Ends what item remembers from the time it was covered, and returns it.
FocusMove TakeSavedFocus(Internal::NavigatorModalData& data, Ui::View item)
{
  FocusMove saved;
  auto&     records = data.savedFocus;
  auto      record  = std::find_if(records.begin(), records.end(), [&item](const FocusMove& other)
        { return other.item.GetHandle() == item; });
  if(record != records.end())
  {
    saved = *record;
    records.erase(record);
  }
  saved.item = item;
  return saved;
}

// What item remembers; the record is created if there is none.
FocusMove& SavedFocusOf(Internal::NavigatorModalData& data, Ui::View item)
{
  data.savedFocus.push_back(TakeSavedFocus(data, item));
  return data.savedFocus.back();
}

// Ends the records of the items that have left the modal stack, and returns the View outside the covered view from which
// leaving, the item that leaves now, took the focus.
FocusPlace TakeOutsideFocus(Internal::NavigatorModalData& data, const std::vector<Ui::View>& modals, Ui::View leaving)
{
  FocusPlace opener;
  auto&      records = data.outsideFocus;
  for(auto record = records.begin(); record != records.end();)
  {
    Ui::View container = record->container.GetHandle();
    if(std::find(modals.begin(), modals.end(), container) != modals.end())
    {
      ++record;
      continue;
    }
    // leaving can hold several records, its own and those of items that left from below it: the newest one counts.
    if(container && container == leaving) opener = record->focused;
    record = records.erase(record);
  }
  return opener;
}

// from leaves the modal stack and to stays above it: the View from which from took the focus gets it back when to leaves.
void PassOutsideFocus(Internal::NavigatorModalData& data, Ui::View from, Ui::View to)
{
  for(auto& record : data.outsideFocus)
  {
    if(record.container.GetHandle() == from) record.container = to;
  }
}

// The record of a property that Navigator holds, or the end of the records.
std::vector<Override>::iterator FindOverride(Internal::NavigatorModalData& data, const Dali::BaseHandle& target, Dali::Property::Index index)
{
  return std::find_if(data.overrides.begin(), data.overrides.end(), [&target, index](const Override& record)
  { return record.index == index && record.target.GetHandle() == target; });
}

// True if Navigator holds a property of target.
bool HoldsPropertyOf(const Internal::NavigatorModalData& data, const Dali::BaseHandle& target)
{
  return std::any_of(data.overrides.begin(), data.overrides.end(), [&target](const Override& record)
  { return record.target.GetHandle() == target; });
}

// The objects whose property index Navigator holds. The records of destroyed objects end here.
std::vector<Dali::Actor> HeldTargets(Internal::NavigatorModalData& data, Dali::Property::Index index)
{
  auto& records = data.overrides;
  records.erase(std::remove_if(records.begin(), records.end(), [](const Override& record)
  { return !record.target.GetHandle(); }),
                records.end());
  std::vector<Dali::Actor> targets;
  for(auto& record : records)
  {
    if(record.index == index) targets.push_back(record.target.GetHandle());
  }
  return targets;
}

// Writes a property for Navigator. The write is marked while it runs, so that the slot of the property can tell it
// from a write of the application; a write that a callback of this one makes to another object is not marked.
void WriteProperty(Internal::NavigatorModalData& data, Dali::Actor target, Dali::Property::Index index, bool value)
{
  if(target.GetProperty<bool>(index) == value) return;
  const auto* writing      = data.writing;
  const auto  writingIndex = data.writingIndex;
  data.writing             = target.GetObjectPtr();
  data.writingIndex        = index;
  target.SetProperty(index, value);
  data.writing      = writing;
  data.writingIndex = writingIndex;
}

// The item that Navigator keeps from taking focus and that holds view, if any.
Ui::View FindInertItem(const Internal::NavigatorModalData& data, Ui::View view)
{
  for(auto& record : data.overrides)
  {
    if(record.index != Dali::Actor::Property::ALLOW_DESCENDANT_FOCUS) continue;
    Ui::View item = Ui::View::DownCast(record.target.GetHandle());
    if(item && IsWithin(view, item)) return item;
  }
  return Ui::View();
}

// The View inside root, root included, that is the key-input target of its Window. A Window has one target, so the
// search stops at the first one. A Navigator that only passes a key on does not count.
Ui::View FindKeyInputTarget(Dali::Actor root)
{
  if(!root) return Ui::View();
  Ui::View view = Ui::View::DownCast(root);
  if(view && Dali::Ui::Extension::FocusManager::IsKeyInputTarget(view) && view != PassingNavigator().GetHandle()) return view;
  for(uint32_t index = 0u; index < root.GetChildCount(); ++index)
  {
    Ui::View found = FindKeyInputTarget(root.GetChildAt(index));
    if(found) return found;
  }
  return Ui::View();
}

// Lets the Navigator that took the keys away last pass the next key on. Keys go to the key-input target, usually the View that
// has the focus, and on to the Views around it. Navigator takes them away from the view that it covers or removes, and in a
// view that a tap has opened no View gets them. They go on from the current view then: a handler for Back around the
// Navigator would lose them otherwise with the first page that a tap opens. The Navigator is the target for this one key. It
// hands the key to its current view, see NavigatorImpl::FilterKeyEvent(), and does nothing with it, so the key rises like
// from any View.
void PassKeyOn(const Dali::Window& window)
{
  Ui::Navigator taker = FindKeyTaker(window);
  if(!taker || PassingNavigator().GetHandle() || FindKeyInputTarget(window.GetRootLayer())) return;
  PassingNavigator() = taker;
  if(!Dali::Ui::Extension::FocusManager::SetKeyInputTarget(taker)) PassingNavigator().Reset();
}

// What the application shows in item: the modal content of a DialogContainer, or item itself.
Ui::View ContentOf(Ui::View item)
{
  auto container = Ui::DialogContainer::DownCast(item);
  return container ? container.GetModalContent() : item;
}

// The View that handles the keys of item itself, as the key-input target: the one that the application has given the
// role meanwhile, or else remembered, which had it when item was covered. A View of current, a plain modal View above
// item, can have the role as well. Empty if there is none. While focused, the View that has the focus, is the key-input
// target, no other View is.
Ui::View FindKeyHandler(Ui::View item, Ui::View current, Ui::View remembered, Ui::View focused)
{
  Ui::View target;
  if(!focused || !Dali::Ui::Extension::FocusManager::IsKeyInputTarget(focused))
  {
    target = FindKeyInputTarget(item);
    if(!target && item != current) target = FindKeyInputTarget(current);
  }
  return target || !IsCurrentWithin(remembered, item) ? target : remembered;
}

// Makes view, which can be empty, the key-input target of window again. Returns true if it is that.
bool GiveBackKeys(const Dali::Window& window, Ui::View view)
{
  ScopedGivingBack givingBack(window);
  return Dali::Ui::Extension::FocusManager::SetKeyInputTarget(view);
}

// A View that is only the key-input target, without the navigation focus, would keep receiving keys inside the view
// that stops being current, inside below, the page under modal Views of which a new one is shown, or inside a visible
// item that takes no focus any more: it loses that role, and its view remembers it unless that view leaves the Navigator
// (outgoingStays false). Returns true if a target was released, which notifies that View.
bool ReleaseKeyInputTargets(Internal::NavigatorModalData& data, Ui::View focused, Ui::View outgoing, Ui::View below, bool outgoingStays)
{
  // Usually the navigation focus is the key-input target, and the caller handles that focus.
  if(focused && Dali::Ui::Extension::FocusManager::IsKeyInputTarget(focused)) return false;
  const auto transitionId = data.transitionId;
  bool       released     = false;
  // A callback of the release can make another View of these views the target, which is released as well. Four rounds
  // bound two callbacks that hand the role to each other.
  for(int round = 0; round < 4 && transitionId == data.transitionId; ++round)
  {
    Ui::View item   = outgoing;
    Ui::View target = FindKeyInputTarget(item);
    if(!target)
    {
      item   = below;
      target = FindKeyInputTarget(item);
    }
    for(auto record = data.overrides.begin(); !target && record != data.overrides.end(); ++record)
    {
      if(record->index != Dali::Actor::Property::ALLOW_DESCENDANT_FOCUS) continue;
      item = Ui::View::DownCast(record->target.GetHandle());
      // An item that an earlier operation hid was searched when that operation covered it.
      if(item && item != outgoing && item.IsVisible()) target = FindKeyInputTarget(item);
    }
    if(!target) break;
    // The first target is the one to give back. It is noted before the release, for a navigation that a callback of
    // the release starts.
    if(round == 0 && (outgoingStays || item != outgoing))
    {
      FocusMove& record = SavedFocusOf(data, item);
      record.keyTarget  = target;
      if(!IsSet(record.restored)) record.restored.navigators = PlaceOf(target).navigators;
    }
    if(!Dali::Ui::Extension::FocusManager::ClearKeyInputTarget(target)) break;
    released = true;
  }
  return released;
}

// True for a key that moves or starts focus (the keys that FocusManager acts on, and those with which ScrollView and
// RecyclerView scroll) or that presses a View.
bool IsFocusOrPressKey(const Dali::KeyEvent& event)
{
  const Dali::String& name    = event.GetKeyName();
  const Dali::String& logical = event.GetLogicalKey();
  for(const char* key : {"Left", "Right", "Up", "Down", "Prior", "Next", "Page_Up", "Page_Down", "Home", "End", "Tab", "space", "", "Return"})
  {
    if(name == key) return true;
  }
  for(const char* key : {"KP_Left", "KP_Right", "KP_Up", "KP_Down", "KP_Prior", "KP_Next", "KP_Enter"})
  {
    if(logical == key) return true;
  }
  return Ui::UiConfig::HasCurrent() && Ui::UiConfig::GetCurrent().GetExecutionKeyPredicate()(name);
}

// True for a key that types or erases text in a text field. Elsewhere digits and letters are keys that the
// application handles, as hot keys for example.
bool IsTextKey(const Dali::KeyEvent& event)
{
  const Dali::String& text = event.GetKeyString();
  const auto          code = event.GetKeyCode();
  return code == Dali::DALI_KEY_BACKSPACE || code == Dali::DALI_KEY_DELETE ||
         (!text.Empty() && static_cast<unsigned char>(text[0u]) >= 0x20u && text[0u] != 0x7f);
}

// Requests focus on view, and then on the Views inside it. FocusManager::RequestFocus() hands a request on to the
// children of a layout only; a View without layout answers for itself alone, so its children are asked here, in child
// order. asked: the request on the parent has asked view already. A request can run callbacks; the search ends if a
// navigation started there.
bool RequestFocusIn(const Internal::NavigatorModalData& data, Ui::FocusManager manager, Ui::View view, bool asked = false)
{
  const auto transitionId = data.transitionId;
  if(!asked && manager.RequestFocus(view)) return true;
  if(transitionId != data.transitionId || !view.IsEnabled() || !view.IsAllowDescendantFocusEnabled()) return false;
  const bool delegates = Integration::View::HasLayoutCapability(GetImpl(view));
  for(uint32_t index = 0u; index < view.GetChildCount(); ++index)
  {
    Ui::View child = Ui::View::DownCast(view.GetChildAt(index));
    if(child && child.IsVisible() && RequestFocusIn(data, manager, child, delegates)) return true;
    if(transitionId != data.transitionId) return false;
  }
  return false;
}

// A held DialogContainer that is leaving stays held until it has left the Navigator.
void MarkHeldLeaving(Internal::NavigatorModalData& data, Ui::View item)
{
  for(auto& held : data.heldShowing)
  {
    if(held.container.GetHandle() == item) held.leaving = true;
  }
}

// Register the type with ViewImpl as the base so instances inherit View's
// (animatable) properties such as viewEffectiveScale, which ViewImpl::Measure
// reads for every view. Without this, measuring a Navigator throws.
BaseHandle Create()
{
  return BaseHandle();
}

DALI_TYPE_REGISTRATION_BEGIN(NavigatorImpl, ViewImpl, Create)
DALI_TYPE_REGISTRATION_END()
} // anonymous namespace

Ui::Navigator NavigatorImpl::New()
{
  IntrusivePtr<NavigatorImpl> impl = new NavigatorImpl();

  Ui::Navigator handle = Ui::Navigator(*impl);

  impl->Initialize();

  return handle;
}

NavigatorImpl::NavigatorImpl()
: ViewImpl(),
  mModalData(new Internal::NavigatorModalData())
{
}

NavigatorImpl::~NavigatorImpl()
{
  if(mTransition)
  {
    mTransition.Stop();
  }
}

void NavigatorImpl::OnInitialize()
{
  ViewImpl::OnInitialize();

  // Absolute layout so pushed pages (MATCH_PARENT) fill the navigator.
  AttachLayoutManager(Dali::MakeUnique<AbsoluteLayoutManager>());

  // Keep the screen reader's navigation root and the slots on the Scene in step with the Navigator's own visibility.
  // While the Window is minimized, only the second signal tells that the Navigator is hidden or shown.
  Self().OnSceneVisibilityChangedSignal().Connect(this, &NavigatorImpl::OnNavigatorVisibilityChanged);
  Self().EffectiveVisibilityChangedSignal().Connect(this, &NavigatorImpl::OnNavigatorVisibilityChanged);
}

// =============================================================================
// Navigation stack
// =============================================================================

void NavigatorImpl::Push(Ui::View page, bool animated)
{
  if(mInvokingTransitionCallback || mModalData->destroying || !CanEnter(page) || TakesFocusGivenBack(NavTop()))
  {
    return;
  }
  // A callback of a finish below may release the caller's last Navigator handle.
  Ui::Navigator handle = GetHandle();
  SettleAllPendingTransitions();

  if(InAnyStack(page)) return;

  Ui::View prev = NavTop();
  BeginFocusHandOver(prev);
  CancelTouchFocus(handle, prev);

  mNavStack.push_back(page);
  ++mModalData->revision;
  const auto transitionId = ++mModalData->transitionId;
  mTxIncoming             = page;
  mTxOutgoing             = prev;
  mTxByPop                = false;
  mTxRemoveOutgoing       = false;
  mTxByModal              = false;
  mModalData->leavingItem = prev;
  AddChildFill(page);
  if(transitionId != mModalData->transitionId) return;
  SyncPageAccessibilityRoot();
  RestackModals();
  // The covered page takes focus until TransferFocus(), so a Will callback can still place the focus there.
  UpdateVisibility(false);
  if(transitionId != mModalData->transitionId) return;

  if(prev && handle)
  {
    mPageWillDisappearSignal.Emit(handle, prev, false);
  }
  if(transitionId != mModalData->transitionId) return;
  if(handle)
  {
    mPageWillAppearSignal.Emit(handle, page, false);
  }
  if(transitionId != mModalData->transitionId) return;
  TransferFocus(prev, page, true);
  if(transitionId != mModalData->transitionId) return;
  RunTransition(animated && mPageTransitionAnimationEnabled, true);
}

Ui::View NavigatorImpl::Pop(bool animated)
{
  // The last page may be popped, leaving the stack empty; only an already-empty
  // stack returns an empty handle.
  if(mInvokingTransitionCallback || mModalData->destroying || mNavStack.empty())
  {
    return Ui::View();
  }
  Ui::Navigator handle = GetHandle();
  Ui::View      top    = mNavStack.back();
  SettleAllPendingTransitions();
  if(!InStack(mNavStack, top)) return top;
  if(NavTop() != top)
  {
    Remove(top);
    return top;
  }
  BeginFocusHandOver(Ui::View());
  CancelTouchFocus(handle, top);
  mNavStack.pop_back();
  ++mModalData->revision;
  Ui::View   newTop       = NavTop();
  const auto transitionId = ++mModalData->transitionId;
  mTxIncoming             = newTop;
  mTxOutgoing             = top;
  mTxByPop                = true;
  mTxRemoveOutgoing       = true;
  mTxByModal              = false;
  mModalData->leavingItem = top;
  SyncPageAccessibilityRoot();
  ReleaseItemState(top);

  // The revealed view takes focus again at once; the popped page takes it until TransferFocus().
  UpdateVisibility(false);
  RestackModals();
  if(transitionId != mModalData->transitionId) return top;

  if(handle)
  {
    mPageWillDisappearSignal.Emit(handle, top, true);
  }
  if(transitionId != mModalData->transitionId) return top;
  if(newTop && handle)
  {
    mPageWillAppearSignal.Emit(handle, newTop, true);
  }
  if(transitionId != mModalData->transitionId) return top;
  TransferFocus(top, newTop, false);
  if(transitionId != mModalData->transitionId) return top;
  RunTransition(animated && mPageTransitionAnimationEnabled, false);
  return top;
}

void NavigatorImpl::InsertBefore(Ui::View page, Ui::View before)
{
  if(mInvokingTransitionCallback || !CanEnter(page))
  {
    return;
  }
  auto it = std::find(mNavStack.begin(), mNavStack.end(), before);
  if(it == mNavStack.end())
  {
    return;
  }
  mNavStack.insert(it, page);
  ++mModalData->revision;
  AddChildFill(page);
  RestackModals();
  UpdateVisibility(); // inserted below the top -> hidden
}

void NavigatorImpl::Remove(Ui::View page)
{
  if(mInvokingTransitionCallback || !page)
  {
    return;
  }

  auto it = std::find(mNavStack.begin(), mNavStack.end(), page);
  if(it != mNavStack.end())
  {
    if(page == NavTop())
    {
      Pop(false);
      return;
    }
    mNavStack.erase(it);
    ++mModalData->revision;
    ReleaseItemState(page);
    DetachChild(page);
    RemovePageSpec(page);
    UpdateVisibility();
    return;
  }

  auto mit = std::find(mModalStack.begin(), mModalStack.end(), page);
  if(mit != mModalStack.end())
  {
    if(page == ModalTop())
    {
      PopModal(false);
      return;
    }
    // Lifecycle callbacks below may release the caller's last Navigator handle.
    auto handle  = GetHandle();
    auto session = NavigatorModalBridge::Find(*this, page);
    if(session) session->BeginClose(DialogDismissReason::PROGRAMMATIC);
    if(mTxByModal && mTxOutgoing == page)
    {
      // An Exit callback may be animating this covered content. Stop it before
      // Hidden can detach/repost the same Dialog. Settling emits callbacks, so
      // neither an iterator nor stack membership can be kept across this call.
      const auto visual = mTxOutgoingVisual;
      do
      {
        SettlePendingTransition();
        mit = std::find(mModalStack.begin(), mModalStack.end(), page);
        if(mit == mModalStack.end()) return;
        // Completion callbacks may start another transition on this content.
      } while(mTxByModal && mTxOutgoing == page);
      RestoreModalContent(visual);
      if(page == ModalTop())
      {
        PopModal(false);
        return;
      }
    }
    if(mit + 1 != mModalStack.end()) PassOutsideFocus(*mModalData, page, *(mit + 1));
    mModalStack.erase(mit);
    ReleaseItemState(page);
    ++mModalData->revision;
    DetachChild(page);
    RemovePageSpec(page);
    UpdateVisibility();
    if(session) session->Complete(DialogDismissReason::PROGRAMMATIC);
  }
}

void NavigatorImpl::Clear()
{
  if(mInvokingTransitionCallback || mModalData->destroying)
  {
    return;
  }

  gGivingBackIn = nullptr;
  auto handle   = GetHandle();
  auto modals   = mModalStack;
  auto pages    = mNavStack;
  auto sessions = mModalData->sessions;
  for(auto& session : sessions) session->BeginClose(DialogDismissReason::PROGRAMMATIC);
  for(auto& held : mModalData->heldShowing) held.leaving = true;
  SettlePendingTransition();
  // The focus inside the removed views leaves the Window with them. If it is indicated, the user works with keys. A
  // Navigator that is not shown learns nothing: no touch could tell it there that the key use has ended.
  if(IsShown(Self()) && IsIndicated(GetWindowFocus(*mModalData, Self()))) LearnUser(*mModalData, true);
  if(FindKeyInputTarget(Self())) NoteKeyTaker(handle);
  for(auto& v : modals)
  {
    mModalStack.erase(std::remove(mModalStack.begin(), mModalStack.end(), v), mModalStack.end());
  }
  for(auto& v : pages)
  {
    mNavStack.erase(std::remove(mNavStack.begin(), mNavStack.end(), v), mNavStack.end());
  }
  ++mModalData->revision;
  // The View from which a removed item took the focus is to have it again, that of the top item first, as when the items are
  // dismissed one by one. A View inside the Navigator leaves as well. This is noted before the removal: an operation that a
  // callback of it starts goes on from here.
  auto&      data = *mModalData;
  FocusPlace opener;
  for(auto left = modals; !left.empty();)
  {
    Ui::View top = left.back();
    left.pop_back();
    auto present = left;
    present.insert(present.end(), mModalStack.begin(), mModalStack.end());
    const FocusPlace taken = TakeOutsideFocus(data, present, top);
    if(IsSet(taken) && !IsWithin(taken.view.GetHandle(), Self()) && !IsShown(opener.view.GetHandle())) opener = taken;
  }
  // Modal content that a callback has pushed above the removed items stays, and gives the focus back when it leaves.
  if(IsSet(opener) && !mModalStack.empty())
    data.outsideFocus.insert(data.outsideFocus.begin(), {mModalStack.front(), opener});
  else if(IsSet(opener) && !IsShown(data.pendingFocus.opener.view.GetHandle()))
    data.pendingFocus.opener = opener;
  SyncPageAccessibilityRoot();
  auto removed = modals;
  removed.insert(removed.end(), pages.begin(), pages.end());
  for(auto& v : removed)
  {
    // A callback of an earlier round can have pushed v again: it stays then.
    if(InAnyStack(v)) continue;
    ReleaseItemState(v);
    DetachChild(v);
    RemovePageSpec(v);
  }
  // A container that a callback pushed meanwhile stays held until its own transition finishes.
  ReleaseHeldShowing(HeldRelease::LEFT);
  UpdateVisibility();
  // While no View has the focus, that View gets it now, or later if FocusManager refuses the change. If another View has it,
  // the note ends.
  Dali::Window window      = Dali::Window::Get(Self());
  auto         manager     = window ? Ui::FocusManager::Get() : Ui::FocusManager();
  opener                   = data.pendingFocus.opener;
  data.pendingFocus.opener = {};
  const bool later         = manager && !GetWindowFocus(data, Self()) && !GiveBack(opener, {}) && IsShown(opener.view.GetHandle());
  // A view that a callback has pushed meanwhile stays, and is current now that the others have left. It gets the focus
  // like every view that becomes current, unless some View has it by then. Its own move, if still pending, goes on.
  FocusMove move    = data.pendingFocus;
  Ui::View  current = GetCurrentView();
  if(!current || move.item.GetHandle() != current) move = TakeSavedFocus(data, current);
  if(later && !IsSet(move.opener)) move.opener = opener;
  SetPendingFocus(move);
  for(auto& session : sessions) session->Complete(DialogDismissReason::PROGRAMMATIC);
}

// =============================================================================
// Modal stack
// =============================================================================

void NavigatorImpl::PushModal(Ui::View modal, bool animated)
{
  PushModalInternal(modal, animated, {});
}

bool NavigatorImpl::PushModalInternal(Ui::View modal, bool animated, std::shared_ptr<DialogPresentationSession> session)
{
  if(mInvokingTransitionCallback || mModalData->destroying || !CanEnter(modal))
  {
    return false;
  }
  // A modal View takes the focus from the views of this Navigator, a DialogContainer also from outside.
  Dali::Window window  = Dali::Window::Get(Self());
  Dali::Actor  covered = Self();
  if(window && Ui::DialogContainer::DownCast(modal)) covered = window.GetRootLayer();
  if(TakesFocusGivenBack(covered)) return false;
  Ui::Navigator handle = GetHandle();
  SettleAllPendingTransitions();
  if(InAnyStack(modal) || (session && session->state != DialogPresentationSession::State::PREPARING)) return false;

  Ui::View prevModal    = ModalTop();
  Ui::View disappearing = prevModal ? prevModal : NavTop();
  BeginFocusHandOver(disappearing);
  CancelTouchFocus(handle, disappearing);

  mModalStack.push_back(modal);
  ++mModalData->revision;
  SyncPageAccessibilityRoot();
  if(session)
  {
    mModalData->sessions.push_back(session);
    session->state          = DialogPresentationSession::State::REGISTERED;
    session->registeredOnce = true;
  }
  const auto transitionId = ++mModalData->transitionId;
  mTxIncoming             = modal;
  mTxOutgoing             = disappearing;
  mTxByPop                = false;
  mTxRemoveOutgoing       = false;
  mTxByModal              = true;
  mModalData->leavingItem = disappearing;
  // A DialogContainer that the transition shows is reported to the screen reader when the transition finishes.
  if(animated && mModalTransitionAnimationEnabled) HoldShowing(modal);
  AddChildFill(modal);
  RestackModals();
  if(transitionId != mModalData->transitionId) return true;

  // Wire tap-to-dismiss and directional focus containment when the modal is a DialogContainer.
  Ui::DialogContainer dialogContainer = Ui::DialogContainer::DownCast(modal);
  if(dialogContainer)
  {
    dialogContainer.ScrimClickedSignal().Connect(this, &NavigatorImpl::OnScrimClicked);
    // Directional navigation stays inside a DialogContainer while it is in the modal stack.
    OverrideProperty(dialogContainer, Ui::View::Property::FOCUS_GROUP, true);
    if(transitionId != mModalData->transitionId) return true;
  }

  // The covered views take focus until TransferFocus(), so a Will callback can still place the focus there.
  UpdateVisibility(false);
  if(transitionId != mModalData->transitionId) return true;

  // The view being covered is the previous modal, or (for the first modal) the
  // current navigation-stack top.
  if(disappearing && handle)
  {
    mPageWillDisappearSignal.Emit(handle, disappearing, false);
  }
  if(transitionId != mModalData->transitionId) return true;
  if(handle)
  {
    mPageWillAppearSignal.Emit(handle, modal, false);
  }
  if(transitionId != mModalData->transitionId) return true;
  TransferFocus(disappearing, modal, true);
  if(transitionId != mModalData->transitionId) return true;
  RunTransition(animated && mModalTransitionAnimationEnabled, true);
  return true;
}

Ui::View NavigatorImpl::PopModal(bool animated)
{
  if(mInvokingTransitionCallback || mModalData->destroying || mModalStack.empty())
  {
    return Ui::View();
  }
  Ui::Navigator handle  = GetHandle();
  Ui::View      top     = mModalStack.back();
  auto          session = NavigatorModalBridge::Find(*this, top);
  if(session) session->BeginClose(DialogDismissReason::PROGRAMMATIC);
  MarkHeldLeaving(*mModalData, top);
  SettleAllPendingTransitions();
  if(!InStack(mModalStack, top)) return top;
  if(ModalTop() != top)
  {
    Remove(top);
    return top;
  }
  BeginFocusHandOver(Ui::View());
  CancelTouchFocus(handle, top);
  mModalStack.pop_back();
  ++mModalData->revision;
  Ui::View   newModalTop  = ModalTop();
  Ui::View   appearing    = newModalTop ? newModalTop : NavTop();
  const auto transitionId = ++mModalData->transitionId;
  mTxIncoming             = appearing;
  mTxOutgoing             = top;
  mTxByPop                = true;
  mTxRemoveOutgoing       = true;
  mTxByModal              = true;
  mModalData->leavingItem = top;
  if(animated && mModalTransitionAnimationEnabled) HoldShowing(newModalTop);
  SyncPageAccessibilityRoot();
  ReleaseItemState(top);
  if(transitionId != mModalData->transitionId) return top;

  // The revealed view takes focus again at once; the popped content takes it until TransferFocus().
  UpdateVisibility(false);
  RestackModals();
  if(transitionId != mModalData->transitionId) return top;

  // The view revealed is the new modal top, or (when the modal stack is now
  // empty) the navigation-stack top.
  if(handle)
  {
    mPageWillDisappearSignal.Emit(handle, top, true);
  }
  if(transitionId != mModalData->transitionId) return top;
  if(appearing && handle)
  {
    mPageWillAppearSignal.Emit(handle, appearing, true);
  }
  if(transitionId != mModalData->transitionId) return top;
  TransferFocus(top, appearing, false);
  if(transitionId != mModalData->transitionId) return top;
  RunTransition(animated && mModalTransitionAnimationEnabled, false);
  return top;
}

// =============================================================================
// Queries
// =============================================================================

Ui::View NavigatorImpl::GetCurrentView() const
{
  if(!mModalStack.empty())
  {
    return mModalStack.back();
  }
  if(!mNavStack.empty())
  {
    return mNavStack.back();
  }
  return Ui::View();
}

uint32_t NavigatorImpl::GetNavigationStackCount() const
{
  return static_cast<uint32_t>(mNavStack.size());
}

uint32_t NavigatorImpl::GetModalStackCount() const
{
  return static_cast<uint32_t>(mModalStack.size());
}

Ui::View NavigatorImpl::GetNavigationStackItem(uint32_t index) const
{
  return (index < mNavStack.size()) ? mNavStack[index] : Ui::View();
}

Ui::View NavigatorImpl::GetModalStackItem(uint32_t index) const
{
  return (index < mModalStack.size()) ? mModalStack[index] : Ui::View();
}

// =============================================================================
// Back navigation
// =============================================================================

bool NavigatorImpl::NavigateBack()
{
  if(mInvokingTransitionCallback)
  {
    return false;
  }

  // Keep the implementation alive if a Back callback resets the caller's last
  // Navigator handle before automatic navigation continues.
  Ui::Navigator navigator = GetHandle();
  if(!navigator)
  {
    return false;
  }

  // Back applies to the view that is current once the running transition, and any transition that a callback of its
  // finish starts, has finished. A Dialog posted there takes Back, by its dismiss policy.
  SettleAllPendingTransitions();

  if(!mModalStack.empty())
  {
    auto top     = ModalTop();
    auto session = NavigatorModalBridge::Find(*this, top);
    if(EmitBackRequested(navigator, top))
    {
      return true;
    }
    if(ModalTop() != top || NavigatorModalBridge::Find(*this, top) != session) return true;
    if(session) return session->RequestDismiss(DialogDismissReason::BACK);
    PopModal(true);
    return true;
  }
  if(mNavStack.size() > 1)
  {
    auto top = NavTop();
    if(EmitBackRequested(navigator, top))
    {
      return true;
    }
    if(NavTop() != top || ModalTop()) return true;
    Pop(true);
    return true;
  }
  return false;
}

void NavigatorImpl::SetPageTransitionAnimationEnabled(bool enabled)
{
  mPageTransitionAnimationEnabled = enabled;
}

bool NavigatorImpl::IsPageTransitionAnimationEnabled() const
{
  return mPageTransitionAnimationEnabled;
}

void NavigatorImpl::SetModalTransitionAnimationEnabled(bool enabled)
{
  mModalTransitionAnimationEnabled = enabled;
}

bool NavigatorImpl::IsModalTransitionAnimationEnabled() const
{
  return mModalTransitionAnimationEnabled;
}

void NavigatorImpl::SetTransitionSpec(NavigationTransitionSpec spec)
{
  mDefaultSpec = std::move(spec);
}

void NavigatorImpl::ClearTransitionSpec()
{
  mDefaultSpec.Reset();
}

void NavigatorImpl::SetPageTransitionSpec(Ui::View page, NavigationTransitionSpec spec)
{
  SetPageSpec(mPageSpecs, page, std::move(spec));
}

void NavigatorImpl::ClearPageTransitionSpec(Ui::View page)
{
  ClearPageSpec(mPageSpecs, page);
}

void NavigatorImpl::SetModalTransitionSpec(NavigationTransitionSpec spec)
{
  mDefaultModalSpec = std::move(spec);
}

void NavigatorImpl::ClearModalTransitionSpec()
{
  mDefaultModalSpec.Reset();
}

void NavigatorImpl::SetPageModalTransitionSpec(Ui::View page, NavigationTransitionSpec spec)
{
  SetPageSpec(mModalPageSpecs, page, std::move(spec));
}

void NavigatorImpl::ClearPageModalTransitionSpec(Ui::View page)
{
  ClearPageSpec(mModalPageSpecs, page);
}

void NavigatorImpl::SetPageAccessibilityRootEnabled(bool enabled)
{
  mModalData->pageAccessibilityRootEnabled = enabled;
  SyncPageAccessibilityRoot();
}

bool NavigatorImpl::IsPageAccessibilityRootEnabled() const
{
  return mModalData->pageAccessibilityRootEnabled;
}

// =============================================================================
// Helpers
// =============================================================================

Ui::Navigator NavigatorImpl::GetHandle()
{
  return Ui::Navigator::DownCast(Self());
}

Ui::View NavigatorImpl::NavTop() const
{
  return mNavStack.empty() ? Ui::View() : mNavStack.back();
}

Ui::View NavigatorImpl::ModalTop() const
{
  return mModalStack.empty() ? Ui::View() : mModalStack.back();
}

void NavigatorImpl::AddChildFill(Ui::View view)
{
  view.SetRequestedWidth(MATCH_PARENT);
  view.SetRequestedHeight(MATCH_PARENT);
  Self().Add(view);
}

void NavigatorImpl::UpdateVisibility(bool cover)
{
  auto       pages    = mNavStack;
  auto       modals   = mModalStack;
  const auto revision = mModalData->revision;
  // The item that a transition covers stays visible until the transition finishes.
  Ui::View covered = mTxRemoveOutgoing ? Ui::View() : mTxOutgoing;
  for(auto& page : pages)
  {
    if(revision != mModalData->revision) return;
    page.SetProperty(Dali::Actor::Property::VISIBLE, page == NavTop() || page == covered);
  }
  for(auto& modal : modals)
  {
    if(revision != mModalData->revision) return;
    modal.SetProperty(Dali::Actor::Property::VISIBLE, modal == ModalTop() || modal == covered);
  }
  if(revision != mModalData->revision) return;
  SyncInertItems(cover);
}

void NavigatorImpl::SyncInertItems(bool cover)
{
  // Every item that Navigator hides takes no focus, neither the Views inside it nor the item itself: the pages below
  // the top page and the modals below the top modal. A DialogContainer contains the focus, so while one is in the modal
  // stack the top page takes none either; a plain View on top of the modal stack leaves that page free. The item that
  // the running operation covers or removes takes none until its transition has finished. Items no longer covered get
  // their values back. With cover false only that happens: an operation frees what it uncovers before its Will
  // callbacks, and covers after them. A write can run callbacks; a navigation started there syncs again, so this one
  // stops.
  auto&                 data = *mModalData;
  Dali::Actor           self = Self();
  std::vector<Ui::View> covered;
  if(!mNavStack.empty()) covered.assign(mNavStack.begin(), mNavStack.end() - 1);
  if(!mModalStack.empty()) covered.insert(covered.end(), mModalStack.begin(), mModalStack.end() - 1);
  const bool contained = std::any_of(mModalStack.begin(), mModalStack.end(), [](const Ui::View& modal)
  { return static_cast<bool>(Ui::DialogContainer::DownCast(modal)); });
  if(contained && !mNavStack.empty()) covered.push_back(mNavStack.back());
  Ui::View leaving = data.leavingItem.GetHandle();
  if(leaving && std::find(covered.begin(), covered.end(), leaving) == covered.end()) covered.push_back(leaving);
  // An item that the application took out of the Navigator is not covered by it.
  covered.erase(std::remove_if(covered.begin(), covered.end(), [&self](const Ui::View& item)
  { return item.GetParent() != self; }),
                covered.end());

  const auto revision     = data.revision;
  const auto transitionId = data.transitionId;
  for(auto index : INERT_PROPERTIES)
  {
    for(auto& target : HeldTargets(data, index))
    {
      if(std::find(covered.begin(), covered.end(), target) != covered.end()) continue;
      RestoreProperty(target, index);
      if(revision != data.revision || transitionId != data.transitionId) return;
    }
  }
  if(!cover) return;
  for(auto& item : covered)
  {
    for(auto index : INERT_PROPERTIES)
    {
      // A callback of the first write can take item out of the Navigator, which gives its values back.
      if(item.GetParent() != self) break;
      OverrideProperty(item, index, false);
      if(revision != data.revision || transitionId != data.transitionId) return;
    }
  }
}

void NavigatorImpl::ReleaseItemState(Ui::View item)
{
  // item has left the stacks: its remembered focus ends, and a DialogContainer gets its focus-group setting back.
  TakeSavedFocus(*mModalData, item);
  RestoreProperty(item, Ui::View::Property::FOCUS_GROUP);
}

void NavigatorImpl::RestackModals()
{
  // Keep modal content above the navigation stack (later children are higher).
  auto modals = mModalStack;
  for(auto& modal : modals)
  {
    if(InStack(mModalStack, modal)) modal.RaiseToTop();
  }
}

bool NavigatorImpl::CanHaveFocus(Ui::View item) const
{
  return item && (item == GetCurrentView() || (item == NavTop() && !FindInertItem(*mModalData, item)));
}

void NavigatorImpl::BeginFocusHandOver(Ui::View covered)
{
  // Called before an operation changes the stacks; covered is the view that a push is about to cover. What the Will
  // callbacks do to the focus afterwards is told apart from this state.
  auto&    data     = *mModalData;
  Ui::View focused  = GetWindowFocus(data, Self());
  data.focusAtStart = focused;
  // A View that has left the Window does not count again when the operation brings it back.
  if(!focused) data.lostFocus.Reset();
  // Indicated focus tells of key use that the key slot does not see, such as wheel navigation. A Navigator that is not
  // shown learns nothing: no touch could tell it there that the key use has ended.
  if(IsIndicated(focused) && IsShown(Self())) LearnUser(data, true);
  // The operation hands over the focus in TransferFocus(), or in FinishTransition() if a callback finishes it first.
  data.handOverPending = true;
  gGivingBackIn        = nullptr;
  // The current view remembers something only if the focus was in another Navigator when it became current, see
  // TransferFocus(). That ends now, unless the focus is still elsewhere.
  TakeSavedFocus(data, {});
  const bool inside = IsWithin(focused, covered);
  if(inside || (!focused && covered == GetCurrentView())) TakeSavedFocus(data, covered);
  // The View that is focused inside the covered view is the one to give back, also if a Will callback moves the focus.
  if(inside) SavedFocusOf(data, covered).restored = PlaceOf(focused);
}

void NavigatorImpl::TransferFocus(Ui::View outgoing, Ui::View incoming, bool outgoingStays)
{
  // Focus follows the current view. The view that stops being current gives up the focus and remembers the View that
  // had it. The view that becomes current gets its remembered View back; while the user works with keys, it gets the
  // focus in any case. Focus that the application placed or cleared meanwhile is kept.
  auto&      data         = *mModalData;
  const auto transitionId = data.transitionId;
  // Until here the Will callbacks could place the focus in a view that this operation covers or removes; it is handled
  // below like any focus there. From now on those views take none, so no callback of the hand-over brings it back.
  SyncInertItems();
  if(transitionId != data.transitionId) return;
  Ui::View focused = GetWindowFocus(data, Self());
  // A plain modal View leaves the page below it free. A modal View that is shown above it does not cover that page, but
  // it is the new current view, so it takes the focus and the keys from there as well.
  Ui::View below = outgoingStays && incoming == ModalTop() && outgoing != NavTop() ? NavTop() : Ui::View();
  // A View that is only the key-input target loses that role with the view that stops being current. Releasing it
  // notifies the View: a navigation started there owns the focus, and focus that a callback moved is read again.
  if(ReleaseKeyInputTargets(data, focused, outgoing, below, outgoingStays))
  {
    NoteKeyTaker(GetHandle());
    if(transitionId != data.transitionId) return;
    focused = GetWindowFocus(data, Self());
  }
  // The writes and the release above run callbacks. An operation that one of them starts finishes this one first, and
  // FinishTransition() then hands over the focus. From here on this function does, so the note ends, and the records
  // are taken.
  data.handOverPending    = false;
  data.targetCheckPending = true;
  // A move that is still pending ends here, unless it belongs to a view that stays current. The View outside the
  // Navigator that was to get the focus back in it still is. The view itself, if it stays in the Navigator, remembers
  // again what it was to get.
  const FocusMove pending = data.pendingFocus;
  Ui::View        waiting = pending.item.GetHandle();
  FocusPlace      owed;
  const bool      stays = waiting && waiting == GetCurrentView() && waiting != incoming;
  // The current view, a plain modal View, is to get this focus: no page below it does.
  if(stays && focused && focused == pending.from.GetHandle()) return;
  if(!stays)
  {
    ClearPendingFocus();
    owed = pending.opener;
    if(InAnyStack(waiting))
    {
      FocusMove& record = SavedFocusOf(data, waiting);
      if(!record.restored.view.GetHandle() && IsSet(pending.restored)) record.restored = pending.restored;
      if(!record.keyTarget.GetHandle()) record.keyTarget = pending.keyTarget;
    }
  }
  const bool current = incoming == GetCurrentView();
  // Focus left in below, or in an item that takes no focus any more, is handled like focus in the outgoing view.
  Ui::View holder = IsWithin(focused, below) ? below : FindInertItem(data, focused);
  if(IsWithin(focused, outgoing)) holder = outgoing;
  // Focus that FocusManager has refused to move into outgoing so far counts as being there.
  const bool replaced = waiting && waiting == outgoing;
  const bool refused  = replaced && focused && focused == pending.from.GetHandle();
  // A page below plain modal Views gets the focus only from the page that it replaces there, if that one had the focus
  // or was to get it. Otherwise it waits until it is current, and still remembers what it had.
  const bool replaces  = holder || replaced;
  const bool taken     = current || (replaces && CanHaveFocus(incoming));
  FocusMove  move      = taken ? TakeSavedFocus(data, incoming) : FocusMove{incoming, {}, {}, {}, {}};
  Ui::View   keyTarget = move.keyTarget.GetHandle();
  Ui::View   atStart   = data.focusAtStart.GetHandle();
  move.opener          = TakeOutsideFocus(data, mModalStack, outgoing);
  if(IsSet(owed)) move.opener = owed;
  Dali::Window window = Dali::Window::Get(Self());
  if(!window || !Ui::FocusManager::Get()) return;
  // The keys that went on from a Navigator inside the view that is covered or leaves go on from this one now.
  const Ui::Navigator taker = FindKeyTaker(window);
  if(IsWithin(taker, outgoing) || IsWithin(taker, below)) NoteKeyTaker(GetHandle());
  // Only a new DialogContainer takes the focus from a View outside the Navigator, if the user works with keys. One behind a
  // view of another Navigator does not.
  const bool takes = current && outgoingStays && data.keyUser && Ui::DialogContainer::DownCast(incoming) &&
                     LetsFocusIn(Self()) && !IsInDialogInFront(focused, Self());
  const bool outside = takes && focused && !refused && focused == atStart && !IsWithin(focused, Self());
  if(focused && !holder && !refused && !outside)
  {
    // The focus is elsewhere: a Will callback placed it, or it never was in a view that Navigator takes away. It is
    // kept. A View that handles the keys of incoming itself has that role again, unless the focused View has got it.
    if(!Dali::Ui::Extension::FocusManager::IsKeyInputTarget(focused) &&
       GiveBackKeys(window, FindKeyHandler(incoming, GetCurrentView(), keyTarget, focused)))
      move.keyTarget.Reset();
    // A view of another Navigator can have the focus only for a while, like a page that covers this Navigator, or a Dialog
    // that was opened from here. incoming keeps what it was to get until then, see ReceiveFocus().
    if(taken) data.savedFocus.push_back(move);
    return;
  }
  // Navigator moves the focus from here on. In a Window in the background FocusManager stores the View and focuses it
  // when the Window is active again, so the View that had the focus before no longer counts.
  data.lostFocus.Reset();
  // The view that Navigator takes the focus from remembers it while it stays in the Navigator.
  if(focused && InAnyStack(holder)) SavedFocusOf(data, holder).restored = PlaceOf(focused);
  // The View that was focused when the operation started is still where it was: a Will callback cleared the focus on
  // purpose, and it stays cleared. Focus that was lost with its View, which was disabled, left the Window or moved into
  // the new view, is not cleared on purpose.
  if(!focused && atStart && atStart.IsEnabled() && atStart.IsConnectedToScene() && !IsWithin(atStart, incoming))
  {
    GiveBackKeys(window, FindKeyHandler(incoming, GetCurrentView(), keyTarget, focused));
    return;
  }
  // A View outside the Navigator, or in the page below, has the focus again when the new modal item leaves. So has a
  // View outside that is still to get it back from the item before.
  if(outside || (focused && below && holder == below))
    data.outsideFocus.push_back({incoming, PlaceOf(focused)});
  else if(takes && IsSet(owed))
    data.outsideFocus.push_back({incoming, owed});
  if(takes) move.opener = {};
  if(!current && !replaces && !IsSet(move.opener)) return;
  move.from = focused;
  MoveFocus(move);
}

void NavigatorImpl::MoveFocus(const Internal::NavigatorFocusMove& move)
{
  // A view can handle its keys itself, like a player page: one of its Views is the key-input target. Then no other View
  // of it is focused unasked. A move of the focus takes the role from that View, so it gets the role again afterwards.
  const auto   transitionId = mModalData->transitionId;
  Dali::Window window       = Dali::Window::Get(Self());
  Ui::View     item         = move.item.GetHandle();
  Ui::View     from         = move.from.GetHandle();
  Ui::View     handler      = FindKeyHandler(item, GetCurrentView(), move.keyTarget.GetHandle(), from);
  DoMoveFocus(move, static_cast<bool>(handler));
  if(!handler || transitionId != mModalData->transitionId) return;
  // Focus that FocusManager refused to move, or that a callback has placed elsewhere, keeps the keys.
  Ui::View focused = Ui::FocusManager::Get().GetCurrentFocusView(window);
  if(focused && focused != move.opener.view.GetHandle() && !IsWithin(focused, item)) return;
  // A Window in the background takes no new key-input target: this is tried again until the Window is active.
  if(!GiveBackKeys(window, handler) && !window.IsFocused()) SetPendingFocus({item, {}, handler, {}, {}});
}

void NavigatorImpl::DoMoveFocus(const Internal::NavigatorFocusMove& move, bool handlesKeys)
{
  auto&        data         = *mModalData;
  const auto   transitionId = data.transitionId;
  Dali::Window window       = Dali::Window::Get(Self());
  auto         manager      = Ui::FocusManager::Get();
  Ui::View     item         = move.item.GetHandle();
  Ui::View     from         = move.from.GetHandle();
  const bool   open         = CanHaveFocus(item);
  // The item that left gives the focus back to the View from which it took it, see OutsideFocus. If there is none,
  // a user who works with keys gets the focus in the view that becomes current, its remembered View first. A user who
  // touches, or a view that handles its keys itself, gets only that View back: no other View is focused on its own.
  // Each request can run focus callbacks. A navigation started there owns the focus.
  const bool anyView = data.keyUser && !handlesKeys;
  bool       placed  = GiveBack(move.opener, {});
  if(!placed && item && transitionId == data.transitionId)
  {
    FocusPlace restored = move.restored;
    if(handlesKeys) restored.navigators.clear();
    placed = GiveBack(restored, item);
  }
  if(!placed && item && anyView && transitionId == data.transitionId)
  {
    Ui::View target = ContentOf(item);
    placed          = target && RequestFocusIn(data, manager, target);
  }
  if(transitionId != data.transitionId) return;
  if(placed)
  {
    ClearPendingFocus();
    return;
  }
  // No View takes the focus, so the Window has none from now on. A user who works with keys gets it as soon as a View
  // appears that takes it. That is noted before the focus is cleared: a callback of the clear can start an operation.
  // If item cannot have the focus now, what is noted belongs to another view.
  if(anyView && (open || IsSet(move.opener)))
    SetPendingFocus({item, move.restored, move.keyTarget, {}, move.opener});
  else if(open)
    ClearPendingFocus();
  if(from)
  {
    NoteKeyTaker(GetHandle());
    manager.ClearFocus(window);
    if(transitionId != data.transitionId) return;
    // FocusManager changes no focus while a FocusNavigationCallback runs. The focus is then still in a view that
    // takes none: all of this is done again when the events of this round have been processed.
    if(manager.GetCurrentFocusView(window) == from) SetPendingFocus(move);
  }
}

bool NavigatorImpl::GiveBack(const Internal::NavigatorFocusPlace& place, Ui::View item)
{
  const auto   transitionId = mModalData->transitionId;
  Dali::Window window       = Dali::Window::Get(Self());
  const auto   isThere      = [&window, &item](Dali::Actor actor)
  { return IsShown(actor) && Dali::Window::Get(actor) == window && (!item || IsWithin(actor, item)); };
  Ui::View view = place.view.GetHandle();
  if(isThere(view))
  {
    ScopedGivingBack givingBack(window);
    if(Ui::FocusManager::Get().SetCurrentFocusView(view)) return true;
  }
  Ui::Navigator other = FindShownNavigator(place, item);
  if(transitionId != mModalData->transitionId || other == Self() || !isThere(other)) return false;
  return GetImpl(other).ReceiveFocus(view, mModalData->keyUser);
}

bool NavigatorImpl::ReceiveFocus(Ui::View lost, bool keyUser)
{
  // The current view of this Navigator gets the focus, like every view that becomes current. While the focus was in the
  // other Navigator, the operations of this one kept for it what it was to get. A view that has been covered meanwhile
  // remembers lost.
  auto&     data    = *mModalData;
  Ui::View  current = GetCurrentView();
  FocusMove move    = TakeSavedFocus(data, current);
  auto      items   = mNavStack;
  items.insert(items.end(), mModalStack.begin(), mModalStack.end());
  for(auto& item : items)
  {
    if(!IsWithin(lost, item)) continue;
    if(item == current)
      move = {current, PlaceOf(lost), {}, {}, {}};
    else
      SavedFocusOf(data, item).restored = PlaceOf(lost);
  }
  if(!current && !IsSet(move.opener)) return false;
  if(keyUser) data.keyUser = true;
  Ui::View focused = GetWindowFocus(data, Self());
  move.from        = focused;
  data.lostFocus.Reset();
  MoveFocus(move);
  return true;
}

void NavigatorImpl::SetPendingFocus(const Internal::NavigatorFocusMove& move)
{
  // No View takes the focus yet, as in a page that is still loading or a list that creates its items in a layout pass,
  // or FocusManager refused the change. TryPendingFocus() runs at the end of every round of events.
  auto&    pending = mModalData->pendingFocus;
  Ui::View before  = pending.item.GetHandle();
  Ui::View item    = move.item.GetHandle();
  if(before != item)
  {
    if(before) before.LayoutFinishedSignal().Disconnect(this, &NavigatorImpl::OnPendingItemLayoutFinished);
    if(item) item.LayoutFinishedSignal().Connect(this, &NavigatorImpl::OnPendingItemLayoutFinished);
  }
  pending = move;
}

void NavigatorImpl::ClearPendingFocus()
{
  SetPendingFocus({});
}

void NavigatorImpl::TryPendingFocus()
{
  auto&    data = *mModalData;
  Ui::View item = data.pendingFocus.item.GetHandle();
  if(!item && !data.pendingFocus.from.GetHandle() && !IsSet(data.pendingFocus.opener)) return;
  FocusMove move    = data.pendingFocus; // A copy: MoveFocus() writes the note.
  auto      window  = Dali::Window::Get(Self());
  auto      manager = window ? Ui::FocusManager::Get() : Ui::FocusManager();
  Ui::View  focused = GetWindowFocus(data, Self());
  // The move ends when somebody has focused another View meanwhile and, while no View has the focus, when item cannot
  // have it any more, or when a view has come where there was none. A touch ends it in OnSceneTouched().
  const bool ended = focused ? focused != move.from.GetHandle() : (item ? !CanHaveFocus(item) : static_cast<bool>(GetCurrentView()));
  if(!manager || ended)
  {
    ClearPendingFocus();
    // The View that handles the keys of item itself has that role again also while another View of item has the focus.
    if(manager && CanHaveFocus(item) && IsWithin(focused, item))
      GiveBackKeys(window, FindKeyHandler(item, GetCurrentView(), move.keyTarget.GetHandle(), focused));
    return;
  }
  if(!focused) move.from.Reset();
  MoveFocus(move);
}

void NavigatorImpl::ReleaseLateKeyInputTarget()
{
  // A text field that the user taps makes itself the key-input target after its callbacks have run, so also when one of
  // them has just covered the field, for example with a Dialog to pick a date. The hand-over could not release it then;
  // this looks once more at the end of that round of events.
  auto& data = *mModalData;
  if(!data.targetCheckPending) return;
  data.targetCheckPending = false;
  Ui::View target         = FindKeyInputTarget(Self());
  // A View that has the focus as well, which FocusManager refused to change, keeps both: TryPendingFocus() moves the
  // focus on together with its indication.
  if(!target || target == GetWindowFocus(data, Self()) || !FindInertItem(data, target)) return;
  Dali::Ui::Extension::FocusManager::ClearKeyInputTarget(target);
}

void NavigatorImpl::OnPendingItemLayoutFinished(Ui::View, LayoutRect)
{
  // The layout pass can have created Views that take focus, such as the items of a list. They are tried in one more
  // round of events: a slot of this signal must not change the tree, which giving focus does.
  if(Dali::Adaptor::IsAvailable()) Dali::Adaptor::Get().RequestProcessEventsOnIdle();
}

void NavigatorImpl::SyncPageAccessibilityRoot()
{
  // On request the top page is the accessibility default label of the Window while it is shown there and no modal
  // content is presented. Nothing is registered while the Navigator is being destroyed.
  auto&      data    = *mModalData;
  const bool allowed = data.pageAccessibilityRootEnabled && !data.destroying && mModalStack.empty();
  Ui::View   top     = allowed ? NavTop() : Ui::View();
  Ui::View   watched = data.accessibilityRootWatched.GetHandle();
  if(top != watched)
  {
    // The page can be hidden by the application, or with an ancestor of the Navigator, and shown again.
    if(watched) watched.OnSceneVisibilityChangedSignal().Disconnect(this, &NavigatorImpl::OnTopPageSceneVisibilityChanged);
    if(top) top.OnSceneVisibilityChangedSignal().Connect(this, &NavigatorImpl::OnTopPageSceneVisibilityChanged);
    data.accessibilityRootWatched = top;
  }
  Ui::View registered = data.accessibilityRoot.GetHandle();
  Ui::View page       = top && top.IsOnSceneVisible() ? top : Ui::View();
  if(page == registered) return;
  data.accessibilityRoot.Reset();
  if(registered) Dali::Ui::Extension::View::UnregisterAccessibilityDefaultLabel(registered);
  if(page && Dali::Ui::Extension::View::RegisterAccessibilityDefaultLabel(page)) data.accessibilityRoot = page;
}

void NavigatorImpl::OnNavigatorVisibilityChanged(Actor, bool)
{
  SyncPageAccessibilityRoot();
  SyncSceneConnections();
}

void NavigatorImpl::OnTopPageSceneVisibilityChanged(Actor, bool)
{
  SyncPageAccessibilityRoot();
}

void NavigatorImpl::SyncSceneConnections()
{
  // The slots on the Scene exist while the Navigator is shown there. They have a tracker of their own, so they can be
  // dropped without the Scene, which cannot be reached once the Navigator has left it.
  auto& data = *mModalData;
  data.sceneTracker.DisconnectAll();
  // Self() is never used while the Navigator is being destroyed.
  if(data.destroying) return;
  Dali::Actor self  = Self();
  auto        scene = IsShown(self) ? Dali::Integration::Scene::Get(self) : Dali::Integration::Scene();
  if(!scene)
  {
    // A Navigator that is not shown sees no input, so it knows nothing about its user. The handler of a key that it passes on
    // can have hidden it: no slot of it ends that any more.
    EndPassingKeyOn();
    LearnUser(data, false);
    data.droppedKeys.clear();
    data.lostFocus.Reset();
    ClearPendingFocus();
    return;
  }
  // Without geometry hit-testing the last slot of a key signal decides alone, so Navigator's answer would undo a key that
  // another slot consumed: the slots are not connected then. A key that an application or another Navigator takes in the
  // first signal does not reach the second one, and tells nothing about the user. The second one delivers the key: the
  // adaptor connects the slot that does so when it creates the Scene, so the key-input target has the key before Navigator.
  if(scene.IsGeometryHittestEnabled())
  {
    scene.InterceptKeyEventSignal().Connect(&data.sceneTracker, [this](Dali::KeyEvent event)
    { return OnSceneKeyEvent(event); });
    scene.KeyEventGeneratedSignal().Connect(&data.sceneTracker, [this](Dali::KeyEvent)
    { OnSceneKeyDelivered(); return false; });
  }
  scene.TouchEventSignal().Connect(&data.sceneTracker, [this](Dali::TouchEvent)
  { OnSceneTouched(); });
  // Core emits this at the end of every round of events, before the layout pass of the round.
  scene.EventProcessingFinishedSignal().Connect(&data.sceneTracker, [this]()
  { OnEventsProcessed(); });
  if(Dali::Window window = Dali::Window::Get(self))
  {
    window.FocusChangedSignal().Connect(&data.sceneTracker, [this](Dali::Window changed, bool focusIn)
    { OnWindowFocusChanged(changed, focusIn); });
  }
}

void NavigatorImpl::EndPassingKeyOn()
{
  if(PassingNavigator().GetHandle() != Self()) return;
  Dali::Ui::Extension::FocusManager::ClearKeyInputTarget(GetHandle());
  PassingNavigator().Reset();
}

void NavigatorImpl::OnFocusChanged(bool focused)
{
  // A Navigator that only passes a key on is not focused: neither its state nor its signal says so.
  if(PassingNavigator().GetHandle() != Self()) ViewImpl::OnFocusChanged(focused);
}

bool NavigatorImpl::FilterKeyEvent(const Dali::KeyEvent& event)
{
  // The key handlers of the current view get a key that is passed on before those of the Navigator, as if the focus were in
  // that view. Without the focus the view itself does nothing with the key: only its signal is emitted.
  Ui::Navigator handle  = GetHandle();
  Ui::View      current = PassingNavigator().GetHandle() == handle ? GetCurrentView() : Ui::View();
  Ui::View      view    = current && current.IsVisible() && IsWithin(current, handle) ? ContentOf(current) : Ui::View();
  // A View that dispatches no key events keeps the key from the Views inside it as well.
  for(Dali::Actor actor = view; actor && actor != handle; actor = actor.GetParent())
  {
    Ui::View around = Ui::View::DownCast(actor);
    if(around && !around.GetProperty<bool>(Ui::View::Property::DISPATCH_KEY_EVENTS)) return false;
  }
  while(view && view != handle)
  {
    Dali::Actor parent = view.GetParent();
    if(view.KeyEventSignal().EmitOr(view, event)) return true;
    // A handler can have moved the View: the key does not follow it.
    view = view.GetParent() == parent ? Ui::View::DownCast(parent) : Ui::View();
  }
  return false;
}

void NavigatorImpl::OnEventsProcessed()
{
  // The focus callbacks below may release the caller's last Navigator handle. They may also hide the Navigator, which
  // ends the connection and with it the slot that called this function: the slot does nothing else.
  Ui::Navigator handle = GetHandle();
  // A key that somebody took before it was delivered does not reach OnSceneKeyDelivered().
  ForgetUndeliveredKey(*mModalData);
  EndPassingKeyOn();
  // A focused View that has the keys ends what the Navigators have noted about them.
  if(!KeyTakers().empty())
  {
    Ui::View focused = GetWindowFocus(*mModalData, Self());
    if(focused && Dali::Ui::Extension::FocusManager::IsKeyInputTarget(focused)) ForgetKeyTakers(Dali::Window::Get(Self()));
  }
  ReleaseLateKeyInputTarget();
  TryPendingFocus();
}

void NavigatorImpl::OnWindowFocusChanged(Dali::Window window, bool focusIn)
{
  // A Window that goes to the background keeps no focused View: FocusManager takes the focus right after this signal
  // and gives it back when the Window is active again. Navigator notes the View, so that it can still move the focus
  // with its views meanwhile.
  auto&    data    = *mModalData;
  auto     manager = Ui::FocusManager::Get();
  Ui::View focused = !focusIn && manager ? manager.GetCurrentFocusView(window) : Ui::View();
  data.lostFocus   = focused;
  // Indicated focus tells of key use that the key slot does not see.
  if(IsIndicated(focused)) LearnUser(data, true);
}

void NavigatorImpl::OnSceneTouched()
{
  // The user touches the screen, so no longer works with keys. FocusManager ends the focus indication likewise.
  LearnUser(*mModalData, false);
  ClearPendingFocus();
}

void NavigatorImpl::OnSceneKeyDelivered()
{
  mModalData->keyUndelivered = false;
  EndPassingKeyOn();
}

bool NavigatorImpl::OnSceneKeyEvent(Dali::KeyEvent event)
{
  auto& data = *mModalData;
  // The key before this one can have been taken before it was delivered.
  ForgetUndeliveredKey(data);
  EndPassingKeyOn();
  Dali::Window window  = Dali::Window::Get(Self());
  auto         manager = window ? Ui::FocusManager::Get() : Ui::FocusManager();
  if(!manager) return false;
  // The View that gets the keys: the focused one, or, while the focus is not in the Navigator, a View in it that the
  // application made the key-input target. That is looked for only while a transition plays.
  Ui::View receiver = manager.GetCurrentFocusView(window);
  if(data.inputBlocked && !IsWithin(receiver, Self()))
  {
    if(Ui::View target = FindKeyInputTarget(Self())) receiver = target;
  }
  const bool typing = Ui::InputField::DownCast(receiver) || Ui::InputEditor::DownCast(receiver);
  const bool moving = IsFocusOrPressKey(event);
  // While an animated transition plays, a key that moves focus or operates the View that gets it does nothing. Back
  // and every other key are delivered as usual, and so is every key that a View outside the Navigator gets.
  if(data.inputBlocked && (!receiver || IsWithin(receiver, Self())))
  {
    auto&      dropped = data.droppedKeys;
    const auto record  = std::find(dropped.begin(), dropped.end(), event.GetKeyName());
    // A release is dropped only with its press, so no View stays pressed by a key that went down before the transition.
    if(event.GetState() == Dali::KeyEvent::UP)
    {
      if(record != dropped.end()) return true;
    }
    else if(moving || (typing && IsTextKey(event)))
    {
      // A repeat can belong to such a key: it is dropped, and the release is still delivered.
      if(!event.IsRepeat() && record == dropped.end()) dropped.push_back(event.GetKeyName());
      return true;
    }
  }
  // The user works with keys from the first key that moves focus or presses a View. A key in a text field is typing.
  if(moving && !typing && !data.keyUser && event.GetState() == Dali::KeyEvent::DOWN) data.keyUser = data.keyUndelivered = true;
  // Without a target, a key that moves the focus or presses a View is left to FocusManager: it presses no View around the
  // Navigator that can be clicked.
  if(!moving && (!receiver || !Dali::Ui::Extension::FocusManager::IsKeyInputTarget(receiver))) PassKeyOn(window);
  return false;
}

NavigatorImpl::TransitionView NavigatorImpl::CaptureTransitionView(Ui::View view) const
{
  TransitionView state;
  auto           container = mTxByModal ? Ui::DialogContainer::DownCast(view) : Ui::DialogContainer();
  state.modalContent       = static_cast<bool>(container);
  state.view               = container ? container.GetModalContent() : view;
  if(state.view)
  {
    state.position = state.view.GetProperty<Vector3>(Dali::Actor::Property::POSITION);
    state.scale    = state.view.GetProperty<Vector3>(Dali::Actor::Property::SCALE);
    state.opacity  = state.view.GetProperty<float>(Dali::Actor::Property::OPACITY);
  }
  return state;
}

void NavigatorImpl::RestoreModalContent(const TransitionView& state)
{
  if(state.modalContent && state.view)
  {
    auto view = state.view;
    view.SetProperty(Dali::Actor::Property::POSITION, state.position);
    view.SetProperty(Dali::Actor::Property::SCALE, state.scale);
    view.SetProperty(Dali::Actor::Property::OPACITY, state.opacity);
  }
}

void NavigatorImpl::RestoreScrim()
{
  if(mTxScrim)
  {
    mTxScrim.SetProperty(Dali::Actor::Property::OPACITY, mTxScrimOpacity);
    mTxScrim.Reset();
  }
}

void NavigatorImpl::RunTransition(bool animated, bool fadeIncoming)
{
  AbortTransition();
  mTxIncomingVisual = CaptureTransitionView(mTxIncoming);
  mTxOutgoingVisual = CaptureTransitionView(mTxOutgoing);
  mTxIncomingSpec.Reset();
  mTxOutgoingSpec.Reset();
  mTxIncomingSnapSpec.Reset();
  mTxOutgoingSnapSpec.Reset();
  mTxIncomingSnapSpec =
    mTxIncoming ? LookupSnapSpec(mTxIncoming, true, mTxByModal) : NavigationTransitionSpec();
  mTxOutgoingSnapSpec =
    mTxOutgoing ? LookupSnapSpec(mTxOutgoing, false, mTxByModal) : NavigationTransitionSpec();

  if(animated && (mTxIncoming || mTxOutgoing))
  {
    auto container = mTxByModal ? Ui::DialogContainer::DownCast(fadeIncoming ? mTxIncoming : mTxOutgoing)
                                : Ui::DialogContainer();
    mTxScrim       = container ? container.GetScrim() : Ui::View();
    if(mTxScrim)
    {
      mTxScrimOpacity = mTxScrim.GetProperty<float>(Dali::Actor::Property::OPACITY);
    }
    // Keep both selected specifications alive across callback emission. A callback
    // may clear or replace Navigator's stored specifications re-entrantly.
    mTxIncomingSpec =
      mTxIncoming ? LookupAnimatorSpec(mTxIncoming, mTxByPop, true, mTxByModal) : NavigationTransitionSpec();
    mTxOutgoingSpec =
      mTxOutgoing ? LookupAnimatorSpec(mTxOutgoing, mTxByPop, false, mTxByModal) : NavigationTransitionSpec();
    const bool custom = mTxIncomingSpec || mTxOutgoingSpec;
    Ui::View   target = fadeIncoming ? mTxIncomingVisual.view : mTxOutgoingVisual.view;
    if(custom || target || mTxScrim)
    {
      const float duration = (custom || container) ? ResolveTransitionDuration(mTxIncoming, mTxOutgoing)
                                                   : TRANSITION_DURATION;
      mTransition          = Dali::Animation::New(duration);
      if(mTxScrim)
      {
        // Only the newly pushed or removed scrim fades. Covered/revealed scrims
        // keep their resting opacity, and the full container remains stationary.
        mTxScrim.SetProperty(Dali::Actor::Property::OPACITY, fadeIncoming ? 0.0f : mTxScrimOpacity);
        mTransition.AnimateTo(Dali::Property(mTxScrim, Dali::Actor::Property::OPACITY),
                              fadeIncoming ? mTxScrimOpacity : 0.0f,
                              Dali::AlphaFunction::LINEAR, Dali::TimePeriod(duration));
      }
      if(custom)
      {
        ScopedTransitionCallback callbackScope(mInvokingTransitionCallback);
        if(mTxIncomingSpec && mTxIncomingVisual.view)
        {
          SelectAnimatorSignal(mTxIncomingSpec, mTxByPop, true).Emit(mTransition, mTxIncomingVisual.view);
        }
        if(mTxOutgoingSpec && mTxOutgoingVisual.view)
        {
          SelectAnimatorSignal(mTxOutgoingSpec, mTxByPop, false).Emit(mTransition, mTxOutgoingVisual.view);
        }
      }
      else if(target)
      {
        const float opacity = 1.0f;
        target.SetProperty(Dali::Actor::Property::OPACITY, fadeIncoming ? 0.0f : opacity);
        mTransition.AnimateTo(Dali::Property(target, Dali::Actor::Property::OPACITY), fadeIncoming ? opacity : 0.0f);
      }
      // Until the transition finishes, no child takes touch. A write can run callbacks; a navigation started there
      // finishes this transition, so it does not play.
      if(!BlockTransitionInput()) return;
      mTransition.FinishedSignal().Connect(this, &NavigatorImpl::OnTransitionFinished);
      mTransition.Play();
      return;
    }
  }
  FinishTransition();
}

void NavigatorImpl::OnTransitionFinished(Dali::Animation animation)
{
  if(animation == mTransition) FinishTransition();
}

void NavigatorImpl::FinishTransition()
{
  Ui::Navigator handle          = GetHandle();
  const auto    transitionId    = mModalData->transitionId;
  Ui::View      incoming        = mTxIncoming;
  Ui::View      outgoing        = mTxOutgoing;
  const bool    byPop           = mTxByPop;
  const bool    removeOutgoing  = mTxRemoveOutgoing;
  auto          incomingSession = NavigatorModalBridge::Find(*this, incoming);
  auto          outgoingSession = NavigatorModalBridge::Find(*this, outgoing);

  // A callback can finish an operation that has not handed over the focus yet: a Will callback that dismisses another
  // Dialog, or that starts another navigation. The operation hands it over first.
  if(mModalData->handOverPending)
  {
    // The callback can have run before the operation has shown incoming, and a hidden view does not get its focus back.
    if(incoming && !incoming.IsVisible()) incoming.SetProperty(Dali::Actor::Property::VISIBLE, true);
    if(transitionId == mModalData->transitionId) TransferFocus(outgoing, incoming, !removeOutgoing);
  }
  if(transitionId != mModalData->transitionId) return;

  // Input and focus come back first, so the callbacks below and a removed item see the saved settings.
  ReleaseTransitionInput();
  if(transitionId != mModalData->transitionId) return;
  SetLeavingItem(Ui::View());
  if(transitionId != mModalData->transitionId) return;

  if(incoming)
  {
    SnapView(incoming, true);
  }
  if(transitionId != mModalData->transitionId) return;
  if(outgoing && !removeOutgoing)
  {
    SnapView(outgoing, false);
  }
  if(transitionId != mModalData->transitionId) return;
  RestoreScrim();
  if(removeOutgoing || (outgoingSession && outgoingSession->state == DialogPresentationSession::State::CLOSING))
  {
    // A covered managed Dialog can also be closing while its Exit settles.
    RestoreModalContent(mTxOutgoingVisual);
  }
  if(removeOutgoing && outgoing)
  {
    DetachChild(outgoing);
    RemovePageSpec(outgoing);
  }
  if(transitionId != mModalData->transitionId) return;
  mTxIncoming.Reset();
  mTxOutgoing.Reset();
  mTxIncomingVisual = {};
  mTxOutgoingVisual = {};
  mTxByPop          = false;
  mTxRemoveOutgoing = false;
  mTxByModal        = false;
  mTxIncomingSpec.Reset();
  mTxOutgoingSpec.Reset();
  mTxIncomingSnapSpec.Reset();
  mTxOutgoingSnapSpec.Reset();
  // Drop the finished animation handle so a subsequent SettlePendingTransition()
  // does not treat this (already completed) transition as still pending and emit
  // TransitionFinishedSignal a second time.
  mTransition.Reset();
  ++mModalData->transitionId;
  const auto completedId = mModalData->transitionId;
  UpdateVisibility();
  if(completedId == mModalData->transitionId) ReleaseHeldShowing(HeldRelease::FINISHED);

  if(handle)
  {
    if(outgoing)
    {
      mPageDidDisappearSignal.Emit(handle, outgoing, byPop);
    }
    if(incoming && completedId == mModalData->transitionId)
    {
      mPageDidAppearSignal.Emit(handle, incoming, byPop);
    }
    if(completedId == mModalData->transitionId) mTransitionFinishedSignal.Emit(handle);
  }
  if(removeOutgoing && outgoingSession) outgoingSession->Complete(DialogDismissReason::PROGRAMMATIC);
  if(incomingSession)
  {
    incomingSession->enterCompleted = true;
    incomingSession->TryNotifyShown();
  }
}

void NavigatorImpl::AbortTransition()
{
  if(mTransition)
  {
    mTransition.Stop();
    mTransition.Clear();
    mTransition.Reset();
  }
}

void NavigatorImpl::SettlePendingTransition()
{
  if(mTransition || mTxIncoming || mTxOutgoing)
  {
    AbortTransition();
    FinishTransition();
  }
}

void NavigatorImpl::SettleAllPendingTransitions()
{
  // A callback of the finish can start an animated navigation. The caller is about to start its own transition, which
  // would stop that animation half-way, so it is finished too. Callbacks that start one at every finish would keep
  // this from returning: after MAX_SETTLED_TRANSITIONS of them the next finish runs with navigation refused, as inside
  // a transition callback, so that its callbacks start none.
  uint32_t finished = 0u;
  while(mTransition || mTxIncoming || mTxOutgoing)
  {
    const bool               last = ++finished > MAX_SETTLED_TRANSITIONS;
    ScopedTransitionCallback refuse(mInvokingTransitionCallback, last);
    AbortTransition();
    FinishTransition();
    if(last)
    {
      DALI_LOG_ERROR("Navigator: callbacks started %u transitions in a row; the navigation that the callbacks of the last one asked for is ignored\n", MAX_SETTLED_TRANSITIONS);
    }
  }
}

bool NavigatorImpl::BlockTransitionInput()
{
  // No child takes touch while a transition plays. The Navigator takes their touches itself, so no View behind it
  // gets them, and it filters the keys. A write can run callbacks; returns false if a navigation started there.
  auto&       data         = *mModalData;
  const auto  transitionId = data.transitionId;
  Dali::Actor self         = Self();
  if(!data.inputBlocked)
  {
    data.inputBlocked = true;
    self.TouchEventSignal().Connect(&data.touchTracker, [](Dali::Actor, Dali::TouchEvent)
    { return true; });
  }
  std::vector<Dali::Actor> children;
  for(uint32_t index = 0u; index < self.GetChildCount(); ++index)
  {
    children.push_back(self.GetChildAt(index));
  }
  for(auto& child : children)
  {
    // A callback of an earlier write can take a child out of the Navigator; that child is not blocked.
    if(child.GetParent() != self) continue;
    OverrideProperty(child, Dali::Actor::Property::SENSITIVE, false);
    if(transitionId != data.transitionId) return false;
  }
  return true;
}

void NavigatorImpl::ReleaseTransitionInput()
{
  // Gives the children and the Navigator the input settings they had before the transition, and ends the key filter.
  auto&      data         = *mModalData;
  const auto transitionId = data.transitionId;
  if(data.inputBlocked)
  {
    data.inputBlocked = false;
    data.droppedKeys.clear();
    data.touchTracker.DisconnectAll();
  }
  for(auto& child : HeldTargets(data, Dali::Actor::Property::SENSITIVE))
  {
    RestoreProperty(child, Dali::Actor::Property::SENSITIVE);
    // A navigation that a callback of the write started settles this transition and restores the remaining
    // children itself.
    if(transitionId != data.transitionId) return;
  }
}

void NavigatorImpl::SetLeavingItem(Ui::View item)
{
  // The item that the running operation covers or removes takes no focus; an empty item ends that.
  mModalData->leavingItem = item;
  SyncInertItems();
}

void NavigatorImpl::OverrideProperty(Dali::Actor target, Dali::Property::Index index, bool value)
{
  // Navigator holds the property at value from now on. The record keeps what RestoreProperty() writes back: the value
  // from before, unless the application writes the property meanwhile.
  auto& data = *mModalData;
  if(FindOverride(data, target, index) == data.overrides.end())
  {
    if(!HoldsPropertyOf(data, target)) target.PropertySetSignal().Connect(this, &NavigatorImpl::OnOverriddenPropertySet);
    data.overrides.push_back({target, index, target.GetProperty<bool>(index)});
  }
  WriteProperty(data, target, index, value);
}

void NavigatorImpl::RestoreProperty(Dali::Actor target, Dali::Property::Index index)
{
  // The record ends before the write, so that a navigation which a callback of the write starts can hold the property
  // again, with the value that is written here as the one to give back.
  auto& data   = *mModalData;
  auto  record = FindOverride(data, target, index);
  if(record == data.overrides.end()) return;
  const bool value = record->restore;
  data.overrides.erase(record);
  if(!HoldsPropertyOf(data, target)) target.PropertySetSignal().Disconnect(this, &NavigatorImpl::OnOverriddenPropertySet);
  WriteProperty(data, target, index, value);
}

void NavigatorImpl::RestoreProperties(Dali::Actor target)
{
  // target has left the Navigator: it is no longer the leaving item, and gets back every value that Navigator holds.
  auto& data = *mModalData;
  if(data.leavingItem.GetHandle() == target) data.leavingItem.Reset();
  std::vector<Dali::Property::Index> held;
  for(auto& record : data.overrides)
  {
    if(record.target.GetHandle() == target) held.push_back(record.index);
  }
  for(auto index : held)
  {
    RestoreProperty(target, index);
  }
}

void NavigatorImpl::OnOverriddenPropertySet(Dali::Handle handle, Dali::Property::Index index, const Dali::Property::Value&)
{
  // A value that the application writes while Navigator holds the property is the value to give back.
  auto& data = *mModalData;
  if(handle.GetObjectPtr() == data.writing && index == data.writingIndex) return;
  auto record = FindOverride(data, handle, index);
  if(record != data.overrides.end()) record->restore = handle.GetProperty<bool>(index);
}

void NavigatorImpl::HoldShowing(Ui::View item)
{
  Ui::DialogContainer container = Ui::DialogContainer::DownCast(item);
  if(!container) return;
  mModalData->heldShowing.push_back({item, false});
  GetImpl(container).SetAccessibilityShowingHeld(true);
}

void NavigatorImpl::ReleaseHeldShowing(HeldRelease scope)
{
  // Reports the held content as showing again. Content that is closing stays held until its container has left,
  // so the screen reader never moves into it.
  auto& held    = mModalData->heldShowing;
  auto  entries = held;
  for(auto& entry : entries)
  {
    Ui::DialogContainer container = Ui::DialogContainer::DownCast(entry.container.GetHandle());
    if(scope != HeldRelease::ALL && container && container.GetParent() == Self())
    {
      if(scope == HeldRelease::LEFT) continue;
      auto session = NavigatorModalBridge::Find(*this, container);
      if(entry.leaving || (session && session->state == DialogPresentationSession::State::CLOSING)) continue;
    }
    held.erase(std::remove_if(held.begin(), held.end(), [&entry](const HeldShowing& other)
    { return other.container.GetHandle() == entry.container.GetHandle(); }),
               held.end());
    if(container) GetImpl(container).SetAccessibilityShowingHeld(false);
  }
}

void NavigatorImpl::OnScrimClicked(Ui::DialogContainer container)
{
  if(ModalTop() != container) return;
  if(auto session = NavigatorModalBridge::Find(*this, container))
  {
    session->RequestDismiss(DialogDismissReason::SCRIM);
    return;
  }
  PopModal(true);
}

void NavigatorImpl::DetachChild(Ui::View view)
{
  if(view && view.GetParent() == Self())
  {
    auto session = NavigatorModalBridge::Find(*this, view);
    mModalData->removing.push_back({view.GetObjectPtr(), session.get()});
    struct ResetRemovalPermission
    {
      std::vector<Internal::NavigatorModalData::Removal>& removals;
      ~ResetRemovalPermission()
      {
        removals.pop_back();
      }
    } resetRemovalPermission{mModalData->removing};
    Self().Remove(view);
    // A container that has left the Navigator is no longer held by it. Only its own entry is released, since other
    // held containers still wait for their transitions; the entry is erased first because the release can re-enter.
    // This runs before the values are given back below, so a hold that a callback of those writes starts again stays.
    auto&      held      = mModalData->heldShowing;
    const auto heldCount = held.size();
    held.erase(std::remove_if(held.begin(), held.end(), [&view](const HeldShowing& entry)
    { return entry.container.GetHandle() == view; }),
               held.end());
    Ui::DialogContainer container = Ui::DialogContainer::DownCast(view);
    if(held.size() != heldCount && container) GetImpl(container).SetAccessibilityShowingHeld(false);
    RestoreProperties(view);
  }
}

void NavigatorImpl::OnChildRemove(Actor& child)
{
  if(!mModalData->destroying)
  {
    auto view     = Ui::View::DownCast(child);
    auto session  = NavigatorModalBridge::Find(*this, view);
    auto expected = std::find_if(mModalData->removing.rbegin(), mModalData->removing.rend(), [&](const auto& removal)
    {
      return removal.target == child.GetObjectPtr() && removal.session == session.get();
    });
    DALI_ASSERT_ALWAYS((!session || expected != mModalData->removing.rend()) &&
                       "Managed DialogContainer must be removed through Navigator or Dialog::Dismiss");
    const bool detaching = expected != mModalData->removing.rend();
    if(detaching) expected->target = nullptr;
    // A child that leaves on another path, for example because another Navigator pushes it while it still animates out
    // of this one, gets back at once the values that this Navigator holds, and their records end here, so the next
    // owner saves the real values. DetachChild() gives them back itself, after it has released the held showing. While
    // this Navigator is being destroyed, OnDestroy() has already given them back.
    if(!detaching) RestoreProperties(child);
    // Skipped while this Navigator is being destroyed: the base class invalidates the layout
    // through Self().
    ViewImpl::OnChildRemove(child);
  }
}

void NavigatorImpl::OnDestroy()
{
  auto& data      = *mModalData;
  data.destroying = true;
  SyncSceneConnections(); // Drops the slots on the Scene.
  data.leavingItem.Reset();
  data.inputBlocked = false;
  data.touchTracker.DisconnectAll();
  // Every View gets back the values that Navigator holds for it: the input and focus settings of the children and the
  // focus-group setting of application-owned containers. The Navigator itself is not used.
  while(!data.overrides.empty())
  {
    Dali::Actor target = data.overrides.back().target.GetHandle();
    if(target)
    {
      RestoreProperty(target, data.overrides.back().index);
    }
    else
    {
      // The tree and the stacks keep every target alive until here, so this only guards the loop.
      data.overrides.pop_back(); // LCOV_EXCL_LINE
    }
  }
  // After the adaptor has stopped, Core may be gone: a transition cannot be stopped and no animatable
  // property can be written.
  if(Dali::Adaptor::IsAvailable())
  {
    AbortTransition();
    RestoreScrim();
    RestoreModalContent(mTxIncomingVisual);
    RestoreModalContent(mTxOutgoingVisual);
    ReleaseHeldShowing(HeldRelease::ALL);
  }
  mModalData->heldShowing.clear();
  // The handle is dropped either way, so the destructor never stops the transition.
  mTransition.Reset();
  mTxIncomingVisual = {};
  mTxOutgoingVisual = {};
  auto sessions     = std::move(mModalData->sessions);
  for(auto& session : sessions)
  {
    // Completing removes the Dialog from its container, which invalidates the layout of each ancestor,
    // and this Navigator can no longer be referenced: the container leaves it first, as it does on
    // every other removal.
    Ui::View container = session->container.GetHandle();
    if(container) container.Unparent();
    session->Complete(DialogDismissReason::HOST_REMOVED, true);
  }
  ViewImpl::OnDestroy();
}

bool NavigatorImpl::EmitBackRequested(Ui::Navigator navigator, Ui::View page)
{
  if(!navigator || !page || mBackRequestedSignal.Empty())
  {
    return false;
  }
  return mBackRequestedSignal.EmitOr(navigator, page);
}

NavigationTransitionSpec NavigatorImpl::LookupAnimatorSpec(Ui::View view, bool byPop, bool isIncoming, bool byModal)
{
  if(!view)
  {
    return NavigationTransitionSpec();
  }

  auto& pageSpecs   = byModal ? mModalPageSpecs : mPageSpecs;
  auto& defaultSpec = byModal ? mDefaultModalSpec : mDefaultSpec;

  for(auto& entry : pageSpecs)
  {
    if(entry.first == view && entry.second)
    {
      if(!SelectAnimatorSignal(entry.second, byPop, isIncoming).Empty())
      {
        return entry.second;
      }
      break;
    }
  }

  if(defaultSpec)
  {
    if(!SelectAnimatorSignal(defaultSpec, byPop, isIncoming).Empty())
    {
      return defaultSpec;
    }
  }

  return NavigationTransitionSpec();
}

NavigationTransitionSpec NavigatorImpl::LookupSnapSpec(Ui::View view, bool isIncoming, bool byModal)
{
  if(!view)
  {
    return NavigationTransitionSpec();
  }

  auto& pageSpecs   = byModal ? mModalPageSpecs : mPageSpecs;
  auto& defaultSpec = byModal ? mDefaultModalSpec : mDefaultSpec;

  for(auto& entry : pageSpecs)
  {
    if(entry.first == view && entry.second)
    {
      if(!SelectSnapSignal(entry.second, isIncoming).Empty())
      {
        return entry.second;
      }
      break;
    }
  }

  if(defaultSpec)
  {
    if(!SelectSnapSignal(defaultSpec, isIncoming).Empty())
    {
      return defaultSpec;
    }
  }

  return NavigationTransitionSpec();
}

float NavigatorImpl::ResolveTransitionDuration(Ui::View incoming, Ui::View outgoing) const
{
  auto lookupDuration = [this](Ui::View view)
  {
    const auto& pageSpecs   = mTxByModal ? mModalPageSpecs : mPageSpecs;
    const auto& defaultSpec = mTxByModal ? mDefaultModalSpec : mDefaultSpec;

    if(view)
    {
      for(const auto& entry : pageSpecs)
      {
        if(entry.first == view && entry.second && entry.second.GetDuration() > 0.0f)
        {
          return entry.second.GetDuration();
        }
      }
    }
    return (defaultSpec && defaultSpec.GetDuration() > 0.0f) ? defaultSpec.GetDuration() : 0.0f;
  };

  const float incomingDuration = lookupDuration(incoming);
  const float outgoingDuration = lookupDuration(outgoing);
  const float resolvedDuration = std::max(incomingDuration, outgoingDuration);
  return resolvedDuration > 0.0f ? resolvedDuration : TRANSITION_DURATION;
}

void NavigatorImpl::SnapView(Ui::View view, bool isIncoming)
{
  const auto& captured = isIncoming ? mTxIncomingVisual : mTxOutgoingVisual;
  // PageWill callbacks can settle a transition before RunTransition captures
  // its visual targets. An empty modal content is still a valid snapshot.
  const auto state = (captured.view || captured.modalContent) ? captured : CaptureTransitionView(view);
  view             = state.view;
  if(!view)
  {
    return;
  }

  // Use only the specification snapshot selected when the transition started.
  // Replacing Navigator's configured spec must not affect an active transition.
  NavigationTransitionSpec snapSpec = isIncoming ? mTxIncomingSnapSpec : mTxOutgoingSnapSpec;
  if(snapSpec && !SelectSnapSignal(snapSpec, isIncoming).Empty())
  {
    ScopedTransitionCallback callbackScope(mInvokingTransitionCallback);
    SelectSnapSignal(snapSpec, isIncoming).Emit(view);
    return;
  }

  if(isIncoming)
  {
    view.SetProperty(Dali::Actor::Property::OPACITY, 1.0f);
  }
}

void NavigatorImpl::SetPageSpec(std::vector<std::pair<Ui::View, NavigationTransitionSpec>>& specs, Ui::View page, NavigationTransitionSpec spec)
{
  if(!page)
  {
    return;
  }

  if(!spec)
  {
    ClearPageSpec(specs, page);
    return;
  }

  for(auto& entry : specs)
  {
    if(entry.first == page)
    {
      entry.second = std::move(spec);
      return;
    }
  }

  specs.emplace_back(page, std::move(spec));
}

void NavigatorImpl::ClearPageSpec(std::vector<std::pair<Ui::View, NavigationTransitionSpec>>& specs, Ui::View page)
{
  specs.erase(
    std::remove_if(specs.begin(),
                   specs.end(),
                   [&page](const std::pair<Ui::View, NavigationTransitionSpec>& entry)
  {
    return entry.first == page;
  }),
    specs.end());
}

void NavigatorImpl::RemovePageSpec(Ui::View page)
{
  ClearPageSpec(mPageSpecs, page);
  ClearPageSpec(mModalPageSpecs, page);
}

bool NavigatorImpl::CanEnter(Ui::View view) const
{
  // A view is in one stack at most. One that Navigator is just taking out cannot come back before that is done: a callback
  // of its removal, such as the loss of its focus, runs while core changes its parent.
  auto&      removing = mModalData->removing;
  const bool leaving  = view && std::any_of(removing.begin(), removing.end(), [&view](const auto& removal)
   { return removal.target == view.GetObjectPtr(); });
  if(leaving) DALI_LOG_WARNING("Navigator: a view that is just being removed is ignored\n");
  return view && !leaving && !InAnyStack(view);
}

bool NavigatorImpl::TakesFocusGivenBack(Dali::Actor covered) const
{
  // A View can open a view over itself when it gets the focus, like a field that opens a picker. When the picker leaves,
  // the field has the focus again and is told so: it would open the next picker, and the user could never leave it. So
  // a view that is asked for while a View is told of the focus that it gets back does not open over that View. While
  // the View that had the focus is told that it loses it, no View has it yet, and views open as usual.
  const auto&  data   = *mModalData;
  Dali::Window window = Dali::Window::Get(Self());
  bool         taken  = gGivingBackIn && *gGivingBackIn == window && FindKeyInputTarget(covered);
  // A text field that the user taps takes the keys twice. If it has opened a view when it was told the first time, the
  // second time would open one more, see ReleaseLateKeyInputTarget().
  if(!taken && data.targetCheckPending)
  {
    Ui::View told = FindKeyInputTarget(Self());
    taken         = told && told != GetWindowFocus(data, Self()) && FindInertItem(data, told);
  }
  if(taken) DALI_LOG_WARNING("Navigator: a view that a View opens over itself when it gets the focus back is ignored\n");
  return taken;
}

bool NavigatorImpl::InStack(const std::vector<Ui::View>& stack, Ui::View view)
{
  return std::find(stack.begin(), stack.end(), view) != stack.end();
}

bool NavigatorImpl::InAnyStack(Ui::View view) const
{
  return InStack(mNavStack, view) || InStack(mModalStack, view);
}

} // namespace Integration
} // namespace Ui
} //namespace DALI_NAMESPACE
