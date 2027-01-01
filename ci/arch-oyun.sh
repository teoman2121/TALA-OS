#!/bin/bash
# Oyun katmani (OYUN.SQFS): Heroic (Epic Games, GOG, Amazon), Proton ve umu. Arch kokunun ustune baglanir.
#   ci/arch-oyun.sh <x86_64|aarch64> <cikti-klasoru>     surumler: linux/arch/oyun.txt
# Dosyalar GitHub'daki yayin sayfalarindan iner, orada yazan SHA-256 ozetiyle dogrulanir.
# Gerekenler: curl python3 tar xz-utils squashfs-tools
set -euo pipefail
cd "$(dirname "$0")/.."
mimari=$1 cikti=$2
mkdir -p "$cikti"
case $mimari in
  x86_64) h=x64 ;;
  aarch64) h=aarch64 ;;
  *) echo "oyun katmani bu mimaride yok: $mimari" >&2; exit 2 ;;
esac
is=$(mktemp -d)
k=$is/kok
mkdir -p "$k/usr/share/steam/compatibilitytools.d" "$k/usr/bin" "$k/usr/share/tala"
indir() { # ad, dosya deseni, hedef
  local depo surum a o
  read -r depo surum <<< "$(awk -v a="$1" '$1 == a {print $2, $3}' linux/arch/oyun.txt)"
  read -r a o <<< "$(curl -fsSL --retry 5 ${GITHUB_TOKEN:+-H "Authorization: Bearer $GITHUB_TOKEN"} "https://api.github.com/repos/$depo/releases/tags/$surum" |
    python3 -c "import json,re,sys; a=[x for x in json.load(sys.stdin)['assets'] if re.search(sys.argv[1], x['name'])][0]; print(a['browser_download_url'], a['digest'].split(':')[1])" "$2")"
  curl -fsSL --retry 5 -o "$3" "$a"
  echo "$o  $3" | sha256sum -c --quiet
  printf '%s\t%s\t%s\n' "$1" "$surum" "$a" >> "$k/usr/share/tala/OYUN.tsv"
  echo "indirildi: ${a##*/}"
}
indir heroic "linux-$h\\.pacman$" "$is/heroic" & a=$!
indir proton "$mimari\\.tar\\.gz$" "$is/proton" & b=$!
indir umu 'zipapp\.tar$' "$is/umu" & c=$!
wait $a; wait $b; wait $c
tar -xf "$is/heroic" -C "$k" --no-same-owner --exclude='.[A-Z]*'
tar -xzf "$is/proton" -C "$k/usr/share/steam/compatibilitytools.d" --no-same-owner
d=$(ls "$k/opt")
ln -sf "/opt/$d/heroic" "$k/usr/bin/heroic"
chmod 4755 "$k/opt/$d/chrome-sandbox"
# umu: Proton'u Steam disinda calistirir. x86_64'te Arch paketi var, digerlerinde gelistiricinin tek dosyalik surumu
if [ "$mimari" != x86_64 ]; then tar -xf "$is/umu" -C "$is" && find "$is" -name umu-run -type f -exec install -m755 {} "$k/usr/bin/umu-run" \; ; fi
if [ "$mimari" = aarch64 ]; then # Steam'in ARM64 istemcisi GTK 2 ister; Arch Linux ARM'de yok. Ubuntu'nun paketinden (LGPL), apt imzayi dogrular
  (cd "$is" && apt-get download libgtk2.0-0t64 > /dev/null && dpkg -x libgtk2.0-0t64_*.deb gtk2)
  mkdir -p "$k/usr/lib" "$k/usr/share/licenses/gtk2"
  cp -a "$is"/gtk2/usr/lib/aarch64-linux-gnu/libg[dt]k-x11-2.0.so.0* "$k/usr/lib/"
  cp "$is"/gtk2/usr/share/doc/libgtk2.0-0t64/copyright "$k/usr/share/licenses/gtk2/"
fi
ls "$k/usr/share/steam/compatibilitytools.d" "$k/usr/share/applications" "$k/usr/bin"
cat "$k"/usr/share/applications/*.desktop
cat "$k"/usr/share/steam/compatibilitytools.d/*/toolmanifest.vdf
du -sm "$k"/opt/* "$k"/usr/share/steam/compatibilitytools.d/*
sikistir="-comp zstd -Xcompression-level 19 -b 1M"
. "linux/arch/$mimari.sh"
mksquashfs "$k" "$cikti/OYUN.SQFS" -quiet -no-progress -noappend -all-root $sikistir
ls -l "$cikti/OYUN.SQFS"
