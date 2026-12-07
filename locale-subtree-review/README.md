# 서브트리 단위 Locale 지원 검토 — 보존 자료

본 보고서: `/home/jae/ai/locale-subtree-review.md` (결론·설계·app-core 검토·LayoutDirection 검토 전부)

설계 요약 문서: `/home/jae/ai/locale-subtree-design.md` (최신 설계. 클래스·sequence 다이어그램은 문서 안에 Mermaid로 들어 있고, 렌더링한 SVG 사본은 `/home/jae/ai/locale-subtree-design-diagrams/`. 설계를 바꾼 기록은 본 보고서 12장)

Confluence용 설계 문서: `/home/jae/ai/locale-subtree-design-confluence.md` (설계 요약 문서와 같은 내용을 Confluence의 Markdown 가져오기에 맞춘 형식. 첫 줄 제목은 페이지 제목으로 쓰고, 다이어그램 PNG는 `/home/jae/ai/locale-subtree-design-diagrams/*.png`). Markdown 넣기로는 다이어그램이 보이지 않습니다

Confluence wiki markup 판: `/home/jae/ai/locale-subtree-design-confluence-wiki.txt` (같은 내용. 다이어그램은 페이지에 첨부한 PNG를 `!이름.png|width=1000!`로 보여 줌)

- 작성일: 2026-12-03
- 기준 커밋: dali-core `17ddbd757`, dali-adaptor `504461513`, dali-ui `1b687485`, app-core `3b91d8d`
- 이 폴더는 2026-12-03 작업 세션의 임시 폴더(`/tmp`, 재부팅 시 삭제)에서 옮겨 온 자료입니다. 파일 안의 경로도 이 폴더 기준으로 바꿔 두었습니다.

## 구성

| 경로 | 내용 |
|---|---|
| `agent-reports/01-android-compose-flutter.md` | Android Views(AOSP)·Jetpack Compose·Flutter의 locale 처리 코드 검증 보고서 원문 |
| `agent-reports/02-wpf-winui-qt-blink-gtk-maui-swiftui.md` | WPF·WinUI 3·Qt·Chromium Blink·GTK 4·.NET MAUI 코드 검증과 SwiftUI/UIKit 문서 확인 보고서 원문 |
| `agent-reports/03-design-draft-adversarial-review.md` | 첫 설계 초안(C안: dali-ui View별 effective 캐시)에 대한 독립 반증 검토 원문. 이 검토로 C안을 철회함 |
| `evidence/ext/` | 위 보고서들이 인용한 외부 소스 원본 사본(커밋 SHA 고정). `MANIFEST.txt`에 파일별 저장소·SHA |
| `evidence/scripts/confluence-md.py`, `confluence-wiki.py` | 설계 요약 문서 → Confluence Markdown 판 → wiki markup 판 변환 스크립트(`python3 <script> <입력> <출력>`) |
| `evidence/scripts/` | 원본을 받을 때 쓴 스크립트(`fetch-ext-*.sh`, `appledoc.py`)와 Android/Compose/Flutter 파일 목록(`saved-files-locale.txt`) |
| `evidence/trees/` | 원본 저장소의 파일 트리 목록(파일 위치 검색용) |
| `experiments/gettext-thread-test/` | glibc 스레드별 gettext 실험(보고서 9.1). `t.c`, `ko.po`, `en.po`, 생성된 `locale/*/LC_MESSAGES/demo.mo` |
| `agent-reports/04-final-design-adversarial-review.md` | 최종 설계(A안, 8–11장) 2차 독립 검토 원문. 검증 결과는 본 보고서 12장 |
| `evidence/ext/w3c/` | W3C 문서 사본(2026-12-04 받음): HTML 4.01 8장, i18n Q&A "Structural markup and right-to-left text in HTML", "Strings on the Web". 본 보고서 12.15 근거 3 |
| `evidence/ext/qtdeclarative/commits/` | Qt 커밋 `6b687ad7ec46` 메시지(GitHub API, 2026-12-04 받음): Qt 6.2에서 Control locale과 배치 방향 연동을 뺀 이유. 본 보고서 12.15 근거 4 |
| `evidence/ext/chromium/base/i18n/rtl.cc` | Chromium UI 방향 판정 코드(2026-12-04 받음, 다른 chromium 사본과 같은 SHA). 본 보고서 12.17 |
| `drafts/` | 보고서 작성 전 초안 3개. 본 보고서로 대체됨(참고용) |

## 다시 확인하는 방법

- 외부 인용: `grep -n` 으로 `evidence/ext/` 아래 파일을 바로 검색합니다. 원본을 다시 받으려면 보고서 부록 A의 SHA로 `raw.githubusercontent.com/<org>/<repo>/<sha>/<path>`를 받습니다.
- 실험: `cd experiments/gettext-thread-test && gcc -O1 -pthread -o t t.c && ./t $PWD/locale`
  - 필요 조건: `ko_KR.utf8`, `en_US.utf8` locale 설치
  - 결과 해석: 보고서 9.1

## 주의

- `agent-reports/01`, `02`는 조사 에이전트가 원본 줄 번호와 함께 작성한 결과입니다. 본 보고서에서 ★ 표시한 인용만 원본에서 다시 확인했습니다.
- `agent-reports/03`과 `drafts/`는 철회된 C안 기준입니다. 최종 설계는 설계 요약 문서를, 바꾼 기록은 본 보고서 12장을 보세요.
