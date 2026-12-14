# Phase 2 implementation report: default layout direction for root layers (Implementer)

Stage: IMPLEMENTER. Plan: `/home/jae/ai/locale-impl/phase2-plan.md`
(sha256 `b3615dd3a29655cc8c0f9c89e7a143a990169d62541353dd7202ce50c4032a27`).

## 0. Result in brief

- The plan is implemented as written. The 12 modified dali-core files and the 2 modified dali-adaptor files are
  byte-identical to "base file + the diff blocks of the plan", and the new UTC file is byte-identical to the plan block.
- All changes are UNCOMMITTED and UNSTAGED in the two working trees. Nothing was committed, staged, stashed or pushed.
- No library was built and no UTC was built or run (open question Q6 is left to the user). Only `-fsyntax-only`
  checks, format checks and scope checks were made; all pass.
- Documents: the design document (20 edits, 312 -> 329 lines), 3 re-rendered diagrams, the 2 Confluence copies,
  2 PR texts and the commit message drafts are written.
- Deviations from the plan: none in code, tests or documents. Section 6 lists two instructed differences
  (commit trailer, pre-generated adaptor `Change-Id`) and one command nuance (`--no-track`).

| Repository | Branch (created and checked out) | Base | Working tree |
|---|---|---|---|
| dali-core `/home/jae/dali/dali-core` | `AddDefaultLayoutDirection` | `origin/devel/master` = `e920b0755` | 12 files modified (+155 / -7), 1 new file (550 lines) |
| dali-adaptor `/home/jae/dali/dali-adaptor` | `UseDefaultLayoutDirection` | `AddActorLanguage` = `1275457bf` | 2 files modified (+6 / -14) |
| dali-ui `/home/jae/dali/dali-ui` | (unchanged, `upstream_devel` `49d7b0a4`) | - | clean |

## 1. Decisions applied

| Question | Decision (main session) | Applied |
|---|---|---|
| Q1 commit trailer | `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>` | commit drafts (section 4.5) |
| Q3 invalid value | `SetDefaultLayoutDirection` ignores anything other than `LEFT_TO_RIGHT` / `RIGHT_TO_LEFT` with `DALI_LOG_ERROR` | as planned (`core-impl.cpp`) |
| Q4 test location | new `automated-tests/src/dali/utc-Dali-DefaultLayoutDirection.cpp` + the internal test | as planned |
| Q5 text | no text / Label change | nothing touched |
| Q2 public doc approval, Q6 build and UTC run | left to the user | no build, no UTC build or run |

## 2. Branches

```
$ cd /home/jae/dali/dali-core && git status --short        # empty before the work
$ git checkout --no-track -b AddDefaultLayoutDirection origin/devel/master
Switched to a new branch 'AddDefaultLayoutDirection'
$ git rev-parse HEAD
e920b07554b1470ee6eb7807e1842e3fa519aff7
$ cd /home/jae/dali/dali-adaptor && git status --short     # empty, on AddActorLanguage
$ git switch -c UseDefaultLayoutDirection
Switched to a new branch 'UseDefaultLayoutDirection'
$ git rev-parse HEAD
1275457bf6d1ee3af51764c9a4de37a89edc202b
```

- Before branching, the base relation of the plan was re-checked: `c49948d74` is an ancestor of
  `origin/devel/master`, and `git diff --stat c49948d74 origin/devel/master` lists only
  `dali/public-api/object/property-key.h`.
- Neither new branch has an upstream configured, like the other local feature branches of both repositories.
- Untouched: dali-core local `devel/master` and `AddActorLanguage` (`c49948d74`); dali-adaptor `AddActorLanguage`
  (`1275457bf`), `AddTranslationApi` (`854cc4504`), `devel/master` (`0f7fefdbc`).

## 3. Code changes

### 3.1 How they were applied and checked against the plan

1. The dry-run artifacts were checked against plan section 13 first:
   `core.diff` `7c55c591...87d254`, `adaptor.diff` `3af5eff1...60856f`, `texts/apply_design.py` `675ff297...5f5907`:
   all three `sha256sum -c` OK.
2. Every labelled block was extracted from the plan with the extraction function of plan section 13
   (`core-patch` 12 blocks, `core-newfile-utc`, `adaptor-patch` 2 blocks, `design-script`, `pr-core`, `pr-adaptor`,
   `commit-core`, `commit-adaptor`).
3. dali-core: `git apply --check` and `git apply` of the scratch `core.diff`. Then, independently of the artifact,
   the 12 `core-patch` blocks of the plan were replayed with `patch -p1` on `git show HEAD:<file>` copies:
   all 12 results are byte-identical (`cmp`) to the working tree files, the set of changed files equals the set of
   the plan, and the new UTC file is byte-identical to the `core-newfile-utc` block.
4. dali-adaptor: the scratch `adaptor.diff` is byte-identical to the concatenated `adaptor-patch` blocks;
   `git apply --check`, `git apply`, and the same replay check: 2 files byte-identical.
5. The applied hunks were read against plan sections 3.1 to 3.7 and 6.2 / 6.3, and the facts they rely on were
   re-read in the tree on the new base (the walk `ActorParentImpl::InheritLayoutDirectionRecursively`, the property
   handler, `Scene::Initialize`, `Layer::NewRoot`, `ThreadLocalStorage::GetActorLanguageTable`, the Core
   constructor and destructor order, the adaptor uses of `mRootLayoutDirection`: 4 uses in `adaptor-impl.cpp`,
   1 declaration, nothing else in the repository).

### 3.2 dali-core (`AddDefaultLayoutDirection`, uncommitted)

```
$ git status --short
 M automated-tests/src/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp
 M automated-tests/src/dali/CMakeLists.txt
 M dali/integration-api/core.cpp
 M dali/integration-api/core.h
 M dali/internal/common/core-impl.cpp
 M dali/internal/common/core-impl.h
 M dali/internal/event/actors/actor-impl.cpp
 M dali/internal/event/actors/actor-impl.h
 M dali/internal/event/actors/actor-language-table.h
 M dali/internal/event/actors/layer-impl.cpp
 M dali/public-api/actors/actor-enumerations.h
 M dali/public-api/actors/actor.h
?? automated-tests/src/dali/utc-Dali-DefaultLayoutDirection.cpp
$ git diff --stat
 .../utc-Dali-Internal-ActorLanguageTable.cpp       | 25 +++++++++++++++++++++
 automated-tests/src/dali/CMakeLists.txt            |  1 +
 dali/integration-api/core.cpp                      |  5 +++++
 dali/integration-api/core.h                        | 17 ++++++++++++++
 dali/internal/common/core-impl.cpp                 | 25 +++++++++++++++++++++
 dali/internal/common/core-impl.h                   |  8 ++++++-
 dali/internal/event/actors/actor-impl.cpp          | 21 +++++++++++++++--
 dali/internal/event/actors/actor-impl.h            | 14 +++++++++++-
 dali/internal/event/actors/actor-language-table.h  | 26 +++++++++++++++++++++-
 dali/internal/event/actors/layer-impl.cpp          |  5 +++++
 dali/public-api/actors/actor-enumerations.h        |  2 +-
 dali/public-api/actors/actor.h                     | 13 ++++++++++-
 12 files changed, 155 insertions(+), 7 deletions(-)
$ wc -l automated-tests/src/dali/utc-Dali-DefaultLayoutDirection.cpp
550 automated-tests/src/dali/utc-Dali-DefaultLayoutDirection.cpp
```

| File | Change |
|---|---|
| `dali/integration-api/core.h`, `core.cpp` | new non-virtual `Integration::Core::SetDefaultLayoutDirection(LayoutDirection::Type)`; include of `actor-enumerations.h` |
| `dali/internal/common/core-impl.h`, `core-impl.cpp` | `Internal::Core::SetDefaultLayoutDirection`: validates, returns early on the same value, stores, applies to the root layer of every Scene over a copy of `mScenes` |
| `dali/internal/event/actors/actor-language-table.h` | `mDefaultLayoutDirection` (initially `LEFT_TO_RIGHT`), inline setter and getter, class doc |
| `dali/internal/event/actors/actor-impl.h`, `actor-impl.cpp` | new public non-virtual `Actor::InheritDefaultLayoutDirection()`; root layer branch in `SetInheritLayoutDirectionEnabled`; two doc lines |
| `dali/internal/event/actors/layer-impl.cpp` | `Layer::NewRoot`: the new root layer starts with the default; two includes |
| `dali/public-api/actors/actor-enumerations.h`, `actor.h` | doc sentences only (`LayoutDirection::INHERIT`, `LAYOUT_DIRECTION`, `SetLayoutDirection`, `GetLayoutDirection`, `GetEffectiveLayoutDirection`, `LayoutDirectionChangedSignal`); no declaration, value or `@SINCE` change |
| `automated-tests/src/dali/CMakeLists.txt` | `utc-Dali-DefaultLayoutDirection.cpp` in `TC_SOURCES` |
| `automated-tests/src/dali/utc-Dali-DefaultLayoutDirection.cpp` (new) | 12 test cases |
| `automated-tests/src/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp` | 1 test case appended |

No friend class, no virtual function, no data member in `Actor` / `Layer`, no new file under `dali/` (no file list
change). The 13 new test case names are unique in `automated-tests/src`, and the new file is registered in the one
place where `utc-Dali-ActorLanguage.cpp` is registered.

### 3.3 dali-adaptor (`UseDefaultLayoutDirection`, uncommitted)

```
$ git status --short
 M dali/internal/adaptor/common/adaptor-impl.cpp
 M dali/internal/adaptor/common/adaptor-impl.h
$ git diff --stat
 dali/internal/adaptor/common/adaptor-impl.cpp | 14 +++-----------
 dali/internal/adaptor/common/adaptor-impl.h   |  6 +++---
 2 files changed, 6 insertions(+), 14 deletions(-)
```

| File | Change |
|---|---|
| `dali/internal/adaptor/common/adaptor-impl.cpp` | `SetRootLayoutDirection`: one call to `mCore->SetDefaultLayoutDirection(...)`; `AddWindow`: the write is removed; `mRootLayoutDirection` removed from the initialiser list |
| `dali/internal/adaptor/common/adaptor-impl.h` | doc of `UpdateLocale` and `SetRootLayoutDirection`; member `mRootLayoutDirection` removed |

After the change `grep -rn "LAYOUT_DIRECTION" dali` finds nothing in dali-adaptor, and `RootLayoutDirection` remains
only in the name `SetRootLayoutDirection` (declaration, definition, two callers).

## 4. Documents

Backups of the previous versions are listed in section 8.

### 4.1 Design document `/home/jae/ai/locale-subtree-design.md`

```
$ python3 -I <apply_design.py> /home/jae/ai/locale-subtree-design.md
edits 20 lines 329
```

The script is the `design-script` block of the plan (sha256 as in plan section 13). It was run on a copy first; the
copy and the final document are byte-identical to the Architect's dry-run copy. Sections changed: 1장, 2장, 3장,
4장, 5.2, 5.4, 6장 (items 1 and 9), 8장. The member visibility symbols added to the 4장 diagram were re-checked in the
code: `SetInheritLayoutDirectionEnabled`, `InheritDefaultLayoutDirection` (`actor-impl.h`, `public:` at :2249),
`AddWindow` (`adaptor-impl.h:249`, `public:` at :182), `SetRootLayoutDirection` (`:461`, `public:` at :405),
`ActorLanguageTable::SetDefaultLayoutDirection` (public) and `mDefaultLayoutDirection` (private).

### 4.2 Diagrams `/home/jae/ai/locale-subtree-design-diagrams/`

Recipe of plan 10.5 (cached `mmdc` 11.15.0, the given puppeteer configuration, PNG with `-b white -w <svg max-width + 40> -s 1.5`).

```
extracted 5
set-view-locale max-width=max-width: 1935.5px -> png width arg 1975
calibration: set-view-locale.png byte-identical to the existing file
calibration: set-view-locale.svg byte-identical to the existing file
api-classes max-width=max-width: 1833.12px -> png width arg 1873
internal-structure max-width=max-width: 2973.08px -> png width arg 3013
app-locale-change max-width=max-width: 2058.5px -> png width arg 2098
```

- Calibration passed: the unchanged `set-view-locale` re-rendered byte-identical (PNG and SVG) to the existing files.
- Exactly three Mermaid sources differ from the previous document (`api-classes`, `internal-structure`,
  `app-locale-change`); their `.svg` and `.png` were replaced. `set-view-locale` and `move-detach-reattach` files are
  untouched (`cmp` with the backup).
- PNG sizes: `api-classes` 2751 x 707, `internal-structure` 4461 x 933, `app-locale-change` 3089 x 1103. The widths
  equal the dry-run widths of the plan (1833, 2973, 2058). The three PNGs were viewed: all boxes, members, relation
  labels and Korean text are drawn and nothing is clipped.
- Reproducibility note: `app-locale-change` (sequence diagram) is byte-identical to the Architect's dry-run render.
  The two class diagrams are not, although their Mermaid sources are identical to the dry run: Mermaid draws the
  class boxes with randomised Bezier control points along the straight border lines. Compared with the dry-run SVGs,
  only 9 (`api-classes`) and 15 (`internal-structure`) `<path>` elements differ, and only in their control points:
  every segment end point is equal, and all other elements, attributes and texts are identical. Class diagram
  renders therefore cannot be compared byte for byte.
- The user has to upload three PNGs to Confluence again: `api-classes.png`, `internal-structure.png`,
  `app-locale-change.png`.

### 4.3 Confluence copies

```
$ cd ~/ai && python3 -I ~/ai/locale-subtree-review/evidence/scripts/confluence-md.py locale-subtree-design.md locale-subtree-design-confluence.md && python3 -I ~/ai/locale-subtree-review/evidence/scripts/confluence-wiki.py locale-subtree-design-confluence.md locale-subtree-design-confluence-wiki.txt
title: View 서브트리 단위 Language 설계
images 5
  329 locale-subtree-design.md
  331 locale-subtree-design-confluence.md
  188 locale-subtree-design-confluence-wiki.txt
  848 total
```

`images 5` as expected; 331 and 188 lines as in the dry run; both files are byte-identical to the dry-run copies.

### 4.4 PR texts

- `/home/jae/ai/pr-default-layout-direction-core.md`: Summary 6 lines, Changes 7 lines, Examples 10 lines
  (a code block of 8 lines and its two fence lines).
- `/home/jae/ai/pr-default-layout-direction-adaptor.md`: Summary 5 lines, Changes 4 lines.
- Both are the `pr-core` / `pr-adaptor` blocks of the plan byte for byte, in Korean, and end with the line
  `🤖 Generated with [Claude Code](https://claude.com/claude-code)`. Neither file existed before.

### 4.5 Commit message drafts `/home/jae/ai/locale-impl/phase2-commit-msgs.md`

- dali-core: 7 lines (title, blank, 3 body lines, blank, trailer). The `commit-msg` hook of dali-core adds the
  `Change-Id` at commit time, which makes 8.
- dali-adaptor: 8 lines, with the pre-generated `Change-Id: I2f25ae6edc829b30b802ea7db344963068e05c48`.
  Generated with `cd /home/jae/dali/dali-adaptor && sh /home/jae/dali/dali-core/.git/hooks/commit-msg <message file>`
  (exit 0; the script only reads the repository). The id is not used by any commit of dali-adaptor or dali-core
  (`git log --all --grep`), and differs from the id of `1275457bf` and from the Architect's dry-run id.
- Titles and bodies are the `commit-core` / `commit-adaptor` blocks of the plan; the trailer is the Q1 decision.
- The file also lists the explicit paths to stage (13 in dali-core, 2 in dali-adaptor).

## 5. Verification (plan section 10)

No build, no UTC run. Tools: g++ 15.2.0, clang-format 21.1.8, git 2.51.0.

### 5.1 dali-core, single TU `-fsyntax-only` with the real flags (plan 10.1)

The ten TUs of the plan (the four changed `.cpp` files and six TUs that use the changed headers):

```
DEFS=-DDEBUG_ENABLED -DPIC -DSTDC_HEADERS -Ddali3_core_EXPORTS
INCS=-I/home/jae/dali/dali-core -I//include -I/home/jae/dali/lang-env/opt/include/dali3
FLAGS=-g -O0 -g -std=gnu++17 -fPIC -Werror=shadow -Wnon-virtual-dtor -Woverloaded-virtual -Wold-style-cast -Werror -Wall -Wextra -Wno-unused-parameter -Wfloat-equal -Wno-class-memaccess -Wno-cast-function-type -Wno-unused-result
OK   dali/integration-api/core.cpp (3 s)
OK   dali/internal/common/core-impl.cpp (5 s)
OK   dali/internal/event/actors/actor-impl.cpp (3 s)
OK   dali/internal/event/actors/layer-impl.cpp (4 s)
OK   dali/internal/event/actors/actor-language-table.cpp (4 s)
OK   dali/internal/event/common/thread-local-storage.cpp (3 s)
OK   dali/internal/event/common/scene-impl.cpp (5 s)
OK   dali/internal/event/actors/actor-parent-impl.cpp (3 s)
OK   dali/internal/event/actors/actor-property-handler.cpp (4 s)
OK   dali/public-api/actors/actor.cpp (4 s)
```

Extra, beyond the plan: each changed header compiled alone, and the remaining TUs that include `core.h`,
`core-impl.h` or `actor-language-table.h` directly (plus `scene-graph-scene.cpp`, whose header includes `core.h`):

```
OK   standalone dali/integration-api/core.h
OK   standalone dali/internal/common/core-impl.h
OK   standalone dali/internal/event/actors/actor-language-table.h
OK   standalone dali/internal/event/actors/actor-impl.h
OK   standalone dali/public-api/actors/actor-enumerations.h
OK   standalone dali/public-api/actors/actor.h
OK   dali/devel-api/common/stage.cpp (3 s)
OK   dali/internal/event/events/event-processor.cpp (3 s)
OK   dali/internal/render/common/render-manager.cpp (3 s)
OK   dali/internal/update/manager/update-manager.cpp (4 s)
OK   dali/internal/update/common/scene-graph-scene.cpp (3 s)
```

### 5.2 dali-adaptor, single TU against the edited core SOURCE headers (plan 10.2)

```
first include dirs: -I/home/jae/dali/dali-adaptor -I/home/jae/dali/dali-core -I/home/jae/dali/lang-env/opt/include/dali3 -I//include
OK   dali/internal/adaptor/common/adaptor-impl.cpp (11 s)
OK   dali/internal/adaptor/common/adaptor.cpp (9 s)
```

Extra: the other TUs that include `<dali/integration-api/core.h>` directly, and one TU behind
`combined-update-render-controller.h`:

```
OK   dali/internal/system/common/update-status-logger.cpp (9 s)
OK   dali/internal/window-system/common/window-impl.cpp (10 s)
OK   dali/internal/window-system/gl-window/gl-window-impl.cpp (11 s)
OK   dali/internal/adaptor/common/combined-update-render-controller.cpp (11 s)
```

Negative control (same script without the core source directory, so the installed prefix headers are used):
`adaptor-impl.cpp` FAILS with `'class Dali::Integration::Core' has no member named 'SetDefaultLayoutDirection'`
(and `'SetDefaultLanguage'`, see note N1). This confirms that the checks above saw the edited core headers and
that the adaptor change needs the core change.

### 5.3 UTC files, `-fsyntax-only` with `-Wall -Werror` (plan 10.3)

```
OK   utc-Dali-DefaultLayoutDirection.cpp (3 s)
OK   utc-Dali-Internal-ActorLanguageTable.cpp (5 s)
```

### 5.4 Formatting (plan 10.4)

dali-core:

```
$ clang-format --version
clang-format version 21.1.8
$ git clang-format --diff   (all modified tracked files)
clang-format did not modify any files
exit=0
$ git clang-format --diff -- <12 changed files + new file>
clang-format did not modify any files
exit=0
$ clang-format --style=file --dry-run -Werror <new untracked UTC file>
exit=0
$ clang-format --style=file <new file> | diff - <new file>
exit=0
```

`git clang-format` looks only at tracked files, so the new untracked file was checked as a whole file with
`clang-format --dry-run -Werror` (and by diffing the formatted output: no difference).

dali-adaptor:

```
$ git clang-format --diff   (all modified tracked files)
clang-format did not modify any files
exit=0
$ git clang-format --diff -- dali/internal/adaptor/common/adaptor-impl.cpp dali/internal/adaptor/common/adaptor-impl.h
clang-format did not modify any files
exit=0
```

Extra: formatting each changed `.h` / `.cpp` file as a whole gives 0 differing lines before and after the edit
in both repositories. `git diff --check` is clean in both repositories; the new file has no tab and no trailing space.

### 5.5 Scope

```
===== dali-core =====
$ git branch --show-current; git rev-parse HEAD
AddDefaultLayoutDirection
e920b07554b1470ee6eb7807e1842e3fa519aff7
$ git status --short
 M automated-tests/src/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp
 M automated-tests/src/dali/CMakeLists.txt
 M dali/integration-api/core.cpp
 M dali/integration-api/core.h
 M dali/internal/common/core-impl.cpp
 M dali/internal/common/core-impl.h
 M dali/internal/event/actors/actor-impl.cpp
 M dali/internal/event/actors/actor-impl.h
 M dali/internal/event/actors/actor-language-table.h
 M dali/internal/event/actors/layer-impl.cpp
 M dali/public-api/actors/actor-enumerations.h
 M dali/public-api/actors/actor.h
?? automated-tests/src/dali/utc-Dali-DefaultLayoutDirection.cpp
$ git diff --stat
 .../utc-Dali-Internal-ActorLanguageTable.cpp       | 25 +++++++++++++++++++++
 automated-tests/src/dali/CMakeLists.txt            |  1 +
 dali/integration-api/core.cpp                      |  5 +++++
 dali/integration-api/core.h                        | 17 ++++++++++++++
 dali/internal/common/core-impl.cpp                 | 25 +++++++++++++++++++++
 dali/internal/common/core-impl.h                   |  8 ++++++-
 dali/internal/event/actors/actor-impl.cpp          | 21 +++++++++++++++--
 dali/internal/event/actors/actor-impl.h            | 14 +++++++++++-
 dali/internal/event/actors/actor-language-table.h  | 26 +++++++++++++++++++++-
 dali/internal/event/actors/layer-impl.cpp          |  5 +++++
 dali/public-api/actors/actor-enumerations.h        |  2 +-
 dali/public-api/actors/actor.h                     | 13 ++++++++++-
 12 files changed, 155 insertions(+), 7 deletions(-)
$ git diff --cached --stat   (must be empty: nothing staged)
$ wc -l <new file>
550 automated-tests/src/dali/utc-Dali-DefaultLayoutDirection.cpp
$ git status --short -- build/scripts/dali_env   (must be empty)
$ git diff --quiet HEAD -- build/scripts/dali_env; echo $?
0
$ git ls-files -v build/scripts/dali_env
H build/scripts/dali_env
$ git rev-parse devel/master AddActorLanguage origin/devel/master
c49948d74d4aa54facdcbcd3a92b579e32752814
c49948d74d4aa54facdcbcd3a92b579e32752814
e920b07554b1470ee6eb7807e1842e3fa519aff7
$ git stash list | wc -l
0
$ git log --oneline -1
e920b0755 Merge "Make Property::Key::Type as enum-class" into devel/master

===== dali-adaptor =====
$ git branch --show-current; git rev-parse HEAD
UseDefaultLayoutDirection
1275457bf6d1ee3af51764c9a4de37a89edc202b
$ git status --short
 M dali/internal/adaptor/common/adaptor-impl.cpp
 M dali/internal/adaptor/common/adaptor-impl.h
$ git diff --stat
 dali/internal/adaptor/common/adaptor-impl.cpp | 14 +++-----------
 dali/internal/adaptor/common/adaptor-impl.h   |  6 +++---
 2 files changed, 6 insertions(+), 14 deletions(-)
$ git diff --cached --stat   (must be empty: nothing staged)
$ git rev-parse AddActorLanguage AddTranslationApi devel/master
1275457bf6d1ee3af51764c9a4de37a89edc202b
854cc4504a5e2f7aa5b767c974973714a3606d57
0f7fefdbcb160ac4d5c042358423df0a23a23376
$ git log --oneline -1
1275457bf Support actor language in the adaptor

===== dali-ui =====
$ git branch --show-current; git rev-parse --short HEAD; git status --short
upstream_devel
49d7b0a4
```

- dali-core: exactly the 12 files of plan 1.2 as ` M` and the new UTC file as `??`; `12 files changed, 155
  insertions(+), 7 deletions(-)` as the plan expects. dali-adaptor: exactly the 2 files of plan 1.3; `2 files changed,
  6 insertions(+), 14 deletions(-)` as expected.
- `build/scripts/dali_env` is untouched: not in `git status`, `git diff --quiet HEAD` returns 0, and
  `git hash-object` equals `git rev-parse HEAD:build/scripts/dali_env` (`9ebadaea6a7eb3695fbba1a5a613e6d2d66ef8e9`).
- Nothing is staged in either repository; no stash; dali-ui is clean and unchanged.

Fingerprints of the working trees, to detect later changes:

```
$ (dali-core) git diff | sha256sum
5326410d7f6f659caa7acf70c58657362d08b54b1bff520295a289e6d01e0ced  -
$ (dali-core) sha256sum automated-tests/src/dali/utc-Dali-DefaultLayoutDirection.cpp
5d46b5b3a605ef6d9f9133c1f53341ab46b60eb45e2632648abfffcd8f371a16  automated-tests/src/dali/utc-Dali-DefaultLayoutDirection.cpp
$ (dali-adaptor) git diff | sha256sum
b155b8d0afe54a73d128817722b4fa2299b10d0aa9d06c63f73bbfe50df040bf  -
```

## 6. Deviations from the plan

Code, tests, design document, Confluence copies, PR texts: none (byte-identical to the plan blocks or to the
output of the plan's script).

Differences that follow the brief of the main session instead of the plan text:

1. Commit trailer. The plan proposed `Claude Fable 5.2` and listed it as Q1; the drafts use
   `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>` as decided for Q1.
2. `Change-Id` of the adaptor commit. Plan 7.5 generates it at commit time; the brief asked for a pre-generated id
   in the draft. It was generated now with the command of plan 7.5 and is unique. It can be regenerated at commit
   time with the same command if preferred (remove the `Change-Id` line from the message first).

Command nuance:

3. The core branch was created with `git checkout --no-track -b AddDefaultLayoutDirection origin/devel/master`,
   which is step 11.1 of the plan (`git switch --no-track -c ...`). The brief's command without `--no-track` would
   also have set `origin/devel/master` as upstream. Result as planned: no upstream, like the other local feature
   branches. `git branch --set-upstream-to=origin/devel/master AddDefaultLayoutDirection` adds it if wanted.

Additions that change nothing in the result: the extra syntax checks of 5.1 / 5.2, the negative control, the
whole-file format comparison, and a backup of the whole diagram directory instead of only the three changed diagrams.

## 7. Notes for the Reviewer and the main session

- N1 Installed prefix. `/home/jae/dali/lang-env/opt/include/dali3/dali/integration-api/core.h` (dated Dec 8) still
  declares `NotifyApplicationLanguageChanged`, the name used before `SetDefaultLanguage`. The prefix is therefore
  older than the phase-1 commits. For Q6 the core has to be rebuilt and installed into the prefix before the adaptor
  or either UTC suite can be built. Every syntax check here resolved `<dali/...>` to the core source tree, which is
  listed before the prefix.
- N2 Runtime behaviour is not verified. The new UTCs and the internal test were syntax-checked only; plan 6.4 gives
  the reasoning per test. While reading the tests against the code I found nothing that contradicts it: the property
  setter compares with the SET value (`actor-property-handler.cpp:563-571`), the legacy setter clears the inherit bit
  (`:574-584`), a child inherits at `Add` (`actor-parent-impl.cpp:136`), every actor already gets a
  `RelayoutRequest()` when it is connected to the scene graph (`Actor::ConnectToSceneGraph`), a destroyed root layer
  leaves the relayout list through `ObjectDestroyedSignal` (`relayout-controller-impl.cpp:423-426`), and
  `DALI_LOG_ERROR` only prints in the test harness (`test-application.cpp`).
- N3 PR text, core Summary, fourth bullet: "이 API를 부르지 않으면 root layer의 방향은 지금과 같습니다" holds for root layers
  that are never set back to `INHERIT`. A root layer that is set and then set back to `INHERIT` returns to
  `LEFT_TO_RIGHT` at once also without the API call (finding F2 of the plan); the third bullet states that rule.
  The text was kept as planned.
- N4 Class diagram renders are not byte-reproducible (4.2). The calibration with the sequence diagram is.
- N5 Trailer. The attribution rule given to this Implementer session names `Claude Fable 5.2`. The drafts carry the
  Opus 5.5 line because the main session decided Q1 and creates the commits; whoever commits decides the final line.
- N6 Still open for the user: Q2 (public doc sentences, including the `LayoutDirectionChangedSignal` line), Q6
  (build and UTC run), and the upload of the three PNGs.

## 8. Backups and scratch files

Backup of the documents as they were before this stage (session scratchpad; it can be cleared):
`/tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad/phase2-impl-backup/`

| Backup file | Original |
|---|---|
| `locale-subtree-design.md` (312 lines) | `/home/jae/ai/locale-subtree-design.md` |
| `locale-subtree-design-confluence.md`, `locale-subtree-design-confluence-wiki.txt` | `/home/jae/ai/` |
| `locale-subtree-design-diagrams/` (all 10 files) | `/home/jae/ai/locale-subtree-design-diagrams/` |
| `SHA256SUMS` | checksums of the 13 backed-up files, verified after the copy |

The PR texts, the commit message drafts and this report did not exist before, so they have no backup.
To restore the documents: `cp -p` the three files to `/home/jae/ai/` and the six changed diagram files to
`/home/jae/ai/locale-subtree-design-diagrams/`.

Scratch directory of this stage: `/tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad/phase2-impl/`
(`plan-extract/` blocks extracted from the plan, `check_core.sh`, `check_adaptor.sh`, `check_utc.sh`, `render.sh`,
`logs/` all outputs quoted above, `diagrams/` renders, `texts/` commit message files).

## 9. Not done

- No build of dali-core or dali-adaptor, no UTC build, no UTC run.
- No commit, no staging, no push, no stash. The commits are made by the main session after the user approves.
- No change in dali-ui, dali-toolkit, text / Label logic, `AddActorLanguage`, `AddTranslationApi`, local
  `devel/master` or `build/scripts/dali_env`.
