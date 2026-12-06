# snaketracker 1.0.94

Tracker, Deskbar and menus with the hDesktop "snake trail" look.

## What's new
**Long names wrap under their icons** (icon view and the Desktop, 64-bit and 32-bit)
- **Up to three centred lines.** A long file or folder name now wraps under its icon, as in Dolphin; if it is longer still, the last line is shortened in the middle, so the end of the name and its extension stay visible. List and mini-icon views are not changed.
- **Renaming wraps too.** The box shows the whole name and grows as you type.
- With icons smaller than 64 pixels, the spacing of newly placed icons is roomier to make space for the lines. Icons already saved close together can be overlapped by a wrapped name: **Clean up** moves them apart.

Earlier versions: [CHANGELOG.md](CHANGELOG.md).

## Tested
A test build of this change, compiled on RenkuOS (hrev60072+1826, 64-bit), was installed there: long names wrapped in a folder window and on the Desktop, selected and not, and renaming in place worked. Small icon sizes, mini-icon view and list view were not looked at.

The release packages were built on RenkuOS (64-bit) and on the 32-bit machine, and checked for missing symbols (none) and file lists (the same as 1.0.93's). The release packages themselves were not installed. The 32-bit build was not run, and nothing was run on Haiku itself.

## Install
Two SnakeTracker packages are attached: `snaketracker-1.0.94-1-x86_64.hpkg` for 64-bit Haiku and RenkuOS and `snaketracker-1.0.94-1-x86_gcc2.hpkg` for 32-bit Haiku (gcc 2 / hybrid). Download the one for your system and install it **for the whole system**, not for "home". A home install is silently ignored, because the file that tells Haiku to start the new Tracker and Deskbar is only read from the system location.

The optional package `snaketracker_scenemap-1.0.86-1-x86_64.hpkg` (64-bit only, 22 MB, unchanged, with the 1.0.86 release; the settings' "Get the recognition package" button fetches it) is what recognizes what is in the wallpaper: install it too, for the whole system, if you want the doodles to walk on the ground, float on water and go behind people and buildings. It needs the `opencv` package and runs for about a second each time the wallpaper changes, then ends. The network inside it is PP-MobileSeg from PaddleSeg (Apache License 2.0), trained on the ADE20K scene collection; see that collection's terms of use for yours.
