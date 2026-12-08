# View 서브트리 단위 Language 설계

dali-core와 dali-adaptor에 actor 단위 language를 추가하는 설계입니다. dali-ui의 View도 Actor를 상속하므로 같은 함수를 그대로 씁니다.

**기준 코드(commit title)**
- dali-core: `Make Dali::Random::Range thread safe`
- dali-adaptor: `Merge "Remove redundant null checks after operator new in NativeImage::New" into devel/master`
- dali-ui: `Add View::GetBackgroundImage() and GetBackgroundGradient()`
- app-core: `feat(app-core): add LocaleManager for app and context language`

## 1. 목표와 범위

**목표**
- actor에 language를 지정하면 그 subtree가 그 language를 물려받고, 지정이 없으면 애플리케이션 language를 씁니다. actor마다 지금 쓰는 language(effective language)를 조회할 수 있습니다.
- language 값은 app-core `LocaleManager::SetLanguage`가 받는 형식과 같습니다. 앱은 effective language를 번역 API에 그대로 넘깁니다.
- actor의 effective language가 바뀌면 그 actor의 `LanguageChangedSignal`이 알립니다. 애플리케이션 language를 따르는 actor에는 애플리케이션 language가 바뀔 때도 알립니다. 앱은 이 signal에서 그 language의 번역 문자열을 받아 직접 설정합니다.
- 배치 방향은 앱이 정합니다. 앱은 dali-adaptor integration API `LocaleContext::GetDirection()`으로 language의 방향을 조회해 subtree root에 LTR 또는 RTL을 지정합니다. adaptor가 root layer의 방향을 정할 때와 같은 판단입니다.
- 접근성 locale 속성은 마지막 단계에서 effective language를 따릅니다.
- language를 지정하지 않는 앱은 동작과 비용이 지금과 같고, Actor 크기도 늘지 않습니다.

**범위 밖**
- 번역 문자열을 자동으로 바꾸지 않습니다. 기존 binding은 지금처럼 gettext로 프로세스 언어에 맞춰서만 번역합니다.
- language를 받는 번역 API는 dali-adaptor에 따로 추가되는 public API를 씁니다. 이 설계에서는 추가하지 않습니다.
- 텍스트(Label, InputField, InputEditor, 텍스트 처리)는 바꾸지 않습니다. 텍스트의 language 연동은 텍스트 담당자가 따로 정합니다.
- `SetLanguage`는 배치 방향을 바꾸지 않습니다.
- 앱 수준의 language 변경 signal은 두지 않습니다. actor별 signal만 둡니다.
- language property는 두지 않습니다. 함수로만 제공합니다.
- actor가 애플리케이션 language를 따르는지 명시 language를 따르는지 알려 주는 함수는 두지 않습니다. 필요하면 `GetLanguage()`로 조상을 확인합니다.
- 윈도우 단위 language API는 두지 않습니다. 윈도우 전체에는 앱의 최상위 view에 `SetLanguage`를 씁니다.
- `LayoutDirection`에 새 값을 추가하지 않습니다.
- 숫자와 날짜 형식은 바꾸지 않습니다.
- app-core의 언어 처리와 gettext 동작은 바꾸지 않습니다.

## 2. 규칙

| 항목 | 규칙 |
|---|---|
| language 값 | app-core `LocaleManager::SetLanguage`가 받는 형식입니다. 설치된 locale 이름(예: `"ko_KR"`, `"ko_KR.UTF-8"`)이고, 인코딩을 생략하면 쓰는 쪽이 `.UTF-8`을 붙인 이름을 먼저 찾고 다음에 그대로 찾습니다. 지역은 추론하지 않고(`"ko"`는 `"ko_KR"`이 아님), 하이픈 형식(`"ar-EG"`)은 이 형식이 아닙니다. core는 형식을 확인하지 않고 문자열로만 다룹니다 |
| 명시 language | `SetLanguage`로 직접 지정한 값입니다. `Actor::INHERIT_LANGUAGE`(값 `""`)를 지정하면 지정을 지우고 부모를 따릅니다. 받은 문자열을 그대로 저장합니다 |
| effective language | 자신부터 부모를 따라 올라가며 처음 만나는 명시 language입니다. 없으면 애플리케이션 language입니다. root layer와 윈도우 밖 actor도 같습니다 |
| 애플리케이션 language | DALi `LocaleState`의 locale 이름으로, dali-adaptor integration API `LocaleContext::GetLocaleName()`의 값입니다. 첫 `.`부터 끝까지 빠지므로 인코딩과 그 뒤의 `@modifier`가 없습니다(예: `"ko_KR.UTF-8"` → `"ko_KR"`). adaptor가 시작할 때와 바뀔 때 core에 넘겨 주고, core는 저장만 하고 뜻은 해석하지 않습니다. 시스템 언어 변경과 기존 devel API `SetApplicationLocale`이 이 값을 바꿉니다. devel API `TextAbstraction::SetLocale`은 `UpdateLocale`을 거치지 않으므로 core에 전달되지 않습니다 |
| 비교 | language는 문자열 그대로 비교합니다. 같은 언어라도 인코딩이 붙은 값과 붙지 않은 값은 다른 값입니다. 애플리케이션 language와 같은 형식이 되도록 앱은 인코딩 없이 넘깁니다(예: `"ar_EG"`) |
| 변경 signal | `LanguageChangedSignal(actor, language)`은 그 actor나 조상에 `SetLanguage`를 부를 때, 그 actor나 조상이 부모에 붙을 때(`Add`, `InsertAbove`, `InsertBelow`), 애플리케이션 language가 바뀔 때, effective language를 마지막으로 알린 값과 비교해 다르면 옵니다. 떼어 낼 때는 오지 않고, 다음에 붙을 때 비교합니다. 자신이나 조상에 명시 language가 있는 actor는 애플리케이션 language가 바뀌어도 effective language가 바뀌지 않으므로 오지 않습니다. 시작할 때 애플리케이션 language를 처음 받는 것은 알리지 않습니다 |
| 배치 방향 | language와 관계없습니다. 앱이 `SetLayoutDirection()`으로 지정합니다. 예외로, adaptor는 명시 language가 있는 root layer의 방향을 쓰지 않습니다(5.4) |

## 3. API

표시: 상자는 모두 기존 클래스나 namespace라 흰 바탕에 점선 테두리로 그렸고, 테두리 색은 계층입니다(초록 dali-core, 주황 dali-adaptor). 멤버 앞 `[신규]`는 새로 추가한 것이고, 표시가 없으면 기존 그대로입니다. 멤버 이름 앞 `+`는 public이고, 밑줄은 static(namespace 함수 포함)입니다.

```mermaid
classDiagram
  direction LR

  class Actor["Actor"] {
    <<dali-core · public-api · 기존 클래스>>
    +[신규] SetLanguage(StringView language) void
    +[신규] GetLanguage() String
    +[신규] GetEffectiveLanguage() String
    +[신규] LanguageChangedSignal() LanguageChangedSignalType&
    +[신규] INHERIT_LANGUAGE$
    +LayoutDirectionChangedSignal() LayoutDirectionChangedSignalType&
  }
  class Core["Integration::Core"] {
    <<dali-core · integration-api · 기존 클래스>>
    +SceneCreated() void
    +[신규] NotifyApplicationLanguageChanged(StringView language) void
  }
  class LocaleContext["Integration::LocaleContext"] {
    <<dali-adaptor · integration-api · 기존 namespace>>
    +GetLocaleName()$ const std::string&
    +GetDirection(locale)$ LayoutDirection::Type
  }

  Core ..> Actor : LanguageChangedSignal on application language change

  style Actor fill:#FFFFFF,stroke:#43A047,stroke-dasharray: 5 5
  style Core fill:#FFFFFF,stroke:#43A047,stroke-dasharray: 5 5
  style LocaleContext fill:#FFFFFF,stroke:#FB8C00,stroke-dasharray: 5 5
```

```cpp
// New APIs only. Existing APIs that the design reuses are shown in the diagram above.

// dali-core: Actor (public-api, non-virtual)
static constexpr const char* INHERIT_LANGUAGE = ""; // pass to SetLanguage to clear the explicit value (exact form: core API review)
using LanguageChangedSignalType = Signal<void(Actor, StringView)>; // the actor and its effective language
void   SetLanguage(StringView language);            // app-core LocaleManager::SetLanguage format, e.g. "ko_KR"; stored as given
String GetLanguage() const;                         // explicit value or INHERIT_LANGUAGE
String GetEffectiveLanguage() const;                // nearest explicit value, else the application language
LanguageChangedSignalType& LanguageChangedSignal(); // see the rules in section 2

// dali-core: Integration::Core (integration-api, new member)
void NotifyApplicationLanguageChanged(StringView language); // the adaptor passes LocaleContext::GetLocaleName() at start and on change
```

- 앱은 `Actor`의 함수를 씁니다. `Ui::View`는 `CustomActor`를 상속하므로 view에서도 같은 함수를 쓰고, View에 따로 두는 함수는 없습니다.
- 번역 문자열은 dali-adaptor에 따로 추가되는 public API로 얻고, 이 설계에서는 추가하지 않습니다. 이 API는 resourceId, domain, language를 받아 번역 문자열을 돌려주고, language를 app-core `LocaleManager::GetText(msgid, language, text)`와 같은 이름 규칙으로 해석한다고 가정합니다. 애플리케이션 language와 같은 값을 받으면 지금처럼 gettext로 번역한다고 가정합니다. 예제에서는 임시 이름 `GetTranslatedString`으로 씁니다.
- language의 방향은 dali-adaptor integration API `LocaleContext::GetDirection()`으로 얻습니다. root layer와 입력기가 쓰는 것과 같은 판단이고, 인코딩과 `@modifier`는 방향에 영향을 주지 않습니다.
- signal과 `GetEffectiveLanguage()`가 주는 값은 시작한 뒤에는 늘 실제 language이므로 앱은 그 값을 그대로 넘깁니다.
- `GetLanguage()`는 명시 값을, `GetEffectiveLanguage()`는 실제로 쓰는 값을 돌려줍니다. `GetLayoutDirection()`과 `GetEffectiveLayoutDirection()`의 관계와 같습니다. app-core `LocaleManager::GetLanguage()`는 실제로 쓰는 값을 돌려주고 명시 여부는 `IsExplicit()`으로 따로 알려 주므로, 이름은 같아도 뜻이 다릅니다.
- 새 property, enum 값, `ViewImpl` 가상 함수는 없습니다.
- 이름은 `Language`를 씁니다. 값이 app-core `LocaleManager::SetLanguage`가 받는 언어 값과 같고, 앱이 쓰는 DALi public API도 언어 관련 함수에 `Language`를 씁니다(예: `View::AddAccessibilityNameLanguageSpan`).
- `Actor::SetLanguage` 문서에 값 형식(2장)과 "배치 방향과 숫자·날짜 형식은 바꾸지 않는다"를 적습니다.
- `Actor::LanguageChangedSignal` 문서에는 2장의 변경 signal 규칙을 그대로 적습니다.
- `Actor::INHERIT_LANGUAGE`는 `LayoutDirection::INHERIT`처럼 같은 setter에 넘겨 상속으로 되돌리는 값입니다. 값이 `""`이므로 `SetLanguage("")`도 같은 뜻입니다. 지금 애플리케이션 language와 같은 값(예: `"fr_FR"`)을 `SetLanguage`로 넣으면 effective 값은 같아도 명시 language가 되어, 이후 애플리케이션 language가 바뀌어도 따라가지 않습니다. 계속 따르게 하려면 `INHERIT_LANGUAGE`를 씁니다.

## 4. 구조

표시: 흰 바탕에 점선 테두리는 기존 클래스, 색을 채운 굵은 테두리는 새 클래스입니다. 기존 클래스의 멤버 앞 `[신규]`는 새로 추가한 것, `[변경]`은 기존 멤버의 동작이나 인자가 바뀌는 것이고, 표시가 없으면 기존 그대로입니다. 새 클래스의 멤버는 모두 새것입니다. 멤버 이름 앞 기호는 접근 범위로, `+`는 public, `#`는 protected, `-`는 private입니다. 테두리 색은 계층입니다(초록 dali-core, 주황 dali-adaptor).

```mermaid
classDiagram
  direction LR

  class InternalActor["Actor · Internal::Actor"] {
    <<dali-core · 기존 클래스>>
    #bool mInheritLayoutDirection : 1
    #[신규] bool mHasExplicitLanguage : 1
    #[신규] bool mHasLanguageSignal : 1
    +[신규] SetLanguage(ConstString language) void
    +[신규] GetEffectiveLanguage() ConstString
    +[신규] LanguageChangedSignal() LanguageChangedSignalType&
  }
  class ActorParentImpl["ActorParentImpl"] {
    <<dali-core · 기존 클래스>>
    -[변경] AddChild(child, notify, insertRelativeTo, above) void
    +InheritLayoutDirectionRecursively(direction, set) void
    +[신규] CollectLanguageChanges(list) void
  }
  class LanguageTable["ActorLanguageTable"] {
    <<dali-core · 신규 클래스>>
    -explicit language per actor
    -signal and last notified language per actor
    -application language
    -explicit language count and count of notified values different from the application language
    +Emit(list) void
    +NotifyApplicationLanguageChanged(language) void
  }
  class AdaptorImpl["Internal::Adaptor::Adaptor"] {
    <<dali-adaptor · 기존 클래스>>
    +[변경] Start() void
    +[변경] UpdateLocale(locale) void
    +[변경] SetRootLayoutDirection(locale) void
  }
  class A11y["BridgeAccessible"] {
    <<dali-adaptor · 기존 클래스>>
    +[변경] GetAttributes()
    +[변경] GetReadingMaterial()
  }

  InternalActor *-- ActorParentImpl
  InternalActor ..> LanguageTable : explicit values, signals
  ActorParentImpl ..> LanguageTable : last notified values, emit on attach
  AdaptorImpl ..> InternalActor : root layer direction, skipped when it has an explicit language
  AdaptorImpl ..> LanguageTable : NotifyApplicationLanguageChanged via Integration Core
  A11y ..> InternalActor : effective language

  style InternalActor fill:#FFFFFF,stroke:#43A047,stroke-dasharray: 5 5
  style ActorParentImpl fill:#FFFFFF,stroke:#43A047,stroke-dasharray: 5 5
  style LanguageTable fill:#C8E6C9,stroke:#2E7D32,stroke-width:3px
  style AdaptorImpl fill:#FFFFFF,stroke:#FB8C00,stroke-dasharray: 5 5
  style A11y fill:#FFFFFF,stroke:#FB8C00,stroke-dasharray: 5 5
```

| 계층 | 맡는 일 |
|---|---|
| dali-core | 명시 language와 애플리케이션 language 저장, effective 계산, actor별 변경 signal과 마지막으로 알린 값. language 문자열의 뜻은 모릅니다 |
| dali-adaptor | 애플리케이션 language를 core에 넘김(시작할 때와 바뀔 때, `LocaleContext::GetLocaleName()` 값), root 방향, 접근성 locale 속성 |
| dali-ui | 변경 없음. View는 `Actor`의 함수를 그대로 씁니다 |

- core에 두는 이유: 부모에 붙이는 모든 호출(`Add`, `InsertAbove`, `InsertBelow`. 모두 `ActorParentImpl::AddChild`를 거칩니다)을 그 자리에서 아는 곳은 core뿐이고, 방향 전파처럼 subtree를 도는 처리도 core에 있습니다.

## 5. 동작

표시: 메시지 앞 `[신규]`는 새로 추가되는 호출이나 처리, `[변경]`은 기존 처리의 동작이 바뀌는 것이고, 표시가 없으면 기존 그대로입니다. 참여자 이름의 "신규"는 새 클래스나 함수를, "기존"과 "기존 클래스"는 이미 있는 것을 뜻합니다. "이 설계 밖"은 다른 작업으로 dali-adaptor에 추가되는 API이고, 그 API를 부르는 메시지에는 표시를 하지 않습니다.

### 5.1 actor에 language 지정

```mermaid
sequenceDiagram
  autonumber
  actor App
  participant Core as Actor · Internal::Actor<br/>(core · 기존 클래스)
  participant Table as ActorLanguageTable<br/>(core · 신규)
  participant Ext as 번역 API<br/>(dali-adaptor public · 이 설계 밖)
  participant Ctx as LocaleContext<br/>(dali-adaptor integration · 기존)
  participant Label as Label<br/>(기존 클래스)

  App->>Core: [신규] SetLanguage("ar_EG")
  Core->>Table: [신규] 명시 값 기록
  Core->>Core: [신규] effective가 바뀌면 subtree를 돌며 signal이 있는 actor를 모음<br/>(명시 language가 있는 자손 아래는 건너뜀, 마지막으로 알린 값과 같으면 제외)
  Core-->>App: [신규] 순회 뒤 LanguageChangedSignal(actor, "ar_EG")
  App->>Ext: 번역 조회(resourceId, domain, "ar_EG")
  Ext-->>App: 번역 문자열
  App->>Label: SetText → 크기 다시 측정
  App->>Ctx: GetDirection("ar_EG")
  Ctx-->>App: RIGHT_TO_LEFT
  App->>Core: SetLayoutDirection(RIGHT_TO_LEFT)
  Core->>Core: 방향 전파, LayoutDirectionChangedSignal, layout 다시 계산
```

```cpp
// App code for a subtree with its own language.
// GetTranslatedString is a temporary name for the dali-adaptor public translation API.
mTitle.LanguageChangedSignal().Connect(this, &MyApp::OnTitleLanguageChanged); // connect before SetLanguage

mRoot.SetLanguage("ar_EG");
mRoot.SetLayoutDirection(Integration::LocaleContext::GetDirection("ar_EG"));

void MyApp::OnTitleLanguageChanged(Actor actor, StringView language)
{
  mTitle.SetText(GetTranslatedString("IDS_TITLE", "myapp", language));
}

// Follow the parent again (here the application language): clear the language and the direction.
mRoot.SetLanguage(Actor::INHERIT_LANGUAGE);
mRoot.SetLayoutDirection(LayoutDirection::INHERIT);
```

- signal은 `SetLanguage` 전에 연결합니다. 마지막으로 알린 값의 처음 값은 signal을 처음 꺼낼 때의 effective language이므로, 나중에 연결하면 그 전의 변경은 오지 않습니다.
- `SetLanguage`는 방향을 바꾸지 않습니다. 앱이 language와 함께 subtree root의 방향을 지정합니다. signal 처리기가 새 방향을 봐야 하면 방향을 먼저 지정합니다. 되돌릴 때는 `Actor::INHERIT_LANGUAGE`와 `LayoutDirection::INHERIT`로 language와 방향을 함께 부모에게서 다시 받습니다.
- signal은 subtree 순회가 끝난 뒤 보내고, 보내기 직전에 값을 다시 확인합니다. 처리기가 트리나 language를 바꿔도 순회에 영향이 없고, 옛 값을 보내지 않습니다(6장 5번).
- 순회는 그 language를 물려받는 subtree 크기에 비례합니다. 돌지 않는 조건은 6장 4번에 있습니다.
- 번역 문자열을 설정하면 Label이 크기를 다시 측정하고, `SetLayoutDirection()`으로 방향을 지정하면 방향 전파와 layout 다시 계산이 일어납니다. 둘 다 기존 동작입니다.

### 5.2 애플리케이션 language 변경

```mermaid
sequenceDiagram
  autonumber
  participant Src as 시스템 언어 변경 또는<br/>SetApplicationLocale (기존)
  participant Adaptor as Adaptor<br/>(adaptor · 기존 클래스)
  participant Mgr as UiLocalizationManagerImpl<br/>(dali-ui · 기존 클래스)
  participant Table as ActorLanguageTable<br/>(core · 신규)
  actor App

  Src->>Adaptor: UpdateLocale("fr_FR.UTF-8")
  Adaptor->>Adaptor: LocaleState("fr_FR"), shaping 언어, font cache 갱신
  Adaptor->>Adaptor: [변경] root 방향 갱신: 명시 language가 있는 root layer는 건너뜀
  Adaptor->>Mgr: Adaptor::LocaleChangedSignal("fr_FR.UTF-8")
  Mgr->>Mgr: 모든 binding 다시 번역(gettext, 프로세스 언어)
  Adaptor->>Table: [신규] Integration::Core::NotifyApplicationLanguageChanged("fr_FR")
  Table-->>App: [신규] effective가 바뀐 등록 actor에 LanguageChangedSignal(actor, "fr_FR")
  App->>App: 번역 조회(resourceId, domain, "fr_FR") → SetText
```

- signal을 등록한 actor 중 자신과 조상 모두에 명시 language가 없는 것은 effective가 애플리케이션 language이므로 값이 바뀌어 signal을 받습니다. 윈도우 밖 actor도 같습니다.
- 자신이나 조상에 명시 language가 있는 actor에는 보내지 않습니다. effective language가 바뀌지 않기 때문입니다.
- binding을 다시 번역한 뒤에 보내므로, 앱이 처리기에서 설정한 글이 최종 값이 됩니다. 표를 다 훑은 뒤에 보냅니다(6장 7번).
- 시작할 때도 adaptor는 `Adaptor::Start`에서 `LocaleState`를 채운 직후 같은 함수로 처음 값(`LocaleContext::GetLocaleName()`)을 넘깁니다. 이때는 signal을 보내지 않습니다.

### 5.3 옮기기, 떼기, 다시 붙이기

```mermaid
sequenceDiagram
  autonumber
  actor App
  participant Core as Actor · Internal::Actor<br/>(core · 기존 클래스)
  participant Table as ActorLanguageTable<br/>(core · 신규)

  Note over Core,Table: child에 signal이 있고 마지막으로 알린 값은 "ja_JP"(부모 A 아래)
  App->>Core: B.Add(child) (B의 effective는 애플리케이션 language "fr_FR")
  Core->>Table: [신규] child와 물려받는 자손의 effective를 마지막으로 알린 값과 비교
  Table-->>App: [신규] 값이 달라진 actor에 LanguageChangedSignal(child, "fr_FR")
  App->>Core: B.Remove(child), Unparent, 또는 부모 소멸
  Core->>Core: signal을 보내지 않음
  App->>Core: C.Add(child) (C의 effective는 "ko_KR")
  Core->>Table: [신규] 마지막으로 알린 값("fr_FR")과 비교
  Table-->>App: [신규] LanguageChangedSignal(child, "ko_KR")
```

- 떼어 낼 때, 부모가 소멸할 때, Scene 해제와 core 종료 때는 signal을 보내지 않습니다. 다음에 붙을 때 마지막으로 알린 값과 비교하므로 바뀐 language를 놓치지 않습니다.
- 마지막으로 알린 값의 처음 값은 그 actor의 signal을 처음 꺼낼 때의 effective language입니다.

### 5.4 윈도우와 root layer
- 윈도우 전체 language: 앱은 최상위 view에 `SetLanguage`를 쓰고 방향을 지정합니다.
- Layer처럼 View가 아닌 actor에도 `SetLanguage`를 쓸 수 있고, 규칙은 같습니다.
- root layer의 language: 앱이 root layer에 language를 지정하면 그 방향도 앱이 지정합니다.
- root layer의 방향: adaptor는 시작할 때와 애플리케이션 language가 바뀔 때 명시 language가 없는 root layer에 그 locale의 방향을 씁니다(`LocaleContext::GetDirection()`과 같은 판단). 명시 language가 있는 root layer는 건드리지 않습니다.

## 6. core 규칙

1. **저장:** actor별로는 명시 language만 저장합니다. actor에는 "명시 language 있음" bit 하나를 기존 bitfield에 두고, 값은 core 안의 표(actor → 값, event thread 전용)에 둡니다. 애플리케이션 language 값 하나도 표에 둡니다. adaptor가 넘겨 주며, core는 해석하지 않습니다.
2. **effective 계산:** 부모를 따라 올라가며 bit가 켜진 첫 actor의 값을 씁니다. 없으면 애플리케이션 language입니다. 명시 language가 하나도 없으면 올라가지 않고 바로 애플리케이션 language입니다. adaptor가 처음 값을 넘기기 전에는 `""`입니다.
3. **signal 저장:** `LanguageChangedSignal()`을 처음 부르면 표에 그 actor의 signal과 마지막으로 알린 값(그때의 effective)을 만들고, 기존 bitfield에 "signal 있음" bit를 켭니다. Actor 크기는 늘지 않습니다.
4. **순회:** `SetLanguage`가 effective를 바꿀 때와 부모에 붙일 때 합니다. 붙이는 호출(`Add`, `InsertAbove`, `InsertBelow`)은 모두 `ActorParentImpl::AddChild`를 거치므로 그곳에서 합니다. 시작 actor와 그 자손을 돌되, 명시 language가 있는 자손 아래는 건너뜁니다. signal bit가 켜진 actor 중 effective가 마지막으로 알린 값과 다른 것만 모읍니다. signal이 있는 actor가 없거나, 명시 language가 하나도 없고 마지막으로 알린 값이 모두 애플리케이션 language와 같으면 돌지 않습니다. 뒤의 경우에는 모든 actor의 effective가 애플리케이션 language라 바뀔 값이 없습니다. 이를 위해 표는 명시 language의 수와, 애플리케이션 language와 다른 마지막으로 알린 값의 수를 셉니다.
5. **보내기:** 순회하며 actor를 `ActorPtr`로 모으고, 순회가 끝난 뒤 모은 순서대로 보냅니다. 보내기 직전에 effective를 다시 구해 마지막으로 알린 값과 같으면 건너뛰고, 다르면 마지막으로 알린 값을 고친 뒤 그 값으로 보냅니다. 처리기가 `SetLanguage`나 붙이기를 다시 불러도 옛 값을 보내지 않고, 처리기가 actor를 소멸시켜도 모은 actor는 살아 있습니다. core의 scene 연결 통지도 같은 방식으로 모은 뒤 보냅니다.
6. **보내지 않는 경로:** `Remove`, `Unparent`, `RemoveAll`, 부모 소멸, Scene 해제, core 종료입니다. 다음에 붙일 때 따라잡습니다.
7. **애플리케이션 language 변경:** adaptor는 시작할 때(`Adaptor::Start`에서 `LocaleState`를 채운 직후)와 `UpdateLocale` 끝에서 `Integration::Core::NotifyApplicationLanguageChanged(LocaleContext::GetLocaleName())`을 부릅니다. core는 값을 저장하고, 값이 바뀌었으면 표의 signal 항목만 훑어 effective가 마지막으로 알린 값과 다른 actor를 `ActorPtr`로 모은 뒤 5번처럼 보냅니다. 트리는 돌지 않습니다. 처리기가 actor를 만들거나 소멸시키면 표가 바뀌므로, 훑는 동안에는 보내지 않습니다. core의 애플리케이션 language가 처음 정해질 때(`""` → 값)는 보내지 않고, 마지막으로 알린 값만 고칩니다. 4번의 "애플리케이션 language와 다른 마지막으로 알린 값의 수"는 애플리케이션 language를 기준으로 세므로, 값이 바뀌면(처음 정해질 때 포함) 훑으면서 새 값을 기준으로 다시 셉니다.
8. **정리:** actor가 소멸할 때 표 항목을 지우고 개수를 고칩니다. `~Actor`의 `IsCoreRunning()` 검사 안에서 하므로, core가 종료된 뒤 소멸하는 handle은 표를 건드리지 않습니다.
9. **방향:** language는 `LAYOUT_DIRECTION`에 영향을 주지 않습니다. 방향 관련 공개 문서는 바뀌지 않습니다.

## 7. 접근성 연동

이 연동은 다른 작업이 모두 끝난 뒤 마지막에 합니다.

- 지금은 `GetAttributes`가 root layer 객체에만, `GetReadingMaterial`이 모든 객체에 접근성 속성 `dali.a11y.locale`을 넣고, 값은 애플리케이션 language(`LocaleState`의 locale 이름)입니다.
- 연동 뒤에도 속성을 넣는 객체는 그대로이고, 값만 그 객체 actor의 effective language로 바뀝니다. 명시 language가 없으면 지금과 같은 값입니다.

## 8. 비용과 호환성

- **기능을 쓰지 않는 앱:** Actor 크기 변화가 없습니다. 부모에 붙일 때는 표의 개수만 확인하고 순회하지 않습니다(6장 4번). 애플리케이션 language가 바뀔 때도 signal 항목이 없으면 할 일이 없습니다. core는 애플리케이션 language 문자열 하나를 더 저장합니다.
- **기능을 쓰는 앱:** 명시 language가 있는 actor와 signal이 있는 actor마다 표 항목 하나를 씁니다. 순회는 `SetLanguage`와 부모에 붙일 때만 하고, 그 language를 물려받는 subtree 크기에 비례합니다. effective 조회는 트리 깊이에 비례하고 필요할 때만 합니다. 애플리케이션 language가 바뀌면 signal 항목 수에 비례해 훑습니다.
- **동작이 바뀌는 것**
  - 접근성 연동 뒤에는 명시 language가 있는 actor의 접근성 locale 속성이 그 language를 따릅니다.
- **한계**
  - language가 바뀌어도 번역 문자열은 자동으로 바뀌지 않습니다. 앱이 `LanguageChangedSignal`에서 다시 번역해 설정합니다.
  - binding은 gettext로 프로세스 언어에 맞춰서만 번역합니다. 시스템 언어가 바뀐 뒤에는 애플리케이션 language와 같습니다. `SetApplicationLocale`은 프로세스 언어를 바꾸지 않으므로 그 뒤에는 다를 수 있습니다. 지금과 같은 동작입니다.
  - Label 글처럼 직접 설정해도 binding이 남는 대상(`SetText`는 binding을 지우지 않음)은, 애플리케이션 language가 바뀔 때 binding 번역으로 다시 바뀝니다. 접근성 이름과 설명은 직접 설정하면 binding이 지워지므로 그대로 남습니다. 둘 다 지금과 같은 동작입니다.
  - language를 지정해도 배치 방향은 바뀌지 않습니다. 앱이 `LocaleContext::GetDirection()`으로 조회해 지정합니다.
- **지원하지 않는 것:** 앱 수준의 language 변경 signal, builder(JSON)에서 language 지정.
