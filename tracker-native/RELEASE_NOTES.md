# snaketracker 1.0.97

Tracker, Deskbar and menus with the hDesktop "snake trail" look.

## What's new
**The Deskbar shows the icons you gave programs in hDesktop** (64-bit)
- **A program's tab has the icon you chose for it in hDesktop** ("Edit Icon" in its dock), not only the one of its file. The Deskbar reads hDesktop's settings and looks again every second, so setting an icon, or going back to the original one, shows on the tab within about a second without restarting the Deskbar.

Earlier versions: [CHANGELOG.md](CHANGELOG.md).

## Tested
The Deskbar change was tried on old Haiku (hrev60531, 64-bit): with a package built for this version and installed there, a program given an icon in hDesktop showed it on its Deskbar tab. It was not run on RenkuOS. The 32-bit Deskbar does not have this change (the 32-bit compiler cannot build the part that reads hDesktop's icons).

The release packages were built for 64-bit (on old Haiku, against RenkuOS's headers and libraries) and on the 32-bit machine, and checked for missing symbols and file lists. The release packages themselves were not installed. The 32-bit build was not run.

## Install
Two SnakeTracker packages are attached: `snaketracker-1.0.97-1-x86_64.hpkg` for 64-bit Haiku and RenkuOS and `snaketracker-1.0.97-1-x86_gcc2.hpkg` for 32-bit Haiku (gcc 2 / hybrid). Download the one for your system and install it **for the whole system**, not for "home". A home install is silently ignored, because the file that tells Haiku to start the new Tracker and Deskbar is only read from the system location.

The optional package `snaketracker_scenemap-1.0.86-1-x86_64.hpkg` (64-bit only, 22 MB, unchanged, with the 1.0.86 release; the settings' "Get the recognition package" button fetches it) is what recognizes what is in the wallpaper: install it too, for the whole system, if you want the doodles to walk on the ground, float on water and go behind people and buildings. It needs the `opencv` package and runs for about a second each time the wallpaper changes, then ends. The network inside it is PP-MobileSeg from PaddleSeg (Apache License 2.0), trained on the ADE20K scene collection; see that collection's terms of use for yours.
