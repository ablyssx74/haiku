/*
Open Tracker License

Terms and Conditions

Copyright (c) 1991-2000, Be Incorporated. All rights reserved.

Permission is hereby granted, free of charge, to any person obtaining a copy of
this software and associated documentation files (the "Software"), to deal in
the Software without restriction, including without limitation the rights to
use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies
of the Software, and to permit persons to whom the Software is furnished to do
so, subject to the following conditions:

The above copyright notice and this permission notice applies to all licensees
and shall be included in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF TITLE, MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
BE INCORPORATED BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN
AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF, OR IN CONNECTION
WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

Except as contained in this notice, the name of Be Incorporated shall not be
used in advertising or otherwise to promote the sale, use or other dealings in
this Software without prior written authorization from Be Incorporated.

Tracker(TM), Be(R), BeOS(R), and BeIA(TM) are trademarks or registered
trademarks of Be Incorporated in the United States and other countries. Other
brand product names are registered trademarks or trademarks of their respective
holders.
All rights reserved.
*/


#include "WindowMenuItem.h"

#include <Region.h>

#include <Bitmap.h>
#include <ControlLook.h>
#include <Debug.h>
#include <NaturalCompare.h>
#include <WindowInfo.h>
#include <stdlib.h>
#include <Application.h>
#include <Window.h>

#include "BarApp.h"
#include "BarMenuBar.h"
#include "BarView.h"
#include "SnakeSelector.h"
#include "ExpandoMenuBar.h"
#include "ResourceSet.h"
#include "TeamMenu.h"
#include "WindowMenu.h"

#include "icons.h"


static float sHPad, sVPad, sLabelOffset = 0.0f;


//	#pragma mark - TWindowMenuItem


TWindowMenuItem::TWindowMenuItem(const char* name, int32 id, bool minimized,
	bool local, bool dragging)
	:
	TTruncatableMenuItem(name, NULL),
	fBitmap(NULL),
	fID(id),
	fIsModified(false),
	fIsMinimized(minimized),
	fIsLocal(local),
	fDragging(dragging),
	fExpanded(false),
	fRequireUpdate(false)
{
	_Init(name);
}


void
TWindowMenuItem::GetContentSize(float* width, float* height)
{
	if (width != NULL) {
		if (!fExpanded) {
			*width = sHPad + fLabelWidth + sHPad;
			// The icon can be missing; a text-only item still lays out.
			if (fID >= 0 && fBitmap != NULL)
				*width += fBitmap->Bounds().Width() + sLabelOffset;
		} else
			*width = Frame().Width()/* - sHPad*/;
	}

	// Note: when the item is in "expanded mode", ie embedded into
	// the Deskbar itself, then a truncated label is used in SetLabel()
	// The code here is ignorant of this fact, but it doesn't seem to
	// hurt anything.

	if (height != NULL) {
		*height = (fID >= 0 && fBitmap != NULL)
			? fBitmap->Bounds().Height() : 0.0f;
		float labelHeight = fLabelAscent + fLabelDescent;
		*height = (labelHeight > *height) ? labelHeight : *height;
		*height += sVPad * 2;
	}
}


void
TWindowMenuItem::Draw()
{
	if (!fExpanded) {
		BMenu* pillMenu = Menu();
		rgb_color pillFill, pillText;
		if (pillMenu != NULL && SnakeSelector::PillMenu(pillMenu, &pillFill, &pillText)) {
			// in a pill menu the menu paints the background and the lit row; the label is drawn in the pill's colours
			pillMenu->PushState();
			pillMenu->MovePenTo(ContentLocation());
			DrawContent();
			pillMenu->PopState();
			return;
		}
		BMenuItem::Draw();
		return;
	}

	TBarView* pillBar = (static_cast<TBarApp*>(be_app))->BarView();
	if (pillBar != NULL && pillBar->PillLook()) {
		// the dark box behind the windows is painted by the menu; the row under the pointer is lit
		BMenu* pillMenu = Menu();
		pillMenu->PushState();
		if (IsEnabled() && IsSelected() && !pillMenu->IsRedrawAfterSticky()
			&& !pillBar->Dragging()) {
			rgb_color hot;
			pillBar->PillColors(NULL, &hot, NULL, NULL, NULL);
			BRect row(Frame());
			row.InsetBy(10, 1);
			pillMenu->SetDrawingMode(B_OP_ALPHA);
			pillMenu->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
			pillMenu->SetHighColor(hot);
			if (pillBar->Vertical()) {
				// reaches the box's straight right end at the window's edge
				BRect shape = row;
				if (pillBar->Left()) {
					row.left = Frame().left;
					shape.left = row.left - 12;
					shape.right = row.right;
				} else {
					row.right = Frame().right;
					shape.right = row.right + 12;
				}
				BRegion clip(row);
				pillMenu->ConstrainClippingRegion(&clip);
				pillMenu->FillRoundRect(shape, 6, 6);
				pillMenu->ConstrainClippingRegion(NULL);
			} else
				pillMenu->FillRoundRect(row, 6, 6);
		}
		pillMenu->SetDrawingMode(B_OP_COPY);
		DrawContent();
		pillMenu->PopState();
		return;
	}

	// TODO: Tint this smartly based on the low color, this does
	// nothing to black.
	rgb_color menuColor = tint_color(ui_color(B_MENU_BACKGROUND_COLOR), 1.07);
	BRect frame(Frame());
	BMenu* menu = Menu();

	menu->PushState();

	// if not selected or being tracked on, fill with gray
	TBarView* barview = (static_cast<TBarApp*>(be_app))->BarView();
	if ((!IsSelected() && !menu->IsRedrawAfterSticky())
		|| barview->Dragging() || !IsEnabled()) {

		rgb_color shadow = tint_color(menuColor, 1.09);
		menu->SetHighColor(shadow);
		frame.right = frame.left + sHPad / 2;
		menu->FillRect(frame);

		menu->SetHighColor(menuColor);
		frame.left = frame.right + 1;
		frame.right = Frame().right;
		menu->FillRect(frame);
	}

	if (IsEnabled() && IsSelected() && !menu->IsRedrawAfterSticky()) {
		// fill
		rgb_color backColor = tint_color(menuColor,
			B_HIGHLIGHT_BACKGROUND_TINT);
		menu->SetLowColor(backColor);
		menu->SetHighColor(backColor);
		menu->FillRect(frame);
	} else {
		menu->SetLowColor(menuColor);
		menu->SetHighColor(menuColor);
	}

	DrawContent();

	menu->PopState();
}


void
TWindowMenuItem::DrawContent()
{
	BMenu* menu = Menu();
	BPoint contentLocation = ContentLocation() + BPoint(sHPad, 0);

	if (fID >= 0 && fBitmap != NULL) {
		menu->SetDrawingMode(B_OP_OVER);

		const float bitmapWidth = fBitmap->Bounds().Width(),
			bitmapHeight = fBitmap->Bounds().Height();
		float shiftedBy = 0.0f;
		if (bitmapWidth > bitmapHeight) {
			shiftedBy = (bitmapHeight + 1) / 2.0f;
			contentLocation.x -= shiftedBy;
		}

		float height;
		GetContentSize(NULL, &height);
		contentLocation.y += (height - bitmapHeight) / 2;

		menu->MovePenTo(contentLocation);
		menu->DrawBitmapAsync(fBitmap);

		contentLocation.x += shiftedBy;
		contentLocation.x += (bitmapWidth - shiftedBy) + sLabelOffset;
	}
	contentLocation.y = ContentLocation().y + sVPad + fLabelAscent;

	menu->SetDrawingMode(B_OP_COPY);
	menu->MovePenTo(contentLocation);

	if (IsSelected())
		menu->SetHighColor(ui_color(B_MENU_SELECTED_ITEM_TEXT_COLOR));
	else
		menu->SetHighColor(ui_color(B_MENU_ITEM_TEXT_COLOR));
	if (!fExpanded) {
		rgb_color pillFill, pillText;
		if (SnakeSelector::PillMenu(menu, &pillFill, &pillText)) {
			menu->SetHighColor(IsSelected() && IsEnabled() ? SnakeSelector::TextOn(SnakeSelector::Accent())
				: pillText);
			if (!IsEnabled())
				menu->SetHighColor(tint_color(pillFill, B_DARKEN_2_TINT));
		}
	}
	{
		TBarView* pillBar = (static_cast<TBarApp*>(be_app))->BarView();
		if (fExpanded && pillBar != NULL && pillBar->PillLook()) {
			rgb_color boxText, hot;
			pillBar->PillColors(NULL, &hot, NULL, NULL, &boxText);
			menu->SetHighColor(IsSelected() ? TBarView::PillTextOn(hot) : boxText);
		}
	}

	float labelWidth = menu->StringWidth(Label());
	BPoint penLocation = menu->PenLocation();
	float offset = penLocation.x - Frame().left;

	menu->DrawString(Label(labelWidth + offset));
}


// Is this the window in front of all the others (a normal one, visible in the current workspace)?
static bool
IsFrontWindow(int32 id)
{
	int32* tokens = NULL;
	int32 count = 0;
	if (BPrivate::get_window_order(-1, &tokens, &count) != B_OK || tokens == NULL)
		return false;

	bool isFront = false;
	for (int32 i = 0; i < count; i++) {
		client_window_info* info = get_window_info(tokens[i]);
		if (info == NULL)
			continue;
		// (the Deskbar's own windows come to the front when they are clicked: they do not count)
		bool candidate = info->feel == B_NORMAL_WINDOW_FEEL && info->layer > 2
			&& !info->is_mini && info->team != be_app->Team();
		free(info);
		if (candidate) {
			isFront = tokens[i] == id;
			break;
		}
	}
	free(tokens);
	return isFront;
}


status_t
TWindowMenuItem::Invoke(BMessage* /*message*/)
{
	if (!fDragging) {
		if (fID >= 0) {
			// a click minimizes the window that is in front, and brings any other to the front (Control
			// minimizes it in any case)
			int32 action = ((modifiers() & B_CONTROL_KEY) != 0
					|| (!fIsMinimized && IsFrontWindow(fID)))
				? B_MINIMIZE_WINDOW : B_BRING_TO_FRONT;

			bool doZoom = false;
			BRect zoomRect(0.0f, 0.0f, 0.0f, 0.0f);
			BMenuItem* item;
			if (!fExpanded)
				item = Menu()->Superitem();
			else
				item = this;

			if (item->Menu()->Window() != NULL) {
				zoomRect = item->Menu()->ConvertToScreen(item->Frame());
				doZoom = (fIsMinimized && action == B_BRING_TO_FRONT)
					|| (!fIsMinimized && action == B_MINIMIZE_WINDOW);
			}

			do_window_action(fID, action, zoomRect, doZoom);
		}
	}
	return B_OK;
}


void
TWindowMenuItem::SetTo(const char* name, int32 id, bool minimized,
	bool local, bool dragging)
{
	fIsModified = fIsLocal != local || fIsMinimized != minimized;

	fID = id;
	fIsMinimized = minimized;
	fIsLocal = local;
	fDragging = dragging;
	fRequireUpdate = false;

	_Init(name);
}


/*static*/ int32
TWindowMenuItem::InsertIndexFor(BMenu* menu, int32 startIndex,
	TWindowMenuItem* newItem)
{
	for (int32 index = startIndex;; index++) {
		TWindowMenuItem* item
			= dynamic_cast<TWindowMenuItem*>(menu->ItemAt(index));
		if (item == NULL
			|| NaturalCompare(item->Label(), newItem->Label()) > 0) {
			return index;
		}
	}
}


//	#pragma mark - TWindowMenuItem private methods


void
TWindowMenuItem::_Init(const char* name)
{
	if (sHPad == 0.0f) {
		// Initialize the padding values.
		sHPad = be_control_look->ComposeSpacing(B_USE_ITEM_SPACING) - 1.0f;
		sVPad = ceilf(be_control_look->ComposeSpacing(B_USE_SMALL_SPACING) / 4.0f);
		sLabelOffset = ceilf((be_control_look->DefaultLabelSpacing() / 3.0f) * 4.0f);
	}

	TBarApp* app = static_cast<TBarApp*>(be_app);
	fBitmap = app->FetchWindowIcon(fIsLocal, fIsMinimized);

	// use menu font (parent font not available yet)
	menu_info info;
	get_menu_info(&info);
	BFont font;
	font.SetFamilyAndStyle(info.f_family, info.f_style);
	font.SetSize(info.font_size);
	fLabelWidth = ceilf(font.StringWidth(name));
	font_height fontHeight;
	font.GetHeight(&fontHeight);
	fLabelAscent = ceilf(fontHeight.ascent);
	fLabelDescent = ceilf(fontHeight.descent + fontHeight.leading);

	SetLabel(name);
}
