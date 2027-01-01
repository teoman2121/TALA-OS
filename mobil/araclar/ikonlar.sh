#!/bin/bash
# Masaustu cizimlerinden telefon ikonlarini uretir (yalnizca macOS).  araclar/ikonlar.sh
set -euo pipefail
cd "$(dirname "$0")/.." ; export CPATH="$PWD/araclar"
t=$(mktemp -d)
# karo tam kare cizilir (koseyi telefon keser) ve istenirse hic cizilmez (koyu ve renkli ikonlar icin cizim katmani)
python3 - "$t/openart-mobil.h" <<'P'
import sys
s = open('masaustu/tools/openart.h').read()
a = 'return rr_(12, 12, 104, 104, 24);'; b = 'static void tile_(uint32_t top, uint32_t bottom) { shadow_(tile_path(), bottom); G_(tile_path(), top, bottom); }'
assert a in s and b in s
s = s.replace(a, 'return [NSBezierPath bezierPathWithRect:NSMakeRect(4, 4, 120, 120)];')
s = s.replace(b, 'static void tile_(uint32_t top, uint32_t bottom) { karo_ust = top; karo_alt = bottom; if (!karosuz) G_(tile_path(), top, bottom); }')
open(sys.argv[1], 'w').write(s)
P
clang -fobjc-arc -w -I"$t" -framework AppKit -framework CoreText -framework ImageIO -framework UniformTypeIdentifiers araclar/ikonlar.m -o "$t/ikonlar"
rm -f android/assets/ikon/*; "$t/ikonlar" android; rm -rf "$t"
