### Summary
- Navigator가 `Push`/`Pop`/`PushModal`/`PopModal` 전환 때 키보드 포커스와 screen reader 탐색 범위(accessibility default label)를 기본으로 처리합니다. 이전 문서에서는 앱의 책임이었습니다.
- 나가는 view 안의 포커스가 표시된 상태(`ViewState::FOCUS_INDICATED`)이면 `PageWillAppearSignal()` 뒤에 새 current view로 옮깁니다. 대상 순서는 가려질 때 포커스를 가졌던 View → `RequestFocus()` → `ClearFocus()`입니다. 표시되지 않은 포커스는 해제하고, 탭의 click handler가 시작한 전환은 손가락을 뗄 때의 터치 포커스를 취소합니다. DialogContainer는 모달 스택에 있는 동안 focus group이 되고, 그 아래 페이지와 모달은 포커스를 받지 않습니다.
- 모달이 없으면 최상위 페이지가, DialogContainer content(Post한 Dialog 포함)가 표시 중이면 그 content가 default label이 됩니다. 창 일부만 덮는 Navigator는 `SetPageAccessibilityRootEnabled(false)`로 페이지 등록을 끕니다.
- 애니메이션 전환 동안 Navigator 안의 View는 터치와 키 입력을 받지 않고, Navigator가 터치를 직접 받아 뒤의 View로 넘기지 않습니다. `DISPATCH_KEY_EVENTS=false`는 이제 key를 버리지 않고 Window `KeyEventSignal`로 넘깁니다. 그래서 전환 중에도 Back 처리에서 `NavigateBack()`을 연속으로 부를 수 있습니다.
- 가려지는 view는 전환이 끝날 때 숨깁니다. 그래서 기본 `Push`에서는 새 페이지가 이전 페이지 위로 fade in됩니다. 나가는 view는 전환 동안 포커스를 받지 않습니다. DialogContainer는 자신을 보여 주는 전환이 끝난 뒤에 표시 중으로 알리므로, screen reader는 전환이 끝난 뒤 읽기 시작합니다.
- 여덟 번째 commit: 포커스를 받을 View가 없는 view가 current가 되어 Navigator가 지운 포커스를, 가려졌던 view가 다시 current가 될 때 Window에 포커스가 없으면 같은 순서로 되돌립니다. `Push`/`Pop` 문서는 복원을 약속하는데 이 경우에는 돌아오지 않았습니다. 되돌린 포커스를 표시할지는 FocusManager가 정하고, 기본 정책에서는 표시하지 않습니다. 그래서 key 조작으로 표시되기 전에 다음 전환이 일어나면 그 포커스는 지워지고 다시 돌아오지 않습니다. 사용자가 그사이 화면을 터치했어도 돌아오며, 돌아온 입력 필드는 입력기를 엽니다.
- 아홉 번째 commit: 포커스 없이 key-input target(`Extension::FocusManager::SetKeyInputTarget()`)만 가진 View는 자신이 속한 view가 가려지거나 제거될 때 그 역할을 잃습니다. 예를 들어 code로 text를 선택한 입력 필드가 가려진 페이지 안에서 key를 계속 받았습니다. Navigator는 기존 `IsKeyInputTarget()`으로 나가는 view를 훑어 찾고, FocusManager의 포커스가 곧 key-input target이면 훑지 않습니다. 비용은 Debug 빌드에서 View 하나당 약 1.4 µs입니다(View 1,000개인 페이지의 Push+Pop 한 쌍에 +1.5 ms).
- 함께 고친 문제: 두 번째 commit은 전환 중이거나 Dialog가 post된 Navigator가 소멸할 때 abort하던 기존 버그를 고칩니다. 네 번째~아홉 번째 commit은 코드 리뷰에서 나온 여섯 가지를 고칩니다(아래 Changes). 리뷰 수정으로 달라지는 그 밖의 동작은 세 가지입니다. Window가 포커스를 얻을 때 상위 View가 숨긴 대상에는 포커스를 되돌리지 않습니다(Foundation 전체에 적용). `NavigateBack()`은 Back이 소비되거나 거부되어도 진행 중인 전환을 먼저 끝냅니다. 전환이 끝날 때마다 애니메이션 전환을 새로 시작하는 callback이 있으면 `Push`/`Pop`/`PushModal`/`PopModal`/`NavigateBack`이 반환하지 않습니다(문서에 명시).
- 검증(로컬 Debug 빌드, 케이스를 이름으로 하나씩 실행, 모두 통과): 세 번째 commit까지는 components Navigator·NavigatorFocusAccessibility·DialogContainer·DialogPresentation 164개와 foundation View·FocusManager·IndependentFocus 473개, 일곱 번째 commit까지는 같은 components 파일 170개와 foundation FocusManager·IndependentFocus 138개, 아홉 번째 commit까지는 같은 components 파일 182개입니다(여덟 번째~아홉 번째 commit은 Foundation을 바꾸지 않습니다). 네 번째~일곱 번째 commit의 새 UTC 7개는 수정 전 library에서 실패합니다. 여덟 번째~아홉 번째 commit의 새 UTC 12개 중 7개는 수정 전 library에서 실패하고, 나머지 5개는 해당 줄을 지운 library에서 실패합니다. clang-format 변경은 0입니다.
- 검증하지 못한 것: 현재 base에서는 설치된 것보다 새 dali-adaptor가 필요해 로컬 빌드를 하지 못했습니다. 위 실행은 같은 patch를 이전 base(DALi 3.0.4)에 올린 tree에서 했습니다. 새 AT-SPI capture suite 3개는 이 PC에서 link가 되지 않아 실행하지 못했습니다. 전체 suite 실행과 gcov coverage 측정은 하지 않았습니다(여덟 번째~아홉 번째 commit은 추가한 실행 줄을 UTC가 모두 실행하는 것을 임시 표식으로만 확인). 입력기가 실제로 열리는지는 code로만 확인했습니다.

### Changes
- 첫 commit: `navigator-impl.cpp/.h`에 `TransferFocus()`, `CancelTouchFocus()` 호출, focus group과 가려진 항목의 `ALLOW_DESCENDANT_FOCUS`/`FOCUSABLE` 일시 변경·복원(`SyncInertItems()`), 페이지 default label(`SyncPageAccessibilityRoot()`)을 넣습니다. foundation에서는 `NotifyAccessibilityShowingChanged()`가 modal View를 default label로 등록·해제하고, 하이라이트된 View가 숨겨지면 SHOWING=false를 보냅니다.
- 두 번째 commit: `OnDestroy()`는 `Adaptor::IsAvailable()`일 때만 전환을 멈추고 복원하며, 세션을 완료하기 전에 managed container를 `Unparent()`합니다.
- 세 번째 commit: 전환 동안 자식의 `SENSITIVE`/`DISPATCH_KEY_EVENTS`를 끄고 Navigator에 `SetTouchPropagationBlocked(true)`를 겁니다. 가려진 항목은 전환이 끝날 때까지 표시하고(`UpdateVisibility()`), 나가는 항목의 포커스를 막고, DialogContainer showing을 보류했다가 해제합니다. `KeyInputFocusManager`는 `DISPATCH_KEY_EVENTS=false`일 때 key를 소비하지 않습니다.
- 다섯 번째 commit: 나가는 전환이 끝나기 전에 다른 Navigator로 옮긴 페이지가 `SENSITIVE`/`DISPATCH_KEY_EVENTS` false로 남던 문제를 고칩니다. `OnChildRemove()`가 Navigator 자신의 제거 경로(`DetachChild()`) 밖에서 떠나는 child의 입력 설정(`RestoreChildInput()`)과 포커스 설정(`RestoreInertItem()`)을 그 자리에서 되돌립니다. `DetachChild()` 경로는 이전처럼 직접 되돌립니다.
- 여섯 번째 commit: `FocusManager`가 Window focus-in 때 저장된 대상을 `IsVisible()`(자신의 flag) 대신 `IsEffectivelyVisible()`로 검사합니다. Window가 포커스를 잃은 사이에 가려진 페이지 안의 View가 포커스를 되찾던 문제를 고칩니다. 독립 포커스 Window는 이전과 같습니다.
- 일곱 번째 commit: `SettleAllPendingTransitions()`를 추가합니다. `Push`/`Pop`/`PushModal`/`PopModal`/`NavigateBack`은 진행 중인 전환뿐 아니라 그 전환이 끝날 때 callback이 시작한 전환까지 끝낸 뒤 진행합니다. 이전에는 callback이 시작한 전환이 도중에 멈춰, 예를 들어 `PageDidAppearSignal`에서 Post한 Dialog가 보이지 않는 채로 맨 위에 남았습니다.
- 여덟 번째 commit: 내부 `NavigatorModalData::SavedFocus`에 `cleared`를 추가합니다. `TransferFocus()`는 받을 View가 없어 포커스를 지울 때 그 기록에 표시를 남기고, 그 항목이 다시 current가 되었을 때 Window에 포커스가 없으면 기존 복원 순서(`SetCurrentFocusView()` → `RequestFocus()`)를 실행합니다. `FocusNavigationCallback` 안에서는 `ClearFocus(Window)`가 아무것도 지우지 않으므로, 지운 뒤에도 같은 View에 포커스가 남아 있으면 표시를 되돌립니다. public `FocusManager` 함수만 쓰고 Foundation은 바꾸지 않습니다.
- 아홉 번째 commit: `FindKeyInputTarget()`가 나가는 view와 DialogContainer 아래에 보이는 항목을 `Extension::FocusManager::IsKeyInputTarget()`으로 훑고, `ReleaseKeyInputTarget()`가 찾은 View를 `ClearKeyInputTarget()`으로 해제합니다. 해제가 그 View의 callback을 부르므로 `TransferFocus()`는 그 뒤에 `transitionId`를 확인하고 포커스를 다시 읽습니다. Will callback 안에서 다른 전환을 시작한 경우 처음 view의 key-input target은 해제되지 않습니다(포커스 처리의 기존 한계와 같습니다).
- 새 API(`@SINCE_3_0.6`): `Navigator::SetPageAccessibilityRootEnabled()`/`IsPageAccessibilityRootEnabled()`, macro `DALI_UI_NAVIGATOR_HAS_PAGE_ACCESSIBILITY_ROOT_SWITCH`, `Extension::View::RegisterAccessibilityDefaultLabel()`/`UnregisterAccessibilityDefaultLabel()`, `Extension::FocusManager::CancelTouchFocus()`, `DialogContainerImpl::SetAccessibilityShowingHeld()`(non-virtual). 네 번째 commit은 이 6곳의 tag를 `@SINCE_3_0.4`에서 고칩니다(3.0.5 release 뒤에 들어가기 때문). 여덟 번째~아홉 번째 commit은 API를 추가하지 않습니다. 새 상태는 내부 `NavigatorModalData`에 두어 export 클래스에 virtual과 데이터 멤버를 추가하지 않습니다.
- 문서·샘플·테스트: Navigator·DialogContainer·View·FocusManager header, wiki Navigator/Dialog/Accessibility/Focus-&-Key(EN/KR), `docs/focus-navigation-refactoring.md`를 고칩니다. 샘플 `navigator`와 manual test `tc-dialog-basics`는 페이지 등록을 끄고, manual test에는 포커스 확인 단계 7~9를 추가했습니다. 테스트는 첫 commit이 `utc-Dali-NavigatorFocusAccessibility.cpp` 신규 35개 외 11개 추가와 `UtcDaliDialogPresentationFocusParity` 갱신, 두 번째 commit이 회귀 4개, 세 번째 commit이 22개(components 18, foundation 1, capture suite 3), 다섯 번째~일곱 번째 commit이 7개(components 6, foundation 1), 여덟 번째~아홉 번째 commit이 12개(components)입니다.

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

// 다섯 번째 commit: 나가는 전환이 끝나기 전에 페이지를 다른 Navigator로 옮겨도
// 입력·포커스 설정이 꺼진 채로 남지 않습니다.
// (animation으로 Pop한 페이지를 Push(page, false)로 옮기면 opacity 0으로 끝나는 기존 문제는 이 PR에서 고치지 않았습니다.)
otherNavigator.Push(navigator.Pop());

// 일곱 번째 commit: 전환이 끝날 때 callback이 시작한 전환도 다음 동작 전에 끝납니다.
navigator.PageDidAppearSignal().Connect(this, &App::OnPageDidAppear); // 안에서 mDialog.Post(mNavigator)
navigator.Push(detailPage);
navigator.NavigateBack(); // Push 전환과 Dialog의 enter 전환을 끝낸 뒤, Dialog가 닫기 정책에 따라 Back을 받습니다.

// 여덟 번째 commit: 포커스를 받을 View가 없는 페이지를 다녀와도 포커스가 돌아옵니다.
navigator.Push(progressPage); // progressPage에 받을 View가 없어 Navigator가 표시된 포커스를 지움
navigator.Pop();              // Push() 전에 포커스를 가졌던 View로 복원 (기본 정책에서는 indicator 없이)

// 아홉 번째 commit: 포커스 없이 key 입력만 받던 View는 가려질 때 그 역할을 잃습니다.
inputField.SelectWholeText(); // 입력 필드가 key-input target이 됨 (FocusManager의 포커스는 바뀌지 않음)
navigator.Push(detailPage);   // 가려진 입력 필드는 더 이상 key를 받지 않음
```

🤖 Generated with [Claude Code](https://claude.com/claude-code)
