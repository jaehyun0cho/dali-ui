# Phase 2c: fix plan for `UtcDaliSceneApplySystemLayoutDirectionGetterP` (abort, exit 134)

Architect stage, dali-core `e7231897c` (`KeepRootLayoutDirectionSetByApp`). Citations are `file:line` at `e7231897c` (`git show` / `git grep`); nothing was built or run.
`T` = `automated-tests/src/dali/utc-Dali-SystemLayoutDirection.cpp`, `impl/` = `dali/internal/event/actors/`, `common/` = `dali/internal/event/common/`, `krld/` = `/tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad/krld/` (the caller's build and run scripts).

## 1. Root cause: CONFIRMED, a test bug (no product bug)

- `T:421` `Layer layer = Layer::New();`, then `T:424` `rootLayer.Add(layer);` calls the public `Actor::Add()`, which asserts on any Layer child, whatever the parent: `dali/public-api/actors/actor.cpp:69-77` (assert `:74`). `Layer::New()` builds `Actor::LAYER` (`impl/layer-impl.cpp:97`), so `IsLayer()` is true (`impl/actor-impl.cpp:1608`, `impl/actor-impl.h:167-171`).
- It is the documented contract (`dali/public-api/actors/actor.h:1010`) from `7f33978c4`, an ancestor of `e7231897c`. `e7231897c` does not touch `actor.cpp`, and the assert text exists once in `dali/`.
- Exit 134: the harness catches only `const char*`, the `"TET_FAIL"` of a failed check (`automated-tests/src/dali/dali-test-suite-utils/test-harness.cpp:253-278`). The `DaliException` (`dali/public-api/common/dali-common.h:189-194`) escapes and `std::terminate` aborts. A failed check would print `Test failed in ...` (`dali-test-suite-utils.h:134-149`) and would not abort.
- The checks before `T:424` pass from the code, so `T:424` is the first failure (`T:421-423` only create handles). I = `mInheritLayoutDirection`, D = `mLayoutDirection`, app / sys = the entry flags of the root layer (`impl/actor-language-table.cpp:179-199`):

| `T` line | Call on the root layer | State after | The `CheckRootLayer` that follows expects |
|---|---|---|---|
| 401 | (fresh root layer) | I=1, D=LTR, no entry (`impl/actor-impl.cpp:1621,1635`) | |
| 404 | Set(INHERIT) | app=0, nothing changes | 405: INHERIT / LTR / inherit: holds |
| 406 | Set(RTL) | app=1, I=0, D=RTL | 407: RTL / RTL / no inherit: holds |
| 408 | Set(INHERIT) | app=0, I=1, D=RTL (no parent to inherit from) | 409: INHERIT / RTL / inherit: holds (sys=0) |
| 412 | Apply(LTR) | sys=1, I=0, D=LTR | 413: LTR / LTR / no inherit: holds |
| 416-417 | Set(RTL), Set(INHERIT) | app=0, sys=1, I=1, D=RTL | 418: RTL / RTL / inherit: holds (sys=1, app=0) |

- Paths read. Setter: `actor.cpp:700-703` -> `common/object-impl.cpp:399-408` -> `impl/actor-property-handler.cpp:605-624`, `:221-229` -> `impl/actor-impl.cpp:2051-2075`. Apply: `dali/integration-api/scene.cpp:138-141` -> `common/scene-impl.cpp:270-274` -> `impl/actor-impl.cpp:2082-2106`. Getters: `impl/actor-impl.h:2280-2291`, `impl/actor-property-handler.cpp:1560-1577`; `GetCurrentProperty` falls back to them (`impl/actor-impl.cpp:1961-1972`, `impl/actor-property-handler.cpp:1899-1904`). The harness writes no layout direction (no `LayoutDirection` in `dali-test-suite-utils/`).

## 2. Fix: one line, test only

```diff
-  rootLayer.Add(layer);
+  scene.Add(layer); // Actor::Add() asserts if the child is a Layer
```
Final `T:421-425` (only 424 changes):
```cpp
  Layer layer    = Layer::New();
  Actor actor    = Actor::New();
  Actor offScene = Actor::New();
  scene.Add(layer); // Actor::Add() asserts if the child is a Layer
  rootLayer.Add(actor);
```
- `scene` is the local of `T:400` and `rootLayer` its root layer (`T:401`). `Integration::Scene::Add()` (`scene.cpp:63-66`) -> `mRootLayer->Add(actor)` (`common/scene-impl.cpp:172-175`) -> internal `Actor::Add()` (`impl/actor-impl.cpp:1707-1710`), which asserts only on self and on a root child (`impl/actor-parent-impl.cpp:72-73`). The layer becomes a child of the root layer, as the old line meant. No include changes.
- After the fix, from the code: the attach gives the layer and the actor the RTL of the root layer (`impl/actor-parent-impl.cpp:136`, `:708-727`), so `T:430` holds. `mIsRoot` is false for them, so they return INHERIT (`impl/actor-impl.h:2282`): `T:426-429` hold. `T:433` is applied (app=0): I=0, D=LTR on the root layer and LTR on the children that inherit: `T:434-435` hold.

## 3. Alternatives and invariant check

(a) no product change; (b) keep "a non-root Layer returns INHERIT"; (c) respect the `Actor::Add()` contract; (d) phase-2 requirements untouched; (e) UTC conventions of the file and the suite; (f) minimal diff.

| Option | a | b | c | d | e | f | Verdict |
|---|---|---|---|---|---|---|---|
| A `scene.Add(layer);` | yes | yes | yes | yes | yes | yes | **Chosen** |
| B `DevelActor::Add(rootLayer, layer);` | yes | yes | yes | yes | partly | yes | Rejected: not the suite's idiom for the scene root |
| C drop the Layer, keep `actor` only | yes | NO | yes | yes | yes | yes | Rejected: the check of row A7 loses its Layer |
| D relax the assert in `Actor::Add()` | NO | yes | NO | NO | n/a | NO | Rejected: breaks R4 and a public contract |
| E `try`/`catch` around `T:424`, or leave the layer off scene | yes | NO | yes | yes | yes | NO | Rejected: `T:430` would need a new value |
| F `scene.GetOverlayLayer()` as the non-root layer | yes | yes | yes | yes | NO | NO | Rejected: creates an overlay render task (`common/scene-impl.cpp:276-292`) |

- (e) for A: a Layer directly under the scene root is added through the scene across the suite: 72 name-matched `...Scene....Add(<...layer...>)` calls in 17 files of `automated-tests/src/dali` (types read at `utc-Dali-Actor.cpp:2176-2181`, `utc-Dali-Layer.cpp:1126-1139` and the sibling `utc-Dali-ActorLanguage.cpp:283-287`). It is also how an application gets a non-root Layer.
- (e) for B: `DevelActor::Add()` (`dali/devel-api/actors/actor-devel.h:508-516`) is used 15 times in 9 files, always with a non-root parent; `utc-Dali-Layer.cpp:1139-1142` shows both idioms side by side.
- (d): R1-R4 (`phase2c-plan.md:35-40`) and behaviour row A7 (`phase2c-plan.md:277`) are untouched by A.

## 4. Other occurrences: none

- `T` has 14 `.Add(` calls (151-153, 193-194, 272, 349, 424-425, 607-608, 651, 686, 778). Only 424 passes a Layer; the other 13 pass `Actor::New()` handles (148-150, 191-192, 271, 348, 422, 605-606, 650, 685, 777). `Layer::New()` occurs once (421). No `InsertAbove` / `InsertBelow` / `DevelActor::Add`.
- The only other public-API assert `T` reaches is the expected one of `...N` (`T:915-932`, inside `try`/`catch(...)`; `common/scene-impl.h:580`). Of the 20 run logs, only `GetterP` and `N` contain an assert line.
- `automated-tests/src/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp`: one added case (`:271-359`), with no `Add` / `Insert` call, no `Layer::New()` and no `try`/`catch`. Clean by reading only: the dali-internal suite was not built or run.

## 5. Comment: yes, trailing, on the changed line

Wording: `// Actor::Add() asserts if the child is a Layer`. Reason: `scene.Add(layer)` directly above `rootLayer.Add(actor)` looks like an inconsistency (12 other calls in `T` add to a root layer with `Actor::Add()`) and invites the cleanup that re-creates this abort.
Style: every `//` line of `T` opens a paragraph (after a blank line, a comment or `{`), never mid-block; the other form in `T` is a short trailing comment (`T:924`, `T:928`). A trailing comment fits, keeps the diff at one line and shifts no line. `T:420` stays true as written. The comment is the only optional part of the edit: without it the line is `scene.Add(layer);`. Stable under `.clang-format:131` (`ColumnLimit: 0`) and `:293` (`SpacesBeforeTrailingComments: 1`).

## 6. Risks and Implementer verification

- R-1 `T:426-435` have never executed for real. The "23 checks OK" of `phase2c-impl.md` 3.7 came from a Python model without the public `Actor::Add()` assert. Section 2 predicts a pass; if a check fails, stop and return to the Architect. Do not adjust expected values.
- R-2 The scratch `krld/build.sh` deletes the exported tree and re-archives `e7231897c` (its lines 7-8): run as is, it discards the edit and rebuilds the broken test.
- R-3 `phase2c-plan.md:2116` (Appendix A) still carries the old line: never regenerate `T` from it.
- R-4 The dali-internal case of section 4 stays unverified at run time (outside this scope; the caller decides).

Steps:
1. Apply exactly the section 2 edit: 1 file, +1/-1. For the build, edit the exported copy `/home/jae/dali/lang-build/krld-src/automated-tests/src/dali/utc-Dali-SystemLayoutDirection.cpp` (identical to `e7231897c` today); edit the branch file when the caller says the checkout is free. Both must end byte-identical.
2. Rebuild the dali suite incrementally: source `krld/env.sh`, then `./build.sh -r dali` in `/home/jae/dali/lang-build/krld-src/automated-tests` (`-r` keeps `build/`: `automated-tests/build.sh:17,24-27`). Confirm that `build/src/dali/tct-dali-core` is newer than the edit.
3. Run only the 20 cases of `T` by name, one process each: `krld/run.sh` with `OUT` set to a new directory (keeps the failing log). Pass = `pass=20 fail=0`, and the `GetterP` log has no `Assert`, `Test failed in` or `terminate` line.
4. No other suite, file or product change, and no commit (user approval gate). Amending `e7231897c` (keeping Change-Id `I19f8fee21a0bc19c4b6ac92e5e9e96f644707894`) or adding a follow-up commit is the user's decision.
