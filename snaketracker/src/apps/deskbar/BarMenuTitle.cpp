/*
 * Copyright 2026, Dario Casalinuovo. All rights reserved.
 */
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


#include "BarMenuTitle.h"

#include <ControlLook.h>
#include <IconUtils.h>
#include <Debug.h>
#include <Font.h>

#include <Bitmap.h>
#include <IconUtils.h>

#include <algorithm>

#include "BarApp.h"
#include "BarView.h"
#include "BarWindow.h"
#include "DeskbarMenu.h"
#include "HeaderIcon.h"
#include "SnakeHeader.h"
#include "ResourceSet.h"
#include "icons.h"
#include <Region.h>


TBarMenuTitle::TBarMenuTitle(float width, float height, const BBitmap* icon, BMenu* menu,
	TBarView* barView)
	:
	BMenuItem(menu, new BMessage(B_REFS_RECEIVED)),
	fWidth(width),
	fHeight(height),
	fIcon(icon),
	fLeafIcon(NULL),
	fLeafStamp(0),
	fMenu(menu),
	fBarView(barView),
	fInitStatus(B_NO_INIT)
{
	if (fMenu == NULL || fBarView == NULL)
		fInitStatus = B_BAD_VALUE;
	else
		fInitStatus = B_OK;
}


TBarMenuTitle::~TBarMenuTitle()
{
	delete fLeafIcon;
}


void
TBarMenuTitle::SetContentSize(float width, float height)
{
	fWidth = width;
	fHeight = height;
}


void
TBarMenuTitle::GetContentSize(float* width, float* height)
{
	*width = fWidth;
	*height = fHeight;
}


void
TBarMenuTitle::Draw()
{
	BMenu* menu = Menu();
	if (fInitStatus != B_OK || menu == NULL)
		return;

	BRect frame(Frame());
	rgb_color base = ui_color(B_MENU_BACKGROUND_COLOR);

	menu->PushState();

	BRect windowBounds = menu->Window()->Bounds();
	if (frame.right > windowBounds.right)
		frame.right = windowBounds.right;

	// fill in background
	if (fBarView != NULL && fBarView->PillLook()) {
		// (the bar paints the leaf's block; an open menu does not change it)
	} else if (IsSelected()) {
		be_control_look->DrawMenuItemBackground(menu, frame, frame, base,
			BControlLook::B_ACTIVATED);
	} else
		be_control_look->DrawButtonBackground(menu, frame, frame, base);

	menu->MovePenTo(ContentLocation());
	DrawContent();

	menu->PopState();
}


void
TBarMenuTitle::DrawContent()
{
	BMenu* menu = Menu();
	if (menu == NULL)
		return;

	const BRect frame(Frame());
#ifdef __VOS__
	// ("Use System Logo": Vitruvian's wordmark; a header too narrow to read it in keeps the icon)
	if (dynamic_cast<TDeskbarMenu*>(fMenu) != NULL && UsesSystemLogo() && frame.Width() >= 70) {
		DrawVitruvianWordmark(menu, frame, HeaderIconPercent(), HeaderAlignment(), HeaderVerticalAlignment(),
			ui_color(B_MENU_ITEM_TEXT_COLOR));
		return;
	}
#endif
	// (the icon's see-through parts stay see-through)
	menu->SetDrawingMode(B_OP_ALPHA);
	// the header's snake grows with the icons of the tabs (Deskbar preferences), a little larger than they are
	const BBitmap* icon = fIcon;
	if (icon == NULL)
		return;
	if (dynamic_cast<TDeskbarMenu*>(fMenu) != NULL) {
		// (a taller header, set in the SnakeTracker Settings, has a larger icon: it fills the header, or the part of it that was set)
		int32 size = std::max((int32)fIcon->Bounds().IntegerWidth() + 1,
			static_cast<TBarApp*>(be_app)->TeamIconSize() + 8) + HeaderExtraHeight();
		const int32 room = (int32)std::min(frame.Width(), frame.Height()) - 2;
		const bool system = UsesSystemLogo();
		if (size > room && room > 0 && !system)
			size = room;
		// (less of the header, when it was set so: the rest is room to put the icon at the top or the bottom)
		if (HeaderIconPercent() != 100 && size > 8 && (HeaderIconPercent() < 100 || system))
			size = std::max((int32)8, (size * HeaderIconPercent()) / 100);
		// (the system's logo, made larger, still goes no wider than the header)
		if (system && size > frame.Width() - 2 && frame.Width() > 10)
			size = (int32)frame.Width() - 2;
		const int64 stamp = HeaderIconStamp();
		if (fLeafIcon == NULL || fLeafIcon->Bounds().IntegerWidth() + 1 != size || fLeafStamp != stamp) {
			// (the built-in snake, or the vector icon the user chose)
			BBitmap* bitmap = HeaderIconBitmap(size);
			if (bitmap != NULL) {
				delete fLeafIcon;
				fLeafIcon = bitmap;
				fLeafStamp = stamp;
			}
		}
		if (fLeafIcon != NULL)
			icon = fLeafIcon;
	}

	BRect iconRect(icon->Bounds().OffsetToCopy(frame.LeftTop()));

	float widthOffset = rintf((frame.Width() - iconRect.Width()) / 2);
	float heightOffset = rintf((frame.Height() - iconRect.Height()) / 2);
	if (dynamic_cast<TDeskbarMenu*>(fMenu) != NULL) {
		// (the icon sits at the left or the right of the header, a little in from the edge, when it is set to)
		const int32 alignment = HeaderAlignment();
		if (alignment == 0)
			widthOffset = std::min(widthOffset, 6.0f);
		else if (alignment == 2)
			widthOffset = std::max(widthOffset, frame.Width() - iconRect.Width() - 6.0f);
	}

	if (dynamic_cast<TDeskbarMenu*>(fMenu) != NULL) {
		// (and at the top or the bottom, a little in from the edge, when it is set to)
		const int32 vertical = HeaderVerticalAlignment();
		if (vertical == 0)
			heightOffset = std::min(heightOffset, 2.0f);
		else if (vertical == 2)
			heightOffset = std::max(heightOffset, frame.Height() - iconRect.Height() - 2.0f);
	}

	// (the snake sits in the middle of the header, unless it was set to the left or the right, the top or the bottom)
	iconRect.OffsetBy(widthOffset, heightOffset);

	// clip to menu item frame
	if (iconRect.Width() > frame.Width()) {
		float diff = iconRect.Width() - frame.Width();
		BRect mask(iconRect.InsetByCopy(floorf(diff / 2), 0));
		BRegion clipping(mask);
		menu->ConstrainClippingRegion(&clipping);
	}

	menu->DrawBitmapAsync(icon, iconRect);
	menu->ConstrainClippingRegion(NULL);
}


status_t
TBarMenuTitle::Invoke(BMessage* message)
{
	if (fInitStatus != B_OK || fBarView == NULL)
		return fInitStatus;

	BLooper* looper = fBarView->Looper();
	if (looper->Lock()) {
		// tell barview to add the refs to the deskbar menu
		fBarView->HandleDeskbarMenu(NULL);
		looper->Unlock();
	}

	return BMenuItem::Invoke(message);
}
