/*
 * Copyright 2026 rainygirl. Distributed under the terms of the MIT License.
 *
 * The terminal set-up follows Haiku's Terminal (TermWindow::_AddTab() and
 * _SetTermColors(), MIT license).
 */


#include "ProjectView.h"

#include <Alert.h>
#include <Application.h>
#include <CardLayout.h>
#include <Clipboard.h>
#include <CharacterSet.h>
#include <CharacterSetRoster.h>
#include <ControlLook.h>
#include <LayoutBuilder.h>
#include <Path.h>
#include <Roster.h>
#include <ScrollBar.h>
#include <StringView.h>
#include <TextView.h>
#include <Window.h>

#include <stdlib.h>

#include <algorithm>

#include "Globals.h"
#include "PrefHandler.h"
#include "ShellParameters.h"
#include "Strings.h"
#include "TabBar.h"
#include "TermApp.h"
#include "TermConst.h"
#include "TermScrollView.h"


static const float kTermViewOffset = 3;


// Terminal's TermViewContainerView: a margin around the TermView in the
// terminal's background colour.
class TermContainer : public BView {
public:
	TermContainer(TermView* termView)
		:
		BView(BRect(), "term container", B_FOLLOW_ALL, 0),
		fTermView(termView)
	{
		termView->MoveTo(kTermViewOffset, kTermViewOffset);
		BRect frame(termView->Frame());
		ResizeTo(frame.right + kTermViewOffset, frame.bottom + kTermViewOffset);
		AddChild(termView);
	}

	virtual void GetPreferredSize(float* _width, float* _height)
	{
		float width, height;
		fTermView->GetPreferredSize(&width, &height);
		*_width = width + 2 * kTermViewOffset;
		*_height = height + 2 * kTermViewOffset;
	}

private:
	TermView*	fTermView;
};


// The line under the terminals: a light and what Claude is doing.
class StatusStrip : public BView {
public:
	StatusStrip()
		:
		BView("status", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
		fState(CLAUDE_NONE)
	{
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	}

	void SetState(ClaudeState state)
	{
		fState = state;
		Invalidate();
	}

	virtual void Draw(BRect updateRect)
	{
		BRect bounds = Bounds();
		rgb_color base = ui_color(B_PANEL_BACKGROUND_COLOR);
		rgb_color light = StateColor(fState);
		if (fState == CLAUDE_WAITING || fState == CLAUDE_DONE
			|| fState == CLAUDE_ERROR)
			SetHighColor(mix_color(base, light, 70));
		else
			SetHighColor(base);
		FillRect(bounds);
		SetHighColor(tint_color(base, B_DARKEN_2_TINT));
		StrokeLine(bounds.LeftTop(), bounds.RightTop());

		const char* text = NULL;
		switch (fState) {
			case CLAUDE_READY:
				text = T("Starting Claude Code" "\xE2\x80\xA6");
				break;
			case CLAUDE_IDLE:
				text = T("Claude Code is ready.");
				break;
			case CLAUDE_WORKING:
				text = T("Claude is working" "\xE2\x80\xA6");
				break;
			case CLAUDE_WAITING:
				text = T("Claude is waiting for your answer.");
				break;
			case CLAUDE_DONE:
				text = T("Claude has finished.");
				break;
			case CLAUDE_ERROR:
				text = T("Claude stopped with an error.");
				break;
			default:
				return;
		}

		font_height fh;
		GetFontHeight(&fh);
		float middle = (bounds.top + bounds.bottom) / 2;
		BRect dot(8, middle - 4, 16, middle + 4);
		SetHighColor(light);
		FillEllipse(dot);
		SetHighColor(tint_color(light, B_DARKEN_2_TINT));
		StrokeEllipse(dot);

		BFont font;
		GetFont(&font);
		if (fState == CLAUDE_WAITING || fState == CLAUDE_DONE
			|| fState == CLAUDE_ERROR) {
			font.SetFace(B_BOLD_FACE);
			SetFont(&font, B_FONT_FACE);
		}
		SetHighUIColor(B_PANEL_TEXT_COLOR);
		SetDrawingMode(B_OP_OVER);
		DrawString(text, BPoint(24, middle + (fh.ascent - fh.descent) / 2));
		SetDrawingMode(B_OP_COPY);
		font.SetFace(B_REGULAR_FACE);
		SetFont(&font, B_FONT_FACE);
	}

	virtual BSize MinSize()
	{
		font_height fh;
		GetFontHeight(&fh);
		return BSize(40, ceilf(fh.ascent + fh.descent) + 8);
	}

	virtual BSize MaxSize()
	{
		return BSize(B_SIZE_UNLIMITED, MinSize().height);
	}

	virtual BSize PreferredSize()
	{
		return BSize(300, MinSize().height);
	}

private:
	ClaudeState	fState;
};


ProjectView::ProjectView(int32 id, const BString& path,
	const BString& claudeSettings)
	:
	BView("project", 0),
	fID(id),
	fPath(path),
	fClaudeSettings(claudeSettings),
	fState(CLAUDE_NONE),
	fNextSessionID(1),
	fShellCount(0),
	fKeymap(NULL),
	fKeymapChars(NULL)
{
	get_key_map(&fKeymap, &fKeymapChars);

	fTabBar = new TabBar(BMessenger(this));
	fCards = new BView("cards", 0);
	fCardLayout = new BCardLayout();
	fCards->SetLayout(fCardLayout);

	BTextView* empty = new BTextView("empty");
	empty->SetText(T("No tabs. + opens a shell; Project > New Claude tab "
		"starts Claude Code."));
	empty->MakeEditable(false);
	empty->MakeSelectable(false);
	empty->SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	empty->SetInsets(20, 20, 20, 20);
	fEmpty = empty;
	fCardLayout->AddView(fEmpty);

	fStatus = new StatusStrip();

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(fTabBar)
		.Add(fCards)
		.Add(fStatus);
}


ProjectView::~ProjectView()
{
	free(fKeymap);
	free(fKeymapChars);
}


void
ProjectView::AttachedToWindow()
{
	BView::AttachedToWindow();
	fTabBar->SetTarget(BMessenger(this));
}


void
ProjectView::KeymapChanged()
{
	free(fKeymap);
	free(fKeymapChars);
	get_key_map(&fKeymap, &fKeymapChars);
	for (size_t i = 0; i < fSessions.size(); i++)
		fSessions[i].view->SetKeymap(fKeymap, fKeymapChars);
}


void
ProjectView::_SetColors(TermView* view, BView* container)
{
	PrefHandler* handler = PrefHandler::Default();
	rgb_color background = handler->getRGB(PREF_TEXT_BACK_COLOR);
	container->SetViewColor(background);
	view->SetTextColor(handler->getRGB(PREF_TEXT_FORE_COLOR), background);
	view->SetCursorColor(handler->getRGB(PREF_CURSOR_FORE_COLOR),
		handler->getRGB(PREF_CURSOR_BACK_COLOR));
	view->SetSelectColor(handler->getRGB(PREF_SELECT_FORE_COLOR),
		handler->getRGB(PREF_SELECT_BACK_COLOR));

	const char* keys[kANSIColorCount] = {
		PREF_ANSI_BLACK_COLOR, PREF_ANSI_RED_COLOR, PREF_ANSI_GREEN_COLOR,
		PREF_ANSI_YELLOW_COLOR, PREF_ANSI_BLUE_COLOR, PREF_ANSI_MAGENTA_COLOR,
		PREF_ANSI_CYAN_COLOR, PREF_ANSI_WHITE_COLOR, PREF_ANSI_BLACK_HCOLOR,
		PREF_ANSI_RED_HCOLOR, PREF_ANSI_GREEN_HCOLOR, PREF_ANSI_YELLOW_HCOLOR,
		PREF_ANSI_BLUE_HCOLOR, PREF_ANSI_MAGENTA_HCOLOR, PREF_ANSI_CYAN_HCOLOR,
		PREF_ANSI_WHITE_HCOLOR
	};
	for (uint i = 0; i < kANSIColorCount; i++)
		view->SetTermColor(i, handler->getRGB(keys[i]), false);
}


static BString
ShellQuote(const BString& text)
{
	BString quoted(text);
	quoted.ReplaceAll("'", "'\\''");
	return BString("'") << quoted << "'";
}


// This program's path, for BROWSER.
/*static*/ BString
ProjectView::_AppPath()
{
	app_info info;
	BPath path;
	if (be_app->GetAppInfo(&info) == B_OK && path.SetTo(&info.ref) == B_OK)
		return path.Path();
	return "/boot/system/apps/R oca";
}


void
ProjectView::AddSession(bool claude)
{
	// The Claude tab runs claude through a login shell, so PATH is the
	// user's, and falls back to that shell when claude exits: the tab stays,
	// and `claude --continue` is one line away. ROCA_PROJECT tells the hooks
	// whose Claude it is.
	//
	// `claude` in that tab is a shell function that adds R oca's settings
	// (the hooks) and BROWSER, exported with `export -f` together with
	// ROCA_PROJECT, so the shell the tab falls back to (exec bash -l) has it
	// too: a claude started there again by hand still tells R oca what it
	// does. Shell tabs ("+") do not get it.
	//
	// The project's first Claude tab picks up the last conversation in its
	// folder (`claude --continue`), so a reboot or a restart of R oca does
	// not lose it. Claude Code keeps conversations as
	// ~/.claude/projects/<folder, every non-alphanumeric as ->/<id>.jsonl
	// (past 200 characters the name is cut and a hash added); with none there
	// it starts a new one. If --continue still fails within a minute ("No
	// conversation found to continue": node takes some 9 s to start and say
	// so in QEMU, more on a slow machine), a new one starts; /exit ends with
	// 0 and never does. A second Claude tab beside a running one starts a
	// new conversation.
	bool resume = false;
	if (claude) {
		resume = true;
		for (size_t i = 0; i < fSessions.size(); i++) {
			if (fSessions[i].claude)
				resume = false;
		}
	}
	BString script;
	if (claude) {
		BString missing(T("Claude Code is not installed. See "
			"https://github.com/rainygirl/renkuos-claude-cli"));
		script << "export ROCA_PROJECT=" << fID << "\n"
			<< "if command -v claude >/dev/null 2>&1; then\n"
			// Claude Code marks its links for the terminal only if told to.
			// It opens its login page with $BROWSER (xdg-open otherwise,
			// which Haiku does not have): R oca, which sends it to R
			// Chromium or the default browser as the settings say.
			<< "\tclaude() { BROWSER=" << ShellQuote(_AppPath())
			<< " FORCE_HYPERLINK=1 command claude --settings "
			<< ShellQuote(fClaudeSettings) << " \"$@\"; }\n"
			<< "\texport -f claude\n";
		if (resume) {
			script
				<< "\troca_d=$(pwd -P | sed 's/[^a-zA-Z0-9]/-/g')\n"
				<< "\troca_p=${CLAUDE_CONFIG_DIR:-$HOME/.claude}/projects\n"
				<< "\tif [ ${#roca_d} -gt 200 ]; then\n"
				<< "\t\tset -- \"$roca_p/${roca_d:0:200}\"-*/*.jsonl\n"
				<< "\telse\n"
				<< "\t\tset -- \"$roca_p/$roca_d\"/*.jsonl\n"
				<< "\tfi\n"
				<< "\tunset roca_d roca_p\n"
				<< "\tif [ -e \"$1\" ]; then\n"
				<< "\t\tset --\n"
				<< "\t\troca_t=$SECONDS\n"
				<< "\t\tclaude --continue"
				<< " || { [ $((SECONDS - roca_t)) -lt 60 ] && claude; }\n"
				<< "\t\tunset roca_t\n"
				<< "\telse\n"
				<< "\t\tset --\n"
				<< "\t\tclaude\n"
				<< "\tfi\n";
		} else
			script << "\tclaude\n";
		script << "else\n"
			<< "\techo " << ShellQuote(missing) << "\n"
			<< "fi\n"
			<< "exec /bin/bash -l\n";
	}
	const char* claudeArgs[] = { "/bin/bash", "-l", "-c", script.String(),
		NULL };
	ShellParameters parameters(claude ? 4 : 0, claude ? claudeArgs : NULL,
		fPath);

	PrefHandler* prefs = PrefHandler::Default();
	TermView* view;
	try {
		view = new TermView(prefs->getInt32(PREF_ROWS),
			prefs->getInt32(PREF_COLS), parameters,
			prefs->getInt32(PREF_HISTORY_SIZE));
	} catch (...) {
		return;
	}
	view->SetListener(this);

	TermContainer* container = new TermContainer(view);
	BScrollView* scrollView = new TermScrollView("scroll", container, view,
		false);
	scrollView->SetExplicitMinSize(BSize(200, 100));
	scrollView->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNLIMITED));

	BFont font(be_fixed_font);
	font.SetFamilyAndStyle(prefs->getString(PREF_HALF_FONT_FAMILY),
		prefs->getString(PREF_HALF_FONT_STYLE));
	font.SetSize(atoi(prefs->getString(PREF_HALF_FONT_SIZE)));
	if (!IsFontUsable(font))
		font = be_fixed_font;
	view->SetTermFont(&font);

	fCardLayout->AddView(scrollView);
	view->SetScrollBar(scrollView->ScrollBar(B_VERTICAL));
	view->SetMouseClipboard(gMouseClipboard);

	const BPrivate::BCharacterSet* charset
		= BPrivate::BCharacterSetRoster::FindCharacterSetByName(
			prefs->getString(PREF_TEXT_ENCODING));
	if (charset != NULL)
		view->SetEncoding(charset->GetConversionID());
	view->SetKeymap(fKeymap, fKeymapChars);
	view->SetUseOptionAsMetaKey(prefs->getBool(PREF_USE_OPTION_AS_META));
	_SetColors(view, container);

	Session session;
	session.id = fNextSessionID++;
	session.claude = claude;
	session.view = view;
	session.scrollView = scrollView;
	fSessions.push_back(session);

	BString label;
	if (claude)
		label = "Claude";
	else {
		fShellCount++;
		label = T("Shell");
		if (fShellCount > 1)
			label << " " << fShellCount;
	}
	fTabBar->AddTab(label.String(), claude);
	if (claude) {
		fTabBar->SetState(fSessions.size() - 1, CLAUDE_READY);
		SetClaudeState(CLAUDE_READY);
	}
	SelectTab(fSessions.size() - 1);
}


void
ProjectView::SelectTab(int32 index)
{
	if (index < 0 || index >= (int32)fSessions.size())
		return;
	fCardLayout->SetVisibleItem(fCardLayout->IndexOfView(
		fSessions[index].scrollView));
	fTabBar->Select(index);
	FocusTerminal();
}


void
ProjectView::FocusTerminal()
{
	int32 index = fTabBar->Selection();
	if (index >= 0 && index < (int32)fSessions.size() && Window() != NULL)
		((BView*)fSessions[index].view)->MakeFocus(true);
}


void
ProjectView::CloseCurrentTab()
{
	_RemoveSession(fTabBar->Selection(), true);
}


void
ProjectView::_RemoveSession(int32 index, bool ask)
{
	if (index < 0 || index >= (int32)fSessions.size())
		return;
	Session session = fSessions[index];
	if (ask && session.view->IsShellBusy()) {
		BAlert* alert = new BAlert("R oca",
			T("A program is still running in this tab. Close it anyway?"),
			T("Cancel"), T("Close tab"), NULL, B_WIDTH_AS_USUAL,
			B_WARNING_ALERT);
		alert->SetShortcut(0, B_ESCAPE);
		if (alert->Go() != 1)
			return;
	}

	fSessions.erase(fSessions.begin() + index);
	fTabBar->RemoveTab(index);
	fCardLayout->RemoveView(session.scrollView);
	delete session.scrollView;
		// the TermView goes with it, and takes its shell down

	if (session.claude) {
		bool another = false;
		for (size_t i = 0; i < fSessions.size(); i++)
			another = another || fSessions[i].claude;
		if (!another)
			SetClaudeState(CLAUDE_NONE);
	}

	if (fSessions.empty())
		_UpdateEmpty();
	else
		SelectTab(std::min(index, (int32)fSessions.size() - 1));
}


void
ProjectView::_UpdateEmpty()
{
	if (fSessions.empty()) {
		fCardLayout->SetVisibleItem(fCardLayout->IndexOfView(fEmpty));
		fTabBar->Select(-1);
	}
}


void
ProjectView::SetClaudeState(ClaudeState state)
{
	fState = state;
	for (size_t i = 0; i < fSessions.size(); i++) {
		if (fSessions[i].claude)
			fTabBar->SetState(i, state);
	}
	fStatus->SetState(state);
}


void
ProjectView::CheckChildren()
{
	for (int32 i = fSessions.size() - 1; i >= 0; i--) {
		if (fSessions[i].view->CheckShellGone())
			NotifyTermViewQuit(fSessions[i].view, 0);
	}
}


int32
ProjectView::_IndexOf(TermView* view) const
{
	for (size_t i = 0; i < fSessions.size(); i++) {
		if (fSessions[i].view == view)
			return i;
	}
	return -1;
}


int32
ProjectView::_IndexOfID(int32 id) const
{
	for (size_t i = 0; i < fSessions.size(); i++) {
		if (fSessions[i].id == id)
			return i;
	}
	return -1;
}


void
ProjectView::NotifyTermViewQuit(TermView* view, int32 reason)
{
	// Not from inside the view's own call: post, and close it from there.
	int32 index = _IndexOf(view);
	if (index < 0)
		return;
	BMessage message(kMsgCloseSession);
	message.AddInt32("session", fSessions[index].id);
	BMessenger(this).SendMessage(&message);
}


void
ProjectView::SetTermViewTitle(TermView* view, const char* title)
{
	// The tabs keep their own names; programs' titles would be noise there.
}


void
ProjectView::PreviousTermView(TermView* view)
{
	int32 index = _IndexOf(view);
	if (index >= 0 && fSessions.size() > 1)
		SelectTab((index + fSessions.size() - 1) % fSessions.size());
}


void
ProjectView::NextTermView(TermView* view)
{
	int32 index = _IndexOf(view);
	if (index >= 0 && fSessions.size() > 1)
		SelectTab((index + 1) % fSessions.size());
}


void
ProjectView::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgSelectTab:
		{
			int32 index;
			if (message->FindInt32("index", &index) == B_OK)
				SelectTab(index);
			break;
		}
		case kMsgCloseTab:
		{
			int32 index;
			if (message->FindInt32("index", &index) != B_OK)
				index = fTabBar->Selection();
			_RemoveSession(index, true);
			break;
		}
		case kMsgNewShellTab:
			AddSession(false);
			break;
		case kMsgNewClaudeTab:
			AddSession(true);
			break;
		case kMsgNextTab:
			if (!fSessions.empty())
				SelectTab((fTabBar->Selection() + 1) % fSessions.size());
			break;
		case kMsgPreviousTab:
			if (!fSessions.empty()) {
				SelectTab((fTabBar->Selection() + fSessions.size() - 1)
					% fSessions.size());
			}
			break;
		case B_COPY:
		case B_PASTE:
		case B_SELECT_ALL:
		{
			int32 index = fTabBar->Selection();
			if (index < 0 || index >= (int32)fSessions.size())
				break;
			TermView* view = fSessions[index].view;
			if (message->what == B_COPY)
				view->Copy(be_clipboard);
			else if (message->what == B_PASTE)
				view->Paste(be_clipboard);
			else
				view->SelectAll();
			break;
		}
		case kMsgCloseSession:
		{
			int32 id;
			if (message->FindInt32("session", &id) == B_OK)
				_RemoveSession(_IndexOfID(id), false);
			break;
		}
		default:
			BView::MessageReceived(message);
	}
}
