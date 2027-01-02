#!/bin/sh
# TALA-OS Sesli Asistan programini kurar.   TALA-OS 3.2 ve sonrasinda hazir gelir; 3.1'e eklemek icin:  sudo sh kur.sh
# Kaldirmak icin:  sudo sh kur.sh kaldir     Modelleri (2,8 GB) asistanin kendi penceresi indirir: ~/.local/share/tala-asistan
set -eu
SURUM=asistan-v1.0
KAYNAK=${KAYNAK:-https://github.com/teoman2121/TALA-OS/releases/download/$SURUM}
H=${HEDEF_KOK:-}   # ISO yapilirken: yeni sistemin koku
K=/opt/tala-asistan
U=$H/usr/share/applications/sesli-asistan.desktop
I=$H/usr/share/icons/hicolor/scalable/apps/sesli-asistan.svg
dur() { echo "HATA: $*" >&2; exit 1; }

[ "$(id -u)" = 0 ] || dur "yönetici yetkisi gerekiyor: sudo sh kur.sh"
if [ "${1:-}" = kaldir ]; then
  for d in bin ortam; do rm -rf "/opt/tala-asistan/$d"; done
  rm -f /opt/tala-asistan/sunucu.py /opt/tala-asistan/sayfa.html /opt/tala-asistan/sistem.txt /opt/tala-asistan/LISANSLAR.md "$U" "$I" /usr/bin/sesli-asistan
  rmdir "$K" 2>/dev/null || true
  echo "Sesli Asistan kaldırıldı. İndirilen modeller ~/.local/share/tala-asistan klasöründedir; isterseniz silin."; exit 0
fi
case ${MIMARI:-$(uname -m)} in
  x86_64) M=x86_64;; aarch64 | arm64) M=arm64;;
  *) dur "bu işlemci türü desteklenmiyor";;
esac
if [ -z "$H" ] && ! python3 -c 'import venv, ensurepip' 2>/dev/null; then
  echo "Python kuruluyor…"
  pacman -S --needed --noconfirm python || dur "Python kurulamadı. Sistem Ayarları'ndan paketleri güncelleyip yeniden deneyin."
fi
t=$(mktemp -d); trap 'rm -rf "$t"' EXIT
P=tala-asistan-$M.tar.gz
curl -fsSL --retry 5 -o "$t/ozet" "$KAYNAK/SHA256SUMS-asistan.txt" && curl -fsSL --retry 5 -o "$t/$P" "$KAYNAK/$P" || dur "program indirilemedi"
(cd "$t" && grep " $P\$" ozet | sha256sum -c --status) || dur "program dosyası bozuk indi, yeniden deneyin"
mkdir -p "$H$K"
tar -xzf "$t/$P" -C "$H$K" --no-same-owner
yap() { if [ -n "$H" ]; then chroot "$H" "$@"; else "$@"; fi; }
yap python3 -m venv "$K/ortam"
yap "$K/ortam/bin/pip" install -q --disable-pip-version-check --no-cache-dir --no-compile piper-tts==1.9.3 || dur "seslendirme motoru kurulamadı"
install -Dm755 "$H$K/sesli-asistan" "$H/usr/bin/sesli-asistan"
install -Dm644 "$H$K/sesli-asistan.desktop" "$U"
install -Dm644 "$H$K/sesli-asistan.svg" "$I"
rm -f "$H$K/sesli-asistan" "$H$K/sesli-asistan.desktop" "$H$K/sesli-asistan.svg"
echo "Hazır. Uygulamalar'dan Sesli Asistan'ı açın."
