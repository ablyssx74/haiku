# snaketracker 1.0.103

Tracker, Deskbar and menus with the hDesktop "snake trail" look.

## What's new
**Restart keeps the replicants on your desktop** (64-bit and 32-bit)
- **"Restart SnakeTracker" in the SnakeTracker settings no longer loses the replicants on the desktop** (SuperMusicThingy's mini player, for one). It ended Tracker without letting it quit, so Tracker never saved its desktop and a replicant added since the last clean quit was gone after the restart. Tracker and the Deskbar are now asked to quit; the helper that starts them again waits for them, and ends one that has not quit after ten seconds.

Earlier versions: [CHANGELOG.md](CHANGELOG.md).

## Tested
Both packages were built (64-bit on a 64-bit Haiku, hrev60531; 32-bit on a 32-bit Haiku, hrev60419) and tried on both: a desktop replicant is still there after "Restart SnakeTracker".

## Install
Two SnakeTracker packages are attached: `snaketracker-1.0.103-1-x86_64.hpkg` for 64-bit Haiku and RenkuOS and `snaketracker-1.0.103-1-x86_gcc2.hpkg` for 32-bit Haiku (gcc 2 / hybrid). Download the one for your system and install it **for the whole system**, not for "home". A home install is silently ignored, because the file that tells Haiku to start the new Tracker and Deskbar is only read from the system location.

The optional package `snaketracker_scenemap-1.0.86-1-x86_64.hpkg` (64-bit only, 22 MB, unchanged, with the 1.0.86 release; the settings' "Get the recognition package" button fetches it) is what recognizes what is in the wallpaper: install it too, for the whole system, if you want the doodles to walk on the ground, float on water and go behind people and buildings. It needs the `opencv` package and runs for about a second each time the wallpaper changes, then ends. The network inside it is PP-MobileSeg from PaddleSeg (Apache License 2.0), trained on the ADE20K scene collection; see that collection's terms of use for yours.
