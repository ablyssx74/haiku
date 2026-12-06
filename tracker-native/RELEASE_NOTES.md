# snaketracker 1.0.95

Tracker, Deskbar and menus with the hDesktop "snake trail" look.

## What's new
**Wide names no longer skip the first column** (icon view and the Desktop, 64-bit and 32-bit)
- **The first column of icons starts far enough in for a wide name.** With icons of 32 or 40 pixels, a name that wraps wider than its icon could not be placed in the first column of the Desktop, so newly arranged icons skipped it. They now use it.
- **The Desktop's grid follows the Desktop font**, not the default one, so the spacing fits the names you actually see.

Earlier versions: [CHANGELOG.md](CHANGELOG.md).

## Tested
A test build of this change (the 1.0.94 source plus this fix), compiled on RenkuOS (hrev60072+1826, 64-bit), was installed there: names looked right at 32 pixels in a folder window. I did not see the Desktop before and after the fix, and did not try 40 pixels.

The release packages were built for 64-bit (against RenkuOS libraries) and on the 32-bit machine, and checked for missing symbols and file lists. The release packages themselves were not installed. The 32-bit build was not run, and nothing was run on Haiku itself.

## Install
Two SnakeTracker packages are attached: `snaketracker-1.0.95-1-x86_64.hpkg` for 64-bit Haiku and RenkuOS and `snaketracker-1.0.95-1-x86_gcc2.hpkg` for 32-bit Haiku (gcc 2 / hybrid). Download the one for your system and install it **for the whole system**, not for "home". A home install is silently ignored, because the file that tells Haiku to start the new Tracker and Deskbar is only read from the system location.

The optional package `snaketracker_scenemap-1.0.86-1-x86_64.hpkg` (64-bit only, 22 MB, unchanged, with the 1.0.86 release; the settings' "Get the recognition package" button fetches it) is what recognizes what is in the wallpaper: install it too, for the whole system, if you want the doodles to walk on the ground, float on water and go behind people and buildings. It needs the `opencv` package and runs for about a second each time the wallpaper changes, then ends. The network inside it is PP-MobileSeg from PaddleSeg (Apache License 2.0), trained on the ADE20K scene collection; see that collection's terms of use for yours.
