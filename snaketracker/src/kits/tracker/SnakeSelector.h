/*
 * Rounded, beveled menu selector with a "snake trail" for Tracker's navigation menus -- the same look
 * as hDesktop's. The selector of the open menu path runs unbroken from the root menu through every
 * open submenu: a row extends to the edge facing its submenu, the submenu carries an "elbow bar"
 * down that edge to its own row, and concave fillets join the two.
 *
 * Every menu level is its own window, so each level draws its own piece (DrawTrail()) and the pieces
 * meet at the shared edge. The accent colour comes from Accent(); the bevel edges and the text colour
 * are derived from it.
 */
#ifndef _SNAKE_SELECTOR_H
#define _SNAKE_SELECTOR_H


#include <GraphicsDefs.h>
#include <Point.h>
#include <Rect.h>

class BMenu;
class BMenuItem;
class BView;


namespace SnakeSelector {

rgb_color	Accent();
rgb_color	ChosenAccent();	// (never the wallpaper's: for the SVG wallpaper, which is drawn in it)
bool		WallpaperPanel();	// (the Deskbar: the wallpaper behind it makes its panel)
bool		TrailEnabled();
bool		FlatFill();
rgb_color	Light(rgb_color);
rgb_color	Dark(rgb_color);
rgb_color	Outline(rgb_color);
rgb_color	TextOn(rgb_color accent);

// Selector for one item in a menu that doesn't draw the trail itself.
void		DrawLoneSelector(BView* view, BRect frame);

// A submenu records the row of its parent menu it was opened from, when it is attached (the parent's
// window is locked by the same thread then), and forgets it when it is detached. Both invalidate the
// parent so its row is redrawn with or without the edge that joins the submenu.
void		AttachLink(BMenu* submenu);
void		DetachLink(BMenu* submenu);

// Draws the trail pieces of a BNavMenu: its selected row, the elbow bar and fillets from the parent.
// Call after the menu's own background.
void		DrawTrail(BMenu* menu);

bool		MenuDrawsTrail(BMenu* menu);

// The check mark of check boxes (SnakeControlLook's), for a menu: a curved stroke with a soft shadow, drawn in
// \a box (it reaches a little above and to the right of it).
void		DrawTick(BView* view, const BRect& box, rgb_color color, bool shadow);

// The selection of a Tracker label (file name): a pill in a light tint of the accent, drawn under the text.
// \a active is false for a window that is not the active one (a more muted pill). Returns the colour for the text.
// The pill's colour and the colour of the text on it, over a background of colour \a low.
void		SelectionColors(const rgb_color& low, bool active, rgb_color* pill, rgb_color* text);

// On the Desktop there is no background to erase (it is the wallpaper): \a erase is false, and \a backdrop says
// whether the wallpaper is dark or light.
// \a radius rounds the corners; less than 0 rounds the whole of both ends.
rgb_color	DrawSelectionPill(BView* view, BRect frame, bool active, bool erase = true,
				const rgb_color* backdrop = NULL, float radius = -1);
bool		MenuPaintsSelector(BMenu* menu);

// The pill look of Tracker's popup menus (SnakeControlLook draws it): call CaptureMenuBackdrop() just before a popup
// menu opens, so the menu levels can paint the screen behind them as their background (a window is a rectangle and
// the pill's round ends would show square corners). PillMenu() says whether a menu level is drawn that way, and with
// which colours: \a fill is the pill's, \a text the colour of the items' text on it.
// BeginMenuChain() starts a menu chain (call it just before a menu opens); each menu level then has the screen behind it
// captured as it is about to open: CaptureMenuBackdrop() does both for a popup menu that opens at \a where, and
// CaptureSubmenuTile() for a submenu that opens beside its parent's row. CaptureMenuTile() takes a part of the screen
// that the caller has worked out, for menus that open somewhere else. WantsMenuTile() says whether a menu is drawn in the
// pill look (and so needs the capture at all).
// whether the Snake look of Tracker, the Deskbar and their menus is on (the preference "Snake look for Tracker and Deskbar")
bool		CustomLook();
// load the Snake control look for this program when the system's is another (Tracker and the Deskbar call it first thing)
void		InstallSnakeLook();
void		BeginMenuChain();
bool		WantsMenuTile(BMenu* menu);
void		CaptureMenuTile(BRect screenRect);
void		CaptureRootTile(BMenu* menu, BPoint where);
void		CaptureMenuBackdrop(BMenu* menu, BPoint where);
void		CaptureSubmenuTile(BMenu* submenu);
bool		PillMenu(BMenu* menu, rgb_color* fill, rgb_color* text);
// whether the arrow of an item is under the trail's bar (the snake passes through it), so it is not drawn
bool		ArrowHidden(BMenu* menu, BMenuItem* item);
// whether the menu is one of a Deskbar at the right of the screen, which open to the left; and where a submenu goes then
// (\a stock is where BMenu would put it: its y is kept)
bool		OpensLeft(BMenu* menu);
BPoint		LeftOpening(BMenu* menu, BPoint stock);
// the colours of the pill look, for the Deskbar's own panel (false when the Snake control look is not in use): the pill, the
// lit row, the dark box for a program's windows, the text on the pill and the text on the box
// draws a block in the selector colour, rounded and shaded like a raised bar (a lit row of the trail): \a round has the corners
// that are round (1 top left, 2 top right, 4 bottom right, 8 bottom left), \a closed the sides that are edges of the shape
// (1 left, 2 right, 4 top, 8 bottom)
// (the top and bottom edges are not edges between the columns \a openFrom and \a openTo: the snake runs through there)
bool		DrawRaised(BView* view, BRect rect, float radius, uint32 round, uint32 closed, int openFrom = 0,
				int openTo = -1);
bool		PillColors(rgb_color* fill, rgb_color* hot, rgb_color* box, rgb_color* text, rgb_color* boxText);

}	// namespace SnakeSelector


#endif	// _SNAKE_SELECTOR_H
