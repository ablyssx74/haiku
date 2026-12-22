# snaketracker 1.0.104

Tracker, Deskbar and menus with the hDesktop "snake trail" look.

## What's new
**The desktop no longer stands still for minutes at start-up** (64-bit and 32-bit)
- **A fresh desktop with icons to place could stand still for a minute or two, and the Deskbar with it.** Tracker asked the Deskbar for its frame once for every icon it placed and waited for the answer without limit, while the Deskbar was waiting (up to two seconds) for Tracker's answer about the picture behind its wallpaper panel. Each icon cost one of those time-outs. Tracker now asks with a time limit of a third of a second, and after a miss uses the last frame it knew for a few seconds instead of asking again.

Earlier versions: [CHANGELOG.md](CHANGELOG.md).

## Tested
Both packages were built (64-bit on a 64-bit Haiku, hrev60531; 32-bit on a 32-bit Haiku, hrev60419).

## Install
Two SnakeTracker packages are attached: `snaketracker-1.0.104-1-x86_64.hpkg` for 64-bit Haiku and RenkuOS and `snaketracker-1.0.104-1-x86_gcc2.hpkg` for 32-bit Haiku (gcc 2 / hybrid). Download the one for your system and install it **for the whole system**, not for "home". A home install is silently ignored, because the file that tells Haiku to start the new Tracker and Deskbar is only read from the system location.

The optional package `snaketracker_scenemap-1.0.86-1-x86_64.hpkg` (64-bit only, 22 MB, unchanged, with the 1.0.86 release; the settings' "Get the recognition package" button fetches it) is what recognizes what is in the wallpaper: install it too, for the whole system, if you want the doodles to walk on the ground, float on water and go behind people and buildings. It needs the `opencv` package and runs for about a second each time the wallpaper changes, then ends. The network inside it is PP-MobileSeg from PaddleSeg (Apache License 2.0), trained on the ADE20K scene collection; see that collection's terms of use for yours.
