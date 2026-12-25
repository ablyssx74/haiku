#!/bin/sh
# Builds the xfwm4-theme window decorator on Vitruvian: out/Xfwm-base, one add-on that each theme is a named copy of.
# It links into the running app_server, so it has to be built against the headers of that same app_server (./vos holds
# Vitruvian's source headers).
set -e
cd "$(dirname "$0")"
src=${VOS_SRC:-vos}
mkdir -p out
inc=""
for d in headers headers/build headers/build/config_headers headers/config headers/private headers/private/shared \
	headers/private/storage headers/private/system/arch/x86 headers/private/kernel/arch/x86 headers/libs/agg \
	$(sed -n '/^set($/,/^)/p' $src/build/headers.cmake | grep -o '"headers/os[^"]*"' | tr -d '"') headers/posix; do
	inc="$inc -I$src/$d"
done
for d in app interface graphics graphics/common input kernel support system shared locale libroot; do
	inc="$inc -I$src/headers/private/$d"
done
app=$src/src/servers/app
for d in "" /stackandtile /decorator /drawing /drawing/Painter /drawing/Painter/drawing_modes /font; do
	inc="$inc -iquote $app$d"
done
inc="$inc -iquote XfwmDecorator -I/usr/include/freetype2"
for f in XfwmDecorator XfwmTheme; do
	g++ -std=gnu++17 -fpermissive -w -O2 -fPIC -include LinuxBuildCompatibility.h $inc -c XfwmDecorator/$f.cpp -o out/$f.o
done
g++ -shared -Wl,-soname=Xfwm-decorator -o out/Xfwm-base out/XfwmDecorator.o out/XfwmTheme.o -lbe
# what app_server must supply when it loads the add-on: everything named here has to be one of its symbols
nm -D --undefined-only out/Xfwm-base | awk '{print $NF}' | sort > out/undefined
srv=${APP_SERVER:-/system/servers/app_server}
(for l in $srv $(ldd $srv | awk '/=>/{print $3}'); do
	nm -D --defined-only $l | awk '{print $NF}'; done) | sort -u > out/defined
echo "symbols app_server does not supply:"; comm -23 out/undefined out/defined | grep -v '^__gmon\|^_ITM\|^__cxa_finalize\|@GLIBC' || true
