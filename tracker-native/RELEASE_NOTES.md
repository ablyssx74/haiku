# snaketracker 1.0.99

Tracker, Deskbar and menus with the hDesktop "snake trail" look.

## What's new
**The Deskbar's rounded corners are real on Looncraz's Haiku** (64-bit and 32-bit)
- **On a Haiku with Looncraz's compositor the corners are cut out of the window, not painted over it.** Until now each corner was a small picture of the wallpaper behind the Deskbar, so it looked wrong over a window or anything else that was not the wallpaper. Now the Deskbar's window is see-through at the corners, and whatever is behind shows. Old Haiku and RenkuOS draw the corners as before. If you switch the compositor on or off in Appearance, restart the Deskbar.

Earlier versions: [CHANGELOG.md](CHANGELOG.md).

## Tested
On a Haiku VM with Looncraz's compositor (hrev60337+345, 64-bit), with a test build of the same source, the corners showed what was behind the Deskbar. Old Haiku and RenkuOS were not run with this build; the code that draws their corners is unchanged. The release packages were built for 64-bit on RenkuOS (hrev60072+2088) and for 32-bit on the 32-bit machine, and were not installed. The 32-bit build was not run.

## Install
Two SnakeTracker packages are attached: `snaketracker-1.0.99-1-x86_64.hpkg` for 64-bit Haiku and RenkuOS and `snaketracker-1.0.99-1-x86_gcc2.hpkg` for 32-bit Haiku (gcc 2 / hybrid). Download the one for your system and install it **for the whole system**, not for "home". A home install is silently ignored, because the file that tells Haiku to start the new Tracker and Deskbar is only read from the system location.

The optional package `snaketracker_scenemap-1.0.86-1-x86_64.hpkg` (64-bit only, 22 MB, unchanged, with the 1.0.86 release; the settings' "Get the recognition package" button fetches it) is what recognizes what is in the wallpaper: install it too, for the whole system, if you want the doodles to walk on the ground, float on water and go behind people and buildings. It needs the `opencv` package and runs for about a second each time the wallpaper changes, then ends. The network inside it is PP-MobileSeg from PaddleSeg (Apache License 2.0), trained on the ADE20K scene collection; see that collection's terms of use for yours.
