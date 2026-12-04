// SnakeSpaceGame: "Desktop Portals (a space game)", an animated doodle of SnakeTracker (64-bit only, C++17).
//
// A window as big as the screen, over the desktop, with a picture of the desktop as its backdrop: the player's ship flies
// forward through a winding tube of grid, which bends up, down and round, and has to follow it and to get through the round
// holes of the grid walls that come at it. Arrow keys
// (and W A S D) steer, the left mouse button (or Space) fires lasers, the right mouse button holds a brake, Enter goes on from the crash place (R starts over)
// after a crash, Esc quits and shows the desktop.
//
// By turns the tube opens to the desktop's open space and to a flight among mountains of flat triangles, which ends at a
// tunnel's mouth in one of them. Now and then UFOs attack from behind (Up and Down then move the ship farther and nearer); in the open space a big one holds a
// captive doodle in its beam.
// Phase 1: the ship, the tunnel, the walls, crashing, score. Phase 2: UFOs that come in, fire plasma at the ship (three shields)
// and can be shot down; the lasers stop at the grid walls. (Phase 3: the recognition engine
// shaping the walls and helping the ship, from the maps SnakeTracker makes of the wallpaper.)
#include <AppFileInfo.h>
#include <File.h>
#include <Application.h>
#include <Bitmap.h>
#include <Cursor.h>
#include <TranslationUtils.h>
#include <Roster.h>
#include <Path.h>
#include <Entry.h>
#include <Directory.h>
#include <Font.h>
#include <IconUtils.h>
#include <InterfaceDefs.h>
#include <Locker.h>
#include <MediaDefs.h>
#include <MediaFile.h>
#include <MediaTrack.h>
#include <MessageRunner.h>
#include <OS.h>
#include <Screen.h>
#include <SoundPlayer.h>
#include <String.h>
#include <View.h>
#include <Window.h>
#include <WindowInfo.h>

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <vector>


static const char* const kGameSignature = "application/x-vnd.snaketracker-spacegame";
static const uint32 kMsgTick = 'sgTk';

// ---- the world (units are arbitrary: the tunnel is 3.2 wide and 1.8 high; the ship flies at depth 0) ----
static const float kTubeBase = 1.8f;       // the radius of the tube (it winds: its middle is Center(), a place that depends on the way gone)
static const float kSqueezeRadius = 0.95f; // ... and in a squeeze passage
static const int kLevels = 6;
static const int kRingSides = 32;
static const float kShipHalf = 0.22f;       // the ship's size, as it counts for crashing
static const float kCameraBack = 3.4f;      // the camera is this far behind the ship's plane
static const float kFarPlane = 70.0f;
static const float kWallSpacing = 30.0f;       // the least way between walls (a random amount is added)
static const float kWallExtra = 20.0f;

struct Wall {
	float z;
	float gapX, gapY, gapR;     // the hole, from the middle of the tube at the wall's place, and its radius
	bool judged;
	bool gate;                  // the mouth of a new tube, after the open space
};

struct Squeeze {                // a stretch of the way where the tube narrows (u: the way gone)
	float from, to;
};

struct Spike {                  // a spike that grows from the tube's wall toward the middle
	float z, angle, length;
};

struct Ufo {
	float ox, oy, z;            // from the middle of the tube at its place, and the distance ahead of the ship
	float phase, fireWait, flash;
	float hold, size;           // the distance it keeps ahead of the ship, and how big it is drawn
	float zig, zigWait;         // now and then it zig-zags: how much of that is left, and how long till the next
	bool rear = false;          // it came from behind (ox: its side of the ship)
	bool leaving = false;       // off into the distance
	bool boss = false;          // the big one of the open space, which holds a captive in its beam and does not shoot
	int doodle = 0;             // ... which one
	float away = 0;             // how long it has been leaving
	bool elusive = false;       // the big one where it cannot be hit: it slips out of the way of every laser
	bool wing = false;          // the one that flies with it, and shoots for it
	int escort = -1;            // in the open space: one of those that fly before the big one and shield it (its place)
	float armor = 0;            // the big one in the open space: just hit, its field is up that long
	float dodgeX = 0, dodgeY = 0, toX = 0, toY = 0;      // how far it has slipped aside, and wants to
	float climb = 0;            // among the mountains: below 0, how far above its place it still is, coming in over the tops
	int hp;
};

struct Shot {                   // the plasma the UFOs fire (x, y: where, as for the ship)
	float x, y, z, vx, vy;
	bool rear = false;          // fired from behind: it goes forward, at vz
	float vz = 0;
};

struct OpenSpan {               // a stretch of the way where there is no tube, only the desktop (to: infinity while it lasts)
	float from, to;
};

struct Nova {                   // a supernova, far away
	float x, y, z, t, size;
	float angle, spin;          // how its ragged shell lies, and turns as it grows
	int shape;                  // which of the shells made at the start
	int photo;                  // the picture of a real remnant that it leaves (-1: none)
};

static const float kNovaLife = 5.0f;


// The supernovas' pictures. Their shells are made at the start from noise: a ragged ring of uneven brightness, filaments that
// run outward and clumps thrown off, each one different. Pictures of real remnants, when there are any in the folder "space"
// beside the program, join in. Both are added to the frame as light.
class NovaArt {
public:
	enum { kShapes = 4, kSide = 384, kMostPhotos = 6 };

	NovaArt()
		:
		fPhotos(0)
	{
		for (int i = 0; i < kShapes; i++)
			MakeShell(i);
		LoadPhotos();
	}

	~NovaArt()
	{
		for (int i = 0; i < fPhotos; i++)
			delete fPhoto[i];
	}

	int Photos() const { return fPhotos; }

	// the shell `shape`, its middle at (cx, cy) and reaching `radius`, turned by `angle`, in the colour given, added to `frame`
	void Shell(BBitmap* frame, int shape, float cx, float cy, float radius, float angle, rgb_color color, float strength) const
	{
		const uint8* map = &fShell[shape % kShapes][0];
		const int light = (int)(strength * 256);
		Walk(frame, cx, cy, radius, angle, [&](uint8* out, int u, int v) {
			const int amount = (map[v * kSide + u] * light) >> 8;
			Add(out, (color.blue * amount) >> 8, (color.green * amount) >> 8, (color.red * amount) >> 8);
		});
	}

	// a picture of a remnant, round at its edge, added to `frame`
	void Photo(BBitmap* frame, int which, float cx, float cy, float radius, float angle, float strength) const
	{
		if (which < 0 || which >= fPhotos)
			return;
		const uint8* bits = (const uint8*)fPhoto[which]->Bits();
		const int32 row = fPhoto[which]->BytesPerRow();
		const int light = (int)(strength * 256);
		Walk(frame, cx, cy, radius, angle, [&](uint8* out, int u, int v) {
			const uint8* in = bits + v * row + u * 4;
			const int amount = (fMask[v * kSide + u] * light) >> 8;
			Add(out, (in[0] * amount) >> 8, (in[1] * amount) >> 8, (in[2] * amount) >> 8);
		});
	}

	// a puff of smoke: a shell's ragged shape, thickened toward its middle, laid over the frame in the colour given
	void Smoke(BBitmap* frame, int shape, float cx, float cy, float radius, float angle, rgb_color color, float strength) const
	{
		const uint8* map = &fShell[shape % kShapes][0];
		const int thick = (int)(strength * 256);
		Walk(frame, cx, cy, radius, angle, [&](uint8* out, int u, int v) {
			int amount = (map[v * kSide + u] * 3) / 2 + (fGlow[v * kSide + u] * 3) / 4;
			amount = (std::min(255, amount) * thick) >> 8;
			out[0] = (uint8)(out[0] + (((color.blue - out[0]) * amount) >> 8));
			out[1] = (uint8)(out[1] + (((color.green - out[1]) * amount) >> 8));
			out[2] = (uint8)(out[2] + (((color.red - out[2]) * amount) >> 8));
		});
	}

	// a thin strip of flame from (x, y) along (dx, dy): the filaments of a supernova's shell drawn out along it and streaming
	// away, white and blue at the root, red toward the tip
	void Flame(BBitmap* frame, int shape, float x, float y, float dx, float dy, float length, float wide, float stream,
		float strength) const
	{
		if (length < 3 || wide < 1)
			return;
		const uint8* map = &fShell[shape % kShapes][0];
		const int width = (int)frame->Bounds().Width() + 1, height = (int)frame->Bounds().Height() + 1;
		const float ex = x + dx * length, ey = y + dy * length;
		const int x0 = std::max(0, (int)(std::min(x, ex) - wide)), x1 = std::min(width - 1, (int)(std::max(x, ex) + wide));
		const int y0 = std::max(0, (int)(std::min(y, ey) - wide)), y1 = std::min(height - 1, (int)(std::max(y, ey) + wide));
		const int shift = (int)(stream * kSide);
		for (int py = y0; py <= y1; py++) {
			uint8* out = (uint8*)frame->Bits() + py * frame->BytesPerRow() + x0 * 4;
			for (int px = x0; px <= x1; px++, out += 4) {
				const float ax = px - x, ay = py - y;
				const float along = (ax * dx + ay * dy) / length;
				if (along < 0 || along >= 1)
					continue;
				const float across = (ay * dx - ax * dy) / (wide * (1.0f - 0.55f * along));
				const float side = 1.0f - across * across;
				if (side <= 0)
					continue;
				// (the shell's picture, squeezed across and drawn out along: its knots become tongues of flame)
				const int tu = (int)(kSide * (0.5f + 0.3f * across));
				const int tv = (((int)(along * kSide * 0.42f) - shift) % kSide + kSide) % kSide;
				const float grain = map[tv * kSide + tu] / 255.0f;
				const float fade = (1.0f - along) * side;
				float light = fade * (0.42f + 1.5f * grain) * strength;
				const float core = std::max(0.0f, 1.0f - fabsf(across) * 2.2f) * std::max(0.0f, 1.0f - along * 3.2f) * strength;
				float red, green, blue;
				if (along < 0.38f) {
					const float k = along / 0.38f;
					red = 70 + 60 * k; green = 160 - 80 * k; blue = 255;
				} else {
					const float k = std::min(1.0f, (along - 0.38f) / 0.34f);
					red = 130 + 125 * k; green = 80 - 35 * k; blue = 255 - 215 * k;
					light *= 1.0f + 0.9f * k;       // (the red end is as bright to the eye as the blue)
				}
				Add(out, std::min(255, (int)(blue * light + 255 * core)), std::min(255, (int)(green * light + 245 * core)),
					std::min(255, (int)(red * light + 225 * core)));
			}
		}
	}

	// the flash at its heart: a round glow
	void Glow(BBitmap* frame, float cx, float cy, float radius, rgb_color color, float strength) const
	{
		const int light = (int)(strength * 256);
		Walk(frame, cx, cy, radius, 0, [&](uint8* out, int u, int v) {
			const int amount = (fGlow[v * kSide + u] * light) >> 8;
			Add(out, (color.blue * amount) >> 8, (color.green * amount) >> 8, (color.red * amount) >> 8);
		});
	}

private:
	static void Add(uint8* out, int blue, int green, int red)
	{
		out[0] = (uint8)std::min(255, out[0] + blue);
		out[1] = (uint8)std::min(255, out[1] + green);
		out[2] = (uint8)std::min(255, out[2] + red);
	}

	// calls `each` for every pixel of the frame that a square picture of kSide, turned and scaled to `radius`, lies on
	template<typename Each>
	static void Walk(BBitmap* frame, float cx, float cy, float radius, float angle, Each each)
	{
		if (radius < 2)
			return;
		const int width = (int)frame->Bounds().Width() + 1, height = (int)frame->Bounds().Height() + 1;
		const float reach = radius * 1.0f;
		const int x0 = std::max(0, (int)(cx - reach)), x1 = std::min(width - 1, (int)(cx + reach));
		const int y0 = std::max(0, (int)(cy - reach)), y1 = std::min(height - 1, (int)(cy + reach));
		const float step = kSide / (2.0f * radius);
		const int du = (int)(cosf(angle) * step * 65536), dv = (int)(-sinf(angle) * step * 65536);
		for (int y = y0; y <= y1; y++) {
			const float dx = x0 - cx, dy = y - cy;
			int u = (int)(((cosf(angle) * dx + sinf(angle) * dy) * step + kSide / 2) * 65536);
			int v = (int)(((-sinf(angle) * dx + cosf(angle) * dy) * step + kSide / 2) * 65536);
			uint8* out = (uint8*)frame->Bits() + y * frame->BytesPerRow() + x0 * 4;
			for (int x = x0; x <= x1; x++, out += 4, u += du, v += dv) {
				const int iu = u >> 16, iv = v >> 16;
				if ((unsigned)iu < (unsigned)kSide && (unsigned)iv < (unsigned)kSide)
					each(out, iu, iv);
			}
		}
	}

	static float Hash(int x, int y, int seed)
	{
		uint32 h = (uint32)x * 374761393u + (uint32)y * 668265263u + (uint32)seed * 2246822519u;
		h = (h ^ (h >> 13)) * 1274126177u;
		return ((h ^ (h >> 16)) & 0xffff) / 65535.0f;
	}

	static float Noise(float x, float y, int seed)
	{
		const int ix = (int)floorf(x), iy = (int)floorf(y);
		float fx = x - ix, fy = y - iy;
		fx = fx * fx * (3 - 2 * fx);
		fy = fy * fy * (3 - 2 * fy);
		const float a = Hash(ix, iy, seed), b = Hash(ix + 1, iy, seed), c = Hash(ix, iy + 1, seed), d = Hash(ix + 1, iy + 1, seed);
		return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
	}

	static float Cloudy(float x, float y, int seed)
	{
		return Noise(x, y, seed) * 0.55f + Noise(x * 2.1f, y * 2.1f, seed + 1) * 0.3f + Noise(x * 4.3f, y * 4.3f, seed + 2) * 0.15f;
	}

	void MakeShell(int shape)
	{
		fShell[shape].assign(kSide * kSide, 0);
		if (shape == 0) {
			fMask.assign(kSide * kSide, 0);
			fGlow.assign(kSide * kSide, 0);
		}
		const int seed = 17 + shape * 101 + (int)(system_time() % 1000);
		for (int y = 0; y < kSide; y++) {
			for (int x = 0; x < kSide; x++) {
				const float u = (x + 0.5f) / kSide * 2 - 1, v = (y + 0.5f) / kSide * 2 - 1;
				const float r = sqrtf(u * u + v * v);
				if (shape == 0) {
					const float in = std::max(0.0f, 1 - r);
					fGlow[y * kSide + x] = (uint8)(255 * std::min(1.0f, in * in * in * 1.6f + powf(in, 12) * 2));
					const float round = std::max(0.0f, std::min(1.0f, (0.98f - r) / 0.35f));
					fMask[y * kSide + x] = (uint8)(255 * round * round * (3 - 2 * round));
				}
				if (r >= 0.99f)
					continue;
				const float c = r > 0.001f ? u / r : 1, s = r > 0.001f ? v / r : 0;
				// the ring: its distance from the middle uneven, thick and thin, bright and faint
				const float edge = 0.56f + 0.26f * (Cloudy(c * 2.4f + 7, s * 2.4f + 7, seed) - 0.5f) * 1.6f;
				const float thick = 0.035f + 0.07f * Noise(c * 3.1f + 3, s * 3.1f + 3, seed + 5);
				const float off = (r - edge) / (r > edge ? thick * 0.7f : thick * 1.7f);
				const float grain = Cloudy(u * 9, v * 9, seed + 9);
				float light = expf(-off * off) * (0.15f + 1.7f * grain * grain);
				// filaments running outward, bent by the cloud
				const float bend = (Cloudy(u * 3.5f, v * 3.5f, seed + 13) - 0.5f) * 2.2f;
				const float streak = Noise((c + bend * 0.12f) * 15, (s + bend * 0.12f) * 15 + r * 1.5f, seed + 21);
				if (r < edge + 0.3f)
					light += powf(streak, 6) * 1.5f * std::min(1.0f, r * 2.2f) * std::min(1.0f, (edge + 0.3f - r) * 4);
				// knots thrown off, and a thin haze within
				const float knot = Noise(u * 19, v * 19, seed + 31);
				if (r < edge + 0.34f)
					light += powf(knot, 9) * 2.2f * std::min(1.0f, r * 3);
				if (r < edge)
					light += (1 - r / edge) * 0.16f + 0.3f * powf(Cloudy(u * 5, v * 5, seed + 41), 3);
				light *= std::min(1.0f, (0.99f - r) * 7);
				fShell[shape][y * kSide + x] = (uint8)(255 * std::min(1.0f, light));
			}
		}
		// (softened, so that the knots are not square when a shell is drawn large)
		for (int pass = 0; pass < 2; pass++) {
			const std::vector<uint8> sharp = fShell[shape];
			for (int y = 1; y < kSide - 1; y++) {
				for (int x = 1; x < kSide - 1; x++) {
					const uint8* at = &sharp[y * kSide + x];
					fShell[shape][y * kSide + x] = (uint8)((at[0] * 4 + (at[-1] + at[1] + at[-kSide] + at[kSide]) * 2
						+ at[-kSide - 1] + at[-kSide + 1] + at[kSide - 1] + at[kSide + 1] + 8) / 16);
				}
			}
		}
	}

	void LoadPhotos()
	{
		app_info info;
		BPath path;
		if (be_app == NULL || be_app->GetAppInfo(&info) != B_OK || path.SetTo(&info.ref) != B_OK || path.GetParent(&path) != B_OK
			|| path.Append("space") != B_OK)
			return;
		BDirectory folder(path.Path());
		BEntry entry;
		while (fPhotos < kMostPhotos && folder.InitCheck() == B_OK && folder.GetNextEntry(&entry) == B_OK) {
			BPath file;
			if (entry.GetPath(&file) != B_OK)
				continue;
			BBitmap* picture = BTranslationUtils::GetBitmapFile(file.Path());
			if (picture == NULL)
				continue;
			// made square, of the shells' size
			BBitmap* square = new BBitmap(BRect(0, 0, kSide - 1, kSide - 1), B_RGB32, true);
			BView* view = new BView(square->Bounds(), "photo", B_FOLLOW_NONE, 0);
			square->AddChild(view);
			square->Lock();
			const BRect all = picture->Bounds();
			const float side = std::min(all.Width(), all.Height());
			BRect middle(0, 0, side, side);
			middle.OffsetBy((all.Width() - side) / 2, (all.Height() - side) / 2);
			view->DrawBitmap(picture, middle, square->Bounds(), B_FILTER_BITMAP_BILINEAR);
			view->Sync();
			square->Unlock();
			delete picture;
			fPhoto[fPhotos++] = square;
		}
	}

	std::vector<uint8> fShell[kShapes];
	std::vector<uint8> fMask, fGlow;
	BBitmap* fPhoto[kMostPhotos];
	int fPhotos;
};


struct Comet {                  // falls out of the distance past the ship: where its head is (as for the ship), its way, how long
	float x, y, z, vx, vy, vz, t, size;
};

static const float kBoomTime = 0.8f;
static const float kHurtTime = 0.75f;         // the burst round the ship when it is hit
struct Puff {                   // smoke from the ship's damage (on the screen)
	float x, y, vx, vy, t;
	bool dark;
	float angle, spin;
	int shape;
};

struct Rescue {                 // a captive set free, on its way into the ship
	bool active = false;
	float t = 0, x = 0, y = 0, size = 0;
	int doodle = 0;
};

static const int kDoodles = 8;
static const char* const kDoodleFolder[kDoodles] = { "dog", "hare", "frog", "turtle", "fetch", "panda", "elephant", "yeti" };
static const char* const kDoodleName[kDoodles] = { "the Tracker dog", "the hare", "the frog", "the turtle", "Fetch", "the panda",
	"the elephant", "the snowman" };
static const int kDoodleFrames = 8;
static const float kBeamDrop = 2.0f;          // the captive hangs this far below the big UFO
static const float kCaptiveTall = 2.1f;
static const float kRearWarning = 5.0f;       // the warning before the attack from behind
static const float kRearTime = 45.0f;         // how long it lasts
static const float kRearCamera = 7.6f;        // the camera drops back then, so that what comes from behind is seen
static const float kGround = 3.5f;            // the floor of the mountain valleys (y, down)
static const float kMountainTime = 45.0f;     // how long the flight among the mountains lasts
static const float kPairTime = 26.0f;         // how long the captive's UFO and its wingman stay ahead in the tube
static const float kSpaceTime = 35.0f;        // ... and the flight in the desktop's open space
static const int kNightStars = 650;           // in the black round the tube
static const float kZigTime = 3.2f;
static const float kRegenWaitTime = 7.0f;     // after a hit, before the shields begin to charge
static const float kRegenTime = 6.0f;         // to charge one
static const float kAuroraTime = 3.5f;
static const float kIntroTime = 1.7f;         // the leaf that falls into the face before the game begins
static const int kLeafSide = 768;             // ... drawn from the system's own leaf icon at this size
static const float kAlertTime = 5.0f;         // a flashing alert
static const int kEscorts = 3;                // the UFOs that shield the big one in the open space
static const float kEscortWait = 4.5f;        // ... and how long until one shot down is followed by another

struct Star {
	float angle, dist;
};

struct Boom {                   // a small burst, where a laser hits or a UFO's shot strikes the ship
	float x, y, z, t, size;
	bool onShip;                // x, y are from the ship, which it goes with
};

struct Seg {
	float x1, y1, x2, y2;
	rgb_color color;
};

struct Bolt {
	float x, y, z;
	float vy = 0;                // (only while attacked from behind: toward the height of the UFOs ahead)
};

static float Random()
{
	return rand() / (float)RAND_MAX;
}

static float Clamp(float value, float least, float most)
{
	return value < least ? least : (value > most ? most : value);
}



// ---- the sounds ----
// LMMS sounds (OGG files in the folder "sounds" beside the program), decoded whole at the start and mixed into one
// BSoundPlayer: the music runs round, the effects are laid over it. Without the files, or without sound, the game is silent.
enum { kSoundMusic, kSoundShot, kSoundUfo, kSoundHit, kSounds };

class SoundBank {
public:
	SoundBank()
		:
		fPlayer(NULL),
		fLock("sounds"),
		fMusic(0)
	{
		memset(fVoice, 0, sizeof(fVoice));
	}

	// (the folder that holds the program's "sounds")
	void Start(const char* folder)
	{
		static const char* const kName[kSounds] = { "background.ogg", "ship_shot.ogg", "ufo_shot.ogg", "hit.ogg" };
		bool any = false;
		for (int i = 0; i < kSounds; i++) {
			BPath path(folder, kName[i]);
			// (the UFOs' sound is a long warble: each shot is a piece out of its full part)
			if (i == kSoundUfo)
				Load(i, path.Path(), 2.2f, 0.6f);
			else
				Load(i, path.Path(), 0, 0);
			any |= !fData[i].empty();
		}
		if (!any)
			return;
		media_raw_audio_format format = media_raw_audio_format::wildcard;
		format.frame_rate = kRate;
		format.channel_count = 2;
		format.format = media_raw_audio_format::B_AUDIO_FLOAT;
		format.byte_order = B_MEDIA_HOST_ENDIAN;
		format.buffer_size = 4096;
		fPlayer = new BSoundPlayer(&format, "Desktop Portals", &SoundBank::Fill, NULL, this);
		if (fPlayer->InitCheck() != B_OK || fPlayer->Start() != B_OK) {
			delete fPlayer;
			fPlayer = NULL;
			return;
		}
		fPlayer->SetHasData(true);
	}

	void Stop()
	{
		if (fPlayer == NULL)
			return;
		fPlayer->Stop(true, true);
		delete fPlayer;
		fPlayer = NULL;
	}

	// An effect, over whatever else is heard. A sound that is already at its most voices starts its oldest one again.
	void Play(int which, float volume)
	{
		if (fPlayer == NULL || fData[which].empty() || !fLock.Lock())
			return;
		static const int kMost[kSounds] = { 0, 4, 2, 4 };
		int same = 0, oldest = -1, empty = -1;
		for (int i = 0; i < kVoices; i++) {
			if (fVoice[i].sound == 0) {
				empty = i;
				continue;
			}
			if (fVoice[i].sound != which)
				continue;
			same++;
			if (oldest < 0 || fVoice[i].at > fVoice[oldest].at)
				oldest = i;
		}
		const int use = same >= kMost[which] || empty < 0 ? oldest : empty;
		if (use >= 0) {
			fVoice[use].sound = which;
			fVoice[use].at = 0;
			fVoice[use].volume = volume;
		}
		fLock.Unlock();
	}

private:
	static const int kRate = 48000;
	static const int kVoices = 16;

	struct Voice {
		int sound;       // (0: none; the music is not a voice)
		size_t at;       // in frames
		float volume;
	};

	// The file's sound as pairs of floats at kRate; with a length, only that piece of it, faded in and out.
	void Load(int which, const char* path, float from, float length)
	{
		entry_ref ref;
		if (get_ref_for_path(path, &ref) != B_OK)
			return;
		BMediaFile file(&ref);
		if (file.InitCheck() != B_OK || file.CountTracks() < 1)
			return;
		BMediaTrack* track = file.TrackAt(0);
		if (track == NULL)
			return;
		media_format format;
		format.Clear();
		format.type = B_MEDIA_RAW_AUDIO;
		format.u.raw_audio = media_raw_audio_format::wildcard;
		format.u.raw_audio.format = media_raw_audio_format::B_AUDIO_FLOAT;
		format.u.raw_audio.byte_order = B_MEDIA_HOST_ENDIAN;
		std::vector<float> in;
		if (track->DecodedFormat(&format) == B_OK) {
			const media_raw_audio_format& raw = format.u.raw_audio;
			const int channels = raw.channel_count;
			const bool floats = raw.format == media_raw_audio_format::B_AUDIO_FLOAT;
			const bool shorts = raw.format == media_raw_audio_format::B_AUDIO_SHORT;
			if (channels > 0 && raw.buffer_size > 0 && (floats || shorts)) {
				std::vector<uint8> buffer(raw.buffer_size);
				int64 frames = 0;
				while (track->ReadFrames(&buffer[0], &frames) == B_OK && frames > 0 && in.size() < (size_t)kRate * 2 * 120) {
					for (int64 i = 0; i < frames; i++) {
						for (int c = 0; c < 2; c++) {
							const size_t n = i * channels + std::min(c, channels - 1);
							in.push_back(floats ? ((const float*)&buffer[0])[n] : ((const int16*)&buffer[0])[n] / 32768.0f);
						}
					}
				}
				const size_t count = in.size() / 2;
				const double step = raw.frame_rate / (double)kRate;
				size_t first = (size_t)(from * raw.frame_rate);
				if (first >= count)
					first = 0;
				size_t total = count > 1 ? (size_t)((count - 1 - first) / step) : 0;
				if (length > 0)
					total = std::min(total, (size_t)(length * kRate));
				std::vector<float>& out = fData[which];
				out.resize(total * 2);
				for (size_t i = 0; i < total; i++) {
					const double at = first + i * step;
					const size_t a = (size_t)at, b = std::min(a + 1, count - 1);
					const float part = (float)(at - a);
					float fade = 1.0f;
					if (length > 0)
						fade = std::min(1.0f, std::min(i / (0.02f * kRate), (total - i) / (0.25f * kRate)));
					for (int c = 0; c < 2; c++)
						out[i * 2 + c] = (in[a * 2 + c] + (in[b * 2 + c] - in[a * 2 + c]) * part) * fade;
				}
			}
		}
		file.ReleaseTrack(track);
	}

	// (the files are quiet in different measures: the music's loudest is -18 dB, the UFOs' -29, the ship's shot -1)
	void Mix(float* out, size_t frames)
	{
		static const float kLevel[kSounds] = { 2.2f, 0.3f, 13.0f, 0.8f };
		memset(out, 0, frames * 2 * sizeof(float));
		if (!fLock.Lock())
			return;
		const std::vector<float>& music = fData[kSoundMusic];
		for (size_t i = 0; i < frames && !music.empty(); i++) {
			if (fMusic * 2 >= music.size())
				fMusic = 0;
			out[i * 2] += music[fMusic * 2] * kLevel[kSoundMusic];
			out[i * 2 + 1] += music[fMusic * 2 + 1] * kLevel[kSoundMusic];
			fMusic++;
		}
		for (int v = 0; v < kVoices; v++) {
			Voice& voice = fVoice[v];
			if (voice.sound == 0)
				continue;
			const std::vector<float>& data = fData[voice.sound];
			const float level = kLevel[voice.sound] * voice.volume;
			for (size_t i = 0; i < frames && voice.at * 2 < data.size(); i++, voice.at++) {
				out[i * 2] += data[voice.at * 2] * level;
				out[i * 2 + 1] += data[voice.at * 2 + 1] * level;
			}
			if (voice.at * 2 >= data.size())
				voice.sound = 0;
		}
		fLock.Unlock();
		for (size_t i = 0; i < frames * 2; i++)
			out[i] = std::max(-1.0f, std::min(1.0f, out[i]));
	}

	static void Fill(void* cookie, void* buffer, size_t size, const media_raw_audio_format& format)
	{
		if (format.format != media_raw_audio_format::B_AUDIO_FLOAT || format.channel_count != 2) {
			memset(buffer, 0, size);
			return;
		}
		((SoundBank*)cookie)->Mix((float*)buffer, size / (2 * sizeof(float)));
	}

	BSoundPlayer* fPlayer;
	BLocker fLock;
	std::vector<float> fData[kSounds];
	size_t fMusic;
	Voice fVoice[kVoices];
};

static SoundBank sSounds;


class GameView : public BView {
public:
	GameView(BRect frame, BBitmap* backdrop, BBitmap** levels)
		:
		BView(frame, "game", B_FOLLOW_ALL, B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
		fBackdrop(backdrop),
		fFrame(NULL),
		fDrawer(NULL),
		fLeft(false), fRight(false), fUp(false), fDown(false), fFire(false), fBrake(false),
		fRunner(NULL),
		fLast(0),
		fLastDone(0)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		fWidth = (int)frame.Width() + 1;
		fHeight = (int)frame.Height() + 1;
		fFocal = fWidth * 0.45f;
		fPhase[0] = Random() * 6.28f; fPhase[1] = Random() * 6.28f; fPhase[2] = Random() * 6.28f; fPhase[3] = Random() * 6.28f;
		fCenterX = fWidth / 2.0f;
		fCenterY = fHeight / 2.0f;
		fLevels = levels;
		for (int i = 0; i < 90; i++) {
			fStars[i].angle = Random() * 6.28318f;
			fStars[i].dist = Random();
		}
		fCursorShown = false;
		fLastDoodle = -1;
		fSky = NULL;
		for (int i = 0; i < kNightStars; i++) {
			Night star = { Random() * 6.28318f, 0.12f + 1.05f * sqrtf(Random()), 0.15f + 0.85f * powf(Random(), 1.6f), powf(Random(), 2.2f),
				Random() * 6.28f, rand() % 12 };
			fNight[i] = star;
		}
		fShipSX = fShipSY = fShipSize = 0;
		LoadDoodles();
		LoadLeaf();
		fMouseOverResume = fMouseOverRestart = false;
		Reset();
	}

	~GameView()
	{
		delete fRunner;
		delete fSky;
		delete fLeaf;
		for (int i = 0; i < kDoodles; i++) {
			for (int f = 0; f < kDoodleFrames; f++)
				delete fDoodle[i][f];
		}
		delete fFrame;
		delete fBackdrop;
		if (fLevels != NULL) {
			for (int i = 1; i < kLevels; i++)
				delete fLevels[i];
			delete[] fLevels;
		}
	}

	virtual void AttachedToWindow()
	{
		fFrame = new BBitmap(BRect(0, 0, fWidth - 1, fHeight - 1), B_RGB32, true);
		if (fFrame->InitCheck() == B_OK) {
			fDrawer = new BView(fFrame->Bounds(), "frame", B_FOLLOW_NONE, 0);
			fFrame->AddChild(fDrawer);
		}
		MakeFocus(true);
		// no pointer while playing (the application's HideCursor shows it again at the first move of the mouse)
		BCursor none(B_CURSOR_ID_NO_CURSOR);
		SetViewCursor(&none);
		BMessage tick(kMsgTick);
		fRunner = new BMessageRunner(BMessenger(this), &tick, 33000);
		fLast = system_time();
	}

	virtual void MessageReceived(BMessage* message)
	{
		if (message->what == kMsgTick) {
			// (a tick right after a frame was drawn is one of a queue that a slow frame left: dropped, so that the keys
			// are not answered late)
			if (system_time() - fLastDone < 15000)
				return;
			Step();
			fLastDone = system_time();
			return;
		}
		BView::MessageReceived(message);
	}

	virtual void Draw(BRect)
	{
		if (fFrame != NULL)
			DrawBitmap(fFrame, B_ORIGIN);
	}

	virtual void KeyDown(const char* bytes, int32 count)
	{
		Keys(bytes, count, true);
	}

	virtual void KeyUp(const char* bytes, int32 count)
	{
		Keys(bytes, count, false);
	}

	virtual void MouseMoved(BPoint where, uint32, const BMessage*)
	{
		fMouseOverResume = fCrashed && ResumeButton().Contains(where);
		fMouseOverRestart = fCrashed && RestartButton().Contains(where);
		if (!fCrashed)
			be_app->ObscureCursor();
	}

	virtual void MouseDown(BPoint where)
	{
		if (fCrashed) {
			if (fCrashTime > 0.8f && ResumeButton().Contains(where))
				Resume();
			else if (fCrashTime > 0.8f && RestartButton().Contains(where))
				Reset();
			return;
		}
		BMessage* message = Window()->CurrentMessage();
		int32 buttons = 0;
		if (message != NULL)
			message->FindInt32("buttons", &buttons);
		fFire = (buttons & B_PRIMARY_MOUSE_BUTTON) != 0;
		fBrake = (buttons & B_SECONDARY_MOUSE_BUTTON) != 0;
		SetMouseEventMask(B_POINTER_EVENTS, B_NO_POINTER_HISTORY);
	}

	virtual void MouseUp(BPoint)
	{
		BMessage* message = Window()->CurrentMessage();
		int32 buttons = 0;
		if (message != NULL)
			message->FindInt32("buttons", &buttons);
		fFire = (buttons & B_PRIMARY_MOUSE_BUTTON) != 0;
		fBrake = (buttons & B_SECONDARY_MOUSE_BUTTON) != 0;
	}

private:
	void Keys(const char* bytes, int32 count, bool down)
	{
		if (count < 1)
			return;
		switch (bytes[0]) {
			case B_LEFT_ARROW: case 'a': case 'A': fLeft = down; break;
			case B_RIGHT_ARROW: case 'd': case 'D': fRight = down; break;
			case B_UP_ARROW: case 'w': case 'W': fUp = down; break;
			case B_DOWN_ARROW: case 's': case 'S': fDown = down; break;
			case B_SPACE: fFire = down; break;
			case B_ENTER:
				if (down && fCrashed && fCrashTime > 0.8f)
					Resume();
				break;
			case 'r': case 'R':
				if (down && fCrashed && fCrashTime > 0.8f)
					Reset();
				break;
			case B_ESCAPE:
				if (down)
					be_app->PostMessage(B_QUIT_REQUESTED);
				break;
		}
	}

	// After a crash: on from the same place, in the middle of the tube, with what is close cleared away.
	void Resume()
	{
		fShipX = CenterX(fTravelled);
		fShipY = CenterY(fTravelled);
		fVx = 0; fVy = 0;
		fVz = 0;
		fShipZ = 0;
		fPuffs.clear();
		fCaptiveLost = false;
		fFire = false;
		fSpeed = 14.0f;
		fCrashed = false;
		fCrashTime = 0;
		fShield = 3;
		fRegenWait = fRegen = fAurora = 0;
		fHurt = 0;
		fGrace = 2.0f;
		fBolts.clear();
		fShots.clear();
		for (size_t i = 0; i < fWalls.size();) {
			if (fWalls[i].z < 30.0f) fWalls.erase(fWalls.begin() + i); else i++;
		}
		for (size_t i = 0; i < fSpikes.size();) {
			if (fSpikes[i].z < 30.0f) fSpikes.erase(fSpikes.begin() + i); else i++;
		}
		for (size_t i = 0; i < fUfos.size();) {
			if (fUfos[i].rear) {
				fUfos[i].fireWait = 2.5f + i * 0.4f;       // (the attack goes on; they wait a moment)
				i++;
			} else if (fUfos[i].z < 20.0f)
				fUfos.erase(fUfos.begin() + i);
			else
				i++;
		}
		fNextWall = std::max(fNextWall, 6.0f);
		SetPointer(false);
	}

	void SetPointer(bool shown)
	{
		if (shown == fCursorShown)
			return;
		fCursorShown = shown;
		BCursor cursor(shown ? B_CURSOR_ID_SYSTEM_DEFAULT : B_CURSOR_ID_NO_CURSOR);
		SetViewCursor(&cursor);
	}

	void Reset()
	{
		fOpenSpans.clear();
		fNovas.clear();
		fComets.clear();
		fIntro = fLeaf != NULL ? kIntroTime : 0;
		fAlertTime = 0;
		fAlert[0] = 0;
		fCam = kCameraBack;
		fShipZ = fVz = 0;
		fRear = 0;
		fRearTime = 0;
		fRearX = 0;
		fNextRear = 55.0f + Random() * 30.0f;
		fPuffs.clear();
		fSmokeWait = 0;
		fWelcome = 0;
		fNextMain = 4.0f;
		fRescue.active = false;
		fScene = 0;
		fNextScene = 1;
		fHeld = -1;
		fPairTime = 0;
		fNextPair = 3.5f;
		fMainSeen = false;
		fEscortWait = 0;
		fCaptiveLost = false;
		fEnter = 0;
		fNextComet = 2.0f;
		fShock = 100.0f;
		fShockForce = 0;
		fState = 0;
		fOpenTime = fFleeTime = 0;
		fNextOpenU = 800.0f;
		fNextNova = 1.0f;
		fNextWave = 0;
		fOpenness = 0;
		fBannerTime = 0;
		fBanner[0] = 0;
		fSqueezes.clear();
		fSpikes.clear();
		fNextSqueezeU = 230.0f + Random() * 100.0f;
		fNextSpikeU = 120.0f;
		fGrace = 0;
		SetPointer(false);
		fShipX = 0; fShipY = 0; fVx = 0; fVy = 0;
		fTravelled = 0;
		fSpeed = 14.0f;
		fScore = 0;
		fCrashed = false;
		fCrashTime = 0;
		fScroll = 0;
		fFireWait = 0;
		fBolts.clear();
		fUfos.clear();
		fShots.clear();
		fBooms.clear();
		fShield = 3;
		fRegenWait = fRegen = fAurora = 0;
		fHurt = 0;
		fNextUfo = 4.0f;
		fWalls.clear();
		fNextWall = 40.0f;
		fSinceStart = 0;
	}

	// ---- the world moves ----
	void Step()
	{
		if (fDrawer == NULL)
			return;
		const bigtime_t now = system_time();
		float dt = (now - fLast) / 1000000.0f;
		fLast = now;
		dt = Clamp(dt, 0.0f, 0.06f);
		if (fIntro > 0) {
			// before the game: the leaf falls; the world waits for it
			fIntro -= dt;
			if (fIntro > 0) {
				RenderIntro();
				return;
			}
			fIntro = 0;
			fEnter = 0.45f;       // (out of the dark behind the leaf)
		}
		fSinceStart += dt;

		if (!fCrashed) {
			// steering: the ship follows the keys with some weight to it
			const bool depth = DepthSteering();
			const float accel = 8.0f;
			fVx += ((fRight ? 1.0f : 0.0f) - (fLeft ? 1.0f : 0.0f)) * accel * dt;
			if (!depth)
				fVy += ((fDown ? 1.0f : 0.0f) - (fUp ? 1.0f : 0.0f)) * accel * dt * 0.8f;
			const float drag = expf(-3.2f * dt);
			fVx *= drag;
			fVy *= drag;
			fVx = Clamp(fVx, -3.2f, 3.2f);
			fVy = Clamp(fVy, -2.4f, 2.4f);
			const float limitY = IsOpen(fTravelled) ? 2.0f : 3.0f;
			fShipX = Clamp(fShipX + fVx * dt, -3.4f, 3.4f);
			if (depth) {
				// attacked from behind: up and down move the ship farther off and nearer; it keeps its height in the tube by itself
				fVz += ((fUp ? 1.0f : 0.0f) - (fDown ? 1.0f : 0.0f)) * 13.0f * dt;
				fVz *= drag;
				fShipZ = Clamp(fShipZ + fVz * dt, -1.7f, 6.0f);
				fVy = 0;
				fShipY += (CenterY(fTravelled + fShipZ) + 0.35f - fShipY) * std::min(1.0f, dt * 3.0f);
			} else {
				fVz = 0;
				fShipZ += (0 - fShipZ) * std::min(1.0f, dt * 2.0f);
				fShipY = Clamp(fShipY + fVy * dt, -limitY, limitY);
			}
			if (fGrace > 0)
				fGrace -= dt;

			// speed: it grows with the score; the brake slows it down
			const float want = (14.0f + std::min(14.0f, fScore * 0.45f)) * (fBrake ? 0.4f : 1.0f);
			fSpeed += (want - fSpeed) * std::min(1.0f, dt * 3.0f);
			const float travelled = fSpeed * dt;
			fScroll = fmodf(fScroll + travelled, 2.0f);
			fTravelled += travelled;

			MoveWalls(travelled);
			MovePassages(travelled);
			MoveOpenSpace(dt);
			// the tube's wall is no more passed through than the grid walls: touching it is a crash
			const float u = fTravelled + fShipZ;
			const float dx = fShipX - CenterX(u), dy = fShipY - CenterY(u), off = sqrtf(dx * dx + dy * dy);
			if (depth || fabsf(fShipZ) > 0.25f) {
				// (not while it is busy dodging: the wall only holds it in)
				const float most = RadiusAt(u) - kShipHalf;
				if (!IsOpen(u) && off > most && off > 0.001f) {
					fShipX = CenterX(u) + dx * most / off;
					fShipY = CenterY(u) + dy * most / off;
					fVx *= 0.4f;
				}
			} else if (!fCrashed && fGrace <= 0 && !IsOpen(u) && off > RadiusAt(u) - kShipHalf * 0.4f) {
				fCrashed = true;
				fCrashTime = 0;
				fSpeed = 0;
			}
			MoveRear(dt);
			MoveTubePair(dt);
			MoveEnemies(dt);
			Shoot(dt);
		} else {
			fCrashTime += dt;
			if (fCrashTime > 0.8f)
				SetPointer(true);
		}
		MoveBolts(dt);
		const bool dropBack = (fRear == 1 && fRearTime > 2.5f) || fRear == 2 || (fRear == 3 && fRearTime < 3.5f);
		fCam += ((dropBack ? kRearCamera : kCameraBack) - fCam) * std::min(1.0f, dt * 1.6f);
		MoveSmoke(dt);
		// the stars round the tube come on toward us, the near ones the faster
		for (int i = 0; i < kNightStars; i++) {
			Night& star = fNight[i];
			star.dist += dt * fSpeed * 0.0042f * star.depth * (0.25f + star.dist);
			if (star.dist > 1.2f) {
				star.dist = 0.12f + Random() * 0.3f;
				star.angle = Random() * 6.28318f;
			}
		}
		if (fWelcome > 0)
			fWelcome -= dt;
		if (fEnter > 0)
			fEnter -= dt;
		if (fRescue.active) {
			fRescue.t += dt;
			if (fRescue.t >= 1.6f) {
				fRescue.active = false;
				fWelcome = 0.8f;
			}
		}
		// the shields come back in time: after a while without a hit, one at a time
		if (fAurora > 0)
			fAurora -= dt;
		if (!fCrashed && fShield < 3) {
			if (fRegenWait > 0)
				fRegenWait -= dt;
			else {
				fRegen += dt / kRegenTime;
				if (fRegen >= 1.0f) {
					fRegen = 0;
					fShield++;
					fAurora = kAuroraTime;
				}
			}
		}
		fShock += dt;
		for (size_t i = 0; i < fComets.size();) {
			Comet& comet = fComets[i];
			comet.t += dt;
			const float before = comet.z;
			comet.x += comet.vx * dt;
			comet.y += comet.vy * dt;
			comet.z += comet.vz * dt;
			if (!fCrashed && before > fShipZ && comet.z <= fShipZ
				&& hypotf(comet.x - fShipX, comet.y - fShipY) < 0.32f + 0.2f * comet.size) {
				// it strikes the ship, and breaks up on it
				if (fGrace <= 0) {
					Boom boom = { (comet.x - fShipX) * 0.4f, (comet.y - fShipY) * 0.4f, 0.02f, 0.0f, 1.0f };
					boom.onShip = true;
					fBooms.push_back(boom);
				}
				Hurt();
				fComets.erase(fComets.begin() + i);
				continue;
			}
			if (comet.z < -fCam + 0.9f || comet.t > 12.0f) fComets.erase(fComets.begin() + i); else i++;
		}
		for (size_t i = 0; i < fNovas.size();) {
			fNovas[i].t += dt;
			if (fNovas[i].t > kNovaLife) fNovas.erase(fNovas.begin() + i); else i++;
		}
		fOpenness += ((IsOpen(fTravelled + 8.0f) ? 1.0f : 0.0f) - fOpenness) * std::min(1.0f, dt * 0.9f);
		if (fBannerTime > 0) fBannerTime -= dt;
		if (fAlertTime > 0) fAlertTime -= dt;
		for (int i = 0; i < 90; i++) {
			Star& star = fStars[i];
			star.dist += dt * (0.18f + fSpeed * 0.012f) * (0.25f + star.dist * 1.6f);
			if (star.dist > 1.15f) { star.dist = 0.02f + Random() * 0.1f; star.angle = Random() * 6.28318f; }
		}
		for (size_t i = 0; i < fBooms.size();) {
			fBooms[i].t += dt;
			if (!fBooms[i].onShip)
				fBooms[i].z -= fSpeed * dt;
			if (fBooms[i].t > 0.8f) fBooms.erase(fBooms.begin() + i); else i++;
		}
		if (fHurt > 0) fHurt -= dt;
		Render();
	}

	void MoveWalls(float travelled)
	{
		fNextWall -= travelled;
		if (fNextWall <= 0 && (fRear != 0 || IsOpen(fTravelled + kFarPlane) || RadiusAt(fTravelled + kFarPlane) < kTubeBase - 0.02f)) {
			fNextWall = 3.0f;       // (no walls in a squeeze: it is enough)
		} else if (fNextWall <= 0) {
			Wall wall;
			wall.z = kFarPlane;
			// the holes get smaller as the game goes on
			const float hard = Clamp(fScore / 25.0f, 0.0f, 1.0f);
			wall.gapR = 1.30f - 0.35f * hard;
			const float tube = RadiusAt(fTravelled + kFarPlane);
			const float reach = std::max(0.0f, tube - wall.gapR - 0.05f);
			const float angle = Random() * 6.28318f, far = sqrtf(Random()) * reach;
			wall.gapX = cosf(angle) * far;
			wall.gapY = sinf(angle) * far;
			wall.judged = false;
			wall.gate = false;
			fWalls.push_back(wall);
			fNextWall += kWallSpacing + Random() * kWallExtra;
		}
		for (size_t i = 0; i < fWalls.size(); i++) {
			Wall& wall = fWalls[i];
			const float before = wall.z;
			wall.z -= travelled;
			if (!wall.judged && before > 0 && wall.z <= 0) {
				wall.judged = true;
				const float hx = CenterX(fTravelled) + wall.gapX, hy = CenterY(fTravelled) + wall.gapY;
				const float dx = fShipX - hx, dy = fShipY - hy;
				if (sqrtf(dx * dx + dy * dy) <= wall.gapR - kShipHalf * 0.5f || fGrace > 0)
					fScore += wall.gate ? 3 : 1;
				else {
					fCrashed = true;
					fCrashTime = 0;
					fSpeed = 0;
				}
			}
		}
		while (!fWalls.empty() && fWalls.front().z < -fCam + 0.2f)
			fWalls.erase(fWalls.begin());
	}

	// The radius of the tube at a place of the way: wide, but narrowing now and then into a squeeze passage.
	// Now and then the tube opens up to the desktop: UFOs by the dozen, supernovas far off; after a minute the UFOs fly away
	// and a new tube comes, whose mouth the ship has to find.
	void MoveOpenSpace(float dt)
	{
		const float ahead = fTravelled + kFarPlane;
		switch (fState) {
			case 0:
				if (fRear == 0 && ahead > fNextOpenU && !IsOpen(ahead) && RadiusAt(ahead) >= kTubeBase - 0.01f
					&& RadiusAt(ahead + 25.0f) >= kTubeBase - 0.01f) {
					OpenSpan span = { ahead + 20.0f, 1e9f };
					fScene = fNextScene;       // (mountains and the open space by turns)
					fNextScene = 1 - fNextScene;
					fOpenSpans.push_back(span);
					fState = 1;
				}
				break;
			case 1:
				if (fTravelled >= fOpenSpans.back().from) {
					fState = 2;
					fOpenTime = 0;
					fNextWave = 0;
					fNextMain = fScene == 1 ? 0.3f : 3.5f;
					if (fScene == 1)
						fNextWave = 9.0f;       // (the captive's UFO and its wingman show first, the others later)
					fMainSeen = false;
					fNextNova = 2.0f;
					fNextComet = 1.5f;
					if (fScene == 0 && PickCaptive()) {
						char text[96];
						snprintf(text, sizeof(text), "Last Chance To Save %s!", kDoodleName[fHeld]);
						Alert(text);
					}
				}
				break;
			case 2: {
				fOpenTime += dt;
				fNextWave -= dt;
				const float lasts = fScene == 1 ? kMountainTime : kSpaceTime;
				if (!fMainSeen && !HasMain() && !fRescue.active) {
					fNextMain -= dt;
					if (fNextMain <= 0 && fOpenTime < lasts - 12.0f) {
						SpawnMain(fScene == 1 ? 2 : 0);
						if (fScene == 1 && HasMain())
							SpawnWingman(2);
						fMainSeen = true;
					}
				}
				if (fNextWave <= 0 && fUfos.size() < (fScene == 1 ? 6u : 9u) && fOpenTime < lasts - 8.0f) {
					Ufo ufo;
					ufo.z = kFarPlane * 0.9f;
					ufo.ox = (Random() * 2 - 1) * 3.0f;
					ufo.oy = (Random() * 2 - 1) * 1.8f;
					ufo.phase = Random() * 6.28f;
					ufo.fireWait = 3.0f + Random() * 2.0f;
					ufo.flash = 0;
					ufo.hp = 3;
			ufo.zig = 0;
			ufo.zigWait = 2.0f + Random() * 6.0f;
					ufo.hold = 18.0f + Random() * 22.0f;
					ufo.size = 2.0f;
					if (fScene == 1) {
						// up over the mountain tops
						ufo.z = 42.0f + Random() * 20.0f;
						ufo.hold = 11.0f + Random() * 6.0f;       // (nearer than the captive's UFO, which leads them)
						// (to either side and lower: the captive's UFO and its beam are seen between them)
						ufo.ox = (Random() < 0.5f ? -1.0f : 1.0f) * (1.9f + Random() * 1.5f);
						ufo.oy = Random() * 1.2f - 0.5f;
						ufo.climb = -9.0f;
						ufo.fireWait += 1.0f;
					}
					fUfos.push_back(ufo);
					fNextWave = 0.9f + Random() * 1.1f;
				}
				if (fOpenTime >= lasts) {
					fState = 3;
					fFleeTime = 0;
				}
				break;
			}
			case 3:
				fFleeTime += dt;
				if (fUfos.empty() && fFleeTime > 2.0f) {
					// the new tube: its mouth is a gate to fly through
					const float mouth = ahead + 10.0f;
					fOpenSpans.back().to = mouth;
					Wall gate;
					gate.z = mouth - fTravelled;
					gate.gapX = gate.gapY = 0;
					gate.gapR = fScene == 1 ? 1.75f : 1.45f;
					gate.judged = false;
					gate.gate = true;
					fWalls.push_back(gate);
					fNextWall = 45.0f;
					fNextUfo = 10.0f;
					fState = 4;
				}
				break;
			case 4:
				if (fScene == 1 && fTravelled > fOpenSpans.back().to) {
					// into the mountain: dark for a moment, and the tunnel is about us
					fScene = 0;
					fOpenness = 0;
					fEnter = 0.9f;
				}
				if (fTravelled > fOpenSpans.back().to + 5.0f) {
					fNextOpenU = fOpenSpans.back().to + 1800.0f + Random() * 1200.0f;
					fNextSqueezeU = std::max(fNextSqueezeU, fOpenSpans.back().to + 260.0f);
					fState = 0;
				}
				break;
		}
		if (fState == 2 || fState == 3) {
			if (fScene == 0)
				fNextNova -= dt;
			if (fScene == 0 && fNextNova <= 0) {
				Nova nova = { (Random() * 2 - 1) * 34.0f, (Random() * 2 - 1) * 17.0f, 60.0f + Random() * 25.0f, 0, 9.0f + Random() * 8.0f,
					Random() * 6.28318f, (Random() - 0.5f) * 0.18f, rand() % NovaArt::kShapes,
					fArt.Photos() > 0 && Random() < 0.5f ? rand() % fArt.Photos() : -1 };
				fNovas.push_back(nova);
				fNextNova = 6.5f + Random() * 4.5f;
				// its shock wave reaches the ship a moment later, the stronger the bigger it is
				if (fShock > 0.8f) {
					fShock = -0.45f;
					fShockForce = 0.55f + 0.45f * Clamp((nova.size - 9.0f) / 8.0f, 0.0f, 1.0f);
				}
			}
			fNextComet -= dt;
			if (fNextComet <= 0 && fComets.size() < 2) {
				// far off and high up; it comes down and nearer, and goes by beside the ship and below it
				Comet comet;
				const float side = Random() < 0.5f ? -1.0f : 1.0f;
				const float time = 4.2f + 2.0f * Random();          // from there to the ship
				comet.z = 72.0f + 16.0f * Random();
				comet.x = side * (4.0f + 20.0f * Random());
				comet.y = -(14.0f + 14.0f * Random());
				// (among the mountains it stays up in the sky, and goes by over the ship)
				float passX = side * (fScene == 1 ? 5.0f + 5.0f * Random() : 2.2f + 2.6f * Random()),
					passY = fScene == 1 ? -(2.2f + 2.0f * Random()) : 0.8f + 2.2f * Random();
				if (Random() < 0.55f) {
					// this one comes for the ship: out of its way, or be struck
					passX = fShipX + (Random() - 0.5f) * 0.3f;
					passY = fShipY + (Random() - 0.5f) * 0.2f;
				}
				comet.vz = -comet.z / time;
				comet.vx = (passX - comet.x) / time;
				comet.vy = (passY - comet.y) / time;
				comet.t = 0;
				comet.size = 0.8f + 0.6f * Random();
				fComets.push_back(comet);
				fNextComet = fScene == 1 ? 6.0f + Random() * 7.0f : 3.5f + Random() * 6.0f;
			}
		}
		while (fOpenSpans.size() > 1 && fOpenSpans.front().to < fTravelled - 20.0f)
			fOpenSpans.erase(fOpenSpans.begin());
	}

	// A flashing red alert in a red border.
	void Alert(const char* text)
	{
		snprintf(fAlert, sizeof(fAlert), "%s", text);
		fAlertTime = kAlertTime;
		fBannerTime = 0;
	}

	void Say(const char* text)
	{
		snprintf(fBanner, sizeof(fBanner), "%s", text);
		fBannerTime = 4.5f;
	}

	bool IsOpen(float u) const
	{
		for (size_t i = 0; i < fOpenSpans.size(); i++) {
			if (u > fOpenSpans[i].from && u < fOpenSpans[i].to)
				return true;
		}
		return false;
	}

	float RadiusAt(float u) const
	{
		if (IsOpen(u))
			return 1000.0f;
		float radius = kTubeBase;
		for (size_t i = 0; i < fSqueezes.size(); i++) {
			const Squeeze& sq = fSqueezes[i];
			if (u < sq.from - 14.0f || u > sq.to + 14.0f)
				continue;
			const float in = Clamp((u - sq.from) / 14.0f + 1.0f, 0.0f, 1.0f), out = Clamp((sq.to - u) / 14.0f + 1.0f, 0.0f, 1.0f);
			const float w = Smooth(in) * Smooth(out);
			radius = std::min(radius, kTubeBase - w * (kTubeBase - kSqueezeRadius));
		}
		return radius;
	}

	static float Smooth(float t)
	{
		return t * t * (3.0f - 2.0f * t);
	}

	// Squeeze passages and spikes come now and then, a long way apart.
	void MovePassages(float travelled)
	{
		const float ahead = fTravelled + kFarPlane;
		if (IsOpen(ahead + 40.0f) || fState == 1)
			fNextSqueezeU = std::max(fNextSqueezeU, ahead + 300.0f);
		if (fRear != 0)
			fNextSqueezeU = std::max(fNextSqueezeU, ahead + 150.0f);
		if (ahead + 40.0f > fNextSqueezeU) {
			Squeeze sq = { fNextSqueezeU, fNextSqueezeU + 45.0f + Random() * 45.0f };
			fSqueezes.push_back(sq);
			fNextSqueezeU = sq.to + 150.0f + Random() * 170.0f;
		}
		while (!fSqueezes.empty() && fSqueezes.front().to + 20.0f < fTravelled)
			fSqueezes.erase(fSqueezes.begin());
		if (fScore >= 3 && fState == 0 && fRear == 0 && ahead > fNextSpikeU && RadiusAt(ahead) >= kTubeBase - 0.02f && fNextWall > 4.0f
			&& fNextWall < kWallSpacing - 6.0f) {
			// a patch of three: the middle one longer
			const float angle = Random() * 6.28318f;
			for (int k = -1; k <= 1; k++) {
				Spike spike = { kFarPlane, angle + k * 0.34f, k == 0 ? 1.45f : 1.05f };
				fSpikes.push_back(spike);
			}
			fNextSpikeU = ahead + 170.0f + Random() * 200.0f;
		}
		for (size_t i = 0; i < fSpikes.size();) {
			Spike& spike = fSpikes[i];
			const float before = spike.z;
			spike.z -= travelled;
			if (before > 0 && spike.z <= 0 && fGrace <= 0 && !fCrashed) {
				// the tip and the foot of the spike, against the ship
				float bx, by, tx, ty;
				SpikeEnds(spike, fTravelled, bx, by, tx, ty);
				const float dx = tx - bx, dy = ty - by, along = Clamp(((fShipX - bx) * dx + (fShipY - by) * dy) / (dx * dx + dy * dy), 0.0f, 1.0f);
				if (hypotf(fShipX - (bx + dx * along), fShipY - (by + dy * along)) < kShipHalf * 0.8f + 0.14f * (1.0f - along)) {
					fCrashed = true;
					fCrashTime = 0;
					fSpeed = 0;
				}
			}
			if (spike.z < -fCam + 0.3f)
				fSpikes.erase(fSpikes.begin() + i);
			else
				i++;
		}
	}

	// The foot (on the wall of the tube) and the tip of a spike, when the way gone is u.
	void SpikeEnds(const Spike& spike, float gone, float& bx, float& by, float& tx, float& ty) const
	{
		const float u = gone + spike.z, radius = RadiusAt(u);
		const float cx = CenterX(u), cy = CenterY(u), c = cosf(spike.angle), sn = sinf(spike.angle);
		bx = cx + c * radius;
		by = cy + sn * radius;
		tx = cx + c * (radius - spike.length);
		ty = cy + sn * (radius - spike.length);
	}

	// The middle of the tube at a place of the way (u: the way gone, plus the depth): it winds, gently at first and then more.
	float CenterX(float u) const
	{
		const float amp = Clamp(u / 160.0f, 0.0f, 1.0f) * (0.45f + 0.95f * Clamp(u / 1600.0f, 0.0f, 1.0f));
		return amp * (0.64f * sinf(u * 0.045f + fPhase[0]) + 0.36f * sinf(u * 0.083f + fPhase[1]));
	}

	float CenterY(float u) const
	{
		const float amp = Clamp(u / 160.0f, 0.0f, 1.0f) * (0.35f + 0.55f * Clamp(u / 1600.0f, 0.0f, 1.0f));
		return amp * (0.6f * sinf(u * 0.038f + fPhase[2]) + 0.4f * sinf(u * 0.071f + fPhase[3]));
	}

	void Shoot(float dt)
	{
		fFireWait -= dt;
		if (fFire && fFireWait <= 0) {
			Bolt a = { fShipX - 0.12f, fShipY, fShipZ + 0.3f };
			Bolt b = { fShipX + 0.12f, fShipY, fShipZ + 0.3f };
			if (DepthSteering()) {
				// the ship cannot be steered up or down then: the lasers go for the height of what is ahead
				const Ufo* at = NULL;
				for (size_t i = 0; i < fUfos.size(); i++) {
					if (!fUfos[i].leaving && (fUfos[i].wing || (fUfos[i].boss && at == NULL)))
						at = &fUfos[i];
				}
				if (at != NULL && at->z > a.z + 2.0f) {
					float x, y;
					UfoPlace(*at, x, y);
					if (at->boss)
						y += kBeamDrop * at->size / 2.8f;
					a.vy = b.vy = (y - fShipY) / ((at->z - a.z) / 70.0f);
				}
			}
			fBolts.push_back(a);
			fBolts.push_back(b);
			fFireWait = 0.16f;
			sSounds.Play(kSoundShot, 1.0f);
		}
	}

	void MoveBolts(float dt)
	{
		for (size_t i = 0; i < fBolts.size();) {
			Bolt& bolt = fBolts[i];
			const float before = bolt.z;
			bolt.z += 70.0f * dt;
			bolt.y += bolt.vy * dt;
			bool gone = bolt.z > kFarPlane;
			// a wall stops the bolt, unless it goes through the hole
			for (size_t w = 0; w < fWalls.size() && !gone; w++) {
				const Wall& wall = fWalls[w];
				if (before <= wall.z && bolt.z >= wall.z) {
					const float hx = CenterX(fTravelled + wall.z) + wall.gapX, hy = CenterY(fTravelled + wall.z) + wall.gapY;
					if (hypotf(bolt.x - hx, bolt.y - hy) > wall.gapR) {
						Boom boom = { bolt.x, bolt.y, wall.z, 0.12f, 0.45f };
						fBooms.push_back(boom);
						gone = true;
					}
				}
			}
			// a spike shatters
			for (size_t k = 0; k < fSpikes.size() && !gone; k++) {
				const Spike& spike = fSpikes[k];
				if (before <= spike.z && bolt.z >= spike.z) {
					float bx, by, tx, ty;
					SpikeEnds(spike, fTravelled, bx, by, tx, ty);
					const float dx = tx - bx, dy = ty - by, along = Clamp(((bolt.x - bx) * dx + (bolt.y - by) * dy) / (dx * dx + dy * dy), 0.0f, 1.0f);
					if (hypotf(bolt.x - (bx + dx * along), bolt.y - (by + dy * along)) < 0.3f) {
						Boom boom = { tx, ty, spike.z, 0.2f, 0.6f };
						fBooms.push_back(boom);
						fSpikes.erase(fSpikes.begin() + k);
						fScore++;
						gone = true;
					}
				}
			}
			// the captive in the beam is hit: it is hurt, and the game ends
			for (size_t k = 0; k < fUfos.size() && !gone && !fCrashed; k++) {
				const Ufo& big = fUfos[k];
				if (!big.boss || big.leaving || before > big.z + 0.5f || bolt.z < big.z - 0.5f)
					continue;
				float ux, uy;
				UfoPlace(big, ux, uy);
				const float scale = big.size / 2.8f, cy = uy + kBeamDrop * scale;
				if (fabsf(bolt.x - ux) < kCaptiveTall * scale * 0.26f && fabsf(bolt.y - cy) < kCaptiveTall * scale * 0.34f) {
					gone = true;
					CaptiveHurt(big, ux, cy);
				}
			}
			// a UFO is hit
			for (size_t k = 0; k < fUfos.size() && !gone; k++) {
				Ufo& ufo = fUfos[k];
				float ux, uy;
				UfoPlace(ufo, ux, uy);
				if (before <= ufo.z + 0.8f && bolt.z >= ufo.z - 0.8f && fState != 3 && !ufo.leaving && !ufo.rear && !ufo.elusive && hypotf(bolt.x - ux, bolt.y - uy) < (ufo.boss ? 0.55f : 0.7f) * ufo.size) {
					gone = true;
					if (ufo.boss && (ufo.armor > 0 || ufo.z > ufo.hold + 3.0f)) {
						// its field turns the laser: it takes one hit at a time, and none while it is still coming in
						Boom boom = { bolt.x, bolt.y, ufo.z - 0.5f, 0.2f, 0.3f };
						fBooms.push_back(boom);
						sSounds.Play(kSoundHit, 0.2f);
						continue;
					}
					if (ufo.boss)
						ufo.armor = 0.4f;
					ufo.hp--;
					ufo.flash = 0.15f;
					sSounds.Play(kSoundHit, ufo.hp <= 0 ? 1.0f : 0.55f);
					if (ufo.hp <= 0) {
						fScore += ufo.boss ? 15 : 5;
						if (ufo.boss)
							SetFree(ufo, ux, uy);
						Boom boom = { ux, uy, ufo.z, 0.0f, 1.5f };
						fBooms.push_back(boom);
						const bool wing = ufo.wing;
						fUfos.erase(fUfos.begin() + k);
						if (wing)
							WingmanDown();
					} else {
						Boom boom = { ux, uy, ufo.z, 0.08f, 0.6f };
						fBooms.push_back(boom);
					}
				}
			}
			if (gone)
				fBolts.erase(fBolts.begin() + i);
			else
				i++;
		}
	}

	// Where a UFO is (it drifts about in the tube).
	void UfoPlace(const Ufo& ufo, float& x, float& y) const
	{
		if (ufo.rear) {
			// it goes after the ship, to its side, a little below it
			x = fRearX + ufo.ox * (1.0f + 0.35f * sinf(ufo.phase * 0.9f));
			y = CenterY(fTravelled + ufo.z) + 0.55f + ufo.oy + 0.3f * sinf(ufo.phase * 1.4f);
			return;
		}
		float ox = ufo.ox + sinf(ufo.phase * 0.9f) * 0.35f, oy = ufo.oy + sinf(ufo.phase * 1.3f + 1.0f) * 0.25f;
		if (ufo.zig > 0) {
			// a zig-zag from side to side, in and out of it gently; wider in the open
			const float u = 1.0f - ufo.zig / kZigTime;
			const float swing = asinf(sinf(u * kZigTime * 4.2f)) * (2.0f / 3.14159f);
			ox += swing * sinf(3.14159f * u) * (ufo.size > 1.5f ? 1.7f : 0.6f);
		}
		const float reach = RadiusAt(fTravelled + ufo.z) - 0.5f, length = hypotf(ox, oy);
		if (length > reach) {
			ox *= reach / length;
			oy *= reach / length;
		}
		x = CenterX(fTravelled + ufo.z) + ox + (ufo.ox > 0 ? -ufo.climb : ufo.climb) + ufo.dodgeX;      // (from high over the side's peaks)
		y = CenterY(fTravelled + ufo.z) + oy + ufo.climb + ufo.dodgeY;
	}

	void Hurt()
	{
		if (fGrace > 0 || fCrashed)
			return;
		const bool done = fShield <= 0;
		if (!done)
			fShield--;
		fHurt = kHurtTime;
		sSounds.Play(kSoundHit, 1.0f);
		// small bursts on the hull, here and there
		const int bursts = 2 + rand() % 3;
		for (int i = 0; i < bursts; i++) {
			Boom boom = { (Random() - 0.5f) * 0.42f, (Random() - 0.5f) * 0.22f, 0.02f, -0.09f * i, 0.28f + 0.25f * Random() };
			boom.onShip = true;
			fBooms.push_back(boom);
		}
		fRegenWait = kRegenWaitTime;
		fRegen = 0;
		fAurora = 0;
		if (done) {
			fCrashed = true;
			fCrashTime = 0;
			fSpeed = 0;
		}
	}

	// The UFOs come in, hold a place ahead of the ship and fire plasma at it.
	void MoveEnemies(float dt)
	{
		if (fScene == 0 && fState == 2 && HasMain())
			KeepEscorts(dt);
		for (size_t i = 0; i < fUfos.size(); i++) {
			Ufo& ufo = fUfos[i];
			ufo.phase += dt;
			if (ufo.zig > 0)
				ufo.zig -= dt;
			else {
				ufo.zigWait -= dt;
				if (ufo.zigWait <= 0) {
					ufo.zig = kZigTime;
					ufo.zigWait = 4.0f + Random() * 7.0f;
				}
			}
			if (ufo.flash > 0)
				ufo.flash -= dt;
			if (ufo.armor > 0)
				ufo.armor -= dt;
			if (ufo.climb < 0)
				ufo.climb = std::min(0.0f, ufo.climb + dt * (1.1f - ufo.climb * 0.55f));
			const float hold = ufo.hold;
			if (ufo.leaving) {
				ufo.away += dt;
				ufo.z += (9.0f + ufo.away * ufo.away * 22.0f) * dt;
				continue;
			}
			if (ufo.rear) {
				MoveRearUfo(ufo, dt);
				continue;
			}
			if (fState == 3) {
				// off into infinity
				ufo.z += (25.0f + fFleeTime * 45.0f) * dt;
				continue;
			}
			if (ufo.z > hold)
				ufo.z -= std::max(8.0f, fSpeed - 6.0f) * dt;
			else
				ufo.z += (hold - ufo.z) * std::min(1.0f, dt * 2.0f);
			if (ufo.boss) {
				// it drifts slowly about with its captive, and never shoots
				const int where = !ufo.elusive ? 0 : fScene == 1 ? 2 : 1;
				if (where == 2) {
					// among the mountains it flies about: wide sweeps, up and down, nearer and farther, and zig-zags often
					ufo.ox = sinf(ufo.phase * 0.62f) * 4.6f + sinf(ufo.phase * 1.7f) * 1.1f;
					ufo.oy = -2.9f + sinf(ufo.phase * 0.94f + 1.0f) * 1.2f;
					ufo.hold = 52.0f + sinf(ufo.phase * 0.47f) * 9.0f;
					ufo.zigWait = std::min(ufo.zigWait, 1.6f);
				} else {
					if (where == 1)
						ufo.zig = 0;
					else
						ufo.zigWait = std::min(ufo.zigWait, 5.0f);       // (in the open it darts aside now and then)
					ufo.ox = sinf(ufo.phase * (where == 1 ? 0.6f : 0.45f)) * (where == 0 ? 3.4f : 0.5f);
					ufo.oy = (where == 0 ? -2.3f : -1.1f) + sinf(ufo.phase * 0.55f) * (where == 1 ? 0.15f : 0.3f);
					if (where == 1 && fRear != 0)
						ufo.oy = -0.75f;       // (lower while attacked from behind, when the ship cannot be steered up to it)
				}
				if (ufo.elusive)
					Dodge(ufo, dt);
				continue;
			}
			if (ufo.escort >= 0) {
				// before the big one, to and fro across it, each a third of the way round from the next
				const Ufo* big = NULL;
				for (size_t m = 0; m < fUfos.size() && big == NULL; m++) {
					if (fUfos[m].boss && !fUfos[m].leaving)
						big = &fUfos[m];
				}
				if (big == NULL) {
					ufo.leaving = true;
					continue;
				}
				float bx, by;
				UfoPlace(*big, bx, by);
				const float turn = ufo.phase * 0.2f + fOpenTime * 1.25f + ufo.escort * 2.094f, ease = std::min(1.0f, dt * 2.6f);
				const float round = fOpenTime * 1.25f + ufo.escort * 2.094f;
				if (ufo.escort == 0) {
					// this one puts itself in the way: after the ship's line of fire, not quite as quick as the ship
					const float wantX = fShipX - CenterX(fTravelled + ufo.z), wantY = fShipY - CenterY(fTravelled + ufo.z);
					ufo.ox += Clamp((wantX - ufo.ox) * 3.0f, -2.4f, 2.4f) * dt;
					ufo.oy += Clamp((wantY - ufo.oy) * 3.0f, -1.8f, 1.8f) * dt;
				} else {
					ufo.ox += (bx - CenterX(fTravelled + ufo.z) + sinf(round) * 2.5f - ufo.ox) * ease;
					ufo.oy += (by - CenterY(fTravelled + ufo.z) + 0.25f + sinf(turn * 1.7f) * 0.75f - ufo.oy) * ease;
				}
				ufo.hold = std::max(10.0f, big->z - 4.0f - ufo.escort * 0.9f);
			}
			if (ufo.wing) {
				// beside the one it flies with, on one side and then the other
				for (size_t m = 0; m < fUfos.size(); m++) {
					const Ufo& big = fUfos[m];
					if (!big.boss || big.leaving)
						continue;
					const float ease = std::min(1.0f, dt * 1.6f);
					const float beside = ufo.hold > 49.0f ? 3.2f : 1.0f;       // (farther apart among the mountains)
					ufo.ox += (big.ox + (sinf(ufo.phase * 0.45f) > 0 ? beside : -beside) - ufo.ox) * ease;
					ufo.oy += ((fRear != 0 ? 0.35f : big.oy + (beside > 2.0f ? 0.8f : 0.5f)) - ufo.oy) * ease;
					break;
				}
			}
			// the others guard the big one: they circle between it and the ship
			for (size_t m = 0; m < fUfos.size(); m++) {
				const Ufo& big = fUfos[m];
				if (!big.boss || big.leaving || big.elusive || fState != 2 || ufo.wing || ufo.escort >= 0)
					continue;
				// (spread evenly in a wide ring round it, so that it and its captive are seen between them)
				const float turn = fOpenTime * 0.45f + i * 0.9f, ease = std::min(1.0f, dt * 0.9f);
				ufo.ox += (big.ox + cosf(turn) * 5.2f - ufo.ox) * ease;
				ufo.oy += (big.oy + 0.9f + sinf(turn) * 3.0f - ufo.oy) * ease;
				ufo.hold = std::max(10.0f, big.z - 7.0f - (i % 3) * 3.0f);
				ufo.size += (1.35f - ufo.size) * ease;
				break;
			}
			ufo.fireWait -= dt;
			if (ufo.fireWait <= 0 && ufo.z < (fState == 2 || ufo.wing ? 62.0f : 32.0f)) {
				float x, y;
				UfoPlace(ufo, x, y);
				const float t = std::max(0.2f, ufo.z / (fSpeed + 22.0f));
				const float tx = fShipX + fVx * t * 0.5f, ty = fShipY + fVy * t * 0.5f;
				Shot shot = { x, y, ufo.z, (tx - x) / t, (ty - y) / t };
				fShots.push_back(shot);
				sSounds.Play(kSoundUfo, 1.0f);
				ufo.fireWait = std::max(0.9f, 2.2f - fScore * 0.02f) + Random() * 0.8f + (fState == 2 ? 1.8f : 0.0f) + (ufo.wing ? 0.2f : 0.0f)
					+ (ufo.escort >= 0 ? 1.6f : 0.0f);
			}
		}
		for (size_t i = 0; i < fUfos.size();) {
			if (fUfos[i].z > 260.0f) fUfos.erase(fUfos.begin() + i); else i++;
		}
		for (size_t i = 0; i < fShots.size();) {
			Shot& shot = fShots[i];
			const float before = shot.z;
			shot.z += (shot.rear ? shot.vz : -(fSpeed + 22.0f)) * dt;
			shot.x += shot.vx * dt;
			shot.y += shot.vy * dt;
			const bool passes = shot.rear ? before < fShipZ && shot.z >= fShipZ : before > fShipZ && shot.z <= fShipZ;
			bool gone = shot.rear ? shot.z > 24.0f : shot.z < fShipZ - 1.4f;
			if (passes && !fCrashed && hypotf(shot.x - fShipX, shot.y - fShipY) < 0.3f) {
				gone = true;
				if (fGrace <= 0) {
					// it bursts on the ship
					Boom boom = { (shot.x - fShipX) * 0.5f, (shot.y - fShipY) * 0.5f, 0.02f, 0.0f, 0.75f };
					boom.onShip = true;
					fBooms.push_back(boom);
				}
				Hurt();
			}
			if (gone)
				fShots.erase(fShots.begin() + i);
			else
				i++;
		}
	}

	// ---- the big UFO of the open space and its captive ----
	void LoadDoodles()
	{
		for (int i = 0; i < kDoodles; i++) {
			for (int f = 0; f < kDoodleFrames; f++) {
				BString file("/boot/system/data/AnimatedWallpapers/Clouds and Animals/");
				file << kDoodleFolder[i] << "/0" << (int32)(f + 1) << ".png";
				fDoodle[i][f] = BTranslationUtils::GetBitmapFile(file.String());
			}
		}
	}

	bool HasMain() const
	{
		for (size_t i = 0; i < fUfos.size(); i++) {
			if (fUfos[i].boss)
				return true;
		}
		return false;
	}

	// The big UFO with a captive in its beam. Where: 0 the open space (it can be hit), 1 the tube, 2 among the mountains (in both
	// of these it slips out of the way of every laser). The same captive is held until it is set free.
	void SpawnMain(int where, bool quiet = false)
	{
		if (!PickCaptive())
			return;
		Ufo ufo;
		ufo.z = kFarPlane * (where == 1 ? 0.8f : 0.9f);
		ufo.ox = 0;
		ufo.oy = where == 0 ? -2.3f : where == 1 ? -1.1f : -3.0f;
		ufo.phase = Random() * 6.28f;
		ufo.fireWait = 1e9f;
		ufo.flash = 0;
		ufo.hp = where == 0 ? 13 : 8;
		ufo.zig = 0;
		ufo.zigWait = where == 0 ? 3.0f + Random() * 2.0f : 1e9f;
		ufo.hold = where == 0 ? 31.0f : where == 1 ? 47.0f : 57.0f;
		ufo.size = where == 0 ? 2.5f : where == 1 ? 1.45f : 2.2f;
		ufo.boss = true;
		ufo.elusive = where != 0;
		ufo.doodle = fHeld;
		fUfos.push_back(ufo);
		if (where == 0) {
			for (int i = 0; i < kEscorts; i++)
				SpawnEscort(i);
			fEscortWait = 0;
		}
		// (the open space has had its alert already, and the danger scene shows nothing but its own)
		if (where == 0 || quiet)
			return;
		char text[160];
		if (where == 1)
			snprintf(text, sizeof(text), "%s is captured by UFOs!  Keep up with the UFOs but don't shoot %s!", kDoodleName[fHeld],
				kDoodleName[fHeld]);
		else
			snprintf(text, sizeof(text), "The UFOs are on high alert, shoot them, but do not shoot %s!", kDoodleName[fHeld]);
		text[0] = toupper(text[0]);
		Say(text);
		fBannerTime = 6.0f;
	}

	// One of the open space's escorts: it weaves to and fro before the big one, in the way of the lasers.
	void SpawnEscort(int place)
	{
		Ufo ufo;
		ufo.z = kFarPlane * 0.7f - place;
		ufo.ox = (place - 1) * 3.0f;
		ufo.oy = -1.5f;
		ufo.phase = Random() * 6.28f;
		ufo.fireWait = 4.0f + place * 1.3f;
		ufo.flash = 0;
		ufo.hp = place == 0 ? 6 : 4;
		ufo.zig = 0;
		ufo.zigWait = 1e9f;
		ufo.hold = 26.0f;
		ufo.size = 1.25f;
		ufo.escort = place;
		fUfos.push_back(ufo);
	}

	// An escort shot down is followed by another, as long as the big one is there.
	void KeepEscorts(float dt)
	{
		bool taken[kEscorts] = {};
		for (size_t i = 0; i < fUfos.size(); i++) {
			if (fUfos[i].escort >= 0 && !fUfos[i].leaving)
				taken[fUfos[i].escort] = true;
		}
		int empty = -1;
		for (int i = kEscorts - 1; i >= 0; i--) {
			if (!taken[i])
				empty = i;
		}
		fEscortWait = empty < 0 ? 0 : fEscortWait + dt;
		if (fEscortWait > kEscortWait) {
			SpawnEscort(empty);
			fEscortWait = 0;
		}
	}

	// The doodle that is held: the same one until it is set free, then another than the last.
	bool PickCaptive()
	{
		if (fHeld >= 0)
			return true;
		int pick = rand() % kDoodles;
		for (int tries = 0; tries < kDoodles && (pick == fLastDoodle || fDoodle[pick][0] == NULL); tries++)
			pick = (pick + 1) % kDoodles;
		if (fDoodle[pick][0] == NULL)
			return false;
		fHeld = fLastDoodle = pick;
		return true;
	}

	// In the tube, now and then: the captive's UFO ahead, and a wingman that shoots for it. They stay on through an attack
	// from behind.
	void MoveTubePair(float dt)
	{
		if (fPairTime > 0) {
			if (fRear == 0)
				fPairTime += dt;
			if (fPairTime > kPairTime || fState != 0 || !HasMain()) {
				SendPairOff();
				fPairTime = 0;
				fNextPair = 12.0f + Random() * 10.0f;
			}
			return;
		}
		if (fState != 0)
			return;
		fNextPair -= dt;
		if (fNextPair > 0 || HasMain() || fRescue.active)
			return;
		BringPair();
	}

	void BringPair()
	{
		for (size_t i = 0; i < fUfos.size(); i++) {
			if (!fUfos[i].rear)
				fUfos[i].leaving = true;
		}
		SpawnMain(1, fRear != 0);
		if (!HasMain())
			return;
		SpawnWingman(1);
		fPairTime = 0.01f;
	}

	void SendPairOff()
	{
		for (size_t i = 0; i < fUfos.size(); i++) {
			if (fUfos[i].boss || fUfos[i].wing)
				fUfos[i].leaving = true;
		}
	}

	// The wingman is shot down: the captive's UFO is off into infinity, to come back some time later.
	void WingmanDown()
	{
		SendPairOff();
		if (fState == 2 && fScene == 1) {
			fMainSeen = false;
			fNextMain = 9.0f + Random() * 4.0f;
		} else {
			fPairTime = 0;
			fNextPair = 14.0f + Random() * 8.0f;
		}
	}

	// The one that flies beside the captive's UFO and shoots for it (where: 1 the tube, 2 the mountains).
	void SpawnWingman(int where)
	{
		Ufo ufo;
		ufo.z = kFarPlane * 0.97f;
		ufo.ox = where == 1 ? 0.9f : 3.0f;
		ufo.oy = where == 1 ? 0.1f : -1.2f;
		ufo.phase = Random() * 6.28f;
		ufo.fireWait = 4.0f;
		ufo.flash = 0;
		ufo.hp = 4;
		ufo.zig = 0;
		ufo.zigWait = 3.0f;
		ufo.hold = where == 1 ? 43.0f : 52.0f;
		ufo.size = where == 1 ? 0.95f : 1.4f;
		ufo.wing = true;
		fUfos.push_back(ufo);
	}

	// A laser on its way to the elusive one: it slips aside, away from it.
	void Dodge(Ufo& ufo, float dt)
	{
		float x, y;
		UfoPlace(ufo, x, y);
		const float room = 0.55f * ufo.size;
		bool threatened = false;
		for (size_t i = 0; i < fBolts.size() && !threatened; i++) {
			const Bolt& bolt = fBolts[i];
			if (bolt.z > ufo.z + 1.0f || ufo.z - bolt.z > 22.0f || fabsf(bolt.x - x) > room + 0.2f || fabsf(bolt.y - y) > room)
				continue;
			threatened = true;
			const float away = fabsf(x - bolt.x) > 0.05f ? (x > bolt.x ? 1.0f : -1.0f) : (sinf(ufo.phase * 3.0f) > 0 ? 1.0f : -1.0f);
			ufo.toX = Clamp(ufo.dodgeX + away * (room + 0.45f), -2.4f, 2.4f);
			ufo.toY = 0;       // (sideways only: slipping upward would lift the captive into a shot aimed at the UFO)
		}
		if (!threatened) {
			ufo.toX *= expf(-0.8f * dt);
			ufo.toY *= expf(-0.8f * dt);
		}
		const float ease = std::min(1.0f, dt * 8.0f);
		ufo.dodgeX += (ufo.toX - ufo.dodgeX) * ease;
		ufo.dodgeY += (ufo.toY - ufo.dodgeY) * ease;
	}

	// A laser struck the captive: it is hurt, and that ends the game.
	void CaptiveHurt(const Ufo& big, float x, float y)
	{
		Boom boom = { x, y, big.z, 0.0f, 1.4f };
		fBooms.push_back(boom);
		sSounds.Play(kSoundHit, 1.0f);
		char text[96];
		snprintf(text, sizeof(text), "%s was hurt!", kDoodleName[big.doodle]);
		text[0] = toupper(text[0]);
		Say(text);
		fCrashed = true;
		fCaptiveLost = true;       // (the ship itself is whole: it does not blow up)
		fCrashTime = 0;
		fSpeed = 0;
	}

	// The big one is shot down: its captive is free and zooms to the ship.
	void SetFree(const Ufo& ufo, float x, float y)
	{
		float sx, sy;
		if (!Project(x, y + kBeamDrop, ufo.z, sx, sy))
			return;
		fRescue.active = true;
		fRescue.t = 0;
		fRescue.x = sx;
		fRescue.y = sy;
		fRescue.size = fFocal / (ufo.z + fCam) * kCaptiveTall;
		fRescue.doodle = ufo.doodle;
		fHeld = -1;
		char text[96];
		snprintf(text, sizeof(text), "%s is free!", kDoodleName[ufo.doodle]);
		text[0] = toupper(text[0]);
		Say(text);
	}

	// ---- the attack from behind ----
	// Up and down move the ship farther and nearer (not its height) while there are attackers behind.
	bool DepthSteering() const
	{
		return (fRear == 1 && fRearTime > 3.0f) || fRear == 2 || (fRear == 3 && fRearTime < 3.5f);
	}

	void MoveRear(float dt)
	{
		switch (fRear) {
			case 0:
				if (fState != 0)
					break;
				fNextRear -= dt;
				if (fNextRear <= 0 && RadiusAt(fTravelled) >= kTubeBase - 0.01f) {
					fRear = 1;
					fRearTime = 0;
					fBannerTime = fAlertTime = 0;
					for (size_t i = 0; i < fUfos.size(); i++) {
						if (!fUfos[i].boss && !fUfos[i].wing)
							fUfos[i].leaving = true;
					}
					// the captive's UFO and its wingman are ahead through it all
					if (!HasMain() && !fRescue.active)
						BringPair();
				}
				break;
			case 1:
				fRearTime += dt;
				if (fRearTime >= kRearWarning) {
					fRear = 2;
					fRearTime = 0;
					fRearX = fShipX;
					fWalls.clear();
					fSpikes.clear();
					for (int i = 0; i < 4; i++) {
						Ufo ufo;
						ufo.rear = true;
						ufo.z = -7.2f - i * 0.5f;
						ufo.ox = ((i % 2) == 0 ? -1.0f : 1.0f) * (0.75f + (i / 2) * 0.75f);
						ufo.oy = (i / 2) * 0.3f;
						ufo.phase = Random() * 6.28f;
						ufo.fireWait = 2.0f + i * 0.55f;
						ufo.flash = 0;
						ufo.hp = 3;
						ufo.zig = 0;
						ufo.zigWait = 1e9f;
						ufo.hold = -4.3f + (i % 2) * 0.5f + (i / 2) * 0.7f;
						ufo.size = 0.4f;
						fUfos.push_back(ufo);
					}
				}
				break;
			case 2:
				fRearTime += dt;
				fRearX += (fShipX - fRearX) * std::min(1.0f, dt * 0.8f);
				if (fRearTime >= kRearTime) {
					fRear = 3;
					fRearTime = 0;
					for (size_t i = 0; i < fUfos.size(); i++) {
						if (fUfos[i].rear)
							fUfos[i].leaving = true;
					}
				}
				break;
			case 3: {
				fRearTime += dt;
				bool left = false;
				for (size_t i = 0; i < fUfos.size(); i++)
					left |= fUfos[i].rear;
				if ((!left && fRearTime > 3.6f) || fRearTime > 6.0f) {
					for (size_t i = 0; i < fUfos.size();) {
						if (fUfos[i].rear) fUfos.erase(fUfos.begin() + i); else i++;
					}
					fRear = 0;
					fNextRear = 80.0f + Random() * 70.0f;
					fNextWall = 40.0f;
					fNextUfo = 8.0f;
				}
				break;
			}
		}
	}

	// One behind the ship: it closes in, weaves, and shoots at where the ship is.
	void MoveRearUfo(Ufo& ufo, float dt)
	{
		ufo.z += (ufo.hold + sinf(ufo.phase * 0.8f) * 0.35f - ufo.z) * std::min(1.0f, dt * 1.1f);
		ufo.fireWait -= dt;
		if (ufo.fireWait > 0 || fabsf(ufo.z - ufo.hold) > 0.8f || fRearTime > kRearTime - 1.0f)
			return;
		float x, y;
		UfoPlace(ufo, x, y);
		const float speed = 5.5f, t = std::max(0.25f, (fShipZ - ufo.z) / speed);
		Shot shot = { x, y, ufo.z, (fShipX - x) / t, (fShipY - y) / t };
		shot.rear = true;
		shot.vz = speed;
		fShots.push_back(shot);
		sSounds.Play(kSoundUfo, 0.85f);
		ufo.fireWait = 2.6f + Random() * 2.0f;
	}

	// ---- the smoke of a damaged ship ----
	void MoveSmoke(float dt)
	{
		for (size_t i = 0; i < fPuffs.size();) {
			Puff& puff = fPuffs[i];
			puff.t += dt;
			puff.x += puff.vx * dt;
			puff.y += puff.vy * dt;
			if (puff.t > 1.25f) fPuffs.erase(fPuffs.begin() + i); else i++;
		}
		const int damage = Damage();
		if (damage <= 0 || fCrashed || fShipSize <= 0)
			return;
		static const float rate[4] = { 0, 8.0f, 17.0f, 28.0f };
		static const float spot[3][2] = { { -0.62f, 0.25f }, { 0.52f, 0.24f }, { 0.04f, 0.06f } };
		fSmokeWait -= dt;
		while (fSmokeWait <= 0) {
			fSmokeWait += 1.0f / rate[damage];
			const int from = rand() % damage;
			float dx = fShipSX - fCenterX, dy = fShipSY - fCenterY;
			const float length = hypotf(dx, dy);
			if (length > 1) { dx /= length; dy /= length; } else { dx = 0; dy = 1; }
			Puff puff = { fShipSX + spot[from][0] * fShipSize * 0.5f, fShipSY + spot[from][1] * fShipSize * 0.5f,
				dx * 110.0f + (Random() - 0.5f) * 55.0f, dy * 80.0f + 45.0f + (Random() - 0.5f) * 55.0f, 0, damage > 1 && Random() < 0.5f,
				Random() * 6.28318f, (Random() - 0.5f) * 3.0f, rand() % NovaArt::kShapes };
			fPuffs.push_back(puff);
		}
	}

	int Damage() const
	{
		return fShield >= 3 ? 0 : 3 - std::max(0, (int)fShield);
	}

	// ---- seeing it ----
	// Where a point of the world is on the screen (false: behind the camera).
	bool Project(float x, float y, float z, float& sx, float& sy) const
	{
		const float depth = z + fCam;
		if (depth < 0.3f)
			return false;
		sx = fCenterX + x / depth * fFocal;
		sy = fCenterY + y / depth * fFocal;
		return true;
	}

	// A line of the world, kept until the frame's lines are drawn together (a line array: one call for many lines).
	void Line(float x1, float y1, float z1, float x2, float y2, float z2, rgb_color color, bool thick = false)
	{
		float ax, ay, bx, by;
		if (!Project(x1, y1, z1, ax, ay) || !Project(x2, y2, z2, bx, by))
			return;
		// (further away is fainter)
		const float depth = std::max(z1, z2) + fCam;
		const float fade = Clamp(1.0f - depth / (kFarPlane + fCam), 0.0f, 1.0f);
		const float alpha = color.alpha * fade * fade * 1.4f;
		if (alpha < 4)
			return;
		color.alpha = (uint8)(alpha > 255 ? 255 : alpha);
		Seg seg = { ax, ay, bx, by, color };
		(thick ? fThick : fThin).push_back(seg);
	}

	void Flush(std::vector<Seg>& segs, float pen)
	{
		fDrawer->SetPenSize(pen);
		for (size_t at = 0; at < segs.size(); at += 300) {
			const size_t count = std::min<size_t>(300, segs.size() - at);
			fDrawer->BeginLineArray((int32)count);
			for (size_t i = 0; i < count; i++) {
				const Seg& seg = segs[at + i];
				fDrawer->AddLine(BPoint(seg.x1, seg.y1), BPoint(seg.x2, seg.y2), seg.color);
			}
			fDrawer->EndLineArray();
		}
		segs.clear();
	}

	// The system's leaf, as hDesktop shows it on its menu button, drawn large once.
	void LoadLeaf()
	{
		fLeaf = NULL;
		BFile file("/boot/system/apps/AboutSystem", B_READ_ONLY);
		BAppFileInfo info;
		uint8* data = NULL;
		size_t length = 0;
		if (file.InitCheck() != B_OK || info.SetTo(&file) != B_OK || info.GetIcon(&data, &length) != B_OK)
			return;
		BBitmap* leaf = new BBitmap(BRect(0, 0, kLeafSide - 1, kLeafSide - 1), B_RGBA32);
		if (leaf->InitCheck() == B_OK && BIconUtils::GetVectorIcon(data, length, leaf) == B_OK) {
			// (colour times how solid it is, once, so that drawing it is quick)
			uint8* bits = (uint8*)leaf->Bits();
			for (int32 i = 0; i + 3 < (int32)leaf->BitsLength(); i += 4) {
				for (int j = 0; j < 3; j++)
					bits[i + j] = (uint8)(bits[i + j] * bits[i + 3] / 255);
			}
			fLeaf = leaf;
		} else
			delete leaf;
		delete[] data;
	}

	// A leaf off a tree into the face: it comes from far off at the top, tumbling and swinging, ever faster nearer, and
	// ends flat over everything.
	void RenderIntro()
	{
		if (fFrame == NULL || fDrawer == NULL || fLeaf == NULL || !fFrame->Lock())
			return;
		fDrawer->SetDrawingMode(B_OP_COPY);
		if (fBackdrop != NULL)
			fDrawer->DrawBitmap(fBackdrop, B_ORIGIN);
		else {
			fDrawer->SetHighColor(0, 0, 0);
			fDrawer->FillRect(fFrame->Bounds());
		}
		fDrawer->Sync();
		const float u = Clamp(1.0f - fIntro / kIntroTime, 0.0f, 1.0f);
		// (its distance: far to just before the eyes, the last of the way the quickest)
		const float far = 40.0f, near = 0.36f;
		const float z = near + (far - near) * powf(1.0f - powf(u, 1.45f), 1.5f);
		const float side = fHeight * 1.15f / z;
		const float loose = 1.0f - powf(u, 3.0f);       // (it swings and turns less as it arrives)
		const float cx = fCenterX + sinf(u * 14.0f) * fWidth * 0.17f * loose * (1.0f - u * 0.4f);
		const float cy = fHeight * 0.07f + (fCenterY - fHeight * 0.07f) * powf(u, 1.2f) + sinf(u * 27.0f) * fHeight * 0.035f * loose;
		const float angle = (sinf(u * 12.0f + 0.6f) * 1.15f + u * 1.4f - 0.35f) * loose;
		const float turn = cosf(u * 19.0f);       // (flipping over as it falls)
		const float flat = 1.0f - loose * (1.0f - std::max(0.14f, fabsf(turn)));
		// (at the last it darkens: it is against the eyes)
		DrawLeaf(cx, cy, side * flat, side, angle, (0.62f + 0.38f * flat) * (1.0f - 0.85f * Clamp((u - 0.9f) / 0.1f, 0.0f, 1.0f)));
		fDrawer->Sync();
		fFrame->Unlock();
		DrawBitmap(fFrame, B_ORIGIN);
	}

	// The leaf's picture, `wide` by `tall`, turned by `angle` about (cx, cy), straight into the frame.
	void DrawLeaf(float cx, float cy, float wide, float tall, float angle, float shade)
	{
		if (wide < 1 || tall < 1)
			return;
		const float c = cosf(angle), s = sinf(angle);
		const float reachX = (fabsf(c) * wide + fabsf(s) * tall) / 2, reachY = (fabsf(s) * wide + fabsf(c) * tall) / 2;
		const int left = std::max(0, (int)(cx - reachX)), right = std::min(fWidth - 1, (int)(cx + reachX) + 1);
		const int top = std::max(0, (int)(cy - reachY)), bottom = std::min(fHeight - 1, (int)(cy + reachY) + 1);
		const uint8* from = (const uint8*)fLeaf->Bits();
		const int32 fromRow = fLeaf->BytesPerRow(), row = fFrame->BytesPerRow();
		const float stepU = c * kLeafSide / wide, stepV = -s * kLeafSide / tall;
		const int light = (int)(256 * shade);
		for (int y = top; y <= bottom; y++) {
			const float dx = left - cx, dy = y - cy;
			float u = (dx * c + dy * s) * kLeafSide / wide + kLeafSide / 2;
			float v = (-dx * s + dy * c) * kLeafSide / tall + kLeafSide / 2;
			uint8* out = (uint8*)fFrame->Bits() + y * row + left * 4;
			for (int x = left; x <= right; x++, u += stepU, v += stepV, out += 4) {
				if (u < 0 || v < 0 || u >= kLeafSide - 1 || v >= kLeafSide - 1)
					continue;
				const int iu = (int)u, iv = (int)v;
				const int fu = (int)((u - iu) * 256), fv = (int)((v - iv) * 256);
				const uint8* p = from + iv * fromRow + iu * 4;
				const uint8* q = p + fromRow;
				if ((p[3] | p[7] | q[3] | q[7]) == 0)
					continue;
				const int w3 = fu * fv >> 8, w1 = fu - w3, w2 = fv - w3, w0 = 256 - fu - w2;
				const int alpha = (p[3] * w0 + p[7] * w1 + q[3] * w2 + q[7] * w3) >> 8;
				const int keep = 256 - alpha - (alpha >> 7);
				for (int j = 0; j < 3; j++) {
					const int color = (p[j] * w0 + p[j + 4] * w1 + q[j] * w2 + q[j + 4] * w3) >> 8;
					out[j] = (uint8)std::min(255, ((color * light) >> 8) + ((out[j] * keep) >> 8));
				}
			}
		}
	}

	void Render()
	{
		if (fFrame == NULL || fDrawer == NULL || !fFrame->Lock())
			return;
		fDrawer->SetDrawingMode(B_OP_COPY);
		if (Mountains()) {
			fDrawer->Sync();
			DrawSky();
			DrawSkyStars();
			DrawTerrain();
		} else if (fBackdrop != NULL) {
			const int level = fLevels != NULL ? (int)(fOpenness * (kLevels - 1) + 0.5f) : 0;
			fDrawer->DrawBitmap(level > 0 ? fLevels[level] : fBackdrop, B_ORIGIN);
		}
		else {
			fDrawer->SetHighColor(0, 0, 0);
			fDrawer->FillRect(fFrame->Bounds());
		}
		DrawMask();
		fDrawer->SetDrawingMode(B_OP_ALPHA);
		fDrawer->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		DrawSpace();

		DrawTunnel();
		for (int i = (int)fWalls.size() - 1; i >= 0; i--)
			DrawWall(fWalls[i]);
		Flush(fThin, 1.6f);
		Flush(fThick, 2.6f);
		if (fScene == 1)
			DrawPortals();
		DrawSpikes();
		Flush(fThick, 2.6f);
		// what is farther than the ship, then the ship, then what is nearer (behind it)
		DrawUfos(false);
		Flush(fThin, 3.0f);
		fDrawer->Sync();       // (the lasers and bursts are light added to the frame)
		DrawBolts();
		DrawShots(false);
		DrawBooms(false);
		DrawShip();
		fDrawer->Sync();
		DrawBooms(true);
		fDrawer->SetDrawingMode(B_OP_ALPHA);
		fDrawer->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		DrawSmoke();
		DrawUfos(true);
		fDrawer->Sync();
		DrawShots(true);
		fDrawer->SetDrawingMode(B_OP_ALPHA);
		fDrawer->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		DrawRescue();
		if (fEnter > 0) {
			fDrawer->SetHighColor(0, 0, 0, (uint8)(255 * Clamp(fEnter / 0.9f, 0.0f, 1.0f)));
			fDrawer->FillRect(fFrame->Bounds());
		}
		DrawHud();

		fDrawer->Sync();
		fFrame->Unlock();
		// (straight onto the window: this is the window's own thread)
		DrawBitmap(fFrame, B_ORIGIN);
	}

	void DrawTunnel()
	{
		const rgb_color cyan = { 70, 220, 255, 150 };
		const rgb_color violet = { 190, 90, 255, 120 };
		const rgb_color amber = { 255, 170, 60, 170 };
		const float first = -fScroll - 6.0f;
		float lastX[kRingSides], lastY[kRingSides];
		bool have = false;
		for (float z = first; z < kFarPlane; z += 2.0f) {
			if (z < -(fCam - 0.9f))
				continue;
			const float u = fTravelled + z;
			if (IsOpen(u)) {
				have = false;
				continue;
			}
			const float cx = CenterX(u), cy = CenterY(u), radius = RadiusAt(u);
			const bool narrow = radius < kTubeBase - 0.05f;      // a squeeze: warm colours warn
			float px[kRingSides], py[kRingSides];
			for (int i = 0; i < kRingSides; i++) {
				const float angle = i * 6.28318f / kRingSides;
				px[i] = cx + cosf(angle) * radius;
				py[i] = cy + sinf(angle) * radius;
			}
			for (int i = 0; i < kRingSides; i++) {
				const int next = (i + 1) % kRingSides;
				const rgb_color color = narrow ? amber : (sinf(i * 6.28318f / kRingSides) < 0 ? cyan : violet);
				Line(px[i], py[i], z, px[next], py[next], z, color);
				if (have && (i % 2) == 0)
					Line(lastX[i], lastY[i], z - 2.0f, px[i], py[i], z, color);
			}
			memcpy(lastX, px, sizeof(px));
			memcpy(lastY, py, sizeof(py));
			have = true;
		}
	}

	// Black outside the tube: the desktop shows only inside the round of the tube (at the ship's place), which winds, narrows in a
	// squeeze, and opens out to the whole screen in open space.
	void DrawMask()
	{
		float cx, cy;
		if (!Project(CenterX(fTravelled), CenterY(fTravelled), 0, cx, cy))
			return;
		const float tube = std::min(RadiusAt(fTravelled), kTubeBase);
		const float r = tube * fFocal / kCameraBack * (1.0f + 3.6f * Smooth(fOpenness));
		// (once the round takes in all four corners there is nothing left to black out, and drawing it would still cost much)
		if (r >= hypotf(std::max(cx, fWidth - cx), std::max(cy, fHeight - cy)))
			return;
		const int sides = 96;
		const float margin = 60.0f;
		BPoint points[sides + 8];
		int n = 0;
		points[n++] = BPoint(-margin, -margin);
		points[n++] = BPoint(fWidth + margin, -margin);
		points[n++] = BPoint(fWidth + margin, fHeight + margin);
		points[n++] = BPoint(-margin, fHeight + margin);
		points[n++] = BPoint(-margin, -margin);
		// (a slit to the circle, round it the other way, and back along the slit)
		for (int i = 0; i <= sides; i++) {
			const float a = -i * 6.28318f / sides;
			points[n++] = BPoint(cx + cosf(a) * r, cy + sinf(a) * r);
		}
		points[n++] = BPoint(-margin, -margin);
		fDrawer->SetDrawingMode(B_OP_COPY);
		fDrawer->SetHighColor(0, 0, 0);
		fDrawer->FillPolygon(points, n);
		DrawNight(cx, cy, r);
	}

	// ---- the mountains ----
	bool Mountains() const
	{
		return fScene == 1 && fOpenness > 0.12f;
	}

	static float Rough(float x, float y)
	{
		const int ix = (int)floorf(x), iy = (int)floorf(y);
		float fx = x - ix, fy = y - iy;
		fx = fx * fx * (3 - 2 * fx);
		fy = fy * fy * (3 - 2 * fy);
		float v[4];
		for (int i = 0; i < 4; i++) {
			uint32 h = (uint32)(ix + (i & 1)) * 374761393u + (uint32)(iy + (i >> 1)) * 668265263u + 1013u;
			h = (h ^ (h >> 13)) * 1274126177u;
			v[i] = ((h ^ (h >> 16)) & 0xffff) / 65535.0f;
		}
		return v[0] + (v[1] - v[0]) * fx + (v[2] - v[0]) * fy + (v[0] - v[1] - v[2] + v[3]) * fx * fy;
	}

	// How high the land is (above the valley floor) across (x) and along the way (u): a valley to fly in, peaks at its sides.
	static float Land(float x, float u)
	{
		const float side = Clamp((fabsf(x + 2.5f * sinf(u * 0.045f)) - 3.0f) / 10.0f, 0.0f, 1.0f);
		const float ridge = 1.0f - fabsf(2.0f * Rough(x * 0.13f + 11.0f, u * 0.085f) - 1.0f);
		return side * (1.2f + 7.6f * ridge * ridge * (0.45f + 0.75f * Rough(x * 0.045f, u * 0.03f + 7.0f)))
			+ 0.55f * Rough(x * 0.55f, u * 0.5f) + side * 0.8f * Rough(x * 0.37f + 3.0f, u * 0.29f);
	}

	// A flat triangle written into the frame (hundreds of them: far too many to ask of the screen's server one by one).
	void Triangle(BPoint a, BPoint b, BPoint c, rgb_color color)
	{
		if (b.y < a.y) std::swap(a, b);
		if (c.y < a.y) std::swap(a, c);
		if (c.y < b.y) std::swap(b, c);
		if (c.y - a.y < 0.01f)
			return;
		const uint32 pixel = 0xff000000u | ((uint32)color.red << 16) | ((uint32)color.green << 8) | color.blue;
		uint8* bits = (uint8*)fFrame->Bits();
		const int32 row = fFrame->BytesPerRow();
		const int top = std::max(0, (int)ceilf(a.y - 0.5f)), bottom = std::min(fHeight - 1, (int)floorf(c.y - 0.5f));
		for (int y = top; y <= bottom; y++) {
			const float at = y + 0.5f;
			float x0 = a.x + (c.x - a.x) * (at - a.y) / (c.y - a.y);
			float x1 = at < b.y ? a.x + (b.x - a.x) * (at - a.y) / std::max(0.01f, b.y - a.y)
				: b.x + (c.x - b.x) * (at - b.y) / std::max(0.01f, c.y - b.y);
			if (x1 < x0) std::swap(x0, x1);
			const int from = std::max(0, (int)floorf(x0)), to = std::min(fWidth - 1, (int)ceilf(x1));
			uint32* out = (uint32*)(bits + y * row) + from;
			if (to >= from)
				std::fill_n(out, to - from + 1, pixel);
		}
	}

	static rgb_color Blend(rgb_color a, rgb_color b, float k)
	{
		return make_color((uint8)(a.red + (b.red - a.red) * k), (uint8)(a.green + (b.green - a.green) * k),
			(uint8)(a.blue + (b.blue - a.blue) * k));
	}

	static rgb_color Haze() { return make_color(176, 112, 128); }

	// The sky of dusk, a low sun and a far range of mountains, made once (its stars are drawn each frame).
	void MakeSky()
	{
		fSky = new BBitmap(BRect(0, 0, fWidth - 1, fHeight - 1), B_RGB32);
		const float horizon = fHeight / 2.0f;
		for (int y = 0; y < fHeight; y++) {
			rgb_color color;
			if (y < horizon) {
				const float k = y / horizon;
				color = k < 0.6f ? Blend(make_color(10, 14, 44), make_color(70, 46, 108), k / 0.6f)
					: Blend(make_color(70, 46, 108), make_color(252, 158, 96), powf((k - 0.6f) / 0.4f, 1.5f));
			} else
				color = Blend(Haze(), make_color(26, 18, 34), Clamp((y - horizon) / (horizon * 0.35f), 0.0f, 1.0f));
			uint32* out = (uint32*)((uint8*)fSky->Bits() + y * fSky->BytesPerRow());
			for (int x = 0; x < fWidth; x++)
				out[x] = 0xff000000u | ((uint32)color.red << 16) | ((uint32)color.green << 8) | color.blue;
		}
		fArt.Glow(fSky, fWidth * 0.7f, horizon - fHeight * 0.1f, fHeight * 0.3f, make_color(255, 140, 80), 0.75f);
		fArt.Glow(fSky, fWidth * 0.7f, horizon - fHeight * 0.1f, fHeight * 0.075f, make_color(255, 236, 190), 1.0f);
		fArt.Glow(fSky, fWidth * 0.7f, horizon - fHeight * 0.1f, fHeight * 0.05f, make_color(255, 240, 200), 1.0f);
		// two far ranges
		for (int range = 0; range < 2; range++) {
			const rgb_color color = range == 0 ? make_color(142, 86, 126) : make_color(112, 70, 106);
			for (int x = 0; x < fWidth; x++) {
				const float ridge = 1.0f - fabsf(2.0f * Rough(x * 0.008f + range * 31.0f, 3.0f + range) - 1.0f);
				const float high = fHeight * (0.015f + (range == 0 ? 0.1f : 0.06f) * ridge * ridge + 0.014f * Rough(x * 0.05f, range * 9.0f));
				for (int y = (int)(horizon - high); y < (int)horizon + 14; y++)
					*((uint32*)((uint8*)fSky->Bits() + y * fSky->BytesPerRow()) + x)
						= 0xff000000u | ((uint32)color.red << 16) | ((uint32)color.green << 8) | color.blue;
			}
		}
	}

	void DrawSky()
	{
		if (fSky == NULL)
			MakeSky();
		memcpy(fFrame->Bits(), fSky->Bits(), std::min(fFrame->BitsLength(), fSky->BitsLength()));
	}

	// The stars over the mountains, in depth like those round the tube: they come on from the far end of the valley, rise over us,
	// the near ones faster and drawn out, and shift against the ship's moves and the bends of the way. They fade toward the horizon.
	void DrawSkyStars()
	{
		const float horizon = fHeight / 2.0f, reach = hypotf(fWidth, fHeight) * 0.5f, lowest = horizon - fHeight * 0.1f;
		const float bendX = CenterX(fTravelled + 34.0f) - CenterX(fTravelled);
		const float shiftX = -(fShipX * 30.0f + bendX * 60.0f), shiftY = -(fShipY * 18.0f);
		for (int i = 0; i < kNightStars; i += 2) {
			const Night& star = fNight[i];
			const float c = cosf(star.angle) * reach, sn = -fabsf(sinf(star.angle)) * reach;
			const float x = fCenterX + c * star.dist + shiftX * star.depth, y = horizon + sn * star.dist + shiftY * star.depth;
			if (y > lowest || y < -20 || x < -20 || x > fWidth + 20)
				continue;
			const float twinkle = 0.8f + 0.2f * sinf(fSinceStart * (1.2f + star.kind * 0.27f) + star.phase);
			const float high = Clamp((lowest - y) / (fHeight * 0.22f), 0.0f, 1.0f);
			const float light = (40.0f + 190.0f * std::max(star.bright, star.depth * 0.7f)) * twinkle * high;
			const int red = star.kind == 0 ? 160 : star.kind == 1 ? 255 : 225;
			const int green = star.kind == 0 ? 195 : star.kind == 1 ? 215 : 228;
			const int blue = star.kind == 1 ? 170 : 255;
			const bool big = star.depth > 0.66f;
			LightLine(x, y, x, y, red, green, blue, light * 0.6f, light * 0.6f, big);
			const float drawn = fSpeed * 0.0042f * star.depth * (0.25f + star.dist) * (star.depth > 0.45f ? 0.13f : 0.05f);
			if (drawn * reach > 1.5f)
				LightLine(x, y, x - c * drawn, y - sn * drawn, red, green, blue, light * 0.55f, 0, false);
			if (star.bright > 0.86f && star.depth > 0.5f) {
				LightLine(x - 5, y, x + 6, y, red, green, blue, light * 0.3f, light * 0.3f, false);
				LightLine(x, y - 5, x, y + 6, red, green, blue, light * 0.3f, light * 0.3f, false);
			}
		}
	}

	// The land below, in flat triangles lit from the side of the sun, hazier the farther: the farthest row first.
	void DrawTerrain()
	{
		enum { kColumns = 37 };
		const float step = 2.4f, across = 2.5f;
		const int rows = (int)(kFarPlane / step) + 2;
		const float first = floorf(fTravelled / step) * step;
		BPoint at[2][kColumns];
		float high[2][kColumns], wide[2][kColumns], deep[2] = { 0, 0 };
		bool have = false;
		int now = 0;
		for (int r = rows; r >= -1; r--) {
			const float u = first + r * step, z = u - fTravelled;
			if (z + fCam < 1.0f)
				break;
			deep[now] = z;
			for (int i = 0; i < kColumns; i++) {
				// (the corners do not stand in straight lines: no crease runs straight along the way)
				const float x = (i - kColumns / 2) * across + (Rough(i * 7.31f, u * 0.83f) - 0.5f) * 2.1f;
				wide[now][i] = x;
				high[now][i] = Land(x, u);
				float sx = 0, sy = 0;
				Project(x, kGround - high[now][i], z, sx, sy);
				at[now][i] = BPoint(sx, sy);
			}
			if (have) {
				const int far = 1 - now;
				const float fog = Clamp((z - 12.0f) / (kFarPlane - 12.0f), 0.0f, 1.0f);
				for (int i = 0; i + 1 < kColumns; i++) {
					// (each square of the ground is two triangles)
					const int corner[2][3][2] = { { { far, i }, { far, i + 1 }, { now, i } }, { { far, i + 1 }, { now, i + 1 }, { now, i } } };
					for (int t = 0; t < 2; t++) {
						float px[3], py[3], pz[3];
						BPoint on[3];
						for (int k = 0; k < 3; k++) {
							const int line = corner[t][k][0], col = corner[t][k][1];
							px[k] = wide[line][col];
							py[k] = high[line][col];
							pz[k] = deep[line];
							on[k] = at[line][col];
						}
						if ((on[0].x < 0 && on[1].x < 0 && on[2].x < 0) || (on[0].x > fWidth && on[1].x > fWidth && on[2].x > fWidth))
							continue;
						const float ax = px[1] - px[0], ay = py[1] - py[0], az = pz[1] - pz[0];
						const float bx = px[2] - px[0], by = py[2] - py[0], bz = pz[2] - pz[0];
						float nx = ay * bz - az * by, ny = az * bx - ax * bz, nz = ax * by - ay * bx;
						if (ny < 0) { nx = -nx; ny = -ny; nz = -nz; }
						const float length = std::max(0.001f, sqrtf(nx * nx + ny * ny + nz * nz));
						// (the sun: low, to the right and ahead)
						const float light = Clamp((nx * 0.72f + ny * 0.55f + nz * 0.18f) / length, 0.0f, 1.0f);
						const float tall = (py[0] + py[1] + py[2]) / 3.0f;
						rgb_color ground = tall > 5.4f ? make_color(236, 232, 245) : tall > 2.3f ? make_color(122, 96, 112)
							: tall > 0.9f ? make_color(84, 82, 78) : make_color(46, 82, 66);
						const float lit = 0.28f + 0.95f * light;
						ground = make_color((uint8)std::min(255.0f, ground.red * lit * 1.08f), (uint8)std::min(255.0f, ground.green * lit),
							(uint8)std::min(255.0f, ground.blue * (lit * 0.9f + 0.12f)));
						Triangle(on[0], on[1], on[2], Blend(ground, Haze(), fog * fog * 0.92f + fog * 0.08f));
					}
				}
			}
			have = true;
			now = 1 - now;
		}
	}

	// The mountain with the mouth of the new tunnel in it, to fly into.
	void DrawPortals()
	{
		for (size_t w = 0; w < fWalls.size(); w++) {
			const Wall& wall = fWalls[w];
			if (!wall.gate || wall.z < -fCam + 1.2f)
				continue;
			enum { kRound = 44, kAcross = 33, kUp = 14 };
			const float u = fTravelled + wall.z, mx = CenterX(u), my = CenterY(u);
			const float mouthHigh = kGround - my;
			BPoint on[kUp][kAcross];
			float wx[kUp][kAcross], height[kUp][kAcross], deep[kUp][kAcross];
			bool inside[kUp][kAcross];
			for (int c = 0; c < kAcross; c++) {
				const float dx = (c - kAcross / 2) * 1.12f;
				// its outline: a great summit, a lower peak to each side, and many small teeth
				const float summit = 16.5f * powf(std::max(0.0f, 1.0f - fabsf(dx + 1.6f) / 16.5f), 1.15f);
				const float right = 12.0f * powf(std::max(0.0f, 1.0f - fabsf(dx - 9.0f) / 10.0f), 1.1f);
				const float left = 10.5f * powf(std::max(0.0f, 1.0f - fabsf(dx + 11.0f) / 9.0f), 1.1f);
				const float top = std::max(summit, std::max(right, left)) + 2.4f * (Rough(c * 0.83f, 51.0f) - 0.4f) + 0.4f;
				for (int row = 0; row < kUp; row++) {
					const float k = row / (float)(kUp - 1);
					const bool edge = row == 0 || row == kUp - 1;
					float x = mx + dx + (Rough(c * 2.7f, row * 1.9f + 3.0f) - 0.5f) * 1.0f;
					float h = std::max(0.0f, top) * k + (edge ? 0.0f : (Rough(c * 1.7f + 9.0f, row * 2.9f) - 0.5f) * 1.1f);
					// ridges wander down its face, with valleys between them
					const float ridge = 1.0f - fabsf(2.0f * Rough(x * 0.42f + h * 0.17f + 20.0f, h * 0.16f) - 1.0f);
					const float fine = Rough(x * 1.05f - h * 0.35f + 60.0f, h * 0.55f);
					float z = k * 6.5f - ridge * ridge * 4.2f * std::min(1.0f, k * 3.0f + 0.35f) - fine * 1.1f + 1.8f;
					// round the mouth it comes to the mouth's own face; nothing of it lies within
					const float ox = x - mx, oy = h - mouthHigh, from = hypotf(ox, oy);
					inside[row][c] = from < kTubeBase * 1.02f;
					if (inside[row][c] && from > 0.01f) {
						x = mx + ox * kTubeBase / from;
						h = std::max(0.0f, mouthHigh + oy * kTubeBase / from);
					}
					z *= Clamp((from - kTubeBase) / 3.2f, 0.0f, 1.0f);
					wx[row][c] = x;
					height[row][c] = h;
					deep[row][c] = wall.z + z;
					float sx = 0, sy = 0;
					Project(x, kGround + (row == 0 ? 0.5f : -h), std::max(-fCam + 1.0f, deep[row][c]), sx, sy);
					on[row][c] = BPoint(sx, sy);
				}
			}
			fDrawer->Sync();
			const float fog = Clamp((wall.z - 18.0f) / 65.0f, 0.0f, 0.82f);
			for (int row = kUp - 2; row >= 0; row--) {
				// (from the sides inward, the nearer over the farther)
				for (int n = 0; n < kAcross - 1; n++) {
					const int c = (n % 2) == 0 ? n / 2 : kAcross - 2 - n / 2;
					const int corner[2][3][2] = { { { row, c }, { row + 1, c }, { row + 1, c + 1 } }, { { row, c }, { row + 1, c + 1 }, { row, c + 1 } } };
					for (int t = 0; t < 2; t++) {
						float px[3], py[3], pz[3];
						BPoint point[3];
						int within = 0;
						for (int v = 0; v < 3; v++) {
							const int r = corner[t][v][0], col = corner[t][v][1];
							px[v] = wx[r][col];
							py[v] = height[r][col];
							pz[v] = deep[r][col];
							point[v] = on[r][col];
							within += inside[r][col];
						}
						if (within == 3)
							continue;
						const float ax = px[1] - px[0], ay = py[1] - py[0], az = pz[1] - pz[0];
						const float bx = px[2] - px[0], by = py[2] - py[0], bz = pz[2] - pz[0];
						float nx = ay * bz - az * by, ny = az * bx - ax * bz, nz = ax * by - ay * bx;
						if (nz > 0) { nx = -nx; ny = -ny; nz = -nz; }       // (the face we see)
						const float length = std::max(0.001f, sqrtf(nx * nx + ny * ny + nz * nz));
						const float sun = Clamp((nx * 0.76f + ny * 0.52f - nz * 0.4f) / length, 0.0f, 1.0f);
						const float light = 0.27f + 0.95f * sun + 0.1f * Rough(c * 3.1f + t * 11.0f, row * 7.7f);
						const float tall = (py[0] + py[1] + py[2]) / 3.0f;
						const rgb_color base = tall > 9.6f + 3.0f * Rough(c * 0.9f, row * 2.0f) ? make_color(236, 232, 245)
							: tall < 1.1f ? make_color(78, 80, 76) : make_color(124, 96, 112);
						const rgb_color color = Blend(make_color((uint8)std::min(255.0f, base.red * light * 1.06f),
							(uint8)std::min(255.0f, base.green * light), (uint8)std::min(255.0f, base.blue * (light * 0.9f + 0.1f))), Haze(), fog);
						Triangle(point[0], point[1], point[2], color);
					}
				}
			}
			BPoint rim[kRound];
			for (int i = 0; i < kRound; i++) {
				const float a = i * 6.28318f / kRound;
				float sx = 0, sy = 0;
				Project(mx + cosf(a) * kTubeBase, my + sinf(a) * kTubeBase, wall.z, sx, sy);
				rim[i] = BPoint(sx, sy);
			}
			// the dark of the tunnel, and the glow of its mouth
			for (int i = 0; i < kRound; i++) {
				float cx = 0, cy = 0;
				Project(mx, my, wall.z, cx, cy);
				Triangle(BPoint(cx, cy), rim[i], rim[(i + 1) % kRound], make_color(8, 6, 16));
			}
			const float beat = 0.75f + 0.25f * sinf(fSinceStart * 7.0f);
			fDrawer->SetDrawingMode(B_OP_ALPHA);
			fDrawer->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
			for (int ring = 0; ring < 5; ring++) {
				// (the grid of the tunnel within, running into the dark)
				const float depth = wall.z + ring * 2.6f - fmodf(fSinceStart * 5.0f, 2.6f) + 2.6f;
				float cx, cy, ex, ey;
				if (!Project(mx, my, wall.z, cx, cy) || !Project(mx + kTubeBase, my, wall.z, ex, ey))
					continue;
				const float shrink = (wall.z + fCam) / (depth + fCam), radius = (ex - cx) * shrink;
				fDrawer->SetPenSize(1.5f);
				fDrawer->SetHighColor(150, 110, 255, (uint8)(170 - ring * 28));
				fDrawer->StrokeEllipse(BPoint(cx, cy), radius, radius);
			}
			BPoint mouth[kRound];
			for (int i = 0; i < kRound; i++)
				mouth[i] = rim[i];
			fDrawer->SetPenSize(5.0f);
			fDrawer->SetHighColor(80, 235, 255, (uint8)(110 * beat));
			fDrawer->StrokePolygon(mouth, kRound, true);
			fDrawer->SetPenSize(2.0f);
			fDrawer->SetHighColor(210, 255, 255, (uint8)(255 * beat));
			fDrawer->StrokePolygon(mouth, kRound, true);
		}
	}

	// The stars in the black round the tube, in depth (parallax): they come on with the flight, the near ones faster and drawn
	// out into short streaks, and shift against the ship's moves and the bends of the tube.
	void DrawNight(float cx, float cy, float r)
	{
		fDrawer->Sync();
		const float least = (r + 3.0f) * (r + 3.0f);
		const float reach = hypotf(fWidth, fHeight) * 0.5f;
		const float bendX = CenterX(fTravelled + 34.0f) - CenterX(fTravelled), bendY = CenterY(fTravelled + 34.0f) - CenterY(fTravelled);
		const float shiftX = -(fShipX * 34.0f + bendX * 70.0f), shiftY = -(fShipY * 28.0f + bendY * 60.0f);
		for (int i = 0; i < kNightStars; i++) {
			const Night& star = fNight[i];
			const float c = cosf(star.angle) * reach, sn = sinf(star.angle) * reach;
			const float x = fCenterX + c * star.dist + shiftX * star.depth, y = fCenterY + sn * star.dist + shiftY * star.depth;
			if ((x - cx) * (x - cx) + (y - cy) * (y - cy) < least || x < -20 || y < -20 || x > fWidth + 20 || y > fHeight + 20)
				continue;
			const float twinkle = 0.8f + 0.2f * sinf(fSinceStart * (1.2f + star.kind * 0.27f) + star.phase);
			const float born = Clamp((star.dist - 0.12f) * 5.0f, 0.0f, 1.0f);
			const float light = (50.0f + 205.0f * std::max(star.bright, star.depth * 0.75f)) * twinkle * born;
			const int red = star.kind == 0 ? 150 : star.kind == 1 ? 255 : 230;
			const int green = star.kind == 0 ? 190 : star.kind == 1 ? 215 : 235;
			const int blue = star.kind == 1 ? 160 : 255;
			const bool big = star.depth > 0.62f;
			LightLine(x, y, x, y, red, green, blue, light * 0.6f, light * 0.6f, big);
			if (big)
				LightLine(x, y + 1, x + 1, y + 1, red, green, blue, light * 0.8f, light * 0.8f, false);
			// (the streak it leaves, as long as it goes in a moment: longer for the near ones and the faster we fly)
			const float drawn = fSpeed * 0.0042f * star.depth * (0.25f + star.dist) * (star.depth > 0.45f ? 0.16f : 0.06f);
			if (drawn * reach > 1.5f)
				LightLine(x, y, x - c * drawn, y - sn * drawn, red, green, blue, light * 0.6f, 0, false);
			if (star.bright > 0.86f && star.depth > 0.5f) {
				LightLine(x - 6, y, x + 7, y, red, green, blue, light * 0.3f, light * 0.3f, false);
				LightLine(x, y - 6, x, y + 7, red, green, blue, light * 0.3f, light * 0.3f, false);
			}
		}
		fDrawer->SetDrawingMode(B_OP_COPY);
	}

	// Open space: stars rushing past, and supernovas far off.
	void DrawSpace()
	{
		if (fOpenness < 0.02f && fNovas.empty())
			return;
		// the stars, the comets' trails and the supernovas are light added straight to the frame (hundreds of lines asked of the
		// screen's server take longer than a whole frame may): what the view has drawn must be there first
		fDrawer->Sync();
		const float reach = fWidth * 0.62f;
		for (int i = 0; i < 90 && fOpenness >= 0.02f && fScene == 0; i++) {
			const Star& star = fStars[i];
			const float d1 = star.dist, d2 = star.dist + 0.012f + star.dist * 0.07f;
			const float c = cosf(star.angle) * reach, sn = sinf(star.angle) * reach * 0.8f;
			const float seen = fOpenness * Clamp(star.dist * 3.0f, 0.0f, 1.0f);
			// the star's streak, and a thin line trailing back toward where it came from, fading out
			LightLine(fCenterX + c * d1, fCenterY + sn * d1, fCenterX + c * d2, fCenterY + sn * d2, 255, 255, 255, 200 * seen, 200 * seen,
				true);
			const float back = std::max(0.0f, d1 - 0.03f - star.dist * 0.2f);
			LightLine(fCenterX + c * d1, fCenterY + sn * d1, fCenterX + c * back, fCenterY + sn * back, 215, 230, 255, 110 * seen, 0,
				false);
		}
		for (size_t i = 0; i < fComets.size(); i++)
			DrawCometTrail(fComets[i]);
		for (size_t i = 0; i < fNovas.size(); i++) {
			const Nova& nova = fNovas[i];
			float sx, sy;
			if (!Project(nova.x, nova.y, nova.z, sx, sy))
				continue;
			const float t = nova.t;
			const float full = nova.size * fFocal / (nova.z + fCam);
			const float grow = 1.0f - expf(-t * 1.5f);
			const float left = Clamp(1.0f - (t - 1.3f) / (kNovaLife - 1.3f), 0.0f, 1.0f);
			const float shine = Clamp(t / 0.12f, 0.0f, 1.0f) * powf(left, 1.4f);
			// the shell cools as it goes: white, then orange, rose and blue
			const rgb_color shell = Cooling(t);
			const rgb_color white = { 255, 246, 232, 255 }, warm = { 255, 170, 90, 255 }, blue = { 90, 130, 255, 255 };
			// the flash, and the glow that stays at its heart
			if (t < 1.8f)      // (after that it is too faint to see, and it is the largest of them)
				fArt.Glow(fFrame, sx, sy, full * (0.8f + 2.2f * grow), warm, 0.55f * expf(-t * 1.3f));
			fArt.Glow(fFrame, sx, sy, full * (0.35f + 0.7f * grow), white, expf(-t * 2.2f) + 0.18f * shine);
			if (nova.photo >= 0) {
				// ... and what is left of it: a real remnant, coming out of the light
				const float seen = Clamp((t - 0.35f) / 0.9f, 0.0f, 1.0f) * powf(left, 0.9f);
				fArt.Photo(fFrame, nova.photo, sx, sy, full * (0.5f + 1.35f * grow + 0.05f * t), nova.angle + nova.spin * t, seen);
				fArt.Shell(fFrame, nova.shape, sx, sy, full * (0.4f + 2.3f * grow + 0.12f * t), nova.angle, shell, shine * 0.45f);
			} else {
				fArt.Shell(fFrame, nova.shape, sx, sy, full * (0.3f + 1.9f * grow + 0.09f * t), nova.angle + nova.spin * t, shell, shine);
				// (a second, slower shell within, turned the other way, gives it depth)
				fArt.Shell(fFrame, nova.shape + 1, sx, sy, full * (0.2f + 1.15f * grow + 0.04f * t), -nova.angle - nova.spin * t,
					t < 1.2f ? warm : blue, shine * 0.55f);
			}
		}
		for (size_t i = 0; i < fComets.size(); i++)
			DrawCometHead(fComets[i]);
		// a glint across the youngest ones
		for (size_t i = 0; i < fNovas.size(); i++) {
			const Nova& nova = fNovas[i];
			float sx, sy;
			if (nova.t > 1.0f || !Project(nova.x, nova.y, nova.z, sx, sy))
				continue;
			const float r = nova.size * fFocal / (nova.z + fCam) * 2.6f;
			fDrawer->SetPenSize(1.2f);
			fDrawer->SetHighColor(220, 235, 255, (uint8)(170 * (1.0f - nova.t)));
			fDrawer->StrokeLine(BPoint(sx - r, sy), BPoint(sx + r, sy));
			fDrawer->StrokeLine(BPoint(sx, sy - r * 0.7f), BPoint(sx, sy + r * 0.7f));
		}
	}

	// Where a comet was `back` seconds ago, on the screen, and how large a thing of its is drawn there (false: not to be seen).
	bool CometAt(const Comet& comet, float back, float& sx, float& sy, float& scale) const
	{
		const float x = comet.x - comet.vx * back, y = comet.y - comet.vy * back, z = comet.z - comet.vz * back;
		if (!Project(x, y, z, sx, sy))
			return false;
		scale = std::min(fFocal / (z + fCam), 150.0f);
		return true;
	}

	float CometSeen(const Comet& comet) const
	{
		return Clamp(comet.t * 0.9f, 0.0f, 1.0f) * Clamp((comet.z + fCam - 0.9f) / 3.0f, 0.0f, 1.0f);
	}

	// A line of light added to the frame, its strength (0 to 255) going from one end to the other; thick: two pixels wide.
	void LightLine(float x0, float y0, float x1, float y1, int red, int green, int blue, float from, float to, bool thick)
	{
		const float dx = x1 - x0, dy = y1 - y0;
		const int steps = (int)std::max(fabsf(dx), fabsf(dy)) + 1;
		if (steps > 4000 || (from < 4 && to < 4))
			return;
		uint8* bits = (uint8*)fFrame->Bits();
		const int32 row = fFrame->BytesPerRow();
		const bool steep = fabsf(dy) > fabsf(dx);
		for (int i = 0; i <= steps; i++) {
			const float u = (float)i / steps;
			const int x = (int)(x0 + dx * u), y = (int)(y0 + dy * u);
			if (x < 0 || y < 0 || x >= fWidth - 1 || y >= fHeight - 1)
				continue;
			const int light = (int)(from + (to - from) * u);
			for (int side = 0; side <= (thick ? 1 : 0); side++) {
				uint8* out = bits + (y + (steep ? 0 : side)) * row + (x + (steep ? side : 0)) * 4;
				out[0] = (uint8)std::min(255, out[0] + ((blue * light) >> 8));
				out[1] = (uint8)std::min(255, out[1] + ((green * light) >> 8));
				out[2] = (uint8)std::min(255, out[2] + ((red * light) >> 8));
			}
		}
	}

	// A comet's contrail: thin lines drawn out far behind it, along the way it came, fading.
	void DrawCometTrail(const Comet& comet)
	{
		const float seen = CometSeen(comet);
		for (int line = -1; line <= 1; line++) {
			const float reach = line == 0 ? 2.2f : 1.3f;      // (seconds of its way)
			BPoint last;
			bool have = false;
			for (int part = 0; part <= 16; part++) {
				const float u = part / 16.0f;
				float sx, sy, scale;
				if (!CometAt(comet, u * reach, sx, sy, scale))
					break;
				const BPoint at(sx + line * u * scale * 0.55f * comet.size, sy - fabsf((float)line) * u * scale * 0.12f);
				if (have)
					LightLine(last.x, last.y, at.x, at.y, 170, 235, 245, 150 * (1.0f - u + 1.0f / 16) * seen, 150 * (1.0f - u) * seen, false);
				last = at;
				have = true;
			}
		}
	}

	// Its head, a ball of white, teal and blue light, and the long soft tail behind it (light added to the frame). It grows as
	// it comes nearer.
	void DrawCometHead(const Comet& comet)
	{
		float hx, hy, scale;
		if (!CometAt(comet, 0, hx, hy, scale))
			return;
		const float seen = CometSeen(comet);
		const rgb_color teal = { 60, 220, 215, 255 }, blue = { 60, 120, 255, 255 }, white = { 235, 255, 255, 255 };
		const float wide = Clamp(scale * 0.34f * comet.size, 2.5f, 46.0f);
		for (int part = 18; part >= 1; part--) {
			const float u = part / 18.0f;
			float sx, sy, there;
			if (!CometAt(comet, u * 0.9f, sx, sy, there))
				continue;
			const float size = Clamp(there * 0.34f * comet.size, 2.0f, 46.0f) * (1.45f - u);
			fArt.Glow(fFrame, sx, sy, size, u < 0.4f ? teal : blue, 0.36f * (1.0f - u) * seen);
		}
		const float flicker = 1.0f + 0.08f * sinf(comet.t * 23.0f);
		fArt.Glow(fFrame, hx, hy, wide * 2.5f * flicker, blue, 0.55f * seen);
		fArt.Glow(fFrame, hx, hy, wide * 1.7f * flicker, teal, 0.9f * seen);
		fArt.Glow(fFrame, hx, hy, wide * 0.9f, white, seen);
		fArt.Glow(fFrame, hx, hy, wide * 0.5f, white, seen);
	}

	static rgb_color Cooling(float t)
	{
		static const float when[5] = { 0.0f, 0.5f, 1.4f, 2.8f, kNovaLife };
		static const uint8 color[5][3] = { { 255, 250, 238 }, { 255, 195, 100 }, { 255, 105, 75 }, { 185, 80, 190 }, { 60, 105, 215 } };
		int i = 0;
		while (i < 3 && t > when[i + 1])
			i++;
		const float k = Clamp((t - when[i]) / (when[i + 1] - when[i]), 0.0f, 1.0f);
		return make_color((uint8)(color[i][0] + (color[i + 1][0] - color[i][0]) * k),
			(uint8)(color[i][1] + (color[i + 1][1] - color[i][1]) * k), (uint8)(color[i][2] + (color[i + 1][2] - color[i][2]) * k));
	}

	void DrawSpikes()
	{
		const rgb_color hot = { 255, 70, 60, 240 }, tip = { 255, 235, 200, 255 };
		for (size_t i = 0; i < fSpikes.size(); i++) {
			const Spike& spike = fSpikes[i];
			float bx, by, tx, ty;
			SpikeEnds(spike, fTravelled, bx, by, tx, ty);
			// a cone: its foot a small ring on the wall, standing on the tube's wall
			const float dx = tx - bx, dy = ty - by, length = hypotf(dx, dy);
			if (length < 0.01f)
				continue;
			const float px = -dy / length, py = dx / length;      // across the spike
			const int sides = 6;
			float ex[sides], ey[sides], ez[sides];
			for (int k = 0; k < sides; k++) {
				const float a = k * 6.28318f / sides, across = cosf(a) * 0.2f, deep = sinf(a) * 0.2f;
				ex[k] = bx + px * across;
				ey[k] = by + py * across;
				ez[k] = spike.z + deep;
			}
			for (int k = 0; k < sides; k++) {
				const int next = (k + 1) % sides;
				Line(ex[k], ey[k], ez[k], ex[next], ey[next], ez[next], hot, true);
				Line(ex[k], ey[k], ez[k], tx, ty, spike.z, k % 2 ? hot : tip, true);
			}
		}
	}

	void DrawWall(const Wall& wall)
	{
		if (wall.gate && fScene == 1)
			return;       // (the mouth of a tunnel in a mountain stands in its place)
		if (wall.z < -fCam + 0.4f)
			return;
		const rgb_color hot = { 255, 90, 60, 230 };
		const rgb_color glow = { 255, 190, 100, 235 };
		const float mx = CenterX(fTravelled + wall.z), my = CenterY(fTravelled + wall.z);
		const float tube = wall.gate ? kTubeBase : RadiusAt(fTravelled + wall.z);
		const float hx = mx + wall.gapX, hy = my + wall.gapY;
		const bool thick = wall.z < 8.0f;
		const int sides = 32, bands = 8;
		// the panel is a round grid over the whole tube, with a round hole in it
		for (int j = 1; j <= bands; j++) {
			const float r = tube * j / bands, rIn = tube * (j - 1) / bands;
			for (int i = 0; i < sides; i++) {
				const float a1 = i * 6.28318f / sides, a2 = (i + 1) * 6.28318f / sides, am = (a1 + a2) / 2;
				// the piece of the ring
				float cx = mx + cosf(am) * r, cy = my + sinf(am) * r;
				float dx = cx - hx, dy = cy - hy;
				if (sqrtf(dx * dx + dy * dy) > wall.gapR + 0.03f)
					Line(mx + cosf(a1) * r, my + sinf(a1) * r, wall.z, mx + cosf(a2) * r, my + sinf(a2) * r, wall.z, hot, thick);
				// the piece of the spoke
				const float rm = (r + rIn) / 2;
				cx = mx + cosf(a1) * rm; cy = my + sinf(a1) * rm;
				dx = cx - hx; dy = cy - hy;
				if (sqrtf(dx * dx + dy * dy) > wall.gapR + 0.03f)
					Line(mx + cosf(a1) * rIn, my + sinf(a1) * rIn, wall.z, mx + cosf(a1) * r, my + sinf(a1) * r, wall.z, hot, thick);
			}
		}
		// the edge of the hole is bright, as a guide
		for (int i = 0; i < sides; i++) {
			const float a1 = i * 6.28318f / sides, a2 = (i + 1) * 6.28318f / sides;
			Line(hx + cosf(a1) * wall.gapR, hy + sinf(a1) * wall.gapR, wall.z, hx + cosf(a2) * wall.gapR, hy + sinf(a2) * wall.gapR,
				wall.z, glow, true);
		}
	}

	void DrawUfos(bool nearer)
	{
		for (size_t i = 0; i < fUfos.size(); i++) {
			const Ufo& ufo = fUfos[i];
			if ((ufo.z < fShipZ) != nearer)
				continue;
			float x, y, sx, sy;
			UfoPlace(ufo, x, y);
			if (!Project(x, y, ufo.z, sx, sy))
				continue;
			const float r = fFocal / (ufo.z + fCam) * 0.6f * ufo.size;
			const bool white = ufo.flash > 0;
			if (ufo.boss)
				DrawCaptive(ufo, x, y, sx, sy, r);
			rgb_color glow = { 120, 255, 170, 60 };
			fDrawer->SetHighColor(glow);
			fDrawer->FillEllipse(BPoint(sx, sy + r * 0.2f), r * 1.25f, r * 0.55f);
			fDrawer->SetDrawingMode(B_OP_COPY);
			rgb_color under = white ? make_color(255, 255, 255) : make_color(70, 76, 92);
			rgb_color body = white ? make_color(255, 255, 255) : ufo.boss ? make_color(196, 168, 92) : ufo.rear ? make_color(150, 110, 118)
				: make_color(150, 158, 175);
			rgb_color dome = white ? make_color(255, 255, 255) : make_color(120, 255, 170);
			fDrawer->SetHighColor(under);
			fDrawer->FillEllipse(BPoint(sx, sy + r * 0.16f), r * 0.8f, r * 0.2f);
			fDrawer->SetHighColor(dome);
			fDrawer->FillEllipse(BPoint(sx, sy - r * 0.2f), r * 0.42f, r * 0.34f);
			fDrawer->SetHighColor(body);
			fDrawer->FillEllipse(BPoint(sx, sy + r * 0.04f), r, r * 0.3f);
			for (int light = 0; light < 8; light++) {
				const float a = ufo.phase * 3.0f + light * 0.785f;
				const bool on = (light + (int)(ufo.phase * 4)) % 2 == 0;
				fDrawer->SetHighColor(on ? make_color(255, 220, 90) : make_color(255, 90, 60));
				fDrawer->FillEllipse(BPoint(sx + cosf(a) * r * 0.86f, sy + r * 0.07f + sinf(a) * r * 0.2f), r * 0.05f, r * 0.05f);
			}
			fDrawer->SetDrawingMode(B_OP_ALPHA);
		}
	}

	// The bursts, made as the supernovas are, small and quick: a white flash and a ragged shell that cools.
	void DrawBooms(bool onShip)
	{
		for (size_t i = 0; i < fBooms.size(); i++) {
			const Boom& boom = fBooms[i];
			if (boom.onShip != onShip || boom.t < 0 || boom.t > kBoomTime)
				continue;
			float sx, sy;
			const float z = boom.z + (onShip ? fShipZ : 0);
			if (!Project(boom.x + (onShip ? fShipX : 0), boom.y + (onShip ? fShipY : 0), z, sx, sy))
				continue;
			// (its shell and how it lies: from its place, which does not change)
			const int seed = (int)(fabsf(boom.x * 911.0f + boom.y * 577.0f + boom.size * 131.0f)) & 0xffff;
			const float u = boom.t / kBoomTime, grow = 1.0f - expf(-boom.t * 7.0f);
			const float fade = powf(Clamp(1.0f - u, 0.0f, 1.0f), 1.2f);
			const float full = std::min(190.0f, fFocal / (z + fCam) * 0.52f * boom.size);
			const rgb_color white = { 255, 244, 225, 255 }, warm = { 255, 150, 60, 255 };
			fArt.Glow(fFrame, sx, sy, full * (0.5f + 0.7f * grow), white, expf(-boom.t * 8.0f));
			fArt.Glow(fFrame, sx, sy, full * (0.6f + 1.1f * grow), warm, 0.55f * fade);
			fArt.Shell(fFrame, seed % NovaArt::kShapes, sx, sy, full * (0.35f + 1.35f * grow), (seed % 628) / 100.0f,
				Cooling(boom.t * 2.4f), fade);
		}
	}

	// A drop of light flying through the world: round and hot at the head, thinning to the tail, with a thin trail behind.
	void DrawTear(float hx, float hy, float hz, float tx, float ty, float tz, float lx, float ly, float lz, rgb_color head,
		rgb_color tail, rgb_color trail, rgb_color hot)
	{
		const float nearest = -fCam + 0.7f;
		float ax, ay, bx, by, cx, cy;
		if (!Project(hx, hy, std::max(nearest, hz), ax, ay) || !Project(tx, ty, std::max(nearest, tz), bx, by))
			return;
		if (Project(lx, ly, std::max(nearest, lz), cx, cy))
			LightLine(bx, by, cx, cy, trail.red, trail.green, trail.blue, 150, 0, false);
		const float wide = Clamp(fFocal / (std::max(nearest, hz) + fCam) * 0.075f, 2.2f, 17.0f);
		const float thin = Clamp(fFocal / (std::max(nearest, tz) + fCam) * 0.075f, 2.2f, 22.0f) * 0.34f;
		enum { kDabs = 11 };
		for (int k = 0; k < kDabs; k++) {
			// (from the tail to the head)
			const float u = k / (float)(kDabs - 1);
			const rgb_color color = make_color((uint8)(tail.red + (head.red - tail.red) * u), (uint8)(tail.green + (head.green - tail.green) * u),
				(uint8)(tail.blue + (head.blue - tail.blue) * u));
			fArt.Glow(fFrame, bx + (ax - bx) * u, by + (ay - by) * u, (thin + (wide - thin) * u * u) * 1.7f, color, 0.38f + 0.5f * u);
		}
		fArt.Glow(fFrame, ax, ay, wide * 2.1f, head, 0.95f);
		fArt.Glow(fFrame, ax, ay, wide * 0.8f, hot, 0.9f);
	}

	// The ship's lasers: red heads, blue-white tails.
	void DrawBolts()
	{
		const rgb_color red = { 255, 45, 35, 255 }, pale = { 170, 215, 255, 255 }, trail = { 190, 225, 255, 255 };
		const rgb_color hot = { 255, 205, 190, 255 };
		for (size_t i = 0; i < fBolts.size(); i++) {
			const Bolt& bolt = fBolts[i];
			DrawTear(bolt.x, bolt.y, bolt.z + 1.5f, bolt.x, bolt.y, std::max(fShipZ + 0.05f, bolt.z - 0.9f), bolt.x, bolt.y,
				std::max(fShipZ + 0.02f, bolt.z - 5.0f), red, pale, trail, hot);
		}
	}

	// The UFOs' fire: green heads, red tails, drawn along the way each one flies.
	void DrawShots(bool nearer)
	{
		const rgb_color green = { 60, 255, 90, 255 }, red = { 255, 55, 40, 255 }, trail = { 255, 110, 90, 255 };
		const rgb_color hot = { 215, 255, 210, 255 };
		for (size_t i = 0; i < fShots.size(); i++) {
			const Shot& shot = fShots[i];
			if ((shot.z < fShipZ) != nearer)
				continue;
			const float vz = shot.rear ? shot.vz : -(fSpeed + 22.0f), speed = std::max(1.0f, fabsf(vz));
			const float tail = (shot.rear ? 0.7f : 1.8f) / speed, line = (shot.rear ? 1.8f : 4.5f) / speed;
			DrawTear(shot.x, shot.y, shot.z, shot.x - shot.vx * tail, shot.y - shot.vy * tail, shot.z - vz * tail,
				shot.x - shot.vx * line, shot.y - shot.vy * line, shot.z - vz * line, green, red, trail, hot);
		}
	}

	// Below the big UFO, in its green tractor beam: the captive.
	void DrawCaptive(const Ufo& ufo, float x, float y, float sx, float sy, float r)
	{
		float cx, cy;
		const float scale = ufo.size / 2.8f;
		if (!Project(x, y + kBeamDrop * scale, ufo.z, cx, cy))
			return;
		const float tall = fFocal / (ufo.z + fCam) * kCaptiveTall * scale;
		const float top = sy + r * 0.2f, bottom = cy + tall * 0.62f, pulse = 0.8f + 0.2f * sinf(ufo.phase * 6.0f);
		BPoint wide[4] = { BPoint(sx - r * 0.34f, top), BPoint(sx + r * 0.34f, top), BPoint(cx + tall * 0.78f, bottom),
			BPoint(cx - tall * 0.78f, bottom) };
		fDrawer->SetHighColor(70, 255, 110, (uint8)(66 * pulse));
		fDrawer->FillPolygon(wide, 4);
		BPoint core[4] = { BPoint(sx - r * 0.18f, top), BPoint(sx + r * 0.18f, top), BPoint(cx + tall * 0.42f, bottom),
			BPoint(cx - tall * 0.42f, bottom) };
		fDrawer->SetHighColor(150, 255, 170, (uint8)(62 * pulse));
		fDrawer->FillPolygon(core, 4);
		// rings that climb the beam
		fDrawer->SetPenSize(2.0f);
		for (int k = 0; k < 4; k++) {
			const float u = fmodf(ufo.phase * 0.7f + k * 0.25f, 1.0f), at = bottom + (top - bottom) * u;
			const float half = tall * 0.78f + (r * 0.34f - tall * 0.78f) * u;
			fDrawer->SetHighColor(170, 255, 190, (uint8)(150 * (1.0f - u)));
			fDrawer->StrokeEllipse(BPoint(cx + (sx - cx) * u, at), half, half * 0.18f);
		}
		const BBitmap* picture = fDoodle[ufo.doodle][(int)(ufo.phase * 7.0f) % kDoodleFrames];
		if (picture == NULL)
			picture = fDoodle[ufo.doodle][0];
		if (picture != NULL) {
			const float high = tall, broad = tall * (picture->Bounds().Width() + 1) / (picture->Bounds().Height() + 1);
			const float float_ = sinf(ufo.phase * 2.3f) * tall * 0.07f;
			fDrawer->DrawBitmap(picture, picture->Bounds(), BRect(cx - broad / 2, cy - high / 2 + float_, cx + broad / 2,
				cy + high / 2 + float_), B_FILTER_BITMAP_BILINEAR);
		}
	}

	// The captive set free, flying up into the ship (it is not seen there again).
	void DrawRescue()
	{
		if (fRescue.active) {
			const float u = Clamp(fRescue.t / 1.6f, 0.0f, 1.0f), k = u * u * (3 - 2 * u);
			const float px = fRescue.x + (fShipSX - fRescue.x) * 0.5f, py = std::min(fRescue.y, fShipSY) - fHeight * 0.24f;
			const float x = fRescue.x * (1 - k) * (1 - k) + px * 2 * k * (1 - k) + fShipSX * k * k;
			const float y = fRescue.y * (1 - k) * (1 - k) + py * 2 * k * (1 - k) + fShipSY * k * k;
			const float high = std::max(10.0f, fRescue.size * (1.0f + 0.7f * sinf(3.14159f * k) - 0.85f * k));
			const BBitmap* picture = fDoodle[fRescue.doodle][(int)(fRescue.t * 14.0f) % kDoodleFrames];
			if (picture == NULL)
				picture = fDoodle[fRescue.doodle][0];
			fDrawer->Sync();
			fArt.Glow(fFrame, x, y, high * 0.9f, make_color(90, 255, 160), 0.5f);
			fDrawer->SetDrawingMode(B_OP_ALPHA);
			fDrawer->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
			if (picture != NULL && u < 0.97f) {
				const float broad = high * (picture->Bounds().Width() + 1) / (picture->Bounds().Height() + 1);
				fDrawer->DrawBitmap(picture, picture->Bounds(), BRect(x - broad / 2, y - high / 2, x + broad / 2, y + high / 2),
					B_FILTER_BITMAP_BILINEAR);
			}
		}
		if (fWelcome > 0 && !fCrashed) {
			fDrawer->Sync();
			fArt.Glow(fFrame, fShipSX, fShipSY, fShipSize * (1.8f - fWelcome), make_color(120, 255, 190), Clamp(fWelcome / 0.8f, 0.0f, 1.0f));
			fDrawer->SetDrawingMode(B_OP_ALPHA);
			fDrawer->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		}
	}

	// The smoke of the damage: puffs with the ragged shape of a supernova's shell, in its darker colours (violet, slate blue and a
	// near black), swelling, turning and thinning as they fall behind.
	void DrawSmoke()
	{
		if (fPuffs.empty())
			return;
		fDrawer->Sync();
		for (size_t i = 0; i < fPuffs.size(); i++) {
			const Puff& puff = fPuffs[i];
			const float u = puff.t / 1.25f, radius = fShipSize * (0.13f + 0.38f * u);
			const rgb_color color = puff.dark ? make_color(56, 40, 62) : (puff.shape % 2) == 0 ? make_color(132, 96, 142)
				: make_color(104, 112, 150);
			const float seen = Clamp(puff.t * 9.0f, 0.0f, 1.0f) * powf(1.0f - u, 1.2f);
			fArt.Smoke(fFrame, puff.shape, puff.x, puff.y, radius, puff.angle + puff.spin * puff.t, color, seen * (puff.dark ? 0.95f : 0.8f));
			if (u < 0.2f && Damage() >= 2)       // (embers in the youngest)
				fArt.Shell(fFrame, puff.shape + 1, puff.x, puff.y, radius * 0.8f, -puff.angle, make_color(255, 110, 40), (0.2f - u) * 3.5f);
		}
		fDrawer->SetDrawingMode(B_OP_ALPHA);
		fDrawer->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	}

	// The engines' flames: a long strip from each, and small ones that tear off and rush back past the ship; red and blue, with
	// the filaments of a supernova in them. Shorter while the brake is on.
	void DrawExhaust(float sx, float sy, float size, float awayX, float awayY)
	{
		fDrawer->Sync();
		const float roll = Clamp(fVx / 2.4f, -1.0f, 1.0f) * 0.55f, cr = cosf(roll), sr = sinf(roll), u = size * 0.5f;
		// (back from the ship: away from the far end of the way, and a little down)
		float dx = awayX * 0.7f - sr * 0.25f, dy = awayY * 0.5f + 0.85f * cr;
		const float length = std::max(0.001f, hypotf(dx, dy));
		dx /= length;
		dy /= length;
		const float power = fBrake ? 0.55f : 0.85f + Clamp((fSpeed - 14.0f) / 14.0f, 0.0f, 1.0f) * 0.4f;
		for (int side = -1; side <= 1; side += 2) {
			const float lx = side * 0.18f, ly = 0.46f;
			const float x = sx + (lx * cr - ly * sr) * u, y = sy + (lx * sr + ly * cr) * u;
			const float flick = 1.0f + 0.12f * sinf(fSinceStart * 37.0f + side * 2.0f) + 0.07f * sinf(fSinceStart * 61.0f + side);
			fArt.Flame(fFrame, 1 + (side > 0), x, y, dx, dy, size * 1.25f * power * flick, size * 0.105f, fSinceStart * 2.3f, 1.0f);
		}
		for (int i = 0; i < 6; i++) {
			const float t = fmodf(fSinceStart * 2.1f + i * 0.167f, 1.0f);
			const float spread = ((i % 2) == 0 ? -1.0f : 1.0f) * (0.1f + 0.09f * (i / 2)) * size;
			const float start = size * (0.35f + t * 1.35f);
			fArt.Flame(fFrame, i, sx + spread * cr + dx * start, sy + size * 0.18f + spread * sr + dy * start, dx, dy,
				size * 0.42f * power, size * 0.04f, fSinceStart * 3.1f + i * 0.31f, (1.0f - t) * 0.85f);
		}
	}

	// A round burst about the ship, made as the supernovas are: a white flash, a ragged shell that swells and cools, a second one
	// turned the other way within. age: how old; lasts: how long; reach: how large it grows, against the ship.
	void DrawShipNova(float sx, float sy, float size, float age, float lasts, float reach)
	{
		if (age < 0 || age >= lasts)
			return;
		const float u = age / lasts, grow = 1.0f - expf(-u * 4.0f);
		const float fade = powf(1.0f - u, 1.15f);
		const float full = size * reach;
		const int shape = ((int)fScore + (int)fShield * 3) % NovaArt::kShapes;
		const rgb_color white = { 255, 246, 232, 255 }, warm = { 255, 150, 65, 255 }, rose = { 255, 80, 90, 255 };
		fDrawer->Sync();
		fArt.Glow(fFrame, sx, sy, full * (0.7f + 0.8f * grow), warm, 0.65f * fade);
		fArt.Glow(fFrame, sx, sy, full * (0.4f + 0.4f * grow), white, expf(-u * 7.0f));
		fArt.Shell(fFrame, shape, sx, sy, full * (0.55f + 1.15f * grow), u * 0.9f + shape, Cooling(u * 2.6f), fade);
		fArt.Shell(fFrame, shape + 1, sx, sy, full * (0.35f + 0.8f * grow), -u * 1.4f - shape, u < 0.5f ? warm : rose, 0.75f * fade);
		fDrawer->SetDrawingMode(B_OP_ALPHA);
		fDrawer->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	}

	void DrawShip()
	{
		float sx, sy;
		if (!Project(fShipX, fShipY, fShipZ, sx, sy))
			return;
		if (fCrashed && !fCaptiveLost) {
			// the end of the ship: a supernova of its own, in the shape of those far off
			DrawShipNova(sx, sy, fWidth * 0.059f, fCrashTime, 2.6f, 3.2f);
			return;
		}
		// seen from behind and above: smaller, a little flattened (it leans away from us), its nose toward the far end of the tube,
		// with the fire of its engines and streaks that rush back past it
		const float size = fWidth * 0.059f * powf(kCameraBack / std::max(0.9f, fCam + fShipZ), 0.75f);
				const float cx = fWidth / 2, cy = fHeight / 2;
		float dirx = sx - cx, diry = sy - cy;
		const float length = sqrtf(dirx * dirx + diry * diry);
		if (length > 1) { dirx /= length; diry /= length; } else { dirx = 0; diry = 1; }
		DrawExhaust(sx, sy, size, dirx, diry);
		fDrawer->SetDrawingMode(B_OP_ALPHA);
		fDrawer->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		if (fAurora > 0)
			DrawAurora(sx, sy, size);
		// the ship itself, drawn from behind: a delta wing with two engines, a canopy and two tail fins, rolling into the turns
		float roll = Clamp(fVx / 2.4f, -1.0f, 1.0f) * 0.55f;
		if (fShock > 0 && fShock < 1.9f) {
			// the shock wave of a supernova: the ship rocks from side to side and settles
			const float shake = fShockForce * expf(-fShock * 2.1f) * Clamp(fShock * 12.0f, 0.0f, 1.0f);
			roll += sinf(fShock * 15.0f) * 0.34f * shake;
			sx += sinf(fShock * 12.0f) * size * 0.16f * shake;
			sy += sinf(fShock * 21.0f) * size * 0.05f * shake;
		}
		const float cr = cosf(roll), sr = sinf(roll), u = size * 0.5f;
		fShipSX = sx;
		fShipSY = sy;
		fShipSize = size;
		fDrawer->SetDrawingMode(B_OP_COPY);
		struct P { float x, y; };
		#define PT(px, py) BPoint(sx + ((px) * cr - (py) * sr) * u, sy + ((px) * sr + (py) * cr) * u)
		#define POLY(color, ...) do { const P v[] = { __VA_ARGS__ }; BPoint pts[8]; \
			const int n = (int)(sizeof(v) / sizeof(v[0])); \
			for (int k = 0; k < n; k++) pts[k] = PT(v[k].x, v[k].y); \
			fDrawer->SetHighColor(color); fDrawer->FillPolygon(pts, n); } while (0)
		const rgb_color wingDark = { 70, 78, 96, 255 }, wing = { 150, 160, 180, 255 }, top = { 215, 222, 235, 255 };
		const rgb_color orange = { 240, 120, 40, 255 }, canopy = { 60, 150, 255, 255 }, engine = { 30, 32, 40, 255 };
		// the fins stand behind the wings
		POLY(orange, {-0.62f, 0.30f}, {-0.56f, -0.42f}, {-0.46f, 0.30f});
		POLY(orange, {0.62f, 0.30f}, {0.56f, -0.42f}, {0.46f, 0.30f});
		// the wings, the shadowed underside first
		POLY(wingDark, {-1.0f, 0.34f}, {-0.2f, -0.08f}, {0.2f, -0.08f}, {1.0f, 0.34f}, {0.3f, 0.46f}, {-0.3f, 0.46f});
		POLY(wing, {-1.0f, 0.30f}, {-0.2f, -0.12f}, {0.2f, -0.12f}, {1.0f, 0.30f}, {0.3f, 0.38f}, {-0.3f, 0.38f});
		// the stripe along the wing's edge
		POLY(orange, {-1.0f, 0.30f}, {-0.86f, 0.22f}, {-0.2f, 0.30f}, {-0.3f, 0.38f});
		POLY(orange, {1.0f, 0.30f}, {0.86f, 0.22f}, {0.2f, 0.30f}, {0.3f, 0.38f});
		// the body and the canopy
		POLY(top, {-0.2f, -0.12f}, {0.2f, -0.12f}, {0.32f, 0.38f}, {-0.32f, 0.38f});
		POLY(canopy, {-0.09f, -0.06f}, {0.09f, -0.06f}, {0.14f, 0.18f}, {-0.14f, 0.18f});
		// the engines
		POLY(engine, {-0.30f, 0.30f}, {-0.06f, 0.30f}, {-0.06f, 0.50f}, {-0.30f, 0.50f});
		POLY(engine, {0.06f, 0.30f}, {0.30f, 0.30f}, {0.30f, 0.50f}, {0.06f, 0.50f});
		// the damage, worse with each hit: scorched hull, a torn wing, a broken fin and cracks
		const int damage = Damage();
		const rgb_color scorch = { 38, 30, 30, 255 }, soot = { 74, 62, 58, 255 }, ember = { 255, 120, 30, 255 }, torn = { 12, 12, 16, 255 };
		if (damage >= 1) {
			POLY(soot, {-0.84f, 0.28f}, {-0.66f, 0.13f}, {-0.55f, 0.19f}, {-0.42f, 0.22f}, {-0.50f, 0.34f}, {-0.64f, 0.31f}, {-0.76f, 0.35f});
			POLY(scorch, {-0.73f, 0.27f}, {-0.62f, 0.18f}, {-0.50f, 0.25f}, {-0.62f, 0.30f});
			POLY(ember, {-0.65f, 0.23f}, {-0.59f, 0.22f}, {-0.58f, 0.27f});
		}
		if (damage >= 2) {
			POLY(soot, {0.30f, 0.11f}, {0.45f, 0.17f}, {0.57f, 0.15f}, {0.72f, 0.30f}, {0.55f, 0.29f}, {0.46f, 0.37f}, {0.31f, 0.26f});
			POLY(scorch, {0.40f, 0.20f}, {0.56f, 0.20f}, {0.62f, 0.29f}, {0.47f, 0.31f});
			POLY(ember, {0.48f, 0.23f}, {0.55f, 0.24f}, {0.50f, 0.29f});
			POLY(torn, {1.03f, 0.35f}, {0.80f, 0.24f}, {0.87f, 0.32f}, {0.74f, 0.35f}, {0.83f, 0.38f}, {0.72f, 0.46f}, {0.95f, 0.40f});
		}
		if (damage >= 3) {
			POLY(torn, {-0.66f, -0.45f}, {-0.46f, -0.45f}, {-0.49f, -0.12f}, {-0.54f, -0.20f}, {-0.57f, -0.08f}, {-0.64f, -0.18f});
			POLY(soot, {-0.22f, 0.02f}, {-0.06f, -0.10f}, {0.07f, 0.05f}, {0.20f, 0.10f}, {0.10f, 0.28f}, {-0.07f, 0.20f}, {-0.24f, 0.30f});
			POLY(scorch, {-0.10f, 0.07f}, {0.05f, 0.09f}, {0.08f, 0.21f}, {-0.07f, 0.17f});
			POLY(torn, {-1.03f, 0.35f}, {-0.90f, 0.25f}, {-0.88f, 0.34f}, {-0.78f, 0.37f}, {-0.92f, 0.42f});
		}
		if (damage >= 1) {
			// cracks, more of them
			static const float crack[6][4] = { { -0.46f, 0.24f, -0.27f, 0.16f }, { -0.27f, 0.16f, -0.24f, 0.27f }, { 0.22f, 0.02f, 0.33f, 0.20f },
				{ 0.33f, 0.20f, 0.24f, 0.31f }, { -0.07f, -0.05f, 0.03f, 0.07f }, { 0.03f, 0.07f, -0.02f, 0.16f } };
			fDrawer->SetHighColor(20, 18, 22);
			fDrawer->SetPenSize(1.6f);
			for (int k = 0; k < damage * 2; k++)
				fDrawer->StrokeLine(PT(crack[k][0], crack[k][1]), PT(crack[k][2], crack[k][3]));
		}
		if (damage >= 2) {
			// fire licking out of the holes
			fDrawer->Sync();
			static const float spot[3][2] = { { -0.60f, 0.24f }, { 0.52f, 0.25f }, { 0.00f, 0.12f } };
			for (int k = 0; k < damage; k++) {
				const float flick = 0.6f + 0.4f * sinf(fSinceStart * 31.0f + k * 2.3f) * sinf(fSinceStart * 17.0f + k);
				fArt.Glow(fFrame, sx + (spot[k][0] * cr - spot[k][1] * sr) * u, sy + (spot[k][0] * sr + spot[k][1] * cr) * u,
					size * (0.10f + 0.03f * damage) * (0.7f + flick), make_color(255, 120, 35), 0.8f * flick);
			}
		}
		#undef POLY
		#undef PT
		// their fire, over them
		fDrawer->SetDrawingMode(B_OP_ALPHA);
		fDrawer->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		for (int side = -1; side <= 1; side += 2) {
			const float lx = side * 0.18f, ly = 0.50f;
			const float fx = sx + (lx * cr - ly * sr) * u, fy = sy + (lx * sr + ly * cr) * u;
			rgb_color outer = { 90, 150, 255, 150 }, inner = { 235, 248, 255, 240 };
			const float flick = 1.0f + 0.35f * sinf(fSinceStart * 40 + side);
			fDrawer->SetHighColor(outer);
			fDrawer->FillEllipse(BPoint(fx, fy), size * 0.085f, size * 0.065f * flick);
			fDrawer->SetHighColor(inner);
			fDrawer->FillEllipse(BPoint(fx, fy), size * 0.05f, size * 0.038f);
		}
		if (fHurt > 0)
			DrawShipNova(sx, sy, size, kHurtTime - fHurt, kHurtTime, 1.15f);
	}

	// Round the ship, for a few seconds after a shield has come back: a pulsing aurora of blue and teal.
	void DrawAurora(float sx, float sy, float size)
	{
		const float shown = kAuroraTime - fAurora;
		const float strength = Clamp(shown / 0.3f, 0.0f, 1.0f) * Clamp(fAurora / 1.2f, 0.0f, 1.0f) * (0.74f + 0.26f * sinf(shown * 9.0f));
		const rgb_color teal = { 40, 225, 205, 255 }, blue = { 50, 120, 255, 255 };
		fDrawer->Sync();
		fArt.Glow(fFrame, sx, sy, size * (1.35f + 0.12f * sinf(shown * 9.0f)), teal, 0.62f * strength);
		fArt.Glow(fFrame, sx, sy - size * 0.1f, size * 1.9f, blue, 0.34f * strength);
		fDrawer->SetDrawingMode(B_OP_ALPHA);
		fDrawer->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		// its ribbons, waving round the ship
		for (int k = 0; k < 3; k++) {
			enum { kPoints = 48 };
			BPoint points[kPoints];
			const float base = size * (0.66f + 0.11f * k);
			for (int i = 0; i < kPoints; i++) {
				const float a = i * 6.28318f / kPoints;
				const float r = base * (1.0f + 0.09f * sinf(5 * a + shown * (6.0f - k) + k * 2.1f) + 0.06f * sinf(3 * a - shown * 4.0f + k));
				points[i] = BPoint(sx + cosf(a) * r, sy + sinf(a) * r * 0.7f);
			}
			rgb_color color = k == 1 ? blue : teal;
			color.alpha = (uint8)((170 - 40 * k) * strength);
			fDrawer->SetHighColor(color);
			fDrawer->SetPenSize(3.5f - k);
			fDrawer->StrokePolygon(points, kPoints, true);
		}
	}

	void DrawHud()
	{
		fDrawer->SetDrawingMode(B_OP_ALPHA);
		BFont font(be_bold_font);
		font.SetSize(24);
		fDrawer->SetFont(&font);
		fDrawer->SetHighColor(255, 255, 255, 230);
		char text[96];
		snprintf(text, sizeof(text), "Score %d", (int)fScore);
		fDrawer->DrawString(text, BPoint(30, 50));
		font.SetSize(15);
		fDrawer->SetFont(&font);
		snprintf(text, sizeof(text), "Speed %d%s", (int)(fSpeed * 10), fBrake ? "   BRAKE" : "");
		fDrawer->DrawString(text, BPoint(30, 76));
		// (always there, beside the speed)
		fDrawer->SetHighColor(255, 215, 110, 220);
		fDrawer->DrawString("Use right mouse button to slow down", BPoint(30 + std::max(150.0f, font.StringWidth(text) + 28), 76));
		// the shields: three bars, the one being charged filling up
		for (int pip = 0; pip < 3; pip++) {
			const BRect bar(30 + pip * 30, 92, 54 + pip * 30, 102);
			fDrawer->SetHighColor(pip < fShield ? make_color(90, 220, 255, 230) : make_color(90, 90, 110, 120));
			fDrawer->FillRoundRect(bar, 3, 3);
			if (pip == fShield && fRegenWait <= 0 && fRegen > 0.02f) {
				fDrawer->SetHighColor(40, 225, 205, 210);
				fDrawer->FillRoundRect(BRect(bar.left, bar.top, bar.left + bar.Width() * fRegen, bar.bottom), 3, 3);
			}
		}
		const char* state;
		char charging[48];
		rgb_color tone = { 255, 255, 255, 230 };
		if (fShield >= 3) {
			state = fAurora > 0 ? "full (restored)" : "full";
			tone = make_color(120, 230, 255, 230);
		} else if (fCrashed) {
			state = "gone";
			tone = make_color(255, 110, 90, 235);
		} else if (fRegenWait > 0) {
			state = "not regenerating (recently hit)";
			tone = make_color(255, 150, 100, 235);
		} else {
			snprintf(charging, sizeof(charging), "regenerating %d%%", (int)(fRegen * 100));
			state = charging;
			tone = make_color(70, 235, 210, 240);
		}
		snprintf(text, sizeof(text), "Shields %d of 3:  %s", fShield < 0 ? 0 : fShield, state);
		fDrawer->SetHighColor(tone);
		fDrawer->DrawString(text, BPoint(130, 102));
		fDrawer->SetHighColor(255, 255, 255, 230);
		if (fRear == 1 || fRear == 2) {
			if (!fCrashed)
				DrawAlert("DANGER DANGER", fRearTime, 1.0f);
			font.SetSize(15);
			fDrawer->SetFont(&font);
		} else if (fAlertTime > 0 && !fCrashed) {
			DrawAlert(fAlert, kAlertTime - fAlertTime, Clamp(fAlertTime / 0.6f, 0.0f, 1.0f));
			font.SetSize(15);
			fDrawer->SetFont(&font);
		}
		if (fBannerTime > 0 && fBanner[0] != 0) {
			font.SetSize(30);
			const float most = fWidth - 60.0f, wide = font.StringWidth(fBanner);
			if (wide > most)
				font.SetSize(30 * most / wide);
			fDrawer->SetFont(&font);
			// (with a shadow: the snow behind it may be as white as it is)
			fDrawer->SetHighColor(0, 0, 0, (uint8)(200 * Clamp(fBannerTime / 1.2f, 0.0f, 1.0f)));
			fDrawer->DrawString(fBanner, BPoint(fCenterX - font.StringWidth(fBanner) / 2 + 2, 112));
			fDrawer->SetHighColor(255, 255, 255, (uint8)(240 * Clamp(fBannerTime / 1.2f, 0.0f, 1.0f)));
			fDrawer->DrawString(fBanner, BPoint(fCenterX - font.StringWidth(fBanner) / 2, 110));
			font.SetSize(15);
			fDrawer->SetFont(&font);
		}
		if (fSinceStart < 8.0f) {
			fDrawer->SetHighColor(255, 255, 255, (uint8)(220 * Clamp(1.0f - (fSinceStart - 5.0f) / 3.0f, 0.0f, 1.0f)));
			fDrawer->DrawString("Follow the wormhole with the arrow keys   Left button or Space fires   Right button brakes   Esc quits", BPoint(30, fHeight - 40));
		}
		if (fCrashed && fCrashTime > 0.8f) {
			font.SetSize(44);
			fDrawer->SetFont(&font);
			fDrawer->SetHighColor(255, 255, 255, 240);
			const char* over = "Game Ended";
			fDrawer->DrawString(over, BPoint(fCenterX - font.StringWidth(over) / 2, fCenterY + 10));
			DrawButton(ResumeButton(), "Resume from here  (Enter)", fMouseOverResume);
			DrawButton(RestartButton(), "Start over  (R)", fMouseOverRestart);
		}
	}

	// A flashing red message with a red border all the way round it.
	void DrawAlert(const char* text, float age, float seen)
	{
		const bool lit = fmodf(age, 0.6f) < 0.4f;
		BFont font(be_bold_font);
		font.SetSize(42);
		const float most = fWidth - 140.0f, full = font.StringWidth(text);
		if (full > most)
			font.SetSize(42 * most / full);
		fDrawer->SetFont(&font);
		const float wide = font.StringWidth(text);
		const BRect box(floorf(fCenterX - wide / 2 - 34), 130, ceilf(fCenterX + wide / 2 + 34), 212);
		fDrawer->SetDrawingMode(B_OP_ALPHA);
		fDrawer->SetHighColor(40, 0, 0, (uint8)(150 * seen));
		fDrawer->FillRoundRect(box, 12, 12);
		fDrawer->SetHighColor(255, 40, 30, (uint8)((lit ? 255 : 80) * seen));
		fDrawer->SetPenSize(5.0f);
		fDrawer->StrokeRoundRect(box, 12, 12);
		fDrawer->SetPenSize(1.0f);
		fDrawer->SetHighColor(255, 70, 50, (uint8)((lit ? 255 : 110) * seen));
		fDrawer->DrawString(text, BPoint(fCenterX - wide / 2, 186));
	}

	BRect ResumeButton() const { return BRect(fCenterX - 290, fCenterY + 50, fCenterX - 10, fCenterY + 100); }
	BRect RestartButton() const { return BRect(fCenterX + 10, fCenterY + 50, fCenterX + 290, fCenterY + 100); }

	void DrawButton(BRect box, const char* label, bool over)
	{
		fDrawer->SetDrawingMode(B_OP_ALPHA);
		fDrawer->SetHighColor(over ? make_color(70, 170, 220, 235) : make_color(20, 30, 50, 215));
		fDrawer->FillRoundRect(box, 10, 10);
		fDrawer->SetHighColor(120, 220, 255, 255);
		fDrawer->SetPenSize(2.0f);
		fDrawer->StrokeRoundRect(box, 10, 10);
		BFont font(be_bold_font);
		font.SetSize(18);
		fDrawer->SetFont(&font);
		fDrawer->SetHighColor(255, 255, 255, 255);
		fDrawer->DrawString(label, BPoint(box.left + (box.Width() - font.StringWidth(label)) / 2, box.top + 31));
	}

	BBitmap* fBackdrop;
	BBitmap* fFrame;
	BView* fDrawer;
	int fWidth, fHeight;
	float fFocal, fCenterX, fCenterY;
	bool fLeft, fRight, fUp, fDown, fFire, fBrake;
	BMessageRunner* fRunner;
	bigtime_t fLast;
	bigtime_t fLastDone;

	float fShipX, fShipY, fVx, fVy;
	float fSpeed, fScore, fScroll, fFireWait, fNextWall, fSinceStart, fTravelled;
	float fPhase[4];
	std::vector<Seg> fThin, fThick;
	bool fCrashed;
	float fCrashTime;
	std::vector<Wall> fWalls;
	std::vector<Bolt> fBolts;
	std::vector<OpenSpan> fOpenSpans;
	std::vector<Nova> fNovas;
	std::vector<Comet> fComets;
	struct Night { float angle, dist, depth, bright, phase; int kind; };
	Night fNight[kNightStars];
	int fHeld;                         // the doodle held captive now (-1: none)
	float fPairTime, fNextPair;        // the captive's UFO in the tube: how long it has been there (0: not), and when it comes
	bool fCaptiveLost;                 // the game ended because the captive was hurt
	bool fMainSeen;                    // its one visit of this flight in the open has been made
	float fEscortWait;                 // how long a place among its escorts has been empty
	int fScene, fNextScene;            // what the tube opens to: 0 the desktop's open space, 1 mountains
	float fEnter;                      // the darkness of the tunnel's mouth, just entered
	BBitmap* fSky;                     // the sky over the mountains, made once
	float fCam;                        // how far behind the ship's plane the camera is
	float fShipZ, fVz;                 // the ship nearer or farther (only while attacked from behind)
	int fRear;                         // 0 no attack from behind, 1 warned, 2 under attack, 3 they shoot past
	float fRearTime, fNextRear, fRearX;
	std::vector<Puff> fPuffs;
	float fSmokeWait, fShipSX, fShipSY, fShipSize, fWelcome, fNextMain;
	int fLastDoodle;
	Rescue fRescue;
	BBitmap* fDoodle[kDoodles][kDoodleFrames];
	float fRegenWait, fRegen, fAurora; // shields: how long since the last hit still to wait, how far the next one is charged, and
	                                   // how long the aurora of one just restored still glows
	float fNextComet, fShock, fShockForce;     // the shock wave of a supernova reaching the ship: its age, below 0 on its way
	NovaArt fArt;
	Star fStars[90];
	int fState;                 // 0 tube, 1 open space planned, 2 open space, 3 the UFOs leave, 4 the new tube is there
	float fOpenTime, fFleeTime, fNextOpenU, fNextNova, fNextWave, fOpenness, fBannerTime;
	char fBanner[160];
	char fAlert[96];
	float fAlertTime, fIntro;
	BBitmap* fLeaf;              // the leaf of the intro
	BBitmap** fLevels;           // the backdrop, from the dimmed one (0) to the brightest (kLevels - 1): drawing one is cheap, blending is not
	std::vector<Squeeze> fSqueezes;
	std::vector<Spike> fSpikes;
	float fNextSqueezeU, fNextSpikeU, fGrace;
	bool fMouseOverResume, fMouseOverRestart, fCursorShown;
	std::vector<Ufo> fUfos;
	std::vector<Shot> fShots;
	std::vector<Boom> fBooms;
	int fShield;
	float fHurt, fNextUfo;
};


class GameWindow : public BWindow {
public:
	GameWindow(BRect frame, BBitmap* backdrop, BBitmap** levels)
		:
		BWindow(frame, "Desktop Portals (a space game)", B_NO_BORDER_WINDOW_LOOK, B_MODAL_ALL_WINDOW_FEEL,
			B_NOT_RESIZABLE | B_NOT_MOVABLE | B_NOT_ZOOMABLE | B_ASYNCHRONOUS_CONTROLS | B_AVOID_FRONT)
	{
		AddChild(new GameView(Bounds(), backdrop, levels));
	}

	virtual bool QuitRequested()
	{
		be_app->PostMessage(B_QUIT_REQUESTED);
		return true;
	}
};


// The other windows are put away while the game is played (minimized) and brought back when it ends: their tokens are kept.
static std::vector<int32> sPutAway;

static void PutWindowsAway()
{
	int32* tokens = NULL;
	int32 count = 0;
	const int32 workspace = current_workspace();
	if (BPrivate::get_window_order(workspace, &tokens, &count) != B_OK || tokens == NULL)
		return;
	const team_id own = be_app->Team();
	for (int32 i = 0; i < count; i++) {       // (the front one first)
		client_window_info* info = get_window_info(tokens[i]);
		if (info == NULL)
			continue;
		if (info->team != own && info->feel == B_NORMAL_WINDOW_FEEL && !info->is_mini && info->show_hide_level <= 0
			&& (info->workspaces & (1 << workspace)) != 0 && info->layer > 0) {
			sPutAway.push_back(info->server_token);
			do_window_action(info->server_token, B_MINIMIZE_WINDOW, BRect(), false);
		}
		free(info);
	}
	free(tokens);
}

static void BringWindowsBack()
{
	// (the back one first, so that the one that was in front is in front again)
	for (int32 i = (int32)sPutAway.size() - 1; i >= 0; i--)
		do_window_action(sPutAway[i], B_BRING_TO_FRONT, BRect(), false);
	sPutAway.clear();
}


class GameApp : public BApplication {
public:
	GameApp()
		:
		BApplication(kGameSignature),
		fWindow(NULL)
	{
	}

	virtual void ReadyToRun()
	{
		PutWindowsAway();
		if (!sPutAway.empty())
			snooze(450000);       // (the picture of the desktop is taken when they are gone)
		BScreen screen;
		BBitmap* shot = NULL;
		// the desktop as it is now: the window shows it behind the game (taken before the window is there)
		BBitmap** levels = NULL;
		if (screen.GetBitmap(&shot, false) == B_OK && shot != NULL) {
			// the open space shows the desktop nearly as it is: the steps between the dimmed picture and that, made once
			levels = new BBitmap*[kLevels];
			for (int i = 1; i < kLevels; i++)
				levels[i] = new BBitmap(shot);
			for (int i = 1; i < kLevels; i++)
				Dim(levels[i], 0.28f + 0.62f * i / (kLevels - 1));
			levels[0] = shot;
			Dim(shot, 0.28f);
		}
		app_info info;
		BPath path;
		if (GetAppInfo(&info) == B_OK && path.SetTo(&info.ref) == B_OK && path.GetParent(&path) == B_OK
			&& path.Append("sounds") == B_OK)
			sSounds.Start(path.Path());
		fWindow = new GameWindow(screen.Frame(), shot, levels);
		fWindow->Show();
		HideCursor();
	}

	virtual bool QuitRequested()
	{
		sSounds.Stop();
		ShowCursor();
		BringWindowsBack();
		return true;
	}

private:
	// (a little darker, so that the grid shows)
	static void Dim(BBitmap* shot, float by)
	{
		uint8* bits = (uint8*)shot->Bits();
		const int32 length = shot->BitsLength();
		for (int32 i = 0; i + 3 < length; i += 4) {
			bits[i] = (uint8)(bits[i] * by);
			bits[i + 1] = (uint8)(bits[i + 1] * by);
			bits[i + 2] = (uint8)(bits[i + 2] * by);
		}
	}

	GameWindow* fWindow;
};


int main()
{
	srand((unsigned)system_time());
	GameApp app;
	app.Run();
	return 0;
}
