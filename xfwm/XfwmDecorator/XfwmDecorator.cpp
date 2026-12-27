#include "XfwmDecorator.h"

#include <algorithm>
#include <dlfcn.h>
#include <new>
#include <string.h>

#include <WindowPrivate.h>

#include <Autolock.h>

#include <Entry.h>
#include <FindDirectory.h>
#include <Locker.h>
#include <Path.h>
#include <Region.h>

#include "Desktop.h"
#include "DesktopListener.h"
#include "Window.h"
#include "DesktopSettings.h"
#include "DrawingEngine.h"
#include "DrawState.h"
#include "ServerBitmap.h"


// #pragma mark - the hover listener


// app_server tells a decorator nothing while the pointer merely moves over it, so the buttons could not light up
// under the pointer. Every mouse event goes to the desktop's listeners though, and a decorator add-on may bring
// one: this one finds the button under the pointer and tells the window's decorator.
class XfwmHoverListener : public DesktopListener {
public:
	XfwmHoverListener()
		:
		fDesktop(NULL),
		fWindow(NULL),
		fTab(-1),
		fButton(-1),
		fEnabled(true),
		fLastCheck(0)
	{
	}

	virtual int32 Identifier() { return 'XfHv'; }

	virtual void ListenerRegistered(Desktop* desktop) { fDesktop = desktop; }
	virtual void ListenerUnregistered() { fDesktop = NULL; fWindow = NULL; }

	virtual bool HandleMessage(Window*, BPrivate::LinkReceiver&, BPrivate::LinkSender&) { return false; }

	virtual void WindowAdded(Window*) {}
	virtual void WindowRemoved(Window* window) { _Clear(window); }

	virtual bool KeyPressed(uint32, int32, int32) { return false; }

	virtual void MouseEvent(BMessage* message)
	{
		if (fDesktop == NULL)
			return;

		// On unless the file ~/config/settings/xfwm_decorators_no_hover exists (the xfwm-hover command makes and
		// removes it); looked for once a second. Turned off, the button that was lit goes back to normal.
		if (!_Enabled()) {
			if (fWindow != NULL) {
				_Set(fWindow, -1, -1);
				fWindow = NULL;
				fTab = -1;
				fButton = -1;
			}
			return;
		}
		if (message->what != B_MOUSE_MOVED && message->what != B_MOUSE_DOWN && message->what != B_MOUSE_UP)
			return;

		BPoint where;
		if (message->FindPoint("where", &where) != B_OK)
			return;
		int32 buttons = 0;
		message->FindInt32("buttons", &buttons);

		// a button being pressed is the window behaviour's business (the pressed picture), not ours
		Window* window = buttons == 0 ? fDesktop->WindowAt(where) : NULL;
		int32 tab = -1, button = -1;
		if (window != NULL) {
			XfwmDecorator* decorator = dynamic_cast<XfwmDecorator*>(window->Decorator());
			if (decorator != NULL) {
				switch (decorator->RegionAt(where, tab)) {
					case Decorator::REGION_CLOSE_BUTTON:
						button = kButtonClose;
						break;
					case Decorator::REGION_ZOOM_BUTTON:
						button = kButtonMaximize;
						break;
					case Decorator::REGION_MINIMIZE_BUTTON:
						button = kButtonHide;
						break;
					default:
						break;
				}
			}
			if (button < 0)
				tab = -1;
		}

		if (window == fWindow && tab == fTab && button == fButton)
			return;

		// off the old button (and off the old window), then onto the new
		if (fWindow != NULL)
			_Set(fWindow, -1, -1);
		if (window != NULL && button >= 0)
			_Set(window, tab, button);
		fWindow = button >= 0 ? window : NULL;
		fTab = button >= 0 ? tab : -1;
		fButton = button;
	}

	virtual void MouseDown(Window*, BMessage*, const BPoint&) {}
	virtual void MouseUp(Window*, BMessage*, const BPoint&) {}
	virtual void MouseMoved(Window*, BMessage*, const BPoint&) {}

	virtual void WindowMoved(Window* window)
	{
		_Clear(window);
		_RedrawBarAfterMove(window);
	}
	virtual void WindowResized(Window* window) { _Clear(window); }
	virtual void WindowActivated(Window*) {}
	virtual void WindowSentBehind(Window*, Window*) {}
	virtual void WindowWorkspacesChanged(Window*, uint32) {}
	virtual void WindowHidden(Window* window, bool) { _Clear(window); }
	virtual void WindowMinimized(Window* window, bool) { _Clear(window); }

	virtual void WindowTabLocationChanged(Window*, float, bool) {}
	virtual void SizeLimitsChanged(Window*, int32, int32, int32, int32) {}
	virtual void WindowLookChanged(Window* window, window_look) { _Clear(window); }
	virtual void WindowFeelChanged(Window*, window_feel) {}

	virtual bool SetDecoratorSettings(Window*, const BMessage&) { return false; }
	virtual void GetDecoratorSettings(Window*, BMessage&) {}

private:
	bool _Enabled()
	{
		bigtime_t now = system_time();
		if (now - fLastCheck > 1000000 || fLastCheck == 0) {
			fLastCheck = now;
			BPath path;
			fEnabled = !(find_directory(B_USER_SETTINGS_DIRECTORY, &path) == B_OK
				&& path.Append("xfwm_decorators_no_hover") == B_OK && BEntry(path.Path()).Exists());
		}
		return fEnabled;
	}

	// the window the pointer was over changed or went away under it
	void _Clear(Window* window)
	{
		if (window == fWindow) {
			fWindow = NULL;
			fTab = -1;
			fButton = -1;
		}
	}

	// Redraws what the hover changed the way the window redraws its border: clipped to what is visible of it,
	// without showing every step, then the result copied to the screen.
	void _Set(Window* window, int32 tab, int32 button)
	{
		XfwmDecorator* decorator = dynamic_cast<XfwmDecorator*>(window->Decorator());
		if (decorator == NULL)
			return;

		BRegion* dirty = new(std::nothrow) BRegion;
		if (dirty == NULL)
			return;
		decorator->SetHover(tab, button, dirty);
		_DrawBorder(window, decorator, dirty);
		delete dirty;
	}

	// A window that has just been moved after its tabs or its focus changed: its bar was moved as pictures of the old
	// one (the desktop copies what it can instead of drawing it again), so the bar is drawn whole again.
	void _RedrawBarAfterMove(Window* window)
	{
		XfwmDecorator* decorator = dynamic_cast<XfwmDecorator*>(window->Decorator());
		if (decorator == NULL || !decorator->TakeRedrawAfterMove())
			return;

		BRegion* dirty = new(std::nothrow) BRegion;
		if (dirty == NULL)
			return;
		window->GetBorderRegion(dirty);
		_DrawBorder(window, decorator, dirty);
		delete dirty;
	}

	// draws the decorator in \a dirty, clipped to what is visible of the window's border, and shows it
	void _DrawBorder(Window* window, XfwmDecorator* decorator, BRegion* dirty)
	{
		if (dirty->CountRects() > 0) {
			BRegion* border = new(std::nothrow) BRegion;
			if (border != NULL) {
				window->GetBorderRegion(border);
				border->IntersectWith(&window->VisibleRegion());
				dirty->IntersectWith(border);
				delete border;
			}

			DrawingEngine* engine = decorator->GetDrawingEngine();
			if (dirty->CountRects() > 0 && engine != NULL && engine->LockParallelAccess()) {
				engine->ConstrainClippingRegion(dirty);
				bool copyToFront = engine->CopyToFrontEnabled();
				engine->SetCopyToFrontEnabled(false);
				decorator->Draw(dirty->Frame());
				engine->SetCopyToFrontEnabled(copyToFront);
				engine->CopyToFront(*dirty);
				window->ServerWindow()->ResyncDrawState();
				engine->UnlockParallelAccess();
			}
		}
	}

	Desktop*	fDesktop;
	Window*		fWindow;
	int32		fTab;
	int32		fButton;
	bool		fEnabled;
	bigtime_t	fLastCheck;
};


// #pragma mark - XfwmDecorAddOn


XfwmDecorAddOn::XfwmDecorAddOn(image_id id, const char* name)
	:
	DecorAddOn(id, name)
{
	// "Xfwm-<theme>" is the file name; <theme> is the theme folder
	BString themeName(name);
	if (themeName.IFindFirst("xfwm-") == 0)
		themeName.Remove(0, 5);
	fTheme.Load(themeName.String());
}


// app_server asks each Desktop's decorator for that desktop's listeners
void
XfwmDecorAddOn::AllocateDesktopListeners(Desktop* desktop,
	DesktopListenerList& listeners)
{
	// The hover listener reads app_server's Window and ServerWindow objects through the inline functions of the headers
	// this add-on was built with. An app_server with its own compositor (Looncraz's, which has
	// BPrivate::is_compositing_enabled() in libbe) lays those objects out differently, and the listener crashed it
	// when a window moved. There the buttons do not light up under the pointer, but nothing crashes.
	if (dlsym(RTLD_DEFAULT, "_ZN8BPrivate22is_compositing_enabledEv") == NULL)
		listeners.AddItem(new(std::nothrow) XfwmHoverListener());
}


status_t
XfwmDecorAddOn::InitCheck() const
{
	return fTheme.IsValid() ? B_OK : B_ERROR;
}


Decorator*
XfwmDecorAddOn::_AllocateDecorator(DesktopSettings& settings, BRect rect, Desktop* desktop)
{
	return new(std::nothrow) XfwmDecorator(settings, rect, desktop, &fTheme);
}


// #pragma mark - XfwmDecorator


// The Deskbar makes its Be menu as high as a window's tab, which it asks the decorator for. A theme's title bar
// artwork can be much taller than a title (35 pixels in b6, 42 in kde), and the Deskbar's menu bar then grows
// with it: the tab height reported is the one the default decorator would have for the same font.
bool
XfwmDecorator::GetSettings(BMessage* settings) const
{
	if (!Decorator::GetSettings(settings))
		return false;

	BRect tab;
	if (settings->FindRect("tab frame", &tab) == B_OK) {
		font_height fontHeight;
		fDrawState.Font().GetHeight(fontHeight);
		float limit = ceilf(fontHeight.ascent + fontHeight.descent + 7);
		if (tab.Height() > limit) {
			tab.bottom = tab.top + limit;
			settings->ReplaceRect("tab frame", tab);
		}
	}
	// How far above the window the bar shows beside the tabs (the themes' pictures leave different amounts of it
	// clear): SnakeTracker's animated wallpaper lets birds sit there.
	if (_HasTab() && !_IsModal() && fTopTab != NULL) {
		BarLayout bar;
		_ComputeBar(bar);
		const bool active = _Active(fTopTab);
		const XfwmImage& rest = fTheme->Title(bar.restStart < bar.topRightX ? 4 : 2, active);
		if (rest.IsValid()) {
			settings->AddFloat("snake:bar rise",
				std::max(0.0f, fFrame.top - (bar.y + rest.OpaqueBounds().top)));
		}
	}
	return true;
}


// a dark desktop gets dark borders: the theme's symbolic colours come from the desktop's, and the pictures are
// loaded again when those changed
static BLocker sPaletteLock("xfwm palette");


static void
UpdatePalette(XfwmTheme* theme, DesktopSettings& settings)
{
	rgb_color panel = settings.UIColor(B_PANEL_BACKGROUND_COLOR);
	bool dark = (panel.red * 299 + panel.green * 587 + panel.blue * 114) / 1000 < 128;
	// (windows of several programs can be made at once: only one of them loads the shared pictures, the others wait)
	BAutolock locker(sPaletteLock);
	if (XfwmTheme::SetDarkPalette(dark, settings.UIColor(B_WINDOW_TAB_COLOR),
			settings.UIColor(B_WINDOW_INACTIVE_TAB_COLOR), panel)) {
		theme->Reload();
	}
}


void
XfwmDecorator::UpdateColors(DesktopSettings& settings)
{
	SATDecorator::UpdateColors(settings);
	UpdatePalette(const_cast<XfwmTheme*>(fTheme), settings);
}


XfwmDecorator::XfwmDecorator(DesktopSettings& settings, BRect frame, Desktop* desktop, const XfwmTheme* theme)
	:
	SATDecorator(settings, frame, desktop),
	fTheme(theme),
	fHoverTab(-1),
	fHoverButton(-1),
	fRedrawAfterMove(false)
{
	UpdatePalette(const_cast<XfwmTheme*>(fTheme), settings);
}


XfwmDecorator::~XfwmDecorator()
{
}


bool
XfwmDecorator::_HasTab() const
{
	if (fTopTab == NULL)
		return false;
	return fTopTab->look == B_TITLED_WINDOW_LOOK || fTopTab->look == B_DOCUMENT_WINDOW_LOOK
		|| fTopTab->look == B_FLOATING_WINDOW_LOOK;
}


bool
XfwmDecorator::_IsModal() const
{
	return fTopTab != NULL && fTopTab->look == B_MODAL_WINDOW_LOOK;
}


bool
XfwmDecorator::_IsBordered() const
{
	return fTopTab != NULL && fTopTab->look == B_BORDERED_WINDOW_LOOK;
}


int32
XfwmDecorator::_IndexOf(Decorator::Tab* tab) const
{
	for (int32 i = 0; i < fTabList.CountItems(); i++) {
		if (fTabList.ItemAt(i) == tab)
			return i;
	}
	return -1;
}


// The tab can't be slid (and so a stack's tabs can't be dragged into a new order): the title bar is part
// of the theme's artwork. When a slide ends, the layout is redone, as TabDecorator does.
bool
XfwmDecorator::_SetTabLocation(Decorator::Tab* tab, float location, bool isShifting, BRegion* updateRegion)
{
	if (_HasTab() && CountTabs() > 1 && !isShifting) {
		_DoTabLayout();
		if (updateRegion != NULL)
			updateRegion->Include(fTitleBarRect);
		return true;
	}
	return false;
}


bool
XfwmDecorator::_MoveTab(int32 from, int32 to, bool isMoving, BRegion* updateRegion)
{
	return false;
}


void
XfwmDecorator::_SetFocus(Decorator::Tab* tab)
{
	tab->buttonFocus = IsFocus(tab)
		|| ((tab->look == B_FLOATING_WINDOW_LOOK) && (tab->flags & B_AVOID_FOCUS) != 0);

	if (_HasTab() && tab != NULL) {
		// the active and inactive pictures differ, and only the focused tab has buttons
		_DoTabLayout();
		_InvalidateFootprint();
		fRedrawAfterMove = true;
	}
}


// #pragma mark - layout


void
XfwmDecorator::_DoLayout()
{
	if (_IsModal()) {
		// no title bar: a border all the way round, the top one made from the bottom border turned over
		const bool active = _Active(fTopTab);
		const int32 bw = fTheme->BorderWidth();
		fBorderWidth = bw;
		fResizeKnobSize = 18;
		fBorderResizeLength = 22;

		fLeftBorder.Set(fFrame.left - bw, fFrame.top, fFrame.left - 1, fFrame.bottom);
		fRightBorder.Set(fFrame.right + 1, fFrame.top, fFrame.right + bw, fFrame.bottom);
		fTopBorder.Set(fFrame.left - bw, fFrame.top - bw, fFrame.right + bw, fFrame.top - 1);
		fBottomBorder.Set(fFrame.left - bw, fFrame.bottom + 1, fFrame.right + bw, fFrame.bottom + bw);
		fResizeRect.Set(0, 0, -1, -1);

		for (int32 i = 0; i < fTabList.CountItems(); i++)
			fTabList.ItemAt(i)->tabRect.Set(0, 0, -1, -1);
		fTitleBarRect.Set(0, 0, -1, -1);
		fTabsRegion.MakeEmpty();

		const int32 x0 = (int32)fFrame.left - fTheme->Left(active).Width();
		const int32 frameEnd = (int32)fFrame.right + 1 + fTheme->Right(active).Width();
		const int32 top = (int32)fFrame.top - fTheme->TopFrame(active).Height();
		fBorderRect.Set(x0, top, frameEnd - 1, fFrame.bottom + fTheme->Bottom(active).Height());
		return;
	}

	if (!_HasTab()) {
		SATDecorator::_DoLayout();
		return;
	}

	const int32 bw = fTheme->BorderWidth();
	fBorderWidth = bw;
	fResizeKnobSize = 18;
	fBorderResizeLength = 22;

	fLeftBorder.Set(fFrame.left - bw, fFrame.top, fFrame.left - 1, fFrame.bottom);
	fRightBorder.Set(fFrame.right + 1, fFrame.top, fFrame.right + bw, fFrame.bottom);
	fBottomBorder.Set(fFrame.left - bw, fFrame.bottom + 1, fFrame.right + bw, fFrame.bottom + bw);
	fTopBorder.Set(0, 0, -1, -1);
		// the title bar is the top border

	if (fTopTab->look == B_DOCUMENT_WINDOW_LOOK) {
		fResizeRect.Set(fBottomBorder.right - fResizeKnobSize, fBottomBorder.bottom - fResizeKnobSize,
			fBottomBorder.right, fBottomBorder.bottom);
	} else
		fResizeRect.Set(0, 0, -1, -1);

	_DoTabLayout();

	fBorderRect = BRect(fFrame.left - bw - fTheme->LeftMargin(), fFrame.top - fTheme->TitleHeight(),
		fFrame.right + bw + 1, fBottomBorder.bottom + 1);
}


// The picture for the end of a tab: the tabs of a stack that are not the last one end without the bar's band, and the
// last one, when it is not the front one in an active window, has the band of the bar that goes on from it
const XfwmImage&
XfwmDecorator::_EndOf(int32 index, int32 count, bool active, bool stacked) const
{
	if (stacked && index < count - 1)
		return fTheme->TabEnd(active);
	if (stacked && !active && _Active(fTopTab))
		return fTheme->TabEndOnActiveBar();
	return fTheme->Title(3, active);
}


int32
XfwmDecorator::_StackOverlap() const
{
	return fTheme->StackedTabs() && fTabList.CountItems() > 1 ? fTheme->StackOverlap() : 0;
}


// A tab after the first has its left end close to the tab before it, so its left button gets a little room from that
// (and the title moves along)
int32
XfwmDecorator::_LeftGap(int32 index) const
{
	return index > 0 && fTheme->ButtonsInTab() ? 3 : 0;
}


// How far from the tab's left end its title starts, when it is not the first tab: past the left buttons, which sit
// _LeftGap() in from the end, and at least where the pictures of the end leave room.
int32
XfwmDecorator::_TabTextStart(Decorator::Tab* tab, int32 index) const
{
	const int32 before = fTheme->Title(0, true).Width() + fTheme->Title(1, true).Width();
	const int32 gap = _LeftGap(index);
	int32 start = before + gap;

	const BString layout = fTheme->ButtonLayout();
	int32 divider = layout.FindFirst('|');
	if (!fTheme->ButtonsInTab() || divider < 0 || tab == NULL)
		return start;
	int32 count = 0;
	for (int32 i = 0; i < divider; i++) {
		if ((layout[i] == 'C' && (tab->flags & B_NOT_CLOSABLE) == 0)
			|| (layout[i] == 'M' && (tab->flags & B_NOT_ZOOMABLE) == 0)
			|| (layout[i] == 'H' && (tab->flags & B_NOT_MINIMIZABLE) == 0))
			count++;
	}
	if (count == 0)
		return start;
	const int32 buttonsEnd = std::max((int32)0, fTheme->ButtonOffset()) + gap
		+ count * (fTheme->ButtonWidth() + fTheme->ButtonSpacing()) - fTheme->ButtonSpacing();
	return std::max(start, buttonsEnd + 2);
}


// Where the tabs go. xfwm4 lays the frame out by the full size of the border pictures (a left picture 14 wide
// is a 14 wide border, transparent part included), so the pieces are anchored to that outer frame.
void
XfwmDecorator::_ComputeBar(BarLayout& bar) const
{
	const bool active = _Active(fTopTab);
	const int32 bw = fTheme->BorderWidth();
	const XfwmImage& topLeft = fTheme->TopLeft(active);
	const XfwmImage& topRight = fTheme->TopRight(active);

	bar.x0 = (int32)fFrame.left - fTheme->Left(active).Width();
	bar.y = (int32)fFrame.top - fTheme->TitleHeight();
	bar.right = (int32)fFrame.right + bw;
	bar.frameEnd = (int32)fFrame.right + 1 + fTheme->Right(active).Width();
	bar.topRightX = bar.frameEnd - topRight.Width();
	bar.slots.clear();

	const int32 count = fTabList.CountItems();
	if (count == 0) {
		bar.restStart = bar.x0;
		return;
	}

	const int32 capWidth = topLeft.Width();
	const int32 before = fTheme->Title(0, active).Width() + fTheme->Title(1, active).Width();
	const int32 after = fTheme->Title(3, active).Width();
	const int32 available = std::max((int32)0, bar.topRightX - bar.x0);

	std::vector<int32> natural(count), fixed(count);
	int32 sum = 0;
	for (int32 i = 0; i < count; i++) {
		Decorator::Tab* tab = fTabList.ItemAt(i);
		fixed[i] = (i == 0 ? capWidth : 0) + before + after + _RoomForTabButtons(tab)
			+ (i == 0 ? 0 : _TabTextStart(tab, i) - before);
		float wanted = tab->title.Length() > 0
			? fDrawState.Font().StringWidth(tab->title.String(), tab->title.Length()) : 0.0f;
		natural[i] = fixed[i] + (int32)ceilf(wanted);
		sum += natural[i];
	}

	// the tabs of a stack lie over each other's ends a little
	const int32 overlap = _StackOverlap();
	const int32 totalOverlap = overlap * (count - 1);

	// a theme with a full width title has one tab across the whole bar: any room left is shared out
	std::vector<int32> extra(count, 0);
	if (fTheme->FullWidthTitle() && sum - totalOverlap < available) {
		int32 spare = available - (sum - totalOverlap);
		for (int32 i = 0; i < count; i++)
			extra[i] = spare / count + (i == count - 1 ? spare % count : 0);
	}

	int32 x = bar.x0;
	for (int32 i = 0; i < count; i++) {
		int32 width = natural[i] + extra[i];
		if (sum - totalOverlap > available && sum > 0) {
			// too many or too long: every tab gets a share of the room, but keeps its edges
			width = std::max(fixed[i], (int32)((int64)(available + totalOverlap) * natural[i] / sum));
		}
		if (x + width > bar.x0 + available)
			width = std::max(fixed[i], bar.x0 + available - x);

		TabSlot slot;
		slot.x = x;
		slot.width = width;
		slot.fillLeft = x + (i == 0 ? capWidth : 0) + before;
		slot.textLeft = i == 0 ? slot.fillLeft : x + _TabTextStart(fTabList.ItemAt(i), i);
		slot.textWidth = std::max((int32)0, width - fixed[i]);
		// (the tab's own color runs on under the room kept for the buttons, up to the picture of its end)
		slot.fillWidth = std::max((int32)0, width - ((i == 0 ? capWidth : 0) + before + after));
		bar.slots.push_back(slot);
		x += width - (i < count - 1 ? overlap : 0);
	}
	bar.restStart = bar.slots.back().x + bar.slots.back().width;

	// the title text goes between the buttons, left side and right side alike
	int32 leftEnd, rightStart;
	_ButtonExtents(leftEnd, rightStart);
	for (size_t i = 0; i < bar.slots.size(); i++) {
		TabSlot& slot = bar.slots[i];
		int32 textLeft = slot.textLeft, textRight = slot.textLeft + slot.textWidth;
		if (slot.x < leftEnd && textLeft < leftEnd)
			textLeft = leftEnd;
		if (slot.x + slot.width > rightStart && textRight > rightStart)
			textRight = rightStart;
		slot.textLeft = textLeft;
		slot.textWidth = std::max((int32)0, textRight - textLeft);
	}
}


// A theme with its buttons in the tab (buttons_in_tab) has the right ones at the tab's right end, over the picture of the end; each
// tab is made that much wider, less a few pixels, so that the title does not run up to them.
int32
XfwmDecorator::_RoomForTabButtons(Decorator::Tab* tab) const
{
	// Every tab keeps this room, the front one or not, so that a tab coming to the front changes no tab's size or place: what
	// the bar covered before would be left behind in the parts of it that are see-through now (the corners of the tab ends)
	if (!fTheme->ButtonsInTab() || tab == NULL)
		return 0;

	const BString layout = fTheme->ButtonLayout();
	int32 divider = layout.FindFirst('|');
	if (divider < 0)
		divider = layout.Length();
	int32 rightCount = 0;
	for (int32 i = divider + 1; i < layout.Length(); i++) {
		bool present = false;
		switch (layout[i]) {
			case 'C':
				present = (tab->flags & B_NOT_CLOSABLE) == 0;
				break;
			case 'M':
				present = (tab->flags & B_NOT_ZOOMABLE) == 0;
				break;
			case 'H':
				present = (tab->flags & B_NOT_MINIMIZABLE) == 0;
				break;
			default:
				break;
		}
		if (present)
			rightCount++;
	}
	if (rightCount == 0)
		return 0;
	return std::max((int32)0, rightCount * (fTheme->ButtonWidth() + fTheme->ButtonSpacing()) - 2);
}


void
XfwmDecorator::_ButtonExtents(int32& leftEnd, int32& rightStart) const
{
	leftEnd = (int32)fFrame.left;
	rightStart = (int32)fFrame.right + 1;
	if (fTopTab == NULL || fTheme->ButtonsInTab())
		return;
		// (in the tab the buttons sit in the room the tab keeps at its two ends: the title is clear of them)

	const BString layout = fTheme->ButtonLayout();
	int32 divider = layout.FindFirst('|');
	if (divider < 0)
		divider = layout.Length();

	int32 leftCount = 0, rightCount = 0;
	for (int32 i = 0; i < layout.Length(); i++) {
		bool present = false;
		switch (layout[i]) {
			case 'C':
				present = (fTopTab->flags & B_NOT_CLOSABLE) == 0;
				break;
			case 'M':
				present = (fTopTab->flags & B_NOT_ZOOMABLE) == 0;
				break;
			case 'H':
				present = (fTopTab->flags & B_NOT_MINIMIZABLE) == 0;
				break;
			default:
				break;
		}
		if (!present)
			continue;
		if (i < divider)
			leftCount++;
		else if (i > divider)
			rightCount++;
	}

	const int32 width = fTheme->ButtonWidth();
	const int32 spacing = fTheme->ButtonSpacing();
	const int32 offset = fTheme->ButtonOffset();
	if (leftCount > 0)
		leftEnd = (int32)fFrame.left + offset + leftCount * (width + spacing) - spacing;
	if (rightCount > 0)
		rightStart = (int32)fFrame.right - offset - (rightCount - 1) * (width + spacing) - width + 1;
}


void
XfwmDecorator::_DoTabLayout()
{
	BarLayout bar;
	_ComputeBar(bar);

	const int32 bw = fTheme->BorderWidth();
	const int32 height = std::max(fTheme->TitleHeight(), fTheme->TopLeft(true).Height());
	fTitleBarRect.Set(bar.x0, bar.y, bar.right + 1, bar.y + height - 1);

	const int32 overlap = _StackOverlap();
	for (int32 i = 0; i < fTabList.CountItems(); i++) {
		Decorator::Tab* tab = fTabList.ItemAt(i);
		const TabSlot& slot = bar.slots[i];

		// (a tab is what shows of it: the next one lies over its end)
		const int32 right = slot.x + slot.width - 1 - (i < fTabList.CountItems() - 1 ? overlap : 0);
		tab->tabRect.Set(slot.x, bar.y, right, bar.y + fTheme->TitleHeight() - 1);
		tab->textOffset = 0;
		tab->tabOffset = (uint32)std::max((int32)0, slot.x - (int32)fLeftBorder.left);
		tab->minTabSize = 0;
		tab->maxTabSize = tab->tabRect.Width();

		// the title, cut to the room it has
		tab->truncatedTitle = tab->title;
		fDrawState.Font().TruncateString(&tab->truncatedTitle, B_TRUNCATE_END, slot.textWidth);
		tab->truncatedTitleLength = tab->truncatedTitle.Length();

		tab->closeRect.Set(0, 0, -1, -1);
		tab->zoomRect.Set(0, 0, -1, -1);
		tab->minimizeRect.Set(0, 0, -1, -1);
	}

	// the buttons are at the right end of the bar and belong to the front tab
	if (fTopTab != NULL)
		_LayoutButtons(fTopTab, bar);

	(void)bw;
	fTabsRegion.MakeEmpty();
	BRegion bit;
	_GetFootprint(&bit);
	fTabsRegion = bit;
	fUnreported.Include(&fShown);
	fShown = bit;
}


void
XfwmDecorator::_LayoutButtons(Decorator::Tab* tab, const BarLayout& bar)
{
	const bool active = _Active(tab);
	const BString layout = fTheme->ButtonLayout();
	int32 divider = layout.FindFirst('|');
	if (divider < 0)
		divider = layout.Length();

	// the letters of a side, in order; a button the window doesn't have takes no room
	struct Placement {
		int32	button;
		BRect*	rect;
	};
	Placement left[4], right[4];
	int32 leftCount = 0, rightCount = 0;
	for (int32 i = 0; i < layout.Length(); i++) {
		int32 button = -1;
		BRect* rect = NULL;
		switch (layout[i]) {
			case 'C':
				if ((tab->flags & B_NOT_CLOSABLE) == 0) {
					button = kButtonClose;
					rect = &tab->closeRect;
				}
				break;
			case 'M':
				if ((tab->flags & B_NOT_ZOOMABLE) == 0) {
					button = kButtonMaximize;
					rect = &tab->zoomRect;
				}
				break;
			case 'H':
				if ((tab->flags & B_NOT_MINIMIZABLE) == 0) {
					button = kButtonHide;
					rect = &tab->minimizeRect;
				}
				break;
			default:
				break;
		}
		if (button < 0)
			continue;
		Placement placement = {button, rect};
		if (i < divider && leftCount < 4)
			left[leftCount++] = placement;
		else if (i > divider && rightCount < 4)
			right[rightCount++] = placement;
	}

	const int32 width = fTheme->ButtonWidth();
	const int32 spacing = fTheme->ButtonSpacing();
	const int32 offset = fTheme->ButtonOffset();

	if (fTheme->ButtonsInTab()) {
		// in the tab: the left ones after its cap (when it is the first), the right ones against its right end
		const int32 index = _IndexOf(tab);
		if (index < 0 || index >= (int32)bar.slots.size())
			return;
		const TabSlot& slot = bar.slots[index];
		int32 rx = slot.x + slot.width - fTheme->ButtonOffsetRight();
		for (int32 i = rightCount - 1; i >= 0; i--) {
			const XfwmImage& image = fTheme->Button(right[i].button, active ? kStateActive : kStateInactive);
			BRect opaque = image.OpaqueBounds();
			right[i].rect->Set(rx - width, bar.y + opaque.top, rx - 1, bar.y + opaque.bottom);
			rx -= width + spacing;
		}
		int32 lx = index == 0 ? slot.x + fTheme->TopLeft(active).Width() + offset
			: slot.x + std::max((int32)0, offset) + _LeftGap(index);
		for (int32 i = 0; i < leftCount; i++) {
			const XfwmImage& image = fTheme->Button(left[i].button, active ? kStateActive : kStateInactive);
			BRect opaque = image.OpaqueBounds();
			left[i].rect->Set(lx, bar.y + opaque.top, lx + width - 1, bar.y + opaque.bottom);
			lx += width + spacing;
		}
		return;
	}

	// right side: from the inner edge of the right border (the frame's right edge), left side likewise
	int32 x = (int32)fFrame.right - offset;
	for (int32 i = rightCount - 1; i >= 0; i--) {
		const XfwmImage& image = fTheme->Button(right[i].button, active ? kStateActive : kStateInactive);
		BRect opaque = image.OpaqueBounds();
		right[i].rect->Set(x - width + 1, bar.y + opaque.top, x, bar.y + opaque.bottom);
		x -= width + spacing;
	}

	x = (int32)fFrame.left + offset;
	for (int32 i = 0; i < leftCount; i++) {
		const XfwmImage& image = fTheme->Button(left[i].button, active ? kStateActive : kStateInactive);
		BRect opaque = image.OpaqueBounds();
		left[i].rect->Set(x, bar.y + opaque.top, x + width - 1, bar.y + opaque.bottom);
		x += width + spacing;
	}
}


// What the bar covered last time moves with the window, or the next change of the bar would clean up the wrong place and
// leave the old pieces of the bar behind.
void
XfwmDecorator::_MoveBy(BPoint offset)
{
	SATDecorator::_MoveBy(offset);
	// TabDecorator::_MoveBy moves the close and zoom rectangles of the tabs, but not the minimize one. Left behind, the
	// minimize button was drawn where the window had been, by the size of the move, whenever it was drawn before the
	// layout was made again (the orange button of agua sat a few pixels off after a click on another window and back,
	// and far off after a drag).
	for (int32 i = 0; i < fTabList.CountItems(); i++)
		fTabList.ItemAt(i)->minimizeRect.OffsetBy(offset);
	fShown.OffsetBy(offset.x, offset.y);
	fUnreported.OffsetBy(offset.x, offset.y);
}


void
XfwmDecorator::_ResizeBy(BPoint offset, BRegion* dirty)
{
	if (!_HasTab() && !_IsModal()) {
		SATDecorator::_ResizeBy(offset, dirty);
		return;
	}

	const BRect oldBar = fTitleBarRect;
	BRegion before(fUnreported);
	before.Include(&fShown);
	if (_IsModal() && dirty != NULL)
		_GetFootprint(&before);

	fFrame.right += offset.x;
	fFrame.bottom += offset.y;
	_DoLayout();
	_InvalidateFootprint();

	fUnreported.MakeEmpty();
	if (dirty != NULL) {
		BRegion after;
		_GetFootprint(&after);
		dirty->Include(&before);
		dirty->Include(&after);
		dirty->Include(oldBar.InsetByCopy(-2, -2) | fTitleBarRect.InsetByCopy(-2, -2));
	}
}


void
XfwmDecorator::_SetTitle(Decorator::Tab* tab, const char* string, BRegion* updateRegion)
{
	if (!_HasTab()) {
		SATDecorator::_SetTitle(tab, string, updateRegion);
		return;
	}

	// the title is already the new one, so the old area is the one remembered from the last layout
	const BRect oldBar = fTitleBarRect;
	BRegion before(fUnreported);
	before.Include(&fShown);

	_DoLayout();
	_DoOutlineLayout();
	_InvalidateFootprint();

	fUnreported.MakeEmpty();
	if (updateRegion != NULL) {
		BRegion after;
		_GetFootprint(&after);
		updateRegion->Include(&before);
		updateRegion->Include(&after);
		updateRegion->Include(oldBar.InsetByCopy(-2, -2) | fTitleBarRect.InsetByCopy(-2, -2));
	}
}


// A window joins a stack or leaves it. The bar is laid out again (the tabs share the room, and the buttons move to the one
// in front), and what it covered before has to be drawn again as well, or the old ends of tabs and the buttons that were
// there stay on the screen: the base class only draws again the tabs' own rectangles and the new bar.
bool
XfwmDecorator::_AddTab(DesktopSettings& settings, int32 index, BRegion* updateRegion)
{
	if (!_HasTab())
		return SATDecorator::_AddTab(settings, index, updateRegion);

	const BRect oldBar = fTitleBarRect;
	BRegion before(fUnreported);
	before.Include(&fShown);

	fRedrawAfterMove = true;
	const bool ok = SATDecorator::_AddTab(settings, index, updateRegion);

	_InvalidateFootprint();
	fUnreported.MakeEmpty();
	if (updateRegion != NULL) {
		BRegion after;
		_GetFootprint(&after);
		updateRegion->Include(&before);
		updateRegion->Include(&after);
		updateRegion->Include(oldBar.InsetByCopy(-2, -2) | fTitleBarRect.InsetByCopy(-2, -2));
	}
	return ok;
}


bool
XfwmDecorator::_RemoveTab(int32 index, BRegion* updateRegion)
{
	if (!_HasTab())
		return SATDecorator::_RemoveTab(index, updateRegion);

	const BRect oldBar = fTitleBarRect;
	BRegion before(fUnreported);
	before.Include(&fShown);

	fRedrawAfterMove = true;
	const bool ok = SATDecorator::_RemoveTab(index, updateRegion);

	_InvalidateFootprint();
	fUnreported.MakeEmpty();
	if (updateRegion != NULL) {
		BRegion after;
		_GetFootprint(&after);
		updateRegion->Include(&before);
		updateRegion->Include(&after);
		updateRegion->Include(oldBar.InsetByCopy(-2, -2) | fTitleBarRect.InsetByCopy(-2, -2));
	}
	return ok;
}


// The opaque pixels of a picture tiled along the bar from x to end (the last tile cut off there, as it is drawn); a
// footprint that reached past the end of the bar would own pixels nothing paints.
void
XfwmDecorator::_IncludeRow(BRegion& region, const XfwmImage& image, int32 from, int32 end, int32 y) const
{
	if (!image.IsValid() || end <= from)
		return;

	BRegion tiles;
	for (int32 x = from; x < end; x += image.Width())
		image.IncludeIn(tiles, x, y);
	BRegion clip(BRect(from, y, end - 1, y + image.Height() - 1));
	tiles.IntersectWith(&clip);
	region.Include(&tiles);
}


void
XfwmDecorator::_IncludeTab(BRegion& region, Decorator::Tab* tab, const BarLayout& bar) const
{
	const int32 index = _IndexOf(tab);
	if (index < 0 || index >= (int32)bar.slots.size())
		return;

	const TabSlot& slot = bar.slots[index];
	const bool active = _Active(tab);
	const bool stacked = _StackOverlap() > 0;
	int32 x = slot.x;
	if (index == 0) {
		fTheme->TopLeft(active).IncludeIn(region, x, bar.y);
		x += fTheme->TopLeft(active).Width();
	}
	if (stacked && index > 0) {
		fTheme->TabLeft(active).IncludeIn(region, x, bar.y);
	} else {
		fTheme->Title(0, active).IncludeIn(region, x, bar.y);
		x += fTheme->Title(0, active).Width();
		fTheme->Title(1, active).IncludeIn(region, x, bar.y);
	}

	_IncludeRow(region, fTheme->Title(2, active), slot.fillLeft, slot.fillLeft + slot.fillWidth, bar.y);
	const XfwmImage& end = _EndOf(index, (int32)bar.slots.size(), active, stacked);
	end.IncludeIn(region, slot.x + slot.width - end.Width(), bar.y);
}


void
XfwmDecorator::_GetFootprint(BRegion* region)
{
	if (region == NULL)
		return;
	if (_IsModal()) {
		const bool active = _Active(fTopTab);
		_IncludeTiled(*region, fTheme->Left(active), _LeftArea(active), false);
		_IncludeTiled(*region, fTheme->Right(active), _RightArea(active), false);
		_IncludeTiled(*region, fTheme->Bottom(active), _BottomArea(active), true);
		_IncludeTiled(*region, fTheme->TopFrame(active), _TopFrameArea(active), true);

		const int32 x0 = (int32)fFrame.left - fTheme->Left(active).Width();
		const int32 frameEnd = (int32)fFrame.right + 1 + fTheme->Right(active).Width();
		const int32 top = (int32)fFrame.top - fTheme->TopFrame(active).Height();
		const int32 bottomEnd = (int32)fFrame.bottom + 1 + fTheme->Bottom(active).Height();
		fTheme->TopLeftCorner(active).IncludeIn(*region, x0, top);
		fTheme->TopRightCorner(active).IncludeIn(*region, frameEnd - fTheme->TopRightCorner(active).Width(), top);
		fTheme->BottomLeft(active).IncludeIn(*region, x0, bottomEnd - fTheme->BottomLeft(active).Height());
		fTheme->BottomRight(active).IncludeIn(*region, frameEnd - fTheme->BottomRight(active).Width(),
			bottomEnd - fTheme->BottomRight(active).Height());
		return;
	}
	if (!_HasTab()) {
		SATDecorator::_GetFootprint(region);
		return;
	}

	const bool active = _Active(fTopTab);
	_IncludeTiled(*region, fTheme->Left(active), _LeftArea(active), false);
	_IncludeTiled(*region, fTheme->Right(active), _RightArea(active), false);
	_IncludeTiled(*region, fTheme->Bottom(active), _BottomArea(active), true);

	BarLayout bar;
	_ComputeBar(bar);

	for (int32 i = 0; i < fTabList.CountItems(); i++)
		_IncludeTab(*region, fTabList.ItemAt(i), bar);

	// the plain bar after the tabs, and its right end
	const XfwmImage& rest = fTheme->Title(4, active);
	_IncludeRow(*region, rest, bar.restStart, bar.topRightX, bar.y);
	fTheme->TopRight(active).IncludeIn(*region, bar.topRightX, bar.y);

	const XfwmImage& bottomLeft = fTheme->BottomLeft(active);
	const XfwmImage& bottomRight = fTheme->BottomRight(active);
	const int32 bottomEnd = (int32)fFrame.bottom + 1 + fTheme->Bottom(active).Height();
	bottomLeft.IncludeIn(*region, bar.x0, bottomEnd - bottomLeft.Height());
	bottomRight.IncludeIn(*region, bar.frameEnd - bottomRight.Width(), bottomEnd - bottomRight.Height());

	if (fTopTab->look == B_DOCUMENT_WINDOW_LOOK) {
		float knob = fResizeKnobSize - fBorderWidth;
		region->Include(BRect(fFrame.right - knob, fFrame.bottom - knob, fFrame.right, fFrame.bottom));
	}
}


Decorator::Region
XfwmDecorator::RegionAt(BPoint where, int32& tab) const
{
	if (_HasTab()) {
		// the base class only knows the close and zoom buttons
		for (int32 i = 0; i < fTabList.CountItems(); i++) {
			Decorator::Tab* candidate = fTabList.ItemAt(i);
			if ((candidate->flags & B_NOT_MINIMIZABLE) == 0 && candidate->minimizeRect.IsValid()
				&& candidate->minimizeRect.Contains(where)) {
				tab = i;
				return REGION_MINIMIZE_BUTTON;
			}
		}
	}

	Region region = SATDecorator::RegionAt(where, tab);
	if (region != REGION_NONE || !_HasTab())
		return region;

	// the part of the cap that sticks out to the left of the window, and the plain bar beyond the tabs:
	// both drag the window (the front tab's)
	if (fTitleBarRect.Contains(where) && where.y < fFrame.top) {
		tab = _IndexOf(fTopTab);
		if (tab < 0)
			tab = 0;
		return REGION_TAB;
	}
	if (fTitleBarRect.Contains(where) && where.x < fLeftBorder.left) {
		tab = 0;
		return REGION_LEFT_BORDER;
	}
	return REGION_NONE;
}


// #pragma mark - drawing


bool
XfwmDecorator::TakeRedrawAfterMove()
{
	const bool redraw = fRedrawAfterMove;
	fRedrawAfterMove = false;
	return redraw;
}


void
XfwmDecorator::SetHover(int32 tab, int32 button, BRegion* dirty)
{
	if (tab == fHoverTab && button == fHoverButton)
		return;

	const int32 oldTab = fHoverTab, oldButton = fHoverButton;
	fHoverTab = tab;
	fHoverButton = button;

	for (int32 pass = 0; pass < 2; pass++) {
		Decorator::Tab* t = fTabList.ItemAt(pass == 0 ? oldTab : tab);
		const int32 b = pass == 0 ? oldButton : button;
		if (t == NULL || b < 0 || dirty == NULL)
			continue;
		switch (b) {
			case kButtonClose:
				dirty->Include(t->closeRect);
				break;
			case kButtonMaximize:
				dirty->Include(t->zoomRect);
				break;
			case kButtonHide:
				dirty->Include(t->minimizeRect);
				break;
			default:
				break;
		}
	}
}


void
XfwmDecorator::_Blit(const XfwmImage& image, BPoint at)
{
	if (!image.IsValid())
		return;
	BRect source(0, 0, image.Width() - 1, image.Height() - 1);
	fDrawingEngine->DrawBitmap(image.Bitmap(), source, source.OffsetToCopy(at));
}


BRect
XfwmDecorator::_LeftArea(bool active) const
{
	const XfwmImage& left = fTheme->Left(active);
	return BRect(fFrame.left - left.Width(), fFrame.top, fFrame.left - 1, fFrame.bottom);
}


BRect
XfwmDecorator::_RightArea(bool active) const
{
	const XfwmImage& right = fTheme->Right(active);
	float x = fFrame.right + 1 - right.OpaqueBounds().left;
	return BRect(x, fFrame.top, x + right.Width() - 1, fFrame.bottom);
}


// The strip between the two corner pictures, as in xfwm4: the corners have the shape of their own (a rounded one is see-through
// where the strip would show), and the border is not wider than the sides, which a strip from the border width could be.
BRect
XfwmDecorator::_BottomArea(bool active) const
{
	const XfwmImage& bottom = fTheme->Bottom(active);
	const XfwmImage& bottomLeft = fTheme->BottomLeft(active);
	const XfwmImage& bottomRight = fTheme->BottomRight(active);
	float y = fFrame.bottom + 1 - bottom.OpaqueBounds().top;
	float left = fFrame.left - fTheme->Left(active).Width() + bottomLeft.Width();
	float right = fFrame.right + fTheme->Right(active).Width() - bottomRight.Width();
	return BRect(left, y, right, y + bottom.Height() - 1);
}


BRect
XfwmDecorator::_TopFrameArea(bool active) const
{
	const XfwmImage& topFrame = fTheme->TopFrame(active);
	float y = fFrame.top - topFrame.Height();
	float left = fFrame.left - fTheme->Left(active).Width() + fTheme->TopLeftCorner(active).Width();
	float right = fFrame.right + fTheme->Right(active).Width() - fTheme->TopRightCorner(active).Width();
	return BRect(left, y, right, y + topFrame.Height() - 1);
}


void
XfwmDecorator::_IncludeTiled(BRegion& region, const XfwmImage& image, BRect area, bool horizontal) const
{
	if (!image.IsValid() || !area.IsValid())
		return;

	BRegion pieces;
	if (horizontal) {
		for (float x = area.left; x <= area.right; x += image.Width())
			image.IncludeIn(pieces, (int32)x, (int32)area.top);
	} else {
		for (float y = area.top; y <= area.bottom; y += image.Height())
			image.IncludeIn(pieces, (int32)area.left, (int32)y);
	}
	BRegion clip(area);
	pieces.IntersectWith(&clip);
	region.Include(&pieces);
}


void
XfwmDecorator::_BlitTiled(const XfwmImage& image, BRect area, bool horizontal)
{
	if (!image.IsValid() || !area.IsValid())
		return;

	if (horizontal) {
		for (float x = area.left; x <= area.right; x += image.Width()) {
			float width = std::min((float)image.Width(), area.right - x + 1);
			fDrawingEngine->DrawBitmap(image.Bitmap(), BRect(0, 0, width - 1, image.Height() - 1),
				BRect(x, area.top, x + width - 1, area.top + image.Height() - 1));
		}
	} else {
		for (float y = area.top; y <= area.bottom; y += image.Height()) {
			float height = std::min((float)image.Height(), area.bottom - y + 1);
			fDrawingEngine->DrawBitmap(image.Bitmap(), BRect(0, 0, image.Width() - 1, height - 1),
				BRect(area.left, y, area.left + image.Width() - 1, y + height - 1));
		}
	}
}


// The plain bar after the last tab and the bar's right end.
void
XfwmDecorator::_DrawBarEnd(const BarLayout& bar)
{
	const bool active = _Active(fTopTab);
	drawing_mode oldMode;
	fDrawingEngine->SetDrawingMode(B_OP_ALPHA, oldMode);
	fDrawingEngine->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);

	const XfwmImage& rest = fTheme->Title(4, active);
	if (bar.restStart < bar.topRightX)
		_BlitTiled(rest, BRect(bar.restStart, bar.y, bar.topRightX - 1, bar.y + rest.Height() - 1), true);
	_Blit(fTheme->TopRight(active), BPoint(bar.topRightX, bar.y));

	fDrawingEngine->SetDrawingMode(oldMode);
}


void
XfwmDecorator::_DrawFrame(BRect invalid)
{
	if (_IsBordered()) {
		// menus and the like: a one pixel line in the theme's outline colour
		fDrawingEngine->StrokeRect(BRect(fFrame.left - 1, fFrame.top - 1, fFrame.right + 1, fFrame.bottom + 1),
			fTheme->OutlineColor());
		return;
	}

	if (!_HasTab() && !_IsModal()) {
		SATDecorator::_DrawFrame(invalid);
		return;
	}

	const bool active = _Active(fTopTab);
	const int32 bw = fTheme->BorderWidth();

	drawing_mode oldMode;
	fDrawingEngine->SetDrawingMode(B_OP_ALPHA, oldMode);
	fDrawingEngine->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);

	const XfwmImage& left = fTheme->Left(active);
	const XfwmImage& right = fTheme->Right(active);
	const XfwmImage& bottom = fTheme->Bottom(active);

	_BlitTiled(left, _LeftArea(active), false);
	_BlitTiled(right, _RightArea(active), false);
	_BlitTiled(bottom, _BottomArea(active), true);

	if (fTopTab->look == B_DOCUMENT_WINDOW_LOOK) {
		// the resize knob inside the frame's bottom right corner
		float knob = fResizeKnobSize - fBorderWidth;
		fDrawingEngine->FillRect(BRect(fFrame.right - knob, fFrame.bottom - knob, fFrame.right, fFrame.bottom),
			fTheme->ResizeKnobColor());
	}

	const XfwmImage& bottomLeft = fTheme->BottomLeft(active);
	const XfwmImage& bottomRight = fTheme->BottomRight(active);
	BarLayout bar;
	_ComputeBar(bar);
	const int32 bottomEnd = (int32)fFrame.bottom + 1 + bottom.Height();
	_Blit(bottomLeft, BPoint(bar.x0, bottomEnd - bottomLeft.Height()));
	_Blit(bottomRight, BPoint(bar.frameEnd - bottomRight.Width(), bottomEnd - bottomRight.Height()));

	if (_IsModal()) {
		// the top border and its corners
		const XfwmImage& topFrame = fTheme->TopFrame(active);
		const int32 top = (int32)fFrame.top - topFrame.Height();
		_BlitTiled(topFrame, _TopFrameArea(active), true);
		_Blit(fTheme->TopLeftCorner(active), BPoint(bar.x0, top));
		_Blit(fTheme->TopRightCorner(active), BPoint(bar.frameEnd - fTheme->TopRightCorner(active).Width(), top));
	}

	fDrawingEngine->SetDrawingMode(oldMode);

	if (_HasTab())
		_DrawBarEnd(bar);
}


void
XfwmDecorator::_DrawTab(Decorator::Tab* tab, BRect invalid)
{
	if (!_HasTab()) {
		SATDecorator::_DrawTab(tab, invalid);
		return;
	}

	const int32 index = _IndexOf(tab);
	BarLayout bar;
	_ComputeBar(bar);
	if (index < 0 || index >= (int32)bar.slots.size())
		return;

	const TabSlot& slot = bar.slots[index];
	const bool active = _Active(tab);

	drawing_mode oldMode;
	fDrawingEngine->SetDrawingMode(B_OP_ALPHA, oldMode);
	fDrawingEngine->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);

	// the tabs of a stack have a rounded corner at each end, and a pixel between them
	const bool stacked = _StackOverlap() > 0;
	int32 x = slot.x;
	if (index == 0) {
		_Blit(fTheme->TopLeft(active), BPoint(x, bar.y));
		x += fTheme->TopLeft(active).Width();
	}
	if (stacked && index > 0) {
		_Blit(fTheme->TabLeft(active), BPoint(x, bar.y));
	} else {
		_Blit(fTheme->Title(0, active), BPoint(x, bar.y));
		x += fTheme->Title(0, active).Width();
		_Blit(fTheme->Title(1, active), BPoint(x, bar.y));
	}

	const XfwmImage& middle = fTheme->Title(2, active);
	if (slot.fillWidth > 0) {
		_BlitTiled(middle, BRect(slot.fillLeft, bar.y, slot.fillLeft + slot.fillWidth - 1,
			bar.y + middle.Height() - 1), true);
	}
	const XfwmImage& end = _EndOf(index, (int32)bar.slots.size(), active, stacked);
	_Blit(end, BPoint(slot.x + slot.width - end.Width(), bar.y));

	fDrawingEngine->SetDrawingMode(oldMode);

	_DrawTitle(tab, invalid);
	if (tab == fTopTab) {
		_DrawBarEnd(bar);
		_DrawButtons(tab, invalid);
	}
}


void
XfwmDecorator::_DrawTitle(Decorator::Tab* tab, BRect)
{
	if (!_HasTab())
		return;

	const int32 index = _IndexOf(tab);
	BarLayout bar;
	_ComputeBar(bar);
	if (index < 0 || index >= (int32)bar.slots.size())
		return;
	const bool active = _Active(tab);

	font_height fontHeight;
	fDrawState.Font().GetHeight(fontHeight);

	fDrawingEngine->SetDrawingMode(B_OP_OVER);
	fDrawingEngine->SetHighColor(fTheme->TextColor(active));
	fDrawingEngine->SetFont(fDrawState.Font());

	float textHeight = fontHeight.ascent + fontHeight.descent;
	// where the title sits in the room it has, as the theme's title_alignment says
	float room = bar.slots[index].textWidth;
	float used = fDrawState.Font().StringWidth(tab->truncatedTitle.String(), tab->truncatedTitleLength);
	float shift = 0;
	if (fTheme->TitleAlignment() == 1)
		shift = (room - used) / 2;
	else if (fTheme->TitleAlignment() == 2)
		shift = room - used - fTheme->TitleHorizontalOffset();
	else
		shift = fTheme->TitleHorizontalOffset();
	if (shift > room - used)
		shift = room - used;
	if (shift < 0)
		shift = 0;

	BPoint where(bar.slots[index].textLeft + floorf(shift),
		floorf(bar.y + (fTheme->TitleHeight() - textHeight) / 2 + fontHeight.ascent
			+ fTheme->TitleOffset(active) + 0.5f));
	const int32 shadow = fTheme->ShadowMode(active);
	if (shadow != XfwmTheme::kShadowNone) {
		// the theme's shadow: a copy of the title behind it, one pixel down and to the right, or on every side
		fDrawingEngine->SetHighColor(fTheme->ShadowColor(active));
		for (int32 dy = -1; dy <= 1; dy++) {
			for (int32 dx = -1; dx <= 1; dx++) {
				if ((dx == 0 && dy == 0) || (shadow == XfwmTheme::kShadowUnder && (dx != 1 || dy != 1)))
					continue;
				fDrawingEngine->DrawString(tab->truncatedTitle.String(), tab->truncatedTitleLength,
					BPoint(where.x + dx, where.y + dy));
			}
		}
		fDrawingEngine->SetHighColor(fTheme->TextColor(active));
	}
	fDrawingEngine->DrawString(tab->truncatedTitle.String(), tab->truncatedTitleLength, where);

	fDrawingEngine->SetDrawingMode(B_OP_COPY);
}


void
XfwmDecorator::_DrawButtons(Decorator::Tab* tab, const BRect& invalid)
{
	if ((tab->flags & B_NOT_CLOSABLE) == 0 && invalid.Intersects(tab->closeRect))
		_DrawClose(tab, false, tab->closeRect);
	if ((tab->flags & B_NOT_ZOOMABLE) == 0 && invalid.Intersects(tab->zoomRect))
		_DrawZoom(tab, false, tab->zoomRect);
	if ((tab->flags & B_NOT_MINIMIZABLE) == 0 && invalid.Intersects(tab->minimizeRect))
		_DrawMinimize(tab, false, tab->minimizeRect);
}


void
XfwmDecorator::_DrawButton(Decorator::Tab* tab, int32 button, bool pressed, BRect rect, bool direct)
{
	if (!rect.IsValid())
		return;

	const bool hovered = fHoverTab >= 0 && fTabList.ItemAt(fHoverTab) == tab && fHoverButton == button;
	const XfwmImage& image = fTheme->Button(button,
		pressed ? kStatePressed
			: (hovered ? (_Active(tab) ? kStatePrelight : kStatePrelightInactive)
				: (_Active(tab) ? kStateActive : kStateInactive)));
	if (!image.IsValid())
		return;

	bool copyToFront = fDrawingEngine->CopyToFrontEnabled();
	fDrawingEngine->SetCopyToFrontEnabled(direct);
	drawing_mode oldMode;
	fDrawingEngine->SetDrawingMode(B_OP_ALPHA, oldMode);
	fDrawingEngine->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	_Blit(image, BPoint(rect.left, rect.top - image.OpaqueBounds().top));
	fDrawingEngine->SetDrawingMode(oldMode);
	fDrawingEngine->SetCopyToFrontEnabled(copyToFront);
}


void
XfwmDecorator::_DrawClose(Decorator::Tab* tab, bool direct, BRect rect)
{
	if (!_HasTab()) {
		SATDecorator::_DrawClose(tab, direct, rect);
		return;
	}
	_DrawButton(tab, kButtonClose, tab->closePressed, rect, direct);
}


void
XfwmDecorator::_DrawZoom(Decorator::Tab* tab, bool direct, BRect rect)
{
	if (!_HasTab()) {
		SATDecorator::_DrawZoom(tab, direct, rect);
		return;
	}
	_DrawButton(tab, kButtonMaximize, tab->zoomPressed, rect, direct);
}


void
XfwmDecorator::_DrawMinimize(Decorator::Tab* tab, bool direct, BRect rect)
{
	if (!_HasTab()) {
		SATDecorator::_DrawMinimize(tab, direct, rect);
		return;
	}
	_DrawButton(tab, kButtonHide, tab->minimizePressed, rect, direct);
}


// #pragma mark - the add-on's entry point


extern "C" DecorAddOn*
instantiate_decor_addon(image_id id, const char* name)
{
	return new(std::nothrow) XfwmDecorAddOn(id, name);
}
