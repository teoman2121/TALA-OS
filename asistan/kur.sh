#!/bin/sh
# TALA-OS Sesli Asistan kurucusu.   sudo sh kur.sh          kaldirmak icin:  sudo sh kur.sh kaldir
# Model GitHub'dan, konusma tanima ve ses dosyalari kendi yayincilarindan iner; hepsi SHA-256 ile denetlenir.
set -eu
SURUM=asistan-v1.0
KAYNAK=${KAYNAK:-https://github.com/teoman2121/TALA-OS/releases/download/$SURUM}
HF=https://huggingface.co
K=/opt/tala-asistan
U=/usr/share/applications/sesli-asistan.desktop
I=/usr/share/icons/hicolor/scalable/apps/sesli-asistan.svg
dur() { echo "HATA: $*" >&2; exit 1; }

[ "$(id -u)" = 0 ] || dur "yönetici yetkisi gerekiyor: sudo sh kur.sh"
if [ "${1:-}" = kaldir ]; then
  for d in bin model ortam indir; do rm -rf "/opt/tala-asistan/$d"; done
  rm -f /opt/tala-asistan/sunucu.py /opt/tala-asistan/sayfa.html /opt/tala-asistan/sistem.txt /opt/tala-asistan/LISANSLAR.md "$U" "$I" /usr/bin/sesli-asistan
  rmdir "$K" 2>/dev/null || true
  echo "Sesli Asistan kaldırıldı."; exit 0
fi

case $(uname -m) in
  x86_64) M=x86_64; grep -qw avx2 /proc/cpuinfo || dur "bu işlemcide AVX2 yok (2013 ve sonrası bir işlemci gerekir)";;
  aarch64) M=arm64; grep -qw asimddp /proc/cpuinfo || dur "bu işlemci desteklenmiyor (ARMv8.2 dotprod gerekir)";;
  *) dur "bu işlemci türü desteklenmiyor: $(uname -m)";;
esac
bellek=$(awk '/MemTotal/{print int($2/1024)}' /proc/meminfo)
[ "$bellek" -ge 5600 ] || dur "en az 6 GB bellek gerekir (bu bilgisayarda $bellek MB var)"
mkdir -p "$K"
bos=$(df -Pm "$K" | awk 'NR==2{print $4}')
[ -f "$K/model/Qwen3-4B-Q4_K_M.gguf" ] || [ "$bos" -ge 6500 ] || dur "en az 6,5 GB boş disk gerekir ($bos MB boş). ISO'dan açtıysanız önce TALA-OS'u bir diske kurun."

if ! python3 -c 'import venv, ensurepip' 2>/dev/null; then
  echo "Python kuruluyor…"
  pacman -S --needed --noconfirm python || dur "Python kurulamadı. Sistem Ayarları'ndan paketleri güncelleyip yeniden deneyin."
fi

mkdir -p "$K/indir" "$K/model"
cd "$K/indir"
al() { # $1 adres, $2 dosya, $3 ozet: yarim kalan indirme kaldigi yerden surer
  echo "$3  $2" | sha256sum -c --status 2>/dev/null && return 0
  echo "İndiriliyor: $2"
  curl -fL --retry 5 --retry-delay 3 -C - -# -o "$2" "$1" || { rm -f "$2"; curl -fL --retry 5 --retry-delay 3 -# -o "$2" "$1"; } || dur "$2 indirilemedi"
  echo "$3  $2" | sha256sum -c --status || { rm -f "$2"; dur "$2 bozuk indi, yeniden deneyin"; }
}
curl -fsSL --retry 5 -o SHA256SUMS "$KAYNAK/SHA256SUMS-asistan.txt" || dur "sürüm bilgisi alınamadı"
ozet() { awk -v f="$1" '$2==f{print $1}' SHA256SUMS; }

P=tala-asistan-$M.tar.gz
al "$KAYNAK/$P" "$P" "$(ozet "$P")"
al "$HF/ggerganov/whisper.cpp/resolve/5359861c739e955e79d9a303bcbc70fb988958b1/ggml-small-q5_1.bin" ggml-small-q5_1.bin ae85e4a935d7a567bd102fe55afc16bb595bdb618e11b2fc7591bc08120411bb
S=$HF/rhasspy/piper-voices/resolve/8d2c956a41f53fda9e69322732b123196795ab29/tr/tr_TR/dfki/medium
al "$S/tr_TR-dfki-medium.onnx" tr_TR-dfki-medium.onnx 2a1eeca0c95bbd0b941544c78f2e70403c12498f6f19a6b61c3f95aa2fed8e25
curl -fsSL --retry 5 -o tr_TR-dfki-medium.onnx.json "$S/tr_TR-dfki-medium.onnx.json" || dur "ses ayarı indirilemedi"

G=Qwen3-4B-Q4_K_M.gguf
if ! echo "$(ozet "$G")  $K/model/$G" | sha256sum -c --status 2>/dev/null; then
  for p in 1 2; do al "$KAYNAK/$G.parca$p" "$G.parca$p" "$(ozet "$G.parca$p")"; done
  echo "Model birleştiriliyor…"
  cat "$G.parca2" >> "$G.parca1" && rm -f "$G.parca2" && mv "$G.parca1" "$K/model/$G"
  echo "$(ozet "$G")  $K/model/$G" | sha256sum -c --status || { rm -f "$K/model/$G"; dur "model bozuk, yeniden deneyin"; }
fi
mv ggml-small-q5_1.bin tr_TR-dfki-medium.onnx tr_TR-dfki-medium.onnx.json "$K/model/"

echo "Program kuruluyor…"
tar -xzf "$P" -C "$K" --no-same-owner
python3 -m venv "$K/ortam"
"$K/ortam/bin/pip" install -q --disable-pip-version-check --no-cache-dir piper-tts==1.9.3 || dur "seslendirme motoru kurulamadı"
install -Dm755 "$K/sesli-asistan" /usr/bin/sesli-asistan
install -Dm644 "$K/sesli-asistan.desktop" "$U"
install -Dm644 "$K/sesli-asistan.svg" "$I"
rm -f "$K/sesli-asistan" "$K/sesli-asistan.desktop" "$K/sesli-asistan.svg" "$P" SHA256SUMS
cd /; rmdir "$K/indir" 2>/dev/null || true
echo "Hazır. Uygulamalar'dan Sesli Asistan'ı açın."
