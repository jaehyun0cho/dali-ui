### Summary
- `FocusManager`가 "마지막으로 결정한 focus 표시 여부"를 기억합니다. 그래서 focus를 가진 View가 없을 때 code가 준 focus도, 사용자가 key로 조작하던 중이면 `FOCUS_INDICATED` 상태로 돌아옵니다.
- 대상은 `SetCurrentFocusView()`, `RequestFocus()`, `MoveFocus()`, `MoveFocusBackward()`, accessibility가 주는 focus, 그리고 Window가 입력 focus를 다시 얻을 때의 복원입니다. focus를 잃는 View가 `FOCUSED` 상태이면 지금처럼 그 View의 표시를 이어받습니다. 그 View가 아직 `FOCUSED`가 아니거나(focus가 막 옮겨지는 중) 다른 View가 key 입력을 받고 있으면 기억된 값을 이어받습니다.
- 기억된 값은 key·wheel 탐색, focus를 시작하는 key, View를 누르는 execution key(기본값 `Return`)가 켭니다. touch로 준 focus, 표시를 해제하는 touch·hover 입력, `ClearFocusIndication()`은 끕니다. `ClearFocus()`, View의 제거·비활성화, Window의 focus 상실은 값을 바꾸지 않습니다.
- execution key로 View를 누르면 다른 key와 같이 focus를 가진 View가 `FOCUS_INDICATED`가 됩니다. `ClickedSignal()`보다 먼저 표시하므로 click handler가 code로 준 focus도 표시됩니다.
- independent focus Window와 나머지 Window는 focus 표시를 따로 가집니다. 한쪽의 `ClearFocusIndication()`이나 입력 focus의 복귀가 다른 쪽의 표시를 바꾸지 않습니다.
- 새 API는 없고 export되는 symbol도 그대로입니다. 최종 결정은 지금처럼 focus indication policy가 합니다. 이전 규칙이 필요한 product는 policy로 유지할 수 있습니다(Examples).
- 달라지는 동작: focus를 지웠다가 다시 주는 것으로 indicator를 없애던 app은 `ClearFocusIndication()`을 불러야 합니다. Window가 입력 focus를 다시 얻을 때 복원되는 focus도, key로 조작하던 중이었다면 표시됩니다. code로 focus를 받은 button을 OK로 누르면 indicator가 보입니다.
- 한계: 일반 Window들은 focus를 하나 공유하므로, touch가 focus를 옮겨도 다른 일반 Window에서 focus를 잃는 View가 표시되어 있으면 그 표시를 이어받는 기존 규칙은 그대로입니다. `SetClearFocusIndicationOnTouch(false)`이면 입력 focus가 없는 Window에서 touch로 저장된 focus는 기억된 값을 이어받습니다.
- 정하지 않은 것: background Window의 touch가 foreground의 indicator를 끄는지는 이 PR에서 바꾸지 않습니다(`todo-items/focus-manager-policy-followups.md` 6번 항목).

### Why
- 지금까지 code가 준 focus(`FocusDevice::PROGRAMMATIC`)의 표시는 "focus를 잃는 View가 `FOCUS_INDICATED`인가"로만 정해졌습니다. 그런 View가 없으면 항상 표시하지 않아서, 사용자가 key로 조작하고 있어도 focus가 한 번 비었다가 다시 주어지면 focus indicator가 사라졌습니다. 페이지 전환에서 focus를 지웠다가 되돌리는 component가 그 예입니다.
- View의 상태 대신 `FocusManager`의 결정을 기억합니다. 마지막으로 `FOCUSED`였던 View의 상태를 기억하면, `Extension::FocusManager::SetKeyInputTarget()`으로 key 입력만 받던 View가 중간에 끼었을 때 key로 조작 중인데도 표시가 끊깁니다.
- 기억하는 범위는 focus가 실제로 나뉘는 범위와 같습니다. independent focus가 아닌 Window들은 focus를 하나 공유하므로 값도 하나를 공유하고, independent focus Window는 각자 하나를 가집니다. independent focus Window의 View는 다른 Window로 focus가 옮겨 가도 그 Window 안에서 focus를 유지하므로, 다른 Window가 이어받을 "focus를 잃는 View"가 아닙니다.
- touch와 hover는 입력이 들어온 Window에 자신의 focus View가 없으면 기억된 값을 끕니다. 그렇지 않으면 입력 focus가 없는 Window에서 touch로 받은 focus가, 그 Window가 입력 focus를 얻을 때 key로 준 것처럼 표시됩니다.
- execution key는 눌린 View가 소비해서 `FocusManager::OnKeyEvent()`까지 오지 않습니다. 그래서 OK만 누르는 사용자는 key로 조작하고 있는데도 focus 표시가 없었고, 그 뒤에 code가 준 focus도 표시되지 않았습니다.
- key 처리의 끝에는 "focus를 줄 View를 찾지 못한 key는 다음에 code가 주는 focus를 표시하게 한다"는 규칙이 있습니다. 그 key를 처리하는 동안 policy가 표시를 거절했거나 callback이 `ClearFocusIndication()`을 불렀다면, 이어서 callback이 focus를 지웠더라도 이 규칙을 적용하지 않습니다. 적용하면 이미 내려진 결정을 덮어씁니다.
- key로 입력 필드를 벗어날 때 그 필드가 focus를 잃는 callback에서 Dialog를 띄우면(입력값 검사), Dialog의 button에 표시 없는 focus가 갔습니다. 그 순간 `FocusManager`가 focus를 옮기던 View가 아직 `FOCUSED`가 아니어서 이어받을 표시가 없었기 때문입니다. 이때도 기억된 값을 씁니다.
- 스위치는 두지 않았습니다. 기존 focus indication policy로 이전 규칙을 유지할 수 있기 때문입니다.

### Changes
- `focus-manager-impl.h/.cpp`: `mFocusIndicationRemembered`, `IndependentFocusState::focusIndicationRemembered`, private 함수 `GetIndicationSource()`, `RememberFocusIndication()`, `IsFocusIndicationRemembered()`, non-virtual 함수 `IndicateFocusByKey()`를 추가합니다. 모두 export되지 않는 내부 class에 있습니다.
- 기록하는 곳은 `DoSetCurrentFocusView()`의 policy 결과, `SetFocusIndicated()`, `ClearFocusIndication()` 두 형태입니다. 읽는 곳은 `DoSetCurrentFocusView()` 하나이며, device가 `PROGRAMMATIC`이고 표시를 이어받을 View가 없을 때만 제안값으로 씁니다.
- `interactive-trait-impl.cpp`: `HandleKeyPressed()`가 눌림을 기록한 다음 `IndicateFocusByKey()`를 부릅니다. 표시 변경의 callback이 focus를 가져가면 기존 규칙대로 눌림이 끝나게 하려고 눌림 다음에 부릅니다.
- `GetIndicationSource()`는 `FOCUSED` 상태인 focus View만 돌려줍니다. 전역 focus가 다른 independent focus Window의 View이면 빈 View를 돌려줍니다. `ClearFocusIndication()`은 focus를 가진 View가 independent focus Window에 있으면 나머지 Window들의 값을 그대로 둡니다.
- `OnKeyEvent()`: 그 key에 대해 표시가 결정되지 않았고 그 범위에 focus가 없을 때만 기억된 값을 켭니다. touch DOWN(`SetClearFocusIndicationOnTouch`)과 hover(`SetClearFocusIndicationOnHover`)는 자신의 focus View가 없는 Window에 들어오면 값을 끕니다.
- `SetIndependentFocusEnabled()`: 켤 때 공용 값을 복사하고, 입력 focus를 가진 Window에서 끌 때 그 Window의 값을 넘겨줍니다.
- focus indication policy: 이어받을 View가 없는 `PROGRAMMATIC` focus에서 `IsFocusIndicationProposed()`가 기억된 값이 됩니다. `IsPreviousFocusIndicated()`의 의미는 그대로입니다.
- 문서: `focus-manager.h`, `focus-indication-policy.h`, `wiki/Focus-&-Key.md`와 KR, manual test `tc-29` 설명을 고칩니다.
- UTC: `utc-Dali-FocusManager.cpp`에 26개, `utc-Dali-IndependentFocus.cpp`에 9개를 추가합니다.

### Examples
```cpp
FocusManager focusManager = FocusManager::Get();

// 사용자가 key로 focus를 옮긴 뒤 (focus를 가진 View는 FOCUS_INDICATED)
focusManager.ClearFocus();
focusManager.SetCurrentFocusView(view); // 이전: 표시 없음. 이제: FOCUS_INDICATED

// 표시를 끝내려면
focusManager.ClearFocusIndication();
focusManager.ClearFocus();
focusManager.SetCurrentFocusView(view); // 표시 없음. 기본 정책에서는 key나 wheel 입력이 다시 focus를 표시할 때까지 유지됩니다.
```

```cpp
focusManager.SetCurrentFocusView(button); // code가 준 focus: 표시 없음

// 사용자가 OK(Return)를 누릅니다.
// 이전: button은 FOCUS_INDICATED가 아니고, click handler가 code로 준 focus도 표시되지 않습니다.
// 이제: Return DOWN에서 button이 FOCUS_INDICATED가 되고, click handler가 준 focus도 표시됩니다.
```

code가 준 focus에 이전 규칙을 그대로 쓰려는 product는 focus indication policy를 둡니다. execution key로 View를 누를 때 표시하는 동작은 그대로 남습니다.
```cpp
// code가 준 focus는 focus를 잃는 View가 표시되어 있을 때만 표시합니다.
bool FollowPreviousViewOnly(const Extension::FocusIndicationContext& context)
{
  if(context.GetDevice() == FocusDevice::PROGRAMMATIC)
  {
    return context.IsPreviousFocusIndicated();
  }
  return context.IsFocusIndicationProposed();
}

GetImpl(config).SetFocusIndicationPolicy(&FollowPreviousViewOnly);
```

### Verification
- 이 branch만 upstream devel `7e78e959` 위에서 `-O0 -Werror=shadow`로 빌드하고, UTC를 이름으로 한 건씩 별도 process로 실행했습니다. 884건이 모두 통과했습니다.
  - focus·key: `utc-Dali-FocusManager.cpp`, `utc-Dali-IndependentFocus.cpp`, InteractiveTrait, InteractiveView, SelectableTrait, UiConfig, `utc-Dali-View.cpp`의 key·focus 20건, 합계 323건
  - key를 보내는 다른 파일: Builder, StateEffect, ViewState, ScrollView, RecyclerView, InputField, InputEditor 387건
  - components: Navigator, Dialog 5개 파일, Switch 174건
- 첫 commit 다음에 더한 commit 4개의 새 UTC 22개 중 19개는 해당 commit 전의 library에서 실패하고, 3개는 "바뀌지 않아야 한다"를 확인하는 case입니다.
- 이 branch가 library에 추가하거나 바꾼 실행 줄 61개를 UTC가 모두 실행합니다(gcov 100%).
- 확인하지 못한 것: 실기기 동작, 실제 window manager가 touch와 focus 변경을 전달하는 순서, 최신 dali-core·dali-adaptor와 함께 한 build, 이 PC에서 변경 전에도 crash하는 `utc-Dali-WidgetView-internal.cpp` 42건입니다. 이 PC에 설치된 core·adaptor 버전에 맞추려고, 이 PR과 무관한 파일 4개(`build/tizen/dali-ui-foundation/CMakeLists.txt`, `web-request.h/.cpp`, `utc-Dali-WebView.cpp`)는 이전 내용으로 두고 빌드했습니다.

🤖 Generated with [Claude Code](https://claude.com/claude-code)
