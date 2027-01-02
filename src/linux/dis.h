/* Linux uygulamalari: Wayland ve X11 pencereleri TALA pencereleri olarak yonetilir.
 * Pencerenin icerigini konak cizer; tasima, kucultme, Mission Control, Dock vb. hep TALA'nindir. */
#define DIS_BASLIK 30
#define NDUY (APP_MAX - APP_COUNT)

static Win *dis_win(int id) {
    for (int i = 0; i < MAXWIN && id; i++)
        if (wins[i].used && wins[i].dis == id) return &wins[i];
    return NULL;
}
static void u8_ch(CH *d, const char *s, int cap) { utf8to16((const u8 *)s, 1 << 30, d, cap); }
static const char *ch_u8(const CH *s) { /* donen metin sonraki dort cagriya kadar gecerli */
    static char b[4][1100];
    static int k;
    char *o = b[k = (k + 1) & 3];
    o[utf16to8(s, slen(s), (u8 *)o, 1090)] = 0;
    return o;
}

/* ================= uygulamalar: tarayici ve \Uygulamalar'daki AppImage'lar ================= */
static const CH UYG_DIR[] = u"\\Uygulamalar", UYG_ONBELLEK[] = u"\\TALA\\Onbellek", GUNLUK[] = u"\\TALA\\Onbellek\\gunluk.txt";
static const CH UYG_LISTE[] = u"\\TALA\\Onbellek\\uygulamalar.tsv"; /* tala-uyg yazar: anahtar <sekme> kimlik */
static struct { CH ad[64], dosya[96]; u32 anahtar; u32 *ikon; int soruldu, kurulu; } duy[NDUY]; /* kurulu: .desktop; dosya = kimlik */
static struct { u64 t; int pencere; } acilan[APP_MAX]; /* baslatildi, ilk penceresi bekleniyor */
enum { NO_BILGI = 1000, NO_ARAC = 2000, NO_DISKLER = 2100, NO_DISK = 2101, NO_UYG = 2200, NO_WINDOWS = 5000 }; /* k_baslat: ad/ikon cikarma ve yardimci komutlar */

static int is_appimage(const CH *ad) { return !sicmp(ext_of(ad), u"appimage"); }
/* "Krita-5.2.9-x86_64.AppImage" -> "Krita" (gercek ad .desktop dosyasindan gelene kadar) */
static void appimage_adi(const CH *dosya, CH *ad, int cap) {
    int i = 0;
    for (; dosya[i] && i < cap - 1; i++) {
        if (dosya[i] == u'.' && !sicmp(dosya + i, u".appimage")) break;
        if (i && (dosya[i] == u'-' || dosya[i] == u'_' || dosya[i] == u' ') &&
            ((dosya[i + 1] >= u'0' && dosya[i + 1] <= u'9') || !sicmp(dosya + i + 1, u"x86_64.AppImage") ||
             !sicmp(dosya + i + 1, u"aarch64.AppImage") || (fold(dosya[i + 1]) == u'v' && dosya[i + 2] >= u'0' && dosya[i + 2] <= u'9'))) break;
        ad[i] = dosya[i] == u'_' ? u' ' : dosya[i];
    }
    ad[i] = 0;
}
static u32 appimage_anahtar(const CH *ad, u64 boy) {
    u32 h = 2166136261u ^ (u32)boy ^ (u32)(boy >> 32);
    for (; *ad; ad++) h = (h ^ *ad) * 16777619u;
    return h | 1;
}
static void hex8(CH *d, u32 v) {
    for (int i = 0; i < 8; i++) d[i] = u"0123456789abcdef"[v >> (28 - 4 * i) & 15];
    d[8] = 0;
}
static void onbellek_yolu(CH *out, u32 anahtar, const CH *uzanti) {
    CH h[16];
    hex8(h, anahtar);
    scat(h, uzanti, 16);
    path_join(out, 200, UYG_ONBELLEK, h);
}
/* yardimcinin cikardigi ad ve ikon (128, 64, 32, 18 piksel, onceden carpilmis BGRA) */
static int uyg_bilgi_yukle(int i) {
    CH p[200];
    static u8 t[256];
    onbellek_yolu(p, duy[i].anahtar, u".ad");
    int n = fs_read(p, t, 250);
    if (n < 0) return 0;
    if (n > 0) {
        t[n] = 0;
        for (int k = 0; k < n; k++) if (t[k] == '\n') { t[k] = 0; break; }
        if (t[0]) u8_ch(duy[i].ad, (char *)t, 64);
    }
    u64 sz = 0;
    onbellek_yolu(p, duy[i].anahtar, u".ikon");
    xfree(duy[i].ikon);
    duy[i].ikon = fs_load(p, &sz);
    if (duy[i].ikon && sz != (128 * 128 + 64 * 64 + 32 * 32 + 18 * 18) * 4) { xfree(duy[i].ikon); duy[i].ikon = NULL; }
    const u32 *px = duy[i].ikon;
    for (int m = 0; m < 4; m++) {
        din_px[i][m] = px;
        if (px) px += MIPS[m] * MIPS[m];
    }
    APPS[APP_COUNT + i].icon = px ? IC_DIN + i : IC_APPIMAGE;
    return 1;
}
static const App DIS_APP; /* asagida */
static u32 pano_ozet;
static u32 pano_hesapla(void);
static void dis_boyutlandir(Win *w, Rect to, int anim);
static int duy_ekle(u32 a, const CH *dosya, const CH *ad, int kurulu, int *yeni) { /* kayitliysa yerini, degilse yeni yer; -1: dolu */
    int i = 0, bos = -1;
    for (; i < NDUY && !(duy[i].anahtar == a && duy[i].kurulu == kurulu && seq(duy[i].dosya, dosya)); i++)
        if (!duy[i].anahtar && bos < 0) bos = i;
    *yeni = i == NDUY;
    if (!*yeni || (i = bos) < 0) return i;
    duy[i].anahtar = a;
    duy[i].soruldu = 0;
    duy[i].kurulu = kurulu;
    scpy(duy[i].dosya, dosya, 96);
    scpy(duy[i].ad, ad, 64);
    App *u = &APPS[APP_COUNT + i];
    *u = DIS_APP;
    u->name = duy[i].ad;
    u->icon = IC_APPIMAGE;
    st_sec[APP_COUNT + i] = 0;
    return i;
}
static void kurulu_tara(int *kaldi) {
    static u8 b[16000];
    static CH t[16000];
    int n = fs_read(UYG_LISTE, b, sizeof b), len = n > 0 ? utf8to16(b, n, t, 16000) : 0, s = 0;
    for (int i = 0; i < len; i++) {
        if (t[i] != u'\n') continue;
        t[i] = 0;
        u32 a = 0;
        int k = s, yeni;
        for (; k < s + 8; k++) a = a << 4 | (u32)(t[k] <= u'9' ? t[k] - u'0' : t[k] - u'a' + 10);
        if (t[k] == u'\t' && t[k + 1]) {
            int d = duy_ekle(a, t + k + 1, t + k + 1, 1, &yeni);
            if (d >= 0) { if (yeni) uyg_bilgi_yukle(d); kaldi[d] = 1; }
        }
        s = i + 1;
    }
}
static void uyg_tara(void) {
    static Ent *e;
    if (!e) e = xalloc(sizeof(Ent) * 64);
    int n = fs_list(UYG_DIR, e, 64), kaldi[NDUY] = {0};
    for (int k = 0; k < n; k++) {
        if (e[k].dir || !is_appimage(e[k].name)) continue;
        u32 a = appimage_anahtar(e[k].name, e[k].size);
        CH kisa[64];
        int yeni;
        appimage_adi(e[k].name, kisa, 64);
        int i = duy_ekle(a, e[k].name, kisa, 0, &yeni);
        if (i < 0) continue;
        if (yeni) {
            if (!uyg_bilgi_yukle(i)) { /* ad ve ikon: dosya calistirilmadan, icindeki dosya sisteminden okunur */
                CH yol[260], cikti[200];
                path_join(yol, 260, UYG_DIR, e[k].name);
                onbellek_yolu(cikti, a, u"");
                char y1[1100], y2[1100];
                scopy8(y1, fs_yol(yol), 1100);
                scopy8(y2, fs_yol(cikti), 1100);
                const char *arg[] = {"tala-appimage", "bilgi", y1, y2, NULL};
                k_baslat(NO_BILGI + i, arg);
            }
        }
        kaldi[i] = 1;
    }
    kurulu_tara(kaldi);
    napp = APP_COUNT;
    for (int i = 0; i < NDUY; i++) {
        if (duy[i].anahtar && !kaldi[i] && !app_window_count(APP_COUNT + i)) {
            duy[i].anahtar = 0;
            APPS[APP_COUNT + i].name = NULL;
        }
        if (duy[i].anahtar) napp = APP_COUNT + i + 1;
    }
    lp_filter();
    if (lp_open) dirty_all();
    dirty_dock();
}
static int uyg_bul(const CH *dosya) { /* \Uygulamalar'daki dosya adindan */
    for (int i = 0; i < NDUY; i++)
        if (duy[i].anahtar && !duy[i].kurulu && seq(duy[i].dosya, dosya)) return APP_COUNT + i;
    return -1;
}

static int kurulu_bul(const CH *kimlik) { /* pacman ile ya da sistemle gelen uygulama: .desktop kimliginden */
    for (int i = 0; i < NDUY; i++)
        if (duy[i].anahtar && duy[i].kurulu && seq(duy[i].dosya, kimlik)) return APP_COUNT + i;
    return -1;
}
static void uyg_yolu(int app, CH *out, int cap) { path_join(out, cap, UYG_DIR, duy[app - APP_COUNT].dosya); }

static void bekle_ac(int app) { /* ilk penceresi gelene kadar Dock simgesi ziplar */
    acilan[app].t = now_us();
    acilan[app].pencere = 0;
    launch_bounce(app);
}
static void tarayici_ac(const CH *arg) {
    static char url[1100];
    const char *a[] = {"tala-tarayici", NULL, NULL};
    if (arg) {
        scopy8(url, arg[0] == u'\\' ? fs_yol(arg) : ch_u8(arg), 1100);
        a[1] = url;
    }
    if (!app_window_count(APP_BROWSER)) bekle_ac(APP_BROWSER);
    if (!k_baslat(APP_BROWSER, a)) alert(IC_BROWSER, u"Tarayıcı açılamadı", u"Çok fazla uygulama çalışıyor.", u"Tamam", NULL, NULL, NULL);
}

/* AppImage'in islemci turu: ELF basligindaki e_machine */
static const CH *elf_mimari(const u8 *h, int n) {
    if (n < 20 || h[0] != 0x7F || h[1] != 'E' || h[2] != 'L' || h[3] != 'F') return NULL;
    switch (h[18] | h[19] << 8) {
    case 3: return u"i686";
    case 40: return u"ARM32";
    case 62: return u"x86_64";
    case 183: return u"ARM64";
    case 243: return h[4] == 2 ? u"RISC-V" : u"RISC-V 32";
    case 258: return u"LoongArch";
    }
    return u"bilinmeyen";
}
static int mimari_uygun(const CH *m) {
#if defined(__x86_64__)
    if (seq(m, u"i686")) return 1; /* 32 bit programlar 64 bit cekirdekte calisir */
#endif
    return seq(m, ARCH_NAME);
}
static void appimage_calistir(int app) {
    CH yol[260];
    uyg_yolu(app, yol, 260);
    const char *a[] = {"tala-appimage", "ac", fs_yol(yol), NULL};
    bekle_ac(app);
    if (!k_baslat(app, a)) alert(APPS[app].icon, APPS[app].name, u"Uygulama başlatılamadı: çok fazla uygulama çalışıyor.", u"Tamam", NULL, NULL, NULL);
}
static CH bekleyen_uyg[260];
static void appimage_onay(int b, const CH *t) {
    (void)t;
    if (b != 1) return;
    CH hedef[260], parent[260];
    path_parent(bekleyen_uyg, parent, 260);
    scpy(hedef, bekleyen_uyg, 260);
    if (!seq(parent, UYG_DIR)) { /* baska yerden acildi: Uygulamalar'a tasinir */
        CH stem[96];
        scpy(stem, path_name(bekleyen_uyg), 96);
        int n = slen(stem) - 9; /* ".AppImage" */
        CH ext[12];
        scpy(ext, stem + imax(n, 0), 12);
        stem[imax(n, 0)] = 0;
        fs_mkdir(UYG_DIR);
        fs_unique(UYG_DIR, stem, ext, hedef, 260);
        if (!fs_rename(bekleyen_uyg, hedef)) {
            alert(IC_CAUTION, u"Uygulama taşınamadı", u"Dosya Uygulamalar klasörüne taşınamadı; disk dolu olabilir.", u"Tamam", NULL, NULL, NULL);
            return;
        }
        redraw_app(APP_FINDER);
    }
    uyg_tara();
    int app = uyg_bul(path_name(hedef));
    if (app < 0) return;
    duy[app - APP_COUNT].soruldu = 1;
    CH im[200];
    onbellek_yolu(im, duy[app - APP_COUNT].anahtar, u".izin");
    fs_write(im, "1", 1);
    appimage_calistir(app);
}
static void appimage_ac(const CH *path) {
    static u8 bas[64];
    CH msg[400];
    const CH *ad = path_name(path);
    int n = fs_read(path, bas, sizeof bas), app = uyg_bul(ad);
    const CH *m = elf_mimari(bas, n);
    int ic = app >= 0 ? APPS[app].icon : IC_APPIMAGE;
    if (cfg.lockdown) { alert(IC_CAUTION, u"Kilitli Mod", u"Kilitli Mod açıkken Linux uygulamaları açılmaz.", u"Tamam", NULL, NULL, NULL); return; }
    if (!m) { alert(ic, ad, u"Bu dosya geçerli bir AppImage değil; indirme yarım kalmış olabilir.", u"Tamam", NULL, NULL, NULL); return; }
    if (!mimari_uygun(m)) {
        fmt(msg, 400, u"Bu uygulama %s işlemciler için hazırlanmış; bu bilgisayar %s. Uygulamanın sayfasından %s sürümünü indirin.",
            m, ARCH_NAME, seq(ARCH_NAME, u"ARM64") ? u"ARM64 (aarch64)" : ARCH_NAME);
        alert(ic, ad, msg, u"Tamam", NULL, NULL, NULL);
        return;
    }
    if (app >= 0) {
        CH im[200];
        onbellek_yolu(im, duy[app - APP_COUNT].anahtar, u".izin");
        if (duy[app - APP_COUNT].soruldu || fs_exists(im)) { appimage_calistir(app); return; }
    }
    scpy(bekleyen_uyg, path, 260);
    CH ad2[64];
    if (app >= 0) scpy(ad2, APPS[app].name, 64);
    else appimage_adi(ad, ad2, 64);
    fmt(msg, 400, u"%s açılsın mı?", ad2);
    alert(ic, msg, u"Bu uygulama internetten indirilmiş olabilir ve dosyalarınıza erişebilir. Yalnızca kaynağına güveniyorsanız açın. Uygulama, Uygulamalar klasöründe durur ve Launchpad'de görünür.",
          u"Aç", u"Vazgeç", NULL, appimage_onay);
}
/* ---- kurulu uygulamalar (.desktop): Steam, Heroic, pacman'dan ya da Wine'dan gelenler ---- */
static int uyg_sabit(int app) {
    int i = app - APP_COUNT;
    return i >= 0 && duy[i].kurulu && (seq(duy[i].dosya, u"steam.desktop") || seq(duy[i].dosya, u"heroic.desktop"));
}
static void kurulu_ac(int app) {
    const char *a[] = {"tala-appimage", "kurulu", ch_u8(duy[app - APP_COUNT].dosya), NULL};
    if (cfg.lockdown) { alert(IC_CAUTION, u"Kilitli Mod", u"Kilitli Mod açıkken Linux uygulamaları açılmaz.", u"Tamam", NULL, NULL, NULL); return; }
    if (!app_window_count(app)) bekle_ac(app);
    if (!k_baslat(app, a)) alert(APPS[app].icon, APPS[app].name, u"Uygulama başlatılamadı: çok fazla uygulama çalışıyor.", u"Tamam", NULL, NULL, NULL);
}

/* ---- Windows programlari: Wine ya da Proton ---- */
static CH win_yol[260];
static void windows_cb(int b, const CH *t) {
    static int sira;
    (void)t;
    if (!b) return;
    const char *a[] = {"tala-windows", b == 2 ? "proton" : "wine", fs_yol(win_yol), NULL};
    CH s[200];
    sira = (sira + 1) % 100;
    if (!k_baslat(NO_WINDOWS + sira, a)) return;
    fmt(s, 200, u"%s açılıyor. İlk açılışta Windows ortamı hazırlanır, biraz sürebilir.", path_name(win_yol));
    notify(IC_WINEXE, b == 2 ? u"Proton" : u"Wine", s);
}
static void windows_ac(const CH *path) {
    CH b[160], m[400];
    if (cfg.lockdown) { alert(IC_CAUTION, u"Kilitli Mod", u"Kilitli Mod açıkken Windows programları açılmaz.", u"Tamam", NULL, NULL, NULL); return; }
#if !defined(__x86_64__) && !defined(__aarch64__)
    alert(IC_WINEXE, path_name(path), u"Windows programları yalnızca x86_64 ve ARM64 sürümlerinde açılır.", u"Tamam", NULL, NULL, NULL);
    (void)b; (void)m;
    return;
#endif
    scpy(win_yol, path, 260);
    fmt(b, 160, u"%s açılsın mı?", path_name(path));
    scpy(m, u"Bu bir Windows programı. Dosyalarınıza erişebilir; yalnızca kaynağına güveniyorsanız açın. Oyunlar için Proton önerilir.", 400);
#ifdef __x86_64__
    alert3(IC_WINEXE, b, m, u"Wine ile Aç", u"Proton ile Aç", u"Vazgeç", NULL, windows_cb);
#else
    alert3(IC_WINEXE, b, m, u"Proton ile Aç", NULL, u"Vazgeç", NULL, windows_cb); /* ARM64: x86 cevirisi Proton'un icinde */
#endif
}
static void uyg_ac(int app, const CH *arg) { /* open_app'in Linux uygulamalari icin olani */
    if (app == APP_BROWSER) { tarayici_ac(arg); return; }
    if (app >= APP_COUNT && duy[app - APP_COUNT].kurulu) { kurulu_ac(app); return; }
    CH yol[260];
    uyg_yolu(app, yol, 260);
    appimage_ac(yol);
}

/* ================= pencereler ================= */
static int dis_y0(const Win *w) { return w->tam ? 0 : w->icerik_y; } /* tam ekranda baslik cubugu yok */
static void dis_bilgi(Win *w) {
    KPencere b;
    if (!k_pencere(w->dis, &b)) return;
    u8_ch(w->title, b.baslik, 96);
    if (!w->title[0]) scpy(w->title, APPS[w->app].name, 96);
    w->min_w = b.min_w;
    w->min_h = b.min_h + (b.cerceve ? DIS_BASLIK : 0);
    w->no_resize = b.sabit;
    w->ust = b.ust;
}
static void dis_yeni(int id) {
    KPencere b;
    if (dis_win(id) || !k_pencere(id, &b)) return;
    int app = b.uyg >= 0 && b.uyg < APP_MAX && (b.uyg == APP_BROWSER || (b.uyg >= APP_COUNT && APPS[b.uyg].name)) ? b.uyg : APP_DISARI;
    int y0 = b.cerceve ? DIS_BASLIK : 0;
    Win *ust = dis_win(b.ust);
    if (ust && b.uyg < 0) app = ust->app;
    Win *w = win_new(app, b.w, b.h + y0);
    if (!w) { k_kapat(id); return; }
    w->dis = id;
    w->icerik_y = y0;
    w->titlebar = y0;
    w->saydam = !b.cerceve;
    w->radius = b.cerceve ? 10 : 12;
    /* pencere kendi boyunu secer; ekrana sigmiyorsa kuculmesi istenir */
    int mw = W - 16, mh = H - MENU_H - dock_space() - 30;
    w->f.w = b.w;
    w->f.h = b.h + y0;
    if (ust) {
        w->f.x = iclamp(ust->f.x + (ust->f.w - w->f.w) / 2, 8, imax(W - w->f.w - 8, 8));
        w->f.y = iclamp(ust->f.y + imin((ust->f.h - w->f.h) / 2, 90), MENU_H + 6, imax(H - w->f.h - 8, MENU_H + 6));
    } else {
        w->f.x = iclamp((W - w->f.w) / 2 + nz % 5 * 26 - 40, 8, imax(W - w->f.w - 8, 8));
        w->f.y = iclamp(MENU_H + 8 + imax(mh - w->f.h, 0) / 2 + nz % 5 * 14 - 20, MENU_H + 6, imax(H - w->f.h - 8, MENU_H + 6));
    }
    win_buffer(w);
    dis_bilgi(w);
    if (!b.sabit && (w->f.w > mw || w->f.h > mh))
        dis_boyutlandir(w, rect_(imax((W - w->f.w) / 2, 8), MENU_H + 8, imin(w->f.w, mw), imin(w->f.h, mh)), 0);
    acilan[app].pencere = 1;
    acilan[app].t = 0;
    k_konum(id, w->f.x, w->f.y + y0);
    win_show(w);
}
static void dis_draw(Win *w, int wd, int h) {
    int k[4];
    if (dis_y0(w)) titlebar(w, w->title, w->icerik_y);
    else if (w->saydam) setfill(0, 0, wd, h, 0);
    k_ciz(w->dis, w->mem, wd, h, dis_y0(w), 1, k);
}
/* yalnizca degisen kisim */
static void dis_hasar(Win *w) {
    int k[4];
    if (w->redraw || w->anim != AN_NONE || !w->mem) { w->redraw = 1; return; }
    if (w->minimized) return;
    if (k_ciz(w->dis, w->mem, w->f.w, w->f.h, dis_y0(w), 0, k)) dirty(rect_(w->f.x + k[0], w->f.y + k[1], k[2], k[3]));
}
/* boyut degisimi: once uygulamadan istenir, uygulama o boyda cizince pencere degisir */
static void dis_boyutlandir(Win *w, Rect to, int anim) {
    w->hedef = to;
    w->hedef_t = now_us();
    w->hedef_anim = anim;
    k_boyut(w->dis, to.w, to.h - dis_y0(w));
}
static void dis_uygula(Win *w, int iw, int ih) {
    Rect to = w->hedef, eski = w->f;
    int bekliyor = w->hedef_t != 0;
    w->hedef_t = 0;
    if (!bekliyor) to = w->f;
    to.w = iw;
    to.h = ih + dis_y0(w);
    if (drag.kind == 4 && drag.win == win_index(w)) { /* karsi kenar yerinde kalir */
        if (drag.act & KE_SOL) to.x = drag.kutu.x + drag.kutu.w - to.w;
        if (drag.act & KE_UST) to.y = drag.kutu.y + drag.kutu.h - to.h;
    }
    dirty_win(w);
    w->f = to;
    win_buffer(w);
    w->redraw = 1;
    if (bekliyor && w->hedef_anim && w->anim == AN_NONE) {
        w->from = eski;
        w->to = to;
        anim_start(w, AN_ZOOM, 300);
    }
    dirty_win(w);
    dirty_menubar();
    k_konum(w->dis, w->f.x, w->f.y + dis_y0(w));
    if (drag.kind == 4 && drag.win == win_index(w)) kenar_tasi(); /* imlec bu arada ilerlediyse */
}
static void dis_zoom(Win *w) {
    if (w->no_resize || w->tam) return;
    if (!w->zoomed) w->saved = w->f;
    w->zoomed = !w->zoomed;
    dis_boyutlandir(w, w->zoomed ? zoom_rect() : w->saved, 1);
}
static void dis_tam(Win *w, int tam) {
    if (w->tam == tam) return;
    if (tam && !w->zoomed) w->saved = w->f;
    w->tam = tam;
    dis_boyutlandir(w, tam ? rect_(0, 0, W, H) : w->zoomed ? zoom_rect() : w->saved, 1);
}

/* ---- hangi pencere imlecin altinda; TALA'nin ustteki katmanlari onceliklidir ---- */
static int ust_katman(void) {
    int x = mouse_x, y = mouse_y;
    if (locked || asleep || saver_on || lp_open || mc_mode || panel_live(&alertp) || panel_live(&menup) || panel_live(&switcher)) return 1;
    Panel *ps[] = {&spot, &ccp, &ncenter, &banner, &thumb};
    for (int i = 0; i < 5; i++)
        if (panel_live(ps[i]) && rhit(ps[i]->r, x, y)) return 1;
    if (y < MENU_H && mb_show > 0.5f) return 1;
    return dock_show > 0.5f && (dock_item_at(x, y) >= 0 || rhit(dock_bg, x, y));
}
/* imlec bir Linux penceresinin icerigindeyse 1 */
static int dis_icinde(const Win *w) {
    int ly = mouse_y - w->f.y;
    return w->dis && w->anim == AN_NONE && ((rhit(w->f, mouse_x, mouse_y) && ly >= dis_y0(w)) ||
                      k_katman_var(w->dis, mouse_x - w->f.x, ly - dis_y0(w)));
}
static int x11_menu(void) { return !ust_katman() && k_katman_var(0, mouse_x, mouse_y); }
static void dis_imlec_ilet(const Win *w) {
    if (w) k_ustunde(w->dis, mouse_x - w->f.x, mouse_y - w->f.y - dis_y0(w));
    else if (x11_menu()) k_ustunde(-1, mouse_x, mouse_y);
    else { k_ustunde(0, 0, 0); dis_ustte = 0; return; }
    dis_ustte = 1;
}
static Win *dis_altta(void) {
    if (ust_katman()) return NULL;
    Win *w = win_at(mouse_x, mouse_y);
    return w && dis_icinde(w) ? w : NULL;
}
/* on_down'dan: tiklama Linux penceresinin icerigine mi? 1: iletildi */
static int dis_basildi(Win *w, int button) {
    if (!dis_icinde(w)) return 0;
    dis_imlec_ilet(w);
    k_dugme(button, 1);
    drag.kind = 5;
    drag.win = win_index(w);
    drag.arg |= 1 << button;
    return 1;
}
static int dis_birakildi(int button) {
    if (drag.kind != 5 || !(drag.arg & 1 << button)) return 0;
    k_dugme(button, 0);
    drag.arg &= ~(1 << button);
    if (!drag.arg) drag.kind = 0;
    return 1;
}

/* ---- menuler: kisayollar pencereye tus olarak gider ---- */
enum { C_DIS = 4000 };
static const struct { const CH *ad, *sc; int tus, mod; } DIS_KISA[] = {
    /* tus: Linux girdi kodu (input-event-codes.h) */
    {u"Yeni Sekme", u"⌘T", 20, KM_CTRL}, {u"Gizli Pencere", u"⇧⌘P", 25, KM_CTRL | KM_SHIFT}, {u"Adres Aç…", u"⌃L", 38, KM_CTRL},
    {u"Sekmeyi Kapat", u"⌘W", 17, KM_CTRL}, {u"Yazdır…", u"⌘P", 25, KM_CTRL}, {u"Bul…", u"⌘F", 33, KM_CTRL},
    {u"Yeniden Yükle", u"⌘R", 19, KM_CTRL}, {u"Büyüt", u"⌘+", 78, KM_CTRL}, {u"Küçült", u"⌘−", 74, KM_CTRL},
    {u"Gerçek Boyut", u"⌘0", 11, KM_CTRL}, {u"Geçmiş", u"⌃H", 35, KM_CTRL}, {u"İndirilenler", u"⇧⌘Y", 21, KM_CTRL | KM_SHIFT}};
static void dis_menu(Menu *m, int i) { menu_add(m, DIS_KISA[i].ad, C_DIS + i, DIS_KISA[i].sc, 0); }
static void dis_menus(Win *w, Menu *file, Menu *edit, Menu *view) {
    int t = w->app == APP_BROWSER;
    if (t) {
        menu_add(file, u"Yeni Pencere", C_NEW, u"⌘N", 0);
        for (int i = 0; i < 5; i++) dis_menu(file, i);
    }
    menu_add(edit, u"Geri Al", C_UNDO, u"⌘Z", 0);
    menu_sep(edit);
    menu_add(edit, u"Kes", C_CUT, u"⌘X", 0);
    menu_add(edit, u"Kopyala", C_COPY, u"⌘C", 0);
    menu_add(edit, u"Yapıştır", C_PASTE, u"⌘V", 0);
    menu_add(edit, u"Tümünü Seç", C_SELALL, u"⌘A", 0);
    if (t) {
        menu_sep(edit);
        dis_menu(edit, 5);
        for (int i = 6; i < 12; i++) dis_menu(view, i);
    }
    if (!w->no_resize) menu_add(view, w->tam ? u"Tam Ekrandan Çık" : u"Tam Ekrana Geç", C_TAM, NULL, 0);
}
static int dis_command(Win *w, int cmd) {
    if (cmd >= C_DIS && cmd < C_DIS + (int)(sizeof DIS_KISA / sizeof *DIS_KISA)) k_kisayol(w->dis, DIS_KISA[cmd - C_DIS].tus, DIS_KISA[cmd - C_DIS].mod);
    else if (cmd == C_TAM) dis_tam(w, !w->tam);
    else if (cmd == C_NEW && w->app == APP_BROWSER) tarayici_ac(u"--new-window");
    else if (cmd == C_UNDO) k_kisayol(w->dis, 44, KM_CTRL);
    else if (cmd == C_CUT) k_kisayol(w->dis, 45, KM_CTRL);
    else if (cmd == C_COPY) k_kisayol(w->dis, 46, KM_CTRL);
    else if (cmd == C_PASTE) k_kisayol(w->dis, 47, KM_CTRL);
    else if (cmd == C_SELALL) k_kisayol(w->dis, 30, KM_CTRL);
    else return 0;
    return 1;
}
static const App DIS_APP = {u"Uygulama", IC_APPIMAGE, 900, 600, 1, NULL, dis_draw, NULL, NULL, NULL, NULL, NULL, NULL, dis_menus, dis_command};

/* yanit vermeyen pencere: ikinci kapatma isteginde zorla kapatma onerilir */
static int zorla_id;
static void zorla_cb(int b, const CH *t) { (void)t; if (b == 1) k_zorla(zorla_id); }
static void dis_kapat_iste(Win *w) {
    u64 t = now_us();
    if (w->kapat_t && t - w->kapat_t > 3000000 && t - w->kapat_t < 60000000) {
        CH m[200];
        zorla_id = w->dis;
        w->kapat_t = 0;
        fmt(m, 200, u"“%s” yanıt vermiyor. Zorla kapatılsın mı? Kaydedilmemiş değişiklikler kaybolur.", APPS[w->app].name);
        alert(APPS[w->app].icon, u"Uygulama yanıt vermiyor", m, u"Zorla Kapat", u"Vazgeç", NULL, zorla_cb);
        return;
    }
    if (!w->kapat_t || t - w->kapat_t > 3000000) w->kapat_t = t;
    k_kapat(w->dis);
}

/* ================= dosyalarin saklandigi disk =================
 * CD'den acilista kullanicinin klasoru bellektedir. Tamamen bos bir disk varsa kalici saklama onerilir. */
static int disk_soruldu, disk_secilen;
static const CH DISKLER[] = u"\\TALA\\Onbellek\\diskler.txt";
static void disk_bak(void) {
    if (k_saklama() || k_calisiyor(NO_DISKLER)) return;
    const char *a[] = {"sh", "-c", "sudo -n /usr/lib/tala/yonet diskler > \"$HOME/TALA/Onbellek/diskler.txt\"", NULL};
    k_baslat(NO_DISKLER, a);
}
static void disk_cb(int b, const CH *t) {
    (void)t;
    if (b != 1) return;
    const char *a[] = {"sudo", "-n", "/usr/lib/tala/yonet", "disk-kullan", ch_u8(bosdisk[disk_secilen].aygit), NULL};
    screentime_save();
    settings_save();
    k_baslat(NO_DISK, a);
    notify(IC_DISK, u"Depolama", u"Disk hazırlanıyor…");
}
static void disk_yeniden(int b, const CH *t) { (void)t; if (b == 1) power_off(1); }
static void disk_sor(int i) {
    CH m[400], s[32];
    disk_secilen = i;
    size_text(s, 32, bosdisk[i].boy);
    fmt(m, 400, u"TALA-OS şu anda CD'den çalışıyor; dosyalarınız ve uygulamalarınız kapatınca silinir. Boş bir disk var: %s, %s. Bu disk biçimlendirilip dosyalarınız için kullanılsın mı?",
        bosdisk[i].ad[0] ? bosdisk[i].ad : bosdisk[i].aygit, s);
    alert(IC_DISK, u"Dosyalarınız diskte saklansın mı?", m, u"Diski Kullan", u"Şimdi Değil", NULL, disk_cb);
}
static void disk_bitti(int no, int kod) {
    if (no == NO_DISK) {
        if (kod) alert(IC_CAUTION, u"Disk hazırlanamadı", u"Disk boş değil ya da biçimlendirilemedi; hiçbir şey değiştirilmedi.", u"Tamam", NULL, NULL, NULL);
        else alert(IC_DISK, u"Disk hazır", u"Yeniden başlatınca dosyalarınız, ayarlarınız ve uygulamalarınız bu diskte saklanacak.", u"Yeniden Başlat", u"Sonra", NULL, disk_yeniden);
        return;
    }
    static u8 b[1000];
    CH t[1000];
    int n = fs_read(DISKLER, b, sizeof b - 1), len = n > 0 ? utf8to16(b, n, t, 1000) : 0, s = 0;
    nbosdisk = 0;
    for (int i = 0; i < len && nbosdisk < 6; i++) { /* "aygit boyut ad" */
        if (t[i] != u'\n') continue;
        t[i] = 0;
        CH *p = t + s;
        int k = 0;
        while (*p && *p != u' ' && k < 31) bosdisk[nbosdisk].aygit[k++] = *p++;
        bosdisk[nbosdisk].aygit[k] = 0;
        while (*p == u' ') p++;
        u64 v = 0;
        while (*p >= u'0' && *p <= u'9') v = v * 10 + (u64)(*p++ - u'0');
        while (*p == u' ') p++;
        bosdisk[nbosdisk].boy = v;
        scpy(bosdisk[nbosdisk].ad, p, 64);
        if (k && v) nbosdisk++;
        s = i + 1;
    }
    redraw_app(APP_SETTINGS);
    if (nbosdisk && !disk_soruldu && !locked && !panel_live(&alertp)) disk_sor(0);
    disk_soruldu = 1;
}

/* ================= konaktan gelen olaylar ================= */
static void dis_tus(const KOlay *o) {
    Key k = {0};
    k.scan = (u16)o->a;
    k.raw = (CH)o->c;
    k.shift = (o->d & KM_SHIFT) != 0;
    k.ctrl = (o->d & KM_CTRL) != 0;
    k.alt = (o->d & KM_ALT) != 0;
    k.cmd = k.ctrl || (o->d & KM_CMD);
    k.ch = k.cmd ? k.raw : (CH)o->b;
    if (k.cmd && k.raw == u'#') k.raw = k.ch = u'3';
    /* basili tutulan tusun tekrari: pencere acip kapatan kisayollar yinelenmez */
    if (o->x != 0 && (k.scan >= 0x0B || (k.cmd && !k.scan && k.ch != 9 && !(k.ch >= u'+' && k.ch <= u'-') && fold(k.raw) != u'z' && fold(k.raw) != u'v'))) return;
    last_input_us = now_us();
    on_key(&k);
}
static void imlec_tasi(float x, float y) {
    x = fclamp(x, 0, (float)(W - 1));
    y = fclamp(y, 0, (float)(H - 1));
    if (x == ptr_fx && y == ptr_fy) return;
    ptr_fx = x;
    ptr_fy = y;
    mouse_x = (int)x;
    mouse_y = (int)y;
    if (asleep) wake();
    if (saver_on) saver_stop();
    on_move();
}
static void dis_teker(const KOlay *o) {
    static double px;
    static int adim;
    if (asleep || locked || saver_on) return;
    Win *w = dis_altta();
    if (w || x11_menu()) { dis_imlec_ilet(w); k_teker(o, !cfg.natural); return; }
    int yon = cfg.natural ? 1 : -1;
    if (o->c == 0 && o->b) { /* tekerlek: adim adim */
        adim += o->b;
        int n = adim / 120;
        adim -= n * 120;
        if (n) on_wheel(n * yon);
        return;
    }
    px += o->y * yon; /* dokunmatik yuzey: piksel piksel */
    int n = (int)px;
    px -= n;
    w = win_at(mouse_x, mouse_y);
    if (n && w && APPS[w->app].wheel && !panel_live(&menup) && !panel_live(&ccp) && !panel_live(&ncenter))
        APPS[w->app].wheel(w, n, mouse_x - w->f.x, mouse_y - w->f.y);
}
static void dis_dugme(int b, int bas) {
    last_input_us = now_us();
    if (cfg.swap && b <= 2) b = 3 - b;
    if (b <= 2) { set_button(b, bas); return; }
    if (bas) { /* orta, geri ve ileri dugmeleri yalnizca Linux pencerelerine gider */
        Win *w = dis_altta();
        if (w) { win_focus(w); dis_basildi(w, b); }
    } else dis_birakildi(b);
}
static void disari_ac(const char *s) { /* xdg-open: yol ya da adres */
    CH t[260];
    int n = 0, kok = 0;
    const char *k = k_kok();
    while (k[kok] && s[kok] == k[kok]) kok++;
    if (s[0] == '/' && !k[kok] && (!s[kok] || s[kok] == '/')) { /* kullanicinin klasorunde: TALA yolu */
        u8_ch(t, s[kok] ? s + kok : "/", 260);
        for (; t[n]; n++) if (t[n] == u'/') t[n] = u'\\';
        if (n > 1 && t[n - 1] == u'\\') t[n - 1] = 0;
        open_path(t);
    } else {
        u8_ch(t, s, 260);
        tarayici_ac(t);
    }
}
static void dis_bitti(int no, int kod) {
    if (no >= NO_BILGI && no < NO_BILGI + NDUY) { /* ad ve ikon hazir */
        int i = no - NO_BILGI;
        if (duy[i].anahtar && !uyg_bilgi_yukle(i)) { /* cikarilamadi: bir daha denenmesin */
            CH p[200];
            onbellek_yolu(p, duy[i].anahtar, u".ad");
            fs_write(p, "", 0);
        }
        lp_filter();
        redraw_app(APP_FINDER);
        dirty_dock();
        if (lp_open) dirty_all();
        return;
    }
    if (no >= 3000) { mg_bitti(no, kod); return; }
    if (no == NO_DISKLER || no == NO_DISK) { disk_bitti(no, kod); return; }
    if (no >= NO_DESTEK_MOD && no < NO_DESTEK_SON) { destek_bitti(no, kod); return; }
    if (no >= NO_HESAP_CIHAZ && no < NO_HESAP_SON) { hesap_bitti(no, kod); return; }
    if (no >= NO_AYAR && no < NO_AYAR_SON) { ayar_bitti(no, kod); return; }
    if (no < 0 || no >= APP_MAX || !acilan[no].t || acilan[no].pencere) return;
    if (k_calisiyor(no)) return;
    acilan[no].t = 0;
    if (!kod) return; /* pencere acmadan basariyla bitti (ornegin acik uygulamaya sekme ekledi) */
    CH m[300];
    static u8 g[2048];
    CH son[200] = {0};
    int n = 0;
    if (no >= APP_COUNT) { /* uygulamanin yazdigi son satir: eksik kitaplik adi vb. */
        n = (int)k_oku_son(fs_yol(GUNLUK), g, sizeof g - 1);
        while (n > 0 && g[n - 1] <= ' ') n--;
        g[imax(n, 0)] = 0;
        int b = n;
        while (b > 0 && g[b - 1] != '\n') b--;
        if (n > 0 && g[b] != '=') u8_ch(son, (char *)g + b, 180);
    }
    fmt(m, 300, u"Uygulama pencere açmadan kapandı (kod %d).%s%s", kod, son[0] ? u"\n" : u"", son);
    alert(APPS[no].icon, APPS[no].name, m, u"Tamam", NULL, NULL, NULL);
}
static void konak_olaylari(void) {
    KOlay o;
    while (k_olay(&o)) {
        Win *w = dis_win(o.id);
        switch (o.tur) {
        case KO_TUS: dis_tus(&o); break;
        case KO_FARE: last_input_us = now_us(); imlec_tasi((float)(o.x * (W - 1)), (float)(o.y * (H - 1))); break;
        case KO_FARE_G: last_input_us = now_us(); imlec_tasi(ptr_fx + (float)o.x * cfg.tracking / 5, ptr_fy + (float)o.y * cfg.tracking / 5); break;
        case KO_DUGME: dis_dugme(o.a, o.b); break;
        case KO_TEKER: last_input_us = now_us(); dis_teker(&o); break;
        case KO_PENCERE: dis_yeni(o.id); break;
        case KO_KAPANDI: if (w) win_close_now(w); break;
        case KO_HASAR: if (w) dis_hasar(w); break;
        case KO_BASLIK: if (w) { dis_bilgi(w); if (w->icerik_y) w->redraw = 1; dirty_menubar(); } break;
        case KO_BOYUT: if (w) dis_uygula(w, o.a, o.b); break;
        case KO_TASI:
            if (w && !w->tam && drag.kind == 5 && drag.win == win_index(w)) { /* istemci basligindan suruklendi */
                dis_birakildi(1);
                drag.kind = 1;
                drag.win = win_index(w);
                drag.ox = mouse_x - w->f.x;
                drag.oy = mouse_y - w->f.y;
            }
            break;
        case KO_KENAR:
            if (w && !w->no_resize && !w->tam && drag.kind == 5) { dis_birakildi(1); kenar_basla(w, o.a); }
            break;
        case KO_BUYUT: if (w && w->zoomed != o.a) dis_zoom(w); break;
        case KO_KUCULT: if (w) win_minimize(w); break;
        case KO_TAM: if (w) dis_tam(w, o.a); break;
        case KO_ODAK: if (w && !locked) { if (w->minimized) win_restore(w); else win_focus(w); } break;
        case KO_KATMAN: dirty(rect_(o.a, o.b, o.c, o.d)); break;
        case KO_IMLEC: cur_shown = -1; break;
        case KO_AC: if (!locked) disari_ac(k_metin()); break;
        case KO_BILDIRIM: {
            CH t[400], *g = t, *u; /* baslik, govde, uygulama: satir satir */
            u8_ch(t, k_metin(), 400);
            while (*g && *g != u'\n') g++;
            if (*g) *g++ = 0;
            for (u = g; *u && *u != u'\n';) u++;
            if (*u) *u++ = 0;
            int ic = scontains(u, u"firefox") || !*u ? IC_BROWSER : IC_APPIMAGE;
            for (int i = APP_COUNT; i < napp; i++) if (APPS[i].name && *u && !sicmp(APPS[i].name, u)) ic = APPS[i].icon;
            notify(ic, t, g);
            break;
        }
        case KO_PANO:
            u8_ch(clip_text, k_pano_oku(), 8192);
            clip_len = slen(clip_text);
            pano_ozet = pano_hesapla();
            break;
        case KO_BITTI: dis_bitti(o.id, o.a); break;
        case KO_EKRAN: list_modes(); redraw_app(APP_SETTINGS); break;
        case KO_BIRAK: if (panel_live(&switcher)) switcher_commit(); break;
        }
    }
}

/* ================= her dongude: TALA'nin durumu konaga bildirilir ================= */
static u32 pano_hesapla(void) {
    u32 h = 2166136261u;
    for (int i = 0; i < clip_len; i++) h = (h ^ clip_text[i]) * 16777619u;
    return h ^ (u32)clip_len;
}
static void dis_esitle(u64 t) {
    static int son_koyu = -1, son_kb = -1;
    static u32 son_vurgu;
    static Rect son_alan;
    static u64 dosya_t;
    static k64 son_klasor;
    if (cfg.dark != son_koyu || T.accent != son_vurgu) k_tema(son_koyu = cfg.dark, son_vurgu = T.accent);
    if (cfg.kb != son_kb) k_duzen(son_kb = cfg.kb);
    u32 p = pano_hesapla();
    if (p != pano_ozet) {
        static char b[8192 * 3 + 4];
        pano_ozet = p;
        b[utf16to8(clip_text, clip_len, (u8 *)b, sizeof b - 1)] = 0;
        k_pano_yaz(b);
    }
    Rect al = rect_(0, MENU_H, W, H - MENU_H - (cfg.autohide ? 0 : cfg.dock + 26));
    if (al.w != son_alan.w || al.h != son_alan.h) { son_alan = al; k_alan_bildir(al.x, al.y, al.w, al.h); }

    int hedef = 0;
    Win *a = win_active();
    if (a && a->dis && !locked && !asleep && !saver_on && !lp_open && !mc_mode && !panel_live(&alertp) && !panel_live(&menup) &&
        !panel_live(&spot) && !panel_live(&switcher)) hedef = a->dis;
    for (int i = 0; i < MAXWIN; i++) {
        Win *w = &wins[i];
        if (!w->used || !w->dis) continue;
        int d = (w == a && !locked ? KD_ETKIN : 0) | (w->zoomed && !w->tam ? KD_BUYUK : 0) | (w->tam ? KD_TAM : 0) |
                (w->minimized && w->anim == AN_NONE ? KD_GIZLI : 0);
        if (d != w->bildirilen) { w->bildirilen = d; k_durum(w->dis, d); }
        int y = w->f.y + dis_y0(w);
        if (w->f.x != w->bx || y != w->by) k_konum(w->dis, w->bx = w->f.x, w->by = y);
        /* uygulama istenen boyda cizmediyse pencere yine de degisir */
        if (w->hedef_t && t - w->hedef_t > 500000) dis_uygula(w, w->hedef.w, w->hedef.h - dis_y0(w));
    }
    k_klavye(hedef);
    if (drag.kind == 5 && !k_surukleniyor()) dis_imlec_ilet(&wins[drag.win]);
    else dis_imlec_ilet(drag.kind && drag.kind != 5 ? NULL : dis_altta());
    if (k_uyanik()) last_input_us = t;

    for (int i = 0; i < APP_MAX; i++) /* acilan uygulamanin simgesi penceresi gelene kadar ziplar (en cok 20 sn) */
        if (acilan[i].t && !acilan[i].pencere) {
            if (t - acilan[i].t > 20000000) acilan[i].t = 0;
            else if (!cfg.reduce_motion && bounce_t[i] && t - bounce_t[i] > 1440000) bounce_t[i] += 1440000;
        }

    if (t - dosya_t > 1000000) { /* tarayicinin indirdigi dosyalar: klasorlerin degisim zamani */
        static const CH *D[] = {u"\\Masaüstü", u"\\İndirilenler", u"\\Belgeler", u"\\Resimler", u"\\Uygulamalar", UYG_LISTE};
        k64 z = 0;
        dosya_t = t;
        for (int i = 0; i < 6; i++) {
            TIME m;
            memset(&m, 0, sizeof m);
            fs_stat(D[i], NULL, NULL, &m);
            z = z * 31 + (((((k64)m.year * 12 + m.month) * 31 + m.day) * 24 + m.hour) * 60 + m.minute) * 60 + m.second;
        }
        if (z != son_klasor) { son_klasor = z; fs_gen++; redraw_app(APP_FINDER); redraw_app(APP_PHOTOS); }
    }
    mg_yokla(t);
    ayar_esitle(t);
    hesap_esitle(t);
    static int goruldu;
    if (!goruldu && !locked) { goruldu = 1; yonet(NO_EKRAN, "ekran", "tamam"); } /* kilit ekrani gecildi: ekran surucusu calisiyor */
    static int son_ses = -1;
    static u64 ses_t;
    if (cfg.ses != son_ses && sis.cikis.n && !locked && t - ses_t > 120000 && !k_calisiyor(NO_ARAC + 1)) {
        static char y[8];
        int v = cfg.ses, k = 0;
        const char *a[] = {"wpctl", "set-volume", "@DEFAULT_AUDIO_SINK@", y, NULL};
        son_ses = v;
        ses_t = t;
        if (v >= 100) y[k++] = '1';
        if (v >= 10) y[k++] = (char)('0' + v / 10 % 10);
        y[k++] = (char)('0' + v % 10);
        y[k++] = '%';
        y[k] = 0;
        k_baslat(NO_ARAC + 1, a);
    }
    static u64 izle_t; /* kurulu uygulamalarin listesini tutan yardimci hep calisir */
    if (!locked && (!izle_t || t - izle_t > 15000000)) {
        izle_t = t;
        if (!k_calisiyor(NO_UYG)) {
            char y1[1100], y2[1100];
            scopy8(y1, fs_yol(UYG_LISTE), 1100);
            scopy8(y2, fs_yol(UYG_ONBELLEK), 1100);
            const char *a[] = {"tala-uyg", "izle", y1, y2, NULL};
            k_baslat(NO_UYG, a);
        }
    }
    static int disk_bakildi;
    if (!locked && !disk_bakildi) { disk_bakildi = 1; disk_bak(); } /* oturum acilinca bir kez */
    static u32 uyg_gen;
    if (uyg_gen != fs_gen) { uyg_gen = fs_gen; uyg_tara(); }
}
