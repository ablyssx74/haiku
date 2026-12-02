// The shell themes in the Deskbar (SnakeShell.cpp): started with the Deskbar, stopped when it quits.
#ifndef SNAKE_SHELL_H
#define SNAKE_SHELL_H

#if __GNUC__ >= 4
void SnakeShellStart();
void SnakeShellStop();
#else
static inline void SnakeShellStart() {}
static inline void SnakeShellStop() {}
#endif

#endif
