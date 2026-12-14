# Plan: shorten `Actor::LanguageChangedSignal()` doc (Architect)

## 0. Scope

- Repo `/home/jae/dali/dali-core`, branch `AddActorLanguage`, HEAD `c14a8f2d7` "Add language to Actor" (unpushed Gerrit change).
- File: `dali/public-api/actors/actor.h` only. The doc block is actor.h:3165-3204 (comment 3165-3203, declaration 3204).
- Scope rule: HEAD added this block as hunk `@@ -3101,0 +3165,41 @@` (verified with `git show -U0 --format= HEAD -- dali/public-api/actors/actor.h`). The edit touches old lines 3175-3185 and 3190-3202 only, both inside 3165-3205.
- No code change, no UTC change, no other file. Never touch or stage `build/scripts/dali_env` (it is clean right now: `git ls-files -v` shows `H`, `git status --short` is empty).
- Result: the body keeps three points only: when it is emitted, not emitted on removal, the first non-empty default language is not notified.

Edit recipe (exact):
1. Replace old lines 3175-3185 (the 11-line body paragraph) with the 5 new body lines in section 2.
2. Delete old lines 3190-3202 (the three `@note` blocks, 13 lines).
3. Leave 3165-3174, 3186-3189 (blank, `@SINCE_3_0.4`, `@return`, `@pre`), 3203 (`*/`) and 3204 (declaration) unchanged.

Expected `git diff -U0` hunks: `@@ -3175,11 +3175,5 @@` and `@@ -3190,13 +3183,0 @@`; 5 insertions, 24 deletions. The file goes from 3240 to 3221 lines.

## 1. Before (actor.h:3165-3204 at HEAD c14a8f2d7, worktree identical)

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
   * The effective language is compared with the value last notified to the actor, and the signal is emitted
   * with the current effective language if they differ, when SetLanguage() changes the explicit language of the
   * actor or of an ancestor, when the actor or an ancestor is added to a parent (Add(), InsertAbove(),
   * InsertBelow()), and when the default language changes. For an ancestor, the actor is compared only if
   * neither the actor nor any actor between them has an explicit language. It is not emitted when the actor or an
   * ancestor is removed from its parent (Remove(), Unparent(), RemoveAll(), destruction of the parent); the actor
   * is compared at the next of these events that applies to it instead. An actor that has an explicit language on
   * itself or an ancestor keeps its effective language when the default language changes, so it is notified
   * then only if a callback changed the default language before a call in progress notified it. The order in
   * which actors are notified of a default language change is unspecified. The first non-empty default language
   * is not notified.
   *
   * @SINCE_3_0.4
   * @return The signal to connect to
   * @pre The Actor has been initialized.
   * @note The value last notified starts as the effective language at the first call of this method, so connect
   *       before calling SetLanguage(); earlier changes are not notified.
   * @note The signal is emitted after the subtree has been traversed, and each emission passes the effective
   *       language at the moment it starts, so a change made by a callback to the tree or a language is reflected
   *       in the emissions that follow. All callbacks of one emission receive the same value: if a callback changes
   *       the effective language of this actor, the callbacks after it still receive the value of that emission,
   *       and the actor is notified again with the newest value after the callbacks return. So a callback that
   *       changes it on every call keeps the emission going, and the call that started the emission (e.g.
   *       SetLanguage()) never returns.
   * @note When DALi is not running on the calling thread, e.g. in a destructor that runs at program exit after
   *       DALi has shut down, this returns a signal that is never emitted. Connecting to it and
   *       disconnecting from it remain safe on the event thread; this signal is shared by all actors and is not
   *       thread-safe.
   */
  LanguageChangedSignalType& LanguageChangedSignal();
```

## 2. After (whole block, becomes actor.h:3165-3185)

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

New body lines (actor.h:3175-3179 after the edit), widths 110 / 108 / 70 / 108 / 58 columns. The widest body line in the old block was 114 and the widest line overall was 116. Each of the three points starts on its own line. Doxygen still renders them as one paragraph, as in GetEffectiveLanguage() (actor.h:2325-2327, where a sentence also starts on a new line).

## 3. Evidence for each kept sentence

| # | Kept text | Code evidence |
|---|---|---|
| K1 | `@brief This signal is emitted when the effective language of this actor changes.` (unchanged) | An emission always carries the effective language computed right then, and only when it differs from the last notified value: actor-language-table.cpp:210-216. S2 and S3 are the stated exceptions. |
| K2 | callback signature `void YourCallbackName( Actor actor, StringView language );` (unchanged) | `LanguageChangedSignalType = Signal<void(Actor, StringView)>` actor.h:894. Emitted as `entry.changedSignal.Emit(handle, ToStringView(language))` actor-language-table.cpp:215-216. |
| K3 | `actor: The actor whose effective language has changed.` (unchanged) | `Dali::Actor handle(&actor)` is the actor that owns the entry: actor-language-table.cpp:198, 215. |
| K4 | `language: The new effective language of the actor.` (unchanged) | `language = GetEffectiveLanguage(actor)`, re-read on every loop pass: actor-language-table.cpp:210, 216. See R3. |
| S1 | `The signal is emitted when SetLanguage() changes the explicit language of this actor or an ancestor, when this actor or an ancestor is added to a parent, and when the default language changes, if the effective language then differs from the value last notified to this actor.` | **SetLanguage, only on change:** same value returns early at actor-impl.cpp:2093-2096. A change stores or clears the value (2098-2107), then walks the subtree and emits (2112-2117). The walk is `CollectLanguageChanges`, which collects an actor when `GetLastNotifiedLanguage != language` (actor-parent-impl.cpp:728-746, check at 730). **Attach:** `ActorParentImpl::AddChild` walks the attached subtree after the attach completes (actor-parent-impl.cpp:144-153). Callers: `Actor::Add` (actor-impl.cpp:1706-1709); `InsertAbove`/`InsertBelow` → `InsertChild` (actor-impl.cpp:1711-1719, 2471-2474) → `AddChild` (actor-parent-impl.cpp:521-528); `DevelActor::SwitchParent` → `Add` (actor-impl.cpp:1731-1736). **Default language:** `Core::SetDefaultLanguage` (core.cpp:82-85, core-impl.cpp:371-376) → `ActorLanguageTable::SetDefaultLanguage`, which compares every signal entry (actor-language-table.cpp:145-158) and emits (165). **Emit only while different:** EmitIfChanged loop (actor-language-table.cpp:210-217), which updates the value first through `SetLastNotifiedLanguage` (183-194, 212). **UTC:** utc-Dali-ActorLanguage.cpp:364 (SetLanguage on ancestor), 628 (Add), 696 (InsertAbove/Below), 734 (SwitchParent), 875-918 (default change; same value again → none, 912-915). |
| S2 | `It is not emitted when this actor or an ancestor is removed from its parent or the parent is destroyed.` | **No language code on any removal path:** `ActorParentImpl::Remove` (actor-parent-impl.cpp:158-209), `RemoveAll` (211-245), `Actor::Unparent` → `Remove` (actor-impl.cpp:513-522). **Parent destruction:** `~Actor` → `UnparentChildren()` (actor-impl.cpp:1661, 1763-1766) → `ActorParentImpl::UnparentChildren` (actor-parent-impl.cpp:303-312) → `SetParent(nullptr)` (actor-impl.cpp:2169-2231). `~Actor` only erases the destroyed actor's own entries through `RemoveActor` (actor-impl.cpp:1666-1674, actor-language-table.cpp:168-181). Code comment: "Descendants are not notified" (actor-impl.cpp:1667). An attach whose callback removed the child skips the walk (actor-parent-impl.cpp:148). **UTC:** utc-Dali-ActorLanguage.cpp:764-818 (Remove, Unparent, RemoveAll, parent destruction), 820-873 (scene discard destroys the root layer). |
| S3 | `The first non-empty default language is not notified.` (verbatim from the old text) | `notify = mDefaultLanguageReceived` (actor-language-table.cpp:137), set to true at 139. When `!notify`, the last notified values are updated without emission (150-153). The first stored value is always non-empty: the default starts as the empty `ConstString` (`mString{nullptr}`, const-string.h:50, 263), empty input is normalized (actor-language-table.cpp:127-130), and an equal value returns early (131-134). **UTC:** utc-Dali-ActorLanguage.cpp:920-949. |
| K5 | `@SINCE_3_0.4` (unchanged) | Same tag as the other new APIs of the commit: actor.h:894, 903, 2296, 2314, 2329. |
| K6 | `@return The signal to connect to` (unchanged) | actor.cpp:1014-1017 → actor-impl.cpp:1443-1457. |
| K7 | `@pre The Actor has been initialized.` (unchanged; same as LayoutDirectionChangedSignal, actor.h:3161) | `GetImplementation` asserts on an empty handle: actor-impl.h:2706-2708. |

Why S1 keeps "value last notified" instead of only "changes" (alternative D below): after Remove() and then Add() back to the same language, the effective language changes twice but nothing is emitted, because the value last notified is unchanged. utc-Dali-ActorLanguage.cpp:780-784 covers this. With "changes" wording plus "not on removal", a reader would expect an emission at the re-add.

## 4. Dropped statements

| # | Dropped text (old line) | Why it can go | Remaining text still true? |
|---|---|---|---|
| D1 | "The effective language is compared with the value last notified to the actor, and the signal is emitted with the current effective language if they differ" (3175-3176) | Reworded into S1. "current" (the value at emission time) is an emission-timing detail. | Yes |
| D2 | "(Add(), InsertAbove(), InsertBelow())" (3177-3178) | "added to a parent" covers these. The list was also incomplete: `DevelActor::SwitchParent` attaches too (actor-impl.cpp:1731-1736, UTC :734-762). | Yes |
| D3 | "For an ancestor, the actor is compared only if neither the actor nor any actor between them has an explicit language." (3178-3179) | Traversal internal (actor-parent-impl.cpp:737-743). It cannot be observed; see R4. | Yes |
| D4 | "(Remove(), Unparent(), RemoveAll(), destruction of the parent)" (3180) | Shortened to "removed from its parent or the parent is destroyed". Parent destruction is kept because it is not a `Remove` call (no ChildRemoved) and it does change the effective language. | Yes |
| D5 | "the actor is compared at the next of these events that applies to it instead" (3180-3181) | Implied by S1: the comparison is always against the value last notified, so a missed change is reported at the next S1 event. | Yes |
| D6 | "An actor that has an explicit language on itself or an ancestor keeps its effective language when the default language changes, so it is notified then only if a callback changed the default language before a call in progress notified it." (3181-3184) | Re-entrancy and ordering detail. S1's rule already gives both outcomes, because SetDefaultLanguage compares every entry (actor-language-table.cpp:145-158). | Yes |
| D7 | "The order in which actors are notified of a default language change is unspecified." (3183-3184) | Ordering detail. The scan goes over an `unordered_map` (actor-language-table.cpp:145, actor-language-table.h:200). With no order documented, none can be relied on. | Yes |
| D8 | `@note` value last notified starts at the first call / connect before SetLanguage() (3190-3191) | Per instruction. See R1. | Yes, but see R1 |
| D9 | `@note` emission after traversal, value at emission start, same value for all callbacks, re-notification, non-returning loop (3192-3198) | Per instruction (emission order and re-entrancy). See R2 and R3. | Yes, but see R2 and R3 |
| D10 | `@note` inert signal when DALi is not running; thread safety (3199-3202) | Per instruction. See R5. | Yes |

## 5. Invariants and alternatives

Invariants the change must satisfy:
1. Only actor.h, and only lines HEAD added (hunk +3165,41). **Met:** old ranges 3175-3185 and 3190-3202.
2. Core docs do not describe adaptor or consumer behavior ("default language", no "application language", no "at startup"). **Met:** the new text names only SetLanguage(), parent attach/removal and the default language.
3. Keep `@brief`, the `@code` signature with its two parameter lines, `@SINCE_3_0.4`, `@return`, `@pre`, in the order LayoutDirectionChangedSignal uses (actor.h:3149-3163). **Met.**
4. Every sentence is true for the code. **Met:** section 3. Edge cases are in R2-R4.
5. No comment reflow: `.clang-format` has `ColumnLimit: 0` (line 131) and `ReflowComments: IndentOnly` (line 255). Widths stay within the block's existing widths. **Met:** at most 110.
6. No code or UTC change; no UTC build or run. **Met.**
7. `build/scripts/dali_env` is never touched or staged. **Met:** only actor.h is edited.
8. Wording matches core.h:307-308 ("differs from the value last notified to it", "first non-empty ... without emission"). **Met:** S1 and S3.

Alternatives considered:
- **A (chosen):** three sentences, each starting on its own line. S1 keeps "value last notified to this actor". Meets 1-8.
- **B:** greedy 4-line wrap, dropping "to this actor" to fit. Rejected: it loses the per-actor qualifier that core.h:308 uses ("to it"). That qualifier tells the reader the value is per actor, not per callback (see R1).
- **C:** keep the API lists `(Add(), InsertAbove(), InsertBelow())` and `(Remove(), ...)`. Rejected: longer, and the attach list is incomplete (SwitchParent).
- **D:** "emitted when the effective language changes" without "value last notified". Rejected: wrong for remove-then-re-add to the same language (utc-Dali-ActorLanguage.cpp:780-784), and it breaks invariant 4.

## 6. Consistency with the other docs in the same commit

| Doc | Statement | Result |
|---|---|---|
| core.h:302-311 `Integration::Core::SetDefaultLanguage` | "emitted on each actor whose effective language differs from the value last notified to it. The first non-empty language received is stored without emission." | Consistent with S1 (third trigger) and S3, in the same words. No edit. |
| actor.h:2286-2309 `SetLanguage` | `@see LanguageChangedSignal()`. Setting the current default makes it explicit, "no longer follows later changes of the default language" | Consistent: the effective language is then unchanged by a default change, so S1 emits nothing. No edit. |
| actor.h:2311-2320 `GetLanguage` | no signal statement | No edit. |
| actor.h:2322-2334 `GetEffectiveLanguage` | the default language "is an empty string until it is set" | Consistent with S3 ("first non-empty"). No edit. |
| actor.h:896-905 `INHERIT_LANGUAGE`, :894 type alias, :272 signal table row | no emission rule | No edit. |
| actor-impl.h:1957-1960 | `@copydoc Dali::Actor::LanguageChangedSignal()` | Picks up the shorter text. The inert-signal behavior stays explained by the code comment at actor-impl.cpp:1448-1451. No edit. |
| actor-language-table.h:107-113, 129-134, 136-139, 189-193 | internal: baseline at the first call, collect-then-emit order, recompute before each emission | Internal docs may describe internals. They match the code and do not contradict the public text. No edit. |
| actor-parent-impl.h:286-295 `CollectLanguageChanges` | internal: explicit subtrees skipped, no callback during the walk | No edit. |
| Code comments actor-impl.cpp:1666-1668, 2109-2111; actor-parent-impl.cpp:144-146 | internal | No edit. |
| Commit message | "LanguageChangedSignal() reports changes on set, attach and default language change." | Still accurate. Message unchanged. |
| UTC comments, e.g. utc-Dali-ActorLanguage.cpp:902 "The order of the actors is not specified", :561 InitialValueP | describe behavior | Still true. Some now test behavior that is not in the public doc (R6). No UTC change (user decision). |

No inconsistency requires an edit outside actor.h.

## 7. Documents outside the repo

**`/home/jae/ai/locale-subtree-design.md` line 104 becomes inaccurate.** The public doc will no longer contain the section-2 rule word for word: the ancestor condition, the explicit-language-on-default-change detail, the API lists and the catch-up sentence are gone. Replace the whole line 104 with this exact line, to apply after the amend:

```
- `Actor::LanguageChangedSignal` 문서에는 2장의 변경 signal 규칙 중 언제 오는지, 떼어 내거나 부모가 소멸할 때는 오지 않는다는 것, default language가 처음 정해질 때는 알리지 않는다는 것만 적습니다. 순회 시점, 알리는 순서, 처리기 안에서 바꿀 때의 동작처럼 구현 순서에 달린 내용과 마지막으로 알린 값의 처음 값, Core가 없을 때의 동작은 적지 않습니다.
```

The other design-doc lines stay accurate, because they describe the unchanged behavior, not the public doc text: 16, 43 (section 2 keeps the full rule), 90 (`// see the rules in section 2`), 222, 224, 250, 274-275, 288-293.

**`/home/jae/ai/pr-actor-language-core.md` stays accurate.** No edit is needed:
- line 4: triggers and comparison with the value last notified;
- line 11: first non-empty value not notified;
- line 14: detach, parent destruction and Scene teardown do not send, with catch-up later;
- line 15: inert signal without Core;
- line 20: "connect before SetLanguage".

All of these describe code behavior, which does not change. None of them claims to quote the public doc.

## 8. Verification (Implementer gates; no UTC build or run)

Pre-check by the Architect, with the repo untouched: an overlay copy of actor.h with the after block, at `/tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad/signal-doc/overlay/`, gave:
- `diff -U0` against the repo: exactly the two hunks above;
- `clang-format --style=file --lines=3165:3185` on it: no change;
- `actor.cpp` compiled against it, and `-M` confirmed the overlay header was used: OK.

At HEAD, `git clang-format --diff HEAD~1 -- dali/public-api/actors/actor.h` prints "clang-format did not modify any files".

```bash
cd /home/jae/dali/dali-core
D=/tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad/signal-doc
# V1 scope: only actor.h modified (leave build/scripts/dali_env alone if it shows up)
git status --short                       # expect: " M dali/public-api/actors/actor.h"
git diff --stat                          # expect: 1 file changed, 5 insertions(+), 24 deletions(-)
git diff -U0 -- dali/public-api/actors/actor.h | grep '^@@'
                                         # expect exactly: @@ -3175,11 +3175,5 @@ ... and @@ -3190,13 +3183,0 @@ ...
# V2 exact text: the block equals section 2 (after.txt holds the same bytes)
sed -n '3165,3185p' dali/public-api/actors/actor.h | diff - "$D/after.txt" && echo BLOCK_OK
awk 'NR>=3165 && NR<=3185 && (length($0)>114 || /\t/ || / $/)' dali/public-api/actors/actor.h   # expect no output
# V3 format gate
git clang-format --diff HEAD~1 -- dali/public-api/actors/actor.h   # expect: clang-format did not modify any files
# V4 compile gate (one TU that includes actor.h; bash, since zsh does not word-split)
bash "$D/compile-actor.sh"               # expect: COMPILE_OK <bytes> bytes
```

If the scratchpad was cleared, the after text is section 2 of this file. `compile-actor.sh` is:

```bash
#!/bin/bash
# Compiles one TU that includes dali/public-api/actors/actor.h with the dali3-core flags.
set -euo pipefail
SCR=/tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad/signal-doc
FLAGS=/home/jae/dali/lang-build/core/CMakeFiles/dali3-core.dir/flags.make
DEFS=$(sed -n 's/^CXX_DEFINES = //p' "$FLAGS")
INCS=$(sed -n 's/^CXX_INCLUDES = //p' "$FLAGS" | sed 's#/home/jae/dali/dali-core-language#/home/jae/dali/dali-core#g')
CXXF=$(sed -n 's/^CXX_FLAGS = //p' "$FLAGS")
mkdir -p "$SCR"
cd /home/jae/dali/dali-core
# shellcheck disable=SC2086
/usr/bin/c++ $DEFS $INCS $CXXF -c dali/public-api/actors/actor.cpp -o "$SCR/actor.o"
echo "COMPILE_OK $(stat -c %s "$SCR/actor.o") bytes"
```

## 9. Risks

- **R1 (medium): the start value of "the value last notified" is no longer stated.** The dropped first `@note` gave it.
  - Code: the start value is the effective language at the first `LanguageChangedSignal()` call (actor-language-table.cpp:92-104, line 97).
  - The value is also updated when no callback is connected: `SetLastNotifiedLanguage` runs before the `Empty()` check (actor-language-table.cpp:212-213).
  - A reader who assumes "nothing notified yet" may expect a first emission at the next `Add()` or `SetLanguage()` that keeps the language, or may expect changes made before connecting to be reported. Neither happens: utc-Dali-ActorLanguage.cpp:558-590 (InitialValueP), 592-626 (WithoutSlotP).
  - core.h:307-308 already uses the same phrase without a start value, so the two docs stay consistent.
  - Not re-added, per instruction. If the user wants to close the gap, the smallest fix would be to add "(initially the effective language when this method is first called)" to S1. That is the user's decision.
- **R2 (low): S2 against re-entrant emissions.** Each emission recomputes the effective language right before it is sent (actor-language-table.cpp:117-123, 210). So when a callback removes an actor during an emission in progress, the rest of that emission, or its re-check loop, can report the post-removal value.
  - S2 still holds in the sense that a removal never starts an emission. S1's "then" covers using the state at emission time.
  - The old body had the same sentence; the dropped `@note` 2 explained the interplay. UTC: utc-Dali-ActorLanguage.cpp:1134-1184 (CallbackMoveP).
- **R3 (low): K4 "The new effective language" in re-entrant cases.** All callbacks of one emission receive that emission's value, even after an earlier callback changed the language. A new emission with the newest value follows (actor-language-table.cpp:210-217).
  - A callback that changes the language on every call makes the starting call never return. That hazard is no longer documented.
  - Nothing remaining is wrong in the normal case.
- **R4 (low): D3, skipping subtrees that have an explicit language, cannot be observed.**
  - An actor under an explicit language `E` takes its effective language from `E`, so changes above `E` cannot change it.
  - Its value last notified already equals its effective language. A value goes stale only through removal (or parent destruction), and only while no explicit language is on the path between the actor and its detached top actor.
  - Any later `SetLanguage()` on that path, or any attach of that path, walks down to the actor, because nothing on the path skips it (actor-parent-impl.cpp:730-743). A default change compares every entry (actor-language-table.cpp:145-158).
  - UTC: :459-489 (explicit subtree skipped), :518-556 (stale value after Remove caught by SetLanguage).
  - Only exception: a callback that throws stops `Emit` (actor-language-table.cpp:117-123) and leaves the rest of the collected list stale. The old doc did not cover this case either.
- **R5 (low): behavior without a Core on the calling thread is now undocumented in the public header** (inert signal, actor-impl.cpp:1443-1457). No remaining sentence contradicts it, and the `@pre` remains.
- **R6 (low): some UTCs check behavior that is no longer in the public doc** (InitialValueP, WithoutSlotP, the re-entrancy tests at :1058-1266). They stay valid. No UTC change, per the user's decision.

## 10. After approval (not part of the Implementer stage)

- Amend only actor.h into the Gerrit change: `git add dali/public-api/actors/actor.h && git commit --amend --no-edit`. This keeps the Change-Id; the commit message is still accurate. Never use `-a`, and never stage `build/scripts/dali_env`.
- Apply the design-doc line from section 7 to `/home/jae/ai/locale-subtree-design.md:104`. No PR-description edit is needed.
