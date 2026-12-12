# snaketracker 1.0.102

Tracker, Deskbar and menus with the hDesktop "snake trail" look.

## What's new
**The Deskbar follows the primary monitor** (64-bit and 32-bit)
- **With two monitors combined into one wide desktop, the Deskbar, the shell themes' bars, the window switcher and the calendar go on the primary monitor.** Until now the Deskbar took the two for one screen, so its right corner was on the right monitor and its full-width row ran across both. Which one is primary comes from "Primary monitor" in Screen preferences (the Screen of the screen_primary or screen_primary_renku package) as the Nebula driver 0.0.2-25 keeps it; without that menu the left one is used. A change is followed within a couple of seconds. With one monitor nothing changes.
- **The shell themes leave windows on the other monitor alone** when they keep maximized windows clear of their bars.

Earlier versions: [CHANGELOG.md](CHANGELOG.md).

## Tested
Both packages were built (64-bit on RenkuOS, 32-bit on a 32-bit Haiku, hrev60419). They were not installed or run, so the Deskbar on two monitors has not been seen yet.

## Install
Two SnakeTracker packages are attached: `snaketracker-1.0.102-1-x86_64.hpkg` for 64-bit Haiku and RenkuOS and `snaketracker-1.0.102-1-x86_gcc2.hpkg` for 32-bit Haiku (gcc 2 / hybrid). Download the one for your system and install it **for the whole system**, not for "home". A home install is silently ignored, because the file that tells Haiku to start the new Tracker and Deskbar is only read from the system location.

The optional package `snaketracker_scenemap-1.0.86-1-x86_64.hpkg` (64-bit only, 22 MB, unchanged, with the 1.0.86 release; the settings' "Get the recognition package" button fetches it) is what recognizes what is in the wallpaper: install it too, for the whole system, if you want the doodles to walk on the ground, float on water and go behind people and buildings. It needs the `opencv` package and runs for about a second each time the wallpaper changes, then ends. The network inside it is PP-MobileSeg from PaddleSeg (Apache License 2.0), trained on the ADE20K scene collection; see that collection's terms of use for yours.
