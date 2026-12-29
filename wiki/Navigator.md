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

Keyboard focus follows the current view, which is the top modal item, or the top page while
the modal stack is empty. Navigator takes the focus, and the role of the key-input target,
away from a view that it hides or removes, so key presses do not reach it.

### Where the Focus Goes

- **A covered view gets its focus back.** A view that is covered or removed gives up the
  focus. The View that had it is focused again when its view is current again, indicated or
  not: after a notice Dialog the user types on in the same field, whose input method opens.
  The focus callbacks of that View run again then. A date field that opens a picker in such a
  callback does not open it again: an operation that would cover the View which is just
  getting its focus back is ignored, so the user can leave the picker. Navigator does not
  recognize an operation that the callback only starts later, from a timer or when data has
  come. Such a field has to remember that its picker is open, from the moment it is shown
  until the `HiddenSignal()` of the Dialog, or `PageDidDisappearSignal()`, and to open
  nothing meanwhile.
- **A key user gets focus in every new view.** The user works with keys from the first
  key that moves the focus or presses a View (direction keys, Tab, Page Up, Page Down, Home,
  End, Space, the execution key) until the next touch in the Window. Meanwhile the view that
  becomes current gets the focus: its remembered View, or else the first View that takes
  it, also inside Views without layout such as a page created with `View::New()`.
- **It does not matter where the focus was.** The click handler may have disabled its
  button or removed the pressed item before it navigates, the page may have had no View
  that takes focus, or `Clear()` may have removed everything: the next view gets the focus.
- **Content that appears later gets the focus.** If the new view has no View that takes
  focus yet, like a list page that is still loading, Navigator looks again after every
  round of events until a View takes it. A touch, focus that anybody gives, and a view that
  handles the keys itself as the key-input target (a player page) end that. A View that only
  becomes focusable is found at the next key, touch or change of the scene. Disable the
  controls of a page that is still loading before you push the page: a View that already has
  the focus loses it when it is disabled, and does not get it back.
- **Typing is not key use.** Keys in an `InputField` or `InputEditor` do not count, also
  Return from an on-screen keyboard, and neither do keys that the application intercepts.
  Indicated focus (`ViewState::FOCUS_INDICATED`) when an operation starts counts: wheel
  navigation, or a Window without geometry hit-testing. A Navigator that is not shown sees
  no input and gives no focus, and starts anew when it is shown again.
- **A touch user gets no focus in a new view.** After a touch, the focus is released when
  its view is covered and no other View is focused, so no input method opens on its own. A
  tap whose click handler covers or removes the tapped View gives that View no focus, and a
  text field whose tap opens a Dialog gives up the keys as well.
- **What the application does is kept.** Focus that a `PageWillDisappearSignal()` or
  `PageWillAppearSignal()` callback places in the new view or outside the Navigator, or
  clears, stays, and so does focus that code sets after the call and focus outside the
  Navigator. Focus that is lost because a callback removed or disabled its View does not
  count as cleared: the new view still gets the focus.
- FocusManager decides whether focus that Navigator gives is indicated. A Window with
  independent focus follows the same rules.
- `InsertBefore()` and removing a covered item do not move focus. `Clear()` removes the
  focus with its views; a key user gets it back in the next view that is pushed.

### Dialogs and Other Navigators

- **Only a Dialog takes focus from outside.** A `DialogContainer` takes a key user's focus
  also from a View outside the Navigator, such as the header button that opened the Dialog,
  so that the keys work in it. While it has no View that takes focus yet, no View has it.
  The View outside gets the focus back when the last Dialog of a chain has left, or after
  `Clear()`, if it is still shown. A page or a plain modal View never takes focus from
  outside, and neither does a `DialogContainer` that the user cannot reach: one in a page
  that another Navigator covers, or behind the Dialog of another Navigator.
- **Several Navigators work together.** A Dialog of one Navigator can hold the focus of a
  View in another one, for example a Dialog over a tab bar and the tab's own Navigator. If
  that other Navigator shows another view by the time the Dialog leaves, that view gets the
  focus, and the covered one still remembers its View. The order of `Pop()` and `Dismiss()`
  in a click handler does not matter.
- A view that Navigator hides takes no focus: a page below the top page, a modal item
  below the top one and, while a `DialogContainer` is in the modal stack, every view below
  it. Navigator sets `ALLOW_DESCENDANT_FOCUS` and `FOCUSABLE` of such a view to false and
  writes the previous values back when the view is current again or leaves, so no focus
  request reaches a hidden page; a value that the application writes meanwhile stays. A
  view that is being covered still takes focus in `PageWillDisappearSignal()` and
  `PageWillAppearSignal()`, so a callback can choose the View that it gets back later. To
  choose the View of a revealed page, focus it in `PageWillAppearSignal()` or after `Pop()`.
- A `DialogContainer` is a focus group while it is in the modal stack, so direction keys,
  touch and focus requests stay within it and any View pushed above it, also when no View
  has focus. Views outside the Navigator stay reachable. A plain View pushed with
  `PushModal()` contains nothing: the page below it can still be touched and focused, and
  hands its focus over to the page that replaces it there. A modal item pushed above such a
  View takes the focus from that page as well, and gives it back when it leaves.

### Callbacks and Windows

- A callback can start another operation, which finishes the one that called it: a
  `PageWillAppearSignal()` handler that pushes a login page, or dismisses another Dialog.
  The first operation hands over its focus before that, so its view has the focus at
  `PageDidAppearSignal()`, and the next operation goes on from there.
- Focus cannot change while a `FocusNavigationCallback` runs: a Navigator operation called
  from one moves the focus right after it, when the events of that round are processed.
- A Window in the background has no focused View. The focus still moves with the views
  there, also while the Window is minimized: when the Window is active again, the View that
  these rules chose is focused. A Navigator that is added or shown again meanwhile knows
  neither which View had the focus nor that the user works with keys, so the views that it
  shows there get no focus.

### Keys

- A view can handle its keys itself: one of its Views, such as the root of a player page, is
  the key-input target (`Extension::FocusManager::SetKeyInputTarget()`) without the focus.
  Then Navigator focuses no other View of it, also when a `PageWillAppearSignal()` callback
  sets the target. The target loses that role when its view is covered or removed, and has
  it again when its view is current again, together with the focus of the View that had it,
  unless a View that has the focus elsewhere gets the keys by then. If it is not to handle
  the keys any more, because the film has ended behind a Dialog, focus another View of the
  page in `PageWillAppearSignal()`. Navigator does not stop the application from choosing a
  hidden View: it gets the keys until the application clears the role or the next operation
  of the Navigator releases it.
- Keys go to the View that has the focus, and on to the Views that contain it. A tap on a
  button gives it the focus, but if the tap opens a page, Navigator takes the focus away and
  no View has it there. Until a View has the focus again, Back, hot keys and all other keys
  that neither move the focus nor operate a View go on from the current view: to the
  handlers of `KeyEventSignal()` of that view (of a `DialogContainer`, first those of its
  content), then of the Navigator, of the Views that contain it and of the Window. This needs
  geometry hit-testing and does not apply to a Window with independent focus.
- A handler for Back works in every case at the Window. At the Navigator, or at a View that
  contains it, it gets no Back while no View has had the focus yet or the Navigator is
  hidden. At a page it gets Back only while that page is the current view, not under a
  Dialog: use `BackRequestedSignal()` to intercept Back for a page. An overlay that the
  application shows above the Navigator itself gets keys only if one of its Views has the
  focus or is the key-input target.

### Screen Reader

For the Screen Reader, the content of a `DialogContainer`, including a posted Dialog, is
the navigation root (the accessibility default label of its Window) while it is reported
as showing; a plain View pushed with `PushModal()` is not. Navigator hides a covered view,
and a `DialogContainer` reports its content as showing, when the transition finishes; the
Screen Reader then rebuilds its context from the new root.

By default the top page is not the navigation root, so the Screen Reader also reaches the
controls around a Navigator that does not cover its whole Window. A Navigator that covers
its Window can register its top page as the root while both are shown and no modal content
is presented; the Screen Reader then navigates only within that page
(`DALI_UI_NAVIGATOR_HAS_PAGE_ACCESSIBILITY_ROOT_SWITCH` is defined when this is available):

```cpp
navigator.SetPageAccessibilityRootEnabled(true);
```

The registration follows only this Navigator's modal stack: modal content shown in the
same Window in another way, such as a Dialog posted to another Navigator, loses the root
to a page that this Navigator registers later. Present such content through this
Navigator, or leave the registration off.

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
- Navigator moves keyboard focus by default; the top page is the Screen Reader navigation root only on request; see [Focus and Accessibility](#focus-and-accessibility).

<br/>

---

[Back to Components](Components.md)
