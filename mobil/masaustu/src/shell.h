/* Masaustu kabugu: kirli bolgeler, paneller, menu cubugu, Dock, masaustu, kaplamalar */
static GOP *gop;
static u64 last_input_us;
static int locked;      /* 1: kilitli, 2: aciliyor, 3: kilitleniyor */
static int lock_redraw;
static int asleep;
static int saver_on;    /* ekran koruyucu */

/* -DTALA_BENCH: kare suresi olcumu (yalnizca gelistirme; normal derlemede bos) */
#ifdef TALA_BENCH
static u64 bench_paint, bench_compose, bench_present;
#define BENCH_BEGIN(v) u64 v = now_us()
#define BENCH_END(acc, v) ((acc) += now_us() - (v))
#else
#define BENCH_BEGIN(v) ((void)0)
#define BENCH_END(acc, v) ((void)0)
#endif

/* ================= kirli bolgeler ================= */
static Rect drects[32];
static int ndr;

static void dirty(Rect r) {
    r = rinter(r, rect_(0, 0, W, H));
    if (rempty(r)) return;
    for (int i = 0; i < ndr; i++) {
        Rect u = runion(drects[i], r);
        if ((i64)u.w * u.h <= (i64)drects[i].w * drects[i].h + (i64)r.w * r.h + 40000) { drects[i] = u; return; }
    }
    if (ndr == 32) {
        for (int i = 1; i < ndr; i++) drects[0] = runion(drects[0], drects[i]);
        ndr = 1;
    }
    drects[ndr++] = r;
}
static void dirty_all(void) { ndr = 0; drects[ndr++] = rect_(0, 0, W, H); }
static void dirty_win(Win *w) { dirty(rgrow(w->f, 60)); }
static float mb_show = 1;   /* menu cubugu: tam ekranda 0, imlec uste degince iner */
static int dock_reserved(void) { return cfg.autohide ? 6 : cfg.dock + 22; }
static float dock_show = 1; /* otomatik gizlemede 0: gizli */
static Rect dock_area(void) { int h = imax(cfg.magsize, cfg.dock) + 90; return rect_(0, H - h, W, h); }
static void dirty_dock(void) { dirty(dock_area()); }

/* ================= paneller (buzlu cam yuzeyler) ================= */
#define PHITS 128
typedef struct {
    Rect r;
    u32 *mem;
    int cap;
    Surf s;
    Hit hits[PHITS];
    Ui ui;
    int open, closing, redraw, radius;
    float t;
} Panel;

static void panel_size(Panel *p, Rect r) {
    int need = r.w * r.h;
    if (need > p->cap) {
        xfree(p->mem);
        p->mem = xalloc((u64)need * 4);
        p->cap = need;
    }
    dirty(rgrow(p->r, 48));
    p->r = r;
    p->s = surf(p->mem, r.w, r.h);
    p->redraw = 1;
    dirty(rgrow(r, 48));
}
static void panel_open(Panel *p, Rect r, int radius) {
    p->ui.h = p->hits;
    p->ui.cap = PHITS;
    p->ui.mx = p->ui.my = -10000;
    p->ui.n = 0;
    p->radius = radius;
    panel_size(p, r);
    p->open = 1;
    p->closing = 0;
    p->t = cfg.reduce_motion ? 1 : 0;
}
static void panel_close(Panel *p) {
    if (p->open) p->closing = 1;
    dirty(rgrow(p->r, 48));
}
static int panel_live(const Panel *p) { return p->open && !p->closing; }
static int panel_anim(Panel *p, float k) {
    if (!p->open) return 0;
    int moving = approach(&p->t, p->closing ? 0 : 1, k);
    if (moving) dirty(rgrow(p->r, 60));
    if (p->closing && p->t <= 0.01f) {
        p->open = 0;
        dirty(rgrow(p->r, 60));
    }
    return moving;
}
typedef void (*PanelDraw)(Panel *);
static void panel_render(Panel *p, PanelDraw draw) {
    if (!p->open || !p->redraw || !p->mem) return;
    p->redraw = 0;
    Surf *old = G;
    G = &p->s;
    clip_reset(G);
    memset(p->mem, 0, (u64)p->r.w * p->r.h * 4);
    U = &p->ui;
    U->n = 0;
    U->animating = 0;
    U->has_caret = 0;
    draw(p);
    if (U->animating) p->redraw = 1;
    U = NULL;
    G = old;
    dirty(rgrow(p->r, 48));
}
static void panel_compose(Panel *p, int dx, int dy, u32 tint) {
    if (!p->open || !p->mem) return;
    int a = (int)(255 * fclamp(p->t, 0, 1));
    Rect q = rect_(p->r.x + dx, p->r.y + dy, p->r.w, p->r.h);
    shadow(q, p->radius, 30, 10, 90 * a / 255);
    backdrop(&back, q, p->radius, tint, a);
    blit(q.x, q.y, p->mem, q.w, q.h, a);
    rline(q.x, q.y, q.w, q.h, p->radius, 1, cfg.dark ? RGBA(0xFFFFFF, 34 * a / 255) : RGBA(0x000000, 28 * a / 255));
}
/* panel icindeki tiklama; -1: disarida */
static int panel_hit(Panel *p, int x, int y) {
    if (!panel_live(p) || !rhit(p->r, x, y)) return -1;
    int h = hit_find(&p->ui, x - p->r.x, y - p->r.y);
    return h < 0 ? -2 : h;
}
static void panel_hover(Panel *p, int x, int y) {
    if (!p->open) return;
    int inside = rhit(p->r, x, y);
    int ox = p->ui.mx, oy = p->ui.my;
    int before = hit_find(&p->ui, ox, oy);
    p->ui.mx = inside ? x - p->r.x : -10000;
    p->ui.my = inside ? y - p->r.y : -10000;
    if (hit_find(&p->ui, p->ui.mx, p->ui.my) != before) p->redraw = 1;
}

/* ================= duvar kagidi ================= */
static u32 *wall_px, *wall_old;
static float wall_fade = 1;

static void wallpaper_load(int i, u32 *dst) {
    CH path[64];
    fmt(path, 64, u"\\TALA\\SYS\\WALL%d.BIN", i);
    u64 need = 1920ULL * 1080 * 4;
    u64 sz = 0;
    u32 *p = (i < nwall && wall_from_mac) ? fs_load(path, &sz) : NULL;
    if (p && sz == need) {
        for (int y = 0; y < H; y++) {
            const u32 *s = p + (u64)(y * 1080 / H) * 1920;
            u32 *d = dst + (u64)y * W;
            if (W == 1920) memcpy(d, s, W * 4);
            else for (int x = 0; x < W; x++) d[x] = s[x * 1920 / W];
        }
    } else if (!wall_from_mac) wall_generate(i, dst, W, H);
    else {
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++) dst[(u64)y * W + x] = lerp32(RGB(0x1D4E89), RGB(0x0B132B), (u32)(y * 256 / H));
    }
    xfree(p);
}
/* duvar kagidinin guclu bulanik hali (tek geciste: once kucult, 7 kez bulaniklastir, buyut) */
static void strong_blur(u32 *out, u32 tint) {
    Surf src = surf(wall_px, W, H), dst = surf(out, W, H);
    Surf *old = G;
    G = &dst;
    blur_sat = 5;
    backdrop_n(&src, rect_(0, 0, W, H), 0, tint, 255, 7);
    blur_sat = 7;
    G = old;
}
static void make_blur_wall(void) { strong_blur(blur_wall, 0); }
static u32 *blur_from, *blur_to; /* duvar kagidi gecisi */
/* wall_fade ilerledikce eski bulanik goruntuden yenisine */
static void blur_crossfade(void) {
    u64 n = (u64)W * H;
    if (wall_fade >= 1) { memcpy(blur_wall, blur_to, n * 4); return; }
    u32 t = (u32)(wall_fade * 256);
    for (u64 i = 0; i < n; i++) blur_wall[i] = lerp32(blur_from[i], blur_to[i], t);
}
static const u32 *wallpaper_pixels(void) { return wall_px; }
static void set_wallpaper(int i) {
    if (i == cfg.wall || i < 0 || i >= nwall) return;
    memcpy(wall_old, wall_px, (u64)W * H * 4);
    memcpy(blur_from, blur_wall, (u64)W * H * 4);
    cfg.wall = i;
    wallpaper_load(i, wall_px);
    strong_blur(blur_to, 0);
    wall_fade = cfg.reduce_motion ? 1 : 0;
    if (wall_fade >= 1) memcpy(blur_wall, blur_to, (u64)W * H * 4);
    settings_changed();
}
static void draw_wallpaper(void) {
    for (int y = G->y0; y < G->y1; y++) {
        u32 *d = G->px + (u64)y * G->pitch + G->x0;
        const u32 *s = wall_px + (u64)y * W + G->x0;
        int n = G->x1 - G->x0;
        if (wall_fade >= 1) memcpy(d, s, (u64)n * 4);
        else {
            const u32 *o = wall_old + (u64)y * W + G->x0;
            u32 t = (u32)(wall_fade * 256);
            for (int i = 0; i < n; i++) d[i] = lerp32(o[i], s[i], t);
        }
    }
}

/* ================= masaustu ================= */
static Ent *desk;
static int ndesk, dsel = -1, trash_count;
static u32 desk_gen;
static const CH DESKTOP_DIR[] = u"\\Masaüstü";
static const CH TRASH_DIR[] = u"\\TALA\\TRASH";

static void desk_refresh(void) {
    if (desk_gen == fs_gen) return;
    desk_gen = fs_gen;
    ndesk = fs_list(DESKTOP_DIR, desk, 60);
    static Ent *tmp;
    if (!tmp) tmp = xalloc(sizeof(Ent) * 128);
    trash_count = tmp ? fs_list(TRASH_DIR, tmp, 128) : 0;
    dsel = -1;
    dirty(rect_(W - 520, MENU_H, 520, H - MENU_H));
    dirty_dock();
}
static int desk_count(void) { return ndesk + (cfg.show_disk ? 1 : 0); }
static Rect desk_rect(int i) {
    int rows = imax((H - MENU_H - dock_reserved() - 20) / 106, 1);
    return rect_(W - 108 - (i / rows) * 104, MENU_H + 12 + (i % rows) * 106, 100, 104);
}
static int desk_hit(int x, int y) {
    for (int i = 0; i < desk_count(); i++)
        if (rhit(desk_rect(i), x, y)) return i;
    return -1;
}
static const CH *ext_of(const CH *name) {
    const CH *e = NULL;
    for (; *name; name++)
        if (*name == u'.') e = name + 1;
    return e ? e : u"";
}
static int is_text_ext(const CH *e) {
    static const CH *t[] = {u"txt", u"md", u"log", u"nsh", u"csv", u"cfg", u"ini", u"c", u"h", u"json"};
    for (int i = 0; i < 10; i++)
        if (!sicmp(e, t[i])) return 1;
    return 0;
}
static int file_icon(const CH *name, int dir) {
    if (dir) return IC_FOLDER;
    int ai = dosya_ikonu(name);
    if (ai >= 0) return ai;
    const CH *e = ext_of(name);
    if (!sicmp(e, u"bmp")) return IC_IMGDOC;
    if (!sicmp(e, u"efi")) return IC_EXEC;
    if (windows_dosyasi(name)) return IC_WINEXE;
    return IC_DOC;
}
/* iki satirlik ikon etiketi */
static void label2(int cx, int y, int maxw, const CH *s, u32 col, int shadowed, u32 pill) {
    const Font *f = FT(F_R13);
    CH a[96];
    scpy(a, s, 96);
    const CH *rest = NULL;
    if (textw(f, s) > maxw) {
        int w = 0, i = 0, cut = -1;
        for (; a[i] && ((w + chw64(f, a[i])) >> 6) <= maxw; i++) {
            w += chw64(f, a[i]);
            if (a[i] == u' ' || a[i] == u'-' || a[i] == u'_' || a[i] == u'.') cut = i + 1;
        }
        if (cut <= 0) cut = i;
        rest = s + cut;
        a[cut] = 0;
    }
    int lh = 16;
    if (pill) {
        int w1 = textw(f, a), w2 = rest ? imin(textw(f, rest), maxw) : 0;
        rrect(cx - w1 / 2 - 5, y - 1, w1 + 10, 18, 5, pill);
        if (rest) rrect(cx - w2 / 2 - 5, y + lh - 1, w2 + 10, 18, 5, pill);
        shadowed = 0;
    }
    if (shadowed) {
        text_c(f, cx, y + 1, a, RGBA(0x000000, 150));
        if (rest) text_cfit(f, cx, y + lh + 1, maxw, rest, RGBA(0x000000, 150));
    }
    text_c(f, cx, y, a, col);
    if (rest) text_cfit(f, cx, y + lh, maxw, rest, col);
}
static void draw_desktop(void) {
    for (int i = 0; i < desk_count(); i++) {
        Rect r = desk_rect(i);
        if (rempty(rinter(r, clip_get()))) continue;
        int disk = cfg.show_disk && i == 0;
        int k = i - (cfg.show_disk ? 1 : 0);
        const CH *name = disk ? u"TALA HD" : desk[k].name;
        int ic = disk ? IC_DISK : file_icon(desk[k].name, desk[k].dir);
        if (dsel == i) rrect(r.x + 14, r.y, 72, 70, 8, RGBA(0x000000, 60));
        icon(ic, r.x + 18, r.y + 3, 64, 255);
        label2(r.x + 50, r.y + 72, 94, name, RGB(0xFFFFFF), 1, dsel == i ? T.accent : 0);
    }
}

/* ================= takvim ikonu (bugunun tarihi) ================= */
static void calendar_icon(float x, float y, float s, int op) {
    int bx = (int)(x + s * 0.085f), by = (int)(y + s * 0.085f), bs = (int)(s * 0.83f);
    u32 k = op > 255 ? 255 : op;
    rrect(bx, by + imax(bs / 40, 1), bs, bs, bs * 23 / 100, RGBA(0x000000, 45 * k / 255));
    rgrad(bx, by, bs, bs, bs * 23 / 100, RGBA(0xFFFFFF, k), RGBA(0xF0F0F3, k));
    CH num[4];
    fmt(num, 4, u"%d", now_t.day);
    int cx = bx + bs / 2;
    if (s < 26) {
        fill(bx + 2, by + bs / 5, bs - 4, imax(bs / 6, 2), RGBA(0xFF3B30, k));
        return;
    }
    if (s < 48) {
        text_c(FT(F_S13), cx, by + (bs - lineh(FT(F_S13))) / 2, num, RGBA(0x1D1D1F, k));
        return;
    }
    const Font *mf = FT(s < 90 ? F_M11 : F_S15), *nf = FT(s < 90 ? F_B28 : F_L44);
    int total = lineh(mf) + lineh(nf) - (s < 90 ? 8 : 10);
    int ty = by + (bs - total) / 2;
    text_c(mf, cx, ty, AY_K((now_t.month + 11) % 12), RGBA(0xFF3B30, k));
    text_c(nf, cx, ty + lineh(mf) - (s < 90 ? 5 : 7), num, RGBA(0x1D1D1F, k));
}

/* ================= Dock ================= */
typedef struct { int kind, app, win; float x, size; } DItem; /* kind 0 uygulama, 1 ayirac, 2 kucuk pencere, 3 cop */
static DItem ditems[48];
static int nditems;
static float dock_mag;
static int dock_hover = -1;
static u64 bounce_t[APP_MAX];
static Rect dock_bg;

static void launch_bounce(int app) {
    if (!cfg.reduce_motion) bounce_t[app] = now_us();
    dirty_dock();
}
static void dock_layout(void) {
    static const int pinned[] = {APP_FINDER, APP_APPS, APP_BROWSER, APP_STORE, APP_NOTES, APP_CALC, APP_CALENDAR, APP_REMINDERS, APP_CLOCK,
                                 APP_PHOTOS, APP_PREVIEW, APP_TEXTEDIT, APP_FREEFORM, APP_CHESS, APP_ACTIVITY,
                                 APP_TERMINAL, APP_SETTINGS};
    int n = 0;
    for (int i = 0; i < 17; i++) {
        ditems[n++] = (DItem){0, pinned[i], -1, 0, 0};
        for (int a = APP_COUNT; a < napp && pinned[i] == APP_STORE; a++) /* Steam ve Heroic kuruluysa hep Dock'ta */
            if (APPS[a].name && uyg_sabit(a)) ditems[n++] = (DItem){0, a, -1, 0, 0};
    }
    if (app_window_count(APP_DESTEK)) ditems[n++] = (DItem){0, APP_DESTEK, -1, 0, 0};
    if (app_window_count(APP_STICKIES)) ditems[n++] = (DItem){0, APP_STICKIES, -1, 0, 0};
    for (int a = APP_DISARI; a < napp && n < 34; a++) /* calisan Linux uygulamalari */
        if (APPS[a].name && !uyg_sabit(a) && (app_window_count(a) || bounce_t[a])) ditems[n++] = (DItem){0, a, -1, 0, 0};
    ditems[n++] = (DItem){1, -1, -1, 0, 0};
    for (int i = 0; i < MAXWIN && n < 46; i++)
        if (wins[i].used && wins[i].minimized) ditems[n++] = (DItem){2, wins[i].app, i, 0, 0};
    ditems[n++] = (DItem){3, -1, -1, 0, 0};
    nditems = n;

    float base = (float)cfg.dock, gap = 6;
    float total = 0;
    for (int i = 0; i < n; i++) total += ditems[i].kind == 1 ? 12 : base + gap;
    /* ekrana sigmiyorsa kucult */
    if (total > W - 40) { base = base * (W - 40) / total; total = W - 40; }
    float magmax = cfg.magnify ? (float)cfg.magsize : base;
    float x = (W - total) / 2;
    float sum = 0;
    for (int i = 0; i < n; i++) {
        float iw = ditems[i].kind == 1 ? 12 : base + gap;
        float c = x + iw / 2;
        x += iw;
        float s = base;
        if (ditems[i].kind != 1 && dock_mag > 0.001f) {
            float d = fabsf_(ptr_fx - c) / (base * 2.6f);
            if (d < 1) {
                float f = fcos_(d * 1.5707963f);
                s = base + (magmax - base) * dock_mag * f * f;
            }
        }
        ditems[i].size = ditems[i].kind == 1 ? 12 : s;
        sum += ditems[i].kind == 1 ? 12 : s + gap;
    }
    x = (W - sum) / 2;
    for (int i = 0; i < n; i++) {
        float iw = ditems[i].kind == 1 ? 12 : ditems[i].size + gap;
        ditems[i].x = x + (ditems[i].kind == 1 ? 0 : gap / 2);
        x += iw;
    }
    int bh = (int)base + 14;
    int hide = (int)((1 - dock_show) * (bh + 14));
    dock_bg = rect_((int)((W - sum) / 2) - 8, H - bh - 6 + hide, (int)sum + 16, bh);
}
static void dock_min_target(Win *w, int *tx, int *ty) {
    float mag = dock_mag;
    dock_mag = 0;
    dock_layout();
    dock_mag = mag;
    *tx = W / 2;
    *ty = H - cfg.dock / 2 - 13;
    for (int i = 0; i < nditems; i++)
        if (ditems[i].kind == 2 && ditems[i].win == win_index(w)) *tx = (int)(ditems[i].x + ditems[i].size / 2);
}
static float bounce_offset(int app) {
    if (!bounce_t[app]) return 0;
    float e = (now_us() - bounce_t[app]) / 480000.0f;
    if (e >= 3) return 0;
    float f = e - (int)e;
    return 4 * f * (1 - f) * cfg.dock * 0.45f;
}
static void draw_dock(void) {
    dock_layout();
    Rect area = dock_area();
    if (dock_bg.y >= H || rempty(rinter(area, clip_get()))) return;
    shadow(dock_bg, 20, 26, 8, 70);
    backdrop(&back, dock_bg, 20, T.dock, 255);
    rline(dock_bg.x, dock_bg.y, dock_bg.w, dock_bg.h, 20, 1, cfg.dark ? RGBA(0xFFFFFF, 40) : RGBA(0xFFFFFF, 120));
    int bottom = dock_bg.y + dock_bg.h - 9;
    for (int i = 0; i < nditems; i++) {
        DItem *d = &ditems[i];
        if (d->kind == 1) {
            fill((int)d->x + 6, dock_bg.y + 10, 1, dock_bg.h - 20, cfg.dark ? RGBA(0xFFFFFF, 60) : RGBA(0x000000, 50));
            continue;
        }
        float s = d->size, x = d->x, y = bottom - s - (d->kind == 0 ? bounce_offset(d->app) : 0);
        int op = dock_hover == i && (mouse_btn & 1) ? 190 : 255;
        if (d->kind == 0) {
            icon_f(APPS[d->app].icon, x, y, s, op);
            if (cfg.indicators && app_window_count(d->app))
                circle(x + s / 2, (float)(dock_bg.y + dock_bg.h - 4), 2.2f, cfg.dark ? RGBA(0xFFFFFF, 200) : RGBA(0x000000, 170));
        } else if (d->kind == 2) {
            Win *w = &wins[d->win];
            float k = (float)w->f.h / w->f.w;
            float ww = s * 0.92f, hh = ww * k;
            if (hh > s * 0.92f) { hh = s * 0.92f; ww = hh / k; }
            blit_scaled(x + (s - ww) / 2, y + (s - hh) / 2, ww, hh, w->mem, w->f.w, w->f.h, w->f.w, 255);
            icon_f(APPS[w->app].icon, x + s * 0.55f, y + s * 0.55f, s * 0.45f, 255);
        } else icon_f(trash_count ? IC_TRASHFULL : IC_TRASH, x, y, s, op);
    }
    if (dock_hover >= 0 && dock_hover < nditems && ditems[dock_hover].kind != 1) {
        DItem *d = &ditems[dock_hover];
        const CH *name = d->kind == 0 ? APPS[d->app].name : d->kind == 2 ? wins[d->win].title : u"Çöp Sepeti";
        const Font *f = FT(F_R13);
        int tw = textw(f, name) + 20;
        int cx = (int)(d->x + d->size / 2), y = (int)(bottom - d->size) - 38;
        Rect b = rect_(cx - tw / 2, y, tw, 26);
        shadow(b, 7, 12, 4, 80);
        backdrop(&back, b, 7, cfg.dark ? RGBA(0x2A2A2C, 200) : RGBA(0xF4F4F6, 210), 255);
        rline(b.x, b.y, b.w, b.h, 7, 1, cfg.dark ? RGBA(0xFFFFFF, 40) : RGBA(0x000000, 30));
        text_c(f, cx, y + 5, name, T.text);
    }
}
static int dock_item_at(int x, int y) {
    if (y < dock_bg.y - (int)(cfg.magsize * dock_mag) || !(x >= dock_bg.x && x < dock_bg.x + dock_bg.w)) return -1;
    if (y < dock_bg.y - 4 && dock_mag < 0.3f) return -1;
    for (int i = 0; i < nditems; i++) {
        DItem *d = &ditems[i];
        if (d->kind != 1 && x >= d->x - 3 && x < d->x + d->size + 3 && y >= dock_bg.y + dock_bg.h - 9 - (int)d->size - 4) return i;
    }
    return -1;
}

/* ================= menu cubugu ================= */
enum { MB_NONE = -1, MB_LOGO, MB_APP, MB_FILE, MB_EDIT, MB_VIEW, MB_WINDOW, MB_HELP, MB_CC, MB_SPOT, MB_CLOCK, MB_INPUT };
static Panel menubar;
static int menu_open = MB_NONE;
static int menu_from_dock; /* acik menu Dock'a ait: gizli Dock acik kalir */
static int mb_x[12], mb_w[12];

static const CH *active_name(void) {
    Win *w = win_active();
    return w ? APPS[w->app].name : u"Finder";
}
static void menubar_draw(Panel *p) {
    u32 ink = cfg.dark ? RGB(0xFFFFFF) : RGB(0x111113);
    int cy = MENU_H / 2;
    static const CH *titles[] = {u"", u"", u"Dosya", u"Düzen", u"Görüntü", u"Pencere", u"Yardım"};
    int x = 10;
    for (int i = MB_LOGO; i <= MB_HELP; i++) {
        const Font *f = FT(i == MB_APP ? F_S14 : F_R14);
        const CH *label = i == MB_APP ? active_name() : titles[i];
        int wd = i == MB_LOGO ? 36 : textw(f, label) + 20;
        mb_x[i] = x;
        mb_w[i] = wd;
        if (menu_open == i) rrect(x, 3, wd, MENU_H - 6, 5, cfg.dark ? RGBA(0xFFFFFF, 46) : RGBA(0x000000, 26));
        if (i == MB_LOGO) logo(16, x + wd / 2, cy, ink);
        else text(f, x + 10, (MENU_H - lineh(f)) / 2, label, ink);
        hit(x, 0, wd, MENU_H, 1, i);
        x += wd;
    }
    CH date[64], t[24];
    clock_text(t, 24, now_t, cfg.seconds);
    int wd = weekday(now_t.year, now_t.month, now_t.day);
    if (!cfg.show_date) scpy(date, t, 64);
    else if (cfg.date_fmt) fmt(date, 64, u"%s %02d.%02d  %s", GUN_K(wd), now_t.day, now_t.month, t);
    else fmt(date, 64, u"%s %d %s  %s", GUN_K(wd), now_t.day, AY_K(now_t.month - 1), t);
    const Font *f = FT(F_M13);
    int rx = p->r.w - 14;
    int dw = textw(f, date);
    mb_x[MB_CLOCK] = rx - dw - 8;
    mb_w[MB_CLOCK] = dw + 16;
    rx -= dw + 8;
    int want[] = {cfg.show_cc, cfg.show_spot, cfg.show_input}, ids[] = {MB_CC, MB_SPOT, MB_INPUT};
    for (int k = 0; k < 3; k++) {
        mb_w[ids[k]] = want[k] ? 32 : 0;
        mb_x[ids[k]] = rx - 34;
        if (want[k]) rx -= 35;
    }
    for (int i = MB_CC; i <= MB_INPUT; i++) {
        if (!mb_w[i]) continue;
        if (menu_open == i) rrect(mb_x[i], 3, mb_w[i], MENU_H - 6, 5, cfg.dark ? RGBA(0xFFFFFF, 46) : RGBA(0x000000, 26));
        hit(mb_x[i], 0, mb_w[i], MENU_H, 1, i);
    }
    text(f, mb_x[MB_CLOCK] + 8, (MENU_H - lineh(f)) / 2, date, ink);
    if (cfg.show_cc) sym("cc", 13, mb_x[MB_CC] + 16, cy, ink);
    if (cfg.show_spot) sym("search", 13, mb_x[MB_SPOT] + 16, cy, ink);
    if (cfg.show_input) {
        rline(mb_x[MB_INPUT] + 4, cy - 8, 24, 16, 4, 1, ink);
        text_c(FT(F_M11), mb_x[MB_INPUT] + 16, cy - lineh(FT(F_M11)) / 2,
               cfg.kb == KB_US ? u"US" : cfg.kb == KB_TRF ? u"F" : u"TR", ink);
    }
    if (effective_dnd()) { rx -= 18; sym("moon", 13, rx, cy, ink); rx -= 8; }
    if (cfg.lockdown) { rx -= 20; sym("shield", 13, rx + 4, cy, RGB(0xFF9F0A)); }
}
static void dirty_menubar(void) {
    menubar.redraw = 1;
    dirty(rect_(0, 0, W, MENU_H));
}
static void draw_menubar_layer(void) {
    int y = -(int)((1 - mb_show) * MENU_H + 0.5f);
    Rect r = rect_(0, y, W, MENU_H);
    if (y <= -MENU_H || rempty(rinter(r, clip_get()))) return;
    backdrop(&back, r, 0, cfg.dark ? RGBA(0x1C1C1E, cfg.reduce_transp ? 255 : 90) : RGBA(0xF6F6F8, cfg.reduce_transp ? 255 : 90), 255);
    blit(0, y, menubar.mem, W, MENU_H, 255);
}

/* ================= acilir menuler ================= */
static Panel menup;
static Menu cur_menu;
static int menu_sel = -1;

static void menu_draw(Panel *p) {
    int y = 6;
    for (int i = 0; i < cur_menu.n; i++) {
        Item *it = &cur_menu.it[i];
        if (it->flags & MI_SEP) {
            fill(12, y + 4, p->r.w - 24, 1, T.sep);
            y += 9;
            continue;
        }
        int off = it->flags & MI_OFF;
        int on = i == menu_sel && !off;
        if (on) rrect(6, y, p->r.w - 12, 22, 5, T.accent);
        u32 c = off ? T.text3 : on ? RGB(0xFFFFFF) : T.text;
        if (it->flags & MI_CHECK) sym("check", 13, 16, y + 11, c);
        const Font *f = FT(F_R13);
        text(f, 26, y + (22 - lineh(f)) / 2, it->label, c);
        if (it->sc) text_r(f, p->r.w - 14, y + (22 - lineh(f)) / 2, it->sc, off ? T.text3 : on ? RGB(0xFFFFFF) : T.text2);
        if (!off) hit(6, y, p->r.w - 12, 22, 1, i);
        y += 22;
    }
}
static void popup_menu(int x, int y, Menu *m, int up) {
    cur_menu = *m;
    int wd = 180, ht = 12;
    for (int i = 0; i < m->n; i++) {
        if (m->it[i].flags & MI_SEP) { ht += 9; continue; }
        ht += 22;
        int w = textw(FT(F_R13), m->it[i].label) + 50 + (m->it[i].sc ? textw(FT(F_R13), m->it[i].sc) + 24 : 0);
        wd = imax(wd, w);
    }
    if (up) y -= ht;
    x = iclamp(x, 4, W - wd - 4);
    y = iclamp(y, MENU_H, H - ht - 4);
    menu_sel = -1;
    menu_from_dock = 0;
    panel_open(&menup, rect_(x, y, wd, ht), 9);
    menup.t = 0.9f;
}
static void menu_close(void) {
    panel_close(&menup);
    if ((menu_open >= MB_LOGO && menu_open <= MB_HELP) || menu_open == MB_INPUT) { menu_open = MB_NONE; dirty_menubar(); }
}
static void build_menu(int which, Menu *m) {
    memset(m, 0, sizeof *m);
    Win *w = win_active();
    const App *a = w ? &APPS[w->app] : NULL;
    static Menu file, edit, view;
    memset(&file, 0, sizeof file);
    memset(&edit, 0, sizeof edit);
    memset(&view, 0, sizeof view);
    if (w && a->menus) a->menus(w, &file, &edit, &view);
    int nowin = w ? 0 : MI_OFF;
    if (which == MB_LOGO) {
        menu_add(m, u"Bu Bilgisayar Hakkında", C_ABOUT_PC, NULL, 0);
        menu_sep(m);
        menu_add(m, u"Sistem Ayarları…", C_SETTINGS, u"⌘,", 0);
        menu_add(m, u"Görev Yöneticisi…", C_TASKS, u"⌥⌘Esc", 0);
        menu_sep(m);
        menu_add(m, u"Uyku", C_SLEEP, NULL, 0);
        menu_add(m, u"Yeniden Başlat…", C_RESTART, NULL, 0);
        menu_add(m, u"Bilgisayarı Kapat…", C_SHUTDOWN, NULL, 0);
        menu_sep(m);
        menu_add(m, u"Ekranı Kilitle", C_LOCK, u"⌘L", 0);
    } else if (which == MB_APP) {
        static CH about[64];
        fmt(about, 64, u"%s Hakkında", active_name());
        menu_add(m, about, C_ABOUT_APP, NULL, 0);
        menu_sep(m);
        menu_add(m, u"Gizle", C_HIDE, u"⌘H", nowin);
        menu_add(m, u"Diğerlerini Gizle", C_HIDE_OTHERS, NULL, nowin);
        menu_sep(m);
        menu_add(m, u"Çık", C_QUIT, u"⌘Q", w && w->app != APP_FINDER ? 0 : MI_OFF);
    } else if (which == MB_FILE) {
        if (w && file.n) *m = file;
        else {
            menu_add(m, u"Yeni Pencere", C_NEW, u"⌘N", 0);
            menu_add(m, u"Yeni Klasör", C_DESK_NEWFOLDER, u"⇧⌘N", w ? MI_OFF : 0);
        }
        menu_sep(m);
        menu_add(m, u"Pencereyi Kapat", C_CLOSE, u"⌘W", nowin);
    } else if (which == MB_EDIT) {
        if (edit.n) *m = edit;
        else {
            menu_add(m, u"Geri Al", C_UNDO, u"⌘Z", MI_OFF);
            menu_sep(m);
            menu_add(m, u"Kes", C_CUT, u"⌘X", nowin);
            menu_add(m, u"Kopyala", C_COPY, u"⌘C", nowin);
            menu_add(m, u"Yapıştır", C_PASTE, u"⌘V", nowin | (clip_len ? 0 : MI_OFF));
            menu_add(m, u"Tümünü Seç", C_SELALL, u"⌘A", nowin);
        }
    } else if (which == MB_VIEW) {
        if (view.n) { *m = view; menu_sep(m); }
        menu_add(m, w && w->zoomed ? u"Büyütmeden Çık" : u"Pencereyi Büyüt", C_ZOOM, u"⌃⌘F", w && !w->no_resize ? 0 : MI_OFF);
        menu_add(m, u"Masaüstünü Göster", C_SHOW_DESKTOP, u"F11", 0);
        menu_add(m, u"Uygulamalar", C_LAUNCHPAD, u"F4", 0);
    } else if (which == MB_WINDOW) {
        menu_add(m, u"Küçült", C_MINIMIZE, u"⌘M", nowin);
        menu_add(m, u"Büyüt", C_ZOOM, NULL, w && !w->no_resize ? 0 : MI_OFF);
        menu_sep(m);
        menu_add(m, u"Mission Control", C_MISSION, u"F3", 0);
        menu_add(m, u"Sonraki Pencere", C_NEXTWIN, u"⌘`", nz > 1 ? 0 : MI_OFF);
        menu_sep(m);
        static CH names[8][96];
        int k = 0;
        for (int z = nz - 1; z >= 0 && k < 7 && m->n < 17; z--) {
            Win *o = &wins[zo[z]];
            if (!o->used || o->anim == AN_CLOSE) continue;
            scpy(names[k], o->title, 96);
            menu_add(m, names[k], 1000 + zo[z], NULL, o == w ? MI_CHECK : 0);
            k++;
        }
    } else if (which == MB_HELP) {
        menu_add(m, u"Klavye Kısayolları", C_HELP, NULL, 0);
        menu_add(m, u"Spotlight ile Ara", C_SPOTLIGHT, u"⌘Boşluk", 0);
    } else if (which == MB_INPUT) {
        menu_add(m, u"Türkçe Q", 2000, NULL, cfg.kb == KB_TRQ ? MI_CHECK : 0);
        menu_add(m, u"Türkçe F", 2003, NULL, cfg.kb == KB_TRF ? MI_CHECK : 0);
        menu_add(m, u"İngilizce (US)", 2001, NULL, cfg.kb == KB_US ? MI_CHECK : 0);
        menu_sep(m);
        menu_add(m, u"Klavye Ayarları…", 2002, NULL, 0);
    }
}
static void open_bar_menu(int which) {
    Menu m;
    build_menu(which, &m);
    menu_open = which;
    popup_menu(mb_x[which], MENU_H + 1, &m, 0);
    dirty_menubar();
}

/* ================= bildirimler ================= */
typedef struct { int icon; CH title[48]; CH body[96]; u16 hour, minute; } Notif;
static Notif nlist[10];
static int nn;
static Panel banner, ncenter;
static Notif banner_n;
static u64 banner_t0;

static int hour_between(int h, int from, int to) { return from <= to ? h >= from && h < to : h >= from || h < to; }
static int effective_dnd(void) { return cfg.dnd || (cfg.focus_sched && hour_between(now_t.hour, cfg.focus_from, cfg.focus_to)); }
static int effective_autolock(void) { return cfg.lockdown ? 1 : cfg.autolock; }
static void banner_draw(Panel *p) {
    icon(banner_n.icon, 14, 16, 40, 255);
    text_fit(FT(F_S13), 66, 17, p->r.w - 130, banner_n.title, T.text);
    text_r(FT(F_R11), p->r.w - 14, 19, u"şimdi", T.text2);
    text_fit(FT(F_R13), 66, 37, p->r.w - 80, banner_n.body, T.text);
    hit(0, 0, p->r.w, p->r.h, 1, 0);
}
static void notify(int ic, const CH *title, const CH *body) {
    int allowed = ic == IC_REMINDERS ? cfg.notif_rem : ic == IC_CALENDAR ? cfg.notif_cal
                  : ic == IC_CLOCK ? cfg.notif_clock : cfg.notif_sys;
    if (!allowed) return;
    Notif x;
    memset(&x, 0, sizeof x);
    x.icon = ic;
    scpy(x.title, title, 48);
    scpy(x.body, body, 96);
    x.hour = now_t.hour;
    x.minute = now_t.minute;
    if (nn == 10) { for (int i = 1; i < 10; i++) nlist[i - 1] = nlist[i]; nn = 9; }
    nlist[nn++] = x;
    if (ncenter.open) ncenter.redraw = 1;
    if (locked) lock_redraw = 1;
    else if (!effective_dnd() && !saver_on) {
        banner_n = x;
        banner_t0 = now_us();
        panel_open(&banner, rect_(W - 364, MENU_H + 8, 352, 72), 16);
    }
}
static void nc_draw(Panel *p) {
    int w = p->r.w;
    int wd = weekday(now_t.year, now_t.month, now_t.day);
    CH s[64];
    rrect(12, 12, w - 24, 250, 16, cfg.dark ? RGBA(0x3A3A3C, 150) : RGBA(0xFFFFFF, 170));
    text(FT(F_M13), 30, 26, GUN(wd), RGB(0xFF3B30));
    fmt(s, 64, u"%d %s %d", now_t.day, AY(now_t.month - 1), now_t.year);
    text(FT(F_B22), 30, 44, s, T.text);
    int cw = (w - 60) / 7, x0 = 30, y0 = 82;
    for (int i = 0; i < 7; i++) text_c(FT(F_M11), x0 + i * cw + cw / 2, y0, DAYS_1[i], T.text2);
    int first = weekday(now_t.year, now_t.month, 1), nd = mdays(now_t.year, now_t.month);
    for (int d = 1; d <= nd; d++) {
        int k = first + d - 1, cx = x0 + (k % 7) * cw + cw / 2, cy = y0 + 28 + (k / 7) * 26;
        CH num[4];
        fmt(num, 4, u"%d", d);
        if (d == now_t.day) circle((float)cx, (float)cy, 12, RGB(0xFF3B30));
        text_c(FT(F_R13), cx, cy - 8, num, d == now_t.day ? RGB(0xFFFFFF) : k % 7 >= 5 ? T.text2 : T.text);
    }
    int y = 276;
    if (nn) {
        text(FT(F_S14), 18, y, u"Bildirim Merkezi", T.text);
        button(w - 92, y - 4, 76, 24, u"Temizle", 0, 1, 1);
        y += 30;
        for (int i = nn - 1; i >= 0 && y < p->r.h - 70; i--) {
            Notif *x = &nlist[i];
            rrect(12, y, w - 24, 64, 14, cfg.dark ? RGBA(0x3A3A3C, 150) : RGBA(0xFFFFFF, 170));
            icon(x->icon, 24, y + 14, 36, 255);
            text_fit(FT(F_S13), 70, y + 12, w - 160, x->title, T.text);
            fmt(s, 64, u"%02d:%02d", x->hour, x->minute);
            text_r(FT(F_R11), w - 24, y + 14, s, T.text2);
            text_fit(FT(F_R13), 70, y + 34, w - 96, x->body, T.text2);
            y += 72;
        }
    } else text_c(FT(F_R13), w / 2, y + 10, u"Yeni bildirim yok", T.text2);
}

/* ================= uyari penceresi ================= */
static Panel alertp;
static struct {
    int icon;
    CH title[96], msg[400], ok[32], cancel[32], orta[32], field[96];
    int has_field;
    Editor ed;
    AlertFn cb;
} al;
static float alert_dim;

static int wrap_text(const Font *f, const CH *s, int maxw, int x, int y, int lh, u32 c, int draw, int centered) {
    int lines = 0;
    CH buf[128];
    s = cev(s);
    if (dil_rtl()) { /* metin gorsel sirada: satirlar sondan basa dogru bolunur, saga dayanir */
        int n = slen(s), var = 0;
        for (int i = 0; i < n; i++) var |= s[i] >= 0xE000;
        while (var && n > 0) {
            int w = 0, i = n, cut = -1;
            while (i > 0 && s[i - 1] != u'\n' && ((w + chw64(f, s[i - 1])) >> 6) <= maxw && n - i < 126) {
                w += chw64(f, s[--i]);
                if (s[i] == u' ') cut = i;
            }
            int bas = i, son = i;
            if (i > 0 && s[i - 1] == u'\n') son = i - 1;
            else if (i > 0 && cut > 0) { bas = cut + 1; son = cut; }
            else if (i > 0 && i == n) { bas = son = n - 1; } /* satira sigmayan sozcuk */
            memcpy(buf, s + bas, (u64)(n - bas) * 2);
            buf[n - bas] = 0;
            if (draw) textn(f, centered ? x - textwn(f, buf, 999) / 2 : x + maxw - textwn(f, buf, 999), y + lines * lh, buf, 999, c);
            lines++;
            n = son;
        }
        if (var) return lines;
    }
    while (*s) {
        int w = 0, i = 0, cut = -1;
        while (s[i] && s[i] != u'\n' && ((w + chw64(f, s[i])) >> 6) <= maxw && i < 127) {
            w += chw64(f, s[i]);
            if (s[i] == u' ') cut = i;
            i++;
        }
        int end = i, next = i;
        if (s[i] == u'\n') next = i + 1;
        else if (s[i]) { if (cut > 0) { end = cut; next = cut + 1; } }
        memcpy(buf, s, (u64)end * 2);
        buf[end] = 0;
        if (draw) {
            if (centered) text_c(f, x, y + lines * lh, buf, c);
            else text(f, x, y + lines * lh, buf, c);
        }
        lines++;
        if (!next) break;
        s += next;
    }
    return lines;
}
static void avatar(int cx, int cy, int r);
static void alert_draw(Panel *p) {
    int w = p->r.w, y = 20;
    if (al.icon == IC_USER) avatar(w / 2, y + 32, 30);
    else icon(al.icon, w / 2 - 32, y, 64, 255);
    y += 74;
    y += wrap_text(FT(F_S14), al.title, w - 40, w / 2, y, 19, T.text, 1, 1) * 19 + 8;
    y += wrap_text(FT(F_R13), al.msg, w - 36, w / 2, y, 17, T.text, 1, 1) * 17 + 14;
    if (al.has_field) {
        rrect(20, y, w - 40, 28, 7, T.field);
        rline(17, y - 3, w - 34, 34, 10, 3, RGBA(T.accent & 0xFFFFFF, 140));
        ed_draw(&al.ed, 28, y + 6, w - 56, 18, F_R13, T.text, 1);
        y += 42;
    }
    if (al.orta[0]) { /* uc secenek alt alta */
        button(16, y, w - 32, 30, al.ok, 1, 1, 1);
        button(16, y + 36, w - 32, 30, al.orta, 0, 1, 2);
        button(16, y + 72, w - 32, 30, al.cancel, 0, 1, 0);
    } else if (al.cancel[0]) {
        button(16, y, (w - 40) / 2, 30, al.cancel, 0, 1, 0);
        button(w / 2 + 4, y, (w - 40) / 2, 30, al.ok, 1, 1, 1);
    } else button(16, y, w - 32, 30, al.ok, 1, 1, 1);
}
/* orta: ucuncu secenek (geri cagriya 2 gider) */
static void alert3(int ic, const CH *title, const CH *msg, const CH *ok, const CH *orta, const CH *cancel, const CH *field, AlertFn cb) {
    al.icon = ic;
    scpy(al.orta, orta ? orta : u"", 32);
    scpy(al.title, title, 96);
    scpy(al.msg, msg, 400);
    scpy(al.ok, ok, 32);
    scpy(al.cancel, cancel ? cancel : u"", 32);
    al.has_field = field != NULL;
    if (field) {
        scpy(al.field, field, 96);

        ed_init(&al.ed, al.field, 96, 0);
        al.ed.anc = 0;
    }
    al.cb = cb;
    int wd = 300;
    int ht = 20 + 74 + wrap_text(FT(F_S14), al.title, wd - 40, 0, 0, 19, 0, 0, 1) * 19 + 8 +
             wrap_text(FT(F_R13), al.msg, wd - 36, 0, 0, 17, 0, 0, 1) * 17 + 14 + (field ? 42 : 0) + (orta ? 72 : 0) + 30 + 18;
    menu_close();
    panel_open(&alertp, rect_((W - wd) / 2, (H - ht) / 3 + 20, wd, ht), 18);
}
static void alert(int ic, const CH *title, const CH *msg, const CH *ok, const CH *cancel, const CH *field, AlertFn cb) {
    alert3(ic, title, msg, ok, NULL, cancel, field, cb);
}
static void alert_finish(int button_) {
    if (!panel_live(&alertp)) return;
    AlertFn cb = al.cb;
    al.cb = NULL;
    panel_close(&alertp);
    static CH text_[96];
    scpy(text_, al.has_field ? al.field : u"", 96);
    if (cb) cb(button_, text_);
}

/* ================= uygulama degistirici ================= */
static Panel switcher;
static int sw_apps[APP_MAX], sw_n, sw_sel;
static u64 sw_t;

static void switcher_draw(Panel *p) {
    for (int i = 0; i < sw_n; i++) {
        int x = 16 + i * 112;
        if (i == sw_sel) rrect(x, 16, 112, 112, 18, cfg.dark ? RGBA(0xFFFFFF, 40) : RGBA(0x000000, 28));
        icon(APPS[sw_apps[i]].icon, x + 8, 24, 96, 255);
    }
    text_c(FT(F_M13), 16 + sw_sel * 112 + 56, 134, APPS[sw_apps[sw_sel]].name, T.text);
}
static void switcher_step(int dir) {
    if (!panel_live(&switcher)) {
        sw_n = 0;
        for (int z = nz - 1; z >= 0; z--) {
            Win *w = &wins[zo[z]];
            if (!w->used || w->anim == AN_CLOSE) continue;
            int seen = 0;
            for (int i = 0; i < sw_n; i++) seen |= sw_apps[i] == w->app;
            if (!seen && sw_n < 12) sw_apps[sw_n++] = w->app;
        }
        if (!sw_n) return;
        sw_sel = 0;
        int wd = 32 + sw_n * 112;
        panel_open(&switcher, rect_((W - wd) / 2, (H - 160) / 2, wd, 160), 26);
    }
    sw_sel = (sw_sel + dir + sw_n) % sw_n;
    switcher.redraw = 1;
    sw_t = now_us();
}
static void switcher_commit(void) {
    if (!panel_live(&switcher)) return;
    panel_close(&switcher);
    Win *w = app_window(sw_apps[sw_sel]);
    if (w) {
        if (w->minimized) win_restore(w);
        else win_focus(w);
    }
}

/* ================= Uygulamalar (Launchpad) ================= */
static int lp_open, lp_closing;
static float lp_t;
static u32 *lp_bg;
static CH lp_query[64];
static Editor lp_ed;
static int lp_sel, lp_list[APP_MAX], lp_n, lp_hover = -1;

static void lp_filter(void) {
    lp_n = 0;
    static const int once[] = {APP_FINDER, APP_BROWSER, APP_STORE};
    for (int k = 0; k < napp + 3; k++) {
        int a = k < 3 ? once[k] : k - 3;
        if (k >= 3 && (a == APP_FINDER || a == APP_BROWSER || a == APP_STORE)) continue;
        if (uyg_listede(a) && uyg_uyuyor(a, lp_query)) lp_list[lp_n++] = a;
    }
    lp_sel = iclamp(lp_sel, 0, imax(lp_n - 1, 0));
}
static int lp_cols(void) { return iclamp((W - 80) / 180, 4, 6); }
static Rect lp_cell(int i) {
    int cols = lp_cols(), n = 0;
    for (int a = 0; a < napp; a++) n += uyg_listede(a);
    int rows = (n + cols - 1) / cols;
    int cw = imin(180, (W - 80) / cols), y0 = H >= 900 ? 200 : 156;
    int ch = imin(170, (H - y0 - dock_space() - 24) / rows);
    int x0 = (W - cols * cw) / 2;
    return rect_(x0 + (i % cols) * cw, y0 + (i / cols) * ch, cw, ch);
}
static void launchpad_open(void) {
    if (lp_open && !lp_closing) return;
    /* macOS gibi: pencereler degil, koyulastirilmis bulanik duvar kagidi */
    static int lp_wall = -1, lp_dark, lp_w, lp_h; /* ayni duvar kagidinda yeniden hesaplanmaz */
    if (lp_wall != cfg.wall || lp_dark != cfg.dark || lp_w != W || lp_h != H || wall_fade < 1) {
        strong_blur(lp_bg, cfg.dark ? RGBA(0x000000, 100) : RGBA(0x14141E, 70));
        lp_wall = wall_fade < 1 ? -1 : cfg.wall;
        lp_dark = cfg.dark;
        lp_w = W;
        lp_h = H;
    }
    lp_query[0] = 0;
    ed_init(&lp_ed, lp_query, 64, 0);
    lp_sel = 0;
    lp_hover = -1;
    lp_filter();
    lp_open = 1;
    lp_closing = 0;
    lp_t = cfg.reduce_motion ? 1 : 0;
    dirty_all();
}
static void launchpad_close(void) {
    if (!lp_open) return;
    lp_closing = 1;
    dirty_all();
}
static void lp_zemin(void *v) { /* bulanik zemin ve ikonlar */
    (void)v;
    int a = (int)(255 * fclamp(lp_t, 0, 1));
    u32 ta = (u32)(a + (a >> 7));
    for (int y = G->y0; y < G->y1; y++) {
        u32 *d = G->px + (u64)y * G->pitch;
        const u32 *s = lp_bg + (u64)y * W;
        if (a >= 255) memcpy(d + G->x0, s + G->x0, (u64)(G->x1 - G->x0) * 4);
        else for (int x = G->x0; x < G->x1; x++) d[x] = lerp32(d[x], s[x], ta);
    }
    float scale = 1.0f + (1.0f - fclamp(lp_t, 0, 1)) * 0.14f;
    for (int i = 0; i < lp_n; i++) {
        Rect c = lp_cell(i);
        int is = imin(112, c.h - 46);
        float cx = W / 2 + (c.x + c.w / 2 - W / 2) * scale;
        float cy = H / 2 + (c.y + is / 2 + 4 - H / 2) * scale;
        float s = is * scale;
        if (cy + s / 2 + 40 < G->y0 || cy - s / 2 - 14 > G->y1) continue;
        if (i == lp_sel || i == lp_hover)
            rrect((int)(cx - 72), (int)(cy - s / 2 - 12), 144, (int)s + 50, 22, RGBA(0xFFFFFF, (i == lp_hover ? 34 : 22) * a / 255));
        icon_f(APPS[lp_list[i]].icon, cx - s / 2, cy - s / 2, s, a);
        text_c(FT(F_M13), (int)cx + 1, (int)(cy + s / 2 + 9), APPS[lp_list[i]].name, RGBA(0x000000, 120 * a / 255));
        text_c(FT(F_M13), (int)cx, (int)(cy + s / 2 + 8), APPS[lp_list[i]].name, RGBA(0xFFFFFF, a));
    }
}
static void draw_launchpad(void) {
    if (!lp_open) return;
    int a = (int)(255 * fclamp(lp_t, 0, 1));
    ciz_paralel(lp_zemin, NULL);
    /* arama alani */
    int sw = 260, sx = (W - sw) / 2, sy = 110;
    rrect(sx, sy, sw, 30, 8, RGBA(0xFFFFFF, 46 * a / 255));
    rline(sx, sy, sw, 30, 8, 1, RGBA(0xFFFFFF, 60 * a / 255));
    sym("search", 13, sx + 16, sy + 15, RGBA(0xFFFFFF, 200 * a / 255));
    static Ui lpui;
    static Hit lph[2];
    lpui.h = lph;
    lpui.cap = 2;
    lpui.n = 0;
    U = &lpui;
    if (lp_query[0]) ed_draw(&lp_ed, sx + 30, sy + 7, sw - 40, 18, F_R13, RGBA(0xFFFFFF, a), 1);
    else text(FT(F_R13), sx + 30, sy + 7, u"Ara", RGBA(0xFFFFFF, 170 * a / 255));
    U = NULL;
    if (!lp_n) text_c(FT(F_S17), W / 2, 300, u"Sonuç bulunamadı", RGBA(0xFFFFFF, a));
}
static int lp_at(int x, int y) {
    for (int i = 0; i < lp_n; i++)
        if (rhit(lp_cell(i), x, y)) return i;
    return -1;
}

/* ================= Spotlight ================= */
typedef struct { int kind, app, icon; CH title[96]; CH sub[64]; CH path[200]; } Result;
static Panel spot;
static Result res[8];
static int nres, spot_sel;
static CH spot_q[128];
static Editor spot_ed;

/* basit ifade cozucu: + - * / x ÷ ( ) */
static const CH *ex_p;
static int ex_ok;
static double ex_sum(void);
static double ex_prim(void) {
    while (*ex_p == u' ') ex_p++;
    if (*ex_p == u'(') { ex_p++; double v = ex_sum(); if (*ex_p == u')') ex_p++; else ex_ok = 0; return v; }
    if (*ex_p == u'-') { ex_p++; return -ex_prim(); }
    if (!(*ex_p >= u'0' && *ex_p <= u'9')) { ex_ok = 0; return 0; }
    double v = 0, frac = 0.1;
    while (*ex_p >= u'0' && *ex_p <= u'9') v = v * 10 + (*ex_p++ - u'0');
    if (*ex_p == u'.' || *ex_p == u',') {
        ex_p++;
        while (*ex_p >= u'0' && *ex_p <= u'9') { v += (*ex_p++ - u'0') * frac; frac /= 10; }
    }
    while (*ex_p == u' ') ex_p++;
    return v;
}
static double ex_term(void) {
    double v = ex_prim();
    while (*ex_p == u'*' || *ex_p == u'/' || *ex_p == u'x' || *ex_p == u'×' || *ex_p == u'÷') {
        CH o = *ex_p++;
        double r = ex_prim();
        if (o == u'/' || o == u'÷') { if (r == 0) ex_ok = 0; else v /= r; } else v *= r;
    }
    return v;
}
static double ex_sum(void) {
    double v = ex_term();
    while (*ex_p == u'+' || *ex_p == u'-' || *ex_p == u'−') {
        CH o = *ex_p++;
        double r = ex_term();
        v += o == u'+' ? r : -r;
    }
    return v;
}
static void num_text(CH *d, int cap, double v) {
    if (v != v || v > 1e15 || v < -1e15) { scpy(d, u"Hata", cap); return; }
    d[0] = 0;
    if (v < 0) { scpy(d, u"-", cap); v = -v; }
    u64 ip = (u64)v;
    u64 fr = (u64)((v - (double)ip) * 100000000.0 + 0.5);
    if (fr >= 100000000) { ip++; fr = 0; }
    CH t[32];
    fmt(t, 32, u"%u", ip);
    scat(d, t, cap);
    if (fr) {
        fmt(t, 32, u",%08u", fr);
        int n = slen(t);
        while (t[n - 1] == u'0') t[--n] = 0;
        scat(d, t, cap);
    }
}
static void spot_search(void) {
    nres = 0;
    spot_sel = 0;
    const CH *q = spot_q;
    if (!q[0]) return;
    int math = 0;
    for (const CH *p = q; *p; p++) {
        if (*p == u'+' || *p == u'-' || *p == u'*' || *p == u'/' || *p == u'x' || *p == u'×' || *p == u'÷') math = 1;
        else if (!((*p >= u'0' && *p <= u'9') || *p == u' ' || *p == u'.' || *p == u',' || *p == u'(' || *p == u')')) { math = 0; break; }
    }
    if (math && cfg.spot_calc) {
        ex_p = q;
        ex_ok = 1;
        double v = ex_sum();
        if (ex_ok && !*ex_p) {
            Result *r = &res[nres++];
            r->kind = 3; r->icon = IC_CALC;
            num_text(r->title, 96, v);
            scpy(r->sub, u"Hesap sonucu (Enter: kopyala)", 64);
        }
    }
    for (int a = 0; a < napp && nres < 6 && cfg.spot_apps; a++) {
        if (!uyg_listede(a) || !uyg_uyuyor(a, q)) continue;
        Result *r = &res[nres++];
        r->kind = 0; r->app = a; r->icon = APPS[a].icon;
        scpy(r->title, APPS[a].name, 96);
        scpy(r->sub, u"Uygulama", 64);
    }
    static const CH *dirs[] = {u"\\Masaüstü", u"\\Belgeler", u"\\İndirilenler", u"\\Resimler", u"\\TALA\\Notlar"};
    static Ent *e;
    if (!e) e = xalloc(sizeof(Ent) * 64);
    for (int d = 0; d < 5 && nres < 8 && cfg.spot_files; d++) {
        int n = fs_list(dirs[d], e, 64);
        for (int i = 0; i < n && nres < 8; i++) {
            if (!scontains(e[i].name, q)) continue;
            Result *r = &res[nres++];
            r->kind = 1; r->icon = file_icon(e[i].name, e[i].dir);
            scpy(r->title, e[i].name, 96);
            scpy(r->sub, dirs[d] + 1, 64);
            path_join(r->path, 200, dirs[d], e[i].name);
        }
    }
    for (int i = 0; i < P_COUNT && nres < 8 && cfg.spot_settings; i++) {
        if (!ad_uyar(PANE_NAMES[i], q)) continue;
        Result *r = &res[nres++];
        r->kind = 2; r->app = i; r->icon = IC_SETTINGS;
        scpy(r->title, PANE_NAMES[i], 96);
        scpy(r->sub, u"Sistem Ayarları", 64);
    }
}
static void spot_draw(Panel *p) {
    sym("search", 18, 30, 29, T.text2);
    if (spot_q[0]) ed_draw(&spot_ed, 54, 17, p->r.w - 70, 26, F_R20, T.text, 1);
    else {
        text(FT(F_R20), 54, 17, u"Spotlight'ta Ara", T.text3);
        ed_draw(&spot_ed, 54, 17, p->r.w - 70, 26, F_R20, T.text, 1);
    }
    if (!nres) return;
    fill(14, 57, p->r.w - 28, 1, T.sep);
    for (int i = 0; i < nres; i++) {
        int y = 64 + i * 42;
        if (i == spot_sel) rrect(8, y, p->r.w - 16, 40, 9, T.accent);
        icon(res[i].icon, 18, y + 4, 32, 255);
        u32 c = i == spot_sel ? RGB(0xFFFFFF) : T.text;
        text_fit(FT(F_R14), 60, y + 4, p->r.w - 80, res[i].title, c);
        text_fit(FT(F_R11), 60, y + 23, p->r.w - 80, res[i].sub, i == spot_sel ? RGBA(0xFFFFFF, 210) : T.text2);
        hit(8, y, p->r.w - 16, 40, 1, i);
    }
}
static void spot_resize(void) {
    int h = nres ? 64 + nres * 42 + 8 : 58, wd = imin(660, W - 40);
    Rect r = rect_((W - wd) / 2, H / 5, wd, h);
    panel_size(&spot, r);
}
static void spot_open(void) {
    if (panel_live(&spot)) { panel_close(&spot); return; }
    spot_q[0] = 0;
    ed_init(&spot_ed, spot_q, 128, 0);
    nres = 0;
    int wd = imin(660, W - 40);
    panel_open(&spot, rect_((W - wd) / 2, H / 5, wd, 58), 18);
}
static void spot_activate(int i) {
    if (i < 0 || i >= nres) return;
    Result r = res[i];
    panel_close(&spot);
    if (r.kind == 0) open_app(r.app, NULL);
    else if (r.kind == 1) open_path(r.path);
    else if (r.kind == 2) settings_show(r.app);
    else {
        clip_len = slen(r.title);
        memcpy(clip_text, r.title, (u64)(clip_len + 1) * 2);
    }
}

/* ================= Denetim Merkezi ================= */
static Panel ccp;
static void cc_tile(int x, int y, int w, int on, const char *s, const CH *label, const CH *sub, int act) {
    rrect(x, y, w, 58, 16, cfg.dark ? RGBA(0x3A3A3C, 150) : RGBA(0xFFFFFF, 165));
    circle(x + 30.0f, y + 29.0f, 17, on ? T.accent : cfg.dark ? RGBA(0xFFFFFF, 40) : RGBA(0x000000, 26));
    sym(s, 13, x + 30, y + 29, on ? RGB(0xFFFFFF) : T.text);
    text_fit(FT(F_M13), x + 56, y + 13, w - 60, label, T.text);
    text_fit(FT(F_R11), x + 56, y + 32, w - 60, sub, T.text2);
    hit(x, y, w, 58, act, 0);
}
static void cc_draw(Panel *p) {
    int w = p->r.w;
    cc_tile(12, 12, 146, cfg.dark, "moon", u"Koyu Mod", cfg.dark ? u"Açık" : u"Kapalı", 1);
    cc_tile(166, 12, 146, cfg.night, "display", u"Gece Işığı", cfg.night ? u"Açık" : u"Kapalı", 2);
    cc_tile(12, 78, 146, effective_dnd(), "moon", u"Odak", effective_dnd() ? u"Açık" : u"Kapalı", 3);
    cc_tile(166, 78, 146, cfg.mousekeys, "pointer", u"Fare Tuşları", cfg.mousekeys ? u"Açık" : u"Kapalı", 4);
    rrect(12, 144, w - 24, 62, 16, cfg.dark ? RGBA(0x3A3A3C, 150) : RGBA(0xFFFFFF, 165));
    text(FT(F_M13), 26, 152, u"Ekran Parlaklığı", T.text);
    sym("sunmin", 13, 30, 185, T.text2);
    slider(44, 174, w - 96, (cfg.brightness - 30) * 1000 / 70, 5, 0);
    sym("display", 18, w - 36, 185, T.text2);
    rrect(12, 214, w - 24, 66, 16, cfg.dark ? RGBA(0x3A3A3C, 150) : RGBA(0xFFFFFF, 165));
    text(FT(F_M13), 26, 222, u"Klavye", T.text);
    static const CH *k[] = {u"Türkçe Q", u"US", u"Türkçe F"};
    segmented(24, 244, w - 48, 28, k, 3, cfg.kb, 20, 6);
    button(12, 290, 146, 34, u"Ekran Resmi Al", 0, 7, 0);
    button(166, 290, 146, 34, u"Ekranı Kilitle", 0, 8, 0);
}
static void cc_open(void) {
    if (panel_live(&ccp)) { panel_close(&ccp); menu_open = MB_NONE; dirty_menubar(); return; }
    panel_open(&ccp, rect_(W - 334, MENU_H + 6, 324, 336), 24);
    menu_open = MB_CC;
    dirty_menubar();
}
static void cc_close(void) {
    panel_close(&ccp);
    if (menu_open == MB_CC) { menu_open = MB_NONE; dirty_menubar(); }
}
static void nc_open(void) {
    if (panel_live(&ncenter)) { panel_close(&ncenter); menu_open = MB_NONE; dirty_menubar(); return; }
    panel_open(&ncenter, rect_(W - 372, MENU_H + 6, 364, H - MENU_H - 16), 24);
    menu_open = MB_CLOCK;
    panel_close(&banner);
    dirty_menubar();
}
static void nc_close(void) {
    panel_close(&ncenter);
    if (menu_open == MB_CLOCK) { menu_open = MB_NONE; dirty_menubar(); }
}

/* ================= ekran resmi ================= */
static float flash_t;
static Panel thumb;
static u32 *thumb_px;
static u64 thumb_t;
static CH shot_path[200];

static void thumb_draw(Panel *p) {
    blit(6, 6, thumb_px, p->r.w - 12, p->r.h - 12, 255);
    hit(0, 0, p->r.w, p->r.h, 1, 0);
}
static void screenshot(void) {
    u64 rowb = (u64)((W * 3 + 3) & ~3);
    u64 size = 54 + rowb * H;
    u8 *bmp = xalloc(size);
    if (!bmp) { notify(IC_CAUTION, u"Ekran resmi alınamadı", u"Bellek yetersiz."); return; }
    bmp[0] = 'B'; bmp[1] = 'M';
    u32 v[13] = {(u32)size, 0, 54, 40, (u32)W, (u32)H, 0x00180001, 0, (u32)(rowb * H), 2835, 2835, 0, 0};
    memcpy(bmp + 2, v, 52);
    for (int y = 0; y < H; y++) {
        u8 *d = bmp + 54 + rowb * (u64)(H - 1 - y);
        const u32 *s = back.px + (u64)y * W;
        for (int x = 0; x < W; x++) { d[3 * x] = s[x]; d[3 * x + 1] = s[x] >> 8; d[3 * x + 2] = s[x] >> 16; }
    }
    /* kucuk resim */
    int tw = 232, th = 130;
    if (!thumb_px) thumb_px = xalloc((u64)tw * th * 4);
    Surf ts = surf(thumb_px, tw, th);
    Surf *old = G;
    G = &ts;
    blit_scaled(0, 0, (float)tw, (float)th, back.px, W, H, W, 255);
    G = old;
    CH name[120];
    TIME t = now_t;
    fmt(name, 120, u"Ekran Resmi %d-%02d-%02d %02d.%02d.%02d.bmp", t.year, t.month, t.day, t.hour, t.minute, t.second);
    path_join(shot_path, 200, u"\\Resimler", name);
    int ok = fs_write(shot_path, bmp, size);
    xfree(bmp);
    if (!ok) { notify(IC_CAUTION, u"Ekran resmi kaydedilemedi", u"Disk salt okunur veya dolu olabilir."); return; }
    flash_t = cfg.reduce_motion ? 0 : 1;
    panel_open(&thumb, rect_(W - tw - 28, H - th - dock_reserved() - 24, tw + 12, th + 12), 12);
    thumb_t = now_us();
    redraw_app(APP_PHOTOS);
    redraw_app(APP_FINDER);
}

/* ================= kilit ekrani ================= */
static float lock_t = 1; /* 1: tam gorunur */
static u32 *lock_px;
static CH lock_pw[32];
static Editor lock_ed;
static u64 lock_shake;

static void avatar(int cx, int cy, int r) {
    circle((float)cx, (float)cy, (float)r, RGB(0x8E8E93));
    icon(IC_USER, cx - r, cy - r + r / 8, 2 * r, 255);
}
static void render_lock(void) {
    if (kur_acik) { kur_render(); return; }
    Surf s = surf(lock_px, W, H);
    Surf *old = G;
    G = &s;
    for (u64 i = 0; i < (u64)W * H; i++) lock_px[i] = scale_pm(wall_px[i], 225) | 0xFF000000u;
    CH d[64], t[16];
    int wd = weekday(now_t.year, now_t.month, now_t.day);
    fmt(d, 64, u"%d %s %s", now_t.day, AY(now_t.month - 1), GUN(wd));
    text_c(FT(F_B22), W / 2, 86, d, RGBA(0xFFFFFF, 220));
    TIME tt = now_t;
    if (!cfg.h24) tt.hour = tt.hour % 12 ? tt.hour % 12 : 12;
    fmt(t, 16, u"%02d:%02d", tt.hour, tt.minute);
    int ny = 250; /* bildirimlerin baslangici */
    if (cfg.big_clock) text_c(FT(F_CLK), W / 2, 118, t, RGBA(0xFFFFFF, 235));
    else {
        text_c(FT(F_L44), W / 2, 122, t, RGBA(0xFFFFFF, 235));
        ny = 200;
    }
    if (cfg.lockdown) {
        sym("shield", 18, W / 2 - 52, 54, RGB(0xFF9F0A));
        text(FT(F_S14), W / 2 - 36, 46, u"Kilitli Mod", RGBA(0xFFFFFF, 220));
    }
    int cy = H - 210;
    if (cfg.notif_lock && !cfg.lockdown) {
        for (int i = nn - 1, k = 0; i >= 0 && k < 3 && ny + 70 < cy - 60; i--, k++, ny += 72) {
            Notif *x = &nlist[i];
            int bx = W / 2 - 180;
            rrect(bx, ny, 360, 64, 16, RGBA(0xFFFFFF, 56));
            icon(x->icon, bx + 12, ny + 14, 36, 255);
            text_fit(FT(F_S13), bx + 58, ny + 12, 230, x->title, RGB(0xFFFFFF));
            CH hm[8];
            fmt(hm, 8, u"%02d:%02d", x->hour, x->minute);
            text_r(FT(F_R11), bx + 346, ny + 14, hm, RGBA(0xFFFFFF, 200));
            text_fit(FT(F_R13), bx + 58, ny + 34, 290, x->body, RGBA(0xFFFFFF, 225));
        }
    }
    avatar(W / 2, cy, 34);
    text_c(FT(F_S15), W / 2, cy + 46, cfg.user, RGB(0xFFFFFF));
    if (cfg.lockmsg[0]) text_c(FT(F_R13), W / 2, H - 46, cfg.lockmsg, RGBA(0xFFFFFF, 220));
    static Ui lui;
    static Hit lh[4];
    lui.h = lh;
    lui.cap = 4;
    lui.n = 0;
    lui.animating = 0;
    U = &lui;
    if (cfg.pass_hash[0]) {
        float off = 0;
        if (lock_shake) {
            float e = (now_us() - lock_shake) / 420000.0f;
            if (e < 1) off = fsin_(e * 25) * 14 * (1 - e);
        }
        int x = W / 2 - 100 + (int)off, y = cy + 76;
        rrect(x, y, 200, 30, 15, RGBA(0xFFFFFF, 70));
        if (!lock_pw[0]) text(FT(F_R13), x + 14, y + 7, u"Parolayı Girin", RGBA(0xFFFFFF, 190));
        ed_draw(&lock_ed, x + 14, y + 7, 172, 18, F_R13, RGB(0xFFFFFF), 1);
    } else text_c(FT(F_R13), W / 2, cy + 76, u"Açmak için Enter'a basın veya tıklayın", RGBA(0xFFFFFF, 200));
    U = NULL;
    G = old;
}
static void lock_screen(int instant) {
    menu_close();
    cc_close();
    nc_close();
    panel_close(&spot);
    launchpad_close();
    if (cfg.lockdown) { clip_len = 0; clip_text[0] = 0; } /* Kilitli Mod: pano silinir */
    lock_pw[0] = 0;
    ed_init(&lock_ed, lock_pw, 32, 0);
    lock_ed.secret = 1;
    locked = instant || cfg.reduce_motion ? 1 : 3;
    lock_t = locked == 1 ? 1 : 0;
    lock_redraw = 1;
    dirty_all();
}
static void unlock_try(void) {
    if (locked != 1) return;
    if (cfg.pass_hash[0] && !check_password(lock_pw)) {
        lock_shake = now_us();
        lock_pw[0] = 0;
        ed_init(&lock_ed, lock_pw, 32, 0);
        lock_ed.secret = 1;
        lock_redraw = 1;
        return;
    }
    locked = 2;
    dirty_all();
}
static void draw_lock(void) {
    if (!locked) return;
    float e = ease_io(fclamp(lock_t, 0, 1));
    int off = -(int)((1 - e) * H * 0.35f);
    int a = (int)(255 * e);
    for (int y = G->y0; y < G->y1; y++) {
        int sy = y - off;
        if (sy < 0 || sy >= H) continue;
        u32 *d = G->px + (u64)y * G->pitch;
        const u32 *s = lock_px + (u64)sy * W;
        if (a >= 255) memcpy(d + G->x0, s + G->x0, (u64)(G->x1 - G->x0) * 4);
        else for (int x = G->x0; x < G->x1; x++) d[x] = lerp32(d[x], s[x], (u32)(a + (a >> 7)));
    }
}

/* ================= ekran koruyucu ================= */
static u64 saver_t0;
static void saver_start(void) {
    if (saver_on) return;
    menu_close();
    cc_close();
    nc_close();
    panel_close(&spot);
    launchpad_close();
    saver_on = 1;
    saver_t0 = now_us();
    dirty_all();
}
static void saver_stop(void) {
    if (!saver_on) return;
    saver_on = 0;
    if (cfg.pass_hash[0] && !locked) lock_screen(1);
    if (locked) lock_redraw = 1;
    dirty_all();
    dirty_menubar();
}
static void draw_saver(void) {
    float t = (float)(now_us() - saver_t0) / 1000000.0f;
    CH tm[16], d[64];
    TIME tt = now_t;
    if (!cfg.h24) tt.hour = tt.hour % 12 ? tt.hour % 12 : 12;
    fmt(tm, 16, u"%02d:%02d", tt.hour, tt.minute);
    fmt(d, 64, u"%d %s %s", now_t.day, AY(now_t.month - 1), GUN(weekday(now_t.year, now_t.month, now_t.day)));
    int cx = W / 2, cy = H / 2 - 60;
    if (cfg.saver_style) { /* yavasca suzulen duvar kagidi */
        float z = 1.14f;
        float ox = (fsin_(t * 0.07f) * 0.5f + 0.5f) * W * (z - 1), oy = (fsin_(t * 0.05f + 1.3f) * 0.5f + 0.5f) * H * (z - 1);
        blit_scaled(-ox, -oy, W * z, H * z, wall_px, W, H, W, 255);
    } else {
        fill(0, 0, W, H, RGB(0x000000));
        cx += (int)(fsin_(t * 0.11f) * W * 0.22f);
        cy += (int)(fsin_(t * 0.083f + 1.7f) * H * 0.22f);
    }
    text_c(FT(F_CLK), cx, cy, tm, RGBA(0xFFFFFF, cfg.saver_style ? 235 : 200));
    text_c(FT(F_B22), cx, cy + 130, d, RGBA(0xFFFFFF, cfg.saver_style ? 220 : 150));
}

/* ================= birlestirme ve ekrana yazma ================= */

static void expand_for_blur(void) {
    Rect blurs[12];
    int n = 0;
    if (!saver_on && !(locked && lock_t >= 1)) {
        if (mb_show > 0) blurs[n++] = rect_(0, 0, W, MENU_H);
        Rect d = dock_bg;
        if (dock_hover >= 0) d = runion(d, rect_(dock_bg.x, dock_bg.y - cfg.magsize - 30, dock_bg.w, cfg.magsize + 30));
        if (dock_show > 0 || !tam_ekran()) blurs[n++] = rgrow(d, 30);
        Panel *ps[] = {&menup, &spot, &ccp, &ncenter, &banner, &alertp, &switcher, &thumb};
        for (int i = 0; i < 8; i++)
            if (ps[i]->open) blurs[n++] = rgrow(ps[i]->r, 48);
        /* kayan panel konumu */
        if (ncenter.open) blurs[n++] = rect_(W - 420, MENU_H, 420, H - MENU_H);
        if (banner.open) blurs[n++] = rect_(W - 420, MENU_H, 420, 120);
    }
    for (int pass = 0; pass < 4; pass++) {
        int changed = 0;
        for (int i = 0; i < ndr; i++)
            for (int k = 0; k < n; k++) {
                Rect b = rinter(blurs[k], rect_(0, 0, W, H));
                if (rempty(rinter(drects[i], b))) continue;
                Rect u = runion(drects[i], b);
                if (u.x != drects[i].x || u.y != drects[i].y || u.w != drects[i].w || u.h != drects[i].h) {
                    drects[i] = u;
                    changed = 1;
                }
            }
        /* ust uste binenleri birlestir */
        for (int i = 0; i < ndr; i++)
            for (int j = i + 1; j < ndr; j++)
                if (!rempty(rinter(drects[i], drects[j]))) {
                    drects[i] = runion(drects[i], drects[j]);
                    drects[j] = drects[--ndr];
                    j--;
                    changed = 1;
                }
        if (!changed) break;
    }
}

static void zemin_ve_pencereler(void *v) {
    (void)v;
    if (!tam_ekran()) {
        draw_wallpaper();
        draw_desktop();
    }
    compose_windows();
}
static void compose_layers(void) {
    if (saver_on) { draw_saver(); return; }
    if (locked == 1 && lock_t >= 1) { draw_lock(); return; }
    ciz_paralel(zemin_ve_pencereler, NULL);
#ifdef TALA_LINUX
    linux_katmanlari();
#endif
    if (mc_mode == 1 && mc_t > 0.5f) {
        for (int z = 0; z < nz; z++) {
            Win *w = &wins[zo[z]];
            if (!win_live(w) || w->anim != AN_NONE) continue;
            Rect m = mc_rect(w);
            int tw = textw(FT(F_M13), w->title) + 44;
            int cx = m.x + m.w / 2, y = m.y + m.h + 8;
            rrect(cx - tw / 2, y, tw, 26, 8, cfg.dark ? RGBA(0x2A2A2C, 220) : RGBA(0xF2F2F4, 225));
            icon(APPS[w->app].icon, cx - tw / 2 + 6, y + 3, 20, 255);
            text(FT(F_M13), cx - tw / 2 + 32, y + 5, w->title, T.text);
        }
    }
    if (!lp_open || lp_t < 1) draw_menubar_layer();
    draw_launchpad();
    draw_dock();
    panel_compose(&menup, 0, 0, T.menu);
    panel_compose(&spot, 0, (int)((1 - spot.t) * -10), T.menu);
    panel_compose(&ccp, 0, (int)((1 - ccp.t) * -14), T.menu);
    panel_compose(&ncenter, (int)((1 - ease_out(ncenter.t)) * 380), 0, T.menu);
    panel_compose(&banner, (int)((1 - ease_out(banner.t)) * 380), 0, T.menu);
    panel_compose(&switcher, 0, 0, T.menu);
    panel_compose(&thumb, (int)((1 - ease_out(thumb.t)) * 280), 0, T.menu);
    if (alert_dim > 0.01f) fill(0, 0, W, H, RGBA(0x000000, (int)(70 * alert_dim)));
    panel_compose(&alertp, 0, (int)((1 - ease_out(alertp.t)) * -18), cfg.dark ? RGBA(0x2A2A2C, 225) : RGBA(0xF4F4F6, 228));
    if (flash_t > 0.01f) fill(0, 0, W, H, RGBA(0xFFFFFF, (int)(200 * flash_t)));
    draw_lock();
}

/* ekrana yazma: dogrudan kare tamponu (hizli) veya GOP Blt (guvenli) */
#define CUR_MAX 128
#define LINE_MAX 2560
static int cur_shown = -1;
static Rect cur_old;
static u32 cur_save[CUR_MAX * CUR_MAX];
static int cursor_kind = CUR_ARROW, cursor_hidden;
static int zoom_level = 100; /* yuzde (erisilebilirlik yakinlastirmasi) */

static int filters_active(void) { return asleep || cfg.brightness != 100 || cfg.night || cfg.invert || cfg.gray; }

/* parlaklik, gece isigi, ters renk, gri ton; rgb: kirmizi/mavi yer degistirir */
static void filter_span(u32 *d, const u32 *s, int n, int rgb) {
    if (!rgb && !filters_active()) { memcpy(d, s, (u64)n * 4); return; }
    u32 bright = asleep ? 0 : cfg.brightness;
    u32 kr = bright * 256 / 100, kg = kr, kb = kr;
    if (cfg.night) {
        kg = kg * (256 - cfg.warmth * 56 / 100) / 256;
        kb = kb * (256 - cfg.warmth * 168 / 100) / 256;
    }
    u32 inv = cfg.invert ? 0x00FFFFFF : 0;
    int gray = cfg.gray;
    for (int x = 0; x < n; x++) {
        u32 c = s[x] ^ inv;
        u32 r = c >> 16 & 255, g = c >> 8 & 255, b = c & 255;
        if (gray) r = g = b = (r * 77 + g * 150 + b * 29) >> 8;
        r = r * kr >> 8;
        g = g * kg >> 8;
        b = b * kb >> 8;
        d[x] = rgb ? (r | g << 8 | b << 16) : (r << 16 | g << 8 | b);
    }
}

/* Ekranda su an ne oldugunun kopyasi: yalnizca degisen pikseller kare tamponuna yazilir.
   Arka tampondaki her piksel opaktir (alfa 0xFF), bu yuzden 0 "bilinmiyor" demektir. */
static u32 *vram_copy;
static u32 vram_sig;
static void vram_invalidate(void) {
    if (vram_copy) memset(vram_copy, 0, (u64)W * H * 4);
}
/* cikti filtrelerinin ozeti: degisirse her piksel yeniden yazilmali */
static u32 present_sig(void) {
    return (u32)(asleep ? 1 : 0) | (u32)cfg.brightness << 1 | (u32)(cfg.night ? 1 : 0) << 9 | (u32)cfg.warmth << 10 |
           (u32)(cfg.invert ? 1 : 0) << 18 | (u32)(cfg.gray ? 1 : 0) << 19 | (u32)(cfg.safe_blit ? 1 : 0) << 20;
}
/* src ile kopyanin farkli oldugu araligi bulup kopyayi gunceller; 0: fark yok */
static int changed_span(u32 *old, const u32 *src, int *x, int n) {
    int a = 0, b = n;
    while (a + 8 <= n && !((src[a] ^ old[a]) | (src[a + 1] ^ old[a + 1]) | (src[a + 2] ^ old[a + 2]) |
                           (src[a + 3] ^ old[a + 3]) | (src[a + 4] ^ old[a + 4]) | (src[a + 5] ^ old[a + 5]) |
                           (src[a + 6] ^ old[a + 6]) | (src[a + 7] ^ old[a + 7])))
        a += 8;
    while (a < n && src[a] == old[a]) a++;
    if (a == n) return 0;
    while (src[b - 1] == old[b - 1]) b--;
    memcpy(old + a, src + a, (u64)(b - a) * 4);
    *x = a;
    return b - a;
}

/* dogrudan kare tamponuna yazma yolu yoksa (sanal ekran aygitlari) GOP Blt kullanilir */
static int blt_only(void) { return cfg.safe_blit || gop->mode->info->format >= 2; }
static u64 max_frame_bytes; /* en buyuk moda gore kare boyu */

/* frame (W genisliginde) icindeki r bolgesinden degisen kismi ekrana yazar. Blt her cagrida
   aygita ayri komut gonderdigi icin degisen satirlar tek kutuda birlestirilir. */
static void present_from(const u32 *frame, Rect r) {
    r = rinter(r, rect_(0, 0, W, H));
    if (rempty(r)) return;
    r.w = imin(r.w, LINE_MAX);
    int blt = blt_only(), y0 = -1, y1 = 0, x0 = W, x1 = 0;
    u32 ppsl = gop->mode->info->ppsl;
    int rgb = gop->mode->info->format == 0;
    u32 *fb = blt ? NULL : (u32 *)(UINTN)gop->mode->fb;
    for (int y = r.y; y < r.y + r.h; y++) {
        const u32 *src = frame + (u64)y * W + r.x;
        int off = 0, n = r.w;
        if (vram_copy) {
            n = changed_span(vram_copy + (u64)y * W + r.x, src, &off, n);
            if (!n) continue;
        }
        if (!blt) {
            filter_span(fb + (u64)y * ppsl + r.x + off, src + off, n, rgb);
            continue;
        }
        if (y0 < 0) y0 = y;
        y1 = y + 1;
        x0 = imin(x0, r.x + off);
        x1 = imax(x1, r.x + off + n);
    }
    if (y0 < 0) return;
    int w = x1 - x0, h = y1 - y0;
    static u32 *blt_buf;
    if (filters_active() && !blt_buf) blt_buf = xalloc(max_frame_bytes);
    if (!filters_active() || !blt_buf) {
        gop->Blt(gop, (u32 *)frame, 2, x0, y0, x0, y0, w, h, (UINTN)W * 4);
        return;
    }
    for (int y = 0; y < h; y++) filter_span(blt_buf + (u64)y * w, frame + (u64)(y0 + y) * W + x0, w, 0);
    gop->Blt(gop, blt_buf, 2, 0, 0, x0, y0, w, h, (UINTN)w * 4);
}
static void present_rect(Rect r) { present_from(back.px, r); }

static int zoom_active(void) { return cfg.zoom_on && zoom_level > 100 && !saver_on; }
/* fare cevresini buyuterek tum ekrani yazar */
static void present_zoom(void) {
    static u16 xmap[LINE_MAX];
    static u32 *zframe;
    if (!zframe) zframe = xalloc(max_frame_bytes);
    if (!zframe) return;
    int z = zoom_level, n = imin(W, LINE_MAX);
    int vw = W * 100 / z, vh = H * 100 / z;
    int vx = iclamp(mouse_x - vw / 2, 0, W - vw), vy = iclamp(mouse_y - vh / 2, 0, H - vh);
    for (int x = 0; x < n; x++) xmap[x] = (u16)(vx + x * 100 / z);
    for (int y = 0; y < H; y++) {
        const u32 *s = back.px + (u64)(vy + y * 100 / z) * W;
        u32 *d = zframe + (u64)y * W;
        for (int x = 0; x < n; x++) d[x] = s[xmap[x]];
    }
    present_from(zframe, rect_(0, 0, W, H));
}

static float cursor_scale(void) { return cfg.cursor_size == 2 ? 2.25f : cfg.cursor_size == 1 ? 1.5f : 1.0f; }
static int cursor_id(void) { return cursors[cursor_kind].px ? cursor_kind : CUR_ARROW; }
static Rect cursor_rect(void) {
    int k = cursor_id();
    float z = cursor_scale();
    return rect_(mouse_x - (int)(cursors[k].hx * z), mouse_y - (int)(cursors[k].hy * z),
                 imin((int)(cursors[k].w * z + 0.5f), CUR_MAX), imin((int)(cursors[k].h * z + 0.5f), CUR_MAX));
}

/* bir kare ciz; bir sey yazildiysa 1 */
static int render_frame(void) {
    BENCH_BEGIN(pt);
    for (int i = 0; i < MAXWIN; i++) {
        Win *w = &wins[i];
        if (!w->used || !w->redraw) continue;
        if (w->minimized && w->anim == AN_NONE) continue;
        w->redraw = 0;
        render_window(w);
        if (w->ui.animating) w->redraw = 1;
        dirty_win(w);
    }
    if (menubar.redraw) { panel_render(&menubar, menubar_draw); dirty(rect_(0, 0, W, MENU_H)); }
    panel_render(&menup, menu_draw);
    panel_render(&spot, spot_draw);
    panel_render(&ccp, cc_draw);
    panel_render(&ncenter, nc_draw);
    panel_render(&banner, banner_draw);
    panel_render(&alertp, alert_draw);
    panel_render(&switcher, switcher_draw);
    panel_render(&thumb, thumb_draw);
    if (locked && lock_redraw) { lock_redraw = 0; render_lock(); dirty_all(); }

    BENCH_END(bench_paint, pt);
    BENCH_BEGIN(ct);
    static Rect present[34];
    int np = 0;
    if (ndr) {
        expand_for_blur();
        G = &back;
        for (int i = 0; i < ndr; i++) {
            clip_reset(G);
            clip_set(drects[i]);
            compose_layers();
            present[np++] = drects[i];
        }
        clip_reset(G);
        ndr = 0;
    }
    BENCH_END(bench_compose, ct);
    BENCH_BEGIN(st);
    Rect cr = cursor_rect();
    int shown = !cursor_hidden && !asleep && !saver_on;
    if (shown != cur_shown || cr.x != cur_old.x || cr.y != cur_old.y || cr.w != cur_old.w || cr.h != cur_old.h) {
        if (cur_shown > 0) present[np++] = cur_old;
        if (shown) present[np++] = cr;
        cur_shown = shown;
        cur_old = cr;
    }
    /* parlaklik, gece isigi vb. degistiyse ekranin tamami yeniden yazilir */
    if (present_sig() != vram_sig) {
        vram_sig = present_sig();
        vram_invalidate();
        present[np++] = rect_(0, 0, W, H);
    }
    if (!np) return 0;
    Rect vis = rinter(cr, rect_(0, 0, W, H));
    if (shown) {
        for (int y = 0; y < vis.h; y++)
            memcpy(cur_save + y * CUR_MAX, back.px + (u64)(vis.y + y) * W + vis.x, (u64)vis.w * 4);
        G = &back;
        clip_reset(G);
        int k = cursor_id();
        if (cfg.cursor_size) blit_scaled((float)cr.x, (float)cr.y, (float)cr.w, (float)cr.h, cursors[k].px, cursors[k].w, cursors[k].h, cursors[k].w, 255);
        else blit(cr.x, cr.y, cursors[k].px, cursors[k].w, cursors[k].h, 255);
    }
    if (zoom_active()) present_zoom();
    else for (int i = 0; i < np; i++) present_rect(present[i]);
    if (shown)
        for (int y = 0; y < vis.h; y++)
            memcpy(back.px + (u64)(vis.y + y) * W + vis.x, cur_save + y * CUR_MAX, (u64)vis.w * 4);
    BENCH_END(bench_present, st);
    return 1;
}

/* ================= cozunurluk ================= */
static int apply_mode(u32 mode) {
    if (ERR(gop->SetMode(gop, mode))) return 0;
    W = gop->mode->info->w;
    H = gop->mode->info->h;
    back = surf(back.px, W, H); /* tamponlar en buyuk moda gore ayrildi */
    svga_enable_traces();
    vram_invalidate(); /* SetMode ekrani temizler */
    wallpaper_load(cfg.wall, wall_px);
    make_blur_wall();
    wall_fade = 1;
    G = &back;
    clip_reset(G);
    for (int i = 0; i < MAXWIN; i++) {
        Win *w = &wins[i];
        if (!w->used) continue;
        if (w->anim == AN_CLOSE) { win_destroy(w); continue; }
        if (w->anim == AN_MIN) w->minimized = 1;
        w->anim = AN_NONE;
        if (w->tam) w->f = rect_(0, 0, W, H);
        else if (w->zoomed) w->f = zoom_rect();
        else {
            w->f.w = imin(w->f.w, W - 16);
            w->f.h = imin(w->f.h, H - MENU_H - dock_space() - 16);
            w->f.x = iclamp(w->f.x, 8, W - w->f.w - 8);
            w->f.y = iclamp(w->f.y, MENU_H + 4, imax(H - w->f.h - dock_space() - 10, MENU_H + 4));
        }
#ifdef TALA_LINUX
        if (w->dis) dis_boyutlandir(w, w->tam ? rect_(0, 0, W, H) : w->f, 0);
#endif
        win_buffer(w);
        w->redraw = 1;
    }
    Panel *ps[] = {&menup, &spot, &ccp, &ncenter, &banner, &switcher, &thumb};
    for (int i = 0; i < 7; i++) ps[i]->open = 0;
    menu_open = MB_NONE;
    panel_size(&menubar, rect_(0, 0, W, MENU_H));
    if (alertp.open) panel_size(&alertp, rect_((W - alertp.r.w) / 2, (H - alertp.r.h) / 3 + 20, alertp.r.w, alertp.r.h));
    lp_open = 0;
    lp_closing = 0;
    mc_mode = 0;
    mc_t = 0;
    ptr_fx = fclamp(ptr_fx, 0, (float)(W - 1));
    ptr_fy = fclamp(ptr_fy, 0, (float)(H - 1));
    mouse_x = (int)ptr_fx;
    mouse_y = (int)ptr_fy;
    cur_shown = -1;
    lock_redraw = 1;
    desk_gen = 0;
    dock_layout();
    dirty_all();
    dirty_menubar();
    return 1;
}
static u64 res_deadline;
static u32 res_prev;
static int res_secs;
static void res_finish(int keep) {
    res_deadline = 0;
    if (keep) {
        cfg.res_w = W;
        cfg.res_h = H;
        settings_changed();
    } else if (apply_mode(res_prev)) redraw_app(APP_SETTINGS);
}
static void res_cb(int b, const CH *t) {
    (void)t;
    if (res_deadline) res_finish(b == 1);
}
static void set_resolution(int i) {
    if (i < 0 || i >= nvmodes || (vmodes[i].w == W && vmodes[i].h == H)) return;
    u32 prev = gop->mode->mode;
    if (!apply_mode(vmodes[i].mode)) {
        alert(IC_CAUTION, u"Çözünürlük değiştirilemedi", u"Aygıt yazılımı bu modu reddetti.", u"Tamam", NULL, NULL, NULL);
        return;
    }
    res_prev = prev;
    res_secs = 15;
    res_deadline = now_us() + 15000000;
    alert(IC_COMPUTER, u"Bu çözünürlük korunsun mu?", u"15 saniye içinde onaylanmazsa eski çözünürlüğe dönülecek.",
          u"Koru", u"Geri Al", NULL, res_cb);
}
static void res_tick(u64 t) {
    if (!res_deadline) return;
    if ((i64)(t - res_deadline) >= 0) {
        if (al.cb == res_cb) {
            al.cb = NULL;
            panel_close(&alertp);
        }
        res_finish(0);
        return;
    }
    int left = (int)((res_deadline - t + 999999) / 1000000);
    if (left != res_secs && al.cb == res_cb) {
        res_secs = left;
        fmt(al.msg, 400, u"%d saniye içinde onaylanmazsa eski çözünürlüğe dönülecek.", left);
        alertp.redraw = 1;
    }
}
