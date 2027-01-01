# TALA-OS

Türkçe bir masaüstü işletim sistemi. Menü çubuğu, Dock, pencereler ve kendi uygulamalarıyla gelir;
Firefox ile internete girer, Linux **AppImage** uygulamalarını çalıştırır ve bir uygulama mağazası vardır.

**Site (21 dil):** https://teoman2121.github.io/TALA-OS/ ·
**İndirmeler:** [Releases](https://github.com/teoman2121/TALA-OS/releases)

## Neler var

- Açılış ve kilit ekranı, menü çubuğu, büyüteçli Dock, pencere animasyonları, Mission Control
- Spotlight, Uygulamalar ekranı, Denetim ve Bildirim Merkezi, sıcak köşeler, ekran koruyucu
- **Tarayıcı:** Firefox (ESR). Mozilla'nın Firefox'u değiştirilmeden kullanılır; yalnızca görünüm ayarları eklenmiştir
- **Uygulama Mağazası:** geliştiricilerin kendi sayfalarından indirilen AppImage uygulamaları, SHA-256 ile doğrulanır
- **AppImage:** indirdiğiniz uygulamayı çift tıklayın; Dock'ta ve Uygulamalar'da kendi simgesiyle görünür
- Finder, Notlar, Hesap Makinesi, Takvim, Anımsatıcılar, Saat, Fotoğraflar, Önizleme,
  Metin Düzenleyici, Freeform, Satranç, Yapışkan Notlar, Etkinlik Monitörü, Terminal, Sistem Ayarları
- Çözünürlük, koyu mod, erişilebilirlik, ekran süresi, parola ve Kilitli Mod

## Gerekenler

| | En az | Önerilen |
|---|---|---|
| Bellek | 2 GB | 4 GB |
| İşlemci | 1 çekirdek | 2 veya daha fazla |
| Ekran kartı (VirtualBox) | VMSVGA | VMSVGA, 64 MB ve üstü |

EFI açık, Secure Boot kapalı olmalıdır. 32 bit x86 sürümünde Linux katmanı SSE2 ister.

Bellek 1 GB'tan azsa ya da açılışta **Esc**'e basarsanız **hafif kip** açılır: aynı masaüstü, Linux olmadan,
doğrudan UEFI üzerinde çalışır. Bu kipte internet, ses, tarayıcı, mağaza ve AppImage yoktur.

## Dosyalarınız

| Nereden açıldı | Dosyalar ve ayarlar |
|---|---|
| VDI diski (ARM64, x86_64) | diskte kalır |
| USB belleğe yazılmış ISO | bellekteki boş alanda kalır |
| CD/ISO, makinede tamamen boş bir disk varsa | sorar; kabul ederseniz o disk biçimlendirilir ve kullanılır |
| CD/ISO | bellektedir, kapatınca silinir |

İçinde veri ya da bölüm bulunan disklere dokunulmaz.

## Nasıl çalışır

Masaüstü tek bir C programıdır (`src/`). İki biçimde derlenir: doğrudan UEFI üzerinde çalışan hafif kip ve
Linux üzerinde, [wlroots](https://gitlab.freedesktop.org/wlroots/wlroots) ile Wayland bileşiricisi olarak çalışan
tam sürüm. Linux uygulamalarının pencereleri (Wayland ve X11) TALA pencereleri olarak yönetilir.
Linux katmanı Debian 13 paketlerinden kurulur (LoongArch: Debian 14'ün geliştirme sürümü); paketler değiştirilmez.

- `src/` masaüstü: `gfx.h` çizim, `wm.h` pencereler, `shell.h` menü çubuğu ve Dock, `apps_*.h`, `settings.h`
  uygulamalar, `input.h` klavye ve fare, `yukleyici.h` Linux'u başlatan bölüm, `os.c` ana döngü
- `src/linux/` Wayland bileşiricisi (`konak_wl.c`), Linux pencereleri (`dis.h`), mağaza (`magaza.h`)
- `linux/` Debian paket listesi, hizmetler, tarayıcı ayarları
- `magaza/` mağazanın uygulama listesi ve her gün güncel sürümleri bulan betik
- `ci/` derleme, ISO ve sanal makine denemeleri
- `web/` indirme sitesi, giriş sayfası (giriş için Netlify Identity gerekir) ve çeviriler

## Derleme

ISO'ların tamamı GitHub Actions'ta üretilir ve yayınlanmadan önce sanal makinede açılıp denenir
([`linux.yml`](.github/workflows/linux.yml)). Linux bir bilgisayarda:

    ci/linux-derle.sh yapim                      # masaüstü (Debian 13)
    sudo ci/linux-taban.sh amd64 taban           # Debian tabanı
    ci/linux-katman.sh yapim taban lx
    ci/derle.sh x86_64 tala.efi                  # UEFI programı
    ci/iso.sh x86_64 tala.efi TALA-OS.iso lx

Yalnızca hafif kip macOS'ta da derlenir: `sh build-open.sh`

## Klavye

| İşlem | Kısayol (VirtualBox'ta ⌘ yerine Ctrl) |
|---|---|
| Spotlight | ⌘Boşluk |
| Uygulama değiştir | ⌘Tab |
| Kapat / Çık / Küçült | ⌘W / ⌘Q / ⌘M |
| Mission Control / Uygulamalar / Masaüstü | F3 / F4 / F11 |
| Ekran resmi / Kilitle | F12 / ⌘L |
| İmleci klavyeyle oynat | ⌃⌥ + oklar |

## Lisanslar ve görseller

- Linux katmanındaki programlar kendi lisanslarıyla gelir. Sürümlerinin listesi sistemde
  `/usr/share/tala/PAKETLER.tsv`, bildirimleri `/usr/share/doc/*/copyright` dosyalarındadır. Kaynak kodları:
  https://snapshot.debian.org ve https://sources.debian.org
- Firefox, Mozilla Foundation'ın ticari markasıdır. TALA-OS, Mozilla ile bağlantılı değildir.
- Bu depoda ve yayınlanan sürümlerde Apple'a ait hiçbir görsel, yazı tipi veya duvar kâğıdı yoktur:
  ikonlar, simgeler, imleçler ve satranç taşları `tools/openart.h` içinde çizilir, duvar kâğıtları sistem
  açılırken üretilir. Arayüz yazı tipleri Mukta Mahee (OFL) ve PT Mono'dur (ParaType Free Font License);
  bkz. `assets/FONTS.txt`.
- `tools/mkassets.m` istenirse **kendi Mac'inizdeki** ikon ve yazı tiplerini yerel bir derlemeye gömer
  (`sh build.sh`). Böyle bir disk yalnızca kişisel kullanım içindir, paylaşmayın.

TALA-OS'un kendi kodu için henüz bir lisans seçilmedi. TALA-OS bağımsız bir projedir; Apple Inc. ile bağlantılı değildir.
