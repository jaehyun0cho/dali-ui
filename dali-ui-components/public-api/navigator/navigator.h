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

// INTERNAL INCLUDES
#include <dali-ui-components/public-api/navigator/navigation-transition-spec.h>
#include <dali-ui-components/public-api/navigator/navigator-properties.h>
#include <dali-ui-foundation/public-api/dali-ui-common.h>
#include <dali-ui-foundation/public-api/views/view.h>

// EXTERNAL INCLUDES
#include <dali/public-api/signals/dali-signal.h>
#include <cstdint>

#define DALI_UI_NAVIGATOR_HAS_PAGE_ANIMATION_SWITCH 1
#define DALI_UI_NAVIGATOR_HAS_MODAL_TRANSITION_SPEC 1
#define DALI_UI_NAVIGATOR_HAS_MODAL_ANIMATION_SWITCH 1
#define DALI_UI_NAVIGATOR_HAS_PAGE_ACCESSIBILITY_ROOT_SWITCH 1

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace Integration DALI_INTERNAL
{
class NavigatorImpl;
}

/**
 * @brief Navigator is a page-stack based navigation container.
 *
 * It manages a navigation stack and a modal stack. Pages are pushed and popped with optional fade transitions; modal
 * content (e.g. a DialogContainer) is shown above the navigation stack and dismissed via NavigateBack or by tapping a
 * DialogContainer's scrim. The current view is the top modal item, or the top page while the modal stack is empty.
 *
 * Keyboard focus follows the current view:
 * - A view that is covered or removed gives up the focus. The View that had it is focused again when its view is
 *   current again. An operation that would cover the View which is just getting its focus back is ignored, so a field
 *   that opens a picker in its focus callback opens it once.
 * - While the user works with keys, every view that becomes current gets the focus as soon as it has a View that
 *   takes it. The user works with keys from the first key that moves the focus or presses a View until the next
 *   touch. A user who touches gets no focus in a new view.
 * - Focus that the application places or clears itself is kept, and so is focus outside the Navigator. Only a
 *   DialogContainer takes the focus of a key user from outside, and gives it back when it leaves. If the focus was in
 *   another Navigator that shows another view by then, that view gets it.
 * - A view that Navigator hides, and every view below a DialogContainer, takes no focus. A plain View in the modal
 *   stack contains nothing: the page below it can still be touched and focused.
 *
 * While an animated transition plays, the Views in the Navigator take no touch, and keys that move focus or operate a
 * View do nothing. Back and all other keys are delivered as usual, so any key handler can call NavigateBack(). When
 * Navigator has taken the focus away and no View has it, as in a page that a tap has opened, these keys go on from the
 * current view: to its key handlers, then to those of the Navigator, of the Views that contain it and of the Window.
 * The view that is covered stays visible until the transition finishes. An operation that starts a transition finishes
 * the running one first.
 *
 * For this, Navigator sets SENSITIVE, ALLOW_DESCENDANT_FOCUS and FOCUSABLE of its children and FOCUS_GROUP of a
 * DialogContainer, and writes the previous values back. A value that the application writes meanwhile stays.
 *
 * The top page is the screen reader's navigation root only after SetPageAccessibilityRootEnabled(true).
 * @SINCE_3_0.0
 */
class DALI_UI_COMPONENTS_API Navigator : public View
{
public:
  Navigator();
  static Navigator New();
  Navigator(const Navigator& navigator);
  Navigator(Navigator&& rhs) noexcept;
  ~Navigator();
  Navigator& operator=(const Navigator& handle);
  Navigator& operator=(Navigator&& rhs) noexcept;

  DALI_UI_VIEW_WITH(Navigator)

  static Navigator DownCast(BaseHandle handle);

public: // Navigation stack
  /**
   * @brief Pushes a page onto the navigation stack.
   *
   * The covered view gives up the keyboard focus as described in the class description,
   * and its focused View is focused again when it is current again. With the default
   * transition, @p page fades in over the covered view; the covered view is hidden when
   * the transition finishes. The call is ignored, with a warning in the log, if it would
   * cover the View which is just getting its focus back.
   * @SINCE_3_0.0
   * @param[in] page     The page view to show
   * @param[in] animated Whether to fade the transition (default true)
   */
  void Push(View page, bool animated = true);

  /**
   * @brief Pops the top page off the navigation stack.
   *
   * The popped page gives up the keyboard focus, and the revealed view gets its
   * remembered View back, as described in the class description.
   *
   * The last page may be popped, leaving the navigation stack empty.
   * (NavigateBack(), by contrast, never pops the last page and returns false.)
   * @SINCE_3_0.0
   * @param[in] animated Whether to fade the transition (default true)
   * @return The popped page, or an empty handle if the stack was already empty
   */
  View Pop(bool animated = true);

  /**
   * @brief Inserts a page below the top of the navigation stack (no transition).
   *
   * It does not move keyboard focus.
   * @SINCE_3_0.0
   * @param[in] page   The page to insert
   * @param[in] before An existing page; @p page is inserted before it
   */
  void InsertBefore(View page, View before);

  /**
   * @brief Removes a page from either stack.
   *
   * Removing the top page or the top modal content behaves like Pop(false) or
   * PopModal(false). Removing a covered item does not move keyboard focus.
   * @SINCE_3_0.0
   * @param[in] page The page to remove
   */
  void Remove(View page);

  /**
   * @brief Removes all pages from both stacks.
   *
   * Keyboard focus inside the removed views is cleared as they leave the Window; a key
   * user gets it back in the next view that is pushed. A View outside the Navigator from
   * which a DialogContainer took the focus gets it back at once.
   * @SINCE_3_0.0
   */
  void Clear();

public: // Modal stack
  /**
   * @brief Pushes modal content (shown above the navigation stack).
   *
   * Keyboard focus moves as for Push(), and the call is ignored in the same case. A
   * DialogContainer is a focus group while it is in the modal stack, and the views it
   * covers take no focus. It also takes the focus of a key user from a View outside the
   * Navigator, and gives it back when it leaves. When animated, the content of a
   * DialogContainer is reported to the screen reader as showing when the transition
   * finishes. A plain View does not become the screen reader's navigation root; the content
   * of a DialogContainer does.
   * @SINCE_3_0.0
   * @param[in] modal    The modal content (e.g. a DialogContainer)
   * @param[in] animated Whether to fade the transition (default true)
   */
  void PushModal(View modal, bool animated = true);

  /**
   * @brief Pops the top modal content.
   *
   * The popped content gives up the keyboard focus, and the revealed view gets its
   * remembered View back, as described in the class description. When animated, the
   * content of a revealed DialogContainer is reported to the screen reader as showing when
   * the transition finishes.
   * @SINCE_3_0.0
   * @param[in] animated Whether to fade the transition (default true)
   * @return The popped modal content, or an empty handle if the modal stack is empty
   */
  View PopModal(bool animated = true);

public: // Queries
  /**
   * @brief Gets the current top-most view (modal top if any, else navigation top).
   * @SINCE_3_0.0
   * @return The current view, or an empty handle if both stacks are empty
   */
  View GetCurrentView() const;

  /// @brief Returns the number of pages in the navigation stack.
  /// @SINCE_3_0.0
  uint32_t GetNavigationStackCount() const;
  /// @brief Returns the number of items in the modal stack.
  /// @SINCE_3_0.0
  uint32_t GetModalStackCount() const;
  /// @brief Returns the navigation-stack page at @p index (bottom = 0), or an empty handle.
  /// @SINCE_3_0.0
  View GetNavigationStackItem(uint32_t index) const;
  /// @brief Returns the modal-stack item at @p index (bottom = 0), or an empty handle.
  /// @SINCE_3_0.0
  View GetModalStackItem(uint32_t index) const;

public: // Back navigation
  /**
   * @brief Signal emitted before Navigator performs automatic back navigation.
   *
   * Parameters are this Navigator and the current view. A callback may return
   * true to consume Back and keep the current view in place. When multiple
   * callbacks are connected, Back is consumed if any callback returns true.
   * @SINCE_3_0.0
   */
  using BackRequestedSignalType = Signal<bool(Navigator, View)>;

  /**
   * @brief Navigates back: dismisses the top modal, else pops the navigation stack.
   *
   * A callback connected to BackRequestedSignal() may consume the event.
   * A running transition is finished first, and Back applies to the view that is
   * current after that.
   * @SINCE_3_0.0
   * @return True if the back navigation was handled, false if there was nothing to go back to
   */
  bool NavigateBack();

  /**
   * @brief Gets the signal emitted before automatic back navigation.
   *
   * The current view is supplied to each callback so a callback can limit
   * itself to one page. Return true to consume Back, or false to let Navigator
   * dismiss the current modal or pop the current page.
   * @SINCE_3_0.0
   * @return The back-requested signal
   */
  BackRequestedSignalType& BackRequestedSignal();

public: // Transition customization
  /**
   * @brief Enables or disables page transition animation.
   *
   * When disabled, Push/Pop finish immediately even if their @p animated
   * parameter is true. PushModal/PopModal are controlled independently by
   * SetModalTransitionAnimationEnabled().
   * @SINCE_3_0.0
   * @param[in] enabled True to allow page transition animation
   */
  void SetPageTransitionAnimationEnabled(bool enabled);

  /**
   * @brief Gets whether page transition animation is enabled.
   * @SINCE_3_0.0
   * @return True if page transition animation is enabled
   */
  bool IsPageTransitionAnimationEnabled() const;

  /**
   * @brief Enables or disables modal transition animation.
   *
   * When disabled, PushModal/PopModal finish immediately even if their
   * @p animated parameter is true. This also affects automatic modal dismiss
   * paths, such as tapping a DialogContainer scrim.
   * @SINCE_3_0.0
   * @param[in] enabled True to allow modal transition animation
   */
  void SetModalTransitionAnimationEnabled(bool enabled);

  /**
   * @brief Gets whether modal transition animation is enabled.
   * @SINCE_3_0.0
   * @return True if modal transition animation is enabled
   */
  bool IsModalTransitionAnimationEnabled() const;

  /**
   * @brief Sets the default transition specification for all pages.
   *
   * Per-page specifications registered with SetPageTransitionSpec() take
   * precedence.
   * @SINCE_3_0.0
   * @param[in] spec The transition specification
   */
  void SetTransitionSpec(NavigationTransitionSpec spec);

  /**
   * @brief Clears the default page transition specification.
   *
   * Navigator uses its built-in fade transition after the specification is
   * cleared.
   * @SINCE_3_0.0
   */
  void ClearTransitionSpec();

  /**
   * @brief Sets a transition specification for one page.
   *
   * When the page is removed from Navigator, its per-page specification is
   * removed automatically.
   * @SINCE_3_0.0
   * @param[in] page The target page
   * @param[in] spec The transition specification
   */
  void SetPageTransitionSpec(View page, NavigationTransitionSpec spec);

  /**
   * @brief Clears the transition specification for one page.
   * @SINCE_3_0.0
   * @param[in] page The target page
   */
  void ClearPageTransitionSpec(View page);

  /**
   * @brief Sets the default modal transition specification for all modal views.
   *
   * This specification is used only for PushModal/PopModal. It is independent
   * from SetTransitionSpec(), which is used only for Push/Pop.
   * @SINCE_3_0.0
   * @param[in] spec The modal transition specification
   */
  void SetModalTransitionSpec(NavigationTransitionSpec spec);

  /**
   * @brief Clears the default modal transition specification.
   *
   * Navigator uses its built-in modal fade transition after the specification
   * is cleared.
   * @SINCE_3_0.0
   */
  void ClearModalTransitionSpec();

  /**
   * @brief Sets a modal transition specification for one view.
   *
   * This override is used only when the view participates in PushModal/PopModal.
   * When the view is removed from Navigator, its per-page modal specification
   * is removed automatically.
   * @SINCE_3_0.0
   * @param[in] page The target page or modal view
   * @param[in] spec The modal transition specification
   */
  void SetPageModalTransitionSpec(View page, NavigationTransitionSpec spec);

  /**
   * @brief Clears the modal transition specification for one view.
   * @SINCE_3_0.0
   * @param[in] page The target page or modal view
   */
  void ClearPageModalTransitionSpec(View page);

public: // Accessibility
  /**
   * @brief Sets whether the top page is the screen reader's navigation root.
   *
   * When enabled, Navigator registers its top page as the accessibility default label of
   * its Window while the Navigator and that page are shown and its modal stack is empty.
   * The screen reader then navigates only within that page, so covered pages and Views
   * outside the Navigator are not reachable: enable it only for a Navigator that covers
   * its whole Window. It is disabled by default. The content of a DialogContainer,
   * including a posted Dialog, is the navigation root while it is reported as showing,
   * whether this is enabled or not.
   * Registration follows only this Navigator's modal stack: modal content shown in
   * the same Window in another way, such as by another Navigator, loses the root to
   * a page that this Navigator registers later, for example on Push(). Present such
   * content through this Navigator, or leave this disabled.
   * @SINCE_3_0.7
   * @param[in] enabled True to make the top page the navigation root
   */
  void SetPageAccessibilityRootEnabled(bool enabled);

  /**
   * @brief Gets whether the top page is the screen reader's navigation root.
   * @SINCE_3_0.7
   * @return True if enabled. The default is false.
   */
  bool IsPageAccessibilityRootEnabled() const;

public: // Signals
  using PageEventSignalType          = Signal<void(Navigator, View, bool /*byPop*/)>;
  using TransitionFinishedSignalType = Signal<void(Navigator)>;

  PageEventSignalType&          PageWillAppearSignal();
  PageEventSignalType&          PageDidAppearSignal();
  PageEventSignalType&          PageWillDisappearSignal();
  PageEventSignalType&          PageDidDisappearSignal();
  TransitionFinishedSignalType& TransitionFinishedSignal();

public: // Not intended for application developers
  /// @cond internal
  DALI_INTERNAL          Navigator(Integration::NavigatorImpl& implementation);
  explicit DALI_INTERNAL Navigator(Dali::Internal::CustomActor* internal);
  /// @endcond
};

} // namespace Ui
} //namespace DALI_NAMESPACE
