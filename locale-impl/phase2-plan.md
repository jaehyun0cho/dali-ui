# Phase 2 plan: default layout direction for root layers (Architect)

Stage: ARCHITECT. Nothing in any repository was changed: no source edit, no branch, no commit, no build, no UTC run.
The only file written outside the session scratchpad is this plan. All dry runs were made on copies in the scratchpad
(section 13) and were syntax checks (`-fsyntax-only`), format checks and `git apply --check`, none of which writes
into a repository.

Citations are `path:line` in the trees read: dali-core at `c49948d74` (local `devel/master`), dali-adaptor at
`1275457bf` (`AddActorLanguage`), dali-ui at `49d7b0a4`. `[C]` = `/home/jae/dali/dali-core`,
`[A]` = `/home/jae/dali/dali-adaptor`, `[U]` = `/home/jae/dali/dali-ui`.

## 0. Result in brief

Requirement: once the application sets the layout direction of a root layer, the adaptor must not overwrite it when
the system language changes, whether or not the root layer has a language. A root layer that the application has not
set, or has set back to `LayoutDirection::INHERIT`, follows the system direction.

Plan:

- dali-core keeps one value, the default layout direction, in `ActorLanguageTable` (initially `LEFT_TO_RIGHT`).
- New integration API `Integration::Core::SetDefaultLayoutDirection(LayoutDirection::Type)`. It stores the value and,
  if the value changed, applies it to the root layer of every Scene of the Core with the existing inherit walk without
  `set`. A root layer whose direction was set (`mInheritLayoutDirection == false`) is skipped by the existing check.
- A new root layer starts with the default (`Layer::NewRoot`), still `INHERIT`.
- A root layer set back to `INHERIT` takes the default (`Actor::SetInheritLayoutDirectionEnabled`). Other actors
  without a parent behave as today.
- dali-adaptor: `Adaptor::SetRootLayoutDirection()` calls the new API instead of writing every root layer;
  `Adaptor::AddWindow()` no longer writes; the member `mRootLayoutDirection` is removed.
- No per-actor state is added, no friend class, no virtual function, no dali-ui change.

The agreed design has no blocking defect. Section 12 lists six findings (one needs a doc line that the brief did not
list) and the open questions for the user.

Verified by dry run on scratch copies (section 13):

| Check | Result |
|---|---|
| Planned core edits applied to copies, 10 library TUs `-fsyntax-only` with the real flags (`-Werror -Wall -Wextra -Werror=shadow`) | OK |
| Planned adaptor edits, `adaptor-impl.cpp` and `adaptor.cpp` `-fsyntax-only` against the edited core headers | OK |
| Same adaptor TU against the unedited core | fails with "no member named SetDefaultLayoutDirection" (expected: the adaptor change needs the core change) |
| New UTC file and the extended internal UTC file `-fsyntax-only` (`-Wall -Werror`) | OK |
| clang-format 21.1.8 with each repository's `.clang-format` on every edited or new file | clean |
| `git apply --check` of the two resulting patches on the current working trees | OK |
| Design-doc edits on a copy, Confluence scripts on the copy | 20 edits, `images 5` |
| The three changed Mermaid diagrams rendered with the cached `mmdc` | OK; the unchanged `set-view-locale.png` re-rendered byte-identical |

Not verified: runtime behaviour. No library was built and no UTC was run (section 6.4 gives the reasoning per test).

## 1. Scope

### 1.1 Repositories, bases and branches

| Repository | Read at | Implementer creates | Notes |
|---|---|---|---|
| dali-core `[C]` | local `devel/master` = `c49948d74` "Add language to Actor"; working tree clean | `AddDefaultLayoutDirection` from `origin/devel/master` = `e920b0755` | `c49948d74` is an ancestor of `e920b0755`; they differ only in `dali/public-api/object/property-key.h` (verified with `git diff --stat` and `git diff --quiet` on the directories this plan touches), so every line number below is valid on the new base. `build/scripts/dali_env` is tracked (`git ls-files -v`: `H`) and must never be staged. |
| dali-adaptor `[A]` | `AddActorLanguage` = `1275457bf` "Support actor language in the adaptor"; working tree clean | `UseDefaultLayoutDirection` on `1275457bf` | `AddTranslationApi` = `854cc4504` is stacked on `1275457bf` and does not touch `adaptor-impl.cpp/.h` (`git diff --stat 1275457bf AddTranslationApi`). It must not be touched. |
| dali-ui `[U]` | `upstream_devel` = `49d7b0a4` | nothing | read only, no change |

### 1.2 dali-core: files and functions

| File | Element | Current code | Change |
|---|---|---|---|
| `dali/integration-api/core.h` | includes; `Integration::Core` | includes :25-30; `SetDefaultLanguage()` doc and declaration :300-312 | include `actor-enumerations.h`; new `SetDefaultLayoutDirection()` after `SetDefaultLanguage()` |
| `dali/integration-api/core.cpp` | `Core::SetDefaultLanguage` | :82-85 | new forwarding function after it |
| `dali/internal/common/core-impl.h` | `Internal::Core` | includes :22-30; `SetDefaultLanguage` :158-161; `mScenes` :433; `mActorLanguageTable` :438 | include; new declaration; member comment |
| `dali/internal/common/core-impl.cpp` | `Core::SetDefaultLanguage` | :371-376 | new `Core::SetDefaultLayoutDirection` after it |
| `dali/internal/event/actors/actor-language-table.h` | `ActorLanguageTable` | class doc :34-40; `SetDefaultLanguage` :126-129; members :189-193 | class doc; inline setter and getter; one member |
| `dali/internal/event/actors/actor-impl.h` | `Internal::Actor` | `SetLayoutDirection` doc :2268-2272; `SetInheritLayoutDirectionEnabled` :2290-2294; `IsInheritLayoutDirectionEnabled` :2296-2300 | two doc lines; new public non-virtual `InheritDefaultLayoutDirection()` |
| `dali/internal/event/actors/actor-impl.cpp` | `Actor::SetInheritLayoutDirectionEnabled` | :2063-2074 | root layer branch; new `Actor::InheritDefaultLayoutDirection()` after `IsInheritLayoutDirectionEnabled()` (:2076-2079) |
| `dali/internal/event/actors/layer-impl.cpp` | `Layer::NewRoot` | includes :31-34; function :105-126 | two includes; one assignment |
| `dali/public-api/actors/actor-enumerations.h` | `LayoutDirection::INHERIT` | :105 | doc sentence |
| `dali/public-api/actors/actor.h` | docs only | `LAYOUT_DIRECTION` :787-796; `SetLayoutDirection` :2256-2264; `GetLayoutDirection` :2266-2275; `GetEffectiveLayoutDirection` :2277-2284; `LayoutDirectionChangedSignal` :3149-3163 | doc sentences; no declaration changes |
| `automated-tests/src/dali/CMakeLists.txt` | `TC_SOURCES` | :32-33 | one line |
| `automated-tests/src/dali/utc-Dali-DefaultLayoutDirection.cpp` | new file | - | 12 test cases |
| `automated-tests/src/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp` | end of file | :230-241 | 1 test case |

Expected size: 12 tracked files, +155 / -7; one new file of 550 lines.
No new source file in `dali/`, so `dali/internal/file.list` and the other file lists do not change.

### 1.3 dali-adaptor: files and functions

| File | Element | Current code | Change |
|---|---|---|---|
| `dali/internal/adaptor/common/adaptor-impl.cpp` | `Adaptor::AddWindow` | :700-721, write at :705-706 | remove the comment and the write |
| | `Adaptor::Adaptor` | initialiser list :1626-1627 | remove `mRootLayoutDirection(...)` |
| | `Adaptor::SetRootLayoutDirection` | :1636-1644 | body becomes one call to `mCore->SetDefaultLayoutDirection(...)` |
| `dali/internal/adaptor/common/adaptor-impl.h` | `UpdateLocale` doc | :319-328, line :324 | one doc line |
| | `SetRootLayoutDirection` doc | :456-460 | doc |
| | `mRootLayoutDirection` | :807 | removed |

Expected size: 2 files, +6 / -14. No UTC change (section 5.2).

### 1.4 Documents outside the repositories (written by the Implementer)

- `/home/jae/ai/locale-subtree-design.md` (20 replacements, section 7.3), its two Confluence copies, and three
  re-rendered diagrams in `/home/jae/ai/locale-subtree-design-diagrams/`.
- `/home/jae/ai/pr-default-layout-direction-core.md`, `/home/jae/ai/pr-default-layout-direction-adaptor.md`.
- Commit message drafts (section 7.5); the commits themselves are made only after the user approves.

### 1.5 Explicitly not changed

- dali-ui (code, tests, wiki, docs), dali-toolkit, text/Label/marquee logic.
- `Adaptor::SetupSystemInformation`, `Adaptor::UpdateLocale` bodies, `Locale::GetDirection`, the call order in
  `Adaptor::Start` and `UpdateLocale`.
- `ActorParentImpl::InheritLayoutDirectionRecursively` and the property handler.
- `LayoutDirection` values, public declarations, `@SINCE` tags.

## 2. Verified facts the plan relies on

Core

- C1 Root layers are created only by `Layer::NewRoot` (`[C] dali/internal/event/actors/layer-impl.cpp:105-126`), and
  its only caller is `Scene::Initialize` (`dali/internal/event/common/scene-impl.cpp:131`). Scenes are created only by
  `Internal::Scene::New` (`scene-impl.cpp:48-58`), called from `Integration::Scene::New`
  (`dali/integration-api/scene.cpp:33-39`). Evidence: `grep -rn "NewRoot\|ROOT_LAYER\|Scene::New\b"` over `dali/`
  finds no other creation site.
- C2 A root layer is identified inside `Internal::Actor` by the const bit `mIsRoot` (`actor-impl.h:2651`), set from the
  derived type `ROOT_LAYER` (`actor-impl.cpp:1607`, enum `actor-impl.h:2080-2085`), with the public accessor
  `IsRoot()` (`actor-impl.h:131-134`). A root can never get a parent: `ActorParentImpl::AddChild` asserts
  `!child.IsRoot()` (`actor-parent-impl.cpp:73`).
- C3 Core tracks its scenes in `mScenes` (`core-impl.h:433`; `SceneContainer = std::vector<ScenePtr>` `:300`).
  A scene is added by `Scene::Initialize` -> `tls->AddScene(this)` (`scene-impl.cpp:123`) -> `Core::AddScene`
  (`core-impl.cpp:1066-1069`). This happens before the root layer is created at `scene-impl.cpp:131`; between the two
  only the update manager is fetched and the `LayerList` is created (`:125-128`), so no callback can observe a scene
  without a root layer. A scene is removed by `Scene::Discard` -> `tls->RemoveScene(this)` (`scene-impl.cpp:346-357`)
  -> `Core::RemoveScene` (`core-impl.cpp:1071-1078`), and all are dropped by `mScenes.clear()` in `Core::~Core`
  (`core-impl.cpp:250`). `Scene::~Scene` releases the root layer (`scene-impl.cpp:93-99`).
- C4 The layout direction state of an actor: `mInheritLayoutDirection` starts true (`actor-impl.cpp:1621`),
  `mLayoutDirection` starts `LEFT_TO_RIGHT` (`:1635`). The only writers are `Actor::SetLayoutDirection`
  (`actor-impl.cpp:2050-2061`), `Actor::SetInheritLayoutDirectionEnabled` (`:2063-2074`), the legacy setter
  (`actor-property-handler.cpp:576-577`) and the walk (`actor-parent-impl.cpp:714`). The public write paths are the
  four the design names: property `LAYOUT_DIRECTION` (`actor-property-handler.cpp:563-571`), public
  `Actor::SetLayoutDirection`, which goes through that property (`dali/public-api/actors/actor.cpp:700-703`),
  `LAYOUT_DIRECTION_LEGACY` (`:574-584`) and `INHERIT_LAYOUT_DIRECTION_LEGACY` (`:586-590`).
- C5 The `LAYOUT_DIRECTION` setter compares the new value with the value SET on the actor
  (`actor.GetLayoutDirection()`, `actor-property-handler.cpp:565`) and calls `SetLayoutDirection` only if it differs:
  `Scripting::GetEnumerationProperty` returns true only when the value changed
  (`dali/devel-api/scripting/scripting.h:133-138`). So the adaptor's write of `LEFT_TO_RIGHT` to a fresh root layer
  (set value `INHERIT`) does call `SetLayoutDirection`, which clears `mInheritLayoutDirection`
  (`actor-impl.cpp:2058`): today every root layer becomes "set" by the adaptor's first write, and its getter returns
  `LEFT_TO_RIGHT` or `RIGHT_TO_LEFT`.
- C6 The walk, `ActorParentImpl::InheritLayoutDirectionRecursively(direction, set = false)`
  (`actor-parent-impl.cpp:708-727`, declared public at `actor-parent-impl.h:284`): if the owner inherits (or `set`),
  it stores the direction, emits `LayoutDirectionChangedSignal` and calls `RelayoutRequest()` when the value changes,
  then recurses into the children without `set`. An owner that does not inherit is not changed and its children are
  not visited.
- C7 Access. `mParentImpl` is a protected member of `Actor` (`actor-impl.h:2603-2604`), `mLayoutDirection` and
  `mInheritLayoutDirection` are protected bit-fields (`:2666`, `:2682`), and the only friends of `Actor` are
  `ActorParentImpl` and `ActorSizer` (`:2698-2699`). So `Internal::Core` and `Internal::Scene` cannot run the walk on
  a root layer; a public member of `Actor` is needed. Precedents: `Scene` already calls the public non-virtual helper
  `Actor::EmitOnSceneVisibilityChangedSignalRecursively` on its root layer (`actor-impl.h:2159`,
  `scene-impl.cpp:192`, `:206`); `Layer::NewRoot` already writes protected `Actor` fields of the new root
  (`layer-impl.cpp:115`, `:118`). `Scene::GetDefaultRootActor()` is public and returns `*mRootLayer`
  (`scene-impl.h:463`, `scene-impl.cpp:310-313`).
- C8 The table. `ActorLanguageTable::Get()` returns nullptr when no Core runs on the thread
  (`actor-language-table.cpp:52-56`, `thread-local-storage.cpp:114-117`); the thread-local pointer is cleared at the
  start of `Core::~Core` (`core-impl.cpp:234-239`). `Core` owns the table (`core-impl.h:438`), creates it in its
  constructor (`core-impl.cpp:213`, after the thread-local storage at `:185`) and resets it last (`:270`).
  `ThreadLocalStorage::Get()` asserts that the storage exists (`thread-local-storage.cpp:86-91`) and `Layer::NewRoot`
  already depends on it at `layer-impl.cpp:110` (`EventThreadServices::Get()`, `event-thread-services.cpp:27-30`).
  `ThreadLocalStorage::GetActorLanguageTable()` is public (`thread-local-storage.h:181`).
- C9 A child takes the effective direction of its parent when it is added (`actor-parent-impl.cpp:136`). The scene
  adds its default camera to the root layer at `scene-impl.cpp:145`, after `NewRoot`.
- C10 `Actor::RelayoutRequest()` reaches `RelayoutController::RequestRelayout`, which propagates over the tree and
  queues the actor (`actor-sizer.cpp:623-636`, `relayout-controller-impl.cpp:155-195`). It must not run on a root layer
  that `NewRoot` has not finished (no scene, no resize policy yet: `scene-impl.cpp:133`, `:138`).
- C11 Existing guards for callbacks that change scenes: `Core::ForceRelayout` and `Core::ProcessEvents` iterate over a
  copy of `mScenes` (`core-impl.cpp:394-396`, `:419-421`).
- C12 A nested `Emit()` on the same signal is dropped with an error log (`dali/public-api/signals/base-signal.cpp:70-112`,
  `:408-410`).

Adaptor

- A1 The adaptor writes the root direction in exactly two places, with public `SetProperty`:
  `Adaptor::AddWindow` (`[A] dali/internal/adaptor/common/adaptor-impl.cpp:705-706`) and
  `Adaptor::SetRootLayoutDirection` (`:1636-1644`), which is called from `SetupSystemInformation` (`:437`, itself
  called first in `Adaptor::Start`, `:350`) and from `UpdateLocale` (`:1587`). `grep -rn "LayoutDirection"` over
  `dali/` finds no other use outside text shaping parameters and `LocaleContext::GetDirection`, so the adaptor never
  reads a root direction.
- A2 Timing. `Adaptor::Initialize` creates the Core (`adaptor-impl.cpp:220-223`) and then the Scene of the default
  window (`:228` -> `SceneHolder::SetAdaptor`, `dali/integration-api/adaptor-framework/scene-holder-impl.cpp:259-347`,
  `Scene::New` at `:324`). `Adaptor::Start` runs later and begins with `SetupSystemInformation()` (`:350`). In the
  application flow `Start` (`application-controller-impl.cpp:171`) runs before the application's init signal
  (`application-impl.cpp:184`). A later window creates its Scene inside `AddWindow` -> `SetAdaptor`
  (`adaptor-impl.cpp:703`).
- A3 The scenes of the Core are exactly the scene holders of the adaptor. `Integration::Scene::New` is called in one
  place only, `scene-holder-impl.cpp:324`; `SetAdaptor` is called only at `adaptor-impl.cpp:154`, `:173`, `:228`, `:703`;
  `~SceneHolder` removes the window from the adaptor and discards the scene (`scene-holder-impl.cpp:133`, `:148`).
  So "every Scene of the Core" is the same set, in the same order, as the old loop over `mWindows`.
- A4 The direction comes from `Internal::Adaptor::Locale::GetDirection`, whose result type has only
  `LEFT_TO_RIGHT` and `RIGHT_TO_LEFT` (`dali/internal/system/common/locale-utils.h:33-39`). The adaptor never passes
  `INHERIT`.
- A5 `mCore` is set in `Initialize` (`adaptor-impl.cpp:220`), which every `Adaptor::New` calls (`:164`), and
  `UpdateLocale` already uses it without a check (`:1592`).
- A6 The adaptor UTCs do not create the real `Adaptor`: `automated-tests/src/dali-adaptor/dali-test-suite-utils/adaptor-test-adaptor-impl.cpp:27-42`
  is a stub with three functions. No adaptor UTC reads or writes a root direction
  (`grep -rln "LayoutDirection" automated-tests` finds only `utc-Dali-Locale.cpp`, which tests
  `LocaleContext::GetDirection`).

## 3. Design steps and code

The diffs in this section and in section 6 are the dry-run result, embedded byte for byte. Together they are the
whole change of each repository (section 13 shows how to extract them as patches).

### 3.1 Step 1: one stored value, in `ActorLanguageTable`

- Member `LayoutDirection::Type mDefaultLayoutDirection{LayoutDirection::LEFT_TO_RIGHT}`, with an inline setter and
  getter next to `SetDefaultLanguage`. The header already includes `dali/public-api/actors/actor.h` (`:28`).
- The table only stores the value. It does not validate, notify or walk: `Core` validates, and the actors are reached
  through the scenes, which the table does not know.
- The member is placed after a blank line below the language members. The declarations and trailing comments of the
  existing block are aligned by clang-format (`AlignConsecutiveDeclarations`, `AlignTrailingComments`), and neither
  crosses an empty line (`.clang-format`: `AcrossEmptyLines: false`, `OverEmptyLines: 0`). A longer declaration inside
  the block would re-indent the five existing lines.
- The class doc says what the value is and that no language determines it.

<!-- BEGIN core-patch -->
~~~~diff
--- a/dali/internal/event/actors/actor-language-table.h
+++ b/dali/internal/event/actors/actor-language-table.h
@@ -32,11 +32,15 @@
 namespace Internal
 {
 /**
- * @brief Stores the explicit languages and the language changed signals of the actors, and the default language.
+ * @brief Stores the explicit languages and the language changed signals of the actors, the default language
+ * and the default layout direction.
  *
  * Owned by Core and used on the event thread only. An actor marks its entries with Actor::HasExplicitLanguage()
  * and Actor::HasLanguageSignal(), so Actor does not grow. Languages are uniqued ConstStrings; an empty language
  * is always the empty ConstString, so comparing two languages compares the strings.
+ *
+ * The default layout direction is the layout direction of the root layers that inherit their layout direction.
+ * The table only stores it: Core applies it to the root layers, and no language determines it.
  */
 class ActorLanguageTable
 {
@@ -129,6 +133,24 @@
   void SetDefaultLanguage(ConstString language);
 
   /**
+   * @brief Sets the default layout direction.
+   * @param[in] direction LayoutDirection::LEFT_TO_RIGHT or LayoutDirection::RIGHT_TO_LEFT
+   */
+  void SetDefaultLayoutDirection(LayoutDirection::Type direction)
+  {
+    mDefaultLayoutDirection = direction;
+  }
+
+  /**
+   * @brief Gets the default layout direction.
+   * @return The default layout direction, LayoutDirection::LEFT_TO_RIGHT before the first SetDefaultLayoutDirection()
+   */
+  LayoutDirection::Type GetDefaultLayoutDirection() const
+  {
+    return mDefaultLayoutDirection;
+  }
+
+  /**
    * @brief Removes the entries of an actor being destroyed.
    * @param[in] actor The actor
    */
@@ -191,6 +213,8 @@
   ConstString                                   mDefaultLanguage;                ///< The default language
   uint32_t                                      mDifferentLastNotifiedCount{0u}; ///< Signals whose language last notified differs from mDefaultLanguage
   bool                                          mDefaultLanguageReceived{false}; ///< Whether a non-empty default language has been received
+
+  LayoutDirection::Type mDefaultLayoutDirection{LayoutDirection::LEFT_TO_RIGHT}; ///< The default layout direction, never LayoutDirection::INHERIT
 };
 
 } // namespace Internal
~~~~
<!-- END core-patch -->

### 3.2 Step 1: the integration API

Same shape as `SetDefaultLanguage` (`core.h:300-312`, `core.cpp:82-85`, `core-impl.h:158-161`,
`core-impl.cpp:371-376`): a non-virtual member of the exported class `Integration::Core` that forwards to
`Internal::Core`. `core.h` needs `LayoutDirection::Type`, so it includes
`dali/public-api/actors/actor-enumerations.h`, which itself includes only `dali-common.h`.

<!-- BEGIN core-patch -->
~~~~diff
--- a/dali/integration-api/core.h
+++ b/dali/integration-api/core.h
@@ -24,6 +24,7 @@
 // INTERNAL INCLUDES
 #include <dali/devel-api/common/vector-wrapper.h>
 #include <dali/integration-api/core-enumerations.h>
+#include <dali/public-api/actors/actor-enumerations.h>
 #include <dali/public-api/common/dali-common.h>
 #include <dali/public-api/common/dali-string-view.h>
 #include <dali/public-api/math/rect.h>
@@ -311,6 +312,22 @@
    */
   void SetDefaultLanguage(StringView language);
 
+  // Layout direction
+
+  /**
+   * @brief Sets the default layout direction.
+   *
+   * The root layer of each scene uses it while the layout direction of the root layer is LayoutDirection::INHERIT,
+   * and so do the actors that inherit their layout direction from that root layer. A root layer whose layout
+   * direction has been set to LayoutDirection::LEFT_TO_RIGHT or LayoutDirection::RIGHT_TO_LEFT keeps it.
+   * When the default layout direction changes, Actor::LayoutDirectionChangedSignal() is emitted on each actor
+   * whose effective layout direction changes. Core does not derive it from the default language.
+   * It is LayoutDirection::LEFT_TO_RIGHT until this method is called.
+   * Multi-threading note: this method should be called from the main thread.
+   * @param[in] direction LayoutDirection::LEFT_TO_RIGHT or LayoutDirection::RIGHT_TO_LEFT; any other value is ignored
+   */
+  void SetDefaultLayoutDirection(LayoutDirection::Type direction);
+
   /**
    * Queue an event with Core.
    * Pre-processing of events may be beneficial e.g. a series of motion events could be throttled, so that only the last event is queued.
~~~~
<!-- END core-patch -->

<!-- BEGIN core-patch -->
~~~~diff
--- a/dali/integration-api/core.cpp
+++ b/dali/integration-api/core.cpp
@@ -84,6 +84,11 @@
   mImpl->SetDefaultLanguage(language);
 }
 
+void Core::SetDefaultLayoutDirection(LayoutDirection::Type direction)
+{
+  mImpl->SetDefaultLayoutDirection(direction);
+}
+
 void Core::QueueEvent(const Event& event)
 {
   mImpl->QueueEvent(event);
~~~~
<!-- END core-patch -->

<!-- BEGIN core-patch -->
~~~~diff
--- a/dali/internal/common/core-impl.h
+++ b/dali/internal/common/core-impl.h
@@ -24,6 +24,7 @@
 #include <dali/internal/common/owner-pointer.h>
 #include <dali/internal/event/common/object-registry-impl.h>
 #include <dali/internal/event/common/scene-impl.h>
+#include <dali/public-api/actors/actor-enumerations.h>
 #include <dali/public-api/common/dali-string-view.h>
 #include <dali/public-api/common/dali-vector.h>
 #include <dali/public-api/object/ref-object.h>
@@ -161,6 +162,11 @@
   void SetDefaultLanguage(Dali::StringView language);
 
   /**
+   * @copydoc Dali::Integration::Core::SetDefaultLayoutDirection()
+   */
+  void SetDefaultLayoutDirection(LayoutDirection::Type direction);
+
+  /**
    * @copydoc Dali::Integration::Core::QueueEvent(const Integration::Event&)
    */
   void QueueEvent(const Integration::Event& event);
@@ -435,7 +441,7 @@
   // The object registry
   ObjectRegistryPtr mObjectRegistry;
 
-  OwnerPointer<ActorLanguageTable> mActorLanguageTable; ///< Explicit languages, language signals and the default language of the actors
+  OwnerPointer<ActorLanguageTable> mActorLanguageTable; ///< Explicit languages, language signals and the default language of the actors, and the default layout direction
 
   Integration::RenderingBehavior mRenderingBehavior{Integration::RenderingBehavior::IF_REQUIRED}; ///< The current rendering behavior
 
~~~~
<!-- END core-patch -->

### 3.3 Step 3: store and apply to the root layer of every Scene

<!-- BEGIN core-patch -->
~~~~diff
--- a/dali/internal/common/core-impl.cpp
+++ b/dali/internal/common/core-impl.cpp
@@ -375,6 +375,31 @@
   mActorLanguageTable->SetDefaultLanguage(value);
 }
 
+void Core::SetDefaultLayoutDirection(LayoutDirection::Type direction)
+{
+  if(direction != LayoutDirection::LEFT_TO_RIGHT && direction != LayoutDirection::RIGHT_TO_LEFT)
+  {
+    DALI_LOG_ERROR("The default layout direction must be LEFT_TO_RIGHT or RIGHT_TO_LEFT\n");
+    return;
+  }
+  if(direction == mActorLanguageTable->GetDefaultLayoutDirection())
+  {
+    return;
+  }
+
+  mActorLanguageTable->SetDefaultLayoutDirection(direction);
+
+  // A LayoutDirectionChangedSignal callback may add or discard a scene.
+  // Copy the Scene container locally to avoid possibly invalid iterator; the copy also keeps the scenes alive.
+  SceneContainer scenes = mScenes;
+
+  for(const auto& scene : scenes)
+  {
+    // A root layer whose layout direction has been set is skipped, and so are the actors below it.
+    scene->GetDefaultRootActor().InheritDefaultLayoutDirection();
+  }
+}
+
 void Core::QueueEvent(const Integration::Event& event)
 {
   if(mScenes.size() != 0)
~~~~
<!-- END core-patch -->

- Validation: only `LEFT_TO_RIGHT` and `RIGHT_TO_LEFT` are accepted. `INHERIT`, or any other value cast to the type,
  is ignored with `DALI_LOG_ERROR`; nothing is stored and nothing is applied. Without the guard the walk would store
  `INHERIT` in `mLayoutDirection` and `GetEffectiveLayoutDirection()` would return it.
- Unchanged value: early return. This is correct because every inheriting root layer of a registered scene already
  holds the stored default: it starts with it (3.5), takes it when set back to `INHERIT` (3.4) and receives every
  change here. Today an unchanged value is a no-op as well: the property setter does nothing when the value set on
  the root layer is the same (C5).
- How the root layer is reached (C7): `scene->GetDefaultRootActor()` (public, existing) and the new public
  non-virtual `Actor::InheritDefaultLayoutDirection()` (3.4). No friend class, no virtual function, no new `Scene`
  member.
- Which roots change: the walk is called without `set`, so `if(mOwner.mInheritLayoutDirection || set)` (C6) skips a
  root layer whose direction was set, together with its subtree. An inheriting root changes with its inheriting
  descendants; each actor whose direction changes gets `LayoutDirectionChangedSignal` and `RelayoutRequest()`, as in
  today's adaptor write.
- Scenes are visited in creation order; the signal order inside a scene is the walk order (root first, then
  depth-first). This is the order of today's loop over `mWindows` (A3).
- Callbacks. The loop runs over a copy of `mScenes` (C11): a callback may create a scene (`push_back`) or discard one
  (`erase`). The copy holds `ScenePtr`s, so a scene discarded by a callback stays alive, with its root layer, until
  the function returns. A scene created by a callback is not in the copy and does not need to be: its root layer is
  created with the value that was stored before the loop started.
- Each root layer reads the stored value when it is visited (3.4) instead of receiving a value captured before the
  loop. If a callback calls `SetDefaultLayoutDirection` again, the roots visited afterwards therefore take the newest
  value and no inheriting root ends with a stale one.
- Before any Scene exists: the value is stored, the loop runs over an empty copy, and the first root layer starts
  with it (3.5).
- Thread: event thread only, like every `Internal::Core` event-side member; the integration doc says "main thread".
- The table always exists here: it is a member that lives as long as the `Core` (C8).

### 3.4 Steps 3 and 5: `Actor::InheritDefaultLayoutDirection()` and the root layer branch

<!-- BEGIN core-patch -->
~~~~diff
--- a/dali/internal/event/actors/actor-impl.cpp
+++ b/dali/internal/event/actors/actor-impl.cpp
@@ -2066,9 +2066,17 @@
   {
     mInheritLayoutDirection = inherit;
 
-    if(inherit && mParent)
+    if(inherit)
     {
-      mParentImpl.InheritLayoutDirectionRecursively(GetParent()->mLayoutDirection);
+      if(mParent)
+      {
+        mParentImpl.InheritLayoutDirectionRecursively(GetParent()->mLayoutDirection);
+      }
+      else if(mIsRoot)
+      {
+        // A root layer has no parent: it inherits the default layout direction.
+        InheritDefaultLayoutDirection();
+      }
     }
   }
 }
@@ -2078,6 +2086,15 @@
   return mInheritLayoutDirection;
 }
 
+void Actor::InheritDefaultLayoutDirection()
+{
+  const ActorLanguageTable* table = ActorLanguageTable::Get();
+  if(table) // No Core on this thread, e.g. after Core destruction
+  {
+    mParentImpl.InheritLayoutDirectionRecursively(table->GetDefaultLayoutDirection());
+  }
+}
+
 void Actor::SetLanguage(ConstString language)
 {
   ActorLanguageTable* table = ActorLanguageTable::Get();
~~~~
<!-- END core-patch -->

<!-- BEGIN core-patch -->
~~~~diff
--- a/dali/internal/event/actors/actor-impl.h
+++ b/dali/internal/event/actors/actor-impl.h
@@ -2266,7 +2266,8 @@
   }
 
   /**
-   * @brief Sets the layout direction. LayoutDirection::INHERIT enables inheritance from the parent.
+   * @brief Sets the layout direction. LayoutDirection::INHERIT enables inheritance from the parent,
+   * or from the default layout direction if the actor is a root layer.
    * @param[in] direction The layout direction to set.
    */
   void SetLayoutDirection(LayoutDirection::Type direction);
@@ -2289,6 +2290,7 @@
 
   /**
    * Set whether a child actor inherits it's parent's layout direction with enabled semantics.
+   * A root layer, which has no parent, inherits the default layout direction.
    * @param[in] enabled - true if the actor should inherit layout direction, false otherwise.
    */
   void SetInheritLayoutDirectionEnabled(bool enabled);
@@ -2300,6 +2302,16 @@
   bool IsInheritLayoutDirectionEnabled() const;
 
   /**
+   * @brief Makes a root layer, and the actors that inherit their layout direction from it, use the default
+   * layout direction.
+   *
+   * Does nothing if the layout direction of the root layer has been set (it does not inherit), or if no Core is
+   * running on this thread. LayoutDirectionChangedSignal is emitted on each actor whose layout direction changes.
+   * @pre The actor is a root layer.
+   */
+  void InheritDefaultLayoutDirection();
+
+  /**
    * @brief Sets the explicit language of the actor.
    * @param[in] language The language; an empty string clears the explicit language
    * @see Dali::Actor::SetLanguage()
~~~~
<!-- END core-patch -->

- `InheritDefaultLayoutDirection()` is the one place that reads the default and runs the walk on a root layer. It has
  two callers: the loop in 3.3 and `SetInheritLayoutDirectionEnabled`.
- The null check is required. A root layer can outlive the Core through a handle, and then
  `ActorLanguageTable::Get()` returns nullptr (C8). Without a Core there is no default to take, so the root layer
  keeps the direction it had. `Actor::SetLanguage` handles the missing table the same way (`actor-impl.cpp:2083-2087`).
- `SetInheritLayoutDirectionEnabled(true)`: a parent is still asked first, exactly as before. Only an actor with no
  parent that is a root layer (`mIsRoot`, C2) takes the default. Any other actor without a parent does nothing, as
  today. `SetInheritLayoutDirectionEnabled` is reached from `Actor::SetLayoutDirection(INHERIT)`
  (`actor-impl.cpp:2052-2055`) and from `INHERIT_LAYOUT_DIRECTION_LEGACY` (`actor-property-handler.cpp:586-590`), so
  both the unified and the legacy "inherit again" paths are covered.
- The function is public because `Internal::Core` calls it (C7). It is not virtual and adds no data member:
  `sizeof(Internal::Actor)` does not change.

### 3.5 Step 4: a new root layer starts with the default

<!-- BEGIN core-patch -->
~~~~diff
--- a/dali/internal/event/actors/layer-impl.cpp
+++ b/dali/internal/event/actors/layer-impl.cpp
@@ -28,10 +28,12 @@
 
 #include <dali/integration-api/string-utils.h>
 
+#include <dali/internal/event/actors/actor-language-table.h>
 #include <dali/internal/event/actors/layer-list.h>
 #include <dali/internal/event/common/event-thread-services.h>
 #include <dali/internal/event/common/property-helper.h>
 #include <dali/internal/event/common/scene-impl.h>
+#include <dali/internal/event/common/thread-local-storage.h>
 
 #include <dali/internal/update/manager/update-manager.h>
 #include <dali/internal/update/nodes/scene-graph-layer.h>
@@ -117,6 +119,9 @@
   // The root actor will not emit a stage connection signal so set the signalled flag here as well
   root->mSceneConnectedSignalled = true;
 
+  // The root actor has no parent to inherit its layout direction from: it starts with the default layout direction
+  root->mLayoutDirection = ThreadLocalStorage::Get().GetActorLanguageTable().GetDefaultLayoutDirection();
+
   // layer-list must be set for the root layer
   root->mLayerList = &layerList;
   layerList.SetRootLayer(&(*root));
~~~~
<!-- END core-patch -->

- The field is assigned directly, like the two fields above it. The root layer has no listener and has not been laid
  out, so no signal and no relayout request is needed, and the walk must not run here (C10).
- `mInheritLayoutDirection` stays true (constructor default, C4), so the getter returns `INHERIT`.
- `ThreadLocalStorage::Get()` cannot fail here: line `:110` of the same function already asserts it (C8). Using the
  reference chain avoids a pointer that static analysis could report as possibly null.
- The default camera, and everything added to the root layer later, inherits the value at `Add` (C9).
- Before the first `SetDefaultLayoutDirection()` the stored value is `LEFT_TO_RIGHT`, which is what the `Actor`
  constructor sets today, so a Core that never receives the call (every existing UTC harness) creates the same
  root layers as before.

### 3.6 Step 8: public docs (needs core-owner approval)

No declaration, value or `@SINCE` tag changes. The docs do not say who sets the default; like the merged
`GetEffectiveLanguage()` doc (`actor.h:2325-2327`, "set by the platform") they only say that the platform sets it.

<!-- BEGIN core-patch -->
~~~~diff
--- a/dali/public-api/actors/actor-enumerations.h
+++ b/dali/public-api/actors/actor-enumerations.h
@@ -102,7 +102,7 @@
 {
   LEFT_TO_RIGHT, ///< Layout direction is from Left to Right direction. @SINCE_1_2.60
   RIGHT_TO_LEFT, ///< Layout direction is from Right to Left direction. @SINCE_1_2.60
-  INHERIT        ///< Layout direction is inherited from the parent. @SINCE_2_5.32
+  INHERIT        ///< Layout direction is inherited from the parent. A root layer, which has no parent, uses the default layout direction. @SINCE_2_5.32
 };
 
 } // namespace LayoutDirection
~~~~
<!-- END core-patch -->

<!-- BEGIN core-patch -->
~~~~diff
--- a/dali/public-api/actors/actor.h
+++ b/dali/public-api/actors/actor.h
@@ -792,6 +792,10 @@
        * @note Set to LayoutDirection::INHERIT to inherit the direction from the parent. Getting this property returns
        *       the direction set on the actor and may be LayoutDirection::INHERIT; use GetEffectiveLayoutDirection()
        *       to get the resolved direction actually used for layout.
+       * @note A root layer has no parent. While it is LayoutDirection::INHERIT, which it is until another value is
+       *       set, it uses the default layout direction. The default layout direction is set by the platform; it is
+       *       LayoutDirection::LEFT_TO_RIGHT until it is set. A root layer set to LayoutDirection::LEFT_TO_RIGHT or
+       *       LayoutDirection::RIGHT_TO_LEFT keeps that direction when the default layout direction changes.
        */
       LAYOUT_DIRECTION,
 
@@ -2257,6 +2261,8 @@
    * @brief Sets the layout direction.
    * @param[in] layoutDirection The layout direction. Set to LayoutDirection::INHERIT to inherit from the parent.
    * @pre The actor has been initialized.
+   * @note A root layer set to LayoutDirection::INHERIT uses the default layout direction.
+   *       See Actor::Property::LAYOUT_DIRECTION.
    * @see GetEffectiveLayoutDirection()
    * @see Actor::Property::LAYOUT_DIRECTION
    * @SINCE_2_5.30
@@ -2265,7 +2271,8 @@
 
   /**
    * @brief Gets the layout direction set on this actor.
-   * @return The layout direction. May be LayoutDirection::INHERIT if the actor inherits from its parent.
+   * @return The layout direction. May be LayoutDirection::INHERIT if the actor inherits from its parent or,
+   *         for a root layer, uses the default layout direction.
    * @note To get the resolved direction actually used for layout (always LEFT_TO_RIGHT or RIGHT_TO_LEFT),
    *       use GetEffectiveLayoutDirection().
    * @pre The actor has been initialized.
@@ -2277,6 +2284,7 @@
   /**
    * @brief Gets the effective layout direction resolved through the inheritance chain.
    * @return The resolved layout direction, always LEFT_TO_RIGHT or RIGHT_TO_LEFT (never INHERIT).
+   * @note A root layer that is LayoutDirection::INHERIT resolves to the default layout direction.
    * @pre The actor has been initialized.
    * @see GetLayoutDirection()
    * @SINCE_2_5.32
@@ -3156,6 +3164,9 @@
    * actor: The actor, or child of the actor, whose layout direction has changed.
    * type: Whether the actor's layout direction property has changed or a parent's.
    *
+   * It is also emitted when the default layout direction changes, on a root layer that is
+   * LayoutDirection::INHERIT and on the actors that inherit their layout direction from it.
+   *
    * @SINCE_1_2.60
    * @return The signal to connect to
    * @pre The Actor has been initialized.
~~~~
<!-- END core-patch -->

The last hunk (`LayoutDirectionChangedSignal`) is not in the brief's list. It is needed: the doc says the signal is
emitted "when the layout direction property of this or a parent actor is changed" (`actor.h:3150`), and after this
change it is also emitted when no property changes (finding F1 in section 12).

### 3.7 Step 6: dali-adaptor

<!-- BEGIN adaptor-patch -->
~~~~diff
--- a/dali/internal/adaptor/common/adaptor-impl.cpp
+++ b/dali/internal/adaptor/common/adaptor-impl.cpp
@@ -702,9 +702,6 @@
   Internal::Adaptor::SceneHolder& windowImpl = Dali::GetImplementation(childWindow);
   windowImpl.SetAdaptor(Get());
 
-  // ChildWindow is set to the layout direction of the default window.
-  windowImpl.GetRootLayer().SetProperty(Dali::Actor::Property::LAYOUT_DIRECTION, mRootLayoutDirection);
-
   // Add the new Window to the container - the order is not important
   {
     Dali::Mutex::ScopedLock lock(mMutex);
@@ -1623,8 +1620,7 @@
   mSocketFactory(),
   mMutex(),
   mThreadMode(threadMode),
-  mEnvironmentOptionsOwned(environmentOptions ? false : true /* If not provided then we own the object */),
-  mRootLayoutDirection(Dali::LayoutDirection::LEFT_TO_RIGHT)
+  mEnvironmentOptionsOwned(environmentOptions ? false : true /* If not provided then we own the object */)
 {
   DALI_ASSERT_ALWAYS(!IsAvailable() && "Cannot create more than one Adaptor per thread");
   mWindows.insert(mWindows.begin(), &Dali::GetImplementation(window));
@@ -1635,12 +1631,8 @@
 
 void Adaptor::SetRootLayoutDirection(std::string locale)
 {
-  mRootLayoutDirection = static_cast<LayoutDirection::Type>(Internal::Adaptor::Locale::GetDirection(std::string(locale)));
-  for(auto& window : mWindows)
-  {
-    Dali::Actor root = window->GetRootLayer();
-    root.SetProperty(Dali::Actor::Property::LAYOUT_DIRECTION, mRootLayoutDirection);
-  }
+  // Core applies it to the root layers that inherit their layout direction, and to the root layers created later.
+  mCore->SetDefaultLayoutDirection(static_cast<LayoutDirection::Type>(Internal::Adaptor::Locale::GetDirection(std::string(locale))));
 }
 
 bool Adaptor::AddIdleEnterer(CallbackBase* callback)
~~~~
<!-- END adaptor-patch -->

<!-- BEGIN adaptor-patch -->
~~~~diff
--- a/dali/internal/adaptor/common/adaptor-impl.h
+++ b/dali/internal/adaptor/common/adaptor-impl.h
@@ -321,7 +321,7 @@
    *
    * Updates the locale.
    * Initializes the FontClient cache.
-   * Changes the root layout direction.
+   * Sets the direction of the locale as the default layout direction of Core.
    * Emits the LocaleChangedSignal.
    * Sets the application language as the default language of Core.
    */
@@ -454,7 +454,8 @@
   void IncreaseSurfaceResizeCounter();
 
   /**
-   * Sets layout direction of root by system language
+   * Sets the direction of the system language as the default layout direction of Core.
+   * The root layers follow it, except those whose layout direction the application has set.
    * @param[in] locale System locale
    */
   void SetRootLayoutDirection(std::string locale);
@@ -804,7 +805,6 @@
   Mutex                                mMutex;                       ///< Mutex
   ThreadMode                           mThreadMode;                  ///< The thread mode
   const bool                           mEnvironmentOptionsOwned : 1; ///< Whether we own the EnvironmentOptions (and thus, need to delete it)
-  Dali::LayoutDirection::Type          mRootLayoutDirection;         ///< LayoutDirection of window
 
   std::unique_ptr<Integration::AddOnManager> mAddOnManager; ///< Pointer to the addon manager
 
~~~~
<!-- END adaptor-patch -->

- `SetRootLayoutDirection` keeps its name, its callers and the expression that computes the direction
  (`adaptor-impl.cpp:1638`); only the target changes. `mCore` is valid at both call sites (A5).
- `AddWindow`: the Scene of the new window is created inside `SetAdaptor` (`:703`), so its root layer already starts
  with the stored default (3.5). When `AddWindow` receives a scene holder whose Scene already exists
  (`SetAdaptor` returns early, `scene-holder-impl.cpp:262-265`), that root layer is a root of this Core and already
  follows the default, or it was set by its owner and is kept.
- Timing (A2). The default window's root layer is created in `Initialize` with `LEFT_TO_RIGHT`. `Start` ->
  `SetupSystemInformation` -> `SetRootLayoutDirection` then applies the system direction to it and to any window
  added before `Start`. Windows added later start with the system direction. `SetupSystemInformation` still returns
  early when the system settings are missing or the locale is empty (`:423-438`); the default then stays
  `LEFT_TO_RIGHT`, as `mRootLayoutDirection` did.
- `mRootLayoutDirection` is not needed: after the change nothing reads it (the two readers were the two writes), and
  a second copy of a value that Core owns could only drift.
- `LocaleContext::GetDirection()`'s doc says it "uses the same direction policy as RootLayer"
  (`dali/integration-api/adaptor-framework/locale-context.h:76-77`); this stays true and is not edited.

### 3.8 Behaviour summary

| Case | Before | After |
|---|---|---|
| Application never sets the root direction; system direction changes | root layer and inheriting actors change; root getter returns `LEFT_TO_RIGHT` / `RIGHT_TO_LEFT` | same effective directions and signals; root getter returns `INHERIT` |
| Application sets `RIGHT_TO_LEFT` on a root layer; system language changes | overwritten by the next `UpdateLocale`; a value set before `Start` is overwritten by `Start` | kept |
| Application sets a root layer back to `INHERIT` | keeps the last effective direction; the next adaptor write makes it "set" again | takes the default at once and follows later changes |
| New window | adaptor writes the direction (root becomes "set") | root layer starts with the default, stays `INHERIT` |
| System language changes, direction unchanged | no-op: the property setter ignores an unchanged value (C5) | no-op: early return |
| `SetDefaultLayoutDirection(INHERIT)` | - | ignored, error log |
| Core that never receives the call (UTC harness) | root `INHERIT` + `LEFT_TO_RIGHT` | same; only a root layer set and then set back to `INHERIT` differs: it returns to `LEFT_TO_RIGHT` |
| Actor or layer without a parent, not a root layer, set to `INHERIT` | keeps its direction | same |
| Root layer set to `INHERIT` after the Core is destroyed | keeps its direction | same |

## 4. Root layers, scenes and how Core tracks them

Required by the brief as its own item; the evidence is C1 to C3.

- Root layer creation: one function, `Layer::NewRoot`; one caller, `Scene::Initialize`. Step 4 changes `NewRoot`, so
  every root layer that can exist starts with the default.
- Scene creation: `Integration::Scene::New` -> `Internal::Scene::New` -> `Scene::Initialize`, which registers the
  scene with `Core::AddScene` before creating the root layer. In dali-adaptor the only caller is
  `SceneHolder::SetAdaptor` (A3); in the core UTC harness it is `TestApplication::CreateScene`
  (`automated-tests/src/dali/dali-test-suite-utils/test-application.cpp:78-90`) and tests that create extra scenes.
- Removal: `Scene::Discard` -> `Core::RemoveScene`; `Core::~Core` clears the list. A discarded scene is not visited by
  later calls; its root layer, if an application still holds it, keeps its last direction and still takes the default
  when set back to `INHERIT` while the Core runs.
- The loop in `Core::SetDefaultLayoutDirection` covers all registered scenes, and a scene registered later gets the
  value in `NewRoot`. There is no window in which a registered scene has no root layer while a callback can run (C3).

## 5. Impact analysis

### 5.1 dali-core UTCs

- No existing UTC reads or writes the layout direction of a root layer.
  `grep -rn "GetRootLayer()" automated-tests | grep -i "LAYOUT_DIRECTION\|LayoutDirection"` returns nothing, and all
  uses of `LAYOUT_DIRECTION` / `LayoutDirection` in `automated-tests/src` are in `utc-Dali-Actor.cpp`
  (`:11489-11578`, `:11580-11628`, `:11650-11678`, `:17893-17911`, `:18031-18046`; all on plain actors),
  `utc-Dali-ActorLanguage.cpp` (`:335-362`, `:1268-1308`; a parent and a child), `utc-Dali-CameraActor.cpp:1442-1444`
  (property table) and `utc-Dali-Animation.cpp:14569`.
- These tests rely on the scene root being `LEFT_TO_RIGHT`. The harness never calls the new API
  (`test-application.cpp:48-97`), so the default stays `LEFT_TO_RIGHT` and the root layers are created as before.
- `UtcDaliActorLayoutDirectionProperty` sets `INHERIT` on an actor without a parent and expects it to keep its
  direction until it is added (`utc-Dali-Actor.cpp:11534-11537`). That actor is not a root layer, so the behaviour is
  unchanged.
- No existing UTC changes.

### 5.2 dali-adaptor UTCs

None touch a root direction, and none can run `Adaptor::SetRootLayoutDirection` or `AddWindow` (A6). No UTC is added
or changed; the one executable line the adaptor commit adds is not reachable from the adaptor suites, like the two
`SetDefaultLanguage` lines of the previous commit (`adaptor-impl.cpp:354`, `:1592`).

### 5.3 dali-ui code

- Readers of a root direction read the EFFECTIVE direction only:
  `[U] dali-ui-foundation/internal/text/controller/text-controller-impl.cpp:749`,
  `dali-ui-foundation/integration-api/label-impl.cpp:4107`, `input-field-impl.cpp:2004`, `input-editor-impl.cpp:2035`.
  The effective value does not change for an application that does not set the root direction.
- The only code that tests the SET direction against `INHERIT` looks at View children, not at a root layer:
  `dali-ui-foundation/internal/views/view/view-data-impl.cpp:6478` (the only hit of `LayoutDirection::INHERIT` in
  `dali-ui-foundation` and `dali-ui-components` besides its header comment).
- dali-ui's direction handling hooks `LayoutDirectionChangedSignal` on views and intercepts the property write on
  views (`view-data-impl.cpp:4538-4540`). The walk still emits the signal on every actor whose direction changes, so
  views below an inheriting root layer are notified as today.
- No production code writes a root direction. The only write is a UTC helper that sets `LEFT_TO_RIGHT` or
  `RIGHT_TO_LEFT` explicitly (`automated-tests/src/dali-ui-foundation-internal/utc-Dali-TextLayoutDirection-internal.cpp:147-154`);
  it stays valid. Its comment describes the old adaptor mechanism; the effect it reproduces is unchanged.
- The dali-ui test adaptor stub does not write root directions (`grep` over
  `automated-tests/src/dali-test-suite-utils` finds `LayoutDirection` only in the text abstraction stub).
- No dali-ui change.

Also checked, although outside the brief: dali-toolkit reads only the effective root direction
(`dali-toolkit/internal/controls/text-controls/text-label-impl.cpp:1278`, `text-field-impl.cpp:1196`,
`text-editor-impl.cpp:1355`, `dali-toolkit/internal/text/controller/text-controller-impl.cpp:628`).
The NUI (TizenFX) sources are not on this machine, so NUI readers were not checked; through the legacy properties a
root layer's `layoutDirectionLegacy` is the effective value (`actor-property-handler.cpp:1514-1518`, unchanged) and
`inheritLayoutDirectionLegacy` becomes true for a root layer that the application did not set (it was false after the
adaptor's write).

### 5.4 dali-ui wiki and docs

- No sentence in `wiki/` (EN and kr) or `docs/` describes the layout direction of a window or root layer, or says
  that the adaptor writes it (`grep -rn -i "root layer\|rootlayer\|GetRootLayer"` combined with direction words
  returns nothing).
- The only related sentences are the four wiki lines "`LOCALE`: Based on system locale" / "system locale 기준"
  (`wiki/Text.md:90`, `wiki/Text-(kr).md:90`, `wiki/Localization-&-Multilingual-UI.md:473`,
  `wiki/Localization-&-Multilingual-UI-(kr).md:471`) and the matching header docs
  (`dali-ui-foundation/public-api/text/text-enumerations.h:103`, `configuration/ui-config.h:923-924`,
  `views/text-controls/label.h:619-620`, `input-field.h:879`, `input-editor.h:903`). They do not become wrong for an
  application that does not set the root direction. See finding F5 for the case where it does. No wiki or doc change.

### 5.5 dali-core and dali-adaptor docs

No file under `[C] docs`, `[C] doc`, `[A] docs` mentions a layout direction. The design document is handled in 7.3.

## 6. Tests

### 6.1 How the harness is used

- `TestApplication` creates the Core, one Scene, and initialises (`test-application.cpp:48-97`). Tests call the new
  API through `application.GetCore()` (`test-application.h:66`).
- An extra scene is created as in `utc-Dali-Scene.cpp:871-921` and `utc-Dali-ActorLanguage.cpp:820-873`:
  a `TestRenderSurface`, a `Graphics::RenderTargetCreateInfo` and `Dali::Integration::Scene::New`. Like those tests,
  the new tests let the Core process a new scene (`SendNotification()` + `Render(0)`) before going on, and delete the
  surface at the end.
- "Before any Scene exists" uses the constructor with `initialize = false` followed by `CreateCore()`, the call,
  `CreateScene()` and `InitializeCore()`, as `UtcDaliCoreChangeGraphicsController` does (`utc-Dali-Core.cpp:115-146`).
- Test discovery: the build scripts take every `int Name(void)` at column 0 of the files listed in `TC_SOURCES`
  (`automated-tests/scripts/retriever.sh`), so the helpers are in an unnamed namespace and do not have that shape.

### 6.2 New file `automated-tests/src/dali/utc-Dali-DefaultLayoutDirection.cpp`

A dedicated file, registered in `TC_SOURCES`, following `utc-Dali-ActorLanguage.cpp` from the previous commit (which
also holds `UtcDaliCoreSetDefaultLanguageP`). Alternatives are in section 8.

| Test case | Asserts |
|---|---|
| `UtcDaliCoreSetDefaultLayoutDirectionP` | Before any call two root layers return `INHERIT` and resolve to `LEFT_TO_RIGHT`. After `RIGHT_TO_LEFT` the root layers of both scenes and their inheriting children resolve to `RIGHT_TO_LEFT`; a child with a set direction and its child keep `LEFT_TO_RIGHT`. The root getters still return `INHERIT` (`GetLayoutDirection()`, property `LAYOUT_DIRECTION`, legacy inherit flag true) and the legacy direction property returns the resolved value. Back to `LEFT_TO_RIGHT` all follow. |
| `UtcDaliCoreSetDefaultLayoutDirectionExplicitRootLayerP` | A root layer set with `SetLayoutDirection()` (to the value it already uses) and another set through the property keep their direction, and so does a child, while the other root layer follows. |
| `UtcDaliCoreSetDefaultLayoutDirectionLegacyPropertiesP` | The legacy direction property makes a root layer stop following; the legacy inherit flag set to true makes it take the default; set to false it keeps the current direction as a set value. |
| `UtcDaliCoreSetDefaultLayoutDirectionRootLayerLanguageP` | A root layer with an explicit language follows the default layout direction unless its direction was set; the default language and the root languages change no direction. |
| `UtcDaliCoreSetDefaultLayoutDirectionSignalP` | `LayoutDirectionChangedSignal` is emitted on the inheriting root layer and then on its inheriting child, with the new direction; not on a root layer whose direction was set, nor on its child; not when the same value is set again. |
| `UtcDaliCoreSetDefaultLayoutDirectionInheritN` | `INHERIT` is ignored: no signal, the root layer keeps its direction, and a scene created afterwards still starts with the previous default. |
| `UtcDaliCoreSetDefaultLayoutDirectionNewSceneP` | The root layer of a scene created after the call returns `INHERIT` and resolves to the default; the scene's default camera and a child added later inherit it; the new root layer follows the next change. |
| `UtcDaliCoreSetDefaultLayoutDirectionBeforeSceneP` | A value set before any scene exists is the direction of the first root layer. |
| `UtcDaliCoreSetDefaultLayoutDirectionCallbackP` | A callback of the first root layer creates a scene, discards another one and sets the direction of a root layer that has not been visited yet: nothing breaks, that root layer keeps the direction set in the callback, and the scene created in the callback starts with the new default. |
| `UtcDaliActorSetLayoutDirectionInheritRootLayerP` | A root layer set and then set back to `INHERIT` takes `LEFT_TO_RIGHT` before any call (the default before the first call) and the current default after a call, with its child; the signal is emitted on the root layer and the child; the root layer follows the next change again. |
| `UtcDaliActorSetLayoutDirectionInheritWithoutParentP` | An actor and a layer without a parent do not start with the default, keep their direction when set back to `INHERIT`, are not reached by a change, and inherit from the root layer when added. |
| `UtcDaliActorSetLayoutDirectionInheritRootLayerAfterCoreDestroyedP` | A root layer that outlives the Core can be set to `INHERIT`; it keeps its direction. |

<!-- BEGIN core-newfile-utc -->
~~~~cpp
/*
 * Copyright (c) 2026 Samsung Electronics Co., Ltd.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *
 */

#include <dali-test-suite-utils.h>
#include <dali/devel-api/actors/actor-devel.h>
#include <dali/integration-api/core.h>
#include <dali/integration-api/scene.h>
#include <dali/public-api/dali-core.h>

#include <vector>

// Internal headers are allowed here
#include "test-render-surface.h"

//& set: DaliDefaultLayoutDirection

using namespace Dali;

void utc_dali_default_layout_direction_startup(void)
{
  test_return_value = TET_UNDEF;
}

void utc_dali_default_layout_direction_cleanup(void)
{
  test_return_value = TET_PASS;
}

namespace
{
struct DirectionRecord
{
  Actor                 actor;     ///< The actor whose LayoutDirectionChangedSignal was emitted
  LayoutDirection::Type direction; ///< The direction passed to the callback
};

/**
 * Functor that records the emissions of LayoutDirectionChangedSignal.
 */
struct DirectionRecorder
{
  explicit DirectionRecorder(std::vector<DirectionRecord>& records)
  : mRecords(records)
  {
  }

  void operator()(Actor changedActor, LayoutDirection::Type changedDirection)
  {
    mRecords.push_back({changedActor, changedDirection});
  }

  std::vector<DirectionRecord>& mRecords;
};

/**
 * Creates a scene on a new surface. The test deletes the surface at its end.
 * Call ProcessNewScenes() afterwards, except from a signal callback.
 */
Dali::Integration::Scene CreateSceneWithSurface(TestRenderSurface*& surface)
{
  surface = new TestRenderSurface(Dali::PositionSize(0, 0, 480, 800));
  Graphics::RenderTargetCreateInfo rtInfo{};
  rtInfo.SetExtent({480u, 800u});
  rtInfo.SetSurface(surface);
  return Dali::Integration::Scene::New(rtInfo, Size(480.0f, 800.0f));
}

/**
 * Lets Core process the scenes created or discarded by the test.
 */
void ProcessNewScenes(TestApplication& application)
{
  application.SendNotification();
  application.Render(0);
}

} // namespace

int UtcDaliCoreSetDefaultLayoutDirectionP(void)
{
  TestApplication application;
  tet_infoline("Testing Dali::Integration::Core::SetDefaultLayoutDirection on the root layers of all scenes");

  TestRenderSurface*       surface = nullptr;
  Dali::Integration::Scene scene   = CreateSceneWithSurface(surface);
  ProcessNewScenes(application);

  Layer firstRoot  = application.GetScene().GetRootLayer();
  Layer secondRoot = scene.GetRootLayer();

  Actor child         = Actor::New();
  Actor explicitChild = Actor::New();
  Actor grandChild    = Actor::New();
  Actor secondChild   = Actor::New();
  firstRoot.Add(child);
  firstRoot.Add(explicitChild);
  explicitChild.Add(grandChild);
  explicitChild.SetLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  secondRoot.Add(secondChild);

  // The default layout direction is LEFT_TO_RIGHT before the first call, and the root layers inherit
  DALI_TEST_EQUALS(firstRoot.GetLayoutDirection(), LayoutDirection::INHERIT, TEST_LOCATION);
  DALI_TEST_EQUALS(secondRoot.GetLayoutDirection(), LayoutDirection::INHERIT, TEST_LOCATION);
  DALI_TEST_EQUALS(firstRoot.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(secondRoot.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);

  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);

  // The root layer of every scene uses it, and so do the actors that inherit from the root layers
  DALI_TEST_EQUALS(firstRoot.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(secondRoot.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(child.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(secondChild.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);

  // An actor whose layout direction has been set keeps it, and so does its subtree
  DALI_TEST_EQUALS(explicitChild.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(grandChild.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);

  // The root layers still inherit, so the layout direction set on them is INHERIT
  DALI_TEST_EQUALS(firstRoot.GetLayoutDirection(), LayoutDirection::INHERIT, TEST_LOCATION);
  DALI_TEST_EQUALS(firstRoot.GetProperty<int>(Actor::Property::LAYOUT_DIRECTION), static_cast<int>(LayoutDirection::INHERIT), TEST_LOCATION);
  DALI_TEST_EQUALS(firstRoot.GetProperty<bool>(DevelActor::Property::INHERIT_LAYOUT_DIRECTION_LEGACY), true, TEST_LOCATION);
  DALI_TEST_EQUALS(firstRoot.GetProperty<int>(DevelActor::Property::LAYOUT_DIRECTION_LEGACY), static_cast<int>(LayoutDirection::RIGHT_TO_LEFT), TEST_LOCATION);

  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);

  DALI_TEST_EQUALS(firstRoot.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(secondRoot.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(child.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(secondChild.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);

  delete surface;
  END_TEST;
}

int UtcDaliCoreSetDefaultLayoutDirectionExplicitRootLayerP(void)
{
  TestApplication application;
  tet_infoline("Testing that the default layout direction does not change a root layer whose layout direction has been set");

  TestRenderSurface*       surface = nullptr;
  Dali::Integration::Scene scene   = CreateSceneWithSurface(surface);
  ProcessNewScenes(application);

  Layer firstRoot  = application.GetScene().GetRootLayer();
  Layer secondRoot = scene.GetRootLayer();
  Actor child      = Actor::New();
  firstRoot.Add(child);

  // Setting the direction that the root layer already uses is enough: the root layer no longer inherits
  firstRoot.SetLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  DALI_TEST_EQUALS(firstRoot.GetLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);

  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);

  DALI_TEST_EQUALS(firstRoot.GetLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(firstRoot.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(child.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(secondRoot.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);

  // A root layer set through the property is not changed either
  secondRoot.SetProperty(Actor::Property::LAYOUT_DIRECTION, LayoutDirection::RIGHT_TO_LEFT);
  DALI_TEST_EQUALS(secondRoot.GetLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);

  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);

  DALI_TEST_EQUALS(secondRoot.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(firstRoot.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);

  delete surface;
  END_TEST;
}

int UtcDaliCoreSetDefaultLayoutDirectionLegacyPropertiesP(void)
{
  TestApplication application;
  tet_infoline("Testing the default layout direction with the legacy layout direction properties of a root layer");

  Layer rootLayer = application.GetScene().GetRootLayer();

  // The legacy direction property sets the direction, so the root layer no longer inherits
  rootLayer.SetProperty(DevelActor::Property::LAYOUT_DIRECTION_LEGACY, LayoutDirection::LEFT_TO_RIGHT);
  DALI_TEST_EQUALS(rootLayer.GetProperty<bool>(DevelActor::Property::INHERIT_LAYOUT_DIRECTION_LEGACY), false, TEST_LOCATION);

  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  DALI_TEST_EQUALS(rootLayer.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);

  // The legacy inherit flag makes the root layer use the default layout direction again
  rootLayer.SetProperty(DevelActor::Property::INHERIT_LAYOUT_DIRECTION_LEGACY, true);
  DALI_TEST_EQUALS(rootLayer.GetLayoutDirection(), LayoutDirection::INHERIT, TEST_LOCATION);
  DALI_TEST_EQUALS(rootLayer.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(rootLayer.GetProperty<int>(DevelActor::Property::LAYOUT_DIRECTION_LEGACY), static_cast<int>(LayoutDirection::RIGHT_TO_LEFT), TEST_LOCATION);

  // Clearing the flag keeps the current direction as the direction set on the root layer
  rootLayer.SetProperty(DevelActor::Property::INHERIT_LAYOUT_DIRECTION_LEGACY, false);
  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  DALI_TEST_EQUALS(rootLayer.GetLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(rootLayer.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);

  END_TEST;
}

int UtcDaliCoreSetDefaultLayoutDirectionRootLayerLanguageP(void)
{
  TestApplication application;
  tet_infoline("Testing that the default layout direction is applied to root layers regardless of their language");

  application.GetCore().SetDefaultLanguage("ko_KR");

  TestRenderSurface*       surface = nullptr;
  Dali::Integration::Scene scene   = CreateSceneWithSurface(surface);
  ProcessNewScenes(application);

  Layer inheritingRoot = application.GetScene().GetRootLayer();
  Layer explicitRoot   = scene.GetRootLayer();
  inheritingRoot.SetLanguage("ar_EG");
  explicitRoot.SetLanguage("ar_EG");
  explicitRoot.SetLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);

  // The language of a root layer does not set its layout direction
  DALI_TEST_EQUALS(inheritingRoot.GetLayoutDirection(), LayoutDirection::INHERIT, TEST_LOCATION);
  DALI_TEST_EQUALS(inheritingRoot.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);

  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);

  // A root layer that has a language follows the default layout direction, unless its layout direction has been set
  DALI_TEST_EQUALS(inheritingRoot.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(explicitRoot.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);

  // The default language and the languages of the root layers change no layout direction
  application.GetCore().SetDefaultLanguage("en_US");
  inheritingRoot.SetLanguage(Actor::INHERIT_LANGUAGE);
  explicitRoot.SetLanguage(Actor::INHERIT_LANGUAGE);
  DALI_TEST_EQUALS(inheritingRoot.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(explicitRoot.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);

  delete surface;
  END_TEST;
}

int UtcDaliCoreSetDefaultLayoutDirectionSignalP(void)
{
  TestApplication application;
  tet_infoline("Testing Dali::Actor::LayoutDirectionChangedSignal when the default layout direction changes");

  TestRenderSurface*       surface = nullptr;
  Dali::Integration::Scene scene   = CreateSceneWithSurface(surface);
  ProcessNewScenes(application);

  Layer inheritingRoot  = application.GetScene().GetRootLayer();
  Layer explicitRoot    = scene.GetRootLayer();
  Actor inheritingChild = Actor::New();
  Actor explicitChild   = Actor::New();
  inheritingRoot.Add(inheritingChild);
  explicitRoot.Add(explicitChild);
  explicitRoot.SetLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);

  std::vector<DirectionRecord> records;
  inheritingRoot.LayoutDirectionChangedSignal().Connect(&application, DirectionRecorder(records));
  inheritingChild.LayoutDirectionChangedSignal().Connect(&application, DirectionRecorder(records));
  explicitRoot.LayoutDirectionChangedSignal().Connect(&application, DirectionRecorder(records));
  explicitChild.LayoutDirectionChangedSignal().Connect(&application, DirectionRecorder(records));

  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);

  // The root layer that inherits is notified, then the actor that inherits from it.
  // The root layer whose layout direction has been set is not notified, nor is its child.
  DALI_TEST_EQUALS(records.size(), 2u, TEST_LOCATION);
  DALI_TEST_CHECK(records[0].actor == inheritingRoot);
  DALI_TEST_EQUALS(records[0].direction, LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_CHECK(records[1].actor == inheritingChild);
  DALI_TEST_EQUALS(records[1].direction, LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);

  // The same value is not notified again
  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  DALI_TEST_EQUALS(records.size(), 2u, TEST_LOCATION);

  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  DALI_TEST_EQUALS(records.size(), 4u, TEST_LOCATION);
  DALI_TEST_CHECK(records[2].actor == inheritingRoot);
  DALI_TEST_EQUALS(records[2].direction, LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_CHECK(records[3].actor == inheritingChild);
  DALI_TEST_EQUALS(records[3].direction, LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);

  records.clear();
  delete surface;
  END_TEST;
}

int UtcDaliCoreSetDefaultLayoutDirectionInheritN(void)
{
  TestApplication application;
  tet_infoline("Testing that Dali::Integration::Core::SetDefaultLayoutDirection ignores LayoutDirection::INHERIT");

  Layer rootLayer = application.GetScene().GetRootLayer();
  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);

  std::vector<DirectionRecord> records;
  rootLayer.LayoutDirectionChangedSignal().Connect(&application, DirectionRecorder(records));

  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::INHERIT);

  DALI_TEST_EQUALS(records.size(), 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(rootLayer.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);

  // The default layout direction is unchanged: the root layer of a new scene starts with it
  TestRenderSurface*       surface = nullptr;
  Dali::Integration::Scene scene   = CreateSceneWithSurface(surface);
  ProcessNewScenes(application);
  DALI_TEST_EQUALS(scene.GetRootLayer().GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);

  records.clear();
  delete surface;
  END_TEST;
}

int UtcDaliCoreSetDefaultLayoutDirectionNewSceneP(void)
{
  TestApplication application;
  tet_infoline("Testing that the root layer of a new scene starts with the default layout direction");

  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);

  TestRenderSurface*       surface   = nullptr;
  Dali::Integration::Scene scene     = CreateSceneWithSurface(surface);
  Layer                    rootLayer = scene.GetRootLayer();
  ProcessNewScenes(application);

  DALI_TEST_EQUALS(rootLayer.GetLayoutDirection(), LayoutDirection::INHERIT, TEST_LOCATION);
  DALI_TEST_EQUALS(rootLayer.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);

  // The default camera, which the scene adds to the root layer, inherits it
  CameraActor camera = scene.GetRenderTaskList().GetTask(0u).GetCameraActor();
  DALI_TEST_EQUALS(camera.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);

  Actor child = Actor::New();
  scene.Add(child);
  DALI_TEST_EQUALS(child.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);

  // The new root layer follows the next change
  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  DALI_TEST_EQUALS(rootLayer.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(camera.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(child.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);

  delete surface;
  END_TEST;
}

int UtcDaliCoreSetDefaultLayoutDirectionBeforeSceneP(void)
{
  TestApplication application(
    TestApplication::DEFAULT_SURFACE_WIDTH,
    TestApplication::DEFAULT_SURFACE_HEIGHT,
    TestApplication::DEFAULT_HORIZONTAL_DPI,
    TestApplication::DEFAULT_VERTICAL_DPI,
    false, // Skip Initialize()
    false);
  tet_infoline("Testing Dali::Integration::Core::SetDefaultLayoutDirection before a scene is created");

  application.CreateCore();
  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);

  application.CreateScene();
  application.InitializeCore();

  Layer rootLayer = application.GetScene().GetRootLayer();
  DALI_TEST_EQUALS(rootLayer.GetLayoutDirection(), LayoutDirection::INHERIT, TEST_LOCATION);
  DALI_TEST_EQUALS(rootLayer.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);

  END_TEST;
}

int UtcDaliCoreSetDefaultLayoutDirectionCallbackP(void)
{
  TestApplication application;
  tet_infoline("Testing that a callback of Dali::Actor::LayoutDirectionChangedSignal can create a scene, discard a scene and set the layout direction of a root layer");

  TestRenderSurface*       secondSurface = nullptr;
  TestRenderSurface*       thirdSurface  = nullptr;
  TestRenderSurface*       newSurface    = nullptr;
  Dali::Integration::Scene secondScene   = CreateSceneWithSurface(secondSurface);
  Dali::Integration::Scene thirdScene    = CreateSceneWithSurface(thirdSurface);
  Dali::Integration::Scene newScene;
  ProcessNewScenes(application);

  Layer firstRoot  = application.GetScene().GetRootLayer();
  Layer secondRoot = secondScene.GetRootLayer();

  bool called   = false;
  auto callback = [&](Actor, LayoutDirection::Type)
  {
    if(called)
    {
      return;
    }
    called = true;

    // The scenes of Core change while the default layout direction is applied to the root layers
    newScene = CreateSceneWithSurface(newSurface);
    thirdScene.RemoveSceneObject();
    thirdScene.Discard();

    // The second root layer has not been reached yet: it keeps the direction set here
    secondRoot.SetLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  };
  firstRoot.LayoutDirectionChangedSignal().Connect(&application, callback);

  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);

  DALI_TEST_CHECK(called);
  DALI_TEST_EQUALS(firstRoot.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(secondRoot.GetLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(secondRoot.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);

  // The scene created in the callback starts with the new default layout direction
  DALI_TEST_CHECK(newScene);
  DALI_TEST_EQUALS(newScene.GetRootLayer().GetLayoutDirection(), LayoutDirection::INHERIT, TEST_LOCATION);
  DALI_TEST_EQUALS(newScene.GetRootLayer().GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);

  // Release the discarded scene, and let Core process it and the scene created in the callback
  thirdScene.Reset();
  ProcessNewScenes(application);

  delete secondSurface;
  delete thirdSurface;
  delete newSurface;
  END_TEST;
}

int UtcDaliActorSetLayoutDirectionInheritRootLayerP(void)
{
  TestApplication application;
  tet_infoline("Testing that a root layer set back to LayoutDirection::INHERIT uses the default layout direction");

  Layer rootLayer = application.GetScene().GetRootLayer();
  Actor child     = Actor::New();
  rootLayer.Add(child);

  // The default layout direction is LEFT_TO_RIGHT before the first SetDefaultLayoutDirection()
  rootLayer.SetLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  DALI_TEST_EQUALS(child.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);

  rootLayer.SetLayoutDirection(LayoutDirection::INHERIT);
  DALI_TEST_EQUALS(rootLayer.GetLayoutDirection(), LayoutDirection::INHERIT, TEST_LOCATION);
  DALI_TEST_EQUALS(rootLayer.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(child.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);

  // While its layout direction is set, the root layer does not follow the default layout direction
  rootLayer.SetLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  DALI_TEST_EQUALS(rootLayer.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);

  std::vector<DirectionRecord> records;
  rootLayer.LayoutDirectionChangedSignal().Connect(&application, DirectionRecorder(records));
  child.LayoutDirectionChangedSignal().Connect(&application, DirectionRecorder(records));

  // Set back to INHERIT, the root layer takes the current default layout direction
  rootLayer.SetProperty(Actor::Property::LAYOUT_DIRECTION, LayoutDirection::INHERIT);
  DALI_TEST_EQUALS(rootLayer.GetLayoutDirection(), LayoutDirection::INHERIT, TEST_LOCATION);
  DALI_TEST_EQUALS(rootLayer.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(child.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(records.size(), 2u, TEST_LOCATION);
  DALI_TEST_CHECK(records[0].actor == rootLayer);
  DALI_TEST_EQUALS(records[0].direction, LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_CHECK(records[1].actor == child);
  DALI_TEST_EQUALS(records[1].direction, LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);

  // and follows the next change
  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  DALI_TEST_EQUALS(rootLayer.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(child.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(records.size(), 4u, TEST_LOCATION);

  records.clear();
  END_TEST;
}

int UtcDaliActorSetLayoutDirectionInheritWithoutParentP(void)
{
  TestApplication application;
  tet_infoline("Testing that an actor without a parent does not use the default layout direction unless it is a root layer");

  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);

  // A new actor and a new layer do not start with the default layout direction
  Actor actor = Actor::New();
  Layer layer = Layer::New();
  DALI_TEST_EQUALS(actor.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(layer.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);

  // Set back to INHERIT without a parent, they keep the direction they had
  actor.SetLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  layer.SetLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  actor.SetLayoutDirection(LayoutDirection::INHERIT);
  layer.SetLayoutDirection(LayoutDirection::INHERIT);
  DALI_TEST_EQUALS(actor.GetLayoutDirection(), LayoutDirection::INHERIT, TEST_LOCATION);
  DALI_TEST_EQUALS(actor.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(layer.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);

  // A change of the default layout direction does not reach them
  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  DALI_TEST_EQUALS(actor.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(layer.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);

  // They inherit from the root layer when they are added to the scene
  application.GetScene().Add(actor);
  application.GetScene().Add(layer);
  DALI_TEST_EQUALS(actor.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(layer.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);

  END_TEST;
}

int UtcDaliActorSetLayoutDirectionInheritRootLayerAfterCoreDestroyedP(void)
{
  tet_infoline("Testing LayoutDirection::INHERIT on a root layer that outlives Core");

  Layer rootLayer;
  {
    TestApplication application;
    application.GetCore().SetDefaultLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);

    rootLayer = application.GetScene().GetRootLayer();
    rootLayer.SetLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  }

  // Without Core there is no default layout direction: the root layer keeps the direction it had
  rootLayer.SetLayoutDirection(LayoutDirection::INHERIT);
  DALI_TEST_EQUALS(rootLayer.GetLayoutDirection(), LayoutDirection::INHERIT, TEST_LOCATION);
  DALI_TEST_EQUALS(rootLayer.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);

  rootLayer.Reset();
  END_TEST;
}
~~~~
<!-- END core-newfile-utc -->

<!-- BEGIN core-patch -->
~~~~diff
--- a/automated-tests/src/dali/CMakeLists.txt
+++ b/automated-tests/src/dali/CMakeLists.txt
@@ -30,6 +30,7 @@
         utc-Dali-Core.cpp
         utc-Dali-CustomActor.cpp
         utc-Dali-DecoratedVisualRenderer.cpp
+        utc-Dali-DefaultLayoutDirection.cpp
         utc-Dali-Degree.cpp
         utc-Dali-DistanceField.cpp
         utc-Dali-DrawableActor.cpp
~~~~
<!-- END core-patch -->

### 6.3 Internal test, appended to `automated-tests/src/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp`

`UtcDaliInternalActorLanguageTableDefaultLayoutDirectionP`: the table returns `LEFT_TO_RIGHT` before any call, the
value after a call, the same value after `INHERIT` (never stored), and the same value after a default language
change. It pins the storage location that the user decided.

<!-- BEGIN core-patch -->
~~~~diff
--- a/automated-tests/src/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp
+++ b/automated-tests/src/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp
@@ -239,3 +239,28 @@
 
   END_TEST;
 }
+
+int UtcDaliInternalActorLanguageTableDefaultLayoutDirectionP(void)
+{
+  TestApplication application;
+  tet_infoline("Testing the default layout direction of the actor language table");
+
+  Internal::ActorLanguageTable* table = Internal::ActorLanguageTable::Get();
+  DALI_TEST_CHECK(table != nullptr);
+
+  // LEFT_TO_RIGHT before the first Core::SetDefaultLayoutDirection()
+  DALI_TEST_EQUALS(table->GetDefaultLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
+
+  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
+  DALI_TEST_EQUALS(table->GetDefaultLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
+
+  // LayoutDirection::INHERIT is never stored
+  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::INHERIT);
+  DALI_TEST_EQUALS(table->GetDefaultLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
+
+  // The default language does not change it
+  application.GetCore().SetDefaultLanguage("ko_KR");
+  DALI_TEST_EQUALS(table->GetDefaultLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
+
+  END_TEST;
+}
~~~~
<!-- END core-patch -->

### 6.4 Why each new test should pass (not run; reasoning only)

- Every added library line is executed by these tests: the forwarding function, the guard (`InheritN`, internal
  test), the early return (`SignalP`), the loop, both branches of `SetInheritLayoutDirectionEnabled`
  (`InheritRootLayerP`; the parent branch is covered by existing tests), `InheritDefaultLayoutDirection` with and
  without a table (`AfterCoreDestroyedP`), and the `NewRoot` assignment (every test).
- Paths used by the assertions:
  - A root layer is created with `mInheritLayoutDirection == true` (C4), so `GetLayoutDirection()` returns `INHERIT`
    (`actor-impl.h:2277-2280`) and the property getters return `INHERIT` / true / the resolved value
    (`actor-property-handler.cpp:1507-1524`).
  - `root.SetLayoutDirection(LEFT_TO_RIGHT)` on an inheriting root layer does set it: the property setter compares
    with the set value `INHERIT` (C5).
  - `SetProperty(LAYOUT_DIRECTION_LEGACY, LEFT_TO_RIGHT)` clears the inherit bit even though the value is unchanged
    (`actor-property-handler.cpp:576-577`).
  - The signal order root, then child, is the walk order (C6); the scene's default camera is also a child but has no
    connection.
  - The default camera inherits at `Add` after `NewRoot` (C9), which is what `NewSceneP` checks.
- The two tests with the highest first-run risk, and why they are expected to hold:
  - `CallbackP`. Creating a scene from a signal callback has a precedent
    (`UtcDaliSceneCreateNewSceneDuringCoreEventProcessing`, `utc-Dali-Scene.cpp:923`). The discarded scene was
    processed by one update before the call (as in `UtcDaliSceneDiscard`), it is kept alive by the copy and by the
    test's handle, and its root layer, which receives a relayout request from the walk, is removed from the relayout
    controller's list when it is destroyed (`relayout-controller-impl.cpp:423-426`, through
    `Layer::~Layer` -> `UnregisterObject`, `layer-impl.cpp:143-155`). The lambda is connected with the application as
    tracker, like `utc-Dali-ActorLanguage.cpp:348-351`, and runs once.
  - `AfterCoreDestroyedP`. The same shape as `UtcDaliActorLanguageAfterCoreDestroyedP`
    (`utc-Dali-ActorLanguage.cpp:1400-1440`) with a root layer: `Scene::~Scene` runs after the Core and releases its
    reference (`scene-impl.cpp:93-99`); `Object::SetProperty` of a default property does not use the Core
    (`object-impl.cpp:399-409`, `:505-515`); `Layer::~Layer` and `Actor::~Actor` skip their Core work when no Core
    runs (`layer-impl.cpp:145-154`, `actor-impl.cpp:1664`).

## 7. Documents

### 7.1 Core docs

Integration doc (new), internal docs (`ActorLanguageTable` class doc, the `Actor` docs, the
`mActorLanguageTable` comment) and public docs are in the diffs of section 3. Proposed public sentences, for the
core owner:

| Place | Sentence added |
|---|---|
| `LayoutDirection::INHERIT` | "A root layer, which has no parent, uses the default layout direction." |
| `Actor::Property::LAYOUT_DIRECTION` | "@note A root layer has no parent. While it is LayoutDirection::INHERIT, which it is until another value is set, it uses the default layout direction. The default layout direction is set by the platform; it is LayoutDirection::LEFT_TO_RIGHT until it is set. A root layer set to LayoutDirection::LEFT_TO_RIGHT or LayoutDirection::RIGHT_TO_LEFT keeps that direction when the default layout direction changes." |
| `Actor::SetLayoutDirection()` | "@note A root layer set to LayoutDirection::INHERIT uses the default layout direction. See Actor::Property::LAYOUT_DIRECTION." |
| `Actor::GetLayoutDirection()` | "@return ... May be LayoutDirection::INHERIT if the actor inherits from its parent or, for a root layer, uses the default layout direction." |
| `Actor::GetEffectiveLayoutDirection()` | "@note A root layer that is LayoutDirection::INHERIT resolves to the default layout direction." |
| `Actor::LayoutDirectionChangedSignal()` | "It is also emitted when the default layout direction changes, on a root layer that is LayoutDirection::INHERIT and on the actors that inherit their layout direction from it." |

### 7.2 Adaptor header docs

In the diff of 3.7: the `UpdateLocale` step list line and the `SetRootLayoutDirection` doc. `AddWindow`'s header doc
does not mention the direction (`adaptor-impl.h:245-249`) and is not edited.

### 7.3 Design document `/home/jae/ai/locale-subtree-design.md`

Korean, conclusions only, no history, no labels, diagrams inline. Twenty exact replacements, given as a script so
that the text is unambiguous; each must match exactly once. Dry run on a copy: 312 -> 329 lines.

| Section | Change |
|---|---|
| 1장 목표 | the direction bullet names the default layout direction; new bullet for the root layer rule; the "apps that do not use the feature" bullet names the two behaviour differences |
| 2장 규칙 | row "배치 방향" rewritten; new row "default layout direction" |
| 3장 API | `Integration::Core` box and the code block gain `SetDefaultLayoutDirection`; relation label; one wording fix; new bullet on what the public docs say |
| 4장 구조 | `Internal::Actor`: `[변경] SetInheritLayoutDirectionEnabled`, `[신규] InheritDefaultLayoutDirection`; `ActorLanguageTable`: default layout direction and its setter; `Internal::Adaptor::Adaptor`: `[변경] AddWindow`, `[변경] SetRootLayoutDirection`; two relation labels; two table rows |
| 5.2 | the "update every root layer" step becomes the call to `Integration::Core::SetDefaultLayoutDirection` and the core step |
| 5.4 | the two root layer bullets are replaced by five |
| 6장 | item 1 mentions the stored value; item 9 describes the core rule |
| 8장 | cost sentence; two entries under "동작이 바뀌는 것" |

All visibility symbols were checked against the code: `SetInheritLayoutDirectionEnabled` and
`InheritDefaultLayoutDirection` are public (`actor-impl.h:2249`), the adaptor members are public
(`adaptor-impl.h:182`, `:249`, `:405`, `:460`).

<!-- BEGIN design-script -->
~~~~python
"""Applies the phase-2 edits (default layout direction) to the design document.

usage: apply_design.py <locale-subtree-design.md>
Every edit is an exact string replacement that must match exactly once.
The file is written only when all of them match.
"""
import sys

path = sys.argv[1]
edits = []


def edit(old, new):
    edits.append((old, new))


# ---- 1장 목표
edit('''- 배치 방향은 앱이 정합니다. 앱은 dali-adaptor integration API `LocaleContext::GetDirection()`으로 language의 방향을 조회해 subtree root에 LTR 또는 RTL을 지정합니다. adaptor가 root layer의 방향을 정할 때와 같은 판단입니다.
''',
     '''- 배치 방향은 앱이 정합니다. 앱은 dali-adaptor integration API `LocaleContext::GetDirection()`으로 language의 방향을 조회해 subtree root에 LTR 또는 RTL을 지정합니다. adaptor가 default layout direction을 정할 때와 같은 판단입니다.
- root layer의 배치 방향은 앱이 지정하면 그 값이 유지됩니다. 지정하지 않은 root layer(`LayoutDirection::INHERIT`)는 default layout direction(adaptor가 설정하는 애플리케이션 locale의 방향)을 따릅니다. root layer에 language가 있는지와는 관계없습니다.
''')

edit('''- language를 지정하지 않는 앱은 동작과 비용이 지금과 같고, Actor 크기도 늘지 않습니다. 다만 devel API `TextAbstraction::SetLocale`을 부른 뒤에는 접근성 locale 속성 값이 다를 수 있습니다(7장).
''',
     '''- language를 지정하지 않는 앱은 비용이 지금과 같고, Actor 크기도 늘지 않습니다. 동작은 두 가지가 다릅니다. root layer의 배치 방향(5.4, 8장)과, devel API `TextAbstraction::SetLocale`을 부른 뒤의 접근성 locale 속성 값(7장)입니다.
''')

# ---- 2장 규칙
edit('''| 배치 방향 | language와 관계없습니다. 앱이 `SetLayoutDirection()`으로 지정합니다. root layer의 방향은 language와 관계없이 adaptor가 애플리케이션 locale의 방향으로 씁니다(5.4) |
''',
     '''| 배치 방향 | language와 관계없습니다. 앱이 `SetLayoutDirection()`으로 지정합니다. root layer는 부모가 없으므로 `LayoutDirection::INHERIT`인 동안 default layout direction을 쓰고, 앱이 `LEFT_TO_RIGHT`나 `RIGHT_TO_LEFT`를 지정하면 그 값을 유지합니다(5.4) |
| default layout direction | `LayoutDirection::INHERIT`인 root layer가 쓰는 방향으로, `Integration::Core::SetDefaultLayoutDirection()`으로 설정합니다. 처음 설정되기 전에는 `LEFT_TO_RIGHT`입니다. adaptor는 시작할 때와 애플리케이션 locale이 바뀔 때 이 값을 애플리케이션 locale의 방향으로 설정합니다(`LocaleContext::GetDirection()`과 같은 판단). language와는 관계없습니다 |
''')

# ---- 3장 API
edit('''    +SceneCreated() void
    +[신규] SetDefaultLanguage(StringView language) void
  }
''',
     '''    +SceneCreated() void
    +[신규] SetDefaultLanguage(StringView language) void
    +[신규] SetDefaultLayoutDirection(LayoutDirection::Type direction) void
  }
''')

edit('''  Core ..> Actor : LanguageChangedSignal on default language change
''',
     '''  Core ..> Actor : LanguageChangedSignal on default language change, LayoutDirectionChangedSignal on default layout direction change
''')

edit('''void SetDefaultLanguage(StringView language); // the adaptor sets LocaleContext::GetLocaleName() at start and on change
```
''',
     '''void SetDefaultLanguage(StringView language); // the adaptor sets LocaleContext::GetLocaleName() at start and on change
void SetDefaultLayoutDirection(LayoutDirection::Type direction); // the adaptor sets the direction of the application locale at start and on change
```
''')

edit('''- language의 방향은 dali-adaptor integration API `LocaleContext::GetDirection()`으로 얻습니다. root layer와 입력기가 쓰는 것과 같은 판단이고, 인코딩과 `@modifier`는 방향에 영향을 주지 않습니다.
''',
     '''- language의 방향은 dali-adaptor integration API `LocaleContext::GetDirection()`으로 얻습니다. default layout direction과 입력기가 쓰는 것과 같은 판단이고, 인코딩과 `@modifier`는 방향에 영향을 주지 않습니다.
''')

edit('''- 새 property, enum 값, `ViewImpl` 가상 함수는 없습니다.
''',
     '''- 새 property, enum 값, `ViewImpl` 가상 함수는 없습니다.
- 방향 관련 공개 문서(`LayoutDirection::INHERIT`, `Actor::Property::LAYOUT_DIRECTION`, `SetLayoutDirection()`, `GetLayoutDirection()`, `GetEffectiveLayoutDirection()`, `LayoutDirectionChangedSignal()`)에는 root layer가 `INHERIT`인 동안 default layout direction을 쓴다는 것만 더합니다. 누가 어떤 값으로 설정하는지는 adaptor가 정하는 내용이므로 core 문서에는 "platform이 설정한다"고만 적습니다.
''')

# ---- 4장 구조
edit('''    +[신규] LanguageChangedSignal() LanguageChangedSignalType&
  }
  class ActorParentImpl["ActorParentImpl"] {
''',
     '''    +[신규] LanguageChangedSignal() LanguageChangedSignalType&
    +[변경] SetInheritLayoutDirectionEnabled(bool enabled) void
    +[신규] InheritDefaultLayoutDirection() void
  }
  class ActorParentImpl["ActorParentImpl"] {
''')

edit('''    -default language
    -explicit language count and count of notified values different from the default language
    +Emit(list) void
    +SetDefaultLanguage(language) void
  }
''',
     '''    -default language
    -default layout direction
    -explicit language count and count of notified values different from the default language
    +Emit(list) void
    +SetDefaultLanguage(language) void
    +SetDefaultLayoutDirection(direction) void
  }
''')

edit('''    +[변경] Start() void
    +[변경] UpdateLocale(locale) void
  }
''',
     '''    +[변경] Start() void
    +[변경] UpdateLocale(locale) void
    +[변경] AddWindow(childWindow) bool
    +[변경] SetRootLayoutDirection(locale) void
  }
''')

edit('''  InternalActor ..> LanguageTable : explicit values, signals
''',
     '''  InternalActor ..> LanguageTable : explicit values, signals, default layout direction
''')

edit('''  AdaptorImpl ..> LanguageTable : SetDefaultLanguage via Integration Core
''',
     '''  AdaptorImpl ..> LanguageTable : SetDefaultLanguage, SetDefaultLayoutDirection via Integration Core
''')

edit('''| dali-core | 명시 language와 default language 저장, effective 계산, actor별 변경 signal과 마지막으로 알린 값. language 문자열의 뜻은 모릅니다 |
| dali-adaptor | 애플리케이션 locale(`LocaleContext::GetLocaleName()` 값)을 시작할 때와 바뀔 때 core의 default language로 설정, 접근성 locale 속성 |
''',
     '''| dali-core | 명시 language와 default language 저장, effective 계산, actor별 변경 signal과 마지막으로 알린 값. language 문자열의 뜻은 모릅니다. default layout direction 저장과 `INHERIT`인 root layer에 적용 |
| dali-adaptor | 애플리케이션 locale(`LocaleContext::GetLocaleName()` 값)을 시작할 때와 바뀔 때 core의 default language로, 그 방향을 core의 default layout direction으로 설정, 접근성 locale 속성 |
''')

# ---- 5.2 default language 변경
edit('''  Adaptor->>Adaptor: 모든 root layer 방향 갱신(language와 관계없음)
''',
     '''  Adaptor->>Table: [신규] Integration::Core::SetDefaultLayoutDirection(locale의 방향)
  Table->>Table: [변경] core가 INHERIT인 root layer와 그 방향을 물려받는 actor만 갱신(language와 관계없음)
''')

# ---- 5.4 윈도우와 root layer
edit('''- root layer의 방향: adaptor는 시작할 때, 윈도우를 추가할 때(`AddWindow`), 애플리케이션 locale이 바뀔 때 모든 root layer에 애플리케이션 locale의 방향을 씁니다(`LocaleContext::GetDirection()`과 같은 판단). root layer의 language와는 관계없습니다.
- 그래서 앱이 root layer에 지정한 방향은 애플리케이션 locale이 바뀌면 덮어써집니다. 방향은 최상위 view에 지정합니다. adaptor가 root layer에 쓸 때 core는 방향을 직접 지정한 자손과 그 아래를 건드리지 않습니다.
''',
     '''- root layer의 방향: root layer는 부모가 없으므로 `LayoutDirection::INHERIT`인 동안 core의 default layout direction을 씁니다. adaptor는 시작할 때와 애플리케이션 locale이 바뀔 때 `Integration::Core::SetDefaultLayoutDirection()`으로 애플리케이션 locale의 방향을 설정하고(`LocaleContext::GetDirection()`과 같은 판단), root layer에 직접 쓰지 않습니다. root layer의 language와는 관계없습니다.
- 새 윈도우의 root layer는 `INHERIT`이고 처음부터 default layout direction을 씁니다. 그래서 윈도우를 추가할 때(`AddWindow`) adaptor가 따로 쓰지 않습니다.
- 앱이 root layer에 `LEFT_TO_RIGHT`나 `RIGHT_TO_LEFT`를 지정하면 그 값이 유지되고, 애플리케이션 locale이 바뀌어도 덮어쓰지 않습니다. `LayoutDirection::INHERIT`를 다시 지정하면 그때의 default layout direction을 받고 이후의 변경도 따릅니다. default layout direction과 같은 값을 지정해도 지정한 값이 되어 이후의 변경을 따르지 않습니다.
- default layout direction이 바뀔 때 core는 방향을 직접 지정한 root layer와 자손, 그리고 그 아래를 건드리지 않습니다.
- 앱이 방향을 지정하지 않은 root layer의 `GetLayoutDirection()`과 `LAYOUT_DIRECTION` property는 `LayoutDirection::INHERIT`를 돌려줍니다. 실제 방향은 `GetEffectiveLayoutDirection()`으로 얻습니다.
''')

# ---- 6장 core 규칙
edit('''default language 값 하나도 표에 둡니다. adaptor가 `Integration::Core::SetDefaultLanguage()`로 설정하며, core는 해석하지 않습니다.
''',
     '''default language 값 하나도 표에 둡니다. adaptor가 `Integration::Core::SetDefaultLanguage()`로 설정하며, core는 해석하지 않습니다. default layout direction 값 하나도 같은 표에 둡니다(9번).
''')

edit('''9. **방향:** language는 `LAYOUT_DIRECTION`에 영향을 주지 않습니다. 방향 관련 공개 문서는 바뀌지 않습니다.
''',
     '''9. **방향:** language는 `LAYOUT_DIRECTION`에 영향을 주지 않습니다. core는 default layout direction 값 하나를 저장하고, 처음 값은 `LEFT_TO_RIGHT`입니다. `Integration::Core::SetDefaultLayoutDirection()`은 값을 저장하고, 값이 바뀌었으면 모든 Scene의 root layer에 기존 방향 전파(`ActorParentImpl::InheritLayoutDirectionRecursively`)를 적용합니다. 전파는 방향을 직접 지정한 actor(`mInheritLayoutDirection`이 꺼진 actor)에서 멈추므로, 방향을 지정한 root layer와 그 아래는 그대로입니다. 방향이 바뀐 actor에는 기존처럼 `LayoutDirectionChangedSignal`을 보내고 layout을 다시 계산합니다. 새 root layer는 default layout direction으로 시작하고, `INHERIT`로 되돌린 root layer는 그때의 값을 받습니다. root layer가 아닌 부모 없는 actor는 지금처럼 가지고 있던 방향을 유지합니다. `LEFT_TO_RIGHT`와 `RIGHT_TO_LEFT`가 아닌 값은 무시합니다. 앱이 지정했는지는 기존 `mInheritLayoutDirection` bit가 나타내므로 actor에 새 상태를 두지 않습니다. 처리기가 Scene을 만들거나 해제할 수 있으므로 Scene 목록의 사본을 돕니다.
''')

# ---- 8장 비용과 호환성
edit('''core는 default language 문자열 하나를 더 저장합니다.
''',
     '''core는 default language 문자열 하나와 default layout direction 값 하나를 더 저장합니다.
''')

edit('''- **동작이 바뀌는 것**
''',
     '''- **동작이 바뀌는 것**
  - 앱이 root layer에 지정한 배치 방향은 애플리케이션 locale이 바뀌어도 유지됩니다. `LayoutDirection::INHERIT`로 되돌리면 바로 default layout direction을 씁니다.
  - 앱이 방향을 지정하지 않은 root layer의 `GetLayoutDirection()`과 `LAYOUT_DIRECTION` property는 `LEFT_TO_RIGHT`나 `RIGHT_TO_LEFT` 대신 `LayoutDirection::INHERIT`를 돌려줍니다. `GetEffectiveLayoutDirection()`의 값은 지금과 같습니다.
''')

text = open(path, encoding='utf-8').read()
for old, new in edits:
    count = text.count(old)
    if count != 1:
        sys.exit(f'expected 1 occurrence, found {count}:\n{old}')
    text = text.replace(old, new)
open(path, 'w', encoding='utf-8').write(text)
print('edits', len(edits), 'lines', text.count('\n'))
~~~~
<!-- END design-script -->

After the edit:

1. Re-render the three changed diagrams (`api-classes`, `internal-structure`, `app-locale-change`) with the recipe
   in 10.5 and copy their `.svg` and `.png` to `/home/jae/ai/locale-subtree-design-diagrams/`. Calibration: the
   unchanged `set-view-locale.png` must re-render byte-identical to the existing file (it did in the dry run).
2. Regenerate the Confluence copies:
   `cd ~/ai && python3 -I ~/ai/locale-subtree-review/evidence/scripts/confluence-md.py locale-subtree-design.md locale-subtree-design-confluence.md && python3 -I ~/ai/locale-subtree-review/evidence/scripts/confluence-wiki.py locale-subtree-design-confluence.md locale-subtree-design-confluence-wiki.txt`.
   Expected output: the title line and `images 5`. Dry run sizes: 331 and 188 lines.
3. Tell the user that three PNGs must be uploaded to Confluence again.

### 7.4 PR texts

`/home/jae/ai/pr-default-layout-direction-core.md` (Summary 6 lines, Changes 7 lines, Examples 8 lines):

<!-- BEGIN pr-core -->
~~~~markdown
### Summary
- root layer는 부모가 없어서 `LayoutDirection::INHERIT`일 때 따를 값이 없었습니다. Core에 default layout direction을 두고, `INHERIT`인 root layer가 이 값을 쓰게 합니다.
- `Integration::Core::SetDefaultLayoutDirection()`으로 설정합니다. 값이 바뀌면 모든 Scene에서 `INHERIT`인 root layer와 그 방향을 물려받는 actor만 바뀌고, 방향이 바뀐 actor에 `LayoutDirectionChangedSignal()`이 갑니다.
- `LEFT_TO_RIGHT`나 `RIGHT_TO_LEFT`를 지정한 root layer와 그 아래는 바뀌지 않습니다. `INHERIT`로 되돌리면 그때의 default layout direction을 받습니다.
- 새 Scene의 root layer는 default layout direction으로 시작합니다. 설정 전의 값은 `LEFT_TO_RIGHT`이므로, 이 API를 부르지 않으면 root layer의 방향은 지금과 같습니다.
- language는 방향을 정하지 않습니다. 방향을 지정했는지는 기존 `mInheritLayoutDirection` bit로 구분하므로 Actor 크기는 늘지 않습니다.
- dali-adaptor "Use the default layout direction of Core for root layers"가 이 API를 씁니다.

### Changes
- `Integration::Core::SetDefaultLayoutDirection(LayoutDirection::Type)` 추가(비가상). `LEFT_TO_RIGHT`, `RIGHT_TO_LEFT`가 아닌 값은 무시합니다.
- `Internal::ActorLanguageTable`: default layout direction 값 하나와 접근 함수 추가.
- `Internal::Core::SetDefaultLayoutDirection()`: 값을 저장하고, 값이 바뀌었으면 Scene 목록의 사본을 돌며 각 root layer에 기존 방향 전파(`InheritLayoutDirectionRecursively`)를 적용합니다.
- `Internal::Actor::InheritDefaultLayoutDirection()` 추가. `SetInheritLayoutDirectionEnabled()`는 부모 없는 root layer에 default layout direction을 줍니다. root layer가 아닌 부모 없는 actor는 지금과 같습니다.
- `Layer::NewRoot()`: 새 root layer가 default layout direction으로 시작합니다.
- 공개 문서: `LayoutDirection::INHERIT`, `Actor::Property::LAYOUT_DIRECTION`, `SetLayoutDirection()`, `GetLayoutDirection()`, `GetEffectiveLayoutDirection()`, `LayoutDirectionChangedSignal()`에 root layer 문장을 더했습니다. 공개 API와 `@SINCE`는 그대로입니다.
- UTC: `utc-Dali-DefaultLayoutDirection.cpp` 12개 추가, `utc-Dali-Internal-ActorLanguageTable.cpp`에 1개 추가.

### Examples
```cpp
// Application: keep this window left-to-right whatever the system language is.
window.GetRootLayer().SetLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);

// Application: follow the system language again.
window.GetRootLayer().SetLayoutDirection(LayoutDirection::INHERIT);

// Platform (dali-adaptor): at start and when the application locale changes.
core.SetDefaultLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
```

🤖 Generated with [Claude Code](https://claude.com/claude-code)
~~~~
<!-- END pr-core -->

`/home/jae/ai/pr-default-layout-direction-adaptor.md` (Summary 5 lines, Changes 4 lines):

<!-- BEGIN pr-adaptor -->
~~~~markdown
### Summary
- 앱이 root layer에 직접 지정한 배치 방향을 시스템 언어가 바뀔 때 adaptor가 덮어쓰지 않게 합니다. root layer에 language가 있는지와는 관계없습니다.
- adaptor는 root layer마다 방향을 쓰는 대신, 애플리케이션 locale의 방향을 Core의 default layout direction으로 설정합니다. 앱이 방향을 지정하지 않았거나 `LayoutDirection::INHERIT`로 되돌린 root layer는 이 값을 따릅니다.
- 앱이 방향을 지정하지 않은 root layer의 `GetLayoutDirection()`과 `LAYOUT_DIRECTION` property는 이제 `LayoutDirection::INHERIT`를 돌려줍니다. `GetEffectiveLayoutDirection()`의 값은 지금과 같습니다.
- dali-core "Add default layout direction for root layers"의 `Integration::Core::SetDefaultLayoutDirection()`을 씁니다. core change가 먼저 머지되어야 합니다.
- "Support actor language in the adaptor" 위에 올린 change입니다.

### Changes
- `Adaptor::SetRootLayoutDirection()`: 모든 윈도우의 root layer에 `LAYOUT_DIRECTION`을 쓰던 것을 `mCore->SetDefaultLayoutDirection()` 호출로 바꿨습니다. 부르는 곳(`Adaptor::Start()`의 `SetupSystemInformation()`, `UpdateLocale()`)과 방향 판단(`Locale::GetDirection()`)은 그대로입니다.
- `Adaptor::AddWindow()`: 새 윈도우의 root layer에 방향을 쓰지 않습니다. 새 Scene의 root layer는 Core의 default layout direction으로 시작합니다.
- `mRootLayoutDirection` 멤버를 지웠습니다. 값은 Core가 가집니다.
- UTC는 더하지 않았습니다. adaptor UTC는 실제 `Adaptor`를 만들지 않아 이 경로를 실행할 수 없고, 동작은 dali-core UTC가 확인합니다.

🤖 Generated with [Claude Code](https://claude.com/claude-code)
~~~~
<!-- END pr-adaptor -->

### 7.5 Commit messages (commits are made only after the user approves)

Core, 5 lines here + blank line + trailer + `Change-Id` added by the repository's `commit-msg` hook = 8 lines:

<!-- BEGIN commit-core -->
~~~~text
Add default layout direction for root layers

Integration::Core::SetDefaultLayoutDirection() sets the direction that root layers
use while their layout direction is INHERIT. New root layers start with it and a
root layer set back to INHERIT takes it; root layers with a set direction are kept.
~~~~
<!-- END commit-core -->

Adaptor, same shape:

<!-- BEGIN commit-adaptor -->
~~~~text
Use the default layout direction of Core for root layers

Set the direction of the application locale with Core::SetDefaultLayoutDirection()
instead of writing LAYOUT_DIRECTION to every root layer, so a direction that the
application sets on a root layer is kept when the system language changes.
~~~~
<!-- END commit-adaptor -->

Trailer. Each message ends with a blank line and one `Co-Authored-By` line. The brief asks for
`Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`, as in the two previous commits. The attribution rule
given to this session for commits created from now on is
`Co-Authored-By: Claude Fable 5.2 <noreply@anthropic.com>`, and it says that only the user's own instruction
overrides it. This plan therefore proposes the Fable 5.2 line and lists the choice as open question Q1.

`Change-Id` of the adaptor commit. dali-adaptor has no `commit-msg` hook (`.git/hooks` holds only samples), so the
new id is generated with dali-core's hook, run inside the adaptor repository on the message file (dry run: exit 0,
one `Change-Id:` line appended after the trailer, 8 lines, repository untouched):

```bash
cd /home/jae/dali/dali-adaptor
sh /home/jae/dali/dali-core/.git/hooks/commit-msg /path/to/adaptor-commit-msg.txt
git commit -F /path/to/adaptor-commit-msg.txt
```

The hook hashes the committer identity with its timestamp, so the id must be generated at commit time, not copied
from this plan.

## 8. Alternatives and invariant check

### 8.1 Invariants and prior decisions

| # | Invariant | Satisfied by the plan |
|---|---|---|
| I1 | One stored value, a field of `ActorLanguageTable` next to `mDefaultLanguage`; its class doc is extended | yes (3.1) |
| I2 | `Integration::Core::SetDefaultLayoutDirection(LayoutDirection::Type)`, same shape as `SetDefaultLanguage()` | yes (3.2) |
| I3 | "The application set the direction" is the existing `mInheritLayoutDirection`; no new per-actor or per-root state | yes; no data member is added to `Actor` or `Layer` |
| I4 | The value is applied to the root layer of every Scene with the existing walk without `set` | yes (3.3) |
| I5 | A new Scene's root layer starts with the default and stays `INHERIT` | yes (3.5) |
| I6 | A root layer set back to `INHERIT` takes the default; other actors without a parent are unchanged | yes (3.4) |
| I7 | The adaptor computes the direction as before and calls the API; `AddWindow` does not write | yes (3.7) |
| I8 | Accepted cost: an unset root layer's getter returns `INHERIT` | yes; documented (3.6, 7.3) and tested |
| I9 | Public docs say that an `INHERIT` root layer follows the default layout direction; core-owner approval | yes (3.6), flagged |
| I10 | A language never determines a direction | yes; nothing reads a language; `RootLayerLanguageP` and the internal test pin it |
| I11 | No dali-ui change; no text/Label logic change | yes |
| I12 | No friend class; no new virtual function; non-virtual member additions only | yes (C7, 3.3, 3.4) |
| I13 | `build/scripts/dali_env` is never staged; `AddTranslationApi` is untouched | yes (section 11) |
| I14 | Event thread only | yes (3.3) |
| I15 | No build and no UTC run in this job | yes; syntax checks only |
| I16 | Design doc: Korean, conclusions only, no history or labels, diagrams inline, 5 images | yes (7.3) |
| I17 | Commit message at most 8 lines, English; PR sections at most 10 lines, Korean | yes (7.4, 7.5) |

### 8.2 Decision points

Each row lists the options, what rules one out, and the choice. Every chosen option satisfies I1 to I17.

| Decision | Options | Choice and reason |
|---|---|---|
| D1 How a new root layer gets the default | (a) assign the field in `Layer::NewRoot`; (b) call the walk from `Scene::Initialize`; (c) pass the value as a `NewRoot` parameter; (d) decide in the `Actor` constructor | (a). (b) would call `RelayoutRequest()` on a root layer that is not finished (C10). (c) is equivalent but changes an internal signature and its caller. (d) puts root layer knowledge into every actor construction. |
| D2 How `Core` reaches the walk | (a) public non-virtual `Actor::InheritDefaultLayoutDirection()` through `Scene::GetDefaultRootActor()`; (b) make `Core` or `Scene` a friend of `Actor`; (c) a virtual on `ActorParent` / `RenderTaskDefaults`; (d) a new `Scene` member that forwards | (a). (b) violates I12 (no friend class). (c) violates I12 (no new virtual). (d) still needs (a) and adds a member for nothing. |
| D3 Which value a root layer takes during the loop | (a) the stored value, read when the root layer is visited; (b) the argument captured before the loop | (a). With (b) a nested call from a callback leaves the roots visited later with the older value. (a) also lets the "set back to `INHERIT`" path share the function. |
| D4 `INHERIT` or an invalid argument | (a) ignore with an error log; (b) `DALI_ASSERT_ALWAYS`; (c) treat as `LEFT_TO_RIGHT` | (a). (b) throws inside the adaptor for a value that cannot harm when ignored. (c) silently changes the direction. Open question Q3. |
| D5 Unchanged value | (a) return early; (b) always walk | (a). The stored value and every inheriting root layer are equal by construction (3.3), so the walk cannot find a difference. |
| D6 `mRootLayoutDirection` | (a) remove; (b) keep | (a). No reader remains; a copy of Core's value can only drift. |
| D7 Where the tests go | (a) new `utc-Dali-DefaultLayoutDirection.cpp`; (b) `utc-Dali-Core.cpp`; (c) `utc-Dali-Actor.cpp` | (a), the pattern of `utc-Dali-ActorLanguage.cpp`: helpers and extra-scene includes stay in one small file. (b) is also reasonable (no CMake line; the file tests `Integration::Core`) and can be chosen without other changes: open question Q4. (c) is an 18,571-line file. |
| D8 Where the table member is declared | (a) its own group after a blank line; (b) inside the existing block | (a). (b) makes clang-format re-indent five existing lines (3.1). |

### 8.3 Alternatives to the agreed design (recorded, not re-opened)

- A per-root "set by the application" flag plus an adaptor-only write path: needs new per-root state (against I3) and
  a second write path that must never set the flag.
- Tracking in the adaptor which value it wrote last per window: the adaptor writes through the same public property as
  the application, so it cannot tell an application write of the same value from its own.

## 9. Risks

- R1 Behaviour visible to applications.
  - The getter of a root layer that the application did not set returns `INHERIT` (`GetLayoutDirection()`, property
    `LAYOUT_DIRECTION`); the legacy inherit flag of such a root layer is true. Accepted cost; verified readers in 5.3.
  - A direction that the application sets on a root layer is kept. Today it is overwritten by `Start`, by the next
    locale change and, for a window added through `Dali::Adaptor::AddWindow` with an existing scene, by `AddWindow`.
    An application that set the root direction and relied on the next language change to correct it now has to set
    `INHERIT`.
  - Setting a root layer to the value it already uses makes the direction "set": it stops following the system
    direction. This is documented in the property note.
  - Setting a root layer back to `INHERIT` changes its effective direction at once, also in a Core without an
    adaptor (then to `LEFT_TO_RIGHT`). No UTC in dali-core, dali-adaptor, dali-ui or dali-toolkit sets a root layer
    back to `INHERIT` (grep in 5.1 and 5.3).
  - `PropertySetSignal` / `OnPropertySet` of a root layer no longer fire on a system direction change, because the
    property value stays `INHERIT` (`object-impl.cpp:505-515`). No listener on a root layer was found in dali-ui,
    dali-adaptor or dali-toolkit (the only `PropertySetSignal` user connects to its own view,
    `[U] dali-ui-foundation/internal/views/view/view-accessibility-data.cpp:279`).
- R2 Signal order. Unchanged relative to `LocaleChangedSignal` and `LanguageChangedSignal`: the direction is applied
  first in `UpdateLocale` (`adaptor-impl.cpp:1587-1592`). Scenes are visited in the order of the old window loop (A3).
  At window creation, children added during `SetAdaptor` now inherit the system direction when they are added
  instead of when the adaptor wrote the root; they still get their own signal at `Add` (C9).
- R3 Re-entrancy from a `LayoutDirectionChangedSignal` callback during the loop.
  - Adding or discarding a scene: safe, the loop uses a copy (3.3); tested by `CallbackP`.
  - Setting the direction of a root layer not yet visited: it is evaluated when visited, so the set value is kept;
    tested by `CallbackP`.
  - Calling `SetDefaultLayoutDirection` again (possible through `DevelApplication::SetApplicationLocale` in a
    callback): the stored value and all roots visited afterwards end with the newest value (D3).
  - Not changed by this plan: inside one subtree the walk iterates the children container while emitting
    (`actor-parent-impl.cpp:719-725`), so a callback that adds or removes children of an actor being walked, or changes
    the direction of an ancestor in the middle of the walk, has the same undefined or inconsistent result as with
    today's `SetLayoutDirection`. A nested emission on the same signal is dropped (C12).
- R4 Scene destruction during the loop: prevented by the `ScenePtr` copy; a discarded scene is destroyed when the
  function returns, as in `Core::ProcessEvents` (C11).
- R5 ABI. `libdali3-core` gains one exported non-virtual member function; no class layout that crosses a library
  boundary changes (`Internal::Adaptor::Adaptor` loses a private member, but the class is internal to dali-adaptor
  and only `adaptor-impl.cpp` used the member). The adaptor needs the new symbol at build and load time, so the core
  change must be merged and installed first, as with `SetDefaultLanguage`.
- R6 The new UTCs were syntax-checked, not run. First-run risk is discussed in 6.4.
- R7 The adaptor change has no UTC (5.2). Its behaviour is the core behaviour that the core UTCs cover plus one call.
- R8 The dali-core public doc changes need the core owner's approval; a rejection affects only doc lines.
- R9 `Text::LayoutDirectionMode::LOCALE` (finding F5): text logic is not touched; the behaviour follows from the
  requirement.

## 10. Verification recipe for the Implementer

No full build and no UTC run; the user decides that later. All commands were tried on the unmodified trees (they
pass) and on the scratch copies. Run them with `bash -c '...'` or from a bash script: zsh does not word-split the
flag variables.

### 10.1 Core, single TU

```bash
bash -c '
cd /home/jae/dali/dali-core
F=/home/jae/dali/lang-build/core/CMakeFiles/dali3-core.dir/flags.make
get() { sed -n "s/^$1 = //p" "$F" | sed "s#/home/jae/dali/dali-core-language#/home/jae/dali/dali-core#g"; }
DEFS=$(get CXX_DEFINES); INCS=$(get CXX_INCLUDES); FLAGS=$(get CXX_FLAGS)
for tu in dali/integration-api/core.cpp dali/internal/common/core-impl.cpp \
          dali/internal/event/actors/actor-impl.cpp dali/internal/event/actors/layer-impl.cpp \
          dali/internal/event/actors/actor-language-table.cpp dali/internal/event/common/thread-local-storage.cpp \
          dali/internal/event/common/scene-impl.cpp dali/internal/event/actors/actor-parent-impl.cpp \
          dali/internal/event/actors/actor-property-handler.cpp dali/public-api/actors/actor.cpp; do
  eval g++ $DEFS $INCS $FLAGS -fsyntax-only $tu && echo "OK   $tu" || echo "FAIL $tu"
done'
```

Expected: ten `OK` lines, no output from the compiler (about 3 s each).

### 10.2 Adaptor, single TU

The core working tree must be on `AddDefaultLayoutDirection` with the edits, because the adaptor is checked against
the core source headers.

```bash
bash -c '
cd /home/jae/dali/lang-build/adaptor
F=/home/jae/dali/lang-build/adaptor/CMakeFiles/dali3-adaptor.dir/flags.make
get() { sed -n "s/^$1 = //p" "$F" | sed "s#/home/jae/dali/dali-adaptor-language#/home/jae/dali/dali-adaptor#g"; }
DEFS=$(get CXX_DEFINES); FLAGS=$(get CXX_FLAGS)
INCS=$(get CXX_INCLUDES | sed "0,\#-I/home/jae/dali/lang-env/opt/include/dali3#s##-I/home/jae/dali/dali-core -I/home/jae/dali/lang-env/opt/include/dali3#")
for tu in dali/internal/adaptor/common/adaptor-impl.cpp dali/internal/adaptor/common/adaptor.cpp; do
  eval g++ $DEFS $INCS $FLAGS -include cstdint -fsyntax-only /home/jae/dali/dali-adaptor/$tu && echo "OK   $tu" || echo "FAIL $tu"
done'
```

Expected: two `OK` lines (about 10 s each).

### 10.3 UTC files

The new UTC content can be syntax-checked the same way. The include directories of the core suites are, in order,
the repository root, the suite directory, the installed core include directory and `dali-test-suite-utils`
(`automated-tests/src/dali/CMakeLists.txt:210-215`; `automated-tests/CMakeLists.txt` adds `src/common` and C++17);
the internal suite adds `../dali-devel` (`automated-tests/src/dali-internal/CMakeLists.txt:120-126`). The suites
compile with `-Wall -Werror`. `--coverage` and `-rdynamic` are left out on purpose: `--coverage` writes a `.gcno`
file even with `-fsyntax-only`.

```bash
bash -c '
C=/home/jae/dali/dali-core; T=$C/automated-tests/src; P=/home/jae/dali/lang-env/opt/include/dali3
g++ -std=gnu++17 -O0 -Wall -Werror -Wno-unused-result -I$T/common -I$C -I$T/dali -I$P -I$T/dali/dali-test-suite-utils \
    -fsyntax-only $T/dali/utc-Dali-DefaultLayoutDirection.cpp && echo "OK   utc-Dali-DefaultLayoutDirection.cpp"
g++ -std=gnu++17 -O0 -Wall -Werror -Wno-unused-result -I$T/common -I$C -I$T/dali-internal -I$P -I$T/dali/dali-test-suite-utils -I$T/dali-devel \
    -fsyntax-only $T/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp && echo "OK   utc-Dali-Internal-ActorLanguageTable.cpp"'
```

The repository root is before the installed directory, so `<dali/...>` resolves to the edited source tree.

### 10.4 Formatting and scope

```bash
cd /home/jae/dali/dali-core && git clang-format --diff                                  # modified tracked files
clang-format --style=file --dry-run -Werror automated-tests/src/dali/utc-Dali-DefaultLayoutDirection.cpp   # new, untracked
git status --short            # the 12 files of 1.2 as " M", the new UTC file as "??", nothing else
git diff --stat | tail -1     # 12 files changed, 155 insertions(+), 7 deletions(-)
cd /home/jae/dali/dali-adaptor && git clang-format --diff
git status --short            # the 2 files of 1.3
git diff --stat | tail -1     # 2 files changed, 6 insertions(+), 14 deletions(-)
```

`git clang-format --diff` prints `clang-format did not modify any files` (or `no modified files to format`) when
clean. `build/scripts/dali_env` must not appear in `git status`.

### 10.5 Diagrams

```bash
MMDC=/home/jae/.npm/_npx/23232c69e5d221f3/node_modules/.bin/mmdc
OUT=<scratch dir>; DOC=/home/jae/ai/locale-subtree-design.md
echo '{"executablePath":"/data/data/com.termux/files/usr/bin/chromium-browser","args":["--no-sandbox","--disable-gpu","--headless=new"]}' > $OUT/puppeteer.json
python3 -I - "$DOC" "$OUT" <<'PY'
import re, sys
doc, out = sys.argv[1], sys.argv[2]
names = ['api-classes', 'internal-structure', 'set-view-locale', 'app-locale-change', 'move-detach-reattach']
blocks = re.findall(r'```mermaid\n(.*?)```', open(doc, encoding='utf-8').read(), re.S)
assert len(blocks) == 5, len(blocks)
for n, b in zip(names, blocks):
    open(f'{out}/{n}.mmd', 'w', encoding='utf-8').write(b)
PY
for n in api-classes internal-structure app-locale-change set-view-locale; do
  "$MMDC" -p $OUT/puppeteer.json -i $OUT/$n.mmd -o $OUT/$n.svg -b white
  width=$(grep -o 'max-width: [0-9.]*px' $OUT/$n.svg | head -1 | grep -o '[0-9]*' | head -1)
  "$MMDC" -p $OUT/puppeteer.json -i $OUT/$n.mmd -o $OUT/$n.png -b white -w $((width + 40)) -s 1.5
done
cmp $OUT/set-view-locale.png /home/jae/ai/locale-subtree-design-diagrams/set-view-locale.png   # calibration: identical
```

Dry-run widths: `api-classes` 1833, `internal-structure` 2973, `app-locale-change` 2058, `set-view-locale` 1935.

### 10.6 When the user allows a build and a run (not in this job)

What should be run then, in this order of value:

- `tct-dali-core`: the 12 new cases; the existing layout direction cases (`UtcDaliActorLayoutDirectionProperty`,
  `UtcDaliActorLayoutDirectionLegacyProperty`, `UtcDaliActorLayoutDirectionSignal`,
  `UtcDaliActorSetGetLayoutDirectionNewP`, `UtcDaliActorSetGetInheritLayoutDirectionNewP`); the `utc-Dali-ActorLanguage.cpp`
  cases; the `utc-Dali-Scene.cpp` cases, because `Layer::NewRoot` runs for every scene.
- `tct-dali-internal-core`: the `UtcDaliInternalActorLanguageTable*` cases.
- dali-ui, rebuilt against the new core: the `utc-Dali-TextLayoutDirection-internal.cpp` cases and the view layout
  direction cases. They are expected to be unaffected (5.3).
- On screen with the rebuilt adaptor: a start in a right-to-left locale (the window follows it), a language change
  with a root layer that the application set (it keeps its direction), and the same after
  `SetLayoutDirection(LayoutDirection::INHERIT)` (it follows again).

## 11. Steps for the Implementer

Do not build, do not run UTCs, do not commit, do not stage, do not touch dali-ui, `AddTranslationApi`,
`AddActorLanguage`, local `devel/master` or `build/scripts/dali_env`. Add no friend class and no virtual function.

1. Core branch: `cd /home/jae/dali/dali-core && git status --short` (must be empty), then
   `git switch --no-track -c AddDefaultLayoutDirection origin/devel/master`.
2. Core edits. If the scratch `core.diff` still exists and its sha256 matches section 13, `git apply --check` it and
   then `git apply` it (it contains the new UTC file). Otherwise extract `core-patch` and `core-newfile-utc` from this
   plan (section 13), apply the first with `git apply` and save the second as
   `automated-tests/src/dali/utc-Dali-DefaultLayoutDirection.cpp`. The diffs in sections 3 and 6 are the same
   content for reading.
3. Core checks: 10.1, 10.3, 10.4.
4. Adaptor branch: `cd /home/jae/dali/dali-adaptor && git status --short` (must be empty, on `AddActorLanguage`),
   then `git switch -c UseDefaultLayoutDirection`.
5. Adaptor edits (3.7; scratch `adaptor.diff` or the `adaptor-patch` blocks) and checks: 10.2, 10.4.
6. Design document: back up the document, its two Confluence copies and the three diagrams to the scratchpad, run the
   script of 7.3 (`python3 -I <script> /home/jae/ai/locale-subtree-design.md`, expected `edits 20 lines 329`),
   re-render (10.5), regenerate the Confluence copies (7.3).
7. Write the two PR texts (7.4) and keep the two commit message drafts (7.5) for the commit step.
8. Report in `/home/jae/ai/locale-impl/phase2-impl.md`: what was applied, the outputs of the checks, any deviation
   from this plan with its reason.

After the user approves (not part of the Implementer stage): stage explicit paths only (`git add <the 13 paths>`
in dali-core, the 2 paths in dali-adaptor; never `-A` or `-u`), check `git diff --cached --stat`, commit with
`git commit -F <message file>`; in dali-adaptor generate the `Change-Id` first (7.5).

Points for the Reviewer:

- The early return in `Core::SetDefaultLayoutDirection` is correct only if every inheriting root layer of a
  registered scene always holds the stored value (3.3). Check the three places that keep it: `Layer::NewRoot`,
  the root layer branch of `SetInheritLayoutDirectionEnabled`, and the loop.
- `Actor::InheritDefaultLayoutDirection()` without a Core, and `Layer::NewRoot` relying on the assertion at `:110`.
- No friend class, no virtual function, no data member in `Actor` / `Layer`; `Integration::Core` gains one
  non-virtual member.
- The public doc sentences (7.1) say nothing about the adaptor.
- The new UTCs were not run: read 6.4 against the code.
- `build/scripts/dali_env`, `AddTranslationApi`, `AddActorLanguage` and local `devel/master` are untouched.

## 12. Findings on the agreed design, and open questions

No finding blocks the design.

- F1 (doc gap, included in the plan). `LayoutDirectionChangedSignal`'s public doc ties the signal to a property
  change of the actor or a parent (`actor.h:3150`). With this design the signal is also emitted on an inheriting root
  layer and below it when no property changes. One doc sentence is added (3.6); it is one more public doc line than
  the brief listed.
- F2 (wider than the adaptor case). Step 5 changes `SetLayoutDirection(INHERIT)` on a root layer in every Core, also
  without an adaptor: the root layer returns to the default at once instead of keeping its direction. No existing UTC
  depends on the old behaviour (5.1, 5.3).
- F3 (confirms the design). Because the property setter acts only when the set value changes (C5), setting a root
  layer to the direction it already resolves to does mark it as set, and setting `INHERIT` on an inheriting root
  layer does nothing. Both match the requirement. The same code is why today's adaptor write turns every root layer
  into a "set" one.
- F4 (existing, not changed). The legacy direction setter clears the inherit bit even when the value is invalid or
  unchanged, and accepts `INHERIT` as a value, which it then stores as the resolved direction
  (`actor-property-handler.cpp:574-584`, table `:98-102`). Any legacy write on a root layer therefore counts as "set
  by the application". Out of scope.
- F5 (consequence for text, no change planned). `Text::LayoutDirectionMode::LOCALE` is documented as "based on the
  system locale" but reads the effective direction of the window's root layer
  (`[U] dali-ui-foundation/internal/text/controller/text-controller-impl.cpp:744-758`; dali-toolkit does the same).
  Today an application-set root direction lasts until the next language change; after this change it lasts until the
  application sets `INHERIT`, so `LOCALE` text follows the application's root direction for as long as it is set.
- F6 (test reach). The adaptor change cannot be covered by an adaptor UTC (A6).

Open questions for the user

- Q1 Commit trailer: `Claude Fable 5.2` (this session's attribution rule; proposed) or `Claude Opus 5.5` (the brief,
  as in the previous two commits)?
- Q2 Public doc sentences (7.1), including the extra `LayoutDirectionChangedSignal` line (F1): acceptable for the
  core owner?
- Q3 `SetDefaultLayoutDirection(INHERIT)`: ignore with an error log (proposed), or assert?
- Q4 Test location: new `utc-Dali-DefaultLayoutDirection.cpp` (proposed) or `utc-Dali-Core.cpp`?
- Q5 F5: is it acceptable that `LOCALE` text keeps following an application-set root direction? No change is planned
  and text logic is not touched.
- Q6 Building and running the new UTCs (both repositories need a rebuild in the private prefix) is left for the
  user's decision; until then the tests are only syntax-checked.

## 13. Dry-run artifacts

Scratch directory (session-specific; it can disappear, and then this plan alone is sufficient):
`/tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad/phase2-arch/`

| File | Content | sha256 |
|---|---|---|
| `core.diff` | whole core change, new file included; `git apply --check` passes on the current tree | `7c55c5918a55b94490ae43fdb8e2ada47e0e7bef843e87fa5a0d9ca15b87d254` |
| `adaptor.diff` | whole adaptor change; `git apply --check` passes | `3af5eff1dd4a9b7a3e5c8fae8950b0c819c46285e7b08f08c1533ffa6f60856f` |
| `texts/apply_design.py` | the script of 7.3 | `675ff297588e03cc0ea7f9272c03d5835e0bc5dc8a238b3e7ad6b5c3da5f5907` |
| `core-overlay/`, `adaptor-overlay/` | edited copies of the files | - |
| `doc/` | edited copy of the design document, Confluence copies, rendered diagrams | - |

Every block in this plan that carries a diff, a file or a script sits between a BEGIN and an END marker comment
with a label. Extraction, which concatenates the blocks of one label in document order:

```bash
PLAN=/home/jae/ai/locale-impl/phase2-plan.md
extract() { python3 -I -c '
import re, sys
plan, label = sys.argv[1], sys.argv[2]
text = open(plan, encoding="utf-8").read()
pattern = "<!-- BEGIN " + re.escape(label) + " -->\n~~~~[a-z]*\n(.*?\n)~~~~\n<!-- END " + re.escape(label) + " -->"
blocks = re.findall(pattern, text, re.S)
assert blocks, label
sys.stdout.write("".join(blocks))
' "$PLAN" "$1"; }
extract core-patch      > core-tracked.diff      # the 12 tracked core files
extract core-newfile-utc > utc-Dali-DefaultLayoutDirection.cpp
extract adaptor-patch   > adaptor.diff
extract design-script   > apply_design.py
extract pr-core         > pr-default-layout-direction-core.md
extract pr-adaptor      > pr-default-layout-direction-adaptor.md
extract commit-core     > core-commit-msg.txt     # then add the blank line and the trailer
extract commit-adaptor  > adaptor-commit-msg.txt
```

Labels: `core-patch`, `core-newfile-utc`, `adaptor-patch`, `design-script`, `pr-core`, `pr-adaptor`,
`commit-core`, `commit-adaptor`. The round trip was checked after this file was written: the extracted patches pass
`git apply --check`, and the extracted files are byte-identical to the dry-run files.
