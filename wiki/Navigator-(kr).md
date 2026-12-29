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

키보드 포커스는 현재 View를 따른다. 현재 View는 최상위 모달 항목이며, 모달 스택이 비어 있으면 최상위 페이지다. Navigator는 자신이 숨기거나 제거하는 View에서 포커스와 key-input target 역할을 거두므로 키 입력은 그 View에 전달되지 않는다.

### 포커스가 가는 곳

- **가려진 View는 포커스를 돌려받는다.** 가려지거나 제거되는 View는 포커스를 내놓는다. 포커스를 가졌던 View는 그 View가 속한 View가 다시 현재 View가 되면, 포커스가 표시되어 있었는지와 관계없이 다시 포커스를 받는다. 알림 Dialog를 닫은 사용자는 같은 필드에서 계속 입력하며, 그 필드의 입력기가 열린다. 이때 그 View의 포커스 콜백이 다시 실행된다. 이런 콜백에서 날짜 선택 화면을 여는 필드가 그 화면을 다시 열지는 않는다. 방금 포커스를 돌려받는 View를 가리게 될 동작은 무시되므로 사용자는 선택 화면에서 빠져나올 수 있다. 콜백이 나중에, 예를 들어 타이머에서나 데이터가 도착한 뒤에 시작하는 동작은 Navigator가 알아보지 못한다. 이런 필드는 선택 화면이 표시된 때부터 Dialog의 `HiddenSignal()`이나 `PageDidDisappearSignal`이 올 때까지 열려 있다고 기억하고, 그동안에는 새로 열지 않아야 한다.
- **키 사용자는 새 View마다 포커스를 받는다.** 사용자는 포커스를 옮기거나 View를 누르는 키(방향키, Tab, Page Up, Page Down, Home, End, Space, 실행 키)를 처음 누른 때부터 그 Window를 다음에 터치할 때까지 키로 조작하는 것이다. 그동안에는 현재 View가 되는 View가 포커스를 받는다. 기억된 View가 있으면 그 View, 없으면 포커스를 받는 첫 View가 받으며, `View::New()`로 만든 페이지처럼 레이아웃이 없는 View 안도 찾는다.
- **포커스가 어디에 있었는지는 상관없다.** 클릭 처리에서 탐색하기 전에 자기 버튼을 비활성화하거나 눌린 항목을 제거했을 수도, 포커스를 받을 View가 없는 페이지였을 수도, `Clear()`가 모두 제거했을 수도 있다. 그래도 다음 View가 포커스를 받는다.
- **나중에 생긴 콘텐츠가 포커스를 받는다.** 새 View에 포커스를 받을 View가 아직 없으면(예: 아직 로딩 중인 목록 페이지), Navigator는 받을 View가 생길 때까지 이벤트 처리가 한 차례 끝날 때마다 다시 찾는다. 터치하거나, 누군가 포커스를 주거나, 그 View가 key-input target으로서 키를 직접 처리하면(예: 플레이어 페이지) 더 찾지 않는다. focusable로만 바뀐 View는 다음 키, 터치 또는 화면 변화 때 찾는다. 아직 로딩 중인 페이지의 컨트롤은 페이지를 Push하기 전에 비활성화한다. 이미 포커스를 가진 View는 비활성화되면 포커스를 잃고 돌려받지 못한다.
- **글자 입력은 키 조작이 아니다.** `InputField`나 `InputEditor` 안에서 누른 키는 세지 않으며, 화면 키보드가 보내는 Return과 앱이 가로챈 키도 마찬가지다. 동작을 시작할 때 포커스가 표시되어(`ViewState::FOCUS_INDICATED`) 있으면 키 조작으로 본다(휠 탐색, geometry hit-test를 끈 Window). 표시되지 않는 Navigator는 입력을 보지 못하고 포커스도 주지 않으며, 다시 표시되면 처음부터 다시 판단한다.
- **터치 사용자는 새 View에서 포커스를 받지 않는다.** 터치한 뒤에는 포커스가 그 View가 가려질 때 해제되고 다른 View가 포커스를 받지 않으므로, 입력기가 저절로 열리지 않는다. 터치한 View의 클릭 처리에서 그 View를 가리거나 제거하면 그 View는 포커스를 받지 않으며, 터치로 Dialog를 여는 텍스트 필드도 키 입력을 내놓는다.
- **앱이 한 일은 그대로 둔다.** `PageWillDisappearSignal`이나 `PageWillAppearSignal` 콜백이 새 View 안이나 Navigator 밖에 두거나 지운 포커스는 그대로 두며, 호출 다음의 코드가 준 포커스와 Navigator 밖의 포커스도 그대로 둔다. 콜백이 포커스를 가진 View를 제거하거나 비활성화해서 사라진 포커스는 지운 것으로 보지 않으며, 새 View는 그래도 포커스를 받는다.
- Navigator가 준 포커스를 표시할지는 FocusManager가 정한다. 독립 포커스 Window에도 같은 규칙이 적용된다.
- `InsertBefore`와 가려진 항목의 `Remove`는 포커스를 옮기지 않는다. `Clear()`는 제거하는 View와 함께 포커스를 없애며, 키 사용자는 다음에 Push하는 View에서 포커스를 다시 받는다.

### Dialog와 다른 Navigator

- **Dialog만 밖의 포커스를 가져온다.** DialogContainer는 Dialog 안에서 키가 동작하도록, 키 사용자의 포커스가 Navigator 밖의 View(예: Dialog를 연 헤더 버튼)에 있어도 가져온다. Dialog 안에 포커스를 받을 View가 아직 없는 동안에는 어떤 View도 포커스를 갖지 않는다. 밖의 View가 아직 보이면, 이어진 Dialog 중 마지막 Dialog가 빠질 때나 `Clear()` 뒤에 포커스를 돌려받는다. 페이지나 일반 모달 View는 밖의 포커스를 가져오지 않으며, 사용자가 닿을 수 없는 DialogContainer도 마찬가지다. 다른 Navigator가 가린 페이지 안에 있거나 다른 Navigator의 Dialog 뒤에 있는 경우다.
- **여러 Navigator가 함께 동작한다.** 한 Navigator의 Dialog가 다른 Navigator 안 View의 포커스를 가져간 상태일 수 있다(예: 탭 바와 탭 자신의 Navigator를 함께 덮는 Dialog). Dialog가 빠질 때 그 다른 Navigator가 이미 다른 View를 보여 주고 있으면 그 View가 포커스를 받고, 가려진 View는 자신의 View를 계속 기억한다. 클릭 처리에서 `Pop()`과 `Dismiss()`를 어느 순서로 호출해도 된다.
- Navigator가 숨기는 View는 포커스를 받지 않는다. 최상위가 아닌 페이지, 최상위가 아닌 모달 항목, 그리고 DialogContainer가 모달 스택에 있는 동안에는 그 아래의 모든 View가 해당한다. Navigator는 이들의 `ALLOW_DESCENDANT_FOCUS`와 `FOCUSABLE`을 false로 두고, 다시 현재 View가 되거나 Navigator에서 빠질 때 이전 값을 되돌리므로, 포커스 요청은 숨겨진 페이지에 닿지 않는다. 그사이 앱이 쓴 값은 그대로 남는다. 가려지는 중인 View는 `PageWillDisappearSignal`과 `PageWillAppearSignal` 안에서는 아직 포커스를 받으므로, 콜백에서 그 View가 나중에 돌려받을 View를 고를 수 있다. 다시 드러나는 페이지의 View를 고르려면 `PageWillAppearSignal`이나 `Pop()` 다음에 포커스를 준다.
- DialogContainer는 모달 스택에 있는 동안 Focus Group이므로, 포커스를 가진 View가 없을 때에도 방향키, 터치, 포커스 요청은 Container와 그 위에 넣은 View 안에 머문다. Navigator 밖의 View에는 계속 닿을 수 있다. `PushModal`로 넣은 일반 View는 아무것도 가두지 않으므로, 그 아래 페이지는 계속 터치와 포커스를 받고, 그 자리에서 다른 페이지로 바뀌면 포커스를 그 페이지에 넘긴다. 이런 View 위에 모달 항목을 하나 더 Push하면 그 항목이 이 페이지의 포커스도 가져가고, 빠질 때 돌려준다.

### 콜백과 Window

- 콜백이 다른 동작을 시작하면 그 동작이 콜백을 호출한 동작을 먼저 끝낸다(예: 로그인 페이지를 Push하거나 다른 Dialog를 Dismiss하는 `PageWillAppearSignal` 처리). 끝나는 동작은 그 전에 포커스를 넘기므로 `PageDidAppearSignal`이 발생할 때 포커스는 그 View에 있고, 다음 동작이 거기서 이어받는다.
- `FocusNavigationCallback`이 실행되는 동안에는 포커스를 바꿀 수 없으므로, 그 안에서 호출한 Navigator 동작은 바로 뒤에, 그 차례의 이벤트 처리가 끝날 때 포커스를 옮긴다.
- 백그라운드에 있는 Window에는 포커스를 가진 View가 없다. 그동안에도, Window가 최소화되어 있어도, 포커스는 View를 따라 움직이며, Window가 다시 활성화되면 이 규칙들로 정해진 View가 포커스를 받는다. 그사이 추가되거나 다시 표시된 Navigator는 어느 View가 포커스를 가졌는지도, 사용자가 키로 조작하는지도 알지 못하므로, 그곳에서 보여 주는 View에 포커스를 주지 않는다.

### 키

- 키를 직접 처리하는 화면도 있다. 플레이어 페이지의 루트처럼 그 안의 View 하나가 포커스 없이 key-input target(`Extension::FocusManager::SetKeyInputTarget()`)인 경우다. 이때 Navigator는 그 안의 다른 View에 포커스를 주지 않으며, `PageWillAppearSignal` 콜백에서 target을 지정한 경우도 마찬가지다. target은 자신이 속한 View가 가려지거나 제거되면 그 역할을 잃고, 다시 현재 View가 되면 포커스를 가졌던 View의 포커스와 함께 역할을 되찾는다. 그때 다른 곳에서 포커스를 가진 View가 키를 받고 있으면 되찾지 않는다. Dialog 뒤에서 영상이 끝난 경우처럼 더는 키를 처리하지 않아야 하면, `PageWillAppearSignal`에서 그 페이지의 다른 View에 포커스를 준다. 앱이 숨겨진 View를 target으로 지정하는 것은 막지 않는다. 그 View는 앱이 역할을 해제하거나 Navigator의 다음 동작이 해제할 때까지 키를 받는다.
- 키는 포커스를 가진 View와 그 View를 포함하는 View에 차례로 전달된다. 버튼을 탭하면 그 버튼이 포커스를 갖지만, 그 탭으로 페이지가 열리면 Navigator가 포커스를 거두므로 새 페이지에는 포커스를 가진 View가 없다. 어떤 View가 다시 포커스를 가질 때까지, Back과 단축키처럼 포커스를 옮기거나 View를 동작시키지 않는 키는 현재 View에서 이어서 전달된다. 현재 View(`DialogContainer`이면 그 콘텐츠부터), Navigator, 그 Navigator를 포함하는 View, Window의 `KeyEventSignal()`에 등록한 처리가 이 순서로 호출된다. 이 동작에는 geometry hit-test가 필요하며 독립 포커스 Window에는 적용되지 않는다.
- Back 처리는 Window에 등록하면 모든 경우에 동작한다. Navigator나 그 Navigator를 포함하는 View에 등록한 처리는 아직 어떤 View도 포커스를 가진 적이 없거나 Navigator가 숨겨져 있는 동안에는 Back을 받지 않는다. 페이지에 등록한 처리는 그 페이지가 현재 View일 때만 받으며, Dialog에 가려져 있으면 받지 않는다. 페이지에서 Back을 가로채려면 `BackRequestedSignal()`을 사용한다. 앱이 Navigator 위에 직접 표시한 overlay는 그 안의 View가 포커스를 가지거나 key-input target일 때만 키를 받는다.

### 스크린 리더

스크린 리더에게는 표시 중으로 알려진 DialogContainer 콘텐츠(Post한 Dialog 포함)가 탐색 root(Window의 접근성 default label)가 되며, `PushModal`로 넣은 일반 View는 되지 않는다. Navigator는 가려진 View를 전환이 끝날 때 숨기고 DialogContainer는 그때 콘텐츠를 표시 중으로 알리며, 스크린 리더는 그 뒤 새 root에서 context를 다시 구성한다.

기본으로는 최상위 페이지가 탐색 root가 아니므로, 창 전체를 덮지 않는 Navigator 주변의 컨트롤에도 스크린 리더가 닿는다. 창 전체를 덮는 Navigator는 둘 다 표시 중이고 모달이 없을 때 최상위 페이지를 root로 등록할 수 있으며, 그러면 스크린 리더는 그 페이지 안에서만 탐색한다(이 API가 있으면 `DALI_UI_NAVIGATOR_HAS_PAGE_ACCESSIBILITY_ROOT_SWITCH`가 정의된다).

```cpp
navigator.SetPageAccessibilityRootEnabled(true);
```

등록은 이 Navigator의 모달 스택만 따른다. 같은 Window에서 다른 방법으로 표시한 모달 콘텐츠(예: 다른 Navigator에 Post한 Dialog)는 이 Navigator가 나중에 등록하는 페이지에 root를 넘겨준다. 그런 콘텐츠는 이 Navigator로 표시하거나 등록을 꺼 둔다.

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
