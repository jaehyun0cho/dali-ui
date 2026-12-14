# Phase 2c plan: keep the layout direction an application set on a root layer (Architect)

Stage: ARCHITECT, read-only. No source was edited, no branch was created or switched, nothing was committed, built
or run, and no scratch copy was made. The only file written is this plan.
The code and test blocks below were NOT compiled or executed. Read-only helps, none of which wrote a file: the new
code was piped through `clang-format --style=file` on stdin; the edits of section 5 were applied to the file contents
in memory, only to check that every `Before` block is unique and that the result is format-clean; the
design-document patch (Appendix D) was generated in memory by the script of Appendix C. Section 13 lists the checks.

Revision 2. This version carries the coordinator's decisions on the open questions of the first version: the
getter rule excludes a root layer the application has set (Q1), the "system direction applied" state is per root
layer instead of Core-wide (Q2), a root layer the application has set gets nothing from a system write (Q3,
confirmed), and the adaptor commit uses the new Change-Id (Q5). The public and integration doc wording (Q4) stays
for the user's final approval.

Citations are `path:line`. `[C]` = `/home/jae/dali/dali-core`, branch `KeepRootLayoutDirectionSetByApp` at `e920b0755`
(= `origin/devel/master`), clean. `[A]` = `/home/jae/dali/dali-adaptor`, branch `KeepRootLayoutDirectionSetByApp` at
`1275457bf`, clean. `[U]` = `/home/jae/dali/dali-ui`, `upstream_devel` at `49d7b0a4`. `[D]` =
`/home/jae/ai/locale-subtree-design.md`. Both working trees ARE the pre-patch baseline, so every citation is a
baseline citation.

Terms. b = the inherit bit `mInheritLayoutDirection`. d = `mLayoutDirection`. S = the "set state" of an actor,
`b ? INHERIT : d`. "system write" = the adaptor's write of the locale direction to a root layer. X = the system
direction, Y = a direction set by the application. Two per-root-layer states are new, both kept in
`ActorLanguageTable`:

- "app-set" = the application set `LAYOUT_DIRECTION` of this root layer to LTR or RTL and has not set `INHERIT` since;
- "system-applied" = a system write has been applied to this very root layer at least once (a call that was
  skipped because the root layer was app-set does not count).

## 0. Result in brief

Requirement (user-approved, R3 as refined by the decisions on Q1 and Q2), root layers only:

- R1 a root layer whose `LAYOUT_DIRECTION` the application set to LTR/RTL is not changed by system writes afterwards;
- R2 after the application sets `INHERIT` on it, system writes affect it again from the next one (no immediate change);
- R3 a root layer that is system-applied and not app-set returns LTR/RTL from `GetLayoutDirection()` and the
  `LAYOUT_DIRECTION` getter, never `INHERIT`; every other root layer (never written by the platform, or app-set) and
  every root layer of a Core-only program returns what it returned before;
- R4 everything else is identical to the baseline; legacy-property writes are not "set by the application".

Key decisions.

1. API: `void Dali::Integration::Scene::ApplySystemLayoutDirection(LayoutDirection::Type direction)`, a non-virtual
   member of the exported handle class (`[C] dali/integration-api/scene.h:78`). It forwards to
   `Internal::Scene::ApplySystemLayoutDirection()` and that to the new `Internal::Actor::ApplySystemLayoutDirection()`
   of the scene's root layer. Alternatives and the reasons are in 5.1.
2. Record: `ActorLanguageTable` gains one map, `std::unordered_map<const Actor*, RootEntry> mRootEntries`, whose
   entry holds the two per-root-layer states (`setByApplication`, `systemApplied`). `~Actor` erases the entry of a
   root layer. There is no Core-wide flag.
3. Application path: the `LAYOUT_DIRECTION` case of the property handler converts the value with a small local
   helper, records app-set for a root layer (LTR/RTL: set, `INHERIT`: cleared; also when nothing changes; before any
   callback), and then calls the new `Actor::PropertyHandler::SetLayoutDirectionIfChanged()`, which compares with S
   and calls the unchanged `Actor::SetLayoutDirection()`.
4. System path: `Actor::ApplySystemLayoutDirection()` returns if the root layer is app-set (nothing happens, and the
   root layer does not become system-applied). Otherwise it marks the root layer system-applied and repeats
   `Object::SetProperty()` statement by statement: handle, `SetLayoutDirectionIfChanged()`, `OnPropertySet()`,
   `PropertySetSignal` with the INTEGER value built from `LayoutDirection::Type`.
5. Getter: `(b && !(mIsRoot && system-applied && !app-set)) ? INHERIT : d`. It stays inline; only a root layer with
   b set pays one out-of-line call with one hash lookup (5.5).
6. dali-adaptor: the two `SetProperty(LAYOUT_DIRECTION, mRootLayoutDirection)` calls become
   `GetScene().ApplySystemLayoutDirection(mRootLayoutDirection)`. `mRootLayoutDirection`, the loop, the call order and
   the phase 1 hunks stay.
7. Legacy properties: code untouched.
8. UTCs: new `utc-Dali-SystemLayoutDirection.cpp` (19 cases), one case appended to the internal table UTC.

Parity result (section 3). On a root layer that is not app-set, every write, comparison, signal and relayout request
is the baseline one: the comparison expression is literally the baseline getter expression, and the system path
executes the same statements in the same order. The only differences are R1 (an app-set root layer is skipped: no
state change, no `LayoutDirectionChangedSignal`, no `OnPropertySet`/`PropertySetSignal`, no relayout request), R2 (it
is released by `INHERIT`) and R3 (the getter of a root layer with b set that is system-applied and not app-set). One
hazard path is safer (row G6).

Findings on the approved design (section 4). No point is wrong. Two needed a refinement, which the plan carries:

- F-1 (point 2) "record also when the value does not change" cannot be built on the existing
  `Scripting::GetEnumerationProperty()` call: it returns false both for an unchanged and for an unconvertible value
  (`[C] dali/devel-api/scripting/scripting.h:133-141`). The plan converts the value in the handler (5.6).
- F-2 (points 2 and 7) "`INHERIT` clears app-set" must not depend on the comparison either: after
  `INHERIT_LAYOUT_DIRECTION_LEGACY = true` on an app-set root layer the application's `INHERIT` compares equal to S.

Decided since the first version: F-3 (getter rule) by Q1 and Q2, F-4 (no `PropertySetSignal` on an app-set root
layer) by Q3. One reading of Q2 is mine and should be confirmed (I-1 in section 4): a call that is skipped because
the root layer is app-set does not make the root layer system-applied.

Size: dali-core 11 product files (23 exact edits) and 3 test files; dali-adaptor 1 file (2 edits); dali-ui none.

## 1. Scope

### 1.1 Repositories and branches (already prepared; the Implementer does not switch)

| Repository | Branch, commit | Notes |
|---|---|---|
| dali-core `[C]` | `KeepRootLayoutDirectionSetByApp` = `e920b0755`, clean | `AddDefaultLayoutDirection` (`7b5d8c184`), `AddDefaultLayoutDirection2`, `stash@{0}` and `/home/jae/ai/locale-impl/phase2b-core-uncommitted.diff` stay untouched. `build/scripts/dali_env` is never staged. |
| dali-adaptor `[A]` | `KeepRootLayoutDirectionSetByApp` = `1275457bf`, clean | `UseDefaultLayoutDirection`, `UseDefaultLayoutDirection2`, `AddTranslationApi`, `AddActorLanguage` stay untouched. |
| dali-ui `[U]` | `upstream_devel` = `49d7b0a4` | no change (6.6) |

### 1.2 dali-core files

| File | Edit ids | Change |
|---|---|---|
| `dali/integration-api/scene.h` | c1, c2 | include `actor-enumerations.h`; declare `ApplySystemLayoutDirection()` with its doc |
| `dali/integration-api/scene.cpp` | c3 | forward to the implementation |
| `dali/internal/event/common/scene-impl.h` | c4 | declare `ApplySystemLayoutDirection()` |
| `dali/internal/event/common/scene-impl.cpp` | c5 | forward to the root layer |
| `dali/internal/event/actors/actor-language-table.h` | c6-c10 | class doc, four methods, entry count getter, `struct RootEntry`, one member |
| `dali/internal/event/actors/actor-language-table.cpp` | c11 | four functions, one line in `RemoveActor()` |
| `dali/internal/event/actors/actor-impl.h` | c12-c14 | getter; `ApplySystemLayoutDirection()`; private `IsFollowingSystemLayoutDirection()` |
| `dali/internal/event/actors/actor-impl.cpp` | c15, c16 | `~Actor` condition; the two new functions |
| `dali/internal/event/actors/actor-property-handler.h` | c17 | declare `SetLayoutDirectionIfChanged()` |
| `dali/internal/event/actors/actor-property-handler.cpp` | c18-c20 | include; conversion helper and `SetLayoutDirectionIfChanged()`; the `LAYOUT_DIRECTION` case |
| `dali/public-api/actors/actor.h` | c21-c23 | doc only: `LAYOUT_DIRECTION`, `SetLayoutDirection()`, `GetLayoutDirection()` |
| `automated-tests/src/dali/CMakeLists.txt` | t1 | register the new UTC file |
| `automated-tests/src/dali/utc-Dali-SystemLayoutDirection.cpp` | t2 | new file, Appendix A |
| `automated-tests/src/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp` | t3 | one case appended, Appendix B |

Not changed in dali-core: `Actor::SetLayoutDirection()`, `Actor::SetInheritLayoutDirectionEnabled()`
(`dali/internal/event/actors/actor-impl.cpp:2050-2074`), the walk (`actor-parent-impl.cpp:708-727`), both legacy
property cases (`actor-property-handler.cpp:573-590`, `:1513-1524`), `Object::SetProperty()`
(`dali/internal/event/common/object-impl.cpp:399-515`), `Layer::NewRoot` (`layer-impl.cpp:105-126`), `Integration::Core`,
`core-impl.*`, `dali/public-api/actors/actor.cpp`, `actor-enumerations.h`, `file.list` (no new product file).
No friend class, no virtual function, no data member in `Actor`, `Layer` or `Scene`.

### 1.3 dali-adaptor files

| File | Edit ids | Change |
|---|---|---|
| `dali/internal/adaptor/common/adaptor-impl.cpp` | a1, a2 | `AddWindow` and the loop of `SetRootLayoutDirection` call the new API |

Not changed: `adaptor-impl.h` (the docs at `:321-328`, `:456-460` and the member comment at `:807` stay true), the
phase 1 hunks of `1275457bf` (`adaptor-impl.cpp:353-354`, `:1590-1592`, the accessibility bridge).

### 1.4 Documents written by the Implementer (nothing is applied to the design document)

- `/home/jae/ai/locale-impl/phase2c-design-doc.diff` (Appendix D, NOT applied)
- `/home/jae/ai/pr-keep-root-layout-direction-core.md`, `/home/jae/ai/pr-keep-root-layout-direction-adaptor.md` (7.3)
- `/home/jae/ai/locale-impl/phase2c-commit-msgs.md` (7.4)
- `/home/jae/ai/locale-impl/phase2c-impl.md` (report)

## 2. Facts read in this session

Core.

- F1 State. `mIsRoot` is a const bit, true for `ROOT_LAYER` only (`[C] dali/internal/event/actors/actor-impl.h:2651`,
  `actor-impl.cpp:1607`; `IsRoot()` `actor-impl.h:131-134`). b starts true (`actor-impl.h:2666`, `actor-impl.cpp:1621`),
  d starts `LEFT_TO_RIGHT` (`actor-impl.h:2682`, `actor-impl.cpp:1635`). `Actor::PropertyHandler` is a nested struct
  (`actor-impl.h:2695`, defined in `actor-property-handler.h:31-73`) and already reads and writes both fields
  (`actor-property-handler.cpp:576-577`). The existing friends are `ActorParentImpl` and `ActorSizer`
  (`actor-impl.h:2698-2699`); none is added.
- F2 Getter. `Internal::Actor::GetLayoutDirection()` is inline and returns `b ? INHERIT : d`
  (`actor-impl.h:2274-2280`). Its only callers in `dali/` are the property setter (`actor-property-handler.cpp:565`),
  the property getter (`:1507-1511`) and the public getter, which is out of line and only forwards
  (`dali/public-api/actors/actor.cpp:705-708`) (`grep -rn "GetLayoutDirection()" dali/`). The current-value path ends
  in the same property getter: `Object::GetCurrentProperty` calls `GetDefaultPropertyCurrentValue`
  (`dali/internal/event/common/object-impl.cpp:581-590`), which falls back to the cached value
  (`actor-impl.cpp:1960-1971`) because `GetCurrentPropertyValue` has no `LAYOUT_DIRECTION` case
  (`actor-property-handler.cpp:1645-1655`, default branch `:1846-1851`). `GetEffectiveLayoutDirection()` returns d
  (`actor-impl.h:2282-2288`). Legacy getters: `LAYOUT_DIRECTION_LEGACY` = d, `INHERIT_LAYOUT_DIRECTION_LEGACY` = b
  (`actor-property-handler.cpp:1513-1524`).
- F3 Setter. `LAYOUT_DIRECTION` (`actor-property-handler.cpp:563-571`) starts from `actor.GetLayoutDirection()` and calls
  `Actor::SetLayoutDirection` only if `Scripting::GetEnumerationProperty` returns true. That template
  (`dali/devel-api/scripting/scripting.h:106-142`) converts an INTEGER with `Get(int)` (`:113-121`), a STRING with
  `EnumStringToInteger` (`:122-131`), ignores other types, and returns true only if converted AND different from the
  seed (`:133-141`). `EnumStringToInteger` is exported (`scripting.h:67`) and logs
  `"Unknown enumeration string"` when nothing matches (`dali/devel-api/scripting/scripting.cpp:37-86`, log `:81-84`).
  `Actor::SetLayoutDirection` (`actor-impl.cpp:2050-2061`): `INHERIT` -> `SetInheritLayoutDirectionEnabled(true)`,
  otherwise b is cleared and the walk runs with `set = true`. `SetInheritLayoutDirectionEnabled` (`:2063-2074`) walks
  only `if(inherit && mParent)`, so a root layer set to `INHERIT` keeps d. The only callers of these two functions are
  the handler (`actor-property-handler.cpp:568`, `:588`) and `SetLayoutDirection` itself (`actor-impl.cpp:2054`).
  The public `Dali::Actor::SetLayoutDirection()` goes through `SetProperty` (`dali/public-api/actors/actor.cpp:700-703`,
  convention comment `:154-168`). `Object::SetDefaultProperty` is called from `Object::SetProperty` only
  (`object-impl.cpp:408`; `grep -rn "SetDefaultProperty("`).
- F4 Legacy setters. `LAYOUT_DIRECTION_LEGACY` clears b and walks if the value differs from d
  (`actor-property-handler.cpp:573-584`); `INHERIT_LAYOUT_DIRECTION_LEGACY` calls `SetInheritLayoutDirectionEnabled`
  (`:586-590`). Neither calls the getter. They exist for the NUI binding (`dali/devel-api/actors/actor-devel.h:186-200`).
- F5 The walk, `ActorParentImpl::InheritLayoutDirectionRecursively(direction, set)` (`actor-parent-impl.cpp:708-727`):
  if the owner inherits or `set`, a different direction is stored, `LayoutDirectionChangedSignal` is emitted
  (`actor-impl.cpp:1407-1410`, helper `:366-374`) and `RelayoutRequest()` is called (`actor-sizer.cpp:623-636`); then it
  always recurses into the children. A child takes its parent's direction when added (`actor-parent-impl.cpp:136`).
- F6 `Object::SetProperty` (`object-impl.cpp:399-515`): `Dali::Handle handle(this)` (`:402`), `SetDefaultProperty` for a
  default property (`:406-409`), then the tail (`:505-514`): `OnPropertySet(index, value)` and, if the signal is not
  empty, `mPropertySetSignal.Emit(handle, index, value)`, whether or not the value changed or was valid.
  `Handle::SetProperty` only forwards (`dali/public-api/object/handle.cpp:102-105`). For a root layer the virtual
  `SetDefaultProperty` is `Layer::SetDefaultProperty` -> `Actor::SetDefaultProperty` -> the handler
  (`layer-impl.cpp:359-364`, `actor-impl.cpp:1942-1945`); a root layer is always exactly `Internal::Layer`
  (`layer-impl.cpp:112`). `OnPropertySet` is a protected virtual with an empty body (`object-impl.h:493-495`),
  overridden only by `CameraActor` and `CustomActor` (`camera-actor-impl.h:284`, `custom-actor-internal.h:196`), so it
  does nothing for a root layer (`class Layer : public Actor`, `layer-impl.h:39`). `PropertySetSignal()` is public
  (`object-impl.h:446`, `object-impl.cpp:1129-1132`); its type is
  `Signal<void(Handle, Property::Index, const Property::Value&)>` (`dali/public-api/object/handle.h:79`). A
  `Property::Value` built from an enumeration is an INTEGER (`dali/public-api/object/property-value.h:211-213`).
- F7 Table and Core lifetime. `ActorLanguageTable::Get()` returns the table of the Core on this thread or nullptr
  (`actor-language-table.cpp:52-56`); `EventThreadServices::IsCoreRunning()` is the same thread-local pointer test
  (`event-thread-services.cpp:32-35`, `thread-local-storage.cpp:103-117`). The table is created in the Core constructor
  after the thread-local storage and before any actor can exist (`dali/internal/common/core-impl.cpp:185`, `:213`).
  `~Core` first clears the thread-local pointer (`:234-239`), then releases the scenes (`:250`), and resets the table
  last (`:270`). `~Actor` touches the table only inside `if(IsCoreRunning())` and only for language entries
  (`actor-impl.cpp:1664-1674`); `RemoveActor` erases by pointer (`actor-language-table.cpp:169-182`). The table
  already includes `<unordered_map>` and keys two maps by actor pointer (`actor-language-table.h:23`, `:189-190`).
- F8 Scenes and root layers. `Scene::Initialize` registers the scene (`dali/internal/event/common/scene-impl.cpp:123`),
  creates the root layer (`:131-133`), sets its resize policy (`:138`) and adds the default camera (`:143-145`).
  `Layer::NewRoot` does not call `Initialize()` (`layer-impl.cpp:105-126`), so a root layer is not announced by
  `ObjectCreatedSignal`. `~Scene` unparents the children and releases the root layer (`scene-impl.cpp:93-99`); a root
  layer can outlive its scene through a handle. `~Layer` (root) and `~Actor` do Core work only while Core runs
  (`layer-impl.cpp:143-155`, `actor-impl.cpp:1664`). `Scene::GetRootLayer` `scene-impl.cpp:265-268`; `mRootLayer` is a
  `LayerPtr` (`scene-impl.h:517`). `Integration::Scene` methods call `GetImplementation(*this)`, which asserts on an
  empty handle (`scene-impl.h:573-578`); `Internal` is a hidden namespace (`dali/integration-api/scene.h:44-47`).
- F9 Nested emission. `BaseSignal::EmitInternal` drops an `Emit()` made while the same signal is emitting, with an
  error log (`dali/public-api/signals/base-signal.cpp:72-116`, `:406-413`).
- F10 `actor-enumerations.h` includes only `dali-common.h` (`dali/public-api/actors/actor-enumerations.h:21`);
  `LayoutDirection::Type` is an unscoped enumeration with LTR = 0, RTL = 1, INHERIT = 2 (`:95-108`).

Adaptor.

- F11 System writes. `SetRootLayoutDirection` stores `mRootLayoutDirection` and writes every entry of `mWindows`
  with `root.SetProperty(Dali::Actor::Property::LAYOUT_DIRECTION, mRootLayoutDirection)`
  (`[A] dali/internal/adaptor/common/adaptor-impl.cpp:1636-1644`, write `:1642`). Callers: `SetupSystemInformation`, only
  when the system settings exist and the locale is not empty (`:421-439`, call `:437`; `Start` calls it right after
  its state check, `:342-350`), and `UpdateLocale` (`:1579-1593`, call `:1587`, before `LocaleChangedSignal` `:1588` and
  `SetDefaultLanguage` `:1592`). `AddWindow` writes the new root layer after `SetAdaptor` and before the window is
  stored (`:700-721`, write `:705-706`). `mRootLayoutDirection` starts as LTR (`:1627`); `Locale::GetDirection` returns
  LTR or RTL only (`dali/internal/system/common/locale-utils.h:34-39`). No other code in `dali/` of the adaptor writes or
  reads the set direction of a root layer (`grep -rn "LAYOUT_DIRECTION\|SetLayoutDirection\|GetLayoutDirection"`).
- F12 Windows and scenes. The scene is created in `SceneHolder::SetAdaptor`
  (`[A] dali/integration-api/adaptor-framework/scene-holder-impl.cpp:259-347`, `Scene::New` `:324`), called for the default
  window in `Adaptor::Initialize` (`adaptor-impl.cpp:228`, also `:154`, `:173`) and for other windows in `AddWindow`
  (`:703`). `SceneHolder::GetRootLayer()` returns `mScene.GetRootLayer()` or an empty layer (`scene-holder-impl.cpp:168-171`);
  `GetScene()` returns `mScene` by value (`:198-201`, declaration `scene-holder-impl.h:129`, member `:624`, `scene.h`
  included `:28`). `mWindows` is `std::vector<SceneHolder*>` (`adaptor-impl.h:765`, `:781`). A destroyed window erases
  itself from that vector (`scene-holder-impl.cpp:122-150`, `adaptor-impl.cpp:752-764`).
- F13 No adaptor UTC reaches `AddWindow`, `SetRootLayoutDirection`, `SetApplicationLocale` or
  `NotifyLanguageChanged` (`grep` over `[A] automated-tests/src`: only `utc-Dali-Locale.cpp` mentions `LayoutDirection`,
  for `GetDirection`).

Tests and dali-ui.

- F14 Harness. `TestApplication::CreateCore` calls `Integration::Core::New` (`[C]
  automated-tests/src/dali/dali-test-suite-utils/test-application.cpp:55-76`); `CreateScene` calls
  `Integration::Scene::New` with a `TestRenderSurface` (`:78-90`); `InitializeCore` calls `SceneCreated()`,
  `Initialize()`, `ProcessEvents()` (`:92-97`). No platform code runs, so nothing applies a system direction unless a
  test calls the new API. The destructor deletes Core while the scene handles are still alive (`:99-108`), so the root
  layer of the application scene is always destroyed after Core. Extra scenes are created as in `UtcDaliSceneDiscard`
  (`automated-tests/src/dali/utc-Dali-Scene.cpp:871-921`), which also shows that a root layer kept by a handle is
  destroyed while Core runs after `RemoveSceneObject()`, `Discard()`, `Reset()`.
- F15 Existing core UTCs that touch the layout direction use plain actors, never a root layer:
  `utc-Dali-Actor.cpp:11489-11578`, `:11580-11628`, `:11650-11678`, `:17893-17911`, `:18031-18046`,
  `utc-Dali-ActorLanguage.cpp:335-362`, `:1277-1304`, `utc-Dali-CameraActor.cpp:1442-1444`, `utc-Dali-Animation.cpp:14569`
  (`grep -rn "LAYOUT_DIRECTION\|LayoutDirection" automated-tests/src`).
- F16 dali-ui product code reads the SET direction only of View children, once per child while it invalidates a
  subtree after a direction change (`[U] dali-ui-foundation/internal/views/view/view-data-impl.cpp:6478`), and reads
  root layers only through `GetEffectiveLayoutDirection()`
  (`dali-ui-foundation/internal/text/controller/text-controller-impl.cpp:749`, `integration-api/label-impl.cpp:4107`,
  `input-field-impl.cpp:2004`, `input-editor-impl.cpp:2035`). A line grep for `SetLayoutDirection(` or
  `Property::LAYOUT_DIRECTION` together with root, window, scene, stage or layer finds one View
  (`dali-ui-components/internal/markdown/markdown-component.cpp:747`). The one UTC helper that writes a root layer
  writes an explicit direction (`automated-tests/src/dali-ui-foundation-internal/utc-Dali-TextLayoutDirection-internal.cpp:147-154`).
  The grep is a line filter, not a proof.

## 3. Parity matrix

Legend. GL = `GetLayoutDirection()` and the `LAYOUT_DIRECTION` getter (cached and current). GE =
`GetEffectiveLayoutDirection()` and the `LAYOUT_DIRECTION_LEGACY` getter. LI = the `INHERIT_LAYOUT_DIRECTION_LEGACY`
getter. LDCS+RR = `LayoutDirectionChangedSignal` followed by `RelayoutRequest()` on every actor whose direction
changes: the root layer first, then the inheriting descendants in child order (F5). PSS(v) = `OnPropertySet` and
`PropertySetSignal` on the root layer with `LAYOUT_DIRECTION` and v, once per write, after the walk (F6).
write(v) = what `SetProperty(LAYOUT_DIRECTION, v)` does: if v differs from S, `SetLayoutDirection(v)`; then PSS(v).
Last column: `=` identical to the baseline.

| # | Situation | Baseline | 2c | Difference |
|---|---|---|---|---|
| A1 | Root layer nobody has written: Core without platform calls, default window before `Start`, `Start` with an empty locale | GL `INHERIT`, GE LTR, LI true | same | = |
| A2 | Root layer after a system write X, not set by the application | GL X, GE X, LI false | same; system-applied | = |
| A3 | Root layer set by the application to Y | GL Y, GE Y, LI false | same; app-set | = |
| A4 | System-applied root layer set to Y and then to `INHERIT` by the application, before the next system write | GL `INHERIT`, GE Y, LI true | GL Y; GE Y, LI true | R3 |
| A5 | The same on a root layer that is not system-applied: no system write reached it, or every call was skipped because it was app-set | GL `INHERIT`, GE Y, LI true | same | = |
| A6 | Root layer the platform has not written, after a system write to ANOTHER root layer (default window with an empty locale after `AddWindow`) | GL `INHERIT`, GE LTR, LI true | same | = (Q2) |
| A7 | Actors that are not root layers, with or without a parent | GL `INHERIT` while they inherit | same | = |
| B1 | `Start`, locale not empty, default root layer not set by the application | write(X): b cleared; LDCS+RR on the root layer and its inheriting descendants if X is RTL; PSS(X) | same; the root layer becomes system-applied | = |
| B2 | `Start`, root layer set to Y by the application before `Start` | write(X): overwritten with LDCS+RR if Y differs; PSS(X) | nothing; the root layer does not become system-applied | R1 |
| B3 | `Start` with an empty locale or without system settings | no write | no call | = |
| B4 | `AddWindow`, new root layer | write(`mRootLayoutDirection`): b cleared; LDCS+RR on the root layer and the default camera if RTL; PSS | same; the new root layer becomes system-applied, no other root layer is touched | = |
| B5 | `UpdateLocale`, direction changes X -> X', root layer not set by the application | LDCS+RR on the root layer and its inheriting descendants; PSS(X') | same | = |
| B6 | `UpdateLocale`, direction unchanged, root layer not set by the application | no walk; PSS(X) | same | = |
| B7 | `UpdateLocale`, root layer set by the application to Y | overwritten with LDCS+RR if Y differs from X'; PSS(X') always | nothing | R1 (Q3) |
| B8 | `UpdateLocale`, root layer set back to `INHERIT` by the application (b set, d = Y) | write(X'): b cleared; LDCS+RR if Y differs from X'; PSS(X') | same | = (this is R2) |
| B9 | Several windows | every root layer in `mWindows` order, each as B5-B8 | same order; app-set root layers skipped | = or R1 per root layer |
| C1 | Application sets V different from S (public setter, `SetProperty` INTEGER, `SetProperty` STRING: one path, F3) | state change, LDCS+RR if d differs, PSS(V); overwritten at the next system write | same now; app-set, so kept | = now, R1 later |
| C2 | Application sets V equal to S (e.g. the X the platform applied) | no state change, PSS(V); overwritten at the next system write | same now; app-set, so kept | = now, R1 later |
| C3 | Application sets V equal to d on a root layer that inherits | b cleared, no LDCS, PSS(V) | same now; app-set | = now, R1 later |
| C4 | Application sets `INHERIT` on a root layer with b clear | b set, d kept, no LDCS, PSS(`INHERIT`) | same; app-set cleared; GL as A4 or A5 | = (R2), GL R3 if system-applied |
| C5 | Application sets `INHERIT` on a root layer that already inherits | nothing changes, PSS(`INHERIT`) | same; app-set cleared | = |
| C6 | Application sets a value that cannot be converted (unknown string, other type) | nothing set, one error log for an unknown string, PSS(value) | same; app-set unchanged | = |
| C7 | Application sets an INTEGER that is no enumerator (e.g. 3) | stored as a direction (existing behaviour) | same; app-set because it is not `INHERIT` | = now, R1 later |
| D1 | Root layer not set by the application: `LAYOUT_DIRECTION_LEGACY` = V | b cleared, LDCS+RR if d differs, PSS; overwritten at the next system write | same | = |
| D2 | Root layer not set by the application: `INHERIT_LAYOUT_DIRECTION_LEGACY` = true | b set, GL `INHERIT`; next system write as B8 | b set; GL d if the root layer is system-applied, else `INHERIT`; next system write as B8 | = , GL R3 if system-applied |
| D3 | App-set root layer: `LAYOUT_DIRECTION_LEGACY` = V | d = V now; overwritten at the next system write | d = V now; stays app-set, so V is kept | R1 |
| D4 | App-set root layer: `INHERIT_LAYOUT_DIRECTION_LEGACY` = true | b set, GL `INHERIT`; the next system write sets X and clears b | b set, GL `INHERIT`; stays app-set, so skipped | = now (Q1), R1 later |
| D5 | Legacy getters in every state | GE = d, LI = b | same code | = |
| E1 | Core-only program (the new API is never called) | - | no root layer is ever system-applied and nothing is skipped: all getters, writes and signals as the baseline | = |
| F1 | Root layer destroyed while Core runs | - | its entry is erased in `~Actor` | = |
| F2 | Core destroyed before the root layer (`TestApplication`, a handle that outlives Core) | `~Actor` skips Core work | same; the table dies with Core, its pointers are never dereferenced | = |
| F3 | Root layer kept by a handle after its scene is destroyed | usable as before | same; the entry lives until the root layer is destroyed | = |
| G1 | A callback of a system write sets the same root layer | the nested write runs; the outer PSS(X) is still emitted afterwards | same sequence; the root layer is app-set from then on | = now, R1 later |
| G2 | A callback of a system write sets the root layer of a window that is not reached yet | overwritten when reached, PSS | skipped when reached | R1 |
| G3 | A callback starts another system update | per root layer the same statements; a nested PSS on a root layer whose signal is emitting is dropped (F9) | same | = |
| G4 | A callback of an application write starts a system update | the nested system write changes the root layer inside the application's write | skipped: app-set is recorded before the application's direction is set | R1 |
| G5 | A callback adds or removes a window during the loop | the loop over `mWindows` is the adaptor's; a removed window already invalidates it (F12) | same loop | = |
| G6 | A callback releases the scene whose root layer is being written | the root layer is kept by the handle; the scene is destroyed inside the callback | the root layer is kept; the scene also lives until the call returns (temporary handle of `GetScene()`) | hazard path only, safer |
| H1 | When the platform writes | `Start` with a non-empty locale, `AddWindow`, every `UpdateLocale` | same call sites and order (5.9) | = |

Why only R1-R3 remain.

- Comparison (design points 4 and 5). The baseline setter calls `SetLayoutDirection(v)` iff the value was converted
  and `GetLayoutDirection() != v` (F3), and `GetLayoutDirection()` is S (F2). 2c calls it iff the value was converted
  and `v != S`, with S written out (c19). Same predicate on the same b and d, for every actor, whatever the table
  holds. The new getter is read by the property getter and the public getter only (c12; the setter no longer calls
  it), so the getter rule cannot change any set or compare outcome. Both legacy setters never used the getter (F4).
- Conversion. `GetLayoutDirectionValue()` (c19) accepts what `GetEnumerationProperty` accepts and nothing else: an
  INTEGER through `Get(int)`, a STRING through `EnumStringToInteger` with the same table, one call, hence one error
  log for an unknown string; the result is `static_cast<LayoutDirection::Type>` of the same integer (F3).
- System path. `Actor::ApplySystemLayoutDirection()` (c16) runs, for a root layer that is not app-set, the statements
  of `Object::SetProperty()` in the same order (F6): handle, the shared comparison and `SetLayoutDirection`,
  `OnPropertySet`, `PropertySetSignal` with the INTEGER value. The virtual dispatch it skips ends in the same handler
  for a root layer (F6). By induction over the operations, b and d of every actor evolve exactly as in the baseline as
  long as no system write hits an app-set root layer; every signal has the same arguments at the same point.
- Getter. The baseline expression is kept except for a root layer with b set that is system-applied and not app-set.
  A root layer the platform has never written, a root layer of a Core-only program and an app-set root layer take the
  baseline branch (rows A1, A5, A6, D4, E1).
- What differs: a system write on an app-set root layer returns before the first statement (R1); the application's
  `INHERIT` clears app-set (R2); the getter case just named (R3).

Sub-cases of R1 worth seeing: in B2 and B7 the baseline emitted PSS(X) on the root layer also when its direction
already equalled X; 2c emits nothing on an app-set root layer (Q3). C2/G1: application code that writes back a
direction it read from the root layer (save and restore, copying one root layer to another) makes the root layer
app-set; in the baseline such a write had no lasting effect. The only way back is `INHERIT`.

## 4. Review of the approved design

| Point | Verdict | Evidence, and what the plan does |
|---|---|---|
| 1 Record in `ActorLanguageTable`, per root layer, erased by `~Actor` | correct | `IsCoreRunning()` and `ActorLanguageTable::Get() != nullptr` are the same test, and `~Core` clears that pointer before it releases the scenes and resets the table last (F7): a root layer destroyed during or after Core destruction never reaches the table, and the table's pointers are only compared, never dereferenced. While Core runs, `~Actor` erases the entry (c15), so an address cannot be reused with a stale entry. c6-c11, c15. |
| 2 Record in the `LAYOUT_DIRECTION` setter, root layers only | correct, with F-1 and F-2 | c19, c20. App-set is recorded before `SetLayoutDirection()`, whose callbacks may run a system write (row G4). |
| 3 New integration API that repeats `SetProperty` without recording app-set | correct; the Core-wide flag is replaced (Q2) | `OnPropertySet` and `PropertySetSignal()` are reachable from an `Actor` member (F6). Cleaner as an internal `Actor` method that shares the comparison with the handler (5.5, 5.6). The call marks its own root layer system-applied when it is applied, not when it is skipped (I-1); without a Core on the thread it is a plain write. |
| 4 Getter | revised by Q1 and Q2 | Root layer, b set, system-applied and not app-set -> d. c12, c14, c16. |
| 5 Setter compares with S | correct and necessary | With the getter rule alone, a system-applied root layer with b set would return d, the write of V = d (rows B8, C3) would compare equal, `SetLayoutDirection` would not run and b would stay set: LI would differ from the baseline. Proof in section 3. c19. |
| 6 Adaptor: only the two calls | correct | F11. With a `Scene` method the local `root` of the loop has no use left and is removed with its call (a2); nothing else moves. |
| 7 Legacy properties untouched | correct | Rows D1, D2, D5: identical on a root layer that is not app-set, because the system write still happens and compares with S. Rows D3, D4: an app-set root layer stays app-set and skipped; it is released by `LAYOUT_DIRECTION = INHERIT` only (F-2), and its getter is the baseline one (Q1). NUI writes the legacy properties (F4), so a root layer used through NUI alone is never app-set. NUI is not on this machine; whether it ever writes `Actor::Property::LAYOUT_DIRECTION` on a root layer could not be checked. |
| 8 No friend, no virtual, ABI-safe, language never decides | satisfied | Section 8. |

Refinements the plan carries.

- F-1 Conversion (point 2). `GetEnumerationProperty` cannot tell "same value" from "not converted" (F3). Calling it
  a second time with another seed would tell them apart, but it would log `"Unknown enumeration string"` twice for an
  unknown string on a root layer, a difference outside R1-R3. The plan converts once in the handler with
  `GetLayoutDirectionValue()` (c19); the Reviewer should compare it with `scripting.h:106-142`.
- F-2 Clearing app-set must not depend on the comparison. Sequence: application sets RTL (app-set), a legacy write
  sets `INHERIT_LAYOUT_DIRECTION_LEGACY = true` (b set, still app-set, point 7), application sets `INHERIT`: S is
  already `INHERIT`, so `SetLayoutDirection` is not called. If app-set were cleared only on a change, this root layer
  could be released only by setting LTR/RTL and then `INHERIT`. c20 records before, and independent of, the
  comparison. Pinned by `...GetterSetByApplicationP` and `...LegacyPropertiesSetByApplicationP`.
- F-5 Scene lifetime (row G6). The adaptor expression `window->GetScene().ApplySystemLayoutDirection(...)` holds a
  scene handle for the call; the baseline held only the root layer. It matters only if a callback destroys the window
  that is being written, which in the loop already invalidates the iteration (F12). Safer, not a requirement change.

Decisions on the open questions of the first version, and how the plan implements them.

- Q1 (was F-3 i) A root layer the application has set is excluded from the getter rule. An app-set root layer whose
  inherit bit a legacy write turned on returns `INHERIT`, as in the baseline (row D4). Implemented by the
  `!setByApplication` term of `ActorLanguageTable::IsFollowingSystemLayoutDirection()` (c11); case
  `...GetterSetByApplicationP`.
- Q2 (was F-3 ii) The state "the platform has applied a system direction" is per root layer. A root layer qualifies
  for the getter rule only after a system write has been applied to itself. The default window of an application
  started with an empty locale keeps returning `INHERIT` after `AddWindow` wrote LTR to another window (row A6).
  Implemented by `RootEntry::systemApplied`, set in `Actor::ApplySystemLayoutDirection()` for its own root layer
  only (c9, c11, c16); case `...GetterOtherSceneP`. There is no Core-wide flag.
- Q3 (was F-4) Confirmed: an app-set root layer gets nothing from a system write, including no `PropertySetSignal`.
- Q5 The adaptor commit uses the new Change-Id (7.4).
- Q4 The doc wording stays open for the user (section 12).

One reading of Q2 that I made and that should be confirmed.

- I-1 A call that is skipped because the root layer is app-set does not make the root layer system-applied. Reason:
  nothing was applied to it (R1), and the rule is "identical to the baseline apart from R1-R3". Consequence: a root
  layer the application set before the first system write reached it, and then set back to `INHERIT`, returns
  `INHERIT` until the next system write, exactly as in the baseline (row A5); from that write on it is
  system-applied. The other reading ("every call counts") would return the application's last direction in that
  window. Pinned by `...GetterSkippedCallP`; changing the reading is moving one statement in c16.

Consequences the user should know (not defects).

- C-1 Writing back a value read from the root layer makes it app-set (end of section 3).
- C-2 `INHERIT` on a root layer takes effect at the next system write, as in the baseline. If the system locale never
  changes again, the root layer keeps the direction it had.
- C-3 Core and adaptor must be released together: the adaptor needs the new symbol.

## 5. Code changes

All edits are exact replacements on the baseline trees. Each `Before` block occurs exactly once in its file (checked
read-only, section 13). `After` blocks were formatted with the repository `.clang-format`.

### 5.1 The integration API: name and placement

Chosen: `void Dali::Integration::Scene::ApplySystemLayoutDirection(LayoutDirection::Type direction);`

| Alternative | Verdict |
|---|---|
| Member of `Integration::Scene` taking the direction (chosen) | The scene owns the root layer (F8), so the call cannot address anything else and needs no rule for other actors. No new file, one exported non-virtual symbol. The adaptor already has `SceneHolder::GetScene()` (F12). |
| Free function `Integration::ApplySystemLayoutDirection(Layer rootLayer, ...)` in a new `*-integ.h` | Two new files and a `file.list` entry; needs a rule for a layer that is not a root layer. Its one advantage is the exact baseline handle lifetime (F-5). Rejected. |
| `Integration::Core` member that walks all scenes | Moves the loop into Core and removes the `AddWindow` write: the timing of the writes changes (R4, point 6). This is the phase 2 shape. Rejected. |
| A devel property written by the adaptor | New property surface for applications and bindings; `PropertySetSignal` would carry another index (R4). Rejected. |

Name. `Apply...` because nothing is stored: the call is an action on the root layer. `System` names the source and
separates it from what the application sets. `SetSystemLayoutDirection` reads like a stored value with a getter;
`SetRootLayoutDirection` hides the rule that an application value wins; `SetDefaultLayoutDirection` is the phase 2
concept, which 2c does not have.

The direction is not validated. The adaptor passes LTR or RTL only (F11); any value is handled as the property
setter handles it, which keeps "exactly what `SetProperty` does" literally true and adds no branch.

### 5.2 `Integration::Scene`

#### c1 `dali/integration-api/scene.h` (include)

Before:

```cpp
#include <dali/graphics-api/graphics-render-target-create-info.h>
#include <dali/public-api/events/gesture-enumerations.h>
```

After:

```cpp
#include <dali/graphics-api/graphics-render-target-create-info.h>
#include <dali/public-api/actors/actor-enumerations.h>
#include <dali/public-api/events/gesture-enumerations.h>
```

#### c2 `dali/integration-api/scene.h` (declaration)

Before:

```cpp
  /**
   * @brief Returns the Scene's Root Layer.
   *
   * @return The root layer
   */
  Layer GetRootLayer() const;
```

After:

```cpp
  /**
   * @brief Returns the Scene's Root Layer.
   *
   * @return The root layer
   */
  Layer GetRootLayer() const;

  /**
   * @brief Applies the layout direction of the system to the root layer of the scene.
   *
   * The platform calls this for each scene, for example when a scene is added and when the system language
   * changes. Actor::Property::LAYOUT_DIRECTION of the root layer is set as Handle::SetProperty() sets it, with
   * the same notifications. The scene does not store the direction.
   *
   * A root layer whose Actor::Property::LAYOUT_DIRECTION the application has set to LayoutDirection::LEFT_TO_RIGHT
   * or LayoutDirection::RIGHT_TO_LEFT is not changed and not notified, until the application sets
   * LayoutDirection::INHERIT on it. DevelActor::Property::LAYOUT_DIRECTION_LEGACY and
   * DevelActor::Property::INHERIT_LAYOUT_DIRECTION_LEGACY do not count as set by the application.
   *
   * Once a call has been applied to the root layer of this scene, Actor::GetLayoutDirection() of that root layer
   * returns the direction the root layer uses instead of LayoutDirection::INHERIT, as long as the application has
   * not set a direction on it. The root layers of other scenes are not affected.
   * Multi-threading note: this method should be called from the main thread.
   * @param[in] direction The layout direction of the system: LayoutDirection::LEFT_TO_RIGHT or
   *                      LayoutDirection::RIGHT_TO_LEFT
   */
  void ApplySystemLayoutDirection(LayoutDirection::Type direction);
```

#### c3 `dali/integration-api/scene.cpp`

Before:

```cpp
Layer Scene::GetRootLayer() const
{
  return GetImplementation(*this).GetRootLayer();
}
```

After:

```cpp
Layer Scene::GetRootLayer() const
{
  return GetImplementation(*this).GetRootLayer();
}

void Scene::ApplySystemLayoutDirection(LayoutDirection::Type direction)
{
  GetImplementation(*this).ApplySystemLayoutDirection(direction);
}
```

### 5.3 `Internal::Scene`

#### c4 `dali/internal/event/common/scene-impl.h`

Before:

```cpp
  /**
   * @copydoc Dali::Integration::Scene::GetRootLayer
   */
  Dali::Layer GetRootLayer() const;
```

After:

```cpp
  /**
   * @copydoc Dali::Integration::Scene::GetRootLayer
   */
  Dali::Layer GetRootLayer() const;

  /**
   * @copydoc Dali::Integration::Scene::ApplySystemLayoutDirection
   */
  void ApplySystemLayoutDirection(LayoutDirection::Type direction);
```

#### c5 `dali/internal/event/common/scene-impl.cpp`

Before:

```cpp
Dali::Layer Scene::GetRootLayer() const
{
  return Dali::Layer(mRootLayer.Get());
}
```

After:

```cpp
Dali::Layer Scene::GetRootLayer() const
{
  return Dali::Layer(mRootLayer.Get());
}

void Scene::ApplySystemLayoutDirection(LayoutDirection::Type direction)
{
  // The root layer knows whether the application has set its layout direction.
  mRootLayer->ApplySystemLayoutDirection(direction);
}
```

### 5.4 `ActorLanguageTable`: one entry per root layer

One map keyed by the root layer holds both states (decision on Q2: "a per-root state map"), so the getter needs a
single lookup and `~Actor` erases a single entry. An entry is created by the first application set or the first
applied system write of a root layer and lives until the root layer is destroyed; an entry with both states false
means the same as no entry. The header already includes `<unordered_map>` (F7). The names are chosen so that the new
member fits the existing alignment: the longest type of the block stays
`std::unordered_map<const Actor*, ConstString>` and the longest declarator stays
`mDifferentLastNotifiedCount{0u};`, so no existing line is re-aligned (checked with clang-format on stdin).

#### c6 `dali/internal/event/actors/actor-language-table.h` (class doc)

Before:

```cpp
 * Owned by Core and used on the event thread only. An actor marks its entries with Actor::HasExplicitLanguage()
 * and Actor::HasLanguageSignal(), so Actor does not grow. Languages are uniqued ConstStrings; an empty language
 * is always the empty ConstString, so comparing two languages compares the strings.
 */
class ActorLanguageTable
```

After:

```cpp
 * Owned by Core and used on the event thread only. An actor marks its entries with Actor::HasExplicitLanguage()
 * and Actor::HasLanguageSignal(), so Actor does not grow. Languages are uniqued ConstStrings; an empty language
 * is always the empty ConstString, so comparing two languages compares the strings.
 *
 * The table also records, for each root layer, whether the application has set its layout direction and whether
 * the platform has applied the layout direction of the system to it. No language determines a layout direction.
 */
class ActorLanguageTable
```

#### c7 `dali/internal/event/actors/actor-language-table.h` (methods)

Before:

```cpp
  /**
   * @brief Removes the entries of an actor being destroyed.
   * @param[in] actor The actor
   */
  void RemoveActor(Actor& actor);
```

After:

```cpp
  /**
   * @brief Records whether the application has set the layout direction of a root layer.
   * @param[in] rootLayer The root layer
   * @param[in] setByApplication True if the application set LayoutDirection::LEFT_TO_RIGHT or
   *                             LayoutDirection::RIGHT_TO_LEFT, false if it set LayoutDirection::INHERIT
   */
  void SetLayoutDirectionSetByApplication(const Actor& rootLayer, bool setByApplication);

  /**
   * @brief Queries whether the application has set the layout direction of a root layer.
   * @param[in] rootLayer The root layer
   * @return True if the application set a direction and has not set LayoutDirection::INHERIT since
   */
  bool IsLayoutDirectionSetByApplication(const Actor& rootLayer) const;

  /**
   * @brief Records that the platform has applied the layout direction of the system to a root layer.
   * @param[in] rootLayer The root layer
   */
  void SetSystemLayoutDirectionApplied(const Actor& rootLayer);

  /**
   * @brief Queries whether a root layer follows the layout direction of the system.
   * @param[in] rootLayer The root layer
   * @return True if the platform has applied the layout direction of the system to the root layer and the
   *         application has not set the layout direction of the root layer
   */
  bool IsFollowingSystemLayoutDirection(const Actor& rootLayer) const;

  /**
   * @brief Removes the entries of an actor being destroyed.
   * @param[in] actor The actor
   */
  void RemoveActor(Actor& actor);
```

#### c8 `dali/internal/event/actors/actor-language-table.h` (entry count, used by the internal UTC)

Before:

```cpp
  uint32_t GetDifferentLastNotifiedCount() const
  {
    return mDifferentLastNotifiedCount;
  }
```

After:

```cpp
  uint32_t GetDifferentLastNotifiedCount() const
  {
    return mDifferentLastNotifiedCount;
  }

  /**
   * @brief Gets the number of root layers that have a layout direction entry.
   * @return The number of root layers
   */
  uint32_t GetRootEntryCount() const
  {
    return static_cast<uint32_t>(mRootEntries.size());
  }
```

#### c9 `dali/internal/event/actors/actor-language-table.h` (the entry)

Before:

```cpp
  struct SignalEntry
  {
    Dali::Actor::LanguageChangedSignalType changedSignal;        ///< The signal of the actor
    ConstString                            lastNotifiedLanguage; ///< The language last notified to the actor
    bool                                   emitting{false};      ///< Whether a callback of the signal is running
  };
```

After:

```cpp
  struct SignalEntry
  {
    Dali::Actor::LanguageChangedSignalType changedSignal;        ///< The signal of the actor
    ConstString                            lastNotifiedLanguage; ///< The language last notified to the actor
    bool                                   emitting{false};      ///< Whether a callback of the signal is running
  };

  /**
   * @brief What the table records about the layout direction of a root layer.
   */
  struct RootEntry
  {
    bool setByApplication{false}; ///< Whether the application has set LEFT_TO_RIGHT or RIGHT_TO_LEFT, and not INHERIT since
    bool systemApplied{false};    ///< Whether the platform has applied the layout direction of the system to the root layer
  };
```

#### c10 `dali/internal/event/actors/actor-language-table.h` (member)

Before:

```cpp
  bool                                          mDefaultLanguageReceived{false}; ///< Whether a non-empty default language has been received
};
```

After:

```cpp
  bool                                          mDefaultLanguageReceived{false}; ///< Whether a non-empty default language has been received
  std::unordered_map<const Actor*, RootEntry>   mRootEntries;                    ///< Layout direction entry of each root layer that the application or the platform has set
};
```

#### c11 `dali/internal/event/actors/actor-language-table.cpp`

Before:

```cpp
void ActorLanguageTable::RemoveActor(Actor& actor)
{
  mExplicitLanguages.erase(&actor);
```

After:

```cpp
void ActorLanguageTable::SetLayoutDirectionSetByApplication(const Actor& rootLayer, bool setByApplication)
{
  mRootEntries[&rootLayer].setByApplication = setByApplication;
}

bool ActorLanguageTable::IsLayoutDirectionSetByApplication(const Actor& rootLayer) const
{
  const auto iter = mRootEntries.find(&rootLayer);
  return (iter != mRootEntries.end()) && iter->second.setByApplication;
}

void ActorLanguageTable::SetSystemLayoutDirectionApplied(const Actor& rootLayer)
{
  mRootEntries[&rootLayer].systemApplied = true;
}

bool ActorLanguageTable::IsFollowingSystemLayoutDirection(const Actor& rootLayer) const
{
  const auto iter = mRootEntries.find(&rootLayer);
  return (iter != mRootEntries.end()) && iter->second.systemApplied && !iter->second.setByApplication;
}

void ActorLanguageTable::RemoveActor(Actor& actor)
{
  mExplicitLanguages.erase(&actor);
  mRootEntries.erase(&actor);
```

`IsFollowingSystemLayoutDirection()` is the whole getter rule of Q1 and Q2 in one lookup: system-applied (Q2, this
root layer only) and not app-set (Q1).

### 5.5 `Internal::Actor`

#### c12 `dali/internal/event/actors/actor-impl.h` (getter, design point 4 as decided by Q1 and Q2)

Before:

```cpp
  /**
   * @brief Gets the layout direction set on this actor (may be LayoutDirection::INHERIT).
   */
  LayoutDirection::Type GetLayoutDirection() const
  {
    return mInheritLayoutDirection ? LayoutDirection::INHERIT : mLayoutDirection;
  }
```

After:

```cpp
  /**
   * @brief Gets the layout direction set on this actor (may be LayoutDirection::INHERIT).
   * A root layer that inherits returns the direction it uses instead, if the platform has applied the layout
   * direction of the system to it and the application has not set its layout direction
   * (see ApplySystemLayoutDirection()).
   */
  LayoutDirection::Type GetLayoutDirection() const
  {
    return (mInheritLayoutDirection && !(mIsRoot && IsFollowingSystemLayoutDirection())) ? LayoutDirection::INHERIT : mLayoutDirection;
  }
```

Cost and placement of the getter.

- The getter stays inline. An actor that is not a root layer stops at `mIsRoot`, and a root layer whose inherit bit
  is clear stops at `mInheritLayoutDirection`: both read two bits of the object as before, with no call and no table
  access. Only a root layer with the inherit bit set pays: one out-of-line call, one thread-local read
  (`ActorLanguageTable::Get()`) and one hash lookup in a map that has at most one entry per root layer.
- A root layer has the inherit bit set only before its first system write, or after the application or a legacy
  write turned inheritance on again, so the paying case is rare, and it is never on a per-frame path of core.
- Moving the whole getter out of line was considered and rejected: the public getter and the property getter call
  it for every actor (F2), dali-ui once per child view while it invalidates a subtree (F16), and each of those
  calls would gain a function call to serve one root layer.
- No include is added to `actor-impl.h`: the helper (c14) is defined in `actor-impl.cpp`, which already includes the
  table header (`actor-impl.cpp:46`).

#### c13 `dali/internal/event/actors/actor-impl.h` (the system write)

Before:

```cpp
  /**
   * Query whether a child actor inherits it's parent's layout direction.
   * @return true if the actor inherits layout direction, false otherwise.
   */
  bool IsInheritLayoutDirectionEnabled() const;
```

After:

```cpp
  /**
   * Query whether a child actor inherits it's parent's layout direction.
   * @return true if the actor inherits layout direction, false otherwise.
   */
  bool IsInheritLayoutDirectionEnabled() const;

  /**
   * @brief Applies the layout direction of the system to this root layer.
   *
   * Does nothing if the application has set Actor::Property::LAYOUT_DIRECTION of the root layer to
   * LayoutDirection::LEFT_TO_RIGHT or LayoutDirection::RIGHT_TO_LEFT. Otherwise it does what
   * SetProperty(Actor::Property::LAYOUT_DIRECTION, direction) does, with the same notifications
   * (LayoutDirectionChangedSignal, OnPropertySet() and PropertySetSignal), but the root layer is not recorded as
   * set by the application.
   * @param[in] direction The layout direction of the system
   * @pre The actor is a root layer.
   * @see Dali::Integration::Scene::ApplySystemLayoutDirection()
   */
  void ApplySystemLayoutDirection(LayoutDirection::Type direction);
```

#### c14 `dali/internal/event/actors/actor-impl.h` (private helper of the getter)

Before:

```cpp
  /**
   * Sets the visibility flag of an actor.
   * @param[in] visible The new visibility flag.
   * @param[in] sendMessage Whether to send a message to the update thread or not.
   */
  void SetVisibleInternal(bool visible, SendMessage::Type sendMessage);
```

After:

```cpp
  /**
   * Sets the visibility flag of an actor.
   * @param[in] visible The new visibility flag.
   * @param[in] sendMessage Whether to send a message to the update thread or not.
   */
  void SetVisibleInternal(bool visible, SendMessage::Type sendMessage);

  /**
   * @brief Queries whether this root layer follows the layout direction of the system.
   * @return True if the platform has applied the layout direction of the system to this root layer and the
   *         application has not set the layout direction of this root layer
   */
  bool IsFollowingSystemLayoutDirection() const;
```

#### c15 `dali/internal/event/actors/actor-impl.cpp` (`~Actor`, design point 1)

Before:

```cpp
    if(mHasExplicitLanguage || mHasLanguageSignal)
    {
      ActorLanguageTable::Get()->RemoveActor(*this);
```

After:

```cpp
    // A root layer may also have an entry there for its layout direction.
    if(mHasExplicitLanguage || mHasLanguageSignal || mIsRoot)
    {
      ActorLanguageTable::Get()->RemoveActor(*this);
```

The block is inside `if(DALI_LIKELY(EventThreadServices::IsCoreRunning()))` (`actor-impl.cpp:1664`), which is the
condition under which `Get()` is not null (F7).

#### c16 `dali/internal/event/actors/actor-impl.cpp` (new functions, design point 3)

Before:

```cpp
bool Actor::IsInheritLayoutDirectionEnabled() const
{
  return mInheritLayoutDirection;
}
```

After:

```cpp
bool Actor::IsInheritLayoutDirectionEnabled() const
{
  return mInheritLayoutDirection;
}

void Actor::ApplySystemLayoutDirection(LayoutDirection::Type direction)
{
  ActorLanguageTable* table = ActorLanguageTable::Get();
  if(table)
  {
    if(table->IsLayoutDirectionSetByApplication(*this))
    {
      return; // The application has set the layout direction: it is kept, and nothing is notified
    }
    table->SetSystemLayoutDirectionApplied(*this);
  }

  // The rest is what Object::SetProperty() does for Actor::Property::LAYOUT_DIRECTION, in the same order.
  // SetProperty() itself is not used: it would record the root layer as set by the application.
  Dali::Handle          handle(this);
  const Property::Value value(direction);

  PropertyHandler::SetLayoutDirectionIfChanged(*this, direction);

  OnPropertySet(Dali::Actor::Property::LAYOUT_DIRECTION, value);
  if(!PropertySetSignal().Empty())
  {
    PropertySetSignal().Emit(handle, Dali::Actor::Property::LAYOUT_DIRECTION, value);
  }
}

bool Actor::IsFollowingSystemLayoutDirection() const
{
  const ActorLanguageTable* table = ActorLanguageTable::Get();
  return table && table->IsFollowingSystemLayoutDirection(*this);
}
```

`actor-impl.cpp` already includes the table header and the handler header (`:46`, `:48`).
The root layer is marked system-applied after the app-set test (I-1) and before the write, so a callback of the
write already sees it. Without a Core on the thread nothing is recorded and the call is a plain write; the getter
helper then returns false, which is the baseline getter.
Alternatives for the system path, all rejected: (a) call `SetProperty()` with a one-shot "system write" flag that
the handler consumes: hidden coupling between two functions, and a nested application write must not be mistaken for
it; (b) call `SetProperty()` and clear app-set afterwards: wrong when a callback of that very write sets the root
layer (row G1), the application's set would be lost; (c) split `Object::SetProperty()` into "set" and "notify" in
`Object`: touches the base class of every object for one caller.

### 5.6 The property handler (design points 2 and 5)

#### c17 `dali/internal/event/actors/actor-property-handler.h`

Before:

```cpp
  /// @copydoc Actor::SetDefaultProperty
  static void SetDefaultProperty(
    Internal::Actor&       actor,
    Property::Index        index,
    const Property::Value& property);
```

After:

```cpp
  /// @copydoc Actor::SetDefaultProperty
  static void SetDefaultProperty(
    Internal::Actor&       actor,
    Property::Index        index,
    const Property::Value& property);

  /**
   * @brief Sets the layout direction of an actor if it differs from the layout direction set on the actor.
   *
   * This is how Actor::Property::LAYOUT_DIRECTION is set once its value has been converted.
   * @param[in,out] actor The actor
   * @param[in] direction The layout direction; LayoutDirection::INHERIT enables inheritance from the parent
   */
  static void SetLayoutDirectionIfChanged(
    Internal::Actor&      actor,
    LayoutDirection::Type direction);
```

#### c18 `dali/internal/event/actors/actor-property-handler.cpp` (include)

Before:

```cpp
#include <dali/internal/event/actors/actor-impl.h>
#include <dali/internal/event/actors/actor-relayouter.h>
```

After:

```cpp
#include <dali/internal/event/actors/actor-impl.h>
#include <dali/internal/event/actors/actor-language-table.h>
#include <dali/internal/event/actors/actor-relayouter.h>
```

#### c19 `dali/internal/event/actors/actor-property-handler.cpp` (conversion helper, shared comparison)

Before:

```cpp
template<typename ParameterType, typename Function>
void CheckValidAndSet(const Property::Value& property, Function function)
{
  ParameterType value;
  if(property.Get(value))
  {
    function(value);
  }
}
} // unnamed namespace
```

After:

```cpp
template<typename ParameterType, typename Function>
void CheckValidAndSet(const Property::Value& property, Function function)
{
  ParameterType value;
  if(property.Get(value))
  {
    function(value);
  }
}

/**
 * Converts the value of Actor::Property::LAYOUT_DIRECTION as Scripting::GetEnumerationProperty() does.
 * That function returns false both for a value that cannot be converted and for a value that does not change,
 * and a root layer has to record what the application sets also when the value does not change.
 * @param[in] property The value: LayoutDirection::Type (Property::INTEGER) or Property::STRING
 * @param[out] direction The layout direction; not modified if the value cannot be converted
 * @return True if the value was converted
 */
bool GetLayoutDirectionValue(const Property::Value& property, LayoutDirection::Type& direction)
{
  int  value     = 0;
  bool converted = false;

  const Property::Type type = property.GetType();
  if(type == Property::INTEGER)
  {
    converted = property.Get(value);
  }
  else if(type == Property::STRING)
  {
    Dali::String name;
    converted = property.Get(name) && Scripting::EnumStringToInteger(name.CStr(), LAYOUT_DIRECTION_TABLE, LAYOUT_DIRECTION_TABLE_COUNT, value);
  }

  if(converted)
  {
    direction = static_cast<LayoutDirection::Type>(value);
  }
  return converted;
}
} // unnamed namespace

void Actor::PropertyHandler::SetLayoutDirectionIfChanged(Internal::Actor& actor, LayoutDirection::Type direction)
{
  // Compare with the layout direction set on the actor, not with Actor::GetLayoutDirection(): a root layer may
  // return the direction it uses there instead of LayoutDirection::INHERIT.
  if(direction != (actor.mInheritLayoutDirection ? LayoutDirection::INHERIT : actor.mLayoutDirection))
  {
    actor.SetLayoutDirection(direction);
  }
}
```

#### c20 `dali/internal/event/actors/actor-property-handler.cpp` (the `LAYOUT_DIRECTION` case)

Before:

```cpp
    case Dali::Actor::Property::LAYOUT_DIRECTION:
    {
      LayoutDirection::Type direction = actor.GetLayoutDirection();
      if(Scripting::GetEnumerationProperty<LayoutDirection::Type>(property, LAYOUT_DIRECTION_TABLE, LAYOUT_DIRECTION_TABLE_COUNT, direction))
      {
        actor.SetLayoutDirection(direction);
      }
      break;
    }
```

After:

```cpp
    case Dali::Actor::Property::LAYOUT_DIRECTION:
    {
      LayoutDirection::Type direction = LayoutDirection::INHERIT;
      if(GetLayoutDirectionValue(property, direction))
      {
        if(actor.IsRoot())
        {
          // Record whether the application has set a direction on the root layer: the layout direction of the
          // system does not replace it (see Actor::ApplySystemLayoutDirection()). Recorded also when the value
          // does not change, and before the direction is set, whose callbacks may apply the system direction.
          ActorLanguageTable* table = ActorLanguageTable::Get();
          if(table)
          {
            table->SetLayoutDirectionSetByApplication(actor, direction != LayoutDirection::INHERIT);
          }
        }
        SetLayoutDirectionIfChanged(actor, direction);
      }
      break;
    }
```

Notes.

- App-set is "the converted value is not `INHERIT`", the same test `Actor::SetLayoutDirection()` uses to choose
  the explicit branch (`actor-impl.cpp:2052`). An INTEGER that is no enumerator therefore makes the root layer
  app-set (row C7).
- A value that cannot be converted leaves the entry as it is (row C6).
- Why not keep `GetEnumerationProperty`: F-1. Other single-call forms were considered and rejected as harder to
  read: instantiating `GetEnumerationProperty<int>` with a seed of -1 and adding "or the type is INTEGER".
- The legacy cases directly below keep their own `GetEnumerationProperty` call (`:574-584`); they are not touched.

### 5.7 Public docs, `dali/public-api/actors/actor.h` (doc only; wording open for the user, Q4)

#### c21 `dali/public-api/actors/actor.h` (`Actor::Property::LAYOUT_DIRECTION`)

Before:

```cpp
       * @note Set to LayoutDirection::INHERIT to inherit the direction from the parent. Getting this property returns
       *       the direction set on the actor and may be LayoutDirection::INHERIT; use GetEffectiveLayoutDirection()
       *       to get the resolved direction actually used for layout.
       */
      LAYOUT_DIRECTION,
```

After:

```cpp
       * @note Set to LayoutDirection::INHERIT to inherit the direction from the parent. Getting this property returns
       *       the direction set on the actor and may be LayoutDirection::INHERIT; use GetEffectiveLayoutDirection()
       *       to get the resolved direction actually used for layout.
       * @note A root layer has no parent. The platform may apply the layout direction of the system to it, for
       *       example when the system language changes. A root layer set to LayoutDirection::LEFT_TO_RIGHT or
       *       LayoutDirection::RIGHT_TO_LEFT keeps that direction. Set to LayoutDirection::INHERIT again, it keeps
       *       its direction until the platform next applies the layout direction of the system. Once the platform
       *       has applied it to a root layer, getting this property of that root layer returns the direction the
       *       root layer uses, never LayoutDirection::INHERIT.
       */
      LAYOUT_DIRECTION,
```

#### c22 `dali/public-api/actors/actor.h` (`Actor::SetLayoutDirection()`)

Before:

```cpp
   * @param[in] layoutDirection The layout direction. Set to LayoutDirection::INHERIT to inherit from the parent.
   * @pre The actor has been initialized.
   * @see GetEffectiveLayoutDirection()
```

After:

```cpp
   * @param[in] layoutDirection The layout direction. Set to LayoutDirection::INHERIT to inherit from the parent.
   * @pre The actor has been initialized.
   * @note A root layer keeps LayoutDirection::LEFT_TO_RIGHT or LayoutDirection::RIGHT_TO_LEFT when the platform
   *       applies the layout direction of the system. See Actor::Property::LAYOUT_DIRECTION.
   * @see GetEffectiveLayoutDirection()
```

#### c23 `dali/public-api/actors/actor.h` (`Actor::GetLayoutDirection()`)

Before:

```cpp
   * @return The layout direction. May be LayoutDirection::INHERIT if the actor inherits from its parent.
   * @note To get the resolved direction actually used for layout (always LEFT_TO_RIGHT or RIGHT_TO_LEFT),
```

After:

```cpp
   * @return The layout direction. May be LayoutDirection::INHERIT if the actor inherits from its parent.
   *         A root layer returns the direction it uses instead of LayoutDirection::INHERIT once the platform has
   *         applied the layout direction of the system to it. See Actor::Property::LAYOUT_DIRECTION.
   * @note To get the resolved direction actually used for layout (always LEFT_TO_RIGHT or RIGHT_TO_LEFT),
```

Not changed: `LayoutDirection::INHERIT` (`actor-enumerations.h:105`), `GetEffectiveLayoutDirection()`
(`actor.h:2277-2284`) and `LayoutDirectionChangedSignal()` (`actor.h:3149-3162`): what they say stays literally true.
The sentences name "the platform" only; when and with which value it applies the direction is the adaptor's matter.
Adjusted to Q1 and Q2: the getter sentences speak of the root layer the platform has applied the direction to ("to a
root layer ... of that root layer", "to it"), not of root layers in general. They hold for every sequence of public
API calls. The one state they do not describe is the Q1 corner, an app-set root layer on which the deprecated
`INHERIT_LAYOUT_DIRECTION_LEGACY` turned inheritance on (it returns `INHERIT`, as before); the integration doc (c2)
states the exact rule.

### 5.8 Tests registration

#### t1 `automated-tests/src/dali/CMakeLists.txt`

Before:

```cmake
        utc-Dali-String-Comprehensive.cpp
        utc-Dali-TapGestureDetector.cpp
```

After:

```cmake
        utc-Dali-String-Comprehensive.cpp
        utc-Dali-SystemLayoutDirection.cpp
        utc-Dali-TapGestureDetector.cpp
```

t2: new file `automated-tests/src/dali/utc-Dali-SystemLayoutDirection.cpp`, content = Appendix A.
t3: append Appendix B to the end of `automated-tests/src/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp`
(after the closing brace of `UtcDaliInternalActorLanguageTableGetN`, separated by one empty line). The internal suite
needs no CMake change (`automated-tests/src/dali-internal/CMakeLists.txt:11`).

### 5.9 dali-adaptor (design point 6)

#### a1 `dali/internal/adaptor/common/adaptor-impl.cpp` (`Adaptor::AddWindow`)

Before:

```cpp
  // ChildWindow is set to the layout direction of the default window.
  windowImpl.GetRootLayer().SetProperty(Dali::Actor::Property::LAYOUT_DIRECTION, mRootLayoutDirection);
```

After:

```cpp
  // ChildWindow is set to the layout direction of the default window.
  windowImpl.GetScene().ApplySystemLayoutDirection(mRootLayoutDirection);
```

#### a2 `dali/internal/adaptor/common/adaptor-impl.cpp` (`Adaptor::SetRootLayoutDirection`)

Before:

```cpp
  for(auto& window : mWindows)
  {
    Dali::Actor root = window->GetRootLayer();
    root.SetProperty(Dali::Actor::Property::LAYOUT_DIRECTION, mRootLayoutDirection);
  }
```

After:

```cpp
  for(auto& window : mWindows)
  {
    // A root layer whose layout direction the application has set keeps it.
    window->GetScene().ApplySystemLayoutDirection(mRootLayoutDirection);
  }
```

Unchanged: `mRootLayoutDirection` and its initial value, the assignment at `:1638`, the loop, the callers at `:437`
and `:1587`, the position of the `AddWindow` write between `SetAdaptor` and the registration of the window, and the
re-read of `mRootLayoutDirection` in every iteration. No include is needed: `scene-holder-impl.h` includes `scene.h`
(F12). The local `root` of the loop is removed because nothing uses it any more; this is the only line touched beyond
the two calls. An empty scene handle asserts in `GetImplementation` (F8) where the baseline asserted on the empty
layer handle (`[C] object-impl.h:692-699`); every window in `mWindows` has a scene (F12).
The decisions on Q1 and Q2 change nothing in the adaptor.

## 6. Tests

### 6.1 How the harness is used

`TestApplication` creates a Core and one scene and runs no platform code (F14). A test plays the platform by
calling `Integration::Scene::ApplySystemLayoutDirection()` on the scenes, in the order the adaptor would. A second
scene is created with `Integration::Scene::New` on a `TestRenderSurface`, followed by `SendNotification()` and
`Render(0)`, exactly as `UtcDaliSceneDiscard` does. The entries live in the table of the Core and are keyed by the
root layer, so every `TestApplication` starts without any.

### 6.2 New file `automated-tests/src/dali/utc-Dali-SystemLayoutDirection.cpp` (Appendix A)

| Case | Covers | Expected (from the code of section 5) |
|---|---|---|
| `UtcDaliSceneApplySystemLayoutDirectionP` | B1, B5, A1, A2 | A fresh root layer is `INHERIT`/LTR/inherit; after RTL it is RTL/RTL/no inherit, the inheriting child follows, the explicit child and its subtree keep LTR; LTR is applied again. |
| `...AsSetPropertyP` | R4: B1, B5, B6, C1-C3 | One scene is driven with the new API, a second one with `SetProperty`, with LTR, RTL, RTL, LTR, LTR, RTL. After every step all getters of the two root layers and the children's directions are equal. Both sides record 6 `LayoutDirectionChangedSignal` emissions (root layer then child, three times) and 6 `PropertySetSignal` emissions with index `LAYOUT_DIRECTION`, type INTEGER, the values of the sequence, and the same number of earlier direction emissions (0, 2, 2, 4, 4, 6). |
| `...SetByApplicationP` | R1: B7, C1; Q3 | Root layers set through the method, an INTEGER property and a STRING property keep RTL through LTR, RTL, LTR; no direction or property-set emission at all. |
| `...SameValueP` | R1: C2 | After the platform applied RTL, the application sets RTL: no direction emission, one PSS(RTL). The next LTR is not applied and not notified. |
| `...InheritP` | R2, R3: C4, A4, B8 | On a system-applied root layer, `INHERIT` emits only PSS(`INHERIT`), the child keeps RTL, the root layer returns RTL with the legacy inherit flag true. The next LTR is applied: 2 direction emissions (root layer, child), PSS(LTR) after them, legacy flag false. The following RTL is applied as well. |
| `...GetterP` | R3: A1, A4, A5, A7, C5 | Before a system write reaches it, the root layer behaves as any actor: `INHERIT` on a fresh root layer changes nothing, and after RTL and `INHERIT` it is `INHERIT`/RTL/inherit. After its own system write, RTL and `INHERIT` give RTL/RTL/inherit; a layer, an actor and an off-scene actor still return `INHERIT`; the next call is applied. |
| `...GetterOtherSceneP` | Q2: A6, B4 | A system write to the second scene leaves the first root layer at `INHERIT`, also after RTL and `INHERIT` (`INHERIT`/RTL/inherit). The second root layer, set to `INHERIT`, returns LTR. Once the first scene is written too, its root layer set to `INHERIT` returns LTR. |
| `...GetterSetByApplicationP` | Q1: D4, F-2 | System-applied root layer, application sets LTR, legacy inherit flag set: `INHERIT`/LTR/inherit, the next call is skipped and changes nothing. `INHERIT` through the method (S is already `INHERIT`) clears app-set: LTR/LTR/inherit; the next call is applied. |
| `...GetterSkippedCallP` | I-1: A5, B7 | The application sets RTL before any system write, the call is skipped, `INHERIT`: `INHERIT`/RTL/inherit as in the baseline. The next call is applied; after RTL and `INHERIT` the root layer returns RTL. |
| `...LegacyPropertiesP` | R4: D1, D2, D5 | A legacy direction is replaced by the next call; the legacy inherit flag set to true is cleared by the next call, which is applied; set to false it changes nothing. |
| `...LegacyPropertiesSetByApplicationP` | D3, D4 | On a root layer the application set before any system write, a legacy RTL is kept through a call; the legacy inherit flag gives `INHERIT`/RTL/inherit and the call is still skipped; after `INHERIT` through the method the next call is applied. |
| `...MultipleScenesP` | B9, R1, R2 | Only the root layer the application set keeps its direction; after the second one is set (same value, INTEGER) and the first one is released with the STRING `"INHERIT"`, the roles swap. |
| `...SetInCallbackP` | G1 | A child's direction callback sets the root layer to the direction being applied: 2 PSS(RTL) (the application's, then the call's); the next LTR is not applied and not notified. |
| `...NestedCallP` | G3 | A `PropertySetSignal` callback of the first root layer applies LTR to both scenes while RTL is being applied: both root layers end LTR, the second one is notified twice with LTR, and both follow the next RTL. The nested emission on the first root layer is dropped by the signal guard with an error log (F9), as with nested `SetProperty` calls. |
| `...SceneChangeInCallbackP` | G5, G6 | A callback creates a scene, applies the direction to it, and discards the scene whose root layer is being written: all three root layers end RTL, nothing crashes. |
| `...InvalidValueN` | C6 | An unknown string and a FLOAT neither set nor record: the next call is applied; on a root layer the application set, they do not release it. |
| `...SceneDestroyedP` | F1, F3 | The app-set state survives the scene (the root layer still returns RTL) and goes with the root layer; a scene created afterwards is applied normally. |
| `...LanguageP` | "language never decides" | Default language and root layer language `ar_EG` change nothing; the call is applied to a root layer that has a language; clearing the languages changes nothing. |
| `...N` | empty handle | The call on an uninitialized scene handle asserts. |

Lines covered: every new line of c3, c5, c11, c16 (both branches; the `table == nullptr` side of the two `if(table)`
conditions is not reachable while a Core runs and has no line of its own), c19 (INTEGER, STRING converted, STRING
unknown, other type), c20.

### 6.3 Internal case appended to `utc-Dali-Internal-ActorLanguageTable.cpp` (Appendix B)

`UtcDaliInternalActorLanguageTableRootLayoutDirectionP`: the entries of the table. No entry for an actor that is not a
root layer, for the legacy properties and for an unknown string. The application's direction creates the entry, also
when it changes nothing. A skipped call of the platform does not make the root layer follow (I-1). `INHERIT` clears
app-set. An applied call makes the root layer follow; it stops following while the application has set a direction
and follows again after `INHERIT`. A second root layer keeps its entry after its scene is destroyed and loses it when
the root layer itself is destroyed while Core runs (entry count 2 -> 2 -> 1).

### 6.4 Existing dali-core UTCs

None needs a change. The layout direction cases use plain actors (F15): c12 is unchanged for them (`mIsRoot` is
false), c19/c20 are behaviour-identical (section 3), and no existing test calls the new API, so no root layer is ever
system-applied and no root layer getter changes. `utc-Dali-Scene.cpp` and every other suite destroy root layers
through the paths of F7, where `RemoveActor()` on a root layer without an entry erases nothing.
`utc-Dali-Animation.cpp:14569` animates `LAYOUT_DIRECTION` with a string on a plain actor; the handler is not reached
differently.

### 6.5 dali-adaptor UTCs

No UTC reaches the two changed statements (F13), and the suites build against the adaptor library, so none needs a
change. The adaptor change can be checked on screen only (10.5).

### 6.6 dali-ui

No change (F16). Its test helper sets an explicit direction on the root layer and no dali-ui code calls the new API,
so in its suites no root layer is system-applied.

## 7. Documents

### 7.1 Doc changes in the sources

- Public (wording for the user's approval, Q4): c21, c22, c23. Exact sentences are in the `After` blocks.
- Integration: c2.
- Internal: c6, c7, c8, c9, c10 (table), c12, c13, c14 (actor), c17, c19 (handler).
- dali-adaptor: none besides the comment of a2.

### 7.2 Design document `[D]` (patch only, not applied)

Appendix D is the patch for `/home/jae/ai/locale-subtree-design.md` (sha256 of the current file:
`d8ce62e9e3b26ea6b2704b319c4474840c7bb65d6dc75ba8786977909e85c666`), generated by the script of Appendix C: 24
replacements, each matching exactly once, 330 -> 346 lines, no `default layout direction`,
`SetDefaultLayoutDirection` or `InheritDefaultLayoutDirection` left. It replaces the phase 2 statements in sections 1,
2, 3, 4, 5.2, 5.4, 6 (rules 1, 8, 9) and 8 with conclusions only, including the per-root-layer rule of Q1 and Q2.

Affected Mermaid diagrams (three of five; to be re-rendered when the patch is applied, together with the two
Confluence copies and `/home/jae/ai/locale-subtree-design-diagrams/`):

- section 3 `api-classes`: `Integration::Core` loses `SetDefaultLayoutDirection`; new box `Integration::Scene` with
  `GetRootLayer()` and `[신규] ApplySystemLayoutDirection`; new relation `Scene ..> Actor`.
- section 4 `internal-structure`: `Internal::Actor` shows `[변경] GetLayoutDirection`, `[신규]
  ApplySystemLayoutDirection`, `[변경] PropertyHandler LAYOUT_DIRECTION setter`; `ActorLanguageTable` shows the
  per-root-layer entry instead of the default layout direction; new box `Internal::Scene`; relations updated.
- section 5.2 `app-locale-change`: the two messages after "font cache 갱신".
- not affected: 5.1 `set-view-locale`, 5.3 `move-detach-reattach`.

### 7.3 PR texts (Korean)

<!-- BEGIN pr-core -->
~~~~markdown
### Summary
- root layer의 `Actor::Property::LAYOUT_DIRECTION`을 앱이 `LEFT_TO_RIGHT`나 `RIGHT_TO_LEFT`로 지정하면, platform이 시스템 방향을 적용해도 그 root layer는 바뀌지 않습니다.
- 앱이 `LayoutDirection::INHERIT`를 다시 지정하면 다음 적용부터 다시 따릅니다. 지정한 그 자리에서는 방향이 바뀌지 않습니다.
- platform이 root layer에 시스템 방향을 쓸 때 부르는 `Integration::Scene::ApplySystemLayoutDirection()`을 추가합니다. 앱이 지정하지 않은 root layer에서는 `SetProperty(LAYOUT_DIRECTION)`과 똑같이 동작합니다.
- 이 함수로 시스템 방향이 적용된 적이 있는 root layer는, 앱이 `INHERIT`로 되돌린 뒤에도 `GetLayoutDirection()`과 `LAYOUT_DIRECTION` property가 `INHERIT` 대신 쓰고 있는 방향을 돌려줍니다. 적용된 적이 없는 root layer는 그대로입니다.
- root layer가 아닌 actor, legacy property, signal의 횟수와 순서는 그대로입니다.

### Changes
- `Integration::Scene::ApplySystemLayoutDirection(LayoutDirection::Type)` 추가 (non-virtual)
- `ActorLanguageTable`: root layer별 항목 추가(앱이 방향을 지정했는지, 시스템 방향이 적용된 적이 있는지). root layer가 소멸할 때 삭제
- `LAYOUT_DIRECTION` setter: root layer면 앱의 지정을 기록(`INHERIT`면 지움, 값이 그대로여도 기록). 비교는 getter가 아니라 설정 상태와 함
- `Internal::Actor::ApplySystemLayoutDirection()` 추가, `GetLayoutDirection()`에 root layer 처리 추가
- `LAYOUT_DIRECTION_LEGACY`, `INHERIT_LAYOUT_DIRECTION_LEGACY` 코드는 그대로이고, 앱의 지정으로 치지 않음
- 공개 문서: `Actor::Property::LAYOUT_DIRECTION`, `SetLayoutDirection()`, `GetLayoutDirection()`에 root layer 설명 추가
- UTC: `utc-Dali-SystemLayoutDirection.cpp` 19개, `utc-Dali-Internal-ActorLanguageTable.cpp` 1개 추가

### Examples
```cpp
// Platform (dali-adaptor): at the same times as before
scene.ApplySystemLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);

// Application
Layer rootLayer = window.GetRootLayer();
rootLayer.SetLayoutDirection(LayoutDirection::LEFT_TO_RIGHT); // kept when the system language changes
rootLayer.SetLayoutDirection(LayoutDirection::INHERIT);       // follows the system again from the next change
```

🤖 Generated with [Claude Code](https://claude.com/claude-code)
~~~~
<!-- END pr-core -->

<!-- BEGIN pr-adaptor -->
~~~~markdown
### Summary
- root layer에 시스템 방향을 쓸 때 `SetProperty(LAYOUT_DIRECTION)` 대신 dali-core의 `Integration::Scene::ApplySystemLayoutDirection()`을 부릅니다.
- 앱이 root layer에 `LEFT_TO_RIGHT`나 `RIGHT_TO_LEFT`를 지정했으면 시스템 언어가 바뀌어도 그 방향이 유지됩니다. `LayoutDirection::INHERIT`를 다시 지정하면 다음 변경부터 다시 따릅니다.
- 쓰는 때(시작할 때 locale이 있으면, `AddWindow`, `UpdateLocale`마다)와 순서, 앱이 지정하지 않은 root layer의 동작은 그대로입니다.
- dali-core 변경 "Keep the layout direction an application set on a root layer"가 먼저 필요합니다.

### Changes
- `Adaptor::AddWindow()`: 새 윈도우의 Scene에 `ApplySystemLayoutDirection(mRootLayoutDirection)` 호출
- `Adaptor::SetRootLayoutDirection()`: 윈도우마다 같은 호출. `mRootLayoutDirection`과 loop는 그대로
- 그 밖의 파일은 바꾸지 않음

🤖 Generated with [Claude Code](https://claude.com/claude-code)
~~~~
<!-- END pr-adaptor -->

Both texts: `### Summary` and `### Changes` have at most 10 lines; the last line is the attribution line.

### 7.4 Commit message drafts (commits are made by the main session after the user approves)

English, at most 8 lines including the trailers, no line longer than 80 columns (checked: longest 78 and 75).

dali-core, 7 lines; the `commit-msg` hook of dali-core appends `Change-Id`, which makes 8:

<!-- BEGIN commit-core -->
~~~~text
Keep the layout direction an application set on a root layer

Add Integration::Scene::ApplySystemLayoutDirection() for the platform. It sets
LAYOUT_DIRECTION as SetProperty() does, but skips a root layer the application
set to LTR or RTL. A root layer it has set returns its direction, not INHERIT.

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
~~~~
<!-- END commit-core -->

dali-adaptor, 8 lines; the repository has no `commit-msg` hook (`.git/hooks` holds none), so the id is in the draft:

<!-- BEGIN commit-adaptor -->
~~~~text
Apply the system layout direction through the Scene

Call Integration::Scene::ApplySystemLayoutDirection() instead of setting
LAYOUT_DIRECTION on the root layers, at the same times as before, so that a
direction the application set on a root layer survives language changes.

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
Change-Id: I117b5f1d7371455d52a84cb7f10e234f4d658c45
~~~~
<!-- END commit-adaptor -->

Change-Id of the adaptor commit (decided, Q5): the NEW id `I117b5f1d7371455d52a84cb7f10e234f4d658c45`, not
`I2f25ae6edc829b30b802ea7db344963068e05c48`. The old id is on commit `56364e3be`, which the branches
`UseDefaultLayoutDirection` and `UseDefaultLayoutDirection2` still hold; reusing it would leave two different local
changes with one id. The new id was computed with the formula of dali-core's hook (`git hash-object` over the
committer identity, `HEAD` of dali-adaptor and the message) without writing a file; no commit of either repository
carries it (`git log --all --grep`). It stays as it is even if the message text is edited.

## 8. Invariant check and alternatives

### 8.1 Invariants and prior decisions

| Invariant | Satisfied? |
|---|---|
| R1 application LTR/RTL on a root layer survives system writes | yes: c20 records app-set, c16 returns early (rows B2, B7, C1-C3, G1, G2, G4) |
| R2 `INHERIT` releases it from the next system write, no immediate change | yes: c20 clears app-set; `SetInheritLayoutDirectionEnabled` is untouched and does not walk a root layer (F3); rows B8, C4 |
| R3 getter: only a root layer that is system-applied and not app-set | yes: c11, c12, c14, c16; rows A4, D2 |
| Q1 an app-set root layer is excluded from the getter rule | yes: `!setByApplication` in c11; row D4; `...GetterSetByApplicationP` |
| Q2 per-root-layer state, no Core-wide flag | yes: `RootEntry::systemApplied` (c9), set for the called root layer only (c16); rows A6, B4; `...GetterOtherSceneP` |
| Q3 an app-set root layer gets nothing from a system write | yes: the early return of c16 is before the handle, the write and both notifications; rows B2, B7; `...SetByApplicationP` |
| R4 everything else identical | yes: section 3; legacy code untouched; timing rows H1, B1-B6; getter rows A1, A5, A6, D4, E1 |
| Legacy writes are not "set by the application" | yes: app-set is written in the `LAYOUT_DIRECTION` case only (c20); rows D1-D5 |
| The record lives in `ActorLanguageTable`, as a container | yes: c10 |
| Several windows | yes: one entry per root layer; rows B9, A6; `...MultipleScenesP`, `...GetterOtherSceneP` |
| No friend class, no virtual function | yes: `PropertyHandler` is an existing nested struct; all additions are non-virtual; the UTCs use the public API and public accessors of the internal table |
| ABI: non-virtual additions only | yes: one new exported symbol, `Integration::Scene::ApplySystemLayoutDirection`; no data member in an exported or widely used class; the table is an internal class owned by Core |
| Language never determines a direction | yes: no language code is touched; `...LanguageP` |
| Phase 2 / 2b mechanisms are not part of 2c | yes: no default layout direction value, no `Core::SetDefaultLayoutDirection`, `Layer::NewRoot` untouched |
| No text/Label logic change | yes: none |

The recommended option (section 5) satisfies every row.

### 8.2 Decision points

| # | Decision | Alternative | Why |
|---|---|---|---|
| D1 | `Integration::Scene` member | free function, `Core` member, property | 5.1 |
| D2 | `Actor::ApplySystemLayoutDirection()` repeats the tail of `SetProperty()` | one-shot flag around `SetProperty()`; clear app-set after `SetProperty()`; split `Object::SetProperty()` | 5.5 |
| D3 | Own conversion helper in the handler | second `GetEnumerationProperty` call; `<int>` seed trick | F-1, 5.6 |
| D4 | App-set = "converted value is not `INHERIT`", recorded before the comparison | record only on a change | F-2; point 2 "also when the value does not change" |
| D5 | Getter rule: system-applied and not app-set, per root layer | Core-wide flag; flag only | decided by Q1 and Q2 |
| D6 | One map `root layer -> RootEntry` with both states, erased through `mIsRoot` in `~Actor` | two sets; bits in `Actor`; a flag in `Internal::Scene` | One lookup in the getter and one erase. The user decided the table, and bits in `Actor` would be new data there. A flag in `Scene` would be reached through `Actor::mScene`, which dangles when a root layer outlives its scene (F8). |
| D7 | The getter stays inline with an out-of-line helper for a root layer that inherits | move the whole getter out of line; include the table header in `actor-impl.h` | 5.5: only the rare case pays; no new include in a widely included header |
| D8 | A skipped call does not make the root layer system-applied (I-1) | every call counts | nothing was applied (R1); keeps row A5 identical to the baseline |
| D9 | No validation of the direction | ignore values other than LTR/RTL | 5.1 |
| D10 | Names that keep the existing alignment (`RootEntry`, `mRootEntries`) | longer names and re-align five existing lines | smaller diff |
| D11 | New UTC file | add the cases to `utc-Dali-Scene.cpp` (4300 lines) | 19 cases with their own recorders |
| D12 | New adaptor Change-Id | reuse the phase 2 id | decided by Q5; 7.4 |

## 9. Risks

- The UTCs and the product code were not compiled or run. The Implementer syntax-checks them (section 10); the
  cases are run only when the user allows it.
- Public doc sentences (c21-c23) need the approval of the user and the core owner; they describe a behaviour change
  of a released API.
- C-1: code that sets a root layer to a value it read from it now pins the root layer. The grep of F16 found no such
  code in dali-ui; applications and other toolkits were not searched.
- I-1 is my reading of Q2 (section 4); if the other reading is wanted, c16 and two test expectations change.
- `GetLayoutDirectionValue()` re-states the conversion of `GetEnumerationProperty()`; if that template changes later,
  `LAYOUT_DIRECTION` no longer follows it automatically.
- NUI is not on this machine (design point 7).
- Core and adaptor must land together; the adaptor does not link against an older core.
- A root layer that outlives its scene keeps a dangling `mScene` (existing); the plan neither reads nor writes it.

## 10. Verification recipe for the Implementer

No full build and no UTC run. Run the commands with `bash -c '...'` or from a bash script: zsh does not word-split
the flag variables.

### 10.1 Core, single TU

```bash
bash -c '
cd /home/jae/dali/dali-core
F=/home/jae/dali/lang-build/core/CMakeFiles/dali3-core.dir/flags.make
get() { sed -n "s/^$1 = //p" "$F" | sed "s#/home/jae/dali/dali-core-language#/home/jae/dali/dali-core#g"; }
DEFS=$(get CXX_DEFINES); INCS=$(get CXX_INCLUDES); FLAGS=$(get CXX_FLAGS)
for tu in dali/integration-api/scene.cpp dali/internal/event/common/scene-impl.cpp \
          dali/internal/event/actors/actor-impl.cpp dali/internal/event/actors/actor-property-handler.cpp \
          dali/internal/event/actors/actor-language-table.cpp dali/internal/event/actors/actor-parent-impl.cpp \
          dali/internal/event/actors/layer-impl.cpp dali/internal/common/core-impl.cpp \
          dali/public-api/actors/actor.cpp; do
  eval g++ $DEFS $INCS $FLAGS -fsyntax-only $tu && echo "OK   $tu" || echo "FAIL $tu"
done'
```

Expected: nine `OK` lines and no compiler output. The flags include `-Werror=shadow -Wold-style-cast -Werror -Wall
-Wextra`.

### 10.2 Adaptor, single TU (the core working tree must contain the core edits)

```bash
bash -c '
cd /home/jae/dali/lang-build/adaptor
F=/home/jae/dali/lang-build/adaptor/CMakeFiles/dali3-adaptor.dir/flags.make
get() { sed -n "s/^$1 = //p" "$F" | sed "s#/home/jae/dali/dali-adaptor-language#/home/jae/dali/dali-adaptor#g"; }
DEFS=$(get CXX_DEFINES); FLAGS=$(get CXX_FLAGS)
INCS=$(get CXX_INCLUDES | sed "0,\#-I/home/jae/dali/lang-env/opt/include/dali3#s##-I/home/jae/dali/dali-core -I/home/jae/dali/lang-env/opt/include/dali3#")
eval g++ $DEFS $INCS $FLAGS -include cstdint -fsyntax-only /home/jae/dali/dali-adaptor/dali/internal/adaptor/common/adaptor-impl.cpp \
  && echo "OK   adaptor-impl.cpp" || echo "FAIL adaptor-impl.cpp"'
```

Expected: one `OK` line. `-I/home/jae/dali/dali-core` comes first, so `<dali/integration-api/scene.h>` is the edited
header, not the installed one.

### 10.3 UTC files

```bash
bash -c '
C=/home/jae/dali/dali-core; T=$C/automated-tests/src; P=/home/jae/dali/lang-env/opt/include/dali3
g++ -std=gnu++17 -O0 -Wall -Werror -Wno-unused-result -I$T/common -I$C -I$T/dali -I$P -I$T/dali/dali-test-suite-utils \
    -fsyntax-only $T/dali/utc-Dali-SystemLayoutDirection.cpp && echo "OK   utc-Dali-SystemLayoutDirection.cpp"
g++ -std=gnu++17 -O0 -Wall -Werror -Wno-unused-result -I$T/common -I$C -I$T/dali-internal -I$P -I$T/dali/dali-test-suite-utils -I$T/dali-devel \
    -fsyntax-only $T/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp && echo "OK   utc-Dali-Internal-ActorLanguageTable.cpp"'
```

The repository root is before the installed directory, so `<dali/...>` resolves to the edited tree. `--coverage` is
left out on purpose (it writes a `.gcno` file even with `-fsyntax-only`).

### 10.4 Formatting and scope

```bash
cd /home/jae/dali/dali-core && git clang-format --diff                 # modified tracked files
clang-format --style=file --dry-run -Werror automated-tests/src/dali/utc-Dali-SystemLayoutDirection.cpp   # new file
git status --short    # 13 lines " M" (11 product files, CMakeLists.txt, the internal UTC), 1 line "??" (the new UTC)
git diff --stat | tail -1   # 13 files changed, 336 insertions(+), 6 deletions(-)
wc -l automated-tests/src/dali/utc-Dali-SystemLayoutDirection.cpp   # 901
cd /home/jae/dali/dali-adaptor && git clang-format --diff
git status --short    # 1 line " M": dali/internal/adaptor/common/adaptor-impl.cpp
git diff --stat | tail -1   # 1 file changed, 3 insertions(+), 3 deletions(-)
```

`git clang-format --diff` prints `clang-format did not modify any files` (or `no modified files to format`) when
clean. `build/scripts/dali_env` must not appear in `git status`.

### 10.5 When the user allows a build and a run (not in this job)

- `tct-dali-core`: the 19 new cases; `UtcDaliActorLayoutDirectionProperty`, `UtcDaliActorLayoutDirectionLegacyProperty`,
  `UtcDaliActorLayoutDirectionSignal`, `UtcDaliActorSetGetLayoutDirectionNewP`,
  `UtcDaliActorSetGetInheritLayoutDirectionNewP`; the `utc-Dali-Scene.cpp` cases (root layers are destroyed through
  the changed `~Actor` condition).
- `tct-dali-internal-core`: the `UtcDaliInternalActorLanguageTable*` cases.
- On screen with the rebuilt adaptor: start in a right-to-left locale (the window follows), a language change with a
  root layer the application set (it keeps its direction, no signal), the same after
  `SetLayoutDirection(LayoutDirection::INHERIT)` (it follows from the next change), a second window (adding it does
  not change what the first root layer returns).

## 11. Steps for the Implementer

Do not build, do not run UTCs, do not commit, do not stage, do not create or switch branches, do not touch dali-ui,
the other branches, the stash or `build/scripts/dali_env`. Add no friend class and no virtual function. Leave the
changes uncommitted on the prepared branches.

1. Check: `git -C /home/jae/dali/dali-core status --short` and `git -C /home/jae/dali/dali-adaptor status --short` are
   empty; both are on `KeepRootLayoutDirectionSetByApp` (`e920b0755`, `1275457bf`).
2. Core product edits c1-c23 with the Edit tool. Every `Before` block is unique in its file.
3. Tests: t1; then, with the `extract` helper below, in `/home/jae/dali/dali-core`:
   `extract utc-new-file > automated-tests/src/dali/utc-Dali-SystemLayoutDirection.cpp` (t2) and
   `{ echo; extract utc-internal-append; } >> automated-tests/src/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp`
   (t3: one empty line, then the case). The sha256 of each extracted block is in section 13.
4. Core checks: 10.1, 10.3, 10.4. Fix what they report; record every deviation from this plan.
5. Adaptor edits a1, a2; checks 10.2, 10.4.
6. Design document patch, NOT applied: `extract design-doc-diff > /home/jae/ai/locale-impl/phase2c-design-doc.diff`,
   then `cd /home/jae/ai && patch -p1 --dry-run < locale-impl/phase2c-design-doc.diff` (expected: `checking file
   locale-subtree-design.md`, no reject). Do not run it without `--dry-run`.
7. `extract pr-core > /home/jae/ai/pr-keep-root-layout-direction-core.md`,
   `extract pr-adaptor > /home/jae/ai/pr-keep-root-layout-direction-adaptor.md`, and write
   `/home/jae/ai/locale-impl/phase2c-commit-msgs.md` with the two drafts of 7.4 (`extract commit-core`,
   `extract commit-adaptor`) and the staging list of 1.2 and 1.3.
8. Report in `/home/jae/ai/locale-impl/phase2c-impl.md`: what was applied, the outputs of the checks, deviations.

The `extract` helper (bash; the Python lines must start in column 1):

```bash
extract() { python3 -I -c '
import re, sys
text = open("/home/jae/ai/locale-impl/phase2c-plan.md", encoding="utf-8").read()
label = sys.argv[1]
m = re.search("<!-- BEGIN " + re.escape(label) + " -->\n~~~~[a-z]*\n(.*?\n)~~~~\n<!-- END " + re.escape(label) + " -->", text, re.S)
sys.stdout.write(m.group(1))
' "$1"; }
```

After the user approves (not part of the Implementer stage): stage explicit paths only (the 14 paths of 1.2 in
dali-core, the 1 path of 1.3 in dali-adaptor; never `-A` or `-u`), check `git diff --cached --stat`, commit with
`git commit -F <message file>`.

Points for the Reviewer.

- `GetLayoutDirectionValue()` against `scripting.h:106-142`: same accepted types, same conversion, one
  `EnumStringToInteger` call.
- `Actor::ApplySystemLayoutDirection()` against `object-impl.cpp:399-515`: same statements, same order, same value.
- App-set is recorded before `SetLayoutDirectionIfChanged()` and does not depend on the comparison (F-2).
- The getter rule is exactly "root layer, inherit bit set, system-applied, not app-set" (Q1, Q2), and
  `systemApplied` is set for the called root layer only, after the app-set test (I-1).
- Only a root layer with the inherit bit set reaches the table from the getter; `actor-impl.h` gains no include.
- `~Actor`: the `mIsRoot` condition is inside the `IsCoreRunning()` block; `RemoveActor()` on an actor without
  entries erases nothing.
- No friend class, no virtual function, no data member in `Actor`, `Layer`, `Scene`; `Integration::Scene` gains one
  non-virtual member.
- The public sentences (c21-c23) name the platform only.
- The adaptor diff: two calls, one comment, the unused local removed, nothing else.
- The new UTCs were not run: read 6.2 and 6.3 against the code.
- `build/scripts/dali_env`, the phase 2 branches, the stash and dali-ui are untouched.

## 12. Open questions

- Q4 The wording of the three public doc notes (c21-c23) and of the integration doc (c2), for the user's final
  approval. They are adjusted to Q1 and Q2 (5.7).
- I-1 (section 4) Confirm that a call skipped because the root layer is app-set does not make the root layer
  system-applied.

Closed by the coordinator: Q1 (app-set root layers are excluded from the getter rule), Q2 (per-root-layer state),
Q3 (no notification on an app-set root layer), Q5 (new adaptor Change-Id).

## Appendix A. New file `automated-tests/src/dali/utc-Dali-SystemLayoutDirection.cpp`

Formatted with the repository `.clang-format` (clang-format on stdin). Not compiled, not run.

<!-- BEGIN utc-new-file -->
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

//& set: DaliSystemLayoutDirection

using namespace Dali;

void utc_dali_system_layout_direction_startup(void)
{
  test_return_value = TET_UNDEF;
}

void utc_dali_system_layout_direction_cleanup(void)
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

struct PropertySetRecord
{
  Handle          object;         ///< The object whose PropertySetSignal was emitted
  Property::Index index;          ///< The property index passed to the callback
  Property::Value value;          ///< The value passed to the callback
  size_t          directionCount; ///< The number of DirectionRecords that existed when the callback was called
};

/**
 * Functor that records the emissions of PropertySetSignal, with the number of
 * LayoutDirectionChangedSignal emissions that were recorded before each of them.
 */
struct PropertySetRecorder
{
  PropertySetRecorder(std::vector<PropertySetRecord>& records, const std::vector<DirectionRecord>& directionRecords)
  : mRecords(records),
    mDirectionRecords(directionRecords)
  {
  }

  void operator()(Handle object, Property::Index index, const Property::Value& value)
  {
    mRecords.push_back({object, index, value, mDirectionRecords.size()});
  }

  std::vector<PropertySetRecord>&     mRecords;
  const std::vector<DirectionRecord>& mDirectionRecords;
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

/**
 * Checks what the getters of a root layer return.
 * @param[in] rootLayer The root layer
 * @param[in] setDirection The expected GetLayoutDirection() and Actor::Property::LAYOUT_DIRECTION
 * @param[in] usedDirection The expected GetEffectiveLayoutDirection() and DevelActor::Property::LAYOUT_DIRECTION_LEGACY
 * @param[in] inherit The expected DevelActor::Property::INHERIT_LAYOUT_DIRECTION_LEGACY
 * @param[in] location The TEST_LOCATION of the caller
 */
void CheckRootLayer(Layer rootLayer, LayoutDirection::Type setDirection, LayoutDirection::Type usedDirection, bool inherit, const char* location)
{
  DALI_TEST_EQUALS(rootLayer.GetLayoutDirection(), setDirection, location);
  DALI_TEST_EQUALS(rootLayer.GetProperty<int>(Actor::Property::LAYOUT_DIRECTION), static_cast<int>(setDirection), location);
  DALI_TEST_EQUALS(rootLayer.GetCurrentProperty<int>(Actor::Property::LAYOUT_DIRECTION), static_cast<int>(setDirection), location);
  DALI_TEST_EQUALS(rootLayer.GetEffectiveLayoutDirection(), usedDirection, location);
  DALI_TEST_EQUALS(rootLayer.GetProperty<int>(DevelActor::Property::LAYOUT_DIRECTION_LEGACY), static_cast<int>(usedDirection), location);
  DALI_TEST_EQUALS(rootLayer.GetProperty<bool>(DevelActor::Property::INHERIT_LAYOUT_DIRECTION_LEGACY), inherit, location);
}

} // namespace

int UtcDaliSceneApplySystemLayoutDirectionP(void)
{
  TestApplication application;
  tet_infoline("Testing Dali::Integration::Scene::ApplySystemLayoutDirection on a root layer that the application has not set");

  Dali::Integration::Scene scene     = application.GetScene();
  Layer                    rootLayer = scene.GetRootLayer();

  Actor child         = Actor::New();
  Actor explicitChild = Actor::New();
  Actor grandChild    = Actor::New();
  rootLayer.Add(child);
  rootLayer.Add(explicitChild);
  explicitChild.Add(grandChild);
  explicitChild.SetLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);

  // A root layer that nobody has set inherits, and uses LEFT_TO_RIGHT
  CheckRootLayer(rootLayer, LayoutDirection::INHERIT, LayoutDirection::LEFT_TO_RIGHT, true, TEST_LOCATION);

  scene.ApplySystemLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);

  // The root layer is set as Actor::Property::LAYOUT_DIRECTION sets it
  CheckRootLayer(rootLayer, LayoutDirection::RIGHT_TO_LEFT, LayoutDirection::RIGHT_TO_LEFT, false, TEST_LOCATION);

  // The actors that inherit from the root layer follow. An actor whose direction has been set keeps it, with its subtree
  DALI_TEST_EQUALS(child.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(child.GetLayoutDirection(), LayoutDirection::INHERIT, TEST_LOCATION);
  DALI_TEST_EQUALS(explicitChild.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(grandChild.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);

  // Every call is applied
  scene.ApplySystemLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  CheckRootLayer(rootLayer, LayoutDirection::LEFT_TO_RIGHT, LayoutDirection::LEFT_TO_RIGHT, false, TEST_LOCATION);
  DALI_TEST_EQUALS(child.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);

  END_TEST;
}

int UtcDaliSceneApplySystemLayoutDirectionAsSetPropertyP(void)
{
  TestApplication application;
  tet_infoline("Testing that Dali::Integration::Scene::ApplySystemLayoutDirection sets and notifies as setting Actor::Property::LAYOUT_DIRECTION does");

  TestRenderSurface*       surface       = nullptr;
  Dali::Integration::Scene systemScene   = application.GetScene();
  Dali::Integration::Scene propertyScene = CreateSceneWithSurface(surface);
  ProcessNewScenes(application);

  // The first root layer is set by the platform, the second one through the property, with the same values
  Layer systemRoot    = systemScene.GetRootLayer();
  Layer propertyRoot  = propertyScene.GetRootLayer();
  Actor systemChild   = Actor::New();
  Actor propertyChild = Actor::New();
  systemRoot.Add(systemChild);
  propertyRoot.Add(propertyChild);

  std::vector<DirectionRecord>   systemDirections;
  std::vector<DirectionRecord>   propertyDirections;
  std::vector<PropertySetRecord> systemSets;
  std::vector<PropertySetRecord> propertySets;
  systemRoot.LayoutDirectionChangedSignal().Connect(&application, DirectionRecorder(systemDirections));
  systemChild.LayoutDirectionChangedSignal().Connect(&application, DirectionRecorder(systemDirections));
  systemRoot.PropertySetSignal().Connect(&application, PropertySetRecorder(systemSets, systemDirections));
  propertyRoot.LayoutDirectionChangedSignal().Connect(&application, DirectionRecorder(propertyDirections));
  propertyChild.LayoutDirectionChangedSignal().Connect(&application, DirectionRecorder(propertyDirections));
  propertyRoot.PropertySetSignal().Connect(&application, PropertySetRecorder(propertySets, propertyDirections));

  // The first value on root layers that inherit, values that change the direction and values that change nothing
  const LayoutDirection::Type directions[] = {LayoutDirection::LEFT_TO_RIGHT, LayoutDirection::RIGHT_TO_LEFT, LayoutDirection::RIGHT_TO_LEFT, LayoutDirection::LEFT_TO_RIGHT, LayoutDirection::LEFT_TO_RIGHT, LayoutDirection::RIGHT_TO_LEFT};
  for(LayoutDirection::Type direction : directions)
  {
    systemScene.ApplySystemLayoutDirection(direction);
    propertyRoot.SetProperty(Actor::Property::LAYOUT_DIRECTION, direction);

    DALI_TEST_EQUALS(systemRoot.GetLayoutDirection(), direction, TEST_LOCATION);
    DALI_TEST_EQUALS(systemRoot.GetLayoutDirection(), propertyRoot.GetLayoutDirection(), TEST_LOCATION);
    DALI_TEST_EQUALS(systemRoot.GetEffectiveLayoutDirection(), propertyRoot.GetEffectiveLayoutDirection(), TEST_LOCATION);
    DALI_TEST_EQUALS(systemRoot.GetProperty<int>(DevelActor::Property::LAYOUT_DIRECTION_LEGACY), propertyRoot.GetProperty<int>(DevelActor::Property::LAYOUT_DIRECTION_LEGACY), TEST_LOCATION);
    DALI_TEST_EQUALS(systemRoot.GetProperty<bool>(DevelActor::Property::INHERIT_LAYOUT_DIRECTION_LEGACY), propertyRoot.GetProperty<bool>(DevelActor::Property::INHERIT_LAYOUT_DIRECTION_LEGACY), TEST_LOCATION);
    DALI_TEST_EQUALS(systemChild.GetEffectiveLayoutDirection(), propertyChild.GetEffectiveLayoutDirection(), TEST_LOCATION);
  }

  // LayoutDirectionChangedSignal: the root layer and then its child, only when the direction changes
  DALI_TEST_EQUALS(systemDirections.size(), 6u, TEST_LOCATION);
  DALI_TEST_EQUALS(propertyDirections.size(), 6u, TEST_LOCATION);
  for(size_t i = 0; i < systemDirections.size(); ++i)
  {
    DALI_TEST_CHECK(systemDirections[i].actor == ((i % 2u == 0u) ? Actor(systemRoot) : systemChild));
    DALI_TEST_CHECK(propertyDirections[i].actor == ((i % 2u == 0u) ? Actor(propertyRoot) : propertyChild));
    DALI_TEST_EQUALS(systemDirections[i].direction, propertyDirections[i].direction, TEST_LOCATION);
  }

  // PropertySetSignal: once per call, also when nothing changes, after the layout directions have changed
  DALI_TEST_EQUALS(systemSets.size(), 6u, TEST_LOCATION);
  DALI_TEST_EQUALS(propertySets.size(), 6u, TEST_LOCATION);
  for(size_t i = 0; i < systemSets.size(); ++i)
  {
    DALI_TEST_CHECK(systemSets[i].object == systemRoot);
    DALI_TEST_CHECK(propertySets[i].object == propertyRoot);
    DALI_TEST_EQUALS(systemSets[i].index, static_cast<Property::Index>(Actor::Property::LAYOUT_DIRECTION), TEST_LOCATION);
    DALI_TEST_EQUALS(systemSets[i].index, propertySets[i].index, TEST_LOCATION);
    DALI_TEST_EQUALS(systemSets[i].value.GetType(), Property::INTEGER, TEST_LOCATION);
    DALI_TEST_EQUALS(systemSets[i].value.GetType(), propertySets[i].value.GetType(), TEST_LOCATION);
    DALI_TEST_EQUALS(systemSets[i].value.Get<int>(), static_cast<int>(directions[i]), TEST_LOCATION);
    DALI_TEST_EQUALS(systemSets[i].value.Get<int>(), propertySets[i].value.Get<int>(), TEST_LOCATION);
    DALI_TEST_EQUALS(systemSets[i].directionCount, propertySets[i].directionCount, TEST_LOCATION);
  }
  DALI_TEST_EQUALS(systemSets[0].directionCount, 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(systemSets[1].directionCount, 2u, TEST_LOCATION);
  DALI_TEST_EQUALS(systemSets[2].directionCount, 2u, TEST_LOCATION);
  DALI_TEST_EQUALS(systemSets[5].directionCount, 6u, TEST_LOCATION);

  delete surface;
  END_TEST;
}

int UtcDaliSceneApplySystemLayoutDirectionSetByApplicationP(void)
{
  TestApplication application;
  tet_infoline("Testing that the system layout direction does not change a root layer whose layout direction the application has set");

  TestRenderSurface*       secondSurface = nullptr;
  TestRenderSurface*       thirdSurface  = nullptr;
  Dali::Integration::Scene firstScene    = application.GetScene();
  Dali::Integration::Scene secondScene   = CreateSceneWithSurface(secondSurface);
  Dali::Integration::Scene thirdScene    = CreateSceneWithSurface(thirdSurface);
  ProcessNewScenes(application);

  Layer firstRoot  = firstScene.GetRootLayer();
  Layer secondRoot = secondScene.GetRootLayer();
  Layer thirdRoot  = thirdScene.GetRootLayer();
  Actor child      = Actor::New();
  firstRoot.Add(child);

  // Set through the method, through the property as an integer and through the property as a string
  firstRoot.SetLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  secondRoot.SetProperty(Actor::Property::LAYOUT_DIRECTION, LayoutDirection::RIGHT_TO_LEFT);
  thirdRoot.SetProperty(Actor::Property::LAYOUT_DIRECTION, "RIGHT_TO_LEFT");

  std::vector<DirectionRecord>   directionRecords;
  std::vector<PropertySetRecord> propertySetRecords;
  firstRoot.LayoutDirectionChangedSignal().Connect(&application, DirectionRecorder(directionRecords));
  child.LayoutDirectionChangedSignal().Connect(&application, DirectionRecorder(directionRecords));
  firstRoot.PropertySetSignal().Connect(&application, PropertySetRecorder(propertySetRecords, directionRecords));
  secondRoot.PropertySetSignal().Connect(&application, PropertySetRecorder(propertySetRecords, directionRecords));
  thirdRoot.PropertySetSignal().Connect(&application, PropertySetRecorder(propertySetRecords, directionRecords));

  // Neither another direction nor the same direction changes the root layers
  const LayoutDirection::Type directions[] = {LayoutDirection::LEFT_TO_RIGHT, LayoutDirection::RIGHT_TO_LEFT, LayoutDirection::LEFT_TO_RIGHT};
  for(LayoutDirection::Type direction : directions)
  {
    firstScene.ApplySystemLayoutDirection(direction);
    secondScene.ApplySystemLayoutDirection(direction);
    thirdScene.ApplySystemLayoutDirection(direction);

    CheckRootLayer(firstRoot, LayoutDirection::RIGHT_TO_LEFT, LayoutDirection::RIGHT_TO_LEFT, false, TEST_LOCATION);
    CheckRootLayer(secondRoot, LayoutDirection::RIGHT_TO_LEFT, LayoutDirection::RIGHT_TO_LEFT, false, TEST_LOCATION);
    CheckRootLayer(thirdRoot, LayoutDirection::RIGHT_TO_LEFT, LayoutDirection::RIGHT_TO_LEFT, false, TEST_LOCATION);
    DALI_TEST_EQUALS(child.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  }

  // and nothing is notified
  DALI_TEST_EQUALS(directionRecords.size(), 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(propertySetRecords.size(), 0u, TEST_LOCATION);

  delete secondSurface;
  delete thirdSurface;
  END_TEST;
}

int UtcDaliSceneApplySystemLayoutDirectionSameValueP(void)
{
  TestApplication application;
  tet_infoline("Testing that setting the direction a root layer already has makes the root layer keep it");

  Dali::Integration::Scene scene     = application.GetScene();
  Layer                    rootLayer = scene.GetRootLayer();

  scene.ApplySystemLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  CheckRootLayer(rootLayer, LayoutDirection::RIGHT_TO_LEFT, LayoutDirection::RIGHT_TO_LEFT, false, TEST_LOCATION);

  std::vector<DirectionRecord>   directionRecords;
  std::vector<PropertySetRecord> propertySetRecords;
  rootLayer.LayoutDirectionChangedSignal().Connect(&application, DirectionRecorder(directionRecords));
  rootLayer.PropertySetSignal().Connect(&application, PropertySetRecorder(propertySetRecords, directionRecords));

  // The application sets the value that the platform applied: nothing changes, and the set is notified
  rootLayer.SetLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  DALI_TEST_EQUALS(directionRecords.size(), 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(propertySetRecords.size(), 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(propertySetRecords[0].value.Get<int>(), static_cast<int>(LayoutDirection::RIGHT_TO_LEFT), TEST_LOCATION);

  // From then on the platform does not change the root layer
  scene.ApplySystemLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  CheckRootLayer(rootLayer, LayoutDirection::RIGHT_TO_LEFT, LayoutDirection::RIGHT_TO_LEFT, false, TEST_LOCATION);
  DALI_TEST_EQUALS(directionRecords.size(), 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(propertySetRecords.size(), 1u, TEST_LOCATION);

  END_TEST;
}

int UtcDaliSceneApplySystemLayoutDirectionInheritP(void)
{
  TestApplication application;
  tet_infoline("Testing that a root layer set back to LayoutDirection::INHERIT takes the system layout direction again from the next call");

  Dali::Integration::Scene scene     = application.GetScene();
  Layer                    rootLayer = scene.GetRootLayer();
  Actor                    child     = Actor::New();
  rootLayer.Add(child);

  scene.ApplySystemLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  rootLayer.SetLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  scene.ApplySystemLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  CheckRootLayer(rootLayer, LayoutDirection::RIGHT_TO_LEFT, LayoutDirection::RIGHT_TO_LEFT, false, TEST_LOCATION);

  std::vector<DirectionRecord>   directionRecords;
  std::vector<PropertySetRecord> propertySetRecords;
  rootLayer.LayoutDirectionChangedSignal().Connect(&application, DirectionRecorder(directionRecords));
  child.LayoutDirectionChangedSignal().Connect(&application, DirectionRecorder(directionRecords));
  rootLayer.PropertySetSignal().Connect(&application, PropertySetRecorder(propertySetRecords, directionRecords));

  // INHERIT changes no layout direction at once. Only the set itself is notified
  rootLayer.SetLayoutDirection(LayoutDirection::INHERIT);
  DALI_TEST_EQUALS(directionRecords.size(), 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(propertySetRecords.size(), 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(propertySetRecords[0].value.Get<int>(), static_cast<int>(LayoutDirection::INHERIT), TEST_LOCATION);
  DALI_TEST_EQUALS(child.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);

  // The root layer inherits again and keeps its direction. The platform has applied a direction to it before,
  // so it returns the direction it uses, not INHERIT
  CheckRootLayer(rootLayer, LayoutDirection::RIGHT_TO_LEFT, LayoutDirection::RIGHT_TO_LEFT, true, TEST_LOCATION);

  // The next call is applied, as it was before the application set a direction
  scene.ApplySystemLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  CheckRootLayer(rootLayer, LayoutDirection::LEFT_TO_RIGHT, LayoutDirection::LEFT_TO_RIGHT, false, TEST_LOCATION);
  DALI_TEST_EQUALS(child.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(directionRecords.size(), 2u, TEST_LOCATION);
  DALI_TEST_CHECK(directionRecords[0].actor == rootLayer);
  DALI_TEST_EQUALS(directionRecords[0].direction, LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_CHECK(directionRecords[1].actor == child);
  DALI_TEST_EQUALS(directionRecords[1].direction, LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(propertySetRecords.size(), 2u, TEST_LOCATION);
  DALI_TEST_EQUALS(propertySetRecords[1].value.Get<int>(), static_cast<int>(LayoutDirection::LEFT_TO_RIGHT), TEST_LOCATION);
  DALI_TEST_EQUALS(propertySetRecords[1].directionCount, 2u, TEST_LOCATION);

  // and so are the following ones
  scene.ApplySystemLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  CheckRootLayer(rootLayer, LayoutDirection::RIGHT_TO_LEFT, LayoutDirection::RIGHT_TO_LEFT, false, TEST_LOCATION);
  DALI_TEST_EQUALS(directionRecords.size(), 4u, TEST_LOCATION);
  DALI_TEST_EQUALS(propertySetRecords.size(), 3u, TEST_LOCATION);

  END_TEST;
}

int UtcDaliSceneApplySystemLayoutDirectionGetterP(void)
{
  TestApplication application;
  tet_infoline("Testing that a root layer returns the direction it uses instead of LayoutDirection::INHERIT once the system layout direction has been applied to it");

  Dali::Integration::Scene scene     = application.GetScene();
  Layer                    rootLayer = scene.GetRootLayer();

  // Before the platform applies the system layout direction to it, a root layer is like any other actor
  rootLayer.SetLayoutDirection(LayoutDirection::INHERIT);
  CheckRootLayer(rootLayer, LayoutDirection::INHERIT, LayoutDirection::LEFT_TO_RIGHT, true, TEST_LOCATION);
  rootLayer.SetLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  CheckRootLayer(rootLayer, LayoutDirection::RIGHT_TO_LEFT, LayoutDirection::RIGHT_TO_LEFT, false, TEST_LOCATION);
  rootLayer.SetLayoutDirection(LayoutDirection::INHERIT);
  CheckRootLayer(rootLayer, LayoutDirection::INHERIT, LayoutDirection::RIGHT_TO_LEFT, true, TEST_LOCATION);

  // The platform applies it
  scene.ApplySystemLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  CheckRootLayer(rootLayer, LayoutDirection::LEFT_TO_RIGHT, LayoutDirection::LEFT_TO_RIGHT, false, TEST_LOCATION);

  // From then on the root layer returns the direction it uses, also when it inherits
  rootLayer.SetLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  rootLayer.SetLayoutDirection(LayoutDirection::INHERIT);
  CheckRootLayer(rootLayer, LayoutDirection::RIGHT_TO_LEFT, LayoutDirection::RIGHT_TO_LEFT, true, TEST_LOCATION);

  // Only root layers: other actors that inherit still return INHERIT, with or without a parent
  Layer layer    = Layer::New();
  Actor actor    = Actor::New();
  Actor offScene = Actor::New();
  rootLayer.Add(layer);
  rootLayer.Add(actor);
  DALI_TEST_EQUALS(layer.GetLayoutDirection(), LayoutDirection::INHERIT, TEST_LOCATION);
  DALI_TEST_EQUALS(actor.GetLayoutDirection(), LayoutDirection::INHERIT, TEST_LOCATION);
  DALI_TEST_EQUALS(offScene.GetLayoutDirection(), LayoutDirection::INHERIT, TEST_LOCATION);
  DALI_TEST_EQUALS(actor.GetProperty<int>(Actor::Property::LAYOUT_DIRECTION), static_cast<int>(LayoutDirection::INHERIT), TEST_LOCATION);
  DALI_TEST_EQUALS(layer.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);

  // The root layer inherits: the next call is applied
  scene.ApplySystemLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  CheckRootLayer(rootLayer, LayoutDirection::LEFT_TO_RIGHT, LayoutDirection::LEFT_TO_RIGHT, false, TEST_LOCATION);
  DALI_TEST_EQUALS(layer.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);

  END_TEST;
}

int UtcDaliSceneApplySystemLayoutDirectionGetterOtherSceneP(void)
{
  TestApplication application;
  tet_infoline("Testing that the system layout direction applied to one root layer does not change what another root layer returns");

  TestRenderSurface*       surface     = nullptr;
  Dali::Integration::Scene firstScene  = application.GetScene();
  Dali::Integration::Scene secondScene = CreateSceneWithSurface(surface);
  ProcessNewScenes(application);

  Layer firstRoot  = firstScene.GetRootLayer();
  Layer secondRoot = secondScene.GetRootLayer();

  // The platform applies the system layout direction to the second root layer only, as when a window is added
  secondScene.ApplySystemLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);

  // The first root layer has not received it: it still returns INHERIT
  CheckRootLayer(firstRoot, LayoutDirection::INHERIT, LayoutDirection::LEFT_TO_RIGHT, true, TEST_LOCATION);
  firstRoot.SetLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  firstRoot.SetLayoutDirection(LayoutDirection::INHERIT);
  CheckRootLayer(firstRoot, LayoutDirection::INHERIT, LayoutDirection::RIGHT_TO_LEFT, true, TEST_LOCATION);

  // The second root layer has received it: it returns the direction it uses
  CheckRootLayer(secondRoot, LayoutDirection::LEFT_TO_RIGHT, LayoutDirection::LEFT_TO_RIGHT, false, TEST_LOCATION);
  secondRoot.SetLayoutDirection(LayoutDirection::INHERIT);
  CheckRootLayer(secondRoot, LayoutDirection::LEFT_TO_RIGHT, LayoutDirection::LEFT_TO_RIGHT, true, TEST_LOCATION);

  // Once the first root layer has received it as well, it returns the direction it uses
  firstScene.ApplySystemLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  CheckRootLayer(firstRoot, LayoutDirection::LEFT_TO_RIGHT, LayoutDirection::LEFT_TO_RIGHT, false, TEST_LOCATION);
  firstRoot.SetLayoutDirection(LayoutDirection::INHERIT);
  CheckRootLayer(firstRoot, LayoutDirection::LEFT_TO_RIGHT, LayoutDirection::LEFT_TO_RIGHT, true, TEST_LOCATION);

  delete surface;
  END_TEST;
}

int UtcDaliSceneApplySystemLayoutDirectionGetterSetByApplicationP(void)
{
  TestApplication application;
  tet_infoline("Testing that a root layer whose layout direction the application has set returns LayoutDirection::INHERIT when the legacy inherit flag is set on it");

  Dali::Integration::Scene scene     = application.GetScene();
  Layer                    rootLayer = scene.GetRootLayer();

  // The platform applies the system layout direction, and then the application sets a direction
  scene.ApplySystemLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  rootLayer.SetLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  CheckRootLayer(rootLayer, LayoutDirection::LEFT_TO_RIGHT, LayoutDirection::LEFT_TO_RIGHT, false, TEST_LOCATION);

  // The legacy inherit flag does not undo the set of the application: the root layer returns INHERIT, as an actor does
  rootLayer.SetProperty(DevelActor::Property::INHERIT_LAYOUT_DIRECTION_LEGACY, true);
  CheckRootLayer(rootLayer, LayoutDirection::INHERIT, LayoutDirection::LEFT_TO_RIGHT, true, TEST_LOCATION);

  // and the platform still does not change the root layer
  scene.ApplySystemLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  CheckRootLayer(rootLayer, LayoutDirection::INHERIT, LayoutDirection::LEFT_TO_RIGHT, true, TEST_LOCATION);

  // Once the application sets INHERIT, the root layer returns the direction it uses, and the next call is applied
  rootLayer.SetLayoutDirection(LayoutDirection::INHERIT);
  CheckRootLayer(rootLayer, LayoutDirection::LEFT_TO_RIGHT, LayoutDirection::LEFT_TO_RIGHT, true, TEST_LOCATION);
  scene.ApplySystemLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  CheckRootLayer(rootLayer, LayoutDirection::RIGHT_TO_LEFT, LayoutDirection::RIGHT_TO_LEFT, false, TEST_LOCATION);

  END_TEST;
}

int UtcDaliSceneApplySystemLayoutDirectionGetterSkippedCallP(void)
{
  TestApplication application;
  tet_infoline("Testing that a call that is skipped does not change what the root layer returns after the application sets LayoutDirection::INHERIT");

  Dali::Integration::Scene scene     = application.GetScene();
  Layer                    rootLayer = scene.GetRootLayer();

  // The application sets a direction before the platform applies one, so the call is skipped
  rootLayer.SetLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  scene.ApplySystemLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  CheckRootLayer(rootLayer, LayoutDirection::RIGHT_TO_LEFT, LayoutDirection::RIGHT_TO_LEFT, false, TEST_LOCATION);

  // Nothing has been applied to the root layer yet: set back to INHERIT, it returns INHERIT
  rootLayer.SetLayoutDirection(LayoutDirection::INHERIT);
  CheckRootLayer(rootLayer, LayoutDirection::INHERIT, LayoutDirection::RIGHT_TO_LEFT, true, TEST_LOCATION);

  // The next call is applied. From then on the root layer returns the direction it uses
  scene.ApplySystemLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  CheckRootLayer(rootLayer, LayoutDirection::LEFT_TO_RIGHT, LayoutDirection::LEFT_TO_RIGHT, false, TEST_LOCATION);
  rootLayer.SetLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  rootLayer.SetLayoutDirection(LayoutDirection::INHERIT);
  CheckRootLayer(rootLayer, LayoutDirection::RIGHT_TO_LEFT, LayoutDirection::RIGHT_TO_LEFT, true, TEST_LOCATION);

  END_TEST;
}

int UtcDaliSceneApplySystemLayoutDirectionLegacyPropertiesP(void)
{
  TestApplication application;
  tet_infoline("Testing that the legacy layout direction properties do not make a root layer keep its direction");

  Dali::Integration::Scene scene     = application.GetScene();
  Layer                    rootLayer = scene.GetRootLayer();

  scene.ApplySystemLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);

  // A direction set through the legacy property is replaced by the next call
  rootLayer.SetProperty(DevelActor::Property::LAYOUT_DIRECTION_LEGACY, LayoutDirection::RIGHT_TO_LEFT);
  CheckRootLayer(rootLayer, LayoutDirection::RIGHT_TO_LEFT, LayoutDirection::RIGHT_TO_LEFT, false, TEST_LOCATION);
  scene.ApplySystemLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  CheckRootLayer(rootLayer, LayoutDirection::LEFT_TO_RIGHT, LayoutDirection::LEFT_TO_RIGHT, false, TEST_LOCATION);

  // The legacy inherit flag keeps its value until the next call, which is applied and clears it
  rootLayer.SetProperty(DevelActor::Property::INHERIT_LAYOUT_DIRECTION_LEGACY, true);
  CheckRootLayer(rootLayer, LayoutDirection::LEFT_TO_RIGHT, LayoutDirection::LEFT_TO_RIGHT, true, TEST_LOCATION);
  scene.ApplySystemLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  CheckRootLayer(rootLayer, LayoutDirection::RIGHT_TO_LEFT, LayoutDirection::RIGHT_TO_LEFT, false, TEST_LOCATION);

  // Clearing the flag does not make the root layer keep its direction either
  rootLayer.SetProperty(DevelActor::Property::INHERIT_LAYOUT_DIRECTION_LEGACY, false);
  scene.ApplySystemLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  CheckRootLayer(rootLayer, LayoutDirection::LEFT_TO_RIGHT, LayoutDirection::LEFT_TO_RIGHT, false, TEST_LOCATION);

  END_TEST;
}

int UtcDaliSceneApplySystemLayoutDirectionLegacyPropertiesSetByApplicationP(void)
{
  TestApplication application;
  tet_infoline("Testing the legacy layout direction properties on a root layer whose layout direction the application has set");

  Dali::Integration::Scene scene     = application.GetScene();
  Layer                    rootLayer = scene.GetRootLayer();

  rootLayer.SetLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);

  // The legacy properties work as before, and the platform still does not change the root layer
  rootLayer.SetProperty(DevelActor::Property::LAYOUT_DIRECTION_LEGACY, LayoutDirection::RIGHT_TO_LEFT);
  scene.ApplySystemLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  CheckRootLayer(rootLayer, LayoutDirection::RIGHT_TO_LEFT, LayoutDirection::RIGHT_TO_LEFT, false, TEST_LOCATION);

  rootLayer.SetProperty(DevelActor::Property::INHERIT_LAYOUT_DIRECTION_LEGACY, true);
  scene.ApplySystemLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  CheckRootLayer(rootLayer, LayoutDirection::INHERIT, LayoutDirection::RIGHT_TO_LEFT, true, TEST_LOCATION);

  // Only Actor::Property::LAYOUT_DIRECTION set to INHERIT lets the platform change the root layer again,
  // also when the root layer already inherits
  rootLayer.SetLayoutDirection(LayoutDirection::INHERIT);
  CheckRootLayer(rootLayer, LayoutDirection::INHERIT, LayoutDirection::RIGHT_TO_LEFT, true, TEST_LOCATION);
  scene.ApplySystemLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  CheckRootLayer(rootLayer, LayoutDirection::LEFT_TO_RIGHT, LayoutDirection::LEFT_TO_RIGHT, false, TEST_LOCATION);

  END_TEST;
}

int UtcDaliSceneApplySystemLayoutDirectionMultipleScenesP(void)
{
  TestApplication application;
  tet_infoline("Testing the system layout direction with several scenes: each root layer is kept or changed on its own");

  TestRenderSurface*       surface     = nullptr;
  Dali::Integration::Scene firstScene  = application.GetScene();
  Dali::Integration::Scene secondScene = CreateSceneWithSurface(surface);
  ProcessNewScenes(application);

  Layer firstRoot   = firstScene.GetRootLayer();
  Layer secondRoot  = secondScene.GetRootLayer();
  Actor firstChild  = Actor::New();
  Actor secondChild = Actor::New();
  firstRoot.Add(firstChild);
  secondRoot.Add(secondChild);

  // The application sets the root layer of the first scene only
  firstRoot.SetLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);

  firstScene.ApplySystemLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  secondScene.ApplySystemLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  DALI_TEST_EQUALS(firstRoot.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(firstChild.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(secondRoot.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(secondChild.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);

  // Then it sets the second one, to the direction it already has, and releases the first one
  secondRoot.SetProperty(Actor::Property::LAYOUT_DIRECTION, LayoutDirection::RIGHT_TO_LEFT);
  firstRoot.SetProperty(Actor::Property::LAYOUT_DIRECTION, "INHERIT");

  // The same system layout direction is applied again: the first root layer takes it now
  firstScene.ApplySystemLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  secondScene.ApplySystemLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  DALI_TEST_EQUALS(firstRoot.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(firstChild.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(secondRoot.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);

  // and at the next change the second root layer keeps its direction
  firstScene.ApplySystemLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  secondScene.ApplySystemLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  DALI_TEST_EQUALS(firstRoot.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(firstChild.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(secondRoot.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(secondChild.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);

  delete surface;
  END_TEST;
}

int UtcDaliSceneApplySystemLayoutDirectionSetInCallbackP(void)
{
  TestApplication application;
  tet_infoline("Testing a root layer whose layout direction the application sets from a callback while the system layout direction is applied to it");

  Dali::Integration::Scene scene     = application.GetScene();
  Layer                    rootLayer = scene.GetRootLayer();
  Actor                    child     = Actor::New();
  rootLayer.Add(child);

  std::vector<DirectionRecord>   directionRecords;
  std::vector<PropertySetRecord> propertySetRecords;
  rootLayer.PropertySetSignal().Connect(&application, PropertySetRecorder(propertySetRecords, directionRecords));

  // The application sets the direction that is being applied
  auto callback = [&](Actor, LayoutDirection::Type direction)
  { rootLayer.SetLayoutDirection(direction); };
  child.LayoutDirectionChangedSignal().Connect(&application, callback);

  scene.ApplySystemLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);

  // Both sets are notified, as with nested SetProperty() calls: the set of the application, then the call
  DALI_TEST_EQUALS(propertySetRecords.size(), 2u, TEST_LOCATION);
  DALI_TEST_EQUALS(propertySetRecords[0].value.Get<int>(), static_cast<int>(LayoutDirection::RIGHT_TO_LEFT), TEST_LOCATION);
  DALI_TEST_EQUALS(propertySetRecords[1].value.Get<int>(), static_cast<int>(LayoutDirection::RIGHT_TO_LEFT), TEST_LOCATION);

  // The application has set the root layer, so the root layer keeps the direction
  scene.ApplySystemLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  CheckRootLayer(rootLayer, LayoutDirection::RIGHT_TO_LEFT, LayoutDirection::RIGHT_TO_LEFT, false, TEST_LOCATION);
  DALI_TEST_EQUALS(child.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(propertySetRecords.size(), 2u, TEST_LOCATION);

  END_TEST;
}

int UtcDaliSceneApplySystemLayoutDirectionNestedCallP(void)
{
  TestApplication application;
  tet_infoline("Testing Dali::Integration::Scene::ApplySystemLayoutDirection called from a callback of Dali::Handle::PropertySetSignal");

  TestRenderSurface*       surface     = nullptr;
  Dali::Integration::Scene firstScene  = application.GetScene();
  Dali::Integration::Scene secondScene = CreateSceneWithSurface(surface);
  ProcessNewScenes(application);

  Layer firstRoot  = firstScene.GetRootLayer();
  Layer secondRoot = secondScene.GetRootLayer();

  std::vector<DirectionRecord>   directionRecords;
  std::vector<PropertySetRecord> propertySetRecords;
  secondRoot.PropertySetSignal().Connect(&application, PropertySetRecorder(propertySetRecords, directionRecords));

  // As the platform does: the direction is stored, and then applied to the root layer of every scene
  LayoutDirection::Type systemDirection = LayoutDirection::LEFT_TO_RIGHT;
  auto                  applyToScenes   = [&](LayoutDirection::Type direction)
  {
    systemDirection = direction;
    firstScene.ApplySystemLayoutDirection(systemDirection);
    secondScene.ApplySystemLayoutDirection(systemDirection);
  };

  bool called   = false;
  auto callback = [&](Handle, Property::Index, const Property::Value&)
  {
    if(!called)
    {
      called = true;

      // The system layout direction changes again while the first change is being applied
      applyToScenes(LayoutDirection::LEFT_TO_RIGHT);
    }
  };
  firstRoot.PropertySetSignal().Connect(&application, callback);

  applyToScenes(LayoutDirection::RIGHT_TO_LEFT);

  // Every root layer ends with the direction applied last, as with nested SetProperty() calls
  DALI_TEST_CHECK(called);
  CheckRootLayer(firstRoot, LayoutDirection::LEFT_TO_RIGHT, LayoutDirection::LEFT_TO_RIGHT, false, TEST_LOCATION);
  CheckRootLayer(secondRoot, LayoutDirection::LEFT_TO_RIGHT, LayoutDirection::LEFT_TO_RIGHT, false, TEST_LOCATION);

  // The second root layer is notified by the nested call and by the outer call, both with the direction applied last
  DALI_TEST_EQUALS(propertySetRecords.size(), 2u, TEST_LOCATION);
  DALI_TEST_EQUALS(propertySetRecords[0].value.Get<int>(), static_cast<int>(LayoutDirection::LEFT_TO_RIGHT), TEST_LOCATION);
  DALI_TEST_EQUALS(propertySetRecords[1].value.Get<int>(), static_cast<int>(LayoutDirection::LEFT_TO_RIGHT), TEST_LOCATION);

  // The application has set neither root layer: both take the next change
  applyToScenes(LayoutDirection::RIGHT_TO_LEFT);
  CheckRootLayer(firstRoot, LayoutDirection::RIGHT_TO_LEFT, LayoutDirection::RIGHT_TO_LEFT, false, TEST_LOCATION);
  CheckRootLayer(secondRoot, LayoutDirection::RIGHT_TO_LEFT, LayoutDirection::RIGHT_TO_LEFT, false, TEST_LOCATION);

  delete surface;
  END_TEST;
}

int UtcDaliSceneApplySystemLayoutDirectionSceneChangeInCallbackP(void)
{
  TestApplication application;
  tet_infoline("Testing that a callback can create and discard scenes while the system layout direction is applied");

  TestRenderSurface*       secondSurface = nullptr;
  TestRenderSurface*       newSurface    = nullptr;
  Dali::Integration::Scene firstScene    = application.GetScene();
  Dali::Integration::Scene secondScene   = CreateSceneWithSurface(secondSurface);
  Dali::Integration::Scene newScene;
  ProcessNewScenes(application);

  Layer firstRoot  = firstScene.GetRootLayer();
  Layer secondRoot = secondScene.GetRootLayer();
  Actor child      = Actor::New();
  secondRoot.Add(child);

  bool called   = false;
  auto callback = [&](Actor, LayoutDirection::Type direction)
  {
    if(!called)
    {
      called = true;

      // A scene is added: the platform applies the system layout direction to its root layer at once
      newScene = CreateSceneWithSurface(newSurface);
      newScene.ApplySystemLayoutDirection(direction);

      // and the scene whose root layer is being set is discarded
      secondScene.RemoveSceneObject();
      secondScene.Discard();
    }
  };
  child.LayoutDirectionChangedSignal().Connect(&application, callback);

  firstScene.ApplySystemLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  secondScene.ApplySystemLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);

  DALI_TEST_CHECK(called);
  CheckRootLayer(firstRoot, LayoutDirection::RIGHT_TO_LEFT, LayoutDirection::RIGHT_TO_LEFT, false, TEST_LOCATION);
  CheckRootLayer(secondRoot, LayoutDirection::RIGHT_TO_LEFT, LayoutDirection::RIGHT_TO_LEFT, false, TEST_LOCATION);
  DALI_TEST_EQUALS(child.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_CHECK(newScene);
  CheckRootLayer(newScene.GetRootLayer(), LayoutDirection::RIGHT_TO_LEFT, LayoutDirection::RIGHT_TO_LEFT, false, TEST_LOCATION);

  // Release the discarded scene, and let Core process it and the scene created in the callback
  secondScene.Reset();
  ProcessNewScenes(application);

  delete secondSurface;
  delete newSurface;
  END_TEST;
}

int UtcDaliSceneApplySystemLayoutDirectionInvalidValueN(void)
{
  TestApplication application;
  tet_infoline("Testing that a value that is not a layout direction does not count as set by the application");

  Dali::Integration::Scene scene     = application.GetScene();
  Layer                    rootLayer = scene.GetRootLayer();

  scene.ApplySystemLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);

  // Neither value can be converted: nothing is set, and the platform still changes the root layer
  rootLayer.SetProperty(Actor::Property::LAYOUT_DIRECTION, "INVALID_DIRECTION");
  rootLayer.SetProperty(Actor::Property::LAYOUT_DIRECTION, 1.0f);
  CheckRootLayer(rootLayer, LayoutDirection::LEFT_TO_RIGHT, LayoutDirection::LEFT_TO_RIGHT, false, TEST_LOCATION);
  scene.ApplySystemLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  CheckRootLayer(rootLayer, LayoutDirection::RIGHT_TO_LEFT, LayoutDirection::RIGHT_TO_LEFT, false, TEST_LOCATION);

  // and a root layer that the application has set still keeps its direction
  rootLayer.SetLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  rootLayer.SetProperty(Actor::Property::LAYOUT_DIRECTION, "INVALID_DIRECTION");
  rootLayer.SetProperty(Actor::Property::LAYOUT_DIRECTION, 1.0f);
  scene.ApplySystemLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  CheckRootLayer(rootLayer, LayoutDirection::LEFT_TO_RIGHT, LayoutDirection::LEFT_TO_RIGHT, false, TEST_LOCATION);

  END_TEST;
}

int UtcDaliSceneApplySystemLayoutDirectionSceneDestroyedP(void)
{
  TestApplication application;
  tet_infoline("Testing a root layer whose layout direction the application has set, when its scene and then the root layer are destroyed");

  TestRenderSurface*       surface = nullptr;
  Dali::Integration::Scene scene   = CreateSceneWithSurface(surface);
  ProcessNewScenes(application);

  Layer rootLayer = scene.GetRootLayer();
  rootLayer.SetLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  scene.ApplySystemLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  DALI_TEST_EQUALS(rootLayer.GetLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);

  // The scene is discarded and destroyed. The root layer lives on through its handle and keeps its direction
  scene.RemoveSceneObject();
  scene.Discard();
  scene.Reset();
  ProcessNewScenes(application);
  DALI_TEST_EQUALS(rootLayer.GetLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);

  // The root layer is destroyed while Core is running
  rootLayer.Reset();
  ProcessNewScenes(application);

  // The root layer of a scene created afterwards is a root layer that nobody has set
  TestRenderSurface*       newSurface = nullptr;
  Dali::Integration::Scene newScene   = CreateSceneWithSurface(newSurface);
  ProcessNewScenes(application);
  CheckRootLayer(newScene.GetRootLayer(), LayoutDirection::INHERIT, LayoutDirection::LEFT_TO_RIGHT, true, TEST_LOCATION);
  newScene.ApplySystemLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  CheckRootLayer(newScene.GetRootLayer(), LayoutDirection::RIGHT_TO_LEFT, LayoutDirection::RIGHT_TO_LEFT, false, TEST_LOCATION);

  delete surface;
  delete newSurface;
  END_TEST;
}

int UtcDaliSceneApplySystemLayoutDirectionLanguageP(void)
{
  TestApplication application;
  tet_infoline("Testing that no language sets the layout direction of a root layer or makes the root layer keep its direction");

  Dali::Integration::Scene scene     = application.GetScene();
  Layer                    rootLayer = scene.GetRootLayer();

  application.GetCore().SetDefaultLanguage("ar_EG");
  rootLayer.SetLanguage("ar_EG");
  CheckRootLayer(rootLayer, LayoutDirection::INHERIT, LayoutDirection::LEFT_TO_RIGHT, true, TEST_LOCATION);

  // The root layer has a language, but the application has not set its layout direction: the call is applied
  scene.ApplySystemLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  CheckRootLayer(rootLayer, LayoutDirection::RIGHT_TO_LEFT, LayoutDirection::RIGHT_TO_LEFT, false, TEST_LOCATION);

  // Changing the languages changes no layout direction
  application.GetCore().SetDefaultLanguage("en_US");
  rootLayer.SetLanguage(Actor::INHERIT_LANGUAGE);
  CheckRootLayer(rootLayer, LayoutDirection::RIGHT_TO_LEFT, LayoutDirection::RIGHT_TO_LEFT, false, TEST_LOCATION);

  scene.ApplySystemLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  CheckRootLayer(rootLayer, LayoutDirection::LEFT_TO_RIGHT, LayoutDirection::LEFT_TO_RIGHT, false, TEST_LOCATION);

  END_TEST;
}

int UtcDaliSceneApplySystemLayoutDirectionN(void)
{
  TestApplication application;
  tet_infoline("Testing Dali::Integration::Scene::ApplySystemLayoutDirection with an uninitialized scene handle");

  Dali::Integration::Scene scene;
  try
  {
    scene.ApplySystemLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
    DALI_TEST_CHECK(false); // Should not get here
  }
  catch(...)
  {
    DALI_TEST_CHECK(true); // We expect an assert
  }

  END_TEST;
}
~~~~
<!-- END utc-new-file -->

## Appendix B. Case appended to `automated-tests/src/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp`

Appended after the last case of the file, separated by one empty line. The file needs no new include: `actor-impl.h`
brings `actor-devel.h`, and `dali-test-suite-utils.h` brings `TestApplication`, `TestRenderSurface` and `scene.h`.

<!-- BEGIN utc-internal-append -->
~~~~cpp
int UtcDaliInternalActorLanguageTableRootLayoutDirectionP(void)
{
  TestApplication application;
  tet_infoline("Testing the layout direction entries of root layers in the actor language table");

  Internal::ActorLanguageTable* table = Internal::ActorLanguageTable::Get();
  DALI_TEST_CHECK(table != nullptr);
  DALI_TEST_EQUALS(table->GetRootEntryCount(), 0u, TEST_LOCATION);

  Dali::Integration::Scene scene     = application.GetScene();
  Dali::Layer              rootLayer = scene.GetRootLayer();
  Dali::Actor              rootActor = rootLayer;
  Internal::Actor&         root      = GetImplementation(rootActor);

  // No entry: an actor that is not a root layer, the legacy properties, a value that cannot be converted
  Dali::Actor actor = Dali::Actor::New();
  actor.SetLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  rootLayer.SetProperty(DevelActor::Property::LAYOUT_DIRECTION_LEGACY, LayoutDirection::RIGHT_TO_LEFT);
  rootLayer.SetProperty(DevelActor::Property::INHERIT_LAYOUT_DIRECTION_LEGACY, false);
  rootLayer.SetProperty(Dali::Actor::Property::LAYOUT_DIRECTION, "INVALID_DIRECTION");
  DALI_TEST_EQUALS(table->GetRootEntryCount(), 0u, TEST_LOCATION);
  DALI_TEST_CHECK(!table->IsLayoutDirectionSetByApplication(root));
  DALI_TEST_CHECK(!table->IsFollowingSystemLayoutDirection(root));

  // A direction that the application sets on a root layer is recorded, also when it changes nothing
  rootLayer.SetLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  DALI_TEST_EQUALS(table->GetRootEntryCount(), 1u, TEST_LOCATION);
  DALI_TEST_CHECK(table->IsLayoutDirectionSetByApplication(root));
  DALI_TEST_CHECK(!table->IsFollowingSystemLayoutDirection(root));

  // A call of the platform that is skipped is not recorded
  scene.ApplySystemLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  DALI_TEST_CHECK(table->IsLayoutDirectionSetByApplication(root));
  DALI_TEST_CHECK(!table->IsFollowingSystemLayoutDirection(root));

  // INHERIT clears the record of the application. The platform has not applied a direction to the root layer yet
  rootLayer.SetLayoutDirection(LayoutDirection::INHERIT);
  DALI_TEST_CHECK(!table->IsLayoutDirectionSetByApplication(root));
  DALI_TEST_CHECK(!table->IsFollowingSystemLayoutDirection(root));

  // A call of the platform that is applied is recorded: the root layer follows the system layout direction
  scene.ApplySystemLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  DALI_TEST_CHECK(!table->IsLayoutDirectionSetByApplication(root));
  DALI_TEST_CHECK(table->IsFollowingSystemLayoutDirection(root));

  // The root layer does not follow while the application has set a direction, and follows again after INHERIT
  rootLayer.SetProperty(Dali::Actor::Property::LAYOUT_DIRECTION, "RIGHT_TO_LEFT");
  DALI_TEST_CHECK(table->IsLayoutDirectionSetByApplication(root));
  DALI_TEST_CHECK(!table->IsFollowingSystemLayoutDirection(root));
  rootLayer.SetLayoutDirection(LayoutDirection::INHERIT);
  DALI_TEST_CHECK(!table->IsLayoutDirectionSetByApplication(root));
  DALI_TEST_CHECK(table->IsFollowingSystemLayoutDirection(root));
  DALI_TEST_EQUALS(table->GetRootEntryCount(), 1u, TEST_LOCATION);

  // Each root layer has its own entry
  TestRenderSurface*               surface = new TestRenderSurface(Dali::PositionSize(0, 0, 480, 800));
  Graphics::RenderTargetCreateInfo rtInfo{};
  rtInfo.SetExtent({480u, 800u});
  rtInfo.SetSurface(surface);
  Dali::Integration::Scene secondScene = Dali::Integration::Scene::New(rtInfo, Size(480.0f, 800.0f));
  application.SendNotification();
  application.Render(0);

  Dali::Layer secondRoot  = secondScene.GetRootLayer();
  Dali::Actor secondActor = secondRoot;
  DALI_TEST_CHECK(!table->IsFollowingSystemLayoutDirection(GetImplementation(secondActor)));
  secondScene.ApplySystemLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  DALI_TEST_CHECK(table->IsFollowingSystemLayoutDirection(GetImplementation(secondActor)));
  DALI_TEST_EQUALS(table->GetRootEntryCount(), 2u, TEST_LOCATION);

  // The entry of a root layer outlives its scene, and is removed when the root layer is destroyed
  secondScene.RemoveSceneObject();
  secondScene.Discard();
  secondScene.Reset();
  application.SendNotification();
  application.Render(0);
  DALI_TEST_EQUALS(table->GetRootEntryCount(), 2u, TEST_LOCATION);

  secondActor.Reset();
  secondRoot.Reset();
  DALI_TEST_EQUALS(table->GetRootEntryCount(), 1u, TEST_LOCATION);

  delete surface;
  END_TEST;
}
~~~~
<!-- END utc-internal-append -->

## Appendix C. Generator of the design-document patch

Read-only: it reads `/home/jae/ai/locale-subtree-design.md`, applies 24 replacements in memory (each must match
exactly once) and prints the unified diff of Appendix D to stdout. Run as `python3 -I - < script`. It is kept so
that the patch can be regenerated and compared; the deliverable is Appendix D.

<!-- BEGIN design-doc-generator -->
~~~~python
import difflib, sys

path = '/home/jae/ai/locale-subtree-design.md'
src = open(path, encoding='utf-8').read()
R = []


def r(old, new):
    R.append((old, new))


# 1. 목표와 범위
r("adaptor가 default layout direction을 정할 때와 같은 판단입니다.",
  "adaptor가 root layer에 쓸 방향을 정할 때와 같은 판단입니다.")
r("- root layer의 배치 방향은 앱이 지정하면 그 값이 유지됩니다. 지정하지 않은 root layer(`LayoutDirection::INHERIT`)는 default layout direction(adaptor가 설정하는 애플리케이션 locale의 방향)을 따릅니다. root layer에 language가 있는지와는 관계없습니다.",
  "- root layer의 배치 방향은 앱이 `LEFT_TO_RIGHT`나 `RIGHT_TO_LEFT`로 지정하면 그 값이 유지됩니다. 앱이 지정하지 않았거나 `LayoutDirection::INHERIT`로 되돌린 root layer에는 지금처럼 adaptor가 애플리케이션 locale의 방향을 씁니다. root layer에 language가 있는지와는 관계없습니다.")

# 2. 규칙
r("| 배치 방향 | language와 관계없습니다. 앱이 `SetLayoutDirection()`으로 지정합니다. root layer는 부모가 없으므로 `LayoutDirection::INHERIT`인 동안 default layout direction을 쓰고, 앱이 `LEFT_TO_RIGHT`나 `RIGHT_TO_LEFT`를 지정하면 그 값을 유지합니다(5.4) |",
  "| 배치 방향 | language와 관계없습니다. 앱이 `SetLayoutDirection()`으로 지정합니다. root layer에는 adaptor가 애플리케이션 locale의 방향을 쓰고, 앱이 `LEFT_TO_RIGHT`나 `RIGHT_TO_LEFT`를 지정한 root layer는 그 값을 유지합니다(5.4) |")
r("| default layout direction | `LayoutDirection::INHERIT`인 root layer가 쓰는 방향으로, `Integration::Core::SetDefaultLayoutDirection()`으로 설정합니다. 처음 설정되기 전에는 `LEFT_TO_RIGHT`입니다. adaptor는 시작할 때와 애플리케이션 locale이 바뀔 때 이 값을 애플리케이션 locale의 방향으로 설정합니다(`LocaleContext::GetDirection()`과 같은 판단). language와는 관계없습니다 |",
  "| 시스템 방향 적용 | adaptor가 root layer에 애플리케이션 locale의 방향을 쓰는 일로, `Integration::Scene::ApplySystemLayoutDirection()`으로 합니다(`LocaleContext::GetDirection()`과 같은 판단). 쓰는 때는 지금과 같습니다. 시작할 때(locale이 있으면), 윈도우를 추가할 때, 애플리케이션 locale이 바뀔 때마다입니다. 앱이 `LAYOUT_DIRECTION`을 `LEFT_TO_RIGHT`나 `RIGHT_TO_LEFT`로 지정한 root layer는 건너뛰고, 나머지 root layer에는 `SetProperty(LAYOUT_DIRECTION)`과 똑같이 동작합니다. language와는 관계없습니다 |")

# 3. API (diagram api-classes, code block, notes)
r("    +[신규] SetDefaultLanguage(StringView language) void\n    +[신규] SetDefaultLayoutDirection(LayoutDirection::Type direction) void\n  }\n",
  "    +[신규] SetDefaultLanguage(StringView language) void\n  }\n  class Scene[\"Integration::Scene\"] {\n    <<dali-core · integration-api · 기존 클래스>>\n    +GetRootLayer() Layer\n    +[신규] ApplySystemLayoutDirection(LayoutDirection::Type direction) void\n  }\n")
r("  Core ..> Actor : LanguageChangedSignal on default language change, LayoutDirectionChangedSignal on default layout direction change\n",
  "  Core ..> Actor : LanguageChangedSignal on default language change\n  Scene ..> Actor : LAYOUT_DIRECTION of the root layer unless the application set it\n")
r("  style Core fill:#FFFFFF,stroke:#43A047,stroke-dasharray: 5 5\n",
  "  style Core fill:#FFFFFF,stroke:#43A047,stroke-dasharray: 5 5\n  style Scene fill:#FFFFFF,stroke:#43A047,stroke-dasharray: 5 5\n")
r("// dali-core: Integration::Core (integration-api, new members)\nvoid SetDefaultLanguage(StringView language); // the adaptor sets LocaleContext::GetLocaleName() at start and on change\nvoid SetDefaultLayoutDirection(LayoutDirection::Type direction); // the adaptor sets the direction of the application locale at start and on change\n",
  "// dali-core: Integration::Core (integration-api, new member)\nvoid SetDefaultLanguage(StringView language); // the adaptor sets LocaleContext::GetLocaleName() at start and on change\n\n// dali-core: Integration::Scene (integration-api, new member)\nvoid ApplySystemLayoutDirection(LayoutDirection::Type direction); // the adaptor applies the direction of the application locale to the root layer; a root layer set by the application is kept\n")
r("default layout direction과 입력기가 쓰는 것과 같은 판단이고",
  "adaptor가 root layer에 쓰는 방향, 입력기가 쓰는 것과 같은 판단이고")
r("- 방향 관련 공개 문서(`LayoutDirection::INHERIT`, `Actor::Property::LAYOUT_DIRECTION`, `SetLayoutDirection()`, `GetLayoutDirection()`, `GetEffectiveLayoutDirection()`, `LayoutDirectionChangedSignal()`)에는 root layer가 `INHERIT`인 동안 default layout direction을 쓴다는 것만 더합니다. 누가 어떤 값으로 설정하는지는 adaptor가 정하는 내용이므로 core 문서에는 \"platform이 설정한다\"고만 적습니다.",
  "- 방향 관련 공개 문서 중 `Actor::Property::LAYOUT_DIRECTION`, `SetLayoutDirection()`, `GetLayoutDirection()`에 root layer 내용을 더합니다. 앱이 `LEFT_TO_RIGHT`나 `RIGHT_TO_LEFT`를 지정한 root layer는 platform이 시스템 방향을 적용해도 그대로이고 `INHERIT`를 지정하면 다음 적용부터 다시 따른다는 것, platform이 시스템 방향을 적용한 적이 있는 root layer의 값은 `INHERIT`가 아니라 쓰고 있는 방향이라는 것입니다. 언제 어떤 값을 적용하는지는 adaptor가 정하는 내용이므로 core 문서에는 \"platform이 적용한다\"고만 적습니다.")

# 4. 구조 (diagram internal-structure, table)
r("    +[변경] SetInheritLayoutDirectionEnabled(bool enabled) void\n    +[신규] InheritDefaultLayoutDirection() void\n  }\n",
  "    +[변경] GetLayoutDirection() LayoutDirection::Type\n    +[신규] ApplySystemLayoutDirection(direction) void\n    -[변경] PropertyHandler LAYOUT_DIRECTION setter\n  }\n")
r("    -default language\n    -default layout direction\n    -explicit language count and count of notified values different from the default language\n    +Emit(list) void\n    +SetDefaultLanguage(language) void\n    +SetDefaultLayoutDirection(direction) void\n  }\n",
  "    -default language\n    -per root layer whether the application set the direction and whether the system direction was applied\n    -explicit language count and count of notified values different from the default language\n    +Emit(list) void\n    +SetDefaultLanguage(language) void\n  }\n  class InternalScene[\"Scene · Internal::Scene\"] {\n    <<dali-core · 기존 클래스>>\n    +[신규] ApplySystemLayoutDirection(direction) void\n  }\n")
r("  InternalActor ..> LanguageTable : explicit values, signals, default layout direction\n  ActorParentImpl ..> LanguageTable : last notified values, emit on attach\n  AdaptorImpl ..> LanguageTable : SetDefaultLanguage, SetDefaultLayoutDirection via Integration Core\n",
  "  InternalActor ..> LanguageTable : explicit values, signals, root layer direction entries\n  ActorParentImpl ..> LanguageTable : last notified values, emit on attach\n  AdaptorImpl ..> LanguageTable : SetDefaultLanguage via Integration Core\n  AdaptorImpl ..> InternalScene : ApplySystemLayoutDirection via Integration Scene\n  InternalScene ..> InternalActor : root layer\n")
r("  style LanguageTable fill:#C8E6C9,stroke:#2E7D32,stroke-width:3px\n",
  "  style LanguageTable fill:#C8E6C9,stroke:#2E7D32,stroke-width:3px\n  style InternalScene fill:#FFFFFF,stroke:#43A047,stroke-dasharray: 5 5\n")
r("language 문자열의 뜻은 모릅니다. default layout direction 저장과 `INHERIT`인 root layer에 적용 |",
  "language 문자열의 뜻은 모릅니다. root layer별로 앱이 방향을 지정했는지와 시스템 방향을 적용한 적이 있는지 기록, 앱이 지정하지 않은 root layer에만 시스템 방향 적용 |")
r("을 시작할 때와 바뀔 때 core의 default language로, 그 방향을 core의 default layout direction으로 설정, 접근성 locale 속성 |",
  "을 시작할 때와 바뀔 때 core의 default language로 설정, 그 방향을 지금과 같은 때에 각 윈도우의 root layer에 적용, 접근성 locale 속성 |")

# 5.2 default language 변경 (diagram app-locale-change)
r("  Adaptor->>Table: [신규] Integration::Core::SetDefaultLayoutDirection(locale의 방향)\n  Table->>Table: [변경] core가 INHERIT인 root layer와 그 방향을 물려받는 actor만 갱신(language와 관계없음)\n",
  "  Adaptor->>Table: [변경] 윈도우마다 Integration::Scene::ApplySystemLayoutDirection(locale의 방향)\n  Table->>Table: [신규] 앱이 방향을 지정한 root layer는 건너뜀, 나머지는 기존 SetProperty(LAYOUT_DIRECTION)과 같음(language와 관계없음)\n")

# 5.4 윈도우와 root layer
r("- root layer의 방향: root layer는 부모가 없으므로 `LayoutDirection::INHERIT`인 동안 core의 default layout direction을 씁니다. adaptor는 시작할 때와 애플리케이션 locale이 바뀔 때 `Integration::Core::SetDefaultLayoutDirection()`으로 애플리케이션 locale의 방향을 설정하고(`LocaleContext::GetDirection()`과 같은 판단), root layer에 직접 쓰지 않습니다. root layer의 language와는 관계없습니다.\n"
  "- 새 윈도우의 root layer는 `INHERIT`이고 처음부터 default layout direction을 씁니다. 그래서 윈도우를 추가할 때(`AddWindow`) adaptor가 따로 쓰지 않습니다.\n"
  "- 앱이 root layer에 `LEFT_TO_RIGHT`나 `RIGHT_TO_LEFT`를 지정하면 그 값이 유지되고, 애플리케이션 locale이 바뀌어도 덮어쓰지 않습니다. `LayoutDirection::INHERIT`를 다시 지정하면 그때의 default layout direction을 받고 이후의 변경도 따릅니다. default layout direction과 같은 값을 지정해도 지정한 값이 되어 이후의 변경을 따르지 않습니다.\n"
  "- default layout direction이 바뀔 때 core는 방향을 직접 지정한 root layer와 자손, 그리고 그 아래를 건드리지 않습니다.\n"
  "- 앱이 방향을 지정하지 않은 root layer의 `GetLayoutDirection()`과 `LAYOUT_DIRECTION` property는 `LayoutDirection::INHERIT`를 돌려줍니다. 실제 방향은 `GetEffectiveLayoutDirection()`으로 얻습니다.\n",
  "- root layer의 방향: adaptor는 지금과 같은 때에 각 윈도우의 root layer에 애플리케이션 locale의 방향을 씁니다(`LocaleContext::GetDirection()`과 같은 판단). 시작할 때(locale이 있으면), 윈도우를 추가할 때(`AddWindow`), 애플리케이션 locale이 바뀔 때마다입니다. 쓰는 함수만 `SetProperty(LAYOUT_DIRECTION)`에서 `Integration::Scene::ApplySystemLayoutDirection()`으로 바뀝니다. root layer의 language와는 관계없습니다.\n"
  "- 앱이 root layer의 `LAYOUT_DIRECTION`을 `LEFT_TO_RIGHT`나 `RIGHT_TO_LEFT`로 지정하면(`SetLayoutDirection()`이나 `SetProperty`) 그 값이 유지됩니다. adaptor가 쓸 때 core가 그 root layer를 건너뛰므로 방향이 바뀌지 않고 signal도 오지 않습니다. 지금 방향과 같은 값을 지정해도 지정한 것이 됩니다.\n"
  "- 앱이 `LayoutDirection::INHERIT`를 다시 지정하면 그 자리에서는 방향이 바뀌지 않고, adaptor가 다음에 쓸 때부터 다시 따릅니다.\n"
  "- 앱이 지정하지 않은 root layer에서는 지금과 똑같습니다. `LayoutDirectionChangedSignal`, `PropertySetSignal`, layout 다시 계산의 횟수와 순서와 값이 같습니다.\n"
  "- adaptor가 방향을 쓴 적이 있는 root layer는, 앱이 `INHERIT`로 되돌린 뒤에도 `GetLayoutDirection()`과 `LAYOUT_DIRECTION` property가 `LayoutDirection::INHERIT` 대신 쓰고 있는 방향을 돌려줍니다. adaptor가 아직 쓰지 않은 root layer는 지금과 같고, 다른 윈도우의 root layer에 쓴 것은 영향을 주지 않습니다. adaptor 없이 core만 쓰는 프로그램도 지금과 같습니다.\n"
  "- legacy property(`LAYOUT_DIRECTION_LEGACY`, `INHERIT_LAYOUT_DIRECTION_LEGACY`)는 값과 쓰기 동작이 지금과 같고, 앱이 지정한 것으로 치지 않습니다. 앱이 방향을 지정한 root layer는 getter도 지금과 같습니다.\n")

# 6. core 규칙 (rules 1, 8, 9)
r("default layout direction 값 하나도 같은 표에 둡니다(9번).",
  "root layer별로 앱이 방향을 지정했는지와 시스템 방향을 적용한 적이 있는지도 같은 표에 둡니다(9번).")
r("8. **정리:** actor가 소멸할 때 표 항목을 지우고 개수를 고칩니다.",
  "8. **정리:** actor가 소멸할 때 표 항목을 지우고 개수를 고칩니다. root layer는 방향 항목도 지웁니다.")
rule9 = [line for line in src.split('\n') if line.startswith('9. **방향:**')]
assert len(rule9) == 1, len(rule9)
r(rule9[0],
  "9. **방향:** language는 `LAYOUT_DIRECTION`에 영향을 주지 않습니다. 표는 root layer마다 두 가지를 기록합니다. 앱이 `LAYOUT_DIRECTION`을 `LEFT_TO_RIGHT`나 `RIGHT_TO_LEFT`로 지정했는지(앱이 `INHERIT`를 지정하면 지움)와, 시스템 방향을 적용한 적이 있는지입니다. 앱의 지정은 값이 바뀌지 않아도 기록하고, legacy property로 쓴 것과 변환할 수 없는 값은 기록하지 않습니다. `Integration::Scene::ApplySystemLayoutDirection()`은 앱이 지정한 root layer에는 아무것도 하지 않고, 적용한 것으로 기록하지도 않습니다. 그 밖의 root layer에는 적용한 것으로 기록한 뒤 `SetProperty(LAYOUT_DIRECTION)`과 같은 처리(설정된 값과 비교, 방향 전파, `LayoutDirectionChangedSignal`, layout 다시 계산, `OnPropertySet`, `PropertySetSignal`)를 합니다. 시스템 방향을 적용한 적이 있고 앱이 지정하지 않은 root layer의 `GetLayoutDirection()`은 `INHERIT` 대신 쓰고 있는 방향을 돌려줍니다. 그 밖의 root layer와 root layer가 아닌 actor의 getter는 지금과 같습니다. 설정된 값과 비교할 때는 getter가 아니라 actor의 설정 상태를 쓰므로 비교 결과는 지금과 같습니다. core는 방향 값을 저장하지 않고 Scene 목록도 돌지 않으므로, 쓰는 때와 순서는 adaptor가 정하는 그대로입니다.")

# 8. 비용과 호환성
r("core는 default language 문자열 하나와 default layout direction 값 하나를 더 저장합니다.",
  "core는 default language 문자열 하나와, adaptor가 방향을 쓴 root layer마다 표 항목 하나를 더 저장합니다.")
r("  - 앱이 root layer에 지정한 배치 방향은 애플리케이션 locale이 바뀌어도 유지됩니다. `LayoutDirection::INHERIT`로 되돌리면 바로 default layout direction을 씁니다.",
  "  - 앱이 root layer에 지정한 배치 방향(`LEFT_TO_RIGHT`, `RIGHT_TO_LEFT`)은 애플리케이션 locale이 바뀌어도 유지되고, 그 root layer에는 adaptor가 쓸 때의 `LayoutDirectionChangedSignal`과 `PropertySetSignal`도 오지 않습니다. `LayoutDirection::INHERIT`로 되돌리면 다음 locale 변경부터 다시 따릅니다.")
r("  - 앱이 방향을 지정하지 않은 root layer의 `GetLayoutDirection()`과 `LAYOUT_DIRECTION` property는 `LEFT_TO_RIGHT`나 `RIGHT_TO_LEFT` 대신 `LayoutDirection::INHERIT`를 돌려줍니다. `GetEffectiveLayoutDirection()`의 값은 지금과 같습니다.",
  "  - adaptor가 방향을 쓴 적이 있는 root layer는, 앱이 `INHERIT`로 되돌린 뒤에도 `GetLayoutDirection()`과 `LAYOUT_DIRECTION` property가 `LayoutDirection::INHERIT` 대신 쓰고 있는 방향을 돌려줍니다. `GetEffectiveLayoutDirection()`과 legacy property의 값은 지금과 같습니다.")

out = src
for number, (old, new) in enumerate(R, 1):
    count = out.count(old)
    if count != 1:
        sys.stderr.write("replacement %d matches %d times\n" % (number, count))
        sys.exit(1)
    out = out.replace(old, new)

for term in ('default layout direction', 'SetDefaultLayoutDirection', 'InheritDefaultLayoutDirection'):
    assert term not in out, term
assert len(R) == 24 and out.count('```mermaid') == 5

sys.stdout.writelines(difflib.unified_diff(src.splitlines(keepends=True), out.splitlines(keepends=True), 'a/locale-subtree-design.md', 'b/locale-subtree-design.md'))
~~~~
<!-- END design-doc-generator -->

## Appendix D. Patch for `/home/jae/ai/locale-subtree-design.md` (to be saved as `/home/jae/ai/locale-impl/phase2c-design-doc.diff`, NOT applied)

Generated by the script of Appendix C from the document with sha256
`d8ce62e9e3b26ea6b2704b319c4474840c7bb65d6dc75ba8786977909e85c666`. Korean, conclusions only.

<!-- BEGIN design-doc-diff -->
~~~~diff
--- a/locale-subtree-design.md
+++ b/locale-subtree-design.md
@@ -14,8 +14,8 @@
 - actor에 language를 지정하면 그 subtree가 그 language를 물려받고, 지정이 없으면 default language(adaptor가 설정하는 애플리케이션 locale)를 씁니다. actor마다 지금 쓰는 language(effective language)를 조회할 수 있습니다.
 - language 값은 app-core `LocaleManager::SetLanguage`가 받는 형식과 같습니다. 앱은 effective language를 번역 API에 그대로 넘깁니다.
 - actor의 effective language가 바뀌면 그 actor의 `LanguageChangedSignal`이 알립니다. default language를 따르는 actor에는 default language가 바뀔 때도 알립니다. 앱은 이 signal에서 그 language의 번역 문자열을 받아 직접 설정합니다.
-- 배치 방향은 앱이 정합니다. 앱은 dali-adaptor integration API `LocaleContext::GetDirection()`으로 language의 방향을 조회해 subtree root에 LTR 또는 RTL을 지정합니다. adaptor가 default layout direction을 정할 때와 같은 판단입니다.
-- root layer의 배치 방향은 앱이 지정하면 그 값이 유지됩니다. 지정하지 않은 root layer(`LayoutDirection::INHERIT`)는 default layout direction(adaptor가 설정하는 애플리케이션 locale의 방향)을 따릅니다. root layer에 language가 있는지와는 관계없습니다.
+- 배치 방향은 앱이 정합니다. 앱은 dali-adaptor integration API `LocaleContext::GetDirection()`으로 language의 방향을 조회해 subtree root에 LTR 또는 RTL을 지정합니다. adaptor가 root layer에 쓸 방향을 정할 때와 같은 판단입니다.
+- root layer의 배치 방향은 앱이 `LEFT_TO_RIGHT`나 `RIGHT_TO_LEFT`로 지정하면 그 값이 유지됩니다. 앱이 지정하지 않았거나 `LayoutDirection::INHERIT`로 되돌린 root layer에는 지금처럼 adaptor가 애플리케이션 locale의 방향을 씁니다. root layer에 language가 있는지와는 관계없습니다.
 - 접근성 locale 속성은 마지막 단계에서 effective language를 따릅니다.
 - language를 지정하지 않는 앱은 비용이 지금과 같고, Actor 크기도 늘지 않습니다. 동작은 두 가지가 다릅니다. root layer의 배치 방향(5.4, 8장)과, devel API `TextAbstraction::SetLocale`을 부른 뒤의 접근성 locale 속성 값(7장)입니다.
 
@@ -42,8 +42,8 @@
 | default language | 자신과 조상에 명시 language가 없는 actor가 쓰는 값으로, `Integration::Core::SetDefaultLanguage()`로 설정합니다. core는 저장만 하고 뜻은 해석하지 않으며, 처음 설정되기 전에는 `""`입니다. adaptor는 시작할 때와 애플리케이션 locale이 바뀔 때 이 값을 애플리케이션 locale로 설정합니다. 애플리케이션 locale은 DALi `LocaleState`의 locale 이름으로, dali-adaptor integration API `LocaleContext::GetLocaleName()`의 값입니다. 첫 `.`부터 끝까지 빠지므로 인코딩과 그 뒤의 `@modifier`가 없습니다(예: `"ko_KR.UTF-8"` → `"ko_KR"`). 시스템 언어 변경과 기존 devel API `SetApplicationLocale`이 이 값을 바꿉니다. devel API `TextAbstraction::SetLocale`은 `UpdateLocale`을 거치지 않으므로 core에 전달되지 않습니다 |
 | 비교 | language는 문자열 그대로 비교합니다. 같은 언어라도 인코딩이 붙은 값과 붙지 않은 값은 다른 값입니다. default language와 같은 형식이 되도록 앱은 인코딩 없이 넘깁니다(예: `"ar_EG"`) |
 | 변경 signal | `LanguageChangedSignal(actor, language)`은 effective language를 마지막으로 알린 값과 비교해 다르면 옵니다. 비교하는 때는 `SetLanguage`로 그 actor나 조상의 명시 language를 바꿀 때, 그 actor나 조상이 부모에 붙을 때(`Add`, `InsertAbove`, `InsertBelow`), default language가 바뀔 때입니다. 조상일 때는 그 actor와 그 사이의 actor에 명시 language가 없을 때만 비교합니다. 있으면 그 actor의 effective language가 바뀌지 않기 때문입니다. 떼어 낼 때는 오지 않고, 그 actor를 다음에 비교할 때 옵니다. 자신이나 조상에 명시 language가 있는 actor는 default language가 바뀌어도 effective language가 바뀌지 않으므로 오지 않습니다. 다만 처리기에서 default language를 바꾸면, 진행 중인 호출이 아직 알리지 않은 actor에는 그때 옵니다. default language가 처음 정해질 때(`""` → 값)는 알리지 않습니다 |
-| 배치 방향 | language와 관계없습니다. 앱이 `SetLayoutDirection()`으로 지정합니다. root layer는 부모가 없으므로 `LayoutDirection::INHERIT`인 동안 default layout direction을 쓰고, 앱이 `LEFT_TO_RIGHT`나 `RIGHT_TO_LEFT`를 지정하면 그 값을 유지합니다(5.4) |
-| default layout direction | `LayoutDirection::INHERIT`인 root layer가 쓰는 방향으로, `Integration::Core::SetDefaultLayoutDirection()`으로 설정합니다. 처음 설정되기 전에는 `LEFT_TO_RIGHT`입니다. adaptor는 시작할 때와 애플리케이션 locale이 바뀔 때 이 값을 애플리케이션 locale의 방향으로 설정합니다(`LocaleContext::GetDirection()`과 같은 판단). language와는 관계없습니다 |
+| 배치 방향 | language와 관계없습니다. 앱이 `SetLayoutDirection()`으로 지정합니다. root layer에는 adaptor가 애플리케이션 locale의 방향을 쓰고, 앱이 `LEFT_TO_RIGHT`나 `RIGHT_TO_LEFT`를 지정한 root layer는 그 값을 유지합니다(5.4) |
+| 시스템 방향 적용 | adaptor가 root layer에 애플리케이션 locale의 방향을 쓰는 일로, `Integration::Scene::ApplySystemLayoutDirection()`으로 합니다(`LocaleContext::GetDirection()`과 같은 판단). 쓰는 때는 지금과 같습니다. 시작할 때(locale이 있으면), 윈도우를 추가할 때, 애플리케이션 locale이 바뀔 때마다입니다. 앱이 `LAYOUT_DIRECTION`을 `LEFT_TO_RIGHT`나 `RIGHT_TO_LEFT`로 지정한 root layer는 건너뛰고, 나머지 root layer에는 `SetProperty(LAYOUT_DIRECTION)`과 똑같이 동작합니다. language와는 관계없습니다 |
 
 ## 3. API
 
@@ -66,7 +66,11 @@
     <<dali-core · integration-api · 기존 클래스>>
     +SceneCreated() void
     +[신규] SetDefaultLanguage(StringView language) void
-    +[신규] SetDefaultLayoutDirection(LayoutDirection::Type direction) void
+  }
+  class Scene["Integration::Scene"] {
+    <<dali-core · integration-api · 기존 클래스>>
+    +GetRootLayer() Layer
+    +[신규] ApplySystemLayoutDirection(LayoutDirection::Type direction) void
   }
   class LocaleContext["Integration::LocaleContext"] {
     <<dali-adaptor · integration-api · 기존 namespace>>
@@ -74,10 +78,12 @@
     +GetDirection(locale)$ LayoutDirection::Type
   }
 
-  Core ..> Actor : LanguageChangedSignal on default language change, LayoutDirectionChangedSignal on default layout direction change
+  Core ..> Actor : LanguageChangedSignal on default language change
+  Scene ..> Actor : LAYOUT_DIRECTION of the root layer unless the application set it
 
   style Actor fill:#FFFFFF,stroke:#43A047,stroke-dasharray: 5 5
   style Core fill:#FFFFFF,stroke:#43A047,stroke-dasharray: 5 5
+  style Scene fill:#FFFFFF,stroke:#43A047,stroke-dasharray: 5 5
   style LocaleContext fill:#FFFFFF,stroke:#FB8C00,stroke-dasharray: 5 5
 ```
 
@@ -92,18 +98,20 @@
 String GetEffectiveLanguage() const;                // nearest explicit value, else the default language
 LanguageChangedSignalType& LanguageChangedSignal(); // see the rules in section 2
 
-// dali-core: Integration::Core (integration-api, new members)
+// dali-core: Integration::Core (integration-api, new member)
 void SetDefaultLanguage(StringView language); // the adaptor sets LocaleContext::GetLocaleName() at start and on change
-void SetDefaultLayoutDirection(LayoutDirection::Type direction); // the adaptor sets the direction of the application locale at start and on change
+
+// dali-core: Integration::Scene (integration-api, new member)
+void ApplySystemLayoutDirection(LayoutDirection::Type direction); // the adaptor applies the direction of the application locale to the root layer; a root layer set by the application is kept
 ```
 
 - 앱은 `Actor`의 함수를 씁니다. `Ui::View`는 `CustomActor`를 상속하므로 view에서도 같은 함수를 쓰고, View에 따로 두는 함수는 없습니다.
 - 번역 문자열은 dali-adaptor에 따로 추가되는 public API로 얻고, 이 설계에서는 추가하지 않습니다. 이 API는 resourceId, domain, language를 받아 번역 문자열을 돌려주고, language를 app-core `LocaleManager::GetText(msgid, language, text)`와 같은 이름 규칙으로 해석한다고 가정합니다. default language와 같은 값을 받으면 지금처럼 gettext로 번역한다고 가정합니다. 예제에서는 임시 이름 `GetTranslatedString`으로 씁니다.
-- language의 방향은 dali-adaptor integration API `LocaleContext::GetDirection()`으로 얻습니다. default layout direction과 입력기가 쓰는 것과 같은 판단이고, 인코딩과 `@modifier`는 방향에 영향을 주지 않습니다.
+- language의 방향은 dali-adaptor integration API `LocaleContext::GetDirection()`으로 얻습니다. adaptor가 root layer에 쓰는 방향, 입력기가 쓰는 것과 같은 판단이고, 인코딩과 `@modifier`는 방향에 영향을 주지 않습니다.
 - signal과 `GetEffectiveLanguage()`가 주는 값은 시작한 뒤에는 늘 실제 language이므로 앱은 그 값을 그대로 넘깁니다.
 - `GetLanguage()`는 명시 값을, `GetEffectiveLanguage()`는 실제로 쓰는 값을 돌려줍니다. `GetLayoutDirection()`과 `GetEffectiveLayoutDirection()`의 관계와 같습니다. app-core `LocaleManager::GetLanguage()`는 실제로 쓰는 값을 돌려주고 명시 여부는 `IsExplicit()`으로 따로 알려 주므로, 이름은 같아도 뜻이 다릅니다.
 - 새 property, enum 값, `ViewImpl` 가상 함수는 없습니다.
-- 방향 관련 공개 문서(`LayoutDirection::INHERIT`, `Actor::Property::LAYOUT_DIRECTION`, `SetLayoutDirection()`, `GetLayoutDirection()`, `GetEffectiveLayoutDirection()`, `LayoutDirectionChangedSignal()`)에는 root layer가 `INHERIT`인 동안 default layout direction을 쓴다는 것만 더합니다. 누가 어떤 값으로 설정하는지는 adaptor가 정하는 내용이므로 core 문서에는 "platform이 설정한다"고만 적습니다.
+- 방향 관련 공개 문서 중 `Actor::Property::LAYOUT_DIRECTION`, `SetLayoutDirection()`, `GetLayoutDirection()`에 root layer 내용을 더합니다. 앱이 `LEFT_TO_RIGHT`나 `RIGHT_TO_LEFT`를 지정한 root layer는 platform이 시스템 방향을 적용해도 그대로이고 `INHERIT`를 지정하면 다음 적용부터 다시 따른다는 것, platform이 시스템 방향을 적용한 적이 있는 root layer의 값은 `INHERIT`가 아니라 쓰고 있는 방향이라는 것입니다. 언제 어떤 값을 적용하는지는 adaptor가 정하는 내용이므로 core 문서에는 "platform이 적용한다"고만 적습니다.
 - 이름은 `Language`를 씁니다. 값이 app-core `LocaleManager::SetLanguage`가 받는 언어 값과 같고, 앱이 쓰는 DALi public API도 언어 관련 함수에 `Language`를 씁니다(예: `View::AddAccessibilityNameLanguageSpan`).
 - `Actor::SetLanguage` 문서에는 값을 해석하지 않고 문자열로만 비교한다는 것과 "배치 방향은 바꾸지 않는다"를 적습니다. 값 형식(2장)처럼 값을 쓰는 쪽이나 adaptor가 정하는 내용은 core 문서에 적지 않습니다.
 - `Actor::LanguageChangedSignal` 문서에는 2장의 변경 signal 규칙 중 언제 오는지, 떼어 낼 때는 오지 않는다는 것, default language가 처음 정해질 때는 알리지 않는다는 것만 적습니다. 순회 시점, 알리는 순서, 처리기 안에서 바꿀 때의 동작처럼 구현 순서에 달린 내용과 마지막으로 알린 값의 처음 값, Core가 없을 때의 동작은 적지 않습니다.
@@ -126,8 +134,9 @@
     +[신규] SetLanguage(ConstString language) void
     +[신규] GetEffectiveLanguage() ConstString
     +[신규] LanguageChangedSignal() LanguageChangedSignalType&
-    +[변경] SetInheritLayoutDirectionEnabled(bool enabled) void
-    +[신규] InheritDefaultLayoutDirection() void
+    +[변경] GetLayoutDirection() LayoutDirection::Type
+    +[신규] ApplySystemLayoutDirection(direction) void
+    -[변경] PropertyHandler LAYOUT_DIRECTION setter
   }
   class ActorParentImpl["ActorParentImpl"] {
     <<dali-core · 기존 클래스>>
@@ -140,11 +149,14 @@
     -explicit language per actor
     -signal and last notified language per actor
     -default language
-    -default layout direction
+    -per root layer whether the application set the direction and whether the system direction was applied
     -explicit language count and count of notified values different from the default language
     +Emit(list) void
     +SetDefaultLanguage(language) void
-    +SetDefaultLayoutDirection(direction) void
+  }
+  class InternalScene["Scene · Internal::Scene"] {
+    <<dali-core · 기존 클래스>>
+    +[신규] ApplySystemLayoutDirection(direction) void
   }
   class AdaptorImpl["Internal::Adaptor::Adaptor"] {
     <<dali-adaptor · 기존 클래스>>
@@ -160,22 +172,25 @@
   }
 
   InternalActor *-- ActorParentImpl
-  InternalActor ..> LanguageTable : explicit values, signals, default layout direction
+  InternalActor ..> LanguageTable : explicit values, signals, root layer direction entries
   ActorParentImpl ..> LanguageTable : last notified values, emit on attach
-  AdaptorImpl ..> LanguageTable : SetDefaultLanguage, SetDefaultLayoutDirection via Integration Core
+  AdaptorImpl ..> LanguageTable : SetDefaultLanguage via Integration Core
+  AdaptorImpl ..> InternalScene : ApplySystemLayoutDirection via Integration Scene
+  InternalScene ..> InternalActor : root layer
   A11y ..> InternalActor : effective language
 
   style InternalActor fill:#FFFFFF,stroke:#43A047,stroke-dasharray: 5 5
   style ActorParentImpl fill:#FFFFFF,stroke:#43A047,stroke-dasharray: 5 5
   style LanguageTable fill:#C8E6C9,stroke:#2E7D32,stroke-width:3px
+  style InternalScene fill:#FFFFFF,stroke:#43A047,stroke-dasharray: 5 5
   style AdaptorImpl fill:#FFFFFF,stroke:#FB8C00,stroke-dasharray: 5 5
   style A11y fill:#FFFFFF,stroke:#FB8C00,stroke-dasharray: 5 5
 ```
 
 | 계층 | 맡는 일 |
 |---|---|
-| dali-core | 명시 language와 default language 저장, effective 계산, actor별 변경 signal과 마지막으로 알린 값. language 문자열의 뜻은 모릅니다. default layout direction 저장과 `INHERIT`인 root layer에 적용 |
-| dali-adaptor | 애플리케이션 locale(`LocaleContext::GetLocaleName()` 값)을 시작할 때와 바뀔 때 core의 default language로, 그 방향을 core의 default layout direction으로 설정, 접근성 locale 속성 |
+| dali-core | 명시 language와 default language 저장, effective 계산, actor별 변경 signal과 마지막으로 알린 값. language 문자열의 뜻은 모릅니다. root layer별로 앱이 방향을 지정했는지와 시스템 방향을 적용한 적이 있는지 기록, 앱이 지정하지 않은 root layer에만 시스템 방향 적용 |
+| dali-adaptor | 애플리케이션 locale(`LocaleContext::GetLocaleName()` 값)을 시작할 때와 바뀔 때 core의 default language로 설정, 그 방향을 지금과 같은 때에 각 윈도우의 root layer에 적용, 접근성 locale 속성 |
 | dali-ui | 변경 없음. View는 `Actor`의 함수를 그대로 씁니다 |
 
 - core에 두는 이유: 부모에 붙이는 모든 호출(`Add`, `InsertAbove`, `InsertBelow`. 모두 `ActorParentImpl::AddChild`를 거칩니다)을 그 자리에서 아는 곳은 core뿐이고, 방향 전파처럼 subtree를 도는 처리도 core에 있습니다.
@@ -246,8 +261,8 @@
 
   Src->>Adaptor: UpdateLocale("fr_FR.UTF-8")
   Adaptor->>Adaptor: LocaleState("fr_FR"), shaping 언어, font cache 갱신
-  Adaptor->>Table: [신규] Integration::Core::SetDefaultLayoutDirection(locale의 방향)
-  Table->>Table: [변경] core가 INHERIT인 root layer와 그 방향을 물려받는 actor만 갱신(language와 관계없음)
+  Adaptor->>Table: [변경] 윈도우마다 Integration::Scene::ApplySystemLayoutDirection(locale의 방향)
+  Table->>Table: [신규] 앱이 방향을 지정한 root layer는 건너뜀, 나머지는 기존 SetProperty(LAYOUT_DIRECTION)과 같음(language와 관계없음)
   Adaptor->>Mgr: Adaptor::LocaleChangedSignal("fr_FR.UTF-8")
   Mgr->>Mgr: 모든 binding 다시 번역(gettext, 프로세스 언어)
   Adaptor->>Table: [신규] Integration::Core::SetDefaultLanguage("fr_FR")
@@ -286,23 +301,24 @@
 ### 5.4 윈도우와 root layer
 - 윈도우 전체 language: 앱은 최상위 view에 `SetLanguage`를 쓰고 방향을 지정합니다.
 - Layer처럼 View가 아닌 actor에도 `SetLanguage`를 쓸 수 있고, 규칙은 같습니다.
-- root layer의 방향: root layer는 부모가 없으므로 `LayoutDirection::INHERIT`인 동안 core의 default layout direction을 씁니다. adaptor는 시작할 때와 애플리케이션 locale이 바뀔 때 `Integration::Core::SetDefaultLayoutDirection()`으로 애플리케이션 locale의 방향을 설정하고(`LocaleContext::GetDirection()`과 같은 판단), root layer에 직접 쓰지 않습니다. root layer의 language와는 관계없습니다.
-- 새 윈도우의 root layer는 `INHERIT`이고 처음부터 default layout direction을 씁니다. 그래서 윈도우를 추가할 때(`AddWindow`) adaptor가 따로 쓰지 않습니다.
-- 앱이 root layer에 `LEFT_TO_RIGHT`나 `RIGHT_TO_LEFT`를 지정하면 그 값이 유지되고, 애플리케이션 locale이 바뀌어도 덮어쓰지 않습니다. `LayoutDirection::INHERIT`를 다시 지정하면 그때의 default layout direction을 받고 이후의 변경도 따릅니다. default layout direction과 같은 값을 지정해도 지정한 값이 되어 이후의 변경을 따르지 않습니다.
-- default layout direction이 바뀔 때 core는 방향을 직접 지정한 root layer와 자손, 그리고 그 아래를 건드리지 않습니다.
-- 앱이 방향을 지정하지 않은 root layer의 `GetLayoutDirection()`과 `LAYOUT_DIRECTION` property는 `LayoutDirection::INHERIT`를 돌려줍니다. 실제 방향은 `GetEffectiveLayoutDirection()`으로 얻습니다.
+- root layer의 방향: adaptor는 지금과 같은 때에 각 윈도우의 root layer에 애플리케이션 locale의 방향을 씁니다(`LocaleContext::GetDirection()`과 같은 판단). 시작할 때(locale이 있으면), 윈도우를 추가할 때(`AddWindow`), 애플리케이션 locale이 바뀔 때마다입니다. 쓰는 함수만 `SetProperty(LAYOUT_DIRECTION)`에서 `Integration::Scene::ApplySystemLayoutDirection()`으로 바뀝니다. root layer의 language와는 관계없습니다.
+- 앱이 root layer의 `LAYOUT_DIRECTION`을 `LEFT_TO_RIGHT`나 `RIGHT_TO_LEFT`로 지정하면(`SetLayoutDirection()`이나 `SetProperty`) 그 값이 유지됩니다. adaptor가 쓸 때 core가 그 root layer를 건너뛰므로 방향이 바뀌지 않고 signal도 오지 않습니다. 지금 방향과 같은 값을 지정해도 지정한 것이 됩니다.
+- 앱이 `LayoutDirection::INHERIT`를 다시 지정하면 그 자리에서는 방향이 바뀌지 않고, adaptor가 다음에 쓸 때부터 다시 따릅니다.
+- 앱이 지정하지 않은 root layer에서는 지금과 똑같습니다. `LayoutDirectionChangedSignal`, `PropertySetSignal`, layout 다시 계산의 횟수와 순서와 값이 같습니다.
+- adaptor가 방향을 쓴 적이 있는 root layer는, 앱이 `INHERIT`로 되돌린 뒤에도 `GetLayoutDirection()`과 `LAYOUT_DIRECTION` property가 `LayoutDirection::INHERIT` 대신 쓰고 있는 방향을 돌려줍니다. adaptor가 아직 쓰지 않은 root layer는 지금과 같고, 다른 윈도우의 root layer에 쓴 것은 영향을 주지 않습니다. adaptor 없이 core만 쓰는 프로그램도 지금과 같습니다.
+- legacy property(`LAYOUT_DIRECTION_LEGACY`, `INHERIT_LAYOUT_DIRECTION_LEGACY`)는 값과 쓰기 동작이 지금과 같고, 앱이 지정한 것으로 치지 않습니다. 앱이 방향을 지정한 root layer는 getter도 지금과 같습니다.
 
 ## 6. core 규칙
 
-1. **저장:** actor별로는 명시 language만 저장합니다. actor에는 "명시 language 있음" bit 하나를 기존 bitfield에 두고, 값은 core 안의 표(actor → 값, event thread 전용)에 둡니다. default language 값 하나도 표에 둡니다. adaptor가 `Integration::Core::SetDefaultLanguage()`로 설정하며, core는 해석하지 않습니다. default layout direction 값 하나도 같은 표에 둡니다(9번).
+1. **저장:** actor별로는 명시 language만 저장합니다. actor에는 "명시 language 있음" bit 하나를 기존 bitfield에 두고, 값은 core 안의 표(actor → 값, event thread 전용)에 둡니다. default language 값 하나도 표에 둡니다. adaptor가 `Integration::Core::SetDefaultLanguage()`로 설정하며, core는 해석하지 않습니다. root layer별로 앱이 방향을 지정했는지와 시스템 방향을 적용한 적이 있는지도 같은 표에 둡니다(9번).
 2. **effective 계산:** 부모를 따라 올라가며 bit가 켜진 첫 actor의 값을 씁니다. 없으면 default language입니다. 명시 language가 하나도 없으면 올라가지 않고 바로 default language입니다. adaptor가 처음 값을 설정하기 전에는 `""`입니다.
 3. **signal 저장:** `LanguageChangedSignal()`을 처음 부르면 표에 그 actor의 signal과 마지막으로 알린 값(그때의 effective)을 만들고, 기존 bitfield에 "signal 있음" bit를 켭니다. Actor 크기는 늘지 않습니다.
 4. **순회:** `SetLanguage`가 명시 language를 바꿀 때(effective가 그대로여도)와 부모에 붙일 때 합니다. 붙이는 호출(`Add`, `InsertAbove`, `InsertBelow`)은 모두 `ActorParentImpl::AddChild`를 거치므로 그곳에서 합니다. 시작 actor와 그 자손을 돌되, 명시 language가 있는 자손 아래는 건너뜁니다. 부모에 붙인 actor 자신에 명시 language가 있으면 돌지 않습니다. 명시 language가 있는 actor와 그 아래는 그 language를 지정할 때와 그 아래에 붙일 때 이미 비교했고 부모에 붙여도 effective가 바뀌지 않으므로, 건너뛰어도 놓치는 actor가 없습니다. signal bit가 켜진 actor 중 effective가 마지막으로 알린 값과 다른 것만 모읍니다. signal이 있는 actor가 없거나, 명시 language가 하나도 없고 마지막으로 알린 값이 모두 default language와 같으면 돌지 않습니다. 뒤의 경우에는 모든 actor의 effective가 default language라 바뀔 값이 없습니다. 이를 위해 표는 명시 language의 수와, default language와 다른 마지막으로 알린 값의 수를 셉니다.
 5. **보내기:** 순회하며 actor를 `ActorPtr`로 모으고, 순회가 끝난 뒤 모은 순서대로 보냅니다. 보내기 직전에 effective를 다시 구해 마지막으로 알린 값과 같으면 건너뛰고, 다르면 마지막으로 알린 값을 고친 뒤 그 값으로 보냅니다. 한 알림의 처리기들은 같은 값을 받습니다. 처리기가 `SetLanguage`나 붙이기로 그 actor의 effective를 바꾸면 처리기들이 끝난 뒤 새 값을 다시 알립니다. 처리기가 actor를 소멸시켜도 모은 actor는 살아 있습니다. core의 scene 연결 통지도 같은 방식으로 모은 뒤 보냅니다.
 6. **보내지 않는 경로:** `Remove`, `Unparent`, `RemoveAll`, 부모 소멸, Scene 해제, core 종료입니다. 그 actor를 다음에 비교할 때(2장) 따라잡습니다.
 7. **default language 변경:** adaptor는 시작할 때(`Adaptor::Start`에서 `LocaleState`를 채운 직후)와 `UpdateLocale` 끝에서 `Integration::Core::SetDefaultLanguage(LocaleContext::GetLocaleName())`을 부릅니다. core는 값을 저장하고, 값이 바뀌었으면 표의 signal 항목만 훑어 effective가 마지막으로 알린 값과 다른 actor를 `ActorPtr`로 모은 뒤 5번처럼 보냅니다. 트리는 돌지 않고, 알리는 actor의 순서는 정해져 있지 않습니다. 처리기가 actor를 만들거나 소멸시키면 표가 바뀌므로, 훑는 동안에는 보내지 않습니다. core의 default language가 처음 정해질 때(`""` → 값)는 보내지 않고, 마지막으로 알린 값만 고칩니다. 4번의 "default language와 다른 마지막으로 알린 값의 수"는 default language를 기준으로 세므로, 값이 바뀌면(처음 정해질 때 포함) 훑으면서 새 값을 기준으로 다시 셉니다.
-8. **정리:** actor가 소멸할 때 표 항목을 지우고 개수를 고칩니다. `~Actor`의 `IsCoreRunning()` 검사 안에서 하므로, core가 종료된 뒤 소멸하는 handle은 표를 건드리지 않습니다.
-9. **방향:** language는 `LAYOUT_DIRECTION`에 영향을 주지 않습니다. core는 default layout direction 값 하나를 저장하고, 처음 값은 `LEFT_TO_RIGHT`입니다. `Integration::Core::SetDefaultLayoutDirection()`은 값을 저장하고, 값이 바뀌었으면 모든 Scene의 root layer에 기존 방향 전파(`ActorParentImpl::InheritLayoutDirectionRecursively`)를 적용합니다. 전파는 방향을 직접 지정한 actor(`mInheritLayoutDirection`이 꺼진 actor)에서 멈추므로, 방향을 지정한 root layer와 그 아래는 그대로입니다. 방향이 바뀐 actor에는 기존처럼 `LayoutDirectionChangedSignal`을 보내고 layout을 다시 계산합니다. 새 root layer는 default layout direction으로 시작하고, `INHERIT`로 되돌린 root layer는 그때의 값을 받습니다. root layer가 아닌 부모 없는 actor는 지금처럼 가지고 있던 방향을 유지합니다. `LEFT_TO_RIGHT`와 `RIGHT_TO_LEFT`가 아닌 값은 무시합니다. 앱이 지정했는지는 기존 `mInheritLayoutDirection` bit가 나타내므로 actor에 새 상태를 두지 않습니다. 처리기가 Scene을 만들거나 해제할 수 있으므로 Scene 목록의 사본을 돕니다.
+8. **정리:** actor가 소멸할 때 표 항목을 지우고 개수를 고칩니다. root layer는 방향 항목도 지웁니다. `~Actor`의 `IsCoreRunning()` 검사 안에서 하므로, core가 종료된 뒤 소멸하는 handle은 표를 건드리지 않습니다.
+9. **방향:** language는 `LAYOUT_DIRECTION`에 영향을 주지 않습니다. 표는 root layer마다 두 가지를 기록합니다. 앱이 `LAYOUT_DIRECTION`을 `LEFT_TO_RIGHT`나 `RIGHT_TO_LEFT`로 지정했는지(앱이 `INHERIT`를 지정하면 지움)와, 시스템 방향을 적용한 적이 있는지입니다. 앱의 지정은 값이 바뀌지 않아도 기록하고, legacy property로 쓴 것과 변환할 수 없는 값은 기록하지 않습니다. `Integration::Scene::ApplySystemLayoutDirection()`은 앱이 지정한 root layer에는 아무것도 하지 않고, 적용한 것으로 기록하지도 않습니다. 그 밖의 root layer에는 적용한 것으로 기록한 뒤 `SetProperty(LAYOUT_DIRECTION)`과 같은 처리(설정된 값과 비교, 방향 전파, `LayoutDirectionChangedSignal`, layout 다시 계산, `OnPropertySet`, `PropertySetSignal`)를 합니다. 시스템 방향을 적용한 적이 있고 앱이 지정하지 않은 root layer의 `GetLayoutDirection()`은 `INHERIT` 대신 쓰고 있는 방향을 돌려줍니다. 그 밖의 root layer와 root layer가 아닌 actor의 getter는 지금과 같습니다. 설정된 값과 비교할 때는 getter가 아니라 actor의 설정 상태를 쓰므로 비교 결과는 지금과 같습니다. core는 방향 값을 저장하지 않고 Scene 목록도 돌지 않으므로, 쓰는 때와 순서는 adaptor가 정하는 그대로입니다.
 
 ## 7. 접근성 연동
 
@@ -314,11 +330,11 @@
 
 ## 8. 비용과 호환성
 
-- **기능을 쓰지 않는 앱:** Actor 크기 변화가 없습니다. 부모에 붙일 때는 표의 개수만 확인하고 순회하지 않습니다(6장 4번). default language가 바뀔 때도 signal 항목이 없으면 할 일이 없습니다. 접근성 locale 속성은 조상을 돌지 않고 default language를 바로 씁니다(6장 2번). core는 default language 문자열 하나와 default layout direction 값 하나를 더 저장합니다.
+- **기능을 쓰지 않는 앱:** Actor 크기 변화가 없습니다. 부모에 붙일 때는 표의 개수만 확인하고 순회하지 않습니다(6장 4번). default language가 바뀔 때도 signal 항목이 없으면 할 일이 없습니다. 접근성 locale 속성은 조상을 돌지 않고 default language를 바로 씁니다(6장 2번). core는 default language 문자열 하나와, adaptor가 방향을 쓴 root layer마다 표 항목 하나를 더 저장합니다.
 - **기능을 쓰는 앱:** 명시 language가 있는 actor와 signal이 있는 actor마다 표 항목 하나를 씁니다. 순회는 `SetLanguage`와 부모에 붙일 때만 하고, 그 language를 물려받는 subtree 크기에 비례합니다. effective 조회는 트리 깊이에 비례하고 필요할 때만 합니다. 접근성 locale 속성은 속성을 읽을 때마다 effective를 구합니다. default language가 바뀌면 signal 항목 수에 비례해 훑습니다.
 - **동작이 바뀌는 것**
-  - 앱이 root layer에 지정한 배치 방향은 애플리케이션 locale이 바뀌어도 유지됩니다. `LayoutDirection::INHERIT`로 되돌리면 바로 default layout direction을 씁니다.
-  - 앱이 방향을 지정하지 않은 root layer의 `GetLayoutDirection()`과 `LAYOUT_DIRECTION` property는 `LEFT_TO_RIGHT`나 `RIGHT_TO_LEFT` 대신 `LayoutDirection::INHERIT`를 돌려줍니다. `GetEffectiveLayoutDirection()`의 값은 지금과 같습니다.
+  - 앱이 root layer에 지정한 배치 방향(`LEFT_TO_RIGHT`, `RIGHT_TO_LEFT`)은 애플리케이션 locale이 바뀌어도 유지되고, 그 root layer에는 adaptor가 쓸 때의 `LayoutDirectionChangedSignal`과 `PropertySetSignal`도 오지 않습니다. `LayoutDirection::INHERIT`로 되돌리면 다음 locale 변경부터 다시 따릅니다.
+  - adaptor가 방향을 쓴 적이 있는 root layer는, 앱이 `INHERIT`로 되돌린 뒤에도 `GetLayoutDirection()`과 `LAYOUT_DIRECTION` property가 `LayoutDirection::INHERIT` 대신 쓰고 있는 방향을 돌려줍니다. `GetEffectiveLayoutDirection()`과 legacy property의 값은 지금과 같습니다.
   - `Text::LayoutDirectionMode::LOCALE`인 텍스트는 윈도우 root layer의 `GetEffectiveLayoutDirection()`을 읽으므로, 앱이 root layer에 방향을 지정하면 그 값이 유지되는 동안 그 방향을 따릅니다. 텍스트는 바꾸지 않습니다.
   - 접근성 연동 뒤에는 자신이나 조상에 명시 language가 있는 actor의 접근성 locale 속성이 그 language를 따릅니다.
   - devel API `TextAbstraction::SetLocale`을 부른 뒤에는 자신과 조상에 명시 language가 없는 actor의 접근성 locale 속성이 다음 `UpdateLocale`까지 core가 마지막으로 받은 default language를 씁니다(7장).
~~~~
<!-- END design-doc-diff -->

## 13. Read-only checks made on this file

Made after this revision was written; none of them wrote a file or touched a repository (`git status --short` is
still empty in dali-core, dali-adaptor and dali-ui, and the design document still has the sha256 given in 7.2).

- Edits. A script parsed the 26 edits of section 5 (c1-c23, t1, a1, a2) from this file: every `Before` block occurs
  exactly once in its baseline file, and no `After` block is present yet.
- Formatting. With the edits applied to the file contents in memory, `clang-format --style=file` changes nothing in
  any of the 12 edited source files (the baseline files are format-clean as well). Appendix A and Appendix B are
  clang-format output; the internal UTC with Appendix B appended is format-clean.
- Expected sizes (computed from the same in-memory result): dali-core 13 tracked files, 336 insertions, 6 deletions,
  plus the new UTC file of 901 lines (19 cases); dali-adaptor 1 file, 3 insertions, 3 deletions.
- Design-document patch. Appendix D is the output of the script of Appendix C, extracted from this file and run with
  `python3 -I -` (194 lines, 47 added and 31 removed document lines). `patch -p1 --dry-run` in `/home/jae/ai` reports
  `checking file locale-subtree-design.md` and no reject. Nothing was applied.
- Texts. PR texts: `### Summary` 5 and 4 lines, `### Changes` 7 and 3 lines, both end with the attribution line.
  Commit drafts: 7 lines (core, the hook adds the eighth) and 8 lines (adaptor), longest lines 78 and 75 columns.
- No name of the first version is left in this file (`IsSystemDirectionApplied`, `mSystemDirectionApplied`,
  `mRootLayersSetByApplication`, `GetLayoutDirectionSetByApplicationCount`, `GetterPerCoreP`, `<unordered_set>`).
- NOT done here: no compilation (`-fsyntax-only` included), no build, no UTC run, no Mermaid rendering.

Blocks as the `extract` function of section 11 returns them:

| Block | Lines | sha256 |
|---|---|---|
| `utc-new-file` | 901 | `a2567996adefcbc73d3673aa942c8e1d2d222b83965038faef164d6e8ba36184` |
| `utc-internal-append` | 85 | `c9ddad724d863f183fcb2b103c128722123c61371be93c59f7782e8a799b4baa` |
| `design-doc-generator` | 99 | `bde91ed6589eeaa7cb372c12c32ecf4a295bf6dcedd7dc411374a264f5c61a94` |
| `design-doc-diff` | 194 | `633b0aa3d75681fa031813f4ba9f31e7f3dca6a25c5cb8bf3d6ac6c044d77159` |
| `pr-core` | 28 | `b825baae7dac3a83be3ead0136c136aa9b17dc75c6296408b1c8dc2a13686a63` |
| `pr-adaptor` | 12 | `d6e7afc64825ab62601d274c8e832dcb8be86e49906e92c89191bace8e805c72` |
| `commit-core` | 7 | `248f6f2024c48373f4811423d8b6bf1fdecb5ef05a2588fa0db0cbd9bb57b837` |
| `commit-adaptor` | 8 | `81814b45bfa13a9156d150e1413b019d92584e5bf8a90f0fcbb17258a6398867` |
