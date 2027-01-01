#!/bin/bash
# TALA katmani: masaustu programi, ayarlar ve hizmetler (KOK.SQFS'in ustune gelir) ile tam INITRD
#   ci/linux-katman.sh <yapim-klasoru> <taban-klasoru> <cikti-klasoru>
set -euo pipefail
cd "$(dirname "$0")/.."
yapim=$1 taban=$2 cikti=$3
mkdir -p "$cikti"
cikti=$(cd "$cikti" && pwd)
k=$(mktemp -d)
cp -R linux/katman/. "$k/"
mkdir -p "$k/usr/bin" "$k/usr/local/bin" "$k/usr/share/tala" "$k/usr/lib/firefox-esr/defaults/pref" "$k/etc/firefox/policies" \
  "$k/etc/systemd/system/graphical.target.wants" "$k/etc/systemd/journald.conf.d" "$k/etc/sysctl.d" "$k/usr/share/icons"
install -m755 "$yapim"/tala "$yapim"/tala-bildirim $(ls "$yapim"/tala-v3 2>/dev/null) "$k/usr/lib/tala/"
install -m755 "$yapim/tala-ac" "$yapim/tala-simge" linux/bin/* "$k/usr/bin/"
ln -s ../../bin/tala-ac "$k/usr/local/bin/xdg-open"
# bazi ARM AppImage'lari zlib'i gelistirme paketindeki adiyla (libz.so) arar
case $(od -An -v -tu2 -j18 -N2 "$yapim/tala" | tr -d ' ') in # ELF e_machine
  62) uclu=x86_64-linux-gnu ;; 183) uclu=aarch64-linux-gnu ;; 3) uclu=i386-linux-gnu ;;
  40) uclu=arm-linux-gnueabihf ;; 243) uclu=riscv64-linux-gnu ;; 258) uclu=loongarch64-linux-gnu ;;
  *) echo "taninmayan islemci" >&2; exit 1 ;;
esac
mkdir -p "$k/usr/lib/$uclu"
ln -s libz.so.1 "$k/usr/lib/$uclu/libz.so"
cp assets/ASSETS.BIN assets/FONTS.txt assets/OFL.txt "$k/usr/share/tala/"
cp -R linux/tarayici linux/gtk "$k/usr/share/tala/"
cp linux/tarayici/tala-autoconfig.js "$k/usr/lib/firefox-esr/defaults/pref/"
cp linux/tarayici/tala.cfg "$k/usr/lib/firefox-esr/"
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
mksquashfs "$k" "$cikti/TALA.SQFS" -quiet -no-progress -noappend -comp zstd -all-root
# cekirdek arka arkaya eklenmis arsivleri okur: taban + acilis betigi
b=$(mktemp -d)
install -m755 linux/acilis/init "$b/init"
{ cat "$taban/INITRD.taban"; (cd "$b" && echo init | cpio -o -H newc --quiet | gzip -9); } > "$cikti/INITRD"
cp "$taban/CEKIRDEK" "$taban/KOK.SQFS" "$cikti/"
ls -l "$cikti"
