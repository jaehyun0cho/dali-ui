# Implementation: Actor language (dali-core, dali-adaptor)

Plan: `/home/jae/ai/locale-impl/plan.md`. Design: `/home/jae/ai/locale-subtree-design.md`.
Status: all changes are uncommitted working-tree changes (new files added with `git add -N`). Nothing was built, compiled or run (user decision). Static checks done: re-read of every changed region, identifier greps, `git clang-format --diff` (no changes left) and whole-file `clang-format` comparison of every changed `.h/.cpp` (all conform), and the test retriever's own awk (`tc_names` from `automated-tests/scripts/retriever.sh`) on both new test files (34 + 5 cases, correct startup/cleanup, rc=0).

## 1. Files

### dali-core: `/home/jae/dali/dali-core-language` (branch `AddActorLanguage`, base `9492eaff5`). Commit C1 = all of these.

| File | Purpose |
|---|---|
| `dali/public-api/actors/actor.h` | `LanguageChangedSignalType`, `INHERIT_LANGUAGE`, `SetLanguage`/`GetLanguage`/`GetEffectiveLanguage`, `LanguageChangedSignal` with doxygen and `@SINCE_3_0.4` |
| `dali/public-api/actors/actor.cpp` | Forwarders; `SetString` keeps "" as the null `ConstString`; `ToStringView` for the getters |
| `dali/integration-api/core.h`, `core.cpp` | `Integration::Core::NotifyApplicationLanguageChanged(StringView)` (non-virtual, layout unchanged) |
| `dali/internal/common/core-impl.h`, `core-impl.cpp` | Owns `OwnerPointer<ActorLanguageTable>` (created after the object registry, reset in the "don't care" block of `~Core`); forwards the application language; `GetActorLanguageTable()` for TLS |
| `dali/internal/event/common/thread-local-storage.h`, `.cpp` | `GetActorLanguageTable()` |
| `dali/internal/event/actors/actor-language-table.h`, `.cpp` (new) | `ActorLanguageTable` (explicit languages, signal entries with last-notified value and `emitting` flag, application language, counters, `Emit` with re-check, application-language scan), `Internal::ToStringView` |
| `dali/internal/file.list` | Adds `actor-language-table.cpp` |
| `dali/internal/event/actors/actor-impl.h`, `.cpp` | Two bits after `mIgnored` (size unchanged), `SetLanguage`/`GetLanguage`/`GetEffectiveLanguage`/`LanguageChangedSignal`/`HasExplicitLanguage`/`HasLanguageSignal`, cleanup in `~Actor` inside the `IsCoreRunning()` guard |
| `dali/internal/event/actors/actor-parent-impl.h`, `.cpp` | `CollectLanguageChanges` (public), attach traversal at the end of `AddChild` |
| `automated-tests/src/dali/utc-Dali-ActorLanguage.cpp` (new) + `CMakeLists.txt` | 34 public UTCs (plan 6.1) |
| `automated-tests/src/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp` (new) + `CMakeLists.txt` | 5 internal UTCs (plan 6.2) |

### dali-adaptor: `/home/jae/dali/dali-adaptor-language` (branch `AddActorLanguage`, base `773bef06b`)

| File | Commit | Purpose |
|---|---|---|
| `dali/internal/adaptor/common/adaptor-impl.cpp` | A1 | Core gets `Locale::GetLocaleName()` in `Start()` and at the end of `UpdateLocale()`; `SetRootLayoutDirection()` and `AddWindow()` skip root layers that have an explicit language |
| `dali/internal/adaptor/common/adaptor-impl.h` | A1 | Doc notes on `AddWindow`, `UpdateLocale`, `SetRootLayoutDirection` |
| `dali/internal/accessibility/bridge/bridge-accessible.cpp` | A2 | `dali.a11y.locale` = effective language of the object's actor (same objects, same empty handling; objects without an actor keep the application locale) |

A1 and A2 touch different files, so the split is by file: A1 = every hunk of `adaptor-impl.cpp` (4 hunks: `Start` :353-354, `AddWindow` :705-710, `UpdateLocale` :1594-1596, `SetRootLayoutDirection` :1646-1649) and `adaptor-impl.h` (3 hunks: :248-249, :328, :461); A2 = every hunk of `bridge-accessible.cpp` (4 hunks: include :24, `AddLocaleAttribute` :59-62, call sites :632 and :1192).

## 2. Deviations from the plan

| # | Deviation | Reason |
|---|---|---|
| D1 | Gate decision Q2 applied: `Adaptor::AddWindow` writes the root direction only when `root.GetLanguage().Empty()` (`adaptor-impl.cpp:705-710`), with the same trailing comment text as `SetRootLayoutDirection`; `@note` added to the `AddWindow` doc (`adaptor-impl.h:248-249`). Part of A1. | Gate decision 1 (keep design 5.4: an explicit-language root layer is never touched). `continue` is not available outside the loop, so the same check is written in its positive form around the write. |
| D2 | Q1: no type-registry signal name; Q3: `SetLanguage` doc describes only the value format. | Gate decisions 2 and 3 (same as the plan defaults). |
| D3 | License header of the new files uses the standard "you may not use this file" text (as in `actor-impl.h`), not a copy of `actor-parent-impl.h:3-17`. | That header has the typo "use actor file". |
| D4 | `actor-impl.h:2678`: the trailing comment of the existing `mIgnored` line is re-aligned. | Required by clang-format once two commented bit lines follow it (verified on a scratch copy: clang-format realigns it). No other pre-existing line changed. |
| D5 | Comment of the early return in `EmitIfChanged` covers both conditions ("No signal, or a callback of this signal is running ..."); doxygen added for the table constructor/destructor and `@param` lines for the private helpers. | Accuracy of comments only; no code difference. |
| D6 | Plan 1.6 says `Signal` cannot be copied or moved. `BaseSignal` cannot, but `Signal<>` (a `SignalMixin` holding a `BaseSignal*`, `dali-signal.h:144-192`) is implicitly copyable (shallow). | No code change needed: entries are only constructed in place by `try_emplace`, never copied, and `ActorLanguageTable` copy operations are deleted. Recorded so the reviewer does not rely on the plan's wording. |
| D7 | Test details beyond the plan table (expectations unchanged): T1 also sets and clears a language; T4 adds an explicit-to-explicit overwrite ("ar_EG" -> "fr_FR") before `SetLanguage("")`; T6 adds the non-root Layer through `Integration::Scene::Add` (public `Actor::Add` asserts on a Layer child, `actor.cpp:75`) and finally restores the root layer; T11 uses app language "en_US" (plan gave none); T14 adds a move under another "ar_EG" parent, because the plan's repeated `P.SetLanguage("ar_EG")` is an early return that cannot show whether the slot-less change was recorded, and the final "ja_JP" comes from that parent; T22 adds an unrelated explicit-language actor so that the attach really traverses (otherwise `IsTraversalRequired()` is false and the attach proves nothing); T29(b) checks are independent of the unspecified map order; T31/T32 also check `ConnectionTracker::GetConnectionCount()`; internal I4 uses two sequential `TestApplication` scopes and also checks `GetApplicationLanguage()`. | Make each test prove what the plan row states. |

No other deviation: signatures, algorithms (plan 3.1-3.8), counters and invariants (plan 2), placements and the adaptor values follow the plan.

## 3. Self-check (plan sections and gate decisions -> code)

Paths: `[C]` = `/home/jae/dali/dali-core-language`, `[A]` = `/home/jae/dali/dali-adaptor-language`.

| Plan / gate | Code |
|---|---|
| 1.1 `@SINCE_3_0.4` on every new public member | `[C] dali/public-api/actors/actor.h:893, :902, :2298, :2316, :2332, :3187` (Integration API: no `@SINCE`, `core.h:300-312`) |
| 1.2(a) typedef | `[C] actor.h:893` |
| 1.2(b) `INHERIT_LANGUAGE` | `[C] actor.h:895-904` |
| 1.2(c) Set/Get/GetEffective + docs (format, no direction/number/date change, relation to layout direction) | `[C] actor.h:2285-2337` |
| 1.2(d) `LanguageChangedSignal` doc with the design 2 rule and the notes | `[C] actor.h:3168-3197`; class Signals table unchanged (Q1) |
| 1.3 public forwarders (`SetString`, `ToStringView`) | `[C] dali/public-api/actors/actor.cpp:33, :716-731, :1014-1017` |
| 1.4 `Integration::Core::NotifyApplicationLanguageChanged` | `[C] dali/integration-api/core.h:28, :300-312`; `core.cpp:82-85` |
| 1.5 `Internal::Core` member, creation, reset, forwarders | `[C] dali/internal/common/core-impl.h:27, :55, :158-161, :384-388, :438`; `core-impl.cpp:41, :213, :270, :371-376, :1051-1054` |
| 1.5 TLS accessor | `[C] dali/internal/event/common/thread-local-storage.h:46, :177-181`; `.cpp:174-177` |
| 1.6 table class, data, counters, `Get()` | `[C] dali/internal/event/actors/actor-language-table.h:34-42` (`ToStringView`), `:44-204` (class); `.cpp:51-55` |
| 1.6 file list | `[C] dali/internal/file.list:16` |
| 1.7(a) two bits after `mIgnored`, initializer order | `[C] actor-impl.h:2678-2680`; `actor-impl.cpp:1619-1620` |
| 1.7(b) declarations | `[C] actor-impl.h:1957-1960, :2302-2336` |
| 1.7(c) `LanguageChangedSignal` with assert | `[C] actor-impl.cpp:1437-1443` |
| 1.7(c) `SetLanguage`/`GetLanguage`/`GetEffectiveLanguage` | `[C] actor-impl.cpp:2066-2115` |
| 1.7(c) cleanup in `~Actor` inside `IsCoreRunning()`, before renderer removal and `UnregisterObject` | `[C] actor-impl.cpp:1652-1659` |
| 1.8 `CollectLanguageChanges` | `[C] actor-parent-impl.h:35, :286-295`; `actor-parent-impl.cpp:728-746` |
| 1.8 / 3.2 attach traversal last in `AddChild`, guarded by `child.GetParent() == &mOwner` | `[C] actor-parent-impl.cpp:24, :144-153` |
| 2 I1 explicit bit <-> map entry | `actor-impl.cpp:2084-2093` (bit set/cleared with the map), `:1654-1658` (both erased in `~Actor`) |
| 2 I2 signal bit <-> map entry | `actor-impl.cpp:1440-1442`, `:1654-1658` |
| 2 I3 different-last-notified count | `actor-language-table.cpp:97-101` (create), `:183-194` (emission), `:144-162` (recount on every application change incl. the first), `:175-178` (erase) |
| 2 I4 empty value is the null `ConstString` | `actor.cpp:719`, `core-impl.cpp:373-374` (`SetString`), `actor-impl.cpp:2074-2077`, `actor-language-table.cpp:127-130` (normalize) |
| 3.1 effective lookup (no walk without explicit languages) | `actor-language-table.cpp:76-90` |
| 3.3 `SetLanguage` traversal only when the effective language changes and `IsTraversalRequired()` | `actor-impl.cpp:2083-2102` |
| 3.4 collect (pre-order, start actor included, explicit descendants skipped) | `actor-parent-impl.cpp:728-746` |
| 3.5 skip test | `actor-language-table.cpp:112-115` |
| 3.6 emit with re-check, `emitting` flag, update-then-emit loop | `actor-language-table.cpp:117-123, :196-219` |
| 3.7 application-language scan (silent first non-empty value, recount, `ReferenceCount() > 0` skip, collect then emit) | `actor-language-table.cpp:125-166` |
| 5.1 A1 `Start()` after `EnsureLocale()` | `[A] dali/internal/adaptor/common/adaptor-impl.cpp:353-354` |
| 5.1 A1 end of `UpdateLocale()` after `LocaleChangedSignal().Emit` | `[A] adaptor-impl.cpp:1594-1596` |
| 5.1 A1 `SetRootLayoutDirection()` skip | `[A] adaptor-impl.cpp:1646-1649` |
| Gate 1 (Q2) `AddWindow()` skip | `[A] adaptor-impl.cpp:705-710`; doc `[A] adaptor-impl.h:248-249` |
| 5.1 A1 header docs | `[A] adaptor-impl.h:328` (`UpdateLocale`), `:461` (`SetRootLayoutDirection`) |
| 5.2 A2 accessibility locale | `[A] dali/internal/accessibility/bridge/bridge-accessible.cpp:24, :59-62, :632, :1192` |
| Gate 2 (Q1) no type-registry name | `DoConnectSignal` and the `actor.h` Signals table are unchanged |
| Gate 3 (Q3) doc names no platform API | `actor.h:2291-2296` describes the format only |
| 6.1 public UTCs (34) | `[C] automated-tests/src/dali/utc-Dali-ActorLanguage.cpp:89-1377`; registered `automated-tests/src/dali/CMakeLists.txt:10` |
| 6.2 internal UTCs (5) | `[C] automated-tests/src/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp:38-228`; registered `automated-tests/src/dali-internal/CMakeLists.txt:11` |
| 6.3 adaptor: no UTCs | none added (stub adaptor in the suites; plan 6.3) |
| Hard rules | no `friend` added; no virtual added; `Internal::Actor` size unchanged (plan 1.7(a); enums verified plain: `actor-enumerations.h:40, :62, :82, :101`, `actor-devel.h:207`, `renderer.h:85`); no other UI framework named (diff grep); no build or run; dali-ui untouched (read-only grep: no `SetLanguage`/`GetLanguage`/`GetEffectiveLanguage`/`LanguageChangedSignal`/`INHERIT_LANGUAGE` in `dali-ui-foundation`, `dali-ui-components`) |

## 4. Points for the reviewer

- `-Werror=shadow`: new locals (`table`, `languageTable`, `changedActors`, `oldLanguage`, `newLanguage`, `value`, `root`, structured bindings `iter/inserted`, `actor/entry`) do not match any member of the enclosing classes or their bases (grep of `object-impl.h`, `actor-parent.h`, `actor-impl.h`, `actor-parent-impl.h`, `base-object.h`, `ref-object.h`); test lambdas use `signalActor`/`signalLanguage` and capture explicitly, sibling blocks reuse names only across siblings.
- `DALI_TEST_EQUALS` overloads used: `(const Dali::String&, const char*)`, `(const std::string&, const char*)`, `(size_t, uint32_t)`, `(uint32_t, unsigned)`, `(Actor, Actor)`; enum values are compared as `int`; `ConstString` is compared with its own `operator==(const char*)` inside `DALI_TEST_CHECK`.
- Test 20 discards a secondary scene that still has a child; the same pattern exists in `utc-Dali-Scene.cpp:3745-3790` and `utc-Dali-Renderer.cpp:5915-5960`.

## 5. Fix round 1 (review N1, N2, N3, N5)

Scope: only the four non-blocking items below, all in dali-core `[C]`; dali-adaptor untouched. N4 is a design wording question for the user (no code change). Same rules as before: nothing built, compiled or run; nothing committed, staged or stashed (`git diff --cached` empty); `git clang-format --diff HEAD` -> "clang-format did not modify any files"; `clang-format --dry-run` on both test files -> no output.

| Item | File:line | Behaviour change |
|---|---|---|
| N1 code | `[C] dali/internal/event/actors/actor-impl.cpp:1437-1451` | Without a Core on the calling thread (`ActorLanguageTable::Get()` null), `LanguageChangedSignal()` no longer throws: the `DALI_ASSERT_ALWAYS` is gone and it returns `*inertSignal` (`:1440-1448`), a function-local `static auto* const` allocated with `new` on first use and intentionally never deleted (comment `:1442-1445`: a static object could already be destroyed when a destructor uses it during static destruction at exit). The early return comes before `mHasLanguageSignal = true` (`:1449`), so no table entry is created and the signal bit is not set. Nothing in DALi refers to that signal, so DALi never emits it. It is one process-wide object shared by every call without Core (as instructed, not per thread), so its `GetConnectionCount()`/`Empty()` cover every such connection. With a Core the path is unchanged. This also covers calls made during `~Core` after the TLS is removed (e.g. a custom actor's destructor disconnecting), which previously threw. |
| N1 doc | `[C] dali/public-api/actors/actor.h:3197-3199` | New `@note`: when DALi is not running on the calling thread, e.g. in a destructor that runs at program exit after the application has been destroyed, a signal that is never emitted is returned, so connecting and disconnecting remain safe. (Public headers never name Core, so the note says "DALi"/"application".) |
| N1 test | `[C] automated-tests/src/dali/utc-Dali-ActorLanguage.cpp:71-87`, `:1340-1394` | New helper `LanguageReceiver` (a `ConnectionTracker` with the member slot `OnLanguageChanged`, so `Disconnect(obj, &X::f)` can be called as in the review's destructor scenario). `UtcDaliActorLanguageChangedSignalWithoutCoreN` is renamed `UtcDaliActorLanguageChangedSignalWithoutCoreP` and checks: a member slot connected while Core runs is dropped when Core is destroyed (tracker count 1 -> 0); after Core destruction, `Disconnect` of that slot does nothing; connect -> tracker and signal count 1; `SetLanguage("ar_EG")` (a no-op without Core) emits nothing; disconnect -> tracker count 0 and `Empty()`; a functor connection is removed when its `ConnectionTracker` is destroyed; no record at the end. A `DaliException` inside the try fails the test with a message; `DALI_TEST_*` failures throw `const char*` and still reach the harness (`test-harness.cpp:268`). Same file, so both CMake lists are unchanged; the name matches the retriever's `^int .*\(void\)` pattern; still 34 public UTCs, no duplicate test name in the suite (grep). Each test case runs in its own forked child (`test-harness.cpp:316`), so the shared signal starts empty in this test. |
| N2 internal | `[C] automated-tests/src/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp:206-224` | Part (b) of `UtcDaliInternalActorLanguageTableRecountP` adds `sameChild` under `sameParent` (explicit "ko_KR"), last notified "ko_KR". Exact counts: 2 before the first `NotifyApplicationLanguageChanged("ko_KR")` (`:212`: child "ar_EG" and sameChild "ko_KR" differ from ""), 1 after (`:216`: only "ar_EG" differs from "ko_KR"). Without the recount on the first arrival the count stays 2, so `:216` fails. Both explicit parents are then destroyed and the test asserts explicit count 0 and different count 1 (`:222-223`) before `IsTraversalRequired()` (`:224`); without destroying `sameParent`, its explicit language would make that check true regardless of the count. |
| N2 public | `[C] automated-tests/src/dali/utc-Dali-ActorLanguage.cpp:952-994` | `UtcDaliActorLanguageChangedSignalRecountFirstApplicationLanguageP` adds the same `sameParent`/`sameChild` (`:968-973`), destroys both explicit parents (`:980-981`), and after the existing catch-up check of `child` ("ko_KR") also attaches `sameChild` and checks that nothing is emitted and its effective language is "ko_KR" (`:987-990`). |
| N3 | `[C] dali/public-api/actors/actor.h:3195-3196` | The second `@note` now ends: "So a callback that changes it on every call keeps the emission going, and the call that started the emission (e.g. SetLanguage()) never returns." |
| N5 | `[C] dali/integration-api/core.h:308` | "The first language received is stored without emission." -> "The first non-empty language received is stored without emission." (the review's wording; minimal change). |

Why the public N2 test cannot catch a missing recount on the first arrival (no observable public effect):
- Before the first non-empty application language, the application language is "" and every reachable entry is in one of three states: last notified "" with effective "" (in sync); last notified X with effective X (X explicit, in sync); last notified X with effective "" (stale after a detach or a parent destruction). An entry with last notified "" and an explicit effective language cannot exist then, because every `SetLanguage` that changes an effective language from "" and every attach traverses while an explicit language exists.
- The silent first update sets each last-notified value to the effective value, which is then an explicit language or the new application language. So each entry's contribution to the count can only go from 1 to 0 (X equal to the new language, or the stale case), never from 0 to 1. Without the recount, the count can only be too high.
- The count is read only by `IsTraversalRequired()` (`actor-impl.cpp:2105`, `actor-parent-impl.cpp:148`). A too-high count only adds traversals, and a traversal emits only when the effective language differs from the last-notified value, which is decided independently of the count. Later deltas keep the offset constant, and the next application change resets it. So no public API observes it.
- The public test still checks the observable rules around the first arrival: no emission at the first arrival, the stale "ar_EG" child caught up on attach once no explicit language is left (this fails if the count were too low, e.g. reset without a recount), and no emission for `sameChild`. The internal test asserts the exact count.

Line numbers cited in sections 1-4 are pre-fix. Shifts: `actor-impl.cpp` +8 after `:1443` (e.g. `~Actor` cleanup now `:1660-1667`, `SetLanguage`/getters `:2074-2123`); `actor.h` +4 after `:3195`; `utc-Dali-ActorLanguage.cpp` +18 after `:69`, +31 after the RecountFirst test, +57 after the WithoutCore test (1377 -> 1434 lines); internal test +13 after `:204` (228 -> 241 lines).
