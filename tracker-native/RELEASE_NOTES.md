# snaketracker 1.0.93

Tracker, Deskbar and menus with the hDesktop "snake trail" look.

## What's new
**Fixes**
- **SnakeTracker loads with `gcc_syslibs` 13.3.0** (64-bit). On such a system the new Tracker and Deskbar did not start and Haiku's own ran instead; the syslog said `version "CXXABI_1.3.15" not found (required by libtracker.so)`. Earlier 64-bit releases, 1.0.92 included, have this fault. No newer `gcc_syslibs` is needed.
- **"Restart now" replaces Haiku's own Tracker and Deskbar.** When SnakeTracker's could not run and Haiku's had taken over, the restart offered after an update left Haiku's running. If you are on Haiku's now, install this version and click **Restart now**.

Earlier versions: [CHANGELOG.md](CHANGELOG.md).

## Tested
On a Haiku with `gcc_syslibs` 13.3.0 (hrev60377, 64-bit, in a virtual machine) the released 1.0.92 did not load; after upgrading to a test build of the fix, compiled there, and clicking Restart now, SnakeTracker's Tracker and Deskbar came back by themselves. A test build made the way releases are made (gcc 15) was run on RenkuOS (hrev60072+1745, which has `gcc_syslibs` 15.3.0).

The release packages were built on old Haiku (64-bit, against RenkuOS's headers and libraries) and on the 32-bit machine, and checked for missing symbols (none) and file lists (the same as 1.0.92's). The 64-bit release package was installed on the 13.3.0 system (over a test build of the fix) and on old Haiku (hrev60531, over 1.0.92), and Tracker and the Deskbar came back from it after the restart. The 32-bit package was not installed or run.

## Install
Two SnakeTracker packages are attached: `snaketracker-1.0.93-1-x86_64.hpkg` for 64-bit Haiku and RenkuOS and `snaketracker-1.0.93-1-x86_gcc2.hpkg` for 32-bit Haiku (gcc 2 / hybrid). Download the one for your system and install it **for the whole system**, not for "home". A home install is silently ignored, because the file that tells Haiku to start the new Tracker and Deskbar is only read from the system location.

The optional package `snaketracker_scenemap-1.0.86-1-x86_64.hpkg` (64-bit only, 22 MB, unchanged, with the 1.0.86 release; the settings' "Get the recognition package" button fetches it) is what recognizes what is in the wallpaper: install it too, for the whole system, if you want the doodles to walk on the ground, float on water and go behind people and buildings. It needs the `opencv` package and runs for about a second each time the wallpaper changes, then ends. The network inside it is PP-MobileSeg from PaddleSeg (Apache License 2.0), trained on the ADE20K scene collection; see that collection's terms of use for yours.
