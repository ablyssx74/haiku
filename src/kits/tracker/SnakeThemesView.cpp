// The "Themes" tab of the SnakeTracker settings (see SnakeThemesView.h).
#include "SnakeThemesView.h"

#include <AppFileInfo.h>
#include <Alert.h>
#include <Application.h>
#include <Entry.h>
#include <FilePanel.h>
#include <Mime.h>
#include <MimeType.h>
#include <strings.h>
#include <NodeInfo.h>
#include <map>
#include <string>
#include <vector>
#include <Bitmap.h>
#include <IconUtils.h>
#include <Catalog.h>
#include <CheckBox.h>
#include <File.h>
#include <FindDirectory.h>
#include <ControlLook.h>
#include <LayoutBuilder.h>
#include <GroupLayout.h>
#include <SpaceLayoutItem.h>
#include <Font.h>
#include <algorithm>
#include <MenuField.h>
#include <MenuItem.h>
#include <Message.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <Roster.h>
#include <StringView.h>

#include <string.h>

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "SnakeThemesView"

namespace BPrivate {

static const uint32 kPickTheme = 'thPk';
static const uint32 kChanged = 'thCh';
static const uint32 kStyle = 'thSt';
static const uint32 kPickMedia = 'thMa';
static const uint32 kSelectMedia = 'thMs';
static const uint32 kMediaChosen = 'thMf';

// the themes, as the Deskbar's SnakeShell and hDesktop number them (shell/shell_types.h), and the keys they are kept under
static const int32 kThemeCount = 8;
static const char* const kHideKeys[kThemeCount] = { "hide_deskbar_default", "hide_deskbar_qnx", "hide_deskbar_qnx_dark",
	"hide_deskbar_xp", "hide_deskbar_xp_dark", "hide_deskbar_11", "hide_deskbar_11_dark", "hide_deskbar_ocean" };

// the widgets: the bits of "theme_widgets" (shell/shell_types.h). The window titles are on unless their bit is set.
enum { kWidgetCpu = 1, kWidgetEyes = 2, kWidgetWorkspaces = 4, kWidgetAppCpu = 8, kWidgetTitles = 16 };
static const int32 kWidgetBits[5] = { kWidgetCpu, kWidgetEyes, kWidgetWorkspaces, kWidgetAppCpu, kWidgetTitles };
// "the system's own" CPU graph and workspace switcher: the choice of hDesktop's drop-downs, kept the way hDesktop keeps it
enum { kWidgetCpuOwn = 32, kWidgetWorkspacesOwn = 64 };
// the XP and 11 style choices to follow the wallpaper: on unless these bits say off
enum { kThemeBarPlain = 512, kThemeSelectorPlain = 1024 };

static const char* const kSignature = "application/x-vnd.hdesktop";
// the QNX theme's CD Player programs when none is chosen (shell/shell_media.h)
static const char* const kSuperMusicSignature = "application/x-vnd.HaikuSuperMusicThingy";
static const char* const kMediaPlayerSignature = "application/x-vnd.Haiku-MediaPlayer";


static bool
SettingsPath(BPath& path, const char* name)
{
	return find_directory(B_USER_SETTINGS_DIRECTORY, &path) == B_OK && path.Append(name) == B_OK;
}


static bool
IsQnx(int32 theme)
{
	return theme == 1 || theme == 2;
}


// The themes' keys of a settings message.
static bool
IsThemeKey(const char* name)
{
	if (strcmp(name, "theme") == 0 || strcmp(name, "user_decorator") == 0 || strcmp(name, "theme_widgets") == 0
		|| strcmp(name, "docked_app") == 0 || strcmp(name, "app_icon") == 0 || strcmp(name, "favorite_path") == 0
		|| strncmp(name, "hide_deskbar_", 13) == 0 || strncmp(name, "qnx_", 4) == 0)
		return true;
	return false;
}


// What there is: the Deskbar's own file, else the themes' part of hDesktop's (what the Deskbar takes over at its first start).
static void
ReadSettings(BMessage& settings)
{
	BPath path;
	if (SettingsPath(path, "snaketracker_shell")) {
		BFile file(path.Path(), B_READ_ONLY);
		if (file.InitCheck() == B_OK && settings.Unflatten(&file) == B_OK)
			return;
	}
	settings.MakeEmpty();
	BMessage hdesktop;
	if (SettingsPath(path, "hdesktop_settings")) {
		BFile file(path.Path(), B_READ_ONLY);
		if (file.InitCheck() != B_OK || hdesktop.Unflatten(&file) != B_OK)
			return;
	}
	char* name;
	type_code type;
	int32 count;
	for (int32 i = 0; hdesktop.GetInfo(B_ANY_TYPE, i, &name, &type, &count) == B_OK; i++) {
		if (!IsThemeKey(name))
			continue;
		const void* data;
		ssize_t size;
		for (int32 k = 0; k < count; k++) {
			if (hdesktop.FindData(name, type, k, &data, &size) == B_OK)
				settings.AddData(name, type, data, size, type != B_MESSAGE_TYPE && type != B_STRING_TYPE ? true : false);
		}
	}
}


// The icon at the left of the Theme row: a palette (Palette.hvif).
static const uint8 kPaletteIcon[] = {
	0x6e, 0x63, 0x69, 0x66, 0x0d, 0x04, 0x01, 0x74, 0x05, 0x01, 0x02, 0x00, 0x06, 0x02, 0x3d, 0xd6,
	0x44, 0xba, 0xb5, 0x5d, 0x3c, 0x4b, 0x17, 0x3f, 0x3f, 0xb6, 0x48, 0x27, 0xa3, 0x46, 0x6f, 0xbb,
	0x00, 0xf6, 0xc5, 0x4f, 0xff, 0xa8, 0x78, 0x04, 0x02, 0x00, 0x06, 0x02, 0x3d, 0xd6, 0x44, 0xba,
	0xb5, 0x5d, 0x3c, 0x4b, 0x17, 0x3f, 0x3f, 0xb6, 0x48, 0x27, 0xa3, 0x46, 0x6f, 0xbb, 0x00, 0xff,
	0xee, 0xc7, 0xff, 0xf6, 0xc5, 0x4f, 0x02, 0x00, 0x06, 0x02, 0x3c, 0x50, 0x42, 0xb9, 0x44, 0x22,
	0x3c, 0x4b, 0x17, 0x3f, 0x3f, 0xb6, 0x49, 0xad, 0xa5, 0x44, 0xb8, 0xde, 0x00, 0xa8, 0x78, 0x04,
	0xfe, 0xca, 0x9a, 0x25, 0x02, 0x01, 0x06, 0x03, 0x3a, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x39, 0x80, 0x00, 0x4a, 0x70, 0x00, 0x49, 0xc0, 0x00, 0x00, 0xeb, 0x89, 0xff, 0xb9, 0xc3,
	0x04, 0xe9, 0xff, 0x97, 0x08, 0xb3, 0x02, 0x01, 0x06, 0x03, 0x3a, 0x80, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x39, 0x80, 0x00, 0x4a, 0x70, 0x00, 0x49, 0xc0, 0x00, 0x00, 0xbd, 0xf4, 0xb2,
	0xb9, 0x25, 0xc6, 0x05, 0xff, 0x14, 0x6b, 0x02, 0x02, 0x01, 0x06, 0x03, 0x3a, 0x80, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x39, 0x80, 0x00, 0x4a, 0x70, 0x00, 0x49, 0xc0, 0x00, 0x00, 0x89,
	0xb0, 0xff, 0xb9, 0x04, 0x4f, 0xe9, 0xff, 0x08, 0x40, 0xb3, 0x02, 0x01, 0x06, 0x03, 0x3a, 0x80,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x39, 0x80, 0x00, 0x4a, 0x70, 0x00, 0x49, 0xc0, 0x00,
	0x00, 0xff, 0x89, 0x89, 0xb9, 0xe9, 0x06, 0x06, 0xff, 0xb3, 0x09, 0x09, 0x02, 0x01, 0x16, 0x02,
	0x36, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3c, 0x00, 0x00, 0x4a, 0x30, 0x00, 0x49,
	0xc0, 0x00, 0x00, 0xed, 0xff, 0x35, 0x02, 0x00, 0x06, 0x02, 0xb6, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x4a, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff,
	0xff, 0x7c, 0x93, 0xb1, 0x02, 0x01, 0x02, 0x02, 0x3d, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x3a, 0x80, 0x00, 0x4a, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0xdd, 0x05, 0x05, 0xff, 0xff,
	0xff, 0x05, 0x05, 0x00, 0x02, 0x01, 0x06, 0x02, 0x38, 0xec, 0x4d, 0xb8, 0x11, 0x33, 0x38, 0x58,
	0x92, 0x39, 0x51, 0x3a, 0x4a, 0x5e, 0x25, 0x44, 0xa8, 0xf1, 0x00, 0xff, 0xff, 0xff, 0xff, 0xa0,
	0x6d, 0x1e, 0x07, 0x00, 0x08, 0x34, 0x58, 0x34, 0x58, 0x42, 0x58, 0x46, 0x4e, 0x44, 0x52, 0x46,
	0x4e, 0x4e, 0x50, 0x4a, 0x50, 0x52, 0x50, 0x58, 0x4e, 0x56, 0x50, 0x58, 0x4e, 0x5f, 0x4e, 0x5e,
	0x50, 0x60, 0x4c, 0x5c, 0x48, 0x5e, 0x49, 0x5c, 0x48, 0x60, 0x42, 0x60, 0x45, 0x60, 0x40, 0x5e,
	0x3e, 0x5e, 0x3e, 0x5e, 0x3e, 0x02, 0x07, 0x24, 0x46, 0x24, 0x38, 0x24, 0x50, 0x34, 0x54, 0x2e,
	0x54, 0x40, 0x54, 0x43, 0x49, 0x3f, 0x4d, 0x47, 0x45, 0x4e, 0x4a, 0x49, 0x4a, 0x53, 0x4a, 0x58,
	0x47, 0x56, 0x49, 0x5a, 0x45, 0x5c, 0x3c, 0x5c, 0x41, 0x5c, 0x34, 0x48, 0x2c, 0x52, 0x2c, 0x36,
	0x2c, 0x04, 0x08, 0xfe, 0xef, 0x41, 0x44, 0x48, 0x45, 0x46, 0x45, 0x48, 0x45, 0x50, 0x45, 0x50,
	0x45, 0x54, 0x45, 0x58, 0x47, 0x58, 0x47, 0x56, 0x49, 0x4e, 0x4a, 0x53, 0x4a, 0x49, 0x4a, 0x43,
	0x49, 0x47, 0x45, 0x43, 0x49, 0x41, 0x4a, 0x3b, 0x4b, 0x3d, 0x4b, 0x3b, 0x4b, 0x02, 0x02, 0x52,
	0x42, 0x58, 0x3c, 0x4c, 0x48, 0x46, 0x3e, 0xbf, 0xbe, 0xc1, 0x46, 0xc4, 0x89, 0xbc, 0xa1, 0x06,
	0x07, 0xc7, 0x3f, 0x40, 0x30, 0x42, 0x32, 0x40, 0x30, 0x2a, 0x44, 0x44, 0x30, 0x44, 0x30, 0x42,
	0x32, 0x44, 0x44, 0x44, 0x3c, 0x44, 0x4a, 0x42, 0x4e, 0x43, 0x4e, 0x41, 0x4e, 0x40, 0x44, 0x40,
	0x4a, 0x40, 0x3c, 0x0a, 0x04, 0x40, 0x2e, 0x44, 0x2e, 0x44, 0x2a, 0x40, 0x2a, 0x06, 0x05, 0xfe,
	0x03, 0x40, 0x2a, 0x44, 0x2a, 0x44, 0x2a, 0x45, 0x29, 0x44, 0xb4, 0xff, 0x45, 0x27, 0xc0, 0xf9,
	0xb4, 0x42, 0x44, 0x20, 0x45, 0x20, 0x41, 0x20, 0x3f, 0x26, 0x3f, 0x23, 0x3f, 0x29, 0x12, 0x0a,
	0x00, 0x01, 0x00, 0x00, 0x0a, 0x01, 0x02, 0x01, 0x03, 0x18, 0x00, 0x15, 0x01, 0x17, 0x86, 0x00,
	0x04, 0x0a, 0x01, 0x02, 0x01, 0x03, 0x18, 0x15, 0xff, 0x01, 0x17, 0x84, 0x00, 0x04, 0x0a, 0x01,
	0x02, 0x01, 0x03, 0x38, 0x20, 0x22, 0x00, 0x15, 0x01, 0x17, 0x86, 0x00, 0x04, 0x0a, 0x01, 0x03,
	0x01, 0x03, 0x02, 0x38, 0x20, 0x22, 0x15, 0xff, 0x01, 0x17, 0x84, 0x00, 0x04, 0x0a, 0x02, 0x02,
	0x01, 0x03, 0x20, 0x20, 0x22, 0x0a, 0x03, 0x03, 0x01, 0x03, 0x02, 0x00, 0x0a, 0x05, 0x01, 0x03,
	0x02, 0x3f, 0x7a, 0xf6, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3f, 0x7a, 0xf6, 0xc2, 0x8b, 0x6f,
	0xc6, 0x9f, 0xb3, 0x0a, 0x06, 0x01, 0x03, 0x02, 0x3f, 0xbd, 0x7b, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x3f, 0x98, 0xc2, 0xc8, 0x58, 0xb6, 0xc4, 0xa3, 0xe0, 0x0a, 0x07, 0x01, 0x03, 0x20, 0x02,
	0x22, 0x0a, 0x04, 0x01, 0x02, 0x00, 0x0a, 0x01, 0x02, 0x04, 0x06, 0x1a, 0xbe, 0xd4, 0x13, 0xbe,
	0xd4, 0x13, 0x3e, 0xd4, 0x13, 0xbe, 0xd4, 0x13, 0x4a, 0xf6, 0xd9, 0x4c, 0x05, 0xdd, 0x00, 0x15,
	0x01, 0x17, 0x86, 0x00, 0x04, 0x0a, 0x01, 0x02, 0x04, 0x06, 0x1a, 0xbe, 0xd4, 0x13, 0xbe, 0xd4,
	0x13, 0x3e, 0xd4, 0x13, 0xbe, 0xd4, 0x13, 0x4a, 0xf6, 0xd9, 0x4c, 0x05, 0xdd, 0x15, 0xff, 0x01,
	0x17, 0x84, 0x00, 0x04, 0x0a, 0x08, 0x01, 0x03, 0x20, 0x08, 0x2c, 0x0a, 0x09, 0x01, 0x04, 0x02,
	0xbe, 0xd4, 0x13, 0xbe, 0xd4, 0x13, 0x3e, 0xd4, 0x13, 0xbe, 0xd4, 0x13, 0x4a, 0xf6, 0xd9, 0x4c,
	0x05, 0xdd, 0x0a, 0x0a, 0x01, 0x05, 0x02, 0xbe, 0xd4, 0x13, 0xbe, 0xd4, 0x13, 0x3e, 0xd4, 0x13,
	0xbe, 0xd4, 0x13, 0x4a, 0xf6, 0xd9, 0x4c, 0x05, 0xdd, 0x0a, 0x0c, 0x01, 0x06, 0x02, 0xbe, 0xd4,
	0x13, 0xbe, 0xd4, 0x13, 0x3e, 0xd4, 0x13, 0xbe, 0xd4, 0x13, 0x4a, 0xf6, 0xd9, 0x4c, 0x05, 0xdd,
	0x0a, 0x0b, 0x01, 0x06, 0x02, 0xbe, 0xd4, 0x13, 0xbe, 0xd4, 0x13, 0x3e, 0xd4, 0x13, 0xbe, 0xd4,
	0x13, 0x4a, 0xf6, 0xd9, 0x4c, 0x05, 0xdd
};


class ThemePicture : public BView {
public:
	ThemePicture()
		:
		BView("theme picture", B_WILL_DRAW),
		fBitmap(new BBitmap(BRect(0, 0, 31, 31), B_RGBA32))
	{
		if (fBitmap->InitCheck() != B_OK
			|| BIconUtils::GetVectorIcon(kPaletteIcon, sizeof(kPaletteIcon), fBitmap) != B_OK) {
			delete fBitmap;
			fBitmap = NULL;
		}
		SetExplicitMinSize(BSize(31, 31));
		SetExplicitMaxSize(BSize(31, 31));
	}

	virtual ~ThemePicture()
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


SnakeThemesView::SnakeThemesView()
	:
	BGroupView("themes", B_VERTICAL, B_USE_DEFAULT_SPACING),
	fTheme(0),
	fMediaField(NULL),
	fMediaPanel(NULL),
	fLoading(false)
{
	for (int32 i = 0; i < kThemes; i++) {
		fHide[i] = i > 0;
		fWidgets[i] = 0;		// (the system's own applets)
	}

	fNote = new BStringView("note", "");

	BPopUpMenu* menu = new BPopUpMenu("themes");
	const char* const names[kThemes] = { B_TRANSLATE("None (the Deskbar's own look)"), B_TRANSLATE("QNX"),
		B_TRANSLATE("QNX dark"), B_TRANSLATE("XP style"), B_TRANSLATE("XP style dark"), B_TRANSLATE("11 style"),
		B_TRANSLATE("11 style dark"), B_TRANSLATE("Ocean pier") };
	for (int32 i = 0; i < kThemes; i++) {
		BMessage* message = new BMessage(kPickTheme);
		message->AddInt32("theme", i);
		menu->AddItem(new BMenuItem(names[i], message));
	}
	fThemeField = new BMenuField("theme", B_TRANSLATE("Theme:"), menu);

	fHideDeskbar = new BCheckBox("hide", B_TRANSLATE("Hide the Deskbar"), new BMessage(kChanged));
	const char* const labels[kWidgets] = { B_TRANSLATE("CPU graph"), B_TRANSLATE("Eyes"), B_TRANSLATE("Workspace switcher"),
		B_TRANSLATE("App CPU Overlay"), B_TRANSLATE("Window titles when the pointer rests on a button") };
	for (int32 i = 0; i < kWidgets; i++)
		fWidget[i] = new BCheckBox("widget", labels[i], new BMessage(kChanged));

	fFollowBar = new BCheckBox("followbar", B_TRANSLATE("Taskbar background follows the wallpaper"),
		new BMessage(kChanged));
	fFollowSelector = new BCheckBox("followselector", B_TRANSLATE("Selector follows the wallpaper's colour"),
		new BMessage(kChanged));

	// the CPU graph and the workspace switcher: the system's own applets, or hDesktop's (the dock's own graph and switcher)
	for (int32 which = 0; which < 2; which++) {
		BPopUpMenu* styles = new BPopUpMenu("style");
		for (int32 own = 0; own < 2; own++) {
			BMessage* message = new BMessage(kStyle);
			message->AddInt32("which", which);
			message->AddInt32("own", own);
			styles->AddItem(new BMenuItem(own == 0 ? (which == 0 ? B_TRANSLATE("System (ProcessController)")
				: B_TRANSLATE("System (Workspaces)")) : B_TRANSLATE("hDesktop style"), message));
		}
		BMenuField* field = new BMenuField("style", which == 0 ? B_TRANSLATE("CPU graph style:")
			: B_TRANSLATE("Workspace switcher style:"), styles);
		if (which == 0)
			fCpuStyle = field;
		else
			fWorkspaceStyle = field;
	}

	// the QNX themes' CD Player: which program it controls (as FileTypes offers a type's preferred application)
	fMediaField = new BMenuField("media", B_TRANSLATE("CD Player app:"), new BPopUpMenu("media"));

	// (choices that go together share a row, to save room)
	fThemeRow = new BGroupView(B_HORIZONTAL, B_USE_DEFAULT_SPACING);
	BLayoutBuilder::Group<>(fThemeRow, B_HORIZONTAL, B_USE_DEFAULT_SPACING)
		.Add(new ThemePicture())
		.Add(fThemeField)
		.Add(fHideDeskbar)
		.AddGlue();
	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
		.Add(fThemeRow)
		.Add(fNote)
		.AddGrid(B_USE_DEFAULT_SPACING, 0)
			.Add(fFollowBar, 0, 0)
			.Add(fFollowSelector, 1, 0)
			.Add(fWidget[0], 0, 1)
			.Add(fWidget[1], 1, 1)
			.Add(fWidget[2], 0, 2)
			.Add(fWidget[3], 1, 2)
			.Add(fWidget[4], 0, 3)
			.End()
		.AddGroup(B_HORIZONTAL, B_USE_DEFAULT_SPACING)
			.Add(fCpuStyle)
			.Add(fWorkspaceStyle)
			.AddGlue()
			.End()
		.AddGroup(B_HORIZONTAL, B_USE_DEFAULT_SPACING)
			.Add(fMediaField)
			.AddGlue()
			.End()
		.AddGlue()
		.SetInsets(B_USE_WINDOW_INSETS);
}


SnakeThemesView::~SnakeThemesView()
{
	delete fMediaPanel;
}


// The menu of the programs that say they open music, by name, and "Select…" for any other.
void
SnakeThemesView::_FillMediaMenu()
{
	BMenu* menu = fMediaField->Menu();
	while (menu->CountItems() > 0)
		delete menu->RemoveItem((int32)0);
	// (no C++11 here: the 32-bit build is made with gcc 2)
	static const char* const kAudioTypes[] = { "audio/mpeg", "audio/x-wav", "audio/x-flac", "audio/ogg", "audio/x-vorbis" };
	std::vector<std::string> signatures;
	signatures.push_back(kSuperMusicSignature);
	signatures.push_back(kMediaPlayerSignature);
	for (int32 type = 0; type < 5; type++) {
		BMessage apps;
		if (BMimeType(kAudioTypes[type]).GetSupportingApps(&apps) != B_OK)
			continue;
		const char* signature = NULL;
		for (int32 i = 0; apps.FindString("applications", i, &signature) == B_OK; i++)
			signatures.push_back(signature);
	}
	// what is in use: the chosen program while it is installed, else SuperMusicThingy, else MediaPlayer
	entry_ref ref;
	std::string current = fMediaApp.String();
	if (current.empty() || be_roster->FindApp(current.c_str(), &ref) != B_OK)
		current = be_roster->FindApp(kSuperMusicSignature, &ref) == B_OK ? kSuperMusicSignature : kMediaPlayerSignature;
	signatures.push_back(current);
	std::map<std::string, std::string> byName;	// (a program listed twice, or installed twice, shows once)
	for (size_t i = 0; i < signatures.size(); i++) {
		const std::string& signature = signatures[i];
		if (be_roster->FindApp(signature.c_str(), &ref) != B_OK)
			continue;
		if (byName.count(ref.name) == 0 || strcasecmp(signature.c_str(), current.c_str()) == 0)
			byName[ref.name] = signature;
	}
	for (std::map<std::string, std::string>::const_iterator app = byName.begin(); app != byName.end(); ++app) {
		BMessage* message = new BMessage(kPickMedia);
		message->AddString("signature", app->second.c_str());
		BMenuItem* item = new BMenuItem(app->first.c_str(), message);
		menu->AddItem(item);
		if (strcasecmp(app->second.c_str(), current.c_str()) == 0)
			item->SetMarked(true);
	}
	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem(B_TRANSLATE("Select" B_UTF8_ELLIPSIS), new BMessage(kSelectMedia)));
	menu->SetTargetForItems(this);
}


void
SnakeThemesView::_ChooseMediaApp(const char* signature)
{
	fMediaApp = signature;
	_Save();
	_FillMediaMenu();
}


void
SnakeThemesView::SetIconThemeRow(BView* row)
{
	if (row == NULL)
		return;
	// The icon theme row (with its own picture, as it was) goes right under the Theme row: the two menus then start in the
	// same column, and their labels are as wide as the wider one.
	const float spacing = be_control_look->DefaultItemSpacing();
	GroupLayout()->AddView(1, row);
	const float divider = std::max(be_plain_font->StringWidth(B_TRANSLATE("Icon theme:")),
		be_plain_font->StringWidth(B_TRANSLATE("Theme:"))) + spacing;
	BMenuField* icon = dynamic_cast<BMenuField*>(row->FindView("icon theme"));
	if (icon != NULL)
		icon->SetDivider(divider);
	fThemeField->SetDivider(divider);
}


void
SnakeThemesView::AttachedToWindow()
{
	BGroupView::AttachedToWindow();
	fThemeField->Menu()->SetTargetForItems(this);
	fHideDeskbar->SetTarget(this);
	for (int32 i = 0; i < kWidgets; i++)
		fWidget[i]->SetTarget(this);
	fFollowBar->SetTarget(this);
	fFollowSelector->SetTarget(this);
	fCpuStyle->Menu()->SetTargetForItems(this);
	fWorkspaceStyle->Menu()->SetTargetForItems(this);
	_FillMediaMenu();
	_Load();
	_Show();
}


void
SnakeThemesView::WindowActivated(bool active)
{
	if (active) {
		_Load();
		_Show();
	}
}


void
SnakeThemesView::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kPickTheme:
		{
			int32 theme;
			if (message->FindInt32("theme", &theme) == B_OK && theme >= 0 && theme < kThemes) {
				fTheme = theme;
				_Show();
				_Save();
			}
			break;
		}

		case kPickMedia:
		{
			const char* signature = NULL;
			if (message->FindString("signature", &signature) == B_OK)
				_ChooseMediaApp(signature);
			break;
		}

		case kSelectMedia:
		{
			_FillMediaMenu();	// (the menu keeps showing the one in use)
			delete fMediaPanel;
			BMessage chosen(kMediaChosen);
			BMessenger self(this);
			fMediaPanel = new BFilePanel(B_OPEN_PANEL, &self, NULL, B_FILE_NODE, false, &chosen);
			BEntry apps("/boot/system/apps");
			fMediaPanel->SetPanelDirectory(&apps);
			if (fMediaPanel->Window()->Lock()) {
				fMediaPanel->Window()->SetTitle(B_TRANSLATE("Choose the CD Player's program"));
				fMediaPanel->Window()->Unlock();
			}
			fMediaPanel->Show();
			break;
		}

		case kMediaChosen:
		{
			entry_ref ref;
			if (message->FindRef("refs", &ref) != B_OK)
				break;
			BEntry entry(&ref, true);	// (a link, as in the Deskbar menu, stands for its program)
			BPath path;
			char signature[B_MIME_TYPE_LENGTH] = "";
			BFile file(&entry, B_READ_ONLY);
			BAppFileInfo info(&file);
			entry_ref found;
			if (entry.GetPath(&path) == B_OK && info.InitCheck() == B_OK && info.GetSignature(signature) == B_OK
				&& be_roster->FindApp(signature, &found) != B_OK) {
				create_app_meta_mime(path.Path(), false, 1, false);
			}
			if (signature[0] == '\0' || be_roster->FindApp(signature, &found) != B_OK) {
				BAlert* alert = new BAlert("SnakeTracker", B_TRANSLATE("That is not a program the CD Player can use. "
					"Choose an application that has a signature."), B_TRANSLATE("OK"), NULL, NULL, B_WIDTH_AS_USUAL,
					B_WARNING_ALERT);
				alert->Go(NULL);
				break;
			}
			_ChooseMediaApp(signature);
			break;
		}

		case kStyle:
		{
			int32 which, own;
			if (message->FindInt32("which", &which) == B_OK && message->FindInt32("own", &own) == B_OK) {
				const int32 bit = which == 0 ? kWidgetCpuOwn : kWidgetWorkspacesOwn;
				if (own != 0)
					fWidgets[fTheme] |= bit;
				else
					fWidgets[fTheme] &= ~bit;
				_Save();
			}
			break;
		}

		case kChanged:
			if (fLoading)
				break;
			fHide[fTheme] = fHideDeskbar->Value() == B_CONTROL_ON;
			for (int32 i = 0; i < kWidgets; i++) {
				const bool on = fWidget[i]->Value() == B_CONTROL_ON;
				// (the titles are on unless the bit says off)
				const bool bit = kWidgetBits[i] == kWidgetTitles ? !on : on;
				if (bit)
					fWidgets[fTheme] |= kWidgetBits[i];
				else
					fWidgets[fTheme] &= ~kWidgetBits[i];
			}
			// (following the wallpaper is on unless the bit says off)
			if (fFollowBar->Value() == B_CONTROL_ON)
				fWidgets[fTheme] &= ~kThemeBarPlain;
			else
				fWidgets[fTheme] |= kThemeBarPlain;
			if (fFollowSelector->Value() == B_CONTROL_ON)
				fWidgets[fTheme] &= ~kThemeSelectorPlain;
			else
				fWidgets[fTheme] |= kThemeSelectorPlain;
			_Save();
			break;

		default:
			BGroupView::MessageReceived(message);
			break;
	}
}


void
SnakeThemesView::_Load()
{
	BMessage settings;
	ReadSettings(settings);
	int32 value;
	if (settings.FindInt32("theme", &value) == B_OK && value >= 0 && value < kThemes)
		fTheme = value;
	for (int32 i = 0; i < kThemes; i++) {
		bool hide;
		if (settings.FindBool(kHideKeys[i], &hide) == B_OK)
			fHide[i] = hide;
		fWidgets[i] = settings.FindInt32("theme_widgets", i, &value) == B_OK ? value : 0;
	}
	BString mediaApp;
	fMediaApp = settings.FindString("qnx_media_app", &mediaApp) == B_OK ? mediaApp : BString();
	_FillMediaMenu();
}


// The Deskbar follows the file: it reads it again when it changes. Everything else in it (the docked programs, favourites,
// the QNX shelf's groups) stays as it was.
void
SnakeThemesView::_Save()
{
	BMessage settings;
	ReadSettings(settings);
	settings.RemoveName("theme");
	settings.AddInt32("theme", fTheme);
	for (int32 i = 0; i < kThemes; i++) {
		settings.RemoveName(kHideKeys[i]);
		settings.AddBool(kHideKeys[i], fHide[i]);
	}
	settings.RemoveName("theme_widgets");
	for (int32 i = 0; i < kThemes; i++)
		settings.AddInt32("theme_widgets", fWidgets[i]);
	settings.RemoveName("qnx_media_app");
	if (fMediaApp.Length() > 0)
		settings.AddString("qnx_media_app", fMediaApp.String());
	BPath path;
	if (!SettingsPath(path, "snaketracker_shell"))
		return;
	BFile file(path.Path(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	if (file.InitCheck() == B_OK)
		settings.Flatten(&file);
}


void
SnakeThemesView::_Show()
{
	fLoading = true;
	BMenuItem* item = fThemeField->Menu()->ItemAt(fTheme);
	if (item != NULL)
		item->SetMarked(true);
	fHideDeskbar->SetValue(fHide[fTheme] ? B_CONTROL_ON : B_CONTROL_OFF);
	fHideDeskbar->SetEnabled(fTheme > 0);
	// QNX has the eyes, the bars and the titles; the taskbars of the XP and 11 styles have all five
	for (int32 i = 0; i < kWidgets; i++) {
		const bool on = kWidgetBits[i] == kWidgetTitles ? (fWidgets[fTheme] & kWidgetBits[i]) == 0
			: (fWidgets[fTheme] & kWidgetBits[i]) != 0;
		fWidget[i]->SetValue(on ? B_CONTROL_ON : B_CONTROL_OFF);
		const bool offered = fTheme > 0 && fTheme != 7 && (!IsQnx(fTheme) || i == 1 || i == 3 || i == 4);
		fWidget[i]->SetEnabled(offered);
	}
	// (the taskbars of the XP and 11 styles follow the wallpaper; the QNX ones have no such choice)
	fFollowBar->SetValue((fWidgets[fTheme] & kThemeBarPlain) == 0 ? B_CONTROL_ON : B_CONTROL_OFF);
	fFollowSelector->SetValue((fWidgets[fTheme] & kThemeSelectorPlain) == 0 ? B_CONTROL_ON : B_CONTROL_OFF);
	fFollowBar->SetEnabled(fTheme > 2 && fTheme != 7);
	fFollowSelector->SetEnabled(fTheme > 2 && fTheme != 7);
	BMenuItem* cpu = fCpuStyle->Menu()->ItemAt((fWidgets[fTheme] & kWidgetCpuOwn) != 0 ? 1 : 0);
	if (cpu != NULL)
		cpu->SetMarked(true);
	fCpuStyle->SetEnabled(fTheme > 0 && fTheme != 7 && !IsQnx(fTheme));
	BMenuItem* workspaces = fWorkspaceStyle->Menu()->ItemAt((fWidgets[fTheme] & kWidgetWorkspacesOwn) != 0 ? 1 : 0);
	if (workspaces != NULL)
		workspaces->SetMarked(true);
	fWorkspaceStyle->SetEnabled(fTheme > 0 && fTheme != 7);
	fMediaField->SetEnabled(IsQnx(fTheme));
	fLoading = false;

	const bool other = be_roster != NULL && be_roster->IsRunning(kSignature);
	fNote->SetText(other ? B_TRANSLATE("hDesktop is running: it shows its own themes. Quit it to see this one.") : "");
}

}	// namespace BPrivate
