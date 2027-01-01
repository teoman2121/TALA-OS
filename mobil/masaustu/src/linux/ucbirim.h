/* Ucbirim: etkilesimli programlar (bash, sudo, pacman, nano, htop) icin xterm uyumlu ekran.
 * Terminal bir Linux komutunu bunun icinde calistirir; yukari kayan satirlar Terminal'in gecmisine eklenir. */
#define UC_SUT 260
#define UC_SAT 100
enum { UB_KALIN = 1, UB_ALTI = 2, UB_TERS = 4, UB_SOLUK = 8, UB_DEVAM = 16 /* iki genislikli karakterin sag yarisi */ };
typedef struct { CH c; u16 bicim; u32 on, arka; } Hucre; /* renk: 0 varsayilan, 1<<24 | RGB, 2<<24 | palet */
typedef struct {
    int sut, sat, x, y, ust, alt, sarma;
    Hucre f;                                   /* siradaki karakterin bicimi */
    struct { int x, y; Hucre f; } sakli;
    int yedekte, ok_uyg, yapistir, imlec, otosar, cizgi;
    int durum, np, p[16], ozel, ara;
    u32 u8k;
    int u8n;
    char osc[200];
    int nosc;
    CH baslik[96], son;
    char yanit[128];                           /* programin sordugu bilgiler: imlec yeri, aygit turu */
    int nyanit;
    Hucre *e, *e2;                             /* gorunen ekran, yedek (tam ekran programlar icin) */
    void (*gecmis)(void *, const Hucre *, int n); /* yukari kayan satir */
    void *sahip;
} Uc;

static Hucre *uc_h(Uc *u, int x, int y) { return &u->e[y * UC_SUT + x]; }
static void uc_sil(Uc *u, int x0, int y0, int x1, int y1) { /* uclar dahil */
    Hucre b = {u' ', 0, 0, u->f.arka};
    for (int y = imax(y0, 0); y <= y1 && y < u->sat; y++)
        for (int x = y == y0 ? x0 : 0; x < u->sut && (y < y1 || x <= x1); x++) *uc_h(u, x, y) = b;
}
static void uc_yukari(Uc *u, int ust, int n) { /* [ust, alt] bolgesi n satir yukari kayar */
    n = iclamp(n, 0, u->alt - ust + 1);
    for (int i = 0; i < n && !ust && !u->yedekte && u->gecmis; i++) u->gecmis(u->sahip, uc_h(u, 0, i), u->sut);
    for (int y = ust; y + n <= u->alt; y++) memcpy(uc_h(u, 0, y), uc_h(u, 0, y + n), sizeof(Hucre) * UC_SUT);
    for (int y = u->alt - n + 1; y <= u->alt && n; y++) uc_sil(u, 0, y, u->sut - 1, y);
}
static void uc_asagi(Uc *u, int ust, int n) {
    n = iclamp(n, 0, u->alt - ust + 1);
    for (int y = u->alt; y - n >= ust; y--) memcpy(uc_h(u, 0, y), uc_h(u, 0, y - n), sizeof(Hucre) * UC_SUT);
    for (int y = ust; y < ust + n; y++) uc_sil(u, 0, y, u->sut - 1, y);
}
static void uc_alt_satir(Uc *u) {
    u->sarma = 0;
    if (u->y == u->alt) uc_yukari(u, u->ust, 1);
    else if (u->y < u->sat - 1) u->y++;
}
static void uc_git(Uc *u, int x, int y) { u->x = iclamp(x, 0, u->sut - 1); u->y = iclamp(y, 0, u->sat - 1); u->sarma = 0; }
static int uc_genis(u32 c) { /* Dogu Asya yazilari ve emoji iki sutun kaplar */
    return (c >= 0x1100 && c <= 0x115F) || (c >= 0x2E80 && c <= 0xA4CF) || (c >= 0xAC00 && c <= 0xD7A3) || (c >= 0xF900 && c <= 0xFAFF) ||
           (c >= 0xFE30 && c <= 0xFE6F) || (c >= 0xFF00 && c <= 0xFF60) || (c >= 0x1F300 && c <= 0x1F64F) || (c >= 0x1F900 && c <= 0x1F9FF) || (c >= 0x20000 && c <= 0x3FFFD);
}
static void uc_koy(Uc *u, u32 c) {
    static const CH CIZGI[] = u"◆▒\t\f\r\n°±\v\v┘┐┌└┼⎺⎻─⎼⎽├┤┴┬│≤≥π≠£·"; /* ESC ( 0: 0x60..0x7E */
    if (c >= 0x300 && c <= 0x36F) return; /* birlesen isaretler */
    if (u->cizgi && c >= 0x60 && c <= 0x7E) c = CIZGI[c - 0x60];
    int g = uc_genis(c) ? 2 : 1;
    if (u->sarma || u->x + g > u->sut) {
        if (u->otosar) { u->x = 0; uc_alt_satir(u); }
        else u->x = u->sut - g;
        u->sarma = 0;
    }
    Hucre h = u->f;
    h.c = c > 0xFFFF ? u'□' : (CH)c;
    *uc_h(u, u->x, u->y) = h;
    if (g == 2) { h.c = u' '; h.bicim |= UB_DEVAM; *uc_h(u, u->x + 1, u->y) = h; }
    u->son = (CH)c;
    if (u->x + g >= u->sut) { u->x = u->sut - 1; u->sarma = 1; }
    else u->x += g;
}
static void uc_yedek(Uc *u, int ac) {
    if (ac == u->yedekte) return;
    Hucre *t = u->e;
    u->e = u->e2;
    u->e2 = t;
    u->yedekte = ac;
    if (ac) uc_sil(u, 0, 0, u->sut - 1, u->sat - 1);
}
static void uc_sifirla(Uc *u) {
    memset(&u->f, 0, sizeof u->f);
    uc_yedek(u, 0);
    u->ust = 0;
    u->alt = u->sat - 1;
    u->imlec = u->otosar = 1;
    u->ok_uyg = u->yapistir = u->cizgi = u->sarma = 0;
}
static void uc_boyut(Uc *u, int sut, int sat) {
    sut = iclamp(sut, 20, UC_SUT - 2);
    sat = iclamp(sat, 4, UC_SAT);
    if (!u->e) {
        u->e = xalloc(sizeof(Hucre) * UC_SUT * UC_SAT);
        u->e2 = xalloc(sizeof(Hucre) * UC_SUT * UC_SAT);
        for (int i = 0; i < UC_SUT * UC_SAT; i++) u->e[i].c = u->e2[i].c = u' ';
    }
    int eski = u->sut, fazla = u->y - sat + 1;
    u->alt = u->sat - 1;
    if (fazla > 0 && !u->yedekte) { uc_yukari(u, 0, fazla); u->y -= fazla; } /* pencere kisaldi: imlec gorunur kalsin */
    int once = u->sat;
    u->sut = sut;
    u->sat = sat;
    u->ust = 0;
    u->alt = sat - 1;
    if (eski && sut > eski) for (int y = 0; y < sat; y++) for (int x = eski; x < sut; x++) *uc_h(u, x, y) = (Hucre){u' ', 0, 0, 0};
    for (int y = once; y < sat; y++) uc_sil(u, 0, y, sut - 1, y);
    uc_git(u, u->x, u->y);
}
static void uc_yanitla(Uc *u, const CH *s) {
    for (; *s && u->nyanit < (int)sizeof u->yanit - 1; s++) u->yanit[u->nyanit++] = (char)*s;
}
static void uc_sgr(Uc *u) {
    for (int i = 0; i < u->np; i++) {
        int v = u->p[i];
        if (v == 0) memset(&u->f, 0, sizeof u->f);
        else if (v == 1) u->f.bicim |= UB_KALIN;
        else if (v == 2) u->f.bicim |= UB_SOLUK;
        else if (v == 4) u->f.bicim |= UB_ALTI;
        else if (v == 7) u->f.bicim |= UB_TERS;
        else if (v == 22) u->f.bicim &= (u16)~(UB_KALIN | UB_SOLUK);
        else if (v == 24) u->f.bicim &= (u16)~UB_ALTI;
        else if (v == 27) u->f.bicim &= (u16)~UB_TERS;
        else if (v >= 30 && v <= 37) u->f.on = 2u << 24 | (u32)(v - 30);
        else if (v >= 90 && v <= 97) u->f.on = 2u << 24 | (u32)(v - 82);
        else if (v >= 40 && v <= 47) u->f.arka = 2u << 24 | (u32)(v - 40);
        else if (v >= 100 && v <= 107) u->f.arka = 2u << 24 | (u32)(v - 92);
        else if (v == 39) u->f.on = 0;
        else if (v == 49) u->f.arka = 0;
        else if ((v == 38 || v == 48) && i + 2 < u->np) {
            u32 r = 0;
            if (u->p[i + 1] == 5) { r = 2u << 24 | (u32)(u->p[i + 2] & 255); i += 2; }
            else if (u->p[i + 1] == 2 && i + 4 < u->np) {
                r = 1u << 24 | (u32)(u->p[i + 2] & 255) << 16 | (u32)(u->p[i + 3] & 255) << 8 | (u32)(u->p[i + 4] & 255);
                i += 4;
            }
            if (v == 38) u->f.on = r; else u->f.arka = r;
        }
    }
}
static void uc_kip(Uc *u, int ac) { /* ESC [ ? n h/l */
    for (int i = 0; i < u->np && u->ozel == '?'; i++) switch (u->p[i]) {
        case 1: u->ok_uyg = ac; break;
        case 7: u->otosar = ac; break;
        case 25: u->imlec = ac; break;
        case 47: case 1047: uc_yedek(u, ac); break;
        case 1049:
            if (ac) { u->sakli.x = u->x; u->sakli.y = u->y; u->sakli.f = u->f; uc_yedek(u, 1); uc_git(u, 0, 0); }
            else { uc_yedek(u, 0); u->f = u->sakli.f; uc_git(u, u->sakli.x, u->sakli.y); }
            break;
        case 2004: u->yapistir = ac; break;
    }
}
static void uc_csi(Uc *u, int c) {
    int a = imax(u->p[0], 1), b = imax(u->np > 1 ? u->p[1] : 1, 1), sol = u->sut - u->x;
    CH s[48];
    switch (c) {
    case '@':
        a = imin(a, sol);
        for (int x = u->sut - 1; x >= u->x + a; x--) *uc_h(u, x, u->y) = *uc_h(u, x - a, u->y);
        uc_sil(u, u->x, u->y, u->x + a - 1, u->y);
        break;
    case 'A': uc_git(u, u->x, imax(u->y - a, u->y >= u->ust ? u->ust : 0)); break;
    case 'B': case 'e': uc_git(u, u->x, imin(u->y + a, u->y <= u->alt ? u->alt : u->sat - 1)); break;
    case 'C': case 'a': uc_git(u, u->x + a, u->y); break;
    case 'D': uc_git(u, u->x - a, u->y); break;
    case 'E': uc_git(u, 0, u->y + a); break;
    case 'F': uc_git(u, 0, u->y - a); break;
    case 'G': case '`': uc_git(u, a - 1, u->y); break;
    case 'H': case 'f': uc_git(u, b - 1, a - 1); break;
    case 'I': uc_git(u, (u->x / 8 + a) * 8, u->y); break;
    case 'Z': uc_git(u, ((u->x + 7) / 8 - a) * 8, u->y); break;
    case 'J':
        if (u->p[0] == 0) uc_sil(u, u->x, u->y, u->sut - 1, u->sat - 1);
        else if (u->p[0] == 1) uc_sil(u, 0, 0, u->x, u->y);
        else uc_sil(u, 0, 0, u->sut - 1, u->sat - 1);
        break;
    case 'K': uc_sil(u, u->p[0] ? 0 : u->x, u->y, u->p[0] == 1 ? u->x : u->sut - 1, u->y); break;
    case 'L': if (u->y >= u->ust && u->y <= u->alt) uc_asagi(u, u->y, a); break;
    case 'M': if (u->y >= u->ust && u->y <= u->alt) { int g = u->yedekte; u->yedekte = 1; uc_yukari(u, u->y, a); u->yedekte = g; } break;
    case 'P':
        a = imin(a, sol);
        for (int x = u->x; x + a < u->sut; x++) *uc_h(u, x, u->y) = *uc_h(u, x + a, u->y);
        uc_sil(u, u->sut - a, u->y, u->sut - 1, u->y);
        break;
    case 'S': uc_yukari(u, u->ust, a); break;
    case 'T': uc_asagi(u, u->ust, a); break;
    case 'X': uc_sil(u, u->x, u->y, imin(u->x + a, u->sut) - 1, u->y); break;
    case 'b': for (int i = 0; i < a && i < UC_SUT; i++) uc_koy(u, u->son); break;
    case 'c': if (!u->ozel) uc_yanitla(u, u"\x1b[?62;22c"); else if (u->ozel == '>') uc_yanitla(u, u"\x1b[>1;10;0c"); break;
    case 'd': uc_git(u, u->x, a - 1); break;
    case 'h': uc_kip(u, 1); break;
    case 'l': uc_kip(u, 0); break;
    case 'm': if (!u->ozel) uc_sgr(u); break;
    case 'n':
        if (u->p[0] == 5) uc_yanitla(u, u"\x1b[0n");
        else if (u->p[0] == 6) { fmt(s, 48, u"\x1b[%d;%dR", u->y + 1, u->x + 1); uc_yanitla(u, s); }
        break;
    case 'r':
        if (u->ozel) break;
        u->ust = iclamp(a - 1, 0, u->sat - 2);
        u->alt = u->np > 1 && u->p[1] ? iclamp(u->p[1] - 1, u->ust + 1, u->sat - 1) : u->sat - 1;
        uc_git(u, 0, 0);
        break;
    case 's': u->sakli.x = u->x; u->sakli.y = u->y; u->sakli.f = u->f; break;
    case 'u': if (!u->ozel) { u->f = u->sakli.f; uc_git(u, u->sakli.x, u->sakli.y); } break;
    }
}
enum { UD_DUZ, UD_ESC, UD_CSI, UD_OSC, UD_OSC_ESC, UD_KUME, UD_ATLA, UD_ATLA_ESC };
static void uc_bayt(Uc *u, u8 c) {
    switch (u->durum) {
    case UD_ESC:
        u->durum = UD_DUZ;
        switch (c) {
        case '[': u->durum = UD_CSI; u->np = 1; u->ozel = u->ara = 0; memset(u->p, 0, sizeof u->p); break;
        case ']': u->durum = UD_OSC; u->nosc = 0; break;
        case 'P': case '_': case '^': u->durum = UD_ATLA; break;
        case '(': u->durum = UD_KUME; u->ara = 0; break;
        case ')': case '*': case '+': case '#': case '%': u->durum = UD_KUME; u->ara = 1; break;
        case '7': u->sakli.x = u->x; u->sakli.y = u->y; u->sakli.f = u->f; break;
        case '8': u->f = u->sakli.f; uc_git(u, u->sakli.x, u->sakli.y); break;
        case 'D': uc_alt_satir(u); break;
        case 'E': u->x = 0; uc_alt_satir(u); break;
        case 'M': u->sarma = 0; if (u->y == u->ust) uc_asagi(u, u->ust, 1); else if (u->y) u->y--; break;
        case 'c': uc_sifirla(u); uc_sil(u, 0, 0, u->sut - 1, u->sat - 1); uc_git(u, 0, 0); break;
        }
        return;
    case UD_KUME: if (!u->ara) u->cizgi = c == '0'; u->durum = UD_DUZ; return;
    case UD_CSI:
        if (c >= '0' && c <= '9') { int *p = &u->p[u->np - 1]; if (*p < 99999) *p = *p * 10 + c - '0'; }
        else if (c == ';' || c == ':') { if (u->np < 16) u->np++; }
        else if (c >= '<' && c <= '?') u->ozel = c;
        else if (c >= 0x20 && c <= 0x2F) u->ara = c;
        else if (c >= 0x40 && c <= 0x7E) { u->durum = UD_DUZ; if (!u->ara) uc_csi(u, c); }
        else if (c == 27) u->durum = UD_ESC;
        return;
    case UD_OSC:
        if (c == 27) { u->durum = UD_OSC_ESC; return; }
        if (c != 7) { if (u->nosc < (int)sizeof u->osc - 1) u->osc[u->nosc++] = (char)c; return; }
        /* fallthrough */
    case UD_OSC_ESC:
        u->durum = UD_DUZ;
        u->osc[u->nosc] = 0;
        if ((u->osc[0] == '0' || u->osc[0] == '2') && u->osc[1] == ';') utf8to16((u8 *)u->osc + 2, u->nosc - 2, u->baslik, 96);
        return;
    case UD_ATLA: if (c == 27) u->durum = UD_ATLA_ESC; else if (c == 7) u->durum = UD_DUZ; return;
    case UD_ATLA_ESC: u->durum = UD_DUZ; return;
    }
    if (c < 0x20 || c == 0x7F) {
        u->u8n = 0;
        switch (c) {
        case 8: if (u->x) u->x--; u->sarma = 0; break;
        case 9: uc_git(u, (u->x / 8 + 1) * 8, u->y); break;
        case 10: case 11: case 12: uc_alt_satir(u); break;
        case 13: u->x = 0; u->sarma = 0; break;
        case 14: u->cizgi = 1; break;
        case 15: u->cizgi = 0; break;
        case 27: u->durum = UD_ESC; break;
        }
        return;
    }
    if (c < 0x80) { u->u8n = 0; uc_koy(u, c); return; }
    if (c >= 0xC0) { u->u8n = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : 1; u->u8k = c & (u8)(0x3F >> u->u8n); return; }
    if (!u->u8n) return;
    u->u8k = u->u8k << 6 | (c & 0x3F);
    if (!--u->u8n) uc_koy(u, u->u8k);
}

/* ---- cizim ---- */
static u32 uc_renk(u32 r, u32 yoksa) {
    static const u32 ACIK[16] = {0x1D1D1F, 0xC4321C, 0x1E8E3E, 0x9A6B00, 0x2457D6, 0xA23BB8, 0x0B7F8C, 0x8A8A8F,
                                 0x5B5B60, 0xE5484D, 0x2BA84A, 0xB7800A, 0x3B74F2, 0xC257D6, 0x1299A8, 0xD1D1D6};
    static const u32 KOYU[16] = {0x3A3A3C, 0xFF6961, 0x4CD964, 0xFFD426, 0x5EA1FF, 0xDA8FFF, 0x64D2FF, 0xD1D1D6,
                                 0x8E8E93, 0xFF8A80, 0x7BEB8C, 0xFFE066, 0x8ABBFF, 0xE8B4FF, 0x99E3FF, 0xFFFFFF};
    if (!r) return yoksa;
    if (r >> 24 == 1) return RGB(r & 0xFFFFFF);
    u32 i = r & 255;
    if (i < 16) return RGB((cfg.dark ? KOYU : ACIK)[i]);
    if (i >= 232) { u32 g = 8 + (i - 232) * 10; return RGB(g << 16 | g << 8 | g); }
    i -= 16;
    u32 k[3] = {i / 36, i / 6 % 6, i % 6}, s = 0;
    for (int j = 0; j < 3; j++) s = s << 8 | (k[j] ? 55 + k[j] * 40 : 0);
    return RGB(s);
}
/* cizgi ve blok karakterleri yazi tipinde yok: hucreyi tam dolduracak bicimde cizilir */
static int uc_cizgi(CH c, int x, int y, int w, int h, u32 r) {
    static const struct { CH c; u8 k; } K[] = { /* sol 1, sag 2, ust 4, alt 8 */
        {0x2500, 3}, {0x2501, 3}, {0x2502, 12}, {0x2503, 12}, {0x250C, 10}, {0x2510, 9}, {0x2514, 6}, {0x2518, 5}, {0x251C, 14}, {0x2524, 13},
        {0x252C, 11}, {0x2534, 7}, {0x253C, 15}, {0x2550, 3}, {0x2551, 12}, {0x2554, 10}, {0x2557, 9}, {0x255A, 6}, {0x255D, 5}, {0x2560, 14},
        {0x2563, 13}, {0x2566, 11}, {0x2569, 7}, {0x256C, 15}, {0x256D, 10}, {0x256E, 9}, {0x256F, 5}, {0x2570, 6}, {0x2574, 1}, {0x2576, 2}};
    int mx = x + w / 2, my = y + h / 2;
    for (UINTN i = 0; i < sizeof K / sizeof *K; i++) {
        if (K[i].c != c) continue;
        if (K[i].k & 1) fill(x, my, mx - x + 1, 1, r);
        if (K[i].k & 2) fill(mx, my, x + w - mx, 1, r);
        if (K[i].k & 4) fill(mx, y, 1, my - y + 1, r);
        if (K[i].k & 8) fill(mx, my, 1, y + h - my, r);
        return 1;
    }
    if (c >= 0x2581 && c <= 0x2588) { int b = h * (c - 0x2580) / 8; fill(x, y + h - b, w, b, r); return 1; }
    if (c >= 0x2589 && c <= 0x258F) { fill(x, y, imax(w * (0x2590 - c) / 8, 1), h, r); return 1; }
    if (c == 0x2580) { fill(x, y, w, h / 2, r); return 1; }
    if (c == 0x2590) { fill(x + w / 2, y, w - w / 2, h, r); return 1; }
    if (c >= 0x2591 && c <= 0x2593) { fill(x, y, w, h, (r & 0xFFFFFF) | (u32)(c - 0x2590) * 64u << 24); return 1; }
    if (c >= 0x2800 && c <= 0x28FF) { /* braille: htop ve btop grafikleri */
        static const u8 YER[8] = {0, 2, 4, 1, 3, 5, 6, 7};
        for (int i = 0; i < 8; i++) if ((c - 0x2800) >> i & 1) fill(x + 1 + (YER[i] & 1) * (w / 2), y + 2 + (YER[i] >> 1) * (h / 4), 2, 2, r);
        return 1;
    }
    return 0;
}
static int uc_dolu(Uc *u) { /* kullanilan satir sayisi: kisa ciktilar oncekilerin hemen altinda gorunsun */
    int n = u->y + 1;
    if (u->yedekte) return u->sat;
    for (int y = u->sat - 1; y >= n; y--)
        for (int x = 0; x < u->sut; x++) if (uc_h(u, x, y)->c != u' ' || uc_h(u, x, y)->arka) return y + 1;
    return n;
}
/* bir satirin hucreleri; im: imlecin sutunu, -1 yok */
static void uc_hucreler(const Hucre *s, int n, int x0, int y, int hw, int hh, int im, u32 zemin) {
    const Font *f = FT(F_MONO);
    for (int x = 0; x < n; x++) {
        const Hucre *h = &s[x];
        if (h->bicim & UB_DEVAM) continue;
        int w = x + 1 < n && (h[1].bicim & UB_DEVAM) ? 2 * hw : hw, px = x0 + x * hw;
        u32 on = uc_renk(h->on, T.text), ar = uc_renk(h->arka, zemin);
        if ((h->bicim & UB_KALIN) && h->on >> 24 == 2 && (h->on & 255) < 8) on = uc_renk(h->on + 8, T.text);
        if (h->bicim & UB_SOLUK) on = mixrgb(on, ar, 0.45f);
        if (((h->bicim & UB_TERS) != 0) != (x == im)) { u32 t = on; on = ar; ar = t; }
        if (ar != zemin) fill(px, y, w, hh, ar);
        if (h->c == u' ') continue;
        if (!uc_cizgi(h->c, px, y, w, hh, on)) {
            CH c = h->c > 0x7E && glyph(f, h->c) == glyph(f, u'?') ? u'□' : h->c; /* yazi tipinde olmayan karakter */
            textn(f, px, y, &c, 1, on);
            if (h->bicim & UB_KALIN) textn(f, px + 1, y, &c, 1, (on & 0xFFFFFF) | 90u << 24);
        }
        if (h->bicim & UB_ALTI) fill(px, y + hh - 2, w, 1, on);
    }
}
static void uc_ciz(Uc *u, int x0, int y0, int ilk, int n, int hw, int hh, int etkin, u32 zemin) {
    for (int y = ilk; y < ilk + n && y < u->sat; y++)
        uc_hucreler(uc_h(u, 0, y), u->sut, x0, y0 + (y - ilk) * hh, hw, hh, etkin && u->imlec && y == u->y ? u->x : -1, zemin);
}

/* ---- tuslar ---- */
static int uc_tus(const Uc *u, const Key *k, char *o) {
    static const struct { u16 scan; const char *s; } T_[] = {
        {5, "\x1b[H"}, {6, "\x1b[F"}, {7, "\x1b[2~"}, {8, "\x1b[3~"}, {9, "\x1b[5~"}, {10, "\x1b[6~"}, {0x0B, "\x1bOP"}, {0x0C, "\x1bOQ"}, {0x0D, "\x1bOR"},
        {0x0E, "\x1bOS"}, {0x0F, "\x1b[15~"}, {0x10, "\x1b[17~"}, {0x11, "\x1b[18~"}, {0x12, "\x1b[19~"}, {0x13, "\x1b[20~"}, {0x14, "\x1b[21~"},
        {0x15, "\x1b[23~"}, {0x16, "\x1b[24~"}, {0x17, "\x1b"}};
    int n = 0;
    if (k->scan >= 1 && k->scan <= 4) { /* yukari asagi sag sol */
        o[n++] = 27;
        if (k->ctrl || k->shift || k->alt) {
            o[n++] = '['; o[n++] = '1'; o[n++] = ';';
            o[n++] = (char)('1' + (k->shift ? 1 : 0) + (k->alt ? 2 : 0) + (k->ctrl ? 4 : 0));
        } else o[n++] = u->ok_uyg ? 'O' : '[';
        o[n++] = (char)('A' + k->scan - 1);
        return n;
    }
    for (UINTN i = 0; i < sizeof T_ / sizeof *T_; i++)
        if (T_[i].scan == k->scan) { while (T_[i].s[n]) { o[n] = T_[i].s[n]; n++; } return n; }
    if (!k->ch && !k->raw) return 0;
    if (k->alt) o[n++] = 27;
    if (k->ch == 13) o[n++] = 13;
    else if (k->ch == 8) o[n++] = k->ctrl ? 8 : 127;
    else if (k->ch == 9 && k->shift) { o[n++] = 27; o[n++] = '['; o[n++] = 'Z'; }
    else if (k->ch == 9) o[n++] = 9;
    else if (k->ctrl) {
        CH r = k->raw;
        if (r >= u'a' && r <= u'z') o[n++] = (char)(r - u'a' + 1);
        else if (r >= u'A' && r <= u'Z') o[n++] = (char)(r - u'A' + 1);
        else if (r == u' ' || r == u'2') o[n++] = 0;
        else if (r == u'[' || r == u'3') o[n++] = 27;
        else if (r == u'\\' || r == u'4') o[n++] = 28;
        else if (r == u']' || r == u'5') o[n++] = 29;
        else if (r == u'6') o[n++] = 30;
        else if (r == u'/' || r == u'-' || r == u'7') o[n++] = 31;
        else return 0;
    } else n += utf16to8(&k->ch, 1, (u8 *)o + n, 4);
    return n;
}
