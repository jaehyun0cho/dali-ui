# Implementation: `Actor::SetLanguage` compares the inheriting subtree even when the effective language is unchanged

Stage: Implementer. Plan: `/home/jae/ai/locale-impl/plan-setlanguage-compare.md` (approved), section 9 checklist
followed in order. Worktree `/home/jae/dali/dali-core-language`, branch `AddActorLanguage`, HEAD `bfb0a7eba`
(unchanged: nothing committed, amended or pushed). Build/test used only the private prefix
`/home/jae/dali/lang-env/opt` (all 266 install lines of `core-make.log` are under it).

## Gate verdict: PASS

| Gate item | Result |
|---|---|
| Change matches the plan | every old string matched exactly once; `SetLanguage` body, `actor.h` block and new UTC are byte-identical to the plan's blocks (diffed against plan lines 87-124, 215-225, 261-299) |
| Syntax check (6.1) | `actor-impl.cpp rc=0`, `utc rc=0`, `files left: 0` |
| Library build (6.3) | `core build+install OK in 162 s`, exit 0, 0 `warning:` / 0 `error` in `core-make.log` |
| Test build (6.4) | `core tests build OK in 192 s`, exit 0, 227 objects, 0 `warning:` / 0 `error` in `core-tests-build.log` |
| Red/green (6.4) | pre-fix lib `rc=1` with `Test failed in utc-Dali-ActorLanguage.cpp:526, checking 0 == 1`; fixed lib `rc=0` |
| run-new-tests.sh (6.5) | `new/changed tests: pass=40 fail=0` |
| run-suites-percase.sh (6.6) | `dali-internal: total=300 fail=0 (15 s)`, `dali: total=4116 fail=0 (247 s)` |

## 1. Source changes

### `git -C /home/jae/dali/dali-core-language diff --stat`
```
 .../src/dali/utc-Dali-ActorLanguage.cpp            | 42 +++++++++++++++++++++-
 dali/internal/event/actors/actor-impl.cpp          | 13 +++----
 dali/public-api/actors/actor.h                     | 20 +++++------
 3 files changed, 58 insertions(+), 17 deletions(-)
```
`git status`: only these three files are modified; the regenerated `automated-tests/src/*/tct-*-core.h` are git-ignored.

### Full diff
```diff
diff --git a/automated-tests/src/dali/utc-Dali-ActorLanguage.cpp b/automated-tests/src/dali/utc-Dali-ActorLanguage.cpp
index 2ed9e627a..e7bb466e1 100644
--- a/automated-tests/src/dali/utc-Dali-ActorLanguage.cpp
+++ b/automated-tests/src/dali/utc-Dali-ActorLanguage.cpp
@@ -473,7 +473,7 @@ int UtcDaliActorLanguageChangedSignalExplicitSubtreeSkippedP(void)
 int UtcDaliActorLanguageChangedSignalEffectiveUnchangedP(void)
 {
   TestApplication application;
-  tet_infoline("Testing that SetLanguage that keeps the effective language emits nothing");
+  tet_infoline("Testing that SetLanguage that keeps the effective language emits nothing when every actor is up to date");
 
   application.GetCore().NotifyApplicationLanguageChanged("ko_KR");
 
@@ -497,6 +497,46 @@ int UtcDaliActorLanguageChangedSignalEffectiveUnchangedP(void)
   END_TEST;
 }
 
+int UtcDaliActorLanguageChangedSignalEffectiveUnchangedAfterRemoveP(void)
+{
+  TestApplication application;
+  tet_infoline("Testing that SetLanguage that keeps the effective language notifies a descendant whose removal was not notified");
+
+  application.GetCore().NotifyApplicationLanguageChanged("ko_KR");
+
+  std::vector<LanguageRecord> records;
+
+  Actor explicitParent = Actor::New();
+  Actor removed        = Actor::New();
+  Actor middle         = Actor::New();
+  Actor leaf           = Actor::New();
+  explicitParent.SetLanguage("ar_EG");
+  explicitParent.Add(removed);
+  removed.Add(middle);
+  middle.Add(leaf);
+  leaf.LanguageChangedSignal().Connect(&application, LanguageRecorder(records));
+
+  // Removal is not notified: the leaf uses the application language now, but was last notified "ar_EG"
+  explicitParent.Remove(removed);
+  DALI_TEST_EQUALS(records.size(), 0u, TEST_LOCATION);
+  DALI_TEST_EQUALS(leaf.GetEffectiveLanguage(), "ko_KR", TEST_LOCATION);
+
+  // The effective language of the middle actor stays "ko_KR", but its subtree is compared
+  middle.SetLanguage("ko_KR");
+  DALI_TEST_EQUALS(records.size(), 1u, TEST_LOCATION);
+  DALI_TEST_EQUALS(records[0].actor, leaf, TEST_LOCATION);
+  DALI_TEST_EQUALS(records[0].language, "ko_KR", TEST_LOCATION);
+
+  // Adding the removed actor again does not visit the subtree of the middle actor, which is up to date
+  Actor plainParent = Actor::New();
+  plainParent.Add(removed);
+  DALI_TEST_EQUALS(records.size(), 1u, TEST_LOCATION);
+  DALI_TEST_EQUALS(leaf.GetEffectiveLanguage(), "ko_KR", TEST_LOCATION);
+
+  records.clear();
+  END_TEST;
+}
+
 int UtcDaliActorLanguageChangedSignalInitialValueP(void)
 {
   TestApplication application;
diff --git a/dali/internal/event/actors/actor-impl.cpp b/dali/internal/event/actors/actor-impl.cpp
index 170c21086..947770347 100644
--- a/dali/internal/event/actors/actor-impl.cpp
+++ b/dali/internal/event/actors/actor-impl.cpp
@@ -1658,7 +1658,8 @@ Actor::~Actor()
   if(DALI_LIKELY(EventThreadServices::IsCoreRunning()))
   {
     // Remove the language entries first: UnregisterObject() below emits ObjectDestroyedSignal.
-    // Descendants are not notified; they compare when they are added to a parent again.
+    // Descendants are not notified; they are compared at the next SetLanguage(), attach or application language
+    // change that reaches them.
     if(mHasExplicitLanguage || mHasLanguageSignal)
     {
       ActorLanguageTable::Get()->RemoveActor(*this);
@@ -2088,7 +2089,6 @@ void Actor::SetLanguage(ConstString language)
     return;
   }
 
-  const ConstString oldLanguage = table->GetEffectiveLanguage(*this);
   if(language)
   {
     table->SetExplicitLanguage(*this, language);
@@ -2100,12 +2100,13 @@ void Actor::SetLanguage(ConstString language)
     mHasExplicitLanguage = false;
   }
 
-  // Traverse only when the effective language of this actor, and so of the inheriting subtree, changes.
-  const ConstString newLanguage = table->GetEffectiveLanguage(*this);
-  if(newLanguage != oldLanguage && table->IsTraversalRequired())
+  // Compare the inheriting subtree even if the effective language of this actor does not change: removal is not
+  // notified, so an actor in it may still hold the value notified before the removal, and once this actor has an
+  // explicit language, attaching an ancestor no longer visits it.
+  if(table->IsTraversalRequired())
   {
     ActorContainer changedActors;
-    mParentImpl.CollectLanguageChanges(*table, newLanguage, changedActors);
+    mParentImpl.CollectLanguageChanges(*table, table->GetEffectiveLanguage(*this), changedActors);
     table->Emit(changedActors);
   }
 }
diff --git a/dali/public-api/actors/actor.h b/dali/public-api/actors/actor.h
index 3c9dd1323..afff8b966 100644
--- a/dali/public-api/actors/actor.h
+++ b/dali/public-api/actors/actor.h
@@ -3180,16 +3180,16 @@ public: // Signals
    * language: The new effective language of the actor.
    *
    * The effective language is compared with the value last notified to the actor, and the signal is emitted
-   * with the current effective language if they differ, when SetLanguage() on the actor or one of its ancestors
-   * changes the effective language of the actor, when the actor is added to a parent (Add(), InsertAbove(),
-   * InsertBelow()) or an ancestor is added and neither the actor nor any actor between them has an explicit
-   * language, and when the application language changes. It is not emitted when the actor or an ancestor is
-   * removed from its parent (Remove(), Unparent(), RemoveAll(), destruction of the parent); the comparison is
-   * made when it is added to a parent again. An actor that has an explicit language on itself or an ancestor
-   * keeps its effective language when the application language changes, so it receives the signal then only if
-   * the value last notified to it is already outdated (e.g. it or an ancestor was removed from a parent and it
-   * has not been compared since). The order in which actors are notified of an application language change is
-   * unspecified. The first application language received at startup is not notified.
+   * with the current effective language if they differ, when SetLanguage() changes the explicit language of the
+   * actor or of an ancestor, when the actor or an ancestor is added to a parent (Add(), InsertAbove(),
+   * InsertBelow()), and when the application language changes. For an ancestor, the actor is compared only if
+   * neither the actor nor any actor between them has an explicit language, since otherwise its effective language
+   * stays the same. It is not emitted when the actor or an ancestor is removed from its parent (Remove(),
+   * Unparent(), RemoveAll(), destruction of the parent); the actor is compared at the next of these events that
+   * applies to it instead. An actor that has an explicit language on itself or an ancestor keeps its effective
+   * language when the application language changes, so it is not notified then. The order in which actors are
+   * notified of an application language change is unspecified. The first application language received at startup
+   * is not notified.
    *
    * @SINCE_3_0.4
    * @return The signal to connect to
```

### Edit verification (checklist 1-3)
- 1.1-1.3 `actor-impl.cpp`: the resulting `Actor::SetLanguage` (lines 2075-2112) is identical to the plan's
  "Resulting function" block (`diff` empty); `~Actor` comment now 3 lines (1660-1662).
- 3.1 `actor.h`: file stays 3247 lines; lines 3182-3192 identical to the plan's new block; max width 114.
  Preprocessed output of HEAD and edited `actor.h` is identical (`c++ $DEF $INC $FLG -E -x c++ - < actor.h | md5sum`
  = `ce9d9af9dabd2a3baf634ea34069bde6` for both; the plan quoted `cf528e23...` from a different command, the equality
  is what matters).
- 4.1/4.2 `utc-Dali-ActorLanguage.cpp`: 1442 -> 1482 lines, 34 -> 35 `int ...(void)` cases; new case at line 500,
  identical to plan lines 261-299, followed by a blank line and `UtcDaliActorLanguageChangedSignalInitialValueP`;
  old `tet_infoline` string count 0, new one at line 476.

## 2. Step log

### Checklist 4: clang-format (`/data/data/com.termux/files/usr/bin/clang-format`, version 21.1.8, repo `.clang-format`)
```
clang-format --style=file --assume-filename=<file> < <file> | diff - <file>
actor-impl.cpp: diff rc=0 (0 diff lines)
utc-Dali-ActorLanguage.cpp: diff rc=0 (0 diff lines)
(extra, informational) actor.h: 0 diff lines edited, 0 at HEAD
```

### 6.1 Syntax check (plan block run verbatim with `bash -s`)
Library flags: `-DDEBUG_ENABLED -DPIC -DSTDC_HEADERS -Ddali3_core_EXPORTS` and
`-g -O0 -g -std=gnu++17 -fPIC -Werror=shadow -Wnon-virtual-dtor -Woverloaded-virtual -Wold-style-cast -Werror -Wall -Wextra ...`;
test flags without `--coverage`/`-rdynamic`.
```
actor-impl.cpp rc=0
utc rc=0
files left: 0
(6.8 s wall)
```

### 6.2 Pre-fix library kept
`cp -L /home/jae/dali/lang-env/opt/lib/libdali3-core.so.3 <scratchpad>/old-core-lib/libdali3-core.so.3`
(72299688 bytes, md5 `1d5d00cc1c54e4d1b487ef8a58461581`, identical to the installed one at that time).

### 6.3 `bash /home/jae/dali/lang-build/build-core.sh`
```
core build+install OK in 162 s
build-core.sh exit=0
grep -c 'warning:' core-make.log   -> 0
grep -ci 'error'   core-make.log   -> 0
core-cmake.log: only "CMake Deprecation Warning at CMakeLists.txt:1 (CMAKE_MINIMUM_REQUIRED)", pre-existing
                (log identical to the 2026-12-08 baseline except the two timing lines)
objects built: 200 = 185 dali3-core.dir (the 184 TUs whose .o.d lists actor.h + const-string.cpp) + 15 linker-test.dir
ccache delta: hits +198 (all preprocessor mode), misses +2 (actor-impl.cpp, const-string.cpp: the two real compiles)
installed libdali3-core.so.3.0.0: 72365144 bytes, md5 9e08dec5820e6c313e535745ce981c9e (05:48:45)
```

### 6.4 `bash /home/jae/dali/lang-build/build-core-tests.sh` + header checks + red/green
```
core tests build OK in 192 s
build/src/dali-internal/tct-dali-internal-core (29960408 bytes), build/src/dali/tct-dali-core (81162712 bytes)
build-core-tests.sh exit=0
grep -c 'warning:' core-tests-build.log -> 0 ; grep -ci 'error' -> 0 ; objects built: 227
ccache delta: hits +225, misses +10
```
Plan block output (verbatim):
```
new case in header: 1
ConstString long cases left: 0
DALi Core:      3.0.3 (Dec  8 2026 18:40:02)
INFO: Trace Start: Test 
INFO: scene-impl.cpp: ChangedSurface(474) > Send Surface Rect Message, width[480], height[800]
Testing that SetLanguage that keeps the effective language notifies a descendant whose removal was not notified
Test failed in utc-Dali-ActorLanguage.cpp:526, checking 0 == 1
core-impl.cpp: Core(223) > Core policy enum : 0x0
pre-fix lib rc=1
DALi Core:      3.0.3 (Dec  8 2026 18:40:02)
INFO: Trace Start: Test 
INFO: scene-impl.cpp: ChangedSurface(474) > Send Surface Rect Message, width[480], height[800]
Testing that SetLanguage that keeps the effective language notifies a descendant whose removal was not notified
core-impl.cpp: Core(223) > Core policy enum : 0x0
fixed lib rc=0
```
- Line 526 is `DALI_TEST_EQUALS(records.size(), 1u, TEST_LOCATION);` right after `middle.SetLanguage("ko_KR");`
  (the expected red; the harness exits on the first failed check, so `records[0]` was not reached).
- Library actually loaded (ldd with the same environment): red run ->
  `<scratchpad>/old-core-lib/libdali3-core.so.3`, green run -> `/home/jae/dali/lang-env/opt/lib/libdali3-core.so.3`.
  The identical `DALi Core: 3.0.3 (Dec  8 2026 18:40:02)` banner comes from the version TU, which make did not rebuild.
- `rm -rf <scratchpad>/old-core-lib` done afterwards (confirmed gone).

### 6.5 `run-new-tests.sh` edit (lines 13-15 deleted) and run
```diff
--- /tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad/pre-edit/run-new-tests.sh
+++ /home/jae/dali/lang-build/run-new-tests.sh
@@ -10,8 +10,5 @@
 }
 run $B/dali/tct-dali-core src/dali/utc-Dali-ActorLanguage.cpp
 run $B/dali-internal/tct-dali-internal-core src/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp
-for t in UtcDaliConstStringLongerThanPage UtcDaliConstStringLongerThan65535; do
-  if timeout 120 $B/dali-internal/tct-dali-internal-core $t > /dev/null 2>&1; then pass=$((pass+1)); else fail=$((fail+1)); failed+=("$t"); fi
-done
 echo "new/changed tests: pass=$pass fail=$fail"
 for f in "${failed[@]}"; do echo "FAILED: $f"; done
```
```
new/changed tests: pass=40 fail=0
(7.7 s wall)
```

### 6.6 `bash /home/jae/dali/lang-build/run-suites-percase.sh`
```
dali-internal: total=300 fail=0 (15 s)
dali: total=4116 fail=0 (247 s)
run-suites-percase.sh exit=0
```
Case lists versus the 2026-12-08 baseline (copied to the scratchpad before the run):
- `dali`: 4115 -> 4116; added `UtcDaliActorLanguageChangedSignalEffectiveUnchangedAfterRemoveP` (result `0`), nothing removed.
- `dali-internal`: 302 -> 300; removed `UtcDaliConstStringLongerThan65535`, `UtcDaliConstStringLongerThanPage`, nothing added.
- `grep -vc '^0 '` on both results files: 0.

## 3. Design doc `/home/jae/ai/locale-subtree-design.md` (5.1), diagrams, Confluence copies

Each old line was taken from the plan file (lines 352/360/368/376/384/392 -> 356/364/372/380/388/396) and replaced
only after asserting it occurs exactly once, at the expected line. Result: 313 lines (unchanged), 5 mermaid blocks,
0 occurrences of "다음에 붙을 때", "다음에 붙일 때", "effective가 바뀌면", "다르게 남아".
````diff
--- /tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad/pre-edit/locale-subtree-design.md
+++ /home/jae/ai/locale-subtree-design.md
@@ -40,7 +40,7 @@
 | effective language | 자신부터 부모를 따라 올라가며 처음 만나는 명시 language입니다. 없으면 애플리케이션 language입니다. root layer와 윈도우 밖 actor도 같습니다 |
 | 애플리케이션 language | DALi `LocaleState`의 locale 이름으로, dali-adaptor integration API `LocaleContext::GetLocaleName()`의 값입니다. 첫 `.`부터 끝까지 빠지므로 인코딩과 그 뒤의 `@modifier`가 없습니다(예: `"ko_KR.UTF-8"` → `"ko_KR"`). adaptor가 시작할 때와 바뀔 때 core에 넘겨 주고, core는 저장만 하고 뜻은 해석하지 않습니다. 시스템 언어 변경과 기존 devel API `SetApplicationLocale`이 이 값을 바꿉니다. devel API `TextAbstraction::SetLocale`은 `UpdateLocale`을 거치지 않으므로 core에 전달되지 않습니다 |
 | 비교 | language는 문자열 그대로 비교합니다. 같은 언어라도 인코딩이 붙은 값과 붙지 않은 값은 다른 값입니다. 애플리케이션 language와 같은 형식이 되도록 앱은 인코딩 없이 넘깁니다(예: `"ar_EG"`) |
-| 변경 signal | `LanguageChangedSignal(actor, language)`은 effective language를 마지막으로 알린 값과 비교해 다르면 옵니다. 비교하는 때는 그 actor나 조상에 부른 `SetLanguage`가 그 actor의 effective language를 바꿀 때, 그 actor가 부모에 붙을 때(`Add`, `InsertAbove`, `InsertBelow`), 조상이 붙을 때 그 actor와 그 사이의 actor에 명시 language가 없을 때, 애플리케이션 language가 바뀔 때입니다. 떼어 낼 때는 오지 않고, 다음에 붙을 때 비교합니다. 자신이나 조상에 명시 language가 있는 actor는 애플리케이션 language가 바뀌어도 effective language가 바뀌지 않으므로, 마지막으로 알린 값이 지금 값과 같으면 오지 않습니다. 시작할 때 애플리케이션 language를 처음 받는 것은 알리지 않습니다 |
+| 변경 signal | `LanguageChangedSignal(actor, language)`은 effective language를 마지막으로 알린 값과 비교해 다르면 옵니다. 비교하는 때는 `SetLanguage`로 그 actor나 조상의 명시 language를 바꿀 때, 그 actor나 조상이 부모에 붙을 때(`Add`, `InsertAbove`, `InsertBelow`), 애플리케이션 language가 바뀔 때입니다. 조상일 때는 그 actor와 그 사이의 actor에 명시 language가 없을 때만 비교합니다. 있으면 그 actor의 effective language가 바뀌지 않기 때문입니다. 떼어 낼 때는 오지 않고, 그 actor를 다음에 비교할 때 옵니다. 자신이나 조상에 명시 language가 있는 actor는 애플리케이션 language가 바뀌어도 effective language가 바뀌지 않으므로 오지 않습니다. 시작할 때 애플리케이션 language를 처음 받는 것은 알리지 않습니다 |
 | 배치 방향 | language와 관계없습니다. 앱이 `SetLayoutDirection()`으로 지정합니다. 예외로, adaptor는 명시 language가 있는 root layer의 방향을 쓰지 않습니다(5.4) |
 
 ## 3. API
@@ -189,7 +189,7 @@
 
   App->>Core: [신규] SetLanguage("ar_EG")
   Core->>Table: [신규] 명시 값 기록
-  Core->>Core: [신규] effective가 바뀌면 subtree를 돌며 signal이 있는 actor를 모음<br/>(명시 language가 있는 자손 아래는 건너뜀, 마지막으로 알린 값과 같으면 제외)
+  Core->>Core: [신규] subtree를 돌며 signal이 있는 actor를 모음<br/>(명시 language가 있는 자손 아래는 건너뜀, 마지막으로 알린 값과 같으면 제외)
   Core-->>App: [신규] 순회 뒤 LanguageChangedSignal(actor, "ar_EG")
   App->>Ext: 번역 조회(resourceId, domain, "ar_EG")
   Ext-->>App: 번역 문자열
@@ -246,7 +246,7 @@
 ```
 
 - signal을 등록한 actor 중 자신과 조상 모두에 명시 language가 없는 것은 effective가 애플리케이션 language이므로 값이 바뀌어 signal을 받습니다. 윈도우 밖 actor도 같습니다.
-- 자신이나 조상에 명시 language가 있는 actor에는 effective language가 바뀌지 않으므로 보내지 않습니다. 마지막으로 알린 값이 지금 값과 다르게 남아 있던 actor만 지금 값으로 따라잡습니다.
+- 자신이나 조상에 명시 language가 있는 actor에는 effective language가 바뀌지 않으므로 보내지 않습니다.
 - binding을 다시 번역한 뒤에 보내므로, 앱이 처리기에서 설정한 글이 최종 값이 됩니다. 표를 다 훑은 뒤에 보냅니다(6장 7번).
 - 시작할 때도 adaptor는 `Adaptor::Start`에서 `LocaleState`를 채운 직후 같은 함수로 처음 값(`LocaleContext::GetLocaleName()`)을 넘깁니다. 이때는 signal을 보내지 않습니다.
 
@@ -270,7 +270,7 @@
   Table-->>App: [신규] LanguageChangedSignal(child, "ko_KR")
 ```
 
-- 떼어 낼 때, 부모가 소멸할 때, Scene 해제와 core 종료 때는 signal을 보내지 않습니다. 다음에 붙을 때 마지막으로 알린 값과 비교하므로 바뀐 language를 놓치지 않습니다.
+- 떼어 낼 때, 부모가 소멸할 때, Scene 해제와 core 종료 때는 signal을 보내지 않습니다. 떼어 낸 actor는 그 actor나 조상을 다시 붙일 때, 그 actor나 조상의 명시 language를 바꿀 때, 애플리케이션 language가 바뀔 때 마지막으로 알린 값과 비교하므로 바뀐 language를 놓치지 않습니다.
 - 마지막으로 알린 값의 처음 값은 그 actor의 signal을 처음 꺼낼 때의 effective language입니다.
 
 ### 5.4 윈도우와 root layer
@@ -285,9 +285,9 @@
 1. **저장:** actor별로는 명시 language만 저장합니다. actor에는 "명시 language 있음" bit 하나를 기존 bitfield에 두고, 값은 core 안의 표(actor → 값, event thread 전용)에 둡니다. 애플리케이션 language 값 하나도 표에 둡니다. adaptor가 넘겨 주며, core는 해석하지 않습니다.
 2. **effective 계산:** 부모를 따라 올라가며 bit가 켜진 첫 actor의 값을 씁니다. 없으면 애플리케이션 language입니다. 명시 language가 하나도 없으면 올라가지 않고 바로 애플리케이션 language입니다. adaptor가 처음 값을 넘기기 전에는 `""`입니다.
 3. **signal 저장:** `LanguageChangedSignal()`을 처음 부르면 표에 그 actor의 signal과 마지막으로 알린 값(그때의 effective)을 만들고, 기존 bitfield에 "signal 있음" bit를 켭니다. Actor 크기는 늘지 않습니다.
-4. **순회:** `SetLanguage`가 effective를 바꿀 때와 부모에 붙일 때 합니다. 붙이는 호출(`Add`, `InsertAbove`, `InsertBelow`)은 모두 `ActorParentImpl::AddChild`를 거치므로 그곳에서 합니다. 시작 actor와 그 자손을 돌되, 명시 language가 있는 자손 아래는 건너뜁니다. signal bit가 켜진 actor 중 effective가 마지막으로 알린 값과 다른 것만 모읍니다. signal이 있는 actor가 없거나, 명시 language가 하나도 없고 마지막으로 알린 값이 모두 애플리케이션 language와 같으면 돌지 않습니다. 뒤의 경우에는 모든 actor의 effective가 애플리케이션 language라 바뀔 값이 없습니다. 이를 위해 표는 명시 language의 수와, 애플리케이션 language와 다른 마지막으로 알린 값의 수를 셉니다.
+4. **순회:** `SetLanguage`가 명시 language를 바꿀 때(effective가 그대로여도)와 부모에 붙일 때 합니다. 붙이는 호출(`Add`, `InsertAbove`, `InsertBelow`)은 모두 `ActorParentImpl::AddChild`를 거치므로 그곳에서 합니다. 시작 actor와 그 자손을 돌되, 명시 language가 있는 자손 아래는 건너뜁니다. 그 아래는 그 명시 language를 지정할 때와 그 아래에 붙일 때 이미 비교했으므로 건너뛰어도 놓치는 actor가 없습니다. signal bit가 켜진 actor 중 effective가 마지막으로 알린 값과 다른 것만 모읍니다. signal이 있는 actor가 없거나, 명시 language가 하나도 없고 마지막으로 알린 값이 모두 애플리케이션 language와 같으면 돌지 않습니다. 뒤의 경우에는 모든 actor의 effective가 애플리케이션 language라 바뀔 값이 없습니다. 이를 위해 표는 명시 language의 수와, 애플리케이션 language와 다른 마지막으로 알린 값의 수를 셉니다.
 5. **보내기:** 순회하며 actor를 `ActorPtr`로 모으고, 순회가 끝난 뒤 모은 순서대로 보냅니다. 보내기 직전에 effective를 다시 구해 마지막으로 알린 값과 같으면 건너뛰고, 다르면 마지막으로 알린 값을 고친 뒤 그 값으로 보냅니다. 한 알림의 처리기들은 같은 값을 받습니다. 처리기가 `SetLanguage`나 붙이기로 그 actor의 effective를 바꾸면 처리기들이 끝난 뒤 새 값을 다시 알립니다. 처리기가 actor를 소멸시켜도 모은 actor는 살아 있습니다. core의 scene 연결 통지도 같은 방식으로 모은 뒤 보냅니다.
-6. **보내지 않는 경로:** `Remove`, `Unparent`, `RemoveAll`, 부모 소멸, Scene 해제, core 종료입니다. 다음에 붙일 때 따라잡습니다.
+6. **보내지 않는 경로:** `Remove`, `Unparent`, `RemoveAll`, 부모 소멸, Scene 해제, core 종료입니다. 그 actor를 다음에 비교할 때(2장) 따라잡습니다.
 7. **애플리케이션 language 변경:** adaptor는 시작할 때(`Adaptor::Start`에서 `LocaleState`를 채운 직후)와 `UpdateLocale` 끝에서 `Integration::Core::NotifyApplicationLanguageChanged(LocaleContext::GetLocaleName())`을 부릅니다. core는 값을 저장하고, 값이 바뀌었으면 표의 signal 항목만 훑어 effective가 마지막으로 알린 값과 다른 actor를 `ActorPtr`로 모은 뒤 5번처럼 보냅니다. 트리는 돌지 않고, 알리는 actor의 순서는 정해져 있지 않습니다. 처리기가 actor를 만들거나 소멸시키면 표가 바뀌므로, 훑는 동안에는 보내지 않습니다. core의 애플리케이션 language가 처음 정해질 때(`""` → 값)는 보내지 않고, 마지막으로 알린 값만 고칩니다. 4번의 "애플리케이션 language와 다른 마지막으로 알린 값의 수"는 애플리케이션 language를 기준으로 세므로, 값이 바뀌면(처음 정해질 때 포함) 훑으면서 새 값을 기준으로 다시 셉니다.
 8. **정리:** actor가 소멸할 때 표 항목을 지우고 개수를 고칩니다. `~Actor`의 `IsCoreRunning()` 검사 안에서 하므로, core가 종료된 뒤 소멸하는 handle은 표를 건드리지 않습니다.
 9. **방향:** language는 `LAYOUT_DIRECTION`에 영향을 주지 않습니다. 방향 관련 공개 문서는 바뀌지 않습니다.
````
- Pre-check: regenerating the Confluence copies from the pre-edit doc reproduced both existing copies byte for byte.
- `render.sh`: exit 0; `extracted 5`; widths api-classes 1776, internal-structure 3473, set-view-locale 1935,
  app-locale-change 2058, move-detach-reattach 1364. Only `set-view-locale.mmd` differs from the pre-edit doc's
  block (block line 12 = doc line 192).
- Copied only `set-view-locale.svg` (md5 `633411fb12e6b4a47c2361bdc7148940`) and `set-view-locale.png`
  (md5 `d85bf59f60800c06b405ab0e72060635`, 2904x1185) to `/home/jae/ai/locale-subtree-design-diagrams/`.
  Viewed the PNG: step 3 reads "[신규] subtree를 돌며 signal이 있는 actor를 모음 (명시 language가 있는 자손 아래는
  건너뜀, 마지막으로 알린 값과 같으면 제외)", no "effective가 바뀌면".
- Confluence copies regenerated with the plan command (`title: View 서브트리 단위 Language 설계`, `images 5`):
  `locale-subtree-design-confluence.md` 6 lines changed (its new lines are identical to the doc's new lines);
  `locale-subtree-design-confluence-wiki.txt` 5 lines changed (43, 128, 136, 152, 154; the mermaid edit is an image
  reference there).

## 4. PR text `/home/jae/ai/pr-actor-language-core.md` (5.2)
Same method (plan lines 419/427 -> 423/431). 34 lines (unchanged); Summary 6 bullets, Changes 7 bullets.
````diff
--- /tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad/pre-edit/pr-actor-language-core.md
+++ /home/jae/ai/pr-actor-language-core.md
@@ -11,9 +11,9 @@
 - `Integration::Core::NotifyApplicationLanguageChanged()` 추가. 처음 받는 비어 있지 않은 값은 알리지 않습니다.
 - `Internal::ActorLanguageTable` 추가: 명시 값, signal, 마지막으로 알린 값, 순회 생략용 개수 두 가지.
 - `ActorParentImpl::AddChild()` 끝에서 붙인 subtree를 순회합니다. 명시 language가 있는 자손 아래는 건너뛰고, 모은 뒤 보냅니다.
-- 떼기, 부모 소멸, Scene 해제, Core 종료 때는 보내지 않고 다음에 붙을 때 따라잡습니다. `~Actor`는 `IsCoreRunning()` 검사 안에서 표를 정리합니다.
+- 떼기, 부모 소멸, Scene 해제, Core 종료 때는 보내지 않고, 다시 붙이거나 명시 language를 바꾸거나 애플리케이션 language가 바뀔 때 따라잡습니다. `~Actor`는 `IsCoreRunning()` 검사 안에서 표를 정리합니다.
 - Core가 없을 때 `LanguageChangedSignal()`은 알림이 오지 않는 signal을 돌려줍니다.
-- UTC: `utc-Dali-ActorLanguage.cpp` 34개, `utc-Dali-Internal-ActorLanguageTable.cpp` 5개.
+- UTC: `utc-Dali-ActorLanguage.cpp` 35개, `utc-Dali-Internal-ActorLanguageTable.cpp` 5개.
 
 ### Examples
 ```cpp
````

## 5. Deviations and notes
No gate deviation. Notes:
1. 6.3 rebuilt 200 objects, not "about 185": `dali3-core` rebuilt exactly the planned 185 (184 `actor.h` dependents +
   `const-string.cpp`); the extra 15 are the `linker-test` target, whose TUs also include `actor.h`. Real compiles
   were exactly the two the plan named; everything else was a ccache preprocessor-mode hit.
2. The preprocessed-`actor.h` md5 differs from the plan's quoted value only because the command differs; HEAD and
   edited outputs are identical.
3. Re-rendering made `api-classes` and `internal-structure` differ slightly from the published copies (random control
   points in mermaid's curve paths; their `.mmd` sources are unchanged). As planned, they were not copied.
   `app-locale-change` and `move-detach-reattach` re-rendered byte-identically.
4. The plan scripts overwrote `build-logs/core-cmake.log`, `core-make.log`, `core-tests-build.log`,
   `dali{,-internal}-cases.txt`, `dali{,-internal}-results.txt`; the 2026-12-08 versions were copied first to
   `<scratchpad>/baseline-build-logs/`.

## 6. Files changed
- Worktree: `dali/internal/event/actors/actor-impl.cpp`, `dali/public-api/actors/actor.h`,
  `automated-tests/src/dali/utc-Dali-ActorLanguage.cpp` (uncommitted).
- Outside: `/home/jae/dali/lang-build/run-new-tests.sh`, `/home/jae/ai/locale-subtree-design.md`,
  `/home/jae/ai/locale-subtree-design-confluence.md`, `/home/jae/ai/locale-subtree-design-confluence-wiki.txt`,
  `/home/jae/ai/locale-subtree-design-diagrams/set-view-locale.{svg,png}`, `/home/jae/ai/pr-actor-language-core.md`;
  build outputs in `/home/jae/dali/lang-build/core`, `/home/jae/dali/lang-env/opt`,
  `automated-tests/build`, `/home/jae/ai/locale-impl/build-logs/`; renders in `<scratchpad>/r1244/`.
- `<scratchpad>` = `/tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad`; it also
  holds the pre-edit copies (`pre-edit/`), baseline logs, `red-green.log`, `run-new-tests.log`, `run-suites.out`.
- Not touched: `/home/jae/dali/dali-core`, `/home/jae/dali/dali-adaptor`, `/home/jae/dali/dali-ui`, dali-env.
