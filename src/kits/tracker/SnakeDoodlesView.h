// The "Animated Doodles" tab of the SnakeTracker settings: which animated wallpaper runs behind the Desktop's icons, and,
// for one with birds and clouds, which of them show, how many there are, how fast and which way they move, where birds
// rest, and shadows. Every
// change is saved at once, and the Desktop takes it up (see SnakeAnimation.h).
#ifndef SNAKE_DOODLES_VIEW_H
#define SNAKE_DOODLES_VIEW_H

#include <GroupView.h>
#include <String.h>

class BCheckBox;
class BMenuField;
class BSlider;

namespace BPrivate {

class SnakeDoodlesView : public BGroupView {
public:
	SnakeDoodlesView();

	virtual void AttachedToWindow();
	virtual void MessageReceived(BMessage* message);

private:
	void _Show();
	void _Save();
	void _Labels();
	void _FillEffects();

	BMenuField* fEffectField;
	BMenuField* fCreatureField;
	BGroupView* fOptions;
	BCheckBox* fBirdsBox;
	BCheckBox* fCloudsBox;
	BCheckBox* fShadowsBox;
	BCheckBox* fPerchingBox;
	BCheckBox* fWindowsBox;
	BCheckBox* fDockBox;
	BSlider* fWays[6];		// birds' and clouds' left or right, down or up, away or nearer
	BSlider* fBirdCount;
	BSlider* fBirdSpeed;
	BSlider* fCloudCount;
	BSlider* fCloudSpeed;
	BSlider* fBirdSize;
	BSlider* fCloudSize;
	BSlider* fShadowStrength;
	BString fFolder;
	bool fCountsChosen[2];		// whether the numbers are the user's, or still the scene's own
};

}	// namespace BPrivate

#endif	// SNAKE_DOODLES_VIEW_H
