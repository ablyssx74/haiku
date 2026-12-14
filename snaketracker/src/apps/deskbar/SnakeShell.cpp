// SnakeShell: the shell themes (QNX, XP style, 11 style) in SnakeTracker's Deskbar. The theme code is hDesktop's (shell/, one source);
// this file gives it a host (SnakeShellHost.h) and starts and stops it as ~/config/settings/snaketracker_shell asks. When hDesktop is
// running it has its own taskbar and this one stays away.
// (64-bit only: the theme code needs C++17.)
#if __GNUC__ >= 4

#define SHELL_NAME "SnakeTracker"
#ifdef HD_VITRUVIAN
#define SHELL_APP_PATH "/system/Tracker"
#else
#define SHELL_APP_PATH "/boot/system/apps/SnakeTracker/Tracker"
#endif
#include <Alert.h>
#include <strings.h>
#include <unistd.h>
#include <Region.h>
#include <functional>
#include <algorithm>
#include <AppKit.h>
#include <AppMisc.h>
#include <AppServerLink.h>
#include <atomic> // gDirectCaptureVerified and friends -- see their own comment
#include <Autolock.h>
#include <Bitmap.h>
#include <Button.h>
#include <CheckBox.h>
#include <ControlLook.h>
#include <cmath>
#include <csetjmp> // sigsetjmp/siglongjmp -- SetupDirectCaptureIfNeeded()'s SIGSEGV/SIGBUS safety net
#include <cstdint> // uintptr_t -- FastFramebufferCopy()'s own alignment check
#include <cstdio>
#include <fstream>
#include <sstream>
#include <image.h>
#include <FilePanel.h>
#include <set>
#include <cstdlib>
#include <cstdarg>
#include <cstring>
#include <ctime>
#include <curl/curl.h>
#include <DirectWindow.h> // BDirectWindow -- see SetupDirectCaptureIfNeeded()
#include <Deskbar.h>
#include <Directory.h>
#include <SymLink.h>
#include <Entry.h>
#include <File.h>
#include <AppFileInfo.h>
#include <FindDirectory.h>
#include <KernelExport.h>
#include <Font.h>
#include <fs_attr.h>
#include <DecoratorPrivate.h>
#include <memory>
#include <pwd.h>
#include <GradientLinear.h>
#include <IconUtils.h>
#include <InterfaceDefs.h>
#include <InterfaceKit.h>
#include <iostream>
#include <Locker.h>
#include <map>
#ifndef HD_VITRUVIAN
#include <MediaNode.h>
#include <MediaRoster.h>
#endif
#include <MessageRunner.h>
#include <MenuItem.h>
#include <Message.h>
#include <MessageFilter.h>
#include <Mime.h> // create_app_meta_mime() -- the tray helper
#include <Messenger.h>
#include <MenuField.h>
#include <Node.h>
#include <NodeInfo.h>
#include <NodeMonitor.h>
#include <Notification.h>
#include <OS.h>
#ifndef HD_VITRUVIAN
#include <ParameterWeb.h>
#endif
#include <Path.h>
#include <Picture.h> // BPicture -- TitleListPreviewView's own round-rect clip
#include <PopUpMenu.h>
#include <Rect.h>
#include <Roster.h>
#include <Screen.h>
#include <ScrollView.h>
#include <signal.h> // sigaction/raise -- SetupDirectCaptureIfNeeded()'s SIGSEGV/SIGBUS safety net
#include <dlfcn.h>
#include <set>
#include <Shape.h>
#include <stdio.h>
#include <sys/stat.h>
#include <stdlib.h>
#include <Volume.h>
#include <VolumeRoster.h>
#include <WindowInfo.h>
#include <InterfacePrivate.h>
#include "SnakeShellHost.h"
#include <Dragger.h>
#include <Picture.h>
#include "shell/shell_apps.h"
#include "shell/shell_windows.h"
#include "shell/shell_icons.h"
#include "shell/shell_media.h"
#include "shell/shell_tray.h"
#include "shell/shell_widgets.h"
#include "shell/qnx_theme.h"
#include "shell/xp_theme.h"
#include "shell/eleven_theme.h"
#include "shell/ocean_theme.h"
#include "shell/shell_decorator.h"
#include "SnakeMaximize.h"

#include "SnakeShell.h"

static const char* const kHDesktopSignature = "application/x-vnd.hdesktop";

static volatile bool sQuit = false;
static thread_id sThread = -1;
static bool sShowing = false;       // this Deskbar has a theme's taskbar up
static int32 sShownTheme = -1;
static BRect sShownScreen;		// the monitor its bars were made for
static time_t sSettingsChange = 0;
static int32 sRound = 0;
static BString sWallpaperSeen;
static int32 sDecoratorTheme = -1;		// the theme whose window frames were last asked for (-1: none yet)
static bigtime_t sDecoratorChecked = 0;

static time_t
SettingsChange()
{
	BPath path;
	struct stat st;
	if (!ShellSettingsPath(path, "snaketracker_shell") || stat(path.Path(), &st) != 0)
		return 0;
	return st.st_mtime;
}


// #pragma mark - the tray's pictures

// The Deskbar's own tray is in this program: each of its items draws itself into a picture (its own Draw(), recorded), which is
// played onto a black and onto a white ground: how much the two differ at a pixel says how see-through the item is there. What
// hDesktop's tray helper does from inside the Deskbar, here without the detour. (SnakeShellTrayView: BarApp.cpp)
BView* SnakeShellTrayView();

static bool
PlayOn(BBitmap& bitmap, BPicture* picture, BRect bounds, uint8 ground)
{
	if (bitmap.InitCheck() != B_OK)
		return false;
	uint8* bits = (uint8*)bitmap.Bits();
	memset(bits, ground, bitmap.BitsLength());
	for (int32 i = 3; i < (int32)bitmap.BitsLength(); i += 4)
		bits[i] = 255;
	BView* canvas = new BView(bitmap.Bounds(), "canvas", B_FOLLOW_NONE, B_WILL_DRAW);
	if (!bitmap.Lock()) {
		delete canvas;
		return false;
	}
	bitmap.AddChild(canvas);
	canvas->SetViewColor(B_TRANSPARENT_COLOR);
	canvas->SetOrigin(-bounds.left, -bounds.top);
	canvas->DrawPicture(picture, B_ORIGIN);
	canvas->Sync();
	bitmap.Unlock();
	return true;
}


static int32
ColourOf(rgb_color colour)
{
	return ((int32)colour.red << 16) | ((int32)colour.green << 8) | colour.blue;
}


static bool
CaptureItem(BView* tray, BView* view, LiveTrayPicture& out)
{
	const BRect bounds = view->Bounds();
	const int32 width = (int32)bounds.Width() + 1;
	const int32 height = (int32)bounds.Height() + 1;
	if (width < 2 || height < 2 || width > 256 || height > 64)
		return false;
	BPicture picture;
	view->PushState();
	view->BeginPicture(&picture);
	view->Draw(bounds);
	BPicture* recorded = view->EndPicture();
	view->PopState();
	if (recorded == NULL)
		return false;
	BBitmap black(BRect(0, 0, width - 1, height - 1), B_BITMAP_ACCEPTS_VIEWS, B_RGBA32);
	BBitmap white(BRect(0, 0, width - 1, height - 1), B_BITMAP_ACCEPTS_VIEWS, B_RGBA32);
	const bool played = PlayOn(black, recorded, bounds, 0) && PlayOn(white, recorded, bounds, 255);
	if (played) {
		out.width = width;
		out.height = height;
		out.pixels.assign((size_t)width * height, 0);
		for (int32 y = 0; y < height; y++) {
			const uint8* b = (const uint8*)black.Bits() + y * black.BytesPerRow();
			const uint8* w = (const uint8*)white.Bits() + y * white.BytesPerRow();
			uint8* row = (uint8*)&out.pixels[(size_t)y * width];
			for (int32 x = 0; x < width; x++, b += 4, w += 4, row += 4) {
				int alpha = 255 - ((w[0] - b[0]) + (w[1] - b[1]) + (w[2] - b[2])) / 3;
				if (alpha > 255)
					alpha = 255;
				if (alpha < 3)
					alpha = 0;
				for (int c = 0; c < 3; c++) {
					const int value = alpha == 0 ? 0 : (b[c] * 255 + alpha / 2) / alpha;
					row[c] = value > 255 ? 255 : value;
				}
				row[3] = alpha;
			}
		}
	}
	// (recorded is the picture above, not a new one: nothing to delete)
	if (played) {
		// an item that paints the tray's colour behind itself would be a box on the taskbar: that colour becomes see-through
		const int32 backs[3] = { ColourOf(tray->ViewColor()), ColourOf(view->ViewColor()), ColourOf(view->LowColor()) };
		RemoveTrayBackground(out, backs, 3);
	}
	return played;
}


static void
CaptureTray()
{
	BView* tray = SnakeShellTrayView();
	if (tray == NULL || tray->Window() == NULL)
		return;
	const std::vector<std::pair<int32, std::string> > items = AllDeskbarItems();
	std::map<std::string, LiveTrayPicture> pictures;
	BWindow* window = tray->Window();
	if (window->LockWithTimeout(300000) != B_OK)
		return;
	for (size_t i = 0; i < items.size(); i++) {
		const std::string& name = items[i].second;
		if (TrayItemIsLeftOut(name) || IsEyesItem(name))
			continue;
		for (int32 k = 0; k < tray->CountChildren(); k++) {
			BView* child = tray->ChildAt(k);
			if (child->Name() == NULL || name != child->Name() || dynamic_cast<BDragger*>(child) != NULL
				|| child->IsHidden(child))
				continue;
			LiveTrayPicture picture;
			if (CaptureItem(tray, child, picture))
				pictures[name] = picture;
			break;
		}
	}
	window->Unlock();
	BAutolock lock(gLiveTrayLock);
	gLiveTrayPictures.swap(pictures);
}



// The helper that fetches the window frames (SnakeTrackerDecorHelper) lies beside the Deskbar's own file.
static bool
FindDecorHelper(entry_ref& ref)
{
	image_info info;
	int32 cookie = 0;
	while (get_next_image_info(B_CURRENT_TEAM, &cookie, &info) == B_OK) {
		if (info.type != B_APP_IMAGE)
			continue;
		BPath path(info.name);
		if (path.GetParent(&path) != B_OK || path.Append(HDESKTOP_DECOR_HELPER_NAME) != B_OK)
			return false;
		BEntry entry(path.Path(), true);
		return entry.Exists() && entry.GetRef(&ref) == B_OK;
	}
	return false;
}


static void
StartDecorHelper(int32 theme)
{
	const team_id running = be_roster->TeamFor(HDESKTOP_DECOR_HELPER_SIGNATURE);
	if (running >= 0) {
		be_roster->ActivateApp(running);
		return;
	}
	entry_ref ref;
	const char* arguments[] = { ThemeDecoratorName(theme) };
	if (!FindDecorHelper(ref) || be_roster->Launch(&ref, 1, arguments) != B_OK) {
		BAlert* alert = new BAlert("SnakeTracker", "The program that fetches the window frames could not be started. Install "
			"xfwm_decorators from its releases on GitHub instead.", "OK", NULL, NULL, B_WIDTH_AS_USUAL, B_WARNING_ALERT);
		alert->Go(NULL);
	}
}


// "Download it from the releases on GitHub? Its checksum is checked, and it is installed only when you say so."
static int32
OfferDecorators(void* data)
{
#ifdef HD_VITRUVIAN
	return 0;	// (the window frames are the xfwm-themes-vitruvian package)
#endif
	const int32 theme = (int32)(addr_t)data;
	if (be_roster->IsRunning(HDESKTOP_DECOR_HELPER_SIGNATURE)) {
		StartDecorHelper(theme);
		return 0;
	}
	BString text;
	text.SetToFormat("This theme has window frames to match, in the xfwm_decorators package (%s or newer), which "
		"is not installed.\n\nDownload it from the releases on GitHub? Its checksum is checked, and it is "
		"installed only when you say so.", IsQnxTheme(theme) ? "1.0.17" : "1.0.18");
	BAlert* alert = new BAlert("window frames", text.String(), "Not now", "Download", NULL, B_WIDTH_AS_USUAL,
		B_INFO_ALERT);
	alert->SetShortcut(0, B_ESCAPE);
	if (alert->Go() == 1)
		StartDecorHelper(theme);
	return 0;
}


// The window frames that go with the theme: put in use when the theme is changed (the one in use before comes back with the
// default theme), and light or dark with the theme after that. The first look at the theme only notes it: a start with a theme
// already chosen finds its frames in use. (hDesktop does the same when it has the themes.)
static void
FollowDecorator()
{
	if (sDecoratorTheme < 0) {
		sDecoratorTheme = gTheme;
		return;
	}
	if (sDecoratorTheme != gTheme) {
		sDecoratorTheme = gTheme;
		SwitchWindowDecorator(gTheme);
		SaveConfiguration();		// (the decorator that was in use is kept in the settings)
		if (IsShellTheme(gTheme) && !ThemeDecoratorsInstalled(gTheme)) {
			// the window frames that go with the theme are not there: offered, as hDesktop offers them (on a thread of its own:
			// the answer is waited for)
			const thread_id offer = spawn_thread(OfferDecorators, "snake decorators", B_NORMAL_PRIORITY,
				(void*)(addr_t)gTheme);
			if (offer >= 0)
				resume_thread(offer);
		}
		return;
	}
	if (system_time() - sDecoratorChecked > 2000000) {
		sDecoratorChecked = system_time();
		MatchWindowDecorator(gTheme);
	}
}


// The Deskbar's items, kept by the shell thread: the taskbar's own window asks for them as it draws, and a window of the
// Deskbar's own program that asks the Deskbar waits for it for ever once it is quitting.
static BLocker sItemsLock("snake items");
static std::vector<std::pair<int32, std::string> > sItems;

static bool
CachedItems(std::vector<std::pair<int32, std::string> >& items)
{
	BAutolock lock(sItemsLock);
	items = sItems;
	return true;
}


static void
RefreshItems()
{
	const std::vector<std::pair<int32, std::string> > items = QueryDeskbarItems();
	BAutolock lock(sItemsLock);
	sItems = items;
}

static BLocker sShowLock("snake shell");

// The mouse buttons held now (the maximized windows are left alone while one is: the window may be dragged or resized). Asked of
// the taskbar's own window.
static uint32
MouseButtons()
{
	BWindow* window = qnx::gTaskbar;
	if (window == NULL || window->LockWithTimeout(30000) != B_OK)
		return 0;
	uint32 buttons = 0;
	BView* view = window->ChildAt(0);
	if (view != NULL) {
		BPoint where;
		view->GetMouse(&where, &buttons, false);
	}
	window->Unlock();
	return buttons;
}


// Often, so that a maximized window shows at its full height for as short a moment as can be.
static thread_id sMaximizeThread = -1;

static int32
MaximizeThread(void*)
{
	while (!sQuit) {
		snooze(30000);
		if (sShowing && !sQuit)
			KeepMaximizedWindowsClear(MouseButtons());
		else
			ForgetMaximizedWindows();
	}
	return 0;
}

static void
ShowTheme(bool show)
{
	BAutolock lock(sShowLock);
	if (show && !sShowing) {
		QnxThemeStart();
		sShowing = qnx::gTaskbar != NULL;
		sShownTheme = gTheme;
		sShownScreen = PrimaryFrame();
	} else if (!show && sShowing) {
		QnxThemeStop();
		sShowing = false;
		sShownTheme = -1;
		// (the Deskbar the theme had hidden is shown again)
		ShellHostHideDeskbar(false);
		gQnxDeskbarHidden = false;	// (so that the next theme hides it again)
	}
}


static int32
ShellThread(void*)
{
	while (!sQuit) {
		snooze(250000);
		if (sQuit)
			break;
		const time_t changed = SettingsChange();
		if (changed != sSettingsChange) {
			sSettingsChange = changed;
			LoadShellSettings();
		}
		const bool other = be_roster->IsRunning(kHDesktopSignature);
		if (!other)
			FollowDecorator();
		const bool wanted = gTheme != kThemeDefault && !other;
		// (a theme that was changed: the old one comes down first)
		if (sShowing && (!wanted || sShownTheme != gTheme || sShownScreen != PrimaryFrame()))
			ShowTheme(false);
		if (wanted && !sShowing)
			ShowTheme(true);
		if (sShowing) {
			UpdateDeskbarHiding();
			// the taskbar's ground and the selector's colour follow the wallpaper, when the theme says so
			const bool selector = TaskbarThemeHas(kThemeSelectorPlain), panel = TaskbarThemeHas(kThemeBarPlain);
			if (selector || panel)
				ShellFollowWallpaper(selector, panel, sWallpaperSeen);
			else
				sWallpaperSeen = "";
			if (sRound % 4 == 0)
				RefreshItems();		// (once a second)
			if (++sRound % 2 == 0)
				CaptureTray();	// (twice a second)
		}
		else if (gQnxDeskbar.location >= 0 && !other)
			QnxPutDeskbarBack();
	}
	return 0;
}


void
SnakeShellStart()
{
	if (sThread >= 0)
		return;
	gDeskbarItemsFromHost = CachedItems;
	LoadShellSettings();
	sSettingsChange = SettingsChange();
	sThread = spawn_thread(ShellThread, "snake shell", B_LOW_PRIORITY, NULL);
	if (sThread >= 0)
		resume_thread(sThread);
	sMaximizeThread = spawn_thread(MaximizeThread, "snake maximize", B_LOW_PRIORITY, NULL);
	if (sMaximizeThread >= 0)
		resume_thread(sMaximizeThread);
}


void
SnakeShellStop()
{
	if (sThread < 0)
		return;
	// (called from the Deskbar's own thread: nothing here waits for the shell thread or for a window, whose thread may be
	// waiting for this one; the windows are told to close and do it in their own time, and the program ends)
	sQuit = true;
	sThread = -1;
	sShowing = false;
	sShownTheme = -1;
	qnx::gEdgeWindowsMayQuit = true;
	if (qnx::gShelf != NULL)
		BMessenger(qnx::gShelf).SendMessage(B_QUIT_REQUESTED);
	if (qnx::gTaskbar != NULL)
		BMessenger(qnx::gTaskbar).SendMessage(B_QUIT_REQUESTED);
	ShellHostHideDeskbar(false);
}



// The icons the user gave programs in hDesktop ("Edit Icon"): its settings file keeps them under the program's signature or
// path (the keys of DockedApp::Key()). The Deskbar shows them too, and looks at the file now and then.
static BLocker sHdesktopIconLock("hdesktop app icons");
static std::map<std::string, std::vector<uint8> > sHdesktopIcons;
static BString sHdesktopIconStamp;
static int32 sHdesktopIconGeneration = 0;

static bool
HdesktopIconsStamp(BString* stamp)
{
	BPath path;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &path) != B_OK || path.Append("hdesktop_settings") != B_OK)
		return false;
	struct stat info;
	if (stat(path.Path(), &info) != 0) {
		*stamp = "none";
		return true;
	}
	stamp->SetToFormat("%lld.%lld", (long long)info.st_mtime, (long long)info.st_size);
	return true;
}


// Reads the file again when it has changed; true when what it gives is different now.
bool
HdesktopAppIconsChanged()
{
	BAutolock lock(sHdesktopIconLock);
	BString stamp;
	if (!HdesktopIconsStamp(&stamp) || stamp == sHdesktopIconStamp)
		return false;
	const bool first = sHdesktopIconStamp.Length() == 0;
	sHdesktopIconStamp = stamp;
	std::map<std::string, std::vector<uint8> > now;
	BPath path;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &path) == B_OK && path.Append("hdesktop_settings") == B_OK) {
		BFile file(path.Path(), B_READ_ONLY);
		BMessage settings;
		if (file.InitCheck() == B_OK && settings.Unflatten(&file) == B_OK) {
			BMessage entry;
			for (int32 i = 0; settings.FindMessage("app_icon", i, &entry) == B_OK; i++) {
				const char* app = NULL;
				const void* data = NULL;
				ssize_t size = 0;
				if (entry.FindString("app", &app) != B_OK || entry.FindData("picture", B_RAW_TYPE, &data, &size) != B_OK
					|| size <= 0)
					continue;
				const uint8* bytes = (const uint8*)data;
				now[app] = std::vector<uint8>(bytes, bytes + size);
			}
		}
	}
	const bool different = now != sHdesktopIcons;
	sHdesktopIcons.swap(now);
	if (different)
		sHdesktopIconGeneration++;
	return different && !first;
}


// Draws the icon hDesktop gave the program into the bitmap (B_RGBA32, square); false: it gave none.
bool
HdesktopAppIcon(const char* signature, const char* path, BBitmap* icon)
{
	if (icon == NULL)
		return false;
	HdesktopAppIconsChanged();
	std::vector<uint8> data;
	{
		BAutolock lock(sHdesktopIconLock);
		if (sHdesktopIcons.empty())
			return false;
		std::map<std::string, std::vector<uint8> >::const_iterator found = sHdesktopIcons.end();
		if (signature != NULL && signature[0] != '\0')
			found = sHdesktopIcons.find(std::string("sig:") + signature);
		if (found == sHdesktopIcons.end() && path != NULL && path[0] != '\0')
			found = sHdesktopIcons.find("path:" + StableAppPath(path));
		if (found == sHdesktopIcons.end())
			return false;
		data = found->second;
	}
	const int size = icon->Bounds().IntegerWidth() + 1;
	BBitmap* picture = BitmapFromIconData(data, size);
	if (picture == NULL)
		return false;
	memcpy(icon->Bits(), picture->Bits(), std::min(icon->BitsLength(), picture->BitsLength()));
	delete picture;
	return true;
}

#endif	// __GNUC__ >= 4
