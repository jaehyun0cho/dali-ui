# View 서브트리 단위 Locale 설계

dali-core, dali-adaptor, dali-ui에 view(actor) 단위 locale을 추가하는 설계입니다.

**기준 코드(commit title)**
- dali-core: `Make Dali::Random::Range thread safe`
- dali-adaptor: `Merge "Fix additional AstraHub issues" into devel/master`
- dali-ui: `Make VisualRenderer's EXTRA_SIZE changed by UiScale not relative with fitting mode`
- app-core: `feat(app-core): add LocaleManager for app and context language`

## 1. 목표와 범위

**목표**
- view에 locale을 지정하면 그 subtree의 번역 문자열, 배치 방향(LTR/RTL), 텍스트 처리, 접근성 locale이 그 locale을 따릅니다.
- locale이 바뀌면 영향을 받는 subtree만 갱신합니다.
- locale을 지정하지 않는 앱은 동작과 비용이 지금과 같고, Actor 크기도 늘지 않습니다. 예외는 방향 판정 보강입니다(8장).

**범위 밖**
- locale property는 두지 않습니다. 함수로만 제공합니다.
- 윈도우 단위 locale API는 두지 않습니다. 윈도우 전체에는 앱의 최상위 view에 `View::SetLocale`을 씁니다.
- `LayoutDirection`과 `LayoutDirectionMode`에 새 값을 추가하지 않습니다.
- 숫자와 날짜 형식은 바꾸지 않습니다.
- UI 스레드 모드에서는 locale별 번역을 하지 않고 애플리케이션 언어로 번역합니다.
- app-core의 언어 처리와 gettext 동작은 바꾸지 않습니다.

## 2. 규칙

| 항목 | 규칙 |
|---|---|
| 명시 locale | `SetLocale`로 직접 지정한 값입니다. `""`을 지정하면 지정을 지웁니다 |
| effective locale | 자신부터 부모를 따라 올라가며 처음 만나는 명시 locale입니다. 없으면 `""`입니다 |
| `""` | 애플리케이션 locale(DALi `LocaleState`)을 뜻합니다. 시스템 언어 변경과 기존 devel API `SetApplicationLocale`이 이 값을 바꿉니다 |
| 방향 경계 | 명시 locale이 있고 방향이 INHERIT인 actor입니다. 그 locale의 방향을 쓰고, INHERIT 자손이 물려받습니다. LTR/RTL을 직접 지정하면 그 값이 우선합니다 |
| 텍스트 방향 | `INHERIT` 모드 텍스트는 actor 방향을 따르므로 locale 방향도 따릅니다. `CONTENTS`는 글 내용을 따릅니다. `LOCALE`은 그 컨트롤의 effective locale의 방향을 따르고, effective locale이 `""`이면 지금처럼 시스템 locale(윈도우 root layer의 방향, 윈도우 밖이면 LTR)을 따릅니다. 사용자 입력처럼 어떤 문자로 올지 모르는 글에는 `CONTENTS`를 씁니다 |

## 3. API

표시: 흰 바탕에 점선 테두리는 기존 클래스, namespace, enum이고, 색을 채운 굵은 테두리는 새 클래스나 namespace입니다. 기존 상자의 멤버 앞 `[신규]`는 새로 추가한 것, `[변경]`은 기존 멤버의 동작이 바뀌는 것이고, 표시가 없으면 기존 그대로입니다. 새 상자의 멤버는 모두 새것입니다. 테두리 색은 계층입니다(파랑 dali-ui, 초록 dali-core, 주황 dali-adaptor, 회색 app-core).

```mermaid
classDiagram
  direction LR

  class UiView["Ui::View"] {
    <<dali-ui · public-api · 기존 클래스>>
    +[신규] SetLocale(StringView locale) bool
    +[신규] GetLocale() String
    +[신규] GetEffectiveLocale() String
    +[신규] LocaleChangedSignal() LocaleChangedSignalType&
  }
  class UiLocalizationManager["Ui::UiLocalizationManager"] {
    <<dali-ui · public-api · 기존 클래스>>
    +GetLocalizedString(resourceId, domain) String
    +[신규] GetLocalizedString(resourceId, domain, locale) String
    +GetLocalizedPluralString(resourceId, pluralResourceId, quantity, domain) String
    +[신규] GetLocalizedPluralString(resourceId, pluralResourceId, quantity, domain, locale) String
    +[변경] SetBindingResource(target, bindingId, resourceId, callback) void
    +[변경] SetLocalizedStringOverride(func) void
  }
  class TextControls["Label / InputField / InputEditor"] {
    <<dali-ui · public-api · 기존 클래스>>
    +[변경] SetLayoutDirectionMode(LayoutDirectionMode mode) void
  }
  class DirectionMode["Text::LayoutDirectionMode"] {
    <<dali-ui · public-api · 기존 enum>>
    CONTENTS
    INHERIT
    [변경] LOCALE
  }
  class DevelActor["DevelActor"] {
    <<dali-core · devel-api · 기존 namespace>>
    +[신규] SetLocale(Actor actor, StringView locale)$ void
    +[신규] GetLocale(Actor actor)$ String
    +[신규] GetEffectiveLocale(Actor actor)$ String
  }
  class Integration["Integration"] {
    <<dali-core · integration-api · 기존 namespace>>
    +[신규] AddLocaleChangeObserver(LocaleChangeObserver& observer)$ void
    +[신규] RemoveLocaleChangeObserver(LocaleChangeObserver& observer)$ void
    +[신규] SetLocaleDirectionResolver(LocaleDirectionResolver resolver)$ void
  }
  class LocaleChangeObserver["Integration::LocaleChangeObserver"] {
    <<dali-core · integration-api · 신규 interface>>
    +OnLocalesChanged(const vector~Actor~& changedActors)* void
  }
  class DevelLocalization["DevelLocalization"] {
    <<dali-adaptor · devel-api · 신규 namespace>>
    +GetLocalizedString(locale, domain, id, out)$ bool
    +GetLocalizedPluralString(locale, domain, id, pluralId, quantity, out)$ bool
    +CanonicalizeLocale(in, out)$ bool
    +GetLocaleDirection(locale)$ LayoutDirection::Type
  }
  class FontClient["TextAbstraction::FontClient"] {
    <<dali-adaptor · devel-api · 기존 클래스>>
    +FindDefaultFont(charcode, ...) FontId
    +FindFallbackFont(charcode, description, ...) FontId
    +[신규] FindDefaultFontWithLanguage(charcode, language, ...) FontId
    +[신규] FindFallbackFontWithLanguage(charcode, description, language, ...) FontId
  }
  class Segmentation["TextAbstraction::Segmentation"] {
    <<dali-adaptor · devel-api · 기존 클래스>>
    +GetLineBreakPositions(text, count, breakInfo) void
    +[신규] GetLineBreakPositionsWithLanguage(text, count, breakInfo, language) void
  }
  class Shaping["TextAbstraction::Shaping"] {
    <<dali-adaptor · devel-api · 기존 클래스>>
    +ShapeWithLanguage(fontClient, text, count, fontId, script, language) Length
  }
  class Hyphenation["TextAbstraction::Hyphenation"] {
    <<dali-adaptor · devel-api · 기존 클래스>>
    +GetWordHyphens(word, wordSize, lang) Vector~bool~
  }
  class AppCore["app-core C API"] {
    <<app-core · 기존>>
    +app_core_locale_manager_get_text(domain, msgid, lang, text)$ int
    +app_core_locale_manager_get_plural_text(domain, msgid, msgid_plural, n, lang, text)$ int
  }

  UiView ..> DevelActor : SetLocale, GetEffectiveLocale
  UiView ..> DevelLocalization : CanonicalizeLocale
  UiLocalizationManager ..> DevelLocalization : translate
  UiLocalizationManager ..> Integration : registers its observer
  Integration ..> LocaleChangeObserver
  DevelLocalization ..> Integration : GetLocaleDirection is registered as the resolver
  DevelLocalization ..> AppCore : main thread only
  TextControls ..> DirectionMode
  TextControls ..> DevelActor : GetEffectiveLocale in LOCALE mode
  TextControls ..> DevelLocalization : GetLocaleDirection in LOCALE mode
  TextControls ..> FontClient : language
  TextControls ..> Segmentation : language
  TextControls ..> Shaping : language code
  TextControls ..> Hyphenation : language

  style UiView fill:#FFFFFF,stroke:#1E88E5,stroke-dasharray: 5 5
  style UiLocalizationManager fill:#FFFFFF,stroke:#1E88E5,stroke-dasharray: 5 5
  style TextControls fill:#FFFFFF,stroke:#1E88E5,stroke-dasharray: 5 5
  style DirectionMode fill:#FFFFFF,stroke:#1E88E5,stroke-dasharray: 5 5
  style DevelActor fill:#FFFFFF,stroke:#43A047,stroke-dasharray: 5 5
  style Integration fill:#FFFFFF,stroke:#43A047,stroke-dasharray: 5 5
  style LocaleChangeObserver fill:#C8E6C9,stroke:#2E7D32,stroke-width:3px
  style DevelLocalization fill:#FFE0B2,stroke:#E65100,stroke-width:3px
  style FontClient fill:#FFFFFF,stroke:#FB8C00,stroke-dasharray: 5 5
  style Segmentation fill:#FFFFFF,stroke:#FB8C00,stroke-dasharray: 5 5
  style Shaping fill:#FFFFFF,stroke:#FB8C00,stroke-dasharray: 5 5
  style Hyphenation fill:#FFFFFF,stroke:#FB8C00,stroke-dasharray: 5 5
  style AppCore fill:#FFFFFF,stroke:#9E9E9E,stroke-dasharray: 5 5
```

```cpp
// New APIs only. Existing APIs that the design reuses are shown in the diagram above.

// dali-core: DevelActor (devel-api)
void   SetLocale(Actor actor, StringView locale);  // "" = clear
String GetLocale(Actor actor);                     // explicit value or ""
String GetEffectiveLocale(Actor actor);            // "" = application locale

// dali-core: Integration (integration-api, new)
class LocaleChangeObserver { virtual void OnLocalesChanged(const std::vector<Actor>& changedActors) = 0; };
void AddLocaleChangeObserver(LocaleChangeObserver& observer);   // notified once per change
void RemoveLocaleChangeObserver(LocaleChangeObserver& observer);
using LocaleDirectionResolver = LayoutDirection::Type (*)(StringView locale);
void SetLocaleDirectionResolver(LocaleDirectionResolver resolver); // set by the adaptor

// dali-adaptor: DevelLocalization (devel-api, new)
bool GetLocalizedString(locale, domain, id, out);
bool GetLocalizedPluralString(locale, domain, id, pluralId, quantity, out);
bool CanonicalizeLocale(in, out);                 // "ja-JP.UTF-8" -> "ja_JP"; keeps "@modifier"
LayoutDirection::Type GetLocaleDirection(locale); // by script: "@modifier" script, else CLDR likely script
// text integration (section 7): FontClient::FindDefaultFontWithLanguage, FindFallbackFontWithLanguage,
//                               Segmentation::GetLineBreakPositionsWithLanguage

// dali-ui: Ui::View (public-api, non-virtual)
using LocaleChangedSignalType = Signal<void(View)>;
bool SetLocale(StringView locale);               // canonicalized; "" = clear; invalid -> false
String GetLocale() const;                        // explicit value or ""
String GetEffectiveLocale() const;               // never empty
LocaleChangedSignalType& LocaleChangedSignal();  // the resolved value changed

// dali-ui: UiLocalizationManager (public-api, new members)
String GetLocalizedString(resourceId, domain, locale) const;
String GetLocalizedPluralString(resourceId, pluralResourceId, quantity, domain, locale) const;
```

- 앱이 쓰는 API는 dali-ui `View`입니다. core API는 devel-api라 플랫폼 앱이 쓸 수 없습니다. `View`는 입력 정규화와, 애플리케이션 locale 변경까지 반영한 signal을 맡습니다.
- 새 property, enum 값, `ViewImpl` 가상 함수는 없습니다.
- 이름은 `Locale`을 씁니다. 값이 언어, 지역, 문자 체계를 담은 locale 이름이고, DALi의 기존 API도 `Locale`을 씁니다. locale에서 뽑은 언어 부분만 받는 텍스트 함수는 `Language`를 씁니다.
- `View::SetLocale` 문서에 "숫자와 날짜 형식은 바꾸지 않는다"를 적습니다.
- `LayoutDirectionMode::LOCALE`의 설명을 "그 텍스트 컨트롤의 effective locale 기준, effective locale이 없으면 시스템 locale 기준"으로 고칩니다. 같은 문장이 공개 header 다섯 곳과 wiki 네 곳에 있습니다.

## 4. 구조

표시: 흰 바탕에 점선 테두리는 기존 클래스, 색을 채운 굵은 테두리는 새 클래스입니다. 기존 클래스의 멤버 앞 `[신규]`는 새로 추가한 것, `[변경]`은 기존 멤버의 동작이나 인자가 바뀌는 것이고, 표시가 없으면 기존 그대로입니다. 새 클래스의 멤버는 모두 새것입니다. 테두리 색은 계층입니다(파랑 dali-ui, 초록 dali-core, 주황 dali-adaptor).

```mermaid
classDiagram
  direction LR

  class ViewData["ViewDataImpl"] {
    <<dali-ui · 기존 클래스>>
    +[신규] SetLocale(StringView locale) bool
    +[변경] OnViewSceneConnection() void
    +InvalidateSubtreeLayoutForDirectionChange() void
    +InvalidateMeasure() void
  }
  class Mgr["UiLocalizationManagerImpl"] {
    <<dali-ui · 기존 클래스>>
    -mBindings
    -[신규] locale used for each binding
    -[신규] translation cache
    -[신규] views connected to LocaleChangedSignal
    -[신규] text controls in LOCALE mode
    +[변경] OnLocaleChanged(string locale) void
    +[신규] OnLocalesChanged(changedActors) void
    +[신규] OnViewSceneConnected(View view) void
  }
  class TextControlImpl["LabelImpl / InputFieldImpl / InputEditorImpl"] {
    <<dali-ui · 기존 클래스>>
    -mController
    -[신규] language from the effective locale
    +OnLocaleChanged(string locale) void
    +[신규] OnEffectiveLocaleChanged() void
  }
  class TextControllerImpl["Text::Controller::Impl"] {
    <<dali-ui · 기존 클래스>>
    +[변경] GetLayoutDirection(actor) LayoutDirection::Type
  }
  class InternalActor["Internal::Actor"] {
    <<dali-core · 기존 클래스>>
    -bool mInheritLayoutDirection : 1
    -[신규] bool mHasExplicitLocale : 1
    +[변경] SetLayoutDirection(direction) void
    +[변경] SetParent(parent, notify) void
    +[신규] SetLocale(ConstString locale) void
    +[신규] GetEffectiveLocale() ConstString
    -[신규] IsLocaleDirectionBoundary() bool
  }
  class ActorParentImpl["ActorParentImpl"] {
    <<dali-core · 기존 클래스>>
    +[변경] Add(child, notify) void
    +[변경] InheritLayoutDirectionRecursively(direction, set) void
    +[신규] CollectLocaleInheritors(changedActors) void
  }
  class LocaleTable["ActorLocaleTable"] {
    <<dali-core · 신규 클래스>>
    -explicit locale per actor
    -observers
    -direction resolver
    +Notify(changedActors) void
  }
  class Observer["Integration::LocaleChangeObserver"] {
    <<dali-core · 신규 interface>>
    +OnLocalesChanged(changedActors)* void
  }
  class AdaptorImpl["Internal::Adaptor::Adaptor"] {
    <<dali-adaptor · 기존 클래스>>
    +UpdateLocale(locale) void
    +[변경] SetRootLayoutDirection(locale) void
    +[신규] OnLocalesChanged(changedActors) void
    -[신규] ResolveLocaleDirection(StringView locale)$ LayoutDirection::Type
  }
  class Widget["WidgetContext (tcore)"] {
    <<dali-adaptor · 기존 클래스>>
    -[신규] ApplyContextLanguage() void
  }
  class A11y["BridgeAccessible"] {
    <<dali-adaptor · 기존 클래스>>
    +[변경] GetAttributes()
    +[변경] GetReadingMaterial()
  }

  ViewData ..> Mgr : check on scene connection
  ViewData ..> InternalActor : SetLocale through DevelActor
  Mgr ..|> Observer
  Mgr ..> TextControlImpl : locale changed
  TextControlImpl ..> TextControllerImpl : layout direction
  TextControllerImpl ..> InternalActor : effective locale in LOCALE mode
  InternalActor *-- ActorParentImpl
  InternalActor ..> LocaleTable : explicit values
  LocaleTable ..> Observer : once per change
  AdaptorImpl ..|> Observer
  AdaptorImpl ..> LocaleTable : registers the resolver
  Widget ..> InternalActor : root layer locale
  A11y ..> InternalActor : effective locale

  style ViewData fill:#FFFFFF,stroke:#1E88E5,stroke-dasharray: 5 5
  style Mgr fill:#FFFFFF,stroke:#1E88E5,stroke-dasharray: 5 5
  style TextControlImpl fill:#FFFFFF,stroke:#1E88E5,stroke-dasharray: 5 5
  style TextControllerImpl fill:#FFFFFF,stroke:#1E88E5,stroke-dasharray: 5 5
  style InternalActor fill:#FFFFFF,stroke:#43A047,stroke-dasharray: 5 5
  style ActorParentImpl fill:#FFFFFF,stroke:#43A047,stroke-dasharray: 5 5
  style LocaleTable fill:#C8E6C9,stroke:#2E7D32,stroke-width:3px
  style Observer fill:#C8E6C9,stroke:#2E7D32,stroke-width:3px
  style AdaptorImpl fill:#FFFFFF,stroke:#FB8C00,stroke-dasharray: 5 5
  style Widget fill:#FFFFFF,stroke:#FB8C00,stroke-dasharray: 5 5
  style A11y fill:#FFFFFF,stroke:#FB8C00,stroke-dasharray: 5 5
```

| 계층 | 맡는 일 |
|---|---|
| dali-core | 명시 locale 저장, effective 계산, 변경 통지, 방향 경계. locale 문자열의 뜻은 모르고, 방향은 adaptor가 등록한 판정 함수에 묻습니다 |
| dali-adaptor | app-core 번역 조회, 정규화, 방향 판정과 그 등록, root 방향, 위젯 연동, 텍스트 언어 함수, 접근성 locale |
| dali-ui | `View` API, 방향이 바뀐 view의 layout 무효화, binding 재번역, scene 연결 때 확인, `LOCALE` 모드 텍스트 방향, 텍스트 컨트롤에 언어 전달 |
| app-core | 변경 없음. locale별 번역 조회(`app_core_locale_manager_get_text`)와 Context별 언어를 씁니다 |

- core에 두는 이유: 모든 `Add`/`Remove`를 그 자리에서 아는 곳은 core뿐이고, 방향 전파도 core에 있습니다.

## 5. 동작

표시: 메시지 앞 `[신규]`는 새로 추가되는 호출이나 처리, `[변경]`은 기존 처리의 동작이 바뀌는 것이고, 표시가 없으면 기존 그대로입니다. 참여자 이름의 "신규"와 "기존 클래스"는 그 클래스나 함수가 새것인지 기존 것인지를 뜻합니다.

### 5.1 view에 locale 지정

```mermaid
sequenceDiagram
  autonumber
  actor App
  participant View as Ui::View · ViewDataImpl<br/>(기존 클래스)
  participant DL as DevelLocalization<br/>(adaptor · 신규)
  participant Core as Internal::Actor<br/>(core · 기존 클래스)
  participant Res as 방향 판정 함수<br/>(adaptor · 신규)
  participant Mgr as UiLocalizationManagerImpl<br/>(dali-ui · 기존 클래스)
  participant Label as Label<br/>(binding 대상 · 기존 클래스)

  App->>View: [신규] SetLocale("ar-EG")
  View->>DL: [신규] CanonicalizeLocale("ar-EG")
  DL-->>View: "ar_EG"
  View->>Core: [신규] DevelActor::SetLocale(view, "ar_EG")
  Core->>Core: [신규] 바뀌기 전 effective 계산 → 표에 기록 → 바뀐 뒤 effective 계산
  Core->>Core: [신규] 다르면 view와 상속 중인 자손을 모음<br/>(명시 locale이 있는 자손에서 멈춤)
  opt view의 방향이 INHERIT (방향 경계)
    Core->>Res: [신규] 판정("ar_EG")
    Res-->>Core: RIGHT_TO_LEFT
    Core->>Core: [변경] 방향 전파: 방향을 지정한 actor와 다른 경계에서 멈춤
    Core-->>Label: LayoutDirectionChangedSignal → 글 방향 다시 계산
  end
  Core->>Mgr: [신규] OnLocalesChanged(바뀐 actor 목록) 1회
  loop 목록 중 binding 대상
    Mgr->>Mgr: [신규] 번역 조회 (캐시 → app-core get_text)
    Mgr->>Label: 번역 문자열 적용 → SetText → 크기 다시 측정
  end
  opt 목록에 LOCALE 모드 텍스트 컨트롤이 있음
    Mgr->>Label: [신규] OnEffectiveLocaleChanged → 글 방향을 effective locale로 다시 계산
  end
  Mgr-->>App: [신규] View::LocaleChangedSignal (연결한 view만)
  Core-->>View: SetLocale 반환
  View->>View: [신규] 방향이 바뀌었으면 하위 트리 layout 무효화<br/>(LAYOUT_DIRECTION 속성을 쓸 때와 같은 처리)
```

- 순서는 locale 값 → 방향 값과 방향 signal → locale 통지입니다. 통지를 받는 쪽은 이미 새 방향을 봅니다.
- **layout 다시 계산:** dali-ui는 방향 변경을 두 경로로만 알아챕니다. layout root가 연결한 `LayoutDirectionChangedSignal`과, View의 `LAYOUT_DIRECTION` 속성 쓰기입니다. locale 때문에 바뀐 방향은 둘 다 거치지 않습니다. 그래서 `View::SetLocale`이 자기 방향이 바뀌었는지 확인하고, 속성 쓰기 때와 같은 하위 트리 무효화(`InvalidateSubtreeLayoutForDirectionChange`, `InvalidateMeasure`)를 부릅니다. 이미 signal로 처리된 layout root는 건너뜁니다.
- **번역에 따른 크기 변화:** 번역 문자열이 적용되면 Label이 `SetText`에서 자기 크기를 다시 측정합니다. 텍스트 컨트롤은 자기 `LayoutDirectionChangedSignal`로 글 방향도 다시 계산합니다. 둘 다 기존 동작입니다.
- 갱신 단위는 core가 넘기는 바뀐 actor 목록입니다. dali-ui는 target 포인터로 binding을 찾아 바뀐 것만 다시 번역합니다.
- 방향이 같은 locale(LTR 앱에 `ja_JP`)이면 방향 전파는 없습니다.

### 5.2 애플리케이션 locale 변경

```mermaid
sequenceDiagram
  autonumber
  participant Src as 시스템 언어 변경 또는<br/>SetApplicationLocale (기존)
  participant Adaptor as Adaptor<br/>(adaptor · 기존 클래스)
  participant Mgr as UiLocalizationManagerImpl<br/>(dali-ui · 기존 클래스)
  participant AC as app-core<br/>(기존)
  actor App

  Src->>Adaptor: UpdateLocale("fr_FR")
  Adaptor->>Adaptor: LocaleState, shaping 언어, font cache 갱신
  Adaptor->>Adaptor: [변경] root 방향 갱신: locale이 있는 root layer는 건너뜀
  Adaptor->>Mgr: Adaptor::LocaleChangedSignal("fr_FR")
  Mgr->>Mgr: [변경] effective가 ""인 target만 다시 번역<br/>(명시 locale이 하나도 없으면 지금처럼 모든 binding)
  alt 애플리케이션 locale == libc LC_MESSAGES
    Mgr->>Mgr: dgettext
  else 다름, main thread
    Mgr->>AC: [신규] get_text(domain, id, "fr_FR")
  end
  Mgr-->>App: [신규] View::LocaleChangedSignal (effective가 ""이고 연결한 view만)
```

| target의 effective | 조건 | 번역 조회 |
|---|---|---|
| `""` | 애플리케이션 locale과 libc `LC_MESSAGES`가 같음 | 기존 override → `dgettext` |
| `""` | 다름, main thread | 기존 override → app-core `get_text`(애플리케이션 locale) |
| 명시 locale | main thread | 결과 캐시 → app-core `get_text` |
| 모두 | UI 스레드 모드 | `dgettext`(애플리케이션 언어) |

- 번역이 없으면 resourceId를, 오류가 나면 애플리케이션 언어 번역을 씁니다. 복수형은 캐시하지 않습니다.
- 기존 `SetLocalizedStringOverride`는 effective가 `""`인 target에만 씁니다. 이 함수는 locale을 받지 않으므로 locale을 지정한 target에는 쓰지 않습니다.

### 5.3 옮기기, 떼기, 다시 붙이기

```mermaid
sequenceDiagram
  autonumber
  actor App
  participant Core as Internal::Actor<br/>(core · 기존 클래스)
  participant Mgr as UiLocalizationManagerImpl<br/>(dali-ui · 기존 클래스)
  participant VI as ViewImpl · ViewDataImpl<br/>(dali-ui · 기존 클래스)

  Note over Core: child는 명시 locale이 없음. 부모 A의 effective는 "ja_JP", B는 ""
  App->>Core: B.Add(child)
  Core->>Core: [신규] 옮기기 전 effective("ja_JP") 계산
  Core->>Core: [신규] 내부 A.Remove(child)에서는 locale 통지를 하지 않음
  Core->>Core: [신규] 붙인 뒤 effective("") 계산 → 다르므로 child와 상속 중인 자손을 모음
  Core->>Mgr: [신규] OnLocalesChanged([child, ...]) 1회

  App->>Core: B.Remove(child) 또는 child.Unparent()
  Core->>Core: [신규] 떼기 전과 뒤의 effective 비교 → 다르면 모아서 통지

  Note over Core,VI: 부모 소멸, Scene 해제, core 종료 때는 통지하지 않음<br/>값은 계산하므로 조회는 항상 맞음
  App->>Core: 다른 윈도우에 Add
  Core->>VI: OnSceneConnection → OnViewSceneConnection
  VI->>Mgr: [신규] OnViewSceneConnected(view)
  Mgr->>Mgr: [신규] 번역에 쓴 locale과 지금 effective 비교 → 다르면 다시 번역
```

- 부모 소멸, Scene 해제, core 종료 때는 통지하지 않습니다. 값은 계산하므로 조회는 항상 맞고, 번역은 view가 다시 scene에 붙을 때 dali-ui가 확인합니다.
- 방향 경계는 옮겨도 자기 locale의 방향을 유지합니다.

### 5.4 윈도우와 위젯
- 윈도우 전체 locale: 앱은 최상위 view에 `View::SetLocale`을 씁니다.
- Layer처럼 View가 아닌 actor도 규칙은 같습니다. locale을 지정하면 그 아래 view의 번역과 방향이 그 locale을 따릅니다. Layer 바로 아래 view는 layout root라서, 기존 방향 signal로 layout이 다시 계산됩니다. 다만 앱이 쓰는 공개 API는 `View::SetLocale`뿐이므로, 앱은 Layer 대신 그 아래 view에 지정합니다.
- root layer의 locale은 adaptor만 씁니다. 위젯 인스턴스는 app-core Context 언어를 root layer에 쓰고, 그 언어가 바뀌면 다시 쓰며, 소멸할 때 `""`로 되돌립니다.
- root layer의 방향은 adaptor가 윈도우마다 정합니다. root layer에 locale이 있으면 그 locale의 방향, 없으면 애플리케이션 locale의 방향입니다. root layer의 locale이나 애플리케이션 locale이 바뀌면 다시 정합니다.

### 5.5 텍스트의 LOCALE 방향 모드
- **계산:** `Text::Controller::Impl::GetLayoutDirection`의 `LOCALE` 분기에서 컨트롤의 effective locale을 읽습니다. 값이 있으면 `GetLocaleDirection`으로 그 locale의 방향을 씁니다. `""`이면 지금처럼 윈도우 root layer의 방향을 쓰고, 윈도우 밖이면 LTR입니다.
- **같은 함수를 쓰는 곳:** Label, InputField, InputEditor, TextVisual이 이 함수로 방향을 얻습니다. 비동기 텍스트도 계산된 방향을 넘겨받으므로 함께 따릅니다.
- **갱신:** effective locale이 바뀌면 dali-ui가 core 통지에서 `LOCALE` 모드 컨트롤을 찾아 `OnEffectiveLocaleChanged`를 부르고, 컨트롤은 기존 `ChangedLayoutDirection`으로 relayout합니다. 애플리케이션 locale이 바뀌거나 scene에 다시 붙을 때는 지금처럼 relayout하면서 방향을 다시 읽습니다.
- **`INHERIT` 모드와의 차이:** 조상에 LTR/RTL을 직접 지정한 actor가 있으면, `INHERIT`은 그 방향을, `LOCALE`은 locale의 방향을 따릅니다.
- **비용:** `LOCALE` 모드 컨트롤이 relayout할 때 effective locale을 한 번 구합니다. 트리 깊이에 비례하고, 명시 locale이 하나도 없으면 바로 끝납니다.

## 6. core 규칙

1. **저장:** 명시 locale만 저장합니다. actor에는 "명시 locale 있음" bit 하나를 기존 bitfield에 두고(Actor 크기 변화 없음), 값은 core 안의 표(actor → 값, event thread 전용)에 둡니다.
2. **effective 계산:** 부모를 따라 올라가며 bit가 켜진 첫 actor의 값을 씁니다. 표가 비어 있으면 바로 `""`입니다.
3. **통지:** `SetLocale`, `Add`, 일반 떼어 내기(`Remove`, `Unparent`, `RemoveAll`) 때 바뀌기 전과 뒤의 effective를 비교합니다. 다르면 그 actor와 상속 중인 자손을 모아 observer에게 한 번 보냅니다. 명시 locale이 있는 자손에서는 더 내려가지 않습니다. scene에 붙어 있는지와 관계없고, 다른 부모로 옮기면 한 번만 통지합니다.
4. **통지하지 않는 경로:** 부모 소멸, Scene 해제, core 종료. 소멸자 안에서 콜백이 생기지 않습니다.
5. **정리:** actor가 소멸할 때 표 항목을 지웁니다.
6. **방향 경계:** bit와 방향 INHERIT으로 판단합니다. 방향은 등록된 판정 함수에 명시 locale을 넘겨 구합니다. 판정 함수는 경계가 생길 때(locale 지정, 또는 locale이 있는 actor의 방향을 INHERIT으로 되돌릴 때)와 경계의 locale이 바뀔 때만 부릅니다. 경계가 없어지면(locale 지정을 지우거나 LTR/RTL을 직접 지정) 부모 방향이나 지정한 방향을 씁니다. 판정 함수는 adaptor가 core를 만든 직후 등록하고, 등록이 없으면 경계가 생기지 않습니다.
7. **방향 전파:** 방향 전파(`Add` 때 포함)는 방향을 지정한 자식과 다른 경계에서 멈춥니다. 방향이 바뀐 actor만 지금처럼 signal과 relayout 요청을 냅니다.
8. **root layer:** adaptor가 방향을 직접 쓰므로 경계가 아닙니다.
9. **공개 문서:** `LAYOUT_DIRECTION`과 `LayoutDirection::INHERIT`의 설명에 "자기 locale을 직접 지정한 actor는 그 locale의 방향을 씀"을 더합니다.

## 7. 텍스트·접근성 연동

이 연동은 다른 작업이 모두 끝난 뒤 마지막에 합니다.

- 텍스트 컨트롤은 자기 effective locale을 언어로 씁니다. `""`이면 언어를 넘기지 않고 지금 경로를 씁니다.
- effective locale이 바뀐 컨트롤만 `OnEffectiveLocaleChanged`에서 언어를 바꾸고 relayout하며, scene에 다시 붙을 때 쓰고 있는 언어를 확인합니다.

| 항목 | 지금 | 바뀌는 것 |
|---|---|---|
| shaping | 애플리케이션 locale의 언어 코드 | 기존 `ShapeWithLanguage`에 컨트롤 locale의 언어 코드(예: `ja_JP` → `ja`). 지역과 문자 체계는 지금처럼 쓰지 않음 |
| font fallback | fontconfig 언어가 libc `LC_MESSAGES` | `...WithLanguage` 함수에 컨트롤의 언어. 폰트 캐시는 언어와 script별 |
| 줄바꿈 | libunibreak에 언어 없음. 태국어 ICU는 프로세스 locale이 `th_TH`일 때만 | `GetLineBreakPositionsWithLanguage`. 태국어 판단도 컨트롤의 언어로 |
| hyphenation | 항상 `en_US` 사전 | 컨트롤의 언어(기존 API에 언어 인자 있음) |
| 접근성 locale | `dali.a11y.locale` = 애플리케이션 locale | 그 객체 actor의 effective locale |
| async text | worker가 애플리케이션 locale을 복사 | 요청마다 컨트롤의 언어 |

- 문장 일부에 언어를 지정하는 markup `lang`은 선택 항목이며, 이 연동의 끝에 둡니다.

## 8. 비용과 호환성

- **기능을 쓰지 않는 앱:** Actor 크기 변화가 없습니다. `Add`/`Remove`에서는 표가 비었는지만 확인합니다.
- **기능을 쓰는 앱:** 명시 locale이 있는 actor마다 표 항목 하나를 씁니다. effective 조회는 트리 깊이에 비례하고 필요할 때만 합니다. app-core 번역 결과는 `(locale, domain, id)`로 캐시하고, 애플리케이션 locale 변경, `RegisterDomain`, `RefreshBindings` 때 비웁니다.
- **동작이 바뀌는 것**
  - binding은 target의 effective locale로 번역하고, 바뀐 target만 다시 번역합니다.
  - `SetApplicationLocale` 뒤에는 번역도 DALi 애플리케이션 locale을 따릅니다.
  - 방향 판정을 script 기준으로 바꾸므로 `ps_AF`, `ug_CN`, `ks_IN`, `pa_PK` 같은 locale에서 root 방향과 입력기(IMF)가 알려 주는 입력 방향이 RTL이 됩니다. 두 곳 모두 기존 내부 판정 함수 `Locale::GetDirection`을 쓰기 때문입니다.
  - `LayoutDirectionMode::LOCALE` 텍스트는 locale을 지정한 view 아래에서 그 locale의 방향을 따릅니다. locale을 지정하지 않으면 지금과 같습니다(root layer 방향, 윈도우 밖은 LTR).
  - 텍스트·접근성 연동 뒤에는 명시 locale이 있는 텍스트와 접근성 속성이 그 locale을 따릅니다.
- **지원하지 않는 것:** builder(JSON)에서 locale 지정, 앱이 DALi API로 위젯 인스턴스 언어를 바꾸는 것, 일반 Actor의 locale 변경 signal.
