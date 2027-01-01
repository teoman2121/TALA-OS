/* Linux katmaninin yuklenmesi: \TALA\LINUX\CEKIRDEK (EFI saplamali Linux cekirdegi) ve INITRD.
 * Basarili olursa geri donmez; donerse (katman yok, bellek az, Esc) masaustu hafif kipte, dogrudan UEFI uzerinde acilir. */
static const CH LX_CEKIRDEK[] = u"\\TALA\\LINUX\\CEKIRDEK", LX_INITRD[] = u"\\TALA\\LINUX\\INITRD", LX_KOMUT[] = u"\\TALA\\LINUX\\KOMUT.TXT";
#define LX_BELLEK 1000 /* MB: daha az bellekte tarayici calismaz */

/* cekirdek initrd'yi bu aygit yolundaki LoadFile2 protokolunden ister (LINUX_EFI_INITRD_MEDIA_GUID) */
typedef struct LF2 LF2;
struct LF2 { STATUS (*LoadFile)(LF2 *, void *, u8, UINTN *, void *); };
static GUID G_LF2 = {0x4006c0c1, 0xfcb3, 0x403e, {0x99, 0x6d, 0x4a, 0x6c, 0x87, 0x24, 0xe0, 0x6d}};
static struct { u8 tur, alt, boy[2]; GUID g; u8 son[4]; } lx_yol = {
    4, 3, {20, 0}, {0x5568e427, 0x68fc, 0x4f3d, {0xac, 0x74, 0xca, 0x55, 0x52, 0x31, 0xcc, 0x68}}, {0x7F, 0xFF, 4, 0}};
static u8 *lx_initrd;
static u64 lx_initrd_boy;
static STATUS lx_ver(LF2 *lf, void *yol, u8 onyukleme, UINTN *boy, void *hedef) {
    (void)lf; (void)yol;
    if (!boy) return EFI_ERR(2);
    if (onyukleme) return EFI_ERR(3);
    int sigar = hedef && *boy >= lx_initrd_boy;
    *boy = (UINTN)lx_initrd_boy;
    if (!sigar) return EFI_ERR(5);
    memcpy(hedef, lx_initrd, (usize)lx_initrd_boy);
    return 0;
}
static LF2 lx_lf2 = {lx_ver};

static int lx_f8;
static int lx_esc(void) { /* Esc: hafif kip; F8: oteki ekran surucusu */
    KEY k = {0, 0};
    int esc = 0;
    while (ST->in && !ERR(ST->in->ReadKey(ST->in, &k))) {
        if (k.scan == 0x17) esc = 1;
        if (k.scan == 0x12) lx_f8 = 1;
    }
    return esc;
}
#ifdef __x86_64__
/* Ekran karti surucusu bazi kartlarda goruntuyu hic getiremiyor ya da takiliyor. Durum aygit yaziliminin belleginde durur ("TalaEkran", tek harf):
 *   D  Linux'un kart surucusu deneniyor, masaustu henuz gorulmedi
 *   T  kart surucusu calisiyor: kullanici kilit ekranini gecti (yonet ekran tamam)
 *   B  basit surucu: aygit yaziliminin actigi ekran kullanilir (nomodeset); cozunurluk degismez, 3B hizlandirma yoktur
 *   N  Ayarlar'dan NVIDIA surucusunun (nouveau) denenmesi istendi; denenirken n, calisirsa V. D ve T'de nouveau kapalidir (acilis/init)
 * Acilista D gorulurse onceki acilis masaustune ulasamamis demektir, B'ye gecilir; n gorulurse nouveau kapatilir. F8 basit surucuye gecer. */
static int lx_sanal(void) { /* sanal makine mi */
    u32 a = 1, b, c = 0, d;
    __asm__ volatile("cpuid" : "+a"(a), "=b"(b), "+c"(c), "=d"(d));
    return c >> 31;
}
static GUID G_TALA = {0x88f58093, 0xc36f, 0x4ba9, {0x91, 0xc1, 0x34, 0x38, 0x51, 0x3a, 0x57, 0x98}};
static void lx_ekran_sec(CH *komut, int cap) {
    static const CH AD[] = u"TalaEkran";
    u8 b[4] = {0}, c;
    u32 oz = 0;
    UINTN n = sizeof b;
    if (ERR(RT->GetVariable((CH *)AD, &G_TALA, &oz, &n, b)) || n != 1) b[0] = 0;
    c = b[0] == 'D' ? 'B' : b[0] == 'N' ? 'n' : b[0] == 'T' || b[0] == 'B' || b[0] == 'V' ? b[0] : 'D';
    /* sanal makinelerin ekran surucusu saglamdir ve pencereleri sik sik yarida kapatilir: orada D izlenmez */
    int sanal = lx_sanal() && !scontains(komut, u"tala.deneme");
    if (sanal && (!b[0] || b[0] == 'D')) c = b[0] = 'T';
    if (!sanal && c == 'D') boot_yazi(u"İlk açılış birkaç dakika sürebilir. Ekran gelmezse bilgisayarı kapatıp açın.");
    if (c == 'n') boot_yazi(u"NVIDIA sürücüsü deneniyor. Ekran gelmezse bilgisayarı kapatıp açın.");
    if (b[0] == 'n' && !lx_f8) boot_yazi(u"NVIDIA sürücüsü masaüstünü açamadı; onsuz açılıyor.");
    if (b[0] == 'D' && !lx_f8) boot_yazi(u"Önceki açılış tamamlanamadı; basit ekran sürücüsüyle açılıyor.");
    if (lx_f8) {
        c = c == 'B' ? 'D' : 'B';
        boot_yazi(c == 'B' ? u"Basit ekran sürücüsüyle açılıyor." : u"Ekran kartının sürücüsüyle açılıyor.");
    }
    if (c != b[0]) RT->SetVariable((CH *)AD, &G_TALA, 7, 1, &c);
    scat(komut, c == 'B' ? u" tala.ekran=B nomodeset" : c == 'T' ? u" tala.ekran=T" : c == 'n' ? u" tala.ekran=N" :
         c == 'V' ? u" tala.ekran=V" : u" tala.ekran=D", cap);
}
#else
static void lx_ekran_sec(CH *komut, int cap) { (void)komut; (void)cap; }
static int lx_sanal(void) { return 1; }
#endif
/* dosyayi okurken ilerleme cubugunu p0'dan p1'e goturur */
static u8 *lx_oku(const CH *yol, u64 *boy, float p0, float p1) {
    u64 sz = 0, n = 0;
    if (!fs_stat(yol, &sz, NULL, NULL) || !sz) return NULL;
    u8 *p = NULL;
    if (ERR(BS->AllocatePool(2, (UINTN)sz, (void **)&p))) return NULL;
    FILEP *f = fs_open(yol, MODE_R, 0);
    while (f && n < sz) {
        UINTN k = (UINTN)(sz - n > 0x200000 ? 0x200000 : sz - n);
        if (ERR(f->Read(f, &k, p + n)) || !k) break;
        n += k;
        boot_p = p0 + (p1 - p0) * (float)(u32)(n >> 10) / (float)(u32)(sz >> 10);
        boot_draw(0);
    }
    if (f) f->Close(f);
    if (n != sz) { BS->FreePool(p); return NULL; }
    *boy = sz;
    return p;
}
static void linux_baslat(HANDLE image) {
    int mb = (int)total_memory_mb();
    if (!fs_exists(LX_CEKIRDEK) || !fs_exists(LX_INITRD)) return;
    if (mb < LX_BELLEK) {
        fmt(linux_neden, 300, u"Tarayıcı ve AppImage için en az 1 GB bellek gerekir; bu bilgisayarda %d MB var. Sanal makinenin belleğini artırıp yeniden başlatın (önerilen: 4 GB).", mb);
        return;
    }
    static const CH esc[] = u"Hafif kip: açılışta Esc'ye basıldığı için Linux katmanı yüklenmedi. Tarayıcı ve AppImage için bilgisayarı yeniden başlatın.";
    if (lx_esc()) { scpy(linux_neden, esc, 300); return; }
    u64 boy = 0;
    u8 *cek = lx_oku(LX_CEKIRDEK, &boy, 0, 0.36f);
    lx_initrd = cek ? lx_oku(LX_INITRD, &lx_initrd_boy, 0.36f, 0.5f) : NULL;
    STATUS s = EFI_ERR(14);
    HANDLE h = NULL, ih = NULL;
    if (lx_initrd && lx_esc()) scpy(linux_neden, esc, 300);
    else if (lx_initrd) {
        /* bellekteki goruntunun aygit yolu: bazi aygit yazilimlari bos yolu kabul etmez */
        static struct { u8 tur, alt, b0, b1; u32 bellek; u64 bas, son; u8 bitis[4]; } __attribute__((packed)) yol = {1, 3, 24, 0, 2, 0, 0, {0x7F, 0xFF, 4, 0}};
        static CH komut[600] = u"quiet loglevel=0 vt.global_cursor_default=0 systemd.show_status=false rd.udev.log_level=3 fsck.mode=skip mitigations=auto";
        static u8 ek[500];
        LOADED *li;
        yol.bas = (u64)(UINTN)cek;
        yol.son = yol.bas + boy;
        int n = fs_read(LX_KOMUT, ek, sizeof ek - 1); /* denemeler ve sorun giderme: cekirdek komut satiri */
        if (n > 0) {
            while (n && ek[n - 1] <= ' ') n--;
            utf8to16(ek, n, komut, 560);
        }
        /* metin konsolu ekran belleginde yer tutmasin: 16 MB'lik sanal kartlarda masaustune yer kalmiyor.
         * Gercek bilgisayarda acik kalir: acilis hatalari ekranda gorunsun */
        if (lx_sanal()) scat(komut, u" drm_kms_helper.fbdev_emulation=0", 600);
        lx_ekran_sec(komut, 600);
        /* 32 bit UEFI: bazi aygit yazilimlari (OVMF'in SMM'li surumu) Linux'tan gelen calisma zamani cagrilarinda cokuyor */
        if (sizeof(void *) == 4) scat(komut, u" efi=noruntime", 600);
        s = BS->LoadImage(0, image, &yol, cek, (UINTN)boy, &h);
        if (!ERR(s) && !ERR(s = BS->HandleProtocol(h, &G_LOADED, (void **)&li))) {
            li->opts = komut;
            li->optsize = (u32)(slen(komut) + 1) * 2;
            BS->InstallPI(&ih, &G_DEVPATH, 0, &lx_yol);
            BS->InstallPI(&ih, &G_LF2, 0, &lx_lf2);
            s = BS->StartImage(h, NULL, NULL); /* cekirdek makineyi devralir */
        }
        fmt(linux_neden, 300, u"Linux katmanı başlatılamadı (kod %u). Tarayıcı ve AppImage bu açılışta kullanılamaz.", (u64)(s & 0xFF));
    }
    if (cek) BS->FreePool(cek);
    if (lx_initrd) BS->FreePool(lx_initrd);
    boot_p = 0;
    boot_draw(1);
}
