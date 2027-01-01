/* Arayuz dilleri. Metinler kodda Turkce yazilir; cizim aninda secili dildeki karsiligi bulunur (ozetle aranir).
 * Ingilizce programin icindedir (dil_en.h); digerleri \TALA\SYS\DIL\xx.TLD paketleridir (ci/dil-paket.py uretir):
 *   "TDL1", metin sayisi, harf havuzu (u16 adedi), yazi tipi sayisi, sekil sayisi | {ozet, yer}[] | u16[] | yazi tipi basina Glyph[] | pikseller
 * Ana yazi tipinde olmayan harfler (Arapca ve Hintcede butun sozcukler) 0xE000'den baslayan ozel kodlarla gelir. */
#define NDIL 21
static const struct { const char *kod; const CH *ad; } DILLER[NDIL] = {
    {"tr", u"Türkçe"}, {"en", u"English"}, {"de", u"Deutsch"}, {"fr", u"Français"}, {"es", u"Español"}, {"it", u"Italiano"},
    {"pt", u"Português"}, {"nl", u"Nederlands"}, {"pl", u"Polski"}, {"ru", u"Русский"}, {"uk", u"Українська"}, {"el", u"Ελληνικά"},
    {"ar", u"العربية"}, {"fa", u"فارسی"}, {"hi", u"हिन्दी"}, {"zh", u"中文"}, {"ja", u"日本語"}, {"ko", u"한국어"},
    {"id", u"Indonesia"}, {"vi", u"Tiếng Việt"}, {"az", u"Azərbaycan"}};
typedef struct { u32 imza, nmetin, nharf, nyazi, nsekil; } DilBas;
typedef struct { u32 ozet, yer; } DilMetin;
typedef struct { const DilBas *b; const DilMetin *m; const CH *harf; const u8 *sekil, *pix; u32 taban; } DilPaket;
static int dil;              /* cizimde kullanilan dil: DILLER'deki sirasi */
static DilPaket dil_p, dil_ad; /* secili dil; dil adlari (secim listesi) */
#include "dil_en.h"

static const CH *dil_bul(const DilPaket *p, u32 h) {
    if (!p->b) return NULL;
    int a = 0, b = (int)p->b->nmetin - 1;
    while (a <= b) {
        int o = (a + b) / 2;
        if (p->m[o].ozet == h) return p->harf + p->m[o].yer;
        if (p->m[o].ozet < h) a = o + 1; else b = o - 1;
    }
    return NULL;
}
static u32 dil_ozet(const CH *s) {
    u32 h = 2166136261u;
    for (int i = 0; s[i]; i++) h = (h ^ s[i]) * 16777619u;
    return h;
}
/* karsiligi yoksa NULL */
static const CH *cev_(const CH *s) {
    if (!dil || !s || !s[0]) return NULL;
    u32 h = dil_ozet(s);
    const CH *c = dil > 1 ? dil_bul(&dil_p, h) : NULL;
    if (c) return c;
    int a = 0, b = (int)(sizeof DIL_EN / sizeof *DIL_EN) - 1;
    while (a <= b) {
        int o = (a + b) / 2;
        if (DIL_EN[o].h == h) return DIL_EN[o].s;
        if (DIL_EN[o].h < h) a = o + 1; else b = o - 1;
    }
    return NULL;
}
static const CH *cev(const CH *s) { const CH *c = cev_(s); return c ? c : s; }
static int dil_rtl(void) { return dil == 12 || dil == 13; }
