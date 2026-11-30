// The font of the names under the Desktop's icons, as chosen in the SnakeTracker Settings: a family, bold, italic, and a
// shadow behind the letters. Read at first use, and again by the Desktop when a setting changes.
#ifndef SNAKE_DESK_FONT_H
#define SNAKE_DESK_FONT_H


#include <Font.h>


namespace BPrivate {
namespace SnakeDeskFont {

void				Reload();
// NULL while the names are in the system's font as it is
const BFont*		Font();
// of that font (only while Font() is not NULL)
const font_height&	Info();
float				Height();
bool				Shadow();

}	// namespace SnakeDeskFont
}	// namespace BPrivate


#endif	// SNAKE_DESK_FONT_H
