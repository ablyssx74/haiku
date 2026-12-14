// The "Icon Credits" window (see SnakeIconCredits.h). Plain C++ that gcc 2 takes: it is part of the 32-bit libtracker too.
#include "SnakeIconCredits.h"

#include <Bitmap.h>
#include <Catalog.h>
#include <Directory.h>
#include <Entry.h>
#include <Font.h>
#include <FindDirectory.h>
#include <GradientLinear.h>
#include <Path.h>
#include <Screen.h>
#include <ScrollBar.h>
#include <ScrollView.h>
#include <String.h>
#include <TranslationUtils.h>
#include <View.h>
#include <Window.h>

#include <algorithm>
#include <math.h>
#include <stdio.h>
#include <string.h>

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "SnakeIconCredits"

namespace BPrivate {

struct Credit {
	const char* folder;		// the picture's folder in the scene (its first frame is shown)
	const char* name;
};

struct Section {
	const char* title;
	const char* by;			// what "by ..." says on the cards
	const char* note;
	const Credit* credits;
	int count;
};

static const Credit kArti[] = {
	{ "hare", "Hare" }, { "panda", "Panda" }, { "swan", "Swan" }, { "ufo", "UFO" }, { "plane", "Airplane" }
};

static const Credit kZuMi[] = {
	{ "frog", "Frog" }, { "turtle", "Turtle" }, { "fetch", "Fetch" }, { "duck", "Rubber duck" },
	{ "cardinal", "Cardinal" }, { "butterfly", "Butterfly" }, { "paperplane", "Paper plane" },
	{ "yeti", "Abominable snowman" }, { "bezilla", "BeZilla" }
};

static const Credit kSurfers[] = {
	{ "gnome", "Surfing gnome" }, { "netsurf", "Surfing monkey" }
};

static const Credit kHaiku[] = {
	{ "dove", "Dove" }, { "dog", "Dog" }
};

static const Credit kOwn[] = {
	{ "bird", "Birds" }, { "cloud", "Clouds" }, { "elephant", "Elephant" }, { "fish", "Fish" }
};

#if __GNUC__ >= 4
// (the pictures of Desktop Portals, which is there on 64-bit Haiku only: a folder starting "space/" is a picture beside it)
static const Credit kNasa[] = {
	{ "space/cassiopeia-a.jpg", "Cassiopeia A" }, { "space/cygnus-loop.jpg", "Cygnus Loop" },
	{ "space/kepler.jpg", "Kepler's remnant" }
};
#endif

static const Section kSections[] = {
	{ "Arti", "Arti", "Icons of the HVIF Store (hvif-store.art), MIT license", kArti, 5 },
	{ "zuMi", "zuMi", "Icons of the HVIF Store (hvif-store.art), MIT license", kZuMi, 9 },
	{ "More from the HVIF Store", "HVIF Store", "The surfers: icons of the HVIF Store (hvif-store.art), MIT license",
		kSurfers, 2 },
	{ "Haiku, Inc. and contributors", "Haiku", "The dove is made from Haiku's mail_daemon icon, the dog from its Tracker "
		"icon. MIT license", kHaiku, 2 },
	{ "SnakeTracker", "SnakeTracker", "Drawn for SnakeTracker", kOwn, 4 }
#if __GNUC__ >= 4
	, { "NASA", "NASA/JPL-Caltech", "The supernova remnants of Desktop Portals (a space game): courtesy NASA/JPL-Caltech",
		kNasa, 3 }
#endif
};
static const int kSectionCount = sizeof(kSections) / sizeof(kSections[0]);

static const float kMargin = 22;
static const float kTileWidth = 112;
static const float kTileHeight = 140;
static const float kGap = 12;
static const float kIconSize = 84;


// The picture's first frame, from the scene folders (the user's own first, then the system's)
static BBitmap*
LoadFrame(const char* folder)
{
	if (strncmp(folder, "space/", 6) == 0) {
		BString file("/boot/system/apps/SnakeTracker/");
		file << folder;
		return BTranslationUtils::GetBitmap(file.String());
	}
	const directory_which places[3] = { B_USER_SETTINGS_DIRECTORY, B_SYSTEM_DATA_DIRECTORY,
		B_SYSTEM_NONPACKAGED_DATA_DIRECTORY };
	for (int i = 0; i < 3; i++) {
		BPath path;
		if (find_directory(places[i], &path) != B_OK || path.Append("AnimatedWallpapers/Clouds and Animals") != B_OK
			|| path.Append(folder) != B_OK || path.Append("01.png") != B_OK)
			continue;
		BBitmap* bitmap = BTranslationUtils::GetBitmap(path.Path());
		if (bitmap != NULL)
			return bitmap;
	}
	return NULL;
}


static bool
IsDark(rgb_color colour)
{
	return colour.red * 0.299f + colour.green * 0.587f + colour.blue * 0.114f < 128;
}


class CreditsView : public BView {
public:
	CreditsView(BRect frame)
		:
		BView(frame, "credits", B_FOLLOW_ALL, B_WILL_DRAW | B_FRAME_EVENTS | B_FULL_UPDATE_ON_RESIZE),
		fHeight(0),
		fHover(-1)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		for (int s = 0; s < kSectionCount; s++) {
			for (int i = 0; i < kSections[s].count; i++)
				fIcons[s][i] = LoadFrame(kSections[s].credits[i].folder);
		}
	}

	virtual ~CreditsView()
	{
		for (int s = 0; s < kSectionCount; s++) {
			for (int i = 0; i < kSections[s].count; i++)
				delete fIcons[s][i];
		}
	}

	virtual void AttachedToWindow()
	{
		_Scroll();
	}

	virtual void FrameResized(float, float)
	{
		_Scroll();
		Invalidate();
	}

	virtual void MouseMoved(BPoint where, uint32, const BMessage*)
	{
		const int hover = _TileAt(where);
		if (hover != fHover) {
			fHover = hover;
			Invalidate();
		}
	}

	virtual void MouseUp(BPoint) {}

	virtual void Draw(BRect update)
	{
		const BRect bounds = Bounds();
		const rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
		const rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
		const rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
		const bool dark = IsDark(panel);

		SetHighColor(panel);
		FillRect(update);

		// the head: a soft wash of the accent colour fading into the panel, the title and a line under it
		const float headHeight = _HeadHeight();
		BGradientLinear wash(BPoint(0, 0), BPoint(0, headHeight));
		wash.AddColor(tint_color(accent, dark ? B_DARKEN_2_TINT : B_LIGHTEN_1_TINT), 0);
		wash.AddColor(panel, 255);
		FillRect(BRect(0, 0, bounds.right, headHeight), wash);

		BFont title(be_bold_font);
		title.SetSize(26);
		SetFont(&title);
		SetHighColor(text);
		font_height fh;
		title.GetHeight(&fh);
		DrawString(B_TRANSLATE("Icon Credits"), BPoint(kMargin, 18 + fh.ascent));

		BFont small(be_plain_font);
		small.SetSize(12);
		SetFont(&small);
		SetHighColor(tint_color(text, dark ? B_DARKEN_1_TINT : B_LIGHTEN_1_TINT));
		_Wrapped(B_TRANSLATE("The doodles that walk, fly and drift over the Desktop are made from the icons of these artists, "
			"all under the MIT license. Thank you!"), kMargin, 18 + fh.ascent + fh.descent + 18, bounds.Width() - 2 * kMargin);

		// the sections
		const int columns = _Columns();
		float y = headHeight;
		int tile = 0;
		for (int s = 0; s < kSectionCount; s++) {
			BFont heading(be_bold_font);
			heading.SetSize(16);
			SetFont(&heading);
			SetHighColor(text);
			heading.GetHeight(&fh);
			DrawString(kSections[s].title, BPoint(kMargin, y + 6 + fh.ascent));
			SetHighColor(accent);
			FillRoundRect(BRect(kMargin, y + 30, kMargin + 38, y + 32), 1, 1);
			SetFont(&small);
			SetHighColor(tint_color(text, dark ? B_DARKEN_1_TINT : B_LIGHTEN_1_TINT));
			_Wrapped(kSections[s].note, kMargin, y + 36 + 11, bounds.Width() - 2 * kMargin);
			y += 36 + 11 + _Lines(kSections[s].note, bounds.Width() - 2 * kMargin) * 15 + 8;

			for (int i = 0; i < kSections[s].count; i++, tile++) {
				const int column = i % columns, row = i / columns;
				const BRect cell(kMargin + column * (kTileWidth + kGap), y + row * (kTileHeight + kGap),
					kMargin + column * (kTileWidth + kGap) + kTileWidth, y + row * (kTileHeight + kGap) + kTileHeight);
				if (cell.Intersects(update))
					_DrawTile(cell, s, i, tile == fHover, text, accent, panel, dark);
			}
			const int rows = (kSections[s].count + columns - 1) / columns;
			y += rows * (kTileHeight + kGap) + 14;
		}

		// the foot
		SetFont(&small);
		SetHighColor(tint_color(text, dark ? B_DARKEN_1_TINT : B_LIGHTEN_1_TINT));
		_Wrapped(B_TRANSLATE("The shapes were moved, turned and redrawn in parts to make the frames. The snowman's arms and "
			"hands, the flapping wings of the swan and the duck, and the ball poses of Fetch are SnakeTracker's own."),
			kMargin, y + 10, bounds.Width() - 2 * kMargin);
	}

	virtual void GetPreferredSize(float* width, float* height)
	{
		*width = 2 * kMargin + 5 * kTileWidth + 4 * kGap;
		*height = 400;
	}

private:
	float _HeadHeight() const
	{
		return 96;
	}

	int _Columns() const
	{
		const float room = Bounds().Width() - 2 * kMargin + kGap;
		return std::max(1, (int)(room / (kTileWidth + kGap)));
	}

	// the height of everything, as laid out for the present width
	float _ContentHeight() const
	{
		const int columns = _Columns();
		const float width = Bounds().Width() - 2 * kMargin;
		float y = _HeadHeight();
		for (int s = 0; s < kSectionCount; s++) {
			y += 36 + 11 + _Lines(kSections[s].note, width) * 15 + 8;
			y += ((kSections[s].count + columns - 1) / columns) * (kTileHeight + kGap) + 14;
		}
		y += 10 + _Lines("The shapes were moved, turned and redrawn in parts to make the frames. The snowman's arms and "
			"hands, the flapping wings of the swan and the duck, and the ball poses of Fetch are SnakeTracker's own.", width)
			* 15 + 24;
		return y;
	}

	int _Lines(const char* text, float width) const
	{
		BFont small(be_plain_font);
		small.SetSize(12);
		int lines = 1;
		float used = 0;
		BString word;
		const char* p = text;
		while (*p != '\0') {
			const char* end = strchr(p, ' ');
			word.SetTo(p, end != NULL ? (int32)(end - p) : (int32)strlen(p));
			const float w = small.StringWidth(word.String()) + small.StringWidth(" ");
			if (used + w > width && used > 0) {
				lines++;
				used = 0;
			}
			used += w;
			if (end == NULL)
				break;
			p = end + 1;
		}
		return lines;
	}

	// draws the text wrapped at the width, from y (a baseline); returns the bottom
	float _Wrapped(const char* text, float x, float y, float width)
	{
		BFont font;
		GetFont(&font);
		float line = y;
		float used = 0;
		BString current;
		BString word;
		const char* p = text;
		while (*p != '\0') {
			const char* end = strchr(p, ' ');
			word.SetTo(p, end != NULL ? (int32)(end - p) : (int32)strlen(p));
			const float w = font.StringWidth(word.String()) + font.StringWidth(" ");
			if (used + w > width && used > 0) {
				DrawString(current.String(), BPoint(x, line));
				line += 15;
				current = "";
				used = 0;
			}
			current << word << " ";
			used += w;
			if (end == NULL)
				break;
			p = end + 1;
		}
		if (current.Length() > 0)
			DrawString(current.String(), BPoint(x, line));
		return line + 6;
	}

	void _DrawTile(BRect cell, int section, int index, bool hover, rgb_color text, rgb_color accent, rgb_color panel,
		bool dark)
	{
		const rgb_color fill = tint_color(panel, dark ? B_LIGHTEN_1_TINT : B_DARKEN_1_TINT);
		SetDrawingMode(B_OP_COPY);
		SetHighColor(hover ? tint_color(fill, dark ? B_LIGHTEN_1_TINT : B_DARKEN_1_TINT) : fill);
		FillRoundRect(cell, 10, 10);
		SetHighColor(hover ? accent : tint_color(panel, dark ? B_LIGHTEN_2_TINT : B_DARKEN_2_TINT));
		StrokeRoundRect(cell, 10, 10);

		const BRect icon(cell.left + (cell.Width() - kIconSize) / 2, cell.top + 12,
			cell.left + (cell.Width() + kIconSize) / 2, cell.top + 12 + kIconSize);
		BBitmap* bitmap = fIcons[section][index];
		if (bitmap != NULL) {
			SetDrawingMode(B_OP_ALPHA);
			SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
			// (a picture that is wider than high, or higher than wide, keeps its shape)
			BRect shaped = icon;
			const float wide = bitmap->Bounds().Width() + 1, high = bitmap->Bounds().Height() + 1;
			if (wide > high)
				shaped.InsetBy(0, floorf((shaped.Height() - shaped.Height() * high / wide) / 2));
			else if (high > wide)
				shaped.InsetBy(floorf((shaped.Width() - shaped.Width() * wide / high) / 2), 0);
			DrawBitmap(bitmap, bitmap->Bounds(), shaped, B_FILTER_BITMAP_BILINEAR);
			SetDrawingMode(B_OP_COPY);
		}

		BFont name(be_bold_font);
		name.SetSize(12);
		SetFont(&name);
		SetHighColor(text);
		BString label(kSections[section].credits[index].name);
		name.TruncateString(&label, B_TRUNCATE_END, cell.Width() - 12);
		DrawString(label.String(), BPoint(cell.left + (cell.Width() - name.StringWidth(label.String())) / 2,
			cell.top + 12 + kIconSize + 20));
		BFont by(be_plain_font);
		by.SetSize(11);
		SetFont(&by);
		SetHighColor(hover ? accent : tint_color(text, dark ? B_DARKEN_1_TINT : B_LIGHTEN_1_TINT));
		BString author("by ");
		author << kSections[section].by;
		by.TruncateString(&author, B_TRUNCATE_END, cell.Width() - 12);
		DrawString(author.String(), BPoint(cell.left + (cell.Width() - by.StringWidth(author.String())) / 2,
			cell.top + 12 + kIconSize + 36));
	}

	// the tile under a point, in the order they are drawn, or -1
	int _TileAt(BPoint where) const
	{
		const int columns = _Columns();
		const float width = Bounds().Width() - 2 * kMargin;
		float y = _HeadHeight();
		int tile = 0;
		for (int s = 0; s < kSectionCount; s++) {
			y += 36 + 11 + _Lines(kSections[s].note, width) * 15 + 8;
			for (int i = 0; i < kSections[s].count; i++, tile++) {
				const int column = i % columns, row = i / columns;
				const BRect cell(kMargin + column * (kTileWidth + kGap), y + row * (kTileHeight + kGap),
					kMargin + column * (kTileWidth + kGap) + kTileWidth, y + row * (kTileHeight + kGap) + kTileHeight);
				if (cell.Contains(where))
					return tile;
			}
			y += ((kSections[s].count + columns - 1) / columns) * (kTileHeight + kGap) + 14;
		}
		return -1;
	}

	void _Scroll()
	{
		BScrollBar* bar = ScrollBar(B_VERTICAL);
		if (bar == NULL)
			return;
		fHeight = _ContentHeight();
		const float room = Bounds().Height();
		bar->SetRange(0, std::max(0.0f, fHeight - room));
		bar->SetProportion(fHeight > 0 ? std::min(1.0f, room / fHeight) : 1.0f);
		bar->SetSteps(24, room);
	}

	BBitmap* fIcons[kSectionCount][12];
	float fHeight;
	int fHover;
};


class CreditsWindow : public BWindow {
public:
	static void Open()
	{
		if (sWindow != NULL) {
			if (sWindow->Lock()) {
				sWindow->SetWorkspaces(B_CURRENT_WORKSPACE);
				if (sWindow->IsHidden())
					sWindow->Show();
				sWindow->Activate();
				sWindow->Unlock();
			}
			return;
		}
		sWindow = new CreditsWindow();
		sWindow->Show();
	}

	virtual bool QuitRequested()
	{
		sWindow = NULL;
		return true;
	}

private:
	CreditsWindow()
		:
		BWindow(BRect(0, 0, 2 * kMargin + 5 * kTileWidth + 4 * kGap + B_V_SCROLL_BAR_WIDTH + 2, 640),
			B_TRANSLATE("Icon Credits"), B_TITLED_WINDOW, B_NOT_ZOOMABLE | B_CLOSE_ON_ESCAPE | B_ASYNCHRONOUS_CONTROLS)
	{
		BRect inside = Bounds();
		inside.right -= B_V_SCROLL_BAR_WIDTH;
		CreditsView* view = new CreditsView(inside);
		BScrollView* scroll = new BScrollView("scroll", view, B_FOLLOW_ALL, 0, false, true, B_NO_BORDER);
		AddChild(scroll);
		const BRect screen = BScreen(this).Frame();
		if (Bounds().Height() > screen.Height() - 100)
			ResizeTo(Bounds().Width(), screen.Height() - 100);
		SetSizeLimits(260, 4000, 240, 4000);
		CenterOnScreen();
	}

	static CreditsWindow* sWindow;
};

CreditsWindow* CreditsWindow::sWindow = NULL;


void
ShowSnakeIconCredits()
{
	CreditsWindow::Open();
}

}	// namespace BPrivate
