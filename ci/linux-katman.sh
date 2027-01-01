#!/bin/bash
# TALA katmani: masaustu programi, ayarlar ve hizmetler (KOK.SQFS'in ustune gelir) ile tam INITRD
#   ci/linux-katman.sh <yapim-klasoru> <taban-klasoru> <cikti-klasoru>
# Ortam: DAGITIM=arch|debian (Firefox'un yeri), ARCH=<Arch'taki mimari adi>, KATALOG=<magaza katalogu>
set -euo pipefail
cd "$(dirname "$0")/.."
yapim=$1 taban=$2 cikti=$3
mkdir -p "$cikti"
cikti=$(cd "$cikti" && pwd)
k=$(mktemp -d)
[ "${DAGITIM:-arch}" = debian ] && ff=$k/usr/lib/firefox-esr || ff=$k/usr/lib/firefox
cp -R linux/katman/. "$k/"
[ "${DAGITIM:-arch}" = debian ] || cp -R linux/arch/katman/. "$k/"
[ ! -d "linux/arch/katman-${ARCH:-yok}" ] || cp -R "linux/arch/katman-$ARCH/." "$k/"
mkdir -p "$k/usr/bin" "$k/usr/local/bin" "$k/usr/share/tala" "$ff/defaults/pref" "$k/etc/firefox/policies" \
  "$k/etc/systemd/system/graphical.target.wants" "$k/etc/systemd/journald.conf.d" "$k/etc/sysctl.d" "$k/usr/share/icons"
install -m755 "$yapim"/tala "$yapim"/tala-bildirim $(ls "$yapim"/tala-v3 2>/dev/null) "$k/usr/lib/tala/"
install -m755 "$yapim/tala-ac" "$yapim/tala-simge" "$yapim/tala-uyg" linux/bin/* "$k/usr/bin/"
ln -s ../../bin/tala-ac "$k/usr/local/bin/xdg-open"
if [ "${DAGITIM:-arch}" = debian ]; then
# bazi AppImage'lar zlib'i gelistirme paketindeki adiyla (libz.so) arar; Arch'ta bu ad zaten var
case $(od -An -v -tu2 -j18 -N2 "$yapim/tala" | tr -d ' ') in # ELF e_machine
  62) uclu=x86_64-linux-gnu ;; 183) uclu=aarch64-linux-gnu ;; 3) uclu=i386-linux-gnu ;;
  40) uclu=arm-linux-gnueabihf ;; 243) uclu=riscv64-linux-gnu ;; 258) uclu=loongarch64-linux-gnu ;;
  *) echo "taninmayan islemci" >&2; exit 1 ;;
esac
mkdir -p "$k/usr/lib/$uclu"
ln -s libz.so.1 "$k/usr/lib/$uclu/libz.so"
# Debian 12'nin 32 bit cekirdegi bu surucude cokuyor; yalnizca QEMU'da yuklenir, TALA kullanmaz
mkdir -p "$k/etc/modprobe.d"
echo 'blacklist qemu_fw_cfg' > "$k/etc/modprobe.d/tala.conf"
fi
cp assets/ASSETS.BIN assets/FONTS.txt assets/OFL.txt "$k/usr/share/tala/"
[ ! -d dil-paket ] || cp -R dil-paket "$k/usr/share/tala/DIL" # ci/dil-paket.py
cp -R linux/tarayici linux/gtk "$k/usr/share/tala/"
cp linux/tarayici/tala-autoconfig.js "$ff/defaults/pref/"
cp linux/tarayici/tala.cfg "$ff/"
cp linux/tarayici/policies.json "$k/etc/firefox/policies/"
python3 ci/imlec.py assets/ASSETS.BIN "$k/usr/share/icons/TALA"
for s in tala tala-disk tala-takas; do ln -s "../$s.service" "$k/etc/systemd/system/graphical.target.wants/$s.service"; done
ln -s /usr/lib/systemd/system/graphical.target "$k/etc/systemd/system/default.target"
echo tala > "$k/etc/hostname"
printf '127.0.0.1 localhost tala\n::1 localhost ip6-localhost ip6-loopback\n' > "$k/etc/hosts"
echo 'LANG=tr_TR.UTF-8' > "$k/etc/locale.conf"
ln -s /usr/share/zoneinfo/Europe/Istanbul "$k/etc/localtime"
printf '[Journal]\nStorage=volatile\nRuntimeMaxUse=16M\n' > "$k/etc/systemd/journald.conf.d/tala.conf"
printf 'vm.swappiness=100\nvm.page-cluster=0\nkernel.printk=3 4 1 3\n' > "$k/etc/sysctl.d/80-tala.conf"
[ -z "${KATALOG:-}" ] || cp "$KATALOG" "$k/usr/share/tala/katalog.tsv"
cp "$taban/paketler.tsv" "$k/usr/share/tala/PAKETLER.tsv"
chmod 440 "$k/etc/sudoers.d/tala"
sikistir="-comp zstd"
[ -z "${ARCH:-}" ] || . "linux/arch/$ARCH.sh"
mksquashfs "$k" "$cikti/TALA.SQFS" -quiet -no-progress -noappend $sikistir -all-root
# cekirdek arka arkaya eklenmis arsivleri okur: taban + acilis betigi
b=$(mktemp -d)
install -m755 linux/acilis/init "$b/init"
{ cat "$taban/INITRD.taban"; (cd "$b" && echo init | cpio -o -H newc --quiet | gzip -9); } > "$cikti/INITRD"
cp "$taban/CEKIRDEK" "$taban/KOK.SQFS" "$cikti/"
[ ! -f "$taban/../oyun/OYUN.SQFS" ] || cp "$taban/../oyun/OYUN.SQFS" "$cikti/"
sha256sum "$taban/paketler.tsv" | cut -c1-16 > "$cikti/KIMLIK" # taban degisince kalici sistem katmani yenilenir
ls -l "$cikti"
