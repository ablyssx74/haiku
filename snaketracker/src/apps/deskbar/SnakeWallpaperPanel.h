/*
 * "Follow wallpaper colors for Deskbar" (SnakeTracker): the Deskbar's panel is the wallpaper behind it, softly blurred
 * under a light or dark veil, as Tracker's Desktop tells it ('SnkP', as for the rounded corners). The tray, whose icons
 * paint their own ground, has one color, the mean of the panel behind it.
 */
#ifndef SNAKE_WALLPAPER_PANEL_H
#define SNAKE_WALLPAPER_PANEL_H


#include <InterfaceDefs.h>
#include <OS.h>
#include <Rect.h>


class BBitmap;
class BView;
class BWindow;


class SnakeWallpaperPanel {
public:
								SnakeWallpaperPanel();
								~SnakeWallpaperPanel();

			// From the Deskbar window's thread. Makes the panel anew when the window, the workspace, the setting or the
			// wallpaper (forced) changed; true when what is to be drawn changed.
			bool				Update(BWindow* window, bool force);

			bool				Active() const { return fPicture != NULL; }
			const BBitmap*		Picture() const { return fPicture; }
			// the part of the panel behind a rectangle of a view of the window, in the picture's measure
			BRect				SourceFor(const BView* view, BRect rect) const;
			void				Draw(BView* view, BRect rect) const;

			rgb_color			Mean() const { return fMean; }
			rgb_color			MeanBehind(const BView* view, BRect rect) const;
			bool				Dark() const { return fDark; }

private:
			void				_Clear();

			BBitmap*			fPicture;
			BRect				fFrame;
			int32				fWorkspace;
			rgb_color			fMean;
			bool				fDark;
};


#endif	// SNAKE_WALLPAPER_PANEL_H
