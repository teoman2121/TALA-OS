#!/bin/bash
# Bir mimarinin UEFI programindan ISO uretir: CD/DVD olarak da, USB bellege yazilinca da acilir.
# Kullanim: ci/iso.sh <mimari> <program.efi> <cikti.iso>      Gerekenler: dosfstools mtools xorriso
set -euo pipefail
cd "$(dirname "$0")/.."
arch=$1 efi=$2 out=$3
case $arch in
  aarch64) boot=BOOTAA64 ;;
  x86_64) boot=BOOTX64 ;;
  i686) boot=BOOTIA32 ;;
  arm) boot=BOOTARM ;;
  riscv64) boot=BOOTRISCV64 ;;
  loongarch64) boot=BOOTLOONGARCH64 ;;
  *) echo "bilinmeyen mimari: $arch" >&2; exit 2 ;;
esac
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

mkdir -p "$tmp/esp/EFI/BOOT" "$tmp/esp/TALA/SYS" "$(dirname "$out")"
cp "$efi" "$tmp/esp/EFI/BOOT/$boot.EFI"
cp assets/ASSETS.BIN "$tmp/esp/TALA/SYS/"
cp assets/FONTS.txt "$tmp/esp/TALA/SYS/FONTS.TXT"
cp assets/OFL.txt "$tmp/esp/TALA/SYS/OFL.TXT"
printf 'fs0:\\EFI\\BOOT\\%s.EFI\r\n' "$boot" > "$tmp/esp/startup.nsh"

# EFI sistem bolumu: ISO bir bellege yazilinca notlar ve ayarlar buraya kaydedilir.
# El Torito kaydindaki boyut alani 16 bit (en cok 65535 sektor): bolum 64000 sektor (31 MB, FAT16).
truncate -s $((64000 * 512)) "$tmp/esp.img"
mkfs.vfat -F 16 -s 1 -n TALAHD "$tmp/esp.img" > /dev/null
mcopy -s -i "$tmp/esp.img" "$tmp"/esp/* ::/

# Ayni bolum hem El Torito (CD) hem GPT (USB) uzerinden gorunur; dosyalar ISO'nun kendisinde de var
rm -f "$out"
xorriso -as mkisofs -quiet -o "$out" -V TALAOS -r -J -joliet-long \
  -append_partition 2 C12A7328-F81F-11D2-BA4B-00A0C93EC93B "$tmp/esp.img" -appended_part_as_gpt \
  -e --interval:appended_partition_2:all:: -no-emul-boot "$tmp/esp"

# Denetim: acilis kaydi, icinde bu mimarinin programi bulunan bir FAT bolumunu gostermeli
xorriso -indev "$out" -report_el_torito plain -report_system_area plain 2>/dev/null
lba=$(xorriso -indev "$out" -report_el_torito plain 2>/dev/null | awk '/^El Torito boot img .*UEFI/ {print $NF}')
mdir -b -i "$out@@$((lba * 2048))" "::/EFI/BOOT/$boot.EFI" "::/TALA/SYS/ASSETS.BIN"
ls -l "$out"
