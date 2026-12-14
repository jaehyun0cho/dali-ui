# Root layout direction and language/locale: survey of UI frameworks

Facts only, no recommendation. Questions:

- Q1. What sets the default direction of the root or top-level element? Does it change at runtime when the system or app language changes?
- Q2. If the app sets the root or window direction itself, does a later locale change overwrite it? How does the framework remember the app's choice?
- Q3. Does a language set below the application level change direction? Window or context-level locale overrides and per-element text languages are kept apart.
- Q4. A window or root has an explicit language that differs from the system language, and the system language then changes (for example to Arabic). Does that window's direction change?

## Conventions

- Saved sources are under `/home/jae/ai/locale-subtree-review/evidence/ext/` (written `ext/` below). Pinned revisions:
  - From `ext/MANIFEST.txt`: WPF `4d8df492`, WinUI `f8f09309`, qtbase `32c4977e`, qtdeclarative `86e891fb`, Chromium `e6b006c8`, GTK `462faf1f`, MAUI `370d60a8`. Apple doc JSON was fetched 2026-12-03.
  - From the appendix A of `/home/jae/ai/locale-subtree-review.md` (not re-checked here): AOSP `008444ab`, androidx `404184e8`, Flutter `4b89e4cb`.
- Path abbreviations:
  - `aosp/` = `ext/android/frameworks/base/core/java/android/`
  - `cui/` = `ext/compose/compose/ui/ui/src/androidMain/kotlin/androidx/compose/ui/`
  - `ccommon/` = `ext/compose/compose/ui/ui/src/commonMain/kotlin/androidx/compose/ui/`
  - `ctext/` = `ext/compose/compose/ui/ui-text/src/`
  - `cfound/` = `ext/compose/compose/foundation/foundation/src/commonMain/kotlin/androidx/compose/foundation/text/`
  - `cruntime/` = `ext/compose/compose/runtime/runtime/src/commonMain/kotlin/androidx/compose/runtime/`
  - `fw/` = `ext/flutter/packages/flutter/lib/src/`
  - `fl10n/` = `ext/flutter/packages/flutter_localizations/lib/src/`
  - `apple/` = `ext/apple-docs/`. These files are single-line JSON, so they are cited by field, not by line.
  - `blink/` = `ext/chromium/third_party/blink/renderer/`
  - `wpf/` = `ext/wpf/src/Microsoft.DotNet.Wpf/src/PresentationFramework/System/Windows/`
  - `winui/` = `ext/winui/dxaml/xcp/`
  - `maui/` = `ext/maui/src/Controls/src/Core/`
  - `qtbase/` = `ext/qtbase/src/`, `qtdecl/` = `ext/qtdeclarative/src/`
  - `gtk/` = `ext/gtk/gtk/`, `w3c/` = `ext/w3c/`
- Online sources are cited by URL with the sentence quoted. Two source files that were not saved were read online at the pinned SHA: GTK `gtk/gtkinit.c` and four MAUI platform files.
- "Code reading" means the conclusion follows from the cited code but was not run. "Not verified" means no source settled it.

---

## 1. Android Views

**Q1. Root direction source**
- The root view of each window gets the direction of the window context's `Configuration`. Code reading:
  - `ViewRootImpl` keeps the window context (`mContext = context`, `aosp/view/ViewRootImpl.java:1486-1488`).
  - It reads `mContext.getResources().getConfiguration()` (`:1700-1702`).
  - On the first traversal it calls `host.setLayoutDirection(config.getLayoutDirection())`, after the comment "Set the layout direction if it has not been set before (inherit is the default)" (`:4362-4365`).
- The `Configuration` direction comes from the first locale in its list:
  - `setLocales`: "This will also set the layout direction according to the first locale in the list … even if the locale is not supported by the resources" (`aosp/content/res/Configuration.java:2472-2487`).
  - `setLayoutDirection(Locale)` uses `TextUtils.getLayoutDirectionFromLocale` (`:2537-2543`). That function uses ICU `ULocale.isRightToLeft()` or the debug force-RTL property (`aosp/text/TextUtils.java:2152-2159`).
- The app-specific locale is first in that list:
  - Comment in `ResourcesImpl`: "`locales` should be a list in the following order: 1. App-specific locales … 2. One or more system locales" (`aosp/content/res/ResourcesImpl.java:529-531`).
  - `LocaleManager` doc: "union of any app-specific locales and system locales, with the app-specific locales appearing first" (`aosp/app/LocaleManager.java:70-71`).
  - When the list has more than one entry, `ResourcesImpl` moves the first locale the app supports to the front with `setLocales(...)`, which also re-derives the direction (`ResourcesImpl.java:536-596`).
  - `Resources.getConfiguration()` returns this adjusted configuration (`aosp/content/res/Resources.java:2313-2315`, `ResourcesImpl.java:293-295`).
  - So the root follows the app's effective UI locale: the app-specific locale if one is set, otherwise the system locale, re-ordered to a supported locale when the list has several entries.
- RTL is only possible if the manifest declares `supportsRtl`:
  - `resolveLayoutDirection` computes RTL only inside `if (hasRtlSupport())` (`aosp/view/View.java:23518-23560`).
  - `hasRtlSupport()` reads `getApplicationInfo().hasRtlSupport()` (`:23474-23476`).
  - Without a parent, `INHERIT` resolves to "the default LAYOUT_DIRECTION_LTR" (`View.java:14756-14758`). The `ViewRootImpl` call above is what makes the root follow the locale.
- Runtime update: yes.
  - By default the activity restarts. "When a configuration change occurs at runtime, the activity shuts down and restarts by default …"; the `locale` and `layoutDirection` values are listed as changes ([activity-element#config](https://developer.android.com/guide/topics/manifest/activity-element#config)).
  - If the activity handles the change, `ActivityThread` calls `viewRoot.updateConfiguration(displayId)` (`aosp/app/ActivityThread.java:7882-7889`). `updateLastConfigurationFromResources` then sets the new direction on the root ("Update layout direction in case the language or screen layout is changed.", `ViewRootImpl.java:7651-7660`).
  - An app-language change "will result in a configuration change (and potentially an Activity lifecycle event)" (`LocaleManager.java:63-68`).

**Q2. App override**
- The flag is `mViewLayoutDirectionInitial`. `setView` stores the root view's raw direction in it once (`ViewRootImpl.java:1186, 1738`). The initial set (`:4363`) and the runtime update (`:7656-7658`) both run only when this value is `LAYOUT_DIRECTION_INHERIT`.
- A direction set on the root view before the window is added is therefore never overwritten.
- `ViewRootImpl` only calls `setLayoutDirection` on its own root view. A child with an explicit value never follows the parent, because only the `INHERIT` case reads the parent (`View.java:23526-23542`).
- Code reading: the value is captured only once. If the app sets the direction on the root (DecorView) after the window is attached, the guard still sees `INHERIT`, so the next configuration direction change overwrites the app's value.

**Q3. Language below the app level**
- Window or context-level override: changes the direction of that window's root.
  - `ContextThemeWrapper.applyOverrideConfiguration` (`aosp/view/ContextThemeWrapper.java:96-115`) makes `getResources()` return `createConfigurationContext(mOverrideConfiguration).getResources()` (`:137-147`).
  - For an Activity this is the window context, so `ViewRootImpl` reads the overridden configuration.
  - `Configuration.updateFrom` applies the override's locale list and its layout-direction bits (`Configuration.java:1758-1777`).
- A subtree inflated with `createConfigurationContext`: direction does not change.
  - `View.resolveLayoutDirection` uses the parent (`INHERIT`) or the process default `Locale.getDefault()` (`LOCALE`). It never uses the view's context (`View.java:23526-23551`).
  - Among `View.java`, `ViewGroup.java`, `TextView.java`, `LayoutInflater.java` and `ViewRootImpl.java`, only `ViewRootImpl` reads `Configuration.getLayoutDirection()` (grep).
  - Result: such a subtree gets translated strings but keeps the parent's direction.
- Per-element text language: `TextView.setTextLocale(s)` does not change direction.
  - It sets the paint locale and lays the text out again. The doc says the value is "used to choose appropriate typefaces for ambiguous characters … It also affects other aspects of text display, including line breaking" (`aosp/widget/TextView.java:4601-4638`).
  - The text-direction heuristic defaults to the view's layout direction. `TEXT_DIRECTION_LOCALE` uses `Locale.getDefault()` (`TextView.java:16173-16190`; `aosp/text/TextDirectionHeuristics.java:289-299`).
  - One narrow exception: phone-number input takes its text direction from the digits of `getTextLocale()` (`TextView.java:16153-16169`). This is text direction only, not layout direction.

**Q4. Explicit window language, then the system changes to Arabic** (code reading)
- (a) App-specific locale set to `en` with `LocaleManager.setApplicationLocales`: the app locale stays first in the list (`LocaleManager.java:70-71`, `ResourcesImpl.java:529-531`). The root stays LTR. If the app has no `en` resources, the reordering at `ResourcesImpl.java:536-596` can move another supported locale to the front.
- (b) Activity with `applyOverrideConfiguration(en)`:
  - On each activity configuration change, `ActivityThread` re-applies the `ContextThemeWrapper` override before it updates the activity resources (`ActivityThread.java:7387-7399`, `aosp/app/ConfigurationController.java:308-316`).
  - The window configuration stays `en`/LTR, so `ViewRootImpl` does not flip the root (`ViewRootImpl.java:7651-7660`).
  - If the activity is recreated instead, the app's own `attachBaseContext` applies the override again (app code).
- Caveat: the process default locale follows the *application* context, not the activity override (`ConfigurationController.java:200-203, 285-300`). Inside that LTR window, views with `LAYOUT_DIRECTION_LOCALE` and TextViews with `TEXT_DIRECTION_LOCALE` therefore resolve to RTL after the change.

## 2. Jetpack Compose

**Q1. Root direction source**
- The root value of `LocalLayoutDirection` is `owner.layoutDirection` (`ccommon/platform/CompositionLocals.kt:184-189, 330`).
- `AndroidComposeView.layoutDirection` starts as `context.resources.configuration.layoutDirection`: "use the locale layout direction (i.e. layoutDirection came from configuration) as a default layout direction" (`cui/platform/AndroidComposeView.android.kt:1031-1042`).
- After that, `onRtlPropertiesChanged` updates it from the host View's resolved direction (`:3550-3558`). The root therefore follows the Android View hierarchy, that is `ViewRootImpl` and the window `Configuration` (section 1).
- Runtime update: yes. The value is "Backed by mutableStateOf so that the ambient provider recomposes when it changes" (`:1031`). `configuration` and `localeList` are also state and are updated on configuration change (`:845-852, 3510-3527`).

**Q2. App override**
- A nested `CompositionLocalProvider(LocalLayoutDirection provides …)` shadows the root value "for all composable functions called directly or indirectly in the content lambda" (`cruntime/CompositionLocal.kt:440-454`).
- There is no flag; it works by scoping. A root change only updates the outer provider. Setting `layoutDirection` on the `ComposeView` itself also works, through `onRtlPropertiesChanged`.

**Q3. Language below the app level**
- Compose-level context override: does not change direction.
  - `LocalConfiguration` is provided from `owner.configuration` (`cui/platform/ComposeViewContext.android.kt:543`). Its default is `LocalContext.currentValue.resources.configuration` (`cui/platform/AndroidCompositionLocals.android.kt:43-46`).
  - `stringResource` reads `LocalResources` (`cui/res/StringResources.android.kt:34-36`), which is `LocalContext.currentValue.resources` (`AndroidCompositionLocals.android.kt:55-70`).
  - `LocalLayoutDirection` is a separate local. Its only provider in the saved Compose sources is `CompositionLocals.kt:330` (grep).
  - Overriding `LocalContext` or `LocalConfiguration` to switch the language therefore leaves direction unchanged.
- Activity-level override: changes direction, through Android (section 1).
- Per-element `TextStyle.localeList`: does not change direction.
  - BasicText resolves the style with `resolveDefaults(style, layoutDirection)` (`cfound/modifiers/ParagraphLayoutCache.kt:299`), which resolves `TextDirection` against the layout direction (`ctext/commonMain/kotlin/androidx/compose/ui/text/TextStyle.kt:1660-1669, 1711-1733`).
  - `localeList` is only a fallback input when the direction is still unresolved (`Content`/`Unspecified`) in `resolveTextDirectionHeuristics` (`ctext/androidMain/kotlin/androidx/compose/ui/text/ParagraphIntrinsics.android.kt:101-105, 197-214`). It never changes `LocalLayoutDirection`.

**Q4.**
- Activity-level override: stays LTR, as in Android (b).
- Compose-only override (`LocalContext`/`LocalConfiguration` set to `en`): `LocalLayoutDirection` still comes from the host View, so it becomes RTL after the system switches to Arabic while the strings stay English. Code reading, not run.

## 3. Flutter

**Q1. Root direction source**
- There is no implicit root direction. `Directionality.of` throws if there is no ancestor (`fw/widgets/basic.dart:185-202`).
- `WidgetsApp` builds an application-level `Localizations` (`isApplicationLevel: true`, `locale: _localizationsResolver.locale`, `fw/widgets/app.dart:1857-1866`).
- `Localizations.build` wraps the child in `Directionality(textDirection: _textDirection)` (`fw/widgets/localizations.dart:779-782, 803`). `_textDirection` is the `WidgetsLocalizations.textDirection` of the loaded locale, a class that "maps locales to a specific [Directionality]" (`:159-171`). The class doc says the same: "The [Localizations] widget also instantiates [Directionality]" (`:478-480`).
- Which locale: "If the 'locale' is null then the system's locale value is used" (`app.dart:883-891`). `LocalizationsResolver` matches `platformDispatcher.locales` against `supportedLocales` (`localizations.dart:833-845, 945-965`).
- RTL needs the `flutter_localizations` delegates:
  - The default `DefaultWidgetsLocalizations` is always LTR (`localizations.dart:327-328`) and is always appended to the delegates (`:883-893`).
  - `GlobalWidgetsLocalizations`: "All locales are TextDirection.ltr except … ar, fa, he, ps, sd, ur" (`fl10n/widgets_localizations.dart:25-33`; for example `WidgetsLocalizationAr` is RTL, `fl10n/l10n/generated_widgets_localizations.dart:141`).
  - The default `supportedLocales` is `[en_US]` (`app.dart:1686-1697`).
- Runtime update: yes.
  - `didChangeLocales` is "Called when the system tells the app that the user's locale has changed" (`fw/widgets/binding.dart:351-357`).
  - The resolver re-resolves and calls `notifyListeners()` if the result changed (`localizations.dart:927-943`). A `ListenableBuilder` then rebuilds `Localizations` (`app.dart:1857-1866`).

**Q2. App override**
- Locale: if `WidgetsApp.locale` is not null, the `locale` getter returns `_resolveLocales(<Locale>[_locale!], …)` whatever the system locale is (`localizations.dart:874-880`). The "flag" is `_locale != null`.
- Direction: a `Directionality` placed below `WidgetsApp`, for example in `builder`, wins.
  - The doc for `builder` says it can "override those defaults, e.g. to force the application into right-to-left mode despite being in English" (`app.dart:799-806`).
  - `Directionality.of` reads "the closest instance" (`basic.dart:185-187`). A root locale change rebuilds only the outer `Directionality`.

**Q3. Language below the app level**
- Subtree override: `Localizations.override` changes direction for that subtree.
  - Doc: it is "for the (usually rare) situation where part of an app should be localized for a different locale" (`localizations.dart:497-547`).
  - It creates a new `Localizations`, so it inserts its own `Directionality` (`:803`). The subtree flips if `GlobalWidgetsLocalizations` is present.
- Per-element `Text.locale`: does not change direction.
  - Doc: it is "Used to select a font when the same Unicode character can be rendered differently, depending on the locale" (`fw/widgets/text.dart:623-632`).
  - `RichText` takes its direction from `textDirection ?? Directionality.of(context)` and passes the locale separately (`basic.dart:6719-6733`).

**Q4.** Stays LTR (code reading).
- With `WidgetsApp.locale: en`, the getter keeps returning `en` (`localizations.dart:874-880`).
- With `Localizations.override(locale: en)`, the explicit locale wins over the parent's (`locale ?? Localizations.localeOf(context)`, `:543`).
- An override with `locale: null` inherits the parent's (system) locale and flips.

## 4. iOS UIKit

**Q1. Root direction source**
- The source is the app's UI language.
  - `UIUserInterfaceLayoutDirection` (the type of `UIApplication.userInterfaceLayoutDirection`): "It indicates the directionality of the language in the user interface of the app." ([doc](https://developer.apple.com/documentation/uikit/uiuserinterfacelayoutdirection))
  - The app's language: "To determine the language for your app, iOS considers not only the order of the user language preferences … but also the localizations your app declares it supports." ([QA1828](https://developer.apple.com/library/archive/qa/qa1828/_index.html))
  - Since iOS 13, "users can now set the language of your app independent of the system language." ([WWDC19-403](https://developer.apple.com/videos/play/wwdc2019/403/))
- Per view: `UITraitCollection.layoutDirection` is "The layout direction associated with the current environment." (`apple/uikit_uitraitcollection_layoutdirection.json`, abstract). `effectiveUserInterfaceLayoutDirection` is "appropriate for arranging the immediate content of the view … you can't assume that the value propagates through the view's subtree" (`apple/uikit_uiview_effectiveuserinterfacelayoutdirection.json`).
- Runtime update:
  - Changing the app language relaunches the app: "when the user does change the language of your app, your app will be relaunched in the target language" (WWDC19-403).
  - A live update when the system language changes is **not verified**.

**Q2. App override**
- `semanticContentAttribute` is "used to determine whether the view should be flipped when switching between left-to-right and right-to-left layouts" (`apple/uikit_uiview_semanticcontentattribute.json`). WWDC22 adds: "you can force the control to always lay itself out left to right or right to left" ([WWDC22-10107](https://developer.apple.com/videos/play/wwdc2022/10107/)).
- Trait overrides:
  - `UITraitOverrides` is "A mutable container of traits you use to set trait changes for an object and its descendants". It has `contains(_:)` ("whether the trait overrides contain a change for the trait you provide") and `remove(_:)` (`apple/uikit_uitraitoverrides-swift.struct.json`, references).
  - "setting a trait override on a window scene affects all view controllers and views within that scene" (`apple/uikit_uitraitenvironment.json`).
- The app's choice is remembered as the stored attribute or override entry. No documented system mechanism rewrites them; that it never happens is **not verified**.

**Q3. Language below the app level**
- No window or scene-level locale API was found.
- The `typesettingLanguage` trait exists, but its pages have no abstract or discussion (`apple/uikit_uitraitcollection_typesettinglanguage-1n1fs.json`, `-6i635.json`). Whether it affects `layoutDirection`, which is a separate trait, is **not verified**.

**Q4.** Does not apply to windows, since there is no window-level language. At app level, the per-app language is independent of the system language (WWDC19), and direction follows "the language in the user interface of the app". So the direction stays (code reading of the docs; not run).

## 5. SwiftUI

**Q1. Root direction source**
- The source is the `layoutDirection` environment value: "The system sets the value based on the user's locale, but you can also use the environment(_:_:) modifier to override the direction for a view and its child views" ([LayoutDirection](https://developer.apple.com/documentation/swiftui/layoutdirection)).
- "SwiftUI automatically sets or updates many environment values, like pixelLength, scenePhase, or locale, based on device characteristics, system state, or user settings" (`apple/swiftui_environmentvalues.json`).
- Runtime update of `layoutDirection`: **not verified**.

**Q2. App override**
- `.environment(\.layoutDirection, …)` "affects the given view, as well as that view's descendant views" (`apple/swiftui_view_environment______.json`).
- WWDC22: "overriding the environment's layoutDirection property to always be left to right regardless of what value we might be inheriting from our parent" (WWDC22-10107). There is no flag: the nearer environment write wins.

**Q3. Language below the app level**
- `.environment(\.locale, …)` does not set direction.
  - Apple: "Use the environment(_:_:) function to set the locale for all views in the view hierarchy of a SwiftUI preview."
  - Same page: "To preview right-to-left languages, also set the layoutDirection key to LayoutDirection.rightToLeft." ([Previewing localizations](https://developer.apple.com/documentation/xcode/previewing-localizations))
- `.typesettingLanguage(_:)` affects "line height, line breaking and spacing", and "this language does not affect text localization". The page says nothing about direction (`apple/swiftui_view_typesettinglanguage___isenabled__.json`).

**Q4.** A scene with `.environment(\.locale, en)` carries no direction. The root `layoutDirection` is set by the system, so the scene would follow the system (code reading of the docs; **not verified** at runtime).

## 6. Web HTML/CSS (Blink as the reference engine)

**Q1. Root direction source**
- The source is the author's `dir` on `<html>`, mapped to CSS `direction`. Without it, the root is `ltr`. The HTML spec ([dom.html#the-dir-attribute](https://html.spec.whatwg.org/multipage/dom.html#the-dir-attribute)):
  - "The attribute's missing value default and invalid value default are both the Undefined state."
  - In the Undefined state: "Return the parent directionality of element".
  - The parent directionality is "If parentNode is an element, then return the directionality of parentNode", and otherwise "Return 'ltr'."
- Blink maps `dir` to CSS `direction` (`blink/core/html/html_element.cc:464-485`). `direction` is `inherited: true`, `default_value: "ltr"` (`blink/core/css/css_properties.json5:1491-1499`).
- Neither algorithm takes a locale input, so there is no runtime update.
- The browser's own UI (chrome) is separate:
  - Chromium `IsRTL()` uses the default ICU (UI) locale with RTL tags `ar`, `fa`, `he`, `ur`, or the `--force-ui-direction` switch (`ext/chromium/base/i18n/rtl.cc:85-92, 119-144, 146-168`).
  - W3C: scrollbars "are part of the browser chrome that is determined by the user, rather than by the language of the page" (`w3c/qa-html-dir.en.html:186`).

**Q2. App override**
- The author's `dir` or CSS is the only input, and nothing overwrites it. "The dir attribute is inherited and may be overridden." (`w3c/html401-struct-dirlang.html:337-339`)

**Q3. Language below the app level**
- `lang` does not change direction.
  - "User agents must not use the lang attribute to determine text directionality." (`w3c/html401-struct-dirlang.html:331-335`)
  - "do not make the mistake of assuming that language declarations indicate directionality, or vice versa! Even if the language declaration has a script subtag it won't affect the directionality" (`w3c/qa-html-dir.en.html:175`)
  - "language does not imply direction" (`w3c/string-meta.html:550`)
- Blink maps `lang` and `xml:lang` only to `-webkit-locale` (`html_element.cc:486-491`, `blink/core/dom/element.cc:13272-13279`).
- There is no window or document-level locale setting other than `lang`.

**Q4.** The page direction does not change. Chromium resets its cached UI direction when the default locale is updated (`rtl.cc:94-96`). Whether the browser chrome flips while running is **not verified**.

## 7. WPF

**Q1. Root direction source**
- The app sets `FlowDirection`; the default is LeftToRight.
  - `FlowDirectionProperty` has the default `LeftToRight` and is `Inherits` (`wpf/FrameworkElement.cs:3620-3632`).
  - "When no FlowDirection is defined, the default LeftToRight applies." "Setting the FlowDirection for the Window implies setting it for the Grid and TextBlock as well." ([Bidirectional features overview](https://learn.microsoft.com/en-us/dotnet/desktop/wpf/advanced/bidirectional-features-in-wpf-overview))
- It does not come from the culture. The same page's sample sets it by hand: `if (currentLanguage.ToLower().StartsWith("ar")) text1.FlowDirection = FlowDirection.RightToLeft;`.
- Runtime update: none.
  - In the saved WPF sources, `FlowDirectionProperty` is referenced only in `FrameworkElement.cs` and `TreeWalkHelper.cs` (grep).
  - Its callbacks do not read `Language` (`FrameworkElement.cs:3642-3665`).

**Q2. App override**
- A local value is kept; nothing writes the property automatically. "For an element to override a specified FlowDirection it must add an explicit direction change" (same page).

**Q3. Language below the app level**
- `Language` (`xml:lang`) does not change direction.
  - Default `en-US`, `Inherits | AffectsMeasure` (`FrameworkElement.cs:3160-3173`). Doc: "The default value is an XmlLanguage with its IetfLanguageTag value set to the string "en-US"" ([FrameworkElement.Language](https://learn.microsoft.com/en-us/dotnet/api/system.windows.frameworkelement.language)).
  - The overview says "you need to define both the xml:lang and FlowDirection values". `Language` affects text, for example number substitution.

**Q4.** No change.

## 8. WinUI 3

**Q1. Root direction source**
- The app sets `FlowDirection`; the default is LTR.
  - `FlowDirection` is inherited (`IsValueInherited = true`, `winui/tools/XCPTypesAutoGen/XamlOM/Model/Microsoft.UI.Xaml.cs:1780-1788`).
  - Its default is `LeftToRight` (`winui/core/text/common/TextFormatting.cpp:28, 153`).
- Microsoft ([Adjust layout and fonts, and support RTL](https://learn.microsoft.com/en-us/windows/apps/design/globalizing/adjust-layout-and-fonts--and-support-rtl)):
  - "Set FlowDirection on the root layout panel (or frame) of your Page, or on the Page itself."
  - "FlowDirection is not set automatically based on the user's selected display language in Windows settings; nor does it change dynamically in response to the user switching display language. … As the app developer, you have to set FlowDirection appropriately for the language that you are currently displaying."
  - The recommended code reads `ResourceContext…QualifierValues["LayoutDirection"]` and sets `layoutRoot.FlowDirection`.

**Q2. App override**
- A local value is kept. The inheritance pull copies the parent's `FlowDirection` only when the property is at its default (`winui/core/core/elements/framework.cpp:558-561`).

**Q3. Language below the app level**
- `Language` does not change direction.
  - Its default is `ApplicationLanguages.Languages[0]`, or `en-US` outside an app context (`winui/core/text/RichTextServices/xcp/PALFontAndScriptServices.cpp:132-158`).
  - Doc: the purpose is "to influence text-related properties and settings, such as what the default or fallback FontFamily should be"; the default is "the top language from the app language list" ([FrameworkElement.Language](https://learn.microsoft.com/en-us/windows/windows-app-sdk/api/winrt/microsoft.ui.xaml.frameworkelement.language)).
  - `Language` and `FlowDirection` are inherited independently (`framework.cpp:544-561`). The default `FlowDirection` is LTR whatever the default language is (`TextFormatting.cpp:150-153`).

**Q4.** No change (the doc quoted in Q1).

## 9. .NET MAUI

**Q1. Root direction source**
- The native platform decides for a `MatchParent` root.
  - Doc: ".NET MAUI apps automatically respect the device's flow direction based on the selected language and region." The required setup is `supportsRtl` on Android, `CFBundleLocalizations` on iOS, and `<Resources>` in the appxmanifest on Windows ([Localization: right-to-left](https://learn.microsoft.com/en-us/dotnet/maui/fundamentals/localization#right-to-left-localization)).
  - The default is `MatchParent` (`maui/VisualElement/VisualElement.cs:482-483`).
- How each platform maps `MatchParent` (read online at pinned `370d60a8`):
  - Android → `LayoutDirection.Inherit` ([Android ViewExtensions.cs:368-390](https://raw.githubusercontent.com/dotnet/maui/370d60a8ec59e09d45fac7893d155bfc0687cb79/src/Core/src/Platform/Android/ViewExtensions.cs)), so the Android configuration decides.
  - iOS → `UISemanticContentAttribute.Unspecified` when there is no parent ("No parent, no direction we need to match", [iOS ViewExtensions.cs:148-201](https://raw.githubusercontent.com/dotnet/maui/370d60a8ec59e09d45fac7893d155bfc0687cb79/src/Core/src/Platform/iOS/ViewExtensions.cs)), so the app UI language decides.
  - Windows → `ClearValue(FrameworkElement.FlowDirectionProperty)` ([Windows ViewExtensions.cs:124-139](https://raw.githubusercontent.com/dotnet/maui/370d60a8ec59e09d45fac7893d155bfc0687cb79/src/Core/src/Platform/Windows/ViewExtensions.cs)), which falls back to the WinUI default LTR. The window gets `WS_EX_LAYOUTRTL` only for an explicit `RightToLeft` ([WindowHandler.Windows.cs:142-156](https://raw.githubusercontent.com/dotnet/maui/370d60a8ec59e09d45fac7893d155bfc0687cb79/src/Core/src/Handlers/Window/WindowHandler.Windows.cs)). The doc's "automatically" claim is therefore **not verified** for Windows.
- Runtime update: depends on the platform; **not verified**.

**Q2. App override**
- Explicit values are flagged.
  - `FlowDirectionChanging` stores `ToEffectiveFlowDirection(isExplicit: true)` (`VisualElement.cs:1891-1904`).
  - `IsExplicit` "Returns true if the developer set the flow direction on the current object" (`maui/EffectiveFlowDirectionExtensions.cs:76-82`).
- Explicit values map to forced native values: Android `Ltr`/`Rtl`, iOS `ForceLeftToRight`/`ForceRightToLeft`, WinUI `FlowDirection` (files above).
- Doc: "To override the flow direction of an app, set the Window.FlowDirection property … any element can override the value it gets from its parent."

**Q3. Language below the app level**
- No element or window language property exists. The saved `VisualElement.cs`, `Label.cs`, `Element.cs` and `Application.cs` have no `Language` or `Culture` property (grep).
- Strings follow `CultureInfo.CurrentUICulture` (same doc). Not applicable.

**Q4.** Not applicable.

## 10. Qt Widgets and Qt Quick

**Q1. Root direction source**
- The source is app-wide, `QGuiApplication::layoutDirection()`.
  - Doc: "On system start-up, or when the direction is explicitly set to Qt::LayoutDirectionAuto, the default layout direction depends on the application's language" (`qtbase/gui/kernel/qguiapplication.cpp:4293-4303`).
  - The detection is the translation of `"QT_LAYOUT_DIRECTION"` being `"RTL"` (`:218-224`). It depends on the installed translators; with none, the result is LTR (`:4324-4331`).
  - The `-reverse` doc says the default is "automatically detected from the user's locale (see also QLocale::textDirection())" (`:561-564`). The code path is the translation string.
- Widgets: a top-level widget takes `QGuiApplication::layoutDirection()` (`qtbase/widgets/kernel/qwidget.cpp:4877-4882`).
- Quick has no automatic mirroring.
  - "If the LayoutMirroring attaching type has not been defined for an item, mirroring is not enabled."
  - The documented binding is `LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft` (`qtdecl/quick/items/qquickitem.cpp:1422-1463`).
- Runtime update: only on a translator change, not on a system locale change.
  - Installing, removing or changing a translator sends `LanguageChange` (`qtbase/corelib/kernel/qcoreapplication.cpp:2219-2226, 2240-2260`).
  - On that event: `if (layout_direction == Qt::LayoutDirectionAuto) setLayoutDirection(layout_direction);` (`qguiapplication.cpp:2125-2129`). Then `ApplicationLayoutDirectionChange` goes to the top-level windows (`:3865-3871`) and widgets resolve again (`qwidget.cpp:9287-9289`).
  - A system `LocaleChange` only resets the locales of top-level widgets (`qtbase/widgets/kernel/qapplication.cpp:1710-1718`). `qguiapplication.cpp` has no `LocaleChange` handling (grep).

**Q2. App override**
- Application: the static `layout_direction` records Auto vs explicit (`qguiapplication.cpp:178-179`). Comment at the event handler: "if the layout direction was set explicitly, then don't override it here" (`:2126`).
- Widget: `setLayoutDirection` sets `Qt::WA_SetLayoutDirection` (`qwidget.cpp:4903-4913`). Propagation skips such children (`:4869`), and so does re-resolution (`:4880`). The doc says the same: the direction does not propagate "to a child for which setLayoutDirection() has been explicitly called" (`:4885-4900`).
- Quick: an explicit `LayoutMirroring.enabled` sets `isMirrorImplicit = false` (`qquickitem.cpp:1514-1525`). Inherited mirroring applies only while `isMirrorImplicit` is true (`:1559-1578`).

**Q3. Language below the app level**
- `QWidget::setLocale` does not change direction.
  - Doc: "If the widget displays dates or numbers, these should be formatted using the widget's locale" (`qwidget.cpp:5898-5911`).
  - It sets `WA_SetLocale`, passes the locale down, and sends `LocaleChange`. It does not touch direction (`:5913-5944`).
- Quick Controls do not change direction either.
  - `Control.locale` "contains locale specific properties for formatting data and numbers" (`qtdecl/quicktemplates/qquickcontrol.cpp:1323-1336`).
  - `mirrored`: "As of Qt 6.2, the locale property no longer affects this property" (`:1363-1375`).
  - Commit `6b687ad7`: "Control's locale property no longer affects layout direction. Use LayoutMirroring instead." (`ext/qtdeclarative/commits/6b687ad7ec46fed10766f5d26809c4fe430db608.txt`).
- Window level does not change direction either. `ApplicationWindow.locale` passes the locale to child controls (`qtdecl/quicktemplates/qquickapplicationwindow.cpp:659-671`), and that file has no mirroring code (grep). `QQuickItem` has no locale property; it only forwards `LocaleChange` (`qquickitem.cpp:9542-9546`).

**Q4.** The window keeps its locale (`WA_SetLocale` is skipped at `qapplication.cpp:1714-1716`), and its direction does not depend on locale. Direction changes only if the app installs another translator. Then every window and widget without `WA_SetLayoutDirection` flips, whatever its locale.

## 11. GTK 4

**Q1. Root direction source**
- There is one global default, set once at `gtk_init` from the process locale.
  - `text_dir = gtk_get_locale_direction (); … gtk_widget_set_default_direction (text_dir);` ([gtkinit.c:480-489 @462faf1f](https://raw.githubusercontent.com/GNOME/gtk/462faf1f709f8b4381409f763ea9ffd432080ef2/gtk/gtkinit.c)).
  - `gtk_get_locale_direction` takes the first script of the default Pango language that has a horizontal direction (HarfBuzz) (`gtk/gtkmain.c:113-147`).
  - The default language is "derived from the current locale" (`:150-171`).
- A widget whose direction is `NONE` returns the global default. There is no parent inheritance (`gtk/gtkwidget.c:7723-7732`). The static initial value is LTR (`:673`).
- Runtime update: not automatic. Doc: "This function is only needed rare cases when the locale is changed after GTK has already been initialized. In this case, you can use it to update the default text direction", followed by `setlocale (LC_ALL, new_locale); gtk_widget_set_default_direction (gtk_get_locale_direction ());` (`gtkmain.c:96-109`).

**Q2. App override**
- `gtk_widget_set_direction` stores the value in `priv->direction` (`gtkwidget.c:7675-7711`).
- When the default changes, only widgets whose direction is `GTK_TEXT_DIR_NONE` get `direction-changed` (`:7737-7756, 7768-7791`). The flag is direction ≠ `NONE`.

**Q3. Language below the app level**
- `GtkTextTag:language` does not change direction. "The language this text is in … Pango can use this as a hint when rendering the text." (`gtk/gtktexttag.c:407-419`). It is separate from `GtkTextTag:direction` (`:272-279`).
- The text layout turns the language into a Pango attribute (`gtk/gtktextlayout.c:1959-2067`). The base direction comes from the style direction (`:1143-1167`).
- There is no widget or window language API. Not applicable.

**Q4.** Not applicable.

---

## Summary table

| Framework | Root direction source | Updated on system/app locale change | Explicit app direction respected afterwards | Element/subtree language changes direction | Window/context-level locale override changes direction |
|---|---|---|---|---|---|
| Android Views | Window context `Configuration`: first locale of the effective list (app locale first), set on the root by `ViewRootImpl`; needs `supportsRtl` | Yes: activity restarts, or `ViewRootImpl.updateConfiguration` if the activity handles the change | Yes on the root if set before attach (`mViewLayoutDirectionInitial` ≠ INHERIT) and on any non-root view. A root set after attach can be overwritten (code reading) | No: `setTextLocale(s)` affects fonts and line breaking; `LOCALE` modes use the process default | Window root: yes (Activity or window-context override). Subtree inflated with `createConfigurationContext`: no |
| Jetpack Compose | `LocalLayoutDirection` from the host `AndroidComposeView` (Android View direction) | Yes (state) | Yes (nested `CompositionLocalProvider`) | No (`TextStyle.localeList`) | Activity override: yes, through Android. `LocalConfiguration`/`LocalContext` override: no |
| Flutter | `Directionality` inserted by the app-level `Localizations`, from `WidgetsLocalizations` of the resolved app locale; RTL only with `GlobalWidgetsLocalizations` | Yes (`didChangeLocales`), unless `WidgetsApp.locale` is set | Yes (`WidgetsApp.locale`; nested `Directionality`) | No (`Text.locale` selects fonts) | Yes (`Localizations.override` adds its own `Directionality`) |
| iOS UIKit | App UI language (preferred languages matched to app localizations, or the per-app language) | App language change relaunches the app; live system change not verified | Yes (`semanticContentAttribute` force values, `traitOverrides`); no documented rewrite | Not verified (`typesettingLanguage` has no doc text) | No window-level locale API found |
| SwiftUI | `layoutDirection` environment value, "set based on the user's locale" | Not verified | Yes (`.environment(\.layoutDirection)`) | No documented effect (`typesettingLanguage`) | No (`\.locale` override does not set direction) |
| Web HTML/CSS | Author `dir` / CSS `direction` on `<html>`, else `ltr` | No (no locale input); browser chrome is separate | Yes (the only source) | No (`lang` must not determine direction) | Not applicable (no document locale setting besides `lang`) |
| WPF | Explicit `FlowDirection`; default LTR | No | Yes (local value) | No (`Language` / `xml:lang`) | No |
| WinUI 3 | Explicit `FlowDirection`; default LTR; docs say it is not set from the display language | No (documented) | Yes (local value) | No (`Language` affects text and fonts) | No |
| .NET MAUI | Native default for a `MatchParent` root (Android configuration; iOS app UI language; Windows clears to WinUI LTR, not verified) | Platform-dependent; not verified | Yes (`EffectiveFlowDirection.Explicit`) | Not applicable (no element language property) | Not applicable |
| Qt Widgets/Quick | App-wide: translation string `QT_LAYOUT_DIRECTION` (Auto) or `setLayoutDirection`. Quick: no automatic mirroring | On translator change only (if Auto); not on system locale change | Yes (`layout_direction`, `WA_SetLayoutDirection`, `isMirrorImplicit`) | No (`QWidget::setLocale`; `Control.locale` since Qt 6.2) | No (top-level `setLocale`, `ApplicationWindow.locale`) |
| GTK 4 | Global default from the process locale's script, set at `gtk_init` | No (the app must call `gtk_widget_set_default_direction`) | Yes (direction ≠ `NONE`) | No (text-tag language is a rendering hint) | Not applicable |

**Q4 (explicit window or root language, then the system changes to Arabic):**

| Framework | Result |
|---|---|
| Android | Stays LTR: the app locale or Activity override is applied again (code reading). Views in `LOCALE` modes inside that window flip, because the process default follows the application context. |
| Compose | Activity-level override: stays. Compose-only override: flips to RTL (code reading). |
| Flutter | Stays (explicit locale). |
| UIKit | No window language. The per-app language stays; runtime behaviour not verified. |
| SwiftUI | A `\.locale` override carries no direction, so it would follow the system (not verified). |
| Web | The page stays. |
| WPF, WinUI | No change. |
| Qt | Locale kept and direction unaffected, unless the app installs another translator. Then the whole app flips, except widgets with an explicit direction. |
| MAUI, GTK | Not applicable. |

## Not verified

- **UIKit and SwiftUI:**
  - Whether the direction updates live when the system language changes while the app runs.
  - Whether `typesettingLanguage` affects `layoutDirection`.
  - Whether `traitOverrides.layoutDirection` drives `effectiveUserInterfaceLayoutDirection`.
  - The Q4 outcome when a SwiftUI scene sets only `\.locale`.
- **MAUI:**
  - How it achieves "automatically respect the device's flow direction" on Windows (no code found).
  - Runtime behaviour on any platform.
- **Android:**
  - The two Q4 statements are code reading and were not run.
  - The AOSP, androidx and Flutter revisions are taken from the earlier report's appendix.
- **Chromium:** whether the browser chrome flips live after an OS language change.
- **Qt:** whether any platform plugin reloads translators automatically. No such code is in the saved files.
