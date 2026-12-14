// See SnakeCustomIcons.h. (hDesktop's "Edit Icon" reads pictures the same way.)
#include "SnakeCustomIcons.h"

#include <dlfcn.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <vector>

#include <Alert.h>
#include <AppFileInfo.h>
#include <Application.h>
#include <Autolock.h>
#include <Locker.h>
#include <fs_attr.h>
#include <fs_info.h>
#include <Bitmap.h>
#include <Button.h>
#include <DataIO.h>
#include <Directory.h>
#include <File.h>
#include <FilePanel.h>
#include <FindDirectory.h>
#include <IconUtils.h>
#include <LayoutBuilder.h>
#include <Message.h>
#include <Messenger.h>
#include <Mime.h>
#include <Node.h>
#include <NodeInfo.h>
#include <Path.h>
#include <String.h>
#include <StringView.h>
#include <SymLink.h>
#include <TranslationUtils.h>
#include <Window.h>

#include "Bitmaps.h"
#include "FSUtils.h"
#include "IconCache.h"
#include "Model.h"
#include "SnakeBackup.h"
#include "SnakeIconTheme.h"
#include "Tracker.h"


namespace BPrivate {
namespace SnakeIcons {

static const off_t kLargestFile = 8 * 1024 * 1024;
static const char* const kServerSignature = "application/x-vnd.snaketracker-server";
static const uint32 kServerRenderSvg = 'SnIR';		// (snaketracker_server.cpp)

static int32 sGeneration = 0;


int32
Generation()
{
	return atomic_get(&sGeneration);
}


// #pragma mark - where the pictures are kept


static bool
IconsFolder(BPath* path)
{
	return find_directory(B_USER_SETTINGS_DIRECTORY, path, true) == B_OK && path->Append("Tracker/SnakeIcons") == B_OK
		&& create_directory(path->Path(), 0755) == B_OK;
}


// A side panel line's picture and a single folder's are named by a number made of the path (or other name); a kind of
// file's by the kind.
static bool
NamedFile(const char* start, const char* key, BPath* path)
{
	uint64 hash = 14695981039346656037ULL;
	for (const char* c = key; *c != '\0'; c++)
		hash = (hash ^ (uint8)*c) * 1099511628211ULL;
	char name[40];
	snprintf(name, sizeof(name), "%s-%08" B_PRIx32 "%08" B_PRIx32, start, (uint32)(hash >> 32), (uint32)hash);
	return IconsFolder(path) && path->Append(name) == B_OK;
}


static bool
SideFile(const char* key, BPath* path)
{
	return NamedFile("side", key, path);
}


static bool
TypeFile(const char* type, BPath* path, const char* ending = "")
{
	if (type == NULL || type[0] == '\0' || strlen(type) >= B_MIME_TYPE_LENGTH)
		return false;
	BString name(type);
	name.ToLower();
	name.ReplaceAll('/', '~');
	name.Prepend("type-");
	name << ending;
	return IconsFolder(path) && path->Append(name.String()) == B_OK;
}


// #pragma mark - pictures


static bool
ReadBytes(const char* path, void** data, size_t* size)
{
	BFile file(path, B_READ_ONLY);
	off_t length = 0;
	if (file.InitCheck() != B_OK || !file.IsFile() || file.GetSize(&length) != B_OK || length < 4 || length > kLargestFile)
		return false;
	void* buffer = malloc((size_t)length);
	if (buffer == NULL)
		return false;
	if (file.Read(buffer, (size_t)length) != (ssize_t)length) {
		free(buffer);
		return false;
	}
	*data = buffer;
	*size = (size_t)length;
	return true;
}


static bool
IsVector(const void* data, size_t size)
{
	return size >= 4 && memcmp(data, "ncif", 4) == 0;
}


static bool
LooksLikeSvg(const void* data, size_t size)
{
	if (size == 0 || *(const char*)data == '\0')
		return false;
	BString start((const char*)data, (int32)std::min(size, (size_t)4096));
	int32 first = 0;
	while (first < start.Length() && strchr(" \t\r\n\xef\xbb\xbf", start[first]) != NULL)
		first++;
	return first < start.Length() && start[first] == '<' && start.FindFirst("<svg") >= 0;
}


// SVG pictures are drawn by librsvg, which is loaded when one is there to draw: the package is not required. (The 32-bit
// Tracker cannot load it: there the SnakeTracker server makes a PNG of an SVG picture when it is chosen.)
struct SvgLibrary {
	bool ok;
	void* (*newFromData)(const unsigned char*, size_t, void**);
	int (*renderDocument)(void*, void*, const double*, void**);
	void (*unref)(void*);
	void* (*surfaceCreate)(int, int, int);
	void* (*create)(void*);
	void (*destroy)(void*);
	void (*surfaceDestroy)(void*);
	void (*surfaceFlush)(void*);
	unsigned char* (*surfaceData)(void*);
	int (*surfaceStride)(void*);
};


static const SvgLibrary*
LoadSvgLibrary()
{
	static SvgLibrary sLibrary;
	if (sLibrary.ok)
		return &sLibrary;
	void* rsvg = dlopen("librsvg-2.so.2", RTLD_NOW | RTLD_GLOBAL);
	void* cairo = dlopen("libcairo.so.2", RTLD_NOW | RTLD_GLOBAL);
	void* gobject = dlopen("libgobject-2.0.so.0", RTLD_NOW | RTLD_GLOBAL);
	if (rsvg == NULL || cairo == NULL || gobject == NULL)
		return NULL;
	SvgLibrary library;
	library.newFromData = (void* (*)(const unsigned char*, size_t, void**))dlsym(rsvg, "rsvg_handle_new_from_data");
	library.renderDocument = (int (*)(void*, void*, const double*, void**))dlsym(rsvg, "rsvg_handle_render_document");
	library.unref = (void (*)(void*))dlsym(gobject, "g_object_unref");
	library.surfaceCreate = (void* (*)(int, int, int))dlsym(cairo, "cairo_image_surface_create");
	library.create = (void* (*)(void*))dlsym(cairo, "cairo_create");
	library.destroy = (void (*)(void*))dlsym(cairo, "cairo_destroy");
	library.surfaceDestroy = (void (*)(void*))dlsym(cairo, "cairo_surface_destroy");
	library.surfaceFlush = (void (*)(void*))dlsym(cairo, "cairo_surface_flush");
	library.surfaceData = (unsigned char* (*)(void*))dlsym(cairo, "cairo_image_surface_get_data");
	library.surfaceStride = (int (*)(void*))dlsym(cairo, "cairo_image_surface_get_stride");
	library.ok = library.newFromData != NULL && library.renderDocument != NULL && library.unref != NULL
		&& library.surfaceCreate != NULL && library.create != NULL && library.destroy != NULL
		&& library.surfaceDestroy != NULL && library.surfaceFlush != NULL && library.surfaceData != NULL
		&& library.surfaceStride != NULL;
	if (!library.ok)
		return NULL;
	sLibrary = library;
	return &sLibrary;
}


// An SVG picture drawn into a square B_RGBA32 bitmap, keeping its shape.
static bool
DrawSvg(const void* data, size_t length, BBitmap* bitmap)
{
	const SvgLibrary* svg = LoadSvgLibrary();
	if (svg == NULL)
		return false;
	void* handle = svg->newFromData((const unsigned char*)data, length, NULL);
	if (handle == NULL)
		return false;
	const int size = bitmap->Bounds().IntegerWidth() + 1;
	void* surface = svg->surfaceCreate(0 /* ARGB32 */, size, size);
	void* cairo = surface != NULL ? svg->create(surface) : NULL;
	bool drawn = false;
	if (cairo != NULL) {
		const double viewport[4] = { 0, 0, (double)size, (double)size };
		drawn = svg->renderDocument(handle, cairo, viewport, NULL) != 0;
		svg->destroy(cairo);
	}
	if (drawn) {
		svg->surfaceFlush(surface);
		const unsigned char* from = svg->surfaceData(surface);
		const int stride = svg->surfaceStride(surface);
		drawn = from != NULL && stride >= size * 4;
		for (int y = 0; drawn && y < size; y++) {
			const uint8* in = from + y * stride;
			uint8* out = (uint8*)bitmap->Bits() + y * bitmap->BytesPerRow();
			for (int x = 0; x < size; x++, in += 4, out += 4) {
				// (cairo's colors are multiplied by their opacity, a BBitmap's are not)
				const unsigned alpha = in[3];
				for (int c = 0; c < 3; c++)
					out[c] = alpha == 0 ? 0 : (uint8)std::min(255u, (in[c] * 255u + alpha / 2) / alpha);
				out[3] = (uint8)alpha;
			}
		}
	}
	if (surface != NULL)
		svg->surfaceDestroy(surface);
	svg->unref(handle);
	return drawn;
}


// An image the translators know, fitted into a square B_RGBA32 bitmap: each pixel the average of the part it covers.
static bool
DrawImage(const void* data, size_t length, BBitmap* bitmap)
{
	BMemoryIO stream(data, length);
	BBitmap* image = BTranslationUtils::GetBitmap(&stream);
	if (image == NULL)
		return false;
	// (a picture with a palette or in shades of grey, as some PNG files are, is turned into full colors)
	if (image->ColorSpace() != B_RGBA32 && image->ColorSpace() != B_RGB32) {
		BBitmap* full = new BBitmap(image->Bounds(), B_RGBA32);
		if (full->InitCheck() != B_OK || full->ImportBits(image) != B_OK) {
			delete full;
			delete image;
			return false;
		}
		delete image;
		image = full;
	}
	const int size = bitmap->Bounds().IntegerWidth() + 1;
	const int width = image->Bounds().IntegerWidth() + 1, height = image->Bounds().IntegerHeight() + 1;
	const float step = std::max(width, height) / (float)size;
	const float left = (size - width / step) / 2.0f, top = (size - height / step) / 2.0f;
	const bool opaque = image->ColorSpace() == B_RGB32;
	const int samples = std::max(1, std::min(8, (int)ceilf(step)));
	for (int y = 0; y < size; y++) {
		uint8* out = (uint8*)bitmap->Bits() + y * bitmap->BytesPerRow();
		for (int x = 0; x < size; x++, out += 4) {
			float sum[4] = { 0, 0, 0, 0 };
			for (int j = 0; j < samples; j++) {
				for (int i = 0; i < samples; i++) {
					const float sx = (x + (i + 0.5f) / samples - left) * step;
					const float sy = (y + (j + 0.5f) / samples - top) * step;
					if (sx < 0 || sy < 0 || sx >= width || sy >= height)
						continue;
					const uint8* in = (const uint8*)image->Bits() + (int)sy * image->BytesPerRow() + (int)sx * 4;
					const float alpha = opaque ? 255.0f : in[3];
					for (int c = 0; c < 3; c++)
						sum[c] += in[c] * alpha;
					sum[3] += alpha;
				}
			}
			for (int c = 0; c < 3; c++)
				out[c] = sum[3] > 0 ? (uint8)(sum[c] / sum[3]) : 0;
			out[3] = (uint8)(sum[3] / (samples * samples));
		}
	}
	delete image;
	return true;
}


static bool
DrawData(const void* data, size_t size, BBitmap* bitmap)
{
	if (bitmap == NULL || (bitmap->ColorSpace() != B_RGBA32 && bitmap->ColorSpace() != B_RGB32)
		|| bitmap->Bounds().IntegerWidth() != bitmap->Bounds().IntegerHeight())
		return false;
	// (drawn aside first, so that the bitmap stays as it was when the picture cannot be read)
	BBitmap drawn(bitmap->Bounds(), B_RGBA32);
	if (drawn.InitCheck() != B_OK)
		return false;
	bool ok;
	if (IsVector(data, size))
		ok = BIconUtils::GetVectorIcon((const uint8*)data, size, &drawn) == B_OK;
	else if (LooksLikeSvg(data, size))
		ok = DrawSvg(data, size, &drawn);
	else
		ok = DrawImage(data, size, &drawn);
	if (!ok)
		return false;
	for (int32 y = 0; y <= bitmap->Bounds().IntegerHeight(); y++) {
		memcpy((uint8*)bitmap->Bits() + y * bitmap->BytesPerRow(), (uint8*)drawn.Bits() + y * drawn.BytesPerRow(),
			(bitmap->Bounds().IntegerWidth() + 1) * 4);
	}
	return true;
}


static bool
DrawFile(const char* path, BBitmap* bitmap)
{
	void* data = NULL;
	size_t size = 0;
	if (!ReadBytes(path, &data, &size))
		return false;
	const bool ok = DrawData(data, size, bitmap);
	free(data);
	return ok;
}


bool
DrawSideIcon(const char* folder, BBitmap* bitmap)
{
	BPath path;
	return folder != NULL && folder[0] != '\0' && SideFile(folder, &path) && DrawFile(path.Path(), bitmap);
}


bool
HasTypeIcon(const char* type)
{
	BPath path;
	return TypeFile(type, &path) && BEntry(path.Path()).Exists();
}


bool
DrawTypeIcon(const char* type, BBitmap* bitmap)
{
	BPath path;
	return TypeFile(type, &path) && BEntry(path.Path()).Exists() && DrawFile(path.Path(), bitmap);
}


// #pragma mark - single folders


// The folders that have an icon of their own chosen: their paths are the lines of the file "folders". And the folders of
// the home folder that other systems treat as special: they have an icon of their own as the system's folders do, and keep
// the usual one when the icon of all folders is changed. They are looked up by node, as Tracker draws, so the nodes are
// kept (and read again after a change, and now and then: such a folder may be made at any time).
struct ChosenFolder {
	node_ref	node;
	BString		path;		// empty: a special folder of the home folder, with nothing chosen
};

static const char* const kDirectoryType = "application/x-vnd.Be-directory";
static const char* const kHomeFolders[] = { "Desktop", "Documents", "Downloads", "Pictures", "Music", "Videos",
	"Screenshots", "Games", "Dev", "Development" };
static bigtime_t sFoldersReadAt = 0;


static bool
IsHomeFolderName(const char* name)
{
	for (size_t i = 0; i < sizeof(kHomeFolders) / sizeof(kHomeFolders[0]); i++) {
		if (strcasecmp(name, kHomeFolders[i]) == 0)
			return true;
	}
	return false;
}


// one of those folders, directly in the home folder
static bool
IsHomeFolder(const entry_ref& ref)
{
	if (!IsHomeFolderName(ref.name))
		return false;
	BEntry entry(&ref), parent;
	BPath home;
	node_ref parentNode, homeNode;
	return entry.GetParent(&parent) == B_OK && parent.GetNodeRef(&parentNode) == B_OK
		&& find_directory(B_USER_DIRECTORY, &home) == B_OK && BEntry(home.Path(), true).GetNodeRef(&homeNode) == B_OK
		&& parentNode == homeNode;
}


static bool
HasOwnIconAttribute(const BNode& node)
{
	attr_info attribute;
	return node.GetAttrInfo("BEOS:ICON", &attribute) == B_OK
		|| node.GetAttrInfo("BEOS:L:STD_ICON", &attribute) == B_OK;
}

static BLocker sFoldersLock("snake folder icons");
static std::vector<ChosenFolder> sFolders;
static int32 sFoldersRead = -1;		// the generation they were read in


static void
ReadFolderPaths(std::vector<BString>& paths)
{
	BPath file;
	void* data = NULL;
	size_t size = 0;
	if (!IconsFolder(&file) || file.Append("folders") != B_OK || !ReadBytes(file.Path(), &data, &size))
		return;
	BString text((const char*)data, (int32)size);
	free(data);
	int32 start = 0;
	while (start < text.Length()) {
		int32 end = text.FindFirst('\n', start);
		if (end < 0)
			end = text.Length();
		BString line;
		text.CopyInto(line, start, end - start);
		if (line.Length() > 0)
			paths.push_back(line);
		start = end + 1;
	}
}


static status_t
ListFolder(const char* folder, bool chosen)
{
	std::vector<BString> paths;
	ReadFolderPaths(paths);
	BString text;
	for (size_t i = 0; i < paths.size(); i++) {
		if (paths[i] != folder)
			text << paths[i] << "\n";
	}
	if (chosen)
		text << folder << "\n";
	BPath file;
	if (!IconsFolder(&file) || file.Append("folders") != B_OK)
		return B_ERROR;
	BFile out(file.Path(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	if (out.InitCheck() != B_OK)
		return out.InitCheck();
	return out.Write(text.String(), text.Length()) == (ssize_t)text.Length() ? B_OK : B_IO_ERROR;
}


static bool
FindFolder(const node_ref& node, BString* path)
{
	BAutolock lock(sFoldersLock);
	const int32 now = Generation();
	if (sFoldersRead != now || system_time() - sFoldersReadAt > 3000000) {
		sFoldersRead = now;
		sFoldersReadAt = system_time();
		sFolders.clear();
		std::vector<BString> paths;
		ReadFolderPaths(paths);
		for (size_t i = 0; i < paths.size(); i++) {
			ChosenFolder folder;
			folder.path = paths[i];
			// (a link has an icon of its own: not followed)
			if (BEntry(paths[i].String(), false).GetNodeRef(&folder.node) == B_OK)
				sFolders.push_back(folder);
		}
		// (after the chosen ones, which are found first)
		BPath home;
		if (find_directory(B_USER_DIRECTORY, &home) == B_OK) {
			BDirectory directory(home.Path());
			BEntry entry;
			char name[B_FILE_NAME_LENGTH];
			while (directory.GetNextEntry(&entry, false) == B_OK) {
				ChosenFolder folder;
				entry_ref ref;
				if (entry.GetName(name) != B_OK || !IsHomeFolderName(name) || entry.GetRef(&ref) != B_OK)
					continue;
				// (it may be a link to a folder elsewhere)
				BEntry target(&ref, true);
				if (!target.IsDirectory() || target.GetNodeRef(&folder.node) != B_OK
					|| HasOwnIconAttribute(BNode(&target)))
					continue;
				sFolders.push_back(folder);
			}
		}
	}
	for (size_t i = 0; i < sFolders.size(); i++) {
		if (sFolders[i].node == node) {
			if (path != NULL)
				*path = sFolders[i].path;
			return true;
		}
	}
	return false;
}


// The folder icon the list of file types had before one was chosen for all folders.
static bool
DrawUsualFolderIcon(BBitmap* bitmap)
{
	BPath path;
	if (!TypeFile(kDirectoryType, &path, ".original"))
		return false;
	BFile in(path.Path(), B_READ_ONLY);
	BMessage original;
	const void* vector = NULL;
	ssize_t length = 0;
	return in.InitCheck() == B_OK && original.Unflatten(&in) == B_OK
		&& original.FindData("vector", B_RAW_TYPE, &vector, &length) == B_OK && DrawData(vector, (size_t)length, bitmap);
}


// A drive mounted after a theme was applied is in no list of folders: it takes the theme's picture for its sort of disk, as
// the disks that were mounted then did. (The theme's place is kept for a moment: this is asked each time a disk is drawn.)
static bool
VolumePicture(const node_ref& node, BString* picture)
{
	fs_info info;
	if (fs_stat_dev(node.device(), &info) != B_OK || info.root != node.node()
		|| (info.flags & (B_FS_IS_PERSISTENT | B_FS_IS_SHARED)) == 0)
		return false;
	const char* role = (info.flags & B_FS_IS_SHARED) != 0 ? "tracker/share"
		: (info.flags & B_FS_IS_REMOVABLE) != 0 && (info.flags & B_FS_IS_READONLY) != 0 ? "tracker/cd" : "tracker/harddisk";

	static BLocker lock("disk icons");
	static IconThemes::Theme theme;
	static int32 read = -1;
	static bigtime_t readAt = 0;
	BAutolock locker(lock);
	const int32 now = Generation();
	if (read != now || system_time() - readAt > 3000000) {
		read = now;
		readAt = system_time();
		theme = IconThemes::Theme();
		const BString name = IconThemes::Current();
		if (name.Length() > 0 && name != IconThemes::kStock) {
			const std::vector<IconThemes::Theme> themes = IconThemes::List();
			for (size_t i = 0; i < themes.size(); i++) {
				if (themes[i].name == name) {
					theme = themes[i];
					break;
				}
			}
		}
	}
	return theme.path.Length() > 0 && IconThemes::Has(theme, role, picture);
}


bool
HasFolderIcon(const node_ref& folder)
{
	BString path;
	if (FindFolder(folder, &path))
		return path.Length() > 0 || HasTypeIcon(kDirectoryType);
	return VolumePicture(folder, &path);
}


bool
DrawFolderIcon(const node_ref& folder, BBitmap* bitmap)
{
	BString path;
	if (!FindFolder(folder, &path))
		return VolumePicture(folder, &path) && DrawFile(path.String(), bitmap);
	if (path.Length() == 0)
		return HasTypeIcon(kDirectoryType) && DrawUsualFolderIcon(bitmap);
	BPath file;
	return NamedFile("folder", path.String(), &file) && DrawFile(file.Path(), bitmap);
}


// A system folder, or one with an icon of its own: not drawn as folders in general are.
static bool
IsSingleFolder(const entry_ref& ref)
{
	BNode node(&ref);
	node_ref nodeRef;
	if (node.InitCheck() != B_OK || !node.IsDirectory() || node.GetNodeRef(&nodeRef) != B_OK)
		return false;
	BEntry entry(&ref);
	BDirectory directory(&ref);
	BString chosen;
	// (a disk, or another volume's own folder)
	return directory.IsRootDirectory() || WellKnowEntryList::Match(&nodeRef) > (directory_which)-1 || FSIsDeskDir(&entry)
		|| HasOwnIconAttribute(node) || IsHomeFolder(ref) || (FindFolder(nodeRef, &chosen) && chosen.Length() > 0);
}


static void
InvalidateAll(BView* view)
{
	view->Invalidate();
	for (BView* child = view->ChildAt(0); child != NULL; child = child->NextSibling())
		InvalidateAll(child);
}


// Tracker's windows and the Desktop draw again (a change of the list of file types tells them itself; this one does not).
static void
RedrawWindows(BWindow* but, bigtime_t wait = 500000)
{
	std::vector<BMessenger> windows;
	if (!be_app->Lock())
		return;
	for (int32 i = 0; i < be_app->CountWindows(); i++) {
		BWindow* window = be_app->WindowAt(i);
		if (window != but)
			windows.push_back(BMessenger(window));
	}
	be_app->Unlock();
	for (size_t i = 0; i < windows.size(); i++) {
		if (windows[i].LockTargetWithTimeout(wait) != B_OK)
			continue;
		BLooper* looper = NULL;
		windows[i].Target(&looper);
		BWindow* window = dynamic_cast<BWindow*>(looper);
		if (window != NULL) {
			for (int32 j = 0; j < window->CountChildren(); j++)
				InvalidateAll(window->ChildAt(j));
		}
		looper->Unlock();
	}
}


// After a theme: hundreds of kinds changed at once, and a window (the Desktop's above all) is busy for seconds taking that in.
// Each is waited for, however long it takes, and all draw once more when the last notices have had time to arrive.
static int32
RedrawWhenFree(void*)
{
	static const bigtime_t kLater[3] = { 0, 2000000, 6000000 };
	for (int i = 0; i < 3; i++) {
		snooze(kLater[i]);
		RedrawWindows(NULL, B_INFINITE_TIMEOUT);
	}
	return 0;
}


void
NoteChanged()
{
	atomic_add(&sGeneration, 1);
}


void
Reload()
{
	atomic_add(&sGeneration, 1);
	// the icons kept by kind of file are let go: the Deskbar hears of no kind that changed, and none is told for the kinds
	// that take another's icon (its menu's folders are virtual directories, which take the folders' one)
	if (IconCache::sIconCache != NULL)
		IconCache::sIconCache->ForgetKinds();
	thread_id thread = spawn_thread(RedrawWhenFree, "redraw icons", B_NORMAL_PRIORITY, NULL);
	if (thread < 0 || resume_thread(thread) != B_OK)
		RedrawWindows(NULL);
}


// #pragma mark - choosing


// The picture of a chosen file: the file's own bytes if it is an icon or an image, else the icon the file has.
static bool
PictureOfFile(const entry_ref& ref, void** data, size_t* size, BString* problem)
{
	BPath source(&ref);
	if (source.InitCheck() != B_OK)
		return false;
	BBitmap probe(BRect(0, 0, 63, 63), B_RGBA32);
	if (ReadBytes(source.Path(), data, size)) {
		if (DrawData(*data, *size, &probe))
			return true;
		if (LooksLikeSvg(*data, *size)) {
			free(*data);
			*data = NULL;
			// (this Tracker cannot load librsvg: the server may be able to make a picture of it)
			BPath folder;
			if (IconsFolder(&folder) && folder.Append("svg.png") == B_OK) {
				BMessage request(kServerRenderSvg), answer;
				request.AddString("svg", source.Path());
				request.AddString("png", folder.Path());
				request.AddInt32("size", 256);
				unlink(folder.Path());
				if (BMessenger(kServerSignature).SendMessage(&request, &answer, 1000000, 10000000) == B_OK
					&& answer.GetBool("done", false) && ReadBytes(folder.Path(), data, size)) {
					unlink(folder.Path());
					return true;
				}
			}
			*problem = "SVG pictures need the librsvg package, which could not be used. Install it with HaikuDepot (or "
				"\"pkgman install librsvg\" in Terminal; librsvg_x86 on 32-bit Haiku), then choose the file again.";
			return false;
		}
		free(*data);
		*data = NULL;
	}

	BFile file(source.Path(), B_READ_ONLY);
	if (file.InitCheck() == B_OK) {
		uint8* icon = NULL;
		size_t length = 0;
		type_code type = 0;
		BNodeInfo info(&file);
		bool found = info.GetIcon(&icon, &length, &type) == B_OK && type == B_VECTOR_ICON_TYPE;
		if (!found) {
			free(icon);
			icon = NULL;
			BAppFileInfo app(&file);
			found = app.GetIcon(&icon, &length) == B_OK;
		}
		if (found && icon != NULL) {
			*data = malloc(length);
			if (*data != NULL) {
				memcpy(*data, icon, length);
				*size = length;
			}
		}
		free(icon);
		if (*data != NULL)
			return true;
	}
	*problem = "No icon could be read from that file. Choose an HVIF icon (as Icon-O-Matic exports it), a PNG or SVG "
		"picture or another image, or a file that has an icon of its own.";
	return false;
}


static status_t
WriteBytes(const char* path, const void* data, size_t size)
{
	BFile out(path, B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	if (out.InitCheck() != B_OK)
		return out.InitCheck();
	return out.Write(data, size) == (ssize_t)size ? B_OK : B_IO_ERROR;
}


bool
LoadPicture(const entry_ref& ref, void** data, size_t* size, BString* problem)
{
	return PictureOfFile(ref, data, size, problem);
}


bool
DrawPictureFile(const char* path, BBitmap* bitmap)
{
	return DrawFile(path, bitmap);
}


// #pragma mark - the system's list of file types


// What the list shows for the kind now, to be put back later.
static status_t
KeepOriginal(const char* type)
{
	BPath path;
	if (!TypeFile(type, &path, ".original"))
		return B_ERROR;
	if (BEntry(path.Path()).Exists())
		return B_OK;
	BMessage original;
	SnakeBackup::ReadKindState(type, &original);
	BFile out(path.Path(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	status_t result = out.InitCheck();
	if (result == B_OK)
		result = original.Flatten(&out);
	return result;
}


static status_t
RegisterIcon(const char* type, const void* data, size_t size)
{
	BMimeType mime(type);
	status_t result = mime.InitCheck();
	if (result == B_OK && !mime.IsInstalled())
		result = mime.Install();
	if (result != B_OK)
		return result;
	if (IsVector(data, size))
		return mime.SetIcon((const uint8*)data, size);

	const icon_size sizes[2] = { B_MINI_ICON, B_LARGE_ICON };
	for (int i = 0; i < 2 && result == B_OK; i++) {
		BRect bounds(0, 0, sizes[i] - 1, sizes[i] - 1);
		BBitmap full(bounds, B_RGBA32);
		BBitmap small(bounds, B_CMAP8);
		if (full.InitCheck() != B_OK || small.InitCheck() != B_OK || !DrawData(data, size, &full))
			return B_ERROR;
		result = BIconUtils::ConvertToCMAP8(&full, &small);
		if (result == B_OK)
			result = mime.SetIcon(&small, sizes[i]);
	}
	// a vector icon would be shown in place of the two pictures
	if (result == B_OK) {
		const status_t removed = mime.SetIcon((const uint8*)NULL, 0);
		if (removed != B_OK && removed != B_ENTRY_NOT_FOUND)
			result = removed;
	}
	return result;
}


static status_t
RestoreRegistered(const char* type)
{
	BPath path;
	if (!TypeFile(type, &path, ".original"))
		return B_ERROR;
	BFile in(path.Path(), B_READ_ONLY);
	BMessage original;
	status_t result = in.InitCheck();
	if (result == B_OK)
		result = original.Unflatten(&in);
	if (result == B_OK)
		result = SnakeBackup::ApplyKindState(type, original);
	if (result == B_OK)
		unlink(path.Path());
	return result;
}


// #pragma mark - the window


// #pragma mark - the Trash on the Desktop


static bool
TrashFile(bool full, BPath* path)
{
	return IconsFolder(path) && path->Append(full ? "trash-full" : "trash-empty") == B_OK;
}


bool
HasTrashIcon(bool full)
{
	BPath path;
	return TrashFile(full, &path) && BEntry(path.Path()).Exists();
}


bool
DrawTrashIcon(bool full, BBitmap* bitmap)
{
	BPath path;
	return TrashFile(full, &path) && DrawFile(path.Path(), bitmap);
}


class IconPreview : public BView {
public:
	IconPreview()
		:
		BView("preview", B_WILL_DRAW),
		fBitmap(NULL)
	{
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
		SetExplicitMinSize(BSize(95, 95));
		SetExplicitMaxSize(BSize(95, 95));
	}

	virtual ~IconPreview()
	{
		delete fBitmap;
	}

	void Set(BBitmap* bitmap)
	{
		delete fBitmap;
		fBitmap = bitmap;
		Invalidate();
	}

	virtual void Draw(BRect)
	{
		if (fBitmap == NULL)
			return;
		SetDrawingMode(B_OP_ALPHA);
		SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		DrawBitmap(fBitmap, BPoint(floorf((Bounds().Width() - fBitmap->Bounds().Width()) / 2),
			floorf((Bounds().Height() - fBitmap->Bounds().Height()) / 2)));
	}

private:
	BBitmap* fBitmap;
};


class IconWindow : public BWindow {
	enum {
		kChoose		= 'siCh',
		kChosen		= 'siFp',
		kRestore	= 'siRs',
		kRestoreKind = 'siRk'
	};

public:
	enum Mode {
		kSide,		// key: the name of a side panel line's picture
		kType,		// key: the kind of file
		kFolder,	// key: the path of the folder
		kTrash		// key: "full" or "empty"
	};

	// item: what is chosen for, whose icon is shown while none is chosen (or the Tracker resource "resource"). kind: for
	// a link, the kind of file it leads to when an icon was chosen for that whole kind, which can be taken back here too
	IconWindow(Mode mode, const char* key, const entry_ref& item, const char* title, const char* note,
		int32 resource = -1, const char* kind = "")
		:
		BWindow(BRect(0, 0, 100, 100), "Edit icon", B_TITLED_WINDOW,
			B_AUTO_UPDATE_SIZE_LIMITS | B_NOT_ZOOMABLE | B_NOT_RESIZABLE | B_ASYNCHRONOUS_CONTROLS | B_CLOSE_ON_ESCAPE),
		fMode(mode),
		fKey(key),
		fItem(item),
		fResource(resource),
		fKind(kind),
		fRestoreKind(NULL),
		fPanel(NULL)
	{
		fPreview = new IconPreview();
		BStringView* name = new BStringView("name", title);
		name->SetFont(be_bold_font);
		name->SetTruncation(B_TRUNCATE_END);
		name->SetExplicitMaxSize(BSize(380, B_SIZE_UNSET));
		BStringView* what = new BStringView("note", note);
		what->SetTruncation(B_TRUNCATE_END);
		what->SetExplicitMaxSize(BSize(380, B_SIZE_UNSET));
		BButton* choose = new BButton("choose", "Choose icon" B_UTF8_ELLIPSIS, new BMessage(kChoose));
		choose->SetToolTip("Choose an HVIF icon, a PNG or SVG picture, or any file whose icon you want.");
		fRestore = new BButton("restore", "Restore original", new BMessage(kRestore));
		BButton* close = new BButton("close", "Close", new BMessage(B_QUIT_REQUESTED));
		BString restoreKind("Restore all files");
		if (fKind.Length() > 0) {
			BMimeType mime(fKind.String());
			char description[B_MIME_TYPE_LENGTH] = "";
			if (mime.GetShortDescription(description) != B_OK || description[0] == '\0')
				strlcpy(description, fKind.String(), sizeof(description));
			restoreKind.SetToFormat("Restore all \"%s\" files", description);
		}
		fRestoreKind = new BButton("restorekind", restoreKind.String(), new BMessage(kRestoreKind));
		fRestoreKind->SetToolTip("An icon was chosen for every file of this kind: this puts the usual one back.");
		BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
			.SetInsets(B_USE_WINDOW_INSETS)
			.Add(name)
			.Add(what)
			.AddGroup(B_HORIZONTAL)
				.Add(fPreview)
				.AddGroup(B_VERTICAL, B_USE_SMALL_SPACING)
					.AddGlue()
					.Add(choose)
					.Add(fRestore)
					.AddGlue()
				.End()
				.AddGlue()
			.End()
			.Add(fRestoreKind)
			.AddGroup(B_HORIZONTAL)
				.AddGlue()
				.Add(close)
			.End();
		if (fKind.Length() == 0)
			fRestoreKind->Hide();
		Refresh();
		CenterOnScreen();
	}

	virtual ~IconWindow()
	{
		delete fPanel;
	}

	virtual void MessageReceived(BMessage* message)
	{
		switch (message->what) {
			case kChoose:
			{
				if (fPanel == NULL) {
					BMessenger self(this);
					fPanel = new BFilePanel(B_OPEN_PANEL, &self, NULL, B_FILE_NODE, false, new BMessage(kChosen));
					fPanel->Window()->SetTitle("Choose an icon");
				}
				fPanel->Show();
				break;
			}
			case kChosen:
			{
				entry_ref ref;
				if (message->FindRef("refs", &ref) == B_OK)
					Apply(ref);
				break;
			}
			case kRestore:
				Restore();
				break;
			case kRestoreKind:
			{
				BPath path;
				if (TypeFile(fKind.String(), &path))
					unlink(path.Path());
				atomic_add(&sGeneration, 1);
				const status_t result = RestoreRegistered(fKind.String());
				if (result != B_OK) {
					Tell((BString("The icon in the system's list of file types could not be put back: ")
						<< strerror(result)).String());
				}
				RedrawWindows(this);
				fRestoreKind->SetEnabled(false);
				Refresh();
				break;
			}
			default:
				BWindow::MessageReceived(message);
		}
	}

private:
	bool _File(BPath* path)
	{
		if (fMode == kType)
			return TypeFile(fKey.String(), path);
		if (fMode == kFolder)
			return NamedFile("folder", fKey.String(), path);
		if (fMode == kTrash)
			return TrashFile(fKey == "full", path);
		return SideFile(fKey.String(), path);
	}

	void Apply(const entry_ref& ref)
	{
		void* data = NULL;
		size_t size = 0;
		BString problem;
		if (!PictureOfFile(ref, &data, &size, &problem)) {
			Tell(problem.String());
			return;
		}
		BPath path;
		status_t result = _File(&path) ? B_OK : B_ERROR;
		if (result == B_OK && fMode == kType)
			result = KeepOriginal(fKey.String());
		// (the picture is in place before the list of file types changes: Tracker draws again when that does)
		if (result == B_OK)
			result = WriteBytes(path.Path(), data, size);
		if (result == B_OK && fMode == kFolder)
			result = ListFolder(fKey.String(), true);
		if (result == B_OK) {
			atomic_add(&sGeneration, 1);
			if (fMode == kFolder || fMode == kTrash)
				RedrawWindows(this);
			if (fMode == kType) {
				result = RegisterIcon(fKey.String(), data, size);
				if (result != B_OK) {
					Tell((BString("The icon shows in Tracker, but it could not be entered in the system's list of file "
						"types: ") << strerror(result)).String());
					result = B_OK;
				}
			}
		}
		free(data);
		if (result != B_OK)
			Tell((BString("The icon could not be kept: ") << strerror(result)).String());
		Refresh();
	}

	void Restore()
	{
		BPath path;
		if (!_File(&path))
			return;
		unlink(path.Path());
		if (fMode == kFolder)
			ListFolder(fKey.String(), false);
		atomic_add(&sGeneration, 1);
		if (fMode == kFolder || fMode == kTrash)
			RedrawWindows(this);
		if (fMode == kType) {
			const status_t result = RestoreRegistered(fKey.String());
			if (result != B_OK) {
				Tell((BString("The icon in the system's list of file types could not be put back: ")
					<< strerror(result)).String());
			}
		}
		Refresh();
	}

	void Tell(const char* text)
	{
		BAlert* alert = new BAlert("", text, "OK", NULL, NULL, B_WIDTH_AS_USUAL, B_WARNING_ALERT);
		alert->Go(NULL);
	}

	void Refresh()
	{
		BBitmap* bitmap = new BBitmap(BRect(0, 0, 63, 63), B_RGBA32);
		BPath path;
		bool chosen = _File(&path) && BEntry(path.Path()).Exists();
		bool drawn = chosen && DrawFile(path.Path(), bitmap);
		if (!drawn && fMode == kType) {
			BMimeType mime(fKey.String());
			drawn = mime.GetIcon(bitmap, (icon_size)64) == B_OK;
		}
		if (!drawn && fResource >= 0)
			drawn = GetTrackerResources()->GetIconResource(fResource, (icon_size)64, bitmap) == B_OK;
		if (!drawn && fMode == kFolder) {
			// as Tracker draws it (the system folders' icons are its own), on the color of the window
			delete bitmap;
			bitmap = new BBitmap(BRect(0, 0, 63, 63), B_RGB32, true);
			BView* view = new BView(bitmap->Bounds(), "icon", B_FOLLOW_NONE, 0);
			bitmap->AddChild(view);
			Model model(&fItem, true);
			if (model.InitCheck() == B_OK && bitmap->Lock()) {
				view->SetHighColor(ui_color(B_PANEL_BACKGROUND_COLOR));
				view->SetLowColor(view->HighColor());
				view->FillRect(view->Bounds());
				view->SetDrawingMode(B_OP_ALPHA);
				view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
				IconCache::sIconCache->Draw(&model, view, B_ORIGIN, kNormalIcon, BSize(63, 63), false);
				view->Sync();
				bitmap->Unlock();
				drawn = true;
			}
		}
		if (!drawn)
			drawn = BNodeInfo::GetTrackerIcon(&fItem, bitmap, (icon_size)64) == B_OK;
		if (!drawn) {
			delete bitmap;
			bitmap = NULL;
		}
		fPreview->Set(bitmap);
		fRestore->SetEnabled(chosen);
	}

	const Mode		fMode;
	const BString	fKey;
	const entry_ref	fItem;
	const int32		fResource;
	const BString	fKind;
	BButton*		fRestoreKind;
	IconPreview*	fPreview;
	BButton*		fRestore;
	BFilePanel*		fPanel;
};


static BMessenger sWindow;


static void
ShowWindow(IconWindow* window)
{
	if (sWindow.IsValid())
		sWindow.SendMessage(B_QUIT_REQUESTED);
	sWindow = BMessenger(window);
	window->Show();
}


void
ShowSideIconWindow(const char* key, const char* title, const entry_ref& shown, const char* note, int32 resource)
{
	ShowWindow(new IconWindow(IconWindow::kSide, key, shown, title, note, resource));
}


void
ShowTrashIconWindow(bool full, const entry_ref& trash)
{
	ShowWindow(new IconWindow(IconWindow::kTrash, full ? "full" : "empty", trash, full ? "Trash, full" : "Trash, empty",
		"The Trash's icon on the Desktop, and in the side panel.", full ? R_TrashFullIcon : R_TrashIcon));
}


void
ShowItemIconWindow(const entry_ref& item)
{
	// a link has an icon of its own, whatever it leads to (links to programs of one kind would all look alike otherwise)
	if (BEntry(&item, false).IsSymLink()) {
		BPath path(&item);
		if (path.InitCheck() != B_OK)
			return;
		char kind[B_MIME_TYPE_LENGTH] = "";
		BEntry leadsTo(&item, true);
		BNode led(&leadsTo);
		if (led.InitCheck() == B_OK && !led.IsDirectory() && BNodeInfo(&led).GetType(kind) != B_OK)
			kind[0] = '\0';
		if (led.InitCheck() == B_OK && led.IsDirectory())
			strlcpy(kind, "application/x-vnd.Be-directory", sizeof(kind));
		BString title("Link \"");
		title << item.name << "\"";
		ShowWindow(new IconWindow(IconWindow::kFolder, path.Path(), item, title.String(),
			"Only this link changes, in Tracker's windows.", -1, HasTypeIcon(kind) ? kind : ""));
		return;
	}
	entry_ref ref = item;
	BEntry entry(&item, true);
	if (entry.InitCheck() == B_OK && entry.Exists())
		entry.GetRef(&ref);
	BNode node(&ref);
	char type[B_MIME_TYPE_LENGTH];
	if (node.InitCheck() != B_OK)
		return;
	if (IsSingleFolder(ref) || (node.IsDirectory() && IsHomeFolder(item))) {
		BPath path(&ref);
		if (path.InitCheck() == B_OK) {
			BString title(BDirectory(&ref).IsRootDirectory() ? "Volume \"" : "Folder \"");
			title << item.name << "\"";
			ShowWindow(new IconWindow(IconWindow::kFolder, path.Path(), ref, title.String(),
				"Only this one changes, in Tracker's windows."));
		}
		return;
	}
	if (node.IsDirectory())
		strlcpy(type, "application/x-vnd.Be-directory", sizeof(type));
	else if (BNodeInfo(&node).GetType(type) != B_OK || type[0] == '\0') {
		BMimeType guessed;
		if (BMimeType::GuessMimeType(&ref, &guessed) != B_OK || guessed.Type() == NULL)
			return;
		strlcpy(type, guessed.Type(), sizeof(type));
	}

	BString title;
	char description[B_MIME_TYPE_LENGTH] = "";
	if (node.IsDirectory())
		title = "All folders";
	else {
		BMimeType mime(type);
		if (mime.GetShortDescription(description) != B_OK || description[0] == '\0')
			strlcpy(description, type, sizeof(description));
		title.SetToFormat("All files of the kind \"%s\"", description);
	}
	uint8* own = NULL;
	size_t length = 0;
	type_code code = 0;
	BString note("Items with an icon of their own keep it.");
	if (BNodeInfo(&node).GetIcon(&own, &length, &code) == B_OK)
		note.SetToFormat("\"%s\" has an icon of its own: it will not change.", ref.name);
	free(own);
	ShowWindow(new IconWindow(IconWindow::kType, type, ref, title.String(), note.String()));
}

}	// namespace SnakeIcons
}	// namespace BPrivate
