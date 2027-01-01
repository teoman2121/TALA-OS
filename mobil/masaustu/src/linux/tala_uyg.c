/* Kurulu Linux uygulamalari (.desktop): Steam, Heroic, pacman ile kurulanlar, Wine'in menuye ekledigi Windows programlari
 *   tala-uyg izle <liste.tsv> <klasor>      listeyi yazar; uygulama kurulup kaldirildikca yeniler, kapanmaz
 *   tala-uyg liste <liste.tsv> <klasor>     bir kez yazar
 *   tala-uyg ac <kimlik> [dosya|adres]...   uygulamayi calistirir
 * Liste satiri: anahtar <sekme> kimlik.   Ad ve ikon: <klasor>/<anahtar>.ad ve .ikon */
#include "simge.h"
#include <gio/gdesktopappinfo.h>
#include <fcntl.h>
#include <signal.h>
#include <string.h>
#include <sys/prctl.h>
#include <unistd.h>

static const char *liste, *klasor;
/* TALA'nin kendisi, tarayici (Dock'ta zaten var) ve AppImage'larin kendi ekledigi girdiler listelenmez */
static gboolean gizli(const char *id) {
    return g_str_has_prefix(id, "firefox") || g_str_has_prefix(id, "tala-") || g_str_has_prefix(id, "appimagekit");
}
static char *ikon_bul(GIcon *ic) {
    static const char *const KOK[] = {"%h/.local/share/icons/hicolor", "/usr/local/share/icons/hicolor", "/usr/share/icons/hicolor", "/usr/share/icons/Adwaita"};
    static const char *const BOY[] = {"256x256", "128x128", "scalable", "512x512", "192x192", "96x96", "64x64", "72x72", "48x48", "32x32"};
    static const char *const UZ[] = {"png", "svg", "xpm"};
    if (G_IS_FILE_ICON(ic)) return g_file_get_path(g_file_icon_get_file(G_FILE_ICON(ic)));
    if (!G_IS_THEMED_ICON(ic)) return NULL;
    for (const char *const *ad = g_themed_icon_get_names(G_THEMED_ICON(ic)); *ad; ad++) {
        for (gsize k = 0; k < G_N_ELEMENTS(KOK); k++)
            for (gsize b = 0; b < G_N_ELEMENTS(BOY); b++)
                for (gsize u = 0; u < 2; u++) {
                    const char *kok = KOK[k];
                    char *y = g_strdup_printf("%s%s/%s/apps/%s.%s", kok[0] == '%' ? g_get_home_dir() : "", kok[0] == '%' ? kok + 2 : kok, BOY[b], *ad, UZ[u]);
                    if (g_file_test(y, G_FILE_TEST_EXISTS)) return y;
                    g_free(y);
                }
        for (gsize u = 0; u < G_N_ELEMENTS(UZ); u++) {
            char *y = g_strdup_printf("/usr/share/pixmaps/%s.%s", *ad, UZ[u]);
            if (g_file_test(y, G_FILE_TEST_EXISTS)) return y;
            g_free(y);
        }
    }
    return NULL;
}
static gint ada_gore(gconstpointer a, gconstpointer b) {
    return g_utf8_collate(g_app_info_get_display_name((GAppInfo *)a), g_app_info_get_display_name((GAppInfo *)b));
}
static gboolean yaz(gpointer v) {
    GList *l = g_list_sort(g_app_info_get_all(), ada_gore);
    GString *s = g_string_new(NULL);
    (void)v;
    for (GList *i = l; i; i = i->next) {
        GAppInfo *a = i->data;
        const char *id = g_app_info_get_id(a), *ad = g_app_info_get_display_name(a);
        guint32 h = 2166136261u;
        if (!id || !ad || gizli(id) || !g_app_info_should_show(a) || g_desktop_app_info_get_boolean(G_DESKTOP_APP_INFO(a), "Terminal")) continue;
        for (const char *p = id; *p; p++) h = (h ^ (guchar)*p) * 16777619u;
        h |= 1;
        char *ik = g_app_info_get_icon(a) ? ikon_bul(g_app_info_get_icon(a)) : NULL;
        char *hi = g_strdup_printf("%s/%08x.ikon", klasor, h), *ha = g_strdup_printf("%s/%08x.ad", klasor, h);
        if (ik) simge_yaz(ik, hi);
        g_file_set_contents(ha, ad, -1, NULL);
        g_string_append_printf(s, "%08x\t%s\n", h, id);
        g_free(ik); g_free(hi); g_free(ha);
    }
    g_file_set_contents(liste, s->str, (gssize)s->len, NULL); /* ayni klasorde gecici dosya + yeniden adlandirma */
    g_string_free(s, TRUE);
    g_list_free_full(l, g_object_unref);
    return G_SOURCE_REMOVE;
}
static void degisti(GAppInfoMonitor *m, gpointer v) {
    static guint bekleyen;
    (void)m; (void)v;
    if (bekleyen && g_main_context_find_source_by_id(NULL, bekleyen)) g_source_remove(bekleyen);
    bekleyen = g_timeout_add(600, yaz, NULL); /* kurulum bitene kadar bir kez */
}

static int ac(int n, char **v) {
    GDesktopAppInfo *d = g_desktop_app_info_new(v[2]);
    const char *k = d ? g_app_info_get_commandline(G_APP_INFO(d)) : NULL;
    char **p = NULL;
    if (!k || !g_shell_parse_argv(k, NULL, &p, NULL)) { fprintf(stderr, "uygulama bulunamadi: %s\n", v[2]); return 127; }
    GPtrArray *a = g_ptr_array_new();
    for (char **s = p; *s; s++) {
        if ((*s)[0] != '%' || strlen(*s) != 2) { g_ptr_array_add(a, *s); continue; }
        if (strchr("fFuU", (*s)[1])) for (int i = 3; i < n; i++) g_ptr_array_add(a, v[i]);
    }
    g_ptr_array_add(a, NULL);
    char *yol = g_desktop_app_info_get_string(d, "Path");
    if (yol && *yol && chdir(yol)) fprintf(stderr, "klasor yok: %s\n", yol);
    g_setenv("ELECTRON_OZONE_PLATFORM_HINT", "auto", TRUE);
    execvp(a->pdata[0], (char **)a->pdata);
    perror(a->pdata[0]);
    return 127;
}

int main(int n, char **v) {
    if (n >= 3 && !strcmp(v[1], "ac")) return ac(n, v);
    if (n < 4) return 2;
    liste = v[2];
    klasor = v[3];
    prctl(PR_SET_PDEATHSIG, SIGTERM);
    GAppInfoMonitor *m = g_app_info_monitor_get(); /* ilk okumadan once: aradaki degisiklik kacmasin */
    g_signal_connect(m, "changed", G_CALLBACK(degisti), NULL);
    yaz(NULL);
    if (strcmp(v[1], "izle")) return 0;
    g_main_loop_run(g_main_loop_new(NULL, FALSE));
    return 0;
}
