# Arch Linux ARM: Arch'in ARM surumu, ayri bir topluluk projesi (archlinuxarm.org)
cekirdek=linux-aarch64 vmlinuz=boot/Image
depolar="core extra alarm aur"
sunucular=('http://mirror.archlinuxarm.org/$arch/$repo')
anahtarlik=archlinuxarm
sikistir="-comp gzip -Xcompression-level 9 -b 256K"   # bu cekirdegin squashfs'i zstd acamaz
varsay="mkinitcpio=99 linux-firmware=99999999"   # acilis arsivini ci/initrd.sh yapar; sanal makinede aygit yazilimi gerekmez
parmakizi=68B3537F39A313B3E574D06777193F152BDBE6A6   # archlinuxarm.org/about/package-signing
