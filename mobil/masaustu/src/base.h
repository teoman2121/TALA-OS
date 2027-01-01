/* Bellek, sayi, metin, zaman yardimcilari (libc yok) */
static SYSTAB *ST;
static BOOT *BS;
static RUNTIME *RT;

static inline int imin(int a, int b) { return a < b ? a : b; }
static inline int imax(int a, int b) { return a > b ? a : b; }
static inline int iclamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static inline int iabs(int a) { return a < 0 ? -a : a; }
static inline float fclamp(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
static inline float fabsf_(float v) { return v < 0 ? -v : v; }
static inline float fsqrt_(float v) { return __builtin_sqrtf(v); }
static inline int iround(float v) { return (int)(v < 0 ? v - 0.5f : v + 0.5f); }

/* Derleyici bu islevleri kendisi cagirir: boyut turu size_t olmali (32 bitte 4 bayt) */
typedef __SIZE_TYPE__ usize;
#ifdef TALA_LINUX
void *memset(void *d, int c, usize n);
void *memcpy(void *d, const void *s, usize n);
void *memmove(void *d, const void *s, usize n);
int memcmp(const void *a, const void *b, usize n);
#else
#if defined(__clang__)
#define NB __attribute__((no_builtin("memcpy", "memset", "memmove", "memcmp")))
#else
#define NB /* GCC: -fno-tree-loop-distribute-patterns ile derlenir */
#endif

NB void *memset(void *d, int c, usize n) {
    u8 *p = d;
    while (n && ((usize)p & 7)) { *p++ = (u8)c; n--; }
    u64 v = (u8)c * 0x0101010101010101ULL, *q = (u64 *)p;
    for (; n >= 32; n -= 32, q += 4) { q[0] = v; q[1] = v; q[2] = v; q[3] = v; }
    for (; n >= 8; n -= 8) *q++ = v;
    p = (u8 *)q;
    while (n--) *p++ = (u8)c;
    return d;
}

NB void *memcpy(void *d, const void *s, usize n) {
    u8 *p = d;
    const u8 *q = s;
    if (!(((usize)p ^ (usize)q) & 7)) {
        while (n && ((usize)p & 7)) { *p++ = *q++; n--; }
        u64 *a = (u64 *)p;
        const u64 *b = (const u64 *)q;
        for (; n >= 64; n -= 64, a += 8, b += 8) {
            a[0] = b[0]; a[1] = b[1]; a[2] = b[2]; a[3] = b[3];
            a[4] = b[4]; a[5] = b[5]; a[6] = b[6]; a[7] = b[7];
        }
        for (; n >= 8; n -= 8) *a++ = *b++;
        p = (u8 *)a;
        q = (const u8 *)b;
    } else if (!(((usize)p ^ (usize)q) & 3)) {
        while (n && ((usize)p & 3)) { *p++ = *q++; n--; }
        u32 *a = (u32 *)p;
        const u32 *b = (const u32 *)q;
        for (; n >= 4; n -= 4) *a++ = *b++;
        p = (u8 *)a;
        q = (const u8 *)b;
    }
    while (n--) *p++ = *q++;
    return d;
}

NB int memcmp(const void *a, const void *b, usize n) {
    const u8 *x = a, *y = b;
    for (; n; n--, x++, y++)
        if (*x != *y) return *x - *y;
    return 0;
}

NB void *memmove(void *d, const void *s, usize n) {
    u8 *p = d;
    const u8 *q = s;
    if (p <= q || p >= q + n) return memcpy(d, s, n);
    while (n--) p[n] = q[n];
    return d;
}
#endif

static void *xalloc(u64 n) {
    void *p = NULL;
    if (n > 0x40000000u || ERR(BS->AllocatePool(2, (UINTN)(n ? n : 1), &p))) return NULL;
    memset(p, 0, n);
    return p;
}
static void xfree(void *p) { if (p) BS->FreePool(p); }

/* ---- zaman ---- */
#ifdef TALA_LINUX
static void timer_calibrate(void) {}
static u64 now_us(void) { return k_us(); }
#else
static u64 cnt_freq = 24000000;
static void timer_calibrate(void) {
#if defined(__aarch64__)
    __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(cnt_freq));
#else
    u64 t0 = cycles();
    BS->Stall(50000);
    cnt_freq = (cycles() - t0) * 20;
#endif
    if (cnt_freq < 1000) cnt_freq = 1000000;
}
static u64 now_us(void) { return cycles() * 1000 / (cnt_freq / 1000); }
#endif

/* ---- SHA-256 (parola ozeti) ---- */
static void sha256(const u8 *msg, u32 len, u8 out[32]) {
    static const u32 K[64] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98,
        0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786,
        0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8,
        0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13,
        0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819,
        0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a,
        0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7,
        0xc67178f2};
    u32 h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    u8 block[64];
    u32 total = len + 9, blocks = (total + 63) / 64;
#define ROR(x, n) (((x) >> (n)) | ((x) << (32 - (n))))
    for (u32 b = 0; b < blocks; b++) {
        for (int i = 0; i < 64; i++) {
            u32 pos = b * 64 + i;
            u8 v = pos < len ? msg[pos] : pos == len ? 0x80 : 0;
            if (b == blocks - 1 && i >= 56) v = (u8)(((u64)len * 8) >> ((63 - i) * 8));
            block[i] = v;
        }
        u32 w[64];
        for (int i = 0; i < 16; i++)
            w[i] = (u32)block[4 * i] << 24 | block[4 * i + 1] << 16 | block[4 * i + 2] << 8 | block[4 * i + 3];
        for (int i = 16; i < 64; i++) {
            u32 s0 = ROR(w[i - 15], 7) ^ ROR(w[i - 15], 18) ^ (w[i - 15] >> 3);
            u32 s1 = ROR(w[i - 2], 17) ^ ROR(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }
        u32 a = h[0], bb = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
        for (int i = 0; i < 64; i++) {
            u32 t1 = hh + (ROR(e, 6) ^ ROR(e, 11) ^ ROR(e, 25)) + ((e & f) ^ (~e & g)) + K[i] + w[i];
            u32 t2 = (ROR(a, 2) ^ ROR(a, 13) ^ ROR(a, 22)) + ((a & bb) ^ (a & c) ^ (bb & c));
            hh = g; g = f; f = e; e = d + t1; d = c; c = bb; bb = a; a = t1 + t2;
        }
        h[0] += a; h[1] += bb; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
    }
#undef ROR
    for (int i = 0; i < 32; i++) out[i] = (u8)(h[i / 4] >> (24 - (i % 4) * 8));
}

#if defined(__arm__) && !defined(TALA_LINUX)
/* ARM EABI: derleyici bu adlarla cagirir */
void __aeabi_memcpy(void *d, const void *s, unsigned n) { memcpy(d, s, n); }
void __aeabi_memcpy4(void *d, const void *s, unsigned n) { memcpy(d, s, n); }
void __aeabi_memcpy8(void *d, const void *s, unsigned n) { memcpy(d, s, n); }
void __aeabi_memmove(void *d, const void *s, unsigned n) { memmove(d, s, n); }
void __aeabi_memmove4(void *d, const void *s, unsigned n) { memmove(d, s, n); }
void __aeabi_memmove8(void *d, const void *s, unsigned n) { memmove(d, s, n); }
void __aeabi_memset(void *d, unsigned n, int c) { memset(d, c, n); }
void __aeabi_memset4(void *d, unsigned n, int c) { memset(d, c, n); }
void __aeabi_memset8(void *d, unsigned n, int c) { memset(d, c, n); }
void __aeabi_memclr(void *d, unsigned n) { memset(d, 0, n); }
void __aeabi_memclr4(void *d, unsigned n) { memset(d, 0, n); }
void __aeabi_memclr8(void *d, unsigned n) { memset(d, 0, n); }
#if defined(__ELF__)
/* libgcc'nin 64 bit bolmesi bunlari arar; isletim sistemi (sinyal, yigin cozme) olmadigi icin bos */
int __aeabi_idiv0(int r) { return r; }
i64 __aeabi_ldiv0(i64 r) { return r; }
void __aeabi_unwind_cpp_pr0(void) {}
void __aeabi_unwind_cpp_pr1(void) {}
void __aeabi_unwind_cpp_pr2(void) {}
#endif
#endif

/* sinus/kosinus: saat kollari icin (radyan) */
static float fsin_(float x) {
    const float pi = 3.14159265f;
    while (x > pi) x -= 2 * pi;
    while (x < -pi) x += 2 * pi;
    float x2 = x * x;
    return x * (1.0f - x2 / 6.0f * (1.0f - x2 / 20.0f * (1.0f - x2 / 42.0f * (1.0f - x2 / 72.0f * (1.0f - x2 / 110.0f)))));
}
static float fcos_(float x) { return fsin_(x + 1.57079633f); }

/* ---- UTF-16 metin ---- */
static int slen(const CH *s) { int n = 0; while (s[n]) n++; return n; }
static void scpy(CH *d, const CH *s, int cap) {
    int i = 0;
    while (s[i] && i < cap - 1) { d[i] = s[i]; i++; }
    d[i] = 0;
}
static void scat(CH *d, const CH *s, int cap) {
    int n = slen(d);
    if (n < cap) scpy(d + n, s, cap - n);
}
static void sfrom(CH *d, const char *s, int cap) { /* ASCII/UTF-8 -> UTF-16 */
    int k = 0;
    const u8 *p = (const u8 *)s;
    while (*p && k < cap - 1) {
        u32 c = *p++;
        if (c >= 0xE0) { c = (c & 15) << 12 | (p[0] & 63) << 6 | (p[1] & 63); p += 2; }
        else if (c >= 0xC0) { c = (c & 31) << 6 | (p[0] & 63); p++; }
        d[k++] = (CH)c;
    }
    d[k] = 0;
}
static void scopy8(char *d, const char *s, int cap) {
    int i = 0;
    for (; s[i] && i < cap - 1; i++) d[i] = s[i];
    d[i] = 0;
}
static int seq(const CH *a, const CH *b) {
    while (*a && *a == *b) { a++; b++; }
    return *a == *b;
}
static int sprefix(const CH *s, const CH *p) {
    while (*p) if (*s++ != *p++) return 0;
    return 1;
}
static int aeq(const char *a, const char *b) {
    while (*a && *a == *b) { a++; b++; }
    return *a == *b;
}

/* arama icin harf katlama: Turkce harfler temel Latin'e */
static CH fold(CH c) {
    if (c >= u'A' && c <= u'Z') c += 32;
    switch (c) {
    case 0x130: case 0x131: return u'i';
    case 0xC7: case 0xE7: return u'c';
    case 0x11E: case 0x11F: return u'g';
    case 0xD6: case 0xF6: return u'o';
    case 0x15E: case 0x15F: return u's';
    case 0xDC: case 0xFC: return u'u';
    case 0xC2: case 0xE2: return u'a';
    }
    return c;
}
static int scontains(const CH *h, const CH *n) {
    if (!*n) return 1;
    for (; *h; h++) {
        int i = 0;
        while (n[i] && h[i] && fold(h[i]) == fold(n[i])) i++;
        if (!n[i]) return 1;
    }
    return 0;
}
static int sicmp(const CH *a, const CH *b) {
    while (*a && fold(*a) == fold(*b)) { a++; b++; }
    return (int)fold(*a) - (int)fold(*b);
}

#include "dil.h"

/* kucuk printf; bicim cevrilmis bir arayuz metniyse %s ile gelen parcalar da cevrilir. %s (UTF-16), %a (ASCII), %d, %u (u64), %02d, %c */
static void fmt(CH *out, int cap, const CH *f, ...) {
    __builtin_va_list ap;
    __builtin_va_start(ap, f);
    int k = 0;
    const CH *cf = cev_(f);
    if (cf) f = cf;
#define PUT(c) do { if (k < cap - 1) out[k++] = (c); } while (0)
    while (*f) {
        if (*f != u'%') { PUT(*f); f++; continue; }
        f++;
        int zero = 0, width = 0;
        if (*f == u'0') { zero = 1; f++; }
        while (*f >= u'0' && *f <= u'9') width = width * 10 + (*f++ - u'0');
        CH spec = *f++;
        if (spec == u's') {
            const CH *s = __builtin_va_arg(ap, const CH *);
            if (cf) s = cev(s);
            while (s && *s) PUT(*s++);
        } else if (spec == u'a') {
            const char *s = __builtin_va_arg(ap, const char *);
            while (s && *s) PUT((CH)*s++);
        } else if (spec == u'c') {
            int c = __builtin_va_arg(ap, int);
            PUT((CH)c);
        } else if (spec == u'd' || spec == u'u') {
            u64 v;
            int neg = 0;
            if (spec == u'd') {
                int x = __builtin_va_arg(ap, int);
                neg = x < 0;
                v = neg ? (u64)(-(i64)x) : (u64)x;
            } else v = __builtin_va_arg(ap, u64);
            CH t[24];
            int n = 0;
            do { t[n++] = u'0' + v % 10; v /= 10; } while (v);
            if (neg) PUT(u'-');
            while (n < width) { t[n++] = zero ? u'0' : u' '; }
            while (n) PUT(t[--n]);
        } else PUT(spec);
    }
    out[k] = 0;
#undef PUT
    __builtin_va_end(ap);
}

static int utf16to8(const CH *s, int n, u8 *d, int cap) {
    int k = 0;
    for (int i = 0; i < n && k < cap - 3; i++) {
        CH c = s[i];
        if (c < 0x80) d[k++] = (u8)c;
        else if (c < 0x800) { d[k++] = 0xC0 | c >> 6; d[k++] = 0x80 | (c & 63); }
        else { d[k++] = 0xE0 | c >> 12; d[k++] = 0x80 | (c >> 6 & 63); d[k++] = 0x80 | (c & 63); }
    }
    return k;
}
static int utf8to16(const u8 *s, int n, CH *d, int cap) {
    int k = 0;
    int i = 0;
    if (n >= 3 && s[0] == 0xEF && s[1] == 0xBB && s[2] == 0xBF) i = 3;
    for (; i < n && k < cap - 1; i++) {
        u32 c = s[i];
        if (c >= 0xF0 && i + 3 < n) { c = '?'; i += 3; }
        else if (c >= 0xE0 && i + 2 < n) { c = (c & 15) << 12 | (s[i + 1] & 63) << 6 | (s[i + 2] & 63); i += 2; }
        else if (c >= 0xC0 && i + 1 < n) { c = (c & 31) << 6 | (s[i + 1] & 63); i++; }
        if (c != '\r') d[k++] = (CH)c;
    }
    d[k] = 0;
    return k;
}
static int atoi_(const CH *s) {
    int v = 0, neg = 0;
    if (*s == u'-') { neg = 1; s++; }
    while (*s >= u'0' && *s <= u'9') v = v * 10 + (*s++ - u'0');
    return neg ? -v : v;
}
