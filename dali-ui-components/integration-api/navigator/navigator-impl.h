#pragma once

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

// EXTERNAL INCLUDES
#include <dali-ui-foundation/public-api/views/view-impl.h>
#include <dali/public-api/animation/animation.h>
#include <dali/public-api/events/key-event.h>
#include <dali/public-api/object/handle.h>
#include <dali/public-api/object/property-value.h>
#include <memory>
#include <utility>
#include <vector>

// INTERNAL INCLUDES
#include <dali-ui-components/public-api/dialog/dialog-container.h>
#include <dali-ui-components/public-api/navigator/navigation-transition-spec.h>
#include <dali-ui-components/public-api/navigator/navigator.h>

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace Internal
{
struct NavigatorFocusMove;
struct NavigatorFocusPlace;
struct NavigatorModalData;
struct NavigatorModalBridge;
class DialogPresentationSession;
} //namespace Internal
namespace Integration
{

/**
 * @brief Implementation class for Ui::Navigator.
 */
class DALI_UI_COMPONENTS_API NavigatorImpl : public ViewImpl
{
public:
  static Ui::Navigator New();

  // Navigation stack
  void     Push(Ui::View page, bool animated);
  Ui::View Pop(bool animated);
  void     InsertBefore(Ui::View page, Ui::View before);
  void     Remove(Ui::View page);
  void     Clear();

  // Modal stack
  void     PushModal(Ui::View modal, bool animated);
  Ui::View PopModal(bool animated);

  // Queries
  Ui::View GetCurrentView() const;
  uint32_t GetNavigationStackCount() const;
  uint32_t GetModalStackCount() const;
  Ui::View GetNavigationStackItem(uint32_t index) const;
  Ui::View GetModalStackItem(uint32_t index) const;

  // Back navigation
  bool NavigateBack();

  // Transition customization
  void SetPageTransitionAnimationEnabled(bool enabled);
  bool IsPageTransitionAnimationEnabled() const;
  void SetModalTransitionAnimationEnabled(bool enabled);
  bool IsModalTransitionAnimationEnabled() const;
  void SetTransitionSpec(NavigationTransitionSpec spec);
  void ClearTransitionSpec();
  void SetPageTransitionSpec(Ui::View page, NavigationTransitionSpec spec);
  void ClearPageTransitionSpec(Ui::View page);
  void SetModalTransitionSpec(NavigationTransitionSpec spec);
  void ClearModalTransitionSpec();
  void SetPageModalTransitionSpec(Ui::View page, NavigationTransitionSpec spec);
  void ClearPageModalTransitionSpec(Ui::View page);

  // Accessibility
  void SetPageAccessibilityRootEnabled(bool enabled);
  bool IsPageAccessibilityRootEnabled() const;

  // Signals
  Ui::Navigator::BackRequestedSignalType& BackRequestedSignal()
  {
    return mBackRequestedSignal;
  }
  Ui::Navigator::PageEventSignalType& PageWillAppearSignal()
  {
    return mPageWillAppearSignal;
  }
  Ui::Navigator::PageEventSignalType& PageDidAppearSignal()
  {
    return mPageDidAppearSignal;
  }
  Ui::Navigator::PageEventSignalType& PageWillDisappearSignal()
  {
    return mPageWillDisappearSignal;
  }
  Ui::Navigator::PageEventSignalType& PageDidDisappearSignal()
  {
    return mPageDidDisappearSignal;
  }
  Ui::Navigator::TransitionFinishedSignalType& TransitionFinishedSignal()
  {
    return mTransitionFinishedSignal;
  }

protected:
  NavigatorImpl();
  virtual ~NavigatorImpl();

  void OnInitialize() override;
  void OnDestroy() override;
  void OnChildRemove(Actor& child) override;
  void OnFocusChanged(bool focused) override;
  bool FilterKeyEvent(const Dali::KeyEvent& event) override;

private:
  friend struct Internal::NavigatorModalBridge;
  bool          PushModalInternal(Ui::View modal, bool animated, std::shared_ptr<Internal::DialogPresentationSession> session);
  void          DetachChild(Ui::View view);
  Ui::Navigator GetHandle();
  Ui::View      NavTop() const;
  Ui::View      ModalTop() const;
  void          AddChildFill(Ui::View view);
  void          UpdateVisibility(bool cover = true);
  void          RestackModals();

  // Keyboard focus and the screen reader's navigation root. Their state lives in
  // Internal::NavigatorModalData so the class layout does not change.
  // True for the current view, and for the top page while only plain modal Views are above it.
  bool CanHaveFocus(Ui::View item) const;
  void BeginFocusHandOver(Ui::View covered);
  void TransferFocus(Ui::View outgoing, Ui::View incoming, bool outgoingStays);
  void MoveFocus(const Internal::NavigatorFocusMove& move);
  void DoMoveFocus(const Internal::NavigatorFocusMove& move, bool handlesKeys);
  // Gives the focus back to a View inside item (anywhere in the Window if item is empty), or else to the view that another
  // Navigator around that View shows by now.
  bool GiveBack(const Internal::NavigatorFocusPlace& place, Ui::View item);
  // Another Navigator gives the focus back to lost, a View inside this one that cannot have it any more.
  bool ReceiveFocus(Ui::View lost, bool keyUser);
  void SyncInertItems(bool cover = true);
  void ReleaseItemState(Ui::View item);
  void SyncPageAccessibilityRoot();
  void OnNavigatorVisibilityChanged(Actor actor, bool visible);
  void OnTopPageSceneVisibilityChanged(Actor actor, bool visible);

  // Stack identity and visual transition targets are intentionally separate.
  struct TransitionView
  {
    Ui::View view;
    Vector3  position{Vector3::ZERO};
    Vector3  scale{Vector3::ONE};
    float    opacity{1.0f};
    bool     modalContent{false};
  };
  TransitionView CaptureTransitionView(Ui::View view) const;
  void           RestoreModalContent(const TransitionView& state);
  void           RestoreScrim();

  // Animate content and the active scrim on one timeline, then finalize.
  void RunTransition(bool animated, bool fadeIncoming);
  void OnTransitionFinished(Dali::Animation animation);
  void FinishTransition();
  void AbortTransition();
  // Finalizes any in-flight transition immediately before starting a new one.
  void SettlePendingTransition();
  // Finalizes the in-flight transition and any transition that a callback of that finish starts. An operation that
  // starts a transition of its own calls this, because only one transition can run.
  void SettleAllPendingTransitions();

  // Input, focus and screen-reader state of an animated transition. Their state lives in
  // Internal::NavigatorModalData so the class layout does not change.
  bool BlockTransitionInput();
  void ReleaseTransitionInput();
  // The slots on the Scene and the Window that show the Navigator. They tell whether the user works with keys or
  // touches and when the Window goes to the background, the key slot filters the keys of a transition, and pending
  // focus is tried when a round of events has been processed.
  void SyncSceneConnections();
  bool OnSceneKeyEvent(Dali::KeyEvent event);
  void OnSceneKeyDelivered();
  // Ends the role of the key-input target that the Navigator has for one key, to pass it on to its current view and around.
  void EndPassingKeyOn();
  void OnSceneTouched();
  void OnEventsProcessed();
  void OnWindowFocusChanged(Dali::Window window, bool focusIn);
  // A move of the focus that could not be made at once: a View that appears later in the current view gets the focus.
  void SetPendingFocus(const Internal::NavigatorFocusMove& move);
  void ClearPendingFocus();
  void TryPendingFocus();
  void ReleaseLateKeyInputTarget();
  void OnPendingItemLayoutFinished(Ui::View item, LayoutRect bounds);
  void SetLeavingItem(Ui::View item);
  // Properties that Navigator holds at a value of its own for a while, and gives back. A value that the application
  // writes meanwhile is the one that is given back.
  void OverrideProperty(Dali::Actor target, Dali::Property::Index index, bool value);
  void RestoreProperty(Dali::Actor target, Dali::Property::Index index);
  void RestoreProperties(Dali::Actor target);
  void OnOverriddenPropertySet(Dali::Handle handle, Dali::Property::Index index, const Dali::Property::Value& value);
  void HoldShowing(Ui::View item);
  // Which held DialogContainers a release reports as showing again.
  enum class HeldRelease
  {
    LEFT,     // Those that have left the Navigator, and entries whose container is gone.
    FINISHED, // Also those that the finished transition no longer holds back.
    ALL       // Every one.
  };
  void ReleaseHeldShowing(HeldRelease scope);

  void OnScrimClicked(Ui::DialogContainer container);

  bool                     EmitBackRequested(Ui::Navigator navigator, Ui::View page);
  NavigationTransitionSpec LookupAnimatorSpec(Ui::View view, bool byPop, bool isIncoming, bool byModal);
  NavigationTransitionSpec LookupSnapSpec(Ui::View view, bool isIncoming, bool byModal);
  float                    ResolveTransitionDuration(Ui::View incoming, Ui::View outgoing) const;
  void                     SnapView(Ui::View view, bool isIncoming);
  void                     SetPageSpec(std::vector<std::pair<Ui::View, NavigationTransitionSpec>>& specs, Ui::View page, NavigationTransitionSpec spec);
  void                     ClearPageSpec(std::vector<std::pair<Ui::View, NavigationTransitionSpec>>& specs, Ui::View page);
  void                     RemovePageSpec(Ui::View page);

  // True if the view can enter a stack.
  bool CanEnter(Ui::View view) const;
  // True if a new view over covered would take the focus from the View to which a Navigator is just giving it back.
  bool TakesFocusGivenBack(Dali::Actor covered) const;

  static bool InStack(const std::vector<Ui::View>& stack, Ui::View view);
  // True if the view is already in either the navigation or the modal stack.
  bool InAnyStack(Ui::View view) const;

  NavigatorImpl(const NavigatorImpl&)            = delete;
  NavigatorImpl(NavigatorImpl&&)                 = delete;
  NavigatorImpl& operator=(const NavigatorImpl&) = delete;
  NavigatorImpl& operator=(NavigatorImpl&&)      = delete;

private:
  std::vector<Ui::View>                         mNavStack;
  std::unique_ptr<Internal::NavigatorModalData> mModalData;
  std::vector<Ui::View>                         mModalStack;

  Ui::Navigator::BackRequestedSignalType      mBackRequestedSignal;
  Ui::Navigator::PageEventSignalType          mPageWillAppearSignal;
  Ui::Navigator::PageEventSignalType          mPageDidAppearSignal;
  Ui::Navigator::PageEventSignalType          mPageWillDisappearSignal;
  Ui::Navigator::PageEventSignalType          mPageDidDisappearSignal;
  Ui::Navigator::TransitionFinishedSignalType mTransitionFinishedSignal;

  // In-flight transition state.
  Dali::Animation mTransition;
  Ui::View        mTxIncoming;
  Ui::View        mTxOutgoing;
  TransitionView  mTxIncomingVisual;
  TransitionView  mTxOutgoingVisual;
  Ui::View        mTxScrim;
  float           mTxScrimOpacity{1.0f};
  bool            mTxByPop{false};
  bool            mTxRemoveOutgoing{false};
  bool            mTxByModal{false};
  bool            mInvokingTransitionCallback{false};
  bool            mPageTransitionAnimationEnabled{true};
  bool            mModalTransitionAnimationEnabled{true};

  // Specifications selected when the current transition starts. Keep them
  // until completion so animator and snap callbacks use one stable snapshot.
  NavigationTransitionSpec mTxIncomingSpec;
  NavigationTransitionSpec mTxOutgoingSpec;
  NavigationTransitionSpec mTxIncomingSnapSpec;
  NavigationTransitionSpec mTxOutgoingSnapSpec;

  NavigationTransitionSpec                                   mDefaultSpec;
  std::vector<std::pair<Ui::View, NavigationTransitionSpec>> mPageSpecs;
  NavigationTransitionSpec                                   mDefaultModalSpec;
  std::vector<std::pair<Ui::View, NavigationTransitionSpec>> mModalPageSpecs;
};

} // namespace Integration

inline Integration::NavigatorImpl& GetImpl(Ui::Navigator& navigator)
{
  DALI_ASSERT_ALWAYS(navigator);
  Dali::RefObject& handle = navigator.GetImplementation();
  return static_cast<Integration::NavigatorImpl&>(handle);
}

inline const Integration::NavigatorImpl& GetImpl(const Ui::Navigator& navigator)
{
  DALI_ASSERT_ALWAYS(navigator);
  const Dali::RefObject& handle = navigator.GetImplementation();
  return static_cast<const Integration::NavigatorImpl&>(handle);
}

} // namespace Ui
} //namespace DALI_NAMESPACE
