<!-- Independent adversarial review of the first design draft (option C, later withdrawn). Final report of a research subagent, 2026-12-03. Extracted verbatim from agent-a3a9b702f053dde67.jsonl; scratchpad paths rewritten to /home/jae/ai/locale-subtree-review. -->

**리뷰 요약 (설계 초안 C, 읽기 전용, 빌드·테스트 실행 없음)**

경로 표기는 초안과 같습니다: `core/`=`/home/jae/dali/dali-core/dali/`, `adaptor/`=`/home/jae/dali/dali-adaptor/dali/`, `ui/`=`/home/jae/dali/dali-ui/dali-ui-foundation/`.

## 1. 인용 확인: 81개 중 오류·과장 6건, 누락 1건

나머지 75개는 줄 번호와 주장이 코드와 맞았습니다.

1. **2.1 "locale 원천은 프로세스 전역 1개" (과장)**
   - `SetApplicationLocale` → `UpdateLocale`은 adaptor의 `LocaleState` 문자열만 바꾸고 `setlocale`은 호출하지 않습니다(`adaptor/internal/system/common/locale-context.cpp:70-80`).
   - 반면 `dgettext`(`ui/internal/localization/gettext-wrapper.h:58`)와 `FC_LANG`(`font-client-utils.cpp:373`)은 libc `LC_MESSAGES`를 읽습니다.
   - 그래서 `DevelApplication::SetApplicationLocale`을 호출하면 두 원천이 서로 달라집니다.
2. **2.4 "dali-ui는 on-scene layout root만 연결" (과장)**
   - layout root만 연결하는 것은 `ViewDataImpl` 캐시 경로(`view-data-impl.cpp:6525`)뿐입니다.
   - 다음 네 곳은 인스턴스마다 `LayoutDirectionChangedSignal`에 연결합니다: `label-impl.cpp:2202`, `input-field-impl.cpp:1632`, `input-editor-impl.cpp:1662`, `scroll-view-impl.cpp:157`.
   - 또 그 walk는 Actor 자식이 아니라 `mChildren`(View 자식)을 돕니다(`view-data-impl.h:1443-1445`). 그래서 C의 Actor 자식 walk와 "같은 원리"라고 볼 수 없습니다.
3. **2.6 / 4-B③ `layout-controller.cpp:56-72,419-455`를 "raw pointer key 때문의 tombstone·detach·재진입 방어"로 인용 (오류)**
   - 56-72는 dali-core가 `Process()` 뒤에도 processor 포인터를 참조해서 생긴 detach 목록입니다(주석 62-71).
   - 419-455는 예외 롤백용 `PendingBatchRollbackScope`입니다.
   - tombstone은 192-246·742에 있고, LayoutFinished 완료 기록용입니다.
   - 어느 것도 root를 raw pointer로 key한 탓이 아닙니다.
4. **2.5 / 4-B `layout-scale-manager-impl.h:233-234`를 per-window 표로 인용 (일부 오류)**
   - 233은 root map `mLayoutRoots`(`unordered_map<RefObject*, WeakHandle<View>>`)이고, window 표는 221·234입니다.
5. **2.3 결론(42행) "line break는 이미 호출 단위 API가 있음" (과장)**
   - ICU 경로 자체가 프로세스 단위 gate 뒤에 있습니다. `IsICULineBreakNeeded()`는 env `DALI_TEXT_ENABLE_ICU`(기본 0, `multi-language-support-impl.cpp:48,517-524`)이면서 `mLocale == "th_TH"`(`:49,1357-1360`)일 때만 참입니다.
   - 호출부는 `text-controller-impl-model-updater.cpp:215`, `async-text-loader-impl.cpp:647`입니다.
6. **2.3 캐시 행 `.h:240-242`, "singleton 캐시 1벌"**
   - `mFontIdLookupCache`(`.h:244`)가 빠졌습니다.
   - async loader마다 별도의 `FontClient`/`MultilanguageSupport`가 있습니다(`async-text-module-impl.cpp:48,52`).
7. **누락**
   - 2.2 사용처에 `View::SetTranslatableAccessibilityName/Description` binding이 없습니다(`view.h:2366,2375`, `view-data-impl.cpp:8908,8960`).
   - 2.3에 InputEditor의 locale 연결이 없습니다(`input-editor-impl.cpp:1670,2577-2580`).

## 2. 설계 C 결함 (blocking 2, should-fix 8, nit 5)

### [blocking] B1: override 수가 0으로 돌아오면 그동안 off-scene이던 View가 영구히 stale

- **근거**
  - E3는 "override가 있을 때만" 실행됩니다(5.9).
  - getter는 count가 0이면 APPLICATION을 반환합니다(5.4, 117행).
  - `mEffectiveLocale`은 disconnect 때 초기화하지 않는 "last notified" 값입니다(5.3).
- **시나리오**
  1. 보조 윈도우 W2에 `SetWindowLocale(W2, "ar")`를 걸고, 그 안의 Label L이 아랍어 binding을 표시합니다.
  2. W2가 소멸합니다. L은 W2 teardown 중에 disconnect됩니다(`layout-scale-manager-impl.cpp:60` 주석).
  3. E6로 count가 0이 됩니다.
  4. 앱이 L을 W1에 `Add`합니다. E3가 생략되므로 L은 아랍어 텍스트 그대로이고 signal도 없습니다. binding 재적용은 `SetBindingResource`나 `RefreshBindings`에서만 일어납니다(`ui-localization-manager-impl.cpp:413-415, 639-679, 702-708`).
  5. 이후 무관한 View에 `SetLocale`이 호출돼 count가 다시 0보다 커지면, L의 `GetEffectiveLocale()`이 stale한 "ar"로 바뀝니다.
- **수정안**: E3 gate를 `count > 0 || mEffectiveLocale != APPLICATION`으로 바꿉니다. 연결당 비교 1회라 I4가 유지됩니다.

### [blocking] B2: E3의 "pre-order라 조상 값이 이미 최신"은 콜백 중 `Add`가 있으면 거짓

- **근거**
  - core는 subtree 전체를 먼저 on-scene으로 표시한 뒤(`core/.../actor-parent-impl.cpp:623`) 목록 순서대로 통지합니다(`actor-impl.cpp:1748-1750`).
  - 콜백 안의 `Add`는 그 자리에서 중첩 `ConnectToScene`을 돕니다(`actor-impl.cpp:2095-2099`). 그 자식은 바깥 목록에 들어가지 않습니다.
- **시나리오**: base 호출을 먼저 해도 발생합니다.
  1. Card의 OnScene 콜백(또는 base 호출 뒤의 override)이 내부 content View에 Label을 `Add`합니다.
  2. Card는 윈도우 A(APPLICATION)에서 B(window locale "ar")로 옮겨지는 중입니다.
  3. Label의 E3는 아직 자기 E3를 거치지 않은 content의 stale 값(APPLICATION)을 복사합니다.
  4. 이어서 content의 E3가 돌지만 O(1)이라 content만 갱신합니다. Label은 영구히 APPLICATION으로 남습니다.
- **추가 영향**: 통지 루프 동안 아직 통지받지 않은 View의 `GetEffectiveLocale()`도 stale을 돌려줍니다. 5.4의 "kept current" 주장이 거짓입니다.
- **core 방향 처리와의 차이**: core는 매 `Add`에서 `SetParent` 뒤에 push합니다(`actor-parent-impl.cpp:126` 다음 `:135`). 그래서 이 문제가 없습니다.
- **수정안 (둘 중 하나)**
  - E3를 부모 캐시가 아니라 actor 사슬의 명시값으로 해석합니다(O(depth)).
  - 또는 콜백이 끝난 뒤 상위에서 subtree walk를 합니다. `OnChildAdd`는 자식 연결 콜백 뒤에 실행됩니다(`:126-131`).

### [should-fix]

- **S1. walk 중 inline 통지(①→②→③→④)**
  - (a) ② signal이 자손 갱신보다, 그리고 자기 자신의 ③ 재번역보다 먼저 나갑니다. handler는 이전 값과 이전 텍스트를 봅니다.
  - (b) handler나 binding 콜백이 형제를 Remove·Raise하면 index walk가 그 형제를 건너뜁니다. 건너뛴 View는 이후 이벤트가 없어 영구히 stale입니다. `mChildren`은 `Dali::Vector<View>`(`view-data-impl.h:2114`)라 range-for로 돌면 UB입니다.
  - (c) handler가 조상에 `SetLocale`을 걸면, 중첩 walk가 끝난 뒤 바깥 walk가 옛 값을 계속 내려보냅니다.
  - core도 이 문제 때문에 snapshot을 씁니다(`actor-impl.cpp:1736`).
  - 수정안: 2단계로 나눕니다. 먼저 값 갱신과 변경 View 수집만 하고, 그다음 각 View를 재검증하면서 ③ → ④ → ② 순서로 통지합니다.
- **S2. ④(text View 무효화)의 전달 방식이 비어 있음**
  - virtual 없이 가장 쉬운 길은 Label/InputField/InputEditor가 자기 `View::LocaleChangedSignal`에 연결하는 것입니다.
  - 그러면 Label이 하나라도 있는 앱에서는 E4의 "연결 0개면 비용 0"이 깨집니다. override가 0개인 앱도 앱 locale이 바뀔 때마다 모든 윈도우를 walk합니다(I4 위반).
  - 각 Label은 기존 Adaptor slot(`label-impl.cpp:2206, 3379-3383`)과 E4 signal로 두 번 무효화됩니다.
  - 수정안: signal이 아닌 내부 경로를 명시합니다. 예를 들어 세 text control 타입 분기나 내부 attachment를 쓰고, APPLICATION View는 E4 대상에서 뺍니다.
- **S3. `SetLocalizedStringOverride` overload가 기존 호출을 깨뜨림**
  - 함수 포인터 타입 overload가 둘이 되면 `SetLocalizedStringOverride(nullptr)`가 모호해져 컴파일되지 않습니다.
  - 기존 UTC가 정확히 그렇게 호출합니다(`automated-tests/.../utc-Dali-UiLocalizationManager.cpp:518`). impl 쪽에도 같은 호출이 있습니다(`ui-localization-manager-impl.cpp:499`).
  - "추가만" 원칙 위반이므로 다른 이름으로 바꿔야 합니다.
- **S4. 윈도우 소멸과 SceneHolder 범위**
  - dali-ui에는 윈도우 소멸 통지가 없습니다. 선례도 lazy prune합니다(`layout-scale-manager-impl.h:198-214`, 210행 "waits for the next…").
  - 그래서 count가 줄지 않고 fast path가 조용히 꺼집니다. prune 지점과 count 재계산을 명시해야 합니다.
  - `SetWindowLocale(Dali::Window)`는 `OffscreenWindow`(`offscreen-window-impl.h:40`)를 지정할 수 없습니다. `Window::Get`이 빈 handle을 돌려주므로(`layout-scale-manager-impl.cpp:466-471`) 그 안의 View는 윈도우 항을 갖지 못합니다(R1 범위 명시 필요).
- **S5. locale tag 형식 불일치**
  - 5.2는 BCP 47을 약속하지만 `NormalizeLanguageTag`는 POSIX 형식을 거부하고 소문자로 바꿉니다(`adaptor/devel-api/text-abstraction/shaping.h:40-56`).
  - APPLICATION 값은 POSIX 형식입니다(`application-devel.h:129` 예시 "ko_KR", `locale-context.cpp:75`).
  - 소비자마다 기대하는 형식도 다릅니다: `"th_TH"` 비교(`multi-language-support-impl.cpp:49`), `hyph_en_US` 사전 이름(`hyphenation-impl.cpp:48,118`).
  - 그 결과 `GetEffectiveLocale()`이 형식이 섞인 값을 내고, `b.SetLocale(a.GetEffectiveLocale())`이 실패할 수 있습니다. 정규형 하나와 소비자별 변환을 정해야 합니다.
- **S6. 같은 언어에 번역 원천이 두 개**
  - APPLICATION 경로는 `dgettext`를 그대로 씁니다. 그런데 `SetApplicationLocale`은 libc locale을 바꾸지 않습니다(인용 오류 1).
  - `SetApplicationLocale("ar_EG")` 이후 APPLICATION View는 이전 언어로 남고, 명시 "ar" View만 아랍어로 나옵니다. E4 signal은 나가는데 번역은 바뀌지 않습니다.
  - APPLICATION도 시스템 API로 보낼지 결정이 필요합니다.
- **S7. View가 아닌 binding target**
  - 공개 API는 `BaseHandle` target을 받습니다(`ui-localization-manager.h:380`).
  - 5.6은 View target만 해석하고, E1 ③은 "그 View의 binding만" 갱신합니다.
  - 그래서 "ar" subtree 안의 non-View Actor에 걸린 binding은 APPLICATION으로 번역되고 갱신되지도 않습니다.
- **S8. R3 누락(접근성)**
  - role·action 문자열은 `dgettext("dali-ui")`로 가져옵니다(`view-accessible.cpp:84-94`).
  - AT-SPI `dali.a11y.locale` 속성은 프로세스 locale입니다(`bridge-accessible.cpp:58-64`).
  - 지원 범위에 넣든 non-goal로 두든 명시가 필요합니다.

### [nit]

- **N1.** off-scene에서 명시 "ar"로 만든 subtree는 off-scene에서도 이미 `GetEffectiveLocale()`이 "ar"입니다. 그런데 첫 연결 때 캐시 초기값 APPLICATION과 비교하므로 모든 View가 signal과 재번역을 받습니다. 5.2의 "값이 바뀔 때만 emit" 문구와 모순됩니다.
- **N2.** 5.7 line break는 locale만 넘겨서는 부족하고, ICU gate(`:593, 1357-1360`)도 호출 단위로 바꿔야 합니다. 또 I7은 현재도 지켜지지 않습니다. async font fallback이 worker에서 `setlocale`을 읽습니다(`async-text-module-impl.cpp:48` → `font-client-utils.cpp:373`).
- **N3.** 5.8 대안(윈도우 최상위 View에 명시 방향 지정)은 텍스트에 닿지 않습니다. Label/InputField/InputEditor는 연결 시 root layer 방향을 읽고(`label-impl.cpp:4103-4107`, `input-field-impl.cpp:2000-2004`, `input-editor-impl.cpp:2031-2035`), LOCALE 모드도 root layer를 읽습니다(`text-controller-impl.cpp:748-750`).
- **N4.** EXIT ghost에서는 누락이나 이중 통지를 찾지 못했습니다. ghost는 host의 actor 자식으로 남기 때문입니다(`view-data-impl.cpp:2692-2697`). 다만 `mChildren` 기반 walker(`ResetSubtreeScaleAndLayoutCaches` `:6389`, `InvalidateSubtreeLayoutForDirectionChange`)를 재사용하면 ghost가 빠지므로, 구현 시 재사용 금지를 명시해야 합니다.
- **N5.** "View당 약 4바이트"는 `ViewDataImpl`의 의도적 packing(`view-data-impl.h:2027-2030`)을 기준으로 검증되지 않았습니다.

### 반증되어 제외한 항목

- **async 결과 덮어쓰기**: 새 요청이 진행 중인 task를 취소합니다(`text-visual.cpp:3035-3038`).
- **같은 locale 사이 reparent의 이중 통지**: E3가 last-notified 값과 비교하므로 나가지 않습니다.
- **Layer 등 non-View actor 경유**: walk가 Actor 자식 기준이라 문제없습니다.

## 3. 불변식(3.2) 대조

- **새 virtual**: 5.x 본문 자체는 요구하지 않지만, ④ 전달 방식이 비어 있습니다(S2). banner는 새 hook을 `Extension` interface에 두라고 하는데(`view-impl.h:1029-1030`), I1에는 이 선택지가 빠져 있습니다.
- **friend**: 필요 없습니다. LocaleRegistry는 `ViewDataImpl::Get(ViewImpl&)`(`view-data-impl.h:152-154`)로 충분합니다.
- **override가 0일 때 동작 변화**: S3(소스 호환 깨짐)이 있고, S2를 signal로 구현하면 비용 증가와 이중 무효화가 생깁니다. B1 수정안은 연결당 비교 1회만 늘어 I4를 유지합니다.

## 4. Steelman

### A (core Actor property)

- **A의 장점**
  - B1·B2가 구조적으로 생기지 않습니다. core는 매 `Add`(`actor-parent-impl.cpp:135`)와 set(`actor-impl.cpp:2015-2026`)에서 scene 상태와 콜백 순서에 상관없이 값을 push합니다. 값이 바뀐 actor에만 emit합니다(`:699-704`). off-scene 조회도 O(1)입니다(`actor-impl.h:2280-2282`).
  - 윈도우 항을 따로 만들 필요가 없습니다. adaptor가 이미 모든 SceneHolder의 root layer에 값을 씁니다(`adaptor-impl.cpp:1628-1636`; `WindowContainer`는 `SceneHolder*`, `adaptor-impl.h:764`). 그래서 S4가 사라지고 OffscreenWindow도 포함됩니다. S7(non-View target)도 사라집니다.
- **초안 기각 이유에 대한 반박**
  - 이유 4(Add마다 비용)는 core 방향 구현이 값이 같아도 재귀를 계속해서 생긴 비용입니다(`:705-711`). eager 불변식 아래에서는 "값이 같으면 중단"이 안전하므로, 미사용 시 비용은 Add당 비교 1회입니다.
  - 이유 2(Actor마다 문자열)는 C도 똑같은 interning(LocaleId)을 둡니다.
- **여전히 유효한 반론**: I8(core에 소비자 없음), core API/ABI 범위, 재번역용 dali-ui walk는 A에서도 필요하다는 점(`view-data-impl.cpp:7368-7398`).

### B (dali-ui inherit flag + locale-root map)

- **이유 ③(raw pointer 수명 관리 복잡도)**: 잘못된 인용(인용 오류 3)에 기반합니다. 값 전파용 root map 선례는 `LayoutScaleManagerImpl::mLayoutRoots`(`layout-scale-manager-impl.h:233`)이고, 수명 처리는 약 10줄입니다(`.cpp:162-170` 만료 erase, `233-240` 주소 재사용 rebinding). 표의 "LayoutController 수준 복잡도" 평가는 부당합니다.
- **이유 ①(조상 walk 비용)**: C의 off-scene 경로도 같은 알고리즘입니다. 1비트 flag를 두면 root가 아닌 hop은 비트 검사로 끝납니다.
- **이유 ②(subtree walk 필요)**: C도 E1/E2에서 똑같이 필요합니다.
- **B의 장점**: per-View effective 캐시가 없으니 B1·B2 같은 stale getter 결함이 없습니다. 재번역 판단용 LocaleId는 BindingInfo에 두면 됩니다.
- **선례 정합**: effective scale 선례는 eager per-View E3가 아니라 lazy memo와 연결 root의 subtree reset(`view-data-impl.cpp:4322, 4339`)입니다. 초안은 이것을 C의 선례로 들었지만 실제로는 B 쪽에 더 가깝습니다.
