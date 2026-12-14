# Implementer report: shorten `Actor::LanguageChangedSignal()` doc

Plan: `/home/jae/ai/locale-impl/signal-doc-plan.md`. Repo `/home/jae/dali/dali-core`, branch `AddActorLanguage`, HEAD `c14a8f2d7` "Add language to Actor".

Result: `dali/public-api/actors/actor.h` lines 3165-3185 now equal plan section 2 byte for byte. Gates V1-V4 pass. No other file changed. Nothing staged, committed, amended, stashed or pushed. No UTC build or run.

Scratch directory (`$D` below): `/tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad/signal-doc`

## 1. Baseline (before the edit)

```
$ git rev-parse HEAD; git rev-parse --abbrev-ref HEAD; git log -1 --format="%h %s"
c14a8f2d70187ee276e4dcb00d9266fd31e835a2
AddActorLanguage
c14a8f2d7 Add language to Actor
$ git status --short
(no output)
$ git diff --cached --stat; git stash list
(no output)
$ git ls-files -v build/scripts/dali_env
H build/scripts/dali_env
$ git hash-object build/scripts/dali_env; git rev-parse HEAD:build/scripts/dali_env
9ebadaea6a7eb3695fbba1a5a613e6d2d66ef8e9
9ebadaea6a7eb3695fbba1a5a613e6d2d66ef8e9
$ sha256sum build/scripts/dali_env
fe583b05fa3237d2ad6db1f52c7730a4416984f62594263b4b31f323f2f8c931  build/scripts/dali_env
$ stat -c "%s bytes, mtime %y" build/scripts/dali_env
27765 bytes, mtime 2026-12-10 07:36:25.978040730 +0000
$ wc -l dali/public-api/actors/actor.h
3240 dali/public-api/actors/actor.h
$ sha256sum dali/public-api/actors/actor.h; git hash-object dali/public-api/actors/actor.h; git rev-parse HEAD:dali/public-api/actors/actor.h
a4567ccdd4315a5d8dd89b53323d25860781daccb34401a5658bc3a17777d0ed  dali/public-api/actors/actor.h
4d09e1ad2da2633992e885f6e9b43d907e081f89
4d09e1ad2da2633992e885f6e9b43d907e081f89
```

Baseline note: the task brief expected `git status --short` to show ` M build/scripts/dali_env`. It showed nothing. `dali_env` is tracked without assume-unchanged or skip-worktree (`H`), and its content equals the HEAD blob (`9ebadaea6`), so it has no uncommitted change right now. This matches plan section 0 ("it is clean right now"). HEAD was `c14a8f2d7` and the worktree had no other change, so I went ahead. `dali_env` was never touched (see section 6).

Cross-checks of the plan inputs (fenced blocks extracted from the plan with awk):

```
$ sed -n "3165,3204p" dali/public-api/actors/actor.h | diff - "$D/before-from-plan.txt"   # plan section 1
SEC1_MATCHES_HEAD
$ diff "$D/before.txt" "$D/before-from-plan.txt"
BEFORE_TXT_MATCHES_PLAN
$ cmp "$D/after.txt" "$D/after-from-plan.txt"                                            # plan section 2
AFTER_TXT_MATCHES_PLAN_BYTES
$ sha256sum "$D/after.txt" "$D/after-from-plan.txt"
c4530477d59f8523ea893ececbfc89ece01d7b016e01888f51837b16fc87f794  .../after.txt
c4530477d59f8523ea893ececbfc89ece01d7b016e01888f51837b16fc87f794  .../after-from-plan.txt
$ cmp "$D/compile-actor.sh" "$D/compile-from-plan.sh"                                    # plan section 8 script
COMPILE_SCRIPT_MATCHES_PLAN
```

## 2. How the edit was applied

Script: `$D/apply-edit.py`, run with `python3 -I "$D/apply-edit.py"`. It works on bytes and does exact replacements:

- OLD1 = old lines 3175-3185 (11 lines), replaced by the 5 body lines of plan section 2.
- OLD2 = old lines 3190-3202 (the three `@note` blocks, 13 lines), replaced by nothing.

All checks run before the write. If any fails, nothing is written:
- the old and new texts are ASCII, and the file has no CR and has 3240 lines;
- each old text matches exactly once, at a line start, at line 3175 (11 lines) or line 3190 (13 lines);
- the result has 3221 lines, and its lines 3165-3185 equal `$D/after.txt`;
- old lines 1-3174, 3186-3189 and 3203-3240 are unchanged (new 1-3174, 3180-3183 and 3184-3221).

Output:

```
OLD1: 1 match at line 3175-3185 (11 lines)
OLD2: 1 match at line 3190-3202 (13 lines)
WROTE /home/jae/dali/dali-core/dali/public-api/actors/actor.h: 3240 -> 3221 lines; block 3165-3185 equals after.txt
exit=0
```

The file was rewritten in place: same inode (2028635), same mode (644), and 121756 -> 119833 bytes. New sha256 `d398745c5b3d6cf3ca88249ef2ea7a6e342e2b1aed07b7f008ddacfd778bfc15`.

## 3. Gates (plan section 8), run from `/home/jae/dali/dali-core` with bash

### V1 scope

```
$ git status --short
 M dali/public-api/actors/actor.h
[exit=0]

$ git diff --stat
 dali/public-api/actors/actor.h | 29 +++++------------------------
 1 file changed, 5 insertions(+), 24 deletions(-)
[exit=0]

$ git diff -U0 -- dali/public-api/actors/actor.h | grep "^@@"
@@ -3175,11 +3175,5 @@ public: // Signals
@@ -3190,13 +3183,0 @@ public: // Signals
[exit=0]

$ git diff --stat HEAD -- dali
 dali/public-api/actors/actor.h | 29 +++++------------------------
 1 file changed, 5 insertions(+), 24 deletions(-)
[exit=0]

$ git diff --cached --stat
[exit=0]
```

PASS: only actor.h, 1 file, 5 insertions, 24 deletions, exactly the two planned hunks, nothing staged.

### V2 exact text

```
$ sed -n "3165,3185p" dali/public-api/actors/actor.h | diff - "$D/after.txt" && echo BLOCK_OK
BLOCK_OK
[exit=0]

$ sed -n "3165,3185p" dali/public-api/actors/actor.h | diff - "$D/after-from-plan.txt" && echo BLOCK_OK_VS_PLAN_SECTION_2
BLOCK_OK_VS_PLAN_SECTION_2
[exit=0]

$ awk 'NR>=3165 && NR<=3185 && (length($0)>114 || /\t/ || / $/)' dali/public-api/actors/actor.h
[exit=0]

$ awk 'NR>=3175 && NR<=3179 {print NR": "length($0)}' dali/public-api/actors/actor.h
3175: 110
3176: 108
3177: 70
3178: 108
3179: 58
[exit=0]
```

PASS: the block equals `after.txt` and the plan section 2 block. No line is over 114 columns, no tab, no trailing space. The body widths match the plan (110 / 108 / 70 / 108 / 58).

### V3 format gate

```
$ clang-format --version
clang-format version 21.1.8
[exit=0]

$ git config --get clangFormat.binary || echo "(clangFormat.binary unset: git clang-format uses clang-format from PATH)"
(clangFormat.binary unset: git clang-format uses clang-format from PATH)
[exit=0]

$ git clang-format --diff HEAD~1 -- dali/public-api/actors/actor.h
clang-format did not modify any files
[exit=0]

$ clang-format --style=file --lines=3165:3185 dali/public-api/actors/actor.h | diff - dali/public-api/actors/actor.h && echo FORMAT_BLOCK_UNCHANGED
FORMAT_BLOCK_UNCHANGED
[exit=0]
```

PASS.

### V4 compile gate

```
$ ls -l /home/jae/dali/lang-build/core/CMakeFiles/dali3-core.dir/flags.make
-rw-r--r--. 1 jae jae 549 Dec  8 18:34 /home/jae/dali/lang-build/core/CMakeFiles/dali3-core.dir/flags.make
[exit=0]

$ sed -n "s/^CXX_INCLUDES = //p" .../flags.make | sed "s#/home/jae/dali/dali-core-language#/home/jae/dali/dali-core#g"
-I/home/jae/dali/dali-core -I//include -I/home/jae/dali/lang-env/opt/include/dali3
[exit=0]

$ bash "$D/compile-actor.sh"
COMPILE_OK 975704 bytes
[exit=0]

$ bash "$D/deps-check.sh"
INCLUDED /home/jae/dali/dali-core/dali/public-api/actors/actor.h -> /home/jae/dali/dali-core/dali/public-api/actors/actor.h
[exit=0]
```

PASS. `deps-check.sh` is an extra check that is not in the plan. It uses the same flags as `compile-actor.sh` with `-M`, and confirms that the TU included the edited repo header, not an installed copy.

## 4. Final block (actor.h:3165-3185 after the edit)

```cpp
  /**
   * @brief This signal is emitted when the effective language of this actor changes.
   *
   * A callback of the following type may be connected:
   * @code
   *   void YourCallbackName( Actor actor, StringView language );
   * @endcode
   * actor: The actor whose effective language has changed.
   * language: The new effective language of the actor.
   *
   * The signal is emitted when SetLanguage() changes the explicit language of this actor or an ancestor, when
   * this actor or an ancestor is added to a parent, and when the default language changes, if the effective
   * language then differs from the value last notified to this actor.
   * It is not emitted when this actor or an ancestor is removed from its parent or the parent is destroyed.
   * The first non-empty default language is not notified.
   *
   * @SINCE_3_0.4
   * @return The signal to connect to
   * @pre The Actor has been initialized.
   */
  LanguageChangedSignalType& LanguageChangedSignal();
```

## 5. Saved diff

```
$ git -C /home/jae/dali/dali-core diff HEAD -- dali > /home/jae/ai/locale-impl/signal-doc-core.diff
diff save exit=0
$ sha256sum /home/jae/ai/locale-impl/signal-doc-core.diff
475ced21d8ffd7c8e276d43952b29ba6db06f3b7e69c45d9190d35b6c6191e70  /home/jae/ai/locale-impl/signal-doc-core.diff
```

Size: 3393 bytes, blob `4d09e1ad2..339643f62`. With the default 3-line context the two hunks merge into one, `@@ -3172,34 +3172,15 @@`, because only 4 unchanged lines (old 3186-3189) separate them. With `-U0` they are the two planned hunks (V1).

## 6. `build/scripts/dali_env`

| When | sha256 | Other |
|---|---|---|
| Before the edit | `fe583b05fa3237d2ad6db1f52c7730a4416984f62594263b4b31f323f2f8c931` | 27765 bytes, mtime 2026-12-10 07:36:25.978040730 +0000, `git ls-files -v` = `H` |
| After all gates | `fe583b05fa3237d2ad6db1f52c7730a4416984f62594263b4b31f323f2f8c931` | 27765 bytes, mtime 2026-12-10 07:36:25.978040730 +0000, `git ls-files -v` = `H` |

Unchanged. It was never modified, staged, restored or stashed.

## 7. Final repository state

```
$ git rev-parse --short=9 HEAD; git rev-parse --abbrev-ref HEAD
c14a8f2d7
AddActorLanguage
$ git status --short
 M dali/public-api/actors/actor.h
$ git diff --cached --stat; git stash list
(no output)
```

## 8. Deviations

None in the edit. The block matches plan section 2 byte for byte, with the planned two hunks, 5 insertions and 24 deletions. No other file in the repo changed. The design doc and PR texts under `~/ai` were not edited (plan section 10 is for after approval).

Notes:
- Baseline: `dali_env` was clean (equal to HEAD), not ` M` as the brief expected. See section 1. This does not affect the edit.
- Extra checks not in the plan: the plan section 1/2 and script cross-checks (section 1), the second V2 diff against the plan block, the width listing, the `clang-format --lines` check, and `deps-check.sh`. All passed.

Scratch files in `$D`: `apply-edit.py`, `deps-check.sh`, `before-from-plan.txt`, `after-from-plan.txt`, `compile-from-plan.sh`, `gates-v1-v2.log`, `gates-v3.log`, `gates-v4.log`, and `actor.d` (new, from `deps-check.sh`). V4 rewrote `actor.o`. The Architect's `after.txt`, `before.txt`, `body.txt`, `compile-actor.sh`, `actor-overlay.o` and `overlay/` were left as they were (mtimes 07:52-07:55; the edit ran after 08:02).
