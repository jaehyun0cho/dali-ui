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

#include <dali-ui-components/dali-ui-components.h>
#include <dali-ui-foundation/dali-ui-foundation.h>
#include <dali-ui-foundation/extension-api/focus-indication-policy.h>
#include <dali-ui-foundation/extension-api/focus-manager.h>
#include <dali-ui-foundation/extension-api/ui-config-impl.h>
#include <dali-ui-foundation/extension-api/view.h>
#include <dali-ui-foundation/integration-api/recycler/item-adapter.h>
#include <dali-ui-foundation/integration-api/recycler/linear-items-layouter.h>
#include <dali-ui-foundation/integration-api/recycler/recycler-view.h>
#include <dali-ui-test-suite-utils.h>
#include <dali.h>
#include <dali/devel-api/atspi-interfaces/accessible.h>
#include <dali/integration-api/adaptor-framework/accessibility/accessibility-bridge.h>
#include <dali/integration-api/events/key-event-integ.h>
#include <test-gesture-generator.h>
#include <functional>

using namespace Dali;
using namespace Dali::Ui;

void utc_dali_navigator_focus_accessibility_startup(void)
{
  test_return_value = TET_UNDEF;
}

void utc_dali_navigator_focus_accessibility_cleanup(void)
{
  test_return_value = TET_PASS;
}

namespace
{
void Advance(UiTestApplication& application)
{
  application.SendNotification();
  application.Render(500);
  application.SendNotification();
  application.Render(500);
}

// A layout page, so FocusManager::RequestFocus() delegates to its first focusable child.
View NewPage()
{
  return AbsoluteLayout::New();
}

TextButton AddButton(View parent)
{
  TextButton button = TextButton::New("Button");
  parent.Add(button);
  return button;
}

void PressReturn(UiTestApplication& application)
{
  Dali::Integration::KeyEvent keyDown(
    "Return", "", "", 0, 0, 100, Dali::Integration::KeyEvent::DOWN, "", "", Device::Class::NONE, Device::Subclass::NONE);
  application.ProcessEvent(keyDown);
  Dali::Integration::KeyEvent keyUp(
    "Return", "", "", 0, 0, 120, Dali::Integration::KeyEvent::UP, "", "", Device::Class::NONE, Device::Subclass::NONE);
  application.ProcessEvent(keyUp);
}

void PressEscape(UiTestApplication& application)
{
  Dali::Integration::KeyEvent keyDown(
    "Escape", "", "", 0, 0, 100, Dali::Integration::KeyEvent::DOWN, "", "", Device::Class::NONE, Device::Subclass::NONE);
  application.ProcessEvent(keyDown);
  Dali::Integration::KeyEvent keyUp(
    "Escape", "", "", 0, 0, 120, Dali::Integration::KeyEvent::UP, "", "", Device::Class::NONE, Device::Subclass::NONE);
  application.ProcessEvent(keyUp);
}

// Presses and releases a key; text is the string that the key types.
void PressKey(UiTestApplication& application, const char* name, const char* text = "")
{
  for(auto state : {Dali::Integration::KeyEvent::DOWN, Dali::Integration::KeyEvent::UP})
  {
    Dali::Integration::KeyEvent key(name, "", text, 0, 0, 100, state, "", "", Device::Class::KEYBOARD, Device::Subclass::NONE);
    application.ProcessEvent(key);
  }
}

// A Navigator of 200x200 at the top-left corner of the Window, so that taps can be aimed at its content.
Navigator NewPlacedNavigator(UiTestApplication& application)
{
  auto navigator = Navigator::New();
  navigator.SetPivot(Pivot::TOP_LEFT);
  navigator.SetParentOrigin(ParentOrigin::TOP_LEFT);
  navigator.SetRequestedWidth(200.0f);
  navigator.SetRequestedHeight(200.0f);
  application.GetScene().Add(navigator);
  return navigator;
}

// Lays the Navigator out and taps it; the time of each tap must be later than that of the one before.
void Tap(UiTestApplication& application, Navigator navigator, float x, float y)
{
  static uint32_t time = 0u;
  navigator.Measure(200, 200);
  navigator.Arrange(LayoutRect(0, 0, 200, 200));
  application.SendNotification();
  application.Render(500);
  application.SendNotification();
  application.Render(500);
  time += 1000u;
  TestGenerateTap(application, x, y, time);
}

// Focuses view and indicates it, which is the state FocusManager gives focus that keys move.
bool FocusByKey(View view)
{
  if(!FocusManager::Get().SetCurrentFocusView(view)) return false;
  Dali::Ui::Extension::View::SetState(GetImpl(view), ViewState::FOCUS_INDICATED, true);
  return true;
}

// Focuses view without indication, which is the state of focus that a tap gives.
bool FocusWithoutIndication(View view)
{
  if(!FocusManager::Get().SetCurrentFocusView(view)) return false;
  FocusManager::Get().ClearFocusIndication();
  return !view.GetState().Contains(ViewState::FOCUS_INDICATED);
}

bool IsIndicated(View view)
{
  return view.GetState().Contains(ViewState::FOCUS_INDICATED);
}

// Focuses view and presses a key that moves or starts focus: Navigator and FocusManager take the user for one who
// works with keys, so the focus is indicated, and so is focus that code gives after a focus gap.
bool FocusAsKeyUser(UiTestApplication& application, View view)
{
  if(!FocusManager::Get().SetCurrentFocusView(view)) return false;
  Dali::Integration::KeyEvent keyDown(
    "space", "", " ", 0, 0, 100, Dali::Integration::KeyEvent::DOWN, "", "", Device::Class::KEYBOARD, Device::Subclass::NONE);
  application.ProcessEvent(keyDown);
  return IsIndicated(view);
}

// A focus navigation fallback that, once, pushes page onto navigator, or posts dialog there, and keeps the focus where
// it is.
struct PushFallback
{
  void Navigate(View, FocusNavigationContext, FocusNavigationResult& result)
  {
    if(!done)
    {
      done = true;
      if(dialog)
      {
        dialog.Post(navigator);
      }
      else
      {
        navigator.Push(page, animated);
      }
    }
    result.Stay();
  }
  Navigator navigator;
  View      page;
  Dialog    dialog;
  bool      animated{false};
  bool      done{false};
};

// A focus navigation fallback that runs action once and keeps the focus where it is.
struct ActionFallback
{
  void Navigate(View, FocusNavigationContext, FocusNavigationResult& result)
  {
    if(action)
    {
      std::function<void()> once = std::move(action);
      action                     = {};
      once();
    }
    result.Stay();
  }
  std::function<void()> action;
};

// A View class that handles keys in its own function and has no handler at its signal.
class KeyViewImpl : public ViewImpl
{
public:
  static View New(unsigned& keys)
  {
    IntrusivePtr<KeyViewImpl> impl = new KeyViewImpl(keys);
    View                      view = View(*impl);
    impl->Initialize();
    return view;
  }

protected:
  explicit KeyViewImpl(unsigned& keys)
  : ViewImpl(),
    mKeys(keys)
  {
  }

  bool OnKeyEvent(const KeyEvent& event) override
  {
    if(event.GetState() == KeyEvent::DOWN) ++mKeys;
    return ViewImpl::OnKeyEvent(event);
  }

private:
  unsigned& mKeys;
};

// A list whose number of items the test sets; the first item that is bound is kept.
uint32_t         gListItemCount = 0u;
WeakHandle<View> gFirstListItem;

uint32_t ListItemCount()
{
  return gListItemCount;
}

void CreateListItem(Dali::Ui::Integration::ItemViewHolder& holder)
{
  TextButton item = TextButton::New("Item");
  item.SetRequestedWidth(200.0f);
  item.SetRequestedHeight(40.0f);
  holder.view = item;
}

void BindListItem(Dali::Ui::Integration::ItemViewHolder& holder)
{
  if(holder.position == 0u) gFirstListItem = holder.view;
}

Dali::Accessibility::Accessible* RootAccessible(UiTestApplication& application)
{
  return Dali::Accessibility::Accessible::Get(application.GetScene().GetRootLayer());
}

// The Screen Reader's navigation root of the main Window.
Dali::Accessibility::Accessible* DefaultLabel(UiTestApplication& application)
{
  return Dali::Integration::Accessibility::Bridge::GetCurrentBridge()->GetDefaultLabel(RootAccessible(application));
}

Dali::Accessibility::Accessible* AccessibleOf(Actor actor)
{
  return Dali::Accessibility::Accessible::Get(actor);
}

WeakHandle<Navigator> gPolicyNavigator;
WeakHandle<View>      gPolicyTarget;
WeakHandle<View>      gPolicyPage;

// When gPolicyTarget is about to take focus, disables it and starts a navigation:
// Push(gPolicyPage), or Pop() when no page is set.
bool ReentrantNavigationPolicy(const Dali::Ui::Extension::FocusIndicationContext& context)
{
  View target = gPolicyTarget.GetHandle();
  if(target && context.GetFocusedView() == target)
  {
    gPolicyTarget.Reset();
    target.SetEnabled(false);
    Navigator navigator = gPolicyNavigator.GetHandle();
    View      page      = gPolicyPage.GetHandle();
    if(navigator && page) navigator.Push(page, false);
    if(navigator && !page) navigator.Pop(false);
  }
  return Dali::Ui::Extension::FocusIndicationPolicy::Default(context);
}
} // namespace

int UtcDaliNavigatorFocusPushMovesFocusP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus    = FocusManager::Get();
  View       pageA    = NewPage();
  View       pageB    = NewPage();
  TextButton a1       = AddButton(pageA);
  TextButton b1       = AddButton(pageB);
  unsigned   a1Clicks = 0u;
  unsigned   b1Clicks = 0u;
  a1.ClickedSignal().Connect(&tracker, [&a1Clicks](View, InputEvent)
  { ++a1Clicks; });
  b1.ClickedSignal().Connect(&tracker, [&b1Clicks](View, InputEvent)
  { ++b1Clicks; });

  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusByKey(a1));
  navigator.Push(pageB, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
  DALI_TEST_CHECK(focus.GetCurrentFocusView(application.GetWindow()) == b1);

  // The execution key reaches the new page, not the button of the hidden page.
  application.SendNotification();
  application.Render();
  PressReturn(application);
  DALI_TEST_EQUALS(a1Clicks, 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(b1Clicks, 1u, TEST_LOCATION);
  END_TEST;
}

// A page moved from a Navigator where it still animates out takes the focus of the Navigator that pushes it.
int UtcDaliNavigatorFocusMovedPageTakesFocusP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              first  = Navigator::New();
  auto              second = Navigator::New();
  application.GetScene().Add(first);
  application.GetScene().Add(second);
  auto       focus = FocusManager::Get();
  View       base  = NewPage();
  View       page  = NewPage();
  View       other = NewPage();
  TextButton p1    = AddButton(page);
  TextButton o1    = AddButton(other);
  first.Push(base, false);
  first.Push(page, false);
  second.Push(other, false);
  DALI_TEST_CHECK(FocusByKey(o1));

  second.Push(first.Pop(true), false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == p1);
  END_TEST;
}

int UtcDaliNavigatorFocusPopRestoresSavedViewP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus = FocusManager::Get();
  View       pageA = NewPage();
  View       pageB = NewPage();
  TextButton a1    = AddButton(pageA);
  TextButton a2    = AddButton(pageA);
  TextButton b1    = AddButton(pageB);

  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusByKey(a2));
  navigator.Push(pageB, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
  navigator.Pop(false);
  // The View focused when the page was covered, not the page's first focusable View.
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a2);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() != a1);
  END_TEST;
}

int UtcDaliNavigatorFocusRestoreFallsBackP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              focus = FocusManager::Get();

  // The saved View is disabled, removed, or hidden while its page is covered.
  for(int mode = 0; mode < 3; ++mode)
  {
    auto navigator = Navigator::New();
    application.GetScene().Add(navigator);
    View       pageA = NewPage();
    View       pageB = NewPage();
    TextButton a1    = AddButton(pageA);
    TextButton a2    = AddButton(pageA);
    TextButton b1    = AddButton(pageB);

    navigator.Push(pageA, false);
    DALI_TEST_CHECK(FocusByKey(a2));
    navigator.Push(pageB, false);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
    if(mode == 0)
    {
      a2.SetEnabled(false);
    }
    else if(mode == 1)
    {
      pageA.Remove(a2);
    }
    else
    {
      a2.SetProperty(Actor::Property::VISIBLE, false);
    }
    navigator.Pop(false);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);
    application.GetScene().Remove(navigator);
  }
  END_TEST;
}

// A key user's focus that no View of the new current view takes is released, and comes back, with the key input,
// when the covered view is current again. Whether FocusManager indicates the returned focus is its decision and is
// not checked here; every step starts from indicated focus.
int UtcDaliNavigatorFocusClearedFocusReturnsP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus    = FocusManager::Get();
  auto       window   = application.GetWindow();
  View       pageA    = NewPage();
  TextButton a1       = AddButton(pageA);
  TextButton a2       = AddButton(pageA);
  unsigned   a2Clicks = 0u;
  a2.ClickedSignal().Connect(&tracker, [&a2Clicks](View, InputEvent)
  { ++a2Clicks; });
  navigator.Push(pageA, false);

  // A page without a focusable View.
  DALI_TEST_CHECK(FocusByKey(a2));
  navigator.Push(NewPage(), false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  navigator.Pop(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a2);
  application.SendNotification();
  application.Render();
  PressReturn(application);
  DALI_TEST_EQUALS(a2Clicks, 1u, TEST_LOCATION);

  // The content of a DialogContainer that takes no focus, with transitions: the focus is back when the pop starts.
  DALI_TEST_CHECK(FocusByKey(a2));
  auto container = DialogContainer::New();
  container.SetModalContent(View::New());
  navigator.PushModal(container, true);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  Advance(application);
  navigator.PopModal(true);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a2);
  Advance(application);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a2);

  // Under further views that take no focus, it comes back only when page A is current.
  DALI_TEST_CHECK(FocusByKey(a2));
  navigator.Push(NewPage(), false);
  navigator.Push(NewPage(), false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  navigator.Pop(false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  navigator.Pop(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a2);

  // The saved View can no longer take focus: the page's own target takes it.
  DALI_TEST_CHECK(FocusByKey(a2));
  navigator.Push(NewPage(), false);
  a2.SetEnabled(false);
  navigator.Pop(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);

  // While the Window has no platform focus the View is only stored; it is focused when the Window has it again.
  a2.SetEnabled(true);
  DALI_TEST_CHECK(FocusByKey(a2));
  navigator.Push(NewPage(), false);
  window.Lower();
  navigator.Pop(false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  window.Raise();
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a2);
  END_TEST;
}

// A covered view gets its focused View back also when that focus was not indicated: a user who touches gets no View
// focused in a Dialog, and has the focus in the same View as before when the Dialog has gone.
int UtcDaliNavigatorFocusGivenBackWithoutIndicationP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus  = FocusManager::Get();
  View       page   = NewPage();
  TextButton p1     = AddButton(page);
  TextButton p2     = AddButton(page);
  auto       dialog = Dialog::New();
  auto       db     = TextButton::New("Close");
  dialog.SetFooterView(db);
  DialogPostOptions options;
  options.SetAnimated(false);
  navigator.Push(page, false);

  DALI_TEST_CHECK(FocusWithoutIndication(p2));
  DALI_TEST_CHECK(dialog.Post(navigator, options));
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  dialog.Dismiss(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == p2);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() != p1);
  DALI_TEST_CHECK(!IsIndicated(p2));

  // Also when the application focused a View of the Dialog meanwhile, and at the start of an animated dismissal.
  DALI_TEST_CHECK(dialog.Post(navigator, options));
  DALI_TEST_CHECK(focus.SetCurrentFocusView(db));
  DALI_TEST_CHECK(!IsIndicated(db));
  dialog.Dismiss(true);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == p2);
  DALI_TEST_CHECK(!IsIndicated(p2));
  Advance(application);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == p2);
  END_TEST;
}

// A covered view gets its focused View back also after the user has touched the screen: a user who touches gets no
// View focused on its own, but the View that had the focus has it again.
int UtcDaliNavigatorFocusGivenBackAfterTouchP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = NewPlacedNavigator(application);
  auto              focus     = FocusManager::Get();
  View              pageA     = NewPage();
  View              pageB     = NewPage();
  View              empty     = NewPage();
  TextButton        a1        = AddButton(pageA);
  TextButton        a2        = AddButton(pageA);
  TextButton        b1        = AddButton(pageB);
  b1.SetLayoutParams(AbsoluteLayoutParams::New().SetBounds(LayoutRect(0.0f, 0.0f, 60.0f, 40.0f)));
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusAsKeyUser(application, a2));

  // The user touches an empty part of the covering page: its focus loses the indication.
  navigator.Push(pageB, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
  Tap(application, navigator, 150.0f, 150.0f);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
  DALI_TEST_CHECK(!IsIndicated(b1));
  navigator.Pop(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a2);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() != a1);
  DALI_TEST_CHECK(!IsIndicated(a2));

  // The covering page takes no focus, and the user touches it.
  DALI_TEST_CHECK(FocusAsKeyUser(application, a2));
  navigator.Push(empty, false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  Tap(application, navigator, 150.0f, 150.0f);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  navigator.Pop(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a2);
  END_TEST;
}

// A covered view gets its focused View back also when no View is focused: the application cleared the focus of the
// view that leaves, outside a Will callback.
int UtcDaliNavigatorFocusGivenBackWhenNothingFocusedP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus = FocusManager::Get();
  View       pageA = NewPage();
  View       pageB = NewPage();
  TextButton a1    = AddButton(pageA);
  TextButton a2    = AddButton(pageA);
  TextButton b1    = AddButton(pageB);
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusByKey(a2));
  navigator.Push(pageB, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);

  focus.ClearFocus(application.GetWindow());
  navigator.Pop(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a2);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() != a1);
  END_TEST;
}

// Focus that a Will callback clears stays cleared, although the revealed page remembers a View, and nothing brings
// it back later.
int UtcDaliNavigatorFocusWillClearStaysClearedP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              navigator = Navigator::New();
  navigator.SetPivot(Pivot::TOP_LEFT);
  navigator.SetParentOrigin(ParentOrigin::TOP_LEFT);
  navigator.SetRequestedWidth(200.0f);
  navigator.SetRequestedHeight(200.0f);
  application.GetScene().Add(navigator);
  auto       focus = FocusManager::Get();
  View       pageA = NewPage();
  View       pageB = NewPage();
  TextButton a1    = AddButton(pageA);
  TextButton b1    = AddButton(pageB);
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusAsKeyUser(application, a1));
  navigator.Push(pageB, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
  navigator.PageWillAppearSignal().Connect(&tracker, [&](Navigator, View appearing, bool)
  {
    if(appearing == pageA) focus.ClearFocus(application.GetWindow());
  });

  navigator.Pop(true);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  Advance(application);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  // Content that appears later takes no focus either.
  AddButton(pageA);
  navigator.Measure(200, 200);
  navigator.Arrange(LayoutRect(0, 0, 200, 200));
  Advance(application);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  END_TEST;
}

// FocusManager changes no focus while a FocusNavigationCallback runs. A Navigator operation called from one moves the
// focus, and its indication, when the events of that round have been processed: for a key, right after the key.
int UtcDaliNavigatorFocusFromNavigationCallbackP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = NewPlacedNavigator(application);
  auto              focus     = FocusManager::Get();
  auto              window    = application.GetWindow();
  View              pageA     = NewPage();
  View              pageB     = NewPage();
  View              pageC     = NewPage();
  TextButton        a1        = AddButton(pageA);
  TextButton        b1        = AddButton(pageB);
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusAsKeyUser(application, a1));

  // A key whose callback pushes a page.
  PushFallback byKey;
  byKey.navigator = navigator;
  byKey.page      = pageB;
  focus.SetFocusNavigationFallback(FocusNavigationCallback::New(&byKey, &PushFallback::Navigate));
  PressKey(application, "Right");
  DALI_TEST_CHECK(byKey.done);
  DALI_TEST_CHECK(navigator.GetCurrentView() == pageB);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
  DALI_TEST_CHECK(IsIndicated(b1));
  navigator.Pop(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);

  // A navigation that code starts, with an animated Push(): Navigator can neither move nor release the focus inside
  // the callback, and does it in the next round of events.
  PushFallback byCode;
  byCode.navigator = navigator;
  byCode.page      = pageB;
  byCode.animated  = true;
  focus.SetFocusNavigationFallback(FocusNavigationCallback::New(&byCode, &PushFallback::Navigate));
  focus.MoveFocus(window, FocusDirection::RIGHT);
  DALI_TEST_CHECK(byCode.done);
  DALI_TEST_CHECK(navigator.GetCurrentView() == pageB);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);
  application.SendNotification();
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
  DALI_TEST_CHECK(IsIndicated(b1));
  Advance(application);
  navigator.Pop(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);

  // A Dialog posted from the callback.
  auto       dialog = Dialog::New();
  View       body   = NewPage();
  TextButton d1     = AddButton(body);
  dialog.SetBodyView(body);
  PushFallback byDialog;
  byDialog.navigator = navigator;
  byDialog.dialog    = dialog;
  focus.SetFocusNavigationFallback(FocusNavigationCallback::New(&byDialog, &PushFallback::Navigate));
  PressKey(application, "Right");
  DALI_TEST_CHECK(byDialog.done);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == d1);
  DALI_TEST_CHECK(IsIndicated(d1));
  dialog.Dismiss(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);

  // A page without a View that takes focus: the focus is released after the key, and a View that appears later
  // gets it.
  PushFallback toEmpty;
  toEmpty.navigator = navigator;
  toEmpty.page      = pageC;
  focus.SetFocusNavigationFallback(FocusNavigationCallback::New(&toEmpty, &PushFallback::Navigate));
  PressKey(application, "Right");
  DALI_TEST_CHECK(toEmpty.done);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  TextButton c1 = AddButton(pageC);
  application.SendNotification();
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == c1);
  navigator.Pop(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);

  // A user who touches: the focus is released, and the covered page gets its View back.
  Tap(application, navigator, 150.0f, 150.0f);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);
  DALI_TEST_CHECK(!IsIndicated(a1));
  PushFallback byTouchUser;
  byTouchUser.navigator = navigator;
  byTouchUser.page      = pageB;
  focus.SetFocusNavigationFallback(FocusNavigationCallback::New(&byTouchUser, &PushFallback::Navigate));
  focus.MoveFocus(window, FocusDirection::RIGHT);
  DALI_TEST_CHECK(byTouchUser.done);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);
  application.SendNotification();
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  navigator.Pop(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);
  focus.SetFocusNavigationFallback({});
  END_TEST;
}

// An operation that a FocusNavigationCallback starts treats the focus like the same operation from any other place, right
// after the key: a page that leaves without a successor gives it up, a Dialog takes it from a View outside the Navigator
// and gives it back, Clear() does so too, and a View that is only the key-input target has that role again.
int UtcDaliNavigatorFocusFromNavigationCallbackReturnsP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = NewPlacedNavigator(application);
  auto              focus     = FocusManager::Get();
  TextButton        outside   = TextButton::New("Outside");
  application.GetScene().Add(outside);
  auto       dialog = Dialog::New();
  View       body   = NewPage();
  TextButton d1     = AddButton(body);
  dialog.SetBodyView(body);
  ActionFallback fallback;
  focus.SetFocusNavigationFallback(FocusNavigationCallback::New(&fallback, &ActionFallback::Navigate));
  for(bool animated : {false, true})
  {
    // The only page is popped. While it plays its transition, it has no focus any more.
    View       page = NewPage();
    TextButton p1   = AddButton(page);
    navigator.Push(page, false);
    DALI_TEST_CHECK(FocusAsKeyUser(application, p1));
    fallback.action = [&]()
    { navigator.Pop(animated); };
    PressKey(application, "Right");
    DALI_TEST_CHECK(!fallback.action);
    DALI_TEST_EQUALS(navigator.GetNavigationStackCount(), 0u, TEST_LOCATION);
    DALI_TEST_CHECK(!focus.GetCurrentFocusView());
    Advance(application);
    DALI_TEST_CHECK(!focus.GetCurrentFocusView());

    // A key on a View outside the Navigator opens a Dialog, which takes the focus, and a key in the Dialog closes it.
    DialogPostOptions options;
    options.SetAnimated(animated);
    for(bool clear : {false, true})
    {
      DALI_TEST_CHECK(FocusAsKeyUser(application, outside));
      fallback.action = [&]()
      { dialog.Post(navigator, options); };
      PressKey(application, "Right");
      DALI_TEST_CHECK(dialog.IsPosted());
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == d1);
      DALI_TEST_CHECK(IsIndicated(d1));
      Advance(application);
      fallback.action = [&]()
      {
        if(clear)
          navigator.Clear();
        else
          dialog.Dismiss(animated);
      };
      PressKey(application, "Right");
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);
      DALI_TEST_CHECK(IsIndicated(outside));
      Advance(application);
      DALI_TEST_CHECK(!dialog.IsPosted());
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);
    }

    // The callback replaces the Dialog by another one, by a page, or by nothing: the View outside has the focus again
    // when the last Dialog has left.
    auto       second = Dialog::New();
    View       body2  = NewPage();
    TextButton e1     = AddButton(body2);
    second.SetBodyView(body2);
    View over = NewPage();
    AddButton(over);
    for(int next : {0, 1, 2})
    {
      DALI_TEST_CHECK(FocusAsKeyUser(application, outside));
      DALI_TEST_CHECK(dialog.Post(navigator, options));
      Advance(application);
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == d1);
      fallback.action = [&]()
      {
        dialog.Dismiss(animated);
        if(next == 0) second.Post(navigator, options);
        if(next == 1) navigator.Push(over, animated);
        if(next == 2) navigator.Clear();
      };
      PressKey(application, "Right");
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == (next == 0 ? e1 : outside));
      Advance(application);
      second.Dismiss(animated);
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);
      DALI_TEST_CHECK(IsIndicated(outside));
      Advance(application);
      navigator.Clear();
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);
    }

    // The callback closes two Dialogs that took the focus from different Views outside: the View that had it last has it
    // again.
    TextButton other = TextButton::New("Other");
    application.GetScene().Add(other);
    DALI_TEST_CHECK(FocusAsKeyUser(application, outside));
    DALI_TEST_CHECK(dialog.Post(navigator, options));
    DALI_TEST_CHECK(FocusAsKeyUser(application, other));
    DALI_TEST_CHECK(second.Post(navigator, options));
    Advance(application);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == e1);
    fallback.action = [&]()
    {
      second.Dismiss(animated);
      dialog.Dismiss(animated);
    };
    PressKey(application, "Right");
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == other);
    Advance(application);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == other);
    application.GetScene().Remove(other);

    // The callback opens a modal View over another one that it has just opened: the lower one has the focus when the
    // upper one leaves, and the View outside when that one leaves as well.
    View       plain  = NewPage();
    TextButton plain1 = AddButton(plain);
    for(bool dialogAbove : {true, false})
    {
      DALI_TEST_CHECK(FocusAsKeyUser(application, outside));
      fallback.action = [&]()
      {
        dialog.Post(navigator, options);
        if(dialogAbove)
          second.Post(navigator, options);
        else
          navigator.PushModal(plain, animated);
      };
      PressKey(application, "Right");
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == (dialogAbove ? e1 : plain1));
      Advance(application);
      navigator.PopModal(animated);
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == d1);
      DALI_TEST_CHECK(IsIndicated(d1));
      Advance(application);
      navigator.PopModal(animated);
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);
      DALI_TEST_CHECK(IsIndicated(outside));
      Advance(application);
    }

    // The callback opens the Dialog and changes the page below it: the Dialog gets the focus, and the page that is
    // revealed later its own.
    View       below  = NewPage();
    TextButton below1 = AddButton(below);
    View       next   = NewPage();
    TextButton next1  = AddButton(next);
    navigator.Push(below, false);
    DALI_TEST_CHECK(FocusAsKeyUser(application, below1));
    fallback.action = [&]()
    {
      dialog.Post(navigator, options);
      navigator.Push(next, animated);
    };
    PressKey(application, "Right");
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == d1);
    DALI_TEST_CHECK(IsIndicated(d1));
    Advance(application);
    dialog.Dismiss(false);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == next1);
    navigator.Pop(false);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == below1);
    navigator.Clear();

    // A page is revealed that has a button, but whose keys another View handles as the key-input target.
    View player     = NewPage();
    View playerView = View::New();
    AddButton(player);
    player.Add(playerView);
    View       list = NewPage();
    TextButton l1   = AddButton(list);
    navigator.Push(player, false);
    focus.ClearFocus();
    DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::SetKeyInputTarget(playerView));
    navigator.Push(list, false);
    DALI_TEST_CHECK(!Dali::Ui::Extension::FocusManager::IsKeyInputTarget(playerView));
    DALI_TEST_CHECK(FocusAsKeyUser(application, l1));
    fallback.action = [&]()
    { navigator.Pop(animated); };
    PressKey(application, "Right");
    DALI_TEST_CHECK(navigator.GetCurrentView() == player);
    DALI_TEST_CHECK(!focus.GetCurrentFocusView());
    DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::IsKeyInputTarget(playerView));
    Advance(application);
    navigator.Clear();
  }
  focus.SetFocusNavigationFallback({});
  END_TEST;
}

// A page can be current for a moment only, too short to get its focus: a FocusNavigationCallback replaces a detail page
// by the next one, where FocusManager moves no focus, or the page is still loading when it is covered again. The View
// that the user left there, and the View that handled its keys, have their role again when the page is current later.
int UtcDaliNavigatorFocusReplacedPageP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto           focus = FocusManager::Get();
  ActionFallback fallback;
  focus.SetFocusNavigationFallback(FocusNavigationCallback::New(&fallback, &ActionFallback::Navigate));
  for(bool animated : {false, true})
  {
    for(bool loading : {false, true})
    {
      View       list    = NewPage();
      View       first   = NewPage();
      View       second  = NewPage();
      TextButton l1      = AddButton(list);
      TextButton l2      = AddButton(list);
      TextButton f1      = AddButton(first);
      TextButton s1      = AddButton(second);
      View       handler = View::New();
      list.Add(handler);
      navigator.Push(list, false);
      application.SendNotification();
      application.Render();
      DALI_TEST_CHECK(FocusAsKeyUser(application, l2));
      if(!loading)
      {
        DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::SetKeyInputTarget(handler));
      }
      navigator.Push(first, animated);
      Advance(application);
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == f1);

      if(loading)
      {
        l1.SetEnabled(false);
        l2.SetEnabled(false);
        navigator.Pop(animated);
        Advance(application);
        DALI_TEST_CHECK(!focus.GetCurrentFocusView());
        navigator.Push(second, animated);
        l1.SetEnabled(true);
        l2.SetEnabled(true);
      }
      else
      {
        fallback.action = [&]()
        {
          navigator.Pop(false);
          navigator.Push(second, animated);
        };
        PressKey(application, "Right");
        DALI_TEST_CHECK(!fallback.action);
      }
      DALI_TEST_CHECK(navigator.GetCurrentView() == second);
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == s1);
      Advance(application);
      navigator.Pop(animated);
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == l2);
      // A focused View that does not get the keys is not indicated.
      DALI_TEST_CHECK(IsIndicated(l2) == loading);
      DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::IsKeyInputTarget(loading ? View(l2) : handler));
      Advance(application);
      navigator.Clear();
    }
  }
  focus.SetFocusNavigationFallback({});
  END_TEST;
}

// Focus that was being given back finds no View to take it: the Window's key input, which Navigator does not own,
// stays where it is.
int UtcDaliNavigatorFocusClearedFocusReturnKeepsOutsideKeyInputTargetP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto focus   = FocusManager::Get();
  View outside = View::New();
  application.GetScene().Add(outside);
  View       pageA = NewPage();
  TextButton a1    = AddButton(pageA);
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusByKey(a1));
  navigator.Push(NewPage(), false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  application.SendNotification();
  application.Render();
  DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::SetKeyInputTarget(outside));
  a1.SetEnabled(false);
  navigator.Pop(false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::IsKeyInputTarget(outside));
  END_TEST;
}

// Focus that the application placed elsewhere wins over the focus that Navigator would give back, and the record
// ends: later the page is focused like a view that remembers nothing.
int UtcDaliNavigatorFocusClearedFocusRecordEndsP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = NewPlacedNavigator(application);
  auto              focus     = FocusManager::Get();
  TextButton        outside   = TextButton::New("Outside");
  application.GetScene().Add(outside);
  View       pageA = NewPage();
  TextButton a1    = AddButton(pageA);
  TextButton a2    = AddButton(pageA);
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusByKey(a2));
  navigator.Push(NewPage(), false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  DALI_TEST_CHECK(focus.SetCurrentFocusView(outside));
  navigator.Pop(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);
  navigator.Push(NewPage(), false);
  navigator.Pop(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);

  // Without focus in the Window, a key user gets the first View of the page, not the one that was remembered once.
  focus.ClearFocus(application.GetWindow());
  navigator.Push(NewPage(), false);
  navigator.Pop(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() != a2);

  // And a user who touches gets nothing.
  focus.ClearFocus(application.GetWindow());
  Tap(application, navigator, 150.0f, 150.0f);
  navigator.Push(NewPage(), false);
  navigator.Pop(false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  END_TEST;
}

// With a focus indication policy that indicates every focus, the returned focus is indicated, so Navigator goes on
// moving it: it comes back after every round trip.
int UtcDaliNavigatorFocusClearedFocusReturnsIndicatedByPolicyP(void)
{
  Components::UiConfig config = Components::UiConfig::New();
  GetImpl(config).SetFocusIndicationPolicy(&Dali::Ui::Extension::FocusIndicationPolicy::FollowFocus);
  UiTestApplication application(config);
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus = FocusManager::Get();
  View       pageA = NewPage();
  TextButton a1    = AddButton(pageA);
  navigator.Push(pageA, false);

  DALI_TEST_CHECK(focus.SetCurrentFocusView(a1));
  DALI_TEST_CHECK(a1.GetState().Contains(ViewState::FOCUS_INDICATED));
  for(int round = 0; round < 2; ++round)
  {
    navigator.Push(NewPage(), false);
    DALI_TEST_CHECK(!focus.GetCurrentFocusView());
    navigator.Pop(false);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);
    DALI_TEST_CHECK(a1.GetState().Contains(ViewState::FOCUS_INDICATED));
  }
  END_TEST;
}

// A user who works with keys gets focus in every view that becomes current, also after a view that has no View to
// take it.
int UtcDaliNavigatorFocusKeyUserAfterEmptyPageP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus = FocusManager::Get();
  View       pageA = NewPage();
  View       empty = NewPage();
  View       pageC = NewPage();
  TextButton a1    = AddButton(pageA);
  TextButton c1    = AddButton(pageC);
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusAsKeyUser(application, a1));

  navigator.Push(empty, false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  // The next view gets the focus when its transition starts, indicated as FocusManager decides for a key user.
  navigator.Push(pageC, true);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == c1);
  DALI_TEST_CHECK(IsIndicated(c1));
  Advance(application);
  navigator.Pop(false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  navigator.Pop(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);
  DALI_TEST_CHECK(IsIndicated(a1));
  END_TEST;
}

// A Dialog posted over a page without focus, such as a page that is still loading, takes the focus of a key user.
int UtcDaliNavigatorFocusKeyUserDialogOverEmptyPageP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus   = FocusManager::Get();
  View       pageA   = NewPage();
  View       loading = NewPage();
  TextButton a1      = AddButton(pageA);
  auto       dialog  = Dialog::New();
  auto       retry   = TextButton::New("Retry");
  dialog.SetFooterView(retry);
  unsigned clicks = 0u;
  retry.ClickedSignal().Connect(&tracker, [&clicks](View, InputEvent)
  { ++clicks; });
  DialogPostOptions options;
  options.SetAnimated(false);
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusAsKeyUser(application, a1));
  navigator.Push(loading, false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());

  DALI_TEST_CHECK(dialog.Post(navigator, options));
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == retry);
  DALI_TEST_CHECK(IsIndicated(retry));
  application.SendNotification();
  application.Render();
  PressReturn(application);
  DALI_TEST_EQUALS(clicks, 1u, TEST_LOCATION);

  // The page under the Dialog still takes none, and the first page gets its View back.
  dialog.Dismiss(false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  navigator.Pop(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);
  END_TEST;
}

// A key user whose focus leaves the Window with the views that Clear(), or Pop() of the last page, removes gets focus
// in the next view that is pushed. A user who has touched meanwhile gets none.
int UtcDaliNavigatorFocusKeyUserClearPushP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = NewPlacedNavigator(application);
  auto              focus     = FocusManager::Get();
  View              pageA     = NewPage();
  View              home      = NewPage();
  View              pageB     = NewPage();
  View              pageC     = NewPage();
  TextButton        a1        = AddButton(pageA);
  TextButton        h1        = AddButton(home);
  TextButton        b1        = AddButton(pageB);
  TextButton        c1        = AddButton(pageC);
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusAsKeyUser(application, a1));

  navigator.Clear();
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  navigator.Push(home, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == h1);
  DALI_TEST_CHECK(IsIndicated(h1));

  navigator.Pop(false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  DALI_TEST_EQUALS(navigator.GetNavigationStackCount(), 0u, TEST_LOCATION);
  navigator.Push(pageB, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);

  b1.SetLayoutParams(AbsoluteLayoutParams::New().SetBounds(LayoutRect(0.0f, 0.0f, 60.0f, 40.0f)));
  Tap(application, navigator, 150.0f, 150.0f);
  navigator.Clear();
  navigator.Push(pageC, false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  DALI_TEST_CHECK(focus.SetCurrentFocusView(c1));
  END_TEST;
}

// A touch ends key use: the next view gets no focus on its own. The first page still gets its View back.
int UtcDaliNavigatorFocusKeyUserTouchEndsItP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = Navigator::New();
  navigator.SetPivot(Pivot::TOP_LEFT);
  navigator.SetParentOrigin(ParentOrigin::TOP_LEFT);
  navigator.SetRequestedWidth(200.0f);
  navigator.SetRequestedHeight(200.0f);
  application.GetScene().Add(navigator);
  auto       focus = FocusManager::Get();
  View       pageA = NewPage();
  View       empty = NewPage();
  View       pageC = NewPage();
  TextButton a1    = AddButton(pageA);
  AddButton(pageC);
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusAsKeyUser(application, a1));
  navigator.Push(empty, false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());

  navigator.Measure(200, 200);
  navigator.Arrange(LayoutRect(0, 0, 200, 200));
  Advance(application);
  TestGenerateTap(application, 100.0f, 100.0f, 100u);
  navigator.Push(pageC, false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  navigator.Pop(false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  navigator.Pop(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);
  DALI_TEST_CHECK(!IsIndicated(a1));
  END_TEST;
}

// The focus changes once per operation for a key user, and not at all while no View is focused.
int UtcDaliNavigatorFocusChangesOncePerOperationP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto        focus = FocusManager::Get();
  View        pageA = NewPage();
  View        pageB = NewPage();
  TextButton  a1    = AddButton(pageA);
  TextButton  b1    = AddButton(pageB);
  std::string log;
  auto        name = [&](View view) -> std::string
  {
    if(view == a1) return "a1";
    if(view == b1) return "b1";
    return view ? "other" : "none";
  };
  focus.FocusChangedSignal().Connect(&tracker, [&](View from, View to)
  { log += std::string(name(from)) + ">" + name(to) + " "; });
  navigator.Push(pageA, false);

  navigator.Push(pageB, true);
  Advance(application);
  navigator.Pop(true);
  Advance(application);
  DALI_TEST_EQUALS(log, std::string(""), TEST_LOCATION);

  DALI_TEST_CHECK(FocusAsKeyUser(application, a1));
  log.clear();
  navigator.Push(pageB, true);
  Advance(application);
  navigator.Pop(true);
  Advance(application);
  DALI_TEST_EQUALS(log, std::string("a1>b1 b1>a1 "), TEST_LOCATION);
  END_TEST;
}

// The focus is often gone before the navigation starts: the click handler disables its button, replaces the content
// of the page by a progress indicator, or removes the item that was pressed. A user who pressed the button with a
// key still gets the focus in the view that the handler opens. A user who tapped it gets none.
int UtcDaliNavigatorFocusKeyUserLostFocusBeforeP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              focus = FocusManager::Get();
  for(int flow = 0; flow < 3; ++flow)
  {
    for(bool byKey : {true, false})
    {
      ConnectionTracker tracker;
      auto              navigator = NewPlacedNavigator(application);
      View              pageA     = NewPage();
      View              pageB     = NewPage();
      TextButton        a1        = AddButton(pageA);
      TextButton        b1        = AddButton(pageB);
      a1.SetLayoutParams(AbsoluteLayoutParams::New().SetBounds(LayoutRect(0.0f, 0.0f, 100.0f, 100.0f)));
      auto dialog = Dialog::New();
      auto db     = TextButton::New("Close");
      dialog.SetFooterView(db);
      DialogPostOptions options;
      options.SetAnimated(false);
      a1.ClickedSignal().Connect(&tracker, [&](View, InputEvent)
      {
        if(flow == 0) a1.SetEnabled(false);
        if(flow >= 1) a1.Unparent();
        if(flow == 1) pageA.Add(View::New());
        if(flow == 2)
        {
          dialog.Post(navigator, options);
        }
        else
        {
          navigator.Push(pageB, false);
        }
      });
      navigator.Push(pageA, false);
      if(byKey)
      {
        DALI_TEST_CHECK(FocusAsKeyUser(application, a1));
        PressReturn(application);
      }
      else
      {
        Tap(application, navigator, 50.0f, 50.0f);
      }
      DALI_TEST_CHECK(navigator.GetCurrentView() != pageA);
      View expected = byKey ? View(flow == 2 ? db : b1) : View();
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == expected);
      if(expected)
      {
        DALI_TEST_CHECK(IsIndicated(expected));
      }

      if(dialog.IsPosted()) dialog.Dismiss(false);
      focus.ClearFocus(application.GetWindow());
      application.GetScene().Remove(navigator);
    }
  }
  END_TEST;
}

// A user who presses keys on a page without a View that takes focus, such as a start page, works with keys: the page
// that follows gets the focus. A touch in between ends that.
int UtcDaliNavigatorFocusKeyUserNothingFocusedP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              focus = FocusManager::Get();
  for(int mode = 0; mode < 3; ++mode)
  {
    auto       navigator = NewPlacedNavigator(application);
    View       splash    = NewPage();
    View       home      = NewPage();
    TextButton h1        = AddButton(home);
    navigator.Push(splash, false);
    DALI_TEST_CHECK(!focus.GetCurrentFocusView());

    PressKey(application, mode == 1 ? "Return" : "Down");
    if(mode == 2) Tap(application, navigator, 150.0f, 150.0f);
    navigator.Push(home, true);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == (mode == 2 ? View() : View(h1)));
    Advance(application);
    focus.ClearFocus(application.GetWindow());
    application.GetScene().Remove(navigator);
  }
  END_TEST;
}

// Every Navigator of the Window knows a key user: an inner Navigator shows a page without focus, and the page that
// the outer one pushes then gets the focus.
int UtcDaliNavigatorFocusKeyUserNestedP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              outer = Navigator::New();
  application.GetScene().Add(outer);
  auto       focus = FocusManager::Get();
  View       tabs  = NewPage();
  Navigator  inner = Navigator::New();
  View       list  = NewPage();
  View       wait  = NewPage();
  View       pageB = NewPage();
  TextButton l1    = AddButton(list);
  TextButton b1    = AddButton(pageB);
  tabs.Add(inner);
  outer.Push(tabs, false);
  inner.Push(list, false);
  DALI_TEST_CHECK(FocusAsKeyUser(application, l1));

  inner.Push(wait, false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  outer.Push(pageB, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
  DALI_TEST_CHECK(IsIndicated(b1));
  END_TEST;
}

// Keys in a text field are typing, also Return: a user who tapped a field and submits it from the keyboard on the
// screen is not taken for a key user, so no field of the next page is focused and no input method opens. A field whose
// focus is indicated belongs to a key user.
int UtcDaliNavigatorFocusTypingIsNoKeyUserP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              navigator = NewPlacedNavigator(application);
  auto              focus     = FocusManager::Get();
  View              pageA     = NewPage();
  View              result    = NewPage();
  InputField        field     = InputField::New();
  InputField        second    = InputField::New();
  field.SetLayoutParams(AbsoluteLayoutParams::New().SetBounds(LayoutRect(0.0f, 0.0f, 150.0f, 40.0f)));
  second.SetLayoutParams(AbsoluteLayoutParams::New().SetBounds(LayoutRect(0.0f, 0.0f, 150.0f, 40.0f)));
  pageA.Add(field);
  result.Add(second);
  field.KeyEventSignal().Connect(&tracker, [&](View, KeyEvent event)
  {
    if(event.GetState() != KeyEvent::DOWN || event.GetKeyName() != "Return" || result.GetParent()) return false;
    navigator.Push(result, false);
    return true;
  });
  navigator.Push(pageA, false);

  Tap(application, navigator, 20.0f, 20.0f);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == field);
  DALI_TEST_CHECK(!IsIndicated(field));
  PressKey(application, "a", "a");
  PressKey(application, "Return");
  DALI_TEST_CHECK(navigator.GetCurrentView() == result);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());

  navigator.Pop(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == field);
  DALI_TEST_CHECK(FocusByKey(field));
  PressKey(application, "Return");
  DALI_TEST_CHECK(navigator.GetCurrentView() == result);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == second);
  END_TEST;
}

// A key that the filter of a transition dropped tells nothing about the user. The same key at another time does.
int UtcDaliNavigatorFocusDroppedKeyIsNoKeyUserP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  application.GetScene().SetGeometryHittestEnabled(true);
  auto navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus = FocusManager::Get();
  View       pageA = NewPage();
  View       pageB = NewPage();
  View       pageC = NewPage();
  TextButton c1    = AddButton(pageC);
  navigator.Push(pageA, false);

  navigator.Push(pageB, true);
  application.SendNotification();
  application.Render(100);
  application.SendNotification();
  PressKey(application, "Down");
  Advance(application);
  navigator.Push(pageC, false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());

  navigator.Pop(false);
  PressKey(application, "Down");
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  navigator.Push(pageC, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == c1);
  END_TEST;
}

// Only a key that somebody can work with here tells about the user: not one that the application takes in the
// intercept signal of the Scene, not one that the transition of another Navigator drops, and not a release alone, whose
// press went elsewhere.
int UtcDaliNavigatorFocusUnseenKeyIsNoKeyUserP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  application.GetScene().SetGeometryHittestEnabled(true);
  auto focus = FocusManager::Get();
  enum Unseen
  {
    INTERCEPTED,
    DROPPED_BY_OTHER,
    RELEASE,
    NONE
  };
  for(auto unseen : {INTERCEPTED, DROPPED_BY_OTHER, RELEASE, NONE})
  {
    ConnectionTracker tracker;
    auto              navigator = Navigator::New();
    auto              other     = Navigator::New();
    application.GetScene().Add(navigator);
    application.GetScene().Add(other);
    View       page = NewPage();
    TextButton p1   = AddButton(page);
    navigator.Push(NewPage(), false);
    other.Push(NewPage(), false);
    Tap(application, navigator, 300.0f, 600.0f);
    if(unseen == INTERCEPTED)
    {
      application.GetScene().InterceptKeyEventSignal().Connect(&tracker, [](Dali::KeyEvent)
      { return true; });
    }
    if(unseen == DROPPED_BY_OTHER)
    {
      other.Push(NewPage(), true);
      application.SendNotification();
      application.Render(100);
    }

    if(unseen == RELEASE)
    {
      Dali::Integration::KeyEvent release(
        "Return", "", "", 0, 0, 100, Dali::Integration::KeyEvent::UP, "", "", Device::Class::KEYBOARD, Device::Subclass::NONE);
      application.ProcessEvent(release);
    }
    else
    {
      PressKey(application, "Down");
      PressKey(application, "Return");
    }
    Advance(application);
    navigator.Push(page, false);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == (unseen == NONE ? View(p1) : View()));
    application.GetScene().Remove(navigator);
    application.GetScene().Remove(other);
  }
  END_TEST;
}

// A field checks its text when the user leaves it with a key, and opens a message. The user finds the focus in the message,
// with its ring, and then in the field that the key has moved to.
int UtcDaliNavigatorFocusMessageFromFieldLeftByKeyP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  application.GetScene().SetGeometryHittestEnabled(true);
  auto focus = FocusManager::Get();
  for(bool animated : {false, true})
  {
    ConnectionTracker tracker;
    auto              navigator = Navigator::New();
    application.GetScene().Add(navigator);
    View       form    = NewPage();
    View       body    = NewPage();
    TextButton field   = AddButton(form);
    TextButton next    = AddButton(form);
    TextButton ok      = AddButton(body);
    auto       message = Dialog::New();
    message.SetBodyView(body);
    field.SetProperty(View::Property::RIGHT_FOCUSABLE_VIEW_ID, next.GetProperty<int>(Actor::Property::ID));
    navigator.Push(form, false);
    DALI_TEST_CHECK(FocusAsKeyUser(application, field));
    bool open = true;
    field.FocusChangedSignal().Connect(&tracker, [&](View, bool gained)
    {
      if(gained || !open) return;
      open = false;
      DialogPostOptions options;
      options.SetAnimated(animated);
      message.Post(navigator, options);
    });
    PressKey(application, "Right");
    DALI_TEST_CHECK(message.IsPosted());
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == ok);
    DALI_TEST_CHECK(IsIndicated(ok));
    Advance(application);
    message.Dismiss(animated);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == next);
    DALI_TEST_CHECK(IsIndicated(next));
    Advance(application);
    application.GetScene().Remove(navigator);
  }
  END_TEST;
}

// A key that somebody takes tells nothing about the user either before it is released, or when another key follows it in
// the same round of events, as from a scanner whose first key starts the input.
int UtcDaliNavigatorFocusUnseenKeyBeforeAnotherP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  application.GetScene().SetGeometryHittestEnabled(true);
  auto focus = FocusManager::Get();
  for(bool taken : {true, false})
  {
    for(bool another : {false, true})
    {
      ConnectionTracker tracker;
      auto              navigator = NewPlacedNavigator(application);
      View              page      = NewPage();
      TextButton        p1        = AddButton(page);
      navigator.Push(NewPage(), false);
      Tap(application, navigator, 190.0f, 190.0f);
      application.GetScene().InterceptKeyEventSignal().Connect(&tracker, [taken](Dali::KeyEvent event)
      { return taken && event.GetKeyName() == "Down"; });
      for(const char* name : {"Down", "1"})
      {
        Dali::Integration::KeyEvent key(
          name, "", "", 0, 0, 100, Dali::Integration::KeyEvent::DOWN, "", "", Device::Class::KEYBOARD, Device::Subclass::NONE);
        application.GetCore().QueueEvent(key);
        if(!another) break;
      }
      application.SendNotification();
      navigator.Push(page, false);
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == (taken ? View() : View(p1)));
      application.GetScene().Remove(navigator);
    }
  }

  // What is known of a user who works with keys stays known.
  ConnectionTracker tracker;
  auto              navigator = Navigator::New();
  View              page      = NewPage();
  TextButton        p1        = AddButton(page);
  application.GetScene().Add(navigator);
  navigator.Push(NewPage(), false);
  PressKey(application, "Down");
  application.GetScene().InterceptKeyEventSignal().Connect(&tracker, [](Dali::KeyEvent)
  { return true; });
  PressKey(application, "Down");
  navigator.Push(page, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == p1);
  END_TEST;
}

// The first key of a user who works with keys can open a view already when it goes down, before the key has been delivered
// to every View: that view has the focus, like every view that a later key opens.
int UtcDaliNavigatorFocusFirstKeyOpensViewP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  application.GetScene().SetGeometryHittestEnabled(true);
  auto focus = FocusManager::Get();
  for(const char* key : {"Return", "Right"})
  {
    for(bool opensDialog : {false, true})
    {
      ConnectionTracker tracker;
      auto              navigator = NewPlacedNavigator(application);
      View              list      = NewPage();
      View              item      = View::New();
      item.SetFocusable(true);
      list.Add(item);
      View       detail  = NewPage();
      TextButton d1      = AddButton(detail);
      View       body    = NewPage();
      TextButton confirm = AddButton(body);
      auto       dialog  = Dialog::New();
      dialog.SetBodyView(body);
      item.KeyEventSignal().Connect(&tracker, [&](View, KeyEvent event)
      {
        if(event.GetState() != KeyEvent::DOWN || event.GetKeyName() != key) return false;
        if(opensDialog)
          dialog.Post(navigator);
        else
          navigator.Push(detail, true);
        return true;
      });
      navigator.Push(list, false);
      Tap(application, navigator, 190.0f, 190.0f);
      DALI_TEST_CHECK(focus.SetCurrentFocusView(item));
      DALI_TEST_CHECK(!IsIndicated(item));

      PressKey(application, key);
      Advance(application);
      DALI_TEST_CHECK(navigator.GetCurrentView() != list);
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == (opensDialog ? confirm : d1));
      navigator.NavigateBack();
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == item);
      application.GetScene().Remove(navigator);
    }
  }
  END_TEST;
}

// The keys that Navigator takes away from a View go on from the current view until a View gets them: to the handlers of that
// view, of its Navigator, of every View around it and of the Window. So one handler around a Navigator serves all pages.
// The Navigator is not focused for that, and nothing is left behind. Before that keys reach the Window only, as in an
// application without Navigator.
int UtcDaliNavigatorKeysGoOnFromCurrentViewP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  application.GetScene().SetGeometryHittestEnabled(true);
  ConnectionTracker tracker;
  auto              focus = FocusManager::Get();
  View              root  = NewPage();
  application.GetScene().Add(root);
  auto outer = Navigator::New();
  root.Add(outer);
  View tabPage = NewPage();
  auto inner   = Navigator::New();
  tabPage.Add(inner);
  View        list   = NewPage();
  View        detail = NewPage();
  TextButton  l1     = AddButton(list);
  TextButton  d1     = AddButton(detail);
  std::string order;
  std::string released;
  View        consume;   // The View whose handler consumes the keys.
  View        moves;     // The View whose handler moves it into elsewhere.
  View        elsewhere = NewPage();
  bool        unparent  = false;
  bool        handles   = false; // Whether detail is the key-input target.
  unsigned    changes   = 0u;
  auto        isFocused = [](View view)
  { return view.GetState().Contains(ViewState::FOCUSED); };
  auto note = [&](View view, const char* who)
  {
    view.KeyEventSignal().Connect(&tracker, [&, who](View current, KeyEvent event)
    {
      const bool down = event.GetState() == KeyEvent::DOWN;
      (down ? order : released) += who;
      DALI_TEST_CHECK(isFocused(current) == (handles && current == detail));
      if(down && unparent && current == root) outer.Unparent();
      if(down && moves && current == moves) elsewhere.Add(current);
      return consume && current == consume;
    });
  };
  note(list, "l");
  note(detail, "d");
  note(inner, "i");
  note(tabPage, "t");
  note(outer, "o");
  note(root, "r");
  for(View navigator : {View(inner), View(outer)})
  {
    navigator.FocusChangedSignal().Connect(&tracker, [&changes](View, bool)
    { ++changes; });
  }
  auto passesOn = [&]()
  {
    return Dali::Ui::Extension::FocusManager::IsKeyInputTarget(inner) ||
           Dali::Ui::Extension::FocusManager::IsKeyInputTarget(outer);
  };
  application.GetWindow().KeyEventSignal().Connect(&tracker, [&](Window, KeyEvent event)
  {
    (event.GetState() == KeyEvent::DOWN ? order : released) += "w";
    DALI_TEST_CHECK(!passesOn());
  });
  auto sent = [&](const char* name)
  {
    order.clear();
    released.clear();
    PressKey(application, name);
    DALI_TEST_CHECK(!passesOn());
    DALI_TEST_EQUALS(changes, 0u, TEST_LOCATION);
    // The release takes the way of the press, unless a handler has changed that way.
    if(!unparent && !moves) DALI_TEST_EQUALS(released, order, TEST_LOCATION);
    return order;
  };

  // No View has had the keys yet.
  inner.Push(list, false);
  outer.Push(tabPage, false);
  DALI_TEST_EQUALS(sent("XF86Back"), std::string("w"), TEST_LOCATION);
  inner.Push(detail, false);
  DALI_TEST_EQUALS(sent("XF86Back"), std::string("w"), TEST_LOCATION);
  inner.Pop(false);

  // The View that a user has touched has them, and loses them with its page, in the transition already.
  DALI_TEST_CHECK(FocusWithoutIndication(l1));
  DALI_TEST_EQUALS(sent("XF86Back"), std::string("litorw"), TEST_LOCATION);
  inner.Push(detail, true);
  application.SendNotification();
  application.Render(100);
  application.SendNotification();
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  DALI_TEST_EQUALS(sent("XF86Back"), std::string("ditorw"), TEST_LOCATION);
  Advance(application);
  DALI_TEST_EQUALS(sent("XF86Back"), std::string("ditorw"), TEST_LOCATION);

  // A handler consumes the key as usual.
  consume = root;
  DALI_TEST_EQUALS(sent("XF86Back"), std::string("ditor"), TEST_LOCATION);
  consume = detail;
  DALI_TEST_EQUALS(sent("XF86Back"), std::string("d"), TEST_LOCATION);
  consume.Reset();

  // A Dialog covers the page with the inner Navigator: the keys go on from the outer one, and from the inner one again when
  // the Dialog has left. In a DialogContainer the handlers of its content come first.
  auto dialog = Dialog::New();
  dialog.SetBodyView(NewPage());
  dialog.Post(outer);
  Advance(application);
  DALI_TEST_EQUALS(sent("XF86Back"), std::string("orw"), TEST_LOCATION);
  dialog.Dismiss(false);
  DALI_TEST_EQUALS(sent("XF86Back"), std::string("ditorw"), TEST_LOCATION);
  auto container = DialogContainer::New();
  View content   = NewPage();
  container.SetModalContent(content);
  note(container, "c");
  note(content, "m");
  outer.PushModal(container, false);
  DALI_TEST_EQUALS(sent("XF86Back"), std::string("mcorw"), TEST_LOCATION);

  // A view that dispatches no key events gets none, nor does any View inside it.
  container.SetProperty(View::Property::DISPATCH_KEY_EVENTS, false);
  DALI_TEST_EQUALS(sent("XF86Back"), std::string("orw"), TEST_LOCATION);
  outer.PopModal(false);
  detail.SetProperty(View::Property::DISPATCH_KEY_EVENTS, false);
  DALI_TEST_EQUALS(sent("XF86Back"), std::string("itorw"), TEST_LOCATION);
  detail.SetProperty(View::Property::DISPATCH_KEY_EVENTS, true);

  // A Navigator that is hidden passes nothing on.
  inner.SetVisible(false);
  DALI_TEST_EQUALS(sent("XF86Back"), std::string("torw"), TEST_LOCATION);
  inner.SetVisible(true);
  DALI_TEST_EQUALS(sent("XF86Back"), std::string("ditorw"), TEST_LOCATION);

  // A key that somebody takes before it is delivered leaves nothing behind either, also not for a key that comes in the same
  // round of events and is not passed on.
  {
    ConnectionTracker interceptor;
    application.GetScene().InterceptKeyEventSignal().Connect(&interceptor, [](Dali::KeyEvent event)
    { return event.GetKeyName() == "XF86Menu"; });
    DALI_TEST_EQUALS(sent("XF86Menu"), std::string(), TEST_LOCATION);
    for(const char* name : {"XF86Menu", "Return"})
    {
      Dali::Integration::KeyEvent key(
        name, "", "", 0, 0, 100, Dali::Integration::KeyEvent::DOWN, "", "", Device::Class::KEYBOARD, Device::Subclass::NONE);
      application.GetCore().QueueEvent(key);
    }
    application.SendNotification();
    DALI_TEST_EQUALS(order, std::string("w"), TEST_LOCATION);
    DALI_TEST_CHECK(!passesOn());
  }

  // A handler can take the Navigator out of the Window.
  unparent = true;
  DALI_TEST_EQUALS(sent("XF86Back"), std::string("ditorw"), TEST_LOCATION);
  DALI_TEST_EQUALS(released, std::string("w"), TEST_LOCATION);
  DALI_TEST_CHECK(!outer.IsConnectedToScene());
  unparent = false;
  root.Add(outer);
  DALI_TEST_EQUALS(sent("XF86Back"), std::string("ditorw"), TEST_LOCATION);

  // The focus is outside the Navigators, and the application has given the keys to a View of the page. A Dialog that covers
  // the page releases that View, so no View gets the keys although one has the focus. They go on from the Navigator then,
  // also when its last page has left.
  TextButton outside = TextButton::New("Outside");
  application.GetScene().Add(outside);
  DALI_TEST_CHECK(focus.SetCurrentFocusView(outside));
  DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::SetKeyInputTarget(detail));
  handles = true;
  DALI_TEST_EQUALS(sent("XF86Back"), std::string("ditorw"), TEST_LOCATION);
  dialog.Post(outer);
  Advance(application);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);
  DALI_TEST_CHECK(!Dali::Ui::Extension::FocusManager::IsKeyInputTarget(outside));
  DALI_TEST_EQUALS(sent("XF86Back"), std::string("orw"), TEST_LOCATION);
  dialog.Dismiss(false);
  Advance(application);
  DALI_TEST_EQUALS(sent("XF86Back"), std::string("ditorw"), TEST_LOCATION);
  handles = false;
  outer.Pop(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);
  DALI_TEST_EQUALS(sent("XF86Back"), std::string("orw"), TEST_LOCATION);

  // The only Navigator of the Window passes the press and the release on also while its own transition plays.
  View last = NewPage();
  note(last, "x");
  focus.ClearFocus();
  outer.Push(last, true);
  application.SendNotification();
  application.Render(100);
  application.SendNotification();
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  DALI_TEST_EQUALS(sent("XF86Back"), std::string("xorw"), TEST_LOCATION);

  // A handler moves its view out of the Navigator, without Remove(). The key does not follow it there, and it gets none after
  // that.
  root.Add(elsewhere);
  note(elsewhere, "e");
  moves = last;
  DALI_TEST_EQUALS(sent("XF86Back"), std::string("xorw"), TEST_LOCATION);
  DALI_TEST_EQUALS(released, std::string("orw"), TEST_LOCATION);
  moves.Reset();

  // A Navigator that the application makes the key-input target itself is focused like any View.
  DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::SetKeyInputTarget(outer));
  DALI_TEST_CHECK(isFocused(outer));
  DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::ClearKeyInputTarget(outer));
  DALI_TEST_CHECK(!isFocused(outer));
  DALI_TEST_EQUALS(changes, 2u, TEST_LOCATION);
  END_TEST;
}

// Two Navigators beside each other: the keys go on from the one that took them last, wherever it is drawn. That ends when
// another View has got the keys, also if it has none any more: then the Window gets them, as before.
int UtcDaliNavigatorKeysGoOnFromLastNavigatorP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  application.GetScene().SetGeometryHittestEnabled(true);
  ConnectionTracker tracker;
  auto              focus = FocusManager::Get();
  std::string       order;
  auto              note = [&](View view, const char* who)
  {
    view.KeyEventSignal().Connect(&tracker, [&order, who](View, KeyEvent event)
    {
      if(event.GetState() == KeyEvent::DOWN) order += who;
      return false;
    });
  };
  auto sent = [&]()
  {
    order.clear();
    PressKey(application, "XF86Back");
    return order;
  };
  View       root    = NewPage();
  TextButton outside = AddButton(root);
  auto       left    = Navigator::New();
  auto       right   = Navigator::New();
  View       leftPage  = NewPage();
  View       rightPage = NewPage();
  TextButton left1     = AddButton(leftPage);
  TextButton right1    = AddButton(rightPage);
  application.GetScene().Add(root);
  root.Add(left);
  root.Add(right);
  note(left, "l");
  note(right, "r");
  left.Push(leftPage, false);
  right.Push(rightPage, false);
  auto dialog = Dialog::New();
  dialog.SetBodyView(NewPage());
  DialogPostOptions options;
  options.SetAnimated(false);

  DALI_TEST_CHECK(FocusWithoutIndication(right1));
  right.Push(NewPage(), false);
  DALI_TEST_EQUALS(sent(), std::string("r"), TEST_LOCATION);
  DALI_TEST_CHECK(FocusWithoutIndication(left1));
  dialog.Post(left, options);
  DALI_TEST_EQUALS(sent(), std::string("l"), TEST_LOCATION);
  dialog.Dismiss(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == left1);
  left.Push(NewPage(), false);
  DALI_TEST_EQUALS(sent(), std::string("l"), TEST_LOCATION);

  DALI_TEST_CHECK(FocusWithoutIndication(outside));
  DALI_TEST_EQUALS(sent(), std::string(), TEST_LOCATION);
  focus.ClearFocus();
  DALI_TEST_EQUALS(sent(), std::string(), TEST_LOCATION);

  // It ends for a Navigator that is hidden at that time as well.
  View       leftNext = NewPage();
  TextButton left2    = AddButton(leftNext);
  left.Push(leftNext, false);
  DALI_TEST_CHECK(FocusWithoutIndication(left2));
  left.Push(NewPage(), false);
  DALI_TEST_EQUALS(sent(), std::string("l"), TEST_LOCATION);
  left.SetVisible(false);
  DALI_TEST_EQUALS(sent(), std::string(), TEST_LOCATION);
  DALI_TEST_CHECK(FocusWithoutIndication(outside));
  application.SendNotification();
  focus.ClearFocus();
  left.SetVisible(true);
  DALI_TEST_EQUALS(sent(), std::string(), TEST_LOCATION);
  END_TEST;
}

// A View around the Navigator handles keys in its class, not at its signal: it gets them as well.
int UtcDaliNavigatorKeysGoOnToViewClassP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  application.GetScene().SetGeometryHittestEnabled(true);
  auto     focus     = FocusManager::Get();
  unsigned keys      = 0u;
  View     root      = KeyViewImpl::New(keys);
  auto     navigator = Navigator::New();
  application.GetScene().Add(root);
  root.Add(navigator);
  View       home = NewPage();
  TextButton h1   = AddButton(home);
  navigator.Push(home, false);
  DALI_TEST_CHECK(FocusWithoutIndication(h1));
  PressKey(application, "XF86Back");
  DALI_TEST_EQUALS(keys, 1u, TEST_LOCATION);
  navigator.Push(NewPage(), false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  PressKey(application, "XF86Back");
  DALI_TEST_EQUALS(keys, 2u, TEST_LOCATION);
  END_TEST;
}

// A View that handles the keys without having the focus, as in a player page, loses them with its page. They go on from the
// next view as well, and from the Navigator itself if it has none.
int UtcDaliNavigatorKeysGoOnFromKeyHandlerP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  application.GetScene().SetGeometryHittestEnabled(true);
  auto focus = FocusManager::Get();
  enum Operation
  {
    PUSH,
    PUSH_MODAL,
    POP,
    CLEAR
  };
  for(auto operation : {PUSH, PUSH_MODAL, POP, CLEAR})
  {
    ConnectionTracker tracker;
    auto              navigator = Navigator::New();
    application.GetScene().Add(navigator);
    View     player = NewPage();
    unsigned backs  = 0u;
    navigator.KeyEventSignal().Connect(&tracker, [&backs](View, KeyEvent event)
    {
      backs += event.GetState() == KeyEvent::DOWN;
      return false;
    });
    navigator.Push(player, false);
    application.SendNotification();
    application.Render();
    DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::SetKeyInputTarget(player));
    if(operation == PUSH) navigator.Push(NewPage(), false);
    if(operation == PUSH_MODAL) navigator.PushModal(NewPage(), false);
    if(operation == POP) navigator.Pop(false);
    if(operation == CLEAR) navigator.Clear();
    DALI_TEST_CHECK(!focus.GetCurrentFocusView());
    DALI_TEST_CHECK(!Dali::Ui::Extension::FocusManager::IsKeyInputTarget(player));
    PressKey(application, "XF86Back");
    DALI_TEST_EQUALS(backs, 1u, TEST_LOCATION);
    application.GetScene().Remove(navigator);
  }
  END_TEST;
}

// The user works in a page below a plain modal View, which has a Navigator of its own. Another modal View takes the keys from
// that page as well, so they go on from the new View, and from the page again when it is the only one that is left.
int UtcDaliNavigatorKeysGoOnFromSecondModalP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  application.GetScene().SetGeometryHittestEnabled(true);
  ConnectionTracker tracker;
  std::string       order;
  auto              outer = Navigator::New();
  auto              inner = Navigator::New();
  auto              note  = [&](View view, const char* who)
  {
    view.KeyEventSignal().Connect(&tracker, [&order, who](View, KeyEvent event)
    {
      if(event.GetState() == KeyEvent::DOWN) order += who;
      return false;
    });
  };
  auto sent = [&]()
  {
    order.clear();
    PressKey(application, "XF86Back");
    return order;
  };
  application.GetScene().Add(outer);
  View       page   = NewPage();
  View       first  = NewPage();
  View       second = NewPage();
  View       list   = NewPage();
  TextButton l1     = AddButton(list);
  page.Add(inner);
  note(inner, "i");
  note(outer, "o");
  note(second, "s");
  outer.Push(page, false);
  inner.Push(list, false);
  outer.PushModal(first, false);
  DALI_TEST_CHECK(FocusWithoutIndication(l1));
  inner.Push(NewPage(), false);
  DALI_TEST_EQUALS(sent(), std::string("io"), TEST_LOCATION);
  outer.PushModal(second, false);
  DALI_TEST_EQUALS(sent(), std::string("so"), TEST_LOCATION);
  outer.PopModal(false);
  outer.PopModal(false);
  DALI_TEST_EQUALS(sent(), std::string("io"), TEST_LOCATION);
  END_TEST;
}

// A tap on a View that takes the focus opens a page or a Dialog: the View does not get the focus any more, and the keys go
// on from the new view. After a tap on a View that takes no focus only the Window gets them, as without Navigator.
int UtcDaliNavigatorKeysGoOnAfterTapP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  application.GetScene().SetGeometryHittestEnabled(true);
  auto focus = FocusManager::Get();
  for(bool takesFocus : {true, false})
  {
    for(bool opensDialog : {false, true})
    {
      for(bool animated : {false, true})
      {
        ConnectionTracker tracker;
        auto              navigator = NewPlacedNavigator(application);
        View              home      = NewPage();
        InteractiveView   item      = InteractiveView::New();
        auto              dialog    = Dialog::New();
        unsigned          backs     = 0u;
        dialog.SetBodyView(NewPage());
        item.SetLayoutParams(AbsoluteLayoutParams::New().SetBounds(LayoutRect(0.0f, 0.0f, 150.0f, 40.0f)));
        item.SetFocusable(takesFocus);
        home.Add(item);
        item.ClickedSignal().Connect(&tracker, [&](View, InputEvent)
        {
          DialogPostOptions options;
          options.SetAnimated(animated);
          if(opensDialog)
            dialog.Post(navigator, options);
          else
            navigator.Push(NewPage(), animated);
        });
        navigator.KeyEventSignal().Connect(&tracker, [&backs](View, KeyEvent event)
        {
          backs += event.GetState() == KeyEvent::DOWN;
          return false;
        });
        navigator.Push(home, false);
        Tap(application, navigator, 20.0f, 20.0f);
        DALI_TEST_CHECK(navigator.GetCurrentView() != home);
        for(int press = 0; press < 2; ++press)
        {
          DALI_TEST_CHECK(!focus.GetCurrentFocusView());
          PressKey(application, "XF86Back");
          Advance(application);
        }
        DALI_TEST_EQUALS(backs, takesFocus ? 2u : 0u, TEST_LOCATION);
        application.GetScene().Remove(navigator);
      }
    }
  }
  END_TEST;
}

// Each page handles Back itself, when the key goes down or when it is released. One Back closes one page for a user who
// touches as well, also while the transition of the page plays.
int UtcDaliNavigatorKeysGoOnPageGoesBackP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  application.GetScene().SetGeometryHittestEnabled(true);
  auto focus = FocusManager::Get();
  for(bool onRelease : {false, true})
  {
    for(bool animated : {false, true})
    {
      ConnectionTracker tracker;
      auto              navigator = Navigator::New();
      application.GetScene().Add(navigator);
      auto newPage = [&]()
      {
        View page = NewPage();
        page.KeyEventSignal().Connect(&tracker, [&navigator, onRelease](View, KeyEvent event)
        {
          if((event.GetState() == KeyEvent::UP) == onRelease) navigator.NavigateBack();
          return true;
        });
        return page;
      };
      View       home = NewPage();
      TextButton h1   = AddButton(home);
      navigator.Push(home, false);
      navigator.SetPageTransitionAnimationEnabled(animated);
      DALI_TEST_CHECK(FocusWithoutIndication(h1));
      navigator.Push(newPage(), animated);
      navigator.Push(newPage(), animated);
      for(uint32_t left = 2u; left > 0u; --left)
      {
        application.SendNotification();
        application.Render(100);
        DALI_TEST_CHECK(!focus.GetCurrentFocusView());
        PressKey(application, "XF86Back");
        DALI_TEST_EQUALS(navigator.GetNavigationStackCount(), left, TEST_LOCATION);
      }
      Advance(application);
      DALI_TEST_CHECK(navigator.GetCurrentView() == home);
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == h1);
      application.GetScene().Remove(navigator);
    }
  }
  END_TEST;
}

// A key that presses a View or moves the focus does not go on: without a focused View it does not click the View around the
// Navigator. A handler at the page gets the other keys without the page being told that it has the focus.
int UtcDaliNavigatorKeysWithoutFocusPressNothingP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  application.GetScene().SetGeometryHittestEnabled(true);
  ConnectionTracker tracker;
  auto              focus     = FocusManager::Get();
  InteractiveView   root      = InteractiveView::New();
  auto              navigator = Navigator::New();
  View              home      = NewPage();
  View              page      = NewPage();
  TextButton        h1        = AddButton(home);
  unsigned          clicks    = 0u;
  unsigned          told      = 0u;
  std::string       keys;
  root.ClickedSignal().Connect(&tracker, [&clicks](View, InputEvent)
  { ++clicks; });
  page.FocusChangedSignal().Connect(&tracker, [&told](View, bool)
  { ++told; });
  page.KeyEventSignal().Connect(&tracker, [&keys](View view, KeyEvent event)
  {
    DALI_TEST_CHECK(!view.GetState().Contains(ViewState::FOCUSED));
    if(event.GetState() == KeyEvent::DOWN) keys += event.GetKeyName().CStr();
    return false;
  });
  AddButton(page);
  application.GetScene().Add(root);
  root.Add(navigator);
  navigator.Push(home, false);
  DALI_TEST_CHECK(FocusWithoutIndication(h1));
  navigator.Push(page, false);
  for(const char* name : {"Return", "space", "End", "XF86Menu", "Down"})
  {
    DALI_TEST_CHECK(!focus.GetCurrentFocusView());
    PressKey(application, name);
  }
  DALI_TEST_EQUALS(clicks, 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(keys, std::string("XF86Menu"), TEST_LOCATION);
  DALI_TEST_EQUALS(told, 0u, TEST_LOCATION);
  END_TEST;
}

// The handler of a key that a Navigator passes on hides this Navigator: with a page of the Navigator around it, or because
// it switches to another screen. The next key goes to the handlers of what is shown then, and to no hidden View.
int UtcDaliNavigatorKeyHandlerHidesNavigatorP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  application.GetScene().SetGeometryHittestEnabled(true);
  ConnectionTracker     tracker;
  auto                  focus = FocusManager::Get();
  std::string           order;
  std::function<void()> action;
  auto                  note = [&](View view, const char* who)
  {
    view.KeyEventSignal().Connect(&tracker, [&order, &action, who](View, KeyEvent event)
    {
      if(event.GetState() != KeyEvent::DOWN) return false;
      order += who;
      std::function<void()> once = std::move(action);
      action                     = {};
      if(once) once();
      return false;
    });
  };
  auto sent = [&](const char* name)
  {
    order.clear();
    PressKey(application, name);
    application.SendNotification();
    return order;
  };
  // Shows two pages in navigator: the keys go on from the second one.
  auto open = [](Navigator navigator)
  {
    View       first  = NewPage();
    TextButton button = AddButton(first);
    navigator.Push(first, false);
    DALI_TEST_CHECK(FocusWithoutIndication(button));
    navigator.Push(NewPage(), false);
  };

  // A tab page handles keys, and a hot key covers it with another page.
  View root     = NewPage();
  View tabPage  = NewPage();
  View settings = NewPage();
  auto outer    = Navigator::New();
  auto inner    = Navigator::New();
  application.GetScene().Add(root);
  root.Add(outer);
  tabPage.Add(inner);
  outer.Push(tabPage, false);
  open(inner);
  note(tabPage, "t");
  note(root, "r");
  for(bool animated : {false, true})
  {
    DALI_TEST_CHECK(!focus.GetCurrentFocusView());
    action = [&]()
    { outer.Push(settings, animated); };
    DALI_TEST_EQUALS(sent("XF86Menu"), std::string("tr"), TEST_LOCATION);
    DALI_TEST_CHECK(outer.GetCurrentView() == settings);
    Advance(application);
    DALI_TEST_CHECK(!Dali::Ui::Extension::FocusManager::IsKeyInputTarget(inner));
    DALI_TEST_EQUALS(sent("XF86Menu"), std::string("r"), TEST_LOCATION);
    outer.Pop(false);
    // The Navigator was no View that handles the keys of its page, so it does not become one again.
    DALI_TEST_CHECK(!Dali::Ui::Extension::FocusManager::IsKeyInputTarget(inner));
  }

  // A page that the application hides itself gets no key either.
  tabPage.SetVisible(false);
  DALI_TEST_EQUALS(sent("XF86Menu"), std::string("r"), TEST_LOCATION);
  tabPage.SetVisible(true);
  DALI_TEST_EQUALS(sent("XF86Menu"), std::string("tr"), TEST_LOCATION);

  // Two screens, of which the handler of the one in front hides it and shows the other one.
  View other = NewPage();
  auto third = Navigator::New();
  application.GetScene().Add(other);
  other.Add(third);
  root.SetVisible(false);
  open(third);
  note(other, "o");
  action = [&]()
  {
    other.SetVisible(false);
    root.SetVisible(true);
  };
  DALI_TEST_EQUALS(sent("XF86Back"), std::string("o"), TEST_LOCATION);
  DALI_TEST_CHECK(!Dali::Ui::Extension::FocusManager::IsKeyInputTarget(third));
  DALI_TEST_EQUALS(sent("XF86Back"), std::string("tr"), TEST_LOCATION);
  END_TEST;
}

// The callback of a View that loses the focus with its page, because Navigator takes the page out, asks for the same page
// again. The page does not come back before it has left, and can be pushed as usual afterwards.
int UtcDaliNavigatorFocusLostSlotCannotPushLeavingPageP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              focus = FocusManager::Get();
  enum Operation
  {
    CLEAR,
    REMOVE,
    POP_IN_CALLBACK,
    POP_MODAL_IN_CALLBACK
  };
  for(auto operation : {CLEAR, REMOVE, POP_IN_CALLBACK, POP_MODAL_IN_CALLBACK})
  {
    ConnectionTracker tracker;
    auto              navigator = Navigator::New();
    application.GetScene().Add(navigator);
    const bool modal = operation == POP_MODAL_IN_CALLBACK;
    View       home  = NewPage();
    View       page  = NewPage();
    TextButton p1    = AddButton(page);
    AddButton(home);
    auto push = [&]()
    { modal ? navigator.PushModal(page, false) : navigator.Push(page, false); };
    navigator.Push(home, false);
    push();
    DALI_TEST_CHECK(FocusAsKeyUser(application, p1));
    unsigned lost = 0u;
    p1.FocusChangedSignal().Connect(&tracker, [&](View, bool gained)
    {
      if(gained || lost++) return;
      push();
    });
    // FocusManager changes no focus while a FocusNavigationCallback runs, so the View loses it with its page.
    ActionFallback fallback;
    if(operation == POP_IN_CALLBACK) fallback.action = [&]()
    { navigator.Pop(false); };
    if(operation == POP_MODAL_IN_CALLBACK) fallback.action = [&]()
    { navigator.PopModal(false); };
    if(operation == CLEAR) navigator.Clear();
    if(operation == REMOVE) navigator.Remove(page);
    if(fallback.action)
    {
      focus.SetFocusNavigationFallback(FocusNavigationCallback::New(&fallback, &ActionFallback::Navigate));
      PressKey(application, "Right");
      focus.SetFocusNavigationFallback({});
    }
    DALI_TEST_CHECK(lost > 0u);
    Advance(application);
    if(navigator.GetCurrentView() != page)
    {
      DALI_TEST_CHECK(!page.GetParent());
      push();
    }
    DALI_TEST_CHECK(navigator.GetCurrentView() == page);
    DALI_TEST_CHECK(page.IsOnSceneVisible());
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == p1);
    application.GetScene().Remove(navigator);
    Advance(application);
  }
  END_TEST;
}

// A navigation that a Will callback starts takes the focus, and the key input, out of the view that the interrupted
// operation covered, also when that view stays visible below plain modal Views.
int UtcDaliNavigatorFocusNestedModalFromWillP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              focus = FocusManager::Get();
  for(bool keyInputOnly : {false, true})
  {
    ConnectionTracker tracker;
    auto              navigator = Navigator::New();
    application.GetScene().Add(navigator);
    View       pageA  = NewPage();
    View       modalB = NewPage();
    View       modalC = NewPage();
    TextButton a1     = AddButton(pageA);
    TextButton b1     = AddButton(modalB);
    TextButton c1     = AddButton(modalC);
    View       target = View::New();
    pageA.Add(target);
    unsigned a1Clicks = 0u;
    unsigned c1Clicks = 0u;
    a1.ClickedSignal().Connect(&tracker, [&a1Clicks](View, InputEvent)
    { ++a1Clicks; });
    c1.ClickedSignal().Connect(&tracker, [&c1Clicks](View, InputEvent)
    { ++c1Clicks; });
    navigator.Push(pageA, false);
    application.SendNotification();
    application.Render();
    if(keyInputOnly)
    {
      DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::SetKeyInputTarget(target));
    }
    else
    {
      DALI_TEST_CHECK(FocusByKey(a1));
    }
    bool armed = true;
    navigator.PageWillAppearSignal().Connect(&tracker, [&](Navigator, View appearing, bool)
    {
      if(armed && appearing == modalB)
      {
        armed = false;
        navigator.PushModal(modalC, false);
      }
    });

    navigator.PushModal(modalB, false);
    DALI_TEST_CHECK(!armed);
    DALI_TEST_CHECK(navigator.GetCurrentView() == modalC);
    DALI_TEST_CHECK(pageA.IsVisible());
    if(keyInputOnly)
    {
      DALI_TEST_CHECK(!Dali::Ui::Extension::FocusManager::IsKeyInputTarget(target));
    }
    else
    {
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == c1);
      application.SendNotification();
      application.Render();
      PressReturn(application);
      DALI_TEST_EQUALS(a1Clicks, 0u, TEST_LOCATION);
      DALI_TEST_EQUALS(c1Clicks, 1u, TEST_LOCATION);
      // Each view that becomes current again takes the focus, and the page gets its View back.
      navigator.PopModal(false);
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
      navigator.PopModal(false);
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);
    }
    application.GetScene().Remove(navigator);
  }
  END_TEST;
}

// A Push that a Will callback of another Push starts leaves no focus in the page that both cover. The page in between
// has the focus when it has appeared, and gives it up to the page above it.
int UtcDaliNavigatorFocusNestedPushFromWillP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              focus = FocusManager::Get();
  for(int mode = 0; mode < 4; ++mode)
  {
    const bool        animated      = mode & 1;
    const bool        fromDisappear = mode & 2;
    ConnectionTracker tracker;
    auto              navigator = Navigator::New();
    application.GetScene().Add(navigator);
    View       pageA = NewPage();
    View       pageB = NewPage();
    View       pageC = NewPage();
    TextButton a1    = AddButton(pageA);
    TextButton b1    = AddButton(pageB);
    TextButton c1    = AddButton(pageC);
    View       atDidAppear;
    navigator.PageDidAppearSignal().Connect(&tracker, [&](Navigator, View page, bool)
    {
      if(page == pageB) atDidAppear = focus.GetCurrentFocusView();
    });
    navigator.Push(pageA, false);
    DALI_TEST_CHECK(FocusByKey(a1));
    bool armed = true;
    auto nest  = [&](Navigator, View page, bool)
    {
      if(armed && page == (fromDisappear ? pageA : pageB))
      {
        armed = false;
        navigator.Push(pageC, animated);
      }
    };
    if(fromDisappear)
    {
      navigator.PageWillDisappearSignal().Connect(&tracker, nest);
    }
    else
    {
      navigator.PageWillAppearSignal().Connect(&tracker, nest);
    }

    navigator.Push(pageB, animated);
    DALI_TEST_CHECK(!armed);
    DALI_TEST_CHECK(navigator.GetCurrentView() == pageC);
    DALI_TEST_EQUALS(navigator.GetNavigationStackCount(), 3u, TEST_LOCATION);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == c1);
    DALI_TEST_CHECK(atDidAppear == b1);
    Advance(application);
    DALI_TEST_CHECK(!pageA.IsVisible());
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == c1);
    navigator.Pop(false);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
    application.GetScene().Remove(navigator);
  }
  END_TEST;
}

// A Will callback that pops the page that is being pushed cancels the Push: the focus stays where it was.
int UtcDaliNavigatorFocusNestedPopKeepsFocusP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus = FocusManager::Get();
  View       pageA = NewPage();
  View       pageB = NewPage();
  TextButton a1    = AddButton(pageA);
  AddButton(pageB);
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusByKey(a1));
  navigator.PageWillAppearSignal().Connect(&tracker, [&](Navigator, View appearing, bool)
  {
    if(appearing == pageB) navigator.Pop(false);
  });

  navigator.Push(pageB, false);
  DALI_TEST_CHECK(navigator.GetCurrentView() == pageA);
  DALI_TEST_CHECK(!pageB.GetParent());
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);
  DALI_TEST_CHECK(pageA.IsAllowDescendantFocusEnabled());
  END_TEST;
}

// A Will callback can finish the operation that emits it, for example by dismissing another Dialog when the new one is
// about to appear. The operation still hands over the focus: the new Dialog has it at once, OK presses its button, and
// the focus goes on from there when the Dialog leaves.
int UtcDaliNavigatorFocusWillCallbackDismissesDialogP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              focus     = FocusManager::Get();
  auto              newDialog = [](TextButton& button)
  {
    auto dialog = Dialog::New();
    View body   = NewPage();
    button      = AddButton(body);
    dialog.SetBodyView(body);
    return dialog;
  };
  for(int mode = 0; mode < 4; ++mode)
  {
    const bool        animated = mode & 1;
    const bool        lower    = mode & 2; // The callback dismisses the Dialog below the covered one.
    ConnectionTracker tracker;
    auto              navigator = Navigator::New();
    application.GetScene().Add(navigator);
    View       page = NewPage();
    TextButton p1   = AddButton(page);
    TextButton l1;
    TextButton f1;
    TextButton s1;
    auto       lowest   = newDialog(l1);
    auto       first    = newDialog(f1);
    auto       second   = newDialog(s1);
    unsigned   f1Clicks = 0u;
    unsigned   s1Clicks = 0u;
    f1.ClickedSignal().Connect(&tracker, [&f1Clicks](View, InputEvent)
    { ++f1Clicks; });
    s1.ClickedSignal().Connect(&tracker, [&s1Clicks](View, InputEvent)
    { ++s1Clicks; });
    DialogPostOptions options;
    options.SetAnimated(animated);
    navigator.Push(page, false);
    DALI_TEST_CHECK(FocusAsKeyUser(application, p1));
    if(lower)
    {
      DALI_TEST_CHECK(lowest.Post(navigator, options));
      Advance(application);
    }
    DALI_TEST_CHECK(first.Post(navigator, options));
    Advance(application);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == f1);
    bool once = true;
    navigator.PageWillAppearSignal().Connect(&tracker, [&](Navigator, View, bool)
    {
      if(!once) return;
      once = false;
      (lower ? lowest : first).Dismiss(animated);
    });

    DALI_TEST_CHECK(second.Post(navigator, options));
    DALI_TEST_CHECK(!once);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == s1);
    Advance(application);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == s1);
    PressReturn(application);
    DALI_TEST_EQUALS(s1Clicks, 1u, TEST_LOCATION);
    DALI_TEST_EQUALS(f1Clicks, 0u, TEST_LOCATION);
    second.Dismiss(animated);
    Advance(application);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == (lower ? f1 : p1));
    application.GetScene().Remove(navigator);
  }
  END_TEST;
}

// NavigateBack() in a Will callback finishes the running operation, and here nothing else, because the Back is
// consumed. The page that is pushed has the focus, and a View of the covered page that was only the key-input target
// has lost that role.
int UtcDaliNavigatorFocusWillCallbackNavigatesBackP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              focus = FocusManager::Get();
  for(int mode = 0; mode < 4; ++mode)
  {
    const bool        animated  = mode & 1;
    const bool        keyTarget = mode & 2; // No View of the covered page has the focus; one is the key-input target.
    ConnectionTracker tracker;
    auto              navigator = Navigator::New();
    application.GetScene().Add(navigator);
    View       pageA  = NewPage();
    View       pageB  = NewPage();
    TextButton a1     = AddButton(pageA);
    TextButton b1     = AddButton(pageB);
    View       target = View::New();
    pageA.Add(target);
    unsigned b1Clicks = 0u;
    unsigned keys     = 0u;
    b1.ClickedSignal().Connect(&tracker, [&b1Clicks](View, InputEvent)
    { ++b1Clicks; });
    target.KeyEventSignal().Connect(&tracker, [&keys](View, KeyEvent)
    {
      ++keys;
      return true;
    });
    navigator.BackRequestedSignal().Connect(&tracker, [](Navigator, View)
    { return true; });
    navigator.Push(pageA, false);
    DALI_TEST_CHECK(FocusAsKeyUser(application, a1));
    if(keyTarget)
    {
      focus.ClearFocus(application.GetWindow());
      application.SendNotification();
      application.Render();
      DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::SetKeyInputTarget(target));
    }
    bool once = true;
    navigator.PageWillAppearSignal().Connect(&tracker, [&](Navigator, View, bool)
    {
      if(!once) return;
      once = false;
      navigator.NavigateBack();
    });

    navigator.Push(pageB, animated);
    DALI_TEST_CHECK(!once);
    DALI_TEST_EQUALS(navigator.GetNavigationStackCount(), 2u, TEST_LOCATION);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
    DALI_TEST_CHECK(!Dali::Ui::Extension::FocusManager::IsKeyInputTarget(target));
    Advance(application);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
    keys = 0u;
    PressReturn(application);
    DALI_TEST_EQUALS(b1Clicks, 1u, TEST_LOCATION);
    DALI_TEST_EQUALS(keys, 0u, TEST_LOCATION);
    application.GetScene().Remove(navigator);
  }
  END_TEST;
}

// A Navigator that is not shown sees no touch, so indicated focus does not make a key user there: after a touch that
// it could not see, a page that is pushed gets no focus.
int UtcDaliNavigatorFocusHiddenNavigatorLearnsNothingP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = NewPlacedNavigator(application);
  auto              focus     = FocusManager::Get();
  TextButton        outside   = TextButton::New("Outside");
  application.GetScene().Add(outside);
  View pageA = NewPage();
  View pageB = NewPage();
  View pageC = NewPage();
  AddButton(pageA);
  AddButton(pageB);
  TextButton c1 = AddButton(pageC);
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusAsKeyUser(application, outside));

  navigator.SetVisible(false);
  navigator.Push(pageB, false);
  navigator.Clear();
  Tap(application, navigator, 300.0f, 600.0f);
  navigator.SetVisible(true);
  focus.ClearFocus(application.GetWindow());
  navigator.Push(pageC, false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  DALI_TEST_CHECK(focus.GetCurrentFocusView() != c1);

  // Shown, the same indicated focus counts when the operation starts.
  DALI_TEST_CHECK(FocusAsKeyUser(application, outside));
  Tap(application, navigator, 300.0f, 600.0f);
  DALI_TEST_CHECK(focus.SetCurrentFocusView(c1));
  Dali::Ui::Extension::View::SetState(GetImpl(c1), ViewState::FOCUS_INDICATED, true);
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() && focus.GetCurrentFocusView() != c1);
  END_TEST;
}

// The Navigator of a tab in the background is taken back to its first page while it, or its parent, is hidden. That page
// remembers a text field that had the focus, and a View that handled its keys: neither gets anything there, so no hidden
// text field takes the keys, also not when the tab is shown again.
int UtcDaliNavigatorFocusHiddenNavigatorTakesNothingP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              focus  = FocusManager::Get();
  auto              window = application.GetWindow();
  for(bool byParent : {false, true})
  {
    for(bool byKey : {false, true})
    {
      for(bool handlesKeys : {false, true})
      {
        View tab = AbsoluteLayout::New();
        application.GetScene().Add(tab);
        auto navigator = Navigator::New();
        tab.Add(navigator);
        View       pageA   = NewPage();
        View       pageB   = NewPage();
        InputField field   = InputField::New();
        View       handler = View::New();
        pageA.Add(field);
        pageA.Add(handler);
        AddButton(pageB);
        navigator.Push(pageA, false);
        application.SendNotification();
        application.Render();
        DALI_TEST_CHECK(byKey ? FocusByKey(field) : FocusWithoutIndication(field));
        if(handlesKeys)
        {
          DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::SetKeyInputTarget(handler));
        }
        navigator.Push(pageB, false);

        View hidden = byParent ? tab : View(navigator);
        hidden.SetVisible(false);
        focus.ClearFocus(window);
        navigator.Pop(false);
        for(bool shown : {false, true})
        {
          if(shown) hidden.SetVisible(true);
          Advance(application);
          DALI_TEST_CHECK(!focus.GetCurrentFocusView());
          DALI_TEST_CHECK(!Dali::Ui::Extension::FocusManager::IsKeyInputTarget(field));
          DALI_TEST_CHECK(!Dali::Ui::Extension::FocusManager::IsKeyInputTarget(handler));
        }
        application.GetScene().Remove(tab);
      }
    }
  }
  END_TEST;
}

// Navigator covers the lower Dialog when another one is posted above it, and a slot of that write dismisses the lower
// one. The operation still hands over the focus: the upper Dialog has it, and the page gets it back afterwards.
int UtcDaliNavigatorFocusCoverCallbackDismissesDialogP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              focus     = FocusManager::Get();
  auto              newDialog = [](TextButton& button)
  {
    auto dialog = Dialog::New();
    View body   = NewPage();
    button      = AddButton(body);
    dialog.SetBodyView(body);
    return dialog;
  };
  for(bool animated : {false, true})
  {
    ConnectionTracker tracker;
    auto              navigator = Navigator::New();
    application.GetScene().Add(navigator);
    View              page = NewPage();
    TextButton        p1   = AddButton(page);
    TextButton        l1;
    TextButton        u1;
    auto              lower = newDialog(l1);
    auto              upper = newDialog(u1);
    DialogPostOptions atOnce;
    DialogPostOptions options;
    atOnce.SetAnimated(false);
    options.SetAnimated(animated);
    navigator.Push(page, false);
    DALI_TEST_CHECK(FocusAsKeyUser(application, p1));
    DALI_TEST_CHECK(lower.Post(navigator, atOnce));
    Advance(application);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == l1);
    bool armed = true;
    navigator.GetCurrentView().PropertySetSignal().Connect(&tracker, [&](Handle, Property::Index index, const Property::Value&)
    {
      if(!armed || index != Actor::Property::ALLOW_DESCENDANT_FOCUS) return;
      armed = false;
      lower.Dismiss(animated);
    });

    DALI_TEST_CHECK(upper.Post(navigator, options));
    Advance(application);
    DALI_TEST_CHECK(!armed);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == u1);
    upper.Dismiss(animated);
    Advance(application);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == p1);
    application.GetScene().Remove(navigator);
  }
  END_TEST;
}

// The upper modal View is popped, and a slot of a VISIBLE write that this makes navigates before the View below it is
// shown. That View is shown then and gets its focus back all the same, also for a user who touches.
int UtcDaliNavigatorFocusRevealCallbackNavigatesP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              focus = FocusManager::Get();
  for(bool byKey : {false, true})
  {
    for(bool animated : {false, true})
    {
      ConnectionTracker tracker;
      auto              navigator = Navigator::New();
      application.GetScene().Add(navigator);
      View pageA = NewPage();
      View pageB = NewPage();
      View lower = NewPage();
      View upper = NewPage();
      AddButton(pageB);
      AddButton(lower);
      TextButton l2 = AddButton(lower);
      AddButton(upper);
      navigator.Push(pageA, false);
      navigator.PushModal(lower, false);
      application.SendNotification();
      application.Render();
      DALI_TEST_CHECK(byKey ? FocusAsKeyUser(application, l2) : FocusWithoutIndication(l2));
      navigator.PushModal(upper, false);
      DALI_TEST_CHECK(!lower.IsVisible());
      DALI_TEST_CHECK(focus.GetCurrentFocusView() != l2);
      bool armed = true;
      pageA.PropertySetSignal().Connect(&tracker, [&](Handle, Property::Index index, const Property::Value&)
      {
        if(!armed || index != Actor::Property::VISIBLE) return;
        armed = false;
        navigator.Push(pageB, false);
      });

      navigator.PopModal(animated);
      DALI_TEST_CHECK(!armed);
      DALI_TEST_CHECK(navigator.GetCurrentView() == lower);
      DALI_TEST_CHECK(lower.IsVisible());
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == l2);
      DALI_TEST_EQUALS(IsIndicated(l2), byKey, TEST_LOCATION);
      Advance(application);
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == l2);
      application.GetScene().Remove(navigator);
    }
  }
  END_TEST;
}

// Modal content that is still loading takes the focus away from the page, and the View that loses it starts a
// navigation in its focus callback. The content still gets the focus when it arrives.
int UtcDaliNavigatorFocusLossCallbackNavigatesP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              focus = FocusManager::Get();
  for(bool animated : {false, true})
  {
    ConnectionTracker tracker;
    auto              navigator = Navigator::New();
    application.GetScene().Add(navigator);
    View       pageA = NewPage();
    View       pageB = NewPage();
    TextButton a1    = AddButton(pageA);
    AddButton(pageB);
    View content   = NewPage();
    auto container = DialogContainer::New();
    container.SetModalContent(content);
    navigator.Push(pageA, false);
    DALI_TEST_CHECK(FocusAsKeyUser(application, a1));
    bool armed = true;
    a1.FocusChangedSignal().Connect(&tracker, [&](View, bool gained)
    {
      if(gained || !armed) return;
      armed = false;
      navigator.Push(pageB, animated);
    });

    navigator.PushModal(container, animated);
    Advance(application);
    DALI_TEST_CHECK(!armed);
    DALI_TEST_CHECK(navigator.GetCurrentView() == container);
    DALI_TEST_CHECK(!focus.GetCurrentFocusView());
    TextButton late = AddButton(content);
    Advance(application);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == late);
    application.GetScene().Remove(navigator);
  }
  END_TEST;
}

// A text field makes itself the key-input target at the end of its tap handling, after its focus callback has run. If
// that callback covers the field with a Dialog, as a date field that opens a picker does, the field does not keep the
// keys behind the Dialog, and it has the focus again when the Dialog is dismissed. One tap opens one Dialog, although the
// field is told of the focus at the tap, once more when it takes the keys, and when it has the focus again.
int UtcDaliNavigatorFocusTappedFieldOpensDialogP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              focus = FocusManager::Get();
  for(bool animated : {false, true})
  {
    for(bool ownSignal : {false, true})
    {
      ConnectionTracker tracker;
      auto              navigator = NewPlacedNavigator(application);
      View              page      = NewPage();
      InputField        field     = InputField::New();
      field.SetLayoutParams(AbsoluteLayoutParams::New().SetBounds(LayoutRect(0.0f, 0.0f, 150.0f, 40.0f)));
      page.Add(field);
      Dialog   dialog;
      unsigned opened = 0u;
      auto     open   = [&]()
      {
        Dialog next = Dialog::New();
        View   body = NewPage();
        AddButton(body);
        next.SetBodyView(body);
        DialogPostOptions options;
        options.SetAnimated(animated);
        if(!next.Post(navigator, options)) return;
        dialog = next;
        ++opened;
      };
      if(ownSignal)
      {
        field.FocusChangedSignal().Connect(&tracker, [&open](View, bool gained)
        {
          if(gained) open();
        });
      }
      else
      {
        focus.FocusChangedSignal().Connect(&tracker, [&](View, View current)
        {
          if(current == field) open();
        });
      }
      navigator.Push(page, false);

      Tap(application, navigator, 20.0f, 20.0f);
      DALI_TEST_EQUALS(opened, 1u, TEST_LOCATION);
      DALI_TEST_EQUALS(navigator.GetModalStackCount(), 1u, TEST_LOCATION);
      DALI_TEST_CHECK(!Dali::Ui::Extension::FocusManager::IsKeyInputTarget(field));
      DALI_TEST_CHECK(!focus.GetCurrentFocusView());
      Advance(application);
      PressKey(application, "a", "a");
      DALI_TEST_CHECK(std::string(field.GetText().CStr()).empty());
      DALI_TEST_CHECK(!Dali::Ui::Extension::FocusManager::IsKeyInputTarget(field));

      dialog.Dismiss(animated);
      Advance(application);
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == field);
      DALI_TEST_CHECK(navigator.GetCurrentView() == page);
      DALI_TEST_EQUALS(opened, 1u, TEST_LOCATION);
      application.GetScene().Remove(navigator);
    }
  }
  END_TEST;
}

// A View that opens a view over itself whenever it gets the focus, like a date field that opens a picker, opens one each
// time the user goes there. When the picker leaves, the field has the focus again and is told so, but opens no new one,
// so the user can go on. The picker can be a Dialog or a page, and the field can be outside the Navigator.
int UtcDaliNavigatorFocusGivenBackOpensNothingP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              focus = FocusManager::Get();
  enum Picker
  {
    DIALOG,
    PAGE,
    DIALOG_FROM_OUTSIDE
  };
  for(auto picker : {DIALOG, PAGE, DIALOG_FROM_OUTSIDE})
  {
    for(bool ownSignal : {false, true})
    {
      ConnectionTracker tracker;
      View              root = NewPage();
      application.GetScene().Add(root);
      auto navigator = Navigator::New();
      root.Add(navigator);
      View       home  = NewPage();
      View       form  = NewPage();
      TextButton h1    = AddButton(home);
      TextButton date  = AddButton(picker == DIALOG_FROM_OUTSIDE ? root : form);
      TextButton other = AddButton(form);
      unsigned   told  = 0u;
      auto       open  = [&]()
      {
        ++told;
        View content = NewPage();
        AddButton(content);
        if(picker == PAGE)
        {
          navigator.Push(content, false);
          return;
        }
        Dialog dialog = Dialog::New();
        dialog.SetBodyView(content);
        DialogPostOptions options;
        options.SetAnimated(false);
        dialog.Post(navigator, options);
      };
      auto close = [&]()
      { return picker == PAGE ? navigator.Pop(false) : navigator.PopModal(false); };
      if(ownSignal)
      {
        date.FocusChangedSignal().Connect(&tracker, [&open](View, bool gained)
        {
          if(gained) open();
        });
      }
      else
      {
        focus.FocusChangedSignal().Connect(&tracker, [&](View, View current)
        {
          if(current == date) open();
        });
      }
      navigator.Push(home, false);
      DALI_TEST_CHECK(FocusAsKeyUser(application, h1));
      navigator.Push(form, false);
      if(picker == DIALOG_FROM_OUTSIDE)
      {
        DALI_TEST_CHECK(focus.GetCurrentFocusView() == other);
      }
      else
      {
        // The date field is the first View of the form: it gets the focus with the form, and opens the picker.
        DALI_TEST_EQUALS(told, 1u, TEST_LOCATION);
        DALI_TEST_CHECK(navigator.GetCurrentView() != form);
        DALI_TEST_CHECK(close());
        DALI_TEST_CHECK(navigator.GetCurrentView() == form);
        DALI_TEST_CHECK(focus.GetCurrentFocusView() == date);
      }

      for(int visit = 0; visit < 2; ++visit)
      {
        DALI_TEST_CHECK(focus.SetCurrentFocusView(other));
        told = 0u;
        focus.SetCurrentFocusView(date);
        DALI_TEST_EQUALS(told, 1u, TEST_LOCATION);
        DALI_TEST_CHECK(navigator.GetCurrentView() != form);
        DALI_TEST_CHECK(focus.GetCurrentFocusView() != date);
        DALI_TEST_CHECK(close());
        DALI_TEST_EQUALS(told, 2u, TEST_LOCATION);
        DALI_TEST_CHECK(navigator.GetCurrentView() == form);
        DALI_TEST_CHECK(focus.GetCurrentFocusView() == date);
        DALI_TEST_CHECK(IsIndicated(date));
      }
      application.GetScene().Remove(root);
    }
  }
  END_TEST;
}

// A page that handles its keys itself opens a Dialog when it becomes the key-input target. When the Dialog leaves, the page
// has the keys again and is told so, but opens no new Dialog.
int UtcDaliNavigatorFocusKeysGivenBackOpenNothingP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              focus     = FocusManager::Get();
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  View     player = NewPage();
  unsigned told   = 0u;
  navigator.Push(player, false);
  player.FocusChangedSignal().Connect(&tracker, [&](View, bool gained)
  {
    if(!gained) return;
    ++told;
    Dialog dialog = Dialog::New();
    dialog.SetBodyView(NewPage());
    DialogPostOptions options;
    options.SetAnimated(false);
    dialog.Post(navigator, options);
  });
  for(unsigned visit = 0u; visit < 2u; ++visit)
  {
    told = 0u;
    Dali::Ui::Extension::FocusManager::SetKeyInputTarget(player);
    DALI_TEST_EQUALS(told, 1u, TEST_LOCATION);
    DALI_TEST_EQUALS(navigator.GetModalStackCount(), 1u, TEST_LOCATION);
    DALI_TEST_CHECK(!Dali::Ui::Extension::FocusManager::IsKeyInputTarget(player));
    DALI_TEST_CHECK(navigator.PopModal(false));
    DALI_TEST_EQUALS(told, 2u, TEST_LOCATION);
    DALI_TEST_EQUALS(navigator.GetModalStackCount(), 0u, TEST_LOCATION);
    DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::IsKeyInputTarget(player));
    DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::ClearKeyInputTarget(player));
  }

  // A button of such a page has the focus as well. When the page has the keys back, the button gets the focus first and
  // loses the keys to the page then. It opens a Dialog whenever it loses them, but none over the page that is just back.
  View       page    = NewPage();
  TextButton p1      = AddButton(page);
  auto       cover   = Dialog::New();
  unsigned   asked   = 0u;
  cover.SetBodyView(NewPage());
  DialogPostOptions options;
  options.SetAnimated(false);
  navigator.Push(page, false);
  DALI_TEST_CHECK(focus.SetCurrentFocusView(p1));
  DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::SetKeyInputTarget(page));
  p1.FocusChangedSignal().Connect(&tracker, [&](View, bool gained)
  {
    if(gained) return;
    ++asked;
    Dialog dialog = Dialog::New();
    dialog.SetBodyView(NewPage());
    dialog.Post(navigator, options);
  });
  DALI_TEST_CHECK(cover.Post(navigator, options));
  cover.Dismiss(false);
  DALI_TEST_EQUALS(asked, 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(navigator.GetModalStackCount(), 0u, TEST_LOCATION);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == p1);
  DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::IsKeyInputTarget(page));
  END_TEST;
}

// While a View is told that it has the focus again, only what that View opens over itself is ignored. Other views open as
// usual: a Dialog that the View which loses the focus opens, one that another callback opens after the View has left its
// page or closed all Dialogs, and one in another Window with independent focus.
int UtcDaliNavigatorFocusGivenBackOpensOthersP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              focus = FocusManager::Get();
  enum Opener
  {
    LOSES_FOCUS,
    AFTER_POP,
    OTHER_WINDOW
  };
  DialogPostOptions options;
  options.SetAnimated(false);
  auto newDialog = [](TextButton& button)
  {
    Dialog dialog = Dialog::New();
    View   body   = NewPage();
    button        = AddButton(body);
    dialog.SetBodyView(body);
    return dialog;
  };
  for(auto opener : {LOSES_FOCUS, AFTER_POP, OTHER_WINDOW})
  {
    ConnectionTracker tracker;
    auto              navigator = Navigator::New();
    application.GetScene().Add(navigator);
    View home = NewPage();
    View page = NewPage();
    AddButton(home);
    TextButton p1 = AddButton(page);
    navigator.Push(home, false);
    navigator.Push(page, false);
    DALI_TEST_CHECK(FocusAsKeyUser(application, p1));
    Window    sub;
    Navigator host = navigator;
    if(opener == OTHER_WINDOW)
    {
      sub = Window::New(PositionSize(0, 0, 480, 800), "navigator-other-window");
      sub.Show();
      host = Navigator::New();
      sub.Add(host);
      DALI_TEST_CHECK(focus.SetIndependentFocusEnabled(sub, true));
      View       other = NewPage();
      TextButton o1    = AddButton(other);
      host.Push(other, false);
      DALI_TEST_CHECK(focus.SetCurrentFocusView(o1));
    }

    TextButton first1;
    TextButton second1;
    Dialog     first  = newDialog(first1);
    Dialog     second = newDialog(second1);
    DALI_TEST_CHECK(first.Post(navigator, options));
    DALI_TEST_CHECK(focus.GetCurrentFocusView(application.GetWindow()) == first1);
    unsigned asked = 0u;
    bool     shown = false;
    auto     open  = [&]()
    {
      ++asked;
      shown = second.Post(host, options);
    };
    first1.FocusChangedSignal().Connect(&tracker, [&](View, bool gained)
    {
      if(!gained && opener == LOSES_FOCUS) open();
    });
    p1.FocusChangedSignal().Connect(&tracker, [&](View, bool gained)
    {
      if(!gained) return;
      if(opener == AFTER_POP) navigator.Pop(false);
      if(opener == OTHER_WINDOW) open();
    });
    navigator.PageWillAppearSignal().Connect(&tracker, [&](Navigator, View appearing, bool)
    {
      if(opener == AFTER_POP && appearing == home) open();
    });
    first.Dismiss(false);
    DALI_TEST_EQUALS(asked, 1u, TEST_LOCATION);
    DALI_TEST_CHECK(shown);
    DALI_TEST_EQUALS(host.GetModalStackCount(), 1u, TEST_LOCATION);
    DALI_TEST_CHECK(focus.GetCurrentFocusView(sub ? sub : application.GetWindow()) == second1);
    second.Dismiss(false);
    application.GetScene().Remove(navigator);
  }

  ConnectionTracker tracker;
  auto              navigator = Navigator::New();
  TextButton        outside   = TextButton::New("Outside");
  TextButton        edit1;
  TextButton        confirm1;
  TextButton        result1;
  Dialog            edit    = newDialog(edit1);
  Dialog            confirm = newDialog(confirm1);
  Dialog            result  = newDialog(result1);
  bool              shown   = false;
  application.GetScene().Add(navigator);
  application.GetScene().Add(outside);
  DALI_TEST_CHECK(FocusAsKeyUser(application, outside));
  DALI_TEST_CHECK(edit.Post(navigator, options));
  DALI_TEST_CHECK(confirm.Post(navigator, options));
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == confirm1);
  edit1.FocusChangedSignal().Connect(&tracker, [&](View, bool gained)
  {
    if(gained) navigator.Clear();
  });
  edit.HiddenSignal().Connect(&tracker, [&](Dialog, DialogDismissReason)
  { shown = result.Post(navigator, options); });
  confirm.Dismiss(false);
  DALI_TEST_CHECK(shown);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == result1);
  result.Dismiss(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);
  END_TEST;
}

// The text field that loses the keys behind the Dialog hides the Navigator, or takes it out of the Window: the slots that
// Navigator has on the Scene end while one of them runs. The Navigator works as before when it is shown again. The
// callback can also drop the last handle of the Navigator.
int UtcDaliNavigatorFocusTappedFieldHidesNavigatorP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              focus = FocusManager::Get();
  enum Action
  {
    HIDE,
    UNPARENT,
    DROP
  };
  for(auto action : {HIDE, UNPARENT, DROP})
  {
    ConnectionTracker tracker;
    auto              navigator = NewPlacedNavigator(application);
    View              page      = NewPage();
    InputField        field     = InputField::New();
    field.SetLayoutParams(AbsoluteLayoutParams::New().SetBounds(LayoutRect(0.0f, 0.0f, 150.0f, 40.0f)));
    page.Add(field);
    auto       dialog = Dialog::New();
    View       body   = NewPage();
    TextButton button = AddButton(body);
    dialog.SetBodyView(body);
    DialogPostOptions options;
    options.SetAnimated(false);
    bool armed = true;
    focus.FocusChangedSignal().Connect(&tracker, [&](View, View current)
    {
      if(!armed || current != field) return;
      armed = false;
      dialog.Post(navigator, options);
    });
    // The first loss is that of the focus, when the Dialog is posted. The second one ends the role that the field took
    // again after its tap.
    unsigned losses = 0u;
    field.FocusChangedSignal().Connect(&tracker, [&](View, bool gained)
    {
      if(gained || ++losses != 2u) return;
      if(action == HIDE)
        navigator.SetVisible(false);
      else
        navigator.Unparent();
      if(action == DROP) navigator.Reset();
    });
    navigator.Push(page, false);
    WeakHandle<Navigator> alive(navigator);

    if(action == DROP)
    {
      // Tap() keeps a handle, so the parts of it that need the Navigator come first.
      navigator.Measure(200, 200);
      navigator.Arrange(LayoutRect(0, 0, 200, 200));
      Advance(application);
      TestGenerateTap(application, 20.0f, 20.0f, 100000u);
      DALI_TEST_EQUALS(losses, 2u, TEST_LOCATION);
      DALI_TEST_CHECK(!alive.GetHandle());
      DALI_TEST_CHECK(!dialog.IsPosted());
      Advance(application);
      continue;
    }
    Tap(application, navigator, 20.0f, 20.0f);
    DALI_TEST_EQUALS(losses, 2u, TEST_LOCATION);
    DALI_TEST_CHECK(!navigator.IsOnSceneVisible());

    if(action == UNPARENT)
      application.GetScene().Add(navigator);
    else
      navigator.SetVisible(true);
    Advance(application);
    PressKey(application, "Down");
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == button);
    dialog.Dismiss(false);
    DALI_TEST_CHECK(navigator.GetCurrentView() == page);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == field);
    application.GetScene().Remove(navigator);
  }
  END_TEST;
}

// A key user comes back to a page whose remembered View can no longer take the focus: the next View of the page that
// takes it is focused. If none does, the Window stays without focus.
int UtcDaliNavigatorFocusKeyUserSavedViewGoneP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              focus = FocusManager::Get();
  // The remembered View is removed, hidden, or disabled while its page is covered; the last time it is the only one.
  for(int mode = 0; mode < 4; ++mode)
  {
    auto navigator = Navigator::New();
    application.GetScene().Add(navigator);
    View       pageA = NewPage();
    TextButton a1    = AddButton(pageA);
    TextButton a2    = mode < 3 ? AddButton(pageA) : TextButton();
    navigator.Push(pageA, false);
    DALI_TEST_CHECK(FocusByKey(a1));
    navigator.Push(NewPage(), false);
    DALI_TEST_CHECK(!focus.GetCurrentFocusView());
    if(mode == 0) a1.Unparent();
    if(mode == 1) a1.SetProperty(Actor::Property::VISIBLE, false);
    if(mode >= 2) a1.SetEnabled(false);
    navigator.Pop(false);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == a2);
    application.GetScene().Remove(navigator);
  }
  END_TEST;
}

// A page that drops its content in PageWillDisappearSignal(), or disables it, loses the focus with it. That is not focus
// cleared on purpose: a key user gets focus in the view that becomes current. A user who touches gets none.
int UtcDaliNavigatorFocusContentRemovedInWillP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              navigator = NewPlacedNavigator(application);
  auto              focus     = FocusManager::Get();
  View              pageA     = NewPage();
  View              pageB     = NewPage();
  View              pageC     = NewPage();
  TextButton        a1        = AddButton(pageA);
  TextButton        b1        = AddButton(pageB);
  AddButton(pageC);
  navigator.PageWillDisappearSignal().Connect(&tracker, [](Navigator, View page, bool)
  {
    while(page.GetChildCount() > 0u) page.GetChildAt(0u).Unparent();
  });
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusAsKeyUser(application, a1));

  // Push: the covered page drops its content.
  navigator.Push(pageB, false);
  DALI_TEST_CHECK(!a1.GetParent());
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
  DALI_TEST_CHECK(IsIndicated(b1));

  // Pop: the popped page drops its content, and the first page has built new content meanwhile.
  TextButton a3 = AddButton(pageA);
  navigator.Pop(false);
  DALI_TEST_CHECK(!b1.GetParent());
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a3);

  // A user who touches the screen gets no View focused in the new view.
  a3.SetLayoutParams(AbsoluteLayoutParams::New().SetBounds(LayoutRect(0.0f, 0.0f, 60.0f, 40.0f)));
  Tap(application, navigator, 150.0f, 150.0f);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a3);
  navigator.Push(pageC, false);
  DALI_TEST_CHECK(!a3.GetParent());
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());

  tracker.DisconnectAll();
  View       pageD = NewPage();
  TextButton d1    = AddButton(pageD);
  TextButton c2    = AddButton(pageC);
  navigator.PageWillDisappearSignal().Connect(&tracker, [&c2](Navigator, View, bool)
  { c2.SetEnabled(false); });
  DALI_TEST_CHECK(FocusAsKeyUser(application, c2));
  navigator.Push(pageD, false);
  DALI_TEST_CHECK(!c2.IsEnabled());
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == d1);
  END_TEST;
}

// A page that is a plain View, without layout, takes the focus through the Views inside it, which
// FocusManager::RequestFocus() alone does not look at.
int UtcDaliNavigatorFocusPlainViewPageP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus = FocusManager::Get();
  View       pageA = View::New();
  View       pageB = View::New();
  TextButton a1    = AddButton(pageA);
  TextButton a2    = AddButton(pageA);
  TextButton b1    = AddButton(pageB);
  AddButton(pageB);
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(!focus.RequestFocus(pageA));
  DALI_TEST_CHECK(FocusByKey(a2));

  navigator.Push(pageB, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
  navigator.Pop(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a2);
  // Without a remembered View that takes focus, the first View of the page does.
  navigator.Push(pageB, false);
  a2.SetEnabled(false);
  navigator.Pop(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);
  END_TEST;
}

// A layout page whose focusable Views are inside Views without layout takes the focus through them, at any depth.
int UtcDaliNavigatorFocusPlainGroupInLayoutP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus = FocusManager::Get();
  View       pageA = NewPage();
  View       pageB = NewPage();
  View       pageC = NewPage();
  TextButton a1    = AddButton(pageA);
  View       group = View::New();
  pageB.Add(group);
  TextButton b1 = AddButton(group);
  // A plain View in a layout in a plain View.
  View outer = View::New();
  View inner = NewPage();
  View leaf  = View::New();
  pageC.Add(outer);
  outer.Add(inner);
  inner.Add(leaf);
  TextButton c1 = AddButton(leaf);
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusByKey(a1));

  DALI_TEST_CHECK(!focus.RequestFocus(pageB));
  navigator.Push(pageB, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
  navigator.Push(pageC, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == c1);
  END_TEST;
}

// A Dialog whose content is a plain View takes the focus through the Views inside it, posted or put into a
// DialogContainer by hand.
int UtcDaliNavigatorFocusDialogPlainContentP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus   = FocusManager::Get();
  View       page    = NewPage();
  TextButton p1      = AddButton(page);
  auto       dialog  = Dialog::New();
  View       content = View::New();
  TextButton d1      = AddButton(content);
  dialog.SetBodyView(content);
  DialogPostOptions options;
  options.SetAnimated(false);
  View       plain     = View::New();
  TextButton e1        = AddButton(plain);
  auto       container = DialogContainer::New();
  container.SetModalContent(plain);
  navigator.Push(page, false);
  DALI_TEST_CHECK(FocusByKey(p1));

  DALI_TEST_CHECK(dialog.Post(navigator, options));
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == d1);
  dialog.Dismiss(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == p1);

  navigator.PushModal(container, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == e1);
  navigator.PopModal(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == p1);
  END_TEST;
}

// The search inside Views without layout passes by what takes no focus: a hidden View is skipped, and a disabled View
// or one that keeps its descendants from taking focus is not entered.
int UtcDaliNavigatorFocusSearchSkipsP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus    = FocusManager::Get();
  View       pageA    = NewPage();
  View       pageB    = View::New();
  TextButton a1       = AddButton(pageA);
  View       hidden   = View::New();
  View       disabled = View::New();
  View       closed   = View::New();
  View       open     = View::New();
  for(View group : {hidden, disabled, closed, open})
  {
    pageB.Add(group);
  }
  AddButton(hidden);
  AddButton(disabled);
  AddButton(closed);
  TextButton target = AddButton(open);
  hidden.SetProperty(Actor::Property::VISIBLE, false);
  disabled.SetEnabled(false);
  closed.SetAllowDescendantFocusEnabled(false);
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusByKey(a1));

  navigator.Push(pageB, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == target);
  END_TEST;
}

// The search does not change what a layout chooses itself: a page whose own request succeeds is focused as
// FocusManager::RequestFocus() focuses it.
int UtcDaliNavigatorFocusSearchKeepsLayoutChoiceP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus = FocusManager::Get();
  View       pageA = NewPage();
  View       pageB = NewPage();
  TextButton a1    = AddButton(pageA);
  View       group = View::New();
  pageB.Add(group);
  TextButton first  = AddButton(group);
  TextButton second = AddButton(pageB);
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusByKey(a1));

  navigator.Push(pageB, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == second);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() != first);
  focus.ClearFocus(application.GetWindow());
  DALI_TEST_CHECK(focus.RequestFocus(pageB));
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == second);
  END_TEST;
}

// A page that has no View that takes focus when it becomes current gets the focus of a key user when such a View
// appears: at the end of the round of events in which it appears, animated or not.
int UtcDaliNavigatorFocusLateContentP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              navigator = NewPlacedNavigator(application);
  auto              focus     = FocusManager::Get();
  View              pageA     = NewPage();
  TextButton        a1        = AddButton(pageA);
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusAsKeyUser(application, a1));

  for(bool animated : {false, true})
  {
    View page = NewPage();
    navigator.Push(page, animated);
    DALI_TEST_CHECK(!focus.GetCurrentFocusView());
    // A round of events without such a View changes nothing.
    application.SendNotification();
    application.Render(16);
    DALI_TEST_CHECK(!focus.GetCurrentFocusView());
    TextButton late = AddButton(page);
    // The View is not focused inside the call that adds it, but when the events of that round have been processed,
    // also while the transition plays.
    DALI_TEST_CHECK(!focus.GetCurrentFocusView());
    application.SendNotification();
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == late);
    DALI_TEST_CHECK(IsIndicated(late));
    Advance(application);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == late);
    navigator.Pop(false);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);
  }

  // The View that the page remembers is tried first. Here no View of the page takes focus when it is current again.
  View       pageB = NewPage();
  TextButton b1    = AddButton(pageB);
  TextButton b2    = AddButton(pageB);
  View       pageC = NewPage();
  TextButton c1    = AddButton(pageC);
  navigator.Push(pageB, false);
  DALI_TEST_CHECK(focus.SetCurrentFocusView(b2));
  navigator.Push(pageC, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == c1);
  b1.SetEnabled(false);
  b2.SetEnabled(false);
  navigator.Pop(false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  b1.SetEnabled(true);
  b2.SetEnabled(true);
  application.SendNotification();
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b2);

  // A navigation that a callback of the late focus starts owns the focus.
  View       pageD = NewPage();
  View       pageE = NewPage();
  TextButton e1    = AddButton(pageE);
  TextButton d1;
  bool       done = false;
  focus.FocusChangedSignal().Connect(&tracker, [&](View, View current)
  {
    if(!done && d1 && current == d1)
    {
      done = true;
      navigator.Push(pageE, false);
    }
  });
  navigator.Push(pageD, false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  d1 = AddButton(pageD);
  application.SendNotification();
  DALI_TEST_CHECK(done);
  DALI_TEST_CHECK(navigator.GetCurrentView() == pageE);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == e1);
  END_TEST;
}

// The usual loading page: its content is hidden, or its buttons are disabled, until the data has arrived. Showing or
// enabling them starts no layout pass; a key user still gets the focus there, in a page and in a Dialog. A user who
// touches gets none.
int UtcDaliNavigatorFocusContentShownLaterP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = NewPlacedNavigator(application);
  auto              focus     = FocusManager::Get();
  View              pageA     = NewPage();
  TextButton        a1        = AddButton(pageA);
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusAsKeyUser(application, a1));

  // Hidden content that is shown, in a page.
  View       pageB   = NewPage();
  View       content = NewPage();
  TextButton b1      = AddButton(content);
  content.SetVisible(false);
  pageB.Add(content);
  navigator.Push(pageB, true);
  Advance(application);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  content.SetVisible(true);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  application.SendNotification();
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
  DALI_TEST_CHECK(IsIndicated(b1));

  // A disabled button that is enabled, in a Dialog.
  auto       dialog = Dialog::New();
  View       body   = NewPage();
  TextButton d1     = AddButton(body);
  d1.SetEnabled(false);
  dialog.SetBodyView(body);
  DialogPostOptions options;
  options.SetAnimated(false);
  DALI_TEST_CHECK(dialog.Post(navigator, options));
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  d1.SetEnabled(true);
  application.SendNotification();
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == d1);
  dialog.Dismiss(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);

  // A View that is made focusable.
  View       pageC = NewPage();
  TextButton c1    = AddButton(pageC);
  c1.SetFocusable(false);
  navigator.Push(pageC, false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  c1.SetFocusable(true);
  application.SendNotification();
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == c1);

  // After a touch the same content takes no focus on its own.
  Tap(application, navigator, 150.0f, 150.0f);
  View       pageD  = NewPage();
  View       hidden = NewPage();
  TextButton e1     = AddButton(hidden);
  hidden.SetVisible(false);
  pageD.Add(hidden);
  navigator.Push(pageD, false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  hidden.SetVisible(true);
  application.SendNotification();
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  DALI_TEST_CHECK(focus.GetCurrentFocusView() != e1);
  END_TEST;
}

// A list page whose data arrives later: the list creates its items in a layout pass, and the first item is focused in
// the round of events after that pass. While the list is empty, the attempts start no layout pass, so they end. A user
// who touches gets no focus.
int UtcDaliNavigatorFocusListDataLaterP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              navigator = NewPlacedNavigator(application);
  auto              focus     = FocusManager::Get();
  View              pageA     = NewPage();
  TextButton        a1        = AddButton(pageA);
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusAsKeyUser(application, a1));

  for(bool touch : {false, true})
  {
    gListItemCount = 0u;
    gFirstListItem.Reset();
    auto adapter = Dali::Ui::Integration::ItemAdapter::New();
    adapter.GetItemCountSignal().Connect(&ListItemCount);
    adapter.CreateViewHolderSignal().Connect(&CreateListItem);
    adapter.BindViewHolderSignal().Connect(&BindListItem);
    auto list = Dali::Ui::Integration::RecyclerView::New();
    list.SetRequestedWidth(200.0f);
    list.SetRequestedHeight(200.0f);
    list.SetItemsLayouter(Dali::Ui::Integration::LinearItemsLayouter::New());
    list.SetAdapter(adapter);
    View page = NewPage();
    page.Add(list);
    unsigned passes = 0u;
    page.LayoutFinishedSignal().Connect(&tracker, [&passes](View, LayoutRect)
    { ++passes; });
    navigator.Push(page, false);
    Advance(application);
    Advance(application);
    DALI_TEST_CHECK(!focus.GetCurrentFocusView());
    const unsigned before = passes;
    for(int round = 0; round < 10; ++round)
    {
      application.SendNotification();
      application.Render(16);
    }
    DALI_TEST_EQUALS(passes, before, TEST_LOCATION);

    if(touch) Tap(application, navigator, 150.0f, 150.0f);
    gListItemCount = 5u;
    adapter.NotifyDataSetChanged();
    Advance(application);
    View first = gFirstListItem.GetHandle();
    DALI_TEST_CHECK(first);
    if(touch)
    {
      DALI_TEST_CHECK(!focus.GetCurrentFocusView());
    }
    else
    {
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == first);
    }
    navigator.Pop(false);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);
  }
  gFirstListItem.Reset();
  END_TEST;
}

// The wish for focus ends with a touch, with focus that somebody gives elsewhere, when another view covers the view,
// and when the Navigator is no longer shown: a View that appears afterwards takes no focus on its own. Focus that
// the application cleared is not a wish either.
int UtcDaliNavigatorFocusLateContentEndsP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = NewPlacedNavigator(application);
  auto              focus     = FocusManager::Get();
  auto              window    = application.GetWindow();
  TextButton        outside   = TextButton::New("Outside");
  application.GetScene().Add(outside);
  View       pageA = NewPage();
  TextButton a1    = AddButton(pageA);
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusAsKeyUser(application, a1));

  // A touch.
  View page = NewPage();
  navigator.Push(page, false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  Tap(application, navigator, 150.0f, 150.0f);
  AddButton(page);
  application.SendNotification();
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  navigator.Pop(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);

  // Focus that the application gives elsewhere.
  DALI_TEST_CHECK(FocusAsKeyUser(application, a1));
  page = NewPage();
  navigator.Push(page, false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  DALI_TEST_CHECK(focus.SetCurrentFocusView(outside));
  AddButton(page);
  application.SendNotification();
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);
  focus.ClearFocus(window);
  AddButton(page);
  application.SendNotification();
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  navigator.Pop(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);

  // A view that covers the page. The page gets the focus when it is current again.
  page             = NewPage();
  View       cover = NewPage();
  TextButton c1    = AddButton(cover);
  navigator.Push(page, false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  navigator.Push(cover, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == c1);
  TextButton p1 = AddButton(page);
  application.SendNotification();
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == c1);
  navigator.Pop(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == p1);

  // Focus that the application cleared: the page had a View, so nothing was pending.
  focus.ClearFocus(window);
  AddButton(page);
  application.SendNotification();
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());

  // A Navigator that is no longer shown.
  DALI_TEST_CHECK(FocusAsKeyUser(application, p1));
  page = NewPage();
  navigator.Push(page, false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  navigator.SetVisible(false);
  TextButton late = AddButton(page);
  application.SendNotification();
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  navigator.SetVisible(true);
  application.SendNotification();
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());

  // A Navigator that is destroyed while a page waits for focus leaves nothing behind.
  DALI_TEST_CHECK(FocusAsKeyUser(application, late));
  navigator.Push(NewPage(), false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  application.GetScene().Remove(navigator);
  navigator.Reset();
  application.SendNotification();
  application.Render();
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  END_TEST;
}

// A page without a View that takes focus can handle the keys itself, as the key-input target: a player page. A View
// that appears there later does not take the keys away.
int UtcDaliNavigatorFocusLateContentKeepsKeyInputTargetP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus = FocusManager::Get();
  View       pageA = NewPage();
  TextButton a1    = AddButton(pageA);
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusAsKeyUser(application, a1));

  View     player = NewPage();
  unsigned keys   = 0u;
  player.KeyEventSignal().Connect(&tracker, [&keys](View, KeyEvent event)
  {
    if(event.GetState() == KeyEvent::DOWN) ++keys;
    return true;
  });
  navigator.Push(player, false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  application.SendNotification();
  application.Render();
  DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::SetKeyInputTarget(player));
  PressKey(application, "Return");
  DALI_TEST_EQUALS(keys, 1u, TEST_LOCATION);

  AddButton(player);
  application.SendNotification();
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::IsKeyInputTarget(player));
  PressKey(application, "Return");
  DALI_TEST_EQUALS(keys, 2u, TEST_LOCATION);
  END_TEST;
}

int UtcDaliNavigatorFocusWillSignalPlacementWinsP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              focus = FocusManager::Get();

  // Focus placed inside the incoming page by PageWillAppearSignal() is kept.
  {
    ConnectionTracker tracker;
    auto              navigator = Navigator::New();
    application.GetScene().Add(navigator);
    View       pageA = NewPage();
    View       pageB = NewPage();
    TextButton a1    = AddButton(pageA);
    TextButton b1    = AddButton(pageB);
    TextButton b2    = AddButton(pageB);
    navigator.Push(pageA, false);
    DALI_TEST_CHECK(FocusByKey(a1));
    bool armed = true;
    navigator.PageWillAppearSignal().Connect(&tracker, [&](Navigator, View appearing, bool)
    {
      if(armed && appearing == pageB)
      {
        armed = false;
        focus.SetCurrentFocusView(b2);
      }
    });
    navigator.Push(pageB, false);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == b2);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() != b1);
    tracker.DisconnectAll();
    navigator.Pop(false);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);
    application.GetScene().Remove(navigator);
  }

  // Focus moved inside the outgoing page by PageWillDisappearSignal() is what is restored.
  {
    ConnectionTracker tracker;
    auto              navigator = Navigator::New();
    application.GetScene().Add(navigator);
    View       pageA = NewPage();
    View       pageB = NewPage();
    TextButton a1    = AddButton(pageA);
    TextButton a2    = AddButton(pageA);
    TextButton b1    = AddButton(pageB);
    navigator.Push(pageA, false);
    DALI_TEST_CHECK(FocusByKey(a1));
    bool armed = true;
    navigator.PageWillDisappearSignal().Connect(&tracker, [&](Navigator, View disappearing, bool)
    {
      if(armed && disappearing == pageA)
      {
        armed = false;
        focus.SetCurrentFocusView(a2);
      }
    });
    navigator.Push(pageB, false);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
    tracker.DisconnectAll();
    navigator.Pop(false);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == a2);
    application.GetScene().Remove(navigator);
  }

  // The same when a DialogContainer covers the page. Once the operation has returned, the page takes no focus.
  {
    ConnectionTracker tracker;
    auto              navigator = Navigator::New();
    application.GetScene().Add(navigator);
    View       pageA     = NewPage();
    View       content   = NewPage();
    TextButton a1        = AddButton(pageA);
    TextButton a2        = AddButton(pageA);
    TextButton d1        = AddButton(content);
    auto       container = DialogContainer::New();
    container.SetModalContent(content);
    navigator.Push(pageA, false);
    DALI_TEST_CHECK(FocusByKey(a1));
    bool accepted = false;
    navigator.PageWillDisappearSignal().Connect(&tracker, [&](Navigator, View disappearing, bool)
    {
      if(disappearing == pageA) accepted = focus.SetCurrentFocusView(a2);
    });
    navigator.PushModal(container, false);
    DALI_TEST_CHECK(accepted);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == d1);
    DALI_TEST_CHECK(!focus.SetCurrentFocusView(a1));
    navigator.PopModal(false);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == a2);
    application.GetScene().Remove(navigator);
  }

  // Focus that a Will callback places inside the page that is being popped is accepted, and does not stay there.
  {
    ConnectionTracker tracker;
    auto              navigator = Navigator::New();
    application.GetScene().Add(navigator);
    View       pageA = NewPage();
    View       pageB = NewPage();
    TextButton a1    = AddButton(pageA);
    TextButton b1    = AddButton(pageB);
    TextButton b2    = AddButton(pageB);
    navigator.Push(pageA, false);
    DALI_TEST_CHECK(FocusByKey(a1));
    navigator.Push(pageB, false);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
    bool accepted = false;
    navigator.PageWillDisappearSignal().Connect(&tracker, [&](Navigator, View disappearing, bool)
    {
      if(disappearing == pageB) accepted = focus.SetCurrentFocusView(b2);
    });
    navigator.Pop(true);
    DALI_TEST_CHECK(accepted);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);
    DALI_TEST_CHECK(!focus.SetCurrentFocusView(b2));
    Advance(application);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);
    application.GetScene().Remove(navigator);
  }

  // In an ordinary Window, focus cleared by a Will callback stays cleared.
  {
    ConnectionTracker tracker;
    auto              navigator = Navigator::New();
    application.GetScene().Add(navigator);
    View       pageA = NewPage();
    View       pageB = NewPage();
    TextButton a1    = AddButton(pageA);
    AddButton(pageB);
    navigator.Push(pageA, false);
    DALI_TEST_CHECK(FocusByKey(a1));
    bool armed = true;
    navigator.PageWillAppearSignal().Connect(&tracker, [&](Navigator, View appearing, bool)
    {
      if(armed && appearing == pageB)
      {
        armed = false;
        focus.ClearFocus(application.GetWindow());
      }
    });
    navigator.Push(pageB, false);
    DALI_TEST_CHECK(!focus.GetCurrentFocusView());
    application.GetScene().Remove(navigator);
  }
  END_TEST;
}

int UtcDaliNavigatorFocusUnfocusedWindowStaysUnfocusedP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus   = FocusManager::Get();
  TextButton outside = TextButton::New("Outside");
  application.GetScene().Add(outside);
  View pageA   = NewPage();
  View pageB   = NewPage();
  View pageC   = NewPage();
  View content = NewPage();
  AddButton(pageA);
  AddButton(pageB);
  AddButton(pageC);
  AddButton(content);
  auto container = DialogContainer::New();
  container.SetModalContent(content);

  // A Window without focus never gains it from Navigator.
  focus.ClearFocus();
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  navigator.Push(pageB, false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  navigator.PushModal(container, false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  navigator.PopModal(false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  navigator.Pop(false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());

  // Focus outside the outgoing page is left alone.
  DALI_TEST_CHECK(focus.SetCurrentFocusView(outside));
  navigator.Push(pageC, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);
  navigator.Pop(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);
  END_TEST;
}

// A page covered while its Window had no platform focus gets no focus, and no key, when the Window gains it again.
int UtcDaliNavigatorFocusCoveredWhileWindowUnfocusedP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus    = FocusManager::Get();
  auto       window   = application.GetWindow();
  View       pageA    = NewPage();
  View       pageB    = NewPage();
  TextButton a1       = AddButton(pageA);
  unsigned   a1Clicks = 0u;
  a1.ClickedSignal().Connect(&tracker, [&a1Clicks](View, InputEvent)
  { ++a1Clicks; });
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusByKey(a1));

  window.Lower();
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  navigator.Push(pageB, false);
  DALI_TEST_CHECK(!pageA.IsVisible());
  window.Raise();
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  application.SendNotification();
  application.Render();
  PressReturn(application);
  DALI_TEST_EQUALS(a1Clicks, 0u, TEST_LOCATION);
  END_TEST;
}

// A Window in the background has no focused View. The focus of a user who works with keys still moves with the views:
// a page pushed there has the focus when the Window is active again, and the covered page gets its View back.
int UtcDaliNavigatorFocusBackgroundPushKeyUserP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus    = FocusManager::Get();
  auto       window   = application.GetWindow();
  View       pageA    = NewPage();
  View       pageB    = NewPage();
  TextButton a1       = AddButton(pageA);
  TextButton a2       = AddButton(pageA);
  TextButton b1       = AddButton(pageB);
  unsigned   a2Clicks = 0u;
  unsigned   b1Clicks = 0u;
  a2.ClickedSignal().Connect(&tracker, [&a2Clicks](View, InputEvent)
  { ++a2Clicks; });
  b1.ClickedSignal().Connect(&tracker, [&b1Clicks](View, InputEvent)
  { ++b1Clicks; });
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusAsKeyUser(application, a2));
  PressKey(application, "space", " ");
  a2Clicks = 0u;

  window.Lower();
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  navigator.Push(pageB, false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  window.Raise();
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
  DALI_TEST_CHECK(IsIndicated(b1));
  application.SendNotification();
  application.Render();
  PressReturn(application);
  DALI_TEST_EQUALS(b1Clicks, 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(a2Clicks, 0u, TEST_LOCATION);
  navigator.Pop(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a2);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() != a1);

  // A page pushed and popped in the background leaves the focus where the user left it.
  window.Lower();
  navigator.Push(pageB, false);
  navigator.Pop(false);
  window.Raise();
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a2);

  // A Dialog posted in the background has the focus on return.
  auto       dialog = Dialog::New();
  View       body   = NewPage();
  TextButton d1     = AddButton(body);
  dialog.SetBodyView(body);
  DialogPostOptions options;
  options.SetAnimated(false);
  window.Lower();
  DALI_TEST_CHECK(dialog.Post(navigator, options));
  window.Raise();
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == d1);
  dialog.Dismiss(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a2);
  END_TEST;
}

// The same for a user who touches: nothing is focused in the new page when the Window is active again, and the
// covered page gets its View back.
int UtcDaliNavigatorFocusBackgroundPushTouchUserP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus  = FocusManager::Get();
  auto       window = application.GetWindow();
  View       pageA  = NewPage();
  View       pageB  = NewPage();
  TextButton a1     = AddButton(pageA);
  TextButton a2     = AddButton(pageA);
  AddButton(pageB);
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusWithoutIndication(a2));

  window.Lower();
  navigator.Push(pageB, false);
  window.Raise();
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  navigator.Pop(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a2);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() != a1);
  DALI_TEST_CHECK(!IsIndicated(a2));
  END_TEST;
}

// Without a Navigator operation in the background the focus returns as FocusManager restores it, and focus outside
// the Navigator is left alone there as well.
int UtcDaliNavigatorFocusBackgroundWithoutNavigationP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus   = FocusManager::Get();
  auto       window  = application.GetWindow();
  TextButton outside = TextButton::New("Outside");
  application.GetScene().Add(outside);
  View       pageA = NewPage();
  View       pageB = NewPage();
  TextButton a1    = AddButton(pageA);
  AddButton(pageB);
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusAsKeyUser(application, a1));

  window.Lower();
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  window.Raise();
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);

  DALI_TEST_CHECK(focus.SetCurrentFocusView(outside));
  window.Lower();
  navigator.Push(pageB, false);
  navigator.Pop(false);
  window.Raise();
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);
  END_TEST;
}

// The View that had the focus leaves the Window in the background, with its page or alone. FocusManager forgets it, so it
// does not count for Navigator either: a user who works with keys has the focus in the view that is shown next, also if
// that is the same page again.
int UtcDaliNavigatorFocusBackgroundViewLeavesP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus  = FocusManager::Get();
  auto       window = application.GetWindow();
  View       pageA  = NewPage();
  View       pageB  = NewPage();
  TextButton a1     = AddButton(pageA);
  TextButton a2     = AddButton(pageA);
  TextButton b1     = AddButton(pageB);
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusAsKeyUser(application, a2));
  window.Lower();
  navigator.Clear();
  navigator.Push(pageA, false);
  window.Raise();
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);
  DALI_TEST_CHECK(IsIndicated(a1));

  DALI_TEST_CHECK(FocusAsKeyUser(application, a2));
  window.Lower();
  pageA.Remove(a2);
  navigator.Push(pageB, false);
  window.Raise();
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
  DALI_TEST_CHECK(IsIndicated(b1));
  navigator.Pop(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);
  END_TEST;
}

// A Window that is minimized is in the background as well, and hides its Scene. The focus moves with the views there all
// the same, in whatever order the two events come: a Dialog closes by itself, and a page comes and gets its content.
int UtcDaliNavigatorFocusMinimizedWindowP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              focus  = FocusManager::Get();
  auto              window = application.GetWindow();
  for(bool byKey : {false, true})
  {
    for(bool hiddenFirst : {false, true})
    {
      auto minimize = [&]()
      {
        if(hiddenFirst) window.Hide();
        window.Lower();
        if(!hiddenFirst) window.Hide();
        application.SendNotification();
        DALI_TEST_CHECK(!focus.GetCurrentFocusView());
      };
      auto restore = [&]()
      {
        if(hiddenFirst) window.Show();
        window.Raise();
        if(!hiddenFirst) window.Show();
        Advance(application);
      };
      auto navigator = Navigator::New();
      application.GetScene().Add(navigator);
      View pageA = NewPage();
      View pageB = NewPage();
      View body  = NewPage();
      AddButton(pageA);
      TextButton a2     = AddButton(pageA);
      TextButton d1     = AddButton(body);
      auto       dialog = Dialog::New();
      dialog.SetBodyView(body);
      navigator.Push(pageA, false);
      application.SendNotification();
      application.Render();
      DALI_TEST_CHECK(byKey ? FocusAsKeyUser(application, a2) : FocusWithoutIndication(a2));
      DALI_TEST_CHECK(dialog.Post(navigator));
      Advance(application);
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == (byKey ? View(d1) : View()));

      minimize();
      dialog.Dismiss();
      Advance(application);
      restore();
      DALI_TEST_CHECK(!dialog.IsPosted());
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == a2);
      DALI_TEST_EQUALS(IsIndicated(a2), byKey, TEST_LOCATION);

      minimize();
      navigator.Push(pageB, false);
      application.SendNotification();
      TextButton b1 = AddButton(pageB);
      application.SendNotification();
      restore();
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == (byKey ? View(b1) : View()));
      DALI_TEST_EQUALS(IsIndicated(b1), byKey, TEST_LOCATION);
      navigator.Pop(false);
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == a2);
      DALI_TEST_EQUALS(IsIndicated(a2), byKey, TEST_LOCATION);
      application.GetScene().Remove(navigator);
    }
  }
  END_TEST;
}

// The application hides a tab while its Window is minimized. When the Window is back, the Navigator of that tab does not
// wait for the focus any more, and sees no key. Shown again in a minimized Window, it works as before.
int UtcDaliNavigatorFocusHiddenWhileMinimizedP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              focus  = FocusManager::Get();
  auto              window = application.GetWindow();
  View              tab    = AbsoluteLayout::New();
  application.GetScene().Add(tab);
  auto navigator = Navigator::New();
  tab.Add(navigator);
  View       pageA   = NewPage();
  View       loading = NewPage();
  View       pageC   = NewPage();
  View       pageD   = NewPage();
  TextButton a1      = AddButton(pageA);
  AddButton(pageC);
  TextButton d1 = AddButton(pageD);
  navigator.Push(pageA, false);
  application.SendNotification();
  application.Render();
  DALI_TEST_CHECK(FocusAsKeyUser(application, a1));
  navigator.Push(loading, false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());

  auto setVisibleWhileMinimized = [&](bool visible)
  {
    window.Lower();
    window.Hide();
    tab.SetVisible(visible);
    application.SendNotification();
    window.Show();
    window.Raise();
    Advance(application);
  };
  setVisibleWhileMinimized(false);
  AddButton(loading);
  Advance(application);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  PressKey(application, "space", " ");
  navigator.Push(pageC, false);
  Advance(application);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());

  setVisibleWhileMinimized(true);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  PressKey(application, "space", " ");
  navigator.Push(pageD, false);
  Advance(application);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == d1);
  END_TEST;
}

// A View that is only the key-input target, without the navigation focus, gets no key after its page is covered, and
// has the role again when its page is current again.
int UtcDaliNavigatorFocusKeyInputTargetCoveredP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto focus  = FocusManager::Get();
  View pageA  = NewPage();
  View pageB  = NewPage();
  View target = View::New();
  pageA.Add(target);
  unsigned keys = 0u;
  target.KeyEventSignal().Connect(&tracker, [&keys](View, KeyEvent)
  {
    ++keys;
    return true;
  });
  navigator.Push(pageA, false);
  application.SendNotification();
  application.Render();
  DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::SetKeyInputTarget(target));
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());

  // A key that FocusManager does not use for navigation.
  Dali::Integration::KeyEvent keyDown(
    "a", "", "a", 0, 0, 100, Dali::Integration::KeyEvent::DOWN, "", "", Device::Class::NONE, Device::Subclass::NONE);
  application.ProcessEvent(keyDown);
  DALI_TEST_EQUALS(keys, 1u, TEST_LOCATION);

  navigator.Push(pageB, false);
  DALI_TEST_CHECK(!pageA.IsVisible());
  application.ProcessEvent(keyDown);
  DALI_TEST_EQUALS(keys, 1u, TEST_LOCATION);
  DALI_TEST_CHECK(!Dali::Ui::Extension::FocusManager::IsKeyInputTarget(target));

  // The role comes back with the page.
  navigator.Pop(false);
  DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::IsKeyInputTarget(target));
  application.ProcessEvent(keyDown);
  DALI_TEST_EQUALS(keys, 2u, TEST_LOCATION);

  // The target of a popped page is released when the pop starts, and the revealed page has its own again.
  navigator.Push(pageB, false);
  View targetB = View::New();
  pageB.Add(targetB);
  DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::SetKeyInputTarget(targetB));
  navigator.Pop(true);
  DALI_TEST_CHECK(!Dali::Ui::Extension::FocusManager::IsKeyInputTarget(targetB));
  DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::IsKeyInputTarget(target));
  Advance(application);

  // A key-input target outside the Navigator keeps that role.
  View     outside     = View::New();
  unsigned outsideKeys = 0u;
  application.GetScene().Add(outside);
  outside.KeyEventSignal().Connect(&tracker, [&outsideKeys](View, KeyEvent)
  {
    ++outsideKeys;
    return true;
  });
  DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::SetKeyInputTarget(outside));
  navigator.Push(pageB, false);
  navigator.Pop(false);
  DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::IsKeyInputTarget(outside));
  application.ProcessEvent(keyDown);
  DALI_TEST_EQUALS(outsideKeys, 1u, TEST_LOCATION);
  END_TEST;
}

// A key-input target in a page that a DialogContainer starts covering is released too, also when that page is not
// the view that the container replaces as the current one.
int UtcDaliNavigatorFocusKeyInputTargetUnderDialogP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  View base   = NewPage();
  View page   = NewPage();
  View target = View::New();
  page.Add(target);
  View plain     = NewPage();
  auto container = DialogContainer::New();
  // base is hidden under page; page stays visible, and takes focus, under the plain modal.
  navigator.Push(base, false);
  navigator.Push(page, false);
  navigator.PushModal(plain, false);
  application.SendNotification();
  application.Render();
  DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::SetKeyInputTarget(target));
  DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::IsKeyInputTarget(target));

  // A DialogContainer pushed over the plain modal covers the page as well.
  navigator.PushModal(container, false);
  DALI_TEST_CHECK(!Dali::Ui::Extension::FocusManager::IsKeyInputTarget(target));

  // The page gets the role back when it is the current view again.
  navigator.PopModal(false);
  DALI_TEST_CHECK(!Dali::Ui::Extension::FocusManager::IsKeyInputTarget(target));
  navigator.PopModal(false);
  DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::IsKeyInputTarget(target));
  END_TEST;
}

// Releasing the key-input target notifies the View; a navigation started there owns the transition and the focus.
int UtcDaliNavigatorFocusKeyInputTargetReleaseReentrantP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  View pageA  = NewPage();
  View pageB  = NewPage();
  View pageC  = NewPage();
  View target = View::New();
  pageA.Add(target);
  unsigned finished = 0u;
  navigator.TransitionFinishedSignal().Connect(&tracker, [&finished](Navigator)
  { ++finished; });
  navigator.Push(pageA, false);
  application.SendNotification();
  application.Render();
  DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::SetKeyInputTarget(target));
  finished  = 0u;
  bool done = false;
  target.FocusChangedSignal().Connect(&tracker, [&](View, bool gained)
  {
    if(!done && !gained)
    {
      done = true;
      navigator.Push(pageC, false);
    }
  });

  navigator.Push(pageB, false);
  DALI_TEST_CHECK(done);
  DALI_TEST_EQUALS(navigator.GetNavigationStackCount(), 3u, TEST_LOCATION);
  DALI_TEST_CHECK(navigator.GetCurrentView() == pageC);
  DALI_TEST_CHECK(!Dali::Ui::Extension::FocusManager::IsKeyInputTarget(target));
  DALI_TEST_EQUALS(finished, 2u, TEST_LOCATION);
  DALI_TEST_CHECK(!pageB.IsVisible());
  END_TEST;
}

// The View that loses the key-input target role pops the page that is being pushed: the outer Push() does not go on
// with the focus of the page that is current again.
int UtcDaliNavigatorFocusKeyInputTargetReleaseCallbackPopsP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus  = FocusManager::Get();
  View       pageA  = NewPage();
  View       pageB  = NewPage();
  TextButton a1     = AddButton(pageA);
  View       target = View::New();
  pageA.Add(target);
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusByKey(a1));
  application.SendNotification();
  application.Render();
  // The application routes the keys to another View of the page than the focused one.
  DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::SetKeyInputTarget(target));
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);
  bool done = false;
  target.FocusChangedSignal().Connect(&tracker, [&](View, bool gained)
  {
    if(!done && !gained)
    {
      done = true;
      navigator.Pop(false);
    }
  });
  navigator.Push(pageB, false);
  DALI_TEST_CHECK(done);
  DALI_TEST_CHECK(navigator.GetCurrentView() == pageA);
  DALI_TEST_CHECK(!pageB.GetParent());
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);
  END_TEST;
}

// The View that loses the key-input target role places the focus elsewhere: that focus wins over the focus that
// Navigator would give back.
int UtcDaliNavigatorFocusKeyInputTargetReleaseCallbackMovesFocusP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus   = FocusManager::Get();
  TextButton outside = TextButton::New("Outside");
  application.GetScene().Add(outside);
  View       pageA   = NewPage();
  View       pageB   = NewPage();
  TextButton a1      = AddButton(pageA);
  View       targetB = View::New();
  pageB.Add(targetB);
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusByKey(a1));
  navigator.Push(pageB, false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  application.SendNotification();
  application.Render();
  DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::SetKeyInputTarget(targetB));
  targetB.FocusChangedSignal().Connect(&tracker, [&](View, bool gained)
  {
    if(!gained) focus.SetCurrentFocusView(outside);
  });
  navigator.Pop(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);
  END_TEST;
}

// A page that handles the keys itself, as the key-input target, gets no key while a page or a Dialog covers it, and is
// the target again when it is current again.
int UtcDaliNavigatorFocusKeyInputTargetGivenBackP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto     focus  = FocusManager::Get();
  View     player = NewPage();
  unsigned keys   = 0u;
  player.KeyEventSignal().Connect(&tracker, [&keys](View, KeyEvent event)
  {
    if(event.GetState() == KeyEvent::DOWN) ++keys;
    return true;
  });
  navigator.Push(player, false);
  application.SendNotification();
  application.Render();
  DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::SetKeyInputTarget(player));
  PressKey(application, "a", "a");
  DALI_TEST_EQUALS(keys, 1u, TEST_LOCATION);

  // A page covers it: first for a user who touches, then for one who works with keys and has the focus in that page.
  for(bool byKey : {false, true})
  {
    if(byKey) PressKey(application, "Return");
    const unsigned before = keys;
    View           page   = NewPage();
    TextButton     p1     = AddButton(page);
    navigator.Push(page, false);
    DALI_TEST_CHECK(byKey ? focus.GetCurrentFocusView() == p1 : !focus.GetCurrentFocusView());
    DALI_TEST_CHECK(!Dali::Ui::Extension::FocusManager::IsKeyInputTarget(player));
    PressKey(application, "a", "a");
    DALI_TEST_EQUALS(keys, before, TEST_LOCATION);
    navigator.Pop(false);
    DALI_TEST_CHECK(!focus.GetCurrentFocusView());
    DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::IsKeyInputTarget(player));
    PressKey(application, "a", "a");
    DALI_TEST_EQUALS(keys, before + 1u, TEST_LOCATION);
  }

  // A Dialog covers it and takes the focus of the key user.
  auto       dialog = Dialog::New();
  View       body   = NewPage();
  TextButton d1     = AddButton(body);
  dialog.SetBodyView(body);
  DialogPostOptions options;
  options.SetAnimated(false);
  DALI_TEST_CHECK(dialog.Post(navigator, options));
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == d1);
  DALI_TEST_CHECK(!Dali::Ui::Extension::FocusManager::IsKeyInputTarget(player));
  const unsigned beforeDialog = keys;
  PressKey(application, "a", "a");
  DALI_TEST_EQUALS(keys, beforeDialog, TEST_LOCATION);
  dialog.Dismiss(false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::IsKeyInputTarget(player));
  PressKey(application, "a", "a");
  DALI_TEST_EQUALS(keys, beforeDialog + 1u, TEST_LOCATION);

  // A View of the page that is hidden meanwhile does not get the role back.
  View target = View::New();
  player.Add(target);
  application.SendNotification();
  application.Render();
  DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::SetKeyInputTarget(target));
  navigator.Push(NewPage(), false);
  DALI_TEST_CHECK(!Dali::Ui::Extension::FocusManager::IsKeyInputTarget(target));
  target.SetVisible(false);
  navigator.Pop(false);
  DALI_TEST_CHECK(!Dali::Ui::Extension::FocusManager::IsKeyInputTarget(target));
  END_TEST;
}

// A page that handles its keys itself can have buttons too, like a player page. None of them is focused unasked: not when
// the page is opened and takes the keys in PageWillAppearSignal(), and not when a Dialog, a page or a plain View that
// covered it leaves. The page has the keys then, whether the user works with keys or touches.
int UtcDaliNavigatorFocusKeyHandlingPageWithButtonsP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              focus = FocusManager::Get();
  for(bool animated : {false, true})
  {
    for(bool byKey : {false, true})
    {
      ConnectionTracker tracker;
      auto              navigator = Navigator::New();
      application.GetScene().Add(navigator);
      View       home   = NewPage();
      TextButton h1     = AddButton(home);
      View       player = NewPage();
      AddButton(player);
      unsigned keys = 0u;
      player.KeyEventSignal().Connect(&tracker, [&keys](View, KeyEvent event)
      {
        if(event.GetState() == KeyEvent::DOWN) ++keys;
        return true;
      });
      bool armed = true;
      navigator.PageWillAppearSignal().Connect(&tracker, [&](Navigator, View appearing, bool)
      {
        if(!armed || appearing != player) return;
        armed = false;
        Dali::Ui::Extension::FocusManager::SetKeyInputTarget(player);
      });
      // Right seeks in the player and tells Navigator that the user works with keys; a letter does not.
      auto playerHasKeys = [&]()
      {
        const unsigned before = keys;
        PressKey(application, byKey ? "Right" : "a", byKey ? "" : "a");
        return !focus.GetCurrentFocusView() && Dali::Ui::Extension::FocusManager::IsKeyInputTarget(player) && keys == before + 1u;
      };
      navigator.Push(home, false);
      if(byKey)
      {
        DALI_TEST_CHECK(FocusAsKeyUser(application, h1));
      }

      navigator.Push(player, animated);
      DALI_TEST_CHECK(!armed);
      DALI_TEST_CHECK(!focus.GetCurrentFocusView());
      Advance(application);
      DALI_TEST_CHECK(playerHasKeys());
      for(int cover : {0, 1, 2})
      {
        View              over   = NewPage();
        TextButton        o1     = AddButton(over);
        auto              dialog = Dialog::New();
        DialogPostOptions options;
        options.SetAnimated(animated);
        if(cover == 0) dialog.SetBodyView(over);
        if(cover == 0) dialog.Post(navigator, options);
        if(cover == 1) navigator.Push(over, animated);
        if(cover == 2) navigator.PushModal(over, animated);
        DALI_TEST_CHECK(byKey ? focus.GetCurrentFocusView() == o1 : !focus.GetCurrentFocusView());
        DALI_TEST_CHECK(!Dali::Ui::Extension::FocusManager::IsKeyInputTarget(player));
        Advance(application);
        if(cover == 0) dialog.Dismiss(animated);
        if(cover == 1) navigator.Pop(animated);
        if(cover == 2) navigator.PopModal(animated);
        DALI_TEST_CHECK(!focus.GetCurrentFocusView());
        DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::IsKeyInputTarget(player));
        Advance(application);
        DALI_TEST_CHECK(playerHasKeys());
      }
      application.GetScene().Remove(navigator);
    }
  }
  END_TEST;
}

// The View that has the focus and the View that handles the keys can be different ones. Both have their role again when
// their page is current again. What a Will callback decides wins: another View that it makes the key-input target, focus
// that it places, which gets the keys, and focus that it clears.
int UtcDaliNavigatorFocusKeyHandlerAndFocusReturnP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus   = FocusManager::Get();
  auto       window  = application.GetWindow();
  View       pageA   = NewPage();
  View       pageB   = NewPage();
  TextButton a1      = AddButton(pageA);
  TextButton a2      = AddButton(pageA);
  TextButton b1      = AddButton(pageB);
  View       handler = View::New();
  View       other   = View::New();
  pageA.Add(handler);
  pageA.Add(other);
  int step = 0;
  navigator.PageWillAppearSignal().Connect(&tracker, [&](Navigator, View appearing, bool)
  {
    if(appearing != pageA) return;
    if(step == 1) Dali::Ui::Extension::FocusManager::SetKeyInputTarget(other);
    if(step == 2) focus.SetCurrentFocusView(a1);
    if(step == 3) focus.ClearFocus(window);
  });
  navigator.Push(pageA, false);
  application.SendNotification();
  application.Render();
  DALI_TEST_CHECK(FocusAsKeyUser(application, a2));
  for(step = 0; step < 4; ++step)
  {
    DALI_TEST_CHECK(focus.SetCurrentFocusView(a2));
    DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::SetKeyInputTarget(handler));
    navigator.Push(pageB, false);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
    DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::IsKeyInputTarget(b1));
    navigator.Pop(false);
    View focused = step == 2 ? View(a1) : (step == 3 ? View() : View(a2));
    View target  = step == 1 ? other : (step == 2 ? View(a1) : handler);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == focused);
    DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::IsKeyInputTarget(target));
  }
  END_TEST;
}

// A page that handles its keys itself is revealed while its Window is in the background, which takes no new key-input
// target. The page has the keys when the Window is active again, and none of its buttons is focused, unless one had the
// focus before: that one has it again, and the page has the keys all the same.
int UtcDaliNavigatorFocusBackgroundKeyHandlingPageP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              focus  = FocusManager::Get();
  auto              window = application.GetWindow();
  for(bool byKey : {false, true})
  {
    auto navigator = Navigator::New();
    application.GetScene().Add(navigator);
    View       player = NewPage();
    View       list   = NewPage();
    TextButton l1     = AddButton(list);
    TextButton button = AddButton(player);
    navigator.Push(player, false);
    application.SendNotification();
    application.Render();
    DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::SetKeyInputTarget(player));
    navigator.Push(list, false);
    DALI_TEST_CHECK(byKey ? FocusAsKeyUser(application, l1) : FocusWithoutIndication(l1));

    window.Lower();
    navigator.Pop(false);
    application.SendNotification();
    window.Raise();
    application.SendNotification();
    DALI_TEST_CHECK(!focus.GetCurrentFocusView());
    DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::IsKeyInputTarget(player));

    DALI_TEST_CHECK(focus.SetCurrentFocusView(button));
    DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::SetKeyInputTarget(player));
    navigator.Push(list, false);
    window.Lower();
    navigator.Pop(false);
    application.SendNotification();
    window.Raise();
    application.SendNotification();
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == button);
    DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::IsKeyInputTarget(player));
    application.GetScene().Remove(navigator);
  }
  END_TEST;
}

// The View that loses the key-input target role hands it to another View of the covered page: that View loses it as
// well, animated or not, and the first one gets it back. Two Views that hand the role to each other do not keep the
// operation from returning.
int UtcDaliNavigatorFocusKeyInputTargetRetargetReleasedP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  View pageA  = NewPage();
  View first  = View::New();
  View second = View::New();
  pageA.Add(first);
  pageA.Add(second);
  unsigned keys     = 0u;
  bool     pingPong = false;
  for(View view : {first, second})
  {
    view.KeyEventSignal().Connect(&tracker, [&keys](View, KeyEvent)
    {
      ++keys;
      return true;
    });
  }
  first.FocusChangedSignal().Connect(&tracker, [&](View, bool gained)
  {
    if(!gained) Dali::Ui::Extension::FocusManager::SetKeyInputTarget(second);
  });
  second.FocusChangedSignal().Connect(&tracker, [&](View, bool gained)
  {
    if(!gained && pingPong) Dali::Ui::Extension::FocusManager::SetKeyInputTarget(first);
  });
  navigator.Push(pageA, false);
  application.SendNotification();
  application.Render();
  DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::SetKeyInputTarget(first));

  for(bool animated : {false, true})
  {
    navigator.Push(NewPage(), animated);
    DALI_TEST_CHECK(!Dali::Ui::Extension::FocusManager::IsKeyInputTarget(first));
    DALI_TEST_CHECK(!Dali::Ui::Extension::FocusManager::IsKeyInputTarget(second));
    PressKey(application, "a", "a");
    DALI_TEST_EQUALS(keys, 0u, TEST_LOCATION);
    Advance(application);
    navigator.Pop(false);
    DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::IsKeyInputTarget(first));
  }

  pingPong = true;
  navigator.Push(NewPage(), false);
  DALI_TEST_CHECK(navigator.GetNavigationStackCount() == 2u);
  DALI_TEST_CHECK(!pageA.IsVisible());
  END_TEST;
}

// The role is not given back while a View that the application has focused meanwhile has the focus, and Navigator does not
// undo a key-input target that the application sets in a hidden page.
int UtcDaliNavigatorFocusKeyInputTargetNotStolenP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus   = FocusManager::Get();
  TextButton outside = TextButton::New("Outside");
  application.GetScene().Add(outside);
  View pageA  = NewPage();
  View target = View::New();
  pageA.Add(target);
  navigator.Push(pageA, false);
  application.SendNotification();
  application.Render();
  DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::SetKeyInputTarget(target));

  navigator.Push(NewPage(), false);
  DALI_TEST_CHECK(!Dali::Ui::Extension::FocusManager::IsKeyInputTarget(target));
  DALI_TEST_CHECK(focus.SetCurrentFocusView(outside));
  navigator.Pop(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);
  DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::IsKeyInputTarget(outside));
  DALI_TEST_CHECK(!Dali::Ui::Extension::FocusManager::IsKeyInputTarget(target));

  // The application's own request for a View of a hidden page stands.
  focus.ClearFocus(application.GetWindow());
  navigator.Push(NewPage(), false);
  DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::SetKeyInputTarget(target));
  DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::IsKeyInputTarget(target));
  END_TEST;
}

// A key-input target set in the view that covered a page is released before the focus that Navigator cleared is
// given back, and the keys then go to the returned View.
int UtcDaliNavigatorFocusKeyInputTargetBeforeReturnedFocusP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus   = FocusManager::Get();
  View       pageA   = NewPage();
  View       pageB   = NewPage();
  TextButton a1      = AddButton(pageA);
  View       targetB = View::New();
  pageB.Add(targetB);
  unsigned a1Clicks = 0u;
  a1.ClickedSignal().Connect(&tracker, [&a1Clicks](View, InputEvent)
  { ++a1Clicks; });
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusByKey(a1));

  // Page B takes no focus, so Navigator clears it; the application then routes the keys to a View of page B.
  navigator.Push(pageB, false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  application.SendNotification();
  application.Render();
  DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::SetKeyInputTarget(targetB));

  navigator.Pop(false);
  DALI_TEST_CHECK(!Dali::Ui::Extension::FocusManager::IsKeyInputTarget(targetB));
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);
  DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::IsKeyInputTarget(a1));
  application.SendNotification();
  application.Render();
  PressReturn(application);
  DALI_TEST_EQUALS(a1Clicks, 1u, TEST_LOCATION);
  END_TEST;
}

// A Dialog posted while a View outside the Navigator has the focus of a key user takes that focus, so the keys work
// in the Dialog, and gives it back to that View when it is dismissed.
int UtcDaliNavigatorFocusDialogTakesOutsideFocusP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              navigator = NewPlacedNavigator(application);
  auto              focus     = FocusManager::Get();
  TextButton        outside   = TextButton::New("Outside");
  application.GetScene().Add(outside);
  View       page = NewPage();
  TextButton p1   = AddButton(page);
  navigator.Push(page, false);
  auto       dialog = Dialog::New();
  View       body   = NewPage();
  TextButton d1     = AddButton(body);
  dialog.SetBodyView(body);
  DialogPostOptions options;
  options.SetAnimated(false);
  unsigned outsideClicks = 0u;
  unsigned dialogClicks  = 0u;
  outside.ClickedSignal().Connect(&tracker, [&outsideClicks](View, InputEvent)
  { ++outsideClicks; });
  d1.ClickedSignal().Connect(&tracker, [&dialogClicks](View, InputEvent)
  { ++dialogClicks; });
  DALI_TEST_CHECK(FocusAsKeyUser(application, outside));

  DALI_TEST_CHECK(dialog.Post(navigator, options));
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == d1);
  DALI_TEST_CHECK(IsIndicated(d1));
  application.SendNotification();
  application.Render();
  PressReturn(application);
  DALI_TEST_EQUALS(dialogClicks, 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(outsideClicks, 0u, TEST_LOCATION);

  dialog.Dismiss(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);
  DALI_TEST_CHECK(IsIndicated(outside));
  DALI_TEST_CHECK(focus.GetCurrentFocusView() != p1);

  // A Navigator that only hosts Dialogs has no page: the View outside gets the focus back all the same.
  auto host = Navigator::New();
  application.GetScene().Add(host);
  DALI_TEST_CHECK(dialog.Post(host, options));
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == d1);
  dialog.Dismiss(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);
  END_TEST;
}

// A Dialog takes the focus of a key user from outside the Navigator also while its content is still loading: no View has
// the focus until one appears in the Dialog that takes it. When the Dialog leaves, the View outside has the focus again,
// whatever happened in between, unless somebody has focused another View meanwhile.
int UtcDaliNavigatorFocusLateDialogTakesOutsideFocusP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = NewPlacedNavigator(application);
  auto              focus     = FocusManager::Get();
  TextButton        outside   = TextButton::New("Outside");
  TextButton        other     = TextButton::New("Other");
  application.GetScene().Add(outside);
  application.GetScene().Add(other);
  View page = NewPage();
  AddButton(page);
  navigator.Push(page, false);
  DialogPostOptions options;
  options.SetAnimated(false);
  auto       second = Dialog::New();
  View       body2  = NewPage();
  TextButton e1     = AddButton(body2);
  second.SetBodyView(body2);
  auto loading = Dialog::New();
  loading.SetBodyView(NewPage());

  enum Meanwhile
  {
    NOTHING,
    FOCUS_MOVES,
    TOUCH,
    DISMISSED,
    SECOND_DIALOG,
    LOADING_DIALOG,
    CALLBACK_DIALOG
  };
  for(auto meanwhile : {NOTHING, FOCUS_MOVES, TOUCH, DISMISSED, SECOND_DIALOG, LOADING_DIALOG, CALLBACK_DIALOG})
  {
    auto dialog = Dialog::New();
    View body   = NewPage();
    dialog.SetBodyView(body);
    DALI_TEST_CHECK(FocusAsKeyUser(application, outside));
    DALI_TEST_CHECK(dialog.Post(navigator, options));
    Advance(application);
    DALI_TEST_CHECK(!focus.GetCurrentFocusView());

    if(meanwhile == FOCUS_MOVES)
    {
      DALI_TEST_CHECK(focus.SetCurrentFocusView(other));
    }
    if(meanwhile == TOUCH) Tap(application, navigator, 300.0f, 600.0f);
    if(meanwhile == DISMISSED) dialog.Dismiss(false);
    if(meanwhile == SECOND_DIALOG)
    {
      DALI_TEST_CHECK(second.Post(navigator, options));
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == e1);
      second.Dismiss(false);
      DALI_TEST_CHECK(!focus.GetCurrentFocusView());
      DALI_TEST_CHECK(second.Post(navigator, options));
    }
    if(meanwhile == LOADING_DIALOG)
    {
      DALI_TEST_CHECK(loading.Post(navigator, options));
      Advance(application);
      loading.Dismiss(false);
      DALI_TEST_CHECK(!focus.GetCurrentFocusView());
    }
    if(meanwhile == CALLBACK_DIALOG)
    {
      // FocusManager changes no focus while this callback runs, so both moves are made after it.
      ActionFallback fallback;
      fallback.action = [&]()
      {
        second.Post(navigator, options);
        second.Dismiss(false);
      };
      focus.SetFocusNavigationFallback(FocusNavigationCallback::New(&fallback, &ActionFallback::Navigate));
      PressKey(application, "Right");
      focus.SetFocusNavigationFallback({});
      DALI_TEST_CHECK(!fallback.action);
      DALI_TEST_CHECK(!focus.GetCurrentFocusView());
    }

    TextButton d1 = AddButton(body);
    application.SendNotification();
    if(meanwhile == SECOND_DIALOG)
    {
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == e1);
      second.Dismiss(false);
    }
    const bool taken = meanwhile != FOCUS_MOVES && meanwhile != TOUCH && meanwhile != DISMISSED;
    View       kept  = meanwhile == FOCUS_MOVES ? other : meanwhile == DISMISSED ? outside : View();
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == (taken ? View(d1) : kept));
    DALI_TEST_CHECK(!taken || IsIndicated(d1));
    dialog.Dismiss(false);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == (meanwhile == FOCUS_MOVES ? other : outside));
    DALI_TEST_CHECK(!taken || IsIndicated(outside));
  }

  // The user has left the first Dialog for a View outside, and opens the second one from there: that View has the focus
  // again when the second Dialog leaves.
  auto first = Dialog::New();
  View body1 = NewPage();
  AddButton(body1);
  first.SetBodyView(body1);
  DALI_TEST_CHECK(first.Post(navigator, options));
  DALI_TEST_CHECK(FocusAsKeyUser(application, outside));
  DALI_TEST_CHECK(second.Post(navigator, options));
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == e1);
  second.Dismiss(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);
  first.Dismiss(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);
  END_TEST;
}

// A Dialog of one Navigator took the focus from a View inside another one, which goes on before the Dialog leaves, or
// right after it. The user finds the focus in the view that the other Navigator shows then, as if there were one Navigator.
int UtcDaliNavigatorFocusOtherNavigatorGoesOnP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              focus = FocusManager::Get();
  enum Step
  {
    REPLACE,
    RESTART,
    LOADING,
    DISABLE,
    COME_AND_GO
  };
  for(auto step : {REPLACE, RESTART, LOADING, DISABLE, COME_AND_GO})
  {
    for(bool animated : {false, true})
    {
      for(bool dismissFirst : {false, true})
      {
        auto navigator = Navigator::New();
        auto host      = Navigator::New();
        application.GetScene().Add(navigator);
        application.GetScene().Add(host);
        View       home  = NewPage();
        View       page  = NewPage();
        View       next  = NewPage();
        TextButton h1    = AddButton(home);
        TextButton h2    = AddButton(home);
        TextButton p1    = AddButton(page);
        TextButton n1    = step == LOADING ? TextButton() : AddButton(next);
        auto       dialog = Dialog::New();
        View       body   = NewPage();
        TextButton d1     = AddButton(body);
        dialog.SetBodyView(body);
        DialogPostOptions options;
        options.SetAnimated(animated);
        navigator.Push(home, false);
        DALI_TEST_CHECK(FocusAsKeyUser(application, h2));
        if(step == REPLACE || step == RESTART) navigator.Push(page, false);
        View opener = step == REPLACE || step == RESTART ? p1 : h2;
        DALI_TEST_CHECK(focus.GetCurrentFocusView() == opener);
        DALI_TEST_CHECK(dialog.Post(host, options));
        Advance(application);
        DALI_TEST_CHECK(focus.GetCurrentFocusView() == d1);

        if(dismissFirst) dialog.Dismiss(animated);
        if(step == REPLACE) navigator.Pop(animated);
        if(step == RESTART) navigator.Clear();
        if(step == DISABLE) h2.SetEnabled(false);
        if(step != DISABLE) navigator.Push(next, animated);
        if(step == COME_AND_GO) navigator.Pop(animated);
        if(!dismissFirst)
        {
          Advance(application);
          DALI_TEST_CHECK(focus.GetCurrentFocusView() == d1);
          dialog.Dismiss(animated);
        }
        Advance(application);
        if(step == LOADING)
        {
          DALI_TEST_CHECK(!focus.GetCurrentFocusView());
          n1 = AddButton(next);
          application.SendNotification();
        }
        View expected = step == DISABLE ? h1 : (step == COME_AND_GO ? h2 : n1);
        // Disabled after the Dialog has given the focus back, h2 has lost it like any View that is disabled.
        if(step == DISABLE && dismissFirst) expected = View();
        DALI_TEST_CHECK(focus.GetCurrentFocusView() == expected);
        DALI_TEST_CHECK(!expected || IsIndicated(expected));

        // The home page still remembers its View.
        if(step == REPLACE || step == LOADING)
        {
          navigator.Pop(animated);
          DALI_TEST_CHECK(focus.GetCurrentFocusView() == h2);
        }
        application.GetScene().Remove(navigator);
        application.GetScene().Remove(host);
        Advance(application);
      }
    }
  }
  END_TEST;
}

// The Navigator around the one that held the View goes on while a Dialog of a third Navigator has the focus: the user finds
// the focus in the page that is shown where the View was, and on the View again when its page is shown again.
int UtcDaliNavigatorFocusOuterNavigatorGoesOnP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              focus = FocusManager::Get();
  for(bool animated : {false, true})
  {
    for(bool leaves : {false, true})
    {
      for(bool dismissFirst : {false, true})
      {
        auto outer = Navigator::New();
        auto host  = Navigator::New();
        application.GetScene().Add(outer);
        application.GetScene().Add(host);
        View       home  = NewPage();
        TextButton home1 = AddButton(home);
        View       tabs  = NewPage();
        auto       inner = Navigator::New();
        AddButton(tabs);
        tabs.Add(inner);
        View list = NewPage();
        AddButton(list);
        TextButton item  = AddButton(list);
        View       next  = NewPage();
        TextButton next1 = AddButton(next);
        auto       dialog = Dialog::New();
        View       body   = NewPage();
        TextButton d1     = AddButton(body);
        dialog.SetBodyView(body);
        DialogPostOptions options;
        options.SetAnimated(animated);
        inner.Push(list, false);
        outer.Push(home, false);
        outer.Push(tabs, false);
        DALI_TEST_CHECK(FocusAsKeyUser(application, item));
        DALI_TEST_CHECK(dialog.Post(host, options));
        Advance(application);
        DALI_TEST_CHECK(focus.GetCurrentFocusView() == d1);

        if(dismissFirst) dialog.Dismiss(animated);
        if(leaves)
          outer.Pop(animated);
        else
          outer.Push(next, animated);
        if(!dismissFirst)
        {
          Advance(application);
          DALI_TEST_CHECK(focus.GetCurrentFocusView() == d1);
          dialog.Dismiss(animated);
        }
        View expected = leaves ? home1 : next1;
        DALI_TEST_CHECK(focus.GetCurrentFocusView() == expected);
        DALI_TEST_CHECK(IsIndicated(expected));
        Advance(application);
        DALI_TEST_CHECK(focus.GetCurrentFocusView() == expected);
        if(!leaves)
        {
          outer.Pop(animated);
          DALI_TEST_CHECK(focus.GetCurrentFocusView() == item);
        }
        application.GetScene().Remove(outer);
        application.GetScene().Remove(host);
        Advance(application);
      }
    }
  }
  END_TEST;
}

// Both Navigators around the View go on while a Dialog of a third one has the focus, and the Dialog leaves while the page
// with the inner one still fades out: the user finds the focus in the new view of the outer one, not in the page that is
// leaving. So does a user whose keys the outer one has not seen, because it was hidden meanwhile.
int UtcDaliNavigatorFocusBothNavigatorsGoOnP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              focus = FocusManager::Get();
  for(bool hidden : {false, true})
  {
    auto outer = Navigator::New();
    auto host  = Navigator::New();
    application.GetScene().Add(outer);
    application.GetScene().Add(host);
    View tabs  = NewPage();
    auto inner = Navigator::New();
    tabs.Add(inner);
    View              list    = NewPage();
    View              detail  = NewPage();
    View              next    = NewPage();
    View              body    = NewPage();
    TextButton        item    = AddButton(list);
    TextButton        detail1 = AddButton(detail);
    TextButton        next1   = AddButton(next);
    TextButton        d1      = AddButton(body);
    auto              dialog  = Dialog::New();
    DialogPostOptions options;
    dialog.SetBodyView(body);
    options.SetAnimated(false);
    inner.Push(list, false);
    outer.Push(tabs, false);
    DALI_TEST_CHECK(FocusAsKeyUser(application, item));
    DALI_TEST_CHECK(dialog.Post(host, options));
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == d1);
    if(hidden)
    {
      outer.SetVisible(false);
      outer.SetVisible(true);
    }

    inner.Push(detail, false);
    outer.Push(next, true);
    dialog.Dismiss(false);
    DALI_TEST_CHECK(tabs.IsVisible());
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == next1);
    DALI_TEST_CHECK(IsIndicated(next1));
    Advance(application);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == next1);

    // The page with the inner Navigator is shown again: the focus goes to the view that it shows by now.
    outer.Pop(false);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == detail1);
    application.GetScene().Remove(outer);
    application.GetScene().Remove(host);
    Advance(application);
  }
  END_TEST;
}

// A Dialog that the user cannot reach takes no focus: one in a page that another Navigator covers, also while that one
// still plays its transition, one behind the Dialog of another Navigator, and one in a part of the Window that is disabled.
// The one behind has the focus when the Dialog in front has left.
int UtcDaliNavigatorFocusDialogBehindTakesNothingP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              focus = FocusManager::Get();
  for(bool animated : {false, true})
  {
    auto outer = Navigator::New();
    application.GetScene().Add(outer);
    View       tabs  = NewPage();
    TextButton tab   = AddButton(tabs);
    auto       inner = Navigator::New();
    tabs.Add(inner);
    View list = NewPage();
    AddButton(list);
    View       full = NewPage();
    TextButton f1   = AddButton(full);
    auto       front      = Dialog::New();
    View       frontBody  = NewPage();
    TextButton front1     = AddButton(frontBody);
    auto       behind     = Dialog::New();
    View       behindBody = NewPage();
    TextButton behind1    = AddButton(behindBody);
    front.SetBodyView(frontBody);
    behind.SetBodyView(behindBody);
    DialogPostOptions options;
    options.SetAnimated(animated);
    inner.Push(list, false);
    outer.Push(tabs, false);

    // The page with the inner Navigator is being covered by a page, or by a Dialog.
    for(bool byDialog : {false, true})
    {
      DALI_TEST_CHECK(FocusAsKeyUser(application, tab));
      if(byDialog)
        front.Post(outer, options);
      else
        outer.Push(full, animated);
      View current = byDialog ? front1 : f1;
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == current);
      DALI_TEST_CHECK(behind.Post(inner, options));
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == current);
      Advance(application);
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == current);
      behind.Dismiss(animated);
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == current);
      Advance(application);
      if(byDialog)
        front.Dismiss(animated);
      else
        outer.Pop(animated);
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == tab);
      Advance(application);
    }

    // Two Navigators side by side: the later one is in front.
    auto host = Navigator::New();
    application.GetScene().Add(host);
    DALI_TEST_CHECK(FocusAsKeyUser(application, tab));
    DALI_TEST_CHECK(front.Post(host, options));
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == front1);
    DALI_TEST_CHECK(behind.Post(outer, options));
    Advance(application);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == front1);
    front.Dismiss(animated);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == behind1);
    DALI_TEST_CHECK(IsIndicated(behind1));
    Advance(application);
    DALI_TEST_CHECK(front.Post(host, options)); // The Dialog in front takes the focus from the one behind.
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == front1);
    Advance(application);
    front.Dismiss(animated);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == behind1);
    behind.Dismiss(animated);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == tab);
    Advance(application);

    host.SetEnabled(false);
    DALI_TEST_CHECK(front.Post(host, options));
    Advance(application);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == tab);
    front.Dismiss(animated);
    Advance(application);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == tab);
    application.GetScene().Remove(outer);
    application.GetScene().Remove(host);
    Advance(application);
  }
  END_TEST;
}

// The page of a tab that handles its keys itself, like a player page, is left through a Dialog of the Navigator around the
// tabs: the list below has the focus on the item that the user had left, and the player keeps no keys. If the page stays,
// it has the keys again, and none of its buttons is focused.
int UtcDaliNavigatorFocusOtherNavigatorKeyHandlingPageP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              focus = FocusManager::Get();
  for(bool animated : {false, true})
  {
    for(int order = 0; order < 3; ++order)
    {
      auto outer = Navigator::New();
      application.GetScene().Add(outer);
      View tabPage = NewPage();
      auto inner   = Navigator::New();
      tabPage.Add(inner);
      View list = NewPage();
      AddButton(list);
      TextButton item   = AddButton(list);
      View       player = NewPage();
      AddButton(player);
      auto       dialog = Dialog::New();
      View       body   = NewPage();
      TextButton d1     = AddButton(body);
      dialog.SetBodyView(body);
      DialogPostOptions options;
      options.SetAnimated(animated);
      inner.Push(list, false);
      outer.Push(tabPage, false);
      DALI_TEST_CHECK(FocusAsKeyUser(application, item));
      inner.Push(player, false);
      focus.ClearFocus();
      DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::SetKeyInputTarget(player));
      DALI_TEST_CHECK(dialog.Post(outer, options));
      Advance(application);
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == d1);
      DALI_TEST_CHECK(!Dali::Ui::Extension::FocusManager::IsKeyInputTarget(player));

      if(order == 0) inner.Pop(animated);
      dialog.Dismiss(animated);
      if(order == 1) inner.Pop(animated);
      Advance(application);
      if(order == 2)
      {
        DALI_TEST_CHECK(!focus.GetCurrentFocusView());
        DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::IsKeyInputTarget(player));
        inner.Pop(animated);
        Advance(application);
      }
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == item);
      DALI_TEST_CHECK(IsIndicated(item));
      DALI_TEST_CHECK(!Dali::Ui::Extension::FocusManager::IsKeyInputTarget(player));
      application.GetScene().Remove(outer);
      Advance(application);
    }
  }
  END_TEST;
}

// A View outside an inner Navigator opens a Dialog there, and the Dialog opens a page of the Navigator around: the page has
// the focus, and the View that opened the Dialog has it again when the page leaves.
int UtcDaliNavigatorFocusInnerDialogOpensOuterPageP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              focus = FocusManager::Get();
  for(bool animated : {false, true})
  {
    for(bool dismissFirst : {false, true})
    {
      auto outer = Navigator::New();
      application.GetScene().Add(outer);
      View       tabPage = NewPage();
      TextButton tab     = AddButton(tabPage);
      auto       inner   = Navigator::New();
      tabPage.Add(inner);
      View list = NewPage();
      AddButton(list);
      View       full = NewPage();
      TextButton f1   = AddButton(full);
      auto       dialog = Dialog::New();
      View       body   = NewPage();
      TextButton d1     = AddButton(body);
      dialog.SetBodyView(body);
      DialogPostOptions options;
      options.SetAnimated(animated);
      inner.Push(list, false);
      outer.Push(tabPage, false);
      DALI_TEST_CHECK(FocusAsKeyUser(application, tab));
      DALI_TEST_CHECK(dialog.Post(inner, options));
      Advance(application);
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == d1);

      if(dismissFirst) dialog.Dismiss(animated);
      outer.Push(full, animated);
      if(!dismissFirst) dialog.Dismiss(animated);
      Advance(application);
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == f1);
      DALI_TEST_CHECK(IsIndicated(f1));
      outer.Pop(animated);
      Advance(application);
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == tab);
      DALI_TEST_CHECK(IsIndicated(tab));
      application.GetScene().Remove(outer);
      Advance(application);
    }
  }
  END_TEST;
}

// What happens to the focus that a Dialog took from outside when it leaves: a second Dialog in between changes
// nothing; focus that the application moved meanwhile stays; a View that is gone or hidden gets nothing, and the
// page under the Dialog takes the focus; after a touch the View still gets its focus back.
int UtcDaliNavigatorFocusDialogGivesOutsideFocusBackP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = NewPlacedNavigator(application);
  auto              focus     = FocusManager::Get();
  TextButton        outside   = TextButton::New("Outside");
  TextButton        other     = TextButton::New("Other");
  application.GetScene().Add(outside);
  application.GetScene().Add(other);
  View       page = NewPage();
  TextButton p1   = AddButton(page);
  navigator.Push(page, false);
  auto newDialog = [](TextButton& button)
  {
    auto dialog = Dialog::New();
    View body   = NewPage();
    button      = AddButton(body);
    dialog.SetBodyView(body);
    return dialog;
  };
  TextButton        d1;
  TextButton        e1;
  auto              first  = newDialog(d1);
  auto              second = newDialog(e1);
  DialogPostOptions options;
  options.SetAnimated(false);

  // A second Dialog over the first.
  DALI_TEST_CHECK(FocusAsKeyUser(application, outside));
  DALI_TEST_CHECK(first.Post(navigator, options));
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == d1);
  DALI_TEST_CHECK(second.Post(navigator, options));
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == e1);
  second.Dismiss(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == d1);
  first.Dismiss(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);

  // The application moved the focus meanwhile.
  DALI_TEST_CHECK(first.Post(navigator, options));
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == d1);
  DALI_TEST_CHECK(focus.SetCurrentFocusView(other));
  first.Dismiss(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == other);

  // After a touch: the Dialog still gives the focus back, and FocusManager does not indicate it.
  DALI_TEST_CHECK(FocusAsKeyUser(application, outside));
  DALI_TEST_CHECK(first.Post(navigator, options));
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == d1);
  Tap(application, navigator, 300.0f, 600.0f);
  first.Dismiss(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);
  DALI_TEST_CHECK(!IsIndicated(outside));

  // The View is hidden, or gone, when the Dialog leaves: the page under the Dialog takes the focus of the key user.
  for(bool hidden : {true, false})
  {
    DALI_TEST_CHECK(FocusAsKeyUser(application, outside));
    DALI_TEST_CHECK(first.Post(navigator, options));
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == d1);
    if(hidden)
    {
      outside.SetVisible(false);
    }
    else
    {
      outside.Unparent();
    }
    first.Dismiss(false);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == p1);
    outside.SetVisible(true);
  }
  END_TEST;
}

// Dialogs that follow each other: the first one took the focus of a key user from a View outside the Navigator, and
// its button posts the next Dialog and dismisses its own. The View outside gets the focus back when the last one
// leaves, in both orders of the two calls, animated or not, and with a plain modal View instead of the second Dialog.
int UtcDaliNavigatorFocusDialogChainGivesOutsideFocusBackP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = NewPlacedNavigator(application);
  auto              focus     = FocusManager::Get();
  TextButton        outside   = TextButton::New("Outside");
  application.GetScene().Add(outside);
  View       page = NewPage();
  TextButton p1   = AddButton(page);
  navigator.Push(page, false);
  auto newDialog = [](TextButton& button)
  {
    auto dialog = Dialog::New();
    View body   = NewPage();
    button      = AddButton(body);
    dialog.SetBodyView(body);
    return dialog;
  };
  TextButton d1;
  TextButton e1;
  auto       first  = newDialog(d1);
  auto       second = newDialog(e1);

  for(bool animated : {false, true})
  {
    DialogPostOptions options;
    options.SetAnimated(animated);
    for(bool postFirst : {true, false})
    {
      DALI_TEST_CHECK(FocusAsKeyUser(application, outside));
      DALI_TEST_CHECK(first.Post(navigator, options));
      Advance(application);
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == d1);
      if(postFirst)
      {
        DALI_TEST_CHECK(second.Post(navigator, options));
        first.Dismiss(animated);
      }
      else
      {
        first.Dismiss(animated);
        DALI_TEST_CHECK(second.Post(navigator, options));
      }
      Advance(application);
      DALI_TEST_EQUALS(navigator.GetModalStackCount(), 1u, TEST_LOCATION);
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == e1);
      second.Dismiss(animated);
      Advance(application);
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);
      DALI_TEST_CHECK(focus.GetCurrentFocusView() != p1);
    }

    // A plain View pushed with PushModal() over the Dialog, which then leaves from below it.
    View       plain = NewPage();
    TextButton q1    = AddButton(plain);
    DALI_TEST_CHECK(FocusAsKeyUser(application, outside));
    DALI_TEST_CHECK(first.Post(navigator, options));
    Advance(application);
    navigator.PushModal(plain, animated);
    Advance(application);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == q1);
    first.Dismiss(animated);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == q1);
    navigator.PopModal(animated);
    Advance(application);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);
  }

  // The Dialog above took the focus from outside itself: that View counts, and the older record ends.
  TextButton other = TextButton::New("Other");
  application.GetScene().Add(other);
  DialogPostOptions options;
  options.SetAnimated(false);
  DALI_TEST_CHECK(FocusAsKeyUser(application, outside));
  DALI_TEST_CHECK(first.Post(navigator, options));
  DALI_TEST_CHECK(focus.SetCurrentFocusView(other));
  DALI_TEST_CHECK(second.Post(navigator, options));
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == e1);
  first.Dismiss(false);
  second.Dismiss(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == other);
  END_TEST;
}

// Clear() gives the focus back like dismissing the Dialogs one by one: the View outside the Navigator from which a
// Dialog took the focus has it again, also when the Navigator has no page; focus that the application placed
// elsewhere stays; and a page that is pushed afterwards leaves it there.
int UtcDaliNavigatorFocusClearGivesOutsideFocusBackP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = NewPlacedNavigator(application);
  auto              focus     = FocusManager::Get();
  TextButton        outside   = TextButton::New("Outside");
  TextButton        other     = TextButton::New("Other");
  application.GetScene().Add(outside);
  application.GetScene().Add(other);
  auto newDialog = [](TextButton& button)
  {
    auto dialog = Dialog::New();
    View body   = NewPage();
    button      = AddButton(body);
    dialog.SetBodyView(body);
    return dialog;
  };
  TextButton        d1;
  TextButton        e1;
  auto              first  = newDialog(d1);
  auto              second = newDialog(e1);
  DialogPostOptions options;
  options.SetAnimated(false);

  // A Navigator that only hosts Dialogs.
  DALI_TEST_CHECK(FocusAsKeyUser(application, outside));
  DALI_TEST_CHECK(first.Post(navigator, options));
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == d1);
  navigator.Clear();
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);

  // A page under the Dialog, and a page pushed after Clear().
  View       page = NewPage();
  TextButton p1   = AddButton(page);
  navigator.Push(page, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);
  DALI_TEST_CHECK(first.Post(navigator, options));
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == d1);
  navigator.Clear();
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);
  navigator.Push(page, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() != p1);

  // Two Dialogs: the second took the focus from inside the first, so the first one's View outside gets it.
  DALI_TEST_CHECK(first.Post(navigator, options));
  DALI_TEST_CHECK(second.Post(navigator, options));
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == e1);
  navigator.Clear();
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);

  // Focus that the application placed elsewhere stays, also while the Window is in the background, and the record ends.
  for(bool background : {false, true})
  {
    DALI_TEST_CHECK(FocusAsKeyUser(application, outside));
    DALI_TEST_CHECK(first.Post(navigator, options));
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == d1);
    DALI_TEST_CHECK(focus.SetCurrentFocusView(other));
    if(background) application.GetWindow().Lower();
    navigator.Clear();
    if(background) application.GetWindow().Raise();
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == other);
  }
  focus.ClearFocus(application.GetWindow());
  navigator.Push(page, false);
  navigator.Clear();
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());

  // The View outside is hidden when the Navigator is cleared: nothing is focused.
  DALI_TEST_CHECK(FocusAsKeyUser(application, outside));
  DALI_TEST_CHECK(first.Post(navigator, options));
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == d1);
  outside.SetVisible(false);
  navigator.Clear();
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  END_TEST;
}

// The View outside the Navigator gets its focus back also when a focus callback starts another operation on the way:
// the button of the Dialog posts a second Dialog as soon as it has the focus.
int UtcDaliNavigatorFocusOutsideKeptThroughCallbacksP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              focus     = FocusManager::Get();
  auto              newDialog = [](TextButton& button)
  {
    auto dialog = Dialog::New();
    View body   = NewPage();
    button      = AddButton(body);
    dialog.SetBodyView(body);
    return dialog;
  };
  TextButton outside = TextButton::New("Outside");
  application.GetScene().Add(outside);
  for(bool animated : {false, true})
  {
    ConnectionTracker tracker;
    auto              navigator = Navigator::New();
    application.GetScene().Add(navigator);
    View              page = NewPage();
    TextButton        p1   = AddButton(page);
    TextButton        f1;
    TextButton        m1;
    auto              first = newDialog(f1);
    auto              more  = newDialog(m1);
    DialogPostOptions options;
    options.SetAnimated(animated);
    bool armed = true;
    focus.FocusChangedSignal().Connect(&tracker, [&](View, View current)
    {
      if(armed && current == f1)
      {
        armed = false;
        more.Post(navigator, options);
      }
    });
    navigator.Push(page, false);
    DALI_TEST_CHECK(FocusAsKeyUser(application, outside));

    DALI_TEST_CHECK(first.Post(navigator, options));
    Advance(application);
    DALI_TEST_CHECK(!armed);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == m1);
    more.Dismiss(animated);
    Advance(application);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == f1);
    first.Dismiss(animated);
    Advance(application);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() != p1);
    application.GetScene().Remove(navigator);
  }
  END_TEST;
}

// Clear() finishes the transition of a Dialog that took the focus from outside the Navigator, and a slot of that
// finish posts another Dialog, which stays. That Dialog has the focus, and the View outside gets it back when it leaves.
int UtcDaliNavigatorFocusClearMeetsDialogP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              focus     = FocusManager::Get();
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  TextButton outside = TextButton::New("Outside");
  application.GetScene().Add(outside);
  auto newDialog = [](TextButton& button)
  {
    auto dialog = Dialog::New();
    View body   = NewPage();
    button      = AddButton(body);
    dialog.SetBodyView(body);
    return dialog;
  };
  TextButton        f1;
  TextButton        l1;
  auto              first = newDialog(f1);
  auto              late  = newDialog(l1);
  DialogPostOptions animated;
  DialogPostOptions atOnce;
  animated.SetAnimated(true);
  atOnce.SetAnimated(false);
  bool armed = true;
  navigator.PageDidAppearSignal().Connect(&tracker, [&](Navigator, View, bool)
  {
    if(armed)
    {
      armed = false;
      late.Post(navigator, atOnce);
    }
  });
  DALI_TEST_CHECK(FocusAsKeyUser(application, outside));
  DALI_TEST_CHECK(first.Post(navigator, animated));
  application.SendNotification();
  application.Render(50);
  application.SendNotification();
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == f1);

  navigator.Clear();
  Advance(application);
  DALI_TEST_CHECK(!armed);
  DALI_TEST_EQUALS(navigator.GetModalStackCount(), 1u, TEST_LOCATION);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == l1);
  late.Dismiss(false);
  Advance(application);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);
  END_TEST;
}

// The same in a FocusNavigationCallback, where FocusManager moves no focus: a key in the Dialog dismisses it and clears
// the Navigator, and HiddenSignal() of the Dialog posts the next one. Right after the key that one has the focus, and the
// View outside gets it back when it leaves.
int UtcDaliNavigatorFocusClearInCallbackMeetsDialogP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              focus     = FocusManager::Get();
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  TextButton outside = TextButton::New("Outside");
  application.GetScene().Add(outside);
  ActionFallback fallback;
  focus.SetFocusNavigationFallback(FocusNavigationCallback::New(&fallback, &ActionFallback::Navigate));
  for(bool animated : {false, true})
  {
    ConnectionTracker tracker;
    auto              first     = Dialog::New();
    auto              late      = Dialog::New();
    View              firstBody = NewPage();
    View              lateBody  = NewPage();
    TextButton        f1        = AddButton(firstBody);
    TextButton        l1        = AddButton(lateBody);
    first.SetBodyView(firstBody);
    late.SetBodyView(lateBody);
    DialogPostOptions options;
    options.SetAnimated(animated);
    first.HiddenSignal().Connect(&tracker, [&](Dialog, DialogDismissReason)
    { late.Post(navigator, options); });
    DALI_TEST_CHECK(FocusAsKeyUser(application, outside));
    DALI_TEST_CHECK(first.Post(navigator, options));
    Advance(application);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == f1);
    fallback.action = [&]()
    {
      first.Dismiss(true);
      navigator.Clear();
    };

    PressKey(application, "Right");
    DALI_TEST_CHECK(late.IsPosted());
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == l1);
    DALI_TEST_CHECK(IsIndicated(l1));
    Advance(application);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == l1);
    late.Dismiss(animated);
    Advance(application);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);
    DALI_TEST_CHECK(IsIndicated(outside));
  }
  focus.SetFocusNavigationFallback({});
  END_TEST;
}

// Clear() finishes the transition of a Dialog, and a slot of that finish pushes a page below the Dialog. The page stays
// and is current when the Dialog and the other page have left, so a key user has the focus in it.
int UtcDaliNavigatorFocusClearMeetsPageP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              focus     = FocusManager::Get();
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  View       pageA  = NewPage();
  View       pageB  = NewPage();
  View       body   = NewPage();
  TextButton a1     = AddButton(pageA);
  TextButton b1     = AddButton(pageB);
  TextButton d1     = AddButton(body);
  auto       dialog = Dialog::New();
  dialog.SetBodyView(body);
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusAsKeyUser(application, a1));
  DialogPostOptions animated;
  animated.SetAnimated(true);
  bool armed = true;
  navigator.PageDidAppearSignal().Connect(&tracker, [&](Navigator, View, bool)
  {
    if(!armed) return;
    armed = false;
    navigator.Push(pageB, false);
  });
  DALI_TEST_CHECK(dialog.Post(navigator, animated));
  application.SendNotification();
  application.Render(50);
  application.SendNotification();
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == d1);

  navigator.Clear();
  Advance(application);
  DALI_TEST_CHECK(!armed);
  DALI_TEST_EQUALS(navigator.GetModalStackCount(), 0u, TEST_LOCATION);
  DALI_TEST_CHECK(navigator.GetCurrentView() == pageB);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
  END_TEST;
}

// Clear() takes a Dialog with the focus out of the Navigator, and the button that loses the focus pushes the page again
// that Clear() has just taken from the stack: the page stays, is shown, and has the focus of the key user.
int UtcDaliNavigatorFocusClearMeetsSamePageP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              focus     = FocusManager::Get();
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  View       page   = NewPage();
  View       body   = NewPage();
  TextButton p1     = AddButton(page);
  TextButton d1     = AddButton(body);
  auto       dialog = Dialog::New();
  dialog.SetBodyView(body);
  DialogPostOptions options;
  options.SetAnimated(false);
  navigator.Push(page, false);
  DALI_TEST_CHECK(FocusAsKeyUser(application, p1));
  DALI_TEST_CHECK(dialog.Post(navigator, options));
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == d1);
  bool armed = true;
  d1.FocusChangedSignal().Connect(&tracker, [&](View, bool gained)
  {
    if(!armed || gained) return;
    armed = false;
    navigator.Push(page, false);
  });

  navigator.Clear();
  Advance(application);
  DALI_TEST_CHECK(!armed);
  DALI_TEST_CHECK(!dialog.IsPosted());
  DALI_TEST_EQUALS(navigator.GetNavigationStackCount(), 1u, TEST_LOCATION);
  DALI_TEST_CHECK(navigator.GetCurrentView() == page);
  DALI_TEST_CHECK(page.GetParent() == navigator);
  DALI_TEST_CHECK(page.IsOnSceneVisible());
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == p1);
  END_TEST;
}

// A Dialog has taken the focus from outside the Navigator. While Clear() takes the Dialog out, the button that loses the
// focus pushes a page, or posts another Dialog. The result is the same as when that is done after Clear(): the View outside
// has the focus again, also when the page has a button, and the new Dialog takes it from there.
int UtcDaliNavigatorFocusClearMeetsNewViewP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = NewPlacedNavigator(application);
  auto              focus     = FocusManager::Get();
  TextButton        outside   = TextButton::New("Outside");
  application.GetScene().Add(outside);
  ActionFallback fallback;
  focus.SetFocusNavigationFallback(FocusNavigationCallback::New(&fallback, &ActionFallback::Navigate));
  DialogPostOptions options;
  options.SetAnimated(false);
  enum NewView
  {
    PAGE_WITH_BUTTON,
    PAGE_WITHOUT_FOCUS,
    DIALOG
  };
  for(auto newView : {PAGE_WITH_BUTTON, PAGE_WITHOUT_FOCUS, DIALOG})
  {
    // In a FocusNavigationCallback FocusManager gives no View the focus, so Navigator does it afterwards.
    for(bool inCallback : {false, true})
    {
      ConnectionTracker tracker;
      auto              first     = Dialog::New();
      auto              late      = Dialog::New();
      View              firstBody = NewPage();
      View              lateBody  = NewPage();
      View              page      = NewPage();
      TextButton        f1        = AddButton(firstBody);
      TextButton        l1        = AddButton(lateBody);
      if(newView == PAGE_WITH_BUTTON) AddButton(page);
      first.SetBodyView(firstBody);
      late.SetBodyView(lateBody);
      DALI_TEST_CHECK(FocusAsKeyUser(application, outside));
      DALI_TEST_CHECK(first.Post(navigator, options));
      Advance(application);
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == f1);
      bool armed = true;
      f1.FocusChangedSignal().Connect(&tracker, [&](View, bool gained)
      {
        if(gained || !armed) return;
        armed = false;
        if(newView == DIALOG)
          late.Post(navigator, options);
        else
          navigator.Push(page, false);
      });
      fallback.action = [&]()
      { navigator.Clear(); };
      if(inCallback)
        PressKey(application, "Right");
      else
        navigator.Clear();
      Advance(application);
      DALI_TEST_CHECK(!armed);
      DALI_TEST_CHECK(!first.IsPosted());
      if(newView == DIALOG)
      {
        DALI_TEST_CHECK(focus.GetCurrentFocusView() == l1);
        late.Dismiss(false);
        Advance(application);
      }
      else
      {
        DALI_TEST_CHECK(navigator.GetCurrentView() == page);
      }
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);
      DALI_TEST_CHECK(IsIndicated(outside));
      navigator.Clear();
    }
  }
  focus.SetFocusNavigationFallback({});

  // The modal View has taken the focus from a View in the page below, which leaves as well: that View has it for no moment.
  ConnectionTracker tracker;
  View              old    = NewPage();
  View              page   = NewPage();
  View              above  = NewPage();
  TextButton        old1   = AddButton(old);
  TextButton        page1  = AddButton(page);
  TextButton        above1 = AddButton(above);
  unsigned          told   = 0u;
  navigator.Push(old, false);
  navigator.PushModal(NewPage(), false);
  DALI_TEST_CHECK(FocusAsKeyUser(application, old1));
  navigator.PushModal(above, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == above1);
  old1.FocusChangedSignal().Connect(&tracker, [&told](View, bool gained)
  {
    if(gained) ++told;
  });
  above1.FocusChangedSignal().Connect(&tracker, [&](View, bool gained)
  {
    if(!gained && navigator.GetCurrentView() != page) navigator.Push(page, false);
  });
  navigator.Clear();
  application.SendNotification();
  DALI_TEST_EQUALS(told, 0u, TEST_LOCATION);
  DALI_TEST_CHECK(navigator.GetCurrentView() == page);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == page1);
  END_TEST;
}

// Only a DialogContainer takes the focus of a key user from outside the Navigator: a page and a plain modal View leave it,
// and so does every view for a user who touches and for focus that a Will callback placed outside.
int UtcDaliNavigatorFocusPageLeavesOutsideFocusP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              navigator = NewPlacedNavigator(application);
  auto              focus     = FocusManager::Get();
  TextButton        outside   = TextButton::New("Outside");
  TextButton        other     = TextButton::New("Other");
  application.GetScene().Add(outside);
  application.GetScene().Add(other);
  View pageA = NewPage();
  View pageB = NewPage();
  View plain = NewPage();
  AddButton(pageA);
  AddButton(pageB);
  AddButton(plain);
  auto dialog = Dialog::New();
  View body   = NewPage();
  AddButton(body);
  dialog.SetBodyView(body);
  DialogPostOptions options;
  options.SetAnimated(false);
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusAsKeyUser(application, outside));

  navigator.Push(pageB, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);
  navigator.PushModal(plain, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);
  navigator.PopModal(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);
  navigator.Pop(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);

  // Focus that a Will callback places outside is the application's choice.
  bool place = true;
  navigator.PageWillAppearSignal().Connect(&tracker, [&](Navigator, View, bool)
  {
    if(place) focus.SetCurrentFocusView(other);
  });
  DALI_TEST_CHECK(dialog.Post(navigator, options));
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == other);
  place = false;
  dialog.Dismiss(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == other);

  // A user who touches keeps the focus outside.
  Tap(application, navigator, 300.0f, 600.0f);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == other);
  DALI_TEST_CHECK(dialog.Post(navigator, options));
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == other);
  dialog.Dismiss(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == other);
  END_TEST;
}

// Focus that is not indicated, as after a tap, is released when its view is covered: a user who touches gets no View
// focused on its own in the new view. The covered view gets it back.
int UtcDaliNavigatorFocusUnindicatedFocusClearedP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = Navigator::New();
  navigator.SetPivot(Pivot::TOP_LEFT);
  navigator.SetParentOrigin(ParentOrigin::TOP_LEFT);
  navigator.SetRequestedWidth(200.0f);
  navigator.SetRequestedHeight(200.0f);
  application.GetScene().Add(navigator);
  auto            focus = FocusManager::Get();
  InteractiveView pageA = InteractiveView::New();
  InteractiveView pageB = InteractiveView::New();
  navigator.Push(pageA, false);

  // A tap focuses the page without indication; Push releases that focus instead of moving it.
  navigator.Measure(200, 200);
  navigator.Arrange(LayoutRect(0, 0, 200, 200));
  Advance(application);
  TestGenerateTap(application, 100.0f, 100.0f, 100u);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == pageA);
  DALI_TEST_CHECK(!pageA.GetState().Contains(ViewState::FOCUS_INDICATED));
  navigator.Push(pageB, false);
  DALI_TEST_CHECK(navigator.GetCurrentView() == pageB);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());

  // A tap focuses the new page. Pop gives the first page its focus back, still without indication.
  navigator.Measure(200, 200);
  navigator.Arrange(LayoutRect(0, 0, 200, 200));
  Advance(application);
  TestGenerateTap(application, 100.0f, 100.0f, 300u);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == pageB);
  navigator.Pop(false);
  DALI_TEST_CHECK(navigator.GetCurrentView() == pageA);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == pageA);
  DALI_TEST_CHECK(!pageA.GetState().Contains(ViewState::FOCUS_INDICATED));

  // Focus that code sets while no indicated focus exists is released as well.
  focus.ClearFocus(application.GetWindow());
  DALI_TEST_CHECK(focus.SetCurrentFocusView(pageA));
  navigator.Push(pageB, false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  END_TEST;
}

int UtcDaliNavigatorFocusTapNavigationGivesNoTouchFocusP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              navigator = Navigator::New();
  navigator.SetPivot(Pivot::TOP_LEFT);
  navigator.SetParentOrigin(ParentOrigin::TOP_LEFT);
  navigator.SetRequestedWidth(200.0f);
  navigator.SetRequestedHeight(200.0f);
  application.GetScene().Add(navigator);
  auto            focus = FocusManager::Get();
  InteractiveView pageA = InteractiveView::New();
  InteractiveView pageB = InteractiveView::New();
  pageA.ClickedSignal().Connect(&tracker, [&](View, InputEvent)
  { navigator.Push(pageB, false); });
  pageB.ClickedSignal().Connect(&tracker, [&](View, InputEvent)
  { navigator.Pop(true); });
  navigator.Push(pageA, false);

  // The tap whose click pushes pageB gives the covered pageA no focus on release.
  navigator.Measure(200, 200);
  navigator.Arrange(LayoutRect(0, 0, 200, 200));
  Advance(application);
  TestGenerateTap(application, 100.0f, 100.0f, 100u);
  DALI_TEST_CHECK(navigator.GetCurrentView() == pageB);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());

  // The tap whose click pops pageB gives no focus to pageB while it fades out.
  navigator.Measure(200, 200);
  navigator.Arrange(LayoutRect(0, 0, 200, 200));
  Advance(application);
  TestGenerateTap(application, 100.0f, 100.0f, 300u);
  DALI_TEST_CHECK(navigator.GetCurrentView() == pageA);
  DALI_TEST_CHECK(pageB.GetParent());
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());

  // Let the Pop transition finish before the application is torn down.
  Advance(application);
  END_TEST;
}

int UtcDaliNavigatorFocusTapPostGivesNoTouchFocusP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              navigator = Navigator::New();
  navigator.SetPivot(Pivot::TOP_LEFT);
  navigator.SetParentOrigin(ParentOrigin::TOP_LEFT);
  navigator.SetRequestedWidth(200.0f);
  navigator.SetRequestedHeight(200.0f);
  application.GetScene().Add(navigator);
  auto            focus  = FocusManager::Get();
  InteractiveView page   = InteractiveView::New();
  auto            dialog = Dialog::New();
  dialog.SetFooterView(TextButton::New("Close"));
  DialogPostOptions options;
  options.SetAnimated(false);
  unsigned clicks = 0u;
  page.ClickedSignal().Connect(&tracker, [&](View, InputEvent)
  {
    ++clicks;
    dialog.Post(navigator, options);
  });
  navigator.Push(page, false);

  // The tap whose click posts the Dialog gives the page under it no focus on release.
  navigator.Measure(200, 200);
  navigator.Arrange(LayoutRect(0, 0, 200, 200));
  Advance(application);
  TestGenerateTap(application, 100.0f, 100.0f, 100u);
  DALI_TEST_CHECK(dialog.IsPosted());
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());

  // So Return does not click the covered page again.
  PressReturn(application);
  DALI_TEST_EQUALS(clicks, 1u, TEST_LOCATION);

  // Close the Dialog before the application is torn down.
  dialog.Dismiss(false);
  END_TEST;
}

int UtcDaliNavigatorFocusTapKeepsAppPlacedFocusP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              navigator = Navigator::New();
  navigator.SetPivot(Pivot::TOP_LEFT);
  navigator.SetParentOrigin(ParentOrigin::TOP_LEFT);
  navigator.SetRequestedWidth(200.0f);
  navigator.SetRequestedHeight(200.0f);
  application.GetScene().Add(navigator);
  auto            focus = FocusManager::Get();
  InteractiveView pageA = InteractiveView::New();
  View            pageB = NewPage();
  TextButton      b1    = AddButton(pageB);
  pageA.ClickedSignal().Connect(&tracker, [&](View, InputEvent)
  {
    navigator.Push(pageB, false);
    focus.SetCurrentFocusView(b1);
  });
  navigator.Push(pageA, false);

  // Focus that the click handler places is not replaced when the finger is lifted.
  navigator.Measure(200, 200);
  navigator.Arrange(LayoutRect(0, 0, 200, 200));
  Advance(application);
  TestGenerateTap(application, 100.0f, 100.0f, 100u);
  DALI_TEST_CHECK(navigator.GetCurrentView() == pageB);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
  END_TEST;
}

int UtcDaliNavigatorFocusAnimatedMovesAtStartP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus     = FocusManager::Get();
  View       pageA     = NewPage();
  View       pageB     = NewPage();
  View       content   = NewPage();
  TextButton a1        = AddButton(pageA);
  TextButton b1        = AddButton(pageB);
  TextButton d1        = AddButton(content);
  auto       container = DialogContainer::New();
  container.SetModalContent(content);

  // Focus moves when the transition starts, not when it finishes.
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusByKey(a1));
  navigator.Push(pageB, true);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
  Advance(application);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
  navigator.Pop(true);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);
  Advance(application);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);
  navigator.PushModal(container, true);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == d1);
  navigator.PopModal(true);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);
  Advance(application);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);
  END_TEST;
}

int UtcDaliNavigatorFocusRemovedLastViewClearsFocusP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              focus = FocusManager::Get();

  // Popping the last page clears focus before the transition finishes.
  auto navigator = Navigator::New();
  application.GetScene().Add(navigator);
  View       pageA = NewPage();
  TextButton a1    = AddButton(pageA);
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusByKey(a1));
  navigator.Pop(true);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  Advance(application);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());

  // So does popping the only modal content of a Navigator without pages.
  auto modalNavigator = Navigator::New();
  application.GetScene().Add(modalNavigator);
  View       content   = NewPage();
  TextButton d1        = AddButton(content);
  auto       container = DialogContainer::New();
  container.SetModalContent(content);
  modalNavigator.PushModal(container, false);
  DALI_TEST_CHECK(FocusByKey(d1));
  modalNavigator.PopModal(true);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  Advance(application);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  END_TEST;
}

int UtcDaliNavigatorFocusDialogContainerContainsNavigationP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = Navigator::New();
  navigator.SetRequestedWidth(480.0f);
  navigator.SetRequestedHeight(800.0f);
  application.GetScene().Add(navigator);
  auto focus  = FocusManager::Get();
  auto window = application.GetWindow();

  auto page       = AbsoluteLayout::New();
  auto pageButton = TextButton::New("Page");
  pageButton.SetLayoutParams(AbsoluteLayoutParams::New().SetBounds(LayoutRect(0.0f, 0.0f, 100.0f, 50.0f)));
  page.Add(pageButton);
  auto content = AbsoluteLayout::New();
  content.SetLayoutParams(AbsoluteLayoutParams::New().SetBounds(LayoutRect(0.0f, 400.0f, 480.0f, 400.0f)));
  auto dialogButton = TextButton::New("Dialog");
  dialogButton.SetLayoutParams(AbsoluteLayoutParams::New().SetBounds(LayoutRect(0.0f, 0.0f, 100.0f, 50.0f)));
  content.Add(dialogButton);
  auto container = DialogContainer::New();
  container.SetModalContent(content);

  navigator.Push(page, false);
  DALI_TEST_CHECK(FocusByKey(pageButton));
  navigator.PushModal(container, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == dialogButton);
  DALI_TEST_CHECK(focus.IsFocusGroup(container));

  // The page button above the content cannot be reached with a directional key.
  navigator.Measure(480.0f, 800.0f);
  navigator.Arrange(LayoutRect(0.0f, 0.0f, 480.0f, 800.0f));
  Advance(application);
  DALI_TEST_CHECK(!focus.MoveFocus(window, FocusDirection::UP));
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == dialogButton);

  // Without the focus group the covered page is still out of reach.
  focus.SetAsFocusGroup(container, false);
  DALI_TEST_CHECK(!focus.MoveFocus(window, FocusDirection::UP));
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == dialogButton);
  navigator.PopModal(false);
  DALI_TEST_CHECK(!focus.IsFocusGroup(container));
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == pageButton);

  // A focus group set by the application stays set after the container leaves.
  View content2 = NewPage();
  AddButton(content2);
  auto container2 = DialogContainer::New();
  container2.SetModalContent(content2);
  focus.SetAsFocusGroup(container2, true);
  navigator.PushModal(container2, false);
  DALI_TEST_CHECK(focus.IsFocusGroup(container2));
  navigator.PopModal(false);
  DALI_TEST_CHECK(focus.IsFocusGroup(container2));
  END_TEST;
}

int UtcDaliNavigatorFocusDialogBackgroundTakesNoFocusP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              navigator = Navigator::New();
  navigator.SetRequestedWidth(480.0f);
  navigator.SetRequestedHeight(800.0f);
  application.GetScene().Add(navigator);
  auto focus  = FocusManager::Get();
  auto window = application.GetWindow();

  auto page       = AbsoluteLayout::New();
  auto pageButton = TextButton::New("Page");
  pageButton.SetLayoutParams(AbsoluteLayoutParams::New().SetBounds(LayoutRect(0.0f, 100.0f, 100.0f, 50.0f)));
  page.Add(pageButton);
  unsigned pageClicks = 0u;
  pageButton.ClickedSignal().Connect(&tracker, [&pageClicks](View, InputEvent)
  { ++pageClicks; });
  auto content = AbsoluteLayout::New();
  content.SetLayoutParams(AbsoluteLayoutParams::New().SetBounds(LayoutRect(0.0f, 400.0f, 480.0f, 400.0f)));
  auto dialogButton = TextButton::New("Dialog");
  dialogButton.SetLayoutParams(AbsoluteLayoutParams::New().SetBounds(LayoutRect(0.0f, 0.0f, 100.0f, 50.0f)));
  content.Add(dialogButton);
  auto container = DialogContainer::New();
  container.SetModalContent(content);

  // The container is presented while no View has focus.
  navigator.Push(page, false);
  navigator.PushModal(container, false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  navigator.Measure(480.0f, 800.0f);
  navigator.Arrange(LayoutRect(0.0f, 0.0f, 480.0f, 800.0f));
  Advance(application);

  // Directional navigation from no focus skips the covered page, so Return does not click it.
  focus.MoveFocus(window, FocusDirection::DOWN);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == dialogButton);
  PressReturn(application);
  DALI_TEST_EQUALS(pageClicks, 0u, TEST_LOCATION);

  // So does the in-order path.
  focus.ClearFocus(window);
  focus.MoveFocus(window, FocusDirection::FORWARD);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == dialogButton);

  // Focus requests from code into the covered page are rejected.
  DALI_TEST_CHECK(!focus.SetCurrentFocusView(pageButton));
  DALI_TEST_CHECK(!focus.RequestFocus(page));
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == dialogButton);

  // The page takes focus again once the container leaves.
  navigator.PopModal(false);
  DALI_TEST_CHECK(focus.SetCurrentFocusView(pageButton));
  END_TEST;
}

int UtcDaliNavigatorFocusInertBackgroundRestoredP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  View            pageA = NewPage();
  InteractiveView pageF = InteractiveView::New();
  View            pageG = NewPage();
  pageG.SetAllowDescendantFocusEnabled(false);
  auto              c1     = DialogContainer::New();
  auto              c2     = DialogContainer::New();
  auto              dialog = Dialog::New();
  DialogPostOptions options;
  options.SetAnimated(false);

  // A page that another page covers takes no focus until it is the top page again.
  View pageB = NewPage();
  navigator.Push(pageA, false);
  navigator.Push(pageB, false);
  DALI_TEST_CHECK(!pageA.IsAllowDescendantFocusEnabled());
  DALI_TEST_CHECK(pageB.IsAllowDescendantFocusEnabled());
  navigator.Pop(false);
  DALI_TEST_CHECK(pageA.IsAllowDescendantFocusEnabled());

  // A DialogContainer makes the page take no focus until it is popped.
  navigator.PushModal(c1, false);
  DALI_TEST_CHECK(!pageA.IsAllowDescendantFocusEnabled());
  navigator.PopModal(false);
  DALI_TEST_CHECK(pageA.IsAllowDescendantFocusEnabled());

  // So does a posted Dialog until it is dismissed.
  DALI_TEST_CHECK(dialog.Post(navigator, options));
  DALI_TEST_CHECK(!pageA.IsAllowDescendantFocusEnabled());
  dialog.Dismiss(false);
  DALI_TEST_CHECK(pageA.IsAllowDescendantFocusEnabled());

  // Stacked containers: the lower one is covered too, and each removal restores what no longer is.
  navigator.PushModal(c1, false);
  navigator.PushModal(c2, false);
  DALI_TEST_CHECK(!c1.IsAllowDescendantFocusEnabled());
  navigator.Remove(c1);
  DALI_TEST_CHECK(c1.IsAllowDescendantFocusEnabled());
  DALI_TEST_CHECK(!pageA.IsAllowDescendantFocusEnabled());
  navigator.Remove(c2);
  DALI_TEST_CHECK(pageA.IsAllowDescendantFocusEnabled());

  // A focusable page View is made unfocusable too; Clear() restores every covered item.
  navigator.Push(pageF, false);
  navigator.PushModal(c1, false);
  DALI_TEST_CHECK(!pageF.IsFocusable());
  DALI_TEST_CHECK(!pageF.IsAllowDescendantFocusEnabled());
  DALI_TEST_CHECK(!pageA.IsAllowDescendantFocusEnabled());
  navigator.Clear();
  DALI_TEST_CHECK(pageF.IsFocusable());
  DALI_TEST_CHECK(pageF.IsAllowDescendantFocusEnabled());
  DALI_TEST_CHECK(pageA.IsAllowDescendantFocusEnabled());

  // The application's own setting is what is restored.
  navigator.Push(pageG, false);
  navigator.PushModal(c1, false);
  navigator.PopModal(false);
  DALI_TEST_CHECK(!pageG.IsAllowDescendantFocusEnabled());

  // A destroyed Navigator gives its covered items their settings back.
  View pageH = NewPage();
  auto c3    = DialogContainer::New();
  {
    auto offScene = Navigator::New();
    offScene.Push(pageH, false);
    offScene.PushModal(c3, false);
    DALI_TEST_CHECK(!pageH.IsAllowDescendantFocusEnabled());
  }
  DALI_TEST_CHECK(pageH.IsAllowDescendantFocusEnabled());
  END_TEST;
}

// The focus settings that the application writes to a page while a DialogContainer covers it are the values
// afterwards. Until then Navigator keeps the page from taking focus: the next operation turns it off again.
int UtcDaliNavigatorKeepsApplicationFocusSettingsP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  View pageA = NewPage();
  auto c1    = DialogContainer::New();
  auto c2    = DialogContainer::New();
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(pageA.IsAllowDescendantFocusEnabled());
  DALI_TEST_CHECK(!pageA.IsFocusable());

  navigator.PushModal(c1, false);
  DALI_TEST_CHECK(!pageA.IsAllowDescendantFocusEnabled());
  pageA.SetAllowDescendantFocusEnabled(false);
  pageA.SetFocusable(true);
  DALI_TEST_CHECK(pageA.IsFocusable());
  navigator.PushModal(c2, false);
  DALI_TEST_CHECK(!pageA.IsFocusable());
  navigator.PopModal(false);
  navigator.PopModal(false);
  DALI_TEST_CHECK(!pageA.IsAllowDescendantFocusEnabled());
  DALI_TEST_CHECK(pageA.IsFocusable());
  END_TEST;
}

// A focus-group setting that the application writes to a DialogContainer in the modal stack is the value afterwards.
int UtcDaliNavigatorKeepsApplicationFocusGroupP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto focus     = FocusManager::Get();
  auto container = DialogContainer::New();
  focus.SetAsFocusGroup(container, true);
  navigator.Push(NewPage(), false);

  navigator.PushModal(container, false);
  DALI_TEST_CHECK(focus.IsFocusGroup(container));
  focus.SetAsFocusGroup(container, false);
  DALI_TEST_CHECK(!focus.IsFocusGroup(container));
  navigator.PopModal(false);
  DALI_TEST_CHECK(!focus.IsFocusGroup(container));

  // A container that the application leaves alone gets its own setting back.
  focus.SetAsFocusGroup(container, true);
  navigator.PushModal(container, false);
  navigator.PopModal(false);
  DALI_TEST_CHECK(focus.IsFocusGroup(container));
  END_TEST;
}

// A page that Navigator hides takes no focus, so no request from code brings the focus into it. Its own focus
// settings come back when it leaves the Navigator or is the top page again.
int UtcDaliNavigatorFocusHiddenPageTakesNoFocusP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus = FocusManager::Get();
  View       pageA = NewPage();
  View       pageB = NewPage();
  View       pageC = NewPage();
  TextButton a1    = AddButton(pageA);
  TextButton b1    = AddButton(pageB);
  TextButton c1    = AddButton(pageC);
  pageB.SetFocusable(true);

  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusByKey(a1));
  navigator.Push(pageB, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
  navigator.Push(pageC, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == c1);
  for(View page : {pageA, pageB})
  {
    DALI_TEST_CHECK(!page.IsAllowDescendantFocusEnabled());
    DALI_TEST_CHECK(!page.IsFocusable());
  }
  DALI_TEST_CHECK(pageC.IsAllowDescendantFocusEnabled());

  DALI_TEST_CHECK(!focus.SetCurrentFocusView(a1));
  DALI_TEST_CHECK(!focus.SetCurrentFocusView(pageB));
  DALI_TEST_CHECK(!focus.RequestFocus(pageB));
  // The focus history holds the Views of the hidden pages.
  focus.MoveFocusBackward();
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == c1);

  navigator.Remove(pageB);
  DALI_TEST_CHECK(pageB.IsAllowDescendantFocusEnabled());
  DALI_TEST_CHECK(pageB.IsFocusable());
  DALI_TEST_CHECK(!pageA.IsAllowDescendantFocusEnabled());
  navigator.Pop(false);
  DALI_TEST_CHECK(pageA.IsAllowDescendantFocusEnabled());
  DALI_TEST_CHECK(!pageA.IsFocusable());
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);
  END_TEST;
}

// A View that loses the focus to a Push cannot hand it to another View of its page: that page takes no focus any
// more, so the focus ends in the new page.
int UtcDaliNavigatorFocusLostSlotCannotRefocusCoveredPageP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              focus = FocusManager::Get();
  for(bool animated : {false, true})
  {
    ConnectionTracker tracker;
    auto              navigator = Navigator::New();
    application.GetScene().Add(navigator);
    View       pageA    = NewPage();
    View       pageB    = NewPage();
    TextButton a0       = AddButton(pageA);
    TextButton a1       = AddButton(pageA);
    TextButton b1       = AddButton(pageB);
    bool       lost     = false;
    bool       accepted = true;
    a1.FocusChangedSignal().Connect(&tracker, [&](View, bool gained)
    {
      if(!gained && !lost)
      {
        lost     = true;
        accepted = focus.SetCurrentFocusView(a0);
      }
    });
    navigator.Push(pageA, false);
    DALI_TEST_CHECK(FocusByKey(a1));

    navigator.Push(pageB, animated);
    DALI_TEST_CHECK(lost);
    DALI_TEST_CHECK(!accepted);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
    Advance(application);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
    application.GetScene().Remove(navigator);
  }
  END_TEST;
}

// The view that an operation reveals takes focus as soon as the stack has changed: a request in
// PageWillAppearSignal(), or directly after the call, is accepted and stays.
int UtcDaliNavigatorFocusRevealedPageIsFreeInWillP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus     = FocusManager::Get();
  View       pageA     = NewPage();
  View       pageB     = NewPage();
  TextButton a1        = AddButton(pageA);
  TextButton a2        = AddButton(pageA);
  TextButton b1        = AddButton(pageB);
  auto       container = DialogContainer::New();
  View       content   = NewPage();
  TextButton d1        = AddButton(content);
  container.SetModalContent(content);
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusByKey(a1));

  // In the Will callback of a Pop.
  navigator.Push(pageB, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
  bool accepted = false;
  navigator.PageWillAppearSignal().Connect(&tracker, [&](Navigator, View appearing, bool)
  {
    if(appearing == pageA) accepted = focus.SetCurrentFocusView(a2);
  });
  navigator.Pop(true);
  DALI_TEST_CHECK(accepted);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a2);
  Advance(application);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a2);
  tracker.DisconnectAll();

  // Directly after Pop() returned.
  DALI_TEST_CHECK(focus.SetCurrentFocusView(a1));
  navigator.Push(pageB, false);
  navigator.Pop(true);
  DALI_TEST_CHECK(focus.SetCurrentFocusView(a2));
  Advance(application);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a2);

  // Directly after PopModal() of a DialogContainer returned.
  navigator.PushModal(container, false);
  DALI_TEST_CHECK(!focus.SetCurrentFocusView(a1));
  navigator.PopModal(true);
  DALI_TEST_CHECK(focus.SetCurrentFocusView(a1));
  Advance(application);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);
  END_TEST;
}

int UtcDaliNavigatorFocusPageUnderDialogTakesFocusAfterCloseP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto focus = FocusManager::Get();
  View pageA = NewPage();
  View pageB = NewPage();
  AddButton(pageA);
  TextButton b1     = AddButton(pageB);
  auto       dialog = Dialog::New();
  auto       db     = TextButton::New("Close");
  dialog.SetFooterView(db);
  DialogPostOptions options;
  options.SetAnimated(false);

  navigator.Push(pageA, false);
  DALI_TEST_CHECK(dialog.Post(navigator, options));
  DALI_TEST_CHECK(FocusByKey(db));

  // A page pushed under the Dialog takes no focus while the Dialog is up.
  navigator.Push(pageB, false);
  DALI_TEST_CHECK(!focus.SetCurrentFocusView(b1));
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == db);

  // It takes focus again before Navigator requests focus on it when the Dialog closes.
  dialog.Dismiss(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
  END_TEST;
}

int UtcDaliNavigatorFocusInsideCoveredItemP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus     = FocusManager::Get();
  auto       window    = application.GetWindow();
  View       page      = NewPage();
  TextButton p1        = AddButton(page);
  View       plain     = NewPage();
  TextButton q1        = AddButton(plain);
  View       content   = NewPage();
  TextButton d1        = AddButton(content);
  auto       container = DialogContainer::New();
  container.SetModalContent(content);
  auto container2 = DialogContainer::New();

  // A plain modal makes nothing inert.
  navigator.Push(page, false);
  navigator.PushModal(plain, false);
  DALI_TEST_CHECK(page.IsAllowDescendantFocusEnabled());

  // Indicated focus left in the page under the plain modal moves into a container pushed over it. The container
  // covers the plain modal too.
  DALI_TEST_CHECK(FocusByKey(p1));
  navigator.PushModal(container, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == d1);
  DALI_TEST_CHECK(!page.IsAllowDescendantFocusEnabled());
  DALI_TEST_CHECK(!plain.IsAllowDescendantFocusEnabled());

  // The View from which the container took the focus has it again when the container leaves, in the page or in the
  // plain modal.
  navigator.PopModal(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == p1);
  DALI_TEST_CHECK(focus.SetCurrentFocusView(q1));
  navigator.PushModal(container, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == d1);
  navigator.PopModal(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == q1);
  navigator.PopModal(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == p1);

  // A container without content takes no focus: the focus in the page that it covers is released.
  navigator.PushModal(plain, false);
  focus.ClearFocus(window);
  DALI_TEST_CHECK(focus.SetCurrentFocusView(p1));
  navigator.PushModal(container2, false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  END_TEST;
}

int UtcDaliNavigatorFocusDialogPostAndBackRestoresP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus  = FocusManager::Get();
  View       page   = NewPage();
  TextButton pb     = AddButton(page);
  auto       dialog = Dialog::New();
  auto       db     = TextButton::New("Close");
  dialog.SetFooterView(db);
  DialogPostOptions options;
  options.SetAnimated(false);

  navigator.Push(page, false);
  DALI_TEST_CHECK(FocusByKey(pb));
  DALI_TEST_CHECK(dialog.Post(navigator, options));
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == db);
  auto managed = DialogContainer::DownCast(dialog.GetParent());
  DALI_TEST_CHECK(managed);
  DALI_TEST_CHECK(focus.IsFocusGroup(managed));

  // Back dismisses the Dialog with an animation; focus returns when it starts.
  DALI_TEST_CHECK(navigator.NavigateBack());
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == pb);
  Advance(application);
  DALI_TEST_CHECK(!dialog.IsPosted());
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == pb);
  DALI_TEST_CHECK(!focus.IsFocusGroup(managed));

  DALI_TEST_CHECK(dialog.Post(navigator, options));
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == db);
  dialog.Dismiss(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == pb);
  END_TEST;
}

int UtcDaliNavigatorFocusPopUnderDialogKeepsSavedViewP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus  = FocusManager::Get();
  View       pageA  = NewPage();
  View       pageB  = NewPage();
  TextButton a1     = AddButton(pageA);
  TextButton a2     = AddButton(pageA);
  TextButton b1     = AddButton(pageB);
  auto       dialog = Dialog::New();
  auto       db     = TextButton::New("Close");
  dialog.SetFooterView(db);
  DialogPostOptions options;
  options.SetAnimated(false);

  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusByKey(a2));
  navigator.Push(pageB, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
  DALI_TEST_CHECK(dialog.Post(navigator, options));
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == db);

  // A page revealed under the Dialog is not current yet, so its saved View waits for the dismissal.
  navigator.Pop(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == db);
  DALI_TEST_EQUALS(navigator.GetNavigationStackCount(), 1u, TEST_LOCATION);
  dialog.Dismiss(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a2);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() != a1);
  END_TEST;
}

int UtcDaliNavigatorFocusPlainModalP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus = FocusManager::Get();
  View       page  = NewPage();
  TextButton pb    = AddButton(page);
  View       modal = NewPage();
  TextButton m1    = AddButton(modal);

  // A plain View modal receives focus but is not a focus group.
  navigator.Push(page, false);
  DALI_TEST_CHECK(FocusByKey(pb));
  navigator.PushModal(modal, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == m1);
  DALI_TEST_CHECK(!focus.IsFocusGroup(modal));
  navigator.PopModal(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == pb);

  // It contains nothing: the page below it still takes focus, and focus that is in the page when the modal View
  // leaves stays where it is.
  TextButton pc = AddButton(page);
  navigator.PushModal(modal, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == m1);
  DALI_TEST_CHECK(page.IsAllowDescendantFocusEnabled());
  DALI_TEST_CHECK(focus.SetCurrentFocusView(pc));
  navigator.PopModal(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == pc);
  END_TEST;
}

// The page below a plain modal View takes focus, and it can be popped there. The page that it reveals has its focus again
// at once, as after any Pop(), and keeps it when the modal View leaves.
int UtcDaliNavigatorFocusPopUnderPlainModalP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              focus = FocusManager::Get();
  for(bool animated : {false, true})
  {
    for(bool byKey : {false, true})
    {
      auto navigator = Navigator::New();
      application.GetScene().Add(navigator);
      View pageA = NewPage();
      View pageB = NewPage();
      View plain = NewPage();
      AddButton(pageA);
      TextButton a2 = AddButton(pageA);
      TextButton b1 = AddButton(pageB);
      navigator.Push(pageA, false);
      DALI_TEST_CHECK(byKey ? FocusAsKeyUser(application, a2) : FocusWithoutIndication(a2));
      navigator.Push(pageB, animated);
      Advance(application);
      navigator.PushModal(plain, animated);
      Advance(application);
      DALI_TEST_CHECK(byKey ? FocusAsKeyUser(application, b1) : FocusWithoutIndication(b1));

      navigator.Pop(animated);
      DALI_TEST_CHECK(navigator.GetCurrentView() == plain);
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == a2);
      DALI_TEST_CHECK(IsIndicated(a2) == byKey);
      Advance(application);
      navigator.PopModal(animated);
      Advance(application);
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == a2);
      application.GetScene().Remove(navigator);
    }
  }
  END_TEST;
}

// The same Pop() below a plain modal View, called where FocusManager moves no focus, or while the revealed page has no
// View for it yet: the page has its focus as soon as possible. If the callback has shown the modal View first, that View
// gets the focus, and the page still has its own afterwards.
int UtcDaliNavigatorFocusPopUnderPlainModalLaterP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              focus = FocusManager::Get();
  ActionFallback    fallback;
  focus.SetFocusNavigationFallback(FocusNavigationCallback::New(&fallback, &ActionFallback::Navigate));
  for(bool animated : {false, true})
  {
    for(int flow : {0, 1, 2})
    {
      auto navigator = Navigator::New();
      application.GetScene().Add(navigator);
      View       pageA = NewPage();
      View       pageB = NewPage();
      View       plain = NewPage();
      TextButton a1    = AddButton(pageA);
      TextButton a2    = AddButton(pageA);
      TextButton b1    = AddButton(pageB);
      TextButton m1    = AddButton(plain);
      navigator.Push(pageA, false);
      DALI_TEST_CHECK(FocusAsKeyUser(application, a2));
      navigator.Push(pageB, false);
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
      if(flow != 1)
      {
        navigator.PushModal(plain, false);
        DALI_TEST_CHECK(focus.GetCurrentFocusView() == m1);
        DALI_TEST_CHECK(focus.SetCurrentFocusView(b1));
      }
      if(flow == 2)
      {
        a1.SetEnabled(false);
        a2.SetEnabled(false);
        navigator.Pop(animated);
        Advance(application);
        DALI_TEST_CHECK(!focus.GetCurrentFocusView());
        a1.SetEnabled(true);
        a2.SetEnabled(true);
        application.SendNotification();
      }
      else
      {
        fallback.action = [&]()
        {
          if(flow == 1) navigator.PushModal(plain, animated);
          navigator.Pop(animated);
        };
        PressKey(application, "Right");
        DALI_TEST_CHECK(!fallback.action);
      }
      DALI_TEST_CHECK(navigator.GetCurrentView() == plain);
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == (flow == 1 ? m1 : a2));
      DALI_TEST_CHECK(IsIndicated(flow == 1 ? m1 : a2));
      Advance(application);
      navigator.PopModal(animated);
      Advance(application);
      DALI_TEST_CHECK(focus.GetCurrentFocusView() == a2);
      application.GetScene().Remove(navigator);
    }
  }
  focus.SetFocusNavigationFallback({});
  END_TEST;
}

// A plain modal View is the current view. While it waits for a View that takes the focus, a page that comes below it takes
// none; and a View of it that handles the keys keeps them when the focus moves on from a page that is popped below it.
int UtcDaliNavigatorFocusPlainModalBeforePageBelowP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              focus = FocusManager::Get();
  for(bool animated : {false, true})
  {
    auto navigator = Navigator::New();
    application.GetScene().Add(navigator);
    View       pageA   = NewPage();
    View       pageB   = NewPage();
    View       plain   = NewPage();
    View       handler = View::New();
    TextButton a1      = AddButton(pageA);
    TextButton b1      = AddButton(pageB);
    plain.Add(handler);
    navigator.Push(pageA, false);
    DALI_TEST_CHECK(FocusAsKeyUser(application, a1));

    navigator.PushModal(plain, animated);
    Advance(application);
    DALI_TEST_CHECK(!focus.GetCurrentFocusView());
    navigator.Push(pageB, animated);
    Advance(application);
    DALI_TEST_CHECK(!focus.GetCurrentFocusView());
    TextButton m1 = AddButton(plain);
    application.SendNotification();
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == m1);

    // The user has moved on into the page, and the application has given the keys to a View of the modal View.
    DALI_TEST_CHECK(focus.SetCurrentFocusView(b1));
    DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::SetKeyInputTarget(handler));
    navigator.Pop(animated);
    Advance(application);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);
    DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::IsKeyInputTarget(handler));
    application.GetScene().Remove(navigator);
  }
  END_TEST;
}

// The user works in the page below a plain modal View, and a button there opens a second modal View, plain or a Dialog. It
// is the current view: a key user has the focus in it, a user who touches has none, and no View of the page gets the keys.
// The button has the focus again when it leaves, although the first modal View is current then.
int UtcDaliNavigatorFocusModalAbovePlainModalP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              focus = FocusManager::Get();
  for(bool animated : {false, true})
  {
    for(bool byKey : {false, true})
    {
      for(bool withDialog : {false, true})
      {
        auto navigator = Navigator::New();
        application.GetScene().Add(navigator);
        View       page   = NewPage();
        View       sheet  = NewPage();
        View       second = NewPage();
        TextButton p1     = AddButton(page);
        TextButton p2     = AddButton(page);
        TextButton h1     = AddButton(sheet);
        TextButton s1     = AddButton(second);
        auto       dialog = Dialog::New();
        if(withDialog) dialog.SetBodyView(second);
        auto open = [&]()
        {
          DialogPostOptions options;
          options.SetAnimated(animated);
          if(withDialog)
            dialog.Post(navigator, options);
          else
            navigator.PushModal(second, animated);
        };
        navigator.Push(page, false);
        navigator.PushModal(sheet, false);
        DALI_TEST_CHECK(byKey ? FocusAsKeyUser(application, p2) : FocusWithoutIndication(p2));

        open();
        DALI_TEST_CHECK(byKey ? focus.GetCurrentFocusView() == s1 : !focus.GetCurrentFocusView());
        DALI_TEST_CHECK(!Dali::Ui::Extension::FocusManager::IsKeyInputTarget(p2));
        Advance(application);
        navigator.PopModal(animated);
        DALI_TEST_CHECK(navigator.GetCurrentView() == sheet);
        DALI_TEST_CHECK(focus.GetCurrentFocusView() == p2);
        DALI_TEST_CHECK(IsIndicated(p2) == byKey);
        Advance(application);
        navigator.PopModal(animated);
        Advance(application);
        DALI_TEST_CHECK(focus.GetCurrentFocusView() == p2);

        // A View of the page that handles the keys gets none under the second modal View either.
        navigator.PushModal(sheet, false);
        View handler = View::New();
        page.Add(handler);
        application.SendNotification();
        application.Render();
        DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::SetKeyInputTarget(handler));
        open();
        DALI_TEST_CHECK(!Dali::Ui::Extension::FocusManager::IsKeyInputTarget(handler));
        Advance(application);
        navigator.PopModal(animated);
        navigator.PopModal(animated);
        Advance(application);
        DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::IsKeyInputTarget(handler));

        // Clear() takes the page out as well: nothing in it has the focus, and a page that comes later is a new view.
        navigator.PushModal(sheet, false);
        DALI_TEST_CHECK(focus.SetCurrentFocusView(p2));
        open();
        navigator.Clear();
        Advance(application);
        DALI_TEST_CHECK(!focus.GetCurrentFocusView());
        navigator.Push(page, false);
        DALI_TEST_CHECK(byKey ? focus.GetCurrentFocusView() == p1 : !focus.GetCurrentFocusView());
        DALI_TEST_CHECK(focus.GetCurrentFocusView() != h1);
        application.GetScene().Remove(navigator);
      }
    }
  }
  END_TEST;
}

int UtcDaliNavigatorFocusCoveredModalRestoredP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus      = FocusManager::Get();
  View       page       = NewPage();
  TextButton pb         = AddButton(page);
  View       content1   = NewPage();
  TextButton d1         = AddButton(content1);
  View       content2   = NewPage();
  TextButton d2         = AddButton(content2);
  auto       container1 = DialogContainer::New();
  auto       container2 = DialogContainer::New();
  container1.SetModalContent(content1);
  container2.SetModalContent(content2);

  navigator.Push(page, false);
  DALI_TEST_CHECK(FocusByKey(pb));
  navigator.PushModal(container1, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == d1);
  navigator.PushModal(container2, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == d2);
  navigator.PopModal(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == d1);
  navigator.PopModal(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == pb);
  END_TEST;
}

int UtcDaliNavigatorFocusRemoveClearReleaseStateP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto focus = FocusManager::Get();

  // Removing a covered page drops its saved focus and moves no focus.
  View       pageA = NewPage();
  View       pageB = NewPage();
  TextButton a1    = AddButton(pageA);
  TextButton a2    = AddButton(pageA);
  TextButton b1    = AddButton(pageB);
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusByKey(a2));
  navigator.Push(pageB, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
  navigator.Remove(pageA);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
  navigator.InsertBefore(pageA, pageB);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
  navigator.Pop(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);

  // Removed or cleared containers get their focus-group setting back.
  auto container1 = DialogContainer::New();
  auto container2 = DialogContainer::New();
  navigator.PushModal(container1, false);
  navigator.PushModal(container2, false);
  DALI_TEST_CHECK(focus.IsFocusGroup(container1));
  DALI_TEST_CHECK(focus.IsFocusGroup(container2));
  navigator.Remove(container1);
  DALI_TEST_CHECK(!focus.IsFocusGroup(container1));
  DALI_TEST_CHECK(focus.IsFocusGroup(container2));
  navigator.Remove(container2);
  DALI_TEST_CHECK(!focus.IsFocusGroup(container2));
  navigator.PushModal(container1, false);
  navigator.PushModal(container2, false);
  navigator.Clear();
  DALI_TEST_CHECK(!focus.IsFocusGroup(container1));
  DALI_TEST_CHECK(!focus.IsFocusGroup(container2));

  // Focus inside a cleared page leaves with the page.
  View       pageP = NewPage();
  TextButton p1    = AddButton(pageP);
  navigator.Push(pageP, false);
  DALI_TEST_CHECK(focus.SetCurrentFocusView(p1));
  navigator.Clear();
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  END_TEST;
}

int UtcDaliNavigatorFocusOffSceneNavigatorP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              focus   = FocusManager::Get();
  TextButton        outside = TextButton::New("Outside");
  application.GetScene().Add(outside);
  DALI_TEST_CHECK(focus.SetCurrentFocusView(outside));

  // An off-scene Navigator neither moves nor creates focus, also when it is added later.
  auto offScene = Navigator::New();
  View pageA    = NewPage();
  View pageB    = NewPage();
  AddButton(pageA);
  AddButton(pageB);
  offScene.Push(pageA, false);
  offScene.Push(pageB, false);
  offScene.Pop(false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);
  application.GetScene().Add(offScene);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);

  // A Navigator removed from the scene by a Will callback stops the focus move.
  auto navigator = Navigator::New();
  application.GetScene().Add(navigator);
  View       pageC = NewPage();
  View       pageD = NewPage();
  TextButton c1    = AddButton(pageC);
  AddButton(pageD);
  navigator.Push(pageC, false);
  DALI_TEST_CHECK(focus.SetCurrentFocusView(c1));
  bool armed = true;
  navigator.PageWillAppearSignal().Connect(&tracker, [&](Navigator, View appearing, bool)
  {
    if(armed && appearing == pageD)
    {
      armed = false;
      application.GetScene().Remove(navigator);
    }
  });
  navigator.Push(pageD, false);
  DALI_TEST_EQUALS(navigator.GetNavigationStackCount(), 2u, TEST_LOCATION);
  DALI_TEST_CHECK(navigator.GetCurrentView() == pageD);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  END_TEST;
}

// In a Window with independent focus, focus follows the current view as in any other Window.
int UtcDaliNavigatorFocusIndependentWindowMovesP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              focus = FocusManager::Get();
  Window            sub   = Window::New(PositionSize(0, 0, 480, 800), "navigator-independent-focus");
  sub.Show();
  auto navigator = Navigator::New();
  sub.Add(navigator);
  DALI_TEST_CHECK(focus.SetIndependentFocusEnabled(sub, true));
  View       pageA     = NewPage();
  View       pageB     = NewPage();
  View       content   = NewPage();
  TextButton a1        = AddButton(pageA);
  TextButton b1        = AddButton(pageB);
  TextButton d1        = AddButton(content);
  auto       container = DialogContainer::New();
  container.SetModalContent(content);
  navigator.Push(pageA, false);

  for(bool animated : {false, true})
  {
    DALI_TEST_CHECK(FocusByKey(a1));
    DALI_TEST_CHECK(focus.GetCurrentFocusView(sub) == a1);
    navigator.Push(pageB, animated);
    DALI_TEST_CHECK(focus.GetCurrentFocusView(sub) == b1);
    Advance(application);
    DALI_TEST_CHECK(!pageA.IsVisible());
    DALI_TEST_CHECK(focus.GetCurrentFocusView(sub) == b1);
    navigator.Pop(animated);
    DALI_TEST_CHECK(focus.GetCurrentFocusView(sub) == a1);
    Advance(application);
    DALI_TEST_CHECK(focus.GetCurrentFocusView(sub) == a1);

    navigator.PushModal(container, animated);
    DALI_TEST_CHECK(focus.GetCurrentFocusView(sub) == d1);
    Advance(application);
    navigator.PopModal(animated);
    DALI_TEST_CHECK(focus.GetCurrentFocusView(sub) == a1);
    Advance(application);
    DALI_TEST_CHECK(focus.GetCurrentFocusView(sub) == a1);
  }

  // Focus that a Will callback clears stays cleared.
  navigator.Push(pageB, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView(sub) == b1);
  bool armed = true;
  navigator.PageWillDisappearSignal().Connect(&tracker, [&](Navigator, View disappearing, bool)
  {
    if(armed && disappearing == pageB)
    {
      armed = false;
      focus.ClearFocus(sub);
    }
  });
  navigator.Pop(false);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView(sub));
  END_TEST;
}

int UtcDaliNavigatorFocusDestroyRestoresFocusGroupP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              focus     = FocusManager::Get();
  auto              container = DialogContainer::New();
  {
    auto navigator = Navigator::New();
    navigator.PushModal(container, false);
    DALI_TEST_CHECK(focus.IsFocusGroup(container));
  }
  // The application-owned container gets its setting back when the Navigator is destroyed.
  DALI_TEST_CHECK(!focus.IsFocusGroup(container));
  END_TEST;
}

int UtcDaliNavigatorFocusReentrantPushP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus    = FocusManager::Get();
  View       pageA    = NewPage();
  View       pageB    = NewPage();
  View       pageC    = NewPage();
  TextButton a1       = AddButton(pageA);
  TextButton b1       = AddButton(pageB);
  TextButton c1       = AddButton(pageC);
  unsigned   finished = 0u;
  navigator.TransitionFinishedSignal().Connect(&tracker, [&finished](Navigator)
  { ++finished; });
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusByKey(a1));
  finished  = 0u;
  bool done = false;
  focus.FocusChangedSignal().Connect(&tracker, [&](View, View current)
  {
    if(!done && current == b1)
    {
      done = true;
      navigator.Push(pageC, false);
    }
  });

  // A Push started by the focus change owns the transition; the outer Push stops.
  navigator.Push(pageB, false);
  DALI_TEST_CHECK(done);
  DALI_TEST_EQUALS(navigator.GetNavigationStackCount(), 3u, TEST_LOCATION);
  DALI_TEST_CHECK(navigator.GetCurrentView() == pageC);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == c1);
  DALI_TEST_EQUALS(finished, 2u, TEST_LOCATION);
  DALI_TEST_CHECK(!pageB.IsVisible());
  END_TEST;
}

int UtcDaliNavigatorFocusReentrantPopP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus    = FocusManager::Get();
  View       pageA    = NewPage();
  View       pageB    = NewPage();
  View       pageC    = NewPage();
  TextButton a1       = AddButton(pageA);
  TextButton b1       = AddButton(pageB);
  TextButton c1       = AddButton(pageC);
  unsigned   finished = 0u;
  navigator.TransitionFinishedSignal().Connect(&tracker, [&finished](Navigator)
  { ++finished; });
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusByKey(a1));
  navigator.Push(pageB, false);
  navigator.Push(pageC, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == c1);
  finished  = 0u;
  bool done = false;
  focus.FocusChangedSignal().Connect(&tracker, [&](View, View current)
  {
    if(!done && current == b1)
    {
      done = true;
      navigator.Pop(false);
    }
  });

  // The Pop started by the focus that page B gets back owns the transition; the outer Pop stops.
  navigator.Pop(false);
  DALI_TEST_CHECK(done);
  DALI_TEST_EQUALS(navigator.GetNavigationStackCount(), 1u, TEST_LOCATION);
  DALI_TEST_CHECK(navigator.GetCurrentView() == pageA);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);
  DALI_TEST_EQUALS(finished, 2u, TEST_LOCATION);
  DALI_TEST_CHECK(!pageB.GetParent());
  DALI_TEST_CHECK(!pageC.GetParent());
  END_TEST;
}

int UtcDaliNavigatorFocusReentrantPushModalP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus     = FocusManager::Get();
  View       page      = NewPage();
  TextButton p1        = AddButton(page);
  View       content   = NewPage();
  TextButton d1        = AddButton(content);
  auto       container = DialogContainer::New();
  container.SetModalContent(content);
  unsigned finished = 0u;
  navigator.TransitionFinishedSignal().Connect(&tracker, [&finished](Navigator)
  { ++finished; });
  navigator.Push(page, false);
  DALI_TEST_CHECK(FocusByKey(p1));
  finished  = 0u;
  bool done = false;
  focus.FocusChangedSignal().Connect(&tracker, [&](View, View current)
  {
    if(!done && current == d1)
    {
      done = true;
      navigator.PopModal(false);
    }
  });

  navigator.PushModal(container, false);
  DALI_TEST_CHECK(done);
  DALI_TEST_EQUALS(navigator.GetModalStackCount(), 0u, TEST_LOCATION);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == p1);
  DALI_TEST_EQUALS(finished, 2u, TEST_LOCATION);
  DALI_TEST_CHECK(!focus.IsFocusGroup(container));
  DALI_TEST_CHECK(!container.GetParent());
  END_TEST;
}

int UtcDaliNavigatorFocusReentrantPopModalP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus      = FocusManager::Get();
  View       page       = NewPage();
  TextButton p1         = AddButton(page);
  View       content1   = NewPage();
  TextButton d1         = AddButton(content1);
  View       content2   = NewPage();
  TextButton d2         = AddButton(content2);
  auto       container1 = DialogContainer::New();
  auto       container2 = DialogContainer::New();
  container1.SetModalContent(content1);
  container2.SetModalContent(content2);
  unsigned finished = 0u;
  navigator.TransitionFinishedSignal().Connect(&tracker, [&finished](Navigator)
  { ++finished; });
  navigator.Push(page, false);
  DALI_TEST_CHECK(FocusByKey(p1));
  navigator.PushModal(container1, false);
  navigator.PushModal(container2, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == d2);
  finished  = 0u;
  bool done = false;
  focus.FocusChangedSignal().Connect(&tracker, [&](View, View current)
  {
    if(!done && current == d1)
    {
      done = true;
      navigator.PopModal(false);
    }
  });

  navigator.PopModal(false);
  DALI_TEST_CHECK(done);
  DALI_TEST_EQUALS(navigator.GetModalStackCount(), 0u, TEST_LOCATION);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == p1);
  DALI_TEST_EQUALS(finished, 2u, TEST_LOCATION);
  DALI_TEST_CHECK(!focus.IsFocusGroup(container2));
  DALI_TEST_CHECK(!focus.IsFocusGroup(container1));
  DALI_TEST_CHECK(!container1.GetParent());
  DALI_TEST_CHECK(!container2.GetParent());
  END_TEST;
}

int UtcDaliNavigatorFocusReentrantPolicyStopsFallbackP(void)
{
  Components::UiConfig config = Components::UiConfig::New();
  GetImpl(config).SetFocusIndicationPolicy(&ReentrantNavigationPolicy);
  UiTestApplication application(config);
  auto              focus = FocusManager::Get();

  // A restore that the policy rejects after starting a Push does not fall back into the hidden page. The Push that
  // the policy started gives the key user the focus in its page.
  {
    auto navigator = Navigator::New();
    application.GetScene().Add(navigator);
    View       pageA  = NewPage();
    View       pageB  = NewPage();
    View       pageB2 = NewPage();
    TextButton a1     = AddButton(pageA);
    TextButton a2     = AddButton(pageA);
    TextButton b1     = AddButton(pageB);
    TextButton b2     = AddButton(pageB2);
    navigator.Push(pageA, false);
    DALI_TEST_CHECK(FocusByKey(a2));
    navigator.Push(pageB, false);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
    gPolicyNavigator = navigator;
    gPolicyTarget    = a2;
    gPolicyPage      = pageB2;
    navigator.Pop(false);
    DALI_TEST_EQUALS(navigator.GetNavigationStackCount(), 2u, TEST_LOCATION);
    DALI_TEST_CHECK(navigator.GetCurrentView() == pageB2);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() != a1);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == b2);
    DALI_TEST_CHECK(!pageB.GetParent());
    application.GetScene().Remove(navigator);
  }

  // A focus request that the policy rejects after starting a Pop does not clear the restored focus.
  {
    auto navigator = Navigator::New();
    application.GetScene().Add(navigator);
    View       pageA = NewPage();
    View       pageB = NewPage();
    TextButton a1    = AddButton(pageA);
    TextButton b1    = AddButton(pageB);
    navigator.Push(pageA, false);
    DALI_TEST_CHECK(FocusByKey(a1));
    gPolicyNavigator = navigator;
    gPolicyTarget    = b1;
    gPolicyPage.Reset();
    navigator.Push(pageB, false);
    DALI_TEST_EQUALS(navigator.GetNavigationStackCount(), 1u, TEST_LOCATION);
    DALI_TEST_CHECK(navigator.GetCurrentView() == pageA);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);
  }

  gPolicyNavigator.Reset();
  gPolicyTarget.Reset();
  gPolicyPage.Reset();
  END_TEST;
}

int UtcDaliNavigatorFocusGroupWriteReentrantP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto focus     = FocusManager::Get();
  View pageA     = NewPage();
  View pageB     = NewPage();
  View pageC     = NewPage();
  auto container = DialogContainer::New();

  // A custom page transition keeps both pages visible until it finishes.
  NavigationTransitionSpec spec = NavigationTransitionSpec::New();
  spec.EnterSignal().Connect(&tracker, [](Animation&, View) {});
  navigator.SetTransitionSpec(spec);
  navigator.Push(pageA, false);

  // The focus-group write runs application callbacks; a Push started there owns the visibility.
  View next;
  container.PropertySetSignal().Connect(&tracker, [&](Dali::Handle, Dali::Property::Index index, const Dali::Property::Value&)
  {
    if(index == View::Property::FOCUS_GROUP && next)
    {
      View pushed = next;
      next.Reset();
      navigator.Push(pushed, true);
    }
  });

  next = pageB;
  navigator.PushModal(container, false);
  DALI_TEST_CHECK(!next);
  DALI_TEST_CHECK(focus.IsFocusGroup(container));
  DALI_TEST_CHECK(navigator.GetNavigationStackItem(1u) == pageB);
  DALI_TEST_CHECK(pageA.IsVisible());

  Advance(application);
  next = pageC;
  navigator.PopModal(false);
  DALI_TEST_CHECK(!next);
  DALI_TEST_CHECK(!focus.IsFocusGroup(container));
  DALI_TEST_CHECK(navigator.GetCurrentView() == pageC);
  DALI_TEST_CHECK(pageB.IsVisible());

  // Let the Push transition finish before the application is torn down.
  Advance(application);
  END_TEST;
}

int UtcDaliNavigatorFocusInertWriteReentrantP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  InteractiveView pageA = InteractiveView::New();
  auto            c1    = DialogContainer::New();
  auto            c2    = DialogContainer::New();
  int             armed = 0;
  pageA.PropertySetSignal().Connect(&tracker, [&](Dali::Handle, Dali::Property::Index index, const Dali::Property::Value& value)
  {
    if(index != Actor::Property::ALLOW_DESCENDANT_FOCUS) return;
    if(armed == 1 && !value.Get<bool>())
    {
      armed = 0;
      navigator.PopModal(false);
    }
    else if(armed == 2 && value.Get<bool>())
    {
      armed = 0;
      navigator.PushModal(c2, false);
    }
  });
  navigator.Push(pageA, false);

  // The write that makes the page inert pops the container: the page keeps its own settings.
  armed = 1;
  navigator.PushModal(c1, false);
  DALI_TEST_EQUALS(armed, 0, TEST_LOCATION);
  DALI_TEST_EQUALS(navigator.GetModalStackCount(), 0u, TEST_LOCATION);
  DALI_TEST_CHECK(pageA.IsAllowDescendantFocusEnabled());
  DALI_TEST_CHECK(pageA.IsFocusable());

  // The write that restores the page pushes another container: the page stays inert under it.
  navigator.PushModal(c1, false);
  armed = 2;
  navigator.PopModal(false);
  DALI_TEST_EQUALS(armed, 0, TEST_LOCATION);
  DALI_TEST_EQUALS(navigator.GetModalStackCount(), 1u, TEST_LOCATION);
  DALI_TEST_CHECK(navigator.GetModalStackItem(0u) == c2);
  DALI_TEST_CHECK(!pageA.IsAllowDescendantFocusEnabled());
  DALI_TEST_CHECK(!pageA.IsFocusable());
  navigator.PopModal(false);
  DALI_TEST_CHECK(pageA.IsAllowDescendantFocusEnabled());
  DALI_TEST_CHECK(pageA.IsFocusable());
  END_TEST;
}

int UtcDaliNavigatorPageAccessibilityRootFollowsTopPageP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto*             root      = RootAccessible(application);
  auto              navigator = Navigator::New();
  View              pageA     = View::New();
  View              pageB     = View::New();
  View              pageC     = View::New();

  navigator.SetPageAccessibilityRootEnabled(true);

  // Only a Navigator shown on the scene registers its top page.
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(DefaultLabel(application) == root);
  application.GetScene().Add(navigator);
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(pageA));
  navigator.Push(pageB, false);
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(pageB));
  navigator.Pop(false);
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(pageA));
  navigator.Push(pageB, false);
  navigator.Remove(pageB);
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(pageA));
  navigator.InsertBefore(pageC, pageA);
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(pageA));
  navigator.Remove(pageC);
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(pageA));

  navigator.SetProperty(Actor::Property::VISIBLE, false);
  DALI_TEST_CHECK(DefaultLabel(application) == root);
  navigator.SetProperty(Actor::Property::VISIBLE, true);
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(pageA));
  application.GetScene().Remove(navigator);
  DALI_TEST_CHECK(DefaultLabel(application) == root);
  application.GetScene().Add(navigator);
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(pageA));
  navigator.Clear();
  DALI_TEST_CHECK(DefaultLabel(application) == root);
  END_TEST;
}

int UtcDaliNavigatorPageAccessibilityRootSwitchP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto*             root      = RootAccessible(application);
  auto              navigator = Navigator::New();
  DALI_TEST_CHECK(!navigator.IsPageAccessibilityRootEnabled());
  application.GetScene().Add(navigator);
  View pageA = View::New();
  View pageB = View::New();

  navigator.Push(pageA, false);
  DALI_TEST_CHECK(DefaultLabel(application) == root);
  navigator.SetPageAccessibilityRootEnabled(true);
  DALI_TEST_CHECK(navigator.IsPageAccessibilityRootEnabled());
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(pageA));
  navigator.SetPageAccessibilityRootEnabled(false);
  DALI_TEST_CHECK(!navigator.IsPageAccessibilityRootEnabled());
  DALI_TEST_CHECK(DefaultLabel(application) == root);
  navigator.Push(pageB, false);
  DALI_TEST_CHECK(DefaultLabel(application) == root);
  navigator.SetPageAccessibilityRootEnabled(true);
  DALI_TEST_CHECK(navigator.IsPageAccessibilityRootEnabled());
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(pageB));
  navigator.SetPageAccessibilityRootEnabled(true);
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(pageB));

  // An off-scene Navigator only records the setting.
  auto offScene = Navigator::New();
  offScene.SetPageAccessibilityRootEnabled(false);
  DALI_TEST_CHECK(!offScene.IsPageAccessibilityRootEnabled());
  offScene.SetPageAccessibilityRootEnabled(true);
  DALI_TEST_CHECK(offScene.IsPageAccessibilityRootEnabled());
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(pageB));
  END_TEST;
}

int UtcDaliNavigatorPageAccessibilityRootWithDialogsP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  navigator.SetPageAccessibilityRootEnabled(true);
  View              pageA  = View::New();
  View              pageB  = View::New();
  auto              first  = Dialog::New();
  auto              second = Dialog::New();
  DialogPostOptions options;
  options.SetAnimated(false);

  navigator.Push(pageA, false);
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(pageA));
  DALI_TEST_CHECK(first.Post(navigator, options));
  Advance(application);
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(first));

  // A page pushed under a showing Dialog never takes the root from it.
  navigator.Push(pageB, false);
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(first));
  DALI_TEST_CHECK(second.Post(navigator, options));
  Advance(application);
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(second));
  second.Dismiss(false);
  Advance(application);
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(first));
  first.Dismiss(false);
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(pageB));
  END_TEST;
}

int UtcDaliNavigatorPageAccessibilityRootPlainModalP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto*             root      = RootAccessible(application);
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  navigator.SetPageAccessibilityRootEnabled(true);
  View pageA     = View::New();
  View plain     = View::New();
  View content   = View::New();
  auto container = DialogContainer::New();
  container.SetModalContent(content);

  // Any modal withdraws the page; a plain View modal does not become the root itself.
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(pageA));
  navigator.PushModal(plain, false);
  DALI_TEST_CHECK(DefaultLabel(application) == root);
  navigator.PopModal(false);
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(pageA));
  navigator.PushModal(container, false);
  Advance(application);
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(content));
  navigator.PopModal(false);
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(pageA));
  END_TEST;
}

// By default the top page is not the screen reader's navigation root, so the Views around a Navigator that does not
// cover its Window stay reachable. A Dialog is still the root while it shows.
int UtcDaliNavigatorPageAccessibilityRootOffByDefaultP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto*             root      = RootAccessible(application);
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  View              pageA  = View::New();
  View              pageB  = View::New();
  auto              dialog = Dialog::New();
  DialogPostOptions options;
  options.SetAnimated(false);

  DALI_TEST_CHECK(!navigator.IsPageAccessibilityRootEnabled());
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(DefaultLabel(application) == root);
  navigator.Push(pageB, false);
  DALI_TEST_CHECK(DefaultLabel(application) == root);
  navigator.Pop(false);
  DALI_TEST_CHECK(DefaultLabel(application) == root);
  DALI_TEST_CHECK(dialog.Post(navigator, options));
  Advance(application);
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(dialog));
  dialog.Dismiss(false);
  Advance(application);
  DALI_TEST_CHECK(DefaultLabel(application) == root);
  END_TEST;
}

// A top page that the application hides is not the navigation root while it is hidden, alone or with a View around
// the Navigator, and is the root again when it is shown. A covered page is not watched.
int UtcDaliNavigatorPageAccessibilityRootHiddenPageP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto*             root      = RootAccessible(application);
  View              frame     = View::New();
  auto              navigator = Navigator::New();
  navigator.SetPageAccessibilityRootEnabled(true);
  application.GetScene().Add(frame);
  frame.Add(navigator);
  View pageA = View::New();
  View pageB = View::New();

  navigator.Push(pageA, false);
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(pageA));
  pageA.SetVisible(false);
  DALI_TEST_CHECK(DefaultLabel(application) == root);
  pageA.SetVisible(true);
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(pageA));
  frame.SetVisible(false);
  DALI_TEST_CHECK(DefaultLabel(application) == root);
  frame.SetVisible(true);
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(pageA));

  navigator.Push(pageB, false);
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(pageB));
  pageA.SetVisible(true);
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(pageB));
  pageA.SetVisible(false);
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(pageB));
  pageB.SetVisible(false);
  DALI_TEST_CHECK(DefaultLabel(application) == root);

  // The page that a Pop reveals is shown by Navigator and registered; the popped page is no longer watched.
  navigator.Pop(false);
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(pageA));
  pageB.SetVisible(true);
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(pageA));

  // Turned off, nothing is registered and the page is no longer watched.
  navigator.SetPageAccessibilityRootEnabled(false);
  DALI_TEST_CHECK(DefaultLabel(application) == root);
  pageA.SetVisible(false);
  pageA.SetVisible(true);
  DALI_TEST_CHECK(DefaultLabel(application) == root);
  END_TEST;
}

// An application that handles Back only at the Window keeps working during a transition: its handler navigates, and
// a second Back during the Pop transition finishes it and pops again.
int UtcDaliNavigatorFocusTransitionKeysReachWindowP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus    = FocusManager::Get();
  View       pageA    = NewPage();
  View       pageB    = NewPage();
  View       pageC    = NewPage();
  TextButton a1       = AddButton(pageA);
  TextButton b1       = AddButton(pageB);
  TextButton c1       = AddButton(pageC);
  unsigned   a1Clicks = 0u;
  unsigned   b1Clicks = 0u;
  unsigned   backs    = 0u;
  a1.ClickedSignal().Connect(&tracker, [&a1Clicks](View, InputEvent)
  { ++a1Clicks; });
  b1.ClickedSignal().Connect(&tracker, [&b1Clicks](View, InputEvent)
  { ++b1Clicks; });
  application.GetScene().KeyEventSignal().Connect(&tracker, [&](Dali::KeyEvent event)
  {
    if(event.GetState() == Dali::KeyEvent::DOWN && event.GetKeyName() == "Escape")
    {
      ++backs;
      navigator.NavigateBack();
    }
  });
  navigator.Push(pageA, false);
  navigator.Push(pageB, false);
  navigator.Push(pageC, false);
  DALI_TEST_CHECK(FocusByKey(c1));

  PressEscape(application);
  DALI_TEST_EQUALS(backs, 1u, TEST_LOCATION);
  DALI_TEST_CHECK(navigator.GetCurrentView() == pageB);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);

  // Enter on the focused button of the incoming page does not click it while the transition plays.
  PressReturn(application);
  DALI_TEST_EQUALS(b1Clicks, 0u, TEST_LOCATION);

  PressEscape(application);
  DALI_TEST_EQUALS(backs, 2u, TEST_LOCATION);
  DALI_TEST_CHECK(navigator.GetCurrentView() == pageA);
  DALI_TEST_CHECK(!pageC.GetParent());
  DALI_TEST_CHECK(pageB.GetParent());

  Advance(application);
  DALI_TEST_CHECK(!pageB.GetParent());
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);
  PressReturn(application);
  DALI_TEST_EQUALS(a1Clicks, 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(b1Clicks, 0u, TEST_LOCATION);
  END_TEST;
}

// The covered page takes no focus, during the transition that still shows it and afterwards: a request from code is
// refused, and a direction key pressed outside the Navigator passes it by.
int UtcDaliNavigatorFocusLeavingPageTakesNoFocusP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = Navigator::New();
  navigator.SetPivot(Pivot::TOP_LEFT);
  navigator.SetParentOrigin(ParentOrigin::TOP_LEFT);
  navigator.SetRequestedWidth(200.0f);
  navigator.SetRequestedHeight(200.0f);
  application.GetScene().Add(navigator);
  TextButton outside = TextButton::New("Outside");
  outside.SetPivot(Pivot::TOP_LEFT);
  outside.SetParentOrigin(ParentOrigin::TOP_LEFT);
  application.GetScene().Add(outside);
  auto       focus = FocusManager::Get();
  View       pageA = NewPage();
  View       pageB = NewPage();
  TextButton a1    = AddButton(pageA);
  TextButton b1    = AddButton(pageB);
  a1.SetLayoutParams(AbsoluteLayoutParams::New().SetBounds(LayoutRect(120.0f, 0.0f, 60.0f, 40.0f)));
  b1.SetLayoutParams(AbsoluteLayoutParams::New().SetBounds(LayoutRect(0.0f, 0.0f, 60.0f, 40.0f)));
  auto layout = [&]()
  {
    navigator.Measure(200, 200);
    navigator.Arrange(LayoutRect(0, 0, 200, 200));
    outside.Measure(60, 40);
    outside.Arrange(LayoutRect(220, 0, 60, 40));
  };
  navigator.Push(pageA, false);
  layout();
  Advance(application);
  DALI_TEST_CHECK(FocusByKey(a1));

  navigator.Push(pageB, true);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
  layout();
  application.SendNotification();
  application.Render(16);
  application.SendNotification();
  DALI_TEST_CHECK(pageA.IsVisible());
  DALI_TEST_CHECK(!pageA.IsAllowDescendantFocusEnabled());
  DALI_TEST_CHECK(!focus.SetCurrentFocusView(a1));
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
  // The button of the covered page is the nearest one on the left, and is passed by.
  DALI_TEST_CHECK(FocusByKey(outside));
  Dali::Integration::KeyEvent keyDown(
    "Left", "", "", 0, 0, 100, Dali::Integration::KeyEvent::DOWN, "", "", Device::Class::NONE, Device::Subclass::NONE);
  application.ProcessEvent(keyDown);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);

  // The page stays without focus while it is hidden.
  Advance(application);
  DALI_TEST_CHECK(!pageA.IsAllowDescendantFocusEnabled());
  DALI_TEST_CHECK(!focus.SetCurrentFocusView(a1));
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
  END_TEST;
}

// A posted Dialog, and the content of a DialogContainer, become the navigation root when the enter transition
// finishes, not when it starts.
int UtcDaliNavigatorDialogShowingAfterEnterTransitionP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto*             root      = RootAccessible(application);
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  navigator.SetPageAccessibilityRootEnabled(true);
  View     pageA  = View::New();
  auto     dialog = Dialog::New();
  unsigned shown  = 0u;
  dialog.ShownSignal().Connect(&tracker, [&shown](Dialog)
  { ++shown; });
  DialogPostOptions options;
  options.SetAnimated(true);
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(pageA));

  DALI_TEST_CHECK(dialog.Post(navigator, options));
  application.SendNotification();
  application.Render(100);
  application.SendNotification();
  DALI_TEST_CHECK(DefaultLabel(application) == root);
  DALI_TEST_EQUALS(shown, 0u, TEST_LOCATION);
  Advance(application);
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(dialog));
  DALI_TEST_EQUALS(shown, 1u, TEST_LOCATION);
  dialog.Dismiss(false);
  Advance(application);
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(pageA));

  View content   = View::New();
  auto container = DialogContainer::New();
  container.SetModalContent(content);
  navigator.PushModal(container, true);
  application.SendNotification();
  application.Render(100);
  application.SendNotification();
  DALI_TEST_CHECK(DefaultLabel(application) == root);
  Advance(application);
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(content));
  END_TEST;
}

// The Dialog that a PopModal reveals becomes the navigation root again when the transition finishes.
int UtcDaliNavigatorRevealedDialogShowingAfterTransitionP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  View              pageA  = View::New();
  auto              first  = Dialog::New();
  auto              second = Dialog::New();
  DialogPostOptions options;
  options.SetAnimated(false);
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(first.Post(navigator, options));
  DALI_TEST_CHECK(second.Post(navigator, options));
  Advance(application);
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(second));

  second.Dismiss(true);
  application.SendNotification();
  application.Render(100);
  application.SendNotification();
  DALI_TEST_CHECK(DefaultLabel(application) != AccessibleOf(first));
  Advance(application);
  DALI_TEST_CHECK(!second.IsPosted());
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(first));
  END_TEST;
}

// A Dialog dismissed during its enter transition never becomes the navigation root, and its container is released.
int UtcDaliNavigatorDialogDismissedDuringEnterP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  navigator.SetPageAccessibilityRootEnabled(true);
  View     pageA  = View::New();
  auto     dialog = Dialog::New();
  unsigned shown  = 0u;
  unsigned hidden = 0u;
  dialog.ShownSignal().Connect(&tracker, [&shown](Dialog)
  { ++shown; });
  dialog.HiddenSignal().Connect(&tracker, [&hidden](Dialog, DialogDismissReason)
  { ++hidden; });
  DialogPostOptions options;
  options.SetAnimated(true);
  navigator.Push(pageA, false);

  DALI_TEST_CHECK(dialog.Post(navigator, options));
  application.SendNotification();
  application.Render(50);
  application.SendNotification();
  dialog.Dismiss(true);
  DALI_TEST_CHECK(dialog.IsPosted());
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(pageA));
  Advance(application);
  DALI_TEST_CHECK(!dialog.IsPosted());
  DALI_TEST_EQUALS(hidden, 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(shown, 0u, TEST_LOCATION);
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(pageA));

  // A container popped during its enter transition is released once it has left the Navigator.
  View content   = View::New();
  auto container = DialogContainer::New();
  container.SetModalContent(content);
  navigator.PushModal(container, true);
  application.SendNotification();
  application.Render(50);
  application.SendNotification();
  navigator.PopModal(true);
  Advance(application);
  DALI_TEST_CHECK(!container.GetParent());
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(pageA));
  application.GetScene().Add(container);
  Advance(application);
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(content));
  END_TEST;
}

// A Navigator destroyed during a transition gives its children their input settings back and releases the
// DialogContainer it holds.
int UtcDaliNavigatorTransitionDestroyRestoresInputP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  View              pageA     = NewPage();
  View              pageB     = NewPage();
  View              content   = View::New();
  auto              container = DialogContainer::New();
  container.SetModalContent(content);
  {
    auto navigator = Navigator::New();
    application.GetScene().Add(navigator);
    navigator.Push(pageA, false);
    navigator.Push(pageB, true);
    navigator.PushModal(container, true);
    DALI_TEST_CHECK(!pageA.GetProperty<bool>(Actor::Property::SENSITIVE));
    DALI_TEST_CHECK(!container.GetProperty<bool>(Actor::Property::SENSITIVE));
    application.GetScene().Remove(navigator);
  }
  DALI_TEST_CHECK(!container.GetParent());
  DALI_TEST_CHECK(pageA.GetProperty<bool>(Actor::Property::SENSITIVE));
  DALI_TEST_CHECK(pageB.GetProperty<bool>(Actor::Property::SENSITIVE));
  DALI_TEST_CHECK(container.GetProperty<bool>(Actor::Property::SENSITIVE));
  DALI_TEST_CHECK(pageA.IsAllowDescendantFocusEnabled());
  DALI_TEST_CHECK(pageB.IsAllowDescendantFocusEnabled());

  application.GetScene().Add(container);
  Advance(application);
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(content));
  END_TEST;
}

// Clear() during the enter transition of a DialogContainer releases it without reporting its content.
int UtcDaliNavigatorClearDuringDialogEnterP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  auto*             root      = RootAccessible(application);
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  View content   = View::New();
  auto container = DialogContainer::New();
  container.SetModalContent(content);

  navigator.PushModal(container, true);
  application.SendNotification();
  application.Render(50);
  application.SendNotification();
  navigator.Clear();
  DALI_TEST_CHECK(DefaultLabel(application) == root);
  DALI_TEST_CHECK(!container.GetParent());
  DALI_TEST_CHECK(container.GetProperty<bool>(Actor::Property::SENSITIVE));

  application.GetScene().Add(container);
  Advance(application);
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(content));
  END_TEST;
}

// A held DialogContainer that PopModal() leaves to Remove(), because a slot pushed another modal meanwhile, is
// released when it leaves the Navigator, so its content is reported as showing when it is shown elsewhere.
int UtcDaliNavigatorRemovedHeldContainerReleasedP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  View pageA     = View::New();
  View content   = View::New();
  auto container = DialogContainer::New();
  container.SetModalContent(content);
  View cover = View::New();
  bool armed = false;
  navigator.TransitionFinishedSignal().Connect(&tracker, [&](Navigator)
  {
    if(armed)
    {
      armed = false;
      navigator.PushModal(cover, true);
    }
  });
  navigator.Push(pageA, false);

  // The settle in PopModal() finishes the enter transition, whose slot pushes cover, so the container is removed.
  navigator.PushModal(container, true);
  application.SendNotification();
  application.Render(50);
  application.SendNotification();
  armed = true;
  navigator.PopModal(true);
  DALI_TEST_CHECK(!armed);
  DALI_TEST_CHECK(!container.GetParent());
  DALI_TEST_EQUALS(navigator.GetModalStackCount(), 1u, TEST_LOCATION);
  DALI_TEST_CHECK(navigator.GetCurrentView() == cover);

  // No transition finishes after this, so only the release on removal lets the content be reported.
  container.SetProperty(Actor::Property::VISIBLE, true);
  application.GetScene().Add(container);
  Advance(application);
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(content));
  END_TEST;
}

// A DialogContainer that a slot pushes while Clear() settles the running transition is not released by Clear(), so
// its content is reported as showing only when its own enter transition finishes.
int UtcDaliNavigatorClearKeepsPushedContainerHeldP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  auto              navigator = Navigator::New();
  application.GetScene().Add(navigator);
  View firstContent  = View::New();
  auto first         = DialogContainer::New();
  View secondContent = View::New();
  auto second        = DialogContainer::New();
  first.SetModalContent(firstContent);
  second.SetModalContent(secondContent);
  bool armed = false;
  navigator.TransitionFinishedSignal().Connect(&tracker, [&](Navigator)
  {
    if(armed)
    {
      armed = false;
      navigator.PushModal(second, true);
    }
  });

  navigator.PushModal(first, true);
  application.SendNotification();
  application.Render(50);
  application.SendNotification();
  armed = true;
  navigator.Clear();
  DALI_TEST_CHECK(!armed);
  DALI_TEST_CHECK(!first.GetParent());
  DALI_TEST_CHECK(navigator.GetCurrentView() == second);
  application.SendNotification();
  application.Render(100);
  application.SendNotification();
  DALI_TEST_CHECK(DefaultLabel(application) != AccessibleOf(secondContent));

  Advance(application);
  DALI_TEST_CHECK(DefaultLabel(application) == AccessibleOf(secondContent));
  END_TEST;
}
