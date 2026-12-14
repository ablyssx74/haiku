#include "SnakeMenuItem.h"

#include <algorithm>
#include <math.h>
#include <string.h>

#include <Bitmap.h>
#include <ControlLook.h>
#include <InterfaceDefs.h>
#include <GradientLinear.h>
#include <Menu.h>
#include <Messenger.h>
#include <typeinfo>
#include <MenuBar.h>
#include <MenuItem.h>
#include <MenuPrivate.h>
#include <Region.h>
#include <Shape.h>
#include <Window.h>

#include "SnakeSelector.h"


namespace BPrivate {

static const float kMarkTint = 0.75f;
static const char* kDeleteShortcutUTF8 = "\xe2\x8c\xa6";	// U+2326


// ---- the keys of a shortcut, drawn as small buttons: a semi rounded outline, and on each side a cap of the accent, as on
// the buttons of SnakeControlLook

static const float kKeyHeight = 14.0f;
static const float kKeyCap = 3.0f;			// the width of a cap
static const float kKeyGap = 2.0f;			// between two keys


static rgb_color
MixOf(rgb_color a, rgb_color b, float t)
{
	return make_color((uint8)(a.red + (b.red - a.red) * t + 0.5f), (uint8)(a.green + (b.green - a.green) * t + 0.5f),
		(uint8)(a.blue + (b.blue - a.blue) * t + 0.5f));
}


static rgb_color
Toward(rgb_color color, uint8 value, float t)
{
	return MixOf(color, make_color(value, value, value), t);
}


// what the key that does a modifier's work is called, as Haiku labels it for the keymap in use (see MenuPrivate.cpp)
static const char*
ModifierLabel(uint32 modifier)
{
	static bool known = false;
	static uint32 command = 0x66, control = 0x5c, option = 0x5d;
	if (!known) {
		known = true;
		if (get_modifier_key(B_LEFT_COMMAND_KEY, &command) != B_OK)
			command = 0x66;
		if (get_modifier_key(B_LEFT_CONTROL_KEY, &control) != B_OK)
			control = 0x5c;
		if (get_modifier_key(B_LEFT_OPTION_KEY, &option) != B_OK)
			option = 0x5d;
	}
	if (modifier == B_SHIFT_KEY)
		return "SHIFT";
	uint32 key = modifier == B_COMMAND_KEY ? command : modifier == B_CONTROL_KEY ? control : option;
	switch (key) {
		case 0x5c:
		case 0x60:
			return "CTRL";
		case 0x66:
		case 0x67:
			return "OPT";
	}
	return "ALT";
}


static BFont
KeyFont(BMenu* menu)
{
	BFont font;
	menu->GetFont(&font);
	font.SetSize(floorf(font.Size() * 0.78f + 0.5f));
	return font;
}


static float
KeyWidth(BMenu* menu, const char* label)
{
	const BFont font = KeyFont(menu);
	return std::max(kKeyHeight + 2, ceilf(font.StringWidth(label)) + 2 * kKeyCap + 6);
}


// one key: the outline, a body a little lighter than the menu, the caps, and the name. The colours come from the menu
// (its background and the text's), so that the keys blend in with it, and follow the wallpaper's accent as the menu does.
static void
DrawKey(BMenu* menu, BRect r, const char* label, bool active, bool enabled, rgb_color background, rgb_color textColor)
{
	const rgb_color accent = SnakeSelector::Accent();
	const bool dark = (background.red * 299 + background.green * 587 + background.blue * 114) / 1000 < 128;
	rgb_color body, capBody, rim, text;
	if (active) {
		// on the selector: a little lighter than it, with caps a little darker
		body = Toward(accent, 255, 0.20f);
		capBody = MixOf(accent, SnakeSelector::Dark(accent), 0.40f);
		rim = MixOf(accent, SnakeSelector::Dark(accent), 0.65f);
		text = SnakeSelector::TextOn(body);
	} else {
		body = dark ? Toward(MixOf(background, accent, 0.10f), 255, 0.08f) : Toward(MixOf(background, accent, 0.06f), 255, 0.30f);
		capBody = MixOf(background, accent, dark ? 0.36f : 0.30f);
		rim = MixOf(background, dark ? Toward(accent, 255, 0.25f) : SnakeSelector::Dark(accent), 0.38f);
		text = MixOf(textColor, background, 0.18f);
	}
	const uint8 alpha = enabled ? 255 : 120;

	menu->PushState();
	menu->SetDrawingMode(B_OP_ALPHA);
	menu->SetBlendingMode(B_CONSTANT_ALPHA, B_ALPHA_COMPOSITE);

	menu->SetHighColor(body.red, body.green, body.blue, alpha);
	menu->FillRoundRect(r, 4, 4);
	menu->SetHighColor(255, 255, 255, enabled ? 55 : 25);
	menu->StrokeLine(BPoint(r.left + 4, r.top + 1), BPoint(r.right - 4, r.top + 1));

	// a cap on each side: lit from the top, a darker line on its outer edge and a light one inside
	const float top = r.top + 2, bottom = r.bottom - 2;
	const int rows = (int)(bottom - top) + 1;
	for (int side = 0; side < 2; side++) {
		const float sign = side == 0 ? 1.0f : -1.0f;
		const float edge = side == 0 ? r.left : r.right;
		for (int row = 0; row < rows; row++) {
			const float t = rows > 1 ? (float)row / (rows - 1) : 0.0f;
			const rgb_color line = t < 0.5f ? MixOf(Toward(capBody, 255, 0.14f), capBody, t * 2)
				: MixOf(capBody, Toward(capBody, 0, 0.10f), (t - 0.5f) * 2);
			const float y = top + row;
			const bool corner = row == 0 || row == rows - 1;
			if (!corner) {
				menu->SetHighColor(rim.red, rim.green, rim.blue, alpha);
				menu->FillRect(BRect(edge, y, edge, y));
			}
			menu->SetHighColor(line.red, line.green, line.blue, alpha);
			const float x0 = edge + sign, x1 = edge + sign * (kKeyCap - 1);
			menu->FillRect(BRect(std::min(x0, x1), y, std::max(x0, x1), y));
			menu->SetHighColor(255, 255, 255, 45);
			menu->FillRect(BRect(edge + sign * kKeyCap, y, edge + sign * kKeyCap, y));
		}
	}
	// the semi rounded outline
	menu->SetHighColor(rim.red, rim.green, rim.blue, enabled ? 140 : 70);
	menu->StrokeRoundRect(r, 4, 4);

	const BFont font = KeyFont(menu);
	menu->SetFont(&font, B_FONT_ALL);
	font_height height;
	font.GetHeight(&height);
	menu->SetHighColor(text.red, text.green, text.blue, alpha);
	const float x = r.left + (r.Width() - font.StringWidth(label)) / 2;
	const float y = r.top + (r.Height() - (height.ascent + height.descent)) / 2 + height.ascent;
	menu->DrawString(label, BPoint(floorf(x + 0.5f), floorf(y + 0.5f)));
	menu->PopState();
}


SnakeMenuItem::SnakeMenuItem(const char* label, BMessage* message, char shortcut,
	uint32 modifiers)
	:
	BMenuItem(label, message, shortcut, modifiers)
{
}


SnakeMenuItem::SnakeMenuItem(BMenu* menu, BMessage* message)
	:
	BMenuItem(menu, message)
{
}


SnakeMenuItem::SnakeMenuItem(BMessage* data)
	:
	BMenuItem(data)
{
}


// the room the keys of a shortcut need beyond what Haiku sets aside for its own pictures of them
void
SnakeMenuItem::GetContentSize(float* _width, float* _height)
{
	_inherited::GetContentSize(_width, _height);
	uint32 modifiers = 0;
	if (_width != NULL && Menu() != NULL && Shortcut(&modifiers) != 0) {
		const int keys = ((modifiers & B_SHIFT_KEY) != 0) + ((modifiers & B_COMMAND_KEY) != 0)
			+ ((modifiers & B_CONTROL_KEY) != 0) + ((modifiers & B_OPTION_KEY) != 0);
		*_width += 8 * keys + 10;
	}
}


void
SnakeMenuItem::Draw()
{
	BMenu* menu = Menu();
	if (menu == NULL)
		return;


	BRect frame = Frame();
	const bool active = IsSelected() && (IsEnabled() || Submenu() != NULL);

	// A menu that draws the trail itself (SnakeSelector::DrawTrail(), from its DrawBackground()) has
	// already painted the selector; any other menu gets a lone rounded selector from the item.
	const bool trailMenu = SnakeSelector::MenuPaintsSelector(menu);

	menu->PushState();

	// in the pill look (a popup menu with a picture of the screen behind it) the menu is a light pill, and the text on
	// it is dark
	rgb_color pillFill, pillText;
	const bool pill = SnakeSelector::PillMenu(menu, &pillFill, &pillText);
	const rgb_color background = pill ? pillFill : ui_color(B_MENU_BACKGROUND_COLOR);
	if (!trailMenu) {
		menu->SetHighColor(background);
		menu->FillRect(frame);
		if (active)
			SnakeSelector::DrawLoneSelector(menu, frame);
	}

	rgb_color text;
	if (active) {
		text = SnakeSelector::TextOn(SnakeSelector::Accent());
		menu->SetLowColor(SnakeSelector::Accent());
	} else {
		menu->SetLowColor(background);
		if (IsEnabled())
			text = pill ? pillText : ui_color(B_MENU_ITEM_TEXT_COLOR);
		else
			text = tint_color(background, B_DISABLED_LABEL_TINT);
	}
	menu->SetHighColor(text);

	menu->MovePenTo(ContentLocation());
	DrawContent();

	MenuPrivate privateAccessor(menu);
	const menu_layout layout = privateAccessor.Layout();
	if (layout != B_ITEMS_IN_ROW && IsMarked())
		_DrawMark(text, active);

	if (layout == B_ITEMS_IN_COLUMN) {
		uint32 modifiers;
		if (Shortcut(&modifiers) != 0)
			_DrawShortcut(text, privateAccessor.HasSubmenus());

		if (Submenu() != NULL && !SnakeSelector::ArrowHidden(menu, this)) {
			float symbolSize = roundf(frame.Height() * 2 / 3);
			BRect symbolRect(0, 0, symbolSize, symbolSize);
			symbolRect.OffsetTo(BPoint(frame.right - symbolSize,
				frame.top + (frame.Height() - symbolSize) / 2));
			be_control_look->DrawArrowShape(menu, symbolRect, symbolRect, text,
				BControlLook::B_RIGHT_ARROW, 0, kMarkTint);
		}
	}

	menu->PopState();
}


// how far Haiku's line stays from a menu's edges, the trail's strip being 7 pixels wide
static const float kSeparatorClearOfTrail = 12.0f;


SnakeSeparatorItem::SnakeSeparatorItem()
	:
	BSeparatorItem()
{
}


void
SnakeSeparatorItem::Draw()
{
	BMenu* menu = Menu();
	if (menu == NULL)
		return;
	MenuPrivate privateAccessor(menu);
	if (privateAccessor.Layout() == B_ITEMS_IN_ROW || !SnakeSelector::CustomLook()) {
		if (privateAccessor.Layout() != B_ITEMS_IN_ROW && SnakeSelector::TrailEnabled()) {
			// Haiku's own line, ending short of both edges: the snake trail runs down one of them, and the line would cross
			// it (both ends alike, whichever side the trail is on)
			BRect middle = Frame();
			middle.InsetBy(kSeparatorClearOfTrail, 0);
			BRegion region(middle);
			menu->PushState();
			menu->ConstrainClippingRegion(&region);
			BSeparatorItem::Draw();
			menu->PopState();
		} else
			BSeparatorItem::Draw();
		return;
	}

	const BRect frame = Frame();
	// (the menu's own low colour is not the colour it is drawn on in every menu: the Desktop's)
	rgb_color pillFill, pillText;
	const bool inPillMenu = SnakeSelector::PillMenu(menu, &pillFill, &pillText);
	const rgb_color low = inPillMenu ? pillFill : ui_color(B_MENU_BACKGROUND_COLOR);
	const bool dark = (low.red * 299 + low.green * 587 + low.blue * 114) / 1000 < 128;
	const rgb_color accent = SnakeSelector::Accent();
	// a mid tone for the line, with the accent in it
	const rgb_color grey = tint_color(low, dark ? 1.9f : 0.6f);
	rgb_color line = make_color((uint8)(grey.red + (accent.red - grey.red) * 0.4f),
		(uint8)(grey.green + (accent.green - grey.green) * 0.4f),
		(uint8)(grey.blue + (accent.blue - grey.blue) * 0.4f));

	const float y = frame.top + floorf(frame.Height() / 2);
	BRect pill(frame.left + 10, y, frame.right - 10, y + 1.5f);
	if (pill.Width() < 12)
		return;

	// fading out at both ends
	BGradientLinear gradient(pill.LeftTop(), pill.RightTop());
	rgb_color clear = line;
	clear.alpha = 0;
	line.alpha = 200;
	gradient.AddColor(clear, 0);
	gradient.AddColor(line, 70);
	gradient.AddColor(line, 185);
	gradient.AddColor(clear, 255);

	menu->PushState();
	menu->SetDrawingMode(B_OP_ALPHA);
	menu->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	menu->FillRoundRect(pill, 0.75f, 0.75f, gradient);
	menu->PopState();
}


void
SnakeMenuItem::Highlight(bool highlight)
{
	BMenu* menu = Menu();
	if (menu != NULL && SnakeSelector::MenuPaintsSelector(menu)) {
		// The trail's shape depends on the selection, so the whole menu is redrawn, not just this
		// row. Only from the window's own locked thread; otherwise the next draw catches up.
		if (menu->Window() != NULL && menu->Window()->IsLocked())
			menu->Invalidate();
	} else
		_inherited::Highlight(highlight);
}


void
SnakeMenuItem::_DrawMark(rgb_color color, bool active)
{
	BMenu* menu = Menu();
	menu->PushState();

	BRect r(Frame());
	float leftMargin;
	MenuPrivate(menu).GetItemMargins(&leftMargin, NULL, NULL, NULL);
	float gap = leftMargin / 4;
	r.right = r.left + leftMargin - gap;
	r.left += gap / 3;

	const BPoint center(floorf((r.left + r.right) / 2.0), floorf((r.top + r.bottom) / 2.0));
	const float size = floorf(std::min(r.Height() - 4, r.Width()) * 0.78f);

	// the check boxes' mark, smaller: the accent on the menu, the text's colour on the selected row (which is the
	// accent itself). The tick's middle is a little right of and below its box's.
	const rgb_color menuColor = ui_color(B_MENU_BACKGROUND_COLOR);
	const bool dark = (menuColor.red * 299 + menuColor.green * 587 + menuColor.blue * 114) / 1000 < 128;
	rgb_color mark = color;
	if (!active) {
		const rgb_color accent = SnakeSelector::Accent();
		mark = dark ? make_color((uint8)(accent.red + (255 - accent.red) * 0.2f),
				(uint8)(accent.green + (255 - accent.green) * 0.2f),
				(uint8)(accent.blue + (255 - accent.blue) * 0.2f))
			: SnakeSelector::Dark(accent);
		if (!IsEnabled()) {
			mark = make_color((uint8)(menuColor.red + (mark.red - menuColor.red) * 0.4f),
				(uint8)(menuColor.green + (mark.green - menuColor.green) * 0.4f),
				(uint8)(menuColor.blue + (mark.blue - menuColor.blue) * 0.4f));
		}
	}
	const BRect box(center.x - 0.69f * size, center.y - 0.32f * size, center.x + 0.31f * size,
		center.y + 0.68f * size);
	SnakeSelector::DrawTick(menu, box, mark, !active);

	menu->PopState();
}


void
SnakeMenuItem::_DrawShortcut(rgb_color color, bool menuHasSubmenus)
{
	BMenu* menu = Menu();
	uint32 modifiers = 0;
	char shortcut = Shortcut(&modifiers);
	BRect bounds = Frame();
	const bool active = IsSelected() && (IsEnabled() || Submenu() != NULL);
	// (the same background as the row's: the pill's on a menu with a picture behind it)
	rgb_color pillFill, pillText;
	const bool pill = SnakeSelector::PillMenu(menu, &pillFill, &pillText);
	const rgb_color background = pill ? pillFill : ui_color(B_MENU_BACKGROUND_COLOR);

	BFont font;
	menu->GetFont(&font);
	// start from the right and walk our way back
	float right = bounds.right - font.Size() * 0.6f;
	if (menuHasSubmenus)
		right -= bounds.Height() / 2;
	const float top = floorf(bounds.top + (bounds.Height() - kKeyHeight) / 2);

	char key[8];
	if (shortcut == B_DELETE)
		strlcpy(key, kDeleteShortcutUTF8, sizeof(key));
	else {
		key[0] = shortcut;
		key[1] = '\0';
	}
	float width = KeyWidth(menu, key);
	BRect cap(right - width, top, right, top + kKeyHeight - 1);
	DrawKey(menu, cap, key, active, IsEnabled(), background, color);
	right = cap.left - kKeyGap;

	static const uint32 order[4] = { B_COMMAND_KEY, B_CONTROL_KEY, B_OPTION_KEY, B_SHIFT_KEY };
	for (int i = 0; i < 4; i++) {
		if ((modifiers & order[i]) == 0)
			continue;
		const char* label = ModifierLabel(order[i]);
		width = KeyWidth(menu, label);
		cap.Set(right - width, top, right, top + kKeyHeight - 1);
		DrawKey(menu, cap, label, active, IsEnabled(), background, color);
		right = cap.left - kKeyGap;
	}
}

SnakeMenu::SnakeMenu(const char* name, menu_layout layout)
	:
	BMenu(name, layout)
{
}


void
SnakeMenu::AttachedToWindow()
{
	BMenu::AttachedToWindow();
	SnakeSelector::AttachLink(this);
}


void
SnakeMenu::DetachedFromWindow()
{
	SnakeSelector::DetachLink(this);
	BMenu::DetachedFromWindow();
}


void
SnakeMenu::DrawBackground(BRect updateRect)
{
	BMenu::DrawBackground(updateRect);
	SnakeSelector::DrawTrail(this);
}


BPoint
SnakeMenu::ScreenLocation()
{
	return SnakeSelector::LeftOpening(this, BMenu::ScreenLocation());
}


SnakePopUpMenu::SnakePopUpMenu(const char* name, bool radioMode, bool labelFromMarked,
	menu_layout layout)
	:
	BPopUpMenu(name, radioMode, labelFromMarked, layout)
{
}


void
SnakePopUpMenu::AttachedToWindow()
{
	BPopUpMenu::AttachedToWindow();
	SnakeSelector::AttachLink(this);
}


void
SnakePopUpMenu::DetachedFromWindow()
{
	SnakeSelector::DetachLink(this);
	BPopUpMenu::DetachedFromWindow();
}


void
SnakePopUpMenu::DrawBackground(BRect updateRect)
{
	BPopUpMenu::DrawBackground(updateRect);
	SnakeSelector::DrawTrail(this);
}

}	// namespace BPrivate


namespace BPrivate {

void
SnakeAdoptItems(BMenu* menu)
{
	if (menu == NULL)
		return;
	const bool bar = dynamic_cast<BMenuBar*>(menu) != NULL;
	for (int32 i = 0; i < menu->CountItems(); i++) {
		BMenuItem* item = menu->ItemAt(i);
		if (item == NULL)
			continue;
		// a plain separator (an add-on's AddSeparatorItem) is the stock bulky line: ours replaces it
		if (!bar && typeid(*item) == typeid(BSeparatorItem)) {
			menu->RemoveItem(i);
			delete item;
			menu->AddItem(new SnakeSeparatorItem(), i);
			continue;
		}
		BMenu* submenu = item->Submenu();
		if (submenu != NULL)
			SnakeAdoptItems(submenu);
		// (a bar's titles, items of ours and separators stay, and so do items of a class of their own, which draw themselves)
		const bool snakeItem = !bar && dynamic_cast<SnakeMenuItem*>(item) == NULL
			&& dynamic_cast<BSeparatorItem*>(item) == NULL && typeid(*item) == typeid(BMenuItem);
		// A plain BMenu does not tell the snake look when it opens (Tracker's own menus do), so it is replaced by one that does.
		const bool snakeMenu = submenu != NULL && typeid(*submenu) == typeid(BMenu);
		if (!snakeItem && !snakeMenu)
			continue;

		BMessage* message = item->Message() != NULL ? new BMessage(*item->Message()) : NULL;
		BLooper* looper = NULL;
		BHandler* handler = item->Target(&looper);
		const bool enabled = item->IsEnabled(), marked = item->IsMarked();
		uint32 modifiers = 0;
		const char shortcut = item->Shortcut(&modifiers);

		BMenu* target = submenu;
		if (snakeMenu) {
			SnakeMenu* replacement = new SnakeMenu(submenu->Name());
			while (submenu->CountItems() > 0) {
				BMenuItem* moved = submenu->RemoveItem((int32)0);
				replacement->AddItem(moved);
			}
			replacement->SetEnabled(submenu->IsEnabled());
			target = replacement;
		}

		BMenuItem* adopted;
		if (target != NULL)
			adopted = snakeItem ? new SnakeMenuItem(target, message) : new BMenuItem(target, message);
		else
			adopted = new SnakeMenuItem(item->Label(), message, shortcut, modifiers);
		if (target == NULL || snakeMenu) {
			// (the old item takes the old, now empty, menu with it)
			menu->RemoveItem(i);
			delete item;
		} else {
			// (the submenu moved to the new item; the old item is taken out and left alone, as freeing it would free the submenu)
			menu->RemoveItem(i);
		}
		if (handler != NULL)
			adopted->SetTarget(BMessenger(handler, looper));
		adopted->SetEnabled(enabled);
		adopted->SetMarked(marked);
		menu->AddItem(adopted, i);
	}
}

}	// namespace BPrivate
