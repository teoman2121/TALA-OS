#!/bin/bash
# TALA-OS'un Arch tabanini kurar (kok kullaniciyla, pacman bulunan bir kapta).
#   ci/arch-taban.sh <mimari> <cikti-klasoru>     mimari: linux/arch/<mimari>.sh
#   KOK.SQFS          salt okunur kok: Arch paketleri
#   CEKIRDEK          EFI saplamali cekirdek
#   INITRD.taban      busybox ve acilista gereken moduller
#   paketler.tsv      kurulu paketler ve surumleri
# Gerekenler: pacman squashfs-tools zstd cpio kmod curl python3; yabanci mimaride qemu-user (binfmt)
set -euo pipefail
cd "$(dirname "$0")/.."
mimari=$1 cikti=$2
mkdir -p "$cikti"
cikti=$(cd "$cikti" && pwd)
parmakizi= ekpaket= varsay="initramfs=1" sikistir="-comp zstd -Xcompression-level 19 -b 1M"
. "linux/arch/$mimari.sh"
is=$(mktemp -d)
kok=$is/kok
gpg=$is/gpg
onbellek=${PAKET_ONBELLEK:-$is/paketler}
mkdir -p "$onbellek" "$kok"/{var/lib/pacman,var/log,etc,dev,proc,sys,run,tmp}
chmod 1777 "$kok/tmp"

. ci/arch-ortak.sh
yaz_conf "$is/pacman.conf" ''
anahtarlari_hazirla

# ---- paketler ----
paket=$(sed -e 's/#.*//' linux/arch/paketler.txt | awk -v m="$mimari" '/^\[/ {l = substr($0, 2, index($0, "]") - 2); if ((" " l " ") !~ (" " m " ")) next; sub(/^\[[^]]*\] */, "")} {print}' | tr -s ' \n' ' ')
mount -t proc proc "$kok/proc"; mount --rbind /sys "$kok/sys"; mount --rbind /dev "$kok/dev"; mount -t tmpfs tmpfs "$kok/run"
trap 'umount -l "$kok/proc" "$kok/sys" "$kok/dev" "$kok/run" 2>/dev/null || true' EXIT
p() { pacman --root "$kok" --config "$is/pacman.conf" --gpgdir "$gpg" --cachedir "$onbellek" --logfile "$kok/var/log/pacman.log" --noconfirm --noprogressbar $(printf -- "--assume-installed %s " $varsay) "$@"; }
p -Sy --needed $paket $cekirdek $ekpaket 2>&1 | grep -vE '^(installing|downloading| ?checking|loading) ' | tail -60

# ---- sistem ayarlari ----
{ printf '%s.UTF-8 UTF-8\n' tr_TR en_US de_DE fr_FR es_ES it_IT pt_BR nl_NL pl_PL ru_RU uk_UA el_GR ar_SA zh_CN ja_JP ko_KR id_ID; printf '%s UTF-8\n' fa_IR hi_IN vi_VN az_AZ; } > "$kok/etc/locale.gen" # src/dil.h'deki diller
chroot "$kok" locale-gen > /dev/null
chroot "$kok" useradd -m -u 1000 -s /bin/bash -c "TALA kullanicisi" -G video,input,render,audio,wheel tala
pacman --root "$kok" --config "$is/pacman.conf" -Q | tr ' ' '\t' > "$cikti/paketler.tsv"
# kullanicinin pacman'i: ayni depolar; cekirdek TALA'nin acilis dosyalariyla birlikte yenilenir
[ "$mimari" != x86_64 ] || sunucular+=('https://archive.archlinux.org/packages/.all') # eskiyen surumler de bulunsun
yaz_conf "$kok/etc/pacman.conf" $'HoldPkg = pacman glibc\nIgnorePkg = '"$cekirdek"$'\nColor\nCheckSpace\n'
chroot "$kok" systemctl -q mask systemd-networkd-wait-online.service systemd-firstboot.service ldconfig.service getty@tty1.service \
  systemd-homed.service archlinux-keyring-wkd-sync.timer shadow.timer man-db.timer fstrim.timer 2>/dev/null || true
chroot "$kok" systemctl -q enable systemd-networkd systemd-resolved systemd-timesyncd 2>/dev/null || true
chroot "$kok" systemctl -q --global enable pipewire.socket pipewire-pulse.socket wireplumber.service 2>/dev/null || true
umount -l "$kok/proc" "$kok/sys" "$kok/dev" "$kok/run"
trap - EXIT
ln -sf ../run/systemd/resolve/stub-resolv.conf "$kok/etc/resolv.conf"
: > "$kok/etc/machine-id"

# ---- sesli asistan: program sistemle gelir, modelleri kullanici kendi penceresinden indirir ----
rm -f "$kok/etc/resolv.conf"; cp -L /etc/resolv.conf "$kok/etc/resolv.conf"
mount --rbind /dev "$kok/dev"; mount -t proc proc "$kok/proc"
trap 'umount -l "$kok/proc" "$kok/dev" 2>/dev/null || true' EXIT
HEDEF_KOK=$kok MIMARI=$mimari sh asistan/kur.sh
umount -l "$kok/proc" "$kok/dev"
trap - EXIT
ln -sf ../run/systemd/resolve/stub-resolv.conf "$kok/etc/resolv.conf"
"$kok/opt/tala-asistan/bin/llama-server" --version 2>&1 | head -2 || true

# ---- cekirdek ve acilis arsivi ----
surum=$(ls "$kok/usr/lib/modules" | sort -V | tail -1)
cp "$kok/${vmlinuz//@/$surum}" "$cikti/CEKIRDEK"
bash ci/initrd.sh "$kok" "$surum" "$cikti/INITRD.taban"

# ---- kullanilmayanlar: paket onbellegi, aygit agaclari, derleme arsivleri, kablosuz ag yazilimi ----
find "$kok/boot" -mindepth 1 -maxdepth 1 -exec rm -rf -- {} +
find "$kok/var/cache" "$kok/var/log" -type f -delete
find "$kok/usr" -name '*.pyc' -delete
find "$kok/usr/lib" "$kok/usr/lib32" -maxdepth 1 -name '*.a' ! -name 'libc_nonshared.a' -delete 2>/dev/null || true
if [ -d "$kok/usr/lib/firmware" ]; then
  find "$kok/usr/lib/firmware" -maxdepth 3 \( -name 'iwlwifi*' -o -name 'ibt-*' \) -delete
  rm -rf -- "${kok:?}"/usr/lib/firmware/{rtlwifi,rtw88,rtw89,rtl_bt,brcm,cypress}
fi
du -xsm "$kok"/usr/* "$kok"/usr/share/* "$kok"/usr/lib/* 2>/dev/null | sort -rn | awk 'NR <= 24'
mksquashfs "$kok" "$cikti/KOK.SQFS" -quiet -no-progress -noappend $sikistir -wildcards -e 'proc/*' 'sys/*' 'dev/*' 'run/*' 'tmp/*'
du -xsh "$kok" | awk '{print "kok (acilmis): " $1}'
ls -l "$cikti"
