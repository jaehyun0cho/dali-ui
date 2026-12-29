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

#include <stdlib.h>
#include <iostream>
#include <string>
#include <dali.h>
#include <dali-ui-foundation/dali-ui-foundation.h>
#include <dali-ui-foundation/extension-api/focus-manager.h>
#include <dali-ui-foundation/extension-api/view.h>
#include <dali-ui-components/dali-ui-components.h>
#include <dali-ui-components/public-api/dialog/dialog-container.h>
#include <dali-ui-components/public-api/navigator/navigator.h>
#include <dali-ui-test-suite-utils.h>
#include <dali/integration-api/events/key-event-integ.h>
#include <test-gesture-generator.h>

using namespace Dali;
using namespace Dali::Ui;

void utc_dali_navigator_startup(void)
{
  test_return_value = TET_UNDEF;
}

void utc_dali_navigator_cleanup(void)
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

// Renders a frame in the middle of a default 0.25 second transition.
void RenderMidTransition(UiTestApplication& application)
{
  application.SendNotification();
  application.Render(100);
  application.SendNotification();
}

// Places view at the top-left corner of its parent with a 200x200 size.
void PlaceTopLeft(View view)
{
  view.SetPivot(Pivot::TOP_LEFT);
  view.SetParentOrigin(ParentOrigin::TOP_LEFT);
  view.SetRequestedWidth(200.0f);
  view.SetRequestedHeight(200.0f);
}

void LayoutTopLeft(View view)
{
  view.Measure(200, 200);
  view.Arrange(LayoutRect(0, 0, 200, 200));
}

bool IsSensitive(Actor actor)
{
  return actor.GetProperty<bool>(Actor::Property::SENSITIVE);
}

bool DispatchesKeys(View view)
{
  return view.GetProperty<bool>(View::Property::DISPATCH_KEY_EVENTS);
}

bool IsVisible(Actor actor)
{
  return actor.GetProperty<bool>(Actor::Property::VISIBLE);
}

// A page that is ready to take focus itself from the moment that it is made insensitive.
class EagerPageImpl : public ViewImpl
{
public:
  static View New()
  {
    IntrusivePtr<EagerPageImpl> impl = new EagerPageImpl();
    View                        view = View(*impl);
    impl->Initialize();
    return view;
  }

protected:
  EagerPageImpl()
  : ViewImpl()
  {
  }

  void OnPropertySet(Property::Index index, const Property::Value& value) override
  {
    ViewImpl::OnPropertySet(index, value);
    if(index == Actor::Property::SENSITIVE && !value.Get<bool>()) Self().SetProperty(Actor::Property::FOCUSABLE, true);
  }
};

bool IsExecutionKeyOfTest(const Dali::String& keyName)
{
  return keyName == "Return" || keyName == "XF86Select";
}

// A button of 60x40 at (0, y), so that the direction keys move between the buttons of a page.
TextButton AddButton(View page, float y)
{
  TextButton button = TextButton::New("Button");
  button.SetLayoutParams(AbsoluteLayoutParams::New().SetBounds(LayoutRect(0.0f, y, 60.0f, 40.0f)));
  page.Add(button);
  return button;
}

// One key event; text is the string that the key types.
Dali::Integration::KeyEvent MakeKey(const char* name, Dali::Integration::KeyEvent::State state, const char* text = "")
{
  return Dali::Integration::KeyEvent(name, "", text, 0, 0, 100, state, "", "", Device::Class::KEYBOARD, Device::Subclass::NONE);
}

// Presses and releases a key.
void PressKey(UiTestApplication& application, const char* name, const char* text = "")
{
  application.ProcessEvent(MakeKey(name, Dali::Integration::KeyEvent::DOWN, text));
  application.ProcessEvent(MakeKey(name, Dali::Integration::KeyEvent::UP, text));
}

// Focuses view and indicates it, which is the state FocusManager gives focus that keys move.
bool FocusByKey(View view)
{
  if(!FocusManager::Get().SetCurrentFocusView(view)) return false;
  Dali::Ui::Extension::View::SetState(GetImpl(view), ViewState::FOCUS_INDICATED, true);
  return true;
}

bool IsIndicated(View view)
{
  return view.GetState().Contains(ViewState::FOCUS_INDICATED);
}

bool IsPressed(View view)
{
  return view.GetState().Contains(ViewState::PRESSED);
}
} // namespace

int UtcDaliNavigatorConstructorP(void)
{
  UiTestApplication application;
  Navigator         navigator;
  DALI_TEST_CHECK(!navigator);
  END_TEST;
}

int UtcDaliNavigatorNewP(void)
{
  UiTestApplication application;
  Navigator         navigator = Navigator::New();
  DALI_TEST_CHECK(navigator);
  END_TEST;
}

int UtcDaliNavigatorCopyConstructorP(void)
{
  UiTestApplication application;
  Navigator         navigator = Navigator::New();
  Navigator         copy(navigator);
  DALI_TEST_CHECK(copy);
  DALI_TEST_CHECK(navigator == copy);
  END_TEST;
}

int UtcDaliNavigatorMoveConstructor(void)
{
  UiTestApplication application;
  Navigator         navigator = Navigator::New();
  DALI_TEST_EQUALS(1, navigator.GetBaseObject().ReferenceCount(), TEST_LOCATION);

  Navigator moved = std::move(navigator);
  DALI_TEST_CHECK(moved);
  DALI_TEST_EQUALS(1, moved.GetBaseObject().ReferenceCount(), TEST_LOCATION);
  DALI_TEST_CHECK(!navigator);
  END_TEST;
}

int UtcDaliNavigatorAssignmentOperatorP(void)
{
  UiTestApplication application;
  Navigator         navigator = Navigator::New();
  Navigator         copy;
  copy = navigator;
  DALI_TEST_CHECK(copy);
  DALI_TEST_CHECK(navigator == copy);
  END_TEST;
}

int UtcDaliNavigatorMoveAssignment(void)
{
  UiTestApplication application;
  Navigator         navigator = Navigator::New();
  DALI_TEST_EQUALS(1, navigator.GetBaseObject().ReferenceCount(), TEST_LOCATION);

  Navigator moved;
  moved = std::move(navigator);
  DALI_TEST_CHECK(moved);
  DALI_TEST_EQUALS(1, moved.GetBaseObject().ReferenceCount(), TEST_LOCATION);
  DALI_TEST_CHECK(!navigator);
  END_TEST;
}

int UtcDaliNavigatorDownCastP(void)
{
  UiTestApplication application;
  Navigator         navigator = Navigator::New();
  BaseHandle        object(navigator);
  Navigator         navigator2 = Navigator::DownCast(object);
  Navigator         navigator3 = DownCast<Navigator>(object);
  DALI_TEST_CHECK(navigator2);
  DALI_TEST_CHECK(navigator3);
  END_TEST;
}

int UtcDaliNavigatorDownCastN(void)
{
  UiTestApplication application;
  BaseHandle        unInitializedObject;
  Navigator         navigator2 = Navigator::DownCast(unInitializedObject);
  Navigator         navigator3 = DownCast<Navigator>(unInitializedObject);
  DALI_TEST_CHECK(!navigator2);
  DALI_TEST_CHECK(!navigator3);
  END_TEST;
}

int UtcDaliNavigationTransitionSpecHandleP(void)
{
  UiTestApplication application;

  NavigationTransitionSpec empty;
  DALI_TEST_CHECK(!empty);

  NavigationTransitionSpec spec = NavigationTransitionSpec::New();
  DALI_TEST_CHECK(spec);
  DALI_TEST_EQUALS(0.0f, spec.GetDuration(), TEST_LOCATION);
  DALI_TEST_CHECK(spec.EnterSignal().Empty());
  DALI_TEST_CHECK(spec.ExitSignal().Empty());
  DALI_TEST_CHECK(spec.PopEnterSignal().Empty());
  DALI_TEST_CHECK(spec.PopExitSignal().Empty());
  DALI_TEST_CHECK(spec.SnapIncomingSignal().Empty());
  DALI_TEST_CHECK(spec.SnapOutgoingSignal().Empty());

  spec.SetDuration(-1.0f);
  DALI_TEST_EQUALS(0.0f, spec.GetDuration(), TEST_LOCATION);
  spec.SetDuration(0.42f);
  DALI_TEST_EQUALS(0.42f, spec.GetDuration(), TEST_LOCATION);

  NavigationTransitionSpec copy(spec);
  DALI_TEST_CHECK(copy == spec);
  DALI_TEST_EQUALS(0.42f, copy.GetDuration(), TEST_LOCATION);

  BaseHandle               object(spec);
  NavigationTransitionSpec downcast  = NavigationTransitionSpec::DownCast(object);
  NavigationTransitionSpec downcast2 = DownCast<NavigationTransitionSpec>(object);
  DALI_TEST_CHECK(downcast == spec);
  DALI_TEST_CHECK(downcast2 == spec);

  NavigationTransitionSpec invalid = NavigationTransitionSpec::DownCast(View::New());
  DALI_TEST_CHECK(!invalid);
  END_TEST;
}

int UtcDaliNavigatorPushPopP(void)
{
  UiTestApplication application;
  Navigator         navigator = Navigator::New();

  View p1 = View::New();
  navigator.Push(p1, false);
  DALI_TEST_EQUALS(1u, navigator.GetNavigationStackCount(), TEST_LOCATION);
  DALI_TEST_CHECK(navigator.GetCurrentView() == p1);

  View p2 = View::New();
  navigator.Push(p2, false);
  DALI_TEST_EQUALS(2u, navigator.GetNavigationStackCount(), TEST_LOCATION);
  DALI_TEST_CHECK(navigator.GetCurrentView() == p2);

  View popped = navigator.Pop(false);
  DALI_TEST_CHECK(popped == p2);
  DALI_TEST_EQUALS(1u, navigator.GetNavigationStackCount(), TEST_LOCATION);
  DALI_TEST_CHECK(navigator.GetCurrentView() == p1);
  END_TEST;
}

// The last page can be popped, leaving the stack empty; only an already-empty
// stack returns an empty handle.
int UtcDaliNavigatorPopLastP(void)
{
  UiTestApplication application;
  Navigator         navigator = Navigator::New();

  View p1 = View::New();
  navigator.Push(p1, false);

  View popped = navigator.Pop(false);
  DALI_TEST_CHECK(popped == p1);
  DALI_TEST_EQUALS(0u, navigator.GetNavigationStackCount(), TEST_LOCATION);

  // Popping an already-empty stack returns an empty handle.
  View none = navigator.Pop(false);
  DALI_TEST_CHECK(!none);
  END_TEST;
}

// Pushing the same page twice is ignored.
int UtcDaliNavigatorDuplicatePushP(void)
{
  UiTestApplication application;
  Navigator         navigator = Navigator::New();

  View p1 = View::New();
  navigator.Push(p1, false);
  navigator.Push(p1, false);
  DALI_TEST_EQUALS(1u, navigator.GetNavigationStackCount(), TEST_LOCATION);
  END_TEST;
}

int UtcDaliNavigatorStackItemP(void)
{
  UiTestApplication application;
  Navigator         navigator = Navigator::New();

  View p1 = View::New();
  View p2 = View::New();
  navigator.Push(p1, false);
  navigator.Push(p2, false);

  DALI_TEST_CHECK(navigator.GetNavigationStackItem(0) == p1);
  DALI_TEST_CHECK(navigator.GetNavigationStackItem(1) == p2);
  DALI_TEST_CHECK(!navigator.GetNavigationStackItem(2)); // out of range
  END_TEST;
}

int UtcDaliNavigatorInsertBeforeP(void)
{
  UiTestApplication application;
  Navigator         navigator = Navigator::New();

  View p1 = View::New();
  View p3 = View::New();
  navigator.Push(p1, false);
  navigator.Push(p3, false);

  View p2 = View::New();
  navigator.InsertBefore(p2, p3);

  DALI_TEST_EQUALS(3u, navigator.GetNavigationStackCount(), TEST_LOCATION);
  DALI_TEST_CHECK(navigator.GetNavigationStackItem(0) == p1);
  DALI_TEST_CHECK(navigator.GetNavigationStackItem(1) == p2);
  DALI_TEST_CHECK(navigator.GetNavigationStackItem(2) == p3);
  END_TEST;
}

int UtcDaliNavigatorModalP(void)
{
  UiTestApplication application;
  Navigator         navigator = Navigator::New();

  View page = View::New();
  navigator.Push(page, false);

  View modal = View::New();
  navigator.PushModal(modal, false);
  DALI_TEST_EQUALS(1u, navigator.GetModalStackCount(), TEST_LOCATION);
  // Current view prioritises the modal stack.
  DALI_TEST_CHECK(navigator.GetCurrentView() == modal);

  View popped = navigator.PopModal(false);
  DALI_TEST_CHECK(popped == modal);
  DALI_TEST_EQUALS(0u, navigator.GetModalStackCount(), TEST_LOCATION);
  DALI_TEST_CHECK(navigator.GetCurrentView() == page);
  END_TEST;
}

int UtcDaliNavigatorNavigateBackP(void)
{
  UiTestApplication application;
  Navigator         navigator = Navigator::New();

  View p1 = View::New();
  navigator.Push(p1, false);
  // Nothing to go back to with a single page.
  DALI_TEST_CHECK(navigator.NavigateBack() == false);

  View p2 = View::New();
  navigator.Push(p2, false);
  DALI_TEST_CHECK(navigator.NavigateBack() == true);
  DALI_TEST_EQUALS(1u, navigator.GetNavigationStackCount(), TEST_LOCATION);

  View modal = View::New();
  navigator.PushModal(modal, false);
  DALI_TEST_CHECK(navigator.NavigateBack() == true);
  DALI_TEST_EQUALS(0u, navigator.GetModalStackCount(), TEST_LOCATION);
  END_TEST;
}

// A BackRequested callback can consume Back so the current page is not popped.
int UtcDaliNavigatorBackRequestedSignalP(void)
{
  UiTestApplication application;
  Navigator         navigator = Navigator::New();

  View p1 = View::New();
  View p2 = View::New();
  navigator.Push(p1, false);
  navigator.Push(p2, false);

  bool falseListenerCalled = false;
  bool consumed            = false;
  navigator.BackRequestedSignal().Connect(&application, [&falseListenerCalled](Navigator, View)
  {
    falseListenerCalled = true;
    return false;
  });
  navigator.BackRequestedSignal().Connect(&application, [&consumed, navigator, p2](Navigator source, View page)
  {
    consumed = (source == navigator && page == p2);
    return consumed;
  });

  bool handled = navigator.NavigateBack();
  DALI_TEST_CHECK(handled);
  DALI_TEST_CHECK(falseListenerCalled);
  DALI_TEST_CHECK(consumed);
  // Consumed -> page must NOT be popped.
  DALI_TEST_EQUALS(2u, navigator.GetNavigationStackCount(), TEST_LOCATION);
  END_TEST;
}

int UtcDaliNavigatorBackRequestedSignalFallsThroughP(void)
{
  UiTestApplication application;
  Navigator         navigator = Navigator::New();

  View p1 = View::New();
  View p2 = View::New();
  navigator.Push(p1, false);
  navigator.Push(p2, false);

  bool callbackCalled = false;
  navigator.BackRequestedSignal().Connect(&application, [&callbackCalled, p2](Navigator, View page)
  {
    callbackCalled = (page == p2);
    return false;
  });

  DALI_TEST_CHECK(navigator.NavigateBack());
  DALI_TEST_CHECK(callbackCalled);
  DALI_TEST_EQUALS(1u, navigator.GetNavigationStackCount(), TEST_LOCATION);
  DALI_TEST_CHECK(navigator.GetCurrentView() == p1);
  END_TEST;
}

int UtcDaliNavigatorBackRequestedSignalModalP(void)
{
  UiTestApplication application;
  Navigator         navigator = Navigator::New();

  navigator.Push(View::New(), false);
  View modal = View::New();
  navigator.PushModal(modal, false);

  bool modalReceived = false;
  navigator.BackRequestedSignal().Connect(&application, [&modalReceived, modal](Navigator, View current)
  {
    modalReceived = (current == modal);
    return modalReceived;
  });

  DALI_TEST_CHECK(navigator.NavigateBack());
  DALI_TEST_CHECK(modalReceived);
  DALI_TEST_EQUALS(1u, navigator.GetModalStackCount(), TEST_LOCATION);
  DALI_TEST_CHECK(navigator.GetCurrentView() == modal);
  END_TEST;
}

int UtcDaliNavigatorClearP(void)
{
  UiTestApplication application;
  Navigator         navigator = Navigator::New();

  navigator.Push(View::New(), false);
  navigator.Push(View::New(), false);
  navigator.PushModal(View::New(), false);

  navigator.Clear();
  DALI_TEST_EQUALS(0u, navigator.GetNavigationStackCount(), TEST_LOCATION);
  DALI_TEST_EQUALS(0u, navigator.GetModalStackCount(), TEST_LOCATION);
  DALI_TEST_CHECK(!navigator.GetCurrentView());
  END_TEST;
}

// A view already in one stack must not be accepted into the other stack.
int UtcDaliNavigatorCrossStackRejectN(void)
{
  UiTestApplication application;
  Navigator         navigator = Navigator::New();

  View shared = View::New();
  navigator.Push(shared, false);
  navigator.PushModal(shared, false); // must be rejected (already in nav stack)
  DALI_TEST_EQUALS(1u, navigator.GetNavigationStackCount(), TEST_LOCATION);
  DALI_TEST_EQUALS(0u, navigator.GetModalStackCount(), TEST_LOCATION);

  View modalOnly = View::New();
  navigator.PushModal(modalOnly, false);
  navigator.Push(modalOnly, false); // must be rejected (already in modal stack)
  DALI_TEST_EQUALS(1u, navigator.GetNavigationStackCount(), TEST_LOCATION);
  DALI_TEST_EQUALS(1u, navigator.GetModalStackCount(), TEST_LOCATION);
  END_TEST;
}

int UtcDaliNavigatorClearTransitionSpecsP(void)
{
  UiTestApplication application;
  Navigator         navigator = Navigator::New();

  View root = View::New();
  navigator.Push(root, false);

  int                      enterCount = 0;
  NavigationTransitionSpec spec       = NavigationTransitionSpec::New();
  spec.EnterSignal().Connect(&application, [&enterCount](Animation&, View)
  {
    ++enterCount;
  });

  navigator.SetTransitionSpec(spec);
  navigator.ClearTransitionSpec();
  navigator.Push(View::New(), true);
  DALI_TEST_EQUALS(0, enterCount, TEST_LOCATION);
  navigator.Pop(false);

  View page = View::New();
  navigator.SetPageTransitionSpec(page, spec);
  navigator.ClearPageTransitionSpec(page);
  navigator.Push(page, true);
  DALI_TEST_EQUALS(0, enterCount, TEST_LOCATION);
  navigator.Pop(false);

  navigator.SetModalTransitionSpec(spec);
  navigator.ClearModalTransitionSpec();
  navigator.PushModal(View::New(), true);
  DALI_TEST_EQUALS(0, enterCount, TEST_LOCATION);
  navigator.PopModal(false);

  View modal = View::New();
  navigator.SetPageModalTransitionSpec(modal, spec);
  navigator.ClearPageModalTransitionSpec(modal);
  navigator.PushModal(modal, true);
  DALI_TEST_EQUALS(0, enterCount, TEST_LOCATION);
  END_TEST;
}

int UtcDaliNavigatorTransitionSpecReentrantClearP(void)
{
  UiTestApplication application;
  Navigator         navigator = Navigator::New();

  navigator.Push(View::New(), false);

  int                      firstEnterCount  = 0;
  int                      secondEnterCount = 0;
  int                      exitCount        = 0;
  int                      snapCount        = 0;
  bool                     pushIgnored      = false;
  NavigationTransitionSpec animatorSpec     = NavigationTransitionSpec::New();
  animatorSpec.EnterSignal().Connect(&application, [&navigator, &firstEnterCount, &pushIgnored](Animation&, View)
  {
    ++firstEnterCount;
    navigator.ClearTransitionSpec();
    const uint32_t oldCount = navigator.GetNavigationStackCount();
    navigator.Push(View::New(), false);
    pushIgnored = (navigator.GetNavigationStackCount() == oldCount);
  });
  animatorSpec.EnterSignal().Connect(&application, [&secondEnterCount](Animation&, View)
  {
    ++secondEnterCount;
  });
  animatorSpec.ExitSignal().Connect(&application, [&exitCount](Animation&, View)
  {
    ++exitCount;
  });
  animatorSpec.SnapIncomingSignal().Connect(&application, [&snapCount](View)
  {
    ++snapCount;
  });

  navigator.SetTransitionSpec(animatorSpec);
  animatorSpec.Reset(); // Navigator is now the only persistent owner.
  navigator.Push(View::New(), true);

  DALI_TEST_EQUALS(1, firstEnterCount, TEST_LOCATION);
  DALI_TEST_EQUALS(1, secondEnterCount, TEST_LOCATION);
  DALI_TEST_EQUALS(1, exitCount, TEST_LOCATION);
  DALI_TEST_CHECK(pushIgnored);

  // Completing the in-flight transition still uses the original snap snapshot,
  // even though its animator callback cleared Navigator's stored spec.
  navigator.Push(View::New(), false);
  DALI_TEST_EQUALS(1, snapCount, TEST_LOCATION);

  int                      firstSnapCount  = 0;
  int                      secondSnapCount = 0;
  NavigationTransitionSpec snapSpec        = NavigationTransitionSpec::New();
  snapSpec.SnapIncomingSignal().Connect(&application, [&navigator, &firstSnapCount](View)
  {
    ++firstSnapCount;
    navigator.ClearTransitionSpec();
  });
  snapSpec.SnapIncomingSignal().Connect(&application, [&secondSnapCount](View)
  {
    ++secondSnapCount;
  });

  navigator.SetTransitionSpec(snapSpec);
  snapSpec.Reset(); // Exercise re-entrant destruction during SnapView().
  navigator.Push(View::New(), false);

  DALI_TEST_EQUALS(1, firstSnapCount, TEST_LOCATION);
  DALI_TEST_EQUALS(1, secondSnapCount, TEST_LOCATION);
  END_TEST;
}

int UtcDaliNavigatorGlobalTransitionSpecP(void)
{
  UiTestApplication application;
  Navigator         navigator = Navigator::New();

  View p1 = View::New();
  navigator.Push(p1, false);

  int enterCount = 0;
  int exitCount  = 0;

  NavigationTransitionSpec spec = NavigationTransitionSpec::New();
  spec.EnterSignal().Connect(&application, [&enterCount](Animation& anim, View view)
  {
    ++enterCount;
    view.SetProperty(Actor::Property::OPACITY, 0.0f);
    anim.AnimateTo(Property(view, Actor::Property::OPACITY), 1.0f);
  });
  spec.ExitSignal().Connect(&application, [&exitCount](Animation& anim, View view)
  {
    ++exitCount;
    anim.AnimateTo(Property(view, Actor::Property::OPACITY), 0.5f);
  });
  spec.SnapIncomingSignal().Connect(&application, [](View view)
  {
    view.SetProperty(Actor::Property::OPACITY, 1.0f);
  });
  spec.SnapOutgoingSignal().Connect(&application, [](View view)
  {
    view.SetProperty(Actor::Property::OPACITY, 1.0f);
  });

  navigator.SetTransitionSpec(spec);

  View p2 = View::New();
  navigator.Push(p2, true);

  DALI_TEST_EQUALS(1, enterCount, TEST_LOCATION);
  DALI_TEST_EQUALS(1, exitCount, TEST_LOCATION);
  END_TEST;
}

int UtcDaliNavigatorPageTransitionSpecPriorityP(void)
{
  UiTestApplication application;
  Navigator         navigator = Navigator::New();

  View p1 = View::New();
  navigator.Push(p1, false);

  int globalEnterCount = 0;
  int globalExitCount  = 0;
  int pageEnterCount   = 0;

  NavigationTransitionSpec globalSpec = NavigationTransitionSpec::New();
  globalSpec.EnterSignal().Connect(&application, [&globalEnterCount](Animation& anim, View view)
  {
    ++globalEnterCount;
    view.SetProperty(Actor::Property::OPACITY, 0.0f);
    anim.AnimateTo(Property(view, Actor::Property::OPACITY), 1.0f);
  });
  globalSpec.ExitSignal().Connect(&application, [&globalExitCount](Animation& anim, View view)
  {
    ++globalExitCount;
    anim.AnimateTo(Property(view, Actor::Property::OPACITY), 0.5f);
  });
  globalSpec.SnapIncomingSignal().Connect(&application, [](View view)
  {
    view.SetProperty(Actor::Property::OPACITY, 1.0f);
  });
  globalSpec.SnapOutgoingSignal().Connect(&application, [](View view)
  {
    view.SetProperty(Actor::Property::OPACITY, 1.0f);
  });
  navigator.SetTransitionSpec(globalSpec);

  View                     p2       = View::New();
  NavigationTransitionSpec pageSpec = NavigationTransitionSpec::New();
  pageSpec.EnterSignal().Connect(&application, [&pageEnterCount](Animation& anim, View view)
  {
    ++pageEnterCount;
    view.SetProperty(Actor::Property::OPACITY, 0.0f);
    anim.AnimateTo(Property(view, Actor::Property::OPACITY), 1.0f);
  });
  pageSpec.SnapIncomingSignal().Connect(&application, [](View view)
  {
    view.SetProperty(Actor::Property::OPACITY, 1.0f);
  });
  navigator.SetPageTransitionSpec(p2, pageSpec);

  navigator.Push(p2, true);

  DALI_TEST_EQUALS(0, globalEnterCount, TEST_LOCATION);
  DALI_TEST_EQUALS(1, pageEnterCount, TEST_LOCATION);
  DALI_TEST_EQUALS(1, globalExitCount, TEST_LOCATION);

  navigator.ClearPageTransitionSpec(p2);
  navigator.Pop(false);

  globalEnterCount = 0;
  globalExitCount  = 0;
  pageEnterCount   = 0;
  navigator.Push(p2, true);

  DALI_TEST_EQUALS(1, globalEnterCount, TEST_LOCATION);
  DALI_TEST_EQUALS(0, pageEnterCount, TEST_LOCATION);
  DALI_TEST_EQUALS(1, globalExitCount, TEST_LOCATION);
  END_TEST;
}

int UtcDaliNavigatorModalTransitionSpecIsSeparatedP(void)
{
  UiTestApplication application;
  Navigator         navigator = Navigator::New();

  View page = View::New();
  navigator.Push(page, false);

  int navExitCount    = 0;
  int modalEnterCount = 0;
  int modalExitCount  = 0;

  NavigationTransitionSpec navSpec = NavigationTransitionSpec::New();
  navSpec.ExitSignal().Connect(&application, [&navExitCount](Animation& anim, View view)
  {
    ++navExitCount;
    anim.AnimateTo(Property(view, Actor::Property::OPACITY), 0.5f);
  });
  navigator.SetTransitionSpec(navSpec);

  View builtInModal = View::New();
  navigator.PushModal(builtInModal, true);
  DALI_TEST_EQUALS(0, navExitCount, TEST_LOCATION);
  navigator.PopModal(false);

  NavigationTransitionSpec modalSpec = NavigationTransitionSpec::New();
  modalSpec.EnterSignal().Connect(&application, [&modalEnterCount](Animation& anim, View view)
  {
    ++modalEnterCount;
    view.SetProperty(Actor::Property::OPACITY, 0.0f);
    anim.AnimateTo(Property(view, Actor::Property::OPACITY), 1.0f);
  });
  modalSpec.ExitSignal().Connect(&application, [&modalExitCount](Animation& anim, View view)
  {
    ++modalExitCount;
    anim.AnimateTo(Property(view, Actor::Property::OPACITY), 1.0f);
  });
  navigator.SetModalTransitionSpec(modalSpec);

  View modal = View::New();
  navigator.PushModal(modal, true);

  DALI_TEST_EQUALS(0, navExitCount, TEST_LOCATION);
  DALI_TEST_EQUALS(1, modalEnterCount, TEST_LOCATION);
  DALI_TEST_EQUALS(1, modalExitCount, TEST_LOCATION);
  END_TEST;
}

int UtcDaliNavigatorPageTransitionAnimationEnabledP(void)
{
  UiTestApplication application;
  Navigator         navigator = Navigator::New();

  View p1 = View::New();
  navigator.Push(p1, false);

  int enterCount = 0;

  NavigationTransitionSpec spec = NavigationTransitionSpec::New();
  spec.EnterSignal().Connect(&application, [&enterCount](Animation& anim, View view)
  {
    ++enterCount;
    view.SetProperty(Actor::Property::OPACITY, 0.0f);
    anim.AnimateTo(Property(view, Actor::Property::OPACITY), 1.0f);
  });
  navigator.SetTransitionSpec(spec);

  navigator.SetPageTransitionAnimationEnabled(false);
  DALI_TEST_CHECK(!navigator.IsPageTransitionAnimationEnabled());

  View p2 = View::New();
  navigator.Push(p2, true);
  DALI_TEST_EQUALS(0, enterCount, TEST_LOCATION);
  DALI_TEST_EQUALS(2u, navigator.GetNavigationStackCount(), TEST_LOCATION);
  DALI_TEST_CHECK(navigator.GetCurrentView() == p2);

  navigator.SetPageTransitionAnimationEnabled(true);
  DALI_TEST_CHECK(navigator.IsPageTransitionAnimationEnabled());

  View p3 = View::New();
  navigator.Push(p3, true);
  DALI_TEST_EQUALS(1, enterCount, TEST_LOCATION);
  END_TEST;
}

int UtcDaliNavigatorModalTransitionAnimationEnabledP(void)
{
  UiTestApplication application;
  Navigator         navigator = Navigator::New();

  View page = View::New();
  navigator.Push(page, false);

  int exitCount = 0;

  NavigationTransitionSpec spec = NavigationTransitionSpec::New();
  spec.PopExitSignal().Connect(&application, [&exitCount](Animation& anim, View view)
  {
    ++exitCount;
    anim.AnimateTo(Property(view, Actor::Property::OPACITY), 0.0f);
  });
  navigator.SetModalTransitionSpec(spec);

  View modal = View::New();
  navigator.PushModal(modal, false);

  navigator.SetPageTransitionAnimationEnabled(false);
  DALI_TEST_CHECK(!navigator.IsPageTransitionAnimationEnabled());

  navigator.PopModal(true);
  DALI_TEST_EQUALS(1, exitCount, TEST_LOCATION);
  DALI_TEST_EQUALS(0u, navigator.GetModalStackCount(), TEST_LOCATION);

  navigator.SetPageTransitionAnimationEnabled(true);
  DALI_TEST_CHECK(navigator.IsPageTransitionAnimationEnabled());

  View modal2 = View::New();
  navigator.PushModal(modal2, false);

  navigator.SetModalTransitionAnimationEnabled(false);
  DALI_TEST_CHECK(!navigator.IsModalTransitionAnimationEnabled());

  navigator.PopModal(true);
  DALI_TEST_EQUALS(1, exitCount, TEST_LOCATION);
  DALI_TEST_EQUALS(0u, navigator.GetModalStackCount(), TEST_LOCATION);

  View modal3 = View::New();
  navigator.PushModal(modal3, false);

  navigator.SetModalTransitionAnimationEnabled(true);
  DALI_TEST_CHECK(navigator.IsModalTransitionAnimationEnabled());

  navigator.PopModal(true);
  DALI_TEST_EQUALS(2, exitCount, TEST_LOCATION);
  END_TEST;
}

int UtcDaliNavigatorPageTransitionAtTeardownP(void)
{
  UiTestApplication application;
  ConnectionTracker tracker;
  Navigator         navigator = Navigator::New();
  application.GetScene().Add(navigator);

  int finishedCount = 0;
  navigator.TransitionFinishedSignal().Connect(&tracker, [&finishedCount](Navigator)
  {
    ++finishedCount;
  });

  View page1 = View::New();
  View page2 = View::New();
  navigator.Push(page1, false);
  DALI_TEST_EQUALS(1, finishedCount, TEST_LOCATION);

  // Left unfinished on purpose. The scene keeps the Navigator until the application is torn down,
  // so it is destroyed after the adaptor has stopped and Core is gone, with the fade still running.
  navigator.Push(page2, true);
  DALI_TEST_EQUALS(1, finishedCount, TEST_LOCATION);
  DALI_TEST_CHECK(navigator.GetCurrentView() == page2);
  END_TEST;
}

// The covered page stays visible until the Push transition finishes. It takes no focus from the moment it is covered
// until it is the top page again, and no child takes touch while the transition plays.
int UtcDaliNavigatorPushKeepsCoveredPageVisibleP(void)
{
  UiTestApplication application;
  ConnectionTracker tracker;
  Navigator         navigator = Navigator::New();
  application.GetScene().Add(navigator);
  View pageA = View::New();
  View pageB = View::New();
  navigator.Push(pageA, false);

  int  visibilityChanges = 0;
  bool visibleAtWill     = false;
  bool visibleAtDid      = true;
  pageA.OnSceneVisibilityChangedSignal().Connect(&tracker, [&visibilityChanges](Actor, bool)
  { ++visibilityChanges; });
  navigator.PageWillDisappearSignal().Connect(&tracker, [&](Navigator, View page, bool)
  {
    if(page == pageA) visibleAtWill = IsVisible(page);
  });
  navigator.PageDidDisappearSignal().Connect(&tracker, [&](Navigator, View page, bool)
  {
    if(page == pageA) visibleAtDid = IsVisible(page);
  });

  navigator.Push(pageB, true);
  DALI_TEST_EQUALS(visibilityChanges, 0, TEST_LOCATION);
  DALI_TEST_CHECK(visibleAtWill);
  DALI_TEST_CHECK(IsVisible(pageA));
  DALI_TEST_CHECK(!pageA.IsAllowDescendantFocusEnabled());
  DALI_TEST_CHECK(!IsSensitive(pageA));
  DALI_TEST_CHECK(!IsSensitive(pageB));
  DALI_TEST_CHECK(IsSensitive(navigator));

  RenderMidTransition(application);
  DALI_TEST_CHECK(IsVisible(pageA));
  DALI_TEST_EQUALS(visibilityChanges, 0, TEST_LOCATION);

  Advance(application);
  DALI_TEST_CHECK(!IsVisible(pageA));
  DALI_TEST_EQUALS(visibilityChanges, 1, TEST_LOCATION);
  DALI_TEST_CHECK(!visibleAtDid);
  DALI_TEST_CHECK(!pageA.IsAllowDescendantFocusEnabled());
  DALI_TEST_CHECK(IsSensitive(pageA));
  DALI_TEST_CHECK(IsSensitive(pageB));

  navigator.Pop(false);
  DALI_TEST_CHECK(pageA.IsAllowDescendantFocusEnabled());
  END_TEST;
}

// A custom transition does not hide the covered page at the start and show it again; it is hidden once, at the end.
int UtcDaliNavigatorCustomPushKeepsCoveredPageVisibleP(void)
{
  UiTestApplication application;
  ConnectionTracker tracker;
  Navigator         navigator = Navigator::New();
  application.GetScene().Add(navigator);
  View pageA = View::New();
  View pageB = View::New();
  navigator.Push(pageA, false);

  NavigationTransitionSpec spec = NavigationTransitionSpec::New();
  spec.EnterSignal().Connect(&tracker, [](Animation& animation, View view)
  {
    view.SetProperty(Actor::Property::OPACITY, 0.0f);
    animation.AnimateTo(Property(view, Actor::Property::OPACITY), 1.0f);
  });
  spec.ExitSignal().Connect(&tracker, [](Animation& animation, View view)
  { animation.AnimateTo(Property(view, Actor::Property::OPACITY), 0.0f); });
  navigator.SetTransitionSpec(spec);

  int visibilityChanges = 0;
  pageA.OnSceneVisibilityChangedSignal().Connect(&tracker, [&visibilityChanges](Actor, bool)
  { ++visibilityChanges; });

  navigator.Push(pageB, true);
  DALI_TEST_EQUALS(visibilityChanges, 0, TEST_LOCATION);
  DALI_TEST_CHECK(IsVisible(pageA));
  DALI_TEST_CHECK(IsVisible(pageB));
  RenderMidTransition(application);
  DALI_TEST_CHECK(IsVisible(pageA));

  Advance(application);
  DALI_TEST_EQUALS(visibilityChanges, 1, TEST_LOCATION);
  DALI_TEST_CHECK(!IsVisible(pageA));
  DALI_TEST_CHECK(IsVisible(pageB));
  END_TEST;
}

// A modal covered by an animated PushModal stays visible until the transition finishes, and takes no focus from the
// moment it is covered. The page below it, which is not part of the transition, takes no touch either.
int UtcDaliNavigatorStackedPushModalKeepsCoveredModalVisibleP(void)
{
  UiTestApplication application;
  Navigator         navigator = Navigator::New();
  application.GetScene().Add(navigator);
  View page = View::New();
  View m1   = View::New();
  View m2   = View::New();
  navigator.Push(page, false);
  navigator.PushModal(m1, false);

  navigator.PushModal(m2, true);
  DALI_TEST_CHECK(IsVisible(m1));
  DALI_TEST_CHECK(!m1.IsAllowDescendantFocusEnabled());
  DALI_TEST_CHECK(!IsSensitive(m1));
  DALI_TEST_CHECK(!IsSensitive(m2));
  DALI_TEST_CHECK(!IsSensitive(page));
  RenderMidTransition(application);
  DALI_TEST_CHECK(IsVisible(m1));

  Advance(application);
  DALI_TEST_CHECK(!IsVisible(m1));
  DALI_TEST_CHECK(IsVisible(page));
  DALI_TEST_CHECK(!m1.IsAllowDescendantFocusEnabled());
  // Plain modal Views contain nothing: the page below them still takes focus.
  DALI_TEST_CHECK(page.IsAllowDescendantFocusEnabled());
  DALI_TEST_CHECK(IsSensitive(m1));
  DALI_TEST_CHECK(IsSensitive(m2));
  DALI_TEST_CHECK(IsSensitive(page));

  navigator.PopModal(false);
  DALI_TEST_CHECK(m1.IsAllowDescendantFocusEnabled());
  END_TEST;
}

// While a transition plays, the Navigator takes the touches of its children, so neither they nor a View behind the
// Navigator receive them.
int UtcDaliNavigatorTransitionBlocksTouchP(void)
{
  UiTestApplication application;
  ConnectionTracker tracker;
  // Applications get geometry hit-testing from UiConfig; the touch boundary of the Navigator relies on it.
  application.GetScene().SetGeometryHittestEnabled(true);
  InteractiveView background = InteractiveView::New();
  PlaceTopLeft(background);
  application.GetScene().Add(background);
  Navigator navigator = Navigator::New();
  PlaceTopLeft(navigator);
  application.GetScene().Add(navigator);
  InteractiveView pageA            = InteractiveView::New();
  View            pageB            = View::New();
  unsigned        backgroundClicks = 0u;
  unsigned pageAClicks      = 0u;
  background.ClickedSignal().Connect(&tracker, [&backgroundClicks](View, InputEvent)
  { ++backgroundClicks; });
  pageA.ClickedSignal().Connect(&tracker, [&pageAClicks](View, InputEvent)
  { ++pageAClicks; });
  navigator.Push(pageA, false);
  LayoutTopLeft(background);
  LayoutTopLeft(navigator);
  Advance(application);

  navigator.Push(pageB, true);
  LayoutTopLeft(navigator);
  RenderMidTransition(application);
  TestGenerateTap(application, 100.0f, 100.0f, 100u);
  DALI_TEST_EQUALS(pageAClicks, 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(backgroundClicks, 0u, TEST_LOCATION);

  // After the transition the covered page is hidden and the boundary is gone, so the tap reaches the background.
  Advance(application);
  TestGenerateTap(application, 100.0f, 100.0f, 300u);
  DALI_TEST_EQUALS(pageAClicks, 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(backgroundClicks, 1u, TEST_LOCATION);
  DALI_TEST_CHECK(IsSensitive(pageA));
  END_TEST;
}

// The touch setting of the Navigator itself belongs to the application: a transition neither changes nor needs it. A value
// that is written before or during the transition is in force afterwards.
int UtcDaliNavigatorTransitionKeepsTouchPropagationP(void)
{
  UiTestApplication application;
  ConnectionTracker tracker;
  application.GetScene().SetGeometryHittestEnabled(true);
  InteractiveView background = InteractiveView::New();
  PlaceTopLeft(background);
  application.GetScene().Add(background);
  Navigator navigator = Navigator::New();
  PlaceTopLeft(navigator);
  application.GetScene().Add(navigator);
  unsigned clicks = 0u;
  background.ClickedSignal().Connect(&tracker, [&clicks](View, InputEvent)
  { ++clicks; });
  navigator.Push(View::New(), false);
  LayoutTopLeft(background);
  LayoutTopLeft(navigator);
  Advance(application);

  uint32_t time = 100u;
  for(bool before : {false, true})
  {
    for(bool meanwhile : {false, true})
    {
      navigator.SetTouchPropagationBlocked(before);
      navigator.Push(View::New(), true);
      LayoutTopLeft(navigator);
      RenderMidTransition(application);
      DALI_TEST_EQUALS(navigator.IsTouchPropagationBlocked(), before, TEST_LOCATION);
      navigator.SetTouchPropagationBlocked(meanwhile);
      clicks = 0u;
      TestGenerateTap(application, 100.0f, 100.0f, time += 1000u);
      DALI_TEST_EQUALS(clicks, 0u, TEST_LOCATION);

      Advance(application);
      DALI_TEST_EQUALS(navigator.IsTouchPropagationBlocked(), meanwhile, TEST_LOCATION);
      TestGenerateTap(application, 100.0f, 100.0f, time += 1000u);
      DALI_TEST_EQUALS(clicks, meanwhile ? 0u : 1u, TEST_LOCATION);
    }
  }
  END_TEST;
}

// A modal covered by a stacked PushModal takes no touch during the transition, so its scrim does not protect the
// page below it; that page takes no touch either, and the tap dismisses nothing.
int UtcDaliNavigatorTransitionBlocksTouchUnderModalsP(void)
{
  UiTestApplication application;
  ConnectionTracker tracker;
  application.GetScene().SetGeometryHittestEnabled(true);
  Navigator navigator = Navigator::New();
  PlaceTopLeft(navigator);
  application.GetScene().Add(navigator);
  InteractiveView pageA       = InteractiveView::New();
  unsigned        pageAClicks = 0u;
  pageA.ClickedSignal().Connect(&tracker, [&pageAClicks](View, InputEvent)
  { ++pageAClicks; });
  View content = View::New();
  content.SetLayoutParams(AbsoluteLayoutParams::New().SetBounds(LayoutRect(0.0f, 0.0f, 40.0f, 40.0f)));
  DialogContainer c1 = DialogContainer::New();
  c1.SetModalContent(content);
  DialogContainer c2 = DialogContainer::New();
  navigator.Push(pageA, false);
  navigator.PushModal(c1, false);
  LayoutTopLeft(navigator);
  Advance(application);

  navigator.PushModal(c2, true);
  LayoutTopLeft(navigator);
  RenderMidTransition(application);
  TestGenerateTap(application, 100.0f, 100.0f, 100u);
  DALI_TEST_EQUALS(pageAClicks, 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(navigator.GetModalStackCount(), 2u, TEST_LOCATION);
  DALI_TEST_CHECK(!IsSensitive(c1));
  DALI_TEST_CHECK(!IsSensitive(pageA));

  Advance(application);
  DALI_TEST_CHECK(IsSensitive(c1));
  DALI_TEST_CHECK(IsSensitive(c2));
  DALI_TEST_CHECK(IsSensitive(pageA));
  DALI_TEST_EQUALS(navigator.GetModalStackCount(), 2u, TEST_LOCATION);
  END_TEST;
}

// A Pop during an animated Pop finishes the running transition at once and starts the next one.
int UtcDaliNavigatorPopDuringPopP(void)
{
  UiTestApplication application;
  ConnectionTracker tracker;
  Navigator         navigator = Navigator::New();
  application.GetScene().Add(navigator);
  View pageA = View::New();
  View pageB = View::New();
  View pageC = View::New();
  navigator.Push(pageA, false);
  navigator.Push(pageB, false);
  navigator.Push(pageC, false);
  int finished = 0;
  navigator.TransitionFinishedSignal().Connect(&tracker, [&finished](Navigator)
  { ++finished; });

  navigator.Pop(true);
  RenderMidTransition(application);
  DALI_TEST_CHECK(pageC.GetParent() == navigator);
  navigator.Pop(true);
  DALI_TEST_CHECK(navigator.GetCurrentView() == pageA);
  DALI_TEST_CHECK(!pageC.GetParent());
  DALI_TEST_CHECK(pageB.GetParent() == navigator);
  DALI_TEST_EQUALS(finished, 1, TEST_LOCATION);
  DALI_TEST_CHECK(IsSensitive(pageC));
  DALI_TEST_CHECK(!IsSensitive(pageA));

  Advance(application);
  DALI_TEST_CHECK(!pageB.GetParent());
  DALI_TEST_EQUALS(navigator.GetNavigationStackCount(), 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(finished, 2, TEST_LOCATION);
  DALI_TEST_CHECK(IsSensitive(pageA));
  DALI_TEST_CHECK(IsSensitive(pageB));
  END_TEST;
}

// An operation that starts a transition first finishes a transition that a callback has just started, so that one is
// not left half-way: the view it showed has appeared and is rendered with its final opacity.
int UtcDaliNavigatorSettleFinishesCallbackTransitionP(void)
{
  UiTestApplication application;
  for(unsigned operation = 0u; operation < 4u; ++operation)
  {
    ConnectionTracker tracker;
    Navigator         navigator = Navigator::New();
    application.GetScene().Add(navigator);
    View pageA     = View::New();
    View pageB     = View::New();
    View lower     = View::New();
    View extra     = View::New();
    View started   = View::New();
    bool pageByOps = operation < 2u; // Push and Pop act on pages, so the callback starts a modal, and the reverse.
    navigator.Push(pageA, false);
    if(!pageByOps) navigator.PushModal(lower, false);
    bool     armed           = true;
    unsigned startedAppeared = 0u;
    navigator.PageDidAppearSignal().Connect(&tracker, [&](Navigator, View view, bool)
    {
      if(view == started) ++startedAppeared;
      if(armed && view == pageB)
      {
        armed = false;
        if(pageByOps) navigator.PushModal(started, true);
        else navigator.Push(started, true);
      }
    });
    navigator.Push(pageB, true);
    RenderMidTransition(application);

    if(operation == 0u) navigator.Push(extra, true);
    if(operation == 1u) navigator.Pop(true);
    if(operation == 2u) navigator.PushModal(extra, true);
    if(operation == 3u) navigator.PopModal(true);
    DALI_TEST_CHECK(!armed);
    // Its transition was finished, not only stopped.
    DALI_TEST_EQUALS(startedAppeared, 1u, TEST_LOCATION);
    DALI_TEST_CHECK(started.GetParent() == navigator);
    application.SendNotification();
    application.Render();
    // The rendered value. The event-side value is 1 with and without the finish, because stopping the animation
    // writes the not yet rendered value back.
    DALI_TEST_EQUALS(started.GetCurrentProperty<float>(Actor::Property::OPACITY), 1.0f, TEST_LOCATION);

    // The stacks after the outer operation: what the callback pushed is in place, and the operation acted after it.
    std::vector<View> pages{pageA, pageB, started};
    std::vector<View> modals;
    if(operation == 0u)
    {
      pages  = {pageA, pageB, extra};
      modals = {started};
    }
    if(operation == 1u)
    {
      pages  = {pageA};
      modals = {started};
    }
    if(operation == 2u) modals = {lower, extra};
    DALI_TEST_EQUALS(navigator.GetNavigationStackCount(), static_cast<uint32_t>(pages.size()), TEST_LOCATION);
    DALI_TEST_EQUALS(navigator.GetModalStackCount(), static_cast<uint32_t>(modals.size()), TEST_LOCATION);
    for(uint32_t index = 0u; index < pages.size(); ++index)
    {
      DALI_TEST_CHECK(navigator.GetNavigationStackItem(index) == pages[index]);
    }
    for(uint32_t index = 0u; index < modals.size(); ++index)
    {
      DALI_TEST_CHECK(navigator.GetModalStackItem(index) == modals[index]);
    }

    Advance(application);
    DALI_TEST_EQUALS(started.GetCurrentProperty<float>(Actor::Property::OPACITY), 1.0f, TEST_LOCATION);
    DALI_TEST_CHECK(IsSensitive(started));
    application.GetScene().Remove(navigator);
  }
  END_TEST;
}

// A callback that starts an animated navigation at every finish cannot keep an operation from returning. The operation
// finishes the running transition and 16 more that callbacks start; the callbacks of the last finish can start none,
// also after a callback of a transition specification has run in it.
int UtcDaliNavigatorSettleBoundP(void)
{
  UiTestApplication application;
  ConnectionTracker tracker;
  Navigator         navigator = Navigator::New();
  application.GetScene().Add(navigator);
  NavigationTransitionSpec spec = NavigationTransitionSpec::New();
  spec.SnapIncomingSignal().Connect(&tracker, [](View) {});
  navigator.SetTransitionSpec(spec);
  navigator.Push(View::New(), false);
  navigator.Push(View::New(), false);
  bool     armed    = false;
  unsigned finished = 0u;
  unsigned pushed   = 0u;
  navigator.TransitionFinishedSignal().Connect(&tracker, [&](Navigator)
  {
    if(!armed) return;
    ++finished;
    if(finished > 100u) return;
    const uint32_t before = navigator.GetNavigationStackCount();
    navigator.Push(View::New(), true);
    if(navigator.GetNavigationStackCount() > before) ++pushed;
  });
  navigator.Push(View::New(), true);
  RenderMidTransition(application);
  armed = true;

  // Back finishes the running transition and those of 16 pages that the slot pushes, and then pops the top page.
  DALI_TEST_CHECK(navigator.NavigateBack());
  armed = false;
  DALI_TEST_EQUALS(finished, 17u, TEST_LOCATION);
  DALI_TEST_EQUALS(pushed, 16u, TEST_LOCATION);
  DALI_TEST_EQUALS(navigator.GetNavigationStackCount(), 18u, TEST_LOCATION);

  // Navigation works again right away.
  View extra = View::New();
  navigator.Push(extra, false);
  DALI_TEST_EQUALS(navigator.GetNavigationStackCount(), 19u, TEST_LOCATION);
  DALI_TEST_CHECK(navigator.GetCurrentView() == extra);
  END_TEST;
}

// A screen that closes itself: a slot of the finished transition takes the Navigator out of the Window and drops the
// last handle, while Push() of that Navigator finishes the transition. Push() goes on with a Navigator that is still
// alive, and returns.
int UtcDaliNavigatorPushFromClosingScreenP(void)
{
  UiTestApplication application;
  ConnectionTracker tracker;
  Navigator         screen = Navigator::New();
  application.GetScene().Add(screen);
  View first  = View::New();
  View second = View::New();
  View third  = View::New();
  screen.Push(first, false);
  unsigned closed = 0u;
  screen.TransitionFinishedSignal().Connect(&tracker, [&](Navigator)
  {
    if(!screen) return;
    ++closed;
    screen.Unparent();
    screen.Reset();
  });
  screen.Push(second, true);
  RenderMidTransition(application);

  Navigator* handle = &screen;
  handle->Push(third, true);
  DALI_TEST_EQUALS(closed, 1u, TEST_LOCATION);
  DALI_TEST_CHECK(!screen);
  application.SendNotification();
  application.Render();
  END_TEST;
}

// The key filter looks at the View that gets the key. A page that handles the keys itself makes itself the key-input
// target when it appears, while the focus stays on a View outside the Navigator: during its transition it gets
// neither Return nor Down, Back is delivered, and after the transition it gets the keys.
int UtcDaliNavigatorTransitionKeysKeyInputTargetP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  application.GetScene().SetGeometryHittestEnabled(true);
  Navigator navigator = Navigator::New();
  PlaceTopLeft(navigator);
  application.GetScene().Add(navigator);
  auto       focus   = FocusManager::Get();
  TextButton outside = TextButton::New("Outside");
  application.GetScene().Add(outside);
  View pageA = AbsoluteLayout::New();
  View pageB = AbsoluteLayout::New();
  AddButton(pageA, 0.0f);
  TextButton b1    = AddButton(pageB, 0.0f);
  unsigned   keys  = 0u;
  unsigned   backs = 0u;
  unsigned   downs = 0u;
  pageB.KeyEventSignal().Connect(&tracker, [&](View, KeyEvent event)
  {
    if(event.GetState() != KeyEvent::DOWN) return false;
    ++keys;
    backs += event.GetKeyName() == "XF86Back";
    downs += event.GetKeyName() == "Down";
    return true;
  });
  navigator.PageWillAppearSignal().Connect(&tracker, [&](Navigator, View page, bool)
  {
    if(page == pageB) Dali::Ui::Extension::FocusManager::SetKeyInputTarget(pageB);
  });
  navigator.Push(pageA, false);
  LayoutTopLeft(navigator);
  Advance(application);
  DALI_TEST_CHECK(FocusByKey(outside));

  navigator.Push(pageB, true);
  LayoutTopLeft(navigator);
  RenderMidTransition(application);
  DALI_TEST_CHECK(Dali::Ui::Extension::FocusManager::IsKeyInputTarget(pageB));
  for(const char* name : {"Down", "Return", "Left", "Tab"})
  {
    PressKey(application, name);
  }
  DALI_TEST_EQUALS(keys, 0u, TEST_LOCATION);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() != b1);
  PressKey(application, "XF86Back");
  DALI_TEST_EQUALS(keys, 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(backs, 1u, TEST_LOCATION);

  Advance(application);
  PressKey(application, "Down");
  DALI_TEST_EQUALS(keys, 2u, TEST_LOCATION);
  DALI_TEST_EQUALS(downs, 1u, TEST_LOCATION);
  END_TEST;
}

// A page removed while a transition plays gets its input and focus settings back at once.
int UtcDaliNavigatorTransitionRemoveRestoresInputP(void)
{
  UiTestApplication application;
  Navigator         navigator = Navigator::New();
  application.GetScene().Add(navigator);
  View pageA = View::New();
  View pageB = View::New();
  navigator.Push(pageA, false);

  navigator.Push(pageB, true);
  RenderMidTransition(application);
  navigator.Remove(pageA);
  DALI_TEST_CHECK(!pageA.GetParent());
  DALI_TEST_CHECK(IsSensitive(pageA));
  DALI_TEST_CHECK(pageA.IsAllowDescendantFocusEnabled());
  DALI_TEST_CHECK(!IsSensitive(pageB));

  Advance(application);
  DALI_TEST_CHECK(IsSensitive(pageB));
  END_TEST;
}

// A page that still animates out of one Navigator and is pushed to another gets its settings back when it leaves the
// first, so the second saves and restores the real values.
int UtcDaliNavigatorPoppedPageMovesToOtherNavigatorP(void)
{
  UiTestApplication application;
  Navigator         first  = Navigator::New();
  Navigator         second = Navigator::New();
  application.GetScene().Add(first);
  application.GetScene().Add(second);
  View base  = View::New();
  View page  = View::New();
  View other = View::New();
  page.SetFocusable(true);
  first.Push(base, false);
  first.Push(page, false);
  second.Push(other, false);

  // Without a transition in the second Navigator: the values are back as soon as the page has left the first.
  View popped = first.Pop(true);
  DALI_TEST_CHECK(popped == page);
  DALI_TEST_CHECK(page.GetParent() == first);
  DALI_TEST_CHECK(!IsSensitive(page));
  DALI_TEST_CHECK(!page.IsAllowDescendantFocusEnabled());
  DALI_TEST_CHECK(!page.IsFocusable());
  second.Push(page, false);
  DALI_TEST_CHECK(page.GetParent() == second);
  DALI_TEST_CHECK(IsSensitive(page));
  DALI_TEST_CHECK(page.IsAllowDescendantFocusEnabled());
  DALI_TEST_CHECK(page.IsFocusable());
  Advance(application);
  DALI_TEST_CHECK(page.GetParent() == second);
  DALI_TEST_CHECK(IsSensitive(page));
  DALI_TEST_CHECK(IsSensitive(base));

  // With a transition in both: after both have finished, the page takes input in the second Navigator.
  View page2 = View::New();
  first.Push(page2, false);
  second.Push(first.Pop(true), true);
  DALI_TEST_CHECK(page2.GetParent() == second);
  DALI_TEST_CHECK(!IsSensitive(page2));
  Advance(application);
  DALI_TEST_CHECK(IsSensitive(page2));
  DALI_TEST_CHECK(page2.IsAllowDescendantFocusEnabled());
  DALI_TEST_CHECK(second.GetCurrentView() == page2);
  END_TEST;
}

// The writes that block and restore input run application callbacks; a navigation started there owns the input
// settings.
int UtcDaliNavigatorTransitionInputReentrantP(void)
{
  UiTestApplication application;
  ConnectionTracker tracker;
  Navigator         navigator = Navigator::New();
  application.GetScene().Add(navigator);
  View pageA = View::New();
  View pageB = View::New();
  View pageC = View::New();
  View pageD = View::New();
  View pageE = View::New();
  navigator.Push(pageA, false);

  // A Push started by a blocking write finishes the transition, which then does not play.
  bool blockArmed = true;
  pageA.PropertySetSignal().Connect(&tracker, [&](Dali::Handle, Dali::Property::Index index, const Dali::Property::Value& value)
  {
    if(blockArmed && index == Actor::Property::SENSITIVE && !value.Get<bool>())
    {
      blockArmed = false;
      navigator.Push(pageC, false);
    }
  });
  navigator.Push(pageB, true);
  DALI_TEST_CHECK(!blockArmed);
  DALI_TEST_CHECK(navigator.GetCurrentView() == pageC);
  DALI_TEST_CHECK(IsSensitive(pageA));
  DALI_TEST_CHECK(IsSensitive(pageB));
  DALI_TEST_CHECK(IsSensitive(pageC));

  // A Push started by a restoring write blocks every child again until its own transition finishes.
  bool restoreArmed = true;
  pageC.PropertySetSignal().Connect(&tracker, [&](Dali::Handle, Dali::Property::Index index, const Dali::Property::Value& value)
  {
    if(restoreArmed && index == Actor::Property::SENSITIVE && value.Get<bool>())
    {
      restoreArmed = false;
      navigator.Push(pageE, true);
    }
  });
  navigator.Push(pageD, true);
  DALI_TEST_CHECK(restoreArmed);
  Advance(application);
  DALI_TEST_CHECK(!restoreArmed);
  DALI_TEST_CHECK(navigator.GetCurrentView() == pageE);
  DALI_TEST_CHECK(!IsSensitive(pageA));
  DALI_TEST_CHECK(!IsSensitive(pageB));
  DALI_TEST_CHECK(!IsSensitive(pageC));
  DALI_TEST_CHECK(!IsSensitive(pageD));
  DALI_TEST_CHECK(!IsSensitive(pageE));

  Advance(application);
  DALI_TEST_CHECK(IsSensitive(pageA));
  DALI_TEST_CHECK(IsSensitive(pageB));
  DALI_TEST_CHECK(IsSensitive(pageC));
  DALI_TEST_CHECK(IsSensitive(pageD));
  DALI_TEST_CHECK(IsSensitive(pageE));
  END_TEST;
}

// A child that a callback takes out of the Navigator while it is being blocked keeps no blocked value.
int UtcDaliNavigatorTransitionBlockedChildLeavesP(void)
{
  UiTestApplication application;
  ConnectionTracker tracker;
  Navigator         navigator = Navigator::New();
  application.GetScene().Add(navigator);
  View pageA = View::New();
  View pageB = View::New();
  View pageC = View::New();
  pageA.SetFocusable(true);
  navigator.Push(pageC, false);
  navigator.Push(pageA, false);

  // The covered page leaves when its first focus setting is turned off, a plain child when its first input setting is.
  bool focusArmed = true;
  pageA.PropertySetSignal().Connect(&tracker, [&](Dali::Handle, Dali::Property::Index index, const Dali::Property::Value& value)
  {
    if(focusArmed && index == Actor::Property::ALLOW_DESCENDANT_FOCUS && !value.Get<bool>())
    {
      focusArmed = false;
      pageA.Unparent();
    }
  });
  bool inputArmed = true;
  pageC.PropertySetSignal().Connect(&tracker, [&](Dali::Handle, Dali::Property::Index index, const Dali::Property::Value& value)
  {
    if(inputArmed && index == Actor::Property::SENSITIVE && !value.Get<bool>())
    {
      inputArmed = false;
      pageC.Unparent();
    }
  });
  navigator.Push(pageB, true);
  DALI_TEST_CHECK(!pageA.GetParent());
  DALI_TEST_CHECK(!pageC.GetParent());
  DALI_TEST_CHECK(pageA.IsFocusable());
  DALI_TEST_CHECK(pageA.IsAllowDescendantFocusEnabled());
  DALI_TEST_CHECK(IsSensitive(pageC));

  Advance(application);
  DALI_TEST_CHECK(!pageA.GetParent());
  DALI_TEST_CHECK(!pageC.GetParent());
  DALI_TEST_CHECK(pageA.IsFocusable());
  DALI_TEST_CHECK(pageA.IsAllowDescendantFocusEnabled());
  DALI_TEST_CHECK(IsSensitive(pageC));
  DALI_TEST_CHECK(IsSensitive(pageB));
  END_TEST;
}

// While an animated transition plays, the keys that move focus do nothing: the focus and its indication stay where
// the operation put them. They work again when the transition has finished.
int UtcDaliNavigatorTransitionDropsFocusKeysP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  application.GetScene().SetGeometryHittestEnabled(true);
  Navigator navigator = Navigator::New();
  PlaceTopLeft(navigator);
  application.GetScene().Add(navigator);
  auto       focus = FocusManager::Get();
  View       pageA = AbsoluteLayout::New();
  View       pageB = AbsoluteLayout::New();
  TextButton a1    = AddButton(pageA, 0.0f);
  TextButton a2    = AddButton(pageA, 60.0f);
  TextButton b1    = AddButton(pageB, 0.0f);
  TextButton b2    = AddButton(pageB, 60.0f);
  navigator.Push(pageA, false);
  LayoutTopLeft(navigator);
  Advance(application);
  DALI_TEST_CHECK(FocusByKey(a2));

  navigator.Push(pageB, true);
  LayoutTopLeft(navigator);
  RenderMidTransition(application);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
  for(const char* name : {"Down", "Up", "Left", "Right", "Tab", "Next", "Prior", "Page_Down", "Page_Up", "End", "Home"})
  {
    PressKey(application, name);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
  }
  // The keypad keys are known by their logical key, and Shift+Tab by its modifier.
  for(const char* logical : {"KP_Down", "KP_Up", "KP_Left", "KP_Right", "KP_Next", "KP_Prior"})
  {
    auto key       = MakeKey(logical, Dali::Integration::KeyEvent::DOWN);
    key.logicalKey = logical;
    application.ProcessEvent(key);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
  }
  auto shiftTab        = MakeKey("Tab", Dali::Integration::KeyEvent::DOWN);
  shiftTab.keyModifier = Dali::KeyEvent::SHIFT;
  application.ProcessEvent(shiftTab);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
  // Space would indicate the focus, and so would the key without a name that FocusManager knows.
  Dali::Ui::Extension::View::SetState(GetImpl(b1), ViewState::FOCUS_INDICATED, false);
  for(const char* name : {"space", ""})
  {
    PressKey(application, name);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
    DALI_TEST_CHECK(!IsIndicated(b1));
  }

  Advance(application);
  PressKey(application, "Down");
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b2);
  DALI_TEST_CHECK(IsIndicated(b2));

  // The same while a Pop plays.
  navigator.Pop(true);
  LayoutTopLeft(navigator);
  RenderMidTransition(application);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a2);
  PressKey(application, "Up");
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a2);
  Advance(application);
  PressKey(application, "Up");
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);
  END_TEST;
}

// The keys with which a list moves the focus and scrolls do not reach it while the transition plays that shows it.
int UtcDaliNavigatorTransitionDropsScrollKeysP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  application.GetScene().SetGeometryHittestEnabled(true);
  Navigator navigator = Navigator::New();
  PlaceTopLeft(navigator);
  application.GetScene().Add(navigator);
  auto       focus = FocusManager::Get();
  View       pageA = AbsoluteLayout::New();
  TextButton a1    = AddButton(pageA, 0.0f);
  ScrollView list  = ScrollView::New();
  list.SetKeyScrollEnabled(true);
  View content = AbsoluteLayout::New();
  content.SetRequestedWidth(200.0f);
  content.SetRequestedHeight(1000.0f);
  TextButton first = AddButton(content, 0.0f);
  TextButton last  = AddButton(content, 900.0f);
  list.SetContent(content);
  unsigned keys = 0u;
  list.KeyEventSignal().Connect(&tracker, [&keys](View, KeyEvent)
  {
    ++keys;
    return false;
  });
  navigator.Push(pageA, false);
  LayoutTopLeft(navigator);
  Advance(application);
  DALI_TEST_CHECK(FocusByKey(a1));

  navigator.Push(list, true);
  LayoutTopLeft(navigator);
  RenderMidTransition(application);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == first);
  for(const char* name : {"End", "Home", "Page_Down", "Next", "Page_Up", "Prior", "Down"})
  {
    PressKey(application, name);
    DALI_TEST_EQUALS(keys, 0u, TEST_LOCATION);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == first);
  }
  Advance(application);
  DALI_TEST_EQUALS(list.GetScrollPosition().y, 0.0f, TEST_LOCATION);

  PressKey(application, "End");
  DALI_TEST_CHECK(keys > 0u);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == last);
  END_TEST;
}

// While an animated transition plays, the keys that press a View click nothing, press nothing and do not reach the
// Window either. A press during the transition whose release comes after it clicks nothing.
int UtcDaliNavigatorTransitionDropsExecutionKeyP(void)
{
  UiConfig config = Components::UiConfig::New();
  config.SetExecutionKeyPredicate(&IsExecutionKeyOfTest);
  UiTestApplication application(config);
  ConnectionTracker tracker;
  application.GetScene().SetGeometryHittestEnabled(true);
  Navigator navigator = Navigator::New();
  PlaceTopLeft(navigator);
  application.GetScene().Add(navigator);
  auto       focus      = FocusManager::Get();
  View       pageA      = AbsoluteLayout::New();
  View       pageB      = AbsoluteLayout::New();
  TextButton a1         = AddButton(pageA, 0.0f);
  TextButton b1         = AddButton(pageB, 0.0f);
  unsigned   b1Clicks   = 0u;
  unsigned   windowKeys = 0u;
  b1.ClickedSignal().Connect(&tracker, [&b1Clicks](View, InputEvent)
  { ++b1Clicks; });
  application.GetWindow().KeyEventSignal().Connect(&tracker, [&windowKeys](Window, KeyEvent)
  { ++windowKeys; });
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusByKey(a1));

  navigator.Push(pageB, true);
  RenderMidTransition(application);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
  // Return, a key that the application's execution-key predicate names, and the keypad Enter by its logical key.
  for(const char* name : {"Return", "XF86Select", "KP_Enter"})
  {
    auto key = MakeKey(name, Dali::Integration::KeyEvent::DOWN);
    if(std::string(name) == "KP_Enter") key.logicalKey = name;
    application.ProcessEvent(key);
    DALI_TEST_CHECK(!IsPressed(b1));
    key.state = Dali::Integration::KeyEvent::UP;
    application.ProcessEvent(key);
  }
  DALI_TEST_EQUALS(b1Clicks, 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(windowKeys, 0u, TEST_LOCATION);

  application.ProcessEvent(MakeKey("Return", Dali::Integration::KeyEvent::DOWN));
  Advance(application);
  application.ProcessEvent(MakeKey("Return", Dali::Integration::KeyEvent::UP));
  DALI_TEST_EQUALS(b1Clicks, 0u, TEST_LOCATION);
  DALI_TEST_CHECK(!IsPressed(b1));

  // After the transition the keys press the focused View again.
  PressKey(application, "Return");
  DALI_TEST_EQUALS(b1Clicks, 1u, TEST_LOCATION);
  PressKey(application, "XF86Select");
  DALI_TEST_EQUALS(b1Clicks, 2u, TEST_LOCATION);
  END_TEST;
}

// In a text field, the keys that type or erase text do nothing while a transition plays. With another View focused
// such keys are not for that View, so a digit reaches the page, the Navigator and the Window as at any other time.
int UtcDaliNavigatorTransitionDropsTextP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  application.GetScene().SetGeometryHittestEnabled(true);
  Navigator navigator = Navigator::New();
  PlaceTopLeft(navigator);
  application.GetScene().Add(navigator);
  auto       focus = FocusManager::Get();
  View       pageA = AbsoluteLayout::New();
  View       pageB = AbsoluteLayout::New();
  View       pageC = AbsoluteLayout::New();
  TextButton a1    = AddButton(pageA, 0.0f);
  InputField field = InputField::New();
  field.SetLayoutParams(AbsoluteLayoutParams::New().SetBounds(LayoutRect(0.0f, 0.0f, 150.0f, 40.0f)));
  field.SetText("ab");
  pageB.Add(field);
  TextButton c1            = AddButton(pageC, 0.0f);
  unsigned   pageKeys      = 0u;
  unsigned   navigatorKeys = 0u;
  unsigned   windowKeys    = 0u;
  pageC.KeyEventSignal().Connect(&tracker, [&pageKeys](View, KeyEvent event)
  {
    pageKeys += event.GetState() == KeyEvent::DOWN;
    return false;
  });
  navigator.KeyEventSignal().Connect(&tracker, [&navigatorKeys](View, KeyEvent event)
  {
    navigatorKeys += event.GetState() == KeyEvent::DOWN;
    return false;
  });
  application.GetWindow().KeyEventSignal().Connect(&tracker, [&windowKeys](Window, KeyEvent event)
  { windowKeys += event.GetState() == KeyEvent::DOWN; });
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusByKey(a1));

  navigator.Push(pageB, true);
  LayoutTopLeft(navigator);
  RenderMidTransition(application);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == field);
  PressKey(application, "x", "x");
  DALI_TEST_EQUALS(std::string(field.GetText().CStr()), std::string("ab"), TEST_LOCATION);
  for(auto state : {Dali::Integration::KeyEvent::DOWN, Dali::Integration::KeyEvent::UP})
  {
    auto erase    = MakeKey("BackSpace", state, "\b");
    erase.keyCode = Dali::DALI_KEY_BACKSPACE;
    application.ProcessEvent(erase);
  }
  DALI_TEST_EQUALS(std::string(field.GetText().CStr()), std::string("ab"), TEST_LOCATION);
  DALI_TEST_EQUALS(windowKeys, 0u, TEST_LOCATION);

  // After the transition the field takes the text.
  Advance(application);
  PressKey(application, "y", "y");
  DALI_TEST_CHECK(std::string(field.GetText().CStr()) != "ab");

  navigator.Push(pageC, true);
  RenderMidTransition(application);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == c1);
  windowKeys = 0u;
  PressKey(application, "5", "5");
  DALI_TEST_EQUALS(pageKeys, 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(navigatorKeys, 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(windowKeys, 1u, TEST_LOCATION);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == c1);
  END_TEST;
}

// Back and the other keys that Navigator does not drop are delivered during a transition as at any other time: to
// the focused View, its ancestors and then the Window. A handler on that way can consume Back and navigate.
int UtcDaliNavigatorTransitionBackReachesViewsP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  application.GetScene().SetGeometryHittestEnabled(true);
  View outer = AbsoluteLayout::New();
  application.GetScene().Add(outer);
  Navigator navigator = Navigator::New();
  outer.Add(navigator);
  auto        focus = FocusManager::Get();
  View        pageA = AbsoluteLayout::New();
  View        pageB = AbsoluteLayout::New();
  TextButton  a1    = AddButton(pageA, 0.0f);
  TextButton  b1    = AddButton(pageB, 0.0f);
  std::string order;
  bool        popOnBack = false;
  auto        note      = [&order](const char* who)
  {
    return [&order, who](View, KeyEvent event)
    {
      if(event.GetState() == KeyEvent::DOWN) order += who;
      return false;
    };
  };
  b1.KeyEventSignal().Connect(&tracker, note("b"));
  pageB.KeyEventSignal().Connect(&tracker, [&](View, KeyEvent event)
  {
    if(event.GetState() != KeyEvent::DOWN) return false;
    order += "p";
    if(!popOnBack || event.GetKeyName() != "XF86Back") return false;
    navigator.Pop(true);
    return true;
  });
  navigator.KeyEventSignal().Connect(&tracker, note("n"));
  outer.KeyEventSignal().Connect(&tracker, note("o"));
  application.GetWindow().KeyEventSignal().Connect(&tracker, [&order](Window, KeyEvent event)
  {
    if(event.GetState() == KeyEvent::DOWN) order += "w";
  });
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusByKey(a1));

  navigator.Push(pageB, true);
  RenderMidTransition(application);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
  // Back, Escape, an application key and a modifier key.
  for(const char* name : {"XF86Back", "Escape", "XF86Menu", "Shift_L"})
  {
    order.clear();
    PressKey(application, name);
    DALI_TEST_EQUALS(order, std::string("bpnow"), TEST_LOCATION);
  }

  // The page consumes Back and pops itself: the key stops there, and the focus is back in the first page.
  popOnBack = true;
  order.clear();
  PressKey(application, "XF86Back");
  DALI_TEST_EQUALS(order, std::string("bp"), TEST_LOCATION);
  DALI_TEST_CHECK(navigator.GetCurrentView() == pageA);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);
  Advance(application);
  DALI_TEST_CHECK(!pageB.GetParent());
  END_TEST;
}

// With no View focused, the keys that would start focus are dropped too: no highlight appears during the transition
// or because of it. Back still reaches the Window.
int UtcDaliNavigatorTransitionKeysWithoutFocusP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  application.GetScene().SetGeometryHittestEnabled(true);
  Navigator navigator = Navigator::New();
  PlaceTopLeft(navigator);
  application.GetScene().Add(navigator);
  auto     focus = FocusManager::Get();
  View     pageA = AbsoluteLayout::New();
  View     pageB = AbsoluteLayout::New();
  unsigned backs = 0u;
  AddButton(pageA, 0.0f);
  AddButton(pageB, 0.0f);
  application.GetWindow().KeyEventSignal().Connect(&tracker, [&backs](Window, KeyEvent event)
  { backs += event.GetState() == KeyEvent::DOWN && event.GetKeyName() == "XF86Back"; });
  navigator.Push(pageA, false);
  LayoutTopLeft(navigator);
  Advance(application);

  navigator.Push(pageB, true);
  LayoutTopLeft(navigator);
  RenderMidTransition(application);
  for(const char* name : {"Down", "Tab", "space", "Return"})
  {
    PressKey(application, name);
    DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  }
  PressKey(application, "XF86Back");
  DALI_TEST_EQUALS(backs, 1u, TEST_LOCATION);

  Advance(application);
  DALI_TEST_CHECK(!focus.GetCurrentFocusView());
  // The first direction key afterwards starts focus in the page that is shown.
  PressKey(application, "Down");
  View focused = focus.GetCurrentFocusView();
  DALI_TEST_CHECK(focused && focused.GetParent() == pageB);
  END_TEST;
}

// Each Navigator filters for its own transition: while an inner Navigator plays one, keys do nothing with the focus
// inside it, and work as usual with the focus in the page around it.
int UtcDaliNavigatorTransitionKeysNestedP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  application.GetScene().SetGeometryHittestEnabled(true);
  Navigator outer = Navigator::New();
  PlaceTopLeft(outer);
  application.GetScene().Add(outer);
  auto      focus   = FocusManager::Get();
  View      tabPage = AbsoluteLayout::New();
  Navigator inner   = Navigator::New();
  inner.SetLayoutParams(AbsoluteLayoutParams::New().SetBounds(LayoutRect(0.0f, 0.0f, 200.0f, 120.0f)));
  tabPage.Add(inner);
  TextButton t1 = AddButton(tabPage, 140.0f);
  TextButton t2 = AddButton(tabPage, 140.0f);
  t2.SetLayoutParams(AbsoluteLayoutParams::New().SetBounds(LayoutRect(100.0f, 140.0f, 60.0f, 40.0f)));
  View       q1       = AbsoluteLayout::New();
  View       q2       = AbsoluteLayout::New();
  TextButton q1a      = AddButton(q1, 0.0f);
  TextButton q2a      = AddButton(q2, 0.0f);
  TextButton q2b      = AddButton(q2, 60.0f);
  unsigned   t2Clicks = 0u;
  t2.ClickedSignal().Connect(&tracker, [&t2Clicks](View, InputEvent)
  { ++t2Clicks; });
  inner.Push(q1, false);
  outer.Push(tabPage, false);
  LayoutTopLeft(outer);
  Advance(application);
  DALI_TEST_CHECK(FocusByKey(q1a));

  inner.Push(q2, true);
  LayoutTopLeft(outer);
  RenderMidTransition(application);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == q2a);
  PressKey(application, "Down");
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == q2a);
  Advance(application);
  PressKey(application, "Down");
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == q2b);

  DALI_TEST_CHECK(FocusByKey(t1));
  inner.Pop(true);
  LayoutTopLeft(outer);
  RenderMidTransition(application);
  PressKey(application, "Right");
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == t2);
  PressKey(application, "Return");
  DALI_TEST_EQUALS(t2Clicks, 1u, TEST_LOCATION);
  Advance(application);
  END_TEST;
}

// A key that went down before the transition started is released normally: its repeats are dropped, its release is
// delivered, so the View that it pressed does not stay pressed.
int UtcDaliNavigatorTransitionKeyHeldAcrossStartP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  application.GetScene().SetGeometryHittestEnabled(true);
  Navigator navigator = Navigator::New();
  PlaceTopLeft(navigator);
  application.GetScene().Add(navigator);
  auto       focus = FocusManager::Get();
  View       pageA = AbsoluteLayout::New();
  View       pageB = AbsoluteLayout::New();
  View       modal = AbsoluteLayout::New();
  TextButton m1    = AddButton(modal, 0.0f);
  navigator.Push(pageA, false);
  navigator.PushModal(modal, false);
  DALI_TEST_CHECK(FocusByKey(m1));

  // A page pushed below the modal View starts a transition and leaves the focus where it is.
  application.ProcessEvent(MakeKey("Return", Dali::Integration::KeyEvent::DOWN));
  DALI_TEST_CHECK(IsPressed(m1));
  navigator.Push(pageB, true);
  RenderMidTransition(application);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == m1);
  DALI_TEST_CHECK(IsPressed(m1));
  auto repeat     = MakeKey("Return", Dali::Integration::KeyEvent::DOWN);
  repeat.isRepeat = true;
  application.ProcessEvent(repeat);
  application.ProcessEvent(MakeKey("Return", Dali::Integration::KeyEvent::UP));
  DALI_TEST_CHECK(!IsPressed(m1));

  // A press that this transition drops is forgotten at its end: in the next transition the release of a later press of
  // the same key is delivered.
  application.ProcessEvent(MakeKey("Return", Dali::Integration::KeyEvent::DOWN));
  DALI_TEST_CHECK(!IsPressed(m1));
  Advance(application);
  application.ProcessEvent(MakeKey("Return", Dali::Integration::KeyEvent::UP));
  application.ProcessEvent(MakeKey("Return", Dali::Integration::KeyEvent::DOWN));
  DALI_TEST_CHECK(IsPressed(m1));
  navigator.Pop(true);
  RenderMidTransition(application);
  application.ProcessEvent(MakeKey("Return", Dali::Integration::KeyEvent::UP));
  DALI_TEST_CHECK(!IsPressed(m1));
  Advance(application);
  END_TEST;
}

// A key that stays down while the focus goes on to the next view presses nothing there: a View that was opened by a press
// is not operated by that same press.
int UtcDaliNavigatorHeldKeyPressesNothingInNextViewP(void)
{
  UiConfig config = Components::UiConfig::New();
  config.SetKeyClickPolicy(KeyClickPolicy::ON_PRESS);
  UiTestApplication application(config);
  ConnectionTracker tracker;
  application.GetScene().SetGeometryHittestEnabled(true);
  Navigator navigator = Navigator::New();
  PlaceTopLeft(navigator);
  application.GetScene().Add(navigator);
  auto focus = FocusManager::Get();
  for(bool animated : {false, true})
  {
    View       page         = AbsoluteLayout::New();
    TextButton remove       = AddButton(page, 0.0f);
    auto       dialog       = Dialog::New();
    View       body         = AbsoluteLayout::New();
    TextButton confirm      = AddButton(body, 0.0f);
    unsigned   confirmed    = 0u;
    DialogPostOptions options;
    options.SetAnimated(animated);
    dialog.SetBodyView(body);
    remove.ClickedSignal().Connect(&tracker, [&](View, InputEvent)
    { dialog.Post(navigator, options); });
    confirm.ClickedSignal().Connect(&tracker, [&confirmed](View, InputEvent)
    { ++confirmed; });
    navigator.Push(page, false);
    DALI_TEST_CHECK(FocusByKey(remove));

    auto held = MakeKey("Return", Dali::Integration::KeyEvent::DOWN);
    application.ProcessEvent(held);
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == confirm);
    held.isRepeat = true;
    application.ProcessEvent(held);
    Advance(application);
    application.ProcessEvent(held);
    DALI_TEST_CHECK(!IsPressed(confirm));
    application.ProcessEvent(MakeKey("Return", Dali::Integration::KeyEvent::UP));
    DALI_TEST_EQUALS(confirmed, 0u, TEST_LOCATION);
    DALI_TEST_CHECK(dialog.IsPosted());

    PressKey(application, "Return");
    DALI_TEST_EQUALS(confirmed, 1u, TEST_LOCATION);
    navigator.Clear();
    tracker.DisconnectAll();
  }
  END_TEST;
}

// The key filter follows the Navigator: a transition that started off the scene filters as soon as the Navigator is
// shown in a Window, and a Navigator that leaves the scene, is hidden, cleared or destroyed in the middle of a
// transition filters nothing any more.
int UtcDaliNavigatorTransitionKeyFilterFollowsSceneP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  application.GetScene().SetGeometryHittestEnabled(true);
  auto focus = FocusManager::Get();
  // A focusable View next to the Navigators, which a direction key finds when nothing is focused.
  TextButton outside = TextButton::New("Outside");
  PlaceTopLeft(outside);
  application.GetScene().Add(outside);
  LayoutTopLeft(outside);

  {
    Navigator navigator = Navigator::New();
    PlaceTopLeft(navigator);
    View       pageA = AbsoluteLayout::New();
    View       pageB = AbsoluteLayout::New();
    TextButton b1    = AddButton(pageB, 0.0f);
    TextButton b2    = AddButton(pageB, 60.0f);
    navigator.Push(pageA, false);
    navigator.Push(pageB, true);
    application.GetScene().Add(navigator);
    LayoutTopLeft(navigator);
    RenderMidTransition(application);
    DALI_TEST_CHECK(focus.SetCurrentFocusView(b1));
    PressKey(application, "Down");
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
    Advance(application);
    PressKey(application, "Down");
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == b2);
    application.GetScene().Remove(navigator);
  }

  for(int mode = 0; mode < 4; ++mode)
  {
    Navigator navigator = Navigator::New();
    PlaceTopLeft(navigator);
    application.GetScene().Add(navigator);
    navigator.Push(AbsoluteLayout::New(), false);
    navigator.Push(AbsoluteLayout::New(), true);
    RenderMidTransition(application);
    focus.ClearFocus();
    PressKey(application, "Down");
    DALI_TEST_CHECK(!focus.GetCurrentFocusView());

    if(mode == 0) navigator.Unparent();
    if(mode == 1) navigator.SetProperty(Actor::Property::VISIBLE, false);
    if(mode == 2) navigator.Clear();
    if(mode == 3)
    {
      navigator.Unparent();
      navigator.Reset();
    }
    PressKey(application, "Down");
    DALI_TEST_CHECK(focus.GetCurrentFocusView() == outside);
    if(navigator) navigator.Unparent();
    Advance(application);
  }
  END_TEST;
}

// A key that another slot of the Scene's intercept signal consumes stays consumed, whether that slot was connected
// before Navigator's slot or after it: Navigator lets Back and Escape pass, which does not undo that.
int UtcDaliNavigatorTransitionKeyFilterKeepsOtherConsumersP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  application.GetScene().SetGeometryHittestEnabled(true);
  application.GetScene().InterceptKeyEventSignal().Connect(&tracker, [](Dali::KeyEvent event)
  { return event.GetKeyName() == "XF86Back"; });
  Navigator navigator = Navigator::New();
  application.GetScene().Add(navigator);
  View       pageA      = AbsoluteLayout::New();
  View       pageB      = AbsoluteLayout::New();
  TextButton a1         = AddButton(pageA, 0.0f);
  TextButton b1         = AddButton(pageB, 0.0f);
  unsigned   viewKeys   = 0u;
  unsigned   windowKeys = 0u;
  for(View view : {View(b1), pageB, View(navigator)})
  {
    view.KeyEventSignal().Connect(&tracker, [&viewKeys](View, KeyEvent)
    {
      ++viewKeys;
      return false;
    });
  }
  application.GetWindow().KeyEventSignal().Connect(&tracker, [&windowKeys](Window, KeyEvent)
  { ++windowKeys; });
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusByKey(a1));

  navigator.Push(pageB, true);
  RenderMidTransition(application);
  DALI_TEST_CHECK(FocusManager::Get().GetCurrentFocusView() == b1);
  application.GetScene().InterceptKeyEventSignal().Connect(&tracker, [](Dali::KeyEvent event)
  { return event.GetKeyName() == "Escape"; });
  PressKey(application, "XF86Back");
  PressKey(application, "Escape");
  DALI_TEST_EQUALS(viewKeys, 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(windowKeys, 0u, TEST_LOCATION);
  // A key that no slot consumes reaches the Window.
  PressKey(application, "XF86Menu");
  DALI_TEST_EQUALS(windowKeys, 2u, TEST_LOCATION);
  Advance(application);
  END_TEST;
}

// Without geometry hit-testing the last slot of the Scene's intercept signal decides alone, so Navigator connects no
// filter: keys work during a transition, and the result of a slot that was connected before is not changed.
int UtcDaliNavigatorTransitionKeyFilterNeedsGeometryHitTestP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  application.GetScene().SetGeometryHittestEnabled(false);
  application.GetScene().InterceptKeyEventSignal().Connect(&tracker, [](Dali::KeyEvent event)
  { return event.GetKeyName() == "XF86Back"; });
  Navigator navigator = Navigator::New();
  PlaceTopLeft(navigator);
  application.GetScene().Add(navigator);
  auto       focus      = FocusManager::Get();
  View       pageA      = AbsoluteLayout::New();
  View       pageB      = AbsoluteLayout::New();
  TextButton a1         = AddButton(pageA, 0.0f);
  TextButton b1         = AddButton(pageB, 0.0f);
  TextButton b2         = AddButton(pageB, 60.0f);
  unsigned   windowKeys = 0u;
  application.GetWindow().KeyEventSignal().Connect(&tracker, [&windowKeys](Window, KeyEvent)
  { ++windowKeys; });
  navigator.Push(pageA, false);
  LayoutTopLeft(navigator);
  Advance(application);
  DALI_TEST_CHECK(FocusByKey(a1));

  navigator.Push(pageB, true);
  LayoutTopLeft(navigator);
  RenderMidTransition(application);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
  PressKey(application, "XF86Back");
  DALI_TEST_EQUALS(windowKeys, 0u, TEST_LOCATION);
  PressKey(application, "Down");
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b2);
  Advance(application);

  // The same without any other slot.
  tracker.DisconnectAll();
  navigator.Pop(true);
  LayoutTopLeft(navigator);
  RenderMidTransition(application);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == a1);
  Dali::Ui::Extension::View::SetState(GetImpl(a1), ViewState::FOCUS_INDICATED, false);
  PressKey(application, "Down");
  DALI_TEST_CHECK(IsIndicated(a1));
  Advance(application);
  END_TEST;
}

// Navigator does not use DISPATCH_KEY_EVENTS: it never writes the property, and a page that has it false gets no key
// and passes none on, during a transition and after it.
int UtcDaliNavigatorKeepsDispatchKeyEventsP(void)
{
  UiTestApplication application(Components::UiConfig::New());
  ConnectionTracker tracker;
  application.GetScene().SetGeometryHittestEnabled(true);
  Navigator navigator = Navigator::New();
  application.GetScene().Add(navigator);
  auto       focus = FocusManager::Get();
  View       pageA = AbsoluteLayout::New();
  View       pageB = AbsoluteLayout::New();
  View       pageC = AbsoluteLayout::New();
  TextButton a1    = AddButton(pageA, 0.0f);
  TextButton b1    = AddButton(pageB, 0.0f);
  TextButton c1    = AddButton(pageC, 0.0f);
  unsigned   keys  = 0u;
  for(View view : {View(b1), pageB, View(c1), pageC, View(navigator)})
  {
    view.KeyEventSignal().Connect(&tracker, [&keys](View, KeyEvent)
    {
      ++keys;
      return false;
    });
  }
  application.GetWindow().KeyEventSignal().Connect(&tracker, [&keys](Window, KeyEvent)
  { ++keys; });
  unsigned writes = 0u;
  for(View page : {pageA, pageB, pageC})
  {
    page.PropertySetSignal().Connect(&tracker, [&writes](Handle, Property::Index index, const Property::Value&)
    { writes += index == View::Property::DISPATCH_KEY_EVENTS; });
  }
  navigator.Push(pageA, false);
  DALI_TEST_CHECK(FocusByKey(a1));

  // A value that the application writes while the transition plays is the value afterwards.
  navigator.Push(pageB, true);
  RenderMidTransition(application);
  DALI_TEST_CHECK(DispatchesKeys(pageA));
  DALI_TEST_CHECK(DispatchesKeys(pageB));
  pageB.SetProperty(View::Property::DISPATCH_KEY_EVENTS, false);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == b1);
  PressKey(application, "XF86Menu");
  DALI_TEST_EQUALS(keys, 0u, TEST_LOCATION);
  Advance(application);
  DALI_TEST_CHECK(!DispatchesKeys(pageB));
  DALI_TEST_CHECK(DispatchesKeys(pageA));
  PressKey(application, "XF86Menu");
  DALI_TEST_EQUALS(keys, 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(writes, 1u, TEST_LOCATION);

  // A page that dispatches keys gets them during its transition.
  navigator.Push(pageC, true);
  RenderMidTransition(application);
  DALI_TEST_CHECK(focus.GetCurrentFocusView() == c1);
  PressKey(application, "XF86Menu");
  DALI_TEST_EQUALS(keys, 8u, TEST_LOCATION);
  Advance(application);
  DALI_TEST_EQUALS(writes, 1u, TEST_LOCATION);
  END_TEST;
}

// A value that the application writes to SENSITIVE while a transition holds it is the value afterwards, whether it is
// written with SetProperty() or with SetSensitive().
int UtcDaliNavigatorKeepsApplicationSensitiveP(void)
{
  UiTestApplication application;
  Navigator         navigator = Navigator::New();
  application.GetScene().Add(navigator);
  View pageA = View::New();
  View pageB = View::New();
  View pageC = View::New();
  navigator.Push(pageA, false);
  navigator.Push(pageB, false);

  navigator.Push(pageC, true);
  RenderMidTransition(application);
  DALI_TEST_CHECK(!IsSensitive(pageA));
  pageC.SetProperty(Actor::Property::SENSITIVE, false);
  pageB.SetSensitive(false);
  // A write of true is the application's value as well, and it is in effect at once.
  pageA.SetSensitive(true);
  DALI_TEST_CHECK(IsSensitive(pageA));
  Advance(application);
  DALI_TEST_CHECK(IsSensitive(pageA));
  DALI_TEST_CHECK(!IsSensitive(pageB));
  DALI_TEST_CHECK(!IsSensitive(pageC));

  // The next transition holds the property again and gives the application's value back.
  navigator.Pop(true);
  RenderMidTransition(application);
  Advance(application);
  DALI_TEST_CHECK(IsSensitive(pageA));
  DALI_TEST_CHECK(!IsSensitive(pageB));
  END_TEST;
}

// A write that a callback of Navigator's own write makes to another object, or to another property, is the application's:
// its value stays.
int UtcDaliNavigatorWriteCallbackWriteIsApplicationsP(void)
{
  UiTestApplication application;
  ConnectionTracker tracker;
  Navigator         navigator = Navigator::New();
  application.GetScene().Add(navigator);
  View pageA = View::New();
  View pageB = View::New();
  View pageC = View::New();
  navigator.Push(pageA, false);
  navigator.Push(pageB, false);

  // Page A is blocked first. When page B is blocked, the application turns page A off for good.
  pageB.PropertySetSignal().Connect(&tracker, [&](Dali::Handle, Dali::Property::Index index, const Dali::Property::Value& value)
  {
    if(index == Actor::Property::SENSITIVE && !value.Get<bool>()) pageA.SetProperty(Actor::Property::SENSITIVE, false);
  });
  navigator.Push(pageC, true);
  RenderMidTransition(application);
  Advance(application);
  DALI_TEST_CHECK(!IsSensitive(pageA));
  DALI_TEST_CHECK(IsSensitive(pageB));
  DALI_TEST_CHECK(IsSensitive(pageC));

  // So is a write to another property of the same page, which Navigator holds as well while the page is covered.
  View eager = EagerPageImpl::New();
  navigator.Push(eager, false);
  DALI_TEST_CHECK(!eager.IsFocusable());
  navigator.Push(View::New(), true);
  RenderMidTransition(application);
  Advance(application);
  navigator.Pop(false);
  DALI_TEST_CHECK(navigator.GetCurrentView() == eager);
  DALI_TEST_CHECK(eager.IsFocusable());
  END_TEST;
}

// A child that a callback moves out of the Navigator while the children are being blocked is not blocked.
int UtcDaliNavigatorTransitionChildRemovedByWriteP(void)
{
  UiTestApplication application;
  ConnectionTracker tracker;
  Navigator         navigator = Navigator::New();
  application.GetScene().Add(navigator);
  View other = View::New();
  application.GetScene().Add(other);
  View pageA = View::New();
  View pageB = View::New();
  View pageC = View::New();
  View pageD = View::New();
  navigator.Push(pageA, false);
  navigator.Push(pageB, false);
  navigator.Push(pageC, false);

  bool armed = true;
  pageA.PropertySetSignal().Connect(&tracker, [&](Dali::Handle, Dali::Property::Index index, const Dali::Property::Value& value)
  {
    if(armed && index == Actor::Property::SENSITIVE && !value.Get<bool>())
    {
      armed = false;
      other.Add(pageB);
    }
  });
  navigator.Push(pageD, true);
  DALI_TEST_CHECK(!armed);
  DALI_TEST_CHECK(pageB.GetParent() == other);
  DALI_TEST_CHECK(IsSensitive(pageB));
  DALI_TEST_CHECK(pageB.IsAllowDescendantFocusEnabled());
  DALI_TEST_CHECK(!IsSensitive(pageA));
  DALI_TEST_CHECK(!IsSensitive(pageD));

  Advance(application);
  DALI_TEST_CHECK(IsSensitive(pageB));
  DALI_TEST_CHECK(IsSensitive(pageA));
  DALI_TEST_CHECK(IsSensitive(pageD));
  END_TEST;
}

// A Navigator that is destroyed gives back every value that it holds, and what the application wrote meanwhile stays.
int UtcDaliNavigatorDestroyGivesBackHeldPropertiesP(void)
{
  UiTestApplication application;
  auto              focus     = FocusManager::Get();
  View              pageA     = View::New();
  View              pageB     = View::New();
  View              pageC     = View::New();
  auto              container = DialogContainer::New();
  focus.SetAsFocusGroup(container, true);
  {
    Navigator navigator = Navigator::New();
    application.GetScene().Add(navigator);
    navigator.Push(pageA, false);
    navigator.PushModal(container, false);
    navigator.Push(pageB, false);
    navigator.Push(pageC, true);
    RenderMidTransition(application);
    DALI_TEST_CHECK(!IsSensitive(pageA));
    DALI_TEST_CHECK(!IsSensitive(container));
    DALI_TEST_CHECK(!pageA.IsAllowDescendantFocusEnabled());
    DALI_TEST_CHECK(!pageC.IsAllowDescendantFocusEnabled());
    pageB.SetSensitive(false);
    pageC.SetFocusable(true);
    focus.SetAsFocusGroup(container, false);
    application.GetScene().Remove(navigator);
  }
  DALI_TEST_CHECK(!container.GetParent());
  DALI_TEST_CHECK(IsSensitive(pageA));
  DALI_TEST_CHECK(!IsSensitive(pageB));
  DALI_TEST_CHECK(IsSensitive(pageC));
  DALI_TEST_CHECK(IsSensitive(container));
  DALI_TEST_CHECK(pageA.IsAllowDescendantFocusEnabled());
  DALI_TEST_CHECK(pageB.IsAllowDescendantFocusEnabled());
  DALI_TEST_CHECK(pageC.IsAllowDescendantFocusEnabled());
  DALI_TEST_CHECK(!pageA.IsFocusable());
  DALI_TEST_CHECK(pageC.IsFocusable());
  DALI_TEST_CHECK(!focus.IsFocusGroup(container));
  END_TEST;
}
