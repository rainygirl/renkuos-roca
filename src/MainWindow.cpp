/*
 * Copyright 2026 rainygirl. Distributed under the terms of the MIT License.
 */


#include "MainWindow.h"

#include <Alert.h>
#include <AppFileInfo.h>
#include <Bitmap.h>
#include <File.h>
#include <Roster.h>
#include <Application.h>
#include <Beep.h>
#include <CardLayout.h>
#include <Entry.h>
#include <FilePanel.h>
#include <LayoutBuilder.h>
#include <ListView.h>
#include <Menu.h>
#include <MenuBar.h>
#include <MenuItem.h>
#include <Notification.h>
#include <Path.h>
#include <ScrollView.h>
#include <SplitView.h>
#include <TextView.h>

#include <stdlib.h>
#include <string.h>

#include "LinkRouter.h"
#include "ProjectList.h"
#include "ProjectView.h"
#include "Strings.h"


const char* kBeepWaiting = "R oca: Claude is waiting";
const char* kBeepDone = "R oca: Claude finished";


static BMenuItem*
Item(const char* label, uint32 what, char shortcut = 0, uint32 modifiers = 0)
{
	return new BMenuItem(label, new BMessage(what), shortcut, modifiers);
}


MainWindow::MainWindow(const Settings& settings, const BString& claudeSettings)
	:
	BWindow(settings.frame, "R oca", B_DOCUMENT_WINDOW,
		B_AUTO_UPDATE_SIZE_LIMITS | B_QUIT_ON_WINDOW_CLOSE),
	fSettings(settings),
	fClaudeSettings(claudeSettings),
	fPanel(NULL),
	fIcon(NULL),
	fSignInItem(NULL),
	fAllLinksItem(NULL)
{
	// The notifications carry R oca's icon.
	app_info info;
	BFile file;
	if (be_app->GetAppInfo(&info) == B_OK
		&& file.SetTo(&info.ref, B_READ_ONLY) == B_OK) {
		BAppFileInfo appInfo(&file);
		fIcon = new BBitmap(BRect(0, 0, 31, 31), B_RGBA32);
		if (appInfo.GetIcon(fIcon, B_LARGE_ICON) != B_OK) {
			delete fIcon;
			fIcon = NULL;
		}
	}

	BMenuBar* menuBar = new BMenuBar("menu");
	BMenu* project = new BMenu(T("Project"));
	project->AddItem(Item(T("Add project" "\xE2\x80\xA6"), kMsgAddProject,
		'O'));
	project->AddItem(Item(T("Remove project"), kMsgRemoveProject));
	project->AddSeparatorItem();
	project->AddItem(Item(T("New shell tab"), kMsgNewShellTab, 'T'));
	project->AddItem(Item(T("New Claude tab"), kMsgNewClaudeTab, 'T',
		B_SHIFT_KEY));
	project->AddItem(Item(T("Close tab"), kMsgCloseTab, 'W'));
	project->AddItem(Item(T("Next tab"), kMsgNextTab, B_RIGHT_ARROW,
		B_COMMAND_KEY));
	project->AddItem(Item(T("Previous tab"), kMsgPreviousTab, B_LEFT_ARROW,
		B_COMMAND_KEY));
	project->AddSeparatorItem();
	// WebPositive cannot sign in to Google (nor get past claude.ai's
	// Cloudflare check). On by default: Google lets R Chromium sign in from
	// its packages 154.0.8036.0-38 (arm64), -29 (x86_64) and
	// 114.0.5735.199-35 (x86_gcc2) on.
	fSignInItem = Item(T("Sign in with R Chromium"), kMsgSignInWithRChromium);
	fSignInItem->SetMarked(fSettings.signInWithRChromium);
	gSignInWithRChromium = fSettings.signInWithRChromium;
	project->AddItem(fSignInItem);
	fAllLinksItem = Item(T("Open all links in R Chromium"),
		kMsgAllLinksInRChromium);
	fAllLinksItem->SetMarked(fSettings.allLinksInRChromium);
	gAllLinksInRChromium = fSettings.allLinksInRChromium;
	project->AddItem(fAllLinksItem);
	project->AddSeparatorItem();
	project->AddItem(Item(T("About R oca"), kMsgAbout));
	project->AddItem(Item(T("Quit"), B_QUIT_REQUESTED, 'Q'));
	menuBar->AddItem(project);

	BMenu* edit = new BMenu(T("Edit"));
	edit->AddItem(Item(T("Copy"), B_COPY, 'C'));
	edit->AddItem(Item(T("Paste"), B_PASTE, 'V'));
	edit->AddItem(Item(T("Select all"), B_SELECT_ALL, 'A'));
	menuBar->AddItem(edit);

	fList = new BListView("projects", B_SINGLE_SELECTION_LIST);
	fList->SetSelectionMessage(new BMessage(kMsgProjectSelected));
	BScrollView* listScroll = new BScrollView("projects scroll", fList, 0,
		false, true, B_NO_BORDER);

	fCards = new BView("project cards", 0);
	fCardLayout = new BCardLayout();
	fCards->SetLayout(fCardLayout);

	BTextView* welcome = new BTextView("welcome");
	welcome->SetText(T("No projects yet.\n\nProject > Add project"
		"\xE2\x80\xA6 opens a folder: its first tab runs Claude Code, + opens "
		"a shell in the same folder."));
	welcome->MakeEditable(false);
	welcome->MakeSelectable(false);
	welcome->SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	welcome->SetInsets(24, 24, 24, 24);
	fWelcome = welcome;
	fCardLayout->AddView(fWelcome);

	fSplit = new BSplitView(B_HORIZONTAL, 0);
	BLayoutBuilder::Split<>(fSplit)
		.Add(listScroll, 0.2)
		.Add(fCards, 0.8);
	fSplit->SetCollapsible(0, false);
	fSplit->SetCollapsible(1, false);

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(menuBar)
		.Add(fSplit);

	listScroll->SetExplicitMinSize(BSize(120, B_SIZE_UNSET));
	fSplit->SetItemWeight(0, fSettings.listWidth, false);
	fSplit->SetItemWeight(1, fSettings.frame.Width() - fSettings.listWidth,
		true);

	for (size_t i = 0; i < fSettings.projects.size(); i++) {
		_AddProject(fSettings.projects[i].path, fSettings.projects[i].id,
			false);
	}
	if (fSettings.selected >= 0 && _ItemFor(fSettings.selected) != NULL)
		_SelectProject(fSettings.selected);
	else if (fList->CountItems() > 0)
		fList->Select(0);
}


MainWindow::~MainWindow()
{
	delete fPanel;
	delete fIcon;
}


ProjectItem*
MainWindow::_ItemFor(int32 id) const
{
	for (int32 i = 0; i < fList->CountItems(); i++) {
		ProjectItem* item = (ProjectItem*)fList->ItemAt(i);
		if (item->ID() == id)
			return item;
	}
	return NULL;
}


ProjectView*
MainWindow::_CurrentView() const
{
	ProjectItem* item = (ProjectItem*)fList->ItemAt(
		fList->CurrentSelection());
	if (item == NULL)
		return NULL;
	std::map<int32, ProjectView*>::const_iterator found
		= fViews.find(item->ID());
	return found == fViews.end() ? NULL : found->second;
}


void
MainWindow::_AddProject(const BString& path, int32 id, bool select)
{
	if (id < 0) {
		for (int32 i = 0; i < fList->CountItems(); i++) {
			ProjectItem* item = (ProjectItem*)fList->ItemAt(i);
			if (item->Path() == path) {
				fList->Select(i);
				return;
			}
		}
		id = fSettings.nextID++;
		ProjectEntry entry;
		entry.id = id;
		entry.path = path;
		fSettings.projects.push_back(entry);
		_SaveSettings();
	}
	fList->AddItem(new ProjectItem(id, path));
	if (select)
		fList->Select(fList->CountItems() - 1);
}


void
MainWindow::_SelectProject(int32 id)
{
	for (int32 i = 0; i < fList->CountItems(); i++) {
		if (((ProjectItem*)fList->ItemAt(i))->ID() == id) {
			fList->Select(i);
			fList->ScrollToSelection();
			return;
		}
	}
}


void
MainWindow::_ShowSelectedProject()
{
	ProjectItem* item = (ProjectItem*)fList->ItemAt(
		fList->CurrentSelection());
	if (item == NULL) {
		fCardLayout->SetVisibleItem(fCardLayout->IndexOfView(fWelcome));
		return;
	}

	// A project's tabs open the first time it is shown, not at start-up:
	// a Claude Code per project at once would be a lot for a small machine.
	ProjectView* view;
	std::map<int32, ProjectView*>::iterator found = fViews.find(item->ID());
	if (found == fViews.end()) {
		view = new ProjectView(item->ID(), item->Path(), fClaudeSettings);
		fViews[item->ID()] = view;
		fCardLayout->AddView(view);
		fCardLayout->SetVisibleItem(fCardLayout->IndexOfView(view));
		view->AddSession(true);
		item->SetState(view->State());
		fList->InvalidateItem(fList->IndexOf(item));
	} else {
		view = found->second;
		fCardLayout->SetVisibleItem(fCardLayout->IndexOfView(view));
	}
	view->FocusTerminal();
	SetTitle(BString("R oca - ") << item->Name());
	fSettings.selected = item->ID();
}


void
MainWindow::_RemoveSelectedProject()
{
	int32 index = fList->CurrentSelection();
	ProjectItem* item = (ProjectItem*)fList->ItemAt(index);
	if (item == NULL)
		return;

	BAlert* alert = new BAlert("R oca",
		TF("Remove \"%1\" from the list? The folder is not touched; its tabs "
			"are closed.", item->Name().String()).c_str(),
		T("Cancel"), T("Remove"), NULL, B_WIDTH_AS_USUAL, B_WARNING_ALERT);
	alert->SetShortcut(0, B_ESCAPE);
	if (alert->Go() != 1)
		return;

	std::map<int32, ProjectView*>::iterator found = fViews.find(item->ID());
	if (found != fViews.end()) {
		fCardLayout->RemoveView(found->second);
		delete found->second;
		fViews.erase(found);
	}
	for (size_t i = 0; i < fSettings.projects.size(); i++) {
		if (fSettings.projects[i].id == item->ID()) {
			fSettings.projects.erase(fSettings.projects.begin() + i);
			break;
		}
	}
	fList->RemoveItem(index);
	delete item;
	if (fList->CountItems() > 0)
		fList->Select(index < fList->CountItems() ? index : index - 1);
	else {
		fSettings.selected = -1;
		SetTitle("R oca");
		_ShowSelectedProject();
	}
	_SaveSettings();
}


void
MainWindow::_ClaudeHook(BMessage* message)
{
	int32 id;
	const char* stateName;
	if (message->FindInt32("project", &id) != B_OK
		|| message->FindString("state", &stateName) != B_OK)
		return;

	ClaudeState state;
	if (strcmp(stateName, "ready") == 0)
		state = CLAUDE_IDLE;
	else if (strcmp(stateName, "working") == 0)
		state = CLAUDE_WORKING;
	else if (strcmp(stateName, "waiting") == 0)
		state = CLAUDE_WAITING;
	else if (strcmp(stateName, "done") == 0)
		state = CLAUDE_DONE;
	else if (strcmp(stateName, "failed") == 0)
		state = CLAUDE_ERROR;
	else if (strcmp(stateName, "ended") == 0)
		state = CLAUDE_NONE;
	else if (strcmp(stateName, "notification") == 0) {
		// Permission prompts come through PermissionRequest already; of the
		// other notifications only the ones that ask the user something
		// count. "idle_prompt" comes a minute after a finished turn and
		// would turn "done" into "waiting".
		const char* type = message->GetString("notification_type", "");
		if (strstr(type, "permission") == NULL
			&& strcmp(type, "elicitation_dialog") != 0)
			return;
		state = CLAUDE_WAITING;
	} else
		return;

	ProjectItem* item = _ItemFor(id);
	std::map<int32, ProjectView*>::iterator found = fViews.find(id);
	if (item == NULL || found == fViews.end())
		return;
	ProjectView* view = found->second;
	ClaudeState previous = view->State();
	if (previous == state)
		return;

	view->SetClaudeState(state);
	item->SetState(state);
	fList->InvalidateItem(fList->IndexOf(item));

	if (state == CLAUDE_WAITING || state == CLAUDE_DONE
		|| state == CLAUDE_ERROR)
		_Notify(item, state);
}


void
MainWindow::_Notify(ProjectItem* item, ClaudeState state)
{
	system_beep(state == CLAUDE_WAITING ? kBeepWaiting : kBeepDone);
	const char* content = state == CLAUDE_WAITING
		? "Claude is waiting for your answer."
		: state == CLAUDE_ERROR ? "Claude stopped with an error."
		: "Claude has finished.";

	// On screen already: the strip and the light say it.
	if (IsActive() && _CurrentView() != NULL
		&& _CurrentView()->ID() == item->ID())
		return;

	BNotification notification(state == CLAUDE_DONE
		? B_INFORMATION_NOTIFICATION : B_IMPORTANT_NOTIFICATION);
	notification.SetGroup("R oca");
	notification.SetTitle(item->Name());
	notification.SetContent(T(content));
	if (fIcon != NULL)
		notification.SetIcon(fIcon);
	notification.SetMessageID(BString("roca-") << item->ID());
	notification.SetOnClickApp(ROCA_SIGNATURE);
	notification.AddOnClickArg("--select");
	notification.AddOnClickArg(BString() << item->ID());
	notification.Send();
}


void
MainWindow::_ForwardToCurrent(BMessage* message)
{
	ProjectView* view = _CurrentView();
	if (view != NULL)
		PostMessage(message, view);
}


void
MainWindow::_SaveSettings()
{
	fSettings.frame = Frame();
	if (fList->Parent() != NULL)
		fSettings.listWidth = fList->Parent()->Frame().Width();
	fSettings.Save();
}


void
MainWindow::WindowActivated(bool active)
{
	BWindow::WindowActivated(active);
	if (active) {
		ProjectView* view = _CurrentView();
		if (view != NULL)
			view->FocusTerminal();
	}
}


void
MainWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgAddProject:
			if (fPanel == NULL) {
				fPanel = new BFilePanel(B_OPEN_PANEL, new BMessenger(this),
					NULL, B_DIRECTORY_NODE, false,
					new BMessage(kMsgProjectChosen));
				fPanel->SetButtonLabel(B_DEFAULT_BUTTON, T("Choose"));
			}
			fPanel->Show();
			break;

		case kMsgProjectChosen:
		case B_REFS_RECEIVED:
		{
			entry_ref ref;
			for (int32 i = 0; message->FindRef("refs", i, &ref) == B_OK;
					i++) {
				BEntry entry(&ref, true);
				BPath path;
				if (!entry.IsDirectory() || entry.GetPath(&path) != B_OK)
					continue;
				_AddProject(path.Path(), -1, true);
			}
			break;
		}

		case kMsgRemoveProject:
			_RemoveSelectedProject();
			break;

		case kMsgProjectSelected:
			_ShowSelectedProject();
			break;

		case kMsgSelectProject:
		{
			int32 id;
			if (message->FindInt32("project", &id) == B_OK)
				_SelectProject(id);
			Activate();
			break;
		}

		case kMsgNewShellTab:
		case kMsgNewClaudeTab:
		case kMsgCloseTab:
		case kMsgNextTab:
		case kMsgPreviousTab:
		case B_COPY:
		case B_PASTE:
		case B_SELECT_ALL:
			_ForwardToCurrent(message);
			break;

		case kMsgClaudeHook:
			_ClaudeHook(message);
			break;

		case kMsgCheckChildren:
			for (std::map<int32, ProjectView*>::iterator it = fViews.begin();
					it != fViews.end(); it++)
				it->second->CheckChildren();
			break;

		case B_KEY_MAP_LOADED:
			for (std::map<int32, ProjectView*>::iterator it = fViews.begin();
					it != fViews.end(); it++)
				it->second->KeymapChanged();
			break;

		case kMsgSignInWithRChromium:
			fSettings.signInWithRChromium = !fSettings.signInWithRChromium;
			gSignInWithRChromium = fSettings.signInWithRChromium;
			fSignInItem->SetMarked(fSettings.signInWithRChromium);
			_SaveSettings();
			break;

		case kMsgAllLinksInRChromium:
			fSettings.allLinksInRChromium = !fSettings.allLinksInRChromium;
			gAllLinksInRChromium = fSettings.allLinksInRChromium;
			fAllLinksItem->SetMarked(fSettings.allLinksInRChromium);
			_SaveSettings();
			break;

		case kMsgAbout:
		{
			BAlert* alert = new BAlert("R oca", T("One window for your "
				"projects: each opens in its own folder, its first tab runs "
				"Claude Code and + opens a shell beside it. R oca tells you "
				"when Claude is waiting for an answer and when it has "
				"finished.\n\nThe terminal is Haiku's Terminal (MIT "
				"license)."), T("OK"));
			alert->Go(NULL);
			break;
		}

		default:
			BWindow::MessageReceived(message);
	}
}


bool
MainWindow::QuitRequested()
{
	bool open = false;
	for (std::map<int32, ProjectView*>::iterator it = fViews.begin();
			it != fViews.end(); it++)
		open = open || it->second->CountTabs() > 0;
	if (open) {
		BAlert* alert = new BAlert("R oca", T("Quit R oca? Every tab, Claude "
				"Code included, is closed."), T("Cancel"), T("Quit"), NULL,
			B_WIDTH_AS_USUAL, B_WARNING_ALERT);
		alert->SetShortcut(0, B_ESCAPE);
		if (alert->Go() != 1)
			return false;
	}
	_SaveSettings();
	return true;
}
