## 2. DALi 현재 구조 (코드 근거)

기준 커밋: dali-core `17ddbd757`(2026-12-02), dali-adaptor `504461513`(2026-12-01), dali-ui `1b687485`(2026-12-03).
경로 표기: `core/` = `~/dali/dali-core/dali/`, `adaptor/` = `~/dali/dali-adaptor/dali/`, `ui/` = `~/dali/dali-ui/dali-ui-foundation/`.

### 2.1 locale의 원천은 프로세스 전역 1개입니다

| 항목 | 내용 | 근거 |
|---|---|---|
| 저장소 | 함수 내부 `static LocaleState{languageCode, localeName}` 하나 | `adaptor/internal/system/common/locale-context.cpp:34-44` |
| 초기값 | `setlocale(LC_MESSAGES, NULL)` | `locale-context.cpp:47-58` |
| 변경 경로 1 | 플랫폼 언어 변경 → `Adaptor::NotifyLanguageChanged` → `UpdateLocale` | `adaptor/internal/adaptor/common/adaptor-impl.cpp:1397-1402` |
| 변경 경로 2 | `DevelApplication::SetApplicationLocale` → `Adaptor::SetApplicationLocale` → `UpdateLocale` | `adaptor/devel-api/adaptor-framework/application-devel.h:131`, `adaptor-impl.cpp:1564-1573` |
| `UpdateLocale` 동작 | `Locale::SetLocale` → `UpdateShapingLanguage` → FontClient 캐시 전체 삭제 + 기본 폰트 재초기화 → `SetRootLayoutDirection` → `LocaleChangedSignal().Emit` | `adaptor-impl.cpp:1575-1585` |
| 방향 | 모든 윈도우 root layer에 locale 방향을 `LAYOUT_DIRECTION`으로 기록 | `adaptor-impl.cpp:1628-1636` |
| 윈도우 단위 locale | `window.h`, `window-devel.h`, `scene-holder.h`에 locale/language API 없음 (grep 0건) | — |

### 2.2 번역: `UiLocalizationManager` (dali-ui)

- 프로세스 singleton입니다: `ui/public-api/configuration/ui-localization-manager.h:139`, `Get()` `:196`.
- 조회 경로는 override 함수 → `dgettext(domain, id)` 입니다: `ui/internal/ui-localization-manager-impl.cpp:175-229` (dgettext 호출 `:221`, 래퍼 `ui/internal/localization/gettext-wrapper.h:55-63`). `dgettext`는 프로세스(스레드) `LC_MESSAGES`를 따르므로 한 프로세스의 번역 언어는 1개입니다.
- override 함수 타입에 locale 인자가 없습니다: `LocalizedStringOverrideFunc(resourceId, domain, outString)` — `ui-localization-manager.h:73-75`.
- binding 저장소는 `unordered_map<RefObject*, ViewBinding> mBindings`(`ui-localization-manager-impl.h:273`)이고, locale 변경 시 **전체** binding을 refresh합니다: `impl.cpp:639-679`, 신호 연결 `:683-700`, 핸들러 `:702-708`.
- 사용처: `Label::SetTranslatableText`(`ui/public-api/views/text-controls/label.h:1300,1312`, 해제 `:1330`, 등록 `ui/integration-api/label-impl.cpp:1827-1834`), `InputField/InputEditor::SetTranslatablePlaceholder`(`input-field.h:1299,1311`, `input-editor.h:1343,1355`).
- 접근성 문자열도 `dgettext("dali-ui")`입니다: `ui/integration-api/view-accessible.cpp:84-94`.

### 2.3 텍스트 파이프라인의 locale 의존 지점

| 기능 | 현재 언어 원천 | 호출 단위(per-call) 언어 API | 근거 |
|---|---|---|---|
| Shaping (HarfBuzz language) | 전역 `gSystemShapingLanguage` | **있음** `Shaping::ShapeWithLanguage` (2026-11-11 `23bfc3ef2`) — dali-ui는 아직 미사용(grep 0건). 문서상 "font selection, font fallback은 바꾸지 않음" | `adaptor/internal/text/text-abstraction/shaping-impl.cpp:45,55-60,203-212`; `adaptor/devel-api/text-abstraction/shaping.h:151-153,175-180` |
| Font fallback (fontconfig `FC_LANG`) | `setlocale(LC_MESSAGES, nullptr)` (libc 프로세스 locale) | **없음**. `FontDescription`에 language 필드 없음 | `adaptor/internal/text/text-abstraction/plugin/font-client-utils.cpp:358-377`; `adaptor/devel-api/text-abstraction/font-list.h:176-181`; 진입점 `font-client.h:292,310` ← `ui/internal/text/multi-language-support-impl.cpp:171,177` 등 |
| Script별 기본/검증 폰트 캐시 | singleton `MultilanguageSupport`의 캐시 1벌, locale 변경 시 전체 삭제 | 해당 없음(캐시 키에 locale 없음) | `multi-language-support-impl.cpp:607`(Get), `.h:240-242`(캐시), `.cpp:552-556,558`(삭제) |
| Line break (ICU) | `MultilanguageSupport::mLocale` | **있음** `ICU::UpdateLineBreakInfoByLocale(…, locale, …)` | `multi-language-support-impl.cpp:515,603`; `adaptor/devel-api/text-abstraction/icu.h:80` |
| Hyphenation | 항상 `nullptr` → adaptor 기본값 `"en_US"` (프로세스 locale도 반영 안 됨) | **있음** `GetWordHyphens(…, lang)` | `ui/internal/text/controller/text-controller-impl-model-updater.cpp:244`, `ui/internal/text/async-text/async-text-loader-impl.cpp:677`; `adaptor/internal/text/text-abstraction/hyphenation-impl.cpp:48,124`; `hyphenation.h:114-116` |
| 텍스트 방향 `LayoutDirectionMode::LOCALE` | root layer의 effective direction(= 프로세스 locale 방향) | — | `ui/internal/text/controller/text-controller-impl.cpp:744-757`; enum `ui/public-api/text/text-enumerations.h:90-107` |
| Glyph atlas | locale 변경 시 전체 무효화 | — | `ui/internal/text/rendering/atlas/atlas-glyph-manager-impl.cpp:252,256-259` |
| Async text | `AsyncTextManager::mLocale`, 변경 시 loader 재설정 | — | `ui/internal/text/async-text/async-text-manager-impl.cpp:159-` |
| Label/InputField 무효화 | 각자 `Adaptor::LocaleChangedSignal`에 연결 → `InvalidateFontData()` | — | `label-impl.cpp:2206,3379-3383`; `input-field-impl.cpp:1640,2519-2522` |
| 접근성 locale 속성 | 프로세스 locale | — | `adaptor/internal/accessibility/bridge/bridge-accessible.cpp:58-64` |

요약하면, 텍스트 쪽은 **shaping·line break·hyphenation은 이미 호출 단위 언어 API가 있고**, 막혀 있는 것은 **font fallback(adaptor)** 과 **프로세스 1벌짜리 캐시들(dali-ui `MultilanguageSupport`, adaptor FontClient)** 입니다.

### 2.4 LayoutDirection: core의 eager 상속 + dali-ui의 root 단위 무효화

- core는 모든 Actor에 resolved 방향을 bitfield로 저장합니다: `mInheritLayoutDirection : 1`(`core/internal/event/actors/actor-impl.h:2625`), `mLayoutDirection : 2`(`:2639`). 조회는 O(1)입니다(`:2280-2282`).
- set 시 즉시 하위로 밀어 내리고(`actor-impl.cpp:2015-2026`), child `Add` 때도 밀어 내립니다(`actor-parent-impl.cpp:135`). 명시 방향을 가진 자식에서 멈추고, 값이 바뀐 actor마다 signal + `RelayoutRequest()`를 냅니다(`actor-parent-impl.cpp:695-713`). 값이 같아도 inherit 자식으로의 재귀는 계속됩니다(`:705-711`).
- 별도 inherit bool이던 것을 3-값 단일 property로 통합한 이력이 있습니다: `98defaad8`(2026-07-24) "Unify Actor layout direction into a single 3-value property and API", `core/public-api/actors/actor.h:788-795`.
- dali-ui는 이 signal을 **on-scene layout root만** 연결하고, root가 subtree를 직접 walk하며 명시 방향 자식에서 prune하여 캐시를 버리고 `InvalidateMeasure`를 겁니다. "per-View connections … are gone"이라고 적혀 있습니다: `ui/internal/views/view/view-data-impl.h:1440-1490`, `view-data-impl.cpp:7370-7400`, `view-data-impl.h:722-728`.

### 2.5 effective scale: dali-ui가 소유하는 "상속 값"의 선례

- View별 policy: `Extension::View::SetUiScalePolicy(view, INHERIT/ENABLED/DISABLED)` — `ui/extension-api/view.h:432`, `WindowScalePolicy` — `view-data-impl.h:2029`.
- 캐시 `mEffectiveScale` + valid bit(`view-data-impl.h:2030,2137-2139`), 계산은 부모의 memo를 끌어오고 루트에서 window 항 × system 항을 결합합니다(`view-data-impl.cpp:6253-6293`).
- window 항 fast path `HasAnyWindowScale()`(`view-data-impl.cpp:538-545`), per-window 값은 non-default만 `WeakHandle<Window>`로 저장(`ui/internal/layout-scale-manager-impl.h:221,233-234`).
- **off-scene에서는 계산만 하고 memo하지 않습니다**(`view-data-impl.cpp:2685-2711`).

### 2.6 measure/arrange의 root 관리 방식

- 윈도우별 `LayoutController`를 file-static map `gLayoutControllers`로 보관합니다(`ui/public-api/layouts/layout-controller.cpp:53`). 각 controller는 `mAllLayoutRoots`(ViewImpl* → {WeakHandle, raw ptr}) + `mPendingViews`를 가집니다(`:184-188,1609-1610`).
- 이 map은 "프레임마다 처리할 dirty root 작업 큐"입니다. raw pointer key 때문에 tombstone, detached controller, 재진입 방어 코드가 붙어 있습니다(`:56-72,419-455`).

### 2.7 설계 제약의 근거

| 제약 | 근거 |
|---|---|
| `ViewImpl`에는 virtual을 더 추가할 수 없음(끝에 덧붙이는 것도 금지) | `ui/public-api/views/view-impl.h:1018-1030` |
| `ViewImpl`의 데이터 멤버는 `mImpl` 하나, 확장은 `ViewDataImpl`에 | `view-impl.h:1205` |
| per-View sparse 데이터용 attachment 기구 존재 | `ui/public-api/traits/attachment-id.h:31-59`, 예: `ui/internal/text/anchor/anchor-interaction-data.cpp:346-358` |
| `GetParentView()`는 직계 부모만 DownCast | `view-data-impl.cpp:6566-6574` |
| reparent 시 core는 old parent에서 먼저 `Remove` | `core/internal/event/actors/actor-parent-impl.cpp:79-93` |
| scene connection 콜백은 subtree 전체 연결 후 pre-order로 발행 | `actor-parent-impl.cpp:610-636` |
| dali-ui는 dali-toolkit에 빌드 의존 없음 | CMake/spec grep 0건 |
