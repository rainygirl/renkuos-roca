/*
 * Copyright 2026 rainygirl. Distributed under the terms of the MIT License.
 */
#ifndef ROCA_TAB_BAR_H
#define ROCA_TAB_BAR_H


#include <Messenger.h>
#include <String.h>
#include <View.h>

#include <vector>

#include "Common.h"


// The row of tabs over a project's terminals: a label and a close box per
// tab, a state light on Claude tabs, and "+" at the end for a new shell.
// Clicks become messages to the target: kMsgSelectTab and kMsgCloseTab with
// "index", kMsgNewShellTab.
class TabBar : public BView {
public:
								TabBar(const BMessenger& target);

			void				AddTab(const char* label, bool claude);
			void				RemoveTab(int32 index);
			void				Select(int32 index);
			int32				Selection() const { return fSelection; }
			int32				CountTabs() const { return fTabs.size(); }
			void				SetState(int32 index, ClaudeState state);
			void				SetTarget(const BMessenger& target)
									{ fTarget = target; }

	virtual	void				Draw(BRect updateRect);
	virtual	void				MouseDown(BPoint where);
	virtual	void				MouseMoved(BPoint where, uint32 transit,
									const BMessage* dragMessage);
	virtual	BSize				MinSize();
	virtual	BSize				MaxSize();
	virtual	BSize				PreferredSize();

private:
			struct Tab {
				BString			label;
				bool			claude;
				ClaudeState		state;
			};

			BRect				_TabFrame(int32 index) const;
			BRect				_CloseFrame(int32 index) const;
			BRect				_PlusFrame() const;
			float				_Height() const;

			std::vector<Tab>	fTabs;
			int32				fSelection;
			int32				fHoverClose;
			BMessenger			fTarget;
};


// The colour of a state light; alpha 0 for none.
rgb_color StateColor(ClaudeState state);


#endif	// ROCA_TAB_BAR_H
