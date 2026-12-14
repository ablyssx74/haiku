// The "Animated Doodles" tab of the SnakeTracker settings (see SnakeDoodlesView.h).
#include "SnakeDoodlesView.h"

#include <CardLayout.h>
#include <Button.h>
#include <CardView.h>
#include <Catalog.h>
#include <CheckBox.h>
#include <LayoutBuilder.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <Entry.h>
#include <Path.h>
#include <Application.h>
#include <Roster.h>
#include <image.h>
#include <stdlib.h>
#include <PopUpMenu.h>
#include <Slider.h>
#include <StringList.h>
#include <StringView.h>
#include <TabView.h>

#include "SnakeAnimation.h"
#include "SnakeIconCredits.h"

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "SnakeDoodlesView"

namespace BPrivate {

static const uint32 kEffect = 'adEf';
static const uint32 kSwitched = 'adSw';
static const uint32 kSlid = 'adSl';
static const uint32 kShadow = 'adSh';
static const uint32 kObject = 'adOb';
static const uint32 kSettingsFor = 'adSf';
static const uint32 kWalked = 'adWk';		// a walking animal's choice
static const uint32 kLand = 'adLn';
static const uint32 kBirdNumber = 'adBn';
static const uint32 kCloudNumber = 'adCn';
static const uint32 kGetMap = 'adGm';
static const uint32 kDistort = 'adDk';
static const uint32 kDistortOn = 'adDo';
static const uint32 kSpaceGame = 'adSg';
static const uint32 kCredits = 'adCr';
static const uint32 kObjectsNone = 'adNo';


// "Get the recognition package": the program that also brings updates (beside Tracker's own file) fetches it.
static bool
StartMapDownload()
{
	app_info info;
	BPath tracker;
	if (be_app == NULL || be_app->GetAppInfo(&info) != B_OK || tracker.SetTo(&info.ref) != B_OK
		|| tracker.GetParent(&tracker) != B_OK || tracker.Append("SnakeTrackerUpdateHelper") != B_OK
		|| !BEntry(tracker.Path()).Exists())
		return false;
	const char* arguments[] = { tracker.Path(), "--scenemap", NULL };
	const thread_id thread = load_image(2, arguments, const_cast<const char**>(environ));
	return thread >= 0 && resume_thread(thread) == B_OK;
}


static BSlider*
Slider(const char* name, int32 least, int32 most, uint32 what)
{
	BSlider* slider = new BSlider(name, "", new BMessage(what), least, most, B_HORIZONTAL);
	slider->SetModificationMessage(new BMessage(what));
	// (slim: no hash marks and a thin bar, so that the settings take little room)
	slider->SetHashMarks(B_HASH_MARKS_NONE);
	slider->SetBarThickness(4);
	slider->SetExplicitMinSize(BSize(150, B_SIZE_UNSET));
	return slider;
}


SnakeDoodlesView::SnakeDoodlesView()
	:
	BGroupView("doodles", B_VERTICAL)
{
	fCountsChosen[0] = fCountsChosen[1] = false;
	fBirdBase = 1;
	for (int i = 0; i < 7; i++)
		fFlyCount[i] = -1;
	fCreditsButton = new BButton("credits", B_TRANSLATE("Icon Credits" B_UTF8_ELLIPSIS), new BMessage(kCredits));
	fCreditsButton->SetToolTip(B_TRANSLATE("Who drew the pictures of the doodles."));
	fEffectField = new BMenuField("effect", B_TRANSLATE("Animated wallpaper:"), new BPopUpMenu("effects", false, false));
	BStringView* help = new BStringView("", "[?]");
	help->SetToolTip(B_TRANSLATE("Moving pictures over the Desktop's wallpaper, behind the icons.\n"
		"Scenes of your own go in folders in\n~/config/settings/AnimatedWallpapers, each with a scene.info\n"
		"file and a folder of numbered PNG frames for each moving piece."));

	BPopUpMenu* objects = new BPopUpMenu("objects", false, false);
	// (what the menu lists, in its order; fObjectChosen keeps the same)
	const char* const objectNames[kObjects] = { B_TRANSLATE("Birds"), B_TRANSLATE("Doves"),
		B_TRANSLATE("Cardinals"), B_TRANSLATE("Butterflies"), B_TRANSLATE("UFO (flies)"), B_TRANSLATE("Plane (flies)"),
		B_TRANSLATE("Paper plane (flies)"), B_TRANSLATE("Tracker dog (walks)"),
		B_TRANSLATE("Hare (hops)"), B_TRANSLATE("Frog (leaps)"), B_TRANSLATE("Turtle (waddles)"),
		B_TRANSLATE("Fetch (plays with a ball)"), B_TRANSLATE("Panda (sits eating)"),
		B_TRANSLATE("Elephant (sits, sprays water)"), B_TRANSLATE("Swan (swims)"), B_TRANSLATE("Rubber duck (swims)"),
		B_TRANSLATE("Fish (jumps out of the water)"), B_TRANSLATE("Abominable snowman (walks, arms out)"),
		B_TRANSLATE("Surfing gnome (rides the waves)"), B_TRANSLATE("Surfing monkey (rides the waves)"),
		B_TRANSLATE("BeZilla (a water monster)"),
		B_TRANSLATE("Clouds") };
	for (int32 i = 0; i < kObjects; i++) {
		BMessage* choice = new BMessage(kObject);
		choice->AddInt32("which", i);
		objects->AddItem(new BMenuItem(objectNames[i], choice));
	}
	// (all of them off at once)
	objects->AddSeparatorItem();
	objects->AddItem(new BMenuItem(B_TRANSLATE("Deselect all"), new BMessage(kObjectsNone)));
	fObjectsField = new BMenuField("objects", B_TRANSLATE("Objects:"), objects);
	fObjectsField->SetToolTip(B_TRANSLATE("Choose any of them, to have them there together. Those that walk or sit go on\n"
		"the tops of what is not sky in the wallpaper (no more than three of each). The swimmers need water in it,\n"
		"found with \"Doodles interact with the wallpaper\"."));
	memset(fObjectChosen, 0, sizeof(fObjectChosen));
	memset(fWalker, 0, sizeof(fWalker));
	fSettingsShown = -1;
	fSettingsField = new BMenuField("settings for", B_TRANSLATE("Settings for:"), new BPopUpMenu("settings for"));

	fWalkCount = Slider("walker count", 1, 3, kWalked);
	fWalkSize = Slider("walker size", 25, 200, kWalked);
	fWalkSpeed = Slider("walker speed", 10, 300, kWalked);
	fWalkLooks = Slider("walker looks", 0, 100, kWalked);
	fWalkLooks->SetToolTip(B_TRANSLATE("How likely it stops to look about after going a while, rather than ducking out of sight."));
	fWalkPeeks = Slider("walker peeks", 0, 100, kWalked);
	fWalkPeeks->SetToolTip(B_TRANSLATE("How likely it only peeks out from behind, and ducks again."));
	fWalkHides = Slider("walker hides", 0, 100, kWalked);
	fWalkHides->SetToolTip(B_TRANSLATE("How likely it ducks out of sight, now and then, after walking a while. At 0 it stays out and\n"
		"goes on walking, looking about and meeting the others."));
	fWalkSleeps = Slider("walker sleeps", 0, 100, kWalked);
	fWalkSleeps->SetToolTip(B_TRANSLATE("The dog: how likely it lies down to sleep after walking a while. The elephant: how often it\n"
		"sprays water. The swan and the duck: how likely they fly away now and then (0: they stay afloat\n"
		"for good). The fish: how often it jumps."));
	BPopUpMenu* wheres = new BPopUpMenu("wheres");
	const char* const whereNames[3] = { B_TRANSLATE("Anywhere"), B_TRANSLATE("Far away"), B_TRANSLATE("Close by") };
	for (int i = 0; i < 3; i++)
		wheres->AddItem(new BMenuItem(whereNames[i], new BMessage(kWalked)));
	fWalkWhereField = new BMenuField("walker where", B_TRANSLATE("Goes:"), wheres);
	fWalkWhereField->SetToolTip(B_TRANSLATE("Far away: on tops higher up the screen; close by: low down. Anywhere when the\n"
		"wallpaper has none there."));

	fShadowField = new BMenuField("shadows", B_TRANSLATE("Shadows from:"),
		new BPopUpMenu("shadows", false, false));
	fShadowField->SetToolTip(B_TRANSLATE("What casts a soft shadow where the wallpaper is not open sky. Choose any of\n"
		"them."));
	fShadowChosen[0] = fShadowChosen[1] = fShadowChosen[2] = false;
	BPopUpMenu* places = new BPopUpMenu("places", false, false);
	const char* const placeNames[4] = { B_TRANSLATE("Desktop icons"), B_TRANSLATE("Window frames"),
		B_TRANSLATE("hDesktop icons"), B_TRANSLATE("Wallpaper") };
	for (int i = 0; i < 4; i++)
		places->AddItem(new BMenuItem(placeNames[i], new BMessage(kLand)));
	fLandField = new BMenuField("land", B_TRANSLATE("Flying Doodles can land on:"), places);
	fLandField->SetToolTip(B_TRANSLATE("Choose any of them. Now and then one flies down, rests for 15, 30 or 60\n"
		"seconds and flies off again; two may share an icon. On a window it moves with it.\n"
		"They show only over the Desktop, so there must be room above the window with no\n"
		"other window there. From hDesktop's icons they leave when the pointer comes.\n"
		"On the wallpaper: on the tops of what is not sky, smaller the farther up."));
	fBirdCount = Slider("bird count", 0, 30, kBirdNumber);
	fBirdSpeed = Slider("bird speed", 10, 300, kSlid);
	fCloudCount = Slider("cloud count", 0, 30, kCloudNumber);
	fCloudSpeed = Slider("cloud speed", 10, 300, kSlid);
	fSceneBox = new BCheckBox("scene map", B_TRANSLATE("Doodles interact with the wallpaper"),
		new BMessage(kSwitched));
	fContrailBox = new BCheckBox("contrails", B_TRANSLATE("Airplanes leave contrails"), new BMessage(kSwitched));
	fContrailBox->SetToolTip(B_TRANSLATE("The plane draws a trail of cotton puffs behind it, which swell and thin out."));
	fInteractBox = new BCheckBox("interact", B_TRANSLATE("Doodles react to each other"), new BMessage(kSwitched));
	fInteractBox->SetToolTip(B_TRANSLATE("The dog joins Fetch, the hare and the frog run from the dog, everything runs from the\n"
		"snowman, birds startle animals and are pushed aside by aircraft, a UFO beams up a walker now and\n"
		"then, fish splash the swimmers, and a doodle let go with a throw is flung."));
	fGetMapButton = new BButton("get map", B_TRANSLATE("Get the recognition package" B_UTF8_ELLIPSIS), new BMessage(kGetMap));
	fGetMapButton->SetToolTip(B_TRANSLATE("Downloads the optional package SnakeSceneMap from SnakeTracker's releases on GitHub.\n"
		"Its checksum is checked, and it is installed only when you say so."));
	fCouldUnderstand = SnakeAnimation::CanUnderstand();
	fSceneBox->SetToolTip(SnakeAnimation::CanUnderstand()
		? B_TRANSLATE("What is in the wallpaper is recognized, once for each picture, which takes a few seconds.\n"
			"It tells where the sky is, for shadows, and what can be walked and sat on.\n"
			"In a picture without open sky, birds and animals leave the wallpaper alone.")
		: B_TRANSLATE("Needs the optional package SnakeSceneMap (64-bit Haiku): \"Get the recognition package\" below fetches it."));
	static const char* const kWayNames[6] = { "bird x", "bird y", "bird z", "cloud x", "cloud y", "cloud z" };
	for (int i = 0; i < 6; i++)
		fWays[i] = Slider(kWayNames[i], -100, 100, kSlid);
	fBirdSize = Slider("bird size", 25, 200, kSlid);
	fCloudSize = Slider("cloud size", 25, 200, kSlid);
	fShadowStrength = Slider("shadow strength", 0, 100, kSlid);
	fShadowStrength->SetToolTip(B_TRANSLATE("Higher: more of the wallpaper takes shadows, and they are darker."));

	// (the choices in two columns, so that the window stays low)
	BView* birds = new BView("birds", 0);
	BLayoutBuilder::Grid<>(birds, B_USE_SMALL_SPACING, 0)
		.Add(fBirdCount, 0, 0)
		.Add(fBirdSize, 1, 0)
		.Add(fBirdSpeed, 0, 1)
		.Add(fWays[0], 1, 1)
		.Add(fWays[1], 0, 2)
		.Add(fWays[2], 1, 2)
		.SetRowWeight(3, 1);
	BView* walker = new BView("walker options", 0);
	BLayoutBuilder::Grid<>(walker, B_USE_SMALL_SPACING, 0)
		.Add(fWalkCount, 0, 0)
		.Add(fWalkSize, 1, 0)
		.Add(fWalkSpeed, 0, 1)
		.Add(fWalkLooks, 1, 1)
		.Add(fWalkPeeks, 0, 2)
		.Add(fWalkHides, 1, 2)
		.Add(fWalkSleeps, 0, 3)
		.AddGroup(B_HORIZONTAL, B_USE_SMALL_SPACING, 1, 3)
			.Add(fWalkWhereField)
			.AddGlue()
			.End()
		.SetRowWeight(4, 1);
	fCreatureCards = new BCardView("creature");
	fCreatureCards->AddChild(birds);
	fCreatureCards->AddChild(walker);
	fCreatureCards->CardLayout()->SetVisibleItem((int32)0);
	BView* clouds = new BView("clouds", 0);
	BLayoutBuilder::Grid<>(clouds, B_USE_SMALL_SPACING, 0)
		.Add(new BStringView("", B_TRANSLATE("Clouds:")), 0, 0, 2)
		.Add(fCloudCount, 0, 1)
		.Add(fCloudSize, 1, 1)
		.Add(fCloudSpeed, 0, 2)
		.Add(fWays[3], 1, 2)
		.Add(fWays[4], 0, 3)
		.Add(fWays[5], 1, 3);
	fCloudOptions = clouds;

	// Wallpaper Distort: part of the wallpaper wobbles, ripples, melts or drips now and then, with or without a scene
	BPopUpMenu* kinds = new BPopUpMenu("distort kinds", false, false);
	const char* const kindNames[4] = { B_TRANSLATE("Wobble"), B_TRANSLATE("Ripple"), B_TRANSLATE("Melt"), B_TRANSLATE("Drip") };
	for (int i = 0; i < 4; i++) {
		BMessage* choice = new BMessage(kDistort);
		choice->AddInt32("bit", 1 << i);
		kinds->AddItem(new BMenuItem(kindNames[i], choice));
	}
	fDistortField = new BMenuField("distort", B_TRANSLATE("Wallpaper distort:"), kinds);
	fDistortField->SetToolTip(B_TRANSLATE("Now and then a patch of the wallpaper is copied, and the copy wobbles, ripples, melts or\n"
		"drips over it before it settles back, as if the picture were alive. Choose any of them.\n"
		"The patches show over the wallpaper, under the doodles and the icons."));
	fDistortCount = Slider("distort count", 1, SnakeDistort::kMostCount, kSlid);
	fDistortSize = Slider("distort size", 10, 70, kSlid);
	fDistortSpeed = Slider("distort speed", 25, 300, kSlid);
	fDistortStrength = Slider("distort strength", 10, 100, kSlid);
	BPopUpMenu* qualities = new BPopUpMenu("distort quality");
	const char* const qualityNames[4] = { B_TRANSLATE("Automatic"), B_TRANSLATE("High"), B_TRANSLATE("Medium"),
		B_TRANSLATE("Low") };
	for (int i = 0; i < 4; i++)
		qualities->AddItem(new BMenuItem(qualityNames[i], new BMessage(kSlid)));
	qualities->ItemAt(0)->SetMarked(true);
	fDistortQualityField = new BMenuField("distort quality", B_TRANSLATE("Quality:"), qualities);
	fDistortQualityField->SetToolTip(B_TRANSLATE("Automatic: as fine as the computer allows, coarser for large patches or when the\n"
		"frames take long. High: always whole, which can slow the Desktop. Medium and Low: fixed, and light."));
	BPopUpMenu* starts = new BPopUpMenu("distort start");
	const char* const startNames[4] = { B_TRANSLATE("By itself"), B_TRANSLATE("Left mouse button"),
		B_TRANSLATE("Right mouse button"), B_TRANSLATE("Left or right mouse button") };
	for (int i = 0; i < 4; i++)
		starts->AddItem(new BMenuItem(startNames[i], new BMessage(kSlid)));
	starts->ItemAt(0)->SetMarked(true);
	fDistortStartField = new BMenuField("distort start", B_TRANSLATE("Starts:"), starts);
	fDistortStartField->SetToolTip(B_TRANSLATE("By itself: patches begin now and then. Mouse button: a patch begins\n"
		"only when that button (or either) is pressed on the Desktop where no icon is, at the pointer, and the\n"
		"ripple spreads from there."));
	BView* distort = new BView("distort options", 0);
	BLayoutBuilder::Grid<>(distort, B_USE_SMALL_SPACING, 0)
		.Add(fDistortCount, 0, 0)
		.Add(fDistortSize, 1, 0)
		.Add(fDistortSpeed, 0, 1)
		.Add(fDistortStrength, 1, 1);
	fTabsOn = false;
	fDoodlesTab = new BTab();
	fDistortTab = new BTab();
	fDistortPane = new BGroupView(B_TRANSLATE("Wallpaper Distort"), B_VERTICAL, 2);
	BLayoutBuilder::Group<>(fDistortPane, B_VERTICAL, 2)
		.AddGroup(B_HORIZONTAL, B_USE_DEFAULT_SPACING)
			.Add(fDistortField)
			.Add(fDistortQualityField)
			.Add(fDistortStartField)
			.AddGlue()
			.End()
		.Add(distort)
		.AddGlue();

	fOptions = new BGroupView("options", B_VERTICAL);
	fDoodlesPane = new BGroupView(B_TRANSLATE("Doodles"), B_VERTICAL, 0);
	fModules = new BTabView("modules");
	fHost = new BGroupView("modules host", B_VERTICAL, 0);
	BLayoutBuilder::Group<>(fOptions, B_VERTICAL, 2)
		.AddGroup(B_HORIZONTAL, B_USE_DEFAULT_SPACING)
			.Add(fObjectsField)
			.Add(fSettingsField)
			.AddGlue()
			.End()
		.Add(fCreatureCards)
		.Add(clouds)
		.AddGroup(B_HORIZONTAL, B_USE_DEFAULT_SPACING)
			.Add(fLandField)
			.Add(fShadowField)
			.AddGlue()
			.End()
		.Add(fShadowStrength)
		.AddGroup(B_HORIZONTAL, B_USE_DEFAULT_SPACING)
#ifndef __VOS__
			// (recognizing the wallpaper takes the SnakeSceneMap package, which there is none of for Vitruvian)
			.Add(fSceneBox)
			.Add(fGetMapButton)
#endif
			.AddGlue()
			.End()
		.Add(fInteractBox)
		.Add(fContrailBox);
	BLayoutBuilder::Group<>(fDoodlesPane, B_VERTICAL, 0)
		.Add(fOptions);
	BLayoutBuilder::Group<>(fHost, B_VERTICAL, 0)
		.Add(fDoodlesPane);

	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_SMALL_SPACING)
		.SetInsets(B_USE_SMALL_INSETS)
		.AddGroup(B_HORIZONTAL)
			.Add(fEffectField)
			.Add(help)
			.AddGlue()
			.Add(fCreditsButton)
			.End()
		.Add(fHost)
		.AddGlue();
	_Labels();
}


// back in the settings after the package was installed (or removed): what it makes possible shows
void
SnakeDoodlesView::WindowActivated(bool active)
{
	BGroupView::WindowActivated(active);
	if (active && SnakeAnimation::CanUnderstand() != fCouldUnderstand) {
		fCouldUnderstand = SnakeAnimation::CanUnderstand();
		_Show();
	}
}


void
SnakeDoodlesView::AttachedToWindow()
{
	BGroupView::AttachedToWindow();
	BControl* const controls[16] = { fContrailBox, fInteractBox, fSceneBox, fBirdSize, fCloudSize, fBirdCount,
		fBirdSpeed, fCloudCount, fCloudSpeed, fShadowStrength, fWays[0], fWays[1], fWays[2], fWays[3], fWays[4], fWays[5] };
	for (int i = 0; i < 16; i++)
		controls[i]->SetTarget(this);
	fGetMapButton->SetTarget(this);
	fCreditsButton->SetTarget(this);
	fDistortCount->SetTarget(this);
	fDistortSize->SetTarget(this);
	fDistortSpeed->SetTarget(this);
	fDistortStrength->SetTarget(this);
	fDistortField->Menu()->SetTargetForItems(this);
	fDistortQualityField->Menu()->SetTargetForItems(this);
	fDistortStartField->Menu()->SetTargetForItems(this);
	BControl* const walkers[7] = { fWalkCount, fWalkSize, fWalkSpeed, fWalkLooks, fWalkPeeks, fWalkSleeps, fWalkHides };
	for (int i = 0; i < 7; i++)
		walkers[i]->SetTarget(this);
	fWalkWhereField->Menu()->SetTargetForItems(this);
	fObjectsField->Menu()->SetTargetForItems(this);
	fLandField->Menu()->SetTargetForItems(this);
	_Show();
}


void
SnakeDoodlesView::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kEffect:
		{
			const char* folder = NULL;
			if (message->FindString("folder", &folder) != B_OK)
				break;
			SnakeAnimation::Options options;
			SnakeAnimation::Current(&options);
			// (another scene starts with its own numbers)
			options.birdCount = 1;
			options.cloudCount = -1;
			for (int i = 0; i < 7; i++)
				options.flyCount[i] = -1;
			// (the scene that is marked, chosen again, is unchecked: none)
			if (fFolder.Length() > 0 && fFolder == folder)
				folder = "";
			SnakeAnimation::Save(folder, options);
			_Show();
			break;
		}

		case kLand:
		{
			// (each is switched on and off by itself)
			BMenuItem* item = NULL;
			if (message->FindPointer("source", (void**)&item) != B_OK || item == NULL)
				break;
			item->SetMarked(!item->IsMarked());
			_LandLabel();
			_Save();
			break;
		}

		case kObject:
		{
			int32 which = 0;
			if (message->FindInt32("which", &which) != B_OK || which < 0 || which >= kObjects)
				break;
			fObjectChosen[which] = !fObjectChosen[which];
			// (its choices come up, to be made)
			if (fObjectChosen[which] && which < kObjects - 1)
				fSettingsShown = which < kFlying ? -1 : which - kFlying;
			_ShowObjects();
			_Save();
			break;
		}

		case kObjectsNone:
			for (int32 i = 0; i < kObjects; i++)
				fObjectChosen[i] = false;
			fSettingsShown = -1;
			_ShowObjects();
			_Save();
			break;

		case kSettingsFor:
		{
			int32 whose = -1;
			message->FindInt32("whose", &whose);
			fSettingsShown = whose;
			_ShowObjects();
			break;
		}

		case kWalked:
		{
			if (fSettingsShown < 0)
				break;
			int32* mine = fWalker[fSettingsShown];
			mine[SnakeAnimation::kCount] = fWalkCount->Value();
			mine[SnakeAnimation::kSize] = fWalkSize->Value();
			mine[SnakeAnimation::kSpeed] = fWalkSpeed->Value();
			mine[SnakeAnimation::kLooks] = fWalkLooks->Value();
			mine[SnakeAnimation::kPeeks] = fWalkPeeks->Value();
			mine[SnakeAnimation::kSleeps] = fWalkSleeps->Value();
			mine[SnakeAnimation::kHides] = fWalkHides->Value();
			mine[SnakeAnimation::kWhere] = max_c((int32)0,
				fWalkWhereField->Menu()->IndexOf(fWalkWhereField->Menu()->FindMarked()));
			_Save();
			break;
		}

		case kBirdNumber:
			if (fSettingsShown <= -2 && fSettingsShown >= -8)
				fFlyCount[-2 - fSettingsShown] = fBirdCount->Value();
			else {
				// (one number for all of them: those set apart are as it says)
				fCountsChosen[0] = true;
				fBirdBase = fBirdCount->Value();
				for (int i = 0; i < 7; i++)
					fFlyCount[i] = -1;
			}
			_Save();
			break;

		case kCloudNumber:
			fCountsChosen[1] = true;
			_Save();
			break;

		case kShadow:
		{
			int32 which = 0;
			if (message->FindInt32("which", &which) != B_OK || which < 0 || which > 2)
				break;
			fShadowChosen[which] = !fShadowChosen[which];
			// (switched on with no strength, it would show nothing)
			if (fShadowChosen[which] && fShadowStrength->Value() == 0)
				fShadowStrength->SetValue(50);
			_ShadowMenu();
			_Save();
			break;
		}

		case kCredits:
			ShowSnakeIconCredits();
			break;

		case kGetMap:
			StartMapDownload();
			break;

		case kSpaceGame:
		{
			// the game takes the whole screen: Esc ends it and shows the desktop again
			entry_ref ref;
			if (get_ref_for_path("/boot/system/apps/SnakeTracker/SnakeSpaceGame", &ref) == B_OK) {
				be_roster->Launch(&ref);
				// (this window is not wanted while the game is played: it is closed, as a window that is open is in the game's way)
				if (Window() != NULL)
					Window()->PostMessage(B_QUIT_REQUESTED);
			}
			break;
		}

		case kDistortOn:
		{
			// "Wallpaper Distort" in the menu of animated wallpapers: all the kinds, or none
			SnakeAnimation::Options options;
			const BString folder = SnakeAnimation::Current(&options);
			options.distortOn = options.distortOn != 0 ? 0 : 1;
			if (options.distortOn != 0 && options.distortKinds == 0)
				options.distortKinds = SnakeDistort::kAllKinds;
			SnakeAnimation::Save(folder.String(), options);
			_Show();
			break;
		}

		case kDistort:
		{
			// (each is switched on and off by itself)
			BMenuItem* item = NULL;
			if (message->FindPointer("source", (void**)&item) != B_OK || item == NULL)
				break;
			item->SetMarked(!item->IsMarked());
			_Save();
			break;
		}

		case kSwitched:
		case kSlid:
			_Save();
			break;

		default:
			BGroupView::MessageReceived(message);
			break;
	}
}


// "None" and the scenes there are, with the one chosen marked.
void
SnakeDoodlesView::_FillEffects()
{
	BMenu* menu = fEffectField->Menu();
	while (menu->CountItems() > 0)
		delete menu->RemoveItem((int32)0);

	BMessage* none = new BMessage(kEffect);
	none->AddString("folder", "");
	BMenuItem* item = new BMenuItem(B_TRANSLATE("None"), none);
	menu->AddItem(item);
	if (fFolder.Length() == 0)
		item->SetMarked(true);
	BStringList folders;
	SnakeAnimation::List(folders);
	// (a scene chosen from elsewhere is listed too)
	if (fFolder.Length() > 0 && !folders.HasString(fFolder))
		folders.Add(fFolder);
	if (folders.CountStrings() > 0)
		menu->AddSeparatorItem();
	for (int32 i = 0; i < folders.CountStrings(); i++) {
		const BString folder = folders.StringAt(i);
		BMessage* message = new BMessage(kEffect);
		message->AddString("folder", folder.String());
		item = new BMenuItem(BPath(folder.String()).Leaf(), message);
		menu->AddItem(item);
		if (folder == fFolder)
			item->SetMarked(true);
	}
	// (not a scene: it goes with whatever is chosen above, or with none)
	SnakeAnimation::Options options;
	SnakeAnimation::Current(&options);
	menu->AddSeparatorItem();
	BMenuItem* distort = new BMenuItem(B_TRANSLATE("Wallpaper Distort"), new BMessage(kDistortOn));
	distort->SetMarked(options.distortOn != 0);
	menu->AddItem(distort);
#if __GNUC__ >= 4
	// the game is a program of its own (64-bit only): the item is there when it is
	{
		entry_ref ref;
		if (get_ref_for_path("/boot/system/apps/SnakeTracker/SnakeSpaceGame", &ref) == B_OK) {
			menu->AddSeparatorItem();
			menu->AddItem(new BMenuItem(B_TRANSLATE("Desktop Portals (a space game)"), new BMessage(kSpaceGame)));
		}
	}
#endif
	menu->SetTargetForItems(this);
	// (the menu says what is chosen: the scene, and the distortion)
	BString label(fFolder.Length() > 0 ? BPath(fFolder.String()).Leaf() : B_TRANSLATE("None"));
	if (options.distortOn != 0)
		label << " + " << B_TRANSLATE("Wallpaper Distort");
	if (fEffectField->MenuItem() != NULL)
		fEffectField->MenuItem()->SetLabel(label.String());
}


// With Wallpaper Distort on, the doodles' choices and its own are in two tabs; with it off, the doodles' choices stand
// alone. true: the tabs have just come up.
bool
SnakeDoodlesView::_Modules()
{
	SnakeAnimation::Options options;
	SnakeAnimation::Current(&options);
	const bool want = options.distortOn != 0;
	if (want == fTabsOn)
		return false;
	if (want) {
		fDoodlesPane->RemoveSelf();
		while (fDoodlesPane->IsHidden(fDoodlesPane))
			fDoodlesPane->Show();
		fModules->AddTab(fDoodlesPane, fDoodlesTab);
		fModules->AddTab(fDistortPane, fDistortTab);
		fHost->AddChild(fModules);
	} else {
		fModules->RemoveSelf();
		// (the tabs are kept, not deleted: a tab deletes its view with it)
		while (fModules->RemoveTab(0) != NULL)
			;
		fDoodlesPane->RemoveSelf();
		fDistortPane->RemoveSelf();
		// (the tab view hid the panes it did not show)
		while (fDoodlesPane->IsHidden(fDoodlesPane))
			fDoodlesPane->Show();
		fHost->AddChild(fDoodlesPane);
	}
	fTabsOn = want;
	return want;
}


// the controls as the choices are; those for birds and clouds only for a scene that has them
void
SnakeDoodlesView::_Show()
{
	SnakeAnimation::Options options;
	fFolder = SnakeAnimation::Current(&options);
	_FillEffects();
	const bool tabsCame = _Modules();
	int32 birds = 0, clouds = 0;
	if (fFolder.Length() > 0)
		SnakeAnimation::Counts(fFolder.String(), birds, clouds);
	const bool wanted = birds + clouds > 0;
	if (tabsCame && !wanted)
		fModules->Select(1);
	if (wanted && fOptions->IsHidden(fOptions))
		fOptions->Show();
	else if (!wanted && !fOptions->IsHidden(fOptions))
		fOptions->Hide();
	fCountsChosen[0] = options.birdCount >= 0;
	fCountsChosen[1] = options.cloudCount >= 0;
	fShadowChosen[0] = options.shadowBirds > 0;
	fShadowChosen[1] = options.shadowDog > 0;
	fShadowChosen[2] = options.shadowClouds > 0;
	const int32 landing[4] = { options.perching, options.perchWindows, options.perchDock, options.perchScene };
	for (int i = 0; i < 4; i++)
		fLandField->Menu()->ItemAt(i)->SetMarked(landing[i] != 0);
	fSceneBox->SetValue(options.understand != 0 && SnakeAnimation::CanUnderstand());
	fInteractBox->SetValue(options.interact != 0);
	fContrailBox->SetValue(options.contrails != 0);
	const int32 ways[6] = { options.birdX, options.birdY, options.birdZ, options.cloudX, options.cloudY, options.cloudZ };
	for (int i = 0; i < 6; i++)
		fWays[i]->SetValue(ways[i]);
	fBirdBase = options.birdCount >= 0 ? options.birdCount : min_c(birds, 30);
	for (int i = 0; i < 7; i++)
		fFlyCount[i] = options.flyCount[i];
	fCloudCount->SetValue(options.cloudCount >= 0 ? options.cloudCount : min_c(clouds, 30));
	fObjectChosen[0] = options.showBirds != 0;
	fObjectChosen[1] = options.showDove != 0;
	fObjectChosen[2] = options.showCardinal != 0;
	fObjectChosen[3] = options.showButterfly != 0;
	fObjectChosen[4] = options.showUfo != 0;
	fObjectChosen[5] = options.showPlane != 0;
	fObjectChosen[6] = options.showPaperPlane != 0;
	for (int i = 0; i < kWalkers; i++) {
		memcpy(fWalker[i], options.walker[i], sizeof(fWalker[i]));
		fObjectChosen[kFlying + i] = fWalker[i][SnakeAnimation::kShow] != 0;
	}
	fObjectChosen[kObjects - 1] = options.showClouds != 0;
	fBirdSize->SetValue(options.birdSize);
	fCloudSize->SetValue(options.cloudSize);
	fBirdSpeed->SetValue(options.birdSpeed);
	fCloudSpeed->SetValue(options.cloudSpeed);
	fShadowStrength->SetValue(options.shadowStrength);
	for (int i = 0; i < 4; i++)
		fDistortField->Menu()->ItemAt(i)->SetMarked((options.distortKinds & (1 << i)) != 0);
	fDistortQualityField->Menu()->ItemAt(options.distortQuality)->SetMarked(true);
	fDistortStartField->Menu()->ItemAt(options.distortStart)->SetMarked(true);
	fDistortCount->SetValue(options.distortCount);
	fDistortSize->SetValue(options.distortSize);
	fDistortSpeed->SetValue(options.distortSpeed);
	fDistortStrength->SetValue(options.distortStrength);
	_LandLabel();
	_ShowObjects();
}


// what the objects menu says while closed; on the left the choices of those there are (the menu above them says whose,
// when there are both kinds); landing places for the flying ones only
void
SnakeDoodlesView::_ShowObjects()
{
	BMenu* menu = fObjectsField->Menu();
	BString label;
	int32 chosen = 0;
	const char* const shorts[kObjects] = { B_TRANSLATE("Birds"), B_TRANSLATE("Doves"), B_TRANSLATE("Cardinals"),
		B_TRANSLATE("Butterflies"), B_TRANSLATE("UFO"), B_TRANSLATE("Plane"), B_TRANSLATE("Paper plane"),
		B_TRANSLATE("Dog"), B_TRANSLATE("Hare"), B_TRANSLATE("Frog"), B_TRANSLATE("Turtle"),
		B_TRANSLATE("Fetch"), B_TRANSLATE("Panda"), B_TRANSLATE("Elephant"), B_TRANSLATE("Swan"), B_TRANSLATE("Duck"),
		B_TRANSLATE("Fish"), B_TRANSLATE("Snowman"), B_TRANSLATE("Gnome surfer"), B_TRANSLATE("Monkey surfer"),
		B_TRANSLATE("BeZilla"),
		B_TRANSLATE("Clouds") };
	for (int32 i = 0; i < kObjects; i++) {
		menu->ItemAt(i)->SetMarked(fObjectChosen[i]);
		if (fObjectChosen[i]) {
			if (chosen++ > 0)
				label << ", ";
			label << shorts[i];
		}
	}
	if (chosen == 0)
		label = B_TRANSLATE("None");
	else if (chosen == kObjects)
		label = B_TRANSLATE("All of them");
	else if (chosen > 4) {
		// (too many to name)
		label = "";
		label << chosen << " " << B_TRANSLATE("chosen");
	}
	if (fObjectsField->MenuItem() != NULL)
		fObjectsField->MenuItem()->SetLabel(label.String());

	// whose choices can show: those there are
	BMenu* settings = fSettingsField->Menu();
	while (settings->CountItems() > 0)
		delete settings->RemoveItem((int32)0);
	const char* const whoseNames[1 + kWalkers] = { B_TRANSLATE("Flying Doodles"), B_TRANSLATE("Tracker dog"),
		B_TRANSLATE("Hare"), B_TRANSLATE("Frog"), B_TRANSLATE("Turtle"), B_TRANSLATE("Fetch"), B_TRANSLATE("Panda"),
		B_TRANSLATE("Elephant"), B_TRANSLATE("Swan"), B_TRANSLATE("Rubber duck"), B_TRANSLATE("Fish"),
		B_TRANSLATE("Abominable snowman"), B_TRANSLATE("Surfing gnome"), B_TRANSLATE("Surfing monkey"),
		B_TRANSLATE("BeZilla") };
	// (the flying ones together, then each of them, whose quantity can be its own; then the walking ones)
	int32 list[1 + kFlying + kWalkers];
	int32 listed = 0;
	if (_Flyers()) {
		list[listed++] = -1;
		for (int32 i = 0; i < kFlying; i++) {
			if (fObjectChosen[i])
				list[listed++] = -2 - i;
		}
	}
	for (int32 whose = 0; whose < kWalkers; whose++) {
		if (fObjectChosen[kFlying + whose])
			list[listed++] = whose;
	}
	bool found = false;
	for (int32 i = 0; i < listed; i++)
		found |= list[i] == fSettingsShown;
	if (!found)
		fSettingsShown = listed > 0 ? list[0] : -1;
	for (int32 i = 0; i < listed; i++) {
		const int32 whose = list[i];
		BMessage* message = new BMessage(kSettingsFor);
		message->AddInt32("whose", whose);
		BString name;
		if (whose <= -2) {
			name = "   ";
			name << shorts[-2 - whose];
		} else
			name = whoseNames[whose + 1];
		BMenuItem* item = new BMenuItem(name.String(), message);
		settings->AddItem(item);
		item->SetMarked(whose == fSettingsShown);
	}
	settings->SetTargetForItems(this);
	fSettingsField->SetEnabled(settings->CountItems() > 1);
	// (the quantity: that of the one chosen, or the one for all of the flying ones)
	fBirdCount->SetValue(fSettingsShown <= -2 && fSettingsShown >= -8 && fFlyCount[-2 - fSettingsShown] >= 0
		? fFlyCount[-2 - fSettingsShown] : fBirdBase);
	_ShowWalker();
	fCreatureCards->CardLayout()->SetVisibleItem((int32)(fSettingsShown >= 0 ? 1 : 0));
	if (!_Flyers() && !fLandField->IsHidden(fLandField))
		fLandField->Hide();
	else if (_Flyers() && fLandField->IsHidden(fLandField))
		fLandField->Show();
	_ShadowMenu();
	_Labels();
}


bool
SnakeDoodlesView::_Flyers() const
{
	for (int i = 0; i < kFlying; i++) {
		if (fObjectChosen[i])
			return true;
	}
	return false;
}


bool
SnakeDoodlesView::_Walkers() const
{
	for (int i = 0; i < kWalkers; i++) {
		if (fObjectChosen[kFlying + i])
			return true;
	}
	return false;
}


// the walking animal's choices into the controls
void
SnakeDoodlesView::_ShowWalker()
{
	if (fSettingsShown < 0)
		return;
	const int32* mine = fWalker[fSettingsShown];
	fWalkCount->SetValue(mine[SnakeAnimation::kCount]);
	fWalkSize->SetValue(mine[SnakeAnimation::kSize]);
	fWalkSpeed->SetValue(mine[SnakeAnimation::kSpeed]);
	// (a surfer's "looks" choice is which way it faces: 0 the way it goes, 1 turned round; the slider has two places then)
	const bool rides = fSettingsShown == 11 || fSettingsShown == 12;
	fWalkLooks->SetLimits(0, rides ? 1 : 100);
	fWalkLooks->SetValue(rides ? (mine[SnakeAnimation::kLooks] == 1 ? 1 : 0) : mine[SnakeAnimation::kLooks]);
	fWalkPeeks->SetValue(mine[SnakeAnimation::kPeeks]);
	fWalkSleeps->SetValue(mine[SnakeAnimation::kSleeps]);
	fWalkHides->SetValue(mine[SnakeAnimation::kHides]);
	BMenuItem* where = fWalkWhereField->Menu()->ItemAt(mine[SnakeAnimation::kWhere]);
	if (where != NULL)
		where->SetMarked(true);
}


// the things animated now, each of which can be given a shadow, and what the menu says while closed
void
SnakeDoodlesView::_ShadowMenu()
{
	const char* const names[3] = { B_TRANSLATE("Flying birds"), B_TRANSLATE("Walking animals"), B_TRANSLATE("Clouds") };
	const bool there[3] = { _Flyers(), _Walkers(), fObjectChosen[kObjects - 1] };
	BMenu* menu = fShadowField->Menu();
	while (menu->CountItems() > 0)
		delete menu->RemoveItem((int32)0);
	BString label;
	int32 chosen = 0;
	for (int32 i = 0; i < 3; i++) {
		if (!there[i])
			continue;
		BMessage* message = new BMessage(kShadow);
		message->AddInt32("which", i);
		BMenuItem* item = new BMenuItem(names[i], message);
		item->SetMarked(fShadowChosen[i]);
		menu->AddItem(item);
		if (fShadowChosen[i]) {
			if (chosen++ > 0)
				label << ", ";
			label << names[i];
		}
	}
	menu->SetTargetForItems(this);
	if (chosen == 0)
		label = B_TRANSLATE("Nothing");
	if (fShadowField->MenuItem() != NULL)
		fShadowField->MenuItem()->SetLabel(label.String());
	fShadowStrength->SetEnabled(chosen > 0);
}


// what the menu says while closed: the kinds chosen
void
SnakeDoodlesView::_DistortLabel()
{
	BMenu* menu = fDistortField->Menu();
	BString label;
	int32 chosen = 0;
	for (int32 i = 0; i < menu->CountItems(); i++) {
		if (!menu->ItemAt(i)->IsMarked())
			continue;
		if (chosen++ > 0)
			label << ", ";
		label << menu->ItemAt(i)->Label();
	}
	if (chosen == 0)
		label = B_TRANSLATE("Nothing");
	else if (chosen == menu->CountItems())
		label = B_TRANSLATE("All of them");
	if (fDistortField->MenuItem() != NULL)
		fDistortField->MenuItem()->SetLabel(label.String());
}


// what the menu says while closed: the places chosen
void
SnakeDoodlesView::_LandLabel()
{
	BMenu* menu = fLandField->Menu();
	BString label;
	int32 chosen = 0;
	for (int32 i = 0; i < menu->CountItems(); i++) {
		if (!menu->ItemAt(i)->IsMarked())
			continue;
		if (chosen++ > 0)
			label << ", ";
		label << menu->ItemAt(i)->Label();
	}
	if (chosen == 0)
		label = B_TRANSLATE("Nothing");
	else if (chosen == menu->CountItems())
		label = B_TRANSLATE("All of them");
	if (fLandField->MenuItem() != NULL)
		fLandField->MenuItem()->SetLabel(label.String());
}


void
SnakeDoodlesView::_Save()
{
	SnakeAnimation::Options options;
	options.showBirds = fObjectChosen[0];
	options.showDove = fObjectChosen[1];
	options.showCardinal = fObjectChosen[2];
	options.showButterfly = fObjectChosen[3];
	options.showUfo = fObjectChosen[4];
	options.showPlane = fObjectChosen[5];
	options.showPaperPlane = fObjectChosen[6];
	for (int i = 0; i < kWalkers; i++) {
		memcpy(options.walker[i], fWalker[i], sizeof(fWalker[i]));
		options.walker[i][SnakeAnimation::kShow] = fObjectChosen[kFlying + i];
	}
	options.showClouds = fObjectChosen[kObjects - 1];
	options.shadowBirds = fShadowChosen[0];
	options.shadowDog = fShadowChosen[1];
	options.shadowClouds = fShadowChosen[2];
	options.shadows = fShadowChosen[0] || fShadowChosen[1] || fShadowChosen[2];
	options.perching = fLandField->Menu()->ItemAt(0)->IsMarked();
	options.perchWindows = fLandField->Menu()->ItemAt(1)->IsMarked();
	options.perchDock = fLandField->Menu()->ItemAt(2)->IsMarked();
	options.perchScene = fLandField->Menu()->ItemAt(3)->IsMarked();
	// (greyed out without the helper: what was chosen before stays)
	SnakeAnimation::Options before;
	SnakeAnimation::Current(&before);
	options.interact = fInteractBox->Value() != 0;
	options.contrails = fContrailBox->Value() != 0;
	options.understand = fSceneBox->IsEnabled() ? fSceneBox->Value() != 0 : before.understand;
	options.birdX = fWays[0]->Value();
	options.birdY = fWays[1]->Value();
	options.birdZ = fWays[2]->Value();
	options.cloudX = fWays[3]->Value();
	options.cloudY = fWays[4]->Value();
	options.cloudZ = fWays[5]->Value();
	options.birdCount = fCountsChosen[0] ? fBirdBase : -1;
	for (int i = 0; i < 7; i++)
		options.flyCount[i] = fFlyCount[i];
	options.cloudCount = fCountsChosen[1] ? fCloudCount->Value() : -1;
	options.birdSize = fBirdSize->Value();
	options.cloudSize = fCloudSize->Value();
	options.birdSpeed = fBirdSpeed->Value();
	options.cloudSpeed = fCloudSpeed->Value();
	options.shadowStrength = fShadowStrength->Value();
	options.distortKinds = 0;
	for (int i = 0; i < 4; i++) {
		if (fDistortField->Menu()->ItemAt(i)->IsMarked())
			options.distortKinds |= 1 << i;
	}
	options.distortOn = before.distortOn;
	{
		BMenuItem* quality = fDistortQualityField->Menu()->FindMarked();
		options.distortQuality = quality != NULL ? fDistortQualityField->Menu()->IndexOf(quality) : 0;
	}
	{
		BMenuItem* start = fDistortStartField->Menu()->FindMarked();
		options.distortStart = start != NULL ? fDistortStartField->Menu()->IndexOf(start) : 0;
	}
	options.distortCount = fDistortCount->Value();
	options.distortSize = fDistortSize->Value();
	options.distortSpeed = fDistortSpeed->Value();
	options.distortStrength = fDistortStrength->Value();
	SnakeAnimation::Save(fFolder.String(), options);
	_Labels();
}


// each slider says its value; what is switched off cannot be set
void
SnakeDoodlesView::_Labels()
{
	const char* const flyNames[7] = { B_TRANSLATE("Birds"), B_TRANSLATE("Doves"), B_TRANSLATE("Cardinals"),
		B_TRANSLATE("Butterflies"), B_TRANSLATE("UFO"), B_TRANSLATE("Plane"), B_TRANSLATE("Paper plane") };
	BString quantity(B_TRANSLATE("Quantity of each"));
	if (fSettingsShown <= -2 && fSettingsShown >= -8) {
		quantity = B_TRANSLATE("Quantity of");
		quantity << " " << flyNames[-2 - fSettingsShown];
	}
	const bool surfer = fSettingsShown == 11 || fSettingsShown == 12;
	struct {
		BSlider* slider;
		const char* name;
		const char* unit;
		bool enabled;
	} const sliders[14] = {
		// (the dog sleeps and the elephant sprays; the panda and the elephant stay put; the swimmers do not peek)
		{ fWalkSleeps, fSettingsShown == 6 ? B_TRANSLATE("Sprays water") : fSettingsShown == 7 || fSettingsShown == 8
				? B_TRANSLATE("Flies away") : fSettingsShown == 9 ? B_TRANSLATE("Jumps often") : B_TRANSLATE("Lies down to sleep"),
			"%", fSettingsShown == 0 || (fSettingsShown >= 6 && fSettingsShown != 10 && fSettingsShown < 11) },
		{ fWalkHides, surfer ? B_TRANSLATE("Height above the water") : fSettingsShown == 13 ? B_TRANSLATE("Dives under")
				: B_TRANSLATE("Ducks out of sight"), "%",
			fSettingsShown >= 0 && (fSettingsShown < 7 || fSettingsShown == 10 || fSettingsShown >= 11) },
		{ fWalkCount, B_TRANSLATE("Quantity"), "", fSettingsShown >= 0 },
		{ fWalkSize, B_TRANSLATE("Size"), "%", fSettingsShown >= 0 },
		{ fWalkSpeed, B_TRANSLATE("Speed"), "%", fSettingsShown >= 0 },
		{ fWalkLooks, surfer ? B_TRANSLATE("Faces") : B_TRANSLATE("Stops to look about"), "%",
			fSettingsShown >= 0 && fSettingsShown != 9 },
		{ fWalkPeeks, surfer ? B_TRANSLATE("Board angle") : fSettingsShown == 13 ? B_TRANSLATE("Only shows its head")
				: B_TRANSLATE("Only peeks out"), "%",
			fSettingsShown >= 0 && (fSettingsShown < 7 || fSettingsShown == 10 || fSettingsShown >= 11) },
		{ fBirdSize, B_TRANSLATE("Size"), "%", _Flyers() },
		{ fCloudSize, B_TRANSLATE("Cloud size"), "%", fObjectChosen[kObjects - 1] },
		{ fBirdCount, quantity.String(), "", _Flyers() },
		{ fBirdSpeed, B_TRANSLATE("Speed"), "%", _Flyers() },
		{ fCloudCount, B_TRANSLATE("Cloud quantity"), "", fObjectChosen[kObjects - 1] },
		{ fCloudSpeed, B_TRANSLATE("Cloud speed"), "%", fObjectChosen[kObjects - 1] },
		{ fShadowStrength, B_TRANSLATE("Shadow strength"), "%",
			(_Flyers() && fShadowChosen[0]) || (_Walkers() && fShadowChosen[1])
				|| (fObjectChosen[kObjects - 1] && fShadowChosen[2]) }
	};
	fSceneBox->SetEnabled(SnakeAnimation::CanUnderstand());
#if defined(__x86_64__)
	// (the button is there while the package is not)
	if (SnakeAnimation::CanUnderstand() != fGetMapButton->IsHidden())
		SnakeAnimation::CanUnderstand() ? fGetMapButton->Hide() : fGetMapButton->Show();
#else
	if (!fGetMapButton->IsHidden())
		fGetMapButton->Hide();
#endif
	fLandField->SetEnabled(_Flyers());
	// the ways, each with the side it is set to
	const char* const names[3] = { B_TRANSLATE("Left or right"), B_TRANSLATE("Down or up"), B_TRANSLATE("Away or nearer") };
	const char* const sides[6] = { B_TRANSLATE("left"), B_TRANSLATE("right"), B_TRANSLATE("down"), B_TRANSLATE("up"),
		B_TRANSLATE("away"), B_TRANSLATE("nearer") };
	for (int i = 0; i < 6; i++) {
		const int32 value = fWays[i]->Value();
		BString label(names[i % 3]);
		label << ": ";
		if (value == 0)
			label << "0";
		else
			label << sides[(i % 3) * 2 + (value > 0)] << " " << (int32)(value > 0 ? value : -value);
		fWays[i]->SetLabel(label.String());
		fWays[i]->SetEnabled(i < 3 ? _Flyers() : fObjectChosen[kObjects - 1]);
	}
	fWalkWhereField->SetEnabled(fSettingsShown >= 0);
	// (the clouds' choices are there only when clouds are)
	if (fObjectChosen[kObjects - 1] == fCloudOptions->IsHidden(fCloudOptions))
		fObjectChosen[kObjects - 1] ? fCloudOptions->Show() : fCloudOptions->Hide();
	{
		// Wallpaper Distort: its sliders say their values, and are there to set once a kind is chosen
		struct {
			BSlider* slider;
			const char* name;
			const char* unit;
		} const distort[4] = { { fDistortCount, B_TRANSLATE("Patches at once"), "" },
			{ fDistortSize, B_TRANSLATE("Patch size"), "%" }, { fDistortSpeed, B_TRANSLATE("Speed"), "%" },
			{ fDistortStrength, B_TRANSLATE("Strength"), "%" } };
		for (int i = 0; i < 4; i++) {
			BString label(distort[i].name);
			label << ": " << distort[i].slider->Value() << distort[i].unit;
			distort[i].slider->SetLabel(label.String());
		}
		_DistortLabel();
	}
	for (int i = 0; i < 14; i++) {
		BString label(sliders[i].name);
		if (surfer && sliders[i].slider == fWalkLooks)
			label << ": " << (sliders[i].slider->Value() == 1 ? B_TRANSLATE("backwards") : B_TRANSLATE("the way it goes"));
		else if (surfer && sliders[i].slider == fWalkPeeks)
			label << ": " << (sliders[i].slider->Value() - 50) << "\xC2\xB0";	// (the board's angle: 0 is as drawn, above it the nose goes up)
		else
			label << ": " << sliders[i].slider->Value() << sliders[i].unit;
		sliders[i].slider->SetLabel(label.String());
		sliders[i].slider->SetEnabled(sliders[i].enabled);
	}
	// (what a surfer's two choices say)
	fWalkPeeks->SetToolTip(surfer ? B_TRANSLATE("The angle of the surfboard, in degrees: 0 is as it is drawn, above it the nose\ngoes up, below it down.")
		: B_TRANSLATE("How likely it only peeks out from behind, and ducks again."));
	fWalkLooks->SetToolTip(surfer ? B_TRANSLATE("Which way it faces: the way it goes, or turned round.")
		: B_TRANSLATE("How likely it stops to look about after going a while, rather than ducking out of sight."));
	fWalkHides->SetToolTip(surfer ? B_TRANSLATE("How high it rides above the water: 20 is with the board on the water, less puts it a little in,\nmore lifts it, up to 12% of its height at 100.")
		: B_TRANSLATE("How likely it ducks out of sight, now and then, after walking a while. At 0 it stays out and\nkeeps walking."));
}

}	// namespace BPrivate
