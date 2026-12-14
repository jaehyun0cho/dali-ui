### Summary
- root layer에 시스템 방향을 쓸 때 `SetProperty(Actor::Property::LAYOUT_DIRECTION)` 대신 dali-core의 `Integration::Scene::ApplySystemLayoutDirection()`을 부릅니다.
- 그래서 앱이 root layer에 `LEFT_TO_RIGHT`나 `RIGHT_TO_LEFT`를 지정했으면 시스템 언어가 바뀌어도 그 방향이 유지됩니다. 앱이 `LayoutDirection::INHERIT`를 다시 지정하면 다음 변경부터 다시 시스템을 따릅니다.
- 방향을 쓰는 시점과 순서는 그대로입니다. 앱이 방향을 지정하지 않은 root layer는 지금과 똑같이 동작합니다.

> [!IMPORTANT]
> dali-core 변경 "Keep the layout direction an application set on a root layer"가 먼저 필요합니다. 이 변경은 그 변경에서 추가한 함수를 부릅니다.

### Why
- adaptor가 앱과 같은 `SetProperty()`로 root layer에 방향을 쓰면, core는 그 값이 앱의 지정인지 시스템 방향인지 구분할 수 없습니다. 그래서 지금은 **앱이 지정한 방향이 다음 언어 변경 때 덮어써집니다.**
- 앱은 core의 public API로 방향을 지정하므로 앱이 지정했는지는 core만 압니다. 그래서 dali-core가 platform 전용 integration API인 `ApplySystemLayoutDirection()`을 추가했습니다. 이 함수로 들어온 값만 시스템 방향으로 처리하고, 앱이 지정한 root layer는 건너뜁니다. adaptor는 방향을 쓰는 곳에서 이 함수를 부르기만 하면 됩니다.
- 앱이 지정하지 않은 root layer에서는 이 함수가 `SetProperty()`와 같은 일을 같은 알림(`LayoutDirectionChangedSignal`, `OnPropertySet()`, `PropertySetSignal`)과 함께 합니다. 그래서 그 root layer를 보는 코드에는 차이가 없습니다.
- 방향을 쓰는 시점을 바꾸지 않으려고 호출 두 곳만 바꾸고, `mRootLayoutDirection`과 window loop는 그대로 둡니다.

### Changes

| 위치 | 불리는 때 | 변경 |
|---|---|---|
| `Adaptor::AddWindow()` | window를 추가할 때 (새 window에) | `ApplySystemLayoutDirection(mRootLayoutDirection)` 호출. 새 window는 지금처럼 마지막으로 적용한 시스템 방향(처음에는 LTR)을 받습니다. |
| `Adaptor::SetRootLayoutDirection()` | 시작할 때 시스템 locale이 있으면 한 번, `UpdateLocale()`(`NotifyLanguageChanged()`, `SetApplicationLocale()`)마다 | window마다 같은 함수 호출 |

그 밖의 파일은 바꾸지 않습니다. 변경 전체(`dali/internal/adaptor/common/adaptor-impl.cpp`):

```diff
@@ -703,7 +703,7 @@ bool Adaptor::AddWindow(Dali::Integration::SceneHolder childWindow)
   windowImpl.SetAdaptor(Get());
 
   // ChildWindow is set to the layout direction of the default window.
-  windowImpl.GetRootLayer().SetProperty(Dali::Actor::Property::LAYOUT_DIRECTION, mRootLayoutDirection);
+  windowImpl.GetScene().ApplySystemLayoutDirection(mRootLayoutDirection);
 
   // Add the new Window to the container - the order is not important
   {
@@ -1638,8 +1638,8 @@ void Adaptor::SetRootLayoutDirection(std::string locale)
   mRootLayoutDirection = static_cast<LayoutDirection::Type>(Internal::Adaptor::Locale::GetDirection(std::string(locale)));
   for(auto& window : mWindows)
   {
-    Dali::Actor root = window->GetRootLayer();
-    root.SetProperty(Dali::Actor::Property::LAYOUT_DIRECTION, mRootLayoutDirection);
+    // A root layer whose layout direction the application has set keeps it.
+    window->GetScene().ApplySystemLayoutDirection(mRootLayoutDirection);
   }
 }
 
```

🤖 Generated with [Claude Code](https://claude.com/claude-code)
