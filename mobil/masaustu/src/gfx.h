/* Yazilim cizim motoru: onceden carpilmis (premultiplied) ARGB yuzeyler */
typedef struct { u32 *px; int w, h, pitch; int x0, y0, x1, y1; } Surf;
typedef struct { int x, y, w, h; } Rect;

#define RGB(x) (0xFF000000u | (x))
#define RGBA(x, a) (((u32)(a) << 24) | (x))

/* Linux'ta buyuk alanlar yatay seritlere bolunup cekirdeklere dagitilir: hedef ve gecici tamponlar is parcacigina ozel */
#ifdef TALA_LINUX
#define ISP __thread
#else
#define ISP
#endif
static ISP Surf *G; /* gecerli hedef */

static Surf surf(u32 *px, int w, int h) { return (Surf){px, w, h, w, 0, 0, w, h}; }
static void clip_reset(Surf *s) { s->x0 = 0; s->y0 = 0; s->x1 = s->w; s->y1 = s->h; }

static Rect rect_(int x, int y, int w, int h) { return (Rect){x, y, w, h}; }
static int rempty(Rect r) { return r.w <= 0 || r.h <= 0; }
static Rect rinter(Rect a, Rect b) {
    int x = imax(a.x, b.x), y = imax(a.y, b.y);
    int w = imin(a.x + a.w, b.x + b.w) - x, h = imin(a.y + a.h, b.y + b.h) - y;
    return (Rect){x, y, w < 0 ? 0 : w, h < 0 ? 0 : h};
}
static Rect runion(Rect a, Rect b) {
    if (rempty(a)) return b;
    if (rempty(b)) return a;
    int x = imin(a.x, b.x), y = imin(a.y, b.y);
    return (Rect){x, y, imax(a.x + a.w, b.x + b.w) - x, imax(a.y + a.h, b.y + b.h) - y};
}
static Rect rgrow(Rect r, int n) { return (Rect){r.x - n, r.y - n, r.w + 2 * n, r.h + 2 * n}; }
static int rhit(Rect r, int x, int y) { return x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h; }

/* kirpma yigini */
static Rect clip_get(void) { return (Rect){G->x0, G->y0, G->x1 - G->x0, G->y1 - G->y0}; }
static void clip_set(Rect r) {
    Rect q = rinter(r, rect_(0, 0, G->w, G->h));
    G->x0 = q.x; G->y0 = q.y; G->x1 = q.x + q.w; G->y1 = q.y + q.h;
}
static Rect clip_push(Rect r) {
    Rect old = clip_get();
    clip_set(rinter(old, r));
    return old;
}
static void clip_pop(Rect old) { clip_set(old); }

static inline u32 scale_pm(u32 c, u32 k) {
    u32 rb = (c & 0x00FF00FF) * k + 0x00800080;
    rb = ((rb + ((rb >> 8) & 0x00FF00FF)) >> 8) & 0x00FF00FF;
    u32 ag = ((c >> 8) & 0x00FF00FF) * k + 0x00800080;
    ag = (ag + ((ag >> 8) & 0x00FF00FF)) & 0xFF00FF00;
    return rb | ag;
}
static inline u32 premul(u32 c) {
    u32 a = c >> 24;
    if (a == 255) return c;
    return (scale_pm(c, a) & 0x00FFFFFF) | (a << 24);
}
static inline u32 over(u32 d, u32 s) { return s + scale_pm(d, 255 - (s >> 24)); }
static inline u32 lerp32(u32 a, u32 b, u32 t) { /* t: 0..256 */
    u32 rb = (((a & 0x00FF00FF) * (256 - t) + (b & 0x00FF00FF) * t) >> 8) & 0x00FF00FF;
    u32 ag = ((((a >> 8) & 0x00FF00FF) * (256 - t) + ((b >> 8) & 0x00FF00FF) * t)) & 0xFF00FF00;
    return rb | ag;
}
static u32 mixrgb(u32 a, u32 b, float t) { return lerp32(a, b, (u32)iclamp((int)(t * 256), 0, 256)); }

static void fill(int x, int y, int w, int h, u32 c) {
    int x1 = imin(x + w, G->x1), y1 = imin(y + h, G->y1);
    x = imax(x, G->x0);
    y = imax(y, G->y0);
    u32 a = c >> 24;
    if (!a || x >= x1) return;
    u32 pm = premul(c);
    for (int j = y; j < y1; j++) {
        u32 *d = G->px + (u64)j * G->pitch;
        if (a == 255) for (int i = x; i < x1; i++) d[i] = pm;
        else for (int i = x; i < x1; i++) d[i] = over(d[i], pm);
    }
}
/* karistirmadan yaz: saydam (vibrancy) alanlar icin */
static void setfill(int x, int y, int w, int h, u32 c) {
    int x1 = imin(x + w, G->x1), y1 = imin(y + h, G->y1);
    x = imax(x, G->x0);
    y = imax(y, G->y0);
    u32 pm = premul(c);
    for (int j = y; j < y1; j++) {
        u32 *d = G->px + (u64)j * G->pitch;
        for (int i = x; i < x1; i++) d[i] = pm;
    }
}

static inline void plot(int x, int y, u32 solid, u32 k) { /* solid: opak renk, k: 0..255 */
    if (x < G->x0 || y < G->y0 || x >= G->x1 || y >= G->y1 || !k) return;
    u32 *d = G->px + (u64)y * G->pitch + x;
    *d = k >= 255 ? solid : over(*d, scale_pm(solid, k));
}

static inline int cov_of(float inside) { /* inside = r - mesafe */
    float c = inside + 0.5f;
    return c <= 0 ? 0 : c >= 1 ? 255 : (int)(c * 255.0f);
}

/* dort kosesi ayri yaricapli, yumusatilmis kutu; top/bot gecisli */
static void rrect_full(int x, int y, int w, int h, int rtl, int rtr, int rbr, int rbl, u32 top, u32 bot) {
    if (w <= 0 || h <= 0) return;
    int maxr = imin(w, h) / 2;
    rtl = imin(rtl, maxr); rtr = imin(rtr, maxr); rbr = imin(rbr, maxr); rbl = imin(rbl, maxr);
    int y0 = imax(y, G->y0), y1 = imin(y + h, G->y1);
    for (int j = y0; j < y1; j++) {
        u32 c = top == bot ? top : lerp32(top, bot, (u32)((j - y) * 256 / imax(h - 1, 1)));
        u32 a = c >> 24;
        if (!a) continue;
        u32 solid = c | 0xFF000000u;
        int fy = j - y, by = y + h - 1 - j;
        int rl = fy < rtl ? rtl : by < rbl ? rbl : 0;
        int rr = fy < rtr ? rtr : by < rbr ? rbr : 0;
        float dyl = fy < rtl ? (float)rtl - fy - 0.5f : (float)rbl - by - 0.5f;
        float dyr = fy < rtr ? (float)rtr - fy - 0.5f : (float)rbr - by - 0.5f;
        for (int i = 0; i < rl; i++) {
            float dx = (float)rl - i - 0.5f;
            plot(x + i, j, solid, (u32)cov_of(rl - fsqrt_(dx * dx + dyl * dyl)) * a / 255);
        }
        for (int i = 0; i < rr; i++) {
            float dx = (float)rr - i - 0.5f;
            plot(x + w - 1 - i, j, solid, (u32)cov_of(rr - fsqrt_(dx * dx + dyr * dyr)) * a / 255);
        }
        fill(x + rl, j, w - rl - rr, 1, c);
    }
}
static void rrect(int x, int y, int w, int h, int r, u32 c) { rrect_full(x, y, w, h, r, r, r, r, c, c); }
static void rgrad(int x, int y, int w, int h, int r, u32 top, u32 bot) { rrect_full(x, y, w, h, r, r, r, r, top, bot); }

/* yuvarlak kutu isaretli uzaklik */
static inline float sdbox(float px, float py, float cx, float cy, float hw, float hh, float r) {
    float qx = fabsf_(px - cx) - (hw - r), qy = fabsf_(py - cy) - (hh - r);
    float ax = qx > 0 ? qx : 0, ay = qy > 0 ? qy : 0;
    float in = qx > qy ? qx : qy;
    return fsqrt_(ax * ax + ay * ay) + (in < 0 ? in : 0) - r;
}

/* cerceve: t kalinliginda ic cizgi */
static void rline(int x, int y, int w, int h, int r, int t, u32 c) {
    u32 a = c >> 24, solid = c | 0xFF000000u;
    int y0 = imax(y, G->y0), y1 = imin(y + h, G->y1);
    float cx = x + w / 2.0f, cy = y + h / 2.0f;
    int edge = imax(r, t) + 1;
    for (int j = y0; j < y1; j++) {
        int middle = j >= y + edge && j < y + h - edge;
        for (int i = imax(x, G->x0); i < imin(x + w, G->x1); i++) {
            if (middle && i == x + t + 1) i = x + w - t - 1;
            float px = i + 0.5f, py = j + 0.5f;
            int o = cov_of(-sdbox(px, py, cx, cy, w / 2.0f, h / 2.0f, (float)r) - 0.0f);
            int in = cov_of(-sdbox(px, py, cx, cy, w / 2.0f - t, h / 2.0f - t, (float)imax(r - t, 0)));
            if (o > in) plot(i, j, solid, (u32)(o - in) * a / 255);
        }
    }
}

static void circle(float cx, float cy, float r, u32 c) {
    u32 a = c >> 24, solid = c | 0xFF000000u;
    for (int j = imax((int)(cy - r - 1), G->y0); j < imin((int)(cy + r + 2), G->y1); j++)
        for (int i = imax((int)(cx - r - 1), G->x0); i < imin((int)(cx + r + 2), G->x1); i++) {
            float dx = i + 0.5f - cx, dy = j + 0.5f - cy;
            plot(i, j, solid, (u32)cov_of(r - fsqrt_(dx * dx + dy * dy)) * a / 255);
        }
}
static void ring(float cx, float cy, float r, float t, u32 c) {
    u32 a = c >> 24, solid = c | 0xFF000000u;
    for (int j = imax((int)(cy - r - 1), G->y0); j < imin((int)(cy + r + 2), G->y1); j++)
        for (int i = imax((int)(cx - r - 1), G->x0); i < imin((int)(cx + r + 2), G->x1); i++) {
            float dx = i + 0.5f - cx, dy = j + 0.5f - cy, d = fsqrt_(dx * dx + dy * dy);
            int v = cov_of(r - d) - cov_of(r - t - d);
            if (v > 0) plot(i, j, solid, (u32)v * a / 255);
        }
}
/* yuvarlak uclu kalin cizgi */
static void line(float x0, float y0, float x1, float y1, float wd, u32 c) {
    float r = wd / 2, dx = x1 - x0, dy = y1 - y0, len = dx * dx + dy * dy;
    u32 a = c >> 24, solid = c | 0xFF000000u;
    int bx0 = (int)((x0 < x1 ? x0 : x1) - r - 1), bx1 = (int)((x0 > x1 ? x0 : x1) + r + 2);
    int by0 = (int)((y0 < y1 ? y0 : y1) - r - 1), by1 = (int)((y0 > y1 ? y0 : y1) + r + 2);
    for (int j = imax(by0, G->y0); j < imin(by1, G->y1); j++)
        for (int i = imax(bx0, G->x0); i < imin(bx1, G->x1); i++) {
            float px = i + 0.5f - x0, py = j + 0.5f - y0;
            float t = len > 0 ? fclamp((px * dx + py * dy) / len, 0, 1) : 0;
            float ex = px - t * dx, ey = py - t * dy;
            plot(i, j, solid, (u32)cov_of(r - fsqrt_(ex * ex + ey * ey)) * a / 255);
        }
}

static void mask(int x, int y, const u8 *m, int w, int h, u32 c) {
    u32 ca = c >> 24, solid = c | 0xFF000000u;
    int y0 = imax(0, G->y0 - y), y1 = imin(h, G->y1 - y);
    int x0 = imax(0, G->x0 - x), x1 = imin(w, G->x1 - x);
    for (int j = y0; j < y1; j++) {
        const u8 *s = m + (u64)j * w;
        u32 *d = G->px + (u64)(y + j) * G->pitch + x;
        for (int i = x0; i < x1; i++) {
            u32 k = s[i];
            if (!k) continue;
            if (ca != 255) k = (k * ca + 127) / 255;
            d[i] = k >= 255 ? solid : over(d[i], scale_pm(solid, k));
        }
    }
}

/* premultiplied goruntu */
static void blit(int x, int y, const u32 *s, int w, int h, int op) {
    int y0 = imax(0, G->y0 - y), y1 = imin(h, G->y1 - y);
    int x0 = imax(0, G->x0 - x), x1 = imin(w, G->x1 - x);
    for (int j = y0; j < y1; j++) {
        const u32 *p = s + (u64)j * w;
        u32 *d = G->px + (u64)(y + j) * G->pitch + x;
        for (int i = x0; i < x1; i++) {
            u32 v = p[i];
            if (op < 255) v = scale_pm(v, op);
            if (!v) continue;
            d[i] = (v >> 24) == 255 ? v : over(d[i], v);
        }
    }
}

/* cift dogrusal olcekleme */
static void blit_scaled(float dx, float dy, float dw, float dh, const u32 *s, int sw, int sh, int pitch, int op) {
    if (dw < 1 || dh < 1) return;
    int x0 = imax((int)dx, G->x0), y0 = imax((int)dy, G->y0);
    int x1 = imin((int)(dx + dw + 0.999f), G->x1), y1 = imin((int)(dy + dh + 0.999f), G->y1);
    i64 stepx = (i64)((float)sw * 65536.0f / dw), stepy = (i64)((float)sh * 65536.0f / dh);
    for (int j = y0; j < y1; j++) {
        i64 fy = (i64)((j + 0.5f - dy) * (float)stepy) - 32768;
        int cy = (int)(fy >> 16);
        u32 ty = (u32)(fy >> 8) & 255;
        if (cy < 0) { cy = 0; ty = 0; }
        if (cy >= sh - 1) { cy = sh - 1; ty = 0; }
        const u32 *r0 = s + (u64)cy * pitch, *r1 = ty ? r0 + pitch : r0;
        u32 *d = G->px + (u64)j * G->pitch;
        i64 fx = (i64)((x0 + 0.5f - dx) * (float)stepx) - 32768;
        for (int i = x0; i < x1; i++, fx += stepx) {
            int cx = (int)(fx >> 16);
            u32 tx = (u32)(fx >> 8) & 255;
            if (cx < 0) { cx = 0; tx = 0; }
            if (cx >= sw - 1) { cx = sw - 1; tx = 0; }
            int cx1 = tx ? cx + 1 : cx;
            u32 v = lerp32(lerp32(r0[cx], r0[cx1], tx), lerp32(r1[cx], r1[cx1], tx), ty);
            if (op < 255) v = scale_pm(v, op);
            if (v) d[i] = (v >> 24) == 255 ? v : over(d[i], v);
        }
    }
}

/* golgenin bir satir parcasi; karekok yalnizca koselerde gerekir */
static inline void shadow_span(u32 *p, int i, int end, float cx, float ex, float qy, float rad, int blur,
                               const u8 *lut, int alpha) {
    for (; i < end; i++) {
        float qx = fabsf_(i + 0.5f - cx) - ex;
        float d = (qx > 0 && qy > 0) ? fsqrt_(qx * qx + qy * qy) - rad : (qx > qy ? qx : qy) - rad;
        if (d >= blur) continue;
        int id = d < -blur ? -blur : (int)d;
        u32 a = (u32)lut[id + blur] * alpha / 255;
        if (a) p[i] = scale_pm(p[i], 255 - a) | 0xFF000000u;
    }
}

/* yumusak pencere golgesi (hedef opak olmali) */
static void shadow(Rect r, int rad, int blur, int dy, int alpha) {
    if (alpha <= 0) return;
    static ISP u8 lut[256];
    static ISP int lut_blur = -1;
    if (lut_blur != blur) {
        lut_blur = blur;
        for (int d = -blur; d <= blur && d + blur < 256; d++) {
            float t = fclamp((d + blur * 0.45f) / (blur * 1.45f), 0, 1);
            lut[d + blur] = (u8)(255.0f * (1 - t) * (1 - t));
        }
    }
    float cx = r.x + r.w / 2.0f, cy = r.y + r.h / 2.0f + dy;
    float ex = r.w / 2.0f - rad, ey = r.h / 2.0f - rad;
    int y0 = imax(r.y - blur + dy, G->y0), y1 = imin(r.y + r.h + blur + dy, G->y1);
    int xa = imax(r.x - blur, G->x0), xb = imin(r.x + r.w + blur, G->x1);
    int m0 = imax(r.x + rad, xa), m1 = imin(r.x + r.w - rad, xb); /* duz kenar sutunlari */
    for (int j = y0; j < y1; j++) {
        u32 *p = G->px + (u64)j * G->pitch;
        float qy = fabsf_(j + 0.5f - cy) - ey;
        if (j >= r.y + rad && j < r.y + r.h - rad) { /* ici pencere ortecek: yalnizca yanlar */
            shadow_span(p, xa, imin(r.x, xb), cx, ex, qy, (float)rad, blur, lut, alpha);
            shadow_span(p, imax(r.x + r.w, xa), xb, cx, ex, qy, (float)rad, blur, lut, alpha);
        } else if (qy > 0 && m0 < m1) { /* ust/alt kenar: orta bolum sabit koyuluk */
            shadow_span(p, xa, m0, cx, ex, qy, (float)rad, blur, lut, alpha);
            float d = qy - rad;
            if (d < blur) {
                u32 a = (u32)lut[(d < -blur ? -blur : (int)d) + blur] * alpha / 255;
                if (a)
                    for (int i = m0; i < m1; i++) p[i] = scale_pm(p[i], 255 - a) | 0xFF000000u;
            }
            shadow_span(p, m1, xb, cx, ex, qy, (float)rad, blur, lut, alpha);
        } else shadow_span(p, xa, xb, cx, ex, qy, (float)rad, blur, lut, alpha);
    }
}

/* arka plan bulaniklastirma (buzlu cam): kucult, bulaniklastir, canlandir, renklendir */
#define BLUR_F 6
#define BLUR_W 440 /* 2560x1600'e kadar */
#define BLUR_H 280
static u32 blur_a[BLUR_W * BLUR_H], blur_b[BLUR_W * BLUR_H];
static int blur_sat = 7; /* doygunluk, ceyrek birim: 4 = degismez */

/* 5 pikselli kutu bulanikligi; R ve B tek sozcukte toplanir, bolme yerine carpma */
static void box_pass(const u32 *src, u32 *dst, int n, int stride) {
    u32 rb = 0, g = 0;
    for (int i = -2; i <= 2; i++) {
        u32 v = src[iclamp(i, 0, n - 1) * stride];
        rb += v & 0x00FF00FF;
        g += v >> 8 & 255;
    }
    for (int i = 0; i < n; i++) { /* x / 5 == (x * 13108) >> 16, x <= 1275 */
        dst[i * stride] = 0xFF000000u | (((rb >> 16) * 13108) >> 16) << 16 | ((g * 13108) >> 16) << 8 |
                          (((rb & 0xFFFF) * 13108) >> 16);
        u32 add = src[imin(i + 3, n - 1) * stride], sub = src[imax(i - 2, 0) * stride];
        rb += (add & 0x00FF00FF) - (sub & 0x00FF00FF);
        g += (add >> 8 & 255) - (sub >> 8 & 255);
    }
}

/* src yuzeyinin q bolgesini bulaniklastirip G'ye yuvarlak kose ve tint ile yazar.
   passes: kucultulmus goruntu uzerinde kutu bulanikligi sayisi */
static void backdrop_n(const Surf *src, Rect q, int rad, u32 tint, int alpha, int passes) {
    Rect in = rinter(q, rect_(0, 0, src->w, src->h));
    if (rempty(in) || alpha <= 0) return;
    int sw = imin((in.w + BLUR_F - 1) / BLUR_F + 1, BLUR_W), sh = imin((in.h + BLUR_F - 1) / BLUR_F + 1, BLUR_H);
    for (int y = 0; y < sh; y++) {
        int sy = imin(in.y + y * BLUR_F, in.y + in.h - 1);
        int sy2 = imin(sy + BLUR_F / 2, in.y + in.h - 1);
        const u32 *r0 = src->px + (u64)sy * src->pitch, *r1 = src->px + (u64)sy2 * src->pitch;
        for (int x = 0; x < sw; x++) {
            int sx = imin(in.x + x * BLUR_F, in.x + in.w - 1);
            int sx2 = imin(sx + BLUR_F / 2, in.x + in.w - 1);
            u32 a = r0[sx], b = r0[sx2], c = r1[sx], d = r1[sx2];
            u32 rb = (a & 0x00FF00FF) + (b & 0x00FF00FF) + (c & 0x00FF00FF) + (d & 0x00FF00FF);
            u32 gg = (a >> 8 & 255) + (b >> 8 & 255) + (c >> 8 & 255) + (d >> 8 & 255);
            blur_a[y * sw + x] = 0xFF000000u | ((rb >> 2) & 0x00FF00FF) | (gg >> 2) << 8;
        }
    }
    for (int pass = 0; pass < passes; pass++) {
        for (int y = 0; y < sh; y++) box_pass(blur_a + y * sw, blur_b + y * sw, sw, 1);
        for (int x = 0; x < sw; x++) box_pass(blur_b + x, blur_a + x, sh, sw);
    }
    /* canlilik: doygunlugu artir + renklendir */
    u32 ta = tint >> 24, tpm = premul(tint);
    for (int i = 0; i < sw * sh; i++) {
        u32 v = blur_a[i];
        int r = v >> 16 & 255, g = v >> 8 & 255, b = v & 255;
        int l = (r * 77 + g * 150 + b * 29) >> 8;
        r = iclamp(l + (r - l) * blur_sat / 4, 0, 255);
        g = iclamp(l + (g - l) * blur_sat / 4, 0, 255);
        b = iclamp(l + (b - l) * blur_sat / 4, 0, 255);
        u32 c = 0xFF000000u | (u32)r << 16 | (u32)g << 8 | (u32)b;
        blur_a[i] = ta ? (over(c, tpm) | 0xFF000000u) : c;
    }
    int y0 = imax(q.y, G->y0), y1 = imin(q.y + q.h, G->y1);
    int x0 = imax(q.x, G->x0), x1 = imin(q.x + q.w, G->x1);
    if (x0 >= x1 || y0 >= y1) return;
    /* sutun ornekleme konumlari bir kez hesaplanir; her satirda once dikey karisim */
    static u16 col_i[2560];
    static u8 col_t[2560];
    static u32 row[BLUR_W + 1];
    int n = imin(x1 - x0, 2560), first = sw, last = 0;
    for (int k = 0; k < n; k++) {
        int fx = iclamp((x0 + k - in.x) * 256 / BLUR_F - 64, 0, (sw - 1) * 256);
        col_i[k] = (u16)(fx >> 8);
        col_t[k] = (u8)(fx & 255);
        first = imin(first, fx >> 8);
        last = imax(last, fx >> 8);
    }
    float cx = q.x + q.w / 2.0f, cy = q.y + q.h / 2.0f;
    for (int y = y0; y < y1; y++) {
        int fy = iclamp((y - in.y) * 256 / BLUR_F - 64, 0, (sh - 1) * 256);
        int iy = fy >> 8;
        u32 ty = fy & 255;
        const u32 *a = blur_a + iy * sw, *b = blur_a + imin(iy + 1, sh - 1) * sw;
        for (int i = first; i <= imin(last + 1, sw - 1); i++) row[i] = lerp32(a[i], b[i], ty);
        row[sw] = row[sw - 1];
        u32 *d = G->px + (u64)y * G->pitch + x0;
        if (alpha >= 255 && !(y < q.y + rad || y >= q.y + q.h - rad)) { /* kosesiz satir */
            for (int k = 0; k < n; k++) d[k] = lerp32(row[col_i[k]], row[col_i[k] + 1], col_t[k]);
            continue;
        }
        int corner = y < q.y + rad || y >= q.y + q.h - rad;
        for (int k = 0; k < n; k++) {
            u32 v = lerp32(row[col_i[k]], row[col_i[k] + 1], col_t[k]);
            int a2 = alpha, x = x0 + k;
            if (corner && (x < q.x + rad || x >= q.x + q.w - rad))
                a2 = a2 * cov_of(-sdbox(x + 0.5f, y + 0.5f, cx, cy, q.w / 2.0f, q.h / 2.0f, (float)rad)) / 255;
            if (a2 >= 255) d[k] = v;
            else if (a2 > 0) d[k] = lerp32(d[k], v, (u32)(a2 + (a2 >> 7)));
        }
    }
}
static void backdrop(const Surf *src, Rect q, int rad, u32 tint, int alpha) {
    backdrop_n(src, q, rad, tint, alpha, 2);
}

/* f'yi G'nin kirpma alaninda calistirir; Linux'ta alan buyukse seritler halinde, ayni anda.
   f yalnizca G'ye yazmali ve her pikseli otekilerden bagimsiz hesaplamali (bulaniklastirma bu yuzden disarida) */
typedef void (*CizFn)(void *);
#ifdef TALA_LINUX
static struct { CizFn f; void *v; Surf s; int n; } serit;
static void serit_is(int i) {
    Surf s = serit.s;
    int h = s.y1 - s.y0;
    s.y1 = serit.s.y0 + h * (i + 1) / serit.n;
    s.y0 = serit.s.y0 + h * i / serit.n;
    Surf *old = G;
    G = &s;
    serit.f(serit.v);
    G = old;
}
static void ciz_paralel(CizFn f, void *v) {
    int n = k_cekirdek_sayisi();
    i64 alan = (i64)(G->x1 - G->x0) * (G->y1 - G->y0);
    if (n < 2 || alan < 150000) { f(v); return; }
    serit.f = f;
    serit.v = v;
    serit.s = *G;
    serit.n = n;
    k_paralel(serit_is, n);
}
#else
static void ciz_paralel(CizFn f, void *v) { f(v); }
#endif

/* ---- yazi ---- */
typedef struct { u16 cp, adv; i16 xoff, yoff; u16 w, h; u32 off; } Glyph;
typedef struct { u16 px, ascent, descent, lineh, n, pad; } FontHdr;
typedef struct { const FontHdr *h; const Glyph *g; const u8 *pix; u16 map[0x180]; } Font;

static Font *yazi_tipleri;      /* assets.h: FNT; dil paketinde ayni sirayla */
static const Glyph *dil_sekil(const DilPaket *p, const Font *f, u32 i) {
    return (const Glyph *)p->sekil + (u64)(f - yazi_tipleri) * p->b->nsekil + i;
}
static const DilPaket *dil_paketi(CH c) { return c >= 0xF000 && c < 0xF900 ? &dil_ad : c >= 0xE000 && c < 0xF000 ? &dil_p : NULL; }
static const Glyph *glyph(const Font *f, CH c) {
    const DilPaket *p = dil_paketi(c);
    if (p && p->b && c - p->taban < p->b->nsekil) return dil_sekil(p, f, c - p->taban);
    if (c < 0x180 && f->map[c]) return &f->g[f->map[c] - 1];
    for (int i = 0; i < f->h->n; i++)
        if (f->g[i].cp == c) return &f->g[i];
    return f->map[u'?'] ? &f->g[f->map[u'?'] - 1] : &f->g[0];
}
static int chw64(const Font *f, CH c) { return glyph(f, c)->adv; }
static int textwn(const Font *f, const CH *s, int n) {
    int w = 0;
    for (int i = 0; i < n && s[i]; i++) w += chw64(f, s[i]);
    return (w + 32) >> 6;
}
static int textw(const Font *f, const CH *s) { return textwn(f, cev(s), 1 << 30); }
static int lineh(const Font *f) { return f->h->lineh; }

/* (x, y): satirin sol ust kosesi; donus: kalem x */
static int textn(const Font *f, int x, int y, const CH *s, int n, u32 c) {
    int pen = x * 64;
    for (int i = 0; i < n && s[i]; i++) {
        const Glyph *g = glyph(f, s[i]);
        if (g->w) {
            const DilPaket *p = dil_paketi(s[i]);
            mask(((pen + 32) >> 6) + g->xoff, y + g->yoff, (p && p->b ? p->pix : f->pix) + g->off, g->w, g->h, c);
        }
        pen += g->adv;
    }
    return (pen + 32) >> 6;
}
static int text(const Font *f, int x, int y, const CH *s, u32 c) { return textn(f, x, y, cev(s), 1 << 30, c); }
static void text_c(const Font *f, int cx, int y, const CH *s, u32 c) { text(f, cx - textw(f, s) / 2, y, s, c); }
static void text_r(const Font *f, int rx, int y, const CH *s, u32 c) { text(f, rx - textw(f, s), y, s, c); }
/* sigmayan metni "…" ile keser */
static int text_fit(const Font *f, int x, int y, int maxw, const CH *s, u32 c) {
    s = cev(s);
    if (textw(f, s) <= maxw) return text(f, x, y, s, c);
    static const CH dots[] = u"…";
    int dw = textw(f, dots), w = 0, n = 0;
    while (s[n] && ((w + chw64(f, s[n]) + 32) >> 6) + dw <= maxw) w += chw64(f, s[n++]);
    int e = textn(f, x, y, s, n, c);
    return text(f, e, y, dots, c);
}
static void text_cfit(const Font *f, int cx, int y, int maxw, const CH *s, u32 c) {
    int w = imin(textw(f, s), maxw);
    text_fit(f, cx - w / 2, y, maxw, s, c);
}
