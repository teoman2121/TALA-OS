# Debian'a 14 ile girdi; kitaplik adlari orada farkli. Eski mmdebstrap bu mimariyi tanimaz
cekirdek=linux-image-loong64 dagitim=forky secenek=(--skip=check/qemu)
degistir='s/libwlroots-0.18/libwlroots-0.20/; s/libavcodec61/libavcodec63/; s/libfuse2t64,//'
