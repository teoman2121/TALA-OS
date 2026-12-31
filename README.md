# TALA-OS

UEFI üzerinde doğrudan açılan, Türkçe bir masaüstü. Menü çubuğu, Dock, pencereler ve 16 uygulama
tek bir UEFI programının içinde; kendi çekirdeği yoktur.

**Site (21 dil):** https://teoman2121.github.io/TALA-OS/ ·
**İndirmeler:** [Releases](https://github.com/teoman2121/TALA-OS/releases)

## Neler var

- Açılış ve kilit ekranı, menü çubuğu, büyüteçli Dock, pencere animasyonları, Mission Control
- Spotlight, Uygulamalar ekranı, Denetim ve Bildirim Merkezi, sıcak köşeler, ekran koruyucu
- Finder, Notlar, Hesap Makinesi, Takvim, Anımsatıcılar, Saat, Fotoğraflar, Önizleme,
  Metin Düzenleyici, Freeform, Satranç, Yapışkan Notlar, Etkinlik Monitörü, Terminal, Sistem Ayarları
- Çözünürlük (VirtualBox'ta 1024×768 – 2560×1440), koyu mod, erişilebilirlik, ekran süresi,
  parola ve Kilitli Mod

## Mimariler

| Mimari | Durum |
|---|---|
| ARM64 | hazır (VirtualBox'ta, Apple Silicon üzerinde denendi) |
| x86_64, i686, ARM32, RISC-V 64, LoongArch 64 | CI'da derleme ve QEMU açılış testleri ekleniyor |

## Sınırlar

Ağ, internet, ses, web tarayıcısı yoktur ve başka program çalıştırmaz. ISO salt okunurdur;
ayarların kalması için VDI diskini kullanın. İmzasızdır, Secure Boot kapalı olmalıdır.

## Görseller

Bu depoda ve yayınlanan sürümlerde Apple'a ait hiçbir görsel, yazı tipi veya duvar kâğıdı yoktur:
ikonlar, simgeler, imleçler ve satranç taşları `tools/openart.h` içinde çizilir, duvar kâğıtları
sistem açılırken üretilir. Yazılar Mukta Mahee (OFL) ve PT Mono (ParaType Free Font License)
yazı tiplerindendir; bkz. `assets/FONTS.txt`.

`tools/mkassets.m` istenirse **kendi Mac'inizdeki** ikon ve yazı tiplerini yerel bir derlemeye gömer
(`sh build.sh`). Böyle bir disk yalnızca kişisel kullanım içindir, paylaşmayın.

## Derleme (macOS)

    sh build-open.sh   # yayınlanan sürüm: out-open/TALA-OS-arm64.iso ve .vdi

## Klavye

| İşlem | Kısayol (VirtualBox'ta ⌘ yerine Ctrl) |
|---|---|
| Spotlight | ⌘Boşluk |
| Uygulama değiştir | ⌘Tab |
| Kapat / Çık / Küçült | ⌘W / ⌘Q / ⌘M |
| Mission Control / Uygulamalar / Masaüstü | F3 / F4 / F11 |
| Ekran resmi / Kilitle | F12 / ⌘L |
| İmleci klavyeyle oynat | ⌃⌥ + oklar |

## Kaynak

- `src/` sistem: `gfx.h` çizim, `wm.h` pencereler, `shell.h` menü çubuğu ve Dock,
  `apps_*.h`, `settings.h` uygulamalar, `input.h` klavye ve fare, `os.c` ana döngü
- `tools/pelink.py` derlenen nesneyi UEFI programına bağlar
- `web/indirme` indirme sitesi, `web/hesap` giriş sayfası (giriş için Netlify Identity gerekir),
  `web/diller` çeviriler (`python3 web/derle.py` sayfalara gömer)

Henüz bir lisans seçilmedi. TALA-OS bağımsız bir projedir; Apple Inc. ile bağlantılı değildir.
