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
// dock or to the top of a window, rests there (15, 30 or 60 seconds) and flies off, away into the distance until it is
// gone, each time in another manner; a while later it comes out of the distance again. Two may share
// an icon: the one there hops aside, beating its wings (perch3.png and perch4.png, if the folder has them; they may be
// higher than perch.png), to make room. A bird on a window follows it as it is moved. The Desktop is below every window,
// so a bird shows only where no other window is; over hDesktop's dock, hDesktop draws it, from pictures sent to it.
// Sitting, a bird looks round (perch2.png), up and down (perch5.png, perch6.png), and some sing, their beaks opening
// (perch7.png and, head up, perch8.png).
// A folder "feather" in a piece's folder holds the same pictures with finer detail (feathers): they show when the piece is
// more than 70% of its full size, coming in gradually.
// A bird line may be for another creature than the first one: "creature=1" (the mail daemon's dove in the bundled scene),
// then walking ones: "creature=2" (the Tracker dog), 3 (hare), 4 (frog), 5 (turtle), 6 (Fetch), 7 (panda), 8 (elephant),
// 9 (swan), 10 (rubber duck), 11 (fish, "gait=jump": it jumps out of the water, with splashes); and flying ones again, 12
// (cardinal) and 13 (butterfly), and walking again, 20 (BeZilla: a water monster that swims, shows only its head now and then,
// and dives under with a splash to hide). The settings choose which are
// there, any together; each walking one has choices of its own. "faces=left" says that the pictures look to the left: they are mirrored for flying to
// the right.
// Birds may also rest on those tops: smaller the higher up the screen, as farther off.
// "gait=hop" has one that walks move in hops, "gait=leap" in higher ones with rests between, "gait=waddle" rocking,
// "gait=play" slowly, busy at play; "gait=sit" has it stay where it sits (its 8 pictures of what it does there, 9 and 10
// looking up and down, and if it has them 4 more of something it does now and then). "walks=water" with "gait=swim" has
// it float on the wallpaper's water, which only the recognizing map can tell. A flying one with "gait=flutter" bobs as
// it flies.
// With "walks=ground" a piece goes on foot along the tops of what is not sky in the wallpaper, such as a ridge or the
// ground: it comes up from behind one, walks, stops to look about, and ducks out of sight behind it again. Its pictures
// are 8 of walking, one standing, one looking and, if it may sleep, 4 of sleeping; its feet level along the pictures' foot; it is as large as "to" far down
// the screen and smaller higher up, and tilts to the slope under it as it goes.
// "group=bird" or "group=cloud" puts a line's pieces under the settings' choices for birds or clouds: shown or not, how
// many, how fast.
// Shadows (chosen for the birds, the walkers and the clouds each): the wallpaper is looked over for its open sky (what
// reaches down from the top, evenly and not much darker);
// elsewhere, as on hills and buildings, a flying piece casts a soft shadow below and beside it, away from the brightest
// part of the sky. It is a guess from the picture's colors: nothing knows how far anything in it is.
// With the optional SnakeSceneMap installed (see tracker-native/scenemap), the picture is also looked over by a program
// that recognizes what is in it, once for each picture; its map, kept in the user's cache, then says where the sky is,
// and where there are tops to walk and sit on (none in a picture without a sky to speak of).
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

#include <image.h>

#include <WindowInfo.h>

#include "SnakeDistort.h"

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

}	// namespace BPrivate

extern char** environ;

namespace BPrivate {

class SnakeAnimation {
public:
	// the walking creatures (the dog, hare, frog, turtle, Fetch, panda, elephant, swan, duck), and the choices for each: there or not, how many (1 to 3), size and speed in percent, how
	// likely it stops to look about, and only peeks, where it goes (anywhere, far up the screen, low down), how likely it
	// lies down to sleep (the dog)
	enum { kWalkers = 14, kWalkerFields = 9 };
	enum { kShow, kCount, kSize, kSpeed, kLooks, kPeeks, kWhere, kSleeps, kHides };

	// what the settings say about the scene
	struct Options {
		Options()
			:
			showBirds(1),
			showClouds(1),
			shadows(1),
			birdCount(1),
			cloudCount(-1),
			birdSpeed(208),
			cloudSpeed(94),
			shadowStrength(17),
			perching(1),
			perchWindows(1),
			perchDock(0),
			birdX(-7),
			birdY(10),
			birdZ(93),
			cloudX(100),
			cloudY(0),
			cloudZ(0),
			birdSize(138),
			cloudSize(101),
			birdCreature(0),
			understand(1),
			perchScene(1),
			shadowBirds(1),
			shadowClouds(1),
			shadowDog(1),
			showDove(1),
			showCardinal(1),
			showButterfly(1),
			showUfo(1),
			showPlane(1),
			showPaperPlane(1),
			interact(1),
			distortKinds(0),
			distortCount(1),
			distortSize(30),
			distortSpeed(100),
			distortStrength(60),
			distortOn(0),
			distortQuality(0),
			distortStart(0),
			contrails(1)
		{
			// (the choices that suit most: the dog, hare, frog, turtle, panda, swan, duck, fish and snowman are there, small as
			// they would be far off; Fetch and the elephant are not until asked for)
			//                          show count size speed looks peeks where sleeps hides
			static const int32 start[kWalkers][kWalkerFields] = {
				{ 1, 1,  54, 128,  65, 14, 0, 20,  0 },		// the dog (it lies down to sleep now and then)
				{ 1, 1,  59, 100,  65, 12, 2,  0,  0 },		// the hare
				{ 1, 1,  37, 100,  65, 11, 2,  0,  0 },		// the frog
				{ 1, 1,  46, 100,  65, 13, 2,  0,  0 },		// the turtle
				{ 0, 1, 100, 100,  65, 30, 0,  0, 12 },		// Fetch
				{ 1, 1,  39, 100,  65, 13, 2,  0,  0 },		// the panda
				{ 0, 1,  40, 100,  27, 28, 2, 68, 12 },		// the elephant (it sprays now and then)
				{ 1, 1,  29, 100, 100, 30, 1,  0, 12 },		// the swan (it does not fly away)
				{ 1, 1,  29, 100, 100, 30, 1,  0, 12 },		// the rubber duck
				{ 1, 2,  31, 100,  65, 30, 1, 50, 12 },		// the fish (two of them)
				{ 1, 1,  68, 100,  65, 14, 0,  0,  0 },		// the snowman
				{ 1, 1,  70, 295,   0, 81, 0,  0,  0 },		// the surfing gnome (it rides the waves; the board's angle, and its height above the water)
				{ 1, 1,  90, 244,   0, 100, 0,  0,  0 },	// the surfing monkey (NetSurf)
				{ 1, 1,  80,  70,  40,  40, 0,  0, 55 }		// BeZilla (it dives under to hide)
			};
			memcpy(walker, start, sizeof(start));
			for (int i = 0; i < 7; i++)
				flyCount[i] = -1;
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
		int32 understand;		// what is in the wallpaper is recognized, when SnakeSceneMap is installed
		int32 perchScene;		// birds rest on the tops of things in the wallpaper
		// what casts shadows (-1: as "shadows", from before they were chosen one by one)
		int32 shadowBirds;
		int32 shadowClouds;
		int32 shadowDog;
		int32 showDove;
		int32 showCardinal;
		int32 showButterfly;
		int32 showUfo;
		int32 showPlane;
		int32 showPaperPlane;
		int32 interact;			// the doodles react to each other
		// Wallpaper Distort (see SnakeDistort.h): the kinds there are (bits; 0: none), how many at once, how large, fast and strong
		int32 distortKinds;
		int32 distortCount;
		int32 distortSize;
		int32 distortSpeed;
		int32 distortStrength;
		int32 distortOn;		// Wallpaper Distort is switched on (its kinds are chosen apart)
		int32 distortQuality;	// 0: as the work allows, 1 high, 2 medium, 3 low
		int32 distortStart;		// 0: patches begin by themselves, 1, 2 or 3: at a press of the left, the right or either button on the Desktop
		int32 contrails;		// planes leave contrails
		// how many of each flying kind (as kBirds' order: birds, doves, cardinals, butterflies, UFO, plane, paper plane); below 0:
		// as birdCount says
		int32 flyCount[7];
		// those that walk, sit or swim (creatures 2 to 10, see kWalkers), each its own choices
		int32 walker[kWalkers][kWalkerFields];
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
		fDistortLast(0),
		fMapKey(0),
		fMapWanted(0),
		fMapWantedSince(0),
		fMapRunning(0),
		fMapFailed(0),
		fTrackCount(0),
		fWalkers(false),
		fCoverClouds(false),
		fSplashCount(0),
		fGrabbed(-1),
		fTrailCount(0),
		fWaterCount(0),
		fLines(0),
		fHelper(-1),
		fHelperLooked(0),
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
		memset(fPuffs, 0, sizeof(fPuffs));
	}

	~SnakeAnimation()
	{
		delete fRunner;
		Clear();
		for (int i = 0; i < 3; i++) {
			for (int j = 0; j < 10; j++)
				delete fPuffs[i][j];
		}
		delete[] fSolid;
		for (int i = 0; i < fTrackCount; i++)
			delete[] fTracks[i].line;
		for (int i = 0; i < fWaterCount; i++)
			delete[] fWaters[i].line;
	}

	// the folder of the scene chosen, or empty; and the choices made for it
	static BString Current(Options* _options = NULL)
	{
		BString folder;
		Options options;
		BPath path;
		bool sawOn = false;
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
							if (strcmp(line, "distort_on") == 0)
								sawOn = true;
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
		// (one of each flying thing, unless the settings say more; the scene's own number is no longer used for them)
		options.birdCount = options.birdCount < 0 ? 1 : min_c(options.birdCount, (int32)kMostOfAGroup);
		options.cloudCount = min_c(options.cloudCount, (int32)kMostOfAGroup);
		options.birdSpeed = max_c(10, min_c(options.birdSpeed, 300));
		options.cloudSpeed = max_c(10, min_c(options.cloudSpeed, 300));
		options.shadowStrength = max_c(0, min_c(options.shadowStrength, 100));
		options.birdCreature = max_c(0, min_c(options.birdCreature, 2));
		if (options.showDove < 0) {
			// (from before they could be there together: the one that was chosen)
			options.showDove = options.birdCreature == 1 && options.showBirds != 0;
			options.walker[0][kShow] = options.birdCreature == 2 && options.walker[0][kShow] != 0;
			options.showBirds = options.birdCreature == 0 && options.showBirds != 0;
		}
		if (options.shadowBirds < 0)
			options.shadowBirds = options.shadows;
		if (options.shadowClouds < 0)
			options.shadowClouds = options.shadows;
		for (int i = 0; i < kWalkers; i++) {
			static const int32 least[kWalkerFields] = { 0, 1, 25, 10, 0, 0, 0, 0, 0 };
			static const int32 most[kWalkerFields] = { 1, kMostWalkers, 200, 300, 100, 100, 2, 100, 100 };
			for (int k = 0; k < kWalkerFields; k++)
				options.walker[i][k] = max_c(least[k], min_c(options.walker[i][k], most[k]));
		}
		options.distortKinds &= SnakeDistort::kAllKinds;
		// (from before it had a switch of its own: on when it had kinds)
		if (!sawOn)
			options.distortOn = options.distortKinds != 0;
		options.distortQuality = max_c((int32)0, min_c(options.distortQuality, (int32)3));
		options.distortStart = max_c((int32)0, min_c(options.distortStart, (int32)3));
		for (int i = 0; i < 7; i++)
			options.flyCount[i] = max_c((int32)-1, min_c(options.flyCount[i], (int32)kMostOfAGroup));
		options.distortCount = max_c(1, min_c(options.distortCount, (int32)SnakeDistort::kMostCount));
		options.distortSize = max_c(10, min_c(options.distortSize, 70));
		options.distortSpeed = max_c(25, min_c(options.distortSpeed, 300));
		options.distortStrength = max_c(10, min_c(options.distortStrength, 100));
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
		RemoveLeftPictures();
		fTarget = BMessenger(view);
		Wait(1000000);
	}

	// Shadows need to know the wallpaper: true when it is time to look at it again. The view then asks SampleRect() for its
	// thin strips of it, and hands what they hold to Sampled(); true from that: the picture has changed, and the whole of
	// it is wanted (SetWallpaper()).
	bool WantsWallpaper() const
	{
		const bool perches = fOptions.perchScene != 0 && Flyers();
		return (Shadows() || fWalkers || perches) && fPieceCount > 0 && system_time() - fSampled > 3000000;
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
		hash += fOptions.shadowStrength + fOptions.understand * 1000;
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
		fTrackCount = 0;
		fWaterCount = 0;
		fLines++;
		ResetWalkers();
		DropWanted();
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
		fCoverClouds = false;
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
		// (with recognition on, the wallpaper's lines wait for the map: the guess from the colors would have birds and
		// dogs standing on nothing in pictures without a sky)
		if (fOptions.understand != 0 && CanUnderstand())
			Understand(*picture);
		else
			FindTracks();
	}

	// whether the program that recognizes what is in a wallpaper is installed
	static bool CanUnderstand()
	{
		BString helper, model;
		return HelperPaths(helper, model) && BEntry(helper.String()).Exists() && BEntry(model.String()).Exists();
	}

	// Birds perch on Desktop icons: true when the view should tell where those are now (SetIcons(), each the square of an
	// icon's picture, in the view's places).
	bool WantsIcons() const
	{
		return (fOptions.perching != 0 || fOptions.perchWindows != 0 || fOptions.perchDock != 0 || fOptions.perchScene != 0)
			&& Flyers()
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
		// Wallpaper Distort: its patches go on with or without a scene
		fDistort.Configure(fOptions.distortOn != 0 ? fOptions.distortKinds : 0, fOptions.distortCount, fOptions.distortSize,
			fOptions.distortSpeed, fOptions.distortStrength, fOptions.distortQuality, fOptions.distortStart);
		const bool distorting = fDistort.Active();
		if (distorting) {
			BRegion distorted;
			fDistort.Tick(view->Bounds(), min_c((now - fDistortLast) / 1000000.0f, 0.2f), current_workspace(), distorted);
			if (distorted.CountRects() > 0)
				view->Invalidate(&distorted);
		}
		fDistortLast = now;
		if (fPieceCount == 0) {
			SendDockBirds(view);
			Wait(distorting ? 66000 : 500000);
			return;
		}
		// (after a pause, as when the Desktop was busy, the pieces go on from where they are)
		const float passed = min_c((now - fLast) / 1000000.0f, 0.2f);
		WatchHelper(now);
		fLast = now;
		const BRect bounds = view->Bounds();
		Interact(bounds, passed);
		if (Flyers() || fWalkers)
			AskDock(view, now);
		if (Flyers())
			WatchWindows(view, now);
		// a bird on a window that is being moved follows it more often than the wings beat
		Wait(now - fWindowMoved < 500000 || fGrabbed >= 0 ? 33000 : distorting ? min_c((bigtime_t)66000, (bigtime_t)(1000000 / fFps))
			: 1000000 / fFps);
		fFrameClock += passed * fFps;
		const int beats = (int)(fFrameClock + 0.25f);
		fFrameClock -= beats;
		BRegion changed;
		AgeSplashes(passed, changed);
		for (int i = 0; i < fPieceCount; i++) {
			Piece& piece = fPieces[i];
			const Kind& kind = fKinds[piece.kind];
			AgeContrail(piece, passed, changed);
			if (piece.shown.IsValid()) {
				const float more = WaterMargin(fKinds[piece.kind], piece.shown.Width());
				changed.Include(piece.shown.InsetByCopy(-more, -more * 0.4f));
			}
			if (piece.shade.IsValid())
				changed.Include(piece.shade);
			piece.shade = BRect();
			if (!Shown(kind)) {
				piece.shown = BRect();
				piece.phase = kFlying;
				continue;
			}
			const float step = passed * (kind.walks ? Mine(kind)[kSpeed] : kind.group == kBirds ? fOptions.birdSpeed
				: kind.group == kClouds ? fOptions.cloudSpeed : 100) / 100.0f;
			piece.frame += beats;
			if (piece.phase == kAway) {
				// out of sight; then out of the distance again, fading in
				piece.shown = BRect();
				piece.phaseTime += passed;
				if (piece.phaseTime < piece.lasting)
					continue;
				piece.phase = kFlying;
				piece.flights++;
				piece.age = 0;
				piece.fade = 0;
				SetOff(piece, kind, bounds);
			}
			if (piece.phase == kFlying && !kind.walks && piece.fade < 1)
				piece.fade = min_c(1.0f, piece.fade + passed / 1.2f);
			if (kind.walks) {
				Walk(piece, kind, bounds, passed, step);
				if (Surfs(kind))
					Spray(piece, kind, bounds, passed);
			} else if (piece.held)
				HoldFlyer(piece, kind, bounds, passed);
			else if (piece.phase != kFlying)
				Perch(piece, kind, bounds, passed, step, beats);
			else if (kind.deep)
				FlyNearer(piece, kind, bounds, step);
			else
				Drift(piece, kind, bounds, passed, step);
			if (!kind.walks && !piece.held && piece.phase == kFlying && piece.shown.IsValid())
				ApplyNudge(piece, passed, bounds);
			if ((kind.creature == kPlane || kind.creature == kPaperPlane) && !kind.walks)
				AimFlyer(piece, kind, passed);
			changed.Include(piece.shown);
			if (kind.creature == kPlane && !kind.walks && fOptions.contrails != 0)
				AddContrail(piece, passed, changed);
			if (kind.gait == kGaitSwim && piece.shown.IsValid()) {
				const float more = WaterMargin(kind, piece.shown.Width());
				changed.Include(piece.shown.InsetByCopy(-more, -more * 0.4f));
			}
			// (no shadow while it is held or flung about: it is not where the shadow would say, and it looks best without)
			if (!piece.shown.IsValid() || !Shadows() || !CastsShadow(kind) || fSolid == NULL || piece.held || piece.thrown
				|| piece.flung)
				continue;
			if (kind.walks) {
				// (under its feet, and gone as it goes behind what it walks on; none on water)
				if (kind.gait != kGaitSwim && kind.gait != kGaitJump && piece.sink < 0.35f && piece.track >= 0 && piece.track < fTrackCount) {
					const BPoint feet((piece.shown.left + piece.shown.right) / 2,
						TrackHeight(fTracks[piece.track], piece.along, bounds));
					GroundShadow(piece, kind, feet, piece.shown.Width() + 1, 1 - piece.sink / 0.35f, bounds,
						tanf(piece.tilt));
				}
			} else if (piece.phase == kResting) {
				// (sitting on the wallpaper; on an icon or a window there is no ground for it)
				if (piece.spot == kOnScene) {
					const BPoint feet((piece.shown.left + piece.shown.right) / 2, piece.shown.bottom);
					GroundShadow(piece, kind, feet, (piece.shown.Width() + 1) * 0.8f, 1, bounds);
				}
			} else
				CastShadow(piece, kind, bounds);
			if (piece.shade.IsValid())
				changed.Include(piece.shade);
		}
		ChoosePercher(view, bounds, now);
		Order();
		SendDockBirds(view);
		// the UFOs' beams where they are drawn now, and where they were
		const BRect beamNow = BeamBounds();
		if (fBeamRect.IsValid())
			changed.Include(fBeamRect);
		if (beamNow.IsValid())
			changed.Include(beamNow);
		fBeamRect = beamNow;
		view->Invalidate(&changed);
	}

	// Wallpaper Distort wants the pixels of a patch of the wallpaper: where it is (the view asks the Desktop's window for
	// them, and hands them to DistortGive(); NULL when there are none)
	bool DistortWantsSnapshot(BRect* area) const
	{
		return fDistort.WantsSnapshot(area);
	}

	void DistortGive(BBitmap* pixels)
	{
		fDistort.Give(pixels);
	}

	// A button was pressed on the Desktop where no icon is: with Wallpaper Distort set to begin at a press of that button, a
	// patch begins at the pointer. (Wakes the next frame, which is otherwise a while off while nothing moves.)
	void DistortPress(BPoint where, int32 buttons)
	{
		if (fOptions.distortOn == 0 || fOptions.distortKinds == 0 || fOptions.distortStart == 0)
			return;
		const bool left = buttons == B_PRIMARY_MOUSE_BUTTON, right = buttons == B_SECONDARY_MOUSE_BUTTON;
		if (!(fOptions.distortStart == 1 ? left : fOptions.distortStart == 2 ? right : (left || right)))
			return;
		fDistort.Configure(fOptions.distortKinds, fOptions.distortCount, fOptions.distortSize, fOptions.distortSpeed,
			fOptions.distortStrength, fOptions.distortQuality, fOptions.distortStart);
		fDistort.Press(where);
		fTarget.SendMessage(kSnakeAnimationTick);
	}

	// over the wallpaper, before the icons are drawn
	void Draw(BView* view, BRect update)
	{
		fDistort.Draw(view, update);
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
		for (int i = 0; i < fPieceCount; i++)
			DrawContrail(view, fPieces[fOrder[i]], update);
		for (int i = 0; i < fPieceCount; i++) {
			Piece& piece = fPieces[fOrder[i]];
			if (piece.phase != kFlying || !piece.shown.IsValid() || !update.Intersects(piece.shown))
				continue;
			if (fKinds[piece.kind].walks)
				DrawWalker(view, piece);
			else if (fCoverClouds && fKinds[piece.kind].group == kClouds && fSolid != NULL)
				DrawBehind(view, piece);
			else
				view->DrawBitmap(FlyingPicture(piece), piece.shown.LeftTop());
		}
		for (int i = 0; i < fSplashCount; i++) {
			if (update.Intersects(SplashRect(fSplashes[i])))
				DrawSplash(view, fSplashes[i]);
		}
		if (fBeamRect.IsValid() && update.Intersects(fBeamRect))
			DrawBeams(view);
		view->PopState();
	}

	// after the icons: the birds that are landing, sitting or leaving
	void DrawOver(BView* view, BRect update)
	{
		view->PushState();
		view->SetDrawingMode(B_OP_ALPHA);
		view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		for (int i = 0; i < fPieceCount; i++) {
			Piece& piece = fPieces[i];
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

	// ---- the pointer: a piece can be picked up with the left button, carried, and put down somewhere else
	bool Carrying() const
	{
		return fGrabbed >= 0;
	}

	// picks up what is at `where`, if anything (a cloud only where there is no icon); true when it is
	bool Grab(BView* view, BPoint where, bool overIcon)
	{
		if (fGrabbed >= 0)
			return false;
		for (int i = fPieceCount - 1; i >= 0; i--) {
			Piece& piece = fPieces[fOrder[i]];
			Kind& kind = fKinds[piece.kind];
			if (piece.held || !piece.shown.IsValid() || !piece.shown.Contains(where))
				continue;
			if (piece.phase == kAway || piece.phase == kLanding || piece.phase == kLeaving)
				continue;
			if (piece.phase == kResting && piece.spot != kOnIcon && piece.spot != kOnScene)
				continue;
			if (kind.group == kClouds && overIcon)
				continue;
			const BBitmap* picture = kind.walks ? piece.tilted : piece.phase == kFlying ? FlyingPicture(piece)
				: PerchPicture(piece);
			if (picture == NULL || Opaque(picture, (int)(where.x - piece.shown.left), (int)(where.y - piece.shown.top)) < 40)
				continue;
			PickUp(view, fOrder[i], where);
			return true;
		}
		return false;
	}

	// (`when`: the time the pointer moved, from the message: the view may be busy, and see several moves at once)
	void Carry(BPoint where, bigtime_t when = 0)
	{
		fCursor = where;
		if (when <= 0 || when > system_time())
			when = system_time();
		if (fTrailCount > 0 && when <= fTrailTime[fTrailCount - 1])
			when = fTrailTime[fTrailCount - 1] + 1;
		if (fTrailCount == kTrail) {
			memmove(fTrailPoint, fTrailPoint + 1, sizeof(BPoint) * (kTrail - 1));
			memmove(fTrailTime, fTrailTime + 1, sizeof(bigtime_t) * (kTrail - 1));
			fTrailCount--;
		}
		fTrailPoint[fTrailCount] = where;
		fTrailTime[fTrailCount++] = when;
	}

	// puts down what is carried
	void Drop(BView* view, BPoint where)
	{
		if (fGrabbed < 0)
			return;
		fCursor = where;
		Piece& piece = fPieces[fGrabbed];
		fGrabbed = -1;
		if (!piece.held)
			return;
		const Kind& kind = fKinds[piece.kind];
		if (kind.walks)
			LetGoWalker(piece, kind, view->Bounds());
		else
			LetGoFlyer(piece, kind, view->Bounds());
		piece.held = false;
		fLast = system_time();
		view->Invalidate();
	}

private:
	// how fast the pointer must be going, in places a second, when something is let go for it to be flung
	enum { kFlingSpeed = 300 };
	enum { kMaxKinds = 40, kMaxFrames = 120, kMaxPieces = 200, kLevels = 20, kMostOfAGroup = 40, kCell = 6,
		kBaseOptions = 48, kOptionCount = kBaseOptions + kWalkers * kWalkerFields, kMostIcons = 64, kMostWindows = 96, kFlatLevels = 24, kPoses = 8, kMostPerched = 4 };
	enum { kOther, kBirds, kClouds };
	enum { kFlying, kLanding, kResting, kLeaving, kAway };
	// the manners of flying off
	enum { kRises, kSwoops, kDips, kWeaves, kCircles, kLeaveWays };
	enum { kHidden, kRising, kWalking, kLooking, kSinking, kSleeping, kFlyingOff, kFalling, kDazed };
	enum { kMapEdge = 255 };
	enum { kGaitWalk, kGaitHop, kGaitLeap, kGaitWaddle, kGaitPlay, kGaitSit, kGaitSwim, kGaitFlutter, kGaitJump };
	// (the walkers are creatures 2 to 2 + kWalkers - 1; the last two, the surfers, ride waves on the wallpaper's water)
	enum { kGnome = 13, kNetSurf = 14 };
	// (the flying ones' numbers stay as the scenes have them; BeZilla, a walker added after them, is 20, and the last walker)
	enum { kCardinal = 15, kButterfly, kUfo, kPlane, kPaperPlane, kBeZilla };
	enum { kMostTracks = 48, kMostWalkers = 3 };
	enum { kOnIcon, kOnDock, kOnTab, kOnBorder, kOnScene };
	// the sizes a bird sits at: as on an icon, and smaller for tops farther off
	enum { kRestSizes = 3 };

	// A moving picture: its frames, and for one that comes out of the distance the frames again at each of its sizes.
	struct Kind {
		BBitmap** pictures;		// levels * frameCount of them, the farthest (smallest) level first
		BBitmap** originals;	// a walker's frames as they came, from which its pictures are made when first wanted
		int frameCount;
		int levels;
		bool deep;				// comes out of the distance (or goes into it), on a flight of its own
		bool walks;				// on foot, along the wallpaper's lines
		int creature;
		int gait;
		float width[kFlatLevels];
		float height[kFlatLevels];
		float scale;
		float from;
		float to;
		int group;
		uint8** shades;		// each picture's shape, blurred, for its shadow; made when first wanted
		BBitmap* source[kPoses];	// the bird sitting, sitting looking round, and twice with its wings out
		BBitmap* fine[kPoses];	// ... with finer detail, for when it sits large
		BBitmap* rest[kRestSizes][kPoses];		// ... and at the sizes for sitting there are now
		BBitmap* turned[kRestSizes][kPoses];	// ... mirrored, as first wanted
		bool turns;				// its pictures look to the left: mirrored for one heading right
		BBitmap** mirrors;		// the mirrored ones of `pictures`, as first wanted
		int restHeight[kRestSizes];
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
		float fade;			// 1: wholly seen; less: fading out, or in
		// on its way off
		int manner;
		BPoint goal;
		float swing;
		float leaving;		// how far, 0 to 1
		float lasting;		// how long it takes, or stays away
		int restSize;		// the size it sits at
		uint32 lines;		// of the wallpaper's lines, which were there when it chose one
		// one that walks
		int walk;
		float walkTime;
		float walkStay;
		float sink;			// how much of it is behind the line it walks on, 0 to 1
		float along;		// where on its track, in columns
		float gone;			// how far it has walked, in pictures' heights, for its legs
		int track;
		bool peeking;		// only looks out, and ducks again
		float tilt;			// the slope it stands at, in radians (down to the right: above 0)
		BBitmap* tilted;	// its picture turned to that slope
		BPoint flyFrom;		// a swimmer flying away: where it took off; one dropped: where its feet are
		float heading;		// a plane: the angle it points at, from level, clockwise (smoothed)
		BPoint prevMiddle;	// ... where its middle was a moment ago, to tell its way
		bool aimed;
		BBitmap* turned;	// ... its picture turned to its way, when it is
		bool turnedOn;
		float jump;			// a surfer in the air: how far through its jump, 0 to 1 (0: on the water)
		int jumpKind;		// ... 0: over a wave it met, 1: a flip off the water's end, to turn back
		float nextTrick;	// ... seconds to its next jump on the way
		bool held;			// carried by the pointer
		float cooldown;		// before it reacts to another again
		float hurry;		// how long it is startled and goes fast
		int chasing;		// the piece it runs after, or -1
		int fleeing;		// the piece it runs from, or -1
		float fleeTime;
		BPoint nudge;		// a flyer pushed aside, and how fast it still is
		BPoint nudgeV;
		bool thrown;		// let go with a throw: flying through the air
		bool flung;			// a flyer let go with a fling: it keeps going, slowing, and comes back to its flight
		BPoint velocity;
		float spin;
		bool ufo;			// a UFO hovering over a walker
		bool carrying;		// ... that has taken it up, and flies about with it
		int carrier;		// a walker taken up: the UFO that has it, or -1
		int hoverTarget;
		float beam;			// a walker in a UFO's beam: how far it is lifted, 0 to 1
		BPoint grab;		// where its middle (a flyer: its corner) is from the pointer
		float fallSpeed;
		int bounces;
		BPoint from;
		int fromLevel;
		// a plane's contrail: where it was, and how long ago, newest last
		BPoint trailAt[160];
		float trailAge[160];
		float trailSeed[160];
		int trailCount;
		BPoint trailLast;
		BRect trailRect;
	};

	// (the splashes of BeZilla: the water bubbling before it comes up, and what it leaves when it has gone under)
	enum { kBubbles = 5, kDiveWake = 6 };
	// a splash of a fish jumping: where, how wide, how old, of what kind
	struct Splash {
		float x;
		float y;
		float width;
		float age;
		int kind;
		int dir;			// a surfer's spray: the way it was going (-1, 1): the drops are thrown behind it; 0: all round
	};
	enum { kMostSplashes = 20 };

	// a stretch of the top of something in the wallpaper that can be walked along: the height of its line, in cells, at
	// each column of cells from the first
	struct Track {
		int first;
		int count;
		float* line;
		uint8 beyond[2];	// a stretch of water: what the recognition map has past its left and its right end (kMapEdge: the screen's edge)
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
			"bird_x", "bird_y", "bird_z", "cloud_x", "cloud_y", "cloud_z", "bird_size", "cloud_size", "bird_creature",
			"scene_map", "perch_wallpaper", "shadow_birds", "shadow_clouds", "shadow_dog", "show_dove",
			"show_cardinal", "show_butterfly", "show_ufo", "show_plane", "show_paper_plane", "interact",
			"distort_kinds", "distort_count", "distort_size", "distort_speed", "distort_strength",
			"count_birds", "count_doves", "count_cardinals", "count_butterflies", "count_ufo", "count_plane", "count_paper_plane",
			"distort_on", "distort_quality", "contrails", "distort_start",
			// the walkers', in the order of kShow...
			"show_dog", "dog_count", "dog_size", "dog_speed", "dog_looks", "dog_peeks", "dog_where", "dog_sleeps", "dog_hides",
			"show_hare", "hare_count", "hare_size", "hare_speed", "hare_looks", "hare_peeks", "hare_where", "hare_sleeps", "hare_hides",
			"show_frog", "frog_count", "frog_size", "frog_speed", "frog_looks", "frog_peeks", "frog_where", "frog_sleeps", "frog_hides",
			"show_turtle", "turtle_count", "turtle_size", "turtle_speed", "turtle_looks", "turtle_peeks", "turtle_where",
			"turtle_sleeps", "turtle_hides",
			"show_fetch", "fetch_count", "fetch_size", "fetch_speed", "fetch_looks", "fetch_peeks", "fetch_where",
			"fetch_sleeps", "fetch_hides",
			"show_panda", "panda_count", "panda_size", "panda_speed", "panda_looks", "panda_peeks", "panda_where",
			"panda_sleeps", "panda_hides",
			"show_elephant", "elephant_count", "elephant_size", "elephant_speed", "elephant_looks", "elephant_peeks",
			"elephant_where", "elephant_sleeps", "elephant_hides",
			"show_swan", "swan_count", "swan_size", "swan_speed", "swan_looks", "swan_peeks", "swan_where", "swan_sleeps", "swan_hides",
			"show_duck", "duck_count", "duck_size", "duck_speed", "duck_looks", "duck_peeks", "duck_where", "duck_sleeps", "duck_hides",
			"show_fish", "fish_count", "fish_size", "fish_speed", "fish_looks", "fish_peeks", "fish_where", "fish_sleeps", "fish_hides",
			"show_yeti", "yeti_count", "yeti_size", "yeti_speed", "yeti_looks", "yeti_peeks", "yeti_where", "yeti_sleeps", "yeti_hides",
			"show_gnome", "gnome_count", "gnome_size", "gnome_speed", "gnome_looks", "gnome_peeks", "gnome_where", "gnome_sleeps", "gnome_hides",
			"show_netsurf", "netsurf_count", "netsurf_size", "netsurf_speed", "netsurf_looks", "netsurf_peeks", "netsurf_where", "netsurf_sleeps", "netsurf_hides",
			"show_bezilla", "bezilla_count", "bezilla_size", "bezilla_speed", "bezilla_looks", "bezilla_peeks", "bezilla_where", "bezilla_sleeps", "bezilla_hides" };
		return names[i];
	}

	static int32* OptionValue(Options& options, int i)
	{
		if (i >= kBaseOptions)
			return &options.walker[(i - kBaseOptions) / kWalkerFields][(i - kBaseOptions) % kWalkerFields];
		int32* const values[kBaseOptions] = { &options.showBirds, &options.showClouds, &options.shadows,
			&options.birdCount, &options.cloudCount, &options.birdSpeed, &options.cloudSpeed, &options.shadowStrength,
			&options.perching, &options.perchWindows, &options.perchDock, &options.birdX, &options.birdY, &options.birdZ,
			&options.cloudX, &options.cloudY, &options.cloudZ, &options.birdSize, &options.cloudSize, &options.birdCreature,
			&options.understand, &options.perchScene, &options.shadowBirds, &options.shadowClouds, &options.shadowDog,
			&options.showDove, &options.showCardinal, &options.showButterfly, &options.showUfo, &options.showPlane,
			&options.showPaperPlane, &options.interact, &options.distortKinds, &options.distortCount,
			&options.distortSize, &options.distortSpeed, &options.distortStrength, &options.flyCount[0], &options.flyCount[1],
			&options.flyCount[2], &options.flyCount[3], &options.flyCount[4], &options.flyCount[5], &options.flyCount[6],
			&options.distortOn, &options.distortQuality, &options.contrails, &options.distortStart };
		return values[i];
	}

	// what a cell of a scene map holds (SnakeSceneMap's numbers)
	enum { kMapOther, kMapSky, kMapMountain, kMapBuilding, kMapTree, kMapGround, kMapWater, kMapPerson, kMapKinds };

	static bool HelperPaths(BString& helper, BString& model)
	{
		BPath apps, data;
		if (find_directory(B_SYSTEM_APPS_DIRECTORY, &apps) != B_OK
			|| find_directory(B_SYSTEM_DATA_DIRECTORY, &data) != B_OK)
			return false;
		helper = apps.Path();
		helper << "/SnakeTracker/SnakeSceneMap";
		model = data.Path();
		model << "/SnakeSceneMap/scene.onnx";
		return true;
	}

	// the file in the cache for a picture: its map, or the picture on its way to the helper
	static BString MapFile(uint32 key, const char* kind)
	{
		BPath path;
		if (find_directory(B_USER_CACHE_DIRECTORY, &path) != B_OK || path.Append("snaketracker_scenemaps") != B_OK)
			return BString();
		create_directory(path.Path(), 0755);
		BString file(path.Path());
		char name[32];
		sprintf(name, "/%08x.%s", (unsigned)key, kind);
		file << name;
		return file;
	}

	// forgets the picture waiting for the helper
	void DropWanted()
	{
		if (fMapWanted != 0 && fMapWanted != fMapRunning)
			remove(MapFile(fMapWanted, "picture").String());
		fMapWanted = 0;
	}

	// pictures that a Tracker that ended left on their way to the helper
	static void RemoveLeftPictures()
	{
		const BString example = MapFile(0, "picture");
		BPath path(example.String());
		BPath folder;
		if (path.GetParent(&folder) != B_OK)
			return;
		BDirectory directory(folder.Path());
		BEntry entry;
		while (directory.GetNextEntry(&entry) == B_OK) {
			char name[B_FILE_NAME_LENGTH];
			if (entry.GetName(name) == B_OK && strstr(name, ".picture") != NULL)
				entry.Remove();
		}
	}

	// takes the picture's map from the cache, or notes that it is to be made
	void Understand(const BBitmap& picture)
	{
		const int width = picture.Bounds().IntegerWidth() + 1, height = picture.Bounds().IntegerHeight() + 1;
		uint32 key = 2166136261u;
		for (int32 at = 0; at < picture.BitsLength(); at += 29)
			key = (key ^ ((const uint8*)picture.Bits())[at]) * 16777619u;
		key = (key ^ (uint32)(width * 31 + height)) | 1;
		fMapKey = key;
		if (UseMap(MapFile(key, "map")) || key == fMapFailed || key == fMapRunning)
			return;
		FILE* file = fopen(MapFile(key, "picture").String(), "wb");
		if (file == NULL)
			return;
		const int32 size[2] = { width, height };
		bool written = fwrite("SNPX", 1, 4, file) == 4 && fwrite(size, 4, 2, file) == 2;
		for (int y = 0; y < height && written; y++) {
			written = fwrite((const uint8*)picture.Bits() + y * picture.BytesPerRow(), 4, width, file)
				== (size_t)width;
		}
		if (fclose(file) != 0 || !written) {
			remove(MapFile(key, "picture").String());
			return;
		}
		fMapWanted = key;
		fMapWantedSince = system_time();
	}

	// The map says where the sky is: shadows lie elsewhere. A map with hardly any sky, or none at the top, or nothing
	// but sky, is not trusted to be right, and the guess from the colors stays.
	bool UseMap(const BString& path)
	{
		if (fSolid == NULL || path.Length() == 0)
			return false;
		FILE* file = fopen(path.String(), "rb");
		if (file == NULL)
			return false;
		char magic[4];
		int32 size[2];
		uint8* map = NULL;
		if (fread(magic, 1, 4, file) == 4 && memcmp(magic, "SNM1", 4) == 0 && fread(size, 4, 2, file) == 2
			&& size[0] >= 16 && size[0] <= 1024 && size[1] >= 16 && size[1] <= 1024) {
			map = new uint8[size[0] * size[1]];
			if (fread(map, 1, size[0] * size[1], file) != (size_t)(size[0] * size[1])) {
				delete[] map;
				map = NULL;
			}
		}
		fclose(file);
		if (map == NULL)
			return false;
		int sky = 0, top = 0;
		for (int32 i = 0; i < size[0] * size[1]; i++)
			sky += map[i] == kMapSky;
		for (int32 x = 0; x < size[0]; x++)
			top += map[x] == kMapSky;
		const float share = (float)sky / (size[0] * size[1]);
		const bool trusted = share > 0.05f && share < 0.95f && top > size[0] * 0.3f;
		// (water to float on is there whether or not there is a sky)
		FindWater(map, size[0], size[1]);
		ResetWalkers();
		if (trusted) {
			for (int row = 0; row < fRows; row++) {
				for (int column = 0; column < fColumns; column++) {
					const int x = (int)((column + 0.5f) * size[0] / fColumns);
					const int y = (int)((row + 0.5f) * size[1] / fRows);
					fSolid[row * fColumns + column] = map[y * size[0] + x] == kMapSky ? 0 : 255;
				}
			}
		}
		fCoverClouds = trusted;
		if (trusted) {
			FindTracks();
			// (the edges of the ground too, such as a cliff's or a beach's, where there is no sky behind them)
			uint8* ground = new uint8[fRows * fColumns];
			for (int row = 0; row < fRows; row++) {
				for (int column = 0; column < fColumns; column++) {
					const int x = (int)((column + 0.5f) * size[0] / fColumns);
					const int y = (int)((row + 0.5f) * size[1] / fRows);
					ground[row * fColumns + column] = map[y * size[0] + x] == kMapGround ? 255 : 0;
				}
			}
			AddTracks(ground);
			delete[] ground;
		}
		delete[] map;
		return true;
	}

	// Starts the helper for a picture that has stayed (a changing Desktop picture is let settle first), and takes its map
	// when it is done.
	void WatchHelper(bigtime_t now)
	{
		if (now - fHelperLooked < 500000)
			return;
		fHelperLooked = now;
		if (fHelper >= 0) {
			status_t result;
			thread_info helperInfo;
			if (get_thread_info(fHelper, &helperInfo) == B_OK)
				return;		// still at work
			wait_for_thread(fHelper, &result);
			fHelper = -1;
			remove(MapFile(fMapRunning, "picture").String());
			if (!BEntry(MapFile(fMapRunning, "map").String()).Exists())
				fMapFailed = fMapRunning;		// (not tried again and again)
			else if (fMapRunning == fMapKey && fOptions.understand != 0)
				UseMap(MapFile(fMapRunning, "map"));
			fMapRunning = 0;
		}
		if (fMapWanted == 0 || now - fMapWantedSince < 4000000 || fOptions.understand == 0)
			return;
		BString helper, model;
		if (!HelperPaths(helper, model))
			return;
		const BString picture = MapFile(fMapWanted, "picture"), map = MapFile(fMapWanted, "map");
		const char* arguments[4] = { helper.String(), picture.String(), map.String(), NULL };
		const thread_id thread = load_image(3, arguments, (const char**)environ);
		if (thread >= 0 && resume_thread(thread) == B_OK) {
			fHelper = thread;
			fMapRunning = fMapWanted;
		} else {
			fMapFailed = fMapWanted;
			remove(picture.String());
		}
		fMapWanted = 0;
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

	BBitmap* Flying(Piece& piece)
	{
		return Faded(piece, Wings(piece));
	}

	// the picture to draw: turned to the way a plane flies, when it is
	BBitmap* FlyingPicture(Piece& piece)
	{
		return piece.turnedOn && piece.turned != NULL ? piece.turned : Flying(piece);
	}

	// A plane points the way it flies: the angle of its way is taken from where its middle was a moment ago (an angle a plane
	// can fly at: never more than 55 degrees up or down), eased towards, and its picture turned to it, about its middle.
	void AimFlyer(Piece& piece, const Kind& kind, float passed)
	{
		piece.turnedOn = false;
		if (piece.phase != kFlying || piece.held || !piece.shown.IsValid()) {
			piece.aimed = false;
			return;
		}
		const BPoint middle = Middle(piece.shown);
		const float dx = middle.x - piece.prevMiddle.x, dy = middle.y - piece.prevMiddle.y;
		const bool known = piece.aimed && hypotf(dx, dy) < 200;
		piece.prevMiddle = middle;
		piece.aimed = true;
		if (known && hypotf(dx, dy) > 0.3f) {
			// (the nose is on the side it heads to, mirrored or not: the angle is of the way, from level)
			const float nose = kind.turns ? (piece.right ? 1.0f : -1.0f) : 1.0f;
			const float way = max_c(-0.96f, min_c(0.96f, atan2f(dy, fabsf(dx))));
			piece.heading += (nose * way - piece.heading) * min_c(1.0f, passed * 4.0f);
		} else if (!known)
			piece.heading = 0;
		if (fabsf(piece.heading) < 0.03f)
			return;
		BBitmap* source = Flying(piece);
		if (source == NULL)
			return;
		const int w = source->Bounds().IntegerWidth() + 1, h = source->Bounds().IntegerHeight() + 1;
		const float c = cosf(piece.heading), n = sinf(piece.heading);
		const int outW = (int)ceilf(fabsf(w * c) + fabsf(h * n)) + 2, outH = (int)ceilf(fabsf(w * n) + fabsf(h * c)) + 2;
		if (piece.turned == NULL || piece.turned->Bounds().IntegerWidth() + 1 != outW
			|| piece.turned->Bounds().IntegerHeight() + 1 != outH) {
			delete piece.turned;
			piece.turned = new BBitmap(BRect(0, 0, outW - 1, outH - 1), B_RGBA32);
			if (piece.turned->InitCheck() != B_OK) {
				delete piece.turned;
				piece.turned = NULL;
				return;
			}
		}
		const uint8* in = (const uint8*)source->Bits();
		const int inRow = source->BytesPerRow();
		for (int y = 0; y < outH; y++) {
			uint8* out = (uint8*)piece.turned->Bits() + y * piece.turned->BytesPerRow();
			const float oy = y + 0.5f - outH / 2.0f;
			for (int x = 0; x < outW; x++, out += 4) {
				const float ox = x + 0.5f - outW / 2.0f;
				const float u = ox * c + oy * n + w / 2.0f - 0.5f, v = -ox * n + oy * c + h / 2.0f - 0.5f;
				out[0] = out[1] = out[2] = out[3] = 0;
				if (u < -0.5f || v < -0.5f || u > w - 0.5f || v > h - 0.5f)
					continue;
				const int u0 = (int)floorf(u), v0 = (int)floorf(v);
				const float fu = u - u0, fv = v - v0;
				float sum[4] = { 0, 0, 0, 0 };
				for (int j = 0; j < 2; j++) {
					for (int i = 0; i < 2; i++) {
						const int px = u0 + i, py = v0 + j;
						if (px < 0 || py < 0 || px >= w || py >= h)
							continue;
						const uint8* p = in + py * inRow + px * 4;
						const float weight = (i != 0 ? fu : 1 - fu) * (j != 0 ? fv : 1 - fv), alpha = p[3] / 255.0f;
						sum[0] += p[0] * alpha * weight;
						sum[1] += p[1] * alpha * weight;
						sum[2] += p[2] * alpha * weight;
						sum[3] += alpha * weight;
					}
				}
				if (sum[3] > 0.003f) {
					out[0] = (uint8)min_c(255.0f, sum[0] / sum[3] + 0.5f);
					out[1] = (uint8)min_c(255.0f, sum[1] / sum[3] + 0.5f);
					out[2] = (uint8)min_c(255.0f, sum[2] / sum[3] + 0.5f);
					out[3] = (uint8)min_c(255.0f, sum[3] * 255.0f + 0.5f);
				}
			}
		}
		const float left = floorf(middle.x - outW / 2.0f), top = floorf(middle.y - outH / 2.0f);
		piece.shown.Set(left, top, left + outW - 1, top + outH - 1);
		piece.turnedOn = true;
	}

	BBitmap* Wings(const Piece& piece)
	{
		Kind& kind = fKinds[piece.kind];
		const int index = piece.level * kind.frameCount + piece.frame % kind.frameCount;
		if (kind.turns && piece.right)
			return Mirrored(kind.pictures[index], kind.mirrors[index]);
		return kind.pictures[index];
	}

	// a walking creature's place in the walkers' choices
	static int WalkerIndex(int creature)
	{
		return creature == kBeZilla ? kWalkers - 1 : max_c(0, min_c(creature - 2, kWalkers - 2));
	}

	static bool Monster(const Kind& kind)
	{
		return kind.creature == kBeZilla;
	}

	// a walking creature's choices
	const int32* Mine(const Kind& kind) const
	{
		return fOptions.walker[WalkerIndex(kind.creature)];
	}

	bool Shadows() const
	{
		return (fOptions.shadowBirds > 0 || fOptions.shadowClouds > 0 || fOptions.shadowDog > 0)
			&& fOptions.shadowStrength > 0;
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
		// (creatures not chosen are not loaded)
		return kind.group != kClouds || fOptions.showClouds != 0;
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

	bool CastsShadow(const Kind& kind) const
	{
		// (an aircraft flies high: a soft dark patch of its own on the wallpaper looks like a cloud, most of all at the top)
		if (AirCraft(kind))
			return false;
		return (kind.walks ? fOptions.shadowDog : kind.group == kClouds ? fOptions.shadowClouds
			: fOptions.shadowBirds) > 0;
	}

	float Darkness() const
	{
		return (0.12f + 0.0055f * fOptions.shadowStrength) * min_c(1.0f, fOptions.shadowStrength / 15.0f);
	}

	// a piece's picture for its shadow, as large as needed
	bool RoomForShadow(Piece& piece, const Kind& kind, int width, int height)
	{
		if (piece.shadow != NULL && piece.shadow->Bounds().IntegerWidth() + 1 >= width
			&& piece.shadow->Bounds().IntegerHeight() + 1 >= height)
			return true;
		const int most = max_c(width, (int)kind.width[kind.levels - 1]);
		const int tallest = max_c(height, (int)kind.height[kind.levels - 1]);
		delete piece.shadow;
		piece.shadow = new BBitmap(BRect(0, 0, most - 1, tallest - 1), B_RGBA32);
		if (piece.shadow->InitCheck() != B_OK) {
			delete piece.shadow;
			piece.shadow = NULL;
		}
		return piece.shadow != NULL;
	}

	// the shadow under one standing at `feet`: a soft oval on the ground, as wide as its body
	void GroundShadow(Piece& piece, const Kind& kind, BPoint feet, float across, float strength, BRect bounds,
		float slope = 0)
	{
		const int width = max_c(6, (int)(across * 0.9f)), oval = max_c(4, width / 5);
		// (along a slope it leans with the ground)
		const int lean = (int)(fabsf(slope) * width);
		const int height = oval + lean;
		const float aside = (feet.x - bounds.left < fSunX ? -1 : 1) * width * 0.12f;
		const float left = (int)(feet.x - width / 2 + aside), top = (int)(feet.y - oval * 0.4f - lean / 2.0f);
		const BRect place(left, top, left + width - 1, top + height - 1);
		if (!RoomForShadow(piece, kind, width, height))
			return;
		const float darkness = min_c(1.0f, Darkness() * 1.5f) * strength * 255;
		bool any = false;
		for (int y = 0; y < height; y++) {
			uint8* out = (uint8*)piece.shadow->Bits() + y * piece.shadow->BytesPerRow();
			for (int x = 0; x < width; x++, out += 4) {
				const float dx = (x + 0.5f) / width * 2 - 1;
				const float dy = (y + 0.5f - lean / 2.0f - slope * dx * width / 2) / oval * 2 - 1;
				const float within = max_c(0.0f, 1 - (dx * dx + dy * dy));
				// (the line it stands on is where the ground begins: a little above it counts too)
				const float solid = Solid(place.left + x - bounds.left,
					max_c(place.top + y, feet.y + slope * dx * width / 2 + 3) - bounds.top);
				out[0] = 40;
				out[1] = 24;
				out[2] = 18;
				out[3] = (uint8)(darkness * min_c(1.0f, within * 1.6f) * solid);
				any |= out[3] > 0;
			}
		}
		if (any)
			piece.shade = place;
	}

	// the shadow of a piece as it is now, where there is something below and beside it to take it
	void CastShadow(Piece& piece, const Kind& kind, BRect bounds)
	{
		// (a piece that fades in or out, as the clouds do at the ends of their flight, casts as faint a shadow: else the shadow alone is
		// seen, a dark patch with nothing over it)
		if (piece.fade < 0.05f)
			return;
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
		// (a scene's frames may differ in size: one that does not match the piece casts none, as does one sitting)
		if (kind.pictures[index]->Bounds().IntegerWidth() + 1 != (int)width
			|| kind.pictures[index]->Bounds().IntegerHeight() + 1 != (int)height)
			return;
		if (kind.shades[index] == NULL)
			kind.shades[index] = Blurred(kind.pictures[index]);
		if (!RoomForShadow(piece, kind, (int)width, (int)height))
			return;
		const float darkness = Darkness() * min_c(1.0f, piece.fade);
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
		if (kind.gait == kGaitFlutter) {
			// (up and down and from side to side, never straight)
			const float at = piece.age * 7 + piece.number * 2.1f;
			piece.shown.OffsetBy((int)(sinf(at * 0.43f) * width * 0.35f), (int)(sinf(at) * height * 0.3f));
		}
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

	bool Flyers() const
	{
		return fOptions.showBirds != 0 || fOptions.showDove != 0 || fOptions.showCardinal != 0
			|| fOptions.showButterfly != 0 || fOptions.showUfo != 0 || fOptions.showPlane != 0
			|| fOptions.showPaperPlane != 0;
	}

	bool WantsCreature(int creature) const
	{
		if ((creature >= 2 && creature < 1 + kWalkers) || creature == kBeZilla)
			return fOptions.walker[WalkerIndex(creature)][kShow] != 0;
		return (creature == 0 ? fOptions.showBirds : creature == 1 ? fOptions.showDove
			: creature == kCardinal ? fOptions.showCardinal : creature == kButterfly ? fOptions.showButterfly
			: creature == kUfo ? fOptions.showUfo : creature == kPlane ? fOptions.showPlane
			: creature == kPaperPlane ? fOptions.showPaperPlane : 0) != 0;
	}

	int Perched() const
	{
		int count = 0;
		for (int i = 0; i < fPieceCount; i++)
			count += fPieces[i].phase != kFlying && fPieces[i].phase != kAway;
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

	bool ReadyToRest(Kind& kind, int size)
	{
		static const float share[kRestSizes] = { 1.0f, 0.7f, 0.48f };
		const int height = max_c(14, (int)(RestHeight() * share[size]));
		if (kind.restHeight[size] != height) {
			for (int i = 0; i < kPoses; i++) {
				delete kind.rest[size][i];
				kind.rest[size][i] = NULL;
				delete kind.turned[size][i];
				kind.turned[size][i] = NULL;
				if (kind.source[i] == NULL || kind.source[0] == NULL)
					continue;
				// (all at the scale of the first: those with raised wings are higher)
				const float scale = height / (kind.source[0]->Bounds().Height() + 1);
				const int w = max_c(8, (int)((kind.source[i]->Bounds().Width() + 1) * scale));
				const int h = max_c(8, (int)((kind.source[i]->Bounds().Height() + 1) * scale));
				kind.rest[size][i] = Scaled(kind.source[i], w, h, 1.0f);
				Detail(kind.rest[size][i], kind.fine[i], w, h, 1.0f, scale);
			}
			kind.restHeight[size] = height;
		}
		return kind.rest[size][0] != NULL;
	}

	// where a bird's feet go on a top in the wallpaper, and whether it would be seen there: on the screen, and under no
	// window
	bool SceneFeet(int index, float along, const BBitmap* picture, BRect bounds, BPoint& feet) const
	{
		if (index < 0 || index >= fTrackCount)
			return false;
		const Track& track = fTracks[index];
		feet.Set((int)(bounds.left + (track.first + along + 0.5f) * kCell), (int)TrackHeight(track, along, bounds));
		const BRect bird = Standing(picture, feet);
		if (!bounds.Contains(bird))
			return false;
		for (int i = 0; i < fWindowCount; i++) {
			if (fWindows[i].body.Intersects(bird) || (fWindows[i].tab.IsValid() && fWindows[i].tab.Intersects(bird)))
				return false;
		}
		return true;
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
		const BBitmap* sitting = kind.rest[piece.restSize][0];
		if (sitting == NULL)
			return false;
		if (piece.spot == kOnScene) {
			return fOptions.perchScene != 0 && piece.lines == fLines
				&& SceneFeet(piece.track, piece.anchor, sitting, bounds, feet);
		}
		if (piece.spot == kOnTab || piece.spot == kOnBorder) {
			const OpenWindow* window = fOptions.perchWindows != 0 ? WindowSeen(piece.window) : NULL;
			return window != NULL && window->perch
				&& WindowFeet(*window, piece.spot, piece.anchor, sitting, bounds, feet);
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
		const float shift = (sitting->Bounds().Width() + 1) * 0.4f;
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
		if (now < fNextPerch || !Flyers())
			return;
		fNextPerch = now + 1000000;
		int birds = 0;
		for (int i = 0; i < fPieceCount; i++)
			birds += fKinds[fPieces[i].kind].source[0] != NULL;
		if (Perched() >= min_c((int)kMostPerched, (birds + 1) / 2))
			return;

		// a kind of place, among those there are
		float weight[4] = { fOptions.perching != 0 && fIconCount > 0 ? 0.4f : 0,
			fOptions.perchDock != 0 && fDockCount > 0 ? 0.25f : 0, 0,
			fOptions.perchScene != 0 && fTrackCount > 0 ? 0.4f : 0 };
		for (int i = 0; i < fWindowCount && fOptions.perchWindows != 0; i++) {
			if (fWindows[i].perch)
				weight[2] = 0.35f;
		}
		const float total = weight[0] + weight[1] + weight[2] + weight[3];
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
		const int wanted = pick < weight[0] ? 0 : pick < weight[0] + weight[1] ? 1
			: pick < weight[0] + weight[1] + weight[2] ? 2 : 3;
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

		int track = -1;
		float along = 0;
		int size = 0;
		if (spot < 0 && wanted == 3) {
			// a top, the longer the likelier, but not by much: a hat or a rock is worth sitting on too
			float all = 0;
			for (int i = 0; i < fTrackCount; i++)
				all += sqrtf(fTracks[i].count);
			for (int tries = 0; tries < 12 && spot < 0; tries++) {
				float at = Dice() * all;
				int i = 0;
				while (i + 1 < fTrackCount && at >= sqrtf(fTracks[i].count))
					at -= sqrtf(fTracks[i++].count);
				const float where = fTracks[i].count * (0.1f + 0.8f * Dice());
				const float down = (TrackHeight(fTracks[i], where, bounds) - bounds.top) / (bounds.Height() + 1);
				size = down < 0.45f ? 2 : down < 0.7f ? 1 : 0;
				const float x = bounds.left + (fTracks[i].first + where + 0.5f) * kCell;
				const float y = TrackHeight(fTracks[i], where, bounds);
				bool taken = false;
				for (int k = 0; k < fPieceCount; k++) {
					const Piece& other = fPieces[k];
					taken |= (other.phase == kLanding || other.phase == kResting) && other.spot == kOnScene
						&& other.shown.IsValid() && fabsf(Middle(other.shown).x - x) < RestHeight()
						&& fabsf(other.shown.bottom - y) < RestHeight();
				}
				if (!taken) {
					spot = kOnScene;
					track = i;
					along = where;
					icon.Set(x, y, x, y);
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
			if (piece.phase != kFlying || piece.held || !kind.deep || kind.source[0] == NULL || !piece.shown.IsValid()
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
		if (spot != kOnScene)
			size = 0;
		if (!ReadyToRest(kind, size))
			return;
		if (spot == kOnScene) {
			BPoint feet;
			if (!SceneFeet(track, along, kind.rest[size][0], bounds, feet))
				return;
		}

		float anchor = 0;
		int32 token = -1;
		if (spot < 0) {
			// a free stretch of some window's top
			const float width = kind.rest[0][0]->Bounds().Width() + 1;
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
				if (!WindowFeet(window, where, along, kind.rest[0][0], bounds, feet))
					continue;
				bool taken = false;
				for (int i = 0; i < fPieceCount; i++) {
					const Piece& other = fPieces[i];
					if ((other.phase == kLanding || other.phase == kResting) && other.window == window.token
						&& (other.spot == kOnTab || other.spot == kOnBorder)) {
						BPoint there;
						taken |= WindowFeet(window, other.spot, other.anchor, kind.rest[0][0], bounds, there)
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
		piece.anchor = spot == kOnScene ? along : anchor;
		piece.restSize = size;
		piece.track = track;
		piece.lines = fLines;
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

	BBitmap* PerchPicture(Piece& piece)
	{
		Kind& kind = fKinds[piece.kind];
		if (piece.phase != kResting)
			return Flying(piece);
		BBitmap** sitting = kind.rest[piece.restSize];
		const int pose = sitting[piece.pose] != NULL ? piece.pose : 0;
		if (kind.turns && piece.right)
			return Mirrored(sitting[pose], kind.turned[piece.restSize][pose]);
		return sitting[pose];
	}

	// what a sitting bird does just now, a new thing every second and a half or so: it sits, turns to look round, looks
	// up or down, or sings (some of them do), its beak opening and closing
	static int SittingPose(const Piece& piece, BBitmap* const* sitting)
	{
		const float time = piece.phaseTime + piece.number * 1.3f;
		const int slot = (int)(time / 1.6f);
		const float v = (slot * 0.7548776f + piece.number * 0.5698402f + piece.flights * 0.381966f);
		const float chance = v - (int)v;
		const bool singer = (piece.number + piece.flights) % 3 != 1;
		int pose = chance < 0.38f ? 0 : chance < 0.5f ? 1 : chance < 0.64f ? 4 : chance < 0.76f ? 5 : 0;
		if (chance >= 0.76f && singer) {
			// (a phrase: some notes level, some with its head up)
			const bool up = slot % 2 == 0;
			const bool open = fmodf(time, 0.42f) < 0.26f;
			pose = open ? (up ? 7 : 6) : (up ? 4 : 0);
		}
		return sitting[pose] != NULL ? pose : 0;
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
		BBitmap* const* sitting = kind.rest[piece.restSize];
		const int landing = LevelFor(kind, sitting[0] != NULL ? (sitting[0]->Bounds().Width() + 1) * 1.9f : 64);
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
			piece.pose = SittingPose(piece, sitting);
			if (piece.scooting) {
				piece.scoot += passed;
				if (piece.scoot >= 1.1f) {
					piece.side = piece.sideTo;
					piece.scooting = false;
				} else if (piece.scoot > 0) {
					// up and across, beating its wings
					hop = sinf(M_PI * piece.scoot / 1.1f) * kind.restHeight[piece.restSize] * 0.28f;
					const int flap = (piece.frame / 2) % 2 == 0 ? 2 : 3;
					if (sitting[flap] != NULL)
						piece.pose = flap;
				}
				Target(piece, kind, bounds, feet);
			}
			feet.y -= hop;
			piece.shown = Standing(sitting[piece.pose] != NULL ? sitting[piece.pose] : sitting[0], feet);
			if (piece.phaseTime > piece.stay) {
				piece.from = BPoint(feet.x, feet.y - lift);
				piece.fromLevel = landing;
				piece.scooting = false;
				Rejoin(piece, kind, bounds);
			}
		}
		if (piece.phase == kLeaving)
			FlyOff(piece, kind, bounds, step, beats);
	}

	// leaves a place: off to a spot in the distance, a different one each time, in one of several manners
	void Rejoin(Piece& piece, const Kind& kind, BRect bounds)
	{
		piece.flights++;
		piece.phase = kLeaving;
		piece.phaseTime = 0;
		piece.leaving = 0;
		piece.manner = (int)(Dice() * kLeaveWays) % kLeaveWays;
		// somewhere high in the view, well off to one side or the other, or nearly straight away
		const float side = Dice() < 0.5f ? -1.0f : 1.0f;
		float x = piece.from.x - bounds.left + side * bounds.Width() * (0.05f + 0.55f * Dice());
		if (x < bounds.Width() * 0.04f || x > bounds.Width() * 0.96f)
			x = bounds.Width() * (0.04f + 0.92f * Dice());
		const float highest = bounds.Height() * 0.04f;
		const float lowest = max_c(highest + 10, min_c(bounds.Height() * 0.55f, piece.from.y - bounds.top - 60));
		piece.goal.Set(bounds.left + x, bounds.top + highest + (lowest - highest) * Dice());
		piece.swing = (Dice() < 0.5f ? -1.0f : 1.0f) * (0.7f + 0.6f * Dice());
		piece.lasting = 3.6f + 2.4f * Dice();
	}

	// on its way off: smaller and smaller, and at last fading away
	void FlyOff(Piece& piece, const Kind& kind, BRect bounds, float step, int beats)
	{
		piece.leaving += step / piece.lasting;
		const float part = min_c(1.0f, piece.leaving);
		// (as something going straight away from one: its size falls fast at first, and it seems to slow as it gets far)
		const float near = kind.width[piece.fromLevel], far = kind.width[0] * 0.8f;
		const float going = part * part * (3 - 2 * part) * 0.4f + part * 0.6f;
		const float width = near * far / (far + (near - far) * going);
		const float way = near > far + 1 ? (near - width) / (near - far) : going;
		const float eased = going * 0.45f + way * 0.55f;
		const BPoint from = piece.from, goal = piece.goal;
		const float apart = hypotf(goal.x - from.x, goal.y - from.y);
		BPoint pull((from.x + goal.x) / 2, min_c(from.y, goal.y) - 90);
		if (piece.manner == kRises)
			pull.Set(from.x, goal.y - 60);			// up first, then across
		else if (piece.manner == kSwoops)
			pull.Set(from.x - (goal.x - from.x) * 0.8f * fabsf(piece.swing), (from.y + goal.y) / 2);	// out the other way
		else if (piece.manner == kDips)
			pull.Set(from.x + (goal.x - from.x) * 0.35f, from.y + 150);	// down off its place, and up again
		BPoint at = Curve(from, pull, goal, eased);
		// (what it does besides, dying away as it gets far)
		const float sway = sinf(M_PI * min_c(1.0f, eased * 1.1f)) * (1 - eased * 0.6f);
		if (piece.manner == kWeaves) {
			at.x += sinf(eased * 4.0f * M_PI) * apart * 0.12f * sway * piece.swing;
		} else if (piece.manner == kCircles) {
			const float turn = eased * 3.0f * M_PI, round = min_c(190.0f, apart * 0.3f) * sway;
			at.x += sinf(turn) * round * piece.swing;
			at.y += (cosf(turn) - 1) * round * 0.5f;
		}
		piece.frame += part < 0.3f ? beats : 0;		// (quicker wingbeats to get away)
		const float last = (at.x - Middle(piece.shown).x);
		if (fabsf(last) > 2)
			piece.right = last > 0;
		piece.size = 0.001f + kind.from * width / max_c(1.0f, far);
		Place(piece, kind, at, LevelFor(kind, width));
		piece.fade = part < 0.72f ? 1.0f : max_c(0.0f, (1 - part) / 0.28f);
		if (part >= 1) {
			// gone: for a while
			piece.phase = kAway;
			piece.shown = BRect();
			piece.phaseTime = 0;
			piece.lasting = 3 + 6 * Dice();
		}
	}

	// the picture of one that is fading, made in a bitmap of its own
	BBitmap* Faded(Piece& piece, BBitmap* picture)
	{
		if (picture == NULL || piece.fade >= 0.99f)
			return picture;
		if (piece.tilted == NULL || piece.tilted->Bounds() != picture->Bounds()) {
			delete piece.tilted;
			piece.tilted = new BBitmap(picture->Bounds(), B_RGBA32);
			if (piece.tilted->InitCheck() != B_OK) {
				delete piece.tilted;
				piece.tilted = NULL;
				return picture;
			}
		}
		memcpy(piece.tilted->Bits(), picture->Bits(), min_c(piece.tilted->BitsLength(), picture->BitsLength()));
		uint8* bits = (uint8*)piece.tilted->Bits();
		const int share = (int)(max_c(0.0f, piece.fade) * 256);
		for (int32 i = 3; i < piece.tilted->BitsLength(); i += 4)
			bits[i] = (uint8)((bits[i] * share) >> 8);
		return piece.tilted;
	}

	// asks hDesktop where its dock's icons are
	void AskDock(BView* view, bigtime_t now)
	{
		if (now - fDockHeard > 2000000) {
			fDockCount = 0;		// (no answer: hDesktop has quit, or knows nothing of this)
			fDockWindow = BRect();
		}
		bool there = false;
		for (int i = 0; i < fPieceCount; i++)
			there |= fPieces[i].phase != kFlying && fPieces[i].spot == kOnDock;
		// (the walkers want to know where the dock window is, if the birds do not)
		if ((fOptions.perchDock == 0 && !fWalkers) || now - fDockAsked < (there ? 250000 : 1000000))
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
			Piece& piece = fPieces[i];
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
		if (fOptions.perchWindows == 0 && fOptions.perchScene == 0) {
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

	// those on foot or afloat start anew
	void ResetWalkers()
	{
		for (int i = 0; i < fPieceCount; i++) {
			if (fKinds[fPieces[i].kind].walks) {
				fPieces[i].walk = kHidden;
				fPieces[i].walkTime = 0;
				fPieces[i].walkStay = 1 + 2 * Dice();
				fPieces[i].track = -1;
				fPieces[i].shown = BRect();
			}
		}
	}

	// what the map says in a cell of the screen's grid, a row down
	uint8 MapAt(const uint8* map, int width, int height, int column, int row) const
	{
		const int x = (int)((column + 0.5f) * width / fColumns), y = (int)((row + 0.5f) * height / fRows);
		return map[min_c(y, height - 1) * width + min_c(x, width - 1)];
	}

	// Lines to float along: every few rows of the screen's cells, the stretches of water (with more of it just below)
	// long enough to swim on.
	void FindWater(const uint8* map, int width, int height)
	{
		for (int i = 0; i < fWaterCount; i++)
			delete[] fWaters[i].line;
		fWaterCount = 0;
		for (int row = 4; row < fRows - 2 && fWaterCount < kMostTracks; row += 5) {
			int start = -1;
			for (int column = 0; column <= fColumns; column++) {
				bool water = false;
				if (column < fColumns) {
					const int x = (int)((column + 0.5f) * width / fColumns);
					const int y = (int)((row + 0.5f) * height / fRows), under = (int)((row + 2.5f) * height / fRows);
					water = map[y * width + x] == kMapWater && map[min_c(under, height - 1) * width + x] == kMapWater;
				}
				if (water && start < 0)
					start = column;
				if (!water && start >= 0) {
					if (column - start >= fColumns / 16 && fWaterCount < kMostTracks) {
						Track& track = fWaters[fWaterCount++];
						track.first = start;
						track.count = column - start;
						track.beyond[0] = start > 0 ? MapAt(map, width, height, start - 1, row) : (uint8)kMapEdge;
						track.beyond[1] = column < fColumns ? MapAt(map, width, height, column, row) : (uint8)kMapEdge;
						track.line = new float[track.count];
						for (int i = 0; i < track.count; i++)
							track.line[i] = row;
					}
					start = -1;
				}
			}
		}
	}

	// the lines a walker may go along: the tops, or the water
	const Track* Ways(const Kind& kind, int& count) const
	{
		const bool swims = kind.gait == kGaitSwim || kind.gait == kGaitJump;
		count = swims ? fWaterCount : fTrackCount;
		return swims ? fWaters : fTracks;
	}

	// The tops of what is not sky: wherever, going down a column, a few cells of sky end. Neighboring columns' tops at
	// nearly the same height make a track; long enough ones are kept, smoothed.
	void FindTracks()
	{
		for (int i = 0; i < fTrackCount; i++)
			delete[] fTracks[i].line;
		fTrackCount = 0;
		fLines++;
		ResetWalkers();
		if (fSolid == NULL)
			return;
		AddTracks(fSolid);
	}

	// the lines along the tops of what `solid` (a cell each, 255 for what is solid) holds, added to those there are
	void AddTracks(const uint8* solid)
	{
		struct Run {
			int first;
			int last;
			int row;
			float* line;
		};
		const int most = fColumns;
		Run* runs = new Run[most];
		int count = 0;
		for (int column = 0; column < fColumns; column++) {
			for (int row = max_c(3, (int)(fRows * 0.1f)); row < fRows - 2; row++) {
				if (solid[row * fColumns + column] < 128 || solid[(row - 1) * fColumns + column] >= 128
					|| solid[(row - 2) * fColumns + column] >= 128 || solid[(row - 3) * fColumns + column] >= 128)
					continue;
				int best = -1;
				for (int i = 0; i < count; i++) {
					if (runs[i].last == column - 1 && abs(runs[i].row - row) <= 2
						&& (best < 0 || abs(runs[i].row - row) < abs(runs[best].row - row)))
						best = i;
				}
				if (best < 0) {
					// (a run that ended and was short makes room)
					for (int i = 0; i < count && best < 0 && count == most; i++) {
						if (runs[i].last < column - 1 && runs[i].last - runs[i].first < fColumns / 8) {
							delete[] runs[i].line;
							runs[i] = runs[--count];
							best = -2;
						}
					}
					if (count == most)
						continue;
					best = count++;
					runs[best].first = column;
					runs[best].line = new float[fColumns];
				}
				runs[best].last = column;
				runs[best].row = row;
				runs[best].line[column - runs[best].first] = row;
			}
		}
		// the longest first
		while (fTrackCount < kMostTracks) {
			int longest = -1;
			for (int i = 0; i < count; i++) {
				if (runs[i].line != NULL && (longest < 0
						|| runs[i].last - runs[i].first > runs[longest].last - runs[longest].first))
					longest = i;
			}
			if (longest < 0 || runs[longest].last - runs[longest].first + 1 < 5)
				break;
			Track& track = fTracks[fTrackCount++];
			track.first = runs[longest].first;
			track.count = runs[longest].last - runs[longest].first + 1;
			track.line = new float[track.count];
			for (int i = 0; i < track.count; i++) {
				float sum = 0;
				int number = 0;
				for (int k = max_c(0, i - 3); k <= min_c(track.count - 1, i + 3); k++, number++)
					sum += runs[longest].line[k];
				track.line[i] = sum / number;
			}
			delete[] runs[longest].line;
			runs[longest].line = NULL;
		}
		for (int i = 0; i < count; i++)
			delete[] runs[i].line;
		delete[] runs;
	}

	// whether a place is under hDesktop's dock window, which without a compositor covers what is behind it: a walker's feet
	// there would be out of sight
	bool Covered(float x, float y) const
	{
		return fDockWindow.IsValid() && x >= fDockWindow.left && x <= fDockWindow.right && y >= fDockWindow.top - 2
			&& y <= fDockWindow.bottom + 2;
	}

	// the height of a track's line at a place along it, in the view's places (beyond its ends: as at the ends)
	float TrackHeight(const Track& track, float along, BRect bounds) const
	{
		const float at = max_c(0.0f, min_c(track.count - 1.0f, along));
		const int i = (int)at, next = min_c(i + 1, track.count - 1);
		return bounds.top + (track.line[i] + (track.line[next] - track.line[i]) * (at - i)) * kCell + 2;
	}

	// whether a line is in the part of the screen a walker is asked to keep to: far (higher up) or near (low down)
	bool Wanted(const Track& track, int where) const
	{
		const float down = track.line[track.count / 2] / fRows;
		return where == 1 ? down < 0.6f : down >= 0.6f;
	}

	// how high a walker is at a height on the screen: small far up, large far down
	float WalkerHeight(float y, BRect bounds, int size) const
	{
		const float down = max_c(0.0f, min_c(1.0f, ((y - bounds.top) / (bounds.Height() + 1) - 0.25f) / 0.65f));
		return (36 + 96 * down) * size / 100.0f * max_c(0.6f, bounds.Height() / 1080);
	}

	// how high off the ground a hopping one is, `at` of the way through a hop (0 to 1), and how fast it moves then,
	// against its mean
	static float Hop(int gait, float at, float& pace)
	{
		const float from = gait == kGaitHop ? 0.12f : 0.1f, to = gait == kGaitHop ? 0.75f : 0.5f;
		if (at < from || at > to) {
			pace = 0;
			return 0;
		}
		pace = 1 / (to - from);
		return sinf(M_PI * (at - from) / (to - from)) * (gait == kGaitHop ? 0.3f : 0.75f);
	}

	void Walk(Piece& piece, const Kind& kind, BRect bounds, float passed, float step)
	{
		const int32* mine = Mine(kind);
		piece.walkTime += passed;
		if (piece.held) {
			Held(piece, kind, bounds, passed);
			return;
		}
		if (Hurt(piece, kind, bounds, passed))
			return;
		if (kind.gait == kGaitJump) {
			Jump(piece, kind, bounds, passed);
			return;
		}
		float lift = 0, spin = 0;
		const bool swims = kind.gait == kGaitSwim, sits = kind.gait == kGaitSit, surfs = Surfs(kind);
		int ways = 0;
		const Track* tracks = Ways(kind, ways);
		if (piece.walk == kHidden) {
			piece.shown = BRect();
			if (piece.walkTime < piece.walkStay || ways == 0)
				return;
			// up from behind some line, the longer the likelier
			// (long enough to walk on: they come first; every stretch of water will do)
			int long_ones = swims ? ways : 0;
			while (long_ones < ways && tracks[long_ones].count >= (sits ? fColumns / 16 : fColumns / 8))
				long_ones++;
			// (where asked: far up the screen or near its foot; anywhere when there is no such line)
			int total = 0;
			bool anywhere = mine[kWhere] == 0;
			for (int pass = 0; pass < 2 && total == 0; pass++, anywhere = true) {
				for (int i = 0; i < long_ones; i++) {
					if (anywhere || Wanted(tracks[i], mine[kWhere]))
						total += tracks[i].count;
				}
				if (total > 0)
					break;
			}
			if (total == 0)
				return;
			int pick = (int)(Dice() * total);
			for (int i = 0; i < long_ones; i++) {
				if (!anywhere && !Wanted(tracks[i], mine[kWhere]))
					continue;
				piece.track = i;
				if (pick < tracks[i].count)
					break;
				pick -= tracks[i].count;
			}
			if (surfs) {
				// it runs straight from one end of the stretch of water to the other: from the screen's edge, when the
				// stretch reaches one (out of sight at first, and comes in)
				const Track& chosen = tracks[piece.track];
				const bool leftEdge = chosen.beyond[0] == kMapEdge, rightEdge = chosen.beyond[1] == kMapEdge;
				piece.right = leftEdge != rightEdge ? leftEdge : Dice() < 0.5f;
				piece.along = piece.right ? (leftEdge ? -3.0f : 1.0f) : (rightEdge ? chosen.count + 2.0f : chosen.count - 2.0f);
			} else
				piece.along = tracks[piece.track].count * (0.1f + 0.8f * Dice());
			if (Covered(bounds.left + (tracks[piece.track].first + piece.along + 0.5f) * kCell,
					TrackHeight(tracks[piece.track], piece.along, bounds))) {
				// (not there: behind the dock; another place soon)
				piece.walkTime = 0;
				piece.walkStay = 0.4f;
				return;
			}
			if (surfs) {
				// (no rising out of the water: it is on its way)
				piece.peeking = false;
				piece.sink = 0;
				piece.walk = kWalking;
				piece.walkStay = 1e9f;
				piece.jump = 0;
				piece.nextTrick = 4 + 5 * Dice();
			} else {
				piece.right = Dice() < 0.5f;
				piece.peeking = (!swims || Monster(kind)) && Dice() * 100 < mine[kPeeks];
				piece.sink = 1;
				piece.walk = kRising;
				if (Monster(kind)) {
					// (first the water bubbles where it will come up: something is down there)
					const float wx = bounds.left + (tracks[piece.track].first + piece.along + 0.5f) * kCell;
					const float wy = TrackHeight(tracks[piece.track], piece.along, bounds) + 1;
					AddSplash(wx, wy, WalkerHeight(wy, bounds, mine[kSize]) * 0.5f, kBubbles);
				}
			}
			// (BZilla's rising waits for the bubbling: its time runs up to 0 meanwhile)
			piece.walkTime = Monster(kind) ? -SplashLife(kBubbles) + 0.15f : 0;
		}
		if (piece.track < 0 || piece.track >= ways) {
			piece.walk = kHidden;
			piece.shown = BRect();
			return;
		}
		const Track& track = tracks[piece.track];
		float y = TrackHeight(track, piece.along, bounds);
		const float height = WalkerHeight(y, bounds, mine[kSize]);
		int frame = 8;		// standing
		if (piece.walk == kRising) {
			// (peeking, only its head and back come up)
			const float to = piece.peeking ? 0.45f : 0;
			const float part = max_c(0.0f, min_c(1.0f, piece.walkTime / 1.6f));
			piece.sink = 1 + (to - 1) * part * part * (3 - 2 * part);
			if (Monster(kind) && piece.walkTime >= 0 && piece.walkTime - passed < 0) {
				// (it breaks the water)
				AddSplash(bounds.left + (track.first + piece.along + 0.5f) * kCell, y + 1, height * 0.38f, 1);
			}
			if (part >= 1) {
				piece.walk = piece.peeking ? kLooking : kWalking;
				piece.walkTime = 0;
				piece.walkStay = piece.peeking ? 3 + 2 * Dice() : sits ? 6 + 8 * Dice() : 4 + 6 * Dice();
				// (one that only sleeps lies down soon)
				if (!swims && !piece.peeking && mine[kSleeps] >= 100 && kind.frameCount >= 14 && kind.gait != kGaitPlay)
					piece.walkStay = 1.5f;
			}
		} else if (piece.walk == kWalking) {
			const float factor = surfs ? 1.0f : Steer(piece, kind, passed);
			float pace = kind.speed * step * height / 90 * factor;
			if (surfs && piece.jump > 0 && piece.jumpKind == 1)
				pace *= 0.15f;		// (up in its flip it hardly goes on)
			// (Fetch: now and then it trots with the ball in its mouth, or bows, front paws on the ground, to the ball)
			int mood = 0;
			if (kind.gait == kGaitPlay && kind.frameCount >= 16) {
				const float t = fmodf(piece.walkTime + piece.number * 5, 20.0f);
				mood = t < 11 ? 0 : t < 15 ? 1 : 2;
				if (mood == 2)
					pace = 0;
			}
			if (sits) {
				// busy where it is
				pace = 0;
				piece.gone += step;
			} else if (kind.gait == kGaitHop || kind.gait == kGaitLeap) {
				// it goes only while off the ground
				piece.gone += step * factor / (kind.gait == kGaitHop ? 0.75f : 1.5f);
				float quick = 0;
				lift = Hop(kind.gait, piece.gone - floorf(piece.gone), quick) * height;
				pace *= quick;
			} else
				piece.gone += pace / height;
			piece.along += (piece.right ? pace : -pace) / kCell;
			if (surfs) {
				if (!SurfRun(piece, kind, track, bounds, passed, height, lift, spin))
					return;		// (out of sight)
			} else {
				if (piece.along < 1 || piece.along > track.count - 2) {
					piece.right = piece.along < 1;
					piece.along = max_c(1.0f, min_c(track.count - 2.0f, piece.along));
				}
				if (Covered(bounds.left + (track.first + piece.along + 0.5f) * kCell, TrackHeight(track, piece.along, bounds))) {
					// (it would go behind the dock: it turns back)
					piece.along -= (piece.right ? pace : -pace) / kCell;
					piece.right = !piece.right;
				}
			}
			if (kind.gait == kGaitHop || kind.gait == kGaitLeap) {
				const float at = piece.gone - floorf(piece.gone);
				// (a leaper rests, standing, between leaps)
				frame = kind.gait == kGaitHop ? (int)(at * 8) % 8 : at < 0.64f ? min_c(7, (int)(at * 12.5f)) : 8;
			} else if (sits)
				frame = (int)(piece.gone * 4) % 8;
			else if (swims)
				frame = (int)(piece.walkTime * 6 + piece.number * 3) % 8;
			else if (kind.gait == kGaitPlay) {
				frame = mood == 0 ? (int)(piece.walkTime * 9) % 8 : mood == 1 ? 12 + (int)(piece.walkTime * 6) % 4
					: 10 + (int)(piece.walkTime * 2.5f) % 2;
			}
			else
				frame = (int)(piece.gone * (kind.gait == kGaitWaddle ? 6 : 9)) % 8;
			// (one that hops finishes its hop first)
			if (piece.walkTime > piece.walkStay && lift <= 0) {
				// it stops to look about, or ducks behind
				if (Monster(kind)) {
					// it dives under to hide, looks about, or swims on (perhaps the other way)
					if (Dice() * 100 < mine[kHides])
						Dive(piece, kind, track, bounds, y, height);
					else if (Dice() * 100 < mine[kLooks]) {
						piece.walk = kLooking;
						piece.walkStay = 2.5f + 3.0f * Dice();
					} else {
						piece.walkStay = 4 + 7 * Dice();
						if (Dice() < 0.45f)
							piece.right = !piece.right;
					}
				} else if (swims && Dice() * 100 < mine[kSleeps]) {
					// it flies away
					piece.walk = kFlyingOff;
					piece.flyFrom = BPoint(bounds.left + (track.first + piece.along + 0.5f) * kCell,
						y + 1 + kind.height[piece.level] * 0.07f);
				} else if (!swims && kind.frameCount >= 14 && kind.gait != kGaitPlay && Dice() * 100 < mine[kSleeps]) {
					// the dog lies down to sleep; the elephant sprays water
					piece.walk = kSleeping;
					piece.walkStay = sits ? 3 + 2 * Dice() : mine[kSleeps] >= 100 ? 120 + 120 * Dice() : 20 + 40 * Dice();
				} else if (Dice() * 100 < mine[kLooks]) {
					piece.walk = kLooking;
					piece.walkStay = 2.5f + 2.5f * Dice();
				} else if ((sits && Dice() < 0.8f) || swims || Dice() * 100 >= mine[kHides]) {
					// (it stays at it; one afloat never dives; the others duck out of sight only now and then)
					piece.walkStay = 5 + 8 * Dice();
					if (!sits && !swims && Dice() < 0.4f)
						piece.right = !piece.right;
				} else
					piece.walk = kSinking;
				piece.walkTime = 0;
			}
		} else if (piece.walk == kLooking) {
			frame = fmodf(piece.walkTime, 2.4f) > 1.1f ? 9 : 8;
			if (piece.walkTime > piece.walkStay) {
				if (Monster(kind)) {
					if (piece.peeking || Dice() * 100 < mine[kHides])
						Dive(piece, kind, track, bounds, y, height);
					else {
						piece.walk = kWalking;
						piece.right = Dice() < 0.5f;
						piece.walkStay = 4 + 6 * Dice();
					}
				} else if (swims && Dice() * 100 < mine[kSleeps]) {
					piece.walk = kFlyingOff;
					piece.flyFrom = BPoint(bounds.left + (track.first + piece.along + 0.5f) * kCell,
						y + 1 + kind.height[piece.level] * 0.07f);
				} else if (swims || (!piece.peeking && Dice() * 100 >= mine[kHides])) {
					piece.walk = kWalking;
					piece.right = Dice() < 0.5f;
					piece.walkStay = 4 + 6 * Dice();
				} else
					piece.walk = kSinking;
				piece.walkTime = 0;
			}
		} else if (piece.walk == kSleeping) {
			// (breathing slowly, or the water flying)
			frame = 10 + (int)(piece.walkTime * (sits ? 7.0f : 1.4f)) % 4;
			if (piece.walkTime > piece.walkStay || mine[kSleeps] == 0) {
				piece.walk = kLooking;
				piece.walkTime = 0;
				piece.walkStay = 2.5f + 2 * Dice();
			}
		} else if (piece.walk == kFlyingOff) {
			// (up off the water: the wings beat, it runs along it, climbs and fades into the distance)
			frame = 10 + (int)(piece.walkTime * 9) % 8;
			if (piece.walkTime >= 7) {
				piece.walk = kHidden;
				piece.walkTime = 0;
				piece.walkStay = 25 + 35 * Dice();
				piece.fade = 1;
				piece.shown = BRect();
				return;
			}
		} else if (piece.walk == kSinking) {
			const float from = piece.peeking ? 0.45f : 0;
			const float part = min_c(1.0f, piece.walkTime / 1.4f);
			piece.sink = from + (1 - from) * part * part * (3 - 2 * part);
			if (part >= 1) {
				if (Monster(kind)) {
					// (what it leaves on the water, going on under it)
					AddSplash(bounds.left + (track.first + piece.along + 0.5f) * kCell, y + 1, height * 0.6f, kDiveWake,
						piece.right ? 1 : -1);
				}
				piece.walk = kHidden;
				piece.walkTime = 0;
				piece.walkStay = Monster(kind) ? 4 + 9 * Dice() : 2 + 5 * Dice();
				piece.shown = BRect();
				return;
			}
		}
		y = TrackHeight(track, piece.along, bounds);
		// the picture whose height is nearest
		int level = 0;
		for (int i = 1; i < kind.levels; i++) {
			if (fabsf(kind.height[i] - height) < fabsf(kind.height[level] - height))
				level = i;
		}
		piece.level = level;
		piece.pose = min_c(frame, kind.frameCount - 1);
		// the slope under it, from where its front and hind feet are, taken up smoothly
		const float reach = kind.width[level] * 0.38f / kCell;
		const float rise = TrackHeight(track, piece.along + reach, bounds) - TrackHeight(track, piece.along - reach, bounds);
		// (a surfer holds its board at the angle chosen: the nose up is anticlockwise heading right, clockwise heading left)
		const float slope = Surfs(kind) ? (piece.right ? -1.0f : 1.0f) * SurfAngle(kind)
			: swims ? 0 : max_c(-0.45f, min_c(0.45f, atan2f(rise, 2 * reach * kCell)));
		if (piece.walk == kRising && piece.walkTime <= passed)
			piece.tilt = slope;		// (it comes up already leaning as the ground does)
		else
			piece.tilt += (slope - piece.tilt) * min_c(1.0f, passed * 7);
		BPoint feet(bounds.left + (track.first + piece.along + 0.5f) * kCell,
			// (one afloat sits a little in the water)
			y + 1 + kind.height[level] * (piece.sink + (swims ? (Surfs(kind) ? -SurfLift(kind) : 0.07f) : 0)) - lift);
		if (piece.walk == kFlyingOff) {
			const float t = piece.walkTime / 7, way = piece.right ? 1.0f : -1.0f;
			const float far = bounds.Width() * 0.6f, high = bounds.Height() * 0.6f;
			feet.x = piece.flyFrom.x + way * far * powf(t, 1.6f);
			feet.y = piece.flyFrom.y - high * t * t;
			piece.fade = t < 0.65f ? 1.0f : max_c(0.0f, (1 - t) / 0.35f);
			piece.tilt = -way * min_c(0.7f, atan2f(2 * high * t, 1.6f * far * powf(t, 0.6f) + 1));
		} else
			piece.fade = 1;
		if (piece.beam > 0) {
			// (in a UFO's beam: lifted, and turning a little)
			feet.y -= piece.beam * kind.height[level] * 0.45f;
			piece.tilt += 0.08f * sinf(piece.walkTime * 5) * piece.beam;
		}
		// (one that waddles rocks from side to side as it goes)
		const float rock = surfs ? spin
			: kind.gait == kGaitWaddle && piece.walk == kWalking ? 0.09f * sinf(piece.gone * 6 / 8 * 2 * M_PI) : 0;
		piece.tilt += rock;
		Tilt(piece, kind, feet);
		piece.tilt -= rock;
		piece.size = 0.0005f;
	}

	// a cloud, but not where something stands before the sky: a person, a tree, a building, the land
	void DrawBehind(BView* view, Piece& piece)
	{
		const BRect bounds = view->Bounds();
		BRegion visible(piece.shown);
		const int first = max_c(0, (int)floorf((piece.shown.top - bounds.top) / kCell));
		const int last = min_c(fRows - 1, (int)floorf((piece.shown.bottom - bounds.top) / kCell));
		const int left = max_c(0, (int)floorf((piece.shown.left - bounds.left) / kCell));
		const int right = min_c(fColumns - 1, (int)floorf((piece.shown.right - bounds.left) / kCell));
		for (int row = first; row <= last; row++) {
			for (int column = left; column <= right; column++) {
				if (fSolid[row * fColumns + column] < 128)
					continue;
				int end = column;
				while (end + 1 <= right && fSolid[row * fColumns + end + 1] >= 128)
					end++;
				visible.Exclude(BRect(bounds.left + column * kCell, bounds.top + row * kCell,
					bounds.left + (end + 1) * kCell - 1, bounds.top + (row + 1) * kCell - 1));
				column = end;
			}
		}
		view->PushState();
		view->ConstrainClippingRegion(&visible);
		view->DrawBitmap(Flying(piece), piece.shown.LeftTop());
		view->PopState();
	}

	static int Opaque(const BBitmap* picture, int x, int y)
	{
		if (x < 0 || y < 0 || x > picture->Bounds().IntegerWidth() || y > picture->Bounds().IntegerHeight())
			return 0;
		return ((const uint8*)picture->Bits())[y * picture->BytesPerRow() + x * 4 + 3];
	}

	void PickUp(BView* view, int index, BPoint where)
	{
		Piece& piece = fPieces[index];
		const Kind& kind = fKinds[piece.kind];
		piece.held = true;
		fGrabbed = index;
		fCursor = fCursorBefore = fGrabStart = where;
		fTrailCount = 0;
		DropCarried(piece, view->Bounds());
		piece.ufo = false;
		piece.carrier = -1;
		piece.thrown = false;
		piece.flung = false;
		piece.chasing = piece.fleeing = -1;
		piece.nudge = piece.nudgeV = BPoint(0, 0);
		if (kind.walks) {
			piece.grab = Middle(piece.shown) - where;
			if (piece.walk == kFlyingOff || piece.walk == kFalling || piece.walk == kDazed)
				piece.walk = kLooking;
			piece.walkTime = 0;
			return;
		}
		if (piece.phase != kFlying) {
			// off its perch: a flight of its own again
			piece.phase = kFlying;
			piece.window = -1;
			SetOff(piece, kind, view->Bounds());
			piece.age = 0;
			piece.fade = 1;
			float size, way;
			Flight(piece, 0, size, way);
			piece.size = size;
			piece.level = LevelOfSize(kind, size);
			piece.grab = BPoint(-kind.width[piece.level] / 2, -kind.height[piece.level] / 2);
		} else
			piece.grab = piece.shown.LeftTop() - where;
		piece.phaseTime = 0;
	}

	// a flying piece in the hand: it flaps, and wriggles if it is a creature
	void HoldFlyer(Piece& piece, const Kind& kind, BRect bounds, float passed)
	{
		if (piece.ufo) {
			Hover(piece, kind, bounds, passed);
			return;
		}
		piece.phaseTime += passed;
		piece.frame++;
		const bool creature = kind.group == kBirds && kind.gait != kGaitFlutter && kind.creature < kUfo;
		const float wriggle = creature ? 2.0f * sinf(piece.phaseTime * 34) : 0;
		const float width = kind.width[piece.level], height = kind.height[piece.level];
		const float x = floorf(fCursor.x + piece.grab.x + wriggle), y = floorf(fCursor.y + piece.grab.y);
		piece.shown.Set(x, y, x + width - 1, y + height - 1);
		piece.fade = 1;
		(void)bounds;
	}

	// put down: it goes on from where it is
	void LetGoFlyer(Piece& piece, const Kind& kind, BRect bounds, bool allowThrow = true)
	{
		const BPoint mid((piece.shown.left + piece.shown.right) / 2 - bounds.left,
			(piece.shown.top + piece.shown.bottom) / 2 - bounds.top);
		if (kind.deep) {
			float size, way;
			Flight(piece, piece.age / piece.life, size, way);
			piece.startX += mid.x - (piece.startX + piece.goX * way);
			piece.startY += mid.y - (piece.startY + piece.goY * way);
		} else {
			piece.x = mid.x;
			piece.y = mid.y;
		}
		// (thrown: it is flung on, and slows)
		const BPoint v = allowThrow ? ThrowVelocity() : BPoint(0, 0);
		if (fabsf(v.x) + fabsf(v.y) > kFlingSpeed) {
			piece.nudgeV = BPoint(v.x * 0.9f, v.y * 0.9f);
			piece.nudge = BPoint(0, 0);
			piece.flung = true;
		}
	}

	// a walker in the hand: it dangles, its legs going, and swings as the pointer moves
	void Held(Piece& piece, const Kind& kind, BRect bounds, float passed)
	{
		const float height = kind.height[piece.level];
		BPoint middle;
		float vx;
		if (piece.carrier >= 0 && piece.carrier < fPieceCount) {
			// taken up by a UFO: it comes up to hang under it, and swings as that goes
			const Piece& ufo = fPieces[piece.carrier];
			const float settle = min_c(1.0f, passed * 2.5f);
			piece.grab.x -= piece.grab.x * settle;
			piece.grab.y -= piece.grab.y * settle;
			const BPoint anchor((ufo.shown.left + ufo.shown.right) / 2, ufo.shown.bottom + height / 2 + 4);
			vx = (anchor.x - piece.nudge.x) / max_c(passed, 0.01f);
			piece.nudge = anchor;
			middle = anchor + piece.grab;
			piece.sink = 1;
		} else {
			vx = (fCursor.x - fCursorBefore.x) / max_c(passed, 0.01f);
			fCursorBefore = fCursor;
			middle = fCursor + piece.grab;
			piece.sink = 0;
		}
		const float target = max_c(-0.6f, min_c(0.6f, vx * 0.0005f)) + 0.1f * sinf(piece.walkTime * 9);
		piece.tilt += (target - piece.tilt) * min_c(1.0f, passed * 8);
		piece.pose = min_c((int)(piece.walkTime * 14) % 8, kind.frameCount - 1);
		piece.fade = 1;
		piece.size = 0.0005f;
		const BPoint feet(middle.x - sinf(piece.tilt) * height / 2, middle.y + cosf(piece.tilt) * height / 2);
		piece.flyFrom = feet;
		Tilt(piece, kind, feet);
		(void)bounds;
	}

	// how fast the pointer was going as it was let go, in places a second (0 if it had stopped)
	BPoint ThrowVelocity() const
	{
		if (fTrailCount < 2 || system_time() - fTrailTime[fTrailCount - 1] > 150000)
			return BPoint(0, 0);
		int first = fTrailCount - 1;
		while (first > 0 && fTrailTime[fTrailCount - 1] - fTrailTime[first - 1] < 160000)
			first--;
		const float seconds = (fTrailTime[fTrailCount - 1] - fTrailTime[first]) / 1000000.0f;
		if (seconds < 0.008f)
			return BPoint(0, 0);
		float x = (fTrailPoint[fTrailCount - 1].x - fTrailPoint[first].x) / seconds;
		float y = (fTrailPoint[fTrailCount - 1].y - fTrailPoint[first].y) / seconds;
		const float speed = hypotf(x, y);
		if (speed > 2600) {
			x *= 2600 / speed;
			y *= 2600 / speed;
		}
		return BPoint(x, y);
	}

	// the line, of those a walker may be on, that is the nearest to its feet to land on: below it, in reach, and the
	// column it is over; the cost is 5000 and up when it is over none of them
	int PickLine(const Track* tracks, int ways, BPoint feet, BRect bounds, float& along, float& cost) const
	{
		const float column = (feet.x - bounds.left) / kCell - 0.5f;
		int best = 0;
		float bestCost = 1e30f;
		for (int i = 0; i < ways; i++) {
			const Track& track = tracks[i];
			float value;
			if (column >= track.first && column <= track.first + track.count - 1) {
				const float y = TrackHeight(track, column - track.first, bounds) + 1;
				value = y >= feet.y - 4 ? y - feet.y : (feet.y - y) * 4 + 1000;
				// (not behind the dock)
				if (Covered(feet.x, y))
					value += 3000;
			} else {
				const float edge = column < track.first ? track.first : track.first + track.count - 1.0f;
				value = 5000 + fabsf(column - edge) * kCell + fabsf(TrackHeight(track, edge - track.first, bounds) - feet.y);
				if (Covered(bounds.left + (edge + 0.5f) * kCell, TrackHeight(track, edge - track.first, bounds)))
					value += 3000;
			}
			if (value < bestCost) {
				bestCost = value;
				best = i;
			}
		}
		along = max_c(1.0f, min_c(tracks[best].count - 2.0f, column - tracks[best].first));
		cost = bestCost;
		return best;
	}

	// put down: it falls to the nearest line it can stand (or float) on, below it if there is one; thrown, it is flung
	// first; a swimmer put down away from any water flaps off instead
	void LetGoWalker(Piece& piece, const Kind& kind, BRect bounds, bool allowThrow = true)
	{
		int ways = 0;
		const Track* tracks = Ways(kind, ways);
		piece.sink = 0;
		piece.peeking = false;
		piece.beam = 0;
		piece.chasing = piece.fleeing = -1;
		if (ways == 0) {
			piece.walk = kHidden;
			piece.walkTime = 0;
			piece.walkStay = 2;
			piece.shown = BRect();
			return;
		}
		const BPoint feet = piece.flyFrom;
		float cost;
		piece.track = PickLine(tracks, ways, feet, bounds, piece.along, cost);
		piece.walkTime = 0;
		piece.fallSpeed = 0;
		piece.bounces = 0;
		piece.thrown = false;
		piece.velocity = BPoint(0, 0);
		const BPoint v = allowThrow ? ThrowVelocity() : BPoint(0, 0);
		if (kind.gait == kGaitSwim && cost >= 5000 && fabsf(v.x) + fabsf(v.y) < kFlingSpeed) {
			// not over water: it takes off
			piece.walk = kFlyingOff;
			return;
		}
		const float target = TrackHeight(tracks[piece.track], piece.along, bounds) + 1;
		piece.life = max_c(0.0f, target - feet.y);
		if (fabsf(v.x) + fabsf(v.y) >= kFlingSpeed) {
			piece.thrown = true;
			piece.velocity = v;
			piece.spin = max_c(-9.0f, min_c(9.0f, v.x * 0.006f));
			piece.life = 600;
			if (v.x != 0)
				piece.right = v.x > 0;
		}
		piece.walk = kFalling;
	}

	// a walker dropped: falling, a bounce, and dazed for a while
	bool Hurt(Piece& piece, const Kind& kind, BRect bounds, float passed)
	{
		if (piece.walk != kFalling && piece.walk != kDazed)
			return false;
		int ways = 0;
		const Track* tracks = Ways(kind, ways);
		if (piece.track < 0 || piece.track >= ways) {
			piece.walk = kHidden;
			piece.walkTime = 0;
			piece.walkStay = 2;
			piece.shown = BRect();
			return true;
		}
		const bool water = kind.gait == kGaitSwim || kind.gait == kGaitJump;
		const float height = kind.height[piece.level], width = kind.width[piece.level];
		const float gravity = 2400 * max_c(0.6f, bounds.Height() / 1080);
		BPoint feet;
		if (piece.walk == kFalling) {
			feet = piece.flyFrom;
			if (piece.thrown) {
				// flung: along its way, turning over, to land on whatever line it comes down on
				piece.velocity.y += gravity * passed;
				feet.x += piece.velocity.x * passed;
				feet.y += piece.velocity.y * passed;
				if (feet.x < bounds.left + width / 2 || feet.x > bounds.right - width / 2) {
					feet.x = max_c(bounds.left + width / 2, min_c(bounds.right - width / 2, feet.x));
					piece.velocity.x = -piece.velocity.x * 0.5f;
					piece.spin = -piece.spin;
				}
				float cost;
				piece.track = PickLine(tracks, ways, feet, bounds, piece.along, cost);
				if (kind.gait == kGaitSwim && cost >= 5000 && piece.velocity.y > 0) {
					// (a swimmer thrown over the land flaps off)
					piece.thrown = false;
					piece.walk = kFlyingOff;
					piece.flyFrom = feet;
					piece.walkTime = 0;
					piece.right = piece.velocity.x > 0;
					return true;
				}
				piece.tilt += piece.spin * passed;
			} else {
				piece.fallSpeed += gravity * passed;
				feet.y += piece.fallSpeed * passed;
				piece.tilt += (0 - piece.tilt) * min_c(1.0f, passed * 5);
			}
			piece.pose = min_c((int)(piece.walkTime * 14) % 8, kind.frameCount - 1);
		}
		const Track& track = tracks[piece.track];
		const float tx = bounds.left + (track.first + piece.along + 0.5f) * kCell;
		const float ty = TrackHeight(track, piece.along, bounds) + 1
			+ (kind.gait == kGaitSwim ? height * (Surfs(kind) ? -SurfLift(kind) : 0.07f) : 0);
		if (piece.walk == kFalling) {
			if (!piece.thrown)
				feet.x += (tx - feet.x) * min_c(1.0f, passed * 6);
			const float speed = piece.thrown ? piece.velocity.y : piece.fallSpeed;
			if (feet.y >= ty && speed > 0) {
				feet.y = ty;
				const int bounces = piece.thrown && water ? 3 : 1;
				if (piece.bounces < bounces && speed > (piece.thrown ? 250 : 500)) {
					piece.bounces++;
					const float give = water ? 0.6f : 0.4f;
					if (piece.thrown) {
						piece.velocity.y = -piece.velocity.y * give;
						piece.velocity.x *= 0.7f;
					} else
						piece.fallSpeed = -piece.fallSpeed * 0.3f;
					if (water)
						AddSplash(feet.x, ty, width * 0.8f, piece.thrown ? 4 : 1 + (int)(Dice() * 4) % 4);
				} else {
					if (water) {
						AddSplash(feet.x, ty, width * 0.6f, 0);
						piece.velocity.x = 0;
					}
					piece.thrown = false;
					piece.walk = kDazed;
					piece.walkTime = 0;
					// (a short fall, hardly a drop, hardly dazes it)
					piece.walkStay = max_c(0.7f, min_c(3.5f, 0.8f + piece.life / (height * 3) * 2.5f));
					feet.x = bounds.left + (track.first + piece.along + 0.5f) * kCell;
				}
			}
			piece.flyFrom = feet;
		} else {
			// (flung, it skids on along its line, slowing, and turns the way it goes)
			float lean = 0;
			if (fabsf(piece.velocity.x) > 25 && !water) {
				piece.along += piece.velocity.x * passed / kCell;
				if (piece.along < 1 || piece.along > track.count - 2) {
					piece.along = max_c(1.0f, min_c(track.count - 2.0f, piece.along));
					piece.velocity.x = -piece.velocity.x * 0.5f;
				}
				if (Covered(bounds.left + (track.first + piece.along + 0.5f) * kCell,
						TrackHeight(track, piece.along, bounds)))
					piece.velocity.x = -piece.velocity.x * 0.5f;
				piece.velocity.x *= expf(-3.2f * passed);
				lean = max_c(-0.5f, min_c(0.5f, piece.velocity.x * 0.0007f));
			} else
				piece.velocity.x = 0;
			feet = BPoint(bounds.left + (track.first + piece.along + 0.5f) * kCell,
				TrackHeight(track, piece.along, bounds) + 1
					+ (kind.gait == kGaitSwim ? height * (Surfs(kind) ? -SurfLift(kind) : 0.07f) : 0));
			const float left = max_c(0.0f, 1 - piece.walkTime / piece.walkStay);
			piece.tilt = 0.16f * sinf(piece.walkTime * 16) * left + lean;
			piece.pose = min_c(fmodf(piece.walkTime, 0.9f) > 0.45f ? 9 : 8, kind.frameCount - 1);
			if (piece.walkTime > piece.walkStay) {
				piece.tilt = 0;
				if (kind.gait == kGaitJump) {
					// the fish is off again at once
					piece.walk = kHidden;
					piece.walkTime = 0;
					piece.walkStay = 0.25f;
					piece.shown = BRect();
					return true;
				}
				piece.walk = kLooking;
				piece.walkTime = 0;
				piece.walkStay = 1.5f + Dice();
				piece.right = Dice() < 0.5f;
			}
		}
		piece.fade = 1;
		piece.sink = 0;
		piece.size = 0.0005f;
		Tilt(piece, kind, feet);
		return true;
	}

	// ---- the doodles and each other

	static bool AirCraft(const Kind& kind)
	{
		return !kind.walks && kind.group == kBirds && kind.creature >= kUfo;
	}

	// a piece that is on its feet somewhere, to react or be reacted to
	static bool Out(const Piece& piece)
	{
		return piece.shown.IsValid() && !piece.held && (piece.walk == kWalking || piece.walk == kLooking)
			&& piece.track >= 0;
	}

	// ---- a plane's contrail: little patches of cotton left behind it, that swell, thin and fade over several seconds
	enum { kContrailLife = 10, kContrailMost = 160, kPuffShapes = 3, kPuffLevels = 10 };

	// the cotton: a few soft blobs together, at every degree of faintness
	void MakePuffs()
	{
		if (fPuffs[0][0] != NULL)
			return;
		const int size = 64;
		for (int shape = 0; shape < kPuffShapes; shape++) {
			// (a cluster of blobs, unlike for each shape)
			float blobs[6][3];
			srand(1000 + shape * 77);
			for (int k = 0; k < 6; k++) {
				const float angle = k * 1.047f + shape * 0.6f;
				const float far = k == 0 ? 0.0f : 0.16f + 0.1f * (rand() / (float)RAND_MAX);
				blobs[k][0] = 0.5f + cosf(angle) * far;
				blobs[k][1] = 0.5f + sinf(angle) * far * 0.85f;
				blobs[k][2] = k == 0 ? 0.30f : 0.16f + 0.08f * (rand() / (float)RAND_MAX);
			}
			float* alpha = new float[size * size];
			for (int y = 0; y < size; y++) {
				for (int x = 0; x < size; x++) {
					float sum = 0;
					for (int k = 0; k < 6; k++) {
						const float dx = (x + 0.5f) / size - blobs[k][0], dy = (y + 0.5f) / size - blobs[k][1];
						const float r = sqrtf(dx * dx + dy * dy) / blobs[k][2];
						if (r < 1) {
							const float edge = 1 - r * r;
							sum += edge * edge;
						}
					}
					alpha[y * size + x] = sum > 1 ? 1 : sum;
				}
			}
			for (int level = 0; level < kPuffLevels; level++) {
				BBitmap* puff = new BBitmap(BRect(0, 0, size - 1, size - 1), B_RGBA32);
				uint8* bits = (uint8*)puff->Bits();
				const float strength = (level + 1) / (float)kPuffLevels;
				for (int y = 0; y < size; y++) {
					for (int x = 0; x < size; x++) {
						uint8* pixel = bits + y * puff->BytesPerRow() + x * 4;
						pixel[0] = 250;
						pixel[1] = 250;
						pixel[2] = 252;
						pixel[3] = (uint8)(alpha[y * size + x] * strength * 215);
					}
				}
				fPuffs[shape][level] = puff;
			}
			delete[] alpha;
		}
	}

	static void ContrailRect(Piece& piece)
	{
		piece.trailRect = BRect();
		for (int i = 0; i < piece.trailCount; i++) {
			const BRect point(piece.trailAt[i].x - 34, piece.trailAt[i].y - 34, piece.trailAt[i].x + 34,
				piece.trailAt[i].y + 34);
			piece.trailRect = piece.trailRect.IsValid() ? piece.trailRect | point : point;
		}
	}

	void AgeContrail(Piece& piece, float passed, BRegion& changed)
	{
		if (piece.trailCount == 0)
			return;
		if (piece.trailRect.IsValid())
			changed.Include(piece.trailRect);
		int kept = 0;
		for (int i = 0; i < piece.trailCount; i++) {
			piece.trailAge[i] += passed;
			if (piece.trailAge[i] >= kContrailLife)
				continue;
			piece.trailAt[kept] = piece.trailAt[i];
			piece.trailSeed[kept] = piece.trailSeed[i];
			piece.trailAge[kept++] = piece.trailAge[i];
		}
		piece.trailCount = kept;
		ContrailRect(piece);
		if (piece.trailRect.IsValid())
			changed.Include(piece.trailRect);
	}

	void AddContrail(Piece& piece, float passed, BRegion& changed)
	{
		(void)passed;
		if (piece.phase != kFlying || piece.held || !piece.shown.IsValid() || piece.fade < 0.5f) {
			piece.trailLast = BPoint(-1, -1);
			return;
		}
		const BPoint middle((piece.shown.left + piece.shown.right) / 2, (piece.shown.top + piece.shown.bottom) / 2);
		if (piece.trailLast.x < 0 || hypotf(middle.x - piece.trailLast.x, middle.y - piece.trailLast.y) > 200) {
			// (it has just begun, or jumped: no line from where it was)
			piece.trailLast = middle;
			return;
		}
		const float planeWidth = fKinds[piece.kind].width[piece.level];
		const float scale = max_c(0.6f, min_c(2.0f, planeWidth / 90.0f));
		const float spacing = 7 * scale;
		const float dx = middle.x - piece.trailLast.x, dy = middle.y - piece.trailLast.y;
		const float moved = hypotf(dx, dy);
		if (moved < spacing)
			return;
		// (from its tail: behind the middle, along its way; a puff each spacing of the way)
		const float back = planeWidth * 0.4f / moved;
		const int puffs = (int)(moved / spacing);
		for (int k = 1; k <= puffs; k++) {
			const float along = (float)k / puffs;
			if (piece.trailCount == kContrailMost) {
				memmove(piece.trailAt, piece.trailAt + 1, sizeof(BPoint) * (kContrailMost - 1));
				memmove(piece.trailAge, piece.trailAge + 1, sizeof(float) * (kContrailMost - 1));
				memmove(piece.trailSeed, piece.trailSeed + 1, sizeof(float) * (kContrailMost - 1));
				piece.trailCount--;
			}
			piece.trailAt[piece.trailCount] = BPoint(piece.trailLast.x + dx * along - dx * back,
				piece.trailLast.y + dy * along - dy * back);
			piece.trailSeed[piece.trailCount] = rand() / (float)RAND_MAX;
			piece.trailAge[piece.trailCount++] = (puffs - k) * 0.01f;
		}
		piece.trailLast = BPoint(piece.trailLast.x + dx * (puffs * spacing / moved),
			piece.trailLast.y + dy * (puffs * spacing / moved));
		ContrailRect(piece);
		if (piece.trailRect.IsValid())
			changed.Include(piece.trailRect);
	}

	void DrawContrail(BView* view, const Piece& piece, BRect update)
	{
		if (piece.trailCount < 1 || !piece.trailRect.IsValid() || !update.Intersects(piece.trailRect))
			return;
		MakePuffs();
		const float scale = max_c(0.6f, min_c(2.0f, fKinds[piece.kind].width[piece.level] / 90.0f));
		for (int i = 0; i < piece.trailCount; i++) {
			const float age = piece.trailAge[i] / kContrailLife;
			const float seed = piece.trailSeed[i];
			// (new puffs are small and dense; as they age they swell, drift a little, and thin out)
			const float width = (11 + 30 * sqrtf(age)) * scale * (0.8f + 0.5f * seed);
			const float left = 1 - age;
			const float faint = left * left * min_c(1.0f, age * 12 + 0.5f);
			const int level = (int)(faint * (kPuffLevels - 1) + 0.5f);
			const float lift = age * 10 * scale * (seed - 0.5f);
			const BPoint at(piece.trailAt[i].x + lift * 2, piece.trailAt[i].y + lift);
			const BRect where(at.x - width / 2, at.y - width / 2, at.x + width / 2, at.y + width / 2);
			if (level < 0 || !update.Intersects(where))
				continue;
			view->DrawBitmap(fPuffs[(int)(seed * 97) % kPuffShapes][level], where);
		}
	}

	// the aircraft are drawn first: behind the clouds
	float OrderKey(const Piece& piece) const
	{
		return AirCraft(fKinds[piece.kind]) ? -1.0f : piece.size;
	}

	// which creature runs after which: the dog after the hare and the frog; the snowman after the others
	static bool Hunts(int hunter, int hunted)
	{
		if (hunter == 2)
			return hunted == 3 || hunted == 4;
		if (hunter == 12)
			return hunted >= 2 && hunted <= 6;
		return false;
	}

	// where a walker goes now: after what it chases, away from what it runs from, or near a friend; the pace it goes
	// at, against its own
	float Steer(Piece& piece, const Kind& kind, float passed)
	{
		float factor = 1;
		if (piece.hurry > 0) {
			piece.hurry -= passed;
			factor = 2.4f;
		}
		if (fOptions.interact == 0) {
			piece.chasing = piece.fleeing = -1;
			return factor;
		}
		const int self = (int)(&piece - fPieces);
		if (piece.fleeing >= 0) {
			const Piece& other = fPieces[piece.fleeing];
			piece.fleeTime -= passed;
			if (!Out(other) || other.track != piece.track || piece.fleeTime <= 0) {
				const bool done = piece.fleeTime <= 0;
				piece.fleeing = -1;
				if (done && kind.gait != kGaitSit) {
					// it ducks out of sight, behind the line
					piece.walk = kSinking;
					piece.walkTime = 0;
					return factor;
				}
			} else {
				piece.right = other.along < piece.along;
				return max_c(factor, 2.0f);
			}
		}
		if (piece.chasing >= 0) {
			const Piece& other = fPieces[piece.chasing];
			piece.fleeTime -= passed;
			const float apart = fabsf(other.along - piece.along);
			if (!Out(other) || other.track != piece.track || piece.fleeTime <= 0 || other.fleeing != self) {
				piece.chasing = -1;
				piece.cooldown = 12;
			} else if (apart < 2.5f) {
				// it has caught up: it sniffs about
				piece.chasing = -1;
				piece.cooldown = 15;
				piece.walk = kLooking;
				piece.walkTime = 0;
				piece.walkStay = 3;
				return factor;
			} else {
				piece.right = other.along > piece.along;
				return max_c(factor, 2.0f);
			}
		}
		// friends: the dog goes to Fetch's game; swimmers keep each other company
		const bool dog = kind.creature == 2, swimmer = kind.gait == kGaitSwim;
		if (dog || swimmer) {
			int best = -1;
			float near = 40;
			for (int i = 0; i < fPieceCount; i++) {
				const Piece& other = fPieces[i];
				const Kind& there = fKinds[other.kind];
				if (i == self || !there.walks || !Out(other) || other.track != piece.track)
					continue;
				if (dog ? there.creature != 6 : there.gait != kGaitSwim)
					continue;
				const float apart = fabsf(other.along - piece.along);
				if (apart < near) {
					near = apart;
					best = i;
				}
			}
			if (best >= 0) {
				const Piece& other = fPieces[best];
				if (near > 9)
					piece.right = other.along > piece.along;
				else if (near < 4)
					piece.right = other.along < piece.along;
				return near <= 9 ? factor * (dog ? 0.8f : 0.45f) : factor;
			}
		}
		return factor;
	}

	// a flyer pushed aside moves on a little, and settles back
	void ApplyNudge(Piece& piece, float passed, BRect bounds)
	{
		if (piece.nudge.x == 0 && piece.nudge.y == 0 && piece.nudgeV.x == 0 && piece.nudgeV.y == 0)
			return;
		piece.nudge.x += piece.nudgeV.x * passed;
		piece.nudge.y += piece.nudgeV.y * passed;
		// (a fling keeps its speed longer, like something in the air, and its piece takes longer to come back)
		const float slow = powf(piece.flung ? 0.45f : 0.12f, passed);
		piece.nudgeV.x *= slow;
		piece.nudgeV.y *= slow;
		const float back = 1 - min_c(1.0f, passed * (piece.flung ? 0.22f : 0.6f));
		piece.nudge.x *= back;
		piece.nudge.y *= back;
		if (fabsf(piece.nudge.x) + fabsf(piece.nudge.y) + fabsf(piece.nudgeV.x) + fabsf(piece.nudgeV.y) < 1) {
			piece.nudge = piece.nudgeV = BPoint(0, 0);
			piece.flung = false;
			return;
		}
		piece.shown.OffsetBy(floorf(piece.nudge.x), floorf(piece.nudge.y));
		if (!piece.flung)
			return;
		// flung: it flaps harder, and bounces off the edges of the screen
		if (fabsf(piece.nudgeV.x) + fabsf(piece.nudgeV.y) > 250)
			piece.frame++;
		if (piece.shown.left < bounds.left) {
			const float over = bounds.left - piece.shown.left;
			piece.shown.OffsetBy(over, 0);
			piece.nudge.x += over;
			piece.nudgeV.x = fabsf(piece.nudgeV.x) * 0.6f;
		} else if (piece.shown.right > bounds.right) {
			const float over = piece.shown.right - bounds.right;
			piece.shown.OffsetBy(-over, 0);
			piece.nudge.x -= over;
			piece.nudgeV.x = -fabsf(piece.nudgeV.x) * 0.6f;
		}
		if (piece.shown.top < bounds.top) {
			const float over = bounds.top - piece.shown.top;
			piece.shown.OffsetBy(0, over);
			piece.nudge.y += over;
			piece.nudgeV.y = fabsf(piece.nudgeV.y) * 0.6f;
		} else if (piece.shown.bottom > bounds.bottom) {
			const float over = piece.shown.bottom - bounds.bottom;
			piece.shown.OffsetBy(0, -over);
			piece.nudge.y -= over;
			piece.nudgeV.y = -fabsf(piece.nudgeV.y) * 0.6f;
		}
	}

	// something splashed on the water: swimmers near look; those very near are startled and swim off
	void WaterDisturbed(float x, float y, float width)
	{
		if (fOptions.interact == 0)
			return;
		for (int i = 0; i < fPieceCount; i++) {
			Piece& other = fPieces[i];
			if (fKinds[other.kind].gait != kGaitSwim || !Out(other) || other.cooldown > 0)
				continue;
			const float mx = (other.shown.left + other.shown.right) / 2, my = (other.shown.top + other.shown.bottom) / 2;
			if (fabsf(my - y) > width * 3)
				continue;
			const float dx = fabsf(mx - x);
			if (dx < width * 1.8f) {
				other.hurry = 3;
				other.right = mx > x;
				other.walk = kWalking;
				other.walkTime = 0;
				other.walkStay = 4;
				other.cooldown = 6;
			} else if (dx < width * 5) {
				other.walk = kLooking;
				other.walkTime = 0;
				other.walkStay = 2;
				other.right = x > mx;
				other.cooldown = 6;
			}
		}
	}

	// the UFO lets go of the walker it hovered over, and goes on
	void ReleaseUfo(Piece& piece, const Kind& kind, BRect bounds)
	{
		DropCarried(piece, bounds);
		piece.ufo = false;
		piece.held = false;
		piece.cooldown = 30;
		piece.hoverTarget = -1;
		LetGoFlyer(piece, kind, bounds, false);
	}

	// a UFO that has a walker lets it go, to fall where it is
	void DropCarried(Piece& ufo, BRect bounds)
	{
		if (!ufo.carrying)
			return;
		ufo.carrying = false;
		const int self = (int)(&ufo - fPieces);
		if (ufo.hoverTarget < 0 || ufo.hoverTarget >= fPieceCount)
			return;
		Piece& walker = fPieces[ufo.hoverTarget];
		if (!walker.held || walker.carrier != self)
			return;
		walker.held = false;
		walker.carrier = -1;
		walker.beam = 0;
		LetGoWalker(walker, fKinds[walker.kind], bounds, false);
	}

	// a UFO with a walker: it flies about with it, from place to place, and then puts it down
	void CarryAround(Piece& piece, const Kind& kind, BRect bounds, float passed)
	{
		const int self = (int)(&piece - fPieces);
		Piece* walker = piece.hoverTarget >= 0 && piece.hoverTarget < fPieceCount ? &fPieces[piece.hoverTarget] : NULL;
		if (walker == NULL || !walker->held || walker->carrier != self || fOptions.interact == 0
			|| piece.phaseTime > piece.stay) {
			ReleaseUfo(piece, kind, bounds);
			return;
		}
		const float width = kind.width[piece.level], height = kind.height[piece.level];
		BPoint at((piece.shown.left + piece.shown.right) / 2, (piece.shown.top + piece.shown.bottom) / 2);
		const float toGo = hypotf(piece.goal.x - at.x, piece.goal.y - at.y);
		if (toGo < 40) {
			// a new place to go: anywhere in the upper part of the screen
			piece.goal = BPoint(bounds.left + bounds.Width() * (0.08f + 0.84f * Dice()),
				bounds.top + bounds.Height() * (0.1f + 0.45f * Dice()));
		} else {
			const float speed = 380 * max_c(0.6f, bounds.Height() / 1080) * min_c(1.0f, 0.3f + piece.phaseTime * 0.5f);
			const float go = min_c(toGo, speed * passed);
			at.x += (piece.goal.x - at.x) / toGo * go;
			at.y += (piece.goal.y - at.y) / toGo * go;
		}
		const float x = floorf(at.x - width / 2), y = floorf(at.y - height / 2 + sinf(piece.phaseTime * 3) * 2);
		piece.shown.Set(x, y, x + width - 1, y + height - 1);
		piece.fade = 1;
		walker->beam = 1;
		walker->walk = kLooking;
		walker->walkStay = 2;
	}

	// a UFO over a walker: it comes to hang above it, and lights a beam that lifts it a little
	void Hover(Piece& piece, const Kind& kind, BRect bounds, float passed)
	{
		piece.phaseTime += passed;
		piece.fade = 1;
		if (piece.carrying) {
			CarryAround(piece, kind, bounds, passed);
			return;
		}
		Piece* walker = piece.hoverTarget >= 0 && piece.hoverTarget < fPieceCount ? &fPieces[piece.hoverTarget] : NULL;
		if (walker == NULL || !Out(*walker) || piece.phaseTime > 9 || fOptions.interact == 0) {
			ReleaseUfo(piece, kind, bounds);
			return;
		}
		const float width = kind.width[piece.level], height = kind.height[piece.level];
		BPoint at((piece.shown.left + piece.shown.right) / 2, (piece.shown.top + piece.shown.bottom) / 2);
		const BPoint want((walker->shown.left + walker->shown.right) / 2, walker->shown.top - height * 0.7f - 10);
		const float follow = min_c(1.0f, passed * 2.2f);
		at.x += (want.x - at.x) * follow;
		at.y += (want.y - at.y) * follow + sinf(piece.phaseTime * 3) * 1.2f;
		const float x = floorf(at.x - width / 2), y = floorf(at.y - height / 2);
		piece.shown.Set(x, y, x + width - 1, y + height - 1);
		const bool there = fabsf(want.x - at.x) + fabsf(want.y - at.y) < width * 0.35f;
		const bool beaming = there && piece.phaseTime < 7.5f;
		walker->beam = beaming ? min_c(1.0f, walker->beam + passed * 1.8f) : walker->beam;
		if (walker->beam > 0 && beaming) {
			walker->walk = kLooking;
			walker->walkTime = 0;
			walker->walkStay = 2;
		}
		if (beaming && walker->beam >= 1 && piece.phaseTime > 3.0f) {
			// the beam is full: it takes the walker up, and flies off with it
			const BPoint anchor((piece.shown.left + piece.shown.right) / 2,
				piece.shown.bottom + kind.height[piece.level] * 0 + walker->shown.Height() / 2 + 4);
			walker->grab = Middle(walker->shown) - anchor;
			walker->nudge = anchor;
			walker->carrier = (int)(&piece - fPieces);
			walker->held = true;
			walker->walkTime = 0;
			walker->chasing = walker->fleeing = -1;
			piece.carrying = true;
			piece.phaseTime = 0;
			piece.stay = 7 + 5 * Dice();
			piece.goal = BPoint((piece.shown.left + piece.shown.right) / 2, (piece.shown.top + piece.shown.bottom) / 2);
		}
		if (!beaming && piece.phaseTime >= 7.5f && walker->beam <= 0)
			ReleaseUfo(piece, kind, bounds);
	}

	// the beams of the UFOs over walkers
	void DrawBeams(BView* view)
	{
		for (int i = 0; i < fPieceCount; i++) {
			const Piece& ufo = fPieces[i];
			if (!ufo.ufo || ufo.hoverTarget < 0 || ufo.hoverTarget >= fPieceCount || !ufo.shown.IsValid())
				continue;
			const Piece& walker = fPieces[ufo.hoverTarget];
			if (!walker.shown.IsValid() || walker.beam <= 0.02f)
				continue;
			const float top = ufo.shown.bottom - ufo.shown.Height() * 0.25f, foot = walker.shown.bottom + 3;
			const float mid = (ufo.shown.left + ufo.shown.right) / 2;
			const float narrow = ufo.shown.Width() * 0.16f, wide = walker.shown.Width() * 0.65f;
			const float centre = (walker.shown.left + walker.shown.right) / 2;
			BPoint corners[4] = { BPoint(mid - narrow, top), BPoint(mid + narrow, top),
				BPoint(centre + wide, foot), BPoint(centre - wide, foot) };
			view->SetHighColor(200, 255, 210, (uint8)(95 * walker.beam));
			view->FillPolygon(corners, 4);
			view->SetHighColor(235, 255, 240, (uint8)(150 * walker.beam));
			view->FillEllipse(BPoint(centre, foot), wide, wide * 0.18f);
		}
	}

	// everything the beams cover, as they are drawn (see DrawBeams): the sheet of light, and the glow where it meets the ground
	BRect BeamBounds() const
	{
		BRect all;
		for (int i = 0; i < fPieceCount; i++) {
			const Piece& ufo = fPieces[i];
			if (!ufo.ufo || ufo.hoverTarget < 0 || ufo.hoverTarget >= fPieceCount || !ufo.shown.IsValid())
				continue;
			const Piece& walker = fPieces[ufo.hoverTarget];
			if (!walker.shown.IsValid())
				continue;
			const float wide = walker.shown.Width() * 0.65f;
			const float centre = (walker.shown.left + walker.shown.right) / 2, foot = walker.shown.bottom + 3;
			const BRect box(min_c(ufo.shown.left, centre - wide) - 6, ufo.shown.top,
				max_c(ufo.shown.right, centre + wide) + 6, foot + wide * 0.18f + 6);
			all = all.IsValid() ? (all | box) : box;
		}
		return all;
	}

	// the pass that has the doodles notice one another
	void Interact(BRect bounds, float passed)
	{
		for (int i = 0; i < fPieceCount; i++) {
			Piece& piece = fPieces[i];
			if (piece.cooldown > 0)
				piece.cooldown -= passed;
			if (piece.beam > 0)
				piece.beam = max_c(0.0f, piece.beam - passed * 1.0f);
		}
		if (fOptions.interact != 0) {
			for (int i = 0; i < fPieceCount; i++) {
				Piece& piece = fPieces[i];
				const Kind& kind = fKinds[piece.kind];
				if (!piece.shown.IsValid() || piece.held || !Shown(kind))
					continue;
				const BPoint mid((piece.shown.left + piece.shown.right) / 2, (piece.shown.top + piece.shown.bottom) / 2);
				if (kind.walks) {
					if (!Out(piece) || kind.gait == kGaitJump)
						continue;
					// the hunters: after the nearest of those they hunt
					if (piece.cooldown <= 0 && piece.chasing < 0 && piece.fleeing < 0 && piece.walk == kWalking) {
						int best = -1;
						float near = 35;
						for (int k = 0; k < fPieceCount; k++) {
							Piece& other = fPieces[k];
							if (k == i || !fKinds[other.kind].walks || !Out(other) || other.track != piece.track
								|| other.chasing >= 0 || other.fleeing >= 0 || other.beam > 0
								|| !Hunts(kind.creature, fKinds[other.kind].creature))
								continue;
							const float apart = fabsf(other.along - piece.along);
							if (apart < near) {
								near = apart;
								best = k;
							}
						}
						if (best >= 0) {
							Piece& other = fPieces[best];
							piece.chasing = best;
							piece.fleeTime = 8;
							other.fleeing = i;
							other.fleeTime = 7;
							if (other.walk == kLooking) {
								other.walk = kWalking;
								other.walkTime = 0;
								other.walkStay = 6;
							}
						}
					}
					// a flyer overhead: a walker looks up
					if (piece.cooldown <= 0 && piece.chasing < 0 && piece.fleeing < 0 && piece.beam <= 0
						&& kind.gait != kGaitSit) {
						const float reach = max_c(150.0f, piece.shown.Height() * 1.3f);
						for (int k = 0; k < fPieceCount; k++) {
							const Piece& bird = fPieces[k];
							const Kind& there = fKinds[bird.kind];
							if (there.walks || there.group != kBirds || AirCraft(there) || bird.phase != kFlying
								|| !bird.shown.IsValid())
								continue;
							const float bx = (bird.shown.left + bird.shown.right) / 2;
							const float by = (bird.shown.top + bird.shown.bottom) / 2;
							if (hypotf(bx - mid.x, by - mid.y) < reach) {
								piece.walk = kLooking;
								piece.walkTime = 0;
								piece.walkStay = 1.8f + Dice();
								piece.cooldown = 10;
								piece.right = bx > mid.x;
								break;
							}
						}
					}
					// the elephant sprays: a fish jumps up at it
					if (kind.creature == 8 && piece.walk == kSleeping && piece.walkTime < 0.4f) {
						for (int k = 0; k < fPieceCount; k++) {
							Piece& fish = fPieces[k];
							if (fKinds[fish.kind].gait == kGaitJump && fish.walk == kHidden && !fish.held
								&& fish.walkStay - fish.walkTime > 0.6f)
								fish.walkStay = fish.walkTime + 0.5f;
						}
					}
					continue;
				}
				if (AirCraft(kind) && piece.phase == kFlying) {
					// an aircraft passing close pushes the birds and the paper plane aside
					const float reach = max_c(170.0f, piece.shown.Width() * 0.9f);
					for (int k = 0; k < fPieceCount; k++) {
						Piece& other = fPieces[k];
						const Kind& there = fKinds[other.kind];
						if (k == i || there.walks || there.group != kBirds || other.phase != kFlying || other.held
							|| other.cooldown > 0 || !other.shown.IsValid() || (AirCraft(there) && there.creature != kPaperPlane)
							|| (kind.creature == kPaperPlane))
							continue;
						const float ox = (other.shown.left + other.shown.right) / 2;
						const float oy = (other.shown.top + other.shown.bottom) / 2;
						const float apart = hypotf(ox - mid.x, oy - mid.y);
						if (apart < reach && apart > 1) {
							other.nudgeV = BPoint((ox - mid.x) / apart * 520, (oy - mid.y) / apart * 520);
							other.cooldown = 3;
						}
					}
					// a UFO now and then stops over a walker
					if (kind.creature == kUfo && !piece.ufo && piece.cooldown <= 0 && Dice() < passed * 0.04f
						&& piece.shown.Intersects(bounds)) {
						int best = -1;
						float near = 1e30f;
						for (int k = 0; k < fPieceCount; k++) {
							const Piece& walker = fPieces[k];
							if (!fKinds[walker.kind].walks || !Out(walker) || fKinds[walker.kind].gait == kGaitJump
								|| walker.beam > 0 || !walker.shown.Intersects(bounds))
								continue;
							const float apart = fabsf((walker.shown.left + walker.shown.right) / 2 - mid.x);
							if (apart < near) {
								near = apart;
								best = k;
							}
						}
						if (best >= 0) {
							piece.ufo = true;
							piece.held = true;
							piece.hoverTarget = best;
							piece.phaseTime = 0;
						}
					}
				}
			}
		}
	}

	void AddSplash(float x, float y, float width, int kind, int dir = 0)
	{
		if (fSplashCount == kMostSplashes) {
			memmove(fSplashes, fSplashes + 1, sizeof(Splash) * (kMostSplashes - 1));
			fSplashCount--;
		}
		Splash& splash = fSplashes[fSplashCount++];
		splash.x = x;
		splash.y = y;
		splash.width = width;
		splash.age = 0;
		splash.kind = kind;
		splash.dir = dir;
	}

	static BRect SplashRect(const Splash& splash)
	{
		return BRect(splash.x - splash.width * 2.2f - 4, splash.y - splash.width * 2.0f - 4,
			splash.x + splash.width * 2.2f + 4, splash.y + splash.width * 0.5f + 4);
	}

	// the splashes grow older; where they were is to be drawn again
	void AgeSplashes(float passed, BRegion& changed)
	{
		int kept = 0;
		for (int i = 0; i < fSplashCount; i++) {
			changed.Include(SplashRect(fSplashes[i]));
			fSplashes[i].age += passed;
			if (fSplashes[i].age < SplashLife(fSplashes[i].kind))
				fSplashes[kept++] = fSplashes[i];
		}
		fSplashCount = kept;
	}

	// how long a splash of each kind lasts
	static float SplashLife(int kind)
	{
		return kind == kBubbles ? 3.2f : kind == kDiveWake ? 3.6f : 1.1f;
	}

	static float Part(float value)
	{
		return value - floorf(value);
	}

	// the water bubbling where BeZilla is about to come up: more and bigger bubbles as it nears, foam and rings
	static void DrawBubbles(BView* view, const Splash& splash)
	{
		const float p = min_c(1.0f, splash.age / SplashLife(kBubbles)), w = splash.width;
		view->SetPenSize(1.0f);
		view->SetHighColor(235, 248, 255, (uint8)(40 + 110 * p));
		view->FillEllipse(BPoint(splash.x, splash.y), w * (0.15f + 0.35f * p), w * (0.025f + 0.04f * p));
		for (int ring = 0; ring < 2; ring++) {
			const float part = Part(splash.age * 1.1f + ring * 0.5f);
			view->SetHighColor(235, 248, 255, (uint8)(170 * (1 - part) * p));
			view->StrokeEllipse(BPoint(splash.x, splash.y), w * (0.2f + 0.75f * part), w * (0.035f + 0.12f * part));
		}
		const int count = 4 + (int)(30 * p * p);
		for (int k = 0; k < count; k++) {
			const float a = Part(k * 0.618f + 0.13f), b = Part(k * 0.377f + 0.41f), c = Part(k * 0.831f + 0.77f);
			const float t = Part(splash.age * (1.1f + 1.3f * a) + b);
			const float r = max_c(1.0f, w * (0.012f + 0.035f * c) * (0.5f + 0.8f * p));
			const BPoint at(splash.x + (b - 0.5f) * w * (0.45f + 0.75f * p) + sinf(t * 9 + k) * r,
				splash.y + w * 0.05f * (c - 0.5f) - t * w * (0.05f + 0.2f * p * a));
			if (t < 0.82f) {
				view->SetHighColor(210, 238, 250, (uint8)(90 + 40 * p));
				view->FillEllipse(at, r, r);
				view->SetHighColor(255, 255, 255, (uint8)(230 * (1 - t * 0.5f)));
				view->StrokeEllipse(at, r, r);
				view->FillEllipse(BPoint(at.x - r * 0.35f, at.y - r * 0.35f), r * 0.28f, r * 0.28f);
			} else {
				// (it bursts)
				const float burst = (t - 0.82f) / 0.18f;
				view->SetHighColor(255, 255, 255, (uint8)(200 * (1 - burst)));
				view->StrokeEllipse(at, r * (1.2f + burst), r * (0.5f + burst * 0.4f));
			}
		}
	}

	// the wake left when it has gone under: rings spreading where it was, and a trail running on the way it swam, with a few
	// bubbles, dying away
	static void DrawDiveWake(BView* view, const Splash& splash)
	{
		const float p = min_c(1.0f, splash.age / SplashLife(kDiveWake)), w = splash.width;
		const float way = splash.dir >= 0 ? 1.0f : -1.0f;
		const float fade = (1 - p) * (1 - p * 0.4f);
		view->SetPenSize(1.2f);
		for (int ring = 0; ring < 3; ring++) {
			const float part = p * 1.5f - ring * 0.22f;
			if (part <= 0 || part > 1)
				continue;
			view->SetHighColor(235, 248, 255, (uint8)(180 * (1 - part)));
			view->StrokeEllipse(BPoint(splash.x, splash.y), w * (0.15f + 0.85f * part), w * (0.025f + 0.15f * part));
		}
		const float head = splash.x + way * w * 1.6f * (1 - (1 - p) * (1 - p));
		for (int side = -1; side <= 1; side += 2) {
			for (int k = 0; k < 6; k++) {
				const float t = k / 6.0f;
				const float x = head - way * t * w * (0.25f + 1.1f * p);
				const float y = splash.y + side * t * w * (0.04f + 0.1f * p);
				view->SetHighColor(240, 250, 255, (uint8)(200 * fade * (1 - t)));
				view->StrokeLine(BPoint(x, y), BPoint(x - way * w * 0.13f, y + side * w * 0.016f));
			}
		}
		view->SetHighColor(255, 255, 255, (uint8)(140 * fade));
		view->FillEllipse(BPoint(head, splash.y), w * 0.08f, w * 0.016f);
		for (int k = 0; k < 9; k++) {
			const float a = Part(k * 0.618f + 0.2f), t = Part(splash.age * (0.9f + a) + k * 0.31f);
			const float r = max_c(1.0f, w * (0.01f + 0.018f * a));
			view->SetHighColor(250, 253, 255, (uint8)(200 * fade * (1 - t)));
			view->StrokeEllipse(BPoint(splash.x + way * w * 1.4f * p * Part(k * 0.37f), splash.y - t * w * 0.07f), r, r);
		}
	}

	// a fish jumping out of the water or coming down into it: rings, a burst of drops, a crown, a spout, a skim
	void DrawSplash(BView* view, const Splash& splash)
	{
		if (splash.kind == kBubbles || splash.kind == kDiveWake) {
			view->PushState();
			if (splash.kind == kBubbles)
				DrawBubbles(view, splash);
			else
				DrawDiveWake(view, splash);
			view->PopState();
			return;
		}
		const float p = splash.age / 1.1f, w = splash.width;
		const BPoint at(splash.x, splash.y);
		view->PushState();
		view->SetHighColor(240, 250, 255, 255);
		for (int ring = 0; ring < 3; ring++) {
			// (the kinds with fewer rings leave the others out)
			if (ring >= (splash.kind == 3 ? 3 : splash.kind == 4 ? 2 : splash.kind == 0 ? 3 : 1))
				break;
			const float r = (0.15f + 1.0f * p - ring * 0.2f) * w;
			if (r <= 0)
				continue;
			view->SetHighColor(240, 250, 255, (uint8)(190 * (1 - p) * (1 - p)));
			if (splash.kind == 4) {
				const float side = ring == 0 ? -0.5f : 0.5f;
				view->StrokeEllipse(BPoint(at.x + side * w * (0.4f + p), at.y), r * 0.5f, r * 0.12f);
			} else
				view->StrokeEllipse(at, r, r * 0.22f);
		}
		const float up = splash.kind == 2 ? 3.0f : 2.2f;
		if (splash.kind == 1 || splash.kind == 3 || splash.kind == 4) {
			// drops thrown up and falling back
			const int drops = splash.kind == 1 ? 9 : splash.kind == 3 ? 5 : 6;
			for (int k = 0; k < drops; k++) {
				const float angle = M_PI * (0.12f + 0.76f * (drops == 1 ? 0.5f : k / (drops - 1.0f)));
				// (a surfer's spray goes up and back, behind the board; other splashes all round)
				const float side = splash.dir != 0 ? -splash.dir * (0.3f + 0.7f * fabsf(cosf(angle)))
					: cosf(angle) * (splash.kind == 4 ? 0.6f : 1.0f);
				const float lift = (splash.kind == 4 ? 0.9f : up) * (0.7f + 0.3f * sinf(k * 2.3f));
				const float t = p * 1.1f;
				const float px = at.x + side * w * 1.1f * t * (1 + 0.2f * sinf(k * 1.7f));
				const float py = at.y - w * (lift * t - 2.4f * t * t) * 0.9f;
				if (py > at.y + 1 || p > 0.95f)
					continue;
				// (how it goes: sideways as it was thrown, up while it climbs and down as it falls back)
				const float vx = side * w * 1.1f * (1 + 0.2f * sinf(k * 1.7f));
				const float vy = -w * 0.9f * (lift - 4.8f * t);
				DrawDrop(view, BPoint(px, py), 2.6f + 0.5f * sinf(k * 1.3f), vx, vy, (uint8)(215 * (1 - p)));
			}
		}
		if (splash.kind == 2) {
			// a crown: thin sheets rising round and bending out
			const float rise = w * 0.85f * sinf(M_PI * min_c(1.0f, p * 1.2f));
			for (int k = 0; k < 11; k++) {
				const float angle = M_PI * (0.08f + 0.84f * k / 10.0f);
				const float ox = cosf(angle) * w * (0.28f + 0.35f * p), oy = sinf(angle) * w * 0.07f;
				const float h = rise * (0.65f + 0.35f * sinf(angle));
				view->SetHighColor(235, 248, 255, (uint8)(230 * (1 - p)));
				view->SetPenSize(2);
				view->StrokeLine(BPoint(at.x + ox, at.y + oy), BPoint(at.x + ox * 1.18f, at.y + oy - h));
				view->FillEllipse(BPoint(at.x + ox * 1.2f, at.y + oy - h - 1), 1.6f, 1.6f);
			}
		}
		if (splash.kind == 3) {
			// a spout in the middle, standing and falling
			const float h = w * 1.1f * sinf(M_PI * min_c(1.0f, p * 1.25f));
			view->SetHighColor(240, 250, 255, (uint8)(200 * (1 - p)));
			view->FillEllipse(BPoint(at.x, at.y - h / 2), w * 0.09f + 1, h / 2 + 1);
		}
		view->PopState();
	}

	// A fish: under the water out of sight until it jumps; then it comes out of the water, flies in an arch, turned as it
	// goes, and comes down into it, with a splash at each end.
	void Jump(Piece& piece, const Kind& kind, BRect bounds, float passed)
	{
		const int32* mine = Mine(kind);
		int ways = 0;
		const Track* tracks = Ways(kind, ways);
		if (piece.walk != kFlyingOff) {
			piece.shown = BRect();
			piece.fade = 1;
			if (piece.walkTime < piece.walkStay || ways == 0)
				return;
			// from some stretch of water, the longer the likelier
			int total = 0;
			bool anywhere = mine[kWhere] == 0;
			for (int pass = 0; pass < 2 && total == 0; pass++, anywhere = true) {
				for (int i = 0; i < ways; i++) {
					if (anywhere || Wanted(tracks[i], mine[kWhere]))
						total += tracks[i].count;
				}
			}
			if (total == 0)
				return;
			int pick = (int)(Dice() * total);
			piece.track = 0;
			for (int i = 0; i < ways; i++) {
				if (!anywhere && !Wanted(tracks[i], mine[kWhere]))
					continue;
				piece.track = i;
				if (pick < tracks[i].count)
					break;
				pick -= tracks[i].count;
			}
			const Track& track = tracks[piece.track];
			float along = track.count * (0.1f + 0.8f * Dice());
			const float startY = TrackHeight(track, along, bounds);
			if (Covered(bounds.left + (track.first + along + 0.5f) * kCell, startY)) {
				piece.walkTime = 0;
				piece.walkStay = 0.5f;
				return;
			}
			const float height = WalkerHeight(startY, bounds, mine[kSize]);
			int level = 0;
			for (int i = 1; i < kind.levels; i++) {
				if (fabsf(kind.height[i] - height) < fabsf(kind.height[level] - height))
					level = i;
			}
			piece.level = level;
			const float width = kind.width[level];
			// (how far it goes: a few of its lengths, toward where there is room)
			float far = (3 + 5 * Dice()) * width;
			bool right = Dice() < 0.5f;
			const float room = (right ? track.count - 2 - along : along - 1) * kCell - width * 0.5f;
			if (room < far * 0.6f)
				right = !right;
			const float room2 = (right ? track.count - 2 - along : along - 1) * kCell - width * 0.5f;
			far = max_c(width * 1.2f, min_c(far, room2));
			piece.right = right;
			const float landAlong = max_c(1.0f, min_c(track.count - 2.0f, along + (right ? far : -far) / kCell));
			piece.flyFrom = BPoint(bounds.left + (track.first + along + 0.5f) * kCell, startY + 1);
			piece.from = BPoint(bounds.left + (track.first + landAlong + 0.5f) * kCell,
				TrackHeight(track, landAlong, bounds) + 1);
			piece.gone = kind.height[level] * (1.0f + 2.0f * Dice());
			piece.walkStay = 0.7f + 0.6f * Dice();
			piece.fromLevel = (int)(Dice() * 5) % 5;
			piece.walk = kFlyingOff;
			piece.walkTime = 0;
			AddSplash(piece.flyFrom.x, piece.flyFrom.y, width * (0.5f + 0.4f * Dice()), (int)(Dice() * 5) % 5);
		}
		const float t = min_c(1.0f, piece.walkTime / piece.walkStay);
		const float width = kind.width[piece.level], height = kind.height[piece.level];
		const float run = piece.from.x - piece.flyFrom.x;
		const float fall = piece.from.y - piece.flyFrom.y;
		const float way = run >= 0 ? 1.0f : -1.0f;
		const float arch = 4 * piece.gone * t * (1 - t);
		const float x = piece.flyFrom.x + run * t, y = piece.flyFrom.y + fall * t - arch;
		// (nose up as it rises, down as it falls)
		const float climb = 4 * piece.gone * (1 - 2 * t) - fall;
		piece.tilt = -way * max_c(-1.1f, min_c(1.1f, atan2f(climb, max_c(1.0f, fabsf(run)))));
		piece.right = run >= 0;
		piece.pose = (int)(piece.walkTime * 14) % 8;
		piece.sink = 0;
		piece.fade = 1;
		// (turned about its middle, not its foot)
		const float c = cosf(piece.tilt), n = sinf(piece.tilt);
		Tilt(piece, kind, BPoint(x - n * height / 2, y + c * height / 2));
		piece.size = 0.0005f;
		(void)width;
		if (piece.walkTime >= piece.walkStay) {
			AddSplash(piece.from.x, piece.from.y, kind.width[piece.level] * (0.5f + 0.4f * Dice()), piece.fromLevel);
			WaterDisturbed(piece.from.x, piece.from.y, kind.width[piece.level]);
			piece.walk = kHidden;
			piece.walkTime = 0;
			piece.walkStay = 1 + (100 - mine[kSleeps]) * 0.12f * (0.4f + 0.6f * Dice());
			piece.shown = BRect();
		}
	}

	// BeZilla goes under: a splash where it dives (its sinking is the walkers' own)
	void Dive(Piece& piece, const Kind& kind, const Track& track, BRect bounds, float y, float height)
	{
		piece.walk = kSinking;
		AddSplash(bounds.left + (track.first + piece.along + 0.5f) * kCell, y + 1, height * 0.38f, 1);
		(void)kind;
	}

	// BeZilla's wake: two trails spreading out behind it on the water, with small waves running out along them
	void DrawWake(BView* view, const Piece& piece, const Track& track, BRect bounds)
	{
		const float width = piece.shown.Width(), way = piece.right ? -1.0f : 1.0f;      // (behind it)
		const float x = (piece.shown.left + piece.shown.right) / 2 + way * width * 0.05f;
		const float y = TrackHeight(track, piece.along, bounds) + 1;
		view->PushState();
		view->SetDrawingMode(B_OP_ALPHA);
		view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		view->SetPenSize(max_c(1.0f, width * 0.012f));
		const float run = fmodf(piece.walkTime * 1.1f + piece.number * 0.37f, 1.0f);
		for (int side = -1; side <= 1; side += 2) {
			for (int k = 0; k < 7; k++) {
				const float t = (k + run) / 7.0f;
				const float length = width * 1.35f;
				const BPoint at(x + way * t * length, y + side * t * width * 0.11f + (side > 0 ? width * 0.015f : 0));
				view->SetHighColor(235, 248, 255, (uint8)(190 * (1 - t) * (1 - piece.sink)));
				view->StrokeLine(at, BPoint(at.x + way * width * (0.07f + 0.07f * t), at.y + side * width * 0.012f));
				view->StrokeArc(at, width * (0.025f + 0.05f * t), width * (0.012f + 0.022f * t), side > 0 ? 200 : 20, 140);
			}
		}
		// (foam where the water parts at its neck)
		view->SetHighColor(255, 255, 255, (uint8)(160 * (1 - piece.sink)));
		view->FillEllipse(BPoint(x - way * width * 0.22f, y), width * 0.07f, width * 0.018f);
		view->FillEllipse(BPoint(x + way * width * 0.02f, y + 1), width * 0.09f, width * 0.016f);
		view->PopState();
	}

	// the walker's picture as it is now, turned by its slope about the middle of its foot, which is put at `feet`;
	// piece.shown is where the turned picture goes
	void Tilt(Piece& piece, const Kind& kind, BPoint feet)
	{
		Kind& pictures = fKinds[piece.kind];
		const int index = piece.level * kind.frameCount + piece.pose;
		if (pictures.pictures[index] == NULL) {
			pictures.pictures[index] = Scaled(pictures.originals[piece.pose], (int)kind.width[piece.level],
				(int)kind.height[piece.level], 1.0f);
		}
		if (pictures.pictures[index] == NULL) {
			piece.shown = BRect();
			return;
		}
		// (a surfer whose "looks" choice is 1 is turned the other way round: it faces the way it comes from)
		bool mirror = kind.turns && piece.right;
		if (Surfs(kind) && Mine(kind)[kLooks] == 1)
			mirror = !mirror;
		const BBitmap* source = mirror
			? Mirrored(pictures.pictures[index], pictures.mirrors[index]) : pictures.pictures[index];
		const int width = source->Bounds().IntegerWidth() + 1, height = source->Bounds().IntegerHeight() + 1;
		const float c = cosf(piece.tilt), n = sinf(piece.tilt);
		// the corners' places, from the feet
		float left = 0, right = 0, top = 0, foot = 0;
		for (int i = 0; i < 4; i++) {
			const float x = (i & 1) != 0 ? width / 2.0f : -width / 2.0f;
			const float y = (i & 2) != 0 ? 0.0f : -(float)height;
			const float tx = x * c - y * n, ty = x * n + y * c;
			if (i == 0) {
				left = right = tx;
				top = foot = ty;
			}
			left = min_c(left, tx);
			right = max_c(right, tx);
			top = min_c(top, ty);
			foot = max_c(foot, ty);
		}
		const float x0 = floorf(feet.x + left), y0 = floorf(feet.y + top);
		const int w = (int)ceilf(feet.x + right) - (int)x0, h = (int)ceilf(feet.y + foot) - (int)y0;
		if (piece.tilted == NULL || piece.tilted->Bounds().IntegerWidth() + 1 < w
			|| piece.tilted->Bounds().IntegerHeight() + 1 < h) {
			// (room for any slope at the largest size)
			const int side = (int)ceilf(hypotf(kind.width[kind.levels - 1], kind.height[kind.levels - 1])) + 4;
			delete piece.tilted;
			piece.tilted = new BBitmap(BRect(0, 0, max_c(side, w) - 1, max_c(side, h) - 1), B_RGBA32);
			if (piece.tilted->InitCheck() != B_OK) {
				delete piece.tilted;
				piece.tilted = NULL;
				piece.shown = BRect();
				return;
			}
		}
		for (int y = 0; y < h; y++) {
			uint8* out = (uint8*)piece.tilted->Bits() + y * piece.tilted->BytesPerRow();
			const float dy = y0 + y + 0.5f - feet.y;
			for (int x = 0; x < w; x++, out += 4) {
				// where in the picture this comes from
				const float dx = x0 + x + 0.5f - feet.x;
				const float u = dx * c + dy * n + width / 2.0f - 0.5f;
				const float v = -dx * n + dy * c + height - 0.5f;
				const int u0 = (int)floorf(u), v0 = (int)floorf(v);
				const float fu = u - u0, fv = v - v0;
				float color[3] = { 0, 0, 0 }, alpha = 0;
				for (int i = 0; i < 4; i++) {		// (colors weighted by their opacity)
					const int px = u0 + (i & 1), py = v0 + (i >> 1);
					if (px < 0 || py < 0 || px >= width || py >= height)
						continue;
					const uint8* at = (const uint8*)source->Bits() + py * source->BytesPerRow() + px * 4;
					const float a = ((i & 1) != 0 ? fu : 1 - fu) * ((i >> 1) != 0 ? fv : 1 - fv) * at[3];
					alpha += a;
					for (int k = 0; k < 3; k++)
						color[k] += a * at[k];
				}
				for (int k = 0; k < 3; k++)
					out[k] = alpha > 0 ? (uint8)(color[k] / alpha + 0.5f) : 0;
				out[3] = (uint8)min_c(255.0f, alpha * piece.fade + 0.5f);
			}
		}
		piece.shown.Set(x0, y0, x0 + w - 1, y0 + h - 1);
	}

	// a walker, but only what of it is above the line it is on: the rest is behind that
	void DrawWalker(BView* view, const Piece& piece)
	{
		const Kind& kind = fKinds[piece.kind];
		int ways = 0;
		const Track* tracks = Ways(kind, ways);
		if (piece.track < 0 || piece.track >= ways || piece.tilted == NULL)
			return;
		const Track& track = tracks[piece.track];
		const bool swims = kind.gait == kGaitSwim;
		const BRect bounds = view->Bounds();
		BRegion above;
		for (float x = piece.shown.left; x <= piece.shown.right; x += 2) {
			const float along = (x + 1 - bounds.left) / kCell - 0.5f - track.first;
			const float line = TrackHeight(track, along, bounds);
			// (out in the open, a little below the line shows too, so that uneven ground does not cut its paws off)
			const float lowest = line + (Surfs(kind) ? piece.shown.Height() : swims ? 0 : max_c(0.0f, 1 - piece.sink * 4) * piece.shown.Height() * 0.05f);
			if (lowest > piece.shown.top)
				above.Include(BRect(x, piece.shown.top, x + 1, min_c(lowest, piece.shown.bottom)));
		}
		view->PushState();
		if (piece.walk != kFlyingOff && !piece.held && piece.walk != kFalling)
			view->ConstrainClippingRegion(&above);
		view->DrawBitmap(piece.tilted, piece.shown.OffsetToCopy(B_ORIGIN), piece.shown);
		view->PopState();
		if (swims && Surfs(kind) && piece.sink < 0.6f && piece.walk != kFlyingOff && !piece.held && piece.walk != kFalling)
			DrawWave(view, piece, track, bounds);
		else if (swims && piece.sink < 0.6f && piece.walk != kFlyingOff && !piece.held && piece.walk != kFalling) {
			if (Monster(kind) && piece.walk == kWalking)
				DrawWake(view, piece, track, bounds);
			// rings on the water round it, spreading
			const BPoint middle((piece.shown.left + piece.shown.right) / 2,
				TrackHeight(track, piece.along, bounds) + 1);
			const float across = piece.shown.Width() * 0.45f;
			view->PushState();
			for (int ring = 0; ring < 2; ring++) {
				const float part = fmodf(piece.walkTime * 0.5f + ring * 0.5f + piece.number * 0.3f, 1.0f);
				view->SetHighColor(235, 248, 255, (uint8)(150 * (1 - part) * (1 - piece.sink)));
				view->StrokeEllipse(middle, across * (0.9f + 0.7f * part), across * (0.09f + 0.08f * part));
			}
			view->PopState();
		}
	}

	// A drop of water in the air: a tear, its round head going first and its tail drawn out behind it, along the way it moves
	// (vx, vy: how it moves, on the screen, down is above 0), see-through, with a small light spot on the head. size: how
	// wide, in pixels; alpha: how strongly it shows
	static void DrawDrop(BView* view, BPoint at, float size, float vx, float vy, uint8 alpha)
	{
		const float r = size * 0.5f;
		float length = sqrtf(vx * vx + vy * vy);
		if (length < 0.001f) {
			vx = 0;
			vy = 1;
			length = 1;
		}
		const float tx = -vx / length, ty = -vy / length;			// (behind it)
		const BPoint tip(at.x + tx * size * 1.9f, at.y + ty * size * 1.9f);
		const float px = -ty * r * 0.92f, py = tx * r * 0.92f;		// (across it)
		const BPoint base(at.x + tx * r * 0.35f, at.y + ty * r * 0.35f);
		view->SetHighColor(190, 225, 245, alpha);
		view->FillTriangle(tip, BPoint(base.x + px, base.y + py), BPoint(base.x - px, base.y - py));
		view->FillEllipse(at, r, r);
		view->SetHighColor(255, 255, 255, (uint8)(alpha * 0.8f));
		view->FillEllipse(BPoint(at.x - vx / length * r * 0.35f - r * 0.1f, at.y - vy / length * r * 0.35f - r * 0.2f),
			r * 0.28f, r * 0.22f);
	}

	// the surfers: a swimmer that rides a wave, with spray at its board's tail and a wake behind it
	static bool Surfs(const Kind& kind)
	{
		return kind.gait == kGaitSwim && (kind.creature == kGnome || kind.creature == kNetSurf);
	}

	// a surfer's choices: the angle of its board (the "peeks" value, 50: as drawn; above: the nose up, below: down, a degree each),
	// and how high above the water it rides (the "hides" value: 20 is on the water, 100 is 12% of its height above)
	float SurfAngle(const Kind& kind) const
	{
		return (Mine(kind)[kPeeks] - 50) * (float)M_PI / 180.0f;
	}

	float SurfLift(const Kind& kind) const
	{
		// (20: the board on the water; below it, a little in; at 100, 12% of its height above)
		return (Mine(kind)[kHides] - 20) / 100.0f * 0.15f;
	}

	// how far past its picture something is drawn (or taken away) on the water: rings round a swimmer, the wave and wake of a
	// surfer
	static float WaterMargin(const Kind& kind, float width)
	{
		return Surfs(kind) ? width * 0.95f : Monster(kind) ? width * 1.5f : kind.gait == kGaitSwim ? width * 0.35f : 0.0f;
	}

	// A surfer's run: straight along its stretch of water, from one end to the other, at the pace it has. Where the recognition
	// map says something is in the way at the far end (land, a person, a tree, a building, a mountain) it jumps off the water in
	// a flip and turns back; where the water only ends it carves round in a sheet of spray; at the screen's edge it rides out of
	// sight, to come in again after a while. Now and then it jumps a wave on the way. False: it is out of sight.
	bool SurfRun(Piece& piece, const Kind& kind, const Track& track, BRect bounds, float passed, float height, float& lift,
		float& spin)
	{
		const float half = max_c(2.0f, kind.width[piece.level] * 0.5f / kCell);
		const int far = piece.right ? 1 : 0;
		const bool edge = track.beyond[far] == kMapEdge;
		const float ahead = piece.right ? track.count - piece.along : piece.along;
		const float dir = piece.right ? 1.0f : -1.0f;
		const float x = bounds.left + (track.first + piece.along + 0.5f) * kCell;
		const float water = TrackHeight(track, piece.along, bounds) + 1;
		if (piece.jump > 0) {
			piece.jump += passed / (piece.jumpKind == 1 ? 1.5f : 1.0f);
			if (piece.jump >= 1) {
				// down again, in a splash
				AddSplash(x, water, height * 0.5f, piece.jumpKind == 1 ? 2 : 1);
				piece.jump = 0;
				if (piece.jumpKind == 1)
					piece.right = !piece.right;
				piece.nextTrick = 4 + 5 * Dice();
			} else {
				const float t = piece.jump;
				lift = sinf((float)M_PI * t) * height * (piece.jumpKind == 1 ? 0.9f : 0.4f);
				// (a flip turns the whole way round; over a wave it only pitches a little)
				spin = piece.jumpKind == 1 ? -dir * 2.0f * (float)M_PI * t : -dir * 0.35f * sinf(2.0f * (float)M_PI * t);
			}
		} else if (edge && ahead < -half * 1.2f) {
			// (out at the edge: gone, and back after a while)
			piece.walk = kHidden;
			piece.walkTime = 0;
			piece.walkStay = 5 + 10 * Dice();
			piece.shown = BRect();
			return false;
		} else if (!edge && ahead < half * 2.6f) {
			const int what = track.beyond[far];
			if (what == kMapMountain || what == kMapBuilding || what == kMapTree || what == kMapGround
					|| what == kMapPerson) {
				piece.jump = 0.001f;
				piece.jumpKind = 1;
			} else {
				// (the wave ends with nothing in the way: round it goes, in spray)
				AddSplash(x, water, height * 0.7f, 4);
				piece.right = !piece.right;
			}
		} else {
			piece.nextTrick -= passed;
			if (piece.nextTrick <= 0) {
				if (ahead > half * 8 && Dice() < 0.8f) {
					piece.jump = 0.001f;
					piece.jumpKind = 0;
				} else
					piece.nextTrick = 2;
			}
		}
		const float low = track.beyond[0] == kMapEdge ? -half * 3 : 1.0f;
		const float high = track.beyond[1] == kMapEdge ? track.count - 1 + half * 3 : track.count - 2.0f;
		piece.along = max_c(low, min_c(high, piece.along));
		return true;
	}

	// A surfer throws spray off its board's tail now and then as it rides along
	void Spray(Piece& piece, const Kind& kind, BRect bounds, float passed)
	{
		if (piece.walk != kWalking || piece.held || !piece.shown.IsValid() || piece.sink > 0.4f || piece.track < 0)
			return;
		int ways = 0;
		const Track* tracks = Ways(kind, ways);
		if (piece.track >= ways || Dice() >= passed * 2.4f)
			return;
		const float width = piece.shown.Width();
		const float x = piece.right ? piece.shown.left + width * 0.22f : piece.shown.right - width * 0.22f;
		AddSplash(x, TrackHeight(tracks[piece.track], piece.along, bounds) + 1, width * 0.28f, 1, piece.right ? 1 : -1);
	}

	// What a surfer leaves on the water it rides on: a patch of foam where the board runs, a V of wake spreading behind it, and
	// ripples going out behind its tail, all soft and fading
	void DrawWave(BView* view, const Piece& piece, const Track& track, BRect bounds)
	{
		const float width = piece.shown.Width();
		const float water = TrackHeight(track, piece.along, bounds) + 1;
		const float dir = piece.right ? 1.0f : -1.0f;
		const float middle = (piece.shown.left + piece.shown.right) / 2;
		const float t = piece.walkTime;
		const float tail = middle - dir * width * 0.38f;
		view->PushState();
		view->SetDrawingMode(B_OP_ALPHA);
		view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		// the foam where the board cuts the water
		view->SetHighColor(240, 250, 255, 70);
		view->FillEllipse(BPoint(middle, water), width * 0.36f, width * 0.045f);
		// the wake: two arms spreading behind the tail, fainter and wider with the distance, a little wavy
		view->SetPenSize(1);
		for (int arm = -1; arm <= 1; arm += 2) {
			BPoint last(tail, water);
			for (int i = 1; i <= 12; i++) {
				const float part = i / 12.0f;
				const float x = tail - dir * width * 1.3f * part;
				const float y = water + arm * width * 0.17f * part + sinf(t * 3.0f + i * 0.9f + arm) * width * 0.008f;
				view->SetHighColor(235, 248, 255, (uint8)(110 * (1 - part) * (1 - part * 0.3f)));
				view->StrokeLine(last, BPoint(x, y));
				last = BPoint(x, y);
			}
		}
		// the trail between them, broken
		for (int i = 1; i <= 8; i++) {
			const float part = i / 8.0f;
			if (((i + (int)(t * 4.0f)) & 1) != 0)
				continue;
			view->SetHighColor(235, 248, 255, (uint8)(80 * (1 - part)));
			view->StrokeLine(BPoint(tail - dir * width * (0.1f + 0.9f * part), water),
				BPoint(tail - dir * width * (0.1f + 0.9f * part + 0.07f), water));
		}
		// ripples spreading behind the tail
		for (int ring = 0; ring < 3; ring++) {
			const float part = fmodf(t * 0.9f + ring / 3.0f, 1.0f);
			view->SetHighColor(235, 248, 255, (uint8)(110 * (1 - part)));
			view->StrokeEllipse(BPoint(tail - dir * width * (0.15f + 0.55f * part), water + 1),
				width * (0.05f + 0.18f * part), width * (0.012f + 0.035f * part));
		}
		view->PopState();
	}

	// the order they are drawn in: those that keep their size first, then the far ones, the nearest last
	void Order()
	{
		for (int i = 0; i < fPieceCount; i++) {
			const float size = OrderKey(fPieces[i]);
			int at = i;
			while (at > 0 && OrderKey(fPieces[fOrder[at - 1]]) > size) {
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
		for (int i = 0; i < fPieceCount; i++) {
			delete fPieces[i].shadow;
			delete fPieces[i].tilted;
			delete fPieces[i].turned;
		}
		fPieceCount = 0;
		fSplashCount = 0;
		fGrabbed = -1;
		fBeamRect = BRect();
	}

	void Clear()
	{
		ClearPieces();
		fWalkers = false;
		for (int i = 0; i < fKindCount; i++) {
			for (int j = 0; j < fKinds[i].levels * fKinds[i].frameCount; j++) {
				delete fKinds[i].pictures[j];
				delete[] fKinds[i].shades[j];
				delete fKinds[i].mirrors[j];
			}
			delete[] fKinds[i].pictures;
			delete[] fKinds[i].shades;
			delete[] fKinds[i].mirrors;
			for (int j = 0; j < fKinds[i].frameCount && fKinds[i].originals != NULL; j++)
				delete fKinds[i].originals[j];
			delete[] fKinds[i].originals;
			for (int j = 0; j < kPoses; j++) {
				delete fKinds[i].source[j];
				delete fKinds[i].fine[j];
				for (int size = 0; size < kRestSizes; size++) {
					delete fKinds[i].rest[size][j];
					delete fKinds[i].turned[size][j];
				}
			}
		}
		fKindCount = 0;
	}

	bool WalkersDiffer(const Options& options, int field) const
	{
		for (int i = 0; i < kWalkers; i++) {
			if (options.walker[i][field] != fOptions.walker[i][field])
				return true;
		}
		return false;
	}

	// whether another scene is chosen than the one shown, or none, or other choices are made for it
	void Look(BView* view)
	{
		Options options;
		const BString folder = Current(&options);
		const bool other = folder != fFolder;
		bool flyCounts = false;
		for (int i = 0; i < 7; i++)
			flyCounts |= options.flyCount[i] != fOptions.flyCount[i];
		const bool counts = flyCounts || options.birdCount != fOptions.birdCount || options.cloudCount != fOptions.cloudCount
			|| WalkersDiffer(options, kCount);
		const bool seen = options.showBirds != fOptions.showBirds || options.showClouds != fOptions.showClouds
			|| options.shadowBirds != fOptions.shadowBirds || options.shadowClouds != fOptions.shadowClouds
			|| options.shadowDog != fOptions.shadowDog || options.shadowStrength != fOptions.shadowStrength
			|| options.understand != fOptions.understand || options.perchScene != fOptions.perchScene;
		if (options.shadowStrength != fOptions.shadowStrength || options.shadowBirds != fOptions.shadowBirds
			|| options.shadowClouds != fOptions.shadowClouds || options.shadowDog != fOptions.shadowDog
			|| options.understand != fOptions.understand || options.perchScene != fOptions.perchScene)
			fSampled = 0;		// (the wallpaper is looked over anew)
		// (the pictures are made at their sizes; clouds that come nearer need them at many)
		const bool sizes = (options.cloudZ != 0) != (fOptions.cloudZ != 0) || options.birdSize != fOptions.birdSize
			|| options.cloudSize != fOptions.cloudSize || options.showBirds != fOptions.showBirds
			|| options.showDove != fOptions.showDove || options.showCardinal != fOptions.showCardinal
			|| options.showButterfly != fOptions.showButterfly || options.showUfo != fOptions.showUfo
			|| options.showPlane != fOptions.showPlane || options.showPaperPlane != fOptions.showPaperPlane || WalkersDiffer(options, kShow) || WalkersDiffer(options, kSize);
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
			fSampled = 0;		// (walkers need the wallpaper's lines anew)
			fWallpaperHash = 0;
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
		// (birds and doves each get the number asked; a creature's lines share it as the scene shares its own)
		static const int shares[8] = { 0, 1, kCardinal, kButterfly, kUfo, kPlane, kPaperPlane, -1 };		// (the last: the clouds)
		for (int turn = 0; turn < 8; turn++) {
			const int share = shares[turn];
			const int group = share >= 0 ? kBirds : kClouds;
			const int wanted = group == kBirds ? (fOptions.flyCount[turn] >= 0 ? fOptions.flyCount[turn] : fOptions.birdCount)
				: fOptions.cloudCount;
			if (wanted < 0)
				continue;
			int own = 0;
			for (int i = 0; i < fKindCount; i++) {
				if (fKinds[i].group == group && !fKinds[i].walks && (group != kBirds || fKinds[i].creature == share)) {
					own += fKinds[i].count;
					take[i] = 0;
				}
			}
			for (int k = 0; k < wanted && own > 0; k++) {
				int best = -1;
				float most = 0;
				for (int i = 0; i < fKindCount; i++) {
					if (fKinds[i].group != group || fKinds[i].walks || (group == kBirds && fKinds[i].creature != share))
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
			const int count = kind.walks ? Mine(kind)[kCount] : take[line];
			for (int i = 0; i < count && fPieceCount < kMaxPieces; i++) {
				Piece& piece = fPieces[fPieceCount];
				fOrder[fPieceCount] = fPieceCount;
				fPieceCount++;
				const int in = deep ? before[kind.group]++ : i;
				piece.kind = line;
				piece.trailCount = 0;
				piece.trailLast = BPoint(-1, -1);
				piece.trailRect = BRect();
				piece.frame = in * 3;
				piece.shown = BRect();
				piece.shade = BRect();
				piece.shadow = NULL;
				piece.tilted = NULL;
				piece.turned = NULL;
				piece.turnedOn = false;
				piece.aimed = false;
				piece.heading = 0;
				piece.tilt = 0;
				piece.level = 0;
				piece.size = 0;
				piece.number = in;
				piece.flights = 0;
				piece.phase = kFlying;
				piece.window = -1;
				piece.right = false;
				piece.walk = kHidden;
				piece.held = false;
				piece.cooldown = 0;
				piece.hurry = 0;
				piece.chasing = -1;
				piece.fleeing = -1;
				piece.fleeTime = 0;
				piece.nudge = piece.nudgeV = piece.velocity = BPoint(0, 0);
				piece.thrown = false;
				piece.flung = false;
				piece.spin = 0;
				piece.ufo = false;
				piece.carrying = false;
				piece.carrier = -1;
				piece.hoverTarget = -1;
				piece.beam = 0;
				piece.fallSpeed = 0;
				piece.bounces = 0;
				piece.walkTime = 0;
				piece.walkStay = 1 + 3 * i;
				piece.gone = 0;
				piece.track = -1;
				piece.pose = 0;
				piece.fade = 1;
				piece.restSize = 0;
				piece.lines = 0;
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
			bool turns = false, walks = false;
			int gait = kGaitWalk;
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
				else if (strcmp(option, "walks=ground") == 0 || strcmp(option, "walks=water") == 0)
					walks = true;
				else if (strncmp(option, "gait=", 5) == 0)
				{
					static const char* const gaits[9] = { "walk", "hop", "leap", "waddle", "play", "sit", "swim",
						"flutter", "jump" };
					for (int i = 0; i < 9; i++) {
						if (strcmp(option + 5, gaits[i]) == 0)
							gait = i;
					}
				}
				else if (strcmp(option, "faces=left") == 0)
					turns = true;
				else if (strncmp(option, "group=", 6) == 0)
					group = strcmp(option + 6, "bird") == 0 ? kBirds : strcmp(option + 6, "cloud") == 0 ? kClouds : kOther;
				else if (strncmp(option, "fade=", 5) == 0)
					fade = max_c(0.05, min_c(1.0, atof(option + 5)));
			}
			if (group == kBirds && !WantsCreature(which))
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
			const bool deep = !walks && from > 0 && to > from * 1.05f;
			Kind& kind = fKinds[fKindCount];
			kind.frameCount = frames;
			// (a cloud that comes nearer or goes away: from half its size to one and a half times it)
			const bool volume = !deep && group == kClouds && fOptions.cloudZ != 0;
			kind.deep = deep;
			// (fewer steps for large clouds, which take much memory)
			const float chosen = (walks ? fOptions.walker[WalkerIndex(which)][kSize]
				: group == kBirds ? fOptions.birdSize
				: group == kClouds ? fOptions.cloudSize : 100) / 100.0f;
			scale *= chosen;
			from *= chosen;
			to *= chosen;
			kind.walks = walks;
			kind.creature = which;
			kind.gait = gait;
			if (walks)
				fWalkers = true;
			kind.levels = deep || walks ? kLevels : volume ? (chosen > 1.3f ? kFlatLevels / 2 : kFlatLevels) : 1;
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
			memset(kind.restHeight, 0, sizeof(kind.restHeight));
			for (int i = 0; i < kPoses; i++) {
				static const char* const names[kPoses] = { "/perch.png", "/perch2.png", "/perch3.png", "/perch4.png",
					"/perch5.png", "/perch6.png", "/perch7.png", "/perch8.png" };
				BString file(fFolder);
				file << "/" << name << names[i];
				kind.source[i] = deep ? BTranslationUtils::GetBitmapFile(file.String()) : NULL;
				BString fine(fFolder);
				fine << "/" << name << "/feather" << names[i];
				kind.fine[i] = deep ? BTranslationUtils::GetBitmapFile(fine.String()) : NULL;
				for (int size = 0; size < kRestSizes; size++) {
					kind.rest[size][i] = NULL;
					kind.turned[size][i] = NULL;
				}
			}
			bool whole = true;
			for (int level = 0; level < kind.levels; level++) {
				// (the sizes in equal steps of proportion; the far ones faint, as through haze)
				const float part = kind.levels > 1 ? (float)level / (kind.levels - 1) : 1.0f;
				const float size = deep || walks ? from * powf(to / from, part)
					: volume ? scale * 0.5f * powf(3.0f, part) : scale;
				// (it fades in from far off, and out as it passes)
				const float seen = volume ? min_c(1.0f, min_c(level + 1, kind.levels - level) * 5.0f / kind.levels)
					: deep ? 0.4f + 0.6f * part : 1.0f;
				for (int i = 0; i < frames; i++) {
					const int width = max_c(1, min_c(4096, (int)((source[i]->Bounds().Width() + 1) * size)));
					const int height = max_c(1, min_c(4096, (int)((source[i]->Bounds().Height() + 1) * size)));
					BBitmap* picture = NULL;
					if (walks) {
						// (made by WalkerPicture(); here only its size is noted)
						if (i == 0) {
							kind.width[level] = width;
							kind.height[level] = height;
						}
						kind.pictures[level * frames + i] = NULL;
						continue;
					}
					if (bytes < 192 * 1024 * 1024)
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
			kind.originals = NULL;
			if (walks) {
				kind.originals = new BBitmap*[frames];
				memcpy(kind.originals, source, frames * sizeof(BBitmap*));
			}
			for (int i = 0; i < frames; i++) {
				if (!walks)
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
	BBitmap* fPuffs[3][10];		// the cotton of a contrail
	SnakeDistort fDistort;		// Wallpaper Distort
	bigtime_t fDistortLast;
	Track fTracks[kMostTracks];
	int fTrackCount;
	Splash fSplashes[kMostSplashes];
	int fSplashCount;
	int fGrabbed;				// the piece carried by the pointer, or -1
	enum { kTrail = 16 };
	BPoint fTrailPoint[kTrail];
	bigtime_t fTrailTime[kTrail];
	int fTrailCount;
	BRect fBeamRect;			// where the UFOs' beams are, to be drawn again
	BPoint fCursor;
	BPoint fCursorBefore;
	BPoint fGrabStart;
	bool fCoverClouds;			// the map is known: clouds go behind whatever is not sky
	bool fWalkers;				// the scene shown has pieces on foot
	Track fWaters[kMostTracks];	// lines across the wallpaper's water
	int fWaterCount;
	uint32 fLines;				// counts the finding of the lines anew
	uint32 fMapKey;				// tells the picture shown now, for its map
	uint32 fMapWanted;			// a picture whose map is to be made, or 0
	bigtime_t fMapWantedSince;
	uint32 fMapRunning;			// the one being made
	uint32 fMapFailed;
	thread_id fHelper;
	bigtime_t fHelperLooked;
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
