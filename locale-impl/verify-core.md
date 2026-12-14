# Independent verification: dali-core `eb516792a` "Add language to Actor" (library code only)

- Worktree: `/home/jae/dali/dali-core-language`, branch `AddActorLanguage`, HEAD `eb516792a` (clean), parent `9492eaff5`.
- Scope: every changed file outside `automated-tests/`.
- Method: read-only. Diff against the parent plus the surrounding code (`ActorParentImpl`, `Actor` ctor/dtor/`SetParent`, `Core` ctor/dtor, `ThreadLocalStorage`, `ConstString`, `BaseSignal`, `StringView`/`String`). Nothing was built, compiled or run. Behaviour contract: `/home/jae/ai/locale-subtree-design.md` §2, §4, §5, §6.
- Line numbers refer to the committed files at `eb516792a`.

Summary: no compile error, ABI break, `Internal::Actor` growth or regression for apps that do not use the feature. One BUG: memory corruption caused by long language strings. The root cause is an old defect in `ConstString`, but the new public API sends arbitrary-length strings into it. The rest are doc inaccuracies and low-probability robustness issues.

---

## Findings

### F1. BUG: a language string of 4094 bytes or more corrupts the heap. `ConstString` also interns every distinct value for the life of the process

- Where:
  - `dali/public-api/actors/actor.cpp:716-721` (`Actor::SetLanguage` interns the app string with `ConstString::SetString`)
  - `dali/internal/common/core-impl.cpp:371-376` (`Core::NotifyApplicationLanguageChanged` does the same)
  - Root cause, old code: `dali/internal/common/const-string.cpp:50-64` (`ArenaAllocator::Allocate`) and `:124` (`StringEntry(static_cast<uint16_t>(length))`)
- Why:
  - `ArenaAllocator` hands out 4096-byte pages. `Allocate()` never checks that `size` fits in one page. When the request does not fit, it opens a new 4096-byte page, returns its start and moves `mCursor` past `mEnd` (`:56-62`).
  - `StringEntry::Create` then copies `length` bytes into that page (`:127-130`). With `sizeof(StringEntry) == 2`, any string of 4094 bytes or more writes past the heap block.
  - Every later allocation then sees a negative `mEnd - mCursor`. Cast to `uintptr_t`, that is a huge number, so no new page is opened and each later interned string is written further out of bounds. Property-name lookups go through `KeyRef` (`object-impl.h:72-78`), so they keep corrupting the heap after the first bad call.
  - For 65536 bytes or more, the `uint16_t` length is also truncated. `GetLanguage()` then returns a cut string ("stored as given" no longer holds), and the pool never finds the same string again, so every call allocates a new copy.
- Scenario:
  - `actor.SetLanguage(Dali::StringView(buf, 5000))`.
  - A chat app that tags each message bubble's subtree with a language taken from message metadata turns this into remotely triggerable heap corruption.
  - The doc says "The actor stores the string as given without checking it" (`actor.h:2294`) and the Core doc says "stores the language as given" (`core.h:305`), so the contract accepts such input.
- Also: each distinct language is interned forever (`const-string.h:38-40`). Locale names form a small set, but values supplied by the app or the network grow memory without bound.
- Refutation attempt:
  - No length check exists on the path `Actor::SetLanguage` → `ConstString::SetString(StringView)` → `SetString(std::string_view)` → `StringPool::Intern` → `StringEntry::Create` (`const-string.cpp:162-183, 114-132, 327-337`).
  - Old public APIs reach the same defect (`Handle::GetPropertyIndex` with a long string key). This commit adds the first public API whose argument is naturally external data.
- Fix:
  - Reject over-long languages in `Dali::Actor::SetLanguage` and `Integration::Core::NotifyApplicationLanguageChanged`: log with `DALI_LOG_ERROR`, make the call a no-op, and document the limit in both headers. The limit can be small, e.g. 255 bytes; locale names are short.
  - Separately, fix `ArenaAllocator::Allocate` so that a request larger than a page gets a dedicated block, and assert or clamp `length <= UINT16_MAX`. The cap alone does not cover the old property-name path.

### F2. NIT (public doc): "never receives an outdated value" is false when the signal has more than one slot

- Where: `dali/public-api/actors/actor.h:3192-3194`. Behaviour: `actor-language-table.cpp:196-219` with `BaseSignal::EmitInternal` (`base-signal.cpp:407-447`).
- Scenario:
  - Actor A has slots S1 and S2, and its effective language becomes "ar_EG". `EmitIfChanged(A)` emits "ar_EG". S1 calls `A.SetLanguage("en_US")`, for example as a fallback.
  - The nested traversal collects A, and the nested `EmitIfChanged(A)` returns early because `emitting` is set.
  - `BaseSignal` then calls S2 with "ar_EG", although A's effective language is already "en_US". The loop then emits "en_US" to S1 and S2.
- Refutation attempt: `EmitInternal` calls every slot with the same arguments and has no way to stop an emission that is in progress. So the finding stands.
- Fix: reword the note: "each emission passes the effective language at the moment it starts; if a callback changes it, the remaining callbacks of that emission still receive that value, and a new emission with the new value follows."

### F3. NIT (public doc vs behaviour): `SetLanguage` that keeps the effective language compares nothing. A stale detached actor is caught up later by an unrelated application-language change, even when it has an explicit language

- Where: `actor-impl.cpp:2105` (traversal only when `newLanguage != oldLanguage`). Doc: `actor.h:3178-3180` ("compared ... when SetLanguage() is called on the actor or one of its ancestors") and `:3183-3185` ("An actor that has an explicit language on itself or an ancestor does not receive the signal when the application language changes").
- Scenario (the application language is "fr_FR"):
  - `p.SetLanguage("ja_JP")`. `x` connects to its signal. `p.Add(x)` emits "ja_JP".
  - `p.Remove(x)`: no emission, by design. x's last notified value stays "ja_JP".
  - `x.SetLanguage("fr_FR")`: the effective language goes from "fr_FR" to "fr_FR", so there is no traversal and no comparison. The doc says a comparison happens here.
  - `Core::NotifyApplicationLanguageChanged("de_DE")`: the scan (`actor-language-table.cpp:145-160`) finds x's effective "fr_FR" (explicit) ≠ last "ja_JP" and emits to x, although x has an explicit language.
  - The same happens when the call is `r.SetLanguage(<current app language>)` on a detached ancestor `r` of the stale actor.
- Refutation attempt: `SetLanguage` has no other comparison, and the scan does not skip actors that have an explicit language on themselves or an ancestor. The delivered value is correct; only the timing and the two doc sentences are wrong.
- Fix: keep design §6.4 and fix the doc:
  - "...when SetLanguage() changes the effective language of the actor or of an ancestor..."
  - Qualify the explicit-language sentence: "...unless the actor was removed from a parent after its last notification and has not been compared since".
  - Alternative (code): also traverse when only the explicit value changed. The equal-value early return at `actor-impl.cpp:2086-2089` keeps no-op calls cheap, but this deviates from the wording of §6.4.

### F4. NIT (design-level, the code follows design §6.7): the silent first application language also discards real pending differences

- Where: `actor-language-table.cpp:137-153` (`!notify` overwrites every entry whose effective language differs from its last notified value).
- Scenario (requires activity before the adaptor delivers its first value, so before `Adaptor::Start`):
  - `p.SetLanguage("ja_JP")`, then `p.Add(x)` emits "ja_JP".
  - `p.Remove(x)`.
  - The first application language "ko_KR" arrives: x's last notified value is silently set to "ko_KR".
  - `q.Add(x)` (q has no explicit language): last == effective, so nothing is emitted. x keeps showing Japanese text.
- The silence also follows the first non-empty value, not "the value at start". If `Adaptor::Start` ever sends "" (`setlocale` returns NULL in `EnsureLocale`), the first real `UpdateLocale` after start is silent. This is very unlikely, since `setlocale(LC_MESSAGES, NULL)` normally returns "C".
- Fix (optional): in the `!notify` branch, overwrite only entries whose last notified value equals the previous application language (`""`). Leave the others for the next attach or scan. Or accept and keep as is.

### F5. NIT (robustness): a callback that changes its own actor's language on every call hangs the caller

- Where: `actor-language-table.cpp:210-218`. The behaviour is documented at `actor.h:3194-3196` ("never returns").
- Scenario: a handler that "normalizes" without being idempotent, e.g. `actor.SetLanguage(lang + ".UTF-8")`.
  - Nested emissions for the same actor are suppressed, so the stack does not grow. The result is a silent infinite loop: the app hangs and nothing crashes or gets logged.
  - Every new string is also interned forever (F1), so memory grows without bound.
  - A handler ping-pong between two different actors overflows the stack instead.
- Fix: bound the re-emission loop per `EmitIfChanged` call, e.g. 16 rounds, and log `DALI_LOG_ERROR` when the bound is hit. Change the note to describe the bound instead of a call that never returns.

### F6. NIT (public doc): the inert signal is not safe across threads

- Where: `actor-impl.cpp:1437-1450` (one process-wide `static auto* const inertSignal`). Doc: `actor.h:3197-3199` ("When DALi is not running on the calling thread ... connecting to it and disconnecting from it remain safe").
- Scenario: two worker threads, which by definition have no Core, call `actor.LanguageChangedSignal().Connect(...)` at the same time. Both get the same `BaseSignal`, whose `OnConnect`/`OnDisconnect` have no locking, so this is a data race. A worker thread that connects while the event thread runs Core also silently connects to a signal that never fires.
- Fix: limit the note to the intended case ("after the application has been destroyed, on the thread that ran it") and do not claim general safety. No code change is needed.

### F7. NIT: the emission order for an application-language change differs from run to run

- Where: `actor-language-table.cpp:145-165`. The scan iterates `std::unordered_map<Actor*, SignalEntry>`, whose order follows pointer hashes and therefore address layout (ASLR). Traversals emit in depth-first pre-order instead.
- Scenario: a parent's handler pins a child (`child.SetLanguage(...)`) when the application language changes.
  - If the child comes first, it receives the application language and then the pinned value.
  - If the parent comes first, the child receives only the pinned value.
  - The number of emissions and the values delivered therefore change between runs, and tests that observe them can be flaky.
- Fix: document "order unspecified" for application-language changes, or sort the collected actors by tree depth before `Emit`. The cost is O(k log k), on a rare path.

### F8. NIT (old, unsupported case with a new consequence): an actor destroyed off the event thread leaves dangling keys

- Where: `actor-impl.cpp:1658-1667`. The cleanup is skipped because `IsCoreRunning()` reads a `thread_local` and is false on other threads.
- Scenario:
  - An actor with a language signal or an explicit language is released on a worker thread, as a GC finalizer can do.
  - Its keys stay in the table. The next `NotifyApplicationLanguageChanged` scan dereferences the freed `Actor*` (`GetEffectiveLanguage(*actor)`, `actor->ReferenceCount()`, `ActorPtr(actor)`): use-after-free, possibly a double delete.
  - A new actor allocated at the same address inherits the stale entry (`try_emplace` does not insert), so it starts with a wrong last notified value.
- Old behaviour: the same misuse already leaks the node and can leave dangling pointers in `RelayoutController` (it relies on `ObjectDestroyedSignal`, emitted only by `UnregisterObject`). `~Actor` already logs "called from non-UI thread".
- Fix: no cheap fix in core. Acceptable as is. Optionally mention language entries in the existing error log.

---

## Checked and found correct

1. **`Internal::Actor` size and layout** (`actor-impl.h:2643-2690`; all enums are unscoped without a fixed underlying type, so they use a 4-byte storage unit):
   - Let X be the offset of `mSortedDepth`. It follows an 8-byte `unique_ptr`, so X is 8-aligned, and 4-aligned on 32-bit ARM.
   - `mSortedDepth` [0,4), `mDepth` [4,6), `mDepthIndex` [8,12), `mLayer3DParentsCount` [12,14).
   - The `bool:1` fields start at bit 112: 26 bits before ([112,138)), 28 bits after ([112,140)).
   - Within the 32-bit unit [128,160): `mLayoutDirection`, `mDrawMode`, `mColorMode`, `mChildrenDepthIndexPolicy` and `mClippingMode` move by 2 bits each and end at 151 before, 153 after.
   - `mBlendEquation:17` does not fit in either case (151+17 > 160, 153+17 > 160), so it stays at [160,177).
   - `mOffScreenRenderableBitField` stays at byte 23.
   - `sizeof` and every byte offset after the bools are unchanged, and 7 spare bits remain. Under MSVC rules, 28 bools still take 4 bytes and the 30 enum bits share one `int` unit, so the size is unchanged there too.
   - The initializer list follows declaration order, so there is no `-Wreorder` warning.
2. **ABI and export**:
   - `Dali::Actor` and `Integration::Core` gain only non-virtual members, and no data members are added. Both classes are `DALI_CORE_API`.
   - `INHERIT_LANGUAGE` is a C++17 inline `static constexpr` member, like `Animation::INFINITE_LOOP`, and needs no exported symbol.
   - `Dali::String` and `Dali::StringView` already reach `actor.h` through `handle.h`.
   - `@SINCE_3_0.4` matches core 3.0.3 → next release.
   - None of the new names exist in dali-ui foundation or in the toolkit public/devel headers.
3. **Hot paths for apps that never use the feature**:
   - Actor constructor: two bit initializers.
   - `~Actor`: one bit test.
   - `Core` constructor: one small allocation. `Core` destructor: one `Reset`.
   - `ThreadLocalStorage`: no new `thread_local` variable.
   - `AddChild`: one constant-time check per real attach (`ActorLanguageTable::Get()` plus `IsTraversalRequired()`, a few out-of-line calls and a TLS read). No allocation, no traversal, no signal.
   - No existing signal, assert or exception changed order.
4. **Attach paths**:
   - `Add`, `InsertAbove`/`InsertBelow` (through `InsertChild` → `AddChild`), `DevelActor::SwitchParent` (→ `Add(*this, false)`; the traversal does not depend on `notify`, matching the `SwitchParent` doc) and `Scene::Add` (→ root layer `Add`) all reach `AddChild` (`actor-parent-impl.cpp:144-153`).
   - `SetParent(non-null)` is called only from `AddChild`.
   - Reorder-only paths (`InsertChild` when the child is already ours, `Raise*`/`Lower*`, `SetSiblingOrderOfChild`, and `Add` of an existing child) do not traverse.
   - The traversal runs after `SetParent`, `OnChildAdd`/`ChildAdded`, the direction propagation and the relayout request. The `child.GetParent() == &mOwner` guard handles callbacks that move or remove the child.
5. **Effective lookup** (`actor-language-table.cpp:76-90`): there is a fast path when no explicit language exists. Otherwise the parent walk uses the bit and then the map. Root layers and detached actors follow the same rule. The value is `""` before the first application language.
6. **Traversal** (`actor-parent-impl.cpp:728-746`): the start actor is always compared, even when it is explicit. Children with an explicit language are skipped together with their subtrees. No callback runs during collection.
7. **Skip test and counters**:
   - `IsTraversalRequired()` is `signals && (explicit || differentCount > 0)`, which matches §6.4.
   - `lastNotifiedLanguage` is written only by: entry creation (+1 if ≠ app), `SetLastNotifiedLanguage` (−old/+new, against the current app language), the silent first-value write (before the recount) and `RemoveActor` (−1 if ≠ app).
   - The application language is written only by `NotifyApplicationLanguageChanged`, which counts again from zero on every change, including nested calls from callbacks.
   - No callback runs inside the scan loop, so the count cannot underflow.
8. **Collect, then emit, with a re-check**:
   - The `ActorPtr` list keeps collected actors alive.
   - `EmitIfChanged` recomputes the effective language before every emission and updates the last notified value first.
   - `emitting` suppresses nested emission for the same actor, and the outer loop catches up. `FlagScope` resets the flag when a callback throws.
   - `SignalEntry&` stays valid across rehash and across the erase of other entries (node-based map). The entry itself is erased only by `~Actor`, which cannot run while the list or `handle` holds the actor.
9. **Application-language change** (`actor-language-table.cpp:125-166`):
   - Normalization and the equal-value early return are correct.
   - The first non-empty value is silent and only updates the last notified values.
   - Later changes are collected and then emitted.
   - `ReferenceCount() > 0` avoids resurrecting an actor whose destructor is running user code.
   - The tree is not walked.
10. **No emission** on `Remove`, `Unparent`, `RemoveAll`, parent destruction (`UnparentChildren` in `~Actor`), Scene teardown or Core shutdown. A collected actor that a callback removes during the same emission round is emitted with its current value. That follows design rule 5 and the "checked again right before each emission" note.
11. **Cleanup and lifetime**:
    - `~Actor` removes the entries inside the `IsCoreRunning()` guard and before `UnregisterObject` (`actor-impl.cpp:1658-1667`).
    - `~Core` removes the TLS first (`core-impl.cpp:237`), so every later `~Actor`, `AddChild` or `SetLanguage` sees no table. The table is destroyed last (`:270`), after `mScenes.clear()` and the singleton teardown, and its stale keys are never dereferenced.
    - Signals destroyed with the table notify their `ConnectionTracker`s, so a later tracker destruction does not hit `DALI_ABORT("Callback lost ...")`.
    - Running several Cores one after another is fine: each Core has its own table, while the `ConstString` pool and the inert signal are process-wide and remain valid.
    - Handles used after Core destruction: `SetLanguage` does nothing, the getters return `""`, and `LanguageChangedSignal()` returns the inert signal.
    - A nested `RemoveActor` that runs from a functor destructor during `mSignalEntries.erase` is harmless in libstdc++ and libc++: the node is unlinked before its value is destroyed.
12. **Exception safety**: `bad_alloc` in `SetExplicitLanguage` leaves the bit unset. A failed `try_emplace` after `mHasLanguageSignal = true` is harmless (missing entry means no-op). A throwing callback leaves the later actors stale until the next comparison.
13. **Compile-level reading** under `-Werror -Wall -Wextra -Wold-style-cast -Wnon-virtual-dtor -Werror=shadow`:
    - No shadowing: the structured bindings `[actor, entry]` and `[iter, inserted]` and the locals `language`, `table`, `changedActors` do not shadow anything.
    - No C-style casts. `try_emplace` of a non-movable `SignalEntry` is fine in a node-based map.
    - `ThreadLocalStorage` is a friend of `Core` (`core-impl.h:450`).
    - `const-string.h` is already included by `actor-parent-impl.h`.
    - The new `.cpp` is listed in `dali/internal/file.list`, the only build list.
14. **Correct doc statements**:
    - `INHERIT_LANGUAGE` semantics, `GetLanguage()` and `GetEffectiveLanguage()`.
    - The `SetLanguage` notes on direction and on pinning the application language.
    - The `Integration::Core::NotifyApplicationLanguageChanged` doc ("first non-empty language ... without emission").
    - The note that the signal must be connected before `SetLanguage`.
    - The internal header docs.
