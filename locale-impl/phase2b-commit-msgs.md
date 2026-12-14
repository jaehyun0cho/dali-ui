# Phase 2b commit message drafts (root layers report LTR/RTL and are notified as before)

Drafts only. Nothing is committed or staged; the commits are made by the main session after the user approves.
English, at most 8 lines each including the trailers, no line longer than 80 columns.
Every trailer is `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`, as decided for open question Q2 of
`phase2b-plan.md` and as in the existing commits of both repositories.

| Draft | Repository / branch | How it is used | Lines | Longest line |
|---|---|---|---|---|
| `commit-core-delta` | dali-core `AddDefaultLayoutDirection2` | new commit on top of `7b5d8c184` | 7 (+ `Change-Id` from the hook = 8) | 76 |
| `commit-adaptor` | dali-adaptor `UseDefaultLayoutDirection2` | replaces the message of `56364e3be` (`--amend`, no content change) | 8 | 77 |
| `commit-core-squashed` (optional) | dali-core `AddDefaultLayoutDirection2` | only if the two core commits are squashed before pushing | 8 | 77 |

## dali-core, branch `AddDefaultLayoutDirection2`: delta commit on top of `7b5d8c184`

7 lines here. The `commit-msg` hook of dali-core (`.git/hooks/commit-msg`) appends the `Change-Id` line at commit
time, which makes 8. (Checked on a scratch copy of this message: the hook adds one `Change-Id` line directly below
the `Co-Authored-By` line.)

<!-- BEGIN commit-core-delta -->
~~~~text
Report LTR or RTL as the layout direction of root layers

A root layer that follows the default layout direction returns the direction
it uses instead of INHERIT, and every SetDefaultLayoutDirection() call emits
PropertySetSignal on it. Set to INHERIT, it follows from the next call.

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
~~~~
<!-- END commit-core-delta -->

## dali-adaptor, branch `UseDefaultLayoutDirection2`: replacement message for `56364e3be`

8 lines. No file changes in dali-adaptor; only the message is replaced. The message of `56364e3be` says
"no PropertySetSignal" and "GetLayoutDirection() may now be INHERIT", which is wrong for phase 2b.
The `Change-Id` of `56364e3be` is kept (dali-adaptor has no `commit-msg` hook, so the line stays as written).

<!-- BEGIN commit-adaptor -->
~~~~text
Use the default layout direction of Core for root layers

Pass the locale's direction to Core::SetDefaultLayoutDirection() instead of
setting LAYOUT_DIRECTION on every root layer: a direction the application set
on a root layer stays, and Core notifies the other root layers as before.

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
Change-Id: I2f25ae6edc829b30b802ea7db344963068e05c48
~~~~
<!-- END commit-adaptor -->

## Optional: dali-core squashed commit (phase 2 + phase 2b in one commit)

Not needed for the delta commit above. It is the message for the case that the user chooses to squash the delta
into "Add default layout direction for root layers" before anything is pushed. The squashed commit keeps the
`Change-Id` of `7b5d8c184`; because the line is already in the message, the hook adds nothing.

Recommendation of the plan (section 8.5): keep the delta as its own commit while phase 2 and phase 2b are compared,
and squash before pushing if phase 2b is chosen. `7b5d8c184` alone documents and tests behaviour that the delta
reverses (a root layer getter that returns `INHERIT`, the immediate pull, no `PropertySetSignal`), and the adaptor
change, one commit with one `Change-Id`, expects the phase 2b behaviour.

<!-- BEGIN commit-core-squashed -->
~~~~text
Add default layout direction for root layers

Integration::Core::SetDefaultLayoutDirection() sets the direction of the root
layers on which neither LTR nor RTL has been set, and notifies them as a set
of LAYOUT_DIRECTION does. Their GetLayoutDirection() never returns INHERIT.

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
Change-Id: I20ff75ff4902ffadf97f8877c8ef48bad580460a
~~~~
<!-- END commit-core-squashed -->

## How to commit (after approval)

Stage explicit paths only (never `git add -A` or `-u`; `build/scripts/dali_env` of dali-core must never be staged).
`MSGDIR` is any scratch directory for the message files.

```bash
extract() { python3 -I -c '
import re, sys
text = open(sys.argv[1], encoding="utf-8").read()
label = sys.argv[2]
m = re.search("<!-- BEGIN " + re.escape(label) + " -->\n~~~~[a-z]*\n(.*?\n)~~~~\n<!-- END " + re.escape(label) + " -->", text, re.S)
assert m, label
sys.stdout.write(m.group(1))
' /home/jae/ai/locale-impl/phase2b-commit-msgs.md "$1"; }
extract commit-core-delta > "$MSGDIR/core-delta-commit-msg.txt"
extract commit-adaptor > "$MSGDIR/adaptor-commit-msg.txt"

cd /home/jae/dali/dali-core            # on AddDefaultLayoutDirection2
git add automated-tests/src/dali/utc-Dali-DefaultLayoutDirection.cpp \
        dali/integration-api/core.h dali/internal/common/core-impl.cpp \
        dali/internal/event/actors/actor-impl.cpp dali/internal/event/actors/actor-impl.h \
        dali/internal/event/actors/actor-language-table.h dali/internal/event/actors/actor-property-handler.cpp \
        dali/public-api/actors/actor-enumerations.h dali/public-api/actors/actor.h
git diff --cached --stat | tail -1     # 9 files changed, 373 insertions(+), 106 deletions(-)
git commit -F "$MSGDIR/core-delta-commit-msg.txt"      # the hook adds Change-Id

cd /home/jae/dali/dali-adaptor         # on UseDefaultLayoutDirection2
git status --short                     # empty: nothing to stage
git commit --amend -F "$MSGDIR/adaptor-commit-msg.txt" # message only; UseDefaultLayoutDirection stays at 56364e3be
```

If the user chooses to squash, on `AddDefaultLayoutDirection2` only:

```bash
extract commit-core-squashed > "$MSGDIR/core-squashed-commit-msg.txt"
cd /home/jae/dali/dali-core            # on AddDefaultLayoutDirection2
# delta not committed yet: stage the 9 paths as above, then
git commit --amend -F "$MSGDIR/core-squashed-commit-msg.txt"
# delta already committed: git reset --soft HEAD~1 first, then the same amend
```

`AddDefaultLayoutDirection` keeps `7b5d8c184` in both cases, and `UseDefaultLayoutDirection` keeps `56364e3be`.

Plain-text copies of the three drafts are also in the session scratchpad (it can be cleared):
`/tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad/phase2b-impl/texts/core-delta-commit-msg.txt`,
`/tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad/phase2b-impl/texts/adaptor-commit-msg.txt` and
`/tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad/phase2b-impl/texts/core-squashed-commit-msg.txt`.
