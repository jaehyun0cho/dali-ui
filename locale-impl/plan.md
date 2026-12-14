# Implementation plan: Actor language (dali-core, dali-adaptor)

Source of truth: `/home/jae/ai/locale-subtree-design.md` (cited as "design §N"). Background: `/home/jae/ai/locale-subtree-review.md` §12.30-12.45.

Repositories (cited with a prefix):
- `[C]` = `/home/jae/dali/dali-core-language` (branch `AddActorLanguage`, HEAD `9492eaff5`, verified with `git log`)
- `[A]` = `/home/jae/dali/dali-adaptor-language` (branch `AddActorLanguage`, HEAD `773bef06b`, contains `fc1bbfc52` "Add LocaleContext APIs", verified with `git log`)
- dali-ui: no changes (design §4 table). Checked that no dali-ui header or source uses the new names `SetLanguage`, `GetLanguage`, `GetEffectiveLanguage`, `LanguageChangedSignal`, `INHERIT_LANGUAGE` (grep over `dali-ui-foundation`, `dali-ui-components`: no hits), so no name hiding is introduced in `Ui::View`.

Hard constraints for the Implementer and Reviewer:
- Do not build, do not run tests (user decision for this task). Verification is static (re-read every changed function, `git diff`, grep). Formatting with `git clang-format` (changed lines only) is allowed because it does not compile; `[C]/.clang-format` and `[A]/.clang-format` exist and `git-clang-format` (clang-format 21.1.8) is installed. For brand-new files run `clang-format -i <file>` (whole file is new). Review the resulting diff for unrelated reflows.
- dali-core builds with `-Werror=shadow` (`[C] build/tizen/CMakeLists.txt:25`) and `-Werror` (`:193`): no local/parameter name may shadow another local, parameter or a member of the enclosing class; avoid nested lambdas reusing parameter names in tests.
- No commits until the user approves.
- No mention of other UI frameworks anywhere.
- No new `friend` declarations (none are needed: `ActorParentImpl` is already a friend of `Internal::Actor` at `[C] dali/internal/event/actors/actor-impl.h:2655`; `ThreadLocalStorage` is already a friend of `Internal::Core` at `[C] dali/internal/common/core-impl.h:435`).

---

## 1. dali-core changes, file by file

### 1.1 `@SINCE` tag

Use `@SINCE_3_0.4` on every new public member.
- Current version is 3.0.3 (`[C] dali/public-api/dali-core-version.cpp:28-30`, `[C] packaging/dali.spec:45`).
- The bump commit "DALi Version 3.0.3" is `74e9c9a24`, an ancestor of HEAD (`git log`: HEAD 9492eaff5 is 4 commits after it).
- Convention check: `@SINCE_3_0.1` was first added by `a8812ab1c`, `f101a13f2`, `4a6cb6ee6`, which are ancestors of the "DALi Version 3.0.1" bump `859539481` but not of the 3.0.0 bump `dad16c763`; `@SINCE_3_0.3` was added by `29c70719c`, `2bd5636a1`, ancestors of the 3.0.3 bump `74e9c9a24` but not of the 3.0.2 bump `75685e8da` (`git merge-base --is-ancestor`). So an API merged after the 3.0.3 bump ships in 3.0.4.
- No alias table exists in the repo (`grep` of `*.doxy*`/`*.in` finds none; `[C] docs/dali_internal.doxy:198` has an empty `ALIASES`), so nothing else changes. Integration API members carry no `@SINCE` (none in `[C] dali/integration-api/core.h`).

### 1.2 Public API: `[C] dali/public-api/actors/actor.h`

`actor.h` already sees `Dali::String`/`Dali::StringView` through `handle.h` (`[C] dali/public-api/object/handle.h:26-27`, included at `actor.h:29`).

(a) Typedef. Append to the typedef block (`actor.h:882-892`, after `LayoutDirectionChangedSignalType` at `:892`):
```cpp
  using LanguageChangedSignalType            = Signal<void(Actor, StringView)>;                 ///< Language changed signal type. @SINCE_3_0.4
```

(b) Constant. Insert after the typedef block, before `// Creation` (`actor.h:894`). Precedent for a documented `static constexpr` class member: `Animation::INFINITE_LOOP` (`[C] dali/public-api/animation/animation.h:130-138`). Public headers already require C++17 (`[C] dali/public-api/signals/callback.h:1659` uses `if constexpr`; `[C] build/tizen/CMakeLists.txt:21` sets C++17), so this is an inline variable for consumers.
```cpp
  /**
   * @brief The language value that makes an actor follow the language of its parent.
   *
   * Pass this to SetLanguage() to clear the explicit language of the actor, as LayoutDirection::INHERIT
   * does for SetLayoutDirection(). GetLanguage() returns this value when the actor has no explicit language.
   * The value is an empty string, so SetLanguage("") has the same effect.
   *
   * @SINCE_3_0.4
   */
  static constexpr const char* INHERIT_LANGUAGE = "";
```

(c) Functions. Insert after `GetEffectiveLayoutDirection()` (`actor.h:2264-2271`), before the `SetOpacity()` doc (`:2273`). Text follows design §2 (rows "language 값", "명시 language", "effective language", "비교", "배치 방향") and design §3 bullets ("SetLanguage 문서에 값 형식과 '배치 방향과 숫자·날짜 형식은 바꾸지 않는다'", the `GetLanguage`/`GetEffectiveLanguage` relation, the `INHERIT_LANGUAGE` sentence).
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
   * @note Setting the current application language (e.g. "fr_FR") keeps the effective language but makes it
   *       explicit, so the actor no longer follows later changes of the application language. Use
   *       INHERIT_LANGUAGE to keep following it.
   * @see GetLanguage()
   * @see GetEffectiveLanguage()
   * @see LanguageChangedSignal()
   */
  void SetLanguage(Dali::StringView language);

  /**
   * @brief Gets the explicit language set on this actor.
   *
   * @SINCE_3_0.4
   * @return The language set with SetLanguage(), or INHERIT_LANGUAGE (an empty string) if the actor follows its parent
   * @pre The actor has been initialized.
   * @note To get the language actually used, use GetEffectiveLanguage(). The relation is the same as between
   *       GetLayoutDirection() and GetEffectiveLayoutDirection().
   */
  Dali::String GetLanguage() const;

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
Style precedent for `Dali::StringView` parameter and `Dali::String` return: `SetName`/`GetName` (`actor.h:1892`, `:1901`).

(d) Signal accessor. Insert after `LayoutDirectionChangedSignal()` (`actor.h:3086-3100`), before `public: // Not intended for application developers` (`:3102`). The second paragraph is design §2 "변경 signal" row, as required by design §3 ("문서에는 2장의 변경 signal 규칙을 그대로 적습니다"); the notes are design §5.1 bullets and §6 rule 5.
```cpp
  /**
   * @brief This signal is emitted when the effective language of this actor changes.
   *
   * A callback of the following type may be connected:
   * @code
   *   void YourCallbackName( Actor actor, StringView language );
   * @endcode
   * actor: The actor whose effective language has changed.
   * language: The new effective language of the actor.
   *
   * The effective language is compared with the value last notified to the actor, and the signal is emitted
   * if they differ, when SetLanguage() is called on the actor or one of its ancestors, when the actor or one
   * of its ancestors is added to a parent (Add(), InsertAbove(), InsertBelow()), and when the application
   * language changes. It is not emitted when the actor or an ancestor is removed from its parent (Remove(),
   * Unparent(), RemoveAll(), destruction of the parent); the comparison is made when it is added to a parent
   * again. An actor that has an explicit language on itself or an ancestor does not receive the signal when
   * the application language changes, because its effective language does not change. The first application
   * language received at startup is not notified.
   *
   * @SINCE_3_0.4
   * @return The signal to connect to
   * @pre The Actor has been initialized.
   * @note The value last notified starts as the effective language at the first call of this method, so connect
   *       before calling SetLanguage(); earlier changes are not notified.
   * @note The signal is emitted after the subtree has been traversed, and the effective language is checked again
   *       right before each emission, so a callback that changes the tree or a language never receives an
   *       outdated value. If a callback changes the effective language of this actor again, the signal is emitted
   *       again with the new value after the callback returns.
   */
  LanguageChangedSignalType& LanguageChangedSignal();
```
The class-doc "Signals" table (`actor.h:258-273`) lists type-registry names; it is not changed because no signal name is registered (see §10 Q1).

### 1.3 Public API: `[C] dali/public-api/actors/actor.cpp`

Add `#include <dali/internal/event/actors/actor-language-table.h>` to the internal includes (`actor.cpp:30-36`; `const-string.h` is already included at `:31`).

After `GetEffectiveLayoutDirection()` (`actor.cpp:710-713`):
```cpp
void Actor::SetLanguage(Dali::StringView language)
{
  Internal::ConstString value;
  value.SetString(language); // An empty language (INHERIT_LANGUAGE) becomes the empty ConstString
  GetImplementation(*this).SetLanguage(value);
}

Dali::String Actor::GetLanguage() const
{
  return Dali::String(Internal::ToStringView(GetImplementation(*this).GetLanguage()));
}

Dali::String Actor::GetEffectiveLanguage() const
{
  return Dali::String(Internal::ToStringView(GetImplementation(*this).GetEffectiveLanguage()));
}
```
After `LayoutDirectionChangedSignal()` (`actor.cpp:991-994`):
```cpp
Actor::LanguageChangedSignalType& Actor::LanguageChangedSignal()
{
  return GetImplementation(*this).LanguageChangedSignal();
}
```
`SetString` must be used, not the `ConstString(std::string_view)` constructor: the constructor interns `""` into a non-null pointer (`[C] dali/internal/common/const-string.cpp:317-319`), while `SetString("")` yields the null string (`:327-331`), and `ConstString::operator==` compares pointers (`[C] dali/internal/common/const-string.h:104-109`). All stored language values must use the null form for "empty" so pointer comparison equals string comparison. `String(const StringView&)` yields an empty string for a null view (`[C] dali/public-api/common/dali-string.cpp:71-81`).

### 1.4 Integration API: `[C] dali/integration-api/core.h`, `core.cpp`

`core.h`: add `#include <dali/public-api/common/dali-string-view.h>` to the internal includes (`core.h:24-29`). Add after `SceneDestroyed()` (`core.h:294-297`), as a new section:
```cpp
  // Language

  /**
   * @brief Notifies Core of the application language.
   *
   * Core stores the language as given and does not interpret it. Actors that have no explicit language on
   * themselves or their ancestors use it as their effective language (see Actor::GetEffectiveLanguage()).
   * When the language changes, Actor::LanguageChangedSignal() is emitted on each actor whose effective language
   * differs from the value last notified to it. The first language received is stored without emission.
   * Multi-threading note: this method should be called from the main thread.
   * @param[in] language The application language, e.g. "ko_KR"
   */
  void NotifyApplicationLanguageChanged(StringView language);
```
Non-virtual; `Integration::Core` keeps its only data member `Internal::Core* mImpl` (`core.h:570`), so the layout does not change.

`core.cpp`: after `SceneDestroyed()` (`core.cpp:77-80`):
```cpp
void Core::NotifyApplicationLanguageChanged(StringView language)
{
  mImpl->NotifyApplicationLanguageChanged(language);
}
```
Note: `DALI_NAMESPACE` may expand to `Tizen::Dali` (`[C] dali/public-api/common/dali-namespace.h.in:64-79`); inside `namespace DALI_NAMESPACE` the unqualified `StringView` resolves correctly, and `Dali::` works through the alias.

### 1.5 `Internal::Core` and `ThreadLocalStorage`

`[C] dali/internal/common/core-impl.h`
- Forward declaration `class ActorLanguageTable;` in the list at `core-impl.h:54-62`.
- Add `#include <dali/public-api/common/dali-string-view.h>` to the includes (`:21-29`).
- Public, after `SceneDestroyed()` (`:151-154`):
  ```cpp
  /**
   * @copydoc Dali::Integration::Core::NotifyApplicationLanguageChanged()
   */
  void NotifyApplicationLanguageChanged(Dali::StringView language);
  ```
- Private "for use by ThreadLocalStorage" section, after `GetAnimationPlaylist()` (`:371-375`):
  ```cpp
  /**
   * @brief Gets the table of the actor languages.
   * @return A reference to the actor language table
   */
  ActorLanguageTable& GetActorLanguageTable();
  ```
- Member after `mObjectRegistry` (`:422-423`):
  ```cpp
  OwnerPointer<ActorLanguageTable> mActorLanguageTable; ///< Explicit languages, language signals and the application language of the actors
  ```
  (`OwnerPointer` is already used for owned managers, `:404-414`; header `owner-pointer.h` included at `:24`.)

`[C] dali/internal/common/core-impl.cpp`
- Include `<dali/internal/event/actors/actor-language-table.h>` in the internal includes (`:40-53`).
- Constructor: create right after `mObjectRegistry = ObjectRegistry::New();` (`:210`):
  `mActorLanguageTable = new ActorLanguageTable();`
  Rationale: no actor can exist before this line, because `Actor::Initialize()` registers the object through the registry (`[C] dali/internal/event/actors/actor-impl.cpp:1620-1625`) and `Core::RegisterObject` dereferences the registry (`core-impl.cpp:1072-1076`), and `CallInitFunctions()` (`:218`) runs later.
- Destructor: add `mActorLanguageTable.Reset();` in the block "Other classes - Don't care of destruct order." (`:264-266`). The TLS is removed first (`:231-236`), so from then on `ActorLanguageTable::Get()` returns null and no actor touches the table; the table and its signals are destroyed after `mScenes.clear()` (`:247`). Destroying a `Signal` disconnects its trackers (`[C] dali/public-api/signals/base-signal.cpp:367-404`), so trackers that outlive Core are safe.
- After `SceneDestroyed()` (`:357-365`):
  ```cpp
  void Core::NotifyApplicationLanguageChanged(Dali::StringView language)
  {
    ConstString value;
    value.SetString(language); // An empty language becomes the empty ConstString
    mActorLanguageTable->NotifyApplicationLanguageChanged(value);
  }
  ```
- After `GetAnimationPlaylist()` (`:1035-1038`):
  ```cpp
  ActorLanguageTable& Core::GetActorLanguageTable()
  {
    return *(mActorLanguageTable);
  }
  ```

`[C] dali/internal/event/common/thread-local-storage.h`: forward declaration `class ActorLanguageTable;` (list at `:45-54`); public method after `GetAnimationPlaylist()` (`:170-174`):
```cpp
  /**
   * @brief Gets the table of the actor languages.
   * @return A reference to the actor language table
   */
  ActorLanguageTable& GetActorLanguageTable();
```
`[C] dali/internal/event/common/thread-local-storage.cpp`: after `GetAnimationPlaylist()` (`:169-172`):
```cpp
ActorLanguageTable& ThreadLocalStorage::GetActorLanguageTable()
{
  return mCore->GetActorLanguageTable();
}
```

### 1.6 New files: `[C] dali/internal/event/actors/actor-language-table.h` / `.cpp`

Add `${internal_src_dir}/event/actors/actor-language-table.cpp` to `[C] dali/internal/file.list` after `actor-impl.cpp` (`file.list:15`). This is the only source list (`grep` for `actor-parent-impl` finds only `file.list:20`).

Header (license header copied from `actor-parent-impl.h:3-17`, guard `DALI_INTERNAL_ACTOR_LANGUAGE_TABLE_H`):
```cpp
// EXTERNAL INCLUDES
#include <cstdint>
#include <unordered_map>

// INTERNAL INCLUDES
#include <dali/internal/common/const-string.h>
#include <dali/internal/event/actors/actor-declarations.h>
#include <dali/public-api/actors/actor.h>

namespace DALI_NAMESPACE
{
namespace Internal
{
/**
 * @brief Converts a ConstString to a Dali::StringView. An empty ConstString gives an empty view.
 * @param[in] value The string
 * @return A view of the string, valid for the life of the program
 */
inline Dali::StringView ToStringView(ConstString value)
{
  return Dali::StringView(value.GetCString(), static_cast<uint32_t>(value.GetLength()));
}

/**
 * @brief Stores the explicit languages and the language changed signals of the actors, and the application language.
 *
 * Owned by Core and used on the event thread only. An actor marks its entries with Actor::HasExplicitLanguage()
 * and Actor::HasLanguageSignal(), so Actor does not grow. Languages are uniqued ConstStrings; an empty language
 * is always the empty ConstString, so comparing two languages compares the strings.
 */
class ActorLanguageTable
{
public:
  /**
   * @brief Gets the table of the Core running on this thread.
   * @return The table, or nullptr if no Core is running on this thread (e.g. during or after Core destruction)
   */
  static ActorLanguageTable* Get();

  ActorLanguageTable();
  ~ActorLanguageTable();

  /**
   * @brief Sets the explicit language of an actor.
   * @param[in] actor The actor
   * @param[in] language The language, not empty
   */
  void SetExplicitLanguage(const Actor& actor, ConstString language);

  /**
   * @brief Clears the explicit language of an actor.
   * @param[in] actor The actor
   */
  void ClearExplicitLanguage(const Actor& actor);

  /**
   * @brief Gets the explicit language of an actor.
   * @param[in] actor The actor
   * @return The explicit language, or an empty string if the actor has none
   */
  ConstString GetExplicitLanguage(const Actor& actor) const;

  /**
   * @brief Gets the effective language of an actor: the first explicit language from the actor up through
   * its ancestors, or the application language.
   * @param[in] actor The actor
   * @return The effective language
   */
  ConstString GetEffectiveLanguage(const Actor& actor) const;

  /**
   * @brief Gets the application language.
   * @return The application language, or an empty string before the first NotifyApplicationLanguageChanged()
   */
  ConstString GetApplicationLanguage() const
  {
    return mApplicationLanguage;
  }

  /**
   * @brief Gets the language changed signal of an actor, creating it on the first call.
   * The value last notified starts as the effective language of the actor at the first call.
   * @param[in] actor The actor
   * @return The signal, which stays at the same address until the actor is destroyed
   */
  Dali::Actor::LanguageChangedSignalType& GetLanguageChangedSignal(Actor& actor);

  /**
   * @brief Gets the language last notified to an actor.
   * @param[in] actor The actor
   * @return The language, or an empty string if the actor has no signal
   */
  ConstString GetLastNotifiedLanguage(Actor& actor) const;

  /**
   * @brief Queries whether a traversal can find a language to notify.
   * @return False if no actor has a signal, or if no actor has an explicit language and every language last
   *         notified equals the application language
   */
  bool IsTraversalRequired() const;

  /**
   * @brief Emits the language changed signal of the actors, in order, whose effective language differs from
   * the language last notified to them. The effective language is computed right before each emission.
   * @param[in] actors The actors collected by a traversal or by NotifyApplicationLanguageChanged()
   */
  void Emit(const ActorContainer& actors);

  /**
   * @copydoc Dali::Integration::Core::NotifyApplicationLanguageChanged()
   */
  void NotifyApplicationLanguageChanged(ConstString language);

  /**
   * @brief Removes the entries of an actor being destroyed.
   * @param[in] actor The actor
   */
  void RemoveActor(Actor& actor);

  /**
   * @brief Gets the number of actors that have an explicit language.
   * @return The number of actors
   */
  uint32_t GetExplicitLanguageCount() const
  {
    return static_cast<uint32_t>(mExplicitLanguages.size());
  }

  /**
   * @brief Gets the number of actors that have a language changed signal.
   * @return The number of actors
   */
  uint32_t GetLanguageSignalCount() const
  {
    return static_cast<uint32_t>(mSignalEntries.size());
  }

  /**
   * @brief Gets the number of signals whose language last notified differs from the application language.
   * @return The number of signals
   */
  uint32_t GetDifferentLastNotifiedCount() const
  {
    return mDifferentLastNotifiedCount;
  }

private:
  struct SignalEntry
  {
    Dali::Actor::LanguageChangedSignalType changedSignal;        ///< The signal of the actor
    ConstString                            lastNotifiedLanguage; ///< The language last notified to the actor
    bool                                   emitting{false};      ///< Whether a callback of the signal is running
  };

  /**
   * @brief Sets the language last notified to a signal, keeping mDifferentLastNotifiedCount.
   */
  void SetLastNotifiedLanguage(SignalEntry& entry, ConstString language);

  /**
   * @brief Emits the signal of an actor until the language last notified equals its effective language.
   */
  void EmitIfChanged(Actor& actor);

  ActorLanguageTable(const ActorLanguageTable&)            = delete;
  ActorLanguageTable& operator=(const ActorLanguageTable&) = delete;

private:
  std::unordered_map<const Actor*, ConstString> mExplicitLanguages;              ///< Explicit language of each actor, never empty
  std::unordered_map<Actor*, SignalEntry>       mSignalEntries;                  ///< Signal and language last notified of each actor
  ConstString                                   mApplicationLanguage;            ///< The application language
  uint32_t                                      mDifferentLastNotifiedCount{0u}; ///< Signals whose language last notified differs from mApplicationLanguage
  bool                                          mApplicationLanguageReceived{false}; ///< Whether a non-empty application language has been received
};

} // namespace Internal

} // namespace DALI_NAMESPACE
```
Container notes (all verified): `Signal` cannot be copied or moved (`[C] dali/public-api/signals/base-signal.h:249-252`), so entries are constructed in place with `try_emplace`; `std::unordered_map` is node based, so references to an entry stay valid when callbacks insert other entries (rehash) or erase other entries, and the address returned by `LanguageChangedSignal()` stays valid until the actor is destroyed. `std::unordered_map` is already used in dali-core internals (e.g. `[C] dali/internal/event/render-tasks/render-task-list-impl.h`, found with `grep`).

Source:
```cpp
// CLASS HEADER
#include <dali/internal/event/actors/actor-language-table.h>

// INTERNAL INCLUDES
#include <dali/internal/event/actors/actor-impl.h>
#include <dali/internal/event/common/thread-local-storage.h>

namespace DALI_NAMESPACE
{
namespace Internal
{
namespace
{
/**
 * Sets a flag while the scope is alive, and clears it on exit (also when a callback throws).
 */
struct FlagScope
{
  explicit FlagScope(bool& flag)
  : mFlag(flag)
  {
    mFlag = true;
  }
  ~FlagScope()
  {
    mFlag = false;
  }
  bool& mFlag;
};
} // unnamed namespace

ActorLanguageTable* ActorLanguageTable::Get()
{
  ThreadLocalStorage* tls = ThreadLocalStorage::GetInternal();
  return tls ? &tls->GetActorLanguageTable() : nullptr;
}

ActorLanguageTable::ActorLanguageTable()  = default;
ActorLanguageTable::~ActorLanguageTable() = default;

void ActorLanguageTable::SetExplicitLanguage(const Actor& actor, ConstString language)
{
  mExplicitLanguages[&actor] = language;
}

void ActorLanguageTable::ClearExplicitLanguage(const Actor& actor)
{
  mExplicitLanguages.erase(&actor);
}

ConstString ActorLanguageTable::GetExplicitLanguage(const Actor& actor) const
{
  const auto iter = mExplicitLanguages.find(&actor);
  return (iter != mExplicitLanguages.end()) ? iter->second : ConstString();
}

ConstString ActorLanguageTable::GetEffectiveLanguage(const Actor& actor) const
{
  // Without any explicit language, every actor uses the application language.
  if(!mExplicitLanguages.empty())
  {
    for(const Actor* current = &actor; current != nullptr; current = current->GetParent())
    {
      if(current->HasExplicitLanguage())
      {
        return GetExplicitLanguage(*current);
      }
    }
  }
  return mApplicationLanguage;
}

Dali::Actor::LanguageChangedSignalType& ActorLanguageTable::GetLanguageChangedSignal(Actor& actor)
{
  auto [iter, inserted] = mSignalEntries.try_emplace(&actor);
  if(inserted)
  {
    iter->second.lastNotifiedLanguage = GetEffectiveLanguage(actor);
    if(iter->second.lastNotifiedLanguage != mApplicationLanguage)
    {
      ++mDifferentLastNotifiedCount;
    }
  }
  return iter->second.changedSignal;
}

ConstString ActorLanguageTable::GetLastNotifiedLanguage(Actor& actor) const
{
  const auto iter = mSignalEntries.find(&actor);
  return (iter != mSignalEntries.end()) ? iter->second.lastNotifiedLanguage : ConstString();
}

bool ActorLanguageTable::IsTraversalRequired() const
{
  return !mSignalEntries.empty() && (!mExplicitLanguages.empty() || mDifferentLastNotifiedCount > 0u);
}

void ActorLanguageTable::Emit(const ActorContainer& actors)
{
  for(const auto& actor : actors)
  {
    EmitIfChanged(*actor);
  }
}

void ActorLanguageTable::NotifyApplicationLanguageChanged(ConstString language)
{
  if(language.IsEmpty())
  {
    language.Clear();
  }
  if(language == mApplicationLanguage)
  {
    return;
  }

  // The first application language is stored without notification.
  const bool notify            = mApplicationLanguageReceived;
  mApplicationLanguage         = language;
  mApplicationLanguageReceived = true;

  // Collect first and emit afterwards: callbacks may add or remove entries.
  // The count depends on the application language, so count it again against the new one.
  ActorContainer changedActors;
  mDifferentLastNotifiedCount = 0u;
  for(auto& [actor, entry] : mSignalEntries)
  {
    const ConstString effectiveLanguage = GetEffectiveLanguage(*actor);
    if(effectiveLanguage != entry.lastNotifiedLanguage)
    {
      if(!notify)
      {
        entry.lastNotifiedLanguage = effectiveLanguage;
      }
      else if(actor->ReferenceCount() > 0u) // Skip an actor whose destructor is running
      {
        changedActors.push_back(ActorPtr(actor));
      }
    }
    if(entry.lastNotifiedLanguage != mApplicationLanguage)
    {
      ++mDifferentLastNotifiedCount;
    }
  }

  Emit(changedActors);
}

void ActorLanguageTable::RemoveActor(Actor& actor)
{
  mExplicitLanguages.erase(&actor);

  const auto iter = mSignalEntries.find(&actor);
  if(iter != mSignalEntries.end())
  {
    if(iter->second.lastNotifiedLanguage != mApplicationLanguage)
    {
      --mDifferentLastNotifiedCount;
    }
    mSignalEntries.erase(iter); // Destroying the signal disconnects its callbacks
  }
}

void ActorLanguageTable::SetLastNotifiedLanguage(SignalEntry& entry, ConstString language)
{
  if(entry.lastNotifiedLanguage != mApplicationLanguage)
  {
    --mDifferentLastNotifiedCount;
  }
  if(language != mApplicationLanguage)
  {
    ++mDifferentLastNotifiedCount;
  }
  entry.lastNotifiedLanguage = language;
}

void ActorLanguageTable::EmitIfChanged(Actor& actor)
{
  const auto iter = mSignalEntries.find(&actor);
  if(iter == mSignalEntries.end() || iter->second.emitting)
  {
    // A callback of this signal is running; its emission checks the language again after the callback returns.
    return;
  }

  // The entry stays valid while callbacks add or erase other entries; it is erased only by ~Actor,
  // which cannot run while the caller holds the actor.
  SignalEntry& entry = iter->second;
  FlagScope    emittingScope(entry.emitting);
  for(ConstString language = GetEffectiveLanguage(actor); language != entry.lastNotifiedLanguage; language = GetEffectiveLanguage(actor))
  {
    SetLastNotifiedLanguage(entry, language);
    if(!entry.changedSignal.Empty())
    {
      Dali::Actor handle(&actor);
      entry.changedSignal.Emit(handle, ToStringView(language));
    }
  }
}

} // namespace Internal

} // namespace DALI_NAMESPACE
```
Verified APIs used: `ThreadLocalStorage::GetInternal()` returns null when no TLS (`[C] dali/internal/event/common/thread-local-storage.cpp:114-117`; precedent `RelayoutController::Get()` returning null, `[C] dali/internal/event/size-negotiation/relayout-controller-impl.cpp:134-145`); `RefObject::ReferenceCount() const` (`[C] dali/public-api/object/ref-object.h:67`); `Signal::Empty() const` (`[C] dali/public-api/signals/dali-signal.h:153`); `ConstString::IsEmpty/Clear/GetCString/GetLength` (`const-string.h:192-230`); `Dali::Actor(Internal::Actor*)` constructor (`[C] dali/public-api/actors/actor.h:3110`).

Why the per-entry `emitting` flag and the loop: `BaseSignal::EmitInternal` refuses a nested `Emit()` of the same signal and only logs "Cannot call Emit() from inside Emit()" (`[C] dali/public-api/signals/base-signal.cpp:72-92`, `:406-413`). Without the flag, a callback that changes its own actor's language would make the nested traversal record the new value as notified while the nested `Emit()` is dropped, so the callback would never see it. With the flag, the nested emission is skipped without touching the entry, and the outer loop re-checks after the callback and emits the newer value.

### 1.7 `Internal::Actor`: `[C] dali/internal/event/actors/actor-impl.h`, `actor-impl.cpp`

(a) Bits. After `bool mIgnored : 1;` (`actor-impl.h:2637`), protected section (`:2562`):
```cpp
  bool mHasExplicitLanguage : 1; ///< Whether the actor has an explicit language in the ActorLanguageTable.
  bool mHasLanguageSignal : 1;   ///< Whether the actor has a language changed signal in the ActorLanguageTable.
```
Constructor initializer list: insert `mHasExplicitLanguage(false),` and `mHasLanguageSignal(false),` right after `mIgnored(false),` (`actor-impl.cpp:1609`) and before `mLayoutDirection(...)` (`:1610`), keeping declaration order (`-Werror` would reject a reorder warning). The only constructor is `actor-impl.cpp:1549-1618` (default and copy constructors are deleted, `actor-impl.h:2326-2328`).

Size check (static; building is forbidden). Layout of the tail of `Internal::Actor` (`actor-impl.h:2602-2647`), with N the 8-aligned offset of `std::string mName`:
- `mAnnotation` N+32, `mSortedDepth` N+40, `mDepth` N+44, `mDepthIndex` N+48 (4-aligned), `mLayer3DParentsCount` N+52..N+53.
- `bool : 1` run (`:2610-2637`): 8 + 8 + 8 + 2 bits in bytes N+54..N+57; after `mIgnored` the next bit is bit 2 of byte N+57, i.e. bit 10 of the 4-byte unit [N+56, N+60).
- The following enum bitfields use plain enums without a fixed underlying type, hence 4-byte units: `LayoutDirection::Type` (`[C] dali/public-api/actors/actor-enumerations.h:101`), `DrawMode::Type` (`:62`), `ColorMode` (`:40`), `ChildrenDepthIndexPolicy::Type` (`[C] dali/devel-api/actors/actor-devel.h:207`), `ClippingMode::Type` (`actor-enumerations.h:82`), `BlendEquation::Type` (`[C] dali/public-api/rendering/renderer.h:85`).
- Today: 2+3+3+2+3 bits occupy unit bits 10..22; `mBlendEquation : 17` would need bits 23..39, so it starts in the next unit [N+60, N+64) at bits 0..16; `uint8_t mOffScreenRenderableBitField` lands at N+63; the object ends at N+64.
- With two more bits: the enum run occupies unit bits 12..24; `mBlendEquation` still does not fit (25+17 > 32) and still starts at N+60; `mOffScreenRenderableBitField` stays at N+63. The size does not change.
- This agrees with the earlier measurement recorded in review §12.31 (592 bytes on aarch64 with 2 bits after `mIgnored`); not re-measured here.

(b) Declarations in `actor-impl.h`.
- After `LayoutDirectionChangedSignal()` (`:1949-1955`, public section from `:1416`):
  ```cpp
  /**
   * @copydoc Dali::Actor::LanguageChangedSignal()
   */
  Dali::Actor::LanguageChangedSignalType& LanguageChangedSignal();
  ```
- After `IsInheritLayoutDirectionEnabled()` (`:2291-2295`, public section from `:2244`):
  ```cpp
  /**
   * @brief Sets the explicit language of the actor.
   * @param[in] language The language; an empty string clears the explicit language
   * @see Dali::Actor::SetLanguage()
   */
  void SetLanguage(ConstString language);

  /**
   * @brief Gets the explicit language of the actor.
   * @return The explicit language, or an empty string if the actor has none
   */
  ConstString GetLanguage() const;

  /**
   * @copydoc Dali::Actor::GetEffectiveLanguage()
   */
  ConstString GetEffectiveLanguage() const;

  /**
   * @brief Queries whether the actor has an explicit language.
   * @return True if the actor has an explicit language in the ActorLanguageTable
   */
  bool HasExplicitLanguage() const
  {
    return mHasExplicitLanguage;
  }

  /**
   * @brief Queries whether the actor has a language changed signal.
   * @return True if LanguageChangedSignal() has been called on the actor
   */
  bool HasLanguageSignal() const
  {
    return mHasLanguageSignal;
  }
  ```
  `ConstString` is available through `#include <dali/internal/common/const-string.h>` (`actor-impl.h:30`). The accessors are public so that `ActorLanguageTable` needs no friend declaration.

(c) Definitions in `actor-impl.cpp`. Add `#include <dali/internal/event/actors/actor-language-table.h>` to the internal includes (`:45-47`, alphabetical between `actor-coords.h` and `actor-parent.h`).
- After `ChildOrderChangedSignal()` (`:1431-1434`):
  ```cpp
  Dali::Actor::LanguageChangedSignalType& Actor::LanguageChangedSignal()
  {
    ActorLanguageTable* table = ActorLanguageTable::Get();
    DALI_ASSERT_ALWAYS(table && "LanguageChangedSignal() requires the Core on this thread");
    mHasLanguageSignal = true;
    return table->GetLanguageChangedSignal(*this);
  }
  ```
  The assert matches other APIs after Core destruction, which assert in `ThreadLocalStorage::Get()` (`thread-local-storage.cpp:86-91`); a signal reference cannot be returned without the table.
- After `IsInheritLayoutDirectionEnabled()` (`:2041-2044`):
  ```cpp
  void Actor::SetLanguage(ConstString language)
  {
    ActorLanguageTable* table = ActorLanguageTable::Get();
    if(!table)
    {
      return; // No Core on this thread, e.g. after Core destruction
    }

    if(language.IsEmpty())
    {
      language.Clear();
    }
    if(language == GetLanguage())
    {
      return;
    }

    const ConstString oldLanguage = table->GetEffectiveLanguage(*this);
    if(language)
    {
      table->SetExplicitLanguage(*this, language);
      mHasExplicitLanguage = true;
    }
    else
    {
      table->ClearExplicitLanguage(*this);
      mHasExplicitLanguage = false;
    }

    // Traverse only when the effective language of this actor, and so of the inheriting subtree, changes.
    const ConstString newLanguage = table->GetEffectiveLanguage(*this);
    if(newLanguage != oldLanguage && table->IsTraversalRequired())
    {
      ActorContainer changedActors;
      mParentImpl.CollectLanguageChanges(*table, newLanguage, changedActors);
      table->Emit(changedActors);
    }
  }

  ConstString Actor::GetLanguage() const
  {
    const ActorLanguageTable* table = mHasExplicitLanguage ? ActorLanguageTable::Get() : nullptr;
    return table ? table->GetExplicitLanguage(*this) : ConstString();
  }

  ConstString Actor::GetEffectiveLanguage() const
  {
    const ActorLanguageTable* table = ActorLanguageTable::Get();
    return table ? table->GetEffectiveLanguage(*this) : ConstString();
  }
  ```
- Destructor (`:1627-1669`): at the start of the existing guard `if(DALI_LIKELY(EventThreadServices::IsCoreRunning()))` (`:1639`), before the renderer removal (`:1641`):
  ```cpp
    // Remove the language entries first: UnregisterObject() below emits ObjectDestroyedSignal.
    // Descendants are not notified; they compare when they are added to a parent again.
    if(mHasExplicitLanguage || mHasLanguageSignal)
    {
      ActorLanguageTable::Get()->RemoveActor(*this);
      mHasExplicitLanguage = false;
      mHasLanguageSignal   = false;
    }
  ```
  `IsCoreRunning()` is `ThreadLocalStorage::Created()` (`[C] dali/internal/event/common/event-thread-services.cpp:32-35`), so `Get()` is non-null inside the guard. `UnparentChildren()` stays before the guard (`:1636`) as today. `UnregisterObject` emits `ObjectDestroyedSignal` (`[C] dali/internal/event/common/object-registry-impl.cpp:69-72`), which is why the removal goes first.

### 1.8 `ActorParentImpl`: `[C] dali/internal/event/actors/actor-parent-impl.h`, `.cpp`

Header: forward declaration `class ActorLanguageTable;` after `class Actor;` (`actor-parent-impl.h:34`); public declaration after `InheritLayoutDirectionRecursively` (`:279-283`, before `private:` at `:307`):
```cpp
  /**
   * @brief Collects the actors whose language changed signal has not been notified of @p language.
   *
   * Visits this actor and its descendants, skipping descendants that have an explicit language together
   * with their subtrees. No callback is called during the traversal.
   * @param[in] table The language table
   * @param[in] language The effective language of this actor
   * @param[out] changedActors On return, the actors to notify, in depth-first pre-order
   */
  void CollectLanguageChanges(const ActorLanguageTable& table, ConstString language, ActorContainer& changedActors);
```
(`ConstString` via `const-string.h` at `:21`, `ActorContainer` via `actor-declarations.h` at `:23`.) It is public because `Internal::Actor::SetLanguage` calls it (review §12.37; `Internal::Actor` is not a friend of `ActorParentImpl`).

Source: add `#include <dali/internal/event/actors/actor-language-table.h>` after `actor-impl.h` (`actor-parent-impl.cpp:23`). Definition after `InheritLayoutDirectionRecursively` (`:695-714`):
```cpp
void ActorParentImpl::CollectLanguageChanges(const ActorLanguageTable& table, ConstString language, ActorContainer& changedActors)
{
  if(mOwner.HasLanguageSignal() && table.GetLastNotifiedLanguage(mOwner) != language)
  {
    changedActors.push_back(ActorPtr(&mOwner));
  }

  if(mChildren)
  {
    for(const auto& child : *mChildren)
    {
      // A child with its own language keeps its effective language, and so does its subtree.
      if(!child->HasExplicitLanguage())
      {
        child->mParentImpl.CollectLanguageChanges(table, language, changedActors);
      }
    }
  }
}
```
Recursion style matches `InheritLayoutDirectionRecursively` (`:695-714`).

`AddChild` (`:69-144`): insert at the end of the `if(!child.GetParent())` block, after the relayout request (`:137-141`) and before the block's closing brace (`:142`):
```cpp
      // Notify the language changes of the attached subtree once the attach is complete, so that callbacks
      // see the final parent, scene connection and layout direction. If a callback above moved the child,
      // that attach has notified it; if a callback removed it, removal is not notified.
      ActorLanguageTable* languageTable = ActorLanguageTable::Get();
      if(languageTable && languageTable->IsTraversalRequired() && child.GetParent() == &mOwner)
      {
        ActorContainer changedActors;
        child.mParentImpl.CollectLanguageChanges(*languageTable, languageTable->GetEffectiveLanguage(child), changedActors);
        languageTable->Emit(changedActors);
      }
```
Placement and order are justified in §3.2.

---

## 2. `ActorLanguageTable`: location, ownership, lifetime, data, counters

Location: `[C] dali/internal/event/actors/actor-language-table.{h,cpp}`, namespace `Internal`, next to `actor-impl` and `actor-parent-impl`.

Ownership and lifetime:
- One table per `Internal::Core`, `OwnerPointer` member, created in the Core constructor after the object registry (§1.5) and destroyed in the Core destructor.
- One Core per thread: `ThreadLocalStorage` asserts a single instance (`thread-local-storage.cpp:60-68`). The table is reached only through `ActorLanguageTable::Get()` → `ThreadLocalStorage::GetInternal()` → `ThreadLocalStorage::GetActorLanguageTable()` → `Core::GetActorLanguageTable()`. On a thread without Core, or once `~Core` has removed the TLS (`core-impl.cpp:231-236`), `Get()` returns null.
- A process-wide static table is not used: handles destroyed after Core destruction skip cleanup (rule 8), so a static table would keep stale keys into the next Core (tests create Core many times per process; `core-impl.cpp:229-230` comment).

How users reach it:
- `Internal::Actor::SetLanguage/GetLanguage/GetEffectiveLanguage/LanguageChangedSignal`, `~Actor`: `ActorLanguageTable::Get()`.
- `ActorParentImpl::AddChild`: `ActorLanguageTable::Get()`; `CollectLanguageChanges` receives the table by reference.
- `Internal::Core::NotifyApplicationLanguageChanged`: its own member.

Behaviour during Core shutdown:
- `~Core` removes the TLS first (`core-impl.cpp:231-236`); from then `Get()` is null, `IsCoreRunning()` is false and `IsShuttingDown()` is true (`thread-local-storage.cpp:80-84`).
- Actors destroyed during `mScenes.clear()` (`core-impl.cpp:247`) or later by handles skip the table (guard in `~Actor`). Their keys may remain in the maps until the table is destroyed; keys are never dereferenced after that point because nothing can reach the table.
- `SetParent` already avoids scene signals during shutdown (`actor-impl.cpp:2095-2096`, `:2109-2110`); `AddChild` sees a null table and skips the language traversal.
- Public behaviour without Core: `SetLanguage` does nothing, `GetLanguage`/`GetEffectiveLanguage` return an empty string, `LanguageChangedSignal()` asserts.

Data:
- `mExplicitLanguages`: `const Actor*` → non-empty `ConstString`.
- `mSignalEntries`: `Actor*` → `{changedSignal, lastNotifiedLanguage, emitting}`.
- `mApplicationLanguage`: `ConstString` (empty until the first non-empty value).
- `mApplicationLanguageReceived`: false until the first non-empty application language is stored.
- `mDifferentLastNotifiedCount`.
- The explicit count is `mExplicitLanguages.size()`, the signal count is `mSignalEntries.size()` (no separate counters to keep in sync).

Invariants (while the Core runs):
- I1: `actor.mHasExplicitLanguage` ⇔ `mExplicitLanguages` contains the actor.
- I2: `actor.mHasLanguageSignal` ⇔ `mSignalEntries` contains the actor.
- I3: `mDifferentLastNotifiedCount == |{ e ∈ mSignalEntries : e.lastNotifiedLanguage != mApplicationLanguage }|`.
- I4: every stored language (explicit, last notified, application) is either the null `ConstString` (empty) or a non-empty interned string.

Transitions:

| Event | `mExplicitLanguages` | `mSignalEntries` | `mDifferentLastNotifiedCount` |
|---|---|---|---|
| `SetLanguage(x)`, x non-empty, actor not explicit | insert (+1) | - | via the emission below |
| `SetLanguage(x)`, actor explicit with y != x | overwrite (size same) | - | via the emission below |
| `SetLanguage("")`, actor explicit | erase (-1) | - | via the emission below |
| `SetLanguage(v)` with v equal to the current explicit value (incl. "" on a non-explicit actor) | early return | - | - |
| first `LanguageChangedSignal()` | - | insert (+1), last notified = current effective | +1 iff that value != application language |
| later `LanguageChangedSignal()` | - | - | - |
| emission (`SetLastNotifiedLanguage`) | - | - | -1 iff old != app, +1 iff new != app |
| `NotifyApplicationLanguageChanged(v)`, v == current | early return | - | - |
| `NotifyApplicationLanguageChanged(v)`, first non-empty value | - | silent update: last notified = effective where they differ | reset to 0, counted entry by entry against v after the silent update |
| `NotifyApplicationLanguageChanged(v)`, later change | - | - | reset to 0, counted against v; the emission that follows adjusts incrementally |
| `~Actor` with Core running | erase (-1 iff explicit) | erase (-1 iff signal) | -1 iff the erased entry differs from app |
| `~Actor` without Core | untouched (table gone or unreachable) | untouched | untouched |

I3 holds because the last-notified value is written only by entry creation, `SetLastNotifiedLanguage`, the silent first-arrival write (made before the entry is counted), and erase; and the application language is written only by `NotifyApplicationLanguageChanged`, which counts again from zero (design §6 rule 7 last sentence; review §12.43). A nested `NotifyApplicationLanguageChanged` from a callback counts again from zero, and the outer emission then adjusts against the newest application language, so I3 still holds.

---

## 3. Algorithms

### 3.1 Effective lookup (design §2 "effective language", §6 rule 2)
```
GetEffectiveLanguage(actor):
  if mExplicitLanguages is empty: return mApplicationLanguage      # no walk up
  for a = actor; a; a = a.GetParent():
    if a.HasExplicitLanguage(): return mExplicitLanguages[a]
  return mApplicationLanguage                                     # "" before the first value
```
Root layers have no parent; actors not on a scene use the same rule.

### 3.2 Attach traversal (design §6 rule 4; `ActorParentImpl::AddChild`)

Order inside `AddChild` after this change (line numbers of the current file):
1. Old parent removal and the re-add guard (`actor-parent-impl.cpp:79-97`).
2. Insert into `mChildren` (`:102-116`).
3. `child.SetParent(&mOwner, notify)` (`:126`): scene connection, which collects connected actors and then calls `OnSceneConnectionExternal` and `SceneConnectedSignal` for them (`actor-impl.cpp:1733-1754`, `:1776-1800`).
4. `if(notify)`: `OnChildAdd`, `EmitChildAddedSignal` (`:128-133`).
5. `InheritLayoutDirectionRecursively` (`:135`), which emits `LayoutDirectionChangedSignal` during its walk (`:695-714`); it runs regardless of `notify`.
6. Relayout request (`:137-141`).
7. NEW: language traversal and emission.

```
if table && table.IsTraversalRequired() && child.GetParent() == &mOwner:
  changed = []
  child.CollectLanguageChanges(table, table.GetEffectiveLanguage(child), changed)
  table.Emit(changed)
```
Why last:
- Steps 3-5 run user code. If one of those callbacks calls `SetLanguage` on the child or a descendant, that call traverses and emits by itself; the attach traversal then finds last notified == effective and emits nothing more. Collecting before those callbacks would emit an inherited value first and the callback's value right after.
- Callbacks may move or remove the child. The guard `child.GetParent() == &mOwner` skips the traversal in both cases: a move went through another `AddChild`, which compared already; a removal must not notify (design §6 rule 6) and is compared at the next attach.
- The handler sees the attached state: on scene, ChildAdded delivered, layout direction propagated. Design §5.1 asks apps to set the direction first so that handlers see it; on attach, step 5 has already propagated it.
- The traversal calls no user code, so the tree cannot change while collecting; emission happens after (design §6 rule 5).
- `notify == false` (used by `SwitchParent`, `actor-impl.cpp:1696-1701`; documented as not notifying add/remove and on/off scene, `[C] dali/devel-api/actors/actor-devel.h:309-317`) still traverses: a language change is neither of those notifications, and step 5 also runs regardless of `notify`.
- All attach APIs reach this code: `Actor::Add` → `ActorParentImpl::Add` → `AddChild` (`actor-impl.cpp:1671-1674`, `actor-parent-impl.cpp:64-67`); `InsertAbove/InsertBelow` → `InsertChild` → `AddChild` (`actor-impl.cpp:1676-1684`, `actor-parent-impl.cpp:498-517`); `Scene::Add` → root layer `Add` (`[C] dali/internal/event/common/scene-impl.cpp:172-175`). `SetParent(non-null)` is called only from `AddChild` (`grep`: `actor-parent-impl.cpp:126`). The pure reorder path of `InsertChild` (`:519-539`) is not an attach and does not traverse.

### 3.3 `SetLanguage` traversal (design §5.1, §6 rule 4)
```
SetLanguage(actor, v):
  table = Get(); if !table: return
  normalize v ("" -> null)
  if v == actor.GetLanguage(): return
  old = table.GetEffectiveLanguage(actor)
  if v: table.SetExplicitLanguage(actor, v); actor.mHasExplicitLanguage = true
  else: table.ClearExplicitLanguage(actor); actor.mHasExplicitLanguage = false
  new = table.GetEffectiveLanguage(actor)
  if new != old && table.IsTraversalRequired():
    changed = []
    actor.CollectLanguageChanges(table, new, changed)   # start actor included even if explicit
    table.Emit(changed)
```
Only the effective language of the start actor matters: the visited descendants inherit it, and skipped descendants keep their own value.
Works for actors not on a scene (no scene check).

### 3.4 Collect (shared by 3.2 and 3.3)
```
CollectLanguageChanges(owner, table, v, changed):
  if owner.HasLanguageSignal() && table.GetLastNotifiedLanguage(owner) != v: changed.push(ActorPtr(owner))
  for c in owner.children:
    if !c.HasExplicitLanguage(): CollectLanguageChanges(c, table, v, changed)
```

### 3.5 Rule 4 skip test
```
IsTraversalRequired = (signal entries exist) && (explicit languages exist || mDifferentLastNotifiedCount > 0)
```
If no explicit language exists, every effective language is the application language (3.1); if additionally every last notified value equals it (I3 count is 0), no entry can differ. Used by both traversals; the application-language scan does not need it (it visits only signal entries and exits early on an empty map).

### 3.6 Emit with re-check (design §6 rule 5)
```
Emit(list): for a in list (in order): EmitIfChanged(a)

EmitIfChanged(a):
  e = entry(a); if !e or e.emitting: return        # nested emission for the same actor: outer loop handles it
  e.emitting = true (reset on scope exit)
  loop:
    v = GetEffectiveLanguage(a)                     # computed right before each emission
    if v == e.lastNotified: break
    SetLastNotifiedLanguage(e, v)                   # update first, then emit with that value
    if e.signal has slots: e.signal.Emit(Actor(a), v)
```
The list holds `ActorPtr`s, so a callback that drops the last handle of a collected actor does not destroy it before its turn. Precedent: `ConnectToScene` collects an `ActorContainer` and then notifies (`actor-impl.cpp:1733-1754`); `ActorContainer` is `std::vector<ActorPtr>` (`actor-declarations.h:36-41`).

### 3.7 Application-language scan (design §5.2, §6 rule 7)
```
NotifyApplicationLanguageChanged(v):
  normalize v; if v == app: return
  notify = mApplicationLanguageReceived; app = v; mApplicationLanguageReceived = true
  changed = []; D = 0
  for (a, e) in mSignalEntries:                      # signal entries only; the tree is not walked
    eff = GetEffectiveLanguage(a)
    if eff != e.lastNotified:
      if !notify: e.lastNotified = eff                # first value: silent, only the last notified value
      elif a.ReferenceCount() > 0: changed.push(ActorPtr(a))
    if e.lastNotified != app: D += 1                  # count again against the new value
  Emit(changed)                                       # collected first: callbacks may add/remove entries
```
Actors under an explicit language keep their effective language, so they are not collected. Actors not on a scene are collected like the others (design §5.2 first bullet). `ReferenceCount() > 0` skips an actor whose destructor runs user code before `~Actor` removes its entry (a `CustomActorImpl` destructor or a scene-disconnection callback during `UnparentChildren()`); creating an `ActorPtr` to such an object would destroy it twice. Collection order is the iteration order of the map, which is unspecified; traversals (3.2, 3.3) emit in depth-first pre-order.

First value semantics: only the first non-empty application language is silent ("처음 정해질 때", design §6 rule 7). Later changes notify, including a change back to `""` and a following `"" → value`. The adaptor never sends `""` in practice (`SetApplicationLocale` rejects it, `[A] dali/internal/adaptor/common/adaptor-impl.cpp:1564-1573`), so this only matters for tests.

### 3.8 Re-entrancy cases (callbacks during emission)

| Callback action | What happens | Result |
|---|---|---|
| `SetLanguage` on an ancestor of the emitting actor A | Nested traversal collects A and others; nested `Emit` skips A (`emitting`), emits the others immediately; after A's callback returns, A's loop sees the new value and emits it | A receives old→new in order; others receive only the newest value; nobody receives an outdated value |
| `SetLanguage` on A itself (e.g. fallback to a supported language) | Same as above | A receives the fallback value after its callback returns |
| `Add`/`InsertAbove`/`InsertBelow` of a collected actor B under another parent | Nested attach traversal emits B's new value; when the outer list reaches B, re-check finds last notified == effective | B receives one value, the current one |
| `Remove`/`Unparent` of a collected actor B | No emission for the removal; when the outer list reaches B, its current effective value (now detached) is compared | B receives its current value only if it differs (design §6 rule 5 re-check); usually nothing because the detached value equals the application language it was last told |
| Drops the last handle of a collected actor | The list's `ActorPtr` keeps it alive until `Emit` returns; then it is destroyed and `~Actor` removes its entries | No crash; counts stay correct |
| Creates actors and calls `LanguageChangedSignal()` on them during emission | `try_emplace` may rehash; references to existing entries stay valid; the new entries start with the current effective value | Not notified in this round |
| Destroys actors that are not in the list | Their entries are erased; the entry being emitted is unaffected | No crash |
| `NotifyApplicationLanguageChanged` (via `SetApplicationLocale`) | Nested scan counts again and emits; emitting entries are skipped and caught by their outer loops | Count stays exact (I3) |
| A callback that changes its own actor's language on every call | The loop in 3.6 never ends | App bug, documented in the `LanguageChangedSignal()` note; see §10 R1 |

---

## 4. `Integration::Core` → `Internal::Core` plumbing

`Integration::Core::NotifyApplicationLanguageChanged(StringView)` (`core.h`, new) → `mImpl->NotifyApplicationLanguageChanged(StringView)` (`core.cpp`, the existing forwarding pattern at `core.cpp:72-80`) → `Internal::Core` interns with `ConstString::SetString` (empty → null) → `mActorLanguageTable->NotifyApplicationLanguageChanged(ConstString)` (§3.7). The string is interned before any callback runs, so a callback that changes the adaptor's locale state cannot invalidate the argument.

---

## 5. dali-adaptor changes

All in common code shared by every backend. Requires the dali-core change (new `Integration::Core` member and `Actor::GetLanguage/GetEffectiveLanguage`).

### 5.1 Commit A1: application language to Core, root direction skip

`[A] dali/internal/adaptor/common/adaptor-impl.cpp` (already includes `dali/integration-api/core.h` at `:26`, `dali/integration-api/string-utils.h` at `:35`, internal `locale-context.h` at `:70`):

- `Start()` (`:342-415`): right after `Locale::EnsureLocale();` (`:351`), before `TextAbstraction::Internal::UpdateShapingLanguage();` (`:352`):
  ```cpp
  // Pass the first application language to Core; it is stored without notifying actors.
  mCore->NotifyApplicationLanguageChanged(Dali::Integration::ToDaliStringView(Locale::GetLocaleName()));
  ```
  `mCore` is created in `Initialize()` (`:220-223`), which `Adaptor::New` calls before returning (`:160-166`); `Start()` returns early unless `READY` (`:344-348`).
- `UpdateLocale()` (`:1575-1585`): at the end, after `LocaleChangedSignal().Emit(locale);` (`:1584`):
  ```cpp
  // After the bindings have been refreshed by LocaleChangedSignal, so that the text set by
  // the LanguageChangedSignal callbacks of actors is the final text.
  mCore->NotifyApplicationLanguageChanged(Dali::Integration::ToDaliStringView(Locale::GetLocaleName()));
  ```
  Both `NotifyLanguageChanged` (`:1397-1402`) and `SetApplicationLocale` (`:1564-1573`) reach `UpdateLocale`; these are the only callers (`grep`). `TextAbstraction::SetLocale`/`EnsureLocale` change the locale state without `UpdateLocale` (`[A] dali/devel-api/text-abstraction/font-client.cpp:372`, `:386-390`), as design §2 states.
- Value: `Locale::GetLocaleName()` (`[A] dali/internal/system/common/locale-context.cpp:65-68`), the name up to the first `.` (`:70-80`). It is the value of `Integration::LocaleContext::GetLocaleName()`, which returns exactly this function (`[A] dali/integration-api/adaptor-framework/locale-context.cpp:31-34`). The internal call is used because `adaptor-impl.cpp` already uses the internal `Locale::` functions (`:351`, `:1577`, `:1630`). `Dali::Integration::ToDaliStringView(const std::string&)` is `[C] dali/integration-api/string-utils.h:243-246`.
- `SetRootLayoutDirection()` (`:1628-1636`):
  ```cpp
  void Adaptor::SetRootLayoutDirection(std::string locale)
  {
    mRootLayoutDirection = static_cast<LayoutDirection::Type>(Internal::Adaptor::Locale::GetDirection(std::string(locale)));
    for(auto& window : mWindows)
    {
      Dali::Actor root = window->GetRootLayer();
      if(!root.GetLanguage().Empty())
      {
        continue; // The application sets the direction of a root layer that has its own language
      }
      root.SetProperty(Dali::Actor::Property::LAYOUT_DIRECTION, mRootLayoutDirection);
    }
  }
  ```
  Callers: `SetupSystemInformation()` at start (`:417-435`, call at `:433`) and `UpdateLocale()` (`:1583`). `mRootLayoutDirection` is still updated and used by `AddWindow` for new windows (`:702`); `AddWindow` itself is unchanged (design §4 marks only `Start`, `UpdateLocale`, `SetRootLayoutDirection`; see §10 Q2). These are the only two places that write a root-layer direction (`grep LAYOUT_DIRECTION` in `[A] dali`: `:702`, `:1634`). `Dali::String::Empty()` exists (`[C] dali/public-api/common/dali-string.h:153`).

`[A] dali/internal/adaptor/common/adaptor-impl.h`:
- `UpdateLocale` doc (`:319-327`): add a line "Notifies Core of the application language." after "Emits the LocaleChangedSignal.".
- `SetRootLayoutDirection` doc (`:455-459`): add "@note Root layers that have an explicit language (Actor::GetLanguage()) are skipped; the application sets their direction."

### 5.2 Commit A2 (last, design §7): accessibility locale attribute

`[A] dali/internal/accessibility/bridge/bridge-accessible.cpp`:
- Add `#include <dali/integration-api/string-utils.h>` to the includes (`:22-24`).
- `AddLocaleAttribute` (`:58-69`) gets the object's actor:
  ```cpp
  void AddLocaleAttribute(std::unordered_map<std::string, std::string>& attributes, Dali::Actor actor)
  {
    // The effective language of the object's actor; the application locale for an object without an actor.
    std::string locale = actor ? Dali::Integration::ToStdString(actor.GetEffectiveLanguage()) : Dali::Internal::Adaptor::Locale::GetLocaleName();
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
- Call sites, same objects as today: `GetReadingMaterial` every object (`:630`) → `AddLocaleAttribute(attributes, self->GetInternalActor());`; `GetAttributes` root layer only (`:1187-1191`) → `AddLocaleAttribute(attributes, self->GetInternalActor());` (there the actor equals `window.GetRootLayer()`).
- How the accessible reaches its actor: `Accessible::GetInternalActor()` returns the associated actor "if there is one" (`[A] dali/devel-api/atspi-interfaces/accessible.h:216-221`); it is already used in both functions (`:623`, `:1174`, `:1188`).
- Empty value: as today, an empty value erases the attribute. An object without an actor keeps today's value. Without an explicit language the effective language equals the application language that the adaptor passed from the same locale state, so the value is today's value (except after a direct `TextAbstraction::SetLocale`, §10 R6).
- Threading: the bridge already reads actor properties in this file (`:436`, `:454`, `:497`), so it runs on the event thread where `ActorLanguageTable::Get()` is valid.
- `Dali::Integration::ToStdString(String&&)` is exported (`[C] dali/integration-api/string-utils.h:60`).

---

## 6. Tests

No test is built or run in this task; the Implementer writes them, the Reviewer checks them statically.

### 6.1 dali-core, public: new file `[C] automated-tests/src/dali/utc-Dali-ActorLanguage.cpp`

Register it in `[C] automated-tests/src/dali/CMakeLists.txt` `TC_SOURCES` after `utc-Dali-Actor.cpp` (`:9`). Test names are collected by the generator from `int Utc...(void)` and from `void ..._startup(void)`/`..._cleanup(void)` (`[C] automated-tests/scripts/retriever.sh:62-67`), so the file needs `utc_dali_actor_language_startup/cleanup` like `utc-Dali-Actor.cpp:45-53`. Includes: `<dali-test-suite-utils.h>`, `<dali/public-api/dali-core.h>`, `<dali/devel-api/actors/actor-devel.h>`, `<dali/integration-api/core.h>`, `<dali/integration-api/scene.h>`, `<dali/integration-api/string-utils.h>`, `"test-render-surface.h"` (as in `utc-Dali-Scene.cpp:18-37`). No name collisions (`grep` of the proposed names finds none).

Helpers (functor style as in `utc-Dali-Actor.cpp:11680-11701`; use distinct names to satisfy `-Wshadow`):
```cpp
struct LanguageRecord { Actor actor; std::string language; };
struct LanguageRecorder
{
  explicit LanguageRecorder(std::vector<LanguageRecord>& records) : mRecords(records) {}
  void operator()(Actor changedActor, StringView changedLanguage)
  {
    mRecords.push_back({changedActor, Dali::Integration::ToStdString(changedLanguage)});
  }
  std::vector<LanguageRecord>& mRecords;
};
```
Connect with `actor.LanguageChangedSignal().Connect(&application, LanguageRecorder(records));` (`TestApplication` is a `ConnectionTracker`, `[C] automated-tests/src/dali/dali-test-suite-utils/test-application.h:36`). Simulate the adaptor with `application.GetCore().NotifyApplicationLanguageChanged("ko_KR")` (`test-application.h:66`). Clear `records` (they hold handles) before destruction checks.

| # | Name | Scenario | Expected | Rule |
|---|---|---|---|---|
| 1 | UtcDaliActorInheritLanguageConstantP | `Actor::INHERIT_LANGUAGE`; new actor | `std::string(Actor::INHERIT_LANGUAGE)` is empty; `GetLanguage() == Actor::INHERIT_LANGUAGE` | §3 |
| 2 | UtcDaliActorGetEffectiveLanguageWithoutApplicationLanguageP | no Notify; detached actor, scene actor, root layer | all `GetEffectiveLanguage()` empty | §6.2 |
| 3 | UtcDaliActorGetEffectiveLanguageApplicationLanguageP | Notify("ko_KR"); detached actor, scene actor, root layer, a Layer | all "ko_KR" | §2 effective, app |
| 4 | UtcDaliActorSetLanguageP | Notify("ko_KR"); P→C→G, G2 under C with "ja_JP"; P.SetLanguage("ar_EG"); then `SetLanguage(INHERIT_LANGUAGE)`; then `SetLanguage("")` again on a re-set actor | GetLanguage/GetEffectiveLanguage per level ("ar_EG", "ar_EG", G2 "ja_JP"); after clear P/C/G "ko_KR", P.GetLanguage() empty; `""` same as INHERIT | §2 explicit/effective |
| 5 | UtcDaliActorSetLanguageStoredAsGivenP | SetLanguage("ko_KR.UTF-8"), ("ar-EG"), ("ko"); child with signal under P while P goes "ko_KR" → "ko_KR.UTF-8" | values returned unchanged; child receives "ko_KR.UTF-8" (string comparison) | §2 value, comparison |
| 6 | UtcDaliActorSetLanguageLayerP | Notify("ko_KR"); root layer SetLanguage("ar_EG"); scene actor with signal; also a non-root Layer | scene actor receives "ar_EG"; Layer subtree inherits | §5.4 |
| 7 | UtcDaliActorSetLanguageApplicationLanguageValueP | Notify("fr_FR"); P.SetLanguage("fr_FR") (C has signal); Notify("de_DE"); P.SetLanguage(INHERIT) | no record after the first two steps, C stays "fr_FR"; then C receives "de_DE" | §3 last bullet |
| 8 | UtcDaliActorSetLanguageKeepsLayoutDirectionP | SetLanguage("ar_EG") on P with child; LayoutDirectionChangedSignal connected | `GetLayoutDirection()==INHERIT`, `GetEffectiveLayoutDirection()==LEFT_TO_RIGHT` for P and child; no direction signal | §6.9 |
| 9 | UtcDaliActorLanguageChangedSignalSetLanguageP | Notify("ko_KR"); P→C→G, signals on C and G; P.SetLanguage("ar_EG") twice, then "ja_JP"; also the same on a detached tree | records [C "ar_EG", G "ar_EG"] (pre-order), none for the repeat, then both "ja_JP"; detached tree behaves the same | §6.4, §6.5 order |
| 10 | UtcDaliActorLanguageChangedSignalSelfP | actor with signal sets its own language | actor receives it | §6.4 start actor |
| 11 | UtcDaliActorLanguageChangedSignalExplicitSubtreeSkippedP | P→C("ko_KR")→G; D sibling of C; signals on C, G, D; P.SetLanguage("ar_EG") | only D receives "ar_EG" | §6.4 skip |
| 12 | UtcDaliActorLanguageChangedSignalEffectiveUnchangedP | Q("ar_EG")→P→C (signal); P.SetLanguage("ar_EG"); P.SetLanguage(INHERIT) | no records | §6.4 "effective changes" |
| 13 | UtcDaliActorLanguageChangedSignalInitialValueP | P.SetLanguage("ar_EG") before C's signal exists; retrieve C's signal (connect); P.SetLanguage("ar_EG"); P.SetLanguage("ja_JP") | no record for the past; then "ja_JP" only | §5.1, §6.3 |
| 14 | UtcDaliActorLanguageChangedSignalWithoutSlotP | `C.LanguageChangedSignal()` without connecting; P.SetLanguage("ar_EG"); connect; P.SetLanguage("ar_EG"); P.SetLanguage("ja_JP") | first change is recorded as notified (no slot); after connecting only "ja_JP" | §6.5 |
| 15 | UtcDaliActorLanguageChangedSignalAddP | Notify("fr_FR"); A("ja_JP")→child (signal, notified "ja_JP"); B (no explicit); B.Add(child); B.Remove(child); C("ko_KR").Add(child) | "fr_FR"; nothing; "ko_KR" | §5.3 |
| 16 | UtcDaliActorLanguageChangedSignalAddSubtreeP | detached subtree S→{X (signal), Y("ja_JP")→Z (signal)}; P("ar_EG").Add(S) | X receives "ar_EG"; Z nothing | §6.4 attach |
| 17 | UtcDaliActorLanguageChangedSignalInsertAboveBelowP | P("ar_EG") with an existing child T; InsertAbove(c1, T); InsertBelow(c2, T) | c1 and c2 receive "ar_EG"; reorder of an existing child emits nothing | §2 attach APIs |
| 18 | UtcDaliActorLanguageChangedSignalSwitchParentP | both parents on scene, A("ar_EG"), B("ja_JP"); child under A with signal; `DevelActor::SwitchParent(child, B)` | child receives "ja_JP" | §3.2 notify=false |
| 19 | UtcDaliActorLanguageChangedSignalNotEmittedOnDetachP | child (signal) under P("ar_EG"): Remove; re-add to P; Unparent; RemoveAll on P; destroy P while child handle kept; then add child to P2("ar_EG"), then P3("ja_JP") | no record for any removal or for P2; "ja_JP" for P3 | §6.6 |
| 20 | UtcDaliActorLanguageChangedSignalSceneDiscardP | new `Integration::Scene` (pattern `utc-Dali-Scene.cpp:871-921`), its root layer "ar_EG", child with signal (notified "ar_EG"); `RemoveSceneObject`, `Discard`, `Reset`, render; then add child to the main scene (app "ko_KR") | no record during teardown, child has no parent and effective "ko_KR"; on add it receives "ko_KR" | §6.6 scene |
| 21 | UtcDaliActorLanguageChangedSignalApplicationLanguageP | Notify("ko_KR"); A on scene (no explicit chain), B under P("ar_EG"), D detached; all with signals; Notify("fr_FR"); Notify("fr_FR") | A and D receive "fr_FR" (order not checked), B nothing; repeat emits nothing | §5.2, §6.7 |
| 22 | UtcDaliActorLanguageChangedSignalFirstApplicationLanguageP | no app language; A (signal) detached; Notify("ko_KR"); add A to scene; Notify("fr_FR") | nothing on the first value; nothing on the add (proves the last notified value became "ko_KR"); "fr_FR" | §6.7 first value |
| 23 | UtcDaliActorLanguageChangedSignalBeforeApplicationLanguageP | no app language; P.SetLanguage("ar_EG") with child (signal); P.SetLanguage(INHERIT) | child receives "ar_EG", then "" | review §12.41-1 |
| 24 | UtcDaliActorLanguageChangedSignalRecountP | 12.43 scenario: Notify("ko_KR"); P("ar_EG") detached → A (signal, "ar_EG"); B on scene (signal, "ko_KR"); Notify("fr_FR"); destroy P (A kept); scene Add(A) | B receives "fr_FR"; A receives "fr_FR" on the add | §6.7 recount |
| 25 | UtcDaliActorLanguageChangedSignalRecountFirstApplicationLanguageP | no app language; A (signal, "") detached; P("ar_EG") detached → B (signal, "ar_EG"); Notify("ko_KR"); destroy P (B kept); scene Add(B) | nothing on Notify; B receives "ko_KR" on the add | §6.7 recount incl. first |
| 26 | UtcDaliActorLanguageChangedSignalCallbackSetLanguageP | Notify("ko_KR"); P→{C, D} with signals; C's callback calls P.SetLanguage("ja_JP") on receiving "ar_EG"; P.SetLanguage("ar_EG") | C: ["ar_EG", "ja_JP"]; D: ["ja_JP"] only | §6.5 re-entrancy |
| 27 | UtcDaliActorLanguageChangedSignalCallbackSetOwnLanguageP | C's callback sets C to "en_US" when it receives "xx_XX"; P.SetLanguage("xx_XX") | C: ["xx_XX", "en_US"]; `GetEffectiveLanguage()` "en_US" | §3.8 |
| 28 | UtcDaliActorLanguageChangedSignalCallbackMoveP | P→{C, D, E} signals; C's callback adds D under X("ja_JP") and unparents E; P.SetLanguage("ar_EG") | D: ["ja_JP"] only; E: nothing (detached value equals the last notified "ko_KR") | §3.8 |
| 29 | UtcDaliActorLanguageChangedSignalCallbackDestroyP | (a) C's callback unparents D and drops the test's D handle; P.SetLanguage("ar_EG"). (b) during Notify("fr_FR"), A's callback creates a new actor and calls its `LanguageChangedSignal()`, and unparents and drops B (collected) | (a) no crash, D receives nothing (detached value = last notified), D destroyed afterwards; (b) B receives "fr_FR" (its current value), the new actor nothing, no crash | §6.5 destroy |
| 30 | UtcDaliActorLanguageChangedSignalAfterAttachP | Notify("ko_KR"); P on scene, RTL, "ar_EG", ChildAdded connected; C detached with signal; callback stores `GetEffectiveLayoutDirection()`, `CONNECTED_TO_SCENE`, ChildAdded flag; P.Add(C) | callback sees RIGHT_TO_LEFT, connected true, ChildAdded already emitted | §3.2 order |
| 31 | UtcDaliActorLanguageDestroyP | P("ar_EG", signal) with child C (signal); a `ConnectionTracker` destroyed before P in one case and after in the other; destroy P keeping C | no record on destruction; C has no parent, effective "ko_KR"; no crash in either order | §6.8 |
| 32 | UtcDaliActorLanguageAfterCoreDestroyedP | handles and a `ConnectionTracker` declared outside a `TestApplication` scope; inside: actors with explicit language and signals, some on scene; leave the scope; then `GetLanguage()`, `GetEffectiveLanguage()`, `SetLanguage("ja_JP")`, reset handles | no record during Core destruction; getters return empty; `SetLanguage` does nothing; no crash | §6.6, §6.8 |
| 33 | UtcDaliActorLanguageChangedSignalWithoutCoreN | as 32, then `actor.LanguageChangedSignal()` | throws `DaliException` with "LanguageChangedSignal() requires the Core" (pattern `utc-Dali-Actor.cpp:778-794`) | §2 (API contract) |
| 34 | UtcDaliCoreNotifyApplicationLanguageChangedP | Notify("ko_KR"); A (signal, app), B under P("ar_EG") (signal); Notify("ko_KR"); Notify(""); Notify("fr_FR") | nothing; A receives "", then "fr_FR"; B nothing | §3.7 semantics |

### 6.2 dali-core, internal: new file `[C] automated-tests/src/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp`

Register in `[C] automated-tests/src/dali-internal/CMakeLists.txt` after `utc-Dali-Internal-ActorImpl.cpp` (`:10`). The internal suite already includes internal headers directly (`utc-Dali-Internal-ActorImpl.cpp:26`) and relies on an export-all build of the library (`[C] build/tizen/CMakeLists.txt:218-220`).

| # | Name | Scenario | Expected |
|---|---|---|---|
| I1 | UtcDaliInternalActorLanguageTableExplicitCountP | SetLanguage on 2 actors, re-set one, clear one, destroy the other | `GetExplicitLanguageCount()` 1→2→2→1→0; `HasExplicitLanguage()` matches (I1) |
| I2 | UtcDaliInternalActorLanguageTableSignalCountP | signal created under "ar_EG" (app "ko_KR"), emission to "ko_KR", destroy | `GetLanguageSignalCount()` 1→0; `GetDifferentLastNotifiedCount()` 1→0 after emission; destroying an entry that differs decrements; `HasLanguageSignal()` matches (I2, I3) |
| I3 | UtcDaliInternalActorLanguageTableTraversalRequiredP | no signals with explicit; signals without explicit and all equal; explicit present; stale entry (detached after explicit parent destroyed) | `IsTraversalRequired()` false, false, true, true (rule 4) |
| I4 | UtcDaliInternalActorLanguageTableRecountP | the scenarios of tests 24 and 25 | `GetDifferentLastNotifiedCount()` equals 1 right after each Notify (counted against the new value, incl. the first) |
| I5 | UtcDaliInternalActorLanguageTableGetN | `ActorLanguageTable::Get()` inside and after a `TestApplication` scope | non-null, then null |

### 6.3 dali-adaptor

No new UTCs, and none can be written with the existing harnesses:
- The adaptor suites replace `Internal::Adaptor::Adaptor` with a stub class that has only availability flags (`[A] automated-tests/src/dali-adaptor/dali-test-suite-utils/adaptor-test-adaptor-impl.h:30-46`); `AdaptorTestApplication` only calls `SetAvailable()` on it (`adaptor-test-application.h:31-49`). The real `Start`, `UpdateLocale` and `SetRootLayoutDirection` never run in tests, and no current UTC calls `SetApplicationLocale`, `UpdateLocale` or `NotifyLanguageChanged` (`grep` over `automated-tests/src`: no hits).
- `BridgeAccessible` needs a running AT-SPI bridge; `utc-Dali-Accessibility.cpp` only tests interfaces and types (functions at `:202-317`), and no test in dali-adaptor or dali-ui checks `dali.a11y.locale` (`grep`: no hits).
- `utc-Dali-Locale.cpp` tests pure locale functions without an Adaptor (`:50-130`); the values passed to Core (`GetLocaleName`) are already covered there (`:79`, `:98-101`).
- The Core-side behaviour these call sites rely on (`NotifyApplicationLanguageChanged`, `GetLanguage`, `GetEffectiveLanguage`) is covered by 6.1. The adaptor lines stay uncovered by UTCs (§10 R5).

---

## 7. Docs and samples

- dali-core: the public doxygen in `actor.h` and the integration doxygen in `core.h` (§1.2, §1.4). `doc/dali-core-doc.h` only defines groups (`:38-39`, `:97-98`); no other doc describes Actor APIs (`grep` of `doc/`, `docs/`). No samples or manual tests in this repo.
- dali-adaptor: comments in `adaptor-impl.h` (§5.1). `doc/` has no page about locale, root direction or `dali.a11y.locale` (`grep`: the attribute appears only in `bridge-accessible.cpp:63`, `:67`). The devel/integration docs of `SetApplicationLocale` (`[A] dali/devel-api/adaptor-framework/application-devel.h:126-131`) and `Adaptor::LocaleChangedSignal` (`[A] dali/integration-api/adaptor-framework/adaptor.h:124`, `:593`) say nothing about root direction, so they stay.
- dali-ui: no change; its docs and wiki do not describe the `dali.a11y.locale` value (`grep` of `*.md`: no hits).

---

## 8. Commit split and messages

Order: C1 (dali-core) → A1 → A2 (dali-adaptor; A2 last per design §7). The Gerrit hook adds Change-Id. Each message is at most 8 lines including the attribution line.

C1 `[C]` (all of §1, §6.1, §6.2):
```
Add language to Actor

SetLanguage() sets a language that the subtree inherits; GetEffectiveLanguage()
falls back to the application language given by Integration::Core.
LanguageChangedSignal() reports changes on set, attach and application change.
The values live in a Core table, so Actor does not grow.

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
```
A1 `[A]` (§5.1):
```
Pass the application language to Core

Notify Core of the locale name at start and at the end of UpdateLocale,
after LocaleChangedSignal. Root layers that have an explicit language
keep the layout direction set by the application.

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
```
A2 `[A]` (§5.2):
```
Use the actor language for the accessibility locale

dali.a11y.locale now holds the effective language of the object's actor,
on the same objects as before. Objects without an actor keep the
application locale.

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
```
After the user approves and the commits exist, write PR descriptions to `~/ai/pr-<topic>.md` (user preference) with "### Summary"/"### Changes" in Korean.

---

## 9. Invariant check

| Rule / decision | How the plan satisfies it |
|---|---|
| §2 value format, stored as given, not validated | `SetString` stores the string; no parsing (§1.3, §1.7c); doc text §1.2c; test 5 |
| §2 explicit language; `INHERIT_LANGUAGE` = `""` clears | constant §1.2b; empty clears (§1.7c); tests 1, 4 |
| §2 effective incl. root layer and actors not on a scene | §3.1; tests 2, 3, 6 |
| §2 application language = `LocaleContext::GetLocaleName()`, core does not interpret | adaptor passes `Locale::GetLocaleName()` (same function, §5.1); core interns only (§4) |
| §2 comparison as strings | interned pointer comparison with normalized empty value (§1.3, I4); test 5 |
| §2 signal rule (set, attach via Add/InsertAbove/InsertBelow, app change; not on detach; explicit ancestors not on app change; first value silent) | §3.2, §3.3, §3.7; tests 9-25 |
| §2 direction independent; adaptor skips root layers with explicit language | no direction code in core; §5.1 skip; test 8 |
| §3 non-virtual public members only; no property, no enum value | §1.2, §1.4; no `DALI_PROPERTY`, no enum touched |
| §3 `GetLanguage`/`GetEffectiveLanguage` relation documented | §1.2c |
| §3 `SetLanguage` doc: format and "no direction, number or date change" | §1.2c |
| §3 `LanguageChangedSignal` doc contains the §2 rule | §1.2d |
| §5.1 connect before SetLanguage (initial value = effective at first retrieval) | §1.6 `GetLanguageChangedSignal`; doc note; test 13 |
| §5.4 Layer/non-View actors can use it | Actor API; test 6 |
| §6.1 one explicit bit in the existing bitfield, values in an event-thread table | §1.7a, §2 |
| §6.2 effective walk; no walk without explicit languages; `""` before first value | §3.1; test 2 |
| §6.3 signal and last notified value created at first `LanguageChangedSignal()`, signal bit; Actor does not grow | §1.6, §1.7a size analysis |
| §6.4 traversal on effective change and on attach in `AddChild`; skip explicit descendants; skip test with two counts | §3.2-3.5; tests 9-17, I3 |
| §6.5 collect `ActorPtr`, emit in order after traversal, re-check, update then emit | §3.6; tests 26-29 |
| §6.6 no emission on Remove/Unparent/RemoveAll/parent destruction/Scene teardown/Core shutdown | no code on those paths; `Get()` null at shutdown; tests 19, 20, 31, 32 |
| §6.7 adaptor calls at start after `LocaleState` is filled and at the end of `UpdateLocale`; scan signal entries only; collect then emit; first value silent; recount on every change incl. first | §5.1, §3.7; tests 21-25, 34, I4 |
| §6.8 cleanup in `~Actor` inside the `IsCoreRunning()` guard | §1.7c; tests 31, 32 |
| §6.9 language never affects `LAYOUT_DIRECTION` | no core direction code; test 8 |
| §7 a11y last, same objects, effective value, same empty handling | A2 separate commit; §5.2 |
| §8 no cost change for apps that do not use it | Actor size unchanged; `AddChild` checks counts only; scan is empty without signals |
| User: new identifiers use "Language"; existing names stay | all new names in §1/§5 use Language; `UpdateLocale`, `LocaleState`, `SetApplicationLocale`, `LocaleChangedSignal`, `AddLocaleAttribute`, `dali.a11y.locale` unchanged |
| User: apps call `Integration::LocaleContext::GetDirection()` themselves | nothing added |
| User: translation API out of scope; no text/Label changes; no app-level language signal; no "follows application language?" query | none added (`HasExplicitLanguage()` is internal and reports only the actor's own bit) |
| User: dali-ui no changes | none; no name hiding (grep) |
| ABI: only non-virtual public members; `Internal::Actor` does not grow | §1.2, §1.4; §1.7a |
| `@SINCE_3_0.4` | §1.1 |
| No new friend | §0 constraints |
| No other UI framework mentioned | plan text, code comments, commit messages |

---

## 10. Risks and open questions

Risks:
- R1 Endless emission: a callback that changes its own actor's effective language on every call never lets `EmitIfChanged` finish (§3.6). Without the loop the newest value would be lost because the nested `Emit()` is dropped by `BaseSignal` (`base-signal.cpp:79-91`). Documented in the signal's `@note`; a bounded loop would trade the endless loop for a lost value.
- R2 Silent first value: on the first application language, an entry whose last notified value is a real language and differs from its effective value is updated without notification (literal design §6 rule 7). It needs an actor detached from an explicit-language subtree before `Adaptor::Start`, which runs before app init (`[A] dali/internal/adaptor/common/application-controller-impl.cpp:171`, init signal after it in `application-impl.cpp:164-184`).
- R3 Re-check of a detached collected actor (§3.8): it receives its current value if that differs from the last notified value. This follows design §6 rule 5 and is not a detach notification.
- R4 `~Actor` on a non-event thread skips the cleanup (`IsCoreRunning()` is thread-local), leaving a stale key that a later scan would dereference. Existing code already logs this case as an error and skips `UnregisterObject` the same way (`actor-impl.cpp:1629-1658`).
- R5 Adaptor lines are not covered by any UTC (§6.3). dali-core and dali-adaptor have no changed-code coverage gate in their repos (`[C] .github/workflows` has only `codeql-analysis.yml`; `[A]` has no `.github`).
- R6 After A2, `dali.a11y.locale` of actor-backed objects no longer follows a direct devel `TextAbstraction::SetLocale` (it bypasses `UpdateLocale`). No production caller exists in dali-adaptor or dali-ui (`grep`: only the definition at `font-client.cpp:386`).
- R7 Language strings are interned for the life of the process (`const-string.h:38-40`); unbounded distinct values would grow the pool. Language values are a small set.
- R8 Emission order on an application language change is the unspecified map order (§3.7); traversals use pre-order. Tests do not depend on it.

Open questions (none blocking; defaults are applied in the plan):
- Q1 Type-registry name: register `"languageChanged"` in `DoConnectSignal` (`actor-impl.cpp:202-275`, connectors `:311-324`) and the class-doc table (`actor.h:258-273`)? Default: not registered, because the design adds functions only and excludes builder use (design §8), and connecting by name would create the table entry as a side effect.
- Q2 `Adaptor::AddWindow` (`adaptor-impl.cpp:696-717`) still writes the default direction to a new root layer. A scene holder passed to the public `Dali::Adaptor::AddWindow` (`[A] dali/internal/adaptor/common/adaptor.cpp:105-116`) could already carry an explicit language, in which case design §5.4's "explicit-language root layers are not touched" would not hold. Default: unchanged, as design §4 lists only `Start`, `UpdateLocale`, `SetRootLayoutDirection`; `Window::New` adds the window before the app gets the handle (`[A] dali/public-api/adaptor-framework/window.cpp:45-78`).
- Q3 Doc wording: the `SetLanguage` doc describes the value format concretely and does not name the platform application framework API that defines it (dali-core public headers name no platform API; `grep` of `app-core` in `[C] dali/public-api`: no hits). If the user wants the name in the doc, add one sentence.
