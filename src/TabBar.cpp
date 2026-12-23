/*
 * Copyright 2026 rainygirl. Distributed under the terms of the MIT License.
 */


#include "TabBar.h"

#include <ControlLook.h>
#include <Window.h>

#include <algorithm>


static const float kPadding = 10;
static const float kLight = 7;
static const float kMinTabWidth = 96;


rgb_color
StateColor(ClaudeState state)
{
	switch (state) {
		case CLAUDE_READY:
			return make_color(150, 150, 150);
		case CLAUDE_IDLE:
			return make_color(110, 110, 120);
		case CLAUDE_WORKING:
			return make_color(60, 120, 230);
		case CLAUDE_WAITING:
			return make_color(245, 150, 20);
		case CLAUDE_DONE:
			return make_color(40, 180, 70);
		case CLAUDE_ERROR:
			return make_color(210, 50, 50);
		default:
			return make_color(0, 0, 0, 0);
	}
}


TabBar::TabBar(const BMessenger& target)
	:
	BView("tab bar", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
	fSelection(-1),
	fHoverClose(-1),
	fTarget(target)
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
}


void
TabBar::AddTab(const char* label, bool claude)
{
	Tab tab;
	tab.label = label;
	tab.claude = claude;
	tab.state = claude ? CLAUDE_READY : CLAUDE_NONE;
	fTabs.push_back(tab);
	Invalidate();
}


void
TabBar::RemoveTab(int32 index)
{
	if (index < 0 || index >= (int32)fTabs.size())
		return;
	fTabs.erase(fTabs.begin() + index);
	if (fSelection >= (int32)fTabs.size())
		fSelection = fTabs.size() - 1;
	fHoverClose = -1;
	Invalidate();
}


void
TabBar::Select(int32 index)
{
	fSelection = index;
	Invalidate();
}


void
TabBar::SetState(int32 index, ClaudeState state)
{
	if (index < 0 || index >= (int32)fTabs.size())
		return;
	fTabs[index].state = state;
	Invalidate();
}


float
TabBar::_Height() const
{
	font_height height;
	GetFontHeight(&height);
	return ceilf(height.ascent + height.descent + height.leading) + 12;
}


BRect
TabBar::_TabFrame(int32 index) const
{
	float x = 4;
	for (int32 i = 0; i <= index && i < (int32)fTabs.size(); i++) {
		float width = StringWidth(fTabs[i].label.String()) + 2 * kPadding
			+ 16 + (fTabs[i].claude ? kLight + 6 : 0);
		width = std::max(width, kMinTabWidth);
		if (i == index)
			return BRect(x, 3, x + width, _Height() - 1);
		x += width + 2;
	}
	return BRect();
}


BRect
TabBar::_CloseFrame(int32 index) const
{
	BRect tab = _TabFrame(index);
	float middle = (tab.top + tab.bottom) / 2;
	return BRect(tab.right - kPadding - 8, middle - 4, tab.right - kPadding,
		middle + 4);
}


BRect
TabBar::_PlusFrame() const
{
	float x = 4;
	if (!fTabs.empty())
		x = _TabFrame(fTabs.size() - 1).right + 6;
	float height = _Height();
	return BRect(x, 4, x + height - 8, height - 4);
}


void
TabBar::Draw(BRect updateRect)
{
	rgb_color base = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
	BRect bounds = Bounds();

	SetHighColor(tint_color(base, B_DARKEN_1_TINT));
	FillRect(bounds);
	SetHighColor(tint_color(base, B_DARKEN_3_TINT));
	StrokeLine(BPoint(bounds.left, bounds.bottom),
		BPoint(bounds.right, bounds.bottom));

	font_height fh;
	GetFontHeight(&fh);

	for (int32 i = 0; i < (int32)fTabs.size(); i++) {
		BRect frame = _TabFrame(i);
		bool selected = i == fSelection;
		rgb_color fill = selected ? base : tint_color(base, B_DARKEN_2_TINT);

		SetHighColor(fill);
		FillRoundRect(frame, 4, 4);
		if (selected)
			FillRect(BRect(frame.left, frame.bottom - 4, frame.right,
				bounds.bottom));
		SetHighColor(tint_color(base, B_DARKEN_3_TINT));
		StrokeRoundRect(frame, 4, 4);
		if (selected) {
			SetHighColor(fill);
			StrokeLine(BPoint(frame.left + 1, bounds.bottom),
				BPoint(frame.right - 1, bounds.bottom));
		}

		float x = frame.left + kPadding;
		float baseline = (frame.top + frame.bottom
			+ fh.ascent - fh.descent) / 2;
		if (fTabs[i].claude) {
			rgb_color light = StateColor(fTabs[i].state);
			if (light.alpha != 0) {
				float middle = (frame.top + frame.bottom) / 2;
				BRect dot(x, middle - kLight / 2, x + kLight,
					middle + kLight / 2);
				SetHighColor(light);
				FillEllipse(dot);
				SetHighColor(tint_color(light, B_DARKEN_2_TINT));
				StrokeEllipse(dot);
			}
			x += kLight + 6;
		}
		SetHighColor(selected ? text : tint_color(text, B_LIGHTEN_1_TINT));
		SetLowColor(fill);
		DrawString(fTabs[i].label.String(), BPoint(x, baseline));

		BRect close = _CloseFrame(i);
		SetHighColor(i == fHoverClose ? make_color(200, 40, 40)
			: tint_color(base, B_DARKEN_4_TINT));
		SetPenSize(1.5);
		StrokeLine(close.LeftTop(), close.RightBottom());
		StrokeLine(close.RightTop(), close.LeftBottom());
		SetPenSize(1);
	}

	BRect plus = _PlusFrame();
	SetHighColor(tint_color(base, B_DARKEN_4_TINT));
	float cx = (plus.left + plus.right) / 2;
	float cy = (plus.top + plus.bottom) / 2;
	float arm = std::min(plus.Width(), plus.Height()) / 2 - 2;
	SetPenSize(2);
	StrokeLine(BPoint(cx - arm, cy), BPoint(cx + arm, cy));
	StrokeLine(BPoint(cx, cy - arm), BPoint(cx, cy + arm));
	SetPenSize(1);
}


void
TabBar::MouseDown(BPoint where)
{
	int32 buttons = 0;
	if (Window()->CurrentMessage() != NULL)
		Window()->CurrentMessage()->FindInt32("buttons", &buttons);

	if (_PlusFrame().InsetByCopy(-3, -3).Contains(where)) {
		fTarget.SendMessage(kMsgNewShellTab);
		return;
	}
	for (int32 i = 0; i < (int32)fTabs.size(); i++) {
		if (!_TabFrame(i).Contains(where))
			continue;
		bool close = _CloseFrame(i).InsetByCopy(-4, -4).Contains(where)
			|| (buttons & B_TERTIARY_MOUSE_BUTTON) != 0;
		BMessage message(close ? kMsgCloseTab : kMsgSelectTab);
		message.AddInt32("index", i);
		fTarget.SendMessage(&message);
		return;
	}
}


void
TabBar::MouseMoved(BPoint where, uint32 transit, const BMessage* dragMessage)
{
	int32 hover = -1;
	if (transit != B_EXITED_VIEW) {
		for (int32 i = 0; i < (int32)fTabs.size(); i++) {
			if (_CloseFrame(i).InsetByCopy(-4, -4).Contains(where))
				hover = i;
		}
	}
	if (hover != fHoverClose) {
		fHoverClose = hover;
		Invalidate();
	}
}


BSize
TabBar::MinSize()
{
	return BSize(60, _Height());
}


BSize
TabBar::MaxSize()
{
	return BSize(B_SIZE_UNLIMITED, _Height());
}


BSize
TabBar::PreferredSize()
{
	return BSize(400, _Height());
}
