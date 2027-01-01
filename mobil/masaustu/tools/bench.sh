#!/bin/sh
# Olcum surumu: TALA_BENCH ile derler ve VDI uretir (out-bench/). Once sh build-open.sh (ya da build.sh) calistirilmis olmali.
# Kullanim: sh tools/bench.sh [build-open|build]   -> out-bench/bench.vdi
set -eu
cd "$(dirname "$0")/.."
[ -d "${1:-build-open}/esp/TALA/SYS" ] || { echo "once sh build-open.sh" >&2; exit 1; }
rm -rf build-bench out-bench
mkdir -p build-bench out-bench
cp -R "${1:-build-open}/esp" build-bench/esp
ci/derle.sh aarch64 build-bench/esp/EFI/BOOT/BOOTAA64.EFI -DTALA_BENCH
mv build-bench/esp/EFI/BOOT/BOOTAA64.EFI.map build-bench/
xattr -cr build-bench/esp 2>/dev/null || true
hdiutil create -quiet -srcfolder build-bench/esp -fs "MS-DOS FAT32" -volname TALAHD -layout GPTSPUD \
  -size 512m -format UDTO build-bench/disk
VBoxManage convertfromraw build-bench/disk.cdr out-bench/bench.vdi --format VDI >/dev/null
ls -lh out-bench
