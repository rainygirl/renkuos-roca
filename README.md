<img src="icon.png" width="64" align="left" alt="">

# R oca for RenkuOS

[한국어](README.ko.md)

Your projects in one window. Each project opens in its own folder: the first
tab runs **Claude Code**, and **+** opens a shell in the same folder. R oca
watches Claude through its hooks and tells you when Claude is **waiting for
your answer** and when it **has finished**: in the project list, on the tab,
in a strip under the terminal and, when you are looking elsewhere, with a
notification.

![Claude asking for permission in a project; the list and the strip say it is waiting](screenshots/waiting.png)

## Requirements

RenkuOS (or Haiku) on x86_64, 32-bit x86 (x86_gcc2) or arm64.

Claude Code itself is not part of R oca. Install it with
[renkuos-claude-cli](https://github.com/rainygirl/renkuos-claude-cli), which
puts `claude` on the PATH. Without it the first tab says so and stays a shell.

## Install

From the RenkuOS package repository (pkgman.rainygirl.com):

| | |
| --- | --- |
| x86_64, arm64 | `pkgman install roca` |
| x86_gcc2 | `pkgman install roca_x86` |

then start **R oca** from Deskbar -> Applications. Then install Claude Code:

```sh
curl -fsSL https://raw.githubusercontent.com/rainygirl/renkuos-claude-cli/main/install.sh | sh
```

### From source

On a workstation with Docker and the RenkuOS build containers:

```sh
tools/cross-build.sh x86_64      # or arm64, x86_gcc2
tools/make-hpkg.sh x86_64        # dist/roca-1.0.0-1-x86_64.hpkg
```

On RenkuOS itself, with `haiku_devel` installed, `make` builds it too (on a
gcc2 hybrid, `setarch x86 make`).

## Using it

- **Project > Add project…** (Alt-O) picks a folder. Folders can also be
  dropped on R oca's icon or given on the command line: `"R oca" ~/src/app`.
- **A project's tabs open the first time you select it**, not at start-up:
  one Claude Code per project at once would be a lot for a small machine.
- **The first tab, Claude**, runs `claude` in the project's folder. When
  Claude exits the tab becomes a shell there (`claude --continue` picks the
  conversation up again). **Project > New Claude tab** (Shift-Alt-T) starts
  another.
- **+** or **Alt-T** opens a shell in the project's folder. **×** on a tab, a
  middle click, or **Alt-W** closes it; you are asked first if a program is
  still running in it.
- **Alt-→ / Alt-←** switch tabs. **Alt-C** copies the selected text, **Alt-V**
  pastes, **Alt-A** selects all.
- **A click on a URL** opens it in the browser, also when it runs over several
  lines.
- The terminal is Haiku's Terminal, so it uses Terminal's own settings: font,
  colours, encoding (set them in Terminal's preferences).

![A shell tab, opened in the project's folder](screenshots/shell-tab.png)

## What it tells you

| Light | Strip | When |
| --- | --- | --- |
| grey | Starting Claude Code… / Claude Code is ready. | the tab started; Claude's session began |
| blue | Claude is working… | a prompt went in, a tool ran |
| orange | **Claude is waiting for your answer.** | a permission prompt, or a question for you |
| green | **Claude has finished.** | the turn ended |
| red | **Claude stopped with an error.** | the turn ended on an API error |

Waiting, finished and error also sound a system beep ("R oca: Claude is
waiting", "R oca: Claude finished"; set or silence them in the Sounds
preferences) and, unless that project is already in front of you, send a
notification. Clicking the notification brings R oca forward with that
project selected.

How it knows: the Claude tab runs `claude --settings
~/config/settings/ROca/claude-settings.json`. That file holds Claude Code
hooks (SessionStart, UserPromptSubmit, PreToolUse for AskUserQuestion,
PermissionRequest, PostToolUse, Stop, StopFailure, SessionEnd) that run
`"R oca" --hook <state>`, which passes the state to the running R oca and
exits. Your own `~/.claude/settings.json` is not touched, and `claude` run
by hand in a shell tab is not watched.

The menus and messages follow the system language: English, Korean, Japanese
and Italian.

![The same, in Korean](screenshots/korean.png)

## Tested

2026-12-23, with Claude Code 2.1.112 from renkuos-claude-cli, against a
stand-in for the Messages API on the host (so no account was used):

- **x86_64**, RenkuOS hrev60072+221 in QEMU: the Claude tab starting, ready,
  working, a permission prompt (waiting), approving it (working, then
  finished, and the file it made is there), an API error (error), the
  notification for a project that is not in front, `--select`, a shell tab
  in the project's folder, folders from the command line, the Korean
  interface.
- **x86_gcc2**, RenkuOS VAIO P image 2026.12.15-2 in QEMU: ready, waiting,
  approving, finished, Alt-T (a shell in the project's folder), Alt-←.
- **arm64**, RenkuOS CI image hrev60072+2419 in QEMU, with nodejs_bin
  24.21.0-4: ready, waiting, approving, finished, Alt-T (a shell in the
  project's folder).

## License

MIT, see [LICENSE](LICENSE). The terminal in `src/term/` is Haiku's
Terminal, also MIT, with its own copyright notices.

Not affiliated with Anthropic. Claude Code is Anthropic's, under its own
terms.
