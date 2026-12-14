// "Wallpaper Distort", a kind of animation for the Desktop (see SnakeAnimation.h): now and then a patch of the wallpaper is
// copied, and shown over the wallpaper it came from while it wobbles, ripples, melts or drips, then settles back and is gone,
// so that the picture seems to come alive. The copy is a bitmap of the pixels as the Desktop shows them (a picture of a
// wallpaper cannot be kept as a vector icon); it is warped again for each frame, with soft edges that blend into the
// wallpaper, and drawn before the doodles and the icons, so that these stay on top.
//
// The owner asks WantsSnapshot() for the patch it needs next, fetches those pixels of the wallpaper, and gives them to Give().
// (Built with gcc 2 on 32-bit Haiku: no C++11.)
#ifndef SNAKE_DISTORT_H
#define SNAKE_DISTORT_H

#include <Bitmap.h>
#include <OS.h>
#include <Rect.h>
#include <Region.h>
#include <View.h>

#include <math.h>
#include <stdlib.h>
#include <string.h>

namespace BPrivate {

class SnakeDistort {
public:
	enum { kWobble = 1, kRipple = 2, kMelt = 4, kDrip = 8, kKinds = 4, kAllKinds = 15 };
	enum { kMostCount = 6, kMostEffects = 14, kMostPixels = 420000, kBudget = 260000 };

	SnakeDistort()
		:
		fKinds(0),
		fCount(1),
		fSize(30),
		fSpeed(100),
		fStrength(60),
		fNextStart(0),
		fSlow(0),
		fQuality(0),
		fStart(0),
		fPressWanted(false),
		fPressAt(0, 0),
		fWarpAverage(0),
		fWarpChanged(0),
		fPending(-1),
		fAsked(0),
		fBounds()
	{
		for (int i = 0; i < kMostEffects; i++)
			Reset(fEffects[i]);
	}

	~SnakeDistort()
	{
		for (int i = 0; i < kMostEffects; i++)
			Free(fEffects[i]);
	}

	// the choices: the kinds there may be (the bits above, 0: none), how many at once, how large (percent of the Desktop's
	// width), how fast (percent) and how strong (percent)
	// start: 0, the patches begin by themselves now and then; 1, 2 or 3, one begins only when the left, the right or either
	// button is pressed (Press()), at the pointer
	void Configure(int32 kinds, int32 count, int32 size, int32 speed, int32 strength, int32 quality, int32 start = 0)
	{
		fStart = Clamp(start, 0, 3);
		if (fStart == 0)
			fPressWanted = false;
		fQuality = Clamp(quality, 0, 3);
		fKinds = kinds & kAllKinds;
		fCount = Clamp(count, 1, kMostCount);
		fSize = Clamp(size, 10, 70);
		fSpeed = Clamp(speed, 25, 300);
		fStrength = Clamp(strength, 10, 100);
	}

	// whether there is anything to do or to draw
	bool Active() const
	{
		// (started by a press: the frames come only while a patch is going, or one is wanted)
		if (fKinds != 0 && (fStart == 0 || fPressWanted))
			return true;
		for (int i = 0; i < kMostEffects; i++) {
			if (fEffects[i].used)
				return true;
		}
		return false;
	}

	// the next frame; the places that changed are added to `changed`. Patches that ended are removed (and their places are
	// in `changed`), and a new one is begun now and then: it waits for its pixels (WantsSnapshot()).
	void Tick(BRect bounds, float passed, int32 workspace, BRegion& changed)
	{
		if (bounds != fBounds) {
			// (another size of Desktop: nothing of what was copied fits)
			for (int i = 0; i < kMostEffects; i++)
				Drop(fEffects[i], changed);
			fPending = -1;
			fBounds = bounds;
		}
		const bigtime_t now = system_time();
		if (fPending >= 0 && now - fAsked > 1500000)
			Drop(fEffects[fPending], changed), fPending = -1;
		// (the work is kept in bounds however much is asked for: the warping is done at a lower resolution, and drawn
		// larger, when the patches together have many pixels, or when the frames take too long)
		float total = 0;
		for (int i = 0; i < kMostEffects; i++) {
			if (fEffects[i].ready)
				total += fEffects[i].area.Width() * fEffects[i].area.Height();
		}
		int divisor = 1;
		while (divisor < 5 && total / (divisor * divisor) > kBudget)
			divisor++;
		// (the quality: 0, as the work allows; high, always whole; medium and low, never finer than 2 and 3)
		if (fQuality == 0)
			divisor = divisor + fSlow > 5 ? 5 : divisor + fSlow;
		else if (fQuality == 1)
			divisor = 1;
		else if (divisor < fQuality)
			divisor = fQuality;
		const bigtime_t before = system_time();
		int warped = 0;
		int used = 0;
		for (int i = 0; i < kMostEffects; i++) {
			Effect& effect = fEffects[i];
			if (!effect.used)
				continue;
			used++;
			if (!effect.ready)
				continue;
			effect.age += passed * fSpeed / 100.0f;
			if (effect.workspace != workspace || effect.age >= effect.life || fKinds == 0
				|| (fKinds & effect.kind) == 0) {
				// (another workspace, or it is no longer wanted: gone at once; else it has settled, and it is gone)
				Drop(effect, changed);
				used--;
				continue;
			}
			Warp(effect, divisor);
			warped++;
			changed.Include(effect.area);
		}
		if (warped > 0) {
			fWarpAverage = fWarpAverage * 0.8f + (system_time() - before) * 0.2f;
			if (now - fWarpChanged > 2000000) {
				if (fWarpAverage > 16000 && fSlow < 3) {
					fSlow++;
					fWarpChanged = now;
				} else if (fWarpAverage < 4500 && fSlow > 0) {
					fSlow--;
					fWarpChanged = now;
				}
			}
		}
		// (the next patch begins while the others are still going, so that it is one motion: as one fades out, another is
		// already coming in)
		if (fKinds != 0 && fStart != 0) {
			// (a press: a patch begins where the pointer is, at once, as many as are pressed for)
			if (!fPressWanted || fPending >= 0 || used >= kMostEffects)
				return;
			fPressWanted = false;
			for (int i = 0; i < kMostEffects; i++) {
				if (fEffects[i].used)
					continue;
				if (Begin(fEffects[i], bounds, workspace, &fPressAt)) {
					fPending = i;
					fAsked = now;
				}
				break;
			}
			return;
		}
		if (fKinds == 0 || fPending >= 0 || used >= kMostEffects || now < fNextStart)
			return;
		for (int i = 0; i < kMostEffects; i++) {
			if (fEffects[i].used)
				continue;
			if (Begin(fEffects[i], bounds, workspace)) {
				fPending = i;
				fAsked = now;
			}
			break;
		}
		fNextStart = now + (bigtime_t)(9000000.0f / fCount * (0.85f + 0.3f * Random()) * 100.0f / fSpeed);
	}

	// the button was pressed at `where` (the Desktop's coordinates): with the patches set to begin at a press, one begins there
	void Press(BPoint where)
	{
		if (fKinds == 0 || fStart == 0)
			return;
		fPressAt = where;
		fPressWanted = true;
	}

	// the patch that waits for its pixels, if there is one
	bool WantsSnapshot(BRect* area) const
	{
		if (fPending < 0)
			return false;
		*area = fEffects[fPending].area;
		return true;
	}

	// the pixels of that patch (B_RGB32 or B_RGBA32; taken over); NULL: there are none, and the patch is given up
	void Give(BBitmap* pixels)
	{
		if (fPending < 0) {
			delete pixels;
			return;
		}
		Effect& effect = fEffects[fPending];
		fPending = -1;
		if (pixels == NULL || !pixels->IsValid() || (pixels->ColorSpace() != B_RGB32 && pixels->ColorSpace() != B_RGBA32)
			|| pixels->Bounds().IntegerWidth() < 31 || pixels->Bounds().IntegerHeight() < 31) {
			delete pixels;
			Free(effect);
			Reset(effect);
			return;
		}
		effect.source = pixels;
		const int32 width = pixels->Bounds().IntegerWidth() + 1, height = pixels->Bounds().IntegerHeight() + 1;
		effect.area.right = effect.area.left + width - 1;
		effect.area.bottom = effect.area.top + height - 1;
		effect.ready = true;
		effect.age = 0;
	}

	// over the wallpaper
	void Draw(BView* view, BRect update)
	{
		bool any = false;
		for (int i = 0; i < kMostEffects && !any; i++)
			any = fEffects[i].ready && fEffects[i].shown != NULL && update.Intersects(fEffects[i].area);
		if (!any)
			return;
		view->PushState();
		view->SetDrawingMode(B_OP_ALPHA);
		view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		for (int i = 0; i < kMostEffects; i++) {
			const Effect& effect = fEffects[i];
			if (effect.ready && effect.shown != NULL && effect.age > 0 && update.Intersects(effect.area))
				view->DrawBitmap(effect.shown, effect.shown->Bounds(), effect.area);
		}
		view->PopState();
	}

	// everything is given up (another scene, or the wallpaper was changed)
	void Clear(BRegion& changed)
	{
		for (int i = 0; i < kMostEffects; i++)
			Drop(fEffects[i], changed);
		fPending = -1;
	}

private:
	struct Effect {
		bool used;
		bool ready;			// its pixels are there
		int32 kind;
		BRect area;
		int32 workspace;
		BBitmap* source;
		BBitmap* shown;
		float age;			// in seconds of its own time, which runs as fast as the speed says
		float life;
		float phase[4];		// what makes it unlike another
		float drips[5][3];	// where (0 to 1), how wide (in pixels) and how long (0 to 1) each drips
		float center[2];	// of a ripple (0 to 1)
		int divisor;		// the size its picture is made at: 1 of every this many pixels
		uint8* mask;		// how opaque each pixel of the picture is: the patch is a soft oval, not a rectangle
	};

	static int32 Clamp(int32 value, int32 least, int32 most)
	{
		return value < least ? least : value > most ? most : value;
	}

	static float Random()
	{
		return rand() / (float)RAND_MAX;
	}

	static void Reset(Effect& effect)
	{
		memset(&effect, 0, sizeof(effect));
	}

	static void Free(Effect& effect)
	{
		delete effect.source;
		delete effect.shown;
		free(effect.mask);
		effect.source = NULL;
		effect.shown = NULL;
		effect.mask = NULL;
	}

	static void Drop(Effect& effect, BRegion& changed)
	{
		if (!effect.used)
			return;
		if (effect.ready)
			changed.Include(effect.area);
		Free(effect);
		Reset(effect);
	}

	// a new patch somewhere on the Desktop, of a kind chosen among those allowed
	bool Begin(Effect& effect, BRect bounds, int32 workspace, const BPoint* at = NULL)
	{
		int32 choices[kKinds];
		int count = 0;
		for (int i = 0; i < kKinds; i++) {
			if ((fKinds & (1 << i)) != 0)
				choices[count++] = 1 << i;
		}
		if (count == 0)
			return false;
		Reset(effect);
		effect.used = true;
		effect.kind = choices[(int)(Random() * count) % count];
		float width = floorf((bounds.Width() + 1) * fSize / 100.0f), height = floorf(width * 0.72f);
		if (effect.kind == kMelt || effect.kind == kDrip)
			height = floorf(width * 0.9f);
		const float pixels = width * height;
		if (pixels > kMostPixels) {
			const float shrink = sqrtf(kMostPixels / pixels);
			width = floorf(width * shrink);
			height = floorf(height * shrink);
		}
		width = floorf(min_c(width, bounds.Width() + 1));
		height = floorf(min_c(height, bounds.Height() + 1));
		if (width < 64 || height < 64) {
			Reset(effect);
			return false;
		}
		float left = floorf(bounds.left + (bounds.Width() + 1 - width) * Random());
		float top = floorf(bounds.top + (bounds.Height() + 1 - height) * Random());
		if (at != NULL) {
			// (at a press: the patch is centred on the pointer, as far as the Desktop allows)
			left = floorf(max_c(bounds.left, min_c(at->x - width / 2, bounds.right + 1 - width)));
			top = floorf(max_c(bounds.top, min_c(at->y - height / 2, bounds.bottom + 1 - height)));
		}
		effect.area.Set(left, top, left + width - 1, top + height - 1);
		effect.workspace = workspace;
		effect.life = 8.0f + 2.0f * Random();
		for (int i = 0; i < 4; i++)
			effect.phase[i] = Random() * 6.2832f;
		effect.center[0] = 0.3f + 0.4f * Random();
		effect.center[1] = 0.3f + 0.4f * Random();
		if (at != NULL) {
			// (a ripple spreads from the point that was pressed)
			effect.center[0] = max_c(0.1f, min_c((at->x - left) / width, 0.9f));
			effect.center[1] = max_c(0.1f, min_c((at->y - top) / height, 0.9f));
		}
		for (int i = 0; i < 5; i++) {
			effect.drips[i][0] = 0.08f + 0.84f * ((i + Random() * 0.8f) / 5.0f);
			effect.drips[i][1] = width * (0.02f + 0.05f * Random());
			effect.drips[i][2] = 0.35f + 0.65f * Random();
		}
		return true;
	}

	static float Smooth(float t)
	{
		t = t < 0 ? 0 : t > 1 ? 1 : t;
		return t * t * (3 - 2 * t);
	}

	// the patch as it looks now: each pixel of it comes from another place of the copy, and the edges melt into the wallpaper
	void Warp(Effect& effect, int divisor)
	{
		const BBitmap* source = effect.source;
		const int width = source->Bounds().IntegerWidth() + 1, height = source->Bounds().IntegerHeight() + 1;
		if (effect.shown == NULL || effect.divisor != divisor) {
			delete effect.shown;
			free(effect.mask);
			effect.mask = NULL;
			effect.shown = new BBitmap(BRect(0, 0, (width + divisor - 1) / divisor - 1, (height + divisor - 1) / divisor - 1),
				B_RGBA32);
			effect.divisor = divisor;
			if (!effect.shown->IsValid()) {
				delete effect.shown;
				effect.shown = NULL;
				return;
			}
			// The edge is a soft oval (a little squarer than an ellipse), so that the patch looks round and melts into the
			// wallpaper all the way round: opaque inside, and fading towards the oval's rim.
			const int maskWidth = effect.shown->Bounds().IntegerWidth() + 1, maskHeight = effect.shown->Bounds().IntegerHeight() + 1;
			effect.mask = (uint8*)malloc((size_t)maskWidth * maskHeight);
			if (effect.mask != NULL) {
				for (int my = 0; my < maskHeight; my++) {
					const float ny = fabsf(2.0f * (my * divisor + 0.5f) / height - 1.0f);
					const float py = powf(ny, 2.3f);
					for (int mx = 0; mx < maskWidth; mx++) {
						const float nx = fabsf(2.0f * (mx * divisor + 0.5f) / width - 1.0f);
						const float rim = powf(powf(nx, 2.3f) + py, 1.0f / 2.3f);
						effect.mask[my * maskWidth + mx] = (uint8)(255 * Smooth((1.0f - rim) / 0.34f));
					}
				}
			}
		}
		BBitmap* out = effect.shown;
		const int outWidth = out->Bounds().IntegerWidth() + 1, outHeight = out->Bounds().IntegerHeight() + 1;
		const float t = effect.age / effect.life;
		// (it swells and fades in one sweep, with no rest at the top)
		const float sine = sinf(3.14159f * t);
		const float e = sine * sine;
		const float strength = fStrength / 100.0f * e;
		const float time = effect.age;
		const float scale = width / 400.0f < 0.6f ? 0.6f : width / 400.0f > 2.5f ? 2.5f : width / 400.0f;
		const int feather = (int)(min_c(min_c(width, height) / 5.0f, 40.0f));
		const uint8* bits = (const uint8*)source->Bits();
		const int32 stride = source->BytesPerRow();
		uint8* result = (uint8*)out->Bits();
		const int32 outStride = out->BytesPerRow();

		// what depends on the column alone
		float* shift = (float*)malloc(sizeof(float) * outWidth);
		uint8* edgeX = (uint8*)malloc(outWidth);
		if (shift == NULL || edgeX == NULL) {
			free(shift);
			free(edgeX);
			return;
		}
		for (int ox = 0; ox < outWidth; ox++) {
			const int x = ox * divisor;
			const int from = x < width - 1 - x ? x : width - 1 - x;
			edgeX[ox] = (uint8)(255 * Smooth(from / (float)feather));
			float depth = 0;
			if (effect.kind == kMelt) {
				// broad tongues, that drift
				depth = 0.5f + 0.5f * sinf(x * 0.021f / scale * 2 + effect.phase[0] + time * 0.45f);
				depth = 0.55f * depth + 0.45f * (0.5f + 0.5f * sinf(x * 0.047f / scale * 2 + effect.phase[1] - time * 0.6f));
			} else if (effect.kind == kDrip) {
				// a few narrow drips, each growing in turn
				for (int d = 0; d < 5; d++) {
					const float at = effect.drips[d][0] * width + 5 * scale * sinf(time * 0.8f + d);
					const float far = (x - at) / effect.drips[d][1];
					const float grown = Smooth(e * 1.5f - 0.1f * d) * effect.drips[d][2];
					const float one = expf(-far * far) * grown;
					depth = one > depth ? one : depth;
				}
			}
			shift[ox] = depth;
		}

		for (int oy = 0; oy < outHeight; oy++) {
			const int y = oy * divisor;
			uint8* row = result + oy * outStride;
			const int from = y < height - 1 - y ? y : height - 1 - y;
			const float edgeY = Smooth(from / (float)feather);
			const float u = (y + 0.5f) / height;
			// (what depends on the row alone)
			float rowShift = 0;
			if (effect.kind == kWobble)
				rowShift = 16 * scale * strength * (0.7f * sinf(y * 0.045f / scale + time * 3.1f + effect.phase[0])
					+ 0.3f * sinf(y * 0.11f / scale - time * 2.3f + effect.phase[1]));
			for (int ox = 0; ox < outWidth; ox++) {
				const int x = ox * divisor;
				float sx = x, sy = y;
				switch (effect.kind) {
					case kWobble:
						sx = x - rowShift;
						sy = y - 5 * scale * strength * sinf(x * 0.05f / scale + time * 2.4f + effect.phase[2]);
						break;
					case kRipple:
					{
						const float dx = x - effect.center[0] * width, dy = y - effect.center[1] * height;
						const float r = sqrtf(dx * dx + dy * dy) + 0.001f;
						const float reach = 0.55f * (width < height ? width : height);
						const float pull = 13 * scale * strength * expf(-r / reach)
							* sinf(r * 0.085f / scale - time * 4.2f + effect.phase[3]);
						sx = x - dx / r * pull;
						sy = y - dy / r * pull;
						break;
					}
					case kMelt:
						sy = y - shift[ox] * strength * height * 0.24f * sinf(3.14159f * u);
						sx = x + 4 * scale * strength * sinf(y * 0.04f / scale + time * 1.5f) * sinf(3.14159f * u);
						break;
					case kDrip:
						sy = y - shift[ox] * strength * height * 0.55f * u * sqrtf(u);
						break;
				}
				if (sx < 0)
					sx = 0;
				else if (sx > width - 1.001f)
					sx = width - 1.001f;
				if (sy < 0)
					sy = 0;
				else if (sy > height - 1.001f)
					sy = height - 1.001f;
				const int ix = (int)sx, iy = (int)sy;
				const int fx = (int)((sx - ix) * 256), fy = (int)((sy - iy) * 256);
				const uint8* p = bits + iy * stride + ix * 4;
				const uint8* q = p + stride;
				uint8* pixel = row + ox * 4;
				for (int c = 0; c < 3; c++) {
					const int top = p[c] * (256 - fx) + p[c + 4] * fx;
					const int bottom = q[c] * (256 - fx) + q[c + 4] * fx;
					pixel[c] = (uint8)((top * (256 - fy) + bottom * fy) >> 16);
				}
				pixel[3] = effect.mask != NULL ? effect.mask[oy * outWidth + ox]
					: (uint8)((edgeX[ox] * (int)(edgeY * 255)) / 255);
			}
		}
		free(shift);
		free(edgeX);
	}

	int32 fKinds;
	int32 fCount;
	int32 fSize;
	int32 fSpeed;
	int32 fStrength;
	bigtime_t fNextStart;
	int32 fQuality;
	int32 fStart;			// 0: by themselves, 1, 2 or 3: at a press of the left, the right or either button
	bool fPressWanted;		// a press that has not begun its patch yet
	BPoint fPressAt;
	int fSlow;				// how many steps lower the resolution is for frames taking long
	float fWarpAverage;		// microseconds the frames take
	bigtime_t fWarpChanged;
	int fPending;			// the patch that waits for its pixels, or -1
	bigtime_t fAsked;
	BRect fBounds;
	Effect fEffects[kMostEffects];
};

}	// namespace BPrivate

#endif	// SNAKE_DISTORT_H
