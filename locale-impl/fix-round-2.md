# Fix round 2: implementation notes

Worktree changes only. Nothing was committed, built, compiled or run. Formatting was checked with
`git clang-format --diff` in both worktrees ("did not modify any files"). Identifiers were checked with grep
against the committed sources. Line numbers below are in the working-tree files.

## Commit grouping

| Target | Files |
|---|---|
| New dali-core commit F (before C1), item 1 | `dali/internal/common/const-string.cpp`, `automated-tests/src/dali-internal/utc-Dali-Internal-ConstString.cpp` |
| dali-core C1 amend, items 3-5 | `dali/public-api/actors/actor.h`, `automated-tests/src/dali/utc-Dali-ActorLanguage.cpp` |
| dali-adaptor A2 amend, item 2 | `dali/internal/accessibility/bridge/bridge-accessible.cpp` |

F touches no file that C1 touches, so F can be placed under C1 without conflicts.

## Item 1: ConstString long strings (commit F)

### `dali/internal/common/const-string.cpp`

- `:26` `#include <limits>` (for `std::numeric_limits`).
- `:36` `constexpr size_t ARENA_PAGE_SIZE = 4096;` at namespace scope. It replaces the local `pageSize` in `EnsureSpace()` (`:80-86`), because `Allocate()` needs it too. The name avoids `PAGE_SIZE`, which some libc headers define as a macro.
- `:53-77` `ArenaAllocator::Allocate`: new branch `:57-65`:
  ```cpp
  if(size + mask > ARENA_PAGE_SIZE)
  {
    char* block = new char[size + mask];
    mPages.push_back(block);
    return block + ((~reinterpret_cast<uintptr_t>(block) + 1) & mask);
  }
  ```
  The page path after it is unchanged (only the aligned `mask` declaration lost its column alignment).
- `:96` `StringEntry(uint32_t)`, `:139` `StringEntry(static_cast<uint32_t>(length))`, `:150` `uint32_t mStringLength`.
- `:135-136` (beyond the plan, flagged): `DALI_ASSERT_ALWAYS(length <= std::numeric_limits<uint32_t>::max() - sizeof(StringEntry) - alignment && "String is too long");`. See "Range" below. Drop these 2 lines and `:26` if the plan must be followed literally.

### Why the dedicated-block path is correct

- Threshold. For a fresh page, `alignedOffset <= mask`, so a request with `size + mask <= 4096` always fits in a fresh page. Every other request takes the dedicated branch. So the page path can no longer move `mCursor` past `mEnd`. The negative `mEnd - mCursor` that later wrote every small string out of bounds can no longer occur.
- Alignment. The block has `size + mask` bytes. The returned pointer is `block + off` with `off = (-block) & mask <= mask`, so it is aligned to `alignment` (a power of two: `alignof(StringEntry)`), and `ptr + size <= block + mask + size`, which is the end of the block. This does not depend on the alignment that `new[]` gives.
- Freeing. The block comes from `new char[]` and is stored in `mPages`. `~ArenaAllocator` calls `delete[]` on every element (`:46-52`), which matches. The pool is a function-local static, so blocks live as long as the interned strings, like the pages.
- No change for small strings. Requests with `size + mask <= 4096` take exactly the old code path. The dedicated branch does not touch `mCursor`/`mEnd`, so small strings keep filling the current page. Exception safety is the same as `EnsureSpace()` (`new` then `push_back`).
- Threshold today: `alignof(StringEntry) == 4`, so mask is 3, and strings of 4089 bytes or more get a block (allocSize `4 + length + 1`).

### Why the widened length is correct

- `StringEntry` is used only in this file (grep: no other match in the repo). `GetStringData()` (`this + 1`) and `GetStringEntryFromData()` (`- sizeof(StringEntry)`) both follow `sizeof(StringEntry)`, which is now 4. `Create()` uses `alignof(StringEntry)`, now 4, for the placement.
- `getStringLength()` returns `size_t` from the `uint32_t` member, and `ConstString::GetLength()` (`:337`, unchanged) returns that value. `GetString()` builds the `string_view` from it, and `FindBucket()` compares `name == bucketItem->GetString()`. So lengths of 65536 or more no longer truncate, and the second interning of a long string finds the first one again. The hash (`std::hash<std::string_view>` of the input) does not use the stored length.
- Memory: every entry header grows from 2 to 4 bytes, and the entry alignment from 2 to 4 (up to 2 more padding bytes). For a pool of a few thousand property names this is a few KB.

### Range (the added assert)

- `Dali::StringView::Size()` is `uint32_t` (`dali-string-view.h:110`), so `Actor::SetLanguage` can pass up to `2^32 - 1` bytes, and internal `std::string_view` callers can pass more on 64-bit.
- Without a bound, `static_cast<uint32_t>(allocSize)` truncates for `length >= 2^32 - 5` (heap overflow again), and `size + mask` in `Allocate()` can wrap on 32-bit.
- The assert keeps `allocSize + alignment - 1 <= UINT32_MAX` and the stored length lossless. It runs only when a new string is created, and it throws before anything is allocated. `Intern()` holds a `lock_guard`, and the only state written before the throw is a hash slot of an empty bucket, which is ignored while the bucket is empty.
- The bound is not a constant expression and is not always true for 32-bit or 64-bit `size_t`, so there is no `-Wtype-limits` warning.

### Tests: `automated-tests/src/dali-internal/utc-Dali-Internal-ConstString.cpp`

- `:2` copyright year 2020 → 2026.
- `:51-104` helpers in the anonymous namespace:
  - `RepeatedAlphabet(size_t)` makes deterministic content.
  - `TestLongString(size_t)` interns a small string, then the long string. It checks `GetLength()`, the content, and the terminating `'\0'`. It interns the same content from another buffer with `SetString(std::string_view)` and checks the same pointer and `operator==`. It interns 200 small strings (about 8.8 KB, so the current page fills and new pages open after the block) and checks every value, the earlier small string and the long string again.
- `:219-235` `UtcDaliConstStringLongerThanPage` (5000) and `UtcDaliConstStringLongerThan65535` (70000). The names are unique in `automated-tests/src` (grep), and they match `retriever.sh` (`int Name(void)`). `tct-dali-internal-core.h` is generated (`automated-tests/build.sh:41`), so there is no registration to add.
- Content checks use `DALI_TEST_CHECK(view == text)`, so a failure does not print 70000 characters.
- How well they catch the old code:
  - 70000 fails on the old code: the stored length is 4464, and the 66 KB overflow probably crashes first.
  - 5000 overflows a heap block by about 900 bytes, and the small strings after it land further out. It usually crashes, but only ASAN or valgrind make that certain.
- The harness forks every case (`test-harness.cpp:312-332`), so each case starts with a fresh pool.

## Item 2: accessibility locale without an explicit language (A2 amend)

`dali/internal/accessibility/bridge/bridge-accessible.cpp:59-80` (`AddLocaleAttribute`). The hunk is `:61-71`:

```cpp
// The nearest explicit language from the object's actor up to its root; the application locale without one.
std::string locale = Dali::Internal::Adaptor::Locale::GetLocaleName();
for(; actor; actor = actor.GetParent())
{
  Dali::String language = actor.GetLanguage();
  if(!language.Empty())
  {
    locale = Dali::Integration::ToStdString(std::move(language));
    break;
  }
}
```

- Behaviour: the value is the first non-empty `Actor::GetLanguage()` from the object's actor up through `Actor::GetParent()`. With no actor, or no explicit language in the chain, it is `Locale::GetLocaleName()` (`LocaleState`), exactly as before A2. So `TextAbstraction::SetLocale` is followed again (A1), and design §7 ("the same value as today without an explicit language") holds literally.
- When a language is explicit, the value equals Core's effective language, because both take the nearest explicit language (`actor-language-table.cpp:76-90`).
- The call sites (`GetReadingMaterial`, the root-layer branch of `GetAttributes`), the empty-value erase and the comment style are unchanged.
- Includes: `string-utils.h` is still used (`ToStdString(String&&)`, core `string-utils.h:60`), and so is `locale-context.h`. Nothing became unused.
- Cost per level: a bit test in `Internal::Actor::GetLanguage()` (`actor-impl.cpp:2113-2117`; no table access for actors that inherit), an empty `Dali::String` (inline storage, `dali-string.h:311`, no heap) and a handle copy from `GetParent()`.
- Off the event thread, `GetLanguage()` returns `""`, so the value falls back to `LocaleState` instead of erasing the attribute.
- Commit message of A2 must change. It still says "holds the effective language of the object's actor". Suggested text:
  ```
  Use the actor language for the accessibility locale

  dali.a11y.locale now holds the nearest explicit language of the object's
  actor or its ancestors, on the same objects as before. Without one, it
  keeps the application locale, as before.
  ```

## Item 3: root layer reset note (C1 amend)

`dali/public-api/actors/actor.h:2304-2307`. A new `@note` in `SetLanguage()`, right after the direction note:

> A root layer has no parent, so LayoutDirection::INHERIT does not restore its direction. After clearing the language of a root layer, set its direction explicitly: the direction of the application language is applied to root layers without an explicit language only at startup, when a window is added and when the application language changes.

- Verified basis:
  - `Actor::SetLayoutDirection(INHERIT)` → `SetInheritLayoutDirectionEnabled(true)` re-inherits only with a parent (`actor-impl.cpp:2043-2067`).
  - The adaptor writers are `SetupSystemInformation()` ← `Start()` (`adaptor-impl.cpp:342-350, 434-438`), `AddWindow` (`:707-710`) and `UpdateLocale` → `SetRootLayoutDirection` (`:1591, 1640-1651`).
- No dali-adaptor API is named.

## Item 4: signal doc statements (C1 amend)

`dali/public-api/actors/actor.h:3182-3192` (main paragraph), `:3199-3205` (F2 note), `:3206-3209` (F6 note). `@SINCE_3_0.4` and the brief/code/params/notes structure are unchanged.

- F3, two sentences:
  - "when SetLanguage() on the actor or one of its ancestors changes the effective language of the actor". It used to say "is called on"; an equal-effective call does not compare (`actor-impl.cpp:2105`).
  - The explicit-language sentence now says that such an actor keeps its effective language on an application language change, "so it receives the signal then only if the value last notified to it is already outdated (e.g. it or an ancestor was removed from a parent and it has not been compared since)".
  - "with the current effective language" states the value sent.
- F3, extra precision (beyond the finding, same class): the attach clause now reads "when the actor is added to a parent (...) or an ancestor is added and neither the actor nor any actor between them has an explicit language".
  - `CollectLanguageChanges` always compares the start actor and skips children that have an explicit language, together with their subtrees (`actor-parent-impl.cpp:728-746`).
  - The old wording promised a comparison for an explicit descendant with an outdated value. Example: X is under R, R is removed, X.SetLanguage(current application language), then R is added. X is not compared, and only a later application language change catches it up.
- F7: "The order in which actors are notified of an application language change is unspecified." (`unordered_map` scan, `actor-language-table.cpp:145`).
- F2: the note now says that each emission passes the effective language at the moment it starts, and that all callbacks of one emission receive the same value. If a callback changes the actor's effective language, the callbacks after it still receive the value of that emission, and the actor is notified again with the newest value after the callbacks return (`actor-language-table.cpp:210-218`, `BaseSignal::EmitInternal`). The "never returns" sentence is kept.
- F6: "Connecting to it and disconnecting from it remain safe on the event thread; this signal is shared by all actors and is not thread-safe." (one process-wide inert signal, `actor-impl.cpp:1446`). "event thread" is already used in public headers (`dali-common.h:163`).
- `Integration::Core::NotifyApplicationLanguageChanged`'s doc ("emitted on each actor whose effective language differs from the value last notified to it") was already accurate and was not touched (C1 scope rule). Internal headers use `@copydoc`.

## Item 5: discriminating tests (C1 amend)

`automated-tests/src/dali/utc-Dali-ActorLanguage.cpp`

### T1 `UtcDaliActorLanguageChangedSignalInitialValueP` (`:500-532`)

The no-op `parent.SetLanguage("ar_EG")` after `Connect` is replaced (`:518-523`) by `otherParent.SetLanguage("ar_EG"); otherParent.Add(child);` with `records.size() == 0`. The last step is now `otherParent.SetLanguage("ja_JP")` (`:525`). The equal-value early return is still covered by `WithoutSlotP` (`:549`, `:552`).

Hand trace against C1:

1. The application language becomes "ko_KR" silently.
2. `parent.Add(child)`: no traversal, because there is no signal entry.
3. `parent.SetLanguage("ar_EG")`: no traversal, because there is no signal entry.
4. Signal retrieval: last notified = effective = "ar_EG" (`actor-language-table.cpp:92-104`).
5. `otherParent.SetLanguage("ar_EG")`: the traversal starts at `otherParent`, which has no signal, and finds no children.
6. `otherParent.Add(child)`: `AddChild` removes child from `parent` (no emission), then traverses from child (`actor-parent-impl.cpp:144-153`). The effective language "ar_EG" equals the last notified value, so 0 records.
7. `otherParent.SetLanguage("ja_JP")`: child is collected and emitted "ja_JP", so 1 record {child, "ja_JP"}.

- If the initial value were the application language ("ko_KR") or empty, step 6 would emit "ar_EG", and the new check would fail.
- Step 5 cannot emit to child, because child was still under `parent` then.
- Teardown: `otherParent` is destroyed first (explicit entry removed, child unparented without emission), then child (entry erased, the recorder is disconnected while `records` is alive), then `parent`.

### T2 `UtcDaliActorLanguageChangedSignalCallbackDestroyP` part 1 (`:1137-1164`)

Added `bool aliveInCallback` (`:1145`), captured with `&weakDropped` (`:1147`). After `dropped.Reset()`, the callback sets `aliveInCallback = static_cast<bool>(weakDropped.GetHandle())` (`:1154`, `BaseHandle::explicit operator bool`, `base-handle.h:278`). The test checks `DALI_TEST_CHECK(aliveInCallback)` after `SetLanguage` (`:1160`).

Hand trace against C1:

1. `parent.SetLanguage("ar_EG")` collects `[first, dropped]` as `ActorPtr`.
2. In `first`'s callback, `Unparent()` and `Reset()` leave `dropped` with one reference, held by the collected `ActorPtr`. So `WeakHandleBase::GetBaseHandle()` (`weak-handle.cpp:155-158`; it is cleared only by `ObjectDestroyed`) returns a handle, and `aliveInCallback` is true.
3. `EmitIfChanged(dropped)`: the detached `dropped` now has effective "ko_KR", which equals its last notified value, so it emits nothing.
4. The `ActorPtr` list is freed, so `dropped` is destroyed. The existing checks (0 records, `!dropped`, `!weakDropped.GetHandle()`) still hold.

If `Emit` held raw pointers, `dropped` would be destroyed inside the callback and `aliveInCallback` would be false. The lambda captures only block locals, it is destroyed with `first` when `parent` is released at the end of the block, and it is never invoked after the block.

## Not covered (unchanged)

No dali-adaptor test covers `AddLocaleAttribute` (A3).

## Suggested message for the new commit F

```
Store long strings in ConstString without overflowing the arena

A string that did not fit in a 4096-byte page was written past the page,
and lengths of 65536 or more were truncated. Such a string now gets its
own block, and the length is stored in 32 bits.
```
