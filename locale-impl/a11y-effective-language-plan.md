# Plan: `dali.a11y.locale` from `Actor::GetEffectiveLanguage()`

Architect output. Nothing was edited, built or run. Every code fact below was checked with a tool in this session
and is cited as file:line. Repositories:

- dali-adaptor `/home/jae/dali/dali-adaptor`, branch `AddActorLanguage`, HEAD `db4381dfa`, clean tree (`git status --short` empty).
- dali-core `/home/jae/dali/dali-core`, branch `AddActorLanguage`, HEAD `64af7bb04`. Only the user's `build/scripts/dali_env` is modified. Do not touch it.

## 1. Scope

| # | File | Change |
|---|---|---|
| 1 | dali-adaptor `dali/internal/accessibility/bridge/bridge-accessible.cpp` | Body of `AddLocaleAttribute`: lines 61-71 replaced (section 2) |
| 2 | `/home/jae/ai/pr-actor-language-adaptor.md` | Lines 4 and 11 replaced; still 13 lines (section 4) |
| 3 | `/home/jae/ai/locale-subtree-design.md` | Lines 19, 300, 304, 305 and 307 changed, 2 lines inserted; 313 -> 315 lines (section 5) |
| 4 | `/home/jae/ai/locale-subtree-design-confluence.md` | Regenerated; lines 19, 302, 306, 307 and 309 change, 2 lines inserted; 315 -> 317 lines (section 6) |
| 5 | `/home/jae/ai/locale-subtree-design-confluence-wiki.txt` | Regenerated; lines 19, 164, 168, 169 and 171 change, 2 lines inserted; 177 -> 179 lines (section 6) |
| 6 | Commit message of `db4381dfa` | Proposal only (section 3). It is amended after the user approves. |

Not changed:

- dali-core.
- `adaptor-impl.cpp` and `adaptor-impl.h`.
- The call sites (bridge-accessible.cpp:641, :1201) and the includes.
- All tests.
- Design doc lines 6-7 (base commits) and the section 4 class diagram.
- `/home/jae/ai/locale-subtree-design-diagrams/*`.

The Implementer leaves the change uncommitted.

## 2. Code change

### Verified facts

- **HEAD code.** `AddLocaleAttribute` is at bridge-accessible.cpp:59-80, inside the anonymous namespace :51-574 (internal linkage).
  - It starts from `Locale::GetLocaleName()` (:62).
  - It walks `actor.GetParent()` with `actor.GetLanguage()` (:63-71).
  - An empty value erases the attribute (:72-79).
  - The base `1e77f24f2` version (:58-69) used `Locale::GetLocaleName()` only.
- **Call sites.**
  - `GetReadingMaterial` calls it for every object (:641).
  - `GetAttributes` calls it only when the object's actor is the window root layer (:1199-1202).
  - Both are D-Bus handlers (registered at :591 and :600). grep finds no other caller of either function, nor of `AddLocaleAttribute`.
- **`Dali::Actor::GetEffectiveLanguage() const`** is declared at core actor.h:2328-2341 (`@pre` initialized handle, :2338) and defined at actor.cpp:728-731. It calls `Internal::Actor::GetEffectiveLanguage()` (actor-impl.cpp:2120-2124):
  - It returns `""` when `ActorLanguageTable::Get()` is null. That happens when the thread has no Core: thread-local storage, actor-language-table.cpp:51-55 and thread-local-storage.cpp:114-117.
  - Otherwise `ActorLanguageTable::GetEffectiveLanguage` (actor-language-table.cpp:76-90) answers.
    - With no explicit language anywhere (`mExplicitLanguages` empty), it returns `mApplicationLanguage` without visiting any ancestor (:78-89).
    - Otherwise it walks `Internal::Actor::GetParent()` (actor-impl.h:267-270) up to the first actor with `HasExplicitLanguage()` (:81-87). Public `Actor::GetParent()` wraps the same pointer (actor.cpp:128-133), so an explicit language gives the same value that HEAD's loop finds.
- **`mApplicationLanguage`** is the value the adaptor passed last.
  - The only callers are `Adaptor::Start` (adaptor-impl.cpp:354) and the end of `UpdateLocale` (:1596); grep over dali-adaptor, dali-toolkit and dali-ui finds no others.
  - `UpdateLocale` is reached from `NotifyLanguageChanged` (:1405-1410) and `SetApplicationLocale` (:1572-1581).
  - The value is stored as given, and it is `""` before the first value (actor-language-table.cpp:125-139). Core UTCs cover this: utc-Dali-ActorLanguage.cpp:126-140 (empty before the first value) and :1346-1386 (empty after Core destruction).
- **`TextAbstraction::SetLocale`** (font-client.h:719, font-client.cpp:386-390) writes `LocaleState` (locale-context.cpp:70-80) and does not notify Core.
  - Its only callers are adaptor UTCs: utc-Dali-Locale.cpp:43, 76, 94, 104, 114, 121, 428, 433 and utc-Dali-TextLanguage.cpp:44, 175, 186 (`Text` = `TextAbstraction`, :147).
  - grep finds no call in dali-toolkit, dali-ui, dali-ui2, dali-ui3, dali-csharp-binder, dali-extension or dali-demo. The other `SetLocale(` hits are `MultilanguageSupport` and `AsyncTextLoader` members.
- **Objects without an actor.**
  - `ApplicationAccessible::GetInternalActor()` returns an empty handle (bridge-base.cpp:152-155), and so does `ProxyAccessible` (proxy-accessible.h:130-133).
  - `ActorAccessible::GetInternalActor()` returns `Self()` (actor-accessible.cpp:196-199), which asserts that the actor is alive (actor-accessible.h:289-297).
- **`Integration::ToStdString` overloads** (core string-utils.h):
  - `const String&` (inline, :45-48)
  - `String&&` (`DALI_CORE_API`, :60; defined at string-utils.cpp:24-27)
  - `const StringView&` (:71-75)
  - `const Property::Value&` (:87)

  A prvalue `Dali::String` selects `String&&`, the same overload that HEAD calls at :68.
- **Private prefix** `/home/jae/dali/lang-env/opt`:
  - `include/dali3/dali/integration-api/string-utils.h` is identical to the core source (cmp).
  - The installed actor.h declares `Dali::String GetEffectiveLanguage() const` (:2341). It differs from the source only in the `LanguageChangedSignal` doc comment (source :3186-3192).
  - `libdali3-core.so.3.0.0` exports `T Dali::Actor::GetEffectiveLanguage() const` and `T Dali::Integration::ToStdString[abi:cxx11](Dali::String&&)` (nm -DC).

### New code

Replace bridge-accessible.cpp:61-71 (old comment and loop):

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

with:

```cpp
  // The effective language of the object's actor; the application locale without an actor or with an empty language.
  std::string locale;
  if(actor)
  {
    locale = Dali::Integration::ToStdString(actor.GetEffectiveLanguage());
  }
  if(locale.empty())
  {
    locale = Dali::Internal::Adaptor::Locale::GetLocaleName();
  }
```

The whole function after the change (lines 72-80 are unchanged):

```cpp
void AddLocaleAttribute(std::unordered_map<std::string, std::string>& attributes, Dali::Actor actor)
{
  // The effective language of the object's actor; the application locale without an actor or with an empty language.
  std::string locale;
  if(actor)
  {
    locale = Dali::Integration::ToStdString(actor.GetEffectiveLanguage());
  }
  if(locale.empty())
  {
    locale = Dali::Internal::Adaptor::Locale::GetLocaleName();
  }
  if(locale.empty())
  {
    attributes.erase("dali.a11y.locale");
  }
  else
  {
    attributes["dali.a11y.locale"] = std::move(locale);
  }
}
```

- **Signature and call sites unchanged.** `Dali::Actor actor` stays by value. The prvalue `self->GetInternalActor()` initializes the parameter directly (C++17), so no handle is copied.
- **`if(actor)` is required.** `GetEffectiveLanguage()` requires an initialized handle (actor.h:2338).
- **Includes: keep all.**
  - `string-utils.h` (:24) is still used by `ToStdString`.
  - `locale-context.h` (:38) is still used by `GetLocaleName`.
  - The removed `Dali::String language` local needs no include of its own.
- **Formatting.** The function was piped through clang-format 21.1.8 with dali-adaptor's `.clang-format` (`ColumnLimit: 0` :131, `SpaceBeforeParens: Never` :278, `IndentWidth: 2` :177). Output equals input.

### Resulting value of `dali.a11y.locale`

| Case | HEAD `db4381dfa` | New |
|---|---|---|
| Actor; explicit language on itself or an ancestor | that language | same |
| Actor; no explicit language; Core value == `LocaleState` (normal case after `Start` / `UpdateLocale`) | `LocaleState` | same value (from Core) |
| Actor; no explicit language; after `TextAbstraction::SetLocale`, until the next `UpdateLocale` | new `LocaleState` | Core's last value (**accepted exception**) |
| Actor; no explicit language; inside `UpdateLocale` between :1585 and :1596 | new `LocaleState` | previous Core value (risk R2) |
| Actor; Core has no application language yet (`""`) | `LocaleState` | `LocaleState` (fallback) |
| Actor; no Core on the thread | `LocaleState` | `LocaleState` (fallback) |
| No actor (application object, proxy) | `LocaleState` | `LocaleState` |
| Final value `""` | attribute erased | attribute erased |

## 3. Commit message

The current message (`git log -1 --format=%B db4381dfa`) has 8 lines:

```
Support actor language in the adaptor

Notify Core of the application language at start and at the end of UpdateLocale.
Root layers with an explicit language keep the direction set by the application,
and dali.a11y.locale uses the nearest explicit language of the object's actor.

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
Change-Id: I3a19c4f241e9eaf4a571dc47c6330a32d98e0e0e
```

Proposed message: 8 lines, with widths 37/0/80/80/80/0/55/52 counted by a tool:

```
Support actor language in the adaptor

Notify Core of the application language at start and at the end of UpdateLocale.
Root layers with an explicit language keep the direction set by the application.
dali.a11y.locale follows the effective language, not TextAbstraction::SetLocale.

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
Change-Id: I3a19c4f241e9eaf4a571dc47c6330a32d98e0e0e
```

- Line 4: the final `,` becomes `.`.
- Line 5 is replaced. It states the new rule and the accepted exception.
- The trailers are kept.
- dali-adaptor has no commit-msg hook (`.git/hooks/commit-msg` is absent, and `core.hooksPath` is unset). The `Change-Id` line must therefore stay in the text given to `git commit --amend` after approval.

## 4. PR text (`/home/jae/ai/pr-actor-language-adaptor.md`)

Line 4, before:

```
- 접근성 속성 `dali.a11y.locale`이 객체 actor나 조상에 지정된 language를 따릅니다. 지정된 language가 없으면 기존 값을 그대로 씁니다.
```

Line 4, after:

```
- 접근성 속성 `dali.a11y.locale`이 객체 actor의 effective language를 따릅니다. actor와 조상에 지정된 language가 없으면 기존 값과 같습니다. 다만 devel API `TextAbstraction::SetLocale`은 Core에 전달되지 않으므로, 그 뒤에는 다음 `UpdateLocale`까지 Core가 마지막으로 받은 값을 씁니다.
```

Line 11, before:

```
- `BridgeAccessible`: `AddLocaleAttribute()`가 객체 actor부터 부모 쪽으로 찾은 첫 명시 language를 쓰고, 없으면 기존처럼 `Locale::GetLocaleName()`을 씁니다. 그래서 `TextAbstraction::SetLocale`로 바꾼 값도 그대로 반영됩니다. 속성을 넣는 객체(`GetAttributes`는 root layer, `GetReadingMaterial`은 모든 객체)와 빈 값 처리는 기존과 같습니다.
```

Line 11, after:

```
- `BridgeAccessible`: `AddLocaleAttribute()`가 객체 actor의 `Actor::GetEffectiveLanguage()`를 쓰고, actor가 없거나(애플리케이션 객체, proxy 객체) 값이 비면(Core가 없는 thread, Core가 처음 값을 받기 전) 기존처럼 `Locale::GetLocaleName()`을 씁니다. 명시 language가 하나도 없으면 Core가 조상을 돌지 않으므로, language를 쓰지 않는 앱은 접근성 조회 비용이 늘지 않습니다. 속성을 넣는 객체(`GetAttributes`는 root layer, `GetReadingMaterial`은 모든 객체)와 빈 값 처리는 기존과 같습니다.
```

After the edit, Summary and Changes still have 4 bullets each (at most 10 lines each), and the file still has 13 lines, ending with the attribution line.

## 5. Design doc edits (`/home/jae/ai/locale-subtree-design.md`)

### Sentences checked and left unchanged

| Line | Sentence (gist) | Why unchanged |
|---|---|---|
| 18 | 접근성 locale 속성은 ... effective language를 따릅니다 | Now literally true: the code calls `GetEffectiveLanguage()`. |
| 41 | 애플리케이션 language row; `TextAbstraction::SetLocale` does not reach core | Accurate (font-client.cpp:386-390; Core notified only at adaptor-impl.cpp:354 and :1596). Section 7 now refers back to it with "(2장)". |
| 146-150, 157 | Section 4 diagram: `BridgeAccessible` `[변경]`, edge "effective language" | Out of scope; matches the new code exactly. |
| 169 | dali-adaptor row: "접근성 locale 속성" responsibility | Accurate. |
| 286 | 6장 2번 effective 계산 | Accurate (actor-language-table.cpp:76-90). It is the reference for the new cost sentence. |
| 297, 299 | Section 7 ordering, and the pre-feature value (`LocaleState`) | Accurate (base 1e77f24f2:58-69). |
| 309-313 | Limitations / unsupported | Not about the a11y value. |

### Edits (exact; each "before" string occurs exactly once in the file, checked in a dry run)

**E1. Line 19 (section 1).** "동작과 비용이 지금과 같고" is true for cost again but has one behaviour exception.

Before:

```
- language를 지정하지 않는 앱은 동작과 비용이 지금과 같고, Actor 크기도 늘지 않습니다.
```

After:

```
- language를 지정하지 않는 앱은 동작과 비용이 지금과 같고, Actor 크기도 늘지 않습니다. 다만 devel API `TextAbstraction::SetLocale`을 부른 뒤에는 접근성 locale 속성 값이 다를 수 있습니다(7장).
```

**E2. Line 300 (section 7).** Its second sentence is no longer true. Replace the line with 2 lines (new lines 300-301).

Before:

```
- 연동 뒤에도 속성을 넣는 객체는 그대로이고, 값만 그 객체 actor의 effective language로 바뀝니다. 자신과 조상에 명시 language가 없으면 지금과 같은 값(`LocaleState`의 locale 이름)을 씁니다.
```

After:

```
- 연동 뒤에도 속성을 넣는 객체는 그대로이고, 값만 그 객체 actor의 effective language(`Actor::GetEffectiveLanguage()`)로 바뀝니다. actor가 없는 객체(애플리케이션 객체, proxy 객체)와 effective language가 빈 경우(core가 없는 thread, adaptor가 처음 값을 넘기기 전)에는 지금과 같은 값(`LocaleState`의 locale 이름)을 쓰고, 그 값도 비면 지금처럼 속성을 지웁니다.
- 자신과 조상에 명시 language가 없으면 effective language는 core의 애플리케이션 language이므로 지금과 같은 값입니다. 예외로 devel API `TextAbstraction::SetLocale`은 core에 전달되지 않으므로(2장), 이 API를 부른 뒤에는 다음 `UpdateLocale`까지 core가 마지막으로 받은 값을 씁니다. dali-ui와 dali-toolkit은 이 API를 부르지 않습니다.
```

**E3. Line 304 (section 8, 기능을 쓰지 않는 앱).** Insert one sentence before "core는 애플리케이션 language 문자열 하나를 더 저장합니다." (new line 305).

Before (substring):

```
애플리케이션 language가 바뀔 때도 signal 항목이 없으면 할 일이 없습니다. core는 애플리케이션 language 문자열 하나를 더 저장합니다.
```

After (substring):

```
애플리케이션 language가 바뀔 때도 signal 항목이 없으면 할 일이 없습니다. 접근성 locale 속성은 조상을 돌지 않고 애플리케이션 language를 바로 씁니다(6장 2번). core는 애플리케이션 language 문자열 하나를 더 저장합니다.
```

**E4. Line 305 (section 8, 기능을 쓰는 앱).** Insert one sentence after the effective-lookup sentence (new line 306).

Before (substring):

```
effective 조회는 트리 깊이에 비례하고 필요할 때만 합니다.
```

After (substring):

```
effective 조회는 트리 깊이에 비례하고 필요할 때만 합니다. 접근성 locale 속성은 속성을 읽을 때마다 effective를 구합니다.
```

**E5. Line 307 (section 8, 동작이 바뀌는 것).** The first sentence is made precise, and the exception is added as a second nested bullet (new lines 308-309).

Before:

```
  - 접근성 연동 뒤에는 명시 language가 있는 actor의 접근성 locale 속성이 그 language를 따릅니다.
```

After:

```
  - 접근성 연동 뒤에는 자신이나 조상에 명시 language가 있는 actor의 접근성 locale 속성이 그 language를 따릅니다.
  - devel API `TextAbstraction::SetLocale`을 부른 뒤에는 자신과 조상에 명시 language가 없는 actor의 접근성 locale 속성이 다음 `UpdateLocale`까지 core가 마지막으로 받은 애플리케이션 language를 씁니다(7장).
```

The edits follow the doc conventions:

- They hold conclusions only: no dates, no history, no review labels.
- API names are in English.
- No Mermaid block, `[신규]`/`[변경]` marker or base-commit line changes.

## 6. Confluence copies

**The premise needs a correction (verified).** The wiki copy *is* the exact output of the two scripts chained:

- `confluence-md.py locale-subtree-design.md -> X`. `X` is byte-identical to `locale-subtree-design-confluence.md` (cmp).
- `confluence-wiki.py locale-subtree-design-confluence.md -> Y`. `Y` is byte-identical to `locale-subtree-design-confluence-wiki.txt` (cmp).
- Running `confluence-wiki.py` directly on `locale-subtree-design.md` produces the "format-only" differences (title line, blank lines, 2-space nested bullets; 16 diff lines).
  - `confluence-wiki.py` expects the md copy. It handles 4-space nested items (`^    - `, confluence-wiki.py:47), which only `confluence-md.py` produces (:15-18), and it has no H1 rule (:44 matches `#{2,6}`).
  - The `-> confluence-wiki.py` chain is also the documented converter order in the user's notes.

Regenerating through the chain is therefore equivalent to editing only the changed sentences in place. A dry run applied E1-E5 in memory and piped the result through both scripts (`/dev/stdin` -> `/dev/stdout`, no files written). Only the lines listed below changed. Use the chain. If a hand edit is preferred, the result must still cmp-equal the chain output.

Procedure:

```bash
SP=/tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad
S=/home/jae/ai/locale-subtree-review/evidence/scripts
cd /home/jae/ai
# 0. Back up before editing, and confirm the copies are in sync now
cp locale-subtree-design.md                 $SP/design.before.md
cp locale-subtree-design-confluence.md      $SP/confluence.before.md
cp locale-subtree-design-confluence-wiki.txt $SP/wiki.before.txt
python3 -I $S/confluence-md.py   locale-subtree-design.md            $SP/chk.md   && cmp $SP/chk.md   locale-subtree-design-confluence.md
python3 -I $S/confluence-wiki.py locale-subtree-design-confluence.md $SP/chk.wiki && cmp $SP/chk.wiki locale-subtree-design-confluence-wiki.txt
# 1. Apply E1-E5 to locale-subtree-design.md (Edit tool, exact strings from section 5)
# 2. Regenerate (prints "title: View 서브트리 단위 Language 설계" and "images 5")
python3 -I $S/confluence-md.py   locale-subtree-design.md            locale-subtree-design-confluence.md
python3 -I $S/confluence-wiki.py locale-subtree-design-confluence.md locale-subtree-design-confluence-wiki.txt
# 3. Check the diffs
diff $SP/design.before.md     locale-subtree-design.md                 # 19c19, 300c300,301, 304,305c305,306, 307c308,309
diff $SP/confluence.before.md locale-subtree-design-confluence.md      # 19c19, 302c302,303, 306,307c307,308, 309c310,311
diff $SP/wiki.before.txt      locale-subtree-design-confluence-wiki.txt # 19c19, 164c164,165, 168,169c169,170, 171c172,173
```

- **Markdown copy.** The changed lines are identical to the design text above, except that the two nested bullets of E5 are indented by 4 spaces (`    - `).
- **Wiki copy.** The expected new lines come from the dry run. Inline code becomes `{{...}}`, bold becomes `*...*`, top-level bullets become `* ` and nested bullets become `** `.

```
19:  * language를 지정하지 않는 앱은 동작과 비용이 지금과 같고, Actor 크기도 늘지 않습니다. 다만 devel API {{TextAbstraction::SetLocale}}을 부른 뒤에는 접근성 locale 속성 값이 다를 수 있습니다(7장).
164: * 연동 뒤에도 속성을 넣는 객체는 그대로이고, 값만 그 객체 actor의 effective language({{Actor::GetEffectiveLanguage()}})로 바뀝니다. actor가 없는 객체(애플리케이션 객체, proxy 객체)와 effective language가 빈 경우(core가 없는 thread, adaptor가 처음 값을 넘기기 전)에는 지금과 같은 값({{LocaleState}}의 locale 이름)을 쓰고, 그 값도 비면 지금처럼 속성을 지웁니다.
165: * 자신과 조상에 명시 language가 없으면 effective language는 core의 애플리케이션 language이므로 지금과 같은 값입니다. 예외로 devel API {{TextAbstraction::SetLocale}}은 core에 전달되지 않으므로(2장), 이 API를 부른 뒤에는 다음 {{UpdateLocale}}까지 core가 마지막으로 받은 값을 씁니다. dali-ui와 dali-toolkit은 이 API를 부르지 않습니다.
169: * *기능을 쓰지 않는 앱:* Actor 크기 변화가 없습니다. 부모에 붙일 때는 표의 개수만 확인하고 순회하지 않습니다(6장 4번). 애플리케이션 language가 바뀔 때도 signal 항목이 없으면 할 일이 없습니다. 접근성 locale 속성은 조상을 돌지 않고 애플리케이션 language를 바로 씁니다(6장 2번). core는 애플리케이션 language 문자열 하나를 더 저장합니다.
170: * *기능을 쓰는 앱:* 명시 language가 있는 actor와 signal이 있는 actor마다 표 항목 하나를 씁니다. 순회는 {{SetLanguage}}와 부모에 붙일 때만 하고, 그 language를 물려받는 subtree 크기에 비례합니다. effective 조회는 트리 깊이에 비례하고 필요할 때만 합니다. 접근성 locale 속성은 속성을 읽을 때마다 effective를 구합니다. 애플리케이션 language가 바뀌면 signal 항목 수에 비례해 훑습니다.
172: ** 접근성 연동 뒤에는 자신이나 조상에 명시 language가 있는 actor의 접근성 locale 속성이 그 language를 따릅니다.
173: ** devel API {{TextAbstraction::SetLocale}}을 부른 뒤에는 자신과 조상에 명시 language가 없는 actor의 접근성 locale 속성이 다음 {{UpdateLocale}}까지 core가 마지막으로 받은 애플리케이션 language를 씁니다(7장).
```

(The line numbers above are labels. The file lines start with `* ` or `** `.)

**Diagrams.**

- Only the section 4 class diagram mentions the a11y bridge:
  - `A11y["BridgeAccessible"]` with `[변경] GetAttributes()` and `[변경] GetReadingMaterial()` (design.md:146-150).
  - The edge `A11y ..> InternalActor : effective language` (:157).
  - It is rendered in `internal-structure.svg`/`.png`. The svg holds the edge `id_A11y_InternalActor_6` with the label "effective language".
- The diagram names the relation, not the value rule, and the relation now matches the code exactly. It needs no change and is out of scope anyway.
- grep finds no a11y text in `api-classes.svg`, `app-locale-change.svg`, `move-detach-reattach.svg` or `set-view-locale.svg`, nor in the section 3 and 5.1-5.3 Mermaid blocks.
- The PNGs are binary. Each one is the render of the SVG of the same name, with the same timestamp.
- No PNG needs a re-upload.

## 7. Tests

**Decision: no UTC is added or changed.** Evidence:

1. **No dali-adaptor suite can reach `BridgeAccessible::GetReadingMaterial` or `GetAttributes`.**
   - grep over `automated-tests/src` finds no `BridgeAccessible`, `ReadingMaterial` or `dali.a11y.locale`.
   - `utc-Dali-Accessibility.cpp:202-219` only forces the current bridge down, and its `GetAttributes` (:109) is a test `Accessible`'s own map.
   - `dali-adaptor-internal` compiles only the listed sources (CMakeLists.txt:10-32, :67-95). Its "Ubuntu bridge tests" (:56-63) are IME tests.
   - `accessibility-navigation` tests only the sorting helper (its CMakeLists.txt:4, :17-21), and `gdbus` tests only the GDBus client (gdbus/CMakeLists.txt:7, README).
   - `Internal::Adaptor::Adaptor` is a stub in the UTCs (adaptor-test-adaptor-impl.h:30-46), so `Start`/`UpdateLocale`, the only Core notifications, never run.
   - `AddLocaleAttribute` has internal linkage (:51-574), and the library is built with `-fvisibility=hidden` (flags.make:16). A test cannot call it.
2. **dali-toolkit has a reachable harness, but it is out of scope.** dali-toolkit-internal's test D-Bus wrapper reaches the real bridge (`dali-toolkit-test-utils/accessibility-test-utils.cpp:199-202` `TestGetAttributes`; CMakeLists.txt:127-128).
   - Its only bridge-attribute test (`utc-Dali-Accessibility-Controls-BridgeUp.cpp:1035-1051`) queries a check box, not a root layer, so `AddLocaleAttribute` never runs there (bridge-accessible.cpp:1199-1202). That test is unaffected.
   - A new test there would be a change in another repository, outside this change, and needs a new `GetReadingMaterial` helper. It is an optional follow-up only if the user asks.
3. **No test anywhere checks `dali.a11y.locale`.** grep over dali-adaptor, dali-toolkit, dali-ui, dali-ui2, dali-ui3, dali-csharp-binder, dali-extension, dali-demo and screen-reader finds only bridge-accessible.cpp:74 and :78.
4. **dali-core UTCs cover the semantics the new code relies on:**
   - utc-Dali-ActorLanguage.cpp:126-140 (empty before the first application language)
   - :142-162 (application language for detached, scene and root-layer actors)
   - :164-196 (explicit and inherited values)
   - :1346-1386 (empty after Core destruction)
   - utc-Dali-Internal-ActorLanguageTable.cpp:230-241 (no table without Core)

Tests are not built or run in this task. The Implementer only compiles one translation unit (section 8).

## 8. Verification steps (Implementer)

Run every script with `bash`, because the tool shell is zsh, which does not word-split.

0. **Preconditions.** `git -C /home/jae/dali/dali-adaptor rev-parse --short HEAD` prints `db4381dfa`, and `git -C /home/jae/dali/dali-adaptor status --short` prints nothing.
1. **Compile script.** Write `$SP/compile-bridge-accessible.sh` (`SP` as in section 6):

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

   Basis for the script:
   - The make rule is `ccache /usr/bin/c++ $(CXX_DEFINES) $(CXX_INCLUDES) $(CXX_FLAGS) ... -c <src>` (build.make:6176).
   - flags.make:12, :14 and :16 hold the three variables. CXX_FLAGS contains `-g -O0 -std=gnu++17 ... -fvisibility=hidden ... -Werror=shadow -Werror -Wall`.
   - The extraction was dry-run without compiling. Each variable is one line, and the include list starts with `-I/home/jae/dali/dali-adaptor -I/home/jae/dali/lang-env/opt/include/dali3`.
   - `/usr/bin/c++` is GCC 15.2.0.
2. **Baseline (HEAD).** Run `bash $SP/compile-bridge-accessible.sh $SP/bridge-accessible-head.o`. It must exit 0 with no diagnostics.
   - The `<cstdint>` patch is not expected to be needed. `configuration-manager.h` and `web-engine-back-forward-list.h` are included only by `.cpp` files, never by a header (grep), and bridge-accessible.cpp includes neither.
   - If `uint32_t` is reported undeclared anyway:
     1. Run `git -C /home/jae/dali/dali-adaptor apply /home/jae/dali/lang-build/adaptor-env-fix.patch` (`git apply --check` passes at HEAD).
     2. Compile.
     3. After the last compile, revert with `git -C /home/jae/dali/dali-adaptor checkout -- dali/internal/system/common/configuration-manager.h dali/devel-api/adaptor-framework/web-engine/web-engine-back-forward-list.h`.
3. **Edit.** Apply the edit from section 2 (Edit tool; the old string is lines 61-71 verbatim).
4. **Format check.** Run `git -C /home/jae/dali/dali-adaptor clang-format --diff HEAD -- dali/internal/accessibility/bridge/bridge-accessible.cpp`. It must report no changes.
5. **Compile the change.** Run `bash $SP/compile-bridge-accessible.sh $SP/bridge-accessible-new.o`. It must exit 0 with no warnings (`-Wall -Werror -Werror=shadow`).
6. **Symbol check.**

   ```bash
   nm -C --undefined-only $SP/bridge-accessible-head.o | grep -E 'Dali::Actor::Get(Effective)?Language\(\) const'
   nm -C --undefined-only $SP/bridge-accessible-new.o  | grep -E 'Dali::Actor::Get(Effective)?Language\(\) const'
   ```

   Expected: the head object references only `GetLanguage() const`, and the new object only `GetEffectiveLanguage() const`. The private core library exports both new references (section 2), so linking is not at risk.
7. **Tree check.** `git -C /home/jae/dali/dali-adaptor status --short` must show exactly ` M dali/internal/accessibility/bridge/bridge-accessible.cpp`. If the patch was applied, it must already be reverted.
8. **Docs.** Apply E1-E5, regenerate both copies and run the diff checks (section 6).
9. **PR text.** Replace lines 4 and 11 (section 4), then check that `wc -l` still reports 13.
10. **Do not:**
    - commit, amend or install anything;
    - build or run any test;
    - touch dali-core or any dali-env.

## 9. Invariants and alternatives

| # | Invariant / prior decision | Satisfied by the plan? |
|---|---|---|
| I1 | Requirement: actor with a non-empty effective language -> that value; otherwise `Locale::GetLocaleName()`; `""` erases | Yes (section 2 code and table) |
| I2 | Call sites unchanged (`GetReadingMaterial` every object :641; `GetAttributes` root layer only :1199-1202) | Yes, not edited |
| I3 | No new API (public, devel or integration) | Yes. It uses the existing `Dali::Actor::GetEffectiveLanguage()` (core actor.h:2341). |
| I4 | ABI unchanged (and no new virtuals) | Yes. The function has internal linkage (:51-574), its signature is unchanged and no header is edited. |
| I5 | No dali-core change; user's `dali_env` untouched; nothing installed | Yes |
| I6 | Remove only includes that become unused | Yes. None becomes unused. |
| I7 | Project style (2-space indent, `if(`, braces on own lines) | Yes. clang-format left the function unchanged. |
| I8 | Thread model: actor and table access on the event thread (design 6장 1번) | Unchanged. The call is on the same thread as HEAD's `GetLanguage`/`GetParent` and the existing actor reads (:504-508, :634). Without a Core, the code falls back to `LocaleState` as HEAD did. |
| I9 | Design doc rules: conclusions only, no dates/history/labels, base commits by title, Mermaid inline, `[신규]`/`[변경]` | Yes. Prose-only edits; lines 6-7 and section 4 untouched. |
| I10 | Commit message at most 8 lines, English, trailers kept | Yes (8 lines) |
| I11 | PR: `### Summary` / `### Changes` at most 10 lines each, Korean | Yes (4 + 4 bullets) |
| I12 | Automated tests never run without the user's permission | Yes (compile of one translation unit only) |
| I13 | The accepted exception is documented (commit message, PR, design 7장/8장 and 1장 pointer) | Yes |
| I14 | No text/Label logic changes; dali-ui wiki mirrors doc sentences | Yes / not applicable (grep: dali-ui `wiki/` has no a11y or language text) |

| Option | Description | Verdict |
|---|---|---|
| A (chosen) | `GetEffectiveLanguage()`, falling back to `LocaleState` without an actor or with `""` | Satisfies I1-I14; carries the accepted exception |
| B | Keep HEAD's ancestor walk with `GetLanguage()` | Violates the approved requirement. Every app pays a per-level handle copy and a `Dali::String` per read, which contradicts design 1장 "비용이 지금과 같고". |
| C | `GetEffectiveLanguage()` with `LocaleState` only when there is no actor (the original `plan.md:1101` ternary) | Violates I1. Actor objects lose the attribute when Core has no application language or the thread has no Core. |
| D | Notify Core from `TextAbstraction::SetLocale` (font-client.cpp:386-390) | Changes a devel API's behaviour: a font API would emit `LanguageChangedSignal`. Contradicts design 2장 (line 41) and is not requested. |
| E | New core query to choose between the walk and `LocaleState` | Violates I3/I5 (new API, core change) |

## 10. Risks

- **R1. Accepted exception.** After `TextAbstraction::SetLocale`, actor objects without an explicit language report Core's last value until the next `UpdateLocale`. Objects without an actor (application object, proxies) report the new `LocaleState`, so the two kinds can disagree in that window. Exposure is limited to the callers, which are only adaptor UTCs (grep). `TextAbstraction::EnsureLocale` (font-client.cpp:370-374) only fills empty values (locale-context.cpp:47-58), so after `Start` it changes nothing; its callers are also only UTCs.
- **R2. `UpdateLocale` window.** Between `Locale::SetLocale` (adaptor-impl.cpp:1585) and `NotifyApplicationLanguageChanged` (:1596), actor objects report the previous value, where HEAD reported the new one. The window contains `SetRootLayoutDirection` (:1591) and `LocaleChangedSignal` (:1592).
  - The two readers are D-Bus handlers only (:591, :600), so a read falls in the window only if a nested main-loop iteration inside a `LocaleChangedSignal` handler dispatches an AT-SPI call.
  - The next read is correct. Negligible.
- **R3. Empty values.** An empty effective language comes from no Core on the thread (actor-impl.cpp:2120-2124) or from no application language yet (actor-language-table.cpp:125-139). It falls back to `LocaleState`, and an empty `LocaleState` still erases the attribute (:72-75), the same as HEAD. Edge case: if `LocaleState` was empty at `Start` and later filled, the fallback follows it. That is harmless.
- **R4. Threads.** Unchanged. Off the event thread, HEAD's `GetLanguage()` returned `""` without a table (actor-impl.cpp:2114-2118), so both versions fall back to `LocaleState`.
- **R5. Objects without an actor.** Unchanged (bridge-base.cpp:152-155, proxy-accessible.h:130-133).
- **R6. Cost.**
  - Apps with no explicit language pay O(1) per read: one TLS lookup and one emptiness check (actor-language-table.cpp:78-89). HEAD paid a handle copy and a `Dali::String` per ancestor level.
  - Apps with explicit languages walk raw pointers in core up to the nearest explicit ancestor (:81-87), which is cheaper than HEAD's handle walk.
  - Each read copies the result once into `Dali::String` and moves it into `std::string`.
- **R7. Value format.** Identical. Core stores `Locale::GetLocaleName()` as given (core-impl.cpp:371-376), and explicit values are stored as given (actor.h:2294). HEAD returned the same strings.
- **R8. Build environment.** The GCC 15 `<cstdint>` issue is not expected for this translation unit. The fallback is the patch plus revert (section 8 step 2). The private prefix actor.h differs from the source only in a doc comment, so the compile is unaffected.
