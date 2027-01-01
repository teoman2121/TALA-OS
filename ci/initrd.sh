#!/bin/bash
# Acilis arsivini hazirlar: busybox ve diski, CD'yi, USB'yi, dosya sistemlerini acan moduller (acilis betigi sonradan eklenir)
#   ci/initrd.sh <kok-klasoru> <cekirdek-surumu> <cikti-dosyasi>
set -euo pipefail
kok=$1 surum=$2 cikti=$3
a=$(mktemp -d)
mkdir -p "$a"/{bin,proc,sys,dev,ortam,k1,k2,ust,yeni,usr/lib}
ln -s usr/lib "$a/lib"
cp "$kok/usr/bin/busybox" "$a/bin/busybox"
liste="loop squashfs overlay isofs vfat nls_cp437 nls_ascii nls_utf8 ext4 exfat ntfs3 sd_mod sr_mod cdrom sg usb_storage uas xhci_pci xhci_hcd ehci_pci ehci_hcd
 ohci_pci uhci_hcd usbhid hid_generic ahci ata_piix ata_generic pata_acpi libata nvme virtio_pci virtio_blk virtio_scsi virtio_mmio virtio_net mptspi mptsas
 vmw_pvscsi hv_storvsc hv_vmbus xen_blkfront sdhci_pci sdhci_acpi mmc_block sdhci_iproc bcm2835 dw_mmc_pltfm phy_generic pcie_brcmstb
 vmd ums_realtek rtsx_pci_sdmmc rtsx_usb_sdmmc hyperv_keyboard pata_amd pata_via pata_atiixp pata_sis pata_jmicron pata_marvell sata_nv sata_via sata_sil sata_sil24
 sata_sis sata_mv sata_uli sata_promise reset_raspberrypi buslogic megaraid_sas mpt3sas i8042 atkbd"
for m in $liste; do
  modprobe -d "$kok" -q -S "$surum" --show-depends "$m" 2>/dev/null | awk '$1 == "insmod" {print $2}' || true
done | sed "s|^$kok||; s|^/*|/|" | sort -u | while read -r y; do
  h="$a/usr/lib/modules/$surum/${y#*/modules/$surum/}"
  mkdir -p "${h%/*}"
  case $y in
    *.xz) xz -dc "$kok$y" > "${h%.xz}" ;;
    *.zst) zstd -qdc "$kok$y" > "${h%.zst}" ;;
    *.gz) gzip -dc "$kok$y" > "${h%.gz}" ;;
    *) cp "$kok$y" "$h" ;;
  esac
done
mkdir -p "$a/usr/lib/modules/$surum"
cp "$kok/usr/lib/modules/$surum"/modules.{order,builtin,builtin.modinfo} "$a/usr/lib/modules/$surum/"
depmod -b "$a" "$surum"
echo "acilis modulleri: $(find "$a" -name '*.ko' | wc -l)"
(cd "$a" && find . | cpio -o -H newc --quiet | zstd -q -19 -T0) > "$cikti"
