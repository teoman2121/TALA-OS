#!/bin/bash
# Bir mimarinin UEFI programindan ISO (ve istenirse disk goruntusu) uretir: CD/DVD olarak da, USB bellege yazilinca da acilir.
# Kullanim: ci/iso.sh <mimari> <program.efi> <cikti.iso|cikti.vdi> [linux-klasoru]
#   linux-klasoru: ci/linux-katman.sh ciktisi (CEKIRDEK, INITRD, KOK.SQFS, TALA.SQFS, varsa OYUN.SQFS); yoksa yalnizca hafif kip
# Gerekenler: dosfstools mtools xorriso python3; .vdi icin fdisk ve qemu-utils
set -euo pipefail
cd "$(dirname "$0")/.."
arch=$1 efi=$2 out=$3 lx=${4:-}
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
trap 'rm -rf "${tmp:?}"' EXIT

mkdir -p "$tmp/esp/EFI/BOOT" "$tmp/esp/TALA/SYS" "$(dirname "$out")"
cp "$efi" "$tmp/esp/EFI/BOOT/$boot.EFI"
cp assets/ASSETS.BIN "$tmp/esp/TALA/SYS/"
[ ! -d dil-paket ] || cp -R dil-paket "$tmp/esp/TALA/SYS/DIL"
cp assets/FONTS.txt "$tmp/esp/TALA/SYS/FONTS.TXT"
cp assets/OFL.txt "$tmp/esp/TALA/SYS/OFL.TXT"
printf 'fs0:\\EFI\\BOOT\\%s.EFI\r\n' "$boot" > "$tmp/esp/startup.nsh"
mkdir -p "$tmp/buyuk/TALA/LINUX"
if [ -n "$lx" ]; then # cekirdegi aygit yazilimi okur (FAT); kok dosya sistemini Linux okur (ISO'nun kendisi)
  mkdir -p "$tmp/esp/TALA/LINUX"
  cp "$lx/CEKIRDEK" "$lx/INITRD" "$tmp/esp/TALA/LINUX/"
  [ ! -f "$lx/KOMUT.TXT" ] || cp "$lx/KOMUT.TXT" "$tmp/esp/TALA/LINUX/"
  for f in "$lx"/*.SQFS; do ln "$f" "$tmp/buyuk/TALA/LINUX/" 2>/dev/null || cp "$f" "$tmp/buyuk/TALA/LINUX/"; done
  cp "$lx/KIMLIK" "$tmp/buyuk/TALA/LINUX/"
fi

# x86_64: UEFI'si olmayan (eski BIOS) ve 32 bit UEFI'li bilgisayarlar icin GRUB; Linux'u dogrudan baslatir (hafif kip yalnizca 64 bit UEFI'de)
bios=()
if [ "$arch" = x86_64 ] && [ -n "$lx" ] && [ "${out##*.}" = iso ]; then
  komut=$(sed -n 's/.*static CH komut\[600\] = u"\([^"]*\)".*/\1/p' src/yukleyici.h)
  [ ! -f "$lx/KOMUT.TXT" ] || komut=$(tr -d '\r\n' < "$lx/KOMUT.TXT")
  [ -n "$komut" ]
  cat > "$tmp/esp/TALA/GRUB.CFG" <<EOF
set timeout_style=hidden
set timeout=1
set gfxpayload=1920x1080x32,1600x900x32,1366x768x32,1280x1024x32,1280x800x32,1024x768x32,auto
menuentry "TALA-OS" {
  linux /TALA/LINUX/CEKIRDEK $komut drm_kms_helper.fbdev_emulation=0 efi=noruntime
  initrd /TALA/LINUX/INITRD
}
menuentry "TALA-OS (basit ekran surucusu)" {
  linux /TALA/LINUX/CEKIRDEK $komut drm_kms_helper.fbdev_emulation=0 efi=noruntime nomodeset
  initrd /TALA/LINUX/INITRD
}
EOF
  printf 'search --no-floppy --file --set=root /TALA/GRUB.CFG\nset prefix=($root)/TALA\nconfigfile /TALA/GRUB.CFG\n' > "$tmp/ilk.cfg"
  m="normal configfile search search_fs_file linux iso9660 fat part_gpt part_msdos all_video echo test minicmd reboot halt ls"
  grub-mkimage -O i386-pc-eltorito -o "$tmp/buyuk/TALA/BIOS.IMG" -p /TALA -c "$tmp/ilk.cfg" biosdisk $m
  grub-mkimage -O i386-efi -o "$tmp/esp/EFI/BOOT/BOOTIA32.EFI" -p /TALA -c "$tmp/ilk.cfg" $m
  bios=(-b TALA/BIOS.IMG -no-emul-boot -boot-load-size 4 -boot-info-table --grub2-boot-info --grub2-mbr /usr/lib/grub/i386-pc/boot_hybrid.img --mbr-force-bootable -eltorito-alt-boot)
fi

# EFI sistem bolumu ($1: dosya, $2: MB). ISO bir bellege yazilinca hafif kipin notlari ve ayarlari buraya kaydedilir.
fat() {
  truncate -s $(($2 * 1024 * 1024)) "$1"
  if [ "$2" -ge 64 ]; then mkfs.vfat -F 32 -s $(( $2 >= 300 ? 8 : 1 )) -n TALAHD "$1" > /dev/null
  else mkfs.vfat -F 16 -s 1 -n TALAHD "$1" > /dev/null; fi
  mcopy -s -i "$1" "$tmp"/esp/* ::/
}
dolu=$(du -sm "$tmp/esp" | cut -f1)

if [ "${out##*.}" = vdi ]; then # hazir sanal disk: her sey EFI bolumunde; kalan alani ilk acilis kullanici dosyalarina ayirir
  if [ -n "$lx" ]; then mv "$tmp"/buyuk/TALA/LINUX/* "$tmp/esp/TALA/LINUX/"; fi
  mb=$(($(du -sm "$tmp/esp" | cut -f1) + 64)) toplam=$([ -n "$lx" ] && echo 20480 || echo 512)
  [ -n "$lx" ] || mb=500
  fat "$tmp/esp.img" "$mb"
  truncate -s "${toplam}M" "$tmp/disk.img"
  printf 'label: gpt\nstart=2048, size=%s, type=C12A7328-F81F-11D2-BA4B-00A0C93EC93B, name="TALA-OS"\n' $((mb * 2048)) | sfdisk -q "$tmp/disk.img"
  dd if="$tmp/esp.img" of="$tmp/disk.img" bs=1M seek=1 conv=notrunc,sparse status=none
  qemu-img convert -f raw -O vdi "$tmp/disk.img" "$out"
  mdir -b -i "$tmp/disk.img@@1M" "::/EFI/BOOT/$boot.EFI"
  ls -l "$out"
  exit 0
fi

# El Torito kaydindaki boyut alani 16 bit: bolum 32 MB'yi asinca alan 1 yazilir; aygit yazilimi bunu
# "diskin sonuna kadar" sayar (Windows kurulum disklerindeki yontem). Bos yer: hafif kipin kayitlari icin.
if [ $((dolu + 12)) -le 31 ]; then truncate -s $((64000 * 512)) "$tmp/esp.img"; mkfs.vfat -F 16 -s 1 -n TALAHD "$tmp/esp.img" > /dev/null; mcopy -s -i "$tmp/esp.img" "$tmp"/esp/* ::/
else fat "$tmp/esp.img" $((dolu + 32 > 64 ? dolu + 32 : 64)); fi

rm -f "$out"
xorriso -as mkisofs -quiet -o "$out" -V TALAOS -r -J -joliet-long -iso-level 3 -partition_offset 16 \
  "${bios[@]}" \
  -append_partition 2 C12A7328-F81F-11D2-BA4B-00A0C93EC93B "$tmp/esp.img" -appended_part_as_gpt \
  -e --interval:appended_partition_2:all:: -no-emul-boot "$tmp/esp" "$tmp/buyuk"

# Denetim: acilis kaydi, icinde bu mimarinin programi bulunan bir FAT bolumunu gostermeli
lba=$(xorriso -indev "$out" -report_el_torito plain 2>/dev/null | awk '/^El Torito boot img .*UEFI/ {print $NF}')
python3 - "$out" "$lba" "$(stat -c %s "$tmp/esp.img")" <<'PY'
import struct, sys
yol, lba, boy = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
with open(yol, "r+b") as f:
    f.seek(17 * 2048 + 0x47)
    kat = struct.unpack("<I", f.read(4))[0]          # acilis katalogu
    for yer in range(kat * 2048 + 32, kat * 2048 + 2048, 32): # BIOS kaydi da olabilir: UEFI bolumunu gosteren aranir
        f.seek(yer)
        k = bytearray(f.read(32))
        if k[0] == 0x88 and struct.unpack_from("<I", k, 8)[0] == lba: break
    else: raise SystemExit("UEFI acilis kaydi yok")
    struct.pack_into("<H", k, 6, boy // 512 if boy // 512 < 65536 else 1)
    f.seek(yer)
    f.write(k)
print(f"EFI bolumu: {boy >> 20} MB, LBA {lba}, sektor alani {struct.unpack_from('<H', k, 6)[0]}")
PY
mdir -b -i "$out@@$((lba * 2048))" "::/EFI/BOOT/$boot.EFI" "::/TALA/SYS/ASSETS.BIN"
ls -l "$out"
