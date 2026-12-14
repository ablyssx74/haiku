# SnakeTracker for Vitruvian

Vitruvian's Tracker and Deskbar with SnakeTracker merged in. Build on Vitruvian:

    make -C tracker-native -j6
    ./package.sh                                  # snaketracker_<version>_amd64.deb
    ./package-themes.sh snake_icon_themes-1.tar.gz   # snaketracker-icon-themes_1_all.deb

The packages install only on the `vos` version they were built on. Remove with `sudo apt remove snaketracker` (choose
"My icons" first).

Not ported: the space game (Media Kit), wallpaper recognition, the built-in updater (use Ablyss Package Manager).
Known faults: a renamed file can show a blank name, and the sidebar can go blank, until the window is reopened.

`headers/` holds Vitruvian's private headers. hDesktop's Vitruvian build (hDesktop repository, branch `vitruvian`) uses
this folder as its `PRIVATE_ROOT`.
