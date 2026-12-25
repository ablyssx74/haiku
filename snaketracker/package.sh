#!/bin/sh
# Builds snaketracker_<version>_<arch>.deb on Vitruvian, after `make -C tracker-native`.
# The package takes /system/Tracker's place with a dpkg diversion, because Vitruvian starts Tracker from that fixed path;
# removing the package puts the original back. Its libtracker.so stays private, in /usr/lib/snaketracker.
set -e
cd "$(dirname "$0")"
OUT=tracker-native/out
ver=$(sed -n 's/.*\([0-9][0-9]*\.[0-9][0-9]*\.[0-9][0-9]*\).*/\1/p' tracker-native/VERSION | head -1)
vos=$(dpkg-query -W -f='${Version}' vos)
arch=$(dpkg --print-architecture)
root=$(mktemp -d)
trap 'rm -rf "$root"' EXIT
mkdir -p "$root/DEBIAN" "$root/system/servers" "$root/usr/lib/snaketracker"
install -m 755 $OUT/snaketracker_server "$root/system/servers/snaketracker_server"
mkdir -p "$root/system/add-ons/control_look"
install -m 755 $OUT/SnakeControlLook "$root/system/add-ons/control_look/SnakeControlLook"
install -m 755 $OUT/Tracker "$root/system/Tracker"
# what "Get themes" runs
install -m 755 $OUT/SnakeTrackerUpdateHelper "$root/usr/lib/snaketracker/SnakeTrackerUpdateHelper"
install -m 755 $OUT/Deskbar "$root/system/Deskbar"
# the scenes of the Animated Doodles
mkdir -p "$root/system/data/AnimatedWallpapers"
cp -r tracker-native/animated/. "$root/system/data/AnimatedWallpapers/"
cp -a $OUT/lib/libtracker.so "$root/usr/lib/snaketracker/"
# the switch between this Tracker and Deskbar and the stock ones (vos-tracker stock|snake|status): a flag file and a boot job
mkdir -p "$root/usr/libexec" "$root/usr/bin" "$root/usr/lib/systemd/system"
install -m 755 switch/vos-tracker-mode "$root/usr/libexec/vos-tracker-mode"
install -m 755 switch/vos-tracker "$root/usr/bin/vos-tracker"
install -m 644 switch/vos-tracker-mode.service "$root/usr/lib/systemd/system/vos-tracker-mode.service"
# puts the icons back when an update dropped the attributes of the programs above
install -m 755 switch/snaketracker-attrs "$root/usr/libexec/snaketracker-attrs"
install -m 644 switch/snaketracker-attrs.service "$root/usr/lib/systemd/system/snaketracker-attrs.service"
# (the resources added to a binary are also kept in its attributes on Vitruvian: the file itself carries them)
cat > "$root/DEBIAN/control" <<END
Package: snaketracker
Version: $ver-37
Architecture: $arch
Depends: vos (>= 0.7.0+git250), vos-abi-2, vos (<< 0.8~), libcurl4t64, pkexec
Maintainer: ablyssx74
Section: x11
Priority: optional
Description: SnakeTracker, Vitruvian's Tracker and Deskbar with the SnakeTracker look and features
 Replaces the running Tracker and Deskbar from the next login. Removing the package restores the original.
END
cat > "$root/DEBIAN/preinst" <<'END'
#!/bin/sh
set -e
if [ "$1" = install ] || [ "$1" = upgrade ]; then
	dpkg-divert --package snaketracker --add --rename --divert /system/Tracker.vitruvian /system/Tracker
	dpkg-divert --package snaketracker --add --rename --divert /system/Deskbar.vitruvian /system/Deskbar
fi
END
cat > "$root/DEBIAN/postrm" <<'END'
#!/bin/sh
set -e
if [ "$1" = remove ] || [ "$1" = abort-install ]; then
	dpkg-divert --package snaketracker --remove --rename --divert /system/Tracker.vitruvian /system/Tracker
	dpkg-divert --package snaketracker --remove --rename --divert /system/Deskbar.vitruvian /system/Deskbar
fi
END
cat > "$root/DEBIAN/postinst" <<'END'
#!/bin/sh
# a .deb carries no file attributes, and icons and signatures are looked up in them: copied from the resources
for f in /system/Tracker /system/Deskbar /system/servers/snaketracker_server \
	/usr/lib/snaketracker/SnakeTrackerUpdateHelper; do
	resattr -O -o "$f" "$f" 2>/dev/null || true
done
systemctl enable vos-tracker-mode.service snaketracker-attrs.service >/dev/null 2>&1 || true
END
cat > "$root/DEBIAN/prerm" <<'END'
#!/bin/sh
if [ "$1" = remove ]; then
	systemctl disable vos-tracker-mode.service snaketracker-attrs.service >/dev/null 2>&1 || true
fi
exit 0
END
chmod 755 "$root/DEBIAN/preinst" "$root/DEBIAN/postrm" "$root/DEBIAN/postinst" "$root/DEBIAN/prerm"
chmod -R u=rwX,go=rX "$root"
dpkg-deb --root-owner-group --build "$root" "snaketracker_${ver}-37_${arch}.deb"
