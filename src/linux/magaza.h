/* Uygulama Magazasi: secilmis AppImage uygulamalari. Katalog (magaza/uret.py) her gun yenilenir; dosyalar
 * gelistiricinin kendi yayin sayfasindan indirilir ve yayinlanan SHA-256 ozetiyle dogrulanir. */
#define MG_MAX 96
enum { MS_ID, MS_AD, MS_GEL, MS_KAT, MS_KISA, MS_UZUN, MS_SURUM, MS_TARIH, MS_BOY, MS_OZET, MS_ADRES, MS_IKON, MS_SITE, MS_LIS, MS_SAYI };
static const CH MG_KATALOG[] = u"\\TALA\\Onbellek\\katalog.tsv", MG_YEREL[] = u"\\TALA\\SYS\\katalog.tsv", MG_KAYIT[] = u"\\TALA\\magaza.txt",
                MG_IKON[] = u"\\TALA\\Onbellek\\magaza";
enum { NO_KATALOG = 3000, NO_IKON = 3001, NO_KUR = 3100 };
static struct {
    CH *metin;                       /* katalogun tamami; alanlar bunun icini gosterir */
    const CH *a[MG_MAX][MS_SAYI];
    int n;
    u32 *ikon[MG_MAX];               /* 128, 64, 32, 18 piksel */
    CH kurulu[MG_MAX][24];           /* kurulu surum; bos: kurulu degil */
    int iniyor[MG_MAX];              /* indirme: binde kac; -1 degil */
    CH tarih[16];
    int katalog_istendi, ikon_istendi, hata;
    u64 yoklama;
} mg;
typedef struct { int bolum, secili, scroll, max; CH q[48]; Editor ara; int arama; } Magaza;
static const struct { const char *s; const CH *ad; } MG_BOLUM[] = {
    {"star", u"Keşfet"}, {"doctext", u"Çalışma"}, {"brush", u"Grafik"}, {"wave", u"Müzik ve Video"}, {"globe", u"İnternet"},
    {"cpu", u"Geliştirme"}, {"game", u"Oyun"}, {"gear", u"Araçlar"}, {"checkfill", u"Yüklü"}};
#define MG_NBOLUM ((int)(sizeof MG_BOLUM / sizeof *MG_BOLUM))

static u64 mg_boy(int i) {
    u64 v = 0;
    for (const CH *p = mg.a[i][MS_BOY]; *p >= u'0' && *p <= u'9'; p++) v = v * 10 + (u64)(*p - u'0');
    return v;
}
/* kurulan dosyanin adi: "MuseScore Studio.AppImage" */
static void mg_dosya(int i, CH *out, int cap) {
    CH ad[80];
    scpy(ad, mg.a[i][MS_AD], 60);
    fs_clean_name(ad);
    scat(ad, u".AppImage", 80);
    path_join(out, cap, UYG_DIR, ad);
}
/* kayit: "id|surum" satirlari; dosyasi silinmis olan kurulu sayilmaz */
static void mg_kayit_oku(void) {
    static u8 b[8000];
    static CH t[8001];
    int n = fs_read(MG_KAYIT, b, sizeof b), len = n > 0 ? utf8to16(b, n, t, 8001) : 0;
    for (int i = 0; i < mg.n; i++) {
        CH yol[260];
        int s = 0;
        mg.kurulu[i][0] = 0;
        mg_dosya(i, yol, 260);
        if (!fs_exists(yol)) continue;
        scpy(mg.kurulu[i], u"?", 24);
        for (int k = 0; k <= len; k++) {
            if (k < len && t[k] != u'\n') continue;
            int id = slen(mg.a[i][MS_ID]);
            if (k - s > id && !memcmp(t + s, mg.a[i][MS_ID], (u64)id * 2) && t[s + id] == u'|') {
                int m = 0;
                for (int q = s + id + 1; q < k && m < 23; q++) mg.kurulu[i][m++] = t[q];
                mg.kurulu[i][m] = 0;
            }
            s = k + 1;
        }
    }
}
static void mg_kayit_yaz(void) {
    static CH t[8000];
    static u8 b[16000];
    CH s[80];
    t[0] = 0;
    for (int i = 0; i < mg.n; i++)
        if (mg.kurulu[i][0] && mg.kurulu[i][0] != u'?') { fmt(s, 80, u"%s|%s\n", mg.a[i][MS_ID], mg.kurulu[i]); scat(t, s, 8000); }
    fs_write(MG_KAYIT, b, utf16to8(t, slen(t), b, sizeof b));
}
static void mg_ikon_oku(void) {
    for (int i = 0; i < mg.n; i++) {
        CH yol[260], ad[64];
        u64 sz = 0;
        if (mg.ikon[i]) continue;
        fmt(ad, 64, u"%s.ikon", mg.a[i][MS_ID]);
        path_join(yol, 260, MG_IKON, ad);
        mg.ikon[i] = fs_load(yol, &sz);
        if (mg.ikon[i] && sz != (128 * 128 + 64 * 64 + 32 * 32 + 18 * 18) * 4) { xfree(mg.ikon[i]); mg.ikon[i] = NULL; }
        if (mg.ikon[i]) redraw_app(APP_STORE);
    }
}
static int mg_oku(const CH *yol) {
    u64 sz = 0;
    u8 *b = fs_load(yol, &sz);
    if (!b || sz < 40 || b[0] != '#' || sz > 400000) { xfree(b); return 0; }
    for (int i = 0; i < mg.n; i++) { xfree(mg.ikon[i]); mg.ikon[i] = NULL; }
    xfree(mg.metin);
    mg.metin = xalloc((sz + 1) * 2);
    int len = utf8to16(b, (int)sz, mg.metin, (int)sz + 1), k = 0;
    xfree(b);
    mg.n = 0;
    CH *p = mg.metin, *son = p + len;
    while (p < son && *p != u'\n') p++; /* "#TALA-MAGAZA 1 2027-01-01" */
    *p++ = 0;
    int bl = slen(mg.metin);
    scpy(mg.tarih, mg.metin + imax(bl - 10, 0), 16);
    while (p < son && mg.n < MG_MAX) {
        mg.a[mg.n][k++] = p;
        while (p < son && *p != u'\t' && *p != u'\n') p++;
        int bitti = p >= son || *p == u'\n';
        if (p < son) *p = 0;
        p++;
        if (bitti) { if (k == MS_SAYI) mg.n++; k = 0; }
        else if (k == MS_SAYI) { while (p < son && *p != u'\n') p++; p++; k = 0; mg.n++; }
    }
    for (int i = 0; i < MG_MAX; i++) mg.iniyor[i] = -1;
    mg_kayit_oku();
    mg_ikon_oku();
    return mg.n > 0;
}
static void mg_calistir(int no, const char *is, const char *a, const char *b, const char *c) {
    const char *arg[] = {"tala-magaza", is, a, b, c, NULL};
    k_baslat(no, arg);
}
static void mg_ikon_iste(void) {
    if (mg.ikon_istendi || k_calisiyor(NO_IKON)) return;
    mg.ikon_istendi = 1;
    fs_mkdir(MG_IKON);
    mg_calistir(NO_IKON, "ikonlar", fs_yol(fs_exists(MG_KATALOG) ? MG_KATALOG : MG_YEREL), fs_yol(MG_IKON), NULL);
}
static void magaza_open(Win *w, const CH *arg) {
    (void)arg;
    if (!w->st) {
        Magaza *m = w->st = xalloc(sizeof(Magaza));
        ed_init(&m->ara, m->q, 48, 0);
        m->secili = -1;
    }
    if (!mg.n && !mg_oku(MG_KATALOG)) mg_oku(MG_YEREL);
    mg_kayit_oku();
    TIME t;
    memset(&t, 0, sizeof t);
    fs_stat(MG_KATALOG, NULL, NULL, &t);
    t = time_shift(t, cfg.tz);
    if (!mg.katalog_istendi && (t.year != now_t.year || t.month != now_t.month || t.day != now_t.day)) { /* gunde bir yenilenir */
        mg.katalog_istendi = 1;
        char m[16];
        ascii_of(m, ARCH_NAME, 16);
        mg_calistir(NO_KATALOG, "katalog", m, fs_yol(MG_KATALOG), NULL);
    } else mg_ikon_iste();
}

static int mg_yeni_surum(int i) { return mg.kurulu[i][0] && mg.kurulu[i][0] != u'?' && !seq(mg.kurulu[i], mg.a[i][MS_SURUM]); }
static void mg_kur(int i) {
    CH yol[260];
    u64 toplam, bos;
    mg_dosya(i, yol, 260);
    fs_space(&toplam, &bos);
    if (cfg.lockdown) { alert(IC_CAUTION, u"Kilitli Mod", u"Kilitli Mod açıkken uygulama yüklenmez.", u"Tamam", NULL, NULL, NULL); return; }
    if (bos < mg_boy(i) + 60000000) {
        CH m[300], a[32], b[32];
        size_text(a, 32, mg_boy(i));
        size_text(b, 32, bos);
        fmt(m, 300, u"%s için %s gerekir; diskte %s boş.%s", mg.a[i][MS_AD], a, b,
            k_saklama() ? u"" : u" Bu oturum geçici bellekte çalışıyor: Sistem Ayarları > Depolama'dan bir disk seçebilirsiniz.");
        alert(IC_STORE, u"Yeterli yer yok", m, u"Tamam", NULL, NULL, NULL);
        return;
    }
    fs_mkdir(UYG_DIR);
    char adres[1100], ozet[80], h[1100];
    scopy8(adres, ch_u8(mg.a[i][MS_ADRES]), 1100);
    scopy8(ozet, mg.a[i][MS_OZET][0] ? ch_u8(mg.a[i][MS_OZET]) : "-", 80);
    scopy8(h, fs_yol(yol), 1100);
    mg.iniyor[i] = 0;
    mg_calistir(NO_KUR + i, "kur", adres, ozet, h);
}
static int mg_sil_i;
static void mg_sil_cb(int b, const CH *t) {
    CH yol[260];
    (void)t;
    if (b != 1) return;
    mg_dosya(mg_sil_i, yol, 260);
    trash_item(yol);
    mg.kurulu[mg_sil_i][0] = 0;
    mg_kayit_yaz();
    redraw_app(APP_STORE);
}
static void mg_islem(int i) { /* AL / DURDUR / AC / GUNCELLE */
    CH yol[260];
    if (mg.iniyor[i] >= 0) { k_bitir(NO_KUR + i); return; }
    if (!mg.kurulu[i][0] || mg_yeni_surum(i)) { mg_kur(i); return; }
    mg_dosya(i, yol, 260);
    uyg_tara();
    int app = uyg_bul(path_name(yol));
    if (app >= 0) dock_launch(app);
}
/* yardimci bitti */
static void mg_bitti(int no, int kod) {
    if (no == NO_KATALOG) {
        int suren = 0;
        for (int i = 0; i < mg.n; i++) suren |= mg.iniyor[i] >= 0;
        if (!kod && !suren) mg_oku(MG_KATALOG); /* indirme sururken sira degismesin */
        else if (!mg.n) mg.hata = 1;
        mg_ikon_iste();
    } else if (no == NO_IKON) mg_ikon_oku();
    else {
        int i = no - NO_KUR;
        if (i < 0 || i >= mg.n) return;
        mg.iniyor[i] = -1;
        if (!kod) {
            CH yol[260], im[200], s[128];
            mg_dosya(i, yol, 260);
            scpy(mg.kurulu[i], mg.a[i][MS_SURUM][0] ? mg.a[i][MS_SURUM] : u"?", 24);
            mg_kayit_yaz();
            uyg_tara();
            int app = uyg_bul(path_name(yol));
            if (app >= 0) { /* magazadan bilerek yuklendi: ilk acilista yeniden sorulmaz */
                duy[app - APP_COUNT].soruldu = 1;
                onbellek_yolu(im, duy[app - APP_COUNT].anahtar, u".izin");
                fs_write(im, "1", 1);
            }
            fmt(s, 128, u"%s yüklendi.", mg.a[i][MS_AD]);
            notify(IC_STORE, u"Uygulama Mağazası", s);
        } else if (kod < 128) /* 128 + sinyal: kullanici durdurdu */
            alert(IC_STORE, mg.a[i][MS_AD], kod == 4 ? u"İndirilen dosya, geliştiricinin yayınladığı özetle eşleşmedi; güvenlik için silindi. Daha sonra yeniden deneyin."
                  : kod == 5 ? u"Disk dolduğu için indirme tamamlanamadı." : u"İndirilemedi. İnternet bağlantınızı denetleyip yeniden deneyin.", u"Tamam", NULL, NULL, NULL);
    }
    redraw_app(APP_STORE);
}

/* ---- cizim ---- */
static void mg_simge(int i, int x, int y, int s) {
    if (!mg.ikon[i]) { icon(IC_APPIMAGE, x, y, s, 255); return; }
    const u32 *p = mg.ikon[i];
    int m = s <= 32 ? 2 : s <= 64 ? 1 : 0;
    for (int k = 0; k < m; k++) p += MIPS[k] * MIPS[k];
    blit_scaled((float)x, (float)y, (float)s, (float)s, p, MIPS[m], MIPS[m], MIPS[m], 255);
}
/* AL dugmesi ya da indirme halkasi; sag kenar x'te */
static void mg_dugme(int i, int x, int y) {
    if (mg.iniyor[i] >= 0) {
        float cx = x - 17.0f, cy = y + 14.0f;
        int n = mg.iniyor[i] * 60 / 1000;
        ring(cx, cy, 12, 2.5f, cfg.dark ? RGB(0x48484A) : RGB(0xDCDCE1));
        for (int k = 0; k <= n; k++) circle(cx + fsin_(k * 0.10472f) * 10.8f, cy - fcos_(k * 0.10472f) * 10.8f, 1.3f, T.accent);
        rrect((int)cx - 3, (int)cy - 3, 7, 7, 2, T.accent);
        hit(x - 34, y - 3, 34, 34, 20, i);
        return;
    }
    int yeni = mg_yeni_surum(i), ac = mg.kurulu[i][0] && !yeni;
    const CH *s = yeni ? u"GÜNCELLE" : ac ? u"AÇ" : u"AL";
    const Font *f = FT(F_S13);
    int bw = imax(textw(f, s) + 28, 64), h = hov(x - bw, y, bw, 28);
    rrect(x - bw, y, bw, 28, 14, h ? T.accent : cfg.dark ? RGB(0x3A3A3C) : RGB(0xEBEBF0));
    text_c(f, x - bw / 2, y + (28 - lineh(f)) / 2, s, h ? RGB(0xFFFFFF) : T.accent);
    hit(x - bw, y, bw, 28, 20, i);
}
static int mg_gorunur(const Magaza *m, int i) {
    if (m->q[0]) return scontains(mg.a[i][MS_AD], m->q) || scontains(mg.a[i][MS_KISA], m->q) || scontains(mg.a[i][MS_UZUN], m->q);
    if (m->bolum == MG_NBOLUM - 1) return mg.kurulu[i][0] || mg.iniyor[i] >= 0;
    return !m->bolum || seq(mg.a[i][MS_KAT], MG_BOLUM[m->bolum].ad);
}
static void mg_ayrinti(const Magaza *m, int x, int y, int w) {
    int i = m->secili;
    CH s[64];
    mg_simge(i, x, y, 112);
    text(FT(F_B22), x + 132, y + 8, mg.a[i][MS_AD], T.text);
    text_fit(FT(F_R14), x + 132, y + 40, w - 140, mg.a[i][MS_KISA], T.text2);
    text_fit(FT(F_R13), x + 132, y + 62, w - 140, mg.a[i][MS_GEL], T.accent);
    int bx = x + 132 + (mg.iniyor[i] >= 0 ? 34 : imax(textw(FT(F_S13), mg_yeni_surum(i) ? u"GÜNCELLE" : mg.kurulu[i][0] ? u"AÇ" : u"AL") + 28, 64));
    mg_dugme(i, bx, y + 88);
    if (mg.iniyor[i] >= 0) {
        CH a[32], b[32];
        size_text(a, 32, mg_boy(i) / 1000 * (u64)mg.iniyor[i]);
        size_text(b, 32, mg_boy(i));
        fmt(s, 64, u"%s / %s", a, b);
        text(FT(F_R13), bx + 12, y + 94, s, T.text2);
    } else if (mg.kurulu[i][0]) button(bx + 12, y + 89, 84, 26, u"Kaldır", 0, 21, i);
    y += 142;
    fill(x, y, w, 1, T.sep);
    y += 16;
    y += wrap_text(FT(F_R14), mg.a[i][MS_UZUN], w, x, y, 21, T.text, 1, 0) * 21 + 18;
    static const CH *ad[] = {u"Sürüm", u"Yayın tarihi", u"Boyut", u"Lisans", u"İşlemci", u"Doğrulama"};
    CH boy[32];
    size_text(boy, 32, mg_boy(i));
    const CH *v[] = {mg.a[i][MS_SURUM], mg.a[i][MS_TARIH], mg_boy(i) ? boy : u"—", mg.a[i][MS_LIS], ARCH_NAME,
                     mg.a[i][MS_OZET][0] ? u"SHA-256 özetiyle doğrulanır" : u"Geliştirici özet yayınlamıyor"};
    rrect(x, y, w, 6 * 34, 10, T.card);
    rline(x, y, w, 6 * 34, 10, 1, cfg.dark ? RGBA(0xFFFFFF, 16) : RGBA(0x000000, 16));
    for (int k = 0; k < 6; k++) {
        if (k) fill(x + 14, y + k * 34, w - 28, 1, T.sep);
        text(FT(F_R13), x + 14, y + k * 34 + 9, ad[k], T.text);
        text_r(FT(F_R13), x + w - 14, y + k * 34 + 9, v[k], T.text2);
    }
    y += 6 * 34 + 14;
    button(x, y, 130, 28, u"Web Sitesi", 0, 22, i);
    wrap_text(FT(F_R11), u"Dosya doğrudan geliştiricinin yayın sayfasından indirilir. Linux uygulamaları dosyalarınıza erişebilir.", w - 150, x + 146, y, 15, T.text2, 1, 0);
}
static void magaza_draw(Win *w, int wd, int h) {
    Magaza *m = w->st;
    int sb = 204, x = sb + 24, cw = wd - sb - 48, ust = 52;
    CH s[128];
    fill(sb, 0, wd - sb, h, T.bg);
    Rect alan = rect_(sb + 1, ust, wd - sb - 1, h - ust), old = clip_push(alan);
    int ilk = U->n, y = ust + 6 - m->scroll;
    if (m->secili >= 0 && m->secili < mg.n) {
        mg_ayrinti(m, x, y + 8, cw);
        m->max = 0;
    } else {
        text(FT(F_B28), x, y, m->q[0] ? u"Arama Sonuçları" : MG_BOLUM[m->bolum].ad, T.text);
        y += 40;
        if (!k_saklama() && !m->q[0]) { /* disk yok: uygulamalar kapatinca silinir */
            rrect(x, y, cw, 46, 10, cfg.dark ? RGBA(0xFF9F0A, 40) : RGBA(0xFF9500, 34));
            text_fit(FT(F_R13), x + 14, y + 15, cw - 170, u"Bu oturum geçici: yüklenen uygulamalar kapatınca silinir.", T.text);
            button(x + cw - 144, y + 10, 130, 26, u"Disk Seç…", 0, 23, 0);
            y += 58;
        }
        int kol = cw >= 620 ? 2 : 1, kw = (cw - (kol - 1) * 28) / kol, n = 0;
        for (int i = 0; i < mg.n; i++) {
            if (!mg_gorunur(m, i)) continue;
            int kx = x + n % kol * (kw + 28), ky = y + n / kol * 78;
            n++;
            if (ky + 78 < ust || ky > h) continue;
            if (hov(kx - 8, ky, kw + 16, 76)) rrect(kx - 8, ky, kw + 16, 76, 12, T.hover);
            hit(kx - 8, ky, kw + 16, 76, 24, i);
            mg_simge(i, kx, ky + 10, 56);
            text_fit(FT(F_S14), kx + 70, ky + 18, kw - 170, mg.a[i][MS_AD], T.text);
            text_fit(FT(F_R13), kx + 70, ky + 39, kw - 170, mg.a[i][MS_KISA], T.text2);
            mg_dugme(i, kx + kw, ky + 24);
            fill(kx + 70, ky + 77, kw - 70, 1, T.sep);
        }
        y += (n + kol - 1) / kol * 78 + 14;
        if (!mg.n) fmt(s, 128, mg.hata || !mg.katalog_istendi ? u"Bu işlemci (%s) için katalogda uygulama yok." : u"Katalog yükleniyor… (%s)", ARCH_NAME);
        else if (!n) scpy(s, m->q[0] ? u"Sonuç bulunamadı" : u"Henüz uygulama yüklemediniz", 128);
        else fmt(s, 128, u"%d uygulama · %s · katalog %s", n, ARCH_NAME, mg.tarih);
        text_c(FT(F_R13), x + cw / 2, n ? y : y + 60, s, T.text3);
        m->max = imax(y + 30 + m->scroll - h, 0);
        m->scroll = iclamp(m->scroll, 0, m->max);
    }
    for (int i = ilk; i < U->n; i++) U->h[i].r = rinter(U->h[i].r, alan);
    clip_pop(old);
    if (m->max > 0) {
        int gh = h - ust, th = imax(gh * gh / (gh + m->max), 30), ty = ust + (gh - th) * m->scroll / m->max;
        rrect(wd - 9, ty + 2, 6, th - 4, 3, RGBA(T.text & 0xFFFFFF, 80));
    }
    if (m->secili >= 0) tool_btn(sb + 12, 12, "left", 25, 0, 1, 0);
    sidebar_bg(sb, h);
    rrect(12, 46, sb - 24, 28, 7, cfg.dark ? RGBA(0xFFFFFF, 22) : RGBA(0x000000, 16));
    sym("search", 13, 26, 60, T.text2);
    hit(12, 46, sb - 24, 28, 26, 0);
    if (m->q[0] || m->arama) ed_draw(&m->ara, 40, 52, sb - 58, 18, F_R13, T.text, m->arama && win_active() == w);
    else text(FT(F_R13), 40, 52, u"Ara", T.text2);
    for (int k = 0; k < MG_NBOLUM; k++) sidebar_row(88 + k * 31 + (k == MG_NBOLUM - 1 ? 14 : 0), sb, MG_BOLUM[k].s, MG_BOLUM[k].ad, k == m->bolum && !m->q[0], 27, k);
}
static void magaza_click(Win *w, int act, int arg, int x, int y, int btn, int clicks) {
    Magaza *m = w->st;
    (void)x; (void)y; (void)btn; (void)clicks;
    if (act != 26) m->arama = 0;
    switch (act) {
    case 20: mg_islem(arg); break;
    case 21: {
        CH s[200];
        mg_sil_i = arg;
        fmt(s, 200, u"%s Çöp Sepetine taşınır.", mg.a[arg][MS_AD]);
        alert(IC_STORE, u"Uygulama kaldırılsın mı?", s, u"Kaldır", u"Vazgeç", NULL, mg_sil_cb);
        break;
    }
    case 22: tarayici_ac(mg.a[arg][MS_SITE]); break;
    case 23: settings_show(P_STORAGE); break;
    case 24: m->secili = arg; m->scroll = 0; break;
    case 25: m->secili = -1; m->scroll = 0; break;
    case 26: m->arama = 1; m->secili = -1; break;
    case 27: m->bolum = arg; m->secili = -1; m->scroll = 0; ed_set(&m->ara, u""); break;
    }
    w->redraw = 1;
}
static int magaza_key(Win *w, const Key *k) {
    Magaza *m = w->st;
    if (k->cmd && fold(k->raw) == u'f') m->arama = 1;
    else if (k->scan == 0x17) { if (m->secili >= 0) m->secili = -1; else { ed_set(&m->ara, u""); m->arama = 0; } }
    else if (m->arama || (k->ch >= 32 && !k->cmd)) {
        m->arama = 1;
        if (!ed_key(&m->ara, k->scan, k->ch, k->raw, k->shift, k->alt, k->cmd)) return 0;
        m->secili = -1;
        m->scroll = 0;
    } else return 0;
    w->redraw = 1;
    return 1;
}
static void magaza_wheel(Win *w, int px, int x, int y) {
    Magaza *m = w->st;
    (void)x; (void)y;
    m->scroll = iclamp(m->scroll + px, 0, m->max);
    w->redraw = 1;
}
/* indirme ilerlemesi: gecici dosyanin boyu; ikonlar geldikce gosterilir. Pencere kapaliyken de surer. */
static void mg_yokla(u64 t) {
    if (t - mg.yoklama < 250000) return;
    mg.yoklama = t;
    for (int i = 0; i < mg.n; i++) {
        CH yol[260];
        u64 sz = 0;
        if (mg.iniyor[i] < 0) continue;
        mg_dosya(i, yol, 260);
        scat(yol, u".indiriliyor", 260);
        fs_stat(yol, &sz, NULL, NULL);
        int v = mg_boy(i) >= 1000 ? (int)imin((int)(sz / (mg_boy(i) / 1000)), 1000) : 0;
        if (v != mg.iniyor[i]) { mg.iniyor[i] = v; redraw_app(APP_STORE); }
    }
    static int sayac;
    if (k_calisiyor(NO_IKON) && ++sayac % 4 == 0) mg_ikon_oku();
}
