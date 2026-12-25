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
tools/make-hpkg.sh x86_64        # dist/roca-1.0.0-1-x86_64.hpkg
```

RenkuOS에서 `haiku_devel`이 설치되어 있으면 `make`로도 빌드됩니다(gcc2
하이브리드에서는 `setarch x86 make`).

## 쓰는 법

- **프로젝트 > 프로젝트 추가…**(Alt-O)로 폴더를 고릅니다. R oca 아이콘에 폴더를
  끌어다 놓거나 명령줄로 줘도 됩니다: `"R oca" ~/src/app`.
- **프로젝트의 탭은 처음 선택할 때 열립니다.** 시작할 때 프로젝트마다 Claude
  Code를 한꺼번에 띄우면 작은 머신에는 부담이 크기 때문입니다.
- **첫 탭 Claude**는 프로젝트 폴더에서 `claude`를 실행합니다. Claude가 끝나면 그
  탭은 같은 폴더의 셸이 됩니다(`claude --continue`로 대화를 이어갈 수 있습니다).
  **프로젝트 > 새 Claude 탭**(Shift-Alt-T)으로 하나 더 켤 수 있습니다.
- **+** 또는 **Alt-T**는 프로젝트 폴더에서 셸을 엽니다. 탭의 **×**, 가운데 버튼
  클릭, **Alt-W**로 닫습니다. 그 탭에서 프로그램이 아직 돌고 있으면 먼저 묻습니다.
- **Alt-→ / Alt-←**로 탭을 옮겨 다닙니다. **Alt-C**는 선택한 글자를
  복사하고, **Alt-V**는 붙여넣고, **Alt-A**는 모두 선택합니다.
- **URL을 클릭하면** 브라우저가 열립니다. 여러 줄에 걸친 URL도 됩니다.
- 터미널은 Haiku의 Terminal이므로 Terminal 설정(글꼴, 색, 인코딩)을 그대로
  씁니다. Terminal의 환경설정에서 바꾸세요.

![프로젝트 폴더에서 열린 셸 탭](screenshots/shell-tab.png)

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

## 라이선스

MIT, [LICENSE](LICENSE)를 보세요. `src/term/`의 터미널은 Haiku의 Terminal이며
역시 MIT이고, 파일마다 저작권 표시가 있습니다.

Anthropic과 관계없는 프로젝트입니다. Claude Code는 Anthropic의 것이며 그 약관을
따릅니다.
