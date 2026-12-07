## 3. 요구사항과 설계 불변식

### 3.1 요구사항

- **R1** 한 프로세스에서 여러 locale을 동시에 표시(윈도우별, subtree별).
- **R2** subtree에 locale을 지정하면 자손이 상속하고, 자손은 다시 덮어쓸 수 있음(LayoutDirection과 같은 INHERIT 의미).
- **R3** 그 locale에 맞춘 다국어 처리: (a) 번역 — 전제된 시스템 API `(locale, string id) → string` 사용, (b) 텍스트 렌더링 — font fallback / shaping / line break / hyphenation, (c) 방향, (d) 앱의 숫자·날짜 포맷용 조회.
- **R4** 조상·윈도우·시스템 locale이 바뀌거나 reparent되면 영향받는 View만 다시 번역·재배치.

### 3.2 불변식 (모든 대안은 이것을 지켜야 함)

| # | 불변식 | 근거 |
|---|---|---|
| I1 | `ViewImpl`에 virtual 추가 금지 → 통지는 signal 또는 내부 비가상 호출 | `view-impl.h:1018-1030` |
| I2 | View 상태는 `ViewDataImpl`(pimpl)에만 추가 | `view-impl.h:1205` |
| I3 | friend class 금지 | 사용자 결정(메모리 no-friend-class) |
| I4 | override가 하나도 없으면 현재 동작·비용 그대로(기존 전역 경로 보존) | 하위 호환 |
| I5 | 배치 무효화는 기존 `InvalidateMeasure` 경로로, 명시값 경계에서 prune | `view-data-impl.h:1440-1490` 선례 |
| I6 | off-scene에서는 캐시값을 쓰지 않음 | `view-data-impl.cpp:2685-2711` 선례 |
| I7 | async worker는 변경 가능한 전역 locale을 읽지 않음(값으로 전달) | `shaping-impl.cpp:210` 주석 |
| I8 | 계층: core는 소비자가 없는 UI 의미를 갖지 않고, adaptor는 트리를 모르는 플랫폼 서비스, dali-ui가 트리 의미를 소유 | 2.1–2.5 |
| I9 | Text/Label 로직 변경은 텍스트 담당자 승인 필요 → 별도 단계로 분리 | 사용자 결정(메모리 no-text-label-logic-changes) |
| I10 | 코드/주석/PR 문구에 타 UI 프레임워크 이름 금지 | 프로젝트 규칙 |

## 4. 대안 비교

| 기준 | A. core `Actor` locale | B. dali-ui INHERIT 플래그 + root map | **C. dali-ui View 소유 상속 locale (권고)** | D. 윈도우 단위만 | E. scope 객체 | F. 텍스트 단위 language만 |
|---|---|---|---|---|---|---|
| R1 다중 locale | ✓ | ✓ | ✓ | ✓ | ✓ | 텍스트만 |
| R2 subtree 상속/덮어쓰기 | ✓ | ✓ | ✓ | ✗ | ✓ | ✗(상속 없음) |
| 미사용 시 비용 0 (I4) | △ 모든 Actor에 필드, Add마다 push-down | ✓ | ✓ fast path | ✓ | ✓ | ✓ |
| 배치 무효화 통합 (I5) | △ core signal만으로 부족 → dali-ui walk 별도 필요(방향 선례) | △ map이 subtree 소속을 모름 → walk 필요 | ✓ walk 하나로 값 갱신+무효화+재번역 | ✓ | ✓ | △ |
| 계층 (I8) | ✗ core에 소비자 없음 | ✓ | ✓ | ✓ | ✓ | ✓ |
| ABI/API 범위 | core public/devel + dali-ui + adaptor | dali-ui + adaptor | dali-ui + adaptor | dali-ui (+adaptor) | dali-ui 새 handle 타입 | dali-ui text |
| 수명 관리 | core가 처리 | ✗ raw-pointer map + tombstone(LayoutController 수준 복잡도) | ✓ `ViewDataImpl` 필드 | 작은 sparse 표 | 새 handle 수명 | — |
| non-View actor 경유 | ✓ | walk로 가능 | walk로 가능 | — | walk로 가능 | — |
| 선례 정합 | LAYOUT_DIRECTION | `mAllLayoutRoots`(목적이 다름: 작업 큐) | effective scale + 방향 root walk | window scale | — | — |

**A(core Actor)를 권하지 않는 이유**
1. core에 locale 소비자가 없습니다. 소비자는 dali-ui(번역·텍스트·접근성)와 앱(포맷)뿐이고, adaptor는 트리 밖 서비스입니다(2.1–2.3).
2. LAYOUT_DIRECTION은 2비트지만 locale은 문자열입니다. core가 정규화·interning을 갖거나 Actor마다 문자열을 들고 있어야 하고, dali-ui를 쓰지 않는 앱의 모든 Actor도 비용을 냅니다.
3. core 상속만으로 dali-ui 일이 끝나지 않습니다. 방향조차 dali-ui가 root walk로 캐시 무효화를 따로 하고 있습니다(`view-data-impl.h:1440-1490`). locale은 여기에 재번역·텍스트 재구성까지 필요합니다.
4. core의 push-down은 값이 같아도 inherit subtree 전체를 다시 돕니다(`actor-parent-impl.cpp:705-711`). 두 번째 상속 속성을 같은 방식으로 추가하면 모든 `Add`가 그 비용을 한 번 더 냅니다.
5. dali-ui는 dali-toolkit과 빌드 의존이 없으므로(2.7) "두 toolkit이 같은 트리를 공유한다"는 core 배치 근거도 이 저장소 범위에서는 성립하지 않습니다. 그런 요구가 생기면 C 위에 얇은 core hook을 추가해도 됩니다(C가 이를 막지 않음).

**B(root map)에서 채택하는 것과 버리는 것**
- 채택: "INHERIT 또는 자기 locale" 의미, 그리고 명시값은 설정된 View만 의미를 가진다는 sparse 성격. 단, 별도 bool 없이 빈 값 = INHERIT인 단일 값으로 둡니다(`98defaad8` 통합 선례).
- 버림: View를 key로 하는 전역 map. `mAllLayoutRoots`는 매 프레임 dirty root를 처리하는 작업 큐라서 map이 필요하지만, locale은 값 해석 + 변경 통지 문제입니다. map은 ① 가장 가까운 root를 찾으려면 여전히 조상 walk(깊이 × hash)가 필요하고, ② root 변경 시 영향받는 자손을 알려주지 못해 subtree walk가 여전히 필요하며, ③ raw pointer 수명 관리(LayoutController의 tombstone/detach 코드, `layout-controller.cpp:56-72,419-455`)를 새로 떠안습니다. `ViewDataImpl`은 이미 ABI-safe 확장 지점이므로 필드 2개(약 4바이트)로 충분합니다.
- 유지: **윈도우** 단위 기본값은 window scale처럼 작은 sparse 표로 둡니다(`layout-scale-manager-impl.h:233-234` 선례).

**D/E/F의 위치**: D는 C의 일부(윈도우 항)입니다. E는 subtree마다 번역 domain·포맷 설정까지 바꿔야 할 때 C 위에 얹을 수 있습니다(지금은 binding이 domain을 직접 받으므로 불필요, `ui-localization-manager.h:380-384`). F(텍스트 span의 `lang`)는 한 Label 안에 여러 언어가 섞일 때를 위한 **보완** 기능이며, View의 effective locale을 기본값으로 쓰면 됩니다.

## 5. 권고 설계 (C안)

### 5.1 계층별 책임

| 계층 | 책임 | 변경 |
|---|---|---|
| dali-core | 없음 | 없음 |
| dali-adaptor | 트리를 모르는 호출 단위 언어 서비스: 번역(시스템 API 래핑), font fallback 언어 인자, locale 방향 조회. 프로세스 locale·`LocaleChangedSignal`은 그대로 | devel-api 추가(기존 함수 시그니처 불변) |
| dali-ui | View 명시 locale, 윈도우 기본값, effective locale 해석·캐시·전파, binding 재번역, 텍스트에 언어 전달 | 공개 API 추가(비가상), 내부 구현 |

### 5.2 API 초안 (모두 추가만, 기존 시그니처 불변)

```cpp
// dali-ui — Ui::View (non-virtual, additive)
bool         SetLocale(StringView localeTag);   // BCP 47; empty = inherit again. false on an invalid tag (no change)
Dali::String GetLocale() const;                 // the explicit tag, or empty while inheriting
Dali::String GetEffectiveLocale() const;        // self -> ancestors -> window -> application locale
using LocaleChangedSignalType = Signal<void(View)>;
LocaleChangedSignalType& LocaleChangedSignal(); // emitted only when GetEffectiveLocale() of this view changes

// dali-ui — UiLocalizationManager (additive)
bool         SetWindowLocale(Dali::Window window, StringView localeTag); // empty = follow the application locale
Dali::String GetWindowLocale(Dali::Window window) const;
Dali::String GetLocalizedString(StringView resourceId, StringView domain, StringView localeTag) const;
using LocalizedStringLocaleOverrideFunc =
  bool (*)(StringView resourceId, StringView domain, StringView localeTag, Dali::String& outString);
void SetLocalizedStringOverride(LocalizedStringLocaleOverrideFunc func);   // overload; old one stays

// dali-adaptor — devel-api (new)
namespace Dali::DevelLocalization
{
// Wraps the platform service "(locale, string id) -> translated string".
DALI_ADAPTOR_API bool GetLocalizedString(StringView localeTag, StringView domain, StringView id, std::string& out);
DALI_ADAPTOR_API LayoutDirection::Type GetLocaleDirection(StringView localeTag); // exposes Locale::GetDirection
}
// dali-adaptor — TextAbstraction::FontClient (overloads; the existing ones keep the process locale)
FontId FindDefaultFont(Character charcode, PointSize26Dot6 size, bool preferColor, const std::string& language);
FontId FindFallbackFont(Character charcode, const FontDescription& preferred, PointSize26Dot6 size,
                        bool preferColor, const std::string& language);
```

API 위치(공개 `View` 메서드 vs `UiScalePolicy`처럼 `extension-api` 자유함수, `extension-api/view.h:432`)는 열린 질문으로 둡니다(6.3).

### 5.3 데이터

```cpp
// LocaleId: process-wide interned, normalized tag (uint16_t). Tags are few; ids are never freed.
//   explicit side : 0 = INHERIT
//   effective side: 0 = APPLICATION  (resolved to the adaptor's process locale at the point of use)
// ViewDataImpl (internal; ABI-safe per view-impl.h:1205)
LocaleId mExplicitLocale{INHERIT};
LocaleId mEffectiveLocale{APPLICATION}; // valid only while on scene; also the "last notified" value
// LocaleRegistry (internal singleton)
uint32_t                    mOverrideCount;  // views with an explicit locale + windows with a window locale
std::vector<WindowLocale>   mWindowLocales;  // { WeakHandle<Window>, LocaleId }, non-default only
```

`APPLICATION`을 별도 sentinel로 두는 이유: 시스템 locale이 바뀌어도 View에 저장된 값은 바뀌지 않으므로 **트리 순회가 필요 없습니다**. 그 경우의 갱신은 지금처럼 `Adaptor::LocaleChangedSignal`에 연결된 기존 경로가 처리합니다(I4).

### 5.4 해석 규칙

```cpp
LocaleId ViewDataImpl::GetEffectiveLocaleId() const
{
  if(LocaleRegistry::OverrideCount() == 0) return APPLICATION; // fast path: today's behaviour (I4)
  if(IsOnScene())                          return mEffectiveLocale; // kept current by the events in 5.5
  return ResolveOffScene();                // I6: no cache; nearest explicit ancestor (non-View actors are
}                                          // transparent) else APPLICATION — an off-scene tree has no window
```

순서: 자기 명시값 → 조상 View의 명시값(중간의 Layer 등 non-View actor는 투명하게 통과) → 윈도우 기본값 → 애플리케이션 locale. effective scale은 non-View 부모에서 멈추지만(`view-data-impl.cpp:6566-6574`), locale은 배치 경계와 무관하므로 통과시키는 편이 자연스럽습니다(Layer 하나 끼었다고 언어가 바뀌면 안 됨).

### 5.5 변경 전파

| 이벤트 | 처리 | 비용 |
|---|---|---|
| E1 on-scene View의 `SetLocale` | 그 View부터 pre-order walk(Actor 자식 기준), 자식 값 = 부모 값, **명시 locale View에서 prune**. 값이 바뀐 View마다 ① `mEffectiveLocale` 갱신 ② `LocaleChangedSignal` ③ 그 View의 binding만 재번역 ④ 텍스트 View는 `InvalidateFontData()` + `InvalidateMeasure()` | 영향받는 subtree 크기, 드문 이벤트 |
| E2 `SetWindowLocale` | 윈도우 root layer부터 같은 walk | 윈도우 트리 크기 |
| E3 reparent / scene 연결 | 기존 scene-connection 경로에서 View마다: 명시값 또는 가장 가까운 조상 View의 `mEffectiveLocale`(pre-order라 이미 최신, `actor-parent-impl.cpp:610-636`) 또는 윈도우/APPLICATION → 이전 값과 다르면 ①–④ | View당 O(1)(+중간 non-View 수) |
| E4 애플리케이션 locale 변경 | 저장값 불변(APPLICATION sentinel). 기존 전역 경로(`LabelImpl::OnLocaleChanged`, `RefreshBindings`) 그대로. `LocaleChangedSignal` 연결이 있는 View에만 알리는 walk(명시/윈도우 locale에서 prune) | 연결 수가 0이면 0 |
| E5 off-scene View의 `SetLocale` | 명시값만 저장. 통지는 E3에서 | O(1) |
| E6 View/윈도우 소멸 | `mOverrideCount` 감소, 윈도우 항목 제거 | O(1) |

방향 변경 때와 같은 원리(명시값 경계에서 prune, 실제로 바뀐 노드만 통지)이며, I5를 따릅니다.

### 5.6 번역 (시스템 API 전제 반영)

- `ApplyBinding(target, info)`(`ui-localization-manager-impl.cpp:579-607`)에서 target이 View면 effective locale로 조회합니다.
- 조회 순서:
  1. bypass → resourceId (현행)
  2. effective = `APPLICATION` → **현행 경로 그대로**(기존 override → `dgettext`)
  3. 명시 locale → 새 locale override(설정 시) → `DevelLocalization::GetLocalizedString(locale, domain, id)`(시스템 API) → 실패 시 resourceId(현행 gettext의 miss 의미와 동일, `impl.cpp:223-226`)
- 기존 `LocalizedStringOverrideFunc`(locale 인자 없음)는 3번 경로에서 호출하지 않습니다. 호출하면 어떤 언어 문자열을 돌려줘야 하는지 알 수 없기 때문입니다.
- 재번역 범위: E1–E3 walk에서 값이 바뀐 View의 binding만 refresh합니다. 현재는 `RefreshBindings()`가 전체를 돌지만(`impl.cpp:639-679`), `mBindings`가 `RefObject*` key라서(`impl.h:273`) View별 refresh는 O(1) 조회입니다.
- 전제의 빈틈: 시스템 API가 `(locale, id)`만 받으면 **복수형**(`GetLocalizedPluralString`, `dngettext`)은 명시 locale에서 지원할 수 없습니다. `(locale, id, pluralId, n)` 형태가 필요한지 플랫폼과 확인해야 합니다. domain(패키지) 인자를 받는지도 확인이 필요합니다.

### 5.7 텍스트 렌더링 (별도 단계, 텍스트 담당자 승인 필요 — I9)

| 항목 | 변경 |
|---|---|
| 언어 공급 | 텍스트 컨트롤러가 모델 구성 시 owner View의 effective locale을 읽고, 적용한 `LocaleId`를 기억 |
| Shaping | effective ≠ APPLICATION이면 기존 `ShapeWithLanguage` 사용(adaptor 변경 없음) |
| Line break | `MultilanguageSupport`의 단일 `mLocale` 대신 호출 단위 locale을 `UpdateLineBreakInfoByLocale`에 전달 |
| Font fallback | adaptor 오버로드(5.2)로 `FC_LANG`을 인자로 받음, FontClient·`MultilanguageSupport` 캐시 key에 언어 추가 |
| Hyphenation | 언어 전달(현재는 프로세스 locale조차 반영 안 되는 기존 한계 — 고칠지 별도 결정) |
| Async | 요청 파라미터에 locale 문자열을 값으로 실어 보냄(I7) |
| `LayoutDirectionMode::LOCALE` | root layer 방향 대신 effective locale의 방향을 쓸지 결정 필요(의미 변경) |

### 5.8 방향(LayoutDirection) 연동

- 기본은 **연동하지 않습니다**. locale과 방향은 별개 속성으로 둡니다.
- 윈도우 locale로 방향까지 바꾸려면 adaptor의 `SetRootLayoutDirection`이 애플리케이션 locale 변경 때 모든 윈도우 root layer 방향을 덮어쓰는 문제(`adaptor-impl.cpp:1628-1636`)를 먼저 풀어야 합니다. 대안은 root layer 대신 윈도우의 최상위 View에 명시 방향을 주는 것입니다(명시 방향 자식에서 core push-down이 멈추므로 덮어써지지 않음, `actor-parent-impl.cpp:695-713`).

### 5.9 비용

| 상황 | 비용 |
|---|---|
| override 0개(대부분의 앱) | `GetEffectiveLocaleId()` = 카운터 비교 1회, walk 없음, 기존 전역 경로 그대로 |
| View당 메모리 | `ViewDataImpl`에 약 4바이트(`LocaleId` 2개). signal 객체는 지연 할당 |
| 명시 locale 설정(on-scene) | 영향받는 subtree 1회 순회 |
| scene 연결 | override가 있을 때만 View당 O(1) |
| off-scene 조회 | O(depth) |
| 텍스트 캐시 | 사용된 언어 수에 비례(언어 key 추가) |
