/* TALA-OS cekirdegi (masaustu/src/os.c) bu dosyada derlenir; telefon arayuzunun kullandigi parcalar (duvar kagidi, satranc) buradan acilir. */
#include <jni.h>
#include "../../masaustu/src/os.c"

int masa_kaydet(JavaVM *v);
JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM *v, void *r) { (void)r; return masa_kaydet(v) ? JNI_VERSION_1_6 : JNI_ERR; }

/* ---- duvar kagitlari: telefonun cozunurlugunde hesaplanir ---- */
/* 7 ve sonrasi: ust uste binen yumusak isikli yapraklar; her birinin koyu cesidi (no + 100) vardir. */
typedef struct { float x, y, r; u32 a, b; } Yaprak18;
static const Yaprak18 Y18[4][6] = {
    {{.5f, .1f, 1.9f, 0x6FB6FA, 0x2A6FE8}, {1.25f, .55f, .98f, 0x5AA9FF, 0x1449CC}, {-.28f, 1.0f, .92f, 0x86C8FF, 0x1F6FE6}, {1.1f, 1.45f, .86f, 0x6CC4F7, 0x1240BE}, {.1f, 1.95f, .84f, 0x9AD6FF, 0x2C86F0}, {1.05f, 2.42f, .78f, 0x62B4FA, 0x1236A6}},
    {{.5f, .1f, 1.9f, 0xFFD566, 0xFFA01F}, {1.25f, .55f, .98f, 0xFFC04A, 0xF9781C}, {-.28f, 1.0f, .92f, 0xFFDC82, 0xFF9322}, {1.1f, 1.45f, .86f, 0xFFB765, 0xF35A36}, {.1f, 1.95f, .84f, 0xFFE29A, 0xFF9C34}, {1.05f, 2.42f, .78f, 0xFFA272, 0xDE4058}},
    {{.5f, .1f, 1.9f, 0xFFA8C8, 0xF9649E}, {1.25f, .55f, .98f, 0xFF8FBB, 0xE03581}, {-.28f, 1.0f, .92f, 0xFFBCD2, 0xFA6698}, {1.1f, 1.45f, .86f, 0xFF9DB9, 0xCC2A76}, {.1f, 1.95f, .84f, 0xFFC6D2, 0xFB7A9C}, {1.05f, 2.42f, .78f, 0xF98FA2, 0xA3247A}},
    {{.5f, .1f, 1.9f, 0xB59CFB, 0x7455E8}, {1.25f, .55f, .98f, 0xA284FB, 0x5630CE}, {-.28f, 1.0f, .92f, 0xC4AEFF, 0x7C52E6}, {1.1f, 1.45f, .86f, 0xAC9BFA, 0x3E29B4}, {.1f, 1.95f, .84f, 0xD2BEFF, 0x8B62EC}, {1.05f, 2.42f, .78f, 0x9C8CF2, 0x2C1E8C}}};
static inline float yumusak(float t) { t = t < 0 ? 0 : t > 1 ? 1 : t; return t * t * (3 - 2 * t); }
static void duvar18(int no, int koyu, u32 *p, int w, int h) {
    const Yaprak18 *l = Y18[no & 3];
    float s = (float)h / 2.17f, kay = ((float)w / s - 1) / 2; /* yapraklar boya gore olceklenir; genis ekranda ortalanir */
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        float X = (float)x / s - kay, Y = (float)y / s, c[3] = {0, 0, 0};
        for (int i = 0; i < 6; i++) {
            float dx = X - l[i].x, dy = Y - l[i].y, d = l[i].r - __builtin_sqrtf(dx * dx + dy * dy); /* kenardan iceri uzaklik */
            if (i && d < -.34f) continue;
            float g = i ? .42f * yumusak(1 + d / .34f) : 0; /* disarida, alttaki yapragin koyu rengine donen yumusak golge */
            if (d < 0) { for (int k = 0; k < 3; k++) c[k] += ((float)(l[i - 1].b >> (16 - 8 * k) & 255) * .62f - c[k]) * g; if (d < -1.2f / s) continue; }
            float t = yumusak(d / (i ? .78f : 1.9f)), al = i ? (d + 1.2f / s) * s / 2.4f : 1;
            if (al > 1) al = 1;
            float pr = i ? .30f * (1 - yumusak(d / .035f)) : 0; /* kenarda ince isik */
            for (int k = 0; k < 3; k++) {
                float a = (float)(l[i].a >> (16 - 8 * k) & 255), b = (float)(l[i].b >> (16 - 8 * k) & 255), v = a + (b - a) * t;
                v += (255 - v) * pr;
                c[k] += (v - c[k]) * al;
            }
        }
        int q[3], gr = ((x * 7 + y * 13) ^ (x * y)) & 1; /* bant olusmasin diye bir birimlik dagitma */
        for (int k = 0; k < 3; k++) {
            float v = c[k];
            if (koyu) { float o = (c[0] * .3f + c[1] * .59f + c[2] * .11f); v = (v * 1.25f - o * .25f) * .46f - 14; }
            q[k] = iclamp((int)v + gr, 0, 255);
        }
        p[y * w + x] = 0xFF000000u | (u32)q[0] << 16 | (u32)q[1] << 8 | (u32)q[2];
    }
}
JNIEXPORT void JNICALL Java_tr_com_talaos_mobil_Yerel_duvar(JNIEnv *e, jclass c, jint idx, jintArray px, jint w, jint h) {
    (void)c;
    if (w < 1 || h < 1 || w > 4096 || h > 4096 || (*e)->GetArrayLength(e, px) < w * h) return;
    u32 *p = k_ayir((u64)w * h * 4); /* uzun surer: cop toplayiciyi bekletmemek icin Java dizisine en sonda kopyalanir */
    if (!p) return;
    if (idx >= 7) duvar18(idx % 100 - 7, idx >= 100, p, w, h); else wall_generate(idx, p, w, h);
    (*e)->SetIntArrayRegion(e, px, 0, w * h, (const jint *)p);
    k_birak(p);
}
/* pencerenin arkasindaki buzlu cam: kucuk goruntu uzerinde gecis basina kutu bulanikligi */
JNIEXPORT void JNICALL Java_tr_com_talaos_mobil_Yerel_bulanik(JNIEnv *e, jclass c, jintArray px, jint w, jint h, jint gecis) {
    (void)c;
    if (w < 8 || h < 8 || (*e)->GetArrayLength(e, px) < w * h) return;
    u32 *ara = k_ayir((u64)w * h * 4), *p = ara ? (*e)->GetPrimitiveArrayCritical(e, px, NULL) : NULL;
    if (p) {
        for (int g = 0; g < gecis; g++) {
            for (int y = 0; y < h; y++) box_pass(p + y * w, ara + y * w, w, 1);
            for (int x = 0; x < w; x++) box_pass(ara + x, p + x, h, w);
        }
        for (int i = 0; i < w * h; i++) { /* canlilik, gfx.h'deki backdrop ile ayni */
            int r = p[i] >> 16 & 255, g = p[i] >> 8 & 255, b = p[i] & 255, l = (r * 77 + g * 150 + b * 29) >> 8;
            p[i] = 0xFF000000u | (u32)iclamp(l + (r - l) * 6 / 4, 0, 255) << 16 | (u32)iclamp(l + (g - l) * 6 / 4, 0, 255) << 8 | (u32)iclamp(l + (b - l) * 6 / 4, 0, 255);
        }
        (*e)->ReleasePrimitiveArrayCritical(e, px, p, 0);
    }
    k_birak(ara);
}

/* ---- satranc ---- */
static Chess sat;
static jbyteArray baytlar(JNIEnv *e, const u8 *b, int n) {
    jbyteArray a = (*e)->NewByteArray(e, n);
    if (a) (*e)->SetByteArrayRegion(e, a, 0, n, (const jbyte *)b);
    return a;
}
JNIEXPORT void JNICALL Java_tr_com_talaos_mobil_Yerel_satYeni(JNIEnv *e, jclass c) { (void)e; (void)c; chess_reset(&sat); }
/* 0..63 taslar, 64 sira, 65 bitti, 66 son hamle nereden (255 yok), 67 nereye, 68 sah cekilen kare (255 yok) */
JNIEXPORT jbyteArray JNICALL Java_tr_com_talaos_mobil_Yerel_satTahta(JNIEnv *e, jclass c) {
    u8 b[69];
    (void)c;
    memcpy(b, sat.b, 64);
    b[64] = (u8)sat.turn; b[65] = (u8)sat.over;
    b[66] = sat.nhist ? sat.hist[sat.nhist - 1].from : 255;
    b[67] = sat.nhist ? sat.hist[sat.nhist - 1].to : 255;
    int s = king_sq(&sat, sat.turn);
    b[68] = attacked(&sat, s, !sat.turn) ? (u8)s : 255;
    return baytlar(e, b, 69);
}
JNIEXPORT jbyteArray JNICALL Java_tr_com_talaos_mobil_Yerel_satHedef(JNIEnv *e, jclass c, jint k) {
    u8 t[64] = {0};
    Move m[220];
    (void)c;
    int n = legal_moves(&sat, m);
    for (int i = 0; i < n; i++) if (m[i].from == k) t[m[i].to] = 1;
    return baytlar(e, t, 64);
}
JNIEXPORT jboolean JNICALL Java_tr_com_talaos_mobil_Yerel_satOyna(JNIEnv *e, jclass c, jint a, jint b) {
    Move m[220];
    (void)e; (void)c;
    if (sat.over || sat.nhist >= 599) return 0;
    int n = legal_moves(&sat, m);
    for (int i = 0; i < n; i++)
        if (m[i].from == a && m[i].to == b) {
            sat.hist[sat.nhist] = m[i];
            make_move(&sat, &sat.hist[sat.nhist++]);
            chess_status(&sat);
            return 1;
        }
    return 0;
}
JNIEXPORT void JNICALL Java_tr_com_talaos_mobil_Yerel_satRakip(JNIEnv *e, jclass c) { (void)e; (void)c; if (!sat.over && sat.turn) chess_ai(&sat); }
JNIEXPORT void JNICALL Java_tr_com_talaos_mobil_Yerel_satGeri(JNIEnv *e, jclass c) { (void)e; (void)c; chess_undo(&sat); }
JNIEXPORT jstring JNICALL Java_tr_com_talaos_mobil_Yerel_satDurum(JNIEnv *e, jclass c) { (void)c; return (*e)->NewString(e, sat.status, slen(sat.status)); }
/* kayit: hamleler nereden/nereye ciftleri */
JNIEXPORT jbyteArray JNICALL Java_tr_com_talaos_mobil_Yerel_satGecmis(JNIEnv *e, jclass c) {
    u8 b[1200];
    (void)c;
    for (int i = 0; i < sat.nhist; i++) { b[2 * i] = sat.hist[i].from; b[2 * i + 1] = sat.hist[i].to; }
    return baytlar(e, b, sat.nhist * 2);
}
