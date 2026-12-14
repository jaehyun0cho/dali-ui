### Summary
- dali-ui 같은 라이브러리가 actor subtree를 애플리케이션과 다른 language로 보여 줄 때 쓰는 integration API `Integration::Translation::GetText()` / `GetPluralText()`를 추가합니다. 호출할 때마다 language를 받아 gettext 메시지를 번역합니다.
- Tizen은 app-core 1.29.0의 조회 API를 쓰고, Ubuntu 계열과 Windows는 adaptor가 .mo 파일을 직접 읽습니다. adaptor는 환경변수나 locale을 바꾸지 않습니다.
- 다른 language를 요청하면 그 language의 번역문을, 없으면 원문(msgid)을 돌려줍니다. OS와 관계없이 같은 규칙입니다.

### Why
- `dgettext()`는 프로세스의 language로만 번역하고, 호출마다 language를 받는 함수가 없습니다. 호출할 때마다 `LANGUAGE`나 locale을 바꾸면 다른 thread를 포함한 프로세스 전체가 영향을 받고 thread-safe하지도 않아서 이 방법은 쓰지 않습니다.
- Tizen은 app-core가 제공하는 조회 API(`app_core_locale_manager_get_text()` / `get_plural_text()`)를 씁니다. 다른 OS에는 그런 API가 없어서, 앱이 설치한 .mo 파일을 adaptor가 gettext와 같은 규칙으로 읽습니다.
- 같은 요청에는 OS와 관계없이 같은 결과가 나오도록 .mo parser를 Tizen(glibc) 결과에 맞췄습니다. 다만 **glibc의 결함이나 한계는 따라 하지 않습니다.** 따라 하면 glibc가 나중에 고쳐졌을 때 Tizen만 조용히 번역하게 되기 때문입니다. .mo parser가 번역하지 않는 것은 보안·안전 때문이거나 올바른 번역을 만들 수 없는 경우뿐입니다.

### How a message is translated

```mermaid
flowchart LR
    call(["GetText()<br/>GetPluralText()"]) --> appLang{"language가 빈 문자열<br/>또는 애플리케이션 language?"}
    appLang -->|예| gettext["dgettext() / dngettext()<br/>시스템 locale 기준 번역"]
    appLang -->|아니오| os{"OS"}
    os -->|"Ubuntu 계열, Windows"| mo[".mo 파일 조회"]
    os -->|Tizen| api{"app-core에<br/>조회 API가 있음?"}
    api -->|없음| gettext
    api -->|있음| appcore["app-core 조회"]
    mo -->|번역 있음| translated["번역문"]
    mo -->|그 밖| msgid["원문 (msgid)"]
    appcore -->|번역 있음| translated
    appcore -->|그 밖| msgid
```

- **애플리케이션 language**(`LocaleContext::GetLocaleName()`, 시스템 locale)나 `""`를 요청하면 `dgettext()`로 번역합니다. `.` 앞까지만 비교하므로 `ko_KR`과 `"ko_KR.UTF-8"`은 같은 language입니다.
- **다른 language**는 Tizen은 app-core로, 그 밖의 OS는 .mo 파일에서 찾습니다. 번역이 없으면 원문을 돌려주는데, `GetPluralText()`는 `quantity`가 1이면 `resourceId`, 아니면 `pluralResourceId`입니다. app-core가 오류를 돌려줘도 원문입니다.
- **예외:** 조회 API가 없는 app-core로 빌드한 Tizen은 다른 language도 `dgettext()`로 번역합니다. Android와 macOS는 gettext가 없어서 언제나 원문입니다(이번 범위 밖).
- **인자:** gettext·app-core처럼 C 문자열로 다루므로 첫 NUL에서 끝납니다. ID가 비어 있으면 빈 문자열을, `domain`이 `""`이면 기본 domain을 씁니다.
- **thread:** event thread에서 부릅니다. thread에 따라 번역 방법을 바꾸지 않습니다. UI-thread 모드는 Tizen에만 있고, app-core 조회는 어느 thread에서나 됩니다.

#### .mo 파일을 읽는 방법 (Ubuntu 계열, Windows)
- **검색 순서:** gettext와 같은 파일을 같은 순서로 찾습니다. 위치는 `bindtextdomain(domain, nullptr)` directory 아래의 `<이름>/LC_MESSAGES/<domain>.mo`입니다.
  - `ko_KR`이면 `ko_KR.UTF-8` → `ko_KR.utf8` → `ko_KR` → `ko.UTF-8` → `ko.utf8` → `ko` 순서입니다.
  - `sr_RS@latin`이면 app-core처럼 `sr_RS.UTF-8@latin`으로 바꿔 이름 12개를 찾습니다.
- **쓸 수 없는 catalog:** 형식이 잘못되었거나, 지금 열 수 없거나, charset을 알 수 없는 catalog는 건너뛰고 다음 catalog에서 찾습니다. 열지 못한 catalog는 다음 조회 때 다시 열어 봅니다.
- **charset:** UTF-8이 아닌 catalog는 iconv로 변환합니다(Windows는 GNU libiconv). 변환할 수 없는 번역은 쓰지 않습니다.
  - glibc가 UTF-8로 보는 이름(`UTF-8`, `UTF8`, `ISO-IR-193`, `//TRANSLIT` 접미사 등)과 뜻이 분명한 표기(`UTF_8`, `us_ascii`)는 iconv 없이 판단하므로 Windows에서도 결과가 같습니다.
- **`Plural-Forms`:** 재귀 없이 미리 만든 계산 순서로 계산하므로 깊이 한도가 없습니다. `?:`, `&&`, `||`는 필요한 쪽만 계산합니다.
- **번역하지 않는 language:** `C`·`POSIX`와 directory 이름이 될 수 없는 language(`/`, `.`, `..`; Windows는 `\`도)는 번역하지 않습니다.
- **크기와 cache:** catalog 크기 제한은 없고, 읽은 catalog는 경로별로 cache합니다. 메모리가 모자라면 원문을 돌려줍니다.

#### Tizen과 결과가 다른 경우
Tizen 칸은 app-core 1.29.0 코드와, app-core와 같은 순서로 glibc 2.42를 부른 시험으로 확인한 결과입니다.

| 상황 | Tizen | .mo | 구분 |
|---|---|---|---|
| 열 수 없던 catalog가 나중에 읽을 수 있게 됨 | 다시 열지 않음 | 다시 열어 번역 | glibc 결함·한계 |
| glibc가 모르는 UTF-8·ASCII 표기 (`UTF_8`, `U.T.F.8`, `us_ascii`) | 건너뜀 | 번역 | glibc 결함·한계 |
| UTF-16·UCS-2·UTF-32 catalog, shift 상태로 끝나는 ISO-2022-KR 번역문 | 끝의 NUL까지 변환하다 실패해 버림 | 번역 | glibc 결함·한계 |
| 48바이트보다 작은 catalog, hash table이 없는 minor revision catalog | 건너뜀 | 번역 | glibc 결함·한계 |
| hash table을 0으로 채운 catalog, hash table 없이 정렬되지 않은 표 | 메시지를 (일부) 찾지 못함 | 모두 찾음 | glibc 결함·한계 |
| 위치가 파일 밖인 항목 (잘린 파일 등) | 잘린 번역문을 그대로 돌려주거나 SIGSEGV | 그 항목만 빼고 번역 ¹ | glibc 결함·한계 |
| glibc parser 한도를 넘는 `Plural-Forms` 식 (괄호 9996단계, `?:` 약 2500단계 이상) | 기본 규칙 `n != 1` | 식을 계산 | glibc 결함·한계 |
| 항이 아주 많은 `Plural-Forms` 식 (예: 100만 개) | SIGSEGV | 식을 계산 | glibc 결함·한계 |
| `ko_KR.utf8`처럼 codeset을 정규화한 directory에만 있는 catalog | 프로세스의 첫 조회에서만 찾음 | 언제나 찾음 | glibc 결함·한계 |
| system locale로 만들 수 없는 language (설치되지 않음, `ko-KR`) | 원문 | catalog가 있으면 번역 | app-core 한계 |
| `/`가 들어간 domain (`x/t`, `../t`; Windows는 `x\t`도) | 그 경로의 파일을 읽음 | 원문 | 보안: bind된 directory 밖을 읽지 않음 |
| 실제로 0으로 나누게 되는 `Plural-Forms` 식 | SIGFPE | 그 catalog의 복수형을 쓰지 않음 | 안전 |
| system-dependent 영역에만 있는 메시지 (msgfmt 0.22 미만, `--no-redundancy`, 64-bit glibc의 FAST16·FAST32 매크로) | 번역 | 찾지 못함 | .mo 한계 (필요하면 따로 지원) |

¹ header나 descriptor 표가 파일 밖이면, 또는 header를 찾지 못했는데 원문이 파일 밖인 항목이 있으면 올바른 번역을 보장할 수 없으므로 catalog 전체를 쓰지 않습니다.

> [!NOTE]
> Tizen에서 `LANGUAGE`와 다른, 설치된 language를 처음 조회하면 app-core가 프로세스의 `LANGUAGE`를 비웁니다. 그 뒤 프로세스의 gettext는 `LC_MESSAGES`를 따릅니다. adaptor가 아니라 app-core가 하는 동작입니다.

### Changes

| 파일 | 변경 |
|---|---|
| `dali/integration-api/localization/translation.h`, `translation.cpp` | 새 integration API와 동작 문서 |
| `dali/internal/localization/common/translation-impl.*`, `translation-backend.h` | 인자를 첫 NUL에서 끊고 번역 방법과 결과(`SelectText`)를 고름. OS별 backend 함수 선언 |
| `dali/internal/localization/common/translation-gettext.cpp` | `dgettext()` / `dngettext()` 번역 |
| `dali/internal/localization/tizen/translation-impl-tizen.cpp` | app-core 조회 |
| `dali/internal/localization/common/mo-catalog.*`, `translation-mo.cpp` | .mo parser(byte order·revision, `Plural-Forms`, iconv 변환, 깨진 항목 처리)와 catalog 검색·cache |
| `dali/internal/localization/generic/translation-impl-generic.cpp` | Android, macOS: 언제나 원문 |
| `dali/internal/localization/file.list`, `dali/integration-api/file.list`, `build/tizen/*`, `packaging/dali-adaptor.spec` | 모듈 등록(7개 profile), app-core 조회 API 선언 검사(backport도 찾도록 버전 대신 선언을 봄), Windows의 libintl·libiconv 링크, 헤더 설치·패키징 |
| `automated-tests/src/dali-adaptor-internal/utc-Dali-Translation.cpp`, `CMakeLists.txt` | UTC 43개: .mo 형식과 깨진 catalog, charset, `Plural-Forms`, catalog 검색 순서, 처리 순서, 위 표의 차이 |

**확인 범위**: Ubuntu(Debug)로 빌드하고 `utc-Dali-Translation.cpp`의 UTC 43개를 모두 실행해 통과했습니다. Tizen(조회 API 있음/없음)과 generic 구현, 그리고 Windows 분기(`-D_WIN32`)는 문법 검사만 했습니다. Tizen, Windows, Android, macOS 빌드는 확인하지 못했습니다.

### Examples
```cpp
#include <dali/integration-api/localization/translation.h>

// Text of a subtree whose language is "ko_KR".
std::string title = Dali::Integration::Translation::GetText("IDS_TITLE", "myapp", "ko_KR");

// Plural form selected by the catalog's Plural-Forms rule.
std::string files = Dali::Integration::Translation::GetPluralText("IDS_FILE", "IDS_FILES", count, "myapp", "ru_RU");
```

🤖 Generated with [Claude Code](https://claude.com/claude-code)
