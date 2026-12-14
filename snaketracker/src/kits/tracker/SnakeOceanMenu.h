// "Animated Desktop": the ocean theme. Its first piece is the Desktop's right-click menu: BeZilla surfaces beside the pointer
// and the choices rise as bubbles around it ("More..." opens the Desktop's usual menu, with all of it). Chosen in
// SnakeTracker's settings, tab "Animated Desktop"; off unless chosen. (64-bit Haiku only.)
#ifndef SNAKE_OCEAN_MENU_H
#define SNAKE_OCEAN_MENU_H

#include <GroupView.h>
#include <Messenger.h>
#include <Point.h>

class BCheckBox;

namespace BPrivate {

// sent to the Desktop's window by the bubble "More...": the usual menu, at "where" (screen)
const uint32 kSnakeOceanMore = 'SnOm';

namespace SnakeOceanMenu {

bool Enabled();
void SetEnabled(bool on);
// shows the bubble menu at `where` (screen) for the Desktop; false: it cannot be shown (the usual menu is to open)
bool Show(BPoint where, const BMessenger& window, const BMessenger& poseView);

}	// namespace SnakeOceanMenu

// the tab "Animated Desktop" of SnakeTracker's settings
class SnakeOceanView : public BGroupView {
public:
	SnakeOceanView();
	virtual void AttachedToWindow();
	virtual void MessageReceived(BMessage* message);

private:
	BCheckBox* fPierBox;
	BCheckBox* fMenuBox;
};

}	// namespace BPrivate

#endif
