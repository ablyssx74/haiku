# snaketracker 1.0.101

Tracker, Deskbar and menus with the hDesktop "snake trail" look.

## What's new
**The update window and the Wikimedia picture titles come out right on 32-bit Haiku** (32-bit only; the 64-bit package is the 1.0.99 one, unchanged)
- **The notes in the update window have their bullets, headings and bold text formatted.** The programs are built with gcc 2 on 32-bit Haiku, whose `std::string::compare(pos, n, "text")` is not a comparison of n characters from `pos`: "- " bullets, the "##" heading check and the `**bold**` marks were never found, so the notes showed raw marks. The same call stripped the "File:" from a Wikimedia Commons picture's title only on 64-bit. They compare with `strncmp` now.

Earlier versions: [CHANGELOG.md](CHANGELOG.md).

## Tested
The call was tried with the gcc 2 compiler of a 32-bit Haiku (hrev60419): it gives a difference for a text that matches. The 32-bit package was built there. The update window and the picture titles were not run with the new package.

## Install
Two SnakeTracker packages are attached: `snaketracker-1.0.99-1-x86_64.hpkg` for 64-bit Haiku and RenkuOS (the 1.0.99 one, unchanged) and `snaketracker-1.0.101-1-x86_gcc2.hpkg` for 32-bit Haiku (gcc 2 / hybrid). Download the one for your system and install it **for the whole system**, not for "home". A home install is silently ignored, because the file that tells Haiku to start the new Tracker and Deskbar is only read from the system location.

The optional package `snaketracker_scenemap-1.0.86-1-x86_64.hpkg` (64-bit only, 22 MB, unchanged, with the 1.0.86 release; the settings' "Get the recognition package" button fetches it) is what recognizes what is in the wallpaper: install it too, for the whole system, if you want the doodles to walk on the ground, float on water and go behind people and buildings. It needs the `opencv` package and runs for about a second each time the wallpaper changes, then ends. The network inside it is PP-MobileSeg from PaddleSeg (Apache License 2.0), trained on the ADE20K scene collection; see that collection's terms of use for yours.
