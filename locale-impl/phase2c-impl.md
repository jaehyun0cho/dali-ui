# Phase 2c implementation report: keep the layout direction an application set on a root layer (Implementer)

Stage: IMPLEMENTER. Plan: `/home/jae/ai/locale-impl/phase2c-plan.md` (revision 2,
sha256 `d8f9d2f9380659bdfdc2ddd346203ab87f60a939b44a6f24dc569aaf34e1c22a`, unchanged at the end of this stage).

## 0. Result in brief

- The plan is implemented as written. The 26 exact edits of section 5 (c1-c23, t1, a1, a2) were applied with the
  Edit tool; the 13 edited files are byte-identical to "file at `HEAD` + the plan's `After` blocks" (checked by a
  script, section 3.1). The new UTC file is byte-identical to the block `utc-new-file` (19 cases) and the internal
  UTC file is "file at `HEAD` + one empty line + the block `utc-internal-append`" (1 case).
- dali-core `KeepRootLayoutDirectionSetByApp` (`e920b0755`): 13 tracked files modified, 1 new file. dali-adaptor
  `KeepRootLayoutDirectionSetByApp` (`1275457bf`): 1 file modified. Everything is UNCOMMITTED and UNSTAGED. No
  branch was created or switched. dali-ui, the other branches, `stash@{0}` and `build/scripts/dali_env` are untouched.
- No library was built and no UTC was built or run (user: no build). Only `-fsyntax-only` checks, format checks and
  scope checks were made; all pass. Runtime behaviour is therefore NOT verified by execution (section 6, N1).
- Documents written, nothing applied to the design document: the design-document patch (dry run passes), the two PR
  texts and the commit message drafts.
- Deviations from the plan: none in code, tests or documents. One expected number of the plan does not match what
  git prints (`git diff --stat`: 335 insertions / 5 deletions, plan: 336 / 6); the content is identical, only the
  counting tool differs (section 5, D1).

| Repository | Branch (prepared by the main session) | Working tree |
|---|---|---|
| dali-core `/home/jae/dali/dali-core` | `KeepRootLayoutDirectionSetByApp` = `e920b0755` | 13 files modified (+335 / -5), 1 new file (901 lines); uncommitted, unstaged |
| dali-adaptor `/home/jae/dali/dali-adaptor` | `KeepRootLayoutDirectionSetByApp` = `1275457bf` | 1 file modified (+3 / -3); uncommitted, unstaged |
| dali-ui `/home/jae/dali/dali-ui` | `upstream_devel` = `49d7b0a4` | clean, untouched |

## 1. Fixed decisions applied

| Decision | Where it is in the result |
|---|---|
| API `Dali::Integration::Scene::ApplySystemLayoutDirection(LayoutDirection::Type)` | c1-c5 |
| Per-root state in `ActorLanguageTable` (`RootEntry::setByApplication`, `RootEntry::systemApplied`), erased by `~Actor` | c6-c11, c15 |
| A marked (app-set) root layer is skipped entirely: no state change, no notification | early `return` of c16, before the handle, the write and both notifications |
| A marked root layer is excluded from the getter rule | `!iter->second.setByApplication` in `ActorLanguageTable::IsFollowingSystemLayoutDirection()` (c11), used by c12/c14/c16 |
| A skipped call does not count as `systemApplied` | `SetSystemLayoutDirectionApplied()` is after the app-set test in c16 |
| Legacy properties neither mark nor unmark | app-set is written in the `LAYOUT_DIRECTION` case only (c20); both legacy cases are untouched |
| Commit trailers `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`; core `Change-Id` from the hook; adaptor `Change-Id: I117b5f1d7371455d52a84cb7f10e234f4d658c45` | `phase2c-commit-msgs.md` (section 4.3) |
| Public / integration doc wording as planned (the user approves it at the end) | c2, c21, c22, c23, verbatim |
| No library build, no UTC build or run | none made |

## 2. What was changed

### 2.1 dali-core (14 paths)

| # | Path | Edit ids | `git diff --numstat` (+ / -) |
|---|---|---|---|
| 1 | `dali/integration-api/scene.h` | c1, c2 | 22 / 0 |
| 2 | `dali/integration-api/scene.cpp` | c3 | 5 / 0 |
| 3 | `dali/internal/event/common/scene-impl.h` | c4 | 5 / 0 |
| 4 | `dali/internal/event/common/scene-impl.cpp` | c5 | 6 / 0 |
| 5 | `dali/internal/event/actors/actor-language-table.h` | c6-c10 | 51 / 0 |
| 6 | `dali/internal/event/actors/actor-language-table.cpp` | c11 | 23 / 0 |
| 7 | `dali/internal/event/actors/actor-impl.h` | c12-c14 | 25 / 1 |
| 8 | `dali/internal/event/actors/actor-impl.cpp` | c15, c16 | 34 / 1 |
| 9 | `dali/internal/event/actors/actor-property-handler.h` | c17 | 11 / 0 |
| 10 | `dali/internal/event/actors/actor-property-handler.cpp` | c18-c20 | 56 / 3 |
| 11 | `dali/public-api/actors/actor.h` | c21-c23 (doc only) | 10 / 0 |
| 12 | `automated-tests/src/dali/CMakeLists.txt` | t1 | 1 / 0 |
| 13 | `automated-tests/src/dali/utc-Dali-SystemLayoutDirection.cpp` | t2, NEW (untracked) | 901 lines, 19 cases |
| 14 | `automated-tests/src/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp` | t3 | 86 / 0 |

```
$ cd /home/jae/dali/dali-core && git status --short
 M automated-tests/src/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp
 M automated-tests/src/dali/CMakeLists.txt
 M dali/integration-api/scene.cpp
 M dali/integration-api/scene.h
 M dali/internal/event/actors/actor-impl.cpp
 M dali/internal/event/actors/actor-impl.h
 M dali/internal/event/actors/actor-language-table.cpp
 M dali/internal/event/actors/actor-language-table.h
 M dali/internal/event/actors/actor-property-handler.cpp
 M dali/internal/event/actors/actor-property-handler.h
 M dali/internal/event/common/scene-impl.cpp
 M dali/internal/event/common/scene-impl.h
 M dali/public-api/actors/actor.h
?? automated-tests/src/dali/utc-Dali-SystemLayoutDirection.cpp
$ git diff --stat
 .../utc-Dali-Internal-ActorLanguageTable.cpp       | 86 ++++++++++++++++++++++
 automated-tests/src/dali/CMakeLists.txt            |  1 +
 dali/integration-api/scene.cpp                     |  5 ++
 dali/integration-api/scene.h                       | 22 ++++++
 dali/internal/event/actors/actor-impl.cpp          | 35 ++++++++-
 dali/internal/event/actors/actor-impl.h            | 26 ++++++-
 .../internal/event/actors/actor-language-table.cpp | 23 ++++++
 dali/internal/event/actors/actor-language-table.h  | 51 +++++++++++++
 .../event/actors/actor-property-handler.cpp        | 59 ++++++++++++++-
 .../internal/event/actors/actor-property-handler.h | 11 +++
 dali/internal/event/common/scene-impl.cpp          |  6 ++
 dali/internal/event/common/scene-impl.h            |  5 ++
 dali/public-api/actors/actor.h                     | 10 +++
 13 files changed, 335 insertions(+), 5 deletions(-)
$ wc -l automated-tests/src/dali/utc-Dali-SystemLayoutDirection.cpp
901 automated-tests/src/dali/utc-Dali-SystemLayoutDirection.cpp
$ git diff --cached --name-only | wc -l        # staged files
0
```

`sha256(git diff)` of dali-core at the end of this stage: `3f0e7c7b8b7faf7ffbbae157f6d5f572c0bad1782fe0747b11c7426ac5b7ffa0`.
`sha256` of the new UTC file: `a2567996adefcbc73d3673aa942c8e1d2d222b83965038faef164d6e8ba36184` (= block `utc-new-file`).

Not changed, as planned: `Actor::SetLayoutDirection()`, `Actor::SetInheritLayoutDirectionEnabled()`, the walk
(`ActorParentImpl::InheritLayoutDirectionRecursively`), both legacy property cases, `Object::SetProperty()`,
`Layer::NewRoot`, `Integration::Core`, `core-impl.*`, `dali/public-api/actors/actor.cpp`, `actor-enumerations.h`,
`file.list`. No friend class, no virtual function, no data member in `Actor`, `Layer` or `Scene`.

### 2.2 dali-adaptor (1 path)

```
$ cd /home/jae/dali/dali-adaptor && git status --short
 M dali/internal/adaptor/common/adaptor-impl.cpp
$ git diff --stat
 dali/internal/adaptor/common/adaptor-impl.cpp | 6 +++---
 1 file changed, 3 insertions(+), 3 deletions(-)
$ git diff        # the two hunks, context trimmed
@@ -703,7 +703,7 @@ bool Adaptor::AddWindow(Dali::Integration::SceneHolder childWindow)
   // ChildWindow is set to the layout direction of the default window.
-  windowImpl.GetRootLayer().SetProperty(Dali::Actor::Property::LAYOUT_DIRECTION, mRootLayoutDirection);
+  windowImpl.GetScene().ApplySystemLayoutDirection(mRootLayoutDirection);
@@ -1638,8 +1638,8 @@ void Adaptor::SetRootLayoutDirection(std::string locale)
   for(auto& window : mWindows)
   {
-    Dali::Actor root = window->GetRootLayer();
-    root.SetProperty(Dali::Actor::Property::LAYOUT_DIRECTION, mRootLayoutDirection);
+    // A root layer whose layout direction the application has set keeps it.
+    window->GetScene().ApplySystemLayoutDirection(mRootLayoutDirection);
   }
$ git diff --cached --name-only | wc -l        # staged files
0
```

`sha256(git diff)` of dali-adaptor: `23c4a8b9251bf47a315773ced67d6b7ad0e69d6d6ed553a91c72459ff286b8f8`.
`adaptor-impl.h` is unchanged; its comments (`:319-328` "Changes the root layout direction", `:456-460`, `:807`) stay
true. No adaptor UTC reaches the two changed statements: `grep -rnI` over `automated-tests/src` of dali-adaptor for
`AddWindow`, `SetRootLayoutDirection`, `ApplySystemLayoutDirection`, `Property::LAYOUT_DIRECTION` and
`SetLayoutDirection(` prints nothing, and the only file there that mentions `LayoutDirection` is
`dali-adaptor-internal/utc-Dali-Locale.cpp` (for `Locale::GetDirection`). Outside `dali/` and `automated-tests/`,
no file of dali-core or dali-adaptor mentions `LayoutDirection` or `LAYOUT_DIRECTION` (`grep -rnI`, 0 lines each),
so there is no sample or separate document to update.

### 2.3 Related tests, docs and samples

- Tests: the new UTC file is registered in `automated-tests/src/dali/CMakeLists.txt` (t1); the internal suite needs
  no CMake change (the file is already listed, `automated-tests/src/dali-internal/CMakeLists.txt:11`).
- Docs: public (c21-c23), integration (c2), internal (c6-c10, c12-c14, c17, c19). No sample and no other document
  in dali-core or dali-adaptor describes the changed behaviour (2.2). The design document is covered by the patch
  of section 4.1 (not applied).
- dali-ui: no change (plan 6.6). `grep` over `wiki/` and `docs/` of dali-ui for the getter or the property together
  with root/window/platform/system finds no sentence that mirrors the changed doc sentences.

## 3. Verification

Commands were run with `bash` scripts (zsh does not word-split the flag variables). g++ 15.2.0, clang-format 21.1.8.
No command built an object file, a library or a test binary.

### 3.1 The working tree equals the plan

A read-only script parsed the 26 edits of plan section 5, applied them in memory to `git show HEAD:<path>` and
compared the result with the working tree:

```
edits parsed: 26 c1 c2 c3 c4 c5 c6 c7 c8 c9 c10 c11 c12 c13 c14 c15 c16 c17 c18 c19 c20 c21 c22 c23 t1 a1 a2
SAME  dali/integration-api/scene.h                                                c1,c2
SAME  dali/integration-api/scene.cpp                                              c3
SAME  dali/internal/event/common/scene-impl.h                                     c4
SAME  dali/internal/event/common/scene-impl.cpp                                   c5
SAME  dali/internal/event/actors/actor-language-table.h                           c6,c7,c8,c9,c10
SAME  dali/internal/event/actors/actor-language-table.cpp                         c11
SAME  dali/internal/event/actors/actor-impl.h                                     c12,c13,c14
SAME  dali/internal/event/actors/actor-impl.cpp                                   c15,c16
SAME  dali/internal/event/actors/actor-property-handler.h                         c17
SAME  dali/internal/event/actors/actor-property-handler.cpp                       c18,c19,c20
SAME  dali/public-api/actors/actor.h                                              c21,c22,c23
SAME  automated-tests/src/dali/CMakeLists.txt                                     t1
SAME  dali/internal/adaptor/common/adaptor-impl.cpp                               a1,a2
RESULT: all edited files equal the plan result
t3: working file == baseline + empty line + Appendix B        (cmp)
```

Every `Before` block matched exactly once in its baseline file. Blocks as the `extract` helper of plan section 11
returns them, all equal to the table of plan section 13:

| Block | Lines | sha256 |
|---|---|---|
| `utc-new-file` | 901 | `a2567996adefcbc73d3673aa942c8e1d2d222b83965038faef164d6e8ba36184` |
| `utc-internal-append` | 85 | `c9ddad724d863f183fcb2b103c128722123c61371be93c59f7782e8a799b4baa` |
| `design-doc-generator` | 99 | `bde91ed6589eeaa7cb372c12c32ecf4a295bf6dcedd7dc411374a264f5c61a94` |
| `design-doc-diff` | 194 | `633b0aa3d75681fa031813f4ba9f31e7f3dca6a25c5cb8bf3d6ac6c044d77159` |
| `pr-core` | 28 | `b825baae7dac3a83be3ead0136c136aa9b17dc75c6296408b1c8dc2a13686a63` |
| `pr-adaptor` | 12 | `d6e7afc64825ab62601d274c8e832dcb8be86e49906e92c89191bace8e805c72` |
| `commit-core` | 7 | `248f6f2024c48373f4811423d8b6bf1fdecb5ef05a2588fa0db0cbd9bb57b837` |
| `commit-adaptor` | 8 | `81814b45bfa13a9156d150e1413b019d92584e5bf8a90f0fcbb17258a6398867` |

### 3.2 Core, single TU (plan 10.1): 9 of 9 OK

The recipe of plan 10.1, unchanged (flags from
`/home/jae/dali/lang-build/core/CMakeFiles/dali3-core.dir/flags.make`, repository path mapped to
`/home/jae/dali/dali-core`):

```
DEFS=-DDEBUG_ENABLED -DPIC -DSTDC_HEADERS -Ddali3_core_EXPORTS
INCS=-I/home/jae/dali/dali-core -I//include -I/home/jae/dali/lang-env/opt/include/dali3
FLAGS=-g -O0 -g -std=gnu++17 -fPIC -Werror=shadow -Wnon-virtual-dtor -Woverloaded-virtual -Wold-style-cast -Werror -Wall -Wextra -Wno-unused-parameter -Wfloat-equal -Wno-class-memaccess -Wno-cast-function-type -Wno-unused-result
$ for tu in ...; do eval g++ $DEFS $INCS $FLAGS -fsyntax-only $tu && echo "OK   $tu" || echo "FAIL $tu"; done
OK   dali/integration-api/scene.cpp
OK   dali/internal/event/common/scene-impl.cpp
OK   dali/internal/event/actors/actor-impl.cpp
OK   dali/internal/event/actors/actor-property-handler.cpp
OK   dali/internal/event/actors/actor-language-table.cpp
OK   dali/internal/event/actors/actor-parent-impl.cpp
OK   dali/internal/event/actors/layer-impl.cpp
OK   dali/internal/common/core-impl.cpp
OK   dali/public-api/actors/actor.cpp
```

No compiler output. The first five are the changed TUs; the other four include the changed headers. Added check
(`g++ ... -M`, prints only): in `scene.cpp` and `actor-property-handler.cpp` every edited header resolves to the
working tree (`/home/jae/dali/dali-core/dali/...`), and in each of the five changed TUs the only header taken from
the installed prefix is the generated `dali/public-api/common/dali-namespace.h`, which is not in the source tree.

### 3.3 Adaptor, single TU against the edited core headers (plan 10.2): OK

```
FLAGS=-g -O0 -std=gnu++17 -fPIC   -fvisibility=hidden -DHIDE_DALI_INTERNALS -Werror=shadow -Werror -Wall -I/home/jae/dali/lang-env/opt/include/dali3 -I/usr/include/webp -pthread -D_REENTRANT -fPIC -Wno-pragmas -Wno-unknown-pragmas
INCS (first 3)=-I/home/jae/dali/dali-adaptor -I/home/jae/dali/dali-core -I/home/jae/dali/lang-env/opt/include/dali3
$ eval g++ $DEFS $INCS $FLAGS -include cstdint -fsyntax-only /home/jae/dali/dali-adaptor/dali/internal/adaptor/common/adaptor-impl.cpp
OK   adaptor-impl.cpp
resolved core headers (g++ -M):
/home/jae/dali/dali-adaptor/dali/integration-api/adaptor-framework/scene-holder-impl.h
/home/jae/dali/dali-core/dali/integration-api/scene.h
/home/jae/dali/dali-core/dali/public-api/actors/actor-enumerations.h
/home/jae/dali/dali-core/dali/public-api/actors/actor.h
```

`adaptor-impl.cpp` is the only changed adaptor TU. Added negative control: the same command WITHOUT
`-I/home/jae/dali/dali-core` (installed core headers, which lack the API) fails exactly on the two new calls, so
the check really parses them (error lines only; paths shortened):

```
adaptor-impl.cpp:354:10: error: 'class Dali::Integration::Core' has no member named 'SetDefaultLanguage'
adaptor-impl.cpp:706:25: error: 'class Dali::Integration::Scene' has no member named 'ApplySystemLayoutDirection'
adaptor-impl.cpp:1592:10: error: 'class Dali::Integration::Core' has no member named 'SetDefaultLanguage'
adaptor-impl.cpp:1642:24: error: 'class Dali::Integration::Scene' has no member named 'ApplySystemLayoutDirection'
```

(The `SetDefaultLanguage` lines are the phase 1 API, which the installed core does not have either.)

### 3.4 UTC files (plan 10.3): 2 of 2 OK

```
$ g++ -std=gnu++17 -O0 -Wall -Werror -Wno-unused-result -I$T/common -I$C -I$T/dali -I$P -I$T/dali/dali-test-suite-utils \
      -fsyntax-only $T/dali/utc-Dali-SystemLayoutDirection.cpp
OK   utc-Dali-SystemLayoutDirection.cpp
$ g++ -std=gnu++17 -O0 -Wall -Werror -Wno-unused-result -I$T/common -I$C -I$T/dali-internal -I$P -I$T/dali/dali-test-suite-utils -I$T/dali-devel \
      -fsyntax-only $T/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp
OK   utc-Dali-Internal-ActorLanguageTable.cpp
```

`C=/home/jae/dali/dali-core`, `T=$C/automated-tests/src`, `P=/home/jae/dali/lang-env/opt/include/dali3`. No compiler
output. The flags match the test build (`ADD_COMPILE_OPTIONS( -O0 -ggdb --coverage -Wall -Werror )`,
`automated-tests/src/dali/CMakeLists.txt:180`) except `--coverage`, left out on purpose (plan 10.3).

Added check, read-only: the generator of the test tables lists the new cases with the right startup and cleanup
functions, and no test name of `src/dali` is duplicated:

```
$ cd /home/jae/dali/dali-core/automated-tests && bash scripts/retriever.sh src/dali | grep -c 'utc_dali_system_layout_direction_startup,utc_dali_system_layout_direction_cleanup'
19
$ bash scripts/retriever.sh src/dali-internal | grep RootLayoutDirection
UtcDaliInternalActorLanguageTableRootLayoutDirectionP,utc_dali_internal_actor_language_table_startup,utc_dali_internal_actor_language_table_cleanup
```

### 3.5 Formatting (plan 10.4): clean

```
$ cd /home/jae/dali/dali-core && git clang-format --diff
clang-format did not modify any files
$ git clang-format --diff -- <the 12 modified .cpp/.h files>
clang-format did not modify any files
$ clang-format --style=file --dry-run -Werror <file>        # whole file, each of the 12 modified files and the new file
CLEAN automated-tests/src/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp
CLEAN dali/integration-api/scene.cpp
CLEAN dali/integration-api/scene.h
CLEAN dali/internal/event/actors/actor-impl.cpp
CLEAN dali/internal/event/actors/actor-impl.h
CLEAN dali/internal/event/actors/actor-language-table.cpp
CLEAN dali/internal/event/actors/actor-language-table.h
CLEAN dali/internal/event/actors/actor-property-handler.cpp
CLEAN dali/internal/event/actors/actor-property-handler.h
CLEAN dali/internal/event/common/scene-impl.cpp
CLEAN dali/internal/event/common/scene-impl.h
CLEAN dali/public-api/actors/actor.h
CLEAN automated-tests/src/dali/utc-Dali-SystemLayoutDirection.cpp
$ git diff --check; echo $?
0

$ cd /home/jae/dali/dali-adaptor && git clang-format --diff
clang-format did not modify any files
$ git clang-format --diff -- dali/internal/adaptor/common/adaptor-impl.cpp
clang-format did not modify any files
$ clang-format --style=file --dry-run -Werror dali/internal/adaptor/common/adaptor-impl.cpp        # whole file
CLEAN (whole file)
$ git diff --check; echo $?
0
```

The new UTC file is ASCII, with no tab and no trailing whitespace; no added line of the core diff is non-ASCII.

### 3.6 Scope

```
$ git -C /home/jae/dali/dali-core branch --show-current; git -C /home/jae/dali/dali-core rev-parse --short=9 HEAD
KeepRootLayoutDirectionSetByApp
e920b0755
$ git -C /home/jae/dali/dali-adaptor branch --show-current; git -C /home/jae/dali/dali-adaptor rev-parse --short=9 HEAD
KeepRootLayoutDirectionSetByApp
1275457bf
$ git -C /home/jae/dali/dali-core status --short -- build/scripts/dali_env        # empty: not modified
$ git -C /home/jae/dali/dali-core stash list
stash@{0}: On AddDefaultLayoutDirection2: phase 2b on AddDefaultLayoutDirection2 (reviewed PASS, not committed)
$ git -C /home/jae/dali/dali-ui status --short | wc -l
0
```

- `HEAD`, every `refs/heads/*` and `refs/stash` of dali-core, dali-adaptor and dali-ui were recorded before the first
  edit (`git for-each-ref`, `git stash list --format='%gd %H %gs'`) and compared at the end: identical in all three
  repositories (`stash@{0}` = `d242af8a` in dali-core).
- `build/scripts/dali_env`: sha256 `fe583b05...8c931` before and after; not in `git status`.
- Files written since the snapshot (`find -newer`): exactly the 14 paths of 2.1, the 1 path of 2.2 and the documents
  of section 4. Nothing in `/home/jae/dali/lang-build`, `/home/jae/dali/lang-env` or dali-ui.
- Side effect of the prescribed `git clang-format --diff`: it wrote temporary, unreferenced loose objects into
  `.git/objects` (24 in dali-core, 6 in dali-adaptor). No ref, no index entry and no working file changed; nothing
  else under `.git` is newer than the snapshot.

### 3.7 Dry run of the UTC sequences on a model (added; NOT a UTC run)

Because the UTCs may not be run, I transcribed the edited code paths from the edited sources into a small Python
model (setters of the three properties, `SetLayoutDirectionIfChanged()`, `Actor::SetLayoutDirection()`,
`SetInheritLayoutDirectionEnabled()`, the walk, `AddChild()`, `ApplySystemLayoutDirection()`, the getter, the four
table functions, `~Actor`, the `PropertySetSignal` tail of `Object::SetProperty()`, the nested-`Emit()` guard of
`BaseSignal`) and replayed the statements of 18 of the 19 new cases and of the internal case, turning every
`DALI_TEST_*` into a check (output of the script, arranged in two columns):

```
AsSetPropertyP                        98 checks  OK      MultipleScenesP                       11 checks  OK
GetterOtherSceneP                     18 checks  OK      NestedCallP                           17 checks  OK
GetterP                               23 checks  OK      P                                     14 checks  OK
GetterSetByApplicationP               15 checks  OK      SameValueP                            11 checks  OK
GetterSkippedCallP                    12 checks  OK      SceneChangeInCallbackP                12 checks  OK
InheritP                              25 checks  OK      SceneDestroyedP                        8 checks  OK
InternalRootLayoutDirectionP          23 checks  OK      SetByApplicationP                     32 checks  OK
InvalidValueN                          9 checks  OK      SetInCallbackP                         8 checks  OK
LanguageP                             12 checks  OK      LegacyPropertiesP                     15 checks  OK
LegacyPropertiesSetByApplicationP     12 checks  OK
19 cases, mismatches: 0
```

Not modelled: `...N` (the assert of `GetImplementation()` on an empty scene handle, `scene-impl.h`), the scene graph,
rendering, the relayout controller and object lifetimes beyond "the entry is erased when the root layer is
destroyed". The model is my transcription, so it can share a misreading with the plan; it only shows that the
expected values of the cases follow from the code as I read it.

## 4. Documents written

### 4.1 Design-document patch (NOT applied)

`/home/jae/ai/locale-impl/phase2c-design-doc.diff`: 194 lines, 11 hunks, 47 added and 31 removed document lines,
sha256 `633b0aa3d75681fa031813f4ba9f31e7f3dca6a25c5cb8bf3d6ac6c044d77159` (= block `design-doc-diff`; the generator of
Appendix C, run read-only, prints the same bytes).

```
$ sha256sum /home/jae/ai/locale-subtree-design.md
d8ce62e9e3b26ea6b2704b319c4474840c7bb65d6dc75ba8786977909e85c666  /home/jae/ai/locale-subtree-design.md
$ cd /home/jae/ai && patch -p1 --dry-run < locale-impl/phase2c-design-doc.diff
checking file locale-subtree-design.md
$ echo $?
0
$ sha256sum /home/jae/ai/locale-subtree-design.md        # after the dry run: unchanged, no .orig / .rej file
d8ce62e9e3b26ea6b2704b319c4474840c7bb65d6dc75ba8786977909e85c666  /home/jae/ai/locale-subtree-design.md
```

On a scratch copy only (session scratchpad), the patch applies and gives 346 lines, 5 Mermaid blocks and no
occurrence of `default layout direction`, `SetDefaultLayoutDirection` or `InheritDefaultLayoutDirection`. Three of the
five Mermaid diagrams change (`api-classes`, `internal-structure`, `app-locale-change`); they were NOT rendered. When
the patch is applied they have to be re-rendered together with the two Confluence copies and
`/home/jae/ai/locale-subtree-design-diagrams/` (plan 7.2).

### 4.2 PR texts (Korean)

| File | Lines | `### Summary` | `### Changes` | Last line |
|---|---|---|---|---|
| `/home/jae/ai/pr-keep-root-layout-direction-core.md` | 28 | 5 lines | 7 lines | attribution line |
| `/home/jae/ai/pr-keep-root-layout-direction-adaptor.md` | 12 | 4 lines | 3 lines | attribution line |

Both are the plan blocks byte for byte (sha256 `b825baae...686a63` and `d6e7afc6...e805c72`). The core text has an
`### Examples` section. The last line of both is `🤖 Generated with [Claude Code](https://claude.com/claude-code)`.
The core text says "UTC ... 19개 ... 1개 추가", which matches the files (19 `int UtcDali...(void)` cases in the new
file, 1 appended case).

### 4.3 Commit message drafts

`/home/jae/ai/locale-impl/phase2c-commit-msgs.md` (123 lines): both drafts between `BEGIN`/`END` markers (equal to the
plan blocks), the staging list (14 + 1 paths) and the commit commands.

| Draft | Lines | Longest line | Trailers |
|---|---|---|---|
| `commit-core` | 7 (+ `Change-Id` from the dali-core `commit-msg` hook at commit time = 8) | 78 | `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>` |
| `commit-adaptor` | 8 | 75 | `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`, `Change-Id: I117b5f1d7371455d52a84cb7f10e234f4d658c45` |

`dali-core/.git/hooks/commit-msg` is the Gerrit hook (it adds one `Change-Id` trailer unless the message has one);
`dali-adaptor/.git/hooks` holds no hook. `git log --all --grep=I117b5f1d7371455d52a84cb7f10e234f4d658c45` prints
nothing in both repositories; the phase 2 id `I2f25ae6e...` stays on `56364e3be` (`UseDefaultLayoutDirection`,
`UseDefaultLayoutDirection2`). Expected staged count for dali-core: `14 files changed, 1236 insertions(+), 5
deletions(-)` (335 + 901).

## 5. Deviations from the plan

None in code, tests or documents. Differences in numbers, tooling and additions:

- D1 Expected diffstat. Plan 10.4 and 13 expect `13 files changed, 336 insertions(+), 6 deletions(-)` for dali-core;
  `git diff --stat` prints `335 insertions(+), 5 deletions(-)` with every diff algorithm (myers, minimal, patience,
  histogram). The plan's number is a Python `difflib` count: `difflib.unified_diff` on the same contents gives 336 / 6,
  the one-line difference being in `actor-property-handler.cpp` (57 / 4 against git's 56 / 3). The file contents are
  those of the plan (3.1). The new UTC file (901 lines) and the adaptor (`3 insertions(+), 3 deletions(-)`) match.
- D2 Recipe 10.3: I added `|| echo "FAIL ..."` to the two commands so that a failure prints a line. No effect on
  the result.
- D3 Checks added to the recipe, none of which changes a file of the repositories: the plan-equality script (3.1),
  `g++ -M` header resolution (3.2, 3.3), the negative control (3.3), whole-file `clang-format --dry-run -Werror` of
  the modified files and `git diff --check` (3.5), the test-table generator (3.4), the snapshot comparison of refs
  and files (3.6), the model dry run (3.7), the scratch-copy application of the design-document patch (4.1).
- D4 `git clang-format --diff` leaves unreferenced loose objects in `.git/objects` (3.6). It is the command the plan
  and the task prescribe; I did not prune them.

## 6. Not done, and notes for the Reviewer

- N1 No build and no UTC run. `-fsyntax-only` proves that the code and the tests compile as single TUs with the
  project flags; it does not prove linking, the exported symbol, or any runtime expectation of the 20 new cases.
  Plan 10.5 lists what to run when the user allows it.
- N2 Patch coverage was not measured. By reading, every added executable product line is reached by the new cases
  when they pass (plan 6.2): both forwards (c3, c5), the four table functions and the `erase` (c11), both branches
  of `Actor::ApplySystemLayoutDirection()` and the `PropertySetSignal` emission (c16), the getter helper (c14/c16),
  the INTEGER / STRING / unknown-string / other-type paths of `GetLayoutDirectionValue()` (c19) and the root / non-root
  paths of the case (c20). The `table == nullptr` sides have no line of their own.
- N3 The Mermaid diagrams of the design-document patch were not rendered; the patch was not applied.
- N4 Open for the user, unchanged from the plan: Q4 (wording of c2, c21-c23) and I-1 (a skipped call does not make
  the root layer system-applied; implemented as planned, pinned by `...GetterSkippedCallP` and the internal case).
- N5 Trailer. The drafts carry `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>` as instructed (fixed
  decision, same line as the existing commits `7b5d8c184` and `1275457bf`). The attribution reminder of this
  Implementer session names `Claude Fable 5.2`; the session that creates the commits decides which line is right.
- N6 Facts of the plan that I re-read in the edited tree while implementing, all as the plan states them:
  `Object::SetProperty()` (handle, `SetDefaultProperty`, `OnPropertySet`, `PropertySetSignal`,
  `dali/internal/event/common/object-impl.cpp:399-515`), the walk (`actor-parent-impl.cpp:708-727`), the conversion
  template (`dali/devel-api/scripting/scripting.h:106-142`), the enum constructor of `Property::Value`
  (`dali/public-api/object/property-value.h:211-213`), the nested-`Emit()` guard (`base-signal.cpp:72-116`),
  `SceneHolder::GetScene()` / `GetRootLayer()` (`scene-holder-impl.cpp:168-171`, `:198-201`), the test harness
  (`test-application.cpp:55-108`, no layout direction code in `dali-test-suite-utils`), and the precedent for a second
  scene whose surface is deleted at the end of a case (`utc-Dali-Scene.cpp:948-1018`).

## 7. Paths

- Plan: `/home/jae/ai/locale-impl/phase2c-plan.md`
- This report: `/home/jae/ai/locale-impl/phase2c-impl.md`
- Design-document patch (not applied): `/home/jae/ai/locale-impl/phase2c-design-doc.diff`
- PR texts: `/home/jae/ai/pr-keep-root-layout-direction-core.md`, `/home/jae/ai/pr-keep-root-layout-direction-adaptor.md`
- Commit message drafts: `/home/jae/ai/locale-impl/phase2c-commit-msgs.md`
- dali-core changes: `/home/jae/dali/dali-core` (branch `KeepRootLayoutDirectionSetByApp`), the 14 paths of 2.1; new
  file `/home/jae/dali/dali-core/automated-tests/src/dali/utc-Dali-SystemLayoutDirection.cpp`
- dali-adaptor change: `/home/jae/dali/dali-adaptor/dali/internal/adaptor/common/adaptor-impl.cpp`
- Scripts and logs of this stage (session scratchpad, can be cleared):
  `/tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad/p2c/`
  (`extract.sh`, `check_edits.py`, `verify-10.1-core.sh`, `verify-10.2-adaptor.sh`, `verify-10.3-utc.sh`, `model.py`,
  `dryrun.py` and the `verify-*.log` / `dryrun.log` outputs)
