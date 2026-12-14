// The icons the user chose ("Edit icon"): for a line of the side panel, and for a whole kind of file. An HVIF icon, a PNG
// or SVG picture or any other image can be chosen. The pictures are kept as they are in
// ~/config/settings/Tracker/SnakeIcons, and Tracker draws them from there at whatever size it needs.
//
// The system's folders (Home, config, Desktop, queries...), the home folder's Documents, Pictures, Music and the like,
// and folders with an icon of their own are changed one at a time, and show it in Tracker only.
//
// A kind of file's icon also goes into the system's list of file types, so that other programs show it: an HVIF icon as it
// is (sharp at any size), another picture as the 16 and 32 pixel, 256 colour pictures the list can hold. What the list held
// before is kept and put back by "Restore original".
#ifndef SNAKE_CUSTOM_ICONS_H
#define SNAKE_CUSTOM_ICONS_H


#include <Entry.h>
#include <Node.h>


class BBitmap;
class BString;


namespace BPrivate {
namespace SnakeIcons {

// goes up at every change
int32		Generation();
// the chosen pictures changed: what was drawn from them is made anew (without drawing any window again, as Reload() does)
void		NoteChanged();

// A chosen file as an icon: its own bytes if it is an HVIF icon, a PNG, SVG or other picture, else the icon the file
// has (the caller frees them). false: why not is in problem.
bool		LoadPicture(const entry_ref& ref, void** data, size_t* size, BString* problem);
// Draws such a file's picture into the bitmap (B_RGBA32 or B_RGB32, square). false: the bitmap is as it was.
bool		DrawPictureFile(const char* path, BBitmap* bitmap);

// An icon theme was applied (by this program or another): read the chosen pictures again and draw the windows.
void		Reload();

// Draws the chosen picture into the bitmap (B_RGBA32 or B_RGB32, square). false: none was chosen (the bitmap is as it was).
bool		DrawSideIcon(const char* path, BBitmap* bitmap);
bool		DrawTypeIcon(const char* type, BBitmap* bitmap);
bool		HasTypeIcon(const char* type);
// a single folder's own chosen icon: the system's folders, whose icons are not the one of all folders
bool		HasFolderIcon(const node_ref& folder);
bool		DrawFolderIcon(const node_ref& folder, BBitmap* bitmap);

// the Trash's own chosen icons, one while it is empty and one while it holds something (the Desktop's Trash, and the side
// panel's line while none is chosen for that alone)
bool		HasTrashIcon(bool full);
bool		DrawTrashIcon(bool full, BBitmap* bitmap);
void		ShowTrashIconWindow(bool full, const entry_ref& trash);

// The window to choose a side panel line's icon (key: the folder's path, or another name for the picture; shown: what the
// line stands for, whose icon is shown while none is chosen, or the Tracker resource of that number when it is not -1), or
// the one of an item in a window: that of every item of its kind, or, for a system folder or a folder with an icon of its
// own, of that folder alone. One window at a time.
void		ShowSideIconWindow(const char* key, const char* title, const entry_ref& shown, const char* note,
				int32 resource = -1);
void		ShowItemIconWindow(const entry_ref& item);

}	// namespace SnakeIcons
}	// namespace BPrivate


#endif	// SNAKE_CUSTOM_ICONS_H
