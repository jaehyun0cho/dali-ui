# Review: reviewer items (SetDefaultLanguage rename, languageChanged by name, core doc cleanup)

Reviewer stage. Inputs: the uncommitted working trees of dali-core (`AddActorLanguage`, HEAD `64af7bb04` "Add language
to Actor") and dali-adaptor (`AddActorLanguage`, HEAD `4ecc28bcb` "Support actor language in the adaptor"),
`reviewer-items-plan.md` (sections 2, 5, 6, 7, 10), `reviewer-items-impl.md`, the user's messages in the session
transcript (request, scope rule, "2번은 예외로 허용 ... StringView 수명 @note no ... core utc 빌드 및 실행 하지마",
F1/F2 answers). No repository file was edited; nothing was staged, committed or installed; no UTC of dali-core or
dali-adaptor was built or run. Scratch: `/tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad/review-scratch/`.

## Verdict: PASS

No BLOCKING and no NON-BLOCKING findings. Six NOTEs (section 10), all procedural or informational. Eight candidate
findings were refuted (section 11).

## 1. Requirement coverage

| Item | Done | Evidence (after-edit lines) |
|---|---|---|
| 1 `NotifyApplicationLanguageChanged` -> `SetDefaultLanguage` | Yes | core.h:303/310/312, core.cpp:82/84, core-impl.h:159/161, core-impl.cpp:371/375, actor-language-table.h:137/139, actor-language-table.cpp:125; adaptor-impl.cpp:354/1596 |
| 2 `languageChanged` by name | Yes | actor-impl.cpp:181 (constant), :262-265 (DoConnectSignal branch), :331 (`signalConnector16`); UTC utc-Dali-ActorLanguage.cpp:1310-1344; Signals table actor.h:272 (F1) |
| 3 `GetApplicationLanguage` -> `GetDefaultLanguage` | Yes | actor-language-table.h:98-105; utc-Dali-Internal-ActorLanguageTable.cpp:217 |
| 4 `GetLanguageChangedSignal` -> `LanguageChangedSignal` | Yes | actor-language-table.h:113, actor-language-table.cpp:92, caller actor-impl.cpp:1456 |
| 5 SetLanguage doc | Yes | actor.h:2292-2294 (installed-locale, ".UTF-8 first", region and hyphen rules removed); root-layer @note removed; :2299 "nor the number and date formats" removed |
| Related (approved) | Yes | GetEffectiveLanguage actor.h:2325-2327; LanguageChangedSignal actor.h:3178, :3182-3185, F2 :3199-3200; "default language" wording in all core hunks and both UTC files (8 names, 16+10 text lines); adaptor comment adaptor-impl.cpp:353 and adaptor-impl.h:328 |
| Not wanted | Respected | No StringView lifetime @note (the only `+ @note` lines in actor.h are the three edited existing notes); adaptor public headers untouched (`git diff HEAD -- dali/public-api dali/devel-api` = 0 lines); `~/ai/locale-subtree-design.md`, `pr-actor-language-core.md`, `pr-actor-language-adaptor.md` last modified 2026-12-09 |

## 2. Old names and rename consistency (checklist 1)

- `git grep -n -E 'NotifyApplicationLanguageChanged|GetApplicationLanguage|mApplicationLanguage|GetLanguageChangedSignal|ApplicationLanguage'` over the whole dali-core repo: no output. `git grep -i 'application language'`: no output.
- dali-adaptor: the same grep hits only the pre-existing `UtcDaliApplicationLanguageChangedSignalP/N` (utc-Dali-Application.cpp:483/492, Application::LanguageChangedSignal, unrelated).
- All 14 git repos under /home/jae/dali (app-core, dali-adaptor, dali-core, dali-csharp-binder, dali-demo, dali-extension, dali-toolkit, dali-ui, dali-ui2, dali-ui3, maui, rlottie, screen-reader, tizenfx-stub): no old name. New names `SetDefaultLanguage`/`GetDefaultLanguage` occur nowhere outside core and adaptor-impl.cpp, except an unrelated private C# method in maui (TextToSpeech.android.cs:141/244).
- HEAD~1 of dali-core contains neither the old nor the new names, so every renamed symbol was introduced by the unpushed commit (no released ABI touched).
- Code-only comparison (comments and whitespace stripped, new names mapped back to old ones; `code_only_diff.py`): core.h, core.cpp, core-impl.h/.cpp, actor-language-table.h/.cpp, actor.h, adaptor-impl.cpp/.h are IDENTICAL to HEAD; actor-impl.cpp differs only by the three by-name insertions; the UTC files differ only by strings, the helper and the new UTC. So there is no behavior change apart from the registration.
- `@copydoc Dali::Integration::Core::SetDefaultLanguage()` (core-impl.h:159, actor-language-table.h:137) resolves: a scratch Doxygen 1.9.8 run produced `<ref ... kindref="member">SetDefaultLanguage</ref>` and no language-related warning.
- Compiled with the repo flags (`-Werror=shadow -Werror -Wall -Wextra -Wold-style-cast ...`, flags.make): actor-language-table.cpp, actor-impl.cpp, actor-parent-impl.cpp, core-impl.cpp, actor.cpp, integration-api/core.cpp, thread-local-storage.cpp all OK with empty stderr. `nm -C`: `T Dali::Integration::Core::SetDefaultLanguage(Dali::StringView)`, `T Dali::Internal::Core::SetDefaultLanguage(Dali::StringView)`, `T Dali::Internal::ActorLanguageTable::SetDefaultLanguage(ConstString)`, `T ...ActorLanguageTable::LanguageChangedSignal(Dali::Internal::Actor&)`; old names in objects: 0.
- Adaptor TU adaptor-impl.cpp compiled OK (core source tree first, `-include cstdint`, `-Werror=shadow -Werror -Wall`), `U Dali::Integration::Core::SetDefaultLanguage(Dali::StringView)`. Negative control against the installed (stale) core headers fails exactly at adaptor-impl.cpp:354 and :1596 ("has no member named 'SetDefaultLanguage'").

## 3. By-name registration (checklist 2)

- Constant actor-impl.cpp:181 `SIGNAL_LANGUAGE_CHANGED = "languageChanged"`: camelCase like its neighbours; all 15 constants of :169-183 have `=` at column 71 (awk).
- Branch :262-265 calls `actor->LanguageChangedSignal().Connect(tracker, functor)`; `Internal::Actor::LanguageChangedSignal()` (:1443-1457) returns `Signal<void(Actor, StringView)>&` (actor.h:894) whose non-template `Connect(ConnectionTrackerInterface*, FunctorDelegate*)` (dali-signal.h:788-791, inside the `Signal<void(Arg0, Arg1)>` specialization at :690-691) wraps it in `CallbackFunctorDelegate2` (callback.h:1117-1134, "calls a void() member, ignoring any signal parameters"). Same path as a direct call, so the table entry and `mHasLanguageSignal` are set exactly as for `LanguageChangedSignal()`.
- `signalConnector16` (:331) appended after `signalConnector15`, inside the unnamed namespace: `nm` shows a local `b` symbol `_ZN4Dali8Internal12_GLOBAL__N_1L17signalConnector16E`. Ordering follows precedent 1d86e5f0a (constant/branch grouped by topic, connector appended).
- TypeInfo lookup: `mSignalConnectors.Get(name)` then base type (type-info-impl.cpp:259-279); a duplicate name in one type would only log (:526-529). No repo registers `"languageChanged"` (grep over core, adaptor, toolkit, dali-ui/2/3, csharp-binder, extension, demo, tizenfx-stub, screen-reader, app-core: only actor-impl.cpp:181 and the new UTC).
- Tests that count signals: utc-Dali-TypeRegistry.cpp:750/:925 compare `TEST_SIGNAL_COUNT + baseType.GetSignalCount()` (base-relative); :3139-3141 checks index 0 = "touchEvent" (unchanged, connector2 registers first); :3147-3156 searches by name. dali-ui/dali-ui2/dali-ui3 utc-Dali-ViewTypeRegistry.cpp:306-331 searches by name. No other repo calls `GetSignalCount/GetSignalName`.
- Signals table actor.h:259-274: all 16 lines are 79 columns with `|` at columns 4, 33, 79 (awk); the row sits after `layoutDirectionChanged` like the constant and branch. Doxygen renders it as a table row with a resolved `LanguageChangedSignal()` ref.

## 4. Docs vs code (checklist 3)

| Changed sentence | Code |
|---|---|
| core.h:303 "Sets the default language of the actors." / :310 @param | core-impl.cpp:371-376 -> actor-language-table.cpp:125-166; used by GetEffectiveLanguage for actors without an explicit language (:76-90) |
| actor-language-table.h:45, :92, :99-100, :125, :132, :166, :199-203 | :201 default-constructed (empty) `mDefaultLanguage`; count kept at .cpp:98-101, :159-162, :175-178, :185-192; IsTraversalRequired .cpp:112-115 |
| actor-language-table.cpp:78, :136, :142 | :79-89, :137-139, :144-163 |
| actor-impl.cpp:1667 "...next SetLanguage(), attach or default language change" | SetLanguage traversal actor-impl.cpp:2112-2117; attach actor-parent-impl.cpp:151-152; default change actor-language-table.cpp:145-165 |
| actor.h:2292 "stores the language as given, without checking or interpreting it" | actor.cpp:716-721 (`SetString`), actor-impl.cpp:2081-2107 (no validation; empty = INHERIT) |
| actor.h:2292-2294 "compared as strings ... use the form of the default language" | uniqued ConstString compare (actor-language-table.h:48-49), actor-impl.cpp:2093, `!=` in the table; no interpretation rule left |
| actor.h:2299 "does not change the layout direction" | SetLanguage touches no direction (actor-impl.cpp:2081-2118); UtcDaliActorSetLanguageKeepsLayoutDirectionP |
| actor.h:2302-2304 current default value becomes explicit | SetExplicitLanguage + GetEffectiveLanguage explicit-first (.cpp:79-88); UtcDaliActorSetLanguageDefaultLanguageValueP |
| actor.h:2327 "set by the platform; it is an empty string until it is set" | table.h:201 + .cpp:89; neutral wording precedents gesture.h:154, gesture-thresholds.h:53 |
| actor.h:3184-3185 "The first non-empty default language is not notified." | .cpp:127-134 (an empty value equal to the initial empty value returns early, so the first stored value is non-empty), :137-139 `notify = mDefaultLanguageReceived` (false once), :150-153 silent update; later values, including "", notify (UtcDaliCoreSetDefaultLanguageP) |
| actor.h:3199-3200 "after DALi has shut down" | inert signal when `ActorLanguageTable::Get()` is null (actor-impl.cpp:1445-1454) |

No sentence in the core hunks names the adaptor, Application, encoding rules, startup, windows or root-layer policy.
Greps of the amended commit's added lines (`git diff HEAD~1`): `applic` hits only the test object
(`TestApplication application`, `application.GetCore()`, `&application`) and the license text;
`startup|at start|adaptor|locale|encoding|utf-8|window|platform` hits only the UTC `*_startup` functions, the
"ko_KR.UTF-8" stored-as-given UTC lines, actor.h:2293 (string comparison example), actor.h:2327 ("set by the
platform") and the substring "that started the emission" (actor.h:3197). The removed root-layer
policy is still documented where it is implemented: adaptor-impl.h:248-249 (AddWindow) and :461
(SetRootLayoutDirection), code at adaptor-impl.cpp:706-710 and :1646-1649. Doxygen (scratch config, HEAD vs working
copies of actor.h, core.h, actor-language-table.h): 314 warning lines each, identical sets after removing line numbers
(no new warning).

## 5. New UTC `UtcDaliActorLanguageChangedSignalByNameP` and `LanguageChangedVoidFunctor` (checklist 4)

Compile reasoning (not built, by decision):
- `actor.ConnectSignal(&application, "languageChanged", LanguageChangedVoidFunctor(signalCalled))`: template
  base-handle.h:139-143; `TestApplication : public ConnectionTracker` (test-application.h:36); `StringView(const char*)`
  is implicit (dali-string-view.h:62); the prvalue deduces `T = LanguageChangedVoidFunctor`, `FunctorDelegate::New`
  does `new T(std::move(functor))` (functor-delegate.h:90-92) using the implicit move constructor (a reference member
  and an `explicit` converting constructor do not suppress it); dispatch calls non-const `(*functor)()` (:51). Same
  shape as the compiled precedent utc-Dali-Actor.cpp:337-350 + :10693.
- `DALI_TEST_EQUALS(actor.LanguageChangedSignal().GetConnectionCount(), 1u, TEST_LOCATION)`: `uint32_t` (dali-signal.h:164)
  vs `1u`, exact-match template (dali-test-suite-utils.h:135); the identical expression is at HEAD utc-Dali-ActorLanguage.cpp:1414.
- `DALI_TEST_EQUALS(actor.GetEffectiveLanguage(), "ar_EG", ...)`: `(const Dali::String&, const char*)` overload
  (dali-test-suite-utils.h:389), already used throughout the file.
- Linkage/ODR: the struct is inside the file's anonymous namespace (:45-123); `LanguageChangedVoidFunctor` and the
  new test name occur nowhere else in the repo (git grep). `-Wshadow`: no member, global or harness variable named
  `signalCalled`, `actor` or `application` (harness externs are `test_return_value`, `MasterCallStack`, `gOnRelayout`).
- Registration: retriever.sh picks `^int .*\(void\)`; the tct header is generated (tct-dali-core.cpp:6, not tracked).
  36 `^int Utc` in the file; no duplicate test name in src/dali; each of the 8 renamed names and the new one occurs once.
- clang-format: whole-file output equals the file.

Trace (TestApplication sets no language; Core and the table exist):
1. `SetDefaultLanguage("ko_KR")`: first change, `notify` false, stored silently (.cpp:131-139).
2. ConnectSignal -> TypeInfo -> DoConnectSignal branch (:262-265) -> `Internal::Actor::LanguageChangedSignal()` sets
   `mHasLanguageSignal`, entry created with last notified "ko_KR" == default (count 0) -> returns true; 1 connection; no emission.
3. `SetLanguage("ar_EG")`: differs from `GetLanguage()` "" (:2093); explicit set; traversal required (entry + explicit,
   .cpp:112-115); CollectLanguageChanges pushes the actor ("ko_KR" != "ar_EG", actor-parent-impl.cpp:730-733);
   EmitIfChanged sets last "ar_EG" (count 1) and emits -> functor sets `signalCalled`.
4. Same value: early return at :2093 -> not called.
5. `INHERIT_LANGUAGE` (""): explicit cleared; traversal still required (count 1); effective "ko_KR" != "ar_EG" -> called; count 0.
6. `SetDefaultLanguage("fr_FR")`: `notify` true; effective "fr_FR" != "ko_KR"; handle held so `ReferenceCount() > 0`
   (.cpp:154) -> collected and emitted -> called; effective "fr_FR".
`DALI_TEST_CHECK` throws on failure (dali-test-suite-utils.h:110-120), so the chained `signalCalled` states are sound.

## 6. Scope (checklist 5)

Independent checker (`my_scope.py`: HEAD-side line numbers of `git diff -U0 HEAD` against the new-side lines of
`git show -U0 HEAD`; an insertion counts as inside only when both neighbours are commit lines):
- dali-core: 103 hunks in the two ADDED UTC files and actor-language-table.h/.cpp (added files) -> in scope.
  Modified commit lines: core.cpp -82/-84, core.h -303/-310/-312, core-impl.cpp -371/-375, core-impl.h -159/-161/-438,
  actor-impl.cpp -1450/-1661, actor.h -2291,6 -2301 -2304,6 -2331 -2333,2 (hunk +2285,58), -3185 -3189,4 -3206,2 (hunk +3172,41).
  Outside the commit: exactly actor-impl.cpp insertions after HEAD 180, 260, 325 (approved exception a) and actor.h
  insertion after HEAD 271 (approved exception b); plus the 4 one-line hunks of the user's `build/scripts/dali_env`.
- dali_env untouched: sha256 `6fb0b8e4...7a5dd`, `git diff | sha256sum` `e4f45916...c4ac`, mtime 2026-12-07 23:54:20 (all equal to the Implementer's baseline).
- dali-adaptor: adaptor-impl.cpp -353,2 and -1596, adaptor-impl.h -328, all commit lines.

## 7. Cross-package (checklist 6)

The adaptor calls the renamed integration API only at adaptor-impl.cpp:354 and :1596; it compiles only against the
edited core headers (negative control in section 2), so the two changes must be merged together, core first. This is
the same coupling the commits already had with the old name. bridge-accessible.cpp is unchanged and still uses
`actor.GetEffectiveLanguage()` (bridge-accessible.cpp:65).

## 8. clang-format (checklist 7)

clang-format 21.1.8. `git clang-format --diff HEAD~1 -- <10 core files>` and `-- <2 adaptor files>`: "clang-format did
not modify any files" in both. Whole-file `clang-format --style=file` on the four ADDED files equals the files.
`git diff HEAD --check`: clean in both repos.

## 9. Commit message drafts (checklist 8)

Plan section 6: core 8 lines, adaptor 8 lines, widest 80 columns, no trailing whitespace (`cat -A`). The
`Co-Authored-By` and `Change-Id` lines are identical to `git log -1 --format=%B` in each repo (`diff`). Content
matches the code: "default language of Integration::Core", "default language change"; adaptor "Set the default
language of Core at start and at the end of UpdateLocale" (adaptor-impl.cpp:354, :1596), root-layer sentence
(:706-710, :1646-1649) and the a11y sentence (bridge-accessible.cpp:59-79) are unchanged facts.

## Invariant check

| Invariant | Holds | Evidence |
|---|---|---|
| Core docs do not describe adaptor/consumer behavior | Yes | section 4 |
| a11y locale stays GetEffectiveLanguage-based | Yes | bridge-accessible.cpp:65, file not in the diff |
| Language never sets the layout direction in core | Yes | the rework adds no direction code (grep of the `git diff HEAD` added lines of both repos for `SetLayoutDirection(`/`LAYOUT_DIRECTION`/`LayoutDirection::`: none) |
| No new virtual, no ABI change beyond the commits | Yes | no `virtual` in added lines; renamed symbols absent from HEAD~1; connector has internal linkage |
| No friend class | Yes | no `friend` in added lines |
| -Werror=shadow clean | Yes (library + adaptor TU compiled); UTC by reasoning | sections 2, 5 |
| No behavior change except the registration | Yes | code-only comparison, section 2 |
| Scope rule with two exceptions | Yes | section 6 |

## 10. Findings

BLOCKING: none. NON-BLOCKING: none.

- N1 (NOTE, amend procedure): `build/scripts/dali_env` is a tracked, modified file. The dali-core amend must stage the
  10 files by path; `git commit -a`, `git add -u` or `git add -A` would fold the user's dali_env change into the
  commit. The plan says "never stage" (plan:14) but gives no command.
- N2 (NOTE): the core and adaptor changes must be submitted and merged together (core first); unchanged coupling.
- N3 (NOTE): `/home/jae/dali/lang-env` still has the old core header (`NotifyApplicationLanguageChanged` in
  `include/dali3/dali/integration-api/core.h`); rebuild and reinstall core before any adaptor build or app run there (plan R1).
- N4 (NOTE): the HEAD commit messages still say "application language"/"Notify Core"; apply the section 6 drafts at amend time.
- N5 (NOTE, plan text only): plan 5.5's expected scope output omits the 4 dali_env hunks; dali_env is tracked and
  modified, so the checker always lists them. The Implementer reported this correctly; the code is not affected.
- N6 (NOTE, user decision): the design doc and PR texts under ~/ai still use the old names (plan F3); excluded by the user.

## 11. Refuted candidates

- Deleting the root-layer @note drops "LayoutDirection::INHERIT does not restore a root layer's direction": item 5
  allows "delete or fix", the approved plan deletes it, and the LAYOUT_DIRECTION doc (actor.h:787-796) already says
  INHERIT inherits from the parent. The remaining @note (actor.h:2299-2301) is not false.
- LanguageChangedSignal @note "starts ... at the first call of this method" vs a by-name connection: the by-name path
  calls the same accessor (actor-impl.cpp:264 -> :1443-1457), so tracking starts at connection, which is the same rule.
- "use the form of the default language" as consumer advice: it concerns core's own string comparison, no interpretation.
- "set by the platform" as an adaptor fact: neutral wording with core precedents; the user approved this direction.
- `signalCalled` not reset before the INHERIT step: the previous step asserts it is false and DALI_TEST_CHECK throws.
- GetConnectionCount/`1u` type mismatch: the identical expression compiled at HEAD :1414.
- Doxygen breakage from the table row or @copydoc: no new warning; both refs resolve.
- Helper comment wording ("Functor for a connection by name, which calls a void() functor ..."): style only.

## 12. Commands run (key outputs)

```
git -C <core|adaptor> rev-parse HEAD; status --short; stash list; diff --cached --stat   # HEADs unchanged, nothing staged
git diff HEAD -- dali automated-tests | cmp - reviewer-items-core.diff                   # same; adaptor diff same
git grep -n -E '<old names>' (14 repos)                                                  # no hit
python3 -I my_scope.py /home/jae/dali/dali-core | dali-adaptor                            # section 6
python3 -I code_only_diff.py ...                                                          # renames/comments only
bash rv_compile_core.sh /home/jae/dali/dali-core objs/core                                # 7/7 OK, empty stderr
bash rv_compile_adaptor.sh ... adaptor-impl.cpp objs/adaptor/adaptor-impl.o              # OK; NONE control: 2 errors at :354/:1596
git clang-format --diff HEAD~1 -- <files> (both repos)                                    # did not modify any files
doxygen (scratch Doxyfile, HEAD vs working headers)                                       # 314 vs 314, no new warning
```
Scripts and outputs: `.../scratchpad/review-scratch/` (`my_scope.py`, `code_only_diff.py`, `rv_compile_core.sh`,
`rv_compile_adaptor.sh`, `objs/`, `doxy/`, `core_msg.txt`, `adaptor_msg.txt`).

## 13. Not verified

- The UTCs were neither compiled nor run (user decision); section 5 is reasoning from code and compiled precedents.
- No full library link, install or full adaptor build; only the 7 core TUs and adaptor-impl.cpp were compiled.
- Gerrit CI's clang-format version and Doxygen configuration (local clang-format 21.1.8, scratch Doxyfile only).
- Runtime behavior on a device (Adaptor::Start/UpdateLocale paths are not covered by adaptor UTCs).
