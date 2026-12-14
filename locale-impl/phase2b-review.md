# Phase 2b review: root layers report LTR/RTL and are notified as before (Reviewer)

Stage: REVIEWER, read-only. Inputs: `phase2b-plan.md` (sha256 `18aee726...89c3f3`), `phase2b-impl.md`, the UNCOMMITTED
working tree of dali-core (`AddDefaultLayoutDirection2`, HEAD `7b5d8c184`), dali-adaptor `UseDefaultLayoutDirection2`
(`56364e3be`, no change), the design-document patch, the two v2 PR texts and the commit message drafts.

Nothing in any repository or document was edited, staged, committed or switched; no library and no UTC was built or
run; no agent was spawned. The only file written and kept is this one. Scratch files (a `git show` copy of the
baseline `adaptor-impl.cpp`, and a model of the walk / setter / emit guard / old adaptor loop / new Core loop:
`model2.cpp`, output `model2.out`, 20 scenarios) are in `/tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad/phase2b-review/`.

Citations: `[C]` = `/home/jae/dali/dali-core` working tree, `[A]` = `/home/jae/dali/dali-adaptor` at `56364e3be`,
`[U]` = `/home/jae/dali/dali-ui`, `[D]` = `/home/jae/ai/locale-subtree-design.md`. `base:` = read with `git show` from
the pre-patch baseline (core `e920b0755`, adaptor `1275457bf`). GL = `GetLayoutDirection()` / `LAYOUT_DIRECTION` getter,
GE = `GetEffectiveLayoutDirection()` / `LAYOUT_DIRECTION_LEGACY` getter, LI = `INHERIT_LAYOUT_DIRECTION_LEGACY` getter,
LDCS = `LayoutDirectionChangedSignal`, PSS = `PropertySetSignal`. Allowed differences: (R) the requirement, (G) the
requested getter, (L) the legacy inherit flag.

## Verdict: PASS

No BLOCKING finding. 3 NON-BLOCKING findings (two behaviours outside R/G/L that need the user's word, one PR sentence),
5 NITs, 7 notes for the proposal. 18 candidate findings were refuted (section 4).

Not verified, and not verifiable in this job: runtime behaviour. The 16 cases were traced against the code and, for
the re-entrant ones, against a scratch model; they were not executed.

## 1. Reviewed state

| Item | Value | Check |
|---|---|---|
| dali-core working tree | 9 files ` M`, +373 / -106, nothing staged, no stash, no untracked file | `git status --short`, `git diff --cached --quiet` = 0, `git diff \| sha256sum` = `a02c0707...f03e5` (equal to `phase2b-impl.md` 5.6: nothing changed after the Implementer) |
| Code equals the plan | yes | each `after` block of e1 to e15 occurs once; undoing the 15 edits gives `HEAD` byte for byte (8 files); the UTC file equals the `core-utc-file` block (797 lines); both PR texts equal their plan blocks |
| dali-adaptor | clean, `HEAD` = `56364e3be`; `git diff 1275457bf 56364e3be` = 2 files, +6 / -14 | `git status --short` empty |
| Other branches | untouched | core `AddDefaultLayoutDirection` = `7b5d8c184`, `AddActorLanguage` / `devel/master` = `c49948d74`, `origin/devel/master` = `e920b0755`; adaptor `UseDefaultLayoutDirection` = `56364e3be`, `AddActorLanguage` = `1275457bf`, `AddTranslationApi` = `854cc4504` (reflogs: last moves are before the 2b branches were created) |
| `build/scripts/dali_env` | untouched | `git diff --quiet HEAD -- build/scripts/dali_env` = 0 |
| dali-ui | clean, `upstream_devel` `49d7b0a4` | `git status --short` empty |
| Design document | not applied, sha256 `d8ce62e9...85c666` before and after my dry run | `sha256sum` |

## 2. Findings

### 2.1 BLOCKING

None.

### 2.2 NON-BLOCKING

**N1 (parity, user decision). Writing `INHERIT_LAYOUT_DIRECTION_LEGACY = false` to a root layer that follows pins it.
This is outside R/G/L by the letter, and it is written only in the plan (C-3).**

- Evidence. The legacy flag setter calls `Actor::SetInheritLayoutDirectionEnabled`
  (`[C] dali/internal/event/actors/actor-property-handler.cpp:588-592`), which clears the bit
  (`actor-impl.cpp:2063-2074`); `Actor::ApplyDefaultLayoutDirection` then returns at its first test (`:2083-2086`), so
  the root layer no longer takes the system direction. Baseline: the adaptor wrote every root layer at every update
  (`base:[A] dali/internal/adaptor/common/adaptor-impl.cpp:1636-1644`), and after its first write the bit was already
  false, so the same write had no lasting effect. Model scenario S17: baseline ends `R1:RTL`, 2b ends `R1:LTR`.
  The requirement names "never set to LTR/RTL" as the condition to follow; this application set neither.
- Refutation tried. (1) It follows from the mandated design: the "follows" state IS the existing bit, the legacy
  property writes that bit directly, and telling the two apart needs new per-root state, which the user excluded.
  (2) No code on this machine writes the flag on a root layer: in dali-ui, dali-toolkit, dali-adaptor, dali-extension
  and dali-demo the only references are two `case` labels of the View property hook
  (`[U] dali-ui-foundation/internal/views/view/view-data-impl.cpp:4539-4540`). The C# binder only exports the property
  index, under its old name (`/home/jae/dali/dali-csharp-binder/dali-csharp-binder/dali-core/actor-wrap.cpp:652-655`);
  what NUI writes with it cannot be checked here. So it is not a defect of the implementation; it is a consequence
  the user has to accept.
- `grep` over `phase2b-design-doc.diff` and both PR texts: the flag is mentioned only as the place where the state is
  VISIBLE (`phase2b-design-doc.diff:74`, `:94`; `pr-default-layout-direction-core-v2.md:5`), not that writing it changes
  the behaviour.
- Suggested fix (documents only, no code). Options: (a) accept and state it; (b) keep the baseline behaviour with a
  separate "set by the application" flag. Invariants: no new per-root state (a yes, b NO); parity apart from R/G/L
  (a: one more accepted difference, b yes); no legacy code change (a yes, b no). Recommended: (a). Add one sentence
  to `[D]` 8장 "동작이 바뀌는 것", for example: "root layer에 `INHERIT_LAYOUT_DIRECTION_LEGACY`를 false로 쓰면 방향을
  지정한 것이 되어 이후의 locale 변경을 따르지 않고, true로 쓰면 다시 따릅니다."

**N2 (parity, user decision). A direction value outside LTR/RTL stored on a root layer is no longer replaced by the
next system update. With the value `INHERIT` the root layer returns `INHERIT` from every getter until the application
sets LTR or RTL.**

- Evidence. `LAYOUT_DIRECTION_LEGACY` clears the bit and stores whatever integer it receives as the direction
  (`[C] actor-property-handler.cpp:576-586`; `Scripting::GetEnumerationProperty` casts any INTEGER,
  `dali/devel-api/scripting/scripting.h:106-142`); `LAYOUT_DIRECTION` does the same for an integer other than 0, 1, 2
  (`:563-573`, `actor-impl.cpp:2050-2061`). With the bit cleared the root layer is "set": `ApplyDefaultLayoutDirection`
  skips it (`actor-impl.cpp:2083-2086`) and the getter returns the stored value (`actor-impl.h:2281-2284`). If the
  stored value is `INHERIT`, a later `SetLayoutDirection(INHERIT)` is a no-op as well, because the setter compares
  `INHERIT` with the stored `INHERIT` (`actor-property-handler.cpp:567-571`); with any other stored integer that call
  sets the bit again and the next system update repairs the root layer. Baseline: the next adaptor write replaced the value
  (`base:[C] actor-property-handler.cpp:563-571` compares the stored value with the system direction). Model scenario
  S19: baseline ends `R1:RTL[GL=RTL]`, 2b ends `R1:INHERIT[GL=INHERIT]` with the inheriting children on `INHERIT` too.
- Refutation tried. The input is out of contract: the legacy property is documented "LEFT_TO_RIGHT / RIGHT_TO_LEFT
  only" (`[C] dali/devel-api/actors/actor-devel.h:187-192`), the hole exists in the baseline for every actor, and the
  plan names it as an existing exception (I3, section 4 last paragraph). What the plan does not say is that the
  baseline healed a ROOT layer at the next locale change and 2b does not, and that the stated rule "the getter of a
  root layer never returns `INHERIT`" has this one exception.
- Suggested fix. Options: (a) accept as out of contract and say so where the exception is listed; (b) let
  `ApplyDefaultLayoutDirection` also take over a root layer whose stored direction is neither LTR nor RTL (one more
  condition and one UTC); (c) reject such values in the two setters. Invariants: no new state (all yes); app-set
  LTR/RTL never overwritten (all yes); parity for in-contract input (a yes, b yes, c NO: changes the legacy setter
  for every actor); scope = plan (a yes, b no, c no). Recommended: (a); (b) only if the user wants the getter rule
  to hold for any input.

**N3 (document). The adaptor PR text lists two differences for a root layer that follows; there are three.**

- Evidence. `/home/jae/ai/pr-default-layout-direction-adaptor-v2.md:4` ends "다른 점은 `INHERIT_LAYOUT_DIRECTION_LEGACY`가
  true로 남는 것과, `INHERIT`를 지정한 뒤에도 getter가 실제 방향을 돌려주는 것입니다." A root layer that the adaptor has
  not written yet (start with an empty locale: `[A] adaptor-impl.cpp:434-438`; default window before `Start`) returned
  `INHERIT` in the baseline (`base:[C] dali/internal/event/actors/actor-impl.h:2277-2280`) and returns
  `LEFT_TO_RIGHT` now (`[C] actor-impl.h:2281-2284`; plan matrix row A1).
- Refutation tried. The sentence could be read as limited to root layers that have received a direction, but it
  follows "보이는 동작은 지금과 같습니다" and reads as the complete list. The design-document patch has the complete
  statement (`phase2b-design-doc.diff:94`: "adaptor가 방향을 설정하기 전의 root layer와 `INHERIT`를 지정한 root layer도").
- Suggested fix. Replace the last sentence of line 4 with: "다른 점은 `INHERIT_LAYOUT_DIRECTION_LEGACY`가 true로 남는
  것과, adaptor가 방향을 설정하기 전이나 `INHERIT`를 지정한 뒤에도 getter가 `INHERIT` 대신 실제 방향을 돌려주는 것입니다."
  (Summary stays 6 lines.)

### 2.3 NIT

- **T1 `AddWindow`: "nobody can hold the new root layer before the old write" (plan section 4, F-b) has one exotic
  exception.** The default camera is announced by `ObjectCreatedSignal` (`[C] scene-impl.cpp:143`,
  `object-registry-impl.cpp:60-65`) and is then parented (`scene-impl.cpp:145`, `actor-parent-impl.cpp:127`,
  `actor-impl.cpp:2205-2210`), so a callback connected to the camera's `OnSceneSignal` reaches the root layer through
  `GetParent()` before the old write (`base:[A] adaptor-impl.cpp:705-706`). Through that route the baseline showed
  GE `LEFT_TO_RIGHT` until the write and then LDCS + PSS on the new root layer; 2b shows the system direction from
  the start and neither signal (model S4). The only `ObjectCreatedSignal` user on this machine is the adaptor's object
  counter (`[A] dali/internal/system/common/object-profiler.cpp:54`). No change needed; when the proposal says "not
  observable", "not observable in practice" is the accurate wording. Keeping the write is not an option: a
  `SetProperty` would pin every new window, and a call to `SetDefaultLayoutDirection()` would add a PSS on all other
  root layers.
- **T2 Design-document patch, two sentences.** (1) `phase2b-design-doc.diff:28` says the public docs add "…는 것만
  더합니다" (three items), but `[C] dali/public-api/actors/actor.h:797-798` also documents when `INHERIT` takes
  effect ("from the next time the platform sets it"). (2) `[D]:104` (not in the patch) says `GetLanguage()` /
  `GetEffectiveLanguage()` relate like `GetLayoutDirection()` / `GetEffectiveLayoutDirection()`; for a root layer that
  is no longer true (`GetLanguage()` returns the explicit value, `GetLayoutDirection()` the used one). A bracket
  "(root layer의 `GetLayoutDirection()`은 예외, 5.4)" would do.
- **T3 `Actor::SetLayoutDirection()` note.** `[C] actor.h:2266-2267` says a root layer set to `INHERIT` "follows the
  default layout direction" without the timing; the reader gets it only through "See Actor::Property::LAYOUT_DIRECTION".
  Optional: "...follows the default layout direction from the next time the platform sets it."
- **T4 Wording.** Core PR `Changes` line 14 ("방향이 다르면 기존 전파를 한 뒤 ... 알립니다") can be read as "notified only
  when the direction differs"; the Summary (line 3) is clear. The adaptor comment
  `[A] adaptor-impl.cpp:1634` still says "root layers that inherit their layout direction" while the 2b docs say
  "follow"; it is true for the bit and was left alone on purpose.
- **T5 Carried over from the phase-2 review, unchanged by 2b.** `ApplyDefaultLayoutDirection()` documents
  `@pre The actor is a root layer` (`[C] actor-impl.h:2319`) without `DALI_ASSERT_DEBUG(mIsRoot)`. A scene discarded by
  a callback is still visited through the copy (`core-impl.cpp:392-399`) and now also gets the PSS; the relayout
  request of its root layer is erased when the root layer dies with the scene (`layer-impl.cpp:148-158`,
  `relayout-controller-impl.cpp:423-426`), and stays only if the application keeps that root layer alive
  (`relayout-controller-impl.cpp:456`), a hazard that exists for any root layer that outlives its scene.

### 2.4 Notes for the proposal (not findings)

- **P1 Runtime not verified.** 16 cases traced, none run. The installed prefix predates the API (`phase2b-impl.md` N4).
- **P2 Discrimination.** 12 of the 16 cases fail on the phase 2 code; `...SignalP`, `...InheritN`,
  `...SetInCallbackP` and `...InheritWithoutParentP` pass on both, by design (section 3.5).
- **P3 Consequences that are part of (R) and are documented:** setting the direction a root layer already returns
  pins it (`[D]` patch 5.4, core PR Summary line 4); `INHERIT` takes effect at the next system update, as in the
  baseline. A direction set before `Adaptor::Start()` is kept.
- **P4 NUI (TizenFX) is not on this machine;** readers and writers of the two legacy properties on a root layer could
  not be checked (N1, N2).
- **P5 Public doc sentences** (4 places: `[C] actor.h:795-800`, `:2266-2267`, `:2277`, `actor-enumerations.h:105`) need
  the core owner's approval. `GetEffectiveLayoutDirection()` and `LayoutDirectionChangedSignal()` equal the baseline
  text again (`git diff e920b0755 -- dali/public-api/actors/actor.h` has 3 hunks).
- **P6 Commit drafts.** Trailer `Claude Opus 5.5` as the brief says. The core PR text describes phase 2 + 2b as one
  change; it fits the squashed commit.
- **P7 After approval:** apply the design patch, re-render `internal-structure` and `app-locale-change`, regenerate
  the Confluence copies.

## 3. Verification

### 3.1 Parity walk (checklist 1)

Both sides were read: baseline `base:[A] adaptor-impl.cpp:421-439` (Start, only for a non-empty locale), `:700-720`
(AddWindow, write at `:705-706`), `:1579-1592` (UpdateLocale), `:1636-1644` (loop, value re-read per window);
`base:[C] actor-impl.h:2277-2280`, `actor-property-handler.cpp:563-590`, `actor-impl.cpp:2050-2074`. 2b:
`[C] core-impl.cpp:378-400`, `actor-impl.cpp:2050-2107`, `actor-impl.h:2281-2284`, `actor-property-handler.cpp:563-592`,
`:1509-1526`, `layer-impl.cpp:122-123`, `[A] adaptor-impl.cpp:434-438`, `:700-718`, `:1584`, `:1632-1636`.
Common facts: `Object::SetProperty` = setter, then `OnPropertySet`, then PSS if connected, whether or not the value
changed (`[C] object-impl.cpp:399-515`, nothing after the switch of `SetDefaultProperty`:
`actor-property-handler.cpp:694-700`); `OnPropertySet` is overridden only by `CameraActor` and `CustomActor`
(`grep -rn OnPropertySet dali/`), so it is empty for a root `Layer`; the old adaptor value and the new one are both
`Property::Value(LayoutDirection::Type)` = INTEGER (`property-value.h:211-215`); the walk emits LDCS and calls
`RelayoutRequest()` per changed actor (`actor-parent-impl.cpp:708-727`). "Model" = scratch model, events compared line
by line between the old adaptor loop and the new Core loop.

| Situation | Baseline | 2b | Result |
|---|---|---|---|
| Never written (before `Start`, empty locale, Core only) | GL `INHERIT`, GE LTR, LI true | GL LTR, GE LTR, LI true | (G) |
| `Start`, direction X, root follows | LDCS + relayout per changed actor if X differs, then PSS(X) always; bit cleared | same events in the same order (model S1, S2: identical) | = , LI (L) |
| `Start`, root set to Y before | overwritten, PSS(X) | kept, nothing | (R) |
| `AddWindow` | write: LDCS root + camera if RTL, PSS(root) | root starts with the value (`layer-impl.cpp:122-123`), camera LDCS at `Add` | state after return equal except LI (L); T1 |
| `UpdateLocale`, changed, follows | LDCS..., PSS(D') | identical (model S3) | = |
| `UpdateLocale`, unchanged, follows | PSS(D) only, no walk | PSS(D) only, no walk (`actor-impl.cpp:2088-2091`) | = |
| `UpdateLocale`, app-set root | overwritten / PSS | nothing | (R) |
| `UpdateLocale` after the app set `INHERIT` (also unchanged value) | LDCS if differs, PSS | identical (model S6); needs e7 (no early return) | = |
| App sets V different (setter, `SetProperty` INTEGER / STRING: one code path, `actor-property-handler.cpp:563-573`) | LDCS, PSS(V) | same; then kept | = / (R) |
| App sets V equal on a following root | PSS(V) | PSS(V); bit cleared (e6) | = / (R) (model S5) |
| App sets the same value on an app-set root | PSS only | PSS only | = |
| App sets `INHERIT` on an app-set root | bit set, no walk, PSS(`INHERIT`) | same (e4 = baseline body) | = , GL (G) |
| App sets `INHERIT` on a following root | PSS(`INHERIT`) | PSS(`INHERIT`) (model S7, S16) | = , GL (G) |
| `LAYOUT_DIRECTION_LEGACY` = LTR/RTL | same code | same code; then kept | = / (R) |
| `INHERIT_LAYOUT_DIRECTION_LEGACY` = true on an app-set root | bit set, direction kept until the next update | identical (model S18) | = |
| `INHERIT_LAYOUT_DIRECTION_LEGACY` = false on a following root | no lasting effect | pinned | N1 |
| Out-of-contract direction value | healed at the next update | kept | N2 |
| Core only | no notifications | no notifications | (G) only |

Root visiting order: `mWindows` (default window first, then `push_back` after the scene is created:
`base:[A] adaptor-impl.cpp:1630`, `:708-711`) and `mScenes` (`[C] core-impl.cpp:1090-1093`, `scene-impl.cpp:123`) have the
same order; they differ only inside a window's destructor between `RemoveWindow` and `Discard`
(`[A] scene-holder-impl.cpp:133-148`).

### 3.2 Correctness (checklist 2)

| Point | Result | Evidence |
|---|---|---|
| Getter | Root layer returns `mLayoutDirection`; a layer that is not the root still returns `INHERIT` | `[C] actor-impl.h:2281-2284`; `mIsRoot` is const, true only for `ROOT_LAYER` (`actor-impl.cpp:1607`, `actor-impl.h:2672`). All read paths end there: public getter `dali/public-api/actors/actor.cpp:705-708`, property getter `actor-property-handler.cpp:1509-1513`, current value falls back to it (`actor-impl.cpp:1960-1971`; no `LAYOUT_DIRECTION` case after `actor-property-handler.cpp:1647`) |
| Setter comparison | The new expression is the baseline getter expression, so every actor behaves as in the baseline; on a root layer a set of the value it returns clears the bit | `actor-property-handler.cpp:565-571` vs `base:actor-impl.h:2279`. Only caller of `Actor::SetLayoutDirection`: `:570`; the public setter goes through `SetProperty` (`actor.cpp:700-703`); `SetInheritLayoutDirectionEnabled` callers: `actor-impl.cpp:2054`, `actor-property-handler.cpp:590` |
| `ApplyDefaultLayoutDirection` | bit test, walk only if different, bit re-tested after the walk, then `OnPropertySet` + PSS (if connected) with handle, index, INTEGER value; the bit is never written | `actor-impl.cpp:2081-2107` |
| `Core::SetDefaultLayoutDirection` | validation before the store; no early return; copy of the scenes; stored value read per root | `core-impl.cpp:378-400` |
| `SetInheritLayoutDirectionEnabled` | byte-identical to the baseline | `git diff e920b0755 -- dali/internal/event/actors/actor-impl.cpp` has one hunk, the new function |
| `Layer::NewRoot` | direct assignment, no signal | `layer-impl.cpp:122-123` |
| No new state / virtual / friend | none | `git diff e920b0755 -- dali/ \| grep "^+" \| grep "friend\|virtual"`: no output; the only new data member is the per-Core value of phase 2 (`actor-language-table.h:217`) |
| Syntax | The three changed `.cpp` files and both UTC files compile | `-fsyntax-only` re-run by me with the flags of `/home/jae/dali/lang-build/core/CMakeFiles/dali3-core.dir/flags.make` (`-Werror -Wall -Wextra -Werror=shadow`) for `actor-impl.cpp`, `actor-property-handler.cpp`, `core-impl.cpp`, and with the plan's UTC flags for `utc-Dali-DefaultLayoutDirection.cpp` and `utc-Dali-Internal-ActorLanguageTable.cpp`: five `OK`, no compiler output |

### 3.3 Re-entrancy (checklist 3)

Model results (each scenario run once with the old adaptor loop and once with the new Core loop):

| Scenario | Events | Final state |
|---|---|---|
| S8 nested call with another value from the ROOT's LDCS callback, two windows | identical, including the dropped nested LDCS, the nested PSS(new), the outer walk that still hands the OUTER value to the children, and the outer PSS with that stale value | identical (root new value, its children the outer value) |
| S9 the same from a CHILD's LDCS callback | identical | identical |
| S10 nested call from the root's PSS callback (`...NestedCallP`) | identical: nested PSS of that root dropped by the emit guard, second root notified twice with the newest value | identical |
| S11 app sets `INHERIT` on the root from its LDCS callback | identical | GL (G) |
| S12 app sets a root that is not reached yet | 2b: kept, no system PSS | (R) |
| S13 / S20 app sets the root being walked to the value being applied | 2b: one PSS (the app's), root kept; with S20 the children are notified inside the app's set instead of after the callback, same count | (R) |
| S14 app sets the root being walked to the other value | mixed subtree in both; 2b emits no system PSS afterwards | (R); existing hazard |
| S15 app sets the root from its own PSS callback | nested PSS dropped in both | (R) |

The stale outer PSS exists in exactly the same place in the baseline: `Object::SetProperty` keeps its own
`propertyValue` across the walk (`[C] object-impl.cpp:399-515`) as `ApplyDefaultLayoutDirection` keeps `direction`
(`actor-impl.cpp:2099-2104`), and both loops re-read the stored value for the next root
(`base:[A] adaptor-impl.cpp:1642`, `[C] core-impl.cpp:398`). Scenes added by a callback are not in the copy and start
with the stored value; discarded scenes stay alive in the copy (`core-impl.h:306`, `core-impl.cpp:392`) and are still
visited (T5). The baseline iterated `mWindows` while a callback could change it. Nested emission is bounded by the
guard (`dali/public-api/signals/base-signal.cpp:72-92`, `:406-413`). The model checks traces only; it is not the library.

### 3.4 Cost (checklist 4)

An unchanged call: one copy of `std::vector<ScenePtr>`, and per root layer the bit test, one comparison, an in-place
`Property::Value`, an empty virtual call and `Empty()` (`[C] core-impl.cpp:392-399`, `actor-impl.cpp:2083-2105`). The
walk is entered only when the root layer's direction differs (`:2088-2091`). The skipped walk has no effect in a
consistent tree: an inheriting child holds its parent's direction after `Add` (`actor-parent-impl.cpp:136`), after
`INHERIT` with a parent (`actor-impl.cpp:2069-2072`) and after every walk (`actor-parent-impl.cpp:719-725`).

### 3.5 UTCs (checklist 5)

`grep -c "^int Utc"` = 16; the retriever lists the 16 cases with the file's startup / cleanup; the names are unique in
`automated-tests/src`; the file is in `automated-tests/src/dali/CMakeLists.txt:33`; `git clang-format --diff`: no
change. Functor shape `(Handle&, Property::Index, Property::Value)` as `utc-Dali-Actor.cpp:81`;
`DALI_TEST_EQUALS(size_t, 2u)` has an overload (`dali-test-suite-utils.h:246`); no assertion is made inside a callback
(a failing `DALI_TEST_*` throws). All lines below are `automated-tests/src/dali/utc-Dali-DefaultLayoutDirection.cpp`.

| Case | 2b, by trace | Phase 2 code |
|---|---|---|
| `...P` | pass | fails at `:145` (GL `INHERIT`) |
| `...ExplicitRootLayerP` | pass; `:203` pins e6 | fails at `:199` |
| `...LegacyPropertiesP` | pass; `:249-250` pins the removed early return | fails at `:245` |
| `...RootLayerLanguageP` | pass | fails at `:281` |
| `...SignalP` | pass | passes (unchanged behaviour) |
| `...PropertySetSignalP` | pass: 1 / 2 / 3 records, INTEGER, `directionCount` 2 and 4, nothing on the app-set root or the child | fails at `:377` |
| `...InheritN` | pass | passes (unchanged behaviour) |
| `...NewSceneP` | pass | fails at `:453` |
| `...BeforeSceneP` | pass | fails at `:493` |
| `...CallbackP` | pass; the discarded scene is visited as in phase 2 | fails at `:543` |
| `...SetInCallbackP` | pass (model S13); without the re-test after the walk `:577` would see 2 records | passes (phase 2 emits no system PSS) |
| `...NestedCallP` | pass (model S10); one "Cannot call Emit() from inside Emit()" error line is printed | fails at `:624` |
| `UtcDaliActorGetLayoutDirectionRootLayerP` | pass; `:677` pins `mIsRoot` (not `mIsLayer`) | fails at `:651` |
| `UtcDaliActorSetLayoutDirectionInheritRootLayerP` | pass; pins e4 and e7 | fails at `:706` |
| `...InheritWithoutParentP` | pass | passes (unchanged behaviour) |
| `...InheritRootLayerAfterCoreDestroyedP` | pass; the path touches no Core object | fails at `:792` |

Internal test: `utc-Dali-Internal-ActorLanguageTable.cpp:243-266` asserts stored values only; unaffected.
Existing core UTCs: the layout-direction cases of `utc-Dali-Actor.cpp` (`:11489-11578`, `:11580-11628`, `:11650-11678`,
`:17893-17911`, `:18031-18046`) and `utc-Dali-ActorLanguage.cpp:335-362` use `Actor::New()`; no case reads or writes
the set direction of a root layer (`grep -rn "LAYOUT_DIRECTION\|LayoutDirection" automated-tests/src`). dali-ui and
dali-toolkit: no UTC reads GL of a root, scene or window; product code reads `GetEffectiveLayoutDirection()` only
(`[U] dali-ui-foundation/internal/text/controller/text-controller-impl.cpp:749`, `integration-api/label-impl.cpp:4107`).
Added executable lines are all reached by a case (`actor-impl.cpp:2085` by `...ExplicitRootLayerP`, `:2090` by `...P`,
`:2099-2104` by `...PropertySetSignalP`, `core-impl.cpp:382-383` by `...InheritN`).

### 3.6 Documents (checklist 6)

- Public docs (`[C] actor.h:795-800`, `:2266-2267`, `:2276-2277`, `actor-enumerations.h:105`) and `core.h:317-332` match
  the code: follows until LTR/RTL is set; `INHERIT` keeps the direction and follows from the next set; the getter of a
  root layer; every call applies and notifies; an app-set root layer is not notified. No `@SINCE`, declaration or value
  changed. Internal docs (`actor-impl.h:2269-2321`, `:2687`, `actor-language-table.h:42-43`, `core-impl.cpp:386-398`)
  match as well. No phase-2 wording is left in dali-core (`grep -rn -i "inherits the default\|uses the default layout"`).
- Design patch: `patch -p1 --dry-run` in `/home/jae/ai` succeeds; 9 hunks, 16 lines replaced; the document is
  unchanged afterwards. The new sentences match the code (T2 for two wordings; N1 for the missing sentence).
- PR texts: Korean; core Summary 7 / Changes 8 / Examples 10 lines, adaptor Summary 6 / Changes 4; both end with the
  attribution line. Accurate except N3 and T4.
- Commit drafts: 7 (+ `Change-Id` from the hook), 8 and 8 lines; longest lines 76, 77, 77; ASCII; English; accurate.
  The `Change-Id`s equal those of `7b5d8c184` and `56364e3be`; dali-adaptor has no `commit-msg` hook.

### 3.7 Conventions (checklist 7)

English code and comments; `git clang-format --diff` and `git diff --check` clean; no tab and no non-ASCII byte in
the added lines; no friend, no virtual; the 9 files are those of plan 1.2; nothing staged; `build/scripts/dali_env`
and all other branches untouched (section 1).

## 4. Candidate findings refuted

1. e6 changes non-root actors: the expression equals the baseline getter (`base:[C] actor-impl.h:2279`).
2. The PSS payload type differs from the old adaptor's: both are built from `LayoutDirection::Type`, INTEGER.
3. The PSS order differs: walk, `OnPropertySet`, PSS in both.
4. The emulation misses a side effect of `Object::SetProperty`: there is none for a default property of a `Layer`
   (`object-impl.cpp:399-515`, `layer-impl.cpp:364-369`).
5. The root layer can die during the walk without the handle that `SetProperty` holds: the scene copy holds the
   scene, the scene its root layer (`scene-impl.cpp:93-99`).
6. The skipped walk on an unchanged value drops something the baseline did: 3.4.
7. `mWindows` and `mScenes` differ in membership or order: 3.1.
8. `AddWindow` loses a relayout request: the root layer has one from `scene-impl.cpp:138`; a recorded actor is not
   recorded twice (`relayout-controller-impl.cpp:395-404`).
9. A root `Layer` overrides `OnPropertySet`: no.
10. An existing core UTC depends on a root layer returning `INHERIT`: no (3.5).
11. A dali-ui / dali-toolkit / dali-extension library writes a root layer's direction and would pin it:
    `grep -rn "SetLayoutDirection(\|LAYOUT_DIRECTION\b"` finds only views and controls.
12. `...CallbackP` leaves a relayout request on a destroyed root layer: erased in `~Layer` (`layer-impl.cpp:148-158`).
13. `...SetInCallbackP` would pass without the re-test: no (two records).
14. `...NestedCallP` would pass with the argument captured before the loop: no (second root would end RTL).
15. The first early return hides a baseline notification: it is (R); without it nothing changes anyway (the walk
    stops at a non-inheriting owner and the second test is false).
16. Endless recursion through nested calls: bounded by the emit guard.
17. The design patch does not apply / the drafts exceed the limits: checked.
18. The 2b core with the old adaptor diverges from the baseline: the old `SetProperty` write still clears the bit (e6
    compares `INHERIT` with the value); only GL of a never-written root layer differs.

## 5. Not verified

- Runtime: no build, no UTC run (user's decision).
- NUI (TizenFX): not on this machine.
- Rendering of the two changed Mermaid blocks and Doxygen output of the changed comments.
- The scratch model reproduces the code paths cited in its header; it is evidence for traces, not for the library.
