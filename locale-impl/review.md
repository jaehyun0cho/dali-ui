# Review: Actor language (dali-core, dali-adaptor)

Reviewer stage of the Architect -> Implementer -> Reviewer pipeline. Independent, adversarial, static only.

- dali-core: `/home/jae/dali/dali-core-language` (branch `AddActorLanguage`, HEAD `9492eaff5`, 19 changed files, 2 new + 2 new test files)
- dali-adaptor: `/home/jae/dali/dali-adaptor-language` (branch `AddActorLanguage`, HEAD `773bef06b`, 3 changed files)
- Inputs: design `/home/jae/ai/locale-subtree-design.md` (authoritative), plan `/home/jae/ai/locale-impl/plan.md` with gate decisions Q1/Q2/Q3, implementer notes `/home/jae/ai/locale-impl/implementation.md` (treated as claims; each one used below was re-checked in the code).

Method: read every changed hunk and every new file in full; read the surrounding code each change depends on (`ActorParentImpl::AddChild/Remove/RemoveAll/UnparentChildren/InsertChild`, `Actor::SetParent/~Actor/SwitchParent/Add/Insert*`, `Scene::Initialize/~Scene/Discard`, `Core` constructor/destructor, `ThreadLocalStorage`, `ConstString`, `StringView`, `String`, `BaseSignal` emit/destructor, `SignalMixin`, `IntrusivePtr`, test utilities, adaptor `Start/UpdateLocale/AddWindow/SetRootLayoutDirection/NotifyLanguageChanged`, `Locale` context, `BridgeAccessible`). Hand-traced all 39 UTCs against the implemented code. Nothing was built, compiled or run. Read-only commands only: `git diff`, `grep`, `sed`, `git clang-format --diff <base>` and `clang-format --dry-run` (both repos' `.clang-format`, clang-format 21.1.8).

Verdict at the end: **PASS** (0 BLOCKING, 5 NON-BLOCKING).

---

## 1. Design rules -> code

| Rule (design) | Code | Result |
|---|---|---|
| §2 value stored as given, not parsed; `""`/`INHERIT_LANGUAGE` clears | `actor.cpp:716-721` (`ConstString::SetString`: empty -> null, `const-string.cpp` `SetString`), `actor-impl.cpp:2066-2095` | OK |
| §2/§6.2 effective = first explicit up the parent chain, else application language; no walk without explicit languages; `""` before the first value; root layers and detached actors alike | `actor-language-table.cpp:76-90` | OK |
| §2 comparison as strings | all stored values interned `ConstString`, empty always null (`actor.cpp:719`, `core-impl.cpp:373-374`, normalization `actor-impl.cpp:2074-2077`, `actor-language-table.cpp:127-130`), so pointer equality == string equality (`const-string.h:104-109`) | OK |
| §6.1/§6.3 one explicit bit + one signal bit in the existing bitfield; values in a Core-owned, event-thread table; Actor does not grow | `actor-impl.h:2679-2680`, init `actor-impl.cpp:1619-1620` (declaration order kept); table `core-impl.h` member, created `core-impl.cpp:213` (after the object registry, before any actor can exist), reset `:270` (TLS removed first at `:237`) | OK; size analysis in §5 |
| §6.3 signal + last-notified value created at first `LanguageChangedSignal()` = effective at that time | `actor-impl.cpp:1437-1443`, `actor-language-table.cpp:92-104` | OK |
| §6.4 traversal only when `SetLanguage` changes the start actor's effective language, and on attach; start actor included; explicit descendants skipped with their subtrees | `actor-impl.cpp:2095-2102`, `actor-parent-impl.cpp:144-153` (last statement of the attach block), `:728-746` | OK |
| §6.4 attach paths | `Actor::Add` -> `ActorParentImpl::Add` -> `AddChild`; `InsertAbove/Below` -> `InsertChild` -> `AddChild` (fresh insertion only; the pure reorder path `actor-parent-impl.cpp:531-552` does not traverse); `SwitchParent` -> `Add(*this, false)` (traverses regardless of `notify`); `Scene::Add` -> root layer `Add`. `SetParent(non-null)` is only called from `AddChild` (grep) | OK |
| §6.4 skip test (no signals, or no explicit and all last-notified == application) | `IsTraversalRequired()` `actor-language-table.cpp:112-115`, used by both traversals | OK |
| §6.5 collect `ActorPtr`s, emit after the walk in order, re-check right before each emission, update then emit | `Emit`/`EmitIfChanged` `actor-language-table.cpp:117-123`, `:196-219` | OK |
| §6.6 no emission on `Remove`, `Unparent`, `RemoveAll`, parent destruction, Scene teardown, Core shutdown | no language code on those paths (`actor-parent-impl.cpp:158-245`, `:303-312`, `scene-impl.cpp:79-110`); during `~Core` `Get()` is null | OK |
| §6.7 adaptor call at `Start` right after `EnsureLocale` and at the end of `UpdateLocale`; scan signal entries only, collect then emit; first non-empty value silent (only last-notified values fixed); recount on every change incl. the first | `adaptor-impl.cpp:351-354`, `:1593-1596`; `actor-language-table.cpp:125-166` | OK |
| §6.8 cleanup in `~Actor` inside the existing `IsCoreRunning()` guard | `actor-impl.cpp:1650-1659` | OK |
| §6.9 language never affects `LAYOUT_DIRECTION` | no direction code in core; UTC `UtcDaliActorSetLanguageKeepsLayoutDirectionP` | OK |
| §5.4 + gate Q2: adaptor never writes the direction of a root layer that has an explicit language | `SetRootLayoutDirection` `adaptor-impl.cpp:1646-1649`; `AddWindow` `:705-710`; these are the only two writers of `LAYOUT_DIRECTION` in dali-adaptor (grep) | OK |
| §7 accessibility: same objects (`GetAttributes` root layer only, `GetReadingMaterial` every object), value = effective language of the object's actor, same empty handling | `bridge-accessible.cpp:59-70`, `:632`, `:1192` | OK |
| Gate Q1: no type-registry signal name | `DoConnectSignal` and the class Signals table unchanged | OK |
| Gate Q3: `SetLanguage` doc states the value format only | `actor.h:2285-2311` | OK |
| User decisions: "Language" for new names, old names kept; no translation API, no text/Label change, no app-level signal, no "follows application language?" query (only the internal `HasExplicitLanguage()`); dali-ui unchanged (`git status` clean, no name hits); non-virtual public members only; `@SINCE_3_0.4` (6 tags, version 3.0.3 in `dali-core-version.cpp`); no other framework named (diff grep); no new `friend` (diff grep) | — | OK |

### Counter (I3) on every transition
`mDifferentLastNotifiedCount` = number of entries whose last-notified value differs from the application language.
- entry creation: +1 iff value != app (`:97-101`);
- emission: `SetLastNotifiedLanguage` adjusts against the current app value (`:183-194`);
- application change (incl. first arrival): reset to 0 and recounted after the silent update (`:144-163`); entries collected for emission are counted with their old value and adjusted by the later `SetLastNotifiedLanguage`, which compares with the new app value — consistent;
- nested application change from a callback: recounts from zero; outer emissions then adjust against the newest value — consistent;
- destruction: -1 iff the erased entry differs (`:175-178`); dying actors skipped by the scan are still counted and removed later — consistent;
- set/clear explicit: no change (count depends only on last-notified values) — correct by definition.
No path writes `lastNotifiedLanguage` without the count except the silent write at `:152`, which happens before that entry is counted. No underflow path found.

## 2. Re-entrancy and lifetime
- Traversals (`CollectLanguageChanges`, the application scan) run no user code, so `mChildren` and `mSignalEntries` iteration is safe; all emission happens afterwards from a local `ActorContainer`.
- `ActorPtr`s keep collected actors alive; `EmitIfChanged` also holds a `Dali::Actor` during `Emit`, so the entry (erased only by `~Actor`) and its `BaseSignal` cannot be destroyed during their own emission (no "Invalid destruction of Signal during Emit()").
- `std::unordered_map` is node based: `try_emplace` (rehash) or erase of other entries from callbacks keeps `SignalEntry& entry` and `FlagScope::mFlag` valid; `iter` is not used after a callback.
- `emitting` flag: a nested emission for the same actor is skipped and the outer loop re-checks after the callback returns, so the nested `BaseSignal::Emit` refusal ("Cannot call Emit() from inside Emit()") never loses a value. Traced for ancestor `SetLanguage`, own `SetLanguage`, attach of a collected actor, `Unparent` of a collected actor, dropping the last handle, creating new signals, nested `NotifyApplicationLanguageChanged`.
- Dying actors: refcount is 0 for the whole destructor chain; the scan skips them before creating an `ActorPtr` (`:154`); traversals cannot reach them (a parent always holds a reference; downward walks only).
- Core gone: `Get()` null -> `SetLanguage` no-op, getters empty, `~Actor` skips, `AddChild` skips, `LanguageChangedSignal()` asserts (see N1). Table destruction destroys the signals, which notify their trackers (`base-signal.cpp` destructor), so trackers outliving Core are safe (UTC `UtcDaliActorLanguageAfterCoreDestroyedP`).
- Adaptor: the `StringView` of `Locale::GetLocaleName()` is interned in `Internal::Core::NotifyApplicationLanguageChanged` before any callback, so a callback calling `SetApplicationLocale` cannot invalidate it; a nested `UpdateLocale` makes the outer call pass the current (same) value -> no-op.

## 3. Strings
`ToStringView` (`actor-language-table.h:39-42`) gives a view into the process-lifetime string pool (`const-string.h:38-40`), so the `StringView` passed to slots never dangles; a null `ConstString` gives an empty view (`dali-string-view.cpp:66-76`) and an empty `Dali::String` (`dali-string.cpp:71-81`). Overloads checked: `ConstString::SetString(Dali::StringView)` exact; `ToStdString(String&&)` chosen for the prvalue in `bridge-accessible.cpp:62`; `ToDaliStringView(const std::string&)` exact in the adaptor.

## 4. Compile-by-inspection
- Includes/declarations: forward declarations in `core-impl.h`, `thread-local-storage.h`, `actor-parent-impl.h`; `OwnerPointer<ActorLanguageTable>` is only destroyed/assigned in `core-impl.cpp` where the type is complete (same pattern as the other `OwnerPointer` members); `ThreadLocalStorage` is an existing friend of `Internal::Core`; `ActorParentImpl` is an existing friend of `Internal::Actor` (`child->mParentImpl` as in `InheritLayoutDirectionRecursively`); access sections verified (`actor-impl.h` public at `:1416`/`:2249`, `actor-parent-impl.h` public until `:319`).
- Const-correctness: `GetEffectiveLanguage(const Actor&)` uses `Actor* GetParent() const`; key types (`const Actor*` / `Actor*`) match every `find/erase/[]/try_emplace` call.
- Library flags `-Wall -Wextra -Werror -Werror=shadow -Wold-style-cast -Wnon-virtual-dtor -Woverloaded-virtual`: no shadowing of locals, parameters, data members or file-scope names (checked per function, incl. structured bindings); no C-style casts; no virtuals; unused parameters allowed.
- `bridge-accessible.cpp:62` conditional (`std::string` prvalue vs `const std::string` lvalue) is well formed: only the second operand converts (same class, cv-qualification rule), result is a `const std::string` prvalue copied into `locale`.
- `static constexpr const char* INHERIT_LANGUAGE = ""` is a C++17 inline variable; public headers already require C++17.
- Sources: `file.list` is the only source list (grep); both test files registered in their `TC_SOURCES`; `retriever.sh` `tc_names` pattern matches 34 + 5 `int Utc...(void)` functions plus `..._startup(void)`/`..._cleanup(void)`; no duplicate test names in either suite (grep).
- Test helpers exist: `TestApplication::GetCore()` (`test-application.h:66`), `GetScene()`, `TestRenderSurface`, `DALI_TEST_EQUALS` overloads for `(const Dali::String&, const char*)`, `(const std::string&, const char*)`, `(size_t, uint32_t)`, template for `Actor`/`unsigned`; `DALI_TEST_ASSERT(DaliException&, std::string, const char*)`; `DALI_ASSERT_ALWAYS` throws `DaliException` with the stringified condition (`dali-common.h:189-194`).

## 5. ABI
- Public `Actor`: one typedef, one `static constexpr` member, four non-virtual functions; `Integration::Core`: one non-virtual function. No exported signature changed.
- `Internal::Actor` size: two `bool : 1` bits after `mIgnored` land in byte N+57 bits 2-3 (N = offset of `mName`); the plain-enum bitfields (4-byte units; enums verified without fixed underlying type) move from bits 10-22 to 12-24 of unit [N+56, N+60); `mBlendEquation : 17` already did not fit (23+17 > 32) and still starts at N+60; `mOffScreenRenderableBitField` stays at N+63. Size unchanged. `ActorParentImpl` (embedded) gained no data member.

## 6. Public docs
Doxygen of `INHERIT_LANGUAGE`, `SetLanguage`, `GetLanguage`, `GetEffectiveLanguage`, `LanguageChangedSignal` and `Integration::Core::NotifyApplicationLanguageChanged` match design §2/§3/§5.1 (value format, string comparison, no direction/number/date change, Get vs GetEffective like the layout direction pair, connect-before-SetLanguage, re-check). The signal doc carries the §2 row verbatim. `@SINCE_3_0.4` on all six public additions; none on the integration API (consistent with `core.h`). See N3-N5 for minor accuracy points.

## 7. dali-adaptor
`Start`: call placed between `Locale::EnsureLocale()` and `UpdateShapingLanguage()` (`adaptor-impl.cpp:351-354`). `UpdateLocale`: last statement, after `LocaleChangedSignal().Emit` (`:1590-1596`); both callers (`NotifyLanguageChanged`, `SetApplicationLocale`) reach it. Value: `Locale::GetLocaleName()`, the same function `Integration::LocaleContext::GetLocaleName()` returns. `SetRootLayoutDirection` and `AddWindow` skip explicit-language roots while `mRootLayoutDirection` is still updated. Accessibility: same objects, same erase-on-empty, objects without an actor keep `Locale::GetLocaleName()`. `mCore` exists from `Initialize()` to `~Adaptor`. The adaptor UTC harnesses use a stub `Adaptor` (`adaptor-test-adaptor-impl.cpp`), so no existing adaptor UTC is affected and none can cover these lines (plan 6.3).

## 8. Tests (hand traces)
All 34 public and 5 internal UTCs were traced against the code; every expected value matches the implemented behaviour, and none depends on the unspecified map order (`UtcDaliActorLanguageChangedSignalApplicationLanguageP` and `...CallbackDestroyP` (b) check per actor; the latter yields exactly one `"fr_FR"` record in either order). Notable traces:
- `...CallbackSetLanguageP` (`:965`): first = [ar_EG, ja_JP], second = [ja_JP] via the `emitting` skip and outer re-check.
- `...CallbackSetOwnLanguageP` (`:1007`): [xx_XX, en_US].
- `...RecountP` (`:896`) and internal `...RecountP` (a): would fail without the recount on a later change (count would drop to 0 and the attach would not traverse), so they guard that rule.
- `...SceneDiscardP` (`:740`): follows the existing `UtcDaliSceneDiscard` pattern; the child is unparented by `~Scene` without emission and receives `"ko_KR"` on the next `Scene::Add`.
- `...AfterCoreDestroyedP` (`:1267`): signals are destroyed with Core and disconnect the outside tracker (count 0); getters empty; `SetLanguage` no-op.
Coverage notes (optional, not findings): no UTC exercises a nested `NotifyApplicationLanguageChanged` from a callback, or the `ReferenceCount() > 0` skip (would need a `CustomActorImpl` destructor hook); adaptor and accessibility lines are untestable with the current harnesses (plan 6.3, R5).

## 9. Style
`git clang-format --diff <base>` reports no changes in either repo; `clang-format --dry-run` on the four new files reports nothing. The only touched pre-existing line is the `mIgnored` comment re-alignment forced by clang-format (`actor-impl.h:2678`). No unrelated diffs, no debug leftovers, copyright headers 2026.

---

## Findings

### BLOCKING
None.

### NON-BLOCKING

**N1 — `LanguageChangedSignal()` throws when Core is gone, unlike every other Actor signal accessor.**
- Where: `dali/internal/event/actors/actor-impl.cpp:1437-1443` (`DALI_ASSERT_ALWAYS(table && ...)`); public doc `dali/public-api/actors/actor.h:3189` only says `@pre The Actor has been initialized.`; codified by `UtcDaliActorLanguageChangedSignalWithoutCoreN` (`utc-Dali-ActorLanguage.cpp:1309`).
- Promise: robustness of handles that outlive Core (design §6.6/§6.8 make every other language path silent after Core shutdown). This was a plan decision, so it is not a spec violation.
- Scenario: an app object holding an `Actor` disconnects explicitly in its destructor (`mTitle.LanguageChangedSignal().Disconnect(this, &App::OnLanguage)`) and that destructor runs after `~ApplicationController` reset the Adaptor (`application-controller-impl.cpp:116`, Core deleted). `DALI_ASSERT_ALWAYS` throws `DaliException` (`dali-common.h:189-194`) from a destructor -> `std::terminate` at exit. The same code with `TouchedSignal()` works because that signal lives in the actor.
- Fix (either): add `@note`/`@pre` "Core must be running on this thread; otherwise an assertion is raised"; or return an inert per-thread `LanguageChangedSignalType` when `Get()` is null (no entry, no bit) and update the N test accordingly.

**N2 — The first-arrival recount is not discriminated by its tests.**
- Where: internal `UtcDaliInternalActorLanguageTableRecountP` part (b) (`utc-Dali-Internal-ActorLanguageTable.cpp:189-211`) and public `UtcDaliActorLanguageChangedSignalRecountFirstApplicationLanguageP` (`utc-Dali-ActorLanguage.cpp:934-963`).
- Rule: design §6.7 last sentence (recount "처음 정해질 때 포함"); plan 6.2 I4 claims the first arrival is checked.
- Scenario: with the recount at `actor-language-table.cpp:144`/`:159-162` removed for the first arrival only, the follower is "" -> "ko_KR" (never counted before or after) and the child stays "ar_EG" (counted before and after), so the count is 1 either way and both tests still pass.
- Fix: before the first `Notify("ko_KR")`, add an entry whose last-notified value equals the coming application language (e.g. a child under an explicit `"ko_KR"` parent): count 2 before; expect 1 after (it would stay 2 without the recount).

**N3 — Endless re-emission is not warned about in the public doc.**
- Where: `actor.h:3192-3195`; loop `actor-language-table.cpp:210-218`.
- Promise: plan R1 says the endless case is "documented in the signal's @note"; the note only says the signal is emitted again after the callback returns.
- Scenario: a callback that sets its own actor (or an ancestor) to a different language on every call never lets `EmitIfChanged` return (hang).
- Fix: append one sentence, e.g. "A callback must not change the language on every emission, or the emission does not end."

**N4 — Corner case where an actor with an explicit language is notified on an application-language change (doc sentence vs. the core rules).**
- Where: doc `actor.h:3183-3185` (design §2 row, verbatim); behaviour from `actor-impl.cpp:2097` (design §6.4: traverse only if the start actor's effective language changes) and `actor-language-table.cpp:148-157` (design §6.7: every entry whose effective differs from its last-notified value).
- Scenario (application "ko_KR"): `Q.SetLanguage("ja_JP"); Q.Add(P); P.Add(C); C.LanguageChangedSignal()` (last "ja_JP"); `Q.Remove(P)` (no emission by design, C now stale); `P.SetLanguage("ko_KR")` (P's effective stays "ko_KR" -> no traversal, nothing emitted although C's effective "ko_KR" differs from its last "ja_JP"); `Notify("fr_FR")` -> C, which has an explicit ancestor, receives "ko_KR". The value is correct and never outdated, and the implementation follows design §6.4/§6.7 exactly, so no code change is needed.
- Fix: optional — ask the design owner whether the §2 sentence should be qualified (it assumes up-to-date last-notified values; detached subtrees catch up at the next attach or application change). Not a code defect.

**N5 — Integration doc imprecision.**
- Where: `dali/integration-api/core.h:308` "The first language received is stored without emission."
- Behaviour: only the first non-empty value is silent; an empty value before it is ignored (`actor-language-table.cpp:127-139`), and an empty value after it is notified (UTC `UtcDaliCoreNotifyApplicationLanguageChangedP`).
- Fix: "The first non-empty language received is stored without emission."

### Accepted risks re-checked (not counted)
- Plan R4: `~Actor` on a non-event thread skips the cleanup (`IsCoreRunning()` is thread-local) and leaves a dangling key that the next application-language scan dereferences. Same unsupported situation the existing code already logs as an error (`actor-impl.cpp:1640-1643`).
- Plan R2/R3/R6/R8 behave as the plan states (silent first value updates stale entries; re-check of a collected-then-detached actor sends its current value; `TextAbstraction::SetLocale` bypasses Core; map-order emission on application change).

## Verdict
**PASS** — no BLOCKING findings. 5 NON-BLOCKING findings (N1-N5); N1 and N2 are the ones worth addressing before the commits.

---

## Re-review after fix round 1

Scope: the fix round for N1, N2, N3 and N5 (`implementation.md` §5), dali-core only. Static review; nothing was built, compiled or run. Read-only commands only: `git diff`, `git status`, `grep`, `sed`, `git clang-format --diff HEAD`, `clang-format --dry-run`.

### What changed in the round
- Exactly 9 Edit operations in 5 files, enumerated from the fix-round implementer's own tool calls (its shell commands only read files, apart from appending to `implementation.md`): `actor-impl.cpp` (1), `actor.h` (2; the second rewords the note added by the first), `core.h` (1), `utc-Dali-ActorLanguage.cpp` (3), `utc-Dali-Internal-ActorLanguageTable.cpp` (2; the second rewords a comment). File times agree: only these 5 files changed after the first review (11:10-11:14); the other 14 dali-core files and the 3 dali-adaptor files are older (10:11-10:29). `git diff --cached` is empty and there are no untracked files. No unrelated edits.

### N1 — inert signal without Core: done, correct
- Code `dali/internal/event/actors/actor-impl.cpp:1437-1451`: the assert is gone; `if(DALI_UNLIKELY(!table))` returns `*inertSignal`, a `static auto* const` allocated with `new` and never deleted (`:1446-1447`). The return comes before `mHasLanguageSignal = true` and `GetLanguageChangedSignal()` (`:1449-1450`), so no table entry and no bit. With a table, the path is the old one minus the assert.
- Static initialization: a block-scope static is initialized once and thread-safely (C++11); no `-fno-threadsafe-statics` in `build/tizen/CMakeLists.txt:177-219` or `packaging/dali.spec:141-170`, no `/Zc:threadSafeInit-` for MSVC. The pointer is trivially destructible, so a first use during static destruction at exit is fine and no exit-time destructor exists. The one object is shared by every Core-less caller; concurrent Connect/Disconnect from two Core-less threads would race like any DALi signal, which is outside the event-thread contract (`~Actor` already logs non-UI-thread use, `actor-impl.cpp:1648-1651`). dali-adaptor already uses the same pattern: `KeyboardRepeatSettingsChangedSignal()` orphan signal (`dali-adaptor-language/dali/internal/window-system/common/window-system-impl.cpp:112-123`, static at `:119`).
- Never emitted: the only emitter is `EmitIfChanged()` on table entries (`actor-language-table.cpp:196-219`); grep finds no caller of `Actor::LanguageChangedSignal()` in dali-core or dali-adaptor besides the public forwarder (`actor.cpp:1014-1017`).
- Lifetime, traced through the signal code:
  - Real signal connected while Core runs: `~Core` removes the TLS (`core-impl.cpp:237`) and resets the table last (`:270`); the entry's `~SignalMixin` deletes its `BaseSignal`, whose destructor calls `connection.Disconnect(this)` for every live node (`base-signal.cpp:367-404`) -> `tracker->SignalDisconnected()` (`signal-slot-connections.cpp:36-48`) erases the record (`connection-tracker.cpp:199-210`). A later `Disconnect()` reaches the inert signal: `Impl()` creates its `BaseSignal` lazily (`dali-signal.h:181-188`), `OnDisconnect()` finds nothing and only deletes the temporary callback (`base-signal.cpp:535-560`). No abort path.
  - `Disconnect()` during `~Core` between `:237` and `:270` (e.g. a custom actor destructor while `mScenes.clear()` runs at `:250`): inert no-op; the real connection is then removed by whichever comes first, `~ConnectionTracker` -> `DisconnectAll()` -> `SlotDisconnected()` on the still-alive real signal (`connection-tracker.cpp:146-166`, `base-signal.cpp:563-575`), or the table reset. Before the fix this path threw.
  - Trackers connected to the inert signal and destroyed later, even during static destruction: `SlotDisconnected()` on the never-freed inert `BaseSignal` finds the node. A second connect of the same callback through another actor is de-duplicated by `OnConnect()` without telling the tracker (`base-signal.cpp:497-533`), so tracker and signal stay consistent.
- Compile-by-inspection: `DALI_UNLIKELY` (`dali-common.h:90-95`; `DALI_LIKELY` is already used in this file); the `Dali::Actor::` qualification is needed inside `Internal` and used; const pointer to a non-const object, so returning a non-const reference is fine; `inertSignal` is the only use of that name in `dali/` (no shadowing); nothing unused; no include needed.
- Doc `actor.h:3197-3199`: accurate (never emitted; connecting and disconnecting are safe). `@copydoc` carries it to `actor-impl.h:1957-1960`.
- Test `UtcDaliActorLanguageChangedSignalWithoutCoreP` (`utc-Dali-ActorLanguage.cpp:1340-1394`, helper `LanguageReceiver` `:71-87`), traced: tracker count 1 inside the scope; 0 after `~TestApplication` (`delete mCore`, `test-application.cpp:99-108`); `Disconnect()` no-op; connect -> tracker 1, signal 1 (`mActiveCount`, `base-signal.h:116-130`); `SetLanguage()` no-op; disconnect -> 0 and `Empty()`; the functor connection is removed by `~ConnectionTracker`; no record. With the old assert, the first call inside `try` throws `DaliException` -> caught -> `TET_FAIL`, so the test discriminates N1. `DALI_TEST_*` failures throw `const char*`, which the `catch` does not swallow (`test-harness.cpp:268`). Every harness mode runs one test case per process (`test-harness.cpp:316`, `:410`, `:483`; single-name mode `:633`), so the shared signal starts empty, and the test leaves it empty. Overloads: `(uint32_t, 1u)` -> template exact match; `(size_t, 0u)` -> `(size_t, uint32_t)` (`dali-test-suite-utils.h:246`).

### N2 — first-arrival recount tests: done, correct
- Internal `UtcDaliInternalActorLanguageTableRecountP` part (b) (`utc-Dali-Internal-ActorLanguageTable.cpp:189-225`); the application language starts empty (`TestApplication` sets none):

  | Step | follower | child | sameChild | count |
  |---|---|---|---|---|
  | signals created | "" | "ar_EG" | "ko_KR" | 0 -> 1 -> 2 (`:204`, `:212`) |
  | `Notify("ko_KR")`: silent, reset + recount (`actor-language-table.cpp:144-163`) | -> "ko_KR" (0) | "ar_EG" (1) | "ko_KR" (0) | 1 (`:216`) |
  | both explicit parents destroyed | | | | explicit 0, count 1, traversal required (`:222-224`) |

  Without the first-arrival recount (no reset, no recount) the count stays 2 and `:216` fails; with a reset but no recount it is 0 and `:216` fails. Discriminating as required.
- Public `UtcDaliActorLanguageChangedSignalRecountFirstApplicationLanguageP` (`utc-Dali-ActorLanguage.cpp:952-994`): no record at the first arrival (`:976`); after both explicit parents are destroyed, `Scene.Add(child)` traverses (count 1) and emits (child, "ko_KR") (`:983-985`); `Scene.Add(sameChild)` does not traverse (explicit 0, count 0) and emits nothing (`:989-990`). Expectations correct. It fails for a reset without recount (count 0 -> no traversal -> `:983`). A count that is too high (no reset, no recount) cannot be observed through the public API: the count is read only by `IsTraversalRequired()` (`actor-impl.cpp:2105`, `actor-parent-impl.cpp:148`), and a traversal emits only where the effective language differs from the last-notified value. I re-derived the implementer's argument (before the first non-empty value, no entry can have last notified "" with a non-empty effective language, so the stale count can only be too high) and agree. "Where possible" is met; the internal test is the guard.

### N3 — done
`actor.h:3195-3196` matches plan R1 (`plan.md:1291`) and the loop at `actor-language-table.cpp:210-218`.

### N5 — done
`core.h:308` "The first non-empty language received is stored without emission." matches `actor-language-table.cpp:127-139` and the `mApplicationLanguageReceived` doc (`actor-language-table.h:203`); `ActorLanguageTable::NotifyApplicationLanguageChanged()` copies the doc (`@copydoc`).

### Regression
Library code changed only in `Actor::LanguageChangedSignal()`, and only on the no-table branch. Every other `LanguageChangedSignal()` call in the public tests runs inside a `TestApplication` scope (grep); `UtcDaliActorLanguageAfterCoreDestroyedP` uses only getters, `SetLanguage()` and `Reset()` after Core. The 32 untouched public tests, the 4 untouched internal tests and the other code paths were not edited in this round (edit list and file times), so the first review's traces stand. N4 remains a wording question for the design owner (no code change expected).

### Format and registration
- `git clang-format --diff HEAD`: "clang-format did not modify any files"; `clang-format --dry-run` (21.1.8) on the 5 touched files: no output.
- Retriever patterns: 34 `^int .*\(void\)` in the public file and 5 in the internal file, 0 empty argument lists, startup/cleanup present; no duplicate `Utc...` name in either suite; `WithoutCoreN` and "requires the Core" no longer appear under `automated-tests/` or `dali/`. CMake lists unchanged (same file names).

### Findings

BLOCKING: none.

NON-BLOCKING:
- **R1 — `HasLanguageSignal()` `@return` is no longer exact.** `dali/internal/event/actors/actor-impl.h:2331` says "True if LanguageChangedSignal() has been called on the actor", but a call without Core now returns the inert signal without setting the bit, so the function returns false although the method was called. Not observable: the bit is read only while a table exists (`actor-parent-impl.cpp:730`; `~Actor` inside `IsCoreRunning()`), so this is wording only. Optional fix: "True if LanguageChangedSignal() has created the signal of the actor in the ActorLanguageTable".

Note (not a finding): `plan.md:739` and `:1177` still describe the removed assert and the old N test; they are pipeline documents superseded by fix round 1.

### Verdict
**PASS** — 0 BLOCKING, 1 NON-BLOCKING (R1, optional wording). N1, N2, N3 and N5 are done as specified, and nothing else changed.
