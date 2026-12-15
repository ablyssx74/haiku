/*
 * See SnakeSelector.h. The selector is rasterised into a bitmap: rounded rectangles (every corner
 * with its own radius), the elbow bar and its fillets are unioned in a coverage map, and the light top
 * edge and dark bottom edge fall out of comparing the map with copies of itself shifted a pixel down
 * and up. That keeps the shape the same however the pieces overlap, anti-aliased.
 */


#include "SnakeSelector.h"

#include <algorithm>
#include <math.h>
#include <typeinfo>
#include <vector>

#include <Bitmap.h>
#include <Screen.h>
#include <image.h>
#include <Shape.h>
#include <InterfaceDefs.h>
#include <Entry.h>
#include <File.h>
#include <FindDirectory.h>
#include <Message.h>
#include <Path.h>
#include <Application.h>
#include <Roster.h>
#include <stdio.h>
#include <string.h>
#include <typeinfo>

#include <ControlLook.h>
#include <time.h>
#include <Autolock.h>
#include <Locker.h>
#include <MessageRunner.h>
#include <Messenger.h>
#include <Menu.h>
#include <MenuPrivate.h>
#include <MenuBar.h>
#include <map>
#include <MenuItem.h>
#include <View.h>
#include <Window.h>

#include "LiveMenu.h"
#include "MountMenu.h"
#include "NavMenu.h"
#include "SlowMenu.h"
#include "SnakeMenuItem.h"
#include "TemplatesMenu.h"
#include "TrackerSettings.h"


using namespace BPrivate;


namespace SnakeSelector {

static const bool kBulge = true;	// prototype: a tab of the selector outside the menu's outer edge, in an overlay window
static const int kBulgeW = 3;
static const int kVBulgeW = 4;		// the same, and the column of window border between the two menus
static const bool kVBulge = true;	// the vertical part of the trail also bulges, into the parent menu
static const float kBarW = 7.0f;		// the elbow bar down a submenu's edge
static const float kSelR = 4.0f;		// corner radius of a selector row
static const float kBarR = 3.0f;
static const float kFilletR = 3.0f;
static const bool kRoundedFrame = false;	// see the comment in DrawTrail()


// The selector colour and whether the trail is drawn: Tracker's own preferences (Settings > Windows),
// or hDesktop's Selector Color and Snake Trail, read from its settings file (a flattened BMessage)
// while hDesktop is running.
static const char* kHDesktopSignature = "application/x-vnd.hdesktop";
static const bigtime_t kCheckInterval = 1000000;

// Heap-allocated and never freed, so nothing here runs at program exit (see SnakeControlLook.cpp).
static BLocker&
SettingsLock()
{
	static BLocker* lock = new BLocker("snake settings");
	return *lock;
}

static rgb_color sAccent = {70, 110, 200, 255};
static rgb_color sChosenAccent = {70, 110, 200, 255};	// (the same, but never the wallpaper's)
static bool sWallpaperPanel = false;
static bool sTrail = true;
static bool sFlat = true;
static bigtime_t sLastCheck = 0;


// The colour Tracker's Desktop found in the wallpaper (see BDeskWindow::SnakeUpdateWallpaperColor()).
static bool
ReadWallpaperColor(rgb_color* color)
{
	BPath path;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &path) != B_OK || path.Append("Tracker/SnakeWallpaperColor") != B_OK)
		return false;
	FILE* file = fopen(path.Path(), "r");
	if (file == NULL)
		return false;
	unsigned long value = 0;
	const bool found = fscanf(file, "0x%lx", &value) == 1;
	fclose(file);
	if (found)
		*color = make_color((value >> 16) & 0xFF, (value >> 8) & 0xFF, value & 0xFF);
	return found;
}


static void
RefreshSettings()
{
	bigtime_t now = system_time();
	BAutolock lock(SettingsLock());
	if (now - sLastCheck < kCheckInterval)
		return;
	sLastCheck = now;

	// Tracker's own preferences (Settings > Windows); overridden by hDesktop's while it runs
	TrackerSettings tracker;
	rgb_color accent = tracker.SnakeAccent();
	bool trail = tracker.SnakeTrail();
	bool flat = tracker.SnakeFlat();
	time_t modTime = 0;

	// whether this program's colors follow the wallpaper: its own preference, hDesktop's while that runs
	bool deskbar = false;
	{
		app_info info;
		deskbar = be_app != NULL && be_app->GetAppInfo(&info) == B_OK
			&& strcmp(info.signature, "application/x-vnd.Be-TSKB") == 0;
	}
	bool wallpaper = deskbar ? tracker.SnakeWallpaperDeskbar() : tracker.SnakeWallpaperTracker();
	rgb_color wallpaperColor = { 0, 0, 0, 255 };
	bool haveWallpaperColor = ReadWallpaperColor(&wallpaperColor);
	// hDesktop's "Use System Colors" for its Selector/Deskbar Color goes for the Deskbar and Tracker too while it runs
	bool systemColors = false;

	BPath path;
	if (be_roster != NULL && be_roster->IsRunning(kHDesktopSignature)
		&& find_directory(B_USER_SETTINGS_DIRECTORY, &path) == B_OK
		&& path.Append("hdesktop_settings") == B_OK) {
		BEntry entry(path.Path());
		if (entry.GetModificationTime(&modTime) != B_OK)
			modTime = 0;
		if (modTime != 0) {
			BFile file(path.Path(), B_READ_ONLY);
			BMessage settings;
			if (file.InitCheck() == B_OK && settings.Unflatten(&file) == B_OK) {
				int32 packed;
				if (settings.FindInt32("nav_accent", &packed) == B_OK) {
					accent = make_color((packed >> 16) & 0xFF, (packed >> 8) & 0xFF,
						packed & 0xFF);
				}
				bool value;
				if (settings.FindBool("nav_use_system_colors", &value) == B_OK)
					systemColors = value;
				if (settings.FindBool("nav_snake_trail", &value) == B_OK)
					trail = value;
				if (settings.FindBool("nav_snake_flat", &value) == B_OK)
					flat = value;
				// (an hDesktop without the setting leaves the preference here as it is)
				if (settings.FindBool("nav_follow_wallpaper", &value) == B_OK) {
					wallpaper = value;
					if (settings.FindInt32("nav_wallpaper_accent", &packed) == B_OK) {
						wallpaperColor = make_color((packed >> 16) & 0xFF, (packed >> 8) & 0xFF, packed & 0xFF);
						haveWallpaperColor = true;
					} else
						haveWallpaperColor = false;
				}
			}
		}
	}

	rgb_color chosen = accent;
	if (wallpaper && haveWallpaperColor)
		accent = wallpaperColor;

	// Tracker and the Deskbar can take Haiku's own selection color in place of the SnakeTracker color
	{
		app_info info;
		if (be_app != NULL && be_app->GetAppInfo(&info) == B_OK) {
			const bool deskbar = strcmp(info.signature, "application/x-vnd.Be-TSKB") == 0;
			if (systemColors || (deskbar ? tracker.SnakeSystemColorsDeskbar() : tracker.SnakeSystemColorsTracker()))
				accent = chosen = ui_color(B_MENU_SELECTION_BACKGROUND_COLOR);
		}
	}

	sWallpaperPanel = deskbar && wallpaper && !systemColors && !tracker.SnakeSystemColorsDeskbar();
	sAccent = accent;
	sChosenAccent = chosen;
	sTrail = trail;
	sFlat = flat;
}


// Whether the Deskbar is to take the wallpaper behind it for its panel.
bool
WallpaperPanel()
{
	RefreshSettings();
	BAutolock lock(SettingsLock());
	return sWallpaperPanel;
}


rgb_color
Accent()
{
	RefreshSettings();
	BAutolock lock(SettingsLock());
	return sAccent;
}


// The color for a wallpaper that is drawn in it (the SVG wallpaper): were it the color the wallpaper suggests, each new drawing
// would suggest another one, and the wallpaper would be drawn again and again.
rgb_color
ChosenAccent()
{
	RefreshSettings();
	BAutolock lock(SettingsLock());
	return sChosenAccent;
}


bool
FlatFill()
{
	RefreshSettings();
	BAutolock lock(SettingsLock());
	return sFlat;
}


bool
TrailEnabled()
{
	RefreshSettings();
	BAutolock lock(SettingsLock());
	return sTrail;
}


static rgb_color
Mix(rgb_color c, float toward, float amount)
{
	return make_color((uint8)(c.red + (toward - c.red) * amount),
		(uint8)(c.green + (toward - c.green) * amount),
		(uint8)(c.blue + (toward - c.blue) * amount));
}


rgb_color
Light(rgb_color c)
{
	return Mix(c, 255, 0.35f);
}


rgb_color
Outline(rgb_color c)
{
	return Mix(c, 0, 0.72f);
}


rgb_color
Dark(rgb_color c)
{
	return Mix(c, 0, 0.38f);
}


// White on dark accents, near-black on light ones.
rgb_color
TextOn(rgb_color c)
{
	float lum = (0.2126f * c.red + 0.7152f * c.green + 0.0722f * c.blue) / 255.0f;
	return lum > 0.62f ? make_color(20, 22, 28) : make_color(255, 255, 255);
}


void
DrawTick(BView* view, const BRect& box, rgb_color color, bool shadow)
{
	const float w = box.Width(), h = box.Height();
	static const float kOffset[3][3] = {{2.0f, 2.4f, 36}, {1.2f, 1.6f, 90}, {0.0f, 0.0f, 255}};
	for (int pass = shadow ? 0 : 2; pass < 3; pass++) {
		const float dx = kOffset[pass][0] * (w / 14), dy = kOffset[pass][1] * (h / 14);
#define TICK_POINT(x, y) BPoint(box.left + (x) * w + dx, box.top + (y) * h + dy)
		BShape line;
		line.MoveTo(TICK_POINT(0.16f, 0.56f));
		line.BezierTo(TICK_POINT(0.24f, 0.64f), TICK_POINT(0.32f, 0.78f), TICK_POINT(0.40f, 0.86f));
		line.BezierTo(TICK_POINT(0.58f, 0.50f), TICK_POINT(0.90f, 0.06f), TICK_POINT(1.22f, -0.22f));
#undef TICK_POINT
		view->PushState();
		view->SetDrawingMode(B_OP_ALPHA);
		view->SetBlendingMode(B_CONSTANT_ALPHA, B_ALPHA_OVERLAY);
		if (pass < 2)
			view->SetHighColor(0, 0, 0, (uint8)kOffset[pass][2]);
		else
			view->SetHighColor(color);
		view->SetLineMode(B_ROUND_CAP, B_ROUND_JOIN);
		view->SetPenSize(std::max(1.6f, w * 0.22f));
		view->MovePenTo(BPoint(0, 0));
		view->StrokeShape(&line);
		view->PopState();
	}
}


void
SelectionColors(const rgb_color& low, bool active, rgb_color* pill, rgb_color* text)
{
	const bool darkBackground = (low.red * 299 + low.green * 587 + low.blue * 114) / 1000 < 128;
	const rgb_color accent = Accent();
	// very light on a dark background, a little deeper on a light one, so that it still shows
	rgb_color color = Mix(accent, 255, darkBackground ? 0.62f : 0.42f);
	if (!active) {
		color = make_color((uint8)(low.red + (color.red - low.red) * 0.45f),
			(uint8)(low.green + (color.green - low.green) * 0.45f),
			(uint8)(low.blue + (color.blue - low.blue) * 0.45f));
	}
	*pill = color;
	*text = TextOn(color);
}


rgb_color
DrawSelectionPill(BView* view, BRect frame, bool active, bool erase, const rgb_color* backdrop,
	float radius)
{
	const rgb_color low = backdrop != NULL ? *backdrop : view->LowColor();
	rgb_color pill, text;
	SelectionColors(low, active, &pill, &text);

	view->PushState();
	if (erase) {
		view->SetDrawingMode(B_OP_COPY);
		view->SetHighColor(low);
		view->FillRect(frame);
	}
	view->SetDrawingMode(B_OP_ALPHA);
	view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	view->SetHighColor(pill);
	if (radius < 0)
		radius = frame.Height() / 2;
	view->FillRoundRect(frame, radius, radius);
	view->PopState();

	return text;
}


// Tracker's own menu classes draw the trail from their DrawBackground(); stock menus (menu bars and
// the like) don't. The menu must also hold nothing but snake items (and separators): a stock item
// would get no highlight at all, as the trail menu leaves the selector to its items.
static BLocker&
TrailMenuLock()
{
	static BLocker* lock = new BLocker("snake trail menus");
	return *lock;
}


// The answers of MenuDrawsTrail(), with the number of items they were worked out for: a long folder menu is asked about for
// each item it draws, and the test looks at every item. A menu's answer is forgotten when it goes (see DetachLink()).
static std::map<BMenu*, std::pair<int32, bool> >&
TrailMenus()
{
	static std::map<BMenu*, std::pair<int32, bool> >* menus = new std::map<BMenu*, std::pair<int32, bool> >();
	return *menus;
}


static bool MenuDrawsTrailUncached(BMenu* menu);


bool
MenuDrawsTrail(BMenu* menu)
{
	if (menu == NULL)
		return false;
	const int32 count = menu->CountItems();
	{
		BAutolock lock(TrailMenuLock());
		std::map<BMenu*, std::pair<int32, bool> >::iterator it = TrailMenus().find(menu);
		if (it != TrailMenus().end() && it->second.first == count)
			return it->second.second;
	}
	const bool answer = MenuDrawsTrailUncached(menu);
	BAutolock lock(TrailMenuLock());
	TrailMenus()[menu] = std::make_pair(count, answer);
	return answer;
}


static bool
MenuDrawsTrailUncached(BMenu* menu)
{
	if (dynamic_cast<BSlowMenu*>(menu) == NULL && dynamic_cast<TLiveMenu*>(menu) == NULL
		&& dynamic_cast<TLivePopUpMenu*>(menu) == NULL && dynamic_cast<TemplatesMenu*>(menu) == NULL
		&& dynamic_cast<MountMenu*>(menu) == NULL && dynamic_cast<SnakeMenu*>(menu) == NULL
		&& dynamic_cast<SnakePopUpMenu*>(menu) == NULL) {
		return false;
	}

	for (int32 i = 0; i < menu->CountItems(); i++) {
		BMenuItem* item = menu->ItemAt(i);
		if (dynamic_cast<SnakeMenuItem*>(item) == NULL && dynamic_cast<BSeparatorItem*>(item) == NULL)
			return false;
	}
	return true;
}


void
DrawLoneSelector(BView* view, BRect frame)
{
	rgb_color accent = Accent();
	BRect r = frame.InsetByCopy(2, 1);

	view->PushState();
	view->SetDrawingMode(B_OP_ALPHA);
	view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);

	if (!FlatFill()) {
		view->SetHighColor(Light(accent));
		view->FillRoundRect(r.OffsetByCopy(0, -1), kSelR, kSelR);
		view->SetHighColor(Dark(accent));
		view->FillRoundRect(r.OffsetByCopy(0, 1), kSelR, kSelR);
	}
	view->SetHighColor(accent);
	view->FillRoundRect(r, kSelR, kSelR);

	view->PopState();
}


static inline float
Clamp01(float v)
{
	return v < 0 ? 0 : (v > 1 ? 1 : v);
}


// Coverage (0..1, anti-aliased) of a rounded rectangle at a pixel centre; each corner has its own radius.
static float
RoundRectCoverage(float px, float py, float x, float y, float w, float h, float tl, float tr,
	float br, float bl)
{
	float hx = w / 2, hy = h / 2;
	float lx = px - (x + hx), ly = py - (y + hy);
	float r = (lx > 0) ? ((ly > 0) ? br : tr) : ((ly > 0) ? bl : tl);
	float qx = fabsf(lx) - hx + r, qy = fabsf(ly) - hy + r;
	float outside = sqrtf(std::max(qx, 0.0f) * std::max(qx, 0.0f)
		+ std::max(qy, 0.0f) * std::max(qy, 0.0f));
	float d = std::min(std::max(qx, qy), 0.0f) + outside - r;
	return Clamp01(0.5f - d);
}


// The concave "fillet" where the elbow bar meets a row: a square at the corner point (cx, cy),
// extending toward (dx, dy), minus the circle that rounds it.
static float
FilletCoverage(float px, float py, float cx, float cy, int dx, int dy, float r)
{
	float centreX = cx + dx * r, centreY = cy + dy * r;
	float lx = px - (cx + dx * r / 2), ly = py - (cy + dy * r / 2);
	float qx = fabsf(lx) - r / 2, qy = fabsf(ly) - r / 2;
	float outside = sqrtf(std::max(qx, 0.0f) * std::max(qx, 0.0f)
		+ std::max(qy, 0.0f) * std::max(qy, 0.0f));
	float dSquare = std::min(std::max(qx, qy), 0.0f) + outside;
	float dCircle = r - sqrtf((px - centreX) * (px - centreX) + (py - centreY) * (py - centreY));
	return Clamp01(0.5f - std::max(dSquare, dCircle));
}


// (plain functions rather than lambdas: Haiku's old gcc 2 cannot compile lambdas)
static float
CornerRadius(bool flush, bool exposed)
{
	return (!flush || exposed) ? kSelR : 0.0f;
}


static float
CoverAt(const std::vector<float>& cover, int w, int h, int x, int y)
{
	return (x < 0 || y < 0 || x >= w || y >= h) ? 0.0f : cover[(size_t)y * w + x];
}


static BLocker& LinkLock();


// A one pixel column of the window system's border runs between two menu windows that sit side by side, and
// shows as a dark seam through the joined selector. It can't be painted over from inside either window, so a
// borderless window one pixel wide is put over it, in the selector's colours, for as long as the submenu is
// shown.
class SeamBridge;
static void ForgetBridge(SeamBridge* bridge);


class SeamBridge : public BWindow {
public:
	SeamBridge(BWindow* child, int width = 1, bool bulge = false)
		:
		BWindow(BRect(0, 0, width - 1, 7), "seam", B_NO_BORDER_WINDOW_LOOK, (window_feel)1025,
			B_NOT_MOVABLE | B_NOT_CLOSABLE | B_NOT_ZOOMABLE | B_NOT_MINIMIZABLE | B_NOT_RESIZABLE
				| B_AVOID_FOCUS),
		fChild(child),
		fRunner(NULL),
		fAccent(SnakeSelector::Accent()),
		fWidth(width),
		fBulge(bulge),
		fBulgeRight(true),
		fEdgeTop(true),
		fEdgeBottom(true),
		fSkipFrom(-1),
		fSkipTo(-1),
		fRounded(false),
		fHeight(8),
		fLeft(-1),
		fTop(-1)
	{
		SetSizeLimits(0, width - 1, 0, 4000);
		BView* view = new SeamView(this);
		AddChild(view);
		BMessage tick('Tick');
		fRunner = new BMessageRunner(BMessenger(this), &tick, 100000);
	}

	~SeamBridge()
	{
		delete fRunner;
	}

	// from the submenu's thread: where the seam is. The submenu redraws on every hover change, so nothing is
	// touched unless the seam actually moved or changed colour (a needless resize or redraw flickers).
	void Place(BRect strip, rgb_color accent, bool bulgeRight = true, bool edgeTop = true, bool edgeBottom = true,
		int skipFrom = -1, int skipTo = -1, bool rounded = false)
	{
		if (LockWithTimeout(20000) != B_OK)
			return;		// busy; the next draw places it
		const int left = (int)strip.left, top = (int)strip.top, height = (int)strip.Height() + 1;
		bool same = !IsHidden() && left == fLeft && top == fTop && height == fHeight
			&& bulgeRight == fBulgeRight && edgeTop == fEdgeTop && edgeBottom == fEdgeBottom && skipFrom == fSkipFrom
			&& skipTo == fSkipTo && rounded == fRounded && accent.red == fAccent.red && accent.green == fAccent.green
			&& accent.blue == fAccent.blue;
		if (!same) {
			fAccent = accent;
			fBulgeRight = bulgeRight;
			fEdgeTop = edgeTop;
			fEdgeBottom = edgeBottom;
			fSkipFrom = skipFrom;
			fSkipTo = skipTo;
			fRounded = rounded;
			fHeight = height;
			fLeft = left;
			fTop = top;
			ResizeTo(fWidth - 1, height - 1);
			MoveTo(left, top);
			if (IsHidden())
				Show();
			ChildAt(0)->Invalidate();
		}
		Unlock();
	}

	virtual void MessageReceived(BMessage* message)
	{
		if (message->what == 'Tick' || message->what == 'Hide') {
			// Hide when the submenu's window is, and quit when it is gone for good. The window is kept
			// otherwise: the menu windows are reused, and the same bridge is shown again with the next
			// submenu. Never wait for the submenu's window: its thread may be waiting for this one (Place()),
			// and two threads each waiting for the other froze Tracker. If it is busy, ask again next tick.
			bool hide = message->what == 'Hide';
			bool gone = false;
			status_t status = fChild.LockTargetWithTimeout(0);
			if (status == B_OK) {
				BLooper* looper = NULL;
				fChild.Target(&looper);
				BWindow* window = dynamic_cast<BWindow*>(looper);
				if (window == NULL)
					gone = true;
				else if (window->IsHidden())
					hide = true;
				else {
					// still beside the submenu? (it may have moved since the bridge was placed)
					BRect frame = window->Frame();
					BRect mine = Frame();
					bool beside = ((mine.right <= frame.left - 1 && mine.right >= frame.left - 6)
						|| (mine.left >= frame.right + 1 && mine.left <= frame.right + 6))
						&& mine.top >= frame.top - 2 && mine.bottom <= frame.bottom + 2;
					if (!beside)
						hide = true;
				}
				if (looper != NULL)
					looper->Unlock();
			} else if (status == B_TIMED_OUT || status == B_WOULD_BLOCK)
				gone = false;	// busy (a zero timeout reports B_WOULD_BLOCK): ask again next tick
			else
				gone = !fChild.IsValid();

			if (gone) {
				ForgetBridge(this);
				PostMessage(B_QUIT_REQUESTED);
			} else if (hide && !IsHidden())
				Hide();
			return;
		}
		BWindow::MessageReceived(message);
	}

	rgb_color Accent() const { return fAccent; }
	int Height() const { return fHeight; }
	int Width() const { return fWidth; }
	bool IsBulge() const { return fBulge; }
	bool BulgeRight() const { return fBulgeRight; }
	bool EdgeTop() const { return fEdgeTop; }
	bool EdgeBottom() const { return fEdgeBottom; }
	int SkipFrom() const { return fSkipFrom; }
	int SkipTo() const { return fSkipTo; }
	bool Rounded() const { return fRounded; }

private:
	class SeamView : public BView {
	public:
		SeamView(SeamBridge* bridge)
			:
			BView(BRect(0, 0, bridge->Width() - 1, 7), "seam", B_FOLLOW_ALL, B_WILL_DRAW),
			fBridge(bridge)
		{
			SetViewColor(B_TRANSPARENT_COLOR);
		}

		virtual void Draw(BRect)
		{
			rgb_color accent = fBridge->Accent();
			int h = fBridge->Height();
			if (fBridge->IsBulge()) {
				// a tab of the selector sticking out of the menu: the side against the window is joined to
				// the row, the other three sides are outlined
				int w = fBridge->Width();
				SetHighColor(accent);
				FillRect(BRect(0, 0, w - 1, h - 1));
				SetHighColor(SnakeSelector::Outline(accent));
				if (fBridge->EdgeTop())
					StrokeLine(BPoint(0, 0), BPoint(w - 1, 0));
				if (fBridge->EdgeBottom())
					StrokeLine(BPoint(0, h - 1), BPoint(w - 1, h - 1));
				float far = fBridge->BulgeRight() ? w - 1 : 0;
				// the side away from the window it hangs on, except where it runs along a lit row
				int from = 0;
				int skipFrom = fBridge->SkipFrom(), skipTo = fBridge->SkipTo();
				if (skipFrom >= 0 && skipTo >= skipFrom) {
					if (skipFrom > 0)
						StrokeLine(BPoint(far, 0), BPoint(far, skipFrom - 1));
					from = skipTo + 1;
				}
				if (from < h)
					StrokeLine(BPoint(far, from), BPoint(far, h - 1));

				// Rounded corners at the free ends. This tab hangs over the body of a menu, whose colour is
				// known, so the pixels outside the curve are painted in it.
				if (fBridge->Rounded()) {
					const rgb_color back = ui_color(B_MENU_BACKGROUND_COLOR);
					const rgb_color edge = SnakeSelector::Outline(accent);
					for (int end = 0; end < 2; end++) {
						if (end == 0 ? !fBridge->EdgeTop() : !fBridge->EdgeBottom())
							continue;
						for (int u = 0; u < 3; u++) {
							for (int v = 0; v < 3; v++) {
								float dx = u + 0.5f - 3.0f, dy = v + 0.5f - 3.0f;
								float d = sqrtf(dx * dx + dy * dy);
								float outer = std::min(1.0f, std::max(0.0f, 3.0f - d + 0.5f));
								float inner = std::min(1.0f, std::max(0.0f, 2.0f - d + 0.5f));
								float r = back.red + (edge.red + (accent.red - edge.red) * inner - back.red) * outer;
								float g = back.green + (edge.green + (accent.green - edge.green) * inner - back.green) * outer;
								float b = back.blue + (edge.blue + (accent.blue - edge.blue) * inner - back.blue) * outer;
								int x = fBridge->BulgeRight() ? w - 1 - u : u;
								int y = end == 0 ? v : h - 1 - v;
								SetHighColor((uint8)r, (uint8)g, (uint8)b);
								FillRect(BRect(x, y, x, y));
							}
						}
					}
				}
				return;
			}
			const bool flat = SnakeSelector::FlatFill();
			for (int y = 0; y < h; y++) {
				if (y == 0 && !flat)
					SetHighColor(SnakeSelector::Light(accent));
				else if (y == h - 1 && !flat)
					SetHighColor(SnakeSelector::Dark(accent));
				else
					SetHighColor(accent);
				FillRect(BRect(0, y, 0, y));
			}
		}

	private:
		SeamBridge*	fBridge;
	};

	BMessenger		fChild;
	BMessageRunner*	fRunner;
	rgb_color		fAccent;
	int				fWidth;
	bool			fBulge;
	bool			fBulgeRight;
	bool			fEdgeTop;
	bool			fEdgeBottom;
	int				fSkipFrom;
	int				fSkipTo;
	bool			fRounded;
	int				fHeight;
	int				fLeft;
	int				fTop;
};


static std::map<BWindow*, SeamBridge*>&
Bridges()
{
	static std::map<BWindow*, SeamBridge*>* bridges = new std::map<BWindow*, SeamBridge*>();
	return *bridges;
}


static std::map<BWindow*, SeamBridge*>&
Bulges()
{
	static std::map<BWindow*, SeamBridge*>* bulges = new std::map<BWindow*, SeamBridge*>();
	return *bulges;
}


static std::map<BWindow*, SeamBridge*>&
VBulges()
{
	static std::map<BWindow*, SeamBridge*>* bulges = new std::map<BWindow*, SeamBridge*>();
	return *bulges;
}


static void
ForgetBridge(SeamBridge* bridge)
{
	BAutolock lock(LinkLock());
	for (std::map<BWindow*, SeamBridge*>::iterator it = VBulges().begin(); it != VBulges().end();) {
		if (it->second == bridge)
			VBulges().erase(it++);
		else
			++it;
	}
	for (std::map<BWindow*, SeamBridge*>::iterator it = Bulges().begin(); it != Bulges().end();) {
		if (it->second == bridge)
			Bulges().erase(it++);
		else
			++it;
	}
	std::map<BWindow*, SeamBridge*>::iterator it = Bridges().begin();
	while (it != Bridges().end()) {
		if (it->second == bridge)
			Bridges().erase(it++);
		else
			++it;
	}
}


// Opt-in diagnostics: if the file ~/config/settings/snake_debug exists, bridge placements are appended to
// ~/config/settings/snake_debug.log (to find out where a stray seam line comes from on real hardware).
static void
SeamLog(const char* what, BWindow* child, BRect strip, float parentTop, float parentBottom)
{
	static bigtime_t lastCheck = 0;
	static bool enabled = false;
	bigtime_t now = system_time();
	if (now - lastCheck > 2000000) {
		lastCheck = now;
		BPath path;
		enabled = find_directory(B_USER_SETTINGS_DIRECTORY, &path) == B_OK
			&& path.Append("snake_debug") == B_OK && BEntry(path.Path()).Exists();
	}
	if (!enabled)
		return;
	BPath path;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &path) != B_OK || path.Append("snake_debug.log") != B_OK)
		return;
	FILE* file = fopen(path.Path(), "a");
	if (file == NULL)
		return;
	BRect frame = child->Frame();
	fprintf(file, "%s child=%g,%g,%g,%g strip=%g,%g,%g,%g parent y=%g..%g\n", what, frame.left, frame.top,
		frame.right, frame.bottom, strip.left, strip.top, strip.right, strip.bottom, parentTop,
		parentBottom);
	fclose(file);
}


static void
PlaceBridge(BMenu* menu, BRect strip, float parentTop, float parentBottom)
{
	BWindow* child = menu->Window();

	// The seam only exists where the two windows are side by side. If the strip is not inside both
	// windows' vertical extent, the geometry is stale (a window still being moved, which was seen as a
	// stray one pixel line on the desktop), so the bridge is hidden rather than placed.
	BRect childFrame = child->Frame();
	if (strip.top < childFrame.top - 2 || strip.bottom > childFrame.bottom + 2
		|| strip.top < parentTop - 2 || strip.bottom > parentBottom + 2) {
		SeamBridge* existing = NULL;
		{
			BAutolock lock(LinkLock());
			std::map<BWindow*, SeamBridge*>::iterator it = Bridges().find(child);
			if (it != Bridges().end())
				existing = it->second;
		}
		if (existing != NULL)
			existing->PostMessage('Hide');
		SeamLog("rejected", child, strip, parentTop, parentBottom);
		return;
	}

	SeamBridge* bridge;
	{
		BAutolock lock(LinkLock());
		std::map<BWindow*, SeamBridge*>::iterator it = Bridges().find(child);
		if (it == Bridges().end()) {
			bridge = new SeamBridge(child);
			bridge->Run();
			Bridges()[child] = bridge;
		} else
			bridge = it->second;
	}
	bridge->Place(strip, Accent());
	SeamLog("placed", child, strip, parentTop, parentBottom);
}


static void SeamLog(const char* what, BWindow* child, BRect strip, float parentTop, float parentBottom);


static void
HideBulge(BWindow* child)
{
	SeamBridge* bulge = NULL;
	{
		BAutolock lock(LinkLock());
		std::map<BWindow*, SeamBridge*>::iterator it = Bulges().find(child);
		if (it != Bulges().end())
			bulge = it->second;
	}
	if (bulge != NULL)
		bulge->PostMessage('Hide');
}


static void
PlaceBulge(BMenu* menu, BRect strip, bool right)
{
	BWindow* child = menu->Window();
	BRect childFrame = child->Frame();
	if (strip.top < childFrame.top - 2 || strip.bottom > childFrame.bottom + 2) {
		HideBulge(child);
		return;
	}

	SeamBridge* bulge;
	{
		BAutolock lock(LinkLock());
		std::map<BWindow*, SeamBridge*>::iterator it = Bulges().find(child);
		if (it == Bulges().end()) {
			bulge = new SeamBridge(child, kBulgeW, true);
			bulge->Run();
			Bulges()[child] = bulge;
		} else
			bulge = it->second;
	}
	SeamLog("bulge", child, strip, 0, 0);
	bulge->Place(strip, Accent(), right);
}


static void
HideVBulge(BWindow* child)
{
	SeamBridge* bulge = NULL;
	{
		BAutolock lock(LinkLock());
		std::map<BWindow*, SeamBridge*>::iterator it = VBulges().find(child);
		if (it != VBulges().end())
			bulge = it->second;
	}
	if (bulge != NULL)
		bulge->PostMessage('Hide');
}


// The vertical part of the trail, from the parent's row to the row of the submenu, hangs a few pixels into the
// parent menu, as the selected row hangs out of its menu.
static void
PlaceVBulge(BMenu* menu, BRect strip, bool right, bool edgeTop, bool edgeBottom, int skipFrom, int skipTo,
	bool rounded)
{
	BWindow* child = menu->Window();
	BRect childFrame = child->Frame();
	// (the strip may run past the parent menu, over the desktop: only the child's own extent has to fit)
	if (strip.top < childFrame.top - 2 || strip.bottom > childFrame.bottom + 2) {
		HideVBulge(child);
		return;
	}

	SeamBridge* bulge;
	{
		BAutolock lock(LinkLock());
		std::map<BWindow*, SeamBridge*>::iterator it = VBulges().find(child);
		if (it == VBulges().end()) {
			bulge = new SeamBridge(child, kVBulgeW, true);
			bulge->Run();
			VBulges()[child] = bulge;
		} else
			bulge = it->second;
	}
	bulge->Place(strip, Accent(), right, edgeTop, edgeBottom, skipFrom, skipTo, rounded);
}


static void
DropBridge(BWindow* child)
{
	HideVBulge(child);
	HideBulge(child);
	SeamBridge* bridge = NULL;
	{
		BAutolock lock(LinkLock());
		std::map<BWindow*, SeamBridge*>::iterator it = Bridges().find(child);
		if (it != Bridges().end())
			bridge = it->second;
	}
	if (bridge != NULL)
		bridge->PostMessage('Hide');
}


struct Piece {
	float x, y, w, h, tl, tr, br, bl;
};

struct Fillet {
	float x, y;
	int dx, dy;
};


// What a submenu knows about the menu it was opened from. Kept here, not in BNavMenu, so BNavMenu's
// size stays the same for programs built against the old header.
struct ParentLink {
	ParentLink() : valid(false), rowTop(0), rowBottom(0), windowLeft(0), parentTop(0), parentBottom(0) {}

	bool	valid;
	float	rowTop;			// the parent's open row, in screen coordinates
	float	rowBottom;
	float	windowLeft;		// the parent window's left edge, in screen coordinates
	float	parentTop;		// and its vertical extent, to check the row against
	float	parentBottom;
};

static BLocker&
LinkLock()
{
	static BLocker* lock = new BLocker("snake links");
	return *lock;
}


static std::map<BMenu*, ParentLink>&
Links()
{
	static std::map<BMenu*, ParentLink>* links = new std::map<BMenu*, ParentLink>();
	return *links;
}


static void
InvalidateParent(BMenu* parent)
{
	// only when this thread holds the parent's window (it does while the tracking thread opens or
	// closes a submenu); otherwise the next selection change redraws it anyway
	if (parent != NULL && parent->Window() != NULL && parent->Window()->IsLocked())
		parent->Invalidate();
}


void
AttachLink(BMenu* submenu)
{
	// a menu under the menu bar of a window starts a chain of menus of its own
	if (dynamic_cast<BMenuBar*>(submenu->Supermenu()) != NULL)
		BeginMenuChain();

	CaptureSubmenuTile(submenu);	// (the pill look: the screen behind it, before it is shown)

	BMenu* parent = submenu->Supermenu();
	BMenuItem* item = submenu->Superitem();
	ParentLink link;
	if (TrailEnabled() && parent != NULL && item != NULL && parent->Window() != NULL
		&& MenuDrawsTrail(parent)
		&& parent->Window()->IsLocked()) {
		BRect row = parent->ConvertToScreen(item->Frame());
		link.valid = true;
		link.rowTop = row.top;
		link.rowBottom = row.bottom + 1;
		link.windowLeft = parent->Window()->Frame().left;
		link.parentTop = parent->Window()->Frame().top;
		link.parentBottom = parent->Window()->Frame().bottom;
	}
	{
		BAutolock lock(LinkLock());
		Links()[submenu] = link;
	}
	InvalidateParent(parent);
}


void
DetachLink(BMenu* submenu)
{
	{
		BAutolock lock(TrailMenuLock());
		TrailMenus().erase(submenu);
	}

	if (submenu->Window() != NULL)
		DropBridge(submenu->Window());

	{
		BAutolock lock(LinkLock());
		Links().erase(submenu);
	}
	InvalidateParent(submenu->Supermenu());
}


// SnakeControlLook (when it is the control look) draws the trail and its seam bridge for every menu in the
// program, Tracker's too; drawing them here as well would put two of everything on top of each other.
static bool
ControlLookDraws()
{
	return be_control_look != NULL
		&& strstr(typeid(*be_control_look).name(), "SnakeControlLook") != NULL;
}


// Whether a menu's rows leave the selector (and the row's background) to the menu: its own trail does that, and
// so does SnakeControlLook, whose trail runs under the rows of every menu.
bool
MenuPaintsSelector(BMenu* menu)
{
	return menu != NULL && (ControlLookDraws() || MenuDrawsTrail(menu));
}

// A menu being scrolled: its items move under a window that stays. A trail drawn from the parent's row to the open or lit row
// would be copied along with the items and then drawn again elsewhere, bouncing where the two menus meet: it is left out
// until the menu has been still for a moment.
struct SnakeScroll {
	float		top;
	bigtime_t	at;			// when it last moved; 0: not yet
	bool		waiting;	// a thread is waiting for it to be still
	BMessenger	menu;
};
static const bigtime_t kScrollStill = 250000;


static std::map<BMenu*, SnakeScroll>&
Scrolls()
{
	static std::map<BMenu*, SnakeScroll>* scrolls = new std::map<BMenu*, SnakeScroll>();
	return *scrolls;
}


// draws the menu once more, with its trail, when it has come to rest
static int32
DrawWhenStill(void* data)
{
	BMessenger menu;
	for (;;) {
		snooze(50000);
		BAutolock lock(LinkLock());
		SnakeScroll& scroll = Scrolls()[static_cast<BMenu*>(data)];
		if (system_time() - scroll.at < kScrollStill)
			continue;
		scroll.waiting = false;
		menu = scroll.menu;
		break;
	}
	// (a menu that has closed meanwhile cannot be locked any more)
	if (menu.LockTargetWithTimeout(500000) == B_OK) {
		BLooper* looper = NULL;
		BView* view = dynamic_cast<BView*>(menu.Target(&looper));
		if (view != NULL)
			view->Invalidate();
		if (looper != NULL)
			looper->Unlock();
	}
	return 0;
}


// Whether the menu has just been scrolled; called as it is drawn.
static bool
Scrolling(BMenu* menu)
{
	const float top = menu->Bounds().top;
	bool moved = false, start = false, scrolling = false;
	{
		BAutolock lock(LinkLock());
		std::map<BMenu*, SnakeScroll>::iterator found = Scrolls().find(menu);
		if (found == Scrolls().end()) {
			SnakeScroll fresh;
			fresh.top = top;
			fresh.at = 0;
			fresh.waiting = false;
			Scrolls()[menu] = fresh;
			return false;
		}
		SnakeScroll& scroll = found->second;
		if (scroll.top != top) {
			scroll.top = top;
			scroll.at = system_time();
			moved = true;
			if (!scroll.waiting) {
				scroll.waiting = true;
				scroll.menu = BMessenger(menu);
				start = true;
			}
		}
		scrolling = scroll.at != 0 && system_time() - scroll.at < kScrollStill;
	}
	// what the scroll copied along with the items is drawn over, the whole menu
	if (moved)
		menu->Invalidate();
	if (start) {
		thread_id thread = spawn_thread(DrawWhenStill, "snake trail rest", B_DISPLAY_PRIORITY, menu);
		if (thread < 0 || resume_thread(thread) != B_OK) {
			BAutolock lock(LinkLock());
			Scrolls()[menu].waiting = false;
		}
	}
	return scrolling;
}



void
DrawTrail(BMenu* menu)
{
	if (ControlLookDraws())
		return;

	ParentLink link;
	{
		BAutolock lock(LinkLock());
		std::map<BMenu*, ParentLink>::iterator it = Links().find(menu);
		if (it != Links().end())
			link = it->second;
	}

	if (!MenuDrawsTrail(menu))
		return;

	BRect bounds = menu->Bounds();
	const int w = (int)bounds.Width() + 1, h = (int)bounds.Height() + 1;
	if (w < 8 || h < 8 || menu->Window() == NULL)
		return;
	const float vt = bounds.top;	// view y of the bitmap's first row
	// (while it scrolls: no trail to the parent's row and no tabs, only the lit row)
	const bool resting = !Scrolling(menu);
	if (!resting) {
		link.valid = false;
		HideVBulge(menu->Window());
	}

	// the selected row and whether its submenu is open
	BMenuItem* selected = NULL;
	for (int32 i = 0; i < menu->CountItems(); i++) {
		SnakeMenuItem* item = dynamic_cast<SnakeMenuItem*>(menu->ItemAt(i));
		if (item != NULL && item->IsItemSelected()) {
			selected = item;
			break;
		}
	}
	const bool active = selected != NULL && (selected->IsEnabled() || selected->Submenu() != NULL);
	BMenu* child = active ? selected->Submenu() : NULL;
	const bool open = child != NULL && child->Window() != NULL && TrailEnabled();
	const float myLeft = menu->Window()->Frame().left;
	const bool childOnRight = open && child->Window()->Frame().left > myLeft;
	const bool parentOnLeft = link.valid && link.windowLeft < myLeft;
	// the side the selected row's bulge sticks out of: away from the neighbouring menu
	const bool bulgeRight = link.valid ? parentOnLeft : (open ? !childOnRight : true);

	// cover the window border that runs between this menu and its parent, along the parent's open row
	if (link.valid) {
		BRect frame = menu->Window()->Frame();
		float x = parentOnLeft ? frame.left - 1 : frame.right + 1;
		PlaceBridge(menu, BRect(x, link.rowTop + 1, x, link.rowBottom - 2), link.parentTop, link.parentBottom);
	}

	std::vector<Piece> pieces;
	std::vector<Fillet> fillets;

	// the parent's open row, in this menu's bitmap coordinates
	float pTop = 0, pBottom = 0;
	if (link.valid) {
		pTop = menu->ConvertFromScreen(BPoint(0, link.rowTop)).y - vt + 1;
		pBottom = menu->ConvertFromScreen(BPoint(0, link.rowBottom)).y - vt - 1;
	}

	float ownTop = 0, ownBottom = 0;
	bool hasOwn = false;
	if (active) {
		BRect f = selected->Frame();
		float top = f.top - vt + 1, bottom = f.bottom + 1 - vt - 1;
		ownTop = top;
		ownBottom = bottom;
		hasOwn = true;

		const bool onTrail = link.valid;
		const bool childEdge = open;
		bool cutTop = top < 0, cutBottom = bottom > h;
		float t = std::max(top, 0.0f), b = std::min(bottom, (float)h);
		if (b > t) {
			bool leftFlush = (childEdge && !childOnRight) || (onTrail && parentOnLeft) || (kBulge && !bulgeRight);
			bool rightFlush = (childEdge && childOnRight) || (onTrail && !parentOnLeft) || (kBulge && bulgeRight);
			float x0 = leftFlush ? 0.0f : 3.0f, x1 = rightFlush ? (float)w : w - 3.0f;
			bool expTop = onTrail && top < pTop - 0.5f, expBottom = onTrail && bottom > pBottom + 0.5f;
			float tl = cutTop ? 0.0f : CornerRadius(leftFlush, onTrail && parentOnLeft && expTop);
			float tr = cutTop ? 0.0f : CornerRadius(rightFlush, onTrail && !parentOnLeft && expTop);
			float br = cutBottom ? 0.0f : CornerRadius(rightFlush, onTrail && !parentOnLeft && expBottom);
			float bl = cutBottom ? 0.0f : CornerRadius(leftFlush, onTrail && parentOnLeft && expBottom);
			Piece p = {x0, t, x1 - x0, b - t, tl, tr, br, bl};
			pieces.push_back(p);
		}
	}

	// the bulge: a tab of the selector outside the edge away from the neighbouring menu
	if (kBulge) {
		BRect row;
		if (resting && hasOwn && ownBottom > ownTop && ownTop >= 0 && ownBottom <= h)
			row = menu->ConvertToScreen(selected->Frame());
		if (row.IsValid()) {
			bool right = bulgeRight;
			BRect frame = menu->Window()->Frame();
			float x = right ? frame.right + 1 : frame.left - kBulgeW;
			PlaceBulge(menu, BRect(x, row.top + 1, x + kBulgeW - 1, row.bottom - 1), right);
		} else
			HideBulge(menu->Window());
	}

	// the elbow bar down the edge that faces the parent, from the parent's row to our own
	if (link.valid) {
		float top = pTop, bottom = pBottom;
		if (hasOwn && ownBottom > ownTop) {
			top = std::min(top, ownTop);
			bottom = std::max(bottom, ownBottom);
		}
		top = std::max(top, 0.0f);
		bottom = std::min(bottom, (float)h);
		if (bottom > top) {
			float rt = top < pTop - 0.5f ? kSelR : 0.0f, rb = bottom > pBottom + 0.5f ? kSelR : 0.0f;
			// the strip hanging into the parent carries the curve at the free end of the vertical part
			if (kVBulge) {
				rt = 0.0f;
				rb = 0.0f;
			}
			Piece p;
			if (parentOnLeft) {
				Piece q = {0, top, kBarW, bottom - top, rt, kBarR, kBarR, rb};
				p = q;
			} else {
				Piece q = {(float)w - kBarW, top, kBarW, bottom - top, kBarR, rt, rb, kBarR};
				p = q;
			}
			pieces.push_back(p);
			if (hasOwn && ownBottom > ownTop) {
				float ex = parentOnLeft ? kBarW : w - kBarW;
				int dx = parentOnLeft ? 1 : -1;
				if (top < ownTop - 0.5f) {
					Fillet fl = {ex, ownTop, dx, -1};
					fillets.push_back(fl);
				}
				if (bottom > ownBottom + 0.5f) {
					Fillet fl = {ex, ownBottom, dx, 1};
					fillets.push_back(fl);
				}
			}
		}
	}

	// the vertical part hangs into the parent menu, where it runs past the parent's row
	if (kVBulge) {
		bool placed = false;
		if (link.valid && hasOwn && ownBottom > ownTop && (ownTop < pTop - 0.5f || ownBottom > pBottom + 0.5f)) {
			float eTop = std::min(ownTop, pTop), eBottom = std::max(ownBottom, pBottom);
			float sy0 = menu->ConvertToScreen(BPoint(0, eTop + vt)).y;
			float sy1 = menu->ConvertToScreen(BPoint(0, eBottom + vt)).y - 1;
			BRect frame = menu->Window()->Frame();
			float x = parentOnLeft ? frame.left - kVBulgeW : frame.right + 1;
			BRect strip(x, sy0, x + kVBulgeW - 1, sy1);
			if (strip.IsValid()) {
				// the free end is rounded only where it hangs over the parent menu's body (elsewhere it hangs over
				// the desktop, and a window can't be see-through)
				bool overParent = ownTop < pTop - 0.5f ? sy0 >= link.parentTop : sy1 <= link.parentBottom;
				PlaceVBulge(menu, strip, !parentOnLeft, ownTop < pTop - 0.5f, ownBottom > pBottom + 0.5f,
					(int)(pTop - eTop), (int)(pBottom - eTop) - 1, overParent);
				placed = true;
			}
		}
		if (!placed)
			HideVBulge(menu->Window());
	}

	// union coverage map
	std::vector<float> cover((size_t)w * h, 0.0f);
	for (size_t k = 0; k < pieces.size(); k++) {
		const Piece& p = pieces[k];
		int x0 = std::max(0, (int)floorf(p.x) - 1), x1 = std::min(w - 1, (int)ceilf(p.x + p.w) + 1);
		int y0 = std::max(0, (int)floorf(p.y) - 1), y1 = std::min(h - 1, (int)ceilf(p.y + p.h) + 1);
		for (int y = y0; y <= y1; ++y) {
			for (int x = x0; x <= x1; ++x) {
				float c = RoundRectCoverage(x + 0.5f, y + 0.5f, p.x, p.y, p.w, p.h, p.tl, p.tr,
					p.br, p.bl);
				float& dst = cover[(size_t)y * w + x];
				dst = std::max(dst, c);
			}
		}
	}
	for (size_t k = 0; k < fillets.size(); k++) {
		const Fillet& f = fillets[k];
		int x0 = std::max(0, (int)floorf(std::min(f.x, f.x + f.dx * kFilletR)) - 1);
		int x1 = std::min(w - 1, (int)ceilf(std::max(f.x, f.x + f.dx * kFilletR)) + 1);
		int y0 = std::max(0, (int)floorf(std::min(f.y, f.y + f.dy * kFilletR)) - 1);
		int y1 = std::min(h - 1, (int)ceilf(std::max(f.y, f.y + f.dy * kFilletR)) + 1);
		for (int y = y0; y <= y1; ++y) {
			for (int x = x0; x <= x1; ++x) {
				float c = FilletCoverage(x + 0.5f, y + 0.5f, f.x, f.y, f.dx, f.dy, kFilletR);
				float& dst = cover[(size_t)y * w + x];
				dst = std::max(dst, c);
			}
		}
	}

	if (!kRoundedFrame && pieces.empty())
		return;

	// Optional rounded frame. The stock background has already drawn a square 1px border; with this on,
	// the corners are painted over with the menu colour (a window can't be see-through) and the border
	// redrawn as a rounded outline. Top and bottom edges only count where the menu meets the window's
	// edge (the rest is a scroll-arrow strip), as in the stock background.
	//
	// Off by default: Tracker's menu windows have a 1px square border drawn by app_server around the
	// client area, so the rounded outline ends up inside a square one, which looks worse than the plain
	// frame. (hDesktop's own menu windows have no such border.)
	const rgb_color bg = ui_color(B_MENU_BACKGROUND_COLOR);
	const rgb_color border = tint_color(bg, B_DARKEN_2_TINT);
	bool frameTop = true, frameBottom = true;
	if (menu->Parent() != NULL) {
		frameTop = menu->Parent()->Frame().top == menu->Window()->Bounds().top;
		frameBottom = menu->Parent()->Frame().bottom == menu->Window()->Bounds().bottom;
	}
	const float kFrameR = 6.5f;
	const float oy0 = frameTop ? 0.0f : -100.0f, oy1 = frameBottom ? (float)h : h + 100.0f;

	// composite: frame first, then the selector on top with its bevel (light where the pixel above is
	// empty, dark where the one below is)
	BBitmap bitmap(BRect(0, 0, w - 1, h - 1), B_RGBA32);
	if (bitmap.InitCheck() != B_OK)
		return;
	const bool flatFill = FlatFill();
	const rgb_color base = Accent(), light = flatFill ? base : Light(base), dark = flatFill ? base : Dark(base);
	const rgb_color outlineColor = Mix(base, 0, 0.72f);
	uint8* bits = (uint8*)bitmap.Bits();
	const int32 bpr = bitmap.BytesPerRow();
	bool any = false;
	for (int y = 0; y < h; ++y) {
		uint8* row = bits + y * bpr;
		for (int x = 0; x < w; ++x) {
			// frame layer
			float fa = 0, fr = 0, fg = 0, fb = 0;
			bool nearEdge = kRoundedFrame && (x < 8 || x >= w - 8 || (frameTop && y < 8) || (frameBottom && y >= h - 8));
			if (nearEdge) {
				float outer = RoundRectCoverage(x + 0.5f, y + 0.5f, 0, oy0, (float)w, oy1 - oy0,
					kFrameR, kFrameR, kFrameR, kFrameR);
				float inner = RoundRectCoverage(x + 0.5f, y + 0.5f, 1, oy0 + (frameTop ? 1 : 0),
					w - 2.0f, oy1 - oy0 - (frameTop ? 1 : 0) - (frameBottom ? 1 : 0),
					kFrameR - 1, kFrameR - 1, kFrameR - 1, kFrameR - 1);
				float ring = Clamp01(outer - inner);
				float outside = 1.0f - outer;		// the corner pixels, painted in the menu colour
				fa = 1.0f - (1.0f - outside) * (1.0f - ring);
				if (fa > 0.0f) {
					float wb = outside * (1.0f - ring), wr = ring;
					fr = (bg.red * wb + border.red * wr) / (wb + wr);
					fg = (bg.green * wb + border.green * wr) / (wb + wr);
					fb = (bg.blue * wb + border.blue * wr) / (wb + wr);
				}
			}

			// a one pixel dark outline just outside the shape (not along the window's own edges)
			float c0 = CoverAt(cover, w, h, x, y);
			if (c0 < 1.0f) {
				float ol = 0.0f;
				if (x > 0) ol = std::max(ol, cover[(size_t)y * w + x - 1]);
				if (x < w - 1) ol = std::max(ol, cover[(size_t)y * w + x + 1]);
				if (y > 0) ol = std::max(ol, cover[(size_t)(y - 1) * w + x]);
				if (y < h - 1) ol = std::max(ol, cover[(size_t)(y + 1) * w + x]);
				ol *= (1.0f - c0);
				if (ol > fa) {
					fa = ol;
					fr = outlineColor.red;  fg = outlineColor.green;  fb = outlineColor.blue;
				}
			}

			// selector layer
			float sr = 0, sg = 0, sb = 0;
			if (c0 > 0.0f) {
				float a2 = c0 * CoverAt(cover, w, h, x, y - 1), a3 = a2 * CoverAt(cover, w, h, x, y + 1);
				sr = light.red;  sg = light.green;  sb = light.blue;
				sr += (dark.red - sr) * a2;  sg += (dark.green - sg) * a2;  sb += (dark.blue - sb) * a2;
				sr += (base.red - sr) * a3;  sg += (base.green - sg) * a3;  sb += (base.blue - sb) * a3;
			}

			// selector over frame
			float oa = c0 + fa * (1.0f - c0);
			uint8* px = row + x * 4;
			if (oa <= 0.0f) {
				px[0] = px[1] = px[2] = px[3] = 0;
				continue;
			}
			any = true;
			float cr = (sr * c0 + fr * fa * (1.0f - c0)) / oa;
			float cg = (sg * c0 + fg * fa * (1.0f - c0)) / oa;
			float cb = (sb * c0 + fb * fa * (1.0f - c0)) / oa;
			px[0] = (uint8)lroundf(std::min(255.0f, cb));
			px[1] = (uint8)lroundf(std::min(255.0f, cg));
			px[2] = (uint8)lroundf(std::min(255.0f, cr));
			px[3] = (uint8)lroundf(oa * 255.0f);
		}
	}
	if (!any)
		return;

	menu->PushState();
	menu->SetDrawingMode(B_OP_ALPHA);
	menu->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	menu->DrawBitmap(&bitmap, bounds.LeftTop());
	menu->PopState();
}

// #pragma mark - the pill look of popup menus


// SnakeControlLook's side of it: its picture holder and its test, found by name in the add-on's image.
static bool sPillSymbolsLooked = false;
static void (*sBeginChain)(bool (*)(BMenu*)) = NULL;
static void (*sAddTile)(BBitmap*, BRect) = NULL;
static bool (*sWantsTile)(BMenu*) = NULL;
static bool (*sCustomLook)() = NULL;
static bool (*sPillMenu)(BMenu*, rgb_color*, rgb_color*) = NULL;
static bool (*sArrowHidden)(BMenu*, BMenuItem*) = NULL;
static bool (*sGoesLeft)(BMenu*) = NULL;
static void (*sDrawRaised)(BView*, BRect, float, uint32, uint32, int, int) = NULL;
static void (*sPillColors)(rgb_color*, rgb_color*, rgb_color*, rgb_color*, rgb_color*) = NULL;


// Whether a menu holds nothing but Tracker's own items (and separators).
static bool
OnlyOurItems(BMenu* menu)
{
	for (int32 i = 0; i < menu->CountItems(); i++) {
		BMenuItem* item = menu->ItemAt(i);
		if (dynamic_cast<SnakeMenuItem*>(item) == NULL && dynamic_cast<BSeparatorItem*>(item) == NULL
			// the Deskbar's window menus: a window's own item, which draws itself in the pill's colours
			&& strstr(typeid(*item).name(), "TWindowMenuItem") == NULL
			// and the Deskbar's programs, whose headers are pills of their own
			&& strstr(typeid(*item).name(), "TTeamMenuItem") == NULL)
			return false;
	}
	return true;
}


static void
FindPillSymbols()
{
	if (sPillSymbolsLooked)
		return;
	sPillSymbolsLooked = true;
	image_info info;
	int32 cookie = 0;
	while (get_next_image_info(B_CURRENT_TEAM, &cookie, &info) == B_OK) {
		if (strstr(info.name, "SnakeControlLook") == NULL)
			continue;
		get_image_symbol(info.id, "snake_begin_menu_chain", B_SYMBOL_TYPE_TEXT, (void**)&sBeginChain);
		get_image_symbol(info.id, "snake_add_menu_tile", B_SYMBOL_TYPE_TEXT, (void**)&sAddTile);
		get_image_symbol(info.id, "snake_wants_tile", B_SYMBOL_TYPE_TEXT, (void**)&sWantsTile);
		get_image_symbol(info.id, "snake_custom_look", B_SYMBOL_TYPE_TEXT, (void**)&sCustomLook);
		get_image_symbol(info.id, "snake_pill_menu", B_SYMBOL_TYPE_TEXT, (void**)&sPillMenu);
		get_image_symbol(info.id, "snake_arrow_hidden", B_SYMBOL_TYPE_TEXT, (void**)&sArrowHidden);
		get_image_symbol(info.id, "snake_menu_goes_left", B_SYMBOL_TYPE_TEXT, (void**)&sGoesLeft);
		get_image_symbol(info.id, "snake_draw_raised", B_SYMBOL_TYPE_TEXT, (void**)&sDrawRaised);
		get_image_symbol(info.id, "snake_pill_colors", B_SYMBOL_TYPE_TEXT, (void**)&sPillColors);
		break;
	}
}


// Whether the preference "Raised Snake look for Tracker and Deskbar" is on, from Tracker's settings file (read again every couple of
// seconds). On when the file or the line is not there.
static bool
SnakeLookSetting()
{
	static bool value = true;
	static bigtime_t checked = -10000000;
	const bigtime_t now = system_time();
	if (now - checked < 2000000)
		return value;
	checked = now;
	bool on = true;
	BPath path;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &path) == B_OK && path.Append("Tracker/SnakeSettings") == B_OK) {
		FILE* file = fopen(path.Path(), "r");
		if (file != NULL) {
			char line[256];
			while (fgets(line, sizeof(line), file) != NULL) {
				if (strncmp(line, "SnakeLook ", 10) == 0) {
					on = strncmp(line + 10, "off", 3) != 0 && strncmp(line + 10, "0", 1) != 0
						&& strncmp(line + 10, "false", 5) != 0;
					break;
				}
			}
			fclose(file);
		}
	}
	value = on;
	return value;
}


// Tracker and the Deskbar have the Snake look (the pill menus, the snake trail from the header) whichever control look the system
// has chosen: when it is not the Snake one, they load the Snake control look themselves and use it in their own program only (the
// other programs keep the system's). Called first thing in a program's constructor, before any menu is made. Not done when the
// preference "Raised Snake look for Tracker and Deskbar" is off, or when the Snake control look is not installed.
void
InstallSnakeLook()
{
	image_info info;
	int32 cookie = 0;
	while (get_next_image_info(B_CURRENT_TEAM, &cookie, &info) == B_OK) {
		if (strstr(info.name, "SnakeControlLook") != NULL)
			return;		// (the system's look is the Snake one already)
	}

	BPath settingsPath;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &settingsPath) == B_OK
		&& settingsPath.Append("Tracker/SnakeSettings") == B_OK) {
		FILE* file = fopen(settingsPath.Path(), "r");
		if (file != NULL) {
			char line[256];
			while (fgets(line, sizeof(line), file) != NULL) {
				if (strncmp(line, "SnakeLook ", 10) == 0
					&& (strncmp(line + 10, "off", 3) == 0 || strncmp(line + 10, "0", 1) == 0
						|| strncmp(line + 10, "false", 5) == 0)) {
					fclose(file);
					return;
				}
			}
			fclose(file);
		}
	}

	static const directory_which kDirectories[] = { B_USER_NONPACKAGED_ADDONS_DIRECTORY, B_USER_ADDONS_DIRECTORY,
		B_SYSTEM_NONPACKAGED_ADDONS_DIRECTORY, B_SYSTEM_ADDONS_DIRECTORY };
	for (size_t i = 0; i < sizeof(kDirectories) / sizeof(kDirectories[0]); i++) {
		BPath path;
		if (find_directory(kDirectories[i], &path) != B_OK || path.Append("control_look/SnakeControlLook") != B_OK
			|| !BEntry(path.Path()).Exists())
			continue;
		image_id image = load_add_on(path.Path());
		if (image < 0)
			continue;
		BControlLook* (*instantiate)(image_id) = NULL;
		if (get_image_symbol(image, "instantiate_control_look", B_SYMBOL_TYPE_TEXT, (void**)&instantiate) == B_OK
			&& instantiate != NULL) {
			BControlLook* look = instantiate(image);
			if (look != NULL) {
				be_control_look = look;
				return;
			}
		}
		unload_add_on(image);
	}
}


bool
CustomLook()
{
	// the Snake look of Tracker, the Deskbar and their menus is a preference (Windows > "Snake look for Tracker and Deskbar"):
	// the control look knows it (it reads the preference's file every so often, in every program)
	FindPillSymbols();
	if (sCustomLook != NULL)
		return sCustomLook();
	// (no Snake control look in this program, hDesktop with the look off: the preference's file says)
	return SnakeLookSetting();
}


void
BeginMenuChain()
{
	if (!CustomLook())
		return;
	FindPillSymbols();
	if (sBeginChain == NULL || sPillMenu == NULL || sAddTile == NULL)
		return;
	sBeginChain(OnlyOurItems);
}


bool
WantsMenuTile(BMenu* menu)
{
	if (!CustomLook())
		return false;
	FindPillSymbols();
	return sWantsTile != NULL && sAddTile != NULL && sWantsTile(menu);
}


// Some drivers draw the mouse pointer into the screen itself, and it is then part of a captured picture, whatever is asked of
// BScreen (it shows as a white speck in a rounded corner of the menu that opens at the pointer). The picture is mended
// where the pointer is, line by line from the pixels on either side of it.
static void
EraseCursor(BBitmap* bitmap, const BRect& rect)
{
	if (bitmap->ColorSpace() != B_RGB32 && bitmap->ColorSpace() != B_RGBA32)
		return;
	BPoint where;
	uint32 buttons;
	if (get_mouse(&where, &buttons) != B_OK)
		return;
	int32 cursorWidth = 32, cursorHeight = 32;
	BPoint hotSpot(0, 0);
	BBitmap* cursor = NULL;
	if (get_mouse_bitmap(&cursor, &hotSpot) == B_OK && cursor != NULL) {
		cursorWidth = (int32)cursor->Bounds().Width() + 1;
		cursorHeight = (int32)cursor->Bounds().Height() + 1;
	}
	delete cursor;

	const int32 width = (int32)bitmap->Bounds().Width() + 1, height = (int32)bitmap->Bounds().Height() + 1;
	const int32 left = (int32)floorf(where.x - hotSpot.x - rect.left) - 1;
	const int32 top = (int32)floorf(where.y - hotSpot.y - rect.top) - 1;
	const int32 right = left + cursorWidth + 1, bottom = top + cursorHeight + 1;
	const int32 y0 = std::max(top, (int32)0), y1 = std::min(bottom, height - 1);
	if (left > width - 1 || right < 0 || y0 > y1)
		return;

	uint8* bits = (uint8*)bitmap->Bits();
	const int32 stride = bitmap->BytesPerRow();
	const int32 x0 = std::max(left, (int32)0), x1 = std::min(right, width - 1);
	for (int32 y = y0; y <= y1; y++) {
		uint8* row = bits + y * stride;
		const bool haveLeft = left - 1 >= 0, haveRight = right + 1 <= width - 1;
		if (!haveLeft && !haveRight)
			continue;
		const uint8* from = row + (haveLeft ? left - 1 : right + 1) * 4;
		const uint8* to = row + (haveRight ? right + 1 : left - 1) * 4;
		uint8 a[4], b[4];
		memcpy(a, from, 4);
		memcpy(b, to, 4);
		for (int32 x = x0; x <= x1; x++) {
			const float t = right > left ? (float)(x - left) / (float)(right - left) : 0.0f;
			for (int k = 0; k < 4; k++)
				row[x * 4 + k] = (uint8)(a[k] + (b[k] - a[k]) * t + 0.5f);
		}
	}
}


// The desktop spans every monitor: the first screen's frame is only the first monitor, and a menu on the second one has
// nothing of it to be captured from. (Screens are walked as the Workspaces app does.)
static BRect
DesktopFrame()
{
	BScreen screen(B_MAIN_SCREEN_ID);
	BRect frame = screen.Frame();
	for (int32 i = 0; i < 16 && screen.SetToNext() == B_OK; i++)
		frame = frame | screen.Frame();
	return frame;
}


// The monitor a point is on (the first one when it is on none).
static BRect
MonitorFrameAt(BPoint where)
{
	BScreen screen(B_MAIN_SCREEN_ID);
	const BRect first = screen.Frame();
	if (first.Contains(where))
		return first;
	for (int32 i = 0; i < 16 && screen.SetToNext() == B_OK; i++) {
		if (screen.Frame().Contains(where))
			return screen.Frame();
	}
	return first;
}


void
CaptureMenuTile(BRect region)
{
	FindPillSymbols();
	if (sAddTile == NULL)
		return;
	BScreen screen(B_MAIN_SCREEN_ID);
	if (!screen.IsValid())
		return;
	// (whole pixels, inside the desktop)
	BRect rect(floorf(region.left), floorf(region.top), ceilf(region.right), ceilf(region.bottom));
	rect = rect & DesktopFrame();
	if (!rect.IsValid())
		return;
	BBitmap* bitmap = NULL;
	if (screen.GetBitmap(&bitmap, false, &rect) != B_OK || bitmap == NULL)
		return;
	EraseCursor(bitmap, rect);
	sAddTile(bitmap, rect);	// (it takes the picture)
}


// The part of the screen that a menu will cover when it opens with its top left at \a where (a popup menu, the
// Deskbar's leaf menu): its size is the one it asks for, and the screen pushes it back in. A few pixels more all round
// make up for the border of the window.
static BRect
PredictRootRect(BMenu* menu, BPoint where)
{
	float width = 250, height = 300;
	if (menu != NULL)
		menu->GetPreferredSize(&width, &height);
	BRect frame = MonitorFrameAt(where);
	float left = std::min(where.x, frame.right + 1 - width);
	float top = std::min(where.y, frame.bottom + 1 - height);
	left = std::max(left, frame.left);
	top = std::max(top, frame.top);
	BRect rect(left - 8, top - 8, left + width + 48, top + height + 48);
	// A menu that hangs off another one's window (the Deskbar's window menus) is put on the other side of it when there is no
	// room: that place is included. (The size a menu asks for before it is attached is a little short of what it gets: more
	// room right and below.)
	BMenu* super = menu != NULL ? menu->Supermenu() : NULL;
	if (super != NULL && super->Window() != NULL) {
		const BRect parent = super->Window()->Frame();
		rect = rect | BRect(parent.left - width - 8, top - 8, parent.left + 48, top + height + 48);
	}
	return rect & frame;
}


void
CaptureRootTile(BMenu* menu, BPoint where)
{
	if (WantsMenuTile(menu))
		CaptureMenuTile(PredictRootRect(menu, where));
}


void
CaptureMenuBackdrop(BMenu* menu, BPoint where)
{
	BeginMenuChain();
	CaptureRootTile(menu, where);
}


// A submenu that is about to open beside its parent's row: the screen behind it (to the right of the parent, or to the left
// when there is no room), the way a BMenu places it.
void
CaptureSubmenuTile(BMenu* submenu)
{
	BMenu* parent = submenu->Supermenu();
	BMenuItem* item = submenu->Superitem();
	if (parent == NULL || item == NULL || parent->Window() == NULL || !WantsMenuTile(submenu))
		return;
	float width = 200, height = 300;
	submenu->GetPreferredSize(&width, &height);
	if (dynamic_cast<BMenuBar*>(parent) != NULL) {
		// a menu under the title of a menu bar (File, Window, ...) opens below the title: the screen there, a little more all
		// round (the Deskbar's own bar has its menus captured as they open)
		if (strstr(typeid(*parent).name(), "TBarMenuBar") != NULL)
			return;
		const BRect title = parent->ConvertToScreen(item->Frame());
		const BRect barFrame = parent->ConvertToScreen(parent->Bounds());
		const BRect area(title.left - 8, barFrame.bottom - 8, title.left + width + 48, barFrame.bottom + height + 48);
		CaptureMenuTile(area & MonitorFrameAt(title.LeftTop()));
		return;
	}
	const BRect parentFrame = parent->Window()->Frame();
	const BRect row = parent->ConvertToScreen(item->Frame());
	const BRect frame = MonitorFrameAt(BPoint(parentFrame.left, row.top));
	// BMenu puts a submenu to the right of its parent's row, but to the left when it would not fit, and when the parent itself
	// was put to the left (a chain of menus that once turned left goes on to the left: BMenu::_CalcFrame); a menu that would
	// then run off the screen's left edge is moved back to 6 pixels from it, over its parent.
	bool shiftedLeft = false;
	BMenu* grandparent = parent->Supermenu();
	if (grandparent != NULL && dynamic_cast<BMenuBar*>(grandparent) == NULL && grandparent->Window() != NULL)
		shiftedLeft = parentFrame.left < grandparent->Window()->Frame().left;
	else if (grandparent == NULL)
		shiftedLeft = parentFrame.right >= frame.right - 1;
	if (OpensLeft(submenu))
		shiftedLeft = true;
	float left, right;
	if (!shiftedLeft && parentFrame.right + 1 + width <= frame.right + 1) {
		// to the right, and a little over the parent (the pill look overlaps it)
		left = parentFrame.right - 40;
		right = parentFrame.right + 1 + width + 8;
	} else {
		float menuLeft = parentFrame.left - width - 1;
		if (menuLeft < frame.left)
			menuLeft = frame.left + 6;
		left = menuLeft - 8;
		right = std::max(parentFrame.left + 40, menuLeft + width + 8);
	}
	float top = row.top - 8;
	if (row.top + height > frame.bottom + 1)
		top = frame.bottom + 1 - height - 8;
	CaptureMenuTile(BRect(left, std::max(top, frame.top), right, std::min(top + height + 16, frame.bottom)));
}


bool
PillMenu(BMenu* menu, rgb_color* fill, rgb_color* text)
{
	if (!CustomLook())
		return false;
	FindPillSymbols();
	return sPillMenu != NULL && menu != NULL && sPillMenu(menu, fill, text);
}


bool
PillColors(rgb_color* fill, rgb_color* hot, rgb_color* box, rgb_color* text, rgb_color* boxText)
{
	if (!CustomLook())
		return false;
	FindPillSymbols();
	if (sPillColors == NULL)
		return false;
	sPillColors(fill, hot, box, text, boxText);
	return true;
}


bool
DrawRaised(BView* view, BRect rect, float radius, uint32 round, uint32 closed, int openFrom, int openTo)
{
	if (!CustomLook())
		return false;
	FindPillSymbols();
	if (sDrawRaised == NULL)
		return false;
	sDrawRaised(view, rect, radius, round, closed, openFrom, openTo);
	return true;
}


bool
OpensLeft(BMenu* menu)
{
	FindPillSymbols();
	return sGoesLeft != NULL && sGoesLeft(menu);
}


BPoint
LeftOpening(BMenu* menu, BPoint stock)
{
	// (BMenu puts a submenu right of its parent's row unless it does not fit; the Deskbar at the right of the screen has all
	// of its menus go to the left, so the place is given from the row's left edge: BMenu::_CalcFrame() puts a menu that
	// turned left there as well)
	BMenu* parent = menu->Supermenu();
	BMenuItem* item = menu->Superitem();
	if (parent == NULL || item == NULL || parent->Window() == NULL || dynamic_cast<BMenuBar*>(parent) != NULL
		|| BPrivate::MenuPrivate(parent).Layout() != B_ITEMS_IN_COLUMN || !OpensLeft(menu))
		return stock;
	BPoint left = item->Frame().LeftTop();
	parent->ConvertToScreen(&left);
	stock.x = left.x - menu->Bounds().Width() - 1;
	return stock;
}


bool
ArrowHidden(BMenu* menu, BMenuItem* item)
{
	FindPillSymbols();
	return sArrowHidden != NULL && sArrowHidden(menu, item);
}


}	// namespace SnakeSelector
