/*
 * Copyright 2026 rainygirl. Distributed under the terms of the MIT License.
 */
#ifndef ROCA_PROJECT_VIEW_H
#define ROCA_PROJECT_VIEW_H


#include <InterfaceDefs.h>
#include <String.h>
#include <View.h>

#include <vector>

#include "Common.h"
#include "TermView.h"


class BCardLayout;
class BStringView;
class StatusStrip;
class TabBar;


// One project: its tabs, each a terminal in the project's folder. The first
// runs Claude Code with R oca's hooks; "+" adds shells. Under the terminals a
// strip says what Claude is doing.
class ProjectView : public BView, private TermView::Listener {
public:
								ProjectView(int32 id, const BString& path,
									const BString& claudeSettings);
	virtual						~ProjectView();

			int32				ID() const { return fID; }
			const BString&		Path() const { return fPath; }

			void				AddSession(bool claude);
			void				CloseCurrentTab();
			void				SelectTab(int32 index);
			int32				CountTabs() const { return fSessions.size(); }
			void				FocusTerminal();

			void				SetClaudeState(ClaudeState state);
			ClaudeState			State() const { return fState; }

			// Terminal's MSG_CHECK_CHILDREN: close tabs whose shell is gone.
			void				CheckChildren();
			void				KeymapChanged();

	virtual	void				AttachedToWindow();
	virtual	void				MessageReceived(BMessage* message);

private:
			struct Session {
				int32			id;
				bool			claude;
				TermView*		view;
				BView*			scrollView;
			};

	// TermView::Listener; called in the window thread.
	virtual	void				NotifyTermViewQuit(TermView* view,
									int32 reason);
	virtual	void				SetTermViewTitle(TermView* view,
									const char* title);
	virtual	void				PreviousTermView(TermView* view);
	virtual	void				NextTermView(TermView* view);

			int32				_IndexOf(TermView* view) const;
			int32				_IndexOfID(int32 id) const;
			void				_RemoveSession(int32 index, bool ask);
	static	BString				_AppPath();
			void				_UpdateEmpty();
			void				_SetColors(TermView* view, BView* container);

			int32				fID;
			BString				fPath;
			BString				fClaudeSettings;
			ClaudeState			fState;
			std::vector<Session> fSessions;
			int32				fNextSessionID;
			int32				fShellCount;

			TabBar*				fTabBar;
			BView*				fCards;
			BCardLayout*		fCardLayout;
			BView*				fEmpty;
			StatusStrip*		fStatus;

			key_map*			fKeymap;
			char*				fKeymapChars;
};


#endif	// ROCA_PROJECT_VIEW_H
