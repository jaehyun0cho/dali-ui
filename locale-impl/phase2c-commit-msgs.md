# Phase 2c commit message drafts (keep the layout direction an application set on a root layer)

Drafts only. Nothing is committed or staged; the commits are made by the main session after the user approves.
English, at most 8 lines each including the trailers, no line longer than 80 columns.
Every trailer is `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>` (fixed decision; the same line as in the
existing commits of both repositories). The two drafts are the blocks `commit-core` and `commit-adaptor` of
`phase2c-plan.md` section 7.4, byte for byte.

| Draft | Repository / branch | How it is used | Lines | Longest line |
|---|---|---|---|---|
| `commit-core` | dali-core `KeepRootLayoutDirectionSetByApp` | new commit on top of `e920b0755` | 7 (+ `Change-Id` from the hook = 8) | 78 |
| `commit-adaptor` | dali-adaptor `KeepRootLayoutDirectionSetByApp` | new commit on top of `1275457bf` | 8 | 75 |

## dali-core, branch `KeepRootLayoutDirectionSetByApp`: new commit on top of `e920b0755`

7 lines here. The `commit-msg` hook of dali-core (`.git/hooks/commit-msg`, the Gerrit hook) appends one `Change-Id`
trailer at commit time, which makes 8. The draft therefore carries no `Change-Id` line.

<!-- BEGIN commit-core -->
~~~~text
Keep the layout direction an application set on a root layer

Add Integration::Scene::ApplySystemLayoutDirection() for the platform. It sets
LAYOUT_DIRECTION as SetProperty() does, but skips a root layer the application
set to LTR or RTL. A root layer it has set returns its direction, not INHERIT.

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
~~~~
<!-- END commit-core -->

## dali-adaptor, branch `KeepRootLayoutDirectionSetByApp`: new commit on top of `1275457bf`

8 lines. dali-adaptor has no `commit-msg` hook (`.git/hooks` holds no hook), so the `Change-Id` is written in the
draft and stays as written. It is the NEW id `I117b5f1d7371455d52a84cb7f10e234f4d658c45` (decision Q5), not
`I2f25ae6edc829b30b802ea7db344963068e05c48` of the phase 2 commit `56364e3be`, which the branches
`UseDefaultLayoutDirection` and `UseDefaultLayoutDirection2` still hold. No commit of dali-core or dali-adaptor
carries the new id (`git log --all --grep=I117b5f1d7371455d52a84cb7f10e234f4d658c45` prints nothing in both).
The id stays as it is even if the message text is edited.

<!-- BEGIN commit-adaptor -->
~~~~text
Apply the system layout direction through the Scene

Call Integration::Scene::ApplySystemLayoutDirection() instead of setting
LAYOUT_DIRECTION on the root layers, at the same times as before, so that a
direction the application set on a root layer survives language changes.

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
Change-Id: I117b5f1d7371455d52a84cb7f10e234f4d658c45
~~~~
<!-- END commit-adaptor -->

## Staging list

Stage explicit paths only (never `git add -A` or `-u`). `build/scripts/dali_env` of dali-core must never be staged;
it is not modified by this change.

dali-core (`/home/jae/dali/dali-core`), 14 paths: 11 product files, 3 test files.

| # | Path | Edit ids of the plan | State |
|---|---|---|---|
| 1 | `dali/integration-api/scene.h` | c1, c2 | modified |
| 2 | `dali/integration-api/scene.cpp` | c3 | modified |
| 3 | `dali/internal/event/common/scene-impl.h` | c4 | modified |
| 4 | `dali/internal/event/common/scene-impl.cpp` | c5 | modified |
| 5 | `dali/internal/event/actors/actor-language-table.h` | c6-c10 | modified |
| 6 | `dali/internal/event/actors/actor-language-table.cpp` | c11 | modified |
| 7 | `dali/internal/event/actors/actor-impl.h` | c12-c14 | modified |
| 8 | `dali/internal/event/actors/actor-impl.cpp` | c15, c16 | modified |
| 9 | `dali/internal/event/actors/actor-property-handler.h` | c17 | modified |
| 10 | `dali/internal/event/actors/actor-property-handler.cpp` | c18-c20 | modified |
| 11 | `dali/public-api/actors/actor.h` | c21-c23 (doc only) | modified |
| 12 | `automated-tests/src/dali/CMakeLists.txt` | t1 | modified |
| 13 | `automated-tests/src/dali/utc-Dali-SystemLayoutDirection.cpp` | t2 | NEW (untracked) |
| 14 | `automated-tests/src/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp` | t3 | modified |

dali-adaptor (`/home/jae/dali/dali-adaptor`), 1 path.

| # | Path | Edit ids of the plan | State |
|---|---|---|---|
| 1 | `dali/internal/adaptor/common/adaptor-impl.cpp` | a1, a2 | modified |

Core and adaptor must land together: the adaptor commit calls `Integration::Scene::ApplySystemLayoutDirection()`,
which only the core commit provides.

## How to commit (after approval)

`MSGDIR` is any scratch directory for the message files.

```bash
extract() { python3 -I -c '
import re, sys
text = open(sys.argv[1], encoding="utf-8").read()
label = sys.argv[2]
m = re.search("<!-- BEGIN " + re.escape(label) + " -->\n~~~~[a-z]*\n(.*?\n)~~~~\n<!-- END " + re.escape(label) + " -->", text, re.S)
assert m, label
sys.stdout.write(m.group(1))
' /home/jae/ai/locale-impl/phase2c-commit-msgs.md "$1"; }
extract commit-core > "$MSGDIR/core-commit-msg.txt"
extract commit-adaptor > "$MSGDIR/adaptor-commit-msg.txt"

cd /home/jae/dali/dali-core            # on KeepRootLayoutDirectionSetByApp
git add dali/integration-api/scene.h dali/integration-api/scene.cpp \
        dali/internal/event/common/scene-impl.h dali/internal/event/common/scene-impl.cpp \
        dali/internal/event/actors/actor-language-table.h dali/internal/event/actors/actor-language-table.cpp \
        dali/internal/event/actors/actor-impl.h dali/internal/event/actors/actor-impl.cpp \
        dali/internal/event/actors/actor-property-handler.h dali/internal/event/actors/actor-property-handler.cpp \
        dali/public-api/actors/actor.h \
        automated-tests/src/dali/CMakeLists.txt \
        automated-tests/src/dali/utc-Dali-SystemLayoutDirection.cpp \
        automated-tests/src/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp
git diff --cached --stat | tail -1     # 14 files changed, 1236 insertions(+), 5 deletions(-)
git status --short                     # 13 lines "M ", 1 line "A "; no build/scripts/dali_env
git commit -F "$MSGDIR/core-commit-msg.txt"            # the hook adds Change-Id

cd /home/jae/dali/dali-adaptor         # on KeepRootLayoutDirectionSetByApp
git add dali/internal/adaptor/common/adaptor-impl.cpp
git diff --cached --stat | tail -1     # 1 file changed, 3 insertions(+), 3 deletions(-)
git commit -F "$MSGDIR/adaptor-commit-msg.txt"
```

The expected `git diff --cached --stat` line of dali-core is the working-tree count of this implementation
(13 tracked files, 335 insertions and 5 deletions) plus the new UTC file (901 lines).
