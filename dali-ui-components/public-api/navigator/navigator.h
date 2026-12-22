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
 * It manages a navigation stack and a modal stack. Pages are pushed and popped
 * with optional fade transitions; modal content (e.g. a DialogContainer) is
 * shown above the navigation stack and dismissed via NavigateBack or by tapping
 * a DialogContainer's scrim.
 *
 * While an animated transition plays, the Views inside the Navigator take no touch or key input:
 * Navigator turns off the SENSITIVE and DISPATCH_KEY_EVENTS properties of its children, takes their
 * touches itself so that no View behind it receives them (with geometry hit-testing, which UiConfig
 * enables), and restores the saved values when the transition finishes or the child leaves the Navigator.
 * While the focused View is inside the Navigator, no View receives a key event, not even the Navigator or
 * the Views around it; only the Window's KeyEventSignal does, so a Back key handler connected there can
 * call NavigateBack() during a transition. Push(), Pop(), PushModal(), PopModal() and Clear(), and the
 * operations built on them such as NavigateBack(), finish the running transition at once, and so does
 * removing the modal item that a running modal transition covers; InsertBefore() and Remove() of any other
 * item below the top do not. If a callback of that finish starts another animated navigation, Push(),
 * Pop(), PushModal(), PopModal() and NavigateBack() finish it as well before they go on, so no transition
 * is left half-way; NavigateBack() then acts on the view that is current after that, for example a Dialog
 * that the callback posted. A callback that starts an animated navigation every time a transition finishes
 * therefore keeps these operations from returning. The view that a transition covers or removes takes no
 * focus while it plays, and a covered view is hidden only when the transition finishes, so the screen
 * reader moves to the new view after the transition.
 *
 * Navigator moves keyboard focus when an operation covers or removes the current
 * view. If the focus of the Navigator's Window is inside that view and is indicated
 * (ViewState::FOCUS_INDICATED), it moves after PageWillAppearSignal() to the view that
 * becomes current: the View that was focused when that view was covered is restored if
 * it can still take focus; otherwise focus is requested on the view, or on the modal
 * content of a DialogContainer; otherwise the Window's focus is cleared. Focus that
 * Navigator clears this way, because the view that becomes current can take none, is
 * given back by the same rule when the covered view becomes current again while the
 * Window still has no focus, also after the user has touched the screen meanwhile.
 * FocusManager decides whether the focus that is given back is indicated; by default it
 * does not indicate focus that code gives while no View is focused, so unless key
 * navigation indicates it first, the next operation that covers or removes its view
 * clears it, and it is not given back again. Focus that is not indicated, such as focus
 * that a tap gave, is cleared instead, so apart from focus that is given back as
 * described above, no View is focused on its own while the user interacts by touch. A
 * touch in progress inside the outgoing view, such as the tap whose click handler
 * started the operation, gives no focus when it is released. Focus that a Will callback
 * places outside the outgoing view, or clears, is kept, and a Window whose focus was
 * not inside the outgoing view keeps its focus, or its lack of focus other than the
 * focus that Navigator cleared as described above, unless a DialogContainer starts
 * covering the page or modal content that holds that focus; such focus is handled like
 * focus in the outgoing view. A View inside the outgoing view, or inside a visible page
 * or modal content under a DialogContainer, that is only the key-input target
 * (Extension::FocusManager::SetKeyInputTarget()) and not the focused View loses that
 * role, so it receives no key either. In a Window with independent focus, focus in an
 * outgoing view that the operation hides is released, and Navigator does not focus
 * another View. Focus cannot change while a FocusNavigationCallback runs, so an
 * operation called from one leaves focus as it is.
 * A DialogContainer is a focus group while it is in the modal stack, and the pages and
 * modal content below it take no focus: Navigator sets their ALLOW_DESCENDANT_FOCUS
 * property to false, and also FOCUSABLE when the page or modal View is focusable itself,
 * and restores the saved values when they are no longer covered, when they leave the
 * Navigator, and when the Navigator is destroyed. Directional navigation, touch and focus
 * requests from code therefore stay within the container and any View pushed above it in
 * the modal stack, even when no View has focus. Views outside the Navigator are not
 * affected. By default the top page is also the screen reader's navigation root; see
 * SetPageAccessibilityRootEnabled().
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
   * Keyboard focus inside the covered view moves to @p page, as described in the
   * class description; the covered view's focused View is restored when it becomes
   * current again. With the default transition, @p page fades in over the covered view;
   * the covered view is hidden when the transition finishes.
   * @SINCE_3_0.0
   * @param[in] page     The page view to show
   * @param[in] animated Whether to fade the transition (default true)
   */
  void Push(View page, bool animated = true);

  /**
   * @brief Pops the top page off the navigation stack.
   *
   * Keyboard focus inside the popped page moves to the revealed view as described
   * in the class description, restoring the View that was focused when it was covered,
   * or is cleared when nothing is revealed.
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
   * Keyboard focus inside the removed views is cleared as they leave the Window.
   * @SINCE_3_0.0
   */
  void Clear();

public: // Modal stack
  /**
   * @brief Pushes modal content (shown above the navigation stack).
   *
   * Keyboard focus inside the covered view moves into @p modal, or into the modal
   * content of a DialogContainer, as described in the class description. A
   * DialogContainer is a focus group while it is in the modal stack; its previous
   * focus-group setting is restored when it leaves. The views it covers take no focus
   * while it is in the modal stack. When animated, the content of a DialogContainer is
   * reported to the screen reader as showing when the transition finishes.
   * @SINCE_3_0.0
   * @param[in] modal    The modal content (e.g. a DialogContainer)
   * @param[in] animated Whether to fade the transition (default true)
   */
  void PushModal(View modal, bool animated = true);

  /**
   * @brief Pops the top modal content.
   *
   * Keyboard focus inside the popped content moves to the revealed view as described
   * in the class description, restoring the View that was focused when it was covered,
   * or is cleared when nothing is revealed. When animated, the content of a revealed
   * DialogContainer is reported to the screen reader as showing when the transition
   * finishes.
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
   * When enabled, which is the default, Navigator registers its top page as the
   * accessibility default label of its Window while the Navigator is shown and its
   * modal stack is empty. The screen reader then navigates only within that page, so
   * covered pages and Views outside the Navigator are not reachable. The content of a
   * DialogContainer, including a posted Dialog, is the navigation root while it is
   * reported as showing. Disable this for a Navigator that does not cover its whole
   * Window, so that the screen reader can still reach the Views around it.
   * Registration follows only this Navigator's modal stack: modal content shown in
   * the same Window in another way, such as by another Navigator, loses the root to
   * a page that this Navigator registers later, for example on Push(). Present such
   * content through this Navigator, or disable this.
   * @SINCE_3_0.6
   * @param[in] enabled True to make the top page the navigation root
   */
  void SetPageAccessibilityRootEnabled(bool enabled);

  /**
   * @brief Gets whether the top page is the screen reader's navigation root.
   * @SINCE_3_0.6
   * @return True if enabled. The default is true.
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
