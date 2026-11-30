#!/bin/sh
# Run by the system's package service when this package is removed, and also when another version replaces it.
# With an icon theme applied, removing the last program that can change it puts the user's own icons back.
packages="/boot/system/packages /boot/home/config/packages"
installed() {
	for folder in $packages; do
		for file in "$folder"/$1-[0-9]*.hpkg; do
			[ -e "$file" ] && return 0
		done
	done
	return 1
}
# an update: another version of this package is already there
installed snaketracker && exit 0
# hdesktop, if it stays and has the icon themes, can still change them
for there in /boot/system/data/hdesktop/hDesktopIconRestore /boot/home/config/data/hdesktop/hDesktopIconRestore; do
	[ -x "$there" ] && installed hdesktop && exit 0
done
"$(dirname "$0")/../../apps/SnakeTracker/SnakeTrackerIconRestore"
# (never a reason to report the removal as failed)
exit 0
