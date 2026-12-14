### Summary
- dali-ui 같은 라이브러리가 actor subtree를 애플리케이션과 다른 language로 보여 줄 때 쓰는 integration API Integration::Translation::GetText() / GetPluralText()를 추가합니다. 호출할 때마다 language를 받아 gettext 메시지를 번역합니다.
- 앱이 직접 부르는 API가 아니라 actor의 language를 아는 라이브러리가 부르는 API라서 integration API로 둡니다.
- adaptor 코드는 환경변수(LANGUAGE 등)나 locale을 바꾸지 않습니다. Tizen에서는 app-core의 조회 API를 쓰고, Ubuntu 계열과 Windows에서는 adaptor가 .mo 파일을 직접 읽습니다.

### Why
- gettext의 dgettext() / dngettext()는 프로세스의 language(LANGUAGE 환경변수, LC_MESSAGES)로만 번역하고, 호출마다 language를 받는 함수가 없습니다.
- 호출할 때마다 LANGUAGE나 locale을 바꿨다가 되돌리면 프로세스 전체의 상태가 바뀝니다. 그동안 다른 thread와 다른 코드의 번역도 바뀌고 thread-safe하지도 않아서 이 방법은 쓰지 않습니다.
- Tizen은 app-core 1.29.0부터 language를 받는 조회 API(app_core_locale_manager_get_text() / get_plural_text())를 제공하므로 그것을 씁니다. 플랫폼이 제공하는 방법을 그대로 따르는 것입니다.
- 다른 OS에는 그런 API가 없어서, adaptor가 gettext와 같은 .mo 파일을 gettext와 같은 규칙으로 찾아 읽습니다. 앱이 gettext용으로 설치한 .mo 파일을 그대로 쓰므로 따로 준비할 것이 없습니다.

### How a message is translated
판단 순서
1. language가 ""이거나 애플리케이션 language면 dgettext() / dngettext()로 번역합니다.
2. 아니면 OS별 방법으로 그 language에서 찾습니다. Tizen은 app-core, Ubuntu 계열과 Windows는 .mo 파일입니다. .mo 파일은 프로세스 main thread에서만 읽고, 다른 thread에서는 dgettext()로 번역합니다. Android와 macOS는 찾지 않고 원문을 돌려줍니다.
3. 찾아서 번역이 있으면 번역문, 찾았지만 번역이 없으면 원문을 돌려줍니다. 찾는 것 자체를 할 수 없으면 dgettext()로 번역합니다. 단, Tizen에서 app-core가 오류를 돌려주면 원문을 돌려줍니다.

애플리케이션 language는 LocaleContext::GetLocaleName()입니다. 시스템 locale을 따르며, 프로세스의 gettext가 번역하는 language와 같습니다. domain이 ""이면 현재 기본 domain(textdomain())을 씁니다. app-core에는 ""를 그대로 넘기고, app-core도 프로세스의 기본 domain을 씁니다.

dgettext() / dngettext()로 번역하는 경우 (시스템 locale 기준)
- language가 ""이거나 애플리케이션 language와 같을 때. 지금 앱이 gettext로 번역하는 것과 결과가 같으므로 따로 찾지 않습니다. GetLocaleName()은 codeset('.' 뒤)을 뺀 이름이라 '.' 앞까지만 비교합니다. 애플리케이션 language가 ko_KR이면 "ko_KR.UTF-8"도 같은 language입니다.
- Ubuntu 계열과 Windows에서, 프로세스 main thread가 아닌 thread(예: UI-thread 모드의 UI thread)에서 불렀을 때
- 요청한 language를 찾아볼 수 없을 때. 이 API가 없을 때 보이던 텍스트로 돌아가는 것입니다.
  - Tizen: 조회 API가 없는 app-core로 빌드한 경우
  - .mo: 파일 이름이 될 수 없는 domain, 있지만 열 수 없는 catalog(권한 등), 잘못되었거나 32MiB보다 크거나 UTF-8이 아닌 catalog, 0으로 나누는 Plural-Forms 식, 메모리 부족

app-core API로 번역하는 경우 (Tizen)
- language가 ""도 애플리케이션 language도 아니고, app-core에 app_core_locale_manager_get_text() / get_plural_text()가 있을 때. domain과 language를 받은 그대로 넘기고, 돌려받은 텍스트를 그대로 돌려줍니다.
- 어느 thread에서나 부릅니다. UI-thread 모드에서는 event thread가 프로세스 main thread가 아니어서, main thread로 제한하면 이 모드에서는 다른 language를 쓸 수 없기 때문입니다. app-core의 이 API는 어느 thread에서나 부를 수 있습니다.
- API가 있는지는 빌드할 때 app_core_base.h의 선언으로 확인합니다(APP_CORE_LOCALE_TEXT_AVAILABLE). 버전 대신 선언을 보는 것은 backport된 app-core도 찾기 위해서입니다.
- 참고: LANGUAGE와 다른, 설치된 language를 처음 조회하면 app-core가 프로세스의 LANGUAGE를 비웁니다. 그 뒤 프로세스의 gettext는 LC_MESSAGES를 따릅니다. adaptor가 아니라 app-core가 하는 동작입니다.

.mo 파일을 읽어 번역하는 경우 (Ubuntu, LIBUV_X11, GLIB_X11, Windows)
- language가 ""도 애플리케이션 language도 아니고, 프로세스 main thread에서 불렀을 때
- gettext와 같은 파일을 같은 순서로 찾습니다. 파일은 bindtextdomain(domain, nullptr)이 돌려주는 directory 아래의 "이름/LC_MESSAGES/domain.mo"이고, 이름은 ko_KR이면 ko_KR.UTF-8, ko_KR.utf8, ko_KR, ko.UTF-8, ko.utf8, ko 순서입니다. 앞 catalog에 메시지가 없으면 다음 catalog에서 찾습니다.
- 읽은 catalog는 경로별로 cache합니다. domain을 다른 directory에 다시 bind하면 경로가 바뀌므로 바로 새 catalog를 씁니다.

원문(msgid)을 그대로 돌려주는 경우
- Tizen: app-core가 원문을 돌려줄 때. 번역이 없을 때이며, 설치되지 않은 language나 locale 이름이 아닌 값(예: "ko-KR")도 여기에 해당합니다. 이 두 경우에는 app-core가 에러 로그를 남깁니다.
- Tizen: app-core가 오류를 돌려줄 때(예: app-core 애플리케이션 밖에서 부른 경우). 애플리케이션 language가 아닌 language를 요청했으므로 번역이 없을 때와 같이 처리합니다. 이때 adaptor의 에러 로그는 language나 오류 코드가 바뀔 때만 남깁니다.
- .mo: 어느 catalog에도 번역이 없거나 그 language의 catalog가 없을 때. language가 locale 이름 형식인지는 검사하지 않으므로 "ko-KR"도 그 이름의 directory를 찾고, 보통은 없어서 원문이 됩니다.
- .mo: language가 "C"나 "POSIX"일 때. gettext도 번역하지 않습니다.
- .mo: language가 directory 이름이 될 수 없을 때('/', '\', NUL이 있거나 "."나 ".."). language로 파일 경로를 만들기 때문에, "../" 같은 값으로 bind된 directory 밖의 파일을 읽지 못하게 하려는 것입니다.
- Android, macOS: 언제나. gettext가 없고, 이번 범위 밖입니다.
- 원문은 GetText()면 resourceId입니다. GetPluralText()면 quantity가 1일 때 resourceId, 아니면 pluralResourceId입니다(app-core와 같은 규칙).
- resourceId(GetPluralText()는 pluralResourceId도)가 비어 있으면 원문 대신 빈 문자열을 돌려줍니다.

### Changes
- integration-api/localization/translation.h/.cpp: 새 integration API와 위 동작 문서. 헤더는 integration-api/localization/에 설치합니다.
- internal/localization/: 새 모듈. module-list.cmake에 등록하고, 7개 profile이 localization/file.list의 profile별 목록을 씁니다. 구성은 clipboard 모듈과 같습니다.
  - common/translation-impl.*: 위 판단 순서와, 조회 결과에 따라 번역문, 원문, dgettext() 번역 중 하나를 고르는 SelectText
  - common/translation-backend.h: OS별 구현이 정의하는 함수와 조회 결과(TRANSLATED, NOT_FOUND, FAILED)
  - common/translation-gettext.cpp: dgettext() / dngettext() 번역 (Tizen, Ubuntu 계열, Windows)
  - tizen/translation-impl-tizen.cpp: app-core 조회
  - common/mo-catalog.*, common/translation-mo.cpp: .mo parser와 이를 쓰는 조회 (Ubuntu 계열, Windows). 양쪽 byte order와 revision을 처리하고 Plural-Forms 식을 계산합니다.
  - generic/translation-impl-generic.cpp: Android, macOS용. 언제나 원문을 돌려줍니다.
- deps-check.cmake: app-core 조회 API 선언 검사. windows-profile.cmake: libintl 링크. dali-adaptor.spec: integration-api/localization/* 패키징
- utc-Dali-Translation.cpp: UTC 30개. .mo parser, 복수형 식, catalog 검색 순서, 처리 순서(호출할 때마다 현재 애플리케이션 language와 비교하는지 포함), 실패와 번역 없음의 구분, 경로로 쓸 수 없는 language와 형식이 다른 language, cache, 읽을 수 없는 catalog를 검사합니다.
- 확인 범위: Ubuntu에서는 이전 버전을 빌드하고 UTC 29개를 실행해 통과했고, 그 뒤의 변경(UTC 1개 추가, app-core 1.29.0 대응)은 문법 검사만 했습니다. Tizen 구현(app-core 1.29.0 헤더)과 generic 구현도 문법 검사만 했고, Tizen, Windows, Android, macOS 빌드는 확인하지 못했습니다.

### Examples
    #include <dali/integration-api/localization/translation.h>

    // Text of a subtree whose language is "ko_KR".
    std::string title = Dali::Integration::Translation::GetText("IDS_TITLE", "myapp", "ko_KR");

    // Plural form selected by the catalog's Plural-Forms rule.
    std::string files = Dali::Integration::Translation::GetPluralText("IDS_FILE", "IDS_FILES", count, "myapp", "ru_RU");

🤖 Generated with [Claude Code](https://claude.com/claude-code)
