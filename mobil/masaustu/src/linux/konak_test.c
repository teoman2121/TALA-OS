/* Deneme konagi: ekransiz calisir, bir betikteki adimlari uygular, ekrani BMP olarak yazar.
 * Saat sanaldir (beklemeler aninda gecer); masaustu kodu saniyeler icinde denenir.
 *   tala-test betik.txt cikti-klasoru [genislik yukseklik]                                */
#define _GNU_SOURCE
#include "konak.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

int k_cocuk_bitti(int *no, int *kod);

static k64 simdi = 1000000;
static int olcum; /* -DTALA_BENCH ile derlenmis masaustu: gercek saat, sonuc tablosunun goruntusu */
static int W = 1920, H = 1080;
static unsigned *ekran;
static FILE *betik;
static const char *cikti;
static const int modlar[][2] = {{2560, 1440}, {1920, 1080}, {1600, 900}, {1280, 720}};
static int mod = 1;

/* ---- sahte Linux pencereleri ---- */
typedef struct { int id, hasar, acik; KPencere b; int px, py, pw, ph; } Sahte;
static Sahte s_[16];
static Sahte *bul(int id) {
    for (int i = 0; i < 16; i++) if (s_[i].id == id && id) return &s_[i];
    return NULL;
}
static KOlay kuyruk[256];
static char metin[256][512];
static int kb, ks;
static const char *son_metin = "";
static KOlay *ekle(int tur, int id) {
    KOlay *o = &kuyruk[ks];
    metin[ks][0] = 0;
    ks = (ks + 1) & 255;
    memset(o, 0, sizeof *o);
    o->tur = tur;
    o->id = id;
    return o;
}
int k_olay(KOlay *o) {
    if (kb == ks) return 0;
    *o = kuyruk[kb];
    son_metin = metin[kb];
    kb = (kb + 1) & 255;
    return 1;
}
const char *k_metin(void) { return son_metin; }

/* ---- ekran ---- */
k64 k_us(void) {
    struct timespec t;
    if (!olcum) return simdi;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (k64)t.tv_sec * 1000000 + (k64)t.tv_nsec / 1000;
}
int k_mod(int i, int *w, int *h) {
    if (i < 0 || i >= 4) return 0;
    *w = modlar[i][0]; *h = modlar[i][1];
    return 1;
}
int k_mod_simdiki(void) { return mod; }
int k_mod_sec(int i) {
    mod = i; W = modlar[i][0]; H = modlar[i][1];
    memset(ekran, 0, (size_t)W * H * 4);
    return 1;
}
void k_yaz(const unsigned *px, int adim, int x, int y, int w, int h) {
    for (int j = 0; j < h; j++) memcpy(ekran + (size_t)(y + j) * W + x, px + (size_t)j * adim, (size_t)w * 4);
}
static void cek(const char *ad) {
    char yol[512];
    int sb = (W * 3 + 3) & ~3;
    unsigned v[13] = {54u + (unsigned)sb * H, 0, 54, 40, (unsigned)W, (unsigned)H, 0x180001, 0, (unsigned)sb * H, 2835, 2835, 0, 0};
    snprintf(yol, sizeof yol, "%s/%s.bmp", cikti, ad);
    FILE *f = fopen(yol, "wb");
    unsigned char *r = calloc(1, (size_t)sb);
    if (!f) { perror(yol); exit(1); }
    fwrite("BM", 1, 2, f);
    fwrite(v, 4, 13, f);
    for (int y = H - 1; y >= 0; y--) {
        for (int x = 0; x < W; x++) {
            unsigned c = ekran[(size_t)y * W + x];
            r[3 * x] = (unsigned char)c; r[3 * x + 1] = (unsigned char)(c >> 8); r[3 * x + 2] = (unsigned char)(c >> 16);
        }
        fwrite(r, 1, (size_t)sb, f);
    }
    fclose(f);
    free(r);
}

/* ---- betik ---- */
static void tus(int scan, int ch, int raw, int m) {
    KOlay *o = ekle(KO_TUS, 0);
    o->a = scan; o->b = ch; o->c = raw; o->d = m;
}
static void fare(int x, int y) {
    KOlay *o = ekle(KO_FARE, 0);
    o->x = (double)x / (W - 1); o->y = (double)y / (H - 1);
}
static void dugme(int b, int bas) { KOlay *o = ekle(KO_DUGME, 0); o->a = b; o->b = bas; }
static const struct { const char *ad; int scan, ch; } TUS[] = {
    {"enter", 0, 13}, {"esc", 0x17, 0}, {"tab", 0, 9}, {"bosluk", 0, 32}, {"sil", 0, 8}, {"yukari", 1, 0}, {"asagi", 2, 0},
    {"sag", 3, 0}, {"sol", 4, 0}, {"f3", 0x0D, 0}, {"f4", 0x0E, 0}, {"f10", 0x14, 0}, {"f11", 0x15, 0}, {"f12", 0x16, 0}};
static k64 devam; /* betik bu ana kadar bekler */
static void adim(void) {
    char s[512], k[32];
    if (olcum) return;
    while (simdi >= devam) {
        if (!fgets(s, sizeof s, betik)) { fflush(stdout); exit(0); }
        s[strcspn(s, "\n")] = 0;
        int n = 0, a = 0, b = 0, c = 0, d = 0, e = 0;
        if (sscanf(s, "%31s %n", k, &n) != 1 || k[0] == '#') continue;
        const char *p = s + n;
        if (!strcmp(k, "bekle")) devam = simdi + (k64)atoi(p) * 1000;
        else if (!strcmp(k, "gercek")) { usleep((useconds_t)atoi(p) * 1000); devam = simdi + 20000; } /* alt surecler icin gercek bekleme */
        else if (!strcmp(k, "cek")) cek(p);
        else if (!strcmp(k, "fare")) { sscanf(p, "%d %d", &a, &b); fare(a, b); devam = simdi + 30000; }
        else if (!strcmp(k, "bas")) { dugme(*p ? atoi(p) : 1, 1); devam = simdi + 30000; }
        else if (!strcmp(k, "birak")) { dugme(*p ? atoi(p) : 1, 0); devam = simdi + 30000; }
        else if (!strcmp(k, "tikla") || !strcmp(k, "sagtik") || !strcmp(k, "cift")) {
            int t = k[0] == 's' ? 2 : 1;
            sscanf(p, "%d %d", &a, &b);
            fare(a, b);
            for (int i = 0; i < (k[0] == 'c' ? 2 : 1); i++) { dugme(t, 1); dugme(t, 0); }
            devam = simdi + 60000;
        } else if (!strcmp(k, "teker")) { KOlay *o = ekle(KO_TEKER, 0); o->b = atoi(p) * 120; o->y = atoi(p) * 15; devam = simdi + 30000; }
        else if (!strcmp(k, "tus")) {
            int m = 0;
            for (;;) {
                if (!strncmp(p, "cmd+", 4)) { m |= KM_CMD; p += 4; }
                else if (!strncmp(p, "ctrl+", 5)) { m |= KM_CTRL; p += 5; }
                else if (!strncmp(p, "alt+", 4)) { m |= KM_ALT; p += 4; }
                else if (!strncmp(p, "shift+", 6)) { m |= KM_SHIFT; p += 6; }
                else break;
            }
            int bulundu = 0;
            for (size_t i = 0; i < sizeof TUS / sizeof *TUS; i++)
                if (!strcmp(p, TUS[i].ad)) { tus(TUS[i].scan, TUS[i].ch, TUS[i].ch, m); bulundu = 1; }
            if (!bulundu) tus(0, p[0], p[0], m);
            devam = simdi + 40000;
        } else if (!strcmp(k, "yaz")) {
            for (const unsigned char *q = (const unsigned char *)p; *q;) {
                int u = *q++;
                if (u >= 0xE0) { u = (u & 15) << 12 | (q[0] & 63) << 6 | (q[1] & 63); q += 2; }
                else if (u >= 0xC0) u = (u & 31) << 6 | (*q++ & 63);
                tus(0, u, u, 0);
            }
            devam = simdi + 60000;
        } else if (!strcmp(k, "pencere")) { /* pencere id w h cerceve uyg ust sinif|baslik */
            Sahte *t = NULL;
            int ust = 0, m = 0;
            sscanf(p, "%d %d %d %d %d %d %n", &a, &b, &c, &d, &e, &ust, &m);
            for (int i = 0; i < 16 && !t; i++) if (!s_[i].id) t = &s_[i];
            memset(t, 0, sizeof *t);
            t->id = a; t->acik = 1;
            t->b = (KPencere){.w = b, .h = c, .min_w = 300, .min_h = 200, .cerceve = d, .uyg = e, .ust = ust};
            const char *cu = strchr(p + m, '|');
            snprintf(t->b.sinif, sizeof t->b.sinif, "%.*s", cu ? (int)(cu - p - m) : 0, p + m);
            snprintf(t->b.baslik, sizeof t->b.baslik, "%s", cu ? cu + 1 : p + m);
            ekle(KO_PENCERE, a);
            devam = simdi + 20000;
        } else if (!strcmp(k, "olay")) { /* olay tur id a b */
            sscanf(p, "%d %d %d %d", &a, &b, &c, &d);
            KOlay *o = ekle(a, b);
            o->a = c; o->b = d;
            devam = simdi + 20000;
        } else if (!strcmp(k, "katman")) { /* katman id x y w h: pencereye gore acilir pencere */
            sscanf(p, "%d %d %d %d %d", &a, &b, &c, &d, &e);
            Sahte *t = bul(a);
            if (t) { t->px = b; t->py = c; t->pw = d; t->ph = e; }
            KOlay *o = ekle(KO_KATMAN, a);
            o->a = o->b = 0; o->c = W; o->d = H;
            devam = simdi + 20000;
        } else if (!strcmp(k, "ac")) { ekle(KO_AC, 0); snprintf(metin[(ks + 255) & 255], 512, "%s", p); }
        else if (!strcmp(k, "bildirim")) {
            ekle(KO_BILDIRIM, 0);
            char *m = metin[(ks + 255) & 255];
            snprintf(m, 512, "%s", p);
            for (; *m; m++) if (*m == '|') *m = '\n';
        } else fprintf(stderr, "bilinmeyen komut: %s\n", s);
    }
}
static void ilerle(k64 us) {
    int no, kod;
    simdi += us;
    while (k_cocuk_bitti(&no, &kod)) ekle(KO_BITTI, no)->a = kod;
    adim();
}
void k_bekle(unsigned us) {
    if (olcum && us >= 1000000) { cek("olcum"); exit(0); }
    simdi += us;
}
void k_uyu(unsigned us) { ilerle(us); }
void k_kare_bekle(k64 t0) { (void)t0; ilerle(16667); }
void k_guc(int ne) { printf("GUC %d\n", ne); exit(0); }

/* ---- sahte pencerelerin icerigi ---- */
int k_pencere(int id, KPencere *o) { Sahte *t = bul(id); if (t) *o = t->b; return t != NULL; }
static unsigned desen(const Sahte *t, int x, int y) {
    if (y < 40) return 0xFFF0F0F3;
    if (x < 2 || y < 42 || x >= t->b.w - 2 || y >= t->b.h - 2) return 0xFF3366CC;
    return ((x / 40 + y / 40) & 1) ? 0xFFFFFFFF : 0xFFE8EEF8;
}
int k_ciz(int id, unsigned *mem, int w, int h, int y0, int tam, int kutu[4]) {
    Sahte *t = bul(id);
    (void)tam;
    if (!t) return 0;
    for (int y = 0; y < t->b.h && y + y0 < h; y++)
        for (int x = 0; x < t->b.w && x < w; x++) mem[(size_t)(y + y0) * w + x] = desen(t, x, y);
    kutu[0] = 0; kutu[1] = y0; kutu[2] = t->b.w; kutu[3] = t->b.h;
    return 1;
}
void k_katman_ciz(int id, unsigned *px, int adim_, const int k[4], int ox, int oy) {
    Sahte *t = bul(id);
    if (!t || !t->pw) return;
    for (int y = 0; y < t->ph; y++)
        for (int x = 0; x < t->pw; x++) {
            int X = ox + t->px + x, Y = oy + t->py + y;
            if (X >= k[0] && Y >= k[1] && X < k[0] + k[2] && Y < k[1] + k[3]) px[(size_t)Y * adim_ + X] = 0xFFFFF4C2;
        }
}
int k_katman_var(int id, int x, int y) {
    Sahte *t = bul(id);
    return t && t->pw && x >= t->px && y >= t->py && x < t->px + t->pw && y < t->py + t->ph;
}
void k_boyut(int id, int w, int h) {
    Sahte *t = bul(id);
    printf("boyut %d %dx%d\n", id, w, h);
    if (!t || t->b.sabit || !w || !h) return;
    t->b.w = w; t->b.h = h;
    KOlay *o = ekle(KO_BOYUT, id);
    o->a = w; o->b = h;
}
void k_konum(int id, int x, int y) { (void)id; (void)x; (void)y; }
void k_durum(int id, int b) { printf("durum %d %d\n", id, b); }
void k_kapat(int id) { printf("kapat %d\n", id); if (bul(id)) ekle(KO_KAPANDI, id); }
void k_zorla(int id) { printf("zorla %d\n", id); }
void k_unut(int id) { Sahte *t = bul(id); printf("unut %d\n", id); if (t) t->id = 0; }
void k_alan_bildir(int x, int y, int w, int h) { (void)x; (void)y; (void)w; (void)h; }
void k_klavye(int id) { static int son = -1; if (id != son) printf("klavye %d\n", son = id); }
void k_duzen(int d) { (void)d; }
void k_tekrar(int hiz, int ms) { printf("tekrar %d %d\n", hiz, ms); }
void k_ustunde(int id, int x, int y) { static int son = -1; if (id != son) printf("ustunde %d (%d,%d)\n", son = id, x, y); }
void k_dugme(int b, int bas) { printf("dugme %d %d\n", b, bas); }
void k_teker(const KOlay *o, int ters) { printf("teker %g %d\n", o->y, ters); }
void k_kisayol(int id, int t, int m) { printf("kisayol %d %d %d\n", id, t, m); }
void k_menuleri_kapat(void) {}
int k_surukleniyor(void) { return 0; }
int k_uyanik(void) { return 0; }
const unsigned *k_imlec(int *w, int *h, int *hx, int *hy, int *t) { *w = *h = *hx = *hy = *t = 0; return NULL; }
static char pano[4096];
void k_pano_yaz(const char *s) { snprintf(pano, sizeof pano, "%s", s); }
const char *k_pano_oku(void) { return pano; }
void k_tema(int koyu, unsigned v) { printf("tema %d %06x\n", koyu, v & 0xFFFFFF); }

#ifdef __APPLE__ /* /proc yok: Gorev Yoneticisi'nin gorunusu icin uydurma ama tutarli sayilar */
int k_surecler(KSurec *o, int max) {
    static const struct { const char *ad; int uyg, sahip, serit, mb, yuk; } S[] = {
        {"systemd", -1, 0, 1, 9, 0}, {"systemd-journal", -1, 0, 1, 14, 1}, {"systemd-logind", -1, 0, 1, 4, 0}, {"dbus-broker", -1, 81, 1, 3, 1},
        {"tala-v3", -1, 1000, 6, 212, 64}, {"pipewire", -1, 1000, 2, 11, 3}, {"wireplumber", -1, 1000, 5, 18, 1}, {"Xwayland", -1, 1000, 7, 41, 12},
        {"firefox", 17, 1000, 84, 386, 210}, {"Isolated Web Co", 17, 1000, 28, 241, 455}, {"WebExtensions", 17, 1000, 26, 58, 2},
        {"Socket Process", 17, 1000, 9, 12, 4}, {"systemd-resolve", -1, 977, 1, 6, 0}, {"systemd-network", -1, 978, 1, 5, 0}, {"polkitd", -1, 102, 4, 7, 0},
        {"rtkit-daemon", -1, 133, 3, 2, 0}, {"bash", -1, 1000, 1, 2, 0}, {"steam", 24, 1000, 31, 164, 38}, {"steamwebhelper", 24, 1000, 46, 297, 120}};
    int n = 0;
    for (size_t i = 0; i < sizeof S / sizeof *S && n < max; i++, n++) {
        memset(&o[n], 0, sizeof *o);
        o[n].pid = i ? 300 + (int)i * 37 : 1; o[n].uyg = S[i].uyg; o[n].sahip = S[i].sahip; o[n].serit = S[i].serit; o[n].durum = 'S';
        o[n].bellek = (k64)S[i].mb << 20;
        o[n].cpu = simdi / 1000 * (k64)S[i].yuk;
        snprintf(o[n].ad, sizeof o[n].ad, "%s", S[i].ad);
    }
    return n;
}
void k_olc(KOlcum *o) {
    static k64 bos[4], son, al, ver, oku, yaz;
    double t = (double)simdi / 1e6;
    k64 d = simdi - son;
    son = simdi;
    memset(o, 0, sizeof *o);
    o->ncek = 4;
    for (int i = 0; i < 4; i++) {
        double y = 0.28 + 0.22 * ((int)(t * (1.3 + i * 0.7)) % 7) / 7 + 0.1 * i * ((int)t % 3) / 3;
        bos[i] += (k64)((double)d * (1 - y));
        o->cek[i][0] = simdi; o->cek[i][1] = bos[i];
        o->top += simdi; o->bos += bos[i];
    }
    al += (k64)((double)d * (0.4 + (int)t % 5)); ver += d / 9 * (1 + (k64)t % 3); oku += d * ((k64)t % 4); yaz += d * ((k64)(t / 3) % 2);
    o->bel_top = 4096ull << 20; o->bel_bos = (2100ull + (k64)t % 9 * 40) << 20; o->bel_onbellek = 1280ull << 20; o->takas_top = 3072ull << 20; o->takas_dolu = 64ull << 20;
    o->ag_al = al * 2; o->ag_ver = ver; o->disk_oku = oku * 9; o->disk_yaz = yaz * 6;
    o->yuk = 0.7;
}
#endif

int main(int n, char **a) {
    if (n < 3 || !(betik = fopen(a[1], "r"))) { fprintf(stderr, "kullanim: tala-test betik cikti\n"); return 2; }
    cikti = a[2];
    for (int i = 0; n > 4 && i < 4; i++)
        if (modlar[i][0] == atoi(a[3])) { mod = i; W = modlar[i][0]; H = modlar[i][1]; }
    ekran = calloc(2560 * 1600, 4);
    olcum = getenv("TALA_OLCUM") != NULL;
    tala_basla();
    return 0;
}
