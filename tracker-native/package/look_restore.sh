#!/bin/sh
# Run by the system's package service when this package is removed, and also when another version replaces it.
# SnakeControlLook goes with the package: if it is the control look, the default one is put back.
packages="/boot/system/packages /boot/home/config/packages"
for folder in $packages; do
	for file in "$folder"/snaketracker-[0-9]*.hpkg; do
		# an update: another version of this package is already there
		[ -e "$file" ] && exit 0
	done
done
"$(dirname "$0")/../../apps/SnakeTracker/SnakeTrackerIconRestore" look
exit 0
