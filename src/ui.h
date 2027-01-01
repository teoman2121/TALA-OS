/* Tema, ayarlar, tiklanabilir bolgeler, macOS tarzi bilesenler, metin duzenleyici */

/* ---- ayarlar ---- */
static struct {
    /* gorunum */
    int dark, auto_dark, accent, wall, contrast, reduce_motion, reduce_transp, invert, gray;
    /* ekran */
    int res_w, res_h, brightness, night, warmth, safe_blit, zoom_on, cursor_size;
    /* dock ve masaustu */
    int dock, magnify, magsize, autohide, min_effect, indicators, show_disk, reveal;
    int corner[4];
    /* girdi */
    int kb, mousekeys, natural, tracking, dclick, swap;
    /* zaman */
    int tz, h24, seconds, week_start, date_fmt;
    /* kilit, uyku, koruyucu */
    int autolock, sleep_after, saver_after, saver_style, big_clock;
    /* bildirim, odak, ekran suresi */
    int dnd, focus_sched, focus_from, focus_to, st_limit, notif_rem, notif_cal, notif_clock, notif_sys, notif_lock;
    /* menu cubugu, spotlight, duvar kagidi */
    int show_spot, show_cc, show_input, show_date, spot_apps, spot_files, spot_settings, spot_calc, shuffle;
    /* guvenlik, oturum */
    int lockdown, login_mask;
    int dil, kurulum, kayit, saat_oto; /* arayuz dili; kurulum ekrani gecildi; makine numarasi istendi; saat internetten */
    int ses, tekrar, gecikme; /* Linux kipi: ses duzeyi (yuzde); tus yineleme hizi ve gecikmesi 0..2 */
    CH user[32], computer[32], lockmsg[64];
    char pass_hash[65], salt[17];
} cfg;

enum { KB_TRQ, KB_US, KB_TRF };

static void cfg_defaults(void) {
    memset(&cfg, 0, sizeof cfg);
    cfg.dock = 56; cfg.magnify = 1; cfg.magsize = 96; cfg.indicators = 1; cfg.show_disk = 1;
    cfg.natural = 1; cfg.tracking = 5; cfg.dclick = 1; cfg.kb = KB_TRQ;
    cfg.tz = 3; cfg.h24 = 1; cfg.brightness = 100; cfg.warmth = 50; cfg.big_clock = 1;
    cfg.focus_from = 22; cfg.focus_to = 7;
    cfg.notif_rem = cfg.notif_cal = cfg.notif_clock = cfg.notif_sys = 1;
    cfg.show_spot = cfg.show_cc = cfg.show_input = cfg.show_date = 1;
    cfg.spot_apps = cfg.spot_files = cfg.spot_settings = cfg.spot_calc = 1;
    cfg.kayit = cfg.saat_oto = 1;
    cfg.ses = 60; cfg.tekrar = cfg.gecikme = 1;
    scpy(cfg.user, u"Kullanıcı", 32);
    scpy(cfg.computer, u"TALA", 32);
}

/* ---- tema ---- */
static struct {
    u32 bg, bg2, sidebar, toolbar, text, text2, text3, sep, ctl, ctlb, field, hover, menu, dock, card, accent, stripe;
} T;
static const u32 ACCENTS[8][2] = { /* acik, koyu */
    {0x007AFF, 0x0A84FF}, {0xAF52DE, 0xBF5AF2}, {0xFF2D55, 0xFF375F}, {0xFF3B30, 0xFF453A},
    {0xFF9500, 0xFF9F0A}, {0xFFC400, 0xFFD60A}, {0x34C759, 0x30D158}, {0x8E8E93, 0x8E8E93}};

/* dil paketi: \TALA\SYS\DIL\xx.TLD */
static int dil_yukle(DilPaket *p, const char *kod, u32 taban) {
    CH y[64] = u"\\TALA\\SYS\\DIL\\", k[8];
    u64 boy = 0;
    sfrom(k, kod, 8);
    scat(y, k, 64);
    scat(y, u".TLD", 64);
    if (p->b) { xfree((void *)p->b); p->b = NULL; }
    if (!fs_stat(y, &boy, NULL, NULL) || boy < sizeof(DilBas) || boy > 64u << 20) return 0;
    u8 *b = xalloc(boy);
    if (!b) return 0;
    const DilBas *h = (const DilBas *)b;
    u64 s = sizeof *h, harf, sek;
    if (fs_read(y, b, (int)boy) != (int)boy || h->imza != 0x314C4454u || h->nyazi != F_COUNT || h->nsekil > 0x1000) { xfree(b); return 0; }
    harf = s + (u64)h->nmetin * sizeof(DilMetin);
    sek = (harf + (u64)h->nharf * 2 + 3) & ~3ull;
    if (sek + (u64)h->nyazi * h->nsekil * sizeof(Glyph) > boy) { xfree(b); return 0; }
    p->m = (const DilMetin *)(b + s);
    p->harf = (const CH *)(b + harf);
    p->sekil = b + sek;
    p->pix = p->sekil + (u64)h->nyazi * h->nsekil * sizeof(Glyph);
    p->taban = taban;
    p->b = h;
    return 1;
}
static void dil_uygula(void) {
    static int ad_bakildi, yuklu = -1;
    if (!ad_bakildi) { ad_bakildi = 1; dil_yukle(&dil_ad, "ADLAR", 0xF000); }
    if (cfg.dil == yuklu) return;
    dil = 0;
    if (cfg.dil > 1) dil_yukle(&dil_p, DILLER[cfg.dil].kod, 0xE000);
    dil = yuklu = cfg.dil;
}
static void theme_apply(void) {
    if (yazi_tipleri) dil_uygula();
    int tr = cfg.reduce_transp;
    if (cfg.dark) {
        T.bg = RGB(0x1E1E1E); T.bg2 = RGB(0x1C1C1E); T.sidebar = RGBA(0x2C2C2E, tr ? 255 : 196);
        T.toolbar = RGB(0x282829); T.text = RGB(0xF2F2F4); T.text2 = RGB(0x9C9CA3); T.text3 = RGB(0x66666C);
        T.sep = RGBA(0xFFFFFF, 26); T.ctl = RGB(0x3D3D40); T.ctlb = RGBA(0xFFFFFF, 22); T.field = RGB(0x2F2F32);
        T.hover = RGBA(0xFFFFFF, 18); T.menu = RGBA(0x262628, tr ? 255 : 178); T.dock = RGBA(0x1C1C1E, tr ? 255 : 112);
        T.card = RGB(0x2A2A2C); T.stripe = RGBA(0xFFFFFF, 8);
    } else {
        T.bg = RGB(0xFFFFFF); T.bg2 = RGB(0xF4F4F6); T.sidebar = RGBA(0xEDEDF0, tr ? 255 : 200);
        T.toolbar = RGB(0xFBFBFC); T.text = RGB(0x1D1D1F); T.text2 = RGB(0x6E6E73); T.text3 = RGB(0xAEAEB4);
        T.sep = RGBA(0x000000, 24); T.ctl = RGB(0xFFFFFF); T.ctlb = RGBA(0x000000, 30); T.field = RGB(0xFFFFFF);
        T.hover = RGBA(0x000000, 14); T.menu = RGBA(0xF6F6F8, tr ? 255 : 184); T.dock = RGBA(0xF4F4F8, tr ? 255 : 104);
        T.card = RGB(0xFFFFFF); T.stripe = RGBA(0x000000, 7);
    }
    T.accent = RGB(ACCENTS[cfg.accent & 7][cfg.dark]);
    if (cfg.contrast) { /* kontrasti artir */
        T.text2 = cfg.dark ? RGB(0xD0D0D4) : RGB(0x3A3A3E);
        T.text3 = cfg.dark ? RGB(0xA8A8AE) : RGB(0x66666C);
        T.sep = cfg.dark ? RGBA(0xFFFFFF, 90) : RGBA(0x000000, 90);
        T.ctlb = cfg.dark ? RGBA(0xFFFFFF, 110) : RGBA(0x000000, 130);
    }
}

/* ---- tiklanabilir bolgeler ---- */
typedef struct { Rect r; int act, arg; } Hit;
typedef struct {
    Hit *h;
    int n, cap;
    int mx, my;      /* yuzeye gore fare (-10000: ustunde degil) */
    int has_caret;   /* yanip sonen imlec cizildi */
    int animating;   /* bilesen animasyonu suruyor */
    Rect trect[4];   /* metin alanlari (I imleci) */
    int ntext;
} Ui;
static Ui *U;

static void hit(int x, int y, int w, int h, int act, int arg) {
    if (U && U->n < U->cap) U->h[U->n++] = (Hit){{x, y, w, h}, act, arg};
}
static int hov(int x, int y, int w, int h) { return U && U->mx >= x && U->my >= y && U->mx < x + w && U->my < y + h; }
static int hit_find(const Ui *u, int x, int y) {
    for (int i = u->n - 1; i >= 0; i--)
        if (rhit(u->h[i].r, x, y)) return i;
    return -1;
}

/* yumusak gecis: v hedefe yaklasir; 1: hala hareket ediyor */
static int approach(float *v, float target, float k) {
    float d = target - *v;
    if (d == 0) return 0;
    if (cfg.reduce_motion || fabsf_(d) < 0.01f) *v = target;
    else *v += d * k;
    return 1;
}

/* ---- dugmeler ---- */
static void button(int x, int y, int w, int h, const CH *label, int primary, int act, int arg) {
    int over_ = hov(x, y, w, h);
    if (primary) {
        u32 c = over_ ? mixrgb(T.accent, RGB(0x000000), 0.08f) : T.accent;
        rgrad(x, y, w, h, 7, mixrgb(c, RGB(0xFFFFFF), 0.08f), c);
        text_c(FT(F_M13), x + w / 2, y + (h - lineh(FT(F_M13))) / 2, label, RGB(0xFFFFFF));
    } else {
        rrect(x, y + 1, w, h, 7, RGBA(0x000000, cfg.dark ? 40 : 18));
        rrect(x, y, w, h, 7, over_ ? mixrgb(T.ctl, T.text, 0.05f) : T.ctl);
        rline(x, y, w, h, 7, 1, T.ctlb);
        text_c(FT(F_R13), x + w / 2, y + (h - lineh(FT(F_R13))) / 2, label, T.text);
    }
    if (act) hit(x, y, w, h, act, arg);
}
/* arac cubugu simge dugmesi */
static void tool_btn(int x, int y, const char *s, int act, int arg, int enabled, int active) {
    if (enabled && (hov(x, y, 32, 28) || active)) rrect(x, y, 32, 28, 7, active ? RGBA(T.text & 0xFFFFFF, 28) : T.hover);
    sym(s, 18, x + 16, y + 14, enabled ? T.text2 : T.text3);
    if (enabled && act) hit(x, y, 32, 28, act, arg);
}

static float switch_pos[96];
static void toggle(int x, int y, int on, int key, int act, int arg) {
    float *p = &switch_pos[key % 96];
    if (approach(p, on ? 1.0f : 0.0f, 0.28f)) U->animating = 1;
    u32 off = cfg.dark ? RGB(0x56565A) : RGB(0xD9D9DE);
    rrect(x, y, 40, 22, 11, mixrgb(off, T.accent, *p));
    float kx = x + 11 + *p * 18;
    circle(kx, y + 12.2f, 10.2f, RGBA(0x000000, 40));
    circle(kx, y + 11, 9.5f, RGB(0xFFFFFF));
    hit(x - 4, y - 4, 48, 30, act, arg);
}

/* val: 0..1000 */
static void slider(int x, int y, int w, int val, int act, int arg) {
    int kx = x + 10 + (w - 20) * val / 1000;
    rrect(x, y + 9, w, 4, 2, cfg.dark ? RGB(0x4A4A4E) : RGB(0xD8D8DD));
    rrect(x, y + 9, kx - x, 4, 2, T.accent);
    circle(kx, y + 12.0f, 10.5f, RGBA(0x000000, 36));
    circle(kx, y + 11.0f, 10, RGB(0xFFFFFF));
    ring(kx, y + 11.0f, 10, 1, RGBA(0x000000, 28));
    if (act) hit(x, y, w, 22, act, arg);
}
static int slider_val(int x, int w, int mx) { return iclamp((mx - x - 10) * 1000 / imax(w - 20, 1), 0, 1000); }

static float seg_pos[32];
static void segmented(int x, int y, int w, int h, const CH *const *labels, int n, int sel, int key, int act) {
    float *p = &seg_pos[key % 32];
    if (approach(p, (float)sel, 0.3f)) U->animating = 1;
    int sw = w / n;
    rrect(x, y, w, h, 8, cfg.dark ? RGBA(0xFFFFFF, 20) : RGBA(0x000000, 16));
    int sx = x + iround(*p * sw);
    rrect(sx + 2, y + 3, sw - 4, h - 4, 6, RGBA(0x000000, 28));
    rrect(sx + 2, y + 2, sw - 4, h - 4, 6, cfg.dark ? RGB(0x68686E) : RGB(0xFFFFFF));
    for (int i = 0; i < n; i++) {
        const Font *f = FT(i == sel ? F_M13 : F_R13);
        text_c(f, x + i * sw + sw / 2, y + (h - lineh(f)) / 2, labels[i], T.text);
        if (act) hit(x + i * sw, y, sw, h, act, i);
    }
}

static void checkbox_round(int cx, int cy, int on, u32 col) {
    if (on) {
        circle(cx, cy, 9.5f, col);
        circle(cx, cy, 7.5f, T.bg);
        circle(cx, cy, 5.5f, col);
    } else ring(cx, cy, 9.5f, 1.5f, T.text3);
}

/* ---- metin duzenleyici ---- */
static CH clip_text[8192];
static int clip_len;

#define ED_LINES 2048
typedef struct {
    CH *b;
    int cap, len, cur, anc;
    int scroll;          /* ilk gorunen satir */
    u32 changes;         /* degisiklik sayaci */
    int multiline, secret;
    /* cizimde olusan yerlesim */
    int x, y, w, h, lh, font, nlines;
    u16 start[ED_LINES + 1];
    int follow;          /* imleci gorunur tut */
} Editor;

static void ed_init(Editor *e, CH *buf, int cap, int multiline) {
    e->b = buf; e->cap = cap; e->len = slen(buf); e->cur = e->anc = e->len;
    e->scroll = 0; e->changes = 0; e->multiline = multiline; e->secret = 0; e->follow = 1; e->nlines = 0;
}
static void ed_set(Editor *e, const CH *s) {
    scpy(e->b, s, e->cap);
    e->len = slen(e->b);
    e->cur = e->anc = e->len;
    e->scroll = 0;
    e->follow = 1;
}
static void ed_delete_sel(Editor *e) {
    int a = imin(e->cur, e->anc), b = imax(e->cur, e->anc);
    if (a == b) return;
    memmove(e->b + a, e->b + b, (u64)(e->len - b + 1) * 2);
    e->len -= b - a;
    e->cur = e->anc = a;
    e->changes++;
}
static void ed_insert(Editor *e, const CH *s, int n) {
    ed_delete_sel(e);
    n = imin(n, e->cap - 1 - e->len);
    if (n <= 0) return;
    memmove(e->b + e->cur + n, e->b + e->cur, (u64)(e->len - e->cur + 1) * 2);
    memcpy(e->b + e->cur, s, (u64)n * 2);
    e->len += n;
    e->cur += n;
    e->anc = e->cur;
    e->changes++;
}
static void ed_copy(Editor *e) {
    int a = imin(e->cur, e->anc), b = imax(e->cur, e->anc);
    if (a == b) return;
    clip_len = imin(b - a, 8191);
    memcpy(clip_text, e->b + a, (u64)clip_len * 2);
    clip_text[clip_len] = 0;
}
static int ed_line_of(const Editor *e, int pos) {
    int l = 0;
    while (l + 1 < e->nlines && e->start[l + 1] <= pos) l++;
    return l;
}
static int ed_cw(const Editor *e, int i) { return chw64(FT(e->font), e->secret ? u'•' : e->b[i]); }

/* satirlara bol */
static void ed_layout(Editor *e) {
    int n = 0, w = 0, last_space = -1;
    int maxw = e->w * 64;
    e->start[n++] = 0;
    for (int i = 0; i < e->len && n < ED_LINES; i++) {
        CH c = e->b[i];
        if (c == u'\n' && e->multiline) { e->start[n++] = i + 1; w = 0; last_space = -1; continue; }
        int cw = ed_cw(e, i);
        if (e->multiline && w + cw > maxw && i > e->start[n - 1]) {
            int br = last_space >= (int)e->start[n - 1] ? last_space + 1 : i;
            e->start[n++] = br;
            w = 0;
            for (int k = br; k < i; k++) w += ed_cw(e, k);
            last_space = -1;
        }
        if (c == u' ') last_space = i;
        w += cw;
    }
    e->nlines = n;
    e->start[n] = (u16)e->len;
}
static int ed_x_of(const Editor *e, int line, int pos) {
    int w = 0;
    for (int i = e->start[line]; i < pos && i < e->len; i++)
        if (e->b[i] != u'\n') w += ed_cw(e, i);
    return (w + 32) >> 6;
}
static int ed_pos_in_line(const Editor *e, int line, int px) {
    int a = e->start[line], b = line + 1 < e->nlines ? e->start[line + 1] : e->len;
    if (line + 1 < e->nlines && b > a && (e->b[b - 1] == u'\n' || e->b[b - 1] == u' ')) b--;
    int w = 0;
    for (int i = a; i < b; i++) {
        int cw = ed_cw(e, i);
        if (w + cw / 2 >= px * 64) return i;
        w += cw;
    }
    return b;
}
static int ed_index_at(const Editor *e, int px, int py) {
    if (!e->nlines) return e->len;
    int l = e->multiline ? iclamp(e->scroll + (py - e->y) / imax(e->lh, 1), 0, e->nlines - 1) : 0;
    return ed_pos_in_line(e, l, px - e->x + (e->multiline ? 0 : e->scroll));
}

/* x,y,w,h: metin alani */
static void ed_draw(Editor *e, int x, int y, int w, int h, int font, u32 col, int focused) {
    e->x = x; e->y = y; e->w = w - 2; e->h = h; e->font = font;
    const Font *f = FT(font);
    e->lh = lineh(f) + (e->multiline ? 4 : 0);
    ed_layout(e);
    int rows = imax(h / e->lh, 1);
    int cl = ed_line_of(e, e->cur);
    if (e->multiline) {
        if (e->follow) {
            if (cl < e->scroll) e->scroll = cl;
            if (cl >= e->scroll + rows) e->scroll = cl - rows + 1;
            e->follow = 0;
        }
        e->scroll = iclamp(e->scroll, 0, imax(e->nlines - 1, 0));
    } else {
        int cx = ed_x_of(e, 0, e->cur);
        if (cx - e->scroll > e->w) e->scroll = cx - e->w;
        if (cx < e->scroll) e->scroll = cx;
        if (ed_x_of(e, 0, e->len) < e->w) e->scroll = 0;
    }
    if (U && U->ntext < 4) U->trect[U->ntext++] = rect_(x - 6, y - 4, w + 12, h + 8);
    Rect old = clip_push(rect_(x - 2, y - 2, w + 4, h + 4));
    int sa = imin(e->cur, e->anc), sb = imax(e->cur, e->anc);
    int first = e->multiline ? e->scroll : 0;
    for (int l = first; l < e->nlines && l < first + rows + 1; l++) {
        int ly = y + (l - first) * e->lh;
        int a = e->start[l], b = l + 1 < e->nlines ? e->start[l + 1] : e->len;
        int lx = x - (e->multiline ? 0 : e->scroll);
        if (sa != sb && sb > a && sa < b + (l + 1 == e->nlines)) {
            int x0 = ed_x_of(e, l, imax(sa, a)), x1 = ed_x_of(e, l, imin(sb, b));
            if (sb > b) x1 += 6;
            fill(lx + x0, ly, imax(x1 - x0, 2), e->lh, RGBA(T.accent & 0xFFFFFF, focused ? 80 : 45));
        }
        int pen = lx * 64;
        for (int i = a; i < b; i++) {
            if (e->b[i] == u'\n') continue;
            CH ch = e->secret ? u'•' : e->b[i];
            const Glyph *g = glyph(f, ch);
            if (g->w) mask(((pen + 32) >> 6) + g->xoff, ly + (e->multiline ? 2 : 0) + g->yoff, f->pix + g->off, g->w, g->h, col);
            pen += g->adv;
        }
    }
    if (focused) {
        U->has_caret = 1;
        if ((now_us() / 530000) % 2 == 0 && cl >= first) {
            int cx = x + ed_x_of(e, cl, e->cur) - (e->multiline ? 0 : e->scroll);
            fill(cx, y + (cl - first) * e->lh + (e->multiline ? 1 : 0), 2, lineh(f) + (e->multiline ? 2 : 0), T.accent);
        }
    }
    clip_pop(old);
}

static int is_word(CH c) { return c != u' ' && c != u'\n' && c != u'\t' && c != u'.' && c != u','; }

/* 1: tus kullanildi */
static int ed_key(Editor *e, u16 sc, CH ch, CH raw, int shift, int alt, int cmd) {
    int moved = 0;
    if (cmd && raw) {
        CH r = fold(raw);
        if (r == u'a') { e->anc = 0; e->cur = e->len; return 1; }
        if (r == u'c') { ed_copy(e); return 1; }
        if (r == u'x') { ed_copy(e); ed_delete_sel(e); e->follow = 1; return 1; }
        if (r == u'v') {
            if (e->multiline) ed_insert(e, clip_text, clip_len);
            else for (int i = 0; i < clip_len; i++) if (clip_text[i] != u'\n') ed_insert(e, &clip_text[i], 1);
            e->follow = 1;
            return 1;
        }
        return 0;
    }
    if (ch == 8 || sc == 8) { /* geri sil / sil */
        if (e->cur == e->anc) {
            if (ch == 8 && e->cur > 0) {
                e->anc = e->cur - 1;
                if (alt) while (e->anc > 0 && is_word(e->b[e->anc - 1])) e->anc--;
            } else if (sc == 8 && e->cur < e->len) e->anc = e->cur + 1;
        }
        ed_delete_sel(e);
        e->follow = 1;
        return 1;
    }
    if (ch == 13) {
        if (!e->multiline) return 0;
        CH nl = u'\n';
        ed_insert(e, &nl, 1);
        e->follow = 1;
        return 1;
    }
    if (sc >= 1 && sc <= 6) {
        int l = ed_line_of(e, e->cur);
        if (sc == 4) { /* sol */
            if (cmd) e->cur = e->start[l];
            else if (alt) { while (e->cur > 0 && !is_word(e->b[e->cur - 1])) e->cur--; while (e->cur > 0 && is_word(e->b[e->cur - 1])) e->cur--; }
            else if (e->cur > 0) e->cur--;
        } else if (sc == 3) {
            if (cmd) e->cur = ed_pos_in_line(e, l, 100000);
            else if (alt) { while (e->cur < e->len && !is_word(e->b[e->cur])) e->cur++; while (e->cur < e->len && is_word(e->b[e->cur])) e->cur++; }
            else if (e->cur < e->len) e->cur++;
        } else if (sc == 1 || sc == 2) {
            if (!e->multiline) e->cur = sc == 1 ? 0 : e->len;
            else if (cmd) e->cur = sc == 1 ? 0 : e->len;
            else {
                int tl = l + (sc == 1 ? -1 : 1);
                if (tl < 0) e->cur = 0;
                else if (tl >= e->nlines) e->cur = e->len;
                else e->cur = ed_pos_in_line(e, tl, ed_x_of(e, l, e->cur));
            }
        } else if (sc == 5) e->cur = e->start[l];
        else if (sc == 6) e->cur = ed_pos_in_line(e, l, 100000);
        if (!shift) e->anc = e->cur;
        moved = 1;
    } else if (ch == 9 && e->multiline) {
        ed_insert(e, u"    ", 4);
        moved = 1;
    } else if (ch >= 32 && !cmd) {
        ed_insert(e, &ch, 1);
        moved = 1;
    }
    if (moved) e->follow = 1;
    return moved;
}
