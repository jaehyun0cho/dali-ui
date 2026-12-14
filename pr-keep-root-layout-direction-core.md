### Summary
- 앱이 root layer의 Actor::Property::LAYOUT_DIRECTION을 LEFT_TO_RIGHT나 RIGHT_TO_LEFT로 지정하면, 그 뒤 시스템 언어가 바뀌어도 platform이 그 방향을 덮어쓰지 않습니다.
- 앱이 LayoutDirection::INHERIT를 다시 지정하면, 그 root layer는 다음에 platform이 시스템 방향을 적용할 때부터 다시 시스템을 따릅니다.
- 이를 위해 platform(dali-adaptor)이 root layer에 시스템 방향을 쓸 때 부르는 integration API Integration::Scene::ApplySystemLayoutDirection()을 추가합니다.
- 앱이 방향을 지정하지 않은 root layer와 root layer가 아닌 actor는 지금과 똑같이 동작합니다.

### Why
문제
- 지금 platform은 시작할 때, window를 추가할 때, 시스템 언어가 바뀔 때마다 앱과 같은 public API인 SetProperty(Actor::Property::LAYOUT_DIRECTION)로 각 window의 root layer에 시스템 방향을 씁니다.
- core에는 앱이 쓴 값과 platform이 쓴 값이 같은 길로 들어오므로 둘을 구분할 수 없습니다. 그래서 앱이 지정한 방향이 다음 언어 변경 때 시스템 방향으로 덮어써집니다.

integration API를 추가한 이유
- 앱은 core의 public API로 방향을 지정하므로, 앱이 지정했는지는 core만 알 수 있습니다. 그래서 기록과 판단은 core가 하고, 값이 들어오는 길을 둘로 나눕니다. public property는 앱의 길로 두고 앱의 지정으로 기록하며, platform에는 앱이 지정한 root layer를 건너뛰는 별도 함수를 줍니다.
- 이 함수는 platform만 불러야 하므로 public이나 devel API가 아니라 platform과 core 사이의 integration API로 둡니다. 앱이 이 함수를 부를 수 있으면 앱의 값과 시스템 값을 다시 구분할 수 없게 됩니다.
- Integration::Scene의 member로 둔 이유
  - Scene은 자기 root layer를 갖고 있으므로 이 함수는 root layer에만 쓸 수 있습니다. root layer가 아닌 actor를 받았을 때의 규칙이 필요 없습니다.
  - adaptor는 이미 window마다 Scene을 갖고 있고(SceneHolder::GetScene()) window마다 방향을 쓰고 있으므로, 부르는 함수만 바꾸면 됩니다.
  - 새 파일 없이 기존 class에 non-virtual 함수 하나만 추가하므로 ABI가 깨지지 않습니다.
- 검토했지만 쓰지 않은 방법
  - root layer를 인자로 받는 free function: 새 파일이 필요하고, root layer가 아닌 layer를 받았을 때의 규칙을 정해야 합니다.
  - 모든 Scene을 도는 Integration::Core 함수: window loop가 core로 옮겨 가고 window를 추가할 때의 쓰기가 없어져서, 방향이 적용되는 시점이 지금과 달라집니다.
  - adaptor만 쓰는 devel property: 앱과 binding에 새 property가 보이고, PropertySetSignal이 LAYOUT_DIRECTION이 아닌 다른 index로 와서 지금 이 signal을 받는 코드가 알림을 받지 못합니다.
- ApplySystemLayoutDirection()은 SetProperty()를 부르지 않고, SetProperty()가 하는 일(방향 설정, OnPropertySet(), PropertySetSignal)을 같은 순서로 직접 합니다.
  - SetProperty()를 부르면 앱의 지정으로 기록되기 때문입니다. SetProperty() 앞뒤로 "시스템 쓰기" flag를 켜거나 기록을 지우는 방법은, 그 사이 callback 안에서 앱이 지정한 값까지 시스템 값으로 처리하거나 지울 수 있어서 쓰지 않았습니다.
  - 알림을 똑같이 보내는 것은, 지금 root layer의 LAYOUT_DIRECTION 알림을 받는 코드가 이전과 같은 알림을 받게 하기 위해서입니다.

세부 동작과 이유
- 앱의 지정은 root layer마다 따로 기록합니다. 앱이 window마다 다른 방향을 지정할 수 있기 때문입니다.
- 앱이 지금과 같은 값을 지정해도 지정으로 기록합니다. 시스템이 LTR을 쓴 root layer에 앱이 LTR을 지정했다면, 시스템이 RTL로 바뀌어도 LTR이 유지되어야 하기 때문입니다.
- 기록은 방향을 바꾸기 전에 합니다. 방향이 바뀔 때 불리는 callback 안에서 platform이 시스템 방향을 적용하더라도 앱의 지정이 이미 반영되어 있어야 하기 때문입니다.
- INHERIT를 지정해도 그 자리에서는 방향이 바뀌지 않고, 다음에 시스템 방향이 적용될 때부터 따릅니다. root layer에는 방향을 물려줄 parent가 없기 때문이며, 지금 동작과 같습니다.
- getter: platform이 시스템 방향을 적용한 적이 있고 앱이 지정하지 않은 root layer는, INHERIT 상태여도 GetLayoutDirection()과 LAYOUT_DIRECTION property가 실제로 쓰는 방향(LTR/RTL)을 돌려줍니다.
  - 지금도 platform이 방향을 쓴 root layer는 LTR/RTL을 돌려줍니다. 앱이 INHERIT로 시스템에 다시 맡긴 root layer도 같은 값을 보이게 하려는 것입니다.
  - 시스템 방향이 한 번도 적용되지 않은 root layer(core만 쓰는 프로그램, 시작할 때 locale을 얻지 못한 앱의 기본 window 등)는 지금처럼 INHERIT를 돌려줍니다.
  - 적용된 적이 있는지도 root layer마다 따로 기록합니다. window를 추가해 새 window에 방향을 써도 다른 window의 값은 바뀌지 않게 하기 위해서입니다.
- LAYOUT_DIRECTION setter는 getter 값이 아니라 실제 설정 상태와 비교해서 바뀌었는지 판단합니다. getter가 INHERIT 대신 LTR/RTL을 돌려줄 수 있으므로, getter와 비교하면 앱이 그 값과 같은 방향을 지정했을 때 설정이 바뀌지 않아 지정한 뒤에도 INHERIT를 읽게 되기 때문입니다.
- DevelActor::Property::LAYOUT_DIRECTION_LEGACY와 INHERIT_LAYOUT_DIRECTION_LEGACY로 쓴 값은 앱의 지정으로 치지 않습니다. 이 property를 쓰는 기존 코드의 동작을 바꾸지 않기 위해서입니다.

### Changes
- Integration::Scene::ApplySystemLayoutDirection(LayoutDirection::Type) 추가 (non-virtual). Internal::Scene을 거쳐 root layer의 Internal::Actor::ApplySystemLayoutDirection()을 부릅니다.
- Internal::Actor::ApplySystemLayoutDirection(): 앱이 지정한 root layer면 아무것도 하지 않습니다. 아니면 시스템 방향이 적용되었다고 기록하고, SetProperty()와 같은 순서로 방향 설정, OnPropertySet(), PropertySetSignal을 합니다.
- ActorLanguageTable: root layer별 항목 추가(앱이 지정했는지, 시스템 방향이 적용된 적이 있는지). root layer가 소멸할 때 삭제합니다.
- LAYOUT_DIRECTION setter: root layer면 앱의 지정을 기록합니다(LTR/RTL이면 기록, INHERIT면 해제). 같은 값도 기록해야 해서, 같은 값과 잘못된 값을 구분하지 못하는 Scripting::GetEnumerationProperty() 대신 값을 직접 변환하고, 설정 상태와 비교하는 Actor::PropertyHandler::SetLayoutDirectionIfChanged()로 설정합니다.
- Internal::Actor::GetLayoutDirection(): 위 getter 규칙 추가
- 공개 문서: Actor::Property::LAYOUT_DIRECTION, SetLayoutDirection(), GetLayoutDirection()에 root layer 설명 추가
- UTC: utc-Dali-SystemLayoutDirection.cpp 20개(Ubuntu에서 실행해 모두 통과), utc-Dali-Internal-ActorLanguageTable.cpp 1개 추가

### Examples
    // Platform (dali-adaptor): at the same times as before
    scene.ApplySystemLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);

    // Application
    Layer rootLayer = window.GetRootLayer();
    rootLayer.SetLayoutDirection(LayoutDirection::LEFT_TO_RIGHT); // kept when the system language changes
    rootLayer.SetLayoutDirection(LayoutDirection::INHERIT);       // follows the system again from the next change

🤖 Generated with [Claude Code](https://claude.com/claude-code)
