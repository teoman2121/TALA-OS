#!/bin/sh
# Olcum surumu: TALA_BENCH ile derler ve VDI uretir (out-bench/). Once sh build.sh calistirilmis olmali.
# Kullanim: sh tools/bench.sh   -> out-bench/bench.vdi
set -eu
cd "$(dirname "$0")/.."
[ -d build/esp/TALA/SYS ] || { echo "once sh build.sh" >&2; exit 1; }
rm -rf build-bench out-bench
mkdir -p build-bench out-bench
cp -R build/esp build-bench/esp
clang -target aarch64-pc-windows-msvc -ffreestanding -fno-stack-protector -fshort-wchar \
  -fno-builtin -fno-math-errno -mno-stack-arg-probe -mstrict-align -O3 -DTALA_BENCH \
  -Wall -Wno-unused-function -Wno-unused-const-variable -Wno-unused-variable -Wno-missing-braces \
  -Isrc -c src/os.c -o build-bench/os.obj
python3 tools/pelink.py build-bench/os.obj build-bench/esp/EFI/BOOT/BOOTAA64.EFI
mv build-bench/esp/EFI/BOOT/BOOTAA64.EFI.map build-bench/
xattr -cr build-bench/esp 2>/dev/null || true
hdiutil create -quiet -srcfolder build-bench/esp -fs "MS-DOS FAT32" -volname TALAHD -layout GPTSPUD \
  -size 512m -format UDTO build-bench/disk
VBoxManage convertfromraw build-bench/disk.cdr out-bench/bench.vdi --format VDI >/dev/null
ls -lh out-bench
