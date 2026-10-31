### Summary
- 컴포넌트가 앱·스타일·프레임워크 기본값에서 받는 길이(크기, 오프셋, 거리, 반지름, 두께, 간격)를 natural 단위로 보고, 그 값을 가진 뷰의 effective scale(윈도우별 스케일 × 시스템 스케일)을 **정확히 한 번** 곱하도록 정리하는 시리즈의 남은 부분입니다.
- 입력·제스처 임계값, 텍스처 픽셀 값, blur radius(`GaussianBlurEffect`·`BackgroundBlurEffect`, 텍스트 shadow·outline), 렌더링 좌표 API(Extension setter, 애니메이션 spec, 스크롤 위치), 윈도우 크기는 물리 픽셀로 유지합니다. fitting mode가 픽셀로 배치하는 비주얼의 extra size도 `devel`과 같이 픽셀 값으로 둡니다.
- 같은 규칙의 레이아웃·ScrollView·RecyclerView·비주얼·텍스트 수정(`pr-1`~`pr-5`)은 이미 `devel`에 merge되었습니다. 이 브랜치는 `devel`(`6a8564e2`) 위에 남은 커밋 6개(컴포넌트 5개, 문서 1개)를 쌓았고, 그 위의 마지막 커밋은 이 PR 설명들입니다.
- 순서대로 PR 2개로 나눌 수 있습니다: 컴포넌트 5개(`pr-6-components.md`), 문서 1개(`pr-7-docs.md`). 두 PR 사이에 코드 의존과 겹치는 파일은 없고, 문서 PR은 컴포넌트 PR의 동작을 설명하므로 나중에 올립니다.
- 텍스트 PR은 리뷰를 반영해 커밋 4개로 merge되었습니다(`pr-5-text.md`). 거기서 빠진 bevel intensity, letter spacing, text handle image, ellipsis fallback, replacement 기본 폰트, MarkdownView 목록 마커 수정은 이 브랜치에도 없습니다.
- 커밋 메시지의 `Sample:` 줄에 샘플 실행 파일, 누를 키, 기대 결과(수정 전 값 포함)를 적었습니다.
- 새 virtual, 공개 API 변경, 모든 View에 드는 추가 메모리는 없습니다. 공개 헤더는 주석만 바뀌고, integration 헤더 `chart-view-impl.h`에 private non-virtual 함수 2개가 추가됩니다.

### Changes
- 컴포넌트(커밋 5개): 샘플 스케일 키, WindowFrame이 창에 맞게 배치, 기본 decoration 최소 크기를 surface 픽셀로 보고, CanvasView 기본 view box를 natural 크기로 고정, ChartView를 natural 단위 캔버스로
- 문서(커밋 1개): Ui-Scale wiki에 "스케일을 따르는 값" 절 추가(blur radius와 fitting mode가 픽셀로 배치하는 비주얼의 extra size는 따르지 않는 값으로 명시), Unit & Scale·ScrollView wiki와 공개·integration 헤더 주석에 natural 단위와 렌더링 픽셀 구분
- 샘플: 컴포넌트 묶음 맨 앞의 샘플 전용 커밋이 스케일 키(tooltip-shadow·chart-view는 UI 스케일 q/w/e/r/t = 0.8/1.0/1.2/1.5/2.0, window-frame은 윈도우 스케일 `1`/`2`)를 추가하므로, 같은 샘플로 수정 전·후를 비교할 수 있습니다.
- 테스트: 수정 커밋 4개가 모두 회귀 방지 UTC를 추가합니다(새 test case 15개: components suite 12개, public suite 3개).

### 동작 변경
- 스케일 ≠ 1.0에서 WindowFrame이 윈도우를 넘치거나 모자라지 않고, WindowFrame·ChartView·CanvasView의 위 길이들이 스케일을 따릅니다.
- `DefaultWindowDecoration::GetMinimumFrameSize()`는 현재 스케일의 surface 픽셀을 반환하므로, 스케일을 바꾼 뒤 다시 적용해야 합니다.
- view box를 지정하지 않은 CanvasView는 첫 배치 때의 natural 크기를 view box로 고정하므로 drawable이 natural 단위로 그려지고, 이후 스케일이 바뀌어도 view box는 그대로입니다. 창 크기 같은 픽셀 값으로 drawable을 계산하는 앱은 view box를 지정해야 합니다(`canvas-view` 샘플이 이 PR에서 그렇게 바뀜).
- 알려진 제한: 스케일을 바꾼 뒤 첫 layout pass는 이전 스케일로 계산한 bounds를 쓰므로, WindowFrame은 그 pass 다음 이벤트 루프 틱에 다시 배치될 때까지 어긋나 보일 수 있습니다. native 최소·최대 크기도 같은 틱에 다시 적용됩니다.

### 검증
- `devel` `6a8564e2` 위로 충돌 없이 rebase한 뒤, 리뷰에서 나온 수정을 해당 커밋에 반영했습니다(샘플 커밋은 tooltip-shadow·chart-view의 레이아웃 변경을 빼고 키 처리만 남김). 문서 커밋은 텍스트 PR에서 빠진 수정을 설명하던 문장을 뺐고, 리뷰에서 나온 수정(fitting mode extra size 문장, 공개 API만 쓰는 ScrollView 헤더 예제와 Ui-Scale 요약 행)을 반영했습니다. 이미 merge된 비주얼 커밋 7개와, merge된 텍스트 PR로 대체된 예전 텍스트 커밋 10개는 브랜치에서 빠졌습니다.
- 이 base의 최종 커밋에서 라이브러리 foundation + components(Release, `-Werror=shadow`), components UTC suite, public UTC suite(`dali-ui-foundation`), 샘플(canvas-view, chart-view, desktop-window, window-frame)을 빌드했습니다.
- 새 test case 15개를 포함해 WindowFrame·ChartView·CanvasView UTC 파일 11개의 case 180개를 이 base의 빌드에서 이름으로 하나씩 실행했고 모두 통과했습니다. 새 case 중 `utc-Dali-WindowFrame.cpp`의 `UtcDaliWindowFrame*` scale case 5개와 CanvasView 3개를 수정 전(`devel` 소스) 라이브러리로 실행하면 6개가 실패하고(나머지 2개는 `devel`에서도 통과하는 case), 리뷰 수정 전의 브랜치 라이브러리로 실행하면 WindowFrame 3개가 실패합니다. suite 전체는 이 base에서 실행하지 않았습니다.
- window-frame 샘플은 X11 데스크톱에서 실행해 확인했습니다: `2`(윈도우 스케일 2.0) 뒤 424x284 창에서 frame 376x236, content root 356x126 px(수정 전: content root 780x410 px), adaptor 로그 `minimum size = 600 x 308`(최소 크기 커밋 직전: `324 x 178`). 내부 API를 쓰지 않는 probe에서는 `SetUiScale(2.0)` 바로 뒤에 `SetDecorationLayout()`을 불러도 로그가 `minimum size = 440 x 340`으로 바뀌고, decoration slot에 `Extension::View::SetUiScalePolicy(DISABLED)`를 줘도 slot이 760x80 px로 유지됩니다(리뷰 수정 전: `420 x 320` 그대로, slot 380x40 px).
- 샘플 커밋은 tooltip-shadow·chart-view에 키 처리만 추가하므로 x1.0 배치는 `devel`의 샘플과 같습니다. 480x800 창에서 실행해 확인한 위치: tooltip-shadow canvas는 `r` 뒤 (60, 441)에 600x318 px(가로 70 %가 창 안, `n` 뒤에도 같음), chart-view Scene 6의 chart는 `t` 뒤 (0, 400)에 960x720 px(왼쪽 위 480x400 px가 창 안).
- CanvasView·ChartView 커밋의 `Sample:` 줄은 화면에서 확인하지 못했습니다(확인에 쓴 데스크톱의 dali-adaptor가 ThorVG 없이 빌드되어 `CanvasRenderer`를 만들지 못함). 그 기대값은 코드에서 계산한 값입니다.
- 컴포넌트·문서 커밋 묶음은 각각 `devel`(`6a8564e2`) 위에 단독으로 올려도 충돌이 없습니다.
- 이전 구성(`devel` `d2d2a7e2` 기준, 지금은 merge된 커밋 포함)에서는 public·components·internal suite 전체를 빌드·실행해 기존 테스트의 회귀가 없음을 확인했습니다.

### Examples
```cpp
// GetMinimumFrameSize()는 현재 스케일의 surface 픽셀이므로, 스케일을 바꾼 뒤 다시 적용합니다.
Ui::Extension::LayoutScaleManager::Get().SetUiScale(2.0f);
windowFrame.SetMinimumFrameSize(decoration.GetMinimumFrameSize());
```

🤖 Generated with [Claude Code](https://claude.com/claude-code)
