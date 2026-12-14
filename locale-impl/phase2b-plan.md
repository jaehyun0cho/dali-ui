# Phase 2b plan: root layers report LTR/RTL and are notified as before (Architect)

Stage: ARCHITECT, read-only. No source was edited, no branch was created or switched, nothing was committed, built
or run, and nothing was dry-run on a scratch copy. The only file written and kept is this plan (one temporary
`git show` extract of the baseline `adaptor-impl.cpp` in the session scratchpad was deleted again).
The code, test and script blocks below were NOT compiled, formatted or executed as an implementation. Read-only
checks were made on this file after it was written (section 14); the Implementer applies and checks the rest
(section 11).

Citations are `path:line`. `[C]` = `/home/jae/dali/dali-core` working tree at `7b5d8c184` (branch
`AddDefaultLayoutDirection`), `[A]` = `/home/jae/dali/dali-adaptor` working tree at `56364e3be` (branch
`UseDefaultLayoutDirection`), `[D]` = `/home/jae/ai/locale-subtree-design.md`. A citation that starts with `base:`
was read with `git show` from the pre-patch baseline: dali-core `e920b0755` (`origin/devel/master`), dali-adaptor
`1275457bf` (`AddActorLanguage`).

Terms used below. "follows" = the root layer has `mInheritLayoutDirection == true` (it takes the default layout
direction of Core). "app-set" = the bit is false (LTR or RTL was set on the root layer). "before" = the baseline.
"phase 2" = core `7b5d8c184` + adaptor `56364e3be`. "2b" = this plan.

## 0. Result in brief

Requirement (user): a root layer that the application never set to LTR/RTL, or set to `INHERIT`, follows the system
direction on every system locale change; an app-set LTR/RTL is never overwritten; `GetLayoutDirection()` and the
`LAYOUT_DIRECTION` getter of a root layer always return LTR or RTL, never `INHERIT`. Apart from that, the only
observable difference from the baseline may be the legacy flag `DevelActor::Property::INHERIT_LAYOUT_DIRECTION_LEGACY`.

The design derived by the main session is sound. I found no defect in it; section 4 lists four refinements and four
consequences that the user should know. The plan, relative to phase 2 (`7b5d8c184`):

1. Getter: `Internal::Actor::GetLayoutDirection()` returns `mLayoutDirection` for a root layer.
2. Setter: the `LAYOUT_DIRECTION` setter compares with the internal set state, not with the getter.
3. `Core::SetDefaultLayoutDirection()` acts on every call (the early return on an unchanged value is removed, the
   validation stays). For every scene it calls the new `Actor::ApplyDefaultLayoutDirection(direction)`, which
   replaces `Actor::InheritDefaultLayoutDirection()`: a root layer that follows is walked only if its direction
   differs, and is then notified as `Object::SetProperty()` notifies (`OnPropertySet()` + `PropertySetSignal`),
   without `SetProperty()`. An app-set root layer gets nothing.
4. `Actor::SetInheritLayoutDirectionEnabled()` returns to the baseline code: a root layer set to `INHERIT` keeps its
   direction and takes the default at the next call. This REVERSES phase 2 design step 5 (immediate pull). The
   early return of phase 2 (decision D5 of `phase2-plan.md`) is reversed as well; both are required by parity.
5. Public docs: two of the six phase-2 sentences are no longer needed and return to the baseline text
   (`GetEffectiveLayoutDirection()`, `LayoutDirectionChangedSignal()`); four are reworded.
6. UTCs: `utc-Dali-DefaultLayoutDirection.cpp` is rewritten (12 -> 16 cases). The internal UTC and every other
   existing UTC need no change.
7. dali-adaptor: no code change. Only the commit message of `56364e3be` is replaced on the new branch.

Parity result (section 3): after 2b the differences from the baseline are (R) the requirement itself, including
that an app-set root layer is no longer notified by the system; (G) the requested getter; (L) the legacy inherit
flag. Not observable: the `PropertySetSignal` of the old `AddWindow` write on a brand-new root layer. Safer than
before: scenes added or discarded by a callback during the update.

Size: dali-core 9 files (8 product files with 15 exact edits, 1 UTC file replaced). dali-adaptor 0 files.

## 1. Scope

### 1.1 Repositories, bases and branches

| Repository | Now (read in this session) | Implementer creates | Notes |
|---|---|---|---|
| dali-core `[C]` | branch `AddDefaultLayoutDirection` = `7b5d8c184`, working tree clean | `AddDefaultLayoutDirection2` from `AddDefaultLayoutDirection` | `AddDefaultLayoutDirection` stays at `7b5d8c184`. `build/scripts/dali_env` is tracked and must never be staged. |
| dali-adaptor `[A]` | branch `UseDefaultLayoutDirection` = `56364e3be`, working tree clean | `UseDefaultLayoutDirection2` from `UseDefaultLayoutDirection` | No file change. `UseDefaultLayoutDirection`, `AddActorLanguage` (`1275457bf`) and `AddTranslationApi` (`854cc4504`) stay untouched. |
| dali-ui | `upstream_devel` = `49d7b0a4` | nothing | no change |

### 1.2 dali-core files

| File | Element | Change |
|---|---|---|
| `dali/internal/event/actors/actor-impl.h` | `SetLayoutDirection` doc, `GetLayoutDirection()`, `SetInheritLayoutDirectionEnabled` / `IsInheritLayoutDirectionEnabled` docs, `InheritDefaultLayoutDirection()`, `mInheritLayoutDirection` comment | getter returns the direction for a root layer; `ApplyDefaultLayoutDirection(LayoutDirection::Type)` replaces `InheritDefaultLayoutDirection()`; docs (edits e1, e2, e3) |
| `dali/internal/event/actors/actor-impl.cpp` | `Actor::SetInheritLayoutDirectionEnabled`, `Actor::InheritDefaultLayoutDirection` | baseline body restored; new `Actor::ApplyDefaultLayoutDirection` (e4, e5) |
| `dali/internal/event/actors/actor-property-handler.cpp` | `LAYOUT_DIRECTION` case of `SetDefaultProperty` | compare with the internal set state (e6) |
| `dali/internal/common/core-impl.cpp` | `Core::SetDefaultLayoutDirection` | no early return; calls `ApplyDefaultLayoutDirection` (e7) |
| `dali/integration-api/core.h` | `SetDefaultLayoutDirection` doc | doc only (e8) |
| `dali/internal/event/actors/actor-language-table.h` | class doc | doc only (e9) |
| `dali/public-api/actors/actor.h` | `LAYOUT_DIRECTION`, `SetLayoutDirection`, `GetLayoutDirection`, `GetEffectiveLayoutDirection`, `LayoutDirectionChangedSignal` docs | doc only (e10 to e14) |
| `dali/public-api/actors/actor-enumerations.h` | `LayoutDirection::INHERIT` | doc only (e15) |
| `automated-tests/src/dali/utc-Dali-DefaultLayoutDirection.cpp` | whole file | replaced (section 7) |

Not changed in dali-core: `dali/integration-api/core.cpp`, `dali/internal/common/core-impl.h`,
`dali/internal/event/actors/layer-impl.cpp` (`Layer::NewRoot` keeps the default assignment),
`dali/internal/event/actors/actor-parent-impl.cpp` (the walk), `dali/public-api/actors/actor.cpp`,
`dali/internal/event/common/object-impl.cpp/.h`, `automated-tests/src/dali/CMakeLists.txt`,
`automated-tests/src/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp`.
No friend class, no virtual function, no data member, no new file.

### 1.3 dali-adaptor

No code or doc change. The header docs of `56364e3be` stay correct for 2b
(`[A] dali/internal/adaptor/common/adaptor-impl.h:324`, `:457-458`), and so does the code comment
(`adaptor-impl.cpp:1634`: the "root layers that inherit their layout direction" are exactly the root layers with
the inherit bit, which 2b keeps as the "follows" state). Only the commit message changes (section 8.5).

### 1.4 Documents written by the Implementer (nothing is applied to the design document)

- `/home/jae/ai/locale-impl/phase2b-design-doc.diff` (patch for `[D]`, generated, NOT applied), section 8.3
- `/home/jae/ai/pr-default-layout-direction-core-v2.md`, `/home/jae/ai/pr-default-layout-direction-adaptor-v2.md`, section 8.4
- `/home/jae/ai/locale-impl/phase2b-commit-msgs.md`, section 8.5
- `/home/jae/ai/locale-impl/phase2b-impl.md` (report)

## 2. Facts read in this session

Core, tree at `7b5d8c184` unless `base:` is written.

- F1 State of an actor. `mIsRoot` is a const bit set for `ROOT_LAYER` only (`[C] dali/internal/event/actors/actor-impl.h:2663`,
  `actor-impl.cpp:1607`); `mInheritLayoutDirection` (`actor-impl.h:2678`) starts true (`actor-impl.cpp:1621`);
  `mLayoutDirection` (`actor-impl.h:2694`) starts `LEFT_TO_RIGHT` (`actor-impl.cpp:1635`). All are protected;
  `Actor::PropertyHandler` is a nested struct (`actor-impl.h:2707`) and already reads and writes both fields
  (`actor-property-handler.cpp:576-577`).
- F2 Getters. `Internal::Actor::GetLayoutDirection()` returns `mInheritLayoutDirection ? INHERIT : mLayoutDirection`
  (`actor-impl.h:2278-2281`). Its only callers in `dali/` are the property setter (`actor-property-handler.cpp:565`),
  the property getter (`:1507-1511`) and the public getter (`dali/public-api/actors/actor.cpp:705-708`)
  (`grep -rn "GetLayoutDirection" dali/`). The current-value path ends in the same property getter:
  `Actor::GetDefaultPropertyCurrentValue` (`actor-impl.cpp:1960-1971`) falls back to the cached value because
  `GetCurrentPropertyValue` has no `LAYOUT_DIRECTION` case (`actor-property-handler.cpp:1645-1650`, default branch).
  `GetEffectiveLayoutDirection()` returns `mLayoutDirection` (`actor-impl.h:2286-2289`). Legacy getters:
  `LAYOUT_DIRECTION_LEGACY` = `mLayoutDirection`, `INHERIT_LAYOUT_DIRECTION_LEGACY` = the bit (`actor-property-handler.cpp:1514-1524`).
- F3 Setters. `LAYOUT_DIRECTION` (`actor-property-handler.cpp:563-571`): starts from `actor.GetLayoutDirection()` and
  calls `Actor::SetLayoutDirection` only if `Scripting::GetEnumerationProperty` reports a different value
  (`dali/devel-api/scripting/scripting.h:106-142`, the test at `:133-138`). `Actor::SetLayoutDirection`
  (`actor-impl.cpp:2050-2061`): `INHERIT` -> `SetInheritLayoutDirectionEnabled(true)`; otherwise the bit is cleared and
  the walk runs with `set = true`. `LAYOUT_DIRECTION_LEGACY` always clears the bit (`actor-property-handler.cpp:574-584`);
  `INHERIT_LAYOUT_DIRECTION_LEGACY` calls `SetInheritLayoutDirectionEnabled` (`:586-590`, helper `:158-166`).
  The public `Dali::Actor::SetLayoutDirection()` goes through `SetProperty(LAYOUT_DIRECTION)`
  (`dali/public-api/actors/actor.cpp:700-703`, convention comment `:154-168`); phase 2 did not touch it and 2b does not.
- F4 `SetInheritLayoutDirectionEnabled`. Phase 2: `actor-impl.cpp:2063-2082`, with the root branch `:2075-2079` that
  calls `InheritDefaultLayoutDirection()` (`:2089-2098`, reads the table, null check). Baseline:
  `base:dali/internal/event/actors/actor-impl.cpp:2063-2074`, `if(inherit && mParent)` only.
- F5 The walk, `ActorParentImpl::InheritLayoutDirectionRecursively(direction, set = false)`
  (`actor-parent-impl.cpp:708-727`, public: `actor-parent-impl.h:284`): if the owner inherits or `set`, it stores a
  different direction, emits `LayoutDirectionChangedSignal` and calls `RelayoutRequest()`, and then ALWAYS recurses
  into the children without `set` (`:719-725`), also when the owner's direction did not change. A child takes the
  parent's effective direction when it is added (`:136`).
- F6 `Object::SetProperty` (`dali/internal/event/common/object-impl.cpp:399-515`): creates a handle (`:402`), calls
  `SetDefaultProperty` for a default property (`:406-409`), and its tail (`:505-514`) calls `OnPropertySet(index, value)`
  and, if the signal is not empty, `mPropertySetSignal.Emit(handle, index, value)`, whether or not the value changed.
  `OnPropertySet` is a protected virtual with an empty body (`object-impl.h:493-495`); the only overrides are
  `CameraActor` (`camera-actor-impl.h:284`) and `CustomActor` (`custom-actor-internal.h:196`), so it does nothing for a
  root layer (`class Layer : public Actor`, `layer-impl.h:39`). `PropertySetSignal()` is public (`object-impl.h:446`,
  `object-impl.cpp:1129-1132`); its type is `Signal<void(Handle, Property::Index, const Property::Value&)>`
  (`dali/public-api/object/handle.h:79`); `Handle(Dali::Internal::Object*)` is public (`handle.h:88`).
  A `Property::Value` built from an enumeration is an INTEGER (`dali/public-api/object/property-value.h:211-213`) held
  in in-place storage (`property-value.cpp:978-981`).
- F7 `Core::SetDefaultLayoutDirection` in phase 2 (`dali/internal/common/core-impl.cpp:378-401`): validation `:380-384`,
  early return `:385-388`, store `:390`, copy of `mScenes` `:394`, loop `:396-400`. `mScenes` is
  `std::vector<ScenePtr>` (`core-impl.h:306`, `:439`); `AddScene` / `RemoveScene` `core-impl.cpp:1091-1103`.
- F8 Root layers and scenes. `Layer::NewRoot` (`layer-impl.cpp:107-131`) assigns the default at `:122-123` and does not
  call `Initialize()`, so a root layer is never announced by `ObjectRegistry::ObjectCreatedSignal`
  (`Actor::Initialize` registers: `actor-impl.cpp:1645-1650`; `object-registry-impl.cpp:60-67`). Its only caller is
  `Scene::Initialize` (`dali/internal/event/common/scene-impl.cpp:115-170`): `AddScene` `:123`, `NewRoot` `:131`,
  `SetResizePolicy(FIXED)` on the root `:138`, default camera created `:143` and added `:145`.
  `Scene::Discard` only removes the scene from Core (`:346-357`); the root layer is released in `~Scene` (`:93-99`).
- F9 Nested emission. `BaseSignal::EmitInternal` drops an `Emit()` made while the same signal is emitting, with an
  error log (`dali/public-api/signals/base-signal.cpp:72-117`, `:406-413`). A functor is called as
  `(*object)(param1, param2, param3)` (`dali/public-api/signals/callback.h:586-591`).
- F10 Relayout. `ActorSizer::SetResizePolicy` ends with `RelayoutRequest()` (`actor-sizer.cpp:249-254`), so every new
  root layer already has a request from `scene-impl.cpp:138`. `RelayoutController::RequestRelayout` returns when the
  controller is not enabled (`relayout-controller-impl.cpp:157-160`; enabled by `Core::SceneCreated`,
  `core-impl.cpp:350-359`) and `AddRequest` ignores an actor that is already recorded (`:395-404`).

Adaptor.

- F11 Baseline writes. `base:dali/internal/adaptor/common/adaptor-impl.cpp:1636-1644`: `SetRootLayoutDirection` stores
  `mRootLayoutDirection` and calls `root.SetProperty(Actor::Property::LAYOUT_DIRECTION, mRootLayoutDirection)` for
  every entry of `mWindows`. Callers: `SetupSystemInformation` only when the locale is not empty and the system
  settings exist (`base:...:421-439`, called first in `Start`, `:350`), and `UpdateLocale` (`:1587`).
  `AddWindow` writes the new root layer after `SetAdaptor` and before the window is stored (`base:...:700-720`,
  write at `:705-706`, `WindowCreatedSignal` at `:718`).
- F12 Phase 2 adaptor (`[A] dali/internal/adaptor/common/adaptor-impl.cpp:1632-1636`): one call to
  `mCore->SetDefaultLayoutDirection()`; callers `:437`, `:1584`; `AddWindow` no longer writes (`:700-718`).
- F13 Windows and scenes. `Integration::Scene::New` is called in one place, `SceneHolder::SetAdaptor`
  (`[A] dali/integration-api/adaptor-framework/scene-holder-impl.cpp:259-347`, scene at `:324`, early return when already
  started `:262-265`, `OnAdaptorSet` `:343`). `SetAdaptor` is called from `adaptor-impl.cpp:154`, `:173`, `:228`, `:703`
  only. `AddWindow` is called from `dali/public-api/adaptor-framework/window.cpp:68`,
  `dali/devel-api/adaptor-framework/window-devel.cpp:61`, `dali/devel-api/adaptor-framework/offscreen-window.cpp:53`
  and the public forward `dali/internal/adaptor/common/adaptor.cpp:105-109`; in all three creators the caller gets the
  window handle after `AddWindow` returns (`window.cpp:61-70`). No other repository on this machine calls
  `Scene::New` or `AddWindow` (`grep` over dali-toolkit, dali-ui, dali-extension, dali-csharp-binder, dali-demo).
- F14 What runs between the scene creation and the old `AddWindow` write: `Window::OnAdaptorSet`
  (`[A] dali/internal/window-system/common/window-impl.cpp:283-345`), which may register the root layer with the
  accessibility bridge (`:1324-1334`); the accessible created for a root layer is an `AdaptorAccessible`
  (`dali/devel-api/adaptor-framework/accessibility-devel.cpp:612-660`; the dali-ui getter returns nothing for an actor
  that is not a View, `dali-ui-foundation/integration-api/view-integ.cpp:65-81`). No code in dali-adaptor, dali-core,
  dali-ui or dali-toolkit connects to the `PropertySetSignal` of a root layer (`grep -rn "PropertySetSignal"`: the
  users connect to their own view or control).
- F15 Timing. `Adaptor::Start()` runs in `ApplicationController::PreInitialize`
  (`[A] dali/internal/adaptor/common/application-controller-impl.cpp:145-178`, call at `:171`), which
  `Application::OnInit` calls before it emits the init signal (`application-impl.cpp:168`, `:184`).

Tests.

- F16 No existing dali-core UTC reads or writes the layout direction of a root layer, except the phase-2 file:
  `grep -rn "LAYOUT_DIRECTION\|LayoutDirection" automated-tests/src` lists `utc-Dali-Actor.cpp` (plain actors:
  `:11489-11578`, `:11580-11628`, `:11650-11678`, `:17893-17911`, `:18031-18046`), `utc-Dali-ActorLanguage.cpp:335-362`,
  `:1277-1304` (parent and child), `utc-Dali-CameraActor.cpp:1442-1444`, `utc-Dali-Animation.cpp:14569`, the internal
  table test and `utc-Dali-DefaultLayoutDirection.cpp`; `grep -rn "GetRootLayer()\.GetProperty\|root\.GetProperty"`
  finds only `HIERARCHY_DEPTH` and `Layer::Property::DEPTH` reads.
- F17 dali-ui: the only code that tests the SET direction against `INHERIT` looks at View children
  (`dali-ui-foundation/internal/views/view/view-data-impl.cpp:6478`). A `grep` over `dali-ui-foundation`,
  `dali-ui-components`, `dali-toolkit/dali-toolkit`, `dali-demo` and `dali-extension` for lines that contain
  `SetLayoutDirection(` or `LAYOUT_DIRECTION` together with root, window, stage or scene finds one line, a View
  (`dali-ui-components/internal/markdown/markdown-component.cpp:747`); the one dali-ui UTC helper that writes a root
  layer writes an explicit direction
  (`automated-tests/src/dali-ui-foundation-internal/utc-Dali-TextLayoutDirection-internal.cpp:147-154`). The grep is
  a line filter, not a proof that no code writes a root layer through a variable with another name.

## 3. Parity matrix

Legend. GL = `GetLayoutDirection()` and the `LAYOUT_DIRECTION` getter. GE = `GetEffectiveLayoutDirection()` and the
`LAYOUT_DIRECTION_LEGACY` getter. LI = `INHERIT_LAYOUT_DIRECTION_LEGACY` getter. LDCS = `LayoutDirectionChangedSignal`
on each actor whose direction changes, each followed by `RelayoutRequest()`. PSS(v) = `OnPropertySet` and
`PropertySetSignal` on the root layer with `LAYOUT_DIRECTION` and value v (`OnPropertySet` does nothing for a root
layer, F6). D = the system direction. Last column: `=` same as before; (R) requirement; (G) requested getter;
(L) legacy flag.

| # | Situation | Before | Phase 2 | Phase 2b | 2b vs before |
|---|---|---|---|---|---|
| A1 | Root layer nobody has written: Core without an adaptor, default window before `Start`, `Start` with an empty locale | GL `INHERIT`, GE LTR, LI true | same as before | GL LTR, GE LTR, LI true | GL (G) |
| A2 | Root layer after the system direction D was applied, never set by the application | GL D, GE D, LI false | GL `INHERIT`, GE D, LI true | GL D, GE D, LI true | LI (L) |
| A3 | Root layer set by the application to Y | GL Y, GE Y, LI false (until the next system update) | GL Y, GE Y, LI false | same as phase 2 | = (kept: R) |
| A4 | Root layer set to Y and then to `INHERIT`, before the next system update | GL `INHERIT`, GE Y, LI true | GL `INHERIT`, GE D (pulled at once), LI true | GL Y, GE Y, LI true | GL (G) |
| B1 | `Start`, locale not empty, direction X, root layer follows | bit cleared; LDCS if X differs; PSS(X) always | LDCS if X differs; no PSS; nothing when X is LTR | LDCS if X differs; PSS(X) always | = |
| B2 | `Start`, root layer set to Y before `Start` (direct `Adaptor` users) | overwritten with LDCS if Y differs from X; PSS(X) always | kept; no LDCS, no PSS | same as phase 2 | (R) |
| B3 | `Start` with an empty locale or without system settings | nothing | nothing | nothing | = |
| B4 | `AddWindow`, new root layer | write of D: bit cleared, PSS(D), LDCS on the root and the default camera if D is RTL | root created with D; the camera gets LDCS when it is added; no PSS | same as phase 2 | not observable (section 4, F-b); state as A2 |
| B5 | `UpdateLocale`, direction changes D -> D', root layer follows | LDCS on the root and its inheriting descendants, then PSS(D') | LDCS; no PSS | LDCS, then PSS(D') | = |
| B6 | `UpdateLocale`, direction unchanged, root layer follows | PSS(D) only | nothing | PSS(D) only | = |
| B7 | `UpdateLocale`, root layer set to Y | overwritten with LDCS if Y differs from D'; PSS(D') always | kept; no LDCS, no PSS | same as phase 2 | (R) |
| B8 | `UpdateLocale` (changed or not), root layer that the application set back to `INHERIT`, direction Y | direction D' with LDCS if Y differs; PSS(D'); bit cleared | already pulled; LDCS only if D changed; no PSS | direction D' with LDCS if Y differs; PSS(D') | = (LI stays true: L) |
| C1 | Application sets V different from the current direction | direction V, LDCS, PSS(V); overwritten at the next system update | direction V, LDCS, PSS(V); kept | same as phase 2 | kept (R) |
| C2 | Application sets V equal to the current direction on a root layer that follows | PSS(V); the root layer is still overwritten later | bit cleared, no LDCS, PSS(V); kept | same as phase 2 | kept (R) |
| C3 | Application sets the same value again on an app-set root layer | PSS(V) only | PSS(V) only | PSS(V) only | = |
| C4 | Application sets `INHERIT` on a root layer it set to Y | direction stays Y, no LDCS, PSS(`INHERIT`) | direction D at once with LDCS if Y differs, PSS(`INHERIT`) | direction stays Y, no LDCS, PSS(`INHERIT`) | = (GL: G, see A4) |
| C5 | Application sets `INHERIT` on a root layer that follows | bit set (GL `INHERIT`, LI true), PSS(`INHERIT`) | no state change, PSS(`INHERIT`) | no state change, PSS(`INHERIT`) | GL (G), LI before the call (L) |
| D1 | `LAYOUT_DIRECTION_LEGACY` = V | bit cleared; LDCS if V differs; overwritten at the next system update | bit cleared; LDCS if V differs; kept | same as phase 2 | kept (R) |
| D2 | `INHERIT_LAYOUT_DIRECTION_LEGACY` = true on an app-set root layer | bit set, direction kept until the next system update | bit set, direction D at once | bit set, direction kept until the next system update | = |
| D3 | `INHERIT_LAYOUT_DIRECTION_LEGACY` = false on a root layer that follows | no lasting effect: the next system update overwrites | bit cleared: kept from then on | same as phase 2 | kept (R, "set = inherit bit") |
| E1 | Core without an adaptor: root layer set to RTL and then to `INHERIT` | stays RTL; GL `INHERIT` | LTR at once with LDCS; GL `INHERIT` | stays RTL; GL RTL | GL (G) |
| E2 | Core without an adaptor: system notifications | none | none | none (nothing calls the API) | = |
| F1 | A callback adds or removes a window during the system update | iterates `mWindows` while it changes (`base:...adaptor-impl.cpp:1639`, `:711`, `:731`) | copy of the scene list | copy of the scene list | safer |
| F2 | A callback sets a root layer that the update has not reached yet | overwritten when reached, PSS | kept, no PSS | kept, no PSS | (R) |
| F3 | A callback sets the root layer that is being updated (from its walk) | the outer PSS(X) is still emitted | no PSS at all | the outer PSS(X) is not emitted: the root layer is app-set by then | (R) |
| F4 | A callback starts another system update | root layers end with the newest value; descendants of the calling root layer may keep the outer value when the nested call comes from a LDCS callback | same | same | = (existing hazard, section 6) |

Result: only (R), (G) and (L) remain, plus B4 (not observable) and F1 (safer). Phase 2 differed from the baseline
in three more ways, which 2b removes: the getter of a following root layer (A2), the missing `PropertySetSignal`
(B1, B5, B6, B8) and the immediate pull (A4, C4, D2, E1).

Two sub-cases of (R) that are worth seeing: in B2 and B7 the baseline emitted PSS(D) on an app-set root layer also
when its direction already equalled D. 2b emits nothing on an app-set root layer in any case, because the system no
longer sets that property. A rule "notify an app-set root layer only when the values happen to be equal" would be
arbitrary, and its payload could not be told from a real set.

## 4. Review of the derived design

No defect found. Each point, with the evidence and what the plan does.

| Point | Verdict | Evidence / plan |
|---|---|---|
| 1 Getter | correct | All read paths end in `Internal::Actor::GetLayoutDirection()` (F2). e1. |
| 2 Setter comparison | correct and necessary | With the new getter, `GetEnumerationProperty` would report "no change" for LTR on a following LTR root layer (F3), the bit would stay set and the next system update would overwrite the application's choice. The new expression is the baseline getter expression, so non-root actors behave exactly as before. e6. Pinned by `...ExplicitRootLayerP` and `...CallbackP`. |
| 3 Every call acts, notification without `SetProperty` | correct | The baseline notified on every call (F6, F11). `SetProperty` cannot be used: it clears the bit (F3). `OnPropertySet` and `PropertySetSignal()` are reachable from an `Actor` member (F6). e5, e7. |
| 3 Value type | correct | Baseline: `Property::Value` from `LayoutDirection::Type` = INTEGER (F6, F11). e5 builds the same. |
| 3 `AddWindow` | not observable, with two footnotes | See F-b below. |
| 4 `INHERIT` on a root layer | correct for parity; reverses phase 2 step 5 | Baseline code restored (F4). The root layer is synchronised at the next call because the call no longer returns early. e4, e7. Consequence C-2 below. |
| 5 Core without an adaptor | correct | Row A1: follows from the requested getter. The same holds for the default window before `Start` and for `Start` with an empty locale. |
| 6 Keep `NewRoot`, table field, API name, no new state | correct | Nothing else is needed; no data member is added. `InheritDefaultLayoutDirection()` is replaced (R-1). |
| 7 Adaptor unchanged | correct | F12; its docs and comment stay true (1.3). |

Refinements made by this plan.

- R-1 `Actor::ApplyDefaultLayoutDirection(LayoutDirection::Type direction)` replaces
  `Actor::InheritDefaultLayoutDirection()`. The function now has one caller (Core), so the direction is passed in
  and the table lookup with its null check (phase 2: "no Core on this thread") disappears instead of becoming an
  unreachable branch. Core evaluates the argument for each root layer from the table, which keeps phase 2 decision
  D3 (a nested call makes the root layers that are visited later take the newest value) and matches the baseline
  loop, which re-read `mRootLayoutDirection` on every iteration (`base:...adaptor-impl.cpp:1642`).
- R-2 The walk runs only when the root layer's direction differs from the value. Without this guard every call would
  walk every inheriting subtree, because the walk recurses even when the owner is unchanged (F5), while the baseline
  did not walk for an unchanged value (F3). The guard is behaviour-neutral: an inheriting child always holds its
  parent's direction (it is set at `Add`, by the pull in `SetInheritLayoutDirectionEnabled`, and by every walk), so a
  walk below an unchanged root layer finds nothing, except in a tree left inconsistent by a callback (section 6).
- R-3 After the walk the function checks the bit again. A `LayoutDirectionChangedSignal` callback can set the root
  layer during the walk; that set notifies itself, and a second PSS with the system value would contradict the
  application's set (row F3).
- R-4 Two public doc sentences of phase 2 return to the baseline text: with 2b the property value of a following
  root layer does change and is notified, so "emitted when the layout direction property of this or a parent actor
  is changed" (`[C] dali/public-api/actors/actor.h:3158`) is literally true again, and `GetEffectiveLayoutDirection()`
  needs no root layer note. Fewer public sentences for the core owner to approve (4 places instead of 6).

Footnotes on `AddWindow` (F-b). Skipping the old write is not observable for the root layer:

- nobody outside dali-adaptor and dali-core can hold the new root layer before the old write: the creator receives
  the window handle after `AddWindow` returns, `WindowCreatedSignal` is emitted after the write, and a root layer is
  never announced by `ObjectCreatedSignal` (F8, F11, F13);
- the only foreign code that receives the root layer in between is the accessibility registration, which connects
  no `PropertySetSignal` and reads no direction (F14);
- `OnPropertySet` does nothing for a root layer (F6);
- the `RelayoutRequest()` of the old write is absorbed: the root layer already has a request from its creation, and
  a recorded actor is not recorded twice (F10).

Two footnotes. (1) The scene's default camera is announced by `ObjectCreatedSignal` before it is added
(`scene-impl.cpp:143-145`). An application that connects to the camera's `LayoutDirectionChangedSignal` in that
callback still gets one emission with RTL, but when the camera is added (inside `SetAdaptor`) instead of at the old
write a few statements later. Same count and value, same as phase 2. (2) `Dali::Adaptor::AddWindow()` called a second
time with a window that is already started rewrote the root layer in the baseline (`SetAdaptor` returns early,
F13); that is a misuse (the window is stored twice) and no caller does it (F13).

Consequences for the user (not defects of the design; they follow from the requirement).

- C-1 The getter no longer shows whether a root layer follows. `root.SetLayoutDirection(root.GetLayoutDirection())`
  and "save, change, restore" code pin the root layer, and copying one root layer's direction to another root layer
  pins the target. In the baseline such code kept following (the next system update overwrote it); in phase 2 it
  kept following because the copied value was `INHERIT`. With 2b the only way back is `INHERIT`, and the state is
  visible only through `INHERIT_LAYOUT_DIRECTION_LEGACY`. The grep of F17 found no such code in dali-ui,
  dali-toolkit, dali-demo or dali-extension.
- C-2 `INHERIT` on a root layer takes effect at the next system locale update, not at once, exactly as in the
  baseline (rows C4, D2, E1). If the system language never changes again, the root layer keeps the direction it had.
- C-3 Writing `INHERIT_LAYOUT_DIRECTION_LEGACY = false` to a root layer pins its direction (row D3). In the baseline
  the write had no lasting effect. This is the legacy view of "set = inherit bit" and is the same in phase 2.
- C-4 NUI (TizenFX) is not on this machine; readers or writers of the two legacy properties on a root layer could not
  be checked (same limitation as phase 2).

Existing behaviour that 2b does not change: `LAYOUT_DIRECTION_LEGACY` accepts `INHERIT` as a value and stores it as
the direction (`actor-property-handler.cpp:574-584`, table `:98-102`); after such a write any actor, also a root
layer, returns `INHERIT` from every getter. Finding F4 of `phase2-plan.md`; out of scope.

## 5. Code changes

All edits are exact replacements on the tree at `7b5d8c184`. Each `before` block occurs exactly once in its file
(checked read-only, section 14). The Implementer applies them with the script of 5.9 or by hand.

### 5.1 Getter (design point 1)

<!-- BEGIN edit:e1 file:dali/internal/event/actors/actor-impl.h -->
~~~~before
  /**
   * @brief Sets the layout direction. LayoutDirection::INHERIT enables inheritance from the parent,
   * or from the default layout direction if the actor is a root layer.
   * @param[in] direction The layout direction to set.
   */
  void SetLayoutDirection(LayoutDirection::Type direction);

  /**
   * @brief Gets the layout direction set on this actor (may be LayoutDirection::INHERIT).
   */
  LayoutDirection::Type GetLayoutDirection() const
  {
    return mInheritLayoutDirection ? LayoutDirection::INHERIT : mLayoutDirection;
  }
~~~~
~~~~after
  /**
   * @brief Sets the layout direction. LayoutDirection::INHERIT enables inheritance from the parent.
   * A root layer set to LayoutDirection::INHERIT keeps its layout direction and follows the default layout
   * direction from the next ApplyDefaultLayoutDirection().
   * @param[in] direction The layout direction to set.
   */
  void SetLayoutDirection(LayoutDirection::Type direction);

  /**
   * @brief Gets the layout direction set on this actor (may be LayoutDirection::INHERIT).
   * A root layer returns the layout direction it uses, never LayoutDirection::INHERIT: it has no parent, and
   * IsInheritLayoutDirectionEnabled() tells whether it follows the default layout direction.
   */
  LayoutDirection::Type GetLayoutDirection() const
  {
    return (mInheritLayoutDirection && !mIsRoot) ? LayoutDirection::INHERIT : mLayoutDirection;
  }
~~~~
<!-- END edit:e1 -->

`mIsRoot` is declared later in the class (`actor-impl.h:2663`); an inline member function body may use it.

### 5.2 `ApplyDefaultLayoutDirection` declaration and docs (design points 3, 4, 6)

<!-- BEGIN edit:e2 file:dali/internal/event/actors/actor-impl.h -->
~~~~before
  /**
   * Set whether a child actor inherits it's parent's layout direction with enabled semantics.
   * A root layer, which has no parent, inherits the default layout direction.
   * @param[in] enabled - true if the actor should inherit layout direction, false otherwise.
   */
  void SetInheritLayoutDirectionEnabled(bool enabled);

  /**
   * Query whether a child actor inherits it's parent's layout direction.
   * @return true if the actor inherits layout direction, false otherwise.
   */
  bool IsInheritLayoutDirectionEnabled() const;

  /**
   * @brief Makes a root layer, and the actors that inherit their layout direction from it, use the default
   * layout direction.
   *
   * Does nothing if the layout direction of the root layer has been set (it does not inherit), or if no Core is
   * running on this thread. LayoutDirectionChangedSignal is emitted on each actor whose layout direction changes.
   * @pre The actor is a root layer.
   */
  void InheritDefaultLayoutDirection();
~~~~
~~~~after
  /**
   * Set whether a child actor inherits it's parent's layout direction with enabled semantics.
   * A root layer, which has no parent, follows the default layout direction while this is enabled: it keeps its
   * layout direction until the next ApplyDefaultLayoutDirection().
   * @param[in] enabled - true if the actor should inherit layout direction, false otherwise.
   */
  void SetInheritLayoutDirectionEnabled(bool enabled);

  /**
   * Query whether a child actor inherits it's parent's layout direction.
   * For a root layer: whether it follows the default layout direction.
   * @return true if the actor inherits layout direction, false otherwise.
   */
  bool IsInheritLayoutDirectionEnabled() const;

  /**
   * @brief Applies the default layout direction to a root layer that follows it.
   *
   * Does nothing if LayoutDirection::LEFT_TO_RIGHT or LayoutDirection::RIGHT_TO_LEFT has been set on the root
   * layer (it does not inherit). Otherwise the root layer and the actors that inherit their layout direction from
   * it take the direction, LayoutDirectionChangedSignal is emitted on each actor whose layout direction changes,
   * and then the root layer is notified as when Actor::Property::LAYOUT_DIRECTION is set (OnPropertySet() and
   * PropertySetSignal), also when its layout direction is unchanged. The layout direction is not marked as set,
   * so the root layer keeps following the default layout direction.
   * @param[in] direction The default layout direction, LayoutDirection::LEFT_TO_RIGHT or LayoutDirection::RIGHT_TO_LEFT
   * @pre The actor is a root layer.
   */
  void ApplyDefaultLayoutDirection(LayoutDirection::Type direction);
~~~~
<!-- END edit:e2 -->

<!-- BEGIN edit:e3 file:dali/internal/event/actors/actor-impl.h -->
~~~~before
  bool mInheritLayoutDirection : 1;    ///< Whether the actor inherits the layout direction from parent.
~~~~
~~~~after
  bool mInheritLayoutDirection : 1;    ///< Whether the actor inherits the layout direction from parent. A root layer follows the default layout direction while this is set.
~~~~
<!-- END edit:e3 -->

The function is public because `Internal::Core` calls it, like `InheritDefaultLayoutDirection()` was. It is not
virtual and adds no data member. e3 changes only the text of a trailing comment; the comment column of the block
does not move.

### 5.3 `SetInheritLayoutDirectionEnabled`: baseline code restored (design point 4)

<!-- BEGIN edit:e4 file:dali/internal/event/actors/actor-impl.cpp -->
~~~~before
    if(inherit)
    {
      if(mParent)
      {
        mParentImpl.InheritLayoutDirectionRecursively(GetParent()->mLayoutDirection);
      }
      else if(mIsRoot)
      {
        // A root layer has no parent: it inherits the default layout direction.
        InheritDefaultLayoutDirection();
      }
    }
~~~~
~~~~after
    if(inherit && mParent)
    {
      mParentImpl.InheritLayoutDirectionRecursively(GetParent()->mLayoutDirection);
    }
~~~~
<!-- END edit:e4 -->

After e4 the function is byte-identical to `base:dali/internal/event/actors/actor-impl.cpp:2063-2074`, so the final
change against upstream does not touch it. A root layer has no parent, so setting `INHERIT` (or the legacy flag) only
sets the bit; its direction stays until the next `ApplyDefaultLayoutDirection()`.

### 5.4 `Actor::ApplyDefaultLayoutDirection` (design point 3)

<!-- BEGIN edit:e5 file:dali/internal/event/actors/actor-impl.cpp -->
~~~~before
void Actor::InheritDefaultLayoutDirection()
{
  const ActorLanguageTable* table = ActorLanguageTable::Get();
  if(!table)
  {
    return; // No Core on this thread, e.g. after Core destruction
  }

  mParentImpl.InheritLayoutDirectionRecursively(table->GetDefaultLayoutDirection());
}
~~~~
~~~~after
void Actor::ApplyDefaultLayoutDirection(LayoutDirection::Type direction)
{
  if(!mInheritLayoutDirection)
  {
    return; // A layout direction has been set on this root layer: it is kept, and nothing is notified
  }

  if(mLayoutDirection != direction)
  {
    mParentImpl.InheritLayoutDirectionRecursively(direction);
  }

  // A LayoutDirectionChangedSignal callback may have set the layout direction of this root layer during the walk.
  // That set has been notified, and the root layer no longer follows the default layout direction.
  if(mInheritLayoutDirection)
  {
    // Notify as Object::SetProperty() does for Actor::Property::LAYOUT_DIRECTION. SetProperty() itself is not
    // used: it would mark the layout direction as set, and the root layer would stop following.
    const Property::Value value(direction);
    OnPropertySet(Dali::Actor::Property::LAYOUT_DIRECTION, value);
    if(!PropertySetSignal().Empty())
    {
      Dali::Handle handle(this);
      PropertySetSignal().Emit(handle, Dali::Actor::Property::LAYOUT_DIRECTION, value);
    }
  }
}
~~~~
<!-- END edit:e5 -->

- Same order as the baseline write: the walk (signal and relayout request per changed actor, F5), then
  `OnPropertySet`, then `PropertySetSignal` only if it has a connection (F6).
- The walk is called without `set`; the owner inherits, so it behaves like the baseline's `set = true` walk for the
  root layer and identically for the children (F5).
- `value` is an INTEGER `Property::Value` built from `LayoutDirection::Type`, as in the baseline call (F6, F11).
- No handle is needed to keep the root layer alive: the caller's copy of the scene list holds the scene, and the
  scene holds its root layer until `~Scene` (F8). The handle is created only for the emission, as `EmitSignal` does
  (`actor-impl.cpp:367-374`).
- `actor-impl.cpp` already includes what the body uses (`actor-impl.h` -> `actor.h`, `handle.h`, `property-value.h`).
  Local names `value` and `handle` have precedents in member functions of the same class hierarchy
  (`actor-impl.cpp:1949`, `object-impl.cpp:402`) under `-Werror=shadow`.

### 5.5 Property setter (design point 2)

<!-- BEGIN edit:e6 file:dali/internal/event/actors/actor-property-handler.cpp -->
~~~~before
      LayoutDirection::Type direction = actor.GetLayoutDirection();
~~~~
~~~~after
      // Compare with the layout direction set on the actor, not with Actor::GetLayoutDirection(): a root layer
      // returns the direction it uses there, and setting that direction must still mark it as set.
      LayoutDirection::Type direction = actor.mInheritLayoutDirection ? LayoutDirection::INHERIT : actor.mLayoutDirection;
~~~~
<!-- END edit:e6 -->

### 5.6 `Core::SetDefaultLayoutDirection` (design point 3)

<!-- BEGIN edit:e7 file:dali/internal/common/core-impl.cpp -->
~~~~before
    DALI_LOG_ERROR("The default layout direction must be LEFT_TO_RIGHT or RIGHT_TO_LEFT\n");
    return;
  }
  if(direction == mActorLanguageTable->GetDefaultLayoutDirection())
  {
    return;
  }

  mActorLanguageTable->SetDefaultLayoutDirection(direction);

  // A LayoutDirectionChangedSignal callback may add or discard a scene.
  // Copy the Scene container locally to avoid possibly invalid iterator; the copy also keeps the scenes alive.
  SceneContainer scenes = mScenes;

  for(const auto& scene : scenes)
  {
    // A root layer whose layout direction has been set is skipped, and so are the actors below it.
    scene->GetDefaultRootActor().InheritDefaultLayoutDirection();
  }
~~~~
~~~~after
    DALI_LOG_ERROR("The default layout direction must be LEFT_TO_RIGHT or RIGHT_TO_LEFT\n");
    return;
  }

  // An unchanged value is applied as well: a root layer set back to LayoutDirection::INHERIT takes the value at the
  // next call, and the root layers that follow the value are notified of every call, as when the property is set.
  mActorLanguageTable->SetDefaultLayoutDirection(direction);

  // A LayoutDirectionChangedSignal or PropertySetSignal callback may add or discard a scene.
  // Copy the Scene container locally to avoid possibly invalid iterator; the copy also keeps the scenes alive.
  SceneContainer scenes = mScenes;

  for(const auto& scene : scenes)
  {
    // The stored value is read for each root layer: a callback may have called this method again.
    // A root layer whose layout direction has been set is skipped, and so are the actors below it.
    scene->GetDefaultRootActor().ApplyDefaultLayoutDirection(mActorLanguageTable->GetDefaultLayoutDirection());
  }
~~~~
<!-- END edit:e7 -->

### 5.7 Integration and internal docs

<!-- BEGIN edit:e8 file:dali/integration-api/core.h -->
~~~~before
   * The root layer of each scene uses it while the layout direction of the root layer is LayoutDirection::INHERIT,
   * and so do the actors that inherit their layout direction from that root layer. A root layer whose layout
   * direction has been set to LayoutDirection::LEFT_TO_RIGHT or LayoutDirection::RIGHT_TO_LEFT keeps it.
   * When the default layout direction changes, Actor::LayoutDirectionChangedSignal() is emitted on each actor
   * whose effective layout direction changes. Core does not derive it from the default language.
   * It is LayoutDirection::LEFT_TO_RIGHT until this method is called.
~~~~
~~~~after
   * The root layer of each scene follows it until LayoutDirection::LEFT_TO_RIGHT or LayoutDirection::RIGHT_TO_LEFT
   * is set on that root layer, and again once LayoutDirection::INHERIT is set on it. A new root layer starts with it.
   * Each call, also one with an unchanged value, applies it to the root layers that follow it and to the actors
   * that inherit their layout direction from them: Actor::LayoutDirectionChangedSignal() is emitted on each actor
   * whose layout direction changes, and then Handle::PropertySetSignal() is emitted on the root layer for
   * Actor::Property::LAYOUT_DIRECTION, as when that property is set. The root layer keeps following it.
   * A root layer on which a direction has been set keeps that direction and is not notified.
   * Core does not derive it from the default language.
   * It is LayoutDirection::LEFT_TO_RIGHT until this method is called.
~~~~
<!-- END edit:e8 -->

<!-- BEGIN edit:e9 file:dali/internal/event/actors/actor-language-table.h -->
~~~~before
 * The default layout direction is the layout direction of the root layers that inherit their layout direction.
 * The table only stores it: Core applies it to the root layers, and no language determines it.
~~~~
~~~~after
 * The default layout direction is the layout direction that Core applies to the root layers on which no layout
 * direction has been set. The table only stores it, and no language determines it.
~~~~
<!-- END edit:e9 -->

### 5.8 Public docs (needs the core owner's approval; no declaration, value or `@SINCE` changes)

<!-- BEGIN edit:e10 file:dali/public-api/actors/actor.h -->
~~~~before
       * @note A root layer has no parent. While it is LayoutDirection::INHERIT, which it is until another value is
       *       set, it uses the default layout direction. The default layout direction is set by the platform; it is
       *       LayoutDirection::LEFT_TO_RIGHT until it is set. A root layer set to LayoutDirection::LEFT_TO_RIGHT or
       *       LayoutDirection::RIGHT_TO_LEFT keeps that direction when the default layout direction changes.
~~~~
~~~~after
       * @note A root layer has no parent. It follows the default layout direction, which the platform sets, until
       *       LayoutDirection::LEFT_TO_RIGHT or LayoutDirection::RIGHT_TO_LEFT is set on it; it then keeps that
       *       direction. Set to LayoutDirection::INHERIT, it keeps its direction and follows the default layout
       *       direction again from the next time the platform sets it. Getting this property of a root layer never
       *       returns LayoutDirection::INHERIT; it returns the direction the root layer uses. The default layout
       *       direction is LayoutDirection::LEFT_TO_RIGHT until the platform sets it.
~~~~
<!-- END edit:e10 -->

<!-- BEGIN edit:e11 file:dali/public-api/actors/actor.h -->
~~~~before
   * @note A root layer set to LayoutDirection::INHERIT uses the default layout direction.
~~~~
~~~~after
   * @note A root layer set to LayoutDirection::INHERIT follows the default layout direction.
~~~~
<!-- END edit:e11 -->

<!-- BEGIN edit:e12 file:dali/public-api/actors/actor.h -->
~~~~before
   * @return The layout direction. May be LayoutDirection::INHERIT if the actor inherits from its parent or,
   *         for a root layer, uses the default layout direction.
~~~~
~~~~after
   * @return The layout direction. May be LayoutDirection::INHERIT if the actor inherits from its parent.
   *         A root layer never returns LayoutDirection::INHERIT; it returns the direction it uses.
~~~~
<!-- END edit:e12 -->

<!-- BEGIN edit:e13 file:dali/public-api/actors/actor.h -->
~~~~before
   * @return The resolved layout direction, always LEFT_TO_RIGHT or RIGHT_TO_LEFT (never INHERIT).
   * @note A root layer that is LayoutDirection::INHERIT resolves to the default layout direction.
~~~~
~~~~after
   * @return The resolved layout direction, always LEFT_TO_RIGHT or RIGHT_TO_LEFT (never INHERIT).
~~~~
<!-- END edit:e13 -->

<!-- BEGIN edit:e14 file:dali/public-api/actors/actor.h -->
~~~~before
   * type: Whether the actor's layout direction property has changed or a parent's.
   *
   * It is also emitted when the default layout direction changes, on a root layer that is
   * LayoutDirection::INHERIT and on the actors that inherit their layout direction from it.
   *
   * @SINCE_1_2.60
~~~~
~~~~after
   * type: Whether the actor's layout direction property has changed or a parent's.
   *
   * @SINCE_1_2.60
~~~~
<!-- END edit:e14 -->

<!-- BEGIN edit:e15 file:dali/public-api/actors/actor-enumerations.h -->
~~~~before
  INHERIT        ///< Layout direction is inherited from the parent. A root layer, which has no parent, uses the default layout direction. @SINCE_2_5.32
~~~~
~~~~after
  INHERIT        ///< Layout direction is inherited from the parent. A root layer, which has no parent, follows the default layout direction. @SINCE_2_5.32
~~~~
<!-- END edit:e15 -->

Public doc delta against the baseline after 2b (what the core owner sees):

| Place | Baseline | 2b |
|---|---|---|
| `LayoutDirection::INHERIT` | "Layout direction is inherited from the parent." | + "A root layer, which has no parent, follows the default layout direction." |
| `Actor::Property::LAYOUT_DIRECTION` | first `@note` | + the second `@note` of e10 |
| `Actor::SetLayoutDirection()` | - | + "@note A root layer set to LayoutDirection::INHERIT follows the default layout direction. See Actor::Property::LAYOUT_DIRECTION." |
| `Actor::GetLayoutDirection()` | "@return ... May be LayoutDirection::INHERIT if the actor inherits from its parent." | + "A root layer never returns LayoutDirection::INHERIT; it returns the direction it uses." |
| `Actor::GetEffectiveLayoutDirection()` | - | no change (phase-2 note removed) |
| `Actor::LayoutDirectionChangedSignal()` | - | no change (phase-2 paragraph removed) |

### 5.9 Script that applies e1 to e15 and replaces the UTC file

<!-- BEGIN apply-core -->
~~~~python
"""Applies the phase-2b core edits of phase2b-plan.md to a dali-core working tree.

usage: apply_core.py <phase2b-plan.md> <dali-core directory>
Every edit replaces a "before" block that must occur exactly once in its file; the UTC file is replaced as a whole.
Nothing is written unless every block matches.
"""
import re
import sys

plan_path, core_dir = sys.argv[1], sys.argv[2]
plan = open(plan_path, encoding="utf-8").read()

edit_re = re.compile(
    r"<!-- BEGIN edit:(\S+) file:(\S+) -->\n~~~~before\n(.*?\n)~~~~\n~~~~after\n(.*?\n)~~~~\n<!-- END edit:\1 -->",
    re.S)
edits = edit_re.findall(plan)
assert len(edits) == 15, len(edits)

contents = {}
for name, path, before, after in edits:
    if path not in contents:
        contents[path] = open(core_dir + "/" + path, encoding="utf-8").read()
    count = contents[path].count(before)
    assert count == 1, (name, path, count)
    contents[path] = contents[path].replace(before, after)

utc = re.search(r"<!-- BEGIN core-utc-file -->\n~~~~cpp\n(.*?\n)~~~~\n<!-- END core-utc-file -->", plan, re.S)
assert utc
contents["automated-tests/src/dali/utc-Dali-DefaultLayoutDirection.cpp"] = utc.group(1)

for path, text in contents.items():
    open(core_dir + "/" + path, "w", encoding="utf-8").write(text)
print("edits", len(edits), "files", len(contents))
~~~~
<!-- END apply-core -->

Expected output: `edits 15 files 9`.

## 6. Re-entrancy and cost

Callbacks that can run inside `Core::SetDefaultLayoutDirection()`: the `LayoutDirectionChangedSignal` of a following
root layer and of each inheriting descendant whose direction changes (during the walk), and afterwards the
`PropertySetSignal` of that root layer (`OnPropertySet` is empty for a root layer). Then the next scene.

| Case | What happens | Compared with the baseline |
|---|---|---|
| A callback creates a scene | The loop runs over a copy. The new root layer starts with the value that was stored before the loop (`layer-impl.cpp:122-123`) and is not visited by this call. | The baseline loop iterated `mWindows` while `AddWindow` pushed to it. Safer. |
| A callback discards a scene | The copy keeps the scene and its root layer alive; the scene is still visited (walk and PSS if it follows). | Same as phase 2 (its review item T3, optional hardening, not included). The baseline erased from the vector it was iterating. |
| A callback sets a root layer that has not been visited | The bit is cleared; `ApplyDefaultLayoutDirection()` returns at once: kept, not notified. | (R), row F2. |
| A `LayoutDirectionChangedSignal` callback sets the root layer that is being walked | The set notifies itself through `SetProperty`. The walk continues with the system value for the children it has not reached (existing behaviour of the walk); the check after the walk finds the bit cleared and emits no second PSS. Pinned by `...SetInCallbackP`. | Row F3. The mixed subtree when the application sets a DIFFERENT value mid-walk exists in the baseline as well. |
| The `PropertySetSignal` callback of a root layer sets that root layer | The set runs normally (walk, signals); its own PSS is a nested emission on the same signal and is dropped (F9). The root layer ends app-set. | Same as the baseline, where the nested PSS was dropped the same way. |
| A callback sets `INHERIT` on a root layer | The bit is set. If the loop has not reached that root layer yet, it is applied in this call; otherwise at the next call. | Baseline: the next write. Equivalent. |
| A callback calls `SetDefaultLayoutDirection()` again (through `SetApplicationLocale`) | The nested call stores its value and applies it to every following root layer. The outer loop then reads the stored value for each remaining root layer, so every root layer ends with the newest value. From a PSS callback the result is consistent; pinned by `...NestedCallP`. From a LDCS callback, the outer walk still hands its older value to the children it has not reached, and the outer PSS carries the older value. | Same as the baseline (nested `SetProperty`, `mRootLayoutDirection` re-read per window) and as phase 2 (its plan R3, its review N2). Not changed. |
| Endless recursion | Not possible: a nested call can only be made from a callback, and a signal that is emitting drops a nested emission (F9), so each signal object contributes at most one level. | Same guard as the baseline, which had no early return either. |

Stale descendants after a nested call from a LDCS callback stay until that root layer's direction next changes: with
R-2 an unchanged root layer is not walked. Phase 2 behaved the same way (early return). The baseline repaired such a
subtree only when the root layer had been set back to `INHERIT` in between. Not addressed; documented here.

Cost.

- A call with an unchanged value, the normal case at `Start` and for a language change that keeps the direction:
  one copy of the scene list, and per root layer one bit test, one comparison, one in-place `Property::Value`
  (F6), one empty virtual call and one `Empty()` test. O(number of root layers). No subtree is visited (R-2), no
  allocation except the copy of the scene list.
- A call that changes the direction: the same walk as the baseline write and as phase 2, O(inheriting actors).
- `SetLayoutDirection(V)` by the application on a following root layer whose direction already is V now runs
  `Actor::SetLayoutDirection` once (bit cleared, one walk that changes nothing). In the baseline this was a no-op
  after the adaptor's first write. One-off per root layer; the same code path as for any inheriting actor set to its
  own direction (`utc-Dali-Actor.cpp:11551`).

## 7. Tests

No UTC is built or run in this job.

### 7.1 What changes

`automated-tests/src/dali/utc-Dali-DefaultLayoutDirection.cpp` is replaced. 12 cases become 16.

| Case | Status | What it asserts in 2b |
|---|---|---|
| `UtcDaliCoreSetDefaultLayoutDirectionP` | assertions changed | Root layers return LTR before any call (was `INHERIT`) and RTL after the call by `GetLayoutDirection()`, `LAYOUT_DIRECTION` and the current-value getter; legacy inherit flag stays true; legacy direction equals the direction; an inheriting child still returns `INHERIT`; children follow; a set child and its child are kept. |
| `...ExplicitRootLayerP` | assertions added | Setting the direction a following root layer already returns marks it as set (legacy flag true -> false) and it is kept; the same through the property. Pins e6. |
| `...LegacyPropertiesP` | rewritten in the middle | Legacy direction pins the root layer; legacy inherit flag = true keeps the direction (was: takes the default at once) and the root layer takes the default at the next call WITH THE SAME VALUE; flag = false pins. Pins e4 and the removed early return. |
| `...RootLayerLanguageP` | one assertion changed | `GetLayoutDirection()` of a root layer with a language is LTR (was `INHERIT`); rest unchanged. |
| `...SignalP` | comment only | `LayoutDirectionChangedSignal` order and "not emitted again for the same value" are unchanged. |
| `...PropertySetSignalP` | NEW | PSS on the following root layer on every call (changed, unchanged, changed back): object, index `LAYOUT_DIRECTION`, type INTEGER, value equal to the getter, emitted after the root's and the child's LDCS; the root layer still follows afterwards; nothing on an app-set root layer and nothing on a child. |
| `...InheritN` | assertions added | An invalid value emits neither LDCS nor PSS and stores nothing. |
| `...NewSceneP` | assertions changed | A new root layer returns the default (was `INHERIT`) and follows (legacy flag true). |
| `...BeforeSceneP` | one assertion changed | Getter returns RTL (was `INHERIT`). |
| `...CallbackP` | one assertion changed | Root layer of the scene created in the callback returns RTL (was `INHERIT`). Also pins e6: the callback sets LTR on a following LTR root layer and it must be kept. |
| `...SetInCallbackP` | NEW | A child's LDCS callback sets the root layer to the direction being applied: exactly one PSS (the application's), the root layer is app-set and is kept at the next call. Pins the check after the walk (R-3). |
| `...NestedCallP` | NEW | A PSS callback of the first root layer calls the API with another value: both root layers end with the newest value, the second root layer is notified twice with the newest value, both still follow. Pins the per-root read (phase 2 D3; phase-2 review N2 asked for this test). |
| `UtcDaliActorGetLayoutDirectionRootLayerP` | NEW | A root layer never returns `INHERIT`: new, after `INHERIT` on a following root layer, after a set, after `INHERIT` again (direction kept, legacy flag true); a layer and an actor below it still return `INHERIT`. Pins e1 (`mIsRoot`, not `mIsLayer`). |
| `UtcDaliActorSetLayoutDirectionInheritRootLayerP` | rewritten | A root layer set back to `INHERIT` changes nothing at once (no LDCS, getter returns the kept direction, PSS carries `INHERIT`), takes the default at the next call even with an unchanged value (LDCS root then child, PSS), and follows the next change. Pins e4, e7. |
| `...InheritWithoutParentP` | one assertion added | Unchanged behaviour; a layer without a parent also returns `INHERIT`. |
| `...InheritRootLayerAfterCoreDestroyedP` | one assertion changed | The root layer keeps LTR and returns LTR (was `INHERIT`). The table null check it pinned in phase 2 no longer exists; the case stays as a guard against a Core dependency in this path. |

`automated-tests/src/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp`: no change.
`UtcDaliInternalActorLanguageTableDefaultLayoutDirectionP` (`:243-266`) asserts only the stored value (LTR at start,
RTL after a call, unchanged after `INHERIT`, unchanged after a default language change); 2b stores exactly as phase 2.

Other existing UTCs: none is affected (F16). The layout direction cases of `utc-Dali-Actor.cpp` use plain actors, for
which the getter and the setter comparison are unchanged (the new setter expression equals the old getter
expression for a non-root actor).

### 7.2 New file content

<!-- BEGIN core-utc-file -->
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

  void operator()(Handle& object, Property::Index index, Property::Value value)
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

  // The default layout direction is LEFT_TO_RIGHT before the first call. A root layer returns the direction it uses
  DALI_TEST_EQUALS(firstRoot.GetLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(secondRoot.GetLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(firstRoot.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(secondRoot.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);

  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);

  // The root layer of every scene takes it, and so do the actors that inherit from the root layers
  DALI_TEST_EQUALS(firstRoot.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(secondRoot.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(child.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(secondChild.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);

  // An actor whose layout direction has been set keeps it, and so does its subtree
  DALI_TEST_EQUALS(explicitChild.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(grandChild.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);

  // The root layers return the new direction, never INHERIT, and they still follow the default layout direction
  DALI_TEST_EQUALS(firstRoot.GetLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(secondRoot.GetLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(firstRoot.GetProperty<int>(Actor::Property::LAYOUT_DIRECTION), static_cast<int>(LayoutDirection::RIGHT_TO_LEFT), TEST_LOCATION);
  DALI_TEST_EQUALS(firstRoot.GetCurrentProperty<int>(Actor::Property::LAYOUT_DIRECTION), static_cast<int>(LayoutDirection::RIGHT_TO_LEFT), TEST_LOCATION);
  DALI_TEST_EQUALS(firstRoot.GetProperty<bool>(DevelActor::Property::INHERIT_LAYOUT_DIRECTION_LEGACY), true, TEST_LOCATION);
  DALI_TEST_EQUALS(firstRoot.GetProperty<int>(DevelActor::Property::LAYOUT_DIRECTION_LEGACY), static_cast<int>(LayoutDirection::RIGHT_TO_LEFT), TEST_LOCATION);

  // An actor that inherits from a root layer still returns INHERIT
  DALI_TEST_EQUALS(child.GetLayoutDirection(), LayoutDirection::INHERIT, TEST_LOCATION);

  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);

  DALI_TEST_EQUALS(firstRoot.GetLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(secondRoot.GetLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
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

  // Setting the direction that the root layer already returns is enough: from then on the direction is set
  DALI_TEST_EQUALS(firstRoot.GetLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(firstRoot.GetProperty<bool>(DevelActor::Property::INHERIT_LAYOUT_DIRECTION_LEGACY), true, TEST_LOCATION);
  firstRoot.SetLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  DALI_TEST_EQUALS(firstRoot.GetLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(firstRoot.GetProperty<bool>(DevelActor::Property::INHERIT_LAYOUT_DIRECTION_LEGACY), false, TEST_LOCATION);

  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);

  DALI_TEST_EQUALS(firstRoot.GetLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(firstRoot.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(child.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(secondRoot.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);

  // A root layer set through the property, again to the direction it already returns, is not changed either
  secondRoot.SetProperty(Actor::Property::LAYOUT_DIRECTION, LayoutDirection::RIGHT_TO_LEFT);
  DALI_TEST_EQUALS(secondRoot.GetLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(secondRoot.GetProperty<bool>(DevelActor::Property::INHERIT_LAYOUT_DIRECTION_LEGACY), false, TEST_LOCATION);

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

  // A root layer follows the default layout direction until a direction is set on it
  DALI_TEST_EQUALS(rootLayer.GetProperty<bool>(DevelActor::Property::INHERIT_LAYOUT_DIRECTION_LEGACY), true, TEST_LOCATION);

  // The legacy direction property sets the direction, so the root layer no longer follows
  rootLayer.SetProperty(DevelActor::Property::LAYOUT_DIRECTION_LEGACY, LayoutDirection::LEFT_TO_RIGHT);
  DALI_TEST_EQUALS(rootLayer.GetProperty<bool>(DevelActor::Property::INHERIT_LAYOUT_DIRECTION_LEGACY), false, TEST_LOCATION);

  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  DALI_TEST_EQUALS(rootLayer.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);

  // The legacy inherit flag makes the root layer follow again. It keeps its direction until the default is next set
  rootLayer.SetProperty(DevelActor::Property::INHERIT_LAYOUT_DIRECTION_LEGACY, true);
  DALI_TEST_EQUALS(rootLayer.GetLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(rootLayer.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);

  // The same value is applied to it
  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  DALI_TEST_EQUALS(rootLayer.GetLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(rootLayer.GetProperty<int>(DevelActor::Property::LAYOUT_DIRECTION_LEGACY), static_cast<int>(LayoutDirection::RIGHT_TO_LEFT), TEST_LOCATION);
  DALI_TEST_EQUALS(rootLayer.GetProperty<bool>(DevelActor::Property::INHERIT_LAYOUT_DIRECTION_LEGACY), true, TEST_LOCATION);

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
  DALI_TEST_EQUALS(inheritingRoot.GetLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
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

  // The root layer that follows is notified, then the actor that inherits from it.
  // The root layer whose layout direction has been set is not notified, nor is its child.
  DALI_TEST_EQUALS(records.size(), 2u, TEST_LOCATION);
  DALI_TEST_CHECK(records[0].actor == inheritingRoot);
  DALI_TEST_EQUALS(records[0].direction, LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_CHECK(records[1].actor == inheritingChild);
  DALI_TEST_EQUALS(records[1].direction, LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);

  // The same value changes no layout direction, so this signal is not emitted again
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

int UtcDaliCoreSetDefaultLayoutDirectionPropertySetSignalP(void)
{
  TestApplication application;
  tet_infoline("Testing Dali::Handle::PropertySetSignal of the root layers when the default layout direction is set");

  TestRenderSurface*       surface = nullptr;
  Dali::Integration::Scene scene   = CreateSceneWithSurface(surface);
  ProcessNewScenes(application);

  Layer followingRoot = application.GetScene().GetRootLayer();
  Layer explicitRoot  = scene.GetRootLayer();
  Actor child         = Actor::New();
  followingRoot.Add(child);
  explicitRoot.SetLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);

  std::vector<DirectionRecord>   directionRecords;
  std::vector<PropertySetRecord> propertySetRecords;
  followingRoot.LayoutDirectionChangedSignal().Connect(&application, DirectionRecorder(directionRecords));
  child.LayoutDirectionChangedSignal().Connect(&application, DirectionRecorder(directionRecords));
  followingRoot.PropertySetSignal().Connect(&application, PropertySetRecorder(propertySetRecords, directionRecords));
  explicitRoot.PropertySetSignal().Connect(&application, PropertySetRecorder(propertySetRecords, directionRecords));
  child.PropertySetSignal().Connect(&application, PropertySetRecorder(propertySetRecords, directionRecords));

  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);

  // Only the root layer that follows is notified, as when Actor::Property::LAYOUT_DIRECTION is set on it:
  // after the layout directions have changed, and with the value that the root layer now returns
  DALI_TEST_EQUALS(propertySetRecords.size(), 1u, TEST_LOCATION);
  DALI_TEST_CHECK(propertySetRecords[0].object == followingRoot);
  DALI_TEST_EQUALS(propertySetRecords[0].index, static_cast<Property::Index>(Actor::Property::LAYOUT_DIRECTION), TEST_LOCATION);
  DALI_TEST_EQUALS(propertySetRecords[0].value.GetType(), Property::INTEGER, TEST_LOCATION);
  DALI_TEST_EQUALS(propertySetRecords[0].value.Get<int>(), static_cast<int>(LayoutDirection::RIGHT_TO_LEFT), TEST_LOCATION);
  DALI_TEST_EQUALS(propertySetRecords[0].value.Get<int>(), followingRoot.GetProperty<int>(Actor::Property::LAYOUT_DIRECTION), TEST_LOCATION);
  DALI_TEST_EQUALS(propertySetRecords[0].directionCount, 2u, TEST_LOCATION);

  // The notification does not set the layout direction: the root layer still follows the default layout direction
  DALI_TEST_EQUALS(followingRoot.GetProperty<bool>(DevelActor::Property::INHERIT_LAYOUT_DIRECTION_LEGACY), true, TEST_LOCATION);

  // The same value is notified again, although no layout direction changes
  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  DALI_TEST_EQUALS(directionRecords.size(), 2u, TEST_LOCATION);
  DALI_TEST_EQUALS(propertySetRecords.size(), 2u, TEST_LOCATION);
  DALI_TEST_CHECK(propertySetRecords[1].object == followingRoot);
  DALI_TEST_EQUALS(propertySetRecords[1].value.Get<int>(), static_cast<int>(LayoutDirection::RIGHT_TO_LEFT), TEST_LOCATION);

  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  DALI_TEST_EQUALS(propertySetRecords.size(), 3u, TEST_LOCATION);
  DALI_TEST_CHECK(propertySetRecords[2].object == followingRoot);
  DALI_TEST_EQUALS(propertySetRecords[2].value.Get<int>(), static_cast<int>(LayoutDirection::LEFT_TO_RIGHT), TEST_LOCATION);
  DALI_TEST_EQUALS(propertySetRecords[2].directionCount, 4u, TEST_LOCATION);
  DALI_TEST_EQUALS(followingRoot.GetLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);

  directionRecords.clear();
  propertySetRecords.clear();
  delete surface;
  END_TEST;
}

int UtcDaliCoreSetDefaultLayoutDirectionInheritN(void)
{
  TestApplication application;
  tet_infoline("Testing that Dali::Integration::Core::SetDefaultLayoutDirection ignores LayoutDirection::INHERIT");

  Layer rootLayer = application.GetScene().GetRootLayer();
  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);

  std::vector<DirectionRecord>   directionRecords;
  std::vector<PropertySetRecord> propertySetRecords;
  rootLayer.LayoutDirectionChangedSignal().Connect(&application, DirectionRecorder(directionRecords));
  rootLayer.PropertySetSignal().Connect(&application, PropertySetRecorder(propertySetRecords, directionRecords));

  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::INHERIT);

  // Nothing is applied and nothing is notified
  DALI_TEST_EQUALS(directionRecords.size(), 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(propertySetRecords.size(), 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(rootLayer.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);

  // The default layout direction is unchanged: the root layer of a new scene starts with it
  TestRenderSurface*       surface = nullptr;
  Dali::Integration::Scene scene   = CreateSceneWithSurface(surface);
  ProcessNewScenes(application);
  DALI_TEST_EQUALS(scene.GetRootLayer().GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);

  directionRecords.clear();
  propertySetRecords.clear();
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

  // The new root layer returns the default layout direction and follows it
  DALI_TEST_EQUALS(rootLayer.GetLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(rootLayer.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(rootLayer.GetProperty<bool>(DevelActor::Property::INHERIT_LAYOUT_DIRECTION_LEGACY), true, TEST_LOCATION);

  // The default camera, which the scene adds to the root layer, inherits it
  CameraActor camera = scene.GetRenderTaskList().GetTask(0u).GetCameraActor();
  DALI_TEST_EQUALS(camera.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);

  Actor child = Actor::New();
  scene.Add(child);
  DALI_TEST_EQUALS(child.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);

  // The new root layer follows the next change
  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  DALI_TEST_EQUALS(rootLayer.GetLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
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
  DALI_TEST_EQUALS(rootLayer.GetLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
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
  DALI_TEST_EQUALS(newScene.GetRootLayer().GetLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(newScene.GetRootLayer().GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);

  // Release the discarded scene, and let Core process it and the scene created in the callback
  thirdScene.Reset();
  ProcessNewScenes(application);

  delete secondSurface;
  delete thirdSurface;
  delete newSurface;
  END_TEST;
}

int UtcDaliCoreSetDefaultLayoutDirectionSetInCallbackP(void)
{
  TestApplication application;
  tet_infoline("Testing a root layer whose layout direction is set by a callback while the default layout direction is applied to it");

  Layer rootLayer = application.GetScene().GetRootLayer();
  Actor child     = Actor::New();
  rootLayer.Add(child);

  std::vector<DirectionRecord>   directionRecords;
  std::vector<PropertySetRecord> propertySetRecords;
  rootLayer.PropertySetSignal().Connect(&application, PropertySetRecorder(propertySetRecords, directionRecords));

  // The application sets the direction that is being applied: from then on the direction is set on the root layer
  auto callback = [&](Actor, LayoutDirection::Type direction)
  { rootLayer.SetLayoutDirection(direction); };
  child.LayoutDirectionChangedSignal().Connect(&application, callback);

  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);

  // Only the set made by the callback is notified
  DALI_TEST_EQUALS(propertySetRecords.size(), 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(propertySetRecords[0].value.Get<int>(), static_cast<int>(LayoutDirection::RIGHT_TO_LEFT), TEST_LOCATION);
  DALI_TEST_EQUALS(rootLayer.GetProperty<bool>(DevelActor::Property::INHERIT_LAYOUT_DIRECTION_LEGACY), false, TEST_LOCATION);

  // and the root layer keeps that direction
  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  DALI_TEST_EQUALS(rootLayer.GetLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(child.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(propertySetRecords.size(), 1u, TEST_LOCATION);

  propertySetRecords.clear();
  END_TEST;
}

int UtcDaliCoreSetDefaultLayoutDirectionNestedCallP(void)
{
  TestApplication application;
  tet_infoline("Testing Dali::Integration::Core::SetDefaultLayoutDirection called from a callback of Dali::Handle::PropertySetSignal");

  TestRenderSurface*       surface = nullptr;
  Dali::Integration::Scene scene   = CreateSceneWithSurface(surface);
  ProcessNewScenes(application);

  Layer firstRoot  = application.GetScene().GetRootLayer();
  Layer secondRoot = scene.GetRootLayer();

  std::vector<DirectionRecord>   directionRecords;
  std::vector<PropertySetRecord> propertySetRecords;
  secondRoot.PropertySetSignal().Connect(&application, PropertySetRecorder(propertySetRecords, directionRecords));

  bool called   = false;
  auto callback = [&](Handle&, Property::Index, Property::Value)
  {
    if(called)
    {
      return;
    }
    called = true;

    // Another value is set while the first one is being applied
    application.GetCore().SetDefaultLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  };
  firstRoot.PropertySetSignal().Connect(&application, callback);

  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);

  // Every root layer ends with the value set last, also the root layer that is reached after the nested call
  DALI_TEST_CHECK(called);
  DALI_TEST_EQUALS(firstRoot.GetLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(secondRoot.GetLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);

  // The second root layer is notified by the nested call and by the outer call, both times with the value set last
  DALI_TEST_EQUALS(propertySetRecords.size(), 2u, TEST_LOCATION);
  DALI_TEST_EQUALS(propertySetRecords[0].value.Get<int>(), static_cast<int>(LayoutDirection::LEFT_TO_RIGHT), TEST_LOCATION);
  DALI_TEST_EQUALS(propertySetRecords[1].value.Get<int>(), static_cast<int>(LayoutDirection::LEFT_TO_RIGHT), TEST_LOCATION);

  // Both root layers still follow the default layout direction
  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  DALI_TEST_EQUALS(firstRoot.GetLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(secondRoot.GetLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);

  propertySetRecords.clear();
  delete surface;
  END_TEST;
}

int UtcDaliActorGetLayoutDirectionRootLayerP(void)
{
  TestApplication application;
  tet_infoline("Testing that the layout direction of a root layer is never LayoutDirection::INHERIT");

  Layer rootLayer = application.GetScene().GetRootLayer();

  // A new root layer returns the direction it uses, and follows the default layout direction
  DALI_TEST_EQUALS(rootLayer.GetLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(rootLayer.GetProperty<int>(Actor::Property::LAYOUT_DIRECTION), static_cast<int>(LayoutDirection::LEFT_TO_RIGHT), TEST_LOCATION);
  DALI_TEST_EQUALS(rootLayer.GetCurrentProperty<int>(Actor::Property::LAYOUT_DIRECTION), static_cast<int>(LayoutDirection::LEFT_TO_RIGHT), TEST_LOCATION);
  DALI_TEST_EQUALS(rootLayer.GetProperty<bool>(DevelActor::Property::INHERIT_LAYOUT_DIRECTION_LEGACY), true, TEST_LOCATION);

  // INHERIT set on a root layer that already follows changes nothing
  rootLayer.SetLayoutDirection(LayoutDirection::INHERIT);
  DALI_TEST_EQUALS(rootLayer.GetLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(rootLayer.GetProperty<bool>(DevelActor::Property::INHERIT_LAYOUT_DIRECTION_LEGACY), true, TEST_LOCATION);

  // A direction set on the root layer is returned as it is
  rootLayer.SetProperty(Actor::Property::LAYOUT_DIRECTION, "RIGHT_TO_LEFT");
  DALI_TEST_EQUALS(rootLayer.GetLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(rootLayer.GetProperty<bool>(DevelActor::Property::INHERIT_LAYOUT_DIRECTION_LEGACY), false, TEST_LOCATION);

  // Set back to INHERIT, the root layer follows again and still returns the direction it uses
  rootLayer.SetProperty(Actor::Property::LAYOUT_DIRECTION, "INHERIT");
  DALI_TEST_EQUALS(rootLayer.GetLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(rootLayer.GetProperty<int>(Actor::Property::LAYOUT_DIRECTION), static_cast<int>(LayoutDirection::RIGHT_TO_LEFT), TEST_LOCATION);
  DALI_TEST_EQUALS(rootLayer.GetProperty<bool>(DevelActor::Property::INHERIT_LAYOUT_DIRECTION_LEGACY), true, TEST_LOCATION);

  // Only a root layer: a layer and an actor that inherit from the root layer return INHERIT
  Layer layer = Layer::New();
  Actor actor = Actor::New();
  rootLayer.Add(layer);
  rootLayer.Add(actor);
  DALI_TEST_EQUALS(layer.GetLayoutDirection(), LayoutDirection::INHERIT, TEST_LOCATION);
  DALI_TEST_EQUALS(actor.GetLayoutDirection(), LayoutDirection::INHERIT, TEST_LOCATION);
  DALI_TEST_EQUALS(layer.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(actor.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);

  END_TEST;
}

int UtcDaliActorSetLayoutDirectionInheritRootLayerP(void)
{
  TestApplication application;
  tet_infoline("Testing that a root layer set back to LayoutDirection::INHERIT keeps its direction until the default layout direction is next set");

  Layer rootLayer = application.GetScene().GetRootLayer();
  Actor child     = Actor::New();
  rootLayer.Add(child);

  rootLayer.SetLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  DALI_TEST_EQUALS(child.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(rootLayer.GetProperty<bool>(DevelActor::Property::INHERIT_LAYOUT_DIRECTION_LEGACY), false, TEST_LOCATION);

  std::vector<DirectionRecord>   directionRecords;
  std::vector<PropertySetRecord> propertySetRecords;
  rootLayer.LayoutDirectionChangedSignal().Connect(&application, DirectionRecorder(directionRecords));
  child.LayoutDirectionChangedSignal().Connect(&application, DirectionRecorder(directionRecords));
  rootLayer.PropertySetSignal().Connect(&application, PropertySetRecorder(propertySetRecords, directionRecords));

  // Set back to INHERIT, the root layer keeps the direction it has: no layout direction changes at once
  rootLayer.SetLayoutDirection(LayoutDirection::INHERIT);
  DALI_TEST_EQUALS(rootLayer.GetLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(rootLayer.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(child.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(rootLayer.GetProperty<bool>(DevelActor::Property::INHERIT_LAYOUT_DIRECTION_LEGACY), true, TEST_LOCATION);
  DALI_TEST_EQUALS(directionRecords.size(), 0u, TEST_LOCATION);

  // The set itself is notified with the value that was set
  DALI_TEST_EQUALS(propertySetRecords.size(), 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(propertySetRecords[0].value.Get<int>(), static_cast<int>(LayoutDirection::INHERIT), TEST_LOCATION);

  // The root layer takes the default layout direction the next time it is set, even to the value it already has
  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  DALI_TEST_EQUALS(rootLayer.GetLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(child.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(directionRecords.size(), 2u, TEST_LOCATION);
  DALI_TEST_CHECK(directionRecords[0].actor == rootLayer);
  DALI_TEST_EQUALS(directionRecords[0].direction, LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_CHECK(directionRecords[1].actor == child);
  DALI_TEST_EQUALS(directionRecords[1].direction, LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(propertySetRecords.size(), 2u, TEST_LOCATION);
  DALI_TEST_EQUALS(propertySetRecords[1].value.Get<int>(), static_cast<int>(LayoutDirection::LEFT_TO_RIGHT), TEST_LOCATION);

  // and follows the next change
  application.GetCore().SetDefaultLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  DALI_TEST_EQUALS(rootLayer.GetLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(child.GetEffectiveLayoutDirection(), LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  DALI_TEST_EQUALS(directionRecords.size(), 4u, TEST_LOCATION);

  directionRecords.clear();
  propertySetRecords.clear();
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

  // Set back to INHERIT without a parent, they keep the direction they had and return INHERIT
  actor.SetLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  layer.SetLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  actor.SetLayoutDirection(LayoutDirection::INHERIT);
  layer.SetLayoutDirection(LayoutDirection::INHERIT);
  DALI_TEST_EQUALS(actor.GetLayoutDirection(), LayoutDirection::INHERIT, TEST_LOCATION);
  DALI_TEST_EQUALS(layer.GetLayoutDirection(), LayoutDirection::INHERIT, TEST_LOCATION);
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

  // Without Core nothing applies a default layout direction: the root layer keeps the direction it had, and returns it
  rootLayer.SetLayoutDirection(LayoutDirection::INHERIT);
  DALI_TEST_EQUALS(rootLayer.GetLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  DALI_TEST_EQUALS(rootLayer.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);

  rootLayer.Reset();
  END_TEST;
}
~~~~
<!-- END core-utc-file -->

The block was aligned by hand in the style that clang-format gave the phase-2 file. If `git clang-format` moves
white space, its output wins (section 11.3); that is not a deviation from the plan.

### 7.3 Why each case should pass (traced against the code after the edits; not run)

Harness facts are those of `phase2-plan.md` 6.1 (unchanged helpers, `TestApplication::GetCore()`, extra scenes,
`DALI_LOG_ERROR` only prints: `automated-tests/src/dali/dali-test-suite-utils/test-application.cpp:122-144`). The
functor shapes are the proven ones: `(Actor, LayoutDirection::Type)` (phase-2 file) and
`(Handle&, Property::Index, Property::Value)` (`automated-tests/src/dali/utc-Dali-Actor.cpp:72-91`, `:18117`).

| Case | Trace |
|---|---|
| `...P` | New root layers: bit set, LTR; getter returns the direction for a root (e1). `SetDefault(RTL)`: both follow and differ -> walk; the set child stops the walk below it (F5). Property and current-value getters end in e1 (F2). The bit is untouched, so the legacy flag is true. |
| `...ExplicitRootLayerP` | `SetLayoutDirection(LTR)` on a following LTR root: e6 compares `INHERIT` with LTR -> `Actor::SetLayoutDirection` clears the bit (F3). `ApplyDefaultLayoutDirection` returns at its first test. |
| `...LegacyPropertiesP` | Legacy direction clears the bit (F3). `INHERIT_LEGACY = true` sets the bit and, with e4, does nothing else for a root. `SetDefault(RTL)` again is not cut short (e7): the root follows and differs -> RTL. `INHERIT_LEGACY = false` clears the bit. |
| `...RootLayerLanguageP` | Nothing in the change reads a language. |
| `...SignalP` | Walk order root, then child (F5). Second call with the same value: the directions are equal, no walk (e5). |
| `...PropertySetSignalP` | First call: walk records the root and the child, then PSS with INTEGER RTL and `directionCount` 2. The app-set root returns at the first test of e5. The child is never notified: only the root is passed to the function. Second call: equal -> no walk, PSS again. Third call: walk (two more direction records), PSS with LTR. |
| `...InheritN` | The validation returns before the store and the loop (e7). |
| `...NewSceneP`, `...BeforeSceneP` | `Layer::NewRoot` assigns the stored value (F8); getter returns it (e1). |
| `...CallbackP` | As in phase 2 (its plan 6.4, its review 3.4), with e6 making the callback's `SetLayoutDirection(LTR)` on the following LTR second root a real set. The new scene's root starts with RTL (stored before the loop). |
| `...SetInCallbackP` | Walk: root RTL, camera RTL, child RTL -> child's callback sets the root to RTL: e6 sees `INHERIT` vs RTL -> bit cleared, a walk that changes nothing (no nested emission), PSS record 1. Back in e5: bit cleared -> no second PSS. Next call: not following -> untouched. |
| `...NestedCallP` | Outer call RTL: first root walks, its PSS runs the callback -> nested call LTR: first root walks back to LTR and its PSS is a nested emission, dropped (F9); second root is still LTR -> no walk, PSS record 1 (LTR). Outer loop, second root: the argument is read from the table again -> LTR, no walk, PSS record 2 (LTR). Last call RTL: the callback returns at once; both roots RTL. |
| `UtcDaliActorGetLayoutDirectionRootLayerP` | `INHERIT` on a following root: e6 sees equal values, nothing. String values go through `EnumStringToInteger` with the table that contains all three names (`actor-property-handler.cpp:98-102`; string use: `utc-Dali-Actor.cpp:11546`). `INHERIT` after RTL: bit set, direction kept (e4). `Layer::New()` is not a root layer (`mIsRoot` only for `ROOT_LAYER`, F1). |
| `...InheritRootLayerP` | `SetLayoutDirection(INHERIT)` on the app-set RTL root: bit set, no walk (e4), PSS with `INHERIT` from `Object::SetProperty`. `SetDefault(LTR)` with the unchanged default: follows and differs -> walk (root, child), PSS with LTR. |
| `...InheritWithoutParentP` | Not root layers: e1 and e4 leave them as in the baseline; they are in no scene, so no call reaches them. |
| `...AfterCoreDestroyedP` | `Object::SetProperty` of a default property and e4 use no Core; e1 returns the kept direction. |

First-run risk, in this order: `...NestedCallP` (a dropped nested emission prints one error line; traced above),
`...SetInCallbackP` (re-entrant set during the walk; chosen so that the nested walk changes nothing), `...CallbackP`
(unchanged from phase 2, never run either).

### 7.4 Coverage of the added lines (CI gate: 90 % of the diff lines)

Executable lines that the final change adds or changes against `e920b0755`, and the cases that reach them:

| Lines | Reached by |
|---|---|
| `Integration::Core::SetDefaultLayoutDirection` forward (`core.cpp`) | every case that calls the API |
| `Internal::Core::SetDefaultLayoutDirection`: validation return | `...InheritN`, internal table case |
| the same: store, copy, loop | every case that calls the API |
| `Actor::ApplyDefaultLayoutDirection`: first return | `...ExplicitRootLayerP` |
| the same: walk | `...P` |
| the same: check after the walk false | `...SetInCallbackP` (no line depends on it; pinned behaviour) |
| the same: `OnPropertySet`, `Empty()` true | `...P` (no connection) |
| the same: handle and `Emit` | `...PropertySetSignalP` |
| `Actor::GetLayoutDirection()` inline line | every getter call |
| setter line of e6 | every `SetLayoutDirection` / `SetProperty(LAYOUT_DIRECTION)` in the suite |
| `ActorLanguageTable` setter and getter, `Layer::NewRoot` assignment | every case |

No added line is unreachable, so no `LCOV_EXCL` marker is needed.

## 8. Documents

### 8.1 Core docs

Integration, internal and public doc text is in e1, e2, e3, e8, e9 and e10 to e15; the public delta is the table
at the end of 5.8. The public sentences still say only "the platform sets it", never the adaptor.

### 8.2 Adaptor docs

None to change (1.3).

### 8.3 Design document: patch file only, NOT applied

`[D]` currently holds the phase-2 text (330 lines, sha256
`d8ce62e9e3b26ea6b2704b319c4474840c7bb65d6dc75ba8786977909e85c666`). The script below writes an edited COPY; the
Implementer turns the difference into `/home/jae/ai/locale-impl/phase2b-design-doc.diff` (section 12, step 8).
Korean, conclusions only. 16 lines are replaced; no line is added or removed.

| Line | Section | Change |
|---|---|---|
| 18 | 1장 목표 | "지정하지 않은 root layer(INHERIT)" becomes "지정하지 않았거나 INHERIT를 다시 지정한 root layer" |
| 45, 46 | 2장 규칙 | root layer follows the default; getter returns the real direction; the default is applied and notified at every set |
| 106 | 3장 API | four public doc places instead of six, and what they say |
| 129, 130 | 4장 diagram | `[변경] GetLayoutDirection()`, `[신규] ApplyDefaultLayoutDirection(direction)` replace `[변경] SetInheritLayoutDirectionEnabled`, `[신규] InheritDefaultLayoutDirection()` |
| 177 | 4장 table | core applies and notifies |
| 250 | 5.2 diagram | the core step also sends `PropertySetSignal` |
| 289 to 293 | 5.4 | five bullets rewritten |
| 305 | 6장 9번 | the core rule |
| 320, 321 | 8장 | the two "동작이 바뀌는 것" entries |

When the patch is applied later: re-render `internal-structure` and `app-locale-change` (recipe of
`phase2-plan.md` 10.5), regenerate the two Confluence copies (`phase2-plan.md` 7.3), and upload two PNGs again.
The label of the 3장 diagram (`[D]:77`) stays true and is not edited.

<!-- BEGIN design-script -->
~~~~python
"""Writes a copy of the design document with the phase-2b edits. The original is not modified.

usage: design_edit.py <locale-subtree-design.md> <output copy>
"""
import hashlib
import sys

source, output = sys.argv[1], sys.argv[2]
assert source != output, "write to a copy"
data = open(source, "rb").read()
assert hashlib.sha256(data).hexdigest() == "d8ce62e9e3b26ea6b2704b319c4474840c7bb65d6dc75ba8786977909e85c666", "the design document has changed"
lines = data.decode("utf-8").split("\n")

edits = {}


def edit(number, expect, text):
    assert expect in lines[number - 1], (number, expect)
    assert number not in edits, number
    edits[number] = text


# ---- 1장 목표
edit(18, 'root layer(`LayoutDirection::INHERIT`)',
     '- root layer의 배치 방향은 앱이 `LEFT_TO_RIGHT`나 `RIGHT_TO_LEFT`를 지정하면 그 값이 유지됩니다. 지정하지 않았거나 `LayoutDirection::INHERIT`를 다시 지정한 root layer는 default layout direction(adaptor가 설정하는 애플리케이션 locale의 방향)을 따릅니다. root layer에 language가 있는지와는 관계없습니다.')

# ---- 2장 규칙
edit(45, '`SetLayoutDirection()`',
     '| 배치 방향 | language와 관계없습니다. 앱이 `SetLayoutDirection()`으로 지정합니다. root layer는 부모가 없으므로 default layout direction을 따르고, 앱이 `LEFT_TO_RIGHT`나 `RIGHT_TO_LEFT`를 지정하면 그 값을 유지합니다. root layer의 `GetLayoutDirection()`은 `INHERIT`가 아니라 실제 방향을 돌려줍니다(5.4) |')
edit(46, '| default layout direction | `LayoutDirection::INHERIT`',
     '| default layout direction | 앱이 `LEFT_TO_RIGHT`나 `RIGHT_TO_LEFT`를 지정하지 않은 root layer가 따르는 방향으로, `Integration::Core::SetDefaultLayoutDirection()`으로 설정합니다. 설정할 때마다(값이 같아도) 그 root layer에 적용하고, `LAYOUT_DIRECTION` property를 set할 때와 같이 알립니다. 처음 설정되기 전에는 `LEFT_TO_RIGHT`입니다. adaptor는 시작할 때와 애플리케이션 locale이 바뀔 때 이 값을 애플리케이션 locale의 방향으로 설정합니다(`LocaleContext::GetDirection()`과 같은 판단). language와는 관계없습니다 |')

# ---- 3장 API
edit(106, '`GetEffectiveLayoutDirection()`, `LayoutDirectionChangedSignal()`)',
     '- 방향 관련 공개 문서(`LayoutDirection::INHERIT`, `Actor::Property::LAYOUT_DIRECTION`, `SetLayoutDirection()`, `GetLayoutDirection()`)에는 root layer가 default layout direction을 따른다는 것, `LEFT_TO_RIGHT`나 `RIGHT_TO_LEFT`를 지정하면 그 값이 유지된다는 것, root layer의 getter는 `INHERIT`를 돌려주지 않는다는 것만 더합니다. 누가 어떤 값으로 설정하는지는 adaptor가 정하는 내용이므로 core 문서에는 "platform이 설정한다"고만 적습니다.')

# ---- 4장 구조
edit(129, 'SetInheritLayoutDirectionEnabled(bool enabled) void',
     '    +[변경] GetLayoutDirection() LayoutDirection::Type')
edit(130, 'InheritDefaultLayoutDirection() void',
     '    +[신규] ApplyDefaultLayoutDirection(direction) void')
edit(177, '| dali-core |',
     '| dali-core | 명시 language와 default language 저장, effective 계산, actor별 변경 signal과 마지막으로 알린 값. language 문자열의 뜻은 모릅니다. default layout direction 저장과, 방향을 지정하지 않은 root layer에 적용하고 알리기 |')

# ---- 5.2 default language 변경
edit(250, 'Table->>Table:',
     '  Table->>Table: [변경] core가 방향을 지정하지 않은 root layer와 그 방향을 물려받는 actor만 갱신, 그 root layer에 PropertySetSignal(language와 관계없음)')

# ---- 5.4 윈도우와 root layer
edit(289, '`Integration::Core::SetDefaultLayoutDirection()`',
     '- root layer의 방향: root layer는 부모가 없으므로 core의 default layout direction을 따릅니다. adaptor는 시작할 때와 애플리케이션 locale이 바뀔 때 `Integration::Core::SetDefaultLayoutDirection()`으로 애플리케이션 locale의 방향을 설정하고(`LocaleContext::GetDirection()`과 같은 판단), root layer에 직접 쓰지 않습니다. core는 호출마다 값을 따르는 root layer에 방향을 적용하고, `LAYOUT_DIRECTION` property를 set할 때와 같이 `PropertySetSignal`을 보냅니다. root layer의 language와는 관계없습니다.')
edit(290, '(`AddWindow`)',
     '- 새 윈도우의 root layer는 처음부터 default layout direction을 쓰고 이후의 설정을 따릅니다. 그래서 윈도우를 추가할 때(`AddWindow`) adaptor가 따로 쓰지 않습니다.')
edit(291, '`LEFT_TO_RIGHT`',
     '- 앱이 root layer에 `LEFT_TO_RIGHT`나 `RIGHT_TO_LEFT`를 지정하면 그 값이 유지되고, 애플리케이션 locale이 바뀌어도 덮어쓰지 않으며 알림도 보내지 않습니다. `LayoutDirection::INHERIT`를 다시 지정하면 방향은 그대로 두고, adaptor가 default layout direction을 다음에 설정할 때부터(값이 같아도) 다시 따릅니다. 지금 방향과 같은 값을 지정해도 지정한 값이 되어 이후의 설정을 따르지 않습니다.')
edit(292, '- default layout direction',
     '- default layout direction이 설정될 때 core는 방향을 직접 지정한 root layer와 자손, 그리고 그 아래를 건드리지 않습니다.')
edit(293, '`GetLayoutDirection()`',
     '- root layer의 `GetLayoutDirection()`과 `LAYOUT_DIRECTION` property는 `LayoutDirection::INHERIT`를 돌려주지 않고 늘 실제 방향(`LEFT_TO_RIGHT` 또는 `RIGHT_TO_LEFT`)을 돌려줍니다. default layout direction을 따르는 중인지는 기존 `INHERIT_LAYOUT_DIRECTION_LEGACY` property로만 보입니다.')

# ---- 6장 core 규칙
edit(305, '9. **',
     '9. **방향:** language는 `LAYOUT_DIRECTION`에 영향을 주지 않습니다. core는 default layout direction 값 하나를 저장하고, 처음 값은 `LEFT_TO_RIGHT`입니다. `Integration::Core::SetDefaultLayoutDirection()`은 값을 저장하고, 호출마다(값이 같아도) 모든 Scene의 root layer 중 값을 따르는 것(`mInheritLayoutDirection`이 켜진 것)에 적용합니다. 방향이 다르면 기존 방향 전파(`ActorParentImpl::InheritLayoutDirectionRecursively`)를 하고, 그 뒤 `LAYOUT_DIRECTION` property를 set할 때와 같이 `OnPropertySet()`과 `PropertySetSignal`로 알립니다. `SetProperty()`를 거치지 않으므로 root layer는 계속 값을 따릅니다. 전파는 방향을 직접 지정한 actor(`mInheritLayoutDirection`이 꺼진 actor)에서 멈추고, 방향을 지정한 root layer에는 전파도 알림도 하지 않습니다. 방향이 바뀐 actor에는 기존처럼 `LayoutDirectionChangedSignal`을 보내고 layout을 다시 계산합니다. root layer의 `GetLayoutDirection()`은 `INHERIT` 대신 실제 방향을 돌려주고, `LAYOUT_DIRECTION` setter는 내부 지정 상태와 비교하므로 지금 방향과 같은 값도 지정으로 받습니다. 새 root layer는 default layout direction으로 시작하고, `INHERIT`를 다시 지정한 root layer는 방향을 유지하다가 다음 호출 때 값을 받습니다. root layer가 아닌 부모 없는 actor는 지금처럼 가지고 있던 방향을 유지합니다. `LEFT_TO_RIGHT`와 `RIGHT_TO_LEFT`가 아닌 값은 무시합니다. 앱이 지정했는지는 기존 `mInheritLayoutDirection` bit가 나타내므로 actor에 새 상태를 두지 않습니다. 처리기가 Scene을 만들거나 해제할 수 있으므로 Scene 목록의 사본을 돕니다.')

# ---- 8장 비용과 호환성
edit(320, '`LayoutDirection::INHERIT`',
     '  - 앱이 root layer에 지정한 배치 방향(`LEFT_TO_RIGHT`, `RIGHT_TO_LEFT`)은 애플리케이션 locale이 바뀌어도 유지되고, 그 root layer에는 locale 변경에 따른 `PropertySetSignal`이 가지 않습니다. `LayoutDirection::INHERIT`를 다시 지정한 root layer는 지금처럼 다음 locale 변경 때부터 그 방향을 따릅니다.')
edit(321, '`GetEffectiveLayoutDirection()`',
     '  - root layer의 `GetLayoutDirection()`과 `LAYOUT_DIRECTION` property는 `LayoutDirection::INHERIT`를 돌려주지 않습니다. adaptor가 방향을 설정하기 전의 root layer와 `INHERIT`를 지정한 root layer도 실제 방향을 돌려줍니다. default layout direction을 따르는 root layer의 `INHERIT_LAYOUT_DIRECTION_LEGACY`는 true입니다. `GetEffectiveLayoutDirection()`의 값은 지금과 같습니다.')

for number, text in edits.items():
    lines[number - 1] = text
open(output, "w", encoding="utf-8").write("\n".join(lines))
print("edits", len(edits), "lines", len(lines) - 1)
~~~~
<!-- END design-script -->

Expected output: `edits 16 lines 330`.

### 8.4 PR texts, v2 (the phase-2 texts stay as they are)

`/home/jae/ai/pr-default-layout-direction-core-v2.md` (Summary 7 lines, Changes 8 lines, Examples):

<!-- BEGIN pr-core-v2 -->
~~~~markdown
### Summary
- 앱이 root layer에 지정한 배치 방향을 시스템 언어가 바뀔 때 덮어쓰지 않게 하려고, Core에 default layout direction을 두고 `Integration::Core::SetDefaultLayoutDirection()`으로 설정합니다.
- `LEFT_TO_RIGHT`나 `RIGHT_TO_LEFT`를 지정하지 않은 root layer는 호출마다(값이 같아도) 이 값을 받습니다. 방향이 바뀐 actor에 `LayoutDirectionChangedSignal()`이 가고, 그 root layer에는 `LAYOUT_DIRECTION` property를 set할 때와 같이 `PropertySetSignal()`이 갑니다.
- `LEFT_TO_RIGHT`나 `RIGHT_TO_LEFT`를 지정한 root layer와 그 아래는 바뀌지 않고 알림도 받지 않습니다. 지금 방향과 같은 값을 지정해도 지정한 것이 됩니다.
- root layer의 `GetLayoutDirection()`과 `LAYOUT_DIRECTION` property는 `INHERIT` 대신 실제 방향을 돌려줍니다. 값을 따르는 중인지는 기존 `mInheritLayoutDirection` bit가 나타내고, `INHERIT_LAYOUT_DIRECTION_LEGACY`로만 보입니다.
- root layer에 `INHERIT`를 지정하면 방향은 그대로이고, 다음 `SetDefaultLayoutDirection()` 호출부터 다시 따릅니다.
- 새 Scene의 root layer는 default layout direction으로 시작합니다(설정 전 `LEFT_TO_RIGHT`). language는 방향을 정하지 않습니다.
- dali-adaptor "Use the default layout direction of Core for root layers"가 이 API를 씁니다.

### Changes
- `Integration::Core::SetDefaultLayoutDirection(LayoutDirection::Type)` 추가(비가상). `LEFT_TO_RIGHT`, `RIGHT_TO_LEFT`가 아닌 값은 무시합니다.
- `Internal::ActorLanguageTable`: default layout direction 값 하나와 접근 함수 추가.
- `Internal::Core::SetDefaultLayoutDirection()`: 값을 저장하고, 호출마다 Scene 목록의 사본을 돌며 각 root layer에 `Actor::ApplyDefaultLayoutDirection()`을 부릅니다.
- `Internal::Actor::ApplyDefaultLayoutDirection()` 추가: 값을 따르는 root layer만, 방향이 다르면 기존 전파(`InheritLayoutDirectionRecursively`)를 한 뒤 `OnPropertySet()`과 `PropertySetSignal`로 알립니다. `SetProperty()`를 거치지 않아 "지정함"으로 바뀌지 않습니다.
- `Internal::Actor::GetLayoutDirection()`: root layer는 `INHERIT` 대신 `mLayoutDirection`을 돌려줍니다. `LAYOUT_DIRECTION` setter는 getter가 아니라 내부 지정 상태와 비교합니다.
- `Layer::NewRoot()`: 새 root layer가 default layout direction으로 시작합니다.
- 공개 문서: `LayoutDirection::INHERIT`, `Actor::Property::LAYOUT_DIRECTION`, `SetLayoutDirection()`, `GetLayoutDirection()`에 root layer 문장을 더했습니다. 공개 API와 `@SINCE`는 그대로입니다.
- UTC: `utc-Dali-DefaultLayoutDirection.cpp` 16개 추가, `utc-Dali-Internal-ActorLanguageTable.cpp`에 1개 추가.

### Examples
```cpp
// Application: keep this window left-to-right whatever the system language is.
window.GetRootLayer().SetLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);

// Application: follow the system language again, from its next change.
window.GetRootLayer().SetLayoutDirection(LayoutDirection::INHERIT);

// Platform (dali-adaptor): at start and when the application locale changes.
core.SetDefaultLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
```

🤖 Generated with [Claude Code](https://claude.com/claude-code)
~~~~
<!-- END pr-core-v2 -->

`/home/jae/ai/pr-default-layout-direction-adaptor-v2.md` (Summary 6 lines, Changes 4 lines):

<!-- BEGIN pr-adaptor-v2 -->
~~~~markdown
### Summary
- 앱이 root layer에 직접 지정한 배치 방향(`LEFT_TO_RIGHT`, `RIGHT_TO_LEFT`)을 시스템 언어가 바뀔 때 adaptor가 덮어쓰지 않게 합니다. root layer에 language가 있는지와는 관계없습니다.
- adaptor는 root layer마다 `LAYOUT_DIRECTION`을 쓰는 대신, 애플리케이션 locale의 방향을 Core의 default layout direction으로 설정합니다. 앱이 방향을 지정하지 않았거나 `LayoutDirection::INHERIT`를 다시 지정한 root layer는 시작할 때와 locale이 바뀔 때마다 이 방향을 받습니다.
- 그런 root layer에서 보이는 동작은 지금과 같습니다. `GetLayoutDirection()`과 `LAYOUT_DIRECTION` property는 `LEFT_TO_RIGHT`나 `RIGHT_TO_LEFT`를 돌려주고, 설정할 때마다 `PropertySetSignal()`이, 방향이 바뀌면 `LayoutDirectionChangedSignal()`이 옵니다. 다른 점은 `INHERIT_LAYOUT_DIRECTION_LEGACY`가 true로 남는 것과, `INHERIT`를 지정한 뒤에도 getter가 실제 방향을 돌려주는 것입니다.
- 앱이 방향을 지정한 root layer는 방향이 유지되고, locale 변경에 따른 알림도 받지 않습니다.
- dali-core "Add default layout direction for root layers"의 `Integration::Core::SetDefaultLayoutDirection()`을 씁니다. core change가 먼저 머지되어야 합니다.
- "Support actor language in the adaptor" 위에 올린 change입니다.

### Changes
- `Adaptor::SetRootLayoutDirection()`: 모든 윈도우의 root layer에 `LAYOUT_DIRECTION`을 쓰던 것을 `mCore->SetDefaultLayoutDirection()` 호출로 바꿨습니다. 부르는 곳(`Adaptor::Start()`의 `SetupSystemInformation()`, `UpdateLocale()`)과 방향 판단(`Locale::GetDirection()`)은 그대로입니다.
- `Adaptor::AddWindow()`: 새 윈도우의 root layer에 방향을 쓰지 않습니다. 새 Scene의 root layer는 Core의 default layout direction으로 시작합니다.
- `mRootLayoutDirection` 멤버를 지웠습니다. 값은 Core가 가집니다.
- UTC는 더하지 않았습니다. adaptor UTC는 실제 `Adaptor`를 만들지 않아 이 경로를 실행할 수 없고, 동작은 dali-core UTC가 확인합니다.

🤖 Generated with [Claude Code](https://claude.com/claude-code)
~~~~
<!-- END pr-adaptor-v2 -->

### 8.5 Commit messages (nothing is committed before the user approves)

All three drafts are English, 8 lines including trailers, and no line is longer than 80 columns (the longest body
lines are 77, 76 and 77 columns; counted with `awk '{ print length($0) }'`).

dali-adaptor, branch `UseDefaultLayoutDirection2`: replaces the message of `56364e3be` with `git commit --amend`
(no content change). The old body says "no PropertySetSignal" and "GetLayoutDirection() may now be INHERIT", which
is wrong for 2b. Trailer and `Change-Id` are kept as the brief asks.

<!-- BEGIN commit-adaptor -->
~~~~text
Use the default layout direction of Core for root layers

Pass the locale's direction to Core::SetDefaultLayoutDirection() instead of
setting LAYOUT_DIRECTION on every root layer: a direction the application set
on a root layer stays, and Core notifies the other root layers as before.

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
Change-Id: I2f25ae6edc829b30b802ea7db344963068e05c48
~~~~
<!-- END commit-adaptor -->

dali-core, branch `AddDefaultLayoutDirection2`: the delta commit on top of `7b5d8c184`. 7 lines here; the
`commit-msg` hook of dali-core (`.git/hooks/commit-msg`) appends the `Change-Id`, which makes 8.

<!-- BEGIN commit-core-delta -->
~~~~text
Report LTR or RTL as the layout direction of root layers

A root layer that follows the default layout direction returns the direction
it uses instead of INHERIT, and every SetDefaultLayoutDirection() call emits
PropertySetSignal on it. Set to INHERIT, it follows from the next call.

Co-Authored-By: Claude Fable 5.2 <noreply@anthropic.com>
~~~~
<!-- END commit-core-delta -->

The trailer of this NEW commit follows the attribution rule given to this session (`Claude Fable 5.2`). The two
existing commits carry `Claude Opus 5.5` by the main session's decision for phase 2; whoever commits decides
(open question Q2).

Should it be squashed? Recommendation: keep the delta as its own commit on `AddDefaultLayoutDirection2` while the
user compares phase 2 and 2b (the commit is exactly the 2b delta, and review changes as separate commits are this
user's habit), and squash it into the first commit before anything is pushed, if 2b is chosen. Reasons: `7b5d8c184`
alone documents and tests behaviour that the delta reverses (a root getter that returns `INHERIT`, the immediate
pull, no `PropertySetSignal`), so two pushed changes would make reviewers read public doc sentences that the next
change rewrites; and the adaptor change, one commit with one `Change-Id`, expects the 2b behaviour. The squashed
commit keeps the `Change-Id` of `7b5d8c184` and needs this message:

<!-- BEGIN commit-core-squashed -->
~~~~text
Add default layout direction for root layers

Integration::Core::SetDefaultLayoutDirection() sets the direction of the root
layers on which neither LTR nor RTL has been set, and notifies them as a set
of LAYOUT_DIRECTION does. Their GetLayoutDirection() never returns INHERIT.

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
Change-Id: I20ff75ff4902ffadf97f8877c8ef48bad580460a
~~~~
<!-- END commit-core-squashed -->

## 9. Invariants, decisions and alternatives

### 9.1 Invariants and prior decisions

| # | Invariant | Satisfied |
|---|---|---|
| I1 | Requirement: a root layer never set to LTR/RTL, or set to `INHERIT`, follows the system direction at every system locale change | yes: such a root layer has the bit set and `ApplyDefaultLayoutDirection()` applies every call to it (e5, e7); `INHERIT` sets the bit (e4, F3) |
| I2 | Requirement: an app-set LTR/RTL is never overwritten | yes: first test of e5; e6 makes every LTR/RTL set clear the bit, also a set of the value the getter returns |
| I3 | Requested getter: `GetLayoutDirection()` and the `LAYOUT_DIRECTION` getter of a root layer return LTR or RTL | yes: e1, all read paths (F2). Existing exception outside the scope: the legacy direction setter stores `INHERIT` as a direction (section 4, last paragraph) |
| I4 | Parity: apart from I1 to I3 only the legacy inherit flag may differ from the baseline | yes: section 3. Rows B2/B7 (no PSS on an app-set root), F2 and F3 are part of I2; B4 is not observable; F1 is safer |
| I5 | Property-set rule: where the baseline set `LAYOUT_DIRECTION` keep it, where it did not, add none | yes: public `Actor::SetLayoutDirection()` still goes through `SetProperty` (F3, untouched); the system updates at `Start` and `UpdateLocale` keep their notification on every root layer they still update (e5); nothing is notified where the baseline did not write (no pull and no notification when `INHERIT` is set, e4; a new root layer is assigned silently where the old `AddWindow` write could not be observed) |
| I6 | "Set by the application" = the existing `mInheritLayoutDirection`; no new per-actor or per-root state | yes: no data member is added |
| I7 | No friend class, no new virtual function, ABI-safe non-virtual additions only | yes: one public non-virtual member of `Internal::Actor` is replaced by another; `Integration::Core` is as in phase 2 |
| I8 | A language never decides a direction | yes: nothing in the change reads a language; `...RootLayerLanguageP` stays |
| I9 | Phase 2 design step 5 (a root layer set back to `INHERIT` takes the default at once) | REVERSED on purpose (e4), as the brief says: required by I4 (rows C4, D2, E1). Consequence C-2 |
| I10 | Phase 2 decision D5 (early return on an unchanged value) | REVERSED on purpose (e7): required by I4 (rows B1, B6, B8). Cost stays O(root layers) through R-2 |
| I11 | Phase 2 decision D3 (the stored value is read for each root layer) | kept (R-1), now pinned by `...NestedCallP` |
| I12 | One stored value in `ActorLanguageTable`; API name and signature; `Layer::NewRoot` assignment | kept unchanged |
| I13 | dali-adaptor code unchanged from `56364e3be` | yes |
| I14 | No dali-ui change, no text / Label change | yes |
| I15 | New branches; phase-2 branches untouched; `build/scripts/dali_env`, `AddTranslationApi`, `AddActorLanguage` untouched | yes: section 12 |
| I16 | No build, no UTC run, no commit before approval | yes |
| I17 | Commit messages at most 8 lines and 80 columns, English; PR sections at most 10 lines, Korean; design document conclusions only and not applied | yes: 8.3 to 8.5 |
| I18 | CI patch coverage of at least 90 % | yes by trace: 7.4 |

### 9.2 Decision points

Every chosen option satisfies I1 to I18.

| Decision | Options | Choice and reason |
|---|---|---|
| How a system update notifies a following root layer | (a) `OnPropertySet` + `PropertySetSignal` from an `Actor` member, without `SetProperty`; (b) call `SetProperty` and set the bit again afterwards; (c) keep the property write in the adaptor through a new "system write" API | (a). (b) cannot tell a set made by a callback during the call from its own write, so it would re-enable following after the application pinned the direction (against I2), and its walk runs on every call (cost). (c) adds an API and a second write path (rejected in `phase2-plan.md` 8.3). |
| Where the notification code lives | (a) `Internal::Actor` member; (b) helper in `Internal::Object` shared with `Object::SetProperty`; (c) `Internal::Core` | (a). (c) cannot call the protected `OnPropertySet` without a friend (I7). (b) rewrites the tail of `Object::SetProperty`, a hot path used by every object, to save five lines. |
| Name and shape of the `Actor` member | (a) `ApplyDefaultLayoutDirection(direction)`; (b) keep `InheritDefaultLayoutDirection()` and read the table inside | (a), R-1: one caller, no unreachable null check, same per-root read. |
| Walk on an unchanged root layer | (a) skip; (b) always walk | (a), R-2: required for O(root layers); equal to the baseline. |
| Getter | (a) change `Internal::Actor::GetLayoutDirection()` and the setter comparison; (b) leave the internal getter and patch the public getter and the property getter | (a): one line each; (b) needs two getter patches and keeps an internal getter that disagrees with the public one. |
| Public docs of `GetEffectiveLayoutDirection()` and `LayoutDirectionChangedSignal()` | (a) baseline text; (b) keep reworded root layer sentences | (a), R-4: the baseline sentences are true again. |
| A scene discarded by a callback | (a) still visited (phase 2); (b) skip scenes that left `mScenes` | (a): not part of this change; noted in section 6. |
| Tests for re-entrancy | (a) add `...SetInCallbackP` and `...NestedCallP`; (b) leave untested | (a): both pin a deliberate line of e5 / e7. |

### 9.3 Alternatives to the design as a whole (recorded, not proposed)

- A separate per-root "follows the system" flag would keep the legacy inherit flag as in the baseline, but adds
  per-root state (against I6); the user accepted the legacy flag difference.
- Keeping phase 2's immediate pull would make `INHERIT` take effect at once (no C-2), at the price of three
  observable differences from the baseline (rows C4, D2, E1). Open question Q1.

## 10. Risks

- K1 Nothing was compiled, formatted or run by the Architect. The Implementer's checks are syntax-only; runtime
  behaviour stays unverified until the user allows a build and a UTC run (both repositories need the core rebuilt
  into the private prefix first, `phase2-impl.md` N1).
- K2 Consequences C-1 to C-4 of section 4.
- K3 Re-entrancy hazards of the existing walk are unchanged (section 6).
- K4 Public doc sentences (four places) need the core owner's approval; a rejection affects doc lines only.
- K5 Merge order: core first. Unlike phase 2, the 2b core with the OLD adaptor behaves like the baseline (the old
  adaptor's `SetProperty` write still clears the bit, e6 compares `INHERIT` with the value), except for the getter
  of a root layer that nobody has written. The new adaptor needs the new core symbol at build and load time.
- K6 `Text::LayoutDirectionMode::LOCALE` text keeps following an app-set root direction for as long as it is set
  (`phase2-review.md` N1); unchanged by 2b, text is not touched.
- K7 The hand-aligned UTC block may be re-aligned by clang-format (11.3).

## 11. Verification recipe for the Implementer

No build and no UTC run. Run the commands with `bash -c '...'` or from a bash script (zsh does not word-split the
flag variables).

### 11.1 Core, single TU, `-fsyntax-only` with the real flags

```bash
bash -c '
cd /home/jae/dali/dali-core
F=/home/jae/dali/lang-build/core/CMakeFiles/dali3-core.dir/flags.make
get() { sed -n "s/^$1 = //p" "$F" | sed "s#/home/jae/dali/dali-core-language#/home/jae/dali/dali-core#g"; }
DEFS=$(get CXX_DEFINES); INCS=$(get CXX_INCLUDES); FLAGS=$(get CXX_FLAGS)
for tu in dali/internal/event/actors/actor-impl.cpp dali/internal/event/actors/actor-property-handler.cpp \
          dali/internal/common/core-impl.cpp dali/integration-api/core.cpp \
          dali/internal/event/actors/layer-impl.cpp dali/internal/event/actors/actor-parent-impl.cpp \
          dali/internal/event/actors/actor-language-table.cpp dali/internal/event/common/scene-impl.cpp \
          dali/internal/event/common/thread-local-storage.cpp dali/public-api/actors/actor.cpp; do
  eval g++ $DEFS $INCS $FLAGS -fsyntax-only $tu && echo "OK   $tu" || echo "FAIL $tu"
done'
```

Expected: ten `OK` lines and no compiler output. The flags include `-Werror -Wall -Wextra -Werror=shadow
-Wold-style-cast` (`flags.make`, read in this session). The first three TUs contain the changed code; the others
include the changed headers.

### 11.2 UTC files (as `phase2-plan.md` 10.3)

```bash
bash -c '
C=/home/jae/dali/dali-core; T=$C/automated-tests/src; P=/home/jae/dali/lang-env/opt/include/dali3
g++ -std=gnu++17 -O0 -Wall -Werror -Wno-unused-result -I$T/common -I$C -I$T/dali -I$P -I$T/dali/dali-test-suite-utils \
    -fsyntax-only $T/dali/utc-Dali-DefaultLayoutDirection.cpp && echo "OK   utc-Dali-DefaultLayoutDirection.cpp"
g++ -std=gnu++17 -O0 -Wall -Werror -Wno-unused-result -I$T/common -I$C -I$T/dali-internal -I$P -I$T/dali/dali-test-suite-utils -I$T/dali-devel \
    -fsyntax-only $T/dali-internal/utc-Dali-Internal-ActorLanguageTable.cpp && echo "OK   utc-Dali-Internal-ActorLanguageTable.cpp"'
```

The repository root is before the installed directory, so `<dali/...>` resolves to the edited source tree.
The second file is unchanged; it is compiled because it includes the changed headers.

### 11.3 Formatting and scope

```bash
cd /home/jae/dali/dali-core
git clang-format --diff          # all modified tracked files; the UTC file is tracked on this branch
git diff --check
git status --short               # exactly the 9 files of 1.2 as " M", nothing else, nothing staged
git diff --cached --stat         # empty
git diff --quiet HEAD -- build/scripts/dali_env; echo $?     # 0
automated-tests/scripts/retriever.sh automated-tests/src/dali | grep -c DefaultLayoutDirection   # read-only listing
```

If `git clang-format --diff` prints a diff, run `git clang-format` (it rewrites only the changed lines), re-run
11.1 and 11.2, and list the changes in the report: white space chosen by clang-format is not a deviation.
`grep -c "^int Utc" automated-tests/src/dali/utc-Dali-DefaultLayoutDirection.cpp` must print 16.

Two checks against the baseline, which show that 2b took back what it says:

```bash
git diff e920b0755 -- dali/internal/event/actors/actor-impl.cpp | grep -c "SetInheritLayoutDirectionEnabled"   # 0: the function equals the baseline
git diff e920b0755 --stat -- dali/public-api      # actor.h and actor-enumerations.h only
```

### 11.4 Adaptor

No file changes, so `git status --short` is empty on `UseDefaultLayoutDirection2` and
`git rev-parse HEAD` is `56364e3bec0f70a8db674cfdde2881273629bbde`. Optional: the adaptor syntax check of
`phase2-plan.md` 10.2 against the edited core headers (the integration API is unchanged, so it must still pass).

### 11.5 When the user allows a build and a run (not in this job)

`tct-dali-core`: the 16 cases of the file, the existing layout direction cases of `utc-Dali-Actor.cpp`, the
`utc-Dali-ActorLanguage.cpp` and `utc-Dali-Scene.cpp` cases. `tct-dali-internal-core`: the
`UtcDaliInternalActorLanguageTable*` cases. On screen with the rebuilt adaptor: start in a right-to-left locale;
change the language with a root layer the application set (kept); set `INHERIT` and change the language again
(follows).

## 12. Steps for the Implementer

Do not build, do not run UTCs, do not commit, do not stage, do not push. Do not touch dali-ui, the branches
`AddDefaultLayoutDirection`, `UseDefaultLayoutDirection`, `AddActorLanguage`, `AddTranslationApi`, local
`devel/master`, or `build/scripts/dali_env`. Do not apply anything to `/home/jae/ai/locale-subtree-design.md`, its
Confluence copies or its diagrams. Add no friend class and no virtual function. `S` below is any directory in the
session scratchpad.

1. Pre-checks. `git -C /home/jae/dali/dali-core status --short` and `git -C /home/jae/dali/dali-adaptor status --short`
   are empty; `git -C /home/jae/dali/dali-core rev-parse AddDefaultLayoutDirection` is `7b5d8c184f26956374a3eec06c9e89847b32777d`;
   `git -C /home/jae/dali/dali-adaptor rev-parse UseDefaultLayoutDirection` is `56364e3bec0f70a8db674cfdde2881273629bbde`.
2. Core branch: `cd /home/jae/dali/dali-core && git switch --no-track -c AddDefaultLayoutDirection2 AddDefaultLayoutDirection`.
3. Extract the blocks of this plan (the code block is at column 0 on purpose: the Python text must not be indented):

```bash
PLAN=/home/jae/ai/locale-impl/phase2b-plan.md
extract() { python3 -I -c '
import re, sys
text = open(sys.argv[1], encoding="utf-8").read()
label = sys.argv[2]
m = re.search("<!-- BEGIN " + re.escape(label) + " -->\n~~~~[a-z]*\n(.*?\n)~~~~\n<!-- END " + re.escape(label) + " -->", text, re.S)
assert m, label
sys.stdout.write(m.group(1))
' "$PLAN" "$1"; }
extract apply-core > $S/apply_core.py
extract design-script > $S/design_edit.py
```

4. Core edits: `python3 -I $S/apply_core.py $PLAN /home/jae/dali/dali-core` (expected `edits 15 files 9`). If the
   script fails, apply e1 to e15 by hand with exact replacements and write the `core-utc-file` block to
   `automated-tests/src/dali/utc-Dali-DefaultLayoutDirection.cpp`; report it.
5. Core checks: 11.1, 11.2, 11.3. Fix compile errors in the spirit of sections 5 and 7 and report every change to
   the plan's text. Leave everything UNCOMMITTED and UNSTAGED in the working tree of `AddDefaultLayoutDirection2`.
6. Adaptor branch: `cd /home/jae/dali/dali-adaptor && git switch --no-track -c UseDefaultLayoutDirection2 UseDefaultLayoutDirection`.
   No edit. Check 11.4. The commit message is replaced only after approval.
7. PR texts: `extract pr-core-v2 > /home/jae/ai/pr-default-layout-direction-core-v2.md` and
   `extract pr-adaptor-v2 > /home/jae/ai/pr-default-layout-direction-adaptor-v2.md`. Check that each `### Summary`
   and `### Changes` section has at most 10 lines and that the last line is the attribution line.
8. Design document patch (the document itself stays as it is):

```bash
python3 -I $S/design_edit.py /home/jae/ai/locale-subtree-design.md $S/locale-subtree-design.md      # edits 16 lines 330
diff -u --label a/locale-subtree-design.md --label b/locale-subtree-design.md \
     /home/jae/ai/locale-subtree-design.md $S/locale-subtree-design.md > /home/jae/ai/locale-impl/phase2b-design-doc.diff   # exit status 1 = differences, expected
(cd /home/jae/ai && patch -p1 --dry-run < locale-impl/phase2b-design-doc.diff)      # "checking file locale-subtree-design.md", nothing written
sha256sum /home/jae/ai/locale-subtree-design.md      # still d8ce62e9...85c666
```

9. Commit message drafts: write `/home/jae/ai/locale-impl/phase2b-commit-msgs.md` with the three blocks of 8.5
   (`commit-adaptor`, `commit-core-delta`, `commit-core-squashed`), the squash recommendation and the commands
   below.
10. Report in `/home/jae/ai/locale-impl/phase2b-impl.md`: what was applied, the outputs of the checks, every
    deviation from this plan with its reason, and what is not verified.

After the user approves (main session, not the Implementer):

```bash
cd /home/jae/dali/dali-core            # on AddDefaultLayoutDirection2
git add automated-tests/src/dali/utc-Dali-DefaultLayoutDirection.cpp \
        dali/integration-api/core.h dali/internal/common/core-impl.cpp \
        dali/internal/event/actors/actor-impl.cpp dali/internal/event/actors/actor-impl.h \
        dali/internal/event/actors/actor-language-table.h dali/internal/event/actors/actor-property-handler.cpp \
        dali/public-api/actors/actor-enumerations.h dali/public-api/actors/actor.h
git diff --cached --stat | tail -1     # 9 files changed
git commit -F <core delta message file>          # the hook adds Change-Id

cd /home/jae/dali/dali-adaptor         # on UseDefaultLayoutDirection2
git commit --amend -F <adaptor message file>     # message only; UseDefaultLayoutDirection stays at 56364e3be
```

Never `git add -A` or `-u`. If the user chooses to squash, on `AddDefaultLayoutDirection2` only: when the delta
is not committed yet, stage the 9 paths and run `git commit --amend -F <squashed message file>`; when the delta is
already committed, run `git reset --soft HEAD~1` first and then the same amend. `AddDefaultLayoutDirection` keeps
`7b5d8c184` in both cases.

Points for the Reviewer.

- e6 and e1 together: without e6 a set of the value the getter returns is lost (I2).
- e5: the test after the walk, the argument order of `Emit`, the INTEGER value, and that the bit is never written.
- e7: no early return, the validation before the store, the argument read per root layer.
- e4 equals the baseline function byte for byte.
- The matrix of section 3 against the baseline code, especially rows B2, B7, F3 (no notification on an app-set
  root layer) and B4.
- The public docs say nothing about the adaptor; two phase-2 sentences are gone (5.8).
- The UTCs were not run: read 7.3 against the code, first `...NestedCallP` and `...SetInCallbackP`.

## 13. Open questions for the user

- Q1 `INHERIT` on a root layer takes effect at the next system locale update, not at once (C-2). This is the
  baseline behaviour and what the parity rule asks for. Confirm, or keep phase 2's immediate pull as one more
  allowed difference (rows C4, D2, E1).
- Q2 Core history: delta commit now and squash before pushing (recommended), or keep two commits. Trailer of the
  delta commit: `Claude Fable 5.2` (drafted, this session's rule) or `Claude Opus 5.5` (as the existing commits).
- Q3 Public doc sentences of 5.8 for the core owner: four places; the phase-2 sentences on
  `GetEffectiveLayoutDirection()` and `LayoutDirectionChangedSignal()` are removed.
- Q4 The getter no longer shows whether a root layer follows; only the legacy flag does (C-1). Accepted as part of
  the request?
- Q5 Build and UTC run (both repositories) are left for the user's decision; NUI could not be checked (C-4).
- Q6 When to apply the design document patch, the diagrams and the v2 PR texts: after choosing between phase 2
  and 2b.

## 14. Checks made on this plan (read-only)

After this file was written, these read-only checks were run on it; none writes a file.

- Every `before` block of e1 to e15 was extracted with the regular expression of 5.9 and counted in the
  corresponding file of the dali-core working tree at `7b5d8c184`, applying the replacements in memory in the
  order of the plan: 15 blocks in 8 files, each found exactly once.
- The design script was executed with `/dev/null` as its output: `edits 16 lines 330`, changed lines 18, 45, 46,
  106, 129, 130, 177, 250, 289 to 293, 305, 320, 321; the sha256 of `[D]` is unchanged afterwards.
- The `apply-core` script was compiled as Python source, not executed.
- With the replacements applied in memory, two claims were compared with `git show e920b0755:<file>`:
  `Actor::SetInheritLayoutDirectionEnabled` equals the baseline function, and `actor.h` differs from the baseline
  in exactly three doc places (`LAYOUT_DIRECTION`, `SetLayoutDirection()`, `GetLayoutDirection()`).
- Counted: PR sections (core 7 / 8 / 8 lines, adaptor 6 / 4), commit drafts (8, 7 and 8 lines; at most 77 columns),
  16 unique case names in the UTC block, no tab, no trailing space, and no non-ASCII character in any text that goes
  into a repository.

Not checked by a tool: compilation and formatting of the code and test blocks, the execution of `apply-core`, the
rendering of the two changed Mermaid blocks.
