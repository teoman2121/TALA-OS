/* Android konagi: masaustunun (masaustu/src/os.c) Linux'ta konak_wl.c'nin yaptigi isi Android yuzeyi uzerinde yapar.
 * Cizim bir ANativeWindow'a gider; dokunma, fare ve tuslar Java'dan olay olarak gelir. Linux pencereleri yoktur.
 * Dosya, saat, surec ve ucbirim isleri masaustuyle ortak posix.c'dedir. */
#include "konak.h"
#include <android/native_window_jni.h>
#include <jni.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

int k_cocuk_bitti(int *no, int *kod);
int posix_baslat(int no, const char *const *arg);
int posix_baslat_girdi(int no, const char *const *arg, const char *girdi);

static JavaVM *vm;
static jclass masa;
static jmethodID m_istek;
static pthread_mutex_t kilit = PTHREAD_MUTEX_INITIALIZER;  /* olay kuyrugu */
static pthread_cond_t uyandir;
static pthread_mutex_t yuzey_k = PTHREAD_MUTEX_INITIALIZER; /* pencere */
static ANativeWindow *pencere;
static int W = 1280, H = 720, calisiyor;
static unsigned *ekran;          /* masaustunun son goruntusu: BGRA */
static int kx0, ky0, kx1, ky1;   /* henuz gosterilmeyen kutu */

static void istek(const char *ne, const char *deger) { /* Java'dan is ister: tarayici ac, kapat, pano */
    JNIEnv *e;
    if (!vm || (*vm)->GetEnv(vm, (void **)&e, JNI_VERSION_1_6) != JNI_OK) return;
    jstring a = (*e)->NewStringUTF(e, ne);
    size_t n = strlen(deger);
    jbyteArray b = (*e)->NewByteArray(e, (jsize)n);
    if (a && b) {
        (*e)->SetByteArrayRegion(e, b, 0, (jsize)n, (const jbyte *)deger);
        (*e)->CallStaticVoidMethod(e, masa, m_istek, a, b);
    }
    if ((*e)->ExceptionCheck(e)) (*e)->ExceptionClear(e);
    if (a) (*e)->DeleteLocalRef(e, a);
    if (b) (*e)->DeleteLocalRef(e, b);
}

/* ---- olaylar ---- */
#define KUY 512
static KOlay kuyruk[KUY];
static int kb, ks;
static void ekle(KOlay o) {
    pthread_mutex_lock(&kilit);
    int son = (ks + KUY - 1) % KUY, yeni = (ks + 1) % KUY;
    if (o.tur == KO_FARE && kb != ks && kuyruk[son].tur == KO_FARE) kuyruk[son] = o; /* art arda hareket: yalnizca sonuncusu */
    else if (yeni != kb) { kuyruk[ks] = o; ks = yeni; }
    pthread_cond_signal(&uyandir);
    pthread_mutex_unlock(&kilit);
}
int k_olay(KOlay *o) {
    int no, kod, var;
    while (k_cocuk_bitti(&no, &kod)) ekle((KOlay){.tur = KO_BITTI, .id = no, .a = kod});
    pthread_mutex_lock(&kilit);
    if ((var = kb != ks)) { *o = kuyruk[kb]; kb = (kb + 1) % KUY; }
    pthread_mutex_unlock(&kilit);
    return var;
}
const char *k_metin(void) { return ""; }

/* ---- ekran ---- */
static void goster(void) {
    pthread_mutex_lock(&yuzey_k);
    if (pencere && kx1 > kx0 && ky1 > ky0) {
        ANativeWindow_Buffer b;
        ARect r = {kx0, ky0, kx1, ky1};
        if (!ANativeWindow_lock(pencere, &b, &r)) {
            int x1 = r.right < b.width ? r.right : b.width, y1 = r.bottom < b.height ? r.bottom : b.height;
            if (x1 > W) x1 = W;
            if (y1 > H) y1 = H;
            for (int y = r.top < 0 ? 0 : r.top; y < y1; y++) {
                const unsigned *s = ekran + (size_t)y * W;
                unsigned *d = (unsigned *)b.bits + (size_t)y * b.stride;
                for (int x = r.left < 0 ? 0 : r.left; x < x1; x++) { /* BGRA -> RGBA */
                    unsigned v = s[x];
                    d[x] = 0xFF000000u | (v & 0xFF00) | (v >> 16 & 0xFF) | (v & 0xFF) << 16;
                }
            }
            ANativeWindow_unlockAndPost(pencere);
            kx0 = W; ky0 = H; kx1 = ky1 = 0;
        }
    }
    pthread_mutex_unlock(&yuzey_k);
}
void k_yaz(const unsigned *px, int adim, int x, int y, int w, int h) {
    if (x < 0 || y < 0 || x + w > W || y + h > H) return;
    pthread_mutex_lock(&yuzey_k);
    for (int j = 0; j < h; j++) memcpy(ekran + (size_t)(y + j) * W + x, px + (size_t)j * adim, (size_t)w * 4);
    if (x < kx0) kx0 = x;
    if (y < ky0) ky0 = y;
    if (x + w > kx1) kx1 = x + w;
    if (y + h > ky1) ky1 = y + h;
    pthread_mutex_unlock(&yuzey_k);
}
int k_mod(int i, int *w, int *h) { *w = W; *h = H; return i == 0; }
int k_mod_simdiki(void) { return 0; }
int k_mod_sec(int i) { return i == 0; }

/* ---- zaman ---- */
k64 k_us(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (k64)t.tv_sec * 1000000 + (k64)t.tv_nsec / 1000;
}
void k_bekle(unsigned us) { goster(); usleep(us); }
void k_uyu(unsigned us) { /* bostayken saniyede ~30 uyanis yeter: girdi zaten hemen uyandirir */
    goster();
    pthread_mutex_lock(&yuzey_k);
    int gorunur = pencere != NULL;
    pthread_mutex_unlock(&yuzey_k);
    if (us < 33000) us = 33000;
    if (!gorunur) us = 500000;
    k64 s = k_us() + us;
    struct timespec t = {(time_t)(s / 1000000), (long)(s % 1000000) * 1000};
    pthread_mutex_lock(&kilit);
    if (kb == ks) pthread_cond_timedwait(&uyandir, &kilit, &t);
    pthread_mutex_unlock(&kilit);
}
void k_kare_bekle(k64 t0) {
    goster();
    k64 g = k_us() - t0;
    if (g < 16667) usleep((unsigned)(16667 - g));
}
void k_guc(int ne) { istek("guc", ne == 2 ? "kapat" : "yeniden"); for (;;) usleep(1000000); }

/* ---- uygulama baslatma: masaustunun yardimci programlari Android'de yok; tarayici telefonunkidir ---- */
int k_baslat(int no, const char *const *arg) {
    if (!strcmp(arg[0], "tala-tarayici")) { istek("tarayici", arg[1] ? arg[1] : ""); return 1; }
    if (!strcmp(arg[0], "sudo") || !strncmp(arg[0], "tala-", 5) || !strcmp(arg[0], "wpctl")) return 0;
    return posix_baslat(no, arg);
}
int k_baslat_girdi(int no, const char *const *arg, const char *girdi) { (void)no; (void)arg; (void)girdi; return 0; }

/* ---- Linux pencereleri yok ---- */
int k_pencere(int id, KPencere *o) { (void)id; (void)o; return 0; }
int k_ciz(int id, unsigned *m, int w, int h, int y0, int tam, int k[4]) { (void)id; (void)m; (void)w; (void)h; (void)y0; (void)tam; (void)k; return 0; }
void k_katman_ciz(int id, unsigned *px, int a, const int k[4], int x, int y) { (void)id; (void)px; (void)a; (void)k; (void)x; (void)y; }
int k_katman_var(int id, int x, int y) { (void)id; (void)x; (void)y; return 0; }
void k_boyut(int id, int w, int h) { (void)id; (void)w; (void)h; }
void k_konum(int id, int x, int y) { (void)id; (void)x; (void)y; }
void k_durum(int id, int b) { (void)id; (void)b; }
void k_kapat(int id) { (void)id; }
void k_zorla(int id) { (void)id; }
void k_unut(int id) { (void)id; }
void k_alan_bildir(int x, int y, int w, int h) { (void)x; (void)y; (void)w; (void)h; }
void k_klavye(int id) { (void)id; }
void k_duzen(int d) { (void)d; }
void k_tekrar(int hiz, int ms) { (void)hiz; (void)ms; }
void k_ustunde(int id, int x, int y) { (void)id; (void)x; (void)y; }
void k_dugme(int b, int bas) { (void)b; (void)bas; }
void k_teker(const KOlay *o, int ters) { (void)o; (void)ters; }
void k_kisayol(int id, int t, int m) { (void)id; (void)t; (void)m; }
void k_menuleri_kapat(void) {}
int k_surukleniyor(void) { return 0; }
int k_uyanik(void) { return 0; }
const unsigned *k_imlec(int *w, int *h, int *hx, int *hy, int *t) { *w = *h = *hx = *hy = *t = 0; return NULL; }
void k_tema(int koyu, unsigned v) { (void)koyu; (void)v; }

static char pano[32768];
void k_pano_yaz(const char *s) { snprintf(pano, sizeof pano, "%s", s); istek("pano", pano); }
const char *k_pano_oku(void) { return pano; }

/* ================= Java ================= */
static void *dongu(void *v) {
    JNIEnv *e;
    (void)v;
    (*vm)->AttachCurrentThread(vm, &e, NULL);
    tala_basla();
    istek("guc", "kapat"); /* buraya yalnizca acilis basarisiz olursa gelinir */
    (*vm)->DetachCurrentThread(vm);
    return NULL;
}
JNIEXPORT void JNICALL Java_tr_com_talaos_mobil_Masa_basla(JNIEnv *e, jclass c, jstring kok, jstring sys, jint w, jint h) {
    (void)c;
    if (calisiyor) return;
    calisiyor = 1;
    const char *k = (*e)->GetStringUTFChars(e, kok, NULL), *s = (*e)->GetStringUTFChars(e, sys, NULL);
    setenv("TALA_KOK", k, 1);
    setenv("HOME", k, 1);
    setenv("TALA_SYS", s, 1);
    (*e)->ReleaseStringUTFChars(e, kok, k);
    (*e)->ReleaseStringUTFChars(e, sys, s);
    W = kx0 = w;
    H = ky0 = h;
    ekran = calloc((size_t)w * h, 4);
    pthread_condattr_t ca;
    pthread_condattr_init(&ca);
    pthread_condattr_setclock(&ca, CLOCK_MONOTONIC);
    pthread_cond_init(&uyandir, &ca);
    pthread_attr_t a;
    pthread_attr_init(&a);
    pthread_attr_setstacksize(&a, 8 << 20);
    pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED);
    pthread_t t;
    pthread_create(&t, &a, dongu, NULL);
}
JNIEXPORT void JNICALL Java_tr_com_talaos_mobil_Masa_yuzey(JNIEnv *e, jclass c, jobject s) {
    (void)c;
    ANativeWindow *y = s ? ANativeWindow_fromSurface(e, s) : NULL;
    pthread_mutex_lock(&yuzey_k);
    if (pencere) ANativeWindow_release(pencere);
    pencere = y;
    if (y) {
        ANativeWindow_setBuffersGeometry(y, W, H, WINDOW_FORMAT_RGBX_8888);
        kx0 = ky0 = 0; kx1 = W; ky1 = H; /* yeni yuzey: hepsi cizilsin */
    }
    pthread_mutex_unlock(&yuzey_k);
    if (calisiyor) ekle((KOlay){.tur = KO_YOK});
}
JNIEXPORT void JNICALL Java_tr_com_talaos_mobil_Masa_olay(JNIEnv *e, jclass c, jint tur, jint a, jint b, jint cc, jint d, jdouble x, jdouble y) {
    (void)e; (void)c;
    if (calisiyor) ekle((KOlay){.tur = tur, .a = a, .b = b, .c = cc, .d = d, .x = x, .y = y});
}
int masa_kaydet(JavaVM *v) {
    JNIEnv *e;
    vm = v;
    if ((*v)->GetEnv(v, (void **)&e, JNI_VERSION_1_6) != JNI_OK) return 0;
    jclass c = (*e)->FindClass(e, "tr/com/talaos/mobil/Masa");
    if (!c) return 0;
    masa = (*e)->NewGlobalRef(e, c);
    m_istek = (*e)->GetStaticMethodID(e, c, "istek", "(Ljava/lang/String;[B)V");
    return m_istek != NULL;
}
