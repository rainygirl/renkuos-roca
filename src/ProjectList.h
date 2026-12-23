/*
 * Copyright 2026 rainygirl. Distributed under the terms of the MIT License.
 */
#ifndef ROCA_PROJECT_LIST_H
#define ROCA_PROJECT_LIST_H


#include <ListItem.h>
#include <ListView.h>
#include <String.h>

#include "Common.h"


// A project in the sidebar: its folder's name, the path under it, and a
// light with a word for what Claude is doing there.
class ProjectItem : public BListItem {
public:
								ProjectItem(int32 id, const BString& path);

			int32				ID() const { return fID; }
			const BString&		Path() const { return fPath; }
			const BString&		Name() const { return fName; }
			void				SetState(ClaudeState state)
									{ fState = state; }
			ClaudeState			State() const { return fState; }

	virtual	void				DrawItem(BView* owner, BRect frame,
									bool complete);
	virtual	void				Update(BView* owner, const BFont* font);

private:
			int32				fID;
			BString				fPath;
			BString				fName;
			ClaudeState			fState;
};


#endif	// ROCA_PROJECT_LIST_H
