/* Ortak turler ve moduller arasi bildirimler */
static int W, H;

/* yalnizca Linux kipinde derlenen kisimlar */
#ifdef TALA_LINUX
#define DIS(...) __VA_ARGS__
#else
#define DIS(...)
#endif

typedef struct { u16 scan; CH ch, raw; u8 shift, ctrl, alt, cmd; } Key;

enum {
    APP_FINDER, APP_APPS, APP_NOTES, APP_CALC, APP_CALENDAR, APP_REMINDERS, APP_CLOCK, APP_PHOTOS, APP_PREVIEW,
    APP_TEXTEDIT, APP_FREEFORM, APP_CHESS, APP_STICKIES, APP_ACTIVITY, APP_TERMINAL, APP_SETTINGS, APP_ABOUT, APP_BROWSER, APP_STORE, APP_DESTEK,
    APP_DISARI, /* sahibi bilinmeyen Linux pencereleri */
    APP_COUNT
};
#define APP_MAX (APP_COUNT + NDIN) /* sonrakiler: \Uygulamalar'daki AppImage'lar */
static int napp = APP_COUNT;

enum {
    C_NONE, C_ABOUT_PC, C_TASKS, C_BASH, C_SETTINGS, C_SLEEP, C_RESTART, C_SHUTDOWN, C_LOCK, C_ABOUT_APP, C_QUIT, C_HIDE, C_NEW, C_OPEN,
    C_SAVE, C_CLOSE, C_NEWFOLDER, C_CUT, C_COPY, C_PASTE, C_SELALL, C_ZOOM, C_MINIMIZE, C_MISSION, C_NEXTWIN,
    C_HELP, C_WALLPAPER, C_SCREENSHOT, C_SPOTLIGHT, C_LAUNCHPAD, C_VIEW_ICONS, C_VIEW_LIST, C_OPEN_ITEM, C_RENAME,
    C_TRASH, C_EMPTY_TRASH, C_INFO, C_UNDO, C_NEW_GAME, C_SHOW_DESKTOP, C_DOCK_OPEN, C_DOCK_QUIT, C_HIDE_OTHERS,
    C_DESK_OPEN, C_DESK_TRASH, C_DESK_RENAME, C_DESK_NEWFOLDER, C_DESK_INFO, C_SORT, C_RESTORE_ITEM, C_DELETE_NOW,
    C_DUP, C_NEW_STICKY, C_CLEAR, C_EXPORT, C_TAM
};

enum { MI_SEP = 1, MI_OFF = 2, MI_CHECK = 4 };
typedef struct { const CH *label; const CH *sc; int cmd, flags; } Item;
typedef struct { const CH *title; Item it[18]; int n; } Menu;

static void menu_add(Menu *m, const CH *label, int cmd, const CH *sc, int flags) {
    if (m->n < 18) m->it[m->n++] = (Item){label, sc, cmd, flags};
}
static void menu_sep(Menu *m) { menu_add(m, NULL, 0, NULL, MI_SEP); }

/* satir tabanli kaydirma icin piksel birikimi */
static int wheel_lines(int px, int line) {
    static int acc;
    acc += px;
    int n = acc / line;
    acc -= n * line;
    return n;
}

typedef struct Win Win;
typedef struct {
    const CH *name;
    int icon;
    int w, h;
    int multi;
    void (*open)(Win *, const CH *arg);
    void (*draw)(Win *, int w, int h);
    void (*click)(Win *, int act, int arg, int x, int y, int button, int clicks);
    void (*drag)(Win *, int act, int arg, int x, int y, int phase);
    int (*key)(Win *, const Key *);
    void (*wheel)(Win *, int dz, int x, int y);
    void (*tick)(Win *, u64 now);
    void (*close)(Win *);
    void (*menus)(Win *, Menu *file, Menu *edit, Menu *view);
    int (*command)(Win *, int cmd);
} App;

enum { AN_NONE, AN_OPEN, AN_CLOSE, AN_MIN, AN_RESTORE, AN_ZOOM };
#define MAXWIN 24
#define MAXHIT 320

struct Win {
    int used, app;
    u32 serial;
    Rect f;
    u32 *mem;
    int cap;
    Surf s;
    int redraw;
    int minimized, zoomed, hidden;
    Rect saved;
    int anim;
    u64 t0;
    u32 dur;
    Rect from, to;
    float t;           /* animasyon ilerlemesi 0..1 */
    int dock_x, dock_y;
    Rect mc;           /* Mission Control hedefi */
    Hit hits[MAXHIT];
    Ui ui;
    CH title[96];
    int titlebar;      /* surukleme bolgesi yuksekligi */
    int no_resize;
    void *st;
    u32 draw_us;
    int radius;
    /* Linux pencereleri */
    int dis;           /* konaktaki numara; 0: TALA uygulamasi */
    int icerik_y;      /* TALA'nin cizdigi baslik cubugunun boyu */
    int saydam;        /* kendi saydamligi var, isiklarini uygulama cizer */
    int tam;           /* tam ekran */
    int ust, min_w, min_h, bildirilen, bx, by, hedef_anim;
    Rect hedef;        /* istenen, uygulamanin henuz gecmedigi boy */
    u64 hedef_t, kapat_t;
};
enum { KE_UST = 1, KE_ALT = 2, KE_SOL = 4, KE_SAG = 8 }; /* boyutlandirma kenarlari */

static Win wins[MAXWIN];
static int zo[MAXWIN], nz; /* arkadan one */

static App APPS[APP_MAX];
static int uyg_listede(int a); /* Launchpad, Spotlight ve Finder'da gorunur mu */
static int uyg_uyuyor(int a, const CH *q); /* arama: adi ya da bilinen obur adlari */
static void uyg_ac(int app, const CH *arg);
static void tarayici_ac(const CH *arg);
static void appimage_ac(const CH *path);
static void windows_ac(const CH *path);
static int uyg_sabit(int app); /* calismiyorken de Dock'ta duran kurulu uygulama */
static const CH *ext_of(const CH *n);
static int windows_dosyasi(const CH *ad) { /* Wine ya da Proton ile acilanlar */
    const CH *e = ext_of(ad);
    return !sicmp(e, u"exe") || !sicmp(e, u"msi") || !sicmp(e, u"bat") || !sicmp(e, u"lnk");
}
static int dosya_ikonu(const CH *ad); /* AppImage'in kendi ikonu; -1: degil */

/* ---- Sistem Ayarlari bolumleri ---- */
enum {
    P_ACCOUNT, P_WIFI, P_BT, P_NET, P_BATTERY, P_GENERAL, P_ACCESS, P_APPEARANCE, P_SIRI, P_CC, P_DOCK, P_DISPLAYS,
    P_SAVER, P_SPOTLIGHT, P_WALL, P_NOTIF, P_SOUND, P_FOCUS, P_SCREENTIME, P_LOCK, P_PRIVACY, P_PASSWORD, P_USERS,
    P_ACCOUNTS, P_GAMECENTER, P_WALLET, P_KEYBOARD, P_MOUSE, P_TRACKPAD, P_PRINTERS,
    /* Genel alt sayfalari */
    P_ABOUT, P_UPDATE, P_STORAGE, P_SHARE, P_LOGIN, P_LANGUAGE, P_DATETIME, P_SHARING, P_BACKUP, P_RESET, P_STARTUP,
    P_COUNT
};
static const CH *PANE_NAMES[P_COUNT] = {
    u"Kullanıcı Hesabı", u"Wi-Fi", u"Bluetooth", u"Ağ", u"Pil", u"Genel", u"Erişilebilirlik", u"Görünüm",
    u"Yapay Zekâ ve Sesli Asistan", u"Denetim Merkezi", u"Masaüstü ve Dock", u"Ekranlar", u"Ekran Koruyucu",
    u"Spotlight", u"Duvar Kâğıdı", u"Bildirimler", u"Ses", u"Odak", u"Ekran Süresi", u"Kilit Ekranı",
    u"Gizlilik ve Güvenlik", u"Parola", u"Kullanıcılar ve Gruplar", u"İnternet Hesapları", u"Oyun Merkezi",
    u"Cüzdan ve Ödeme", u"Klavye", u"Fare", u"İzleme Dörtgeni", u"Yazıcılar ve Tarayıcılar", u"Hakkında",
    u"Yazılım Güncelleme", u"Depolama", u"Yakınla Paylaşım", u"Oturum Açma Öğeleri", u"Dil ve Bölge", u"Tarih ve Saat",
    u"Paylaşma", u"Zaman Makinesi", u"Aktar veya Sıfırla", u"Başlangıç Diski"};

/* ekran modlari (buyukten kucuge) */
static struct { u32 mode; int w, h; } vmodes[24];
static int nvmodes;

static void dirty(Rect r);
static void dirty_all(void);
static void dirty_win(Win *w);
static void dirty_dock(void);
static void dirty_menubar(void);
static Win *open_app(int app, const CH *arg);
static void win_close(Win *w);
static void win_focus(Win *w);
static void win_minimize(Win *w);
static void win_restore(Win *w);
static void win_zoom(Win *w);
static Win *win_active(void);
static void redraw_app(int app);
static void redraw_all_windows(void);
static void app_quit(int app);
static void do_command(int cmd);
static void notify(int icon, const CH *title, const CH *body);
typedef void (*AlertFn)(int button, const CH *text);
static void alert(int icon, const CH *title, const CH *msg, const CH *ok, const CH *cancel, const CH *field, AlertFn cb);
static void settings_changed(void);
static void settings_save(void);
static void kurulum_ac(int yalniz_hesap);
static void kur_render(void);
static int kur_acik;
static CH makine_kayitli[4], hesap_eposta[96]; /* numaranin kendisi masaustune hic gelmez */
static void dil_sec(int d);
static void appearance_changed(void);
static void set_wallpaper(int i);
static void screenshot(void);
static void lock_screen(int instant);
static void power_off(int restart);
static void open_path(const CH *path);
static void popup_menu(int x, int y, Menu *m, int up);
static void launch_bounce(int app);
static int apply_mode(u32 mode);
static void set_resolution(int index);
static void settings_show(int pane);
static int effective_dnd(void);
static int effective_autolock(void);
static void saver_start(void);
static void sleep_now(void);
static void set_password(const CH *pw);
static int check_password(const CH *pw);
static void menu_close(void);
static const u32 *wallpaper_pixels(void);
static void svga_enable_traces(void);
static void popup_choose(int i);
static void acpi_power_off(void);
#ifdef TALA_LINUX
static void dis_kapat_iste(Win *w);
static void dis_zoom(Win *w);
static void dis_boyutlandir(Win *w, Rect to, int anim);
static int dis_basildi(Win *w, int button);
static int dis_birakildi(int button);
static int x11_menu(void);
static void konak_olaylari(void);
static void dis_esitle(u64 t);
static void list_modes(void);
static void dis_draw(Win *w, int wd, int h);
static void dis_menus(Win *w, Menu *file, Menu *edit, Menu *view);
static int dis_command(Win *w, int cmd);
static int uyg_bul(const CH *dosya);
#ifdef TALA_LINUX
static int kurulu_bul(const CH *kimlik);
#endif
static void magaza_open(Win *w, const CH *arg);
static void gorev_open(Win *w, const CH *arg);
static void gorev_draw(Win *w, int wd, int h);
static void gorev_click(Win *w, int act, int arg, int x, int y, int btn, int clicks);
static int gorev_key(Win *w, const Key *k);
static void gorev_wheel(Win *w, int px, int x, int y);
static void gorev_tick(Win *w, u64 t);
static void magaza_draw(Win *w, int wd, int h);
static void magaza_click(Win *w, int act, int arg, int x, int y, int btn, int clicks);
static int magaza_key(Win *w, const Key *k);
static void magaza_wheel(Win *w, int px, int x, int y);
static void disk_bak(void);
static void hesap_bitti(int no, int kod);
static void hesap_esitle(u64 t);
enum { ES_BEKLIYOR, ES_TAMAM, ES_OTURUM };
static struct { int durum, okundu; u64 bak; CH son[640], aday[640]; u64 aday_t; } esit; /* hesaba kaydedilen tercihler (kurulum.h) */
static void disk_sor(int i);
static void mg_bitti(int no, int kod);
static void mg_yokla(u64 t);
static void uyg_yolu(int app, CH *out, int cap);
static int dis_ustte;      /* imlec su an bir Linux penceresinde: bicimini uygulama secer */
#endif
static int usb_line(int i, CH *out, int cap);

#define TALA_VERSION_ u"3.2"

/* ---- tarih ve saat ---- */
static TIME now_t;
static const CH *ad_cev(const CH *const *t, int i) { return cev(t[i]); }
/* kisa adlar baska metinlerle cakistigi icin ("Ara") Ingilizceleri ayridir; diger diller paketten alir */
static const CH *const MONTHS_TR[] = {u"Ocak", u"Şubat", u"Mart", u"Nisan", u"Mayıs", u"Haziran", u"Temmuz", u"Ağustos",
                             u"Eylül", u"Ekim", u"Kasım", u"Aralık"};
static const CH *const MONTHS_S_TR[] = {u"Oca", u"Şub", u"Mar", u"Nis", u"May", u"Haz", u"Tem", u"Ağu", u"Eyl", u"Eki", u"Kas", u"Ara"};
static const CH *const DAYS_TR[] = {u"Pazartesi", u"Salı", u"Çarşamba", u"Perşembe", u"Cuma", u"Cumartesi", u"Pazar"};
static const CH *const DAYS_S_TR[] = {u"Pzt", u"Sal", u"Çar", u"Per", u"Cum", u"Cmt", u"Paz"};
static const CH *const AY_KISA[] = {u"ay:1", u"ay:2", u"ay:3", u"ay:4", u"ay:5", u"ay:6", u"ay:7", u"ay:8", u"ay:9", u"ay:10", u"ay:11", u"ay:12"};
static const CH *const GUN_KISA[] = {u"gun:1", u"gun:2", u"gun:3", u"gun:4", u"gun:5", u"gun:6", u"gun:7"};
#define AY(i) ad_cev(MONTHS_TR, i)
#define AY_K(i) (dil ? cev(AY_KISA[i]) : MONTHS_S_TR[i])
#define GUN(i) ad_cev(DAYS_TR, i)
#define GUN_K(i) (dil ? cev(GUN_KISA[i]) : DAYS_S_TR[i])
/* arama: Turkce adi ya da ekranda gorunen adi */
static int ad_uyar(const CH *ad, const CH *q) { return scontains(ad, q) || (dil && scontains(cev(ad), q)); }
static const CH *DAYS_1[] = {u"P", u"S", u"Ç", u"P", u"C", u"C", u"P"};

static int weekday(int y, int m, int d) { /* 0 = Pazartesi */
    static const int t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    if (m < 3) y--;
    return ((y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7 + 6) % 7;
}
static int mdays(int y, int m) {
    static const int n[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return n[m - 1] + (m == 2 && y % 4 == 0 && (y % 100 || y % 400 == 0));
}
/* t'ye saat ekler (gun/ay/yil tasmasiyla) */
static TIME time_shift(TIME t, int hours) {
    int h = t.hour + hours, d = t.day, m = t.month, y = t.year;
    while (h >= 24) {
        h -= 24;
        if (++d > mdays(y, m)) { d = 1; if (++m > 12) { m = 1; y++; } }
    }
    while (h < 0) {
        h += 24;
        if (--d < 1) { if (--m < 1) { m = 12; y--; } d = mdays(y, m); }
    }
    t.hour = h; t.day = d; t.month = m; t.year = y;
    return t;
}
static TIME utc_now(void) {
    TIME t;
    memset(&t, 0, sizeof t);
    if (ERR(RT->GetTime(&t, NULL)) || !t.month) { t.year = 2026; t.month = 1; t.day = 1; }
    return t;
}
static void clock_text(CH *out, int cap, TIME t, int seconds) {
    int h = t.hour;
    if (!cfg.h24) h = h % 12 ? h % 12 : 12;
    if (seconds) fmt(out, cap, u"%02d:%02d:%02d", h, t.minute, t.second);
    else fmt(out, cap, u"%02d:%02d", h, t.minute);
    if (!cfg.h24) scat(out, t.hour < 12 ? u" ÖÖ" : u" ÖS", cap);
}
static void size_text(CH *out, int cap, u64 b) {
    if (b < 1000) fmt(out, cap, u"%u bayt", b);
    else if (b < 1000000) fmt(out, cap, u"%u KB", (b + 500) / 1000);
    else if (b < 1000000000) fmt(out, cap, u"%u,%u MB", b / 1000000, b / 100000 % 10);
    else fmt(out, cap, u"%u,%u GB", b / 1000000000, b / 100000000 % 10);
}
