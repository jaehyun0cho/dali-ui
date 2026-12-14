# Phase 2b implementation report: root layers report LTR/RTL and are notified as before (Implementer)

Stage: IMPLEMENTER. Plan: `/home/jae/ai/locale-impl/phase2b-plan.md`
(sha256 `18aee7263b8a17afc15f27f75a1574fe770698c8bca7b743ee20313b1e89c3f3`, unchanged at the end of this stage).

## 0. Result in brief

- The plan is implemented as written. The 15 exact edits (e1 to e15) were applied with the plan's own script
  (`edits 15 files 9`); the 8 product files are byte-identical to "file at `7b5d8c184` + the edit blocks", and the
  UTC file is byte-identical to the `core-utc-file` block (12 -> 16 cases).
- dali-core: branch `AddDefaultLayoutDirection2` (from `AddDefaultLayoutDirection` = `7b5d8c184`), 9 files modified,
  everything UNCOMMITTED and UNSTAGED. dali-adaptor: branch `UseDefaultLayoutDirection2` (from
  `UseDefaultLayoutDirection` = `56364e3be`), no file change. dali-ui: untouched.
- No library was built and no UTC was built or run (user: no build). Only `-fsyntax-only` checks, format checks and
  scope checks were made; all pass. Runtime behaviour is therefore NOT verified (section 7, N1).
- Documents written, nothing applied to the design document: the design-document patch, the two v2 PR texts and the
  commit message drafts.
- Deviations from the plan: none in code, tests or documents. Section 6 lists one instructed difference (commit
  trailer) and the additions that change nothing in the result.

| Repository | Branch (created and checked out) | Base | Working tree |
|---|---|---|---|
| dali-core `/home/jae/dali/dali-core` | `AddDefaultLayoutDirection2` | `AddDefaultLayoutDirection` = `7b5d8c184` | 9 files modified (+373 / -106), uncommitted, unstaged |
| dali-adaptor `/home/jae/dali/dali-adaptor` | `UseDefaultLayoutDirection2` | `UseDefaultLayoutDirection` = `56364e3be` | clean (message draft only) |
| dali-ui `/home/jae/dali/dali-ui` | (unchanged, `upstream_devel` `49d7b0a4`) | - | clean |

## 1. Decisions applied

| Question | Decision (main session) | Applied |
|---|---|---|
| Q1 `INHERIT` on a root layer | parity: no change at once; the root layer follows from the next `SetDefaultLayoutDirection()` call (phase 2's immediate pull is reverted) | as planned (e4, e7) |
| Q2 core history | delta on top of phase 2 on `AddDefaultLayoutDirection2`, left uncommitted; commit message drafted | working tree only; draft `commit-core-delta` |
| Q2 trailer | every trailer is `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>` | all three drafts (section 4.3) |
| Q3 public doc approval | the user's | not decided here; the four public doc places are in section 3.3 |
| Q4 build and UTC run | no library build, no UTC build or run | none made |

## 2. Branches

```
$ git -C /home/jae/dali/dali-core status --short        # empty before the work
$ git -C /home/jae/dali/dali-adaptor status --short     # empty before the work
$ git -C /home/jae/dali/dali-core rev-parse AddDefaultLayoutDirection
7b5d8c184f26956374a3eec06c9e89847b32777d
$ git -C /home/jae/dali/dali-adaptor rev-parse UseDefaultLayoutDirection
56364e3bec0f70a8db674cfdde2881273629bbde

$ cd /home/jae/dali/dali-core && git switch --no-track -c AddDefaultLayoutDirection2 AddDefaultLayoutDirection
Switched to a new branch 'AddDefaultLayoutDirection2'
$ git branch --show-current; git rev-parse HEAD
AddDefaultLayoutDirection2
7b5d8c184f26956374a3eec06c9e89847b32777d
$ git rev-parse --abbrev-ref --symbolic-full-name @{u}
fatal: no upstream configured for branch 'AddDefaultLayoutDirection2'

$ cd /home/jae/dali/dali-adaptor && git switch --no-track -c UseDefaultLayoutDirection2 UseDefaultLayoutDirection
Switched to a new branch 'UseDefaultLayoutDirection2'
$ git branch --show-current; git rev-parse HEAD
UseDefaultLayoutDirection2
56364e3bec0f70a8db674cfdde2881273629bbde
$ git rev-parse --abbrev-ref --symbolic-full-name @{u}
fatal: no upstream configured for branch 'UseDefaultLayoutDirection2'
```

- Neither new branch has an upstream, like the other local feature branches.
- Untouched: dali-core `AddDefaultLayoutDirection` (`7b5d8c184`), `AddActorLanguage` and local `devel/master`
  (`c49948d74`), `origin/devel/master` (`e920b0755`); dali-adaptor `UseDefaultLayoutDirection` (`56364e3be`),
  `AddActorLanguage` (`1275457bf`), `AddTranslationApi` (`854cc4504`), `devel/master` (`0f7fefdbc`). The reflog of
  each repository shows one new entry, the checkout of the new branch (section 5.6).

## 3. Code changes

### 3.1 How they were applied and checked against the plan

1. Before the edits, the code that the plan cites was re-read in the tree at `7b5d8c184`: the getter and the
   declarations (`dali/internal/event/actors/actor-impl.h:2268-2312`, bit fields `:2663-2694`),
   `Actor::SetLayoutDirection` / `SetInheritLayoutDirectionEnabled` / `InheritDefaultLayoutDirection`
   (`actor-impl.cpp:2050-2098`), the property setter and getters (`actor-property-handler.cpp:563-590`,
   `:1507-1524`), `Core::SetDefaultLayoutDirection` (`dali/internal/common/core-impl.cpp:378-401`), the walk
   (`actor-parent-impl.cpp:708-727`), the tail of `Object::SetProperty` (`object-impl.cpp:505-514`),
   `OnPropertySet` (`object-impl.h:493-495`), `PropertySetSignalType` (`dali/public-api/object/handle.h:79`),
   `Scripting::GetEnumerationProperty` (`dali/devel-api/scripting/scripting.h:106-142`), the nested-emission guard
   (`dali/public-api/signals/base-signal.cpp:72-117`, `:406-413`). All match the plan's facts F1 to F9.
2. The labelled blocks were extracted from the plan with the extraction function of plan section 12 (`apply-core`,
   `design-script`, `core-utc-file`, `pr-core-v2`, `pr-adaptor-v2`, the three `commit-*` blocks; each label occurs
   exactly once, and there are 15 `edit:` blocks).
3. The edits were applied with the plan's script:

```
$ python3 -I apply_core.py /home/jae/ai/locale-impl/phase2b-plan.md /home/jae/dali/dali-core
edits 15 files 9
```

4. Independent check (`check_applied.py`, read-only): for every edit the `after` block occurs exactly once in the
   working tree file; undoing the 15 edits in reverse order gives the files at `7b5d8c184` byte for byte; the UTC
   file equals the `core-utc-file` block.

```
e1   dali/internal/event/actors/actor-impl.h                      after-block occurrences: 1 (lines -14 +17)
e2   dali/internal/event/actors/actor-impl.h                      after-block occurrences: 1 (lines -22 +28)
e3   dali/internal/event/actors/actor-impl.h                      after-block occurrences: 1 (lines -1 +1)
e4   dali/internal/event/actors/actor-impl.cpp                    after-block occurrences: 1 (lines -12 +4)
e5   dali/internal/event/actors/actor-impl.cpp                    after-block occurrences: 1 (lines -10 +27)
e6   dali/internal/event/actors/actor-property-handler.cpp        after-block occurrences: 1 (lines -1 +3)
e7   dali/internal/common/core-impl.cpp                           after-block occurrences: 1 (lines -19 +18)
e8   dali/integration-api/core.h                                  after-block occurrences: 1 (lines -6 +9)
e9   dali/internal/event/actors/actor-language-table.h            after-block occurrences: 1 (lines -2 +2)
e10  dali/public-api/actors/actor.h                               after-block occurrences: 1 (lines -4 +6)
e11  dali/public-api/actors/actor.h                               after-block occurrences: 1 (lines -1 +1)
e12  dali/public-api/actors/actor.h                               after-block occurrences: 1 (lines -2 +2)
e13  dali/public-api/actors/actor.h                               after-block occurrences: 1 (lines -2 +1)
e14  dali/public-api/actors/actor.h                               after-block occurrences: 1 (lines -6 +3)
e15  dali/public-api/actors/actor-enumerations.h                  after-block occurrences: 1 (lines -1 +1)
undo == base (7b5d8c184): True  <file>      (8 lines, one per product file, all True)
UTC file == core-utc-file block: True
files with edits: 8
ALL OK
```

5. After the edits: `InheritDefaultLayoutDirection` no longer occurs in `dali/` or `automated-tests/`;
   `ApplyDefaultLayoutDirection` has one caller (`dali/internal/common/core-impl.cpp:398`); the callers of
   `Internal::Actor::GetLayoutDirection()` are the property getter (`actor-property-handler.cpp:1511`) and the
   public getter (`dali/public-api/actors/actor.cpp:707`), as plan F2 says. The whole product diff was read against
   plan sections 5.1 to 5.8.

### 3.2 dali-core (`AddDefaultLayoutDirection2`, uncommitted, unstaged)

```
$ git status --short
 M automated-tests/src/dali/utc-Dali-DefaultLayoutDirection.cpp
 M dali/integration-api/core.h
 M dali/internal/common/core-impl.cpp
 M dali/internal/event/actors/actor-impl.cpp
 M dali/internal/event/actors/actor-impl.h
 M dali/internal/event/actors/actor-language-table.h
 M dali/internal/event/actors/actor-property-handler.cpp
 M dali/public-api/actors/actor-enumerations.h
 M dali/public-api/actors/actor.h
$ git diff --stat
 .../src/dali/utc-Dali-DefaultLayoutDirection.cpp   | 357 +++++++++++++++++----
 dali/integration-api/core.h                        |  13 +-
 dali/internal/common/core-impl.cpp                 |  11 +-
 dali/internal/event/actors/actor-impl.cpp          |  39 ++-
 dali/internal/event/actors/actor-impl.h            |  29 +-
 dali/internal/event/actors/actor-language-table.h  |   4 +-
 .../event/actors/actor-property-handler.cpp        |   4 +-
 dali/public-api/actors/actor-enumerations.h        |   2 +-
 dali/public-api/actors/actor.h                     |  20 +-
 9 files changed, 373 insertions(+), 106 deletions(-)
$ git diff --numstat
302	55	automated-tests/src/dali/utc-Dali-DefaultLayoutDirection.cpp
8	5	dali/integration-api/core.h
5	6	dali/internal/common/core-impl.cpp
24	15	dali/internal/event/actors/actor-impl.cpp
19	10	dali/internal/event/actors/actor-impl.h
2	2	dali/internal/event/actors/actor-language-table.h
3	1	dali/internal/event/actors/actor-property-handler.cpp
1	1	dali/public-api/actors/actor-enumerations.h
9	11	dali/public-api/actors/actor.h
```

| File | Edit | Change |
|---|---|---|
| `dali/internal/event/actors/actor-impl.h` | e1, e2, e3 | `GetLayoutDirection()` returns `mLayoutDirection` for a root layer (`(mInheritLayoutDirection && !mIsRoot) ? INHERIT : mLayoutDirection`); `ApplyDefaultLayoutDirection(LayoutDirection::Type)` replaces `InheritDefaultLayoutDirection()`; docs of `SetLayoutDirection`, `SetInheritLayoutDirectionEnabled`, `IsInheritLayoutDirectionEnabled`, `mInheritLayoutDirection` |
| `dali/internal/event/actors/actor-impl.cpp` | e4, e5 | `SetInheritLayoutDirectionEnabled`: upstream body restored (no pull for a root layer); new `Actor::ApplyDefaultLayoutDirection`: returns for an app-set root layer, walks only if the direction differs, then `OnPropertySet()` + `PropertySetSignal` if the root layer still follows |
| `dali/internal/event/actors/actor-property-handler.cpp` | e6 | `LAYOUT_DIRECTION` setter compares with the internal set state, not with the getter |
| `dali/internal/common/core-impl.cpp` | e7 | `Core::SetDefaultLayoutDirection`: no early return on an unchanged value (validation kept); calls `ApplyDefaultLayoutDirection(<stored value, read per root layer>)` |
| `dali/integration-api/core.h` | e8 | doc of `SetDefaultLayoutDirection` |
| `dali/internal/event/actors/actor-language-table.h` | e9 | class doc |
| `dali/public-api/actors/actor.h` | e10 to e14 | docs only: `LAYOUT_DIRECTION`, `SetLayoutDirection()`, `GetLayoutDirection()` reworded; the phase-2 sentences of `GetEffectiveLayoutDirection()` and `LayoutDirectionChangedSignal()` removed |
| `dali/public-api/actors/actor-enumerations.h` | e15 | doc of `LayoutDirection::INHERIT` ("uses" -> "follows") |
| `automated-tests/src/dali/utc-Dali-DefaultLayoutDirection.cpp` | file replaced | 12 -> 16 cases (797 lines); new: `...PropertySetSignalP`, `...SetInCallbackP`, `...NestedCallP`, `UtcDaliActorGetLayoutDirectionRootLayerP` |

No friend class, no virtual function, no data member, no new file, no `CMakeLists.txt` change. Not changed, as
planned: `dali/integration-api/core.cpp`, `dali/internal/common/core-impl.h`, `layer-impl.cpp`,
`actor-parent-impl.cpp`, `dali/public-api/actors/actor.cpp`, `object-impl.cpp/.h`,
`automated-tests/src/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp`.

### 3.3 Public docs against the upstream base `e920b0755` (what the core owner sees)

```
$ git diff e920b0755 --stat -- dali/public-api
 dali/public-api/actors/actor-enumerations.h | 2 +-
 dali/public-api/actors/actor.h              | 9 +++++++++
 2 files changed, 10 insertions(+), 1 deletion(-)
$ git diff e920b0755 -- dali/public-api/actors/actor.h | grep -c "^@@"
3
```

Four places, doc sentences only (no declaration, value or `@SINCE` change): `LayoutDirection::INHERIT`,
`Actor::Property::LAYOUT_DIRECTION` (second `@note`), `Actor::SetLayoutDirection()` (`@note`),
`Actor::GetLayoutDirection()` (`@return`). `GetEffectiveLayoutDirection()` and `LayoutDirectionChangedSignal()`
equal the upstream text again.

### 3.4 dali-adaptor (`UseDefaultLayoutDirection2`)

No file change. The docs and the comment of `56364e3be` were re-read and stay true for phase 2b
(`dali/internal/adaptor/common/adaptor-impl.h:324`, `:457-458`, `adaptor-impl.cpp:1634`). Only the commit message is
to be replaced (section 4.3).

## 4. Documents (nothing was applied to the design document)

### 4.1 Design-document patch `/home/jae/ai/locale-impl/phase2b-design-doc.diff`

Generated with the `design-script` block of the plan on a COPY, then `diff -u`. Korean text, 16 lines replaced in
9 hunks (lines 18, 45, 46, 106, 129, 130, 177, 250, 289 to 293, 305, 320, 321), no line added or removed.

```
$ sha256sum /home/jae/ai/locale-subtree-design.md   (before)
d8ce62e9e3b26ea6b2704b319c4474840c7bb65d6dc75ba8786977909e85c666  /home/jae/ai/locale-subtree-design.md
$ python3 -I design_edit.py /home/jae/ai/locale-subtree-design.md <scratch>/design/locale-subtree-design.md
edits 16 lines 330
$ diff -u --label a/locale-subtree-design.md --label b/locale-subtree-design.md <original> <copy> > /home/jae/ai/locale-impl/phase2b-design-doc.diff
exit=1 (1 = differences, expected)
$ (cd /home/jae/ai && patch -p1 --dry-run < locale-impl/phase2b-design-doc.diff)
checking file locale-subtree-design.md
exit=0
$ (copy of the original in <scratch>/design/apply-test) patch -p1 < /home/jae/ai/locale-impl/phase2b-design-doc.diff
patching file locale-subtree-design.md
exit=0
$ cmp <patched copy> <output of design_edit.py>
byte-identical
$ git apply --check --unsafe-paths --directory=<clean second copy> -p1 phase2b-design-doc.diff   (outside a repository)
exit=0
$ same on the already patched copy   (control: must fail)
error: patch failed: <scratch>/design/apply-test/locale-subtree-design.md:15
exit=1
$ sha256sum /home/jae/ai/locale-subtree-design.md   (after: unchanged)
d8ce62e9e3b26ea6b2704b319c4474840c7bb65d6dc75ba8786977909e85c666  /home/jae/ai/locale-subtree-design.md
```

- Patch: 97 lines, 16 removed and 16 added lines, sha256 `e2b07af0c3fdccf6a0e93717547e492f3c8190eea119165be3aa58f635650f3b`.
- To apply later: `cd /home/jae/ai && patch -p1 < locale-impl/phase2b-design-doc.diff`. Then re-render the
  `internal-structure` and `app-locale-change` diagrams, regenerate the two Confluence copies and upload the two
  PNGs again (plan 8.3). The design document, its Confluence copies and the diagram directory were not touched
  (modification times unchanged, section 5.6).
- The added sentences were read against the code after the edits (getter, setter comparison, every call applied
  and notified, `INHERIT` taking effect at the next call, the legacy flag as the only visible "follows" state).

### 4.2 PR texts (v2; the phase-2 texts are unchanged)

- `/home/jae/ai/pr-default-layout-direction-core-v2.md`: Summary 7 lines, Changes 8 lines, Examples 10 lines
  (a code block of 8 lines and its two fence lines).
- `/home/jae/ai/pr-default-layout-direction-adaptor-v2.md`: Summary 6 lines, Changes 4 lines.
- Both are the `pr-core-v2` / `pr-adaptor-v2` blocks of the plan byte for byte (`cmp`), in Korean, and their last
  line is `🤖 Generated with [Claude Code](https://claude.com/claude-code)`.

### 4.3 Commit message drafts `/home/jae/ai/locale-impl/phase2b-commit-msgs.md`

| Draft | Use | Lines | Longest line |
|---|---|---|---|
| `commit-core-delta` | new commit on `AddDefaultLayoutDirection2` on top of `7b5d8c184` | 7; the `commit-msg` hook of dali-core adds `Change-Id` = 8 | 76 |
| `commit-adaptor` | replaces the message of `56364e3be` on `UseDefaultLayoutDirection2` (`git commit --amend -F`), keeps `Change-Id: I2f25ae6edc829b30b802ea7db344963068e05c48` | 8 | 77 |
| `commit-core-squashed` (optional, plan 8.5) | only if the delta is squashed into the first core commit before pushing; keeps `Change-Id: I20ff75ff4902ffadf97f8877c8ef48bad580460a` | 8 | 77 |

- English, ASCII only, every trailer `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`.
- `commit-adaptor` and `commit-core-squashed` equal the plan blocks; `commit-core-delta` equals the plan block except
  for the trailer line (section 6).
- The 8-line claim for the delta commit was checked by running the hook on a scratch COPY of the message
  (`sh .git/hooks/commit-msg <copy>`; the hook only rewrites the given file): it adds one `Change-Id` line directly
  below the `Co-Authored-By` line. The id is generated again at commit time.
- The file also holds the staging and commit commands (9 explicit paths in dali-core, `--amend` in dali-adaptor,
  the optional squash).

## 5. Verification (plan section 11)

No build, no UTC run. Tools: g++ 15.2.0, clang-format 21.1.8, git 2.51.0.

### 5.1 dali-core, single TU `-fsyntax-only` with the real flags (plan 11.1)

The three changed `.cpp` files and seven TUs that use the changed headers:

```
branch=AddDefaultLayoutDirection2 HEAD=7b5d8c184
DEFS=-DDEBUG_ENABLED -DPIC -DSTDC_HEADERS -Ddali3_core_EXPORTS
INCS=-I/home/jae/dali/dali-core -I//include -I/home/jae/dali/lang-env/opt/include/dali3
FLAGS=-g -O0 -g -std=gnu++17 -fPIC -Werror=shadow -Wnon-virtual-dtor -Woverloaded-virtual -Wold-style-cast -Werror -Wall -Wextra -Wno-unused-parameter -Wfloat-equal -Wno-class-memaccess -Wno-cast-function-type -Wno-unused-result
OK   dali/internal/event/actors/actor-impl.cpp (5 s)
OK   dali/internal/event/actors/actor-property-handler.cpp (3 s)
OK   dali/internal/common/core-impl.cpp (4 s)
OK   dali/integration-api/core.cpp (3 s)
OK   dali/internal/event/actors/layer-impl.cpp (4 s)
OK   dali/internal/event/actors/actor-parent-impl.cpp (3 s)
OK   dali/internal/event/actors/actor-language-table.cpp (3 s)
OK   dali/internal/event/common/scene-impl.cpp (4 s)
OK   dali/internal/event/common/thread-local-storage.cpp (3 s)
OK   dali/public-api/actors/actor.cpp (4 s)
exit=0
```

Ten `OK` lines and no compiler output, as the plan expects.

### 5.2 UTC files, `-fsyntax-only` with `-Wall -Werror` (plan 11.2)

```
OK   utc-Dali-DefaultLayoutDirection.cpp (3 s)
OK   utc-Dali-Internal-ActorLanguageTable.cpp (4 s)
exit=0
```

The flags equal those of `automated-tests/src/dali/CMakeLists.txt:180` (`-O0 -ggdb --coverage -Wall -Werror`) apart
from `--coverage` / `-ggdb`. Two checks of the method itself:

```
$ grep -c SetDefaultLayoutDirection <prefix>/dali/integration-api/core.h   (0 = the installed prefix predates the API)
0
$ g++ ... -M utc-Dali-DefaultLayoutDirection.cpp | headers named core.h / actor.h / actor-enumerations.h
/home/jae/dali/dali-core/dali/integration-api/core.h
/home/jae/dali/dali-core/dali/public-api/actors/actor-enumerations.h
/home/jae/dali/dali-core/dali/public-api/actors/actor.h
$ g++ <UTC flags> -fsyntax-only <scratch>/neg/neg-control.cpp   (wrong functor signature: must FAIL)
/home/jae/dali/dali-core/dali/public-api/signals/callback.h:590:14: error: no match for call to ‘(NegativeControl()::<lambda(Dali::Actor, Dali::LayoutDirection::Type, int)>) (Dali::Handle&, int&, const Dali::Property::Value&)’
exit=1
```

- Every `<dali/...>` header of the UTC check came from the edited source tree; the only header taken from the
  installed prefix is the generated `dali/public-api/common/dali-namespace.h`, which the source tree does not hold.
- The negative control (a scratch file, not in the repository) shows that `-fsyntax-only` instantiates the signal
  templates, so the functor shapes of the new cases (`(Handle&, Property::Index, Property::Value)` and the two
  lambdas) are really checked.

### 5.3 dali-adaptor against the edited core SOURCE headers (plan 11.4, optional)

```
adaptor branch=UseDefaultLayoutDirection2 HEAD=56364e3be; core branch=AddDefaultLayoutDirection2 (working tree with the 2b edits)
first include dirs: -I/home/jae/dali/dali-adaptor -I/home/jae/dali/dali-core -I/home/jae/dali/lang-env/opt/include/dali3 -I//include
OK   dali/internal/adaptor/common/adaptor-impl.cpp (10 s)
OK   dali/internal/adaptor/common/adaptor.cpp (9 s)
exit=0
```

### 5.4 Formatting (plan 11.3)

```
$ clang-format --version
clang-format version 21.1.8
$ git clang-format --diff   (all modified tracked files)
clang-format did not modify any files
exit=0
$ git clang-format --diff -- <9 changed files>
clang-format did not modify any files
exit=0
$ clang-format --style=file --dry-run -Werror automated-tests/src/dali/utc-Dali-DefaultLayoutDirection.cpp
exit=0
$ clang-format --style=file <UTC file> | diff - <UTC file>
exit=0
$ git diff --check
exit=0
```

- The fully replaced UTC file passes as a whole file; clang-format moved no white space of the hand-aligned plan
  block (plan risk K7 did not occur).
- Extra: formatting each of the 9 files as a whole gives 0 differing lines before and after the edits.
- The 373 added lines contain no tab, no trailing white space and no non-ASCII byte (counted on `git diff -U0`).

### 5.5 Test registration and the two checks against the upstream base

```
$ grep -c "^int Utc" automated-tests/src/dali/utc-Dali-DefaultLayoutDirection.cpp
16
$ automated-tests/scripts/retriever.sh automated-tests/src/dali | grep utc_dali_default_layout_direction | wc -l
16
$ automated-tests/scripts/retriever.sh automated-tests/src/dali | grep -c DefaultLayoutDirection
12
$ git diff e920b0755 -- dali/internal/event/actors/actor-impl.cpp | grep -c "SetInheritLayoutDirectionEnabled"
0
$ Actor::SetInheritLayoutDirectionEnabled: upstream base e920b0755 vs working tree
byte-identical (12 lines)
$ git diff e920b0755 -- dali/internal/event/actors/actor-impl.cpp | grep "^@@"
@@ -2078,6 +2078,34 @@ bool Actor::IsInheritLayoutDirectionEnabled() const
```

- All 16 cases are found by the CMake-time retriever (read-only listing) with the file's startup and cleanup
  functions. The plan's `grep -c DefaultLayoutDirection` prints 12 because the four `UtcDaliActor...` case names do
  not contain that string; the plan gives no expected number for it.
- The 16 case names are unique in `automated-tests/src`. Against the phase-2 file: 12 names kept, 4 added.
- `actor-impl.cpp` differs from the upstream base in one hunk only, the new `ApplyDefaultLayoutDirection`.
- Whole core change against the upstream base (phase 2 commit + this working tree):
  `14 files changed, 973 insertions(+), 6 deletions(-)`. Phase 2 alone had 13 files; the one file that only 2b
  touches is `dali/internal/event/actors/actor-property-handler.cpp` (e6), as plan 1.2 lists.

### 5.6 Scope

```
===== dali-core =====
$ git branch --show-current; git rev-parse HEAD
AddDefaultLayoutDirection2
7b5d8c184f26956374a3eec06c9e89847b32777d
$ git status --short
 M automated-tests/src/dali/utc-Dali-DefaultLayoutDirection.cpp
 M dali/integration-api/core.h
 M dali/internal/common/core-impl.cpp
 M dali/internal/event/actors/actor-impl.cpp
 M dali/internal/event/actors/actor-impl.h
 M dali/internal/event/actors/actor-language-table.h
 M dali/internal/event/actors/actor-property-handler.cpp
 M dali/public-api/actors/actor-enumerations.h
 M dali/public-api/actors/actor.h
$ git diff --stat   (per-file lines as in 3.2)
 9 files changed, 373 insertions(+), 106 deletions(-)
$ git diff --cached --stat   (must be empty: nothing staged)
$ git status --short -- build/scripts/dali_env   (must be empty)
$ git diff --quiet HEAD -- build/scripts/dali_env; echo $?
0
$ git hash-object build/scripts/dali_env; git rev-parse HEAD:build/scripts/dali_env
9ebadaea6a7eb3695fbba1a5a613e6d2d66ef8e9
9ebadaea6a7eb3695fbba1a5a613e6d2d66ef8e9
$ git rev-parse AddDefaultLayoutDirection AddActorLanguage devel/master origin/devel/master
7b5d8c184f26956374a3eec06c9e89847b32777d
c49948d74d4aa54facdcbcd3a92b579e32752814
c49948d74d4aa54facdcbcd3a92b579e32752814
e920b07554b1470ee6eb7807e1842e3fa519aff7
$ git stash list | wc -l
0
$ git reflog -3
7b5d8c184 HEAD@{0}: checkout: moving from AddDefaultLayoutDirection to AddDefaultLayoutDirection2
7b5d8c184 HEAD@{1}: commit: Add default layout direction for root layers
e920b0755 HEAD@{2}: checkout: moving from devel/master to AddDefaultLayoutDirection

===== dali-adaptor =====
$ git branch --show-current; git rev-parse HEAD
UseDefaultLayoutDirection2
56364e3bec0f70a8db674cfdde2881273629bbde
$ git status --short   (must be empty: no file change)
$ git diff --stat; git diff --cached --stat   (must be empty)
$ git rev-parse UseDefaultLayoutDirection AddActorLanguage AddTranslationApi devel/master
56364e3bec0f70a8db674cfdde2881273629bbde
1275457bf6d1ee3af51764c9a4de37a89edc202b
854cc4504a5e2f7aa5b767c974973714a3606d57
0f7fefdbcb160ac4d5c042358423df0a23a23376
$ git stash list | wc -l
0
$ git reflog -3
56364e3be HEAD@{0}: checkout: moving from UseDefaultLayoutDirection to UseDefaultLayoutDirection2
56364e3be HEAD@{1}: commit (amend): Use the default layout direction of Core for root layers
bb687ffe2 HEAD@{2}: commit (amend): Use the default layout direction of Core for root layers

===== dali-ui =====
$ git branch --show-current; git rev-parse --short HEAD; git status --short
upstream_devel
49d7b0a4

===== documents =====
$ sha256sum /home/jae/ai/locale-subtree-design.md   (must still be d8ce62e9...85c666)
d8ce62e9e3b26ea6b2704b319c4474840c7bb65d6dc75ba8786977909e85c666  /home/jae/ai/locale-subtree-design.md
```

- dali-core: exactly the 9 files of plan 1.2 as ` M`, nothing else, nothing staged, no stash.
  `build/scripts/dali_env` is untouched (not in `git status`, `git diff --quiet HEAD` returns 0, the blob hash
  equals `HEAD:build/scripts/dali_env`).
- dali-adaptor: clean, `HEAD` = `56364e3be` as plan 11.4 expects. dali-ui: clean and unchanged.
- Design document, Confluence copies (`2026-12-11 09:58`) and the diagram directory (newest file `2026-12-11 09:00`)
  keep their modification times from before this stage; the phase-2 PR texts are unchanged as well.

Fingerprints, to detect later changes:

```
$ (dali-core) git diff | sha256sum
a02c07077fa6dad19c70a32d32d1d4ca0bf8bff4aec1765ef1f737b2805f03e5  -
$ (dali-core) sha256sum automated-tests/src/dali/utc-Dali-DefaultLayoutDirection.cpp
11e111817a1708931ed4810f7355c875627b7dc8cc69db57eeb2a8b988e0c9d6  automated-tests/src/dali/utc-Dali-DefaultLayoutDirection.cpp
$ sha256sum /home/jae/ai/pr-default-layout-direction-core-v2.md /home/jae/ai/pr-default-layout-direction-adaptor-v2.md
4f2abc1dee0e6e0a3b549a3d4699643ac5c21cb90818ba5abe1c191d891b628f  /home/jae/ai/pr-default-layout-direction-core-v2.md
ef1365b0b1f441da9aee03cb94c11ecb3260cc68d4ca557a0ef6fce43906fb2e  /home/jae/ai/pr-default-layout-direction-adaptor-v2.md
```

## 6. Deviations from the plan

Code, tests, design-document patch, PR texts: none (byte-identical to the plan blocks or to the output of the
plan's scripts). No compile error had to be fixed and clang-format changed nothing, so no text of the plan was
altered.

Difference that follows the brief of the main session instead of the plan text:

1. Commit trailer of the core delta draft. The plan block `commit-core-delta` carries
   `Co-Authored-By: Claude Fable 5.2 <noreply@anthropic.com>` and lists the choice as Q2; the draft uses
   `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>` as decided. It is the only changed line of that block.

Command nuance:

2. The branches were created with the plan's `git switch --no-track -c <new> <start>` (plan section 12, steps 2 and
   6). The brief's `git checkout -b <new> <start>` gives the same result here: the start point is a local branch and
   `branch.autoSetupMerge` is not set, so neither form configures an upstream.

Additions that change nothing in the result: the replay check of 3.1 (4), the header-origin check and the negative
control of 5.2, the whole-file format comparison of 5.4, the function comparison of 5.5, the hook preview on a
scratch copy of the delta message (4.3), and a real application of the design patch to scratch copies (4.1).
`phase2b-commit-msgs.md` holds the two drafts the brief asks for and, as plan step 9 says, the optional squashed
message with the plan's recommendation.

## 7. Notes for the Reviewer and the main session

- N1 Runtime behaviour is not verified: nothing was built or run. While applying the plan I traced all 16 cases
  against the code after the edits and found nothing that contradicts plan 7.3. Points that only a run can confirm,
  in the plan's order of risk: `...NestedCallP` (the nested `PropertySetSignal` emission is dropped by `EmitGuard`
  and prints one `Cannot call Emit() from inside Emit()` error line, `base-signal.cpp:79-92`; the test harness only
  prints it, `test-application.cpp:122-144`), `...SetInCallbackP` (a set from a child's callback during the walk),
  `...CallbackP` (unchanged from phase 2, never run either; the discarded scene is still visited and now also gets
  the `OnPropertySet()` / `Empty()` step).
- N2 The v2 core PR text describes the whole core change against upstream (phase 2 + phase 2b), as the plan wrote
  it: its Changes section lists the new `Integration::Core::SetDefaultLayoutDirection()`, the table value,
  `Layer::NewRoot()` and all 16 + 1 UTC cases. It fits the squashed commit or the two-commit stack as a whole. If the
  delta is pushed as its own Gerrit change, there is no delta-only PR text; the plan does not ask for one.
- N3 Trailer. The attribution rule given to this Implementer session names `Claude Fable 5.2`. The drafts carry
  the Opus 5.5 line because the main session decided Q2 and creates the commits; whoever commits decides.
- N4 Installed prefix. `/home/jae/dali/lang-env/opt/include/dali3/dali/integration-api/core.h` has no
  `SetDefaultLayoutDirection` (the prefix predates phase 2). Before the adaptor or either UTC suite can be built, the
  core has to be rebuilt and installed into the prefix. The syntax checks did not depend on it (5.2).
- N5 CI patch coverage (plan 7.4), by trace only. Added executable lines of the final change against `e920b0755`:
  the `Integration::Core` forward; `Internal::Core::SetDefaultLayoutDirection` (validation return: `...InheritN`
  and the internal table case; store, copy, loop: every case that calls the API); `Actor::ApplyDefaultLayoutDirection`
  (first return: `...ExplicitRootLayerP`; walk: `...P`; `OnPropertySet` with `Empty()` true: `...P`; handle and
  `Emit`: `...PropertySetSignalP`); the inline getter line; the setter line of e6; the table setter and getter; the
  `Layer::NewRoot` assignment. No added line is unreachable, so no `LCOV_EXCL` marker was added.
- N6 Merge order as plan K5: core first. The 2b core with the old adaptor behaves like the baseline except for the
  getter of a root layer that nobody has written.
- N7 Still open for the user: Q3 (the four public doc places of 3.3), the build and UTC run, and when to apply the
  design-document patch with its two diagrams and the Confluence copies.

## 8. Files and scratch directory

| Path | Content |
|---|---|
| `/home/jae/dali/dali-core` (`AddDefaultLayoutDirection2`) | the 9 modified files, uncommitted and unstaged |
| `/home/jae/dali/dali-adaptor` (`UseDefaultLayoutDirection2`) | no change |
| `/home/jae/ai/locale-impl/phase2b-design-doc.diff` | patch for `/home/jae/ai/locale-subtree-design.md`, not applied |
| `/home/jae/ai/pr-default-layout-direction-core-v2.md` | core PR text, v2 |
| `/home/jae/ai/pr-default-layout-direction-adaptor-v2.md` | adaptor PR text, v2 |
| `/home/jae/ai/locale-impl/phase2b-commit-msgs.md` | commit message drafts and commit commands |
| `/home/jae/ai/locale-impl/phase2b-impl.md` | this report |

Scratch directory of this stage (session scratchpad; it can be cleared):
`/tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad/phase2b-impl/`
(`plan-extract/` blocks extracted from the plan, `apply_core.py`, `design_edit.py`, `check_applied.py`,
`check_core.sh`, `check_utc.sh`, `check_adaptor.sh`, `count_pr.py`, `logs/` all outputs quoted above, `base/` the 9
files at `7b5d8c184`, `design/` the edited copy of the design document and the apply tests, `texts/` the commit
message files, `neg/` the negative control).

- `phase2b-core.diff` in that directory is a backup of the uncommitted core delta (`git diff`, 841 lines, sha256
  `a02c0707...f03e5`, the fingerprint of 5.6). The working tree is the only other place that holds the change, so
  `git apply` of this file on `7b5d8c184` restores it if the working tree is lost.
- One cleanup command (`rm -f` of three intermediate comparison files inside a `bash -c` script) was refused by a
  safety check of the harness and was not run. Nothing needed deleting in the end: the comparison was repeated into
  `texts/from-msgs/`, and those three files simply stay in the scratch directory.

## 9. Not done

- No build of dali-core or dali-adaptor, no UTC build, no UTC run.
- No commit, no staging, no push, no stash. The commits are made by the main session after the user approves.
- The design document, its Confluence copies and its diagrams were not changed.
- No change in dali-ui, dali-toolkit, text / Label logic, `AddDefaultLayoutDirection`, `UseDefaultLayoutDirection`,
  `AddActorLanguage`, `AddTranslationApi`, local `devel/master` or `build/scripts/dali_env`.
