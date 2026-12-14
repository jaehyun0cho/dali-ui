# Phase 2 review: default layout direction for root layers (Reviewer)

Stage: REVIEWER, read-only. Inputs: `phase2-plan.md` (sha256 `b3615dd3...4032a27`), `phase2-impl.md`, the UNCOMMITTED
working trees of dali-core (`AddDefaultLayoutDirection`, HEAD `e920b0755` = `origin/devel/master`) and dali-adaptor
(`UseDefaultLayoutDirection`, HEAD `1275457bf` = `AddActorLanguage`), the design document with its Confluence copies and
diagrams, the two PR texts and the commit message drafts.

Nothing in any repository or document was edited, staged, committed or switched; no library and no UTC was built or
run; no agent was spawned. The only file written is this one. Scratch files (plan block extraction, a regenerated copy
of the Confluence files, a scratch Doxygen run, a 60-line model of the inherit walk) are in
`/tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad/phase2-review/`.

Citations: `[C]` = `/home/jae/dali/dali-core`, `[A]` = `/home/jae/dali/dali-adaptor`, `[U]` = `/home/jae/dali/dali-ui`,
`[D]` = `/home/jae/ai/locale-subtree-design.md`. Line numbers are those of the working trees AFTER the edits, unless
"base" is written.

## Verdict: PASS

No BLOCKING finding. 2 NON-BLOCKING findings (one missing design-document line, one test gap), 4 NITs, 6 notes for
the proposal. 19 candidate findings were refuted (section 5).

Not verified, and not verifiable in this job: runtime behaviour. The 13 new test cases were traced against the code,
not executed (section 3.4).

## 1. Reviewed state

| Item | Value | Check |
|---|---|---|
| dali-core working tree | 12 modified files, +155 / -7; 1 untracked file (550 lines) | `git diff --stat`; `git diff \| sha256sum` = `5326410d...e01e0ced`, new file `5d46b5b3...8f371a16` (equal to `phase2-impl.md` 5.5, so nothing changed after the Implementer) |
| dali-adaptor working tree | 2 modified files, +6 / -14 | `git diff \| sha256sum` = `b155b8d0...df040bf` |
| Code equals the plan | yes | the `core-patch` and `adaptor-patch` blocks extracted from the plan apply in reverse on the working trees (`git apply --check -R`), the file sets are equal, and the new UTC file is byte-identical (`cmp`) to the `core-newfile-utc` block |
| Staged / stashed | nothing | `git diff --cached --stat` empty in both repositories, `git stash list` empty |
| `build/scripts/dali_env` | untouched | `git diff --quiet HEAD -- build/scripts/dali_env` = 0 |
| dali-ui | clean, `49d7b0a4` | `git status --short` empty |
| Other branches | untouched | core `devel/master` / `AddActorLanguage` = `c49948d74`; adaptor `AddActorLanguage` = `1275457bf`, `AddTranslationApi` = `854cc4504` |

## 2. Findings

### 2.1 BLOCKING

None.

### 2.2 NON-BLOCKING

**N1 (document). The accepted cost for `Text::LayoutDirectionMode::LOCALE` is recorded nowhere outside the plan.**

- Evidence. `LOCALE` text reads the EFFECTIVE direction of the window's root layer
  (`[U] dali-ui-foundation/internal/text/controller/text-controller-impl.cpp:744-750`) while its public doc says
  "based on the system locale" (`[U] dali-ui-foundation/public-api/text/text-enumerations.h:102-106`). With this change a
  direction that the application sets on a root layer is no longer replaced at the next language change, so `LOCALE`
  text follows it for as long as it is set. The brief lists this as an accepted cost. Section 8 "동작이 바뀌는 것"
  of the design document lists the two other consequences (`[D]:319-321`) but not this one:
  `grep -n "LOCALE\|LayoutDirectionMode"` over `[D]` and both PR texts returns nothing.
- Refutation tried. `[D]:25` says that text is not changed (true), which does not tell a text reviewer that the
  behaviour of `LOCALE` text changes for an application that sets the root direction. Plan F5 / Q5 covers it, but the
  plan is not a document for reviewers.
- Suggested fix (user's decision; document only, no code). One bullet under `[D]` 8장 "동작이 바뀌는 것", for example:
  "`Text::LayoutDirectionMode::LOCALE`인 텍스트는 윈도우 root layer의 `GetEffectiveLayoutDirection()`을 읽으므로, 앱이
  root layer에 방향을 지정하면 그 값이 유지되는 동안 그 방향을 따릅니다. 텍스트는 바꾸지 않습니다." Then regenerate the
  two Confluence copies (no diagram changes).

**N2 (tests). No UTC makes a nested `SetDefaultLayoutDirection` call, so the decision to read the stored value per root
layer (plan D3) is not pinned.**

- Evidence. Replacing the per-root read (`[C] dali/internal/event/actors/actor-impl.cpp:2089-2096`, called from
  `dali/internal/common/core-impl.cpp:399`) by the argument captured before the loop passes all 13 new cases. The only
  callback of the new file (`[C] automated-tests/src/dali/utc-Dali-DefaultLayoutDirection.cpp:405-420`) creates and
  discards scenes and sets one root layer; it does not call the API.
- What a nested call does (traced; the plan's statements about it are accurate). Default `LTR`, outer call `RTL`,
  nested call `LTR` from the first root layer's callback: stored value `LTR`, root 1 `LTR`, root 2 `LTR`. With the
  captured argument root 2 would end `RTL`; that is what D3 prevents. The inheriting descendants of root 1 end `RTL`:
  the walk passes its own argument to the children after the emission
  (`[C] dali/internal/event/actors/actor-parent-impl.cpp:712-724`), and the nested emission on the same signal is dropped
  (`[C] dali/public-api/signals/base-signal.cpp:409-413`, log at `:90`). This is the "direction of an ancestor changed in
  the middle of the walk" case that plan R3 lists as not changed. A later `SetDefaultLayoutDirection(LTR)` returns
  early (`core-impl.cpp:385-388`), so these descendants stay `RTL` until the default next becomes `RTL`.
- Not a regression. The base adaptor loop ends in the identical state: it re-reads `mRootLayoutDirection` on every
  iteration (base `[A] adaptor-impl.cpp:1638-1643`), and the property setter acts only on a changed set value
  (`[C] actor-property-handler.cpp:563-571`). The scratch model `phase2-review/model/model.cpp` (the walk, the setter, the
  emit guard, the new Core function and the old adaptor loop) prints the same three lines for both; `model2.cpp` adds
  the captured-argument variant, where root 2 ends `RTL` while the stored value is `LTR`. The model checks the trace
  only; it is not the library.
- Suggested fix. No code change is required. Either add one UTC that makes the nested call from the first root
  layer's callback and asserts the two ROOT layers only (both end `LEFT_TO_RIGHT`, and both follow the next change),
  or accept the decision as untested. `[D]` makes no claim about nested calls and needs no edit.

### 2.3 NIT

- **T1 Commit drafts: body lines wider than 80 columns.** `phase2-commit-msgs.md:16` (82), `:18` (83), `:36` (82); the two
  previous commits stay within 80 (`git log -1 --format=%B c49948d74`: 79 / 80 / 59; `1275457bf`: 73 / 70). There is no
  column rule, and the 8-line limit has priority. Both fit with a small rewording that keeps 8 lines, for example
  core: "...sets the direction root layers" / "use while their layout direction is INHERIT. A new root layer starts
  with it, a" / "root layer set back to INHERIT takes it, and a set direction is kept." (77 / 79 / 69); adaptor first
  body line: "Set the application locale's direction with Core::SetDefaultLayoutDirection()" (77).
- **T2 Design document wording.** `[D]:95` still says "(integration-api, new member)" above two declarations. In the
  5.2 diagram the step "core가 INHERIT인 root layer ... 갱신" is drawn as a self-message of `ActorLanguageTable`
  (`[D]:250`), while the table only stores the value (`[C] actor-language-table.h:41-43`). The text says "core가" and the
  same lifeline already stands for core in the `SetDefaultLanguage` step, so it is acceptable as it is.
- **T3 Optional hardening: a scene discarded by a callback is still visited.** The loop runs over the copy
  (`[C] core-impl.cpp:394-400`), so the root layer of a scene discarded earlier in the same call still gets the walk, the
  signals and a relayout request. This is harmless when the root layer dies with its scene (the request is erased on
  `ObjectDestroyedSignal`: `[C] relayout-controller-impl.cpp:423-426`, `layer-impl.cpp:155-157`). If the application also
  keeps a handle to that root layer, the request stays and `Relayout()` reads `GetScene()` of the destroyed scene
  (`relayout-controller-impl.cpp:456`). That hazard exists today for any root layer that outlives its scene (an
  explicit `SetLayoutDirection()` on it does the same), and the base adaptor loop was worse (a window removed in a
  callback erases from the `mWindows` being iterated: base `[A] adaptor-impl.cpp:1639`, `:731`). Skipping a scene that
  is no longer in `mScenes` when it is visited would close it; not required.
- **T4 `Actor::InheritDefaultLayoutDirection()`.** The function is public and documents `@pre The actor is a root layer`
  (`[C] actor-impl.h:2304-2312`) without checking it; `DALI_ASSERT_DEBUG(mIsRoot)` would state it in code. The trailing
  comment "No Core on this thread" sits on the branch that runs when a Core exists (`actor-impl.cpp:2092`);
  `Actor::SetLanguage` puts the same comment on the early return (`:2100-2103`). Both optional.

### 2.4 Notes for the proposal (not findings)

- **P1 Runtime not verified.** The 13 new cases are traced only. Building and running them is the user's decision
  (plan Q6); the installed prefix is older than phase 1 (`phase2-impl.md` N1).
- **P2 NUI (TizenFX) not checkable here.** No NUI sources are on this machine (`tizenfx-stub` holds no C# code;
  `dali-csharp-binder` only wraps `LayoutDirectionChangedSignal`). For a root layer that the application did not set,
  `inheritLayoutDirectionLegacy` becomes true (it was false after the adaptor's write); `layoutDirectionLegacy` still
  returns the resolved direction (`[C] actor-property-handler.cpp:1514-1524`).
- **P3 Public doc sentences** (six places, `[C] actor.h:795-798`, `:2264-2265`, `:2274-2275`, `:2287`, `:3167-3168`,
  `actor-enumerations.h:105`) need the core owner's approval, as the plan says.
- **P4 Commit trailer.** The drafts carry `Co-Authored-By: Claude Opus 5.5`, which the brief calls intended. The
  attribution rule given to this session names `Claude Fable 5.2` unless the user says otherwise; I could not confirm
  from the material that the Opus line is the user's own choice. Confirm it when the proposal is approved.
- **P5 Merge order.** Core first, as the PR text says. Between the two merges (new core, old adaptor) a root layer set
  back to `INHERIT` takes core's default `LEFT_TO_RIGHT`, because the old adaptor never calls the API
  (`[C] actor-impl.cpp:2075-2079`, `actor-language-table.h:217`). No code in dali-ui, dali-toolkit or dali-demo sets a
  root layer back to `INHERIT`; still, merge the two changes close together.
- **P6 Confluence.** Three PNGs have to be uploaded again (`api-classes`, `internal-structure`, `app-locale-change`).

## 3. Verification

### 3.1 Core change (checklist 1)

| Point | Result | Evidence |
|---|---|---|
| Validation | Only `LEFT_TO_RIGHT` / `RIGHT_TO_LEFT` are stored; anything else logs and returns before the store | `[C] core-impl.cpp:380-384`. Without it the walk would write `INHERIT` into `mLayoutDirection` (`actor-parent-impl.cpp:714`) |
| Early return | Correct: every inheriting root layer of a registered scene holds the stored value | The three keepers: `layer-impl.cpp:122-123` (start), `actor-impl.cpp:2075-2079` (set back to `INHERIT`), `core-impl.cpp:396-400` (change). All other writers clear the inherit bit: `actor-impl.cpp:2058`, `actor-property-handler.cpp:577`. A root layer never gets a parent (`actor-parent-impl.cpp:73`), so the parent branch (`actor-impl.cpp:2071-2074`) cannot run for it |
| Copy of the scenes | Same pattern as `ForceRelayout` / `ProcessEvents` (`core-impl.cpp:421`, `:446`); `SceneContainer` is `std::vector<ScenePtr>` (`core-impl.h:306`), so a scene discarded by a callback stays alive until the function returns | `Scene::Discard` only removes the scene from Core (`scene-impl.cpp:346-357`); the root layer is released in `~Scene` (`:93-99`) |
| Scene added by a callback | Not in the copy, and does not need to be: the value is stored before the loop (`core-impl.cpp:390`), so its root layer starts with it | `layer-impl.cpp:123` |
| Root direction set by a callback before the root is visited | Kept: the walk is called without `set` and stops at a non-inheriting owner | `actor-impl.cpp:2094`, `actor-parent-impl.cpp:710` |
| Nested `SetDefaultLayoutDirection` | Root layers end with the newest value; the subtree of the calling root layer keeps the outer value, as before this change and as plan R3 says | trace and model, N2 |
| A scene without a root layer in `mScenes` | Not observable: `AddScene` (`scene-impl.cpp:123`) and `NewRoot` (`:131`) have no callback between them; the first point where application code can run is `CameraActor::New` (`:143`, `ObjectCreatedSignal`: `object-registry-impl.cpp:60-67`), after the root has its scene and resize policy (`:133`, `:138`) | |
| `Actor::InheritDefaultLayoutDirection` | Reads the table when called, null-safe | `actor-impl.cpp:2089-2096`; `ActorLanguageTable::Get()` returns nullptr without a Core (`actor-language-table.cpp:52-56`); the thread-local pointer is cleared first in `~Core` (`core-impl.cpp:237`) |
| `else if(mIsRoot)` | Only root layers; another parentless actor or layer does nothing, as before | `actor-impl.cpp:2069-2080`; `mIsRoot` is set only for `ROOT_LAYER` (`:1607`) |
| `Layer::NewRoot` and the table lifetime | The table is alive whenever a root layer can be created | Only caller: `scene-impl.cpp:131` (`grep -rn "NewRoot"` over `dali/`). A Scene needs the thread-local storage (`:71`, `:121`), which exists from `core-impl.cpp:185` to `:237`; the table from `:213` to `:270`. Between `:185` and `:213` the constructor creates only managers; `CallInitFunctions()` is at `:221`. The Scene constructor also dereferences the gesture processor created at `:217`, i.e. after the table. `NewRoot` already relies on the storage at `layer-impl.cpp:112` |
| Legacy properties | `LAYOUT_DIRECTION_LEGACY` clears the inherit bit, so the root layer stops following; `INHERIT_LAYOUT_DIRECTION_LEGACY = true` reaches the new root branch; `= false` keeps the current direction as a set value | `actor-property-handler.cpp:574-590`; getters `:1507-1524` |
| Signal and relayout | Unchanged walk: signal and `RelayoutRequest()` per actor whose direction changes; outside event processing the controller asks for processing on idle, as with the old property write | `actor-parent-impl.cpp:714-716`, `relayout-controller-impl.cpp:213-216` |
| New root layer | Direct assignment, no signal, no relayout request; the default camera then inherits at `Add` | `layer-impl.cpp:122-123`, `scene-impl.cpp:145`, `actor-parent-impl.cpp:136` |
| ABI and structure | One non-virtual member added to `Integration::Core` and to `Internal::Actor`; one member in `ActorLanguageTable`; no data member in `Actor` / `Layer` | `git diff \| grep "^+" \| grep -i "virtual\|friend\|override"`: no output |

### 3.2 Regressions (checklist 2)

- **dali-core UTCs.** No existing case reads or writes a root layer's direction: outside the new file, `LayoutDirection`
  appears only in `utc-Dali-Actor.cpp` (plain actors; the case at `:17893-17911` adds its actor to the scene, the one at
  `:11534-11537` adds the parent afterwards), `utc-Dali-ActorLanguage.cpp:335-362`, `:1277-1304` (parent and child),
  `utc-Dali-CameraActor.cpp:1442-1444` (property table) and `utc-Dali-Animation.cpp:14569`. The harness never calls the
  new API (`automated-tests/src/dali/dali-test-suite-utils/test-application.cpp:48-97`), so root layers are created with
  `LEFT_TO_RIGHT` as before.
- **Core without an adaptor.** Same root layers as before; the one difference is a root layer that is set and then set
  back to `INHERIT`, which returns to `LEFT_TO_RIGHT` at once. The corrected core PR Summary states it.
- **dali-ui.** Readers of a root direction read the effective value only (`text-controller-impl.cpp:749`,
  `label-impl.cpp:4107`, `input-field-impl.cpp:2004`, `input-editor-impl.cpp:2035`). The only test of the SET direction
  against `INHERIT` looks at view children (`view-data-impl.cpp:6478`). Views are still notified: a layout root hooks
  its own `LayoutDirectionChangedSignal` (`view-data-impl.cpp:6579-6582`, handler `:7424`), and the walk emits it as
  before. The only write to a root layer is a UTC helper with an explicit direction
  (`automated-tests/src/dali-ui-foundation-internal/utc-Dali-TextLayoutDirection-internal.cpp:147-154`); it stays valid,
  its comment describes the old mechanism. The test harness stub writes no direction. No wiki or doc sentence
  describes a window's direction.
- **dali-adaptor.** `grep -rn "LAYOUT_DIRECTION\|GetLayoutDirection\|GetEffectiveLayoutDirection"` over the repository
  finds no reader of a root direction. `LocaleContext::GetDirection()`'s doc "same direction policy as RootLayer"
  (`[A] dali/integration-api/adaptor-framework/locale-context.h:76`, another author's commit `fc1bbfc52`) stays true for
  root layers that the application did not set; correctly left alone.
- **dali-toolkit, dali-demo, dali-extension.** Effective reads only (`text-label-impl.cpp:1278`, `text-field-impl.cpp:1196`,
  `text-editor-impl.cpp:1355`, `text-controller-impl.cpp:628`); no write and no read of the set direction.

### 3.3 Adaptor change (checklist 3)

- No use of `mRootLayoutDirection` is left: `grep -rn "RootLayoutDirection"` over the repository finds only
  `SetRootLayoutDirection` (declaration `adaptor-impl.h:461`, definition `adaptor-impl.cpp:1632`, callers `:437`, `:1584`).
- Order unchanged: `Start` calls `SetupSystemInformation()` first (`:350`), before `SetDefaultLanguage` (`:354`);
  `UpdateLocale` sets the direction (`:1584`) before `LocaleChangedSignal` (`:1585`) and `SetDefaultLanguage` (`:1589`).
- Default window: created in `Initialize` after the Core (`:220`, `:228`), so its root layer starts `LEFT_TO_RIGHT` and
  takes the system direction at `Start`, unless the application set it before (then it is kept, which is the
  requirement). A window added later creates its Scene inside `SetAdaptor` (`:703`) and starts with the stored value.
- `mCore` is valid at both call sites (`Initialize` runs in every `Adaptor::New`; `UpdateLocale` already uses `mCore`).
- The value passed is always valid: `Locale::Direction` has two values with the same numbering
  (`[A] dali/internal/system/common/locale-utils.h:33-37`, `[C] actor-enumerations.h:103-104`).
- Header docs (`adaptor-impl.h:324`, `:457-458`) match the code.
- `adaptor-impl.cpp` and `adaptor.cpp` pass `-fsyntax-only` with the real flags against the edited core headers.
- No adaptor UTC can reach `SetRootLayoutDirection`, `UpdateLocale` or `AddWindow` (`grep` over `automated-tests/src`:
  no hit; the test `Adaptor` is a three-function stub), so "no UTC" is justified.

### 3.4 New UTCs (checklist 4)

Harness use is correct: extra scenes are created as in `utc-Dali-Scene.cpp:871-921`; a scene that is still alive when
its surface is deleted has precedents (`utc-Dali-Scene.cpp:1016-1017`, `:3493`; the test graphics controller only prints
the surface pointer); "before any scene" follows `utc-Dali-Core.cpp:115-146`; functors are connected with the
application as tracker like `utc-Dali-ActorLanguage.cpp:844`. `automated-tests/scripts/retriever.sh` lists the 12 new
cases with the file's startup and cleanup functions and the internal case, with no duplicate name; the file is
registered once (`automated-tests/src/dali/CMakeLists.txt:33`). Both files pass `-fsyntax-only -Wall -Werror`.

"Passes" below means traced against the code, not run. "Pins" is what a wrong implementation would break. Without
the change no case compiles (the API does not exist).

| Case | Trace | Pins |
|---|---|---|
| `UtcDaliCoreSetDefaultLayoutDirectionP` | passes | the loop over ALL scenes; the walk without `set` (getter, property and legacy flag still report inherit); a set child and its subtree are skipped |
| `...ExplicitRootLayerP` | passes | the requirement at core level: a root layer set to the value it already uses, or set through the property, is skipped |
| `...LegacyPropertiesP` | passes | legacy direction pins; legacy inherit `true` takes the default (root branch); `false` pins |
| `...RootLayerLanguageP` | passes | no dependency on a root layer's language or on the default language |
| `...SignalP` | passes | signal on the inheriting root layer, then its child; none below a set root layer. The "same value" step does not pin the early return (the walk would find no change either) |
| `...InheritN` | passes | the validation (without it the root layer gets `INHERIT` and one signal) and that nothing was stored |
| `...NewSceneP` | passes | the `NewRoot` assignment; the default camera inherits; the new root layer follows the next change |
| `...BeforeSceneP` | passes | a value stored with no scene is the direction of the first root layer |
| `...CallbackP` | passes | the copy of the scenes, a direction set in a callback is kept, a scene created in a callback starts with the new value. The discarded scene's root layer is destroyed by `thirdScene.Reset()` before the next relayout (T3) |
| `UtcDaliActorSetLayoutDirectionInheritRootLayerP` | passes | the root branch of `SetInheritLayoutDirectionEnabled`, with signals on the root layer and its child |
| `...InheritWithoutParentP` | passes | the `mIsRoot` condition (a plain `else` fails here) |
| `...InheritRootLayerAfterCoreDestroyedP` | passes | the null check of the table (a crash without it) |
| `UtcDaliInternalActorLanguageTableDefaultLayoutDirectionP` | passes | the storage location, `INHERIT` never stored, independence from the default language |

Every added executable library line is reached by these cases (the forwarding function, both guards, the loop, both
outcomes of the root branch, both outcomes of the table check, the `NewRoot` assignment). Not pinned: the per-root
read of the stored value (N2).

### 3.5 Documents (checklist 5)

- **Core doc sentences vs code.** `core.h:317-329` (uses, keeps, signal, "LEFT_TO_RIGHT until this method is called",
  "any other value is ignored") matches `core-impl.cpp:378-401` and `actor-language-table.h:217`. The public sentences
  match `actor-impl.cpp:2063-2096` and `layer-impl.cpp:122-123`, and "set by the platform; it is ... until it is set"
  uses the wording of the default language doc (`actor.h:2333-2335`). The `ActorLanguageTable` class doc
  (`actor-language-table.h:35-43`) is accurate: the table has no validation and no walk. A scratch Doxygen 1.9.8 run
  over the six changed headers gives no warning on a changed line, and the new `@copydoc` (`core-impl.h:165`) resolves.
- **Design document.** The current file equals the previous version plus the 20 planned replacements (the plan's
  script replayed on a copy of the backup, `cmp` identical; 312 -> 329 lines). Read against the code: `[D]:18`, `:45-46`,
  `:289-293`, `:297`, `:305`, `:317`, `:320-321` are accurate. No history, date or label wording in the added lines. The
  members added to the 4장 diagram have the right visibility (`actor-impl.h:2296`, `:2312` under `public:` at `:2249`;
  `adaptor-impl.h:249`, `:461` public; `actor-language-table.h:139` public, `:217` private). See N1 and T2.
- **Diagrams.** Exactly three Mermaid blocks differ from the previous document. The text nodes of the three new SVG
  files match those blocks, and the three PNG files were viewed (all members and labels drawn, nothing clipped). The
  two untouched diagrams are byte-identical to the backup.
- **Confluence copies.** Regenerating both files from the current document into scratch gives byte-identical files
  (`title` line, `images 5`).
- **PR texts.** Core: Summary 6, Changes 7, Examples 10 lines (8 code lines and two fences); adaptor: Summary 5,
  Changes 4. Both end with the attribution line. The core text differs from the plan block only in the corrected
  fourth Summary bullet, which is accurate (`actor-impl.cpp:2075-2079`). The other sentences were checked against the
  code; "12 + 1" cases matches the retriever output.
- **Commit drafts.** Core 7 lines (8 with the hook's `Change-Id`), adaptor 8 lines; titles and bodies equal the plan
  blocks; the pre-generated adaptor `Change-Id` is used by no commit of either repository. See T1 and P4.

### 3.6 Conventions (checklist 6)

- English code and comments; no non-ASCII character in an added line.
- `git clang-format --diff -- <changed files>`: "did not modify any files" in both repositories (clang-format 21.1.8);
  the new file passes `clang-format --style=file --dry-run -Werror`; `git diff --check` is clean.
- No friend class, no virtual function, no new file under `dali/`; scope equals the plan (section 1).

### 3.7 Syntax checks re-run (checklist 7)

`-fsyntax-only` with the flags of `lang-build` (`-Werror -Wall -Wextra -Werror=shadow ...`): the ten core TUs of plan 10.1
OK; the four changed `.cpp` files again without `-DDEBUG_ENABLED` and with `-O2` OK; both UTC files OK; the two adaptor
TUs of plan 10.2 OK. No object file is written by these commands.

## 4. Requirement and design

- Requirement met by the code as traced: the adaptor writes no root layer any more (3.3); a root layer whose direction
  the application set is skipped by the walk, with or without a language (`actor-parent-impl.cpp:710`; nothing in the
  change reads a language); a root layer that was never set, or was set back to `INHERIT`, holds the stored value and
  follows every change (3.1).
- Design points: one value in `ActorLanguageTable` (`actor-language-table.h:217`); "set by the application" is the
  existing `mInheritLayoutDirection`; new root layers start with the value; other parentless actors unchanged; no
  dali-ui change; no friend class, no virtual function.
- No defect was found in the approved design. Its limits are the two already accepted (the getter of an unset root
  layer returns `INHERIT`; `LOCALE` text, N1) and the nested-call behaviour of the existing walk (N2), which this change
  does not alter.

## 5. Refuted candidates

1. A root layer created before the table exists: refuted by the constructor and destructor order (3.1).
2. A registered scene without a root layer during the loop: refuted (`scene-impl.cpp:123-143`).
3. A discarded scene in the copy with a dead root layer: refuted; `Discard` does not release the root layer.
4. A root layer destroyed during its own walk: refuted; the copy holds its scene.
5. The adaptor could pass `INHERIT`: refuted; the source enum has two values, and Core validates anyway.
6. An existing core UTC relies on a root layer keeping its direction after `INHERIT`: refuted by `grep` (3.2).
7. dali-ui reads the set direction of a root layer: refuted; effective reads only.
8. dali-ui views miss the change because no property is written: refuted; layout roots hook the signal.
9. No relayout after a default change: refuted; the walk requests it per changed actor.
10. Deleting a test surface while its scene is alive breaks the harness: refuted by precedents.
11. `CallbackP` leaves a dangling relayout request: refuted for the test; residual case is T3.
12. A nested call leaves a ROOT layer stale: refuted (D3). The subtree of the calling root layer behaves as before
    and as plan R3 says (N2).
13. The new `@copydoc` or the doc notes break Doxygen: refuted by the scratch run.
14. PR sections or commit drafts over the limits: refuted by counting.
15. Confluence copies not regenerated: refuted (`cmp`).
16. Diagrams not matching the document: refuted (SVG text nodes, PNG view).
17. `mCore` null in `SetRootLayoutDirection`: refuted; `UpdateLocale` already depends on it.
18. `core.h` gaining a heavy include: refuted; `actor-enumerations.h` includes only `dali-common.h` and `<cstdint>`.
19. `[D]` says the adaptor sets "애플리케이션 locale의 방향" at start, while `SetupSystemInformation` takes the language
    from the system settings (`[A] adaptor-impl.cpp:434-437`) and the default language comes from the locale state
    (`:351-354`): not a finding of this change. The wording is in the previous version of the document (`:44`, `:277`
    of the backup) and the code path is untouched.

## 6. Commands

```
git -C <repo> status --short --branch / diff / diff --stat / diff --cached --stat / diff --check / stash list
git apply --check -R <plan block>                         # code equals the plan
git clang-format --diff -- <files>; clang-format --style=file --dry-run -Werror <new file>
automated-tests/scripts/retriever.sh src/dali | src/dali-internal   # test discovery, read-only
g++ ... -fsyntax-only <TU>                                # plan 10.1, 10.2, 10.3
doxygen <scratch Doxyfile>                                # output in scratch only
python3 -I confluence-md.py / confluence-wiki.py <doc> <scratch copy>; cmp
python3 -I apply_design.py <scratch copy of the backup>; cmp
g++ model.cpp && ./model                                  # scratch model for N2
```
