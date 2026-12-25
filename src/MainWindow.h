/*
 * Copyright 2026 rainygirl. Distributed under the terms of the MIT License.
 */
#ifndef ROCA_MAIN_WINDOW_H
#define ROCA_MAIN_WINDOW_H


#include <String.h>
#include <Window.h>

#include <map>

#include "Common.h"
#include "Settings.h"


class BBitmap;
class BCardLayout;
class BFilePanel;
class BListView;
class BMenuItem;
class BSplitView;
class ProjectItem;
class ProjectView;


class MainWindow : public BWindow {
public:
								MainWindow(const Settings& settings,
									const BString& claudeSettings);
	virtual						~MainWindow();

	virtual	void				MessageReceived(BMessage* message);
	virtual	bool				QuitRequested();
	virtual	void				WindowActivated(bool active);

private:
			void				_AddProject(const BString& path, int32 id,
									bool select);
			void				_RemoveSelectedProject();
			void				_ShowSelectedProject();
			void				_SelectProject(int32 id);
			void				_ClaudeHook(BMessage* message);
			void				_Notify(ProjectItem* item, ClaudeState state);
			void				_ForwardToCurrent(BMessage* message);
			void				_SaveSettings();

			ProjectItem*		_ItemFor(int32 id) const;
			ProjectView*		_CurrentView() const;

			Settings			fSettings;
			BString				fClaudeSettings;
			BSplitView*			fSplit;
			BListView*			fList;
			BView*				fCards;
			BCardLayout*		fCardLayout;
			BView*				fWelcome;
			std::map<int32, ProjectView*> fViews;
			BFilePanel*			fPanel;
			BBitmap*			fIcon;
			BMenuItem*			fSignInItem;
			BMenuItem*			fAllLinksItem;
};


#endif	// ROCA_MAIN_WINDOW_H
