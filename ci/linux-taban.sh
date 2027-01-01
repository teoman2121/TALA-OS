#!/bin/bash
# Linux katmaninin Debian tabanini kurar.   sudo ci/linux-taban.sh <debian-mimarisi> <cikti-klasoru>
#   KOK.SQFS          salt okunur kok (paketler)
#   CEKIRDEK          EFI saplamali Linux cekirdegi
#   INITRD.taban      busybox ve acilista gereken moduller (betik linux/acilis/init sonradan eklenir)
#   paketler.tsv      kurulu paketler ve surumleri
# Gerekenler: mmdebstrap debian-archive-keyring squashfs-tools zstd cpio; yabanci mimaride qemu-user-static
set -euo pipefail
cd "$(dirname "$0")/.."
mimari=$1 cikti=$2
mkdir -p "$cikti"
cikti=$(cd "$cikti" && pwd)
anahtar=/usr/share/keyrings/debian-archive-keyring.gpg
dagitim=trixie
case $mimari in
  amd64) cekirdek=linux-image-amd64 ;;
  arm64) cekirdek=linux-image-arm64 ;;
  armhf) cekirdek=linux-image-armmp-lpae ;;
  riscv64) cekirdek=linux-image-riscv64 ;;
  i386) cekirdek=linux-image-686-pae ;;      # trixie'de i386 cekirdegi yok: Debian 12'den
  loong64) cekirdek=linux-image-loong64; dagitim=forky ;; # Debian'a 14 ile girdi
  *) echo "bilinmeyen mimari: $mimari" >&2; exit 2 ;;
esac
paket=$(sed -e 's/#.*//' linux/paketler.txt | tr -s ' \n' ',' | sed 's/^,//; s/,$//')
# forky'de adi degisen ya da kalkan kitapliklar
[ "$dagitim" != forky ] || paket=$(sed 's/libwlroots-0.18/libwlroots-0.20/; s/libavcodec61/libavcodec63/; s/libfuse2t64,//' <<< "$paket")
is=$(mktemp -d)
kok=$is/kok
depo="deb [signed-by=$anahtar] http://deb.debian.org/debian"
{
  echo "$depo $dagitim main"
  if [ "$dagitim" != forky ]; then
    echo "$depo $dagitim-updates main"
    echo "deb [signed-by=$anahtar] http://deb.debian.org/debian-security $dagitim-security main"
  fi
  [ "$mimari" != i386 ] || echo "$depo bookworm main"
} > "$is/kaynaklar.list"

# belge ve yabanci dil dosyalari alinmaz; telif bildirimleri kalir
mmdebstrap --mode=root --variant=essential --architectures="$mimari" --include="$paket,$cekirdek" --aptopt='APT::Install-Recommends "false"' \
  --aptopt='Acquire::Retries "4"' --dpkgopt='path-exclude=/usr/share/man/*' --dpkgopt='path-exclude=/usr/share/info/*' \
  --dpkgopt='path-exclude=/usr/share/doc/*' --dpkgopt='path-include=/usr/share/doc/*/copyright' \
  --dpkgopt='path-exclude=/usr/share/locale/*' --dpkgopt='path-include=/usr/share/locale/locale.alias' \
  --dpkgopt='path-include=/usr/share/locale/tr/*' --dpkgopt='path-include=/usr/share/locale/en*/*' \
  --essential-hook='mkdir -p "$1/etc/initramfs-tools/conf.d"; mkdir -p "$1/usr/sbin"' \
  --customize-hook='chroot "$1" localedef -i tr_TR -c -f UTF-8 tr_TR.UTF-8' \
  --customize-hook='chroot "$1" localedef -i en_US -c -f UTF-8 en_US.UTF-8' \
  --customize-hook='chroot "$1" useradd -m -u 1000 -s /bin/bash -c "TALA kullanicisi" -G video,input,render,audio tala' \
  --customize-hook='chroot "$1" dpkg-query -W > "'"$cikti"'/paketler.tsv"' \
  "$dagitim" "$kok" "$is/kaynaklar.list"

surum=$(ls "$kok/usr/lib/modules" | sort -V | tail -1)
cp "$kok/boot/vmlinuz-$surum" "$cikti/CEKIRDEK"

# ---- acilis icin moduller: disk, CD, USB ve dosya sistemleri; bagimliliklariyla, acilmis olarak ----
a=$is/initrd
mkdir -p "$a"/{bin,proc,sys,dev,ortam,k1,k2,ust,yeni,usr/lib}
ln -s usr/lib "$a/lib"
cp "$kok/usr/bin/busybox" "$a/bin/busybox"
liste="loop squashfs overlay isofs vfat nls_cp437 nls_ascii nls_utf8 ext4 sd_mod sr_mod cdrom sg usb_storage uas xhci_pci xhci_hcd ehci_pci ehci_hcd
 ohci_pci uhci_hcd usbhid hid_generic ahci ata_piix ata_generic pata_acpi libata nvme virtio_pci virtio_blk virtio_scsi virtio_mmio virtio_net mptspi mptsas
 vmw_pvscsi hv_storvsc hv_vmbus xen_blkfront sdhci_pci sdhci_acpi mmc_block sdhci_iproc bcm2835 dw_mmc_pltfm phy_generic pcie_brcmstb
 reset_raspberrypi buslogic megaraid_sas mpt3sas i8042 atkbd"
for m in $liste; do
  chroot "$kok" /sbin/modprobe -q -S "$surum" --show-depends "$m" 2>/dev/null | awk '$1 == "insmod" {print $2}' || true
done | sort -u | while read -r y; do
  h="$a/usr/lib/modules/$surum/${y#*/modules/$surum/}"
  mkdir -p "${h%/*}"
  case $y in
    *.xz) xz -dc "$kok$y" > "${h%.xz}" ;;
    *.zst) zstd -qdc "$kok$y" > "${h%.zst}" ;;
    *) cp "$kok$y" "$h" ;;
  esac
done
cp "$kok/usr/lib/modules/$surum"/modules.{order,builtin,builtin.modinfo} "$a/usr/lib/modules/$surum/"
depmod -b "$a" "$surum"
(cd "$a" && find . | cpio -o -H newc --quiet | zstd -q -19 -T0) > "$cikti/INITRD.taban"

# ---- kokten atilanlar: acilis dosyalari, onbellek ve bu sistemde calismayan suruculer ----
moduller=$kok/usr/lib/modules/$surum/kernel
( cd "$moduller/drivers" && for d in infiniband isdn media staging net/wireless net/wwan gpu/drm/amd gpu/drm/nouveau gpu/drm/radeon gpu/drm/i915 gpu/drm/xe \
    iio comedi firewire mtd gnss accel greybus; do [ ! -d "$d" ] || rm -r -- "./$d"; done )
chroot "$kok" depmod "$surum"
find "$kok/boot" -type f -delete
find "$kok/var/cache/apt" "$kok/var/lib/apt/lists" "$kok/var/log" -type f -delete
find "$kok/usr" -name '*.pyc' -delete
chroot "$kok" systemctl -q mask systemd-networkd-wait-online.service apt-daily.timer apt-daily-upgrade.timer dpkg-db-backup.timer \
  e2scrub_all.timer e2scrub_reap.service fstrim.timer systemd-firstboot.service ldconfig.service getty@tty1.service 2>/dev/null || true
chroot "$kok" systemctl -q enable systemd-networkd systemd-resolved systemd-timesyncd 2>/dev/null || true
chroot "$kok" systemctl -q --global enable pipewire.socket pipewire-pulse.socket wireplumber.service 2>/dev/null || true
ln -sf ../run/systemd/resolve/stub-resolv.conf "$kok/etc/resolv.conf"
: > "$kok/etc/machine-id"

mksquashfs "$kok" "$cikti/KOK.SQFS" -quiet -no-progress -noappend -comp zstd -Xcompression-level 19 -b 256K -wildcards -e 'proc/*' 'sys/*' 'dev/*' 'run/*' 'tmp/*'
du -sh "$kok" | awk '{print "kok (acilmis): " $1}'
ls -l "$cikti"
