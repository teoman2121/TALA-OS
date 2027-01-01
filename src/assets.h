/* \TALA\SYS\ASSETS.BIN: ikon, simge, yazi tipi, imlec (tools/mkassets.m uretir) */
typedef struct { char name[24]; u32 type, w, h, extra, off, size; } AEntry;
static u8 *apack;
static AEntry *toc;
static u32 ntoc;

static const AEntry *asset(const char *name) {
    for (u32 i = 0; i < ntoc; i++)
        if (aeq(toc[i].name, name)) return &toc[i];
    return NULL;
}

enum {
    IC_FINDER, IC_APPS, IC_NOTES, IC_CALC, IC_REMINDERS, IC_CLOCK, IC_PHOTOS, IC_PREVIEW, IC_TEXTEDIT, IC_FREEFORM,
    IC_CHESS, IC_STICKIES, IC_ACTIVITY, IC_TERMINAL, IC_SETTINGS, IC_FOLDER, IC_DOC, IC_IMGDOC, IC_EXEC, IC_DISK,
    IC_TRASH, IC_TRASHFULL, IC_COMPUTER, IC_USER, IC_CAUTION, IC_BROWSER, IC_APPIMAGE, IC_STORE, IC_WINEXE, IC_DESTEK, IC_COUNT
};
static const char *IC_NAMES[IC_COUNT] = {
    "finder", "apps", "notes", "calc", "reminders", "clock", "photos", "preview", "textedit", "freeform",
    "chess", "stickies", "activity", "terminal", "settings", "folder", "doc", "imgdoc", "exec", "disk",
    "trash", "trashfull", "computer", "user", "caution", "browser", "appimage", "store", "winexe", "destek"};
static const int MIPS[4] = {128, 64, 32, 18};
static const u32 *icon_px[IC_COUNT][4];

#define IC_CALENDAR IC_COUNT /* tarihli, calisma aninda cizilen ikon */
#define IC_DIN (IC_COUNT + 1) /* kurulu uygulamalarin kendi ikonlari */
#define NDIN 64
static const u32 *din_px[NDIN][4];
static void calendar_icon(float x, float y, float s, int op);
static void icon_f(int id, float x, float y, float size, int op) {
    if (id < 0 || size < 2) return;
    if (id == IC_CALENDAR) { calendar_icon(x, y, size, op); return; }
    int m = size <= 18 ? 3 : size <= 32 ? 2 : size <= 64 ? 1 : 0;
    const u32 *px = id >= IC_DIN ? din_px[id - IC_DIN][m] : icon_px[id][m];
    if (!px) return;
    int s = MIPS[m];
    if (size == (float)s && x == (int)x && y == (int)y) blit((int)x, (int)y, px, s, s, op);
    else blit_scaled(x, y, size, size, px, s, s, s, op);
}
static void icon(int id, int x, int y, int size, int op) { icon_f(id, (float)x, (float)y, (float)size, op); }

/* SF simgeleri: alfa maskesi, merkeze gore cizilir */
static const AEntry *sym_entry(const char *alias, int pt) {
    char n[24];
    int k = 0;
    n[k++] = 's';
    n[k++] = '.';
    while (*alias && k < 18) n[k++] = *alias++;
    n[k++] = '.';
    n[k++] = '0' + pt / 10;
    n[k++] = '0' + pt % 10;
    n[k] = 0;
    return asset(n);
}
static void sym(const char *alias, int pt, int cx, int cy, u32 c) {
    const AEntry *e = sym_entry(alias, pt);
    if (e) mask(cx - (int)e->w / 2, cy - (int)e->h / 2, apack + e->off, e->w, e->h, c);
}

static void logo(int size, int cx, int cy, u32 c) {
    int s = size <= 16 ? 16 : size <= 34 ? 34 : size <= 96 ? 96 : 160;
    const AEntry *e = asset(s == 16 ? "logo.16" : s == 34 ? "logo.34" : s == 96 ? "logo.96" : "logo.160");
    if (e) mask(cx - e->w / 2, cy - e->h / 2, apack + e->off, e->w, e->h, c);
}

enum { F_R11, F_M11, F_R13, F_M13, F_S13, F_R14, F_S14, F_S15, F_S17, F_R20, F_B22, F_B28, F_MONO, F_L44, F_CLK, F_COUNT };
static const char *FONT_NAMES[F_COUNT] = {"f.r11", "f.m11", "f.r13", "f.m13", "f.s13", "f.r14", "f.s14", "f.s15",
                                          "f.s17", "f.r20", "f.b22", "f.b28", "f.mono", "f.l44", "f.clk"};
static Font fnt[F_COUNT];
#define FT(i) (&fnt[i])

enum { CUR_ARROW, CUR_IBEAM, CUR_HAND, CUR_NS, CUR_EW, CUR_NWSE, CUR_NESW, CUR_DIS, CUR_COUNT };
static struct { const u32 *px; int w, h, hx, hy; } cursors[CUR_COUNT];
/* boyutlandirma imlecleri: iki uclu oklar, beyaz cerceveli */
static void resize_cursors(void) {
    static u32 px[4][25 * 25];
    static const float d[4][2] = {{0, 1}, {1, 0}, {0.7071f, 0.7071f}, {0.7071f, -0.7071f}};
    Surf *old = G;
    for (int i = 0; i < 4; i++) {
        Surf s = surf(px[i], 25, 25);
        G = &s;
        for (int kat = 0; kat < 2; kat++)
            for (int u = -1; u <= 1; u += 2) {
                float x = d[i][0] * u, y = d[i][1] * u, wd = kat ? 2.0f : 4.6f, ux = 12.5f + x * 9, uy = 12.5f + y * 9;
                u32 c = kat ? RGB(0x000000) : RGB(0xFFFFFF);
                line(12.5f, 12.5f, ux, uy, wd, c);
                line(ux, uy, ux - (x + y) * 4, uy - (y - x) * 4, wd, c);
                line(ux, uy, ux - (x - y) * 4, uy - (y + x) * 4, wd, c);
            }
        cursors[CUR_NS + i].px = px[i];
        cursors[CUR_NS + i].w = cursors[CUR_NS + i].h = 25;
        cursors[CUR_NS + i].hx = cursors[CUR_NS + i].hy = 12;
    }
    G = old;
}
static const u32 *chess_px[12];

#define MAXWALL 8
static int nwall;
static int wall_from_mac; /* 1: duvar kagitlari WALLn.BIN dosyalarindan */
static CH wall_names[MAXWALL][32];
static const u32 *wall_thumb[MAXWALL];
#include "walls.h"

static int assets_load(void) {
    u64 sz = 0;
    apack = fs_load(u"\\TALA\\SYS\\ASSETS.BIN", &sz);
    if (!apack || sz < 8 || *(u32 *)apack != 0x314B5054) return 0;
    ntoc = *(u32 *)(apack + 4);
    toc = (AEntry *)(apack + 8);
    for (int f = 0; f < F_COUNT; f++) {
        const AEntry *e = asset(FONT_NAMES[f]);
        if (!e) return 0;
        const u8 *p = apack + e->off;
        fnt[f].h = (const FontHdr *)p;
        fnt[f].g = (const Glyph *)(p + sizeof(FontHdr));
        fnt[f].pix = p + sizeof(FontHdr) + fnt[f].h->n * sizeof(Glyph);
        for (int i = 0; i < fnt[f].h->n; i++)
            if (fnt[f].g[i].cp < 0x180) fnt[f].map[fnt[f].g[i].cp] = i + 1;
    }
    for (int i = 0; i < IC_COUNT; i++)
        for (int m = 0; m < 4; m++) {
            char n[32];
            int k = 0;
            const char *s = IC_NAMES[i];
            n[k++] = 'i';
            n[k++] = '.';
            while (*s) n[k++] = *s++;
            n[k++] = '.';
            int v = MIPS[m];
            if (v >= 100) n[k++] = '0' + v / 100;
            n[k++] = '0' + v / 10 % 10;
            n[k++] = '0' + v % 10;
            n[k] = 0;
            const AEntry *e = asset(n);
            icon_px[i][m] = e ? (const u32 *)(apack + e->off) : NULL;
        }
    static const char *cn[3] = {"cur.arrow", "cur.ibeam", "cur.hand"};
    for (int i = 0; i < 3; i++) {
        const AEntry *e = asset(cn[i]);
        if (!e) continue;
        cursors[i].px = (const u32 *)(apack + e->off);
        cursors[i].w = e->w;
        cursors[i].h = e->h;
        cursors[i].hx = e->extra & 0xFFFF;
        cursors[i].hy = e->extra >> 16;
    }
    resize_cursors();
    for (int i = 0; i < 12; i++) {
        char n[10] = "chess.";
        if (i >= 10) { n[6] = '1'; n[7] = '0' + i - 10; n[8] = 0; }
        else { n[6] = '0' + i; n[7] = 0; }
        const AEntry *e = asset(n);
        chess_px[i] = e ? (const u32 *)(apack + e->off) : NULL;
    }
    for (nwall = 0; nwall < MAXWALL; nwall++) {
        char wn[5] = "wn.0", wp[5] = "wp.0";
        wn[3] = wp[3] = '0' + nwall;
        const AEntry *a = asset(wn), *b = asset(wp);
        if (!a || !b) break;
        sfrom(wall_names[nwall], (const char *)(apack + a->off), 32);
        wall_thumb[nwall] = (const u32 *)(apack + b->off);
    }
    wall_from_mac = nwall > 0;
    if (!nwall) { /* paylasilabilir derleme: duvar kagitlari burada uretilir */
        for (int i = 0; i < NPROC; i++) {
            u32 *t = xalloc(200 * 112 * 4);
            if (!t) break;
            wall_generate(i, t, 200, 112);
            wall_thumb[i] = t;
            scpy(wall_names[i], PROC_NAMES[i], 32);
            nwall = i + 1;
        }
    }
    return 1;
}
