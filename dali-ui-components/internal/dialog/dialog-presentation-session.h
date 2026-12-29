#pragma once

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
 */

#include <dali-ui-components/public-api/dialog/dialog-container.h>
#include <dali-ui-components/public-api/dialog/dialog.h>
#include <dali-ui-components/public-api/navigator/navigator.h>
#include <dali/public-api/common/dali-string.h>
#include <dali/public-api/object/weak-handle.h>
#include <dali/public-api/signals/connection-tracker.h>
#include <memory>
#include <vector>

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace Integration
{
class NavigatorImpl;
}
namespace Internal
{
class DialogPresentationSession;

struct DialogPresentationData
{
  DialogDismissPolicy                        policy{DialogDismissPolicy::BACK_AND_SCRIM};
  Dialog::DismissRequestedSignalType         requested;
  Dialog::ShownSignalType                    shown;
  Dialog::HiddenSignalType                   hidden;
  std::shared_ptr<DialogPresentationSession> current;
  uint64_t                                   nextId{0u};
};

class DialogPresentationSession : public ConnectionTracker,
                                  public std::enable_shared_from_this<DialogPresentationSession>
{
public:
  enum class State
  {
    PREPARING,
    REGISTERED,
    CLOSING,
    ENDED
  };
  DialogPresentationSession(uint64_t id, Dialog dialog, DialogContainer container, Navigator navigator);
  bool Register(const DialogPostOptions& options);
  bool BeginClose(DialogDismissReason reason);
  void Dismiss(bool animated, DialogDismissReason reason);
  bool RequestDismiss(DialogDismissReason reason);
  void TryNotifyShown();
  void Complete(DialogDismissReason reason, bool hostDestroyed = false, bool containerDestroyed = false);
  void OnSceneVisibilityChanged(Actor actor, bool visible);

  uint64_t                    id;
  State                       state{State::PREPARING};
  DialogDismissReason         reason{DialogDismissReason::PROGRAMMATIC};
  bool                        registeredOnce{false};
  bool                        enterCompleted{false};
  bool                        shownSent{false};
  bool                        completing{false};
  WeakHandle<Dialog>          dialog;
  WeakHandle<DialogContainer> container;
  WeakHandle<Navigator>       navigator;
};

// A View that is to have the focus again, and the Navigators around it, the innermost first. If the View cannot have it any
// more, because one of them shows another view by now, that view gets it.
struct NavigatorFocusPlace
{
  WeakHandle<View>                   view;
  std::vector<WeakHandle<Navigator>> navigators;
};

// What item, a view of Navigator, gets when it becomes current: Navigator remembers it for a view that it covers. If the
// move cannot be made at once, because no View takes the focus yet or because FocusManager refuses to change it, it is
// tried again after every round of events.
struct NavigatorFocusMove
{
  WeakHandle<View>    item;
  NavigatorFocusPlace restored;  // The View of item that had the focus, which is tried first.
  WeakHandle<View>    keyTarget; // The View of item that was the key-input target without having the focus; it is it again.
  WeakHandle<View>    from;      // The View that still has the focus.
  NavigatorFocusPlace opener;    // The View from which the item that left took the focus, see OutsideFocus. It is tried before item.
};

struct NavigatorModalData
{
  struct Removal
  {
    const RefObject*                 target;
    const DialogPresentationSession* session;
  };
  // The View from which a modal item took the focus without covering the view that holds it: a View outside the Navigator,
  // for a DialogContainer, or one in the page below plain modal Views. It gets the focus back when container leaves: that
  // item, or the modal item above it if the item left first.
  struct OutsideFocus
  {
    WeakHandle<View>    container;
    NavigatorFocusPlace focused;
  };
  // A property that Navigator holds at a value of its own for a while: SENSITIVE of a child during a transition,
  // ALLOW_DESCENDANT_FOCUS and FOCUSABLE of an item that takes no focus, FOCUS_GROUP of a DialogContainer.
  struct Override
  {
    WeakHandle<Actor> target;
    Property::Index   index{Property::INVALID_INDEX};
    bool              restore{false}; // The value to write back: the one from before, or what the application wrote meanwhile.
  };
  // A DialogContainer whose content is reported as showing only when the transition that shows it finishes.
  struct HeldShowing
  {
    WeakHandle<View> container;
    bool             leaving{false}; // Released only after it has left the Navigator.
  };
  std::vector<std::shared_ptr<DialogPresentationSession>> sessions;
  uint64_t                                                revision{0u};
  uint64_t                                                transitionId{0u};
  bool                                                    destroying{false};
  std::vector<Removal>                                    removing;
  std::vector<NavigatorFocusMove>                         savedFocus;
  std::vector<OutsideFocus>                               outsideFocus;
  std::vector<Override>                                   overrides;
  const RefObject*                                        writing{nullptr};                      // The object and the property that Navigator itself is writing,
  Property::Index                                         writingIndex{Property::INVALID_INDEX}; // which tells its writes from those of the application.
  std::vector<HeldShowing>                                heldShowing;
  bool                                                    handOverPending{false};    // Whether the running operation still has to hand over the focus.
  bool                                                    targetCheckPending{false}; // Whether a covered View can have become the key-input target since the last hand-over.
  WeakHandle<View>                                        focusAtStart;              // The View that was focused when the running operation started.
  WeakHandle<View>                                        lostFocus;                 // The View that was focused when the Window went to the background, where no View is.
  bool                                                    keyUser{false};            // The user works with keys: a key moved focus or pressed a View, and no touch came since.
  bool                                                    keyUndelivered{false};     // Whether keyUser comes from a key that has not been delivered yet.
  NavigatorFocusMove                                      pendingFocus;              // A move of the focus that is still to be made.
  WeakHandle<View>                                        leavingItem;               // The item a playing transition covers or removes; it takes no focus.
  bool                                                    inputBlocked{false};       // Whether an animated transition plays: the Navigator takes touches and filters keys.
  ConnectionTracker                                       touchTracker;              // The slot that takes the touches of the Navigator meanwhile.
  std::vector<Dali::String>                               droppedKeys;               // The keys whose press the transition's key filter dropped.
  ConnectionTracker                                       sceneTracker;              // The slots on the Scene and the Window of the Navigator.
  WeakHandle<View>                                        accessibilityRoot;         // The page registered as the Window's default label.
  WeakHandle<View>                                        accessibilityRootWatched;  // The top page, whose visibility decides whether it is registered.
  bool                                                    pageAccessibilityRootEnabled{false};
};

struct NavigatorModalBridge
{
  static bool                                       Register(Integration::NavigatorImpl& host, std::shared_ptr<DialogPresentationSession> session, const DialogPostOptions& options);
  static bool                                       Dismiss(Integration::NavigatorImpl& host, std::shared_ptr<DialogPresentationSession> session, bool animated, DialogDismissReason reason);
  static std::shared_ptr<DialogPresentationSession> Find(Integration::NavigatorImpl& host, View container);
  static void                                       Detach(Integration::NavigatorImpl& host, uint64_t id, View container);
};
} // namespace Internal
} // namespace Ui
} // namespace DALI_NAMESPACE
