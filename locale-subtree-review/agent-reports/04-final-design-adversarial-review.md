<!-- Independent adversarial review of the FINAL design (sections 0, 5, 8-11), 2026-12-03. Extracted verbatim from agent-ac7106c2753ae2402.jsonl. Verification of its findings: main report section 12. -->

# 최종 설계 적대적 검토 결과 (§0·5·8–11, 읽기 전용)

차단 2건, 수정 필요 6건, 고려 사항 6건을 찾았습니다. 아무것도 수정·빌드·실행하지 않았습니다.

경로 약어:
- `core/` = /home/jae/dali/dali-core/dali/
- `adaptor/` = /home/jae/dali/dali-adaptor/dali/
- `ui/` = /home/jae/dali/dali-ui/dali-ui-foundation/
- `ac/` = /home/jae/dali/app-core/tizen-cpp/app-core-cpp/
- "문서 N줄" = /home/jae/ai/locale-subtree-review.md의 줄 번호

## 차단 (blocking)

### B1. 부모 없는 actor(root layer 포함)는 `""`로 되돌려도 애플리케이션 locale로 돌아가지 않습니다
- **실패 시나리오:** `SetWindowLocale(w,"ja_JP")` 다음에 `SetWindowLocale(w,"")`을 부릅니다.
  - 설계는 push 규칙을 방향 구현과 "같음"으로 둡니다(§5.2, 문서 260줄).
  - 그런데 방향 코드는 부모가 있을 때만 값을 끌어옵니다: `core/internal/event/actors/actor-impl.cpp:2028-2038` `if(inherit && mParent) { mParentImpl.InheritLayoutDirectionRecursively(GetParent()->mLayoutDirection); }`.
  - root layer는 부모가 없습니다. 그래서 `mInheritLocale=true`가 되어도 `mLocale="ja_JP"`가 남고, 자손도 계속 `ja_JP`입니다.
  - §10.3(문서 621줄)의 "`""`이면 애플리케이션 locale" 계약과 D-2의 방향 복귀가 같이 깨집니다.
  - 분리된 subtree 루트에서 `View::SetLocale("")`을 불러도 같은 결과입니다.
- **수정:**
  - "상속 + 부모 없음이면 빈 값(`ConstString()`)을 대입하고 push"를 core 규칙으로 명시합니다.
  - `Remove`는 값을 유지하므로(문서 264줄) "분리된 actor는 마지막 상속값을 보고한다"를 문서화합니다.
  - UTC를 추가합니다: root layer 지정 후 해제, 부모 없는 actor 해제.

### B2. D7(`SetApplicationLocale` → `app_core_locale_manager_set_language` 위임)의 스레드·재진입 문제
- **단일 스레드 모드: 동기 재진입**
  - `ac/app_core_base.cc:919-930`의 `SetAppLanguage`는 다음 순서로 실행합니다: `vconf_ignore_key_changed` → `UpdateLang`(setenv, `setlocale`) → `InvokeCallback(lang, LANG_CHANGE)`. `InvokeCallback`(:114-124)은 등록된 이벤트를 즉시 호출합니다.
  - 그래서 DALi의 언어 변경 경로 전체가 앱의 `SetApplicationLocale` 호출 안에서 돌아갑니다:
    - `adaptor/internal/application-model/normal/appmodel-normal-tizen.cpp:614-631`
    - → `Application::OnLanguageChanged`(`adaptor/internal/adaptor/common/application-impl.cpp:265-273`)
    - → `PreLanguageChanged`(`application-controller-impl.cpp:288-294`)
    - → `NotifyLanguageChanged`
  - 결과 1: `Adaptor`/`Application::LanguageChangedSignal`을 새로 발행합니다. 현재 `SetApplicationLocale`은 이 signal을 발행하지 않습니다.
  - 결과 2: 위임 뒤 기존 `UpdateLocale`(`adaptor-impl.cpp:1564-1585`)까지 돌면 FontClient 캐시 삭제가 2번 일어납니다.
  - 결과 3: `LanguageChangedSignal` 핸들러 안에서 **다른** 언어로 `SetApplicationLocale`을 부르면, 중첩 발행이 `core/public-api/signals/base-signal.cpp:79-91,409` "Cannot call Emit() from inside Emit()"로 버려집니다. 앞서 호출된 slot은 새 언어 변경을 받지 못합니다.
  - 반대로 같은 값이면 `InvokeCallback`이 중복을 걸러 콜백 자체가 오지 않습니다(:119). 그래서 "콜백에만 의존"하는 구현도 성립하지 않습니다.
- **UI 스레드 모드**
  - D7은 조건 없이 "Tizen에서" 위임합니다(문서 473줄, §10.2). 앱은 UI 스레드에서 호출하므로 setenv, `setlocale`, vconf 호출이 UI 스레드에서 main loop와 경쟁합니다.
  - 이 모드에서는 DALi의 `AppEvent`가 등록되지 않습니다(`appmodel-normal-tizen.cpp:454-457` `if(!mUseUiThread)`). 대신 task 측 `OnLangChanged`(:367-389, 경로 `app-core-ui-cpp/app_core_task_base.cc:137-138`)가 UI 스레드에서 실행됩니다. 이때 `GetTaskObserver().OnTaskLanguageChanged()`(:384)도 UI 스레드에서 불립니다.
  - D4는 번역만 막고 D7은 막지 않습니다.
- **수정:**
  - UI 스레드 모드(또는 main 스레드가 아닌 호출)는 현행 DALi 전용 경로를 유지합니다.
  - 단일 스레드에서는 재진입 플래그를 두어 `LocaleState` 갱신을 한 번만 하고, 자기 호출로 생기는 signal 발행 여부를 정해 문서화합니다.
  - 콜백이 오지 않는 경우(같은 값)도 처리합니다.

## 수정 필요 (should-fix)

### S1. D7의 입력 형식 문제와 되돌릴 수 없는 동작
- **BCP 47 입력:** `adaptor/devel-api/adaptor-framework/application-devel.h:129`는 "in BCP 47 format (e.g., "en_US", "ko_KR")"라고 문서화합니다. `"ko-KR"`을 그대로 위임하면:
  - `LC_ALL=ko-KR`(`ac/app_core_base.cc:871`) → `setlocale` 실패 → `setlocale(LC_ALL,"en_US.UTF-8")`(:874)로 프로세스 전체가 en_US가 됩니다.
  - `LANGUAGE=ko-KR`은 그대로 남습니다.
  - 그런데도 `set_language`는 성공을 반환합니다(`ac/api/app_core_base.cc:49-58`, null만 검사).
  - 현재는 같은 호출이 DALi 상태만 바꿉니다.
- **복귀 불가:** 시스템 언어 추종을 해제하는 코드(:924-925)는 있지만 다시 등록할 API가 없습니다.
  - 등록은 시작 시 `SetDefaultEvents`(:310)뿐입니다.
  - `SetAppLanguage("")`는 아무것도 하지 않습니다(:920-921).
  - DALi `SetApplicationLocale("")`은 오류로 반환합니다(`adaptor-impl.cpp:1567-1571`).
- **수정:**
  - 위임 전에 `CanonicalizeLocale`로 POSIX 이름으로 바꾸고, 실패하면 위임하지 않습니다.
  - 복귀 불가를 `application-devel.h`에 명시하거나, reset 경로를 추가합니다(app-core 지원 필요).

### S2. 정규형이 `View::SetLocale` 한 곳에서만 강제됩니다
- **정규화를 거치지 않는 경로:**
  - raw `SetProperty(DevelActor::Property::LOCALE, …)`
  - dali-ui Builder JSON: `ui/internal/builder/builder-impl.cpp:1435` `GetPropertyIndex(key)` → :1415 `handle.SetProperty`
  - OffscreenWindow: §10.3은 "root layer property 직접 지정"
  - `SetWindowLocale`: 정규화 언급이 없습니다(문서 621줄)
  - D8 위젯 Context 언어: `ac/app_core_locale_manager.cc:175` `language_ = resolved`이고, `ac/app_core_text_lookup_private.cc:41,140`에 따라 값이 `"ja_JP.UTF-8"`입니다.
- **결과:**
  - `"ko-KR"`이면 app-core 후보 `"ko-KR.UTF-8"`, `"ko-KR"` 모두 `newlocale`에 실패합니다 → `INVALID_PARAMETER` → D6 대체로 조용히 앱 언어가 됩니다.
  - `"ja_JP.UTF-8"`과 `"ja_JP"`는 서로 다른 interned 값이라 D5 캐시 key와 앱의 값 비교가 갈라집니다.
  - 기존 정규화 선례(`adaptor/internal/system/common/locale-context.cpp:70-75`, `'.'`에서 자름)를 따르면 `sr_RS.UTF-8@latin`이 `sr_RS`가 되어 `@latin`이 사라집니다.
- **수정:**
  - 정규화를 소비 경계로 옮깁니다: `DevelLocalization::*`는 입력을 항상 정규화하고, `View::GetLocale`·`GetEffectiveLocale`·`GetWindowLocale`은 정규형을 반환하며, D8은 기록 전에 정규화합니다.
  - codeset만 제거하고 `@modifier`는 유지합니다.
  - `sr-Latn-RS` ↔ `sr_RS@latin` 같은 script subtag ↔ modifier 대응표를 정의합니다.

### S3. D-2에서 root 방향을 누가 쓰는지 정해지지 않아 writer 두 개가 충돌합니다
- **현재 adaptor 동작:** 앱 locale이 바뀔 때마다 모든 root를 덮어씁니다.
  - `adaptor/internal/adaptor/common/adaptor-impl.cpp:1628-1636` `for(auto& window : mWindows) … SetProperty(LAYOUT_DIRECTION, mRootLayoutDirection)`
  - 시작 시 :430-434, `AddWindow` :696-702도 같습니다.
- **설계의 빈틈:** §11.4(문서 682-684줄)는 "갱신"이라고만 하고 주체가 없습니다. §7.1(문서 391줄)은 방향 연동을 P4(선택)로 둡니다.
- **실패 시나리오:** dali-ui `SetWindowLocale`이 방향까지 쓰고 adaptor 변경이 늦게 들어가면, 시스템 언어가 한 번 바뀌는 것만으로 아랍어 윈도우가 LTR로 돌아갑니다.
- **같은 root `LOCALE`에도 writer가 둘입니다:** 위젯 윈도우에서 앱의 `SetWindowLocale`과 D8 listener가 서로 덮어씁니다. `AddListener`는 base 언어가 바뀔 때도 호출됩니다(`ac/app_core_locale_manager.hh:102` "Called when GetLanguage() changes").
- **수정:**
  - adaptor를 root 방향의 단일 owner로 둡니다: `AddWindow`에서 root layer의 `DevelActor::LocaleChangedSignal`에 연결하고, `SetRootLayoutDirection`은 root `LOCALE`이 비어 있지 않은 윈도우를 건너뜁니다.
  - dali-ui는 `LOCALE`만 씁니다.
  - 위젯 윈도우의 우선순위 규칙을 명시합니다.
  - adaptor 변경을 dali-ui보다 먼저(또는 동시에) 배포합니다.

### S4. D-2는 텍스트 `LayoutDirectionMode::LOCALE`의 의미를 바꾸며, §11.4의 "추가 변경 없이 따라옴"은 사실이 아닙니다
- **문서화된 의미가 바뀝니다:**
  - 공개 문서: `ui/public-api/text/text-enumerations.h:102-105` "based on the system locale", wiki `/home/jae/dali/dali-ui/wiki/Localization-&-Multilingual-UI.md:473`(kr 쌍 포함).
  - LOCALE 모드는 SceneHolder root 방향을 읽습니다(`ui/internal/text/controller/text-controller-impl.cpp:744-751`). 그래서 D-2만으로 의미가 "윈도우 locale"로 바뀝니다.
  - §11.5(문서 693줄)는 D-4만 I7(텍스트 담당자 승인) 대상이라고 봅니다. 하지만 D-2도 텍스트 동작 변경입니다.
- **이미 연결된 컨트롤은 따라오지 않습니다:**
  - root 방향은 연결 시에만 캐시됩니다: `ui/integration-api/label-impl.cpp:4103-4108` `mController->SetLayoutDirection(window.GetRootLayer().GetEffectiveLayoutDirection())`, `input-field-impl.cpp:2000-2005`, `input-editor-impl.cpp:2036`.
  - 이 캐시는 BIDI 문단 방향에 쓰입니다: `text-controller-impl-model-updater.cpp:369` `impl.mLayoutDirection`.
  - `InvalidateLayoutDirectionData`(text-controller-impl.cpp:628-646)는 다시 읽지 않습니다.
  - 따라서 `SetWindowLocale`로 방향을 뒤집어도 화면에 있는 Label은 옛 방향으로 bidi를 계산합니다.
- **수정:**
  - D-2를 I7 항목으로 분류하고 공개 문서와 wiki를 갱신합니다.
  - 캐시를 다시 읽게 하는 변경은 P3에 넣습니다.
  - 또는 LOCALE 모드가 앱 locale 방향을 계속 읽게 해 현재 의미를 유지합니다.

### S5. D8에서 기본 위젯 윈도우가 재사용됩니다
- **동작:**
  - 첫 인스턴스는 앱 기본 윈도우를 씁니다: `adaptor/internal/application-model/widget/tcore/widget-base-tizen-tcore.cpp:104-106` `if(GetWidgetCount() == 0) window = GetWidgetWindow()`, `adaptor/internal/system/tizen/widget-application-impl-tizen.cpp:262-265` `return GetWindow()`.
  - `DeleteWidget`(:220-232)은 목록에서만 지우므로, 다음 인스턴스가 같은 윈도우를 다시 받습니다.
- **실패 시나리오:** "앱 언어를 따르면 빈 값으로 둔다"를 "쓰지 않음"으로 구현하면 이전 인스턴스의 명시 locale이 남습니다.
- **수정:**
  - bind할 때 명시값 또는 `""`를 항상 기록합니다.
  - `OnDestroy`(:165-194)에서 `""`로 복원하고 `RemoveListener`를 호출합니다.
  - ecore 위젯 모델은 C++ Context를 쓰지 않으므로 미지원임을 명시합니다(Context는 tcore 파일에서만 grep됨).

### S6. core `LocaleChangedSignal`과 "빈 값이 아닌" `View::GetEffectiveLocale()`의 의미가 어긋납니다
- **설계 내용:**
  - getter는 빈 값이면 `GetLocaleFull()`을 돌려줍니다(문서 614줄).
  - 앱 locale이 바뀌어도 core에 저장된 값은 그대로이므로 core signal이 나가지 않습니다(문서 356줄).
  - 그런데도 앱에는 `DevelActor::LocaleChangedSignal(view)`를 바로 쓰라고 권합니다(문서 615줄).
- **실패 시나리오:** 날짜·숫자 포맷을 그 signal로만 갱신하는 앱은 앱 언어 변경을 놓칩니다. getter 값은 바뀌는데 통지가 오지 않습니다.
- **수정:**
  - dali-ui wrapper signal을 필수로 하고 "resolved 값이 바뀜"으로 정의합니다: core signal에 더해, 저장값이 빈 view에는 `Adaptor::LocaleChangedSignal`도 전달합니다.
  - 또는 두 signal을 모두 연결하라는 규칙을 API 문서에 명시합니다.

## 고려 사항 (consideration)

- **C1. `ConstString`의 빈 값 표현이 둘입니다.**
  - 생성자는 `""`도 intern합니다(`core/internal/common/const-string.cpp:317-320`). `SetString("")`만 `nullptr`로 만듭니다(:328-338). `operator==`는 포인터 비교입니다(`const-string.h:105-109`).
  - 기본값(`nullptr`)과 intern된 `""`가 다르게 비교되어 "같으면 중단"이 실패하고, 불필요한 signal이 발행됩니다.
  - 빈 값을 `ConstString()`으로 통일해야 합니다.
- **C2. binding target별 연결의 비용과 범위**
  - 연결할 때마다 actor당 `BaseSignal` 하나가 힙에 생깁니다(`core/public-api/signals/dali-signal.h:181-187` lazy `new BaseSignal()`, 멤버 약 72B `base-signal.h:258-265`). 기능을 쓰지 않는 앱도 번역 binding과 텍스트 컨트롤마다 이 비용을 냅니다. §4(문서 200줄)의 "16바이트"는 과소 추정입니다.
  - apply 중에 도착한 target별 refresh는 전체 refresh로 승격됩니다(`ui/internal/ui-localization-manager-impl.cpp:536-540,641-645`). 이 경우 R4("영향받는 대상만 갱신")가 깨집니다.
  - 주소 재사용 경로(:277-293)에서 "연결됨" 상태도 초기화해야 합니다.
  - 제안: 대기 target 집합을 두거나, core에서 프로세스 단위 통지 하나를 제공합니다.
- **C3. D5 캐시와 명시 locale 경로**
  - 복수형 캐시 key에 `n`이 들어가 카운터 문자열마다 항목이 무한히 늘어납니다.
  - 명시 locale 경로(문서 328줄)에는 현행 빈 id / bypass / 빈 domain 처리 단계(impl.cpp:175-213)가 빠져 있습니다.
- **C4. 접근성 locale은 적은 비용으로 고칠 수 있습니다.**
  - `dali.a11y.locale`는 이미 객체별 ReadingMaterial에 실립니다(`adaptor/internal/accessibility/bridge/bridge-accessible.cpp:58-69,630`). 값만 프로세스 locale입니다.
  - P1 이후 effective locale로 바꾸면 TTS 음성이 subtree를 따릅니다. P4보다 앞당길 만합니다.
- **C5. UI 스레드 판별과 문서화**
  - `adaptor/internal/thread/common/thread-settings-impl.h:51-62`의 `GetThreadId()`와 `GetMainThreadId()`(linux 구현은 `getpid`)를 비교하면 모드 플래그 없이 판별할 수 있습니다.
  - UI 스레드 모드에서는 `GetEffectiveLocale`이 명시 locale을 돌려주지만 번역은 앱 언어입니다. 이 차이를 문서화해야 합니다.
- **C6. 그 밖의 누락**
  - 단계표: D8과 D-2는 P1(core)이 필요한데 §7.1 어느 단계에도 없고, P0(adaptor)이 P1보다 앞에 있습니다.
  - 테스트: dali-ui UTC는 실제 `dali3-adaptor`에 링크하고 adaptor 심볼을 테스트용 구현으로 덮어씁니다(`/home/jae/dali/dali-ui/automated-tests/src/dali-ui-foundation/CMakeLists.txt:116,152-154`). 이 PC에서는 실제 래퍼가 항상 false이므로, 명시 locale 경로를 덮으려면 `DevelLocalization` stub이 필요합니다(patch coverage 90% 기준).
  - 문서: wiki EN/kr :432-445, :473, `text-enumerations.h:103`, `application-devel.h:129`를 갱신해야 합니다.
  - Builder: 새 signal 이름을 `layoutDirectionChanged`처럼 등록해야 합니다(`core/internal/event/actors/actor-impl.cpp:179,256,322`).
  - ConstString pool은 append-only입니다(`const-string.h:41-43`). 임의 문자열을 쓰는 데이터 기반 앱에서는 계속 커지지만 영향은 낮습니다.

## 반박되어 제외한 후보

1. **`"locale"` property 이름 충돌:** dali-ui, dali-toolkit, dali-csharp-binder 모두 없습니다(grep 0건). 유일한 `"LOCALE"`은 `ui/internal/text/text-enumerations-impl.cpp:67`의 enum 문자열표입니다.
2. **Actor property 개수를 세는 UTC:** 깨지지 않습니다.
   - core UTC는 상대 비교만 합니다: `utc-Dali-Handle.cpp`, `utc-Dali-TypeRegistry.cpp:3237`. CameraActor UTC는 일부 목록만 봅니다.
   - `utc-Dali-Actor.cpp:6676-6677`의 끝 index는 property를 하나 추가해도 계속 무효입니다.
   - index 범위는 10000까지 허용됩니다(`property-index-ranges.h:43`). 표 순서는 static_assert로 검사됩니다(`property-helper.h:38-42`).
3. **Signal 메모리:** 포인터 8B이고 lazy 할당입니다(`dali-signal.h:170-194`). 설계의 8B 추정이 맞습니다.
4. **ConstString pool 스레드 안전성:** pool은 mutex로 보호됩니다(`const-string.cpp:164,308`).
5. **"같으면 중단" vs 연결 콜백 중 중첩 `Add`:** 안쪽 push는 콜백이 끝난 뒤 owner 값을 읽습니다(`actor-parent-impl.cpp:135`). 일관성이 유지됩니다.
6. **`OnSceneConnection` 중의 이전 값 읽기:** 같은 `AddChild` 안에서 push와 signal이 바로 이어집니다. signal로 갱신하는 소비자는 정확하고, 중복 번역 비용만 생깁니다.
7. **root layer 밖의 layer:** overlay layer도 root의 자식입니다(`scene-impl.cpp:270-280`). dali-ui는 별도 Window를 만들지 않습니다. OffscreenWindow도 `offscreen-window.cpp:53`에서 `AddWindow`로 등록됩니다.
8. **D7의 무한 재귀:** `InvokeCallback`이 같은 값을 걸러내므로 깊이 2에서 끝납니다. B2의 중첩 발행 문제로 축소했습니다.
9. **target별 연결의 O(N²) 해제와 중복 연결:** ConnectionTracker는 hash Insert/Erase입니다(`connection-tracker.cpp:190-210`). 같은 callback 재연결은 무시됩니다(`base-signal.cpp:452-460`).
10. **새 overload 모호성·이름 가림:** `GetLocalizedString`에 기존 3-인자 overload가 없습니다(`ui-localization-manager.h:262,272`). dali-ui 헤더에 `Set/GetLocale`도 없습니다.
