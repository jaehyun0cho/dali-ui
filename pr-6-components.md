### Summary
- WindowFrame, DefaultWindowDecoration, ChartView(dali-ui-components)와 CanvasView에서 natural 단위와 픽셀이 섞여 스케일이 빠지거나 두 번 곱해지던 문제를 고칩니다.
- WindowFrame은 이제 윈도우별 스케일과 UI 스케일이 어떤 값이든 윈도우를 정확히 채우고, decoration 내용물과 inset·리사이즈 핸들·shadow outset만 스케일을 따릅니다.
- `devel`(`6a8564e2`) 위의 커밋 5개입니다. 같은 규칙의 레이아웃·ScrollView·RecyclerView·비주얼·텍스트 PR은 이미 `devel`에 merge되었고, 이 PR과 코드 의존은 없습니다. 이 PR의 `Sample:` 줄이 쓰는 window-frame·tooltip-shadow·chart-view 스케일 키는 이 PR의 첫 커밋(샘플 전용)이 추가합니다.
- 새 virtual, 공개 API 변경, View당 추가 메모리는 없습니다(공개 헤더는 주석만 변경, integration 헤더 `chart-view-impl.h`에 private non-virtual 함수 2개 추가).

### Changes
- 샘플: window-frame에 윈도우 스케일 키(`1`/`2`), tooltip-shadow에 UI 스케일 키(`q`–`t`)와 새 canvas(`n`), chart-view에 UI 스케일 키(`q`–`t`) 추가. 키 처리만 추가하고 기존 레이아웃 코드는 변경 없음
- WindowFrame: surface 픽셀 영역을 각 View의 effective scale로 나눠 넘기고 inset·핸들·outset에 frame 스케일을 곱하며, layout pass마다 배치에 쓴 스케일을 현재 값과 비교해 달라졌으면(윈도우·UI 스케일, decoration View·content root 자신의 스케일) 다음 틱에 다시 배치하고, frame 스케일이 바뀐 경우에는 native 최소·최대 크기도 다시 적용
- `DefaultWindowDecoration::GetMinimumFrameSize()`가 surface 픽셀 setter에 맞게 현재 스케일의 surface 픽셀을 반환(window-frame 샘플은 `1`/`2` 키 뒤에 다시 적용)
- view box가 0인 CanvasView가 처음 배치된 크기를 스케일로 나눈 natural 크기로 고정
- ChartView가 padding·선 굵기·반지름(MARKER 주석 포함)·대시·gradient 좌표를 natural 단위로 그림

### 동작 변경
- 스케일 ≠ 1.0: WindowFrame이 윈도우를 넘치거나 모자라지 않고, 위 길이들이 스케일을 따릅니다.
- `DefaultWindowDecoration::GetMinimumFrameSize()`는 현재 스케일의 surface 픽셀을 반환하므로 스케일을 바꾼 뒤 다시 적용해야 합니다.
- view box를 지정하지 않은 CanvasView는 첫 배치 때의 natural 크기를 view box로 고정하므로 drawable이 natural 단위로 그려지고, 이후 스케일이 바뀌어도 view box는 그대로입니다. 창 크기 같은 픽셀 값으로 drawable을 계산하는 앱은 view box를 지정해야 합니다(`canvas-view` 샘플이 이 PR에서 그렇게 바뀜).
- 알려진 제한: 스케일을 바꾼 뒤 첫 layout pass는 이전 스케일로 계산한 bounds를 쓰므로, WindowFrame은 그 pass 다음 이벤트 루프 틱에 다시 배치될 때까지 어긋나 보일 수 있습니다. native 최소·최대 크기도 같은 틱에 다시 적용됩니다.

### 검증
- `devel`(`6a8564e2`) 위로 충돌 없이 rebase한 뒤, 리뷰에서 나온 수정을 해당 커밋에 반영했습니다. 샘플 커밋은 tooltip-shadow·chart-view의 레이아웃 변경을 빼고 키 처리만 남겼습니다(`devel` 대비 추가된 줄만 있음).
- 이 base의 최종 커밋에서 라이브러리 foundation + components(Release, `-Werror=shadow`), components UTC suite, public UTC suite(`dali-ui-foundation`), 샘플(canvas-view, chart-view, desktop-window, window-frame)을 빌드했습니다.
- 이 PR이 추가하는 test case 15개(components suite 12개, public suite 3개)를 포함해 WindowFrame·ChartView·CanvasView UTC 파일 11개의 case 180개를 이 base의 빌드에서 이름으로 하나씩 실행했고 모두 통과했습니다. 새 case 중 `utc-Dali-WindowFrame.cpp`의 `UtcDaliWindowFrame*` scale case 5개와 CanvasView 3개를 수정 전(`devel` 소스) 라이브러리로 실행하면 WindowFrame 4개(모두 `10 == 20`)와 view box가 0인 CanvasView 2개(`[0, 0] == [100, 50]`, `[0, 0] == [200, 150]`)가 실패하고, 나머지 2개는 `devel`에서도 통과합니다(`UtcDaliCanvasViewExplicitViewBoxIgnoresUiScaleP`는 회귀 방지용이고, `UtcDaliWindowFrameRelayoutsWhenScaleReturnsBeforeLayoutP`는 스케일이 1.0으로 돌아온 뒤의 배치를 확인하므로 스케일을 다루지 않는 `devel`에서도 맞습니다). 같은 8개를 리뷰 수정 전의 브랜치 라이브러리로 실행하면 WindowFrame 3개(`364 == 764`, `380 == 760`, `420 == 440`)가 실패하고, 리뷰에서 코드가 바뀌지 않은 CanvasView 3개는 통과합니다. suite 전체는 이 base에서 실행하지 않았습니다.
- window-frame 샘플은 X11 데스크톱에서 실행해 확인했습니다. `2`(윈도우 스케일 2.0) 뒤 424x284 창에서 frame은 376x236, content root는 356x126 px로 창을 채웁니다(수정 전: content root가 780x410 px로 창을 넘음). 같은 키 뒤 adaptor 로그는 `minimum size = 600 x 308`이고(최소 크기 커밋 직전: `324 x 178`), `1`을 누르면 `300 x 154`로 돌아옵니다. 이 데스크톱의 X11 backend는 리사이즈 요청과 최소 크기 적용이 비어 있어 corner handle로 줄이는 동작은 확인하지 못했습니다.
- 내부 API를 쓰지 않는 probe(800x600 창, shadow outset 10, 최소 frame 크기 400x300)도 같은 데스크톱에서 두 가지로 실행했습니다. 하나는 `SetUiScale(2.0)` 바로 뒤에 `SetDecorationLayout()`을 부르는 실행으로, adaptor 로그가 `minimum size = 420 x 320`에서 `440 x 340`으로 바뀝니다(리뷰 수정 전의 브랜치 라이브러리: `420 x 320`에서 바뀌지 않음). 다른 하나는 `SetUiScale(2.0)`이 적용된 뒤 top slot에 `Extension::View::SetUiScalePolicy(DISABLED)`를 주는 실행으로, slot이 760x80 px로 유지됩니다(리뷰 수정 전의 브랜치 라이브러리: 380x40 px).
- 샘플 커밋은 tooltip-shadow·chart-view에 키 처리만 추가하므로 x1.0 배치는 `devel`의 샘플과 같습니다. `Sample:` 줄이 가리키는 view가 480x800 창에 보이는지는 X11 데스크톱에서 실행해 확인했습니다. tooltip-shadow canvas는 `r`(UI 스케일 1.5) 뒤 (60, 441)에 600x318 px로 놓여 가로 70 %와 세로 전체가 창 안에 있고, `n`으로 새로 만든 canvas도 같은 위치입니다. chart-view Scene 6의 chart는 `t`(2.0) 뒤 (0, 400)에 960x720 px로 놓여 왼쪽 위 480x400 px가 창에 보입니다.
- CanvasView·ChartView 커밋의 `Sample:` 줄(canvas에 그려지는 bubble 크기와 선 굵기)은 화면에서 확인하지 못했습니다. 확인에 쓴 데스크톱의 dali-adaptor는 ThorVG 없이 빌드되어 `CanvasRenderer`를 만들지 못하기 때문이며, 그 기대값은 코드에서 계산한 값입니다.
- 이전 구성(`devel` `d2d2a7e2` 기준)에서는 public·components·internal suite 전체를 빌드·실행해 기존 테스트의 회귀가 없음을 확인했습니다.

### Examples
```cpp
// GetMinimumFrameSize()는 현재 스케일의 surface 픽셀이므로, 스케일을 바꾼 뒤 다시 적용합니다.
Ui::Extension::LayoutScaleManager::Get().SetUiScale(2.0f);
windowFrame.SetMinimumFrameSize(decoration.GetMinimumFrameSize());
```

🤖 Generated with [Claude Code](https://claude.com/claude-code)
