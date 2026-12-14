// The shell themes in the Deskbar (SnakeShell.cpp): started with the Deskbar, stopped when it quits.
#ifndef SNAKE_SHELL_H
#define SNAKE_SHELL_H

#if __GNUC__ >= 4
void SnakeShellStart();
void SnakeShellStop();
// The icons hDesktop's settings give programs: whether they changed since last asked, and one program's (drawn into the bitmap)
bool HdesktopAppIconsChanged();
bool HdesktopAppIcon(const char* signature, const char* path, class BBitmap* icon);
#else
static inline void SnakeShellStart() {}
static inline void SnakeShellStop() {}
static inline bool HdesktopAppIconsChanged() { return false; }
static inline bool HdesktopAppIcon(const char*, const char*, class BBitmap*) { return false; }
#endif

#endif
