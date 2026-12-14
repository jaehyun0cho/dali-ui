<!-- Code-level verification: WPF, WinUI 3, Qt Widgets/Quick Controls, Chromium Blink, GTK 4, .NET MAUI, SwiftUI/UIKit (docs only). Final report of a research subagent, 2026-12-03. Extracted verbatim from agent-a7e547241476bd171.jsonl; scratchpad paths rewritten to /home/jae/ai/locale-subtree-review. -->

## 플랫폼별 프로세스·서브트리 locale 지원 코드 검증 보고서 (2026-12-03)

**방법:** 각 repo의 기본 브랜치를 `git ls-remote`로 SHA에 고정했습니다. 그 SHA의 raw 파일을 저장한 뒤 저장본에서 `grep -n`/`sed -n`으로 확인했습니다. 아래 줄 번호는 모두 저장본 기준입니다.
- **WinUI 3:** 런타임 소스(`dxaml/xcp/...`, 예: `core/core/elements/framework.cpp`, `core/text/TextBlock/TextBlock.cpp`)가 repo에 공개되어 있어 코드로 검증했습니다. 다만 DirectWrite, MUI, Windows.Globalization 내부는 OS 비공개라 검증하지 못했습니다.
- **SwiftUI/UIKit:** Apple 문서 JSON(`developer.apple.com/tutorials/data/documentation/<page>.json`)만 근거로 썼습니다. 이 행은 모두 **docs-level, not code-verified**입니다.

| key | repo (branch) | SHA |
|---|---|---|
| wpf | dotnet/wpf (main) | 4d8df4924e8be3d2279e022346649e8f862166ab |
| winui | microsoft/microsoft-ui-xaml (main) | f8f09309fdb93447446a4da146d0ee984d03ca23 |
| qtbase | qt/qtbase (dev) | 32c4977ea4e778a92509f4c60e310ec2cd33eb37 |
| qtdecl | qt/qtdeclarative (dev) | 86e891fb229a546766aa81c60672e814d1473078 |
| chromium | chromium/chromium (main) | e6b006c848a9624091335811191aa716aa94cfd1 |
| gtk | GNOME/gtk (main, gitlab) | 462faf1f709f8b4381409f763ea9ffd432080ef2 |
| maui | dotnet/maui (main) | 370d60a8ec59e09d45fac7893d155bfc0687cb79 |

경로 약어: `W/` = `src/Microsoft.DotNet.Wpf/src/`, `B/` = `third_party/blink/renderer/`

---

### 1. WPF — wpf@4d8df492

**Q1 — 가능합니다.**
- 요소마다 DP `FrameworkElement.Language`(XmlLanguage)를 가지며, XAML의 `xml:lang`이 이 속성에 매핑됩니다.
  - `[XmlLangProperty("Language")]` (W/PresentationFramework/System/Windows/FrameworkElement.cs:91)

**Q2 — 상속 가능, override 가능**
- 등록 (FrameworkElement.cs:3171-3173). FrameworkContentElement(Run 등)도 같은 메타데이터로 AddOwner 합니다 (FrameworkContentElement.cs:851-856).
```
new FrameworkPropertyMetadata(
        XmlLanguage.GetLanguage("en-US"),
        FrameworkPropertyMetadataOptions.Inherits | FrameworkPropertyMetadataOptions.AffectsMeasure));
```
- **저장 방식은 하이브리드입니다.**
  - Inherited가 아닌 값(로컬, 스타일, coerce, animate)이 들어온 노드는 `SetIsSelfInheritanceParent();`가 됩니다 (W/WindowsBase/System/Windows/DependencyObject.cs:3183-3189). 이때 부모의 상속값 전부를 자기 store로 병합합니다 (`MergeInheritableProperties`, 2982-3016).
  - 그 밖의 노드는 상속값을 저장하지 않습니다: `else if (!IsSelfInheritanceParent)` → `unsetValue = true;` (1488-1491).
  - 대신 읽을 때 가장 가까운 SelfInheritanceParent 조상을 한 번 조회합니다: `DependencyObject inheritanceParent = InheritanceParent;` … `entryIndex = inheritanceParent.LookupEntry(dp.GlobalIndex);` (236-247)
- **전파는 값 변경 시 즉시(eager) 트리 워크입니다.**
  - 시작: `TreeWalkHelper.InvalidateOnInheritablePropertyChange(this, null, info, true);` (FrameworkElement.cs:2175)
  - `DescendentsWalker`가 `TreeWalkPriority.LogicalTree` 순서로 돕니다 (TreeWalkHelper.cs:918-919).
  - 각 자손에 `d.UpdateEffectiveValue(... OperationType.Inherit)`를 호출합니다 (1052-1060). 조건은 `if (BaseValueSourceInternal.Inherited >= oldEntry.BaseValueSourceInternal)`이며 (1004), 로컬 값이 있는 자손에서 멈춥니다.
  - 값이 바뀌지 않으면 그 아래로 내려가지 않습니다 (`if (continueWalk)`, DescendentsWalker.cs:420-424).
- **재부모화:** `TreeWalkHelper.InvalidateOnTreeChange(this, null, parent, (newParent != null));` (FrameworkElement.cs:2496)
- **레이아웃 무효화:** AffectsMeasure 때문에 값이 바뀐 요소마다 `InvalidateMeasure();`가 불립니다 (FrameworkElement.cs:2234-2242).

**Q3 — 동작별 locale 출처**
- **(a) 번역: 서브트리 locale을 따르지 않습니다.**
  - `stream = this.ResourceManager.GetStream(name, CultureInfo.CurrentUICulture);` (W/PresentationCore/MS/internal/Resources/ResourceManagerWrapper.cs:49)
- **(b) 숫자/날짜: Binding만 Language를 따릅니다.**
  - ConverterCulture를 지정하지 않으면 `_culture = ((XmlLanguage) target.GetValue(FrameworkElement.LanguageProperty)).GetSpecificCulture();`입니다 (W/PresentationFramework/System/Windows/Data/BindingExpressionBase.cs:1278).
  - Language가 바뀌면 `InvalidateCulture(); TransferValue();` (BindingExpression.cs:2643-2647).
  - 숫자 치환(digit)의 기본값은 Language가 아닙니다. FrameworkElement가 `NumberCultureSource.User`로 override 하고 (FrameworkElement.cs:2382), `case NumberCultureSource.User: return CultureInfo.CurrentCulture;`입니다 (W/PresentationCore/MS/internal/TextFormatting/LineServicesCallbacks.cs:1545-1546). `Text`로 지정했을 때만 run culture를 씁니다 (1542-1543).
- **(c) 텍스트: Language를 따릅니다.**
  - run culture: `_cultureInfo = DynamicPropertyReader.GetCultureInfo(target);` (W/PresentationFramework/MS/Internal/Text/TextProperties.cs:207) ← `element.GetValue(FrameworkElement.LanguageProperty)` (DynamicPropertyReader.cs:301-304)
  - 폰트 fallback (composite font family map): `CultureInfo culture = textRunProperties.CultureInfo;` (W/PresentationCore/MS/internal/Shaping/TypefaceMap.cs:88) → `_fontInfo.GetFamilyMapsOfLanguage(XmlLanguage.GetLanguage(culture.IetfLanguageTag))` (Shaping/CompositeFontFamily.cs:291)
  - GlyphRun language: `XmlLanguage.GetLanguage(CultureMapper.GetSpecificCulture(_properties.CultureInfo).IetfLanguageTag)` (TextFormatting/TextShapeableCharacters.cs:173)
  - 하이픈: `lexicalService.AnalyzeText(rawText, rawText.Length, textCulture)` (TextFormatting/FullTextState.cs:526-529) → `NlHyphenate(..., textCulture.LCID ...)` (W/PresentationFramework/System/Windows/Documents/NaturalLanguageHyphenator.cs:126-131)
    - TextBlock에서는 `IsHyphenationEnabled`일 때만 동작합니다 (TextBlock.cs:3036-3040).
    - repo 트리에 있는 사전은 `PresentationFramework/Resources/Hyphenation/Hyphen_en.*`뿐입니다.
  - LineServices의 일반 줄바꿈이 culture에 의존하는지는 검증하지 못했습니다.
- **(d) 방향: 별개입니다.**
  - 별도 상속 DP입니다: `System.Windows.FlowDirection.LeftToRight` + `Inherits | AffectsParentArrange` (FrameworkElement.cs:3629-3631).
  - FrameworkElement.cs 안에서 LanguageProperty를 참조하는 곳은 3166-3182뿐입니다(grep). 따라서 Language로부터 방향을 유도하지 않습니다.
- **(e) 변경 반영:** AffectsMeasure + 트리 워크 + Binding 재전송 (위 참조)

**Q4 — 기본값**
- 시스템 culture가 아니라 하드코딩된 `XmlLanguage.GetLanguage("en-US")`입니다 (FrameworkElement.cs:3172).
- 인식할 수 없는 태그는 `return System.Windows.Markup.TypeConverterHelper.InvariantEnglishUS;`로 처리됩니다 (DynamicPropertyReader.cs:307-308).

### 2. WinUI 3 — winui@f8f09309

**Q1 — 가능합니다.** 요소마다 `FrameworkElement.Language`(BCP-47 string)를 가집니다.

**Q2 — 상속 가능, override 가능**
- 모델 선언 (dxaml/xcp/tools/XCPTypesAutoGen/XamlOM/Model/Microsoft.UI.Xaml.cs:1536-1541):
```
[PropertyFlags(IsInStorageGroup = true, IsValueInherited = true)]
…
[OffsetFieldName("m_pTextFormatting")]
[StorageGroupNames("EnsureTextFormatting", "TextFormatting", "m_strLanguageString")]
public Windows.Foundation.String Language
```
  - AffectsMeasure 플래그가 없습니다. 비교하면 FlowDirection 선언(1780)에는 `AffectsMeasure = true`가 있습니다.
- **저장:** 요소별로 lazily 할당되는 `TextFormatting` 객체 안에 둡니다. 필드는 `m_strLanguageString`, resolved 문자열, resolved list 문자열입니다 (dxaml/xcp/core/text/common/TextFormatting.cpp:25-27).
- **전파: 지연 pull + 전역 세대 카운터입니다.**
  - 상속 속성이 바뀔 때 `core->m_cInheritedPropGenerationCounter++;` (core/core/elements/depends.cpp:2725). SetParent에서도 같은 증가가 일어납니다 (2273).
  - 이 증가로 모든 캐시가 stale이 됩니다. 판정: `return m_cGenerationCounter != *m_pCoreInheritedPropGenerationCounter;` (core/inc/InheritedProperties.h:224-226)
  - 읽을 때 `(*ppTextFormatting)->IsOld()`이고 로컬 값이 없으면 `PullInheritedTextFormatting()`을 호출합니다 (depends.cpp:3242-3250).
  - 부모 체인에서 TextFormatting을 가진 조상을 찾고, 없으면 `GetDefaultTextFormatting`을 씁니다 (3276-3316).
  - 실제 pull: `if (IsPropertyDefaultByIndex(KnownPropertyIndex::FrameworkElement_Language))` → `SetLanguageString(pParentTextFormatting->m_strLanguageString)` (framework.cpp:544-549)
- **변경 알림만 eager입니다.**
  - `MarkInheritedPropertyDirty(pDP, &value)` (components/DependencyObject/PropertySystem.cpp:1953-1956)
  - 자식에게 재귀하며, 자식이 로컬 값을 가지면 그 아래로 내려가지 않습니다: `if (!pCorrespondingDp || childUIE->IsPropertyDefault(pCorrespondingDp))` → `NotifyPropertyChanged`, 재귀 (core/core/elements/uielement.cpp:14627-14641)
- **로컬로 설정할 때:** `ValidateXmlLanguage` (framework.cpp:195) → `ResolveLanguageString`/`ResolveLanguageListString` (271-274)
- **레이아웃 무효화 (TextBlock):** Language가 직접 바뀌든 상속으로 바뀌든 `m_isDWriteTextLayoutDirty = TRUE;` + `InvalidateContent()`가 됩니다 (core/text/TextBlock/TextBlock.cpp:504-508, 2043-2052). `InvalidateContent()`는 `InvalidateMeasure(); InvalidateRender();`를 부릅니다 (2304-2316).

**Q3 — 동작별 locale 출처**
- **(a) x:Uid/MRT 번역: 요소 Language와 무관합니다.**
  - 앱에 ResourceContext가 하나뿐입니다: `m_appResourceManager->CreateResourceContext(m_appResourceContext...)` (components/mrt/ModernResourceProvider.cpp:188-190)
  - Language qualifier는 "first element of Windows.Globalization.ApplicationLanguages.Languages"입니다 (465-468, 482-488).
  - 조회할 때 `resourceContext = m_appResourceContext;`를 씁니다 (628, 744).
- **(b) 숫자/날짜: 컨트롤마다 다릅니다.**
  - CalendarView는 Language를 따릅니다. `get_Language`를 ApplicationLanguages 목록 앞에 붙여 Calendar/DateTimeFormatter를 만들고, Language가 바뀌면 다시 만듭니다 (dxaml/xcp/dxaml/lib/CalendarView_Partial.cpp:231-235, 906-913).
  - DatePicker는 따르지 않습니다. 기본 `Windows.Globalization.Calendar`의 `get_Languages`를 씁니다 (DatePicker_Partial.cpp:1564-1574).
  - 숫자 치환은 Language를 따릅니다: `GetNumberSubstitution(pTextFormatting->m_strLanguageString, ...)` (TextBlock.cpp:3055)
- **(c) 텍스트: Language를 DirectWrite에 넘깁니다.**
  - `TextAnalysis_SetLocaleNameList(pTextFormat.Get(), pTextFormatting->GetResolvedLanguageListStringNoRef()...)` (TextBlock.cpp:1264)
  - `m_pTextLayout->SetLocaleName(pTextFormatting->m_strLanguageString.GetBuffer(), textRange)` (1287)
  - list 문자열은 `Mui_GetFontFallbackLanguageList(...)`의 결과로, 폰트 fallback 언어 목록입니다 (TextFormatting.cpp:322).
  - LineServices 경로: `GetGlyphs(..., pTextRun->GetProperties()->GetCultureInfo().GetBuffer(), ...)` (core/text/RichTextServices/TextFormatter/lineservicescallbacks.cpp:1266-1273)
  - DWrite 안에서 이 값이 줄바꿈/fallback에 어떻게 쓰이는지와 하이픈 처리는 검증하지 못했습니다.
- **(d) 방향: 별개입니다.**
  - FlowDirection은 같은 storage group 안의 별도 상속 속성이고 pull도 따로 합니다 (framework.cpp:558). 기본값은 LTR입니다 (TextFormatting.cpp:153).
  - MRT의 LayoutDirection qualifier는 앱 언어에서 유도되지만 (ModernResourceProvider.cpp:498-514), 리소스 선택에만 쓰입니다.

**Q4 — 기본값**
- `ApplicationLanguages.Languages[0]`, 실패하면 `"en-US"`입니다 (core/text/RichTextServices/xcp/PALFontAndScriptServices.cpp:133, 151-153, 162-164; TextFormatting.cpp:150).

### 3. Qt Widgets — qtbase@32c4977e

**Q1 — 가능합니다.** 단, 아래 Q3(c)처럼 텍스트 렌더링은 프로세스 locale을 씁니다.

**Q2 — 상속 가능, override 가능**
- **저장:** 모든 위젯에 `QLocale locale;` 필드가 있습니다 (src/widgets/kernel/qwidget_p.h:712). 명시적으로 설정했는지는 `Qt::WA_SetLocale`로 표시합니다.
- **전파: eager push-down입니다** (qwidget.cpp:5918-5934).
```
    locale = loc;
…
            if (w->testAttribute(Qt::WA_SetLocale))
                continue;
            if (w->isWindow() && !w->testAttribute(Qt::WA_WindowPropagation))
                continue;
            w->d_func()->setLocale_helper(loc, forceUpdate);
…
    QEvent e(QEvent::LocaleChange);
```
- **unset/재부모화:**
  - unset: `setLocale_helper(!parent || (q->isWindow() && !q->testAttribute(Qt::WA_WindowPropagation)) ? QLocale() : parent->locale());` (5958-5959)
  - setParent: `d->resolveLocale();` (10832)
- **시스템 locale이 바뀔 때 (Windows 제외):** WA_SetLocale이 없는 top-level에 `w->d_func()->setLocale_helper(QLocale(), true);` (qapplication.cpp:1710-1717)

**Q3 — 동작별 locale 출처**
- **(a) 번역: 앱 전역입니다.**
  - `d->translators.prepend(translationFile);` (src/corelib/kernel/qcoreapplication.cpp:2251)
  - `translate()`는 이 목록을 순회합니다 (2368-2375).
- **(b) 숫자/날짜: 위젯 locale을 따릅니다.**
  - QSpinBox: `QLocale loc = locale();` (src/widgets/widgets/qspinbox.cpp:489)
  - QDateTimeEdit: `return locale().toString(dateTime, d->displayFormat, d->calendar);` (qdatetimeedit.cpp:1345)
  - LocaleChange를 받으면 `d->updateEdit();` (qabstractspinbox.cpp:823-824; qdatetimeedit.cpp:1122-1123)
- **(c) 텍스트: 위젯 locale을 따르지 않습니다.**
  - HarfBuzz 언어 = 프로세스 기본 locale: `const QByteArray localeBcp47 = QLocale().bcp47Name().toUtf8();` (src/gui/text/qtextengine.cpp:1633-1639). qtextengine.cpp에서 QLocale을 참조하는 곳은 이 한 곳뿐입니다.
  - Han fallback은 fontconfig 시스템 언어를 씁니다: "If script is Common or Han … attach system default language set" → `FcDefaultSubstitute(dummy)` → `FcPatternAddString(pattern, FC_LANG, lang)` (src/gui/text/unix/qfontconfigdatabase.cpp:857-868)
  - 하이픈 엔진이 없습니다. qtextengine.cpp에서 'hyphen'은 soft hyphen 처리(1336-1340)에만 나옵니다.
- **(d) 방향: 별개입니다.**
  - setParent에서 `d->resolveLayoutDirection();`와 `d->resolveLocale();`가 따로 호출됩니다 (qwidget.cpp:10831-10832).
  - 앱 기본 방향은 번역 문자열로 정합니다: `QGuiApplication::tr("QT_LAYOUT_DIRECTION", ...) == "RTL"_L1` (src/gui/kernel/qguiapplication.cpp:218-224, 4307-4309).
- **(e) 변경 반영:** `QEvent::LocaleChange` → `changeEvent` (qwidget.cpp:9229). 레이아웃 반영은 각 위젯 구현이 맡습니다.

**Q4 — 기본값**
- `QLocale()` = `d = *defaultLocalePrivate;` (src/corelib/text/qlocale.cpp:1201-1208)
- 문서 주석: "Sets the global default locale" / "If this function is not called, the system's locale is used." (1410, 1413)

### 4. Qt Quick / Quick Controls — qtdecl@86e891fb

**Q1 — 가능합니다.** Control, ApplicationWindow, Popup 각각이 `locale`을 가집니다.

**Q2 — 상속 가능, override 가능 (Control에만)**
- **저장:** Control마다 `bool hasLocale = false;`와 `QLocale locale;`를 가집니다 (src/quicktemplates/qquickcontrol_p_p.h:197, 211).
- **전파: eager push-down이며, Control이 아닌 Item은 통과만 합니다** (qquickcontrol.cpp:660-664).
```
        if (QQuickControl *control = qobject_cast<QQuickControl *>(child))
            QQuickControlPrivate::get(control)->updateLocale(l, false);
        else
            updateLocaleRecur(child, l);
```
- 명시적으로 설정된 값은 덮어쓰지 않습니다: `if (!e && hasLocale) return;` (644-645)
- **재부모화/scene 변경:** `if (!d->hasLocale) d->updateLocale(QQuickControlPrivate::calcLocale(d->parentItem), false);` (982-983)
  - `calcLocale`의 탐색 순서는 가장 가까운 Control 조상 → `QQuickApplicationWindow::locale()` → `QLocale()`입니다 (595-606).
- **Popup:** 창이 바뀔 때 `p->updateLocale(appWindow->locale(), false);` (qquickpopup.cpp:1185-1186)
  - qquickpopup.cpp에서 updateLocale/calcLocale 호출은 이 한 곳뿐입니다(grep). 따라서 코드상 Popup은 논리적 부모 Control이 아니라 창의 locale을 이어받습니다.
  - ApplicationWindow::setLocale은 contentItem 하위와 모든 popup에 값을 밀어 넣습니다 (qquickapplicationwindow.cpp:684-690).
- **일반 QQuickItem/Text에는 locale이 없습니다.**
  - src/quick/items/qquicktext.cpp에서 'locale'은 0건이며, QTextLayout을 씁니다 (240).
  - QQuickItem은 `QEvent::LocaleChange`를 자식에게 전달만 합니다 (qquickitem.cpp:9542-9546).

**Q3 — 동작별 locale 출처**
- **(a) 번역: 앱 전역입니다.** `qsTr` → `QCoreApplication::translate(...)` (src/qml/qml/qqmlbuiltinfunctions.cpp:2357, 2576)
- **(b) 숫자: Control locale을 따릅니다.** SpinBox `text = locale.toString(val);` (qquickspinbox.cpp:185)
- **(c) 텍스트: Control locale을 따르지 않습니다.** QTextLayout을 거쳐 3장의 qtextengine.cpp:1633-1639, 즉 `QLocale()`을 씁니다.
- **(d) 방향: 별개입니다.** "As of Qt 6.2, the \l locale property no longer affects this property." (mirrored 속성, qquickcontrol.cpp:1372)
- **(e) 변경 반영:** `q->localeChange(l, old);` … `emit q->localeChanged();` (651-653)

**Q4 — 기본값**
- 문서 주석: "The default locale depends on the system environment. You can set the default locale by calling QLocale::setDefault(), before loading any QML." (qquickapplicationwindow.cpp:663-664)
- resetLocale은 `setLocale(QLocale());`입니다 (697).

### 5. Chromium/Blink — chromium@e6b006c8

**Q1 — 가능합니다.** 요소마다 `lang`을 가지며, 문서/프레임별로도 다릅니다.

**Q2 — 경로가 두 개입니다.**
- **(i) 렌더링용: CSS 상속 속성 `-webkit-locale`**
  - lang과 xml:lang은 presentation attribute입니다 (B/core/html/html_element.cc:387-389). 이것이 `MapLanguageAttributeToLocale`로 갑니다 (486-491, xml:lang 우선).
  - 매핑: `AddPropertyToPresentationAttributeStyle(style, CSSPropertyID::kWebkitLocale,` (B/core/dom/element.cc:13278). 빈 문자열이면 `CSSValueID::kAuto`입니다 (13301-13302).
  - 속성 정의 (B/core/css/css_properties.json5:1988-1994): `name: "-webkit-locale",` … `inherited: true,` `font: true,` … `stored_on_extra_field: ["font"],`
  - 적용: `state.GetFontBuilder().SetLocale(LayoutLocale::Get(...))` (B/core/css/properties/longhands/longhands_custom.cc:11582-11583) → `font_description_.SetLocale(std::move(locale));` (B/core/css/resolver/font_builder.cc:153)
  - **저장:** 스타일이 계산된 요소마다 ComputedStyle의 FontDescription에 들어갑니다: `scoped_refptr<const LayoutLocale> locale_;` (B/platform/fonts/font_description.h:521)
  - **전파:** 스타일 재계산 때 CSS 상속으로 내려갑니다.
    - 속성이 바뀌면 `SetPresentationAttributeStyleIsDirty(true);` + `SetNeedsStyleRecalc(kLocalStyleChange, …)` (element.cc:4030-4032)
    - 상속 데이터가 달라지면 `return change.EnsureAtLeast(StyleRecalcChange::kRecalcChildren);` (5951-5952)
- **(ii) `:lang()`/폼 컨트롤용: 지연 조상 탐색**
  - `Element::ComputeInheritedLanguage()` (element.cc:11133-11161): xml:lang → lang → `value = document->ContentLanguage();` 순서로, `n = n->ParentOrShadowHostNode();`를 따라 올라갑니다 (shadow host 경계 통과).
  - lang이 바뀌면 `LangAttributeChanged()`가 자체 lang이 없는 자손을 재귀하며 `SetNeedsStyleRecalc(kSubtreeStyleChange, …)`와 `PseudoStateChanged(CSSSelector::kPseudoLang)`를 호출합니다 (8572-8583).

**Q3 — 동작별 locale 출처**
- **(a) UA 문자열: 요소 lang을 무시합니다.**
  - `// FIXME: Returns a string localized for this locale.` / `return Platform::Current()->QueryLocalizedString(resource_id);` (B/platform/text/platform_locale.cc:206-207)
- **(b) 숫자/날짜: lang을 따릅니다.**
  - `GetElement().GetLocale().ConvertToLocalizedNumber(proposed_value)` (B/core/html/forms/number_input_type.cc:349)
  - `GetLocale()` = `GetDocument().GetCachedLocale(ComputeInheritedLanguage())` (element.cc:11164-11165)
- **(c) 텍스트: lang을 따릅니다.**
  - 폰트 fallback (Windows/Android): `LayoutLocale::LocaleForHan(content_locale)`가 최우선이고, 그다음 content locale 또는 기본값입니다 (B/platform/fonts/font_cache.cc:363-375). 호출 위치(font_cache_skia.cc:111-115)는 `#if BUILDFLAG(IS_ANDROID) || BUILDFLAG(IS_WIN)` 안에 있습니다.
  - 폰트 fallback (Linux): `font_description.LocaleOrDefault().Ascii().c_str()` (B/platform/fonts/linux/font_cache_linux.cc:118)
  - Han 판별: content locale이 Han을 판별할 수 있으면 그것을 쓰고, 아니면 accept-languages → 기본 → 시스템 순입니다 (B/platform/text/layout_locale.cc:256-287).
  - 셰이핑: `return font_description.LocaleOrDefault().HarfbuzzLanguage();` (B/platform/fonts/shaping/harfbuzz_shaper.cc:877, font-language-override가 없을 때)
  - 줄바꿈: `break_iterator_.SetLocale(font_description.Locale());` (B/core/layout/inline/line_breaker.cc:4705)
  - 하이픈: `return locale->GetHyphenation();` (B/core/style/computed_style.cc:1810-1811)
  - text-transform: `CaseMap case_map(locale ? locale->CaseMapLocale() : CaseMap::Locale());` (1997-1998)
- **(d) 방향: 별개입니다.**
  - `dir`이 `CSSPropertyID::kDirection`으로 매핑됩니다 (html_element.cc:478-480).
  - lang 매핑은 kWebkitLocale만 추가합니다 (element.cc:13272-13303).
- **(e) 변경 반영:** style recalc (Q2 참조). 폰트 변경 뒤 layout 무효화 경로는 추적하지 않았습니다.

**Q4 — 기본값**
- 문서 루트: `LayoutLocale::Get(GetDocument().ContentLanguage())` (B/core/css/resolver/style_resolver.cc:2662-2663). ContentLanguage가 null이면 nullptr입니다 (layout_locale.cc:324-325).
- 소비 측은 `LocaleOrDefault()` → `GetDefault()` = `DefaultLanguage()`, 그것도 비어 있으면 `"en"`입니다 (font_description.h:300-301; layout_locale.h:41-43; layout_locale.cc:334-340).
- `DefaultLanguage()`는 override가 있으면 그것, 없으면 `PlatformLanguage()`입니다 (B/platform/language.cc:94-99).

### 6. GTK 4 — gtk@462faf1f

**Q1 — 위젯 속성으로는 불가능합니다.**
- 위젯의 PangoContext를 만들 때 프로세스 기본 언어를 넣습니다: `pango_context_set_language (context, gtk_get_default_language ());` (gtk/gtkwidget.c:7065)
- `gtk_get_default_language`는 `return pango_language_get_default ();`이고, 문서에 "The default language is derived from the current locale."라고 되어 있습니다 (gtk/gtkmain.c:157-158, 168-171).
- 텍스트 범위 단위로만 지정할 수 있습니다: GtkTextTag `"language"` (gtk/gtktexttag.c:417, 1767-1769) → `insert_attr = pango_attr_language_new (language);` (gtk/gtktextlayout.c:2067)

**Q2 — 상속도 저장소도 없습니다.**
- gtkwidget.c에서 language를 설정하는 코드는 7065 한 곳뿐입니다. `gtk_widget_update_pango_context` 범위(6839-6935)에는 language가 0건입니다.
- context는 위젯별로 qdata에 캐시됩니다 (6810-6818).
- 앱이 이 context에 Pango API로 언어를 직접 넣는 방법은 가능할 것으로 보이지만 추론일 뿐이며, 상속이나 무효화 기제는 없습니다.

**Q3 — 동작별 locale 출처**
- **(a) 번역: 프로세스 gettext입니다.** `s = g_dpgettext2 (domain, context, text);` / `s = g_dgettext (domain, text);` (gtk/gtkbuilderparser.c:1974-1976)
- **(b) 숫자/날짜:** 위젯 단위 locale 객체가 없습니다. 실제 포맷 경로는 검증하지 못했습니다.
- **(c) 텍스트:** PangoContext의 언어(프로세스 기본) 또는 텍스트 범위 속성을 씁니다. Pango 내부는 검증하지 못했습니다.
- **(d) 방향:** 위젯별로 갖지만 상속되지 않습니다.
  - `if (priv->direction == GTK_TEXT_DIR_NONE) return gtk_default_direction;` (gtkwidget.c:7730-7731)
  - 전역 기본 방향은 locale 언어의 스크립트 방향에서 정합니다 (gtkmain.c:110-146).
- **(e) 변경 반영:** 해당 없음.

**Q4 — 기본값:** `pango_language_get_default()`

### 7. .NET MAUI — maui@370d60a8

**Q1 — 불가능합니다.**

**Q2 — 요소 단위 culture/language 속성이 없습니다.**
- VisualElement/Element/Label에서 'culture|language'를 grep하면 TypeConverter 매개변수와 InvariantCulture 파싱만 나옵니다 (src/Controls/src/Core/VisualElement/VisualElement.cs:277, 2706, 2727).

**Q3 — 동작별 locale 출처**
- **(a) 번역:** MAUI 코드에 해당 경로가 없습니다. 검증하지 못했습니다.
- **(b) 숫자/날짜: 스레드 culture입니다.**
  - Binding converter culture: `get { return _converterCulture ?? CultureInfo.CurrentUICulture; }` (src/Controls/src/Core/Binding.cs:92; TypedBinding.cs:52)
  - StringFormat: `value = string.Format(format, arg0);` (BindingBase.cs:190)
  - iOS: `s_locale = NSLocale.CurrentLocale;` (src/Core/src/Platform/iOS/Culture.cs:17-18)
- **(c) 텍스트:** 네이티브 컨트롤 쪽 처리는 검증하지 못했습니다.
- **(d) 방향: FlowDirection이 별도로 있습니다.**
  - 기본값 `FlowDirection.MatchParent` (VisualElement.cs:483)
  - 바뀌면 `PropagatePropertyChanged(VisualElement.FlowDirectionProperty.PropertyName)` (1908)
  - 최상위에서 MatchParent가 무엇으로 풀리는지는 검증하지 못했습니다.

**Q4 — 기본값:** 스레드 CurrentCulture/CurrentUICulture

### 8. SwiftUI / UIKit — docs-level, not code-verified

**SwiftUI**
- `EnvironmentValues.locale`: "The current locale that views should use." (iOS 13+)
  - https://developer.apple.com/documentation/swiftui/environmentvalues/locale
- EnvironmentValues 개요: "SwiftUI automatically sets or updates many environment values, like pixelLength, scenePhase, or locale, based on device characteristics, system state, or user settings." 그리고 "affects the environment for the view that you modify — including its descendants … but only up to the point where you apply a different environment modifier."
  - https://developer.apple.com/documentation/swiftui/environmentvalues
- `environment(_:_:)`: "This modifier affects the given view, as well as that view's descendant views."
  - https://developer.apple.com/documentation/swiftui/view/environment(_:_:)
- `typesettingLanguage(_:isEnabled:)` (iOS 17, View/Text): "…line height, line breaking and spacing will respect the script used for that language." / "Note: this language does not affect text localization."
  - https://developer.apple.com/documentation/swiftui/view/typesettinglanguage(_:isenabled:)
- `layoutDirection`은 별도 환경값입니다. locale에서 유도된다는 문서 내용은 없습니다.
  - https://developer.apple.com/documentation/swiftui/environmentvalues/layoutdirection
- 문서에 나오지 않는 것: 저장/전파 내부 구조, 그리고 `Text(LocalizedStringKey)` 조회가 환경의 locale을 쓰는지 여부. `Text` init 문서는 "When viewed in a Spanish locale…"라고만 씁니다.

**UIKit**
- UITraitCollection 문서의 멤버 목록에는 `locale`이 없습니다. `typesettingLanguage`(iOS 17, abstract 없음)와 `layoutDirection`만 있습니다.
  - https://developer.apple.com/documentation/uikit/uitraitcollection/typesettinglanguage-6i635
- UITraitEnvironment: "The trait system propagates values from the top of the view hierarchy downward… When you modify a trait at any level using trait overrides, that change affects the modified object and all of its descendants."
  - https://developer.apple.com/documentation/uikit/uitraitenvironment
- typesettingLanguage를 override 할 수 있는지는 받은 UITraitOverrides 문서에 나와 있지 않습니다.
- `semanticContentAttribute`: "…used to determine whether the view should be flipped…" (iOS 9)
  - https://developer.apple.com/documentation/uikit/uiview/semanticcontentattribute
- `effectiveUserInterfaceLayoutDirection`: "you can't assume that the value propagates through the view's subtree."
  - https://developer.apple.com/documentation/uikit/uiview/effectiveuserinterfacelayoutdirection

---

### 요약 표 (✔ = 서브트리 locale을 따름, ✘ = 프로세스/전역 값을 따름)

| | Q1 동시 다중 | Q2 저장 / 전파 | Q3a 번역 | Q3b 숫자·날짜 | Q3c 텍스트 | Q3d 방향 | Q3e 변경 반영 | Q4 기본 |
|---|---|---|---|---|---|---|---|---|
| WPF | ✔ 요소별 DP | 설정된 노드 + SelfInheritanceParent 캐시, 그 외는 1-hop 조회 / 변경 시 eager 트리 워크 | ✘ CurrentUICulture | Binding ✔ / 숫자 치환 기본 ✘(User) | fallback·GlyphRun·하이픈 ✔ | ✘ 별도 FlowDirection | AffectsMeasure + 워크 + Binding 재전송 | 하드코딩 "en-US" |
| WinUI 3 | ✔ | 요소별 lazy TextFormatting / 지연 pull + 전역 세대 카운터, 알림만 eager | ✘ 앱 단일 ResourceContext | CalendarView ✔ · DatePicker ✘ · 숫자 치환 ✔ | DWrite locale + fallback list ✔ (DWrite 내부 미검증) | ✘ 별도 FlowDirection | TextBlock InvalidateContent | ApplicationLanguages[0] → en-US |
| Qt Widgets | ✔ | 모든 위젯 필드 / eager push-down + LocaleChange | ✘ 전역 QTranslator | ✔ SpinBox/DateTimeEdit | ✘ HarfBuzz=QLocale(), fontconfig=시스템 | ✘ 별도 (앱 기본=번역 문자열) | LocaleChange 이벤트 | QLocale() (setDefault/시스템) |
| Qt Quick Controls | ✔ Control/Window/Popup | Control 필드 / eager push-down, 재부모화 시 calcLocale 상향 탐색, Popup은 창에서 | ✘ qsTr 전역 | ✔ Control (SpinBox) | ✘ Text=QLocale() | ✘ (6.2+) | localeChange/localeChanged | ApplicationWindow → QLocale() |
| Blink | ✔ | ComputedStyle FontDescription.locale_ / style recalc 상속; `:lang`·폼은 지연 조상 탐색 | ✘ UA 문자열=브라우저 | ✔ number input | ✔ fallback(Han)·셰이핑·줄바꿈·하이픈·text-transform | ✘ dir 별도 | kRecalcChildren / kSubtreeStyleChange | Content-Language → DefaultLanguage() → "en" |
| GTK 4 | ✘ (TextTag 범위만) | 없음 | ✘ gettext | 미검증 | 프로세스 기본 + 범위 attr | ✘ 위젯별·비상속, 전역 기본=locale | 해당 없음 | pango_language_get_default |
| .NET MAUI | ✘ | 없음 | 미검증 | ✘ CurrentUICulture/CurrentCulture | 미검증 | 별도 FlowDirection(MatchParent) | 해당 없음 | 스레드 culture |
| SwiftUI (docs) | ✔ env.locale | 자손에 적용, 다음 modifier까지 / 내부 미공개 | 문서 불명 | 문서 불명 | typesettingLanguage (iOS 17) | 별도 env.layoutDirection | 미문서 | 시스템·사용자 설정 |
| UIKit (docs) | ✘ view locale 없음 | trait 하향 전파 + traitOverrides | — | — | typesettingLanguage trait (iOS 17) | semanticContentAttribute / trait | trait 변경 | — |

### 검증하지 못한 항목
- WPF: LineServices 일반 줄바꿈이 culture에 의존하는지
- WinUI: DirectWrite/MUI 내부, 하이픈
- Qt: QUnicodeTools 줄바꿈 (qtextengine.cpp에 QLocale 참조가 없다는 것만 확인)
- Blink: 폰트 변경 뒤 layout 무효화 경로
- GTK: Pango 내부와 GtkLabel markup `lang`
- MAUI: 네이티브 핸들러의 텍스트 locale, 최상위 FlowDirection 해석
- SwiftUI/UIKit: 전부 (문서 근거만 있음)

### 저장 파일
- 전체 목록(절대경로)과 SHA 매핑: `/home/jae/ai/locale-subtree-review/evidence/ext/MANIFEST.txt` (138개 파일)
- 프레임워크별 루트이며, 아래에 repo 상대경로 구조를 그대로 유지했습니다:
  - `/home/jae/ai/locale-subtree-review/evidence/ext/wpf` (29)
  - `/home/jae/ai/locale-subtree-review/evidence/ext/winui` (26)
  - `/home/jae/ai/locale-subtree-review/evidence/ext/qtbase` (13)
  - `/home/jae/ai/locale-subtree-review/evidence/ext/qtdeclarative` (9)
  - `/home/jae/ai/locale-subtree-review/evidence/ext/chromium` (21)
  - `/home/jae/ai/locale-subtree-review/evidence/ext/gtk` (7)
  - `/home/jae/ai/locale-subtree-review/evidence/ext/maui` (12)
  - `/home/jae/ai/locale-subtree-review/evidence/ext/apple-docs` (21, Apple 문서 JSON)
- 같은 `ext/` 아래의 `android/`, `compose/` 디렉터리는 이 작업에서 만든 것이 아니며 손대지 않았습니다.
