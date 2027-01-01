/* Ozgun TALA duvar kagitlari: acilista hesaplanir (varlik dosyasinda duvar kagidi yoksa).
 * Tumu matematiksel dalga ve gecislerden olusur; hazir gorsel icermez. */
#define NPROC 7
static const CH *PROC_NAMES[NPROC] = {u"Sabah Dalgaları", u"Gece Dalgaları", u"Mavi Ufuk", u"Mor Tepeler",
                                      u"Kuzey Işıkları", u"Kum ve Güneş", u"Derin Siyah"};

typedef struct { float r, g, b; } Col;
static Col col_(u32 x) { Col c = {(float)(x >> 16 & 255), (float)(x >> 8 & 255), (float)(x & 255)}; return c; }
static Col mixc(Col a, Col b, float t) {
    Col c = {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t};
    return c;
}
static float smooth_(float a, float b, float x) {
    float t = fclamp((x - a) / (b - a), 0, 1);
    return t * t * (3 - 2 * t);
}
/* dalga sinirlari: sinus toplami, x: 0..1 */
static float ridge(float x, float base, float a1, float f1, float p1, float a2, float f2, float p2) {
    return base + a1 * fsin_(x * f1 + p1) + a2 * fsin_(x * f2 + p2);
}

typedef struct {
    u32 sky_top, sky_bot, l[5], glow;
    float gx, gy, gr; /* isik lekesi */
} WallDef;

static const WallDef WALLS[NPROC] = {
    {0x1F4E8C, 0xF7B27B, {0xF2925A, 0xD9634F, 0x9C4366, 0x5B2F6B, 0x2B1D55}, 0xFFE2B0, 0.72f, 0.30f, 0.45f},
    {0x070B24, 0x2A2A6E, {0x25347A, 0x2B2467, 0x25184F, 0x170F38, 0x0C0921}, 0x7C7CFF, 0.28f, 0.22f, 0.40f},
    {0x0A5FD6, 0xA8D8FF, {0x5BB3F5, 0x2F8DE4, 0x1C6CC8, 0x12509F, 0x0B3670}, 0xFFFFFF, 0.60f, 0.38f, 0.50f},
    {0x2B1B52, 0xE9A6C9, {0xC77CC0, 0x9A58B0, 0x6E3F98, 0x492C77, 0x2A1A4E}, 0xFFD7EC, 0.40f, 0.34f, 0.42f},
    {0x020A14, 0x0B2A36, {0x12463F, 0x0E343A, 0x0A2630, 0x071A25, 0x040F18}, 0x4CFFB0, 0.55f, 0.28f, 0.55f},
    {0x6FB7E8, 0xFFE9C4, {0xF5C983, 0xE6A862, 0xCB8748, 0xA96936, 0x7E4B28}, 0xFFFBE6, 0.78f, 0.26f, 0.34f},
    {0x000000, 0x0C0C10, {0x141419, 0x101015, 0x0C0C10, 0x08080B, 0x040406}, 0x3A3A55, 0.50f, 0.55f, 0.60f},
};

/* dst: w*h, XRGB */
static void wall_generate(int idx, u32 *dst, int w, int h) {
    const WallDef *d = &WALLS[((idx % NPROC) + NPROC) % NPROC];
    static const float phase[5] = {0.4f, 2.1f, 4.3f, 1.2f, 3.3f};
    static float edge[5][2560];
    int wc = w > 2560 ? 2560 : w;
    for (int k = 0; k < 5; k++)
        for (int x = 0; x < wc; x++) {
            float u = (float)x / w;
            float base = 0.50f + 0.105f * k;
            edge[k][x] = ridge(u, base, 0.055f - 0.004f * k, 5.3f + 0.7f * k, phase[k] + idx * 1.3f,
                               0.026f, 11.0f - 0.9f * k, phase[(k + 2) % 5] * 2.0f + idx) * h;
        }
    Col sky0 = col_(d->sky_top), sky1 = col_(d->sky_bot), glow = col_(d->glow);
    float aspect = (float)w / h;
    for (int y = 0; y < h; y++) {
        float v = (float)y / h;
        Col sky = mixc(sky0, sky1, smooth_(0.0f, 0.62f, v));
        u32 *row = dst + (u64)y * w;
        for (int x = 0; x < w; x++) {
            float u = (float)x / w;
            float dx = (u - d->gx) * aspect, dy = v - d->gy;
            float g = 1.0f - fclamp((dx * dx + dy * dy) / (d->gr * d->gr), 0, 1);
            Col c = mixc(sky, glow, g * g * g * 0.85f);
            int xx = x < wc ? x : wc - 1;
            for (int k = 0; k < 5; k++) {
                float a = (float)y - edge[k][xx];
                if (a <= -1.0f) continue;
                /* kenar yumusatma + tepede hafif aydinlik, asagida koyulasma */
                Col top = mixc(col_(d->l[k]), glow, 0.16f);
                Col body = mixc(top, col_(d->l[k]), smooth_(0, h * 0.07f, a));
                body = mixc(body, col_(d->l[k < 4 ? k + 1 : 4]), smooth_(h * 0.04f, h * 0.30f, a) * 0.55f);
                c = mixc(c, body, fclamp(a + 1.0f, 0, 1));
            }
            /* bantlasmayi onlemek icin ince gurultu */
            u32 n = (u32)(x * 1973 + y * 9277 + idx * 26699) | 1;
            n = (n << 13) ^ n;
            float noise = (float)(((n * (n * n * 15731 + 789221) + 1376312589) >> 16) & 255) / 255.0f - 0.5f;
            int r = iclamp((int)(c.r + noise * 1.6f + 0.5f), 0, 255);
            int gg = iclamp((int)(c.g + noise * 1.6f + 0.5f), 0, 255);
            int b = iclamp((int)(c.b + noise * 1.6f + 0.5f), 0, 255);
            row[x] = 0xFF000000u | (u32)r << 16 | (u32)gg << 8 | (u32)b;
        }
    }
}
