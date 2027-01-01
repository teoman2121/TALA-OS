/* Kurulum ekrani: ilk acilista dil, klavye, tarih ve saat, kullanici ve TALA Hesabi. Kilit ekraninin yerine cizilir
 * (lock_px); girdiler input.h'den gelir. Ayarlar'dan "Giris Yap" yalnizca hesap sayfasini acar (kur_tek). */
enum { KS_DIL, KS_BOLGE, KS_KULLANICI, KS_HESAP, KS_BITTI };
enum { KA_DEVAM = 1, KA_GERI, KA_DIL, KA_KLAVYE, KA_TZ, KA_H24, KA_OTO, KA_TARIH, KA_ALAN, KA_MOD, KA_KAYIT };
enum { NO_HESAP_CIHAZ = 2400, NO_HESAP_GIRIS, NO_HESAP_ARKA, NO_SAAT, NO_HESAP_AL, NO_HESAP_VER, NO_HESAP_SON };
enum { EA_AD, EA_PAROLA, EA_PAROLA2, EA_EPOSTA, EA_HPAROLA, EA_N };
static int kur_acik, kur_tek, kur_sayfa, kur_odak = -1, kur_mod = 2, kur_mesgul, kur_ust = -1, kur_sonra;
static CH kur_hata[160], kur_m[EA_N][96], makine_kayitli[4], hesap_eposta[96];
static Editor kur_ed[EA_N];
static int kur_tarih[5]; /* gun ay yil saat dakika */
static Ui kur_ui;
static Hit kur_h[64];
#ifdef TALA_LINUX
#define KUR_HESAP 1
/* ISO'dan acilan gecici oturum: kayitli makine yok, hesaba girilemez; istek cfg.kurulum'da (2: giris, 3: yeni hesap) saklanir,
 * dosyalar diske gecip yeniden acilinca hesap sayfasi kendiliginden gelir (hesap_esitle) */
#define KUR_GECICI (!kur_tek && !k_saklama())
#else
#define KUR_HESAP 0
#define KUR_GECICI 0
#endif

/* "anahtar=deger" dosyasindan bir satir */
static int satir_deger(const CH *yol, const char *k, CH *o, int cap) {
    static u8 b[1200];
    int n = fs_read(yol, b, sizeof b - 1), kn = 0;
    o[0] = 0;
    while (k[kn]) kn++;
    for (int i = 0; i < n;) {
        int s = i, j = 0;
        while (i < n && b[i] != '\n') i++;
        while (j < kn && s + j < i && b[s + j] == (u8)k[j]) j++;
        if (j == kn && s + j < i && b[s + j] == '=') { o[utf8to16(b + s + kn + 1, i - s - kn - 1, o, cap)] = 0; return 1; }
        i++;
    }
    return 0;
}
static void hesap_oku(void) {
    satir_deger(u"\\TALA\\MAKINE.TXT", "kayitli", makine_kayitli, 4);
    satir_deger(u"\\TALA\\HESAP.TXT", "eposta", hesap_eposta, 96);
}
static void kur_goster(void) { lock_redraw = 1; }
static void kur_sayfaya(int s) {
    static const int ILK[] = {-1, -1, EA_AD, -1, -1};
    kur_sayfa = s;
    kur_hata[0] = 0;
    kur_odak = s == KS_HESAP && kur_mod < 2 && !KUR_GECICI ? EA_EPOSTA : ILK[s];
    kur_goster();
}
static void kurulum_ac(int yalniz_hesap) {
    for (int i = 0; i < EA_N; i++) {
        kur_m[i][0] = 0;
        ed_init(&kur_ed[i], kur_m[i], i == EA_AD ? 32 : 96, 0);
        kur_ed[i].secret = i == EA_PAROLA || i == EA_PAROLA2 || i == EA_HPAROLA;
    }
    if (!seq(cfg.user, u"Kullanıcı")) ed_set(&kur_ed[EA_AD], cfg.user);
    TIME n = now_t;
    kur_tarih[0] = n.day; kur_tarih[1] = n.month; kur_tarih[2] = n.year; kur_tarih[3] = n.hour; kur_tarih[4] = n.minute;
    kur_tek = yalniz_hesap;
    kur_mod = yalniz_hesap ? 0 : 2;
    kur_mesgul = 0;
    kur_acik = 1;
    hesap_oku();
    kur_sayfaya(yalniz_hesap ? KS_HESAP : KS_DIL);
}
static void kur_kapat(void) {
    for (int i = EA_PAROLA; i < EA_N; i++) memset(kur_m[i], 0, sizeof kur_m[i]);
    if (!kur_tek) {
        cfg.kurulum = kur_sonra ? kur_sonra : 1;
        settings_save();
    }
    kur_acik = 0;
    locked = 2; /* masaustune yumusak gecis */
    dirty_all();
}

#ifdef TALA_LINUX
static void kur_calistir(int no, const char *is, const CH *const *satir, int n) {
    static char g[900];
    int k = 0;
    const char *a[] = {"sudo", "-n", "/usr/lib/tala/yonet", "hesap", is, NULL};
    for (int i = 0; i < n; i++) {
        k += utf16to8(satir[i], slen(satir[i]), (u8 *)g + k, (int)sizeof g - k - 2);
        g[k++] = '\n';
    }
    g[k] = 0;
    k_baslat_girdi(no, a, g);
    memset(g, 0, sizeof g);
}
static void makine_kaydet(int no) {
    CH dk[4];
    sfrom(dk, DILLER[cfg.dil].kod, 4);
    const CH *s[] = {TALA_VERSION_, ARCH_NAME, dk};
    kur_calistir(no, "cihaz", s, 3);
}
static void kur_giris(void) {
    const CH *s[] = {kur_m[EA_EPOSTA], kur_m[EA_HPAROLA], cfg.user};
    kur_mesgul = 2;
    kur_calistir(NO_HESAP_GIRIS, kur_mod ? "yeni" : "giris", s, kur_mod ? 3 : 2);
    kur_goster();
}
/* ---- tercihler hesapta: "dil=3;kb=1;..." ----
 * Yalnizca asagidaki ayarlar gider; parola, bilgisayar adi, cozunurluk, saat dilimi ve dosyalar gitmez. */
static const CH *const ESIT[] = {u"dil", u"kb", u"h24", u"seconds", u"weekstart", u"datefmt", u"dark", u"autodark", u"accent", u"wall",
    u"contrast", u"motion", u"transp", u"cursor", u"dock", u"magnify", u"magsize", u"autohide", u"mineffect", u"indicators",
    u"natural", u"tracking", u"dclick", u"saverstyle", u"bigclock", u"tekrar", u"gecikme"};
#define NESIT ((int)(sizeof ESIT / sizeof *ESIT))
static const CH ESIT_DOSYA[] = u"\\TALA\\ESIT.TXT", TERCIH_DOSYA[] = u"\\TALA\\TERCIH.TXT";
static int esit_anahtar(const CH *k) {
    for (int i = 0; i < NKEYS; i++) if (seq(KEYS[i].k, k)) return i;
    return -1;
}
static void esit_metin(CH *o) {
    CH s[40];
    o[0] = 0;
    for (int i = 0; i < NESIT; i++) {
        int k = esit_anahtar(ESIT[i]);
        if (k < 0) continue;
        fmt(s, 40, u"%s%s=%d", o[0] ? u";" : u"", ESIT[i], *KEYS[k].v);
        scat(o, s, 640);
    }
}
static void esit_kaydet(const CH *s) {
    static u8 b[700];
    CH t[660];
    scpy(esit.son, s, 640);
    fmt(t, 660, u"son=%s\n", s);
    fs_write(ESIT_DOSYA, b, utf16to8(t, slen(t), b, sizeof b));
    esit.durum = ES_TAMAM;
}
static void esit_uygula(const CH *s) { /* hesaptan gelen: yalnizca listedeki anahtarlar, izin verilen sinirlar icinde */
    int duvar = cfg.wall, eski_dil = cfg.dil;
    while (*s) {
        CH k[16];
        int n = 0;
        while (*s && *s != u'=' && *s != u';') { if (n < 15) k[n++] = *s; s++; }
        k[n] = 0;
        if (*s == u'=') {
            int v = atoi_(++s), izin = 0, i = esit_anahtar(k);
            for (int j = 0; j < NESIT; j++) izin |= seq(ESIT[j], k);
            if (izin && i >= 0) { if (seq(k, u"wall")) duvar = iclamp(v, 0, nwall - 1); else *KEYS[i].v = iclamp(v, KEYS[i].lo, KEYS[i].hi); }
        }
        while (*s && *s != u';') s++;
        if (*s) s++;
    }
    if (cfg.dil != eski_dil) dil_sec(cfg.dil);
    set_wallpaper(duvar);
    settings_changed();
    if (kur_acik) kur_goster();
}
static void esit_al(void) { kur_calistir(NO_HESAP_AL, "tercih-al", NULL, 0); }
static void esit_ver(void) {
    esit_metin(esit.aday);
    const CH *s[] = {esit.aday};
    kur_calistir(NO_HESAP_VER, "tercih-ver", s, 1);
}
static void esit_bitti(int no, int kod) {
    CH v[640];
    if (kod == 10 || kod == 15) esit.durum = ES_OTURUM; /* oturum suresi doldu ya da makine kaydi silindi */
    if (kod || !hesap_eposta[0]) return;
    if (no == NO_HESAP_VER) { esit_kaydet(esit.aday); return; }
    satir_deger(TERCIH_DOSYA, "tercih", v, 640);
    fs_delete(TERCIH_DOSYA);
    if (!v[0]) { esit_ver(); return; } /* yeni hesap: bu bilgisayarin tercihleri yazilir */
    esit_uygula(v);
    esit_metin(v);
    esit_kaydet(v);
}
static void esit_yokla(u64 t) {
    static CH simdi[640];
    if (!hesap_eposta[0] || esit.durum == ES_OTURUM || kur_acik || k_calisiyor(NO_HESAP_AL) || k_calisiyor(NO_HESAP_VER) || t < esit.bak) return;
    esit.bak = t + 2000000;
    esit_metin(simdi);
    if (!esit.okundu) { /* acilis: burada degisiklik yoksa hesaptaki alinir */
        esit.okundu = 1;
        satir_deger(ESIT_DOSYA, "son", esit.son, 640);
        esit.bak = t + 60000000;
        if (!esit.son[0] || seq(simdi, esit.son)) { esit_al(); return; }
    }
    if (esit.son[0] && seq(simdi, esit.son)) { esit.durum = ES_TAMAM; return; }
    if (!seq(simdi, esit.aday)) { scpy(esit.aday, simdi, 640); esit.aday_t = t; esit.durum = ES_BEKLIYOR; return; } /* degisiklik bitsin */
    if (t - esit.aday_t < 4000000) return;
    esit.bak = t + 60000000; /* basarisiz olursa bir dakika sonra yeniden */
    if (esit.son[0]) esit_ver(); else esit_al();
}
static void hesap_bitti(int no, int kod) {
    if (no == NO_HESAP_AL || no == NO_HESAP_VER) { esit_bitti(no, kod); redraw_app(APP_SETTINGS); return; }
    hesap_oku();
    if (no == NO_HESAP_GIRIS && !kod) {
        memset(&esit, 0, sizeof esit);
        esit.okundu = 1;
        esit.bak = now_us() + 60000000;
        fs_delete(ESIT_DOSYA);
        esit_al();
    }
    if (!hesap_eposta[0]) { esit.son[0] = 0; fs_delete(ESIT_DOSYA); }
    redraw_app(APP_SETTINGS);
    if (no == NO_HESAP_CIHAZ && kur_acik) { /* numara alinamasa da kurulum surer: sonra arka planda yeniden denenir */
        if (kur_mod < 2) kur_giris();
        else { kur_mesgul = 0; kur_sayfaya(KS_BITTI); }
    }
    if (no != NO_HESAP_GIRIS) return;
    kur_mesgul = 0;
    if (!kur_acik) return;
    if (!kod) { if (kur_tek) kur_kapat(); else kur_sayfaya(KS_BITTI); return; }
    scpy(kur_hata, kod == 10 ? u"E-posta ya da parola yanlış." : kod == 11 ? u"Bu e-posta ile zaten bir hesap var." :
         kod == 12 ? u"Geçerli bir e-posta adresi yazın." : kod == 13 ? u"Parola en az 8 karakter olmalı." :
         kod == 14 ? u"Çok fazla deneme yapıldı. Biraz sonra yeniden deneyin." :
         kod == 15 ? u"Giriş için bu bilgisayarın kayıtlı olması ve dosyaların diskte saklanması gerekir." :
         kod == 20 ? u"Sunucuya ulaşılamadı. İnternet bağlantınızı denetleyin." : u"İşlem yapılamadı. Daha sonra yeniden deneyin.", 160);
    kur_goster();
}
/* kaydi istenen ama numara alamamis makine: dosyalar diskteyse arada bir yeniden denenir */
static void hesap_esitle(u64 t) {
    static u64 son;
    static int okundu;
    if (!okundu) { okundu = 1; hesap_oku(); }
    if (cfg.kurulum > 1 && !locked && !kur_acik && k_saklama()) { /* gecici oturumda istenen hesap girisi */
        int yeni = cfg.kurulum - 2;
        cfg.kurulum = 1;
        settings_save();
        if (!hesap_eposta[0]) { lock_screen(1); kurulum_ac(1); kur_mod = yeni; kur_goster(); }
        return;
    }
    esit_yokla(t);
    if (locked || !cfg.kurulum || !cfg.kayit || makine_kayitli[0] || !k_saklama() || (son && t - son < 600000000ull)) return;
    son = t;
    makine_kaydet(NO_HESAP_ARKA);
}
static void saat_uygula(void) { /* cfg.saat_oto: internetten; degilse secilen tarih ve saat */
    static char s[24];
    const char *a[] = {"sudo", "-n", "/usr/lib/tala/yonet", "saat", s, NULL};
    if (cfg.saat_oto) { const char *o = "otomatik"; int i = 0; while ((s[i] = o[i])) i++; }
    else {
        i64 y = kur_tarih[2], m = kur_tarih[1], g = kur_tarih[0];
        y -= m <= 2; /* gun sayisi: 1970'ten beri */
        i64 e = y / 400, yy = y - e * 400, dy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + g - 1;
        i64 v = ((e * 146097 + yy * 365 + yy / 4 - yy / 100 + dy - 719468) * 24 + kur_tarih[3] - cfg.tz) * 3600 + kur_tarih[4] * 60;
        int n = 0;
        char r[24];
        do { r[n++] = (char)('0' + v % 10); v /= 10; } while (v);
        for (int i = 0; i < n; i++) s[i] = r[n - 1 - i];
        s[n] = 0;
    }
    k_baslat(NO_SAAT, a);
}
#endif

static void kur_devam(void) {
    if (kur_mesgul) return;
    kur_hata[0] = 0;
    switch (kur_sayfa) {
    case KS_DIL: kur_sayfaya(KS_BOLGE); return;
    case KS_BOLGE:
        DIS(saat_uygula();)
        kur_sayfaya(KS_KULLANICI);
        return;
    case KS_KULLANICI:
        if (!seq(kur_m[EA_PAROLA], kur_m[EA_PAROLA2])) { scpy(kur_hata, u"Parolalar aynı değil.", 160); kur_goster(); return; }
        if (kur_m[EA_AD][0]) scpy(cfg.user, kur_m[EA_AD], 32);
        if (kur_m[EA_PAROLA][0]) { kur_m[EA_PAROLA][31] = 0; set_password(kur_m[EA_PAROLA]); }
        settings_changed();
        kur_sayfaya(KUR_HESAP ? KS_HESAP : KS_BITTI);
        return;
    case KS_HESAP:
#ifdef TALA_LINUX
        if (KUR_GECICI) { kur_sonra = kur_mod < 2 ? 2 + kur_mod : 0; kur_sayfaya(KS_BITTI); return; }
        if (kur_mod < 2 && !kur_m[EA_EPOSTA][0]) { scpy(kur_hata, u"Geçerli bir e-posta adresi yazın.", 160); kur_goster(); return; }
        if (kur_mod < 2 && slen(kur_m[EA_HPAROLA]) < 8) { scpy(kur_hata, u"Parola en az 8 karakter olmalı.", 160); kur_goster(); return; }
        if (kur_mod < 2 && ((!cfg.kayit && !makine_kayitli[0]) || !k_saklama())) { /* sunucu yalnizca kayitli makineleri kabul eder */
            scpy(kur_hata, u"Giriş için bu bilgisayarın kayıtlı olması ve dosyaların diskte saklanması gerekir.", 160);
            kur_goster();
            return;
        }
        if (cfg.kayit && !makine_kayitli[0] && k_saklama()) { kur_mesgul = 1; makine_kaydet(NO_HESAP_CIHAZ); kur_goster(); return; }
        if (kur_mod < 2) { kur_giris(); return; }
#endif
        if (kur_tek) kur_kapat(); else kur_sayfaya(KS_BITTI);
        return;
    case KS_BITTI: kur_kapat(); return;
    }
}
static void kur_geri(void) {
    if (kur_mesgul) return;
    if (kur_tek) { kur_kapat(); return; }
    if (kur_sayfa == KS_BITTI) kur_sayfaya(KUR_HESAP ? KS_HESAP : KS_KULLANICI);
    else if (kur_sayfa > KS_DIL) kur_sayfaya(kur_sayfa - 1);
}
static void kur_eylem(int act, int arg) {
    static const int ALT[] = {1, 1, 2024, 0, 0}, UST[] = {31, 12, 2099, 23, 59};
    if (kur_mesgul) return;
    switch (act) {
    case KA_DEVAM: kur_devam(); return;
    case KA_GERI: kur_geri(); return;
    case KA_DIL: dil_sec(arg); break;
    case KA_KLAVYE: cfg.kb = arg; break;
    case KA_TZ: cfg.tz = iclamp(cfg.tz + (arg ? 1 : -1), -12, 14); break;
    case KA_H24: cfg.h24 = !cfg.h24; break;
    case KA_OTO: cfg.saat_oto = !cfg.saat_oto; break;
    case KA_TARIH: {
        int i = arg / 2, v = kur_tarih[i] + (arg % 2 ? 1 : -1);
        kur_tarih[i] = v > UST[i] ? ALT[i] : v < ALT[i] ? UST[i] : v;
        kur_tarih[0] = imin(kur_tarih[0], mdays(kur_tarih[2], kur_tarih[1]));
        break;
    }
    case KA_ALAN: kur_odak = arg; break;
    case KA_MOD: kur_mod = arg; kur_hata[0] = 0; kur_odak = arg < 2 && !KUR_GECICI ? EA_EPOSTA : -1; break;
    case KA_KAYIT: cfg.kayit = !cfg.kayit; break;
    }
    if (act <= KA_OTO) settings_changed();
    kur_goster();
}

/* ---- cizim ---- */
static void kur_alan(int x, int y, int w, const CH *etiket, int e) {
    text(FT(F_R13), x, y, etiket, T.text2);
    rrect(x, y + 20, w, 32, 8, T.field);
    if (kur_odak == e) rline(x - 2, y + 18, w + 4, 36, 10, 2, RGBA(T.accent & 0xFFFFFF, 170));
    else rline(x, y + 20, w, 32, 8, 1, T.ctlb);
    ed_draw(&kur_ed[e], x + 10, y + 27, w - 20, 18, F_R13, T.text, kur_odak == e);
    hit(x, y + 20, w, 32, KA_ALAN, e);
}
static void kur_satir(int x, int y, int w, const CH *etiket) {
    text(FT(F_R13), x, y + 7, etiket, T.text);
    fill(x, y + 37, w, 1, T.sep);
}
static void kur_basamak(int rx, int y, int w, const CH *d, int act, int arg) { /* − deger + ; rx: sag kenar */
    button(rx - w, y + 3, 28, 26, u"−", 0, act, arg);
    text_c(FT(F_M13), rx - w / 2, y + 8, d, T.text);
    button(rx - 28, y + 3, 28, 26, u"+", 0, act, arg + 1);
}
static void kur_ciz(void) {
    static const CH *BASLIK[] = {u"Dilinizi seçin", u"Klavye, tarih ve saat", u"Bu bilgisayarı kim kullanacak?", u"TALA Hesabı", u"Her şey hazır"};
    const int w = 620, h = 520, X = (W - w) / 2, Y = imax((H - h) / 2, 8), x = X + 50, iw = w - 100;
    CH v[128];
    for (u64 i = 0; i < (u64)W * H; i++) lock_px[i] = scale_pm(blur_wall[i], 200) | 0xFF000000u;
    rrect(X - 1, Y + 6, w + 2, h + 2, 22, RGBA(0x000000, 60));
    rrect(X, Y, w, h, 20, T.bg);
    logo(34, W / 2, Y + 44, T.text);
    text_c(FT(F_B22), W / 2, Y + 74, BASLIK[kur_sayfa], T.text);
    int y = Y + 122;
    switch (kur_sayfa) {
    case KS_DIL:
        for (int i = 0; i < NDIL; i++) {
            int bx = x + i % 3 * (iw / 3), by = y + i / 3 * 42, secili = cfg.dil == i;
            rrect(bx + 3, by, iw / 3 - 6, 36, 9, secili ? T.accent : hov(bx + 3, by, iw / 3 - 6, 36) ? T.hover : T.card);
            const CH *ad = dil_bul(&dil_ad, dil_ozet(DILLER[i].ad));
            if (!ad) ad = DILLER[i].ad;
            textn(FT(F_R13), bx + iw / 6 - textwn(FT(F_R13), ad, 99) / 2, by + 10, ad, 99, secili ? RGB(0xFFFFFF) : T.text);
            hit(bx + 3, by, iw / 3 - 6, 36, KA_DIL, i);
        }
        break;
    case KS_BOLGE: {
        static const CH *KL[] = {u"Türkçe Q", u"US", u"Türkçe F"};
        kur_satir(x, y, iw, u"Klavye");
        segmented(x + iw - 270, y + 4, 270, 28, KL, 3, cfg.kb, 30, KA_KLAVYE);
        y += 42;
        kur_satir(x, y, iw, u"Saat dilimi");
        fmt(v, 64, u"UTC%s%d", cfg.tz < 0 ? u"−" : u"+", iabs(cfg.tz));
        kur_basamak(x + iw, y + 1, 150, v, KA_TZ, 0);
        y += 42;
        kur_satir(x, y, iw, u"24 saat biçimi");
        toggle(x + iw - 40, y + 6, cfg.h24, 90, KA_H24, 0);
        y += 42;
        if (KUR_HESAP) {
            kur_satir(x, y, iw, u"Tarih ve saat internetten ayarlansın");
            toggle(x + iw - 40, y + 6, cfg.saat_oto, 91, KA_OTO, 0);
            y += 42;
        }
        if (!KUR_HESAP || cfg.saat_oto) {
            CH t[24];
            kur_satir(x, y, iw, u"Şu an");
            clock_text(t, 24, now_t, 0);
            fmt(v, 128, u"%d %s %d, %s", now_t.day, AY(now_t.month - 1), now_t.year, t);
            text_r(FT(F_R13), x + iw, y + 7, v, T.text2);
        } else {
            kur_satir(x, y, iw, u"Tarih");
            fmt(v, 16, u"%d", kur_tarih[2]);
            kur_basamak(x + iw, y + 1, 124, v, KA_TARIH, 4);
            kur_basamak(x + iw - 132, y + 1, 150, AY(kur_tarih[1] - 1), KA_TARIH, 2);
            fmt(v, 16, u"%d", kur_tarih[0]);
            kur_basamak(x + iw - 290, y + 1, 104, v, KA_TARIH, 0);
            y += 42;
            kur_satir(x, y, iw, u"Saat ve dakika");
            fmt(v, 16, u"%02d", kur_tarih[4]);
            kur_basamak(x + iw, y + 1, 124, v, KA_TARIH, 8);
            fmt(v, 16, u"%02d", kur_tarih[3]);
            kur_basamak(x + iw - 132, y + 1, 124, v, KA_TARIH, 6);
        }
        break;
    }
    case KS_KULLANICI:
        kur_alan(x, y, iw, u"Adınız", EA_AD);
        kur_alan(x, y + 68, iw / 2 - 8, u"Parola (isteğe bağlı)", EA_PAROLA);
        kur_alan(x + iw / 2 + 8, y + 68, iw / 2 - 8, u"Parola yeniden", EA_PAROLA2);
        wrap_text(FT(F_R11), u"Bu parola bilgisayarın kilidini açar ve yalnızca bu bilgisayarda, özeti alınarak saklanır. TALA Hesabı parolanızdan ayrıdır.",
                  iw, x, y + 140, 16, T.text2, 1, 0);
        break;
    case KS_HESAP: {
        static const CH *MD[] = {u"Giriş Yap", u"Hesap Oluştur", u"Şimdi Değil"};
        segmented(x, y, iw, 30, MD, 3, kur_mod, 31, KA_MOD);
        if (kur_mod < 2 && KUR_GECICI) wrap_text(FT(F_R13), u"Dosyalarınız bir diske kaydedilip bilgisayar yeniden başlayınca hesap ekranı kendiliğinden açılır.", iw, x, y + 54, 19, T.text2, 1, 0);
        else if (kur_mod < 2) {
            kur_alan(x, y + 46, iw, u"E-posta", EA_EPOSTA);
            kur_alan(x, y + 112, iw, u"TALA Hesabı parolası (en az 8 karakter)", EA_HPAROLA);
        } else wrap_text(FT(F_R13), u"Giriş yaparsanız dil ve görünüm gibi tercihleriniz hesabınıza kaydedilir; dosyalarınız eşitlenmez.", iw, x, y + 62 + 19 * wrap_text(FT(F_R13), u"Hesap isteğe bağlıdır; TALA-OS hesap olmadan da eksiksiz çalışır. Daha sonra Sistem Ayarları'ndan giriş yapabilirsiniz.",
                         iw, x, y + 54, 19, T.text2, 1, 0), 19, T.text2, 1, 0);
        int ky = y + 188;
        kur_satir(x, ky, iw, u"Bu bilgisayarı TALA'ya kaydet");
        toggle(x + iw - 40, ky + 6, cfg.kayit, 92, KA_KAYIT, 0);
        int ns = wrap_text(FT(F_R11), u"Bilgisayara bir numara verilir. Sunucumuzda yalnızca numara, kurulum tarihi, sürüm, işlemci türü ve dil şifrelenmiş olarak saklanır; giriş yaparsanız numara hesabınıza bağlanır.",
                  iw, x, ky + 44, 16, T.text2, 1, 0);
        if (kur_mod < 2 && !kur_hata[0] && !kur_mesgul)
            wrap_text(FT(F_R11), u"Giriş yaparsanız dil ve görünüm gibi tercihleriniz hesabınıza kaydedilir; dosyalarınız eşitlenmez.", iw, x, ky + 48 + ns * 16, 16, T.text2, 1, 0);
        break;
    }
    case KS_BITTI:
        fmt(v, 128, u"Hoş geldiniz, %s", cfg.user);
        text_c(FT(F_S15), W / 2, y + 16, v, T.text);
#ifdef TALA_LINUX
        if (makine_kayitli[0]) text_c(FT(F_R13), W / 2, y + 66, u"Bu bilgisayar TALA'ya kayıtlı.", T.text2);
        else if (cfg.kayit)
            wrap_text(FT(F_R13), k_saklama() ? u"Bilgisayar numarası şimdi alınamadı; internet olunca kendiliğinden alınacak." :
                      u"Şu anda geçici oturumdasınız. Dosyalarınız bir diske kaydedilince bilgisayara numara verilir.", iw - 60, W / 2, y + 66, 19, T.text2, 1, 1);
        if (hesap_eposta[0]) text_c(FT(F_R13), W / 2, y + 130, hesap_eposta, T.text2);
#endif
        wrap_text(FT(F_R13), u"Bu seçimlerin hepsini Sistem Ayarları'ndan değiştirebilirsiniz.", iw - 60, W / 2, y + 180, 19, T.text2, 1, 1);
        break;
    }
    int ay = Y + h - 92;
    if (kur_mesgul) text_c(FT(F_R13), W / 2, ay, u"Sunucuya bağlanılıyor…", T.text2);
    else if (kur_hata[0]) text_c(FT(F_R13), W / 2, ay, kur_hata, RGB(0xFF3B30));
    int by = Y + h - 58, son = kur_sayfa == KS_BITTI;
    if (kur_sayfa || kur_tek) button(x, by, 130, 34, kur_tek ? u"Vazgeç" : u"Geri", 0, KA_GERI, 0);
    button(X + w - 50 - 150, by, 150, 34, son ? u"Başla" : kur_sayfa == KS_HESAP && kur_mod < 2 && !KUR_GECICI ? (kur_mod ? u"Hesap Oluştur" : u"Giriş Yap") : u"Devam", 1, KA_DEVAM, 0);
    int ns = KUR_HESAP ? 5 : 4, s = son ? ns - 1 : kur_sayfa;
    for (int i = 0; i < ns && !kur_tek; i++) circle(W / 2 - (ns - 1) * 8 + i * 16.0f, by + 17.0f, 3.5f, i == s ? T.accent : T.text3);
}
static void kur_render(void) { /* render_lock'un yerine */
    Surf s = surf(lock_px, W, H), *old = G;
    G = &s;
    kur_ui.h = kur_h;
    kur_ui.cap = 64;
    kur_ui.n = kur_ui.ntext = kur_ui.animating = kur_ui.has_caret = 0;
    kur_ui.mx = mouse_x;
    kur_ui.my = mouse_y;
    U = &kur_ui;
    kur_ciz();
    kur_ust = hit_find(&kur_ui, mouse_x, mouse_y);
    U = NULL;
    G = old;
}
static void kur_tikla(void) {
    int i = hit_find(&kur_ui, mouse_x, mouse_y);
    if (i < 0) return;
    Hit h = kur_ui.h[i];
    kur_eylem(h.act, h.arg);
    if (h.act == KA_ALAN) { Editor *e = &kur_ed[h.arg]; e->cur = e->anc = ed_index_at(e, mouse_x, mouse_y); }
}
static void kur_fare(void) { if (hit_find(&kur_ui, mouse_x, mouse_y) != kur_ust) kur_goster(); }
static void kur_tus(const Key *k) {
    static const int SIRA[5][4] = {{-1}, {-1}, {EA_AD, EA_PAROLA, EA_PAROLA2, -1}, {EA_EPOSTA, EA_HPAROLA, -1}, {-1}};
    if (k->ch == 13) { kur_devam(); return; }
    if (k->ch == 9) { /* Tab: sonraki alan */
        const int *s = SIRA[kur_sayfa];
        int i = 0, n = 0;
        while (s[n] >= 0) { if (s[n] == kur_odak) i = n; n++; }
        if (n && !(kur_sayfa == KS_HESAP && (kur_mod == 2 || KUR_GECICI))) kur_odak = s[(i + (k->shift ? n - 1 : 1)) % n];
    } else if (kur_sayfa == KS_DIL && k->scan >= 1 && k->scan <= 4) {
        static const int D[] = {0, -3, 3, 1, -1};
        dil_sec(iclamp(cfg.dil + D[k->scan], 0, NDIL - 1));
        settings_changed();
    } else if (k->scan == 0x17) { if (kur_tek) kur_geri(); }
    else if (kur_odak >= 0 && !kur_mesgul) ed_key(&kur_ed[kur_odak], k->scan, k->ch, k->raw, k->shift, k->alt, k->cmd);
    kur_goster();
}
