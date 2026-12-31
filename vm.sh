#!/bin/sh
# VirtualBox'ta (Apple Silicon / ARM64) TALA-OS sanal makinesini olusturur ve baslatir.
# Kullanim: sh vm.sh [makine-adi]
set -eu
cd "$(dirname "$0")"
VM="${1:-TALA-OS-2.0}"
[ -f out/TALA-OS-arm64.vdi ] || sh build.sh
if VBoxManage list vms | grep -q "^\"$VM\" "; then
  echo "'$VM' zaten var. Baska bir ad verin: sh vm.sh yeni-ad" >&2
  exit 1
fi

VBoxManage createvm --name "$VM" --platform-architecture arm --ostype Other_arm64 --register
# Onemli: OHCI kapali, xHCI acik. ARM UEFI'de OHCI surucusu yok; acik kalirsa klavye ve fare calismaz.
VBoxManage modifyvm "$VM" --memory 2048 --cpus 2 --firmware efi --graphicscontroller vmsvga --vram 128 \
  --keyboard usb --mouse usbtablet --usb-xhci on --usb-ohci off --usb-ehci off --audio-enabled off --nic1 none
VBoxManage setextradata "$VM" VBoxInternal2/EfiGraphicsResolution 1920x1080

dir=$(dirname "$(VBoxManage showvminfo "$VM" --machinereadable | sed -n 's/^CfgFile="\(.*\)"$/\1/p')")
cp out/TALA-OS-arm64.vdi "$dir/TALA-OS.vdi"
VBoxManage internalcommands sethduuid "$dir/TALA-OS.vdi" >/dev/null
VBoxManage storagectl "$VM" --name SCSI --add virtio-scsi --bootable on
VBoxManage storageattach "$VM" --storagectl SCSI --port 0 --device 0 --type hdd --medium "$dir/TALA-OS.vdi"
VBoxManage startvm "$VM"
