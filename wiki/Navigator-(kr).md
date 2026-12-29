# Navigator

[English](Navigator.md) · [컴포넌트](Components-(kr).md) · [Dialog](Dialog-(kr).md)

Navigator는 일반 페이지와 모달의 두 스택을 관리한다. Dialog의 기본 사용법은 `dialog.Post(navigator)`와 `dialog.Dismiss()`이며 내부 모달 스택은 Navigator가 소유한다.

## 일반 페이지

```cpp
auto navigator = Navigator::New();
navigator.SetRequestedWidth(MATCH_PARENT);
navigator.SetRequestedHeight(MATCH_PARENT);
root.Add(navigator);
navigator.Push(page);
navigator.Pop();
```

`Push`, `Pop`, `InsertBefore`, `Remove`, `Clear`로 페이지를 관리한다. `GetNavigationStackCount`, `GetNavigationStackItem`, `GetModalStackCount`, `GetModalStackItem`, `GetCurrentView`로 조회한다. 초기화되지 않은 핸들의 동작은 각 공개 API 사전조건을 따른다.

## Dialog 표시

```cpp
auto dialog = AlertDialog::New();
dialog.SetTitle("Information");
dialog.SetMessage("Operation finished.");
DialogPostOptions options;
options.SetContainerStyle(DialogContainerStyle::NoScrimPreset());
dialog.Post(navigator, options);
dialog.Dismiss();
```

투명 scrim도 입력을 차단한다. Dialog 배치는 기존 LayoutParams로 설정한다. 창 전체 모달이 필요하면 앱이 창 전체를 담당하는 Navigator를 전달한다. 자동 호스트 탐색은 없다.

## Back과 명시적 종료

사용자 Back은 `NavigateBack()`으로 전달한다. 진행 중인 전환이 있으면 먼저 끝낸 뒤 현재 View에 적용한다. `BackRequestedSignal` 및 관리형 Dialog의 닫기 정책·요청 veto를 존중한다. 앱이 의도적으로 실행하는 `PopModal`, `Remove`, `Clear`는 정책을 우회한다. 아래 Dialog만 닫으려면 그 Dialog의 Dismiss를 사용한다.

수동 `container.SetModalContent(dialog); navigator.PushModal(container);` 경로도 유지한다. 이 경우 종료는 Navigator로 관리하며 같은 콘텐츠에 Post/Dismiss를 혼용하지 않는다. 관리형 콘텐츠/Container의 직접 Actor Add/Remove/Unparent는 금지된다.

사용자 정의 scrim View나 복잡한 scrim 조합이 필요한 경우에 이 수동 경로를 선택한다. 단순 색상·blur·비표시는 Post의 containerStyle 옵션으로 충분하다. 종료 애니메이션 중에도 두 방식을 혼용하지 않으며 기존 소유권 정리가 끝난 뒤에만 전환한다. [수동 조립 예제와 해제 순서](Dialog-(kr).md#dialogcontainer)

## 포커스와 접근성

Navigator는 현재 View를 바꿀 때 키보드 포커스를 함께 옮겨, 가려지거나 제거된 페이지에 키 입력이 전달되지 않게 한다. `Push`, `Pop`, `PushModal`, `PopModal`과 이에 해당하는 `Remove`·`NavigateBack`이 현재 View를 가리거나 제거할 때 Navigator가 속한 Window의 포커스가 그 View 안에 있으면, `PageWillAppearSignal` 다음에 포커스를 새 현재 View로 옮긴다. 새 현재 View가 가려질 때 포커스를 가졌던 View가 아직 포커스를 받을 수 있으면 그 View로 복원하고, 아니면 새 현재 View(DialogContainer는 그 콘텐츠)에 `FocusManager::RequestFocus()`를 요청하며, 받을 대상이 없으면 Window의 포커스를 지운다. 이렇게 Navigator가 지운 포커스는, 가려졌던 View가 다시 현재 View가 될 때 Window에 포커스가 없으면 같은 규칙으로 되돌린다. 그사이 사용자가 화면을 터치했더라도 되돌리며, 되돌려 받은 입력 필드는 입력기를 연다. FocusManager는 이를 표시된 포커스가 없을 때 코드로 설정한 포커스처럼 다루므로 기본 설정에서는 표시되지 않으며, 그 뒤에는 다른 포커스와 같은 규칙이 적용된다. 즉 그 전에 키 조작으로 표시되지 않는 한, 다음 동작이 그 View를 가리거나 제거하면 지워지고 다시 되돌리지 않는다. `RequestFocus()`는 `Layout`이나 레이아웃 매니저가 있는 View 안을 찾으며, 일반 View 페이지는 자신이 포커스를 받을 수 있을 때만 포커스를 받는다.

Navigator는 포커스가 표시된(`ViewState::FOCUS_INDICATED`) 동안에만 포커스를 옮긴다. FocusManager는 키로 옮긴 포커스를 표시하고, 코드로 포커스를 옮기면 표시 상태를 이어 주며, 기본 설정에서는 화면을 터치하면 표시를 지운다. 버튼을 탭해서 받은 포커스나 표시된 포커스가 없을 때 코드로 설정한 포커스처럼 표시되지 않은 포커스는 옮기지 않고 지운다. 따라서 Navigator가 되돌리는 포커스(위 참조)를 제외하면, 사용자가 터치로 조작하는 동안에는 어떤 View도 스스로 포커스를 받지 않고 입력기도 열리지 않는다. 탭의 클릭 처리에서 `Push`나 Dialog `Post` 등으로 탭한 View를 가리거나 제거하면, 손가락을 뗄 때 그 View는 포커스를 받지 않는다. Will 신호 콜백이 사라지는 View 밖에 두거나 지운 포커스는 그대로 둔다. Window에 포커스가 없었거나 사라지는 View 밖에 있었으면 포커스를 만들거나 옮기지 않는다(위에서 말한, Navigator가 직접 지운 포커스는 예외다). 단, 그 포커스를 가진 페이지나 모달 콘텐츠를 DialogContainer가 새로 가리게 되면 그 포커스는 사라지는 View 안의 포커스처럼 처리한다. 사라지는 View 안이나 DialogContainer 아래에 보이는 페이지·모달 콘텐츠 안에서 포커스 없이 key-input target(`Extension::FocusManager::SetKeyInputTarget()`)만 가진 View(예: 코드로 키 입력을 준 입력 필드)는 그 역할을 잃으므로 키도 받지 않는다. 독립 포커스 Window에서는 동작이 숨기는 사라지는 View 안의 포커스가 해제되며, Navigator는 다른 View에 포커스를 주지 않는다. `FocusNavigationCallback`이 실행되는 동안에는 포커스를 바꿀 수 없으므로 그 안에서 호출한 Navigator 동작은 포커스를 그대로 둔다. Navigator가 숨기는 View는 포커스를 받지 않는다. 최상위가 아닌 페이지, 최상위가 아닌 모달 항목, 그리고 DialogContainer가 모달 스택에 있는 동안에는 그 아래의 모든 View가 해당한다. Navigator가 이들에 `SetAllowDescendantFocusEnabled(false)`와 `SetFocusable(false)`를 적용하고, 다시 현재 View가 될 때, Navigator에서 빠질 때, Navigator가 소멸할 때 이전 값을 되돌린다. 따라서 `SetCurrentFocusView()`, `RequestFocus()`, `MoveFocusBackward()`로는 숨겨진 페이지 안으로 포커스를 옮길 수 없다. 가려지는 중인 View는 `PageWillDisappearSignal`과 `PageWillAppearSignal`이 발생하는 동안에는 아직 포커스를 받으므로, 콜백에서 그 View가 나중에 돌려받을 View에 포커스를 줄 수 있다. 동작이 반환된 뒤에는 포커스를 받지 않는다. 다시 드러나는 페이지의 View를 직접 고르려면 `PageWillAppearSignal`이나 `Pop()` 다음에 포커스를 주어야 하며, `Pop()` 전의 요청은 거부된다. 그사이 앱이 이 속성들이나 Container의 `FOCUS_GROUP`을 쓰면 앱이 쓴 값이 남으며, 가려진 View는 다음 동작에서 다시 꺼진다. DialogContainer는 모달 스택에 있는 동안 Focus Group이 되고, 스택에서 빠지면 원래 설정으로 돌아간다. 따라서 포커스를 가진 View가 없을 때에도 방향키, 터치, 코드의 포커스 요청은 Container와 그 위에 넣은 View 안에 머문다. Navigator 밖의 View는 영향을 받지 않으므로, 창 전체를 덮지 않는 Navigator 주변의 View에는 계속 닿을 수 있다. `PushModal`로 넣은 일반 View는 아무것도 가두지 않으므로, 그 아래 페이지는 계속 터치와 포커스를 받는다. `InsertBefore`, 가려진 항목의 `Remove`, `Clear`는 포커스를 옮기지 않으며, 제거된 View 안의 포커스는 Window에서 빠질 때 지워진다.

스크린 리더를 위해 Navigator는 표시 중이고 모달이 없을 때 최상위 페이지를 Window의 접근성 default label로 등록한다. 스크린 리더는 그 페이지 안에서만 탐색하며, 표시 중으로 알려진 DialogContainer 콘텐츠(Post한 Dialog 포함)가 있으면 그 콘텐츠가 탐색 root가 된다. 접근성 highlight를 가진 View가 전환으로 숨겨지거나 제거되면 스크린 리더가 새 탐색 root에서 context를 다시 구성하도록 알린다. Navigator는 가려진 View를 전환이 끝날 때 숨기고, DialogContainer는 전환이 끝날 때 콘텐츠를 표시 중으로 알리므로, 스크린 리더는 전환이 끝난 뒤 새 View에서 읽기 시작한다.

페이지 등록은 이 Navigator의 모달 스택만 따른다. 같은 Window에서 다른 방법으로 표시한 모달 콘텐츠(Navigator 밖에 추가한 `DialogContainer`나 다른 Navigator에 Post한 Dialog 등)는 이 Navigator가 나중에(예: `Push`) 등록하는 페이지에 탐색 root를 넘겨준다. 그런 콘텐츠는 이 Navigator로 표시하거나 페이지 등록을 끈다.

창 전체를 덮지 않는 Navigator는 주변 컨트롤에 스크린 리더가 닿도록 페이지 등록을 끈다. 이 API가 있으면 `DALI_UI_NAVIGATOR_HAS_PAGE_ACCESSIBILITY_ROOT_SWITCH`가 정의된다.

```cpp
navigator.SetPageAccessibilityRootEnabled(false);
```

## 전환과 신호

`SetPageTransitionAnimationEnabled`, `SetModalTransitionAnimationEnabled`로 전환을 켜거나 끈다. `SetPageTransitionSpec`, `SetModalTransitionSpec`, `SetPageModalTransitionSpec`으로 NavigationTransitionSpec을 선택한다. Post의 `options.SetTransitionSpec()`은 해당 표시 세션의 전환을 선택한다.

애니메이션 전환이 진행되는 동안:

- Navigator 안의 View는 터치를 받지 않는다. Navigator가 자식의 `SENSITIVE`를 false로 쓰고 터치를 직접 받으므로 Navigator 뒤의 View에도 전달되지 않는다. 이전 값은 전환이 끝나거나 자식이 Navigator에서 빠질 때 되돌린다. 그사이 앱이 쓴 값은 그대로 남고 바로 적용된다. 예를 들어 `true`를 쓴 자식은 전환 중에도 터치를 받는다. 전환 전에 시작한 터치는 그 View로 계속 전달된다.
- 포커스를 옮기거나 View를 동작시키는 키는 아무 일도 하지 않는다. 방향키, Tab, Page Up, Page Down, Home, End, Space, 실행 키가 해당하며, `InputField`나 `InputEditor`에서는 글자를 입력하거나 지우는 키도 해당한다. 하이라이트는 나타나지도 움직이지도 않는다. 전환이 끝날 때까지 누르고 있는 실행 키는 새 View 안의 어떤 View도 누르지 않는다([Focus & Key](Focus-&-Key-(kr).md#interactiveview-키를-통한-클릭--롱프레스-시그널)).
- Back과 그 밖의 키는 평소처럼 포커스를 가진 View, 그 조상, Window 순서로 전달된다. 그중 어느 곳의 Back 처리에서든 `NavigateBack()`을 호출할 수 있으며, 이때 진행 중인 전환은 바로 끝나고 다음 전환이 시작된다.
- 키를 받는 View가 Navigator 밖(예: 포커스를 가진 옆의 탭 바)에 있으면 모든 키가 평소처럼 동작한다. 그곳에서 누른 방향키는 현재 View가 되고 있는 View 안으로 포커스를 옮길 수 있다.
- 터치 경계와 키 필터에는 `UiConfig`가 켜는 geometry hit-test가 필요하다.
- 가려지는 View는 전환이 끝날 때까지 보이므로 기본 페이지 전환은 새 페이지가 그 위로 나타나는 fade이다. 가려지거나 제거되는 View는 그동안 포커스를 받지 않는다.

`Push`, `Pop`, `PushModal`, `PopModal`, `Clear`는 진행 중인 전환을 먼저 끝내고, 진행 중인 모달 전환이 가리는 모달 항목을 제거할 때도 그 전환을 먼저 끝낸다. `InsertBefore`와 `Remove`로 최상위가 아닌 그 밖의 항목을 제거하는 것은 전환을 끝내지 않는다. 그 전환이 끝나면서 호출된 콜백(예: Dialog를 Post하는 `PageDidAppearSignal` 처리)이 또 다른 애니메이션 전환을 시작하면, `Push`, `Pop`, `PushModal`, `PopModal`, `NavigateBack`은 그 전환도 끝낸 뒤에 진행한다. `NavigateBack()`은 그 뒤의 현재 View에 적용되므로, 그렇게 Post된 Dialog가 닫기 정책에 따라 Back을 받는다. 한 동작은 그런 콜백이 연달아 시작한 전환을 최대 16개까지 끝낸다. 마지막 전환이 끝날 때의 콜백이 요청한 탐색(Dialog의 `Post()`와 `Dismiss()` 포함)은 무시되고 오류 로그가 남는다.

DialogContainer의 전환·snap 콜백 대상은 **콘텐츠 View**다. spec 등록 키와 페이지 신호 대상은 계속 Container이며, Container 자체의 위치·크기는 전환하지 않는다. scrim은 같은 Animation에서 독립적인 linear fade를 사용한다. duration 설정을 따르며 기본 시간은 0.25초다. 콜백이 더 긴 속성 애니메이션을 추가하면 전체 완료는 그 종료까지 기다린다. 일반 페이지와 Container가 아닌 모달의 대상은 변경하지 않는다. 기존 콜백 형식과 keyframe은 유지하며 ViewAnimationSpec API는 추가하지 않는다.

`PageWillAppearSignal`, `PageDidAppearSignal`, `PageWillDisappearSignal`, `PageDidDisappearSignal`, `TransitionFinishedSignal`은 페이지 전환 신호다. 가려짐도 페이지 사라짐 신호의 원인이므로 Dialog의 실제 종료 판단에는 `HiddenSignal`을 사용한다. [전환 상세](Navigator.md#transition-specification) · [실행 예제](../samples/navigator/README.md)
