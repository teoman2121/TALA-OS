/* Gorev Yoneticisi: uygulamalar, surecler ve basarim. Hafif kipte bunun yerine activity_draw calisir. */
#define GY_MAX 700
#define GY_GECMIS 90
enum { GS_AD, GS_CPU, GS_BEL, GS_SERIT, GS_PID, GS_SAHIP, GS_SAYI };
typedef struct {
    int no;             /* surec numarasi; uygulamalarda -(uygulama + 1) */
    int app;            /* simgesi; -1: sistem sureci */
    int pid, sahip, serit, adet;
    float cpu;          /* yuzde; bir cekirdegin tamami 100 */
    u64 bellek;
    CH ad[64];
} GSatir;
static struct {
    KSurec ham[GY_MAX], once[GY_MAX];
    int n, nonce;
    float cpu[GY_MAX];
    KOlcum o;
    u64 t;
    int dolu;           /* gecmiste kac olcum var */
    float islemci[GY_GECMIS], bellek[GY_GECMIS], al[GY_GECMIS], ver[GY_GECMIS], oku[GY_GECMIS], yaz[GY_GECMIS], cek[64];
    GSatir s[GY_MAX];
    int ns;
} gy;
typedef struct { int sekme, sirala, ters, secili, scroll, max; CH q[40]; Editor ara; int arama; } Gorev;
static const CH *const GY_SEKME[] = {u"Uygulamalar", u"Süreçler", u"Başarım"};

static void gy_it(float *g, float v) { memmove(g, g + 1, sizeof(float) * (GY_GECMIS - 1)); g[GY_GECMIS - 1] = v; }
static void gy_olc(u64 t) {
    KOlcum y;
    float sn = gy.t ? (float)(t - gy.t) / 1e6f : 0;
    if (gy.t && sn < 0.9f) return;
    memcpy(gy.once, gy.ham, sizeof gy.ham);
    gy.nonce = gy.n;
    gy.n = k_surecler(gy.ham, GY_MAX);
    k_olc(&y);
    for (int i = 0, j = 0; i < gy.n; i++) { /* iki liste de numara sirasinda sayilir: ayni yerden aramaya devam */
        gy.cpu[i] = 0;
        for (int k = 0; k < gy.nonce; k++, j++) {
            if (j >= gy.nonce) j = 0;
            if (gy.once[j].pid != gy.ham[i].pid) continue;
            if (sn > 0 && gy.ham[i].cpu > gy.once[j].cpu) gy.cpu[i] = (float)(gy.ham[i].cpu - gy.once[j].cpu) / 1e4f / sn;
            j++;
            break;
        }
    }
    if (sn > 0 && y.top > gy.o.top) {
        gy_it(gy.islemci, 1.0f - (float)(y.bos - gy.o.bos) / (float)(y.top - gy.o.top));
        gy_it(gy.bellek, y.bel_top ? 1.0f - (float)y.bel_bos / (float)y.bel_top : 0);
        gy_it(gy.al, (float)(y.ag_al - gy.o.ag_al) / sn);
        gy_it(gy.ver, (float)(y.ag_ver - gy.o.ag_ver) / sn);
        gy_it(gy.oku, (float)(y.disk_oku - gy.o.disk_oku) / sn);
        gy_it(gy.yaz, (float)(y.disk_yaz - gy.o.disk_yaz) / sn);
        for (int i = 0; i < y.ncek && i < 64; i++)
            gy.cek[i] = y.cek[i][0] > gy.o.cek[i][0] ? fclamp(1.0f - (float)(y.cek[i][1] - gy.o.cek[i][1]) / (float)(y.cek[i][0] - gy.o.cek[i][0]), 0, 1) : 0;
        gy.dolu = imin(gy.dolu + 1, GY_GECMIS);
    }
    gy.o = y;
    gy.t = t;
}

/* ---- satirlar ---- */
static int gy_ayni(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }
static void gy_ad(CH *out, const KSurec *s) { /* bilinen sureclerin anlasilir adi */
    static const struct { const char *ad; const CH *tr; } AD[] = {
        {"Isolated Web Co", u"Web sayfası (Tarayıcı)"}, {"Web Content", u"Web sayfası (Tarayıcı)"}, {"WebExtensions", u"Eklentiler (Tarayıcı)"},
        {"Privileged Cont", u"Yeni sekme (Tarayıcı)"}, {"Socket Process", u"Ağ (Tarayıcı)"}, {"RDD Process", u"Ses ve video (Tarayıcı)"},
        {"Utility Process", u"Yardımcı (Tarayıcı)"}, {"forkserver", u"Başlatıcı (Tarayıcı)"}, {"tala", u"TALA masaüstü"}, {"tala-v3", u"TALA masaüstü"},
        {"Xwayland", u"Xwayland (X11 uygulamaları)"}, {"systemd", u"systemd (sistem yöneticisi)"}};
    for (u64 i = 0; i < sizeof AD / sizeof *AD; i++)
        if (gy_ayni(s->ad, AD[i].ad)) { scpy(out, AD[i].tr, 64); return; }
    u8_ch(out, s->ad, 64);
}
static int gy_once(const Gorev *g, const GSatir *a, const GSatir *b) { /* a listede b'den once mi */
    int k = 0;
    switch (g->sirala) {
    case GS_CPU: k = a->cpu < b->cpu ? 1 : a->cpu > b->cpu ? -1 : 0; break;
    case GS_BEL: k = a->bellek < b->bellek ? 1 : a->bellek > b->bellek ? -1 : 0; break;
    case GS_SERIT: k = b->serit - a->serit; break;
    case GS_PID: k = a->pid - b->pid; break;
    case GS_SAHIP: k = a->sahip - b->sahip; break;
    default: k = sicmp(a->ad, b->ad);
    }
    if (g->ters) k = -k;
    return k ? k < 0 : a->no < b->no;
}
static GSatir *gy_uyg_satiri(int app) {
    for (int i = 0; i < gy.ns; i++) if (gy.s[i].app == app) return &gy.s[i];
    if (gy.ns >= GY_MAX) return NULL;
    GSatir *r = &gy.s[gy.ns++];
    memset(r, 0, sizeof *r);
    r->app = app;
    r->no = -(app + 1);
    scpy(r->ad, APPS[app].name, 64);
    return r;
}
static void gy_sirala(const Gorev *g) {
    gy.ns = 0;
    if (!g->sekme) { /* uygulama basina toplam */
        for (int z = 0; z < nz; z++) { /* TALA'nin kendi uygulamalari masaustu surecinin icindedir: pencerelerinin bellegi yazilir */
            Win *o = &wins[zo[z]];
            GSatir *r = o->used && APPS[o->app].name ? gy_uyg_satiri(o->app) : NULL;
            if (r) { r->adet++; if (!o->dis) r->bellek += (u64)o->cap * 4; }
        }
        for (int i = 0; i < gy.n; i++) {
            int u = gy.ham[i].uyg;
            GSatir *r = u >= 0 && u < napp && APPS[u].name ? gy_uyg_satiri(u) : NULL;
            if (!r) continue;
            r->cpu += gy.cpu[i];
            r->bellek += gy.ham[i].bellek;
            r->serit += gy.ham[i].serit;
            if (!r->pid) r->pid = gy.ham[i].pid;
        }
    } else for (int i = 0; i < gy.n; i++) {
        const KSurec *k = &gy.ham[i];
        GSatir *r = &gy.s[gy.ns++];
        memset(r, 0, sizeof *r);
        r->no = r->pid = k->pid;
        r->app = k->uyg >= 0 && k->uyg < napp && APPS[k->uyg].name ? k->uyg : -1;
        r->sahip = k->sahip;
        r->serit = k->serit;
        r->cpu = gy.cpu[i];
        r->bellek = k->bellek;
        gy_ad(r->ad, k);
    }
    if (g->q[0]) {
        int n = 0;
        for (int i = 0; i < gy.ns; i++) {
            CH no[16];
            fmt(no, 16, u"%d", gy.s[i].pid);
            if (scontains(gy.s[i].ad, g->q) || seq(no, g->q)) gy.s[n++] = gy.s[i];
        }
        gy.ns = n;
    }
    for (int ara = gy.ns / 2; ara > 0; ara /= 2)
        for (int i = ara; i < gy.ns; i++) {
            GSatir x = gy.s[i];
            int j = i;
            for (; j >= ara && gy_once(g, &x, &gy.s[j - ara]); j -= ara) gy.s[j] = gy.s[j - ara];
            gy.s[j] = x;
        }
}
static const GSatir *gy_secili(const Gorev *g) {
    for (int i = 0; i < gy.ns; i++) if (gy.s[i].no == g->secili) return &gy.s[i];
    return NULL;
}

/* ---- sonlandirma ---- */
static GSatir gy_kurban;
static int gy_zorla;
static void gy_bitir_cb(int b, const CH *t) {
    CH m[200];
    int izin = 0, oldu = 0;
    (void)t;
    if (b != 1) return;
    if (gy_kurban.no < 0) { /* uygulama: once pencereleri kapanir; zorla ise butun surecleri */
        int app = gy_kurban.app;
        for (int i = 0; i < MAXWIN; i++) {
            Win *o = &wins[i];
            if (!o->used || o->app != app) continue;
            if (!o->dis) { win_close(o); oldu = 1; }
            else if (!gy_zorla) { k_kapat(o->dis); oldu = 1; }
        }
        for (int i = 0; i < gy.n; i++)
            if (gy.ham[i].uyg == app && (gy_zorla || !oldu)) k_sonlandir(gy.ham[i].pid, gy_zorla);
    } else izin = k_sonlandir(gy_kurban.pid, gy_zorla) == 1;
    if (izin) {
        fmt(m, 200, u"“%s” sisteme ait; kapatılamaz.", gy_kurban.ad);
        alert(IC_ACTIVITY, u"İzin yok", m, u"Tamam", NULL, NULL, NULL);
    }
    gy.t -= 700000; /* liste hemen yenilensin */
    redraw_app(APP_ACTIVITY);
}
static void gy_bitir(const Gorev *g, int zorla) {
    const GSatir *r = gy_secili(g);
    CH b[120], m[260];
    if (!r) return;
    gy_kurban = *r;
    gy_zorla = zorla;
    fmt(b, 120, zorla ? u"“%s” zorla kapatılsın mı?" : u"“%s” sonlandırılsın mı?", r->ad);
    scpy(m, zorla ? u"Kaydedilmemiş değişiklikler kaybolur." : u"Uygulama kaydedilmemiş değişiklikleriniz varsa size sorabilir.", 260);
    alert(r->app >= 0 ? APPS[r->app].icon : IC_ACTIVITY, b, m, zorla ? u"Zorla Kapat" : u"Sonlandır", u"Vazgeç", NULL, gy_bitir_cb);
}

/* ---- cizim ---- */
static void gy_hiz(CH *o, int cap, float b) { CH s[32]; size_text(s, 32, (u64)b); fmt(o, cap, u"%s/sn", s); }
/* iki dizili alan grafigi; ust: dikey eksenin tepesi */
static void gy_grafik(int x, int y, int w, int h, const float *a, const float *b, float ust, u32 ca, u32 cb) {
    rrect(x, y, w, h, 8, cfg.dark ? RGB(0x151517) : RGB(0xF7F7F9));
    rline(x, y, w, h, 8, 1, cfg.dark ? RGBA(0xFFFFFF, 18) : RGBA(0x000000, 16));
    for (int i = 1; i < 4; i++) fill(x + 1, y + h * i / 4, w - 2, 1, cfg.dark ? RGBA(0xFFFFFF, 12) : RGBA(0x000000, 10));
    for (int k = 0; k < 2; k++) {
        const float *g = k ? b : a;
        u32 c = k ? cb : ca;
        int once = -1;
        if (!g) continue;
        for (int px = 2; px < w - 2; px++) {
            float p = (float)(px - 2) * (GY_GECMIS - 1) / (float)(w - 5);
            int i = imin((int)p, GY_GECMIS - 2);
            if (i < GY_GECMIS - gy.dolu) { once = -1; continue; }
            float v = fclamp((g[i] + (g[i + 1] - g[i]) * (p - (float)i)) / ust, 0, 1);
            int yy = y + h - 3 - (int)(v * (float)(h - 8));
            int ust_ = once < 0 ? yy : imin(once, yy), alt = once < 0 ? yy : imax(once, yy);
            fill(x + px, yy, 1, y + h - 2 - yy, (c & 0xFFFFFF) | (k ? 26u : 46u) << 24);
            fill(x + px, ust_ - 1, 1, alt - ust_ + 2, c);
            once = yy;
        }
    }
}
static float gy_tepe(const float *a, const float *b, float en_az) {
    float m = en_az;
    for (int i = 0; i < GY_GECMIS; i++) { if (a[i] > m) m = a[i]; if (b[i] > m) m = b[i]; }
    return m * 1.1f;
}
static void gy_basarim(int wd, int h) {
    CH s[160], a[32], b[32];
    int kw = (wd - 20 * 2 - 24) / 2, kh = (h - 52 - 20 * 2 - 24) / 2, son = GY_GECMIS - 1;
    for (int k = 0; k < 4; k++) {
        static const CH *const AD[] = {u"İşlemci", u"Bellek", u"Ağ", u"Disk"};
        int x = 20 + (k & 1) * (kw + 24), y = 52 + 20 + (k >> 1) * (kh + 24), gh = kh - 66;
        text(FT(F_S14), x, y, AD[k], T.text);
        if (k == 0) {
            char ad[80];
            CH islemci[80];
            k_islemci(ad, 80);
            u8_ch(islemci, ad, 80);
            fmt(s, 160, u"%%%d", (int)(gy.islemci[son] * 100 + 0.5f));
            text_r(FT(F_S14), x + kw, y, s, RGB(0x0A84FF));
            int cw = gy.o.ncek > 1 ? imin(kw / 3, gy.o.ncek * 14) : 0;
            gy_grafik(x, y + 24, kw - (cw ? cw + 10 : 0), gh, gy.islemci, NULL, 1, RGB(0x0A84FF), 0);
            for (int i = 0; i < gy.o.ncek && cw; i++) { /* cekirdek basina sutun */
                int bw = imax(cw / gy.o.ncek - 3, 2), bx = x + kw - cw + i * cw / gy.o.ncek, bh = (int)(gy.cek[i] * (float)gh);
                rrect(bx, y + 24, bw, gh, 3, cfg.dark ? RGB(0x1D1D20) : RGB(0xEEEEF2));
                if (bh > 1) rrect(bx, y + 24 + gh - bh, bw, bh, imin(3, bh / 2), RGB(0x0A84FF));
            }
            int ser = 0;
            for (int i = 0; i < gy.n; i++) ser += gy.ham[i].serit;
            fmt(s, 160, u"%s · %d çekirdek", islemci, gy.o.ncek);
            text_fit(FT(F_R11), x, y + gh + 32, kw, s, T.text2);
            u64 up = (now_us() - boot_us) / 60000000;
            fmt(s, 160, u"%d süreç · %d iş parçacığı · açık kalma %u sa %u dk", gy.n, ser, up / 60, up % 60);
            text_fit(FT(F_R11), x, y + gh + 48, kw, s, T.text3);
        } else if (k == 1) {
            u64 dolu = gy.o.bel_top - gy.o.bel_bos;
            fmt(s, 160, u"%%%d", (int)(gy.bellek[son] * 100 + 0.5f));
            text_r(FT(F_S14), x + kw, y, s, RGB(0xAF52DE));
            gy_grafik(x, y + 24, kw, gh, gy.bellek, NULL, 1, RGB(0xAF52DE), 0);
            size_text(a, 32, dolu);
            size_text(b, 32, gy.o.bel_top);
            fmt(s, 160, u"%s / %s kullanılıyor", a, b);
            text_fit(FT(F_R11), x, y + gh + 32, kw, s, T.text2);
            size_text(a, 32, gy.o.bel_onbellek);
            size_text(b, 32, gy.o.takas_dolu);
            fmt(s, 160, u"Önbellek %s · sıkıştırılmış takas %s", a, b);
            text_fit(FT(F_R11), x, y + gh + 48, kw, s, T.text3);
        } else {
            const float *p = k == 2 ? gy.al : gy.oku, *q = k == 2 ? gy.ver : gy.yaz;
            float tepe = gy_tepe(p, q, k == 2 ? 100e3f : 1e6f);
            u32 c1 = k == 2 ? RGB(0x34C759) : RGB(0xFF9500), c2 = k == 2 ? RGB(0xFF9F0A) : RGB(0xFF375F);
            gy_hiz(s, 64, tepe);
            text_r(FT(F_R11), x + kw, y + 3, s, T.text3);
            gy_grafik(x, y + 24, kw, gh, p, q, tepe, c1, c2);
            gy_hiz(a, 32, p[son]);
            gy_hiz(b, 32, q[son]);
            circle((float)x + 4, (float)(y + gh + 39), 3.5f, c1);
            fmt(s, 160, k == 2 ? u"Alınan %s" : u"Okunan %s", a);
            int yw = textw(FT(F_R11), s);
            text(FT(F_R11), x + 13, y + gh + 32, s, T.text2);
            circle((float)(x + yw + 29), (float)(y + gh + 39), 3.5f, c2);
            fmt(s, 160, k == 2 ? u"Gönderilen %s" : u"Yazılan %s", b);
            text(FT(F_R11), x + yw + 38, y + gh + 32, s, T.text2);
            size_text(a, 32, k == 2 ? gy.o.ag_al : gy.o.disk_oku);
            size_text(b, 32, k == 2 ? gy.o.ag_ver : gy.o.disk_yaz);
            fmt(s, 160, k == 2 ? u"Açılıştan beri alınan %s, gönderilen %s" : u"Açılıştan beri okunan %s, yazılan %s", a, b);
            text_fit(FT(F_R11), x, y + gh + 48, kw, s, T.text3);
        }
    }
}
static int gy_sutun(const Gorev *g, int k, int wd) { /* sutunun sag kenari; 0: bu sekmede yok */
    static const int SAG[GS_SAYI] = {0, 330, 240, 166, 96, 20};
    if (!g->sekme && (k == GS_PID || k == GS_SAHIP)) return 0;
    return k == GS_AD ? 46 : wd - SAG[k] + (g->sekme ? 0 : 146);
}
static void gorev_open(Win *w, const CH *arg) {
    if (!w->st) {
        Gorev *g = w->st = xalloc(sizeof(Gorev));
        ed_init(&g->ara, g->q, 40, 0);
        g->sirala = GS_CPU;
    }
    if (arg) ((Gorev *)w->st)->sekme = iclamp(atoi_(arg), 0, 2);
    gy_olc(now_us());
}
static void gorev_draw(Win *w, int wd, int h) {
    Gorev *g = w->st;
    CH s[120], a[32], b[32];
    int alt = h - 52, ust = 80;
    titlebar(w, u"", 52);
    segmented(wd / 2 - 165, 12, 330, 28, GY_SEKME, 3, g->sekme, 21, 10);
    if (g->sekme == 2) { gy_basarim(wd, h); return; }
    rrect(wd - 186, 12, 170, 28, 7, cfg.dark ? RGBA(0xFFFFFF, 22) : RGBA(0x000000, 14));
    sym("search", 13, wd - 172, 26, T.text2);
    hit(wd - 186, 12, 170, 28, 15, 0);
    if (g->q[0] || g->arama) ed_draw(&g->ara, wd - 158, 18, 136, 18, F_R13, T.text, g->arama && win_active() == w);
    else text(FT(F_R13), wd - 158, 18, u"Ara", T.text2);

    gy_sirala(g);
    static const CH *const BASLIK[] = {u"Ad", u"% İşlemci", u"Bellek", u"İş Parç.", u"No", u"Sahip"};
    for (int k = 0; k < GS_SAYI; k++) {
        int x = gy_sutun(g, k, wd), sec = g->sirala == k;
        if (!x) continue;
        const Font *f = FT(F_M11);
        int tw = textw(f, BASLIK[k]), bx = k ? x - tw : x;
        text(f, bx, 60, BASLIK[k], sec ? T.text : T.text2);
        if (sec) sym(g->ters ? "up" : "down", 8, k ? bx - 9 : bx + tw + 9, 67, T.text2);
        hit(k ? x - 68 : 20, 53, k ? 72 : 260, 26, 11, k);
    }
    fill(0, ust - 1, wd, 1, T.sep);
    Rect alan = rect_(0, ust, wd, alt - ust), eski = clip_push(alan);
    int sh = 26, ilk = U->n, y = ust + 4 - g->scroll;
    for (int i = 0; i < gy.ns; i++, y += sh) {
        const GSatir *r = &gy.s[i];
        if (y + sh < ust || y > alt) continue;
        int sec = r->no == g->secili;
        u32 c = sec ? RGB(0xFFFFFF) : T.text, c2 = sec ? RGB(0xFFFFFF) : T.text2;
        if (sec) rrect(10, y, wd - 20, sh, 6, T.accent);
        else if (i & 1) rrect(10, y, wd - 20, sh, 6, T.stripe);
        icon(r->app >= 0 ? APPS[r->app].icon : IC_EXEC, 20, y + 4, 18, 255);
        text_fit(FT(F_R13), 46, y + 5, gy_sutun(g, GS_CPU, wd) - 46 - 70, r->ad, c);
        int v = (int)(r->cpu * 10 + 0.5f);
        fmt(s, 32, u"%d,%d", v / 10, v % 10);
        text_r(FT(F_R13), gy_sutun(g, GS_CPU, wd), y + 5, r->app >= 0 && !r->pid && !g->sekme ? u"–" : s, c);
        size_text(a, 32, r->bellek);
        text_r(FT(F_R13), gy_sutun(g, GS_BEL, wd), y + 5, a, c);
        fmt(s, 32, u"%d", r->serit);
        text_r(FT(F_R13), gy_sutun(g, GS_SERIT, wd), y + 5, r->serit ? s : u"–", c2);
        if (g->sekme) {
            fmt(s, 32, u"%d", r->pid);
            text_r(FT(F_R13), gy_sutun(g, GS_PID, wd), y + 5, s, c2);
            text_r(FT(F_R13), gy_sutun(g, GS_SAHIP, wd), y + 5, r->sahip == 1000 ? u"siz" : r->sahip ? u"hizmet" : u"sistem", c2);
        }
        hit(10, y, wd - 20, sh, 12, r->no);
    }
    if (!gy.ns) text_c(FT(F_R13), wd / 2, ust + 50, g->q[0] ? u"Sonuç bulunamadı" : u"Açık uygulama yok", T.text3);
    g->max = imax(gy.ns * sh + 8 - (alt - ust), 0);
    g->scroll = iclamp(g->scroll, 0, g->max);
    for (int i = ilk; i < U->n; i++) U->h[i].r = rinter(U->h[i].r, alan);
    clip_pop(eski);
    if (g->max > 0) {
        int gh = alt - ust, th = imax(gh * gh / (gh + g->max), 30), ty = ust + (gh - th) * g->scroll / g->max;
        rrect(wd - 8, ty + 2, 5, th - 4, 2, RGBA(T.text & 0xFFFFFF, 80));
    }

    /* alt cubuk: ozet ve dugmeler */
    fill(0, alt, wd, h - alt, T.toolbar);
    fill(0, alt, wd, 1, T.sep);
    size_text(a, 32, gy.o.bel_top - gy.o.bel_bos);
    size_text(b, 32, gy.o.bel_top);
    fmt(s, 120, u"İşlemci %%%d   ·   Bellek %s / %s   ·   %d süreç", (int)(gy.islemci[GY_GECMIS - 1] * 100 + 0.5f), a, b, gy.n);
    text_fit(FT(F_R13), 20, alt + 18, wd - 270, s, T.text2);
    int var = gy_secili(g) != NULL;
    button(wd - 230, alt + 12, 100, 28, u"Sonlandır", 0, var ? 13 : 0, 0);
    button(wd - 120, alt + 12, 104, 28, u"Zorla Kapat", 0, var ? 14 : 0, 0);
    if (!var) rrect(wd - 232, alt + 10, 218, 34, 7, RGBA(T.toolbar & 0xFFFFFF, 150));
}
static void gorev_click(Win *w, int act, int arg, int x, int y, int btn, int clicks) {
    Gorev *g = w->st;
    (void)x; (void)y; (void)btn; (void)clicks;
    if (act != 15) g->arama = 0;
    switch (act) {
    case 10: g->sekme = arg; g->scroll = 0; g->secili = 0; break;
    case 11: g->ters = g->sirala == arg ? !g->ters : 0; g->sirala = arg; break;
    case 12: g->secili = arg; break;
    case 13: gy_bitir(g, 0); break;
    case 14: gy_bitir(g, 1); break;
    case 15: g->arama = 1; break;
    }
    w->redraw = 1;
}
static int gorev_key(Win *w, const Key *k) {
    Gorev *g = w->st;
    if (k->scan == 1 || k->scan == 2) { /* secimi tasi */
        int i = 0;
        while (i < gy.ns && gy.s[i].no != g->secili) i++;
        i = i == gy.ns ? 0 : iclamp(i + (k->scan == 2 ? 1 : -1), 0, gy.ns - 1);
        if (gy.ns) g->secili = gy.s[i].no;
        int gor = w->f.h - 52 - 80 - 8;
        if (i * 26 < g->scroll) g->scroll = i * 26;
        if ((i + 1) * 26 > g->scroll + gor) g->scroll = (i + 1) * 26 - gor;
    } else if (k->scan == 8 && !g->arama) gy_bitir(g, k->shift);
    else if (k->cmd && fold(k->raw) == u'f') g->arama = 1;
    else if (k->cmd && k->raw >= u'1' && k->raw <= u'3') { g->sekme = k->raw - u'1'; g->scroll = 0; }
    else if (k->scan == 0x17) { ed_set(&g->ara, u""); g->arama = 0; }
    else if (g->sekme < 2 && (g->arama || (k->ch > 32 && !k->cmd))) {
        g->arama = 1;
        if (!ed_key(&g->ara, k->scan, k->ch, k->raw, k->shift, k->alt, k->cmd)) return 0;
        g->scroll = 0;
    } else return 0;
    w->redraw = 1;
    return 1;
}
static void gorev_wheel(Win *w, int px, int x, int y) {
    Gorev *g = w->st;
    (void)x; (void)y;
    g->scroll = iclamp(g->scroll + px, 0, g->max);
    w->redraw = 1;
}
static void gorev_tick(Win *w, u64 t) {
    if (w->minimized || t - gy.t < 1000000) return;
    gy_olc(t);
    w->redraw = 1;
}
