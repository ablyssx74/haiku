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

	fBirdsBox = new BCheckBox("birds", B_TRANSLATE("Show birds"), new BMessage(kSwitched));
	fCloudsBox = new BCheckBox("clouds", B_TRANSLATE("Show clouds"), new BMessage(kSwitched));
	fShadowsBox = new BCheckBox("shadows", B_TRANSLATE("Show shadows of flying objects"), new BMessage(kSwitched));
	fShadowsBox->SetToolTip(B_TRANSLATE("Birds and clouds cast a soft shadow where the wallpaper is not open sky.\n"
		"The sky is guessed from the picture's colors, so some pictures suit this better than others."));
	fPerchingBox = new BCheckBox("perching", B_TRANSLATE("Birds rest on Desktop icons"), new BMessage(kSwitched));
	fPerchingBox->SetToolTip(B_TRANSLATE("Now and then a bird flies down to an icon, sits on it for about ten seconds\n"
		"and flies off again."));
	fBirdCount = Slider("bird count", 0, 30, kBirdNumber);
	fBirdSpeed = Slider("bird speed", 10, 300, kSlid);
	fCloudCount = Slider("cloud count", 0, 30, kCloudNumber);
	fCloudSpeed = Slider("cloud speed", 10, 300, kSlid);
	fShadowStrength = Slider("shadow strength", 0, 100, kSlid);
	fShadowStrength->SetToolTip(B_TRANSLATE("Higher: more of the wallpaper takes shadows, and they are darker."));

	fOptions = new BGroupView("options", B_VERTICAL);
	BLayoutBuilder::Group<>(fOptions, B_VERTICAL, B_USE_SMALL_SPACING)
		.Add(fBirdsBox)
		.Add(fCloudsBox)
		.Add(fShadowsBox)
		.Add(fPerchingBox)
		.AddStrut(B_USE_SMALL_SPACING)
		.Add(fBirdCount)
		.Add(fBirdSpeed)
		.Add(fCloudCount)
		.Add(fCloudSpeed)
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
	BControl* const controls[9] = { fBirdsBox, fCloudsBox, fShadowsBox, fPerchingBox, fBirdCount, fBirdSpeed, fCloudCount,
		fCloudSpeed, fShadowStrength };
	for (int i = 0; i < 9; i++)
		controls[i]->SetTarget(this);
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

		case kBirdNumber:
			fCountsChosen[0] = true;
			_Save();
			break;

		case kCloudNumber:
			fCountsChosen[1] = true;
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
	fBirdCount->SetValue(options.birdCount >= 0 ? options.birdCount : min_c(birds, 30));
	fCloudCount->SetValue(options.cloudCount >= 0 ? options.cloudCount : min_c(clouds, 30));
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
	options.birdCount = fCountsChosen[0] ? fBirdCount->Value() : -1;
	options.cloudCount = fCountsChosen[1] ? fCloudCount->Value() : -1;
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
	} const sliders[5] = {
		{ fBirdCount, B_TRANSLATE("Bird quantity"), "", fBirdsBox->Value() != 0 },
		{ fBirdSpeed, B_TRANSLATE("Bird speed"), "%", fBirdsBox->Value() != 0 },
		{ fCloudCount, B_TRANSLATE("Cloud quantity"), "", fCloudsBox->Value() != 0 },
		{ fCloudSpeed, B_TRANSLATE("Cloud speed"), "%", fCloudsBox->Value() != 0 },
		{ fShadowStrength, B_TRANSLATE("Shadow detection strength"), "%", fShadowsBox->Value() != 0 }
	};
	fPerchingBox->SetEnabled(fBirdsBox->Value() != 0);
	for (int i = 0; i < 5; i++) {
		BString label(sliders[i].name);
		label << ": " << sliders[i].slider->Value() << sliders[i].unit;
		sliders[i].slider->SetLabel(label.String());
		sliders[i].slider->SetEnabled(sliders[i].enabled);
	}
}

}	// namespace BPrivate
