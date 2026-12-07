<!-- Code-level verification: Android Views (AOSP), Jetpack Compose, Flutter. Final report of a research subagent, 2026-12-03. Extracted verbatim from agent-a86eb25507b029b54.jsonl; scratchpad paths rewritten to /home/jae/ai/locale-subtree-review. -->

## 로캘 처리 코드 검증: Android Views · Jetpack Compose · Flutter

세 프레임워크 모두 한 프로세스에서 여러 locale을 동시에 보여줄 수 있습니다. 다만 subtree의 locale을 어떤 동작이 따르는지는 프레임워크마다 크게 다릅니다.
- **Android Views:** subtree locale은 사실상 Context에만 있습니다. 텍스트 렌더링과 RTL은 프로세스 기본값을 읽습니다.
- **Compose(최신 main):** 텍스트 locale이 CompositionLocal을 따르지만, 그 키를 앱이 subtree에서 바꿀 공개 API가 없습니다.
- **Flutter:** 번역, 포맷, RTL, 글꼴 fallback이 모두 `Localizations` subtree를 따릅니다. 줄바꿈과 hyphenation에는 locale이 쓰이지 않습니다.

DALi 설계 권고는 넣지 않았습니다.

**기준 커밋 (2026-12-03 기준, 모두 최신 head로 확인)**
- **AFB** = `aosp-mirror/platform_frameworks_base` @ `008444ab4b0b846a884dcbe6de97d8d5cd4e7451`
  - googlesource `android17-qpr2-release` head이며 tag `android-17.0.0_r2`(2026-11-02)와 같습니다.
  - `main`은 `1cdfff555f4a…`(2025-03-27)에서 멈춰 있고 googlesource main도 같은 SHA여서, 최신 공개 릴리스 브랜치를 썼습니다.
- **MIN** = `android.googlesource.com/platform/frameworks/minikin` @ `7f90b6efbcae9be2f1d04177bbfcb7cd901b9a74`
- **LIBC** = `android.googlesource.com/platform/libcore` @ `ede156937d5b3214b33b6089dcf908d3003262ad`
  - 둘 다 `android17-qpr2-release`입니다. GitHub mirror가 없어서(`aosp-mirror/platform_frameworks_minikin` API 404, `ls-remote` 실패) googlesource의 `?format=TEXT`로 받았습니다.
- **AX** = `androidx/androidx` @ `404184e8aafcc3d2535e7c82ab3724d585b7ff79` (androidx-main, 2026-12-03)
- **FL** = `flutter/flutter` @ `4b89e4cb1f404feb621827c94d7ac4513ed18916` (master, 2026-12-03)
- **SKIA** = `google/skia` @ `b546264dbffedaa4adac8c25d53e99855e4c3730` (FL `DEPS:18`의 `'skia_revision'`)

**표기 방식**
- 인용은 저장본을 그대로 옮겼고, 앞 들여쓰기만 지웠습니다. ` / `는 연속된 줄, `…`는 떨어진 줄입니다.
- 위치는 `repo 경로:줄`입니다. 저장 위치는 `ext/<framework>/<repo 경로>`입니다.
- Android는 저장소가 3개라서 AOSP 트리 배치(`frameworks/base`, `frameworks/minikin`, `libcore`)를 한 단계 더 두었습니다.

---

## 1. Android Views (AFB / MIN / LIBC)

**Q1. 동시에 여러 locale: 가능합니다. 단위는 Context(Resources/Configuration)입니다.**
- **새 Context 생성:** `createConfigurationContext`는 override config로 Resources를 따로 가진 새 Context를 만듭니다.
  - `core/java/android/app/ContextImpl.java:3278,3287-3288`: `ContextImpl context = new ContextImpl(this, mMainThread, mPackageInfo, mParams,` … `context.setResources(createResources(mToken, mPackageInfo, mSplitName, overrideDisplayId,` / `overrideConfiguration, getDisplayAdjustments(displayId).getCompatibilityInfo(),`
- **Activity별 override:** `core/java/android/view/ContextThemeWrapper.java:114,142`: `mOverrideConfiguration = new Configuration(overrideConfiguration);` … `final Context resContext = createConfigurationContext(mOverrideConfiguration);`
  - `core/java/android/app/Activity.java:774`: `public class Activity extends ContextThemeWrapper`
  - 따라서 Activity나 window마다 다른 locale을 동시에 쓸 수 있습니다.
- **앱 단위 API:** `core/java/android/app/LocaleManager.java:59,63-64`: `* Sets the UI locales for the calling app.` … `Changes to app locales will result in a configuration change (and potentially` / `an Activity lifecycle event) being applied to the calling application.`
- **프로세스 기본값은 하나뿐입니다:**
  - `core/java/android/os/LocaleList.java:599`: `Locale.setDefault(sLastDefaultLocale);`
  - LIBC `ojluni/src/main/java/java/util/Locale.java:2821`: `public static volatile Locale defaultLocale = initDefault();`
- **기본값의 출처는 Application context뿐입니다:**
  - `core/java/android/app/ConfigurationController.java:203`: `updateLocaleListFromAppContext(app.getApplicationContext());`
  - 같은 파일 `:286`: `final Locale bestLocale = context.getResources().getConfiguration().getLocales().get(0);`
  - `core/java/android/app/ActivityThread.java:8391`: `LocaleList.setDefault(data.config.getLocales());`
  - 이 경로에 Activity context가 없으므로, Activity의 override는 `Locale.getDefault()`를 바꾸지 않습니다.

**Q2. View 자체에는 locale 속성이 없습니다. 모든 View가 생성 시점의 Context를 한 번 캡처해 필드로 들고 있습니다.**
- **속성 없음:** `core/java/android/view/View.java`와 `ViewGroup.java`에서 `setLocale|getLocale|LocaleList`를 grep하면 0건입니다.
- **생성자에서만 대입:** `View.java`의 `mContext =` 대입은 1건입니다.
  - `:6104`: `mContext = context;`
  - `:6105`: `mResources = context != null ? context.getResources() : null;`
- **전파는 생성 시 캡처 방식입니다.**
  - `core/java/android/view/LayoutInflater.java:740`: `mConstructorArgs[0] = viewContext;`
  - 같은 파일 `:974`: `rInflate(parser, parent, parent.getContext(), attrs, finishInflate);`
  - addView나 reparent 때 Context를 다시 받는 코드는 없습니다(대입 지점이 생성자 1곳뿐).
- **나중에 바뀔 때:** subtree 단위의 통지는 없습니다. 창 단위 config 변경은 root의 Resources config를 모든 자손에게 그대로 전달합니다.
  - `core/java/android/view/ViewRootImpl.java:7624`: `final Resources localResources = mView.getResources();`
  - `core/java/android/view/ViewGroup.java:1697`: `children[i].dispatchConfigurationChanged(newConfig);`
- **Layout direction은 별도 상태입니다(View마다 flag).**
  - INHERIT는 resolve할 때 부모를 늦게(lazy) 읽습니다. `View.java:23535`: `if (mParent.getLayoutDirection() == LAYOUT_DIRECTION_RTL) {`
  - 부모가 다시 resolve되면 INHERIT 자식을 즉시(eager) 다시 해석합니다. `ViewGroup.java:8190`: `child.resolveRtlPropertiesIfNeeded();`
  - addView 때 초기화합니다. `ViewGroup.java:5641`: `child.resetRtlProperties();`
  - setLayoutDirection의 처리: `View.java:14772-14773`: `resolveRtlPropertiesIfNeeded();` / `requestLayout();`

**Q3. locale을 따르는 동작**
- **(a) 문자열: Context의 Resources를 따릅니다(subtree 추종).**
  - `core/java/android/content/res/Resources.java:469`: `CharSequence res = mResourcesImpl.getAssets().getResourceText(id);`
  - `ResourcesImpl.java:523`: `LocaleList configLocales = mConfiguration.getLocales();` … `:655`: `mAssets.setConfigurationInternal(mConfiguration.mcc, mConfiguration.mnc,`
  - plural 규칙도 같습니다. `:308`: `mPluralRule = PluralRules.forLocale(mConfiguration.getLocales().get(0));`
- **(b) 숫자·날짜:**
  - Context를 받는 API는 Context를 따릅니다. `core/java/android/text/format/DateFormat.java:326`: `final Locale locale = context.getResources().getConfiguration().locale;`
  - locale 인자가 없는 JDK API는 프로세스 기본값을 씁니다. LIBC `ojluni/src/main/java/java/text/NumberFormat.java:486`: `return getInstance(Locale.getDefault(Locale.Category.FORMAT), null, NUMBERSTYLE);`
- **(c) 텍스트: Paint의 locale을 씁니다. 기본값은 프로세스 기본이고, 부모나 Context에서 상속하지 않습니다.**
  - `graphics/java/android/graphics/Paint.java:712`: `setTextLocales(LocaleList.getAdjustedDefault());`
  - TextView는 자기 TextPaint를 만듭니다. `TextView.java:1204`: `mTextPaint = new TextPaint(Paint.ANTI_ALIAS_FLAG);`
  - config가 바뀌어도 프로세스 기본값으로 되돌립니다. `TextView.java:4643-4644`: `if (!mLocalesChanged) {` / `mTextPaint.setTextLocales(LocaleList.getDefault());`
  - View마다 따로 지정하는 길은 둘입니다.
    - API: `setTextLocales`(`TextView.java:4630-4635`, `mLocalesChanged = true;` … `nullLayouts();` / `requestLayout();`)
    - XML: `android:textLocale`(`TextView.java:4360`, `final LocaleList localeList = LocaleList.forLanguageTags(localeString);`)
  - native 연결:
    - `libs/hwui/jni/Paint.cpp:699`: `jint minikinLocaleListId = minikin::registerLocaleList(localesChars.c_str());`
    - `libs/hwui/hwui/MinikinUtils.cpp:48`: `minikinPaint.localeListId = paint->getMinikinLocaleListId();`
  - minikin(MIN) 안에서 이 locale을 쓰는 곳:
    - **font fallback(ja/zh 구분 포함):** `libs/minikin/FontCollection.cpp:375`: `const uint32_t localeScore = calcLocaleMatchingScore(localeListId, *fontFamily);` — 같은 파일 `:483-490`에서 locale별 점수를 매깁니다.
    - **shaping 언어:** `libs/minikin/LayoutCore.cpp:443`: `hb_buffer_set_language(buffer.get(), hbLanguage);`
    - **줄바꿈과 hyphenation:** `libs/minikin/LineBreakerUtil.h:254,256`: `nextWordBreak = breaker.followingWithLocale(locale, run.lineBreakStyle(), lbWordStyle,` … `hyphenator = HyphenatorMap::lookup(locale);`
    - run의 locale 출처: `include/minikin/MeasuredText.h:149`: `uint32_t getLocaleListId() const override { return mPaint.localeListId; }`
- **(d) RTL: 프로세스 기본값을 씁니다.**
  - `View.java:23546,23548`: `case LAYOUT_DIRECTION_LOCALE:` … `TextUtils.getLayoutDirectionFromLocale(Locale.getDefault()))) {`
  - text 방향 판정도 같습니다. `core/java/android/text/TextDirectionHeuristics.java:297`: `final int dir = TextUtils.getLayoutDirectionFromLocale(java.util.Locale.getDefault());`
  - root만 창 Context의 config를 씁니다.
    - `ViewRootImpl.java:1701`: `return mContext.getResources().getConfiguration();`
    - `ViewRootImpl.java:4364`: `host.setLayoutDirection(config.getLayoutDirection());` (root가 INHERIT일 때. 변경 시 갱신은 `:7656-7658`)
  - config의 방향은 첫 번째 locale에서 나옵니다. `content/res/Configuration.java:2486`: `setLayoutDirection(locale);` … `:2540`: `final int layoutDirection = 1 + TextUtils.getLayoutDirectionFromLocale(loc);`
  - 결론적으로 subtree Context의 locale은 그 subtree의 방향을 바꾸지 않습니다(INHERIT는 부모, LOCALE은 `Locale.getDefault()`).
- **(e) 변경 통지:** Q2의 창 단위 dispatch와 TextView 재레이아웃(`TextView.java:4646-4647`)이 전부입니다.

**Q4. 기본값:**
- 리소스와 root 방향은 각 Context(Activity·window)의 Configuration입니다.
- 프로세스 기본값은 bind 때 `data.config`, 그다음 Application context에서 옵니다(`ActivityThread.java:8391`; `:8488`: `mConfigurationController.updateLocaleListFromAppContext(appContext);`).

## 2. Jetpack Compose (AX, androidx-main)

이 스냅샷에서는 `LocaleList.current`가 deprecated입니다.
- `compose/ui/ui-text/src/commonMain/kotlin/androidx/compose/ui/text/intl/LocaleList.kt:42-43`: `"LocaleList.current is not backed by snapshot state and does not notify readers on updates. " +` / `"In @Composable functions, use LocalLocaleList.current instead. Outside composables, " +`
- GitHub 커밋 이력(코드가 아닌 메타데이터)으로는 `134cf70cb311` "Add LocalLocale and LocalLocaleList"(2025-12-01)가 들어갔다가 되돌려졌고, `786218d23454`(2025-12-12)로 다시 들어왔습니다.
- 이전 릴리스 버전의 동작은 확인하지 않았습니다.

**Q1. 동시에 여러 locale: 가능합니다. 단위는 owner(AndroidComposeView)이고, 각자 자기 Context의 config를 snapshot state로 들고 있습니다.**
- `compose/ui/ui/src/androidMain/kotlin/androidx/compose/ui/platform/AndroidComposeView.android.kt:849,851`: `mutableStateOf(Configuration(context.resources.configuration))` … `override var localeList: LocaleList by mutableStateOf(getLocaleList(configuration))`
- root에서 제공하는 값:
  - `compose/ui/ui/src/androidMain/kotlin/androidx/compose/ui/platform/ComposeViewContext.android.kt:542-543`: `LocalContext provides owner.context,` / `LocalConfiguration provides owner.configuration,`
  - `compose/ui/ui/src/commonMain/kotlin/androidx/compose/ui/platform/CompositionLocals.kt:330,337`: `LocalLayoutDirection provides owner.layoutDirection,` … `LocalProvidableLocaleList provides owner.localeList,`

**Q2. 저장은 environment map(CompositionLocal) 방식입니다. provider가 있는 지점에만 저장하고, 읽을 때 늦게 찾습니다.**
- **저장:** `compose/runtime/runtime/src/commonMain/kotlin/androidx/compose/runtime/GapComposer.kt:1117`: `val providerScope = parentScope.mutate { it.putAll(currentProviders) }`
- **읽기:** 가장 가까운 provider group까지 올라가 찾고, group 단위로 캐시합니다.
  - 같은 파일 `:1066`: `private fun currentCompositionLocalScope(): PersistentCompositionLocalMap {`
  - 같은 파일 `:1241`: `override fun <T> consume(key: CompositionLocal<T>): T = currentCompositionLocalScope().read(key)`
- **무효화:** static local은 content 전체를 다시 구성합니다.
  - `compose/runtime/runtime/src/commonMain/kotlin/androidx/compose/runtime/CompositionLocal.kt:251-252`: `composer and changing the value provided in the [CompositionLocalProvider] call will cause the` / `entirety of the content to be recomposed instead of just the places where in the composition the`
  - computed default는 읽는 시점에 계산합니다(같은 파일 `:286,288`).
- **locale 키:**
  - `CompositionLocals.kt:194-195`: `@get:RestrictTo(RestrictTo.Scope.LIBRARY_GROUP)` / `public val LocalProvidableLocaleList: ProvidableCompositionLocal<LocaleList> =`
  - 같은 파일 `:201`: `public val LocalLocaleList: CompositionLocal<LocaleList>`
  - 같은 파일 `:205-206`: `public val LocalLocale: CompositionLocal<Locale> = compositionLocalWithComputedDefaultOf {` / `LocalLocaleList.currentValue.first()`
  - 즉 공개 타입은 읽기 전용입니다. 다시 provide할 수 있는 키는 `RestrictTo(LIBRARY_GROUP)`로 앱 사용이 제한돼 있습니다.
- **다른 local과의 관계:** `LocalConfiguration`, `LocalContext`, `LocalResources`는 공개 Providable입니다(`AndroidCompositionLocals.android.kt:43,49,58`). 그러나 locale 목록은 root에서 `owner.localeList`로 직접 제공되고 LocalConfiguration에서 계산되지 않습니다(`CompositionLocals.kt:337`). 따라서 LocalConfiguration이나 LocalContext를 override해도 LocalLocaleList는 바뀌지 않습니다.
- **reparent(movableContent) 시 local 재해석:** 확인하지 않았습니다.

**Q3. locale을 따르는 동작**
- **(a) 문자열: LocalContext override를 따릅니다.**
  - `compose/ui/ui/src/androidMain/kotlin/androidx/compose/ui/res/StringResources.android.kt:35`: `return LocalResources.current.getString(id)`
  - `AndroidCompositionLocals.android.kt:68-69`: `LocalConfiguration.currentValue` / `LocalContext.currentValue.resources`
  - LocalConfiguration은 무효화용으로만 읽으므로, LocalConfiguration만 바꾸면 Resources는 그대로입니다.
- **(b) 숫자·날짜:** Compose 공통 포맷 API는 확인하지 못했습니다. Material3 날짜는 LocalLocale(= root owner의 locale)을 씁니다.
  - `compose/material3/material3/src/androidMain/kotlin/androidx/compose/material3/CalendarLocale.android.kt:27`: `internal actual fun defaultLocale(): CalendarLocale = LocalLocale.current.platformLocale`
- **(c) 텍스트:**
  - `compose/foundation/foundation/src/commonMain/kotlin/androidx/compose/foundation/text/BasicText.kt:128,134`: `val localeList = LocalLocaleList.current` … `defaultLocaleList = localeList,`
  - `…/text/modifiers/ParagraphLayoutCache.kt:303`: `defaultLocaleList = defaultLocaleList,`
  - `compose/ui/ui-text/src/androidMain/kotlin/androidx/compose/ui/text/platform/extensions/TextPaintExtensions.android.kt:66`: `LocaleListHelperMethods.setTextLocales(this, style.localeList ?: defaultLocaleList)`
  - `…/extensions/LocaleExtensions.android.kt:48`: `textPaint.textLocales =`
  - `…/text/AndroidParagraph.android.kt:758`: `textPaint = textPaint,` — 여기서 TextLayout으로 넘어간 뒤는 Android의 Paint/minikin 경로와 같습니다(fallback, shaping, 줄바꿈, hyphenation).
  - span 단위 locale은 `LocaleSpan`으로 갑니다(`…/extensions/SpannableExtensions.android.kt:613-616`).
  - `defaultLocaleList`가 없는 옛 overload만 프로세스 기본값을 씁니다.
    - `…/text/ParagraphIntrinsics.android.kt:241`: `defaultLocaleList = LocaleList.current,`
    - `…/text/intl/AndroidLocaleDelegate.android.kt:33`: `val platformLocaleList = AndroidLocaleList.getDefault()`
- **(d) RTL: LocalLayoutDirection은 locale 목록과 무관하고, root 값은 View 시스템의 방향입니다.**
  - 초기값 `AndroidComposeView.android.kt:1039`: `toLayoutDirection(context.resources.configuration.layoutDirection)`
  - 이후 갱신 `:3556`: `this.layoutDirection = toLayoutDirection(layoutDirection) ?: LayoutDirection.Ltr`
  - 따로 provide할 수 있습니다(`CompositionLocals.kt:185-186`, public Providable).
  - 문단의 Content 방향 판정은 locale을 씁니다. `ParagraphIntrinsics.android.kt:104`: `style.localeList?.let { if (it.isEmpty()) null else it[0] } ?: defaultLocaleList[0],`
- **(e) 변경 통지:**
  - `AndroidComposeView.android.kt:3525`: `localeList = getLocaleList(newLocales)` (snapshot state)
  - `…/text/modifiers/TextStringSimpleNode.kt:421`: `if (this.defaultLocaleList != defaultLocaleList) {` → `:477`: `invalidateMeasurement()`

**Q4. 기본값:** root는 ComposeView Context의 `resources.configuration`에 있는 locales입니다. 비어 있으면 `LocaleListCompat.getDefault()`를 씁니다(`AndroidComposeView.android.kt:3539`). 프로세스 기본값은 deprecated된 `LocaleList.current`를 통해서만 나옵니다.

## 3. Flutter (FL / SKIA)

**Q1. 동시에 여러 locale: 가능합니다. `Localizations`를 중첩해서 씁니다.**
- `packages/flutter/lib/src/widgets/localizations.dart:528`: `factory Localizations.override({`
  - `:535-540`에서 부모의 delegates를 합칩니다.
  - `:543`: `locale: locale ?? Localizations.localeOf(context),`
- 엔진 전역 값은 이것뿐입니다. `engine/src/flutter/lib/ui/platform_dispatcher.dart:1027`: `List<Locale> get locales => _configuration.locales;`

**Q2. 저장은 InheritedWidget 방식입니다. 각 Element가 불변 PersistentHashMap(HAMT) 참조를 들고, 읽을 때 의존 관계를 등록합니다.**
- **scope:** `localizations.dart:349`: `class _LocalizationsScope extends InheritedWidget {` … `:366`: `return typeToResources != old.typeToResources || isDefaultLocale != old.isDefaultLocale;`
- **저장 구조** (`packages/flutter/lib/src/widgets/framework.dart`):
  - `:5077`: `PersistentHashMap<Type, InheritedElement>? _inheritedElements;`
  - 일반 Element는 부모 map을 공유합니다. `:5153`: `_inheritedElements = _parent?._inheritedElements;`
  - InheritedElement는 자신을 추가한 새 map을 만듭니다. `:6305`: `_inheritedElements = incomingWidgets.put(widget.runtimeType, this);`
- **조회:** `framework.dart:5118-5120`: `final InheritedElement? ancestor = _inheritedElements?[T];` / `if (ancestor != null) {` / `return dependOnInheritedElement(ancestor, aspect: aspect) as T;`
  - 정확한 타입이 키이므로 가장 가까운 scope가 바깥 scope를 가립니다.
  - HAMT 구조: `packages/flutter/lib/src/foundation/persistent_hash_map.dart:16`
- **변경 시 흐름:**
  1. `localizations.dart:734-735`: `if (widget.locale != old.locale || (_anyDelegatesShouldReload(old))) {` / `load(widget.locale);`
  2. 비동기 로딩 중에는 이전 locale을 유지합니다(`:757-758`).
  3. `framework.dart:6445`: `if ((widget as InheritedWidget).updateShouldNotify(oldWidget)) {`
  4. `:6421`: `dependent.didChangeDependencies();` → `:5228`: `markNeedsBuild();`
- **reparent:** `framework.dart:4799,4804-4805`: `_updateInheritance();` … `if (hadDependencies) {` / `didChangeDependencies();`

**Q3. locale을 따르는 동작**
- **(a) 문자열:** `localizations.dart:672-675`(`static T? of<T>(BuildContext context, Type type) {` … `return scope?.localizationsState.resourcesFor<T?>(type);`)이 가장 가까운 Localizations를 찾으므로 subtree를 따릅니다.
- **(b) 숫자·날짜: delegate가 만든 formatter라서 subtree를 따릅니다.**
  - `packages/flutter/lib/src/material/material_localizations.dart:718`: `return Localizations.of<MaterialLocalizations>(context, MaterialLocalizations)!;`
  - `packages/flutter_localizations/lib/src/material_localizations.dart:737,752,780`: `final String localeName = intl.Intl.canonicalizedLocale(locale.toString());` … `fullYearFormat = intl.DateFormat.y(localeName);` … `decimalFormat = intl.NumberFormat.decimalPattern(localeName);`
  - locale 없이 `intl`을 직접 부를 때의 전역 기본값은 확인하지 않았습니다(package:intl은 받지 않음).
- **(c) 텍스트:**
  - RichText가 locale을 정합니다. `packages/flutter/lib/src/widgets/basic.dart:6708-6709,6715`: `// A default locale that the app didn't choose isn't passed to the engine, so` / `// the platform's default locale is used for font fallback.` … `return Localizations.isDefaultLocaleOf(context) ? null : Localizations.maybeLocaleOf(context);` (명시한 `locale`이 우선, `:6712-6713`)
  - 렌더링으로 전달: `packages/flutter/lib/src/rendering/paragraph.dart:723,725`: `_textPainter.locale = value;` … `markNeedsLayout();`
  - `packages/flutter/lib/src/painting/text_painter.dart:1144`: `locale: _locale,`
  - `painting/text_style.dart:1446`은 ParagraphStyle, `:1370`은 span별 `ui.TextStyle`에서 `locale: locale,`
  - dart:ui 인코딩: `engine/src/flutter/lib/ui/text.dart:3764`: `static String _encodeLocale(Locale? locale) => locale?.toString() ?? '';`
    - `toString()`은 밑줄 형식입니다(`ja_JP`). `platform_dispatcher.dart:3165`: `_cachedLocaleString = _rawToString('_');`
  - 엔진: `engine/src/flutter/lib/ui/text/paragraph_builder.cc:305,468`: `style.locale = locale;`
  - `engine/src/flutter/txt/src/skia/paragraph_builder_skia.cc:107,176`: `text_style.setLocale(SkString(txt.locale.c_str()));` … `skia.setLocale(SkString(txt.locale.c_str()));`
  - **font fallback(SKIA):** `modules/skparagraph/src/FontCollection.cpp:338,341-342`: `bcp47.push_back(locale.c_str());` … `typeface = manager->matchFamilyStyleCharacter(` / `familyName, fontStyle, bcp47.data(), bcp47.size(), unicode);` (호출 지점 `OneLineShaper.cpp:518`)
  - **shaping 언어:** `modules/skparagraph/src/Iterators.h:46`: `const char* currentLanguage() const override { return fCurrentLocale.c_str(); }`
  - **줄바꿈: locale 인자가 없습니다.** `modules/skparagraph/src/ParagraphImpl.cpp:292-295`: `if (!fUnicode->computeCodeUnitFlags(&fText[0],` / `fText.size(),` / `this->paragraphStyle().getReplaceTabCharacters(),` / `&fCodeUnitProperties)) {`
  - **hyphenation: soft hyphen(U+00AD)만 있고, 사전 기반 hyphenation 코드는 찾지 못했습니다.**
    - `text_painter.dart:1064`: `/// The behavior of soft hyphens (U+00AD) at a line break.`
    - `modules/skparagraph/src/TextWrapper.cpp:12-13`
- **(d) RTL: `Localizations`가 자식 위에 `Directionality`를 끼웁니다.**
  - `localizations.dart:781,803`: `return resources.textDirection;` … `child: Directionality(textDirection: _textDirection, child: widget.child!),`
  - 언어별 값: `packages/flutter_localizations/lib/src/l10n/generated_widgets_localizations.dart:141`: `const WidgetsLocalizationAr() : super(TextDirection.rtl);`
  - 기본값: `localizations.dart:328`: `TextDirection get textDirection => TextDirection.ltr;`
  - 소비 지점: `basic.dart:6724`: `textDirection: textDirection ?? Directionality.of(context),`
- **(e) 변경 통지:** Q2와 같습니다. RichText가 locale을 읽는 순간 `_LocalizationsScope`에 대한 의존이 등록됩니다(`localizations.dart:643-644`).

**Q4. 기본값:**
- `localizations.dart:840-842`: `_resolvedLocale = _resolveLocales(` / `WidgetsBinding.instance.platformDispatcher.locales,` / `supportedLocales,` (또는 `WidgetsApp.locale`, `:873-875`)
- 시스템 변경 연결: `packages/flutter/lib/src/widgets/binding.dart:491`: `platformDispatcher.onLocaleChanged = handleLocaleChanged;`
- root 위젯: `packages/flutter/lib/src/widgets/app.dart:1860-1861,1863`: `return Localizations(` / `isApplicationLevel: true,` … `locale: _localizationsResolver.locale,`
- 앱이 locale을 정하지 않으면 en_US이고 `isDefaultLocale`가 됩니다(`app.dart:1693-1697`).
- app 수준에서는 `localizations.dart:704`: `WidgetsBinding.instance.platformDispatcher.setApplicationLocale(locale!);`를 호출합니다. Android에서 이 값은 접근성에만 쓰입니다(`engine/src/flutter/shell/platform/android/io/flutter/embedding/engine/FlutterJNI.java:863`: `accessibilityDelegate.setLocale(locale);`).

## 4. 요약 표

| | Q1 동시 다중 locale | Q2 저장 / 전파 | Q3a 문자열 | Q3b 숫자·날짜 | Q3c 텍스트 (fallback·shaping·줄바꿈·hyphen) | Q3d RTL | Q3e 변경 | Q4 기본값 |
|---|---|---|---|---|---|---|---|---|
| **Android Views** | 가능 (Context 단위). `Locale.getDefault()`는 프로세스당 1개 | View에 locale 없음. 생성자에서 Context 캡처(모든 노드의 필드). inflate 때 부모 Context 전달. reparent 시 재상속 없음 | Context(Resources) | Context 인자 API는 Context, 인자 없는 java.text는 프로세스 기본 | 기본값은 프로세스 기본. View별 `setTextLocales`로만 지정. 지정하면 minikin이 4가지 모두에 사용 | LOCALE=`Locale.getDefault()`, INHERIT=부모(lazy 조회, 부모 변경 시 eager 재해석). root만 창 Context config | 창 단위 dispatch(창 config). subtree 통지 없음 | Context별 Configuration. 프로세스 기본은 Application context |
| **Compose (main)** | 가능 (owner의 Context config). composition 안에서는 LocalContext override | CompositionLocal. provider 지점에만 persistent map, 읽을 때 lazy 조회. static은 content 전체 재구성 | `LocalResources` = LocalContext.resources | 공통 API 미확인. M3 날짜는 `LocalLocale` | `LocalLocaleList` 또는 `TextStyle/SpanStyle.localeList` → TextPaint → minikin. LocalLocaleList를 subtree에서 바꿀 공개 API 없음(RestrictTo) | locale과 독립. root는 View 방향. `LocalLayoutDirection`을 따로 provide | snapshot state → recomposition → `invalidateMeasurement` | ComposeView Context의 config locales. 프로세스 기본은 deprecated `LocaleList.current`뿐 |
| **Flutter** | 가능 (`Localizations` / `.override` 중첩) | InheritedWidget. Element마다 불변 HAMT 참조를 공유, 타입 키로 O(1) 조회 + 의존 등록 | `Localizations.of` | delegate formatter(locale 지정) | RichText가 locale 전달(앱 기본이면 null) → skparagraph의 fallback·shaping에 사용. 줄바꿈에는 locale 인자 없음. hyphen은 soft hyphen만 | `Localizations`가 `Directionality`를 끼움(언어별 textDirection) | updateShouldNotify → rebuild → `markNeedsLayout`. reparent 시 `_updateInheritance` | `platformDispatcher.locales` + supportedLocales(또는 `WidgetsApp.locale`). 미설정 앱은 en_US |

## 5. 확인하지 못한 것
- **Android:** locale 변경 시 Activity를 다시 만드는 정책(ActivityThread/ATMS 쪽).
- **Compose:** movableContent로 옮겨질 때 local 재해석, 범용 숫자·날짜 포맷 API.
- **Flutter:**
  - package:intl의 전역 기본값
  - SkUnicode 줄바꿈의 locale
  - skshaper 안에서 HarfBuzz language가 실제로 적용되는지
  - locale이 `''` 또는 `ja_JP`일 때 SkFontMgr의 동작

## 저장한 파일 (105개)

같은 목록을 `/home/jae/ai/locale-subtree-review/evidence/scripts/saved-files-locale.txt`에도 한 줄에 하나씩 적어 두어 grep에 바로 쓸 수 있습니다. 같은 `ext/` 아래의 `apple-docs`, `chromium`, `gtk`, `maui`, `qt*`, `winui`, `wpf` 폴더는 다른 작업이 만든 것이라 이 목록에 넣지 않았습니다.
```
/home/jae/ai/locale-subtree-review/evidence/ext/android/frameworks/base/core/java/android/app/Activity.java
/home/jae/ai/locale-subtree-review/evidence/ext/android/frameworks/base/core/java/android/app/ActivityThread.java
/home/jae/ai/locale-subtree-review/evidence/ext/android/frameworks/base/core/java/android/app/ConfigurationController.java
/home/jae/ai/locale-subtree-review/evidence/ext/android/frameworks/base/core/java/android/app/ContextImpl.java
/home/jae/ai/locale-subtree-review/evidence/ext/android/frameworks/base/core/java/android/app/LocaleManager.java
/home/jae/ai/locale-subtree-review/evidence/ext/android/frameworks/base/core/java/android/content/ContextWrapper.java
/home/jae/ai/locale-subtree-review/evidence/ext/android/frameworks/base/core/java/android/content/res/Configuration.java
/home/jae/ai/locale-subtree-review/evidence/ext/android/frameworks/base/core/java/android/content/res/ResourcesImpl.java
/home/jae/ai/locale-subtree-review/evidence/ext/android/frameworks/base/core/java/android/content/res/Resources.java
/home/jae/ai/locale-subtree-review/evidence/ext/android/frameworks/base/core/java/android/os/LocaleList.java
/home/jae/ai/locale-subtree-review/evidence/ext/android/frameworks/base/core/java/android/text/format/DateFormat.java
/home/jae/ai/locale-subtree-review/evidence/ext/android/frameworks/base/core/java/android/text/MeasuredParagraph.java
/home/jae/ai/locale-subtree-review/evidence/ext/android/frameworks/base/core/java/android/text/StaticLayout.java
/home/jae/ai/locale-subtree-review/evidence/ext/android/frameworks/base/core/java/android/text/TextDirectionHeuristics.java
/home/jae/ai/locale-subtree-review/evidence/ext/android/frameworks/base/core/java/android/text/TextUtils.java
/home/jae/ai/locale-subtree-review/evidence/ext/android/frameworks/base/core/java/android/view/ContextThemeWrapper.java
/home/jae/ai/locale-subtree-review/evidence/ext/android/frameworks/base/core/java/android/view/LayoutInflater.java
/home/jae/ai/locale-subtree-review/evidence/ext/android/frameworks/base/core/java/android/view/ViewGroup.java
/home/jae/ai/locale-subtree-review/evidence/ext/android/frameworks/base/core/java/android/view/View.java
/home/jae/ai/locale-subtree-review/evidence/ext/android/frameworks/base/core/java/android/view/ViewRootImpl.java
/home/jae/ai/locale-subtree-review/evidence/ext/android/frameworks/base/core/java/android/widget/TextView.java
/home/jae/ai/locale-subtree-review/evidence/ext/android/frameworks/base/graphics/java/android/graphics/Paint.java
/home/jae/ai/locale-subtree-review/evidence/ext/android/frameworks/base/graphics/java/android/graphics/text/LineBreaker.java
/home/jae/ai/locale-subtree-review/evidence/ext/android/frameworks/base/graphics/java/android/graphics/text/MeasuredText.java
/home/jae/ai/locale-subtree-review/evidence/ext/android/frameworks/base/libs/hwui/hwui/MinikinUtils.cpp
/home/jae/ai/locale-subtree-review/evidence/ext/android/frameworks/base/libs/hwui/hwui/Paint.h
/home/jae/ai/locale-subtree-review/evidence/ext/android/frameworks/base/libs/hwui/jni/Paint.cpp
/home/jae/ai/locale-subtree-review/evidence/ext/android/frameworks/base/libs/hwui/jni/text/LineBreaker.cpp
/home/jae/ai/locale-subtree-review/evidence/ext/android/frameworks/base/libs/hwui/jni/text/MeasuredText.cpp
/home/jae/ai/locale-subtree-review/evidence/ext/android/frameworks/minikin/include/minikin/MeasuredText.h
/home/jae/ai/locale-subtree-review/evidence/ext/android/frameworks/minikin/include/minikin/MinikinPaint.h
/home/jae/ai/locale-subtree-review/evidence/ext/android/frameworks/minikin/libs/minikin/FontCollection.cpp
/home/jae/ai/locale-subtree-review/evidence/ext/android/frameworks/minikin/libs/minikin/LayoutCore.cpp
/home/jae/ai/locale-subtree-review/evidence/ext/android/frameworks/minikin/libs/minikin/LineBreakerUtil.cpp
/home/jae/ai/locale-subtree-review/evidence/ext/android/frameworks/minikin/libs/minikin/LineBreakerUtil.h
/home/jae/ai/locale-subtree-review/evidence/ext/android/frameworks/minikin/libs/minikin/MeasuredText.cpp
/home/jae/ai/locale-subtree-review/evidence/ext/android/frameworks/minikin/libs/minikin/WordBreaker.cpp
/home/jae/ai/locale-subtree-review/evidence/ext/android/libcore/ojluni/src/main/java/java/text/DateFormat.java
/home/jae/ai/locale-subtree-review/evidence/ext/android/libcore/ojluni/src/main/java/java/text/NumberFormat.java
/home/jae/ai/locale-subtree-review/evidence/ext/android/libcore/ojluni/src/main/java/java/util/Locale.java
/home/jae/ai/locale-subtree-review/evidence/ext/compose/compose/foundation/foundation/src/commonMain/kotlin/androidx/compose/foundation/text/BasicText.kt
/home/jae/ai/locale-subtree-review/evidence/ext/compose/compose/foundation/foundation/src/commonMain/kotlin/androidx/compose/foundation/text/modifiers/ParagraphLayoutCache.kt
/home/jae/ai/locale-subtree-review/evidence/ext/compose/compose/foundation/foundation/src/commonMain/kotlin/androidx/compose/foundation/text/modifiers/TextStringSimpleElement.kt
/home/jae/ai/locale-subtree-review/evidence/ext/compose/compose/foundation/foundation/src/commonMain/kotlin/androidx/compose/foundation/text/modifiers/TextStringSimpleNode.kt
/home/jae/ai/locale-subtree-review/evidence/ext/compose/compose/material3/material3/src/androidMain/kotlin/androidx/compose/material3/CalendarLocale.android.kt
/home/jae/ai/locale-subtree-review/evidence/ext/compose/compose/material3/material3/src/androidMain/kotlin/androidx/compose/material3/internal/CalendarModel.android.kt
/home/jae/ai/locale-subtree-review/evidence/ext/compose/compose/material3/material3/src/commonMain/kotlin/androidx/compose/material3/Text.kt
/home/jae/ai/locale-subtree-review/evidence/ext/compose/compose/runtime/runtime/src/commonMain/kotlin/androidx/compose/runtime/Composer.kt
/home/jae/ai/locale-subtree-review/evidence/ext/compose/compose/runtime/runtime/src/commonMain/kotlin/androidx/compose/runtime/CompositionLocal.kt
/home/jae/ai/locale-subtree-review/evidence/ext/compose/compose/runtime/runtime/src/commonMain/kotlin/androidx/compose/runtime/CompositionLocalMap.kt
/home/jae/ai/locale-subtree-review/evidence/ext/compose/compose/runtime/runtime/src/commonMain/kotlin/androidx/compose/runtime/GapComposer.kt
/home/jae/ai/locale-subtree-review/evidence/ext/compose/compose/ui/ui/src/androidMain/kotlin/androidx/compose/ui/platform/AndroidComposeView.android.kt
/home/jae/ai/locale-subtree-review/evidence/ext/compose/compose/ui/ui/src/androidMain/kotlin/androidx/compose/ui/platform/AndroidCompositionLocals.android.kt
/home/jae/ai/locale-subtree-review/evidence/ext/compose/compose/ui/ui/src/androidMain/kotlin/androidx/compose/ui/platform/ComposeUiHost.android.kt
/home/jae/ai/locale-subtree-review/evidence/ext/compose/compose/ui/ui/src/androidMain/kotlin/androidx/compose/ui/platform/ComposeView.android.kt
/home/jae/ai/locale-subtree-review/evidence/ext/compose/compose/ui/ui/src/androidMain/kotlin/androidx/compose/ui/platform/ComposeViewContext.android.kt
/home/jae/ai/locale-subtree-review/evidence/ext/compose/compose/ui/ui/src/androidMain/kotlin/androidx/compose/ui/platform/Wrapper.android.kt
/home/jae/ai/locale-subtree-review/evidence/ext/compose/compose/ui/ui/src/androidMain/kotlin/androidx/compose/ui/res/Resources.android.kt
/home/jae/ai/locale-subtree-review/evidence/ext/compose/compose/ui/ui/src/androidMain/kotlin/androidx/compose/ui/res/StringResources.android.kt
/home/jae/ai/locale-subtree-review/evidence/ext/compose/compose/ui/ui/src/commonMain/kotlin/androidx/compose/ui/platform/CompositionLocals.kt
/home/jae/ai/locale-subtree-review/evidence/ext/compose/compose/ui/ui-text/src/androidMain/kotlin/androidx/compose/ui/text/AndroidParagraph.android.kt
/home/jae/ai/locale-subtree-review/evidence/ext/compose/compose/ui/ui-text/src/androidMain/kotlin/androidx/compose/ui/text/intl/AndroidLocaleDelegate.android.kt
/home/jae/ai/locale-subtree-review/evidence/ext/compose/compose/ui/ui-text/src/androidMain/kotlin/androidx/compose/ui/text/intl/AndroidPlatformLocale.android.kt
/home/jae/ai/locale-subtree-review/evidence/ext/compose/compose/ui/ui-text/src/androidMain/kotlin/androidx/compose/ui/text/ParagraphIntrinsics.android.kt
/home/jae/ai/locale-subtree-review/evidence/ext/compose/compose/ui/ui-text/src/androidMain/kotlin/androidx/compose/ui/text/platform/AndroidParagraphHelper.android.kt
/home/jae/ai/locale-subtree-review/evidence/ext/compose/compose/ui/ui-text/src/androidMain/kotlin/androidx/compose/ui/text/platform/extensions/LocaleExtensions.android.kt
/home/jae/ai/locale-subtree-review/evidence/ext/compose/compose/ui/ui-text/src/androidMain/kotlin/androidx/compose/ui/text/platform/extensions/SpannableExtensions.android.kt
/home/jae/ai/locale-subtree-review/evidence/ext/compose/compose/ui/ui-text/src/androidMain/kotlin/androidx/compose/ui/text/platform/extensions/TextPaintExtensions.android.kt
/home/jae/ai/locale-subtree-review/evidence/ext/compose/compose/ui/ui-text/src/commonMain/kotlin/androidx/compose/ui/text/intl/Locale.kt
/home/jae/ai/locale-subtree-review/evidence/ext/compose/compose/ui/ui-text/src/commonMain/kotlin/androidx/compose/ui/text/intl/LocaleList.kt
/home/jae/ai/locale-subtree-review/evidence/ext/compose/compose/ui/ui-text/src/commonMain/kotlin/androidx/compose/ui/text/intl/PlatformLocale.kt
/home/jae/ai/locale-subtree-review/evidence/ext/compose/compose/ui/ui-text/src/commonMain/kotlin/androidx/compose/ui/text/SpanStyle.kt
/home/jae/ai/locale-subtree-review/evidence/ext/compose/compose/ui/ui-text/src/commonMain/kotlin/androidx/compose/ui/text/TextStyle.kt
/home/jae/ai/locale-subtree-review/evidence/ext/flutter/DEPS
/home/jae/ai/locale-subtree-review/evidence/ext/flutter/engine/src/flutter/lib/ui/platform_dispatcher.dart
/home/jae/ai/locale-subtree-review/evidence/ext/flutter/engine/src/flutter/lib/ui/text.dart
/home/jae/ai/locale-subtree-review/evidence/ext/flutter/engine/src/flutter/lib/ui/text/paragraph_builder.cc
/home/jae/ai/locale-subtree-review/evidence/ext/flutter/engine/src/flutter/shell/platform/android/io/flutter/embedding/engine/FlutterJNI.java
/home/jae/ai/locale-subtree-review/evidence/ext/flutter/engine/src/flutter/third_party/skia/modules/skparagraph/include/TextStyle.h
/home/jae/ai/locale-subtree-review/evidence/ext/flutter/engine/src/flutter/third_party/skia/modules/skparagraph/src/FontCollection.cpp
/home/jae/ai/locale-subtree-review/evidence/ext/flutter/engine/src/flutter/third_party/skia/modules/skparagraph/src/Iterators.h
/home/jae/ai/locale-subtree-review/evidence/ext/flutter/engine/src/flutter/third_party/skia/modules/skparagraph/src/OneLineShaper.cpp
/home/jae/ai/locale-subtree-review/evidence/ext/flutter/engine/src/flutter/third_party/skia/modules/skparagraph/src/OneLineShaper.h
/home/jae/ai/locale-subtree-review/evidence/ext/flutter/engine/src/flutter/third_party/skia/modules/skparagraph/src/ParagraphImpl.cpp
/home/jae/ai/locale-subtree-review/evidence/ext/flutter/engine/src/flutter/third_party/skia/modules/skparagraph/src/TextWrapper.cpp
/home/jae/ai/locale-subtree-review/evidence/ext/flutter/engine/src/flutter/txt/src/skia/paragraph_builder_skia.cc
/home/jae/ai/locale-subtree-review/evidence/ext/flutter/engine/src/flutter/txt/src/txt/font_collection.cc
/home/jae/ai/locale-subtree-review/evidence/ext/flutter/engine/src/flutter/txt/src/txt/paragraph_style.cc
/home/jae/ai/locale-subtree-review/evidence/ext/flutter/engine/src/flutter/txt/src/txt/paragraph_style.h
/home/jae/ai/locale-subtree-review/evidence/ext/flutter/engine/src/flutter/txt/src/txt/text_style.h
/home/jae/ai/locale-subtree-review/evidence/ext/flutter/packages/flutter/lib/src/foundation/persistent_hash_map.dart
/home/jae/ai/locale-subtree-review/evidence/ext/flutter/packages/flutter/lib/src/material/material_localizations.dart
/home/jae/ai/locale-subtree-review/evidence/ext/flutter/packages/flutter/lib/src/painting/text_painter.dart
/home/jae/ai/locale-subtree-review/evidence/ext/flutter/packages/flutter/lib/src/painting/text_span.dart
/home/jae/ai/locale-subtree-review/evidence/ext/flutter/packages/flutter/lib/src/painting/text_style.dart
/home/jae/ai/locale-subtree-review/evidence/ext/flutter/packages/flutter/lib/src/rendering/paragraph.dart
/home/jae/ai/locale-subtree-review/evidence/ext/flutter/packages/flutter/lib/src/widgets/app.dart
/home/jae/ai/locale-subtree-review/evidence/ext/flutter/packages/flutter/lib/src/widgets/basic.dart
/home/jae/ai/locale-subtree-review/evidence/ext/flutter/packages/flutter/lib/src/widgets/binding.dart
/home/jae/ai/locale-subtree-review/evidence/ext/flutter/packages/flutter/lib/src/widgets/framework.dart
/home/jae/ai/locale-subtree-review/evidence/ext/flutter/packages/flutter/lib/src/widgets/localizations.dart
/home/jae/ai/locale-subtree-review/evidence/ext/flutter/packages/flutter/lib/src/widgets/text.dart
/home/jae/ai/locale-subtree-review/evidence/ext/flutter/packages/flutter_localizations/lib/src/l10n/generated_widgets_localizations.dart
/home/jae/ai/locale-subtree-review/evidence/ext/flutter/packages/flutter_localizations/lib/src/material_localizations.dart
/home/jae/ai/locale-subtree-review/evidence/ext/flutter/packages/flutter_localizations/lib/src/widgets_localizations.dart
```
