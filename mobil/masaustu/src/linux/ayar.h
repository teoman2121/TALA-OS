/* Sistem Ayarlari'nin Linux'a bagli bolumleri: bilgileri /usr/lib/tala/ayar okur, yetki isteyen isleri sudo ile
 * /usr/lib/tala/yonet yapar. Ikisi de arka planda calisir; sonuclari \TALA\Onbellek'e yazilir. */
static void u8_ch(CH *d, const char *s, int cap);
static const char *ch_u8(const CH *s);
enum { NO_AYAR = 2300, NO_GUNCEL_BAK, NO_GUNCELLE, NO_AD, NO_DILIM, NO_CIKIS, NO_GIRIS, NO_MIK, NO_SIFIRLA, NO_EKRAN, NO_AYAR_SON };
#define AYGIT_N 8
typedef struct { int n, secili, no[AYGIT_N]; CH ad[AYGIT_N][64]; const CH *p[AYGIT_N]; } SesAygit;
static struct {
    int hazir, paket, pacman, temiz, yeniden, esitlendi, wifi, bt, pil; /* pil: yuzde, -1 yok */
    CH dagitim[48], degisim[16], ekran[96], gecit[48], dns[96], ad[64], dilim[40], pil_durum[24], dokunmatik[64];
    CH kamera[4][64], yazici[4][64];
    int nkamera, nyazici;
    SesAygit cikis, giris;
} sis = {.pil = -1};
static int ses_cikis, ses_giris, mik = 100;
/* Yazilim Guncelleme */
enum { G_YOK, G_BAKILIYOR, G_BAKILDI, G_KURULUYOR, G_TAMAM, G_AG_YOK, G_HATA };
static int g_durum, g_paket, g_yapilan, g_asama;
static u64 g_boy;
static u64 ayar_t; /* son okuma; 0: hemen oku */
static u32 ayar_ozet;

static const CH AYAR_DOSYA[] = u"\\TALA\\Onbellek\\sistem.tsv", GUNCEL_DOSYA[] = u"\\TALA\\Onbellek\\guncelleme.tsv", GUNCEL_GUNLUK[] = u"\\TALA\\Onbellek\\guncelleme.txt";

static const CH *tr_pil(const CH *s) {
    return seq(s, u"Charging") ? u"Şarj oluyor" : seq(s, u"Full") ? u"Dolu" : seq(s, u"Discharging") ? u"Pilden çalışıyor" :
           seq(s, u"Not charging") ? u"Prize takılı, şarj olmuyor" : u"Bilinmiyor";
}
/* satir: anahtar \t deger \t ...; alanlar yerinde bolunur */
static int alanlara_bol(CH *s, CH **al, int max) {
    int n = 0;
    for (al[n++] = s; *s; s++)
        if (*s == u'\t') { *s = 0; if (n == max) break; al[n++] = s + 1; }
    for (int i = n; i < max; i++) al[i] = s;
    return n;
}
static void ses_ekle(SesAygit *a, CH **al) {
    if (a->n == AYGIT_N) return;
    a->no[a->n] = atoi_(al[1]);
    if (atoi_(al[2])) a->secili = a->no[a->n];
    scpy(a->ad[a->n], al[3], 64);
    a->p[a->n] = a->ad[a->n];
    a->n++;
}
static int dosya_metni(const CH *yol, CH *t, int cap) {
    static u8 b[24000];
    int n = fs_read(yol, b, sizeof b - 1);
    t[0] = 0;
    return n > 0 ? utf8to16(b, n, t, cap) : 0;
}
static void sistem_oku(void) {
    static CH t[6000];
    int len = dosya_metni(AYAR_DOSYA, t, 6000), s = 0;
    u32 h = 2166136261u;
    if (len <= 0) return;
    for (int i = 0; i < len; i++) h = (h ^ t[i]) * 16777619u;
    if (h == ayar_ozet && sis.hazir) return;
    ayar_ozet = h;
    memset(&sis, 0, sizeof sis);
    sis.hazir = 1;
    sis.pil = -1;
    for (int i = 0; i < len; i++) {
        CH *al[4];
        if (t[i] != u'\n') continue;
        t[i] = 0;
        alanlara_bol(t + s, al, 4);
        s = i + 1;
        const CH *k = al[0], *d = al[1];
        if (seq(k, u"dagitim")) scpy(sis.dagitim, d, 48);
        else if (seq(k, u"paketci")) sis.pacman = seq(d, u"pacman");
        else if (seq(k, u"paket")) sis.paket = atoi_(d);
        else if (seq(k, u"degisim")) scpy(sis.degisim, d, 16);
        else if (seq(k, u"temiz")) sis.temiz = 1;
        else if (seq(k, u"yeniden")) sis.yeniden = 1;
        else if (seq(k, u"ekran")) scpy(sis.ekran, d, 96);
        else if (seq(k, u"wifi")) sis.wifi++;
        else if (seq(k, u"gecit")) scpy(sis.gecit, d, 48);
        else if (seq(k, u"dns")) scpy(sis.dns, d, 96);
        else if (seq(k, u"ad")) scpy(sis.ad, d, 64);
        else if (seq(k, u"bluetooth")) sis.bt++;
        else if (seq(k, u"pil")) { sis.pil = iclamp(atoi_(d), 0, 100); scpy(sis.pil_durum, al[2], 24); }
        else if (seq(k, u"kamera")) { if (sis.nkamera < 4) scpy(sis.kamera[sis.nkamera++], d, 64); }
        else if (seq(k, u"yazici")) { if (sis.nyazici < 4) scpy(sis.yazici[sis.nyazici++], d, 64); }
        else if (seq(k, u"dokunmatik")) scpy(sis.dokunmatik, d, 64);
        else if (seq(k, u"dilim")) scpy(sis.dilim, d, 40);
        else if (seq(k, u"esitlendi")) sis.esitlendi = 1;
        else if (seq(k, u"cikis")) ses_ekle(&sis.cikis, al);
        else if (seq(k, u"giris")) ses_ekle(&sis.giris, al);
    }
    ses_cikis = sis.cikis.secili;
    ses_giris = sis.giris.secili;
    redraw_app(APP_SETTINGS);
}
static void kabuk(int no, const char *komut) {
    const char *a[] = {"sh", "-c", komut, NULL};
    k_baslat(no, a);
}
static void yonet(int no, const char *is, const char *deger) {
    const char *a[] = {"sudo", "-n", "/usr/lib/tala/yonet", is, deger, NULL};
    k_baslat(no, a);
}
/* aygit yaziliminin actigi ekranla mi calisiliyor (nomodeset; bkz. yukleyici.h) */
static int basit_ekran(void) {
    static int v = -1;
    char b[1200];
    if (v >= 0) return v;
    int n = (int)k_oku("/proc/cmdline", b, sizeof b - 1);
    b[imax(n, 0)] = 0;
    v = 0;
    for (int i = 0; i + 10 <= n; i++) v |= !memcmp(b + i, " nomodeset", 10);
    return v;
}
/* NVIDIA karti var ve surucusu kapali mi; degistirilebilmesi icin UEFI gerekir */
static int nvidia_kapali(void) {
    static int v = -1;
    char b[16];
    if (v < 0) v = k_oku("/run/modprobe.d/tala-ekran.conf", b, sizeof b) > 0 && k_oku("/sys/firmware/efi/fw_platform_size", b, sizeof b) > 0;
    return v;
}
static void nvidia_cb(int b, const CH *t) { (void)t; if (b == 1) yonet(NO_EKRAN, "ekran", "nvidia"); }
static void ekran_dogal_cb(int b, const CH *t) { (void)t; if (b == 1) yonet(NO_EKRAN, "ekran", "dogal"); }
/* "Ayşe'nin Bilgisayarı" -> "aysenin-bilgisayari": agda gecerli ad */
static void ag_adi(const CH *s, CH *o, int cap) {
    static const CH tr[] = u"çğıİöşüÇĞÖŞÜâîû", duz[] = u"cgiiosucgosuaiu";
    int n = 0;
    for (; *s && n < cap - 1; s++) {
        CH c = *s;
        for (int i = 0; tr[i]; i++) if (c == tr[i]) c = duz[i];
        if (c >= u'A' && c <= u'Z') c = (CH)(c + 32);
        if ((c >= u'a' && c <= u'z') || (c >= u'0' && c <= u'9')) o[n++] = c;
        else if ((c == u' ' || c == u'-' || c == u'_' || c == u'.') && n && o[n - 1] != u'-') o[n++] = u'-';
    }
    while (n && o[n - 1] == u'-') n--;
    o[n] = 0;
    if (!n) scpy(o, u"tala", cap);
}

/* ---- Yazilim Guncelleme ---- */
static void guncelleme_bak(void) {
    if (k_calisiyor(NO_GUNCEL_BAK) || k_calisiyor(NO_GUNCELLE)) return;
    g_durum = G_BAKILIYOR;
    kabuk(NO_GUNCEL_BAK, "sudo -n /usr/lib/tala/yonet guncelleme-bak > \"$HOME/TALA/Onbellek/guncelleme.tsv\"");
}
static void guncelle_cb(int b, const CH *t) {
    (void)t;
    if (b != 1 || k_calisiyor(NO_GUNCELLE)) return;
    g_durum = G_KURULUYOR;
    g_yapilan = g_asama = 0;
    kabuk(NO_GUNCELLE, "sudo -n /usr/lib/tala/yonet guncelle > \"$HOME/TALA/Onbellek/guncelleme.txt\" 2>&1");
}
static void guncelleme_sor(void) {
    CH m[300], a[32];
    size_text(a, 32, g_boy);
    fmt(m, 300, u"%d Arch Linux paketi güncellenecek, %s indirilecek. Kurulum sürerken bilgisayarı kapatmayın.", g_paket, a);
    alert(IC_SETTINGS, u"Paketler güncellensin mi?", m, u"Güncelle", u"Vazgeç", NULL, guncelle_cb);
}
/* pacman'in yazdiklarindan ilerleme: once indirilenler, sonra kurulanlar sayilir */
static void guncelleme_izle(void) {
    static CH t[24000];
    int len = dosya_metni(GUNCEL_GUNLUK, t, 24000), ind = 0, kur = 0, s = 0;
    for (int i = 0; i < len; i++) {
        if (t[i] != u'\n') continue;
        t[i] = 0;
        const CH *l = t + s;
        if (sprefix(l, u"upgrading ") || sprefix(l, u"installing ") || sprefix(l, u"reinstalling ")) kur++;
        else if (scontains(l, u" downloading...")) ind++;
        s = i + 1;
    }
    int as = kur ? 1 : 0, y = kur ? kur : ind;
    if (as != g_asama || y != g_yapilan) { g_asama = as; g_yapilan = y; redraw_app(APP_SETTINGS); }
}
static void guncelleme_oku(void) { /* "ad surum boy" */
    static CH t[24000];
    int len = dosya_metni(GUNCEL_DOSYA, t, 24000), s = 0;
    g_paket = 0;
    g_boy = 0;
    for (int i = 0; i < len; i++) {
        if (t[i] != u'\n') continue;
        int b = i;
        u64 v = 0;
        while (b > s && t[b - 1] != u' ') b--;
        for (; b < i && t[b] >= u'0' && t[b] <= u'9'; b++) v = v * 10 + (u64)(t[b] - u'0');
        g_paket++;
        g_boy += v;
        s = i + 1;
    }
}
static void yeniden_cb(int b, const CH *t) { (void)t; if (b == 1) power_off(1); }
static void sistem_sifirla_cb(int b, const CH *t) { (void)t; if (b == 1) yonet(NO_SIFIRLA, "sistem-sifirla", NULL); }
static void sistem_sifirla_sor(void) {
    alert(IC_CAUTION, u"Sistem değişiklikleri silinsin mi?",
          u"pacman ile kurduğunuz programlar, güncellemeler ve değiştirdiğiniz sistem dosyaları silinir; Arch Linux ilk günkü hâline döner. Belgeleriniz ve ayarlarınız kalır. Bu işlem geri alınamaz.",
          u"Sıfırla", u"Vazgeç", NULL, sistem_sifirla_cb);
}

static void temiz_cb(int b, const CH *t) { (void)t; if (b == 1) sistem_sifirla_sor(); }

/* ---- biten isler ---- */
static void ayar_bitti(int no, int kod) {
    if (no == NO_AYAR) {
        static int uyarildi;
        sistem_oku();
        if (sis.temiz && !uyarildi && !panel_live(&alertp)) {
            uyarildi = 1;
            alert(IC_CAUTION, u"Sistem değişiklikleri kullanılmadı",
                  u"Masaüstü son açılışta başlatılamadı. TALA-OS bu kez pacman ile yapılan değişiklikler olmadan açıldı; dosyalarınız yerinde. Sorun sürerse değişiklikleri sıfırlayın.",
                  u"Sıfırla…", u"Tamam", NULL, temiz_cb);
        }
        return;
    }
    if (no == NO_GUNCEL_BAK) {
        if (kod) g_durum = kod == 3 ? G_YOK : G_AG_YOK;
        else { guncelleme_oku(); g_durum = G_BAKILDI; }
    } else if (no == NO_GUNCELLE) {
        g_durum = kod ? G_HATA : G_TAMAM;
        if (kod) alert(IC_CAUTION, u"Güncelleme tamamlanamadı", u"Ayrıntılar TALA\\Onbellek\\guncelleme.txt dosyasında. Bağlantıyı denetleyip yeniden deneyin.", u"Tamam", NULL, NULL, NULL);
        else alert(IC_SETTINGS, u"Arch Linux güncellendi", u"Yeni sürümlerin kullanılması için bilgisayarı yeniden başlatın.", u"Yeniden Başlat", u"Sonra", NULL, yeniden_cb);
    } else if (no == NO_SIFIRLA) {
        if (kod) alert(IC_CAUTION, u"Sıfırlanamadı", u"Kalıcı disk bulunamadı; sistem değişiklikleri zaten kapatınca silinir.", u"Tamam", NULL, NULL, NULL);
        else alert(IC_SETTINGS, u"Sıfırlama hazır", u"Sistem değişiklikleri yeniden başlatınca silinecek.", u"Yeniden Başlat", u"Sonra", NULL, yeniden_cb);
    }
    ayar_t = 0;
    redraw_app(APP_SETTINGS);
}

/* ---- her dongude: ekrandaki secim ile sistem ayni mi ---- */
static void ayar_esitle(u64 t) {
    static u64 is_t, izle_t;
    static int dilim = 99, son_mik = 100, tek_h = -1, tek_g = -1;
    if (cfg.tekrar != tek_h || cfg.gecikme != tek_g) {
        static const int HIZ[] = {15, 30, 50}, GEC[] = {250, 420, 700};
        tek_h = cfg.tekrar;
        tek_g = cfg.gecikme;
        k_tekrar(HIZ[tek_h], GEC[tek_g]);
    }
    if (locked) return;
    int acik = app_window_count(APP_SETTINGS) > 0;
    if ((!ayar_t || (acik && t - ayar_t > 4000000)) && !k_calisiyor(NO_AYAR)) {
        ayar_t = t;
        kabuk(NO_AYAR, "/usr/lib/tala/ayar > \"$HOME/TALA/Onbellek/sistem.yeni\" && mv \"$HOME/TALA/Onbellek/sistem.yeni\" \"$HOME/TALA/Onbellek/sistem.tsv\"");
    }
    if (g_durum == G_KURULUYOR && t - izle_t > 700000) { izle_t = t; guncelleme_izle(); }
    if (!sis.hazir || t - is_t < 400000) return;
    is_t = t;
    if (cfg.tz != dilim && !k_calisiyor(NO_DILIM)) {
        static char s[8];
        int v = dilim = cfg.tz, k = 0;
        if (v < 0) { s[k++] = '-'; v = -v; }
        if (v > 9) s[k++] = (char)('0' + v / 10);
        s[k++] = (char)('0' + v % 10);
        s[k] = 0;
        yonet(NO_DILIM, "dilim", s);
    }
    CH ad[64];
    static CH son_ad[64];
    ag_adi(cfg.computer, ad, 60);
    if (!seq(ad, sis.ad) && !seq(ad, son_ad) && !k_calisiyor(NO_AD)) { scpy(son_ad, ad, 64); yonet(NO_AD, "ad", ch_u8(ad)); }
    for (int i = 0; i < 2; i++) { /* secilen ses aygiti */
        SesAygit *a = i ? &sis.giris : &sis.cikis;
        int v = i ? ses_giris : ses_cikis;
        if (!a->n || v == a->secili || k_calisiyor(NO_CIKIS + i)) continue;
        CH n[16];
        fmt(n, 16, u"%d", v);
        const char *k[] = {"wpctl", "set-default", ch_u8(n), NULL};
        a->secili = v;
        k_baslat(NO_CIKIS + i, k);
    }
    if (mik != son_mik && sis.giris.n && !k_calisiyor(NO_MIK)) {
        CH n[16];
        fmt(n, 16, u"%d%%", son_mik = mik);
        const char *k[] = {"wpctl", "set-volume", "@DEFAULT_AUDIO_SOURCE@", ch_u8(n), NULL};
        k_baslat(NO_MIK, k);
    }
}

/* ================= bolumler: 1 donerse bolum burada kuruldu ================= */
static const CH *O_TEKRAR[] = {u"Yavaş", u"Normal", u"Hızlı"}, *O_GECIKME[] = {u"Kısa", u"Normal", u"Uzun"};
static int ayar_bolum(int pane) {
    CH v[128], a[32];
    switch (pane) {
    case P_WIFI:
        r_value(u"Wi-Fi", sis.wifi ? u"Bağdaştırıcı var, kullanılamıyor" : u"Bağdaştırıcı yok");
        r_note(sis.wifi ? u"Wi-Fi aygıt yazılımları indirme boyunu büyüttüğü için TALA-OS'a eklenmedi. İnternet için Ethernet kablosu kullanın."
                        : u"Bu bilgisayarda Wi-Fi bağdaştırıcısı yok. Sanal makineler ana bilgisayarın bağlantısını Ethernet olarak kullanır.");
        r_link(u"Ağ", P_NET);
        return 1;
    case P_BT:
        r_value(u"Bluetooth", sis.bt ? u"Bağdaştırıcı var" : u"Bağdaştırıcı yok");
        r_note(sis.bt ? u"Aygıt eşleme henüz Ayarlar'da yok. Terminal'de “sudo pacman -S bluez bluez-utils” ile kurup bluetoothctl kullanabilirsiniz."
                      : u"Bu bilgisayarda Bluetooth bağdaştırıcısı yok. Klavye ve fare USB üzerinden çalışır.");
        return 1;
    case P_BATTERY:
        if (sis.pil >= 0) {
            fmt(v, 128, u"%%%d · %s", sis.pil, tr_pil(sis.pil_durum));
            r_value(u"Pil", v);
        } else r_value(u"Pil", u"Yok, prizden çalışıyor");
        r_popup(u"Ekranı uyut", &cfg.sleep_after, O_SLEEP, V_SLEEP, 5);
        r_popup(u"Ekran koruyucu", &cfg.saver_after, O_SAVER_AFTER, V_SAVER_AFTER, 6);
        return 1;
    case P_SOUND:
        if (sis.cikis.n) {
            r_popup(u"Çıkış aygıtı", &ses_cikis, sis.cikis.p, sis.cikis.no, sis.cikis.n);
            r_slider(u"Ses düzeyi", &cfg.ses, 0, 100);
        } else r_value(u"Çıkış aygıtı", u"Yok");
        if (sis.giris.n) {
            r_popup(u"Giriş aygıtı", &ses_giris, sis.giris.p, sis.giris.no, sis.giris.n);
            r_slider(u"Mikrofon düzeyi", &mik, 0, 100);
        } else r_value(u"Giriş aygıtı", u"Yok");
        r_note(sis.cikis.n ? u"Firefox ve Linux uygulamaları seçili aygıtı kullanır." : u"Ses aygıtı bulunamadı; uyarılar ekranda gösterilir.");
        return 1;
    case P_TRACKPAD:
        r_value(u"İzleme dörtgeni", sis.dokunmatik[0] ? sis.dokunmatik : u"Bağlı değil");
        if (sis.dokunmatik[0]) r_toggle(u"Doğal kaydırma", &cfg.natural);
        r_note(sis.dokunmatik[0] ? u"İki parmakla kaydırılır; tıklamak için yüzeye basılır." : u"Dizüstü bilgisayarlarda kendiliğinden tanınır.");
        return 1;
    case P_PRINTERS:
        for (int i = 0; i < sis.nyazici; i++) r_value(u"Yazıcı", sis.yazici[i]);
        if (!sis.nyazici) r_value(u"Yazıcılar", u"Yok");
        r_note(u"Yazıcı hizmeti (CUPS) kurulu gelmez. Terminal'de “sudo pacman -S cups” ile kurulur, http://localhost:631 adresinden ayarlanır.");
        return 1;
    case P_GAMECENTER: {
        int k = 0;
        for (int i = APP_COUNT; i < napp; i++)
            if (uyg_sabit(i) && APPS[i].name) { r_button(APPS[i].name, u"Aç", B_UYG + i); k++; }
        if (!k) r_value(u"Steam ve Heroic", u"Bu sürümde yok");
        r_note(k ? u"Epic Games, GOG ve Amazon oyunları Heroic ile açılır. Satranç çevrimdışı oynanır." : u"Steam ve Heroic yalnızca x86_64 ve ARM64 sürümlerinde bulunur. Satranç çevrimdışı oynanır.");
        return 1;
    }
    case P_UPDATE:
        r_value(u"TALA-OS", TALA_VERSION);
        r_button(u"Yeni TALA-OS sürümleri", u"Sürüm Sayfasını Aç", B_SURUMLER);
        r_title(u"Sistem paketleri");
        r_value(u"Sistem", sis.dagitim);
        if (!sis.pacman) { r_note(u"Bu sürümün paketleri yeni TALA-OS sürümleriyle güncellenir."); return 1; }
        fmt(v, 128, u"%d (son değişiklik %s)", sis.paket, sis.degisim);
        r_value(u"Kurulu paket", v);
        switch (g_durum) {
        case G_BAKILIYOR: r_value(u"Güncellemeler", u"Denetleniyor…"); break;
        case G_KURULUYOR:
            fmt(v, 128, g_asama ? u"Kuruluyor: %d / %d" : u"İndiriliyor: %d / %d", imin(g_yapilan, g_paket), g_paket);
            r_value(u"Güncelleme", v);
            break;
        case G_BAKILDI:
            if (!g_paket) { r_value(u"Güncellemeler", u"Sistem güncel"); break; }
            size_text(a, 32, g_boy);
            fmt(v, 128, u"%d paket, %s", g_paket, a);
            r_value(u"Güncellemeler", v);
            if (k_saklama()) r_button(u"Bütün paketler", u"Güncelle…", B_GUNCELLE);
            break;
        case G_AG_YOK: r_value(u"Güncellemeler", u"Denetlenemedi, interneti denetleyin"); break;
        case G_TAMAM: r_value(u"Güncellemeler", u"Kuruldu, yeniden başlatın"); break;
        case G_HATA: r_value(u"Güncellemeler", u"Tamamlanamadı"); break;
        }
        if (g_durum != G_BAKILIYOR && g_durum != G_KURULUYOR)
            r_button(u"Arch Linux paketleri", g_durum == G_TAMAM ? u"Yeniden Başlat" : u"Denetle", g_durum == G_TAMAM ? B_RESTART : B_GUNCEL_BAK);
        r_note(k_saklama() ? u"Çekirdek TALA-OS sürümüyle birlikte yenilenir. Bir güncelleme masaüstünün açılmasını engellerse TALA-OS değişiklikler olmadan yeniden başlar."
                           : u"Güncelleme kurmak için kalıcı disk gerekir: Genel › Depolama.");
        return 1;
    }
    return 0;
}
/* ortak bolumlere eklenen satirlar */
static void ayar_ag(void) {
    if (sis.gecit[0]) r_value(u"Yönlendirici", sis.gecit);
    if (sis.dns[0]) r_value(u"DNS", sis.dns);
    r_value(u"Ağdaki ad", sis.ad);
}
static void ayar_hakkinda(void) {
    CH v[128];
    r_value(u"Sistem", sis.dagitim);
    r_value(u"Çekirdek", ST->vendor);
    if (sis.ekran[0]) r_value(u"Ekran kartı", sis.ekran);
    fmt(v, 128, u"%d", sis.paket);
    if (sis.paket) r_value(u"Kurulu paket", v);
}
static void ayar_gizlilik(void) {
    r_value(u"Konum Servisleri", u"Yok");
    r_value(u"Kamera", sis.nkamera ? sis.kamera[0] : u"Bağlı değil");
    r_value(u"Mikrofon", sis.giris.n ? sis.giris.ad[0] : u"Bağlı değil");
}
