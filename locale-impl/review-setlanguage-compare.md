# Review: `Actor::SetLanguage` compares the inheriting subtree even when the effective language is unchanged

Stage: Reviewer. Worktree `/home/jae/dali/dali-core-language`, branch `AddActorLanguage`, HEAD `bfb0a7eba`
"Add language to Actor", uncommitted diff in 3 files (`git diff --stat`: 58 insertions, 17 deletions). No file of the
change was edited; nothing was committed, rebuilt or installed. Evidence was gathered with the built binaries and with a
scratch probe program (see "Evidence artifacts").

## Verdict: PASS

No blocking finding. The code change is correct: the reported defect is fixed. No sequence was found in which an actor
with an explicit language on itself or an ancestor ends a top-level call with last notified != effective. The search
covered a deterministic 72-case matrix, re-entrant callback cases, and 27 million random top-level operations with about
4.07 million nested (re-entrant) operations. 20,891 of the random operations were the exact defect trigger. One
documentation sentence (actor.h and the matching design-doc lines) is stronger than the code in a re-entrant corner case
(N1). It is non-blocking, but the wording should be fixed before the change is finalized.

## Promise under review

- Requirement (user-confirmed, fix "(가)"): `SetLanguage` compares the inheriting subtree even if the actor's
  effective language does not change, still behind `IsTraversalRequired()`. In the reported sequence (application
  "ko_KR"; Q("ar_EG") → D → B → S, S's last notified value "ar_EG"; `Q.Remove(D)`; `B.SetLanguage("ko_KR")`; `P.Add(D)`),
  S must be notified "ko_KR" and must not keep "ar_EG".
- Public doc (actor.h:3182-3192 after the change): the actor is compared when `SetLanguage()` changes the explicit
  language of the actor or of an ancestor, when the actor or an ancestor is added, and when the application language
  changes (ancestor rule; removal not notified, "compared at the next of these events that applies to it instead";
  explicit-scoped actors "not notified then" at an application language change; first application language silent).

## Findings

| # | Class | Finding | Evidence |
|---|---|---|---|
| N1 | NON-BLOCKING (doc precision; fix recommended) | actor.h:3189-3190 "An actor that has an explicit language on itself or an ancestor keeps its effective language when the application language changes, so it is not notified then." is absolute, but invariant (I) holds only between top-level calls. When the application language changes inside a callback while a `SetLanguage()`/`Add()` notification is still pending, an actor under an explicit ancestor **is** notified during that application language change (with the value of the call in progress, exactly once). Same wording in the design doc lines 43 ("…오지 않습니다") and 249 ("…보내지 않습니다"). | Probe A1/A2 below. Reachable from apps: `DevelApplication::SetApplicationLocale()` → `Adaptor::SetApplicationLocale` → `UpdateLocale` → `mCore->NotifyApplicationLanguageChanged(...)`, synchronous (adaptor worktree c481d3d7f, adaptor-impl.cpp:1572-1597). The replaced wording ("receives the signal then only if the value last notified to it is already outdated") was true in this case. |
| N2 | NON-BLOCKING (test suggestion) | The new UTC covers the reported ancestor case. Optionally it could also check the reported symptom directly ("until the next application language change": after `plainParent.Add(removed)`, `NotifyApplicationLanguageChanged("fr_FR")` → still 1 record), and a self-setter variant (`leaf.SetLanguage("ko_KR")` while pending). Neither exercises another code path. | Probe matrix covers both: rows with setter `S(self)` and the application-change step of every row pass. |
| N3 | NON-BLOCKING (pre-existing wording, design doc only) | Design doc 5.3 line 273 "…비교하므로 바뀐 language를 놓치지 않습니다" has one exception: a removed actor whose next comparison is the *first* application language is updated silently. That exception is documented (section 2 last sentence, 6.7, actor.h:3191-3192) and cannot happen in apps, because the adaptor passes the first value in `Adaptor::Start` before the app creates its UI. The previous line made the same claim. No action needed. | Probe F: before the first value `eff='' last='ar_EG'`, after it `eff='ko_KR' last='ko_KR' emissions=0`. |
| R1 | REFUTED | "A `SetLanguage` that hits the early return (`language == GetLanguage()`, actor-impl.cpp:2087-2090) can still leave a pending actor under an explicit actor." | A non-empty early return means the actor is already explicit, and by (I) no pending actor is under it. An INHERIT early return means the actor has no explicit language, so no explicit language is added (probe I1, I2). Fuzz: 0 violations. |
| R2 | REFUTED | "`IsTraversalRequired()` (actor-language-table.cpp:112-115) can hide a pending actor." | L1 rechecked: `mDifferentLastNotifiedCount` is maintained at every write (97-101, 183-194, 175-178, recount 144/159-162 incl. the silent write at 152). Fuzz shadow check (value delivered to each recorder == table's last notified): 0 mismatches. |
| R3 | REFUTED | "The `RemoveAll` intermediate state (children swapped out at actor-parent-impl.cpp:223 but `mParent` kept until 233) leaves a pending actor under an explicit ancestor." | Probe C8: in the callback for the first child, `second.GetParent()==o` is 1. A `SetLanguage` there that keeps the effective language still walks; the actor ends up to date. Fuzz mode 6: language and removal operations run from `ChildRemoved` callbacks, 0 violations. |
| R4 | REFUTED | "Callbacks inside `AddChild` before the walk (`SetParent` scene connection, `OnChildAdd`/`ChildAddedSignal`) can re-language, remove or move the child and defeat the attach walk." | Probe C1 (plain or explicit parent), C6 (re-language then remove), C7 (move to a plain parent → "ko_KR"; move to an "fr_FR" parent → "fr_FR"): exactly 1 emission, invariant holds. Fuzz modes 3 and 6 (hooks on `ChildAdded`/`ChildRemoved`/`SceneConnected`/`SceneDisconnected`): 0 violations. |
| R5 | REFUTED | "Nested emission of the same signal loses a value." | Probe C5: S's callback re-languages its ancestor during its own emission, and S receives "ko_KR" then "ja_JP" (`emitting` guard at actor-language-table.cpp:199-204, re-check loop at 210). |
| R6 | REFUTED | "Unused variable or -Werror=shadow breakage." | `-fsyntax-only` with the library flags (`-Werror=shadow -Werror -Wextra …`) on actor-impl.cpp: rc 0. utc-Dali-ActorLanguage.cpp with `-Wshadow -Werror=shadow -Wextra`: rc 0. |
| O1 | Out of scope (not this change) | The fuzzer, when it runs *structural* operations re-entrantly from `ChildAdded`/`ChildRemoved`/`Scene*` callbacks, crashes DALi core even with **no** language call: a nested `Add` closes a hierarchy cycle → endless `InheritLayoutDirectionRecursively` (actor-parent-impl.cpp:722), and a null `mScene` in `CalculateActorOnSceneVisible` (actor-coords.cpp:876). This is app misuse plus missing cycle checks under re-entrancy; it has nothing to do with language. These modes were replaced by language-only and removal-only nesting. | Control runs with mode 2 and mode 5 (no language calls) give SIGSEGV. Mode 7 (removal-only nesting, no language) is stable. |

### N1 detail (probe output, fixed library)

```
A1 application language change from a LanguageChangedSignal callback during SetLanguage's emission
  emission: actor first language ar_EG duringAppChange=0 explicitOnPath=1
  emission: actor second language ar_EG duringAppChange=1 explicitOnPath=1
A2 application language change from ChildAddedSignal during P(ar_EG).Add(C)
  emission: language ar_EG duringAppChange=1 explicitOnPath=1
```
A1: `P.SetLanguage("ar_EG")` collects [first, second]. first's callback changes the application language, and
second (under explicit P, last "ko_KR") is emitted inside `NotifyApplicationLanguageChanged`. The outer `Emit` then skips
it. By code reading, the same behaviour existed before this change: in A1, P's effective language changes, so the
pre-fix gate also walked; A2 involves no `SetLanguage`. Only the doc sentence changed, from qualified to absolute.

Why non-blocking: the value and the count are what the design promises. Each notification is caused by one of the
listed events and is delivered once, with the current value. The only mismatch is *which call frame* delivers it, and
only when the application language is changed re-entrantly from a callback. The fix is wording only. One candidate
follows, or the replaced qualifier can be restored. Either probably makes the paragraph one line longer, which only
costs ccache hits for the files that include actor.h (line count not verified):

> … An actor that has an explicit language on itself or an ancestor keeps its effective language when the application
> language changes, so that change does not notify it; it is notified then only of a change that a call still in
> progress has not notified to it yet. …

Design doc lines 43/249, matching meaning (candidate): "…애플리케이션 language가 바뀌어도 effective language가 바뀌지
않으므로 오지 않습니다. 진행 중인 호출이 아직 알리지 않은 변경이 있으면(처리기에서 애플리케이션 language를 바꾸는 경우)
그때 옵니다." The Confluence copies must be regenerated afterwards.

## 1. Correctness

Code facts (read in full in this review): `Actor::SetLanguage` actor-impl.cpp:2075-2112 (gate at 2106, effective language
computed inside it at 2109); `~Actor` 1646-1698 (children unparented at 1655 before the entries are removed at
1663-1668); `AddChild` actor-parent-impl.cpp:70-156 (walk at 147-153 after callbacks, guarded by
`child.GetParent() == &mOwner`); `Remove` 158-209, `RemoveAll` 211-245, `UnparentChildren` 303-312, `InsertChild`
510-552 (a reorder at 531-551 is not an attach); `CollectLanguageChanges` 728-746 (owner always checked at 730,
explicit children skipped at 739-743); table `GetEffectiveLanguage` 76-90, `EmitIfChanged` 196-219,
`NotifyApplicationLanguageChanged` 125-166. Writers of an explicit language: only `Actor::SetLanguage` (`git grep`
`SetExplicitLanguage|ClearExplicitLanguage`). Parent link: only `Actor::SetParent` (actor-impl.cpp:2171/2196). The
adaptor (c481d3d7f) and dali-ui never call `Actor::SetLanguage` (`git grep`), so the extra walks reach no system path.

The plan's invariant (I) holds at every point between top-level calls: a pending actor (last notified != effective)
has no explicit language on itself or any ancestor. Per path:
- `SetLanguage` changing the explicit language of X: X's inheriting subtree is the only part whose effective language
  can change, and it is walked. A pending actor with X on its path is in that subtree, because by (I) there is no
  explicit language in between. Before the fix this walk was skipped when X's effective language stayed the same; that
  was the defect.
- attach (`Add`, `InsertAbove`/`InsertBelow` of a new child, `SwitchParent`): the child's inheriting subtree is walked
  after the callbacks.
- detach (`Remove`, `Unparent`, `RemoveAll`, parent destruction, scene discard): the detached root's pending actors are
  on explicit-free paths.
- application language change: every entry is compared.
- callbacks: covered by the `emitting` guard and re-check loop. Every nested call is itself one of the paths above.

Lemma L1 (gate never hides a pending actor) holds; see R2.

Empirical evidence (fixed library):
- **Deterministic matrix, 72/72 ok**: chain Q("ar_EG") → D → X → B → Y → S, application "ko_KR". Removal ∈ {Remove,
  Unparent, RemoveAll, destruction of Q} × setter keeping the effective language ∈ {B (ancestor), S (self), D (detached
  root)} × re-attach ∈ {Add, InsertAbove, InsertBelow, SwitchParent, Add under "ja_JP" parent, Scene::Add under a
  "ja_JP" root layer}. Each row checks: removal → 0 emissions; setter → exactly 1 emission (S, "ko_KR"); re-attach → no
  emission; invariant holds; application change to "fr_FR" → S not notified, effective stays "ko_KR".
- **Callbacks**: C1, C5, C6, C7, C8 as in the table; **INHERIT**: I1 (INHERIT on an inheriting actor is a no-op, and the
  later attach notifies "ja_JP"), I2 (INHERIT that keeps the effective language: nothing pending, 0 emissions).
- **Random search with a direct invariant probe** (`ActorLanguageTable::GetLastNotifiedLanguage` vs
  `GetEffectiveLanguage`, checked after every top-level operation, plus shadow consistency). Operations: Add,
  Unparent, Remove, RemoveAll, SetLanguage with {INHERIT, "ko_KR", "ar_EG", "ja_JP", "fr_FR"}, InsertAbove/Below,
  application change, connect, destruction of a parentless actor, SwitchParent, root layer included. Callbacks run
  random nested operations (budget 4 per top-level operation).
  - mode 0 (nested from language callbacks, all operations): 8,000,000 ops, about 592k nested, 6,954 triggers, 0
    violations, 0 mismatches. A rerun with the non-empty-trigger counter: 3,000,000 ops, 214,900 nested, 2,650 triggers
    (all with a non-empty language), 0 violations.
  - mode 3 (hooks on ChildAdded/ChildRemoved/SceneConnected/SceneDisconnected, language-only nesting): 8,000,000 ops,
    about 1.70M nested, 5,050 triggers, 0 violations, 0 mismatches, 0 exceptions.
  - mode 6 (same hooks, removal + language nesting): 8,000,000 ops, about 1.56M nested, 6,237 triggers, 0 violations, 0 mismatches.

  A trigger is a top-level `SetLanguage` that changes the explicit language to a non-empty value, keeps the actor's
  effective language, and has a pending actor in its inheriting subtree: the exact defect pattern. The pre-fix code
  does not walk and runs no callback there, so every trigger would show as a violation at the next check (all triggers
  had a non-empty language). The search is therefore sensitive to the defect.

## 2. Regressions

| Item | Result |
|---|---|
| New emissions / callbacks inside a `SetLanguage` that keeps the effective language | Intended (fix "(가)"). They happen only for pending actors and carry their current effective language. The public doc now promises a comparison when the explicit language changes. The API is unreleased. |
| Cost | Only `SetLanguage` calls that change the explicit language but keep the effective language walk more than before, O(inheriting subtree), and only when a signal exists (after a set, `mExplicitLanguages` is non-empty, so the gate reduces to "any signal"). Accepted risk (plan §8). |
| Zero cost when unused | No signal → no walk, and `GetEffectiveLanguage` is no longer computed in `SetLanguage` (previously twice). |
| Actor size / ABI | No member or declaration change. Preprocessed `actor.h` of HEAD and of the working tree are identical (md5 `6d1a3319…`, `g++ -E -P`). No internal header changed (`git diff --stat`). |
| No callbacks during traversal | Unchanged `CollectLanguageChanges` + `Emit`. |
| Non-termination | No new pattern: a walk emits only to pending actors, and each emission makes the actor up to date. The fuzz runs all terminated. |
| Existing tests | 40/40 language cases re-run individually by the reviewer (both files). The implementer's full per-case suites: dali 4116/4116, dali-internal 300/300. |

## 3. Docs

actor.h paragraph (3182-3192), sentence by sentence:
1. Comparison on an explicit-language change, on attach, on an application change: true (owner check 730, attach
   walk 147-153, table scan 145-163). With the gate off, nothing differs (L1).
2. Ancestor rule and "since otherwise its effective language stays the same": true (skip at 739-743).
3. Not emitted on removal; "compared at the next of these events that applies to it instead": true by (I). Matrix:
   every removal kind, then the next applicable event, compares S.
4. "…so it is not notified then": see **N1** (true between calls; not true for a re-entrant application language change).
5. Unspecified order; first application language silent: true (unordered map scan; `notify` flag at 137).

Other text checked, still accurate:
- actor.h `SetLanguage`/`GetLanguage`/`GetEffectiveLanguage` docs and the three `@note`s at 3197-3209.
- core.h:302-311.
- actor-language-table.h:122-134.
- actor-parent-impl.h:286-295 and the AddChild comment at actor-parent-impl.cpp:144-146.
- The new `~Actor` comment (1660-1662) and `SetLanguage` comment (2103-2105).
- The commit message ("reports changes on set, attach and application change").
- Test comment utc:840 ("The comparison is made when the actor is added again") is true in its test.

Design doc `/home/jae/ai/locale-subtree-design.md`:
- Lines 43, 192, 249, 273, 288 and 290 match the code in meaning, except for N1 (43, 249) and N3 (273).
- Conclusions only: no dates or history (`grep`). "(effective가 그대로여도)" states a rule, not history.
- Old phrases removed (0 hits each in the doc and both copies).
- The Confluence copies regenerated by the reviewer into the scratchpad are byte-identical to the published ones
  (`cmp`).
- `set-view-locale.png` was viewed: step 3 reads "[신규] subtree를 돌며 signal이 있는 actor를 모음 …", and the SVG has 0
  hits for "effective가 바뀌면".

PR text `/home/jae/ai/pr-actor-language-core.md`:
- Line 14 matches the code. Line 16's counts are 35 and 5 (`grep -c '^int Utc.*(void)'`).
- Summary has 6 bullets and Changes has 7 (≤ 10 each). Korean. Has an Examples section.

## 4. Tests

- `UtcDaliActorLanguageChangedSignalEffectiveUnchangedAfterRemoveP` maps exactly onto the reported sequence
  (Q = explicitParent, D = removed, B = middle, S = leaf, P = plainParent).
  - Red on the pre-fix library: `/tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad/red-green.log`
    line 7, "Test failed in utc-Dali-ActorLanguage.cpp:526, checking 0 == 1", then `rc=1`.
  - Green on the fixed library: reviewer run, rc 0.
  - Logic traced: the gate is true (one signal, two explicit actors), the walk from `middle` collects `leaf`, and the
    attach walk from `removed` skips `middle`.
- The `tet_infoline` change of `…EffectiveUnchangedP` is accurate: every actor there is up to date.
- Naming (`UtcDaliActorLanguageChangedSignal<Case>P`), the "Testing that …" infoline and `records.clear()` before
  `END_TEST` follow the file's conventions. The new case is in the regenerated `tct-dali-core.h` (1 hit).
- Untested in the UTC but verified by the probe: self and detached-root setters, all removal and re-attach kinds,
  callback variants, INHERIT (N2, optional). Patch coverage of the changed library lines: all are executed by existing
  `SetLanguage` cases.

## 5. Conventions

- clang-format 21.1.8 with the repository `.clang-format`: 0 diff lines on all three files.
- Changed comment lines are at most 114 columns.
- The two `tet_infoline` lines (122 and 130 columns) are string literals. The repository sets `ColumnLimit: 0`, and
  the file already had 9 lines over 120 columns (up to 140).
- Code text is in English. No unused variables (`oldLanguage`/`newLanguage` removed). `-Werror=shadow` is clean (R6).

## Evidence artifacts

Everything is in the scratchpad `/tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad/`:

- **Probe**: `review-probe/probe.cpp`, built only there. It is one scratch translation unit linked with the existing
  test-harness objects of `automated-tests/build` and the installed `libdali3-core` (checked with `ldd`: the private
  prefix). The worktree build was not rebuilt, and nothing was installed.
- **Probe runs**: `./probe scenarios` and `./probe fuzz <seeds> <ops> <actors> <mode>`.
- **Test-binary and probe runs**: all used `GCOV_PREFIX=…/review-gcov`, so no coverage data was written into the
  worktree build tree. The worktree state is unchanged: the same 3 modified files and HEAD `bfb0a7eba`.
