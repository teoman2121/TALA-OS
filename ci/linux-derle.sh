#!/bin/bash
# Masaustunun Linux surumunu ve yardimcilarini derler.   ci/linux-derle.sh <cikti-klasoru> [ek bayraklar]
# Gerekenler (Debian): gcc pkg-config libwlroots-0.18-dev libxcb-icccm4-dev libxcb-ewmh-dev libgdk-pixbuf-2.0-dev wayland-protocols libwayland-bin
set -euo pipefail
cd "$(dirname "$0")/.."
o=$1; shift
ara=$(mktemp -d)   # nesne dosyalari
mkdir -p "$o"
wl=$(pkg-config --list-all | awk '/^wlroots-/ {print $1}' | sort -V | tail -1)
b=$(pkg-config --cflags --libs "$wl" wayland-server xkbcommon pixman-1 xcb xcb-icccm xcb-ewmh libdrm)
# wlroots basliklarinin istedigi protokol basliklari
wp=$(pkg-config --variable=pkgdatadir wayland-protocols)
find "$wp" -name '*.xml' | while read -r x; do wayland-scanner server-header "$x" "$ara/$(basename "$x" .xml)-protocol.h"; done
is=()
gcc -DTALA_LINUX -O3 -fno-strict-aliasing -fno-builtin -Wall -Wno-unused-function -Wno-unused-const-variable -Wno-unused-variable \
  -Wno-missing-braces -Wno-pointer-sign -Wno-array-bounds "$@" -Isrc -c src/os.c -o "$ara/os.o" & is+=($!)
gcc -O2 -Wall -Wextra -Wno-unused-parameter "$@" -Isrc/linux -c src/linux/posix.c -o "$ara/posix.o" & is+=($!)
gcc -O2 -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers "$@" -Isrc/linux -I"$ara" $b -c src/linux/konak_wl.c -o "$ara/konak.o" & is+=($!)
gcc -O2 -Wall "$@" src/linux/tala_ac.c -o "$o/tala-ac" & is+=($!)
gcc -O2 -Wall "$@" src/linux/tala_simge.c -o "$o/tala-simge" $(pkg-config --cflags --libs gdk-pixbuf-2.0) & is+=($!)
gcc -O2 -Wall "$@" src/linux/tala_bildirim.c -o "$o/tala-bildirim" $(pkg-config --cflags --libs gio-2.0) & is+=($!)
for p in "${is[@]}"; do wait "$p"; done
gcc "$ara/konak.o" "$ara/posix.o" "$ara/os.o" -o "$o/tala" "$@" $b -lm -pthread
ls -l "$o"
