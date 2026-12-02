#include "HeaderIcon.h"

#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include <Alert.h>
#include <Application.h>
#include <Bitmap.h>
#include <Button.h>
#include <Catalog.h>
#include <ControlLook.h>
#include <Entry.h>
#include <File.h>
#include <FilePanel.h>
#include <IconUtils.h>
#include <LayoutBuilder.h>
#include <Messenger.h>
#include <Locale.h>
#include <Node.h>
#include <Path.h>
#include <StringView.h>
#include <String.h>
#include <View.h>

#include "DeskbarUtils.h"
#include "ResourceSet.h"
#include "SnakeCustomIcons.h"
#include "SnakeHeader.h"
#include "icons.h"


static const char* kIconFileName = "header_icon.hvif";


static status_t
IconPath(BPath* path, bool create = false)
{
	status_t status = GetDeskbarSettingsDirectory(*path, create);
	if (status != B_OK)
		return status;
	return path->Append(kIconFileName);
}


bool UsesSystemLogo();


int64
HeaderIconStamp()
{
	BPath path;
	struct stat st;
	int64 stamp = 0;
	if (IconPath(&path) == B_OK && stat(path.Path(), &st) == 0)
		stamp = (int64)st.st_mtime * 1000003 + (int64)st.st_size + 1;
	// (the system's logo, when it is chosen: another picture, as the settings change)
	if (HeaderSettingsStamp() != 0 && UsesSystemLogo())
		stamp = stamp * 31 + HeaderSettingsStamp() + 7;
	return stamp;
}


BBitmap*
HeaderIconBitmap(int32 size)
{
	BBitmap* bitmap = new BBitmap(BRect(0, 0, size - 1, size - 1), B_RGBA32);
	if (bitmap->InitCheck() != B_OK) {
		delete bitmap;
		return NULL;
	}
	BPath path;
	if (HeaderSettingsStamp() != 0 && UsesSystemLogo() && SystemLogoPath(&path, true)
		&& BPrivate::SnakeIcons::DrawPictureFile(path.Path(), bitmap))
		return TrimmedToArt(bitmap);
	if (IconPath(&path) == B_OK && BPrivate::SnakeIcons::DrawPictureFile(path.Path(), bitmap))
		return bitmap;
	size_t dataSize;
	const void* data = AppResSet()->FindResource(B_VECTOR_ICON_TYPE, R_LeafLogoBitmap, &dataSize);
	if (data != NULL && BIconUtils::GetVectorIcon((const uint8*)data, dataSize, bitmap) == B_OK)
		return bitmap;
	delete bitmap;
	return NULL;
}


// What the settings file says, looked at again when it has changed.
static void
ReadSettings(int32* extra, int32* align, int32* valign = NULL, int32* size = NULL, bool* system = NULL)
{
	static int64 stamp = -1;
	static bool cachedSystem = false;
	static int32 cachedExtra = 0, cachedAlign = kHeaderAlignCenter, cachedVAlign = kHeaderAlignMiddle, cachedSize = 100;
	const int64 now = HeaderSettingsStamp();
	if (now != stamp) {
		stamp = now;
		ReadHeaderSettings(&cachedExtra, &cachedAlign, &cachedVAlign, &cachedSize, &cachedSystem);
	}
	*extra = cachedExtra;
	*align = cachedAlign;
	if (valign != NULL)
		*valign = cachedVAlign;
	if (size != NULL)
		*size = cachedSize;
	if (system != NULL)
		*system = cachedSystem;
}


bool
UsesSystemLogo()
{
	bool system;
	int32 extra, align;
	ReadSettings(&extra, &align, NULL, NULL, &system);
	return system;
}


int32
HeaderExtraHeight()
{
	int32 extra, align;
	ReadSettings(&extra, &align);
	return extra;
}


int32
HeaderAlignment()
{
	int32 extra, align;
	ReadSettings(&extra, &align);
	return align;
}


int32
HeaderVerticalAlignment()
{
	int32 extra, align, valign;
	ReadSettings(&extra, &align, &valign);
	return valign;
}


bool
CustomTrackerIcon(BBitmap* icon)
{
	BPath path;
	return icon != NULL && TrackerIconPath(&path) && BPrivate::SnakeIcons::DrawPictureFile(path.Path(), icon);
}


int32
HeaderIconPercent()
{
	int32 extra, align, valign, size;
	ReadSettings(&extra, &align, &valign, &size);
	return size;
}
