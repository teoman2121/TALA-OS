/* TALA masaustunun Linux ana programi: ekran ve girdi (wlroots), Wayland ve X11 uygulamalarinin sunucusu.
 * Masaustunu os.c cizer; burada yalnizca istemcilerin yuzeyleri onun tamponlarina islenir,
 * kareler ekrana gonderilir ve girdi dogru yere iletilir. */
#define _GNU_SOURCE
#define WLR_USE_UNSTABLE
#include "konak.h"
#include <drm_fourcc.h>
#ifdef TALA_LIBINPUT
#include <libinput.h>
#include <wlr/backend/libinput.h>
#endif
#include <errno.h>
#include <fcntl.h>
#include <pixman.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/prctl.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>
#include <wayland-server-core.h>
#include <wlr/version.h>
#include <wlr/backend.h>
#include <wlr/backend/headless.h>
#include <wlr/backend/session.h>
#include <wlr/interfaces/wlr_buffer.h>
#include <wlr/interfaces/wlr_keyboard.h>
#include <wlr/render/allocator.h>
#include <wlr/render/pass.h>
#include <wlr/render/pixman.h>
#include <wlr/render/swapchain.h>
#include <wlr/render/wlr_renderer.h>
#include <wlr/render/wlr_texture.h>
#include <wlr/types/wlr_buffer.h>
#include <wlr/types/wlr_compositor.h>
#include <wlr/types/wlr_cursor_shape_v1.h>
#include <wlr/types/wlr_data_control_v1.h>
#include <wlr/types/wlr_data_device.h>
#include <wlr/types/wlr_fractional_scale_v1.h>
#include <wlr/types/wlr_idle_inhibit_v1.h>
#include <wlr/types/wlr_input_device.h>
#include <wlr/types/wlr_keyboard.h>
#include <wlr/types/wlr_output.h>
#include <wlr/types/wlr_output_layout.h>
#include <wlr/types/wlr_pointer.h>
#include <wlr/types/wlr_primary_selection.h>
#include <wlr/types/wlr_primary_selection_v1.h>
#include <wlr/types/wlr_seat.h>
#include <wlr/types/wlr_single_pixel_buffer_v1.h>
#include <wlr/types/wlr_subcompositor.h>
#include <wlr/types/wlr_viewporter.h>
#include <wlr/types/wlr_xdg_activation_v1.h>
#include <wlr/types/wlr_xdg_decoration_v1.h>
#include <wlr/types/wlr_xdg_output_v1.h>
#include <wlr/types/wlr_xdg_shell.h>
#include <wlr/util/box.h>
#include <wlr/util/log.h>
#include <wlr/util/transform.h>
#include <wlr/xwayland.h>
#include <xf86drm.h>
#include <xkbcommon/xkbcommon.h>

#define SURUM(a, b) (WLR_VERSION_NUM >= (((a) << 16) | ((b) << 8)))

int k_cocuk_bitti(int *no, int *kod);
int k_surec_uyg(int pid);

#define DINLE(sinyal, d, islev) do { (d).notify = (islev); wl_signal_add(&(sinyal), &(d)); } while (0)
#define BIRAK(d) do { wl_list_remove(&(d).link); wl_list_init(&(d).link); } while (0)

static struct wl_display *gosterim;
static struct wl_event_loop *dongu;
static struct wlr_backend *arka;
static struct wlr_session *oturum;
static struct wlr_renderer *cizici;
static struct wlr_allocator *ayirici;
static struct wlr_compositor *bilesen;
static struct wlr_seat *koltuk;
static struct wlr_xdg_shell *kabuk;
static struct wlr_xwayland *xw;
static struct wlr_output *cikis;
static struct wlr_output_layout *yerlesim;
static struct wlr_idle_inhibit_manager_v1 *uyanik;
static bool deneme; /* TALA_DENEME=1: girdi ve ekran goruntusu komutlari yuvadan alinir */

k64 k_us(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (k64)t.tv_sec * 1000000 + (k64)t.tv_nsec / 1000;
}
static uint32_t ms(void) { return (uint32_t)(k_us() / 1000); }

/* ================= olay kuyrugu ================= */
typedef struct { KOlay o; char *metin; } Kayit;
static Kayit *kuyruk;
static int kbas, kson, kcap;
static char *son_metin;
static KOlay *ekle(int tur, int id) {
    if (kson == kcap) {
        if (kbas) { memmove(kuyruk, kuyruk + kbas, (size_t)(kson - kbas) * sizeof *kuyruk); kson -= kbas; kbas = 0; }
        else { kcap = kcap ? kcap * 2 : 256; kuyruk = realloc(kuyruk, (size_t)kcap * sizeof *kuyruk); }
    }
    Kayit *k = &kuyruk[kson++];
    memset(k, 0, sizeof *k);
    k->o.tur = tur;
    k->o.id = id;
    return &k->o;
}
static void ekle_metin(int tur, const char *s) { ekle(tur, 0); kuyruk[kson - 1].metin = strdup(s); }
int k_olay(KOlay *o) {
    int no, kod;
    static k64 cocuk_t;
    if (k_us() - cocuk_t > 100000) {
        cocuk_t = k_us();
        while (k_cocuk_bitti(&no, &kod)) ekle(KO_BITTI, no)->a = kod;
    }
    if (kbas == kson) return 0;
    *o = kuyruk[kbas].o;
    free(son_metin);
    son_metin = kuyruk[kbas++].metin;
    return 1;
}
const char *k_metin(void) { return son_metin ? son_metin : ""; }

/* ================= ekran ================= */
static int W, H, olcek = 1;          /* TALA'nin ekran boyu; 4K ekranda her piksel 2x2 */
static unsigned *golge;              /* TALA'nin cizdigi son goruntu */
static pixman_region32_t yeni;       /* son gonderilen kareden beri degisen yer */
/* arka arkaya kullanilan ekran tamponlari: her birinde neresi eski */
static struct { struct wlr_buffer *b; pixman_region32_t eski; } tampon[4];
static int ntampon;
static struct wlr_buffer *ekranda;   /* gosterilen tampon */
static bool tek;                     /* gosterilen tampona yazilir: sanal ekran karti ya da yetmeyen ekran bellegi */
static bool sanal_kart;
static char kart_yolu[64];           /* kullanilan ekran kartinin aygit dosyasi */
static int kare_hata;
static bool kare_yolda, geri_cagri;
static k64 son_cagri;
static struct wl_listener cikis_kare, cikis_yok, yeni_cikis, yeni_girdi;
static const int OZEL[][2] = {{2560, 1600}, {2560, 1440}, {1920, 1200}, {1920, 1080}, {1680, 1050}, {1600, 900},
                              {1440, 900}, {1366, 768}, {1280, 800}, {1280, 720}, {1024, 768}};
static struct { int w, h; struct wlr_output_mode *m; } mod[80];
static int nmod, mod_simdi;

static void modlari_oku(void) {
    struct wlr_output_mode *m;
    nmod = 0;
    if (!cikis) return;
    wl_list_for_each(m, &cikis->modes, link) {
        int k = 0;
        while (k < nmod && (mod[k].w != m->width || mod[k].h != m->height)) k++;
        if (k == nmod && nmod < 60) { mod[nmod].w = m->width; mod[nmod].h = m->height; mod[nmod++].m = m; }
        else if (k < nmod && m->refresh > mod[k].m->refresh && m->refresh <= 75000) mod[k].m = m;
    }
    /* sanal ekranlar her boyu kabul eder; listelerinde olmayan yaygin boylar eklenir */
    if (!nmod || !strncmp(cikis->name, "Virtual", 7))
        for (size_t i = 0; i < sizeof OZEL / sizeof *OZEL; i++) {
            int k = 0;
            while (k < nmod && (mod[k].w != OZEL[i][0] || mod[k].h != OZEL[i][1])) k++;
            if (k == nmod) { mod[nmod].w = OZEL[i][0]; mod[nmod].h = OZEL[i][1]; mod[nmod++].m = NULL; }
        }
    /* tek mod var ve TALA icin fazla buyuk (4K): yari boyda cizilir */
    olcek = nmod == 1 && (mod[0].w > 2560 || mod[0].h > 1600) ? 2 : 1;
}
static void hepsi_eskidi(void) {
    for (int i = 0; i < ntampon; i++) pixman_region32_fini(&tampon[i].eski);
    ntampon = 0;
    pixman_region32_union_rect(&yeni, &yeni, 0, 0, (unsigned)W, (unsigned)H);
}
static void boy_oku(void) {
    int w = cikis->width / olcek, h = cikis->height / olcek;
    for (mod_simdi = 0; mod_simdi < nmod - 1 && (mod[mod_simdi].w != cikis->width || mod[mod_simdi].h != cikis->height);) mod_simdi++;
    if (w != W || h != H) {
        W = w;
        H = h;
        free(golge);
        golge = calloc((size_t)W * (size_t)H, 4);
    }
    hepsi_eskidi();
}
/* Sanal kartlar goruntuyu kopyalayarak gosterir; tampon her degistiginde surucu ekranin tamamini yeniden gonderir.
 * Tek tamponda yalnizca degisen yer gider. Gercek kartlarda iki tampon kalir: yoksa goruntu yirtilir. */
static void kart_oku(void) {
    static const char *const AD[] = {"vmwgfx", "virtio_gpu", "qxl", "hyperv_drm", "vboxvideo", "bochs-drm", "cirrus", "simpledrm", "efidrm"};
    int fd = wlr_backend_get_drm_fd(arka);
    drmVersion *v = fd >= 0 ? drmGetVersion(fd) : NULL;
    char *y = fd >= 0 ? drmGetDeviceNameFromFd2(fd) : NULL;
    if (y) { snprintf(kart_yolu, sizeof kart_yolu, "%s", y); free(y); }
    for (size_t i = 0; v && i < sizeof AD / sizeof *AD; i++) if (!strcmp(v->name, AD[i])) sanal_kart = true;
    fprintf(stderr, "ekran karti: %s%s\n", v ? v->name : "yok", sanal_kart ? " (sanal)" : "");
    if (v) drmFreeVersion(v);
}
static struct wlr_buffer *tampon_al(struct wlr_output_state *st) {
    if (!wlr_output_configure_primary_swapchain(cikis, st, &cikis->swapchain)) return NULL;
#if SURUM(0, 19)
    return wlr_swapchain_acquire(cikis->swapchain);
#else
    return wlr_swapchain_acquire(cikis->swapchain, NULL);
#endif
}
static void ekrana_gecti(struct wlr_buffer *b) {
    if (b == ekranda) return;
    if (ekranda) wlr_buffer_unlock(ekranda);
    ekranda = b ? wlr_buffer_lock(b) : NULL;
}
static bool mod_uygula(int i) { /* -1: aygitin su anki modu; henuz acilmamis ekranda yoktur (wlroots boyu 0 olan ekranda durur) */
    if (i < 0 && (cikis->width <= 0 || cikis->height <= 0)) return false;
    struct wlr_output_state st;
    struct wlr_buffer *b;
    void *veri;
    uint32_t bicim;
    size_t adim;
    wlr_output_state_init(&st);
    wlr_output_state_set_enabled(&st, true);
    if (i >= 0 && mod[i].m) wlr_output_state_set_mode(&st, mod[i].m);
    else if (i >= 0) wlr_output_state_set_custom_mode(&st, mod[i].w, mod[i].h, 0);
    if ((b = tampon_al(&st))) { /* hangi tamponun gosterildigi bilinsin */
        if (wlr_buffer_begin_data_ptr_access(b, WLR_BUFFER_DATA_PTR_ACCESS_WRITE, &veri, &bicim, &adim)) {
            memset(veri, 0, adim * (size_t)b->height);
            wlr_buffer_end_data_ptr_access(b);
        }
        wlr_output_state_set_buffer(&st, b);
    }
    bool ok = wlr_output_commit_state(cikis, &st);
    wlr_output_state_finish(&st);
    if (ok) { ekrana_gecti(b); tek = sanal_kart; kare_hata = 0; kare_yolda = false; boy_oku(); }
    if (b) wlr_buffer_unlock(b);
    return ok;
}
int k_mod(int i, int *w, int *h) {
    if (i < 0 || i >= nmod) return 0;
    *w = mod[i].w / olcek;
    *h = mod[i].h / olcek;
    return 1;
}
int k_mod_simdiki(void) { return mod_simdi; }
int k_mod_sec(int i) { return i >= 0 && i < nmod && cikis && mod_uygula(i); }

void k_yaz(const unsigned *px, int adim, int x, int y, int w, int h) {
    if (x < 0 || y < 0 || x + w > W || y + h > H || w <= 0 || h <= 0) return;
    for (int j = 0; j < h; j++) memcpy(golge + (size_t)(y + j) * (size_t)W + x, px + (size_t)j * (size_t)adim, (size_t)w * 4);
    pixman_region32_union_rect(&yeni, &yeni, x, y, (unsigned)w, (unsigned)h);
}
static void kopyala(char *hedef, size_t adim, const pixman_box32_t *b) {
    size_t n = (size_t)(b->x2 - b->x1);
    for (int y = b->y1; y < b->y2; y++) {
        const unsigned *s = golge + (size_t)y * (size_t)W;
        if (olcek == 1) { memcpy(hedef + (size_t)y * adim + (size_t)b->x1 * 4, s + b->x1, n * 4); continue; }
        unsigned *d = (unsigned *)(void *)(hedef + (size_t)(2 * y) * adim);
        for (int x = b->x1; x < b->x2; x++) d[2 * x] = d[2 * x + 1] = s[x];
        memcpy(hedef + (size_t)(2 * y + 1) * adim + (size_t)b->x1 * 8, d + 2 * b->x1, n * 8);
    }
}
static void kare_gonder(void) {
    if (!cikis || !cikis->enabled || kare_yolda || !golge || !pixman_region32_not_empty(&yeni)) return;
    if (oturum && !oturum->active) return;
    struct wlr_output_state st;
    void *veri;
    uint32_t bicim;
    size_t adim;
    int n, k = 0;
    wlr_output_state_init(&st);
    struct wlr_buffer *b = tek && ekranda ? wlr_buffer_lock(ekranda) : tampon_al(&st);
    if (!b) { wlr_output_state_finish(&st); return; }
    while (k < ntampon && tampon[k].b != b) k++;
    if (k == ntampon) { /* bu tampona ilk kez yaziliyor */
        if (ntampon == 4) { pixman_region32_fini(&tampon[0].eski); memmove(tampon, tampon + 1, 3 * sizeof *tampon); k = 3; }
        else ntampon++;
        tampon[k].b = b;
        pixman_region32_init_rect(&tampon[k].eski, 0, 0, (unsigned)W, (unsigned)H);
    }
    for (int i = 0; i < ntampon; i++) pixman_region32_union(&tampon[i].eski, &tampon[i].eski, &yeni);
    if (wlr_buffer_begin_data_ptr_access(b, WLR_BUFFER_DATA_PTR_ACCESS_WRITE, &veri, &bicim, &adim)) {
        const pixman_box32_t *r = pixman_region32_rectangles(&tampon[k].eski, &n);
        for (int i = 0; i < n; i++) kopyala(veri, adim, &r[i]);
        wlr_buffer_end_data_ptr_access(b);
        pixman_region32_clear(&tampon[k].eski);
        if (olcek > 1) pixman_region32_union_rect(&yeni, &yeni, 0, 0, (unsigned)cikis->width, (unsigned)cikis->height);
        wlr_output_state_set_buffer(&st, b);
        wlr_output_state_set_damage(&st, &yeni);
        if (wlr_output_commit_state(cikis, &st)) { kare_yolda = true; kare_hata = 0; ekrana_gecti(b); pixman_region32_clear(&yeni); }
        else {
            if (++kare_hata >= 3) tek = true;
            hepsi_eskidi();
        }
    }
    wlr_buffer_unlock(b);
    wlr_output_state_finish(&st);
}

/* ================= pencereler ================= */
typedef struct {
    struct wl_list link;
    int id, uyg, durum;
    struct wlr_xdg_toplevel *xdg;
    struct wlr_xwayland_surface *x;
    struct wlr_xdg_toplevel_decoration_v1 *sus;
    bool acik, cerceve, bildirildi;
    int gx, gy, w, h;           /* pencere yuzeyinin golgesiz kismi */
    int ex, ey;                 /* icerigin ekrandaki yeri */
    struct wlr_box kat;         /* acik menulerin ekranda kapladigi yer */
    pixman_region32_t hasar;    /* icerige gore */
    struct wl_listener map, unmap, destroy, ad, sinif, sahip, buyut, kucult, tam, tasi, kenar, etkin, birles, ayril, ayar, sekil,
        sus_iste, sus_yok;
} Dis;
static struct wl_list pencereler;   /* Dis.link */
static int son_id;
static struct wlr_box alan = {0, 28, 1920, 1000};

static Dis *bul(int id) {
    Dis *d;
    if (id > 0) wl_list_for_each(d, &pencereler, link) if (d->id == id && d->acik) return d;
    return NULL;
}
static struct wlr_surface *yuzeyi(const Dis *d) { return d->xdg ? d->xdg->base->surface : d->x->surface; }

/* yuzey basina: agactaki son yeri (tasinan ve kaybolan alt yuzeyler icin) */
typedef struct {
    struct wlr_surface *s;
    struct wlr_box kutu;
    int sahip;
    bool girdi;
    struct wl_listener commit, unmap, destroy;
} Yuzey;

static void hasar_bildir(Dis *d) {
    if (d->acik && !d->bildirildi && pixman_region32_not_empty(&d->hasar)) { d->bildirildi = true; ekle(KO_HASAR, d->id); }
}
static void hasar_kutu(Dis *d, const struct wlr_box *b) {
    if (b->width > 0 && b->height > 0) pixman_region32_union_rect(&d->hasar, &d->hasar, b->x, b->y, (unsigned)b->width, (unsigned)b->height);
}
static struct wlr_box birlesim(struct wlr_box a, struct wlr_box b) {
    if (a.width <= 0) return b;
    if (b.width <= 0) return a;
    int x = a.x < b.x ? a.x : b.x, y = a.y < b.y ? a.y : b.y;
    int x1 = a.x + a.width > b.x + b.width ? a.x + a.width : b.x + b.width;
    int y1 = a.y + a.height > b.y + b.height ? a.y + a.height : b.y + b.height;
    return (struct wlr_box){x, y, x1 - x, y1 - y};
}
static void katman_olayi(struct wlr_box b) {
    if (b.width <= 0 || b.height <= 0) return;
    KOlay *o = ekle(KO_KATMAN, 0);
    o->a = b.x; o->b = b.y; o->c = b.width; o->d = b.height;
}
static void kapsa(struct wlr_surface *s, int sx, int sy, void *v) {
    struct wlr_box *b = v;
    *b = birlesim(*b, (struct wlr_box){sx, sy, s->current.width, s->current.height});
}
/* acilir menuler degisti: eski ve yeni yerleri yeniden cizilir */
static void katman_guncelle(Dis *d) {
    struct wlr_box b = {0};
    if (!d->xdg) return;
    wlr_xdg_surface_for_each_popup_surface(d->xdg->base, kapsa, &b);
    if (b.width > 0) { b.x += d->ex - d->gx; b.y += d->ey - d->gy; }
    katman_olayi(birlesim(d->kat, b));
    d->kat = b;
}

typedef struct { Dis *d; struct wlr_surface *degisen; } Agac;
static void agac_gez(struct wlr_surface *s, int sx, int sy, void *v) {
    Agac *a = v;
    Yuzey *y = s->data;
    struct wlr_box b = {sx - a->d->gx, sy - a->d->gy, s->current.width, s->current.height};
    if (!y) return;
    if (!y->girdi && cikis) { y->girdi = true; wlr_surface_send_enter(s, cikis); }
    if (y->sahip != a->d->id || !wlr_box_equal(&b, &y->kutu)) {
        if (y->sahip == a->d->id) hasar_kutu(a->d, &y->kutu);
        hasar_kutu(a->d, &b);
        y->kutu = b;
        y->sahip = a->d->id;
    } else if (s == a->degisen) {
        pixman_region32_t h;
        pixman_region32_init(&h);
        wlr_surface_get_effective_damage(s, &h);
        pixman_region32_translate(&h, b.x, b.y);
        pixman_region32_union(&a->d->hasar, &a->d->hasar, &h);
        pixman_region32_fini(&h);
    }
}
static void geometri(struct wlr_xdg_surface *s, struct wlr_box *b) {
#if SURUM(0, 19)
    *b = s->geometry;
#else
    wlr_xdg_surface_get_geometry(s, b);
#endif
}
/* pencerenin boyu ya da icerigi degisti */
static void pencere_degisti(Dis *d, struct wlr_surface *degisen) {
    if (!d->acik) return;
    struct wlr_box g = {0, 0, yuzeyi(d)->current.width, yuzeyi(d)->current.height};
    if (d->xdg) geometri(d->xdg->base, &g);
    if (g.width <= 0 || g.height <= 0) return;
    if (g.x != d->gx || g.y != d->gy) hasar_kutu(d, &(struct wlr_box){0, 0, g.width, g.height});
    d->gx = g.x;
    d->gy = g.y;
    if (g.width != d->w || g.height != d->h) {
        d->w = g.width;
        d->h = g.height;
        hasar_kutu(d, &(struct wlr_box){0, 0, d->w, d->h});
        KOlay *o = ekle(KO_BOYUT, d->id);
        o->a = d->w;
        o->b = d->h;
    }
    Agac a = {d, degisen};
    wlr_surface_for_each_surface(yuzeyi(d), agac_gez, &a);
    hasar_bildir(d);
}

/* ---- kimlik ve olaylar ---- */
static int surec(const Dis *d) {
    pid_t p = 0;
    if (d->x) return d->x->pid;
    wl_client_get_credentials(wl_resource_get_client(d->xdg->resource), &p, NULL, NULL);
    return p;
}
static void acildi(Dis *d) {
    struct wlr_box g = {0, 0, yuzeyi(d)->current.width, yuzeyi(d)->current.height};
    if (d->xdg) {
        geometri(d->xdg->base, &g);
        /* basligini kendisi cizen uygulamalar (GTK) golge payi birakir; cercevesiz olana TALA baslik verir */
        d->cerceve = d->sus ? d->sus->requested_mode != WLR_XDG_TOPLEVEL_DECORATION_V1_MODE_CLIENT_SIDE
                            : g.x == 0 && g.y == 0 && g.width == yuzeyi(d)->current.width && g.height == yuzeyi(d)->current.height &&
                              strncasecmp(d->xdg->app_id ? d->xdg->app_id : "", "firefox", 7);
    } else d->cerceve = d->x->decorations == WLR_XWAYLAND_SURFACE_DECORATIONS_ALL;
    d->id = ++son_id;
    d->acik = true;
    d->bildirildi = false;
    d->durum = 0;
    d->kat = (struct wlr_box){0};
    d->uyg = k_surec_uyg(surec(d));
    d->gx = g.x;
    d->gy = g.y;
    d->w = g.width;
    d->h = g.height;
    ekle(KO_PENCERE, d->id);
    hasar_kutu(d, &(struct wlr_box){0, 0, d->w, d->h});
    pencere_degisti(d, yuzeyi(d));
}
static void kapandi(Dis *d) {
    if (!d->acik) return;
    katman_olayi(d->kat);
    ekle(KO_KAPANDI, d->id);
    d->acik = false;
    d->id = 0;
}
static void birak_hepsi(Dis *d) {
    struct wl_listener *l[] = {&d->map, &d->unmap, &d->destroy, &d->ad, &d->sinif, &d->sahip, &d->buyut, &d->kucult, &d->tam, &d->tasi,
                               &d->kenar, &d->etkin, &d->birles, &d->ayril, &d->ayar, &d->sekil, &d->sus_iste, &d->sus_yok};
    for (size_t i = 0; i < sizeof l / sizeof *l; i++) BIRAK(*l[i]);
}
static Dis *yeni_dis(void) {
    Dis *d = calloc(1, sizeof *d);
    struct wl_listener *l[] = {&d->map, &d->unmap, &d->destroy, &d->ad, &d->sinif, &d->sahip, &d->buyut, &d->kucult, &d->tam, &d->tasi,
                               &d->kenar, &d->etkin, &d->birles, &d->ayril, &d->ayar, &d->sekil, &d->sus_iste, &d->sus_yok};
    for (size_t i = 0; i < sizeof l / sizeof *l; i++) wl_list_init(&l[i]->link);
    pixman_region32_init(&d->hasar);
    d->uyg = -1;
    wl_list_insert(&pencereler, &d->link);
    return d;
}
static void dis_sil(Dis *d) {
    kapandi(d);
    birak_hepsi(d);
    wl_list_remove(&d->link);
    pixman_region32_fini(&d->hasar);
    free(d);
}
#define OLAY(ad) static void ad(struct wl_listener *l, void *v)
OLAY(d_map) { (void)v; acildi(wl_container_of(l, (Dis *)0, map)); }
OLAY(d_unmap) { (void)v; kapandi(wl_container_of(l, (Dis *)0, unmap)); }
OLAY(d_destroy) { (void)v; Dis *d = wl_container_of(l, d, destroy); d->xdg->base->data = NULL; dis_sil(d); }
OLAY(d_ad) { (void)v; Dis *d = wl_container_of(l, d, ad); if (d->acik) ekle(KO_BASLIK, d->id); }
OLAY(d_sinif) { (void)v; Dis *d = wl_container_of(l, d, sinif); if (d->acik) ekle(KO_BASLIK, d->id); }
OLAY(d_sahip) { (void)v; Dis *d = wl_container_of(l, d, sahip); if (d->acik) ekle(KO_BASLIK, d->id); }
static void yanitla(Dis *d) { if (d->xdg && d->xdg->base->initialized) wlr_xdg_surface_schedule_configure(d->xdg->base); }
OLAY(d_buyut) {
    (void)v;
    Dis *d = wl_container_of(l, d, buyut);
    yanitla(d);
    if (d->acik) ekle(KO_BUYUT, d->id)->a = d->xdg ? d->xdg->requested.maximized : !(d->durum & KD_BUYUK);
}
OLAY(d_kucult) { (void)v; Dis *d = wl_container_of(l, d, kucult); yanitla(d); if (d->acik) ekle(KO_KUCULT, d->id); }
OLAY(d_tam) {
    (void)v;
    Dis *d = wl_container_of(l, d, tam);
    yanitla(d);
    if (d->acik) ekle(KO_TAM, d->id)->a = d->xdg ? d->xdg->requested.fullscreen : d->x->fullscreen;
}
OLAY(d_tasi) { (void)v; Dis *d = wl_container_of(l, d, tasi); if (d->acik) ekle(KO_TASI, d->id); }
OLAY(d_kenar) {
    Dis *d = wl_container_of(l, d, kenar);
    uint32_t e = d->xdg ? ((struct wlr_xdg_toplevel_resize_event *)v)->edges : ((struct wlr_xwayland_resize_event *)v)->edges;
    if (d->acik) ekle(KO_KENAR, d->id)->a = (int)e; /* wlr_edges: ust 1, alt 2, sol 4, sag 8 */
}
OLAY(d_etkin) { (void)v; Dis *d = wl_container_of(l, d, etkin); if (d->acik) ekle(KO_ODAK, d->id); }

/* ---- xdg pencereleri ---- */
OLAY(sus_iste) {
    (void)v;
    Dis *d = wl_container_of(l, d, sus_iste);
    if (d->xdg->base->initialized)
        wlr_xdg_toplevel_decoration_v1_set_mode(d->sus, d->sus->requested_mode == WLR_XDG_TOPLEVEL_DECORATION_V1_MODE_CLIENT_SIDE ?
            WLR_XDG_TOPLEVEL_DECORATION_V1_MODE_CLIENT_SIDE : WLR_XDG_TOPLEVEL_DECORATION_V1_MODE_SERVER_SIDE);
}
OLAY(sus_yok) { (void)v; Dis *d = wl_container_of(l, d, sus_yok); d->sus = NULL; BIRAK(d->sus_iste); BIRAK(d->sus_yok); }
OLAY(yeni_sus) {
    (void)l;
    struct wlr_xdg_toplevel_decoration_v1 *s = v;
    Dis *d = s->toplevel->base->data;
    if (!d) return;
    d->sus = s;
    DINLE(s->events.request_mode, d->sus_iste, sus_iste);
    DINLE(s->events.destroy, d->sus_yok, sus_yok);
    sus_iste(&d->sus_iste, NULL);
}
OLAY(yeni_ust) {
    (void)l;
    struct wlr_xdg_toplevel *t = v;
    Dis *d = yeni_dis();
    d->xdg = t;
    t->base->data = d;
    DINLE(t->base->surface->events.map, d->map, d_map);
    DINLE(t->base->surface->events.unmap, d->unmap, d_unmap);
    DINLE(t->events.destroy, d->destroy, d_destroy);
    DINLE(t->events.set_title, d->ad, d_ad);
    DINLE(t->events.set_app_id, d->sinif, d_sinif);
    DINLE(t->events.set_parent, d->sahip, d_sahip);
    DINLE(t->events.request_maximize, d->buyut, d_buyut);
    DINLE(t->events.request_minimize, d->kucult, d_kucult);
    DINLE(t->events.request_fullscreen, d->tam, d_tam);
    DINLE(t->events.request_move, d->tasi, d_tasi);
    DINLE(t->events.request_resize, d->kenar, d_kenar);
}
static void ilk_ayar(struct wlr_xdg_toplevel *t) {
    Dis *d = t->base->data;
    wlr_xdg_toplevel_set_wm_capabilities(t, WLR_XDG_TOPLEVEL_WM_CAPABILITIES_MAXIMIZE | WLR_XDG_TOPLEVEL_WM_CAPABILITIES_FULLSCREEN |
                                                WLR_XDG_TOPLEVEL_WM_CAPABILITIES_MINIMIZE);
    wlr_xdg_toplevel_set_bounds(t, alan.width - 16, alan.height - 16);
    wlr_xdg_toplevel_set_size(t, 0, 0);
    if (d && d->sus) sus_iste(&d->sus_iste, NULL);
}

/* ---- acilir menuler (xdg_popup) ---- */
typedef struct { struct wlr_xdg_popup *p; struct wl_listener destroy, reposition; } Acilir;
static Dis *popup_sahibi(const struct wlr_xdg_popup *p) {
    for (struct wlr_surface *s = p->parent; s;) {
        struct wlr_xdg_surface *x = wlr_xdg_surface_try_from_wlr_surface(s);
        if (!x) return NULL;
        if (x->role == WLR_XDG_SURFACE_ROLE_TOPLEVEL && x->toplevel) return x->data;
        if (x->role != WLR_XDG_SURFACE_ROLE_POPUP || !x->popup) return NULL;
        s = x->popup->parent;
    }
    return NULL;
}
static void sigdir(struct wlr_xdg_popup *p) { /* menu ekranin kullanilabilir alaninda kalsin */
    Dis *d = popup_sahibi(p);
    if (!d) return;
    struct wlr_box b = {alan.x - d->ex + d->gx, alan.y - d->ey + d->gy, alan.width, alan.height};
    if (d->durum & KD_TAM) b = (struct wlr_box){d->gx, d->gy, W, H};
    wlr_xdg_popup_unconstrain_from_box(p, &b);
}
OLAY(a_destroy) {
    (void)v;
    Acilir *a = wl_container_of(l, a, destroy);
    Dis *d = popup_sahibi(a->p);
    if (d && d->acik) { katman_olayi(d->kat); d->kat = (struct wlr_box){0}; }
    BIRAK(a->destroy);
    BIRAK(a->reposition);
    free(a);
}
OLAY(a_reposition) { (void)v; Acilir *a = wl_container_of(l, a, reposition); sigdir(a->p); }
OLAY(yeni_acilir) {
    (void)l;
    struct wlr_xdg_popup *p = v;
    Acilir *a = calloc(1, sizeof *a);
    a->p = p;
    DINLE(p->events.destroy, a->destroy, a_destroy);
    DINLE(p->events.reposition, a->reposition, a_reposition);
}

/* ================= X11 (Xwayland) ================= */
typedef struct { struct wl_list link; struct wlr_xwayland_surface *x; struct wlr_box kutu; } XMenu; /* cercevesiz: menu, ipucu */
static struct wl_list xmenuler;
static XMenu *xmenu_bul(const struct wlr_xwayland_surface *x) {
    XMenu *m;
    wl_list_for_each(m, &xmenuler, link) if (m->x == x) return m;
    return NULL;
}
static void xmenu_guncelle(XMenu *m) {
    struct wlr_box b = {m->x->x, m->x->y, m->x->surface ? m->x->surface->current.width : 0, m->x->surface ? m->x->surface->current.height : 0};
    katman_olayi(birlesim(m->kutu, b));
    m->kutu = b;
}
OLAY(x_map) {
    (void)v;
    Dis *d = wl_container_of(l, d, map);
    if (!d->x->override_redirect) { acildi(d); return; }
    XMenu *m = calloc(1, sizeof *m);
    m->x = d->x;
    wl_list_insert(xmenuler.prev, &m->link);
    xmenu_guncelle(m);
    if (cikis) wlr_surface_send_enter(d->x->surface, cikis);
}
OLAY(x_unmap) {
    (void)v;
    Dis *d = wl_container_of(l, d, unmap);
    XMenu *m = xmenu_bul(d->x);
    if (m) { katman_olayi(m->kutu); wl_list_remove(&m->link); free(m); }
    kapandi(d);
}
OLAY(x_birles) {
    (void)v;
    Dis *d = wl_container_of(l, d, birles);
    DINLE(d->x->surface->events.map, d->map, x_map);
    DINLE(d->x->surface->events.unmap, d->unmap, x_unmap);
}
OLAY(x_ayril) { (void)v; Dis *d = wl_container_of(l, d, ayril); BIRAK(d->map); BIRAK(d->unmap); }
OLAY(x_destroy) {
    (void)v;
    Dis *d = wl_container_of(l, d, destroy);
    XMenu *m = xmenu_bul(d->x);
    if (m) { katman_olayi(m->kutu); wl_list_remove(&m->link); free(m); }
    d->x->data = NULL;
    dis_sil(d);
}
OLAY(x_ayar) {
    Dis *d = wl_container_of(l, d, ayar);
    struct wlr_xwayland_surface_configure_event *e = v;
    if (d->acik) wlr_xwayland_surface_configure(d->x, (int16_t)d->ex, (int16_t)d->ey, e->width, e->height);
    else wlr_xwayland_surface_configure(d->x, e->x, e->y, e->width, e->height);
    XMenu *m = xmenu_bul(d->x);
    if (m) xmenu_guncelle(m);
}
OLAY(x_sekil) { (void)v; Dis *d = wl_container_of(l, d, sekil); XMenu *m = xmenu_bul(d->x); if (m) xmenu_guncelle(m); }
OLAY(yeni_x) {
    (void)l;
    struct wlr_xwayland_surface *x = v;
    Dis *d = yeni_dis();
    d->x = x;
    x->data = d;
    DINLE(x->events.associate, d->birles, x_birles);
    DINLE(x->events.dissociate, d->ayril, x_ayril);
    DINLE(x->events.destroy, d->destroy, x_destroy);
    DINLE(x->events.request_configure, d->ayar, x_ayar);
    DINLE(x->events.set_geometry, d->sekil, x_sekil);
    DINLE(x->events.set_title, d->ad, d_ad);
    DINLE(x->events.set_class, d->sinif, d_sinif);
    DINLE(x->events.set_parent, d->sahip, d_sahip);
    DINLE(x->events.request_maximize, d->buyut, d_buyut);
    DINLE(x->events.request_minimize, d->kucult, d_kucult);
    DINLE(x->events.request_fullscreen, d->tam, d_tam);
    DINLE(x->events.request_move, d->tasi, d_tasi);
    DINLE(x->events.request_resize, d->kenar, d_kenar);
    DINLE(x->events.request_activate, d->etkin, d_etkin);
}

/* ================= cizim: istemci yuzeyleri TALA'nin tamponlarina ================= */
typedef struct { struct wlr_buffer b; void *veri; size_t adim; } Bellek;
static void bellek_yok(struct wlr_buffer *b) {
#if SURUM(0, 19)
    wlr_buffer_finish(b); /* 0.19'dan beri bunu tamponun sahibi cagirir: yoksa cizici ayni adresteki eski tamponu (eski boyuyla) kullanir */
#endif
    free(wl_container_of(b, (Bellek *)0, b));
}
static bool bellek_ac(struct wlr_buffer *b, uint32_t bayrak, void **veri, uint32_t *bicim, size_t *adim) {
    Bellek *m = wl_container_of(b, m, b);
    (void)bayrak;
    *veri = m->veri;
    *bicim = DRM_FORMAT_ARGB8888;
    *adim = m->adim;
    return true;
}
static void bellek_kapat(struct wlr_buffer *b) { (void)b; }
static const struct wlr_buffer_impl BELLEK = {.destroy = bellek_yok, .begin_data_ptr_access = bellek_ac, .end_data_ptr_access = bellek_kapat};

typedef struct { struct wlr_render_pass *p; Bellek *m; const pixman_region32_t *kirp; int x, y; } Cizim;
static bool cizim_basla(Cizim *c, unsigned *px, int adim, int w, int h, const pixman_region32_t *kirp) {
    c->m = calloc(1, sizeof *c->m);
    c->m->veri = px;
    c->m->adim = (size_t)adim * 4;
    c->kirp = kirp;
    wlr_buffer_init(&c->m->b, &BELLEK, w, h);
    c->p = wlr_renderer_begin_buffer_pass(cizici, &c->m->b, NULL);
    if (!c->p) wlr_buffer_drop(&c->m->b);
    return c->p != NULL;
}
static void cizim_bitir(Cizim *c) {
    wlr_render_pass_submit(c->p);
    wlr_buffer_drop(&c->m->b);
}
static void yuzey_ciz(struct wlr_surface *s, int sx, int sy, void *v) {
    Cizim *c = v;
    struct wlr_texture *t = wlr_surface_get_texture(s);
    if (!t) return;
    struct wlr_render_texture_options o = {
        .texture = t,
        .dst_box = {c->x + sx, c->y + sy, s->current.width, s->current.height},
        .clip = c->kirp,
        .transform = wlr_output_transform_invert(s->current.transform),
    };
    pixman_box32_t hepsi = {0, 0, s->current.width, s->current.height};
    wlr_surface_get_buffer_source_box(s, &o.src_box);
    if (pixman_region32_contains_rectangle(&s->opaque_region, &hepsi) == PIXMAN_REGION_IN) o.blend_mode = WLR_RENDER_BLEND_MODE_NONE;
    wlr_render_pass_add_texture(c->p, &o);
}
int k_ciz(int id, unsigned *mem, int w, int h, int y0, int tam, int kutu[4]) {
    Dis *d = bul(id);
    Cizim c;
    if (!d) return 0;
    pixman_region32_t r;
    pixman_region32_init(&r);
    if (tam) pixman_region32_union_rect(&r, &r, 0, 0, (unsigned)d->w, (unsigned)d->h);
    else pixman_region32_copy(&r, &d->hasar);
    pixman_region32_translate(&r, 0, y0);
    pixman_region32_intersect_rect(&r, &r, 0, y0, (unsigned)w, (unsigned)(h > y0 ? h - y0 : 0));
    pixman_region32_clear(&d->hasar);
    d->bildirildi = false;
    const pixman_box32_t *e = pixman_region32_extents(&r);
    kutu[0] = e->x1; kutu[1] = e->y1; kutu[2] = e->x2 - e->x1; kutu[3] = e->y2 - e->y1;
    int ok = kutu[2] > 0 && kutu[3] > 0 && yuzeyi(d) && cizim_basla(&c, mem, w, w, h, &r);
    if (ok) {
        float a = d->cerceve ? 1 : 0;
        wlr_render_pass_add_rect(c.p, &(struct wlr_render_rect_options){
            .box = {kutu[0], kutu[1], kutu[2], kutu[3]}, .color = {a, a, a, a}, .clip = &r, .blend_mode = WLR_RENDER_BLEND_MODE_NONE});
        c.x = -d->gx;
        c.y = y0 - d->gy;
        wlr_surface_for_each_surface(yuzeyi(d), yuzey_ciz, &c);
        cizim_bitir(&c);
    }
    pixman_region32_fini(&r);
    return ok;
}
static struct wlr_drag_icon *surukleme; /* suruklenen ogenin resmi */
static double fx, fy;                   /* imlecin ekrandaki yeri */
void k_katman_ciz(int id, unsigned *px, int adim, const int k[4], int ox, int oy) {
    Dis *d = id ? bul(id) : NULL;
    XMenu *m;
    Cizim c;
    pixman_region32_t r;
    if (id ? !d || !d->xdg || wl_list_empty(&d->xdg->base->popups) : wl_list_empty(&xmenuler) && !surukleme) return;
    pixman_region32_init_rect(&r, k[0], k[1], (unsigned)k[2], (unsigned)k[3]);
    if (cizim_basla(&c, px, adim, W, H, &r)) {
        if (d) {
            c.x = ox - d->gx;
            c.y = oy - d->gy;
            wlr_xdg_surface_for_each_popup_surface(d->xdg->base, yuzey_ciz, &c);
        } else {
            wl_list_for_each(m, &xmenuler, link) if (m->x->surface) {
                c.x = m->x->x;
                c.y = m->x->y;
                wlr_surface_for_each_surface(m->x->surface, yuzey_ciz, &c);
            }
            if (surukleme && surukleme->surface && surukleme->surface->mapped) {
                c.x = (int)fx;
                c.y = (int)fy;
                wlr_surface_for_each_surface(surukleme->surface, yuzey_ciz, &c);
            }
        }
        cizim_bitir(&c);
    }
    pixman_region32_fini(&r);
}
static struct wlr_surface *xmenu_yuzeyi(double x, double y, double *sx, double *sy) {
    XMenu *m;
    wl_list_for_each_reverse(m, &xmenuler, link) {
        struct wlr_surface *s = m->x->surface ? wlr_surface_surface_at(m->x->surface, x - m->x->x, y - m->x->y, sx, sy) : NULL;
        if (s) return s;
    }
    return NULL;
}
int k_katman_var(int id, int x, int y) {
    double a, b;
    if (!id) return !wl_list_empty(&xmenuler) && xmenu_yuzeyi(x, y, &a, &b) != NULL;
    Dis *d = bul(id);
    return d && d->xdg && !wl_list_empty(&d->xdg->base->popups) &&
           wlr_xdg_surface_popup_surface_at(d->xdg->base, x + d->gx, y + d->gy, &a, &b) != NULL;
}

/* ================= imlec ================= */
static struct wlr_surface *imlec_yuzey;
static struct wl_listener imlec_yok;
static int imlec_hx, imlec_hy, imlec_tur; /* tur: CUR_*, -1 gizli */
static unsigned imlec_px[128 * 128];
static int imlec_w, imlec_h;
static void imlec_oku(void) { /* uygulamanin imlec resmi */
    Cizim c;
    pixman_region32_t r;
    imlec_w = imlec_h = 0;
    if (imlec_yuzey && wlr_surface_has_buffer(imlec_yuzey) && imlec_yuzey->current.width <= 128 && imlec_yuzey->current.height <= 128) {
        int w = imlec_yuzey->current.width, h = imlec_yuzey->current.height;
        memset(imlec_px, 0, sizeof imlec_px);
        pixman_region32_init_rect(&r, 0, 0, (unsigned)w, (unsigned)h);
        if (cizim_basla(&c, imlec_px, w, w, h, &r)) {
            c.x = c.y = 0;
            yuzey_ciz(imlec_yuzey, 0, 0, &c);
            cizim_bitir(&c);
            imlec_w = w;
            imlec_h = h;
        }
        pixman_region32_fini(&r);
    }
    ekle(KO_IMLEC, 0);
}
static void imlec_yuzey_sec(struct wlr_surface *s);
OLAY(imlec_yok_) { (void)l; (void)v; imlec_yuzey_sec(NULL); }
static void imlec_yuzey_sec(struct wlr_surface *s) {
    if (imlec_yuzey) BIRAK(imlec_yok);
    imlec_yuzey = s;
    if (s) DINLE(s->events.destroy, imlec_yok, imlec_yok_);
}
OLAY(imlec_iste) {
    (void)l;
    struct wlr_seat_pointer_request_set_cursor_event *e = v;
    if (e->seat_client != koltuk->pointer_state.focused_client) return;
    imlec_yuzey_sec(e->surface);
    imlec_hx = e->hotspot_x;
    imlec_hy = e->hotspot_y;
    imlec_tur = e->surface ? 0 : -1;
    imlec_oku();
}
OLAY(imlec_sekli) {
    (void)l;
    struct wlr_cursor_shape_manager_v1_request_set_shape_event *e = v;
    if (e->device_type != WLR_CURSOR_SHAPE_MANAGER_V1_DEVICE_TYPE_POINTER || e->seat_client != koltuk->pointer_state.focused_client) return;
    static const struct { const char *ad; int tur; } T[] = {
        {"text", 1}, {"vertical-text", 1}, {"pointer", 2}, {"grab", 2}, {"grabbing", 2}, {"n-resize", 3}, {"s-resize", 3}, {"ns-resize", 3},
        {"row-resize", 3}, {"e-resize", 4}, {"w-resize", 4}, {"ew-resize", 4}, {"col-resize", 4}, {"nw-resize", 5}, {"se-resize", 5},
        {"nwse-resize", 5}, {"ne-resize", 6}, {"sw-resize", 6}, {"nesw-resize", 6}};
    const char *ad = wlr_cursor_shape_v1_name(e->shape);
    imlec_yuzey_sec(NULL);
    imlec_w = imlec_tur = 0;
    for (size_t i = 0; i < sizeof T / sizeof *T; i++) if (!strcmp(ad, T[i].ad)) imlec_tur = T[i].tur;
    ekle(KO_IMLEC, 0);
}
const unsigned *k_imlec(int *w, int *h, int *hx, int *hy, int *tur) {
    *w = imlec_w; *h = imlec_h; *hx = imlec_hx; *hy = imlec_hy; *tur = imlec_tur;
    return imlec_w ? imlec_px : NULL;
}

/* ================= yuzeyler ================= */
OLAY(y_commit) {
    (void)v;
    Yuzey *y = wl_container_of(l, y, commit);
    struct wlr_surface *s = y->s, *kok = wlr_surface_get_root_surface(s);
    struct wlr_xdg_surface *x = wlr_xdg_surface_try_from_wlr_surface(kok);
    if (!wl_list_empty(&s->current.frame_callback_list)) geri_cagri = true;
    if (s == imlec_yuzey) { imlec_hx -= s->current.dx; imlec_hy -= s->current.dy; imlec_oku(); return; }
    if (x && x->role == WLR_XDG_SURFACE_ROLE_TOPLEVEL && x->toplevel) {
        if (s == kok && x->initial_commit) { ilk_ayar(x->toplevel); return; }
        if (x->data) pencere_degisti(x->data, s);
        return;
    }
    if (x && x->role == WLR_XDG_SURFACE_ROLE_POPUP && x->popup) {
        if (s == kok && x->initial_commit) { sigdir(x->popup); wlr_xdg_surface_schedule_configure(x); return; }
        Dis *d = popup_sahibi(x->popup);
        if (!y->girdi && cikis) { y->girdi = true; wlr_surface_send_enter(s, cikis); }
        if (d && d->acik) katman_guncelle(d);
        return;
    }
    struct wlr_xwayland_surface *xs = xw ? wlr_xwayland_surface_try_from_wlr_surface(kok) : NULL;
    if (xs) {
        XMenu *m = xmenu_bul(xs);
        if (m) xmenu_guncelle(m);
        else if (xs->data) pencere_degisti(xs->data, s);
    } else if (surukleme && surukleme->surface == kok) katman_olayi((struct wlr_box){(int)fx, (int)fy, kok->current.width, kok->current.height});
}
OLAY(y_unmap) { /* kaybolan alt yuzeyin yeri yeniden cizilir */
    (void)v;
    Yuzey *y = wl_container_of(l, y, unmap);
    Dis *d = bul(y->sahip);
    if (d) { hasar_kutu(d, &y->kutu); hasar_bildir(d); }
    y->sahip = 0;
    struct wlr_xdg_popup *p = wlr_xdg_popup_try_from_wlr_surface(y->s);
    if (p && (d = popup_sahibi(p)) && d->acik) katman_guncelle(d);
}
OLAY(y_destroy) { (void)v; Yuzey *y = wl_container_of(l, y, destroy); BIRAK(y->commit); BIRAK(y->unmap); BIRAK(y->destroy); y->s->data = NULL; free(y); }
OLAY(yeni_yuzey) {
    (void)l;
    struct wlr_surface *s = v;
    Yuzey *y = calloc(1, sizeof *y);
    y->s = s;
    s->data = y;
    DINLE(s->events.commit, y->commit, y_commit);
    DINLE(s->events.unmap, y->unmap, y_unmap);
    DINLE(s->events.destroy, y->destroy, y_destroy);
}

/* istemcilere "kareniz gosterildi, yenisini cizebilirsiniz" */
static void cagri(struct wlr_surface *s, int sx, int sy, void *t) { (void)sx; (void)sy; wlr_surface_send_frame_done(s, t); }
static void cagrilari_yanitla(void) {
    struct timespec t;
    Dis *d;
    XMenu *m;
    clock_gettime(CLOCK_MONOTONIC, &t);
    wl_list_for_each(d, &pencereler, link) if (d->acik && !(d->durum & KD_GIZLI) && yuzeyi(d)) {
        wlr_surface_for_each_surface(yuzeyi(d), cagri, &t);
        if (d->xdg) wlr_xdg_surface_for_each_popup_surface(d->xdg->base, cagri, &t);
    }
    wl_list_for_each(m, &xmenuler, link) if (m->x->surface) wlr_surface_for_each_surface(m->x->surface, cagri, &t);
    if (imlec_yuzey) wlr_surface_send_frame_done(imlec_yuzey, &t);
    if (surukleme && surukleme->surface) wlr_surface_send_frame_done(surukleme->surface, &t);
    geri_cagri = false;
    son_cagri = k_us();
}
OLAY(kare_geldi) { (void)l; (void)v; kare_yolda = false; if (geri_cagri) cagrilari_yanitla(); }

/* ================= TALA'dan pencere istekleri ================= */
int k_pencere(int id, KPencere *o) {
    Dis *d = bul(id);
    if (!d) return 0;
    memset(o, 0, sizeof *o);
    o->w = d->w;
    o->h = d->h;
    o->cerceve = d->cerceve;
    o->uyg = d->uyg;
    const char *ad = d->xdg ? d->xdg->title : d->x->title, *si = d->xdg ? d->xdg->app_id : d->x->class;
    snprintf(o->baslik, sizeof o->baslik, "%s", ad ? ad : "");
    snprintf(o->sinif, sizeof o->sinif, "%s", si ? si : "");
    if (d->xdg) {
        o->min_w = d->xdg->current.min_width;
        o->min_h = d->xdg->current.min_height;
        o->sabit = d->xdg->current.max_width && d->xdg->current.max_width == d->xdg->current.min_width &&
                   d->xdg->current.max_height == d->xdg->current.min_height;
        if (d->xdg->parent && d->xdg->parent->base->data) o->ust = ((Dis *)d->xdg->parent->base->data)->id;
    } else {
        xcb_size_hints_t *b = d->x->size_hints;
        if (b && (b->flags & XCB_ICCCM_SIZE_HINT_P_MIN_SIZE)) { o->min_w = b->min_width; o->min_h = b->min_height; }
        o->sabit = b && (b->flags & XCB_ICCCM_SIZE_HINT_P_MIN_SIZE) && (b->flags & XCB_ICCCM_SIZE_HINT_P_MAX_SIZE) &&
                   b->min_width == b->max_width && b->min_height == b->max_height && b->max_width > 0;
        if (d->x->parent && d->x->parent->data) o->ust = ((Dis *)d->x->parent->data)->id;
    }
    return 1;
}
void k_boyut(int id, int w, int h) {
    Dis *d = bul(id);
    if (!d || w <= 0 || h <= 0) return;
    if (d->xdg) wlr_xdg_toplevel_set_size(d->xdg, w, h);
    else wlr_xwayland_surface_configure(d->x, (int16_t)d->ex, (int16_t)d->ey, (uint16_t)w, (uint16_t)h);
    if (w == d->w && h == d->h) { KOlay *o = ekle(KO_BOYUT, id); o->a = w; o->b = h; }
}
void k_konum(int id, int x, int y) {
    Dis *d = bul(id);
    if (!d || (d->ex == x && d->ey == y)) return;
    d->ex = x;
    d->ey = y;
    if (d->x) wlr_xwayland_surface_configure(d->x, (int16_t)x, (int16_t)y, d->x->width, d->x->height);
    if (d->kat.width) katman_guncelle(d);
}
void k_durum(int id, int b) {
    Dis *d = bul(id);
    if (!d) return;
    d->durum = b;
    if (d->xdg) {
        wlr_xdg_toplevel_set_activated(d->xdg, b & KD_ETKIN);
        wlr_xdg_toplevel_set_maximized(d->xdg, b & KD_BUYUK);
        wlr_xdg_toplevel_set_fullscreen(d->xdg, b & KD_TAM);
        wlr_xdg_toplevel_set_suspended(d->xdg, b & KD_GIZLI);
    } else {
        wlr_xwayland_surface_activate(d->x, b & KD_ETKIN);
#if SURUM(0, 19)
        wlr_xwayland_surface_set_maximized(d->x, b & KD_BUYUK, b & KD_BUYUK);
#else
        wlr_xwayland_surface_set_maximized(d->x, b & KD_BUYUK);
#endif
        wlr_xwayland_surface_set_fullscreen(d->x, b & KD_TAM);
        wlr_xwayland_surface_set_minimized(d->x, b & KD_GIZLI);
        if (b & KD_ETKIN) wlr_xwayland_surface_restack(d->x, NULL, XCB_STACK_MODE_ABOVE);
    }
    geri_cagri = true;
}
void k_kapat(int id) {
    Dis *d = bul(id);
    if (!d) return;
    if (d->xdg) wlr_xdg_toplevel_send_close(d->xdg);
    else wlr_xwayland_surface_close(d->x);
}
void k_zorla(int id) {
    Dis *d = bul(id);
    if (d && surec(d) > 1) kill(surec(d), SIGKILL);
}
void k_unut(int id) { k_kapat(id); }
void k_alan_bildir(int x, int y, int w, int h) {
    alan = (struct wlr_box){x, y, w, h};
    if (xw && xw->xwm) wlr_xwayland_set_workareas(xw, &alan, 1);
}

/* ================= klavye ================= */
static const struct wlr_keyboard_impl SANAL = {.name = "tala"};
static struct wlr_keyboard sanal; /* menulerden gelen kisayollar ve denemeler icin */
typedef struct { struct wl_list link; struct wlr_keyboard *k; struct wl_listener key, mod, destroy; } Klavye;
static struct wl_list klavyeler;
static struct xkb_context *xkb;
static struct xkb_keymap *duzen;
static int hedef;                  /* tuslarin gittigi pencere; 0: TALA */
static unsigned char istemcide[768]; /* basildigi pencereye gonderilen tuslar: birakilinca da oraya */
static struct { int kod, sayi; k64 t; struct wlr_keyboard *k; } tekrar;
static int tekrar_hiz = 30, tekrar_ms = 420;
static int bas_ctrl, bas_shift, bas_alt, bas_cmd;

static const char US0[] = "\0\0331234567890-=\b\tqwertyuiop[]\r\0asdfghjkl;'`\0\\zxcvbnm,./\0*\0 ";
static const char US1[] = "\0\033!@#$%^&*()_+\b\tQWERTYUIOP{}\r\0ASDFGHJKL:\"~\0|ZXCVBNM<>?\0*\0 ";
static int us_harf(int kod, bool shift) {
    static const char TK[] = "789-456+1230."; /* 71..83 */
    if (kod < (int)sizeof US0 - 1) return kod == 1 ? 0 : (unsigned char)(shift ? US1 : US0)[kod];
    if (kod >= 71 && kod <= 83) return TK[kod - 71];
    return kod == 96 ? 13 : kod == 98 ? '/' : kod == 86 ? (shift ? '>' : '<') : 0;
}
static int tarama(int kod) { /* UEFI tarama kodu */
    switch (kod) {
    case 1: return 0x17; case 103: return 1; case 108: return 2; case 106: return 3; case 105: return 4;
    case 102: return 5; case 107: return 6; case 110: return 7; case 111: return 8; case 104: return 9; case 109: return 10;
    case 87: return 0x15; case 88: case 99: return 0x16;
    }
    return kod >= 59 && kod <= 68 ? 0x0B + kod - 59 : 0;
}
static bool degistirici(int kod) {
    return kod == 29 || kod == 97 || kod == 42 || kod == 54 || kod == 56 || kod == 100 || kod == 125 || kod == 126 || kod == 58 || kod == 69 || kod == 70;
}
/* bir Linux penceresi ondeyken de TALA'ya ait olan kisayollar */
static bool tala_tusu(int kod) {
    bool cmd = bas_ctrl || bas_cmd;
    if (kod == 57) return cmd && !bas_shift;                 /* Spotlight */
    if (kod == 15) return cmd || bas_alt;                    /* uygulama degistir */
    if (kod == 1) return (bas_ctrl && bas_shift) || (cmd && bas_alt); /* Gorev Yoneticisi: Ctrl+Shift+Esc, ⌥⌘Esc */
    if (kod == 111) return bas_ctrl && bas_alt;              /* Ctrl+Alt+Del */
    if (kod == 61 || kod == 62 || kod == 87 || kod == 88 || kod == 99) return !cmd && !bas_alt; /* F3 F4 F11 F12 */
    if (bas_ctrl && bas_alt) return kod == 28 || kod == 19 || kod == 48 || kod == 33 || kod == 103 || kod == 105 || kod == 106 || kod == 108;
    return bas_cmd && (kod == 16 || kod == 50 || kod == 35 || kod == 38 || kod == 41 || (kod == 4 && bas_shift)); /* Q M H L ` 3 */
}
static void talaya(struct wlr_keyboard *k, int kod, int yineleme) {
    KOlay *o = ekle(KO_TUS, 0);
    xkb_keysym_t s = xkb_state_key_get_one_sym(k->xkb_state, (xkb_keycode_t)kod + 8);
    uint32_t u = xkb_keysym_to_utf32(s);
    int raw = us_harf(kod, bas_shift);
    o->a = tarama(kod);
    o->x = yineleme;
    o->c = o->a ? 0 : raw;
    o->b = o->a ? 0 : raw == 13 || raw == 8 || raw == 9 ? raw : u >= 32 && u != 127 && u < 0x10000 ? (int)u : 0;
    o->d = (bas_shift ? KM_SHIFT : 0) | (bas_ctrl ? KM_CTRL : 0) | (bas_alt ? KM_ALT : 0) | (bas_cmd ? KM_CMD : 0);
}
static void tus(struct wlr_keyboard *k, int kod, bool basili, uint32_t t) {
    if (kod < 0 || kod >= (int)sizeof istemcide) return;
    int *m = kod == 29 || kod == 97 ? &bas_ctrl : kod == 42 || kod == 54 ? &bas_shift : kod == 56 ? &bas_alt : kod == 125 || kod == 126 ? &bas_cmd : NULL;
    if (m) {
        *m = basili;
        if (!basili && !bas_ctrl && !bas_alt && !bas_cmd) ekle(KO_BIRAK, 0); /* uygulama degistirici secimi */
    }
    if (tekrar.kod == kod || basili) tekrar.kod = 0;
    if (!basili) {
        if (istemcide[kod]) { wlr_seat_set_keyboard(koltuk, k); wlr_seat_keyboard_notify_key(koltuk, t, (uint32_t)kod, WL_KEYBOARD_KEY_STATE_RELEASED); }
        istemcide[kod] = 0;
        return;
    }
    if (hedef && !tala_tusu(kod)) {
        istemcide[kod] = 1;
        wlr_seat_set_keyboard(koltuk, k);
        wlr_seat_keyboard_notify_key(koltuk, t, (uint32_t)kod, WL_KEYBOARD_KEY_STATE_PRESSED);
        return;
    }
    if (degistirici(kod)) return;
    talaya(k, kod, 0);
    tekrar.kod = kod;
    tekrar.k = k;
    tekrar.t = k_us() + (k64)tekrar_ms * 1000;
}
static void tekrar_isle(void) {
    if (!tekrar.kod || k_us() < tekrar.t) return;
    wl_event_loop_dispatch(dongu, 0); /* uzun suren bir kareden sonra: tus coktan birakilmis olabilir */
    if (!tekrar.kod || k_us() < tekrar.t) return;
    if (hedef) { tekrar.kod = 0; return; }
    talaya(tekrar.k, tekrar.kod, 1);
    tekrar.t = k_us() + 1000000u / (unsigned)tekrar_hiz;
}
OLAY(klavye_tus) {
    Klavye *k = wl_container_of(l, k, key);
    struct wlr_keyboard_key_event *e = v;
    tus(k->k, (int)e->keycode, e->state == WL_KEYBOARD_KEY_STATE_PRESSED, e->time_msec);
}
OLAY(klavye_mod) {
    (void)v;
    Klavye *k = wl_container_of(l, k, mod);
    if (!hedef) return;
    wlr_seat_set_keyboard(koltuk, k->k);
    wlr_seat_keyboard_notify_modifiers(koltuk, &k->k->modifiers);
}
OLAY(klavye_yok) {
    (void)v;
    Klavye *k = wl_container_of(l, k, destroy);
    if (tekrar.k == k->k) tekrar.kod = 0;
    BIRAK(k->key); BIRAK(k->mod); BIRAK(k->destroy);
    wl_list_remove(&k->link);
    free(k);
    wlr_seat_set_keyboard(koltuk, &sanal);
}
static void klavye_ekle(struct wlr_keyboard *w) {
    Klavye *k = calloc(1, sizeof *k);
    k->k = w;
    if (duzen) wlr_keyboard_set_keymap(w, duzen);
    wlr_keyboard_set_repeat_info(w, tekrar_hiz, tekrar_ms);
    DINLE(w->events.key, k->key, klavye_tus);
    DINLE(w->events.modifiers, k->mod, klavye_mod);
    DINLE(w->base.events.destroy, k->destroy, klavye_yok);
    wl_list_insert(&klavyeler, &k->link);
    wlr_seat_set_keyboard(koltuk, w);
}
void k_tekrar(int hiz, int ms) {
    Klavye *k;
    tekrar_hiz = hiz;
    tekrar_ms = ms;
    wl_list_for_each(k, &klavyeler, link) wlr_keyboard_set_repeat_info(k->k, hiz, ms);
}
void k_duzen(int kb) {
    /* Command (Win) tusu uygulamalarda Ctrl gibi calisir: Mac'teki kisayollar aynen */
    struct xkb_rule_names n = {.rules = "evdev", .model = "pc105", .layout = kb == 1 ? "us" : "tr", .variant = kb == 2 ? "f" : "", .options = "altwin:ctrl_win"};
    struct xkb_keymap *y = xkb_keymap_new_from_names(xkb, &n, XKB_KEYMAP_COMPILE_NO_FLAGS);
    Klavye *k;
    if (!y) return;
    xkb_keymap_unref(duzen);
    duzen = y;
    wl_list_for_each(k, &klavyeler, link) wlr_keyboard_set_keymap(k->k, duzen);
}
void k_klavye(int id) {
    Dis *d = bul(id);
    if (!d) id = 0;
    if (id == hedef) return;
    hedef = id;
    memset(istemcide, 0, sizeof istemcide);
    if (!d) { wlr_seat_keyboard_notify_clear_focus(koltuk); return; }
    struct wlr_keyboard *k = wlr_seat_get_keyboard(koltuk);
    if (k) wlr_seat_keyboard_notify_enter(koltuk, yuzeyi(d), k->keycodes, k->num_keycodes, &k->modifiers);
}
void k_kisayol(int id, int kod, int m) {
    Dis *d = bul(id);
    if (!d) return;
    struct wlr_keyboard *once = wlr_seat_get_keyboard(koltuk);
    struct wlr_keyboard_modifiers bos = {0}, mod_ = {0};
    if (m & KM_CTRL) mod_.depressed |= WLR_MODIFIER_CTRL;
    if (m & KM_SHIFT) mod_.depressed |= WLR_MODIFIER_SHIFT;
    if (m & KM_ALT) mod_.depressed |= WLR_MODIFIER_ALT;
    if (once) mod_.group = once->modifiers.group;
    wlr_seat_keyboard_enter(koltuk, yuzeyi(d), NULL, 0, &bos);
    wlr_seat_keyboard_send_modifiers(koltuk, &mod_);
    wlr_seat_keyboard_send_key(koltuk, ms(), (uint32_t)kod, WL_KEYBOARD_KEY_STATE_PRESSED);
    wlr_seat_keyboard_send_key(koltuk, ms(), (uint32_t)kod, WL_KEYBOARD_KEY_STATE_RELEASED);
    wlr_seat_keyboard_send_modifiers(koltuk, once ? &once->modifiers : &bos);
    if (hedef != id) hedef = 0; /* TALA odagi yeniden bildirir */
}

/* ================= fare ================= */
typedef struct { struct wlr_pointer *p; struct wl_listener goreli, mutlak, dugme, teker, destroy; } Fare;
static int dugme_no(uint32_t b) { return b == 0x110 ? 1 : b == 0x111 ? 2 : b == 0x112 ? 3 : b == 0x113 || b == 0x116 ? 4 : b == 0x114 || b == 0x115 ? 5 : 0; }
OLAY(fare_goreli) { (void)l; struct wlr_pointer_motion_event *e = v; KOlay *o = ekle(KO_FARE_G, 0); o->x = e->delta_x; o->y = e->delta_y; }
OLAY(fare_mutlak) { (void)l; struct wlr_pointer_motion_absolute_event *e = v; KOlay *o = ekle(KO_FARE, 0); o->x = e->x; o->y = e->y; }
OLAY(fare_dugme) {
    (void)l;
    struct wlr_pointer_button_event *e = v;
    int n = dugme_no(e->button);
    if (!n) return;
    KOlay *o = ekle(KO_DUGME, 0);
    o->a = n;
    o->b = e->state == WL_POINTER_BUTTON_STATE_PRESSED;
}
OLAY(fare_teker) {
    (void)l;
    struct wlr_pointer_axis_event *e = v;
    KOlay *o = ekle(KO_TEKER, 0);
    if (e->orientation == WL_POINTER_AXIS_VERTICAL_SCROLL) { o->y = e->delta; o->b = e->delta_discrete; }
    else { o->x = e->delta; o->a = e->delta_discrete; }
    o->c = e->source == WL_POINTER_AXIS_SOURCE_WHEEL ? 0 : e->source == WL_POINTER_AXIS_SOURCE_FINGER ? 1 : 2;
}
OLAY(fare_yok) {
    (void)v;
    Fare *f = wl_container_of(l, f, destroy);
    BIRAK(f->goreli); BIRAK(f->mutlak); BIRAK(f->dugme); BIRAK(f->teker); BIRAK(f->destroy);
    free(f);
}
/* dizustu bilgisayarlarin dokunmatik yuzeyi, macOS gibi: dokununca tiklar, iki parmak sag tustur, yazarken kapanir */
static void dokunmatik_ayarla(struct wlr_input_device *g) {
#ifdef TALA_LIBINPUT
    struct libinput_device *c = wlr_input_device_is_libinput(g) ? wlr_libinput_get_device_handle(g) : NULL;
    if (!c || libinput_device_config_tap_get_finger_count(c) <= 0) return;
    libinput_device_config_tap_set_enabled(c, LIBINPUT_CONFIG_TAP_ENABLED);
    libinput_device_config_tap_set_button_map(c, LIBINPUT_CONFIG_TAP_MAP_LRM);
    libinput_device_config_tap_set_drag_enabled(c, LIBINPUT_CONFIG_DRAG_ENABLED);
    if (libinput_device_config_click_get_methods(c) & LIBINPUT_CONFIG_CLICK_METHOD_CLICKFINGER)
        libinput_device_config_click_set_method(c, LIBINPUT_CONFIG_CLICK_METHOD_CLICKFINGER);
    if (libinput_device_config_dwt_is_available(c)) libinput_device_config_dwt_set_enabled(c, LIBINPUT_CONFIG_DWT_ENABLED);
#else
    (void)g;
#endif
}
OLAY(girdi_geldi) {
    (void)l;
    struct wlr_input_device *g = v;
    if (g->type == WLR_INPUT_DEVICE_KEYBOARD) klavye_ekle(wlr_keyboard_from_input_device(g));
    if (g->type != WLR_INPUT_DEVICE_POINTER) return;
    dokunmatik_ayarla(g);
    Fare *f = calloc(1, sizeof *f);
    f->p = wlr_pointer_from_input_device(g);
    DINLE(f->p->events.motion, f->goreli, fare_goreli);
    DINLE(f->p->events.motion_absolute, f->mutlak, fare_mutlak);
    DINLE(f->p->events.button, f->dugme, fare_dugme);
    DINLE(f->p->events.axis, f->teker, fare_teker);
    DINLE(g->events.destroy, f->destroy, fare_yok);
}
static double kayma_x, kayma_y; /* basili tutulurken: ekran konumu - yuzey konumu */
void k_ustunde(int id, int x, int y) {
    double sx = 0, sy = 0, ekx = x, eky = y;
    struct wlr_surface *s = NULL;
    Dis *d = bul(id);
    static int sid, sx0, sy0;
    if (d) { ekx += d->ex; eky += d->ey; }
    if (id && surukleme && ((int)ekx != (int)fx || (int)eky != (int)fy)) {
        int w = surukleme->surface->current.width, h = surukleme->surface->current.height;
        katman_olayi((struct wlr_box){(int)fx, (int)fy, w, h});
        katman_olayi((struct wlr_box){(int)ekx, (int)eky, w, h});
    }
    if (id) { fx = ekx; fy = eky; }
    if (koltuk->pointer_state.button_count && koltuk->pointer_state.focused_surface && !koltuk->drag) {
        if (!id) return; /* dugme basiliyken odak degismez, imlec disari cikabilir */
        if (id == sid && x == sx0 && y == sy0) return;
        wlr_seat_pointer_notify_motion(koltuk, ms(), ekx - kayma_x, eky - kayma_y);
        wlr_seat_pointer_notify_frame(koltuk);
        sid = id; sx0 = x; sy0 = y;
        return;
    }
    if (id < 0) s = xmenu_yuzeyi(x, y, &sx, &sy);
    else if (d && d->xdg) s = wlr_xdg_surface_surface_at(d->xdg->base, x + d->gx, y + d->gy, &sx, &sy);
    else if (d && d->x->surface) s = wlr_surface_surface_at(d->x->surface, x, y, &sx, &sy);
    if (!s) {
        if (koltuk->pointer_state.focused_surface) { wlr_seat_pointer_notify_clear_focus(koltuk); imlec_yuzey_sec(NULL); imlec_w = imlec_tur = 0; }
        sid = 0;
        return;
    }
    kayma_x = ekx - sx;
    kayma_y = eky - sy;
    bool ayni = s == koltuk->pointer_state.focused_surface;
    if (ayni && id == sid && x == sx0 && y == sy0) return;
    if (!ayni && (!koltuk->pointer_state.focused_surface ||
                  wl_resource_get_client(koltuk->pointer_state.focused_surface->resource) != wl_resource_get_client(s->resource))) {
        imlec_yuzey_sec(NULL); /* yeni uygulama kendi imlecini secene kadar ok */
        imlec_w = imlec_tur = 0;
        ekle(KO_IMLEC, 0);
    }
    wlr_seat_pointer_notify_enter(koltuk, s, sx, sy);
    wlr_seat_pointer_notify_motion(koltuk, ms(), sx, sy);
    wlr_seat_pointer_notify_frame(koltuk);
    sid = id; sx0 = x; sy0 = y;
}
void k_dugme(int b, int basili) {
    static const uint32_t K[] = {0, 0x110, 0x111, 0x112, 0x113, 0x114};
    if (b < 1 || b > 5) return;
    wlr_seat_pointer_notify_button(koltuk, ms(), K[b], basili ? WL_POINTER_BUTTON_STATE_PRESSED : WL_POINTER_BUTTON_STATE_RELEASED);
    wlr_seat_pointer_notify_frame(koltuk);
}
void k_teker(const KOlay *o, int ters) {
    int k = ters ? -1 : 1;
    enum wl_pointer_axis_source s = o->c == 0 ? WL_POINTER_AXIS_SOURCE_WHEEL : o->c == 1 ? WL_POINTER_AXIS_SOURCE_FINGER : WL_POINTER_AXIS_SOURCE_CONTINUOUS;
    if (o->y != 0 || o->b || !(o->x != 0 || o->a))
        wlr_seat_pointer_notify_axis(koltuk, ms(), WL_POINTER_AXIS_VERTICAL_SCROLL, o->y * k, o->b * k, s, WL_POINTER_AXIS_RELATIVE_DIRECTION_IDENTICAL);
    if (o->x != 0 || o->a)
        wlr_seat_pointer_notify_axis(koltuk, ms(), WL_POINTER_AXIS_HORIZONTAL_SCROLL, o->x, o->a, s, WL_POINTER_AXIS_RELATIVE_DIRECTION_IDENTICAL);
    wlr_seat_pointer_notify_frame(koltuk);
}
void k_menuleri_kapat(void) {
    if (wlr_seat_pointer_has_grab(koltuk)) wlr_seat_pointer_end_grab(koltuk);
    if (wlr_seat_keyboard_has_grab(koltuk)) wlr_seat_keyboard_end_grab(koltuk);
}

/* ================= pano ve surukleme ================= */
static char *pano;
typedef struct { struct wlr_data_source k; char *metin; } Kaynak;
static void kaynak_gonder(struct wlr_data_source *s, const char *tur, int32_t fd) {
    Kaynak *k = wl_container_of(s, k, k);
    const char *p = k->metin;
    size_t n = strlen(p);
    (void)tur;
    while (n) { /* en cok 24 KB: borunun tamponuna sigar */
        ssize_t r = write(fd, p, n);
        if (r <= 0) break;
        p += r;
        n -= (size_t)r;
    }
    close(fd);
}
static void kaynak_yok(struct wlr_data_source *s) { Kaynak *k = wl_container_of(s, k, k); free(k->metin); free(k); }
static const struct wlr_data_source_impl KAYNAK = {.send = kaynak_gonder, .destroy = kaynak_yok};
static const char *const METIN_TURU[] = {"text/plain;charset=utf-8", "UTF8_STRING", "text/plain", "TEXT", "STRING"};
void k_pano_yaz(const char *s) {
    Kaynak *k = calloc(1, sizeof *k);
    wlr_data_source_init(&k->k, &KAYNAK);
    k->metin = strdup(s);
    for (size_t i = 0; i < 5; i++) *(char **)wl_array_add(&k->k.mime_types, sizeof(char *)) = strdup(METIN_TURU[i]);
    wlr_seat_set_selection(koltuk, &k->k, wl_display_next_serial(gosterim));
}
const char *k_pano_oku(void) { return pano ? pano : ""; }
typedef struct { int fd; struct wl_event_source *s; char *b; size_t n; } Okuma;
static Okuma *okuma;
static void okuma_bitir(bool tamam) {
    if (tamam) { free(pano); pano = okuma->b; ekle(KO_PANO, 0); }
    else free(okuma->b);
    wl_event_source_remove(okuma->s);
    close(okuma->fd);
    free(okuma);
    okuma = NULL;
}
static int pano_geldi(int fd, uint32_t m, void *v) {
    char t[4096];
    (void)m; (void)v;
    ssize_t r = read(fd, t, sizeof t);
    if (r > 0) {
        if (okuma->n + (size_t)r > 1 << 20) { okuma_bitir(false); return 0; }
        okuma->b = realloc(okuma->b, okuma->n + (size_t)r + 1);
        memcpy(okuma->b + okuma->n, t, (size_t)r);
        okuma->b[okuma->n += (size_t)r] = 0;
    } else if (r == 0 || errno != EAGAIN) okuma_bitir(r == 0 && okuma->n);
    return 0;
}
static void pano_iste(struct wlr_data_source *s) {
    char **m;
    const char *tur = NULL;
    int f[2];
    for (size_t i = 0; i < 5 && !tur; i++)
        wl_array_for_each(m, &s->mime_types) if (!strcmp(*m, METIN_TURU[i])) tur = *m;
    if (!tur || pipe2(f, O_CLOEXEC | O_NONBLOCK)) return;
    if (okuma) okuma_bitir(false);
    okuma = calloc(1, sizeof *okuma);
    okuma->fd = f[0];
    okuma->s = wl_event_loop_add_fd(dongu, f[0], WL_EVENT_READABLE | WL_EVENT_HANGUP, pano_geldi, NULL);
    fcntl(f[1], F_SETFL, 0);
    wlr_data_source_send(s, tur, f[1]);
}
OLAY(pano_secildi) {
    (void)l;
    struct wlr_seat_request_set_selection_event *e = v;
    wlr_seat_set_selection(koltuk, e->source, e->serial);
    if (e->source && e->source->impl != &KAYNAK) pano_iste(e->source);
}
OLAY(birincil_secildi) { (void)l; struct wlr_seat_request_set_primary_selection_event *e = v; wlr_seat_set_primary_selection(koltuk, e->source, e->serial); }
OLAY(surukle_iste) {
    (void)l;
    struct wlr_seat_request_start_drag_event *e = v;
    if (wlr_seat_validate_pointer_grab_serial(koltuk, e->origin, e->serial)) wlr_seat_start_pointer_drag(koltuk, e->drag, e->serial);
    else wlr_data_source_destroy(e->drag->source);
}
static struct wl_listener simge_yok;
OLAY(simge_yok_) {
    (void)l; (void)v;
    katman_olayi((struct wlr_box){(int)fx, (int)fy, surukleme->surface->current.width, surukleme->surface->current.height});
    surukleme = NULL;
    BIRAK(simge_yok);
}
OLAY(surukle_basladi) {
    (void)l;
    struct wlr_drag *d = v;
    if (!d->icon) return;
    surukleme = d->icon;
    DINLE(d->icon->events.destroy, simge_yok, simge_yok_);
}
int k_surukleniyor(void) { return koltuk->drag != NULL; }

OLAY(etkinlestir) {
    (void)l;
    struct wlr_xdg_activation_v1_request_activate_event *e = v;
    struct wlr_xdg_toplevel *t = wlr_xdg_toplevel_try_from_wlr_surface(e->surface);
    if (t && t->base->data && ((Dis *)t->base->data)->acik) ekle(KO_ODAK, ((Dis *)t->base->data)->id);
}
int k_uyanik(void) { /* gorunen bir pencere (ornegin video) ekranin kapanmamasini istiyor */
    struct wlr_idle_inhibitor_v1 *i;
    wl_list_for_each(i, &uyanik->inhibitors, link) {
        struct wlr_xdg_toplevel *t = wlr_xdg_toplevel_try_from_wlr_surface(wlr_surface_get_root_surface(i->surface));
        Dis *d = t ? t->base->data : NULL;
        if (d && d->acik && !(d->durum & KD_GIZLI)) return 1;
    }
    return 0;
}

/* ================= yuva: xdg-open, bildirim ve deneme komutlari ================= */
static void deneme_cek(const char *yol) { /* ekranin PPM goruntusu */
    FILE *f = fopen(yol, "wb");
    if (!f) return;
    fprintf(f, "P6\n%d %d\n255\n", W, H);
    unsigned char *r = malloc((size_t)W * 3);
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            unsigned c = golge[(size_t)y * (size_t)W + x];
            r[3 * x] = (unsigned char)(c >> 16); r[3 * x + 1] = (unsigned char)(c >> 8); r[3 * x + 2] = (unsigned char)c;
        }
        fwrite(r, 3, (size_t)W, f);
    }
    free(r);
    fclose(f);
}
static void sanal_tus(int kod, bool basili) {
    struct wlr_keyboard_key_event e = {.time_msec = ms(), .keycode = (uint32_t)kod, .update_state = true,
                                       .state = basili ? WL_KEYBOARD_KEY_STATE_PRESSED : WL_KEYBOARD_KEY_STATE_RELEASED};
    wlr_keyboard_notify_key(&sanal, &e);
}
static void komut(char *s) {
    int a = 0, b = 0;
    if (!strncmp(s, "AC ", 3)) { ekle_metin(KO_AC, s + 3); return; }
    if (!strncmp(s, "BILDIRIM ", 9)) { ekle_metin(KO_BILDIRIM, s + 9); return; }
    if (!deneme) return;
    if (sscanf(s, "FARE %d %d", &a, &b) == 2) { KOlay *o = ekle(KO_FARE, 0); o->x = (double)a / (W - 1); o->y = (double)b / (H - 1); }
    else if (sscanf(s, "DUGME %d %d", &a, &b) == 2) { KOlay *o = ekle(KO_DUGME, 0); o->a = a; o->b = b; }
    else if (sscanf(s, "TEKER %d", &a) == 1) { KOlay *o = ekle(KO_TEKER, 0); o->y = a * 15; o->b = a * 120; }
    else if (sscanf(s, "TUS %d %d", &a, &b) == 2) sanal_tus(a, b);
    else if (!strncmp(s, "CEK ", 4)) deneme_cek(s + 4);
    else if (!strncmp(s, "MOD ", 4)) { ekle(KO_EKRAN, 0); mod_uygula(atoi(s + 4)); }
}
static int yuva_geldi(int fd, uint32_t m, void *v) {
    char b[4096];
    (void)m; (void)v;
    ssize_t n = recv(fd, b, sizeof b - 1, MSG_DONTWAIT);
    if (n > 0) { b[n] = 0; komut(b); }
    return 0;
}
static void yuva_ac(void) {
    const char *r = getenv("XDG_RUNTIME_DIR");
    struct sockaddr_un a = {.sun_family = AF_UNIX};
    int f = socket(AF_UNIX, SOCK_DGRAM | SOCK_CLOEXEC, 0);
    if (!r || f < 0 || snprintf(a.sun_path, sizeof a.sun_path, "%s/tala.sock", r) >= (int)sizeof a.sun_path) return;
    unlink(a.sun_path);
    if (bind(f, (struct sockaddr *)&a, sizeof a)) { close(f); return; }
    wl_event_loop_add_fd(dongu, f, WL_EVENT_READABLE, yuva_geldi, NULL);
}

/* ================= dongu ================= */
static void don(int sure) {
    tekrar_isle();
    kare_gonder();
    if (geri_cagri && !kare_yolda && k_us() - son_cagri >= 15000) cagrilari_yanitla();
    wl_display_flush_clients(gosterim);
    wl_event_loop_dispatch(dongu, sure);
}
static void kart_yokla(void);
void k_uyu(unsigned us) { kart_yokla(); don(kbas != kson ? 0 : (int)(us / 1000)); }
void k_bekle(unsigned us) {
    k64 son = k_us() + us;
    for (k64 t; (t = k_us()) < son;) don((int)((son - t) / 1000));
}
/* animasyon: ekran bir onceki kareyi gosterene kadar, en az ~15 ms */
void k_kare_bekle(k64 t0) {
    for (;;) {
        k64 g = k_us() - t0;
        if (g >= 45000 || (g >= 15000 && !kare_yolda)) return;
        don(g < 15000 ? (int)((15000 - g + 999) / 1000) : 1);
    }
}
void k_guc(int ne) {
    static const char *const N[] = {"yeniden", "bios", "kapat"};
    const char *a[] = {"sudo", "-n", "/usr/lib/tala/yonet", "guc", N[ne < 0 || ne > 2 ? 2 : ne], NULL};
    k_baslat(-1, a);
    for (int i = 0; i < 300; i++) k_bekle(100000);
    exit(0);
}
void k_tema(int koyu, unsigned vurgu) {
    char r[8];
    const char *a[] = {"tala-tema", koyu ? "koyu" : "acik", r, NULL};
    snprintf(r, sizeof r, "%06x", vurgu & 0xFFFFFF);
    k_baslat(2000, a);
}

static k64 cikis_kayip;
OLAY(cikis_gitti) { (void)l; (void)v; BIRAK(cikis_kare); BIRAK(cikis_yok); ekrana_gecti(NULL); cikis = NULL; kare_yolda = false; cikis_kayip = k_us(); }
/* Ekran kapatilinca ya da kablosu cikinca baglanti gider, sonra geri gelir: beklenir. Kartin kendisi gittiyse (gercek surucusu
 * yuklenince acilistaki gecici ekran kaldirilir) program bitirilir, sistem yeni kartla yeniden baslatir. */
static void kart_yokla(void) {
    if (cikis || !cikis_kayip || !kart_yolu[0] || k_us() - cikis_kayip < 1500000) return;
    if (access(kart_yolu, F_OK)) { fprintf(stderr, "ekran karti degisti\n"); exit(3); }
}
OLAY(cikis_geldi) {
    (void)l;
    struct wlr_output *o = v;
    if (cikis || o->non_desktop) return; /* tek ekran */
    cikis = o;
    kart_oku();
    wlr_output_init_render(o, ayirici, cizici);
    modlari_oku();
    int tercih = -1, onerilen = -1;
    struct wlr_output_mode *m = wlr_output_preferred_mode(o);
    for (int i = 0; i < nmod; i++) if (m && mod[i].w == m->width && mod[i].h == m->height) tercih = onerilen = i;
    for (int i = 0; i < nmod; i++) if (mod[i].w == 1920 && mod[i].h == 1080) tercih = i;
    kare_yolda = false;
    DINLE(o->events.frame, cikis_kare, kare_geldi);
    DINLE(o->events.destroy, cikis_yok, cikis_gitti);
    if (!(tercih >= 0 && mod_uygula(tercih)) && !(onerilen >= 0 && mod_uygula(onerilen)) && !mod_uygula(-1))
        for (int i = 0; i < nmod && !mod_uygula(i);) i++;
    wlr_output_layout_add_auto(yerlesim, o);
    wlr_output_create_global(o, gosterim);
    if (W) ekle(KO_EKRAN, 0);
}
static int sinyal(int no, void *v) { (void)no; (void)v; exit(0); }

int main(void) {
    static struct wl_listener l[16];
    int n = 0;
    deneme = getenv("TALA_DENEME") != NULL;
    wlr_log_init(getenv("TALA_AYRINTI") ? WLR_DEBUG : WLR_ERROR, NULL);
    signal(SIGPIPE, SIG_IGN);
    /* pam_systemd oturuma CAP_WAKE_ALARM ekler; yetkili surecte bubblewrap calismaz (GTK resimleri onunla acar).
     * Baslatilan uygulamalara yetki gecmesin */
    prctl(PR_CAP_AMBIENT, PR_CAP_AMBIENT_CLEAR_ALL, 0, 0, 0);
    gosterim = wl_display_create();
    dongu = wl_display_get_event_loop(gosterim);
    wl_event_loop_add_signal(dongu, SIGTERM, sinyal, NULL);
    wl_event_loop_add_signal(dongu, SIGINT, sinyal, NULL);
    wl_list_init(&pencereler);
    wl_list_init(&xmenuler);
    wl_list_init(&klavyeler);
    pixman_region32_init(&yeni);

    if (!(arka = wlr_backend_autocreate(dongu, &oturum))) { fprintf(stderr, "ekran ve girdi acilamadi\n"); return 1; }
    cizici = wlr_pixman_renderer_create();
    wlr_renderer_init_wl_shm(cizici, gosterim);
    ayirici = wlr_allocator_autocreate(arka, cizici);
    if (!ayirici) { fprintf(stderr, "ekran bellegi ayrilamadi\n"); return 1; }
    bilesen = wlr_compositor_create(gosterim, 6, cizici);
    DINLE(bilesen->events.new_surface, l[n], yeni_yuzey); n++;
    wlr_subcompositor_create(gosterim);
    wlr_data_device_manager_create(gosterim);
    wlr_data_control_manager_v1_create(gosterim);
    wlr_primary_selection_v1_device_manager_create(gosterim);
    wlr_viewporter_create(gosterim);
    wlr_single_pixel_buffer_manager_v1_create(gosterim);
    wlr_fractional_scale_manager_v1_create(gosterim, 1);
    uyanik = wlr_idle_inhibit_v1_create(gosterim);
    yerlesim = wlr_output_layout_create(gosterim);
    wlr_xdg_output_manager_v1_create(gosterim, yerlesim);

    koltuk = wlr_seat_create(gosterim, "seat0");
    wlr_seat_set_capabilities(koltuk, WL_SEAT_CAPABILITY_POINTER | WL_SEAT_CAPABILITY_KEYBOARD);
    DINLE(koltuk->events.request_set_cursor, l[n], imlec_iste); n++;
    DINLE(koltuk->events.request_set_selection, l[n], pano_secildi); n++;
    DINLE(koltuk->events.request_set_primary_selection, l[n], birincil_secildi); n++;
    DINLE(koltuk->events.request_start_drag, l[n], surukle_iste); n++;
    DINLE(koltuk->events.start_drag, l[n], surukle_basladi); n++;
    xkb = xkb_context_new(XKB_CONTEXT_NO_FLAGS);
    wlr_keyboard_init(&sanal, &SANAL, "tala");
    k_duzen(0);
    klavye_ekle(&sanal);

    kabuk = wlr_xdg_shell_create(gosterim, 6);
    DINLE(kabuk->events.new_toplevel, l[n], yeni_ust); n++;
    DINLE(kabuk->events.new_popup, l[n], yeni_acilir); n++;
    struct wlr_xdg_decoration_manager_v1 *sus = wlr_xdg_decoration_manager_v1_create(gosterim);
    DINLE(sus->events.new_toplevel_decoration, l[n], yeni_sus); n++;
    struct wlr_xdg_activation_v1 *et = wlr_xdg_activation_v1_create(gosterim);
    DINLE(et->events.request_activate, l[n], etkinlestir); n++;
    struct wlr_cursor_shape_manager_v1 *se = wlr_cursor_shape_manager_v1_create(gosterim, 1);
    DINLE(se->events.request_set_shape, l[n], imlec_sekli); n++;

    DINLE(arka->events.new_output, yeni_cikis, cikis_geldi);
    DINLE(arka->events.new_input, yeni_girdi, girdi_geldi);
    const char *yuva = wl_display_add_socket_auto(gosterim);
    if (!yuva) { fprintf(stderr, "Wayland yuvasi acilamadi\n"); return 1; }
    setenv("WAYLAND_DISPLAY", yuva, 1);
    if ((xw = wlr_xwayland_create(gosterim, bilesen, true))) { /* ilk X11 uygulamasinda baslar */
        DINLE(xw->events.new_surface, l[n], yeni_x); n++;
        wlr_xwayland_set_seat(xw, koltuk);
        setenv("DISPLAY", xw->display_name, 1);
    }
    yuva_ac();
    if (!wlr_backend_start(arka)) { fprintf(stderr, "ekran baslatilamadi\n"); return 1; }
    if (wlr_backend_is_headless(arka) && !cikis) wlr_headless_add_output(arka, 1920, 1080);
    for (int i = 0; i < 1000 && !W; i++) { wl_display_flush_clients(gosterim); wl_event_loop_dispatch(dongu, 10); }
    if (!W) { fprintf(stderr, "ekran bulunamadi\n"); return 1; }
    tala_basla();
    return 0;
}
