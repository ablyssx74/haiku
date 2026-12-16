/*
 * On Vitruvian a BMenuField adds a filter to its window when it is clicked, which swallows mouse clicks while the menu
 * is open, and takes it off again in MouseUp(). When the popup menu gets that mouse up instead, the filter stays: the
 * window loses clicks, and closing it crashes, as ~BMenuField() deletes the filter without taking it off the window and
 * ~BLooper() then deletes it again.
 */
#ifndef SNAKE_MENU_FIELD_FIX_H
#define SNAKE_MENU_FIELD_FIX_H


#ifdef __VOS__

#include <string.h>
#include <typeinfo>

#include <List.h>
#include <Menu.h>
#include <MenuField.h>
#include <MessageFilter.h>
#include <Window.h>


namespace SnakeMenuFieldFix {


// Takes the menu fields' filters off the window. They are not deleted: each belongs to its BMenuField.
inline void
Release(BWindow* window)
{
	BList* filters = window->CommonFilterList();
	if (filters == NULL)
		return;
	for (int32 i = filters->CountItems() - 1; i >= 0; i--) {
		BMessageFilter* filter = (BMessageFilter*)filters->ItemAt(i);
		if (strstr(typeid(*filter).name(), "MouseDownFilter") != NULL)
			window->RemoveCommonFilter(filter);
	}
}


inline bool
MenuIsOpen(BView* view)
{
	BMenuField* field = dynamic_cast<BMenuField*>(view);
	if (field != NULL && field->Menu() != NULL) {
		BWindow* menuWindow = field->Menu()->Window();
		if (menuWindow != NULL && !menuWindow->IsHidden())
			return true;
	}
	for (int32 i = 0; i < view->CountChildren(); i++) {
		if (MenuIsOpen(view->ChildAt(i)))
			return true;
	}
	return false;
}


// Looks at a click before the menu fields' filters do, and takes them off when none of the menus is open.
class ClickGuard : public BMessageFilter {
public:
	ClickGuard() : BMessageFilter(B_ANY_DELIVERY, B_ANY_SOURCE, B_MOUSE_DOWN) {}

	virtual filter_result Filter(BMessage* message, BHandler** target)
	{
		BWindow* window = dynamic_cast<BWindow*>(Looper());
		if (window == NULL)
			return B_DISPATCH_MESSAGE;
		for (int32 i = 0; i < window->CountChildren(); i++) {
			if (MenuIsOpen(window->ChildAt(i)))
				return B_DISPATCH_MESSAGE;
		}
		Release(window);
		return B_DISPATCH_MESSAGE;
	}
};


}	// namespace SnakeMenuFieldFix

#endif	// __VOS__


#endif	// SNAKE_MENU_FIELD_FIX_H
