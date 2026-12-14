# Phase 2 commit message drafts (default layout direction)

Drafts only. Nothing is committed or staged; the commits are made after the user approves.
English, at most 8 lines each including the trailers. The trailer is the one decided for open question Q1 of
`phase2-plan.md`: `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`, as in the previous commits of both
repositories ("Add language to Actor", "Support actor language in the adaptor").

## dali-core, branch `AddDefaultLayoutDirection`

7 lines here. The `commit-msg` hook of dali-core appends the `Change-Id` line at commit time, which makes 8.

<!-- BEGIN commit-core -->
~~~~text
Add default layout direction for root layers

Integration::Core::SetDefaultLayoutDirection() sets the direction that root layers
use while their layout direction is INHERIT. New root layers start with it and a
root layer set back to INHERIT takes it; root layers with a set direction are kept.

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
~~~~
<!-- END commit-core -->

## dali-adaptor, branch `UseDefaultLayoutDirection`

8 lines. dali-adaptor has no `commit-msg` hook, so the `Change-Id` is already in the draft. It was generated with
the hook script of dali-core, run inside the dali-adaptor repository on this message
(`cd /home/jae/dali/dali-adaptor && sh /home/jae/dali/dali-core/.git/hooks/commit-msg <message file>`).
The id is new: no commit of dali-adaptor or dali-core (all refs) uses it, and it differs from the id of
"Support actor language in the adaptor" (`I3a19c4f241e9eaf4a571dc47c6330a32d98e0e0e`).

<!-- BEGIN commit-adaptor -->
~~~~text
Use the default layout direction of Core for root layers

Set the direction of the application locale with Core::SetDefaultLayoutDirection()
instead of writing LAYOUT_DIRECTION to every root layer, so a direction that the
application sets on a root layer is kept when the system language changes.

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
Change-Id: I2f25ae6edc829b30b802ea7db344963068e05c48
~~~~
<!-- END commit-adaptor -->

## How to commit (after approval)

Stage explicit paths only (never `git add -A` or `-u`; `build/scripts/dali_env` of dali-core must never be staged).
`MSGDIR` is any scratch directory for the two message files.

```bash
extract() { python3 -I -c '
import re, sys
text = open(sys.argv[1], encoding="utf-8").read()
label = sys.argv[2]
m = re.search("<!-- BEGIN " + re.escape(label) + " -->\n~~~~[a-z]*\n(.*?\n)~~~~\n<!-- END " + re.escape(label) + " -->", text, re.S)
sys.stdout.write(m.group(1))
' /home/jae/ai/locale-impl/phase2-commit-msgs.md "$1"; }
extract commit-core > "$MSGDIR/core-commit-msg.txt"
extract commit-adaptor > "$MSGDIR/adaptor-commit-msg.txt"

cd /home/jae/dali/dali-core            # on AddDefaultLayoutDirection
git add automated-tests/src/dali/CMakeLists.txt \
        automated-tests/src/dali/utc-Dali-DefaultLayoutDirection.cpp \
        automated-tests/src/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp \
        dali/integration-api/core.cpp dali/integration-api/core.h \
        dali/internal/common/core-impl.cpp dali/internal/common/core-impl.h \
        dali/internal/event/actors/actor-impl.cpp dali/internal/event/actors/actor-impl.h \
        dali/internal/event/actors/actor-language-table.h dali/internal/event/actors/layer-impl.cpp \
        dali/public-api/actors/actor-enumerations.h dali/public-api/actors/actor.h
git diff --cached --stat | tail -1     # 13 files changed, 705 insertions(+), 7 deletions(-)
git commit -F "$MSGDIR/core-commit-msg.txt"       # the hook adds Change-Id

cd /home/jae/dali/dali-adaptor         # on UseDefaultLayoutDirection
git add dali/internal/adaptor/common/adaptor-impl.cpp dali/internal/adaptor/common/adaptor-impl.h
git diff --cached --stat | tail -1     # 2 files changed, 6 insertions(+), 14 deletions(-)
git commit -F "$MSGDIR/adaptor-commit-msg.txt"
```

Plain-text copies of the two drafts are also in the session scratchpad (it can be cleared):
`/tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad/phase2-impl/texts/core-commit-msg.txt` and
`/tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad/phase2-impl/texts/adaptor-commit-msg.txt`.
