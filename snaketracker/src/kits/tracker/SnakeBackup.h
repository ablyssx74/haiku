// A backup of SnakeTracker's settings and chosen icons in one file. The settings window (in Tracker) writes it; the
// SnakeTracker server puts it back, with Tracker and the Deskbar stopped, as they would save their own settings over it.
// Used by both, so it is all here.
//
// The file is a flattened BMessage: "file" messages (a path below the settings folder, and its bytes) and "kind" messages
// (a kind of file whose icon was chosen, with the icons the system's list of file types shows for it).
#ifndef SNAKE_BACKUP_H
#define SNAKE_BACKUP_H


#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <Bitmap.h>
#include <Directory.h>
#include <Entry.h>
#include <File.h>
#include <FindDirectory.h>
#include <Message.h>
#include <Mime.h>
#include <Path.h>
#include <String.h>
#include <StringList.h>


namespace SnakeBackup {

static const uint32 kFileWhat = 'SnBk';
static const char* const kIconsFolder = "Tracker/SnakeIcons";
static const off_t kLargestFile = 8 * 1024 * 1024;

// The settings files, below the settings folder; the chosen pictures are in kIconsFolder besides.
static const char* const kFiles[] = {
	"Tracker/SnakeSettings",
	"Tracker/SnakeFavorites",
	"snaketracker_wallpaper",
	"snaketracker_workspaces",
	"snaketracker_header",
	"snaketracker_tracker_icon.hvif",
	"deskbar/header_icon.hvif",
	"snaketracker_no_update_check",
	"snaketracker_no_update_ask"
};
static const int32 kFileCount = sizeof(kFiles) / sizeof(kFiles[0]);


// #pragma mark - the system's list of file types


// the icons the list shows for a kind now
static inline void
ReadKindState(const char* kind, BMessage* state)
{
	BMimeType mime(kind);
	if (!mime.IsInstalled())
		return;
	uint8* vector = NULL;
	size_t length = 0;
	if (mime.GetIcon(&vector, &length) == B_OK && vector != NULL && length > 0)
		state->AddData("vector", B_RAW_TYPE, vector, length, false);
	delete[] vector;
	const icon_size sizes[2] = { B_MINI_ICON, B_LARGE_ICON };
	const char* const fields[2] = { "mini", "large" };
	for (int i = 0; i < 2; i++) {
		BBitmap bitmap(BRect(0, 0, sizes[i] - 1, sizes[i] - 1), B_CMAP8);
		if (mime.GetIcon(&bitmap, sizes[i]) == B_OK)
			state->AddData(fields[i], B_RAW_TYPE, bitmap.Bits(), bitmap.BitsLength(), false);
	}
}


// makes the list show those icons for the kind (and none where the state has none)
static inline status_t
ApplyKindState(const char* kind, const BMessage& state)
{
	BMimeType mime(kind);
	status_t result = mime.InitCheck();
	if (result == B_OK && !mime.IsInstalled())
		result = mime.Install();
	if (result != B_OK)
		return result;
	const icon_size sizes[2] = { B_MINI_ICON, B_LARGE_ICON };
	const char* const fields[2] = { "mini", "large" };
	for (int i = 0; i < 2; i++) {
		const void* bits = NULL;
		ssize_t length = 0;
		BBitmap bitmap(BRect(0, 0, sizes[i] - 1, sizes[i] - 1), B_CMAP8);
		if (state.FindData(fields[i], B_RAW_TYPE, &bits, &length) == B_OK && length == bitmap.BitsLength()) {
			memcpy(bitmap.Bits(), bits, length);
			mime.SetIcon(&bitmap, sizes[i]);
		} else
			mime.SetIcon((const BBitmap*)NULL, sizes[i]);
	}
	const void* vector = NULL;
	ssize_t length = 0;
	if (state.FindData("vector", B_RAW_TYPE, &vector, &length) == B_OK)
		mime.SetIcon((const uint8*)vector, (size_t)length);
	else
		mime.SetIcon((const uint8*)NULL, 0);
	return B_OK;
}


// #pragma mark - files


static inline bool
SettingsPath(const char* name, BPath* path)
{
	return find_directory(B_USER_SETTINGS_DIRECTORY, path, true) == B_OK && path->Append(name) == B_OK;
}


static inline status_t
ReadAll(const char* path, BMessage* into, const char* field)
{
	BFile file(path, B_READ_ONLY);
	off_t length = 0;
	status_t result = file.InitCheck();
	if (result == B_OK)
		result = file.GetSize(&length);
	if (result != B_OK)
		return result;
	if (!file.IsFile() || length > kLargestFile)
		return B_BAD_VALUE;
	void* buffer = malloc(length > 0 ? (size_t)length : 1);
	if (buffer == NULL)
		return B_NO_MEMORY;
	if (file.Read(buffer, (size_t)length) != (ssize_t)length)
		result = B_IO_ERROR;
	else {
		// (an empty file, a flag, is kept as one: it has no data field)
		if (length > 0)
			result = into->AddData(field, B_RAW_TYPE, buffer, (ssize_t)length, false);
	}
	free(buffer);
	return result;
}


static inline status_t
WriteAll(const char* path, const void* data, ssize_t size)
{
	BPath parent;
	status_t result = BPath(path).GetParent(&parent);
	if (result == B_OK)
		result = create_directory(parent.Path(), 0755);
	if (result != B_OK)
		return result;
	BFile file(path, B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	if (file.InitCheck() != B_OK)
		return file.InitCheck();
	return size <= 0 || file.Write(data, size) == size ? B_OK : B_IO_ERROR;
}


// the names of the files in the icons folder
static inline void
IconFileNames(BStringList* names)
{
	BPath folder;
	if (!SettingsPath(kIconsFolder, &folder))
		return;
	BDirectory directory(folder.Path());
	BEntry entry;
	char name[B_FILE_NAME_LENGTH];
	while (directory.InitCheck() == B_OK && directory.GetNextEntry(&entry, false) == B_OK) {
		if (entry.IsFile() && entry.GetName(name) == B_OK)
			names->Add(name);
	}
}


// "type-text~html.original" gives "text/html"
static inline bool
KindOfOriginal(const BString& name, BString* kind)
{
	if (!name.StartsWith("type-") || !name.EndsWith(".original"))
		return false;
	name.CopyInto(*kind, 5, name.Length() - 5 - 9);
	kind->ReplaceAll('~', '/');
	return kind->Length() > 0;
}


// whether a backup may hold a file of that name: one of ours, nothing else
static inline bool
IsOurFile(const BString& name)
{
	for (int32 i = 0; i < kFileCount; i++) {
		if (name == kFiles[i])
			return true;
	}
	BString start(kIconsFolder);
	start << "/";
	if (!name.StartsWith(start))
		return false;
	BString leaf;
	name.CopyInto(leaf, start.Length(), name.Length() - start.Length());
	return leaf.Length() > 0 && leaf.FindFirst('/') < 0 && leaf != "." && leaf != "..";
}


// #pragma mark - the backup


static inline status_t
Collect(BMessage* backup)
{
	backup->MakeEmpty();
	backup->what = kFileWhat;
	backup->AddInt32("version", 1);

	BStringList names;
	for (int32 i = 0; i < kFileCount; i++)
		names.Add(kFiles[i]);
	BStringList icons;
	IconFileNames(&icons);
	for (int32 i = 0; i < icons.CountStrings(); i++) {
		BString name(kIconsFolder);
		name << "/" << icons.StringAt(i);
		names.Add(name);
		BString kind;
		if (KindOfOriginal(icons.StringAt(i), &kind)) {
			BMessage state;
			ReadKindState(kind.String(), &state);
			state.AddString("kind", kind);
			backup->AddMessage("kind", &state);
		}
	}

	for (int32 i = 0; i < names.CountStrings(); i++) {
		BPath path;
		if (!SettingsPath(names.StringAt(i).String(), &path) || !BEntry(path.Path()).Exists())
			continue;
		BMessage file;
		file.AddString("name", names.StringAt(i));
		const status_t result = ReadAll(path.Path(), &file, "data");
		if (result != B_OK)
			return result;
		backup->AddMessage("file", &file);
	}
	return B_OK;
}


static inline status_t
Save(const char* path)
{
	BMessage backup;
	status_t result = Collect(&backup);
	if (result != B_OK)
		return result;
	BFile file(path, B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	result = file.InitCheck();
	if (result == B_OK)
		result = backup.Flatten(&file);
	return result;
}


static inline status_t
Load(const char* path, BMessage* backup)
{
	BFile file(path, B_READ_ONLY);
	off_t length = 0;
	if (file.InitCheck() != B_OK)
		return file.InitCheck();
	if (file.GetSize(&length) != B_OK || length > 64 * 1024 * 1024 || backup->Unflatten(&file) != B_OK
		|| backup->what != kFileWhat || backup->GetInt32("version", 0) != 1)
		return B_BAD_DATA;
	return B_OK;
}


// Puts a loaded backup back: the settings and chosen icons become those of the backup. What was there before is first kept
// in "keep" (a backup file of its own). Tracker and the Deskbar must not be running.
static inline status_t
Apply(const BMessage& backup, const char* keep)
{
	status_t result = Save(keep);
	if (result != B_OK)
		return result;

	// the kinds of file that have a chosen icon now: what the list showed before it was chosen is put back, and kept for
	// the backup's choices below
	BStringList icons;
	IconFileNames(&icons);
	BMessage originals;
	for (int32 i = 0; i < icons.CountStrings(); i++) {
		BString kind;
		if (!KindOfOriginal(icons.StringAt(i), &kind))
			continue;
		BString name(kIconsFolder);
		name << "/" << icons.StringAt(i);
		BPath path;
		BFile file;
		BMessage original;
		if (SettingsPath(name.String(), &path) && file.SetTo(path.Path(), B_READ_ONLY) == B_OK
			&& original.Unflatten(&file) == B_OK) {
			ApplyKindState(kind.String(), original);
			originals.AddMessage(kind.String(), &original);
		}
	}

	// out with the present files, in with the backup's
	for (int32 i = 0; i < kFileCount; i++) {
		BPath path;
		if (SettingsPath(kFiles[i], &path))
			unlink(path.Path());
	}
	for (int32 i = 0; i < icons.CountStrings(); i++) {
		BString name(kIconsFolder);
		name << "/" << icons.StringAt(i);
		BPath path;
		if (SettingsPath(name.String(), &path))
			unlink(path.Path());
	}
	BMessage file;
	for (int32 i = 0; backup.FindMessage("file", i, &file) == B_OK; i++) {
		const BString name(file.GetString("name", ""));
		BString kind, leaf(name);
		leaf.Remove(0, leaf.FindLast('/') + 1);
		BPath path;
		// (the originals are this computer's: written below)
		if (!IsOurFile(name) || KindOfOriginal(leaf, &kind) || !SettingsPath(name.String(), &path))
			continue;
		const void* data = NULL;
		ssize_t size = 0;
		if (file.FindData("data", B_RAW_TYPE, &data, &size) != B_OK)
			size = 0;
		const status_t written = WriteAll(path.Path(), data, size);
		if (written != B_OK)
			result = written;
	}

	BMessage state;
	for (int32 i = 0; backup.FindMessage("kind", i, &state) == B_OK; i++) {
		const BString kind(state.GetString("kind", ""));
		if (kind.Length() == 0 || kind.FindFirst('~') >= 0 || !BMimeType::IsValid(kind.String()))
			continue;
		BMessage original;
		if (originals.FindMessage(kind.String(), &original) != B_OK)
			ReadKindState(kind.String(), &original);
		BString name(kind);
		name.ReplaceAll('/', '~');
		name.Prepend("type-");
		name.Prepend("/");
		name.Prepend(kIconsFolder);
		name << ".original";
		BPath path;
		BFile out;
		if (!SettingsPath(name.String(), &path) || create_directory(BString(path.Path()).Truncate(
				BString(path.Path()).FindLast('/')).String(), 0755) != B_OK
			|| out.SetTo(path.Path(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE) != B_OK
			|| original.Flatten(&out) != B_OK) {
			result = B_IO_ERROR;
			continue;
		}
		ApplyKindState(kind.String(), state);
	}
	return result;
}

}	// namespace SnakeBackup


#endif	// SNAKE_BACKUP_H
