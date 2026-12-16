/*
 * The SnakeTracker Settings window: see SnakeSettingsWindow.h.
 */


#include "SnakeDoodlesView.h"
#include "SnakeOceanMenu.h"
#include "SnakeThemesView.h"
#include "SnakeSettingsWindow.h"
#include "SnakeMenuFieldFix.h"

#include <Alert.h>
#include <Button.h>
#include <Entry.h>
#include <FilePanel.h>
#include <Messenger.h>
#include <Path.h>
#include <String.h>
#include <time.h>
#include <algorithm>
#include <Catalog.h>
#include <ControlLook.h>
#include <ScrollBar.h>
#include <GroupView.h>
#include <LayoutBuilder.h>
#include <Locale.h>
#include <Screen.h>
#include <TabView.h>

#include "SettingsViews.h"
#include "SnakeBackup.h"
#include "SnakeHeaderIconView.h"
#include "SnakeScrollPane.h"
#include "SnakeWallpaperView.h"
#include "SnakeWorkspacesView.h"
#include "TrackerSettings.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "SnakeSettingsWindow"


namespace BPrivate {

static const uint32 kMsgDefaults = 'ssDf';
static const uint32 kMsgRevert = 'ssRv';
static const uint32 kMsgBackUp = 'ssBk';
static const uint32 kMsgBackUpTo = 'ssBt';
static const uint32 kMsgRestore = 'ssRs';
static const uint32 kMsgRestoreFrom = 'ssRf';
static const uint32 kMsgRestoreConfirmed = 'ssRy';
static const char* const kServerSignature = "application/x-vnd.snaketracker-server";
static const uint32 kServerRestore = 'SnBR';		// (snaketracker_server.cpp)

static SnakeSettingsWindow* sWindow = NULL;


void
SnakeSettingsWindow::Open(int32 tab)
{
	if (sWindow != NULL) {
		if (sWindow->Lock()) {
			// (the window follows to the workspace it is asked for on)
			sWindow->SetWorkspaces(B_CURRENT_WORKSPACE);
			if (tab >= 0 && tab < kPages)
				sWindow->fTabs->Select(tab);
			if (sWindow->IsHidden())
				sWindow->Show();
			sWindow->Activate();
			sWindow->Unlock();
		}
		return;
	}
	sWindow = new SnakeSettingsWindow();
	if (tab >= 0 && tab < kPages)
		sWindow->fTabs->Select(tab);
	sWindow->Show();
}


SnakeSettingsWindow::SnakeSettingsWindow()
	:
	BWindow(BRect(120, 120, 600, 560), B_TRANSLATE("SnakeTracker Settings"), B_TITLED_WINDOW,
		B_NOT_ZOOMABLE | B_AUTO_UPDATE_SIZE_LIMITS | B_ASYNCHRONOUS_CONTROLS),
	fTabs(NULL),
	fCore(NULL),
	fWallpaper(NULL),
	fSavePanel(NULL),
	fOpenPanel(NULL)
{
#ifdef __VOS__
	// (first of the window's filters, so that it sees a click before a menu field's leftover filter swallows it)
	AddCommonFilter(new SnakeMenuFieldFix::ClickGuard());
#endif
	// the core tab: the settings that were the SnakeTracker pane of Tracker's preferences (it is no longer there)
	fCore = new SnakeSettingsView();
	BButton* defaults = new BButton("defaults", B_TRANSLATE("Defaults"), new BMessage(kMsgDefaults));
	BButton* revert = new BButton("revert", B_TRANSLATE("Revert"), new BMessage(kMsgRevert));
	BGroupView* core = new BGroupView("core", B_VERTICAL);
	BLayoutBuilder::Group<>(core, B_VERTICAL, B_USE_DEFAULT_SPACING)
		.Add(fCore)
		.AddGroup(B_HORIZONTAL)
			.Add(defaults)
			.Add(revert)
			.AddGlue()
			.End()
		.SetInsets(B_USE_WINDOW_INSETS);

	fWallpaper = new SnakeWallpaperView();

	fTabs = new BTabView("tabs", B_WIDTH_FROM_LABEL);
	fPages[0] = core;
	fPages[1] = fWallpaper;
	fPages[2] = new SnakeWorkspacesView();
	fPages[3] = new SnakeHeaderIconView();
	fTabs->AddTab(MakeScrollable(core), new BTab());
	fTabs->TabAt(0)->SetLabel(B_TRANSLATE("Core settings"));
	fTabs->AddTab(MakeScrollable(fWallpaper), new BTab());
	fTabs->TabAt(1)->SetLabel(B_TRANSLATE("Wallpaper"));
	fTabs->AddTab(MakeScrollable(fPages[2]), new BTab());
	fTabs->TabAt(2)->SetLabel(B_TRANSLATE("Workspaces"));
	fTabs->AddTab(MakeScrollable(fPages[3]), new BTab());
	fTabs->TabAt(3)->SetLabel(B_TRANSLATE("Deskbar Tweaks"));
	fPages[4] = new SnakeDoodlesView();
	fTabs->AddTab(MakeScrollable(fPages[4]), new BTab());
	fTabs->TabAt(4)->SetLabel(B_TRANSLATE("Animated Doodles"));
#if __GNUC__ >= 4
	// (the shell themes are in the 64-bit Deskbar only)
	SnakeThemesView* themes = new SnakeThemesView();
	// (the icon theme choice is at the top of this tab: it was in the core settings)
	themes->SetIconThemeRow(fCore->TakeIconThemeRow());
	fPages[5] = themes;
	fTabs->AddTab(MakeScrollable(fPages[5]), new BTab());
	fTabs->TabAt(5)->SetLabel(B_TRANSLATE("Themes"));
#ifndef __VOS__
	fPages[6] = new SnakeOceanView();
	fTabs->AddTab(MakeScrollable(fPages[6]), new BTab());
	fTabs->TabAt(6)->SetLabel(B_TRANSLATE("Animated Desktop"));
#endif
#endif

	// (below the tabs: a backup holds what all of them set, and the chosen icons)
	BButton* backUp = new BButton("backup", B_TRANSLATE("Back up settings" B_UTF8_ELLIPSIS), new BMessage(kMsgBackUp));
	backUp->SetToolTip(B_TRANSLATE("Saves the SnakeTracker settings and the chosen icons in a file."));
	BButton* restore = new BButton("restore", B_TRANSLATE("Restore settings" B_UTF8_ELLIPSIS),
		new BMessage(kMsgRestore));

	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
		.SetInsets(B_USE_WINDOW_SPACING)
		.Add(fTabs)
		.AddGroup(B_HORIZONTAL)
			.AddGlue()
			.Add(backUp)
			.Add(restore)
			.End();

	fCore->RecordRevertSettings();
	fCore->ShowCurrentSettings();

	// never taller than the screen (every page scrolls when it is cut): room is left for the title and the Deskbar
	ResizeToPreferred();
	// large enough for the widest tab and the tallest: a scrolling page does not say how large it likes to be
	float widest = 0, tallest = 0;
	for (int32 i = 0; i < kPages; i++) {
		const BSize min = fPages[i]->MinSize(), preferred = fPages[i]->PreferredSize();
		widest = std::max(widest, std::max(min.width, preferred.width));
		tallest = std::max(tallest, std::max(min.height, preferred.height));
	}
	const float spacing = be_control_look->ComposeSpacing(B_USE_WINDOW_SPACING);
	const float width = widest + B_V_SCROLL_BAR_WIDTH + 2 * spacing + 16;
	const float height = tallest + fTabs->TabHeight() + backUp->PreferredSize().height + 4 * spacing + 8;
	ResizeTo(std::max(Bounds().Width(), width), std::max(Bounds().Height(), height));
	BRect screenFrame = BScreen(this).Frame();
	float maxHeight = screenFrame.Height() - 90;
	float maxWidth = screenFrame.Width() - 40;
	if (Bounds().Height() > maxHeight || Bounds().Width() > maxWidth)
		ResizeTo(std::min(Bounds().Width(), maxWidth), std::min(Bounds().Height(), maxHeight));
	CenterOnScreen();
}


SnakeSettingsWindow::~SnakeSettingsWindow()
{
#ifdef __VOS__
	// (before ~BWindow() deletes the menu fields, and with them their filters)
	SnakeMenuFieldFix::Release(this);
#endif
	delete fSavePanel;
	delete fOpenPanel;
}


void
SnakeSettingsWindow::_Tell(const char* text)
{
	BAlert* alert = new BAlert("", text, B_TRANSLATE("OK"));
	alert->Go(NULL);
}


bool
SnakeSettingsWindow::QuitRequested()
{
	fWallpaper->Save();
	TrackerSettings().SaveSettings(false);
	sWindow = NULL;
	return true;
}


void
SnakeSettingsWindow::WindowActivated(bool active)
{
	if (active && fWallpaper != NULL)
		fWallpaper->Refresh();
	// (a theme installed or chosen meanwhile: "Get themes", or hDesktop)
	if (active && fCore != NULL)
		fCore->RefreshIconThemes();
}


void
SnakeSettingsWindow::WorkspaceActivated(int32 workspace, bool active)
{
	if (active && fWallpaper != NULL)
		fWallpaper->Refresh();
}


void
SnakeSettingsWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kSettingsContentsModified:
			// (the core settings apply as they are changed; kept at once)
			TrackerSettings().SaveSettings(false);
			break;

		case kMsgDefaults:
			fCore->SetDefaults();
			fCore->ShowCurrentSettings();
			TrackerSettings().SaveSettings(false);
			break;

		case kMsgBackUp:
		{
			if (fSavePanel == NULL) {
				BMessenger self(this);
				BMessage chosen(kMsgBackUpTo);
				fSavePanel = new BFilePanel(B_SAVE_PANEL, &self, NULL, 0, false, &chosen);
				fSavePanel->Window()->SetTitle(B_TRANSLATE("Back up SnakeTracker's settings"));
			}
			char name[80];
			const time_t now = time(NULL);
			strftime(name, sizeof(name), "SnakeTracker settings %Y-%m-%d.snakebackup", localtime(&now));
			fSavePanel->SetSaveText(name);
			fSavePanel->Show();
			break;
		}

		case kMsgBackUpTo:
		{
			entry_ref folder;
			const char* name;
			if (message->FindRef("directory", &folder) != B_OK || message->FindString("name", &name) != B_OK)
				break;
			// what the tabs show is written first
			fWallpaper->Save();
			TrackerSettings().SaveSettings(false);
			BPath path(&folder);
			status_t result = path.InitCheck();
			if (result == B_OK)
				result = path.Append(name);
			if (result == B_OK)
				result = SnakeBackup::Save(path.Path());
			BString text;
			if (result == B_OK) {
				text.SetToFormat(B_TRANSLATE("The settings and chosen icons were saved in \"%s\".\n\nKeys you entered "
					"for online wallpaper sources are in the file too."), path.Path());
			} else
				text.SetToFormat(B_TRANSLATE("The backup could not be saved: %s"), strerror(result));
			_Tell(text.String());
			break;
		}

		case kMsgRestore:
		{
			if (fOpenPanel == NULL) {
				BMessenger self(this);
				BMessage chosen(kMsgRestoreFrom);
				fOpenPanel = new BFilePanel(B_OPEN_PANEL, &self, NULL, B_FILE_NODE, false, &chosen);
				fOpenPanel->Window()->SetTitle(B_TRANSLATE("Restore SnakeTracker's settings"));
			}
			fOpenPanel->Show();
			break;
		}

		case kMsgRestoreFrom:
		{
			entry_ref ref;
			if (message->FindRef("refs", &ref) != B_OK)
				break;
			BPath path(&ref);
			BMessage backup;
			if (path.InitCheck() != B_OK || SnakeBackup::Load(path.Path(), &backup) != B_OK) {
				_Tell(B_TRANSLATE("That file is not a backup of SnakeTracker's settings."));
				break;
			}
			BAlert* alert = new BAlert("", B_TRANSLATE("Replace the SnakeTracker settings and chosen icons with those of "
				"this backup?\n\nThe present ones are kept first, in config/settings/Tracker/"
				"SnakeBeforeRestore.snakebackup. Tracker and the Deskbar restart, and open Tracker windows close."),
				B_TRANSLATE("Cancel"), B_TRANSLATE("Restore"), NULL, B_WIDTH_AS_USUAL, B_WARNING_ALERT);
			alert->SetShortcut(0, B_ESCAPE);
			BMessage* answer = new BMessage(kMsgRestoreConfirmed);
			answer->AddString("path", path.Path());
			alert->Go(new BInvoker(answer, BMessenger(this)));
			break;
		}

		case kMsgRestoreConfirmed:
		{
			const char* path;
			if (message->GetInt32("which", 0) != 1 || message->FindString("path", &path) != B_OK)
				break;
			// (the server does it, as this program is stopped for it)
			BMessage request(kServerRestore);
			request.AddString("path", path);
			if (BMessenger(kServerSignature).SendMessage(&request, static_cast<BHandler*>(NULL), 2000000) != B_OK) {
				_Tell(B_TRANSLATE("The SnakeTracker server is not running, so the backup could not be restored. Restart the "
					"computer and try again."));
			}
			break;
		}

		case kMsgRevert:
			fCore->Revert();
			fCore->ShowCurrentSettings();
			TrackerSettings().SaveSettings(false);
			break;

		default:
		{
			// What the controls of a tab send has no target of its own, so it comes here, and goes on to the view of the tab
			// that is shown. (A message that view does not know goes up its chain of handlers, and ends up here again: it is
			// passed on only once, and only messages that are the tabs' own are.)
			static bool passing = false;
			const uint32 family = message->what >> 24;
			const bool tabs = family == 'w' || family == 'h' || message->what == B_REFS_RECEIVED
				|| message->what == B_SIMPLE_DATA;
			BView* tab = fTabs != NULL && fTabs->Selection() >= 0 && fTabs->Selection() < 5
				? fPages[fTabs->Selection()] : NULL;
			if (tab != NULL && tabs && !passing) {
				passing = true;
				tab->MessageReceived(message);
				passing = false;
			} else
				BWindow::MessageReceived(message);
			break;
		}
	}
}

}	// namespace BPrivate
