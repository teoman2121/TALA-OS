/* Destek: TALA-OS hakkinda sohbet. Sorular tala-os.com.tr/destek.php'ye gider (linux/bin/tala-destek); yapay zekanin
 * kapali oldugu bolgelerde, hafif kipte ve baglanti yokken e-posta adresi gosterilir. Konusma diske yazilmaz. */
enum { DM_BAKILIYOR, DM_YZ, DM_POSTA, DM_KAPALI, DM_YOK };
enum { NO_DESTEK_MOD = 2420, NO_DESTEK_SOR, NO_DESTEK_SON };
#define DS_MAX 24
static const CH DS_POSTA[] = u"support@tala-os.com.tr";
typedef struct { CH q[400]; Editor ed; int scroll, max, alta; } Destek;
static struct { int mod, bekle, n; u8 ben[DS_MAX], uyari[DS_MAX]; CH *m[DS_MAX]; } ds;

static void ds_ekle(const CH *s, int ben, int uyari) {
    if (ds.n == DS_MAX) {
        xfree(ds.m[0]);
        for (int i = 1; i < DS_MAX; i++) { ds.m[i - 1] = ds.m[i]; ds.ben[i - 1] = ds.ben[i]; ds.uyari[i - 1] = ds.uyari[i]; }
        ds.n--;
    }
    int n = slen(s) + 1;
    ds.m[ds.n] = xalloc((u64)n * 2);
    scpy(ds.m[ds.n], s, n);
    ds.ben[ds.n] = (u8)ben;
    ds.uyari[ds.n++] = (u8)uyari;
    for (int i = 0; i < MAXWIN; i++)
        if (wins[i].used && wins[i].app == APP_DESTEK && wins[i].st) ((Destek *)wins[i].st)->alta = 1;
    redraw_app(APP_DESTEK);
}
#ifdef TALA_LINUX
static const CH DS_YANIT[] = u"\\TALA\\Onbellek\\destek.json";
static void ds_mod_sor(void) {
    const char *a[] = {"tala-destek", "mod", NULL};
    if (k_calisiyor(NO_DESTEK_MOD)) return;
    ds.mod = DM_BAKILIYOR;
    if (!k_baslat(NO_DESTEK_MOD, a)) ds.mod = DM_YOK;
}
static int ds_json(char *g, int k, const CH *s) { /* metin, tirnak icinde */
    static u8 b[2500];
    int n = utf16to8(s, imin(slen(s), 800), b, sizeof b);
    for (int i = 0; i < n; i++) {
        if (b[i] == '"' || b[i] == '\\') g[k++] = '\\';
        g[k++] = b[i] < ' ' ? ' ' : (char)b[i];
    }
    return k;
}
static void ds_gonder(Destek *d) {
    static char g[44000];
    const char *a[] = {"tala-destek", "sor", NULL};
    int k = 0, ilk = -1;
    if (ds.bekle || !d->ed.len || ds.mod != DM_YZ) return;
    ds_ekle(d->q, 1, 0);
    ed_set(&d->ed, u"");
    for (int i = ds.n - 1, c = 0; i >= 0 && c < 8; i--) if (!ds.uyari[i]) { ilk = i; c++; }
    for (const char *p = "{\"mesajlar\":["; *p;) g[k++] = *p++;
    for (int i = ilk, c = 0; i < ds.n; i++) {
        if (ds.uyari[i]) continue;
        for (const char *p = c++ ? ",{\"rol\":\"" : "{\"rol\":\""; *p;) g[k++] = *p++;
        for (const char *p = ds.ben[i] ? "user\",\"metin\":\"" : "model\",\"metin\":\""; *p;) g[k++] = *p++;
        k = ds_json(g, k, ds.m[i]);
        g[k++] = '"'; g[k++] = '}';
    }
    g[k++] = ']'; g[k++] = '}'; g[k] = 0;
    ds.bekle = 1;
    if (!k_baslat_girdi(NO_DESTEK_SOR, a, g)) { ds.bekle = 0; ds_ekle(u"Yanıt alınamadı. support@tala-os.com.tr adresine yazabilirsiniz.", 0, 1); }
}
/* {"yanit":"..."}: kacislar cozulur, kalin yazi isaretleri (**) atilir */
static int ds_yanit_oku(CH *o, int cap) {
    static const char ANAHTAR[] = "\"yanit\":\"";
    u64 sz = 0;
    u8 *b = fs_load(DS_YANIT, &sz);
    int n = 0, i = 0, son = (int)imin((int)sz, 60000);
    if (!b) return 0;
    while (i + 9 < son && memcmp(b + i, ANAHTAR, 9)) i++;
    if (i + 9 >= son) { xfree(b); return 0; }
    u8 *t = xalloc((u64)son + 1);
    for (i += 9; i < son && b[i] != '"'; i++) {
        if (b[i] == '\\' && i + 1 < son) {
            u8 c = b[++i];
            if (c == 'n') t[n++] = '\n';
            else if (c == 't') t[n++] = ' ';
            else if (c == 'u' && i + 4 < son) { /* \\uXXXX -> UTF-8 */
                u32 v = 0;
                for (int k = 1; k <= 4; k++) { u8 h = b[i + k]; v = v * 16 + (h <= '9' ? h - '0' : (h | 32) - 'a' + 10) % 16; }
                i += 4;
                if (v < 0x80) t[n++] = v < ' ' ? ' ' : (u8)v;
                else if (v < 0x800) { t[n++] = (u8)(0xC0 | v >> 6); t[n++] = (u8)(0x80 | (v & 63)); }
                else { t[n++] = (u8)(0xE0 | v >> 12); t[n++] = (u8)(0x80 | (v >> 6 & 63)); t[n++] = (u8)(0x80 | (v & 63)); }
            }
            else if (c != 'r') t[n++] = c;
        } else if (b[i] == '*' && i + 1 < son && b[i + 1] == '*') i++;
        else t[n++] = b[i];
    }
    while (n && t[n - 1] <= ' ') n--;
    o[utf8to16(t, n, o, cap)] = 0;
    xfree(t);
    xfree(b);
    return n > 0;
}
static void destek_bitti(int no, int kod) {
    static CH y[6000];
    if (no == NO_DESTEK_MOD) ds.mod = kod == 0 ? DM_YZ : kod == 3 ? DM_POSTA : kod == 4 ? DM_KAPALI : DM_YOK;
    else {
        ds.bekle = 0;
        if (!kod && ds_yanit_oku(y, 6000)) ds_ekle(y, 0, 0);
        else ds_ekle(kod == 14 ? u"Soru sınırı doldu, daha sonra deneyin." : u"Yanıt alınamadı. support@tala-os.com.tr adresine yazabilirsiniz.", 0, 1);
        fs_delete(DS_YANIT);
    }
    redraw_app(APP_DESTEK);
}
#endif
static void destek_open(Win *w, const CH *arg) {
    (void)arg;
    if (!w->st) {
        Destek *d = w->st = xalloc(sizeof(Destek));
        ed_init(&d->ed, d->q, 400, 0);
        d->alta = 1;
    }
#ifdef TALA_LINUX
    if (ds.mod != DM_YZ) ds_mod_sor();
#else
    ds.mod = DM_POSTA;
#endif
}
static void destek_draw(Win *w, int wd, int h) {
    Destek *d = w->st;
    w->titlebar = 52;
    fill(0, 0, wd, h, T.bg);
    text_c(FT(F_S15), wd / 2, 16, u"TALA-OS Destek", T.text);
    fill(0, 51, wd, 1, T.sep);
    if (ds.mod != DM_YZ) {
        int y = h / 2 - 96;
        icon(IC_DESTEK, wd / 2 - 32, y, 64, 255);
        if (ds.mod == DM_BAKILIYOR) { text_c(FT(F_R14), wd / 2, y + 84, u"Sunucuya bağlanılıyor…", T.text2); return; }
        const CH *s = ds.mod == DM_KAPALI ? u"Sohbet şu anda kapalı." : ds.mod == DM_YOK ? u"Sunucuya ulaşılamadı. İnternet bağlantınızı denetleyin." : NULL;
        if (s) y += wrap_text(FT(F_R13), s, wd - 60, wd / 2, y + 80, 19, T.text2, 1, 1) * 19;
        y += wrap_text(FT(F_R14), u"Bize e-posta yazın, elle yanıtlayalım:", wd - 60, wd / 2, y + 84, 20, T.text, 1, 1) * 20;
        text_c(FT(F_S15), wd / 2, y + 88, DS_POSTA, T.accent);
        button(wd / 2 - 80, y + 122, 160, 28, u"Adresi Kopyala", 1, 11, 0);
        if (ds.mod == DM_YOK) button(wd / 2 - 80, y + 158, 160, 28, u"Yeniden Dene", 0, 12, 0);
        return;
    }
    int alt = h - 84, mw = wd - 110;
    Rect old = clip_push(rect_(0, 52, wd, alt - 52));
    int y = 66 - d->scroll, bas = y;
    if (!ds.n) y += wrap_text(FT(F_R14), u"Merhaba! TALA-OS hakkında ne sormak istersiniz?", mw, 24, y, 20, T.text2, 1, 0) * 20 + 12;
    for (int i = 0; i < ds.n; i++) {
        const Font *f = FT(F_R13);
        int sat = wrap_text(f, ds.m[i], mw - 24, 0, 0, 19, 0, 0, 0), bw = mw, bh = sat * 19 + 16;
        if (sat == 1) bw = imin(textw(f, ds.m[i]) + 26, mw);
        int bx = ds.ben[i] ? wd - 18 - bw : 18;
        if (y + bh > 40 && y < alt) {
            rrect(bx, y, bw, bh, 12, ds.ben[i] ? T.accent : cfg.dark ? RGB(0x2F2F32) : RGB(0xEDEDF0));
            wrap_text(f, ds.m[i], mw - 24, bx + 12, y + 8, 19, ds.ben[i] ? RGB(0xFFFFFF) : ds.uyari[i] ? T.text2 : T.text, 1, 0);
        }
        y += bh + 8;
    }
    if (ds.bekle) { text(FT(F_R13), 30, y + 4, u"Yanıt yazılıyor…", T.text2); y += 30; }
    clip_pop(old);
    d->max = imax(y - bas - (alt - 52 - 20), 0);
    if (d->alta) { d->alta = 0; if (d->scroll != d->max) { d->scroll = d->max; w->redraw = 1; } }
    d->scroll = iclamp(d->scroll, 0, d->max);
    fill(0, alt, wd, 1, T.sep);
    rrect(16, alt + 10, wd - 132, 32, 9, cfg.dark ? RGBA(0xFFFFFF, 22) : RGBA(0x000000, 14));
    if (!d->ed.len) text_fit(FT(F_R13), 28, alt + 17, wd - 160, u"Sorunuzu yazın", T.text3);
    ed_draw(&d->ed, 28, alt + 17, wd - 158, 18, F_R13, T.text, win_active() == w);
    hit(16, alt + 10, wd - 132, 32, 13, 0);
    button(wd - 106, alt + 12, 90, 28, u"Gönder", d->ed.len && !ds.bekle, 10, 0);
    wrap_text(FT(F_R11), u"Sorular Google Gemini'ye gönderilir; kişisel bilgi yazmayın. Yanıtlar yanlış olabilir.", wd - 36, 18, alt + 50, 15, T.text2, 1, 0);
}
static void destek_click(Win *w, int act, int arg, int x, int y, int btn, int clicks) {
    Destek *d = w->st;
    (void)arg; (void)y; (void)btn; (void)clicks;
    if (act == 11) {
        clip_len = slen(DS_POSTA);
        scpy(clip_text, DS_POSTA, 64);
        notify(IC_DESTEK, u"Destek", u"Adres kopyalandı.");
    } else if (act == 13) d->ed.cur = d->ed.anc = ed_index_at(&d->ed, x, d->ed.y);
#ifdef TALA_LINUX
    else if (act == 10) ds_gonder(d);
    else if (act == 12) ds_mod_sor();
#endif
    w->redraw = 1;
}
static int destek_key(Win *w, const Key *k) {
    Destek *d = w->st;
    if (ds.mod != DM_YZ) return 0;
    DIS(if (k->ch == 13) { ds_gonder(d); w->redraw = 1; return 1; })
    if (!ed_key(&d->ed, k->scan, k->ch, k->raw, k->shift, k->alt, k->cmd)) return 0;
    w->redraw = 1;
    return 1;
}
static void destek_wheel(Win *w, int px, int x, int y) {
    Destek *d = w->st;
    (void)x; (void)y;
    d->scroll = iclamp(d->scroll + px, 0, d->max);
    w->redraw = 1;
}
