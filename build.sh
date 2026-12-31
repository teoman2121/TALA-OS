#!/bin/sh
# TALA-OS ARM64 derleyici (yalnizca macOS'taki clang, python3, hdiutil, VBoxManage kullanir)
# Ikon, simge, yazi tipi ve duvar kagitlari bu Mac'ten alinir (tools/mkassets.m).
set -eu
cd "$(dirname "$0")"
rm -rf build out
mkdir -p build/esp/EFI/BOOT build/esp/TALA/SYS out

clang -O2 -fobjc-arc tools/mkassets.m -o build/mkassets \
  -framework AppKit -framework CoreText -framework ImageIO -framework UniformTypeIdentifiers
build/mkassets build/esp/TALA/SYS

clang -target aarch64-pc-windows-msvc -ffreestanding -fno-stack-protector -fshort-wchar \
  -fno-builtin -fno-math-errno -mno-stack-arg-probe -mstrict-align -O3 \
  -Wall -Wno-unused-function -Wno-unused-const-variable -Wno-unused-variable -Wno-missing-braces \
  -Isrc -c src/os.c -o build/os.obj
python3 tools/pelink.py build/os.obj build/esp/EFI/BOOT/BOOTAA64.EFI
mv build/esp/EFI/BOOT/BOOTAA64.EFI.map build/   # hata adreslerini cozmek icin
printf 'fs0:\\EFI\\BOOT\\BOOTAA64.EFI\r\n' > build/esp/startup.nsh
xattr -cr build/esp 2>/dev/null || true

# VDI (yazilabilir disk, kullanici dosyalari icin genis)
hdiutil create -quiet -srcfolder build/esp -fs "MS-DOS FAT32" -volname TALAHD -layout GPTSPUD \
  -size 512m -format UDTO build/disk
VBoxManage convertfromraw build/disk.cdr out/TALA-OS-arm64.vdi --format VDI >/dev/null

# ISO (salt okunur, EFI El Torito)
mkdir -p build/iso/EFI/BOOT
cp build/esp/EFI/BOOT/BOOTAA64.EFI build/iso/EFI/BOOT/
hdiutil create -quiet -srcfolder build/esp -fs "MS-DOS FAT32" -volname TALAHD -layout NONE \
  -size 96m -format UDTO build/efi
cp build/efi.cdr build/iso/efiboot.img
hdiutil makehybrid -quiet -iso -joliet -iso-volume-name TALAOS -joliet-volume-name TALAOS \
  -eltorito-boot build/iso/efiboot.img -no-emul-boot -eltorito-platform 0xEF \
  -o out/TALA-OS-arm64.iso build/iso
python3 tools/fixiso.py out/TALA-OS-arm64.iso build/iso/efiboot.img

ls -lh out
