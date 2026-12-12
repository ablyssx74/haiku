# snaketracker 1.0.100

Tracker, Deskbar and menus with the hDesktop "snake trail" look.

## What's new
**hDesktop on 32-bit Haiku can use the Snake look** (32-bit only; the 64-bit package is the 1.0.99 one, unchanged)
- **The 32-bit package carries a second build of SnakeControlLook, made with the newer compiler.** Programs built with the 32-bit Haiku's secondary compiler, hDesktop among them, cannot load the gcc 2 build the system's control look setting points at (`Could not resolve symbol __tiQ28BPrivate16HaikuControlLook`), so their menus kept the stock look. The new build is in `add-ons/x86/control_look/`, where such programs look for add-ons, and hDesktop loads it from there. Tracker, the Deskbar and every other program keep the gcc 2 one.

Earlier versions: [CHANGELOG.md](CHANGELOG.md).

## Tested
On a 32-bit Haiku (hrev60609, Atom): hDesktop built with the secondary compiler loaded the new build and its menus drew the Snake look at every level. The 32-bit package was built on a second 32-bit machine (hrev60419). The 64-bit package is not rebuilt for this version.

## Install
Two SnakeTracker packages are attached: `snaketracker-1.0.99-1-x86_64.hpkg` for 64-bit Haiku and RenkuOS (the 1.0.99 one, unchanged) and `snaketracker-1.0.100-1-x86_gcc2.hpkg` for 32-bit Haiku (gcc 2 / hybrid). Download the one for your system and install it **for the whole system**, not for "home". A home install is silently ignored, because the file that tells Haiku to start the new Tracker and Deskbar is only read from the system location.

The optional package `snaketracker_scenemap-1.0.86-1-x86_64.hpkg` (64-bit only, 22 MB, unchanged, with the 1.0.86 release; the settings' "Get the recognition package" button fetches it) is what recognizes what is in the wallpaper: install it too, for the whole system, if you want the doodles to walk on the ground, float on water and go behind people and buildings. It needs the `opencv` package and runs for about a second each time the wallpaper changes, then ends. The network inside it is PP-MobileSeg from PaddleSeg (Apache License 2.0), trained on the ADE20K scene collection; see that collection's terms of use for yours.
