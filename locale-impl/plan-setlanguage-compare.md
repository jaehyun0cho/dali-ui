# Plan: `Actor::SetLanguage` compares the inheriting subtree even when the effective language is unchanged

Stage: Architect. No source file was edited. Worktree `/home/jae/dali/dali-core-language`, branch `AddActorLanguage`,
HEAD `bfb0a7eba` "Add language to Actor" (base `9492eaff5`). The change is folded into that commit later; this plan
does not commit, amend or push.

## 0. Summary

- **Defect (user-confirmed).** `Actor::SetLanguage` traverses only when the effective language of the actor changes
  (`if(newLanguage != oldLanguage && table->IsTraversalRequired())`, actor-impl.cpp:2105). Application language
  "ko_KR"; `Q.SetLanguage("ar_EG")`; Q → D → B → S; S connects (last notified "ar_EG").
  1. `Q.Remove(D)`: not notified (by design); S's effective language is now "ko_KR".
  2. `B.SetLanguage("ko_KR")`: B's effective language stays "ko_KR", so no traversal; S is not compared.
  3. `P.Add(D)`: the attach walk from D skips B's subtree because B has an explicit language
     (actor-parent-impl.cpp:739-743); S keeps "ar_EG" until the next application language change.
- **Fix (user's choice "(가)").** Drop the `newLanguage != oldLanguage` condition, keep `IsTraversalRequired()`.
- **Edits.** `actor-impl.cpp` (code + 2 comments), `actor.h` (one doc paragraph, same 11 lines),
  `utc-Dali-ActorLanguage.cpp` (+1 UTC, 1 `tet_infoline` string), `run-new-tests.sh` (drop 2 removed cases),
  design doc (6 lines) + diagram `set-view-locale` + Confluence copies, PR text (2 lines).
- **Invariant verdict.** After the fix: *no actor that has an explicit language on itself or on an ancestor holds an
  outdated value last notified* (outside an operation in progress). Every path checked in section 2; no remaining
  hole of the reported kind. Two pre-existing, out-of-scope observations (silent first application language,
  exceptions thrown by callbacks) are listed in 2.4.
- **Existing tests whose outcome changes:** none (all 34 + 5 traced in 4.3).

## 1. Code change: `dali/internal/event/actors/actor-impl.cpp`

Facts (Read, this worktree): `SetLanguage` is actor-impl.cpp:2074-2111; early returns at 2077-2080 (no Core) and
2086-2089 (`language == GetLanguage()`); `oldLanguage` at 2091 is used only by the condition at 2105; `newLanguage`
at 2104 is used at 2105 and 2108. `~Actor` comment at 1660-1661. `GetEffectiveLanguage` walks up the parents only
when an explicit language exists (actor-language-table.cpp:76-90).

### Edit 1.1 (`~Actor`, lines 1660-1661): the comment names attach as the only catch-up; that model is what failed

old:
```cpp
    // Remove the language entries first: UnregisterObject() below emits ObjectDestroyedSignal.
    // Descendants are not notified; they compare when they are added to a parent again.
```
new:
```cpp
    // Remove the language entries first: UnregisterObject() below emits ObjectDestroyedSignal.
    // Descendants are not notified; they are compared at the next SetLanguage(), attach or application language
    // change that reaches them.
```

### Edit 1.2 (line 2091): remove the now-unused `oldLanguage`

old:
```cpp
  const ConstString oldLanguage = table->GetEffectiveLanguage(*this);
  if(language)
```
new:
```cpp
  if(language)
```

### Edit 1.3 (lines 2103-2110): traverse whenever a traversal can find something

old:
```cpp
  // Traverse only when the effective language of this actor, and so of the inheriting subtree, changes.
  const ConstString newLanguage = table->GetEffectiveLanguage(*this);
  if(newLanguage != oldLanguage && table->IsTraversalRequired())
  {
    ActorContainer changedActors;
    mParentImpl.CollectLanguageChanges(*table, newLanguage, changedActors);
    table->Emit(changedActors);
  }
```
new:
```cpp
  // Compare the inheriting subtree even if the effective language of this actor does not change: removal is not
  // notified, so an actor in it may still hold the value notified before the removal, and once this actor has an
  // explicit language, attaching an ancestor no longer visits it.
  if(table->IsTraversalRequired())
  {
    ActorContainer changedActors;
    mParentImpl.CollectLanguageChanges(*table, table->GetEffectiveLanguage(*this), changedActors);
    table->Emit(changedActors);
  }
```

Resulting function (for reference):
```cpp
void Actor::SetLanguage(ConstString language)
{
  ActorLanguageTable* table = ActorLanguageTable::Get();
  if(!table)
  {
    return; // No Core on this thread, e.g. after Core destruction
  }

  if(language.IsEmpty())
  {
    language.Clear();
  }
  if(language == GetLanguage())
  {
    return;
  }

  if(language)
  {
    table->SetExplicitLanguage(*this, language);
    mHasExplicitLanguage = true;
  }
  else
  {
    table->ClearExplicitLanguage(*this);
    mHasExplicitLanguage = false;
  }

  // Compare the inheriting subtree even if the effective language of this actor does not change: removal is not
  // notified, so an actor in it may still hold the value notified before the removal, and once this actor has an
  // explicit language, attaching an ancestor no longer visits it.
  if(table->IsTraversalRequired())
  {
    ActorContainer changedActors;
    mParentImpl.CollectLanguageChanges(*table, table->GetEffectiveLanguage(*this), changedActors);
    table->Emit(changedActors);
  }
}
```
Notes: the effective language is computed inside the gate, mirroring `AddChild` (actor-parent-impl.cpp:151), so a
`SetLanguage` with no signal anywhere now computes it zero times (previously twice). `IsTraversalRequired()` is still
evaluated after the explicit-language update. No other file changes code.

## 2. Correctness argument

### 2.1 Definitions, invariant, lemma

- An actor with a signal entry is **up to date** if `lastNotifiedLanguage == GetEffectiveLanguage(actor)`, else
  **pending**.
- **Invariant (I):** a pending actor has no explicit language on itself or on any ancestor. Equivalently, every
  signal holder that has an explicit language on itself or an ancestor is up to date. Consequences: a pending
  actor's effective language is the application language, and the whole path from its tree root down to it is free of
  explicit languages, so every comparison event on that path reaches it (CollectLanguageChanges only skips children
  that have an explicit language, actor-parent-impl.cpp:739-743).
- (I) is claimed at every point where no `AddChild`, `RemoveAll` or emission loop of the pending actor itself is in
  progress (their intermediate states are handled in 2.2).
- **Lemma L1:** if any pending actor exists, `IsTraversalRequired()` is true. Proof: it has a signal entry, so
  `mSignalEntries` is not empty (actor-language-table.cpp:114). If `mExplicitLanguages` is empty its effective
  language is the application language (76-90), so its last notified value differs from it and
  `mDifferentLastNotifiedCount > 0`. The count is exact: every write of a last notified value keeps it
  (creation 97-101, `SetLastNotifiedLanguage` 183-194, `RemoveActor` 175-178, full recount on application language
  change 144 and 159-162, which also covers the silent write at 152).
  So the `IsTraversalRequired()` gates (actor-impl.cpp after the fix; actor-parent-impl.cpp:148) never hide a
  pending actor.

### 2.2 Paths (after the fix)

| Path | Facts | Effect on (I) |
|---|---|---|
| Signal creation | `GetLanguageChangedSignal` sets last := effective (actor-language-table.cpp:92-104) | new entry up to date; holds |
| `SetLanguage` early returns | no Core (actor-impl.cpp:2077-2080); same explicit value (2086-2089) | no state change. Same non-empty value: the actor is explicit, so by (I) nothing pending is under it. `INHERIT` on an inheriting actor: a no-op; pending actors below stay pending (they were removed; the public doc only promises a comparison when the explicit language *changes*) |
| `SetLanguage(X)` changing the explicit language (set, change or clear) | walk from X whenever `IsTraversalRequired()` (Edit 1.3), CollectLanguageChanges 728-746, Emit 117-123, `EmitIfChanged` loop 210 | Only X's inheriting subtree changes effective language; the walk compares exactly that subtree and `EmitIfChanged` loops until each collected actor is up to date. Pending actors elsewhere: X is not on their path (unchanged), or X is on it, in which case they are in X's inheriting subtree (by (I) no explicit language between). If the walk is skipped, L1 says nothing is pending and, with no explicit language left or all values equal to the application language, nothing becomes pending. After: holds. **Before the fix** the walk was skipped when X's effective language did not change, so a pending actor stayed pending under the now explicit X: that is the defect |
| `SetLanguage(INHERIT)` | clear branch 2097-2101, then the same walk | X's inheriting subtree is compared against the inherited value. If the effective language did not change, the walk finds nothing (by (I) nothing pending was under explicit X); harmless |
| Attach: `Add`, `InsertAbove`/`InsertBelow` of a new child, `SwitchParent` | all attaches go through `AddChild` (actor-parent-impl.cpp:70-156; `InsertChild` 521-528; `SwitchParent` actor-impl.cpp:1724-1729); parent link set only at actor-impl.cpp:2170 via actor-parent-impl.cpp:127; reorder of an existing child (531-551) changes no parent | Before the attach, by (I) pending actors in C's tree have explicit-free paths from C; the attach changes only the effective language of C's inheriting subtree; the walk at 144-153 compares it. Shielded parts of C's tree keep their effective language and were up to date by (I). Holds |
| Callbacks inside `AddChild` before the walk (scene connection in `SetParent`, `OnChildAdd`/`ChildAddedSignal` 132-133, layout direction 136) | intermediate state: C's tree may be pending under an explicit ancestor of the new parent | Any `SetLanguage` a callback makes walks (row above); any compare is harmless (it only makes actors up to date). If a callback moves C, the nested `AddChild` walks C after its own attach. If a callback removes C, the guard `child.GetParent() == &mOwner` (148) skips the walk and C is a root again: explicit ancestors added by the attach are gone, and an explicit language set inside C's tree by a callback came with a walk. Holds when `AddChild` returns |
| Detach: `Remove`/`Unparent`, `RemoveAll`, `UnparentChildren` | Remove 158-209 (link cleared at actor-impl.cpp:2195 via 188); Unparent actor-impl.cpp:507-516; RemoveAll 211-245; UnparentChildren 303-312 from `~Actor` (actor-impl.cpp:1655) and `~Scene` (scene-impl.cpp:97); none notifies | The detached root's inheriting subtree may become pending; its path to the new root is explicit-free. Shielded parts keep their effective language. Holds |
| `RemoveAll` intermediate state | children are swapped out first (223) but keep `mParent == owner` until their own `SetParent(nullptr)` (233); callbacks run per child (236-237) | A walk from the owner during a callback does not visit the swapped-out children; they are detached right after, so what they miss is a removal. Holds after `RemoveAll` returns |
| Destruction of an actor | children unparented first (actor-impl.cpp:1655), then its entries removed (1662-1667) | detach row; removing the entries of a dying actor affects no other actor. Holds |
| Application language change | every entry compared, live actors collected, then emitted (actor-language-table.cpp:125-166) | all live signal holders up to date after the emission. First value: written silently (150-153), all up to date. Holds |
| Callbacks during an emission | `emitting` flag: a nested `EmitIfChanged` on the same actor returns (199-204); the running loop re-checks after the callbacks (210) | The emitting actor is up to date when its loop exits. Any other operation a callback makes is one of the rows above |
| Removal of a collected actor by a callback | the collected `ActorPtr` keeps it alive (CallbackDestroyP, CallbackMoveP); `EmitIfChanged` recomputes the effective language before each emission | emits the current value or nothing, as the public `@note` on emissions already says. Holds |

### 2.3 Verdict

With the fix, (I) holds at every quiescent point. Hence (a) an actor under an attached or explicit ancestor is never
left with an outdated value without a comparison (the reported defect cannot recur), and (b) a pending actor always
sits on an explicit-free path from its tree root, so the next `SetLanguage` that changes an explicit language on that
path, the next attach of its root or of any actor on the path, or the next application language change compares it.
The attach walk's skipping of explicit subtrees (actor-parent-impl.cpp:739-743) is therefore safe and stays as is.

### 2.4 Other observations (pre-existing, out of scope, no change proposed)

1. **Silent first application language** (actor-language-table.cpp:136-153): the first value overwrites every last
   notified value without emission, including a pending (removed) actor whose last value was a real language. Only
   reachable if actors with signals were removed from an explicit-language parent before the adaptor passes the first
   value. The adaptor passes it in `Adaptor::Start` (adaptor worktree c481d3d7f), which runs from
   `ApplicationController::PreInitialize` (application-controller-impl.cpp:145-171) before the init signal
   (application-impl.cpp:168 then 184), i.e. before the application creates its UI. Documented behaviour ("The first application language
   received at startup is not notified"); unchanged by this fix. Possible later refinement if the user wants it: in
   the silent pass overwrite only entries whose last value is empty. Needs a user decision; not part of this plan.
2. **A callback that throws** aborts `Emit()` and leaves the rest of the collected actors unnotified (same as any
   DALi signal). Unchanged by this fix.

## 3. Public and internal documentation

### 3.1 `dali/public-api/actors/actor.h` lines 3182-3192 (LanguageChangedSignal paragraph)

Keeps exactly 11 lines (verified: replacing the block leaves the file's line count and the preprocessed output of
`actor.h` identical, md5 `cf528e23d2e24e9877802cec7dfdc221` for both; max width 114, the surrounding block's max is
116). That keeps ccache preprocessor-mode hits for the 184 library TUs, 148 `dali` and 64 `dali-internal` test TUs
that include `actor.h` (counted from the `.o.d` files of the existing builds).

old:
```
   * The effective language is compared with the value last notified to the actor, and the signal is emitted
   * with the current effective language if they differ, when SetLanguage() on the actor or one of its ancestors
   * changes the effective language of the actor, when the actor is added to a parent (Add(), InsertAbove(),
   * InsertBelow()) or an ancestor is added and neither the actor nor any actor between them has an explicit
   * language, and when the application language changes. It is not emitted when the actor or an ancestor is
   * removed from its parent (Remove(), Unparent(), RemoveAll(), destruction of the parent); the comparison is
   * made when it is added to a parent again. An actor that has an explicit language on itself or an ancestor
   * keeps its effective language when the application language changes, so it receives the signal then only if
   * the value last notified to it is already outdated (e.g. it or an ancestor was removed from a parent and it
   * has not been compared since). The order in which actors are notified of an application language change is
   * unspecified. The first application language received at startup is not notified.
```
new:
```
   * The effective language is compared with the value last notified to the actor, and the signal is emitted
   * with the current effective language if they differ, when SetLanguage() changes the explicit language of the
   * actor or of an ancestor, when the actor or an ancestor is added to a parent (Add(), InsertAbove(),
   * InsertBelow()), and when the application language changes. For an ancestor, the actor is compared only if
   * neither the actor nor any actor between them has an explicit language, since otherwise its effective language
   * stays the same. It is not emitted when the actor or an ancestor is removed from its parent (Remove(),
   * Unparent(), RemoveAll(), destruction of the parent); the actor is compared at the next of these events that
   * applies to it instead. An actor that has an explicit language on itself or an ancestor keeps its effective
   * language when the application language changes, so it is not notified then. The order in which actors are
   * notified of an application language change is unspecified. The first application language received at startup
   * is not notified.
```
Why each statement holds: "changes the explicit language" excludes the no-op early return (actor-impl.cpp:2086-2089);
the ancestor rule is CollectLanguageChanges (owner always checked at 730, explicit children skipped at 739-743);
"compared at the next of these events" is 2.3(b); "not notified then" is (I). The "has not been compared since"
example is dropped because, by (I), it no longer happens.

### 3.2 Checked, no change needed

| Location | Statement | Still accurate because |
|---|---|---|
| actor.h:3173, 3179-3180 | emitted when the effective language changes; callback arguments | a deferred notification still reports a change of the effective language |
| actor.h:3197-3205 (`@note`s) | initial value; emission order; callback re-notification | unchanged mechanisms (actor-language-table.cpp:92-104, 196-219) |
| actor.h:2285-2315 (`SetLanguage`) | inheritance, value format, direction, "explicit application value stops following" | no statement about when signals are emitted |
| actor.h:2328-2341 (`GetEffectiveLanguage`) | nearest explicit language, else the application language | unchanged |
| core.h:303-311 (`NotifyApplicationLanguageChanged`) | emitted on each actor whose effective language differs from the value last notified; first non-empty value silent | unchanged (actor-language-table.cpp:125-166) |
| actor-language-table.h:44-50, 122-134 | table role; `IsTraversalRequired`; `Emit` | unchanged |
| actor-parent-impl.h:286-295 (`CollectLanguageChanges`) | skips explicit descendants; no callback during traversal | unchanged |
| actor-impl.h:2302-2307 (`SetLanguage`) | sets or clears the explicit language | unchanged |
| actor-parent-impl.cpp:144-146 (`AddChild` comment) | moved child notified by that attach; removal not notified | unchanged |
| Commit message | "reports changes on set, attach and application change" | still accurate when the fix is folded in |

No other copy of this text exists in the repository (`git grep` outside automated-tests, internal and actor.h/.cpp:
only core.h:307-308).

## 4. Tests

### 4.1 New UTC in `automated-tests/src/dali/utc-Dali-ActorLanguage.cpp`

Helpers (verified): `LanguageRecord` {actor, language} (47-51), `LanguageRecorder` functor (56-69),
`LanguageReceiver` (74-87), `GetRecordedLanguages` (92-103). Insert the new function directly before
`int UtcDaliActorLanguageChangedSignalInitialValueP(void)` (line 500), i.e. after
`UtcDaliActorLanguageChangedSignalEffectiveUnchangedP` (473-498). Edit: old `int UtcDaliActorLanguageChangedSignalInitialValueP(void)\n`
(unique) → new = the block below + blank line + the same old line.

```cpp
int UtcDaliActorLanguageChangedSignalEffectiveUnchangedAfterRemoveP(void)
{
  TestApplication application;
  tet_infoline("Testing that SetLanguage that keeps the effective language notifies a descendant whose removal was not notified");

  application.GetCore().NotifyApplicationLanguageChanged("ko_KR");

  std::vector<LanguageRecord> records;

  Actor explicitParent = Actor::New();
  Actor removed        = Actor::New();
  Actor middle         = Actor::New();
  Actor leaf           = Actor::New();
  explicitParent.SetLanguage("ar_EG");
  explicitParent.Add(removed);
  removed.Add(middle);
  middle.Add(leaf);
  leaf.LanguageChangedSignal().Connect(&application, LanguageRecorder(records));

  // Removal is not notified: the leaf uses the application language now, but was last notified "ar_EG"
  explicitParent.Remove(removed);
  DALI_TEST_EQUALS(records.size(), 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(leaf.GetEffectiveLanguage(), "ko_KR", TEST_LOCATION);

  // The effective language of the middle actor stays "ko_KR", but its subtree is compared
  middle.SetLanguage("ko_KR");
  DALI_TEST_EQUALS(records.size(), 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(records[0].actor, leaf, TEST_LOCATION);
  DALI_TEST_EQUALS(records[0].language, "ko_KR", TEST_LOCATION);

  // Adding the removed actor again does not visit the subtree of the middle actor, which is up to date
  Actor plainParent = Actor::New();
  plainParent.Add(removed);
  DALI_TEST_EQUALS(records.size(), 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(leaf.GetEffectiveLanguage(), "ko_KR", TEST_LOCATION);

  records.clear();
  END_TEST;
}
```
Mapping: Q = `explicitParent`, D = `removed`, B = `middle`, S = `leaf`, P = `plainParent`. Trace after the fix:
connect → last "ar_EG" (nearest explicit up the chain); Remove → nothing; `middle.SetLanguage("ko_KR")` → gate true
(signal {leaf}, explicit {explicitParent, middle}) → walk from middle collects leaf ("ar_EG" != "ko_KR") → one emission
"ko_KR"; `plainParent.Add(removed)` → walk from `removed` skips `middle` (explicit) → nothing. Before the fix the
second step does not traverse (old == new == "ko_KR"), so `records.size()` is 0 and the test fails (red check in 6.4).

### 4.2 `tet_infoline` of `UtcDaliActorLanguageChangedSignalEffectiveUnchangedP` (line 476)

Its text now contradicts 4.1 in general; the case itself is unchanged (all actors up to date). Outcome unaffected.

old: `  tet_infoline("Testing that SetLanguage that keeps the effective language emits nothing");`
new: `  tet_infoline("Testing that SetLanguage that keeps the effective language emits nothing when every actor is up to date");`

### 4.3 Harness discovery and existing cases

- Discovery: `automated-tests/build.sh` runs `scripts/tcheadgen.sh tct-<module>-core.h` in `src/<module>` (build.sh:40-43),
  which uses `scripts/retriever.sh` to take every `^int .*\(void\)` function (retriever.sh:76) from the
  `TC_SOURCES` files of the module's CMakeLists (`utc-Dali-ActorLanguage.cpp` at src/dali/CMakeLists.txt:10);
  startup/cleanup are the last `void ...startup(void)`/`cleanup(void)` seen. `tct*core.h` is generated and git-ignored
  (automated-tests/.gitignore:6). Nothing to register by hand. After the edit the file has 35 cases (verified on the
  in-memory patched file).
- Current generated headers are stale: `tct-dali-internal-core.h` still lists the removed
  `UtcDaliConstStringLongerThanPage/65535` (lines 97-98, 401) although no `.cpp` defines them; build.sh regenerates
  them unless `-n` is passed (never pass `-n`, the link would fail).
- Outcome of every existing case with the fix (traced line by line; the fix only adds traversals for a
  `SetLanguage` that changes the explicit language without changing the actor's effective language while a signal
  exists):

| File | Cases | Result |
|---|---|---|
| utc-Dali-ActorLanguage.cpp | InheritLanguageConstantP, GetEffectiveLanguageWithoutApplicationLanguageP, GetEffectiveLanguageApplicationLanguageP, SetLanguageP, SetLanguageKeepsLayoutDirectionP | unchanged: no signal entry exists, so `IsTraversalRequired()` is false |
| | SetLanguageStoredAsGivenP, SetLanguageLayerP, LanguageChangedSignalSetLanguageP, SelfP, ExplicitSubtreeSkippedP, BeforeApplicationLanguageP, CallbackSetLanguageP, CallbackSetOwnLanguageP, CallbackMoveP, CallbackDestroyP, AddSubtreeP, InsertAboveBelowP, SwitchParentP, SceneDiscardP, ApplicationLanguageP, RecountP, RecountFirstApplicationLanguageP, AfterAttachP, DestroyP, AfterCoreDestroyedP, WithoutCoreP, UtcDaliCoreNotifyApplicationLanguageChangedP | unchanged: every `SetLanguage` with a signal present changes the effective language (it traversed before too), hits the early return (e.g. 373, 401, 552), runs before any signal exists, or runs without Core |
| | InitialValueP (521), WithoutSlotP (557), AddP (596), NotEmittedOnDetachP (747, 752), FirstApplicationLanguageP (880) | unchanged: the new or changing traversal starts at a childless actor without a signal; the pending child is compared later at its attach, as asserted |
| | SetLanguageApplicationLanguageValueP (299: "fr_FR" = application value) | now traverses; child up to date → still 0 records |
| | LanguageChangedSignalEffectiveUnchangedP (491, 493) | now traverses twice; child up to date → still 0 records |
| utc-Dali-Internal-ActorLanguageTable.cpp | ExplicitCountP, SignalCountP, TraversalRequiredP, RecountP, GetN | unchanged: no `SetLanguage` with an unchanged effective language while a signal exists (TraversalRequiredP:136 runs before the first signal); counts are not changed by a traversal that emits nothing |

## 5. Non-code updates

### 5.1 Design doc `/home/jae/ai/locale-subtree-design.md` (Korean, conclusions only)

All lines read; every old string below occurs exactly once, the line count and the 5 mermaid blocks are unchanged,
and no "다음에 붙을/붙일 때", "effective가 바뀌면" or "다르게 남아" remains (verified in memory).

- **Line 16 (goal): unchanged.** "effective language가 바뀌면 ... 알립니다" stays true: a deferred notification
  reports a change of the effective language that happened at a removal; when it is compared is in section 2.

Each edit replaces one whole line; old and new are given verbatim in `text` blocks (copy exactly).

- **Line 43 (section 2 rule table, row 변경 signal)** old:
```text
| 변경 signal | `LanguageChangedSignal(actor, language)`은 effective language를 마지막으로 알린 값과 비교해 다르면 옵니다. 비교하는 때는 그 actor나 조상에 부른 `SetLanguage`가 그 actor의 effective language를 바꿀 때, 그 actor가 부모에 붙을 때(`Add`, `InsertAbove`, `InsertBelow`), 조상이 붙을 때 그 actor와 그 사이의 actor에 명시 language가 없을 때, 애플리케이션 language가 바뀔 때입니다. 떼어 낼 때는 오지 않고, 다음에 붙을 때 비교합니다. 자신이나 조상에 명시 language가 있는 actor는 애플리케이션 language가 바뀌어도 effective language가 바뀌지 않으므로, 마지막으로 알린 값이 지금 값과 같으면 오지 않습니다. 시작할 때 애플리케이션 language를 처음 받는 것은 알리지 않습니다 |
```
  new:
```text
| 변경 signal | `LanguageChangedSignal(actor, language)`은 effective language를 마지막으로 알린 값과 비교해 다르면 옵니다. 비교하는 때는 `SetLanguage`로 그 actor나 조상의 명시 language를 바꿀 때, 그 actor나 조상이 부모에 붙을 때(`Add`, `InsertAbove`, `InsertBelow`), 애플리케이션 language가 바뀔 때입니다. 조상일 때는 그 actor와 그 사이의 actor에 명시 language가 없을 때만 비교합니다. 있으면 그 actor의 effective language가 바뀌지 않기 때문입니다. 떼어 낼 때는 오지 않고, 그 actor를 다음에 비교할 때 옵니다. 자신이나 조상에 명시 language가 있는 actor는 애플리케이션 language가 바뀌어도 effective language가 바뀌지 않으므로 오지 않습니다. 시작할 때 애플리케이션 language를 처음 받는 것은 알리지 않습니다 |
```
- **Line 192 (mermaid `set-view-locale`)** old:
```text
  Core->>Core: [신규] effective가 바뀌면 subtree를 돌며 signal이 있는 actor를 모음<br/>(명시 language가 있는 자손 아래는 건너뜀, 마지막으로 알린 값과 같으면 제외)
```
  new:
```text
  Core->>Core: [신규] subtree를 돌며 signal이 있는 actor를 모음<br/>(명시 language가 있는 자손 아래는 건너뜀, 마지막으로 알린 값과 같으면 제외)
```
- **Line 249 (5.2 bullet)** old:
```text
- 자신이나 조상에 명시 language가 있는 actor에는 effective language가 바뀌지 않으므로 보내지 않습니다. 마지막으로 알린 값이 지금 값과 다르게 남아 있던 actor만 지금 값으로 따라잡습니다.
```
  new:
```text
- 자신이나 조상에 명시 language가 있는 actor에는 effective language가 바뀌지 않으므로 보내지 않습니다.
```
- **Line 273 (5.3 bullet)** old:
```text
- 떼어 낼 때, 부모가 소멸할 때, Scene 해제와 core 종료 때는 signal을 보내지 않습니다. 다음에 붙을 때 마지막으로 알린 값과 비교하므로 바뀐 language를 놓치지 않습니다.
```
  new:
```text
- 떼어 낼 때, 부모가 소멸할 때, Scene 해제와 core 종료 때는 signal을 보내지 않습니다. 떼어 낸 actor는 그 actor나 조상을 다시 붙일 때, 그 actor나 조상의 명시 language를 바꿀 때, 애플리케이션 language가 바뀔 때 마지막으로 알린 값과 비교하므로 바뀐 language를 놓치지 않습니다.
```
- **Line 288 (6장 4번; only the start of the line changes, up to `signal bit가`, the rest is identical)** old:
```text
4. **순회:** `SetLanguage`가 effective를 바꿀 때와 부모에 붙일 때 합니다. 붙이는 호출(`Add`, `InsertAbove`, `InsertBelow`)은 모두 `ActorParentImpl::AddChild`를 거치므로 그곳에서 합니다. 시작 actor와 그 자손을 돌되, 명시 language가 있는 자손 아래는 건너뜁니다. signal bit가 켜진 actor 중 effective가 마지막으로 알린 값과 다른 것만 모읍니다. signal이 있는 actor가 없거나, 명시 language가 하나도 없고 마지막으로 알린 값이 모두 애플리케이션 language와 같으면 돌지 않습니다. 뒤의 경우에는 모든 actor의 effective가 애플리케이션 language라 바뀔 값이 없습니다. 이를 위해 표는 명시 language의 수와, 애플리케이션 language와 다른 마지막으로 알린 값의 수를 셉니다.
```
  new:
```text
4. **순회:** `SetLanguage`가 명시 language를 바꿀 때(effective가 그대로여도)와 부모에 붙일 때 합니다. 붙이는 호출(`Add`, `InsertAbove`, `InsertBelow`)은 모두 `ActorParentImpl::AddChild`를 거치므로 그곳에서 합니다. 시작 actor와 그 자손을 돌되, 명시 language가 있는 자손 아래는 건너뜁니다. 그 아래는 그 명시 language를 지정할 때와 그 아래에 붙일 때 이미 비교했으므로 건너뛰어도 놓치는 actor가 없습니다. signal bit가 켜진 actor 중 effective가 마지막으로 알린 값과 다른 것만 모읍니다. signal이 있는 actor가 없거나, 명시 language가 하나도 없고 마지막으로 알린 값이 모두 애플리케이션 language와 같으면 돌지 않습니다. 뒤의 경우에는 모든 actor의 effective가 애플리케이션 language라 바뀔 값이 없습니다. 이를 위해 표는 명시 language의 수와, 애플리케이션 language와 다른 마지막으로 알린 값의 수를 셉니다.
```
- **Line 290 (6장 6번)** old:
```text
6. **보내지 않는 경로:** `Remove`, `Unparent`, `RemoveAll`, 부모 소멸, Scene 해제, core 종료입니다. 다음에 붙일 때 따라잡습니다.
```
  new:
```text
6. **보내지 않는 경로:** `Remove`, `Unparent`, `RemoveAll`, 부모 소멸, Scene 해제, core 종료입니다. 그 actor를 다음에 비교할 때(2장) 따라잡습니다.
```
- Checked and unchanged: 104-105 (signal doc copies section 2; INHERIT note), 221-225 (5.1 bullets), 244 (diagram
  `app-locale-change`, "effective가 바뀐 등록 actor"), 248, 262-270 (diagram `move-detach-reattach`: re-attach compares,
  still true), 286, 289, 291, 304-305 (costs: "순회는 `SetLanguage`와 부모에 붙일 때만" still true).

Diagrams and Confluence copies (after the doc edit):
```bash
bash /tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad/r1244/render.sh
cp /tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad/r1244/set-view-locale.svg \
   /tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad/r1244/set-view-locale.png \
   /home/jae/ai/locale-subtree-design-diagrams/
SC=/home/jae/ai/locale-subtree-review/evidence/scripts && cd /home/jae/ai && python3 -I $SC/confluence-md.py locale-subtree-design.md locale-subtree-design-confluence.md && python3 -I $SC/confluence-wiki.py locale-subtree-design-confluence.md locale-subtree-design-confluence-wiki.txt
```
Only `set-view-locale` changes (line 192); copy only that pair. render.sh asserts 5 blocks, uses mmdc at
`/home/jae/.npm/_npx/23232c69e5d221f3/node_modules/.bin/mmdc` and `scratchpad/mmd/pp.json` (both present). Check the
new PNG shows the label without "effective가 바뀌면".

### 5.2 PR text `/home/jae/ai/pr-actor-language-core.md`

Only two lines become inaccurate (Summary 6 lines, Changes 7 lines, both stay ≤ 10; line counts unchanged):
- **Line 14** old:
```text
- 떼기, 부모 소멸, Scene 해제, Core 종료 때는 보내지 않고 다음에 붙을 때 따라잡습니다. `~Actor`는 `IsCoreRunning()` 검사 안에서 표를 정리합니다.
```
  new:
```text
- 떼기, 부모 소멸, Scene 해제, Core 종료 때는 보내지 않고, 다시 붙이거나 명시 language를 바꾸거나 애플리케이션 language가 바뀔 때 따라잡습니다. `~Actor`는 `IsCoreRunning()` 검사 안에서 표를 정리합니다.
```
- **Line 16** old:
```text
- UTC: `utc-Dali-ActorLanguage.cpp` 34개, `utc-Dali-Internal-ActorLanguageTable.cpp` 5개.
```
  new:
```text
- UTC: `utc-Dali-ActorLanguage.cpp` 35개, `utc-Dali-Internal-ActorLanguageTable.cpp` 5개.
```
- Line 4 ("지정할 때, 부모에 붙을 때, 애플리케이션 language가 바뀔 때 ... 비교합니다") and line 13 stay accurate.

## 6. Build and test (allowed by the user: private prefix `/home/jae/dali/lang-env/opt` only, never dali-env)

The Bash tool runs zsh, which does not word-split `$VAR`; run every block below with `bash` as written.
Facts: env.sh sets `P=/home/jae/dali/lang-env/opt`, `LD_LIBRARY_PATH=$P/lib` (env.sh:2-6); the test binary has no
RPATH/RUNPATH and needs `libdali3-core.so.3` (readelf), so `LD_LIBRARY_PATH` selects the core library at run time.
The installed library and both test binaries are from 2026-12-08 18:41-18:44, older than HEAD (commit time
2026-12-09 02:30); since then only `const-string.cpp` and `utc-Dali-Internal-ConstString.cpp` changed (find -newer).

**6.1 Quick syntax check (before 6.4, because 6.4 deletes `automated-tests/build`, whose flags are used here).**
Verified by the Architect on the in-memory patched files: rc 0 each, about 4 s, no file produced. `--coverage` must
be stripped (with it gcc writes a `.gcno` even under `-fsyntax-only`, observed) and `-rdynamic` is link-only.
```bash
bash -s <<'SH'
R=/home/jae/dali/dali-core-language
F=/home/jae/dali/lang-build/core/CMakeFiles/dali3-core.dir/flags.make
DEF=$(sed -n 's/^CXX_DEFINES = //p' $F); INC=$(sed -n 's/^CXX_INCLUDES = //p' $F); FLG=$(sed -n 's/^CXX_FLAGS = //p' $F)
F2=$R/automated-tests/build/src/dali/CMakeFiles/tct-dali-core.dir/flags.make
INC2=$(sed -n 's/^CXX_INCLUDES = //p' $F2); FLG2=$(sed -n 's/^CXX_FLAGS = //p' $F2 | sed 's/--coverage//; s/-rdynamic//')
D=$(mktemp -d); cd $D
/usr/bin/c++ $DEF $INC $FLG -fsyntax-only $R/dali/internal/event/actors/actor-impl.cpp; echo "actor-impl.cpp rc=$?"
/usr/bin/g++ $INC2 $FLG2 -fsyntax-only $R/automated-tests/src/dali/utc-Dali-ActorLanguage.cpp; echo "utc rc=$?"
echo "files left: $(ls -A | wc -l)"; cd /; rmdir $D
SH
```
The library flags are `-DDEBUG_ENABLED -DPIC -DSTDC_HEADERS -Ddali3_core_EXPORTS`, includes the worktree first, and
`-Werror -Wall -Wextra -Werror=shadow ...`, so a leftover unused variable fails here.

**6.2 Keep the pre-fix core library for a red check (before 6.3).**
```bash
mkdir -p /tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad/old-core-lib
cp -L /home/jae/dali/lang-env/opt/lib/libdali3-core.so.3 /tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad/old-core-lib/libdali3-core.so.3
```

**6.3 Library: `bash /home/jae/dali/lang-build/build-core.sh`.** cmake (Debug, `-DENABLE_EXPORTALL=ON`, ccache
launcher) + `make -j4 install` into the private prefix (build-core.sh:8-9); logs
`/home/jae/ai/locale-impl/build-logs/core-cmake.log`, `core-make.log`; prints "core build+install OK in N s".
Rebuilds about 185 TUs: the 184 that include `actor.h` (its mtime changes; preprocessed output identical, so ccache
can serve them in preprocessor mode) plus `const-string.cpp`; real compiles: `actor-impl.cpp`, `const-string.cpp`.
Previous full build took about 7 min (log mtimes 18:34 → 18:41). The cache is full (5.0/5.0 GiB, 1355 cleanups), so
older entries may be evicted; then expect up to a cold build.

**6.4 Tests: `bash /home/jae/dali/lang-build/build-core-tests.sh`.** Runs `automated-tests/build.sh` with no option,
which **wipes `automated-tests/build`** (build.sh:24-27), regenerates both `tct-*-core.h` (build.sh:40-43) and builds
`dali` and `dali-internal` with `make -j7` through `/usr/lib/ccache/g++` (build.sh:47-59): 227 TUs and two links.
Previous run about 3 min (18:41 → 18:44). No-wipe alternative, not needed here: `./build.sh -r` (keeps build/, still
regenerates the headers; never add `-n`). Then:
```bash
bash -s <<'SH'
. /home/jae/dali/lang-build/env.sh
cd /home/jae/dali/dali-core-language/automated-tests
echo "new case in header: $(grep -c '"UtcDaliActorLanguageChangedSignalEffectiveUnchangedAfterRemoveP"' src/dali/tct-dali-core.h)"   # expect 1
echo "ConstString long cases left: $(grep -c UtcDaliConstStringLongerThan src/dali-internal/tct-dali-internal-core.h)"            # expect 0
OLD=/tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad/old-core-lib
LD_LIBRARY_PATH=$OLD:$P/lib build/src/dali/tct-dali-core UtcDaliActorLanguageChangedSignalEffectiveUnchangedAfterRemoveP; echo "pre-fix lib rc=$?"
build/src/dali/tct-dali-core UtcDaliActorLanguageChangedSignalEffectiveUnchangedAfterRemoveP; echo "fixed lib rc=$?"
SH
rm -rf /tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad/old-core-lib
```
Expected: pre-fix rc != 0 with the `records.size()` check after `middle.SetLanguage("ko_KR")` reporting 0 instead of
1 (it may then crash on `records[0]`, the file's usual pattern after a size check; any non-zero exit with that report
is the expected red); fixed rc = 0. The pre-fix library exports the same symbols (no API change; `const-string.h`
unchanged since that build).

**6.5 Edit `/home/jae/dali/lang-build/run-new-tests.sh`: delete lines 13-15** (the two cases no longer exist):
```bash
for t in UtcDaliConstStringLongerThanPage UtcDaliConstStringLongerThan65535; do
  if timeout 120 $B/dali-internal/tct-dali-internal-core $t > /dev/null 2>&1; then pass=$((pass+1)); else fail=$((fail+1)); failed+=("$t"); fi
done
```
Then `bash /home/jae/dali/lang-build/run-new-tests.sh` (the file is not executable). It runs every
`int Utc...(void)` of the two language files one by one (line 7). Expected: `new/changed tests: pass=40 fail=0`.

**6.6 Full suites, per case: `bash /home/jae/dali/lang-build/run-suites-percase.sh`.** Runs each case of the
regenerated headers with `xargs -P 4` and `timeout 120`; exit code 0 = pass. Expected:
`dali-internal: total=300 fail=0` and `dali: total=4116 fail=0` (previous baseline 302 and 4115, 0 failures, about
1 min and 3 min; 302 included the two removed ConstString cases). Pre-existing limitation, not changed: line 7 selects
`{"Utc...` entries only, so the 66 lowercase `utc...` cases of the `dali` suite (e.g. `utcDaliActorCulled`) are not
run, as in the baseline. On a failure: `grep -v '^0 ' /home/jae/ai/locale-impl/build-logs/<module>-results.txt`, then
rerun the case alone (`. env.sh; cd automated-tests; build/src/<module>/tct-<module>-core <Case>`).

## 7. Alternatives and invariant check

Prior decisions the change must keep, and the chosen option against each:

| # | Decision / invariant (source) | Chosen fix |
|---|---|---|
| D1 | Actor size unchanged (design doc 19, 285, 287; actor-language-table.h:47-48) | yes: no member added |
| D2 | Zero cost for apps not using the feature (design doc 304; gate actor-language-table.cpp:112-115) | yes: gate kept; without signals no traversal and now no effective-language computation in `SetLanguage` |
| D3 | No callback during traversal; collect `ActorPtr`, then emit (actor-parent-impl.h:290; design doc 289) | yes: same `CollectLanguageChanges` + `Emit` |
| D4 | Removal never notified (design doc 290; actor.h paragraph) | yes: no detach path touched |
| D5 | ABI: no new virtual, no public API change (design doc 101) | yes: body and comments only |
| D6 | Effective language computed on demand, not stored (design doc 286) | yes |
| D7 | Attach traversal skips explicit subtrees (design doc 288; actor-parent-impl.cpp:739-743) | yes, unchanged; made safe by (I) |
| D8 | First application language silent (actor.h:3192; actor-language-table.cpp:136-153) | yes, unchanged |
| D9 | User's choice (가): drop `newLanguage != oldLanguage`, keep `IsTraversalRequired()` | yes, exactly |
| D10 | No text/Label logic change; language does not change direction (actor.h:2301-2303) | yes |

Alternatives considered:
- **B. Gate `newLanguage != oldLanguage || GetDifferentLastNotifiedCount() > 0u`.** Satisfies D1-D8, D10; violates D9.
  Correct only through (I) (a pending actor's last value differs from the application language), and saves nothing
  once any signal holder sits under a language other than the application language, the normal case when the
  feature is used. Rejected.
- **C. Skip the traversal when clearing (`INHERIT`) leaves the effective language unchanged** (by (I) nothing pending
  can be under a previously explicit actor). Saves a rare walk, adds a condition whose correctness depends on (I);
  violates D9. Rejected.
- **D. Make the attach walk enter explicit subtrees and compare each signal holder with its own effective language.**
  Violates D7, raises the cost of every attach, and still leaves the actor pending until an attach. Rejected.
- **E. Compare on removal.** Violates D4. Rejected.
- **F. Per-entry "pending" mark set at removal.** Needs a subtree walk on every removal (against D2/D4 cost goals)
  or more bookkeeping. Rejected.

## 8. Risks

- **Visible behaviour:** a `SetLanguage` that changes an explicit language without changing the actor's effective
  language (e.g. setting the application value, or clearing a language equal to the inherited one) can now emit on
  pending descendants, with their current effective language, earlier than before (previously at the next
  application language change or never before an attach). The value is always the current effective language;
  callbacks that re-translate are idempotent. The API is not merged yet, so no compatibility issue.
- **Callbacks inside `SetLanguage`:** such calls can now run callbacks where they ran none before, with the same
  re-entrancy rules as any emitting `SetLanguage`.
- **Cost:** with signals present, every explicit-language change walks its inheriting subtree, O(subtree), including
  `SetLanguage(<application value>)` on a large root (previously free). Same bound as a changing call; no callback
  unless something is pending. Apps without signals: no walk, and two fewer `GetEffectiveLanguage` calls.
- **Build cost:** the `actor.h` paragraph keeps 11 lines, so preprocessed output is identical (verified); hits depend
  on surviving ccache entries (6.3).

## 9. Implementer checklist (in order)

1. Edits 1.1-1.3 in `dali/internal/event/actors/actor-impl.cpp`.
2. Edit 3.1 in `dali/public-api/actors/actor.h` (lines 3182-3192, 11 → 11 lines).
3. Edits 4.1 (insert before line 500) and 4.2 (line 476) in `automated-tests/src/dali/utc-Dali-ActorLanguage.cpp`.
4. Optional format check: `/data/data/com.termux/files/usr/bin/clang-format --style=file --assume-filename=<file> < <file> | diff - <file>`
   on both C++ files (clang-format 21.1.8; both patched files verified stable in memory).
5. Section 6 in order: 6.1 → 6.2 → 6.3 → 6.4 → 6.5 → 6.6.
6. Design doc edits 5.1, render, copy `set-view-locale.{svg,png}`, regenerate Confluence copies.
7. PR text edits 5.2.
8. No commit, amend or push.

## Appendix: verification done by the Architect

- All edits of sections 1, 3.1, 4.1, 4.2, 5.1 and 5.2 were applied in memory (patched content piped to the tools,
  never written; the helper scripts lived in the session scratchpad and were deleted): each old string occurs
  exactly once; line counts as stated; the mermaid block count stays 5. The plan's code and text blocks were
  extracted back from this file and compared with those patches: identical.
- A first `-fsyntax-only` try with `--coverage` left `/tmp/a-utc-Dali-ActorLanguage.gcno` (29 bytes); it was deleted
  and the recipe in 6.1 strips `--coverage`.
- clang-format 21.1.8 with the repository `.clang-format`: both patched C++ files unchanged by formatting; both
  current files also stable.
- `-fsyntax-only` with the build flags on the patched `actor-impl.cpp` (library flags) and patched
  `utc-Dali-ActorLanguage.cpp` (test flags, without `--coverage`/`-rdynamic`): rc 0 both; the patched test file has 35
  `int Utc...(void)` cases.
- Patched `actor.h` preprocesses to the same output as the current one (md5 `cf528e23d2e24e9877802cec7dfdc221`).
- Counts: 184 of 335 library TUs, 148 of 156 `dali` and 64 of 71 `dali-internal` test TUs depend on `actor.h`;
  retriever lists 300 `dali-internal` and 4181 `dali` cases now (4115 `Utc...` + 66 `utc...`).
