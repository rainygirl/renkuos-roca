<img src="icon.png" width="64" align="left" alt="">

# RenkuOS용 R oca

[English](README.md)

프로젝트를 한 창에서 다룹니다. 프로젝트마다 그 폴더에서 열리고, 첫 탭에서
**Claude Code**가 켜지며, **+**를 누르면 같은 폴더에서 셸이 열립니다. R oca는
Claude의 훅으로 상태를 받아서, Claude가 **답변을 기다릴 때**와 **일을 마쳤을 때**
알려 줍니다. 프로젝트 목록, 탭, 터미널 아래 안내줄에 표시하고, 다른 곳을 보고
있으면 알림도 띄웁니다.

![프로젝트에서 Claude가 권한을 묻는 중. 목록과 안내줄에 답변 대기가 표시됩니다](screenshots/waiting.png)

## 필요한 것

x86_64, 32비트 x86(x86_gcc2), arm64의 RenkuOS(또는 Haiku).

Claude Code는 R oca에 들어 있지 않습니다.
[renkuos-claude-cli](https://github.com/rainygirl/renkuos-claude-cli)로 설치하면
`claude`가 PATH에 생깁니다. 없으면 첫 탭이 그렇다고 알려 주고 셸로 남습니다.

## 설치

RenkuOS 패키지 저장소(pkgman.rainygirl.com)에서:

| | |
| --- | --- |
| x86_64, arm64 | `pkgman install roca` |
| x86_gcc2 | `pkgman install roca_x86` |

Deskbar → Applications에서 **R oca**를 실행합니다. 그다음 Claude Code를
설치합니다:

```sh
curl -fsSL https://raw.githubusercontent.com/rainygirl/renkuos-claude-cli/main/install.sh | sh
```

### 소스에서 빌드

Docker와 RenkuOS 빌드 컨테이너가 있는 작업용 컴퓨터에서:

```sh
tools/cross-build.sh x86_64      # 또는 arm64, x86_gcc2
tools/make-hpkg.sh x86_64        # dist/roca-1.4.1-1-x86_64.hpkg
```

RenkuOS에서 `haiku_devel`이 설치되어 있으면 `make`로도 빌드됩니다(gcc2
하이브리드에서는 `setarch x86 make`).

## 쓰는 법

- **프로젝트 > 프로젝트 추가…**(Alt-O)로 폴더를 고릅니다. R oca 아이콘에 폴더를
  끌어다 놓거나 명령줄로 줘도 됩니다: `"R oca" ~/src/app`.
- **프로젝트의 탭은 처음 선택할 때 열립니다.** 시작할 때 프로젝트마다 Claude
  Code를 한꺼번에 띄우면 작은 머신에는 부담이 크기 때문입니다.
- **첫 탭 Claude**는 프로젝트 폴더에서 `claude`를 실행합니다. 그 폴더에서
  Claude Code와 나눈 대화가 있으면 마지막 대화를 이어갑니다(`claude --continue`).
  그래서 R oca를 다시 켜거나 재부팅해도 대화가 사라지지 않습니다. 처음이면 새
  대화로 시작합니다. Claude가 끝나면 그 탭은 같은 폴더의 셸이 되고, 거기서
  `claude`를 다시 켜도 R oca가 계속 상태를 지켜봅니다.
  **프로젝트 > 새 Claude 탭**(Shift-Alt-T)으로 하나 더 켤 수 있고, 첫 탭이 돌고
  있으면 새 대화로 시작합니다.
- **+** 또는 **Alt-T**는 프로젝트 폴더에서 셸을 엽니다. 탭의 **×**, 가운데 버튼
  클릭, **Alt-W**로 닫습니다. 그 탭에서 프로그램이 아직 돌고 있으면 먼저 묻습니다.
- **Alt-→ / Alt-←**로 탭을 옮겨 다닙니다. **Alt-C**는 선택한 글자를
  복사하고, **Alt-V**는 붙여넣고, **Alt-A**는 모두 선택합니다.
- **파일을 터미널에 끌어다 놓으면** 커서 자리에 경로가 입력됩니다. 전체
  경로이고, 필요하면 셸에 맞게 따옴표로 감싸며(`'/boot/home/my shot.png'`), 뒤에
  공백 하나를 붙이고 Enter는 누르지 않습니다. 끌어다 놓은 글(StyledEdit나
  브라우저에서)은 Alt-V처럼 붙여넣기로 들어갑니다. Claude 탭에서도 됩니다.
  스크린샷을 놓으면 Claude Code가 그림을 `[Image #1]`로 붙입니다. (Claude Code
  2.1.112는 Screenshot이 만드는 `screenshot1.png`처럼 공백이나 따옴표가 없는
  경로만 그렇게 하고, 다른 경로는 글로 남습니다. 그래도 Claude가 그 파일을 읽을
  수 있습니다.)
- **URL을 클릭하면** 브라우저가 열립니다. 여러 줄에 걸친 URL도 됩니다.
  로그인 페이지는 R Chromium에서 열리고(아래 참고, **프로젝트 > R Chromium으로
  로그인**), **프로젝트 > 모든 링크를 R Chromium으로 열기**를 켜면 모든 링크가
  R Chromium으로 갑니다.
- 터미널은 Haiku의 Terminal이므로 Terminal 설정(글꼴, 색, 인코딩)을 그대로
  씁니다. Terminal의 환경설정에서 바꾸세요.

![프로젝트 폴더에서 열린 셸 탭](screenshots/shell-tab.png)

## R Chromium에서 Claude 로그인

Haiku의 브라우저 WebPositive로는 Claude 로그인 페이지를 통과하지 못합니다
(Cloudflare 확인에서 멈추고, Google 로그인도 끝내지 못합니다). 그래서 R oca는
[R Chromium](https://github.com/rainygirl/renkuos-rchromium-arm64)이 설치되어
있으면(`pkgman install rchromium`, x86_gcc2에서는 `rchromium_x86`) 로그인
페이지를 R Chromium으로 보냅니다. **프로젝트 > R Chromium으로 로그인**은 기본으로
켜져 있고, 끄면 기본 브라우저를 씁니다.

"Continue with Google"에는 R Chromium 154.0.8036.0-38(arm64),
154.0.8036.0-29(x86_64), 114.0.5735.199-35(x86_gcc2) 이상이 필요합니다. 그
이전 버전은 Google이 거부했습니다("This browser or app may not be secure").

1. Claude 탭에서 `/login`을 실행하고(처음에는 Claude Code가 먼저 묻습니다)
   로그인 방법을 고릅니다.
2. Claude Code가 로그인 페이지를 R Chromium에서 엽니다. **Continue with
   Google**을 누르거나 이메일로 로그인합니다.
3. 로그인하면 R Chromium이 이 컴퓨터의 Claude Code
   (`http://localhost:<포트>/callback`)로 돌아가고 Claude Code 로그인이
   끝납니다. 그렇게 되지 않으면, Claude Code가 탭에 보여 주는 로그인 URL을
   클릭해 로그인한 다음 페이지에 나오는 코드를 탭에 붙여넣으세요.

원리: Claude 탭은 `BROWSER`를 R oca 자신으로 정해 `claude`를 실행합니다.
Claude Code는 페이지를 열 때 `$BROWSER <url>`을 실행합니다(없으면 Haiku에 없는
`xdg-open`을 시도하고 URL만 보여 줍니다). `"R oca" <url>`은 창을 열지 않고 그
주소를 연 뒤 바로 끝납니다. 로그인 페이지란 Claude와 Anthropic의 OAuth·로그인
페이지(`claude.com/cai/oauth/…`, `platform.claude.com/oauth/…`,
`claude.ai/login`)와 Google 계정 페이지(`accounts.google.com`)입니다. 설정을
켜면 이들은 R Chromium(시그니처 `application/x-vnd.rainygirl-RChromium`으로
찾음)으로 가고, 그 밖의 주소, 설정이 꺼져 있을 때의 모든 주소, R Chromium이
없을 때의 모든 주소는 기본 브라우저로 갑니다. **모든 링크를 R Chromium으로
열기**를 켜면 모든 주소가 R Chromium으로 갑니다. 두 설정이 모두 꺼져 있어도
Claude Code의 로그인 페이지는 URL만 보이는 대신 기본 브라우저에서
저절로 열립니다. Claude 탭에서는 사용자가 정한 `BROWSER`를 쓰지 않습니다.

## 알려 주는 것

| 불빛 | 안내줄 | 언제 |
| --- | --- | --- |
| 회색 | Claude Code를 켜는 중… / Claude Code가 준비되었습니다. | 탭이 열림, Claude 세션이 시작됨 |
| 파랑 | Claude가 일하는 중입니다… | 프롬프트가 들어감, 도구가 실행됨 |
| 주황 | **Claude가 답변을 기다리고 있습니다.** | 권한 요청이나 사용자에게 묻는 질문 |
| 초록 | **Claude가 일을 마쳤습니다.** | 차례가 끝남 |
| 빨강 | **Claude가 오류로 멈췄습니다.** | API 오류로 차례가 끝남 |

답변 대기, 완료, 오류일 때는 시스템 효과음도 냅니다("R oca: Claude is waiting",
"R oca: Claude finished". 소리 환경설정에서 바꾸거나 끌 수 있습니다). 그
프로젝트를 보고 있지 않으면 알림도 보냅니다. 알림을 누르면 R oca가 앞으로 나오고
그 프로젝트가 선택됩니다.

원리: Claude 탭은 `claude --settings
~/config/settings/ROca/claude-settings.json`으로 실행됩니다. 이 파일에는 Claude
Code 훅(SessionStart, UserPromptSubmit, AskUserQuestion용 PreToolUse,
PermissionRequest, PostToolUse, Stop, StopFailure, SessionEnd)이 들어 있고, 각
훅은 `"R oca" --hook <상태>`를 실행합니다. 이 명령은 실행 중인 R oca에 상태를
넘기고 바로 끝납니다. 사용자의 `~/.claude/settings.json`은 건드리지 않으며, 셸
탭에서 직접 실행한 `claude`는 추적하지 않습니다.

메뉴와 안내는 시스템 언어를 따릅니다: 영어, 한국어, 일본어, 이탈리아어.

![한국어 화면](screenshots/korean.png)

## 테스트

2026-12-23, renkuos-claude-cli로 설치한 Claude Code 2.1.112로, 호스트에 띄운
가짜 Messages API에 연결해서(계정은 쓰지 않음) 확인했습니다.

- **x86_64**, RenkuOS hrev60072+221, QEMU: Claude 탭 시작, 준비, 작업 중, 권한
  요청(답변 대기), 승인(작업 중을 거쳐 완료, 만든 파일도 확인), API 오류(오류),
  앞에 없는 프로젝트의 알림, `--select`, 프로젝트 폴더의 셸 탭, 명령줄로 준 폴더,
  한국어 화면.
- **x86_gcc2**, RenkuOS VAIO P 이미지 2026.12.15-2, QEMU: 준비, 답변 대기, 승인,
  완료, Alt-T(프로젝트 폴더의 셸), Alt-←.
- **arm64**, RenkuOS CI 이미지 hrev60072+2419, QEMU, nodejs_bin 24.21.0-4:
  준비, 답변 대기, 승인, 완료, Alt-T(프로젝트 폴더의 셸).

2026-12-25, R oca 1.2.0과 claude_code 2.1.112-2, QEMU, 계정 없이, 기본 설정으로:

- **arm64**(RenkuOS CI 이미지 hrev60072+2419, R Chromium 154.0.8036.0-38)와
  **x86_64**(RenkuOS hrev60072+221, R Chromium 154.0.8036.0-29): Claude 탭에서
  시작한 로그인이 R Chromium에서 Claude 로그인 페이지를 열었습니다. "Continue
  with Google"에 없는 주소를 넣자 Google이 "Couldn't find this account"라고
  답했습니다(브라우저가 막히지 않음). R Chromium이 localhost의 Claude Code 콜백에
  닿았고 Claude Code가 코드를 받았습니다(지어낸 코드라 교환은 예상대로 400 오류로
  끝남). arm64에서는 보여 준 URL 클릭도 R Chromium을 열었고, **R Chromium으로
  로그인**을 끄면 WebPositive에서 열렸습니다.
- **x86_gcc2**(VAIO P 이미지 2026.12.15-2, R Chromium 114.0.5735.199-35):
  Claude Code가 하듯 `"R oca" <로그인 URL>`을 실행하자 바로 끝나고 R Chromium
  실행기로 페이지가 열렸습니다. Claude Code 자체와 Google 페이지는 거기서 해 보지
  않았습니다(VM 디스크가 모자람).

2026-12-26, R oca 1.3.0, QEMU, Tracker의 파일과 StyledEdit의 글을 마우스로
끌어다 놓아서:

- **x86_64**(RenkuOS hrev60072+221, nodejs20 위의 Claude Code 2.1.112): Claude
  탭에 놓은 스크린샷이 `[Image #1]`이 되었고 창이 키보드를 받았습니다. 거기에
  놓은 두 줄짜리 글은 보내지지 않고 입력란에 남았습니다. 셸 탭에서는 공백이 든
  폴더의 `it's a "shot".txt`가
  `'/boot/home/drop test/it'\''s a "shot".txt'`로 입력되었고 `ls -l`이 그
  파일을 찾았습니다. 파일 세 개를 한꺼번에, 글도 확인했습니다.
- **x86_gcc2**(VAIO P 이미지 2026.12.15-2): 셸 탭에서 같은 것을 확인했습니다.
- **arm64**(RenkuOS CI 이미지 hrev60072+2419): nodejs_bin 24.21.0-4 위의 Claude Code
  2.1.112로 x86_64와 같은 것을 확인했습니다.

2026-12-26, R oca 1.4.0, x86_64(RenkuOS hrev60072+221) QEMU, claude_code
2.1.112-3과 대역 API: R oca를 끄고 다시 켜자 프로젝트의 Claude 탭이
`claude --continue`로 이전 대화를 보여 주었고, 경로에 공백이 있는 폴더도
같았습니다. 대화가 없던 폴더와 두 번째 Claude 탭은 새 대화로 시작했습니다.

호스트 테스트(어떤 링크가 어디로 가는지, 끌어다 놓은 경로를 어떻게 따옴표로
감싸는지): `c++ -Isrc tests/link_rules_test.cpp src/LinkRules.cpp && ./a.out`,
`c++ -Isrc tests/shell_quote_test.cpp src/ShellQuote.cpp && ./a.out`.

## 라이선스

MIT, [LICENSE](LICENSE)를 보세요. `src/term/`의 터미널은 Haiku의 Terminal이며
역시 MIT이고, 파일마다 저작권 표시가 있습니다.

Anthropic과 관계없는 프로젝트입니다. Claude Code는 Anthropic의 것이며 그 약관을
따릅니다.
