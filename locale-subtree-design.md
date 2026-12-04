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
- `LayoutDirection`에 새 값을 추가하지 않고, `LayoutDirectionMode::LOCALE`은 바꾸지 않습니다.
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
| 텍스트 방향 | `INHERIT` 모드 텍스트는 actor 방향을 따르므로 locale 방향도 따릅니다. `CONTENTS`는 글 내용, `LOCALE`은 root layer 방향을 따릅니다. 사용자 입력처럼 어떤 문자로 올지 모르는 글에는 `CONTENTS`를 씁니다 |

## 3. API

```mermaid
classDiagram
  direction LR

  class View["Ui::View"] {
    <<dali-ui · public-api · new>>
    +SetLocale(StringView locale) bool
    +GetLocale() String
    +GetEffectiveLocale() String
    +LocaleChangedSignal() LocaleChangedSignalType&
  }
  class UiLocalizationManager["Ui::UiLocalizationManager"] {
    <<dali-ui · public-api · new members>>
    +GetLocalizedString(resourceId, domain, locale) String
    +GetLocalizedPluralString(resourceId, pluralResourceId, quantity, domain, locale) String
    +SetLocaleAwareStringOverride(LocaleAwareStringOverrideFunc func) void
    +ClearLocaleAwareStringOverride() void
  }
  class DevelActor["DevelActor"] {
    <<dali-core · devel-api · new functions>>
    +SetLocale(Actor actor, StringView locale)$ void
    +GetLocale(Actor actor)$ String
    +GetEffectiveLocale(Actor actor)$ String
  }
  class LocaleChangeObserver["Integration::LocaleChangeObserver"] {
    <<dali-core · integration-api · new interface>>
    +OnLocalesChanged(const vector~Actor~& changedActors)* void
  }
  class Integration["Integration"] {
    <<dali-core · integration-api · new functions>>
    +AddLocaleChangeObserver(LocaleChangeObserver& observer)$ void
    +RemoveLocaleChangeObserver(LocaleChangeObserver& observer)$ void
    +SetLocaleDirectionResolver(LocaleDirectionResolver resolver)$ void
  }
  class DevelLocalization["DevelLocalization"] {
    <<dali-adaptor · devel-api · new functions>>
    +GetLocalizedString(locale, domain, id, out)$ bool
    +GetLocalizedPluralString(locale, domain, id, pluralId, quantity, out)$ bool
    +CanonicalizeLocale(in, out)$ bool
    +ToBcp47(posixLocale)$ string
    +GetLocaleDirection(locale)$ LayoutDirection::Type
  }
  class TextApi["FontClient / Segmentation"] {
    <<dali-adaptor · devel-api · new members>>
    +FindDefaultFontWithLanguage(charcode, language, ...) FontId
    +FindFallbackFontWithLanguage(charcode, description, language, ...) FontId
    +GetLineBreakPositionsWithLanguage(text, count, breakInfo, language) void
  }
  class AppCore["app-core C API"] {
    <<app-core · existing>>
    +app_core_locale_manager_get_text(domain, msgid, lang, text)$ int
    +app_core_locale_manager_get_plural_text(domain, msgid, msgid_plural, n, lang, text)$ int
  }

  View ..> DevelActor : SetLocale, GetEffectiveLocale
  View ..> DevelLocalization : CanonicalizeLocale
  UiLocalizationManager ..> DevelLocalization : translate
  UiLocalizationManager ..> Integration : registers its observer
  Integration ..> LocaleChangeObserver
  DevelLocalization ..> Integration : GetLocaleDirection is registered as the resolver
  DevelLocalization ..> AppCore : main thread only
  UiLocalizationManager ..> TextApi : text controls pass the language

  style View fill:#E3F2FD,stroke:#1E88E5
  style UiLocalizationManager fill:#E3F2FD,stroke:#1E88E5
  style DevelActor fill:#E8F5E9,stroke:#43A047
  style LocaleChangeObserver fill:#E8F5E9,stroke:#43A047
  style Integration fill:#E8F5E9,stroke:#43A047
  style DevelLocalization fill:#FFF3E0,stroke:#FB8C00
  style TextApi fill:#FFF3E0,stroke:#FB8C00
  style AppCore fill:#F5F5F5,stroke:#9E9E9E
```

```cpp
// dali-core: DevelActor (devel-api)
void   SetLocale(Actor actor, StringView locale);  // "" = clear
String GetLocale(Actor actor);                     // explicit value or ""
String GetEffectiveLocale(Actor actor);            // "" = application locale

// dali-core: Integration (integration-api, new)
class LocaleChangeObserver { virtual void OnLocalesChanged(const std::vector<Actor>& changedActors) = 0; };
void AddLocaleChangeObserver(LocaleChangeObserver& observer);   // notified once per change
void RemoveLocaleChangeObserver(LocaleChangeObserver& observer);
void SetLocaleDirectionResolver(LayoutDirection::Type (*resolver)(StringView locale)); // set by the adaptor

// dali-adaptor: DevelLocalization (devel-api, new)
bool GetLocalizedString(locale, domain, id, out);
bool GetLocalizedPluralString(locale, domain, id, pluralId, quantity, out);
bool CanonicalizeLocale(in, out);
std::string ToBcp47(posixLocale);
LayoutDirection::Type GetLocaleDirection(locale);
// text integration (section 7): FontClient::FindDefaultFontWithLanguage, FindFallbackFontWithLanguage,
//                               Segmentation::GetLineBreakPositionsWithLanguage

// dali-ui: Ui::View (public-api, non-virtual)
bool SetLocale(StringView locale);               // canonicalized; "" = clear; invalid -> false
String GetLocale() const;
String GetEffectiveLocale() const;               // never empty
LocaleChangedSignalType& LocaleChangedSignal();  // the resolved value changed

// dali-ui: UiLocalizationManager (public-api, new members)
String GetLocalizedString(resourceId, domain, locale) const;
String GetLocalizedPluralString(resourceId, pluralResourceId, quantity, domain, locale) const;
void SetLocaleAwareStringOverride(LocaleAwareStringOverrideFunc func);
void ClearLocaleAwareStringOverride();
```

- 앱이 쓰는 API는 dali-ui `View`입니다. core API는 devel-api라 플랫폼 앱이 쓸 수 없습니다. `View`는 입력 정규화와, 애플리케이션 locale 변경까지 반영한 signal을 맡습니다.
- 새 property, enum 값, `ViewImpl` 가상 함수는 없습니다.
- 이름은 `Locale`을 씁니다. 값이 언어, 지역, 문자 체계를 담은 locale 이름이고, DALi의 기존 API도 `Locale`을 씁니다. locale에서 뽑은 언어 부분만 받는 텍스트 함수는 `Language`를 씁니다.
- `View::SetLocale` 문서에 "`LayoutDirectionMode::LOCALE` 텍스트는 root layer 방향을 따른다"와 "숫자와 날짜 형식은 바꾸지 않는다"를 적습니다.

## 4. 구조

```mermaid
classDiagram
  direction LR

  class ViewImpl["ViewImpl"] {
    <<dali-ui · existing override>>
    +OnSceneConnection(int depth) void
  }
  class Mgr["UiLocalizationManagerImpl"] {
    <<dali-ui · internal>>
    -bindings with the locale used for translation
    -translation cache
    -views connected to LocaleChangedSignal
    +OnLocalesChanged(changedActors) void
    +OnViewSceneConnected(View view) void
  }
  class TextControlImpl["LabelImpl / InputFieldImpl / InputEditorImpl"] {
    <<dali-ui · internal>>
    -language for shaping, font fallback, line break, hyphenation
  }
  class InternalActor["Internal::Actor"] {
    <<dali-core · internal>>
    -bool mHasExplicitLocale : 1
    +GetEffectiveLocale() ConstString
    -IsLocaleDirectionBoundary() bool
  }
  class LocaleTable["ActorLocaleTable"] {
    <<dali-core · internal · new>>
    -explicit locale per actor
    -observers
    -direction resolver
  }
  class ActorParentImpl["ActorParentImpl"] {
    <<dali-core · internal>>
    +CollectLocaleInheritors(changedActors) void
    +InheritLayoutDirectionRecursively(direction, set) void
  }
  class Observer["Integration::LocaleChangeObserver"] {
    <<dali-core · interface>>
  }
  class AdaptorImpl["Internal::Adaptor::Adaptor"] {
    <<dali-adaptor · internal>>
    +SetRootLayoutDirection(locale) void
    +OnLocalesChanged(changedActors) void
    -ResolveLocaleDirection(StringView locale)$ LayoutDirection::Type
  }
  class Widget["Widget instance"] {
    <<dali-adaptor · internal>>
    -ApplyContextLanguage() void
  }
  class A11y["Accessibility bridge"] {
    <<dali-adaptor · internal>>
    -AddLocaleAttribute(attributes, object) void
  }

  ViewImpl ..> Mgr : check on scene connection
  Mgr ..|> Observer
  Mgr ..> TextControlImpl : locale changed
  InternalActor *-- ActorParentImpl
  InternalActor ..> LocaleTable : explicit values
  LocaleTable ..> Observer : once per change
  AdaptorImpl ..|> Observer
  AdaptorImpl ..> LocaleTable : registers the resolver
  Widget ..> InternalActor : root layer locale
  A11y ..> InternalActor : effective locale

  style ViewImpl fill:#E3F2FD,stroke:#1E88E5
  style Mgr fill:#E3F2FD,stroke:#1E88E5
  style TextControlImpl fill:#E3F2FD,stroke:#1E88E5
  style InternalActor fill:#E8F5E9,stroke:#43A047
  style LocaleTable fill:#E8F5E9,stroke:#43A047
  style ActorParentImpl fill:#E8F5E9,stroke:#43A047
  style Observer fill:#E8F5E9,stroke:#43A047
  style AdaptorImpl fill:#FFF3E0,stroke:#FB8C00
  style Widget fill:#FFF3E0,stroke:#FB8C00
  style A11y fill:#FFF3E0,stroke:#FB8C00
```

| 계층 | 맡는 일 |
|---|---|
| dali-core | 명시 locale 저장, effective 계산, 변경 통지, 방향 경계. locale 문자열의 뜻은 모르고, 방향은 adaptor가 등록한 판정 함수에 묻습니다 |
| dali-adaptor | app-core 번역 조회, 정규화, 방향 판정과 그 등록, root 방향, 위젯 연동, 텍스트 언어 함수, 접근성 locale |
| dali-ui | `View` API, binding 재번역, scene 연결 때 확인, 텍스트 컨트롤에 언어 전달 |
| app-core | 변경 없음. locale별 번역 조회(`app_core_locale_manager_get_text`)와 Context별 언어를 씁니다 |

- core에 두는 이유: 모든 `Add`/`Remove`를 그 자리에서 아는 곳은 core뿐이고, 방향 전파도 core에 있습니다.

## 5. 동작

### 5.1 view에 locale 지정

```mermaid
sequenceDiagram
  autonumber
  actor App
  participant View as Ui::View
  participant DL as DevelLocalization<br/>(adaptor)
  participant Core as Internal::Actor<br/>(core)
  participant Res as 방향 판정 함수<br/>(adaptor가 등록)
  participant Mgr as UiLocalizationManagerImpl<br/>(dali-ui)
  participant AC as app-core

  App->>View: SetLocale("ar-EG")
  View->>DL: CanonicalizeLocale("ar-EG")
  DL-->>View: "ar_EG"
  View->>Core: DevelActor::SetLocale(view, "ar_EG")
  Core->>Core: 바뀌기 전 effective 계산 → 표에 기록 → 바뀐 뒤 effective 계산
  Core->>Core: 다르면 view와 상속 중인 자손을 모음<br/>(명시 locale이 있는 자손에서 멈춤)
  opt view의 방향이 INHERIT (방향 경계)
    Core->>Res: 판정("ar_EG")
    Res-->>Core: RIGHT_TO_LEFT
    Core->>Core: 방향 전파: 방향을 지정한 actor와 다른 경계에서 멈춤<br/>방향이 바뀐 actor만 signal과 relayout
  end
  Core->>Mgr: OnLocalesChanged(바뀐 actor 목록) 1회
  loop 목록 중 binding 대상
    Mgr->>Core: GetEffectiveLocale(label)
    Core-->>Mgr: "ar_EG"
    Mgr->>AC: get_text(domain, id, "ar_EG") (캐시에 없을 때)
    AC-->>Mgr: 번역 문자열
    Mgr->>Mgr: binding 적용, 번역에 쓴 locale 기록
  end
  Mgr-->>App: View::LocaleChangedSignal (연결한 view만)
```

- 순서는 locale 값 → 방향 값과 방향 signal → locale 통지입니다. 통지를 받는 쪽은 이미 새 방향을 봅니다.
- 갱신 단위는 core가 넘기는 바뀐 actor 목록입니다. dali-ui는 target 포인터로 binding을 찾아 바뀐 것만 다시 번역합니다.
- 방향이 같은 locale(LTR 앱에 `ja_JP`)이면 방향 전파는 없습니다.

### 5.2 애플리케이션 locale 변경

```mermaid
sequenceDiagram
  autonumber
  participant Src as 시스템 언어 변경 또는<br/>SetApplicationLocale
  participant Adaptor as Adaptor
  participant Mgr as UiLocalizationManagerImpl<br/>(dali-ui)
  participant AC as app-core
  actor App

  Src->>Adaptor: UpdateLocale("fr_FR")
  Adaptor->>Adaptor: LocaleState, shaping 언어, font cache 갱신
  Adaptor->>Adaptor: root 방향 갱신 (locale이 있는 root layer는 건너뜀)
  Adaptor->>Mgr: Adaptor::LocaleChangedSignal("fr_FR")
  Mgr->>Mgr: effective가 ""인 target만 다시 번역<br/>(명시 locale이 없으면 모든 binding)
  alt 애플리케이션 locale == libc LC_MESSAGES
    Mgr->>Mgr: dgettext
  else 다름, main thread
    Mgr->>AC: get_text(domain, id, "fr_FR")
  end
  Mgr-->>App: View::LocaleChangedSignal (effective가 ""이고 연결한 view만)
```

| target의 effective | 조건 | 번역 조회 |
|---|---|---|
| `""` | 애플리케이션 locale과 libc `LC_MESSAGES`가 같음 | 기존 override → `dgettext` |
| `""` | 다름, main thread | 기존 override → app-core `get_text`(애플리케이션 locale) |
| 명시 locale | main thread | `LocaleAwareStringOverride` → 결과 캐시 → app-core `get_text` |
| 모두 | UI 스레드 모드 | `dgettext`(애플리케이션 언어) |

- 번역이 없으면 resourceId를, 오류가 나면 애플리케이션 언어 번역을 씁니다. 복수형은 캐시하지 않습니다.

### 5.3 옮기기, 떼기, 다시 붙이기

```mermaid
sequenceDiagram
  autonumber
  actor App
  participant Core as Internal::Actor<br/>(core)
  participant Mgr as UiLocalizationManagerImpl<br/>(dali-ui)
  participant VI as ViewImpl<br/>(dali-ui)

  Note over Core: child는 명시 locale이 없음. 부모 A의 effective는 "ja_JP", B는 ""
  App->>Core: B.Add(child)
  Core->>Core: 옮기기 전 effective("ja_JP") 계산
  Core->>Core: 내부 A.Remove(child)는 통지하지 않음
  Core->>Core: 붙인 뒤 effective("") 계산 → 다르므로 child와 상속 중인 자손을 모음
  Core->>Mgr: OnLocalesChanged([child, ...]) 1회

  App->>Core: B.Remove(child) 또는 child.Unparent()
  Core->>Core: 떼기 전과 뒤의 effective 비교 → 다르면 모아서 통지

  Note over Core,VI: 부모 소멸, Scene 해제, core 종료 때는 통지하지 않음<br/>값은 계산하므로 조회는 항상 맞음
  App->>Core: 다른 윈도우에 Add
  Core->>VI: OnSceneConnection
  VI->>Mgr: OnViewSceneConnected(view)
  Mgr->>Mgr: 번역에 쓴 locale과 지금 effective 비교 → 다르면 다시 번역
```

- 부모 소멸, Scene 해제, core 종료 때는 통지하지 않습니다. 값은 계산하므로 조회는 항상 맞고, 번역은 view가 다시 scene에 붙을 때 dali-ui가 확인합니다.
- 방향 경계는 옮겨도 자기 locale의 방향을 유지합니다.

### 5.4 윈도우와 위젯
- 윈도우 전체 locale: 앱은 최상위 view에 `View::SetLocale`을 씁니다.
- root layer의 locale은 adaptor만 씁니다. 위젯 인스턴스는 app-core Context 언어를 root layer에 쓰고, 소멸할 때 `""`로 되돌립니다.
- root layer의 방향은 adaptor가 윈도우마다 정합니다. root layer에 locale이 있으면 그 locale의 방향, 없으면 애플리케이션 locale의 방향입니다. root layer의 locale이나 애플리케이션 locale이 바뀌면 다시 정합니다.

## 6. core 규칙

1. **저장:** 명시 locale만 저장합니다. actor에는 "명시 locale 있음" bit 하나를 기존 bitfield에 두고(Actor 크기 변화 없음), 값은 core 안의 표(actor → 값, event thread 전용)에 둡니다.
2. **effective 계산:** 부모를 따라 올라가며 bit가 켜진 첫 actor의 값을 씁니다. 표가 비어 있으면 바로 `""`입니다.
3. **통지:** `SetLocale`, `Add`, 일반 떼어 내기(`Remove`, `Unparent`, `RemoveAll`) 때 바뀌기 전과 뒤의 effective를 비교합니다. 다르면 그 actor와 상속 중인 자손을 모아 observer에게 한 번 보냅니다. 명시 locale이 있는 자손에서는 더 내려가지 않습니다. scene에 붙어 있는지와 관계없고, 다른 부모로 옮기면 한 번만 통지합니다.
4. **통지하지 않는 경로:** 부모 소멸, Scene 해제, core 종료. 소멸자 안에서 콜백이 생기지 않습니다.
5. **정리:** actor가 소멸할 때 표 항목을 지웁니다.
6. **방향 경계:** bit와 방향 INHERIT으로 판단합니다. 방향은 등록된 판정 함수에 명시 locale을 넘겨 구하고, 그 locale이 바뀔 때만 부릅니다. 판정 함수가 없으면 경계가 생기지 않습니다.
7. **방향 전파:** 방향 전파와 `Add` 때의 방향 전파는 방향을 지정한 자식과 다른 경계에서 멈춥니다. 방향이 바뀐 actor만 지금처럼 signal과 relayout 요청을 냅니다.
8. **root layer:** adaptor가 방향을 직접 쓰므로 경계가 아닙니다.
9. **공개 문서:** `LAYOUT_DIRECTION`과 `LayoutDirection::INHERIT`의 설명에 "자기 locale을 직접 지정한 actor는 그 locale의 방향을 씀"을 더합니다.

## 7. 텍스트·접근성 연동

이 연동은 다른 작업이 모두 끝난 뒤 마지막에 합니다.

- 텍스트 컨트롤은 자기 effective locale을 언어로 씁니다. `""`이면 언어를 넘기지 않고 지금 경로를 씁니다.
- effective locale이 바뀐 컨트롤만 언어를 바꾸고 relayout하며, scene에 다시 붙을 때 쓰고 있는 언어를 확인합니다.

| 항목 | 지금 | 바뀌는 것 |
|---|---|---|
| shaping | 애플리케이션 locale의 언어 | 기존 `ShapeWithLanguage`에 컨트롤의 언어(BCP 47) |
| font fallback | fontconfig 언어가 libc `LC_MESSAGES` | `...WithLanguage` 함수에 컨트롤의 언어. 폰트 캐시는 언어와 script별 |
| 줄바꿈 | libunibreak에 언어 없음. 태국어 ICU는 프로세스 locale이 `th_TH`일 때만 | `GetLineBreakPositionsWithLanguage`. 태국어 판단도 컨트롤의 언어로 |
| hyphenation | 항상 `en_US` 사전 | 컨트롤의 언어(기존 API에 언어 인자 있음) |
| 접근성 locale | `dali.a11y.locale` = 애플리케이션 locale | 그 객체 actor의 effective locale |
| async text | worker가 애플리케이션 locale을 복사 | 요청마다 컨트롤의 언어 |

- 문장 일부에 언어를 지정하는 markup `lang`은 선택 항목이며, 이 연동의 끝에 둡니다.

## 8. 비용과 호환성

- **기능을 쓰지 않는 앱:** Actor 크기 변화가 없습니다. `Add`/`Remove`에서는 표가 비었는지만 확인합니다.
- **기능을 쓰는 앱:** 명시 locale이 있는 actor마다 표 항목 하나를 씁니다. effective 조회는 트리 깊이에 비례하고 필요할 때만 합니다. app-core 번역 결과는 `(locale, domain, id)`로 캐시합니다.
- **동작이 바뀌는 것**
  - binding은 target의 effective locale로 번역하고, 바뀐 target만 다시 번역합니다.
  - `SetApplicationLocale` 뒤에는 번역도 DALi 애플리케이션 locale을 따릅니다.
  - 방향 판정을 script 기준으로 바꾸므로 `ps_AF`, `ug_CN`, `ks_IN`, `pa_PK` 같은 locale에서 root 방향과 입력기(IMF)가 알려 주는 입력 방향이 RTL이 됩니다. 두 곳 모두 기존 내부 판정 함수 `Locale::GetDirection`을 쓰기 때문입니다.
  - 텍스트·접근성 연동 뒤에는 명시 locale이 있는 텍스트와 접근성 속성이 그 locale을 따릅니다.
- **지원하지 않는 것:** builder(JSON)에서 locale 지정, 앱이 DALi API로 위젯 인스턴스 언어를 바꾸는 것, 일반 Actor의 locale 변경 signal.
