// An animated wallpaper: pieces made of image frames that move over the Desktop's own wallpaper, behind the icons. The
// scene chosen in SnakeTracker's settings (Animated Doodles) is the folder named on the first line of
// ~/config/settings/animated_wallpaper (empty, or no file: none); the lines after it hold the choices made for it (see
// Options). The Desktop picks a change up within half a second. Scenes are folders in ~/config/settings/AnimatedWallpapers
// and in the system's data/AnimatedWallpapers. A scene folder holds scene.info and a folder of frames (01.png, 02.png, ...)
// for each piece:
//     fps 12
//     piece <folder> count=5 y=200 spread=300 speed=90 scale=1.0 fade=1.0
// ("fade" below 1 makes it fainter, as if farther off; the pieces are drawn in the order of their lines, so the far ones
// come first.) A piece crosses the screen from left to right. With "from" and "to" it comes out of the distance instead: it starts at
// the size "from" times its picture, somewhere about the height y, and over "time" seconds grows to "to" times it as it
// flies out to a side, slowly while far off and faster as it nears. "rise" is how far it climbs (below 0: it sinks):
//     piece <folder> count=7 y=330 spread=160 speed=75 from=0.12 to=1.0 time=16 rise=-200
// A bird whose folder also has perch.png (and may have perch2.png: the same bird looking round), a picture of it sitting
// with its feet at the middle of the picture's foot, now and then flies down to a Desktop icon, rests on it for a while
// and flies off to join the others again.
// "group=bird" or "group=cloud" puts a line's pieces under the settings' choices for birds or clouds: shown or not, how
// many, how fast.
// Shadows: the wallpaper is looked over for its open sky (what reaches down from the top, evenly and not much darker);
// elsewhere, as on hills and buildings, a flying piece casts a soft shadow below and beside it, away from the brightest
// part of the sky. It is a guess from the picture's colors: nothing knows how far anything in it is.
// Only the areas the pieces leave and enter are drawn again, and nothing is drawn where windows cover the Desktop.
// app_server puts such an update on the screen whole, with the wallpaper, the pieces and the icons over them, so nothing
// flickers. (Built with gcc 2 on 32-bit Haiku.)
#ifndef SNAKE_ANIMATION_H
#define SNAKE_ANIMATION_H

#include <Bitmap.h>
#include <Directory.h>
#include <Entry.h>
#include <FindDirectory.h>
#include <MessageRunner.h>
#include <Messenger.h>
#include <OS.h>
#include <Path.h>
#include <Region.h>
#include <String.h>
#include <StringList.h>
#include <TranslationUtils.h>
#include <View.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

namespace BPrivate {

const uint32 kSnakeAnimationTick = 'SnAw';

class SnakeAnimation {
public:
	// what the settings say about the scene
	struct Options {
		Options()
			:
			showBirds(1),
			showClouds(1),
			shadows(1),
			birdCount(-1),
			cloudCount(-1),
			birdSpeed(100),
			cloudSpeed(100),
			shadowStrength(50),
			perching(1)
		{
		}

		int32 showBirds;
		int32 showClouds;
		int32 shadows;
		int32 birdCount;		// below 0: the scene's own number
		int32 cloudCount;
		int32 birdSpeed;		// in percent of the scene's own
		int32 cloudSpeed;
		int32 shadowStrength;	// 0 to 100: how much is taken for something to cast on, and how dark
		int32 perching;			// birds rest on Desktop icons now and then
	};

	SnakeAnimation()
		:
		fRunner(NULL),
		fInterval(0),
		fLooked(0),
		fLast(0),
		fFps(12),
		fKindCount(0),
		fPieceCount(0),
		fSolid(NULL),
		fColumns(0),
		fRows(0),
		fSunX(0),
		fSampled(0),
		fWallpaperHash(0),
		fIconCount(0),
		fIconsSeen(0),
		fPercher(-1),
		fPhase(kFlying),
		fPhaseTime(0),
		fNextPerch(0)
	{
	}

	~SnakeAnimation()
	{
		delete fRunner;
		Clear();
		delete[] fSolid;
	}

	// the folder of the scene chosen, or empty; and the choices made for it
	static BString Current(Options* _options = NULL)
	{
		BString folder;
		Options options;
		BPath path;
		if (ChoicePath(path)) {
			FILE* file = fopen(path.Path(), "r");
			if (file != NULL) {
				char line[B_PATH_NAME_LENGTH];
				bool first = true;
				while (fgets(line, sizeof(line), file) != NULL) {
					line[strcspn(line, "\r\n")] = '\0';
					if (first)
						folder = line;
					else {
						char* equals = strchr(line, '=');
						if (equals != NULL) {
							*equals = '\0';
							for (int i = 0; i < kOptionCount; i++) {
								if (strcmp(line, OptionName(i)) == 0)
									*OptionValue(options, i) = atoi(equals + 1);
							}
						}
					}
					first = false;
				}
				fclose(file);
			}
		}
		options.birdCount = min_c(options.birdCount, (int32)kMostOfAGroup);
		options.cloudCount = min_c(options.cloudCount, (int32)kMostOfAGroup);
		options.birdSpeed = max_c(10, min_c(options.birdSpeed, 300));
		options.cloudSpeed = max_c(10, min_c(options.cloudSpeed, 300));
		options.shadowStrength = max_c(0, min_c(options.shadowStrength, 100));
		if (_options != NULL)
			*_options = options;
		return folder;
	}

	static status_t Save(const char* folder, const Options& options)
	{
		BPath path;
		if (!ChoicePath(path))
			return B_ERROR;
		FILE* file = fopen(path.Path(), "w");
		if (file == NULL)
			return B_ERROR;
		fprintf(file, "%s\n", folder != NULL ? folder : "");
		Options copy = options;
		for (int i = 0; i < kOptionCount; i++)
			fprintf(file, "%s=%d\n", OptionName(i), (int)*OptionValue(copy, i));
		return fclose(file) == 0 ? B_OK : B_ERROR;
	}

	// how many birds and clouds a scene has of its own
	static void Counts(const char* folder, int32& birds, int32& clouds)
	{
		birds = clouds = 0;
		BString path(folder);
		path << "/scene.info";
		FILE* info = fopen(path.String(), "r");
		if (info == NULL)
			return;
		char line[512];
		while (fgets(line, sizeof(line), info) != NULL) {
			if (strncmp(line, "piece ", 6) != 0)
				continue;
			const char* count = strstr(line, " count=");
			const int number = count != NULL ? max_c(1, min_c(100, atoi(count + 7))) : 1;
			if (strstr(line, " group=bird") != NULL)
				birds += number;
			else if (strstr(line, " group=cloud") != NULL)
				clouds += number;
		}
		fclose(info);
	}

	// the scene folders there are, the user's own first; one of the user's stands in for the system's of the same name
	static void List(BStringList& folders)
	{
		const directory_which places[2] = { B_USER_SETTINGS_DIRECTORY, B_SYSTEM_DATA_DIRECTORY };
		BStringList names;
		for (int i = 0; i < 2; i++) {
			BPath path;
			if (find_directory(places[i], &path) != B_OK || path.Append("AnimatedWallpapers") != B_OK)
				continue;
			BDirectory directory(path.Path());
			BEntry entry;
			while (directory.GetNextEntry(&entry, true) == B_OK) {
				BPath scene;
				if (!entry.IsDirectory() || entry.GetPath(&scene) != B_OK)
					continue;
				BString info(scene.Path());
				info << "/scene.info";
				BString name(scene.Leaf());
				if (!BEntry(info.String()).Exists() || names.HasString(name))
					continue;
				names.Add(name);
				folders.Add(BString(scene.Path()));
			}
		}
	}

	// the view that draws the Desktop, once it is in its window
	void Start(BView* view)
	{
		fTarget = BMessenger(view);
		Wait(1000000);
	}

	// Shadows need to know the wallpaper: true when it is time to look at it again. The view then asks SampleRect() for its
	// thin strips of it, and hands what they hold to Sampled(); true from that: the picture has changed, and the whole of
	// it is wanted (SetWallpaper()).
	bool WantsWallpaper() const
	{
		return fOptions.shadows != 0 && fPieceCount > 0 && system_time() - fSampled > 3000000;
	}

	static BRect SampleRect(BRect bounds, int which)
	{
		const float y = bounds.top + (int)(bounds.Height() * (0.2f + 0.3f * which));
		return BRect(bounds.left, y, bounds.right, y + 1);
	}

	bool Sampled(BBitmap* const* strips, int count)
	{
		fSampled = system_time();
		uint32 hash = 2166136261u;
		for (int i = 0; i < count; i++) {
			if (strips[i] == NULL)
				continue;
			const uint8* bits = (const uint8*)strips[i]->Bits();
			for (int32 at = 0; at < strips[i]->BitsLength(); at += 13)
				hash = (hash ^ bits[at]) * 16777619u;
		}
		hash += fOptions.shadowStrength;
		if (fSolid != NULL && hash == fWallpaperHash)
			return false;
		fWallpaperHash = hash;
		return true;
	}

	// the wallpaper as the view shows it (B_RGB32), or NULL when there is none: no shadows then
	void SetWallpaper(const BBitmap* picture)
	{
		delete[] fSolid;
		fSolid = NULL;
		if (picture == NULL)
			return;
		const int width = picture->Bounds().IntegerWidth() + 1, height = picture->Bounds().IntegerHeight() + 1;
		fColumns = width / kCell;
		fRows = height / kCell;
		if (fColumns < 8 || fRows < 8)
			return;
		const int cells = fColumns * fRows;
		float* light = new float[cells];
		float* color = new float[cells * 3];
		float* rough = new float[cells];
		for (int row = 0; row < fRows; row++) {
			for (int column = 0; column < fColumns; column++) {
				float sum[3] = { 0, 0, 0 }, change = 0;
				int count = 0;
				for (int y = row * kCell; y < (row + 1) * kCell; y += 2) {
					const uint8* line = (const uint8*)picture->Bits() + y * picture->BytesPerRow() + column * kCell * 4;
					for (int x = 0; x < kCell; x += 2) {
						const uint8* pixel = line + x * 4;
						for (int c = 0; c < 3; c++)
							sum[c] += pixel[2 - c];
						if (x > 0) {
							for (int c = 0; c < 3; c++)
								change += abs(pixel[c] - pixel[c - 8]);
						}
						count++;
					}
				}
				const int at = row * fColumns + column;
				for (int c = 0; c < 3; c++)
					color[at * 3 + c] = sum[c] / count;
				light[at] = 0.299f * color[at * 3] + 0.587f * color[at * 3 + 1] + 0.114f * color[at * 3 + 2];
				rough[at] = change / (count * 2);
			}
		}
		// how uneven the top of the picture is: the sky may be that uneven further down, and a little more
		float* sorted = new float[fColumns * 4];
		memcpy(sorted, rough, fColumns * 4 * sizeof(float));
		qsort(sorted, fColumns * 4, sizeof(float), CompareFloats);
		const float limit = max_c(9.0f, sorted[fColumns * 2] * 3);
		delete[] sorted;
		// the light of the sky at the top of each column, and where the brightest of it is
		float* above = new float[fColumns];
		float brightest = -1;
		for (int column = 0; column < fColumns; column++) {
			float four[4];
			for (int row = 0; row < 4; row++)
				four[row] = light[row * fColumns + column];
			qsort(four, 4, sizeof(float), CompareFloats);
			above[column] = four[1];
			if (above[column] > brightest) {
				brightest = above[column];
				fSunX = (column + 0.5f) * kCell;
			}
		}
		// the sky: from the top, on into neighbors much like it and not much darker than the column's top
		const float darker = 62 - 0.4f * fOptions.shadowStrength;
		uint8* sky = new uint8[cells];
		memset(sky, 0, cells);
		int* waiting = new int[cells];
		int pending = 0;
		for (int column = 0; column < fColumns; column++) {
			if (rough[column] <= limit * 1.5f) {
				sky[column] = 1;
				waiting[pending++] = column;
			}
		}
		while (pending > 0) {
			const int at = waiting[--pending];
			const int row = at / fColumns, column = at % fColumns;
			const int next[4] = { row + 1 < fRows ? at + fColumns : -1, row > 0 ? at - fColumns : -1,
				column + 1 < fColumns ? at + 1 : -1, column > 0 ? at - 1 : -1 };
			for (int i = 0; i < 4; i++) {
				const int other = next[i];
				if (other < 0 || sky[other] != 0 || rough[other] > limit
					|| light[other] < above[other % fColumns] - darker)
					continue;
				float apart = 0;
				for (int c = 0; c < 3; c++)
					apart += fabsf(color[at * 3 + c] - color[other * 3 + c]);
				if (apart / 3 >= 13)
					continue;
				sky[other] = 1;
				waiting[pending++] = other;
			}
		}
		// one skyline: for each column the lowest row down to which it is mostly sky, then the middle one of its neighbors
		int* line = new int[fColumns];
		for (int column = 0; column < fColumns; column++) {
			int count = 0;
			line[column] = 0;
			for (int row = 0; row < fRows; row++) {
				if (sky[row * fColumns + column] != 0 && ++count >= 0.7f * (row + 1))
					line[column] = row + 1;
			}
		}
		fSolid = new uint8[cells];
		for (int column = 0; column < fColumns; column++) {
			int near[9];
			int count = 0;
			for (int i = max_c(0, column - 4); i <= min_c(fColumns - 1, column + 4); i++)
				near[count++] = line[i];
			qsort(near, count, sizeof(int), CompareInts);
			for (int row = 0; row < fRows; row++)
				fSolid[row * fColumns + column] = row >= near[count / 2] ? 255 : 0;
		}
		delete[] line;
		delete[] waiting;
		delete[] sky;
		delete[] above;
		delete[] rough;
		delete[] color;
		delete[] light;
	}

	// Birds perch on Desktop icons: true when the view should tell where those are now (SetIcons(), each the square of an
	// icon's picture, in the view's places).
	bool WantsIcons() const
	{
		return fOptions.perching != 0 && fOptions.showBirds != 0 && fPieceCount > 0
			&& system_time() - fIconsSeen > (fPhase == kFlying ? 1000000 : 250000);
	}

	void SetIcons(const BRect* icons, int count)
	{
		fIconsSeen = system_time();
		fIconCount = min_c(count, (int)kMostIcons);
		for (int i = 0; i < fIconCount; i++)
			fIcons[i] = icons[i];
	}

	// the next frame: the places that change are asked to be drawn again
	void Tick(BView* view)
	{
		const bigtime_t now = system_time();
		if (now - fLooked > 500000) {
			fLooked = now;
			Look(view);
		}
		if (fPieceCount == 0) {
			Wait(500000);
			return;
		}
		Wait(1000000 / fFps);
		// (after a pause, as when the Desktop was busy, the pieces go on from where they are)
		const float passed = min_c((now - fLast) / 1000000.0f, 0.2f);
		fLast = now;
		const BRect bounds = view->Bounds();
		BRegion changed;
		for (int i = 0; i < fPieceCount; i++) {
			Piece& piece = fPieces[i];
			const Kind& kind = fKinds[piece.kind];
			if (piece.shown.IsValid())
				changed.Include(piece.shown);
			if (piece.shade.IsValid())
				changed.Include(piece.shade);
			piece.shade = BRect();
			if (!Shown(kind)) {
				piece.shown = BRect();
				continue;
			}
			const float step = passed * (kind.group == kBirds ? fOptions.birdSpeed
				: kind.group == kClouds ? fOptions.cloudSpeed : 100) / 100.0f;
			piece.frame++;
			if (i == fPercher) {
				Perch(piece, kind, bounds, passed, step);
				changed.Include(piece.shown);
				continue;
			}
			if (kind.levels > 1)
				FlyNearer(piece, kind, bounds, step);
			else {
				piece.x += piece.speed * step;
				if (piece.x > bounds.Width())
					piece.x = -kind.width[0];
				const float x = bounds.left + (int)piece.x, y = bounds.top + (int)piece.y;
				piece.shown.Set(x, y, x + kind.width[0] - 1, y + kind.height[0] - 1);
			}
			changed.Include(piece.shown);
			if (fOptions.shadows != 0 && fSolid != NULL) {
				CastShadow(piece, kind, bounds);
				if (piece.shade.IsValid())
					changed.Include(piece.shade);
			}
		}
		ChoosePercher(bounds, now);
		Order();
		view->Invalidate(&changed);
	}

	// over the wallpaper, before the icons are drawn
	void Draw(BView* view, BRect update)
	{
		if (fPieceCount == 0)
			return;
		view->PushState();
		view->SetDrawingMode(B_OP_ALPHA);
		view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		// the shadows lie on the wallpaper, under everything that flies
		for (int i = 0; i < fPieceCount; i++) {
			const Piece& piece = fPieces[fOrder[i]];
			if (piece.shade.IsValid() && piece.shadow != NULL && update.Intersects(piece.shade))
				view->DrawBitmap(piece.shadow, piece.shade.OffsetToCopy(B_ORIGIN), piece.shade);
		}
		for (int i = 0; i < fPieceCount; i++) {
			const Piece& piece = fPieces[fOrder[i]];
			if (fOrder[i] == fPercher || !piece.shown.IsValid() || !update.Intersects(piece.shown))
				continue;
			const Kind& kind = fKinds[piece.kind];
			view->DrawBitmap(kind.pictures[piece.level * kind.frameCount + piece.frame % kind.frameCount],
				piece.shown.LeftTop());
		}
		view->PopState();
	}

	// after the icons: the bird that is landing on one, sitting there or leaving it
	void DrawOver(BView* view, BRect update)
	{
		if (fPercher < 0 || fPercher >= fPieceCount)
			return;
		const Piece& piece = fPieces[fPercher];
		if (!piece.shown.IsValid() || !update.Intersects(piece.shown))
			return;
		const Kind& kind = fKinds[piece.kind];
		BBitmap* picture = kind.pictures[piece.level * kind.frameCount + piece.frame % kind.frameCount];
		if (fPhase == kResting) {
			// (looks round now and then)
			const bool round = kind.rest[1] != NULL && fmodf(fPhaseTime, 3.7f) > 2.6f;
			picture = kind.rest[round ? 1 : 0];
		}
		if (picture == NULL)
			return;
		view->PushState();
		view->SetDrawingMode(B_OP_ALPHA);
		view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		view->DrawBitmap(picture, piece.shown.LeftTop());
		view->PopState();
	}

private:
	enum { kMaxKinds = 24, kMaxFrames = 120, kMaxPieces = 200, kLevels = 20, kMostOfAGroup = 40, kCell = 6,
		kOptionCount = 9, kMostIcons = 64 };
	enum { kOther, kBirds, kClouds };
	enum { kFlying, kLanding, kResting, kLeaving };

	// A moving picture: its frames, and for one that comes out of the distance the frames again at each of its sizes.
	struct Kind {
		BBitmap** pictures;		// levels * frameCount of them, the farthest (smallest) level first
		int frameCount;
		int levels;
		float width[kLevels];
		float height[kLevels];
		float from;
		float to;
		int group;
		uint8** shades;		// each picture's shape, blurred, for its shadow; made when first wanted
		BBitmap* source[2];	// the bird sitting, as its pictures are
		BBitmap* rest[2];	// ... and at the size for the icons there are now
		int restHeight;
		// its line of the scene, from which its pieces are made
		int count;
		float y;
		float spread;
		float speed;
		float time;
		float rise;
	};

	struct Piece {
		int kind;
		float x;
		float y;
		float speed;
		unsigned frame;
		BRect shown;
		int level;
		// for one that comes out of the distance: its flight
		int number;
		int flights;
		float age;
		float life;
		float startX;
		float startY;
		float goX;
		float goY;
		float spread;
		float row;
		float rise;
		float size;		// of its picture, now
		BRect shade;		// where its shadow is, when it casts one
		BBitmap* shadow;	// as large as the largest of its pictures
	};

	static const char* OptionName(int i)
	{
		static const char* const names[kOptionCount] = { "show_birds", "show_clouds", "shadows", "bird_count",
			"cloud_count", "bird_speed", "cloud_speed", "shadow_strength", "perching" };
		return names[i];
	}

	static int32* OptionValue(Options& options, int i)
	{
		int32* const values[kOptionCount] = { &options.showBirds, &options.showClouds, &options.shadows,
			&options.birdCount, &options.cloudCount, &options.birdSpeed, &options.cloudSpeed, &options.shadowStrength,
			&options.perching };
		return values[i];
	}

	static int CompareFloats(const void* a, const void* b)
	{
		return *(const float*)a < *(const float*)b ? -1 : *(const float*)a > *(const float*)b;
	}

	static int CompareInts(const void* a, const void* b)
	{
		return *(const int*)a - *(const int*)b;
	}

	bool Shown(const Kind& kind) const
	{
		return kind.group == kBirds ? fOptions.showBirds != 0 : kind.group != kClouds || fOptions.showClouds != 0;
	}

	// how much a cell of the wallpaper takes a shadow, smoothly from cell to cell
	float Solid(float x, float y) const
	{
		const float across = max_c(0.0f, min_c(fColumns - 1.0f, x / kCell - 0.5f));
		const float down = max_c(0.0f, min_c(fRows - 1.0f, y / kCell - 0.5f));
		const int column = (int)across, row = (int)down;
		const int right = min_c(column + 1, fColumns - 1), under = min_c(row + 1, fRows - 1);
		const float fx = across - column, fy = down - row;
		const float top = fSolid[row * fColumns + column] * (1 - fx) + fSolid[row * fColumns + right] * fx;
		const float foot = fSolid[under * fColumns + column] * (1 - fx) + fSolid[under * fColumns + right] * fx;
		return (top * (1 - fy) + foot * fy) / 255.0f;
	}

	// a picture's opacity, spread out by two passes of a small average
	static uint8* Blurred(const BBitmap* picture)
	{
		const int width = picture->Bounds().IntegerWidth() + 1, height = picture->Bounds().IntegerHeight() + 1;
		uint8* shade = new uint8[width * height];
		uint8* other = new uint8[width * height];
		for (int y = 0; y < height; y++) {
			const uint8* line = (const uint8*)picture->Bits() + y * picture->BytesPerRow();
			for (int x = 0; x < width; x++)
				shade[y * width + x] = line[x * 4 + 3];
		}
		const int reach = max_c(1, min_c(6, width / 40));
		for (int pass = 0; pass < 2; pass++) {
			for (int along = 0; along < 2; along++) {
				for (int y = 0; y < height; y++) {
					for (int x = 0; x < width; x++) {
						int sum = 0;
						for (int d = -reach; d <= reach; d++) {
							const int px = along == 0 ? x + d : x, py = along == 0 ? y : y + d;
							if (px >= 0 && px < width && py >= 0 && py < height)
								sum += shade[py * width + px];
						}
						other[y * width + x] = sum / (2 * reach + 1);
					}
				}
				uint8* swap = shade;
				shade = other;
				other = swap;
			}
		}
		delete[] other;
		return shade;
	}

	// the shadow of a piece as it is now, where there is something below and beside it to take it
	void CastShadow(Piece& piece, const Kind& kind, BRect bounds)
	{
		const float width = piece.shown.Width() + 1, height = piece.shown.Height() + 1;
		const float middle = (piece.shown.left + piece.shown.right) / 2 - bounds.left;
		const float aside = (middle < fSunX ? -1 : 1) * (width * 0.15f + 8);
		BRect place = piece.shown;
		place.OffsetBy((int)aside, (int)(height * 0.4f + 14));
		const BRect seen = place & bounds;
		if (!seen.IsValid())
			return;
		// (nothing to cast on anywhere under it: not worked out)
		bool any = false;
		for (float y = seen.top; y <= seen.bottom + kCell && !any; y += kCell * 2) {
			for (float x = seen.left; x <= seen.right + kCell && !any; x += kCell * 2)
				any = Solid(min_c(x, seen.right) - bounds.left, min_c(y, seen.bottom) - bounds.top) > 0.05f;
		}
		if (!any)
			return;
		const int index = piece.level * kind.frameCount + piece.frame % kind.frameCount;
		// (a scene's frames may differ in size: one that does not match the piece casts none)
		if (kind.pictures[index]->Bounds().IntegerWidth() + 1 != (int)width
			|| kind.pictures[index]->Bounds().IntegerHeight() + 1 != (int)height)
			return;
		if (kind.shades[index] == NULL)
			kind.shades[index] = Blurred(kind.pictures[index]);
		if (piece.shadow == NULL) {
			const float most = kind.width[kind.levels - 1], tallest = kind.height[kind.levels - 1];
			piece.shadow = new BBitmap(BRect(0, 0, most - 1, tallest - 1), B_RGBA32);
			if (piece.shadow->InitCheck() != B_OK) {
				delete piece.shadow;
				piece.shadow = NULL;
				return;
			}
		}
		const float darkness = 0.12f + 0.0055f * fOptions.shadowStrength;
		const uint8* shade = kind.shades[index];
		for (int y = 0; y < (int)height; y++) {
			uint8* out = (uint8*)piece.shadow->Bits() + y * piece.shadow->BytesPerRow();
			const float sy = place.top + y - bounds.top;
			float solid = 0;
			for (int x = 0; x < (int)width; x++, out += 4) {
				if ((x & 3) == 0)
					solid = Solid(place.left + x - bounds.left, sy) * darkness;
				out[0] = 40;
				out[1] = 24;
				out[2] = 18;
				out[3] = (uint8)(shade[y * (int)width + x] * solid);
			}
		}
		piece.shade = place;
	}

	// a number from 0 to 1 that differs for each piece and flight, the same every time
	static float Chance(const Piece& piece, int which)
	{
		const float v = (piece.number + 1) * 0.6180339f + piece.flights * 0.7548776f + which * 0.5698402f;
		return v - (int)v;
	}

	// a new flight, from a place in the distance
	static void SetOff(Piece& piece, BRect bounds)
	{
		const float across = bounds.Width();
		piece.startX = across * (0.2f + 0.6f * Chance(piece, 1));
		piece.startY = piece.row + piece.spread * (Chance(piece, 2) - 0.5f);
		// (outwards from the middle, so that it leaves by the nearer side)
		const float side = piece.startX < across / 2 ? -1.0f : 1.0f;
		piece.goX = side * piece.speed * piece.life;
		piece.goY = -piece.rise * (0.5f + Chance(piece, 3));
	}

	// Where a piece is after `passed` more seconds. It moves in a straight line towards the one looking, so its size and
	// its way over the screen grow together: slowly while far off, faster as it nears.
	void FlyNearer(Piece& piece, const Kind& kind, BRect bounds, float passed)
	{
		piece.age += passed;
		const bool gone = piece.shown.IsValid() && !piece.shown.Intersects(bounds);
		if (piece.age >= piece.life || (gone && piece.age > piece.life / 2)) {
			piece.flights++;
			piece.age = 0;
			SetOff(piece, bounds);
		}
		const float t = piece.age / piece.life;
		// (one over the size falls evenly: the distance shrinks at a steady rate)
		const float size = kind.from * kind.to / (kind.to - (kind.to - kind.from) * t);
		const float way = (size - kind.from) / (kind.to - kind.from);
		piece.size = size;
		piece.level = max_c(0, min_c(kind.levels - 1,
			(int)(logf(size / kind.from) / logf(kind.to / kind.from) * (kind.levels - 1) + 0.5f)));
		const float width = kind.width[piece.level], height = kind.height[piece.level];
		const float x = bounds.left + (int)(piece.startX + piece.goX * way - width / 2);
		const float y = bounds.top + (int)(piece.startY + piece.goY * way - height / 2);
		piece.shown.Set(x, y, x + width - 1, y + height - 1);
	}

	// the middle of a piece
	static BPoint Middle(BRect rect)
	{
		return BPoint((rect.left + rect.right) / 2, (rect.top + rect.bottom) / 2);
	}

	// a point a part of the way along a curve from one point, pulled towards a second, to a third
	static BPoint Curve(BPoint from, BPoint pull, BPoint to, float part)
	{
		const float rest = 1 - part;
		return BPoint(rest * rest * from.x + 2 * rest * part * pull.x + part * part * to.x,
			rest * rest * from.y + 2 * rest * part * pull.y + part * part * to.y);
	}

	// the picture's size whose width is nearest to the one asked for
	static int LevelFor(const Kind& kind, float width)
	{
		int best = 0;
		for (int i = 1; i < kind.levels; i++) {
			if (fabsf(kind.width[i] - width) < fabsf(kind.width[best] - width))
				best = i;
		}
		return best;
	}

	static void Place(Piece& piece, const Kind& kind, BPoint middle, int level)
	{
		piece.level = level;
		const float x = (int)(middle.x - kind.width[level] / 2), y = (int)(middle.y - kind.height[level] / 2);
		piece.shown.Set(x, y, x + kind.width[level] - 1, y + kind.height[level] - 1);
	}

	// Now and then one bird flies down to an icon: one that is on the screen and neither tiny nor huge just now.
	void ChoosePercher(BRect bounds, bigtime_t now)
	{
		if (fNextPerch == 0)
			fNextPerch = now + 6000000;
		if (fPercher >= 0 || fOptions.perching == 0 || fIconCount == 0 || now < fNextPerch)
			return;
		fNextPerch = now + 1000000;
		const uint32 chance = (uint32)(now / 977);
		const BRect icon = fIcons[chance % fIconCount];
		if (!bounds.Contains(icon))
			return;
		int best = -1;
		float nearest = 0;
		for (int i = 0; i < fPieceCount; i++) {
			const Piece& piece = fPieces[i];
			const Kind& kind = fKinds[piece.kind];
			if (kind.levels < 2 || kind.source[0] == NULL || !piece.shown.IsValid() || !bounds.Contains(Middle(piece.shown))
				|| piece.level < kind.levels / 3)
				continue;
			const BPoint from = Middle(piece.shown);
			const float apart = hypotf(from.x - icon.left, from.y - icon.top);
			if (best < 0 || apart < nearest) {
				best = i;
				nearest = apart;
			}
		}
		if (best < 0)
			return;
		Kind& kind = fKinds[fPieces[best].kind];
		// the sitting bird, about three quarters as high as the icon
		const int height = max_c(24, min_c(128, (int)((icon.Height() + 1) * 0.75f)));
		if (kind.restHeight != height) {
			for (int i = 0; i < 2; i++) {
				delete kind.rest[i];
				kind.rest[i] = NULL;
				if (kind.source[i] != NULL) {
					const float width = (kind.source[i]->Bounds().Width() + 1) * height / (kind.source[i]->Bounds().Height() + 1);
					kind.rest[i] = Scaled(kind.source[i], max_c(8, (int)width), height, 1.0f);
				}
			}
			kind.restHeight = height;
		}
		if (kind.rest[0] == NULL)
			return;
		fPercher = best;
		fPhase = kLanding;
		fPhaseTime = 0;
		fIcon = icon;
		fFrom = Middle(fPieces[best].shown);
		fFromLevel = fPieces[best].level;
		fPieces[best].shade = BRect();
	}

	// where the sitting bird's feet go: on top of the icon's picture, a little into the room around it
	BPoint Feet() const
	{
		return BPoint((fIcon.left + fIcon.right) / 2, fIcon.top + (fIcon.Height() + 1) * 0.14f);
	}

	void Perch(Piece& piece, const Kind& kind, BRect bounds, float passed, float step)
	{
		fPhaseTime += passed;
		// (the icon was moved, hidden or removed: the bird is off)
		if (fPhase != kLeaving) {
			bool there = fOptions.perching != 0;
			bool found = false;
			for (int i = 0; i < fIconCount; i++)
				found |= fabsf(fIcons[i].left - fIcon.left) < 3 && fabsf(fIcons[i].top - fIcon.top) < 3;
			if (!there || !found) {
				fFrom = Middle(piece.shown);
				fFromLevel = piece.level;
				Rejoin(piece, kind, bounds);
			}
		}
		const BPoint feet = Feet();
		// the size at which the flying bird is about as wide as the sitting one with its wings out
		const int landing = LevelFor(kind, kind.rest[0] != NULL ? (kind.rest[0]->Bounds().Width() + 1) * 1.9f : 64);
		const BPoint above(feet.x, feet.y - kind.height[landing] * 0.22f);
		if (fPhase == kLanding) {
			const float part = min_c(1.0f, fPhaseTime / 3.4f);
			// (fast at first, and slower and slower as it comes down from above)
			const float eased = 1 - (1 - part) * (1 - part);
			const BPoint pull(above.x + (fFrom.x < above.x ? -90.0f : 90.0f), above.y - 150);
			const BPoint at = Curve(fFrom, pull, above, eased);
			if (part > 0.72f)
				piece.frame += 1;		// (the wings beat quicker to brake)
			Place(piece, kind, at, (int)(fFromLevel + (landing - fFromLevel) * eased + 0.5f));
			if (part >= 1 && kind.rest[0] != NULL) {
				fPhase = kResting;
				fPhaseTime = 0;
			}
		}
		if (fPhase == kResting) {
			const BRect picture = kind.rest[0]->Bounds();
			const float x = (int)(feet.x - (picture.Width() + 1) / 2), y = (int)(feet.y - picture.Height());
			piece.shown.Set(x, y, x + picture.Width(), y + picture.Height());
			if (fPhaseTime > 10.0f) {
				fFrom = above;
				fFromLevel = landing;
				Rejoin(piece, kind, bounds);
			}
		}
		if (fPhase == kLeaving) {
			const float part = min_c(1.0f, fPhaseTime / 3.0f);
			// its new flight goes on while it makes its way into it
			piece.age = min_c(piece.life * 0.9f, piece.age + step);
			const float size = kind.from * kind.to / (kind.to - (kind.to - kind.from) * piece.age / piece.life);
			const float way = (size - kind.from) / (kind.to - kind.from);
			const BPoint target(bounds.left + piece.startX + piece.goX * way, bounds.top + piece.startY + piece.goY * way);
			const int level = max_c(0, min_c(kind.levels - 1,
				(int)(logf(size / kind.from) / logf(kind.to / kind.from) * (kind.levels - 1) + 0.5f)));
			// (slowly off the icon, then quicker)
			const float eased = part * part * (3 - 2 * part);
			const BPoint pull(fFrom.x, fFrom.y - 170);
			piece.frame += part < 0.4f ? 1 : 0;
			piece.size = size;
			Place(piece, kind, Curve(fFrom, pull, target, eased), (int)(fFromLevel + (level - fFromLevel) * eased + 0.5f));
			if (part >= 1) {
				fPercher = -1;
				fPhase = kFlying;
				fNextPerch = system_time() + 12000000 + (system_time() % 18) * 1000000;
			}
		}
	}

	// a flight to leave an icon into: one of its own, joined where it is well on its way
	void Rejoin(Piece& piece, const Kind& kind, BRect bounds)
	{
		piece.flights++;
		SetOff(piece, bounds);
		piece.age = piece.life * 0.4f;
		fPhase = kLeaving;
		fPhaseTime = 0;
	}

	// the order they are drawn in: those that keep their size first, then the far ones, the nearest last
	void Order()
	{
		for (int i = 0; i < fPieceCount; i++) {
			const float size = fPieces[i].size;
			int at = i;
			while (at > 0 && fPieces[fOrder[at - 1]].size > size) {
				fOrder[at] = fOrder[at - 1];
				at--;
			}
			fOrder[at] = i;
		}
	}

	static bool ChoicePath(BPath& path)
	{
		return find_directory(B_USER_SETTINGS_DIRECTORY, &path) == B_OK && path.Append("animated_wallpaper") == B_OK;
	}

	void Wait(bigtime_t interval)
	{
		if (fRunner != NULL && interval == fInterval)
			return;
		delete fRunner;
		fInterval = interval;
		BMessage tick(kSnakeAnimationTick);
		fRunner = new BMessageRunner(fTarget, &tick, interval);
	}

	void ClearPieces()
	{
		for (int i = 0; i < fPieceCount; i++)
			delete fPieces[i].shadow;
		fPieceCount = 0;
		fPercher = -1;
		fPhase = kFlying;
	}

	void Clear()
	{
		ClearPieces();
		for (int i = 0; i < fKindCount; i++) {
			for (int j = 0; j < fKinds[i].levels * fKinds[i].frameCount; j++) {
				delete fKinds[i].pictures[j];
				delete[] fKinds[i].shades[j];
			}
			delete[] fKinds[i].pictures;
			delete[] fKinds[i].shades;
			for (int j = 0; j < 2; j++) {
				delete fKinds[i].source[j];
				delete fKinds[i].rest[j];
			}
		}
		fKindCount = 0;
	}

	// whether another scene is chosen than the one shown, or none, or other choices are made for it
	void Look(BView* view)
	{
		Options options;
		const BString folder = Current(&options);
		const bool other = folder != fFolder;
		const bool counts = options.birdCount != fOptions.birdCount || options.cloudCount != fOptions.cloudCount;
		const bool seen = options.showBirds != fOptions.showBirds || options.showClouds != fOptions.showClouds
			|| options.shadows != fOptions.shadows || options.shadowStrength != fOptions.shadowStrength;
		if (options.shadowStrength != fOptions.shadowStrength || options.shadows != fOptions.shadows)
			fSampled = 0;		// (the wallpaper is looked over anew)
		const bool shown = fPieceCount > 0;
		fOptions = options;
		if (!other && !counts && !seen)
			return;
		if (other) {
			Clear();
			fFolder = folder;
			if (folder.Length() > 0)
				Load(view->Bounds());
		}
		if (other || counts) {
			ClearPieces();
			MakePieces(view->Bounds());
		}
		fLast = system_time();
		if (shown || fPieceCount > 0)
			view->Invalidate();
	}

	// the pieces of every line of the scene, as many of birds and clouds as the settings ask
	void MakePieces(BRect bounds)
	{
		int take[kMaxKinds];
		for (int i = 0; i < fKindCount; i++)
			take[i] = fKinds[i].count;
		for (int group = kBirds; group <= kClouds; group++) {
			const int wanted = group == kBirds ? fOptions.birdCount : fOptions.cloudCount;
			if (wanted < 0)
				continue;
			int own = 0;
			for (int i = 0; i < fKindCount; i++) {
				if (fKinds[i].group == group) {
					own += fKinds[i].count;
					take[i] = 0;
				}
			}
			// (shared among the lines as the scene shares them)
			for (int k = 0; k < wanted && own > 0; k++) {
				int best = -1;
				float most = 0;
				for (int i = 0; i < fKindCount; i++) {
					if (fKinds[i].group != group)
						continue;
					const float due = (float)fKinds[i].count * (k + 1) / own - take[i];
					if (best < 0 || due > most) {
						best = i;
						most = due;
					}
				}
				take[best]++;
			}
		}
		for (int line = 0; line < fKindCount; line++) {
			const Kind& kind = fKinds[line];
			const bool deep = kind.levels > 1;
			const int count = take[line];
			for (int i = 0; i < count && fPieceCount < kMaxPieces; i++) {
				Piece& piece = fPieces[fPieceCount];
				fOrder[fPieceCount] = fPieceCount;
				fPieceCount++;
				piece.kind = line;
				piece.frame = i * 3;
				piece.shown = BRect();
				piece.shade = BRect();
				piece.shadow = NULL;
				piece.level = 0;
				piece.size = 0;
				piece.number = i;
				piece.flights = 0;
				// (spread evenly, the same every time; counted through all the lines, so that lines of one piece do not
				// all start at the same place)
				const int among = deep ? i : fPieceCount - 1;
				const float share = among * 0.618f - (int)(among * 0.618f);
				const float other = among * 0.377f - (int)(among * 0.377f);
				piece.speed = kind.speed * (0.8f + 0.4f * (among * 0.73f - (int)(among * 0.73f)));
				piece.x = -kind.width[0] + (bounds.Width() + kind.width[0]) * share;
				piece.y = kind.y + kind.spread * other;
				if (deep) {
					piece.row = kind.y;
					piece.spread = kind.spread;
					piece.rise = kind.rise;
					piece.life = kind.time * (0.8f + 0.4f * (i * 0.73f - (int)(i * 0.73f)));
					piece.age = piece.life * (i + 0.5f) / count;		// (some far, some near, from the start)
					SetOff(piece, bounds);
				}
			}
		}
	}

	void Load(BRect bounds)
	{
		BString path(fFolder);
		path << "/scene.info";
		FILE* info = fopen(path.String(), "r");
		if (info == NULL)
			return;
		fFps = 12;
		size_t bytes = 0;
		char line[512];
		while (fgets(line, sizeof(line), info) != NULL) {
			char* next = NULL;
			const char* key = strtok_r(line, " \t\r\n", &next);
			if (key == NULL)
				continue;
			if (strcmp(key, "fps") == 0) {
				const char* value = strtok_r(NULL, " \t\r\n", &next);
				if (value != NULL)
					fFps = max_c(1, min_c(30, atoi(value)));
				continue;
			}
			if (strcmp(key, "piece") != 0)
				continue;
			const char* name = strtok_r(NULL, " \t\r\n", &next);
			if (name == NULL || strchr(name, '/') != NULL || fKindCount >= kMaxKinds)
				continue;
			int count = 1, group = kOther;
			float y = 100, spread = 0, speed = 60, scale = 1, from = 0, to = 0, time = 14, rise = 0, fade = 1;
			const char* option;
			while ((option = strtok_r(NULL, " \t\r\n", &next)) != NULL) {
				if (strncmp(option, "count=", 6) == 0)
					count = max_c(1, min_c(100, atoi(option + 6)));
				else if (strncmp(option, "y=", 2) == 0)
					y = atof(option + 2);
				else if (strncmp(option, "spread=", 7) == 0)
					spread = atof(option + 7);
				else if (strncmp(option, "speed=", 6) == 0)
					speed = atof(option + 6);
				else if (strncmp(option, "scale=", 6) == 0)
					scale = max_c(0.05, min_c(8.0, atof(option + 6)));
				else if (strncmp(option, "from=", 5) == 0)
					from = max_c(0.02, min_c(8.0, atof(option + 5)));
				else if (strncmp(option, "to=", 3) == 0)
					to = max_c(0.02, min_c(8.0, atof(option + 3)));
				else if (strncmp(option, "time=", 5) == 0)
					time = max_c(1.0, min_c(600.0, atof(option + 5)));
				else if (strncmp(option, "rise=", 5) == 0)
					rise = atof(option + 5);
				else if (strncmp(option, "group=", 6) == 0)
					group = strcmp(option + 6, "bird") == 0 ? kBirds : strcmp(option + 6, "cloud") == 0 ? kClouds : kOther;
				else if (strncmp(option, "fade=", 5) == 0)
					fade = max_c(0.05, min_c(1.0, atof(option + 5)));
			}
			BBitmap* source[kMaxFrames];
			int frames = 0;
			for (int i = 1; i <= kMaxFrames; i++) {
				char file[32];
				sprintf(file, "/%02d.png", i);
				BString frameFile(fFolder);
				frameFile << "/" << name << file;
				BBitmap* picture = BTranslationUtils::GetBitmapFile(frameFile.String());
				if (picture == NULL)
					break;
				source[frames++] = picture;
			}
			if (frames == 0)
				continue;
			const bool deep = from > 0 && to > from * 1.05f;
			Kind& kind = fKinds[fKindCount];
			kind.frameCount = frames;
			kind.levels = deep ? kLevels : 1;
			kind.from = from;
			kind.to = to;
			kind.pictures = new BBitmap*[kind.levels * frames];
			kind.shades = new uint8*[kind.levels * frames];
			memset(kind.shades, 0, kind.levels * frames * sizeof(uint8*));
			kind.group = group;
			kind.count = count;
			kind.y = y;
			kind.spread = spread;
			kind.speed = speed;
			kind.time = time;
			kind.rise = rise;
			kind.restHeight = 0;
			for (int i = 0; i < 2; i++) {
				BString file(fFolder);
				file << "/" << name << (i == 0 ? "/perch.png" : "/perch2.png");
				kind.source[i] = deep ? BTranslationUtils::GetBitmapFile(file.String()) : NULL;
				kind.rest[i] = NULL;
			}
			bool whole = true;
			for (int level = 0; level < kind.levels; level++) {
				// (the sizes in equal steps of proportion; the far ones faint, as through haze)
				const float part = deep ? (float)level / (kLevels - 1) : 1.0f;
				const float size = deep ? from * powf(to / from, part) : scale;
				for (int i = 0; i < frames; i++) {
					const int width = max_c(1, min_c(4096, (int)((source[i]->Bounds().Width() + 1) * size)));
					const int height = max_c(1, min_c(4096, (int)((source[i]->Bounds().Height() + 1) * size)));
					BBitmap* picture = NULL;
					if (bytes < 64 * 1024 * 1024)
						picture = Scaled(source[i], width, height, fade * (deep ? 0.4f + 0.6f * part : 1.0f));
					kind.pictures[level * frames + i] = picture;
					if (picture == NULL) {
						whole = false;
						continue;
					}
					bytes += picture->BitsLength();
					if (i == 0) {
						kind.width[level] = width;
						kind.height[level] = height;
					}
				}
			}
			for (int i = 0; i < frames; i++)
				delete source[i];
			// (counted before it is looked over, so that Clear() frees what there is)
			fKindCount++;
			if (!whole) {
				fKindCount--;
				for (int i = 0; i < kind.levels * frames; i++)
					delete kind.pictures[i];
				delete[] kind.pictures;
				delete[] kind.shades;
				delete kind.source[0];
				delete kind.source[1];
				continue;
			}
		}
		fclose(info);
	}

	// half the size, each pixel the mean of four (colors weighted by their opacity)
	static BBitmap* Halved(const BBitmap& from)
	{
		const int width = (from.Bounds().IntegerWidth() + 1) / 2, height = (from.Bounds().IntegerHeight() + 1) / 2;
		BBitmap* to = new BBitmap(BRect(0, 0, width - 1, height - 1), B_RGBA32);
		if (to->InitCheck() != B_OK) {
			delete to;
			return NULL;
		}
		for (int y = 0; y < height; y++) {
			const uint8* top = (const uint8*)from.Bits() + 2 * y * from.BytesPerRow();
			const uint8* foot = top + from.BytesPerRow();
			uint8* out = (uint8*)to->Bits() + y * to->BytesPerRow();
			for (int x = 0; x < width; x++, out += 4, top += 8, foot += 8) {
				const uint8* at[4] = { top, top + 4, foot, foot + 4 };
				int alpha = 0, color[3] = { 0, 0, 0 };
				for (int i = 0; i < 4; i++) {
					alpha += at[i][3];
					for (int c = 0; c < 3; c++)
						color[c] += at[i][3] * at[i][c];
				}
				for (int c = 0; c < 3; c++)
					out[c] = alpha > 0 ? (uint8)(color[c] / alpha) : 0;
				out[3] = (uint8)(alpha / 4);
			}
		}
		return to;
	}

	// `picture` at another size, with its transparency, `strength` of it (app_server's smooth scaling into a bitmap leaves
	// the alpha empty)
	static BBitmap* Scaled(BBitmap* picture, int width, int height, float strength)
	{
		BBitmap* source = new BBitmap(picture->Bounds(), B_RGBA32);
		if (source->InitCheck() != B_OK || source->ImportBits(picture) != B_OK) {
			delete source;
			return NULL;
		}
		// (much smaller: halved until near the size, or thin shapes would break up)
		while (source->Bounds().IntegerWidth() + 1 >= width * 2 && source->Bounds().IntegerHeight() + 1 >= height * 2) {
			BBitmap* half = Halved(*source);
			delete source;
			source = half;
			if (source == NULL)
				return NULL;
		}
		const int w = source->Bounds().IntegerWidth() + 1, h = source->Bounds().IntegerHeight() + 1;
		BBitmap* to = new BBitmap(BRect(0, 0, width - 1, height - 1), B_RGBA32);
		if (to->InitCheck() != B_OK) {
			delete source;
			delete to;
			return NULL;
		}
		for (int y = 0; y < height; y++) {
			const float v = max_c(0.0f, min_c(h - 1.0f, (y + 0.5f) * h / height - 0.5f));
			const int v0 = (int)v, v1 = min_c(h - 1, v0 + 1);
			const uint8* top = (const uint8*)source->Bits() + v0 * source->BytesPerRow();
			const uint8* foot = (const uint8*)source->Bits() + v1 * source->BytesPerRow();
			uint8* out = (uint8*)to->Bits() + y * to->BytesPerRow();
			for (int x = 0; x < width; x++, out += 4) {
				const float u = max_c(0.0f, min_c(w - 1.0f, (x + 0.5f) * w / width - 0.5f));
				const int u0 = (int)u, u1 = min_c(w - 1, u0 + 1);
				const float fu = u - u0, fv = v - v0;
				const uint8* at[4] = { top + u0 * 4, top + u1 * 4, foot + u0 * 4, foot + u1 * 4 };
				const float share[4] = { (1 - fu) * (1 - fv), fu * (1 - fv), (1 - fu) * fv, fu * fv };
				float color[3] = { 0, 0, 0 }, alpha = 0;
				for (int i = 0; i < 4; i++) {		// (colors weighted by their opacity)
					const float a = share[i] * at[i][3];
					alpha += a;
					for (int c = 0; c < 3; c++)
						color[c] += a * at[i][c];
				}
				for (int c = 0; c < 3; c++)
					out[c] = alpha > 0 ? (uint8)(color[c] / alpha + 0.5f) : 0;
				out[3] = (uint8)min_c(255.0f, alpha * strength + 0.5f);
			}
		}
		delete source;
		return to;
	}

	BMessenger fTarget;
	BMessageRunner* fRunner;
	bigtime_t fInterval;
	bigtime_t fLooked;
	bigtime_t fLast;
	int fFps;
	BString fFolder;
	Kind fKinds[kMaxKinds];
	int fKindCount;
	Piece fPieces[kMaxPieces];
	int fOrder[kMaxPieces];
	Options fOptions;
	uint8* fSolid;		// the wallpaper in cells: 255 where a shadow can lie, 0 in the sky
	int fColumns;
	int fRows;
	float fSunX;
	bigtime_t fSampled;
	uint32 fWallpaperHash;
	BRect fIcons[kMostIcons];	// the Desktop's icons' pictures, as last told
	int fIconCount;
	bigtime_t fIconsSeen;
	int fPercher;			// the bird that is at an icon, or -1
	int fPhase;
	float fPhaseTime;
	bigtime_t fNextPerch;
	BRect fIcon;
	BPoint fFrom;
	int fFromLevel;
	int fPieceCount;
};

}	// namespace BPrivate

#endif	// SNAKE_ANIMATION_H
