# Navigator

[한국어](Navigator-(kr).md)

For Dialog content, prefer `dialog.Post(navigator)` and `dialog.Dismiss()`;
see [managed Dialog presentation](Dialog.md#managed-presentation-recommended).
Navigator remains the modal-stack owner. Use `NavigateBack()` for user Back
requests so Dialog policy/vetoes are respected; explicit PopModal/Remove/Clear
bypass those vetoes. Manual PushModal assembly remains available, but do not mix
it with Post/Dismiss on the same active content.

`Navigator` is a page-stack navigation container in `dali-ui-components`.
It manages two stacks:

- **Navigation stack** for normal application pages.
- **Modal stack** for temporary content shown above the current page, such as a `DialogContainer`.

Use `Navigator` when an application needs page push/pop, modal presentation,
back handling, stack queries, and page transition customization in one place.

---

## Basic Setup

```cpp
#include <dali-ui-components/dali-ui-components.h>

using namespace Dali;
using namespace Dali::Ui;

// In main(), before running the application:
Components::UiConfig::New().Apply();
```

```cpp
Navigator navigator = Navigator::New();
navigator.SetLayoutParams(StackLayoutParams::New()
                            .SetWeight(1.0f)
                            .SetAlignment(LayoutAlignment::FILL));
root.Add(navigator);
```

---

## Navigation Stack

Push a page:

```cpp
View page = View::New();
page.SetBackgroundColor(UiColor(0x1565C0u));

Label title = Label::New("Page 1");
title.SetFontSize(28.0f);
title.SetTextColor(UiColor(0xFFFFFFu));
title.SetRequestedX(24.0f);
title.SetRequestedY(24.0f);
page.Add(title);

navigator.Push(page);
```

Pop the top page:

```cpp
View popped = navigator.Pop();
```

Other stack APIs:

| API | Description |
|---|---|
| `InsertBefore(page, before)` | Inserts a page below an existing page. |
| `Remove(page)` | Removes a page or modal item. |
| `Clear()` | Removes all navigation and modal items. |

---

## Modal Stack

For Dialog content, prefer Post/Dismiss. The internal container is managed for
you, and an action dismisses its own Dialog even if another modal covers it:

```cpp
AlertDialog alert = AlertDialog::New();
alert.SetTitle("Delete item?");
alert.SetMessage("This action cannot be undone.");
TextButton cancelButton = alert.AddActionButton("Cancel");
WeakHandle<AlertDialog> weakAlert(alert);
cancelButton.ConnectClickedSignal(this, [weakAlert](View, InputEvent) {
  if(auto dialog = weakAlert.GetHandle()) dialog.Dismiss();
});
TextButton deleteButton = alert.AddActionButton("Delete");
deleteButton.ConnectClickedSignal(this, [weakAlert](View, InputEvent) {
  if(auto dialog = weakAlert.GetHandle()) dialog.Dismiss();
});

alert.Post(navigator);
```

Explicitly dismiss the top modal item (bypassing user-request vetoes):

```cpp
navigator.PopModal();
```

When a `DialogContainer` is pushed as modal content, tapping the scrim can
dismiss it through `Navigator`.

For a custom scrim View or complex scrim composition, use the existing manual
`SetScrim` / `SetModalContent` / `PushModal` path instead; see
[manual Dialog presentation](Dialog.md#manual-presentation-with-navigator-advanced).
Simple tint/blur changes and NoScrimPreset remain available through Post options.
Never mix direct parenting with Post/Dismiss in the same active presentation,
including closing animations. Finish teardown before switching ownership paths.

---

## Back Navigation

`NavigateBack()` handles common back behavior:

1. Dismiss the top modal item if one exists.
2. Otherwise pop the navigation stack when it contains more than one page.
3. Return `false` when no modal exists and the stack has at most one page.

A running transition is finished first, and Back applies to the view that is current
after that.

```cpp
if(!navigator.NavigateBack())
{
  Exit(); // tizen_appfw::UiApplication::Exit()
}
```

A callback can intercept back navigation for a page. The signal receives the
current view, and Back is consumed when any callback returns `true`:

```cpp
navigator.BackRequestedSignal().Connect(this, [editPage](Navigator, View page) {
  if(page != editPage)
  {
    return false;
  }
  if(HasUnsavedChanges())
  {
    ShowDiscardChangesPrompt();
    return true;
  }
  return false;
});
```

---

## Focus and Accessibility

Navigator moves keyboard focus when it changes the current view, so key presses never
reach a covered or removed page:

- When `Push()`, `Pop()`, `PushModal()`, `PopModal()`, or the `Remove()` and
  `NavigateBack()` calls that act like them, cover or remove the current view while the
  focus of the Navigator's Window is inside it, Navigator moves the focus after
  `PageWillAppearSignal()`. It restores the View that had focus when the new current view
  was covered, if that View can still take focus. Otherwise it calls
  `FocusManager::RequestFocus()` on the new current view, or on the content of a
  `DialogContainer`, and clears the Window's focus if nothing can take it.
  `RequestFocus()` looks inside layout containers, such as a `Layout` or a View with a
  layout manager; a plain View page takes focus only if it is focusable itself.
- Navigator moves focus only while it is indicated (`ViewState::FOCUS_INDICATED`).
  FocusManager indicates focus that keys move, passes the indication on when code moves
  focus, and by default removes it when the screen is touched. Focus that is not
  indicated, such as focus that a tap gave to a button or focus that code set while no
  indicated focus existed, is cleared instead of moved. Apart from the focus that
  Navigator gives back (next item), no View is then focused on its own, and no input
  method opens, while the user interacts by touch. A tap whose click handler covers or
  removes the tapped View, for example with `Push()` or a Dialog `Post()`, gives that
  View no focus when the finger is lifted.
- Focus that Navigator cleared because the new current view could take none comes back when
  the covered view becomes current again and the Window still has no focus: Navigator
  restores the saved View, or requests focus on the view, as described above. It comes back
  also after the user has touched the screen meanwhile; an input field that gets it back
  opens its input method. FocusManager treats it like any focus that code sets while no
  indicated focus exists, so by default it is not indicated, and the rule above applies to
  it like to any other focus: unless a key press indicates it first, the next operation
  that covers or removes its view clears it, and it is not given back again.
- Focus that a `PageWillDisappearSignal()` or `PageWillAppearSignal()` callback places
  outside the outgoing view, or clears, is kept. If the Window had no focus, or focus
  outside the outgoing view, Navigator leaves it as it is (except for the focus that it
  cleared itself, described above), unless a `DialogContainer` starts covering the page or
  modal content that holds that focus; such focus is handled like focus in the outgoing
  view. In a Window with independent focus, focus in an outgoing view that the operation
  hides is released, and Navigator does not focus another View.
- A View inside the outgoing view, or inside a visible page or modal
  content under a `DialogContainer`, that is only the key-input target
  (`Extension::FocusManager::SetKeyInputTarget()`) and not the focused View, such as an
  input field that code gave the key input, loses that role, so it gets no keys either.
- Focus cannot change while a `FocusNavigationCallback` runs, so a Navigator operation
  called from one leaves focus as it is.
- A view that Navigator hides takes no focus: a page below the top page, a modal item
  below the top one and, while a `DialogContainer` is in the modal stack, every view below
  it. Navigator applies `SetAllowDescendantFocusEnabled(false)` and `SetFocusable(false)` to
  such a view and writes the previous values back when it is the current view again, when
  it leaves the Navigator, and when the Navigator is destroyed. `SetCurrentFocusView()`,
  `RequestFocus()` and `MoveFocusBackward()` therefore cannot bring the focus into a hidden
  page. A view that is being covered still takes focus while `PageWillDisappearSignal()`
  and `PageWillAppearSignal()` are emitted, so a callback can focus the View that the view
  gets back later; once the operation has returned, the view takes none. To choose the
  View of a revealed page yourself, focus it in `PageWillAppearSignal()` or after `Pop()`;
  a request before `Pop()` is refused. If the application writes one of these properties,
  or `FOCUS_GROUP` of the container, meanwhile, its value is the one that stays; a covered
  view is turned off again at the next operation.
- A `DialogContainer` is a focus group while it is in the modal stack; its previous
  focus-group setting returns when it leaves. Direction keys, touch and focus requests from
  code therefore stay within the container and any View pushed above it, even when no View
  has focus. Views outside the Navigator are not affected, so a Navigator that does not
  cover its Window leaves the Views around it reachable. A plain View pushed with
  `PushModal()` contains nothing: the page below it can still be touched and focused.
- `InsertBefore()`, removing a covered item, and `Clear()` do not move focus. Focus inside
  a removed View is cleared when the View leaves the Window.

For the Screen Reader, Navigator registers its top page as the accessibility default label
of its Window while the Navigator is shown and no modal content is presented. The Screen
Reader then navigates only within that page. The content of a `DialogContainer`, including
a posted Dialog, takes over while it is reported as showing. When a navigation hides or removes the
View that holds the accessibility highlight, the Screen Reader is notified and rebuilds its
context from the new navigation root. Navigator hides a covered view, and a `DialogContainer`
reports its content as showing, when the transition finishes, so the Screen Reader starts on
the new view after the transition.

The page registration follows only this Navigator's modal stack. Modal content shown in
the same Window in another way, such as a `DialogContainer` added outside the Navigator or
a Dialog posted to another Navigator, loses the navigation root to a page that this
Navigator registers later, for example on `Push()`. Present such content through this
Navigator, or turn the page registration off.

A Navigator that does not cover its whole Window should turn the page registration off, so
that the Screen Reader can still reach the controls around it.
`DALI_UI_NAVIGATOR_HAS_PAGE_ACCESSIBILITY_ROOT_SWITCH` is defined when this is available.

```cpp
navigator.SetPageAccessibilityRootEnabled(false);
```

---

## Queries

| API | Description |
|---|---|
| `GetCurrentView()` | Returns the top modal item, or the top navigation page if no modal exists. |
| `GetNavigationStackCount()` | Returns the number of navigation pages. |
| `GetModalStackCount()` | Returns the number of modal items. |
| `GetNavigationStackItem(index)` | Returns a navigation page by index, where `0` is the bottom item. |
| `GetModalStackItem(index)` | Returns a modal item by index, where `0` is the bottom item. |

---

## Transition Basics

`Push()`, `Pop()`, `PushModal()`, and `PopModal()` take an `animated` parameter.
Passing `false` makes that single operation finish immediately.

```cpp
navigator.Push(page, false);
navigator.PopModal(false);
```

Page and modal transition animation can also be enabled or disabled
independently:

```cpp
navigator.SetPageTransitionAnimationEnabled(false);   // Affects Push/Pop.
navigator.SetModalTransitionAnimationEnabled(false);  // Affects PushModal/PopModal.
```

While an animated transition plays:

- The Views in the Navigator take no touch. Navigator sets `SENSITIVE` of its children to
  false and takes their touches itself, so the Views behind it get none either. The previous
  values come back when the transition finishes or the child leaves the Navigator. A value
  that the application writes meanwhile stays, and applies at once: a child set to `true`
  takes touch during the transition. A touch that began before the transition goes on to its
  View.
- Keys that move focus or operate a View do nothing: the direction keys, Tab, Page Up,
  Page Down, Home, End, Space and the execution key, and in an `InputField` or `InputEditor`
  also the keys that type or erase text. No highlight appears or moves. An execution key
  that is still held down when the transition finishes presses no View of the new view (see
  [Focus & Key](Focus-&-Key.md#interactiveview-clicked--longpressed-signals-from-keys)).
- Back and all other keys are delivered as usual: to the focused View, its ancestors, then
  the Window. A Back handler at any of them can call `NavigateBack()`; the running
  transition finishes at once and the next one starts.
- While the View that gets the keys is outside the Navigator, for example a focused tab bar
  next to it, every key works as usual. An arrow key pressed there can move the focus into
  the view that is becoming current.
- The touch boundary and the key filter need geometry hit-testing, which `UiConfig` enables.
- A covered view stays visible until the transition finishes, so the default page
  transition fades the new page in over it. The view that is covered or removed takes no
  focus meanwhile.

`Push()`, `Pop()`, `PushModal()`, `PopModal()` and `Clear()` finish a running transition
first, and so does removing the modal item that a running modal transition covers;
`InsertBefore()` and `Remove()` of any other item below the top do not. If a callback of
that finish, such as a `PageDidAppearSignal()` handler that posts a Dialog, starts another
animated navigation, `Push()`, `Pop()`, `PushModal()`, `PopModal()` and `NavigateBack()`
finish it as well before they go on. `NavigateBack()` then acts on the view that is current,
so the Dialog takes the Back by its dismiss policy. An operation finishes at most 16
transitions that such callbacks start in a row; the navigation that the callbacks of the
last finish ask for, also `Post()` and `Dismiss()` of a Dialog, is ignored, and an error is
logged.

---

## Transition Specification

Use the reference-counted `NavigationTransitionSpec` handle to customize
transitions. Connect callbacks to its animator and snap signals:

| Signal | Used for |
|---|---|
| `EnterSignal()` | Incoming view for `Push()` or `PushModal()`. |
| `ExitSignal()` | Outgoing view for `Push()` or `PushModal()`. |
| `PopEnterSignal()` | Revealed view for `Pop()` or `PopModal()`. |
| `PopExitSignal()` | Removed view for `Pop()` or `PopModal()`. |
| `SnapIncomingSignal()` | Restores the incoming view to its final state. |
| `SnapOutgoingSignal()` | Restores an outgoing view that remains in the stack. |

### Default Page Transition

```cpp
NavigationTransitionSpec spec = NavigationTransitionSpec::New();
spec.SetDuration(0.25f);
spec.EnterSignal().Connect(this, [](Animation& anim, View view) {
  view.SetProperty(Actor::Property::OPACITY, 0.0f);
  anim.AnimateTo(Property(view, Actor::Property::OPACITY), 1.0f);
});
spec.ExitSignal().Connect(this, [](Animation& anim, View view) {
  anim.AnimateTo(Property(view, Actor::Property::OPACITY), 0.0f);
});
spec.SnapIncomingSignal().Connect(this, [](View view) {
  view.SetProperty(Actor::Property::OPACITY, 1.0f);
});

navigator.SetTransitionSpec(spec);
navigator.ClearTransitionSpec(); // Restore the built-in page transition.
```

### Per-page Transition

```cpp
navigator.SetPageTransitionSpec(detailsPage, spec);
navigator.ClearPageTransitionSpec(detailsPage); // Remove override.
```

### Modal Transition

Modal transitions are separate from page transitions:

```cpp
navigator.SetModalTransitionSpec(modalSpec);
navigator.SetPageModalTransitionSpec(dialogContainer, modalSpec);
navigator.ClearModalTransitionSpec();
navigator.ClearPageModalTransitionSpec(dialogContainer);
```

This lets normal page navigation and modal dialog presentation use different
motion.

For a DialogContainer, the animator and snap target is its modal content. The
per-modal spec is still registered against the container, and Navigator's page
signals still identify that stack item. A separate linear scrim fade is added
to the same Animation, preserving a stationary input boundary. This also applies
to Dialog.Post and its transitionSpec option. Ordinary pages and non-container
modals continue receiving their original View. Existing callbacks must not
assume every modal target can be downcast to DialogContainer.

Scrim fading uses the resolved transition duration (0.25 seconds by default).
Longer property animations added by a callback extend the shared timeline;
completion waits for all of them. No separate ViewAnimationSpec is needed.

---

## Signals

| Signal | Description |
|---|---|
| `BackRequestedSignal()` | Emitted before automatic Back handling; any `true` result consumes Back. |
| `PageWillAppearSignal()` | Emitted before a page or modal item becomes visible. |
| `PageDidAppearSignal()` | Emitted after a page or modal item becomes visible. |
| `PageWillDisappearSignal()` | Emitted before a page or modal item is covered or removed. |
| `PageDidDisappearSignal()` | Emitted after a page or modal item is covered or removed. |
| `TransitionFinishedSignal()` | Emitted when the current transition finishes. |

```cpp
navigator.PageDidAppearSignal().Connect(
  this,
  [](Navigator navigator, View page, bool byPop) {
    // Update page state here.
  });
```

---

## Notes

- A view cannot be pushed into both the navigation stack and modal stack at the
  same time.
- Page transition settings and modal transition settings are independent.
- Prefer Dialog Post/Dismiss; manually own a DialogContainer for complex scrim composition.
- Navigator moves keyboard focus and sets the Screen Reader navigation root by default; see [Focus and Accessibility](#focus-and-accessibility).

<br/>

---

[Back to Components](Components.md)
