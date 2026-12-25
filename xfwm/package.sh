#!/bin/sh
# Builds xfwm-themes-vitruvian_<version>_<arch>.deb after build.sh. It only adds files: one add-on per theme in
# /system/add-ons/decorators (chosen in Appearance, or with `setdecor`), the pictures in /system/data/xfwm4-themes.
set -e
cd "$(dirname "$0")"
ver=1.0.22-3
vos=$(dpkg-query -W -f='${Version}' vos)
arch=$(dpkg --print-architecture)
root=$(mktemp -d)
trap 'rm -rf "$root"' EXIT
add=$root/system/add-ons/decorators
data=$root/system/data/xfwm4-themes
mkdir -p "$root/DEBIAN" "$add" "$data" "$root/usr/share/doc/xfwm-themes-vitruvian"
cp themes/COPYING themes/AUTHORS "$root/usr/share/doc/xfwm-themes-vitruvian/"
for dir in themes/*/; do
	t=$(basename "$dir")
	[ -f "$dir/themerc" ] || continue
	mkdir -p "$data/$t"
	cp "$dir"/themerc "$dir"/*.xpm "$data/$t/"
	cp "$dir"/*.png "$data/$t/" 2>/dev/null || true
	sed "s/\"xfwm4 theme\"/\"xfwm4: $t\"/" XfwmDecorator/resources.rdef > out/res.rdef
	rc -o out/res.rsrc out/res.rdef
	cp out/Xfwm-base "$add/Xfwm-$t"
	xres -o "$add/Xfwm-$t" out/res.rsrc
done
cat > "$root/DEBIAN/control" <<END
Package: xfwm-themes-vitruvian
Version: $ver
Architecture: $arch
Depends: vos (>= 0.7.0), vos-abi-2
Maintainer: ablyssx74
Section: x11
Priority: optional
Description: xfwm4 window frame themes for Vitruvian
 Choose one in Appearance, under the window decorator. The themes are from xfwm4-themes (GPL).
END
chmod -R u=rwX,go=rX "$root"
chmod 755 "$add"/*
dpkg-deb --root-owner-group --build "$root" "xfwm-themes-vitruvian_${ver}_${arch}.deb"
echo "themes: $(ls "$add" | wc -l)"
