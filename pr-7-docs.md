### Summary
- effective-scale 수정 PR들(레이아웃, ScrollView, RecyclerView, 비주얼, 텍스트, 컴포넌트)이 정리한 규칙을 문서로 묶는 PR입니다. 코드 변경은 없습니다.
- 규칙: 단위 리터럴과 레이아웃 길이는 natural 단위이고, 스크롤 위치는 렌더링 픽셀입니다. blur radius와 fitting mode가 픽셀로 배치하는 비주얼의 extra size는 스케일을 따르지 않는 픽셀 값입니다. 직접 작성한 셰이더는 `viewEffectiveScale`을 적용해야 합니다.
- 컴포넌트 PR(`pr-6`) 다음에 올리는 마지막 PR입니다. 문서가 WindowFrame·ChartView·CanvasView의 그 PR 동작을 설명하기 때문입니다. 레이아웃·ScrollView·RecyclerView·비주얼·텍스트 PR(`pr-1`~`pr-5`)은 이미 `devel`에 merge되었습니다.

### Changes
- wiki Ui-Scale(EN/KR)에 "스케일을 따르는 값" 절 추가(레이아웃, 스크롤, 비주얼, 텍스트, 컴포넌트·canvas). 스케일을 따르지 않는 값에는 blur radius(`GaussianBlurEffect`, `BackgroundBlurEffect`, 텍스트 shadow·outline)와 fitting mode가 픽셀로 배치하는 비주얼(`FILL`이 아닌 fitting mode, 또는 뷰의 padding만큼 자리를 남기는 `FILL`)의 extra size를 포함. 기본값인 padding 없는 `FILL`의 extra size는 스케일을 따름
- 텍스트 항목은 `devel`에 있는 동작만 적음: font size, `USER_SPACE` text gradient, marquee 속도
- wiki Unit & Scale(EN/KR)에 natural 단위와 렌더링 픽셀 구분 추가
- wiki ScrollView(EN/KR)에 스크롤 위치·스텝·peek의 단위 설명 추가. 헤더 투명화 예제는 스크롤 위치를 레이아웃이 끝난 헤더의 크기(렌더링 픽셀)와 비교하도록 바꿔 공개 API만 사용
- 공개 헤더 주석: `unit.h`, `view.h`, `scroll-view.h`, `layout-types.h`, `absolute-layout.h`, `stack-layout.h`, `visual-base.h`, `visual-types.h`
- integration 헤더 주석: `recycler/recycler-view.h`의 스크롤 거리 단위, `visual-properties-integ.h`의 셰이더 `viewEffectiveScale` 적용 안내

### 검증
- `devel`(`6a8564e2`) 위 컴포넌트 커밋 5개 다음으로 충돌 없이 rebase했습니다. 이 PR의 커밋만 `devel`(`6a8564e2`)에 올려도 충돌이 없고, 컴포넌트 PR과 겹치는 파일도 없습니다.
- 텍스트 PR에서 빠진 수정(bevel intensity, letter spacing, text handle image, MarkdownView 목록 마커)을 설명하던 문장은 `devel`의 코드와 맞지 않아 이 문서에서 뺐습니다. 텍스트 항목에 남긴 세 가지는 `devel` 코드에서 확인했습니다.
- 주석·문서만 바꾸므로 동작 변경은 없습니다. 바뀐 공개·integration 헤더는 이 base의 라이브러리(Release)·components UTC·public UTC 빌드에서 컴파일됐습니다.

🤖 Generated with [Claude Code](https://claude.com/claude-code)
