/*
 * The wallpaper behind the Deskbar as its panel (SnakeTracker): see SnakeWallpaperPanel.h.
 */


#include "SnakeWallpaperPanel.h"

#include <Bitmap.h>
#include <Message.h>
#include <Messenger.h>
#include <View.h>
#include <Window.h>

#include <string.h>
#include <algorithm>
#include <vector>

#include "SnakeSelector.h"


static const uint32 kPixelsQuery = 'SnkP';		// (to Tracker, as the rounded corners ask)
static const int kShrink = 10;					// the blur: shrunk this much, smoothed, and drawn large again


SnakeWallpaperPanel::SnakeWallpaperPanel()
	:
	fPicture(NULL),
	fWorkspace(-1),
	fDark(false)
{
	fMean = make_color(128, 128, 128);
}


SnakeWallpaperPanel::~SnakeWallpaperPanel()
{
	_Clear();
}


void
SnakeWallpaperPanel::_Clear()
{
	delete fPicture;
	fPicture = NULL;
}


bool
SnakeWallpaperPanel::Update(BWindow* window, bool force)
{
	if (window == NULL || !SnakeSelector::WallpaperPanel() || !SnakeSelector::CustomLook()) {
		const bool had = fPicture != NULL;
		_Clear();
		return had;
	}
	const BRect frame = window->Frame();
	const int32 workspace = current_workspace();
	if (!force && fPicture != NULL && frame == fFrame && workspace == fWorkspace)
		return false;

	BMessage request(kPixelsQuery), reply;
	request.AddInt32("workspace", workspace);
	request.AddRect("rect", frame);
	BMessenger tracker("application/x-vnd.Be-TRAK");
	const void* data;
	ssize_t size;
	int32 bytesPerRow;
	const int width = frame.IntegerWidth() + 1, height = frame.IntegerHeight() + 1;
	if (!tracker.IsValid() || tracker.SendMessage(&request, &reply, 500000, 1500000) != B_OK
		|| reply.FindData("pixels", B_RAW_TYPE, &data, &size) != B_OK
		|| reply.FindInt32("bytesperrow", &bytesPerRow) != B_OK || bytesPerRow < width * 4
		|| size < (ssize_t)bytesPerRow * height)
		return false;		// (what is there stays: asked again later)

	// shrunk: each small pixel the mean of the block it stands for
	const int smallWidth = std::max(2, (width + kShrink - 1) / kShrink);
	const int smallHeight = std::max(2, (height + kShrink - 1) / kShrink);
	std::vector<float> small((size_t)smallWidth * smallHeight * 3), smooth(small.size());
	const uint8* pixels = (const uint8*)data;
	for (int sy = 0; sy < smallHeight; sy++) {
		for (int sx = 0; sx < smallWidth; sx++) {
			const int left = std::min(width - 1, sx * kShrink), top = std::min(height - 1, sy * kShrink);
			const int right = std::min(width, left + kShrink), bottom = std::min(height, top + kShrink);
			float sum[3] = { 0, 0, 0 };
			for (int y = top; y < bottom; y++) {
				for (int x = left; x < right; x++) {
					const uint8* p = pixels + (size_t)y * bytesPerRow + x * 4;
					for (int c = 0; c < 3; c++)
						sum[c] += p[c];
				}
			}
			for (int c = 0; c < 3; c++)
				small[((size_t)sy * smallWidth + sx) * 3 + c] = sum[c] / ((right - left) * (bottom - top));
		}
	}
	for (int pass = 0; pass < 3; pass++) {
		for (int y = 0; y < smallHeight; y++) {
			for (int x = 0; x < smallWidth; x++) {
				float sum[3] = { 0, 0, 0 };
				for (int dy = -1; dy <= 1; dy++) {
					for (int dx = -1; dx <= 1; dx++) {
						const int nx = std::max(0, std::min(smallWidth - 1, x + dx));
						const int ny = std::max(0, std::min(smallHeight - 1, y + dy));
						for (int c = 0; c < 3; c++)
							sum[c] += small[((size_t)ny * smallWidth + nx) * 3 + c];
					}
				}
				for (int c = 0; c < 3; c++)
					smooth[((size_t)y * smallWidth + x) * 3 + c] = sum[c] / 9;
			}
		}
		small = smooth;
	}

	// a veil that keeps the names readable: darker over a dark wallpaper, lighter over a light one
	float mean[3] = { 0, 0, 0 };
	for (size_t i = 0; i < small.size(); i++)
		mean[i % 3] += small[i];
	for (int c = 0; c < 3; c++)
		mean[c] /= smallWidth * smallHeight;
	fDark = 0.0722f * mean[0] + 0.7152f * mean[1] + 0.2126f * mean[2] < 135.0f;
	const float veil = fDark ? 0.0f : 255.0f, strength = fDark ? 0.35f : 0.40f;
	for (size_t i = 0; i < small.size(); i++)
		small[i] += (veil - small[i]) * strength;
	fMean = make_color((uint8)(mean[2] + (veil - mean[2]) * strength), (uint8)(mean[1] + (veil - mean[1]) * strength),
		(uint8)(mean[0] + (veil - mean[0]) * strength));

	BBitmap* picture = new BBitmap(BRect(0, 0, width - 1, height - 1), B_RGB32);
	if (picture->InitCheck() != B_OK) {
		delete picture;
		return false;
	}
	uint8* bits = static_cast<uint8*>(picture->Bits());
	for (int y = 0; y < height; y++) {
		const float fy = std::max(0.0f, std::min(smallHeight - 1.0f, (y + 0.5f) / kShrink - 0.5f));
		const int y0 = (int)fy, y1 = std::min(smallHeight - 1, y0 + 1);
		uint8* row = bits + (size_t)y * picture->BytesPerRow();
		for (int x = 0; x < width; x++) {
			const float fx = std::max(0.0f, std::min(smallWidth - 1.0f, (x + 0.5f) / kShrink - 0.5f));
			const int x0 = (int)fx, x1 = std::min(smallWidth - 1, x0 + 1);
			// (a little noise hides the steps a smooth gradient would show)
			const float noise = (((x * 7 + y * 13) % 5) - 2) * 0.25f;
			for (int c = 0; c < 3; c++) {
				const float upper = small[((size_t)y0 * smallWidth + x0) * 3 + c] * (1 - (fx - x0))
					+ small[((size_t)y0 * smallWidth + x1) * 3 + c] * (fx - x0);
				const float lower = small[((size_t)y1 * smallWidth + x0) * 3 + c] * (1 - (fx - x0))
					+ small[((size_t)y1 * smallWidth + x1) * 3 + c] * (fx - x0);
				const float value = upper * (1 - (fy - y0)) + lower * (fy - y0) + noise;
				row[x * 4 + c] = (uint8)std::max(0.0f, std::min(255.0f, value + 0.5f));
			}
			row[x * 4 + 3] = 255;
		}
	}
	delete fPicture;
	fPicture = picture;
	fFrame = frame;
	fWorkspace = workspace;
	return true;
}


BRect
SnakeWallpaperPanel::SourceFor(const BView* view, BRect rect) const
{
	view->ConvertToScreen(&rect);
	return rect.OffsetByCopy(-fFrame.left, -fFrame.top);
}


void
SnakeWallpaperPanel::Draw(BView* view, BRect rect) const
{
	if (fPicture != NULL && view->Window() != NULL)
		view->DrawBitmap(fPicture, SourceFor(view, rect), rect);
}


rgb_color
SnakeWallpaperPanel::MeanBehind(const BView* view, BRect rect) const
{
	if (fPicture == NULL || view->Window() == NULL)
		return fMean;
	const BRect part = SourceFor(view, rect) & fPicture->Bounds();
	if (!part.IsValid())
		return fMean;
	uint32 sum[3] = { 0, 0, 0 };
	uint32 count = 0;
	const uint8* bits = (const uint8*)fPicture->Bits();
	for (int y = (int)part.top; y <= (int)part.bottom; y += 2) {
		for (int x = (int)part.left; x <= (int)part.right; x += 2) {
			const uint8* p = bits + (size_t)y * fPicture->BytesPerRow() + x * 4;
			for (int c = 0; c < 3; c++)
				sum[c] += p[c];
			count++;
		}
	}
	if (count == 0)
		return fMean;
	return make_color(sum[2] / count, sum[1] / count, sum[0] / count);
}
