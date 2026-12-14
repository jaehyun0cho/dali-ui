# Verification: Actor language — dali-core tests and dali-adaptor commits

Static review only. Nothing was built, compiled or run.

| Target | Commit | Worktree | Scope |
|---|---|---|---|
| dali-core | `eb516792a` "Add language to Actor" (parent `9492eaff5`) | `/home/jae/dali/dali-core-language` | tests only: `automated-tests/src/dali/utc-Dali-ActorLanguage.cpp` (34 cases), `automated-tests/src/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp` (5 cases), CMake registration |
| dali-adaptor | `29fe6e9ad` "Pass the application language to Core", `116f5637d` "Use the actor language for the accessibility locale" (parent `773bef06b`) | `/home/jae/dali/dali-adaptor-language` | full |

Requirements: `/home/jae/ai/locale-subtree-design.md` §2, §4, §5, §6, §7 (re-read after it changed on disk during the review). Intent: `/home/jae/ai/locale-impl/plan.md`.

## Result

- dali-core tests: **no BUG**. All 39 cases compile by inspection and pass by a hand trace against `eb516792a`. No case depends on hash-map order. 2 NIT: two tests do not prove what they claim.
- dali-adaptor: **no BUG**. 2 RISK, 1 NIT.

## Findings

### A1 — RISK — `dali.a11y.locale` no longer follows `TextAbstraction::SetLocale` for objects that have an actor

- Where: dali-adaptor `dali/internal/accessibility/bridge/bridge-accessible.cpp:62`. The call sites are `:632` (`GetReadingMaterial`) and `:1192` (`GetAttributes`).
- Cause: the value now comes from Core's application language. Only `Adaptor::Start` (`adaptor-impl.cpp:354`) and the end of `UpdateLocale` (`adaptor-impl.cpp:1596`) update that language; no other caller of `NotifyApplicationLanguageChanged` exists (grep). The devel API `Dali::TextAbstraction::SetLocale` (`dali/devel-api/text-abstraction/font-client.cpp:386-390`) writes `LocaleState` directly (`dali/internal/system/common/locale-context.cpp:70-80`) and never calls `UpdateLocale`. Before `116f5637d`, the attribute read `LocaleState` on every call.
- Scenario: the app never calls `Actor::SetLanguage` and its locale is `"en_US"`. It calls `TextAbstraction::SetLocale("ar_EG")`. Before: `GetReadingMaterial` returns `dali.a11y.locale = "ar_EG"` for every object. After: `"en_US"` for every object that has an actor, and `"ar_EG"` only for objects without one (the application object, proxies). This contradicts design §1 (an app that never sets a language behaves as today) and §7 ("명시 language가 없으면 지금과 같은 값입니다"). §2 says `TextAbstraction::SetLocale` does not reach Core, but §7 does not list this exception. Plan §10 R6 already names this case.
- Exposure: low. Outside its own UTCs (`automated-tests/src/dali-adaptor-internal/utc-Dali-Locale.cpp`, `automated-tests/src/dali-adaptor/utc-Dali-TextLanguage.cpp`), nothing calls it in dali-adaptor, dali-ui, dali-toolkit or dali-csharp-binder (grep). Only apps that call the devel API directly are affected.
- Fix (choose one):
  - Keep today's value when there is no explicit language. Walk `actor` → `GetParent()` with `GetLanguage()`, use the first non-empty value, else `Locale::GetLocaleName()`.
  - Keep the code and add the exception to design §7 and the commit message.

### A2 — RISK — a root layer whose language is cleared keeps a stale direction

- Where: dali-adaptor `adaptor-impl.cpp:707-710` (`AddWindow`) and `:1646-1649` (`SetRootLayoutDirection`). The pattern the docs give for reverting is in dali-core `dali/public-api/actors/actor.h:2302-2303` ("restore LayoutDirection::INHERIT together with INHERIT_LANGUAGE") and in design §5.1.
- Cause: while a root layer has an explicit language, the adaptor skips it, as designed. Once the language is cleared, the adaptor writes the locale direction again only at the next `UpdateLocale` or `AddWindow`. `SetLayoutDirection(LayoutDirection::INHERIT)` cannot fix a root layer: `Actor::SetInheritLayoutDirectionEnabled` re-inherits only when there is a parent (dali-core `actor-impl.cpp:2056-2066`). The root layer therefore keeps its last direction.
- Scenario 1: the app locale is `"en_US"`. The app calls `rootLayer.SetLanguage("ar_EG"); rootLayer.SetLayoutDirection(RIGHT_TO_LEFT);`, then later `rootLayer.SetLanguage(Actor::INHERIT_LANGUAGE); rootLayer.SetLayoutDirection(LayoutDirection::INHERIT);`. The window stays RTL until the system language changes.
- Scenario 2: the root layer has `"ja_JP"` and the app never sets its direction. The system language changes to `"ar_EG"`, and the root layer is skipped. The app then clears the language. The window stays LTR while the application locale is RTL.
- Not a regression: existing apps cannot set a root-layer language.
- Fix:
  - Document for root layers (`actor.h` note, design §5.4) that clearing the language must restore the direction with `Integration::LocaleContext::GetDirection(Integration::LocaleContext::GetLocaleName())`.
  - Alternatively, the adaptor re-applies `mRootLayoutDirection` when a root layer's explicit language is cleared. Today there is no hook for this. A `LanguageChangedSignal` entry per root layer would work, but it changes the "no entries without use" cost of design §8, so it needs a design decision.

### A3 — NIT — no automated test covers the adaptor changes

- The dali-adaptor suites replace `Internal::Adaptor::Adaptor` with a stub (`automated-tests/src/dali-adaptor/dali-test-suite-utils/adaptor-test-adaptor-impl.h:30-46`). `Start`, `UpdateLocale`, `AddWindow` and `SetRootLayoutDirection` never run in a UTC.
- No test in dali-adaptor, dali-ui or dali-toolkit checks `dali.a11y.locale` (grep).
- Possible test: the dali-toolkit-internal test D-Bus wrapper (`dali-toolkit/automated-tests/src/dali-toolkit-internal/dali-toolkit-test-utils/accessibility-test-utils.cpp:199`, `TestGetAttributes`) calls the real bridge. A test could notify `"en_US"` through `TestApplication::GetCore()`, set a language, and compare the attribute. I did not check whether the toolkit window stub satisfies the root-layer `Window::Get()` condition at `bridge-accessible.cpp:1190`.

### T1 — NIT — `UtcDaliActorLanguageChangedSignalInitialValueP` does not detect a wrong initial value

- Where: `utc-Dali-ActorLanguage.cpp:500-528`.
- After connecting, the test only repeats `SetLanguage("ar_EG")`, which is a no-op, and then switches to `"ja_JP"`, which differs from any plausible initial value. The `records.size() == 0` check right after `Connect` cannot fail, because connecting never emits.
- The test would still pass if the initial last-notified value were the application language or empty.
- Other tests cover both regressions: `UtcDaliActorLanguageChangedSignalAddP` (`:566-600`) fails for an application-language initial value, and `UtcDaliActorLanguageChangedSignalNotEmittedOnDetachP` (`:702-756`) fails for an empty one.
- Fix: after connecting, move the child under another parent that has `"ar_EG"` and expect no record, as `WithoutSlotP` does at `:551-555`.

### T2 — NIT — `UtcDaliActorLanguageChangedSignalCallbackDestroyP` does not prove that collected actors stay alive

- Where: `utc-Dali-ActorLanguage.cpp:1133-1156` (part 1).
- Suppose `Emit` held raw pointers. The dropped actor would then be destroyed inside the first callback, and its entry erased (`actor-language-table.cpp:168`). The later `mSignalEntries.find(&actor)` (`actor-language-table.cpp:198-199`) misses and nothing is emitted. `records.size() == 0` and `!weakDropped.GetHandle()` still hold, so the test still passes.
- Part 2 (`:1158-1197`) catches this only when the hash order emits `first` before `collected`.
- Fix: inside the first callback, after `dropped.Reset()`, check that `weakDropped.GetHandle()` is still valid (capture `&weakDropped`). That proves design §6.5 ("모은 actor는 살아 있습니다").

## Design rules with no test that can fail

1. §6.4 and §8 cost rules: no traversal when `IsTraversalRequired()` is false, explicit descendants skipped, no traversal when the effective language is unchanged.
   - `UtcDaliActorLanguageChangedSignalExplicitSubtreeSkippedP` (`:441-471`), `UtcDaliActorLanguageChangedSignalEffectiveUnchangedP` (`:473-498`) and the reorder step of `UtcDaliActorLanguageChangedSignalInsertAboveBelowP` (`:663-666`) still pass with these checks removed. `EmitIfChanged` re-checks before every emission (`actor-language-table.cpp:196-219`).
   - Only the predicate has a test (`UtcDaliInternalActorLanguageTableTraversalRequiredP`, internal `:120-156`).
   - Likewise, the public `UtcDaliActorLanguageChangedSignalRecountFirstApplicationLanguageP` (`:952-994`) cannot fail without the first-value recount, because a stale count is only too high. The internal `UtcDaliInternalActorLanguageTableRecountP` (`:189-225`) does catch it.
2. §6.7 "do not emit while scanning the table": the only re-entrant change during an application-language change (`CallbackDestroyP` part 2) creates one entry, after the scan. A regression that emitted during the scan would fail only by chance. A callback that creates enough signal entries to force a rehash would make it observable, for example under ASAN.
3. §6.3 "Actor does not grow": there is no `static_assert` or test on `sizeof(Internal::Actor)`.
4. Adaptor §5.4, §6.7 and §7: no test (A3).
5. A callback that drops the last outside handle of the actor being emitted has no test. By inspection it is safe: the emission loop keeps the `SignalEntry&` while `Emit`'s `ActorPtr` and the `Dali::Actor handle` (`actor-language-table.cpp:215`) hold the actor.

## What I checked and found correct

### dali-core tests: registration

- `utc-Dali-ActorLanguage.cpp` is listed at `automated-tests/src/dali/CMakeLists.txt:10`, and `utc-Dali-Internal-ActorLanguageTable.cpp` at `automated-tests/src/dali-internal/CMakeLists.txt:11`.
- Each file defines its own `..._startup(void)`/`..._cleanup(void)` above its cases (`utc-Dali-ActorLanguage.cpp:35-43`, internal `:28-36`). They match `retriever.sh:62-71`, and they matter because the awk state carries over between files.
- There are 34 and 5 `int Utc...(void)` cases, matching `retriever.sh:76`. Names were checked for duplicates per suite: none.

### dali-core tests: compile

Every API, helper and macro exists with the signature used:

- Actor API: `Actor::SetLanguage(StringView)` (`actor.h:2311`), `GetLanguage()`/`GetEffectiveLanguage()` returning `Dali::String`, `INHERIT_LANGUAGE` (`actor.h:904`), `LanguageChangedSignal()` (`actor.h:3201`).
- Core: `Integration::Core::NotifyApplicationLanguageChanged(StringView)` (`core.h:312`).
- Test application: `TestApplication::GetCore()` (`test-application.h:66`), and `TestApplication` is a `ConnectionTracker` (`:36`).
- Test macros (`dali-test-suite-utils.h`):
  - `(Dali::String, const char*)` at `:389`. It already exists at the parent commit.
  - `(std::string, const char*)` at `:347`.
  - `(size_t, uint32_t)` at `:246`; the non-template overload wins over the arithmetic template.
  - `Actor` uses the generic template with `operator<<(BaseHandle)` at `:126`, the same pattern as `utc-Dali-Actor.cpp:11867`.
- Comparisons:
  - `Dali::String::operator==(const char*)` (`dali-string.h:223`).
  - `StringView::operator==(const char*)` (`dali-string-view.h:146`).
  - `ConstString::operator==(const char*)` (`const-string.h:123`); the explicit constructors leave no ambiguity.
- Signals and implementation access:
  - Functor and member `Connect`/`Disconnect` (`dali-signal.h:724-797`) dispatch the functor through a non-const object (`callback.h:562-567`).
  - `GetImplementation(Dali::Actor&)` lives in namespace `Dali` (`actor-impl.h:2706`).
- Scene creation (`Graphics::RenderTargetCreateInfo`, `TestRenderSurface`, `Scene::New`) copies `utc-Dali-Scene.cpp:870-921`.
- Warnings: I found no `-Wshadow` or unused diagnostic, even though the suites' CMake adds only `-Wall -Werror` (`src/dali/CMakeLists.txt:179`, `src/dali-internal/CMakeLists.txt:94`).
  - Lambda and functor parameter names (`signalActor`, `changedActor`, …) do not repeat enclosing names.
  - Same-named locals sit only in sibling blocks.
  - Every lambda capture is used.
- Internal suite: it includes internal headers through `../../..` and needs the existing export-all library build.

### dali-core tests: pass (hand trace against `eb516792a`)

Key library facts the traces rely on:

- Empty values are normalised to a null `ConstString` (`actor-impl.cpp:2074+`, `actor-language-table.cpp:125+`).
- Strings are interned, so a repeated value is a no-op.
- Traversals run in depth-first pre-order (`actor-parent-impl.cpp:728+`).
- `AddChild` emits after `SetParent`, `ChildAddedSignal` and direction inheritance (`actor-parent-impl.cpp:126-153`), and outside `if(notify)`, so `SwitchParent` is covered.
- Re-check and emitting flag: `actor-language-table.cpp:196-219`.
- The first non-empty application language is stored silently, with a recount (`:125-166`).
- `~Actor` removes entries under `IsCoreRunning()` (`actor-impl.cpp:1658-1667`).
- `~Core` removes TLS first (`core-impl.cpp:234-239`) and resets the table last (`:270`), so there is no emission at shutdown and trackers are disconnected.
- After Core is gone, `ActorLanguageTable::Get()` returns null (`thread-local-storage.cpp:114-117`).
- The signal connection pool belongs to each signal, with no Core dependency (`base-signal.cpp:145-153`), so the inert signal works without Core.
- `ToStdString(StringView)` is null-safe (`string-utils.h:71-75`).

| Line | Test | Trace |
|---|---|---|
| 107 | InheritLanguageConstantP | pass |
| 126 | GetEffectiveLanguageWithoutApplicationLanguageP | pass: application language null until the first notify |
| 142 | GetEffectiveLanguageApplicationLanguageP | pass: empty explicit map gives the application language |
| 164 | SetLanguageP | pass |
| 211 | SetLanguageStoredAsGivenP | pass: `"ko_KR"` ≠ `"ko_KR.UTF-8"` gives 1 record |
| 244 | SetLanguageLayerP | pass: root-layer traversal collects `onScene` |
| 284 | SetLanguageApplicationLanguageValueP | pass: same interned value means no traversal; count 1 keeps the later traversal |
| 317 | SetLanguageKeepsLayoutDirectionP | pass |
| 346 | LanguageChangedSignalSetLanguageP | pass: pre-order `[child, grandChild]`, detached tree the same |
| 415 | LanguageChangedSignalSelfP | pass |
| 441 | LanguageChangedSignalExplicitSubtreeSkippedP | pass |
| 473 | LanguageChangedSignalEffectiveUnchangedP | pass |
| 500 | LanguageChangedSignalInitialValueP | pass (T1) |
| 530 | LanguageChangedSignalWithoutSlotP | pass: an emission with no slot still updates the last value |
| 566 | LanguageChangedSignalAddP | pass |
| 602 | LanguageChangedSignalAddSubtreeP | pass |
| 634 | LanguageChangedSignalInsertAboveBelowP | pass: new children go through `AddChild`; reorder does not |
| 672 | LanguageChangedSignalSwitchParentP | pass: same on-scene state, `Add(notify=false)` |
| 702 | LanguageChangedSignalNotEmittedOnDetachP | pass |
| 758 | LanguageChangedSignalSceneDiscardP | pass: root layer released with the scene, as in `UtcDaliSceneDiscard`; entry removed while Core runs |
| 813 | LanguageChangedSignalApplicationLanguageP | pass in either hash order (per-actor checks) |
| 858 | LanguageChangedSignalFirstApplicationLanguageP | pass |
| 889 | LanguageChangedSignalBeforeApplicationLanguageP | pass: `""` emitted as `StringView(nullptr, 0)` |
| 914 | LanguageChangedSignalRecountP | pass; fails without the recount |
| 952 | LanguageChangedSignalRecountFirstApplicationLanguageP | pass |
| 996 | LanguageChangedSignalCallbackSetLanguageP | pass: nested `Emit` skips the emitting `first`, the outer loop re-emits `"ja_JP"`, `second` only gets `"ja_JP"` |
| 1038 | LanguageChangedSignalCallbackSetOwnLanguageP | pass |
| 1072 | LanguageChangedSignalCallbackMoveP | pass |
| 1124 | LanguageChangedSignalCallbackDestroyP | pass in either hash order (`collected` held by `ActorPtr`, then by `records`) |
| 1202 | LanguageChangedSignalAfterAttachP | pass |
| 1244 | LanguageDestroyP | pass |
| 1298 | LanguageAfterCoreDestroyedP | pass |
| 1340 | LanguageChangedSignalWithoutCoreP | pass |
| 1396 | CoreNotifyApplicationLanguageChangedP | pass: one actor per notify, so order does not matter |
| internal 38 / 75 / 120 / 158 / 230 | ExplicitCountP / SignalCountP / TraversalRequiredP / RecountP / GetN | pass; RecountP fails without the recount in both blocks |

- Hash order: only `ApplicationLanguageP` and `CallbackDestroyP` part 2 collect more than one actor through `NotifyApplicationLanguageChanged`. Both assert per actor.
- Lifetimes:
  - Every `records` vector that holds handles is declared after `TestApplication`, so it is destroyed before Core. The exceptions are `AfterCoreDestroyedP` and `WithoutCoreP`, which record nothing.
  - Lambdas that capture block locals belong to actors that are destroyed or unparented before those locals go out of scope (`:1196`).
  - Recorders left on on-scene actors cannot fire during teardown.
- Exceptions: the `SwitchParent` on-scene assert is satisfied. No other assert path is reachable.

### dali-adaptor: compile

- `string-utils.h` was already included in `adaptor-impl.cpp` (`:35`) and is added to `bridge-accessible.cpp` (`:24`).
- The dali-core symbols it needs exist:
  - `ToDaliStringView(const std::string&)` is inline (core `string-utils.h:243`).
  - `ToStdString(String&&)` is exported (`:60`).
  - `Integration::Core` and `Actor` are `DALI_CORE_API` classes (`core.h:243`, `actor.h:278`).
- `mCore` is an `Integration::Core*` (`adaptor-impl.h:779`).
- The ternary at `bridge-accessible.cpp:62` yields a `const std::string` prvalue, which is valid.
- Every getter is `const`.
- There is no shadowing: other functions in the file already take an `actor` parameter (`:430`).

### dali-adaptor: Start

- Every start path goes through `Adaptor::Start`: `ApplicationController` (`application-controller-impl.cpp:171`), `OffscreenApplication` (`offscreen-application-impl.cpp:87`), and the public `Adaptor::Start`.
- The `READY` guard (`:344-348`) runs before the new call.
- `mCore` is created in `Initialize` (`:220`) on the thread marked as the UI thread (`:186`).
- The call (`:354`) comes after `EnsureLocale` and before `bridge->Initialize()` (`:363-367`), so the bridge never sees an empty application language.

### dali-adaptor: UpdateLocale

- Callers are `NotifyLanguageChanged` (`:1405-1410`) and `SetApplicationLocale` (`:1572-1581`, which rejects an empty locale). `UpdateLocale` has no early return.
- The Core call is the last statement, after `LocaleChangedSignal`, which the dali-ui and dali-toolkit localization and text handlers use. This is the order of design §5.2 and §6.7.
- It passes the live `Locale::GetLocaleName()`, not the argument. A re-entrant `SetApplicationLocale` from a handler therefore leaves no stale notification behind.
- If the framework language event arrives between adaptor creation and `Start` (`PreLanguageChanged` checks only `IsAvailable()`), the first value is stored silently and `Start` then passes the same value, which is a no-op.
- Note for handler authors: inside `LocaleChangedSignal`, `GetEffectiveLanguage()` still returns the previous application language. This is the order the design asks for.

### dali-adaptor: AddWindow and SetRootLayoutDirection

- There is no early return, and behaviour is unchanged for root layers without an explicit language.
- Every SceneHolder goes through `AddWindow` (`window.cpp:68`, `window-devel.cpp:61`, `offscreen-window.cpp:53`, public `adaptor.cpp:105`). The default window is added in the constructor and handled by `SetRootLayoutDirection` at `Start`.
- With multiple windows, each root layer is checked on its own, and `mRootLayoutDirection` is still updated for later windows.
- `GetLanguage()` without the explicit bit does not touch the table.
- A root layer with no scene asserts in `GetLanguage()` exactly where `SetProperty` asserted before. `SetAdaptor()` runs first anyway (`:703`).
- These are the only writers of a root-layer `LAYOUT_DIRECTION` (`:709`, `:1650`).

### dali-adaptor: threads

- `Start`, `AddWindow`, `SetRootLayoutDirection` and `UpdateLocale` run on the thread that owns Core's thread-local storage:
  - Tizen dual-thread mode posts the language event to the UI thread (`appmodel-normal-tizen.cpp:367-381`).
  - Single-thread mode handles it on the main loop (`:454-457`, `:614-633`).
- The bridge has no D-Bus thread of its own: there is no thread creation under `bridge/dbus`. Its gdbus handlers are registered (`dbus-wrapper-gdbus.h:1100`) from the event thread. The same handlers already depend on thread-local state (`SceneHolder::Get` uses the thread-local adaptor, `scene-holder-impl.cpp:715-726`).
- So `GetEffectiveLanguage()` reads the correct table. If the bridge were ever dispatched on another thread, it would return `""` and erase the attribute instead of asserting. That is a quiet failure, but no new thread requirement.

### dali-adaptor: accessibility

- The same two call sites cover the same objects as before.
- Objects without an actor keep `LocaleState`.
- An empty value still erases the attribute.
- An app that never sets a language gets the same value as before, except after `TextAbstraction::SetLocale` (A1).
