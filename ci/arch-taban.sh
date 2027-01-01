#!/bin/bash
# TALA-OS'un Arch tabanini kurar (kok kullaniciyla, pacman bulunan bir kapta).
#   ci/arch-taban.sh <mimari> <cikti-klasoru>     mimari: linux/arch/<mimari>.sh
#   KOK.SQFS          salt okunur kok: Arch paketleri, Heroic ve Proton
#   CEKIRDEK          EFI saplamali cekirdek
#   INITRD.taban      busybox ve acilista gereken moduller
#   paketler.tsv      kurulu paketler ve surumleri
# Gerekenler: pacman squashfs-tools zstd cpio kmod curl python3; yabanci mimaride qemu-user (binfmt)
set -euo pipefail
cd "$(dirname "$0")/.."
mimari=$1 cikti=$2
mkdir -p "$cikti"
cikti=$(cd "$cikti" && pwd)
parmakizi= ekpaket=
. "linux/arch/$mimari.sh"
is=$(mktemp -d)
kok=$is/kok
gpg=$is/gpg
onbellek=${PAKET_ONBELLEK:-$is/paketler}
mkdir -p "$onbellek" "$kok"/{var/lib/pacman,var/log,etc,dev,proc,sys,run,tmp}
chmod 1777 "$kok/tmp"

# ---- pacman ayarlari: belge ve yabanci dil dosyalari alinmaz, lisanslar kalir ----
yaz_conf() { # $1: dosya, $2: ek satirlar
  {
    printf '[options]\nArchitecture = %s\nSigLevel = %s\nLocalFileSigLevel = Optional\nParallelDownloads = 8\n' "$mimari" "${imza:-Required DatabaseOptional}"
    printf 'NoExtract = usr/share/man/* usr/share/doc/* usr/share/gtk-doc/* usr/share/info/* usr/share/help/*\n'
    printf 'NoExtract = usr/share/locale/* !usr/share/locale/tr* !usr/share/locale/en* !usr/share/locale/locale.alias\n%s' "$2"
    for d in $depolar; do
      printf '\n[%s]\n' "$d"
      for s in "${sunucular[@]}"; do printf 'Server = %s\n' "$s"; done
    done
  } > "$1"
}
yaz_conf "$is/pacman.conf" ''

# ---- imza anahtarlari ----
if [ "$anahtarlik" = archlinux ]; then
  pacman-key --gpgdir "$gpg" --init > /dev/null 2>&1
  pacman-key --gpgdir "$gpg" --populate archlinux > /dev/null 2>&1
else # anahtarlik paketi depodan alinir; icindeki anahtar bilinen parmak izini tasimali
  mkdir -p "$gpg" "$is/al"
  depo=${depolar%% *}
  sunucu=${sunucular[0]//\$repo/$depo}; sunucu=${sunucu//\$arch/$mimari}
  curl -fsSL "$sunucu/$depo.db" -o "$is/al/depo.db"
  p=$(bsdtar -xOf "$is/al/depo.db" "$anahtarlik-keyring-*/desc" | awk '/%FILENAME%/ {getline; print; exit}')
  curl -fsSL "$sunucu/$p" -o "$is/al/$p"
  bsdtar -xf "$is/al/$p" -C "$is/al" usr/share/pacman/keyrings
  gpg --show-keys --with-colons "$is/al/usr/share/pacman/keyrings/$anahtarlik.gpg" | grep -q "^fpr:.*:$parmakizi:" || { echo "anahtarlik beklenen anahtari icermiyor" >&2; exit 1; }
  mkdir -p /usr/share/pacman/keyrings
  cp "$is/al/usr/share/pacman/keyrings/$anahtarlik"* /usr/share/pacman/keyrings/
  pacman-key --gpgdir "$gpg" --init > /dev/null 2>&1
  pacman-key --gpgdir "$gpg" --populate "$anahtarlik" > /dev/null 2>&1
fi

# ---- paketler ----
paket=$(sed -e 's/#.*//' linux/arch/paketler.txt | awk -v m="$mimari" '/^\[/ {l = substr($0, 2, index($0, "]") - 2); if ((" " l " ") !~ (" " m " ")) next; sub(/^\[[^]]*\] */, "")} {print}' | tr -s ' \n' ' ')
mount -t proc proc "$kok/proc"; mount --rbind /sys "$kok/sys"; mount --rbind /dev "$kok/dev"; mount -t tmpfs tmpfs "$kok/run"
trap 'umount -l "$kok/proc" "$kok/sys" "$kok/dev" "$kok/run" 2>/dev/null || true' EXIT
p() { pacman --root "$kok" --config "$is/pacman.conf" --gpgdir "$gpg" --cachedir "$onbellek" --logfile "$kok/var/log/pacman.log" --noconfirm --noprogressbar --assume-installed initramfs=1 "$@"; }
p -Sy --needed $paket $cekirdek $ekpaket 2>&1 | grep -vE '^(installing|downloading| ?checking|loading) ' | tail -60

# ---- Heroic (Epic Games, GOG, Amazon): gelistiricinin kendi paketi, yayinlanan ozetle dogrulanir ----
yayin() { # depo, dosya deseni -> "adres sha256"
  curl -fsSL --retry 4 ${GITHUB_TOKEN:+-H "Authorization: Bearer $GITHUB_TOKEN"} "https://api.github.com/repos/$1/releases/latest" |
    python3 -c "import json,re,sys; a=[x for x in json.load(sys.stdin)['assets'] if re.search(sys.argv[1], x['name'])][0]; print(a['browser_download_url'], a['digest'].split(':')[1])" "$2"
}
indir() { # depo, desen, hedef
  local a o
  read -r a o <<< "$(yayin "$1" "$2")"
  curl -fsSL --retry 4 -o "$3" "$a"
  echo "$o  $3" | sha256sum -c --quiet
  echo "indirildi: ${a##*/}"
}
case $mimari in
  x86_64) h=x64 pr=x86_64 ;;
  aarch64) h=aarch64 pr=aarch64 ;;
  *) h= pr= ;;
esac
if [ -n "$h" ]; then
  indir Heroic-Games-Launcher/HeroicGamesLauncher "linux-$h\\.pacman$" "$is/heroic.pkg.tar.xz"
  p -U -dd "$is/heroic.pkg.tar.xz" 2>&1 | tail -3 # yazdigi bagimliliklarin cogu kendi icindedir
  indir GloriousEggroll/proton-ge-custom "$pr\\.tar\\.gz$" "$is/proton.tar.gz"
  mkdir -p "$kok/usr/share/steam/compatibilitytools.d"
  tar -xzf "$is/proton.tar.gz" -C "$kok/usr/share/steam/compatibilitytools.d" --no-same-owner
  ls "$kok/usr/share/steam/compatibilitytools.d"
fi

# ---- sistem ayarlari ----
printf 'tr_TR.UTF-8 UTF-8\nen_US.UTF-8 UTF-8\n' > "$kok/etc/locale.gen"
chroot "$kok" locale-gen > /dev/null
chroot "$kok" useradd -m -u 1000 -s /bin/bash -c "TALA kullanicisi" -G video,input,render,audio,wheel tala
pacman --root "$kok" --config "$is/pacman.conf" -Q | tr ' ' '\t' > "$cikti/paketler.tsv"
# kullanicinin pacman'i: ayni depolar; cekirdek TALA'nin acilis dosyalariyla birlikte yenilenir
yaz_conf "$kok/etc/pacman.conf" $'HoldPkg = pacman glibc\nIgnorePkg = '"$cekirdek"$'\nColor\nCheckSpace\n'
chroot "$kok" systemctl -q mask systemd-networkd-wait-online.service systemd-firstboot.service ldconfig.service getty@tty1.service \
  systemd-homed.service archlinux-keyring-wkd-sync.timer shadow.timer man-db.timer fstrim.timer 2>/dev/null || true
chroot "$kok" systemctl -q enable systemd-networkd systemd-resolved systemd-timesyncd 2>/dev/null || true
chroot "$kok" systemctl -q --global enable pipewire.socket pipewire-pulse.socket wireplumber.service 2>/dev/null || true
umount -l "$kok/proc" "$kok/sys" "$kok/dev" "$kok/run"
trap - EXIT
ln -sf ../run/systemd/resolve/stub-resolv.conf "$kok/etc/resolv.conf"
: > "$kok/etc/machine-id"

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
  rm -rf -- "${kok:?}"/usr/lib/firmware/{rtlwifi,rtw88,rtw89,rtl_bt}
fi
du -xsm "$kok"/usr/* 2>/dev/null | sort -rn | head -6
du -xsm "$kok"/usr/share/* "$kok"/usr/lib/* 2>/dev/null | sort -rn | head -24
mksquashfs "$kok" "$cikti/KOK.SQFS" -quiet -no-progress -noappend -comp zstd -Xcompression-level 19 -b 1M -wildcards -e 'proc/*' 'sys/*' 'dev/*' 'run/*' 'tmp/*'
du -xsh "$kok" | awk '{print "kok (acilmis): " $1}'
ls -l "$cikti"
