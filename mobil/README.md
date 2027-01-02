# TALA-OS Mobil 1.8.1

Android telefonlar için ana ekran, kilitli ekran, Denetim Merkezi ve uygulamalar. Hazır APK'ler [mobil-v1.8.1](https://github.com/teoman2121/TALA-OS/releases/tag/mobil-v1.8.1) sürümündedir.

| Klasör | İçerik |
|---|---|
| `uygulama/` | Android uygulaması: manifest, Java ve C kaynakları, görseller |
| `masaustu/` | "Masaüstü" kipinin derlendiği TALA-OS masaüstü kaynağının bu sürümdeki kopyası |
| `araclar/` | İkon üretme ve çeviri denetleme betikleri |

## Derleme

Android SDK 36 (build-tools 36.0.0), NDK ve Java 17 gerekir. macOS'ta denendi.

```bash
./derle.sh          # cikti/TALA-OS-Mobil.apk
HAFIF=1 ./derle.sh  # bildirimlere erişmeyen sürüm
```

İmza anahtarı depoda yoktur. İlk derlemede `anahtar/` altında size ait yeni bir anahtar üretilir. Bu yüzden kendi derlediğiniz APK, yayınlanan sürümün üstüne kurulamaz; önce onu kaldırmanız gerekir. `anahtar/` klasörünü kimseyle paylaşmayın.

Yazı tipi lisansları `masaustu/assets/FONTS.txt` ve `OFL.txt` dosyalarındadır.
