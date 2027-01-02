#!/bin/sh
# Surumde duracak dosyalari hazirlar: model iki parcaya bolunur (GitHub'da dosya siniri 2 GB), hepsinin ozeti yazilir.   hazirla.sh <klasor>
set -eu
cd "$1"
G=Qwen3-4B-Q4_K_M.gguf
curl -fsSL --retry 5 -o "$G" "$MODEL/$G"
echo "$MODEL_OZET  $G" | sha256sum -c
split -b 1900M -d -a 1 --numeric-suffixes=1 "$G" "$G.parca"
sha256sum "$G" "$G".parca? tala-asistan-*.tar.gz > SHA256SUMS-asistan.txt
rm -f "$G"
cat SHA256SUMS-asistan.txt; ls -l
