#!/bin/bash
# Masaustunu baska bir bilgisayarda derlemek icin Arch basliklari ve kitapliklari (calistirilmaz, kurulum betikleri islemez)
#   ci/arch-kok.sh <mimari> <klasor> <paket>...      sonra: KOKLU=<klasor> ci/linux-derle.sh ...
# Gerekenler: pacman (Debian'da pacman-package-manager) libarchive-tools gnupg curl
set -euo pipefail
cd "$(dirname "$0")/.."
mimari=$1 kok=$2
shift 2
parmakizi=
. "linux/arch/$mimari.sh"
is=$(mktemp -d)
gpg=$is/gpg
mkdir -p "$kok"/var/lib/pacman "$is/onbellek"
. ci/arch-ortak.sh
yaz_conf "$is/pacman.conf" 'NoExtract = usr/share/icons/* usr/share/fonts/* usr/lib/gconv/*
'
anahtarlari_hazirla
pacman --root "$kok" --config "$is/pacman.conf" --gpgdir "$gpg" --cachedir "$is/onbellek" --noconfirm --noprogressbar --noscriptlet --hookdir "$is" -Sy "$@" |
  grep -E '^(Packages|Total)' || true
ls "$kok/usr/lib/pkgconfig" | grep -E 'wlroots|gdk-pixbuf|gio-unix'
