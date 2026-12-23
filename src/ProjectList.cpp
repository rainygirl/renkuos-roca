/*
 * Copyright 2026 rainygirl. Distributed under the terms of the MIT License.
 */


#include "ProjectList.h"

#include <Path.h>
#include <View.h>

#include "Strings.h"
#include "TabBar.h"


ProjectItem::ProjectItem(int32 id, const BString& path)
	:
	fID(id),
	fPath(path),
	fState(CLAUDE_NONE)
{
	BPath p(path.String());
	fName = p.Leaf() != NULL ? p.Leaf() : path.String();
}


void
ProjectItem::Update(BView* owner, const BFont* font)
{
	font_height fh;
	font->GetHeight(&fh);
	float line = ceilf(fh.ascent + fh.descent + fh.leading);
	SetWidth(owner->Bounds().Width());
	SetHeight(line * 2 + 10);
}


void
ProjectItem::DrawItem(BView* owner, BRect frame, bool complete)
{
	rgb_color background = IsSelected()
		? ui_color(B_LIST_SELECTED_BACKGROUND_COLOR)
		: ui_color(B_LIST_BACKGROUND_COLOR);
	rgb_color text = IsSelected() ? ui_color(B_LIST_SELECTED_ITEM_TEXT_COLOR)
		: ui_color(B_LIST_ITEM_TEXT_COLOR);

	owner->SetHighColor(background);
	owner->FillRect(frame);
	owner->SetLowColor(background);

	BFont font;
	owner->GetFont(&font);
	font_height fh;
	font.GetHeight(&fh);
	float line = ceilf(fh.ascent + fh.descent + fh.leading);

	// The light.
	float x = frame.left + 8;
	rgb_color light = StateColor(fState);
	float middle = frame.top + 5 + line / 2;
	if (light.alpha != 0) {
		BRect dot(x, middle - 4, x + 8, middle + 4);
		owner->SetHighColor(light);
		owner->FillEllipse(dot);
		owner->SetHighColor(tint_color(light, B_DARKEN_2_TINT));
		owner->StrokeEllipse(dot);
	}
	x += 14;

	// The name, bold, and on the right the state in words.
	const char* stateText = NULL;
	switch (fState) {
		case CLAUDE_WORKING: stateText = T("working"); break;
		case CLAUDE_WAITING: stateText = T("waiting"); break;
		case CLAUDE_DONE: stateText = T("done"); break;
		case CLAUDE_ERROR: stateText = T("error"); break;
		default: break;
	}
	float right = frame.right - 6;
	if (stateText != NULL) {
		BFont small(font);
		small.SetSize(font.Size() * 0.85);
		owner->SetFont(&small);
		float width = owner->StringWidth(stateText);
		owner->SetHighColor(IsSelected() ? text
			: tint_color(light, B_DARKEN_1_TINT));
		owner->DrawString(stateText,
			BPoint(right - width, frame.top + 5 + fh.ascent));
		right -= width + 6;
	}

	BFont bold(font);
	bold.SetFace(B_BOLD_FACE);
	owner->SetFont(&bold);
	owner->SetHighColor(text);
	BString name(fName);
	bold.TruncateString(&name, B_TRUNCATE_END, right - x);
	owner->DrawString(name.String(), BPoint(x, frame.top + 5 + fh.ascent));

	BFont small(font);
	small.SetSize(font.Size() * 0.85);
	owner->SetFont(&small);
	owner->SetHighColor(tint_color(text, IsSelected() ? B_NO_TINT
		: B_LIGHTEN_1_TINT));
	BString path(fPath);
	small.TruncateString(&path, B_TRUNCATE_MIDDLE, frame.right - 6 - x);
	owner->DrawString(path.String(),
		BPoint(x, frame.top + 5 + line + fh.ascent * 0.85));

	owner->SetFont(&font);
}
