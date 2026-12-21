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

Tracker(TM), Be(R), BeOS(R), and BeIA(TM) are trademarks or registered trademarks
of Be Incorporated in the United States and other countries. Other brand product
names are registered trademarks or trademarks of their respective holders.
All rights reserved.
*/


#include "SettingsViews.h"

#include <Alert.h>
#include <Application.h>
#include <Bitmap.h>
#include <Box.h>
#include <IconUtils.h>
#include <Messenger.h>
#include <PopUpMenu.h>
#include <OS.h>
#include <Path.h>
#include <Entry.h>
#include <Roster.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#include <Button.h>
#include <Catalog.h>
#include <CheckBox.h>
#include <ColorControl.h>
#include <ControlLook.h>
#include <GroupLayout.h>
#include <SpaceLayoutItem.h>
#include <LayoutBuilder.h>
#include <MenuBar.h>
#include <math.h>
#include <Locale.h>
#include <MenuField.h>
#include <NodeMonitor.h>
#include <Point.h>
#include <PopUpMenu.h>
#include <RadioButton.h>
#include <StringView.h>
#include <image.h>

#include "Commands.h"
#include "DeskWindow.h"
#include "Model.h"
#include "SnakeIconTheme.h"
#include "Tracker.h"
#include "TrackerDefaults.h"
#include "WidgetAttributeText.h"


static const uint32 kSpaceBarSwitchColor = 'SBsc';


static void
send_bool_notices(uint32 what, const char* name, bool value)
{
	TTracker* tracker = dynamic_cast<TTracker*>(be_app);
	if (tracker == NULL)
		return;

	BMessage message;
	message.AddBool(name, value);
	tracker->SendNotices(what, &message);
}


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "SettingsView"


//	#pragma mark - SettingsView


SettingsView::SettingsView(const char* name)
	:
	BGroupView(name)
{
}


SettingsView::~SettingsView()
{
}


/*!
	The inherited functions should set the default values
	and update the UI gadgets. The latter can by done by
	calling ShowCurrentSettings().
*/
void
SettingsView::SetDefaults()
{
}


/*!
	This function is used by the window to tell whether
	it can ghost the defaults button or not. It doesn't
	shows the default settings, this function should
	return true.
*/
bool
SettingsView::IsDefaultable() const
{
	return true;
}


/*!
	The inherited functions should set the values that was
	active when the settings window opened. It should also
	update the UI widgets accordingly, preferrable by calling
	ShowCurrentSettings().
*/
void
SettingsView::Revert()
{
}


/*!
	This function is called when the window is shown to let
	the settings views record the state to revert to.
*/
void
SettingsView::RecordRevertSettings()
{
}


/*!
	This function is used by the window to tell the view
	to display the current settings in the tracker.
*/
void
SettingsView::ShowCurrentSettings()
{
}


/*!
	This function is used by the window to tell whether
	it can ghost the revert button or not. It it shows the
	reverted settings, this function should return true.
*/
bool
SettingsView::IsRevertable() const
{
	return true;
}


// #pragma mark - DesktopSettingsView


DesktopSettingsView::DesktopSettingsView()
	:
	SettingsView("DesktopSettingsView"),
	fShowDisksIconRadioButton(NULL),
	fMountVolumesOntoDesktopRadioButton(NULL),
	fMountSharedVolumesOntoDesktopCheckBox(NULL),
	fSnapToGridCheckBox(NULL),
	fShowDisksIcon(kDefaultShowDisksIcon),
	fMountVolumesOntoDesktop(kDefaultMountVolumesOntoDesktop),
	fMountSharedVolumesOntoDesktop(kDefaultMountSharedVolumesOntoDesktop),
	fSnapToGrid(kDefaultSnapToGrid),
	fIntegrateNonBootBeOSDesktops(false),
	fEjectWhenUnmounting(kDefaultEjectWhenUnmounting)
{
	fShowDisksIconRadioButton = new BRadioButton("",
		B_TRANSLATE("Show Disks icon"),
		new BMessage(kShowDisksIconChanged));

	fMountVolumesOntoDesktopRadioButton = new BRadioButton("",
		B_TRANSLATE("Show volumes on Desktop"),
		new BMessage(kVolumesOnDesktopChanged));

	fMountSharedVolumesOntoDesktopCheckBox = new BCheckBox("",
		B_TRANSLATE("Show shared volumes on Desktop"),
		new BMessage(kVolumesOnDesktopChanged));

	fSnapToGridCheckBox = new BCheckBox("",
		B_TRANSLATE("Snap icons to grid"),
		new BMessage(kSnapToGridChanged));

	const float spacing = be_control_look->DefaultItemSpacing();

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(fShowDisksIconRadioButton)
		.Add(fMountVolumesOntoDesktopRadioButton)
		.AddGroup(B_VERTICAL, 0)
			.Add(fMountSharedVolumesOntoDesktopCheckBox)
			.SetInsets(spacing * 2, 0, 0, 0)
			.End()
		.Add(fSnapToGridCheckBox)
		.AddGlue()
		.SetInsets(spacing);
}


void
DesktopSettingsView::AttachedToWindow()
{
	fShowDisksIconRadioButton->SetTarget(this);
	fMountVolumesOntoDesktopRadioButton->SetTarget(this);
	fMountSharedVolumesOntoDesktopCheckBox->SetTarget(this);
	fSnapToGridCheckBox->SetTarget(this);
}


void
DesktopSettingsView::MessageReceived(BMessage* message)
{
	TTracker* tracker = dynamic_cast<TTracker*>(be_app);
	if (tracker == NULL)
		return;

	TrackerSettings settings;

	switch (message->what) {
		case kShowDisksIconChanged:
		{
			// Turn on and off related settings:
			fMountVolumesOntoDesktopRadioButton->SetValue(
				!(fShowDisksIconRadioButton->Value() == 1));
			fMountSharedVolumesOntoDesktopCheckBox->SetEnabled(
				fMountVolumesOntoDesktopRadioButton->Value() == 1);

			// Set the new settings in the tracker:
			settings.SetShowDisksIcon(fShowDisksIconRadioButton->Value() == 1);
			settings.SetMountVolumesOntoDesktop(
				fMountVolumesOntoDesktopRadioButton->Value() == 1);
			settings.SetMountSharedVolumesOntoDesktop(
				fMountSharedVolumesOntoDesktopCheckBox->Value() == 1);

			// Construct the notification message:
			BMessage notificationMessage;
			notificationMessage.AddBool("ShowDisksIcon",
				fShowDisksIconRadioButton->Value() == 1);
			notificationMessage.AddBool("MountVolumesOntoDesktop",
				fMountVolumesOntoDesktopRadioButton->Value() == 1);
			notificationMessage.AddBool("MountSharedVolumesOntoDesktop",
				fMountSharedVolumesOntoDesktopCheckBox->Value() == 1);

			// Send the notification message:
			tracker->SendNotices(kVolumesOnDesktopChanged,
				&notificationMessage);

			// Tell the settings window the contents have changed:
			Window()->PostMessage(kSettingsContentsModified);
			break;
		}

		case kVolumesOnDesktopChanged:
		{
			// Turn on and off related settings:
			fShowDisksIconRadioButton->SetValue(
				!(fMountVolumesOntoDesktopRadioButton->Value() == 1));
			fMountSharedVolumesOntoDesktopCheckBox->SetEnabled(
				fMountVolumesOntoDesktopRadioButton->Value() == 1);

			// Set the new settings in the tracker:
			settings.SetShowDisksIcon(fShowDisksIconRadioButton->Value() == 1);
			settings.SetMountVolumesOntoDesktop(
				fMountVolumesOntoDesktopRadioButton->Value() == 1);
			settings.SetMountSharedVolumesOntoDesktop(
				fMountSharedVolumesOntoDesktopCheckBox->Value() == 1);

			// Construct the notification message:
			BMessage notificationMessage;
			notificationMessage.AddBool("ShowDisksIcon",
				fShowDisksIconRadioButton->Value() == 1);
			notificationMessage.AddBool("MountVolumesOntoDesktop",
				fMountVolumesOntoDesktopRadioButton->Value() == 1);
			notificationMessage.AddBool("MountSharedVolumesOntoDesktop",
				fMountSharedVolumesOntoDesktopCheckBox->Value() == 1);

			// Send the notification message:
			tracker->SendNotices(kVolumesOnDesktopChanged, &notificationMessage);

			// Tell the settings window the contents have changed:
			Window()->PostMessage(kSettingsContentsModified);
			break;
		}

		case kSnapToGridChanged:
		{
			// Set the new setting in the tracker:
			settings.SetSnapToGrid(fSnapToGridCheckBox->Value() == 1);

			// Construct the notification message:
			BMessage notificationMessage;
			notificationMessage.AddBool("SnapToGrid",
				fSnapToGridCheckBox->Value() == 1);

			// Send the notification message:
			tracker->SendNotices(kSnapToGridChanged, &notificationMessage);

			// Tell the settings window the contents have changed:
			Window()->PostMessage(kSettingsContentsModified);
			break;
		}

		default:
			_inherited::MessageReceived(message);
			break;
	}
}


void
DesktopSettingsView::SetDefaults()
{
	// ToDo: Avoid the duplication of the default values.
	TrackerSettings settings;

	settings.SetShowDisksIcon(kDefaultShowDisksIcon);
	settings.SetMountVolumesOntoDesktop(kDefaultMountVolumesOntoDesktop);
	settings.SetMountSharedVolumesOntoDesktop(kDefaultMountSharedVolumesOntoDesktop);
	settings.SetSnapToGrid(kDefaultSnapToGrid);
	settings.SetEjectWhenUnmounting(kDefaultEjectWhenUnmounting);

	ShowCurrentSettings();
	_SendNotices();
}


bool
DesktopSettingsView::IsDefaultable() const
{
	TrackerSettings settings;

	return settings.ShowDisksIcon() != kDefaultShowDisksIcon
		|| settings.MountVolumesOntoDesktop() != kDefaultMountVolumesOntoDesktop
		|| settings.MountSharedVolumesOntoDesktop() != kDefaultMountSharedVolumesOntoDesktop
		|| settings.SnapToGrid() != kDefaultSnapToGrid
		|| settings.EjectWhenUnmounting() != kDefaultEjectWhenUnmounting;
}


void
DesktopSettingsView::Revert()
{
	TrackerSettings settings;

	settings.SetShowDisksIcon(fShowDisksIcon);
	settings.SetMountVolumesOntoDesktop(fMountVolumesOntoDesktop);
	settings.SetMountSharedVolumesOntoDesktop(fMountSharedVolumesOntoDesktop);
	settings.SetSnapToGrid(fSnapToGrid);
	settings.SetEjectWhenUnmounting(fEjectWhenUnmounting);

	ShowCurrentSettings();
	_SendNotices();
}


void
DesktopSettingsView::_SendNotices()
{
	TTracker* tracker = dynamic_cast<TTracker*>(be_app);
	if (tracker == NULL)
		return;

	// Construct the notification message:
	BMessage notificationMessage;
	notificationMessage.AddBool("ShowDisksIcon",
		fShowDisksIconRadioButton->Value() == 1);
	notificationMessage.AddBool("MountVolumesOntoDesktop",
		fMountVolumesOntoDesktopRadioButton->Value() == 1);
	notificationMessage.AddBool("MountSharedVolumesOntoDesktop",
		fMountSharedVolumesOntoDesktopCheckBox->Value() == 1);
	notificationMessage.AddBool("SnapToGrid",
		fSnapToGridCheckBox->Value() == 1);

	// Send notices to the tracker about the change:
	tracker->SendNotices(kVolumesOnDesktopChanged, &notificationMessage);
	tracker->SendNotices(kSnapToGridChanged, &notificationMessage);
	tracker->SendNotices(kDesktopIntegrationChanged, &notificationMessage);
}


void
DesktopSettingsView::ShowCurrentSettings()
{
	TrackerSettings settings;

	fShowDisksIconRadioButton->SetValue(settings.ShowDisksIcon());
	fMountVolumesOntoDesktopRadioButton->SetValue(
		settings.MountVolumesOntoDesktop());

	fMountSharedVolumesOntoDesktopCheckBox->SetValue(
		settings.MountSharedVolumesOntoDesktop());
	fMountSharedVolumesOntoDesktopCheckBox->SetEnabled(
		settings.MountVolumesOntoDesktop());

	fSnapToGridCheckBox->SetValue(settings.SnapToGrid());
}


void
DesktopSettingsView::RecordRevertSettings()
{
	TrackerSettings settings;

	fShowDisksIcon = settings.ShowDisksIcon();
	fMountVolumesOntoDesktop = settings.MountVolumesOntoDesktop();
	fMountSharedVolumesOntoDesktop = settings.MountSharedVolumesOntoDesktop();
	fSnapToGrid = settings.SnapToGrid();
	fEjectWhenUnmounting = settings.EjectWhenUnmounting();
}


bool
DesktopSettingsView::IsRevertable() const
{
	return fShowDisksIcon != (fShowDisksIconRadioButton->Value() > 0)
		|| fMountVolumesOntoDesktop !=
			(fMountVolumesOntoDesktopRadioButton->Value() > 0)
		|| fMountSharedVolumesOntoDesktop !=
			(fMountSharedVolumesOntoDesktopCheckBox->Value() > 0)
		|| fSnapToGrid != (fSnapToGridCheckBox->Value() > 0);
}


// #pragma mark - WindowsSettingsView


static uint32
_ColorValue(rgb_color color)
{
	return (color.red << 16) | (color.green << 8) | color.blue;
}


//	#pragma mark - SnakeColorSwatch


SnakeColorSwatch::SnakeColorSwatch(const char* name)
	:
	BView(name, B_WILL_DRAW),
	fColor(kDefaultSnakeAccent)
{
	SetViewColor(B_TRANSPARENT_COLOR);
	const float size = ceilf(be_plain_font->Size() * 2.4f);
	SetExplicitMinSize(BSize(size, size));
	SetExplicitMaxSize(BSize(size, size));
	SetExplicitPreferredSize(BSize(size, size));
}


void
SnakeColorSwatch::SetColor(rgb_color color)
{
	fColor = color;
	Invalidate();
}


void
SnakeColorSwatch::Draw(BRect)
{
	BRect bounds(Bounds());
	rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	SetHighColor(panel);
	FillRect(bounds);
	// a thin frame in a darker tone of the panel, and the colour inside it
	SetHighColor(tint_color(panel, B_DARKEN_3_TINT));
	StrokeRect(bounds);
	SetHighColor(fColor);
	FillRect(bounds.InsetByCopy(1, 1));
}


WindowsSettingsView::WindowsSettingsView()
	:
	SettingsView("WindowsSettingsView"),
	fShowFullPathInTitleBarCheckBox(NULL),
	fSingleWindowBrowseCheckBox(NULL),
	fShowNavigatorCheckBox(NULL),
	fOutlineSelectionCheckBox(NULL),
	fSortFolderNamesFirstCheckBox(NULL),
	fHideDotFilesCheckBox(NULL),
	fTypeAheadFilteringCheckBox(NULL),
	fGenerateImageThumbnailsCheckBox(NULL),
	fShowFullPathInTitleBar(kDefaultShowFullPathInTitleBar),
	fSingleWindowBrowse(kDefaultSingleWindowBrowse),
	fShowNavigator(kDefaultShowNavigator),
	fTransparentSelection(kDefaultTransparentSelection),
	fSortFolderNamesFirst(kDefaultSortFolderNamesFirst),
	fHideDotFiles(kDefaultHideDotFiles),
	fTypeAheadFiltering(kDefaultTypeAheadFiltering),
	fGenerateImageThumbnails(kDefaultGenerateImageThumbnails)
{
	fShowFullPathInTitleBarCheckBox = new BCheckBox("",
		B_TRANSLATE("Show folder location in title tab"),
		new BMessage(kWindowsShowFullPathChanged));

	fSingleWindowBrowseCheckBox = new BCheckBox("",
		B_TRANSLATE("Single window navigation"),
		new BMessage(kSingleWindowBrowseChanged));

	fShowNavigatorCheckBox = new BCheckBox("",
		B_TRANSLATE("Show navigator"),
		new BMessage(kShowNavigatorChanged));

	fOutlineSelectionCheckBox = new BCheckBox("",
		B_TRANSLATE("Outline selection rectangle only"),
		new BMessage(kTransparentSelectionChanged));

	fSortFolderNamesFirstCheckBox = new BCheckBox("",
		B_TRANSLATE("List folders first"),
		new BMessage(kSortFolderNamesFirstChanged));

	fHideDotFilesCheckBox = new BCheckBox("",
		B_TRANSLATE("Hide dotfiles"),
		new BMessage(kHideDotFilesChanged));

	fTypeAheadFilteringCheckBox = new BCheckBox("",
		B_TRANSLATE("Enable type-ahead filtering"),
		new BMessage(kTypeAheadFilteringChanged));

	fGenerateImageThumbnailsCheckBox = new BCheckBox("",
		B_TRANSLATE("Generate image thumbnails"),
		new BMessage(kGenerateImageThumbnailsChanged));

	const float spacing = be_control_look->DefaultItemSpacing();

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.AddGroup(B_VERTICAL, 0)
			.Add(fShowFullPathInTitleBarCheckBox)
			.Add(fSingleWindowBrowseCheckBox)
			.End()
		.AddGroup(B_VERTICAL)
			.Add(fShowNavigatorCheckBox)
			.SetInsets(spacing * 2, 0, 0, 0)
			.End()
		.AddGroup(B_VERTICAL, 0)
			.Add(fOutlineSelectionCheckBox)
			.Add(fSortFolderNamesFirstCheckBox)
			.Add(fHideDotFilesCheckBox)
			.Add(fTypeAheadFilteringCheckBox)
			.Add(fGenerateImageThumbnailsCheckBox)
			.End()
		.AddGlue()
		.SetInsets(spacing);
}


void
WindowsSettingsView::AttachedToWindow()
{
	fSingleWindowBrowseCheckBox->SetTarget(this);
	fShowNavigatorCheckBox->SetTarget(this);
	fShowFullPathInTitleBarCheckBox->SetTarget(this);
	fOutlineSelectionCheckBox->SetTarget(this);
	fSortFolderNamesFirstCheckBox->SetTarget(this);
	fHideDotFilesCheckBox->SetTarget(this);
	fTypeAheadFilteringCheckBox->SetTarget(this);
	fGenerateImageThumbnailsCheckBox->SetTarget(this);
}


void
WindowsSettingsView::MessageReceived(BMessage* message)
{
	TTracker* tracker = dynamic_cast<TTracker*>(be_app);
	if (tracker == NULL)
		return;

	TrackerSettings settings;

	switch (message->what) {
		case kWindowsShowFullPathChanged:
			settings.SetShowFullPathInTitleBar(
				fShowFullPathInTitleBarCheckBox->Value() == 1);
			tracker->SendNotices(kWindowsShowFullPathChanged);
			Window()->PostMessage(kSettingsContentsModified);
			break;

		case kSingleWindowBrowseChanged:
			settings.SetSingleWindowBrowse(
				fSingleWindowBrowseCheckBox->Value() == 1);
			if (fSingleWindowBrowseCheckBox->Value() == 0) {
				fShowNavigatorCheckBox->SetEnabled(false);
				settings.SetShowNavigator(0);
			} else {
				fShowNavigatorCheckBox->SetEnabled(true);
				settings.SetShowNavigator(
					fShowNavigatorCheckBox->Value() != 0);
			}
			tracker->SendNotices(kShowNavigatorChanged);
			tracker->SendNotices(kSingleWindowBrowseChanged);
			Window()->PostMessage(kSettingsContentsModified);
			break;

		case kShowNavigatorChanged:
			settings.SetShowNavigator(fShowNavigatorCheckBox->Value() == 1);
			tracker->SendNotices(kShowNavigatorChanged);
			Window()->PostMessage(kSettingsContentsModified);
			break;

		case kTransparentSelectionChanged:
		{
			settings.SetTransparentSelection(
				fOutlineSelectionCheckBox->Value() == B_CONTROL_OFF);

			// Make the notification message and send it to the tracker:
			send_bool_notices(kTransparentSelectionChanged,
				"TransparentSelection", settings.TransparentSelection());

			Window()->PostMessage(kSettingsContentsModified);
			break;
		}

		case kSortFolderNamesFirstChanged:
		{
			settings.SetSortFolderNamesFirst(
				fSortFolderNamesFirstCheckBox->Value() == 1);

			// Make the notification message and send it to the tracker:
			send_bool_notices(kSortFolderNamesFirstChanged,
				"SortFolderNamesFirst",
				fSortFolderNamesFirstCheckBox->Value() == 1);

			Window()->PostMessage(kSettingsContentsModified);
			break;
		}

		case kHideDotFilesChanged:
		{
			settings.SetHideDotFiles(
				fHideDotFilesCheckBox->Value() == 1);
			send_bool_notices(kHideDotFilesChanged,
				"HideDotFiles",
				fHideDotFilesCheckBox->Value() == 1);
			Window()->PostMessage(kSettingsContentsModified);
			break;
		}

		case kTypeAheadFilteringChanged:
		{
			settings.SetTypeAheadFiltering(
				fTypeAheadFilteringCheckBox->Value() == 1);
			send_bool_notices(kTypeAheadFilteringChanged,
				"TypeAheadFiltering",
				fTypeAheadFilteringCheckBox->Value() == 1);
			Window()->PostMessage(kSettingsContentsModified);
			break;
		}

		case kGenerateImageThumbnailsChanged:
		{
			settings.SetGenerateImageThumbnails(
				fGenerateImageThumbnailsCheckBox->Value() == 1);
			send_bool_notices(kGenerateImageThumbnailsChanged,
				"GenerateImageThumbnails",
				fGenerateImageThumbnailsCheckBox->Value() == 1);
			Window()->PostMessage(kSettingsContentsModified);
			break;
		}

		default:
			_inherited::MessageReceived(message);
			break;
	}
}


void
WindowsSettingsView::SetDefaults()
{
	TTracker* tracker = dynamic_cast<TTracker*>(be_app);
	if (tracker == NULL)
		return;

	TrackerSettings settings;

	if (settings.ShowFullPathInTitleBar() != kDefaultShowFullPathInTitleBar) {
		settings.SetShowFullPathInTitleBar(kDefaultShowFullPathInTitleBar);
		tracker->SendNotices(kWindowsShowFullPathChanged);
	}

	if (settings.SingleWindowBrowse() != kDefaultSingleWindowBrowse) {
		settings.SetSingleWindowBrowse(kDefaultSingleWindowBrowse);
		tracker->SendNotices(kSingleWindowBrowseChanged);
	}

	if (settings.ShowNavigator() != kDefaultShowNavigator) {
		settings.SetShowNavigator(kDefaultShowNavigator);
		tracker->SendNotices(kShowNavigatorChanged);
	}

	if (settings.TransparentSelection() != kDefaultTransparentSelection) {
		settings.SetTransparentSelection(kDefaultTransparentSelection);
		send_bool_notices(kTransparentSelectionChanged,
			"TransparentSelection", kDefaultTransparentSelection);
	}

	if (settings.SortFolderNamesFirst() != kDefaultSortFolderNamesFirst) {
		settings.SetSortFolderNamesFirst(kDefaultSortFolderNamesFirst);
		send_bool_notices(kSortFolderNamesFirstChanged,
			"SortFolderNamesFirst", kDefaultSortFolderNamesFirst);
	}

	if (settings.HideDotFiles() != kDefaultHideDotFiles) {
		settings.SetHideDotFiles(kDefaultHideDotFiles);
		send_bool_notices(kHideDotFilesChanged,
			"HideDotFiles", kDefaultHideDotFiles);
	}

	if (settings.TypeAheadFiltering() != kDefaultTypeAheadFiltering) {
		settings.SetTypeAheadFiltering(kDefaultTypeAheadFiltering);
		send_bool_notices(kTypeAheadFilteringChanged,
			"TypeAheadFiltering", kDefaultTypeAheadFiltering);
	}

	if (settings.GenerateImageThumbnails() != kDefaultGenerateImageThumbnails) {
		settings.SetGenerateImageThumbnails(kDefaultGenerateImageThumbnails);
		send_bool_notices(kGenerateImageThumbnailsChanged,
			"GenerateImageThumbnails", kDefaultGenerateImageThumbnails);
	}


	ShowCurrentSettings();
}


bool
WindowsSettingsView::IsDefaultable() const
{
	TrackerSettings settings;

	return settings.ShowFullPathInTitleBar() != kDefaultShowFullPathInTitleBar
		|| settings.SingleWindowBrowse() != kDefaultSingleWindowBrowse
		|| settings.ShowNavigator() != kDefaultShowNavigator
		|| settings.TransparentSelection() != kDefaultTransparentSelection
		|| settings.SortFolderNamesFirst() != kDefaultSortFolderNamesFirst
		|| settings.HideDotFiles() != kDefaultHideDotFiles
		|| settings.TypeAheadFiltering() != kDefaultTypeAheadFiltering
		|| settings.GenerateImageThumbnails() != kDefaultGenerateImageThumbnails;
}


void
WindowsSettingsView::Revert()
{
	TTracker* tracker = dynamic_cast<TTracker*>(be_app);
	if (tracker == NULL)
		return;

	TrackerSettings settings;

	if (settings.ShowFullPathInTitleBar() != fShowFullPathInTitleBar) {
		settings.SetShowFullPathInTitleBar(fShowFullPathInTitleBar);
		tracker->SendNotices(kWindowsShowFullPathChanged);
	}

	if (settings.SingleWindowBrowse() != fSingleWindowBrowse) {
		settings.SetSingleWindowBrowse(fSingleWindowBrowse);
		tracker->SendNotices(kSingleWindowBrowseChanged);
	}

	if (settings.ShowNavigator() != fShowNavigator) {
		settings.SetShowNavigator(fShowNavigator);
		tracker->SendNotices(kShowNavigatorChanged);
	}

	if (settings.TransparentSelection() != fTransparentSelection) {
		settings.SetTransparentSelection(fTransparentSelection);
		send_bool_notices(kTransparentSelectionChanged,
			"TransparentSelection", fTransparentSelection);
	}

	if (settings.SortFolderNamesFirst() != fSortFolderNamesFirst) {
		settings.SetSortFolderNamesFirst(fSortFolderNamesFirst);
		send_bool_notices(kSortFolderNamesFirstChanged,
			"SortFolderNamesFirst", fSortFolderNamesFirst);
	}

	if (settings.HideDotFiles() != fHideDotFiles) {
		settings.SetSortFolderNamesFirst(fHideDotFiles);
		send_bool_notices(kHideDotFilesChanged,
			"HideDotFiles", fHideDotFiles);
	}

	if (settings.TypeAheadFiltering() != fTypeAheadFiltering) {
		settings.SetTypeAheadFiltering(fTypeAheadFiltering);
		send_bool_notices(kTypeAheadFilteringChanged,
			"TypeAheadFiltering", fTypeAheadFiltering);
	}

	if (settings.GenerateImageThumbnails() != fGenerateImageThumbnails) {
		settings.SetGenerateImageThumbnails(fGenerateImageThumbnails);
		send_bool_notices(kGenerateImageThumbnailsChanged,
			"GenerateImageThumbnails", fGenerateImageThumbnails);
	}


	ShowCurrentSettings();
}


void
WindowsSettingsView::ShowCurrentSettings()
{
	TrackerSettings settings;

	fShowFullPathInTitleBarCheckBox->SetValue(
		settings.ShowFullPathInTitleBar());
	fSingleWindowBrowseCheckBox->SetValue(settings.SingleWindowBrowse());
	fShowNavigatorCheckBox->SetEnabled(settings.SingleWindowBrowse());
	fShowNavigatorCheckBox->SetValue(settings.ShowNavigator());
	fOutlineSelectionCheckBox->SetValue(settings.TransparentSelection()
		? B_CONTROL_OFF : B_CONTROL_ON);
	fSortFolderNamesFirstCheckBox->SetValue(settings.SortFolderNamesFirst());
	fHideDotFilesCheckBox->SetValue(settings.HideDotFiles());
	fTypeAheadFilteringCheckBox->SetValue(settings.TypeAheadFiltering());
	fGenerateImageThumbnailsCheckBox->SetValue(
		settings.GenerateImageThumbnails());
}


void
WindowsSettingsView::RecordRevertSettings()
{
	TrackerSettings settings;

	fShowFullPathInTitleBar = settings.ShowFullPathInTitleBar();
	fSingleWindowBrowse = settings.SingleWindowBrowse();
	fShowNavigator = settings.ShowNavigator();
	fTransparentSelection = settings.TransparentSelection();
	fSortFolderNamesFirst = settings.SortFolderNamesFirst();
	fHideDotFiles = settings.HideDotFiles();
	fTypeAheadFiltering = settings.TypeAheadFiltering();
	fGenerateImageThumbnails = settings.GenerateImageThumbnails();
}


bool
WindowsSettingsView::IsRevertable() const
{
	TrackerSettings settings;

	return fShowFullPathInTitleBar != settings.ShowFullPathInTitleBar()
		|| fSingleWindowBrowse != settings.SingleWindowBrowse()
		|| fShowNavigator != settings.ShowNavigator()
		|| fTransparentSelection != settings.TransparentSelection()
		|| fSortFolderNamesFirst != settings.SortFolderNamesFirst()
		|| fHideDotFiles != settings.HideDotFiles()
		|| fTypeAheadFiltering != settings.TypeAheadFiltering()
		|| fGenerateImageThumbnails != settings.GenerateImageThumbnails();
}


// #pragma mark - SnakeSettingsView


// A "[?]" that says what an option does when the pointer rests on it.
static BStringView*
HelpMark(const char* text)
{
	BStringView* mark = new BStringView("", "[?]");
	mark->SetToolTip(text);
	return mark;
}


// The picture of Haiku's Appearance preferences (an HVIF icon), shown beside "Icon theme:".
static const uint8 kAppearanceIcon[] = {
	0x6e, 0x63, 0x69, 0x66, 0x05, 0x05, 0x00, 0x02, 0x01, 0x06, 0x02, 0x3a, 0xb0, 0x9c, 0x38, 0x72,
	0x75, 0xba, 0x11, 0xfb, 0x3c, 0x46, 0x90, 0x48, 0x52, 0x30, 0x4a, 0x0d, 0xe3, 0x00, 0xff, 0xe7,
	0xdc, 0xff, 0xe2, 0x9c, 0x7a, 0x02, 0x00, 0x02, 0x04, 0x3c, 0x23, 0x3c, 0x3a, 0xf0, 0x73, 0xbe,
	0x44, 0x20, 0x3f, 0x4b, 0xd1, 0x4a, 0x79, 0xeb, 0x41, 0x7f, 0xf5, 0x0d, 0xf1, 0xf6, 0xff, 0xcb,
	0x7b, 0x82, 0x88, 0xac, 0x67, 0xd4, 0xf2, 0xf7, 0xf9, 0xb1, 0xff, 0xb4, 0xbd, 0xd7, 0x97, 0x04,
	0x01, 0x6b, 0x05, 0xff, 0x0c, 0x06, 0x09, 0xbf, 0x2e, 0x03, 0x4c, 0x52, 0x4c, 0x52, 0x50, 0x52,
	0x58, 0x50, 0xc8, 0x6d, 0xc7, 0x73, 0x5c, 0x4a, 0x60, 0x40, 0x60, 0x44, 0x60, 0x3c, 0x5e, 0x3a,
	0x5c, 0x3c, 0xcb, 0x50, 0xbf, 0xba, 0x5e, 0x3e, 0xca, 0x9e, 0xc1, 0x1f, 0x58, 0x4a, 0x50, 0x54,
	0x4e, 0xc8, 0x19, 0xc4, 0x90, 0xc7, 0x4d, 0xc6, 0x28, 0x06, 0x06, 0x2f, 0x0f, 0x32, 0x3a, 0x3a,
	0x3c, 0x3c, 0x3a, 0x40, 0x34, 0xbf, 0x59, 0x35, 0x42, 0x32, 0x42, 0x30, 0x44, 0x42, 0x36, 0x44,
	0x32, 0xc0, 0x40, 0xbc, 0x5a, 0x38, 0x3e, 0x3e, 0x3e, 0x38, 0x3e, 0x06, 0x07, 0xa2, 0x2b, 0x30,
	0x58, 0x36, 0x3a, 0x5c, 0x40, 0x5a, 0x44, 0x5a, 0x44, 0x5a, 0x48, 0x5a, 0x46, 0x50, 0x3a, 0x48,
	0x02, 0x04, 0xb4, 0x4b, 0x2f, 0xb5, 0x17, 0x2d, 0xb3, 0x7f, 0x31, 0xb3, 0xe5, 0x3a, 0xb3, 0xe5,
	0x38, 0xb3, 0xe5, 0x3c, 0xb9, 0x93, 0x42, 0xb8, 0xc7, 0x44, 0xba, 0x5f, 0x40, 0xb9, 0x93, 0x35,
	0xba, 0x5f, 0x37, 0xb8, 0xc7, 0x33, 0x02, 0x04, 0xbe, 0xa7, 0x3c, 0xbf, 0x73, 0x3a, 0xbd, 0xdb,
	0x3e, 0xbe, 0xa7, 0x48, 0xbe, 0x26, 0xc1, 0xed, 0xbf, 0x73, 0x4c, 0xc4, 0xd4, 0x50, 0xc4, 0x08,
	0x52, 0xc5, 0x64, 0xc5, 0x8f, 0xc4, 0xd4, 0x42, 0xc5, 0xa0, 0x44, 0xc4, 0x08, 0x40, 0x02, 0x04,
	0x36, 0x3e, 0xbd, 0x35, 0x3e, 0x32, 0x3e, 0x2c, 0x4c, 0x28, 0x48, 0x30, 0x50, 0xbd, 0xdb, 0xc4,
	0x3b, 0xbd, 0x0f, 0xc5, 0x07, 0xbe, 0x2c, 0xc3, 0xea, 0xbd, 0x60, 0xc2, 0x0f, 0xbd, 0x47, 0xc3,
	0x05, 0xbd, 0x86, 0xc0, 0x96, 0x06, 0x0b, 0xee, 0xec, 0x2e, 0x30, 0x46, 0x26, 0x4a, 0x26, 0x46,
	0x26, 0x4c, 0x28, 0x4e, 0x26, 0x52, 0x24, 0x50, 0x28, 0x54, 0x2c, 0x2c, 0x58, 0x28, 0x56, 0x30,
	0x5a, 0x34, 0x56, 0x38, 0x5c, 0x34, 0x5c, 0x3c, 0x5c, 0x3c, 0x58, 0x44, 0x5a, 0xc0, 0x37, 0xcb,
	0x3c, 0x48, 0x56, 0x3c, 0x4a, 0x04, 0x03, 0x2e, 0x24, 0xb8, 0x7a, 0x3e, 0xb5, 0xbd, 0x3a, 0xb4,
	0x25, 0x42, 0xb7, 0x55, 0x42, 0x2e, 0x04, 0x03, 0x2e, 0x4e, 0x42, 0x5a, 0x32, 0x56, 0x34, 0x5e,
	0x30, 0x5e, 0x3a, 0x02, 0x02, 0x26, 0x30, 0x28, 0x30, 0x22, 0x30, 0x26, 0x36, 0x24, 0x36, 0x2a,
	0x36, 0x02, 0x02, 0x41, 0x3e, 0x43, 0x3e, 0x3d, 0x3e, 0x40, 0x46, 0x3e, 0x46, 0x44, 0x46, 0x02,
	0x02, 0x4b, 0x49, 0x4c, 0x4c, 0x4b, 0x4b, 0x48, 0x4e, 0x4b, 0x4e, 0x4c, 0x4f, 0x07, 0x0a, 0x03,
	0x03, 0x00, 0x01, 0x02, 0x00, 0x0a, 0x00, 0x04, 0x03, 0x04, 0x07, 0x08, 0x10, 0x01, 0x17, 0x84,
	0x20, 0x04, 0x0a, 0x02, 0x02, 0x03, 0x04, 0x00, 0x0a, 0x00, 0x01, 0x06, 0x00, 0x0a, 0x00, 0x01,
	0x05, 0x10, 0x01, 0x17, 0x84, 0x00, 0x04, 0x0a, 0x01, 0x01, 0x05, 0x00, 0x0a, 0x04, 0x03, 0x09,
	0x0a, 0x0b, 0x00,
};


class AppearancePicture : public BView {
public:
	AppearancePicture()
		:
		BView("appearance picture", B_WILL_DRAW),
		fBitmap(new BBitmap(BRect(0, 0, 31, 31), B_RGBA32))
	{
		if (fBitmap->InitCheck() != B_OK
			|| BIconUtils::GetVectorIcon(kAppearanceIcon, sizeof(kAppearanceIcon), fBitmap) != B_OK) {
			delete fBitmap;
			fBitmap = NULL;
		}
		SetExplicitMinSize(BSize(31, 31));
		SetExplicitMaxSize(BSize(31, 31));
	}

	virtual ~AppearancePicture()
	{
		delete fBitmap;
	}

	virtual void AttachedToWindow()
	{
		AdoptParentColors();
	}

	virtual void Draw(BRect)
	{
		if (fBitmap == NULL)
			return;
		SetDrawingMode(B_OP_ALPHA);
		SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		DrawBitmap(fBitmap, B_ORIGIN);
	}

private:
	BBitmap* fBitmap;
};


static const uint32 kSnakeIconTheme = 'ssIt';
static const uint32 kSnakeIconThemeDone = 'ssId';
static const uint32 kSnakeGetThemes = 'ssGt';


// "Get themes": the program that also brings updates (beside Tracker's own file) fetches the icon theme package.
static bool
StartThemeDownload()
{
#ifdef __VOS__
	// (Tracker's own folder there is the system's: the package keeps its files here)
	BPath tracker("/usr/lib/snaketracker/SnakeTrackerUpdateHelper");
	if (!BEntry(tracker.Path()).Exists())
		return false;
#else
	app_info info;
	BPath tracker;
	if (be_app == NULL || be_app->GetAppInfo(&info) != B_OK || tracker.SetTo(&info.ref) != B_OK
		|| tracker.GetParent(&tracker) != B_OK || tracker.Append("SnakeTrackerUpdateHelper") != B_OK
		|| !BEntry(tracker.Path()).Exists())
		return false;
#endif
	const char* arguments[] = { tracker.Path(), "--themes", NULL };
	const thread_id thread = load_image(2, arguments, const_cast<const char**>(environ));
	return thread >= 0 && resume_thread(thread) == B_OK;
}


// An icon theme is applied by a thread of its own: it writes many icons, and Tracker is told when they are there.
struct IconThemeJob {
	BString		name;
	BMessenger	view;
};


static int32
ApplyIconTheme(void* data)
{
	IconThemeJob* job = (IconThemeJob*)data;
	int failed = 0;
	const status_t result = IconThemes::Apply(job->name.String(), &failed);
	BMessage done(kSnakeIconThemeDone);
	done.AddInt32("result", result);
	done.AddInt32("failed", failed);
	job->view.SendMessage(&done);
	delete job;
	return 0;
}


// Restarts Tracker and the Deskbar (these builds): a helper that outlives them waits for both to quit (it ends one that has
// not after a few seconds), then starts both again. They are asked to quit, not killed: Tracker saves its desktop (the
// replicants on it) as it quits.
static void
RestartSnakeTracker()
{
	app_info info;
	if (be_app == NULL || be_app->GetAppInfo(&info) != B_OK)
		return;
	BPath tracker(&info.ref);
	BPath folder;
	if (tracker.GetParent(&folder) != B_OK)
		return;
	BPath deskbar(folder.Path(), "Deskbar");

	BMessenger deskbarTeam("application/x-vnd.Be-TSKB");
	const team_id deskbarId = deskbarTeam.IsValid() ? deskbarTeam.Team() : -1;
	const team_id trackerId = be_app->Team();

	BString command;
	command << "(n=0; while [ $n -lt 20 ]; do alive=0;"
		<< " kill -0 " << (int)trackerId << " 2>/dev/null && alive=1;";
	if (deskbarId >= 0)
		command << " kill -0 " << (int)deskbarId << " 2>/dev/null && alive=1;";
	command << " [ $alive = 0 ] && break; sleep 0.5; n=$((n+1)); done;"
		<< " kill -9 " << (int)trackerId << " 2>/dev/null;";
	if (deskbarId >= 0)
		command << " kill -9 " << (int)deskbarId << " 2>/dev/null;";
	command << " sleep 1; '" << deskbar.Path() << "' >/dev/null 2>&1 & '" << tracker.Path()
		<< "' >/dev/null 2>&1 &) >/dev/null 2>&1 &";
	system(command.String());

	if (deskbarId >= 0)
		deskbarTeam.SendMessage(B_QUIT_REQUESTED);
	be_app->PostMessage(B_QUIT_REQUESTED);
}


SnakeSettingsView::SnakeSettingsView()
	:
	SettingsView("SnakeSettingsView"),
	fSnakeLookCheckBox(NULL),
	fSnakeTrailCheckBox(NULL),
	fSnakeFlatCheckBox(NULL),
	fSnakeArrowsCheckBox(NULL),
	fSnakeRoundCheckBox(NULL),
	fSnakeDeskbarRoundCheckBox(NULL),
	fSnakeSysDeskbarCheckBox(NULL),
	fSnakeSysTrackerCheckBox(NULL),
	fSnakeAllAppsCheckBox(NULL),
	fSnakeAccentControl(NULL),
	fSnakeAccentSwatch(NULL),
	fSnakeAccentRow(NULL),
	fRestartButton(NULL),
	fIconThemeField(NULL),
	fIconThemeRow(NULL),
	fIconThemeHelp(NULL),
	fApplyingIcons(false),
	fSnakeLook(kDefaultSnakeLook),
	fSnakeTrail(kDefaultSnakeTrail),
	fSnakeFlat(kDefaultSnakeFlat),
	fSnakeArrows(kDefaultSnakeArrows),
	fSnakeRound(kDefaultSnakeRoundCorners),
	fSnakeDeskbarRound(kDefaultSnakeDeskbarRoundCorners),
	fSnakeWallDeskbar(kDefaultSnakeWallpaperDeskbar),
	fSnakeWallTracker(kDefaultSnakeWallpaperTracker),
	fSnakeAutoDeskText(kDefaultSnakeAutoDeskText),
	fSnakeSysDeskbar(kDefaultSnakeSystemColorsDeskbar),
	fSnakeSysTracker(kDefaultSnakeSystemColorsTracker),
	fSnakeAllApps(kDefaultSnakeAllApps),
	fSnakeAccent(kDefaultSnakeAccent)
{
	fSnakeLookCheckBox = new BCheckBox("",
		B_TRANSLATE("Raised Snake look for Tracker and Deskbar"), new BMessage(kSnakeLookChanged));
	fSnakeTrailCheckBox = new BCheckBox("",
		B_TRANSLATE("Snake trail in folder menus"), new BMessage(kSnakeTrailChanged));
	fSnakeFlatCheckBox = new BCheckBox("",
		B_TRANSLATE("Flat menu selector"), new BMessage(kSnakeFlatChanged));
	fSnakeArrowsCheckBox = new BCheckBox("",
		B_TRANSLATE("Scroll bar arrows"), new BMessage(kSnakeArrowsChanged));
	fSnakeRoundCheckBox = new BCheckBox("",
		B_TRANSLATE("Enable rounded corners on Tracker"), new BMessage(kSnakeRoundChanged));
	fSnakeDeskbarRoundCheckBox = new BCheckBox("",
		B_TRANSLATE("Enable rounded corners on Deskbar"), new BMessage(kSnakeDeskbarRoundChanged));
	fSnakeWallDeskbarCheckBox = new BCheckBox("",
		B_TRANSLATE("Follow wallpaper colors for Deskbar"), new BMessage(kSnakeWallDeskbarChanged));
	fSnakeWallTrackerCheckBox = new BCheckBox("",
		B_TRANSLATE("Follow wallpaper colors for Tracker"), new BMessage(kSnakeWallTrackerChanged));
	fSnakeAutoDeskTextCheckBox = new BCheckBox("",
		B_TRANSLATE("Automatically adjust Desktop font color"), new BMessage(kSnakeAutoDeskTextChanged));
	// (Bold, Italic and Shadow each switch on and off by themselves: the field names those that are on)
	BPopUpMenu* faces = new BPopUpMenu("desktop face", false, false);
	{
		const char* const labels[4] = { B_TRANSLATE("Regular"), B_TRANSLATE("Bold"), B_TRANSLATE("Italic"),
			B_TRANSLATE("Shadow") };
		for (int32 i = 0; i < 4; i++) {
			BMessage* message = new BMessage(kSnakeDeskFontChanged);
			message->AddInt32("face", i);
			faces->AddItem(new BMenuItem(labels[i], message));
			if (i == 0)
				faces->AddSeparatorItem();
		}
	}
	fSnakeDeskFaceField = new BMenuField("desktop face", B_TRANSLATE("Font Face:"), faces);
	fSnakeDeskFaceField->SetToolTip(B_TRANSLATE("For the names under the Desktop's icons."));
	BPopUpMenu* families = new BPopUpMenu("desktop font");
	{
		BMessage* system = new BMessage(kSnakeDeskFontChanged);
		system->AddString("family", "");
		families->AddItem(new BMenuItem(B_TRANSLATE("System font"), system));
		families->AddSeparatorItem();
		const int32 count = count_font_families();
		for (int32 i = 0; i < count; i++) {
			font_family family;
			if (get_font_family(i, &family) != B_OK)
				continue;
			BMessage* message = new BMessage(kSnakeDeskFontChanged);
			message->AddString("family", family);
			families->AddItem(new BMenuItem(family, message));
		}
	}
	fSnakeDeskFontField = new BMenuField("desktop font", B_TRANSLATE("Font Type:"), families);
	fSnakeDeskFontField->SetToolTip(B_TRANSLATE("For the names under the Desktop's icons."));
	fSnakeSysDeskbarCheckBox = new BCheckBox("",
		B_TRANSLATE("Use system colors for Deskbar"), new BMessage(kSnakeSysDeskbarChanged));
	fSnakeSysTrackerCheckBox = new BCheckBox("",
		B_TRANSLATE("Use system colors for Tracker"), new BMessage(kSnakeSysTrackerChanged));
	fSnakeAllAppsCheckBox = new BCheckBox("",
		B_TRANSLATE("Snake look in all programs & menus"), new BMessage(kSnakeAllAppsChanged));

	fSnakeAccentControl = new BColorControl(BPoint(0, 0), B_CELLS_32x8, 4,
		"snake_accent", new BMessage(kSnakeAccentChanged));
	fSnakeAccentSwatch = new SnakeColorSwatch("snake_accent_swatch");

	fRestartButton = new BButton("", B_TRANSLATE("Restart\nSnakeTracker"),
		new BMessage(kSnakeRestart));

	BPopUpMenu* themes = new BPopUpMenu("icon themes");
	fIconThemeField = new BMenuField("icon theme", B_TRANSLATE("Icon theme:"), themes);
	fIconThemeHelp = HelpMark("");
	fGetThemesButton = new BButton("get themes", B_TRANSLATE("Get themes" B_UTF8_ELLIPSIS),
		new BMessage(kSnakeGetThemes));
	fGetThemesButton->SetToolTip(B_TRANSLATE("Downloads the icon theme package from hDesktop's releases on GitHub."));

	const float spacing = be_control_look->DefaultItemSpacing();

	BGroupView* accentRow = new BGroupView(B_HORIZONTAL, spacing / 2);
	BLayoutBuilder::Group<>(accentRow, B_HORIZONTAL, spacing / 2)
		.Add(new BStringView("", B_TRANSLATE("SnakeTracker color:")))
		.Add(fSnakeAccentSwatch)
		.AddGlue();
	fSnakeAccentRow = accentRow;

	// the icon theme row: in the Themes tab of the settings window, which takes it from here; with no such tab (the 32-bit
	// build) it stays at the top of this one
	fIconThemeRow = new BGroupView(B_HORIZONTAL, spacing);
	BLayoutBuilder::Group<>(fIconThemeRow, B_HORIZONTAL, spacing)
		.Add(new AppearancePicture())
		.Add(fIconThemeField)
		.Add(fIconThemeHelp)
		.Add(fGetThemesButton)
		.AddGlue();

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.AddGroup(B_VERTICAL, 0)
			// (settings that belong together share a row)
			.AddGrid(spacing, 0)
				.AddGroup(B_HORIZONTAL, spacing / 2, 0, 0).Add(fSnakeLookCheckBox)
					.Add(HelpMark(B_TRANSLATE("Draws the menus of Tracker and the Deskbar, the Deskbar's panel\nand program tabs, and the menu bar titles in the raised\nSnakeTracker pill look. Off, they are drawn the way Haiku\ndraws them, and rounded corners are not available; the\nsnake trail and the buttons, scroll bars and the like stay.")))
					.AddGlue().End()
				.AddGroup(B_HORIZONTAL, spacing / 2, 1, 0).Add(fSnakeAllAppsCheckBox)
					.Add(HelpMark(B_TRANSLATE("The pill look for the menus of every program that uses\nHaiku's own menus, in Haiku's Appearance colors, with\nsquare corners. Programs that draw their own menus do\nnot change. Menus pick it up as they open.")))
					.AddGlue().End()
				.AddGroup(B_HORIZONTAL, spacing / 2, 0, 1).Add(fSnakeTrailCheckBox)
					.Add(HelpMark(B_TRANSLATE("The highlight stays joined through every open submenu\nof a folder menu, like a snake.")))
					.AddGlue().End()
				.AddGroup(B_HORIZONTAL, spacing / 2, 1, 1).Add(fSnakeFlatCheckBox)
					.Add(HelpMark(B_TRANSLATE("Draws the menu selector in one flat color. Off, it has\na light top edge and a dark bottom edge.")))
					.AddGlue().End()
				.AddGroup(B_HORIZONTAL, spacing / 2, 0, 2).Add(fSnakeRoundCheckBox)
					.Add(HelpMark(B_TRANSLATE("Rounds the corners of the menus of Tracker and the Deskbar.\nOff, the corners are square and have an outline.\nNeeds the raised Snake look.")))
					.AddGlue().End()
				.AddGroup(B_HORIZONTAL, spacing / 2, 1, 2).Add(fSnakeDeskbarRoundCheckBox)
					.Add(HelpMark(B_TRANSLATE("Rounds the outer corners of the Deskbar's own window (not\nthose at the edge of the screen). Haiku's square window outline\nis covered with the screen behind it, so the wallpaper or the\nwindow behind shows through the corners. Off, the corners\nare square and have an outline. Needs the raised Snake look.")))
					.AddGlue().End()
				.AddGroup(B_HORIZONTAL, spacing / 2, 0, 3).Add(fSnakeWallDeskbarCheckBox)
					.Add(HelpMark(B_TRANSLATE("The Deskbar takes the wallpaper behind it, softly blurred,\nand its selector a color that stands out in the wallpaper.\nWhile hDesktop runs, its own setting decides.")))
					.AddGlue().End()
				.AddGroup(B_HORIZONTAL, spacing / 2, 1, 3).Add(fSnakeWallTrackerCheckBox)
					.Add(HelpMark(B_TRANSLATE("Tracker's selector takes a color that stands out in the\nwallpaper. A wallpaper nearly without color leaves the\nSnakeTracker color. While hDesktop runs, its setting decides.")))
					.AddGlue().End()
				.AddGroup(B_HORIZONTAL, spacing / 2, 0, 4).Add(fSnakeSysDeskbarCheckBox)
					.Add(HelpMark(B_TRANSLATE("On: the Deskbar uses the colors of Haiku's Appearance\nsettings (the menu background and selection colors).\nOff: it uses the SnakeTracker color.")))
					.AddGlue().End()
				.AddGroup(B_HORIZONTAL, spacing / 2, 1, 4).Add(fSnakeSysTrackerCheckBox)
					.Add(HelpMark(B_TRANSLATE("On: Tracker uses the colors of Haiku's Appearance\nsettings (the menu background and selection colors).\nOff: it uses the SnakeTracker color.")))
					.AddGlue().End()
				.AddGroup(B_HORIZONTAL, spacing / 2, 0, 5).Add(fSnakeArrowsCheckBox)
					.Add(HelpMark(B_TRANSLATE("Shows the arrow buttons at the ends of scroll bars.")))
					.AddGlue().End()
				.AddGroup(B_HORIZONTAL, spacing / 2, 1, 5).Add(fSnakeAutoDeskTextCheckBox)
					.Add(HelpMark(B_TRANSLATE("The names under the Desktop's icons are dark where the\nwallpaper behind them is light, and light where it is dark.")))
					.AddGlue().End()
				.End()
			.AddGroup(B_HORIZONTAL, 0)
				.AddGrid(spacing, spacing / 2)
					.AddMenuField(fSnakeDeskFaceField, 0, 0)
					.AddMenuField(fSnakeDeskFontField, 0, 1)
					.End()
				.AddGlue()
				.End()
			.Add(accentRow)
			.Add(fSnakeAccentControl)
			.End()
		.AddStrut(spacing)
		.AddGroup(B_HORIZONTAL, spacing / 2)
			.Add(fRestartButton)
			.Add(HelpMark(B_TRANSLATE("Restarts Tracker and the Deskbar so that every setting\ntakes effect. Open folder windows close and open again.")))
			.AddGlue()
			.End()
		.AddGlue()
		.SetInsets(spacing);

#if __GNUC__ < 4
	BGroupLayout* layout = static_cast<BGroupLayout*>(GetLayout());
	layout->AddView(0, fIconThemeRow);
	layout->AddItem(BSpaceLayoutItem::CreateVerticalStrut(spacing), 1);
	fIconThemeRow = NULL;
#endif
}


// The icon theme row, to put elsewhere: NULL when it is already in this view. (Its menu and button still tell this view.)
BView*
SnakeSettingsView::TakeIconThemeRow()
{
	BView* row = fIconThemeRow;
	fIconThemeRow = NULL;
	return row;
}


void
SnakeSettingsView::AttachedToWindow()
{
	fSnakeLookCheckBox->SetTarget(this);
	fSnakeTrailCheckBox->SetTarget(this);
	fSnakeFlatCheckBox->SetTarget(this);
	fSnakeArrowsCheckBox->SetTarget(this);
	fSnakeRoundCheckBox->SetTarget(this);
	fSnakeDeskbarRoundCheckBox->SetTarget(this);
	fSnakeWallDeskbarCheckBox->SetTarget(this);
	fSnakeWallTrackerCheckBox->SetTarget(this);
	fSnakeAutoDeskTextCheckBox->SetTarget(this);
	fSnakeDeskFaceField->Menu()->SetTargetForItems(this);
	fSnakeDeskFontField->Menu()->SetTargetForItems(this);
	fGetThemesButton->SetTarget(this);
	fSnakeSysDeskbarCheckBox->SetTarget(this);
	fSnakeSysTrackerCheckBox->SetTarget(this);
	fSnakeAllAppsCheckBox->SetTarget(this);
	fSnakeAccentControl->SetTarget(this);
	fRestartButton->SetTarget(this);
	_FillIconThemes();
}


// The marks in the "Font Face" menu, and in the field the names of those that are on.
void
SnakeSettingsView::_ShowDeskFace()
{
	TrackerSettings settings;
	const bool on[3] = { settings.SnakeDeskBold(), settings.SnakeDeskItalic(), settings.SnakeDeskShadow() };
	BMenu* menu = fSnakeDeskFaceField->Menu();
	BString label;
	// (the menu: Regular, a separator, then the three)
	for (int32 i = 0; i < 3; i++) {
		BMenuItem* item = menu->ItemAt(i + 2);
		if (item == NULL)
			continue;
		item->SetMarked(on[i]);
		if (on[i]) {
			if (label.Length() > 0)
				label << ", ";
			label << item->Label();
		}
	}
	BMenuItem* regular = menu->ItemAt(0);
	if (regular != NULL) {
		regular->SetMarked(label.Length() == 0);
		if (label.Length() == 0)
			label = regular->Label();
	}
	BMenuItem* shown = fSnakeDeskFaceField->MenuBar()->ItemAt(0);
	if (shown != NULL)
		shown->SetLabel(label.String());
}


// The themes there are, with the one applied marked; the [?] says what that one is and who made it.
void
SnakeSettingsView::_FillIconThemes()
{
	BMenu* menu = fIconThemeField->Menu();
	while (menu->CountItems() > 0)
		delete menu->RemoveItem((int32)0);

	const BString current = IconThemes::Current();
	BString help;
	const char* const names[2] = { "", IconThemes::kStock };
	const char* const labels[2] = { B_TRANSLATE("My icons"), B_TRANSLATE("Haiku icons") };
	const char* const notes[2] = {
		B_TRANSLATE("The icons you had before choosing a theme,\nwith those you picked yourself."),
		B_TRANSLATE("The icons the system came with.") };
	for (int i = 0; i < 2; i++) {
		BMessage* message = new BMessage(kSnakeIconTheme);
		message->AddString("name", names[i]);
		BMenuItem* item = new BMenuItem(labels[i], message);
		menu->AddItem(item);
		if (current == names[i]) {
			item->SetMarked(true);
			help = notes[i];
		}
	}
	const std::vector<IconThemes::Theme> found = IconThemes::List();
	if (!found.empty())
		menu->AddSeparatorItem();
	for (size_t i = 0; i < found.size(); i++) {
		BMessage* message = new BMessage(kSnakeIconTheme);
		message->AddString("name", found[i].name);
		BMenuItem* item = new BMenuItem(found[i].name.String(), message);
		menu->AddItem(item);
		if (current == found[i].name) {
			item->SetMarked(true);
			help = found[i].comment;
			help << "\nBy " << found[i].author;
			if (found[i].license.Length() > 0)
				help << "\n" << found[i].license;
		}
	}
	help << "\n\n" << B_TRANSLATE("Changes the icons of files, folders, disks and the Trash,\n"
		"for SnakeTracker, hDesktop and other programs.\n\"My icons\" brings yours back.");
	fIconThemeHelp->SetToolTip(help.String());
	menu->SetTargetForItems(this);
}


// the "Font Face" menu and the list of fonts as the settings are
void
SnakeSettingsView::_ShowDeskFont()
{
	TrackerSettings settings;
	_ShowDeskFace();
	BMenu* menu = fSnakeDeskFontField->Menu();
	BMenuItem* item = menu->ItemAt(0);
	for (int32 i = 1; i < menu->CountItems(); i++) {
		if (strcmp(menu->ItemAt(i)->Label(), settings.SnakeDeskFont()) == 0)
			item = menu->ItemAt(i);
	}
	if (item != NULL)
		item->SetMarked(true);
}


void
SnakeSettingsView::_ChooseIconTheme(const char* name)
{
	if (fApplyingIcons || IconThemes::Current() == name)
		return;
	IconThemeJob* job = new IconThemeJob;
	job->name = name;
	job->view = BMessenger(this);
	thread_id thread = spawn_thread(ApplyIconTheme, "icon theme", B_NORMAL_PRIORITY, job);
	if (thread < 0 || resume_thread(thread) != B_OK) {
		delete job;
		_FillIconThemes();
		return;
	}
	fApplyingIcons = true;
	fIconThemeField->SetEnabled(false);
}


void
SnakeSettingsView::MessageReceived(BMessage* message)
{
	TrackerSettings settings;

	switch (message->what) {
		case kSnakeTrailChanged:
			settings.SetSnakeTrail(fSnakeTrailCheckBox->Value() == 1);
			Window()->PostMessage(kSettingsContentsModified);
			break;

		case kSnakeFlatChanged:
			settings.SetSnakeFlat(fSnakeFlatCheckBox->Value() == 1);
			Window()->PostMessage(kSettingsContentsModified);
			break;

		case kSnakeLookChanged:
			settings.SetSnakeLook(fSnakeLookCheckBox->Value() == 1);
			// (rounded corners belong to the raised look: without it there is nothing to round)
			fSnakeRoundCheckBox->SetEnabled(fSnakeLookCheckBox->Value() == 1);
			fSnakeDeskbarRoundCheckBox->SetEnabled(fSnakeLookCheckBox->Value() == 1);
			// (the flat selector is the plain look's: the raised look shades the selector itself)
			fSnakeFlatCheckBox->SetEnabled(fSnakeLookCheckBox->Value() != 1);
			Window()->PostMessage(kSettingsContentsModified);
			break;

		case kSnakeArrowsChanged:
			settings.SetSnakeArrows(fSnakeArrowsCheckBox->Value() == 1);
			Window()->PostMessage(kSettingsContentsModified);
			break;

		case kSnakeDeskbarRoundChanged:
			settings.SetSnakeDeskbarRoundCorners(fSnakeDeskbarRoundCheckBox->Value() == 1);
			Window()->PostMessage(kSettingsContentsModified);
			break;

		case kSnakeRoundChanged:
			settings.SetSnakeRoundCorners(fSnakeRoundCheckBox->Value() == 1);
			Window()->PostMessage(kSettingsContentsModified);
			break;

		case kSnakeWallDeskbarChanged:
			// (the wallpaper's colors or Haiku's own, not both)
			settings.SetSnakeWallpaperDeskbar(fSnakeWallDeskbarCheckBox->Value() == 1);
			if (fSnakeWallDeskbarCheckBox->Value() == 1) {
				settings.SetSnakeSystemColorsDeskbar(false);
				fSnakeSysDeskbarCheckBox->SetValue(0);
			}
			Window()->PostMessage(kSettingsContentsModified);
			break;

		case kSnakeDeskFontChanged:
		{
			int32 face = -1;
			if (message->FindInt32("face", &face) == B_OK) {
				if (face == 0) {
					settings.SetSnakeDeskBold(false);
					settings.SetSnakeDeskItalic(false);
					settings.SetSnakeDeskShadow(false);
				} else if (face == 1)
					settings.SetSnakeDeskBold(!settings.SnakeDeskBold());
				else if (face == 2)
					settings.SetSnakeDeskItalic(!settings.SnakeDeskItalic());
				else if (face == 3)
					settings.SetSnakeDeskShadow(!settings.SnakeDeskShadow());
				_ShowDeskFace();
			}
			const char* family = NULL;
			if (message->FindString("family", &family) == B_OK)
				settings.SetSnakeDeskFont(family);
			// (the Desktop measures and draws its names again)
			be_app->PostMessage('SnDf');
			Window()->PostMessage(kSettingsContentsModified);
			break;
		}

		case kSnakeAutoDeskTextChanged:
			settings.SetSnakeAutoDeskText(fSnakeAutoDeskTextCheckBox->Value() == 1);
			// (the Desktop draws its names again)
			be_app->PostMessage('SnIt');
			Window()->PostMessage(kSettingsContentsModified);
			break;

		case kSnakeWallTrackerChanged:
			settings.SetSnakeWallpaperTracker(fSnakeWallTrackerCheckBox->Value() == 1);
			if (fSnakeWallTrackerCheckBox->Value() == 1) {
				settings.SetSnakeSystemColorsTracker(false);
				fSnakeSysTrackerCheckBox->SetValue(0);
			}
			_ShowAccent();
			Window()->PostMessage(kSettingsContentsModified);
			break;

		case kSnakeSysDeskbarChanged:
			settings.SetSnakeSystemColorsDeskbar(fSnakeSysDeskbarCheckBox->Value() == 1);
			if (fSnakeSysDeskbarCheckBox->Value() == 1) {
				settings.SetSnakeWallpaperDeskbar(false);
				fSnakeWallDeskbarCheckBox->SetValue(0);
			}
			Window()->PostMessage(kSettingsContentsModified);
			break;

		case kSnakeSysTrackerChanged:
			settings.SetSnakeSystemColorsTracker(fSnakeSysTrackerCheckBox->Value() == 1);
			if (fSnakeSysTrackerCheckBox->Value() == 1) {
				settings.SetSnakeWallpaperTracker(false);
				fSnakeWallTrackerCheckBox->SetValue(0);
			}
			_ShowAccent();
			Window()->PostMessage(kSettingsContentsModified);
			break;

		case kSnakeAllAppsChanged:
			settings.SetSnakeAllApps(fSnakeAllAppsCheckBox->Value() == 1);
			Window()->PostMessage(kSettingsContentsModified);
			break;

		case kSnakeAccentChanged:
			settings.SetSnakeAccent(fSnakeAccentControl->ValueAsColor());
			fSnakeAccentSwatch->SetColor(fSnakeAccentControl->ValueAsColor());
			Window()->PostMessage(kSettingsContentsModified);
			break;

		case kSnakeRestart:
			RestartSnakeTracker();
			break;

		case kSnakeGetThemes:
			if (!StartThemeDownload()) {
				(new BAlert("", B_TRANSLATE("The download program (SnakeTrackerUpdateHelper) was not found."),
					B_TRANSLATE("OK")))->Go(NULL);
			}
			break;

		case kSnakeIconTheme:
		{
			const char* name = NULL;
			if (message->FindString("name", &name) == B_OK)
				_ChooseIconTheme(name);
			break;
		}

		case kSnakeIconThemeDone:
		{
			fApplyingIcons = false;
			fIconThemeField->SetEnabled(true);
			_FillIconThemes();
			const status_t result = message->GetInt32("result", B_OK);
			const int32 failed = message->GetInt32("failed", 0);
			if (result != B_OK || failed > 0) {
				BString text;
				if (result != B_OK)
					text << B_TRANSLATE("The icons could not be changed: ") << strerror(result);
				else
					text << failed << B_TRANSLATE(" icons could not be written.");
				(new BAlert("", text.String(), B_TRANSLATE("OK")))->Go(NULL);
			}
			break;
		}

		default:
			_inherited::MessageReceived(message);
			break;
	}
}


void
SnakeSettingsView::SetDefaults()
{
	TrackerSettings settings;
	settings.SetSnakeTrail(kDefaultSnakeTrail);
	settings.SetSnakeFlat(kDefaultSnakeFlat);
	settings.SetSnakeLook(kDefaultSnakeLook);
	settings.SetSnakeArrows(kDefaultSnakeArrows);
	settings.SetSnakeRoundCorners(kDefaultSnakeRoundCorners);
	settings.SetSnakeDeskbarRoundCorners(kDefaultSnakeDeskbarRoundCorners);
	settings.SetSnakeWallpaperDeskbar(kDefaultSnakeWallpaperDeskbar);
	settings.SetSnakeWallpaperTracker(kDefaultSnakeWallpaperTracker);
	settings.SetSnakeAutoDeskText(kDefaultSnakeAutoDeskText);
	settings.SetSnakeDeskBold(false);
	settings.SetSnakeDeskItalic(false);
	settings.SetSnakeDeskShadow(false);
	settings.SetSnakeDeskFont("");
	be_app->PostMessage('SnDf');
	settings.SetSnakeSystemColorsDeskbar(kDefaultSnakeSystemColorsDeskbar);
	settings.SetSnakeSystemColorsTracker(kDefaultSnakeSystemColorsTracker);
	settings.SetSnakeAllApps(kDefaultSnakeAllApps);
	settings.SetSnakeAccent(kDefaultSnakeAccent);
	ShowCurrentSettings();
}


bool
SnakeSettingsView::IsDefaultable() const
{
	TrackerSettings settings;
	return settings.SnakeTrail() != kDefaultSnakeTrail
		|| settings.SnakeFlat() != kDefaultSnakeFlat
		|| settings.SnakeLook() != kDefaultSnakeLook
		|| settings.SnakeArrows() != kDefaultSnakeArrows
		|| settings.SnakeRoundCorners() != kDefaultSnakeRoundCorners
		|| settings.SnakeDeskbarRoundCorners() != kDefaultSnakeDeskbarRoundCorners
		|| settings.SnakeWallpaperDeskbar() != kDefaultSnakeWallpaperDeskbar
		|| settings.SnakeWallpaperTracker() != kDefaultSnakeWallpaperTracker
		|| settings.SnakeAutoDeskText() != kDefaultSnakeAutoDeskText
		|| settings.SnakeDeskBold() || settings.SnakeDeskItalic() || settings.SnakeDeskShadow()
		|| settings.SnakeDeskFont()[0] != '\0'
		|| settings.SnakeSystemColorsDeskbar() != kDefaultSnakeSystemColorsDeskbar
		|| settings.SnakeSystemColorsTracker() != kDefaultSnakeSystemColorsTracker
		|| settings.SnakeAllApps() != kDefaultSnakeAllApps
		|| _ColorValue(settings.SnakeAccent()) != _ColorValue(kDefaultSnakeAccent);
}


void
SnakeSettingsView::Revert()
{
	TrackerSettings settings;
	settings.SetSnakeTrail(fSnakeTrail);
	settings.SetSnakeFlat(fSnakeFlat);
	settings.SetSnakeLook(fSnakeLook);
	settings.SetSnakeArrows(fSnakeArrows);
	settings.SetSnakeRoundCorners(fSnakeRound);
	settings.SetSnakeDeskbarRoundCorners(fSnakeDeskbarRound);
	settings.SetSnakeWallpaperDeskbar(fSnakeWallDeskbar);
	settings.SetSnakeWallpaperTracker(fSnakeWallTracker);
	settings.SetSnakeAutoDeskText(fSnakeAutoDeskText);
	settings.SetSnakeDeskBold(fSnakeDeskBold);
	settings.SetSnakeDeskItalic(fSnakeDeskItalic);
	settings.SetSnakeDeskShadow(fSnakeDeskShadow);
	settings.SetSnakeDeskFont(fSnakeDeskFont.String());
	be_app->PostMessage('SnDf');
	settings.SetSnakeSystemColorsDeskbar(fSnakeSysDeskbar);
	settings.SetSnakeSystemColorsTracker(fSnakeSysTracker);
	settings.SetSnakeAllApps(fSnakeAllApps);
	settings.SetSnakeAccent(fSnakeAccent);
	ShowCurrentSettings();
}


void
SnakeSettingsView::ShowCurrentSettings()
{
	TrackerSettings settings;
	fSnakeTrailCheckBox->SetValue(settings.SnakeTrail());
	fSnakeFlatCheckBox->SetValue(settings.SnakeFlat());
	fSnakeLookCheckBox->SetValue(settings.SnakeLook());
	fSnakeArrowsCheckBox->SetValue(settings.SnakeArrows());
	fSnakeRoundCheckBox->SetValue(settings.SnakeRoundCorners());
	fSnakeRoundCheckBox->SetEnabled(settings.SnakeLook());
	fSnakeDeskbarRoundCheckBox->SetValue(settings.SnakeDeskbarRoundCorners());
	fSnakeDeskbarRoundCheckBox->SetEnabled(settings.SnakeLook());
	fSnakeFlatCheckBox->SetEnabled(!settings.SnakeLook());
	// (on by default, but not beside Haiku's own colors, which come first)
	fSnakeWallDeskbarCheckBox->SetValue(settings.SnakeWallpaperDeskbar() && !settings.SnakeSystemColorsDeskbar());
	fSnakeWallTrackerCheckBox->SetValue(settings.SnakeWallpaperTracker() && !settings.SnakeSystemColorsTracker());
	fSnakeAutoDeskTextCheckBox->SetValue(settings.SnakeAutoDeskText());
	_ShowDeskFont();
	fSnakeSysDeskbarCheckBox->SetValue(settings.SnakeSystemColorsDeskbar());
	fSnakeSysTrackerCheckBox->SetValue(settings.SnakeSystemColorsTracker());
	fSnakeAllAppsCheckBox->SetValue(settings.SnakeAllApps());
	fSnakeAccentControl->SetValue(settings.SnakeAccent());
	fSnakeAccentSwatch->SetColor(settings.SnakeAccent());
	_ShowAccent();
}


// Tracker takes its color from the wallpaper: the color to choose, and the row above it, are not shown
void
SnakeSettingsView::_ShowAccent()
{
	const bool hide = fSnakeWallTrackerCheckBox->Value() == 1;
	if (hide != fSnakeAccentControl->IsHidden(fSnakeAccentControl)) {
		hide ? fSnakeAccentControl->Hide() : fSnakeAccentControl->Show();
		hide ? fSnakeAccentRow->Hide() : fSnakeAccentRow->Show();
	}
}


void
SnakeSettingsView::RecordRevertSettings()
{
	TrackerSettings settings;
	fSnakeTrail = settings.SnakeTrail();
	fSnakeFlat = settings.SnakeFlat();
	fSnakeLook = settings.SnakeLook();
	fSnakeArrows = settings.SnakeArrows();
	fSnakeRound = settings.SnakeRoundCorners();
	fSnakeDeskbarRound = settings.SnakeDeskbarRoundCorners();
	fSnakeWallDeskbar = settings.SnakeWallpaperDeskbar();
	fSnakeWallTracker = settings.SnakeWallpaperTracker();
	fSnakeAutoDeskText = settings.SnakeAutoDeskText();
	fSnakeDeskBold = settings.SnakeDeskBold();
	fSnakeDeskItalic = settings.SnakeDeskItalic();
	fSnakeDeskShadow = settings.SnakeDeskShadow();
	fSnakeDeskFont = settings.SnakeDeskFont();
	fSnakeSysDeskbar = settings.SnakeSystemColorsDeskbar();
	fSnakeSysTracker = settings.SnakeSystemColorsTracker();
	fSnakeAllApps = settings.SnakeAllApps();
	fSnakeAccent = settings.SnakeAccent();
}


bool
SnakeSettingsView::IsRevertable() const
{
	TrackerSettings settings;
	return fSnakeTrail != settings.SnakeTrail()
		|| fSnakeFlat != settings.SnakeFlat()
		|| fSnakeLook != settings.SnakeLook()
		|| fSnakeArrows != settings.SnakeArrows()
		|| fSnakeRound != settings.SnakeRoundCorners()
		|| fSnakeDeskbarRound != settings.SnakeDeskbarRoundCorners()
		|| fSnakeWallDeskbar != settings.SnakeWallpaperDeskbar()
		|| fSnakeWallTracker != settings.SnakeWallpaperTracker()
		|| fSnakeAutoDeskText != settings.SnakeAutoDeskText()
		|| fSnakeDeskBold != settings.SnakeDeskBold()
		|| fSnakeDeskItalic != settings.SnakeDeskItalic()
		|| fSnakeDeskShadow != settings.SnakeDeskShadow()
		|| fSnakeDeskFont != settings.SnakeDeskFont()
		|| fSnakeSysDeskbar != settings.SnakeSystemColorsDeskbar()
		|| fSnakeSysTracker != settings.SnakeSystemColorsTracker()
		|| fSnakeAllApps != settings.SnakeAllApps()
		|| _ColorValue(fSnakeAccent) != _ColorValue(settings.SnakeAccent());
}


// #pragma mark - SpaceBarSettingsView


SpaceBarSettingsView::SpaceBarSettingsView()
	:
	SettingsView("SpaceBarSettingsView")
{
	fSpaceBarShowCheckBox = new BCheckBox("",
		B_TRANSLATE("Show space bars on volumes"),
		new BMessage(kUpdateVolumeSpaceBar));

	BPopUpMenu* menu = new BPopUpMenu(B_EMPTY_STRING);
	menu->SetFont(be_plain_font);

	BMenuItem* item;
	menu->AddItem(item = new BMenuItem(
		B_TRANSLATE("Used space color"),
		new BMessage(kSpaceBarSwitchColor)));
	item->SetMarked(true);
	fCurrentColor = 0;
	menu->AddItem(new BMenuItem(
		B_TRANSLATE("Free space color"),
		new BMessage(kSpaceBarSwitchColor)));
	menu->AddItem(new BMenuItem(
		B_TRANSLATE("Warning space color"),
		new BMessage(kSpaceBarSwitchColor)));

	fColorPicker = new BMenuField("menu", NULL, menu);

	fColorControl = new BColorControl(BPoint(0, 0),
		B_CELLS_16x16, 1, "SpaceColorControl",
		new BMessage(kSpaceBarColorChanged));
	fColorControl->SetValue(TrackerSettings().UsedSpaceColor());

	BBox* box = new BBox("box");
	box->SetLabel(fColorPicker);
	box->AddChild(BLayoutBuilder::Group<>(B_HORIZONTAL)
		.Add(fColorControl)
		.SetInsets(B_USE_DEFAULT_SPACING)
		.View());

	BLayoutBuilder::Group<>(this, B_VERTICAL)
		.Add(fSpaceBarShowCheckBox)
		.Add(box)
		.AddGlue()
		.SetInsets(B_USE_DEFAULT_SPACING);
}


SpaceBarSettingsView::~SpaceBarSettingsView()
{
}


void
SpaceBarSettingsView::AttachedToWindow()
{
	fSpaceBarShowCheckBox->SetTarget(this);
	fColorControl->SetTarget(this);
	fColorPicker->Menu()->SetTargetForItems(this);
}


void
SpaceBarSettingsView::MessageReceived(BMessage* message)
{
	TTracker* tracker = dynamic_cast<TTracker*>(be_app);
	if (tracker == NULL)
		return;

	TrackerSettings settings;

	switch (message->what) {
		case kUpdateVolumeSpaceBar:
		{
			settings.SetShowVolumeSpaceBar(
				fSpaceBarShowCheckBox->Value() == 1);
			Window()->PostMessage(kSettingsContentsModified);
			tracker->PostMessage(kShowVolumeSpaceBar);
			break;
		}

		case kSpaceBarSwitchColor:
		{
			fCurrentColor = message->FindInt32("index");
			switch (fCurrentColor) {
				case 0:
					fColorControl->SetValue(settings.UsedSpaceColor());
					break;

				case 1:
					fColorControl->SetValue(settings.FreeSpaceColor());
					break;

				case 2:
					fColorControl->SetValue(settings.WarningSpaceColor());
					break;
			}
			break;
		}

		case kSpaceBarColorChanged:
		{
			rgb_color color = fColorControl->ValueAsColor();
			color.alpha = kDefaultSpaceBarAlpha;
				// alpha is ignored by BColorControl but is checked
				// in equalities

			switch (fCurrentColor) {
				case 0:
					settings.SetUsedSpaceColor(color);
					break;

				case 1:
					settings.SetFreeSpaceColor(color);
					break;

				case 2:
					settings.SetWarningSpaceColor(color);
					break;
			}

			BWindow* window = Window();
			if (window != NULL)
				window->PostMessage(kSettingsContentsModified);

			tracker->PostMessage(kSpaceBarColorChanged);
			break;
		}

		default:
			_inherited::MessageReceived(message);
			break;
	}
}


void
SpaceBarSettingsView::SetDefaults()
{
	TTracker* tracker = dynamic_cast<TTracker*>(be_app);
	if (tracker == NULL)
		return;

	TrackerSettings settings;

	if (!settings.ShowVolumeSpaceBar()) {
		settings.SetShowVolumeSpaceBar(true);
		send_bool_notices(kShowVolumeSpaceBar, "ShowVolumeSpaceBar", kDefaultShowVolumeSpaceBar);
	}

	if (settings.UsedSpaceColor() != kDefaultUsedSpaceColor
		|| settings.FreeSpaceColor() != kDefaultFreeSpaceColor
		|| settings.WarningSpaceColor() != kDefaultWarningSpaceColor) {
		settings.SetUsedSpaceColor(kDefaultUsedSpaceColor);
		settings.SetFreeSpaceColor(kDefaultFreeSpaceColor);
		settings.SetWarningSpaceColor(kDefaultWarningSpaceColor);
		tracker->SendNotices(kSpaceBarColorChanged);
	}

	ShowCurrentSettings();
}


bool
SpaceBarSettingsView::IsDefaultable() const
{
	TrackerSettings settings;

	return settings.ShowVolumeSpaceBar() != kDefaultShowVolumeSpaceBar
		|| settings.UsedSpaceColor() != kDefaultUsedSpaceColor
		|| settings.FreeSpaceColor() != kDefaultFreeSpaceColor
		|| settings.WarningSpaceColor() != kDefaultWarningSpaceColor;
}


void
SpaceBarSettingsView::Revert()
{
	TTracker* tracker = dynamic_cast<TTracker*>(be_app);
	if (tracker == NULL)
		return;

	TrackerSettings settings;

	if (settings.ShowVolumeSpaceBar() != fSpaceBarShow) {
		settings.SetShowVolumeSpaceBar(fSpaceBarShow);
		send_bool_notices(kShowVolumeSpaceBar, "ShowVolumeSpaceBar",
			fSpaceBarShow);
	}

	if (settings.UsedSpaceColor() != fUsedSpaceColor
		|| settings.FreeSpaceColor() != fFreeSpaceColor
		|| settings.WarningSpaceColor() != fWarningSpaceColor) {
		settings.SetUsedSpaceColor(fUsedSpaceColor);
		settings.SetFreeSpaceColor(fFreeSpaceColor);
		settings.SetWarningSpaceColor(fWarningSpaceColor);
		tracker->SendNotices(kSpaceBarColorChanged);
	}

	ShowCurrentSettings();
}


void
SpaceBarSettingsView::ShowCurrentSettings()
{
	TrackerSettings settings;

	fSpaceBarShowCheckBox->SetValue(settings.ShowVolumeSpaceBar());

	switch (fCurrentColor) {
		case 0:
			fColorControl->SetValue(settings.UsedSpaceColor());
			break;
		case 1:
			fColorControl->SetValue(settings.FreeSpaceColor());
			break;
		case 2:
			fColorControl->SetValue(settings.WarningSpaceColor());
			break;
	}
}


void
SpaceBarSettingsView::RecordRevertSettings()
{
	TrackerSettings settings;

	fSpaceBarShow = settings.ShowVolumeSpaceBar();
	fUsedSpaceColor = settings.UsedSpaceColor();
	fFreeSpaceColor = settings.FreeSpaceColor();
	fWarningSpaceColor = settings.WarningSpaceColor();
}


bool
SpaceBarSettingsView::IsRevertable() const
{
	TrackerSettings settings;

	return fSpaceBarShow != settings.ShowVolumeSpaceBar()
		|| fUsedSpaceColor != settings.UsedSpaceColor()
		|| fFreeSpaceColor != settings.FreeSpaceColor()
		|| fWarningSpaceColor != settings.WarningSpaceColor();
}
