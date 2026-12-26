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
tools/make-hpkg.sh x86_64        # dist/roca-1.4.1-1-x86_64.hpkg
```

On RenkuOS itself, with `haiku_devel` installed, `make` builds it too (on a
gcc2 hybrid, `setarch x86 make`).

## Using it

- **Project > Add project…** (Alt-O) picks a folder. Folders can also be
  dropped on R oca's icon or given on the command line: `"R oca" ~/src/app`.
- **A project's tabs open the first time you select it**, not at start-up:
  one Claude Code per project at once would be a lot for a small machine.
- **The first tab, Claude**, runs `claude` in the project's folder. If
  Claude Code has talked in that folder before, it picks up the last
  conversation (`claude --continue`), so a restart or a reboot does not lose
  it; the first time it starts a new one. When Claude exits the tab becomes
  a shell there, and `claude` typed in it again is still watched (the hooks
  and the login page as before). **Project > New Claude tab** (Shift-Alt-T) starts another,
  with a new conversation while the first is running.
- **+** or **Alt-T** opens a shell in the project's folder. **×** on a tab, a
  middle click, or **Alt-W** closes it; you are asked first if a program is
  still running in it.
- **Alt-→ / Alt-←** switch tabs. **Alt-C** copies the selected text, **Alt-V**
  pastes, **Alt-A** selects all.
- **Drop files on the terminal** to type their paths at the cursor: full
  paths, quoted for the shell where needed (`'/boot/home/my shot.png'`), with
  a space after them and no Enter. Dropped text (from StyledEdit or a
  browser) goes in as a paste, as with Alt-V. This works in the Claude tab
  too: drop a screenshot on it and Claude Code attaches the picture as
  `[Image #1]`. (Claude Code 2.1.112 does that only for a path without
  spaces or quotes, such as Screenshot's own `screenshot1.png`; any other
  path stays text, which Claude can still read.)
- **A click on a URL** opens it in the browser, also when it runs over several
  lines. Sign-in pages open in R Chromium (see below; **Project > Sign in
  with R Chromium**); **Project > Open all links in R Chromium** sends every
  link there.
- The terminal is Haiku's Terminal, so it uses Terminal's own settings: font,
  colours, encoding (set them in Terminal's preferences).

![A shell tab, opened in the project's folder](screenshots/shell-tab.png)

## Signing in to Claude in R Chromium

WebPositive, Haiku's browser, does not get through Claude's login page (it
stops at Cloudflare's check, and cannot finish a Google sign-in). So R oca
sends sign-in pages to [R Chromium](https://github.com/rainygirl/renkuos-rchromium-arm64)
instead, when it is installed (`pkgman install rchromium`, or
`rchromium_x86` on x86_gcc2). **Project > Sign in with R Chromium** is on by
default; uncheck it to use the default browser.

"Continue with Google" needs R Chromium 154.0.8036.0-38 (arm64),
154.0.8036.0-29 (x86_64) or 114.0.5735.199-35 (x86_gcc2), or later: Google
refused earlier ones ("This browser or app may not be secure").

1. In the Claude tab, run `/login` (Claude Code asks by itself the first
   time) and pick a login method.
2. Claude Code opens its login page in R Chromium. Choose **Continue with
   Google**, or sign in with your email.
3. After you sign in, R Chromium goes back to Claude Code on this machine
   (`http://localhost:<port>/callback`) and Claude Code is logged in. If that
   does not happen, Claude Code also shows the login URL in the tab: click
   it, sign in, and paste the code the page gives you into the tab.

How: the Claude tab runs `claude` with `BROWSER` set to R oca itself.
Claude Code runs `$BROWSER <url>` to open a page (on Haiku it would
otherwise try `xdg-open`, which is not there, and only print the URL).
`"R oca" <url>` does not open a window: it opens the address and exits.
Sign-in pages are Claude's and Anthropic's OAuth and login pages
(`claude.com/cai/oauth/…`, `platform.claude.com/oauth/…`, `claude.ai/login`)
and Google's account pages (`accounts.google.com`). With the setting on they
go to R Chromium (found by its signature,
`application/x-vnd.rainygirl-RChromium`); every other address, every address
with the setting off and every address when R Chromium is not installed goes
to the default browser, unless **Open all links in R Chromium** is checked.
With both settings off, Claude Code's login page still opens in the default
browser by itself instead of only being printed. A `BROWSER` of your own is
not used in the Claude tab.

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

2026-12-25, R oca 1.2.0 with claude_code 2.1.112-2, in QEMU, no account,
default settings:

- **arm64** (RenkuOS CI image hrev60072+2419, R Chromium 154.0.8036.0-38)
  and **x86_64** (RenkuOS hrev60072+221, R Chromium 154.0.8036.0-29): the
  login started in the Claude tab opened Claude's login page in R Chromium;
  "Continue with Google" with an address that does not exist got Google's
  "Couldn't find this account" (so Google lets the browser sign in); R
  Chromium reached Claude Code's callback on localhost and Claude Code took
  the code (a made-up one, so the exchange ended with an error 400, as it
  should). On arm64 also: a click on the printed URL opens R Chromium, and
  with **Sign in with R Chromium** off the page opens in WebPositive.
- **x86_gcc2** (VAIO P image 2026.12.15-2, R Chromium 114.0.5735.199-35):
  `"R oca" <login URL>`, as Claude Code runs it, ended at once and opened
  the page in R Chromium through its launcher. Claude Code itself and the
  Google page were not tried there (the VM's disk is too small for both).

2026-12-26, R oca 1.3.0, in QEMU, files dragged from Tracker and text from
StyledEdit with the mouse:

- **x86_64** (RenkuOS hrev60072+221, Claude Code 2.1.112 on nodejs20): a
  screenshot dropped on the Claude tab became `[Image #1]` and the window
  took the keyboard; two lines of text dropped there stayed in the prompt,
  not sent. In a shell tab: `it's a "shot".txt` in a folder with a space
  came out as `'/boot/home/drop test/it'\''s a "shot".txt'` and `ls -l`
  found it; three files at once; text.
- **x86_gcc2** (VAIO P image 2026.12.15-2): the same in a shell tab.
- **arm64** (RenkuOS CI image hrev60072+2419): the same as on x86_64, Claude
  Code 2.1.112 on nodejs_bin 24.21.0-4.

2026-12-26, R oca 1.4.0 on x86_64 (RenkuOS hrev60072+221) in QEMU with
claude_code 2.1.112-3 and the stand-in API: after R oca was quit and
started again, the project's Claude tab ran `claude --continue` and showed
the earlier conversation, also for a folder whose path has a space; a
folder with no conversations and a second Claude tab started a new one.

The host tests (which links go where; how a dropped path is quoted):
`c++ -Isrc tests/link_rules_test.cpp src/LinkRules.cpp && ./a.out`,
`c++ -Isrc tests/shell_quote_test.cpp src/ShellQuote.cpp && ./a.out`.

## License

MIT, see [LICENSE](LICENSE). The terminal in `src/term/` is Haiku's
Terminal, also MIT, with its own copyright notices.

Not affiliated with Anthropic. Claude Code is Anthropic's, under its own
terms.
