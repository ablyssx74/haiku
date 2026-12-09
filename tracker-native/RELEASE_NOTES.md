# snaketracker 1.0.98

Tracker, Deskbar and menus with the hDesktop "snake trail" look.

## What's new
**The shell themes (QNX, XP style, 11 style) show the icons you gave programs** (64-bit)
- **The lists and menus use the icon you chose in hDesktop** ("Edit Icon"): the pinned programs and the programs of the Applications menus, including programs that live in a folder of their own, such as Firefox. One lookup serves every theme and the app drawer.

**The Deskbar follows a change of workspace to the end** (64-bit and 32-bit)
- **With "follow the wallpaper" on, the header no longer stays out of step.** After a switch to a workspace with another wallpaper the Deskbar makes its panel again twice, a little after the switch, and paints everything, so the header and the rest have the same colors without a click.

Earlier versions: [CHANGELOG.md](CHANGELOG.md).

## Tested
On old Haiku (hrev60531, 64-bit), with test builds, the Deskbar's colors stayed in step across switches of workspace. The shell themes' code is the same as in hDesktop 1.4.27, where the QNX, XP style and 11 style menus showed an icon chosen for Firefox; the themes inside the Deskbar itself were not run. Nothing was run on RenkuOS. The 32-bit Deskbar has the workspace fix; the shell themes are 64-bit only.

The release packages were built for 64-bit (on old Haiku, against RenkuOS's headers and libraries) and on the 32-bit machine, and checked for missing symbols and file lists. The release packages themselves were not installed. The 32-bit build was not run.

## Install
Two SnakeTracker packages are attached: `snaketracker-1.0.98-1-x86_64.hpkg` for 64-bit Haiku and RenkuOS and `snaketracker-1.0.98-1-x86_gcc2.hpkg` for 32-bit Haiku (gcc 2 / hybrid). Download the one for your system and install it **for the whole system**, not for "home". A home install is silently ignored, because the file that tells Haiku to start the new Tracker and Deskbar is only read from the system location.

The optional package `snaketracker_scenemap-1.0.86-1-x86_64.hpkg` (64-bit only, 22 MB, unchanged, with the 1.0.86 release; the settings' "Get the recognition package" button fetches it) is what recognizes what is in the wallpaper: install it too, for the whole system, if you want the doodles to walk on the ground, float on water and go behind people and buildings. It needs the `opencv` package and runs for about a second each time the wallpaper changes, then ends. The network inside it is PP-MobileSeg from PaddleSeg (Apache License 2.0), trained on the ADE20K scene collection; see that collection's terms of use for yours.
