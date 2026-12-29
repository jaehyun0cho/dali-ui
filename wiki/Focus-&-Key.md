[→ 한국어 문서](https://github.sec.samsung.net/NUI/dali-ui/wiki/Focus-&-Key-(kr))

## Overview

DALi UI provides a focus management system built around two core concepts:

- **FocusManager** — a singleton that controls which View currently has focus
- **View signals** — per-view callbacks for key events, focus changes, and state transitions

Views must have focus to receive key events.

<br/>

## Focus Eligibility

A View can receive focus only when the focus system can resolve it as a valid focus target:

1. The View must be initialized.
2. The View must be attached to the View tree / scene.
3. The View must be visible.
4. The View must be enabled.
5. The View must be focusable. `View` is **not focusable by default**, so call `SetFocusable(true)` unless the View type enables it for you.
6. None of its ancestors may block descendant focus with `SetDescendantFocusBlocked(true)`.

```cpp
View button = View::New()
  .SetFocusable(true);

scene.Add(button);
FocusManager::Get().RequestFocus(button);
```

> [!IMPORTANT]
> For focus performance, mark containers that never contain focusable descendants with `SetDescendantFocusBlocked(true)`. This lets focus search skip the whole subtree instead of scanning children that cannot receive focus.

> [!NOTE]
> Some Views are focusable by default, such as `InteractiveView` and `InputField`. Calling `AsInteractive()` on a plain View also enables focusable automatically.

### Blocking descendant focus

`SetDescendantFocusBlocked(true)` prevents every descendant of a View from receiving focus:

```cpp
container.SetDescendantFocusBlocked(true);
```

Use this when a subtree is decorative or known not to contain focusable Views. `RequestFocus()`, `SetCurrentFocusView()`, and focus navigation reject descendants under such an ancestor.

<br/>

## Moving Focus

### Programmatic Focus

```cpp
auto focusMgr = FocusManager::Get();

// Set focus directly to one specific View
focusMgr.SetCurrentFocusView(button);

// Or, request focus with child delegation
focusMgr.RequestFocus(containerOrButton);

// Query the currently focused View
View focused = focusMgr.GetCurrentFocusView();

// Clear the global focus (independent focus in other Windows is preserved)
focusMgr.ClearFocus();
```

Focus that code sets does not decide by itself whether focus is shown. If a View is focused,
the new View takes over its `FOCUS_INDICATED` state. If no View has the `FOCUSED` state,
because none is focused, another View gets the key input, or focus is just moving to another
View, the new View takes over the focus indication that FocusManager decided last. So focus
that a callback moves on while the user leaves a View with a key is shown as well, for
example on the button of a message that a text field opens. Key and wheel navigation, a key
that starts focus and the execution key that presses a View turn that remembered indication
on; focus that touch gives, touch or hover input that clears focus indication, and
`ClearFocusIndication()` turn it off, also in a Window that has no focused View of its own.
So focus that was cleared, or whose View was removed, disabled or, in a Window with
independent focus, hidden, comes back indicated while the user navigates with keys, and
without indication after touch input that clears focus indication. The focus that a Window
gets back when it regains input focus follows the same rule.

The execution key that presses a View is key input like the others: it also indicates the
View that is focused, before the View's `ClickedSignal()` is emitted. A button whose focus
came from code therefore shows the focus from the first press, and focus that its click
handler gives to another View is indicated as well.

### SetCurrentFocusView vs RequestFocus

Use `RequestFocus()` for normal application focus requests. It resolves the request like below:

1. The target View receives a focus request.
2. Layout classes may delegate the request to an eligible focusable descendant.
3. The resolved View is committed as the current focus.
4. The request fails if the target or resolved candidate is blocked, not on scene, disabled, invisible, or not focusable.

Use `SetCurrentFocusView()` when you intentionally want to focus exactly that View with no child delegation. If the View itself is not focusable, the call fails even if it has focusable children.

Once focus application begins, focus notification callbacks may request another
View, clear focus, or remove the target. `SetCurrentFocusView()` and
`RequestFocus()` still return `true` for the accepted request and preserve the
callback's result. A successful return does not guarantee that the requested
View remains focused; use `GetCurrentFocusView(window)` to inspect the result.
Requests rejected by target validation still return `false`.

```cpp
// Delegates to the first focusable child if layout itself is not focusable.
focusMgr.RequestFocus(layout);
```
```cpp
// Tries to focus layout itself. Does not delegate to children.
focusMgr.SetCurrentFocusView(layout);
```

<br/>

### Independent Focus in an Inactive Window

By default, a request in an inactive Window only stores a target for later
activation. When the Window gains focus, the stored target takes focus only if
it and its ancestors are visible; otherwise no View of the Window is focused.
Explicitly enable independent focus to apply actual focus in that Window while
keeping the active Window's View focused:

```cpp
subWindow.SetAcceptFocus(false); // Apply before showing the subwindow.
focusMgr.SetIndependentFocusEnabled(subWindow, true);
focusMgr.SetCurrentFocusView(subView);

View primary = focusMgr.GetCurrentFocusView();           // mainView
View mainActual = focusMgr.GetCurrentFocusView(mainWindow); // mainView
View subActual = focusMgr.GetCurrentFocusView(subWindow); // subView
```

The Window must be visible and the View must meet normal eligibility rules.
Enabling alone does not apply a stored target. The option defaults to false;
query it with `IsIndependentFocusEnabled(window)`. Both Views keep their
`FOCUSED` state, and adding subView does not send mainView a focus-loss signal.
This changes logical focus; it does not activate the Window or grab native keys.

Keys are routed by the delivering SceneHolder to that Window's key target.
A nonzero event Window ID must match its native ID; ID 0 uses the delivering
SceneHolder. Unconsumed keys bubble within that Window only, and unconsumed
directional keys navigate there. A View that consumes a key also stops navigation.

The Window also has its own focus indication. It starts with what the other
Windows remembered when the option is enabled. After that, key and touch input
in the independent Window does not show or hide the focus in the other Windows,
and the other way round. Focus that code sets in an ordinary Window, or that an
ordinary Window gets back with input focus, does not take over the indication
of the independent Window's View. `ClearFocusIndication()` without a Window
clears the indication of the global focus; if that View belongs to the
independent Window, the other Windows keep what they remembered.

Use `MoveFocus(window, direction)`, `MoveFocusBackward(window)`,
`ClearFocusIndication(window)`, and `ClearFocus(window)` for scoped operations.
`MoveFocusBackward(window)` selects the most recent valid history entry that
differs from the current navigation target. An ordinary inactive Window only
updates its stored target; repeated calls walk backward one step at a time.
When no current navigation target exists, it restores the most recent valid
entry even if the history contains only one entry. `ClearFocus(window)` removes
actual focus and the stored target but retains history for a later explicit
`MoveFocusBackward(window)`. If no valid destination exists, actual focus and
the stored target remain unchanged.
Hiding the independent Window, disabling its option, or invalidating its target
clears its actual focus without clearing mainView. A new explicit request is
required after hiding or enabling it. `SetCurrentFocusView()` can apply focus
while the Window, target View, or an ancestor is hidden, and showing them preserves
that focus. Native activation promotes an already focused
independent View to the global role without repeating its focus loss/gain.
InputField, InputEditor and custom IME sessions are outside this feature's scope.

Global `FocusChangedSignal()` reports changes to the global target. To observe
actual focus changes within each Window, connect the new scoped signal:

```cpp
focusMgr.WindowFocusChangedSignal().Connect(&tracker,
  [](Window window, View previous, View current) {
    // Actual focus changed within window.
  });
```

See the [focus-key-grab sample](../samples/focus-key-grab/README.md) for
controls, expected device logs and matching library/sample builds.

<br/>

### Directional Focus

The framework automatically moves focus when the user presses arrow keys. You can also trigger it in code:

```cpp
focusMgr.MoveFocus(FocusDirection::RIGHT);
focusMgr.MoveFocus(FocusDirection::DOWN);
focusMgr.MoveFocusBackward();  // Return to the previously focused View
```

Available directions: `LEFT`, `RIGHT`, `UP`, `DOWN`, `PAGE_UP`, `PAGE_DOWN`, `FORWARD`, `BACKWARD`, `CLOCKWISE`, `COUNTER_CLOCKWISE`.

<br/>

### Explicit Focus Neighbors

You can wire up directional focus relationships between specific Views:

```cpp
viewA.SetRightFocusableView(viewB);
viewB.SetLeftFocusableView(viewA);
viewA.SetForwardFocusableView(next);
next.SetBackwardFocusableView(viewA);
```

Available setters: `SetLeftFocusableView`, `SetRightFocusableView`, `SetUpFocusableView`, `SetDownFocusableView`, `SetClockwiseFocusableView`, `SetCounterClockwiseFocusableView`, `SetForwardFocusableView`, `SetBackwardFocusableView`.

<br/>

### Focus Groups

```cpp
focusMgr.SetAsFocusGroup(container, true);  // Contain focus within this subtree
```

A focus group is a containment boundary for user-initiated navigation. Candidates
from View policies, explicit neighbors, the application fallback, and the default
finder must remain in the nearest focus group's subtree. The focus group View's
own local policy is included, but policies above it are not.

`RequestFocus()` and `SetCurrentFocusView()` are explicit programmatic operations,
so they may leave a focus group. This allows an application to close a dialog or
popup and restore focus elsewhere without a separate escape API.

Navigator makes a `DialogContainer` a focus group while the container is in its modal
stack. Meanwhile the pages and modal content below it take no focus, and neither does any
page or modal item that Navigator hides: Navigator applies
`SetAllowDescendantFocusEnabled(false)` and `SetFocusable(false)` to them, so
`RequestFocus()` and `SetCurrentFocusView()` are rejected there as well; see [Navigator](https://github.sec.samsung.net/NUI/dali-ui/wiki/Navigator#focus-and-accessibility).

<br/>

## Handling Key Events

A focused key target emits `KeyEventSignal` for key presses/releases delivered
to its Window. Return `true` to consume the event, stopping parent propagation
and directional navigation.

Using a member function:

```cpp
class MyController : public ConnectionTracker
{
public:
  void SetupKeyHandler(View view)
  {
    view.SetFocusable(true);
    view.KeyEventSignal().Connect(this, &MyController::OnKeyEvent);
  }

private:
  bool OnKeyEvent(View view, const KeyEvent& event)
  {
    if(event.GetState() == KeyEvent::State::DOWN)
    {
      if(event.GetKeyName() == "Return")
      {
        // Handle Enter key
        return true;  // consumed
      }
    }
    return false;  // let the event propagate
  }
};
```

The same can be written concisely with a lambda:

```cpp
view.KeyEventSignal().Connect(&tracker, [](View view, const KeyEvent& event) -> bool {
  if(event.GetState() == KeyEvent::State::DOWN)
  {
    if(event.GetKeyName() == "Return")
    {
      // Handle Enter key
      return true;  // consumed
    }
  }
  return false;  // let the event propagate
});
```

<br/>

## Reacting to Focus Changes

### Per-View Signal

```cpp
view.FocusChangedSignal().Connect(&tracker, [](View view, bool focused) {
  if(focused)
  {
    // View just gained focus
  }
  else
  {
    // View just lost focus
  }
});
```

<br/>

### Global Signal (FocusManager)

```cpp
focusMgr.FocusChangedSignal().Connect(&tracker, [](View oldFocus, View newFocus) {
  // Focus moved from oldFocus to newFocus
});
```

<br/>

### Custom Focus Navigation

Choose the narrowest extension point that owns the rule:

| Requirement | API | Scope and priority |
|---|---|---|
| A fixed relationship between a few Views | Directional neighbor setters | After local View policies |
| Policy for an existing container instance | `View::SetFocusNavigationCallback()` | That container's subtree |
| Policy implemented by a custom View class | `ViewImpl::OnFocusNavigationRequested()` | That View type; used only when no callback is set on the instance |
| Application-wide algorithm or initial focus selection | `FocusManager::SetFocusNavigationFallback()` | After local policies and explicit neighbors, before `FocusFinder` |
| Ordinary geometric or linear navigation | Framework `FocusFinder` | Final fallback |

Both View-local and application callbacks use this signature:

```cpp
void GetNextFocusableView(
  View current,
  FocusNavigationContext context,
  FocusNavigationResult& result);
```

`FocusNavigationResult` borrows framework-owned stack storage. Do not retain its
address or reference after the callback. It cannot be constructed, copied or moved
by applications. The initial decision is `NOT_HANDLED`; leaving it unchanged
continues to the next policy. Its methods record decisions without moving focus:

- `NotHandled()` continues to the next policy.
- `MoveTo(view)` stops policy lookup and asks the framework to validate, resolve,
  and focus that candidate. An invalid candidate fails the request; it does not
  silently fall through.
- `Stay()` consumes the request without moving focus. `MoveFocus()` consequently
  returns `false`.

The immutable context exposes direction, device category, device name, original
`InputEvent`, source `Window`, and the nearest focus group. Policies must write the supplied
result and must not call focus-changing or navigation APIs recursively.

#### Container policy

```cpp
void NavigatePanel(View current, FocusNavigationContext context,
  FocusNavigationResult& result)
{
  if(context.GetDirection() == FocusDirection::RIGHT)
  {
    if(View candidate = FindCustomRightTarget(current))
    {
      result.MoveTo(candidate);
      return;
    }
    result.Stay();
    return;
  }
  result.NotHandled();
}

panel.SetFocusNavigationCallback(FocusNavigationCallback::New(&NavigatePanel));
```

Setting a callback replaces the instance's virtual policy; passing an empty
callback restores the virtual policy. The callback does not retain its target,
so clear it before a member-function target is destroyed.

#### Application fallback and initial focus

```cpp
class ApplicationNavigation
{
public:
  void GetNextFocusableView(
    View current,
    FocusNavigationContext context,
    FocusNavigationResult& result)
  {
    if(!current)
    {
      result.MoveTo(FindEntryView(context.GetWindow()));
      return;
    }

    if(View candidate = FindApplicationCandidate(current, context))
    {
      result.MoveTo(candidate);
      return;
    }
    result.NotHandled();
  }
};

manager.SetFocusNavigationFallback(
  FocusNavigationCallback::New(&algorithm, &ApplicationNavigation::GetNextFocusableView));
```

Only one application fallback is stored. A new callback replaces it and an
empty callback clears it. It is invoked even when the framework default
algorithm is disabled. With no current focus, it runs first once a navigation
Window has been determined; if it leaves the result unhandled, the default finder
runs when enabled. Programmatic `MoveFocus()` uses the current focus Window or
the last focused Window. If neither is available, the request fails without
invoking the fallback. Input-driven navigation can instead use its source
Window.

The complete priority is:

1. Local policy on each containing View, from nearest to outermost, including
   the nearest focus group View.
2. Explicit directional neighbor.
3. Application fallback.
4. Framework `FocusFinder`.

`OnFocusRequested()` serves a different purpose: after a policy selects a
container with `MoveTo()`, it resolves that container to the actual focusable
View. It is not a navigation-algorithm extension point.

#### Migrating from dali-toolkit

Replace `DevelKeyboardFocusManager::CustomAlgorithmInterface` as follows:

- Move component- or region-specific rules to the owning container callback or
  `OnFocusNavigationRequested()` override.
- Register application-wide rules with `SetFocusNavigationFallback()`.
- Handle an empty `current` in the same fallback to select initial focus.
- Call `result.Stay()` to stop default navigation, or `result.NotHandled()` to delegate.

Unlike the old raw algorithm pointer, the callback object is owned by the
manager, provides input/window/scope context, and produces an explicit result.
The callback's member-function target still remains caller-owned.

<br/>

## InteractiveView: Clicked & LongPressed signals from Keys

`InteractiveView` converts key events into high-level interactions (click, long-press, pressed state). It is focusable by default and provides `ClickedSignal`, `LongPressedSignal`, and other signals directly:

```cpp
InteractiveView view = InteractiveView::New();

// Control when key-click fires
view.SetKeyClickPolicy(KeyClickPolicy::ON_PRESS);    // Fire Clicked signal on key-down

// Clicked signal — fires on Enter/Return key release (by default)
view.ClickedSignal().Connect(&tracker, [](View v, const InputEvent& event) {
  // Clicked (via touch tap or execution key Enter)
});
```

A press starts with a key that goes down while the View has the focus. If the focus moves to a
View while the execution key is held down, for example because the key opened a page, the
repeated events of that key press nothing there until the key has been released. This needs a
platform that marks repeated events (`KeyEvent::IsRepeat()`).

Long-press handling is enabled by default. Use `SetLongPressEnabled(false)` to pause both touch
and key `LongPressedSignal` delivery without disconnecting handlers; `SetClickable()` continues to
control tap/click independently.

<br/>

### Making a Plain View Interactive

Even without `InteractiveView`, you can give any `View` the same interaction capabilities by calling `AsInteractive()`. This also enables focusable automatically:

```cpp
View view = View::New();
InteractiveTrait interactive = view.AsInteractive();
interactive.ClickedSignal().Connect(&tracker, [](View v, const InputEvent& event) {
  // Clicked (via touch tap or execution key Enter)
});
```

If no configuration is needed, simply call `view.AsInteractive()` and ignore the returned trait.

<br/>

### Global Defaults via UiConfig

`UiConfig` allows you to set default behavior for all interactive views:

| Setting | Description |
|---|---|
| `SetKeyClickPolicy` | Default key-click timing (ON_RELEASE / ON_PRESS / DISABLED) |
| `SetExecutionKeyPredicate` | Function that determines which keys trigger clicked/long-pressed execution (default: "Return") |
| `SetLongPressKeyEventMinimumCount` | Minimum number of consecutive key-pressed events, including the initial key down, required to recognize a key long-press |

```cpp
bool MyKeyPredicate(const Dali::String& keyName)
{
  return keyName == "Return" || keyName == "KP_Enter";
}

UiConfig config = UiConfig::New();
config.SetKeyClickPolicy(KeyClickPolicy::ON_RELEASE);   // Fire clicked signal when the key is released
config.SetExecutionKeyPredicate(MyKeyPredicate);        // Treat Return and KP_Enter as click keys
config.SetLongPressKeyEventMinimumCount(3);             // Recognize as long-press when 3+ consecutive key-pressed events are detected
config.Apply();
```

> [!WARNING]
> `SetExecutionKeyPredicate` only accepts a plain function pointer (no capturing lambdas). Pass `nullptr` to restore the default ("Return").

<br/>

---

[← Back to list](https://github.sec.samsung.net/NUI/dali-ui/wiki#development-guides)
