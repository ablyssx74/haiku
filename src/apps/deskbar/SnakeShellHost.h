// What the shell themes' headers (shell/) ask of the program that includes them, as SnakeTracker's Deskbar gives it. The same
// names hDesktop has in hdesktop.cpp (see shell/shell_host.h). Where the Deskbar has no counterpart yet, the name is there but
// does nothing: a mark "(not yet)" says so.
#ifndef SNAKE_SHELL_HOST_H
#define SNAKE_SHELL_HOST_H

#include <Alert.h>
#include <Autolock.h>
#include <Bitmap.h>
#include <Locker.h>
#include <Menu.h>
#include <MenuItem.h>
#include <PopUpMenu.h>
#include <Window.h>

#include <atomic>
#include <unistd.h>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

#include <File.h>
#include <FindDirectory.h>
#include <Path.h>

#include "shell/shell_types.h"
#include "shell/shell_apps.h"
#include "shell/shell_settings.h"

// where the bar is (the Deskbar's own location is read by the host when it starts the theme)
enum { kDockLocationBottom = 0, kDockLocationTop = 1 };
static int32 gDockLocation = kDockLocationBottom;

#include "shell/shell_tray.h"      // (it needs gDockLocation, above, and gives LiveTrayPicture)

// The program's own things for the themes
static bool gProcessControllerMissing = false;               // the system's CPU graph could not be loaded
static rgb_color gWallpaperAccent = { 70, 110, 200, 255 };   // the wallpaper's colour (SnakeTracker knows it)
static bool gHaveWallpaperAccent = false;
#ifndef B_TRANSPARENT_WINDOW
#define B_TRANSPARENT_WINDOW 0x80000000   // RenkuOS only; on Haiku the flag does not exist (and the compositor path never runs)
#endif
static bool gCompositor = false;                             // the desktop is composited: popups can be see-through
static inline uint32 hdTransparentPopupFlag() { return gCompositor ? (uint32)B_TRANSPARENT_WINDOW : 0u; }

// The themes' settings are SnakeTracker's own file, ~/config/settings/snaketracker_shell, with the keys hDesktop's file has for
// them (shell/shell_settings.h). hDesktop's file is not written from here (it saves its own whole, with its dock's settings),
// but a first start without one takes the themes' settings over from it: the same theme, favourites and docked programs.
static bool ShellSettingsPath(BPath& path, const char* name) {
    return find_directory(B_USER_SETTINGS_DIRECTORY, &path) == B_OK && path.Append(name) == B_OK;
}
static void LoadShellSettings() {
    BPath path;
    BMessage settings;
    bool got = false;
    if (ShellSettingsPath(path, "snaketracker_shell")) {
        BFile file(path.Path(), B_READ_ONLY);
        got = file.InitCheck() == B_OK && settings.Unflatten(&file) == B_OK;
    }
    if (!got && ShellSettingsPath(path, "hdesktop_settings")) {
        BFile file(path.Path(), B_READ_ONLY);
        got = file.InitCheck() == B_OK && settings.Unflatten(&file) == B_OK;
    }
    if (got) ShellLoadThemes(settings);
}
static void SaveConfiguration() {
    BPath path;
    if (!ShellSettingsPath(path, "snaketracker_shell")) return;
    BMessage settings;
    ShellSaveThemes(settings);
    BFile file(path.Path(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
    if (file.InitCheck() == B_OK) settings.Flatten(&file);
}
// The settings window of the themes: SnakeTracker's (not yet: opens its Themes tab)
static void OpenSettingsWindow() {}

// The pop-up menus of the themes are the system's
typedef BPopUpMenu PillPopupMenu;

// "Hide the Deskbar": here it is this program's own window, so it is hidden and shown in place (hDesktop moves a Deskbar that is
// another program's off to a corner). Nothing is moved, so nothing is left behind if the Deskbar ends.
#define SHELL_HOST_HIDES_DESKBAR 1
BWindow* SnakeShellBarWindow();     // (BarApp.cpp)
static bool ShellHostHideDeskbar(bool hide) {
    BWindow* window = SnakeShellBarWindow();
    if (window == nullptr || window->LockWithTimeout(300000) != B_OK) return false;
    if (hide) {
        if (!window->IsHidden()) window->Hide();
    } else {
        while (window->IsHidden()) window->Show();
    }
    window->Unlock();
    return true;
}

// A request to the shell's own loop (what hDesktop sends as an event of its main loop): a pin or an unpin of a program, or
// another icon for one. Done here at once, and kept in the settings file.
struct SDL_Event { struct { int32 code; void* data1; } user; uint32 type; };
static const uint32 SDL_EVENT_WALLPAPER_CHANGED = 'wpch';
static inline void SDL_zero(SDL_Event& event) { memset(&event, 0, sizeof(event)); }
static void ApplyDockRequest(DockRequest* request) {
    if (request == nullptr) return;
    if (!request->iconKey.empty()) {
        SetAppIcon(request->iconKey, request->icon);
    } else if (!request->separator.empty()) {
        // (the dock's separators: the Deskbar has none)
    } else if (request->add) {
        AddDockedApp(request->app);
        atomic_add(&gDockedChanges, 1);
    } else {
        BAutolock lock(gDockedLock);
        for (size_t i = 0; i < gDockedApps.size(); ++i) {
            if (gDockedApps[i].Key() != request->key) continue;
            if (!gDockedApps[i].wineIcon.empty()) unlink(gDockedApps[i].wineIcon.c_str());
            gDockedApps.erase(gDockedApps.begin() + i);
            break;
        }
        atomic_add(&gDockedChanges, 1);
    }
    delete request;
    SaveConfiguration();
}
static inline int SDL_PushEvent(SDL_Event* event) {
    if (event->type != SDL_EVENT_WALLPAPER_CHANGED || event->user.code != 5) return 0;
    ApplyDockRequest(static_cast<DockRequest*>(event->user.data1));
    return 1;
}

// The wallpaper behind the bar, for the styles that follow it (not yet: filled from the desktop's wallpaper)
struct DockBackdrop {
    std::vector<uint8> pixels, plain;
    int width = 0, height = 0;
    rgb_color mean = { 0, 0, 0, 255 };
};
static DockBackdrop gDockBackdrop;
static BLocker gDockBackdropLock("snake backdrop");
static volatile int32 gDockBackdropSerial = 0;

// The tray: the live pictures of the Deskbar's items (not yet: the Deskbar draws its own tray, and the pictures come from it)
static BLocker gLiveTrayLock("snake live tray");
static std::map<std::string, LiveTrayPicture> gLiveTrayPictures;
static bool IsEyesItem(const std::string& name) { return strcasestr(name.c_str(), "eyes") != nullptr; }
static bool TrayItemIsLeftOut(const std::string& name) {
    return strcasestr(name.c_str(), "ProcessController") != nullptr || strcasecmp(name.c_str(), "workspaces") == 0;
}

// The widgets of the taskbars that are the system's own (not yet)
struct HaikuGlDesktopEngine;
struct CpuMenuArgs {
    HaikuGlDesktopEngine* engine;
    int32 winX, winY, mouseX, mouseY;
    float currentDockH;
};
class AsyncCpuMenuRunner : public BWindow {
public:
    AsyncCpuMenuRunner(CpuMenuArgs* args) : BWindow(BRect(0, 0, 1, 1), "cpu", B_NO_BORDER_WINDOW_LOOK, B_NORMAL_WINDOW_FEEL, 0) { delete args; }
};
static float SystemWorkspacesBaseWidth() { return 60.0f; }
static float ProcessControllerBaseWidth() { return 40.0f; }
static float FittedProcessControllerWidth(float width, float) { return width; }
static BView* MakeSystemWorkspacesView(BRect) { return nullptr; }
static BView* MakeProcessControllerView(BRect) { return nullptr; }
class WorkspacePreviewWindow : public BWindow {
public:
    WorkspacePreviewWindow(BPoint) : BWindow(BRect(0, 0, 1, 1), "preview", B_NO_BORDER_WINDOW_LOOK, B_NORMAL_WINDOW_FEEL, 0) {}
};
static WorkspacePreviewWindow* gActiveWorkspacePreview = nullptr;
static void ReadWorkspaceContents(const BRect&, const BRect& = BRect()) {}
static void ApplyWorkspacePatches(BView*, const BRect&) {}

#endif
