### Summary
- API 문서의 길이 값마다 effective scale(window scale × UI scale 항)과의 관계를 표시하는 Doxygen 태그 3개를 정의하고, 설치 header의 문서화된 화면 길이에 붙였습니다.
- `@LOGICAL_PIXELS`: dali-ui가 소유 View의 effective scale을 곱하는 값입니다. getter는 설정한 값을 그대로 돌려줍니다.
- `@PHYSICAL_PIXELS`: window surface pixel 값으로 dali-ui가 scale을 곱하지 않습니다 (측정 크기, scroll 위치, 창 크기 등).
- `@PHYSICAL_PIXELS_FIXED`: dali-ui가 일부러 모든 scale에서 같은 pixel로 유지하는 값입니다 (scale을 따르지 않는 blur radius, 입력 threshold 등).
- 태그가 없는 수치는 화면 길이가 아닙니다 (비율, 개수, image pixel 수, point 단위 font size 등). 모드에 따라 길이도 되고 비율도 되는 값은 길이 모드 태그와 다른 모드를 설명하는 문장 하나를 함께 씁니다.
- FixEffectiveScaleApplication PR의 문서 commit(6b5e8bc6) 내용을 새 용어로 옮기고, upstream 1b687485(extra size가 항상 effective scale을 따름)에 맞췄습니다.
- text header는 두 번째 commit으로 분리해, 따로 검토하거나 뺄 수 있습니다.
- 검증: base 24bf249c 대비 바뀐 header 152개의 주석 외 token 변화 없음, clang-format 변경 0, 여섯 commit 각각에서 checker 위반 0, doxygen 1.9.8 새 경고 없음(1b687485 기준). 주석만 바뀌어 라이브러리 빌드는 하지 않았습니다.
- 제외: base부터 clang-format이 맞지 않는 dialog impl header 2개는 포맷 정리 뒤 태그합니다.

### Changes
- `dali-ui-foundation/public-api/types/unit.h`: 태그 정의 블록과 unit literal 반환값 태그, umbrella header 4개에 정의 위치 안내 한 줄
- 설치 header 152개: 태그 추가, 단위 문장 정리, 문서가 없던 길이 항목에 한 줄 설명 추가
- `mkdocs.yml` alias 3개와 guide nav, `docs/logical-and-physical-pixels.md` 가이드, `rules/pixel-tags.md` 추가와 rules 문서 3개 갱신
- `scripts/check-pixel-tags.py`: 태그 누락·중복, Set/Get 불일치, 정의 문장 불일치 검사 (`--all`, `--diff REV`, `--self-test`)
- wiki EN/KR: Ui-Scale, ScrollView, Unit-&-Scale에 scale 문서 이식, ChartView, ChartView-Architecture, CanvasView, WindowFrame, ImageView, Layout-Transition과 WindowFrame guide HTML 용어 정리
- 두 번째 commit: text header 24개 태그, checker 보류 목록(`PENDING_TEXT_OWNER_REVIEW`) 비우기
- 세 번째 commit: text 외 wiki 7쌍의 남은 옛 단위 표현 정리, MaskEffect 예제 위치를 텍스처 좌표 `0.2f`로 수정(`20.0f`면 View 전체가 가려짐)
- 네 번째 commit: KR Layout-Structures 5.2 예제의 닫는 code fence와 표 머리글이 코드 줄에 붙어 있던 문제 수정(base부터 있던 문제)
- 다섯 번째 commit: 모드에 따라 비율이 되는 길이에 다른 모드 문장 추가(AbsoluteLayoutParams 접근자, corner/frame radius의 RELATIVE, `GridLength::GetValue()`), "world-unit values" 수정
- 여섯 번째 commit: upstream 1b687485에 맞춰 fitting mode의 extra size 예외 문장 삭제, custom shader 안내(extra size × `viewEffectiveScale`)와 rule 5 예시 수정

### Examples
```cpp
// dali-ui-foundation/public-api/views/view.h
 * @param[in] width @LOGICAL_PIXELS The requested width
 * @return @PHYSICAL_PIXELS The measured size

// dali-ui-foundation/public-api/render-effects/gaussian-blur-effect.h
 * @param[in] blurRadius @PHYSICAL_PIXELS_FIXED The radius of Gaussian kernel.
```
```sh
python3 scripts/check-pixel-tags.py --all
python3 scripts/check-pixel-tags.py --diff upstream/devel
```

🤖 Generated with [Claude Code](https://claude.com/claude-code)
