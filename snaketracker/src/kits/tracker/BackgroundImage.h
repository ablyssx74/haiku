/*
Open Tracker License

Terms and Conditions

Copyright (c) 1991-2000, Be Incorporated. All rights reserved.

Permission is hereby granted, free of charge, to any person obtaining a copy of
this software and associated documentation files (the "Software"), to deal in
the Software without restriction, including without limitation the rights to
use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies
of the Software, and to permit persons to whom the Software is furnished to do
so, subject to the following conditions:

The above copyright notice and this permission notice applies to all licensees
and shall be included in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF TITLE, MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
BE INCORPORATED BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN
AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF, OR IN CONNECTION
WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

Except as contained in this notice, the name of Be Incorporated shall not be
used in advertising or otherwise to promote the sale, use or other dealings in
this Software without prior written authorization from Be Incorporated.

Tracker(TM), Be(R), BeOS(R), and BeIA(TM) are trademarks or registered trademarks
of Be Incorporated in the United States and other countries. Other brand product
names are registered trademarks or trademarks of their respective holders.
All rights reserved.
*/

//  Classes used for setting up and managing background images


#ifndef _BACKGROUND_IMAGE_H
#define _BACKGROUND_IMAGE_H


#include <ObjectList.h>
#include <vector>
#include <String.h>


class BNode;
class BView;
class BBitmap;

namespace BPrivate {

class BackgroundImage;
class BPoseView;

extern const char* kBackgroundImageInfo;
extern const char* kBackgroundImageInfoOffset;
extern const char* kBackgroundImageInfoTextOutline;
extern const char* kBackgroundImageInfoMode;
extern const char* kBackgroundImageInfoWorkspaces;
extern const char* kBackgroundImageInfoPath;

class BackgroundImage {
	// This class knows everything about which bitmap to use for a given
	// view and how.
	// Unlike other windows, the Desktop window can have different backgrounds
	// for each workspace
public:

	enum Mode {
		kAtOffset,
		kCentered,			// only works on Desktop
		kScaledToFit,		// only works on Desktop
		kTiled
	};

	class BackgroundImageInfo {
		// element of the per-workspace list
	public:
		BackgroundImageInfo(uint32 workspace, BBitmap* bitmap, Mode mode,
			BPoint offset, bool textWidgetOutline);
		~BackgroundImageInfo();

		uint32 fWorkspace;
		BBitmap* fBitmap;
		Mode fMode;
		BPoint fOffset;
		bool fTextWidgetOutline;
	};

	static BackgroundImage* GetBackgroundImage(const BNode* node,
		bool isDesktop);
		// create a BackgroundImage object by reading it from a node
	virtual ~BackgroundImage();

	void Show(BView* view, int32 workspace);
		// display the right background for a given workspace
	void Remove();
		// remove the background from it's current view
	BBitmap* Pixels(BView* view, int32 workspace, BRect region);
		// a part of the Desktop's picture on a workspace, as a bitmap of its own
	bool LightUnder(BView* view, BRect area, bool* _light);
		// whether the picture is light behind a part of the view; false when
		// there is no picture

	void WorkspaceActivated(BView* view, int32 workspace, bool state);
		// respond to a workspace change
	void ScreenChanged(BRect rect, color_space space);
		// respond to a screen size change
	static BackgroundImage* Refresh(BackgroundImage* oldBackgroundImage,
		const BNode* fromNode, bool desktop, BPoseView* poseView);
		// respond to a background image setting change

private:
	BackgroundImageInfo* ImageInfoForWorkspace(int32) const;
	void Show(BackgroundImageInfo*, BView* view);
	bool ShowOnEveryScreen(BackgroundImageInfo*, BView* view);
			// The picture as it lies across several screens, drawn into canvas (its coordinates are the Desktop's).
			void DrawOnScreens(BView* canvas, BackgroundImageInfo* info, const BRect* frames, int32 count, BRect desktop);
			// Like Render(), and on more than one screen as well: what the Desktop shows in a part of its view.
			BBitmap* Picture(BackgroundImageInfo* info, BView* view, BRect region, int32 workspace);
		// the desktop spanning several screens: each gets the image the
		// way it would on its own
	void ClearComposite();
	void Placement(BackgroundImageInfo* info, BView* view,
		BRect* destination, uint32* followFlags, uint32* options);
		// where and how the bitmap is shown on the view
	BBitmap* Render(BackgroundImageInfo* info, BView* view);
	BBitmap* Render(BackgroundImageInfo* info, BView* view, BRect region,
		int32 workspace);
		// the view as it shows that bitmap, in a bitmap of its own (for
		// a fade from one picture to the next)

	BackgroundImage(const BNode*, bool);
		// no public constructor, GetBackgroundImage factory function is
		// used instead

	void Add(BackgroundImageInfo*);

	float BRectRatio(BRect rect);
	float BRectHorizontalOverlap(BRect hostRect, BRect resizedRect);
	float BRectVerticalOverlap(BRect hostRect, BRect resizedRect);

	bool fIsDesktop;
	BNode fDefinedByNode;
	BView* fView;
	BackgroundImageInfo* fShowingBitmap;
	BBitmap* fComposite;

	BObjectList<BackgroundImageInfo, true> fBitmapForWorkspaceList;

	// how bright the picture shown is, in squares of 8 pixels (LightUnder)
	std::vector<uint8> fBrightness;
	const BackgroundImageInfo* fBrightnessInfo;
	int32 fBrightnessWorkspace;
	BRect fBrightnessBounds;
};

} // namespace BPrivate

using namespace BPrivate;


#endif	// _BACKGROUND_IMAGE_H
