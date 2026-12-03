// The "Animated Doodles" tab of the SnakeTracker settings: which animated wallpaper runs behind the Desktop's icons, and,
// for one with birds, walking animals and clouds, which of them show, how many there are, how large and fast, which way
// the flying ones and the clouds move, where birds rest, how the walking ones behave, and shadows. Every change is saved
// at once, and the Desktop takes it up (see SnakeAnimation.h).
#ifndef SNAKE_DOODLES_VIEW_H
#define SNAKE_DOODLES_VIEW_H

#include <GroupView.h>
#include <String.h>

class BCardView;
class BGroupView;
class BTab;
class BTabView;
class BButton;
class BCheckBox;
class BMenuField;
class BSlider;

namespace BPrivate {

class SnakeDoodlesView : public BGroupView {
public:
	SnakeDoodlesView();

	virtual void AttachedToWindow();
	virtual void WindowActivated(bool active);
	virtual void MessageReceived(BMessage* message);

private:
	void _Show();
	void _Save();
	void _Labels();
	void _LandLabel();
	void _ShowObjects();
	void _ShadowMenu();
	void _ShowWalker();
	bool _Flyers() const;
	bool _Walkers() const;
	void _FillEffects();
	void _DistortLabel();
	bool _Modules();

	BMenuField* fEffectField;
	BButton* fCreditsButton;
	// the things there can be: flying ones (the first kFlying), walking ones (as SnakeAnimation has them), and clouds
	enum { kFlying = 7, kWalkers = 14, kWalkerFields = 9, kObjects = kFlying + kWalkers + 1 };

	BMenuField* fObjectsField;	// what is there: any of birds, doves, the walking animals and clouds
	BMenuField* fSettingsField;	// whose choices show on the left: the flying ones', or one walking animal's
	bool fObjectChosen[kObjects];	// in the menu's order
	int32 fSettingsShown;		// -1: the flying ones; else the walking animal
	int32 fWalker[kWalkers][kWalkerFields];
	BGroupView* fOptions;
	BCardView* fCreatureCards;	// the flying ones' choices, or a walking animal's
	BSlider* fWalkCount;
	BSlider* fWalkSize;
	BSlider* fWalkSpeed;
	BSlider* fWalkLooks;
	BSlider* fWalkPeeks;
	BSlider* fWalkSleeps;
	BSlider* fWalkHides;
	BMenuField* fWalkWhereField;
	BMenuField* fShadowField;	// what casts shadows: the creature chosen, the clouds
	bool fShadowChosen[3];		// flying ones, walking ones, clouds
	BMenuField* fLandField;		// where flying things can land: any of the three
	BCheckBox* fSceneBox;
	BCheckBox* fInteractBox;
	BCheckBox* fContrailBox;
	BButton* fGetMapButton;		// fetches the recognition package, when it is not there
	bool fCouldUnderstand;
	BSlider* fWays[6];		// birds' and clouds' left or right, down or up, away or nearer
	BSlider* fBirdCount;
	BSlider* fBirdSpeed;
	BSlider* fCloudCount;
	BView* fCloudOptions;		// the clouds' choices: there only when clouds are
	BSlider* fCloudSpeed;
	BSlider* fBirdSize;
	BSlider* fCloudSize;
	BSlider* fShadowStrength;
	BMenuField* fDistortField;	// Wallpaper Distort: which kinds there are, any of them
	BGroupView* fHost;			// holds the doodles' choices, or the tabs of the modules when there are several
	BTabView* fModules;			// the doodles, and Wallpaper Distort
	BGroupView* fDoodlesPane;
	BGroupView* fDistortPane;
	bool fTabsOn;
	BTab* fDoodlesTab;			// kept for when the tabs come up again
	BTab* fDistortTab;
	BMenuField* fDistortQualityField;
	BMenuField* fDistortStartField;	// by itself, or at a press of the left or the right button
	BSlider* fDistortCount;
	BSlider* fDistortSize;
	BSlider* fDistortSpeed;
	BSlider* fDistortStrength;
	BString fFolder;
	int32 fFlyCount[7];		// how many of each flying kind (below 0: as the one for all of them)
	int32 fBirdBase;		// ... and for all of them
	bool fCountsChosen[2];		// whether the numbers are the user's, or still the scene's own
};

}	// namespace BPrivate

#endif	// SNAKE_DOODLES_VIEW_H
