// Maximized windows stop at the theme's bars (hDesktop's KeepMaximizedWindowsClear, here for a theme in the Deskbar).
// A maximized window stops at the Deskbar because the program asks where the Deskbar is; there is nothing it asks about the theme's
// taskbar (hidden Deskbar) or the QNX shelf. So the windows are looked at, and one that has just been made as tall as the screen,
// over the bars, is given a frame that ends at them (through the window's own scripting). Zoomed once more, which would take it to
// the full height again, it goes back to the size it had before, as it would have.
// Included by SnakeShell.cpp (64-bit only).

struct ClearedWindow {
    BRect seen;        // as last looked at
    BRect normal;      // as it was before it was last maximized
    BRect full;        // the maximized frame that was shortened ...
    BRect cleared;     // ... and what it was given instead
    bigtime_t changed = 0;   // when it got the frame last seen
    bool settled = false;    // it has held that frame, and it is noted
};

struct ClearRequest {
    team_id team;
    BRect from, to;
};

static int32 ClearWindowThread(void* data) {
    ClearRequest* request = static_cast<ClearRequest*>(data);
    BMessenger program(nullptr, request->team);
    BMessage count(B_COUNT_PROPERTIES), counted;
    count.AddSpecifier("Window");
    int32 windows = 0;
    if (program.SendMessage(&count, &counted, 1000000, 1000000) == B_OK && counted.FindInt32("result", &windows) == B_OK) {
        for (int32 i = 0; i < windows; ++i) {
            BMessage ask(B_GET_PROPERTY), answer;
            ask.AddSpecifier("Frame");
            ask.AddSpecifier("Window", i);
            BRect frame;
            if (program.SendMessage(&ask, &answer, 500000, 500000) != B_OK || answer.FindRect("result", &frame) != B_OK)
                continue;
            if (fabsf(frame.left - request->from.left) > 1.0f || fabsf(frame.top - request->from.top) > 1.0f
                || fabsf(frame.right - request->from.right) > 1.0f || fabsf(frame.bottom - request->from.bottom) > 1.0f)
                continue;
            BMessage set(B_SET_PROPERTY), done;
            set.AddSpecifier("Frame");
            set.AddSpecifier("Window", i);
            set.AddRect("data", request->to);
            program.SendMessage(&set, &done, 500000, 500000);
            break;
        }
    }
    delete request;
    return 0;
}

// The part of the screen the theme's bars leave free for a maximized window: all of it, but for the theme's taskbar (and the
// QNX themes' shelf).
static BRect FreeScreenArea() {
    BRect area = PrimaryFrame();
    if (IsQnxTheme(gTheme)) {
        area.bottom -= kQnxBarHeight;
        area.right -= kQnxShelfWidth;
    } else if (IsXpTheme(gTheme) || IsElevenTheme(gTheme)) {
        area.bottom -= IsXpTheme(gTheme) ? kXpBarHeight : kElevenBarHeight;
    }
    return area;
}

// How far the decorator in use draws round a window of that look: its title and borders, from the window's own frame. (Taken
// from a window of hDesktop's own that is never shown: what the system tells about other programs' windows is not exact.)
static bool DecoratorMargins(window_look look, float tabHeight, float& left, float& top, float& right, float& bottom) {
    BWindow* probe = new BWindow(BRect(100, 100, 400, 300), "decorator probe", look, B_NORMAL_WINDOW_FEEL,
        B_ASYNCHRONOUS_CONTROLS);
    const BRect frame = probe->Frame(), all = probe->DecoratorFrame();
    if (probe->Lock()) probe->Quit();
    left = frame.left - all.left;
    top = frame.top - all.top;
    right = all.right - frame.right;
    bottom = all.bottom - frame.bottom;
    // An xfwm theme's title bar is all there is above the window, a pixel more than the tab the system tells of; the
    // system counts a border above that tab as well, which is not there and left a gap at the top.
    BString decorator;
    if (BPrivate::get_decorator(decorator) && decorator.FindFirst("Xfwm") >= 0 && tabHeight > 0) top = tabHeight + 1.0f;
    // (nothing sensible told: the old way then)
    return all.IsValid() && left >= 0 && right >= 0 && bottom >= 0 && top > 0 && top < 100 && left < 40 && bottom < 40;
}

static std::map<int32, ClearedWindow> sKnownWindows;
static void ForgetMaximizedWindows() { sKnownWindows.clear(); }

static void KeepMaximizedWindowsClear(uint32 mouseButtons) {
    std::map<int32, ClearedWindow>& known = sKnownWindows;
    static bigtime_t last = 0;
    const bool neutrino = IsQnxTheme(gTheme), bottomBar = IsXpTheme(gTheme) || IsElevenTheme(gTheme);
    if (!neutrino && !bottomBar) {
        known.clear();
        return;
    }
    // (never while a button is held: the window may be being dragged or resized)
    // (often, so that a maximized window shows at its full height for as short a moment as can be)
    if (mouseButtons != 0 || system_time() - last < 30000) return;
    last = system_time();
    const BRect screen = PrimaryFrame();
    // the dock at rest, with its margin, and a little room; the QNX theme: its taskbar, and its shelf on the right
    const float taken = neutrino ? kQnxBarHeight + 2.0f : (IsXpTheme(gTheme) ? kXpBarHeight : kElevenBarHeight) + 2.0f;
    const float rightEdge = neutrino ? screen.right - kQnxShelfWidth - 1.0f : screen.right;
    const bool atTop = false;
    const int32 workspace = current_workspace();
    int32* tokens = nullptr;
    int32 count = 0;
    BPrivate::get_window_order(workspace, &tokens, &count);
    const team_id own = be_app->Team();      // (the Deskbar's windows, the taskbar and the shelf, are left alone)
    for (int32 i = 0; tokens != nullptr && i < count; ++i) {
        client_window_info* info = get_window_info(tokens[i]);
        if (info == nullptr) continue;
        if (info->team != own && info->feel == B_NORMAL_WINDOW_FEEL && !info->is_mini && info->show_hide_level <= 0
            && (info->flags & (B_NOT_RESIZABLE | B_NOT_V_RESIZABLE)) == 0) {
            const BRect frame(info->window_left, info->window_top, info->window_right, info->window_bottom);
            // (a window on the other monitor is not under the bars; one that spans both is only shortened, not moved)
            const bool spans = frame.Width() > screen.Width() + 8.0f;
            const float middle = (frame.left + frame.right) / 2.0f;
            if (!spans && (middle < screen.left || middle > screen.right)) {
                free(info);
                continue;
            }
            ClearedWindow& window = known[tokens[i]];
            const bool moved = frame != window.seen;
            if (moved) {
                window.seen = frame;
                window.changed = system_time();
                window.settled = false;
            }
            // A maximized window is seen to at once. Any other frame counts as the window's own only once it has held it a
            // moment: a program may move and resize itself in two steps on the way to its full size.
            if (moved || (!window.settled && system_time() - window.changed > 200000)) {
                const float border = std::max(0.0f, info->border_size);
                const float above = info->tab_height + border;
                // as tall as the screen allows, and over the dock (but not a full-screen window, which has no border or tab
                // and covers all of it)
                const bool fullScreen = frame.left <= screen.left && frame.top <= screen.top && frame.right >= screen.right
                    && frame.bottom >= screen.bottom;
                const bool overDock = atTop
                    ? frame.top - above < taken : frame.bottom + border > screen.bottom - taken;
                // (at the other end it reaches the edge of the screen, or the Deskbar there)
                const bool reaches = atTop
                    ? frame.bottom + border > screen.bottom * 0.9f : frame.top - above < screen.Height() * 0.1f;
                const bool tall = frame.Height() >= screen.Height() * 0.75f;
                if (!fullScreen && overDock && tall && reaches) {
                    if (!moved) { free(info); continue; }
                    window.settled = true;
                    if (window.cleared.IsValid() && window.full == frame && window.normal.IsValid()) {
                        // maximized again from the shortened size: that was the way back
                        ClearRequest* request = new ClearRequest{ info->team, frame, window.normal };
                        window.cleared = BRect();
                        const thread_id thread = spawn_thread(ClearWindowThread, "restore window", B_NORMAL_PRIORITY, request);
                        if (thread < 0 || resume_thread(thread) != B_OK) delete request;
                    } else {
                        BRect to = frame;
                        float left = 0, top = 0, right = 0, bottom = 0;
                        // a maximized window beside a theme's bars fills the room they leave, without a gap round it
                        // (a window with a title: titled and document windows are framed alike)
                        if ((neutrino || bottomBar) && !spans && frame.Width() >= screen.Width() * 0.8f && info->tab_height > 0
                            && DecoratorMargins(B_TITLED_WINDOW_LOOK, info->tab_height, left, top, right, bottom)) {
                            const BRect area = FreeScreenArea();
                            to.Set(area.left + left, area.top + top, area.right - right, area.bottom - bottom);
                        } else {
                            if (atTop) to.top = std::ceil(taken + above);
                            else to.bottom = std::floor(std::min(to.bottom, screen.bottom - taken - border));
                            if (!spans) to.right = std::min(to.right, std::floor(rightEdge - border));
                        }
                        if (to.Height() > 100.0f && to != frame) {
                            window.full = frame;
                            window.cleared = to;
                            ClearRequest* request = new ClearRequest{ info->team, frame, to };
                            const thread_id thread = spawn_thread(ClearWindowThread, "clear window", B_NORMAL_PRIORITY, request);
                            if (thread < 0 || resume_thread(thread) != B_OK) delete request;
                        }
                    }
                } else if (!moved) {
                    window.settled = true;
                    if (frame != window.cleared) {
                        window.normal = frame;
                        window.cleared = BRect();
                    }
                }
            }
        }
        free(info);
    }
    free(tokens);
}
