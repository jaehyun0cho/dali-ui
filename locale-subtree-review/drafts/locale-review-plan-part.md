## 6. 도입 단계, 테스트, 열린 질문, 위험

### 6.1 단계적 도입

| 단계 | 저장소 | 내용 | 동작 변화 |
|---|---|---|---|
| P0 | dali-adaptor | `DevelLocalization::GetLocalizedString`(시스템 API 래핑, 미지원 플랫폼은 `false`), `GetLocaleDirection`, FontClient 언어 오버로드(기존 함수는 현행 유지) | 없음(새 API만) |
| P1 | dali-ui | `LocaleId`/registry, View API, 윈도우 기본값, 해석·전파(E1–E6), binding의 effective-locale 번역, `LocaleChangedSignal` | override를 쓰는 앱만. **이 단계만으로 subtree별 번역 문자열이 동작**(텍스트 렌더링은 애플리케이션 locale 기준 그대로) |
| P2 | dali-ui text (+P0 오버로드 사용) | 5.7 전체 | 텍스트 담당자 승인 후 |
| P3 | 선택 | 방향 연동(5.8), 접근성 locale 보고, markup `lang` span(F안) | 별도 결정 |

P1을 P2와 분리하는 이유: 번역은 이미 binding 구조가 있어 범위가 작고(2.2), 텍스트는 캐시 구조 변경이 필요하며 승인 절차가 따로 있기 때문입니다(I9).

### 6.2 테스트 계획 (UTC)

- 해석 순서: 명시 > 조상 View > 윈도우 > 애플리케이션, non-View actor 통과, 빈 값으로 INHERIT 복귀, 잘못된 태그 거부.
- 전파: 명시 locale 자식에서 prune, 실제로 바뀐 View만 signal 1회, 해당 View의 binding만 재번역.
- reparent: 다른 locale 부모로 이동 시 1회, 같은 locale 부모로 이동 시 0회, 이동 중 콜백에서 트리를 바꾸는 재진입.
- off-scene: 캐시 미사용, 연결 시 통지.
- fast path: override 0개일 때 기존 `RefreshBindings`/`OnLocaleChanged` 동작이 그대로인지.
- 윈도우: 두 윈도우의 서로 다른 locale, 윈도우 소멸 시 정리.
- 번역: test adaptor의 `DevelLocalization` stub로 전달된 `(locale, domain, id)` 검증, 복수형 미지원 경로.
- 텍스트(P2): 언어별 shaping/fallback 호출 인자와 캐시 key 검증. 특정 폰트의 크기·줄 수 같은 메트릭 기대값은 쓰지 않음(같은 컨트롤 기준 비교).
- 추가 코드 라인의 patch coverage 90% 기준 충족.

### 6.3 열린 질문 (결정 필요)

1. API 위치: 공개 `View` 메서드인가, `UiScalePolicy`처럼 `extension-api` 자유함수인가(`ui/extension-api/view.h:432`).
2. 시스템 번역 API의 정확한 형태: domain(패키지) 인자, 복수형 지원, 동기/비동기(IPC라면 결과 캐시 필요), 태그 형식. 현재 DALi 프로세스 locale은 `ko_KR` 형식입니다(`adaptor/internal/system/common/locale-context.cpp:70-80`, `application-devel.h:129`의 예시 "en_US", "ko_KR"). BCP 47(`ko-KR`)과의 정규화 규칙을 정해야 합니다.
3. locale이 방향까지 바꾸게 할지(5.8).
4. `LayoutDirectionMode::LOCALE`을 effective locale 기준으로 바꿀지.
5. hyphenation이 지금 항상 `en_US`인 기존 한계를 같이 고칠지.
6. 접근성에 View별 locale을 보고할지(bridge는 현재 프로세스 locale, `bridge-accessible.cpp:58-64`).

### 6.4 위험

- **텍스트 단계(P2)의 수용**이 가장 큰 일정 위험입니다.
- font fallback 캐시가 언어 수만큼 늘어나는 메모리.
- 시스템 API가 동기 IPC라면 binding 적용 시 블로킹 → `(locale, domain, id)` 결과 캐시 필요.
- adaptor `ClearCacheOnLocaleChanged`는 애플리케이션 locale이 바뀔 때 언어별 캐시까지 모두 지웁니다(`font-client-plugin-cache-handler.cpp:378-`). 정확성 문제는 아니고 비용 문제입니다.
