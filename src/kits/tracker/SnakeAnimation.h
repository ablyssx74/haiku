// An animated wallpaper: pieces made of image frames that move over the Desktop's own wallpaper, behind the icons. The
// scene chosen in SnakeTracker's settings (Animated Doodles) is the folder named on the first line of
// ~/config/settings/animated_wallpaper (empty, or no file: none); the lines after it hold the choices made for it (see
// Options). The Desktop picks a change up within half a second. Scenes are folders in ~/config/settings/AnimatedWallpapers
// and in the system's data/AnimatedWallpapers. A scene folder holds scene.info and a folder of frames (01.png, 02.png, ...)
// for each piece:
//     fps 12
//     piece <folder> count=5 y=200 spread=300 speed=90 scale=1.0 fade=1.0
// ("fade" below 1 makes it fainter, as if farther off; the pieces are drawn in the order of their lines, so the far ones
// come first.) A piece crosses the screen from left to right, or the way the settings send it (left or right, up or down,
// and, for clouds, away or nearer; it comes back in at the far side). With "from" and "to" it comes out of the distance instead: it starts at
// the size "from" times its picture, somewhere about the height y, and over "time" seconds grows to "to" times it as it
// flies out to a side, slowly while far off and faster as it nears. "rise" is how far it climbs (below 0: it sinks):
//     piece <folder> count=7 y=330 spread=160 speed=75 from=0.12 to=1.0 time=16 rise=-200
// A bird whose folder also has perch.png (and may have perch2.png: the same bird looking round), a picture of it sitting
// with its feet at the middle of the picture's foot, now and then flies down to a Desktop icon, to an icon of hDesktop's
// dock or to the top of a window, rests there (15, 30 or 60 seconds) and flies off to join the others again. Two may share
// an icon: the one there hops aside, beating its wings (perch3.png and perch4.png, if the folder has them; they may be
// higher than perch.png), to make room. A bird on a window follows it as it is moved. The Desktop is below every window,
// so a bird shows only where no other window is; over hDesktop's dock, hDesktop draws it, from pictures sent to it.
// A folder "feather" in a piece's folder holds the same pictures with finer detail (feathers): they show when the piece is
// more than 70% of its full size, coming in gradually.
// A bird line may be for another creature than the first one: "creature=1" (the mail daemon's dove in the bundled scene);
// the settings choose which flies. "faces=left" says that the pictures look to the left: they are mirrored for flying to
// the right.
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
#include <Font.h>
#include <MessageRunner.h>
#include <Messenger.h>
#include <OS.h>
#include <Path.h>
#include <Region.h>
#include <String.h>
#include <StringList.h>
#include <TranslationUtils.h>
#include <View.h>
#include <Window.h>

#include <WindowInfo.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

namespace BPrivate {

const uint32 kSnakeAnimationTick = 'SnAw';
// between this and hDesktop: where its dock's icons are (asked and answered), and the birds it is to draw over itself
const uint32 kSnakeAnimationDockAsk = 'hdBq';
const uint32 kSnakeAnimationDockIcons = 'hdBa';
const uint32 kSnakeAnimationDockBirds = 'hdBd';

class SnakeAnimation {
public:
	// what the settings say about the scene
	struct Options {
		Options()
			:
			showBirds(1),
			showClouds(1),
			shadows(0),
			birdCount(-1),
			cloudCount(-1),
			birdSpeed(100),
			cloudSpeed(100),
			shadowStrength(0),
			perching(1),
			perchWindows(1),
			perchDock(1),
			birdX(0),
			birdY(0),
			birdZ(100),
			cloudX(100),
			cloudY(0),
			cloudZ(0),
			birdSize(100),
			cloudSize(100),
			birdCreature(0)
		{
		}

		int32 showBirds;
		int32 showClouds;
		int32 shadows;
		int32 birdCount;		// below 0: the scene's own number
		int32 cloudCount;
		int32 birdSpeed;		// in percent of the scene's own
		int32 cloudSpeed;
		int32 shadowStrength;	// 0 (none) to 100: how much is taken for something to cast on, and how dark
		int32 perching;			// birds rest on Desktop icons now and then
		int32 perchWindows;		// ... on the tops of windows
		int32 perchDock;		// ... and on the icons of hDesktop's dock
		// the ways they go, -100 to 100: left or right, down or up, away or nearer
		int32 birdX;
		int32 birdY;
		int32 birdZ;
		int32 cloudX;
		int32 cloudY;
		int32 cloudZ;
		int32 birdSize;			// in percent of the scene's own
		int32 cloudSize;
		int32 birdCreature;		// which of the scene's creatures fly as its birds
	};

	SnakeAnimation()
		:
		fRunner(NULL),
		fInterval(0),
		fLooked(0),
		fLast(0),
		fFps(12),
		fKindCount(0),
		fSolid(NULL),
		fColumns(0),
		fRows(0),
		fSunX(0),
		fSampled(0),
		fWallpaperHash(0),
		fIconCount(0),
		fIconsSeen(0),
		fDockCount(0),
		fDockHeard(0),
		fDockAsked(0),
		fDockBirds(false),
		fWindowCount(0),
		fWindowsSeen(0),
		fWindowMoved(0),
		fDecoratorSeen(0),
		fWideTabs(false),
		fTabGap(0),
		fBarRise(-1),
		fNextPerch(0),
		fRandom((uint32)system_time() | 1),
		fFrameClock(0),
		fPieceCount(0)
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
		options.birdCreature = max_c(0, min_c(options.birdCreature, 1));
		options.birdSize = max_c(25, min_c(options.birdSize, 200));
		options.cloudSize = max_c(25, min_c(options.cloudSize, 200));
		int32* const ways[6] = { &options.birdX, &options.birdY, &options.birdZ, &options.cloudX, &options.cloudY,
			&options.cloudZ };
		for (int i = 0; i < 6; i++)
			*ways[i] = max_c(-100, min_c(*ways[i], 100));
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
				birds += CreatureOf(line) == 0 ? number : 0;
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
		return Shadows() && fPieceCount > 0 && system_time() - fSampled > 3000000;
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
		return (fOptions.perching != 0 || fOptions.perchWindows != 0 || fOptions.perchDock != 0) && fOptions.showBirds != 0
			&& fPieceCount > 0 && system_time() - fIconsSeen > (Perched() > 0 ? 250000 : 1000000);
	}

	void SetIcons(const BRect* icons, int count)
	{
		fIconsSeen = system_time();
		fIconCount = min_c(count, (int)kMostIcons);
		for (int i = 0; i < fIconCount; i++)
			fIcons[i] = icons[i];
	}

	// hDesktop's answer: the icons of its dock that a bird may sit on now, in the screen's places (none while the pointer
	// is at the dock or the dock is away)
	void SetDockIcons(BView* view, const BMessage* message)
	{
		fDockHeard = system_time();
		fDockCount = 0;
		BRect window;
		if (message->FindRect("window", &window) == B_OK && window.IsValid())
			fDockWindow = view->ConvertFromScreen(window);
		BRect rect;
		const char* key;
		for (int32 i = 0; fDockCount < kMostIcons && message->FindRect("icon", i, &rect) == B_OK
				&& message->FindString("key", i, &key) == B_OK; i++) {
			fDock[fDockCount] = view->ConvertFromScreen(rect);
			// (with the dock at the top there is no room above its icons)
			if (fDock[fDockCount].top < view->Bounds().top + RestHeight())
				continue;
			fDockKeys[fDockCount++] = key;
		}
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
			SendDockBirds(view);
			Wait(500000);
			return;
		}
		// (after a pause, as when the Desktop was busy, the pieces go on from where they are)
		const float passed = min_c((now - fLast) / 1000000.0f, 0.2f);
		fLast = now;
		const BRect bounds = view->Bounds();
		if (fOptions.showBirds != 0) {
			AskDock(view, now);
			WatchWindows(view, now);
		}
		// a bird on a window that is being moved follows it more often than the wings beat
		Wait(now - fWindowMoved < 500000 ? 33000 : 1000000 / fFps);
		fFrameClock += passed * fFps;
		const int beats = (int)(fFrameClock + 0.25f);
		fFrameClock -= beats;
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
				piece.phase = kFlying;
				continue;
			}
			const float step = passed * (kind.group == kBirds ? fOptions.birdSpeed
				: kind.group == kClouds ? fOptions.cloudSpeed : 100) / 100.0f;
			piece.frame += beats;
			if (piece.phase != kFlying) {
				Perch(piece, kind, bounds, passed, step, beats);
				changed.Include(piece.shown);
				continue;
			}
			if (kind.deep)
				FlyNearer(piece, kind, bounds, step);
			else
				Drift(piece, kind, bounds, passed, step);
			changed.Include(piece.shown);
			if (Shadows() && fSolid != NULL) {
				CastShadow(piece, kind, bounds);
				if (piece.shade.IsValid())
					changed.Include(piece.shade);
			}
		}
		ChoosePercher(view, bounds, now);
		Order();
		SendDockBirds(view);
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
			if (piece.phase != kFlying || !piece.shown.IsValid() || !update.Intersects(piece.shown))
				continue;
			view->DrawBitmap(Flying(piece), piece.shown.LeftTop());
		}
		view->PopState();
	}

	// after the icons: the birds that are landing, sitting or leaving
	void DrawOver(BView* view, BRect update)
	{
		view->PushState();
		view->SetDrawingMode(B_OP_ALPHA);
		view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		for (int i = 0; i < fPieceCount; i++) {
			const Piece& piece = fPieces[i];
			if (piece.phase == kFlying || !piece.shown.IsValid() || !update.Intersects(piece.shown))
				continue;
			BBitmap* picture = PerchPicture(piece);
			if (picture == NULL)
				continue;
			// (over the dock's window hDesktop draws it: not here too, where a see-through dock would show it twice)
			if (piece.spot == kOnDock && fDockWindow.IsValid()) {
				BRegion outside(view->Bounds());
				outside.Exclude(fDockWindow);
				view->PushState();
				view->ConstrainClippingRegion(&outside);
				view->DrawBitmap(picture, piece.shown.LeftTop());
				view->PopState();
			} else
				view->DrawBitmap(picture, piece.shown.LeftTop());
		}
		view->PopState();
	}

private:
	enum { kMaxKinds = 24, kMaxFrames = 120, kMaxPieces = 200, kLevels = 20, kMostOfAGroup = 40, kCell = 6,
		kOptionCount = 20, kMostIcons = 64, kMostWindows = 96, kFlatLevels = 24, kPoses = 4, kMostPerched = 4 };
	enum { kOther, kBirds, kClouds };
	enum { kFlying, kLanding, kResting, kLeaving };
	enum { kOnIcon, kOnDock, kOnTab, kOnBorder };

	// A moving picture: its frames, and for one that comes out of the distance the frames again at each of its sizes.
	struct Kind {
		BBitmap** pictures;		// levels * frameCount of them, the farthest (smallest) level first
		int frameCount;
		int levels;
		bool deep;				// comes out of the distance (or goes into it), on a flight of its own
		float width[kFlatLevels];
		float height[kFlatLevels];
		float scale;
		float from;
		float to;
		int group;
		uint8** shades;		// each picture's shape, blurred, for its shadow; made when first wanted
		BBitmap* source[kPoses];	// the bird sitting, sitting looking round, and twice with its wings out
		BBitmap* fine[kPoses];	// ... with finer detail, for when it sits large
		BBitmap* rest[kPoses];	// ... and at the size for the icons there are now
		BBitmap* turned[kPoses];	// ... mirrored, as first wanted
		bool turns;				// its pictures look to the left: mirrored for one heading right
		BBitmap** mirrors;		// the mirrored ones of `pictures`, as first wanted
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
		float sizeFrom;		// its flight: the sizes at its beginning and end
		float sizeTo;
		float depth;		// a cloud that comes nearer or goes away: from 0, far off, to 1
		// at an icon or a window
		int phase;
		float phaseTime;
		float stay;
		int spot;
		BRect icon;
		BString key;		// of a dock icon
		int32 window;
		float anchor;		// how far along the window's top it sits
		float side;			// on a shared icon: -1 left of the middle, 1 right of it
		float sideTo;
		float scoot;		// the hop aside: below 0, still to come
		bool scooting;
		int pose;
		bool right;			// heading to the right
		BPoint from;
		int fromLevel;
	};

	// a window as it was last seen, in the Desktop's places
	struct OpenWindow {
		int32 token;
		BRect body;		// with its border
		BRect tab;		// its title tab, above the body (empty: none)
		float bar;		// the top of what shows beside the tab
		bool barKnown;
		bool perch;		// birds may sit on it
	};

	static const char* OptionName(int i)
	{
		static const char* const names[kOptionCount] = { "show_birds", "show_clouds", "shadows", "bird_count",
			"cloud_count", "bird_speed", "cloud_speed", "shadow_strength", "perching", "perch_windows", "perch_dock",
			"bird_x", "bird_y", "bird_z", "cloud_x", "cloud_y", "cloud_z", "bird_size", "cloud_size",
			"bird_creature" };
		return names[i];
	}

	static int32* OptionValue(Options& options, int i)
	{
		int32* const values[kOptionCount] = { &options.showBirds, &options.showClouds, &options.shadows,
			&options.birdCount, &options.cloudCount, &options.birdSpeed, &options.cloudSpeed, &options.shadowStrength,
			&options.perching, &options.perchWindows, &options.perchDock, &options.birdX, &options.birdY, &options.birdZ,
			&options.cloudX, &options.cloudY, &options.cloudZ, &options.birdSize, &options.cloudSize,
			&options.birdCreature };
		return values[i];
	}

	static int CreatureOf(const char* line)
	{
		const char* creature = strstr(line, " creature=");
		return creature != NULL ? atoi(creature + 10) : 0;
	}

	// the picture as the piece faces: mirrored for one flying to the right whose pictures look left
	static BBitmap* Mirrored(BBitmap* picture, BBitmap*& mirror)
	{
		if (picture == NULL)
			return NULL;
		if (mirror == NULL) {
			mirror = new BBitmap(picture->Bounds(), B_RGBA32);
			if (mirror->InitCheck() != B_OK) {
				delete mirror;
				mirror = NULL;
				return picture;
			}
			const int width = picture->Bounds().IntegerWidth() + 1, height = picture->Bounds().IntegerHeight() + 1;
			for (int y = 0; y < height; y++) {
				const uint32* from = (const uint32*)((const uint8*)picture->Bits() + y * picture->BytesPerRow());
				uint32* to = (uint32*)((uint8*)mirror->Bits() + y * mirror->BytesPerRow());
				for (int x = 0; x < width; x++)
					to[x] = from[width - 1 - x];
			}
		}
		return mirror;
	}

	BBitmap* Flying(const Piece& piece)
	{
		Kind& kind = fKinds[piece.kind];
		const int index = piece.level * kind.frameCount + piece.frame % kind.frameCount;
		if (kind.turns && piece.right)
			return Mirrored(kind.pictures[index], kind.mirrors[index]);
		return kind.pictures[index];
	}

	bool Shadows() const
	{
		return fOptions.shadows != 0 && fOptions.shadowStrength > 0;
	}

	// a number from 0 up to 1, by chance
	float Dice()
	{
		fRandom ^= fRandom << 13;
		fRandom ^= fRandom >> 17;
		fRandom ^= fRandom << 5;
		return (fRandom % 10000) / 10000.0f;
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
		const float darkness = (0.12f + 0.0055f * fOptions.shadowStrength)
			* min_c(1.0f, fOptions.shadowStrength / 15.0f);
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

	// a new flight: from a place in the distance, towards one looking or away, and the way the settings send it
	void SetOff(Piece& piece, const Kind& kind, BRect bounds) const
	{
		const float across = bounds.Width();
		const bool bird = kind.group == kBirds;
		const float x = bird ? fOptions.birdX / 100.0f : 0;
		const float y = bird ? fOptions.birdY / 100.0f : 0;
		float z = bird ? fOptions.birdZ / 100.0f : 1;
		// (hardly any nearer or farther: it keeps its size and crosses from one side to the other)
		const bool level = fabsf(z) < 0.35f;
		const float middle = sqrtf(kind.from * kind.to);
		if (level)
			z = 0;
		piece.sizeFrom = middle * powf(kind.from / middle, fabsf(z));
		piece.sizeTo = middle * powf(kind.to / middle, fabsf(z));
		piece.startX = across * (0.2f + 0.6f * Chance(piece, 1));
		piece.startY = piece.row + piece.spread * (Chance(piece, 2) - 0.5f);
		// (outwards from the middle, so that it leaves by the nearer side)
		const float side = piece.startX < across / 2 ? -1.0f : 1.0f;
		const float way = fabsf(piece.speed) * piece.life;
		piece.goX = side * way * fabsf(z);
		piece.goY = -piece.rise * (0.5f + Chance(piece, 3)) * fabsf(z);
		if (z < 0) {
			// the same flight backwards: it starts out near and to the side
			const float end = max_c(-0.05f * across, min_c(1.05f * across, piece.startX + piece.goX));
			piece.goX = piece.startX - end;
			piece.startX = end;
			piece.startY += piece.goY;
			piece.goY = -piece.goY;
			const float swap = piece.sizeFrom;
			piece.sizeFrom = piece.sizeTo;
			piece.sizeTo = swap;
		}
		piece.goX += x * way * 1.2f;
		piece.goY -= y * way * 0.6f;
		piece.startX -= x * across * 0.25f;
		if (level && fabsf(x) >= 0.1f) {
			const float edge = kind.width[LevelOfSize(kind, middle)];
			piece.startX = x > 0 ? -edge / 2 : across + edge / 2;
		}
	}

	static int LevelOfSize(const Kind& kind, float size)
	{
		return max_c(0, min_c(kind.levels - 1,
			(int)(logf(size / kind.from) / logf(kind.to / kind.from) * (kind.levels - 1) + 0.5f)));
	}

	// how large a flight is `t` of the way through it, and how far along its line: it goes straight towards the one looking
	// (or away), so its size and its way over the screen grow together
	static void Flight(const Piece& piece, float t, float& size, float& way)
	{
		const float a = piece.sizeFrom, b = piece.sizeTo;
		if (fabsf(b - a) < 0.001f) {
			size = a;
			way = t;
			return;
		}
		t = min_c(t, 1.0f);
		// (one over the size changes evenly: the distance changes at a steady rate)
		size = a * b / (b - (b - a) * t);
		way = (size - a) / (b - a);
	}

	// where a piece is after `passed` more seconds
	void FlyNearer(Piece& piece, const Kind& kind, BRect bounds, float passed)
	{
		piece.age += passed;
		const bool level = fabsf(piece.sizeTo - piece.sizeFrom) < 0.001f;
		const bool gone = piece.shown.IsValid() && !piece.shown.Intersects(bounds);
		if (piece.age >= piece.life * (level ? 8 : 1) || (gone && piece.age > piece.life / 2)) {
			piece.flights++;
			piece.age = 0;
			SetOff(piece, kind, bounds);
		}
		float size, way;
		Flight(piece, piece.age / piece.life, size, way);
		piece.size = size;
		piece.level = LevelOfSize(kind, size);
		const float width = kind.width[piece.level], height = kind.height[piece.level];
		piece.right = piece.goX > 0;
		const float x = bounds.left + (int)(piece.startX + piece.goX * way - width / 2);
		const float y = bounds.top + (int)(piece.startY + piece.goY * way - height / 2);
		piece.shown.Set(x, y, x + width - 1, y + height - 1);
	}

	// A piece that goes across the screen (x and y are its middle): the way the settings send it, back in at the far side
	// when it has left; and, for clouds that come nearer or go away, growing or shrinking as it does.
	void Drift(Piece& piece, const Kind& kind, BRect bounds, float passed, float step)
	{
		const bool cloud = kind.group == kClouds;
		const float x = cloud ? fOptions.cloudX / 100.0f : 1;
		const float y = cloud ? fOptions.cloudY / 100.0f : 0;
		const float z = cloud ? fOptions.cloudZ / 100.0f : 0;
		const float across = bounds.Width(), down = bounds.Height();
		piece.x += piece.speed * step * x;
		piece.y -= piece.speed * step * y;
		int level = 0;
		if (kind.levels > 1) {
			const float before = piece.depth;
			piece.depth += step * z / 45.0f;
			// (as it nears, it also moves away from the middle of the view, and grows quicker on the screen)
			const float grown = powf(3.0f, (piece.depth - before) * 0.8f);
			piece.x = across / 2 + (piece.x - across / 2) * grown;
			piece.y = down * 0.45f + (piece.y - down * 0.45f) * grown;
			const float width = kind.width[kind.levels / 2];
			const bool lost = piece.x < -width * 1.5f || piece.x > across + width * 1.5f;
			if (piece.depth > 1 || (lost && z > 0)) {
				piece.depth = 0;
				piece.x = across * (0.1f + 0.8f * Dice());
				piece.y = kind.y + kind.spread * Dice();
			} else if (piece.depth < 0) {
				piece.depth = 1;
				piece.x = across * (-0.1f + 1.2f * Dice());
				piece.y = kind.y + kind.spread * Dice();
			}
			level = (int)(piece.depth * (kind.levels - 1) + 0.5f);
			// (those behind are drawn first, all of them behind any bird)
			piece.size = 0.001f * kind.scale * (0.5f + piece.depth);
		}
		const float width = kind.width[level], height = kind.height[level];
		if (piece.x - width / 2 > across && x >= 0)
			piece.x = -width / 2;
		else if (piece.x + width / 2 < 0 && x <= 0)
			piece.x = across + width / 2;
		if (piece.y - height / 2 > down && y <= 0)
			piece.y = -height / 2;
		else if (piece.y + height / 2 < 0 && y >= 0)
			piece.y = down + height / 2;
		piece.level = level;
		const float left = bounds.left + (int)(piece.x - width / 2), top = bounds.top + (int)(piece.y - height / 2);
		piece.shown.Set(left, top, left + width - 1, top + height - 1);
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

	int Perched() const
	{
		int count = 0;
		for (int i = 0; i < fPieceCount; i++)
			count += fPieces[i].phase != kFlying;
		return count;
	}

	// those staying at the icon (not the ones leaving it); `one`: the last of them
	int AtIcon(int spot, BRect icon, const BString& key, int& one) const
	{
		int count = 0;
		for (int i = 0; i < fPieceCount; i++) {
			const Piece& piece = fPieces[i];
			if (piece.phase != kLanding && piece.phase != kResting)
				continue;
			if (piece.spot == spot && (spot == kOnDock ? piece.key == key
					: fabsf(piece.icon.left - icon.left) < 3 && fabsf(piece.icon.top - icon.top) < 3)) {
				one = i;
				count++;
			}
		}
		return count;
	}

	// how high the sitting birds are: about three quarters of a Desktop icon
	int RestHeight() const
	{
		const float icon = fIconCount > 0 ? fIcons[0].Height() + 1 : fDockCount > 0 ? fDock[0].Height() + 1 : 64;
		return max_c(16, min_c(160, (int)(icon * 0.75f * fOptions.birdSize / 100)));
	}

	bool ReadyToRest(Kind& kind)
	{
		const int height = RestHeight();
		if (kind.restHeight != height) {
			for (int i = 0; i < kPoses; i++) {
				delete kind.rest[i];
				kind.rest[i] = NULL;
				delete kind.turned[i];
				kind.turned[i] = NULL;
				if (kind.source[i] == NULL || kind.source[0] == NULL)
					continue;
				// (all at the scale of the first: those with raised wings are higher)
				const float scale = height / (kind.source[0]->Bounds().Height() + 1);
				const int w = max_c(8, (int)((kind.source[i]->Bounds().Width() + 1) * scale));
				const int h = max_c(8, (int)((kind.source[i]->Bounds().Height() + 1) * scale));
				kind.rest[i] = Scaled(kind.source[i], w, h, 1.0f);
				Detail(kind.rest[i], kind.fine[i], w, h, 1.0f, scale);
			}
			kind.restHeight = height;
		}
		return kind.rest[0] != NULL;
	}

	// the picture's rectangle with its feet at a point
	static BRect Standing(const BBitmap* picture, BPoint feet)
	{
		const float width = picture->Bounds().Width() + 1, height = picture->Bounds().Height() + 1;
		const float x = (int)(feet.x - width / 2), y = (int)(feet.y - height);
		return BRect(x, y, x + width - 1, y + height - 1);
	}

	const OpenWindow* WindowSeen(int32 token) const
	{
		for (int i = 0; i < fWindowCount; i++) {
			if (fWindows[i].token == token)
				return &fWindows[i];
		}
		return NULL;
	}

	// where on a window's top a bird's feet go, and whether it can be seen sitting there: on the screen, and no other
	// window where it is
	bool WindowFeet(const OpenWindow& window, int spot, float anchor, const BBitmap* picture, BRect bounds,
		BPoint& feet) const
	{
		const float half = (picture->Bounds().Width() + 1) / 2;
		if (spot == kOnTab) {
			if (!window.tab.IsValid() || anchor > max_c(half * 0.6f, window.tab.Width() - half * 0.4f))
				return false;
			feet.Set(window.tab.left + anchor, window.tab.top + 1);
		} else {
			feet.Set(window.body.right - anchor, window.bar + 1);
			if (!window.barKnown
				|| feet.x - half * 0.6f < (window.tab.IsValid() ? window.tab.right : window.body.left))
				return false;
		}
		const BRect bird = Standing(picture, feet);
		if (!bounds.Contains(bird))
			return false;
		for (int i = 0; i < fWindowCount; i++) {
			const OpenWindow& other = fWindows[i];
			BRect covered = other.body;
			covered.top = min_c(covered.top, other.bar);
			if (other.token != window.token
				&& (covered.Intersects(bird) || (other.tab.IsValid() && other.tab.Intersects(bird))))
				return false;
		}
		return true;
	}

	// where the feet of a bird at its place go now; false: the place is gone (the icon moved, the window closed or covered)
	bool Target(Piece& piece, const Kind& kind, BRect bounds, BPoint& feet)
	{
		if (kind.rest[0] == NULL)
			return false;
		if (piece.spot == kOnTab || piece.spot == kOnBorder) {
			const OpenWindow* window = fOptions.perchWindows != 0 ? WindowSeen(piece.window) : NULL;
			return window != NULL && window->perch
				&& WindowFeet(*window, piece.spot, piece.anchor, kind.rest[0], bounds, feet);
		}
		const bool dock = piece.spot == kOnDock;
		if (dock ? fOptions.perchDock == 0 : fOptions.perching == 0)
			return false;
		bool found = false;
		if (dock) {
			for (int i = 0; i < fDockCount && !found; i++) {
				if (fDockKeys[i] == piece.key) {
					piece.icon = fDock[i];
					found = true;
				}
			}
		} else {
			for (int i = 0; i < fIconCount && !found; i++)
				found = fabsf(fIcons[i].left - piece.icon.left) < 3 && fabsf(fIcons[i].top - piece.icon.top) < 3;
		}
		if (!found)
			return false;
		// (on top of the icon's picture, a little into the room around it)
		feet.Set((piece.icon.left + piece.icon.right) / 2,
			piece.icon.top + (piece.icon.Height() + 1) * (dock ? 0.08f : 0.14f));
		const float shift = (kind.rest[0]->Bounds().Width() + 1) * 0.4f;
		float side = piece.side;
		if (piece.scooting) {
			const float part = max_c(0.0f, min_c(1.0f, piece.scoot / 1.1f));
			side += (piece.sideTo - piece.side) * part * part * (3 - 2 * part);
		}
		feet.x += side * shift;
		return true;
	}

	// Now and then a bird flies down to an icon, to the dock or to a window.
	void ChoosePercher(BView* view, BRect bounds, bigtime_t now)
	{
		if (fNextPerch == 0)
			fNextPerch = now + 6000000;
		if (now < fNextPerch || fOptions.showBirds == 0)
			return;
		fNextPerch = now + 1000000;
		int birds = 0;
		for (int i = 0; i < fPieceCount; i++)
			birds += fKinds[fPieces[i].kind].source[0] != NULL;
		if (Perched() >= min_c((int)kMostPerched, (birds + 1) / 2))
			return;

		// a kind of place, among those there are
		float weight[3] = { fOptions.perching != 0 && fIconCount > 0 ? 0.4f : 0,
			fOptions.perchDock != 0 && fDockCount > 0 ? 0.25f : 0, 0 };
		for (int i = 0; i < fWindowCount && fOptions.perchWindows != 0; i++) {
			if (fWindows[i].perch)
				weight[2] = 0.35f;
		}
		const float total = weight[0] + weight[1] + weight[2];
		if (total <= 0)
			return;

		int spot = -1;
		BRect icon;
		BString key;
		int resident = -1;
		// sometimes where one sits already, so that the two share it
		if (Dice() < 0.4f) {
			for (int i = 0; i < fPieceCount && spot < 0; i++) {
				const Piece& other = fPieces[i];
				int one;
				if (other.phase == kResting && !other.scooting && (other.spot == kOnIcon || other.spot == kOnDock)
					&& AtIcon(other.spot, other.icon, other.key, one) == 1) {
					resident = i;
					spot = other.spot;
					icon = other.icon;
					key = other.key;
				}
			}
		}
		float pick = Dice() * total;
		const int wanted = pick < weight[0] ? 0 : pick < weight[0] + weight[1] ? 1 : 2;
		if (spot < 0 && wanted < 2) {
			for (int tries = 0; tries < 6 && spot < 0; tries++) {
				const int count = wanted == 0 ? fIconCount : fDockCount;
				if (count == 0)
					return;
				const int at = (int)(Dice() * count);
				const BRect rect = wanted == 0 ? fIcons[at] : fDock[at];
				const BString name = wanted == 0 ? BString() : fDockKeys[at];
				int one;
				if (AtIcon(wanted == 0 ? kOnIcon : kOnDock, rect, name, one) == 0) {
					spot = wanted == 0 ? kOnIcon : kOnDock;
					icon = rect;
					key = name;
				}
			}
			if (spot < 0)
				return;
		}

		// the bird: one on the screen, neither tiny nor far off just now, near the place if it is known
		int best = -1;
		float nearest = 0;
		for (int i = 0; i < fPieceCount; i++) {
			const Piece& piece = fPieces[i];
			const Kind& kind = fKinds[piece.kind];
			if (piece.phase != kFlying || !kind.deep || kind.source[0] == NULL || !piece.shown.IsValid()
				|| !bounds.Contains(Middle(piece.shown)) || piece.level < kind.levels / 3)
				continue;
			const BPoint from = Middle(piece.shown);
			const float apart = spot >= 0 ? hypotf(from.x - icon.left, from.y - icon.top) : Dice();
			if (best < 0 || apart < nearest) {
				best = i;
				nearest = apart;
			}
		}
		if (best < 0)
			return;
		Piece& piece = fPieces[best];
		Kind& kind = fKinds[piece.kind];
		if (!ReadyToRest(kind))
			return;

		float anchor = 0;
		int32 token = -1;
		if (spot < 0) {
			// a free stretch of some window's top
			const float width = kind.rest[0]->Bounds().Width() + 1;
			for (int tries = 0; tries < 24 && spot < 0; tries++) {
				const OpenWindow& window = fWindows[(int)(Dice() * fWindowCount)];
				if (!window.perch)
					continue;
				const float room = !window.barKnown ? 0
					: window.body.right - (window.tab.IsValid() ? window.tab.right : window.body.left) - width - 50;
				const bool tab = window.tab.IsValid() && (room < width || Dice() < 0.5f);
				const int where = tab ? kOnTab : kOnBorder;
				const float along = tab
					? width * 0.4f + Dice() * max_c(0.0f, window.tab.Width() - width * 0.8f)
					: width * 0.5f + Dice() * max_c(0.0f, room);	// (from the right end)
				BPoint feet;
				if (!WindowFeet(window, where, along, kind.rest[0], bounds, feet))
					continue;
				bool taken = false;
				for (int i = 0; i < fPieceCount; i++) {
					const Piece& other = fPieces[i];
					if ((other.phase == kLanding || other.phase == kResting) && other.window == window.token
						&& (other.spot == kOnTab || other.spot == kOnBorder)) {
						BPoint there;
						taken |= WindowFeet(window, other.spot, other.anchor, kind.rest[0], bounds, there)
							&& fabsf(there.x - feet.x) < width * 0.9f && fabsf(there.y - feet.y) < width * 0.5f;
					}
				}
				if (!taken) {
					spot = where;
					anchor = along;
					token = window.token;
				}
			}
			if (spot < 0)
				return;
		}

		piece.spot = spot;
		piece.icon = icon;
		piece.key = key;
		piece.window = token;
		piece.anchor = anchor;
		piece.side = piece.sideTo = 0;
		piece.scooting = false;
		if (resident >= 0) {
			Piece& other = fPieces[resident];
			if (other.side == 0) {
				// it hops aside as the newcomer comes near
				other.sideTo = Dice() < 0.5f ? -1 : 1;
				other.scoot = -1.7f;
				other.scooting = true;
				piece.side = -other.sideTo;
			} else
				piece.side = -other.side;
			piece.sideTo = piece.side;
			other.stay = max_c(other.stay, other.phaseTime + 9);
		}
		// (most stay a quarter of a minute, some half a minute, some a whole one)
		const float chance = Dice();
		piece.stay = chance < 0.5f ? 15 : chance < 0.8f ? 30 : 60;
		piece.phase = kLanding;
		piece.phaseTime = 0;
		piece.pose = 0;
		piece.from = Middle(piece.shown);
		piece.fromLevel = piece.level;
		piece.shade = BRect();
		fNextPerch = now + 4000000 + (bigtime_t)(Dice() * 8000000);
	}

	BBitmap* PerchPicture(const Piece& piece)
	{
		Kind& kind = fKinds[piece.kind];
		if (piece.phase != kResting)
			return Flying(piece);
		const int pose = kind.rest[piece.pose] != NULL ? piece.pose : 0;
		if (kind.turns && piece.right)
			return Mirrored(kind.rest[pose], kind.turned[pose]);
		return kind.rest[pose];
	}

	void Perch(Piece& piece, const Kind& kind, BRect bounds, float passed, float step, int beats)
	{
		piece.phaseTime += passed;
		BPoint feet;
		if (piece.phase != kLeaving && !Target(piece, kind, bounds, feet)) {
			// (the place is gone: the bird is off)
			piece.from = Middle(piece.shown);
			piece.fromLevel = piece.level;
			Rejoin(piece, kind, bounds);
		}
		// the size at which the flying bird is about as wide as the sitting one with its wings out
		const int landing = LevelFor(kind, kind.rest[0] != NULL ? (kind.rest[0]->Bounds().Width() + 1) * 1.9f : 64);
		const float lift = kind.height[landing] * 0.22f;
		if (piece.phase == kLanding) {
			if (fabsf(feet.x - piece.from.x) > 8)
				piece.right = feet.x > piece.from.x;
			const float part = min_c(1.0f, piece.phaseTime / 3.4f);
			// (fast at first, and slower and slower as it comes down from above)
			const float eased = 1 - (1 - part) * (1 - part);
			const BPoint above(feet.x, feet.y - lift);
			const BPoint pull(above.x + (piece.from.x < above.x ? -90.0f : 90.0f), above.y - 150);
			const BPoint at = Curve(piece.from, pull, above, eased);
			if (part > 0.72f)
				piece.frame += beats;		// (the wings beat quicker to brake)
			Place(piece, kind, at, (int)(piece.fromLevel + (landing - piece.fromLevel) * eased + 0.5f));
			if (part >= 1) {
				piece.phase = kResting;
				piece.phaseTime = 0;
			}
		}
		if (piece.phase == kResting) {
			float hop = 0;
			// (looks round now and then)
			piece.pose = kind.rest[1] != NULL && fmodf(piece.phaseTime + piece.number * 1.3f, 3.7f) > 2.6f ? 1 : 0;
			if (piece.scooting) {
				piece.scoot += passed;
				if (piece.scoot >= 1.1f) {
					piece.side = piece.sideTo;
					piece.scooting = false;
				} else if (piece.scoot > 0) {
					// up and across, beating its wings
					hop = sinf(M_PI * piece.scoot / 1.1f) * kind.restHeight * 0.28f;
					const int flap = (piece.frame / 2) % 2 == 0 ? 2 : 3;
					if (kind.rest[flap] != NULL)
						piece.pose = flap;
				}
				Target(piece, kind, bounds, feet);
			}
			feet.y -= hop;
			piece.shown = Standing(kind.rest[piece.pose] != NULL ? kind.rest[piece.pose] : kind.rest[0], feet);
			if (piece.phaseTime > piece.stay) {
				piece.from = BPoint(feet.x, feet.y - lift);
				piece.fromLevel = landing;
				piece.scooting = false;
				Rejoin(piece, kind, bounds);
			}
		}
		if (piece.phase == kLeaving) {
			const float part = min_c(1.0f, piece.phaseTime / 3.0f);
			// its new flight goes on while it makes its way into it
			piece.age = min_c(piece.life * 0.9f, piece.age + step);
			float size, way;
			Flight(piece, piece.age / piece.life, size, way);
			const BPoint target(bounds.left + piece.startX + piece.goX * way, bounds.top + piece.startY + piece.goY * way);
			const int level = LevelOfSize(kind, size);
			// (slowly off its place, then quicker)
			const float eased = part * part * (3 - 2 * part);
			const BPoint pull(piece.from.x, piece.from.y - 170);
			piece.frame += part < 0.4f ? beats : 0;
			piece.size = size;
			if (fabsf(target.x - piece.from.x) > 8)
				piece.right = target.x > piece.from.x;
			Place(piece, kind, Curve(piece.from, pull, target, eased),
				(int)(piece.fromLevel + (level - piece.fromLevel) * eased + 0.5f));
			if (part >= 1)
				piece.phase = kFlying;
		}
	}

	// a flight to leave a place into: one of its own, joined where it is well on its way
	void Rejoin(Piece& piece, const Kind& kind, BRect bounds)
	{
		piece.flights++;
		SetOff(piece, kind, bounds);
		piece.age = piece.life * 0.4f;
		piece.phase = kLeaving;
		piece.phaseTime = 0;
	}

	// asks hDesktop where its dock's icons are
	void AskDock(BView* view, bigtime_t now)
	{
		if (now - fDockHeard > 2000000)
			fDockCount = 0;		// (no answer: hDesktop has quit, or knows nothing of this)
		bool there = false;
		for (int i = 0; i < fPieceCount; i++)
			there |= fPieces[i].phase != kFlying && fPieces[i].spot == kOnDock;
		if (fOptions.perchDock == 0 || now - fDockAsked < (there ? 250000 : 1000000))
			return;
		fDockAsked = now;
		if (!fDockApp.IsValid())
			fDockApp = BMessenger("application/x-vnd.hdesktop");
		if (!fDockApp.IsValid())
			return;
		BMessage ask(kSnakeAnimationDockAsk);
		fDockApp.SendMessage(&ask, view, 0);
	}

	// the birds at the dock, for hDesktop to draw over it (it is a window above the Desktop); one empty message when the
	// last has gone
	void SendDockBirds(BView* view)
	{
		BMessage message(kSnakeAnimationDockBirds);
		bool any = false;
		for (int i = 0; i < fPieceCount; i++) {
			const Piece& piece = fPieces[i];
			if (piece.phase == kFlying || piece.spot != kOnDock || !piece.shown.IsValid())
				continue;
			BBitmap* picture = PerchPicture(piece);
			if (picture == NULL)
				continue;
			message.AddRect("frame", view->ConvertToScreen(piece.shown));
			message.AddInt32("width", picture->Bounds().IntegerWidth() + 1);
			message.AddInt32("height", picture->Bounds().IntegerHeight() + 1);
			message.AddInt32("row", picture->BytesPerRow());
			message.AddData("pixels", B_RAW_TYPE, picture->Bits(), picture->BitsLength(), false);
			any = true;
		}
		if ((any || fDockBirds) && fDockApp.IsValid())
			fDockApp.SendMessage(&message, (BHandler*)NULL, 0);
		fDockBirds = any;
	}

	// How the decorator draws a window's top, found out from a window of this program's own, never shown: how far the
	// title tab stands off the window beyond its own height, and how high the top reaches beside the tab. Haiku's own
	// decorator ends there with the border; the Xfwm themes' decorator says ("snake:bar rise", from 1.0.19) where their
	// bar shows; for others with a title area across the whole width it is not known, and birds sit on the tab only.
	void LookAtDecorator(bigtime_t now)
	{
		if (fDecoratorSeen != 0 && now - fDecoratorSeen < 10000000)
			return;
		fDecoratorSeen = now;
		BWindow* probe = new BWindow(BRect(100, 100, 699, 299), "probe", B_TITLED_WINDOW, 0);
		BMessage settings;
		BRect tab;
		if (probe->GetDecoratorSettings(&settings) == B_OK && settings.FindRect("tab frame", &tab) == B_OK
				&& tab.IsValid()) {
			fWideTabs = tab.Width() >= 590;
			fTabGap = max_c(0.0f, min_c(16.0f, 100 - tab.top - tab.Height()));
			if (settings.FindFloat("snake:bar rise", &fBarRise) != B_OK)
				fBarRise = -1;
		}
		probe->Quit();
	}

	// one window as it is now; false: it is gone, or not on the screen
	bool ReadWindow(BView* view, int32 token, OpenWindow& window) const
	{
		client_window_info* info = get_window_info(token);
		if (info == NULL)
			return false;
		// (layer 3 and up: shown, and above the Desktop)
		const bool shown = info->layer > 2 && !info->is_mini && info->show_hide_level <= 0
			&& (info->workspaces & (1UL << current_workspace())) != 0;
		if (shown) {
			const float border = info->border_size;
			window.token = token;
			window.body.Set(info->window_left - border, info->window_top - border, info->window_right + border,
				info->window_bottom + border);
			window.body = view->ConvertFromScreen(window.body);
			window.tab = BRect();
			if (info->tab_height > 1) {
				// (only as far as the title surely reaches: some decorators' tabs end soon after it)
				const float width = min_c(window.body.Width(), be_bold_font->StringWidth(info->name) + 40);
				const float top = view->ConvertFromScreen(BPoint(0, info->window_top - info->tab_height - fTabGap)).y;
				window.tab.Set(window.body.left, top, window.body.left + width, window.body.top - 1);
			}
			window.barKnown = fBarRise >= 0 || !fWideTabs;
			window.bar = fBarRise >= 0 && info->tab_height > 1
				? view->ConvertFromScreen(BPoint(0, info->window_top - fBarRise)).y : window.body.top;
			window.perch = info->feel == B_NORMAL_WINDOW_FEEL && info->tab_height > 1 && window.body.Width() > 80;
		}
		free(info);
		return shown;
	}

	// the windows there are: all of them now and then, and each time those with a bird on them
	void WatchWindows(BView* view, bigtime_t now)
	{
		if (fOptions.perchWindows == 0) {
			fWindowCount = 0;
			return;
		}
		bool there = false;
		for (int i = 0; i < fPieceCount; i++)
			there |= (fPieces[i].phase == kLanding || fPieces[i].phase == kResting)
				&& (fPieces[i].spot == kOnTab || fPieces[i].spot == kOnBorder);
		if (!there && now < fNextPerch)
			return;
		if (now - fWindowsSeen > 400000) {
			fWindowsSeen = now;
			LookAtDecorator(now);
			int32* tokens = NULL;
			int32 count = 0;
			if (BPrivate::get_window_order(current_workspace(), &tokens, &count) != B_OK)
				count = 0;
			OpenWindow seen[kMostWindows];
			int found = 0;
			for (int32 i = 0; i < count && found < kMostWindows; i++) {
				if (!ReadWindow(view, tokens[i], seen[found]))
					continue;
				const OpenWindow* before = WindowSeen(seen[found].token);
				if (before != NULL && before->body != seen[found].body && HasBird(before->token))
					fWindowMoved = now;
				found++;
			}
			free(tokens);
			memcpy(fWindows, seen, found * sizeof(OpenWindow));
			fWindowCount = found;
			return;
		}
		for (int i = 0; i < fWindowCount; i++) {
			if (!HasBird(fWindows[i].token))
				continue;
			OpenWindow window;
			if (!ReadWindow(view, fWindows[i].token, window)) {
				fWindows[i].perch = false;
				continue;
			}
			if (window.body != fWindows[i].body)
				fWindowMoved = now;
			fWindows[i] = window;
		}
	}

	bool HasBird(int32 token) const
	{
		for (int i = 0; i < fPieceCount; i++) {
			const Piece& piece = fPieces[i];
			if ((piece.phase == kLanding || piece.phase == kResting) && piece.window == token
				&& (piece.spot == kOnTab || piece.spot == kOnBorder))
				return true;
		}
		return false;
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
	}

	void Clear()
	{
		ClearPieces();
		for (int i = 0; i < fKindCount; i++) {
			for (int j = 0; j < fKinds[i].levels * fKinds[i].frameCount; j++) {
				delete fKinds[i].pictures[j];
				delete[] fKinds[i].shades[j];
				delete fKinds[i].mirrors[j];
			}
			delete[] fKinds[i].pictures;
			delete[] fKinds[i].shades;
			delete[] fKinds[i].mirrors;
			for (int j = 0; j < kPoses; j++) {
				delete fKinds[i].source[j];
				delete fKinds[i].fine[j];
				delete fKinds[i].rest[j];
				delete fKinds[i].turned[j];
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
		// (the pictures are made at their sizes; clouds that come nearer need them at many)
		const bool sizes = (options.cloudZ != 0) != (fOptions.cloudZ != 0) || options.birdSize != fOptions.birdSize
			|| options.cloudSize != fOptions.cloudSize || options.birdCreature != fOptions.birdCreature;
		const bool birdWay = options.birdX != fOptions.birdX || options.birdY != fOptions.birdY
			|| options.birdZ != fOptions.birdZ;
		const bool shown = fPieceCount > 0;
		fOptions = options;
		if (birdWay) {
			// (those flying take the new way at once)
			for (int i = 0; i < fPieceCount; i++) {
				Piece& piece = fPieces[i];
				if (piece.phase == kFlying && fKinds[piece.kind].deep)
					SetOff(piece, fKinds[piece.kind], view->Bounds());
			}
		}
		if (!other && !counts && !seen && !sizes)
			return;
		if (other || sizes) {
			Clear();
			fFolder = folder;
			if (folder.Length() > 0)
				Load(view->Bounds());
		}
		if (other || counts || sizes) {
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
		// the flights are told apart, and spread out in time, through all the lines of a group
		int total[3] = { 0, 0, 0 }, before[3] = { 0, 0, 0 };
		for (int i = 0; i < fKindCount; i++) {
			if (fKinds[i].deep)
				total[fKinds[i].group] += take[i];
		}
		for (int line = 0; line < fKindCount; line++) {
			const Kind& kind = fKinds[line];
			const bool deep = kind.deep;
			const int count = take[line];
			for (int i = 0; i < count && fPieceCount < kMaxPieces; i++) {
				Piece& piece = fPieces[fPieceCount];
				fOrder[fPieceCount] = fPieceCount;
				fPieceCount++;
				const int in = deep ? before[kind.group]++ : i;
				piece.kind = line;
				piece.frame = in * 3;
				piece.shown = BRect();
				piece.shade = BRect();
				piece.shadow = NULL;
				piece.level = 0;
				piece.size = 0;
				piece.number = in;
				piece.flights = 0;
				piece.phase = kFlying;
				piece.window = -1;
				piece.right = false;
				// (spread evenly, the same every time; counted through all the lines, so that lines of one piece do not
				// all start at the same place)
				const int among = deep ? in : fPieceCount - 1;
				const float share = among * 0.618f - (int)(among * 0.618f);
				const float other = among * 0.377f - (int)(among * 0.377f);
				piece.speed = kind.speed * (0.8f + 0.4f * (among * 0.73f - (int)(among * 0.73f)));
				const int base = kind.levels > 1 && !deep ? (int)(0.63f * (kind.levels - 1) + 0.5f) : 0;
				const float width = kind.width[base], height = kind.height[base];
				piece.x = -width / 2 + (bounds.Width() + width) * share;
				piece.y = kind.y + kind.spread * other + height / 2;
				piece.depth = share * 1.7f - (int)(share * 1.7f);
				if (deep) {
					piece.row = kind.y;
					piece.spread = kind.spread;
					piece.rise = kind.rise;
					piece.life = kind.time * (0.8f + 0.4f * (in * 0.73f - (int)(in * 0.73f)));
					// (some far, some near, from the start)
					const float part = (in + 0.5f) / max_c(1, total[kind.group]) + in * 0.382f;
					piece.age = piece.life * (part - (int)part);
					SetOff(piece, kind, bounds);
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
		// (a scene without the creature chosen shows its first)
		int creature = 0;
		while (fgets(line, sizeof(line), info) != NULL) {
			if (strstr(line, " group=bird") != NULL && CreatureOf(line) == fOptions.birdCreature)
				creature = fOptions.birdCreature;
		}
		rewind(info);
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
			int count = 1, group = kOther, which = 0;
			bool turns = false;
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
				else if (strncmp(option, "creature=", 9) == 0)
					which = atoi(option + 9);
				else if (strcmp(option, "faces=left") == 0)
					turns = true;
				else if (strncmp(option, "group=", 6) == 0)
					group = strcmp(option + 6, "bird") == 0 ? kBirds : strcmp(option + 6, "cloud") == 0 ? kClouds : kOther;
				else if (strncmp(option, "fade=", 5) == 0)
					fade = max_c(0.05, min_c(1.0, atof(option + 5)));
			}
			if (group == kBirds && which != creature)
				continue;
			BBitmap* source[kMaxFrames];
			BBitmap* detail[kMaxFrames];
			int frames = 0;
			for (int i = 1; i <= kMaxFrames; i++) {
				char file[32];
				sprintf(file, "/%02d.png", i);
				BString frameFile(fFolder);
				frameFile << "/" << name << file;
				BBitmap* picture = BTranslationUtils::GetBitmapFile(frameFile.String());
				if (picture == NULL)
					break;
				BString fineFile(fFolder);
				fineFile << "/" << name << "/feather" << file;
				detail[frames] = BTranslationUtils::GetBitmapFile(fineFile.String());
				source[frames++] = picture;
			}
			if (frames == 0)
				continue;
			const bool deep = from > 0 && to > from * 1.05f;
			Kind& kind = fKinds[fKindCount];
			kind.frameCount = frames;
			// (a cloud that comes nearer or goes away: from half its size to one and a half times it)
			const bool volume = !deep && group == kClouds && fOptions.cloudZ != 0;
			kind.deep = deep;
			// (fewer steps for large clouds, which take much memory)
			const float chosen = (group == kBirds ? fOptions.birdSize : group == kClouds ? fOptions.cloudSize : 100)
				/ 100.0f;
			scale *= chosen;
			from *= chosen;
			to *= chosen;
			kind.levels = deep ? kLevels : volume ? (chosen > 1.3f ? kFlatLevels / 2 : kFlatLevels) : 1;
			kind.scale = scale;
			kind.from = from;
			kind.to = to;
			kind.pictures = new BBitmap*[kind.levels * frames];
			kind.shades = new uint8*[kind.levels * frames];
			kind.turns = turns;
			kind.mirrors = new BBitmap*[kind.levels * frames];
			memset(kind.mirrors, 0, kind.levels * frames * sizeof(BBitmap*));
			memset(kind.shades, 0, kind.levels * frames * sizeof(uint8*));
			kind.group = group;
			kind.count = count;
			kind.y = y;
			kind.spread = spread;
			kind.speed = speed;
			kind.time = time;
			kind.rise = rise;
			kind.restHeight = 0;
			for (int i = 0; i < kPoses; i++) {
				static const char* const names[kPoses] = { "/perch.png", "/perch2.png", "/perch3.png", "/perch4.png" };
				BString file(fFolder);
				file << "/" << name << names[i];
				kind.source[i] = deep ? BTranslationUtils::GetBitmapFile(file.String()) : NULL;
				BString fine(fFolder);
				fine << "/" << name << "/feather" << names[i];
				kind.fine[i] = deep ? BTranslationUtils::GetBitmapFile(fine.String()) : NULL;
				kind.rest[i] = NULL;
				kind.turned[i] = NULL;
			}
			bool whole = true;
			for (int level = 0; level < kind.levels; level++) {
				// (the sizes in equal steps of proportion; the far ones faint, as through haze)
				const float part = kind.levels > 1 ? (float)level / (kind.levels - 1) : 1.0f;
				const float size = deep ? from * powf(to / from, part) : volume ? scale * 0.5f * powf(3.0f, part) : scale;
				// (it fades in from far off, and out as it passes)
				const float seen = volume ? min_c(1.0f, min_c(level + 1, kind.levels - level) * 5.0f / kind.levels)
					: deep ? 0.4f + 0.6f * part : 1.0f;
				for (int i = 0; i < frames; i++) {
					const int width = max_c(1, min_c(4096, (int)((source[i]->Bounds().Width() + 1) * size)));
					const int height = max_c(1, min_c(4096, (int)((source[i]->Bounds().Height() + 1) * size)));
					BBitmap* picture = NULL;
					if (bytes < 128 * 1024 * 1024)
						picture = Scaled(source[i], width, height, fade * seen);
					if (picture != NULL)
						Detail(picture, detail[i], width, height, fade * seen, deep ? size / to : 1.0f);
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
			for (int i = 0; i < frames; i++) {
				delete source[i];
				delete detail[i];
			}
			// (counted before it is looked over, so that Clear() frees what there is)
			fKindCount++;
			if (!whole) {
				fKindCount--;
				for (int i = 0; i < kind.levels * frames; i++)
					delete kind.pictures[i];
				delete[] kind.pictures;
				delete[] kind.shades;
				delete[] kind.mirrors;
				for (int i = 0; i < kPoses; i++) {
					delete kind.source[i];
					delete kind.fine[i];
				}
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

	// the finer picture mixed into one already scaled, as much as the size calls for: none up to 70% of the full size, all
	// of it from 82%
	static void Detail(BBitmap* picture, BBitmap* fine, int width, int height, float strength, float size)
	{
		const float part = min_c(1.0f, (size - 0.7f) / 0.12f);
		if (picture == NULL || fine == NULL || part <= 0)
			return;
		BBitmap* scaled = Scaled(fine, width, height, strength);
		if (scaled == NULL)
			return;
		if (scaled->BitsLength() == picture->BitsLength()) {
			uint8* to = (uint8*)picture->Bits();
			const uint8* from = (const uint8*)scaled->Bits();
			const int mix = (int)(part * 256);
			for (int32 i = 0; i < picture->BitsLength(); i++)
				to[i] = (uint8)(to[i] + ((from[i] - to[i]) * mix) / 256);
		}
		delete scaled;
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
	BRect fDock[kMostIcons];	// those of hDesktop's dock
	BString fDockKeys[kMostIcons];
	int fDockCount;
	bigtime_t fDockHeard;
	bigtime_t fDockAsked;
	BMessenger fDockApp;
	BRect fDockWindow;
	bool fDockBirds;			// hDesktop has birds to draw
	OpenWindow fWindows[kMostWindows];
	int fWindowCount;
	bigtime_t fWindowsSeen;
	bigtime_t fWindowMoved;	// when a window with a bird on it last moved
	bigtime_t fDecoratorSeen;
	bool fWideTabs;
	float fTabGap;
	float fBarRise;
	bigtime_t fNextPerch;
	uint32 fRandom;
	float fFrameClock;
	int fPieceCount;
};

}	// namespace BPrivate

#endif	// SNAKE_ANIMATION_H
