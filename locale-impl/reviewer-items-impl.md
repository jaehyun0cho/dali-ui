# Implementation: reviewer items (SetDefaultLanguage rename, languageChanged by name, core doc cleanup)

Implementer output for `reviewer-items-plan.md`. The plan's reference script (section 4) was applied unchanged, and
every item of section 2 was then checked by reading the changed regions. The verification recipe of section 5 was run
as written. Plan section 10 (F1/F2, approved by the user) was applied afterwards at the coordinator's request
(section 8). Nothing was committed, amended, stashed or pushed, and no branch was changed. No UTC (automated-tests) of
dali-core or dali-adaptor was built or run. `build/scripts/dali_env` was not touched.

`$SP` = `/tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad`. Helper scripts and
raw outputs are in `$SP/impl/`, and objects are in `$SP/reviewer-items-objs/`.

## Result

| Step | Result |
|---|---|
| 1. Baseline (plan 0.1) | Matches. core `AddActorLanguage` `64af7bb04` with only ` M build/scripts/dali_env`; adaptor `AddActorLanguage` `4ecc28bcb`, clean. |
| 2. Apply | Plan block == saved script (`diff` exit 0, same sha256). Run printed `updated 12 files`, exit 0. |
| 3. Section 2 check | Every item matches (per-file table below). Before F1/F2, all 12 files were also byte-identical (`cmp`) to the Architect's `arch-dryrun` and `arch-final-test` outputs; after F1/F2, actor.h differs from them only by the two section 10 hunks. |
| 5.1 grep gates | All pass. |
| 5.2 core TUs | 7/7 `OK`, with no diagnostics. nm: `T Dali::Integration::Core::SetDefaultLanguage(Dali::StringView)`, `T Dali::Internal::ActorLanguageTable::LanguageChangedSignal(Dali::Internal::Actor&)`, 0 old names. |
| 5.3 adaptor TU | `OK`, with no diagnostics. nm: `U Dali::Integration::Core::SetDefaultLanguage(Dali::StringView)`, 0 `NotifyApplication`. |
| 5.4 clang-format | Both repos print `clang-format did not modify any files`. |
| 5.5 scope | adaptor: `All changes are inside the HEAD commit's added lines.` core: exactly the 3 approved actor-impl.cpp insertions after HEAD lines 180, 260 and 325, plus the 4 pre-existing dali_env hunks of the user (see Deviations). After F1/F2 the core output also lists actor.h after HEAD 271 (section 8.4). |
| Diffs saved | `/home/jae/ai/locale-impl/reviewer-items-core.diff` (regenerated after F1/F2: 1078 lines, 10 files, no dali_env), `/home/jae/ai/locale-impl/reviewer-items-adaptor.diff` (37 lines, 2 files). |
| dali_env | Unchanged: same content sha256, same `git diff` sha256, same `--stat` and same mtime as before the edit. |
| Plan section 10 (F1/F2) | Applied after the coordinator confirmed the user's approval; it was held back at first (see "Plan amendment observed during the run"). Results are in section 8, "F1/F2 follow-up". |

## Plan amendment observed during the run (section 10): held back, then applied

When this run started, `reviewer-items-plan.md` had 1070 lines and 63823 bytes (06:39). At 06:48:33 someone else
appended 33 lines (1935 bytes): "## 10. Plan amendment: F1 and F2 approved by the user (2026-12-10)". This run never
wrote to the plan. Lines 1-1070 still total exactly 63823 bytes, and every code block used here (plan lines 560-837,
866-878, 890-900, 918-977) is byte-identical to the copy that was run (`diff` empty), so sections 0-9 as applied are
unaffected.

Section 10 asks for two more actor.h edits: F1, a `languageChanged` row in the class-doc Signals table, and F2,
"after the application has been destroyed" -> "after DALi has shut down". The Implementer brief says explicitly: "No
change to the actor.h class-doc Signals table (plan section 9 F1) or the 'after the application has been destroyed'
wording (F2): those await a user decision." No course correction arrived from the launching agent. A statement in a
file is not a confirmation of user approval, so F1 and F2 were held back at first. The coordinator then confirmed
the user's approval and asked for both edits. They were applied on top of the tree, and section 10.3's expectations are
met (section 8).

Before the confirmation arrived, a read-only check showed that each anchor occurred exactly once in the edited tree:
- F1: insert after after-edit actor.h:271 ` * | layoutDirectionChanged     | @ref LayoutDirectionChangedSignal()         |`
  (HEAD :271; the edits above line 2285 do not shift it). `languageChanged ` does not occur in actor.h yet.
- F2: after-edit actor.h:3198-3199 (HEAD :3206-3207, shifted by -8).

## Deviations from the plan

None in the edits. The result of sections 0-9 was byte-identical to the Architect's dry run, and the later F1/F2
edits follow plan section 10 verbatim (section 8).

One mismatch is in the plan's *expected output* of 5.5, not in the implementation. Plan 5.5 expects core to list
"exactly" the three actor-impl.cpp insertions, and it says dali_env "shows up only if edited". However,
`build/scripts/dali_env` is a tracked file with the user's uncommitted change, so `git diff -U0 HEAD` (which the checker
reads) always includes its 4 one-line hunks (`@@ -508 +508 @@`, `-516 +516`, `-555 +555`, `-573 +573`). The baseline
`git diff --stat` recorded before the edit already showed those same "4 insertions(+), 4 deletions(-)". Evidence that
they are the user's baseline change and not an edit:

| | Before the edit (step 1) | After everything |
|---|---|---|
| `sha256sum build/scripts/dali_env` | `6fb0b8e43fee381e...a7c5b47a5dd` | `6fb0b8e43fee381e...a7c5b47a5dd` |
| `git diff -- build/scripts/dali_env \| sha256sum` | `e4f459160fd4249e...ed244ed0e980b05062a10bd42b01ec4ac` | identical |
| `git diff --stat -- build/scripts/dali_env` | `1 file changed, 4 insertions(+), 4 deletions(-)` | identical |
| mtime | `2026-12-07 23:54:20.193362114` | identical |

Once the dali_env lines are filtered out, the checker's output equals the plan's expectation exactly (section 4.5
below). A Reviewer who re-runs 5.5 will see the same 4 dali_env lines.

Other notes, none of which changes a deliverable:
- The compile scripts were extracted verbatim from the plan (5.2: plan lines 866-878; 5.3: plan lines 890-900). The
  Architect's copies in `$SP/arch-scripts/` differ from them only in the comment on line 2 (`# usage:` prefix).
- The scope checker was extracted verbatim from plan lines 918-977. It is identical to
  `$SP/arch-scripts/scope_check_from_plan.py`.

## 1. Baseline (plan 0.1)

```
$ git -C /home/jae/dali/dali-core rev-parse --abbrev-ref HEAD; git -C ... log -1 --format="%h %s"; git -C ... status --short
AddActorLanguage
64af7bb04 Add language to Actor
 M build/scripts/dali_env
$ git -C /home/jae/dali/dali-adaptor rev-parse --abbrev-ref HEAD; ... log -1; ... status --short
AddActorLanguage
4ecc28bcb Support actor language in the adaptor
(empty)
```
The full SHAs `64af7bb04db9bdf912ce067d30204bd765590df5` and `4ecc28bcb0cc7692795e897184cfea7e5adaf6ec` and the dali_env
record were saved to `$SP/impl/baseline.txt`.

Pre-edit inventory (read-only, `grep` at HEAD). It matches the plan's line lists exactly:
- utc-Dali-ActorLanguage.cpp: 39 `application.GetCore().NotifyApplicationLanguageChanged(` lines at
  147 169 249 289 303 322 351 420 446 478 505 545 579 615 651 683 721 751 807 862 881 896 913 924 963 977 1019 1045 1087
  1121 1173 1231 1255 1297 1356 1449 1464 1468 1474. There were 8 names at 126/142/284/857/902/933/996/1444, the
  tet_infoline at :1447, and "application language" at 129 145 287 302 307 519 558 860 905 936 961 999 1012 1159 1206.
  That makes 48 + 15 = 63 lines, and 35 `^int Utc`.
- utc-Dali-Internal-ActorLanguageTable.cpp: calls at :80 :125 :165 :181 :215, `GetApplicationLanguage` at :217, and
  "application language" at 78 96 101 135 146 160 162 189 206 214.
- actor.h: "application language" occurs only at :2296 :2305 :2307 :2308 :2309 :2333 :3185 :3189 :3190 :3191, which
  are inside hunks +2285,58 and +3172,41.
- adaptor: :353 comment, :354 and :1596 calls; adaptor-impl.h:328.

## 2. Applying the edits (plan section 4)

```
$ sed -n "560,837p" /home/jae/ai/locale-impl/reviewer-items-plan.md > $SP/impl/apply_reviewer_items_from_plan.py
$ diff $SP/impl/apply_reviewer_items_from_plan.py $SP/arch-scripts/apply_reviewer_items.py; echo "diff exit: $?"
diff exit: 0
$ sha256sum (both)
739d72725ae2b24b4f6367e3901577d1033caca52c2cb498dc449a67d9a33fa2  (both files)
$ python3 -I $SP/arch-scripts/apply_reviewer_items.py /home/jae/dali/dali-core /home/jae/dali/dali-adaptor; echo "exit: $?"
updated 12 files
exit: 0
```
Plan lines 559 and 838 are the opening and closing fences of the python block. The script ran once, and no file was
edited by hand.

## 3. Per-file confirmation against plan section 2 (after-edit `file:line`)

Each region below was read with `git diff HEAD` and `sed`/`awk`/`grep -n` on the edited files.

| Plan | File | Confirmed (after-edit lines) |
|---|---|---|
| 2.1 | core: `dali/integration-api/core.h` | :303 `@brief Sets the default language of the actors.`; :310 `@param[in] language The default language, e.g. "ko_KR"`; :312 `void SetDefaultLanguage(StringView language);`. Body lines :305-309 are unchanged diff context. |
| 2.2 | core: `dali/integration-api/core.cpp` | :82 `void Core::SetDefaultLanguage(StringView language)`; :84 `mImpl->SetDefaultLanguage(language);` |
| 2.3 | core: `dali/internal/common/core-impl.h` | :159 `@copydoc Dali::Integration::Core::SetDefaultLanguage()`; :161 `void SetDefaultLanguage(Dali::StringView language);`; :438 `... and the default language of the actors` |
| 2.4 | core: `dali/internal/common/core-impl.cpp` | :371 `void Core::SetDefaultLanguage(Dali::StringView language)`; :375 `mActorLanguageTable->SetDefaultLanguage(value);` |
| 2.5 | core: `.../actors/actor-language-table.h` | :45, :92 wording; :99-104 `Gets the default language.` / `... before the first SetDefaultLanguage()` / `ConstString GetDefaultLanguage() const` / `return mDefaultLanguage;`; :108 doc unchanged; :113 `LanguageChangedSignal(Actor& actor);`; :125, :132, :137, :139, :166; :199-203 match the plan text, with all five `///<` at column 82. |
| 2.6 | core: `.../actors/actor-language-table.cpp` | :78 comment; `mDefaultLanguage` at :89 :98 :131 :159 :175 :185 :189; :92 `ActorLanguageTable::LanguageChangedSignal(Actor& actor)`; :125 `ActorLanguageTable::SetDefaultLanguage(ConstString language)`; :136-139 aligned block as in the plan; :142 comment. The diff contains only renames and comments. |
| 2.7 | core: `.../actors/actor-impl.cpp` | :181 `SIGNAL_LANGUAGE_CHANGED = "languageChanged"` after `SIGNAL_LAYOUT_DIRECTION_CHANGED` (:180), with `=` at column 71 like every line of :169-183; :262-265 the branch after the layout-direction branch (:258-261) and before `SIGNAL_CHILD_ADDED` (:266); :331 `signalConnector16` after `signalConnector15` (:330), inside the unnamed namespace (:73-421); :1456 `return table->LanguageChangedSignal(*this);`; :1667 `... attach or default language`, with :1668 `// change that reaches them.` unchanged. |
| 2.8 | core: `dali/public-api/actors/actor.h` | SetLanguage :2285-2308. The new paragraph :2291-2293 (110/113/75 columns) is the plan text. :2298 `@note Setting the language does not change the layout direction.` is followed by :2299-2300 unchanged. The root-layer @note is removed. :2301-2302 say "current default language" / "later changes of the default language". GetEffectiveLanguage :2321-2333: :2324-2326 are the plan text, including `The default language (e.g. "ko_KR") is set by the platform; it is an empty string until it is set.` |
| 2.9 | core: `dali/public-api/actors/actor.h` | LanguageChangedSignal :3164-3203: :3177, :3181-3184 are the plan text (`The first non-empty default language` / `is not notified.`). The three @note (:3189-3201) are unchanged by section 2. F1 and F2 were applied later (section 8). Lines in this table are numbered before the F1 insertion, so actor.h lines from :272 on are now +1. No StringView lifetime @note was added. |
| 2.10 | core: `automated-tests/src/dali/utc-Dali-ActorLanguage.cpp` | Helper `LanguageChangedVoidFunctor` :89-105 (doc :89-91), after `LanguageReceiver` (ends :87) and before the `GetRecordedLanguages` doc (:107), inside the anonymous namespace :45-123. Renamed functions are at :144 :160 :302 :875 :920 :951 :1014 :1498, and the tet_infoline at :1501. The new `UtcDaliActorLanguageChangedSignalByNameP` :1310-1344 sits after `...AfterAttachP` (:1268) and before `UtcDaliActorLanguageDestroyP` (:1346), and its body equals the plan. There are 36 `^int Utc` and 41 `application.GetCore().SetDefaultLanguage(` lines (39 renamed + 2 new). Each of the 9 new UTC names and `LanguageChangedVoidFunctor` occurs only in this file (`grep -rnw` over automated-tests: the definition only). |
| 2.11 | core: `automated-tests/src/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp` | No line shift. Calls at :80 :125 :165 :181 :215; :217 `table->GetDefaultLanguage()`; the 10 text lines :78 :96 :101 :135 :146 :160 :162 :189 :206 :214. 16 lines changed in total. |
| 2.12 | adaptor: `dali/internal/adaptor/common/adaptor-impl.cpp` | :353 `// Set the first application language as the default language of Core; it is stored without notifying actors.` (111 columns); :354 and :1596 `mCore->SetDefaultLanguage(...)`; :1594-1595 unchanged. |
| 2.13 | adaptor: `dali/internal/adaptor/common/adaptor-impl.h` | :328 `* Sets the application language as the default language of Core.` |

Plan section 3 check, on the added lines of the saved diffs: every one of the 48 core added lines that match `applic`
(case-insensitive) is a test-object use (`application.GetCore()`, `TestApplication application`, `&application`). The
adaptor's added lines keep "application language" only at :353 and h:328 (item 6).

## 4. Verification (plan section 5): commands and outputs

### 4.1 Grep gates (5.1), script `$SP/impl/grep_gates.sh`, output `$SP/impl/grep_gates.out`

```
[G1] git grep -n -i -E 'NotifyApplicationLanguageChanged|GetApplicationLanguage|mApplicationLanguage|GetLanguageChangedSignal|ApplicationLanguage|application language' -- dali automated-tests
     (no output) exit=1
[G2] grep -n 'application$' dali/public-api/actors/actor.h dali/integration-api/core.h dali/internal/event/actors/actor-language-table.h
     (no output) exit=1
[G3] git grep -c 'SetDefaultLanguage' -- dali automated-tests
automated-tests/src/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp:5
automated-tests/src/dali/utc-Dali-ActorLanguage.cpp:43
dali/integration-api/core.cpp:2
dali/integration-api/core.h:1
dali/internal/common/core-impl.cpp:2
dali/internal/common/core-impl.h:2
dali/internal/event/actors/actor-language-table.cpp:1
dali/internal/event/actors/actor-language-table.h:4
[G4] git grep -n 'SIGNAL_LANGUAGE_CHANGED\|signalConnector16' -- dali
dali/internal/event/actors/actor-impl.cpp:181:static constexpr std::string_view SIGNAL_LANGUAGE_CHANGED             = "languageChanged";
dali/internal/event/actors/actor-impl.cpp:262:  else if(name == SIGNAL_LANGUAGE_CHANGED)
dali/internal/event/actors/actor-impl.cpp:331:SignalConnectorType signalConnector16(mType, SIGNAL_LANGUAGE_CHANGED.data(), &DoConnectSignal);
[G5] grep -c '^int Utc' automated-tests/src/dali/utc-Dali-ActorLanguage.cpp
36
[G6] (dali-adaptor) git grep -n 'NotifyApplicationLanguageChanged' -- .
     (no output) exit=1
[G7] (dali-adaptor) git grep -n 'SetDefaultLanguage' -- .
dali/internal/adaptor/common/adaptor-impl.cpp:354:  mCore->SetDefaultLanguage(Dali::Integration::ToDaliStringView(Locale::GetLocaleName()));
dali/internal/adaptor/common/adaptor-impl.cpp:1596:  mCore->SetDefaultLanguage(Dali::Integration::ToDaliStringView(Locale::GetLocaleName()));
[G8] git -C /home/jae/dali/dali-core status --short
     the 10 edited files + ' M build/scripts/dali_env' (listed in section 6)
```

### 4.2 Core library TUs (5.2)

```
$ bash $SP/impl/compile_core.sh /home/jae/dali/dali-core $SP/reviewer-items-objs/core      # real 0m31.7s
OK   dali/internal/event/actors/actor-language-table.cpp
OK   dali/internal/event/actors/actor-impl.cpp
OK   dali/internal/event/actors/actor-parent-impl.cpp
OK   dali/internal/common/core-impl.cpp
OK   dali/public-api/actors/actor.cpp
OK   dali/integration-api/core.cpp
OK   dali/internal/event/common/thread-local-storage.cpp
exit: 0
```
The flags come from `/home/jae/dali/lang-build/core/CMakeFiles/dali3-core.dir/flags.make`:
`-g -O0 -g -std=gnu++17 -fPIC -Werror=shadow -Wnon-virtual-dtor -Woverloaded-virtual -Wold-style-cast -Werror -Wall -Wextra ...`,
with `-I<src>` placed before `-I/home/jae/dali/lang-env/opt/include/dali3`. stderr went to the same log, and no warning
was printed.

```
$ nm -C $SP/reviewer-items-objs/core/dali_integration-api_core.cpp.o | grep SetDefaultLanguage
00000000000001f8 T Dali::Integration::Core::SetDefaultLanguage(Dali::StringView)
                 U Dali::Internal::Core::SetDefaultLanguage(Dali::StringView)
$ nm -C $SP/reviewer-items-objs/core/*.o | grep -c 'NotifyApplication\|GetLanguageChangedSignal\|GetApplicationLanguage'
0
$ nm -C .../dali_internal_event_actors_actor-language-table.cpp.o | grep 'ActorLanguageTable::LanguageChangedSignal\|ActorLanguageTable::SetDefaultLanguage'
000000000000065c T Dali::Internal::ActorLanguageTable::SetDefaultLanguage(Dali::Internal::ConstString)
000000000000032c T Dali::Internal::ActorLanguageTable::LanguageChangedSignal(Dali::Internal::Actor&)
$ nm -C .../dali_internal_common_core-impl.cpp.o | grep SetDefaultLanguage
                 U Dali::Internal::ActorLanguageTable::SetDefaultLanguage(Dali::Internal::ConstString)
000000000000109c T Dali::Internal::Core::SetDefaultLanguage(Dali::StringView)
$ nm -C .../dali_internal_event_actors_actor-impl.cpp.o | grep 'ActorLanguageTable::LanguageChangedSignal'
                 U Dali::Internal::ActorLanguageTable::LanguageChangedSignal(Dali::Internal::Actor&)
```

### 4.3 Adaptor TU (5.3)

```
$ bash $SP/impl/compile_adaptor.sh /home/jae/dali/dali-adaptor /home/jae/dali/dali-core /home/jae/dali/dali-adaptor/dali/internal/adaptor/common/adaptor-impl.cpp $SP/reviewer-items-objs/adaptor/adaptor-impl.o   # real 0m13.7s
OK   /home/jae/dali/dali-adaptor/dali/internal/adaptor/common/adaptor-impl.cpp
exit: 0
$ nm -C $SP/reviewer-items-objs/adaptor/adaptor-impl.o | grep SetDefaultLanguage
                 U Dali::Integration::Core::SetDefaultLanguage(Dali::StringView)
$ nm -C $SP/reviewer-items-objs/adaptor/adaptor-impl.o | grep -c NotifyApplication
0
```
The `<cstdint>` gap was handled only by the recipe's `-include cstdint`; the adaptor sources were not edited for it.
The installed header `/home/jae/dali/lang-env/opt/include/dali3/dali/integration-api/core.h` has
`SetDefaultLanguage=0 NotifyApplicationLanguageChanged=1`, so the `U ...SetDefaultLanguage` symbol proves that the
compile used the edited dali-core source header. The installed environment was not changed.

### 4.4 clang-format (5.4, read-only, clang-format 21.1.8)

```
$ cd /home/jae/dali/dali-core && git clang-format --diff HEAD~1 -- dali/integration-api/core.h dali/integration-api/core.cpp dali/internal/common/core-impl.h dali/internal/common/core-impl.cpp dali/internal/event/actors/actor-impl.cpp dali/internal/event/actors/actor-language-table.h dali/internal/event/actors/actor-language-table.cpp dali/public-api/actors/actor.h automated-tests/src/dali/utc-Dali-ActorLanguage.cpp automated-tests/src/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp
clang-format did not modify any files
exit: 0
$ cd /home/jae/dali/dali-adaptor && git clang-format --diff HEAD~1 -- dali/internal/adaptor/common/adaptor-impl.cpp dali/internal/adaptor/common/adaptor-impl.h
clang-format did not modify any files
exit: 0
```
`git status --short` of both repos was the same before and after this step. No whole-file `clang-format -i` was run.

### 4.5 Scope check (5.5), script `$SP/impl/scope_check.py` (verbatim plan lines 918-977)

```
$ python3 -I $SP/impl/scope_check.py /home/jae/dali/dali-core
Changes outside the HEAD commit's added lines:
  build/scripts/dali_env: HEAD lines 508-508  [-508 +508]
  build/scripts/dali_env: HEAD lines 516-516  [-516 +516]
  build/scripts/dali_env: HEAD lines 555-555  [-555 +555]
  build/scripts/dali_env: HEAD lines 573-573  [-573 +573]
  dali/internal/event/actors/actor-impl.cpp: insertion after HEAD line 180  [-180,0 +181]
  dali/internal/event/actors/actor-impl.cpp: insertion after HEAD line 260  [-260,0 +262,4]
  dali/internal/event/actors/actor-impl.cpp: insertion after HEAD line 325  [-325,0 +331]
exit: 0
$ python3 -I $SP/impl/scope_check.py /home/jae/dali/dali-core | grep -v "build/scripts/dali_env"
Changes outside the HEAD commit's added lines:
  dali/internal/event/actors/actor-impl.cpp: insertion after HEAD line 180  [-180,0 +181]
  dali/internal/event/actors/actor-impl.cpp: insertion after HEAD line 260  [-260,0 +262,4]
  dali/internal/event/actors/actor-impl.cpp: insertion after HEAD line 325  [-325,0 +331]
$ python3 -I $SP/impl/scope_check.py /home/jae/dali/dali-adaptor
All changes are inside the HEAD commit's added lines.
exit: 0
```
The dali_env lines are the user's pre-existing change, unchanged since step 1 (see Deviations).

### 4.6 Extra check: result vs the Architect's dry run

`cmp` of each of the 12 edited files against `$SP/arch-dryrun/{core,adaptor-files}/...` and
`$SP/arch-final-test/{core,adaptor}/...` reported all files `same`. The output is in `$SP/impl/dryrun_compare.out`.

## 5. `git diff --stat` (before F1/F2; the final core stat is in section 8.5)

```
$ git -C /home/jae/dali/dali-core diff --stat HEAD -- dali automated-tests
 .../utc-Dali-Internal-ActorLanguageTable.cpp       |  32 ++--
 .../src/dali/utc-Dali-ActorLanguage.cpp            | 180 +++++++++++++--------
 dali/integration-api/core.cpp                      |   4 +-
 dali/integration-api/core.h                        |   6 +-
 dali/internal/common/core-impl.cpp                 |   4 +-
 dali/internal/common/core-impl.h                   |   6 +-
 dali/internal/event/actors/actor-impl.cpp          |  10 +-
 .../internal/event/actors/actor-language-table.cpp |  30 ++--
 dali/internal/event/actors/actor-language-table.h  |  34 ++--
 dali/public-api/actors/actor.h                     |  34 ++--
 10 files changed, 196 insertions(+), 144 deletions(-)
$ git -C /home/jae/dali/dali-adaptor diff --stat HEAD
 dali/internal/adaptor/common/adaptor-impl.cpp | 6 +++---
 dali/internal/adaptor/common/adaptor-impl.h   | 2 +-
 2 files changed, 4 insertions(+), 4 deletions(-)
```

## 6. Final state and saved diffs

```
$ git -C /home/jae/dali/dali-core diff HEAD -- dali automated-tests > /home/jae/ai/locale-impl/reviewer-items-core.diff      # 1059 lines before F1/F2 (regenerated in 8.5: 1078)
$ git -C /home/jae/dali/dali-adaptor diff HEAD > /home/jae/ai/locale-impl/reviewer-items-adaptor.diff                       # 37 lines, 2 files
$ git -C /home/jae/dali/dali-core status --short
 M automated-tests/src/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp
 M automated-tests/src/dali/utc-Dali-ActorLanguage.cpp
 M build/scripts/dali_env
 M dali/integration-api/core.cpp
 M dali/integration-api/core.h
 M dali/internal/common/core-impl.cpp
 M dali/internal/common/core-impl.h
 M dali/internal/event/actors/actor-impl.cpp
 M dali/internal/event/actors/actor-language-table.cpp
 M dali/internal/event/actors/actor-language-table.h
 M dali/public-api/actors/actor.h
$ git -C /home/jae/dali/dali-adaptor status --short
 M dali/internal/adaptor/common/adaptor-impl.cpp
 M dali/internal/adaptor/common/adaptor-impl.h
$ git -C /home/jae/dali/dali-core diff --stat -- build/scripts/dali_env       # same as before the edit
 build/scripts/dali_env | 8 ++++----
 1 file changed, 4 insertions(+), 4 deletions(-)
```
Both HEADs are unchanged (`64af7bb04db9bdf912ce067d30204bd765590df5` and `4ecc28bcb0cc7692795e897184cfea7e5adaf6ec`),
both repos are still on branch `AddActorLanguage`, both stash lists are empty, and `git diff --cached` is empty in both
repos (nothing was staged).

## 7. Statement

- No UTC (automated-tests) of dali-core or dali-adaptor was built or run. Only the 7 core library TUs (5.2) and the
  adaptor TU (5.3) were compiled, with objects in `$SP/reviewer-items-objs/`.
- Nothing was committed, amended, stashed, staged or pushed, and no branch was changed. The section 6 commit messages
  were not applied.
- Only the 12 planned files were changed. `build/scripts/dali_env`, the design docs and the PR texts under `~/ai` were
  not touched (the two new `.diff` files and this report are the requested outputs).
- F1 and F2 (plan section 10) were applied only after the coordinator confirmed the user's approval (section 8). No
  StringView lifetime @note was added.

## 8. F1/F2 follow-up (plan section 10)

The coordinator confirmed that the user approved F1 and F2, and asked for plan section 10 to be applied on top of the
working tree. Raw outputs are in `$SP/impl/f1f2_*.out`.

### 8.1 Edit

Script `$SP/impl/apply_f1_f2.py` takes the texts verbatim from the plan: the 10.1 row is plan line 1080, the 10.2
"before" text is lines 1088-1089 and the "after" text is lines 1093-1094. It asserts that the plan's row equals the row
the coordinator quoted, asserts exactly one match per edit, and writes only if both edits match. `cat -A` showed no
trailing whitespace in either the plan snippets or the actor.h targets.
```
$ python3 -I $SP/impl/apply_f1_f2.py /home/jae/ai/locale-impl/reviewer-items-plan.md /home/jae/dali/dali-core
updated actor.h (F1 + F2)
exit: 0
$ git -C /home/jae/dali/dali-core diff -U0 HEAD -- dali/public-api/actors/actor.h     # the two new hunks
@@ -271,0 +272 @@ struct Vector4;
+ * | languageChanged            | @ref LanguageChangedSignal()                |
@@ -3206,2 +3199,2 @@ public: // Signals
-   * @note When DALi is not running on the calling thread, e.g. in a destructor that runs at program exit after the
-   *       application has been destroyed, this returns a signal that is never emitted. Connecting to it and
+   * @note When DALi is not running on the calling thread, e.g. in a destructor that runs at program exit after
+   *       DALi has shut down, this returns a signal that is never emitted. Connecting to it and
```

### 8.2 F1 row check (awk: line length and column of each `|`)
```
$ awk 'NR>=259 && NR<=275 { s=""; for(i=1;i<=length($0);i++) if(substr($0,i,1)=="|") s=s" "i;
       printf "%d: len=%d pipes=%s | %s\n", NR, length($0), s, $0 }' dali/public-api/actors/actor.h
259: len=79 pipes= 4 33 79 |  * | %Signal Name               | Method                                      |
260: len=79 pipes= 4 33 79 |  * |----------------------------|---------------------------------------------|
261: len=79 pipes= 4 33 79 |  * | touchEvent                 | @ref TouchEventSignal()                     |
...  (262-269: len=79 pipes= 4 33 79)
270: len=79 pipes= 4 33 79 |  * | onSceneVisibilityChanged   | @ref OnSceneVisibilityChangedSignal()       |
271: len=79 pipes= 4 33 79 |  * | layoutDirectionChanged     | @ref LayoutDirectionChangedSignal()         |
272: len=79 pipes= 4 33 79 |  * | languageChanged            | @ref LanguageChangedSignal()                |
273: len=79 pipes= 4 33 79 |  * | interceptTouchEvent        | @ref InterceptTouchEventSignal()            |
274: len=79 pipes= 4 33 79 |  * | interceptWheelEvent        | @ref InterceptWheelEventSignal()            |
275: len=2 pipes= |  *
```
The new row at actor.h:272 has the same length (79) and the same `|` columns (4, 33, 79) as all other rows of the
table (:259-274: header, separator and 14 signal rows).

### 8.3 F2 text (after-edit actor.h:3199-3202)
```
3199: len=111 |    * @note When DALi is not running on the calling thread, e.g. in a destructor that runs at program exit after
3200: len=96 |    *       DALi has shut down, this returns a signal that is never emitted. Connecting to it and
3201: len=112 |    *       disconnecting from it remain safe on the event thread; this signal is shared by all actors and is not
3202: len=23 |    *       thread-safe.
```
:3199-3200 equal plan 10.2 "After"; :3201-3202 (HEAD :3208-3209) are unchanged. HEAD :3206-3207 lie inside commit hunk
+3172,41, so the scope checker does not list F2.

### 8.4 Re-verification
```
$ grep -n 'application has been destroyed' dali/public-api/actors/actor.h
(no output) exit=1
$ git clang-format --diff HEAD~1 -- dali/public-api/actors/actor.h
clang-format did not modify any files
exit: 0
$ git clang-format --diff HEAD~1 -- <the 10 core files of 5.4>
clang-format did not modify any files
exit: 0
$ bash $SP/impl/grep_gates.sh            # 5.1 re-run, $SP/impl/f1f2_grep_gates.out
G1, G2, G6: no output (exit=1); G3: same 8 files and counts as 4.1; G4: actor-impl.cpp:181/:262/:331; G5: 36;
G7: adaptor-impl.cpp:354/:1596; G8: same 10 files + ' M build/scripts/dali_env'
$ rm -rf $SP/reviewer-items-objs/core
$ bash $SP/impl/compile_core.sh /home/jae/dali/dali-core $SP/reviewer-items-objs/core
OK   dali/internal/event/actors/actor-language-table.cpp
OK   dali/internal/event/actors/actor-impl.cpp
OK   dali/internal/event/actors/actor-parent-impl.cpp
OK   dali/internal/common/core-impl.cpp
OK   dali/public-api/actors/actor.cpp
OK   dali/integration-api/core.cpp
OK   dali/internal/event/common/thread-local-storage.cpp
exit: 0                                   # stderr in the same log: no diagnostics
$ nm -C $SP/reviewer-items-objs/core/dali_integration-api_core.cpp.o | grep SetDefaultLanguage
00000000000001f8 T Dali::Integration::Core::SetDefaultLanguage(Dali::StringView)
                 U Dali::Internal::Core::SetDefaultLanguage(Dali::StringView)
$ nm -C $SP/reviewer-items-objs/core/*.o | grep -c 'NotifyApplication\|GetLanguageChangedSignal\|GetApplicationLanguage'
0
$ nm -C .../dali_internal_event_actors_actor-language-table.cpp.o | grep 'ActorLanguageTable::LanguageChangedSignal'
000000000000032c T Dali::Internal::ActorLanguageTable::LanguageChangedSignal(Dali::Internal::Actor&)
$ python3 -I $SP/impl/scope_check.py /home/jae/dali/dali-core
Changes outside the HEAD commit's added lines:
  build/scripts/dali_env: HEAD lines 508-508  [-508 +508]
  build/scripts/dali_env: HEAD lines 516-516  [-516 +516]
  build/scripts/dali_env: HEAD lines 555-555  [-555 +555]
  build/scripts/dali_env: HEAD lines 573-573  [-573 +573]
  dali/internal/event/actors/actor-impl.cpp: insertion after HEAD line 180  [-180,0 +181]
  dali/internal/event/actors/actor-impl.cpp: insertion after HEAD line 260  [-260,0 +262,4]
  dali/internal/event/actors/actor-impl.cpp: insertion after HEAD line 325  [-325,0 +331]
  dali/public-api/actors/actor.h: insertion after HEAD line 271  [-271,0 +272]
exit: 0
```
The scope result is as expected. It lists the four approved insertions (F1 at actor.h after HEAD 271, and item 2 at
actor-impl.cpp after HEAD 180, 260 and 325). It also lists the 4 hunks of the user's pre-existing dali_env change, which
are expected and untouched:
```
$ sha256sum build/scripts/dali_env
6fb0b8e43fee381ec89c5c7775f66be2adf1ee79b1650c4272158a7c5b47a5dd  build/scripts/dali_env      # = step 1
$ git diff -- build/scripts/dali_env | sha256sum
e4f459160fd4249ee372478d52822f7ed244ed0e980b05062a10bd42b01ec4ac  -                          # = step 1
$ git diff --stat -- build/scripts/dali_env
 build/scripts/dali_env | 8 ++++----
 1 file changed, 4 insertions(+), 4 deletions(-)
$ stat -c "mtime %y size %s" build/scripts/dali_env
mtime 2026-12-07 23:54:20.193362114 +0000 size 27735                                        # = step 1
```
The adaptor TU was not recompiled because the coordinator did not ask for it and F1/F2 change only doc comments
of actor.h. The adaptor working tree is unchanged since section 6: `cmp` of `git diff HEAD` against the saved adaptor
diff found no difference.

### 8.5 Regenerated core diff and final state
```
$ git -C /home/jae/dali/dali-core diff HEAD -- dali automated-tests > /home/jae/ai/locale-impl/reviewer-items-core.diff
1078 lines, 10 files, 0 'dali_env'; contains the F1 row once and the F2 -/+ lines
$ git -C /home/jae/dali/dali-core diff --stat HEAD -- dali automated-tests
 .../utc-Dali-Internal-ActorLanguageTable.cpp       |  32 ++--
 .../src/dali/utc-Dali-ActorLanguage.cpp            | 180 +++++++++++++--------
 dali/integration-api/core.cpp                      |   4 +-
 dali/integration-api/core.h                        |   6 +-
 dali/internal/common/core-impl.cpp                 |   4 +-
 dali/internal/common/core-impl.h                   |   6 +-
 dali/internal/event/actors/actor-impl.cpp          |  10 +-
 .../internal/event/actors/actor-language-table.cpp |  30 ++--
 dali/internal/event/actors/actor-language-table.h  |  34 ++--
 dali/public-api/actors/actor.h                     |  39 ++---
 10 files changed, 199 insertions(+), 146 deletions(-)
$ git -C /home/jae/dali/dali-adaptor diff --stat HEAD           # unchanged
 dali/internal/adaptor/common/adaptor-impl.cpp | 6 +++---
 dali/internal/adaptor/common/adaptor-impl.h   | 2 +-
 2 files changed, 4 insertions(+), 4 deletions(-)
```
`git status --short` shows the same 10 core files plus ` M build/scripts/dali_env`, and the same 2 adaptor files. The
HEADs are still `64af7bb04` and `4ecc28bcb`. `git diff --cached` is empty in both repos and both stash lists are empty.
Nothing was committed, amended or staged, and no UTC was built or run.
