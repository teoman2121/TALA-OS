/* Mimariye ozgu kucuk parcalar: sayac, islemci adi, 32 bit yardimcilari */
#if defined(__aarch64__)
#define ARCH_NAME u"ARM64"
#define ARCH_LONG u"ARM64 (aarch64)"
static inline u64 cycles(void) {
    u64 v;
    __asm__ volatile("mrs %0, cntvct_el0" : "=r"(v));
    return v;
}
#elif defined(__x86_64__)
#define ARCH_NAME u"x86_64"
#define ARCH_LONG u"x86_64 (64 bit)"
static inline u64 cycles(void) {
    u32 lo, hi;
    __asm__ volatile("rdtsc" : "=a"(lo), "=d"(hi));
    return (u64)hi << 32 | lo;
}
#elif defined(__i386__)
#define ARCH_NAME u"i686"
#define ARCH_LONG u"i686 (32 bit x86)"
static inline u64 cycles(void) {
    u32 lo, hi;
    __asm__ volatile("rdtsc" : "=a"(lo), "=d"(hi));
    return (u64)hi << 32 | lo;
}
#elif defined(__arm__)
#define ARCH_NAME u"ARM32"
#define ARCH_LONG u"ARM32 (armv7)"
static inline u64 cycles(void) { /* genel sayac: CNTVCT */
    u32 lo, hi;
    __asm__ volatile("mrrc p15, 1, %0, %1, c14" : "=r"(lo), "=r"(hi));
    return (u64)hi << 32 | lo;
}
#elif defined(__riscv)
#define ARCH_NAME u"RISC-V"
#define ARCH_LONG u"RISC-V 64 (rv64gc)"
static inline u64 cycles(void) {
    u64 v;
    __asm__ volatile("rdtime %0" : "=r"(v));
    return v;
}
#elif defined(__loongarch__)
#define ARCH_NAME u"LoongArch"
#define ARCH_LONG u"LoongArch 64"
static inline u64 cycles(void) {
    u64 v, id;
    __asm__ volatile("rdtime.d %0, %1" : "=r"(v), "=r"(id));
    return v;
}
#else
#error "desteklenmeyen mimari"
#endif

/* x86 giris/cikis kapilari yalnizca aygit yazilimi altinda kullanilabilir */
#if (defined(__x86_64__) || defined(__i386__)) && !defined(TALA_LINUX)
#define X86_KAPI 1
#endif

/* islemci adi: Hakkinda ve Terminal icin */
#ifdef TALA_LINUX
static void sfrom(CH *d, const char *s, int cap);
static void cpu_name(CH *out, int cap) {
    char b[96];
    k_islemci(b, 96);
    sfrom(out, b, cap);
}
#else
static void cpu_name(CH *out, int cap) {
    const CH *s = NULL;
#if defined(__aarch64__) || defined(__arm__)
    u32 midr;
#if defined(__aarch64__)
    u64 m;
    __asm__ volatile("mrs %0, midr_el1" : "=r"(m));
    midr = (u32)m;
#else
    __asm__ volatile("mrc p15, 0, %0, c0, c0, 0" : "=r"(midr));
#endif
    u32 impl = midr >> 24, part = (midr >> 4) & 0xFFF;
    if (impl == 0x61) s = u"Apple Silicon (sanal)";
    else if (impl == 0x41) {
        s = part == 0xD03 ? u"ARM Cortex-A53" : part == 0xD07 ? u"ARM Cortex-A57" : part == 0xD08 ? u"ARM Cortex-A72"
            : part == 0xD0B ? u"ARM Cortex-A76" : part == 0xC0F ? u"ARM Cortex-A15" : part == 0xC07 ? u"ARM Cortex-A7"
            : u"ARM işlemci";
    } else s = u"ARM işlemci";
#elif defined(__x86_64__) || defined(__i386__)
    static CH brand[49];
    u32 a, b, c, d;
    __asm__ volatile("cpuid" : "=a"(a), "=b"(b), "=c"(c), "=d"(d) : "a"(0x80000000u));
    if (a >= 0x80000004u) {
        u32 r[12];
        for (u32 i = 0; i < 3; i++)
            __asm__ volatile("cpuid" : "=a"(r[i * 4]), "=b"(r[i * 4 + 1]), "=c"(r[i * 4 + 2]), "=d"(r[i * 4 + 3])
                             : "a"(0x80000002u + i));
        for (int i = 0; i < 48; i++) brand[i] = (CH)(r[i / 4] >> (i % 4 * 8) & 0x7F);
        s = brand;
        while (*s == ' ') s++;
    }
    if (!s || !*s) s = u"x86 işlemci";
#elif defined(__riscv)
    s = u"RISC-V işlemci";
#else
    s = u"LoongArch işlemci";
#endif
    int k = 0;
    for (; *s && k < cap - 1; s++) out[k++] = *s;
    out[k] = 0;
}
#endif

/* sinirlari asmayan 64 bit bolme: clang/COFF 32 bit x86 derlemesinde kutuphane yok */
#if defined(__i386__) && !defined(TALA_LINUX)
static inline u64 udivmod64(u64 n, u64 d, u64 *rem) {
    u64 q = 0, r = 0;
    if (!d) { if (rem) *rem = 0; return 0; }
    if (!(n >> 32) && !(d >> 32)) {
        u32 nl = (u32)n, dl = (u32)d;
        if (rem) *rem = nl % dl;
        return nl / dl;
    }
    if (!(d >> 32)) { /* bolen 32 bit: iki donanim bolmesi */
        u32 dl = (u32)d, qh = (u32)(n >> 32) / dl, rh = (u32)(n >> 32) % dl, ql, rl;
        __asm__("divl %4" : "=a"(ql), "=d"(rl) : "0"((u32)n), "1"(rh), "rm"(dl));
        if (rem) *rem = rl;
        return (u64)qh << 32 | ql;
    }
    for (int i = 63; i >= 0; i--) {
        r = r << 1 | ((n >> i) & 1);
        if (r >= d) { r -= d; q |= 1ULL << i; }
    }
    if (rem) *rem = r;
    return q;
}
u64 __udivdi3(u64 n, u64 d) { return udivmod64(n, d, NULL); }
u64 __umoddi3(u64 n, u64 d) { u64 r; udivmod64(n, d, &r); return r; }
i64 __divdi3(i64 n, i64 d) {
    int neg = (n < 0) != (d < 0);
    u64 q = udivmod64(n < 0 ? -(u64)n : (u64)n, d < 0 ? -(u64)d : (u64)d, NULL);
    return neg ? -(i64)q : (i64)q;
}
i64 __moddi3(i64 n, i64 d) {
    u64 r;
    udivmod64(n < 0 ? -(u64)n : (u64)n, d < 0 ? -(u64)d : (u64)d, &r);
    return n < 0 ? -(i64)r : (i64)r;
}
#endif
