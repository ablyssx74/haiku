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

Tracker(TM), Be(R), BeOS(R), and BeIA(TM) are trademarks or registered trademarks
of Be Incorporated in the United States and other countries. Other brand product
names are registered trademarks or trademarks of their respective holders.
All rights reserved.
*/

// DesktopPoseView adds support for displaying integrated desktops
// from multiple volumes to BPoseView
//
// Used by the Desktop window and by the root view in file panels


#include "DesktopPoseView.h"

#include "SnakeSettingsWindow.h"

#include <NodeMonitor.h>
#include <Path.h>
#include <Screen.h>
#include <Volume.h>
#include <VolumeRoster.h>

#include "Background.h"
#include "Commands.h"
#include "DeskWindow.h"
#include "FSUtils.h"
#include "PoseList.h"
#include "Tracker.h"
#include "TrackerDefaults.h"
#include "TrackerSettings.h"
#include "TrackerString.h"


//	#pragma mark - DesktopPoseView


DesktopPoseView::DesktopPoseView(Model* model, uint32 viewMode)
	:
	BPoseView(model, viewMode),
	fTookPress(false)
{
	SetFlags(Flags() | B_DRAW_ON_CHILDREN);
}


void
DesktopPoseView::AttachedToWindow()
{
	AddFilter(new TPoseViewFilter(this));

	_inherited::AttachedToWindow();

	ApplyHideIcons();

	if (!IsFilePanel())
		fAnimation.Start(this);
}


// A piece of the animated wallpaper can be picked up with the left button (where no icon is, or a bird on one), carried,
// and put down somewhere else.
void
DesktopPoseView::MouseDown(BPoint where)
{
	BMessage* message = Window() != NULL ? Window()->CurrentMessage() : NULL;
	// (Wallpaper Distort, when it is set to begin at a press: where no icon is, the press is also what starts a patch)
	if (!IsFilePanel() && message != NULL && FindPose(where) == NULL)
		fAnimation.DistortPress(where, message->GetInt32("buttons", 0));
	if (!IsFilePanel() && message != NULL && message->GetInt32("buttons", 0) == B_PRIMARY_MOUSE_BUTTON
		&& (modifiers() & (B_SHIFT_KEY | B_COMMAND_KEY | B_CONTROL_KEY | B_OPTION_KEY)) == 0
		&& fAnimation.Grab(this, where, FindPose(where) != NULL)) {
		SetMouseEventMask(B_POINTER_EVENTS, B_NO_POINTER_HISTORY);
		fTookPress = true;
		return;
	}
	fTookPress = false;
	_inherited::MouseDown(where);
}


// (the tracking filter reports a drag or a long press of a button the pieces have taken: not for the Desktop to start
// a selection rectangle with)
void
DesktopPoseView::MouseDragged(const BMessage* message)
{
	if (fTookPress || fAnimation.Carrying())
		return;
	_inherited::MouseDragged(message);
}


void
DesktopPoseView::MouseLongDown(const BMessage* message)
{
	if (fTookPress || fAnimation.Carrying())
		return;
	_inherited::MouseLongDown(message);
}


void
DesktopPoseView::MouseMoved(BPoint where, uint32 transit, const BMessage* dragMessage)
{
	if (fAnimation.Carrying()) {
		int64 when = 0;
		const BMessage* current = Looper() != NULL ? Looper()->CurrentMessage() : NULL;
		if (current == NULL || current->FindInt64("when", &when) != B_OK)
			when = 0;
		fAnimation.Carry(where, when);
		return;
	}
	_inherited::MouseMoved(where, transit, dragMessage);
}


void
DesktopPoseView::MouseUp(BPoint where)
{
	if (fAnimation.Carrying()) {
		fAnimation.Drop(this, where);
		return;
	}
	_inherited::MouseUp(where);
}


void
DesktopPoseView::Draw(BRect updateRect)
{
	// (what is behind has been cleared to the wallpaper: the moving pieces go on it, and the icons on them)
	fAnimation.Draw(this, updateRect);
	_inherited::Draw(updateRect);
	// (a bird on an icon is over it)
	fAnimation.DrawOver(this, updateRect);
}


// Hides or shows the icons of the Desktop as the "Hide Desktop Icons" setting says (not in a file panel).
void
DesktopPoseView::ApplyHideIcons()
{
	if (IsFilePanel())
		return;

	SetHidePoses(TrackerSettings().HideDesktopIcons());
}


void
DesktopPoseView::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kSnakeAnimationDockIcons:
			fAnimation.SetDockIcons(this, message);
			break;

		case kSnakeAnimationTick:
		{
			if (fAnimation.WantsIcons()) {
				// where the pictures of the icons are, for the birds that rest on them
				BRect icons[64];
				int count = 0;
				if (!HidePoses() && ViewMode() != kListMode) {
					const PoseList* poses = CurrentPoseList();
					const float size = IconSizeInt();
					for (int32 i = 0; i < poses->CountItems() && count < 64; i++) {
						const BRect pose = poses->ItemAt(i)->CalcRect(this);
						const float left = (int)((pose.left + pose.right - size) / 2);
						icons[count++].Set(left, pose.top, left + size - 1, pose.top + size - 1);
					}
				}
				fAnimation.SetIcons(icons, count);
			}
			fAnimation.Tick(this);
			BDeskWindow* desk = dynamic_cast<BDeskWindow*>(Window());
			{
				// (Wallpaper Distort copies a patch of the wallpaper)
				BRect patch;
				if (fAnimation.DistortWantsSnapshot(&patch))
					fAnimation.DistortGive(desk != NULL ? desk->WallpaperPixels(patch) : NULL);
			}
			if (desk != NULL && fAnimation.WantsWallpaper()) {
				// (thin strips tell whether the picture changed; only then is the whole of it looked over)
				BBitmap* strips[3];
				for (int i = 0; i < 3; i++)
					strips[i] = desk->WallpaperPixels(SnakeAnimation::SampleRect(Bounds(), i));
				if (fAnimation.Sampled(strips, 3)) {
					BBitmap* picture = desk->WallpaperPixels(Bounds());
					fAnimation.SetWallpaper(picture);
					delete picture;
				}
				for (int i = 0; i < 3; i++)
					delete strips[i];
			}
			break;
		}

		case 'SnDf':
			// the font of the names changed: measured and drawn anew
			if (!IsFilePanel()) {
				SnakeDeskFont::Reload();
				SetIconPoseHeight();
				UpdateLayoutInfo();
				SavePoseLocations();
				Refresh();
			}
			break;

		case kArrangeDesktopColumns:
		case kArrangeDesktopRows:
		{
			if (IsFilePanel() || HidePoses())
				break;

			// the layout chosen is marked in the menu, and used when the icons are arranged automatically
			TrackerSettings settings;
			settings.SetSnakeDeskArrange(message->what == kArrangeDesktopColumns ? 1 : 2);
			settings.SaveSettings(false);
			ArrangeIcons(message->what == kArrangeDesktopColumns, true);

			// kept at once, so that the arrangement is there after a restart too
			BDeskWindow* window = dynamic_cast<BDeskWindow*>(Window());
			if (window != NULL)
				window->SaveDesktopPoseLocations();
			break;
		}

		case kArrangeDesktopAuto:
		{
			if (IsFilePanel())
				break;

			TrackerSettings settings;
			const bool automatic = !settings.SnakeDeskAutoArrange();
			settings.SetSnakeDeskAutoArrange(automatic);
			if (automatic && settings.SnakeDeskArrange() == 0)
				settings.SetSnakeDeskArrange(1);
			settings.SaveSettings(false);
			if (automatic)
				ScheduleArrange();
			break;
		}

		case kSnakeSettings:
			if (!IsFilePanel())
				SnakeSettingsWindow::Open();
			break;

		case kSnakeHideTrashIcon:
		{
			if (IsFilePanel())
				break;

			TrackerSettings settings;
			settings.SetSnakeHideTrashIcon(!settings.SnakeHideTrashIcon());
			settings.SaveSettings(false);
			ApplyHideTrashIcon();
			ScheduleArrange();
			break;
		}

		case kHideDesktopIcons:
		{
			if (IsFilePanel())
				break;

			TrackerSettings settings;
			settings.SetHideDesktopIcons(!settings.HideDesktopIcons());
			settings.SaveSettings(false);
			ApplyHideIcons();
			break;
		}

		case B_WORKSPACE_ACTIVATED:
		{
			bool active;
			int32 workspace;
			if (message->FindBool("active", &active) != B_OK || !active
				|| message->FindInt32("workspace", &workspace) != B_OK
				|| workspace != current_workspace()) {
				break;
			}

			AdoptSystemColors();
			Invalidate();

			_inherited::MessageReceived(message);
			break;
		}

		case B_RESTORE_BACKGROUND_IMAGE:
		{
			AdoptSystemColors();
			Invalidate();

			// call workspace activated on child replicant views
			BMessage forward(B_WORKSPACE_ACTIVATED);
			forward.AddBool("active", true);
			forward.AddInt32("workspace", current_workspace());
			_inherited::MessageReceived(&forward);
			break;
		}

		default:
			_inherited::MessageReceived(message);
			break;
	}
}


EntryListBase*
DesktopPoseView::InitDesktopDirentIterator(BPoseView* nodeMonitoringTarget,
	const entry_ref* ref)
{
	// the desktop dirent iterator knows how to iterate over all the volumes,
	// integrated onto the desktop

	Model sourceModel(ref, false, true);
	if (sourceModel.InitCheck() != B_OK)
		return NULL;

	CachedEntryIteratorList* result = new CachedEntryIteratorList();

	ASSERT(!sourceModel.IsQuery());
	ASSERT(!sourceModel.IsVirtualDirectory());
	ASSERT(sourceModel.Node() != NULL);

	BDirectory* sourceDirectory = dynamic_cast<BDirectory*>(sourceModel.Node());
	ThrowOnAssert(sourceDirectory != NULL);

	// build an iterator list, start with boot
	EntryListBase* perDesktopIterator
		= new CachedDirectoryEntryList(*sourceDirectory);

	result->AddItem(perDesktopIterator);
	if (nodeMonitoringTarget != NULL) {
		TTracker::WatchNode(sourceModel.NodeRef(), B_WATCH_DIRECTORY | B_WATCH_CHILDREN
				| B_WATCH_NAME | B_WATCH_STAT | B_WATCH_INTERIM_STAT | B_WATCH_ATTR,
			nodeMonitoringTarget);
	}

	if (result->Rewind() != B_OK) {
		delete result;
		if (nodeMonitoringTarget != NULL)
			nodeMonitoringTarget->HideBarberPole();

		return NULL;
	}

	return result;
}


/*!	The window spans every screen; the icons stay on the main one. */
BRect
DesktopPoseView::LayoutBounds() const
{
	BRect bounds = Bounds();
	if (Window() == NULL)
		return bounds;

	BRect main = ConvertFromScreen(BScreen(B_MAIN_SCREEN_ID).Frame());
	return main.IsValid() && main.Intersects(bounds) ? main & bounds : bounds;
}


void
DesktopPoseView::AdoptSystemColors()
{
	BScreen screen(Window());
	rgb_color background = screen.DesktopColor();
	SetLowColor(background);
	SetViewColor(background);

	AdaptToBackgroundColorChange();
}


bool
DesktopPoseView::HasSystemColors() const
{
	return false;
}


EntryListBase*
DesktopPoseView::InitDirentIterator(const entry_ref* ref)
{
	return InitDesktopDirentIterator(this, ref);
}


bool
DesktopPoseView::AddPosesThreadValid(const entry_ref*) const
{
	return true;
}


void
DesktopPoseView::AddPosesCompleted()
{
	_inherited::AddPosesCompleted();

	// Create Trash pose after other poses have been added
	// so that it is positioned in the next available space.
	if (IsFilePanel() || !TrackerSettings().SnakeHideTrashIcon())
		CreateTrashPose();
}


// Takes the Trash's icon off the Desktop, or puts it back, as the "Hide Trash Icon" setting says.
void
DesktopPoseView::ApplyHideTrashIcon()
{
	BPath path;
	BEntry entry;
	node_ref trash;
	if (IsFilePanel() || find_directory(B_TRASH_DIRECTORY, &path) != B_OK || entry.SetTo(path.Path()) != B_OK
		|| entry.GetNodeRef(&trash) != B_OK)
		return;

	int32 index;
	BPose* pose = fPoseList->FindPose(&trash, &index);
	if (TrackerSettings().SnakeHideTrashIcon()) {
		if (pose == NULL)
			return;
		// (its place is kept for when it comes back)
		BDeskWindow* window = dynamic_cast<BDeskWindow*>(Window());
		if (window != NULL)
			window->SaveDesktopPoseLocations();
		DeletePose(&trash, pose, index);
	} else if (pose == NULL)
		CreateTrashPose();
	Invalidate();
}


bool
DesktopPoseView::Represents(const node_ref* ref) const
{
	// When the Tracker is set up to integrate non-boot beos volumes,
	// it represents the home/Desktop folders of all beos volumes

	return _inherited::Represents(ref);
}


bool
DesktopPoseView::Represents(const entry_ref* ref) const
{
	BEntry entry(ref);
	node_ref nref;
	entry.GetNodeRef(&nref);
	return Represents(&nref);
}


void
DesktopPoseView::StartSettingsWatch()
{
	TTracker* tracker = dynamic_cast<TTracker*>(be_app);
	if (tracker != NULL && tracker->LockLooper()) {
		tracker->StartWatching(this, kShowDisksIconChanged);
		tracker->StartWatching(this, kVolumesOnDesktopChanged);
		tracker->StartWatching(this, kDesktopIntegrationChanged);
		tracker->StartWatching(this, kSnapToGridChanged);
		tracker->UnlockLooper();
	}
}


void
DesktopPoseView::StopSettingsWatch()
{
	TTracker* tracker = dynamic_cast<TTracker*>(be_app);
	if (tracker != NULL && tracker->LockLooper()) {
		tracker->StopWatching(this, kShowDisksIconChanged);
		tracker->StopWatching(this, kVolumesOnDesktopChanged);
		tracker->StopWatching(this, kDesktopIntegrationChanged);
		tracker->StopWatching(this, kSnapToGridChanged);
		tracker->UnlockLooper();
	}
}


void
DesktopPoseView::AdaptToVolumeChange(BMessage* message)
{
	if (Window() == NULL)
		return;

	TTracker* tracker = dynamic_cast<TTracker*>(be_app);
	ThrowOnAssert(tracker != NULL);

	bool showDisksIcon = kDefaultShowDisksIcon;
	message->FindBool("ShowDisksIcon", &showDisksIcon);

#ifndef __VOS__
	// On Haiku, "/" is a virtual Disks pseudo-node that needs a synthetic
	// B_ENTRY_CREATED/REMOVED to add/remove the Disks icon pose.
	// On Vitruvian, "/" is the real boot fs and ToggleDisksVolumes handles
	// the pose swap directly — the synthetic message causes a double-add/remove.
	BEntry entry("/");
	Model model(&entry);
	if (model.InitCheck() == B_OK) {
		BMessage entryMessage;
		entryMessage.what = B_NODE_MONITOR;

		if (showDisksIcon)
			entryMessage.AddInt32("opcode", B_ENTRY_CREATED);
		else {
			entryMessage.AddInt32("opcode", B_ENTRY_REMOVED);
			entry_ref ref;
			if (entry.GetRef(&ref) == B_OK) {
				BContainerWindow* disksWindow = tracker->FindContainerWindow(&ref);
				if (disksWindow != NULL) {
					disksWindow->Lock();
					disksWindow->Close();
				}
			}
		}

		entryMessage.AddNodeRef("virtual:node", model.NodeRef());
		entryMessage.AddRef("virtual:directory", model.EntryRef());
		entryMessage.AddString("name", model.EntryRef()->name);

		Window()->PostMessage(&entryMessage, this);
	}
#endif

	ToggleDisksVolumes();
}


void
DesktopPoseView::AdaptToDesktopIntegrationChange(BMessage* message)
{
	ToggleDisksVolumes();
}


rgb_color
DesktopPoseView::LabelColor(BRect area)
{
	bool light = false;
	BDeskWindow* window = dynamic_cast<BDeskWindow*>(Window());
	if (window != NULL && TrackerSettings().SnakeAutoDeskText()
		&& window->WallpaperLightUnder(area, &light)) {
		return light ? kBlack : kWhite;
	}
	// (the one for the Desktop's color)
	return HighColor();
}


void
DesktopPoseView::AdaptToBackgroundColorChange()
{
	// The Desktop text color is chosen independently for the Desktop.
	// The text color is chosen globally for all directories.
	// It's fairly easy to get something unreadable (even with the default
	// settings, it's expected that text will be black on white in Tracker
	// folders, but white on blue on the desktop).

	int32 desktopBrightness = ui_color(B_DESKTOP_COLOR).Brightness();
	SetHighColor(LowColor().Brightness() <= desktopBrightness ? kWhite : kBlack);
}
