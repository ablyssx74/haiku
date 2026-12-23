/*
 * The Deskbar's header (the block at the top, with the SnakeTracker icon): what the Deskbar Tweaks tab of the SnakeTracker
 * Settings window sets and the Deskbar reads. The icon is a copy of the user's HVIF, SVG or PNG file in the Deskbar's settings folder; the
 * rest is in a file of its own, a flattened BMessage:
 *   "extra" int32   pixels the header is made taller than it is (0 to kHeaderMostExtra); the icon grows with it
 *   "align" int32   where the icon sits across the header: 0 left, 1 center, 2 right
 *   "valign" int32  where it sits up and down in it: 0 top, 1 center, 2 bottom
 *   "size" int32    how much of the header the icon fills, in percent (kHeaderLeastSize to 100; 100 fills it)
 *   "system" bool   the Deskbar shows the logo the system itself has there (see SystemLogoPath), not the snake or a chosen icon
 * The same tab can also give Tracker an icon of its own (an HVIF file kept as snaketracker_tracker_icon.hvif in the settings
 * folder): the Deskbar shows it for Tracker's tab, and hDesktop (if it runs) for Tracker's icon in the dock.
 */
#ifndef SNAKE_HEADER_H
#define SNAKE_HEADER_H


#include <Bitmap.h>
#include <Directory.h>
#include <InterfaceDefs.h>
#include <File.h>
#include <FindDirectory.h>
#include <Message.h>
#include <Path.h>
#include <Resources.h>
#include <View.h>

#include <math.h>
#include <unistd.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>


static const char* const kHeaderSettingsFile = "snaketracker_header";
static const char* const kHeaderIconFile = "header_icon.hvif";
static const char* const kHeaderSourceAttribute = "deskbar:source";
static const int32 kHeaderMostExtra = 64;
static const int32 kHeaderLeastSize = 30;
// (the system's logo may be made larger than its normal size, to look as it does in the stock Deskbar)
static const int32 kHeaderMostSystemSize = 300;
enum { kHeaderAlignLeft = 0, kHeaderAlignCenter = 1, kHeaderAlignRight = 2 };
enum { kHeaderAlignTop = 0, kHeaderAlignMiddle = 1, kHeaderAlignBottom = 2 };
static const char* const kTrackerIconFile = "snaketracker_tracker_icon.hvif";

// To the Deskbar: the header's icon, height or alignment, or Tracker's icon, changed.
static const uint32 kMsgHeaderChanged = 'HiCh';
// To hDesktop (the dock): Tracker's icon changed.
static const uint32 kMsgTrackerIconChanged = 'SnkI';


inline bool
HeaderSettingsPath(BPath* path)
{
	return find_directory(B_USER_SETTINGS_DIRECTORY, path) == B_OK && path->Append(kHeaderSettingsFile) == B_OK;
}


// The place of the chosen icon (the folder is made when asked to).
inline bool
HeaderIconPath(BPath* path, bool create = false)
{
	if (find_directory(B_USER_SETTINGS_DIRECTORY, path, create) != B_OK || path->Append("deskbar") != B_OK)
		return false;
	if (create && create_directory(path->Path(), 0755) != B_OK)
		return false;
	return path->Append(kHeaderIconFile) == B_OK;
}


// The place of the icon the user chose for Tracker (the settings folder itself).
inline bool
TrackerIconPath(BPath* path)
{
	return find_directory(B_USER_SETTINGS_DIRECTORY, path) == B_OK && path->Append(kTrackerIconFile) == B_OK;
}


inline void
ReadHeaderSettings(int32* extra, int32* align, int32* valign = NULL, int32* size = NULL, bool* system = NULL)
{
	if (system != NULL)
		*system = false;
	*extra = 0;
	*align = kHeaderAlignCenter;
	if (valign != NULL)
		*valign = kHeaderAlignMiddle;
	if (size != NULL)
		*size = 100;
	BPath path;
	if (!HeaderSettingsPath(&path))
		return;
	BFile file(path.Path(), B_READ_ONLY);
	BMessage saved;
	if (file.InitCheck() != B_OK || saved.Unflatten(&file) != B_OK)
		return;
	int32 number;
	if (saved.FindInt32("extra", &number) == B_OK && number >= 0 && number <= kHeaderMostExtra)
		*extra = number;
	if (saved.FindInt32("align", &number) == B_OK && number >= 0 && number <= 2)
		*align = number;
	if (valign != NULL && saved.FindInt32("valign", &number) == B_OK && number >= 0 && number <= 2)
		*valign = number;
	if (size != NULL && saved.FindInt32("size", &number) == B_OK && number >= kHeaderLeastSize && number <= kHeaderMostSystemSize)
		*size = number;
	bool flag;
	if (system != NULL && saved.FindBool("system", &flag) == B_OK)
		*system = flag;
}


inline void
WriteHeaderSettings(int32 extra, int32 align, int32 valign = kHeaderAlignMiddle, int32 size = 100, bool system = false)
{
	BPath path;
	if (!HeaderSettingsPath(&path))
		return;
	BFile file(path.Path(), B_CREATE_FILE | B_ERASE_FILE | B_WRITE_ONLY);
	if (file.InitCheck() != B_OK)
		return;
	BMessage settings;
	settings.AddInt32("extra", extra);
	settings.AddInt32("align", align);
	settings.AddInt32("valign", valign);
	settings.AddInt32("size", size);
	settings.AddBool("system", system);
	settings.Flatten(&file);
}


// Whether the panel colours are dark: the logos of the system that have a dark version are taken in that one then.
inline bool
HeaderPanelIsDark()
{
	const rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	return 0.2126f * panel.red + 0.7152f * panel.green + 0.0722f * panel.blue < 128.0f;
}


#ifdef __VOS__
// Vitruvian's header has no picture: its stock Deskbar writes "VitruvianOS" there, the "V" red and the "OS" blue. That is the
// system's logo here, drawn as the stock Deskbar draws it (at 100%), where the header's settings put it.
inline void
DrawStockVitruvianWordmark(BView* view, BRect frame, int32 percent, int32 align, int32 valign, rgb_color middle)
{
	view->PushState();
	BFont font(be_bold_font);
	font.SetSize(floorf(min_c(be_bold_font->Size() * percent / 100.0f, frame.Height() * (percent > 100 ? 0.8f : 0.62f))));
	const float wanted = font.StringWidth("VitruvianOS"), room = frame.Width() - 8;
	if (wanted > room && wanted > 0)
		font.SetSize(floorf(font.Size() * room / wanted));
	view->SetFont(&font);
	font_height height;
	font.GetHeight(&height);
	const float width = font.StringWidth("VitruvianOS");
	float x = frame.left + rintf((frame.Width() - width) / 2);
	if (align == kHeaderAlignLeft)
		x = frame.left + 6;
	else if (align == kHeaderAlignRight)
		x = frame.right - 6 - width;
	float y = frame.top + rintf((frame.Height() + height.ascent - height.descent) / 2);
	if (valign == kHeaderAlignTop)
		y = frame.top + 2 + ceilf(height.ascent);
	else if (valign == kHeaderAlignBottom)
		y = frame.bottom - 2 - ceilf(height.descent);
	view->SetDrawingMode(B_OP_OVER);
	view->SetHighColor(210, 0, 0);
	view->DrawString("V", BPoint(x, y));
	x += font.StringWidth("V");
	view->SetHighColor(middle);
	view->DrawString("itruvian", BPoint(x, y));
	x += font.StringWidth("itruvian");
	view->SetHighColor(0, 80, 200);
	view->DrawString("OS", BPoint(x, y));
	view->PopState();
}

// Stateless V\OS is an unofficial build of V\OS, and its image says so (the installer asks the same question: the script that
// installs it is there). Only there the wordmark is drawn on two lines, "V\OS" and "Unofficial" under it in small letters; on
// the regular V\OS it stays as the stock Deskbar writes it.
inline bool
IsStatelessVOS()
{
	static int32 known = -1;
	if (known < 0)
		known = (access("/usr/libexec/vos-stateless-install", X_OK) == 0 || access("/usr/bin/vos-stateless-install", X_OK) == 0) ? 1 : 0;
	return known == 1;
}


// The two-line wordmark: "V\OS", the "V" red and the "OS" blue, and "Unofficial" under it. Kept where the header's settings put
// it, and shrunk to fit its height and width.
inline void
DrawStatelessWordmark(BView* view, BRect frame, int32 percent, int32 align, int32 valign, rgb_color middle)
{
	view->PushState();
	BFont big(be_bold_font), small(be_plain_font);
	float bigSize = floorf(min_c(be_bold_font->Size() * percent / 100.0f, frame.Height() * (percent > 100 ? 0.8f : 0.62f)));
	big.SetSize(bigSize);
	float smallSize = max_c(floorf(bigSize * 0.55f), 6.0f);
	small.SetSize(smallSize);
	font_height bigHeight, smallHeight;
	big.GetHeight(&bigHeight);
	small.GetHeight(&smallHeight);
	// both lines have to fit: first the height, then the width
	const float room = frame.Width() - 8;
	float lines = bigHeight.ascent + bigHeight.descent + smallHeight.ascent + smallHeight.descent;
	if (lines > frame.Height() - 2 && lines > 0) {
		const float scale = (frame.Height() - 2) / lines;
		big.SetSize(bigSize = max_c(floorf(bigSize * scale), 6.0f));
		small.SetSize(smallSize = max_c(floorf(smallSize * scale), 5.0f));
		big.GetHeight(&bigHeight);
		small.GetHeight(&smallHeight);
		lines = bigHeight.ascent + bigHeight.descent + smallHeight.ascent + smallHeight.descent;
	}
	const float bigWanted = big.StringWidth("V\\OS");
	if (bigWanted > room && bigWanted > 0) {
		big.SetSize(floorf(big.Size() * room / bigWanted));
		big.GetHeight(&bigHeight);
	}
	const float smallWanted = small.StringWidth("Unofficial");
	if (smallWanted > room && smallWanted > 0) {
		small.SetSize(floorf(small.Size() * room / smallWanted));
		small.GetHeight(&smallHeight);
	}
	lines = bigHeight.ascent + bigHeight.descent + smallHeight.ascent + smallHeight.descent;
	const float bigWidth = big.StringWidth("V\\OS"), smallWidth = small.StringWidth("Unofficial");
	// the block of the two lines goes where the header's alignment puts it
	float top = frame.top + rintf((frame.Height() - lines) / 2);
	if (valign == kHeaderAlignTop)
		top = frame.top + 2;
	else if (valign == kHeaderAlignBottom)
		top = frame.bottom - 2 - lines;
	const float blockWidth = max_c(bigWidth, smallWidth);
	float left = frame.left + rintf((frame.Width() - blockWidth) / 2);
	if (align == kHeaderAlignLeft)
		left = frame.left + 6;
	else if (align == kHeaderAlignRight)
		left = frame.right - 6 - blockWidth;
	// each line is centred on the block
	float x = left + rintf((blockWidth - bigWidth) / 2);
	float y = top + ceilf(bigHeight.ascent);
	view->SetDrawingMode(B_OP_OVER);
	view->SetFont(&big);
	view->SetHighColor(210, 0, 0);
	view->DrawString("V", BPoint(x, y));
	x += big.StringWidth("V");
	view->SetHighColor(middle);
	view->DrawString("\\", BPoint(x, y));
	x += big.StringWidth("\\");
	view->SetHighColor(0, 80, 200);
	view->DrawString("OS", BPoint(x, y));
	view->SetFont(&small);
	view->SetHighColor(middle);
	view->DrawString("Unofficial", BPoint(left + rintf((blockWidth - smallWidth) / 2),
		y + ceilf(bigHeight.descent) + ceilf(smallHeight.ascent)));
	view->PopState();
}


inline void
DrawVitruvianWordmark(BView* view, BRect frame, int32 percent, int32 align, int32 valign, rgb_color middle)
{
	if (IsStatelessVOS())
		DrawStatelessWordmark(view, frame, percent, align, valign, middle);
	else
		DrawStockVitruvianWordmark(view, frame, percent, align, valign, middle);
}
#endif


// The logo the system itself has in the Deskbar's header, kept as a file of its own in the Deskbar's settings folder: taken from
// the Deskbar of the system's package (whatever that system puts there), as the one of this Deskbar has been replaced. It is
// made when \a make is set and the file is not there or the package is newer. false: there is none.
// (Haiku's Deskbar has "R_LeafLogoBitmap"; RenkuOS's has the wordmark, "RenkuOS" in letters, and the mark, three dots, each in
// a version for light and one for dark panel colours: the wordmark is taken, and the mark where there is no wordmark.)
inline bool
SystemLogoPath(BPath* logo, bool make)
{
	const bool dark = HeaderPanelIsDark();
	BPath folder;
	if (!HeaderIconPath(&folder, make) || folder.GetParent(&folder) != B_OK
		|| logo->SetTo(folder.Path(), dark ? "system_logo_dark.hvif" : "system_logo.hvif") != B_OK)
		return false;
#ifdef __VOS__
	return true;	// (no file: see DrawVitruvianWordmark)
#endif
	struct stat have;
	const bool there = stat(logo->Path(), &have) == 0 && have.st_size > 0;
	if (!make)
		return there;

	BPath packages;
	if (find_directory(B_SYSTEM_PACKAGES_DIRECTORY, &packages) != B_OK)
		return there;
	BDirectory directory(packages.Path());
	BEntry entry;
	BPath package;
	time_t newest = 0;
	while (directory.GetNextEntry(&entry) == B_OK) {
		char name[B_FILE_NAME_LENGTH];
		entry.GetName(name);
		const size_t length = strlen(name);
		if (length < 6 || strcmp(name + length - 5, ".hpkg") != 0 || strchr(name, '\'') != NULL
			|| (strncmp(name, "haiku-", 6) != 0 && strncmp(name, "renku-", 6) != 0))
			continue;
		struct stat st;
		if (entry.GetStat(&st) == B_OK && st.st_mtime >= newest) {
			newest = st.st_mtime;
			entry.GetPath(&package);
		}
	}
	if (package.Path() == NULL || (there && have.st_mtime >= newest))
		return there;

	BPath temporary;
	if (folder.Path() == NULL || temporary.SetTo(folder.Path(), "system_logo_tmp") != B_OK || strchr(folder.Path(), '\'') != NULL)
		return there;
	char command[B_PATH_NAME_LENGTH * 3];
	snprintf(command, sizeof(command), "rm -rf '%s'; mkdir -p '%s' && package extract -C '%s' '%s' Deskbar >/dev/null 2>&1",
		temporary.Path(), temporary.Path(), temporary.Path(), package.Path());
	bool made = false;
	if (system(command) == 0) {
		BPath deskbar(temporary.Path(), "Deskbar");
		BFile file(deskbar.Path(), B_READ_ONLY);
		BResources resources;
		size_t length = 0;
		if (file.InitCheck() == B_OK && resources.SetTo(&file) == B_OK) {
			const char* const names[] = { "R_LeafLogoBitmap", dark ? "R_WordmarkLogoDarkBitmap" : "R_WordmarkLogoBitmap",
				dark ? "R_MarkLogoDarkBitmap" : "R_MarkLogoBitmap" };
			const void* data = NULL;
			for (size_t i = 0; i < sizeof(names) / sizeof(names[0]) && data == NULL; i++)
				data = resources.LoadResource(B_VECTOR_ICON_TYPE, names[i], &length);
			BFile target(logo->Path(), B_CREATE_FILE | B_ERASE_FILE | B_WRITE_ONLY);
			made = data != NULL && length > 0 && target.InitCheck() == B_OK && target.Write(data, length) == (ssize_t)length;
		}
	}
	snprintf(command, sizeof(command), "rm -rf '%s'", temporary.Path());
	system(command);
	return made || there;
}


// A picture without the empty margin round what is drawn in it (the system's logo has a lot at the bottom, and a square that is
// all of the header leaves nothing to move it by). The picture given is deleted; the caller owns what comes back.
inline BBitmap*
TrimmedToArt(BBitmap* bitmap)
{
	const int32 width = bitmap->Bounds().IntegerWidth() + 1, height = bitmap->Bounds().IntegerHeight() + 1;
	const uint8* bits = (const uint8*)bitmap->Bits();
	const int32 rowBytes = bitmap->BytesPerRow();
	int32 left = width, right = -1, top = height, bottom = -1;
	for (int32 y = 0; y < height; y++) {
		for (int32 x = 0; x < width; x++) {
			if (bits[y * rowBytes + x * 4 + 3] < 12)
				continue;
			if (x < left) left = x;
			if (x > right) right = x;
			if (y < top) top = y;
			if (y > bottom) bottom = y;
		}
	}
	if (right < left || bottom < top || (left == 0 && top == 0 && right == width - 1 && bottom == height - 1))
		return bitmap;
	BBitmap* trimmed = new BBitmap(BRect(0, 0, right - left, bottom - top), B_RGBA32);
	if (trimmed->InitCheck() != B_OK) {
		delete trimmed;
		return bitmap;
	}
	uint8* out = (uint8*)trimmed->Bits();
	for (int32 y = top; y <= bottom; y++) {
		memcpy(out + (y - top) * trimmed->BytesPerRow(), bits + y * rowBytes + left * 4, (right - left + 1) * 4);
	}
	delete bitmap;
	return trimmed;
}


// Changes whenever the settings file does (0 when there is none): the Deskbar looks for that now and then.
inline int64
HeaderSettingsStamp()
{
	BPath path;
	struct stat st;
	if (!HeaderSettingsPath(&path) || stat(path.Path(), &st) != 0)
		return 0;
	return (int64)st.st_mtime * 1000003 + (int64)st.st_size + 1;
}


#endif	// SNAKE_HEADER_H
