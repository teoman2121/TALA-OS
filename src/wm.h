/* Pencere yoneticisi: acma/kapama, genie kucultme, buyutme, Mission Control */
static Surf back;            /* ekranin birlestirildigi tampon */
static u32 *blur_wall;       /* bulanik duvar kagidi: kenar cubuklari icin */
static u32 win_serial;
static int mouse_x, mouse_y, mouse_btn;
static float ptr_fx, ptr_fy; /* alt piksel fare konumu */

enum { A_CLOSE = -1, A_MIN = -2, A_ZOOM = -3 };
#define MENU_H 28
static int dock_space(void) { return cfg.autohide ? 0 : cfg.dock; }

static void dock_min_target(Win *w, int *x, int *y);

static float ease_out(float t) { float u = 1 - t; return 1 - u * u * u; }
static float ease_io(float t) { return t < 0.5f ? 4 * t * t * t : 1 - (-2 * t + 2) * (-2 * t + 2) * (-2 * t + 2) / 2; }
static float ease_spring(float t) { /* hafif tasmali macOS acilisi */
    float u = 1 - t;
    return 1 - u * u * (u * 1.6f - 0.6f * t);
}
static float lerpf(float a, float b, float t) { return a + (b - a) * t; }

static int win_index(const Win *w) { return (int)(w - wins); }

static void zo_remove(int i) {
    for (int k = 0; k < nz; k++)
        if (zo[k] == i) {
            for (; k < nz - 1; k++) zo[k] = zo[k + 1];
            nz--;
            return;
        }
}
static void zo_top(int i) {
    zo_remove(i);
    zo[nz++] = i;
}

static int win_live(const Win *w) { return w->used && !w->minimized && w->anim != AN_CLOSE && w->anim != AN_MIN; }

static Win *win_active(void) {
    for (int k = nz - 1; k >= 0; k--)
        if (win_live(&wins[zo[k]])) return &wins[zo[k]];
    return NULL;
}
static int app_window_count(int app) {
    int n = 0;
    for (int i = 0; i < MAXWIN; i++)
        if (wins[i].used && wins[i].app == app && wins[i].anim != AN_CLOSE) n++;
    return n;
}
static Win *app_window(int app) {
    for (int k = nz - 1; k >= 0; k--)
        if (wins[zo[k]].app == app && wins[zo[k]].anim != AN_CLOSE) return &wins[zo[k]];
    return NULL;
}

static void win_redraw(Win *w) { w->redraw = 1; }
static void redraw_app(int app) {
    for (int i = 0; i < MAXWIN; i++)
        if (wins[i].used && wins[i].app == app) wins[i].redraw = 1;
}
static void redraw_all_windows(void) {
    for (int i = 0; i < MAXWIN; i++)
        if (wins[i].used) wins[i].redraw = 1;
}

static void win_buffer(Win *w) {
    int need = w->f.w * w->f.h;
    if (need > w->cap) {
        if (w->cap) need += need / 4; /* buyutulen pencere: her adimda yeniden ayirma */
        xfree(w->mem);
        w->mem = xalloc((u64)need * 4);
        w->cap = w->mem ? need : 0;
    }
    w->s = surf(w->mem, w->f.w, w->f.h);
}

static int slow_anim; /* macOS gibi: Shift ile kucultme agir cekimde oynar */
static int dur_ms(int ms) { return cfg.reduce_motion ? 1 : slow_anim ? ms * 8 : ms; }

static void anim_start(Win *w, int kind, int ms) {
    w->anim = kind;
    w->t0 = now_us();
    w->dur = dur_ms(ms) * 1000;
    w->t = 0;
    dirty_win(w);
}

static Rect rect_scaled(Rect r, float k) {
    int w = (int)(r.w * k), h = (int)(r.h * k);
    return rect_(r.x + (r.w - w) / 2, r.y + (r.h - h) / 2, w, h);
}

static void win_focus(Win *w) {
    Win *old = win_active();
    zo_top(win_index(w));
#ifdef TALA_LINUX
    for (int i = 0; i < MAXWIN; i++) /* iletisim kutulari sahiplerinin ustunde kalir */
        if (w->dis && wins[i].used && wins[i].ust == w->dis && win_live(&wins[i])) { zo_top(i); dirty_win(&wins[i]); w = &wins[i]; i = -1; }
#endif
    if (old != w) {
        if (old) { old->redraw = 1; dirty_win(old); }
        w->redraw = 1;
        dirty_win(w);
        dirty_menubar();
        dirty_dock();
    }
}

/* bos kayda pencere yerlestirir; win_show gosterir */
static Win *win_new(int app, int ww, int wh) {
    int i = 0;
    while (i < MAXWIN && wins[i].used) i++;
    if (i == MAXWIN) {
        alert(IC_CAUTION, u"Çok fazla pencere açık", u"Yeni pencere açmadan önce birkaç pencere kapatın.", u"Tamam", NULL, NULL, NULL);
        return NULL;
    }
    Win *w = &wins[i];
    u32 *mem = w->mem;
    int cap = w->cap;
    memset(w, 0, sizeof *w);
    w->mem = mem;
    w->cap = cap;
    w->used = 1;
    w->app = app;
    w->serial = ++win_serial;
    ww = imin(ww, W - 40);
    wh = imin(wh, H - MENU_H - dock_space() - 40);
    int count = app_window_count(app) - 1 + (nz % 5);
    int x = (W - ww) / 2 + count * 26 - 40, y = MENU_H + imax((H - MENU_H - dock_space() - 24 - wh) / 2, 8) + count * 22 - 20;
    w->f = rect_(iclamp(x, 8, W - ww - 8), iclamp(y, MENU_H + 6, H - wh - 8), ww, wh);
    w->titlebar = 52;
    w->radius = 12;
    w->ui.h = w->hits;
    w->ui.cap = MAXHIT;
    w->ui.mx = w->ui.my = -10000;
    scpy(w->title, APPS[app].name, 96);
    win_buffer(w);
    if (!w->mem) { w->used = 0; return NULL; }
    Win *old = win_active();
    zo_top(i);
    if (old) { old->redraw = 1; dirty_win(old); }
    return w;
}
static void win_show(Win *w) {
    w->redraw = 1;
    w->from = rect_scaled(w->f, 0.88f);
    w->to = w->f;
    anim_start(w, AN_OPEN, 260);
    dirty_menubar();
    dirty_dock();
}
static Win *open_app(int app, const CH *arg) {
    const App *a = &APPS[app];
    if (app == APP_BROWSER || app >= APP_COUNT || (app == APP_STORE && !a->open)) { uyg_ac(app, arg); return NULL; }
    if (!a->multi) {
        Win *w = app_window(app);
        if (w) {
            if (w->minimized) win_restore(w);
            else win_focus(w);
            if (arg && a->open) { a->open(w, arg); w->redraw = 1; }
            return w;
        }
    }
    Win *w = win_new(app, a->w, a->h);
    if (!w) return NULL;
    if (a->open) a->open(w, arg);
    win_show(w);
    launch_bounce(app);
    return w;
}

static void win_destroy(Win *w) {
    DIS(if (w->dis) k_unut(w->dis);)
    if (APPS[w->app].close) APPS[w->app].close(w);
    xfree(w->st);
    w->st = NULL;
    w->used = 0;
    w->anim = AN_NONE;
    zo_remove(win_index(w));
    dirty_dock();
}

static void win_close_now(Win *w) {
    if (w->anim == AN_CLOSE) return;
    if (w->minimized) { win_destroy(w); return; }
    w->from = w->f;
    w->to = rect_scaled(w->f, 0.92f);
    anim_start(w, AN_CLOSE, 180);
    Win *n = win_active();
    if (n) { n->redraw = 1; dirty_win(n); }
    dirty_menubar();
}

static void win_close(Win *w) {
    DIS(if (w->dis) { dis_kapat_iste(w); return; }) /* Linux uygulamasi kaydetmeyi sorabilir */
    win_close_now(w);
}

static void app_quit(int app) {
    for (int i = 0; i < MAXWIN; i++)
        if (wins[i].used && wins[i].app == app) {
            win_close(&wins[i]);
        }
    dirty_menubar();
}

static void win_minimize(Win *w) {
    if (w->minimized || w->anim == AN_MIN) return;
    w->minimized = 1; /* dock hedefini hesaplamak icin once isaretle */
    dock_min_target(w, &w->dock_x, &w->dock_y);
    w->minimized = 0;
    anim_start(w, AN_MIN, 460);
    Win *n = win_active();
    if (n) { n->redraw = 1; dirty_win(n); }
    dirty_menubar();
    dirty_dock();
}

static void win_restore(Win *w) {
    if (!w->minimized) return;
    dock_min_target(w, &w->dock_x, &w->dock_y);
    w->minimized = 0;
    w->redraw = 1;
    win_focus(w);
    anim_start(w, AN_RESTORE, 420);
    dirty_dock();
}

static Rect zoom_rect(void) { return rect_(6, MENU_H + 4, W - 12, H - MENU_H - dock_space() - (cfg.autohide ? 10 : 36)); }
static void win_zoom(Win *w) {
    if (w->no_resize) return;
    DIS(if (w->dis) { dis_zoom(w); return; })
    Rect to;
    if (w->zoomed) to = w->saved;
    else {
        w->saved = w->f;
        to = zoom_rect();
    }
    w->zoomed = !w->zoomed;
    w->from = w->f;
    dirty_win(w);
    w->f = to;
    w->to = to;
    win_buffer(w);
    w->redraw = 1;
    anim_start(w, AN_ZOOM, 300);
}

/* bulanik duvar kagidi ustune saydam icerik */
static inline u32 vib(u32 c, int x, int y) {
    if ((c >> 24) == 255) return c;
    x = iclamp(x, 0, W - 1);
    y = iclamp(y, 0, H - 1);
    return over(blur_wall[(u64)y * W + x], c) | 0xFF000000u;
}

/* pencere satirinin [x, xe) araligi: 8'li opak bloklar dogrudan kopyalanir */
static inline void comp_span(u32 *d, const u32 *s, int x, int xe, int y) {
    for (; x + 8 <= xe; x += 8) {
        const u32 *p = s + x;
        if ((p[0] & p[1] & p[2] & p[3] & p[4] & p[5] & p[6] & p[7]) >= 0xFF000000u) {
            u32 *q = d + x;
            u32 a = p[0], b = p[1], c = p[2], e = p[3], f = p[4], g = p[5], h = p[6], i = p[7];
            q[0] = a; q[1] = b; q[2] = c; q[3] = e; q[4] = f; q[5] = g; q[6] = h; q[7] = i;
        } else
            for (int k = x; k < x + 8; k++) d[k] = vib(s[k], k, y);
    }
    for (; x < xe; x++) d[x] = vib(s[x], x, y);
}

/* Linux pencereleri: saydam yerlerde bulanik duvar kagidi degil arkadaki goruntu gorunur */
static void comp_span_alfa(u32 *d, const u32 *s, int x, int xe) {
    for (; x + 8 <= xe; x += 8) {
        const u32 *p = s + x;
        if ((p[0] & p[1] & p[2] & p[3] & p[4] & p[5] & p[6] & p[7]) >= 0xFF000000u) memcpy(d + x, p, 32);
        else for (int k = x; k < x + 8; k++) d[k] = over(d[k], s[k]) | 0xFF000000u;
    }
    for (; x < xe; x++) d[x] = over(d[x], s[x]) | 0xFF000000u;
}
static void composite_dis(const Win *w, int focused) {
    Rect f = w->f;
    int r = w->tam ? 0 : w->radius;
    if (r) shadow(f, r, focused ? 44 : 24, focused ? 16 : 8, focused ? 120 : 70);
    int y0 = imax(f.y, G->y0), y1 = imin(f.y + f.h, G->y1), x0 = imax(f.x, G->x0), x1 = imin(f.x + f.w, G->x1);
    float cx = f.x + f.w / 2.0f, cy = f.y + f.h / 2.0f;
    for (int y = y0; y < y1; y++) {
        const u32 *s = w->mem + (u64)(y - f.y) * f.w - f.x;
        u32 *d = G->px + (u64)y * G->pitch;
        int kose = y < f.y + r || y >= f.y + f.h - r;
        int m0 = kose ? imin(imax(x0, f.x + r), x1) : x0, m1 = kose ? imax(imin(x1, f.x + f.w - r), m0) : x1;
        comp_span_alfa(d, s, m0, m1);
        for (int x = x0; x < x1; x++) {
            if (x == m0) { x = m1; if (x >= x1) break; }
            int k = cov_of(-sdbox(x + 0.5f, y + 0.5f, cx, cy, f.w / 2.0f, f.h / 2.0f, (float)r));
            if (k) d[x] = lerp32(d[x], over(d[x], s[x]) | 0xFF000000u, (u32)(k + (k >> 7)));
        }
    }
    if (r) rline(f.x, f.y, f.w, f.h, r, 1, cfg.dark ? RGBA(0xFFFFFF, 38) : RGBA(0x000000, 40));
}

static void composite_win(const Win *w, int focused) {
    if (w->dis) { composite_dis(w, focused); return; }
    Rect f = w->f;
    shadow(f, w->radius, focused ? 44 : 24, focused ? 16 : 8, focused ? 120 : 70);
    int y0 = imax(f.y, G->y0), y1 = imin(f.y + f.h, G->y1);
    int x0 = imax(f.x, G->x0), x1 = imin(f.x + f.w, G->x1);
    int r = w->radius;
    float cx = f.x + f.w / 2.0f, cy = f.y + f.h / 2.0f;
    for (int y = y0; y < y1; y++) {
        const u32 *s = w->mem + (u64)(y - f.y) * f.w - f.x;
        u32 *d = G->px + (u64)y * G->pitch;
        int corner_row = y < f.y + r || y >= f.y + f.h - r;
        if (!corner_row) { comp_span(d, s, x0, x1, y); continue; }
        int m0 = imax(x0, f.x + r), m1 = imin(x1, f.x + f.w - r);
        for (int x = x0; x < x1; x++) {
            if (x == m0 && m1 > m0) { comp_span(d, s, m0, m1, y); x = m1 - 1; continue; }
            u32 c = vib(s[x], x, y);
            if (x < f.x + r || x >= f.x + f.w - r) {
                int k = cov_of(-sdbox(x + 0.5f, y + 0.5f, cx, cy, f.w / 2.0f, f.h / 2.0f, (float)r));
                if (k < 255) c = lerp32(d[x], c, (u32)(k + (k >> 7)));
            }
            d[x] = c;
        }
    }
    rline(f.x, f.y, f.w, f.h, r, 1, cfg.dark ? RGBA(0xFFFFFF, 38) : RGBA(0x000000, 40));
}

/* olceklenmis pencere (animasyonlar) */
static void composite_scaled(const Win *w, float dx, float dy, float dw, float dh, int alpha, int focused) {
    if (alpha <= 0 || dw < 2 || dh < 2) return;
    float k = dw / w->f.w;
    int r = imax((int)(w->radius * k), 2);
    Rect rr = rect_((int)dx, (int)dy, (int)(dw + 0.5f), (int)(dh + 0.5f));
    shadow(rr, r, imax((int)(36 * k), 8), imax((int)(14 * k), 2), (focused ? 110 : 70) * alpha / 255);
    int sw = w->s.w, sh = w->s.h;
    int x0 = imax(rr.x, G->x0), y0 = imax(rr.y, G->y0), x1 = imin(rr.x + rr.w, G->x1), y1 = imin(rr.y + rr.h, G->y1);
    i64 stepx = (i64)(sw * 65536.0f / dw), stepy = (i64)(sh * 65536.0f / dh);
    float cx = dx + dw / 2, cy = dy + dh / 2;
    for (int y = y0; y < y1; y++) {
        i64 fy = (i64)((y + 0.5f - dy) * (float)stepy) - 32768;
        int iy = iclamp((int)(fy >> 16), 0, sh - 1);
        u32 ty = (u32)(fy >> 8) & 255;
        const u32 *r0 = w->mem + (u64)iy * sw, *r1 = w->mem + (u64)imin(iy + 1, sh - 1) * sw;
        u32 *d = G->px + (u64)y * G->pitch;
        int corner_row = y < rr.y + r || y >= rr.y + rr.h - r;
        i64 fx = (i64)((x0 + 0.5f - dx) * (float)stepx) - 32768;
        for (int x = x0; x < x1; x++, fx += stepx) {
            int ix = iclamp((int)(fx >> 16), 0, sw - 1), ix1 = imin(ix + 1, sw - 1);
            u32 tx = (u32)(fx >> 8) & 255;
            u32 c = lerp32(lerp32(r0[ix], r0[ix1], tx), lerp32(r1[ix], r1[ix1], tx), ty);
            c = vib(c, x, y);
            int a = alpha;
            if (corner_row && (x < rr.x + r || x >= rr.x + rr.w - r))
                a = a * cov_of(-sdbox(x + 0.5f, y + 0.5f, cx, cy, dw / 2, dh / 2, (float)r)) / 255;
            if (a >= 255) d[x] = c;
            else if (a > 0) d[x] = lerp32(d[x], c, (u32)(a + (a >> 7)));
        }
    }
}

/* genie: pencere satir satir daralarak Dock'a akar. t: 0 pencere, 1 dock */
static void composite_genie(const Win *w, float t) {
    Rect f = w->f;
    float squeeze = ease_io(fclamp(t / 0.55f, 0, 1));
    float slide = ease_io(fclamp((t - 0.25f) / 0.75f, 0, 1));
    float ty = (float)w->dock_y, tx = (float)w->dock_x;
    float top = lerpf((float)f.y, ty, slide);
    float bottom = lerpf((float)(f.y + f.h), ty + 4, squeeze);
    if (bottom - top < 1) return;
    float half = cfg.dock * 0.45f;
    int alpha = t > 0.85f ? (int)(255 * (1 - (t - 0.85f) / 0.15f)) : 255;
    int sw = w->s.w, sh = w->s.h;
    for (int y = imax((int)top, G->y0); y < imin((int)bottom + 1, G->y1); y++) {
        float v = (y + 0.5f - top) / (bottom - top);
        if (v < 0 || v >= 1) continue;
        float p = fclamp((y - (float)f.y) / (ty - f.y > 1 ? ty - f.y : 1), 0, 1);
        float bend = p * p * (3 - 2 * p) * squeeze;
        if (slide > 0) bend = bend + (1 - bend) * slide * slide;
        float left = lerpf((float)f.x, tx - half, bend), right = lerpf((float)(f.x + f.w), tx + half, bend);
        float rw = right - left;
        if (rw < 1) continue;
        int sy = iclamp((int)(v * sh), 0, sh - 1);
        const u32 *src = w->mem + (u64)sy * sw;
        u32 *d = G->px + (u64)y * G->pitch;
        i64 step = (i64)(sw * 65536.0f / rw);
        int x0 = imax((int)left, G->x0), x1 = imin((int)(right + 1), G->x1);
        i64 fx = (i64)((x0 + 0.5f - left) * (float)step) - 32768;
        for (int x = x0; x < x1; x++, fx += step) {
            int ix = iclamp((int)(fx >> 16), 0, sw - 1);
            u32 tx_ = (u32)(fx >> 8) & 255;
            u32 c = lerp32(src[ix], src[imin(ix + 1, sw - 1)], tx_);
            c = vib(c, x, y);
            int a = alpha;
            if (x == x0) a = a * (int)(fclamp(x + 1 - left, 0, 1) * 255) / 255;
            if (x == x1 - 1) a = a * (int)(fclamp(right - x, 0, 1) * 255) / 255;
            if (a >= 255) d[x] = c;
            else if (a > 0) d[x] = lerp32(d[x], c, (u32)(a + (a >> 7)));
        }
    }
}

/* olcek efekti: pencere kuculerek Dock'a gider. t: 0 pencere, 1 dock */
static void composite_shrink(const Win *w, float t) {
    float e = ease_io(fclamp(t, 0, 1));
    float tw = cfg.dock * 0.9f, th = tw * w->f.h / w->f.w;
    float x = lerpf((float)w->f.x, w->dock_x - tw / 2, e), y = lerpf((float)w->f.y, w->dock_y - th / 2, e);
    float ww = lerpf((float)w->f.w, tw, e), hh = lerpf((float)w->f.h, th, e);
    composite_scaled(w, x, y, ww, hh, t > 0.85f ? (int)(255 * (1 - (t - 0.85f) / 0.15f)) : 255, 0);
}

/* ---- Mission Control / Masaustunu goster ---- */
static int mc_mode; /* 0 kapali, 1 mission, 2 masaustu */
static int mc_closing;
static float mc_t;
static int mc_hover = -1;

static void mc_layout(void) {
    int list[MAXWIN], n = 0;
    for (int k = 0; k < nz; k++)
        if (win_live(&wins[zo[k]])) list[n++] = zo[k];
    if (!n) return;
    if (mc_mode == 2) {
        for (int i = 0; i < n; i++) {
            Win *w = &wins[list[i]];
            int left = w->f.x + w->f.w / 2 < W / 2;
            w->mc = rect_(left ? -w->f.w + 30 : W - 30, w->f.y, w->f.w, w->f.h);
        }
        return;
    }
    int cols = 1;
    while (cols * cols < n) cols++;
    int rows = (n + cols - 1) / cols;
    int ax = 80, ay = MENU_H + 60, aw = W - 160, ah = H - MENU_H - dock_space() - 130;
    int cw = aw / cols, ch = ah / rows;
    for (int i = 0; i < n; i++) {
        Win *w = &wins[list[i]];
        int r = i / cols, c = i % cols;
        int inrow = r == rows - 1 ? n - r * cols : cols;
        int offx = (cols - inrow) * cw / 2;
        float k = fclamp((float)(cw - 40) / w->f.w, 0, 1);
        float k2 = (float)(ch - 60) / w->f.h;
        if (k2 < k) k = k2;
        int ww = (int)(w->f.w * k), wh = (int)(w->f.h * k);
        w->mc = rect_(ax + offx + c * cw + (cw - ww) / 2, ay + r * ch + (ch - 30 - wh) / 2, ww, wh);
    }
}

static void mc_enter(int mode) {
    if (mc_mode) return;
    mc_mode = mode;
    mc_closing = 0;
    mc_hover = -1;
    mc_layout();
    dirty_all();
}
static void mc_exit(Win *focus) {
    if (!mc_mode) return;
    if (focus) win_focus(focus);
    mc_closing = 1;
    mc_hover = -1;
    dirty_all();
}

static Rect mc_rect(const Win *w) {
    float e = ease_io(mc_t);
    return rect_((int)lerpf((float)w->f.x, (float)w->mc.x, e), (int)lerpf((float)w->f.y, (float)w->mc.y, e),
                 (int)lerpf((float)w->f.w, (float)w->mc.w, e), (int)lerpf((float)w->f.h, (float)w->mc.h, e));
}

/* tum pencereleri ciz (G: back, kirpma: kirli bolge) */
static int tam_ekran(void) { /* one alinmis pencere tum ekrani kapliyor */
    Win *w = win_active();
    return w && w->tam && !mc_mode && w->anim == AN_NONE;
}
static void compose_windows(void) {
    Win *act = win_active();
    for (int k = tam_ekran() ? nz - 1 : 0; k < nz; k++) {
        Win *w = &wins[zo[k]];
        if (!w->used || !w->mem) continue;
        if (w->minimized && w->anim == AN_NONE) continue;
        int focused = w == act;
        if (w->anim == AN_NONE) {
            if (mc_mode && mc_t > 0) {
                Rect m = mc_rect(w);
                composite_scaled(w, m.x, m.y, m.w, m.h, 255, focused);
                if (mc_hover == zo[k] && mc_mode == 1) rline(m.x - 4, m.y - 4, m.w + 8, m.h + 8, 12, 4, T.accent);
            } else composite_win(w, focused);
            continue;
        }
        float t = w->t;
        if (cfg.min_effect && (w->anim == AN_MIN || w->anim == AN_RESTORE)) composite_shrink(w, w->anim == AN_MIN ? t : 1 - t);
        else if (w->anim == AN_MIN) composite_genie(w, t);
        else if (w->anim == AN_RESTORE) composite_genie(w, 1 - t);
        else {
            float e = w->anim == AN_OPEN ? ease_spring(t) : w->anim == AN_ZOOM ? ease_io(t) : ease_out(t);
            float x = lerpf((float)w->from.x, (float)w->to.x, e), y = lerpf((float)w->from.y, (float)w->to.y, e);
            float ww = lerpf((float)w->from.w, (float)w->to.w, e), hh = lerpf((float)w->from.h, (float)w->to.h, e);
            int alpha = w->anim == AN_OPEN ? (int)(255 * fclamp(t * 2.2f, 0, 1))
                        : w->anim == AN_CLOSE ? (int)(255 * (1 - t)) : 255;
            composite_scaled(w, x, y, ww, hh, alpha, 1);
        }
    }
}
#ifdef TALA_LINUX
/* uygulamalarin acilir menuleri: pencerelerin ustunde, kendi cizicisiyle (tek is parcacigi) */
static void linux_katmanlari(void) {
    int kirp[4] = {G->x0, G->y0, G->x1 - G->x0, G->y1 - G->y0};
    if (mc_mode) return;
    for (int k = 0; k < nz; k++) {
        Win *w = &wins[zo[k]];
        if (w->used && w->dis && !w->minimized && w->anim == AN_NONE)
            k_katman_ciz(w->dis, G->px, G->pitch, kirp, w->f.x, w->f.y + (w->tam ? 0 : w->icerik_y));
    }
    k_katman_ciz(0, G->px, G->pitch, kirp, 0, 0);
}
#endif

static Rect anim_bounds(const Win *w) {
    Rect r = rgrow(w->f, 60);
    if (w->anim == AN_MIN || w->anim == AN_RESTORE) r = runion(r, rect_(w->dock_x - 80, w->dock_y - 40, 160, 80));
    if (w->anim != AN_MIN && w->anim != AN_RESTORE) r = runion(r, runion(rgrow(w->from, 60), rgrow(w->to, 60)));
    return r;
}

/* 1: animasyon suruyor */
static int wm_animate(u64 t) {
    int busy = 0;
    for (int i = 0; i < MAXWIN; i++) {
        Win *w = &wins[i];
        if (!w->used || w->anim == AN_NONE) continue;
        dirty(anim_bounds(w));
        float p = w->dur ? (float)(i64)(t - w->t0) / w->dur : 1;
        if (p < 0) p = 0;
        if (p < 1) { w->t = fclamp(p, 0, 1); busy = 1; continue; }
        int kind = w->anim;
        w->anim = AN_NONE;
        w->t = 1;
        if (kind == AN_CLOSE) win_destroy(w);
        else if (kind == AN_MIN) { w->minimized = 1; dirty_dock(); }
    }
    if (mc_mode) {
        float target = mc_closing ? 0 : 1;
        if (approach(&mc_t, target, 0.22f)) busy = 1;
        dirty_all();
        if (mc_closing && mc_t <= 0.001f) { mc_mode = 0; mc_closing = 0; mc_t = 0; }
    }
    return busy;
}

/* ---- pencere icerigi ---- */
static void traffic_lights(Win *w, int focused) {
    int cy = w->titlebar / 2, hover = w->ui.mx >= 10 && w->ui.mx < 76 && w->ui.my >= cy - 12 && w->ui.my < cy + 12;
    static const u32 cols[3] = {0xFF5F57, 0xFEBC2E, 0x28C840};
    for (int i = 0; i < 3; i++) {
        float cx = 20.0f + i * 20;
        u32 c = focused || hover ? RGB(cols[i]) : (cfg.dark ? RGB(0x55555A) : RGB(0xD6D6DA));
        if (i == 2 && w->no_resize) c = cfg.dark ? RGB(0x55555A) : RGB(0xD6D6DA);
        circle(cx, (float)cy, 6.3f, c);
        ring(cx, (float)cy, 6.3f, 0.8f, RGBA(0x000000, 40));
        if (hover) {
            u32 ink = RGBA(0x000000, 130);
            if (i == 0) { line(cx - 2.6f, cy - 2.6f, cx + 2.6f, cy + 2.6f, 1.3f, ink); line(cx + 2.6f, cy - 2.6f, cx - 2.6f, cy + 2.6f, 1.3f, ink); }
            if (i == 1) line(cx - 3.2f, (float)cy, cx + 3.2f, (float)cy, 1.4f, ink);
            if (i == 2 && !w->no_resize) { line(cx - 3, (float)cy, cx + 3, (float)cy, 1.4f, ink); line(cx, cy - 3.0f, cx, cy + 3.0f, 1.4f, ink); }
        }
        hit((int)cx - 8, cy - 8, 16, 16, i == 0 ? A_CLOSE : i == 1 ? A_MIN : A_ZOOM, 0);
    }
}

static void render_window(Win *w) {
    u64 t0 = now_us();
    win_buffer(w);
    Surf *old = G;
    G = &w->s;
    clip_reset(&w->s);
    U = &w->ui;
    U->n = 0;
    U->has_caret = 0;
    U->animating = 0;
    int focused = win_active() == w;
    fill(0, 0, w->f.w, w->f.h, T.bg);
    APPS[w->app].draw(w, w->f.w, w->f.h);
    if (!w->saydam && !w->tam) traffic_lights(w, focused);
    U = NULL;
    G = old;
    w->draw_us = (u32)(now_us() - t0);
}

/* bosta basit baslik cubugu */
static void titlebar(Win *w, const CH *title, int h) {
    w->titlebar = h;
    fill(0, 0, w->f.w, h, T.toolbar);
    fill(0, h - 1, w->f.w, 1, T.sep);
    const Font *f = FT(F_S13);
    text_cfit(f, w->f.w / 2, (h - lineh(f)) / 2, w->f.w - 180, title, win_active() == w ? T.text : T.text3);
}
