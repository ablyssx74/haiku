#include "SnakeDeskFont.h"

#include <math.h>
#include <string.h>

#include "TrackerSettings.h"


namespace BPrivate {
namespace SnakeDeskFont {

static bool sRead = false;
static bool sCustom = false;
static bool sShadow = false;
static BFont* sFont = NULL;
static font_height sInfo;
static float sHeight = 0;


void
Reload()
{
	TrackerSettings settings;
	if (sFont == NULL)
		sFont = new BFont();
	*sFont = *be_plain_font;

	const char* family = settings.SnakeDeskFont();
	const bool chosen = family != NULL && family[0] != '\0';
	uint16 face = (settings.SnakeDeskBold() ? B_BOLD_FACE : 0) | (settings.SnakeDeskItalic() ? B_ITALIC_FACE : 0);
	sCustom = chosen || face != 0;
	if (sCustom) {
		font_family name;
		if (chosen) {
			strlcpy(name, family, sizeof(name));
		} else {
			font_style style;
			sFont->GetFamilyAndStyle(&name, &style);
		}
		// (a family without that style keeps the nearest it has)
		sFont->SetFamilyAndFace(name, face != 0 ? face : B_REGULAR_FACE);
		sFont->SetSize(be_plain_font->Size());
	}
	sFont->GetHeight(&sInfo);
	sHeight = ceilf(sInfo.ascent + sInfo.descent) + 1;
	sShadow = settings.SnakeDeskShadow();
	sRead = true;
}


const BFont*
Font()
{
	if (!sRead)
		Reload();
	return sCustom ? sFont : NULL;
}


const font_height&
Info()
{
	return sInfo;
}


float
Height()
{
	return sHeight;
}


bool
Shadow()
{
	if (!sRead)
		Reload();
	return sShadow;
}

}	// namespace SnakeDeskFont
}	// namespace BPrivate
