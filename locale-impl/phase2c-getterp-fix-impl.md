# Phase 2c: `UtcDaliSceneApplySystemLayoutDirectionGetterP` fix, Implementer result

Plan: `phase2c-getterp-fix-plan.md` (section 2, option A). Base: dali-core `e7231897c` (`KeepRootLayoutDirectionSetByApp`).
Edited only the export `/home/jae/dali/lang-build/krld-src/automated-tests/src/dali/utc-Dali-SystemLayoutDirection.cpp` (`T`). `/home/jae/dali/dali-core` and `dali-adaptor` were only read: no edit, checkout, worktree or commit.
`krld/` = `/tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad/krld/`, `logs/` = `/home/jae/ai/locale-impl/build-logs/`.

## 1. Edit: 1 file, +1/-1

`git -C /home/jae/dali/dali-core show e7231897c:<T> | diff - <export T>`, after step 1 and again at the end:
```
424c424
<   rootLayer.Add(layer);
---
>   scene.Add(layer); // Actor::Add() asserts if the child is a Layer
```
Of the 1173 regular files tracked at `e7231897c`, `T` is the only one whose content differs in the export (`git hash-object` against `git ls-tree -r`, `krld/tree-check.sh`). clang-format 21.1.8 (`--style=file --lines=421:425`) leaves the lines as they are.

## 2. Builds: `./build.sh -r dali` (incremental, `krld/env.sh` sourced)

| Build | Log | Time | Compiler warnings (`warning:`) | Errors | Rebuilt |
|---|---|---|---|---|---|
| fixed | `logs/krld-getterp-fix-build1-fixed.log` | 18 s | 0 | 0 | `tct-dali-core.cpp`, `T`, link |
| mutant | `logs/krld-getterp-fix-build2-mutant.log` | 19 s | 0 | 0 | same |
| final | `logs/krld-getterp-fix-build3-final.log` | 11 s | 0 | 0 | same |

- Each log has one other line with the word "Warning": `CMake Deprecation Warning at CMakeLists.txt:1`, which the earlier full build has too (`logs/krld-core-tests-build.log`). It is not a compiler warning.
- `build.sh` prints `Build succeeded` and exits 0 whatever `make` returns for a single module (`automated-tests/build.sh:66-68,80-81`), so the logs and the timestamps were checked, not the exit code: after each build, the object of `T` and `build/src/dali/tct-dali-core` were newer than `T`.

## 3. Runs: only the 20 cases of `T`, by name, one process each

| Step | Command | Result | Logs |
|---|---|---|---|
| fixed | `OUT=krld/run-logs-fixed krld/run.sh` | `pass=20 fail=0` | `krld/run-logs-fixed/` |
| mutant | `timeout 120 build/src/dali/tct-dali-core UtcDaliSceneApplySystemLayoutDirectionGetterP` | exit 1 | `krld/run-logs-mutant/UtcDaliSceneApplySystemLayoutDirectionGetterP.log` |
| final | `OUT=krld/run-logs-final krld/run.sh` | `pass=20 fail=0` | `krld/run-logs-final/` |

- Fixed and final: the `GetterP` log has no `Assert`, `Test failed in` or `terminate` line. The only such line in the 20 logs is the expected assert of `...N` (`Scene handle is empty`). The other 19 logs are byte-identical to the failing baseline `krld/run-logs/`, and `run-logs-final/` is byte-identical to `run-logs-fixed/`.
- Mutant (only the expected value of `T:430`, `RIGHT_TO_LEFT` -> `LEFT_TO_RIGHT`): `Test failed in utc-Dali-SystemLayoutDirection.cpp:430, checking 1 == 0`. The checks after `T:424` execute: a failed check throws (`dali-test-suite-utils.h:134-149`), so `T:426-429` passed, and `T:430` read 1 = `RIGHT_TO_LEFT` (`actor-enumerations.h:103-105`).
- The mutant was reverted (`cmp` with the step-1 content) before the final build and run. Plan risk R-1 did not occur: no check after `T:424` failed and no expected value was changed.

## 4. Patch for the main checkout

- `/home/jae/ai/locale-impl/phase2c-getterp-fix.patch`: `diff -u` with the `a/` and `b/` labels, one hunk `@@ -421,7 +421,7 @@`, +1/-1.
- `git -C /home/jae/dali/dali-core apply --check <patch>`: exit 0, no output. With `-v`: `Checking patch automated-tests/src/dali/utc-Dali-SystemLayoutDirection.cpp...`. Not applied.
- Applied to a scratch copy of the `e7231897c` blob (`78d866df`), it gives the final export byte for byte (sha256 `28d726c0566b04c4...`).

## 5. Deviations and leftovers

- No deviation in the edit, the build command or the cases run. The branch file is not edited (caller's constraint), so "both byte-identical" of plan step 1 holds once the patch is applied.
- `./build.sh -r dali` regenerates the untracked `src/dali/tct-dali-core.h`, hence the recompile of `tct-dali-core.cpp` in each build.
- Left in `krld/`: `incr-build.sh`, `tree-check.sh`, `tree-check/`, `utc-Dali-SystemLayoutDirection.e7231897c.cpp`, `utc-Dali-SystemLayoutDirection.fixed.cpp` and the three `run-logs-*` directories. Not done (outside this scope): the dali-internal suite (plan R-4), any commit or amend of `e7231897c`.
