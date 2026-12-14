# Review: `dali.a11y.locale` from `Actor::GetEffectiveLanguage()`

Reviewer stage. Inputs: `a11y-effective-language-plan.md`, `a11y-effective-language-impl.md`, the uncommitted
dali-adaptor diff (branch `AddActorLanguage`, HEAD `db4381dfa`), dali-core `64af7bb04`, the design doc and both
Confluence copies, `/home/jae/ai/pr-actor-language-adaptor.md`, and the proposed commit message.
Nothing was edited except this file. Nothing was committed, installed, or run as a test.
Scratch outputs: `/tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad/review-a11y/`.

## Verdict: PASS

No blocking findings. One non-blocking observation (N1). The other candidates were refuted (section 7).

## 1. Code correctness

The function is at bridge-accessible.cpp:59-79. The rest of the file equals HEAD (diff with lines 59-80 / 59-79
removed is empty), and lines 59-79 equal the plan block (plan:107-127).

| Case | New value | Evidence |
|---|---|---|
| Explicit language on the actor or an ancestor | That language, same as HEAD | actor-language-table.cpp:79-87 walks `Internal::Actor::GetParent()` (actor-impl.h:267-270), the same pointer as public `GetParent()` (actor.cpp:128-133); the flag (actor-impl.h:2324-2327) is the one HEAD's `GetLanguage()` checked (actor-impl.cpp:2114-2118) |
| No explicit language anywhere | Core's application language, no ancestor visit | actor-language-table.cpp:78-89. It equals `LocaleState` because Core only receives `Locale::GetLocaleName()` (adaptor-impl.cpp:354, :1596). The only other `LocaleState` writers are `TextAbstraction::SetLocale` (font-client.cpp:386-390) and the fill-if-empty `EnsureLocale` (locale-context.cpp:47-58; font-client.cpp:370-374), found by grep |
| No Core on the thread | `""`, falls back to `LocaleState` | actor-impl.cpp:2120-2124, actor-language-table.cpp:51-55, thread-local-storage.cpp:114-117. `~Core` clears the TLS first (core-impl.cpp:234-239, thread-local-storage.cpp:80-84), before the table is destroyed (:270) |
| Before Core's first value (or an empty value) | `""`, falls back | actor-language-table.cpp:125-139; core UTC utc-Dali-ActorLanguage.cpp:126-140 |
| No actor (application object, proxy) | `LocaleState`, same as HEAD | `if(actor)` :63; bridge-base.cpp:152-155, proxy-accessible.h:130-133. `ActorAccessible::GetInternalActor` is `final` (actor-accessible.h:95). grep found no other override in toolkit/ui/csharp-binder/extension |
| Empty `LocaleState` and empty effective language | Attribute erased | :71-74 |
| After `TextAbstraction::SetLocale`, until the next `UpdateLocale` | Core's last value for actors without an explicit language; new `LocaleState` for actor-less objects | Accepted exception. The writer does not notify Core (font-client.cpp:386-390). grep found callers only in adaptor UTCs (utc-Dali-Locale.cpp, utc-Dali-TextLanguage.cpp). The toolkit/ui `SetLocale` hits are `MultilanguageSupport`/`AsyncTextLoader` members, and the dali-ui sample members call `setlocale` |

- **Overload.** Calling `ToStdString` with the prvalue `Dali::String` binds `String&&` (string-utils.h:60), which ranks
  above `const String&` (:45). The `StringView` and `Property::Value` overloads (:71, :87) need user-defined conversions.
  My object references `U Dali::Integration::ToStdString[abi:cxx11](Dali::String&&)` (nm).
- **Lifetime.** The temporary `String` lives to the end of the full-expression. The result is move-assigned.
  `GetLocaleName()` returns a reference to a static (locale-context.cpp:65-68), which is copied. `locale` is not used
  after `std::move` (:77). An empty `ConstString` is built safely, because `String(StringView)` handles null data
  (dali-string.cpp:71-82) and `ConstString::GetLength` returns 0 for null (const-string.cpp:322-325).
- **Precondition.** `GetEffectiveLanguage()` requires a valid handle (actor.h:2338). The `if(actor)` at :63 guards it.
- **Threads.** The calls run on the same thread as HEAD's `GetLanguage`/`GetParent`. Off the event thread, both versions
  return `""` and fall back to `LocaleState`. The GDBus client uses the thread-default main context
  (dbus-client-gdbus.h:129), and `LocaleState` is event-thread data (locale-context.h:29-34).

## 2. Regressions and invariants

- **Call sites unchanged.** `GetReadingMaterial` :640 calls it for every object. `GetAttributes` :1198-1201 calls it
  for the root layer only. Both are D-Bus handlers (:590, :599). grep finds no in-process caller.
- **Includes.** `string-utils.h` (:24) is still used by `ToStdString`, and `locale-context.h` (:38) by `GetLocaleName`.
- **No API/ABI change.** The change is internal linkage only: the function is in the anonymous namespace :51-573, and nm
  shows it as a local symbol, `t (anonymous namespace)::AddLocaleAttribute`. No header changed.
- **New object's core references.** It references `Dali::Actor::GetEffectiveLanguage() const` and no longer
  `GetLanguage() const` or `GetParent() const`. The private core library exports both new references (`nm -DC`), and
  the installed string-utils.h is identical to the source.
- **Compile.** I re-ran `compile-bridge-accessible.sh` into `review-a11y/bridge-accessible-review.o` with
  `-O0 -Wall -Werror -Werror=shadow`: exit 0, empty log. An extra `-O2` variant (`review-a11y/compile-o2.sh`) also
  exits 0 with an empty log. The flags match build/tizen (CMakeLists.txt:30, :320; deps-check.cmake:622).
- **Format.** `git clang-format --diff HEAD` with clang-format 21.1.8 reports "did not modify any files".
  clang-format-20 leaves lines 59-79 unchanged too. `git diff --check` is clean.
- **Trees.** The adaptor shows only ` M .../bridge-accessible.cpp`. Core shows only the user's `build/scripts/dali_env`,
  whose mtime of 2026-12-07 predates this work.

## 3. Docs (design doc, 315 lines)

I checked each new sentence against the code:

- **:19.** "다만 … `TextAbstraction::SetLocale` … 다를 수 있습니다(7장)". True for the case in the section 1 table above.
  The "(7장)" target is :295.
- **:300.**
  - The objects that get the attribute are unchanged (:640, :1198-1201).
  - The value comes from `Actor::GetEffectiveLanguage()` (:63-66).
  - Objects without an actor are the application object and proxies (bridge-base.cpp:152-155, proxy-accessible.h:130-133).
  - The effective language is empty on a thread without Core and before the first value (actor-impl.cpp:2120-2124,
    actor-language-table.cpp:125-139).
  - The `LocaleState` fallback and the erase are at :67-74.
- **:301.**
  - With no explicit language, the value is Core's application language (actor-language-table.cpp:78-89).
  - `TextAbstraction::SetLocale` does not reach Core (font-client.cpp:386-390), and the doc's "(2장)" points to :41.
  - "dali-ui와 dali-toolkit은 이 API를 부르지 않습니다" holds (grep, including tests and samples).
- **:305.** There is no walk when no explicit language exists (actor-language-table.cpp:79). The "(6장 2번)" target is :286.
- **:306.** The effective language is computed on every read (:640, :1200).
- **:308, :309.** Both match the section 1 table.

Consistency:

- Terms match the rest of the doc: 접근성 locale 속성, 명시 language, effective language, 애플리케이션 language,
  `LocaleState`의 locale 이름. The phrase "adaptor가 처음 값을 넘기기 전" is the same as :286, and "다만"/"예외로" follow :43/:44.
  Korean particles are correct.
- The new text has no dates, history, labels or framework names. API names are in English.
- I found no contradiction:
  - :18, :41, :99 and :169 are consistent.
  - In the section 4 diagram, `BridgeAccessible` is marked `[변경]` (:146-150) and has the edge "effective language" (:157).
    The rendered internal-structure.svg has the same edge (`id_A11y_InternalActor_6`), and no other SVG mentions a11y.
  - :286 and :299 are consistent.
  - grep finds no text left that describes an a11y ancestor walk.
- **Confluence copies.** I ran `confluence-md.py` and then `confluence-wiki.py` into `review-a11y/conf.md` and
  `review-a11y/conf.wiki`. Both cmp-equal the published copies. The pre-change backups also regenerate byte-identically,
  and the diff hunks are only 19 / 300 / 304-305 / 307 (design), shifted the same way in both copies.
- **dali-ui wiki.** It has no language or a11y text to mirror (grep).

## 4. PR text (`/home/jae/ai/pr-actor-language-adaptor.md`)

- It has `### Summary` (4 lines) and `### Changes` (4 lines), mostly in Korean, and ends with the attribution line.
- Only lines 4 and 11 changed (diff against the backup), and they equal plan:195 and :207.
- Line 11 matches the code (:63-74, :640, :1198-1201).
- "명시 language가 하나도 없으면 Core가 조상을 돌지 않으므로" matches actor-language-table.cpp:79.
- Line 5 names the core commit by its title, "Add language to Actor" (`64af7bb04`).

## 5. Commit message

- It has 8 lines (widths 37/0/80/80/70/0/55/52), is in English, and keeps both trailers as in HEAD.
- Each sentence is accurate:
  - Start and the end of `UpdateLocale` notify Core (adaptor-impl.cpp:354, :1596).
  - Root layers that have an explicit language are skipped in `AddWindow`/`SetRootLayoutDirection` (HEAD diff).
  - `dali.a11y.locale` follows the effective language (:63-66).
- Lines of 80+ characters are common in dali-adaptor history (320 lines over 72 in the last 300 messages).

## 6. Tests, docs, samples

- **No dali-adaptor suite can reach the change** (confirmed):
  - grep over `automated-tests` finds no `BridgeAccessible`, `ReadingMaterial` or `dali.a11y.locale`.
  - `utc-Dali-Accessibility.cpp:202-219` only forces the bridge down.
  - dali-adaptor-internal compiles only IME bridge sources (CMakeLists.txt:56-63).
  - accessibility-navigation and gdbus test other code (their CMakeLists.txt:17 and :7).
  - The function is local and built with `-fvisibility=hidden`.
- **dali-toolkit-internal can reach `GetAttributes`.** Its only test queries a check box, not a root layer
  (utc-Dali-Accessibility-Controls-BridgeUp.cpp:1035-1051), so it is unaffected. A root-layer test there would be an
  optional cross-repository follow-up.
- **The core semantics used are covered by core UTCs:** utc-Dali-ActorLanguage.cpp:126 (empty before the first value),
  :142, :164 and :1346 (after Core destruction).
- No sample or API doc needs a change. grep finds no other `dali.a11y.locale` text in dali-adaptor.
- dali-adaptor is on Gerrit with no `.github` coverage gate.

## 7. Findings

### N1 (NON-BLOCKING, optional): the accepted exception is not recorded in the repository

Plan invariant I13 listed the commit message as one place that records the `TextAbstraction::SetLocale` exception. The
proposed line 5 ("dali.a11y.locale follows the effective language of the object's actor.") no longer mentions it, and
the code comment at :61 does not mention it either. As a result, the exception appears only in the PR text (line 4) and
the design doc (:19, :301, :309).

This is not a defect:

- The message is literally accurate, because the code does follow the effective language.
- The requirement says only that the exception is documented, and it is.

Possible changes, if the user wants it visible in git:

- a second comment line at :61, e.g.
  `// Core is not told about TextAbstraction::SetLocale(), so that locale shows only after the next UpdateLocale().`
- or no change.

Ask the user before changing anything (wording preference).

### Candidates refuted (not reported as problems)

- **`UpdateLocale` window.** Between adaptor-impl.cpp:1585 and :1596, actors report the previous value.
  - Only the D-Bus handlers (:590, :599) read the attribute, and grep finds no in-process caller.
  - A read can land in the window only through a nested main loop inside a `LocaleChangedSignal` handler.
  - The next read is correct. The design doc's "지금과 같은 값" is not contradicted in practice.
- **Doc :300 parenthetical is not exhaustive.** Core can also hold `""` after `UpdateLocale` with an empty locale name,
  e.g. `NotifyLanguageChanged("")` (locale-context.cpp:70-80).
  - In that case `LocaleState` is also `""`, so the attribute is erased exactly as before.
  - The sentence's rule holds, and the parenthetical lists the realistic cases.
- **"비용이 늘지 않습니다" (PR :11) / "비용이 지금과 같고" (doc :19).** Both versions are O(1) with one string copy each
  (`ConstString`→`String`, then a move). The added work is a TLS read and two calls, so the claim holds at PR/design
  granularity.
- **Pre-existing, out of scope.** Design doc :7 names the base `Merge "Remove redundant null checks …"` (`773bef06b`),
  while the patch now sits on `1e77f24f2` "Reduce peak memory when downscaling PNG images". This change did not
  introduce it, and the plan deliberately kept :6-7. It was already reported to the user earlier.
