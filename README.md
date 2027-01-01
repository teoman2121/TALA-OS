# TALA-OS

macOS düzeninde, 21 dilde bir masaüstü; altında **Arch Linux** çalışır. Menü çubuğu, Dock, pencereler ve kendi
uygulamalarıyla gelir; Firefox, uygulama mağazası, Linux **AppImage** desteği, oyunlar için Steam, Heroic (Epic Games),
Wine ve Proton hazırdır.

**Site (21 dil):** https://tala-os.com.tr ·
**İndirmeler:** https://tala-os.com.tr/#indir

## Neler var

- **Kurulum ekranı:** ilk açılışta dil, klavye, tarih ve saat, kullanıcı ve isteğe bağlı TALA Hesabı
- **21 dil:** Türkçe ve İngilizce eksiksizdir; öteki dillerde çevrilmemiş metinler İngilizce görünür
- Açılış ve kilit ekranı, menü çubuğu, büyüteçli Dock, pencere animasyonları, Mission Control
- Spotlight, Uygulamalar ekranı, Denetim ve Bildirim Merkezi, sıcak köşeler, ekran koruyucu
- **Tarayıcı:** Firefox. Mozilla'nın Firefox'u değiştirilmeden kullanılır; yalnızca görünüm ayarları eklenmiştir
- **Oyun:** Steam, Epic Games için Heroic, Wine ve Proton (GE-Proton). `.exe` ve `.msi` dosyaları çift tıklamayla açılır
- **Uygulama Mağazası:** geliştiricilerin kendi sayfalarından indirilen AppImage uygulamaları, SHA-256 ile doğrulanır
- **AppImage:** indirdiğiniz uygulamayı çift tıklayın; Dock'ta ve Uygulamalar'da kendi simgesiyle görünür
- **Görev Yöneticisi:** uygulamalar, süreçler, işlemci, bellek, ağ ve disk (Ctrl+Shift+Esc ya da ⌥⌘Esc)
- **Terminal:** bash, `sudo`, `pacman`, nano… Kurduğunuz uygulamalar Uygulamalar ekranına eklenir
- Finder, Notlar, Hesap Makinesi, Takvim, Anımsatıcılar, Saat, Fotoğraflar, Önizleme,
  Metin Düzenleyici, Freeform, Satranç, Yapışkan Notlar, Sistem Ayarları, Destek
- **Sistem Ayarları Arch'ı yönetir:** paket güncellemeleri, bilgisayar adı, saat dilimi, ses aygıtları, tuş yineleme;
  ağ, ekran kartı ve pil bilgisi; sistem değişikliklerini tek düğmeyle sıfırlama
- Çözünürlük, koyu mod, erişilebilirlik, ekran süresi, parola ve Kilitli Mod

## Mimariler

| Mimari | Taban | Steam | Heroic, Proton | Wine |
|---|---|---|---|---|
| x86_64 | Arch Linux | var | var | var |
| ARM64 | Arch Linux ARM | Valve'ın ARM64 istemcisi | var | Proton'un içinde |

Arch Linux yalnızca x86_64 içindir; ARM64 sürümü ayrı bir topluluk projesi olan Arch Linux ARM'i kullanır.

**Steam** dosyaları TALA-OS ile dağıtılmaz: simgesine ilk bastığınızda istemci doğrudan Valve'ın sunucusundan kurulur.
Epic'in Linux sürümü yoktur; Epic hesabınızla **Heroic** üzerinden girersiniz.

**Oyun başarımı:** sanal makinelerde 3B hızlandırma yoktur ya da sınırlıdır; oyunlar işlemciyle çizilir, ağır oyunlar
oynanacak hızda çalışmaz. Kopya koruması ve hile önleme yazılımı olan bazı oyunlar Linux'ta hiç açılmaz.

## Gerekenler

| | En az | Önerilen |
|---|---|---|
| Bellek | 2 GB | 4 GB, oyun için 8 GB |
| İşlemci | 1 çekirdek | 4 çekirdek |
| Disk | – | 20 GB (oyunlar için daha fazla) |
| Ekran kartı (VirtualBox) | VMSVGA | VMSVGA, 128 MB |

Secure Boot kapalı olmalıdır. x86_64 ISO'su 64 bit UEFI, 32 bit UEFI ve eski BIOS ile açılır; hafif kip yalnızca 64 bit
UEFI'dedir. Gerçek bilgisayarlarda henüz denenmedi. Wi-Fi ve Bluetooth yoktur; internet için kablo gerekir.

**Ekran gelmezse:** TALA-OS masaüstüne ulaşamayan bir açılıştan sonra kendiliğinden *basit ekran sürücüsüne* (bilgisayarın
açılıştaki ekran kipi) geçer. Elle geçmek için logo göründüğünde **F8**'e basın. NVIDIA kartların açık kaynak sürücüsü
bazı bilgisayarlarda takıldığı için kapalı gelir; Sistem Ayarları > Ekranlar'dan denenebilir.

**USB belleğe yazmak:** balenaEtcher ya da Rufus ("DD Image" kipi) ile yazılırsa dosyalarınız bellekteki boş alanda kalır.
Rufus'un "ISO Image" kipi ve Ventoy ile de açılır, ama dosyalar kapatınca silinir.

Bellek 1 GB'tan azsa ya da açılışta **Esc**'e basarsanız **hafif kip** açılır: aynı masaüstü, Linux olmadan,
doğrudan UEFI üzerinde çalışır. Bu kipte internet, ses, tarayıcı, mağaza, oyunlar ve AppImage yoktur.

## Dosyalarınız

| Nereden açıldı | Dosyalar ve ayarlar |
|---|---|
| USB belleğe yazılmış ISO | bellekteki boş alanda kalır |
| CD/ISO, makinede tamamen boş bir disk varsa (önerilen) | sorar; kabul ederseniz o disk biçimlendirilir ve kullanılır |
| CD/ISO | bellektedir, kapatınca silinir |

İçinde veri ya da bölüm bulunan disklere dokunulmaz.

Disk varsa `pacman` ile kurduklarınız da diskte kalır. Yeni bir TALA-OS sürümüne geçince sistem değişiklikleri kenara
alınır, dosyalarınız yerinde durur. Bir güncelleme masaüstünün açılmasını engellerse bilgisayar, sistem değişiklikleri
olmadan yeniden başlar. `sudo`, kilit ekranı parolanızı sorar; parola belirlemediyseniz sormaz.

## TALA Hesabı ve makine kaydı

Hesap isteğe bağlıdır. Giriş yaparsanız dil, klavye, görünüm ve Dock gibi tercihler hesabınıza kaydedilir ve giriş
yaptığınız öteki TALA-OS bilgisayarlarına gelir. Dosyalar, notlar, parolalar ve güvenlik ayarları gönderilmez.

Kurulumda, kapatmazsanız ve dosyalar bir diskte saklanıyorsa, bilgisayara sunucumuzda sıralı bir numara verilir. Kayıtta
yalnızca numara, kurulum tarihi, sürüm, işlemci türü, dil ve giriş yaptıysanız hesap bulunur; AES-256-GCM ile şifrelidir.
Numara ekranda gösterilmez, bilgisayarda yalnızca root'un açabildiği bir klasörde durur. TALA-OS'tan hesaba giriş yalnızca
kayıtlı bilgisayarlardan yapılabilir.

**Destek** uygulamasında yazdığınız sorular Google Gemini'ye gönderilir. Avrupa Ekonomik Alanı, İsviçre ve Birleşik
Krallık'ta sohbet kapalıdır, e-posta adresi gösterilir.

Root girişi kapalıdır; yönetici işlemleri `sudo` ile yapılır. Kendi bilgisayarınızda `sudo passwd root` ile açabilirsiniz.

## Nasıl çalışır

Masaüstü tek bir C programıdır (`src/`). İki biçimde derlenir: doğrudan UEFI üzerinde çalışan hafif kip ve
Linux üzerinde, [wlroots](https://gitlab.freedesktop.org/wlroots/wlroots) ile Wayland bileşiricisi olarak çalışan
tam sürüm. Linux ve Windows uygulamalarının pencereleri (Wayland ve X11) TALA pencereleri olarak yönetilir.
Sistem salt okunur üç katmandan oluşur: `KOK.SQFS` Arch paketleri, `OYUN.SQFS` Heroic ve Proton, `TALA.SQFS` masaüstü.

- `src/` masaüstü: `gfx.h` çizim, `wm.h` pencereler, `shell.h` menü çubuğu ve Dock, `apps_*.h`, `settings.h`
  uygulamalar, `input.h` klavye ve fare, `yukleyici.h` Linux'u başlatan bölüm, `os.c` ana döngü
- `src/linux/` Wayland bileşiricisi (`konak_wl.c`), Linux pencereleri (`dis.h`), mağaza (`magaza.h`),
  Görev Yöneticisi (`gorev.h`), terminal ekranı (`ucbirim.h`)
- `linux/` paket listeleri (`arch/`, 32 bit x86 için `paketler.txt`), açılış betiği, hizmetler, tarayıcı ayarları
- `magaza/` mağazanın uygulama listesi ve her gün güncel sürümleri bulan betik
- `ci/` derleme, ISO ve sanal makine denemeleri
- `src/kurulum.h` kurulum ekranı ve hesap, `src/dil.h` diller, `src/destek.h` Destek; çeviriler `tools/dil/`, paketleri
  üreten betik `ci/dil-paket.py`
- `web/` indirme sitesi, hesap sayfası ve çeviriler

## Derleme

ISO'ların tamamı GitHub Actions'ta üretilir ve yayınlanmadan önce sanal makinede açılıp denenir
([`linux.yml`](.github/workflows/linux.yml)). Arch Linux bir bilgisayarda:

    ci/linux-derle.sh yapim                      # masaüstü
    sudo ci/arch-taban.sh x86_64 taban           # Arch tabanı
    ci/arch-oyun.sh x86_64 oyun                  # Heroic ve Proton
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

- Linux katmanındaki programlar kendi lisanslarıyla gelir; paketler değiştirilmez. Sürümlerinin listesi sistemde
  `/usr/share/tala/PAKETLER.tsv`, lisansları `/usr/share/licenses` klasöründedir. Kaynak kodları ve derleme tarifleri:
  Arch https://gitlab.archlinux.org/archlinux/packaging ve https://archive.archlinux.org · Arch Linux ARM
  https://github.com/archlinuxarm/PKGBUILDs · Debian https://snapshot.debian.org · Heroic
  https://github.com/Heroic-Games-Launcher/HeroicGamesLauncher · GE-Proton https://github.com/GloriousEggroll/proton-ge-custom
- TALA-OS; Arch Linux, Valve, Epic Games, Mozilla veya Microsoft ile bağlantılı değildir. Adlar ve markalar sahiplerinindir.
- Firefox, Mozilla Foundation'ın ticari markasıdır. TALA-OS, Mozilla ile bağlantılı değildir.
- Bu depoda ve yayınlanan sürümlerde Apple'a ait hiçbir görsel, yazı tipi veya duvar kâğıdı yoktur:
  ikonlar, simgeler, imleçler ve satranç taşları `tools/openart.h` içinde çizilir, duvar kâğıtları sistem
  açılırken üretilir. Arayüz yazı tipleri Mukta Mahee (OFL) ve PT Mono'dur (ParaType Free Font License);
  bkz. `assets/FONTS.txt`. Dil paketlerindeki harfler Google Noto yazı tiplerinden üretilir (OFL 1.1).
- `tools/mkassets.m` istenirse **kendi Mac'inizdeki** ikon ve yazı tiplerini yerel bir derlemeye gömer
  (`sh build.sh`). Böyle bir disk yalnızca kişisel kullanım içindir, paylaşmayın.

TALA-OS'un kendi kodu için henüz bir lisans seçilmedi. TALA-OS bağımsız bir projedir; Apple Inc. ile bağlantılı değildir.
