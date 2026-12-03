// SnakeSpaceGame: "Desktop Space Game", an animated doodle of SnakeTracker (64-bit only, C++17).
//
// A window as big as the screen, over the desktop, with a picture of the desktop as its backdrop: the player's ship flies
// forward through a winding tube of grid, which bends up, down and round, and has to follow it and to get through the round
// holes of the grid walls that come at it. Arrow keys
// (and W A S D) steer, the left mouse button (or Space) fires lasers, the right mouse button holds a brake, Enter goes on from the crash place (R starts over)
// after a crash, Esc quits and shows the desktop.
//
// Phase 1: the ship, the tunnel, the walls, crashing, score. Phase 2: UFOs that come in, fire plasma at the ship (three shields)
// and can be shot down; the lasers stop at the grid walls. (Phase 3: the recognition engine
// shaping the walls and helping the ship, from the maps SnakeTracker makes of the wallpaper.)
#include <Application.h>
#include <Bitmap.h>
#include <Cursor.h>
#include <Font.h>
#include <IconUtils.h>
#include <InterfaceDefs.h>
#include <MessageRunner.h>
#include <OS.h>
#include <Screen.h>
#include <View.h>
#include <Window.h>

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
	int hp;
};

struct Shot {                   // the plasma the UFOs fire (x, y: where, as for the ship)
	float x, y, z, vx, vy;
};

struct OpenSpan {               // a stretch of the way where there is no tube, only the desktop (to: infinity while it lasts)
	float from, to;
};

struct Nova {                   // a supernova, far away
	float x, y, z, t, size;
};

struct Star {
	float angle, dist;
};

struct Boom {
	float x, y, z, t, size;
};

struct Seg {
	float x1, y1, x2, y2;
	rgb_color color;
};

struct Bolt {
	float x, y, z;
};

static float Random()
{
	return rand() / (float)RAND_MAX;
}

static float Clamp(float value, float least, float most)
{
	return value < least ? least : (value > most ? most : value);
}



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
		fMouseOverResume = fMouseOverRestart = false;
		Reset();
	}

	~GameView()
	{
		delete fRunner;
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
		fSpeed = 14.0f;
		fCrashed = false;
		fCrashTime = 0;
		fShield = 3;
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
			if (fUfos[i].z < 20.0f) fUfos.erase(fUfos.begin() + i); else i++;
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
		fNextSqueezeU = 420.0f + Random() * 200.0f;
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
		fSinceStart += dt;

		if (!fCrashed) {
			// steering: the ship follows the keys with some weight to it
			const float accel = 8.0f;
			fVx += ((fRight ? 1.0f : 0.0f) - (fLeft ? 1.0f : 0.0f)) * accel * dt;
			fVy += ((fDown ? 1.0f : 0.0f) - (fUp ? 1.0f : 0.0f)) * accel * dt * 0.8f;
			const float drag = expf(-3.2f * dt);
			fVx *= drag;
			fVy *= drag;
			fVx = Clamp(fVx, -3.2f, 3.2f);
			fVy = Clamp(fVy, -2.4f, 2.4f);
			const float limitY = IsOpen(fTravelled) ? 2.0f : 3.0f;
			fShipX = Clamp(fShipX + fVx * dt, -3.4f, 3.4f);
			fShipY = Clamp(fShipY + fVy * dt, -limitY, limitY);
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
			const float dx = fShipX - CenterX(fTravelled), dy = fShipY - CenterY(fTravelled);
			if (!fCrashed && fGrace <= 0 && !IsOpen(fTravelled) && sqrtf(dx * dx + dy * dy) > RadiusAt(fTravelled) - kShipHalf * 0.4f) {
				fCrashed = true;
				fCrashTime = 0;
				fSpeed = 0;
			}
			MoveEnemies(dt);
			Shoot(dt);
		} else {
			fCrashTime += dt;
			if (fCrashTime > 0.8f)
				SetPointer(true);
		}
		MoveBolts(dt);
		for (size_t i = 0; i < fNovas.size();) {
			fNovas[i].t += dt;
			if (fNovas[i].t > 3.2f) fNovas.erase(fNovas.begin() + i); else i++;
		}
		fOpenness += ((IsOpen(fTravelled + 8.0f) ? 1.0f : 0.0f) - fOpenness) * std::min(1.0f, dt * 0.9f);
		if (fBannerTime > 0) fBannerTime -= dt;
		for (int i = 0; i < 90; i++) {
			Star& star = fStars[i];
			star.dist += dt * (0.18f + fSpeed * 0.012f) * (0.25f + star.dist * 1.6f);
			if (star.dist > 1.15f) { star.dist = 0.02f + Random() * 0.1f; star.angle = Random() * 6.28318f; }
		}
		for (size_t i = 0; i < fBooms.size();) {
			fBooms[i].t += dt;
			fBooms[i].z -= fSpeed * dt;
			if (fBooms[i].t > 0.8f) fBooms.erase(fBooms.begin() + i); else i++;
		}
		if (fHurt > 0) fHurt -= dt;
		Render();
	}

	void MoveWalls(float travelled)
	{
		fNextWall -= travelled;
		if (fNextWall <= 0 && (IsOpen(fTravelled + kFarPlane) || RadiusAt(fTravelled + kFarPlane) < kTubeBase - 0.02f)) {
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
		while (!fWalls.empty() && fWalls.front().z < -kCameraBack + 0.2f)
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
				if (ahead > fNextOpenU && !IsOpen(ahead) && RadiusAt(ahead) >= kTubeBase - 0.01f
					&& RadiusAt(ahead + 25.0f) >= kTubeBase - 0.01f) {
					OpenSpan span = { ahead + 20.0f, 1e9f };
					fOpenSpans.push_back(span);
					fState = 1;
				}
				break;
			case 1:
				if (fTravelled >= fOpenSpans.back().from) {
					fState = 2;
					fOpenTime = 0;
					fNextWave = 0;
					fNextNova = 0.5f;
					Say("The tube opens: open space");
				}
				break;
			case 2: {
				fOpenTime += dt;
				fNextWave -= dt;
				if (fNextWave <= 0 && fUfos.size() < 5 && fOpenTime < 52.0f) {
					Ufo ufo;
					ufo.z = kFarPlane * 0.9f;
					ufo.ox = (Random() * 2 - 1) * 3.0f;
					ufo.oy = (Random() * 2 - 1) * 1.8f;
					ufo.phase = Random() * 6.28f;
					ufo.fireWait = 3.0f + Random() * 2.0f;
					ufo.flash = 0;
					ufo.hp = 3;
					ufo.hold = 18.0f + Random() * 22.0f;
					ufo.size = 2.0f;
					fUfos.push_back(ufo);
					fNextWave = 2.5f + Random() * 2.0f;
				}
				if (fOpenTime >= 60.0f) {
					fState = 3;
					fFleeTime = 0;
					Say("The UFOs are leaving");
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
					gate.gapR = 1.45f;
					gate.judged = false;
					gate.gate = true;
					fWalls.push_back(gate);
					fNextWall = 45.0f;
					fNextUfo = 10.0f;
					fState = 4;
					Say("A new tube: fly into it");
				}
				break;
			case 4:
				if (fTravelled > fOpenSpans.back().to + 5.0f) {
					fNextOpenU = fOpenSpans.back().to + 1800.0f + Random() * 1200.0f;
					fNextSqueezeU = std::max(fNextSqueezeU, fOpenSpans.back().to + 260.0f);
					fState = 0;
				}
				break;
		}
		if (fState == 2 || fState == 3) {
			fNextNova -= dt;
			if (fNextNova <= 0) {
				Nova nova = { (Random() * 2 - 1) * 34.0f, (Random() * 2 - 1) * 17.0f, 60.0f + Random() * 25.0f, 0, 9.0f + Random() * 8.0f };
				fNovas.push_back(nova);
				fNextNova = 1.5f + Random() * 3.0f;
			}
		}
		while (fOpenSpans.size() > 1 && fOpenSpans.front().to < fTravelled - 20.0f)
			fOpenSpans.erase(fOpenSpans.begin());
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
		if (ahead + 40.0f > fNextSqueezeU) {
			Squeeze sq = { fNextSqueezeU, fNextSqueezeU + 26.0f };
			fSqueezes.push_back(sq);
			fNextSqueezeU += 420.0f + Random() * 380.0f;
		}
		while (!fSqueezes.empty() && fSqueezes.front().to + 20.0f < fTravelled)
			fSqueezes.erase(fSqueezes.begin());
		if (fScore >= 3 && fState == 0 && ahead > fNextSpikeU && RadiusAt(ahead) >= kTubeBase - 0.02f && fNextWall > 4.0f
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
			if (spike.z < -kCameraBack + 0.3f)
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
			Bolt a = { fShipX - 0.12f, fShipY, 0.3f };
			Bolt b = { fShipX + 0.12f, fShipY, 0.3f };
			fBolts.push_back(a);
			fBolts.push_back(b);
			fFireWait = 0.16f;
		}
	}

	void MoveBolts(float dt)
	{
		for (size_t i = 0; i < fBolts.size();) {
			Bolt& bolt = fBolts[i];
			const float before = bolt.z;
			bolt.z += 70.0f * dt;
			bool gone = bolt.z > kFarPlane;
			// a wall stops the bolt, unless it goes through the hole
			for (size_t w = 0; w < fWalls.size() && !gone; w++) {
				const Wall& wall = fWalls[w];
				if (before <= wall.z && bolt.z >= wall.z) {
					const float hx = CenterX(fTravelled + wall.z) + wall.gapX, hy = CenterY(fTravelled + wall.z) + wall.gapY;
					if (hypotf(bolt.x - hx, bolt.y - hy) > wall.gapR) {
						Boom boom = { bolt.x, bolt.y, wall.z, 0.45f, 0.35f };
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
			// a UFO is hit
			for (size_t k = 0; k < fUfos.size() && !gone; k++) {
				Ufo& ufo = fUfos[k];
				float ux, uy;
				UfoPlace(ufo, ux, uy);
				if (before <= ufo.z + 0.8f && bolt.z >= ufo.z - 0.8f && fState != 3 && hypotf(bolt.x - ux, bolt.y - uy) < 0.7f * ufo.size) {
					gone = true;
					ufo.hp--;
					ufo.flash = 0.15f;
					if (ufo.hp <= 0) {
						fScore += 5;
						Boom boom = { ux, uy, ufo.z, 0.0f, 1.0f };
						fBooms.push_back(boom);
						fUfos.erase(fUfos.begin() + k);
					} else {
						Boom boom = { ux, uy, ufo.z, 0.5f, 0.4f };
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
		float ox = ufo.ox + sinf(ufo.phase * 0.9f) * 0.35f, oy = ufo.oy + sinf(ufo.phase * 1.3f + 1.0f) * 0.25f;
		const float reach = RadiusAt(fTravelled + ufo.z) - 0.5f, length = hypotf(ox, oy);
		if (length > reach) {
			ox *= reach / length;
			oy *= reach / length;
		}
		x = CenterX(fTravelled + ufo.z) + ox;
		y = CenterY(fTravelled + ufo.z) + oy;
	}

	void Hurt()
	{
		if (fGrace > 0)
			return;
		fShield--;
		fHurt = 0.4f;
		if (fShield <= 0 && !fCrashed) {
			fCrashed = true;
			fCrashTime = 0;
			fSpeed = 0;
		}
	}

	// The UFOs come in, hold a place ahead of the ship and fire plasma at it.
	void MoveEnemies(float dt)
	{
		fNextUfo -= dt;
		const size_t most = fScore >= 18 ? 2 : 1;
		if (fScore >= 2 && fNextUfo <= 0 && fUfos.size() < most && (fState == 0 || fState == 1 || fState == 4)) {
			Ufo ufo;
			ufo.z = kFarPlane * 0.85f;
			ufo.ox = (Random() * 2 - 1) * 0.6f;
			ufo.oy = (Random() * 2 - 1) * 0.4f;
			ufo.phase = Random() * 6.28f;
			ufo.fireWait = 2.5f;
			ufo.flash = 0;
			ufo.hp = 3;
			ufo.hold = 16.0f;
			ufo.size = 1.0f;
			fUfos.push_back(ufo);
			fNextUfo = 6.0f + Random() * 6.0f;
		}
		for (size_t i = 0; i < fUfos.size(); i++) {
			Ufo& ufo = fUfos[i];
			ufo.phase += dt;
			if (ufo.flash > 0)
				ufo.flash -= dt;
			const float hold = ufo.hold;
			if (fState == 3) {
				// off into infinity
				ufo.z += (25.0f + fFleeTime * 45.0f) * dt;
				continue;
			}
			if (ufo.z > hold)
				ufo.z -= std::max(8.0f, fSpeed - 6.0f) * dt;
			else
				ufo.z += (hold - ufo.z) * std::min(1.0f, dt * 2.0f);
			ufo.fireWait -= dt;
			if (ufo.fireWait <= 0 && ufo.z < (fState == 2 ? 60.0f : 32.0f)) {
				float x, y;
				UfoPlace(ufo, x, y);
				const float t = std::max(0.2f, ufo.z / (fSpeed + 22.0f));
				const float tx = fShipX + fVx * t * 0.5f, ty = fShipY + fVy * t * 0.5f;
				Shot shot = { x, y, ufo.z, (tx - x) / t, (ty - y) / t };
				fShots.push_back(shot);
				ufo.fireWait = std::max(0.9f, 2.2f - fScore * 0.02f) + Random() * 0.8f + (fState == 2 ? 1.2f : 0.0f);
			}
		}
		for (size_t i = 0; i < fUfos.size();) {
			if (fUfos[i].z > 260.0f) fUfos.erase(fUfos.begin() + i); else i++;
		}
		for (size_t i = 0; i < fShots.size();) {
			Shot& shot = fShots[i];
			shot.z -= (fSpeed + 22.0f) * dt;
			shot.x += shot.vx * dt;
			shot.y += shot.vy * dt;
			bool gone = false;
			if (shot.z <= 0) {
				gone = true;
				if (hypotf(shot.x - fShipX, shot.y - fShipY) < 0.3f)
					Hurt();
			}
			if (gone)
				fShots.erase(fShots.begin() + i);
			else
				i++;
		}
	}

	// ---- seeing it ----
	// Where a point of the world is on the screen (false: behind the camera).
	bool Project(float x, float y, float z, float& sx, float& sy) const
	{
		const float depth = z + kCameraBack;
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
		const float depth = std::max(z1, z2) + kCameraBack;
		const float fade = Clamp(1.0f - depth / (kFarPlane + kCameraBack), 0.0f, 1.0f);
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

	void Render()
	{
		if (fFrame == NULL || fDrawer == NULL || !fFrame->Lock())
			return;
		fDrawer->SetDrawingMode(B_OP_COPY);
		if (fBackdrop != NULL) {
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
		DrawSpikes();
		Flush(fThick, 2.6f);
		DrawUfos();
		DrawBolts();
		DrawBooms();
		Flush(fThin, 3.0f);
		DrawShip();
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
		const float first = -fScroll;
		float lastX[kRingSides], lastY[kRingSides];
		bool have = false;
		for (float z = first; z < kFarPlane; z += 2.0f) {
			if (z < -2.5f)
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
		if (r > fWidth * 1.6f)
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
	}

	// Open space: stars rushing past, and supernovas far off.
	void DrawSpace()
	{
		if (fOpenness < 0.02f && fNovas.empty())
			return;
		fDrawer->SetPenSize(1.6f);
		const float reach = fWidth * 0.62f;
		for (int i = 0; i < 90; i++) {
			const Star& star = fStars[i];
			const float d1 = star.dist, d2 = star.dist + 0.012f + star.dist * 0.07f;
			const float c = cosf(star.angle), sn = sinf(star.angle);
			fDrawer->SetHighColor(255, 255, 255, (uint8)(200 * fOpenness * Clamp(star.dist * 3.0f, 0.0f, 1.0f)));
			fDrawer->StrokeLine(BPoint(fCenterX + c * d1 * reach, fCenterY + sn * d1 * reach * 0.8f),
				BPoint(fCenterX + c * d2 * reach, fCenterY + sn * d2 * reach * 0.8f));
		}
		for (size_t i = 0; i < fNovas.size(); i++) {
			const Nova& nova = fNovas[i];
			float sx, sy;
			if (!Project(nova.x, nova.y, nova.z, sx, sy))
				continue;
			const float scale = fFocal / (nova.z + kCameraBack);
			const float r = nova.size * scale * (1.0f - expf(-nova.t * 2.5f));
			const float a = 255.0f * Clamp(1.0f - (nova.t - 0.3f) / 2.9f, 0.0f, 1.0f);
			fDrawer->SetHighColor(255, 150, 70, (uint8)(a * 0.22f));
			fDrawer->FillEllipse(BPoint(sx, sy), r * 2.4f, r * 2.4f);
			fDrawer->SetHighColor(255, 215, 150, (uint8)(a * 0.45f));
			fDrawer->FillEllipse(BPoint(sx, sy), r * 1.2f, r * 1.2f);
			if (nova.t < 1.4f) {
				fDrawer->SetHighColor(255, 255, 255, (uint8)(a * 0.95f));
				fDrawer->FillEllipse(BPoint(sx, sy), r * 0.5f, r * 0.5f);
			}
			fDrawer->SetHighColor(160, 205, 255, (uint8)(a * 0.7f));
			fDrawer->SetPenSize(3.0f);
			fDrawer->StrokeEllipse(BPoint(sx, sy), r * 1.9f, r * 1.9f);
			fDrawer->SetPenSize(1.5f);
			fDrawer->StrokeLine(BPoint(sx - r * 3.2f, sy), BPoint(sx + r * 3.2f, sy));
			fDrawer->StrokeLine(BPoint(sx, sy - r * 3.2f), BPoint(sx, sy + r * 3.2f));
		}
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
		if (wall.z < -kCameraBack + 0.4f)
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

	void DrawUfos()
	{
		for (size_t i = 0; i < fUfos.size(); i++) {
			const Ufo& ufo = fUfos[i];
			float x, y, sx, sy;
			UfoPlace(ufo, x, y);
			if (!Project(x, y, ufo.z, sx, sy))
				continue;
			const float r = fFocal / (ufo.z + kCameraBack) * 0.6f * ufo.size;
			const bool white = ufo.flash > 0;
			rgb_color glow = { 120, 255, 170, 60 };
			fDrawer->SetHighColor(glow);
			fDrawer->FillEllipse(BPoint(sx, sy + r * 0.2f), r * 1.25f, r * 0.55f);
			fDrawer->SetDrawingMode(B_OP_COPY);
			rgb_color under = white ? make_color(255, 255, 255) : make_color(70, 76, 92);
			rgb_color body = white ? make_color(255, 255, 255) : make_color(150, 158, 175);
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
		for (size_t i = 0; i < fShots.size(); i++) {
			float sx, sy;
			if (!Project(fShots[i].x, fShots[i].y, fShots[i].z, sx, sy))
				continue;
			const float r = fFocal / (fShots[i].z + kCameraBack) * 0.09f;
			fDrawer->SetHighColor(80, 255, 120, 90);
			fDrawer->FillEllipse(BPoint(sx, sy), r * 2.4f, r * 2.4f);
			fDrawer->SetHighColor(200, 255, 210, 255);
			fDrawer->FillEllipse(BPoint(sx, sy), r, r);
		}
	}

	void DrawBooms()
	{
		for (size_t i = 0; i < fBooms.size(); i++) {
			const Boom& boom = fBooms[i];
			float sx, sy;
			if (!Project(boom.x, boom.y, boom.z, sx, sy))
				continue;
			const float scale = fFocal / (boom.z + kCameraBack) * 0.5f * boom.size;
			for (int ring = 0; ring < 3; ring++) {
				const float t = boom.t * 1.6f - ring * 0.18f;
				if (t <= 0 || t > 1.2f)
					continue;
				rgb_color color = { 255, (uint8)(200 - ring * 50), 70, (uint8)(230 * (1.2f - t) / 1.2f) };
				fDrawer->SetHighColor(color);
				fDrawer->SetPenSize(3.0f);
				fDrawer->StrokeEllipse(BPoint(sx, sy), scale * (0.2f + t), scale * (0.2f + t));
			}
		}
	}

	void DrawBolts()
	{
		fDrawer->SetPenSize(3.0f);
		const rgb_color red = { 255, 80, 120, 255 };
		for (size_t i = 0; i < fBolts.size(); i++)
			Line(fBolts[i].x, fBolts[i].y, fBolts[i].z, fBolts[i].x, fBolts[i].y, fBolts[i].z + 2.0f, red);
	}

	void DrawShip()
	{
		float sx, sy;
		if (!Project(fShipX, fShipY, 0, sx, sy))
			return;
		if (fCrashed) {
			// the explosion: rings that swell and fade
			for (int ring = 0; ring < 3; ring++) {
				const float t = fCrashTime * 1.4f - ring * 0.18f;
				if (t <= 0 || t > 1.2f)
					continue;
				rgb_color color = { 255, (uint8)(190 - ring * 50), 60, (uint8)(220 * (1.2f - t) / 1.2f) };
				fDrawer->SetHighColor(color);
				fDrawer->SetPenSize(5.0f);
				const float radius = 20 + t * 170;
				fDrawer->StrokeEllipse(BPoint(sx, sy), radius, radius);
			}
			return;
		}
		// seen from behind and above: smaller, a little flattened (it leans away from us), its nose toward the far end of the tube,
		// with the fire of its engines and streaks that rush back past it
		const float size = fWidth * 0.059f;
				const float cx = fWidth / 2, cy = fHeight / 2;
		float dirx = sx - cx, diry = sy - cy;
		const float length = sqrtf(dirx * dirx + diry * diry);
		if (length > 1) { dirx /= length; diry /= length; } else { dirx = 0; diry = 1; }
		const float rush = fmodf(fSinceStart * 2.2f, 1.0f);
		fDrawer->SetDrawingMode(B_OP_ALPHA);
		fDrawer->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		for (int i = 0; i < 7; i++) {
			const float spread = (i - 3) * size * 0.11f;
			const float t0 = fmodf(rush + i * 0.143f, 1.0f);
			const float x0 = sx + spread + dirx * size * (0.35f + t0 * 1.1f), y0 = sy + size * 0.25f + diry * size * (0.35f + t0 * 1.1f);
			const float x1 = x0 + dirx * size * 0.35f, y1 = y0 + diry * size * 0.35f;
			rgb_color color = { 150, 230, 255, (uint8)(190 * (1.0f - t0)) };
			fDrawer->SetHighColor(color);
			fDrawer->SetPenSize(2.0f);
			fDrawer->StrokeLine(BPoint(x0, y0), BPoint(x1, y1));
		}
		// the ship itself, drawn from behind: a delta wing with two engines, a canopy and two tail fins, rolling into the turns
		const float roll = Clamp(fVx / 2.4f, -1.0f, 1.0f) * 0.55f;
		const float cr = cosf(roll), sr = sinf(roll), u = size * 0.5f;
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
		#undef POLY
		#undef PT
		if (fHurt > 0) {
			fDrawer->SetDrawingMode(B_OP_ALPHA);
			fDrawer->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
			fDrawer->SetHighColor(255, 70, 50, (uint8)(220 * Clamp(fHurt / 0.4f, 0.0f, 1.0f)));
			fDrawer->SetPenSize(6.0f);
			fDrawer->StrokeEllipse(BPoint(sx, sy), size * 0.8f, size * 0.8f);
		}
		// their fire, over them
		fDrawer->SetDrawingMode(B_OP_ALPHA);
		fDrawer->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		for (int side = -1; side <= 1; side += 2) {
			const float lx = side * 0.18f, ly = 0.50f;
			const float fx = sx + (lx * cr - ly * sr) * u, fy = sy + (lx * sr + ly * cr) * u;
			rgb_color outer = { 255, 150, 40, 150 }, inner = { 255, 245, 200, 240 };
			const float flick = 1.0f + 0.35f * sinf(fSinceStart * 40 + side);
			fDrawer->SetHighColor(outer);
			fDrawer->FillEllipse(BPoint(fx, fy), size * 0.13f, size * 0.10f * flick);
			fDrawer->SetHighColor(inner);
			fDrawer->FillEllipse(BPoint(fx, fy), size * 0.065f, size * 0.05f);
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
		for (int pip = 0; pip < 3; pip++) {
			fDrawer->SetHighColor(pip < fShield ? make_color(90, 220, 255, 230) : make_color(90, 90, 110, 120));
			fDrawer->FillRoundRect(BRect(30 + pip * 30, 92, 54 + pip * 30, 102), 3, 3);
		}
		fDrawer->SetHighColor(255, 255, 255, 230);
		if (fBannerTime > 0 && fBanner[0] != 0) {
			font.SetSize(30);
			fDrawer->SetFont(&font);
			fDrawer->SetHighColor(255, 255, 255, (uint8)(240 * Clamp(fBannerTime / 1.2f, 0.0f, 1.0f)));
			fDrawer->DrawString(fBanner, BPoint(fCenterX - font.StringWidth(fBanner) / 2, 110));
			font.SetSize(15);
			fDrawer->SetFont(&font);
		}
		if (fSinceStart < 8.0f) {
			fDrawer->SetHighColor(255, 255, 255, (uint8)(220 * Clamp(1.0f - (fSinceStart - 5.0f) / 3.0f, 0.0f, 1.0f)));
			fDrawer->DrawString("Follow the tube with the arrow keys   Left button or Space fires   Right button brakes   Esc quits", BPoint(30, fHeight - 40));
		}
		if (fCrashed && fCrashTime > 0.8f) {
			font.SetSize(44);
			fDrawer->SetFont(&font);
			fDrawer->SetHighColor(255, 255, 255, 240);
			const char* over = "Crashed";
			fDrawer->DrawString(over, BPoint(fCenterX - font.StringWidth(over) / 2, fCenterY - 20));
			font.SetSize(20);
			fDrawer->SetFont(&font);
			snprintf(text, sizeof(text), "Score %d", (int)fScore);
			fDrawer->DrawString(text, BPoint(fCenterX - font.StringWidth(text) / 2, fCenterY + 20));
			DrawButton(ResumeButton(), "Resume from here  (Enter)", fMouseOverResume);
			DrawButton(RestartButton(), "Start over  (R)", fMouseOverRestart);
		}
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
	Star fStars[90];
	int fState;                 // 0 tube, 1 open space planned, 2 open space, 3 the UFOs leave, 4 the new tube is there
	float fOpenTime, fFleeTime, fNextOpenU, fNextNova, fNextWave, fOpenness, fBannerTime;
	char fBanner[96];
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
		BWindow(frame, "Desktop Space Game", B_NO_BORDER_WINDOW_LOOK, B_MODAL_ALL_WINDOW_FEEL,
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
				Dim(levels[i], 0.55f + 0.45f * 0.75f * i / (kLevels - 1));
			levels[0] = shot;
			Dim(shot, 0.55f);
		}
		fWindow = new GameWindow(screen.Frame(), shot, levels);
		fWindow->Show();
		HideCursor();
	}

	virtual bool QuitRequested()
	{
		ShowCursor();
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
