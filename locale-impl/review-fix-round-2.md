# Review: locale fix round 2 (uncommitted working-tree changes)

Independent stage-3 review. Read-only: nothing was built, compiled or run. Tools used: `git diff`, `git show`,
`grep`, `sed`, `git clang-format --diff`, `git diff --check`.

| Target | Worktree | HEAD | Changed files |
|---|---|---|---|
| dali-core | `/home/jae/dali/dali-core-language` | `eb516792a` "Add language to Actor" | `dali/internal/common/const-string.cpp`, `automated-tests/src/dali-internal/utc-Dali-Internal-ConstString.cpp`, `dali/public-api/actors/actor.h`, `automated-tests/src/dali/utc-Dali-ActorLanguage.cpp` |
| dali-adaptor | `/home/jae/dali/dali-adaptor-language` | `116f5637d` "Use the actor language for the accessibility locale" | `dali/internal/accessibility/bridge/bridge-accessible.cpp` |

Line numbers refer to the working-tree files unless marked HEAD.

## Verdict: PASS

No BLOCKING finding. Three NON-BLOCKING items. None of them needs a code change in this round. NB1 must be
done when the commits are amended or created.

## Findings

### BLOCKING

None.

### NON-BLOCKING

**NB1. The adaptor commit message and PR text describe the HEAD behaviour, not the amended one.**
- Where:
  - Commit `116f5637d` message: "dali.a11y.locale now holds the effective language of the object's actor ...
    Objects without an actor keep the application locale."
  - `/home/jae/ai/pr-actor-language-adaptor.md`: Summary bullet 3 and Changes bullet 4 ("객체 actor의 effective
    language").
- Scenario: after the amend, an object with no explicit language on its actor or any ancestor gets
  `Locale::GetLocaleName()` (`bridge-accessible.cpp:62`). After `TextAbstraction::SetLocale`, that value differs
  from Core's effective language (A1), so "effective language of the object's actor" is no longer true.
- Refutation attempt: these texts are not part of the diff. They do ship with the amend, though, and
  `fix-round-2.md:94-101` already flags the message. The item stands as a process item.
- Fix:
  - Use the message suggested in `fix-round-2.md:96-100`.
  - Reword the two PR bullets: the nearest explicit language from the actor up through its ancestors, else the
    same LocaleState value as before.
  - The new dali-core commit F (ConstString) also needs its own PR text.

**NB2. The design doc now lags behind the corrected public doc.**
- Where, in `/home/jae/ai/locale-subtree-design.md`:
  - `:43` §2 "변경 signal": "그 actor나 조상에 SetLanguage를 부를 때", "그 actor나 조상이 부모에 붙을 때".
  - `:223` §5.1: "옛 값을 보내지 않습니다".
  - `:289` §6.5: "옛 값을 보내지 않고".
- Scenario:
  - §3 (`:104`) says the signal doc carries §2's rules as written.
  - The public doc now states the precise rules: SetLanguage compares only when it changes the effective language,
    an ancestor's attach reaches only actors with no explicit language in between, and the remaining slots of one
    emission receive that emission's value (`actor.h:3182-3192`, `:3199-3205`).
  - A reader of the design expects a comparison on every SetLanguage call and "never an old value".
- Refutation attempt: §6.4 (`:288`) already says "SetLanguage가 effective를 바꿀 때" and documents the skip of
  explicit descendants. So the design is inconsistent with itself rather than wrong about the code. Syncing it is
  still worthwhile.
- Fix (optional): one-line edits in §2, §5.1 and §6.5, and the same edits in
  `/home/jae/ai/locale-subtree-design-confluence.md`. No code change.

**NB3. Residual items outside this round's scope. They are recorded here and are not regressions.**
- F1, second half: every distinct language is still interned for the life of the process
  (`const-string.h:38-40`). The length cap in `SetLanguage`/`NotifyApplicationLanguageChanged` was not adopted.
  Long values now cost memory only; they no longer corrupt the heap.
- A3: no automated test runs `AddLocaleAttribute`.
  - The only adaptor UTC that mentions `GetAttributes` overrides it in a test Accessible
    (`automated-tests/src/dali-adaptor/utc-Dali-Accessibility.cpp:109`).
  - The new loop is therefore covered by no test. If dali-adaptor CI has a patch-coverage gate (not verified), its
    lines count as uncovered, as the HEAD line already did.
- F4, F5 and F8 are unchanged, as planned.

## Verification by item

### 1. ConstString (F1): `dali/internal/common/const-string.cpp`

**Threshold and block sizing** (`:57-64`)
- A request takes a dedicated block when `size + mask > ARENA_PAGE_SIZE`.
- A fresh page always fits a request with `size + mask <= 4096`, because `alignedOffset <= mask`. So the page path
  (`:66-76`) can no longer move `mCursor` past `mEnd`. The old failure was `EnsureSpace()` followed by no
  re-check (HEAD `:50-64`).
- With `alignof(StringEntry) == 4`, strings of 4089 bytes or more take a block. Lengths 4089 to 4091 would still
  fit a fresh page, so this is conservative, not wrong.

**Alignment** (`:63`)
- The offset is `(-block) & mask`, and it is at most `mask`.
- So the returned pointer is aligned, and `ptr + size <= block + size + mask`, which is the end of the block.
- This holds for any alignment that `new[]` gives.

**Freeing and cursor**
- The block comes from `new char[]` and is stored in `mPages`. `~ArenaAllocator` calls `delete[]` on it
  (`:46-52`), which matches.
- The branch does not touch `mCursor`/`mEnd`, so later small requests keep filling the current page.
- Exception paths:
  - `bad_alloc` propagates out of `Intern()`, and the `lock_guard` unlocks.
  - The bucket stays null. The stale hash slot is ignored, because `FindBucket` checks `!bucketItem` first
    (`:234-238`).
  - A `push_back` failure leaks the block. `EnsureSpace()` has the same pattern.

**Small strings unchanged**
- They take the old code path.
- The only change is the entry layout: a 4-byte header with 4-byte alignment instead of 2 and 2, about 3 bytes more
  per entry.
- `StringEntry` and `ArenaAllocator` are local to this file (grep).
- `const-string.h` exposes only the `mString` pointer, so no inline code depends on the layout.
- `IndexedConstStringMap` orders keys by pointer value (`indexed-const-string-map.h:36-39, :89`), so alignment does
  not matter there.
- No other code hashes `ConstString` pointers (grep).

**Every use of the length type**
- The constructor takes `uint32_t` (`:96`), the member is `uint32_t` (`:150`), and `Create` casts with
  `static_cast<uint32_t>(length)` (`:139`).
- `getStringLength()` returns `size_t` (`:100-103`), and `GetString()` and the `FindBucket` comparison use it
  (`:109-112`, `:243`).
- `ConstString::GetLength()` is at `:337-340`.
- `ToStringView` casts to `uint32_t` (`actor-language-table.h:41`), and the assert makes that cast lossless.
- The hash is computed from the input view, not from the stored length (`:224`).

**The added `DALI_ASSERT_ALWAYS` (`:135-136`) is correct and appropriate. Keep it.**
- Bound: `length <= UINT32_MAX - 4 - 4`, which equals `allocSize + mask <= UINT32_MAX`. This is exactly the
  largest value for which `size + mask` (`:59`, `:61`) cannot wrap on a 32-bit `uintptr_t`. It also makes both
  `static_cast<uint32_t>` calls lossless, and `allocSize` is used only after the check.
- It runs only when a new entry is created, never on lookups.
- No deadlock: `DaliAssertMessage` and `DaliException` do not intern strings while `mMutex` is held
  (`dali-common.cpp:46, 99-125, 144-153, 161-168`; no `ConstString` in that file).
- It matches the existing `DALI_ASSERT_ALWAYS(mTable && ...)` in the same file (`:216`, `:276`).
- No warning by inspection:
  - The bound uses the non-constant `alignment`, and it is never the maximum value of `size_t`.
  - `&& "..."` is the existing idiom in this file.
- The macro sits on one line, so every insert covers it for line coverage.

**Compile by inspection**
- The library flags are `-Wall -Wextra -Wold-style-cast -Werror -Werror=shadow` (`build/tizen/CMakeLists.txt:25,
  188, 193, 196`).
- `<limits>` is added (`:26`).
- `uintptr_t` and `size_t` are both unsigned, so there is no sign-compare warning.
- The new locals `block` and `page` shadow nothing.
- There is no C-style cast.
- `ARENA_PAGE_SIZE` appears nowhere else in the repo (grep).

**Tests** (`utc-Dali-Internal-ConstString.cpp:51-104, 219-235`)
- Compile:
  - `ConstString(const std::string&)` resolves to the `std::string_view` constructor. Neither `Dali::StringView`
    nor `Dali::String` has a `std::string` constructor (`dali-string-view.h:54-93`, `dali-string.h:63-119`).
    The existing stress test already relies on this (`:199`).
  - `DALI_TEST_EQUALS(size_t, size_t)` picks the generic template (`dali-test-suite-utils.h:134-148`,
    `test-compare-types.h:24-28`).
  - `DALI_TEST_CHECK` throws, so it works inside a helper (`:110-120`).
  - The suite flags are `-Wall -Werror` (`automated-tests/src/dali-internal/CMakeLists.txt:94`).
- Pass by hand trace:
  - 5000 bytes: `allocSize` 5005, block 5008.
  - 70000 bytes: `allocSize` 70005, block 70008.
  - In both cases the stored length, the content, the terminator at `[length]`, the same pointer on re-intern,
    and 200 later small strings (about 9 KB) are all intact.
- Fail on HEAD:
  - 70000 fails deterministically, because the stored length is 70000 & 0xFFFF = 4464 and the re-intern misses.
  - 5000 depends on detecting the heap overflow. The checks after it make detection likely, and the 70000 case
    covers the same path.
- Registration:
  - Both names are unique in `automated-tests/` (grep).
  - They match `retriever.sh:76/102/144` (`int Name(void)` at the end of the line). The helpers match no pattern.
  - `tct-dali-internal-core.h` is generated (`automated-tests/build.sh:41`).
  - The file is listed in the suite (`CMakeLists.txt:15`).

### 2. Accessibility (A1): `bridge-accessible.cpp:59-80`

- The value starts as `Locale::GetLocaleName()` (`const std::string&`, `locale-context.h:55`).
- The loop walks `actor` → `GetParent()` (`actor.h:1121`) and takes the first non-empty `GetLanguage()`
  (`actor.h:2326`, `String::Empty()` at `dali-string.h:153`).
- Cases:
  - No actor: the loop does not run, and the value is LocaleState, as before.
  - Parentless actor or root layer: one iteration, then `GetParent()` returns an empty handle.
  - Explicit language on the actor itself or on an ancestor: the nearest one, which equals Core's effective
    language (`actor-language-table.cpp:76-90`).
  - Empty values: an empty `GetLanguage()` is skipped. An empty final value erases the attribute (`:72-75`),
    as before.
  - Off the event thread, `GetLanguage()` returns "" because there is no table (`actor-impl.cpp:2113-2117`), so the
    value falls back to LocaleState.
- `GetImplementation` is never called on an empty handle (`actor.cpp:723-726`), because the loop condition checks
  the handle first.
- Design §7 (`design.md:300`) holds literally, and A1 is fixed: `TextAbstraction::SetLocale` is reflected again for
  objects without an explicit language.
- Compile:
  - `ToStdString(String&&)` is exported (`string-utils.h:60`). An rvalue `String` prefers it over the
    `const String&` and `StringView` overloads.
  - `std::move` was already used in this function.
  - The flags are `-Wall -Werror -Werror=shadow` (`build/tizen/CMakeLists.txt:30, 320`). No variable named
    `language` exists at namespace scope in the included headers (grep).
  - Both includes are still used.
- Cost: one bit test and a handle copy per ancestor, only on the accessibility D-Bus path. Design §1 ("필요하면
  `GetLanguage()`로 조상을 확인합니다", `:28`) endorses this walk.

### 3. Root-layer note (A2): `actor.h:2304-2307`

- "No parent, so INHERIT does not restore":
  - `SetLayoutDirection(INHERIT)` → `SetInheritLayoutDirectionEnabled(true)` re-inherits only `if(inherit &&
    mParent)` (`actor-impl.cpp:2043-2067`).
  - A root layer cannot be added to a parent (`actor-parent-impl.cpp:73`).
- "Applied ... only at startup, when a window is added and when the application language changes":
  - The only writers of a root layer's `LAYOUT_DIRECTION` are `adaptor-impl.cpp:709` and `:1650` (grep).
  - They are reached from `Start` → `SetupSystemInformation` → `SetRootLayoutDirection` (`:350, :437`), from
    `AddWindow` (`:707-710`) and from `UpdateLocale` (`:1591`).
  - Each writer skips root layers that have an explicit language.
  - This matches design §5.4 (`:280-281`).
- No dali-adaptor API is named in dali-core headers: grep of `actor.h` and `core.h` for
  `LocaleContext|Adaptor|SetApplicationLocale|UpdateLocale` finds nothing.

### 4. Signal doc (F2, F3, F6, F7 and the reworded attach sentence): `actor.h:3182-3209`

- "SetLanguage() ... changes the effective language of the actor" (F3):
  - The traversal runs only when the caller's effective language changes (`actor-impl.cpp:2104-2110`).
  - A descendant is reached exactly when it inherits from the caller (`actor-parent-impl.cpp:737-743`).
  - When `IsTraversalRequired()` is false (`actor-language-table.cpp:112-115`), no actor can be outdated.
- Attach sentence (beyond the plan): `AddChild` compares the attached actor itself, whatever its own language, and
  skips descendants that have an explicit language, together with their subtrees (`actor-parent-impl.cpp:147-153,
  728-746`). "neither the actor nor any actor between them has an explicit language" describes this exactly.
- Explicit-language actor on an application change (F3): the scan compares every entry, explicit ones included
  (`actor-language-table.cpp:145-158`). So such an actor is notified only when it is stale. The example "removed
  from a parent and not compared since" covers both F3 scenarios.
- "Order ... unspecified" (F7): the scan iterates an `unordered_map` (`actor-language-table.cpp:145`).
- F2 note:
  - `EmitIfChanged` reads the language before each emission and passes one value to every slot.
  - A nested emission for the same actor returns early on `emitting`.
  - The loop then re-emits the newest value (`actor-language-table.cpp:196-219`).
- F6 note: the inert signal is one process-wide object (`actor-impl.cpp:1437-1451`). "safe on the event thread;
  ... not thread-safe" no longer claims general safety.
- No other public or internal doc still says "outdated value" or "does not receive" (grep). The
  `Integration::Core::NotifyApplicationLanguageChanged` doc (`core.h:302-312`) is consistent.

### 5. Tests T1 and T2: `utc-Dali-ActorLanguage.cpp`

**T1** (`:500-532`)
- Trace:
  1. "ko_KR" arrives silently.
  2. `parent.Add`/`SetLanguage("ar_EG")` traverse nothing, because no entry exists.
  3. The first `LanguageChangedSignal()` sets the last notified value to "ar_EG" (`actor-language-table.cpp:92-104`).
  4. `otherParent.SetLanguage("ar_EG")` has no children to visit.
  5. `otherParent.Add(child)` removes the child from `parent` without emission (`actor-parent-impl.cpp:86-88`), then
     compares the child: "ar_EG" == "ar_EG", so 0 records.
  6. `otherParent.SetLanguage("ja_JP")` gives 1 record {child, "ja_JP"}.
- Discriminates: if the initial value were "ko_KR" or empty, step 5 would emit "ar_EG" and the check at `:523`
  would fail.
- Teardown order: `otherParent`, `child`, `parent`, then `records`. No emission happens on these paths.

**T2 part 1** (`:1138-1164`)
- Trace:
  - The collected list is `[first, dropped]`, held as `ActorPtr`.
  - In the callback, `Unparent()` and `Reset()` leave one reference: the list's.
  - So `GetHandle()` is valid (`weak-handle.cpp:155-158`), and `aliveInCallback` is true. `explicit operator bool`
    is at `base-handle.h:278`.
  - `dropped` is then detached and "ko_KR" equals its last value, so there is no record. The list is released and
    `dropped` is destroyed, so the later checks hold.
- Discriminates: with raw pointers, `dropped` would reach 0 references at `Reset()`, and `aliveInCallback` would be
  false.
- Lifetime: the lambda captures block locals by reference. It is destroyed with `first` after those locals, but it
  is never invoked during teardown, because removal and destruction do not emit.

### 6. Hygiene

- `git clang-format --diff`: "did not modify any files" in both worktrees.
- `git diff --check`: clean in both worktrees.
- No unrelated hunk:
  - The `EnsureSpace` edit only reuses the new constant.
  - The `mask` line lost only its column alignment, now that a block separates it from the next declarations.
- Copyright: the test file goes from 2020 to 2026. The other changed files are already 2026.
- Commit F is independent: HEAD `eb516792a` does not touch `const-string.cpp` or its test (`git show --stat HEAD`).
  So F can be placed under C1.

## Considered and refuted (not reported)

- Root note, "only ... when the application language changes": `UpdateLocale` also re-applies the direction when a
  language event keeps the same locale (`adaptor-impl.cpp:1405-1408, 1572-1591`). That only re-applies the correct
  direction, so the advice stays right. No change needed.
- F6, "safe on the event thread" after DALi has stopped: the term means the thread that ran the application, which
  is the intended case of the F6 fix. Acceptable.
- 5000-character test without ASAN: see item 1. The deterministic 70000 case covers the same code path.
- Per-ancestor cost of the accessibility walk: see item 2. It is negligible on the D-Bus path, and the design
  endorses it.
