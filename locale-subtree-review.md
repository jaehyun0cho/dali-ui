# 서브트리 단위 Locale 지원 검토 — dali-core / dali-adaptor / dali-ui

> 최신 설계 요약(클래스·sequence 다이어그램 포함): `/home/jae/ai/locale-subtree-design.md`. 이 보고서는 근거와 검토 기록이며, 결정은 12장에 누적되어 있습니다.

- 작성일: 2026-12-03
- DALi 기준 커밋: dali-core `17ddbd757`(2026-12-02), dali-adaptor `504461513`(2026-12-01), dali-ui `1b687485`(2026-12-03)
- 전제(사용자 지정): 플랫폼이 `(locale, string id) → 번역 문자열`을 돌려주는 시스템 API를 제공한다. 그 API는 app-core `3b91d8d`(2026-12-03, "add LocaleManager for app and context language")로 제공된다 → **8장(설계 재검토)과 9장(app-core 검토 의견)에 반영**했습니다. 8장이 앞 장과 다르면 8장이 우선합니다.
- 경로 표기: `core/` = `dali-core/dali/`, `adaptor/` = `dali-adaptor/dali/`, `ui/` = `dali-ui/dali-ui-foundation/`
- 외부 소스는 커밋 SHA에 고정한 원본을 받아 확인했습니다(부록 A). 표에 ★ 표시한 인용은 원본에서 직접 다시 확인했고, 나머지는 조사 에이전트가 원본 줄 번호와 함께 보고한 내용입니다.

---

## 0. 결론 요약

### 0.1 "다른 UI 프레임워크는 프로세스 안 복수 locale + subtree별 locale + 그에 따른 다국어 지원이 된다"는 조사 내용

**부분적으로 맞습니다.**

| 주장 | 판정 | 근거 요약 |
|---|---|---|
| 한 프로세스에서 복수 locale | 대부분 맞음 | Android(Context 단위), Compose, Flutter, WPF, WinUI, Qt, Blink 가능. GTK·MAUI·UIKit은 요소 단위 locale 없음 |
| 특정 view subtree에 locale 지정 + 상속 | 프레임워크별 | **상속형**: Flutter, WPF, WinUI, Qt Widgets/Quick Controls, Blink. **부분**: Compose(리소스용 `LocalContext`만 override 가능, locale local은 앱이 provide 불가). **아님**: Android Views(View에 locale 없음, 생성 시 Context 캡처), GTK, MAUI |
| "그에 따른 다국어 지원" | **항목별로 갈림** | 번역까지 subtree를 따르는 곳: Flutter, Android(Context), Compose(LocalContext)뿐. WPF·WinUI·Qt·Blink는 **번역이 앱 전역**. 텍스트 렌더링(fallback·shaping 등)은 WPF·WinUI·Blink·Flutter가 따르고 Qt는 따르지 않음. 방향(RTL)을 locale에 묶는 곳은 Flutter뿐 |

즉 "subtree locale"은 흔하지만, **번역·텍스트·방향이 한꺼번에 subtree locale을 따르는 구현은 Flutter 하나**입니다. 나머지는 관심사를 분리합니다. DALi의 경우 번역은 전제된 시스템 API `(locale, id)`로 해결되므로, 남는 문제는 **값을 어디에 두고 어떻게 상속·통지하느냐**와 **텍스트 파이프라인의 언어 인자화**입니다.

### 0.2 권고안

**권고: "core가 값과 상속을, adaptor가 서비스를, dali-ui가 의미를" 담당합니다.**
- **dali-core**: Actor에 locale 값을 두고 `LAYOUT_DIRECTION`과 같은 방식으로 상속합니다. 단일 3-상태 의미(빈 값 = INHERIT), set과 `Add`에서 즉시 push, 명시값에서 중단, **값이 같으면 중단**, 변경된 actor에만 signal을 보냅니다. 빈 effective 값은 "애플리케이션 locale"을 뜻합니다.
- **dali-adaptor**: 트리를 모르는 호출 단위 서비스를 제공합니다. 시스템 번역 API 래퍼(= app-core `app_core_locale_manager_get_text/get_plural_text`, 8장), font fallback·줄바꿈의 언어 인자, 태그 정규화·방향 조회가 여기에 속합니다.
- **dali-ui**: View 래퍼 API, binding의 target별 locale 해석과 target별 재번역, 텍스트 컨트롤의 언어 전달을 맡습니다.

### 0.3 두 기존 제안에 대한 판정

| 제안 | 판정 |
|---|---|
| ① core Actor별 locale | **채택(보완 조건 포함)**. 이유 ①: core만이 모든 트리 변경(`Add`/`Remove`)을 동기적으로 봅니다(`core/internal/event/actors/actor-parent-impl.cpp:79-93,124-135`). 이유 ②: DALi에는 이미 같은 형태의 상속 UI 속성(LAYOUT_DIRECTION)이 core에 있고, adaptor가 그 root 값을 locale에서 유도해 모든 SceneHolder root layer에 씁니다(`adaptor/internal/adaptor/common/adaptor-impl.cpp:695-707,1628-1636`). 보완 조건: 문자열 interning(`ConstString`), 값이 같으면 push 중단, walk가 끝난 뒤 emit, core에서는 `RelayoutRequest` 하지 않음 |
| ② LayoutDirection처럼 INHERIT/명시 + root view map (dali-ui) | **의미만 채택, map은 기각**. INHERIT/명시 의미는 ①의 property 의미로 그대로 씁니다(별도 bool 없이 빈 값 = INHERIT — core 방향의 3-값 통합 선례 `98defaad8`). map은 값 조회에는 쓸 수 있지만, dali-ui는 off-scene reparent를 동기적으로 보지 못하므로 통지 계층을 따로 만들어야 합니다. 이 계층이 결함의 원천이었습니다(부록 B의 B1·B2). core 변경이 불가능할 때의 **대체안**으로만 남깁니다(6장) |

> 초안 단계에서는 dali-ui가 View마다 effective 값을 캐시하는 안(이 문서의 "C안")을 권고했습니다. 독립 검토에서 차단급 결함 2건이 코드로 확인되어 철회했습니다(부록 B).

---

## 1. 타 프레임워크 코드 검증

### 1.1 판정 기준
"다국어 지원"을 다섯 측면으로 나눴습니다: (a) 번역 문자열, (b) 숫자·날짜, (c) 텍스트 렌더링(font fallback·shaping·줄바꿈·hyphenation), (d) 방향, (e) 변경 통지·재배치.

### 1.2 요약 표 (✔ subtree locale을 따름, ✘ 프로세스/전역)

| | 동시 다중 | subtree 상속 / 저장·전파 | (a) 번역 | (b) 숫자·날짜 | (c) 텍스트 | (d) 방향 | 기본값 |
|---|---|---|---|---|---|---|---|
| Android Views | ✔ Context 단위 | ✘ View에 locale 없음. 생성자에서 Context 캡처 | ✔ Context Resources | Context API ✔ / JDK 기본 ✘ | ✘ 기본은 프로세스. TextView마다 `setTextLocales`로만 | ✘ `LAYOUT_DIRECTION_LOCALE` = `Locale.getDefault()` | Context Configuration |
| Compose | ✔ | △ CompositionLocal(provider 지점 map, lazy 조회). locale local은 `RestrictTo`라 앱이 provide 불가 | ✔ `LocalContext` | M3 날짜 = root locale | root locale 또는 `TextStyle.localeList` | ✘ 독립 | ComposeView Context |
| Flutter | ✔ `Localizations.override` | ✔ InheritedWidget(HAMT, O(1) 조회 + 의존 등록) | ✔ delegate | ✔ delegate | fallback·shaping ✔, 줄바꿈 locale 없음, hyphen 없음 | ✔ `Localizations`가 `Directionality`를 끼움 | platform locales |
| WPF | ✔ | ✔ `Language` DP(`Inherits|AffectsMeasure`). 설정된 노드에만 저장, 변경 시 eager walk(값이 같으면 중단) | ✘ `CurrentUICulture` | Binding ✔ | ✔ fallback·GlyphRun·hyphen | ✘ FlowDirection 별개 | 하드코딩 `en-US` |
| WinUI 3 | ✔ | ✔ `Language`(IsValueInherited). lazy pull + 전역 세대 카운터, 통지만 eager | ✘ 앱 단일 ResourceContext | 컨트롤마다 다름 | ✔ DWrite locale + fallback list | ✘ 별개 | ApplicationLanguages[0] |
| Qt Widgets | ✔ | ✔ 모든 위젯에 `QLocale` 필드, eager push, `WA_SetLocale`에서 중단 | ✘ 전역 QTranslator | ✔ SpinBox/DateTimeEdit | ✘ HarfBuzz = `QLocale()` 기본 | ✘ 별개 | `QLocale()` |
| Qt Quick Controls | ✔ | ✔ Control 필드, eager push(Control이 아닌 Item은 통과) | ✘ qsTr 전역 | ✔ | ✘ | ✘ | ApplicationWindow → `QLocale()` |
| Blink | ✔ | ✔ `lang` → 상속 CSS 속성 `-webkit-locale`(style recalc). `:lang()`은 lazy 조상 탐색 | ✘ UA 문자열 | ✔ form | ✔ fallback·shaping·줄바꿈·hyphen·text-transform | ✘ `dir` 별개 | Content-Language → 기본 |
| GTK 4 | ✘ (텍스트 범위 속성만) | 없음 | ✘ gettext | — | 프로세스 기본 + 범위 속성 | 위젯별, 상속 안 됨 | pango 기본 |
| .NET MAUI | ✘ | 없음 | — | ✘ thread culture | 미검증 | FlowDirection 별개 | thread culture |
| SwiftUI (문서만) | ✔ `environment(\.locale)` | ✔ 환경값(내부 비공개) | 문서상 불명확 | 문서상 불명확 | `typesettingLanguage`(iOS 17)는 별개 | 별개 | 시스템 |
| UIKit (문서만) | ✘ view locale 없음 | trait 하향 전파 | — | — | `typesettingLanguage` trait | `semanticContentAttribute` | — |

### 1.3 결정적 인용 (★ = 원본 재확인)

| 프레임워크 | 근거 |
|---|---|
| Android | ★`View.java:23546-23548` `case LAYOUT_DIRECTION_LOCALE:` … `getLayoutDirectionFromLocale(Locale.getDefault())`. ★`Paint.java:712` `setTextLocales(LocaleList.getAdjustedDefault());`. `View.java:6104` `mContext = context;`(생성자에서만 대입) — AOSP `008444ab` |
| Compose | ★`BasicText.kt:128` `val localeList = LocalLocaleList.current`. ★`CompositionLocals.kt:194-195` `@get:RestrictTo(LIBRARY_GROUP)` `LocalProvidableLocaleList` — androidx `404184e8` |
| Flutter | ★`basic.dart:6708-6715` RichText `_effectiveLocale` → `Localizations.maybeLocaleOf(context)`(앱 기본 locale이면 null). ★`localizations.dart:803` `child: Directionality(textDirection: _textDirection, …)`. skparagraph `FontCollection.cpp:338-342`(fallback에 bcp47 전달), `ParagraphImpl.cpp:292-295`(줄바꿈에 locale 없음) — flutter `4b89e4cb` |
| WPF | ★`FrameworkElement.cs:3169-3173` `XmlLanguage.GetLanguage("en-US")`, `Inherits | AffectsMeasure`. `ResourceManagerWrapper.cs:49` `CultureInfo.CurrentUICulture` — wpf `4d8df492` |
| WinUI 3 | ★`Microsoft.UI.Xaml.cs:1536-1541` `IsValueInherited = true` … `Language`. ★`depends.cpp:2725` `m_cInheritedPropGenerationCounter++;` — microsoft-ui-xaml `f8f09309` |
| Qt | ★`qwidget.cpp:5918-5934` `locale = loc;` … `WA_SetLocale` … `setLocale_helper` … `QEvent::LocaleChange`. ★`qtextengine.cpp:1633-1639` HarfBuzz 언어 = `QLocale().bcp47Name()` — qtbase `32c4977e` |
| Blink | ★`css_properties.json5:1988-1994` `name: "-webkit-locale"`, `inherited: true`, `font: true`. `line_breaker.cc:4705` `break_iterator_.SetLocale(font_description.Locale());` — chromium `e6b006c8` |

### 1.4 설계에 주는 시사점
1. subtree locale을 지원하는 프레임워크는 모두 **UI 요소 트리의 노드**에 값을 두고, 그 트리의 상속 기구를 씁니다(Qt 필드 + push, WPF 상속 DP, WinUI 상속 + 세대 카운터, Blink 상속 CSS, Flutter InheritedWidget). DALi에서 그 트리는 **core의 Actor 트리**입니다. dali-ui View는 그 위의 CustomActor입니다.
2. 방향과 locale은 대부분 **분리**합니다. 묶는 곳은 Flutter뿐입니다.
3. 번역의 subtree 추종은 "subtree별 리소스 컨텍스트"가 있어야 가능합니다(Flutter delegate, Android Context). DALi에서는 전제된 `(locale, id)` 시스템 API가 이 역할을 합니다.
4. 텍스트 렌더링에서 locale이 실제로 쓰이는 곳은 font fallback(한자 통합, ja/zh 구분), shaping 언어, 줄바꿈, hyphenation입니다. 지원 수준도 프레임워크마다 다릅니다.

---

## 2. DALi 현재 구조 (코드 근거)

### 2.1 locale의 원천: 프로세스 전역이지만 원천이 둘입니다

| 원천 | 내용 | 근거 |
|---|---|---|
| adaptor `LocaleState` | 함수 내부 `static` 문자열 2개. 초기값은 `setlocale(LC_MESSAGES, NULL)` | `adaptor/internal/system/common/locale-context.cpp:34-44,47-58,70-80` |
| libc `LC_MESSAGES` | `dgettext`와 fontconfig `FC_LANG`가 직접 읽음 | `ui/internal/localization/gettext-wrapper.h:55-63`, `adaptor/internal/text/text-abstraction/plugin/font-client-utils.cpp:372-377` |

- 변경 경로: `Adaptor::NotifyLanguageChanged`(`adaptor-impl.cpp:1397-1402`) 또는 `DevelApplication::SetApplicationLocale`(`application-devel.h:131` → `adaptor-impl.cpp:1564-1573`)가 `UpdateLocale`(`:1575-1585`)를 부릅니다. `UpdateLocale`은 다음 순서로 동작합니다.
  1. `LocaleState` 갱신
  2. shaping 언어 갱신
  3. FontClient 캐시 전체 삭제
  4. root 방향 갱신
  5. `LocaleChangedSignal` 발행
- **adaptor에는 libc locale을 바꾸는 `setlocale(…, 값)` 호출이 없습니다**(grep 0건). 그래서 `SetApplicationLocale`은 `LocaleState`만 바꾸고 `dgettext`/`FC_LANG`의 언어는 그대로 둡니다. 이미 있는 불일치입니다.
- 방향은 locale에서 유도해 모든 SceneHolder root layer에 씁니다(`adaptor-impl.cpp:1628-1636`; `AddWindow` 때도 `:695-707`; `WindowContainer = std::vector<SceneHolder*>`, `adaptor-impl.h:764`).
- `window.h`, `window-devel.h`, `scene-holder.h`에는 locale API가 없습니다(grep 0건).

### 2.2 번역: `UiLocalizationManager` (dali-ui)
- 프로세스 singleton입니다(`ui/public-api/configuration/ui-localization-manager.h:139,196`).
- 조회 순서는 override → `dgettext`입니다(`ui/internal/ui-localization-manager-impl.cpp:175-229`, 호출은 `:221`).
- override 함수 타입에 locale 인자가 없습니다(`ui-localization-manager.h:73-75`).
- binding은 `unordered_map<RefObject*, ViewBinding>`에 저장합니다(`ui-localization-manager-impl.h:273`). locale이 바뀌면 **전체** binding을 refresh합니다(`impl.cpp:639-679,683-708`).
- 사용처:
  - `Label::SetTranslatableText`(`label.h:1300,1312,1330`; 등록 `label-impl.cpp:1827-1834`)
  - `InputField/InputEditor::SetTranslatablePlaceholder`(`input-field.h:1299,1311`, `input-editor.h:1343,1355`)
  - `View::SetTranslatableAccessibilityName/Description`(`ui/public-api/views/view.h:2366,2375,2397,2406`)
- 접근성 역할·동작 문자열은 `dgettext("dali-ui")`입니다(`ui/integration-api/view-accessible.cpp:84-94`).
- `SetLocalizedStringOverride(nullptr)` 호출이 실제로 있습니다(UTC `utc-Dali-UiLocalizationManager.cpp:518`, `impl.cpp:499`). 그래서 이 함수에 다른 함수 포인터 타입 overload를 추가하면 소스 호환이 깨집니다.

### 2.3 텍스트 파이프라인의 locale 의존 지점

| 기능 | 현재 언어 원천 | 호출 단위 언어 API | 근거 |
|---|---|---|---|
| Shaping (HarfBuzz) | 전역 `gSystemShapingLanguage` | **있음** `ShapeWithLanguage`(2026-11-11 `23bfc3ef2`). dali-ui 미사용. "font fallback은 바꾸지 않음" | `shaping-impl.cpp:45,55-60,203-212`; `shaping.h:151-153,175-180` |
| Font fallback (`FC_LANG`) | libc `setlocale(LC_MESSAGES)` | **없음**. `FontDescription`에 language 없음 | `font-client-utils.cpp:358-377`; `font-list.h:176-181`; 진입점 `font-client.h:292,310` ← `multi-language-support-impl.cpp:171,177` 등 |
| 줄바꿈 | libunibreak에 언어 `NULL` | **없음**(`GetLineBreakPositions`에 언어 인자 없음). ICU 경로는 env `DALI_TEXT_ENABLE_ICU=1`이고 `th_TH`일 때만 | `segmentation-impl.cpp:43,57`; `segmentation.h:106-108`; `multi-language-support-impl.cpp:47-49,515-524,593-596,1357-1360` |
| Hyphenation | 항상 `nullptr` → `"en_US"`(프로세스 locale도 반영 안 됨) | **있음** `GetWordHyphens(…, lang)` | `text-controller-impl-model-updater.cpp:244`; `async-text-loader-impl.cpp:677`; `hyphenation-impl.cpp:48,124`; `hyphenation.h:114-116` |
| Script별 폰트 캐시 | `MultilanguageSupport` 캐시 3종. locale이 바뀌면 삭제. async module은 별도 인스턴스(locale signal 미연결) | 해당 없음 | `multi-language-support-impl.h:240-244`; `.cpp:552-558,607`; `async-text-module-impl.cpp:45-52` |
| 텍스트 방향 `LOCALE` 모드 | root layer 방향 | — | `text-controller-impl.cpp:744-757`; 연결 시 root layer 방향 읽기 `label-impl.cpp:4103-4107` |
| 컨트롤 무효화 | Label/InputField/InputEditor가 각자 Adaptor signal에 연결 → `InvalidateFontData()` | — | `label-impl.cpp:2206,3379-3383`; `input-field-impl.cpp:1640,2519-2522`; `input-editor-impl.cpp:1668-1671,2577-2580` |
| Glyph atlas / async | locale이 바뀌면 전체 무효화 / loader 재설정 | — | `atlas-glyph-manager-impl.cpp:252,256-259`; `async-text-manager-impl.cpp:159-` |
| 접근성 locale 속성 | 프로세스 locale | — | `bridge-accessible.cpp:58-64` |

요약하면 호출 단위 언어 API가 **이미 있는 것은 shaping과 hyphenation**뿐입니다. **font fallback과 줄바꿈은 adaptor API 추가가 필요**합니다.

### 2.4 LayoutDirection: core의 eager 상속
- 모든 Actor가 resolved 값을 bitfield로 가집니다(`core/internal/event/actors/actor-impl.h:2625,2639`). 조회는 O(1)입니다(`:2280-2282`).
- 값을 즉시 아래로 내려보내는(push) 시점은 둘입니다.
  - set: `actor-impl.cpp:2015-2026`
  - `Add`: `SetParent`(연결 콜백 포함) → `OnChildAdd` → push 순서입니다(`actor-parent-impl.cpp:124-135`).
- 명시값에서 멈추고, 바뀐 actor마다 signal과 `RelayoutRequest`를 냅니다. 값이 같아도 재귀는 계속되고, `mChildren`을 range-for로 돌면서 그 안에서 emit합니다(`actor-parent-impl.cpp:695-713`).
- 단일 3-값 property로 통합되었습니다(`98defaad8`, 2026-07-24; `actor.h:788-795`).
- dali-ui
  - `ViewDataImpl` 캐시 경로는 on-scene layout root만 signal에 연결하고, `mChildren`(View 자식)을 walk하며 무효화합니다(`view-data-impl.cpp:6525,7370-7400`; `view-data-impl.h:1440-1490`).
  - Label/InputField/InputEditor/ScrollView는 **인스턴스마다** 방향 signal에 연결합니다(`label-impl.cpp:2202`, `input-field-impl.cpp:1632`, `input-editor-impl.cpp:1662`, `scroll-view-impl.cpp:157`).

### 2.5 dali-ui 쪽 상속 값 선례: effective scale
- View별 policy(`ui/extension-api/view.h:432`)를 둡니다. 캐시 + valid bit이고, 부모의 memo를 끌어와 계산합니다(`view-data-impl.cpp:6253-6293`).
- off-scene이면 memo하지 않습니다(`view-data-impl.cpp:2685-2711`).
- 윈도우 항은 non-default 값만 `WeakHandle<Window>`로 저장합니다(`layout-scale-manager-impl.h:219-223,234`). 윈도우 소멸 통지가 없어서 나중에 정리합니다(lazy prune, `.h:198-214`).
- 값 전파용 root map `mLayoutRoots`가 있습니다(`.h:233`). 수명 처리는 죽은 항목 제거와 주소 재사용 처리 정도입니다(`.cpp:160-170,231-240`).

### 2.6 measure/arrange root 관리
- 윈도우별 `LayoutController`(`ui/public-api/layouts/layout-controller.cpp:53`)는 `mAllLayoutRoots` + `mPendingViews`를 가집니다(`:184-188,1609-1610`). 이것은 **매 프레임 dirty root를 처리하는 작업 큐**입니다. locale은 프레임 처리가 없으므로 이 구조가 필요한 이유가 없습니다.

### 2.7 설계 제약의 근거

| 제약 | 근거 |
|---|---|
| `ViewImpl`에 virtual 추가 금지. 새 hook은 `Extension` interface에 둠(현재는 전방 선언만 있음) | `ui/public-api/views/view-impl.h:97,1018-1030` |
| `ViewImpl` 데이터 멤버는 `mImpl` 하나 | `view-impl.h:1205` |
| core `Signal`은 `BaseSignal*` 하나(8바이트) | `core/public-api/signals/dali-signal.h:191` |
| core에 interned string `Internal::ConstString`(포인터 비교, 데이터는 `const char*` 하나 = 8바이트) 있음 | `core/internal/common/const-string.h:42,104-109,263` |
| DevelActor property는 `UPDATE_AREA_HINT + 1`부터 이어짐 | `core/devel-api/actors/actor-devel.h:108` |
| OffscreenWindow도 SceneHolder | `adaptor/internal/offscreen/common/offscreen-window-impl.h:40` |
| `NormalizeLanguageTag`는 BCP 47만 받고 전부 소문자로 바꿈(POSIX `ko_KR` 거부). 애플리케이션 locale은 POSIX 형식 | `adaptor/devel-api/text-abstraction/shaping.h:38-56`; `application-devel.h:129`; `locale-context.cpp:70-80` |
| dali-ui는 dali-toolkit에 빌드 의존 없음 | CMake/spec grep 0건 |

---

## 3. 요구사항과 불변식

### 3.1 요구사항
- **R1** 한 프로세스에서 윈도우별·subtree별로 여러 locale을 동시에 표시
- **R2** subtree에 지정하면 자손이 상속하고, 자손은 다시 덮어씀(INHERIT 의미)
- **R3** 그 locale에 맞춘 처리: (a) 번역(시스템 API), (b) 텍스트 렌더링, (c) 방향(선택), (d) 앱의 포맷용 조회, (e) 접근성(범위 결정 필요)
- **R4** 조상·윈도우·애플리케이션 locale 변경이나 reparent 시 **영향받는 대상만** 갱신

### 3.2 불변식 (기존 결정·제약)

| # | 불변식 | 근거 |
|---|---|---|
| I1 | `ViewImpl` virtual 추가 금지 | `view-impl.h:1018-1030` |
| I2 | View 상태는 `ViewDataImpl`에만 | `view-impl.h:1205` |
| I3 | friend class 금지 | 사용자 결정 |
| I4 | 기능을 쓰지 않는 앱은 동작이 그대로(애플리케이션 locale 경로 보존) | 하위 호환 |
| I5 | 공개 API는 추가만, **소스 호환 유지**(`SetLocalizedStringOverride(nullptr)` 등) | 2.2 |
| I6 | async worker는 변경 가능한 전역 locale을 읽지 않음(값으로 전달). 현재 async font fallback은 worker에서 `setlocale`을 읽고 있어 이미 어긋남 | `shaping-impl.cpp:210` 주석; `async-text-module-impl.cpp:48` → `font-client-utils.cpp:373` |
| I7 | Text/Label 로직 변경은 텍스트 담당자 승인 → 별도 단계 | 사용자 결정 |
| I8 | 상속 UI 속성은 core Actor에 두고 adaptor가 root를 seed하는 기존 구조와 일관 | 2.4, 2.1(방향) |
| I9 | 코드·주석·PR 문구에 타 UI 프레임워크 이름 금지 | 프로젝트 규칙 |

---

## 4. 대안 비교

| 기준 | **A. core Actor locale (권고)** | B. dali-ui INHERIT + root map, 캐시 없음 | C. dali-ui View별 effective 캐시 (철회) | D. 윈도우 단위만 | E. scope 객체 | F. 텍스트 span `lang`만 |
|---|---|---|---|---|---|---|
| R1 / R2 | ✔ / ✔ | ✔ / ✔ | ✔ / ✔ | ✔ / ✘ | ✔ / ✔ | 텍스트만 / ✘ |
| 모든 트리 변경을 동기적으로 반영 | ✔ core `Add` 경로 | ✘ off-scene reparent는 연결 때 알게 됨 | ✘ (B1·B2 결함) | — | ✘ | — |
| 통지 정확성 | ✔ 바뀐 actor에만 emit(검증된 방향 패턴) | △ subtree walk + 소비자별 delivered 값 필요 | ✘ | ✔ | △ | — |
| non-View actor, 비View binding target | ✔ | walk로 가능 | 추가 처리 필요(S7) | — | walk로 가능 | — |
| OffscreenWindow 등 SceneHolder | ✔ root layer property | SceneHolder key 표 + lazy prune | 같음(S4) | 표 필요 | — | — |
| 미사용 비용 | Actor당 약 16바이트(`ConstString` 8 + signal 8 + 1비트), `Add`당 비교 1회 | 거의 0 | 거의 0 | 0 | 0 | 0 |
| 변경 범위 | core devel-api + adaptor + dali-ui | adaptor + dali-ui | 같음 | dali-ui | dali-ui 새 handle | text |
| 구현 복잡도 | 낮음(방향 코드와 같은 구조) | 중간 | 높음 | 낮음 | 중간 | 낮음 |
| 거버넌스 위험 | core 담당자 승인 필요 | 낮음 | 낮음 | 낮음 | 중간 | 텍스트 담당자 |

**A를 권하는 핵심 근거**
1. **정확성의 근원**: reparent의 순서는 core만 동기적으로 압니다. `AddChild`는 old parent에서 `Remove` → `SetParent`(연결 콜백) → `OnChildAdd` → push 순서로 진행합니다(`actor-parent-impl.cpp:79-93,124-135`). dali-ui는 View 부모의 `OnChildAdd`와 scene 연결 콜백만 보므로 나머지를 재구성해야 하고, 그 재구성에서 결함이 나왔습니다(부록 B).
2. **기존 구조와 같은 모양**: 방향은 이미 "core 상속 + adaptor가 root를 locale에서 seed"입니다(`adaptor-impl.cpp:695-707,1628-1636`). locale은 그 방향의 원천이므로 같은 층에 두는 것이 일관됩니다. 외부 프레임워크도 모두 요소 트리 노드에 값을 둡니다(1.4).
3. **dali-ui 쪽 일이 작아집니다**: 방향과 달리 locale은 모든 View의 배치에 영향을 주지 않습니다. 소비자는 텍스트 컨트롤, binding target, 접근성뿐입니다. 그래서 subtree 무효화 walk 없이 **소비자가 자기 actor의 signal에 연결**하면 됩니다. Label 등은 방향 signal을 이미 인스턴스마다 연결하고 있습니다(2.4).

**B를 대체안으로만 두는 이유**
- 값 조회는 lazy walk로 정확하게 만들 수 있습니다. 캐시가 없으면 stale한 getter도 없습니다.
- 그러나 dali-ui는 off-scene reparent를 보지 못합니다. 그래서 통지를 "소비자마다 마지막으로 전달한 값"과 비교하는 별도 계층으로 만들어야 하고, 그 계층의 gate·순서·재진입을 모두 직접 책임져야 합니다(6장 필수 수정 목록).
- root map의 수명 관리 자체는 단순합니다(`layout-scale-manager-impl.cpp:160-170,231-240`). 따라서 기각 사유는 복잡도가 아니라 **통지 계층**입니다.

**D/E/F의 위치**
- D는 A에서 "root layer에 locale 지정"으로 자연스럽게 포함됩니다.
- E는 subtree마다 번역 domain까지 바꿔야 할 때 위에 얹을 수 있지만, binding이 domain을 직접 받으므로 지금은 필요 없습니다(`ui-localization-manager.h:380-384`).
- F는 한 Label 안에 여러 언어가 섞일 때의 **보완** 기능입니다. 기본값은 actor의 effective locale입니다.

---

## 5. 권고 설계 상세 (A안)

### 5.1 계층별 책임

| 계층 | 책임 | 변경 성격 |
|---|---|---|
| dali-core | locale 값 저장·상속·변경 signal. 의미 해석은 하지 않음(문자열은 불투명, interned) | devel-api 추가. 내부 멤버 추가(ABI-safe) |
| dali-adaptor | 시스템 번역 API 래퍼, 태그 변환(BCP 47 ↔ POSIX), 방향 조회, font fallback·줄바꿈 언어 인자 | devel-api 추가. 기존 시그니처 불변 |
| dali-ui | View 래퍼, 윈도우 locale(= root layer), binding의 target별 해석·재번역, 텍스트 컨트롤 소비 | 비가상 API 추가, 내부 구현 |

### 5.2 dali-core

```cpp
// core/devel-api/actors/actor-devel.h (additive)
namespace DevelActor::Property
{
/**
 * @brief The locale of the actor as DALi's canonical POSIX locale name ("ja_JP"); an empty string
 *        makes the actor inherit its parent's locale (the default).
 * @details Name "locale", type Property::STRING. Reading returns the tag set on this actor, or an
 *          empty string while it inherits.
 */
LOCALE = /* next free devel index */,
}
/// The resolved locale: own tag, else the nearest ancestor's; empty means "the application locale".
DALI_CORE_API Dali::String GetEffectiveLocale(Actor actor);   // same string type as Actor::GetName()
using LocaleChangedSignalType = Signal<void(Actor)>;
/// Emitted only on actors whose effective locale changed, after the whole propagation finished.
DALI_CORE_API LocaleChangedSignalType& LocaleChangedSignal(Actor actor);

// core/internal/event/actors/actor-impl.h (internal members)
ConstString             mLocale;             // explicit tag while !mInheritLocale, else the inherited one
LocaleChangedSignalType mLocaleChangedSignal;
bool                    mInheritLocale : 1;  // true by default
```

| 항목 | 규칙 | 방향 구현과의 차이 |
|---|---|---|
| push 시점 | set, `SetInherit(true)`, `AddChild`의 `OnChildAdd` 뒤(방향 push와 같은 자리, `actor-parent-impl.cpp:135`) | 같음 |
| 중단 조건 | 명시 locale actor, **그리고 값이 이미 같은 actor**(eager 불변식 아래에서는 그 subtree가 이미 일관) | 방향은 같아도 재귀 계속(`:705-711`) |
| emit | walk 중에는 변경된 actor만 `ActorPtr`로 모으고, **walk가 끝난 뒤** emit | 방향은 `mChildren` range-for 안에서 emit(`:695-713`). handler가 자식을 바꾸면 위험하므로 복제하지 않음 |
| relayout | core는 `RelayoutRequest`를 하지 않음. 소비자(텍스트)가 스스로 무효화 | 방향은 요청함 |
| `Remove` | 값 유지(방향과 같음). 다음 `Add`에서 다시 push | 같음 |
| 문자열 | `ConstString`으로 interning → 비교는 포인터 1회 | — |
| 비용 | Actor당 약 16바이트(정확한 값은 packing에 따라 다름), `Add`당 포인터 비교 1회 | — |

재진입 성질: 연결 콜백(`SetParent` 안) 동안에는 옮겨진 subtree가 아직 옛 값을 가집니다. 직후의 push가 바뀐 actor에만 signal을 보내므로 결국 일관되며, 이는 방향과 같은 계약입니다. 콜백 중의 중첩 `Add`도 바깥 push가 위에서부터 다시 덮어쓰므로 일관성이 회복됩니다(값이 같으면 중단하는 규칙과 충돌하지 않음).

### 5.3 dali-adaptor

```cpp
// adaptor/devel-api/adaptor-framework/localization.h (new)
namespace Dali::DevelLocalization
{
// Wraps the platform service "(locale, string id) -> translated string". false when unavailable or missing.
DALI_ADAPTOR_API bool GetLocalizedString(std::string_view localeTag, std::string_view domain,
                                         std::string_view id, std::string& out);
DALI_ADAPTOR_API bool IsLocalizedStringServiceAvailable();
DALI_ADAPTOR_API std::string GetApplicationLocaleTag();                 // canonical BCP 47 of the process locale
DALI_ADAPTOR_API bool CanonicalizeLocaleTag(std::string_view in, std::string& out); // "ko_KR" -> "ko-KR"
DALI_ADAPTOR_API LayoutDirection::Type GetLocaleDirection(std::string_view localeTag);
}
// text-abstraction: NEW NAMES, not overloads (see 10.2); the existing ones keep the process locale
FontId FontClient::FindDefaultFontWithLanguage(Character charcode, const std::string& language,
                                               PointSize26Dot6 requestedPointSize = DEFAULT_POINT_SIZE,
                                               bool preferColor = false);
FontId FontClient::FindFallbackFontWithLanguage(Character charcode, const FontDescription& preferredFontDescription,
                                                const std::string& language,
                                                PointSize26Dot6 requestedPointSize = DEFAULT_POINT_SIZE,
                                                bool preferColor = false);
void   Segmentation::GetLineBreakPositionsWithLanguage(const Character* text, Length numberOfCharacters,
                                                       LineBreakInfo* breakInfo, const std::string& language);
```

- ~~정규형은 BCP 47 표준 대소문자(`ko-KR`, `zh-Hant-TW`)입니다.~~ → **8장 D3에서 POSIX 정규형(`ko_KR`)으로 변경했습니다**(app-core가 설치된 POSIX 이름만 받음).
- 소비자별 변환은 adaptor 내부에서 합니다.
  - HarfBuzz/fontconfig: 대소문자 무관
  - hyphenation 사전: POSIX 형식(`hyph_en_US`, `hyphenation-impl.cpp:48,118`)
  - ICU gate: `th_TH`
- `NormalizeLanguageTag`(전부 소문자, POSIX 거부)는 shaping 입력용으로 그대로 둡니다.
- font fallback의 언어 인자는 `CreateFontFamilyPattern`의 `FC_LANG`로 들어갑니다. fallback 캐시 key에 언어를 추가합니다.
- 줄바꿈 언어 인자는 libunibreak `set_linebreaks_*`의 lang에 전달합니다(현재는 `NULL`).

### 5.4 dali-ui

```cpp
// Ui::View (non-virtual, additive) — thin wrappers over the core property
bool         SetLocale(StringView localeTag);  // canonicalized; empty = inherit; false on an invalid tag
Dali::String GetLocale() const;                // the explicit tag, or empty
Dali::String GetEffectiveLocale() const;       // never empty: falls back to the application locale

// UiLocalizationManager (additive; new NAMES, no overload of SetLocalizedStringOverride — I5)
bool         SetWindowLocale(Window window, StringView locale); // = root layer LOCALE (like SetWindowScale(Window, float))
Dali::String GetWindowLocale(Window window) const;
Dali::String GetLocalizedString(StringView resourceId, StringView domain, StringView locale) const;
Dali::String GetLocalizedPluralString(StringView resourceId, StringView pluralResourceId, uint32_t quantity,
                                      StringView domain, StringView locale) const;
using LocaleAwareStringOverrideFunc =
  bool (*)(StringView resourceId, StringView domain, StringView locale, Dali::String& outString);
void SetLocaleAwareStringOverride(LocaleAwareStringOverrideFunc func);
void ClearLocaleAwareStringOverride();
```

| 소비자 | 동작 |
|---|---|
| Binding | target이 Actor면 `DevelActor::GetEffectiveLocale`로 해석. 첫 binding 등록 시 그 target의 `LocaleChangedSignal`에 **target당 1회** 연결 → 그 target의 binding만 refresh. Actor가 아닌 target은 애플리케이션 locale |
| 번역 경로 | effective가 빈 값(애플리케이션) → **현행 경로 그대로**(override → `dgettext`, I4). 명시 locale → `LocaleAwareStringOverride` → `DevelLocalization::GetLocalizedString` → 실패 시 resourceId(현행 miss 의미와 같음, `impl.cpp:223-226`). 기존 locale 없는 override는 명시 locale 경로에서 호출하지 않음 |
| 텍스트 컨트롤(P3) | 자기 actor의 `LocaleChangedSignal`에 연결(방향과 같은 인스턴스 연결 패턴) → `InvalidateFontData()` + relayout. 기존 Adaptor signal 연결은 유지(애플리케이션 locale 변경 시 폰트 캐시가 전부 지워지기 때문, `adaptor-impl.cpp:1579-1581`) |
| 앱 포맷 | `View::GetEffectiveLocale()`로 조회 |
| 윈도우 | `SetWindowLocale` = 해당 SceneHolder root layer의 `LOCALE` 지정(OffscreenWindow 포함). 윈도우 표와 lazy prune이 필요 없음 |

### 5.5 텍스트 렌더링 (P3, 텍스트 담당자 승인 필요)

| 항목 | 변경 |
|---|---|
| 언어 공급 | 모델을 만들 때 owner actor의 effective locale을 읽어 적용한 값을 기억. async 요청에는 값으로 실어 보냄(I6. 기존 worker `setlocale` 읽기도 이 경로로 해소) |
| Shaping | 명시 locale이면 기존 `ShapeWithLanguage` 사용 |
| Font fallback | 5.3 오버로드 사용. `MultilanguageSupport` 캐시 3종에 언어 key 추가 |
| 줄바꿈 | 5.3 `GetLineBreakPositions(…, language)`. ICU gate도 호출 단위로 바꿀지 결정 |
| Hyphenation | 언어 전달. 현재 항상 `en_US`인 기존 한계를 함께 고칠지 결정 필요 |
| `LayoutDirectionMode::LOCALE` | 바꾸지 않음(사용자 결정 2026-12-03, 12.9) |

### 5.6 방향 연동 (기본: 연동하지 않음)
- 외부 프레임워크 대부분과 같이 locale과 방향은 분리합니다.
- 윈도우 locale로 방향까지 바꾸려면 adaptor의 `SetRootLayoutDirection`을 고쳐야 합니다. 이 함수는 애플리케이션 locale이 바뀔 때 모든 root layer 방향을 덮어씁니다(`adaptor-impl.cpp:1628-1636`). A안에서는 adaptor가 core API로 root layer의 명시 locale을 읽을 수 있으므로 "명시 locale이 있으면 그 방향"으로 바꾸기 쉽습니다.
- 텍스트 컨트롤이 연결 시 root layer 방향을 읽는 부분(`label-impl.cpp:4103-4107`)도 함께 바뀌어야 합니다(P4).

### 5.7 이벤트별 동작 요약

| 이벤트 | 처리 |
|---|---|
| actor/View에 `SetLocale` | core push(값이 같으면 중단) → 바뀐 actor에 signal → 소비자 갱신 |
| `SetWindowLocale` | root layer `LOCALE` 지정 → 위와 같음 |
| reparent(on/off-scene 무관) | `AddChild`의 push가 처리 |
| 애플리케이션 locale 변경 | 저장값 불변(빈 값 = 애플리케이션). 기존 전역 경로(`UpdateLocale` → Adaptor signal → `RefreshBindings`, `InvalidateFontData`)가 그대로 처리(I4) |
| actor 소멸 | core가 signal과 함께 정리. binding은 기존 weak 처리 |

---

## 6. core 변경이 불가할 때의 대체안 (B′: dali-ui 전용)

값 조회는 **캐시 없이** lazy walk로 합니다. 순서는 명시 → 조상(non-View actor 통과) → SceneHolder 항 → 애플리케이션입니다. View에 "명시 locale 있음" 1비트와 전역 override 카운터를 두어 walk를 짧게 합니다.

필수 수정 목록(독립 검토 결과에서 도출):

| # | 수정 |
|---|---|
| B1 | 연결 시 검사의 gate를 "override 수 > 0"만으로 두지 말고 "**또는 전달된 값 ≠ 애플리케이션**"까지 포함 |
| B2 | 연결 시 값을 부모 캐시에서 복사하지 말고 actor 사슬에서 해석(캐시 없음으로 해소) |
| S1 | 통지는 2단계: ① 대상 수집 ② 재검증 후 재번역 → 텍스트 무효화 → signal 순서. 수집 중에는 사용자 코드 실행 금지. Actor 자식 기준(`mChildren` 기반 walker 재사용 금지: EXIT 중인 자식 누락) |
| S2 | 텍스트 컨트롤 통지는 공개 signal이 아닌 내부 경로로(애플리케이션 locale 변경 시 이중 무효화·전체 walk 방지) |
| S3 | override API는 overload가 아닌 새 이름 |
| S4 | 윈도우 항은 SceneHolder 기준. 소멸 통지가 없으므로 정리 지점을 명시(`layout-scale-manager-impl.h:198-214` 선례) |
| S5 | 정규형 하나(BCP 47)와 소비자별 변환 |
| S7 | Actor지만 View가 아닌 binding target도 walk 대상 |
| S8 | 접근성 범위 명시 |

---

## 7. 도입 단계, 테스트, 열린 질문, 위험

### 7.1 단계 (→ 12.4로 대체됨)

| 단계 | 저장소 | 내용 | 동작 변화 |
|---|---|---|---|
| P0 | adaptor | `DevelLocalization`(시스템 API 래퍼, 미지원 플랫폼은 `false`), 태그 변환, 방향 조회, font fallback·줄바꿈 언어 오버로드 | 없음 |
| P1 | core | `DevelActor::Property::LOCALE`, `GetEffectiveLocale`, `LocaleChangedSignal`, push(값이 같으면 중단, walk 뒤 emit) | 쓰지 않으면 없음 |
| P2 | dali-ui | View 래퍼, `SetWindowLocale`, binding의 target별 해석·연결, locale-aware 번역 | **이 단계에서 subtree별 번역이 동작**(텍스트 렌더링은 애플리케이션 locale 기준 그대로) |
| P3 | dali-ui text | 5.5 전체 | 텍스트 담당자 승인 후 |
| P4 | 선택 | 방향 연동, 접근성 locale 보고·문자열, markup `lang` span | 별도 결정 |

### 7.2 테스트 계획 (UTC)

**core**
- 상속, 명시, INHERIT 복귀
- `Add` 시 push
- 값이 같으면 중단: 변경 없을 때 signal 0회
- walk 뒤 emit: handler가 트리를 바꿔도 안전
- 연결 콜백 중 중첩 `Add`
- `Remove` 시 값 유지
- root layer에 지정한 값의 전파

**adaptor**
- 번역 API stub
- 태그 변환
- `FC_LANG` 인자 반영
- libunibreak lang 전달

**dali-ui**
- target의 effective locale로 해석
- target별 refresh 범위
- Actor가 아닌 target
- `SetLocalizedStringOverride(nullptr)`가 계속 컴파일되는지(I5)
- 두 SceneHolder가 서로 다른 locale일 때

**P3**
- 언어 인자와 캐시 key 검증
- 특정 폰트 메트릭 기대값 금지

추가 코드 라인의 patch coverage 90% 기준을 충족해야 합니다.

### 7.3 열린 질문 (결정 필요)
1. **core 거버넌스**: dali-core가 두 번째 상속 UI 속성(`DevelActor::Property::LOCALE`)을 받아들이는가. 불가하면 6장 B′로 갑니다.
2. ~~**시스템 번역 API 형태**~~ → app-core `3b91d8d`로 해소(8.4): domain·복수형 지원, 동기·main-loop 전용, POSIX 이름.
3. **애플리케이션 locale 경로** → D7(`SetApplicationLocale`을 app-core `set_language`로 위임)은 철회했습니다(12.1 B2·S1). `SetApplicationLocale`은 DALi 상태만 바꾸고, DALi 애플리케이션 locale이 libc와 다를 때만 app-core `get_text`를 씁니다(12.3). 수용 여부는 12.5-2에서 결정합니다. D9(`dgettext` 유지, AC3 조건)는 그대로입니다.
4. 방향 연동(5.6), `LayoutDirectionMode::LOCALE`의 의미 → 11장 권고(뷰 단위 연동 안 함, 윈도우 단위 연동). `LOCALE` 모드는 바꾸지 않음(사용자 결정, 12.9).
5. hyphenation `en_US` 고정과 ICU 줄바꿈 gate(`th_TH`)라는 기존 한계를 같이 고칠지.
6. 접근성: View별 locale 보고(bridge는 프로세스 locale, `bridge-accessible.cpp:58-64`)와 역할 문자열 번역.
7. dali-ui API 위치: 공개 `View` 메서드인가, `UiScalePolicy`처럼 extension-api인가(`extension-api/view.h:432`).

### 7.4 위험
- core 승인(P1)과 텍스트 담당자 승인(P3)이 일정상 가장 큰 위험입니다.
- 모든 Actor에 약 16바이트가 늘어납니다. 대신 dali-ui 쪽 상태 기계가 사라집니다.
- font fallback 캐시가 언어 수만큼 커집니다.
- 시스템 API 지연 → 결과 캐시가 필요합니다.
- adaptor `ClearCacheOnLocaleChanged`는 애플리케이션 locale이 바뀔 때 언어별 캐시까지 지웁니다(`font-client-plugin-cache-handler.cpp:378-`). 정확성 문제가 아니라 비용 문제입니다.

---

## 8. app-core `3b91d8d` 반영 재검토 (2026-12-03 추가)

app-core 기준: `~/dali/app-core` `3b91d8d` "feat(app-core): add LocaleManager for app and context language". 경로 `ac/` = `app-core/tizen-cpp/app-core-cpp/`.

### 8.1 app-core가 제공하는 것

| 항목 | 내용 | 근거 |
|---|---|---|
| 번역 C API | `app_core_locale_manager_get_text(domain, msgid, lang, &text)`, `..._get_plural_text(domain, msgid, msgid_plural, n, lang, &text)`(`@since_tizen 10.1`). 번역이 없으면 msgid 복사본으로 성공 | `ac/api/app_core_base.h:86-105,112-133` |
| 언어 이름 | 설치된 POSIX locale(`ko_KR.UTF-8`). codeset이 없으면 `.UTF-8`부터 시도. 지역은 추론하지 않음(`ko` ≠ `ko_KR`) | `ac/app_core_locale_manager.hh:60-63`; `ac/app_core_text_lookup_private.cc:39-42,121-145` |
| domain 해석 | LocaleManager가 `Bind()`한 디렉터리(TextCatalog). 없으면 프로세스 binding | `ac/app_core_text_catalog_private.cc:30-41,92-108` |
| 동작 방식 | 호출마다 다음을 순서대로 하고 끝나면 되돌림: `duplocale`+`newlocale` → `setenv("LANGUAGE")` + `uselocale` + gettext 캐시 무효화 → 필요하면 `bindtextdomain` 교체 | `ac/app_core_text_lookup_private.cc:46-117,158-190` |
| 스레드 계약 | main-loop thread에서만 호출. 실행 중 다른 스레드는 gettext 호출과 환경변수 읽기 금지. **코드상 검사는 없음** | `ac/api/app_core_base.h:88-89,114-115`; `ac/api/app_core_base.cc:87-103` |
| 컨텍스트 언어 | `AppCoreMultiContextBase::Context::GetLocaleManager()`: 명시 언어(`SetLanguage`) 또는 앱 언어 추종, listener 통지. multi-window Context(= DALi 위젯 인스턴스)도 같은 계층 | `ac/app_core_locale_manager.hh:64-112`; `app-core-multi-window-cpp/app_core_multi_window_base.hh:32-35` |
| 앱 언어 | `AppCoreBase::GetLocaleManager()`의 base는 프로세스 언어. `UpdateLang`이 env와 `setlocale`을 적용한 뒤 통지. `app_core_locale_manager_set_language` → `SetAppLanguage` → `UpdateLang`(이후 시스템 언어 추종 중단) | `ac/app_core_base.cc:858-887,919-930` |

### 8.2 설계 결론은 유지(A안), 바뀌는 것은 adaptor·dali-ui 통합부

app-core가 제공하는 것은 두 가지입니다.
- 프로세스 locale을 바꾸지 않고 다른 언어로 번역
- 컨텍스트(위젯 인스턴스)별 언어

값의 상속 위치(core Actor)에는 영향이 없습니다. 오히려 **윈도우 단위 언어의 원천**이 플랫폼에 생기므로, root layer `LOCALE`(A안)이 자연스러운 수신 지점이 됩니다.

| # | 변경점 | 근거 |
|---|---|---|
| D1 | adaptor 번역 서비스 = app-core C API 래퍼. 빌드 시 app-core에 10.1 API가 있는지 검사하고, 없으면 미지원 | 8.1. adaptor spec는 이미 `pkgconfig(app-core-cpp)`에 의존(packaging spec:171) |
| D2 | 복수형 지원 가능 → 명시 locale에서도 `GetLocalizedPluralString` 지원(7.3-2 해소) | `ac/api/app_core_base.h:133` |
| D3 | **DALi locale 정규형을 POSIX(codeset 제외, `ko_KR`)로 변경**(5.3의 BCP 47 정규형 철회). BCP 47 입력은 받아서 변환하고, BCP 47이 필요한 곳(`ShapeWithLanguage`)만 내부에서 변환 | 이유는 아래 목록 |
| D4 | 호출은 이벤트 스레드가 곧 app-core main loop일 때(단일 스레드 모드)만 함. **UI 스레드 모드는 미지원으로 확정**(9.1, 사용자 결정 2026-12-03)하고 애플리케이션 언어로 대체 | `appmodel-normal-tizen.cpp:367-388,445-452`; devel `application.h:106-162` |
| D5 | 결과 캐시: `(언어, domain, msgid[, plural, n])` → 문자열. 무효화 시점은 앱 언어 변경, `RefreshBindings()`, override/bypass 변경, `RegisterDomain`. 호출 1회 비용이 크기 때문 | 8.1 동작 방식 |
| D6 | 실패 처리: `INVALID_PARAMETER`(미설치 언어·인자 오류), `INVALID_CONTEXT`, `OUT_OF_MEMORY` → 애플리케이션 언어 번역으로 대체하고 태그별로 1회 로그 | `ac/api/app_core_base.cc:34-38,87-103` |
| D7 | **[12장에서 철회 — B2·S1]** Tizen에서 `DevelApplication::SetApplicationLocale`을 `app_core_locale_manager_set_language`로 위임. 그러면 libc locale, `LANGUAGE`, `dgettext`, `FC_LANG`, DALi `LocaleState`가 일치해 2.1의 기존 불일치가 사라짐. 이후 LANG_CHANGE 이벤트가 기존 `NotifyLanguageChanged` 경로를 타므로 중복 갱신은 막아야 함 | `adaptor-impl.cpp:1564-1585`; `ac/app_core_base.cc:919-930` |
| D8 | 위젯 앱: adaptor `WidgetContext`가 인스턴스 Context의 `GetLocaleManager()`를 그 인스턴스 윈도우의 root layer `LOCALE`에 연결. 명시 언어면 그 값, 앱 언어를 따르면 빈 값으로 두고, `AddListener`로 갱신. 일반 앱의 윈도우 locale은 DALi API(`SetWindowLocale`)로 지정 | `widget-base-tizen-tcore.cpp:52-73,92-146`(인스턴스마다 Context와 Window). `Factory::Create`가 `WidgetContext`를 `AppCoreMultiWindowBase::Context`로 반환(:61-65) |
| D9 | 애플리케이션 언어 번역은 지금처럼 `dgettext`(빠름, I4). 단 컨텍스트가 `Bind()`만 한 domain은 `dgettext`가 찾지 못하므로, 그런 domain이 생기면 app-core 경로로 통일해야 함(9장 AC3). 현재 app-core 안에는 `Bind` 호출처가 없음 | `ac/app_core_locale_manager.hh:54-58`; grep 0건 |

D3에서 POSIX를 고른 이유는 관련된 곳이 모두 이미 POSIX 형식이기 때문입니다.
- app-core가 요구하는 형식
- DALi `LocaleState`의 정규화(`locale-context.cpp:72-79`)
- `SetApplicationLocale` 예시(`application-devel.h:129`)
- `FC_LANG`: 지금도 POSIX 문자열을 넣음(`font-client-utils.cpp:373-376`)
- hyphenation 사전 이름(`hyph_en_US`)
- ICU gate 비교값(`th_TH`)

### 8.3 수정된 adaptor API 초안 (5.3 대체)

```cpp
// adaptor/devel-api/adaptor-framework/localization.h (new)
namespace Dali::DevelLocalization
{
// Translates |id| of |domain| in |locale| (POSIX name, e.g. "ja_JP") without changing the process locale.
// Event thread only. Returns false when the platform cannot do it (no service, UI-thread mode,
// language not installed); the caller then falls back to the application language.
DALI_ADAPTOR_API bool GetLocalizedString(std::string_view locale, std::string_view domain,
                                         std::string_view id, std::string& out);
DALI_ADAPTOR_API bool GetLocalizedPluralString(std::string_view locale, std::string_view domain,
                                               std::string_view id, std::string_view pluralId,
                                               uint32_t quantity, std::string& out);
DALI_ADAPTOR_API bool CanonicalizeLocale(std::string_view in, std::string& out); // "ko-KR", "ko_KR.UTF-8" -> "ko_KR"
DALI_ADAPTOR_API std::string ToBcp47(std::string_view posixLocale);              // "ko_KR" -> "ko-KR" (shaping only)
DALI_ADAPTOR_API LayoutDirection::Type GetLocaleDirection(std::string_view locale);
}
```

### 8.4 열린 질문 갱신

- **해소**: 복수형 지원, domain 인자 지원, 동기 호출(main-loop 전용이고 비용이 커서 캐시 필요), 태그 형식은 POSIX.
- **새로 생김**
  1. ~~UI 스레드 모드 지원 여부~~ → 지원 불가로 확정(9.1, 사용자 결정).
  2. 컨텍스트가 `Bind`한 domain과 애플리케이션 언어 경로(`dgettext`)의 일관성(AC3).
  3. 앱 LocaleManager의 명시 언어(`AppCoreBase::GetLocaleManager().SetLanguage`, 프로세스 locale은 그대로)를 DALi의 "애플리케이션 locale"로 볼지. 그렇게 보면 DALi는 libc locale 대신 app manager를 따라야 하고, 모든 서비스(번역·font fallback·shaping)에 언어를 명시해서 넘겨야 합니다.

## 9. app-core `3b91d8d` 검토 의견 (DALi 다중 locale 지원 관점)

| # | 등급 | 문제 | 근거 | 수정 제안 |
|---|---|---|---|---|
| AC1 | **필수**(DALi UI 스레드 모드) | 스레드 계약이 문서에만 있고 검사가 없습니다. UI 스레드 모드에서는 DALi 이벤트 스레드의 호출이 main 스레드의 `UpdateLang`과 경쟁합니다. lookup이 저장해 둔 옛 `LANGUAGE`를 복원하면서 새 프로세스 언어를 덮어쓰고, 이후 프로세스의 gettext가 옛 언어로 남습니다. 또 lookup 도중 main 스레드의 gettext는 임시 언어를 봅니다 | 계약 `ac/api/app_core_base.h:88-89`; 검사 없음 `ac/api/app_core_base.cc:87-103`; 저장·복원 `ac/app_core_text_lookup_private.cc:50-75`; main 스레드 쓰기 `ac/app_core_base.cc:858-887`; DALi UI 스레드 `appmodel-normal-tizen.cpp:367-388` | main-loop thread가 아니면 오류를 반환해 오용을 막음(권장 수정). UI 스레드 지원은 하지 않음(9.1, 확정) |
| AC2 | 권장(성능) | 호출마다 locale 생성, `setenv` 2회, 프로세스 전역 gettext 캐시 무효화 2회, binding 교체가 일어납니다. 언어가 바뀌어 binding N개를 재번역하면 N배입니다. 다른 gettext 사용자(DALi 앱 언어 경로, 접근성 문자열)의 캐시도 매번 비워집니다 | `ac/app_core_text_catalog_private.cc:100-106`; `ac/app_core_text_lookup_private.cc:44,56,62,69,73,89-117` | 언어별 `locale_t` 캐시(`UpdateLang` 때 무효화), msgid 배열 일괄 API, `lang`이 현재 프로세스 언어면 언어 scope 생략. 캐시 무효화가 꼭 필요한지(glibc 캐시 key에 locale 이름이 들어가는지)는 app-core 측 확인 필요(**미검증**) |
| AC3 | 권장(일관성, 현재는 잠재) | `Bind()`는 프로세스 binding을 바꾸지 않습니다. 그래서 컨텍스트가 bind한 domain은 일반 `dgettext`(DALi 앱 언어 경로)로는 보이지 않고 app-core API로만 보입니다. 같은 binding이 앱 언어에서는 msgid로, 다른 언어에서는 번역으로 나오게 됩니다 | `ac/app_core_locale_manager.hh:54-58`; `ui/internal/ui-localization-manager-impl.cpp:221` | 현재 언어로 catalog 해석만 하는 경로(예: `lang == NULL`이면 프로세스 언어, scope 없음) 또는 bound 디렉터리 조회 API |
| AC4 | 권장(잠재) | 같은 domain을 **같은 디렉터리**로 다시 등록해도 `-EEXIST`입니다. 실패한 `Bind`는 그 manager를 미바인딩 상태로 두고, 첫 등록자가 소멸하면 항목이 삭제됩니다. 그래서 같은 위젯의 인스턴스 2개가 패키지 domain을 각자 bind하면, 두 번째는 실패하고 첫 인스턴스가 종료되는 순간 남은 인스턴스의 domain이 프로세스 binding으로 되돌아갑니다. 테스트는 디렉터리가 다른 경우만 다룹니다 | `ac/app_core_text_catalog_private.cc:47-50,61-74`; `ac/app_core_locale_manager.cc:154-163`; test `app_core_locale_manager_test.cc:383-398`; DALi는 위젯 인스턴스마다 Context(`widget-base-tizen-tcore.cpp:52-73`) | 같은 `(domain, 디렉터리)` 등록은 참조 계수로 허용하고 디렉터리가 다를 때만 거절. 또는 "앱 수준에서 한 번만 bind" 규칙 문서화 |
| AC5 | 참고 | "언어 미설치"가 null 인자와 같은 `INVALID_PARAMETER`라서, 호출자가 정상적인 런타임 조건(대체 처리)과 프로그래밍 오류를 구분할 수 없습니다 | `ac/api/app_core_base.cc:34-38` | 별도 오류 코드(예: NOT_SUPPORTED) |
| AC6 | 참고 | 설치된 POSIX 이름만 받습니다. `ko-KR`(BCP 47)·`ko`(언어만)은 실패합니다 | `ac/app_core_locale_manager.hh:60-63`; test `LanguageOnlyDoesNotSelectARegion`(:123) | `-` 구분자 허용, "언어에 맞는 설치 locale"을 찾는 helper(선택). DALi는 D3로 대응 가능 |
| AC7 | 참고 | `uselocale()` 반환값을 검사하지 않습니다. 실패해 0이 오면 복원 호출이 조회로 바뀌어 스레드 locale이 바뀐 채 남습니다(정상적인 `newlocale` 결과로는 사실상 발생하지 않음) | `ac/app_core_text_lookup_private.cc:61,74` | 반환값 검사 |
| AC8 | 참고(범위) | LC_MESSAGES만 다룹니다. 컨텍스트별 지역 형식(날짜·숫자)은 없으므로, DALi subtree 포맷은 앱이 effective locale로 ICU 등을 써야 합니다 | `ac/app_core_text_lookup_private.cc:130`(`LC_MESSAGES_MASK`) | 필요하면 별도 기능 |
| AC9 | 참고(통합) | 컨텍스트 언어와 listener는 C++ API만 있습니다(`Context::GetLocaleManager`, `AddListener`). DALi adaptor는 이미 tizen-cpp C++을 쓰므로 사용할 수 있지만, C++ ABI(`std::function`, `std::string`)에 묶입니다 | `ac/app_core_locale_manager.hh:41-112`; `appmodel-normal-tizen.cpp:49-52` | 필요하면 C API |

### 9.1 UI 스레드 모드: 지원 불가로 확정 (실험 확인, 사용자 결정 2026-12-03)

app-core lookup이 잠시 바꾸는 것은 네 가지입니다(`ac/app_core_text_lookup_private.hh:48-51`). 이 중 **애플리케이션(전역) locale(`setlocale`)은 포함되지 않습니다**(테스트 `SetLanguageDoesNotChangeProcessOrThreadState`, `GetTextRestoresThreadLocale`).

| 바뀌는 것 | 범위 |
|---|---|
| 호출 스레드 locale(`uselocale`) | 스레드 단위, 안전 |
| `LANGUAGE` 환경변수 | 프로세스 전역 |
| gettext 캐시 카운터 | 프로세스 전역 |
| domain 디렉터리(`bindtextdomain`) | 프로세스 전역 |

main 스레드 전용이 되는 원인은 프로세스 전역 세 가지입니다. 그중에서도 `LANGUAGE`를 바꿔야만 하는 이유는, app-core `UpdateLang`이 `LANGUAGE`를 프로세스 전체에 설정해 두기 때문입니다(`ac/app_core_base.cc:865-867`). gettext는 스레드 locale보다 `LANGUAGE`를 먼저 읽습니다(`ac/app_core_text_lookup_private.cc:46`).

이 PC(Ubuntu glibc 2.42)에서 실험한 결과입니다. 소스: `/home/jae/ai/locale-subtree-review/experiments/gettext-thread-test/t.c` (실행: `gcc -O1 -pthread -o t t.c && ./t $PWD/locale`)

| 경우 | 결과 |
|---|---|
| A. `LANGUAGE` 없음, 두 스레드가 `uselocale`만 다르게 하고 동시에 200,000회 번역 | 두 스레드 모두 오류 0 |
| B. `LANGUAGE=en_US` 프로세스 설정 + 스레드 `uselocale(ko)` | `"EN-hello"`가 나옴(스레드 locale 무시) |
| C. 다른 스레드가 app-core 방식으로 `LANGUAGE`를 바꿨다 되돌림 | 프로세스 언어로 번역하던 스레드가 30,288/200,000회 다른 언어를 받음 |

**결론**
- 현재 방식으로는 UI 스레드 모드에서 쓸 수 없습니다. main 스레드로 넘겨 실행하는 방법도 통하지 않습니다. DALi 자신의 gettext 호출(`gettext-wrapper.h:58,71`, `view-accessible.cpp:90`)이 UI 스레드에서 돌기 때문에 C처럼 오염됩니다.
- **사용자 결정(2026-12-03): UI 스레드 지원은 불가로 확정합니다.** 실험 A가 보여주는 대안인 방식 변경 두 가지는 반영하지 않습니다. 하나는 app-core가 `LANGUAGE`를 프로세스 전체에 설정하지 않는 것이고, 다른 하나는 `.mo` catalog를 직접 읽는 것입니다.
- 따라서 DALi는 UI 스레드 모드에서 명시 locale 번역을 하지 않고 애플리케이션 언어로 대체합니다(8.2 D4).
- 단일 스레드 모드에서는 DALi의 gettext 호출이 위 세 곳뿐이고 모두 이벤트 스레드라, DALi 내부의 다른 스레드는 오염되지 않습니다.
- Tizen의 glibc 버전으로는 이 실험을 확인하지 않았습니다.

**반박 시도 결과**
- **AC1**: 단일 스레드 모드에서는 이벤트 스레드가 곧 main loop라 발생하지 않습니다. DALi 워커 스레드는 지연 초기화 때 환경변수를 읽습니다(`loader-jpeg-turbo.cpp:99-112`, `font-face-cache-item.cpp:58,82`). 이것은 계약 위반이지만 실질 위험은 낮다고 봅니다. 앱 시작 시 `LANGUAGE`가 이미 설정되고(`ac/app_core_base.cc:959-968` → `UpdateLang`), lookup이 `unsetenv` 대신 `setenv`로 값만 바꾸도록 작성돼 있기 때문입니다(`ac/app_core_text_lookup_private.cc:46-47,68`). 그래서 UI 스레드 모드만 필수로 분류했습니다.
- **AC4**: app-core 안에는 `Bind` 호출처가 없고, 패키지 domain은 `SetI18n`이 프로세스 단위로 bind합니다(`ac/app_core_base.cc:553-569,959-`). 위젯 인스턴스가 직접 bind하지 않는 한 발생하지 않으므로 잠재로 분류했습니다.

## 10. 최종 신규 API 목록 (이 장이 최종본, 5.2–5.4·8.3과 다르면 이 장 우선)

새 struct·enum 타입은 없습니다. 새 class는 12장에서 추가한 core integration interface(`Integration::LocaleChangeObserver`) 하나뿐입니다. locale은 문자열 property 하나로 표현하고 빈 값이 INHERIT입니다(방향 3-값 통합 선례 `98defaad8`). 그래서 별도 policy enum이나 inherit bool이 필요 없습니다. **12장 보완을 반영한 목록입니다.**

### 10.1 dali-core — devel-api만 (public-api 변경 없음)

| 종류 | 선언 | 비고 |
|---|---|---|
| ~~enum 값 `DevelActor::Property::LOCALE`~~ | **추가하지 않음(사용자 결정 2026-12-03, 12.10)** | 아래 `SetLocale`/`GetLocale` 함수로 대신함 |
| 함수 | `void DevelActor::SetLocale(Actor actor, Dali::StringView locale)` | 정규형 POSIX 이름(`"ja_JP"`) 또는 `""`(상속) |
| 함수 | `Dali::String DevelActor::GetLocale(Actor actor)` | 명시값 또는 `""` |
| 함수 | `Dali::String DevelActor::GetEffectiveLocale(Actor actor)` | 해석된 값. `""`이면 애플리케이션 locale. 반환형은 `Actor::GetName()`과 같음(`actor.h:1901`) |
| 타입 별칭 | `DevelActor::LocaleChangedSignalType = Signal<void(Actor)>` | |
| 함수 | `LocaleChangedSignalType& DevelActor::LocaleChangedSignal(Actor actor)` | effective 값이 바뀐 actor에만, 전파가 끝난 뒤 발행 |
| 내부(비공개) | `Internal::Actor`의 `ConstString mLocale`, signal 멤버, `mInheritLocale : 1`; `ActorParentImpl::InheritLocaleRecursively` | 공개 ABI 영향 없음 |
| interface class (integration-api, 12장) | `Integration::LocaleChangeObserver` + `AddLocaleChangeObserver` / `RemoveLocaleChangeObserver` | dali-ui 내부 소비자(텍스트·binding)용 프로세스 단위 통지. 전파 1회당 1번, 바뀐 actor 목록 전달 |
| ~~signal 이름 등록~~ | 하지 않음 | property와 함께 뺌(builder용이었음, 12.10) |
| 규칙(12장 B1·C1·12.6) | 빈 값 = `ConstString()`, 상속 + 부모 없음 = 빈 값, 부모를 잃을 때도 적용(reparent 중 제외) | 공개 API 아님 |

### 10.2 dali-adaptor — devel-api만

새 헤더 `dali/devel-api/adaptor-framework/localization.h`, `namespace Dali::DevelLocalization`(자유 함수, class 없음):

| 선언 | 역할 |
|---|---|
| `bool GetLocalizedString(std::string_view locale, std::string_view domain, std::string_view id, std::string& out)` | app-core `app_core_locale_manager_get_text` 래퍼. 미지원·UI 스레드 모드·미설치 언어면 `false` |
| `bool GetLocalizedPluralString(std::string_view locale, std::string_view domain, std::string_view id, std::string_view pluralId, uint32_t quantity, std::string& out)` | `..._get_plural_text` 래퍼 |
| `bool CanonicalizeLocale(std::string_view in, std::string& out)` | `"ko-KR"`, `"ko_KR.UTF-8"` → `"ko_KR"` |
| `std::string ToBcp47(std::string_view posixLocale)` | `"ko_KR"` → `"ko-KR"`(`ShapeWithLanguage` 입력용) |
| `LayoutDirection::Type GetLocaleDirection(std::string_view locale)` | 내부 `Locale::GetDirection`(`internal/system/common/locale-utils.h:39`)을 공개 |

기존 devel-api handle class에 추가하는 멤버 함수(P3 텍스트 단계):

| 선언 |
|---|
| `FontId FontClient::FindDefaultFontWithLanguage(Character, const std::string& language, PointSize26Dot6 = DEFAULT_POINT_SIZE, bool preferColor = false)` |
| `FontId FontClient::FindFallbackFontWithLanguage(Character, const FontDescription&, const std::string& language, PointSize26Dot6 = DEFAULT_POINT_SIZE, bool preferColor = false)` |
| `void Segmentation::GetLineBreakPositionsWithLanguage(const Character*, Length, LineBreakInfo*, const std::string& language)` |

**overload가 아니라 새 이름을 쓰는 이유**
- 기존 `FindDefaultFont(Character, PointSize26Dot6 = …, bool = false)`(`font-client.h:292-294`) 끝에 언어 인자를 붙인 overload를 만들면 함정이 생깁니다. `FindDefaultFont(c, size, "ja_JP")`가 `const char*`→`bool` 표준 변환으로 기존 함수에 묶여, 언어가 조용히 무시됩니다.
- adaptor에는 같은 이유로 `Shape()`를 그대로 두고 `ShapeWithLanguage`를 따로 만든 선례가 있습니다(`shaping.h:173`).

**신규 없이 재사용하는 것**: `Shaping::ShapeWithLanguage`, `NormalizeLanguageTag`, `Hyphenation::GetWordHyphens(…, lang)`, `TextAbstraction::GetLocaleFull()`(`font-client.h:711`, 애플리케이션 locale 조회), `Adaptor::LocaleChangedSignal()`.

**시그니처는 그대로, 동작만 바뀌는 것**
- ~~`DevelApplication::SetApplicationLocale`의 app-core `set_language` 위임~~ → **12장에서 철회**(동작 변화 없음). 대신 애플리케이션 locale 번역은 DALi `LocaleState`를 원천으로 삼습니다(12.3).
- 위젯 모델: 인스턴스 Context의 언어를 그 윈도우 root layer의 `LOCALE`에 반영합니다.

### 10.3 dali-ui

아래는 public-api 기준입니다. extension-api 자유함수(`Extension::View::SetUiScalePolicy` 선례)로 둘지는 열린 질문입니다(7.3-7).

`Ui::View`(`public-api/views/view.h`, 비가상 메서드 추가):

| 선언 | 역할 |
|---|---|
| `bool SetLocale(StringView locale)` | `CanonicalizeLocale`로 정규화한 뒤 core `LOCALE`에 기록. `""`이면 상속. 잘못된 값이면 `false` |
| `Dali::String GetLocale() const` | 명시값 또는 `""` |
| `Dali::String GetEffectiveLocale() const` | 해석된 값. 빈 값이 아님(`""`이면 `GetLocaleFull()`로 애플리케이션 locale을 돌려줌) |
| `View::LocaleChangedSignalType& LocaleChangedSignal()` (+ 타입 별칭 `View::LocaleChangedSignalType`) | **필수(12장 S6)**. 해석된 값(`GetEffectiveLocale()`)이 바뀔 때 발행: core signal에 더해, 저장값이 `""`인 view에는 애플리케이션 locale 변경도 전달. 앱이 연결한 view만 비용을 냄 |

`UiLocalizationManager`(`public-api/configuration/ui-localization-manager.h`):

| 선언 | 역할 |
|---|---|
| `bool SetWindowLocale(Window window, StringView locale)` | 윈도우 root layer의 `LOCALE` 지정. `""`이면 애플리케이션 locale. `SetWindowScale(Window, float)`(`extension-api/layout-scale-manager.h:255`)과 같은 모양. OffscreenWindow는 root layer property를 직접 지정 |
| `Dali::String GetWindowLocale(Window window) const` | |
| `Dali::String GetLocalizedString(StringView resourceId, StringView domain, StringView locale) const` | 지정한 locale로 직접 조회 |
| `Dali::String GetLocalizedPluralString(StringView resourceId, StringView pluralResourceId, uint32_t quantity, StringView domain, StringView locale) const` | 복수형(app-core가 지원하므로 가능) |
| `using LocaleAwareStringOverrideFunc = bool (*)(StringView resourceId, StringView domain, StringView locale, Dali::String& outString)` | 새 타입 별칭 |
| `void SetLocaleAwareStringOverride(LocaleAwareStringOverrideFunc func)` | overload가 아닌 새 이름. 기존 `SetLocalizedStringOverride(nullptr)` 호출(UTC `:518`)이 모호해지지 않게 하기 위함 |
| `void ClearLocaleAwareStringOverride()` | 기존 `ClearLocalizedStringOverride()`(`:442`)와 대칭 |

**시그니처는 그대로, 동작만 바뀌는 것**
- `SetBindingResource`: target의 effective locale로 번역하고, 그 target만 재번역합니다.
- `Label::SetTranslatableText`, `InputField/InputEditor::SetTranslatablePlaceholder`, `View::SetTranslatableAccessibilityName/Description`: 모두 위 binding 경로를 따릅니다.
- `RefreshBindings`: 번역 캐시도 함께 비웁니다.
- `LayoutDirectionMode::LOCALE`은 바꾸지 않습니다(사용자 결정, 12.9. 새 enum 값도 없음).

### 10.4 개수 요약

| | dali-core | dali-adaptor | dali-ui |
|---|---|---|---|
| 새 class / struct / enum 타입 | class 1 (`Integration::LocaleChangeObserver`) | 0 | 0 |
| 새 enum 값 | 1 (`LOCALE`) | 0 | 0 |
| 새 타입 별칭 | 1 | 0 | 2 (`LocaleAwareStringOverrideFunc`, `View::LocaleChangedSignalType`) |
| 새 자유 함수 | 4 (+선택 2) | 5 | 0 |
| 새 멤버 함수 | 0 | 3 (P3) | View 4, UiLocalizationManager 6 |
| 새 헤더 | 1 (integration-api) | 1 | 0 |
| 공개 등급 | devel-api + integration-api | devel-api | public-api (또는 extension-api) |

## 11. LayoutDirection과 locale의 관계 (추가 검토, 2026-12-03)

질문: 시스템 locale이 LTR인데 어떤 view에 RTL locale(`ar_EG`)을 지정하고, 그 view의 LayoutDirection이 INHERIT이면 하위 subtree는 LTR인가 RTL인가?

### 11.1 현재 설계에서의 결과: LTR
- core의 방향 전파는 `LAYOUT_DIRECTION` 값만 봅니다(`core/.../actor-parent-impl.cpp:695-713`). `LOCALE` property는 방향에 영향을 주지 않습니다(5.6 "연동하지 않음").
- root layer 방향은 애플리케이션 locale에서 옵니다(`adaptor-impl.cpp:695-707,1628-1636`). 따라서 INHERIT 자손은 LTR입니다.
- 텍스트: Label의 기본 방향 모드는 `INHERIT`입니다(`ui/extension-api/ui-config-impl.cpp:83`; `text-model.cpp:387-395`). 그래서 그 subtree의 아랍어 Label도 레이아웃 방향은 LTR이고, BEGIN 정렬은 왼쪽입니다. glyph shaping은 P3 이후 effective locale을 따릅니다.

### 11.2 권고: 뷰 단위는 LTR 유지(연동 안 함), 윈도우 단위는 locale을 따름

| 규칙 | 내용 |
|---|---|
| **D-1 뷰 단위** | View의 locale은 LayoutDirection을 바꾸지 않습니다. INHERIT은 계속 부모 방향을 상속합니다 → 질문의 경우 **LTR** |
| **D-2 윈도우 단위** | 윈도우 locale(`SetWindowLocale`, 위젯 Context 언어)은 그 윈도우의 root 방향을 정합니다. 지금 애플리케이션 locale이 root 방향을 정하는 것(`adaptor-impl.cpp:695-707,1628-1636`)의 윈도우 버전입니다 → 아랍어 윈도우 전체는 **RTL** |
| **D-3 subtree를 뒤집고 싶을 때** | `SetLocale`과 함께 그 view에 `LAYOUT_DIRECTION = RIGHT_TO_LEFT`를 명시합니다. 이후 INHERIT 자손은 core push-down으로 RTL이 됩니다. 편의 API(locale에서 방향을 유도해 유지)는 선택 사항으로 두고 기본값으로 하지 않습니다 |
| **D-4 텍스트만 RTL 정렬하고 싶을 때** | 레이아웃은 앱 방향을 유지하고, 그 Label만 `LayoutDirectionMode::CONTENTS`(텍스트 내용 기준, `label.h:612-614`)로 둡니다. `LayoutDirectionMode::LOCALE`의 의미를 바꾸는 안은 하지 않습니다(사용자 결정, 12.9) |

### 11.3 뷰 단위를 연동하지 않는 이유

1. **방향은 언어가 아니라 문자 체계의 속성입니다.** DALi의 판정 함수 `Locale::GetDirection`은 locale **앞 두 글자**만 표에서 찾습니다. RTL 등록은 `ar`, `ck`, `dv`, `fa`, `he`, `ur`, `yi` 7개뿐입니다(`adaptor/internal/system/common/locale-utils.cpp:44-136`, 판정 로직은 같은 파일 `GetDirection`). 그래서 문자 체계가 여럿인 언어나 표에 없는 RTL 언어(예: 아랍 문자 Punjabi/Sindhi/Kashmiri, Pashto, Uyghur)는 LTR로 판정됩니다. 뷰마다 자동으로 뒤집으면 이런 경우가 잘못 뒤집히거나 뒤집히지 않습니다.
2. **뷰 단위 locale의 주된 용도는 "앱 UI 안의 다른 언어 콘텐츠"입니다.** 언어 선택 목록, 인용 메시지, 사람 이름 같은 경우 UI 골격은 앱 방향을 유지하는 것이 맞습니다. 반대로 "UI 전체가 다른 언어"인 경우는 대부분 윈도우 단위입니다(위젯 인스턴스, 사용자별 화면). 이 경우는 D-2가 처리합니다.
3. **외부 사례도 대부분 분리합니다.**

| 프레임워크 | 방향과 언어의 관계 | 근거 |
|---|---|---|
| WPF | `FlowDirection`이 `Language`와 별개인 상속 속성 | ★`FrameworkElement.cs:3627-3632` |
| Blink | `dir` → `direction`, `lang` → locale로 따로 매핑 | ★`html_element.cc:478-491` |
| Qt Quick Controls | "As of Qt 6.2, the locale property no longer affects this property (mirrored)" — **연동을 뒀다가 제거** | ★`qquickcontrol.cpp:1362-1376` |
| Android | LOCALE 방향 모드가 subtree Context가 아니라 프로세스 기본 locale을 읽음 | ★`View.java:23546-23548` |
| Flutter | 유일하게 연동: `Localizations`가 `Directionality`를 끼움 | ★`localizations.dart:803` |

4. **core 계층이 단순해집니다.** 연동하면 core가 두 상속 속성을 엮어야 하고 locale→방향 판정까지 알아야 합니다. 아니면 dali-ui가 유도한 명시 방향을 써 넣고, 사용자가 직접 지정한 방향과 구분해 추적해야 합니다.

### 11.4 D-2 구현에 필요한 변경 (adaptor)
- `AddWindow`와 `SetRootLayoutDirection`이 root layer에 자기 `LOCALE`이 있으면 그 locale의 방향을, 없으면 애플리케이션 locale의 방향을 쓰도록 바꿉니다. 지금은 모든 윈도우를 애플리케이션 locale로 덮어씁니다(`adaptor-impl.cpp:1628-1636`).
- 윈도우 locale이 바뀌면 그 root layer 방향도 갱신합니다.
- 텍스트 컨트롤은 relayout마다 방향을 다시 읽으므로 따라옵니다(`label-impl.cpp:1932,2353`; `text-controller-relayouter.cpp:1020-1033`). 처음에 적은 "연결 시 읽으므로"는 근거가 틀려 고쳤습니다(12.2). `LayoutDirectionMode::LOCALE`은 코드와 문서 모두 바꾸지 않습니다(사용자 결정, 12.9).
- root 방향은 adaptor가 단일 owner입니다(12장 S3).

### 11.5 불변식 점검

| 불변식 | 충족 여부 |
|---|---|
| 뷰·윈도우 locale을 쓰지 않는 앱의 방향 동작 불변 | ✓ root는 지금처럼 애플리케이션 locale |
| core `LAYOUT_DIRECTION` 의미(3-값, INHERIT = 부모) 불변(`98defaad8`) | ✓ |
| core가 locale 의미를 몰라도 됨(I8 계층) | ✓ 윈도우 연동은 adaptor가 처리 |
| 텍스트 로직 변경은 승인 후(I7) | ✓ D-2는 텍스트 로직을 바꾸지 않고, `LOCALE` 모드도 바꾸지 않음(사용자 결정, 12.9) |

## 12. 최종 설계 2차 리뷰 결과와 보완 (2026-12-03, 이 장이 앞 장보다 우선)

최종 설계(0·5·8–11장)를 독립 검토로 다시 리뷰했습니다. 원문은 `/home/jae/ai/locale-subtree-review/agent-reports/04-final-design-adversarial-review.md`입니다. 영향이 큰 지적은 제가 코드로 다시 확인했고, 반박을 한 번씩 시도했습니다.

### 12.1 확인된 결함과 보완

| # | 등급 | 내용 | 확인 근거 | 보완 |
|---|---|---|---|---|
| B1 | 차단 | 부모 없는 actor(root layer, 떼어 낸 subtree의 루트)를 `""`로 되돌려도 애플리케이션 locale로 돌아가지 않음. 방향 구현을 그대로 따르면, inherit로 바꿀 때 부모가 있어야만 값을 끌어옴 | `core/internal/event/actors/actor-impl.cpp:2028-2039`(`if(inherit && mParent)`) | core 규칙에 "상속 + 부모 없음 = 빈 값(애플리케이션)"을 명시하고 push. 부모를 잃을 때도 같은 규칙 적용(값이 비어 있지 않을 때만 subtree push). 단, reparent 중에는 건너뛰고, `RemoveAll`과 소멸 경로도 다뤄야 함(**12.6**). 그러면 항상 effective(x) = 명시(x) ‖ effective(부모) ‖ `""` |
| C1 | 차단(B1과 함께) | 빈 값 표현이 둘. `ConstString("")`은 빈 문자열도 intern하고 `SetString("")`만 nullptr로 둠. 비교가 포인터라 "같으면 중단"이 깨지고 불필요한 signal이 나감 | `core/internal/common/const-string.cpp:317-338` | 빈 값은 항상 `ConstString()`(nullptr)로 통일 |
| B2 | 차단 | D7(`SetApplicationLocale` → app-core `set_language` 위임)이 재진입 문제를 만듦(아래 목록) | `ac/app_core_base.cc:114-125`, `appmodel-normal-tizen.cpp:614-631`, `application-impl.cpp:265-273`, `core/public-api/signals/base-signal.cpp:90` | **D7 철회**(12.3) |
| S1 | 차단(B2와 함께) | D7의 입력 형식 문제와 되돌릴 수 없는 동작(아래 목록) | `ac/app_core_base.cc:858-880,919-926`; `ac/api/app_core_base.cc:49-58` | D7 철회로 해소 |
| S2 | 수정 | 정규화가 `View::SetLocale` 한 곳뿐. raw property, Builder JSON, root layer 직접 지정, 위젯 Context 언어(resolved 이름 `"ja_JP.UTF-8"`)는 정규화를 거치지 않음 → app-core 조회 실패, 캐시 key 분열. 기존 `'.'` 자르기 선례는 `@modifier`까지 잃음 | `ac/app_core_locale_manager.cc:165-177`; `adaptor/.../locale-context.cpp:70-75` | 정규화를 **소비 경계**로 옮김: `DevelLocalization::*`와 텍스트 서비스가 입력을 항상 정규화, dali-ui getter는 정규형 반환, 위젯 연동은 기록 전에 정규화. codeset만 제거하고 `@modifier`는 유지 |
| S3 | 수정 | D-2(윈도우 locale → root 방향)를 누가 쓰는지 정해지지 않음. adaptor `SetRootLayoutDirection`은 모든 root를 덮어씀. 위젯 윈도우의 root `LOCALE`도 `SetWindowLocale`과 Context listener가 서로 덮어씀 | `adaptor-impl.cpp:695-707,1628-1636` | **adaptor를 root 방향의 단일 owner로**: root layer의 locale 변경을 adaptor가 받아 방향을 다시 계산하고, `SetRootLayoutDirection`은 명시 locale이 있는 root를 건너뜀. dali-ui는 `LOCALE`만 씀. 위젯 윈도우는 Context 언어가 원천이고, 그 윈도우에 대한 `SetWindowLocale`은 Context의 `SetLanguage`로 넘김 |
| S4 | **하지 않음(사용자 결정, 12.9) → 12.29에서 변경** | D-2 때문에 `LayoutDirectionMode::LOCALE`의 문서상 의미("system locale")가 사실상 "윈도우 locale"로 바뀜 | `ui/public-api/text/text-enumerations.h:102-105`; `text-controller-impl.cpp:744-751` | 코드와 문서 모두 그대로 둠. 12.7·12.8은 검토 기록으로만 남김 |
| S5 | 수정 | 첫 위젯 인스턴스는 앱 기본 윈도우를 쓰고, 인스턴스를 지워도 그 윈도우가 다음 인스턴스에 재사용됨. "앱 언어 추종 = 기록 안 함"으로 구현하면 이전 locale이 남음 | `widget-base-tizen-tcore.cpp:104-106`; `widget-application-impl-tizen.cpp:262-265`; 삭제는 목록에서만(`:230`) | bind 때 항상 기록(명시값 또는 `""`). destroy 때 `""`로 복원하고 `RemoveListener`. ecore 위젯 모델은 미지원으로 명시 |
| S6 | 수정 | 애플리케이션 locale이 바뀌어도 저장값(`""`)은 그대로라 core signal이 나가지 않음. 그런데 `View::GetEffectiveLocale()`의 값은 바뀜 → signal만 보는 앱은 변경을 놓침 | 설계 5.4, 10.3 | dali-ui `View::LocaleChangedSignal()`을 **필수**로 하고 의미를 "해석된 값이 바뀜"으로 정의. 앱이 연결한 view에만 core signal과(저장값이 `""`이면) `Adaptor::LocaleChangedSignal`을 합쳐 전달. 연결한 view만 비용을 냄 |
| C2 | 수정 | 텍스트 컨트롤과 binding target마다 signal에 연결하면 첫 연결 때 actor마다 `BaseSignal`이 힙에 할당됨 → 기능을 쓰지 않는 앱도 비용(I4 위반). apply 도중의 target별 refresh는 전체 refresh로 승격됨 | `core/public-api/signals/dali-signal.h:181-187`; `ui/internal/ui-localization-manager-impl.cpp:536-540` | dali-ui 내부 소비자는 **core의 프로세스 단위 통지 하나**로 받음(12.3, 새 integration API). per-actor signal은 앱용으로만 남김(lazy). 대기 target 집합으로 전체 refresh 승격 방지 |
| C3 | 고려 | 복수형 결과를 `n`까지 key로 캐시하면 끝없이 늘어남. 명시 locale 경로에 빈 id·bypass·빈 domain 처리 단계가 빠짐 | `ui/internal/ui-localization-manager-impl.cpp:175-213` | 복수형은 캐시하지 않음. 명시 경로도 앞 단계들을 공유 |
| C4 | 고려 | 접근성 `dali.a11y.locale`은 이미 객체별 속성이라, effective locale로 바꾸기만 하면 TTS가 subtree를 따름 | `adaptor/.../bridge-accessible.cpp:58-69` | A안에서는 값이 core에 있어 adaptor가 바로 읽을 수 있음 → P2로 앞당김 |
| C5 | 고려 | UI 스레드 판별 수단 | `adaptor/internal/thread/common/thread-settings-impl.h:51-62`(`GetThreadId`/`GetMainThreadId`) | 호출 스레드가 main thread가 아니면 미지원으로 처리. UI 스레드 모드에서는 `GetEffectiveLocale`이 명시값을 돌려줘도 번역은 앱 언어라는 점을 문서화 |
| C6 | 고려 | 단계 순서, 테스트, 문서, 스크립팅 등 누락(아래 목록) | 원문 참조 | 12.4 단계표 |

B2의 세부 문제:
- app-core가 LANG_CHANGE 콜백을 동기로 부릅니다(`ac/app_core_base.cc:114-125`). 그래서 DALi의 `OnLanguageChanged` → `PreLanguageChanged` + `LanguageChangedSignal` 발행(`appmodel-normal-tizen.cpp:614-631`, `application-impl.cpp:265-273`)이 앱의 `SetApplicationLocale` 호출 안에서 실행됩니다.
- 지금은 없는 signal 발행이 새로 생깁니다.
- 그 signal handler 안에서 다른 언어로 다시 호출하면, 중첩 Emit이 버려집니다(`base-signal.cpp:90`).
- UI 스레드에서 호출하면 setenv와 setlocale이 main loop와 경쟁합니다.

S1의 세부 문제:
- `"ko-KR"`을 넘기면 app-core 안에서 setlocale이 실패하고 en_US로 대체되는데도 성공을 반환합니다.
- 시스템 언어 추종 해제를 되돌리는 API가 없습니다.

C6의 세부 항목:
- 단계 순서: D8·D-2는 core 변경이 있어야 가능합니다.
- 테스트: dali-ui UTC에 `DevelLocalization` stub이 필요합니다.
- 문서: wiki EN/kr, `text-enumerations.h:103`, `application-devel.h:129`.
- 스크립팅: Builder용 signal 이름 `"localeChanged"`를 등록해야 합니다(`layoutDirectionChanged` 선례).
- ConstString pool은 append-only라 계속 커집니다(영향 낮음).

### 12.2 반박된 지적

- **S4 뒷부분**("이미 연결된 텍스트 컨트롤은 바뀐 root 방향을 따라오지 않는다")은 반박됩니다.
  - Label은 relayout마다 `mController->GetLayoutDirection(self)`로 방향을 다시 읽습니다(`label-impl.cpp:1932` → `Relayout(contentSize, layoutDirection)` `:2353`).
  - relayouter는 이 값이 캐시와 다르면 캐시를 갱신하고 다시 shaping합니다(`text-controller-relayouter.cpp:1020-1033`).
  - 방향 signal → `ChangedLayoutDirection` → `InvalidateLayoutDirectionData` → `RequestRelayout`으로 relayout이 일어납니다.
  - 다만 11.4의 근거 문장("연결 시 읽으므로")은 틀렸으므로 고쳤습니다.
- **검토자가 스스로 반박한 후보**(제가 다시 확인하지는 않음)
  - `"locale"` property 이름 충돌 없음
  - Actor property 개수를 세는 UTC에 영향 없음
  - Signal은 포인터 8B + lazy 할당
  - ConstString pool은 mutex로 보호됨
  - 연결 콜백 중 중첩 `Add`도 일관성 유지
  - overlay layer도 root의 자식
  - OffscreenWindow도 `AddWindow`로 등록됨
  - 새 overload에 모호성 없음

### 12.3 보완된 설계 (바뀐 것만)

**dali-core**
- 규칙
  - 빈 값은 `ConstString()`
  - "상속 + 부모 없음 = 빈 값"
  - 부모를 잃을 때도 같은 규칙 적용(값이 비어 있지 않을 때만 push). 세부 조건은 12.6
  - 값이 같으면 중단
  - walk가 끝난 뒤 emit
- 새 integration API(프로세스 단위 통지, C2 해결):
  ```cpp
  // core/integration-api/locale-change-observer.h (new)
  namespace Dali::Integration
  {
  class LocaleChangeObserver
  {
  public:
    // Called once per propagation, after every changed actor holds its new value.
    virtual void OnLocalesChanged(const std::vector<Dali::Actor>& changedActors) = 0;
  protected:
    virtual ~LocaleChangeObserver() = default;
  };
  DALI_CORE_API void AddLocaleChangeObserver(LocaleChangeObserver& observer);
  DALI_CORE_API void RemoveLocaleChangeObserver(LocaleChangeObserver& observer);
  } // namespace Dali::Integration
  ```
- Builder/스크립트용 signal 이름 `"localeChanged"`를 등록합니다.
- (선택) 값 갱신은 `SetParent` 전에, signal은 `OnChildAdd` 뒤에 둡니다. 그러면 연결 콜백 안에서도 새 값이 보여 reparent 시 중복 번역이 줄어듭니다.

**dali-adaptor**
- **D7 철회**: `SetApplicationLocale`은 지금처럼 DALi 상태만 바꿉니다.
  - 대신 DALi의 애플리케이션 locale(`LocaleState`, `GetLocaleFull()`)을 DALi 안의 단일 원천으로 삼습니다.
  - 번역: effective가 `""`일 때, DALi 애플리케이션 locale이 libc `LC_MESSAGES`와 다르면 app-core `get_text(lang = 애플리케이션 locale)`를 쓰고, 같으면 `dgettext`(현행)를 씁니다.
  - 텍스트 서비스: P3에서 애플리케이션 locale도 명시해서 넘깁니다. → 2026-12-04에 12.16 규칙으로 대체: effective가 `""`이면 언어를 넘기지 않고 지금 경로를 씁니다.
  - UI 스레드 모드에서는 현행(`dgettext`)을 유지합니다.
  - 효과: 2.1의 불일치를 프로세스 상태를 바꾸지 않고 DALi 안에서 해소합니다.
- 정규화: 모든 `DevelLocalization` 입력을 정규화합니다(codeset 제거, `@modifier` 유지, `-`→`_`).
- root 방향: adaptor가 단일 owner입니다(12.1 S3).
- 위젯: Context 언어가 원천입니다. bind 때 항상 기록하고, destroy 때 복원하고 listener를 제거합니다.
- UI 스레드 판별: `GetThreadId() != GetMainThreadId()`.
- 접근성 locale 속성을 effective locale로 바꿉니다(P2).

**dali-ui**
- `View::LocaleChangedSignal()`을 필수로 둡니다(해석된 값 기준, 연결한 view만 비용).
- binding과 텍스트 컨트롤은 core 프로세스 통지로 처리합니다. target별 연결은 없고, 대기 target 집합을 둡니다.
- 복수형은 캐시하지 않습니다. 명시 경로도 빈 id·bypass·빈 domain 단계를 공유합니다.
- `LayoutDirectionMode::LOCALE`은 코드와 문서 모두 바꾸지 않습니다(사용자 결정, 12.9).

### 12.4 단계표 (7.1 대체)

| 단계 | 저장소 | 내용 |
|---|---|---|
| P0 | adaptor | `DevelLocalization`(정규화 포함), 방향 조회 |
| P1 | core | `DevelActor` 함수 4개(property 없음), 규칙(B1·C1), 프로세스 통지 |
| P2 | adaptor + dali-ui | root 방향 owner(D-2), 위젯 연동(D8), 접근성 locale, View API·binding·`SetWindowLocale`, UTC(`DevelLocalization` stub 포함) |
| P3 | adaptor text, dali-ui text | `FontClient`/`Segmentation` 언어 함수, 텍스트에 언어 전달(텍스트 담당자 승인 필요) |
| P4 | 선택 | 편의 API, markup `lang` |

- **2026-12-04 갱신**: 단계는 설계 문서 10장이 최신입니다. `SetWindowLocale`은 빠졌고, 텍스트·접근성 연동(②–⑦, 접근성 locale 포함)은 마지막 단계 P4로 옮겼습니다(12.16). 같은 날 L 확정으로 선택 단계 P3이 없어져 마지막 단계는 P3이 되었습니다(12.18).

### 12.5 남은 결정

1. core에 프로세스 단위 통지(integration API)를 추가할지. C2의 해결 방식입니다. 받아들여지지 않으면 target별 연결을 쓰고 메모리 비용을 감수합니다.
2. ~~D7을 철회하고 대체안(DALi 애플리케이션 locale을 단일 원천으로)을 받아들일지~~ → **결정됨(2026-12-04)**: A안(DALi `LocaleState`)으로 설계합니다(12.20).
3. 부모를 잃을 때 빈 값으로 돌아가는 규칙을 받아들일지. 방향과는 다른 동작입니다. 받아들인다면 부모 소멸 경로에서 통지할지도 정해야 합니다(12.6).
4. 기존 대기 항목: core 수용 여부, dali-ui API 위치, 방향 권고.
5. ~~core에 `LOCALE` property를 둘지~~ → **결정됨(2026-12-03)**: property는 추가하지 않고 함수만 둡니다(12.10).
6. ~~dali-ui에 `SetWindowLocale`/`GetWindowLocale`을 둘지~~ → **결정됨(2026-12-04)**: 추가하지 않습니다(12.12).
7. ~~텍스트·접근성 연동(②–⑦)을 언제 할지~~ → **결정됨(2026-12-04)**: 마지막 단계로 둡니다(12.16).
8. ~~방향 정책 L vs P~~ → **결정됨(2026-12-04)**: L입니다(12.18).
9. ~~core 저장 방식(Actor당 메모리)~~ → **결정됨(2026-12-04)**: 명시 locale만 저장합니다(12.19 ②, 12.21).

설계 요약 문서(다이어그램 포함): `/home/jae/ai/locale-subtree-design.md`. 이 장과 다르면 설계 문서가 최신입니다.

### 12.6 질의응답 중 추가 확인: 부모를 잃는 경로 (2026-12-03)

12.1 B1 보완의 "`Remove`에도 적용"은 그대로 구현하면 문제가 생깁니다. core에서 부모를 잃는 경로를 모두 다시 확인했습니다.

| 경로 | 근거 | 문제 | 보완 |
|---|---|---|---|
| reparent: 새 부모의 `Add`가 내부에서 옛 부모의 `Remove`를 부름 | `actor-parent-impl.cpp:87` → `:176` `SetParent(nullptr)` → `:126` `SetParent(&mOwner)` → `:135` 방향 push | 규칙을 `Remove`에 두면 이동 한 번에 값이 두 번 바뀝니다(`"ja_JP"` → `""` → `"ja_JP"`). 통지와 재번역도 두 번 일어납니다. "같은 locale 부모로 옮기면 0회"라는 테스트 계획(7.2)과도 충돌합니다 | `Add`가 부르는 내부 해제에서는 규칙을 건너뜁니다. 새 부모 값 push 한 번으로 바뀝니다 |
| `RemoveAll` | `actor-parent-impl.cpp:199-224`: `Remove`를 거치지 않고 자식마다 `SetParent(nullptr)` | 규칙을 `Remove`에만 두면 이 경로가 빠집니다 | 공통 지점인 `Actor::SetParent(nullptr)`(`actor-impl.cpp:2107-2129`)에 둡니다. reparent 중에만 건너뜁니다 |
| 부모 소멸: `~Actor` → `UnparentChildren` | `actor-impl.cpp:1636`; `actor-parent-impl.cpp:291-300` | 앱이 자식 handle만 쥐고 있으면 자식이 부모 없이 남습니다. 규칙을 적용하면 소멸자 안에서 통지가 나갑니다. 지금 이 경로의 자식은 off-scene이라 콜백이 없습니다 | **결정 필요**(12.5 3번): ① 소멸 경로는 제외. 떨어져 있는 동안만 옛 값이고, 다시 붙일 때 `Add` push로 바로잡힙니다. ② 적용. 값은 항상 규칙대로이고, dali-ui 통지는 대기 집합에 넣기만 합니다. 권고는 ②입니다. effective scale에서 "떨어진 view는 전역 값을 따른다"로 정한 선례(2026-11-02)와 맞기 때문입니다. 다만 소멸자 안에 새 콜백이 생기므로 core 담당자 검토가 필요합니다 |
| Scene 소멸, core 종료 중 | `scene-impl.cpp:93-99`(root layer 자식을 떼면서 "closing down, no point emit disconnect signals" 주석); `actor-impl.cpp:2109,2118`(`IsShuttingDown()`이면 signal과 message 생략) | — | 규칙 자체를 적용하지 않습니다(값 유지, 통지 없음). 값만 바꾸고 통지를 빼면, 나중에 같은 값의 부모에 붙을 때 재번역이 일어나지 않아 옛 번역이 남습니다. 값을 유지하면 다시 붙일 때 `Add` push로 바로잡힙니다 |

### 12.7 S4 재검토: 로직이 아니라 문구 문제 (2026-12-03, 검토 기록. 12.9 사용자 결정으로 적용하지 않음)

질문: "system locale" 대신 그냥 "locale"이라고 쓰면 되지 않나?

- **결론**: 문구 문제로 낮추는 것이 맞습니다. 다만 "locale"만 쓰면 view의 locale로 읽히므로 "그 텍스트 컨트롤이 들어 있는 윈도우의 locale"이라고 씁니다.
- **문구 문제로 낮출 수 있는 이유**
  - D-2를 넣어도 텍스트 코드는 그대로입니다. `LOCALE`은 원래 윈도우 root layer의 방향을 읽습니다(`text-controller-impl.cpp:744-751`). 바뀌는 것은 adaptor가 root에 쓰는 값뿐입니다.
  - "system locale"은 지금도 정확하지 않습니다. `SetApplicationLocale`도 root 방향을 바꾸므로(`adaptor-impl.cpp:1564-1585` → `SetRootLayoutDirection`) 실제로는 애플리케이션 locale을 따릅니다. 윈도우에 붙지 않은 텍스트는 locale과 무관하게 LTR입니다(`text-controller-impl.cpp:749-750`).
  - 윈도우 locale을 지정하지 않는 앱은 동작이 그대로입니다.
- **"locale"만으로 부족한 이유**: 이 기능이 들어오면 locale이 애플리케이션·윈도우·view 세 단계가 됩니다. D-1에 따라 view locale은 방향을 바꾸지 않습니다. 그래서 윈도우가 `ko_KR`이고 어떤 subtree에 `SetLocale("ar")`을 하면, 그 안의 `LOCALE` 모드 Label은 LTR입니다. 문서가 "locale"이면 읽는 사람은 RTL을 기대합니다.
- **고칠 곳**: 처음 S4에는 `text-enumerations.h`만 적었는데, 같은 문구가 더 있습니다.
  - 공개 header 5곳: `text-enumerations.h:103`, `label.h:620`, `input-field.h:880`, `input-editor.h:904`, `ui-config.h:924`
  - wiki 4곳: `Text.md:90`, `Text-(kr).md:90`, `Localization-&-Multilingual-UI.md:473`, `Localization-&-Multilingual-UI-(kr).md:471`
- **문구안**
  - `text-enumerations.h`: `@brief Determines the layout direction based on the locale of the window that contains the text control.`
  - 컨트롤 header와 `ui-config.h`: `The layout direction is determined based on the locale of the window that contains the text control.`
  - "윈도우에 locale이 없으면 애플리케이션 locale"이라는 규칙은 `SetWindowLocale` 문서에 둡니다.
- **남는 확인**: 로직 변경은 아니지만 텍스트 공개 header의 주석을 고치는 일입니다. 텍스트 담당자는 2026-11-27 리뷰에서 텍스트 header 주석 수정을 모두 반려했습니다(이유 미기재). 그래서 승인 범위는 줄지만 확인은 받아야 합니다.
- **다른 길**: "locale"이 정말 view의 locale을 뜻하게 하려면, `LOCALE`이 view의 effective locale 방향을 읽도록 코드를 바꿔야 합니다(11.2 D-4). 이것은 텍스트 로직 변경이라 승인이 필요합니다.

### 12.8 `LOCALE` = 그 텍스트 컨트롤의 locale (2026-12-03, 검토 기록. 12.9 사용자 결정으로 적용하지 않음) → 12.29에서 고쳐 채택

사용자 의견: "window는 오해를 불러일으킬 수 있음. 그 label의 locale 기준이어야 함." → 12.7의 "윈도우 locale" 문구안을 철회하고 D-4로 정리합니다.

- **현재 코드와 다른 점**
  - 지금 `LOCALE`은 label의 locale이 아니라 윈도우 root layer의 방향을 읽고, 윈도우 밖에서는 LTR입니다(`text-controller-impl.cpp:744-751`).
  - view별 locale이 없는 지금은 두 값의 원천이 같아서(애플리케이션 locale) 차이가 드러나지 않았습니다.
  - 테스트도 이 계약을 고정합니다: root 방향을 직접 바꾸는 helper(`utc-Dali-TextLayoutDirection-internal.cpp:147-153`), `LOCALE` = root 방향(`:210`), 윈도우 밖 LTR(`:299-311`).
- **바꿀 것**
  1. `Controller::Impl::GetLayoutDirection`의 `LOCALE` 분기: 컨트롤의 effective locale(`""`면 애플리케이션 locale)을 읽고 `DevelLocalization::GetLocaleDirection`으로 방향을 정합니다. Label, InputField, InputEditor, TextVisual이 같은 함수를 씁니다(`label-impl.cpp:1932`, `input-field-impl.cpp:1712`, `input-editor-impl.cpp:1743`, `text-visual.cpp:960`).
  2. 갱신 경로: 지금 Label은 자기 방향 signal(`label-impl.cpp:2202`)과 애플리케이션 locale signal(`:2206`)만 받습니다. view locale이 바뀌면 core 프로세스 통지(C2)에서 `LOCALE` 모드 컨트롤에 `ChangedLayoutDirection()`을 부릅니다.
  3. UTC: 위 세 곳의 기대값을 새 계약으로 바꾸고, view locale이 다른 subtree 케이스를 추가합니다.
  4. 문서: header 5곳과 wiki 4곳(12.7 목록). 문구안은 `Determines the layout direction based on the effective locale of the text control.`과 `@see View::GetEffectiveLocale()`입니다.
- **불변식 점검**

| 불변식 | 충족 여부 |
|---|---|
| D-1(view locale은 actor의 `LAYOUT_DIRECTION`을 바꾸지 않음) | ✓ 어떤 actor의 방향도 바꾸지 않습니다. `LOCALE`을 고른 텍스트 컨트롤의 글 방향만 바뀝니다. 기본 모드는 `INHERIT`입니다(`text-model.cpp:387`) |
| view·윈도우 locale을 쓰지 않는 앱의 동작 불변 | 대부분 ✓. 컨트롤 locale = 애플리케이션 locale = root 방향의 원천이기 때문입니다. 예외는 두 가지입니다. 윈도우 밖 텍스트는 LTR에서 애플리케이션 locale 방향으로 바뀝니다. root layer 방향을 직접 바꾸는 앱에서는, 지금은 `LOCALE` 텍스트가 그 방향을 따르지만 바뀐 뒤에는 따르지 않습니다 |
| 텍스트 로직 변경은 승인 후(I7) | ✗ → 텍스트 담당자 승인 필요(로직과 header 주석) |

- D-2(윈도우 locale → root 방향)는 그대로 둡니다. view 배치와 `INHERIT` 모드 텍스트에 필요합니다. `LOCALE` 모드 텍스트는 D-2와 무관해집니다.

### 12.9 S4: 수정하지 않음 (사용자 결정, 2026-12-03) → 12.29에서 바뀜

- **결정**: "그냥 S4 수정하지 마." `LayoutDirectionMode::LOCALE`은 코드와 문서 모두 바꾸지 않습니다. 12.7(윈도우 문구안)과 12.8(D-4)은 검토 기록으로만 남깁니다.
- **그대로 두는 것**
  - 코드: `text-controller-impl.cpp:744-751`(윈도우 root layer 방향을 읽고, 윈도우 밖이면 LTR)
  - 문서: 공개 header 5곳과 wiki 4곳의 "system locale" 문구(12.7 목록)
  - UTC: `utc-Dali-TextLayoutDirection-internal.cpp:147-153, 210, 299-311`
- **남는 점**: D-2를 채택하면, 자기 locale을 가진 윈도우 안의 `LOCALE` 모드 텍스트는 그 윈도우 locale의 방향을 따릅니다. view 단위 locale은 `LOCALE` 모드에 영향을 주지 않습니다.
- **승인 범위**: 텍스트 담당자에게 받을 승인에서 `LOCALE` 모드는 빠지고, 언어 전달(P3)만 남습니다.

### 12.10 core에 `LOCALE` property가 꼭 필요한가 (2026-12-03, 질의응답)

- **결론**: 필요하지 않습니다. 반드시 core에 있어야 하는 것은 값 저장과 상속 전파입니다(모든 Add/Remove를 그 자리에서 아는 곳이 core뿐이기 때문, 0.3·부록 B). property는 그 값에 접근하는 통로 중 하나일 뿐입니다.
  - 함수만으로 노출할 수 있습니다: `DevelActor::SetLocale/GetLocale/GetEffectiveLocale/LocaleChangedSignal`.
  - property 없이 함수만 있는 devel 기능 선례: `DevelActor::SetNeedGesturePropagation`(`core/devel-api/actors/actor-devel.h:307`).
- **property를 넣었던 이유**
  1. 방향과 같은 모양: `LAYOUT_DIRECTION`은 property(`actor.h:788-792`), 함수(`:2251`, `:2262`), signal 이름(`:271`)을 모두 가집니다.
  2. 이름 기반 접근: dali-ui builder는 JSON key를 `GetPropertyIndex`로 property에 연결하고(`ui/internal/builder/builder-impl.cpp:1152`), signal도 이름으로 연결합니다(`builder-signals.cpp:456`).
  - 문자열 값이라 animation이나 constraint 같은 property 고유 기능은 해당 없습니다.
- **빼면 얻는 것**
  - core 공개 표면이 줄어듭니다: property index, 이름, property 처리 코드, signal 이름 등록.
  - S2에서 정규화를 거치지 않던 경로 중 raw property와 Builder JSON이 사라집니다.
  - 12.2의 미확인 항목 중 property 이름 충돌과 property 개수 UTC가 사라집니다.
  - actor당 메모리는 같습니다. 비용은 저장 값에서 나옵니다.
- **빼면 잃는 것**: 방향 API와 모양이 달라지고, JSON에서 locale을 지정하거나 signal을 연결할 수 없습니다. 필요해지면 나중에 추가할 수 있습니다(추가는 호환). dali-ui `View`의 property 표(`ui/public-api/views/view.h:116-130`)에 둘 수도 있습니다.
- **권고**: 함수만 둡니다.
  - I4(기능을 쓰지 않는 앱의 비용)와 I8(core가 locale 의미를 몰라도 됨)은 두 안이 같습니다.
  - property는 나중에 추가해도 호환되지만, 넣은 뒤 빼면 호환이 깨집니다. 그래서 최소로 시작합니다.

### 12.11 요구사항 대조 (2026-12-04)

| # | 요구 | 판정 | 근거와 부족한 점 |
|---|---|---|---|
| 1 | View(actor) 단위 locale 설정과 하위 상속 | 만족 | `DevelActor`·`View`(`SetWindowLocale`은 추가하지 않음, 12.12), effective 규칙, reparent·떼어 내기 규칙 |
| 2 | subtree별 locale에 따른 방향(LTR/RTL) | **view 단위 불만족** | 설계 권고 D-1(view locale은 방향과 무관, 설계 문서 1장). 윈도우 단위만 자동(D-2). view 단위는 앱이 방향을 직접 지정해야 하고(D-3), locale이 바뀌어도 방향은 따라가지 않음 |
| 3 | locale을 Text Component·Text module과 연동 | 부분 만족 | 포함: shaping(`ShapeWithLanguage`), font fallback, 줄바꿈, 번역 binding, 접근성. 빠짐: ① hyphenation 호출부가 `nullptr` → 항상 `en_US`(`text-controller-impl-model-updater.cpp:244`, `async-text-loader-impl.cpp:677`, adaptor `hyphenation-impl.cpp:48`) ② 태국어 ICU 줄바꿈이 `MultilanguageSupport`의 프로세스 locale로 판단(`multi-language-support-impl.cpp:603,1359`) ③ async text loader가 프로세스 locale을 가짐(`async-text-loader-impl.cpp:298`) ④ 폰트 캐시가 script별로 프로세스에 하나이고 애플리케이션 locale 변경 때 통째로 비움(`multi-language-support-impl.h:240-242`, `.cpp:552-556`). `LOCALE` 방향 모드는 윈도우 기준(12.9 결정) |
| 4 | 동적 변경 시 그 subtree만 갱신 | 만족 | push는 그 actor의 상속 자손만 가고 값이 같으면 멈춤. observer는 바뀐 actor만 받음. binding과 텍스트는 바뀐 target만 갱신. 전역 캐시 비우기는 애플리케이션 locale 변경 때만(기존) |

**요구 2 보완안**
- **R2-A(권고)**: 명시 locale이 있고 방향이 INHERIT인 actor를 방향 경계로 삼습니다. 방향은 그 locale의 방향이고, 그 아래 INHERIT 자손은 이 방향을 상속합니다. 방향을 명시하면 locale보다 우선합니다(끄는 방법). → **채택(사용자 결정, 2026-12-04, 12.18)**
  - 윈도우 규칙(D-2)과 같은 규칙입니다. root layer는 부모 없는 view일 뿐입니다.
  - 구현: core 방향 push(`actor-parent-impl.cpp:695-713`)가 "명시 locale + INHERIT" 자식에서 멈추게 합니다. 방향 판정은 adaptor가 등록한 변환 함수(새 integration 함수 1개)를 부르므로 core는 locale을 해석하지 않습니다. property와 메모리 추가는 없습니다.
  - 텍스트: 기본 모드 INHERIT 텍스트는 actor 방향을 읽으므로(`text-controller-impl.cpp:756`) 자동으로 따릅니다.
  - 불변식: property 없음 ✓, I8 ✓, 12.9(`LOCALE` 모드 그대로) ✓, I4 ✓, I7 ✓, 가상 함수 없음 ✓. **core `LAYOUT_DIRECTION` 계약(INHERIT = 부모, `actor.h:791`, 11.5)은 확장됨 → core 담당자 승인 필요**.
- **R2-B**: 같은 구현이지만 view마다 켜야 동작합니다(`DevelActor` 함수 1개 추가). core 계약은 그대로입니다.
- 현재 D-3(앱이 방향을 직접 지정): locale이 동적으로 바뀌면 앱이 방향도 직접 바꿔야 하므로 요구 2·4를 충족한다고 보기 어렵습니다.

**요구 3 보완**: 위 ①–④를 P3 범위에 추가합니다(텍스트 담당자 승인). → 2026-12-04: 설계 문서 7장에 반영하고 마지막 단계 P4로 두었습니다(12.16).

### 12.12 `SetWindowLocale`이 꼭 필요한가 (2026-12-04, 질의응답)

- **결론**: 필요하지 않습니다. app-core 때문에 필요한 것도 아닙니다.
- **윈도우 전체 = root layer**: 윈도우에 붙는 것은 모두 root layer 아래에 있습니다(`core/internal/event/common/scene-impl.cpp:172-175`). 그래서 `DevelActor::SetLocale(window.GetRootLayer(), ...)`(`Window::GetRootLayer()`, adaptor `public-api/adaptor-framework/window.h:231`)로 윈도우 전체 locale을 지정할 수 있습니다. `SetWindowLocale`은 이 호출을 감싼 편의 API입니다.
- **app-core에는 윈도우 단위가 없음**
  - 언어를 가진 단위는 앱(`app_core_base.hh:105`)과 Context(`app_core_multi_context_base.hh:71-72`)뿐입니다.
  - `get_text`는 언어를 인자로 받으므로 윈도우와 무관합니다.
  - DALi 위젯 인스턴스의 Context(`AppCoreMultiWindowBase::Context`)는 `AppCoreMultiContextBase::Context`를 상속합니다(`app_core_multi_window_base.hh:35`). 그래서 인스턴스마다 언어를 가질 수 있지만, 이것은 adaptor가 내부에서 root layer에 반영하면 되는 일(D8)입니다.
  - Context의 명시 언어는 앱이 C++ `LocaleManager::SetLanguage`를 직접 부를 때만 생깁니다. app-core 안에는 호출처가 없고 C API도 없습니다. Context는 생성 때 앱의 base 언어를 받고(`app_core_multi_context_base.cc:42-45`) 그 뒤로도 앱 언어를 따라갑니다(`app_core_multi_window_base.cc:110-129`). adaptor는 지금 `LocaleManager`를 쓰지 않습니다.
- **빼면**
  - dali-ui 공개 API가 2개 줄어듭니다.
  - 위젯 윈도우의 root layer는 adaptor만 쓰게 되어, 앱과 adaptor가 서로 덮어쓰던 문제(S3)가 없어집니다.
  - 정규화는 S2(소비 경계)에서 처리하고, 윈도우 방향은 root layer의 locale 변경 signal로 처리합니다. 둘 다 누가 지정하든 동작합니다.
  - 대가: 윈도우 전체 locale을 바꾸려면 core devel-api를 써야 합니다. 위젯 앱이 DALi API로 인스턴스 언어를 바꿀 수단도 없어집니다.
- **권고**: 뺍니다. 요구 1–4는 그대로 만족합니다. 위젯 인스턴스별 언어를 앱이 바꿔야 한다는 요구가 있으면 유지합니다(결정 대기).
- **결정(2026-12-04, 사용자)**: 추가하지 않습니다. 설계 문서 1장, 5.3, 5.5, 9장에 반영했습니다.
  - 앱은 최상위 view에 `View::SetLocale`을 씁니다. 그 view의 방향은 방향 정책을 따릅니다. L이면 locale의 방향이고, P이면 앱이 직접 지정합니다.
  - root layer의 locale은 adaptor 내부(위젯 인스턴스)와 core devel-api를 쓰는 코드만 씁니다. root 방향 규칙(D-2)은 그대로입니다.

### 12.13 R2 정책 판단: locale 경계(L) vs 부모 방향(P) (2026-12-04, 질의응답)

- **권고: L**(명시 locale + INHERIT 방향인 actor는 그 locale의 방향을 쓰고, 자손은 이를 상속). 11장 D-1(P) 권고를 요구 2·4에 맞춰 뒤집은 판단입니다. → **L로 확정(사용자 결정, 2026-12-04, 12.18)**
- **세 값으로 표현할 수 있는 것**: P에서는 "locale 방향을 따름(동적)"을 표현할 수 없어, 앱이 방향을 계산해 넣고 locale이 바뀔 때마다 다시 넣어야 합니다. L에서는 "다른 locale이지만 부모 방향(동적)"을 표현할 수 없지만, locale을 그 언어로 된 내용 요소에만 지정하는 구조로 해결됩니다.
- **선례**: 애플리케이션 locale이 이미 root 방향을 정합니다(`adaptor-impl.cpp:1630,1634`). L은 이 규칙을 모든 locale 지정 지점으로 넓힌 것입니다.
- **성능**
  - 지금 방향 전파는 INHERIT 자손을 모두 방문하고(값이 같아도 내려감), 바뀐 actor에만 signal과 relayout을 냅니다(`actor-parent-impl.cpp:697-711`).
  - L의 추가 비용은 경계에서의 판정 1회와 순회당 bit 검사 1개뿐입니다. 판정 함수는 locale 앞 두 글자를 약 100개 항목 표와 비교합니다(`locale-utils.cpp` `GetDirection`).
  - 방향이 실제로 바뀔 때의 순회와 relayout은 배치를 바꾸려면 어느 정책이든 드는 비용입니다.
  - 전역 방향 전환과 reparent에서는 경계 아래 subtree를 건너뛰므로 L이 일을 덜 합니다.
- **구현 조건**
  - 판정은 경계에서만 합니다(상속받은 locale로 actor마다 판정하지 않음).
  - locale과 방향을 한 번의 순회로 전파하고, 값이 바뀌지 않으면 멈춥니다.
  - 방향 전파는 명시 방향 자식과 경계 자식에서 멈춥니다.
  - 판정 함수는 adaptor가 등록합니다. 등록이 없으면 P처럼 동작합니다.
- **대가**
  - core 공개 문서의 INHERIT 설명(`actor.h:791`)이 확장되므로 core 승인이 필요합니다.
  - 판정 표의 RTL은 7개 언어뿐이라 보강이 필요합니다.
  - 섞인 컨테이너에는 방향을 명시하도록 안내해야 합니다.

### 12.14 앱 단위 언어 설정의 기존 API (2026-12-04, 질의응답)

| API | 바뀌는 범위 | 번역(gettext)이 따라가는가 | 근거 |
|---|---|---|---|
| app-core `app_core_locale_manager_set_language(lang)`(Tizen 10.0) | 프로세스 전체: 시스템 언어 추종 중단, `UpdateLang`(환경 변수와 `setlocale`), LANG_CHANGE 발행 → DALi `NotifyLanguageChanged` → `UpdateLocale` | 따라감 | `ac/api/app_core_base.h:50`; `ac/app_core_base.cc:919-930`; `appmodel-normal-tizen.cpp:614-625`; `application-controller-impl.cpp:288-290`; `adaptor-impl.cpp:1397-1401` |
| DALi `DevelApplication::SetApplicationLocale(app, locale)` | DALi 상태만(`UpdateLocale`) | 따라가지 않음(libc 그대로) | `adaptor-impl.cpp:1564-1572`. devel-api라 플랫폼 빌드의 앱은 쓸 수 없음(dali-ui 샘플 주석 `samples/text/text-localization-po-example.cpp:505-506,522-523`) |

- 조회: `app_core_locale_manager_get_language`(`LANG` 환경 변수), `app_core_locale_manager_get_system_language`(시스템 설정).
- 설계와의 관계: 앱 단위 API는 새로 만들지 않습니다. 설계의 `""`는 DALi `LocaleState`이고, 두 경로 모두 `UpdateLocale`로 이 값을 바꿉니다. app-core 경로에서는 번역이 지금처럼 `dgettext`를 쓰고, DALi 경로에서는 12.3대로 app-core `get_text`를 씁니다. 설계가 추가하는 것은 앱보다 작은 단위(view/actor, 윈도우)뿐입니다.

### 12.15 다른 프레임워크는 왜 subtree locale로 방향을 정하지 않는가 (2026-12-04, 질의응답)

- **결론**: L을 검토해서 거부했다기보다, subtree locale이 하는 일이 다릅니다.
  - 그 프레임워크들의 subtree locale은 "내용의 언어"입니다. UI 문구의 언어(번역)는 앱 전체에 하나입니다.
  - 방향은 UI 문구의 언어를 따르므로, 그 언어가 정해지는 앱·윈도우 단위에서 정합니다.
- **근거 1. subtree locale이 있어도 번역은 앱 전역입니다**(02 보고서 요약 표의 Q3a)
  - WPF `CurrentUICulture`, WinUI 3 앱 하나의 `ResourceContext`, Qt 전역 `QTranslator`·`qsTr`, GTK gettext, MAUI `CurrentUICulture`
  - 그래서 이들의 subtree locale은 글꼴, shaping, 숫자 형식에만 쓰입니다.
- **근거 2. locale에서 방향을 정하는 곳은 모두 UI 문구의 언어가 정해지는 단위입니다**

| 프레임워크 | 방향의 원천 | 근거 |
|---|---|---|
| Qt | 번역 파일의 문자열 `QT_LAYOUT_DIRECTION`이 `"RTL"`이면 앱 전체 RTL | ★`qtbase/src/gui/kernel/qguiapplication.cpp:218-224` |
| GTK | 전역 기본 방향 = locale 언어의 문자 체계(script) 방향 | ★`gtk/gtk/gtkmain.c:110-146`(`pango_language_get_scripts` → `hb_script_get_horizontal_direction`) |
| Android | 윈도우 Context configuration의 locale → root view 방향 | ★`ViewRootImpl.java:4364`, `Configuration.java:2540` |
| DALi(현재) | 애플리케이션 locale → 모든 root layer 방향 | `adaptor-impl.cpp:1628-1636` |
| Flutter | 번역을 제공하는 `Localizations`가 `Directionality`를 끼움. `Localizations.override`로 subtree의 번역 언어를 바꾸면 방향도 바뀜 | ★`localizations.dart:803` |

  - Flutter는 subtree 단위 번역이 있는 유일한 프레임워크이고, 그래서 subtree 단위 방향 연동도 유일합니다.
  - Flutter도 내용의 언어만 지정하는 `Text.locale`은 방향을 바꾸지 않습니다. 문서는 "Used to select a font when the same Unicode character can be rendered differently, depending on the locale."이고(★`text.dart:623-624`), 방향은 `textDirection ?? Directionality.of(context)`입니다(★`basic.dart:6724`).
  - Android·Compose는 Context를 바꿔 subtree의 문구 언어를 바꿀 수 있지만, 공식 subtree locale 기능은 아니고 방향은 따로 지정해야 합니다(01 보고서 4장 표).
- **근거 3. 언어만으로 방향을 정할 수 없다는 표준 지침**(사본: `evidence/ext/w3c/`)
  - HTML 4.01: "User agents must not use the lang attribute to determine text directionality."
  - W3C i18n Q&A: "do not make the mistake of assuming that language declarations indicate directionality, or vice versa!"
  - W3C Strings on the Web: "language does not imply direction". 방향 정보가 없을 때만 언어로 추정하고("last resort"), 그때는 script(또는 likely script)로 판단합니다. 추정은 틀릴 수 있으므로 덮어쓸 수 있어야 합니다.
- **근거 4. Qt Quick Controls는 연동을 뒀다가 Qt 6.2에서 뺐습니다**
  - 커밋 `6b687ad7ec46`(2021-02-23, QTBUG-91227) "Fix layout is always RTL when locale is RTL": "isMirrored() will always return true when locale is RTL, so that we cannot change the layout."
  - 연동이 `LayoutMirroring OR locale RTL`이라 끌 수 없었던 것이 이유입니다. ChangeLog: "Control's locale property no longer affects layout direction. Use LayoutMirroring instead."
  - 사본: `evidence/ext/qtdeclarative/commits/6b687ad7ec46fed10766f5d26809c4fe430db608.txt`
- **DALi에 대한 판단**
  - DALi의 `View::SetLocale`은 번역 binding(①)으로 그 subtree의 UI 문구 언어를 바꿉니다. 내용 언어 표시가 아니라 Flutter `Localizations.override`와 같은 종류입니다. "방향은 UI 문구의 언어를 따른다"는 공통 원칙을 적용하면 L이 됩니다.
  - P를 택하면 "문구는 아랍어, 배치는 LTR"이 그 subtree의 기본 동작이 됩니다.
  - 다른 프레임워크의 교훈 두 가지를 L의 조건으로 넣습니다.
    1. 명시한 LTR/RTL은 항상 locale보다 우선합니다(Qt의 실패 회피). R2-A 설계에 이미 있습니다.
    2. 방향 판정을 문자 체계 기준으로 보강합니다(W3C, GTK). 지금 DALi 판정은 locale 앞 두 글자 표(RTL 7개)입니다. Android는 ICU `ULocale.isRightToLeft()`를 씁니다(★`TextUtils.java:2152-2158`).
  - 남는 위험(앱 언어 화면 안의 RTL 내용 컨테이너)은 "locale은 그 언어로 된 요소에 지정" 안내로 다룹니다. 이때 방향이 바뀌는 것은 그 텍스트 요소뿐이고, RTL 텍스트에는 원하는 결과입니다. → 12.17에서 범위를 좁힘: 앱이 번역한 문구처럼 문자 체계가 정해진 글에만 적용하고, 사용자 입력 같은 내용에는 `LayoutDirectionMode::CONTENTS`를 씁니다.
  - 권고는 L 그대로입니다(12.13).

### 12.16 텍스트·접근성 연동 ②–⑦: 반영과 순서 (사용자 결정, 2026-12-04)

- **반영 전 상태**(2026-12-03 설계 문서)

| # | 항목 | 반영 전 |
|---|---|---|
| ① | 번역 binding | 반영(P2) |
| ② | shaping 언어 | 일부: P3에 `ShapeWithLanguage`를 쓴다는 것만 있음 |
| ③ | font fallback 언어 | 일부: P3에 API 2개. 언어별 폰트 캐시 없음 |
| ④ | 줄바꿈 언어 | 일부: P3에 API 1개. 태국어 ICU 판단 없음 |
| ⑤ | hyphenation 언어 | 없음 |
| ⑥ | 접근성 locale | 반영(P2) |
| ⑦ | async text | 없음 |

- **결정**: ②–⑦을 모두 설계에 넣고, 가장 마지막에 합니다.
- **반영**: 설계 문서 7장(새 장)과 10장 단계표
  - 단계: P0 adaptor → P1 core → P2 adaptor·dali-ui(번역 ①까지) → P3 선택(방향 편의 API, P 정책일 때만) → P4 마지막(②–⑦, 이어서 선택 항목 markup `lang`)
  - 12.18 갱신: L 확정으로 P3 선택 단계를 없앴고, 마지막 단계는 P3이 되었습니다.
  - ⑥은 P2에서 P4로 옮겼습니다. 12.1 C4의 "P2로 앞당김"을 되돌린 것입니다.
- **추가한 규칙**: effective가 `""`인 컨트롤과 객체는 언어를 넘기지 않고 지금 경로를 씁니다. 그래서 locale을 지정하지 않는 앱은 P4 뒤에도 텍스트·접근성 결과가 같습니다.
  - ④ 줄바꿈과 ⑤ hyphenation은 지금 locale과 무관하게 동작합니다(libunibreak 언어 `NULL`, hyphenation `en_US`). 애플리케이션 locale을 넘기면 모든 앱의 동작이 바뀝니다.
  - 그래서 12.3의 "텍스트 서비스에 애플리케이션 locale도 명시해서 넘김"을 이 규칙으로 대체합니다. `SetApplicationLocale` 뒤 fontconfig 언어가 libc를 따르는 기존 불일치(`font-client-utils.cpp:372-376`)는 그대로 남습니다.
- **코드 위치**: 설계 문서 부록 "7장(P4) 코드 위치". 2026-12-04에 기준 커밋(dali-ui `1b6874853`, dali-adaptor `504461513`)에서 다시 확인했습니다.

### 12.17 웹 지침("언어로 방향을 정하지 말라")과 locale 기반 UI 방향이 함께 있는 이유 (2026-12-04, 질의응답)

- **결론**: 대상이 다른 규칙입니다.
  - 웹 지침은 **내용**(페이지, 문단, 문자열)의 방향을 언어 태그로 추측하지 말라는 것입니다.
  - 플랫폼은 **UI**의 방향을 사용자가 고른 UI 언어로 정합니다.
- **웹 지침의 대상**(사본: `evidence/ext/w3c/`)
  - HTML 4.01: 히브리어 인용 `<Q lang="he" dir="rtl">` 예 바로 뒤에 "User agents must not use the lang attribute to determine text directionality."가 옵니다. 작성자가 `dir`로 방향을 적을 수 있는 내용에 대한 규칙입니다.
  - W3C Q&A: "You must always declare the directionality using the dir attribute." 바로 다음 문단에서 스크롤바는 "part of the browser chrome that is determined by the user, rather than by the language of the page"라고 합니다. 브라우저 UI의 방향은 페이지 언어가 아니라 사용자를 따른다는 뜻입니다.
  - Strings on the Web: 방향 정보가 없을 때만 script 또는 likely script로 추정합니다("last resort").
  - 내용에 금지하는 이유: 같은 언어도 문자 체계가 여럿입니다. ICU 문서의 예는 `en-Hebr`은 RTL, `fa-Cyrl`은 LTR입니다(`/usr/include/unicode/locid.h:798-806`). 사용자 입력은 어떤 문자로 올지 미리 알 수 없습니다.
- **플랫폼이 UI 방향을 locale로 정할 수 있는 이유**
  - 사용자는 언어를 고르지 방향을 고르지 않습니다. 방향 정보가 따로 없는 경우입니다.
  - UI 문구는 앱이 제공하는 번역(닫힌 집합)이라 각 번역의 문자 체계가 정해져 있습니다.
  - 브라우저도 자기 UI는 locale로 정합니다. Chromium `IsRTL()`은 UI(ICU 기본) locale의 언어가 `ar`, `fa`, `he`, `ur`이면 RTL입니다(★`chromium/base/i18n/rtl.cc:85-92,119-144`). `--force-ui-direction` 스위치로 강제할 수 있고(:146-167), 임의 locale은 ICU `uloc_getCharacterOrientation`(CLDR)로 판정합니다(:171-183).
- **W3C의 우려를 피하는 방법**

| 방법 | 예 | 근거 |
|---|---|---|
| 번역이 방향을 선언(추측이 아님) | Qt: 번역가가 `QT_LAYOUT_DIRECTION`을 `"LTR"`/`"RTL"`로 번역. Flutter: 언어별 `WidgetsLocalizations`가 방향을 가짐(`WidgetsLocalizationAr` → rtl) | ★`qguiapplication.cpp:218-224`; ★`generated_widgets_localizations.dart:141` |
| 문자 체계 기준 판정(W3C의 last resort 방식) | Android: ICU `ULocale.isRightToLeft()`(script, 없으면 likely script). GTK: 언어의 script 방향. Chromium: `uloc_getCharacterOrientation` | ★`TextUtils.java:2152-2158`, `locid.h:798-811`; ★`gtkmain.c:113-146`; ★`rtl.cc:171-183` |
| 앱의 선택과 덮어쓰기 | Android: 앱 manifest에 `supportsRtl`이 있어야 방향을 해석(★`View.java:23474-23476,23522`). Chromium: 강제 스위치 | 위와 같음 |

- **DALi에 대한 함의**
  1. 애플리케이션 locale → root 방향(`adaptor-impl.cpp:1628-1636`)은 다른 플랫폼과 같은 관행입니다. 다만 판정이 locale 앞 두 글자 표(`locale-utils.cpp:44-136`, `GetDirection` `:146`)라 위 방법 어디에도 해당하지 않습니다. ICU/CLDR의 script 기준으로 보강해야 하며, L 채택과 관계없이 지금의 root 방향에도 필요합니다.
  2. L은 `View::SetLocale`이 그 subtree의 번역 언어(UI 언어)를 바꾸는 경우에 대한 subtree 판입니다. 그래서 W3C 지침과 충돌하지 않습니다.
  3. 내용(사용자 입력, 외부 데이터처럼 문자 체계를 미리 모르는 글)에는 W3C 규칙을 적용합니다. locale로 방향을 정하지 않고, `LayoutDirectionMode::CONTENTS`(글의 첫 강한 방향 문자, UAX #9 P2)를 쓰거나 방향을 직접 지정합니다. 12.13과 12.15의 "locale은 그 언어로 된 요소에 지정" 안내는 앱이 번역한 문구처럼 문자 체계가 정해진 글에만 적용합니다.

### 12.18 방향 정책 L 확정과 설계 반영 (사용자 결정, 2026-12-04)

- **결정**: "L 정책으로 확정하고 설계 문서에 반영해."
  - 명시 locale이 있고 방향이 INHERIT인 actor(방향 경계)는 그 locale의 방향을 쓰고, INHERIT 자손이 이를 물려받습니다.
  - LTR/RTL을 명시하면 그 값이 우선합니다. `LayoutDirection` 값은 세 개 그대로입니다.
- **설계 문서 반영**(`/home/jae/ai/locale-subtree-design.md`)
  - 1장, 2장: 정책과 규칙. 내용(사용자 입력)에는 `LayoutDirectionMode::CONTENTS`를 씁니다.
  - 4장: core integration-api에 `LocaleDirectionResolver`(함수 포인터)와 `SetLocaleDirectionResolver`(nullptr이면 경계 없음)를 추가했습니다. 내부 변경은 `IsLocaleDirectionBoundary()`, 경계에서 멈추는 `InheritLayoutDirectionRecursively`, adaptor `ResolveLocaleDirection` 등록입니다.
  - 5.3(새 sequence): view locale → 방향. 순서는 locale 값 → 방향 값과 방향 signal → locale 통지입니다. 기존 5.3–5.6은 5.4–5.7이 되었습니다.
  - 6.2: core 규칙
    - 경계는 기존 두 bit로 판단합니다.
    - 판정은 경계의 명시 locale이 바뀔 때만 합니다.
    - push는 명시 방향 자식과 경계에서 멈춥니다. `Add` push도 경계에는 적용하지 않습니다.
    - root layer는 adaptor가 명시값을 쓰므로 경계가 아닙니다.
    - INHERIT 공개 문서를 고칩니다.
  - 6.3: 방향 판정을 script 기준으로 보강합니다(`@modifier`의 script → CLDR likely script → LTR). adaptor의 ICU는 선택 plugin(dlopen, `icu-impl.cpp:29,67`)이라 직접 쓰지 않고 CLDR 표를 둡니다.
  - 9장: 동작이 바뀌는 것에 INHERIT 의미 확장과 판정 보강을 넣었습니다. 판정 보강으로 root 방향이 바뀌는 예는 `ps_AF`, `ug_CN`, `ks_IN`, `pa_PK`입니다.
  - 10장: P 정책용 선택 단계(방향 편의 API)를 없애고 마지막 단계를 P4에서 P3으로 바꿨습니다. P0에 판정 보강, P1에 경계 규칙과 등록 API, P2에 판정 함수 등록을 넣었습니다.
  - 11장: 6번을 지웠습니다(결정됨). 1번(core 수용)에 방향 경계와 INHERIT 문서 변경을 포함했습니다.
  - 12장: 경계 테스트와 판정 예를 넣었습니다.
- **확인한 근거**
  - core 방향 코드: `SetLayoutDirection`(`actor-impl.cpp:2015-2026`), `SetInheritLayoutDirectionEnabled`(`:2028-2039`), `InheritLayoutDirectionRecursively`(`actor-parent-impl.cpp:695-714`, 바뀐 actor만 push 중에 signal과 relayout), `Add`의 방향 push(`:135`)
  - INHERIT 공개 문서: `actor.h:791-793`, `actor-enumerations.h:105`
  - 지금 판정: 표 `locale-utils.cpp:40-140`, 판정 `:146-163`(앞 두 글자, 없으면 LTR). `ps`, `ug`는 표에 없고, `ks`, `sd`, `pa`, `uz`, `az`는 LTR로 들어 있습니다.
  - 이 PC의 ICU 76.1 `isRightToLeft()`
    - RTL: `ps_AF`, `ug_CN`, `ks_IN`, `pa_PK`, `uz_Arab_AF`, `az_Arab_IR`
    - LTR: `pa_IN`, `ug_Latn_CN`, `ks_Deva_IN`
    - `uloc_getCharacterOrientation`은 locale 데이터가 없으면 부모 locale로 대체해서 `dv`, `az_IR`, `ms_Arab`도 LTR을 돌려줍니다. 그래서 판정 기준으로 쓰지 않습니다.
  - glibc locale 이름: `ug_CN@latin`, `ks_IN@devanagari`, `sd_IN@devanagari`, `sr_RS@latin`, `uz_UZ@cyrillic`, `be_BY@latin`(`/usr/share/i18n/SUPPORTED`)
- **남은 승인**: core 담당자(INHERIT 의미 확장, 경계 규칙, 등록 API). 거절되면 방향 경계는 만들 수 없습니다(설계 문서 11장 1번).

### 12.19 Actor당 메모리를 줄이는 안 (2026-12-04, 질의응답)

- **측정**: 이 PC(aarch64)에서 core header를 `-DDALI_PROFILE_UBUNTU`로 컴파일해 `sizeof`를 쟀습니다(header 사본에 멤버를 넣은 변형 포함).
  - `Internal::Actor` 592B
  - bitfield에 bit 하나 추가: 592B(변화 없음)
  - `ConstString` 추가: 600B
  - signal 추가: 608B
  - 지금 설계는 +16B(2.7%)입니다. 32비트 ARM은 포인터가 4B라 +8B로 추정합니다(측정 안 함).
- **크기 근거**: `ConstString`은 `const char* mString` 하나(`const-string.h:263`), `Signal`은 `BaseSignal* mImpl` 하나(`dali-signal.h:191`), bitfield는 `actor-impl.h:2612-2645`입니다.

| 안 | Actor당 | 저장하는 것 | effective 조회 | 장점 | 단점 |
|---|---|---|---|---|---|
| 지금 설계 | +16B | 모든 actor의 effective 값, per-actor signal | O(1) | 단순 | 기능을 쓰지 않는 앱도 비용 |
| ① signal 제거 | +8B | 모든 actor의 effective 값 | O(1) | 동작 변화 없음 | 일반 Actor용 locale signal이 없어짐. 앱용 알림은 dali-ui `View::LocaleChangedSignal`(연결한 view만 저장), adaptor root 처리는 observer로 대신함. `DevelActor`는 devel-api라 앱은 원래 쓸 수 없음 |
| ② 명시값만 저장 | 0B | 명시 locale을 지정한 actor만(core 안의 별도 표) | O(깊이). 명시값이 하나도 없으면 바로 `""` | 기능을 쓰는 앱도 명시한 actor만 비용. 부모 해제 규칙(12.6)이 저절로 성립 | 통지 없이 부모를 잃는 경로(Scene 해제, 부모 소멸)에서 값이 조용히 바뀜. dali-ui가 scene 연결 때(`ViewImpl::OnSceneConnection`, `view-impl.cpp:106`) 번역에 쓴 locale과 비교하는 보완이 필요. View가 아닌 binding target은 이 보완을 받지 못함 |
| ③ 드문 데이터 블록 | 0B | effective가 `""`가 아닌 actor마다 heap 블록. 기존 선택 데이터 포인터(`std::unique_ptr<Annotation> mAnnotation`, `actor-impl.h:2603`)를 넓혀 재사용 | O(1) | 기능을 쓰지 않는 앱은 0B | 최상위 view에 locale을 지정하면(`SetWindowLocale` 대신 권한 방법) 그 아래 모든 actor가 블록(추정 약 32B와 할당 오버헤드)을 가져서 지금 설계보다 많이 씀 |
| ④ custom property | 0B | 명시값을 이름 있는 custom property로 | 이름 조회 | 기존 기능 재사용 | 아래 목록 |

- **④ custom property의 문제**
  1. 이름으로 접근하는 property라 "locale property 추가 안 함" 결정(12.10)과 충돌합니다. 앱과 JSON이 정규화 없이 직접 값을 쓸 수 있습니다.
  2. 값을 쓸 때마다 `PropertySetSignal`이 나갑니다(`object-impl.cpp:510-512`).
  3. 항목마다 `CustomPropertyMetadata` 72B(측정), 문자열 heap, container 슬롯(`object-impl.h:665`)이 듭니다.
  4. 상속과 reparent 통지는 custom property가 해 주지 않으므로 core 코드가 그대로 필요합니다. 저장소만 바뀝니다.
- **권고**: ②를 1안으로 core에 제안합니다(0B). core가 더 단순한 구현을 원하면 ①(+8B)입니다. ③과 ④는 쓰지 않습니다. 설계 문서 11장 6번에 결정 대기로 올렸습니다.
- **②의 불변식 점검**

| 불변식 | 충족 |
|---|---|
| 기능을 쓰지 않는 앱은 비용이 같음(I4) | ✓ 메모리 0B, `Add`/`Remove`는 전역 개수 확인뿐 |
| core는 locale 문자열을 해석하지 않음 | ✓ |
| property 추가 없음(12.10) | ✓ |
| 요구 4: 바뀐 subtree만 갱신 | ✓ 통지 목록은 지금 설계와 같음(바뀐 지점에서 이전·새 값을 비교하고 상속 중인 자손을 모음) |
| L 방향 경계 | ✓ 경계 = 명시 bit + 방향 INHERIT, 값은 별도 표에서 읽음 |
| `ViewImpl` 가상 함수 추가 없음, friend class 없음 | ✓ 기존 `OnSceneConnection` 안에서 처리 |

### 12.20 질의응답: binding 통지, `SetApplicationLocale`, `GetEffectiveLocale`, API 위치 (2026-12-04)

- **지금의 binding 갱신 방식**
  - Label마다 연결하지 않습니다. `UiLocalizationManagerImpl`이 binding을 처음 등록할 때(`ui-localization-manager-impl.cpp:382`) `Adaptor::LocaleChangedSignal`에 한 번 연결합니다(`:683-700`).
  - 언어가 바뀌면 `RefreshBindings`가 등록된 모든 binding을 다시 적용합니다(`:702-708` → `:639-674`). scene 밖에 있는 target도 포함합니다(`BuildRefreshSnapshot` `:611-636`). binding은 target 포인터를 key로 한 `mBindings`에 있습니다(`ui-localization-manager-impl.h:273`).
  - 별개로 Label은 글꼴 정보를 무효화하려고 각자 `Adaptor::LocaleChangedSignal`에 연결합니다(`label-impl.cpp:2206`, `:3379-3383`). 프로세스에 하나뿐인 signal에 연결 항목이 늘 뿐, actor마다 signal 본체가 생기지는 않습니다.
- **새 설계에서 달라지는 점과 이유**
  - 매니저가 한 번만 연결하는 방식은 같습니다. 통지 원천이 하나 늘어납니다(core observer).
  - 바뀐 target만 다시 번역합니다. 지금처럼 전부 다시 번역하면 subtree 하나가 바뀔 때마다 모든 binding을 처리하게 되어 요구 4에 어긋납니다.
  - 애플리케이션 locale이 바뀌면 effective가 `""`인 target만 다시 번역합니다. locale을 지정한 subtree는 바뀌지 않기 때문입니다.
  - 명시 locale target은 `dgettext` 대신 app-core `get_text`에 그 locale을 넘깁니다.
  - adaptor signal은 애플리케이션 locale만 알려 줍니다. 그래서 subtree의 변경은 별도 원천이 필요합니다.
- **`SetApplicationLocale`**: 원래 있던 devel API입니다(dali-adaptor `d3f484776`, 2025-09-09, "Add SetApplicationLocale to dali application", `application-devel.h:126-131`). 설계는 이 API를 바꾸지 않습니다. 사용자 결정에 따라 애플리케이션 locale의 원천은 A안(DALi `LocaleState`)입니다.
- **`GetEffectiveLocale`**: 이번 설계에서 새로 추가합니다. 지금 core, adaptor, dali-ui 어디에도 없고, `actor-devel.h`에는 locale 관련 함수가 하나도 없습니다(grep 0건).
- **떼어 낸 actor와 통지**
  - 설계(지금 설계 기준)는 scene과 관계없이 통지합니다. 떼어 낸 actor에 `SetLocale`을 불러도 그 자리에서 통지합니다.
  - 통지하지 않는 경우는 Scene 해제와 core 종료뿐이고, 이때는 저장값도 바꾸지 않습니다. 그래서 다시 붙일 때 `Add` push가 차이를 찾아 통지합니다. 설계 문서 6.1 5번에 이 규칙을 명시했습니다.
  - 12.19 ②를 택하면 저장값이 없어서 이 규칙이 성립하지 않습니다. 그래서 dali-ui의 scene 연결 확인으로 보완합니다.
- **view의 `SetLocale`을 두는 이유**: core의 `DevelActor::SetLocale`은 devel-api라 플랫폼 앱이 쓸 수 없습니다(샘플 주석 "Apps can only use public headers in platform builds", `text-localization-po-example.cpp:522`).
  - `View`는 `CustomActor`라(`view.h:84`) 내부 코드는 `DevelActor`를 바로 부를 수 있지만, 앱에는 dali-ui의 입구가 필요합니다.
  - 그 밖에 `View` API는 입력 정규화와 검사(잘못된 값이면 `false`)를 하고, 애플리케이션 locale 변경까지 포함한 "해석된 값" 기준 signal을 제공합니다(12.1 S6).

### 12.21 명시 locale만 저장하는 방식 반영 (사용자 결정, 2026-12-04)

- **결정**: "1번은 권고대로 2를 설계에 반영해." 12.19의 ②(명시 locale만 저장, Actor당 0B)를 설계 문서에 반영했습니다.
- **설계 문서에서 바뀐 것**
  - 6.1을 새로 썼습니다.
    - 저장: "직접 지정함" bit(기존 bitfield, 크기 변화 없음)와 core 안의 표 `ActorLocaleTable`(제안 이름)
    - effective: 부모를 따라 올라가며 찾고, 표가 비면 바로 `""`
    - 통지: `SetLocale`, `Add`, 일반 떼어 내기 때 바뀌기 전후 값을 비교해 observer로 한 번
    - 정리: actor가 소멸할 때 표 항목 삭제
    - dali-ui 보완: 번역에 쓴 locale을 기억하고 `ViewImpl::OnSceneConnection`에서 비교
  - core의 actor signal(`DevelActor::LocaleChangedSignal`)과 그 타입을 뺐습니다. `DevelActor` 함수는 3개입니다. adaptor의 root layer 처리도 observer로 바꿨습니다(4.1–4.4, 5.4).
  - sequence 5.1, 5.3, 5.4, 5.5를 고쳤습니다. 5.5에는 Scene 해제 뒤 다른 윈도우에 붙일 때의 scene 연결 확인을 넣었습니다.
  - 8장(비용), 9장(Actor 크기 그대로, 일반 Actor용 signal 없음), 10장(P1, P2 내용), 12장(테스트), 부록(bitfield, `OnSceneConnection`, `locale-context.h`)을 고쳤습니다.
- **11장 권고 변경**
  - 2번(observer): actor signal이 없으므로 통지 수단은 이것뿐입니다.
  - 4번(부모를 잃을 때): 이전 권고는 "부모 소멸 때도 통지"였습니다. 값을 계산하므로 조회는 항상 맞고, 번역은 scene 연결 확인으로 바로잡힙니다. 그래서 "부모 소멸, Scene 해제, core 종료 때는 통지하지 않음"으로 바꿨습니다. 소멸자 안에서 콜백이 생기지 않습니다.
- **12.20 답변 중 바뀐 것**: "Scene 해제 때 저장값을 유지하고 `Add`가 다시 맞춘다"는 설명은 지금 설계(저장값 있음) 기준이었습니다. ② 반영 후에는 저장값이 없으므로 scene 연결 확인이 그 역할을 합니다.

### 12.22 subtree별로 Label을 묶어 두는 방식 검토 (2026-12-04, 질의응답)

- **제안**: locale 경계(직접 지정한 view)마다, 그 locale의 영향을 받는 Label을 미리 묶어 두고 그 묶음 단위로 갱신합니다.
- **지금 설계와의 차이**: 지금 설계도 바뀐 subtree의 Label만 갱신합니다. core가 바뀐 actor 목록을 넘기고, dali-ui가 target 포인터로 binding을 찾습니다(`mBindings`, `ui-localization-manager-impl.h:273`, unordered_map). 차이는 묶음을 미리 만들어 유지하느냐뿐입니다.
- **묶음을 유지할 때의 문제**
  1. **값이 그대로인 이동을 놓칩니다.** 예를 들어 Label을 경계 A(`ja_JP`)에서 경계 B(`ja_JP`)로 옮기면 effective가 같아 core는 통지하지 않습니다. 하지만 묶음은 A에서 B로 옮겨야 합니다. 옮기지 않으면, 나중에 B를 `ko_KR`로 바꿀 때 이 Label이 빠져 옛 번역이 남습니다. 막으려면 값이 아니라 구조가 바뀔 때마다 알려야 하고, 그러면 모든 `Add`/`Remove`가 통지 대상이 됩니다.
  2. **경계를 중간에 넣거나 빼면 묶음이 쪼개지거나 합쳐집니다.** 그때마다 subtree를 훑어 묶음을 옮겨야 합니다.
  3. **수명 관리가 늘어납니다.** 소멸하거나 떨어진 Label을 묶음에서 빼야 합니다.
  4. **철회한 C안과 같은 종류의 문제입니다.** dali-ui에 트리 구조를 캐시하는 방식이고, C안은 이런 캐시가 옛 값을 남기는 차단 결함 2개로 철회했습니다(부록 B).
- **얻는 것**: locale이 바뀔 때 core가 Label이 아닌 actor까지 훑는 비용을 줄입니다. 하지만 locale 변경은 드물고, 그 walk는 바뀐 subtree 안의 포인터 순회뿐입니다. 반면 묶음 유지 비용은 훨씬 잦은 `Add`/`Remove` 때 듭니다.
- **애플리케이션 locale 변경**: 묶음 없이 처리합니다. 명시 locale이 하나도 없으면 지금처럼 전부 다시 번역합니다. 하나라도 있으면 binding마다 effective가 `""`인지 확인합니다. 드문 일이라 비용이 문제 되지 않습니다.
- **권고**: 묶음은 두지 않습니다. "core가 넘기는 바뀐 actor 목록 + 포인터로 binding 찾기"가 이미 subtree 단위 갱신입니다. 설계 문서 5.1에 이 점을 적었습니다.

### 12.23 용어: `Locale`과 `Language` (2026-12-04, 질의응답)

- **권고**: API 이름은 `Locale`입니다(`View::SetLocale`, `GetEffectiveLocale`, `LocaleChangedSignal`).
- **이유 1. 값이 locale입니다.** 언어만이 아니라 지역과 문자 체계를 담습니다(`ll_CC[@modifier]`). 지역은 번역(`pt_BR`/`pt_PT`)과 한자 글꼴(`zh_CN`/`zh_TW`)을 바꾸고, 문자 체계는 방향(`ug_CN`/`ug_CN@latin`, 6.3)을 바꿉니다.
- **이유 2. DALi가 이미 같은 뜻으로 `Locale`을 씁니다.**
  - `Adaptor::LocaleChangedSignal`(`adaptor.h:593`), `DevelApplication::SetApplicationLocale`(`application-devel.h:131`), `GetLocaleFull()`(`font-client.h:711`), `UiLocalizationManager`
  - adaptor 안에서도 `GetLanguageCode()`는 "language component", `GetLocaleName()`은 "locale name"으로 구분합니다(`locale-context.h:43-55`).
  - 그래서 locale에서 뽑은 언어 부분만 받는 텍스트 함수는 `Language`가 맞습니다(`ShapeWithLanguage`, `...WithLanguage`).
- **다른 프레임워크**: 둘 다 씁니다.
  - `Language` 계열: WPF `FrameworkElement.Language`(★`FrameworkElement.cs:3166,3179`), HTML `lang`(★`html_element.cc:388-389`)
  - `Locale` 계열: Qt `QWidget::setLocale`(★`qwidget.cpp:5937`), Android `TextView.setTextLocale(s)`(★`TextView.java:4609,4630`), Flutter `Localizations.override(locale:)`(★`localizations.dart:528-531`), SwiftUI `environment(\.locale)`(Apple 문서)
  - `Language` 계열의 값도 BCP 47 language tag라 지역과 script를 담습니다. 뜻이 아니라 이름 관례(웹, XML의 `xml:lang`)의 차이입니다.
- **주의할 점**
  - `Locale`은 숫자나 날짜 형식까지 바꾼다고 기대할 수 있습니다. 이 설계는 형식을 바꾸지 않으므로 API 문서에 범위(번역, 텍스트, 방향, 접근성)를 적습니다.
  - `LayoutDirectionMode::LOCALE`과 이름이 겹칩니다. `LOCALE` 문서는 바꾸지 않기로 했으므로(12.9), `View::SetLocale` 문서에 "`LOCALE` 모드 텍스트는 root layer 방향을 따른다"를 적습니다(설계 문서 4.4).
- **불변식 점검**

| 불변식 | `Locale` |
|---|---|
| 기존 DALi 이름과 일관 | ✓ |
| 값의 뜻(언어+지역+문자 체계)과 일치 | ✓ |
| `LayoutDirectionMode::LOCALE` 문서 변경 없음(12.9) | ✓ 새 API 문서에만 주의를 적음 |

### 12.24 설계 문서 축약과 방향 판정 함수 질의응답 (2026-12-04)

- **설계 문서 축약**: 사용자 요청으로 설계 문서를 결론만 남기고 줄였습니다(58KB → 14.5KB).
  - 결정 날짜, 결정 과정, 축약 표기(정책 이름, 안 이름, 원 숫자, 단계 기호)를 지웠습니다.
  - 기준 코드는 commit title로 적었습니다(사용자가 `git am`으로 패치를 반영하므로 id로는 비교할 수 없음).
  - 다이어그램은 SVG 5개를 문서에서 링크하고, 원본 `.mmd`를 같은 폴더에 두었습니다.
  - 결정 과정과 근거는 이 보고서에만 남깁니다.
- **방향 판정 함수(`SetLocaleDirectionResolver`)의 역할**: 방향 경계의 방향을 정하려면 locale이 LTR인지 RTL인지 알아야 합니다. core는 locale의 뜻을 모르므로, adaptor가 판정 함수를 core에 등록하고 core가 경계에서 이 함수를 부릅니다. 함수를 등록하는 선례로 `Integration::Log::InstallLogFunction`(`core/integration-api/debug.h:147`)이 있습니다.
- **꼭 필요한가**: 아닙니다. 필요한 것은 core가 경계의 방향을 아는 것입니다. 대안은 `DevelActor::SetLocale`이 그 locale의 방향을 함께 받고, core가 표에 locale과 함께 저장하는 방식입니다. 호출하는 쪽은 dali-ui `View`와 adaptor 위젯 코드뿐이고 같은 판정 함수를 씁니다.
- **권고**: 방향을 함께 넘기는 방식입니다. core의 전역 등록과 core → adaptor 호출이 없어지고, core UTC도 판정 함수를 등록할 필요가 없습니다. 설계 문서 10장 남은 결정에 넣었습니다.
- **core가 adaptor에 의존하게 되는가**: 빌드·링크 의존은 생기지 않습니다. 함수 타입은 core의 integration-api가 정의하고, core는 adaptor header를 하나도 include하지 않습니다(grep 0건). core가 필요한 것을 core가 정의하고 adaptor가 채우는 방식은 이미 쓰고 있습니다: `Core::New(RenderController&, PlatformAbstraction&, ...)`(`core/integration-api/core.h:254-255`), `LogFunction`(`debug.h:137`, adaptor가 설치 `adaptor-impl.cpp:182`). 다만 실행 중에는 core가 adaptor가 준 함수를 불러 그 결과로 자기 방향 값을 정하므로, 이 기능의 결과가 등록된 함수에 달립니다. observer는 core가 알리기만 하고 결과를 쓰지 않는다는 점이 다릅니다. 방향을 함께 넘기는 방식이면 이 호출도 없어집니다.
- **`Locale::GetDirection`은 원래 있던 함수인가**: 네. dali-adaptor 내부 함수입니다(`internal/system/common/locale-utils.h:39`, devel/public/integration API 노출 0건). 표는 최초 가져온 코드부터 있었고("[SRUK] Initial copy from Tizen 2.2 version", 2014-03-03), 조회 조건은 "Modify the direction table query conditions of GetDirection"(2025-09-02)에서 바뀌었습니다. 쓰는 곳은 root 방향(`adaptor-impl.cpp:1630`)과 입력기의 입력 패널 언어 방향(`input-method-context-impl-tcore-wl.cpp:1361`, ecore-wl `:1304`, ubuntu-x11 `:824`)입니다. 그래서 판정을 script 기준으로 고치면 입력기 방향도 함께 바뀝니다. 설계 문서 8장, 9장에 반영했습니다. `DevelLocalization::GetLocaleDirection`은 이 내부 함수를 dali-ui가 쓸 수 있게 여는 새 devel API입니다.
- **판정 함수가 등록되지 않으면**: 방향 경계가 생기지 않아 view locale로는 방향이 바뀌지 않습니다. locale 값, 통지, 번역은 그대로 동작하고, root 방향은 adaptor가 직접 정하므로 영향이 없습니다. 실제 앱에서는 `Adaptor::Initialize`(`adaptor-impl.cpp:177`)가 core를 만든 직후(`:220`) 등록하므로 앱이 actor를 만들기 전에 끝납니다. 등록이 없는 경우는 core만 쓰는 환경(core UTC 등)과 테스트용 adaptor stub(dali-ui `automated-tests/src/dali-test-suite-utils/dali-ui/ui-adaptor.cpp`)입니다. 빈틈: 등록보다 먼저 locale이 지정된 actor는 다음 변경 때까지 방향이 그대로입니다 → 등록할 때 표의 actor를 한 번 다시 판정하거나, actor 생성 전 등록을 규칙으로 둡니다. 방향을 `SetLocale`에 함께 넘기는 방식에는 이 문제가 없습니다.

### 12.25 locale별 문자열 override 제외 (사용자 결정, 2026-12-07)

- **결정**: `SetLocaleAwareStringOverride`, `ClearLocaleAwareStringOverride`, `LocaleAwareStringOverrideFunc`를 이번 설계에서 뺍니다. 실제 요구가 생기면 그때 추가합니다.
- **근거**
  - 기존 `SetLocalizedStringOverride`도 dali-ui 제품 코드에서는 쓰지 않습니다. 쓰는 곳은 UTC, 샘플 두 개(`samples/text/text-localization-example.cpp:186` 등), wiki뿐입니다. locale별 버전이 필요한 앱은 그보다 더 적습니다.
  - 나중에 추가해도 호환됩니다(가상 함수가 아닌 멤버 추가와 조회 단계 하나).
  - locale을 지정한 target의 번역은 override 없이 app-core `get_text`로 동작하고, 테스트는 `DevelLocalization` stub으로 번역을 바꿔 끼웁니다.
- **설계 문서 반영**: 3장 API 다이어그램과 선언에서 지웠습니다. 5.2 표의 명시 locale 행은 "결과 캐시 → app-core `get_text`"가 되었습니다. 기존 override는 effective가 `""`인 target에만 쓴다는 규칙을 5.2에 적었습니다.
- `GetLocalizedString(resourceId, domain, locale)`, `GetLocalizedPluralString(..., locale)`은 남깁니다. binding 없이 텍스트를 직접 넣는 앱이 다른 locale의 번역을 얻는 유일한 방법이기 때문입니다.

### 12.26 `ToBcp47` 제외 (사용자 결정, 2026-12-07)

- **결정**: `DevelLocalization::ToBcp47`을 이번 설계에서 뺍니다. 텍스트 연동의 shaping에는 컨트롤 locale의 언어 코드만 넘깁니다(예: `ja_JP` → `ja`).
- **근거**
  - 지금 시스템 shaping도 언어 코드만 씁니다. adaptor가 locale에서 `_` 앞부분만 잘라(`locale-context.cpp:70-80`) HarfBuzz에 넘깁니다(`shaping-impl.cpp:55-60`). 언어 코드는 그 자체로 BCP 47 태그라 변환이 필요 없습니다.
  - BCP 47을 받는 `ShapeWithLanguage`와 `NormalizeLanguageTag`는 "Support text shaping language"(2026-11-11)에서 들어왔고, 아직 부르는 곳이 없습니다. `NormalizeLanguageTag`는 `_`와 `@`를 거부합니다(`text-language.h:44`).
  - 잃는 것은 지역이나 문자 체계로만 구분되는 글리프(중국어 번체/간체, 세르비아어 라틴 문자 등)이고, 지금 시스템 shaping과 같은 수준입니다. 글꼴 고르기에는 지역을 포함한 언어가 따로 전달됩니다.
- **설계 문서 반영**: 3장 다이어그램과 선언에서 지웠고, 7장 shaping 행을 "언어 코드"로 고쳤습니다.

### 12.27 locale로 바뀐 방향의 layout 무효화 누락 보완 (2026-12-07, 질의응답 중 발견)

- **발견**: dali-ui는 방향 변경을 두 경로로만 알아챕니다.
  - on-scene layout root만 `LayoutDirectionChangedSignal`에 연결합니다(`view-data-impl.cpp:6492-6527`). 이 handler가 하위 트리를 무효화합니다(`:7368-7398`).
  - 중간 View는 `LAYOUT_DIRECTION` 속성 쓰기를 `OnPropertySet`에서 가로챕니다(`view-data-impl.cpp:4474-4504`, 설명 `view-impl.cpp:742-760`).
  - locale 때문에 바뀐 방향은 core 안에서 바뀌므로 속성 쓰기가 아니고, 방향 경계 view는 보통 layout root가 아닙니다. 그래서 그 view 아래의 배치(좌우 반전)가 다시 계산되지 않습니다.
- **보완**: `View::SetLocale`(구현은 `ViewDataImpl::SetLocale`)이 core 호출 뒤 자기 방향이 바뀌었는지 확인하고, 속성 쓰기 때와 같은 `InvalidateSubtreeLayoutForDirectionChange()`(`:6395`)와 `InvalidateMeasure()`(`:2717`)를 부릅니다. 이미 signal로 처리된 layout root는 건너뜁니다.
- **기존 동작으로 처리되는 것**: 번역 문자열이 들어가면 Label이 `SetText`에서 `InvalidateTextMeasure()`로 자기 크기를 다시 측정합니다(`label-impl.cpp:363-371`). 텍스트 컨트롤은 자기 `LayoutDirectionChangedSignal`로 글 방향을 다시 계산합니다(`label-impl.cpp:2202,3373`).
- **설계 문서 반영**: 5.1 sequence에 Label, 방향 signal, `SetText` 재측정, `View`의 하위 트리 무효화 단계를 넣었고, 설명 두 줄을 더했습니다. 4장 다이어그램은 `ViewImpl` 대신 `ViewDataImpl`([신규] `SetLocale`, [변경] `OnViewSceneConnection`, 기존 무효화 함수 2개)로 바꿨습니다.

### 12.28 설계 문서 전체 점검 (2026-12-07)

- **남아 있던 옛 내용:** 없음. 제거한 API(`SetWindowLocale`, `LocaleAwareStringOverride`, `ToBcp47`, core actor signal), 옛 저장 방식(`mInheritLocale`, effective 저장), 결정 기록(날짜, 안 이름, 원 숫자, 단계 기호, 보고서 참조), 지운 장(단계, 남은 결정, 테스트)을 가리키는 참조를 검색해 0건임을 확인했습니다.
- **다이어그램:** 문서 안 Mermaid 5개와 SVG 사본의 원본이 같음을 확인했습니다.
- **고친 것**
  1. 3장 선언: 다이어그램이 쓰는 `LocaleDirectionResolver` 타입 별칭과 `View::LocaleChangedSignalType` 별칭을 선언에 넣었습니다. `CanonicalizeLocale`(예: `"ja-JP.UTF-8"` → `"ja_JP"`, `@modifier` 유지)과 `GetLocaleDirection`(script 기준)의 뜻을 주석으로 적었습니다. 규칙 표에서 형식 규칙을 뺀 뒤 설명이 없던 부분입니다.
  2. 4장 계층 표: dali-ui가 맡는 일에 "방향이 바뀐 view의 layout 무효화"를 넣었습니다(12.27 보완).
  3. 5.4: 위젯 인스턴스가 Context 언어가 바뀌면 다시 쓴다는 점을 넣었습니다.
  4. 6장 6번: 판정 함수를 부르는 때를 바로잡았습니다. locale이 바뀔 때만이 아니라, 경계가 생길 때(locale이 있는 actor의 방향을 INHERIT으로 되돌릴 때 포함)도 부릅니다. 경계가 없어질 때의 방향과, 판정 함수를 core를 만든 직후 등록한다는 점도 넣었습니다.
  5. 6장 7번: 문장을 다듬었습니다.
  6. 8장: 번역 결과 캐시를 비우는 때(애플리케이션 locale 변경, `RegisterDomain`, `RefreshBindings`)를 다시 넣었습니다. 축약할 때 빠졌던 규칙입니다.

### 12.29 `LayoutDirectionMode::LOCALE` = 컨트롤의 effective locale (사용자 결정, 2026-12-07)

- **결정:** Label, InputField, InputEditor에서 `LayoutDirectionMode::LOCALE`은 시스템 locale이 아니라 그 컨트롤의 effective locale에 따라 방향을 정합니다. effective locale이 `""`이면 시스템 locale에 따릅니다. 12.9("S4 수정하지 마")를 바꾸는 결정입니다.
- **설계**
  - `Text::Controller::Impl::GetLayoutDirection`(`text-controller-impl.cpp:744-757`)의 `LOCALE` 분기에서 `DevelActor::GetEffectiveLocale(actor)`를 읽습니다.
  - 값이 있으면 `DevelLocalization::GetLocaleDirection`으로 방향을 정합니다.
  - `""`이면 지금 경로 그대로입니다. 윈도우 root layer의 방향을 쓰고, 윈도우 밖이면 LTR입니다. 그래서 locale을 지정하지 않는 앱은 동작이 같습니다.
  - Label, InputField, InputEditor, TextVisual(`text-visual.cpp:960`)이 같은 함수를 쓰고, 비동기 텍스트는 계산된 방향을 넘겨받습니다(`label-impl.cpp:1932`).
  - 갱신: dali-ui가 core 통지에서 `LOCALE` 모드 컨트롤을 찾아 새 `OnEffectiveLocaleChanged`를 부르고, 컨트롤은 기존 `ChangedLayoutDirection`으로 relayout합니다(`label-impl.cpp:3376`, `input-field-impl.cpp:2516`, `input-editor-impl.cpp:2574`). dali-ui는 `LOCALE` 모드 컨트롤 목록을 둡니다.
- **12.8 D-4와 다른 점:** 12.8은 `""`일 때도 애플리케이션 locale의 방향을 직접 쓰자고 했습니다. 이번 결정은 `""`이면 지금 경로를 그대로 둡니다. 그래서 윈도우 밖 텍스트가 LTR로 남고, root layer 방향을 직접 바꾸는 경우도 지금처럼 따릅니다.
- **기존 UTC:** 그대로 맞습니다. root 방향을 직접 바꾸는 helper(`utc-Dali-TextLayoutDirection-internal.cpp:147-153`)와 `LOCALE` = root 방향 기대값(`:210`), 윈도우 밖 LTR(`:299-311`)은 모두 effective locale이 `""`인 경우입니다. effective locale이 있는 경우의 케이스를 새로 더합니다.
- **문서:** `LOCALE` 설명 문장을 고칩니다. 같은 문장이 공개 header 다섯 곳(`text-enumerations.h:103`, `label.h:620`, `input-field.h:880`, `input-editor.h:904`, `ui-config.h:924`)과 wiki 네 곳(`Text.md:90`, `Text-(kr).md:90`, `Localization-&-Multilingual-UI.md:473`, `Localization-&-Multilingual-UI-(kr).md:471`)에 있습니다.
- **승인:** 텍스트 로직과 텍스트 공개 header 주석을 바꾸므로 텍스트 담당자 확인이 필요합니다.
- **설계 문서 반영:** 1장 범위 밖, 2장 텍스트 방향 규칙, 3장 API 다이어그램(`SetLayoutDirectionMode` [변경], `Text::LayoutDirectionMode` enum의 `LOCALE` [변경])과 설명, 4장 구조 다이어그램(`Text::Controller::Impl::GetLayoutDirection` [변경], `OnEffectiveLocaleChanged` [신규], `LOCALE` 모드 컨트롤 목록 [신규])과 계층 표, 5.1 sequence, 새 5.5, 7장, 8장을 고쳤습니다.

## 부록 A. 외부 소스 고정 커밋

| 대상 | 저장소 | SHA |
|---|---|---|
| Android framework | aosp-mirror/platform_frameworks_base (`android17-qpr2-release`, `android-17.0.0_r2`와 동일) | `008444ab4b0b846a884dcbe6de97d8d5cd4e7451` |
| minikin / libcore | android.googlesource.com (`android17-qpr2-release`) | `7f90b6ef…` / `ede15693…` |
| Jetpack Compose | androidx/androidx (androidx-main) | `404184e8aafcc3d2535e7c82ab3724d585b7ff79` |
| Flutter | flutter/flutter (master) | `4b89e4cb1f404feb621827c94d7ac4513ed18916` |
| Skia | google/skia (Flutter DEPS) | `b546264dbffedaa4adac8c25d53e99855e4c3730` |
| WPF | dotnet/wpf (main) | `4d8df4924e8be3d2279e022346649e8f862166ab` |
| WinUI 3 | microsoft/microsoft-ui-xaml (main) | `f8f09309fdb93447446a4da146d0ee984d03ca23` |
| Qt | qt/qtbase, qt/qtdeclarative (dev) | `32c4977e…`, `86e891fb…` |
| Chromium | chromium/chromium (main) | `e6b006c848a9624091335811191aa716aa94cfd1` |
| GTK 4 | GNOME/gtk (main) | `462faf1f709f8b4381409f763ea9ffd432080ef2` |
| .NET MAUI | dotnet/maui (main) | `370d60a8ec59e09d45fac7893d155bfc0687cb79` |
| SwiftUI/UIKit | Apple 문서(소스 비공개) | — |

원본 사본과 관련 자료는 재부팅 후에도 유지되는 `/home/jae/ai/locale-subtree-review/`에 보존했습니다(목록은 그 폴더의 `README.md`).
- 외부 소스: `evidence/ext/`(`MANIFEST.txt`, `evidence/scripts/saved-files-locale.txt`에 파일 목록)
- 조사 에이전트 보고서 원문: `agent-reports/`

## 부록 B. 독립 검토에서 바로잡은 것

| 항목 | 내용 | 조치 |
|---|---|---|
| B1 (차단) | C안: override 수가 0으로 돌아오면 연결 시 검사를 건너뛰어 off-scene에서 옮겨진 View가 이전 언어로 남음 | C안 철회. B′에서 gate 수정 |
| B2 (차단) | C안: 연결 콜백 중 중첩 `Add`(`actor-impl.cpp:2088-2099`)에서 자식이 아직 갱신 전인 부모 캐시를 복사 | C안 철회. A안은 core push로, B′는 캐시 없음으로 해소 |
| S1–S8 | 통지 순서와 재진입, 텍스트 통지 경로, overload 모호성, SceneHolder·윈도우 소멸, 태그 형식, `dgettext` 이중 원천, 비View target, 접근성 | A안 5.2–5.4와 6장에 반영 |
| 인용 정정 | (1) "원천 1개" → 원천 2개(2.1) (2) dali-ui 방향은 root만 연결 → 텍스트 컨트롤·ScrollView는 인스턴스마다(2.4) (3) LayoutController 인용 오해석 수정(2.6) (4) window scale 표 줄 번호(2.5) (5) "줄바꿈 호출 단위 API 있음" 과장 → 없음(2.3) (6) 캐시·async 인스턴스 누락 보완(2.3) (7) 접근성 binding·InputEditor 연결 추가(2.2, 2.3) | 본문 반영 |
| B안 평가 | root map 수명 관리가 복잡하다는 평가는 부당(`layout-scale-manager-impl.cpp:160-170,231-240`) | 기각 사유를 "통지 계층"으로 수정 |

### 12.30 자동 번역과 locale 방향 제거, Actor public API와 Actor signal (사용자 결정, 2026-12-07)

**사용자 수정 요청**
- observer로 label의 locale 변경을 추적해 translatable text를 자동으로 다시 번역하던 처리를 뺀다. 자동 번역이 안 되는 것은 이 설계의 한계로 둔다. 앱이 locale 변경 이벤트에서 locale과 string id로 번역 문자열을 받아 직접 설정한다.
- `SetLocale`과 방향 INHERIT로 LTR/RTL을 자동으로 정하던 방향 경계를 뺀다. `SetLocale`은 locale만 정한다. 앱이 subtree root에 locale을 지정하면서 그 locale의 방향을 확인해 `SetLayoutDirection`(LTR/RTL)을 직접 지정한다. 시스템 locale이 바뀔 때 adaptor가 root layer에 INHERIT가 아닌 LTR/RTL을 쓰는 것과 같은 방식이다(확인: `Adaptor::SetRootLayoutDirection`, adaptor-impl.cpp:1628-1636, `root.SetProperty(LAYOUT_DIRECTION, …)`).
- core API를 devel(`DevelActor`)이 아니라 public `Actor`에 두고, 관련 이벤트도 dali-ui View가 아니라 Actor에 둔다.

**사용자 결정**
- `GetLocaleDirection`은 dali-adaptor public-api로 제공된다고 가정한다. dali-ui wrapper는 두지 않는다.
- binding 대상에 앱이 직접 설정한 글이 애플리케이션 locale 변경 때 binding 번역으로 덮이는 것은 지금도 같은 동작이다(`OnLocaleChanged` → `RefreshBindings`가 모든 binding을 다시 적용, ui-localization-manager-impl.cpp:639-708). 문서 규칙으로 막지 않고 한계로만 둔다.
- 앱 수준의 locale 변경 signal은 두지 않는다. actor별 signal만 둔다.
- signal 순회는 `SetLocale`과 `Add`에서 한다. 애플리케이션 locale 변경도 Actor signal로 알린다(effective가 `""`인 actor에 비교 없이). signal이 있는 actor마다 마지막으로 알린 값을 저장한다(처음 값은 signal을 처음 꺼낼 때의 effective).

**근거**
- core 방향 전파 `InheritLayoutDirectionRecursively`가 같은 구조다. 바뀐 actor에서 시작해 방향을 지정한 자식에서 멈추고, 값이 바뀐 actor마다 `LayoutDirectionChangedSignal`을 보낸다(actor-parent-impl.cpp:695-713). `Add`에서도 같은 순회를 한다(:135). 따라서 observer 없이 actor별 signal로 충분하다. observer는 dali-ui 자동 번역에 바뀐 actor 목록을 한 번에 넘기려고 두었던 것이다.
- 방향 signal은 public이고(actor.h:892, :3100) `Internal::Actor` 멤버다(actor-impl.h:1952-1954). locale signal은 Actor 크기를 늘리지 않도록 core 표에 두고 기존 bitfield의 bit 하나로 표시한다.
- 방향 순회는 자식 목록을 도는 중에 signal을 보낸다(actor-parent-impl.cpp:707-711). locale은 모은 뒤 보낸다. dali-ui `RefreshBindings`가 snapshot을 쓰는 것과 같은 이유다(ui-localization-manager-impl.cpp:648-650).
- 떼어 낼 때와 부모가 소멸할 때 signal을 보내지 않아도, 다음 `Add`에서 마지막으로 알린 값과 비교하므로 놓치지 않는다. 계산으로는 "옮기기 전 값"을 알 수 없는 경로(부모 소멸 뒤 다시 붙이기)를 이 저장 값이 메운다.
- 설계 이전에 앱이 쓸 수 있는 시스템 언어·locale 변경 이벤트는 DALi public API에 없다. public은 `InputMethodContext::LanguageChangedSignal`(입력기 언어, input-method-context.h:481-487)뿐이다. `Application::LanguageChangedSignal`/`TaskLanguageChangedSignal`(application.h:359/435)과 `LifecycleController::LanguageChangedSignal`(:135)은 devel, `Adaptor::LanguageChangedSignal`/`LocaleChangedSignal`(adaptor.h:579/593)은 integration이다. core와 dali-ui public에는 없다. 그래서 애플리케이션 locale 변경도 Actor signal로 알린다.

**설계 문서에서 빠진 것:** `Integration::LocaleChangeObserver`와 Add/Remove 함수, `SetLocaleDirectionResolver`와 `LocaleDirectionResolver`, 방향 경계와 `LAYOUT_DIRECTION`·`INHERIT` 공개 문서 확장, `DevelActor::SetLocale/GetLocale/GetEffectiveLocale`, `Ui::View::SetLocale/GetLocale/GetEffectiveLocale/LocaleChangedSignal`, binding의 effective locale 번역과 바뀐 target 재번역, scene 재연결 때 번역 확인, locale로 바뀐 방향의 layout 무효화 보완(12.27).

**들어간 것:** public `Actor::SetLocale/GetLocale/GetEffectiveLocale/LocaleChangedSignal`(`Signal<void(Actor, StringView)>`), core integration `NotifyApplicationLocaleChanged`, dali-adaptor public `Localization::GetLocaleDirection`, core 표의 signal과 마지막으로 알린 값, `LOCALE` 모드 텍스트 컨트롤이 자기 signal을 연결(12.29의 effective locale 기준은 유지).

**남은 확인:** core public API 심사, `LOCALE` 모드의 text owner 확인, Confluence 페이지의 PNG 다섯 장 다시 올리기. 저장소 브랜치 `locale-subtree`의 자료 사본(commit "locale subtree")은 이 변경 전 상태다.

### 12.31 재검토와 번역·방향 API 제외 (사용자 결정, 2026-12-07)

**재검토 (12.30을 반영한 설계 문서 대상)**
- 네 항목(자동 번역 제거, locale 방향 제거, Actor public API, Actor signal)은 모두 타당하다.
  - public이어야 하는 이유: View 함수를 빼면 앱이 쓸 길은 Actor API뿐이고, platform 빌드의 앱은 public header만 쓴다(samples/text/text-localization-po-example.cpp:522). core도 Actor API를 public으로 올리고 있다(커밋 "Promote on-scene visibility APIs to Actor public API", "Promote actor ignored/screen-bounds queries to public API"). `Dali::String`/`StringView`는 Actor public API가 이미 쓴다(actor.h:1892, :1901). `Ui::View`는 `CustomActor`를 상속하고(view.h:84), dali-ui handle 클래스에는 같은 이름의 함수가 없다.
  - 방향: LTR/RTL을 지정하면 상속을 끄고 전파하고(actor-impl.cpp:2015-2026), 전파는 상속을 끈 actor에서 멈추며(actor-parent-impl.cpp:695-714), `LayoutDirection::INHERIT`로 되돌린다(actor-enumerations.h:105, actor-impl.cpp:2028-2039). View에 쓴 방향은 dali-ui가 layout을 무효화한다(view-data-impl.cpp:4538-4560). 텍스트 기본 모드는 `INHERIT`다(text-model.cpp:387).
  - 크기: bitfield 끝(`mIgnored` 뒤)에 bit 2개를 넣어도 `sizeof(Internal::Actor)`는 592B다(aarch64, `-DDALI_PROFILE_UBUNTU`, header 사본으로 측정).
- 설계 문서에서 찾은 문제(사용자 확인 대기, 설계 문서에는 반영하지 않음)
  1. `LOCALE` 모드 텍스트 컨트롤(7장 연동 뒤에는 모든 텍스트 컨트롤)이 자기 signal을 연결하면 6장 규칙 4에 따라 모든 `Add`가 붙인 subtree를 돈다. `UiConfig::SetTextLayoutDirectionMode(LOCALE)`(ui-config.h:930)을 쓰면 컨트롤이 생성될 때 모두 `LOCALE`이 된다(text-model.cpp:392-395). 1장과 8장의 "비용이 같다"와 맞지 않는다. 안: 명시 locale이 없고 마지막으로 알린 값이 모두 `""`이면 순회하지 않는다(개수 두 개). 컨트롤마다 표 항목과 연결이 하나씩 드는 것은 예외로 적는다.
  2. 규칙 5: 보내기 직전에 effective를 다시 구해 마지막으로 알린 값과 같으면 건너뛴다. 모은 actor는 `ActorPtr`로 잡아 둔다(선례: `ConnectToScene`, actor-impl.cpp:1737-1748).
  3. 규칙 7: 표를 훑으며 보내지 말고 먼저 모은 뒤 보낸다.
  4. 문서: 되돌리는 예(`SetLocale("")`과 `LAYOUT_DIRECTION` = `INHERIT`)를 넣고, 2장 signal 규칙을 "`SetLocale`, `Add`, 애플리케이션 locale 변경 때 비교한다"로 고친다.

**사용자 결정**
- resourceId, domain, locale을 받아 번역 문자열을 돌려주는 API와 locale의 방향을 알려 주는 API는 dali-adaptor public API로 따로 추가된다. 이 설계에서는 추가하지 않는다.

**설계 문서에서 빠진 것:** `UiLocalizationManager::GetLocalizedString/GetLocalizedPluralString(…, locale)`, `UiLocalizationManagerImpl`의 번역 캐시, `DevelLocalization`(`GetLocalizedString`, `GetLocalizedPluralString`, `CanonicalizeLocale`), `Localization::GetLocaleDirection`, 번역 경로 표(override, `dgettext`, app-core `get_text`, UI 스레드 모드), "`SetApplicationLocale` 뒤에는 번역도 DALi 애플리케이션 locale을 따른다", script 기준 방향 판정과 그에 따른 동작 변화(`ps_AF` 등의 root 방향과 IMF 입력 방향).
- `CanonicalizeLocale`은 번역과 방향 조회에만 쓰였다. script 기준 판정은 방향 API가 정할 일이다.

**들어간 것:** 1장 범위 밖에 "두 API는 dali-adaptor public API를 쓰고 이 설계에서 추가하지 않는다", 3장에 예제용 임시 이름(`GetTranslatedString`, `GetLocaleDirection`)과 "번역 API가 `""`을 애플리케이션 locale로 받는다"는 가정, 5.1·5.2 그림의 호출 대상을 "이 설계 밖" 참여자로, 3장 API 그림에 `Integration` → `Actor` 관계(그림 배치도 나아짐). 그림 네 장(api-classes, internal-structure, set-view-locale, app-locale-change)을 다시 그렸고, Confluence 사본 두 개를 다시 만들었다(이미지 5장, 서식을 뺀 글자 비교 일치).

**남은 확인:** 재검토 문제 네 가지의 반영 여부, 번역 API의 `""` 처리 가정, Confluence 페이지의 PNG 다시 올리기(이번에 바뀐 네 장).

### 12.32 재검토 수정 네 가지 반영 (사용자 결정, 2026-12-07)

12.31 재검토에서 찾은 네 가지를 설계 문서에 반영했다.
1. 순회 조건(6장 4번): signal이 있는 actor가 없거나, 명시 locale이 하나도 없고 마지막으로 알린 값이 모두 `""`이면 돌지 않는다. 표는 명시 locale의 수와 `""`이 아닌 마지막으로 알린 값의 수를 센다(4장 그림의 `ActorLocaleTable`에 추가). 자기 signal을 연결하는 텍스트 컨트롤의 표 항목·연결 비용은 1장과 8장에 예외로 적었고, 5.1과 5.5 문장도 맞췄다.
2. 보내기(6장 5번): 순회하며 `ActorPtr`로 모으고, 보내기 직전에 effective를 다시 구해 마지막으로 알린 값과 같으면 건너뛴다. 선례: `Actor::ConnectToScene`이 `ActorContainer`(`std::vector<ActorPtr>`)에 모은 뒤 알린다(actor-impl.cpp:1735-1751, actor-declarations.h:41).
3. 애플리케이션 locale 변경(6장 7번): 표를 다 훑어 `ActorPtr`로 모은 뒤 보내고, 보내기 직전에 effective가 아직 `""`인지만 확인한다. 5.2에 한 줄 더했다.
4. 문서: 5.1 예제에 되돌리는 코드(`SetLocale("")`, `LAYOUT_DIRECTION` = `LayoutDirection::INHERIT`, actor-enumerations.h:105)와 문장을 넣고, 2장 변경 signal 규칙을 "그 actor나 조상에 `SetLocale`, `Add`가 일어날 때 비교, 떼어 낼 때는 다음 `Add`에서 비교"로 고쳤다. 3장에 "`Actor::LocaleChangedSignal` 문서에 2장 규칙을 적는다"를 더했다.

- 그림은 internal-structure만 다시 그렸다. Confluence 사본 두 개를 다시 만들었다(그림 5장, 제목 13개, 서식을 뺀 글자 일치).
- 남은 확인: 번역 API의 `""` 처리 가정, Confluence 페이지의 PNG 다시 올리기(12.31에서 바뀐 네 장. internal-structure는 이번에 다시 바뀜).

### 12.33 번역 API의 `""` 처리 확인 (사용자 확인, 2026-12-07)

- dali-adaptor public 번역 API는 locale `""`을 애플리케이션 locale로 받는다. 설계 문서 3장의 가정 문장을 확정 문장으로 바꿨다(앱은 signal이 준 locale을 그대로 넘긴다). Confluence 사본 두 개를 다시 만들었다. 그림은 바뀌지 않았다.

### 12.34 전체 재검토 반영과 텍스트 제외 (사용자 결정, 2026-12-07)

**사용자 결정**
- 전체 재검토의 권고를 모두 반영한다.
- text, Label, InputField, InputEditor 코드 수정은 이 설계에서 모두 뺀다. 텍스트 관련 로직은 텍스트 담당자가 수정한다.

**텍스트 제외로 빠진 것:** `LayoutDirectionMode::LOCALE`을 컨트롤의 effective locale로 바꾸는 것(12.29)과 그 공개 문서 수정, LOCALE 모드 컨트롤의 signal 연결과 그 비용 예외(1장·8장), 5.5 전체, 3장 그림의 텍스트 컨트롤·`LayoutDirectionMode`·`FontClient`·`Segmentation`·`Shaping`·`Hyphenation`, 4장 그림의 `LabelImpl` 등과 `Text::Controller`, 7장의 텍스트 연동(shaping, font fallback, 줄바꿈, hyphenation, async text, markup `lang`). dali-adaptor `TextAbstraction`의 언어 함수도 텍스트 로직이라 뺐다. 접근성 locale은 텍스트가 아니므로 남겼다(7장 "접근성 연동"). dali-ui는 바뀌는 것이 없다.

**재검토 권고 반영(12개. `LabelImpl` 데이터 멤버 권고는 텍스트 제외로 해당 없음):** 5.1 예제의 연결 순서와 이름, 2장 signal 문구, 6장 2번 "명시 locale이 하나도 없으면", 6장 8번 `IsCoreRunning()` 검사 안에서 정리(actor-impl.cpp:1627-1639), 5.4 위젯 소멸 때 방향 복원, 8장 위젯 Context 언어 동작 변화, `Integration::Core::NotifyApplicationLocaleChanged` 멤버(core.h:242, `SceneCreated` :292), 2장 배치 방향 예외, dali-ui 기준 commit, 5.3 문구, 4장 상자 이름.

**독립 확인 에이전트 지적(10개. 텍스트 관련 3개는 해당 없음, 나머지 7개는 코드로 다시 확인하고 반영)**
1. `InsertAbove`/`InsertBelow`는 `Add`를 거치지 않는다(actor.h:1011/1029 → actor-impl.cpp:1676-1684 → `InsertChild` actor-parent-impl.cpp:498 → `AddChild` :515). `Add`도 `AddChild`를 부른다(:64-66). 순회는 `ActorParentImpl::AddChild`에서 하고, 문서의 "Add"를 "부모에 붙일 때(`Add`, `InsertAbove`, `InsertBelow`)"로 고쳤다.
2. binding은 `dgettext`로 프로세스 언어에 맞춰 번역한다(ui-localization-manager-impl.cpp:221, gettext-wrapper.h:58). `SetApplicationLocale`은 `UpdateLocale`(adaptor-impl.cpp:1564-1573) → `Locale::SetLocale`로 `LocaleState`만 채운다(locale-context.cpp:70-80). dali-adaptor에는 프로세스 locale을 쓰는 코드가 없다. 1장, 5.2, 8장 문구를 고쳤다.
3. `TextAbstraction::SetLocale`(font-client.h:719, font-client.cpp:386-390)도 `LocaleState`를 바꾸지만 `UpdateLocale`을 거치지 않는다. 2장에 적었다.
4. 위젯: 개수가 0이면 기본 window를 쓰고, 창 생성에 실패하면 기본 window를 함께 쓴다(widget-base-tizen-tcore.cpp:100-120). 5.4에 소멸 때 되돌리는 이유와 "함께 쓰는 인스턴스는 root layer locale과 방향을 쓰지 않는다"(권고안)를 적었다.
5. bitfield는 protected 구간이다(actor-impl.h:2562). 4장 그림 표시를 `#`으로 고쳤다.
6. 접근성: `GetAttributes`는 root layer 객체에만(bridge-accessible.cpp:1188-1190), `GetReadingMaterial`은 모든 객체에(:630) `dali.a11y.locale`을 넣는다. 넣는 범위는 그대로 두고 값만 effective locale로 바꾼다고 고쳤다.
7. binding 예외: `SetText`는 binding을 지우지 않고(label.h:1295), 접근성 이름과 설명은 지운다(view-data-impl.cpp:8763-8768, 8802-8807). 8장 한계 문구를 고쳤다.

- 그림 다섯 장을 모두 다시 그렸고, Confluence 사본 두 개를 다시 만들었다(그림 5장, 제목 12개, 서식을 뺀 글자 일치).
- 남은 확인: 창 생성 실패로 기본 window를 함께 쓰는 위젯 인스턴스의 처리(권고안으로 반영), Confluence 페이지의 PNG 다섯 장 다시 올리기.

### 12.35 애플리케이션 locale 변경 때 signal 제외 (사용자 결정, 2026-12-07)

- 사용자 결정: 애플리케이션 locale이 바뀌어도 `LocaleChangedSignal`을 보내지 않는다. effective가 `""`인 actor도 마찬가지이며, 이 경우는 고려하지 않는다.
- 근거: effective가 `""`가 아닌 actor는 애플리케이션 locale이 바뀌어도 effective 값이 바뀌지 않아 원래 signal 대상이 아니다. `""`인 actor만 특별 경로(비교 없이 보내기)로 받던 것을 없앤다.
- 설계 문서에서 빠진 것: `Integration::Core::NotifyApplicationLocaleChanged`(3장 그림과 코드), 6장 7번(표를 훑어 비교 없이 보내기)과 그 뒤 번호(8→7, 9→8), `ActorLocaleTable::NotifyApplicationLocaleChanged`, adaptor `UpdateLocale`의 `[변경]` 표시, 4장 표의 "애플리케이션 locale 변경을 core에 알림", 5.2 그림의 core 알림·앱 번역 단계. 2장 `""` 행의 `TextAbstraction::SetLocale` 알림 설명은 이제 차이가 없어 "이 값을 바꾸는 API" 목록으로 줄였다.
- 들어간 것: 2장 변경 signal 규칙에 "애플리케이션 locale이 바뀔 때는 오지 않습니다", 5.2에 "actor의 `LocaleChangedSignal`은 보내지 않습니다", 4장 그림에 adaptor → root layer 방향 관계. 그림 세 장(api-classes, internal-structure, app-locale-change)을 다시 그렸고 Confluence 사본 두 개를 다시 만들었다.

### 12.36 위젯 Context 언어 제외 (사용자 결정, 2026-12-07)

- 사용자 결정: WidgetContext(tcore)에 추가하던 Context 언어 처리를 설계에서 뺀다.
- 근거: tcore 위젯 인스턴스는 app-core Context(`tizen_cpp::WidgetContext`, widget-base-tizen-tcore.cpp:49)라 인스턴스별 `LocaleManager`를 갖지만(app_core_multi_context_base.cc:88-92), Context 언어는 만들 때 앱 기본 언어를 복사하고(:42-45) 앱 언어 변경을 따라가며(:99, :323-325), Context 언어를 따로 바꾸는 `SetLanguage` 호출자가 app-core(테스트 제외)와 dali-adaptor에 없다. dali-adaptor는 `LocaleManager`를 쓰지 않는다. 지금은 늘 애플리케이션 locale과 같아 효과가 없다. ecore 위젯은 C API `widget_base`(widget-base-tizen-ecore.cpp:37)만 쓰고 인스턴스별 언어를 꺼낼 방법이 없다(app-core C locale API는 앱 단위 함수뿐, app_core_base.h).
- 설계 문서에서 빠진 것: 4장 그림의 `WidgetContext (tcore)`와 `ApplyContextLanguage`, 4장 표의 "위젯 연동"과 app-core 행, 기준 코드의 app-core commit, 5.4의 위젯 문장(Context 언어 쓰기, 소멸 때 되돌리기, 기본 window 공유 규칙), 8장 "동작이 바뀌는 것"의 위젯 항목. 5.4 제목은 "윈도우와 root layer"로 바꿨다.
- internal-structure 그림을 다시 그렸고 Confluence 사본 두 개를 다시 만들었다.

### 12.37 그림의 접근 범위 표시 (사용자 요청, 2026-12-07)

- 4장 그림의 멤버 표시를 코드의 접근 범위와 맞췄다. `ActorParentImpl::AddChild`는 private이다(actor-parent-impl.h:307, :319). 그래서 `+`를 `-`로 고쳤다.
- 나머지는 코드와 같다. public은 `ActorParentImpl::InheritLayoutDirectionRecursively`(:283), `Adaptor::UpdateLocale`(adaptor-impl.h:327), `SetRootLayoutDirection`(:459), `BridgeAccessible::GetAttributes`/`GetReadingMaterial`(bridge-accessible.h:174/218)이다. protected는 Actor bitfield(actor-impl.h:2562)다.
- 새로 넣는 `CollectLocaleChanges`는 `Internal::Actor::SetLocale`이 부른다. `ActorParentImpl`에는 friend 선언이 없으므로 public으로 둔다.
- 4장 범례에 "`+` public, `#` protected, `-` private"를 넣었다. internal-structure 그림을 다시 그렸고, Confluence 사본 두 개를 다시 만들었다.

### 12.38 최종 검토 반영과 접근성 질의응답 (2026-12-07)

**최종 검토 반영(사용자 결정)**
- 8장 "지원하지 않는 것"에서 "앱이 DALi API로 위젯 인스턴스 언어를 바꾸는 것"을 지웠다. 위젯 내용을 뺀 뒤 남은 문장이고, 이제 앱은 위젯의 최상위 view나 root layer에 `SetLocale`을 쓸 수 있다.
- 6장 5번의 "`Add`"를 "붙이기"로 고쳤다.
- 8장 "기능을 쓰지 않는 앱"을 "부모에 붙일 때는 표의 개수만 확인"으로 줄였다.
- 5.3 그림의 참여자를 "Actor · Internal::Actor"로 고쳤다.
- 4장 그림에 `ActorParentImpl ..> ActorLocaleTable`(마지막으로 알린 값 읽기, 붙일 때 보내기) 관계를 넣었다.
- 3장 범례에 "`+`는 public"을 넣었다.
- 그림 두 장(internal-structure, move-detach-reattach)을 다시 그렸고, Confluence 사본 두 개를 다시 만들었다.
- 이번 검토에서 문서의 코드 사실을 다시 확인했다(기준 commit, 붙이기 경로, 접근 범위, `IsCoreRunning`, 접근성 locale 위치, binding의 `dgettext`, `SetText`/접근성 이름의 binding 처리, Actor 592B).

**질의응답: 접근성 연동이 읽는 내용도 바꾸는가**
- 바뀌는 것은 언어 태그 `dali.a11y.locale`의 값뿐이다. 이 값은 화면 낭독기가 물어볼 때마다 만들어진다(`AddLocaleAttribute`, bridge-accessible.cpp:58-67; `GetReadingMaterial` :603, :630). 그래서 연동 뒤에는 `SetLocale` 다음 질의부터 effective locale이 자동으로 들어간다.
- 읽는 글(이름, 설명)은 질의 때 그 객체가 가진 값이다(`GetReadingMaterial`의 name·description). 자동으로 번역되지 않으므로, 앱이 `LocaleChangedSignal` 콜백에서 `SetText`나 `SetAccessibilityName`/`SetAccessibilityDescription`으로 직접 설정한다.
- dali-ui `ViewAccessible`은 이름(view-accessible.cpp:267), 설명(:301), 역할 이름(:331-334), 동작 이름(:659)을 `GetLocaleText` → `dgettext("dali-ui", …)`(:84-93, `DGETTEXT_ENABLED`일 때)로 번역한다. 이 번역은 프로세스 언어를 따른다. 그래서 명시 locale subtree 안에서도 역할 이름과 동작 이름은 애플리케이션 언어로 남는다. 이 설계는 dali-ui를 바꾸지 않으므로 한계다.
- 화면 낭독기가 이 태그로 TTS 음성을 고르는지는 DALi 밖(화면 낭독기)의 동작이라 확인하지 못했다.

### 12.39 애플리케이션 locale 변경 때 `""` actor에 signal 복원(B), root layer에 시스템 locale 쓰기 검토 (2026-12-07)

**사용자 결정: B 적용 (12.35를 되돌림)**
- 애플리케이션 locale이 바뀌면 signal을 등록한 actor 중 effective가 `""`인 것에 비교 없이 보낸다. 자신이나 조상에 명시 locale이 있는 actor에는 보내지 않는다.
- 근거
  - 앱이 public API로 받을 수 있는 시스템 언어 변경 이벤트가 없다. `InputMethodContext::LanguageChangedSignal`은 입력기 언어이고, `Application::LanguageChangedSignal`은 devel, `Adaptor::LocaleChangedSignal`은 integration이다.
  - `""` actor를 앱이 직접 번역하면 시스템 변경을 알 방법이 없다.
  - B에서는 처리기 하나로 모든 경우를 처리한다.
- 설계 문서 변경
  - 1장 목표와 2장 규칙(`""` actor에 비교 없이, 명시 locale actor에는 안 감, `TextAbstraction::SetLocale`은 알림 없음)
  - 3장 `Integration::Core::NotifyApplicationLocaleChanged`(adaptor가 `mCore`로 부름, adaptor-impl.h:775)
  - 4장 `UpdateLocale [변경]`과 표 관계
  - 5.2 그림과 설명(binding 갱신 뒤에 보냄)
  - 6장 7번 복원(표의 signal 항목만 훑고, 먼저 모으고, 보내기 직전 `""` 확인). 뒤 번호는 8, 9번
  - 8장 비용
- 그림 세 장(api-classes, internal-structure, app-locale-change)을 다시 그렸고 Confluence 사본 두 개를 다시 만들었다.

**질의응답: 시스템 locale이 바뀔 때 adaptor가 root layer에 `SetLocale(시스템 locale)`을 부르는 방안(R)**
- 동작: root layer가 명시 locale을 갖게 된다. 그래서 윈도우 안 actor의 effective는 시스템 locale 문자열이 되고, 시스템 변경은 보통의 `SetLocale` 순회로 알려진다.
  - 쓰는 곳은 지금 root 방향을 쓰는 두 곳(adaptor-impl.cpp:702 윈도우 추가, :1634 `SetRootLayoutDirection`)이다.
- 장점
  - core integration API가 필요 없다.
  - 경로가 하나(`SetLocale` 순회)뿐이다.
  - 윈도우 안 actor는 effective와 signal 값이 실제 locale 문자열이다.
- 단점
  1. 붙이기 순회를 건너뛰는 조건(명시 locale이 없고 알린 값이 모두 `""`, 6장 4번)이 성립하지 않는다. root layer가 늘 명시 locale을 갖기 때문이다. 그래서 signal을 등록한 앱은 `SetLocale`을 쓰지 않아도 모든 붙이기에서 순회한다.
  2. 시스템 변경 때마다 윈도우별로 트리 전체를 돈다. B는 표의 signal 항목만 훑는다. 지금 root 방향 쓰기도 트리 전체를 돈다(`InheritLayoutDirectionRecursively`는 값이 같아도 자식으로 내려간다, actor-parent-impl.cpp:697-711). 그래서 같은 크기의 순회가 하나 더 생긴다.
  3. 윈도우 밖에서 만들어 signal을 연결한 actor는 처음 값이 `""`다. 그래서 처음 윈도우에 붙일 때마다 언어가 바뀌지 않았는데도 signal이 온다.
  4. root layer의 locale 주인이 겹친다. 5.4는 앱이 root layer에 locale을 지정할 수 있고 adaptor는 locale이 있는 root layer의 방향을 쓰지 않는다고 정했다. R에서는 모든 root layer가 locale을 가지므로 이 규칙이 무너진다. 앱의 root layer locale을 금지하거나, adaptor가 자기가 쓴 값을 기억해 구분해야 한다.
  5. `""`의 뜻이 사실상 "윈도우 밖"으로 바뀐다. 또 devel `TextAbstraction::SetLocale`로 `LocaleState`만 바뀌면 root layer locale이 낡은 값으로 남는다.
- 판단: B 유지(R 채택 안 함). R의 장점(integration API 0개)보다 비용·동작·주인 문제가 크다.

### 12.40 명시 locale이 없으면 애플리케이션 locale(S안) 적용 (사용자 결정, 2026-12-07)

**사용자 결정**
- effective locale은 처음 만나는 명시 locale이고, 없으면 애플리케이션 locale이다. root layer와 윈도우 밖 actor도 같다.
- 애플리케이션 locale 값은 adaptor가 core에 넘겨 준다. 시작할 때(`Adaptor::Start`에서 `LocaleState`를 채운 직후, adaptor-impl.cpp:342/351)와 `UpdateLocale` 끝에서 넘긴다. core는 저장만 하고 해석하지 않는다.
  - core는 `Adaptor::Initialize`에서 만들어진다(:177/220).
  - core에 adaptor·app-core 의존은 생기지 않는다. core에는 그런 include가 0개이고, adaptor가 DPI·크기를 core `Integration::Scene`에 넣는 방식(scene-holder-impl.cpp:231/764)과 같다.
- 공개 상수 `Actor::INHERIT_LOCALE`(값 `""`)로 지정을 지운다. 뜻은 "부모를 따름"이다(`LayoutDirection::INHERIT`와 같은 방식, actor.h:2245). `SetLocale("")`도 같다.
- actor가 애플리케이션 locale을 따르는지 알려 주는 함수는 두지 않는다.
- signal은 effective가 실제 값에서 다른 실제 값으로 바뀔 때만 보낸다. 시작할 때 처음 값을 받는 것(`""` → 실제 값)은 알리지 않는다.
- root layer에 `SetLocale`을 거는 방식(R)은 쓰지 않는다. 순회 건너뛰기, root layer 주인, 경로 중복 문제가 생기기 때문이다.

**설계 문서 변경**
- 1장: 목표와 범위 밖(구분 함수 없음)
- 2장: 명시 locale, effective, 애플리케이션 locale 행, 변경 signal
- 3장: `INHERIT_LOCALE`, `NotifyApplicationLocaleChanged(StringView locale)`, 번역 API 가정. 가정은 "애플리케이션 locale과 같은 값을 받으면 지금처럼 gettext"로 바뀌었다.
- 4장: `ActorLocaleTable`의 애플리케이션 locale과 개수, adaptor `Start`/`UpdateLocale [변경]`
- 5.1: 되돌리기 예제
- 5.2, 5.3: 그림과 설명
- 6장: 1·2·4·5·7번
- 7장, 8장
- 그림 네 장을 다시 그렸고 Confluence 사본 두 개를 다시 만들었다.

**남은 확인:** 번역 API의 "애플리케이션 locale과 같은 값" 처리 가정, `INHERIT_LOCALE`의 정확한 형식(core 공개 API 심사), Confluence PNG 다시 올리기(api-classes, internal-structure, app-locale-change, move-detach-reattach).

### 12.41 S안 최종 검토 반영 (사용자 결정, 2026-12-07)

1. 6장 5번의 "마지막으로 알린 값이 `""`이면 보내지 않는다"를 6장 7번으로 옮기고 범위를 좁혔다. 이제 "core의 애플리케이션 locale이 처음 정해질 때(`""` → 값)는 보내지 않고 마지막으로 알린 값만 고친다"이다.
   - 이유: 애플리케이션 locale이 `""`인 환경(adaptor 없이 core만 쓰는 테스트, `LocaleState`가 빈 경우)에서는 5번 문장 때문에 `SetLocale`·붙이기의 `""` → 실제 값 알림까지 막힌다.
2. "locale이 있는/없는 root layer"(2장, 5.2 그림, 5.4)를 "명시 locale이 있는/없는 root layer"로 고쳤다. 4장 그림의 관계 이름도 "skipped when it has an explicit locale"로 고쳤다. S안에서는 모든 actor가 effective locale을 갖기 때문이다.
3. 3장 "늘 실제 locale"을 "시작한 뒤에는 늘 실제 locale"로 고쳤다. adaptor가 처음 값을 넘기기 전에는 `""`이다(6장 2번).
4. 6장 1번을 "actor별로는 명시 locale만 저장"으로 고쳤다.

- 그림 두 장(internal-structure, app-locale-change)을 다시 그렸고, Confluence 사본 두 개를 다시 만들었다.
- 검토 때 코드 사실을 다시 확인했다: `Initialize`(:177/220)·`Start`(:342/351, public :186), `UpdateLocale` 순서, 붙이기 경로, `IsCoreRunning`, 접근성 locale 위치, binding의 `dgettext`, Actor 592B.

### 12.42 문구 두 곳 (사용자 결정, 2026-12-07)

- 5.2 첫 문장을 "signal을 등록한 actor 중 자신과 조상 모두에 명시 locale이 없는 것"으로 고쳤다. 다음 문장(명시 locale이 있는 조상)과 맞추기 위해서다.
- 3장 `INHERIT_LOCALE` 설명에 한 문장을 더했다. "지금 애플리케이션 locale과 같은 값을 넣으면 명시 locale이 되어 이후 변경을 따라가지 않는다. 계속 따르게 하려면 `INHERIT_LOCALE`을 쓴다." 이 내용은 공개 API 문서에 들어간다.
- 그림 변화는 없다. Confluence 사본 두 개를 다시 만들었다.

### 12.43 6장 7번: 개수 다시 세기 (사용자 결정, 2026-12-08)

- 6장 7번 끝에 한 문장을 더했다. "4번의 "애플리케이션 locale과 다른 마지막으로 알린 값의 수"는 애플리케이션 locale을 기준으로 세므로, 값이 바뀌면(처음 정해질 때 포함) 훑으면서 새 값을 기준으로 다시 셉니다."
- 이유: 이 수는 4번에서 붙일 때 순회를 건너뛸지 정한다. 기준인 애플리케이션 locale이 바뀌면 모든 항목의 비교 결과가 바뀌는데, 7번에는 다시 센다는 말이 없었다. 7번은 이미 signal 항목을 모두 훑으므로 비용은 늘지 않는다.
- 다시 세지 않고 마지막으로 알린 값이 바뀔 때만 개수를 고치면 signal을 놓칠 수 있다.
  1. 애플리케이션 locale은 `"ko_KR"`이다. 명시 `"ar_EG"` 부모 P 아래 actor A(마지막으로 알린 값 `"ar_EG"`)와 명시 locale이 없는 actor B(`"ko_KR"`)가 signal을 가진다. 개수는 1(A)이다.
  2. 애플리케이션 locale이 `"fr_FR"`로 바뀌면 B만 받는다. B의 값을 고칠 때 옛 값 `"ko_KR"`이 새 애플리케이션 locale과 달라 1을 빼므로 개수는 0이 된다. 실제로는 A가 남아 1이다.
  3. P가 소멸하면 명시 locale이 0개가 되고, A는 signal 없이 떨어진다(6장 6번). 앱이 A를 다시 붙이면 4번 조건으로 순회를 건너뛰므로, A는 effective가 `"fr_FR"`로 바뀌었는데도 signal을 받지 못한다.
- 처음 값(`""` → 값)에도 같은 문제가 있어 "(처음 정해질 때 포함)"을 넣었다.
- 그림 변화는 없다. Confluence 사본 두 개를 다시 만들었다. 바뀐 줄은 이 문장 하나이고 그림 참조는 5개 그대로다.

### 12.44 이름을 Language로, 값 형식을 app-core `LocaleManager::SetLanguage`로 (사용자 결정, 2026-12-08)

**사용자 결정**
- 새 API 이름의 Locale을 Language로 바꾼다.
- 값은 app-core `LocaleManager::SetLanguage`가 받는 형식으로 받는다.
- 필요하면 dali-adaptor `fc1bbfc52` "Add LocaleContext APIs"가 추가한 API를 쓴다.

**근거로 확인한 사실**
- app-core `LocaleManager::SetLanguage(language)`(app_core_locale_manager.hh:60-64): "Pass an installed locale, for example "ko_KR.UTF-8". Without a codeset, try the name with ".UTF-8" first, then the name as supplied. No region is inferred."
  - 후보 규칙 `MakeCandidates`(app_core_text_lookup_private.cc): `.`이 있으면 그대로, 없으면 `이름.UTF-8`, 그다음 이름. `newlocale(LC_MESSAGES_MASK, …)`가 성공해야 하고, 빈 값은 `-EINVAL`이다.
  - `GetText(msgid, language, text)`도 같은 이름 규칙이다(hh:87-92). app-core가 돌려주는 값은 `"en_US.UTF-8"` 형식이다(단위 테스트 `FollowsSystemLanguageByDefault`).
- `Integration::LocaleContext`(fc1bbfc52, integration-api)
  - `GetLocaleName()`은 첫 `.`까지, `GetLanguageCode()`는 첫 `_`까지 돌려준다.
  - `GetDirection(locale)`은 Tizen locale 이름과 BCP 47 prefix를 받고, 인코딩과 modifier는 무시하며, root layer·IME와 같은 판단을 쓴다.
  - 구현은 내부 `Locale::GetLocaleName()`/`Locale::GetDirection()`을 부른다(locale-context.cpp). root layer 방향도 `Locale::GetDirection()`을 쓴다(adaptor-impl.cpp:1628-1636). 접근성 속성 `dali.a11y.locale` 값도 `Locale::GetLocaleName()`이다(bridge-accessible.cpp:58-68).
  - fc1bbfc52는 dali-adaptor HEAD `773bef06b`의 조상이다. HEAD에서도 `Start`의 `EnsureLocale`(:351), `UpdateLocale`의 순서(:1583-1584), `TextAbstraction::SetLocale`이 `UpdateLocale`을 거치지 않는 것은 그대로다.
- 앱이 쓰는 public API의 이름: dali-ui `View::AddAccessibilityNameLanguageSpan(start, length, StringView locale)`(view.h:2517), IMF `SetInputPanelLanguageLocale(locale)`. `SetApplicationLocale`은 devel(application-devel.h:131), `Adaptor::LocaleChangedSignal`은 integration(adaptor.h:593)이다.

**설계 문서 변경**
- 이름: `SetLanguage`, `GetLanguage`, `GetEffectiveLanguage`, `LanguageChangedSignal`(`LanguageChangedSignalType`), `INHERIT_LANGUAGE`, `Integration::Core::NotifyApplicationLanguageChanged`, 내부 `ActorLanguageTable`, `mHasExplicitLanguage`, `mHasLanguageSignal`, `CollectLanguageChanges`. 기존 코드 이름(`UpdateLocale`, `LocaleState`, `SetApplicationLocale`, `Adaptor::LocaleChangedSignal`, `dali.a11y.locale`)은 그대로 둔다.
- 2장: "language 값"(app-core 형식)과 "비교"(문자열 그대로, 앱은 인코딩 없이 넘김) 행을 더했다. 애플리케이션 language는 `LocaleContext::GetLocaleName()` 값이다(인코딩과 그 뒤 `@modifier` 없음).
- 3장: API 그림에 `Integration::LocaleContext`(기존, 주황)를 넣었다. 방향은 임시 이름 `GetLocaleDirection` 대신 `LocaleContext::GetDirection()`을 쓴다. 번역 API는 app-core `GetText(msgid, language, text)`와 같은 이름 규칙으로 해석한다고 가정한다. 이름의 근거 문장을 고쳤다.
- 5.1에 참여자 `LocaleContext`를 넣었고, 예제는 `Integration::LocaleContext::GetDirection("ar_EG")`이다. 5.2는 `UpdateLocale("fr_FR.UTF-8")` → `NotifyApplicationLanguageChanged("fr_FR")`이다.
- 6장 7번은 넘기는 값을 `LocaleContext::GetLocaleName()`으로 적었다. 7장은 지금 값이 `LocaleState`의 locale 이름이라고 적었다.
- 기준 commit: dali-adaptor를 `Merge "Remove redundant null checks after operator new in NativeImage::New" into devel/master`로 올렸고, app-core `feat(app-core): add LocaleManager for app and context language`를 더했다.
- 그림 5장을 모두 다시 그렸고, Confluence 사본 두 개를 다시 만들었다(그림 5개).

**남은 확인**
- `LocaleContext::GetDirection()`은 integration API다. 샘플은 integration-api 헤더를 "Apps can only use public headers in platform builds" 주석과 함께 막아 두었다(text-localization-po-example.cpp:31-32). 앱 예제에서 그대로 쓸 수 있는지, public으로 노출할지 확인해야 한다.
- app-core `LocaleManager::GetLanguage()`는 effective(명시 또는 base)를 돌려주고 `IsExplicit()`을 따로 둔다. 이 설계의 `GetLanguage()`는 명시 값이고 effective는 `GetEffectiveLanguage()`다(`GetLayoutDirection`/`GetEffectiveLayoutDirection`과 같은 모양). 같은 이름이 다른 뜻을 가진다.
- 애플리케이션 language에서는 `@modifier`가 빠진다(예: `sr_RS.UTF-8@latin` → `sr_RS`). 기존 `LocaleState` 동작이다.
- Confluence에 PNG 5개를 다시 올려야 한다.

### 12.45 전체 검토 반영과 방향 API 결정 (사용자 결정, 2026-12-08)

**사용자 결정:** 앱은 integration API `Integration::LocaleContext::GetDirection()`을 그대로 쓴다. 12.44 "남은 확인"의 첫 항목을 이것으로 닫는다.

**검토에서 다시 확인한 사실**
- dali-core: 기준 commit(`17ddbd757`)과 HEAD(`9492eaff5`) 사이에 문서가 인용한 파일은 바뀌지 않았다.
  - 그림의 접근 범위가 코드와 같다. `mInheritLayoutDirection`은 protected, `AddChild`는 private, `InheritLayoutDirectionRecursively`는 public이다.
  - `~Actor`는 `UnparentChildren()` 뒤 `IsCoreRunning()` 검사 안에서 정리한다. `ConnectToScene`은 `ActorContainer`에 모은 뒤 알린다.
- dali-adaptor: `Start`(:186), `UpdateLocale`, `SetRootLayoutDirection`은 public이다.
  - root 방향을 쓰는 곳은 `SetupSystemInformation`(:433, 시작할 때), `AddWindow`(:702, 새 root layer), `UpdateLocale`(:1583)이다.
  - 접근성 속성은 `GetAttributes`에서는 root layer에만(bridge-accessible.cpp:1187-1190), `GetReadingMaterial`에서는 모든 객체에(:630) 넣는다.
- dali-ui: `View : public CustomActor`(view.h:84). 설계 문서에는 결정 이력이나 약칭이 없다.

**반영한 문구**
- 3장: `GetLanguage()`는 명시 값, `GetEffectiveLanguage()`는 실제로 쓰는 값이고 `GetLayoutDirection()`/`GetEffectiveLayoutDirection()`과 같은 관계다. app-core `LocaleManager::GetLanguage()`는 실제로 쓰는 값을 돌려주고 `IsExplicit()`을 따로 두므로 뜻이 다르다는 줄을 더했다.
- 5.4: adaptor는 시작할 때와 애플리케이션 language가 바뀔 때 root layer 방향을 쓴다(건너뛰기 규칙은 `SetRootLayoutDirection` 안에 있음).
- 2장 language 값: 예를 `"ko_KR"`, `"ko_KR.UTF-8"`로 들고, 하이픈 형식(`"ar-EG"`)은 이 형식이 아니라고 적었다.
- 3장 범례는 "기존 클래스나 namespace", 5장 범례는 "신규"와 "기존"·"기존 클래스"로 맞췄다.
- 방향 지정은 public `Actor::SetLayoutDirection()`으로 적었다(2장, 5.1 그림·예제·설명).
- 그림을 다시 렌더링했고(바뀐 것은 5.1), Confluence 사본 두 개를 다시 만들었다(그림 5개).

**남은 확인**
- 번역 API에 대한 두 가정(app-core 이름 규칙으로 해석, 애플리케이션 language와 같은 값이면 지금처럼 gettext). `SetApplicationLocale` 뒤 프로세스 언어가 애플리케이션 language와 다르면, 애플리케이션 language를 따르는 actor는 프로세스 언어로 번역된다.
- 애플리케이션 language에서는 `@modifier`가 빠진다(기존 `LocaleState` 동작).
- Confluence에 PNG 5개를 다시 올려야 한다.

### 12.46 4장에 `AddWindow` 반영 (사용자 결정, 2026-12-08)

- 구현에서 `Adaptor::AddWindow`도 명시 language가 있는 root layer의 방향을 쓰지 않게 했다. 5.4의 "명시 language가 있는 root layer는 건드리지 않는다"를 모든 경로에서 지키기 위해서다. `AddWindow`는 새 root layer에 `mRootLayoutDirection`을 직접 쓴다(dali-adaptor `773bef06b` 기준 adaptor-impl.cpp:702).
- 4장 그림의 `Internal::Adaptor::Adaptor`에 `+[변경] AddWindow(childWindow) bool`(public, adaptor-impl.h:251)을 더했다.
- 5.4 문장을 "시작할 때, 윈도우를 추가할 때(`AddWindow`), 애플리케이션 language가 바뀔 때 명시 language가 없는 root layer에 애플리케이션 locale의 방향을 쓴다"로 고쳤다.
- 4장 그림을 다시 렌더링했고, Confluence 사본 두 개를 다시 만들었다(그림 5개).
- 구현 커밋(빌드·실행 안 함, push 안 함): dali-core `eb516792a` "Add language to Actor", dali-adaptor `29fe6e9ad` "Pass the application language to Core"와 `116f5637d` "Use the actor language for the accessibility locale". 브랜치는 `AddActorLanguage`, 기록은 `~/ai/locale-impl/`.

### 12.47 커밋 검증과 수정 (사용자 결정, 2026-12-08)

- 독립 검증 두 건(`~/ai/locale-impl/verify-core.md`, `verify-tests-adaptor.md`)에서 컴파일 오류, ABI 깨짐, Actor 크기 증가, 기능을 쓰지 않는 앱의 회귀는 나오지 않았다. 사용자는 아래 1~5를 모두 고치게 했고, 1은 별도 커밋, 나머지는 기존 커밋에 합쳤다.
  1. `ConstString`: 4,096바이트 page를 넘는 문자열이 page 밖에 쓰고 길이가 16비트로 잘리는 기존 결함이다. `Handle::RegisterProperty` 이름도 같은 경로를 탄다(object-impl.cpp:726-732). 수정은 전용 block 할당, 32비트 길이, 32비트 크기 계산이 넘칠 만큼 긴 문자열을 막는 assert다. dali-core 커밋 "Fix ConstString for strings longer than an arena page"로 C1 앞에 두었다.
  2. 접근성 값: 가장 가까운 명시 language를 쓰고, 없으면 `Locale::GetLocaleName()`이다. 그래서 `TextAbstraction::SetLocale`도 지금처럼 반영된다. A2에 합쳤고 메시지도 고쳤다.
  3. root layer의 language를 지울 때는 방향이 `INHERIT`로 돌아오지 않는다(부모가 없음). 앱이 방향을 되돌린다는 내용을 `SetLanguage()` 문서와 설계 5.4에 적었다.
  4. `LanguageChangedSignal()` 문서를 고쳤다. 한 알림의 처리기들은 같은 값을 받는다. 마지막으로 알린 값이 다르게 남은 명시 language actor는 따라잡는다. Core 없이 받는 signal은 이벤트 스레드에서만 안전하다. 애플리케이션 language 변경 때 알리는 순서는 정해져 있지 않다. 설계 2장 변경 signal 규칙(비교 조건, N4), 5.1, 6장 5번과 7번, 7장도 같은 내용으로 맞췄다.
  5. 테스트 `InitialValueP`와 `CallbackDestroyP`를, 잘못된 동작에서 실패하도록 보강했다.
- 재검토(`review-fix-round-2.md`)는 PASS였다.
- 최종 커밋(빌드·실행 안 함, push 안 함): dali-core `ae17bb42a` → `ee54b7be3`, dali-adaptor `29fe6e9ad` → `ff45212c5`. Change-Id는 그대로다.
- PR 설명: `~/ai/pr-const-string-long-strings.md`, `pr-actor-language-core.md`, `pr-actor-language-adaptor.md`.

### 12.48 저장소마다 커밋 하나로 합침 (사용자 결정, 2026-12-09)

- dali-core `0e9b0d69c` "Add language to Actor": ConstString 수정을 포함한다. Change-Id는 이전 "Add language to Actor"의 것을 그대로 썼다.
- dali-adaptor `c481d3d7f` "Support actor language in the adaptor": 이전 두 커밋을 합쳤다. Change-Id는 이전 "Pass the application language to Core"의 것을 그대로 썼다.
- 두 커밋의 tree는 합치기 전과 같다. 그래서 2026-12-09의 빌드와 UTC 결과가 그대로 유효하다: dali-core Debug 빌드와 dali-adaptor 빌드 경고 0, `dali` 4,115개와 `dali-internal` 302개 모두 통과.
- PR 설명은 `~/ai/pr-actor-language-core.md`와 `pr-actor-language-adaptor.md` 두 개다. ConstString PR 파일은 지웠다.

### 12.49 ConstString 수정을 별도 브랜치로 분리 (사용자 결정, 2026-12-09)

- 사용자 지적: ConstString 수정은 원래 있던 결함의 수정이라 "Add language to Actor"의 범위 밖이다. 별도 브랜치로 나눴다.
- dali-core `4691054d4` "Fix ConstString for strings longer than an arena page": 브랜치 `FixConstStringLongStrings`, worktree `/home/jae/dali/dali-core-conststring`, base `9492eaff5`(devel/master). 파일 2개(const-string.cpp, utc-Dali-Internal-ConstString.cpp), +96/−8. 새 Change-Id다.
- dali-core `bfb0a7eba` "Add language to Actor": `0e9b0d69c`에서 ConstString 파일 2개와 메시지의 ConstString 문장을 뺐다. 파일 19개, +2,483/−1. Change-Id는 그대로다.
- 두 커밋은 같은 base 위에 있고 파일이 겹치지 않는다. 그래서 어느 쪽을 먼저 머지해도 충돌하지 않는다.
- 두 커밋을 합친 tree(`git merge-tree --write-tree --merge-base 9492eaff5 bfb0a7eba 4691054d4`)는 빌드와 UTC를 마친 `0e9b0d69c`의 tree `1d0fe3ff8`와 같다. 그래서 두 커밋을 함께 쓴 결과에는 12.48의 결과가 그대로 유효하다. 각 브랜치만 따로 빌드하거나 UTC를 돌리지는 않았다.
- 남는 위험: ConstString 수정이 머지되기 전에는 4,096바이트 page에 들어가지 않을 만큼 긴 language 값(약 4,094바이트 이상)이 기존 결함에 닿는다. `Handle::RegisterProperty` 이름도 지금 같은 결함에 닿는다(object-impl.cpp:732). PR 설명에 ConstString 수정을 먼저 머지하기를 권한다고 적었다.
- dali-adaptor `c481d3d7f`는 바뀌지 않았다.
- PR 설명: `~/ai/pr-const-string-long-strings.md`를 다시 만들었고, `pr-actor-language-core.md`에서 ConstString 내용을 뺐다.

### 12.50 `SetLanguage()`가 effective language가 그대로여도 비교 (사용자 결정 (가), 2026-12-09)

- 결함: 떼어 낸 subtree 안의 actor에 지금 effective language와 같은 값으로 `SetLanguage()`를 부르면 순회하지 않았다. 그 뒤 조상을 붙이면 명시 language가 생긴 그 actor 아래를 건너뛰었다. 그래서 떼기 전에 알린 값이 남은 actor가 다음 애플리케이션 language 변경까지 비교되지 않았다.
- 수정: `Actor::SetLanguage`에서 `newLanguage != oldLanguage` 조건을 빼고 `IsTraversalRequired()`만 남겼다. effective language는 gate 안에서 한 번 구한다. `SetLanguage`와 `~Actor`의 주석도 고쳤다.
- 불변식: 호출과 호출 사이에는, 자신이나 조상에 명시 language가 있는 actor의 마지막으로 알린 값이 지금 effective language와 같다. 그래서 붙일 때 명시 language가 있는 자손 아래를 건너뛰어도 놓치지 않는다. 근거: Architect 계획(`~/ai/locale-impl/plan-setlanguage-compare.md` 2장), Reviewer probe(고정 조합 72개, 무작위 연산 약 2,700만 개, 위반 0).
- 공개 문서: `LanguageChangedSignal()` 단락(`actor.h`, 11줄 유지)을 새 규칙으로 고쳤다. Reviewer N1에 따라 예외 하나를 넣었다: 처리기에서 애플리케이션 language를 바꾸면, 진행 중인 호출이 아직 알리지 않은 actor에는 그때 알린다. 설계 문서 2장 표, 5.2, 5.3, 6장 4번과 6번, 그림 `set-view-locale`, Confluence 사본 두 개를 맞췄다.
- 테스트: `UtcDaliActorLanguageChangedSignalEffectiveUnchangedAfterRemoveP`를 더했다(35개). 고치기 전 라이브러리에서는 실패하고(`checking 0 == 1`), 고친 뒤에는 통과한다.
- 빌드와 UTC(개인 prefix): core 빌드와 테스트 빌드 모두 경고 0이다. language 40/40, `dali` 4,116/4,116, `dali-internal` 300/300이 통과했다. 이번에는 ConstString 수정 없이 feature 브랜치만 빌드했다. 문서 문구를 고친 뒤에도 `actor.h` 전처리 결과가 같으므로 결과가 그대로 유효하다.
- 커밋: dali-core `bfb0a7eba` → `64af7bb04` "Add language to Actor"(Change-Id 그대로). ConstString 브랜치 `4691054d4`와 dali-adaptor `c481d3d7f`는 바뀌지 않았다. PR 설명은 `~/ai/pr-actor-language-core.md` 14행과 16행을 고쳤다.
- 반영하지 않은 것: N2(테스트 추가 제안, probe가 이미 확인), N3(첫 애플리케이션 language는 알리지 않는다는 기존 동작).
- 범위 밖 관찰(O1): Reviewer의 무작위 probe에서, language 호출이 없어도 `ChildAdded`, `ChildRemoved`, scene 콜백 안에서 구조를 바꾸면 core가 죽었다(계층 순환으로 `InheritLayoutDirectionRecursively` 무한 반복, `CalculateActorOnSceneVisible`의 null `mScene`). 이번 변경과는 무관하다.
- Confluence에 `set-view-locale.png`를 다시 올려야 한다.

### 12.51 작업 브랜치를 main checkout의 현재 브랜치로 (사용자 결정, 2026-12-09)

- worktree 세 개(`dali-core-language`, `dali-core-conststring`, `dali-adaptor-language`)를 지웠다. 모두 커밋하지 않은 변경이 없었고, 지워진 것은 빌드 산출물뿐이다.
- `/home/jae/dali/dali-core`와 `/home/jae/dali/dali-adaptor`의 현재 브랜치를 `AddActorLanguage`(각각 `64af7bb04`, `c481d3d7f`)로 바꿨다. `FixConstStringLongStrings`(`4691054d4`)는 dali-core의 로컬 브랜치로 남는다.
- main checkout에 있던 사용자의 커밋하지 않은 변경은 그대로 남았다: dali-core `build/scripts/dali_env`, dali-adaptor `configuration-manager.h`와 `web-engine-back-forward-list.h`. 작업 브랜치 커밋은 이 파일들을 건드리지 않는다.
