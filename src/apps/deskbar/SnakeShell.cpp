// SnakeShell: the shell themes (QNX, XP style, 11 style) in SnakeTracker's Deskbar. The theme code is hDesktop's (shell/, one source);
// this file gives it a host (SnakeShellHost.h) and starts and stops it as ~/config/settings/snaketracker_shell asks. When hDesktop is
// running it has its own taskbar and this one stays away.
// (64-bit only: the theme code needs C++17.)
#if __GNUC__ >= 4

#define SHELL_NAME "SnakeTracker"
#define SHELL_APP_PATH "/boot/system/apps/SnakeTracker/Tracker"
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
#include <MediaNode.h>
#include <MediaRoster.h>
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
#include <ParameterWeb.h>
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

#include "SnakeShell.h"

static const char* const kHDesktopSignature = "application/x-vnd.hdesktop";

static volatile bool sQuit = false;
static thread_id sThread = -1;
static bool sShowing = false;       // this Deskbar has a theme's taskbar up
static int32 sShownTheme = -1;
static time_t sSettingsChange = 0;
static int32 sRound = 0;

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



static BLocker sShowLock("snake shell");

static void
ShowTheme(bool show)
{
	BAutolock lock(sShowLock);
	if (show && !sShowing) {
		QnxThemeStart();
		sShowing = qnx::gTaskbar != NULL;
		sShownTheme = gTheme;
	} else if (!show && sShowing) {
		QnxThemeStop();
		sShowing = false;
		sShownTheme = -1;
		// (the Deskbar the theme had hidden is shown again)
		ShellHostHideDeskbar(false);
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
		const bool wanted = gTheme != kThemeDefault && !other;
		// (a theme that was changed: the old one comes down first)
		if (sShowing && (!wanted || sShownTheme != gTheme))
			ShowTheme(false);
		if (wanted && !sShowing)
			ShowTheme(true);
		if (sShowing) {
			UpdateDeskbarHiding();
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
	LoadShellSettings();
	sSettingsChange = SettingsChange();
	sThread = spawn_thread(ShellThread, "snake shell", B_LOW_PRIORITY, NULL);
	if (sThread >= 0)
		resume_thread(sThread);
}


void
SnakeShellStop()
{
	if (sThread < 0)
		return;
	// (called from the Deskbar's own thread, which the shell thread's calls to the Deskbar may be waiting for: nothing here
	// waits for that thread or asks the Deskbar anything; the windows go with the program)
	sQuit = true;
	sThread = -1;
	ShowTheme(false);
	ShellHostHideDeskbar(false);
}

#endif	// __GNUC__ >= 4
