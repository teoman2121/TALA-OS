/* Resmi (PNG, SVG, XPM) TALA ikonuna cevirir: 128, 64, 32 ve 18 piksel, onceden carpilmis BGRA, arka arkaya. 0: tamam */
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <stdio.h>

static int simge_yaz(const char *girdi, const char *cikti) {
    static const int BOY[] = {128, 64, 32, 18};
    FILE *f = NULL;
    for (int i = 0; i < 4; i++) {
        int s = BOY[i];
        GdkPixbuf *p = gdk_pixbuf_new_from_file_at_scale(girdi, s, s, TRUE, NULL);
        static guint32 px[128 * 128];
        if (!p) { if (f) fclose(f); return 1; }
        if (!f && !(f = fopen(cikti, "wb"))) { g_object_unref(p); return 1; }
        int w = gdk_pixbuf_get_width(p), h = gdk_pixbuf_get_height(p), k = gdk_pixbuf_get_n_channels(p), a = gdk_pixbuf_get_has_alpha(p);
        const guchar *d = gdk_pixbuf_read_pixels(p);
        for (int j = 0; j < s * s; j++) px[j] = 0;
        for (int y = 0; y < h && y < s; y++)
            for (int x = 0; x < w && x < s; x++) {
                const guchar *c = d + y * gdk_pixbuf_get_rowstride(p) + x * k;
                guint32 o = a ? c[3] : 255;
                px[(y + (s - h) / 2) * s + x + (s - w) / 2] = o << 24 | (c[0] * o / 255) << 16 | (c[1] * o / 255) << 8 | c[2] * o / 255;
            }
        fwrite(px, 4, (size_t)(s * s), f);
        g_object_unref(p);
    }
    return fclose(f) != 0;
}
