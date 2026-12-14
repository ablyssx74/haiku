// The ocean theme of "Animated Desktop" (see SnakeOceanMenu.h).
#include "SnakeOceanMenu.h"

#include <Catalog.h>
#include <CheckBox.h>
#include <LayoutBuilder.h>
#include <Path.h>
#include <Message.h>
#include <FindDirectory.h>
#include <File.h>
#include <StringView.h>

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "SnakeOceanMenu"

#if __GNUC__ >= 4

#include <Application.h>
#include <Bitmap.h>
#include <Entry.h>
#include <File.h>
#include <FindDirectory.h>
#include <Font.h>
#include <MessageRunner.h>
#include <OS.h>
#include <Path.h>
#include <Roster.h>
#include <Screen.h>
#include <String.h>
#include <TranslationUtils.h>
#include <View.h>
#include <Window.h>

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <algorithm>

#include "Commands.h"
#include "FSClipboard.h"
#include "SnakeSettingsWindow.h"

namespace BPrivate {

namespace {

const uint32 kTick = 'soTk';
const int kItems = 7;
const int kFrames = 10;
const float kWide = 300, kHigh = 244;       // BeZilla, as drawn
const float kReach = 150;                   // from the click to the bubbles
const float kCloseTime = 0.3f;

enum { kNewFolderItem, kHomeItem, kPasteItem, kCleanUpItem, kBackgroundsItem, kSettingsItem, kMoreItem };

struct Bubble {
	const char* label;
	float angle, radius;        // where (degrees from the click, for BeZilla on its left) and how large
};

const Bubble kBubbles[kItems] = {
	{ "New folder", -106, 45 }, { "Home", -68, 36 }, { "Paste", -31, 36 }, { "Clean up", 7, 42 },
	{ "Backgrounds", 46, 48 }, { "Settings", 86, 40 }, { "More\xE2\x80\xA6", 124, 33 }
};

float
Clamp(float value, float least, float most)
{
	return value < least ? least : value > most ? most : value;
}

// out, a little past, and back
float
Spring(float t)
{
	t = Clamp(t, 0, 1) - 1;
	return 1 + t * t * (2.7f * t + 1.7f);
}


class OceanView : public BView {
public:
	// click, left, top: on the screen; side: 1 BeZilla on the click's left, -1 on its right
	OceanView(BRect frame, BBitmap* behind, BPoint click, float side, BPoint where, const BMessenger& window,
		const BMessenger& poseView)
		:
		BView(frame, "ocean", B_FOLLOW_ALL, B_WILL_DRAW),
		fBehind(behind),
		fPicture(NULL),
		fDrawer(NULL),
		fRunner(NULL),
		fClick(click),
		fWhere(where),
		fSide(side),
		fOpened(0),
		fClosing(0),
		fHover(-1),
		fChosen(-1),
		fWindow(window),
		fPoseView(poseView),
		fCanPaste(FSClipboardHasRefs())
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		for (int i = 0; i < kFrames; i++) {
			char path[200];
			snprintf(path, sizeof(path), "/boot/system/data/AnimatedWallpapers/Clouds and Animals/bezilla/%02d.png", i + 1);
			fFrame[i] = BTranslationUtils::GetBitmapFile(path);
			// (its pictures look to the left: on the click's left it is turned to look at the click)
			if (fFrame[i] != NULL && fSide > 0)
				Mirror(fFrame[i]);
		}
	}

	virtual ~OceanView()
	{
		delete fRunner;
		delete fPicture;
		delete fBehind;
		for (int i = 0; i < kFrames; i++)
			delete fFrame[i];
	}

	bool HasPictures() const { return fFrame[0] != NULL; }

	virtual void AttachedToWindow()
	{
		fPicture = new BBitmap(Bounds(), B_RGB32, true);
		if (fPicture->InitCheck() == B_OK) {
			fDrawer = new BView(Bounds(), "picture", B_FOLLOW_NONE, B_SUBPIXEL_PRECISE);
			fPicture->AddChild(fDrawer);
		}
		SetEventMask(B_POINTER_EVENTS | B_KEYBOARD_EVENTS, B_NO_POINTER_HISTORY);
		fOpened = system_time();
		BMessage tick(kTick);
		fRunner = new BMessageRunner(BMessenger(this), &tick, 33000);
		Compose();
	}

	virtual void MessageReceived(BMessage* message)
	{
		if (message->what != kTick) {
			BView::MessageReceived(message);
			return;
		}
		if (fClosing != 0 && (system_time() - fClosing) / 1e6f >= kCloseTime) {
			Finish();
			return;
		}
		Compose();
		Draw(Bounds());
	}

	virtual void Draw(BRect)
	{
		if (fPicture != NULL)
			DrawBitmap(fPicture, B_ORIGIN);
	}

	virtual void MouseMoved(BPoint where, uint32, const BMessage*)
	{
		fHover = ItemAt(where);
	}

	virtual void MouseDown(BPoint where)
	{
		if (fClosing != 0)
			return;
		const int item = ItemAt(where);
		if (item < 0)
			Close(-1);
		else if (Usable(item))
			Close(item);
	}

	virtual void MouseUp(BPoint where)
	{
		// (the button held from the opening click, and let go on a bubble, chooses it, as in any menu)
		const int item = ItemAt(where);
		if (fClosing == 0 && item >= 0 && Usable(item) && system_time() - fOpened > 350000)
			Close(item);
	}

	virtual void KeyDown(const char* bytes, int32 count)
	{
		if (count > 0 && bytes[0] == B_ESCAPE)
			Close(-1);
	}

	// goes under; item: what was chosen (-1: nothing), done when it is gone
	void Close(int item)
	{
		if (fClosing != 0)
			return;
		fChosen = item;
		fClosing = system_time();
	}

private:
	static void Mirror(BBitmap* picture)
	{
		const int width = picture->Bounds().IntegerWidth() + 1, height = picture->Bounds().IntegerHeight() + 1;
		if (picture->ColorSpace() != B_RGBA32 && picture->ColorSpace() != B_RGB32)
			return;
		for (int y = 0; y < height; y++) {
			uint32* row = (uint32*)((uint8*)picture->Bits() + y * picture->BytesPerRow());
			for (int x = 0; x < width / 2; x++)
				std::swap(row[x], row[width - 1 - x]);
		}
	}

	bool Usable(int item) const { return item != kPasteItem || fCanPaste; }

	BPoint Place(int item) const
	{
		const float a = kBubbles[item].angle * 3.14159f / 180.0f;
		return BPoint(fClick.x + fSide * cosf(a) * kReach, fClick.y + sinf(a) * kReach);
	}

	int ItemAt(BPoint where) const
	{
		for (int i = 0; i < kItems; i++) {
			const BPoint at = Place(i);
			if (hypotf(where.x - at.x, where.y - at.y) <= kBubbles[i].radius + 4)
				return i;
		}
		return -1;
	}

	void Finish()
	{
		const int item = fChosen;
		switch (item) {
			case kNewFolderItem:
			{
				BMessage message(kNewFolder);
				message.AddPoint("be:invoke_origin", fWhere);
				fPoseView.SendMessage(&message);
				break;
			}
			case kHomeItem:
			{
				BPath path;
				entry_ref ref;
				if (find_directory(B_USER_DIRECTORY, &path) == B_OK && get_ref_for_path(path.Path(), &ref) == B_OK) {
					BMessage message(B_REFS_RECEIVED);
					message.AddRef("refs", &ref);
					be_app->PostMessage(&message);
				}
				break;
			}
			case kPasteItem:
				fPoseView.SendMessage(B_PASTE);
				break;
			case kCleanUpItem:
				fPoseView.SendMessage(kCleanup);
				break;
			case kBackgroundsItem:
				be_roster->Launch("application/x-vnd.Haiku-Backgrounds");
				break;
			case kSettingsItem:
				SnakeSettingsWindow::Open();
				break;
		}
		BMessenger window(fWindow);
		const BPoint where = fWhere;
		Window()->Hide();
		if (item == kMoreItem) {
			BMessage message(kSnakeOceanMore);
			message.AddPoint("where", where);
			window.SendMessage(&message);
		}
		Window()->PostMessage(B_QUIT_REQUESTED);
		delete fRunner;
		fRunner = NULL;
	}

	void Bubbly(BPoint at, float r, uint8 alpha)
	{
		BView* v = fDrawer;
		v->SetHighColor(52, 150, 200, (uint8)(alpha * 0.86f));
		v->FillEllipse(at, r, r);
		v->SetHighColor(130, 206, 240, (uint8)(alpha * 0.62f));
		v->FillEllipse(BPoint(at.x - r * 0.1f, at.y - r * 0.14f), r * 0.82f, r * 0.8f);
		v->SetHighColor(205, 240, 255, (uint8)(alpha * 0.55f));
		v->FillEllipse(BPoint(at.x - r * 0.2f, at.y - r * 0.3f), r * 0.56f, r * 0.46f);
		v->SetHighColor(255, 255, 255, (uint8)(alpha * 0.92f));
		v->FillEllipse(BPoint(at.x - r * 0.42f, at.y - r * 0.5f), r * 0.2f, r * 0.12f);
		v->SetPenSize(r > 12 ? 2.0f : 1.0f);
		v->SetHighColor(235, 251, 255, alpha);
		v->StrokeEllipse(at, r, r);
	}

	static float Part(float v) { return v - floorf(v); }

	void Compose()
	{
		if (fDrawer == NULL || !fPicture->Lock())
			return;
		BView* v = fDrawer;
		const float t = (system_time() - fOpened) / 1e6f;
		const float closing = fClosing != 0 ? Clamp((system_time() - fClosing) / 1e6f / kCloseTime, 0, 1) : 0;
		const float there = Clamp(t / 0.2f, 0, 1) * (1 - closing);
		v->SetDrawingMode(B_OP_COPY);
		v->DrawBitmap(fBehind, B_ORIGIN);
		v->SetDrawingMode(B_OP_ALPHA);
		v->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);

		// the water it comes out of
		const float water = fClick.y + 178;
		const BPoint pool(fClick.x - fSide * 165, water);
		v->SetHighColor(18, 96, 148, (uint8)(120 * there));
		v->FillEllipse(pool, 168 * (0.4f + 0.6f * there), 24);
		v->SetHighColor(40, 140, 190, (uint8)(110 * there));
		v->FillEllipse(pool, 125 * (0.4f + 0.6f * there), 16);
		v->SetPenSize(2.0f);
		for (int ring = 0; ring < 3; ring++) {
			const float p = Part(t * 0.55f + ring / 3.0f);
			v->SetHighColor(232, 250, 255, (uint8)(200 * (1 - p) * there));
			v->StrokeEllipse(pool, 55 + 130 * p, 7 + 19 * p);
		}

		// BeZilla, up out of the water (and under again when done)
		const float rise = Spring((t - 0.05f) / 0.5f) * (1 - closing * closing);
		const int number = Part(t / 7.0f) > 0.8f ? 9 : (int)(t * 7) % 8;
		const BBitmap* picture = fFrame[number] != NULL ? fFrame[number] : fFrame[0];
		if (picture != NULL && rise > 0.02f) {
			const float sunk = (1 - std::min(rise, 1.06f)) * kHigh;
			const float shown = std::min(kHigh, kHigh - sunk);
			const float mouth = fSide > 0 ? 0.74f : 0.26f;      // (how far across the picture its head is)
			const float left = fClick.x - fSide * 138 - mouth * kWide;
			const float top = water - kHigh + sunk + sinf(t * 2.1f) * 3;
			const float high = picture->Bounds().Height() + 1;
			const BRect source(0, 0, picture->Bounds().Width(), high * shown / kHigh - 1);
			v->DrawBitmap(picture, source, BRect(left, top, left + kWide - 1, water + sinf(t * 2.1f) * 3),
				B_FILTER_BITMAP_BILINEAR);
		}
		// foam where it breaks the water, and bubbles round it
		v->SetHighColor(240, 252, 255, (uint8)(170 * there));
		v->FillEllipse(BPoint(fClick.x - fSide * 132, water + 2), 62, 5);
		for (int i = 0; i < 18; i++) {
			const float p = Part(t * (0.5f + Part(i * 0.37f)) + i * 0.618f);
			const float x = pool.x + (Part(i * 0.831f) - 0.5f) * 260;
			const float strength = (t < 1.0f || fClosing != 0 ? 1.0f : 0.45f) * Clamp(t * 4, 0, 1);
			Bubbly(BPoint(x + sinf(p * 9 + i) * 3, water + 4 - p * (24 + 40 * Part(i * 0.27f))), 2 + 4 * Part(i * 0.53f),
				(uint8)(190 * (1 - p) * strength));
		}

		// the choices, as bubbles that come from its mouth
		const BPoint from(fClick.x - fSide * 115, fClick.y + 22);
		BFont font(be_bold_font);
		font.SetSize(13);
		v->SetFont(&font);
		for (int i = 0; i < kItems; i++) {
			float k = Spring((t - 0.2f - i * 0.04f) / 0.3f);
			if (t < 0.2f + i * 0.04f)
				continue;
			const bool chosen = fChosen == i, over = (fClosing == 0 && fHover == i && Usable(i)) || chosen;
			float fade = 1 - (chosen ? std::max(0.0f, closing * 2 - 1) : closing);
			BPoint at = Place(i);
			at.x = from.x + (at.x - from.x) * k;
			at.y = from.y + (at.y - from.y) * k + sinf(t * 2.3f + i * 1.7f) * 2.4f + closing * (chosen ? -14 : 36);
			const float r = kBubbles[i].radius * Clamp(k, 0.15f, 1.15f) * (over ? 1.14f : 1.0f) * (chosen ? 1 + closing * 0.35f : 1);
			const uint8 alpha = (uint8)(255 * Clamp(fade, 0, 1) * (Usable(i) ? 1.0f : 0.45f));
			// (a thread of tiny bubbles back to the click)
			for (int dot = 1; dot < 6; dot++) {
				const float u = dot / 6.0f;
				v->SetHighColor(232, 250, 255, (uint8)(alpha * 0.55f));
				v->FillEllipse(BPoint(fClick.x + (at.x - fClick.x) * u, fClick.y + (at.y - fClick.y) * u), 1.4f + u, 1.4f + u);
			}
			if (over) {
				v->SetPenSize(4.0f);
				v->SetHighColor(255, 210, 80, alpha);
				v->StrokeEllipse(at, r + 6, r + 6);
			}
			Bubbly(at, r, alpha);
			if (k > 0.6f) {
				const char* label = kBubbles[i].label;
				const float width = v->StringWidth(label);
				v->SetHighColor(255, 255, 255, (uint8)(alpha * 0.75f));
				v->DrawString(label, BPoint(at.x - width / 2 + 1, at.y + 6));
				v->SetHighColor(4, 44, 66, alpha);
				v->DrawString(label, BPoint(at.x - width / 2, at.y + 5));
			}
		}
		v->SetPenSize(2.0f);
		v->SetHighColor(255, 255, 255, (uint8)(220 * there));
		v->StrokeEllipse(fClick, 5, 5);
		v->Sync();
		fPicture->Unlock();
	}

	BBitmap* fBehind;
	BBitmap* fPicture;
	BView* fDrawer;
	BMessageRunner* fRunner;
	BBitmap* fFrame[kFrames];
	BPoint fClick, fWhere;
	float fSide;
	bigtime_t fOpened, fClosing;
	int fHover, fChosen;
	BMessenger fWindow, fPoseView;
	bool fCanPaste;
};


class OceanWindow : public BWindow {
public:
	OceanWindow(BRect frame)
		:
		BWindow(frame, "BeZilla menu", B_NO_BORDER_WINDOW_LOOK, B_FLOATING_ALL_WINDOW_FEEL,
			B_NOT_RESIZABLE | B_NOT_MOVABLE | B_NOT_ZOOMABLE | B_ASYNCHRONOUS_CONTROLS, B_CURRENT_WORKSPACE),
		fView(NULL),
		fShown(0)
	{
	}

	void Take(OceanView* view)
	{
		fView = view;
		AddChild(view);
		view->MakeFocus(true);
		fShown = system_time();
	}

	virtual void WindowActivated(bool active)
	{
		if (!active && fView != NULL && system_time() - fShown > 250000)
			fView->Close(-1);
	}

	virtual void WorkspaceActivated(int32, bool)
	{
		PostMessage(B_QUIT_REQUESTED);
	}

private:
	OceanView* fView;
	bigtime_t fShown;
};


BMessenger sOpen;

BString
SettingsFile()
{
	BPath path;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &path) != B_OK || path.Append("animated_desktop") != B_OK)
		return BString();
	return BString(path.Path());
}

}	// namespace


namespace SnakeOceanMenu {

bool
Enabled()
{
	BFile file(SettingsFile().String(), B_READ_ONLY);
	char text[128];
	const ssize_t length = file.InitCheck() == B_OK ? file.Read(text, sizeof(text) - 1) : 0;
	if (length <= 0)
		return false;
	text[length] = 0;
	return strstr(text, "bubble_menu=1") != NULL;
}


void
SetEnabled(bool on)
{
	BFile file(SettingsFile().String(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	if (file.InitCheck() == B_OK) {
		const char* text = on ? "bubble_menu=1\n" : "bubble_menu=0\n";
		file.Write(text, strlen(text));
	}
}


bool
Show(BPoint where, const BMessenger& window, const BMessenger& poseView)
{
	if (sOpen.IsValid())
		sOpen.SendMessage(B_QUIT_REQUESTED);
	BScreen screen(B_MAIN_SCREEN_ID);
	const BRect all = screen.Frame();
	// BeZilla on the click's left, or on its right near the screen's left edge
	const float side = where.x - all.left < 420 ? -1.0f : 1.0f;
	const float behind = 430, ahead = 220, above = 215, below = 215;
	BRect frame(where.x - (side > 0 ? behind : ahead), where.y - above, where.x + (side > 0 ? ahead : behind), where.y + below);
	// (all of it on the screen: the whole menu moves in from an edge)
	if (frame.left < all.left)
		frame.OffsetBy(all.left - frame.left, 0);
	if (frame.right > all.right)
		frame.OffsetBy(all.right - frame.right, 0);
	if (frame.top < all.top)
		frame.OffsetBy(0, all.top - frame.top);
	if (frame.bottom > all.bottom)
		frame.OffsetBy(0, all.bottom - frame.bottom);
	frame.Set(floorf(frame.left), floorf(frame.top), floorf(frame.right), floorf(frame.bottom));
	const BPoint click(side > 0 ? behind : ahead, above);      // (in the window's own coordinates)

	// what is behind is taken before the window is there: it is its backdrop, so that only the menu shows
	BBitmap* backdrop = NULL;
	BRect area = frame;
	if (screen.GetBitmap(&backdrop, false, &area) != B_OK || backdrop == NULL) {
		delete backdrop;
		return false;
	}
	OceanWindow* menu = new OceanWindow(frame);
	OceanView* view = new OceanView(menu->Bounds(), backdrop, click, side, where, window, poseView);
	if (!view->HasPictures()) {
		delete view;
		menu->Lock();
		menu->Quit();
		return false;
	}
	menu->Take(view);
	sOpen = BMessenger(menu);
	menu->Show();
	return true;
}

}	// namespace SnakeOceanMenu

}	// namespace BPrivate

#else	// 32-bit Haiku: not there

namespace BPrivate {
namespace SnakeOceanMenu {
bool Enabled() { return false; }
void SetEnabled(bool) {}
bool Show(BPoint, const BMessenger&, const BMessenger&) { return false; }
}
}

#endif


namespace BPrivate {

static const uint32 kMenuBox = 'soMb';
static const uint32 kPierBox = 'soPb';
static const int32 kOceanTheme = 7;       // (shell/shell_types.h of the Deskbar: kThemeOcean)


static bool
SettingsFileAt(BPath& path, const char* name)
{
	return find_directory(B_USER_SETTINGS_DIRECTORY, &path) == B_OK && path.Append(name) == B_OK;
}


// The shell themes' settings, the Deskbar's own file; before there is one, hDesktop's, which the Deskbar would take over.
static void
ReadThemes(BMessage& settings)
{
	BPath path;
	BFile file;
	if (SettingsFileAt(path, "snaketracker_shell") && file.SetTo(path.Path(), B_READ_ONLY) == B_OK
		&& settings.Unflatten(&file) == B_OK)
		return;
	settings.MakeEmpty();
	if (SettingsFileAt(path, "hdesktop_settings") && file.SetTo(path.Path(), B_READ_ONLY) == B_OK
		&& settings.Unflatten(&file) != B_OK)
		settings.MakeEmpty();
}


static bool
PierChosen()
{
	BMessage settings;
	ReadThemes(settings);
	return settings.GetInt32("theme", 0) == kOceanTheme;
}


// Puts the pier in the Deskbar's place, or gives back the theme there was before it. The Deskbar sees the file change.
static void
ChoosePier(bool on)
{
	BMessage settings;
	ReadThemes(settings);
	const int32 theme = settings.GetInt32("theme", 0);
	if (on == (theme == kOceanTheme))
		return;
	int32 wanted = on ? kOceanTheme : settings.GetInt32("theme_before_pier", 0);
	if (on) {
		settings.RemoveName("theme_before_pier");
		settings.AddInt32("theme_before_pier", theme);
	}
	settings.RemoveName("theme");
	settings.AddInt32("theme", wanted);
	BPath path;
	if (SettingsFileAt(path, "snaketracker_shell")) {
		BFile file(path.Path(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
		if (file.InitCheck() == B_OK)
			settings.Flatten(&file);
	}
}


SnakeOceanView::SnakeOceanView()
	:
	BGroupView("animated desktop", B_VERTICAL)
{
	fPierBox = new BCheckBox("pier", B_TRANSLATE("The pier in place of the Deskbar"), new BMessage(kPierBox));
	fMenuBox = new BCheckBox("bubble menu", B_TRANSLATE("BeZilla bubble menu on the Desktop"), new BMessage(kMenuBox));
	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
		.Add(new BStringView("unfinished", B_TRANSLATE("This is in the works...")))
		.Add(new BStringView("theme", B_TRANSLATE("Theme: Ocean")))
		.Add(fPierBox)
		.Add(new BStringView("pier1", B_TRANSLATE("Along the bottom of the screen: a ship's wheel for the menu, a boat for each")))
		.Add(new BStringView("pier2", B_TRANSLATE("running program, the tray and the clock by a lighthouse. While hDesktop runs,")))
		.Add(new BStringView("pier3", B_TRANSLATE("its own look is shown instead.")))
		.Add(fMenuBox)
		.Add(new BStringView("what", B_TRANSLATE("A right-click on the Desktop brings BeZilla up beside the pointer,")))
		.Add(new BStringView("what2", B_TRANSLATE("with the choices in bubbles. \"More\xE2\x80\xA6\" opens the usual menu.")))
		.AddGlue()
		.SetInsets(B_USE_WINDOW_INSETS);
}


void
SnakeOceanView::AttachedToWindow()
{
	BGroupView::AttachedToWindow();
	fPierBox->SetTarget(this);
	fPierBox->SetValue(PierChosen());
	fMenuBox->SetTarget(this);
	fMenuBox->SetValue(SnakeOceanMenu::Enabled());
}


void
SnakeOceanView::MessageReceived(BMessage* message)
{
	if (message->what == kPierBox)
		ChoosePier(fPierBox->Value() != 0);
	else if (message->what == kMenuBox)
		SnakeOceanMenu::SetEnabled(fMenuBox->Value() != 0);
	else
		BGroupView::MessageReceived(message);
}

}	// namespace BPrivate
