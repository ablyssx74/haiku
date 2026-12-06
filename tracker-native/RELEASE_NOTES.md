# snaketracker 1.0.96

Tracker, Deskbar and menus with the hDesktop "snake trail" look.

## What's new
**A Windows program with no icon of its own shows the Wine program's icon in the Deskbar** (64-bit and 32-bit)
- **Wine's small stock wine glass is no longer used.** A Windows program that has no icon of its own gets that picture from Wine, which looked rough and pixelated when enlarged. The Deskbar now recognises it and shows the icon of the Wine program instead, which is sharp at any size. A program with an icon of its own, docked or running, keeps it.

Earlier versions: [CHANGELOG.md](CHANGELOG.md).

## Tested
This change was compiled on RenkuOS (hrev60072+1826, 64-bit) as part of the release build. The Deskbar with it was not run: the rule that recognises the stock picture was checked against the saved Wine icons on the test machine (it matched 72 of them, all the stock one), and the same rule is in hDesktop 1.4.19.

The release packages were built for 64-bit (on RenkuOS) and on the 32-bit machine, and checked for missing symbols and file lists. The release packages themselves were not installed. The 32-bit build was not run, and nothing was run on Haiku itself.

## Install
Two SnakeTracker packages are attached: `snaketracker-1.0.96-1-x86_64.hpkg` for 64-bit Haiku and RenkuOS and `snaketracker-1.0.96-1-x86_gcc2.hpkg` for 32-bit Haiku (gcc 2 / hybrid). Download the one for your system and install it **for the whole system**, not for "home". A home install is silently ignored, because the file that tells Haiku to start the new Tracker and Deskbar is only read from the system location.

The optional package `snaketracker_scenemap-1.0.86-1-x86_64.hpkg` (64-bit only, 22 MB, unchanged, with the 1.0.86 release; the settings' "Get the recognition package" button fetches it) is what recognizes what is in the wallpaper: install it too, for the whole system, if you want the doodles to walk on the ground, float on water and go behind people and buildings. It needs the `opencv` package and runs for about a second each time the wallpaper changes, then ends. The network inside it is PP-MobileSeg from PaddleSeg (Apache License 2.0), trained on the ADE20K scene collection; see that collection's terms of use for yours.
