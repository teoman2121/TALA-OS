# cekirdek dosyasinin adi bu mimaride vmlinux'tur (EFI saplamasi icinde)
cekirdek=linux-image-riscv64
secenek=(--customize-hook='for f in "$1"/boot/vmlinux-*; do ln -s "${f##*/}" "$1/boot/vmlinuz-${f##*/vmlinux-}"; done')
