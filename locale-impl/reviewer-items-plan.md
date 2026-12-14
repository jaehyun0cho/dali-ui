# Reviewer items plan: SetDefaultLanguage rename, languageChanged by name, core doc cleanup

Architect stage output. Every code fact below was checked with a tool in the Architect session; citations are
`file:line` at the HEAD named here unless marked "after". The plan was also applied to a scratch copy (never to the
repositories): the edited core TUs and the adaptor TU compiled with the repositories' warning flags, clang-format
reported nothing, and the scope checker listed only the approved exception (section 0.3).

## 0. Baseline

### 0.1 Repositories

| Repo | Branch | HEAD | Working tree |
|---|---|---|---|
| `/home/jae/dali/dali-core` | AddActorLanguage | `64af7bb04` "Add language to Actor" | ` M build/scripts/dali_env` (user file: never touch, never stage) |
| `/home/jae/dali/dali-adaptor` | AddActorLanguage | `4ecc28bcb` "Support actor language in the adaptor" | clean |

### 0.2 Commit hunks (`git show -U0 --format= HEAD | awk ...`, HEAD line numbers)

dali-core (files added by the commit are marked ADDED):
```
automated-tests/src/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp   ADDED (+1,241)
automated-tests/src/dali/utc-Dali-ActorLanguage.cpp                          ADDED (+1,1482)
dali/integration-api/core.cpp            +82,5      (82-86)
dali/integration-api/core.h              +28        +300,14 (300-313)
dali/internal/common/core-impl.cpp       +41  +213,2  +270  +371,7 (371-377)  +1051,5
dali/internal/common/core-impl.h         +27  +55  +158,5 (158-162)  +384,6  +438,2 (438-439)
dali/internal/event/actors/actor-impl.cpp  +46  +1437,16 (1437-1452)  +1627,2  +1660,10 (1660-1669)  +2075,51
dali/internal/event/actors/actor-impl.h  +1957,5  +2302,36  +2678,3
dali/internal/event/actors/actor-language-table.cpp   ADDED (+1,223)
dali/internal/event/actors/actor-language-table.h     ADDED (+1,210)
dali/internal/event/actors/actor-parent-impl.cpp/.h, thread-local-storage.cpp/.h, file.list  (not touched by this plan)
dali/public-api/actors/actor.cpp         +33  +716,17  +1014,5   (not touched by this plan)
dali/public-api/actors/actor.h           +893,12 (893-904)  +2285,58 (2285-2342)  +3172,41 (3172-3212)
```
dali-adaptor:
```
dali/internal/accessibility/bridge/bridge-accessible.cpp  +24 +59 +61,10 +640 +1200   (not touched)
dali/internal/adaptor/common/adaptor-impl.cpp  +352,4 (352-355)  +706,5  +1593,4 (1593-1596)  +1646,4
dali/internal/adaptor/common/adaptor-impl.h    +248,2  +328  +461
```

### 0.3 Dry run performed by the Architect (scratch only)

Scratch dir: `/tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad/` (`arch-dryrun/`,
`arch-final-test/`, `arch-scripts/`). Fresh `git archive HEAD` exports of the 10 core files and the 2 adaptor files.

- The reference script of section 4 (`arch-scripts/apply_reviewer_items.py`) applied to a fresh export produces output
  byte-identical to the dry run that was checked below.
- Core TUs (section 5.2 recipe, `-Werror=shadow -Werror -Wall -Wextra -Wold-style-cast ...`): actor-language-table.cpp,
  actor-impl.cpp, actor-parent-impl.cpp, core-impl.cpp, actor.cpp, integration-api/core.cpp, thread-local-storage.cpp:
  all OK. `nm -C` shows `T Dali::Integration::Core::SetDefaultLanguage(Dali::StringView)`,
  `T Dali::Internal::ActorLanguageTable::LanguageChangedSignal(Dali::Internal::Actor&)`, and no old name.
- Adaptor TU (section 5.3 recipe): adaptor-impl.cpp OK; object has `U Dali::Integration::Core::SetDefaultLanguage`.
  Negative control: the same file compiled against the installed core headers only fails at adaptor-impl.cpp:354 and
  :1596 ("has no member named 'SetDefaultLanguage'"), which proves the include order of the recipe matters.
- clang-format 21.1.8 with each repo's `.clang-format`: whole-file runs on all 12 edited files report no change.
- Scope checker (section 5.5): core lists only the three approved actor-impl.cpp insertions; adaptor lists nothing.
- Baseline today: `git clang-format --diff HEAD~1 -- <files>` prints "clang-format did not modify any files" in both
  repositories, so the same command is a precise gate after the edit.

## 1. Summary of the changes per file

| # | File | HEAD lines | Commit hunk | Change |
|---|---|---|---|---|
| 1 | core: `dali/integration-api/core.h` | 303, 310, 312 | +300,14 | @brief, @param, rename to `SetDefaultLanguage` |
| 2 | core: `dali/integration-api/core.cpp` | 82, 84 | +82,5 | rename |
| 3 | core: `dali/internal/common/core-impl.h` | 159, 161, 438 | +158,5 / +438,2 | rename, member comment wording |
| 4 | core: `dali/internal/common/core-impl.cpp` | 371, 375 | +371,7 | rename |
| 5 | core: `.../actors/actor-language-table.h` | 45, 92, 99-104, 113, 125, 132, 137, 139, 166, 199-203 | ADDED | renames, wording, member realignment |
| 6 | core: `.../actors/actor-language-table.cpp` | 78, 89, 92, 98, 125, 131, 136-139, 142, 159, 175, 185, 189 | ADDED | renames, wording, assignment realignment |
| 7 | core: `.../actors/actor-impl.cpp` | 1450; 1661 | +1437,16; +1660,10 | rename call; comment wording |
| 7a | core: `.../actors/actor-impl.cpp` | insert after 180, after 260, after 325 | APPROVED EXCEPTION (item 2) | constant, DoConnectSignal branch, `signalConnector16` |
| 8 | core: `dali/public-api/actors/actor.h` | 2291-2296, 2301, 2304-2310, 2331-2334 | +2285,58 | SetLanguage / GetEffectiveLanguage docs |
| 9 | core: `dali/public-api/actors/actor.h` | 3185, 3189-3192 | +3172,41 | LanguageChangedSignal doc |
| 10 | core: `automated-tests/src/dali/utc-Dali-ActorLanguage.cpp` | 39 calls, 8 names, 16 text lines; insert after 88 and after 1291 | ADDED | renames, wording, helper functor, by-name UTC |
| 11 | core: `automated-tests/src/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp` | 78, 80, 96, 101, 125, 135, 146, 160, 162, 165, 181, 189, 206, 214, 215, 217 | ADDED | renames, wording |
| 12 | adaptor: `dali/internal/adaptor/common/adaptor-impl.cpp` | 353, 354, 1596 | +352,4 / +1593,4 | comment, renamed calls |
| 13 | adaptor: `dali/internal/adaptor/common/adaptor-impl.h` | 328 | +328 | wording |

Not touched: actor-impl.h, actor.cpp, actor-parent-impl.*, thread-local-storage.*, file.list, CMakeLists.txt,
bridge-accessible.cpp, the adaptor's AddWindow/SetRootLayoutDirection hunks, `build/scripts/dali_env`.

Names verified free before the rename (`grep -rn` over dali-core `dali` + `automated-tests`): `SetDefaultLanguage`,
`GetDefaultLanguage`, `mDefaultLanguage`, `DefaultLanguage`, "default language" do not occur; none of the 9 new UTC
names occurs. Old names occur only in the files above (`grep` of dali-core) and in dali-adaptor only at
adaptor-impl.cpp:354/:1596. Repos under `/home/jae/dali` (app-core, dali-csharp-binder, dali-demo, dali-extension,
dali-toolkit, dali-ui, dali-ui2, dali-ui3, screen-reader, tizenfx-stub) have no match; `maui` matches only an unrelated
Android `SetDefaultLanguage()` in TextToSpeech.android.cs:141/244. No tracked non-source file in dali-core mentions
them (`git grep` excluding *.cpp/*.h is empty).

## 2. Detailed changes

### 2.1 `dali/integration-api/core.h` (hunk +300,14)

Before (core.h:300-312):
```cpp
  // Language

  /**
   * @brief Notifies Core of the application language.
   *
   * Core stores the language as given and does not interpret it. Actors that have no explicit language on
   * themselves or their ancestors use it as their effective language (see Actor::GetEffectiveLanguage()).
   * When the language changes, Actor::LanguageChangedSignal() is emitted on each actor whose effective language
   * differs from the value last notified to it. The first non-empty language received is stored without emission.
   * Multi-threading note: this method should be called from the main thread.
   * @param[in] language The application language, e.g. "ko_KR"
   */
  void NotifyApplicationLanguageChanged(StringView language);
```
After:
```cpp
  // Language

  /**
   * @brief Sets the default language of the actors.
   *
   * Core stores the language as given and does not interpret it. Actors that have no explicit language on
   * themselves or their ancestors use it as their effective language (see Actor::GetEffectiveLanguage()).
   * When the language changes, Actor::LanguageChangedSignal() is emitted on each actor whose effective language
   * differs from the value last notified to it. The first non-empty language received is stored without emission.
   * Multi-threading note: this method should be called from the main thread.
   * @param[in] language The default language, e.g. "ko_KR"
   */
  void SetDefaultLanguage(StringView language);
```
Reason for "@brief Sets the default language of the actors.": it names the call by the new verb and says what the
default applies to, matching the body sentence ("Actors that have no explicit language ... use it"). The other body
lines state core facts only and stay unchanged ("received" still describes what Core receives through this call).

### 2.2 `dali/integration-api/core.cpp` (hunk +82,5)
- core.cpp:82 `void Core::NotifyApplicationLanguageChanged(StringView language)` -> `void Core::SetDefaultLanguage(StringView language)`
- core.cpp:84 `mImpl->NotifyApplicationLanguageChanged(language);` -> `mImpl->SetDefaultLanguage(language);`

### 2.3 `dali/internal/common/core-impl.h` (hunks +158,5 and +438,2)
- :159 `@copydoc Dali::Integration::Core::NotifyApplicationLanguageChanged()` -> `@copydoc Dali::Integration::Core::SetDefaultLanguage()`
- :161 `void NotifyApplicationLanguageChanged(Dali::StringView language);` -> `void SetDefaultLanguage(Dali::StringView language);`
- :438 `///< Explicit languages, language signals and the application language of the actors` -> `///< Explicit languages, language signals and the default language of the actors`

### 2.4 `dali/internal/common/core-impl.cpp` (hunk +371,7)
- :371 `void Core::NotifyApplicationLanguageChanged(Dali::StringView language)` -> `void Core::SetDefaultLanguage(Dali::StringView language)`
- :375 `mActorLanguageTable->NotifyApplicationLanguageChanged(value);` -> `mActorLanguageTable->SetDefaultLanguage(value);`

### 2.5 `dali/internal/event/actors/actor-language-table.h` (ADDED file)
- :45 `... of the actors, and the application language.` -> `... of the actors, and the default language.`
- :92 `* its ancestors, or the application language.` -> `* its ancestors, or the default language.`
- :98-105 (approved items 3 and 7):
  ```cpp
    /**
     * @brief Gets the default language.
     * @return The default language, or an empty string before the first SetDefaultLanguage()
     */
    ConstString GetDefaultLanguage() const
    {
      return mDefaultLanguage;
    }
  ```
- :113 `Dali::Actor::LanguageChangedSignalType& GetLanguageChangedSignal(Actor& actor);` -> `... LanguageChangedSignal(Actor& actor);`
  (item 4; the doc above it, "Gets the language changed signal of an actor, creating it on the first call.", stays).
  After the rename `grep -rn 'Get[A-Za-z]*ChangedSignal(' dali --include='*.h'` is empty (today its only hit is :113);
  precedents: actor-devel.h:264 `ChildOrderChangedSignal(Actor actor)`, actor-parent-impl.h:187 `ChildAddedSignal()`.
- :125 `*         notified equals the application language` -> `*         notified equals the default language`
- :132 `... collected by a traversal or by NotifyApplicationLanguageChanged()` -> `... or by SetDefaultLanguage()`
- :137/:139 `@copydoc Dali::Integration::Core::SetDefaultLanguage()` / `void SetDefaultLanguage(ConstString language);`
- :166 `... differs from the application language.` -> `... differs from the default language.`
- :199-203 final text (clang-format realigns all five trailing comments because the longest member text shrinks from
  `mApplicationLanguageReceived{false};` (36 chars) to 32 chars (`mDefaultLanguageReceived{false};` and
  `mDifferentLastNotifiedCount{0u};`), a 4-column shift; lines 199-200 change only in whitespace):
  ```cpp
    std::unordered_map<const Actor*, ConstString> mExplicitLanguages;              ///< Explicit language of each actor, never empty
    std::unordered_map<Actor*, SignalEntry>       mSignalEntries;                  ///< Signal and language last notified of each actor
    ConstString                                   mDefaultLanguage;                ///< The default language
    uint32_t                                      mDifferentLastNotifiedCount{0u}; ///< Signals whose language last notified differs from mDefaultLanguage
    bool                                          mDefaultLanguageReceived{false}; ///< Whether a non-empty default language has been received
  ```
  Note: `git clang-format --diff HEAD` (changed lines only) would accept the old, wider comment column for the renamed
  lines; the file is ADDED by the commit, so its whole content is checked at review time. Use the text above, and
  gate with `--diff HEAD~1` (section 5.4).

### 2.6 `dali/internal/event/actors/actor-language-table.cpp` (ADDED file)
- :78 `// Without any explicit language, every actor uses the application language.` -> `... uses the default language.`
- :89, :98, :131, :159, :175, :185, :189 `mApplicationLanguage` -> `mDefaultLanguage`
- :92 `ActorLanguageTable::GetLanguageChangedSignal(Actor& actor)` -> `ActorLanguageTable::LanguageChangedSignal(Actor& actor)`
- :125 `void ActorLanguageTable::NotifyApplicationLanguageChanged(ConstString language)` -> `void ActorLanguageTable::SetDefaultLanguage(ConstString language)`
- :136-139 final text (AlignConsecutiveAssignments, `.clang-format`:6-7):
  ```cpp
    // The first default language is stored without notification.
    const bool notify        = mDefaultLanguageReceived;
    mDefaultLanguage         = language;
    mDefaultLanguageReceived = true;
  ```
- :142 `// The count depends on the application language, ...` -> `// The count depends on the default language, ...`

No logic change: every edit in the table is a rename or a comment.

### 2.7 `dali/internal/event/actors/actor-impl.cpp`

Renames inside the commit hunks:
- :1450 (hunk +1437,16) `return table->GetLanguageChangedSignal(*this);` -> `return table->LanguageChangedSignal(*this);`
- :1661 (hunk +1660,10) `// Descendants are not notified; they are compared at the next SetLanguage(), attach or application language`
  -> `... attach or default language` (:1662 `// change that reaches them.` stays).

Item 2, the approved exception (three pre-existing blocks; HEAD numbering, all lines below shift by +6 afterwards):

(a) Constant, inserted after :180 (block :169-182), grouped with `SIGNAL_LAYOUT_DIRECTION_CHANGED`:
```cpp
static constexpr std::string_view SIGNAL_LAYOUT_DIRECTION_CHANGED     = "layoutDirectionChanged";
static constexpr std::string_view SIGNAL_LANGUAGE_CHANGED             = "languageChanged";
```
Alignment: the block aligns `=` at column 71 (verified for :169-182). `SIGNAL_LANGUAGE_CHANGED` (23 chars) is shorter
than the longest name `SIGNAL_EFFECTIVE_VISIBILITY_CHANGED` (35 chars, :178), so the new line gets 13 spaces before
`=`, and no existing line of the block changes.

(b) DoConnectSignal branch, inserted after :260 (function :203-276), right after the layout-direction branch:
```cpp
  else if(name == SIGNAL_LANGUAGE_CHANGED)
  {
    actor->LanguageChangedSignal().Connect(tracker, functor);
  }
```
`actor` is `Internal::Actor*` (:209); `Internal::Actor::LanguageChangedSignal()` returns
`Dali::Actor::LanguageChangedSignalType&` (actor-impl.h:1957-1961, commit hunk) = `Signal<void(Actor, StringView)>`
(actor.h:893), whose non-template `Connect(ConnectionTrackerInterface*, FunctorDelegate*)` exists
(dali-signal.h:788-791). Without a Core on the thread it connects to the inert signal (actor-impl.cpp:1439-1448), the
same as a direct `LanguageChangedSignal()` call.

(c) Connector, appended after :325 (list :312-325):
```cpp
SignalConnectorType signalConnector16(mType, SIGNAL_LANGUAGE_CHANGED.data(), &DoConnectSignal);
```
The connectors live in the unnamed namespace (:73-415), so no exported symbol is added. TypeInfo keeps signals in
registration order (indexed-map-base.h:53, type-info-impl.cpp:343-362), so "languageChanged" becomes the last Actor
signal and "touchEvent" stays at index 0 (utc-Dali-TypeRegistry.cpp:3139-3141). The other TypeRegistry checks count
relative to the base type (utc-Dali-TypeRegistry.cpp:750, :925) or search by name (:3147-3156). No type in dali-core,
dali-adaptor, dali-toolkit, dali-ui, dali-ui2, dali-ui3, dali-extension, dali-csharp-binder or dali-demo registers
"languageChanged" (`grep '"languageChanged"'`: none); a derived type's own connector would be tried first anyway
(type-info-impl.cpp:259-279).

Grouping reason: precedent 1d86e5f0a put the constant and the branch next to the related visibility entries and
appended `signalConnector15`; actor.h also keeps `LanguageChangedSignalType` right after
`LayoutDirectionChangedSignalType` (:892-893) and `LanguageChangedSignal()` right after
`LayoutDirectionChangedSignal()` (:3170-3172).

### 2.8 `dali/public-api/actors/actor.h` SetLanguage and GetEffectiveLanguage (hunk +2285,58)

SetLanguage, before (actor.h:2285-2315):
```cpp
  /**
   * @brief Sets the explicit language of the actor.
   *
   * The actor and its descendants use this language, except descendants that have their own explicit
   * language and their subtrees. See GetEffectiveLanguage().
   *
   * The language is an installed locale name such as "ko_KR" or "ko_KR.UTF-8". When the encoding is
   * omitted, a user of the value looks for the name with ".UTF-8" first and then for the name as given.
   * No region is inferred ("ko" is not "ko_KR"), and hyphenated tags such as "ar-EG" are not in this format.
   * The actor stores the string as given without checking it. Languages are compared as strings, so
   * "ko_KR" and "ko_KR.UTF-8" are different values; pass the language without the encoding (e.g. "ar_EG")
   * to match the form of the application language.
   *
   * @SINCE_3_0.4
   * @param[in] language The language, or INHERIT_LANGUAGE to follow the parent again
   * @pre The actor has been initialized.
   * @note Setting the language does not change the layout direction, nor the number and date formats.
   *       Set the layout direction with SetLayoutDirection() when needed, and restore LayoutDirection::INHERIT
   *       together with INHERIT_LANGUAGE.
   * @note A root layer has no parent, so LayoutDirection::INHERIT does not restore its direction. After clearing
   *       the language of a root layer, set its direction explicitly: the direction of the application language
   *       is applied to root layers without an explicit language only at startup, when a window is added and
   *       when the application language changes.
   * @note Setting the current application language (e.g. "fr_FR") keeps the effective language but makes it
   *       explicit, so the actor no longer follows later changes of the application language. Use
   *       INHERIT_LANGUAGE to keep following it.
   * @see GetLanguage()
   * @see GetEffectiveLanguage()
   * @see LanguageChangedSignal()
   */
  void SetLanguage(Dali::StringView language);
```
SetLanguage, after:
```cpp
  /**
   * @brief Sets the explicit language of the actor.
   *
   * The actor and its descendants use this language, except descendants that have their own explicit
   * language and their subtrees. See GetEffectiveLanguage().
   *
   * The actor stores the language as given, without checking or interpreting it (e.g. "ko_KR"). Languages are
   * compared as strings, so "ko_KR" and "ko_KR.UTF-8" are different values; use the form of the default language
   * (see GetEffectiveLanguage()) so that the same language compares equal.
   *
   * @SINCE_3_0.4
   * @param[in] language The language, or INHERIT_LANGUAGE to follow the parent again
   * @pre The actor has been initialized.
   * @note Setting the language does not change the layout direction.
   *       Set the layout direction with SetLayoutDirection() when needed, and restore LayoutDirection::INHERIT
   *       together with INHERIT_LANGUAGE.
   * @note Setting the current default language (e.g. "fr_FR") keeps the effective language but makes it
   *       explicit, so the actor no longer follows later changes of the default language. Use
   *       INHERIT_LANGUAGE to keep following it.
   * @see GetLanguage()
   * @see GetEffectiveLanguage()
   * @see LanguageChangedSignal()
   */
  void SetLanguage(Dali::StringView language);
```
Decisions:
- The paragraph is the review's example wording verbatim (item 5), so the reviewer can check it as "done as
  suggested"; it keeps only core facts (stored as given, not checked or interpreted; string comparison; same form).
- Item 9 is applied as a one-line edit at :2301; :2302-2303 keep their wrap. `ReflowComments: IndentOnly` and
  `ColumnLimit: 0` (`.clang-format`:255, :131) mean comments are never rewrapped by the tool, and Doxygen renders the
  same text either way, so the smallest diff wins.
- The root-layer @note (:2304-2307) is deleted (item 5); the adaptor keeps that policy in adaptor-impl.h:248-249 and
  :461 (unchanged).
- New widths: 110 and 113 columns; the hunk's widest existing line is 119.

GetEffectiveLanguage, before (actor.h:2328-2341):
```cpp
  /**
   * @brief Gets the language used by this actor.
   *
   * This is the first explicit language found from this actor up through its ancestors, or the application
   * language if there is none. Root layers and actors that are not on a scene follow the same rule.
   * The application language is the locale name of the application without its encoding (e.g. "ko_KR");
   * it is an empty string until the application has started.
   *
   * @SINCE_3_0.4
   * @return The effective language
   * @pre The actor has been initialized.
   * @see GetLanguage()
   */
  Dali::String GetEffectiveLanguage() const;
```
After:
```cpp
  /**
   * @brief Gets the language used by this actor.
   *
   * This is the first explicit language found from this actor up through its ancestors, or the default
   * language if there is none. Root layers and actors that are not on a scene follow the same rule.
   * The default language (e.g. "ko_KR") is set by the platform; it is an empty string until it is set.
   *
   * @SINCE_3_0.4
   * @return The effective language
   * @pre The actor has been initialized.
   * @see GetLanguage()
   */
  Dali::String GetEffectiveLanguage() const;
```
Decisions: "set by the platform" is the neutral origin wording core public headers already use (gesture.h:154 "the
name reported by the platform", gesture-thresholds.h:53 "set through the platform"); it names neither the adaptor nor
the integration API. The example `(e.g. "ko_KR")` stays because SetLanguage now points here for "the form of the
default language"; it is an example value, not a rule. "empty string until it is set" matches the code: the table
starts with an empty `mDefaultLanguage` (actor-language-table.h:201, default-constructed ConstString) and
`GetEffectiveLanguage` returns it when no explicit language applies (actor-language-table.cpp:76-90).

### 2.9 `dali/public-api/actors/actor.h` LanguageChangedSignal (hunk +3172,41)

Before (actor.h:3182-3192):
```
   * The effective language is compared with the value last notified to the actor, and the signal is emitted
   * with the current effective language if they differ, when SetLanguage() changes the explicit language of the
   * actor or of an ancestor, when the actor or an ancestor is added to a parent (Add(), InsertAbove(),
   * InsertBelow()), and when the application language changes. For an ancestor, the actor is compared only if
   * neither the actor nor any actor between them has an explicit language. It is not emitted when the actor or an
   * ancestor is removed from its parent (Remove(), Unparent(), RemoveAll(), destruction of the parent); the actor
   * is compared at the next of these events that applies to it instead. An actor that has an explicit language on
   * itself or an ancestor keeps its effective language when the application language changes, so it is notified
   * then only if a callback changed the application language before a call in progress notified it. The order in
   * which actors are notified of an application language change is unspecified. The first application language
   * received at startup is not notified.
```
After:
```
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
```
The rest of the block (actor.h:3172-3181, 3193-3211, including the three @note) is unchanged. "The first non-empty
default language is not notified." is the code's behavior: `notify = mDefaultLanguageReceived` is false until the first
non-empty language is stored (actor-language-table.cpp:137-139), and an empty language equal to the initial empty value
returns early (:127-134). No StringView lifetime note is added (user decision).

### 2.10 `automated-tests/src/dali/utc-Dali-ActorLanguage.cpp` (ADDED file)

Renames (required): the 39 calls `application.GetCore().NotifyApplicationLanguageChanged(` -> `application.GetCore().SetDefaultLanguage(`
at :147 169 249 289 303 322 351 420 446 478 505 545 579 615 651 683 721 751 807 862 881 896 913 924 963 977 1019 1045
1087 1121 1173 1231 1255 1297 1356 1449 1464 1468 1474.

The 8 test functions (no collision with any existing name in automated-tests):

| HEAD line | Before | After |
|---|---|---|
| 126 | `UtcDaliActorGetEffectiveLanguageWithoutApplicationLanguageP` | `UtcDaliActorGetEffectiveLanguageWithoutDefaultLanguageP` |
| 142 | `UtcDaliActorGetEffectiveLanguageApplicationLanguageP` | `UtcDaliActorGetEffectiveLanguageDefaultLanguageP` |
| 284 | `UtcDaliActorSetLanguageApplicationLanguageValueP` | `UtcDaliActorSetLanguageDefaultLanguageValueP` |
| 857 | `UtcDaliActorLanguageChangedSignalApplicationLanguageP` | `UtcDaliActorLanguageChangedSignalDefaultLanguageP` |
| 902 | `UtcDaliActorLanguageChangedSignalFirstApplicationLanguageP` | `UtcDaliActorLanguageChangedSignalFirstDefaultLanguageP` |
| 933 | `UtcDaliActorLanguageChangedSignalBeforeApplicationLanguageP` | `UtcDaliActorLanguageChangedSignalBeforeDefaultLanguageP` |
| 996 | `UtcDaliActorLanguageChangedSignalRecountFirstApplicationLanguageP` | `UtcDaliActorLanguageChangedSignalRecountFirstDefaultLanguageP` |
| 1444 | `UtcDaliCoreNotifyApplicationLanguageChangedP` | `UtcDaliCoreSetDefaultLanguageP` |

The test-case header (tct-dali-core.h) is generated at build time and is not tracked (`git ls-files` has no tct-*.h).

Text lines (16), "application language" -> "default language", and "an application language" -> "a default language":
:129, :145, :287, :302, :307, :519, :558, :860, :905, :936, :961, :999, :1012, :1159, :1206 ("// During a default
language change"), and :1447 `tet_infoline("Testing Dali::Integration::Core::SetDefaultLanguage");`.
39 + 8 + 16 = the 63 lines that contain the wording or the names today.

Helper functor, inserted inside the existing anonymous namespace (:45-105), after `LanguageReceiver` (:74-87) and
before the `GetRecordedLanguages` doc comment (:89):
```cpp
/**
 * Functor for a connection by name, which calls a void() functor without the signal arguments.
 */
struct LanguageChangedVoidFunctor
{
  explicit LanguageChangedVoidFunctor(bool& signalCalled)
  : mSignalCalled(signalCalled)
  {
  }

  void operator()()
  {
    mSignalCalled = true;
  }

  bool& mSignalCalled;
};

```
Why a `void()` functor: `BaseHandle::ConnectSignal()` wraps the functor in a `FunctorDelegate`
(base-handle.h:139-143), which only dispatches `(*functor)()` (functor-delegate.h:51, :76), and
`CallbackFunctorDelegate2` "calls a void() member, ignoring any signal parameters" (callback.h:1117-1134). ODR: the
anonymous namespace gives the struct internal linkage, and the name is unique in automated-tests (grep). This matters
because tct-dali-core links utc-Dali-Actor.cpp, which defines similar functors partly with external linkage:
`VisibilityChangedVoidFunctor` (:337-350) is inside its anonymous namespace (:55-497), but `LayoutDirectionFunctor`
(:11630-11648) and `ChildAddedSignalCheck` (:11680-) are outside any namespace. `explicit` follows the file's other
helpers (:58, :76). No -Wshadow risk: the ctor parameter `signalCalled` and the member `mSignalCalled` differ, and the
file has no global named `signalCalled`, `actor` or `application`.

New UTC, inserted after `UtcDaliActorLanguageChangedSignalAfterAttachP` (:1250-1290) and its blank line :1291, before
`UtcDaliActorLanguageDestroyP` (:1292), i.e. at the end of the signal tests that run with a Core:
```cpp
int UtcDaliActorLanguageChangedSignalByNameP(void)
{
  TestApplication application;
  tet_infoline("Testing that Dali::Actor::LanguageChangedSignal can be connected by name");

  application.GetCore().SetDefaultLanguage("ko_KR");

  Actor actor        = Actor::New();
  bool  signalCalled = false;
  DALI_TEST_CHECK(actor.ConnectSignal(&application, "languageChanged", LanguageChangedVoidFunctor(signalCalled)));
  DALI_TEST_EQUALS(actor.LanguageChangedSignal().GetConnectionCount(), 1u, TEST_LOCATION);
  DALI_TEST_CHECK(!signalCalled);

  actor.SetLanguage("ar_EG");
  DALI_TEST_CHECK(signalCalled);
  DALI_TEST_EQUALS(actor.GetEffectiveLanguage(), "ar_EG", TEST_LOCATION);

  // The same language again
  signalCalled = false;
  actor.SetLanguage("ar_EG");
  DALI_TEST_CHECK(!signalCalled);

  // Follow the default language again
  actor.SetLanguage(Actor::INHERIT_LANGUAGE);
  DALI_TEST_CHECK(signalCalled);
  DALI_TEST_EQUALS(actor.GetEffectiveLanguage(), "ko_KR", TEST_LOCATION);

  // A default language change
  signalCalled = false;
  application.GetCore().SetDefaultLanguage("fr_FR");
  DALI_TEST_CHECK(signalCalled);
  DALI_TEST_EQUALS(actor.GetEffectiveLanguage(), "fr_FR", TEST_LOCATION);

  END_TEST;
}

```
Name: the file suffixes every case with P (all 35 today); the precedent was
`UtcDaliActorOnSceneVisibilityChangeSignalByName` (utc-Dali-Actor.cpp:10686). The GetConnectionCount check proves
the by-name connection landed on LanguageChangedSignal and not on another signal (same API use as :1414; it returns
`uint32_t`, dali-signal.h:164, so `1u` matches the single-type DALI_TEST_EQUALS template).

Expected behavior, traced through the code (TestApplication sets no language: :126-140 expects empty effective
languages, and the only "language" in test-application.cpp is the license text at :13):
1. `SetDefaultLanguage("ko_KR")`: first non-empty value, stored silently, `mDefaultLanguageReceived = true`
   (actor-language-table.cpp:131-139).
2. `ConnectSignal` -> `DoConnectSignal` -> the new branch -> the table entry is created with last notified "ko_KR"
   (:94-101) -> returns true; 1 connection; nothing emitted.
3. `SetLanguage("ar_EG")`: explicit language set; `IsTraversalRequired()` is true (an entry and an explicit language,
   :112-115); the actor is collected ("ko_KR" != "ar_EG") and emitted -> functor called; effective "ar_EG".
4. `SetLanguage("ar_EG")` again: returns early (`language == GetLanguage()`, actor-impl.cpp HEAD :2087-2090) -> no call.
5. `SetLanguage(INHERIT_LANGUAGE)`: explicit cleared; traversal still required (`mDifferentLastNotifiedCount` is 1)
   -> effective "ko_KR" != last "ar_EG" -> called.
6. `SetDefaultLanguage("fr_FR")`: `notify` is true; the actor follows the default -> collected (handle held, so
   `ReferenceCount() > 0`, :154) and emitted -> called; effective "fr_FR".

The UTC is not built or run (user decision); its constructs mirror code that compiles today in the same executable
(ConnectSignal with a temporary void functor: utc-Dali-Actor.cpp:10693; GetConnectionCount: this file :1414;
`GetCore()` calls: this file :147). clang-format reports no change for the new code (dry run).

### 2.11 `automated-tests/src/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp` (ADDED file)
- 5 calls `NotifyApplicationLanguageChanged(` -> `SetDefaultLanguage(` at :80, :125, :165, :181, :215.
- :217 `table->GetApplicationLanguage()` -> `table->GetDefaultLanguage()`.
- 10 text lines "application language" -> "default language": :78, :96, :101, :135, :146, :160, :162, :189, :206, :214.
- No test function of this file contains "ApplicationLanguage" (5 functions, :38/:75/:120/:158/:230); the file has no
  helper, so nothing else changes.

### 2.12 dali-adaptor `dali/internal/adaptor/common/adaptor-impl.cpp` (hunks +352,4 and +1593,4)
- :353 `// Pass the first application language to Core; it is stored without notifying actors.`
  -> `// Set the first application language as the default language of Core; it is stored without notifying actors.` (111 cols)
- :354 and :1596 `mCore->NotifyApplicationLanguageChanged(Dali::Integration::ToDaliStringView(Locale::GetLocaleName()));`
  -> `mCore->SetDefaultLanguage(Dali::Integration::ToDaliStringView(Locale::GetLocaleName()));`
- :1594-1595 (the comment about LocaleChangedSignal ordering) stays; it does not name the API.

### 2.13 dali-adaptor `dali/internal/adaptor/common/adaptor-impl.h` (hunk +328)
- :328 `   * Notifies Core of the application language.` -> `   * Sets the application language as the default language of Core.`

bridge-accessible.cpp is not touched: the a11y locale keeps using `actor.GetEffectiveLanguage()` with the
`Locale::GetLocaleName()` fallback (commit hunk +61,10).

## 3. "application" left in the hunks after the change

Checked on the dry-run result with `grep -n -i 'applic'` over the 8 core non-test files:
- Language sense: none. In the two UTC files: none either; "application" remains only in `TestApplication application`
  and `application.GetCore()` / `&application` (the test object).
- Other senses inside the commit hunks: only actor.h:3206-3207 (HEAD numbering) in LanguageChangedSignal's third
  @note, "e.g. in a destructor that runs at program exit after the application has been destroyed". It refers to the
  adaptor's Application object, not to a language; not planned (section 9, F2).
- Everything else that matches is outside the hunks and generic ("Dali applications", "application-defined",
  `&application` code examples, "Not intended for application developers", core.h:230, actor-impl.cpp:1782/1851/1925,
  core-impl.cpp:352 `OnApplicationSceneCreated`) or the license text ("applicable law").
- dali-adaptor keeps "application language" at adaptor-impl.cpp:353 and adaptor-impl.h:328 on purpose (item 6), and
  in the pre-existing application-controller.h:171/:173 (not in the commit).

## 4. Implementation procedure

Order matters: block rewrites first, then word replacements, then additions. Line numbers are HEAD numbers; match by
text. The reference script below implements exactly sections 2.1-2.13; it asserts one match per block edit, writes
nothing unless every edit matched, and touches only the 12 files. The Implementer may run it or apply the same edits
by hand; either way the result must equal the dry run (verified identical:
`/tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad/arch-scripts/apply_reviewer_items.py`).

```
python3 -I apply_reviewer_items.py /home/jae/dali/dali-core /home/jae/dali/dali-adaptor
```

```python
#!/usr/bin/env python3
"""Applies the reviewer-items plan (/home/jae/ai/locale-impl/reviewer-items-plan.md).

usage: python3 -I apply_reviewer_items.py <dali-core root> <dali-adaptor root>

Every block edit asserts exactly one match, so the script stops before writing a file
whose text differs from the HEAD the plan was made for. It touches only the 12 files listed below.
"""
import sys
from pathlib import Path

core = Path(sys.argv[1])
adaptor = Path(sys.argv[2])
texts = {}


def load(path):
    if path not in texts:
        texts[path] = path.read_text()
    return texts[path]


def replace_once(path, old, new):
    text = load(path)
    count = text.count(old)
    if count != 1:
        raise SystemExit(f"{path}: expected 1 match, found {count}:\n{old}")
    texts[path] = text.replace(old, new)


def replace_all(path, old, new):
    texts[path] = load(path).replace(old, new)


# 1. Block rewrites (before the word replacements, which would otherwise alter their text)
actor_h = core / "dali/public-api/actors/actor.h"
replace_once(actor_h,
"""   * The language is an installed locale name such as "ko_KR" or "ko_KR.UTF-8". When the encoding is
   * omitted, a user of the value looks for the name with ".UTF-8" first and then for the name as given.
   * No region is inferred ("ko" is not "ko_KR"), and hyphenated tags such as "ar-EG" are not in this format.
   * The actor stores the string as given without checking it. Languages are compared as strings, so
   * "ko_KR" and "ko_KR.UTF-8" are different values; pass the language without the encoding (e.g. "ar_EG")
   * to match the form of the application language.
""",
"""   * The actor stores the language as given, without checking or interpreting it (e.g. "ko_KR"). Languages are
   * compared as strings, so "ko_KR" and "ko_KR.UTF-8" are different values; use the form of the default language
   * (see GetEffectiveLanguage()) so that the same language compares equal.
""")
replace_once(actor_h,
"""   * @note Setting the language does not change the layout direction, nor the number and date formats.
""",
"""   * @note Setting the language does not change the layout direction.
""")
replace_once(actor_h,
"""   * @note A root layer has no parent, so LayoutDirection::INHERIT does not restore its direction. After clearing
   *       the language of a root layer, set its direction explicitly: the direction of the application language
   *       is applied to root layers without an explicit language only at startup, when a window is added and
   *       when the application language changes.
""",
"")
replace_once(actor_h,
"""   * This is the first explicit language found from this actor up through its ancestors, or the application
   * language if there is none. Root layers and actors that are not on a scene follow the same rule.
   * The application language is the locale name of the application without its encoding (e.g. "ko_KR");
   * it is an empty string until the application has started.
""",
"""   * This is the first explicit language found from this actor up through its ancestors, or the default
   * language if there is none. Root layers and actors that are not on a scene follow the same rule.
   * The default language (e.g. "ko_KR") is set by the platform; it is an empty string until it is set.
""")
replace_once(actor_h,
"""   * which actors are notified of an application language change is unspecified. The first application language
   * received at startup is not notified.
""",
"""   * which actors are notified of a default language change is unspecified. The first non-empty default language
   * is not notified.
""")

core_h = core / "dali/integration-api/core.h"
replace_once(core_h,
"""   * @brief Notifies Core of the application language.
""",
"""   * @brief Sets the default language of the actors.
""")

# 2. Alignment blocks whose final text is fixed by clang-format (written out, not reformatted)
table_h = core / "dali/internal/event/actors/actor-language-table.h"
replace_once(table_h,
"""  std::unordered_map<const Actor*, ConstString> mExplicitLanguages;                  ///< Explicit language of each actor, never empty
  std::unordered_map<Actor*, SignalEntry>       mSignalEntries;                      ///< Signal and language last notified of each actor
  ConstString                                   mApplicationLanguage;                ///< The application language
  uint32_t                                      mDifferentLastNotifiedCount{0u};     ///< Signals whose language last notified differs from mApplicationLanguage
  bool                                          mApplicationLanguageReceived{false}; ///< Whether a non-empty application language has been received
""",
"""  std::unordered_map<const Actor*, ConstString> mExplicitLanguages;              ///< Explicit language of each actor, never empty
  std::unordered_map<Actor*, SignalEntry>       mSignalEntries;                  ///< Signal and language last notified of each actor
  ConstString                                   mDefaultLanguage;                ///< The default language
  uint32_t                                      mDifferentLastNotifiedCount{0u}; ///< Signals whose language last notified differs from mDefaultLanguage
  bool                                          mDefaultLanguageReceived{false}; ///< Whether a non-empty default language has been received
""")
table_cpp = core / "dali/internal/event/actors/actor-language-table.cpp"
replace_once(table_cpp,
"""  const bool notify            = mApplicationLanguageReceived;
  mApplicationLanguage         = language;
  mApplicationLanguageReceived = true;
""",
"""  const bool notify        = mDefaultLanguageReceived;
  mDefaultLanguage         = language;
  mDefaultLanguageReceived = true;
""")

# 3. Identifier renames and the wording replacement
core_files = [
    "dali/integration-api/core.h",
    "dali/integration-api/core.cpp",
    "dali/internal/common/core-impl.h",
    "dali/internal/common/core-impl.cpp",
    "dali/internal/event/actors/actor-impl.cpp",
    "dali/internal/event/actors/actor-language-table.h",
    "dali/internal/event/actors/actor-language-table.cpp",
    "dali/public-api/actors/actor.h",
    "automated-tests/src/dali/utc-Dali-ActorLanguage.cpp",
    "automated-tests/src/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp",
]
for rel in core_files:
    path = core / rel
    replace_all(path, "NotifyApplicationLanguageChanged", "SetDefaultLanguage")  # incl. UtcDaliCore...P
    replace_all(path, "GetApplicationLanguage", "GetDefaultLanguage")
    replace_all(path, "mApplicationLanguage", "mDefaultLanguage")  # also mApplicationLanguageReceived
    replace_all(path, "GetLanguageChangedSignal", "LanguageChangedSignal")
    replace_all(path, "ApplicationLanguage", "DefaultLanguage")  # the 7 remaining UTC names
    replace_all(path, "an application language", "a default language")
    replace_all(path, "application language", "default language")

# 4. languageChanged by name (the approved exception: three pre-existing blocks of actor-impl.cpp)
actor_impl = core / "dali/internal/event/actors/actor-impl.cpp"
replace_once(actor_impl,
"""static constexpr std::string_view SIGNAL_LAYOUT_DIRECTION_CHANGED     = "layoutDirectionChanged";
""",
"""static constexpr std::string_view SIGNAL_LAYOUT_DIRECTION_CHANGED     = "layoutDirectionChanged";
static constexpr std::string_view SIGNAL_LANGUAGE_CHANGED             = "languageChanged";
""")
replace_once(actor_impl,
"""  else if(name == SIGNAL_LAYOUT_DIRECTION_CHANGED)
  {
    actor->LayoutDirectionChangedSignal().Connect(tracker, functor);
  }
""",
"""  else if(name == SIGNAL_LAYOUT_DIRECTION_CHANGED)
  {
    actor->LayoutDirectionChangedSignal().Connect(tracker, functor);
  }
  else if(name == SIGNAL_LANGUAGE_CHANGED)
  {
    actor->LanguageChangedSignal().Connect(tracker, functor);
  }
""")
replace_once(actor_impl,
"""SignalConnectorType signalConnector15(mType, SIGNAL_ON_SCENE_VISIBILITY_CHANGED.data(), &DoConnectSignal);
""",
"""SignalConnectorType signalConnector15(mType, SIGNAL_ON_SCENE_VISIBILITY_CHANGED.data(), &DoConnectSignal);
SignalConnectorType signalConnector16(mType, SIGNAL_LANGUAGE_CHANGED.data(), &DoConnectSignal);
""")

# 5. Helper functor and by-name UTC
utc = core / "automated-tests/src/dali/utc-Dali-ActorLanguage.cpp"
replace_once(utc,
"""  std::vector<LanguageRecord>& mRecords;
};

/**
 * Gets the languages recorded for an actor, in emission order.
 */
""",
"""  std::vector<LanguageRecord>& mRecords;
};

/**
 * Functor for a connection by name, which calls a void() functor without the signal arguments.
 */
struct LanguageChangedVoidFunctor
{
  explicit LanguageChangedVoidFunctor(bool& signalCalled)
  : mSignalCalled(signalCalled)
  {
  }

  void operator()()
  {
    mSignalCalled = true;
  }

  bool& mSignalCalled;
};

/**
 * Gets the languages recorded for an actor, in emission order.
 */
""")
replace_once(utc,
"""  DALI_TEST_EQUALS(languageInCallback, "ar_EG", TEST_LOCATION);

  END_TEST;
}

int UtcDaliActorLanguageDestroyP(void)
""",
"""  DALI_TEST_EQUALS(languageInCallback, "ar_EG", TEST_LOCATION);

  END_TEST;
}

int UtcDaliActorLanguageChangedSignalByNameP(void)
{
  TestApplication application;
  tet_infoline("Testing that Dali::Actor::LanguageChangedSignal can be connected by name");

  application.GetCore().SetDefaultLanguage("ko_KR");

  Actor actor        = Actor::New();
  bool  signalCalled = false;
  DALI_TEST_CHECK(actor.ConnectSignal(&application, "languageChanged", LanguageChangedVoidFunctor(signalCalled)));
  DALI_TEST_EQUALS(actor.LanguageChangedSignal().GetConnectionCount(), 1u, TEST_LOCATION);
  DALI_TEST_CHECK(!signalCalled);

  actor.SetLanguage("ar_EG");
  DALI_TEST_CHECK(signalCalled);
  DALI_TEST_EQUALS(actor.GetEffectiveLanguage(), "ar_EG", TEST_LOCATION);

  // The same language again
  signalCalled = false;
  actor.SetLanguage("ar_EG");
  DALI_TEST_CHECK(!signalCalled);

  // Follow the default language again
  actor.SetLanguage(Actor::INHERIT_LANGUAGE);
  DALI_TEST_CHECK(signalCalled);
  DALI_TEST_EQUALS(actor.GetEffectiveLanguage(), "ko_KR", TEST_LOCATION);

  // A default language change
  signalCalled = false;
  application.GetCore().SetDefaultLanguage("fr_FR");
  DALI_TEST_CHECK(signalCalled);
  DALI_TEST_EQUALS(actor.GetEffectiveLanguage(), "fr_FR", TEST_LOCATION);

  END_TEST;
}

int UtcDaliActorLanguageDestroyP(void)
""")

# 6. Adaptor callers and wording
adaptor_cpp = adaptor / "dali/internal/adaptor/common/adaptor-impl.cpp"
replace_once(adaptor_cpp,
"""  // Pass the first application language to Core; it is stored without notifying actors.
  mCore->NotifyApplicationLanguageChanged(Dali::Integration::ToDaliStringView(Locale::GetLocaleName()));
""",
"""  // Set the first application language as the default language of Core; it is stored without notifying actors.
  mCore->SetDefaultLanguage(Dali::Integration::ToDaliStringView(Locale::GetLocaleName()));
""")
replace_once(adaptor_cpp,
"""  // the LanguageChangedSignal callbacks of actors is the final text.
  mCore->NotifyApplicationLanguageChanged(Dali::Integration::ToDaliStringView(Locale::GetLocaleName()));
""",
"""  // the LanguageChangedSignal callbacks of actors is the final text.
  mCore->SetDefaultLanguage(Dali::Integration::ToDaliStringView(Locale::GetLocaleName()));
""")
adaptor_h = adaptor / "dali/internal/adaptor/common/adaptor-impl.h"
replace_once(adaptor_h,
"""   * Notifies Core of the application language.
""",
"""   * Sets the application language as the default language of Core.
""")

# Write only after every edit matched
for path, text in texts.items():
    path.write_text(text)
print(f"updated {len(texts)} files")
```

Do not commit or amend: the amend (code + messages of section 6) happens only after the user approves the proposal.
Do not run whole-file `clang-format -i` on pre-existing files (core.h, actor.h, actor-impl.cpp, ...).

## 5. Verification recipe (no UTC build or run)

Scratch for objects: `/tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad/reviewer-items-objs`.
Run the shell snippets with `bash` (the login shell is zsh, which does not word-split `$VAR`).

### 5.1 grep gates
```bash
cd /home/jae/dali/dali-core
# Expect no output:
git grep -n -i -E 'NotifyApplicationLanguageChanged|GetApplicationLanguage|mApplicationLanguage|GetLanguageChangedSignal|ApplicationLanguage|application language' -- dali automated-tests
grep -n 'application$' dali/public-api/actors/actor.h dali/integration-api/core.h dali/internal/event/actors/actor-language-table.h   # wrapped wording; expect none
# Expect counts > 0:
git grep -c 'SetDefaultLanguage' -- dali automated-tests          # core.h, core.cpp, core-impl.*, table.*, 2 UTC files
git grep -n 'SIGNAL_LANGUAGE_CHANGED\|signalConnector16' -- dali    # 3 lines in actor-impl.cpp (after-edit :181, :262, :331)
grep -c '^int Utc' automated-tests/src/dali/utc-Dali-ActorLanguage.cpp   # 36
cd /home/jae/dali/dali-adaptor
git grep -n 'NotifyApplicationLanguageChanged' -- .                # expect none
git grep -n 'SetDefaultLanguage' -- .                              # adaptor-impl.cpp:354 and :1596
git -C /home/jae/dali/dali-core status --short                     # the edited files plus ' M build/scripts/dali_env' (untouched)
```

### 5.2 Core library TUs
```bash
#!/bin/bash
# compile_core.sh <core-src-root> <obj-dir>
set -u
SRC="$1"; OBJ="$2"; mkdir -p "$OBJ"
FLAGS=/home/jae/dali/lang-build/core/CMakeFiles/dali3-core.dir/flags.make
get() { sed -n "s/^$1 = //p" "$FLAGS" | sed "s#/home/jae/dali/dali-core-language#$SRC#g"; }
CXX_DEFINES=$(get CXX_DEFINES); CXX_INCLUDES=$(get CXX_INCLUDES); CXX_FLAGS=$(get CXX_FLAGS)
rc=0
for tu in dali/internal/event/actors/actor-language-table.cpp dali/internal/event/actors/actor-impl.cpp dali/internal/event/actors/actor-parent-impl.cpp dali/internal/common/core-impl.cpp dali/public-api/actors/actor.cpp dali/integration-api/core.cpp dali/internal/event/common/thread-local-storage.cpp; do
  o="$OBJ/$(echo "$tu" | tr / _).o"
  if eval "/usr/bin/c++ $CXX_DEFINES $CXX_INCLUDES $CXX_FLAGS -c $SRC/$tu -o $o"; then echo "OK   $tu"; else echo "FAIL $tu"; rc=1; fi
done
exit $rc
```
Run: `bash compile_core.sh /home/jae/dali/dali-core <scratch>/reviewer-items-objs/core` (about 30 s). The TU list is
every file that includes actor-language-table.h (`grep -rln`: core-impl.cpp, actor-impl.cpp, actor-parent-impl.cpp,
actor-language-table.cpp, actor.cpp), plus integration-api/core.cpp and thread-local-storage.cpp (includes
core-impl.h). Flags (flags.make): `-Werror=shadow -Wnon-virtual-dtor -Woverloaded-virtual -Wold-style-cast -Werror
-Wall -Wextra ...`; `-I<src>` precedes the installed `-I/home/jae/dali/lang-env/opt/include/dali3`.
Then: `nm -C <obj>/dali_integration-api_core.cpp.o | grep SetDefaultLanguage` (T + U lines) and
`nm -C <obj>/*.o | grep -c 'NotifyApplication\|GetLanguageChangedSignal\|GetApplicationLanguage'` = 0.

### 5.3 Adaptor TU
```bash
#!/bin/bash
# compile_adaptor.sh <adaptor-src-root> <core-src-root> <src-file> <obj> [extra -I dirs placed first]
set -u
ASRC="$1"; CSRC="$2"; TU="$3"; OBJ="$4"; shift 4; FIRST="$*"
FLAGS=/home/jae/dali/lang-build/adaptor/CMakeFiles/dali3-adaptor.dir/flags.make
get() { sed -n "s/^$1 = //p" "$FLAGS" | sed "s#/home/jae/dali/dali-adaptor-language#$ASRC#g"; }
CXX_DEFINES=$(get CXX_DEFINES); CXX_INCLUDES=$(get CXX_INCLUDES); CXX_FLAGS=$(get CXX_FLAGS)
# Put the core source tree before the first installed dali3 include dir (installed headers still have the old name).
CXX_INCLUDES=$(echo "$CXX_INCLUDES" | sed "0,\#-I/home/jae/dali/lang-env/opt/include/dali3#s##-I$CSRC -I/home/jae/dali/lang-env/opt/include/dali3#")
mkdir -p "$(dirname "$OBJ")"
eval "/usr/bin/c++ $CXX_DEFINES $FIRST $CXX_INCLUDES $CXX_FLAGS -include cstdint -c $TU -o $OBJ" && echo "OK   $TU"
```
Run: `bash compile_adaptor.sh /home/jae/dali/dali-adaptor /home/jae/dali/dali-core /home/jae/dali/dali-adaptor/dali/internal/adaptor/common/adaptor-impl.cpp <scratch>/reviewer-items-objs/adaptor/adaptor-impl.o`
(about 12 s). `-include cstdint` stands in for the missing `<cstdint>` of configuration-manager.h on this toolchain;
never edit the adaptor for it. Check `nm -C .../adaptor-impl.o | grep SetDefaultLanguage` shows
`U Dali::Integration::Core::SetDefaultLanguage(Dali::StringView)` and no `NotifyApplication`.

### 5.4 clang-format (read-only)
```bash
cd /home/jae/dali/dali-core && git clang-format --diff HEAD~1 -- dali/integration-api/core.h dali/integration-api/core.cpp dali/internal/common/core-impl.h dali/internal/common/core-impl.cpp dali/internal/event/actors/actor-impl.cpp dali/internal/event/actors/actor-language-table.h dali/internal/event/actors/actor-language-table.cpp dali/public-api/actors/actor.h automated-tests/src/dali/utc-Dali-ActorLanguage.cpp automated-tests/src/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp
cd /home/jae/dali/dali-adaptor && git clang-format --diff HEAD~1 -- dali/internal/adaptor/common/adaptor-impl.cpp dali/internal/adaptor/common/adaptor-impl.h
```
Expect "clang-format did not modify any files" for both. `HEAD~1` (the commit's parent) checks every line the amended
commit will contain, including the whole ADDED files; `--diff HEAD` would miss the realignment of
actor-language-table.h:199-200 (section 2.5).

### 5.5 Scope check
```python
#!/usr/bin/env python3
"""Reports working-tree changes that fall outside the lines added by the HEAD commit.

usage: scope_check.py <commit-repo> [<work-repo>]
A changed HEAD line is in scope when the HEAD commit added it (or added the whole file).
A pure insertion after HEAD line N is in scope when line N or N+1 was added by the commit.
"""
import re
import subprocess
import sys

commit_repo = sys.argv[1]
work_repo = sys.argv[2] if len(sys.argv) > 2 else commit_repo


def git(repo, *args):
    return subprocess.run(["git", "-C", repo, *args], check=True, capture_output=True, text=True).stdout


hunk_re = re.compile(r"^@@ -(\d+)(?:,(\d+))? \+(\d+)(?:,(\d+))? @@")
added = {}
current = None
for line in git(commit_repo, "show", "-U0", "--format=", "HEAD").splitlines():
    if line.startswith("--- "):
        new_file = line == "--- /dev/null"
    elif line.startswith("+++ b/"):
        current = line[6:]
        added[current] = None if new_file else set()
    elif line.startswith("@@") and current is not None and added[current] is not None:
        m = hunk_re.match(line)
        start, count = int(m.group(3)), int(m.group(4) if m.group(4) is not None else 1)
        added[current].update(range(start, start + count))

out_of_scope = []
current = None
for line in git(work_repo, "diff", "-U0", "HEAD").splitlines():
    if line.startswith("+++ b/"):
        current = line[6:]
    elif line.startswith("@@") and current is not None:
        m = hunk_re.match(line)
        old_start, old_count = int(m.group(1)), int(m.group(2) if m.group(2) is not None else 1)
        allowed = added.get(current, set())
        if allowed is None:
            continue  # file added by the commit
        if old_count == 0:
            ok = old_start in allowed or (old_start + 1) in allowed
            where = f"insertion after HEAD line {old_start}"
        else:
            lines = range(old_start, old_start + old_count)
            ok = all(n in allowed for n in lines)
            where = f"HEAD lines {old_start}-{old_start + old_count - 1}"
        if not ok:
            out_of_scope.append(f"{current}: {where}  [{line.split('@@')[1].strip()}]")

if out_of_scope:
    print("Changes outside the HEAD commit's added lines:")
    for item in out_of_scope:
        print("  " + item)
else:
    print("All changes are inside the HEAD commit's added lines.")
```
Run `python3 -I scope_check.py /home/jae/dali/dali-core` and `... /home/jae/dali/dali-adaptor`. Expected (dry run):
core lists exactly `actor-impl.cpp: insertion after HEAD line 180 / 260 / 325` (the approved exception); adaptor
prints "All changes are inside the HEAD commit's added lines." (`git diff HEAD` ignores the untracked state; the user's
dali_env shows up only if edited, which would be a failure.)

## 6. Commit messages (drafts; applied at amend time after user approval)

Trailers copied from `git log -1 --format=%B` and compared with `diff`: identical. 8 lines each, widest 80 columns.

dali-core:
```
Add language to Actor

SetLanguage() sets a language that the subtree inherits; GetEffectiveLanguage()
falls back to the default language of Integration::Core; LanguageChangedSignal()
reports changes on set, attach and default language change.

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
Change-Id: I7461ab8eaaf86ef104c6958136fa2486e08f79b4
```
dali-adaptor:
```
Support actor language in the adaptor

Set the default language of Core at start and at the end of UpdateLocale.
Root layers with an explicit language keep the direction set by the application.
dali.a11y.locale follows the effective language of the object's actor.

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
Change-Id: I3a19c4f241e9eaf4a571dc47c6330a32d98e0e0e
```
Only the "application language" sentences change; lines 4-5 of the adaptor message stay as they are ("application" is
fine in adaptor text, item 6). The by-name registration is not mentioned: every other Actor signal has one, and the 8
line limit leaves no room without dropping a fact.

## 7. Alternatives considered and invariant check

### 7.1 Invariants
| # | Invariant / prior decision | Plan satisfies? |
|---|---|---|
| I1 | Scope rule: changes only inside the commits' added lines or added files; single exception = item 2's three actor-impl.cpp blocks | Yes. Section 1 maps every change to a hunk; the scope checker reports only the three approved insertions (dry run). |
| I2 | No StringView lifetime @note | Yes. No @note is added anywhere. |
| I3 | Core docs do not describe adaptor or consumer behavior | Yes. Removed: installed-locale/".UTF-8 first" rule, region/hyphen rule, "match the form of the application language", root-layer direction @note, "number and date formats", "locale name of the application without its encoding", "until the application has started", "received at startup". Added text states core facts only; "set by the platform" names no component (gesture.h:154 precedent). |
| I4 | The a11y locale stays GetEffectiveLanguage-based | Yes. bridge-accessible.cpp untouched. |
| I5 | In core, language never sets the layout direction | Yes. No logic change; SetLanguage still documents that it does not change the direction; UtcDaliActorSetLanguageKeepsLayoutDirectionP unchanged. |
| I6 | No new virtual functions; no ABI change beyond what the commits add | Yes. Renamed symbols are all introduced by these unpushed commits (Integration::Core::NotifyApplicationLanguageChanged was added by 64af7bb04; the others are Internal). No virtual added. signalConnector16 has internal linkage (actor-impl.cpp:73-415). |
| I7 | No friend classes | Yes. None added. |
| I8 | -Werror=shadow clean | Yes for the library and adaptor TUs (compiled with the flag in the dry run). The UTC is not compiled (user decision); its new names do not shadow anything (section 2.10). |
| I9 | Approved items 1-10 exactly; no other improvements | Yes. Wording edits are the requested replacements; nothing else is reworded (e.g. core.h "received" stays). Extra findings go to section 9. |
| I10 | dali_env untouched; no commit/amend before approval | Yes (sections 4, 5.1). |
| I11 | Design doc, Confluence copies, PR texts unchanged | Yes. Not in the file list. |

### 7.2 Decisions
| Decision | Chosen | Alternative(s) | Why the alternative lost (invariants) |
|---|---|---|---|
| Constant/branch position | After `SIGNAL_LAYOUT_DIRECTION_CHANGED` and its branch | Append after `SIGNAL_CHILD_REMOVED` | Both satisfy I1; the precedent groups by topic and actor.h already pairs language with layout direction. |
| Connector | Append `signalConnector16` | Insert in the middle and renumber | Renumbering edits lines outside the approved insertion and moves signal indices (TypeInfo keeps registration order). |
| Helper | Named `LanguageChangedVoidFunctor` in the file's anonymous namespace | Lambda (as utc-Dali-CustomActor.cpp:2047); reuse `VoidFunctorVoid` from signal-helper.h | Lambda is valid but the request asks for a helper like the precedent; signal-helper.h adds an include and a generic name that also exists in utc-Dali-SignalTemplatesFunctors.cpp:78. |
| UTC position | After AfterAttachP (:1290) | End of file | End of file sits after the Core-destroyed and Integration tests; the signal group is the natural home. |
| UTC name | `UtcDaliActorLanguageChangedSignalByNameP` | `...ByName` (precedent spelling) | The file's convention is a P/N suffix on every case. |
| SetLanguage paragraph | Review wording verbatim | Move `(e.g. "ko_KR")` next to "the language" | Same facts; verbatim makes the review reply checkable. |
| Item 9 | Edit :2301 only | Rewrap :2301-2303 | Rewrap is cosmetic and widens the diff. |
| GetEffectiveLanguage example | Keep `(e.g. "ko_KR")` | Drop it | SetLanguage now refers here for the form; an example asserts no behavior (I3 holds). |
| core.h @brief | "Sets the default language of the actors." | "Sets the default language." | Both fine; the longer one says what the default applies to. |
| Format gate | `git clang-format --diff HEAD~1` | `--diff HEAD` | `HEAD` accepts a wrong comment column in the ADDED table header (tested). |

## 8. Risks
- R1 Stale environment: `/home/jae/dali/lang-env` still has the old core headers and library. A full adaptor build or
  any app run against lang-env needs core reinstalled first. The recipe avoids this by putting the core source tree
  first; the negative control shows the order matters.
- R2 UTC not compiled (user decision). Mitigated: the new code reuses constructs that already compile in tct-dali-core
  (section 2.10), clang-format accepts it, and the behavior trace is in section 2.10. A compile error would surface at
  the next UTC build.
- R3 The by-name callback receives no arguments (FunctorDelegate is void()); this is how every by-name connection in
  DALi works (callback.h:1123) and the UTC only checks that the functor was called.
- R4 Line numbers drift during editing (actor-impl.cpp +6 after the three insertions, actor.h -8 after its edits):
  match by text, as the script does.
- R5 Gerrit: both commits keep their Change-Ids; they must still be submitted together because the adaptor calls the
  renamed integration API.

## 9. Found, not planned (for the user)
- F1 (needs a user decision; outside the scope rule): actor.h class doc has a by-name Signals table
  (actor.h:258-273), and the precedent 1d86e5f0a added its row there (`onSceneVisibilityChanged`, actor.h:270). The
  approved scope exception covers only actor-impl.cpp, so this plan does not add a row. If approved, insert after
  actor.h:271 (same 79-column layout as :271):
  ` * | languageChanged            | @ref LanguageChangedSignal()                |`
- F2: actor.h:3206-3207 (LanguageChangedSignal third @note) says "after the application has been destroyed": the
  Application object belongs to the adaptor, which is the reason given for item 1. Not the language sense, so not
  planned. A core-only alternative would be "after DALi has shut down".
- F3 (FYI, out of scope by decision): `/home/jae/ai/pr-actor-language-core.md`, `/home/jae/ai/pr-actor-language-adaptor.md`
  and `/home/jae/ai/locale-subtree-design.md` (6 hits) still use `NotifyApplicationLanguageChanged` / "application
  language".

## 10. Plan amendment: F1 and F2 approved by the user (2026-12-10)

The user approved both items of section 9 after the plan was written. They are part of the plan from now on.

### 10.1 F1 (second approved scope exception): Signals table row in the actor.h class doc
Insert one line after HEAD actor.h:271 (` * | layoutDirectionChanged     | @ref LayoutDirectionChangedSignal()         |`),
inside the pre-existing table actor.h:258-273, grouped with layout direction like the constant and the branch:
```
 * | languageChanged            | @ref LanguageChangedSignal()                |
```
Same column layout as the other rows (first cell 27 characters wide, second cell 44). Precedent: 1d86e5f0a added the
`onSceneVisibilityChanged` row to this table in the commit that registered that name.

### 10.2 F2: LanguageChangedSignal third @note wording (inside commit hunk +3172,41)
HEAD actor.h:3206-3207, before:
```
   * @note When DALi is not running on the calling thread, e.g. in a destructor that runs at program exit after the
   *       application has been destroyed, this returns a signal that is never emitted. Connecting to it and
```
After:
```
   * @note When DALi is not running on the calling thread, e.g. in a destructor that runs at program exit after
   *       DALi has shut down, this returns a signal that is never emitted. Connecting to it and
```
Lines 3208-3209 stay unchanged.

### 10.3 Updated expectations
- Scope check (section 5.5), dali-core: exactly four out-of-hunk insertions, all approved: actor.h after HEAD line
  271 (F1) and actor-impl.cpp after HEAD lines 180, 260 and 325 (item 2). dali-adaptor: all inside.
- `grep -n 'application has been destroyed' dali/public-api/actors/actor.h`: no output.
- `git clang-format --diff HEAD~1 -- dali/public-api/actors/actor.h`: no change.
- Invariant I1 now reads: single-commit scope with two approved exceptions (item 2 in actor-impl.cpp, F1 in actor.h).
