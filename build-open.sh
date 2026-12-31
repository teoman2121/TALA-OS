#!/bin/sh
# Yayinlanan surum (macOS'ta): ozgun gorsellerle ARM64 ISO ve VDI -> out-open/
# Gorsel paketi assets/ASSETS.BIN olarak depoda durur; diger mimarileri CI bu paketle derler.
set -eu
cd "$(dirname "$0")"
rm -rf build-open out-open
mkdir -p build-open/esp/EFI/BOOT build-open/esp/TALA/SYS out-open assets

clang -O2 -fobjc-arc -DTALA_OPEN tools/mkassets.m -o build-open/mkassets \
  -framework AppKit -framework CoreText -framework ImageIO -framework UniformTypeIdentifiers -framework CoreImage
build-open/mkassets assets account-url.txt
cp assets/ASSETS.BIN build-open/esp/TALA/SYS/
cp assets/FONTS.txt build-open/esp/TALA/SYS/FONTS.TXT
cp assets/OFL.txt build-open/esp/TALA/SYS/OFL.TXT

clang -target aarch64-pc-windows-msvc -ffreestanding -fno-stack-protector -fshort-wchar \
  -fno-builtin -fno-math-errno -mno-stack-arg-probe -mstrict-align -O3 \
  -Wall -Wno-unused-function -Wno-unused-const-variable -Wno-unused-variable -Wno-missing-braces \
  -Isrc -c src/os.c -o build-open/os.obj
python3 tools/pelink.py build-open/os.obj build-open/esp/EFI/BOOT/BOOTAA64.EFI
mv build-open/esp/EFI/BOOT/BOOTAA64.EFI.map build-open/
printf 'fs0:\\EFI\\BOOT\\BOOTAA64.EFI\r\n' > build-open/esp/startup.nsh
xattr -cr build-open/esp 2>/dev/null || true

# VDI ve ISO birbirinden bagimsiz: ayni anda
vdi() {
  hdiutil create -quiet -srcfolder build-open/esp -fs "MS-DOS FAT32" -volname TALAHD -layout GPTSPUD \
    -size 512m -format UDTO build-open/disk
  VBoxManage convertfromraw build-open/disk.cdr out-open/TALA-OS-arm64.vdi --format VDI >/dev/null
}
iso() {
  mkdir -p build-open/iso/EFI/BOOT
  cp build-open/esp/EFI/BOOT/BOOTAA64.EFI build-open/iso/EFI/BOOT/
  hdiutil create -quiet -srcfolder build-open/esp -fs "MS-DOS FAT32" -volname TALAHD -layout NONE \
    -size 64m -format UDTO build-open/efi
  cp build-open/efi.cdr build-open/iso/efiboot.img
  hdiutil makehybrid -quiet -iso -joliet -iso-volume-name TALAOS -joliet-volume-name TALAOS \
    -eltorito-boot build-open/iso/efiboot.img -no-emul-boot -eltorito-platform 0xEF \
    -o out-open/TALA-OS-arm64.iso build-open/iso
  python3 tools/fixiso.py out-open/TALA-OS-arm64.iso build-open/iso/efiboot.img
}
vdi & v=$!
iso & i=$!
wait $v || { echo "VDI olusturulamadi" >&2; exit 1; }
wait $i || { echo "ISO olusturulamadi" >&2; exit 1; }
ls -lh out-open
