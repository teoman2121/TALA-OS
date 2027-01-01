#!/bin/bash
# Masaustunun Linux surumunu ve yardimcilarini derler.   [CAPRAZ=arm-linux-gnueabihf] ci/linux-derle.sh <cikti-klasoru> [ek bayraklar]
# Gerekenler (Debian): gcc pkg-config libwlroots-*-dev libxcb-icccm4-dev libxcb-ewmh-dev libgdk-pixbuf-2.0-dev wayland-protocols libwayland-bin
# KOKLU: baska bir sistemin kok klasoru (Arch kitapliklariyla derlemek icin)
# CAPRAZ: capraz derleyicinin uclusu; kitapliklarin o mimarideki -dev paketleri kurulu olmali (dpkg --add-architecture)
set -euo pipefail
cd "$(dirname "$0")/.."
o=$1; shift
cc=${CAPRAZ:+$CAPRAZ-}gcc
[ -z "${CAPRAZ:-}" ] || export PKG_CONFIG_LIBDIR="/usr/lib/${CAPRAZ_YOL:-$CAPRAZ}/pkgconfig:/usr/share/pkgconfig"
if [ -n "${KOKLU:-}" ]; then # baska bir sistemin basliklari ve kitapliklari (ci/arch-kok.sh)
  cc="$cc --sysroot=$KOKLU"
  export PKG_CONFIG_SYSROOT_DIR=$KOKLU PKG_CONFIG_LIBDIR=$KOKLU/usr/lib/pkgconfig:$KOKLU/usr/share/pkgconfig
fi
ara=$(mktemp -d)   # nesne dosyalari
mkdir -p "$o"
wl=$(pkg-config --list-all | awk '/^wlroots-/ {print $1}' | sort -V | tail -1)
b=$(pkg-config --cflags --libs "$wl" wayland-server xkbcommon pixman-1 xcb xcb-icccm xcb-ewmh libdrm)
! pkg-config --exists libinput || b="$b $(pkg-config --cflags --libs libinput) -DTALA_LIBINPUT" # dokunmatik yuzey ayarlari
# wlroots basliklarinin istedigi protokol basliklari
wp=$(pkg-config --variable=pkgdatadir wayland-protocols)
[ -d "$wp" ] || wp=${KOKLU:-}$wp
find "$wp" -name '*.xml' | while read -r x; do wayland-scanner server-header "$x" "$ara/$(basename "$x" .xml)-protocol.h"; done
is=()
masa() { # $1: nesne adi, sonra mimari bayraklari
  local n=$1; shift
  $cc -DTALA_LINUX -O3 -fno-strict-aliasing -fno-builtin -Wall -Wno-unused-function -Wno-unused-const-variable -Wno-unused-variable \
    -Wno-missing-braces -Wno-pointer-sign -Wno-array-bounds "$@" -Isrc -c src/os.c -o "$ara/$n.o"
}
mimari=$($cc -dumpmachine)
case $mimari in
  i[3-6]86*) set -- "$@" -msse2 -mfpmath=sse ;;
esac
masa os "$@" & is+=($!)
case $mimari in x86_64*) masa os-v3 -march=x86-64-v3 "$@" & is+=($!) ;; esac   # AVX2'li islemciler icin ikinci surum
$cc -O2 -Wall -Wextra -Wno-unused-parameter "$@" -Isrc/linux -c src/linux/posix.c -o "$ara/posix.o" & is+=($!)
$cc -O2 -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers "$@" -Isrc/linux -I"$ara" $b -c src/linux/konak_wl.c -o "$ara/konak.o" & is+=($!)
$cc -O2 -Wall "$@" src/linux/tala_ac.c -o "$o/tala-ac" & is+=($!)
$cc -O2 -Wall "$@" src/linux/tala_simge.c -o "$o/tala-simge" $(pkg-config --cflags --libs gdk-pixbuf-2.0) & is+=($!)
$cc -O2 -Wall "$@" -Isrc/linux src/linux/tala_uyg.c -o "$o/tala-uyg" $(pkg-config --cflags --libs gio-unix-2.0 gdk-pixbuf-2.0) & is+=($!)
$cc -O2 -Wall "$@" src/linux/tala_bildirim.c -o "$o/tala-bildirim" $(pkg-config --cflags --libs gio-2.0) & is+=($!)
for p in "${is[@]}"; do wait "$p"; done
$cc "$ara/konak.o" "$ara/posix.o" "$ara/os.o" -o "$o/tala" "$@" $b -lm -pthread
[ ! -f "$ara/os-v3.o" ] || $cc "$ara/konak.o" "$ara/posix.o" "$ara/os-v3.o" -o "$o/tala-v3" "$@" $b -lm -pthread
ls -l "$o"
