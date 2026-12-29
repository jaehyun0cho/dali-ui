### Summary
- Navigator가 `Push()`, `Pop()`, `PushModal()`, `PopModal()`, `Clear()`와 Dialog의 `Post()`, `Dismiss()`에서 키보드 focus를 처리합니다. 이전 문서에서는 앱의 책임이었습니다. focus와 key 입력은 current view, 즉 맨 위에 보이는 modal이나 페이지를 따라갑니다.
- 가려지는 view는 focus를 내놓습니다. focus를 가졌던 View는 자기 view가 다시 current가 되면 focus를 돌려받습니다. focus가 표시되어 있었는지는 상관없으므로, 입력 필드에 입력하다가 안내 Dialog를 닫으면 같은 필드에 이어서 입력할 수 있습니다.
- key로 조작하는 사용자는 새로 나타나는 view마다 focus를 받습니다. 그 view에 focus를 받을 View가 아직 없으면(예: 불러오는 중인 목록) 생기는 즉시 받습니다. touch로 조작하는 사용자에게는 새 view에서 focus를 주지 않습니다.
- 앱이 정한 것은 그대로 둡니다. 앱이 준 focus, 앱이 지운 focus, Navigator 밖의 focus를 바꾸지 않습니다. 예외는 DialogContainer뿐입니다. key로 조작하는 사용자의 focus를 Navigator 밖(예: header의 button)에서 가져오고, 닫힐 때 그 View에 돌려줍니다.
- 애니메이션 전환 중에는 Navigator 안의 View가 touch를 받지 않고, focus를 옮기거나 View를 누르는 key는 아무 일도 하지 않습니다. Back과 나머지 key는 평소와 같이 전달됩니다. 가려지는 view는 전환이 끝날 때 숨깁니다.
- 탭해서 연 페이지에는 focus를 가진 View가 없습니다. 이때도 Back과 단축 key는 현재 페이지에서 이어서 전달됩니다. 그래서 현재 페이지, Navigator, 그것을 포함하는 View, Window 중 어디에 등록한 `KeyEventSignal()` handler도 Back을 받습니다. 전환 중에도 같습니다.
- 표시 중인 DialogContainer content는 screen reader의 탐색 root가 됩니다. 최상위 페이지는 `SetPageAccessibilityRootEnabled(true)`를 부른 Navigator에서만 탐색 root가 됩니다(기본값은 꺼짐).
- 함께 고친 문제: 전환 중이거나 Dialog가 표시된 Navigator가 소멸할 때의 abort, 제거 중인 페이지를 callback이 다시 `Push()`할 때의 crash, callback이 전환을 계속 시작하면 끝나지 않던 문제, 누르고 있던 OK가 다음 화면의 첫 button까지 누르던 문제, 다른 Navigator로 옮긴 페이지의 입력 설정이 꺼진 채 남던 문제.

### Why
- Dialog가 떠 있어도 OK key가 뒤에 있는 button을 눌렀고, 방향 key가 가려진 페이지로 갔습니다. 앱마다 같은 code를 써야 했고, 전환 callback의 순서 때문에 틀리기 쉬웠습니다.
- **누가 key로 조작하는지는 마지막 입력으로 정합니다.** focus를 옮기거나 View를 누르는 key(방향 key, Tab, Page Up/Down, Space, execution key)를 쓴 때부터 그 Window를 touch할 때까지입니다. `FOCUS_INDICATED`만 보면, click handler가 button을 비활성화하거나 form을 지운 다음 전환하는 흔한 흐름에서 focus가 이미 사라져 구별할 수 없습니다. 입력 필드에 입력하는 key는 화면 키보드도 보내므로 세지 않습니다.
- **전환 중에는 `DISPATCH_KEY_EVENTS`를 끄지 않고 key를 골라 거릅니다.** property를 끄면 Back까지 Navigator 안의 View에 닿지 않습니다. 이동·실행 key만 거르면 highlight는 움직이지 않고, Back handler는 어디에 등록했든 동작합니다.
- **Navigator가 focus를 거두면 key는 현재 view에서 이어집니다.** 이전에는 탭한 View가 가려진 페이지에서 focus를 계속 가지고 있어서, Navigator나 그것을 감싼 View의 Back handler가 호출됐습니다. focus를 거두기만 하면 탭으로 페이지를 여는 순간 이 handler들이 Back을 잃습니다. Navigator가 거둔 적이 없으면 이전처럼 Window만 받습니다. 방향 key와 OK는 이어서 전달하지 않습니다. 전달하면 focus가 없는데도 Navigator를 감싼 `InteractiveView`가 눌립니다.
- **늦게 나타나는 content는 event 처리 한 차례가 끝날 때마다 확인합니다.** `SetVisible()`, `SetEnabled()`, `SetFocusable()`은 layout을 일으키지 않으므로 layout 완료만 기다리면, 데이터가 온 뒤 button을 켜는 페이지가 focus를 받지 못합니다.
- **앱이 쓴 값이 우선합니다.** Navigator는 가려진 view가 focus를 받지 않도록 `ALLOW_DESCENDANT_FOCUS`, `FOCUSABLE`, `SENSITIVE`, `FOCUS_GROUP`을 잠시 바꿨다가 되돌립니다. 그사이 앱이 같은 property를 쓰면 되돌리지 않고 앱의 값을 남깁니다.
- **최상위 페이지의 탐색 root는 기본으로 끕니다.** 켜 두면 창 일부만 덮는 Navigator 주변의 control에 screen reader가 닿지 못합니다.

### Behaviour
| 상황 | key로 조작하는 사용자 | touch로 조작하는 사용자 |
|---|---|---|
| 새 페이지나 Dialog가 나타남 | 첫 View가 focus를 받음 | focus 없음 |
| 새 view에 focus를 받을 View가 아직 없음 | 생기는 즉시 받음 | focus 없음 |
| 이전 view로 돌아옴 | focus를 가졌던 View, 없으면 첫 View | focus를 가졌던 View |
| Navigator 밖의 button이 Dialog를 띄움 | Dialog로 옮기고, 닫히면 button으로 | 밖의 focus를 그대로 둠 |
| Navigator 밖의 button이 `Push()` | 밖의 focus를 그대로 둠 | 밖의 focus를 그대로 둠 |
| Will callback이나 호출 뒤에 앱이 focus를 줌 | 앱이 준 대로 | 앱이 준 대로 |
| 전환 중 방향 key, OK | 아무 일도 없음 | 아무 일도 없음 |
| Back과 단축 key (전환 중 포함) | focus를 가진 View부터 위로, Window까지 | 현재 페이지부터 위로, Window까지 |
| OK를 누른 채 다음 화면이 나타남 | 새 화면의 button은 눌리지 않음 | - |

### Changes
- `navigator-impl.h/.cpp`: focus 이동(`TransferFocus()`, `MoveFocus()`, `GiveBack()`), 늦게 나타난 content(`TryPendingFocus()`), 전환 중 key 거르기(`OnSceneKeyEvent()`), 거둔 key를 이어서 전달(`PassKeyOn()`, `FilterKeyEvent()`), property 보관과 복원(`OverrideProperty()`, `RestoreProperty()`), 탐색 root(`SyncPageAccessibilityRoot()`)를 추가했습니다.
- 상태는 private struct `Internal::NavigatorModalData`에만 둡니다. exported class의 크기와 virtual 함수 목록은 그대로이고, `NavigatorImpl`이 기존 virtual 함수 `OnFocusChanged()`와 `FilterKeyEvent()`를 override합니다.
- public API(`@SINCE_3_0.7`): `Navigator::SetPageAccessibilityRootEnabled()`, `IsPageAccessibilityRootEnabled()`와 이 API가 있음을 알리는 macro.
- extension API(`@SINCE_3_0.7`): `Extension::FocusManager::CancelTouchFocus()`, `Extension::View::RegisterAccessibilityDefaultLabel()`, `UnregisterAccessibilityDefaultLabel()`.
- `FocusManager`: Window가 focus를 얻을 때, 상위 View가 숨긴 View에는 focus를 주지 않습니다. `InteractiveTrait`: 다른 View에서 누르기 시작해 계속 누르고 있는 key로는 눌리지 않습니다. screen reader의 highlight를 가진 View가 화면에서 사라지면 알립니다.
- 문서(header, `wiki/` 영어·한국어, `docs/focus-navigation-refactoring.md`), sample, 수동 test를 새 동작에 맞췄습니다.
- 크기: library +2,008줄, 자동 test +10,788줄(Navigator case 216개 중 188개가 새 case), 문서·sample·수동 test +367줄. commit마다 build되고 관련 test가 통과하므로 commit 단위로 볼 수 있습니다.

### Examples
```cpp
// 앱 code 없이: key로 조작하는 사용자의 focus가 전환을 따라갑니다.
navigator.Push(detailPage); // detailPage의 첫 View가 focus를 받음
navigator.Pop();            // Push() 전에 focus를 가졌던 View로 돌아감

dialog.Post(navigator);     // Dialog content로 focus가 옮겨 가고, 아래 페이지는 focus를 받지 않음
dialog.Dismiss();           // Post() 전에 focus를 가졌던 View로 돌아감. Navigator 밖의 button도 같음
```

```cpp
// 데이터가 온 뒤에 button을 켜는 페이지: 켜지는 즉시 focus를 받습니다.
navigator.Push(loadingPage);
...
confirmButton.SetEnabled(true); // key로 조작하던 사용자라면 confirmButton이 focus를 받음
```

```cpp
// 다른 View에 focus를 주려면 callback이나 호출 뒤에 주면 됩니다. Navigator는 그대로 둡니다.
navigator.PageWillAppearSignal().Connect(this, &App::OnPageWillAppear); // 안에서 SetCurrentFocusView(searchField)
```

```cpp
// Back은 Window에 한 번 등록하면 모든 페이지와 Dialog에서, 전환 중에도 동작합니다. Navigator나 그것을 포함하는 View에 등록해도 됩니다.
window.KeyEventSignal().Connect(this, &App::OnWindowKey);
void App::OnWindowKey(Window window, KeyEvent event)
{
  if(event.GetState() != KeyEvent::DOWN || !Dali::IsKey(event, Dali::DALI_KEY_BACK)) return;
  if(!mNavigator.NavigateBack()) Quit(); // 진행 중인 전환을 끝내고, Dialog를 닫거나 페이지를 하나 뒤로 이동
}

// 한 페이지에서만 Back을 가로챌 때는 기존 signal을 씁니다.
mNavigator.BackRequestedSignal().Connect(this, &App::OnBackRequested); // true를 반환하면 뒤로 가지 않음
```

```cpp
// 창 전체를 덮는 Navigator: screen reader가 최상위 페이지 안에서만 탐색하게 합니다.
#ifdef DALI_UI_NAVIGATOR_HAS_PAGE_ACCESSIBILITY_ROOT_SWITCH
navigator.SetPageAccessibilityRootEnabled(true);
#endif
```

### Limits
- 전환 중에 Navigator 밖의 View에서 방향 key를 누르면 focus가 전환 중인 페이지로 들어갈 수 있습니다. 방향 key가 어디로 갈지 미리 알려 주는 API가 없어서 막지 못합니다.
- focus callback에서 선택 화면을 여는 필드: callback 안에서 바로 열면 닫은 뒤 다시 열리지 않습니다. 타이머나 데이터 도착 뒤에 열면 Navigator가 구별하지 못하므로, 앱이 `HiddenSignal()`까지 다시 열지 않아야 합니다. callback 안에서 자신을 가리는 page를 `Push()`하면 무시되고 log에 경고가 남습니다.
- **달라지는 동작**: 페이지에만 Back handler를 등록한 앱은 그 위에 Dialog가 떠 있는 동안 handler가 호출되지 않습니다. key가 current view인 Dialog로 가기 때문입니다. Dialog도 Back으로 닫으려면 Window, Navigator, 또는 그것을 포함하는 View에 등록합니다. 페이지에서 Back을 가로채는 용도로는 기존 `BackRequestedSignal()`이 있습니다.
- 아직 어떤 View도 focus를 가진 적이 없거나, focus를 거둔 Navigator가 숨겨져 있으면 Back은 Window만 받습니다.
- 일반 View를 `PushModal()`로 띄우면 그 View가 current view이므로, 닫힐 때까지 아래 페이지의 focus가 사라졌다가 돌아옵니다. `Toast` component는 Navigator를 쓰지 않으므로 해당하지 않습니다.
- 화면에 없던 Navigator는 다시 보인 뒤 첫 key나 표시된 focus가 있을 때까지 사용자가 key로 조작하는지 모릅니다.
- 누르고 있는 key를 구별하려면 platform이 반복 key에 표시를 해야 합니다. Tizen과 Windows adaptor는 하고, X11 adaptor는 하지 않습니다.
- rotary 입력(`CUSTOM_WHEEL`)과 screen reader의 두 번 두드리기는 전환 중에도 막지 않습니다.

### Verification
- commit 24개를 하나씩 build하고, 그 시점의 Navigator·Dialog test를 실행했습니다(`afce6aaa` 기준). 최신 devel로 rebase한 뒤에는 최종 상태에서 다시 실행했습니다. 모두 통과했습니다.
- 최종 상태: Navigator 216개, Dialog 141개, FocusManager 173개, InteractiveTrait 134개, View 20개, AT-SPI event capture 18개가 통과했습니다.
- 규칙을 하나씩 뺀 library로 test가 실패하는지 확인했습니다. 전용 test가 없는 조건은 두 개입니다(tree 탐색을 줄이는 조건, 두 번째 Window를 구분하는 조건. 후자는 별도 프로그램으로 확인).
- 화면 전환, key, touch, focus 변경, callback 안의 전환을 임의 순서로 섞은 3,630개 실행에서 규칙 위반과 crash가 없었습니다.
- 새로 추가한 실행 줄 가운데 97% 이상을 test가 실행합니다.
- 확인하지 않은 것: 실제 기기, 실제 screen reader의 음성, 입력기(IME), address sanitizer build, 최신 dali-core·dali-adaptor와 함께 한 build. 이 PC에 설치된 버전에 맞추려고, 이 PR과 무관한 파일 4개(`build/tizen/dali-ui-foundation/CMakeLists.txt`, `web-request.h/.cpp`, `utc-Dali-WebView.cpp`)는 이전 내용으로 두고 build했습니다.

🤖 Generated with [Claude Code](https://claude.com/claude-code)
