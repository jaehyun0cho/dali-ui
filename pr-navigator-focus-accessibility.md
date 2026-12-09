### Summary
- Navigator가 `Push`/`Pop`/`PushModal`/`PopModal` 전환 때 키보드 포커스와 screen reader 탐색 범위(accessibility default label)를 기본으로 처리합니다. 이전 문서에서는 앱의 책임이었습니다.
- 나가는 view 안의 포커스가 표시된 상태(`ViewState::FOCUS_INDICATED`)이면 `PageWillAppearSignal()` 뒤에 새 current view로 옮깁니다. 대상 순서는 가려질 때 포커스를 가졌던 View → `RequestFocus()` → `ClearFocus()`입니다. 표시되지 않은 포커스는 해제하고, 탭의 click handler가 시작한 전환은 손가락을 뗄 때의 터치 포커스를 취소합니다.
- DialogContainer는 모달 스택에 있는 동안 focus group이 되고, 그 아래 페이지와 모달은 포커스를 받지 않습니다.
- 모달이 없으면 최상위 페이지가, DialogContainer content(Post한 Dialog 포함)가 표시 중이면 그 content가 default label이 됩니다. 창 일부만 덮는 Navigator는 `SetPageAccessibilityRootEnabled(false)`로 페이지 등록을 끕니다.
- 두 번째 commit은 전환 중이거나 Dialog가 post된 Navigator가 소멸할 때 abort하던 기존 버그를 고칩니다.
- 세 번째 commit: 애니메이션 전환 동안 Navigator 안의 View는 터치와 키 입력을 받지 않고, Navigator가 터치를 직접 받아 뒤의 View로 넘기지 않습니다. `DISPATCH_KEY_EVENTS=false`는 이제 key를 버리지 않고 Window `KeyEventSignal`로 넘깁니다. 그래서 전환 중에도 Back 처리에서 `NavigateBack()`을 연속으로 부를 수 있습니다.
- 세 번째 commit: 가려지는 view는 전환이 끝날 때 숨깁니다. 그래서 기본 `Push`에서는 새 페이지가 이전 페이지 위로 fade in됩니다. 나가는 view는 전환 동안 포커스를 받지 않습니다. DialogContainer는 자신을 보여 주는 전환이 끝난 뒤에 표시 중으로 알리므로, screen reader는 전환이 끝난 뒤 읽기 시작합니다.
- 검증:
  - clang-format 변경은 0입니다. 로컬 Debug 빌드에서 수정 영역 UTC 파일의 모든 케이스를 이름으로 하나씩 실행해 모두 통과했습니다. components Navigator·NavigatorFocusAccessibility·DialogContainer·DialogPresentation 164개, foundation View·FocusManager·IndependentFocus 473개입니다.
  - 새 AT-SPI capture suite 3개는 이 PC에서 link가 되지 않아 실행하지 못했습니다. 전체 suite는 실행하지 않았습니다.

### Changes
- `navigator-impl.cpp/.h`:
  - 첫 commit: `TransferFocus()`, `CancelTouchFocus()` 호출, focus group과 가려진 항목의 `ALLOW_DESCENDANT_FOCUS`/`FOCUSABLE` 일시 변경·복원(`SyncInertItems()`), 페이지 default label(`SyncPageAccessibilityRoot()`)
  - 세 번째 commit: 전환 동안 자식 `SENSITIVE`/`DISPATCH_KEY_EVENTS` 끄기, Navigator `SetTouchPropagationBlocked(true)`, 가려진 항목 표시 유지(`UpdateVisibility()`), 나가는 항목 포커스 차단, DialogContainer showing 보류·해제
- `dialog-presentation-session.h`: 새 상태는 내부 `NavigatorModalData`에 둡니다. export 클래스에는 virtual과 데이터 멤버를 추가하지 않습니다.
- 새 공개 API(`@SINCE_3_0.4`): `Navigator::SetPageAccessibilityRootEnabled()`, `IsPageAccessibilityRootEnabled()`, macro `DALI_UI_NAVIGATOR_HAS_PAGE_ACCESSIBILITY_ROOT_SWITCH`
- 새 Extension/Integration API(`@SINCE_3_0.4`): `Extension::View::RegisterAccessibilityDefaultLabel()`/`UnregisterAccessibilityDefaultLabel()`, `Extension::FocusManager::CancelTouchFocus()`, `DialogContainerImpl::SetAccessibilityShowingHeld()`(non-virtual)
- foundation:
  - `NotifyAccessibilityShowingChanged()`가 modal View를 default label로 등록·해제합니다.
  - 하이라이트된 View가 숨겨지면 SHOWING=false를 보냅니다.
  - `KeyInputFocusManager`는 `DISPATCH_KEY_EVENTS=false`일 때 key를 소비하지 않습니다.
- 두 번째 commit `navigator-impl.cpp`: `OnDestroy()`는 `Adaptor::IsAvailable()`일 때만 전환을 멈추고 복원하며, 세션을 완료하기 전에 managed container를 `Unparent()`합니다.
- 문서: Navigator·DialogContainer·View header, wiki Navigator/Dialog/Accessibility/Focus-&-Key(EN/KR), `docs/focus-navigation-refactoring.md`
- 샘플 `navigator`와 manual test `tc-dialog-basics`: 페이지 등록을 끕니다. manual test에는 포커스 확인 단계 7~9를 추가했습니다.
- 테스트:
  - 첫 commit: `utc-Dali-NavigatorFocusAccessibility.cpp` 신규 35개 외 11개 추가, `UtcDaliDialogPresentationFocusParity` 갱신
  - 두 번째 commit: 회귀 4개
  - 세 번째 commit: 22개(components 18, foundation 1, capture suite 3)

### Examples
```cpp
// 앱 코드 없이: 표시된 포커스(방향키로 옮긴 포커스)가 전환을 따라갑니다.
navigator.Push(detailPage); // detailPage에 RequestFocus()
navigator.Pop();            // Push() 전에 포커스를 가졌던 View로 복원

dialog.Post(navigator);     // Dialog content로 포커스 이동, 아래 페이지는 포커스를 받지 않음,
                            // enter 전환이 끝나면 content가 screen reader 탐색 범위가 됨
dialog.Dismiss();           // Post() 전에 포커스를 가졌던 View로 복원

// 창 일부만 덮는 Navigator: 주변 View를 screen reader가 계속 탐색할 수 있게 합니다.
#ifdef DALI_UI_NAVIGATOR_HAS_PAGE_ACCESSIBILITY_ROOT_SWITCH
navigator.SetPageAccessibilityRootEnabled(false);
#endif

// click handler에서 View를 숨기거나 가리는 component: 손가락을 뗄 때의 터치 포커스를 취소합니다.
Dali::Ui::Extension::FocusManager::CancelTouchFocus(panel);

// 전환 중에도 Back이 동작하게 하려면 Window의 KeyEventSignal에서 처리합니다.
// 포커스가 Navigator 안에 있는 동안에는 전환 중 어떤 View의 KeyEventSignal도 key를 받지 않습니다.
window.KeyEventSignal().Connect(this, &App::OnKeyEvent);
void App::OnKeyEvent(const Dali::KeyEvent& event)
{
  if(event.GetState() == Dali::KeyEvent::DOWN && Dali::IsKey(event, Dali::DALI_KEY_BACK))
  {
    mNavigator.NavigateBack(); // 진행 중인 전환을 바로 끝내고 다음 전환을 시작
  }
}
```

🤖 Generated with [Claude Code](https://claude.com/claude-code)
