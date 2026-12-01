// The "Animated Doodles" tab of the SnakeTracker settings (see SnakeDoodlesView.h).
#include "SnakeDoodlesView.h"

#include <Catalog.h>
#include <CheckBox.h>
#include <LayoutBuilder.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <Slider.h>
#include <StringList.h>
#include <StringView.h>

#include "SnakeAnimation.h"

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "SnakeDoodlesView"

namespace BPrivate {

static const uint32 kEffect = 'adEf';
static const uint32 kSwitched = 'adSw';
static const uint32 kSlid = 'adSl';
static const uint32 kShadowsSwitched = 'adSh';
static const uint32 kCreature = 'adCr';
static const uint32 kBirdNumber = 'adBn';
static const uint32 kCloudNumber = 'adCn';


static BSlider*
Slider(const char* name, int32 least, int32 most, uint32 what)
{
	BSlider* slider = new BSlider(name, "", new BMessage(what), least, most, B_HORIZONTAL);
	slider->SetModificationMessage(new BMessage(what));
	slider->SetExplicitMinSize(BSize(180, B_SIZE_UNSET));
	return slider;
}


SnakeDoodlesView::SnakeDoodlesView()
	:
	BGroupView("doodles", B_VERTICAL)
{
	fCountsChosen[0] = fCountsChosen[1] = false;
	fEffectField = new BMenuField("effect", B_TRANSLATE("Animated wallpaper:"), new BPopUpMenu("effects"));
	BStringView* help = new BStringView("", "[?]");
	help->SetToolTip(B_TRANSLATE("Moving pictures over the Desktop's wallpaper, behind the icons.\n"
		"Scenes of your own go in folders in\n~/config/settings/AnimatedWallpapers, each with a scene.info\n"
		"file and a folder of numbered PNG frames for each moving piece."));

	BPopUpMenu* creatures = new BPopUpMenu("creatures");
	const char* const names[2] = { B_TRANSLATE("Bird"), B_TRANSLATE("Mail daemon dove") };
	for (int32 i = 0; i < 2; i++) {
		BMessage* choice = new BMessage(kCreature);
		choice->AddInt32("creature", i);
		creatures->AddItem(new BMenuItem(names[i], choice));
	}
	fCreatureField = new BMenuField("creature", B_TRANSLATE("Creature:"), creatures);

	fBirdsBox = new BCheckBox("birds", B_TRANSLATE("Show birds"), new BMessage(kSwitched));
	fCloudsBox = new BCheckBox("clouds", B_TRANSLATE("Show clouds"), new BMessage(kSwitched));
	fShadowsBox = new BCheckBox("shadows", B_TRANSLATE("Show shadows of flying objects"),
		new BMessage(kShadowsSwitched));
	fShadowsBox->SetToolTip(B_TRANSLATE("Birds and clouds cast a soft shadow where the wallpaper is not open sky.\n"
		"The sky is guessed from the picture's colors, so some pictures suit this better than others."));
	fPerchingBox = new BCheckBox("perching", B_TRANSLATE("Birds rest on Desktop icons"), new BMessage(kSwitched));
	fPerchingBox->SetToolTip(B_TRANSLATE("Now and then a bird flies down to an icon, sits on it for 15, 30 or 60 seconds\n"
		"and flies off again. Two may share an icon."));
	fWindowsBox = new BCheckBox("perch windows", B_TRANSLATE("Birds rest on window frames"), new BMessage(kSwitched));
	fWindowsBox->SetToolTip(B_TRANSLATE("On the top of a window, and with it as it is moved. Birds show only over\n"
		"the Desktop, so there must be room above the window with no other window there."));
	fDockBox = new BCheckBox("perch dock", B_TRANSLATE("Birds rest on hDesktop icons"), new BMessage(kSwitched));
	fDockBox->SetToolTip(B_TRANSLATE("On the icons of hDesktop's dock. They leave when the pointer comes to it."));
	fBirdCount = Slider("bird count", 0, 30, kBirdNumber);
	fBirdSpeed = Slider("bird speed", 10, 300, kSlid);
	fCloudCount = Slider("cloud count", 0, 30, kCloudNumber);
	fCloudSpeed = Slider("cloud speed", 10, 300, kSlid);
	static const char* const kWayNames[6] = { "bird x", "bird y", "bird z", "cloud x", "cloud y", "cloud z" };
	for (int i = 0; i < 6; i++)
		fWays[i] = Slider(kWayNames[i], -100, 100, kSlid);
	fBirdSize = Slider("bird size", 25, 200, kSlid);
	fCloudSize = Slider("cloud size", 25, 200, kSlid);
	fShadowStrength = Slider("shadow strength", 0, 100, kSlid);
	fShadowStrength->SetToolTip(B_TRANSLATE("Higher: more of the wallpaper takes shadows, and they are darker."));

	fOptions = new BGroupView("options", B_VERTICAL);
	BLayoutBuilder::Group<>(fOptions, B_VERTICAL, B_USE_SMALL_SPACING)
		.AddGroup(B_HORIZONTAL)
			.Add(fCreatureField)
			.AddGlue()
			.End()
		.AddStrut(B_USE_SMALL_SPACING)
		.AddGrid(B_USE_DEFAULT_SPACING, B_USE_SMALL_SPACING)
			.Add(fBirdsBox, 0, 0)
			.Add(fCloudsBox, 1, 0)
			.Add(fBirdCount, 0, 1)
			.Add(fCloudCount, 1, 1)
			.Add(fBirdSize, 0, 2)
			.Add(fCloudSize, 1, 2)
			.Add(fBirdSpeed, 0, 3)
			.Add(fCloudSpeed, 1, 3)
			.Add(fWays[0], 0, 4)
			.Add(fWays[3], 1, 4)
			.Add(fWays[1], 0, 5)
			.Add(fWays[4], 1, 5)
			.Add(fWays[2], 0, 6)
			.Add(fWays[5], 1, 6)
			.End()
		.AddStrut(B_USE_SMALL_SPACING)
		.Add(fPerchingBox)
		.Add(fWindowsBox)
		.Add(fDockBox)
		.AddStrut(B_USE_SMALL_SPACING)
		.Add(fShadowsBox)
		.Add(fShadowStrength);

	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
		.SetInsets(B_USE_WINDOW_INSETS)
		.AddGroup(B_HORIZONTAL)
			.Add(fEffectField)
			.Add(help)
			.AddGlue()
			.End()
		.Add(fOptions)
		.AddGlue();
	_Labels();
}


void
SnakeDoodlesView::AttachedToWindow()
{
	BGroupView::AttachedToWindow();
	BControl* const controls[19] = { fBirdSize, fCloudSize, fBirdsBox, fCloudsBox, fShadowsBox, fPerchingBox,
		fWindowsBox, fDockBox, fBirdCount,
		fBirdSpeed, fCloudCount, fCloudSpeed, fShadowStrength, fWays[0], fWays[1], fWays[2], fWays[3], fWays[4], fWays[5] };
	for (int i = 0; i < 19; i++)
		controls[i]->SetTarget(this);
	fCreatureField->Menu()->SetTargetForItems(this);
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
			options.birdCount = options.cloudCount = -1;
			SnakeAnimation::Save(folder, options);
			_Show();
			break;
		}

		case kCreature:
			_Save();
			break;

		case kBirdNumber:
			fCountsChosen[0] = true;
			_Save();
			break;

		case kCloudNumber:
			fCountsChosen[1] = true;
			_Save();
			break;

		case kShadowsSwitched:
			// (switched on with no strength, it would show nothing)
			if (fShadowsBox->Value() != 0 && fShadowStrength->Value() == 0)
				fShadowStrength->SetValue(50);
			_Save();
			break;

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
	menu->SetTargetForItems(this);
}


// the controls as the choices are; those for birds and clouds only for a scene that has them
void
SnakeDoodlesView::_Show()
{
	SnakeAnimation::Options options;
	fFolder = SnakeAnimation::Current(&options);
	_FillEffects();
	int32 birds = 0, clouds = 0;
	if (fFolder.Length() > 0)
		SnakeAnimation::Counts(fFolder.String(), birds, clouds);
	const bool wanted = birds + clouds > 0;
	if (wanted && fOptions->IsHidden(fOptions))
		fOptions->Show();
	else if (!wanted && !fOptions->IsHidden(fOptions))
		fOptions->Hide();
	fCountsChosen[0] = options.birdCount >= 0;
	fCountsChosen[1] = options.cloudCount >= 0;
	fBirdsBox->SetValue(options.showBirds != 0);
	fCloudsBox->SetValue(options.showClouds != 0);
	fShadowsBox->SetValue(options.shadows != 0);
	fPerchingBox->SetValue(options.perching != 0);
	fWindowsBox->SetValue(options.perchWindows != 0);
	fDockBox->SetValue(options.perchDock != 0);
	const int32 ways[6] = { options.birdX, options.birdY, options.birdZ, options.cloudX, options.cloudY, options.cloudZ };
	for (int i = 0; i < 6; i++)
		fWays[i]->SetValue(ways[i]);
	fBirdCount->SetValue(options.birdCount >= 0 ? options.birdCount : min_c(birds, 30));
	fCloudCount->SetValue(options.cloudCount >= 0 ? options.cloudCount : min_c(clouds, 30));
	BMenuItem* creature = fCreatureField->Menu()->ItemAt(options.birdCreature);
	if (creature != NULL)
		creature->SetMarked(true);
	fBirdSize->SetValue(options.birdSize);
	fCloudSize->SetValue(options.cloudSize);
	fBirdSpeed->SetValue(options.birdSpeed);
	fCloudSpeed->SetValue(options.cloudSpeed);
	fShadowStrength->SetValue(options.shadowStrength);
	_Labels();
}


void
SnakeDoodlesView::_Save()
{
	SnakeAnimation::Options options;
	options.showBirds = fBirdsBox->Value() != 0;
	options.showClouds = fCloudsBox->Value() != 0;
	options.shadows = fShadowsBox->Value() != 0;
	options.perching = fPerchingBox->Value() != 0;
	options.perchWindows = fWindowsBox->Value() != 0;
	options.perchDock = fDockBox->Value() != 0;
	options.birdX = fWays[0]->Value();
	options.birdY = fWays[1]->Value();
	options.birdZ = fWays[2]->Value();
	options.cloudX = fWays[3]->Value();
	options.cloudY = fWays[4]->Value();
	options.cloudZ = fWays[5]->Value();
	options.birdCount = fCountsChosen[0] ? fBirdCount->Value() : -1;
	options.cloudCount = fCountsChosen[1] ? fCloudCount->Value() : -1;
	options.birdCreature = max_c((int32)0,
		fCreatureField->Menu()->IndexOf(fCreatureField->Menu()->FindMarked()));
	options.birdSize = fBirdSize->Value();
	options.cloudSize = fCloudSize->Value();
	options.birdSpeed = fBirdSpeed->Value();
	options.cloudSpeed = fCloudSpeed->Value();
	options.shadowStrength = fShadowStrength->Value();
	SnakeAnimation::Save(fFolder.String(), options);
	_Labels();
}


// each slider says its value; what is switched off cannot be set
void
SnakeDoodlesView::_Labels()
{
	struct {
		BSlider* slider;
		const char* name;
		const char* unit;
		bool enabled;
	} const sliders[7] = {
		{ fBirdSize, B_TRANSLATE("Bird size"), "%", fBirdsBox->Value() != 0 },
		{ fCloudSize, B_TRANSLATE("Cloud size"), "%", fCloudsBox->Value() != 0 },
		{ fBirdCount, B_TRANSLATE("Bird quantity"), "", fBirdsBox->Value() != 0 },
		{ fBirdSpeed, B_TRANSLATE("Bird speed"), "%", fBirdsBox->Value() != 0 },
		{ fCloudCount, B_TRANSLATE("Cloud quantity"), "", fCloudsBox->Value() != 0 },
		{ fCloudSpeed, B_TRANSLATE("Cloud speed"), "%", fCloudsBox->Value() != 0 },
		{ fShadowStrength, B_TRANSLATE("Shadow strength"), "%", fShadowsBox->Value() != 0 }
	};
	fCreatureField->SetEnabled(fBirdsBox->Value() != 0);
	fPerchingBox->SetEnabled(fBirdsBox->Value() != 0);
	fWindowsBox->SetEnabled(fBirdsBox->Value() != 0);
	fDockBox->SetEnabled(fBirdsBox->Value() != 0);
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
		fWays[i]->SetEnabled((i < 3 ? fBirdsBox : fCloudsBox)->Value() != 0);
	}
	for (int i = 0; i < 7; i++) {
		BString label(sliders[i].name);
		label << ": " << sliders[i].slider->Value() << sliders[i].unit;
		sliders[i].slider->SetLabel(label.String());
		sliders[i].slider->SetEnabled(sliders[i].enabled);
	}
}

}	// namespace BPrivate
