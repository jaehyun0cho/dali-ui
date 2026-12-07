# View 서브트리 단위 Locale 설계

dali-core와 dali-adaptor에 actor 단위 locale을 추가하는 설계입니다. dali-ui의 View도 Actor를 상속하므로 같은 함수를 그대로 씁니다.

**기준 코드(commit title)**
- dali-core: `Make Dali::Random::Range thread safe`
- dali-adaptor: `Merge "Fix additional AstraHub issues" into devel/master`
- dali-ui: `Add View::GetBackgroundImage() and GetBackgroundGradient()`

## 1. 목표와 범위

**목표**
- actor에 locale을 지정하면 그 subtree가 그 locale을 물려받고, actor마다 지금 쓰는 locale(effective locale)을 조회할 수 있습니다.
- actor의 effective locale이 바뀌면 그 actor의 `LocaleChangedSignal`이 알립니다. 애플리케이션 locale을 따르는 actor에는 애플리케이션 locale이 바뀔 때도 알립니다. 앱은 이 signal에서 그 locale의 번역 문자열을 받아 직접 설정합니다.
- 배치 방향은 앱이 정합니다. 앱은 locale의 방향을 조회해 subtree root에 LTR 또는 RTL을 지정합니다. 시스템 언어가 바뀔 때 adaptor가 root layer에 LTR 또는 RTL을 지정하는 것과 같은 방식입니다.
- 접근성 locale은 마지막 단계에서 effective locale을 따릅니다.
- locale을 지정하지 않는 앱은 동작과 비용이 지금과 같고, Actor 크기도 늘지 않습니다.

**범위 밖**
- 번역 문자열을 자동으로 바꾸지 않습니다. 기존 binding은 지금처럼 gettext로 프로세스 언어에 맞춰서만 번역합니다.
- locale을 받는 번역 API와 locale의 방향을 알려 주는 API는 dali-adaptor에 따로 추가되는 public API를 씁니다. 이 설계에서는 추가하지 않습니다.
- 텍스트(Label, InputField, InputEditor, 텍스트 처리)는 바꾸지 않습니다. 텍스트의 locale 연동은 텍스트 담당자가 따로 정합니다.
- `SetLocale`은 배치 방향을 바꾸지 않습니다.
- 앱 수준의 locale 변경 signal은 두지 않습니다. actor별 signal만 둡니다.
- locale property는 두지 않습니다. 함수로만 제공합니다.
- 윈도우 단위 locale API는 두지 않습니다. 윈도우 전체에는 앱의 최상위 view에 `SetLocale`을 씁니다.
- `LayoutDirection`에 새 값을 추가하지 않습니다.
- 숫자와 날짜 형식은 바꾸지 않습니다.
- app-core의 언어 처리와 gettext 동작은 바꾸지 않습니다.

## 2. 규칙

| 항목 | 규칙 |
|---|---|
| 명시 locale | `SetLocale`로 직접 지정한 값입니다. `""`을 지정하면 지정을 지웁니다. 받은 문자열을 그대로 저장하고, 형식은 locale을 쓰는 쪽이 해석합니다 |
| effective locale | 자신부터 부모를 따라 올라가며 처음 만나는 명시 locale입니다. 없으면 `""`입니다 |
| `""` | 애플리케이션 locale(DALi `LocaleState`)을 뜻합니다. 시스템 언어 변경과 기존 devel API `SetApplicationLocale`, `TextAbstraction::SetLocale`이 이 값을 바꿉니다. `TextAbstraction::SetLocale`은 `UpdateLocale`을 거치지 않아 지금도 알림이 없고, 이 설계의 signal도 오지 않습니다 |
| 변경 signal | `LocaleChangedSignal(actor, locale)`은 그 actor나 조상에 `SetLocale`을 부를 때와 그 actor나 조상이 부모에 붙을 때(`Add`, `InsertAbove`, `InsertBelow`), effective locale을 마지막으로 알린 값과 비교해 다르면 옵니다. 떼어 낼 때는 오지 않고, 다음에 붙을 때 비교합니다. 애플리케이션 locale이 바뀌면 effective locale이 `""`인 actor에는 비교 없이 옵니다. 자신이나 조상에 명시 locale이 있는 actor는 effective locale이 바뀌지 않으므로 오지 않습니다 |
| 배치 방향 | locale과 관계없습니다. 앱이 `LAYOUT_DIRECTION`으로 지정합니다. 예외로, adaptor는 locale이 있는 root layer의 방향을 쓰지 않습니다(5.4) |

## 3. API

표시: 상자는 모두 기존 클래스라 흰 바탕에 초록 점선 테두리(dali-core)로 그렸습니다. 멤버 앞 `[신규]`는 새로 추가한 것이고, 표시가 없으면 기존 그대로입니다. 멤버 이름 앞 `+`는 public입니다.

```mermaid
classDiagram
  direction LR

  class Actor["Actor"] {
    <<dali-core · public-api · 기존 클래스>>
    +[신규] SetLocale(StringView locale) void
    +[신규] GetLocale() String
    +[신규] GetEffectiveLocale() String
    +[신규] LocaleChangedSignal() LocaleChangedSignalType&
    +LayoutDirectionChangedSignal() LayoutDirectionChangedSignalType&
  }
  class Core["Integration::Core"] {
    <<dali-core · integration-api · 기존 클래스>>
    +SceneCreated() void
    +[신규] NotifyApplicationLocaleChanged() void
  }

  Core ..> Actor : LocaleChangedSignal on application locale change

  style Actor fill:#FFFFFF,stroke:#43A047,stroke-dasharray: 5 5
  style Core fill:#FFFFFF,stroke:#43A047,stroke-dasharray: 5 5
```

```cpp
// New APIs only. Existing APIs that the design reuses are shown in the diagram above.

// dali-core: Actor (public-api, non-virtual)
using LocaleChangedSignalType = Signal<void(Actor, StringView)>; // the actor and its effective locale ("" = application locale)
void   SetLocale(StringView locale);             // "" = clear; stored as given; does not change the layout direction
String GetLocale() const;                        // explicit value or ""
String GetEffectiveLocale() const;               // "" = application locale
LocaleChangedSignalType& LocaleChangedSignal();  // see the rules in section 2

// dali-core: Integration::Core (integration-api, new member)
void NotifyApplicationLocaleChanged();           // called by the adaptor after the application locale changes
```

- 앱은 `Actor`의 함수를 씁니다. `Ui::View`는 `CustomActor`를 상속하므로 view에서도 같은 함수를 쓰고, View에 따로 두는 함수는 없습니다.
- 번역 문자열과 locale의 방향은 dali-adaptor에 따로 추가되는 public API로 얻고, 이 설계에서는 추가하지 않습니다. 하나는 resourceId, domain, locale을 받아 번역 문자열을 돌려주고, 다른 하나는 locale의 방향(LTR 또는 RTL)을 돌려줍니다. 번역 API는 `""`을 애플리케이션 locale로 받으므로, 앱은 signal이 준 locale을 그대로 넘깁니다. 예제에서는 두 함수를 임시 이름 `GetTranslatedString`, `GetLocaleDirection`으로 씁니다.
- 새 property, enum 값, `ViewImpl` 가상 함수는 없습니다.
- 이름은 `Locale`을 씁니다. 값이 언어, 지역, 문자 체계를 담은 locale 이름이고, DALi의 기존 API도 `Locale`을 씁니다.
- `Actor::SetLocale` 문서에 "배치 방향과 숫자·날짜 형식은 바꾸지 않는다"를 적습니다.
- `Actor::LocaleChangedSignal` 문서에는 2장의 변경 signal 규칙을 그대로 적습니다.

## 4. 구조

표시: 흰 바탕에 점선 테두리는 기존 클래스, 색을 채운 굵은 테두리는 새 클래스입니다. 기존 클래스의 멤버 앞 `[신규]`는 새로 추가한 것, `[변경]`은 기존 멤버의 동작이나 인자가 바뀌는 것이고, 표시가 없으면 기존 그대로입니다. 새 클래스의 멤버는 모두 새것입니다. 멤버 이름 앞 기호는 접근 범위로, `+`는 public, `#`는 protected, `-`는 private입니다. 테두리 색은 계층입니다(초록 dali-core, 주황 dali-adaptor).

```mermaid
classDiagram
  direction LR

  class InternalActor["Actor · Internal::Actor"] {
    <<dali-core · 기존 클래스>>
    #bool mInheritLayoutDirection : 1
    #[신규] bool mHasExplicitLocale : 1
    #[신규] bool mHasLocaleSignal : 1
    +[신규] SetLocale(ConstString locale) void
    +[신규] GetEffectiveLocale() ConstString
    +[신규] LocaleChangedSignal() LocaleChangedSignalType&
  }
  class ActorParentImpl["ActorParentImpl"] {
    <<dali-core · 기존 클래스>>
    -[변경] AddChild(child, notify, insertRelativeTo, above) void
    +InheritLayoutDirectionRecursively(direction, set) void
    +[신규] CollectLocaleChanges(list) void
  }
  class LocaleTable["ActorLocaleTable"] {
    <<dali-core · 신규 클래스>>
    -explicit locale per actor
    -signal and last notified locale per actor
    -explicit locale count and non-empty notified count
    +Emit(list) void
    +NotifyApplicationLocaleChanged() void
  }
  class AdaptorImpl["Internal::Adaptor::Adaptor"] {
    <<dali-adaptor · 기존 클래스>>
    +[변경] UpdateLocale(locale) void
    +[변경] SetRootLayoutDirection(locale) void
  }
  class A11y["BridgeAccessible"] {
    <<dali-adaptor · 기존 클래스>>
    +[변경] GetAttributes()
    +[변경] GetReadingMaterial()
  }

  InternalActor *-- ActorParentImpl
  InternalActor ..> LocaleTable : explicit values, signals
  ActorParentImpl ..> LocaleTable : last notified values, emit on attach
  AdaptorImpl ..> InternalActor : root layer direction, skipped when it has a locale
  AdaptorImpl ..> LocaleTable : NotifyApplicationLocaleChanged via Integration Core
  A11y ..> InternalActor : effective locale

  style InternalActor fill:#FFFFFF,stroke:#43A047,stroke-dasharray: 5 5
  style ActorParentImpl fill:#FFFFFF,stroke:#43A047,stroke-dasharray: 5 5
  style LocaleTable fill:#C8E6C9,stroke:#2E7D32,stroke-width:3px
  style AdaptorImpl fill:#FFFFFF,stroke:#FB8C00,stroke-dasharray: 5 5
  style A11y fill:#FFFFFF,stroke:#FB8C00,stroke-dasharray: 5 5
```

| 계층 | 맡는 일 |
|---|---|
| dali-core | 명시 locale 저장, effective 계산, actor별 변경 signal과 마지막으로 알린 값. locale 문자열의 뜻은 모릅니다 |
| dali-adaptor | root 방향, 애플리케이션 locale 변경을 core에 알림, 접근성 locale |
| dali-ui | 변경 없음. View는 `Actor`의 함수를 그대로 씁니다 |

- core에 두는 이유: 부모에 붙이는 모든 호출(`Add`, `InsertAbove`, `InsertBelow`. 모두 `ActorParentImpl::AddChild`를 거칩니다)을 그 자리에서 아는 곳은 core뿐이고, 방향 전파처럼 subtree를 도는 처리도 core에 있습니다.

## 5. 동작

표시: 메시지 앞 `[신규]`는 새로 추가되는 호출이나 처리, `[변경]`은 기존 처리의 동작이 바뀌는 것이고, 표시가 없으면 기존 그대로입니다. 참여자 이름의 "신규"와 "기존 클래스"는 그 클래스나 함수가 새것인지 기존 것인지를 뜻합니다. "이 설계 밖"은 다른 작업으로 dali-adaptor에 추가되는 API이고, 그 API를 부르는 메시지에는 표시를 하지 않습니다.

### 5.1 actor에 locale 지정

```mermaid
sequenceDiagram
  autonumber
  actor App
  participant Core as Actor · Internal::Actor<br/>(core · 기존 클래스)
  participant Table as ActorLocaleTable<br/>(core · 신규)
  participant Ext as 번역 API · 방향 API<br/>(dali-adaptor public · 이 설계 밖)
  participant Label as Label<br/>(기존 클래스)

  App->>Core: [신규] SetLocale("ar_EG")
  Core->>Table: [신규] 명시 값 기록
  Core->>Core: [신규] effective가 바뀌면 subtree를 돌며 signal이 있는 actor를 모음<br/>(명시 locale이 있는 자손 아래는 건너뜀, 마지막으로 알린 값과 같으면 제외)
  Core-->>App: [신규] 순회 뒤 LocaleChangedSignal(actor, "ar_EG")
  App->>Ext: 번역 조회(resourceId, domain, "ar_EG")
  Ext-->>App: 번역 문자열
  App->>Label: SetText → 크기 다시 측정
  App->>Ext: 방향 조회("ar_EG")
  Ext-->>App: RIGHT_TO_LEFT
  App->>Core: SetProperty(LAYOUT_DIRECTION, RIGHT_TO_LEFT)
  Core->>Core: 방향 전파, LayoutDirectionChangedSignal, layout 다시 계산
```

```cpp
// App code for a subtree with its own locale.
// GetTranslatedString and GetLocaleDirection are temporary names for the dali-adaptor public APIs.
mTitle.LocaleChangedSignal().Connect(this, &MyApp::OnTitleLocaleChanged); // connect before SetLocale

mRoot.SetLocale("ar_EG");
mRoot.SetProperty(Actor::Property::LAYOUT_DIRECTION, GetLocaleDirection("ar_EG"));

void MyApp::OnTitleLocaleChanged(Actor actor, StringView locale)
{
  mTitle.SetText(GetTranslatedString("IDS_TITLE", "myapp", locale)); // "" = application locale
}

// Back to the application locale: clear the locale and inherit the parent's direction again.
mRoot.SetLocale("");
mRoot.SetProperty(Actor::Property::LAYOUT_DIRECTION, LayoutDirection::INHERIT);
```

- signal은 `SetLocale` 전에 연결합니다. 마지막으로 알린 값의 처음 값은 signal을 처음 꺼낼 때의 effective locale이므로, 나중에 연결하면 그 전의 변경은 오지 않습니다.
- `SetLocale`은 방향을 바꾸지 않습니다. 앱이 locale과 함께 subtree root의 방향을 지정합니다. signal 처리기가 새 방향을 봐야 하면 방향을 먼저 지정합니다. 되돌릴 때는 방향도 `LayoutDirection::INHERIT`로 되돌려 부모 방향을 다시 받습니다.
- signal은 subtree 순회가 끝난 뒤 보내고, 보내기 직전에 값을 다시 확인합니다. 처리기가 트리나 locale을 바꿔도 순회에 영향이 없고, 옛 값을 보내지 않습니다(6장 5번).
- 순회는 그 locale을 물려받는 subtree 크기에 비례합니다. 돌지 않는 조건은 6장 4번에 있습니다.
- 번역 문자열을 설정하면 Label이 크기를 다시 측정하고, `LAYOUT_DIRECTION`을 지정하면 방향 전파와 layout 다시 계산이 일어납니다. 둘 다 기존 동작입니다.

### 5.2 애플리케이션 locale 변경

```mermaid
sequenceDiagram
  autonumber
  participant Src as 시스템 언어 변경 또는<br/>SetApplicationLocale (기존)
  participant Adaptor as Adaptor<br/>(adaptor · 기존 클래스)
  participant Mgr as UiLocalizationManagerImpl<br/>(dali-ui · 기존 클래스)
  participant Table as ActorLocaleTable<br/>(core · 신규)
  actor App

  Src->>Adaptor: UpdateLocale("fr_FR")
  Adaptor->>Adaptor: LocaleState, shaping 언어, font cache 갱신
  Adaptor->>Adaptor: [변경] root 방향 갱신: locale이 있는 root layer는 건너뜀
  Adaptor->>Mgr: Adaptor::LocaleChangedSignal("fr_FR")
  Mgr->>Mgr: 모든 binding 다시 번역(gettext, 프로세스 언어)
  Adaptor->>Table: [신규] Integration::Core::NotifyApplicationLocaleChanged()
  Table-->>App: [신규] signal이 있고 effective가 ""인 actor에 LocaleChangedSignal(actor, "")
  App->>App: 번역 조회(resourceId, domain, "") → SetText
```

- signal을 등록한 actor 중 effective가 `""`인 것에는 effective 값이 `""`로 같아도 보냅니다. 그 actor가 쓰는 언어가 바뀌었기 때문입니다.
- 자신이나 조상에 명시 locale이 있는 actor에는 보내지 않습니다. effective locale이 바뀌지 않기 때문입니다.
- binding을 다시 번역한 뒤에 보내므로, 앱이 처리기에서 설정한 글이 최종 값이 됩니다. 표를 다 훑은 뒤에 보냅니다(6장 7번).

### 5.3 옮기기, 떼기, 다시 붙이기

```mermaid
sequenceDiagram
  autonumber
  actor App
  participant Core as Actor · Internal::Actor<br/>(core · 기존 클래스)
  participant Table as ActorLocaleTable<br/>(core · 신규)

  Note over Core,Table: child에 signal이 있고 마지막으로 알린 값은 "ja_JP"(부모 A 아래)
  App->>Core: B.Add(child) (B의 effective는 "")
  Core->>Table: [신규] child와 물려받는 자손의 effective를 마지막으로 알린 값과 비교
  Table-->>App: [신규] 값이 달라진 actor에 LocaleChangedSignal(child, "")
  App->>Core: B.Remove(child), Unparent, 또는 부모 소멸
  Core->>Core: signal을 보내지 않음
  App->>Core: C.Add(child) (C의 effective는 "ko_KR")
  Core->>Table: [신규] 마지막으로 알린 값("")과 비교
  Table-->>App: [신규] LocaleChangedSignal(child, "ko_KR")
```

- 떼어 낼 때, 부모가 소멸할 때, Scene 해제와 core 종료 때는 signal을 보내지 않습니다. 다음에 붙을 때 마지막으로 알린 값과 비교하므로 바뀐 locale을 놓치지 않습니다.
- 마지막으로 알린 값의 처음 값은 그 actor의 signal을 처음 꺼낼 때의 effective locale입니다.

### 5.4 윈도우와 root layer
- 윈도우 전체 locale: 앱은 최상위 view에 `SetLocale`을 쓰고 방향을 지정합니다.
- Layer처럼 View가 아닌 actor에도 `SetLocale`을 쓸 수 있고, 규칙은 같습니다.
- root layer의 locale: 앱이 root layer에 locale을 지정하면 그 방향도 앱이 지정합니다.
- root layer의 방향: 애플리케이션 locale이 바뀌면 adaptor는 locale이 없는 root layer에 그 locale의 방향을 씁니다. locale이 있는 root layer는 건드리지 않습니다.

## 6. core 규칙

1. **저장:** 명시 locale만 저장합니다. actor에는 "명시 locale 있음" bit 하나를 기존 bitfield에 두고, 값은 core 안의 표(actor → 값, event thread 전용)에 둡니다.
2. **effective 계산:** 부모를 따라 올라가며 bit가 켜진 첫 actor의 값을 씁니다. 명시 locale이 하나도 없으면 바로 `""`입니다.
3. **signal 저장:** `LocaleChangedSignal()`을 처음 부르면 표에 그 actor의 signal과 마지막으로 알린 값(그때의 effective)을 만들고, 기존 bitfield에 "signal 있음" bit를 켭니다. Actor 크기는 늘지 않습니다.
4. **순회:** `SetLocale`이 effective를 바꿀 때와 부모에 붙일 때 합니다. 붙이는 호출(`Add`, `InsertAbove`, `InsertBelow`)은 모두 `ActorParentImpl::AddChild`를 거치므로 그곳에서 합니다. 시작 actor와 그 자손을 돌되, 명시 locale이 있는 자손 아래는 건너뜁니다. signal bit가 켜진 actor 중 effective가 마지막으로 알린 값과 다른 것만 모읍니다. signal이 있는 actor가 없거나, 명시 locale이 하나도 없고 마지막으로 알린 값이 모두 `""`이면 돌지 않습니다. 뒤의 경우에는 모든 actor의 effective가 `""`라 바뀔 값이 없습니다. 이를 위해 표는 명시 locale의 수와 `""`이 아닌 마지막으로 알린 값의 수를 셉니다.
5. **보내기:** 순회하며 actor를 `ActorPtr`로 모으고, 순회가 끝난 뒤 모은 순서대로 보냅니다. 보내기 직전에 effective를 다시 구해 마지막으로 알린 값과 같으면 건너뛰고, 다르면 마지막으로 알린 값을 고친 뒤 그 값으로 보냅니다. 처리기가 `SetLocale`이나 붙이기를 다시 불러도 옛 값을 보내지 않고, 처리기가 actor를 소멸시켜도 모은 actor는 살아 있습니다. core의 scene 연결 통지도 같은 방식으로 모은 뒤 보냅니다.
6. **보내지 않는 경로:** `Remove`, `Unparent`, `RemoveAll`, 부모 소멸, Scene 해제, core 종료입니다. 다음에 붙일 때 따라잡습니다.
7. **애플리케이션 locale 변경:** adaptor가 `UpdateLocale` 끝에서 `Integration::Core::NotifyApplicationLocaleChanged`를 부르면, 표의 signal 항목만 훑어 effective가 `""`인 actor를 `ActorPtr`로 모은 뒤 보냅니다. 트리는 돌지 않습니다. 처리기가 actor를 만들거나 소멸시키면 표가 바뀌므로, 훑는 동안에는 보내지 않습니다. 보내기 직전에 effective가 아직 `""`인지만 확인하고, 마지막으로 알린 값과는 비교하지 않습니다.
8. **정리:** actor가 소멸할 때 표 항목을 지우고 개수를 고칩니다. `~Actor`의 `IsCoreRunning()` 검사 안에서 하므로, core가 종료된 뒤 소멸하는 handle은 표를 건드리지 않습니다.
9. **방향:** locale은 `LAYOUT_DIRECTION`에 영향을 주지 않습니다. 방향 관련 공개 문서는 바뀌지 않습니다.

## 7. 접근성 연동

이 연동은 다른 작업이 모두 끝난 뒤 마지막에 합니다.

- 지금은 `GetAttributes`가 root layer 객체에만, `GetReadingMaterial`이 모든 객체에 접근성 속성 `dali.a11y.locale`을 넣고, 값은 애플리케이션 locale입니다.
- 연동 뒤에도 속성을 넣는 객체는 그대로이고, 값만 그 객체 actor의 effective locale로 바뀝니다. `""`이면 지금처럼 애플리케이션 locale입니다.

## 8. 비용과 호환성

- **기능을 쓰지 않는 앱:** Actor 크기 변화가 없습니다. 부모에 붙일 때는 표의 개수만 확인하고 순회하지 않습니다(6장 4번). 애플리케이션 locale이 바뀔 때도 signal 항목이 없으면 할 일이 없습니다.
- **기능을 쓰는 앱:** 명시 locale이 있는 actor와 signal이 있는 actor마다 표 항목 하나를 씁니다. 순회는 `SetLocale`과 부모에 붙일 때만 하고, 그 locale을 물려받는 subtree 크기에 비례합니다. effective 조회는 트리 깊이에 비례하고 필요할 때만 합니다. 애플리케이션 locale이 바뀌면 signal 항목 수에 비례해 훑습니다.
- **동작이 바뀌는 것**
  - 접근성 연동 뒤에는 명시 locale이 있는 actor의 접근성 locale이 그 locale을 따릅니다.
- **한계**
  - locale이 바뀌어도 번역 문자열은 자동으로 바뀌지 않습니다. 앱이 `LocaleChangedSignal`에서 다시 번역해 설정합니다.
  - binding은 gettext로 프로세스 언어에 맞춰서만 번역합니다. 시스템 언어가 바뀐 뒤에는 애플리케이션 locale과 같습니다. `SetApplicationLocale`은 프로세스 언어를 바꾸지 않으므로 그 뒤에는 다를 수 있습니다. 지금과 같은 동작입니다.
  - Label 글처럼 직접 설정해도 binding이 남는 대상(`SetText`는 binding을 지우지 않음)은, 애플리케이션 locale이 바뀔 때 binding 번역으로 다시 바뀝니다. 접근성 이름과 설명은 직접 설정하면 binding이 지워지므로 그대로 남습니다. 둘 다 지금과 같은 동작입니다.
  - locale을 지정해도 배치 방향은 바뀌지 않습니다. 앱이 dali-adaptor의 방향 API로 조회해 지정합니다.
- **지원하지 않는 것:** 앱 수준의 locale 변경 signal, builder(JSON)에서 locale 지정.
