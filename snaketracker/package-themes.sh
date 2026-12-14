#!/bin/sh
# Builds snaketracker-icon-themes_2_all.deb on Vitruvian from snake_icon_themes-1.tar.gz (given as $1).
# The themes go to /system/data/IconThemes, where SnakeTracker (and hDesktop) look for them. CREDITS.txt goes along.
set -e
here=$(cd "$(dirname "$0")" && pwd)
root=$(mktemp -d)
trap 'rm -rf "$root"' EXIT
mkdir -p "$root/DEBIAN" "$root/system/data" "$root/usr/share/doc/snaketracker-icon-themes" "$root/tmp"
tar xzf "$1" -C "$root/tmp"
mv "$root/tmp/IconThemes" "$root/system/data/IconThemes"
mv "$root/tmp/CREDITS.txt" "$root/usr/share/doc/snaketracker-icon-themes/"
rmdir "$root/tmp"
cat > "$root/DEBIAN/control" <<END
Package: snaketracker-icon-themes
Version: 2
Architecture: all
Maintainer: ablyssx74
Section: graphics
Priority: optional
Description: Icon themes for SnakeTracker (Nuvola, Crystal, IcOsX, Gartoon, McClintock, zuMi, Kids)
 Choose one in SnakeTracker Settings, under Themes. The pictures belong to their authors: see CREDITS.txt.
END
chmod -R u=rwX,go=rX "$root"
dpkg-deb --root-owner-group --build "$root" "$here/snaketracker-icon-themes_2_all.deb"
