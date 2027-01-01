/* Konagin isletim sistemi kismi: dosyalar, saat, surecler, sistem bilgisi (Linux; denemeler icin macOS'ta da derlenir) */
#define _GNU_SOURCE
#include "konak.h"
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <ifaddrs.h>
#include <limits.h>
#include <net/if.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <pthread.h>
#include <sched.h>
#include <signal.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/utsname.h>
#include <sys/wait.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>
#ifdef __APPLE__
#include <sys/sysctl.h>
#define st_mtim st_mtimespec
#endif

void *k_ayir(k64 n) { return malloc(n ? (size_t)n : 1); }
void k_birak(void *p) { free(p); }

static void zaman(time_t t, int v[6]) {
    struct tm g;
    gmtime_r(&t, &g);
    v[0] = g.tm_year + 1900; v[1] = g.tm_mon + 1; v[2] = g.tm_mday; v[3] = g.tm_hour; v[4] = g.tm_min; v[5] = g.tm_sec;
}
void k_saat(int v[6]) { zaman(time(NULL), v); }

/* ================= dosyalar ================= */
const char *k_kok(void) {
    static const char *p;
    if (!p && !(p = getenv("TALA_KOK")) && !(p = getenv("HOME"))) p = "/tmp";
    return p;
}
const char *k_sys(void) {
    const char *p = getenv("TALA_SYS");
    return p ? p : "/usr/share/tala";
}
static void bilgi(const struct stat *s, const char *ad, KDosya *d) {
    snprintf(d->ad, sizeof d->ad, "%s", ad);
    d->dizin = S_ISDIR(s->st_mode);
    d->boy = d->dizin ? 0 : (k64)s->st_size;
    zaman(s->st_mtim.tv_sec, d->zaman);
}
int k_dosya(const char *yol, KDosya *d) {
    struct stat s;
    if (stat(yol, &s)) return 0;
    const char *ad = strrchr(yol, '/');
    bilgi(&s, ad ? ad + 1 : yol, d);
    return 1;
}
long long k_oku(const char *yol, void *buf, k64 cap) {
    int f = open(yol, O_RDONLY | O_CLOEXEC);
    if (f < 0) return -1;
    k64 n = 0;
    while (n < cap) {
        ssize_t r = read(f, (char *)buf + n, cap - n > 1 << 30 ? 1 << 30 : (size_t)(cap - n));
        if (r < 0 && errno == EINTR) continue;
        if (r < 0) { close(f); return -1; }
        if (!r) break;
        n += (k64)r;
    }
    close(f);
    return (long long)n;
}
long long k_oku_son(const char *yol, void *buf, k64 cap) {
    int f = open(yol, O_RDONLY | O_CLOEXEC);
    if (f < 0) return -1;
    off_t n = lseek(f, 0, SEEK_END);
    ssize_t r = pread(f, buf, (size_t)cap, n > (off_t)cap ? n - (off_t)cap : 0);
    close(f);
    return r;
}
long long k_oku_yer(const char *yol, void *buf, k64 cap, k64 yer) {
    int f = open(yol, O_RDONLY | O_CLOEXEC);
    if (f < 0) return -1;
    ssize_t r = pread(f, buf, (size_t)cap, (off_t)yer);
    close(f);
    return r;
}
static int hepsini_yaz(int f, const char *p, k64 n) {
    while (n) {
        ssize_t r = write(f, p, n > 1 << 30 ? 1 << 30 : (size_t)n);
        if (r < 0 && errno == EINTR) continue;
        if (r <= 0) return 0;
        p += r;
        n -= (k64)r;
    }
    return 1;
}
/* once yanina yazilir, sonra yer degistirir: elektrik kesilse de eski dosya bozulmaz */
int k_kaydet(const char *yol, const void *veri, k64 n) {
    char g[PATH_MAX];
    if (snprintf(g, sizeof g, "%s.tala-yeni", yol) >= (int)sizeof g) return 0;
    int f = open(g, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
    if (f < 0) return 0;
    int ok = hepsini_yaz(f, veri, n);
    ok &= !close(f);
    if (ok && !rename(g, yol)) return 1;
    unlink(g);
    return 0;
}
static int kopya_dosya(const char *a, const char *b, mode_t kip) {
    int x = open(a, O_RDONLY | O_CLOEXEC), y = x < 0 ? -1 : open(b, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, kip & 0777);
    char *t = y < 0 ? NULL : malloc(1 << 20);
    int ok = t != NULL;
    for (ssize_t n; ok && (n = read(x, t, 1 << 20)) != 0;) ok = n > 0 && hepsini_yaz(y, t, (k64)n);
    free(t);
    if (y >= 0) ok &= !close(y);
    if (x >= 0) close(x);
    return ok;
}
int k_kopya(const char *a, const char *b) {
    struct stat s;
    if (stat(a, &s)) return 0;
    if (!S_ISDIR(s.st_mode)) return kopya_dosya(a, b, s.st_mode);
    if (mkdir(b, 0755) && errno != EEXIST) return 0;
    DIR *d = opendir(a);
    int ok = d != NULL;
    for (struct dirent *e; d && (e = readdir(d));) {
        char x[PATH_MAX], y[PATH_MAX];
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
        if (snprintf(x, sizeof x, "%s/%s", a, e->d_name) >= (int)sizeof x || snprintf(y, sizeof y, "%s/%s", b, e->d_name) >= (int)sizeof y) ok = 0;
        else ok &= k_kopya(x, y);
    }
    if (d) closedir(d);
    return ok;
}
int k_tasi(const char *a, const char *b) {
    struct stat s;
    return lstat(b, &s) && !rename(a, b); /* var olanin ustune yazmaz */
}
/* klasorse icindekilerle; kullanicinin ana klasoru ve sistem klasorleri asla */
int k_sil(const char *yol) {
    struct stat s;
    size_t kok = strlen(k_kok());
    if (strncmp(yol, k_kok(), kok) || yol[kok] != '/' || !yol[kok + 1] || strstr(yol, "/..")) return 0;
    if (lstat(yol, &s)) return 0;
    if (S_ISDIR(s.st_mode)) {
        DIR *d = opendir(yol);
        for (struct dirent *e; d && (e = readdir(d));) {
            char x[PATH_MAX];
            if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
            if (snprintf(x, sizeof x, "%s/%s", yol, e->d_name) < (int)sizeof x) k_sil(x);
        }
        if (d) closedir(d);
        return !rmdir(yol);
    }
    return !unlink(yol);
}
int k_klasor(const char *yol) { return !mkdir(yol, 0755) || errno == EEXIST; }
typedef struct { DIR *d; char yol[PATH_MAX]; } Liste;
void *k_liste(const char *yol) {
    DIR *d = opendir(yol);
    Liste *l = d ? malloc(sizeof *l) : NULL;
    if (!l) { if (d) closedir(d); return NULL; }
    l->d = d;
    snprintf(l->yol, sizeof l->yol, "%s", yol);
    return l;
}
int k_sonraki(void *v, KDosya *out) {
    Liste *l = v;
    for (struct dirent *e; (e = readdir(l->d));) {
        struct stat s;
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..") || fstatat(dirfd(l->d), e->d_name, &s, 0)) continue;
        bilgi(&s, e->d_name, out);
        return 1;
    }
    closedir(l->d);
    free(l);
    return 0;
}
void k_alan(const char *yol, k64 *toplam, k64 *bos) {
    struct statvfs s;
    if (statvfs(yol, &s)) return;
    *toplam = (k64)s.f_blocks * s.f_frsize;
    *bos = (k64)s.f_bavail * s.f_frsize;
}

/* ================= sistem bilgisi ================= */
static int satir_oku(const char *yol, char *out, int cap) {
    long long n = k_oku(yol, out, (k64)cap - 1);
    if (n < 0) n = 0;
    out[n] = 0;
    out[strcspn(out, "\n")] = 0;
    return n > 0;
}
#ifndef __APPLE__
/* "anahtar : deger" satirlarindan deger */
static int alan_oku(const char *yol, const char *anahtar, char *out, int cap) {
    FILE *f = fopen(yol, "re");
    char s[512];
    int ok = 0;
    size_t n = strlen(anahtar);
    while (f && !ok && fgets(s, sizeof s, f)) {
        if (strncasecmp(s, anahtar, n)) continue;
        char *p = s + n;
        while (*p == ' ' || *p == '\t') p++;
        if (*p != ':') continue;
        for (p++; *p == ' ' || *p == '\t';) p++;
        p[strcspn(p, "\n")] = 0;
        snprintf(out, (size_t)cap, "%s", p);
        ok = 1;
    }
    if (f) fclose(f);
    return ok;
}
#endif
int k_bellek_mb(void) {
#ifdef __APPLE__
    long long v = 0;
    size_t n = sizeof v;
    sysctlbyname("hw.memsize", &v, &n, NULL, 0);
    return (int)(v >> 20);
#else
    char s[64];
    return alan_oku("/proc/meminfo", "MemTotal", s, 64) ? (int)(atoll(s) / 1024) : 0;
#endif
}
int k_bos_mb(void) {
#ifdef __APPLE__
    return k_bellek_mb() / 2;
#else
    char s[64];
    return alan_oku("/proc/meminfo", "MemAvailable", s, 64) ? (int)(atoll(s) / 1024) : 0;
#endif
}
void k_islemci(char *out, int cap) {
#ifdef __APPLE__
    size_t n = (size_t)cap;
    if (sysctlbyname("machdep.cpu.brand_string", out, &n, NULL, 0)) snprintf(out, (size_t)cap, "Mac");
#else
    static const struct { int uretici, parca; const char *ad; } arm[] = {
        {0x41, 0xD03, "Cortex-A53"}, {0x41, 0xD04, "Cortex-A35"}, {0x41, 0xD05, "Cortex-A55"}, {0x41, 0xD07, "Cortex-A57"},
        {0x41, 0xD08, "Cortex-A72"}, {0x41, 0xD09, "Cortex-A73"}, {0x41, 0xD0A, "Cortex-A75"}, {0x41, 0xD0B, "Cortex-A76"},
        {0x41, 0xD0C, "Neoverse N1"}, {0x41, 0xD40, "Neoverse V1"}, {0x41, 0xD49, "Neoverse N2"}, {0x41, 0xD4F, "Neoverse V2"},
        {0x41, 0xC07, "Cortex-A7"}, {0x41, 0xC09, "Cortex-A9"}, {0x41, 0xC0F, "Cortex-A15"}};
    char u[64], p[64];
    if (alan_oku("/proc/cpuinfo", "CPU implementer", u, 64)) {
        int ur = (int)strtol(u, NULL, 0), pa = alan_oku("/proc/cpuinfo", "CPU part", p, 64) ? (int)strtol(p, NULL, 0) : 0;
        if (ur == 0x61) { snprintf(out, (size_t)cap, "Apple Silicon (sanal)"); return; }
        for (size_t i = 0; i < sizeof arm / sizeof *arm; i++)
            if (arm[i].uretici == ur && arm[i].parca == pa) { snprintf(out, (size_t)cap, "ARM %s", arm[i].ad); return; }
        snprintf(out, (size_t)cap, "ARM işlemci");
        return;
    }
    if (alan_oku("/proc/cpuinfo", "model name", out, cap) || alan_oku("/proc/cpuinfo", "cpu model", out, cap) ||
        alan_oku("/proc/cpuinfo", "uarch", out, cap)) return;
    struct utsname n;
    uname(&n);
    snprintf(out, (size_t)cap, "%s işlemci", strncmp(n.machine, "riscv", 5) ? n.machine : "RISC-V");
#endif
}
void k_cekirdek(char *out, int cap) {
    struct utsname n;
    uname(&n);
    snprintf(out, (size_t)cap, "%s %s", n.sysname, n.release);
}
int k_usb(int i, char *out, int cap) {
    DIR *d = opendir("/sys/bus/usb/devices");
    int k = 0, ok = 0;
    for (struct dirent *e; d && !ok && (e = readdir(d));) {
        char y[PATH_MAX], v[16], p[16], ur[64] = "", ad[64] = "";
        snprintf(y, sizeof y, "/sys/bus/usb/devices/%s/idVendor", e->d_name);
        if (e->d_name[0] == '.' || !satir_oku(y, v, 16) || k++ != i) continue;
        snprintf(y, sizeof y, "/sys/bus/usb/devices/%s/idProduct", e->d_name);
        satir_oku(y, p, 16);
        snprintf(y, sizeof y, "/sys/bus/usb/devices/%s/manufacturer", e->d_name);
        satir_oku(y, ur, 64);
        snprintf(y, sizeof y, "/sys/bus/usb/devices/%s/product", e->d_name);
        satir_oku(y, ad, 64);
        snprintf(out, (size_t)cap, "%s:%s   %s %s", v, p, ur, ad);
        ok = 1;
    }
    if (d) closedir(d);
    return ok;
}
int k_ses_karti(char *out, int cap) { /* " 0 [PCH            ]: HDA-Intel - HDA Intel PCH" */
    FILE *f = fopen("/proc/asound/cards", "re");
    char s[256];
    int ok = 0;
    if (f && fgets(s, sizeof s, f)) {
        char *p = strstr(s, " - ");
        if (p) { p[strcspn(p, "\n")] = 0; snprintf(out, (size_t)cap, "%s", p + 3); ok = 1; }
    }
    if (f) fclose(f);
    return ok;
}
int k_saklama(void) {
    char s[16];
    if (getenv("TALA_GECICI")) return 0; /* deneme konagi */
    return !satir_oku("/run/tala/saklama", s, 16) || !strcmp(s, "disk");
}
int k_ag(KAg *out, int max) {
    struct ifaddrs *l, *a;
    int n = 0;
    if (getifaddrs(&l)) return 0;
    for (a = l; a; a = a->ifa_next) {
        if (a->ifa_flags & IFF_LOOPBACK) continue;
        int k = 0;
        while (k < n && strcmp(out[k].ad, a->ifa_name)) k++;
        if (k == max) continue;
        if (k == n) {
            char y[PATH_MAX], s[8];
            struct stat st;
            memset(&out[n++], 0, sizeof *out);
            snprintf(out[k].ad, sizeof out[k].ad, "%s", a->ifa_name);
            snprintf(y, sizeof y, "/sys/class/net/%s/address", a->ifa_name);
            satir_oku(y, out[k].mac, sizeof out[k].mac);
            snprintf(y, sizeof y, "/sys/class/net/%s/carrier", a->ifa_name);
            out[k].kablo = satir_oku(y, s, 8) && s[0] == '1';
            snprintf(y, sizeof y, "/sys/class/net/%s/wireless", a->ifa_name);
            out[k].kablosuz = !stat(y, &st);
        }
        if (a->ifa_addr && a->ifa_addr->sa_family == AF_INET)
            inet_ntop(AF_INET, &((struct sockaddr_in *)a->ifa_addr)->sin_addr, out[k].ip, sizeof out[k].ip);
    }
    freeifaddrs(l);
    return n;
}

/* ================= cekirdekler ================= */
static struct { pthread_mutex_t m; pthread_cond_t basla; void (*is)(int); atomic_int kalan; atomic_uint tur; int n, kurulu; } havuz = {
    .m = PTHREAD_MUTEX_INITIALIZER, .basla = PTHREAD_COND_INITIALIZER};
int k_cekirdek_sayisi(void) {
    static int n;
    if (!n) {
        const char *e = getenv("TALA_CEKIRDEK");
        long c = e ? atol(e) : sysconf(_SC_NPROCESSORS_ONLN);
        n = c < 1 ? 1 : c > 6 ? 6 : (int)c;
    }
    return n;
}
static void *isci(void *v) {
    int ben = (int)(intptr_t)v;
    unsigned gorulen = 0;
    for (;;) {
        /* kisa sure donerek bekler (art arda kareler), sonra uyur */
        for (int i = 0; i < 2000 && atomic_load_explicit(&havuz.tur, memory_order_acquire) == gorulen; i++) __asm__ volatile("" : : : "memory");
        if (atomic_load_explicit(&havuz.tur, memory_order_acquire) == gorulen) {
            pthread_mutex_lock(&havuz.m);
            while (atomic_load(&havuz.tur) == gorulen) pthread_cond_wait(&havuz.basla, &havuz.m);
            pthread_mutex_unlock(&havuz.m);
        }
        gorulen = atomic_load(&havuz.tur);
        if (ben < havuz.n) havuz.is(ben);
        atomic_fetch_sub_explicit(&havuz.kalan, 1, memory_order_release);
    }
    return NULL;
}
void k_paralel(void (*is)(int), int n) {
    if (!havuz.kurulu) {
        sigset_t hepsi, eski;
        sigfillset(&hepsi);
        pthread_sigmask(SIG_SETMASK, &hepsi, &eski); /* sinyaller ana dongude kalsin */
        for (int i = 1; i < k_cekirdek_sayisi(); i++) {
            pthread_t t;
            if (pthread_create(&t, NULL, isci, (void *)(intptr_t)i)) break;
            pthread_detach(t);
            havuz.kurulu = i;
        }
        pthread_sigmask(SIG_SETMASK, &eski, NULL);
        if (!havuz.kurulu) havuz.kurulu = -1;
    }
    if (havuz.kurulu < n - 1) { for (int i = 0; i < n; i++) is(i); return; }
    havuz.is = is;
    havuz.n = n;
    atomic_store(&havuz.kalan, havuz.kurulu);
    pthread_mutex_lock(&havuz.m);
    atomic_fetch_add(&havuz.tur, 1);
    pthread_cond_broadcast(&havuz.basla);
    pthread_mutex_unlock(&havuz.m);
    is(0);
    while (atomic_load_explicit(&havuz.kalan, memory_order_acquire) > 0) sched_yield();
}

/* ================= surecler ================= */
static struct { int no; pid_t pid; } cocuk[64], gecmis[64]; /* gecmis: bitse de alt surecleri surebilir */
static int ncocuk, ngecmis;
void k_dil(const char *kod) {
    static const char *const Y[] = {"tr_TR", "en_US", "de_DE", "fr_FR", "es_ES", "it_IT", "pt_BR", "nl_NL", "pl_PL", "ru_RU", "uk_UA",
        "el_GR", "ar_SA", "fa_IR", "hi_IN", "zh_CN", "ja_JP", "ko_KR", "id_ID", "vi_VN", "az_AZ"};
    for (size_t i = 0; i < sizeof Y / sizeof *Y; i++)
        if (!strncmp(Y[i], kod, 2)) {
            char s[24];
            snprintf(s, sizeof s, "%s%s", Y[i], i == 13 || i == 14 || i == 19 || i == 20 ? "" : ".UTF-8"); /* glibc'de bu dillerin adi kisa */
            setenv("LANG", s, 1);
        }
}
static int girdi_ucu = -1;
int k_baslat_girdi(int no, const char *const *arg, const char *girdi) {
    int b[2], ok;
    if (pipe(b)) return 0;
    fcntl(b[1], F_SETFD, FD_CLOEXEC);
    size_t n = strlen(girdi);
    ssize_t y = write(b[1], girdi, n); /* borunun arabelleginden kucuk: beklemez */
    close(b[1]);
    girdi_ucu = b[0];
    ok = y == (ssize_t)n && k_baslat(no, arg);
    girdi_ucu = -1;
    close(b[0]);
    return ok;
}
int k_baslat(int no, const char *const *arg) {
    char s[24];
    if (ncocuk == 64) return 0;
    snprintf(s, sizeof s, "%d", no);
    pid_t p = fork();
    if (p < 0) return 0;
    if (!p) {
        sigset_t bos;
        sigemptyset(&bos);
        sigprocmask(SIG_SETMASK, &bos, NULL);
        signal(SIGPIPE, SIG_DFL);
        setsid();
        setenv("TALA_UYG", s, 1); /* pencerenin hangi uygulamadan geldigi bundan anlasilir */
        if (girdi_ucu >= 0) { dup2(girdi_ucu, 0); close(girdi_ucu); }
        if (chdir(k_kok())) _exit(127);
        execvp(arg[0], (char *const *)arg);
        _exit(127);
    }
    cocuk[ncocuk].no = no;
    cocuk[ncocuk++].pid = p;
    gecmis[ngecmis % 64].no = no;
    gecmis[ngecmis++ % 64].pid = p;
    return 1;
}
int k_calisiyor(int no) {
    for (int i = 0; i < ncocuk; i++)
        if (cocuk[i].no == no) return 1;
    return 0;
}
void k_bitir(int no) {
    for (int i = 0; i < ncocuk; i++)
        if (cocuk[i].no == no) kill(-cocuk[i].pid, SIGTERM);
}
/* biten cocuklar: konagin olay kuyrugu icin; 0: yok */
int k_cocuk_bitti(int *no, int *kod) {
    for (int i = 0; i < ncocuk; i++) {
        int st;
        if (waitpid(cocuk[i].pid, &st, WNOHANG) != cocuk[i].pid) continue;
        *no = cocuk[i].no;
        *kod = WIFEXITED(st) ? WEXITSTATUS(st) : 128 + WTERMSIG(st);
        cocuk[i] = cocuk[--ncocuk];
        return 1;
    }
    return 0;
}
static struct { int no, fd; } uc_[32];
static int uc_bul(int no) {
    for (int i = 0; i < 32; i++) if (uc_[i].fd && uc_[i].no == no) return i;
    return -1;
}
void k_uc_kapat(int no) {
    int i = uc_bul(no);
    if (i < 0) return;
    close(uc_[i].fd); /* cekirdek uctaki programlara SIGHUP gonderir */
    uc_[i].fd = 0;
    for (int k = 0; k < ncocuk; k++) if (cocuk[k].no == no) kill(-cocuk[k].pid, SIGHUP);
}
int k_uc_ac(int no, const char *dizin, const char *komut, int sut, int sat) {
    struct winsize b = {.ws_row = (unsigned short)sat, .ws_col = (unsigned short)sut};
    char ad[128], s[24];
    int yer = 0, f;
    k_uc_kapat(no);
    while (yer < 32 && uc_[yer].fd) yer++;
    if (yer == 32 || ncocuk == 64 || (f = posix_openpt(O_RDWR | O_NOCTTY)) < 0) return 0;
    if (grantpt(f) || unlockpt(f) || !ptsname(f)) { close(f); return 0; }
    snprintf(ad, sizeof ad, "%s", ptsname(f));
    fcntl(f, F_SETFD, FD_CLOEXEC);
    fcntl(f, F_SETFL, O_NONBLOCK);
    snprintf(s, sizeof s, "%d", no);
    pid_t p = fork();
    if (p < 0) { close(f); return 0; }
    if (!p) {
        sigset_t bos;
        sigemptyset(&bos);
        sigprocmask(SIG_SETMASK, &bos, NULL);
        signal(SIGPIPE, SIG_DFL);
        setsid();
        int u = open(ad, O_RDWR);
        if (u < 0) _exit(127);
        ioctl(u, TIOCSCTTY, 0);
        ioctl(u, TIOCSWINSZ, &b);
        for (int i = 0; i < 3; i++) dup2(u, i);
        if (u > 2) close(u);
        setenv("TALA_UYG", s, 1);
        setenv("TERM", "xterm-256color", 1);
        setenv("COLORTERM", "truecolor", 1);
        unsetenv("COLUMNS");
        unsetenv("LINES");
        if (chdir(dizin) && chdir(k_kok())) _exit(127);
        execl("/bin/bash", "bash", "-c", komut, (char *)NULL);
        execl("/bin/sh", "sh", "-c", komut, (char *)NULL);
        _exit(127);
    }
    uc_[yer].no = no;
    uc_[yer].fd = f;
    cocuk[ncocuk].no = no;
    cocuk[ncocuk++].pid = p;
    gecmis[ngecmis % 64].no = no;
    gecmis[ngecmis++ % 64].pid = p;
    return 1;
}
int k_uc_oku(int no, void *b, int n) {
    int i = uc_bul(no);
    if (i < 0) return -1;
    ssize_t k = read(uc_[i].fd, b, (size_t)n);
    if (k > 0) return (int)k;
    return k < 0 && (errno == EAGAIN || errno == EINTR) ? 0 : -1;
}
void k_uc_yaz(int no, const void *b, int n) {
    int i = uc_bul(no);
    for (const char *p = b; i >= 0 && n > 0;) {
        ssize_t k = write(uc_[i].fd, p, (size_t)n);
        if (k > 0) { p += k; n -= (int)k; }
        else if (k < 0 && errno == EAGAIN) usleep(1000); /* uzun yapistirma: program okudukca */
        else if (k < 0 && errno != EINTR) return;
    }
}
void k_uc_boyut(int no, int sut, int sat) {
    struct winsize b = {.ws_row = (unsigned short)sat, .ws_col = (unsigned short)sut};
    int i = uc_bul(no);
    if (i >= 0) ioctl(uc_[i].fd, TIOCSWINSZ, &b);
}

int k_sonlandir(int pid, int zorla) {
    if (pid <= 1 || pid == getpid()) return 1;
    if (!kill(pid, zorla ? SIGKILL : SIGTERM)) return 0;
    return errno == EPERM ? 1 : 2;
}
#ifndef __APPLE__
int k_surecler(KSurec *out, int max) {
    static struct { int pid, uyg; k64 dogum; } bilinen[1024]; /* hangi uygulamaya ait oldugu bir kez bulunur */
    static long vurus, sayfa;
    DIR *d = opendir("/proc");
    int n = 0;
    if (!vurus) { vurus = sysconf(_SC_CLK_TCK); sayfa = sysconf(_SC_PAGESIZE); }
    for (struct dirent *e; d && n < max && (e = readdir(d));) {
        char y[64], b[1024];
        struct stat st;
        unsigned long ut, stm, dogum;
        int pid = atoi(e->d_name), ust, grup, serit;
        long long k;
        if (pid <= 0) continue;
        snprintf(y, sizeof y, "/proc/%d/stat", pid);
        if ((k = k_oku(y, b, sizeof b - 1)) <= 0 || stat(y, &st)) continue;
        b[k] = 0;
        char *ad = strchr(b, '('), *son = strrchr(b, ')'), durum;
        if (!ad || !son || sscanf(son + 1, " %c %d %d %*d %*d %*d %*u %*u %*u %*u %*u %lu %lu %*d %*d %*d %*d %d %*d %lu",
                                  &durum, &ust, &grup, &ut, &stm, &serit, &dogum) != 7) continue;
        if (ust == 2 || pid == 2) continue; /* cekirdek is parcaciklari */
        KSurec *s = &out[n++];
        memset(s, 0, sizeof *s);
        s->pid = pid; s->ust = ust; s->sahip = (int)st.st_uid; s->serit = serit; s->durum = durum;
        s->cpu = ((k64)ut + stm) * 1000000 / (k64)vurus;
        snprintf(s->ad, sizeof s->ad, "%.*s", (int)(son - ad - 1), ad + 1);
        if (son - ad - 1 == 15) { /* cekirdek adi 15 harfte keser: tamami komut satirinda */
            snprintf(y, sizeof y, "/proc/%d/cmdline", pid);
            if ((k = k_oku(y, b, sizeof b - 1)) > 0) {
                b[k] = 0;
                char *t = strrchr(b, '/');
                t = t ? t + 1 : b;
                if (!strncmp(t, s->ad, 15)) snprintf(s->ad, sizeof s->ad, "%s", t);
            }
        }
        snprintf(y, sizeof y, "/proc/%d/statm", pid);
        long long rss = 0, ort = 0;
        if ((k = k_oku(y, b, sizeof b - 1)) > 0) { b[k] = 0; if (sscanf(b, "%*d %lld %lld", &rss, &ort) != 2) rss = ort = 0; }
        s->bellek = (k64)(rss > ort ? rss - ort : 0) * (k64)sayfa;
        int i = pid & 1023;
        if (bilinen[i].pid != pid || bilinen[i].dogum != dogum) {
            bilinen[i].pid = pid;
            bilinen[i].dogum = dogum;
            bilinen[i].uyg = st.st_uid == getuid() ? k_surec_uyg(pid) : -1;
        }
        s->uyg = bilinen[i].uyg;
    }
    if (d) closedir(d);
    return n;
}
void k_olc(KOlcum *o) {
    char s[512], ad[64];
    memset(o, 0, sizeof *o);
    long vurus = sysconf(_SC_CLK_TCK);
    FILE *f = fopen("/proc/stat", "re");
    while (f && fgets(s, sizeof s, f) && !strncmp(s, "cpu", 3)) {
        unsigned long long v[8] = {0}, top = 0;
        char *p = s + 3;
        int no = *p == ' ' ? -1 : (int)strtol(p, &p, 10);
        sscanf(p, "%llu %llu %llu %llu %llu %llu %llu %llu", v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6, v + 7);
        for (int i = 0; i < 8; i++) top += v[i];
        k64 t = top * 1000000 / (k64)vurus, b = (v[3] + v[4]) * 1000000 / (k64)vurus;
        if (no < 0) { o->top = t; o->bos = b; o->sistem = (v[2] + v[5] + v[6]) * 1000000 / (k64)vurus; }
        else if (no < 64) { o->cek[no][0] = t; o->cek[no][1] = b; if (no >= o->ncek) o->ncek = no + 1; }
    }
    if (f) fclose(f);
    static const char *const AD[] = {"MemTotal", "MemAvailable", "Cached", "SwapTotal", "SwapFree"};
    k64 m[5] = {0};
    if ((f = fopen("/proc/meminfo", "re"))) {
        while (fgets(s, sizeof s, f))
            for (int i = 0; i < 5; i++) {
                size_t u = strlen(AD[i]);
                if (!strncmp(s, AD[i], u) && s[u] == ':') m[i] = strtoull(s + u + 1, NULL, 10) * 1024;
            }
        fclose(f);
    }
    o->bel_top = m[0]; o->bel_bos = m[1]; o->bel_onbellek = m[2]; o->takas_top = m[3]; o->takas_dolu = m[3] - m[4];
    if ((f = fopen("/proc/diskstats", "re"))) { /* yalnizca disklerin kendisi: bolumler ve sanal aygitlar ayrica sayilmaz */
        unsigned long long oku, yaz;
        struct stat st;
        while (fgets(s, sizeof s, f)) {
            if (sscanf(s, "%*d %*d %63s %*u %*u %llu %*u %*u %*u %llu", ad, &oku, &yaz) != 3) continue;
            if (!strncmp(ad, "loop", 4) || !strncmp(ad, "zram", 4) || !strncmp(ad, "ram", 3) || !strncmp(ad, "dm-", 3)) continue;
            snprintf(s, sizeof s, "/sys/block/%s", ad);
            if (stat(s, &st)) continue;
            o->disk_oku += oku * 512;
            o->disk_yaz += yaz * 512;
        }
        fclose(f);
    }
    if ((f = fopen("/proc/net/dev", "re"))) {
        while (fgets(s, sizeof s, f)) {
            unsigned long long al, ver;
            char *p = strchr(s, ':');
            if (!p || strstr(s, " lo:") || sscanf(p + 1, "%llu %*u %*u %*u %*u %*u %*u %*u %llu", &al, &ver) != 2) continue;
            o->ag_al += al;
            o->ag_ver += ver;
        }
        fclose(f);
    }
#ifdef __ANDROID__
    o->yuk = 0; /* uygulamalara kapali */
#else
    if (getloadavg(&o->yuk, 1) != 1) o->yuk = 0;
#endif
}
#endif
/* surecin hangi k_baslat cagrisindan geldigi: cevre degiskeni alt sureclere de gecer; kendini gizleyen
 * uygulamalarda (ornegin parola kasalari) oturum numarasina ve ust sureclere bakilir */
int k_surec_uyg(int pid) {
    static char b[1 << 16];
    char y[64];
    snprintf(y, sizeof y, "/proc/%d/environ", pid);
    long long n = k_oku(y, b, sizeof b - 1);
    if (n < 0) n = 0;
    b[n] = 0;
    for (char *p = b; p < b + n; p += strlen(p) + 1)
        if (!strncmp(p, "TALA_UYG=", 9)) return atoi(p + 9);
    for (int adim = 0; pid > 1 && adim < 12; adim++) {
        int ust = 0, grup = 0, otur = 0;
        snprintf(y, sizeof y, "/proc/%d/stat", pid);
        n = k_oku(y, b, 1000);
        if (n <= 0) break;
        b[n] = 0;
        char *k = strrchr(b, ')'); /* ad bosluk ve parantez icerebilir */
        if (!k || sscanf(k + 1, " %*c %d %d %d", &ust, &grup, &otur) != 3) break;
        for (int i = 0; i < 64 && i < ngecmis; i++)
            if (gecmis[i].pid == otur || gecmis[i].pid == pid) return gecmis[i].no;
        pid = ust;
    }
    return -1;
}
