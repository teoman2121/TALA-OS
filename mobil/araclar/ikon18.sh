#!/bin/bash
# iOS 18 dilindeki ikonlari uretir (macOS).  araclar/ikon18.sh
set -euo pipefail
cd "$(dirname "$0")/.."; t=$(mktemp -d); mkdir -p uygulama/assets/ikon
clang -fobjc-arc -w -framework AppKit -framework ImageIO -framework UniformTypeIdentifiers araclar/ikon18.m -o "$t/i" && "$t/i" uygulama/assets/ikon; rm -rf "$t"
