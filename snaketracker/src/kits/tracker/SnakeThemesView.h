// The "Themes" tab of the SnakeTracker settings: the shell theme the Deskbar shows in place of its own look (QNX, XP style, 11
// style, each light or dark), whether the Deskbar is hidden, and the widgets of the taskbar. The choices are kept in
// ~/config/settings/snaketracker_shell, which the Deskbar looks at and follows at once (see src/apps/deskbar/SnakeShell.cpp).
// With hDesktop running the themes are its own: this tab says so.
#ifndef SNAKE_THEMES_VIEW_H
#define SNAKE_THEMES_VIEW_H

#include <GroupView.h>
#include <String.h>

class BCheckBox;
class BFilePanel;
class BMenuField;
class BSpaceLayoutItem;
class BStringView;

namespace BPrivate {

class SnakeThemesView : public BGroupView {
public:
	SnakeThemesView();
	virtual ~SnakeThemesView();

	// the icon theme row (Icon theme, Get themes) goes at the top; NULL: none
	void SetIconThemeRow(BView* row);

	virtual void AttachedToWindow();
	virtual void WindowActivated(bool active);
	virtual void MessageReceived(BMessage* message);

private:
	enum { kThemes = 8, kWidgets = 5 };

	void _Load();
	void _Save();
	void _Show();
	void _FillMediaMenu();
	void _ChooseMediaApp(const char* signature);

	BStringView* fNote;
	BGroupView* fThemeRow;	// the picture of the icon theme row comes first here, the Theme menu after it
	BMenuField* fThemeField;
	BCheckBox* fHideDeskbar;
	BCheckBox* fWidget[kWidgets];
	BCheckBox* fFollowBar;
	BCheckBox* fFollowSelector;
	BMenuField* fCpuStyle;
	BMenuField* fWorkspaceStyle;
	BMenuField* fMediaField;	// the QNX themes' CD Player: the program it controls
	BFilePanel* fMediaPanel;
	BString fMediaApp;		// its signature as chosen (empty: SuperMusicThingy, else MediaPlayer)

	int32 fTheme;
	bool fHide[kThemes];
	int32 fWidgets[kThemes];
	bool fLoading;
};

}	// namespace BPrivate

#endif	// SNAKE_THEMES_VIEW_H
