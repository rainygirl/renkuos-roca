/*
 * Copyright 2026 rainygirl. Distributed under the terms of the MIT License.
 *
 * The child-process handling follows Haiku's Terminal (TermApp.cpp, MIT
 * license).
 */


#include <Application.h>
#include <Beep.h>
#include <Clipboard.h>
#include <Messenger.h>
#include <Path.h>
#include <Entry.h>
#include <Roster.h>

#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <vector>

#include "Common.h"
#include "Globals.h"
#include "LinkRouter.h"
#include "MainWindow.h"
#include "Settings.h"
#include "TermApp.h"
#include "TermConst.h"


extern const char* kBeepWaiting;
extern const char* kBeepDone;


// `R oca --hook <state>`, run by Claude Code's hooks inside a Claude tab:
// tell the running R oca which project's Claude did what, then exit. No
// BApplication, so it is quick and never opens a window.
static int
SendHook(const char* state)
{
	const char* project = getenv("ROCA_PROJECT");

	// The hook's input is JSON on stdin; only a Notification's type is
	// wanted from it. Read it all, so Claude Code never writes to a closed
	// pipe.
	BString input;
	if (!isatty(STDIN_FILENO)) {
		char buffer[4096];
		ssize_t bytes;
		while ((bytes = read(STDIN_FILENO, buffer, sizeof(buffer))) > 0)
			input.Append(buffer, bytes);
	}
	if (project == NULL || project[0] == '\0')
		return 0;

	BMessage message(kMsgClaudeHook);
	message.AddInt32("project", atoi(project));
	message.AddString("state", state);

	int32 key = input.FindFirst("\"notification_type\"");
	if (key >= 0) {
		int32 start = input.FindFirst('"', input.FindFirst(':', key) + 1);
		int32 end = start >= 0 ? input.FindFirst('"', start + 1) : -1;
		if (end > start) {
			BString type;
			input.CopyInto(type, start + 1, end - start - 1);
			message.AddString("notification_type", type);
		}
	}

	BMessenger(ROCA_SIGNATURE).SendMessage(&message);
	return 0;
}


// `R oca <URL>`: the Claude tab sets BROWSER to this program, so the URLs
// Claude Code opens (the login page first of all) come here, and go to R
// Chromium or the default browser as the settings say. Claude Code waits for the
// browser command to end and for its output to close, so the browser gets
// none of this process's files, and this process exits at once.
static int
OpenURLAndExit(const char* url)
{
	int null = open("/dev/null", O_RDWR);
	if (null >= 0) {
		dup2(null, STDIN_FILENO);
		dup2(null, STDOUT_FILENO);
		dup2(null, STDERR_FILENO);
		if (null > STDERR_FILENO)
			close(null);
	}
	for (int fd = STDERR_FILENO + 1; fd < 256; fd++)
		close(fd);

	Settings settings;
	settings.Load();
	return OpenWebURL(url, settings.signInWithRChromium,
		settings.allLinksInRChromium) == B_OK ? 0 : 1;
}


class ROcaApp : public BApplication {
public:
	ROcaApp()
		:
		BApplication(ROCA_SIGNATURE),
		fWindow(NULL),
		fCleanupThread(-1),
		fTerminating(false),
		fPendingSelect(-1)
	{
	}

	virtual void ReadyToRun()
	{
		// As Terminal does: SIGCHLD is blocked everywhere and taken by a
		// thread that tells the window to look for finished shells.
		struct sigaction action;
		memset(&action, 0, sizeof(action));
		action.sa_handler = (__sighandler_t)_SigChildHandler;
		sigemptyset(&action.sa_mask);
		sigaction(SIGCHLD, &action, NULL);

		sigset_t blocked;
		sigemptyset(&blocked);
		sigaddset(&blocked, SIGCHLD);
		sigaddset(&blocked, SIGUSR1);
		pthread_sigmask(SIG_BLOCK, &blocked, NULL);

		fCleanupThread = spawn_thread(_CleanupThreadEntry, "child cleanup",
			B_NORMAL_PRIORITY, this);
		if (fCleanupThread >= 0)
			resume_thread(fCleanupThread);

		gMouseClipboard = new BClipboard(MOUSE_CLIPBOARD_NAME, true);
		TermApp::InitDefaultPalette();

		add_system_beep_event(kBeepWaiting);
		add_system_beep_event(kBeepDone);

		app_info info;
		BPath appPath;
		if (GetAppInfo(&info) == B_OK)
			appPath.SetTo(&info.ref);
		BString claudeSettings = WriteClaudeSettings(appPath.Path() != NULL
			? appPath.Path() : "/boot/system/apps/R oca");

		Settings settings;
		settings.Load();
		fWindow = new MainWindow(settings, claudeSettings);
		fWindow->Show();

		for (size_t i = 0; i < fPendingRefs.size(); i++)
			RefsReceived(&fPendingRefs[i]);
		fPendingRefs.clear();
		if (fPendingSelect >= 0)
			_Select(fPendingSelect);
	}

	virtual void ArgvReceived(int32 argc, char** argv)
	{
		// `R oca --select <id>` from a notification; folders given as
		// arguments become projects.
		BMessage refs(B_REFS_RECEIVED);
		const char* cwd = CurrentMessage() != NULL
			? CurrentMessage()->GetString("cwd", NULL) : NULL;
		for (int32 i = 1; i < argc; i++) {
			if (argv[i] == NULL)
				continue;
			if (strcmp(argv[i], "--select") == 0 && i + 1 < argc
				&& argv[i + 1] != NULL) {
				int32 id = atoi(argv[++i]);
				if (fWindow == NULL)
					fPendingSelect = id;
				else
					_Select(id);
				continue;
			}
			BPath path;
			if (argv[i][0] != '/' && cwd != NULL)
				path.SetTo(cwd, argv[i]);
			else
				path.SetTo(argv[i]);
			entry_ref ref;
			if (path.InitCheck() == B_OK
				&& get_ref_for_path(path.Path(), &ref) == B_OK)
				refs.AddRef("refs", &ref);
		}
		if (refs.HasRef("refs"))
			RefsReceived(&refs);
	}

	virtual void RefsReceived(BMessage* message)
	{
		if (fWindow == NULL) {
			fPendingRefs.push_back(*message);
			return;
		}
		BMessage copy(*message);
		copy.what = B_REFS_RECEIVED;
		fWindow->PostMessage(&copy);
	}

	virtual void MessageReceived(BMessage* message)
	{
		switch (message->what) {
			case kMsgClaudeHook:
			case B_KEY_MAP_LOADED:
				if (fWindow != NULL)
					fWindow->PostMessage(message);
				break;
			default:
				BApplication::MessageReceived(message);
		}
	}

	virtual void Quit()
	{
		fTerminating = true;
		if (fCleanupThread >= 0) {
			send_signal(fCleanupThread, SIGUSR1);
			wait_for_thread(fCleanupThread, NULL);
		}
		BApplication::Quit();
	}

private:
	void _Select(int32 id)
	{
		BMessage message(kMsgSelectProject);
		message.AddInt32("project", id);
		fWindow->PostMessage(&message);
	}

	static void _SigChildHandler(int signal, void* data)
	{
	}

	static status_t _CleanupThreadEntry(void* data)
	{
		ROcaApp* app = (ROcaApp*)data;
		sigset_t signals;
		sigemptyset(&signals);
		sigaddset(&signals, SIGCHLD);
		sigaddset(&signals, SIGUSR1);
		for (;;) {
			int signal;
			int error = sigwait(&signals, &signal);
			if (app->fTerminating)
				break;
			if (error == 0 && signal == SIGCHLD && app->fWindow != NULL)
				app->fWindow->PostMessage(kMsgCheckChildren);
		}
		return B_OK;
	}

	MainWindow*		fWindow;
	thread_id		fCleanupThread;
	volatile bool	fTerminating;
	int32			fPendingSelect;
	std::vector<BMessage> fPendingRefs;
};


int
main(int argc, char** argv)
{
	if (argc >= 3 && strcmp(argv[1], "--hook") == 0)
		return SendHook(argv[2]);
	if (argc == 2 && IsWebURL(argv[1]))
		return OpenURLAndExit(argv[1]);

	ROcaApp app;
	app.Run();
	return 0;
}
