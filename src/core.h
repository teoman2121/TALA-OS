/* Ortak turler ve moduller arasi bildirimler */
static int W, H;

typedef struct { u16 scan; CH ch, raw; u8 shift, ctrl, alt, cmd; } Key;

enum {
    APP_FINDER, APP_APPS, APP_NOTES, APP_CALC, APP_CALENDAR, APP_REMINDERS, APP_CLOCK, APP_PHOTOS, APP_PREVIEW,
    APP_TEXTEDIT, APP_FREEFORM, APP_CHESS, APP_STICKIES, APP_ACTIVITY, APP_TERMINAL, APP_SETTINGS, APP_ABOUT, APP_COUNT
};

enum {
    C_NONE, C_ABOUT_PC, C_SETTINGS, C_SLEEP, C_RESTART, C_SHUTDOWN, C_LOCK, C_ABOUT_APP, C_QUIT, C_HIDE, C_NEW, C_OPEN,
    C_SAVE, C_CLOSE, C_NEWFOLDER, C_CUT, C_COPY, C_PASTE, C_SELALL, C_ZOOM, C_MINIMIZE, C_MISSION, C_NEXTWIN,
    C_HELP, C_WALLPAPER, C_SCREENSHOT, C_SPOTLIGHT, C_LAUNCHPAD, C_VIEW_ICONS, C_VIEW_LIST, C_OPEN_ITEM, C_RENAME,
    C_TRASH, C_EMPTY_TRASH, C_INFO, C_UNDO, C_NEW_GAME, C_SHOW_DESKTOP, C_DOCK_OPEN, C_DOCK_QUIT, C_HIDE_OTHERS,
    C_DESK_OPEN, C_DESK_TRASH, C_DESK_RENAME, C_DESK_NEWFOLDER, C_DESK_INFO, C_SORT, C_RESTORE_ITEM, C_DELETE_NOW,
    C_DUP, C_NEW_STICKY, C_CLEAR, C_EXPORT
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
#define MAXWIN 14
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
};

static Win wins[MAXWIN];
static int zo[MAXWIN], nz; /* arkadan one */

static const App APPS[APP_COUNT];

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
static int usb_line(int i, CH *out, int cap);

#define TALA_VERSION_ u"2.2"

/* ---- tarih ve saat ---- */
static TIME now_t;
static const CH *MONTHS[] = {u"Ocak", u"Şubat", u"Mart", u"Nisan", u"Mayıs", u"Haziran", u"Temmuz", u"Ağustos",
                             u"Eylül", u"Ekim", u"Kasım", u"Aralık"};
static const CH *MONTHS_S[] = {u"Oca", u"Şub", u"Mar", u"Nis", u"May", u"Haz", u"Tem", u"Ağu", u"Eyl", u"Eki", u"Kas", u"Ara"};
static const CH *DAYS[] = {u"Pazartesi", u"Salı", u"Çarşamba", u"Perşembe", u"Cuma", u"Cumartesi", u"Pazar"};
static const CH *DAYS_S[] = {u"Pzt", u"Sal", u"Çar", u"Per", u"Cum", u"Cmt", u"Paz"};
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
