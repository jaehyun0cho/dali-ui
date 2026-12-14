# Phase 2c review: keep the layout direction an application set on a root layer (Reviewer)

Stage: REVIEWER, read-only. Inputs: `phase2c-plan.md` (sha256 `d8f9d2f9...e1c22a`), `phase2c-impl.md`, the UNCOMMITTED
working trees of dali-core and dali-adaptor (both on `KeepRootLayoutDirectionSetByApp`), the design-document patch,
the two PR texts and the commit message drafts.

Nothing in any repository or document was edited, staged, committed or switched; no library and no UTC was built or
run; no agent was spawned. The only file written and kept is this one. Scratch files (two `-fsyntax-only` scripts
with their logs, a patched COPY of the design document, and a model of the walk / setters / emit guard / table /
getter: `model.py`, `model.out`, `model-cases.out`) are in
`/tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad/p2c-review/`.

Citations: `[C]` = `/home/jae/dali/dali-core` working tree, `[A]` = `/home/jae/dali/dali-adaptor` working tree,
`[U]` = `/home/jae/dali/dali-ui`, `base:` = read with `git show` from the baseline (core `e920b0755`, adaptor
`1275457bf`), `utc:` = `[C] automated-tests/src/dali/utc-Dali-SystemLayoutDirection.cpp`, `iutc:` =
`[C] automated-tests/src/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp`. b = `mInheritLayoutDirection`,
d = `mLayoutDirection`, S = `b ? INHERIT : d`, GL = `GetLayoutDirection()` / the `LAYOUT_DIRECTION` getter,
LDCS = `LayoutDirectionChangedSignal`, PSS = `PropertySetSignal`, RR = `RelayoutRequest()`.

## Verdict: PASS

No BLOCKING finding. 2 NON-BLOCKING findings, both in the new UTCs only (three cases read freed memory through a
hazard that already exists in core; one promised ordering is not pinned by any case). 5 NITs, 4 notes for the
proposal. 17 candidate findings were refuted (section 4).

The product code of both repositories satisfies R1-R4 as far as reading, the single-TU compiles and a differential
model can show. I recommend fixing NB-1 and NB-2 before the commit (test-only, about 25 lines); neither changes the
product code or the plan.

Not verified, and not verifiable in this job: runtime behaviour (no build, no UTC run), linking and the exported
symbol, the Mermaid rendering, and which property index the current NUI binding uses (note P-3).

## 1. Reviewed state

| Item | Value | Check made in this review |
|---|---|---|
| dali-core working tree | 13 files ` M` (+335 / -5), 1 file `??` (901 lines), nothing staged, `HEAD` = `e920b0755` | `git status --short`, `git diff --stat`, `git diff --cached --name-only` (0 lines) |
| dali-adaptor working tree | 1 file ` M` (+3 / -3), nothing staged, `HEAD` = `1275457bf` | same commands |
| Same content as the Implementer reported | `sha256(git diff)`: core `3f0e7c7b...b7ffa0`, adaptor `23c4a8b9...86b8f8` | computed at the end of this review; equal to `phase2c-impl.md` 2.1 and 2.2, so my checks changed nothing |
| Code equals the plan | yes | I read the whole product diff against plan c1-c23, a1, a2; the new UTC file equals block `utc-new-file` (sha256 `a2567996...ba36184`), the internal UTC equals `HEAD` + empty line + block `utc-internal-append`, the patch / PR texts / commit drafts equal their plan blocks (Python comparison) |
| Other branches, stash | core `AddDefaultLayoutDirection` / `AddDefaultLayoutDirection2` = `7b5d8c184`, `stash@{0}` = `d242af8a`; adaptor `UseDefaultLayoutDirection*` = `56364e3be`, `AddTranslationApi` = `854cc4504` | `git for-each-ref`, `git stash list` (current values; they equal plan 1.1 and the stash id recorded in `phase2c-impl.md` 3.6) |
| `build/scripts/dali_env` | identical to `HEAD` (sha256 `fe583b05...`), mtime 2026-12-10, not in `git status` | `sha256sum` of the file and of `git show HEAD:...` |
| dali-ui | clean, `upstream_devel` `49d7b0a4` | `git status --short` (0 lines) |
| Design document | not applied, sha256 `d8ce62e9...85c666` before and after my dry run, no `.orig` / `.rej` | `sha256sum`, `patch -p1 --dry-run` (exit 0) |

## 2. Findings

### NON-BLOCKING

**NB-1 Three new cases make Core read a destroyed `Scene` (an existing hazard of core, newly exercised).**

- Evidence, product (all unchanged by 2c). A root layer whose direction changes requests a relayout
  (`[C] dali/internal/event/actors/actor-parent-impl.cpp:712-717`, `actor-sizer.cpp:623-636`); an actor without a
  parent is recorded as a dirty sub-tree root (`dali/internal/event/size-negotiation/relayout-controller-impl.cpp:184-198`).
  At the next `Core::ProcessEvents()` (`dali/internal/common/core-impl.cpp:437`, `:487`) `RelayoutController::Relayout()`
  evaluates `dirtyActorImpl.GetScene().GetSize()` for every dirty actor that is on the scene and has no parent
  (`relayout-controller-impl.cpp:453-456`). `Actor::GetScene()` returns `*mScene` unchecked
  (`dali/internal/event/actors/actor-impl.h:2263-2266`); a root layer is always "on scene" (`layer-impl.cpp:115`) and
  `~Scene` releases the root layer without clearing its `mScene` (`dali/internal/event/common/scene-impl.cpp:93-99`).
  The controller is enabled in `TestApplication` (`core-impl.cpp:350-352`).
- Evidence, tests. Each of these cases changes the direction of a root layer, destroys its scene while a handle keeps
  the root layer, and then processes events without having flushed the relayout request:
  - `UtcDaliSceneApplySystemLayoutDirectionSceneDestroyedP`: `utc:829` (LTR -> RTL), `utc:834-837`;
  - `UtcDaliSceneApplySystemLayoutDirectionSceneChangeInCallbackP`: `utc:774` (second root layer LTR -> RTL),
    `utc:767-768` (discard in the callback), `utc:784-785`;
  - `UtcDaliInternalActorLanguageTableRootLayoutDirectionP`: `iutc:309` (LTR -> RTL), `iutc:314-317`.
- Refutation tried. (a) "The existing scene cases do the same": no. `UtcDaliSceneDiscard` and
  `UtcDaliSceneRootLayerAndSceneAlignment` flush with `SendNotification()` / `Render(0)` before they discard and change
  nothing in between (`[C] automated-tests/src/dali/utc-Dali-Scene.cpp:888-889`, `:968-969`), and unparenting in
  `~Scene` requests no relayout on the root layer (`actor-impl.cpp:2226-2247`). (b) "The request is dropped": no, the
  entry is erased only by `Relayout()` or when the actor is destroyed (`relayout-controller-impl.cpp:423-426`, `:459`).
- Effect. Undefined behaviour (read of freed memory). On a normal build it reads stale bytes of the freed `Scene`
  and the value only becomes the allocated size of the orphaned root layer, so the assertions are not affected and I
  expect the cases to pass; under ASan or valgrind they are reported. The same sequence written with the baseline
  `SetProperty` would behave identically, so this is not a regression of 2c.
- Suggested fix (tests only): let Core process the relayout while the scene is still alive.
  - after `utc:831` (before the scene is discarded): add `ProcessNewScenes(application);`
  - before `utc:784` (`secondScene.Reset()`; the scene is discarded but still alive there): add
    `application.SendNotification();`
  - before `iutc:314` (`secondScene.RemoveSceneObject()`): add `application.SendNotification();` and
    `application.Render(0);`

**NB-2 No case pins "app-set is recorded before the direction is set" (plan row G4).**

- Evidence. The handler records before `SetLayoutDirectionIfChanged()` and says why
  (`[C] dali/internal/event/actors/actor-property-handler.cpp:610-621`); the plan lists the case as row G4
  (`phase2c-plan.md:306`) but its test table has no case for it (`phase2c-plan.md:1304-1324`). In the new file the
  only callbacks that call the API run inside a SYSTEM write (`utc:705-715`, `utc:756-771`); no callback that runs
  inside an APPLICATION write calls it, and `utc:658-660` is the reverse, an application write inside a system
  write (G1).
- Refutation tried. Would an existing case fail if the two statements were swapped? No: in `...SameValueP` and
  `...SetInCallbackP` the application's value equals S, so `SetLayoutDirection()` does not run and no callback sees
  the order. The model confirms that a dedicated case discriminates: real order gives RTL / RTL, the swapped order
  gives LTR / LTR (`model.out`, "G4 proposed case").
- Suggested case (same style as `utc:643-676`):

  ```cpp
  int UtcDaliSceneApplySystemLayoutDirectionCallInSetCallbackP(void)
  {
    TestApplication application;
    tet_infoline("Testing the system layout direction applied from a callback while the application sets the root layer");

    Dali::Integration::Scene scene     = application.GetScene();
    Layer                    rootLayer = scene.GetRootLayer();
    Actor                    child     = Actor::New();
    rootLayer.Add(child);
    scene.ApplySystemLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);

    // The platform applies the system layout direction while the direction the application sets is propagated
    auto callback = [&](Actor, LayoutDirection::Type)
    { scene.ApplySystemLayoutDirection(LayoutDirection::LEFT_TO_RIGHT); };
    child.LayoutDirectionChangedSignal().Connect(&application, callback);

    rootLayer.SetLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);

    // The root layer is already recorded as set by the application: the call is skipped
    CheckRootLayer(rootLayer, LayoutDirection::RIGHT_TO_LEFT, LayoutDirection::RIGHT_TO_LEFT, false, TEST_LOCATION);
    DALI_TEST_EQUALS(child.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);

    END_TEST;
  }
  ```

  It would make 20 cases; the PR text ("19개") and `phase2c-impl.md` would follow.

### NIT

- **N-1 Public doc, "never".** `[C] dali/public-api/actors/actor.h:798-800` ("returns the direction the root layer
  uses, never LayoutDirection::INHERIT") and `:2277-2278` do not hold in the one corner the plan already names
  (`phase2c-plan.md:1214-1218`): a root layer the application has set and on which the deprecated
  `INHERIT_LAYOUT_DIRECTION_LEGACY` turned inheritance on returns `INHERIT` (`utc:486-492`). With the public API alone
  the sentences are true (b can only be set again by the application's `INHERIT`, which clears app-set). Suggested, if
  the core owner wants it exact: "... returns the direction the root layer uses instead of LayoutDirection::INHERIT."
  The integration doc is exact (`dali/integration-api/scene.h:292-294`). To decide with Q4.
- **N-2 PR text (core).** `/home/jae/ai/pr-keep-root-layout-direction-core.md:6` says the signal counts and order are
  unchanged, and line 2 says the root layer "is not changed"; neither says that an app-set root layer is also NOT
  notified by a system write (no LDCS, no PSS, where the baseline emitted PSS on every write: plan rows B2, B7).
  Suggested: add "알림도 오지 않습니다" to line 2 and start line 6 with "앱이 지정하지 않은 root layer와".
- **N-3 Commit draft (core).** "A root layer it has set returns its direction, not INHERIT"
  (`phase2c-commit-msgs.md`, block `commit-core`, line 5): "it" follows "the application" and reads as the
  application. Suggested replacement of that line, 79 columns, line count unchanged:
  `set to LTR or RTL. A root layer this call has set returns LTR/RTL, not INHERIT.`
- **N-4 Precondition without an assert.** `Actor::ApplySystemLayoutDirection()` documents `@pre The actor is a root
  layer` (`[C] dali/internal/event/actors/actor-impl.h:2305-2317`) but does not assert it; on another actor it would
  create a table entry that `~Actor` never erases (`actor-impl.cpp:1670`). Unreachable today: the only caller passes
  `mRootLayer` (`dali/internal/event/common/scene-impl.cpp:270-274`). Optional: `DALI_ASSERT_DEBUG(mIsRoot)`.
- **N-5 Design-document patch, 5.2 diagram.** The message
  `Adaptor->>Table: [변경] 윈도우마다 Integration::Scene::ApplySystemLayoutDirection(...)`
  (`phase2c-design-doc.diff:142`) is drawn to the `ActorLanguageTable` participant, which is not the callee (the
  diagram has no Scene or Actor participant; the replaced line pointed to the same participant). The text of 5.4 and
  rule 9 is exact. Optional.

### Notes for the proposal (no change requested)

- **P-1 Pre-existing core hazard behind NB-1.** A root layer that outlives its `Scene` keeps a dangling `mScene`,
  and `RelayoutController::Relayout()` dereferences it if that root layer has a pending relayout request. It exists
  at the baseline and is outside R1-R4; worth its own fix (for example clearing the request or `mScene` in `~Scene`).
- **P-2 Consequences the user should hear with the proposal** (all from the plan, confirmed by reading): writing
  back a direction read from the root layer pins it (C-1); `INHERIT` takes effect only at the next system write
  (C-2); core and adaptor must land together (C-3); `SetApplicationLocale()` goes through the same `UpdateLocale()`
  (`[A] dali/internal/adaptor/common/adaptor-impl.cpp:1568-1577`), so an app-set root layer also ignores it; after
  `INHERIT_LAYOUT_DIRECTION_LEGACY = true` a root layer that follows the system returns d from the NEW property
  (plan row D2, `utc:551-552`) while both legacy getters are unchanged.
- **P-3 NUI binding not verifiable here.** `phase2c-plan.md:347` says NUI is not on this machine.
  `/home/jae/dali/dali-csharp-binder` is, but its checkout (`e1ac30f7`, 2026-06-30) is older than the core commit
  that introduced the legacy properties (`98defaad8`, 2026-07-24) and still names
  `Dali::Actor::Property::INHERIT_LAYOUT_DIRECTION` (`dali-csharp-binder/dali-core/actor-wrap.cpp:652-659`), so it
  cannot show which index the current binding writes. "NUI behaviour stays" holds if NUI writes the two legacy
  indices, which is what `[C] dali/devel-api/actors/actor-devel.h:186-200` states. Verify needed by the user.
- **P-4 Re-entrant set of ANOTHER direction (row G1).** If a `LayoutDirectionChangedSignal` callback of a system
  write sets the root layer to the other direction, the outer walk still gives the remaining children the system
  direction (`actor-parent-impl.cpp:712-724`), so the root layer and its children disagree. This is the baseline walk
  and the model shows the same result for baseline and 2c (`model.out`, "O-1"); an application that uses 2c sets the
  root layer once, outside the callback, and never gets there.

## 3. What I verified

### 3.1 Parity, R4 (check 1)

- Where the new state is read. `grep` over `[C] dali/`: the table state is read in two places only, the skip test of
  the system write (`dali/internal/event/actors/actor-impl.cpp:2087`) and the getter helper (`actor-impl.cpp:2108-2112`,
  called from `actor-impl.h:2282` only). Every difference from the baseline therefore has to be a skipped system
  write (R1) or a getter result (R3); R2 is the clearing of the record.
- Conversion. `GetLayoutDirectionValue()` (`actor-property-handler.cpp:197-218`) against `base:
  dali/devel-api/scripting/scripting.h:106-142`: same type test (INTEGER, else STRING, else nothing), same
  `Get(int)`, same single `EnumStringToInteger()` call with the same table (`actor-property-handler.cpp:99-103`), so
  one `"Unknown enumeration string"` log as before (`dali/devel-api/scripting/scripting.cpp:81-84`), same
  `static_cast`. An out-of-range INTEGER reaches `SetLayoutDirection()` with the same value as before and marks the
  root layer (it is not `INHERIT`). The dropped `table &&` test guards a constant non-null array.
- Comparison. Baseline: `SetLayoutDirection(v)` iff converted and `GetLayoutDirection() != v`, with the getter
  `b ? INHERIT : d` (`base: actor-property-handler.cpp:563-571`, `base: actor-impl.h:2277-2280`). New: iff converted
  and `v != (b ? INHERIT : d)` (`actor-property-handler.cpp:221-229`, `:605-624`). Identical predicate for every
  actor; an actor that is not a root layer never reaches the table (`:610`).
- System write. `Actor::ApplySystemLayoutDirection()` (`actor-impl.cpp:2082-2106`) against `base:
  dali/internal/event/common/object-impl.cpp:399-514`: handle, the shared comparison and `SetLayoutDirection()`,
  `OnPropertySet()`, `PropertySetSignal` if not empty, with an INTEGER `Property::Value`
  (`dali/public-api/object/property-value.h:211-215`), which is what the adaptor's
  `SetProperty(..., mRootLayoutDirection)` built (`base [A]: adaptor-impl.cpp:706`, `:1642`). The virtual call it
  skips ends in the same handler for a root layer (`layer-impl.cpp:112`, `:359-364`, `actor-impl.cpp:1943-1946`).
- Legacy properties. Both setter cases and both getters are untouched (`actor-property-handler.cpp:626-643`,
  `:1566-1577`; not in `git diff`). They neither mark nor unmark; on a marked root layer they still write b and d.
- Getter. Not a root layer: `mIsRoot` is false, baseline expression. Root layer never written by the platform, of a
  Core-only program, before `Start`, or of a window with an empty locale while another window got `AddWindow`'s
  write: no entry or `systemApplied` false, baseline expression (`actor-language-table.cpp:185-189`).
- Model. 40 000 random sequences of 10 operations (application sets with INTEGER / STRING / invalid values, both
  legacy properties, system writes on two root layers, half of them with nested operations in LDCS / PSS callbacks)
  run on a transcription of the baseline and of 2c: emissions (LDCS, PSS, RR, error logs, dropped nested emissions)
  and (b, d) of every actor are equal until the first system write that 2c skips; every getter difference before
  that is the R3 case; a system write on an app-set root layer changes nothing in 3 223 states (`model.out`). The
  model is my transcription and proves no more than the reading does.

### 3.2 R1-R3 (check 2)

- R1: early return before the handle, the write and both notifications (`actor-impl.cpp:2085-2090`). Recorded for
  the public setter too, which goes through `SetProperty` (`dali/public-api/actors/actor.cpp:700-703`), for INTEGER
  and STRING, also when the value equals S, and before any callback (`actor-property-handler.cpp:610-621`).
- R2: `INHERIT` clears the record independent of the comparison (`:618`); on a root layer it only sets b
  (`actor-impl.cpp:2064-2075`: no parent, no walk), so nothing changes until the next system write, which finds
  S = `INHERIT` and writes.
- R3: `systemApplied && !setByApplication` (`actor-language-table.cpp:185-189`), set for the called root layer only
  and after the app-set test, so a skipped call does not count (`actor-impl.cpp:2087-2091`).
- Re-entrancy. No table reference or iterator is held across a callback (each table function is one lookup,
  `actor-language-table.cpp:169-189`; the `table` pointers are used before the first callback). The root layer is
  kept by the local handle (`actor-impl.cpp:2096`), the scene by the caller's handle. Nested system writes and nested
  application sets run the baseline statements; a nested emission on a signal that is emitting is dropped as before
  (`dali/public-api/signals/base-signal.cpp:79-92`, `:406-413`). I replayed `...SetInCallbackP` and `...NestedCallP`
  on the model (`model-cases.out`).
- Lifetime. `~Actor` erases the entry of a root layer inside `IsCoreRunning()` (`actor-impl.cpp:1664-1675`,
  `actor-language-table.cpp:191-194`); that test and `ActorLanguageTable::Get()` read the same thread-local pointer
  (`dali/internal/event/common/event-thread-services.cpp:32-35`, `thread-local-storage.cpp:103-117`,
  `actor-language-table.cpp:52-56`). `~Core` clears it first, releases the scenes, and resets the table last
  (`dali/internal/common/core-impl.cpp:234-239`, `:250`, `:270`). A root layer that outlives its scene keeps its entry
  (keyed by the root layer, not by the scene); a new scene has a new root layer.
- Cost. Not a root layer: stops at `mIsRoot`. Root layer with b clear: stops at b. Only a root layer with b set pays
  one out-of-line call, one thread-local read and one hash lookup (`actor-impl.h:2282`, `actor-impl.cpp:2108-2112`).
  Without a Core on the thread the helper returns false, which is the baseline getter.

### 3.3 Adaptor (check 3)

- `git diff`: two calls and one comment, +3 / -3, nothing else (`[A] dali/internal/adaptor/common/adaptor-impl.cpp:706`,
  `:1639-1643`). Call sites and order are the baseline ones: `SetupSystemInformation` only with a non-empty locale
  (`:434-438`), `UpdateLocale` before `LocaleChangedSignal` and `SetDefaultLanguage` (`:1587-1592`), `AddWindow`
  between `SetAdaptor` and the registration (`:703-712`).
- `GetScene()` validity: a window is pushed to `mWindows` after `SetAdaptor()`, which creates the scene
  (`:703`, `[A] dali/integration-api/adaptor-framework/scene-holder-impl.cpp:324`); the default window gets it in
  `Initialize` (`adaptor-impl.cpp:228`) before any caller of the loop can run; nothing resets `mScene`
  (`grep "mScene.Reset\|mScene ="`: in `scene-holder-impl.cpp` only `:324`). An empty handle would assert as before
  (`[C] dali/internal/event/common/scene-impl.h:578-583` against `object-impl.h:692-699`).
- No other code of the adaptor reads or writes an actor's layout direction (`grep` over `[A] dali/`), and no adaptor
  UTC reaches the two statements (`grep` over `[A] automated-tests/src`).

### 3.4 UTCs (check 4)

- I traced all 19 cases and the internal case statement by statement against the code: every expected value
  follows (with the caveat of NB-1 for three of them). They cannot run on the baseline (the API does not exist);
  against a naive implementation each rule is discriminated by at least one case: no skip (`...SetByApplicationP`),
  record only on change (`...SameValueP`), clear only on change or Q1 missing (`...GetterSetByApplicationP`), Core-wide
  state (`...GetterOtherSceneP`), skipped call counted (`...GetterSkippedCallP`), legacy marks (`...LegacyPropertiesP`),
  notification parity (`...AsSetPropertyP`). Not discriminated: the recording order (NB-2).
- Registration: `[C] automated-tests/src/dali/CMakeLists.txt:111`; `scripts/retriever.sh src/dali` lists the 19 cases
  with `utc_dali_system_layout_direction_startup/cleanup` and no duplicate name; `retriever.sh src/dali-internal`
  lists the appended case.
- Harness: `TestApplication` is a `ConnectionTracker` and runs no platform code
  (`dali-test-suite-utils/test-application.h:36`, `test-application.cpp:48-97`); extra scenes and the surface deleted
  at the end follow `utc-Dali-Scene.cpp:871-921`, `:948-1018`.
- Existing UTCs: every layout direction line outside the new file is on plain actors (`grep` over
  `automated-tests/src`: `utc-Dali-Actor.cpp`, `utc-Dali-ActorLanguage.cpp`, `utc-Dali-Animation.cpp:14569`,
  `utc-Dali-CameraActor.cpp:1442-1444`); none calls the new API, so none changes.
- `-fsyntax-only`, run by me with the recipes of plan 10.1-10.3: 9 core TUs, the 2 UTC files and
  `adaptor-impl.cpp` against the edited core headers: 12 x `OK`, no compiler output.

### 3.5 Docs and texts (check 5)

- Public (`actor.h:795-800`, `:2266-2267`, `:2277-2278`), integration (`scene.h:280-299`) and internal docs describe
  the code as it is; only N-1 is not exact. No `@SINCE` and the "Multi-threading note" line follow the latest
  integration API (`[C] dali/integration-api/core.h:302-312`).
- Design-document patch: dry run passes; applied to a scratch copy it gives 346 lines, 5 Mermaid blocks, no
  "default layout direction" / `SetDefaultLayoutDirection` / `InheritDefaultLayoutDirection`, no date, label or
  history word; Korean; the statements of sections 1, 2, 3, 4, 5.2, 5.4, 6 and 8 match the code (only N-5).
  The diagrams were not rendered (no `mmdc` here).
- PR texts: Korean, `### Summary` 5 / 4 lines, `### Changes` 7 / 3 lines, core has `### Examples`, both end with
  the attribution line; accurate except N-2.
- Commit drafts: core 7 lines (the hook adds `Change-Id` = 8), adaptor 8 lines, longest 78 / 75 columns, ASCII;
  `git log --all --grep=I117b5f1d...` prints nothing in both repositories; dali-core has the `commit-msg` hook,
  dali-adaptor has none. Accurate except N-3.
- No wiki or doc of dali-ui, dali-core or dali-adaptor mirrors the changed sentences (`grep`).

### 3.6 Conventions (check 6)

- English code and comments, ASCII, no tab (`grep` on the added lines and on the new file).
- Format: `clang-format --style=file --dry-run -Werror` on each of the 12 modified C++ files, the new UTC file and
  `adaptor-impl.cpp` as WHOLE files: clean; `git diff --check`: 0 in both repositories. I did not run
  `git clang-format --diff` (it writes loose objects into `.git`); a clean whole file implies a clean diff.
- No `friend`, `virtual` or `override` in the added lines; ABI: one new non-virtual member of the exported
  `Integration::Scene` (`scene.h:299`), comments only in `actor.h`, no data member in `Actor`, `Layer` or `Scene`.
- Scope equals the plan (14 + 1 paths); nothing staged; other branches, the stash, `dali_env` and dali-ui untouched.

## 4. Candidates refuted

1. Dropped `table &&` test in the helper: the table is a constant array (`actor-property-handler.cpp:99-103`).
2. Out-of-range INTEGER differs: same cast, same argument to `SetLayoutDirection()`; only the mark is new (row C7).
3. Comparison with S instead of the getter changes a result: it is the baseline getter expression, literally.
4. The system path skips a virtual override: a root layer is exactly `Internal::Layer`, whose override forwards.
5. PSS payload type differs: enum constructor, INTEGER, on both paths.
6. `~Actor` of a root layer reaches a destroyed table: it is inside `IsCoreRunning()`, and `~Core` clears that first.
7. Stale entry after an address is reused: erased in `~Actor` while Core runs; without Core the table is gone too.
8. A callback invalidates table state in use: nothing is held across a callback.
9. Every `GetLayoutDirection()` call pays a lookup: only a root layer with b set.
10. Empty scene handle in the adaptor loop: every window in `mWindows` has a scene; an empty one asserts as before.
11. dali-ui, dali-toolkit or dali-extension framework code writes a root layer through `LAYOUT_DIRECTION` (which
    would pin every application): none found (`grep`; the only writes are on views and controls, e.g.
    `[U] dali-ui-foundation/integration-api/scroll-view-impl.cpp:156`,
    `dali-toolkit/internal/controls/flex-container/flex-container-impl.cpp:194`).
12. An existing core UTC writes a root layer's direction: none.
13. Doc conventions (`@SINCE`, threading note): as `Core::SetDefaultLanguage`.
14. `...SceneChangeInCallbackP` trips the re-entrancy asserts of `RequestRelayout()`
    (`relayout-controller-impl.cpp:165-166`): the callback runs from the signal emission, before that actor's
    `RelayoutRequest()` (`actor-parent-impl.cpp:715-716`), so no request is in progress.
15. Deleting the surface of a scene that is still alive: done by `UtcDaliSceneRootLayerAndSceneAlignment`.
16. The nested emission of `...NestedCallP` crashes: it is dropped with an error log.
17. `ApplySystemLayoutDirection(INHERIT)` misbehaves: it sets b as `SetProperty` did; the adaptor passes LTR or RTL
    only (`[A] dali/internal/system/common/locale-utils.h:33-39`, `adaptor-impl.cpp:1638`).
