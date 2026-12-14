# Implementation: `dali.a11y.locale` from `Actor::GetEffectiveLanguage()`

Implementer output for `a11y-effective-language-plan.md`. Sections 2, 4, 5, 6 and 8 of the plan were applied in order.
Nothing was committed, amended, pushed or installed. No automated test was built or run. dali-core and every dali-env are untouched.

## Result

| Step (plan section 8) | Result |
|---|---|
| 0. Preconditions | dali-adaptor on `AddActorLanguage`, HEAD `db4381dfa`, `git status --short` empty. dali-core on `AddActorLanguage` `64af7bb04`, only ` M build/scripts/dali_env`. |
| 1. Compile script | Written verbatim from the plan: `$SP/compile-bridge-accessible.sh`. Extraction dry-check: each variable is 1 line, includes start with `-I/home/jae/dali/dali-adaptor -I/home/jae/dali/lang-env/opt/include/dali3`, 0 remaining `dali-adaptor-language` references. |
| 2. Baseline (HEAD) | exit 0, no diagnostics (log 0 bytes), 17 s. `<cstdint>` patch **not needed, not applied**. |
| 3. Edit | Lines 61-71 replaced. Lines 59-79 of the file are byte-identical (`cmp`) to the plan's "whole function after the change" block (plan lines 107-127). No tabs or trailing spaces. |
| 4. Format check | `clang-format did not modify any files` (exit 0), clang-format 21.1.8, dali-adaptor `.clang-format`. Re-run on the final tree: same. |
| 5. Compile the change | exit 0, no diagnostics (log 0 bytes), 16 s, with `-Wall -Werror -Werror=shadow`. |
| 6. Symbol check | head.o: only `GetLanguage() const`; new.o: only `GetEffectiveLanguage() const`, as expected. |
| 7. Tree check | Exactly ` M dali/internal/accessibility/bridge/bridge-accessible.cpp`. |
| 8. Docs | E1-E5 applied; both copies regenerated through the chain; all three diff hunk headers equal the plan's; all changed lines equal the plan's expected lines. |
| 9. PR text | Lines 4 and 11 replaced; `wc -l` = 13. |

`$SP` = `/tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad`.

## Deviations from the plan

None. Additions that change no deliverable:

- Extra checks: the `cmp` of the edited function against the plan block, the doc and PR line checks below, and a backup of the PR text (`$SP/pr.before.md`).
- nm also shows that head.o referenced `Dali::Actor::GetParent() const` and new.o does not; both reference `Dali::Integration::ToStdString[abi:cxx11](Dali::String&&)`. This confirms the plan's overload claim (section 2): the prvalue selects `String&&`.

## 1. Code: final `git -C /home/jae/dali/dali-adaptor diff`

```diff
diff --git a/dali/internal/accessibility/bridge/bridge-accessible.cpp b/dali/internal/accessibility/bridge/bridge-accessible.cpp
index 22c99b23b..4280f4c02 100644
--- a/dali/internal/accessibility/bridge/bridge-accessible.cpp
+++ b/dali/internal/accessibility/bridge/bridge-accessible.cpp
@@ -58,16 +58,15 @@ constexpr const char* COLLECTION_CONTAINER_ATTR = "collection_container";
 
 void AddLocaleAttribute(std::unordered_map<std::string, std::string>& attributes, Dali::Actor actor)
 {
-  // The nearest explicit language from the object's actor up to its root; the application locale without one.
-  std::string locale = Dali::Internal::Adaptor::Locale::GetLocaleName();
-  for(; actor; actor = actor.GetParent())
+  // The effective language of the object's actor; the application locale without an actor or with an empty language.
+  std::string locale;
+  if(actor)
   {
-    Dali::String language = actor.GetLanguage();
-    if(!language.Empty())
-    {
-      locale = Dali::Integration::ToStdString(std::move(language));
-      break;
-    }
+    locale = Dali::Integration::ToStdString(actor.GetEffectiveLanguage());
+  }
+  if(locale.empty())
+  {
+    locale = Dali::Internal::Adaptor::Locale::GetLocaleName();
   }
   if(locale.empty())
   {
```

`git diff --stat`: 1 file changed, 8 insertions(+), 9 deletions(-). The call sites (:641, :1201), the includes and the rest of the file are unchanged.

## 2. Compile

Script (`$SP/compile-bridge-accessible.sh`, verbatim from plan section 8 step 1):

```bash
#!/usr/bin/env bash
# Usage: bash compile-bridge-accessible.sh <output.o>
set -euo pipefail
SRC=/home/jae/dali/dali-adaptor
FM=/home/jae/dali/lang-build/adaptor/CMakeFiles/dali3-adaptor.dir/flags.make
get() { sed -n "s/^$1 = //p" "$FM" | sed "s#/home/jae/dali/dali-adaptor-language#$SRC#g"; }
DEFS=$(get CXX_DEFINES); INCS=$(get CXX_INCLUDES); FLAGS=$(get CXX_FLAGS)
# eval unescapes the \"...\" in the defines exactly as the Makefile recipe shell does
eval "/usr/bin/c++ $DEFS $INCS $FLAGS -c $SRC/dali/internal/accessibility/bridge/bridge-accessible.cpp -o $1"
```

The script expands to `/usr/bin/c++ $(CXX_DEFINES) $(CXX_INCLUDES) $(CXX_FLAGS) -c <src> -o <obj>`, the same as the make rule (build.make:6176) without ccache and the `-MD/-MT/-MF` dependency flags. Compiler: `c++ (Ubuntu 15.2.0-4ubuntu4) 15.2.0`.

| Run | Command | Exit | Diagnostics | Time | Object |
|---|---|---|---|---|---|
| HEAD `db4381dfa` (before the edit) | `bash $SP/compile-bridge-accessible.sh $SP/bridge-accessible-head.o > $SP/compile-head.log 2>&1` | 0 | none (`compile-head.log` is 0 bytes) | 17 s | 9556368 bytes |
| Change (after the edit) | `bash $SP/compile-bridge-accessible.sh $SP/bridge-accessible-new.o > $SP/compile-new.log 2>&1` | 0 | none (`compile-new.log` is 0 bytes) | 16 s | 9555560 bytes |

The `uint32_t` problem did not occur, so `/home/jae/dali/lang-build/adaptor-env-fix.patch` was never applied, and no revert was needed.

## 3. clang-format check

`git -C /home/jae/dali/dali-adaptor clang-format --diff HEAD -- dali/internal/accessibility/bridge/bridge-accessible.cpp` (run after the edit and again on the final tree):

```
clang-format did not modify any files
exit=0
```

## 4. Symbol check

```
$ nm -C --undefined-only $SP/bridge-accessible-head.o | grep -E 'Dali::Actor::Get(Effective)?Language\(\) const'
                 U Dali::Actor::GetLanguage() const
$ nm -C --undefined-only $SP/bridge-accessible-new.o  | grep -E 'Dali::Actor::Get(Effective)?Language\(\) const'
                 U Dali::Actor::GetEffectiveLanguage() const
```

The private core library exports both references of the new object (`nm -DC /home/jae/dali/lang-env/opt/lib/libdali3-core.so.3.0.0`):

```
00000000008a8170 T Dali::Integration::ToStdString[abi:cxx11](Dali::String&&)
00000000008b7e7c T Dali::Actor::GetEffectiveLanguage() const
```

## 5. Final tree status

```
$ git -C /home/jae/dali/dali-adaptor status --short
 M dali/internal/accessibility/bridge/bridge-accessible.cpp
$ git -C /home/jae/dali/dali-core status --short
 M build/scripts/dali_env
$ git -C /home/jae/dali/dali-adaptor rev-parse --short HEAD
db4381dfa
$ git -C /home/jae/dali/dali-adaptor stash list | wc -l
0
```

## 6. Design doc and Confluence copies

Before editing, the three files were backed up (`$SP/design.before.md`, `$SP/confluence.before.md`, `$SP/wiki.before.txt`), and both copies were confirmed in sync: the chain output `cmp`-equalled both existing copies.

E1-E5 were applied with the Edit tool. Before editing, each "before" string (read from the plan file's own lines) occurred exactly once, and no "after" string was present. After editing, applying the plan's strings programmatically to the backup gives a file `cmp`-equal to the edited design doc.

Regeneration (from `/home/jae/ai`, `S=/home/jae/ai/locale-subtree-review/evidence/scripts`):

```
$ python3 -I $S/confluence-md.py   locale-subtree-design.md            locale-subtree-design-confluence.md
title: View 서브트리 단위 Language 설계        (exit 0)
$ python3 -I $S/confluence-wiki.py locale-subtree-design-confluence.md locale-subtree-design-confluence-wiki.txt
images 5                                      (exit 0)
```

Line counts: design 313 -> 315, md copy 315 -> 317, wiki copy 177 -> 179 (as in plan section 1).

### `diff $SP/design.before.md locale-subtree-design.md` (exit 1)

```
19c19
< - language를 지정하지 않는 앱은 동작과 비용이 지금과 같고, Actor 크기도 늘지 않습니다.
---
> - language를 지정하지 않는 앱은 동작과 비용이 지금과 같고, Actor 크기도 늘지 않습니다. 다만 devel API `TextAbstraction::SetLocale`을 부른 뒤에는 접근성 locale 속성 값이 다를 수 있습니다(7장).
300c300,301
< - 연동 뒤에도 속성을 넣는 객체는 그대로이고, 값만 그 객체 actor의 effective language로 바뀝니다. 자신과 조상에 명시 language가 없으면 지금과 같은 값(`LocaleState`의 locale 이름)을 씁니다.
---
> - 연동 뒤에도 속성을 넣는 객체는 그대로이고, 값만 그 객체 actor의 effective language(`Actor::GetEffectiveLanguage()`)로 바뀝니다. actor가 없는 객체(애플리케이션 객체, proxy 객체)와 effective language가 빈 경우(core가 없는 thread, adaptor가 처음 값을 넘기기 전)에는 지금과 같은 값(`LocaleState`의 locale 이름)을 쓰고, 그 값도 비면 지금처럼 속성을 지웁니다.
> - 자신과 조상에 명시 language가 없으면 effective language는 core의 애플리케이션 language이므로 지금과 같은 값입니다. 예외로 devel API `TextAbstraction::SetLocale`은 core에 전달되지 않으므로(2장), 이 API를 부른 뒤에는 다음 `UpdateLocale`까지 core가 마지막으로 받은 값을 씁니다. dali-ui와 dali-toolkit은 이 API를 부르지 않습니다.
304,305c305,306
< - **기능을 쓰지 않는 앱:** Actor 크기 변화가 없습니다. 부모에 붙일 때는 표의 개수만 확인하고 순회하지 않습니다(6장 4번). 애플리케이션 language가 바뀔 때도 signal 항목이 없으면 할 일이 없습니다. core는 애플리케이션 language 문자열 하나를 더 저장합니다.
< - **기능을 쓰는 앱:** 명시 language가 있는 actor와 signal이 있는 actor마다 표 항목 하나를 씁니다. 순회는 `SetLanguage`와 부모에 붙일 때만 하고, 그 language를 물려받는 subtree 크기에 비례합니다. effective 조회는 트리 깊이에 비례하고 필요할 때만 합니다. 애플리케이션 language가 바뀌면 signal 항목 수에 비례해 훑습니다.
---
> - **기능을 쓰지 않는 앱:** Actor 크기 변화가 없습니다. 부모에 붙일 때는 표의 개수만 확인하고 순회하지 않습니다(6장 4번). 애플리케이션 language가 바뀔 때도 signal 항목이 없으면 할 일이 없습니다. 접근성 locale 속성은 조상을 돌지 않고 애플리케이션 language를 바로 씁니다(6장 2번). core는 애플리케이션 language 문자열 하나를 더 저장합니다.
> - **기능을 쓰는 앱:** 명시 language가 있는 actor와 signal이 있는 actor마다 표 항목 하나를 씁니다. 순회는 `SetLanguage`와 부모에 붙일 때만 하고, 그 language를 물려받는 subtree 크기에 비례합니다. effective 조회는 트리 깊이에 비례하고 필요할 때만 합니다. 접근성 locale 속성은 속성을 읽을 때마다 effective를 구합니다. 애플리케이션 language가 바뀌면 signal 항목 수에 비례해 훑습니다.
307c308,309
<   - 접근성 연동 뒤에는 명시 language가 있는 actor의 접근성 locale 속성이 그 language를 따릅니다.
---
>   - 접근성 연동 뒤에는 자신이나 조상에 명시 language가 있는 actor의 접근성 locale 속성이 그 language를 따릅니다.
>   - devel API `TextAbstraction::SetLocale`을 부른 뒤에는 자신과 조상에 명시 language가 없는 actor의 접근성 locale 속성이 다음 `UpdateLocale`까지 core가 마지막으로 받은 애플리케이션 language를 씁니다(7장).
```

### `diff $SP/confluence.before.md locale-subtree-design-confluence.md` (exit 1)

```
19c19
< - language를 지정하지 않는 앱은 동작과 비용이 지금과 같고, Actor 크기도 늘지 않습니다.
---
> - language를 지정하지 않는 앱은 동작과 비용이 지금과 같고, Actor 크기도 늘지 않습니다. 다만 devel API `TextAbstraction::SetLocale`을 부른 뒤에는 접근성 locale 속성 값이 다를 수 있습니다(7장).
302c302,303
< - 연동 뒤에도 속성을 넣는 객체는 그대로이고, 값만 그 객체 actor의 effective language로 바뀝니다. 자신과 조상에 명시 language가 없으면 지금과 같은 값(`LocaleState`의 locale 이름)을 씁니다.
---
> - 연동 뒤에도 속성을 넣는 객체는 그대로이고, 값만 그 객체 actor의 effective language(`Actor::GetEffectiveLanguage()`)로 바뀝니다. actor가 없는 객체(애플리케이션 객체, proxy 객체)와 effective language가 빈 경우(core가 없는 thread, adaptor가 처음 값을 넘기기 전)에는 지금과 같은 값(`LocaleState`의 locale 이름)을 쓰고, 그 값도 비면 지금처럼 속성을 지웁니다.
> - 자신과 조상에 명시 language가 없으면 effective language는 core의 애플리케이션 language이므로 지금과 같은 값입니다. 예외로 devel API `TextAbstraction::SetLocale`은 core에 전달되지 않으므로(2장), 이 API를 부른 뒤에는 다음 `UpdateLocale`까지 core가 마지막으로 받은 값을 씁니다. dali-ui와 dali-toolkit은 이 API를 부르지 않습니다.
306,307c307,308
< - **기능을 쓰지 않는 앱:** Actor 크기 변화가 없습니다. 부모에 붙일 때는 표의 개수만 확인하고 순회하지 않습니다(6장 4번). 애플리케이션 language가 바뀔 때도 signal 항목이 없으면 할 일이 없습니다. core는 애플리케이션 language 문자열 하나를 더 저장합니다.
< - **기능을 쓰는 앱:** 명시 language가 있는 actor와 signal이 있는 actor마다 표 항목 하나를 씁니다. 순회는 `SetLanguage`와 부모에 붙일 때만 하고, 그 language를 물려받는 subtree 크기에 비례합니다. effective 조회는 트리 깊이에 비례하고 필요할 때만 합니다. 애플리케이션 language가 바뀌면 signal 항목 수에 비례해 훑습니다.
---
> - **기능을 쓰지 않는 앱:** Actor 크기 변화가 없습니다. 부모에 붙일 때는 표의 개수만 확인하고 순회하지 않습니다(6장 4번). 애플리케이션 language가 바뀔 때도 signal 항목이 없으면 할 일이 없습니다. 접근성 locale 속성은 조상을 돌지 않고 애플리케이션 language를 바로 씁니다(6장 2번). core는 애플리케이션 language 문자열 하나를 더 저장합니다.
> - **기능을 쓰는 앱:** 명시 language가 있는 actor와 signal이 있는 actor마다 표 항목 하나를 씁니다. 순회는 `SetLanguage`와 부모에 붙일 때만 하고, 그 language를 물려받는 subtree 크기에 비례합니다. effective 조회는 트리 깊이에 비례하고 필요할 때만 합니다. 접근성 locale 속성은 속성을 읽을 때마다 effective를 구합니다. 애플리케이션 language가 바뀌면 signal 항목 수에 비례해 훑습니다.
309c310,311
<     - 접근성 연동 뒤에는 명시 language가 있는 actor의 접근성 locale 속성이 그 language를 따릅니다.
---
>     - 접근성 연동 뒤에는 자신이나 조상에 명시 language가 있는 actor의 접근성 locale 속성이 그 language를 따릅니다.
>     - devel API `TextAbstraction::SetLocale`을 부른 뒤에는 자신과 조상에 명시 language가 없는 actor의 접근성 locale 속성이 다음 `UpdateLocale`까지 core가 마지막으로 받은 애플리케이션 language를 씁니다(7장).
```

### `diff $SP/wiki.before.txt locale-subtree-design-confluence-wiki.txt` (exit 1)

```
19c19
< * language를 지정하지 않는 앱은 동작과 비용이 지금과 같고, Actor 크기도 늘지 않습니다.
---
> * language를 지정하지 않는 앱은 동작과 비용이 지금과 같고, Actor 크기도 늘지 않습니다. 다만 devel API {{TextAbstraction::SetLocale}}을 부른 뒤에는 접근성 locale 속성 값이 다를 수 있습니다(7장).
164c164,165
< * 연동 뒤에도 속성을 넣는 객체는 그대로이고, 값만 그 객체 actor의 effective language로 바뀝니다. 자신과 조상에 명시 language가 없으면 지금과 같은 값({{LocaleState}}의 locale 이름)을 씁니다.
---
> * 연동 뒤에도 속성을 넣는 객체는 그대로이고, 값만 그 객체 actor의 effective language({{Actor::GetEffectiveLanguage()}})로 바뀝니다. actor가 없는 객체(애플리케이션 객체, proxy 객체)와 effective language가 빈 경우(core가 없는 thread, adaptor가 처음 값을 넘기기 전)에는 지금과 같은 값({{LocaleState}}의 locale 이름)을 쓰고, 그 값도 비면 지금처럼 속성을 지웁니다.
> * 자신과 조상에 명시 language가 없으면 effective language는 core의 애플리케이션 language이므로 지금과 같은 값입니다. 예외로 devel API {{TextAbstraction::SetLocale}}은 core에 전달되지 않으므로(2장), 이 API를 부른 뒤에는 다음 {{UpdateLocale}}까지 core가 마지막으로 받은 값을 씁니다. dali-ui와 dali-toolkit은 이 API를 부르지 않습니다.
168,169c169,170
< * *기능을 쓰지 않는 앱:* Actor 크기 변화가 없습니다. 부모에 붙일 때는 표의 개수만 확인하고 순회하지 않습니다(6장 4번). 애플리케이션 language가 바뀔 때도 signal 항목이 없으면 할 일이 없습니다. core는 애플리케이션 language 문자열 하나를 더 저장합니다.
< * *기능을 쓰는 앱:* 명시 language가 있는 actor와 signal이 있는 actor마다 표 항목 하나를 씁니다. 순회는 {{SetLanguage}}와 부모에 붙일 때만 하고, 그 language를 물려받는 subtree 크기에 비례합니다. effective 조회는 트리 깊이에 비례하고 필요할 때만 합니다. 애플리케이션 language가 바뀌면 signal 항목 수에 비례해 훑습니다.
---
> * *기능을 쓰지 않는 앱:* Actor 크기 변화가 없습니다. 부모에 붙일 때는 표의 개수만 확인하고 순회하지 않습니다(6장 4번). 애플리케이션 language가 바뀔 때도 signal 항목이 없으면 할 일이 없습니다. 접근성 locale 속성은 조상을 돌지 않고 애플리케이션 language를 바로 씁니다(6장 2번). core는 애플리케이션 language 문자열 하나를 더 저장합니다.
> * *기능을 쓰는 앱:* 명시 language가 있는 actor와 signal이 있는 actor마다 표 항목 하나를 씁니다. 순회는 {{SetLanguage}}와 부모에 붙일 때만 하고, 그 language를 물려받는 subtree 크기에 비례합니다. effective 조회는 트리 깊이에 비례하고 필요할 때만 합니다. 접근성 locale 속성은 속성을 읽을 때마다 effective를 구합니다. 애플리케이션 language가 바뀌면 signal 항목 수에 비례해 훑습니다.
171c172,173
< ** 접근성 연동 뒤에는 명시 language가 있는 actor의 접근성 locale 속성이 그 language를 따릅니다.
---
> ** 접근성 연동 뒤에는 자신이나 조상에 명시 language가 있는 actor의 접근성 locale 속성이 그 language를 따릅니다.
> ** devel API {{TextAbstraction::SetLocale}}을 부른 뒤에는 자신과 조상에 명시 language가 없는 actor의 접근성 locale 속성이 다음 {{UpdateLocale}}까지 core가 마지막으로 받은 애플리케이션 language를 씁니다(7장).
```

### Comparison with the plan's expected lines

| File | Hunk headers | Plan (section 6) | Changed lines |
|---|---|---|---|
| design | `19c19, 300c300,301, 304,305c305,306, 307c308,309` | same | 19, 300, 301, 308, 309 equal the plan's "after" lines; 305/306 contain the E3/E4 "after" substrings |
| md copy | `19c19, 302c302,303, 306,307c307,308, 309c310,311` | same | 19, 302, 303, 307, 308 equal the new design lines; 310, 311 equal design 308, 309 with 4-space nested bullets |
| wiki copy | `19c19, 164c164,165, 168,169c169,170, 171c172,173` | same | 19, 164, 165, 169, 170, 172, 173 equal plan lines 344-350 exactly |

All 21 line comparisons were made by script (`$SP/doc-lines-check.py`): ALL OK. No diagram, Mermaid block, `[신규]`/`[변경]` marker or base-commit line changed.

## 7. PR text (`/home/jae/ai/pr-actor-language-adaptor.md`)

- Before editing, lines 4 and 11 were equal to plan lines 189 and 201. After editing, they are equal to plan lines 195 and 207.
- `diff $SP/pr.before.md` shows only `4c4` and `11c11`.
- Summary has 4 bullets and Changes has 4 bullets. The last line is the attribution line, followed by a final newline.

## 8. `wc -l`

```
   13 /home/jae/ai/pr-actor-language-adaptor.md
  315 /home/jae/ai/locale-subtree-design.md
  317 /home/jae/ai/locale-subtree-design-confluence.md
  179 /home/jae/ai/locale-subtree-design-confluence-wiki.txt
  824 total
```

## Files

Changed:

- `/home/jae/dali/dali-adaptor/dali/internal/accessibility/bridge/bridge-accessible.cpp` (uncommitted)
- `/home/jae/ai/locale-subtree-design.md`
- `/home/jae/ai/locale-subtree-design-confluence.md` (regenerated)
- `/home/jae/ai/locale-subtree-design-confluence-wiki.txt` (regenerated)
- `/home/jae/ai/pr-actor-language-adaptor.md`

Scratchpad (`$SP`):

- `compile-bridge-accessible.sh`, `bridge-accessible-head.o`, `bridge-accessible-new.o`, `compile-head.log`, `compile-new.log`
- backups `design.before.md`, `confluence.before.md`, `wiki.before.txt`, `pr.before.md`
- check scripts and outputs: `edits-check.py`, `doc-lines-check.py`, `design.expected.md`, `chk.md`, `chk.wiki`, `diff-*.txt`, `final-adaptor.diff`, `final-status.txt`, `nm-*.txt`, `clang-format.txt`

The commit message (plan section 3) is not part of this stage and was not touched.
