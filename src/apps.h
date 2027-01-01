/* Uygulama tablosu, komutlar, dosya acma, ayarlarin diske yazilmasi, guc */

static void activity_tick(Win *w, u64 t) {
    static u64 last;
    if (t - last > 1000000) { last = t; w->redraw = 1; }
}

static int uyg_listede(int a) { return a >= 0 && a < napp && a != APP_APPS && a != APP_ABOUT && a != APP_DISARI && APPS[a].name; }
static int uyg_uyuyor(int a, const CH *q) {
    static const struct { int app; const CH *ad; } OBUR[] = {
        {APP_ACTIVITY, u"etkinlik monitörü, sistem izleyici, task manager"}, {APP_BROWSER, u"firefox, internet, web, safari, chrome"},
        {APP_STORE, u"app store, program yükle"}, {APP_TERMINAL, u"konsol, komut satırı"}, {APP_FINDER, u"dosya yöneticisi, gezgin"},
        {APP_SETTINGS, u"denetim masası, tercihler"}, {APP_DESTEK, u"yardım, help, support, soru"}, {APP_TEXTEDIT, u"not defteri, belge"}, {APP_FREEFORM, u"çizim, resim yap"}};
    if (ad_uyar(APPS[a].name, q)) return 1;
    for (u64 i = 0; i < sizeof OBUR / sizeof *OBUR; i++)
        if (OBUR[i].app == a && slen(q) > 2 && scontains(OBUR[i].ad, q)) return 1;
    return 0;
}
static int dosya_ikonu(const CH *ad) {
    if (sicmp(ext_of(ad), u"appimage")) return -1;
    DIS(int a = uyg_bul(ad); if (a >= 0) return APPS[a].icon;)
    return IC_APPIMAGE;
}

#ifdef TALA_LINUX
#define TERM_TICK term_tick
#define TERM_CLOSE term_close
#else
#define TERM_TICK NULL
#define TERM_CLOSE NULL
#endif
static App APPS[APP_MAX] = {
    [APP_FINDER] = {u"Finder", IC_FINDER, 920, 560, 1, finder_open, finder_draw, finder_click, NULL, finder_key,
                    finder_wheel, NULL, finder_close, finder_menus, finder_command},
    [APP_APPS] = {u"Uygulamalar", IC_APPS, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},
    [APP_NOTES] = {u"Notlar", IC_NOTES, 860, 560, 0, notes_open, notes_draw, notes_click, notes_drag, notes_key,
                   notes_wheel, notes_tick, notes_close, notes_menus, notes_command},
    [APP_CALC] = {u"Hesap Makinesi", IC_CALC, 262, 440, 0, calc_open, calc_draw, calc_click, NULL, calc_key,
                  NULL, NULL, NULL, calc_menus, NULL},
    [APP_CALENDAR] = {u"Takvim", IC_CALENDAR, 960, 620, 0, cal_open, cal_draw, cal_click, NULL, cal_key,
                      NULL, NULL, NULL, NULL, cal_command},
    [APP_REMINDERS] = {u"Anımsatıcılar", IC_REMINDERS, 520, 560, 0, rem_open, rem_draw, rem_click, NULL, rem_key,
                       rem_wheel, NULL, NULL, NULL, NULL},
    [APP_CLOCK] = {u"Saat", IC_CLOCK, 720, 420, 0, clock_open, clock_draw, clock_click, NULL, clock_key,
                   NULL, clock_tick, NULL, NULL, NULL},
    [APP_PHOTOS] = {u"Fotoğraflar", IC_PHOTOS, 900, 580, 0, photos_open, photos_draw, photos_click, NULL, NULL,
                    photos_wheel, NULL, photos_close, NULL, NULL},
    [APP_PREVIEW] = {u"Önizleme", IC_PREVIEW, 900, 600, 0, preview_open, preview_draw, preview_click, NULL, NULL,
                     NULL, NULL, preview_close, NULL, NULL},
    [APP_TEXTEDIT] = {u"Metin Düzenleyici", IC_TEXTEDIT, 680, 520, 1, textedit_open, textedit_draw, textedit_click,
                      textedit_drag, textedit_key, textedit_wheel, NULL, textedit_close, textedit_menus, textedit_command},
    [APP_FREEFORM] = {u"Freeform", IC_FREEFORM, CVW, CVH + 52, 0, paint_open, paint_draw, paint_click, paint_drag,
                      paint_key, NULL, NULL, paint_close, paint_menus, paint_command},
    [APP_CHESS] = {u"Satranç", IC_CHESS, 560, 634, 0, chess_open, chess_draw, chess_click, NULL, chess_key,
                   NULL, chess_tick, NULL, chess_menus, chess_command},
    [APP_STICKIES] = {u"Yapışkan Notlar", IC_STICKIES, 260, 240, 1, sticky_open, sticky_draw, sticky_click, NULL,
                      sticky_key, NULL, sticky_tick, sticky_close, sticky_menus, sticky_command},
#ifdef TALA_LINUX
    [APP_ACTIVITY] = {u"Görev Yöneticisi", IC_ACTIVITY, 880, 620, 0, gorev_open, gorev_draw, gorev_click, NULL, gorev_key,
                      gorev_wheel, gorev_tick, NULL, NULL, NULL},
#else
    [APP_ACTIVITY] = {u"Görev Yöneticisi", IC_ACTIVITY, 720, 520, 0, activity_open, activity_draw, NULL, NULL, NULL,
                      NULL, activity_tick, NULL, NULL, NULL},
#endif
    [APP_TERMINAL] = {u"Terminal", IC_TERMINAL, 680, 440, 1, term_open, term_draw, NULL, NULL, term_key,
                      term_wheel, TERM_TICK, TERM_CLOSE, term_menus, term_command},
    [APP_SETTINGS] = {u"Sistem Ayarları", IC_SETTINGS, 860, 640, 0, settings_open, settings_draw, settings_click,
                      settings_drag, settings_key, settings_wheel, NULL, NULL, NULL, NULL},
    [APP_DESTEK] = {u"Destek", IC_DESTEK, 460, 600, 0, destek_open, destek_draw, destek_click, NULL, destek_key,
                    destek_wheel, NULL, NULL, NULL, NULL},
    [APP_ABOUT] = {u"Bu Bilgisayar Hakkında", IC_COMPUTER, 300, 440, 0, about_open, about_draw, about_click, NULL,
                   NULL, NULL, NULL, NULL, NULL, NULL},
#ifdef TALA_LINUX
    [APP_BROWSER] = {u"Tarayıcı", IC_BROWSER, 1100, 720, 1, NULL, dis_draw, NULL, NULL, NULL, NULL, NULL, NULL, dis_menus, dis_command},
    [APP_STORE] = {u"Uygulama Mağazası", IC_STORE, 980, 680, 0, magaza_open, magaza_draw, magaza_click, NULL, magaza_key, magaza_wheel, NULL, NULL, NULL, NULL},
    [APP_DISARI] = {u"Linux Uygulaması", IC_APPIMAGE, 900, 600, 1, NULL, dis_draw, NULL, NULL, NULL, NULL, NULL, NULL, dis_menus, dis_command},
#else
    [APP_BROWSER] = {u"Tarayıcı", IC_BROWSER, 1100, 720, 1, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},
    [APP_STORE] = {u"Uygulama Mağazası", IC_STORE, 980, 680, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},
    [APP_DISARI] = {u"Linux Uygulaması", IC_APPIMAGE, 900, 600, 1, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},
#endif
};

/* ---- parola: tuzlanmis SHA-256 ozeti (duz metin saklanmaz) ---- */
static void hex_of(char *out, const u8 *in, int n) {
    static const char *h = "0123456789abcdef";
    for (int i = 0; i < n; i++) {
        out[2 * i] = h[in[i] >> 4];
        out[2 * i + 1] = h[in[i] & 15];
    }
    out[2 * n] = 0;
}
static void hash_password(const CH *pw, const char *salt, char out[65]) {
    static u8 m[16 + 128];
    int n = 0;
    for (; n < 16 && salt[n]; n++) m[n] = (u8)salt[n];
    n += utf16to8(pw, slen(pw), m + n, (int)sizeof m - n);
    u8 d[32];
    sha256(m, (u32)n, d);
    hex_of(out, d, 32);
    memset(m, 0, sizeof m);
}
static void set_password(const CH *pw) {
    cfg.pass_hash[0] = 0;
    cfg.salt[0] = 0;
    if (!pw[0]) return;
    u8 seed[32], d[32];
    u64 a = cycles(), b = now_us();
    TIME t = utc_now();
    memcpy(seed, &a, 8);
    memcpy(seed + 8, &b, 8);
    memcpy(seed + 16, &t, 16);
    sha256(seed, sizeof seed, d);
    hex_of(cfg.salt, d, 8);
    hash_password(pw, cfg.salt, cfg.pass_hash);
}
static int check_password(const CH *pw) {
    char h[65];
    if (!cfg.pass_hash[0]) return 1;
    hash_password(pw, cfg.salt, h);
    int diff = 0;
    for (int i = 0; i < 64; i++) diff |= h[i] ^ cfg.pass_hash[i];
    return !diff;
}

/* ---- ayarlarin diske yazilmasi: \TALA\SETTINGS.TXT (anahtar=deger) ---- */
static const CH SETTINGS_FILE[] = u"\\TALA\\SETTINGS.TXT";
static const struct { const CH *k; int *v; int lo, hi; } KEYS[] = {
    {u"dark", &cfg.dark, 0, 1}, {u"autodark", &cfg.auto_dark, 0, 1}, {u"accent", &cfg.accent, 0, 7},
    {u"wall", &cfg.wall, 0, 7}, {u"contrast", &cfg.contrast, 0, 1}, {u"motion", &cfg.reduce_motion, 0, 1},
    {u"transp", &cfg.reduce_transp, 0, 1}, {u"invert", &cfg.invert, 0, 1}, {u"gray", &cfg.gray, 0, 1},
    {u"resw", &cfg.res_w, 0, 4096}, {u"resh", &cfg.res_h, 0, 4096}, {u"bright", &cfg.brightness, 30, 100},
    {u"night", &cfg.night, 0, 1}, {u"warmth", &cfg.warmth, 0, 100}, {u"safe", &cfg.safe_blit, 0, 1},
    {u"zoom", &cfg.zoom_on, 0, 1}, {u"cursor", &cfg.cursor_size, 0, 2},
    {u"dock", &cfg.dock, 40, 80}, {u"magnify", &cfg.magnify, 0, 1}, {u"magsize", &cfg.magsize, 64, 128},
    {u"autohide", &cfg.autohide, 0, 1}, {u"mineffect", &cfg.min_effect, 0, 1}, {u"indicators", &cfg.indicators, 0, 1},
    {u"disk", &cfg.show_disk, 0, 1}, {u"reveal", &cfg.reveal, 0, 1}, {u"corner1", &cfg.corner[0], 0, 8},
    {u"corner2", &cfg.corner[1], 0, 8}, {u"corner3", &cfg.corner[2], 0, 8}, {u"corner4", &cfg.corner[3], 0, 8},
    {u"kb", &cfg.kb, 0, 2}, {u"mousekeys", &cfg.mousekeys, 0, 1}, {u"natural", &cfg.natural, 0, 1},
    {u"tracking", &cfg.tracking, 1, 10}, {u"dclick", &cfg.dclick, 0, 2}, {u"swap", &cfg.swap, 0, 1},
    {u"tz", &cfg.tz, -12, 14}, {u"h24", &cfg.h24, 0, 1}, {u"seconds", &cfg.seconds, 0, 1},
    {u"weekstart", &cfg.week_start, 0, 1}, {u"datefmt", &cfg.date_fmt, 0, 1},
    {u"autolock", &cfg.autolock, 0, 60}, {u"sleep", &cfg.sleep_after, 0, 240}, {u"saver", &cfg.saver_after, 0, 240},
    {u"saverstyle", &cfg.saver_style, 0, 1}, {u"bigclock", &cfg.big_clock, 0, 1},
    {u"dnd", &cfg.dnd, 0, 1}, {u"focus", &cfg.focus_sched, 0, 1}, {u"focusfrom", &cfg.focus_from, 0, 23},
    {u"focusto", &cfg.focus_to, 0, 23}, {u"stlimit", &cfg.st_limit, 0, 1440}, {u"nrem", &cfg.notif_rem, 0, 1},
    {u"ncal", &cfg.notif_cal, 0, 1}, {u"nclock", &cfg.notif_clock, 0, 1}, {u"nsys", &cfg.notif_sys, 0, 1},
    {u"nlock", &cfg.notif_lock, 0, 1},
    {u"mspot", &cfg.show_spot, 0, 1}, {u"mcc", &cfg.show_cc, 0, 1}, {u"minput", &cfg.show_input, 0, 1},
    {u"mdate", &cfg.show_date, 0, 1}, {u"sapps", &cfg.spot_apps, 0, 1}, {u"sfiles", &cfg.spot_files, 0, 1},
    {u"ssettings", &cfg.spot_settings, 0, 1}, {u"scalc", &cfg.spot_calc, 0, 1}, {u"shuffle", &cfg.shuffle, 0, 1440},
    {u"lockdown", &cfg.lockdown, 0, 1}, {u"login", &cfg.login_mask, 0, 0xFFFFF}, {u"ses", &cfg.ses, 0, 100},
    {u"tekrar", &cfg.tekrar, 0, 2}, {u"gecikme", &cfg.gecikme, 0, 2},
    {u"dil", &cfg.dil, 0, NDIL - 1}, {u"kurulum", &cfg.kurulum, 0, 1}, {u"kayit", &cfg.kayit, 0, 1}, {u"saatoto", &cfg.saat_oto, 0, 1}};
#define NKEYS ((int)(sizeof KEYS / sizeof KEYS[0]))
static u64 save_at;
static void ascii_of(char *out, const CH *in, int cap) {
    int i = 0;
    for (; in[i] && i < cap - 1; i++) out[i] = (char)in[i];
    out[i] = 0;
}

static void settings_save(void) {
    static CH t[4000];
    static u8 b[9000];
    t[0] = 0;
    CH line[128];
    for (int i = 0; i < NKEYS; i++) {
        fmt(line, 128, u"%s=%d\n", KEYS[i].k, *KEYS[i].v);
        scat(t, line, 4000);
    }
    fmt(line, 128, u"user=%s\ncomputer=%s\nlockmsg=%s\n", cfg.user, cfg.computer, cfg.lockmsg);
    scat(t, line, 4000);
    if (cfg.pass_hash[0]) {
        fmt(line, 128, u"hash=%a\nsalt=%a\n", cfg.pass_hash, cfg.salt);
        scat(t, line, 4000);
    }
    fs_write(SETTINGS_FILE, b, utf16to8(t, slen(t), b, sizeof b));
}
static int settings_load(void) {
    static u8 b[9000];
    static CH t[4001];
    int n = fs_read(SETTINGS_FILE, b, sizeof b);
    if (n <= 0) return 0;
    int len = utf8to16(b, n, t, 4001), s = 0;
    for (int i = 0; i <= len; i++) {
        if (i < len && t[i] != u'\n') continue;
        t[i] = 0;
        CH *eq = t + s;
        while (*eq && *eq != u'=') eq++;
        if (*eq) {
            *eq++ = 0;
            const CH *k = t + s;
            if (seq(k, u"user")) scpy(cfg.user, eq, 32);
            else if (seq(k, u"computer")) scpy(cfg.computer, eq, 32);
            else if (seq(k, u"lockmsg")) scpy(cfg.lockmsg, eq, 64);
            else if (seq(k, u"hash")) ascii_of(cfg.pass_hash, eq, 65);
            else if (seq(k, u"salt")) ascii_of(cfg.salt, eq, 17);
            else if (seq(k, u"kbtr")) cfg.kb = atoi_(eq) ? KB_TRQ : KB_US; /* 2.0 dosyasi */
            else if (seq(k, u"pass")) { /* 2.0 duz metin parola: ozete cevrilir */
                if (*eq) {
                    set_password(eq);
                    save_at = now_us() + 700000;
                }
            } else
                for (int j = 0; j < NKEYS; j++)
                    if (seq(k, KEYS[j].k)) *KEYS[j].v = iclamp(atoi_(eq), KEYS[j].lo, KEYS[j].hi);
        }
        s = i + 1;
    }
    return 1;
}

/* ---- ekran suresi: bugun hangi uygulama ne kadar kullanildi ---- */
static const CH ST_FILE[] = u"\\TALA\\SCREENTIME.TXT";
static int st_day;
static int today_key(void) { return now_t.year * 10000 + now_t.month * 100 + now_t.day; }
static void screentime_save(void) {
    static CH t[800];
    static u8 b[2400];
    fmt(t, 800, u"%d\n", st_day);
    CH line[32];
    for (int a = 0; a < APP_COUNT; a++) {
        fmt(line, 32, u"%d\n", (int)st_sec[a]);
        scat(t, line, 800);
    }
    fs_write(ST_FILE, b, utf16to8(t, slen(t), b, sizeof b));
}
static void screentime_load(void) {
    static u8 b[2400];
    static CH t[801];
    st_day = today_key();
    int n = fs_read(ST_FILE, b, sizeof b);
    if (n <= 0) return;
    int len = utf8to16(b, n, t, 801), s = 0, line = 0;
    for (int i = 0; i <= len && line <= APP_COUNT; i++) {
        if (i < len && t[i] != u'\n') continue;
        t[i] = 0;
        if (!line) {
            if (atoi_(t + s) != st_day) return; /* baska gunun kaydi */
        } else st_sec[line - 1] = (u32)iclamp(atoi_(t + s), 0, 86400);
        line++;
        s = i + 1;
    }
}

static void settings_changed(void) {
    theme_apply();
    redraw_all_windows();
    Panel *ps[] = {&menup, &spot, &ccp, &ncenter, &banner, &alertp, &switcher};
    for (int i = 0; i < 7; i++) ps[i]->redraw = 1;
    menubar.redraw = 1;
    if (locked) lock_redraw = 1;
    dirty_all();
    save_at = now_us() + 700000;
}
/* macOS'un dinamik duvar kagidi gibi: Sonoma koyu modda koyu surumune gecer */
static void appearance_changed(void) {
    if (nwall > 1 && (!wall_from_mac || scontains(wall_names[1], u"Koyu"))) {
        if (cfg.dark && cfg.wall == 0) set_wallpaper(1);
        else if (!cfg.dark && cfg.wall == 1) set_wallpaper(0);
    }
    settings_changed();
}
static void settings_flush(u64 t) {
    if (save_at && t >= save_at) { save_at = 0; settings_save(); }
}

/* ---- dosya acma ---- */
static void open_path(const CH *path) {
    if (seq(path, u"\\") || fs_isdir(path)) { open_app(APP_FINDER, path); return; }
    const CH *e = ext_of(path_name(path));
    if (cfg.lockdown && (sprefix(path, u"\\İndirilenler\\") || !sicmp(e, u"bmp"))) {
        alert(IC_CAUTION, u"Kilitli Mod", u"Kilitli Mod açıkken indirilen dosyalar ve görüntüler açılmaz.", u"Tamam", NULL, NULL, NULL);
        return;
    }
    if (!sicmp(e, u"bmp")) { open_app(APP_PREVIEW, path); return; }
    if (!sicmp(e, u"appimage")) { appimage_ac(path); return; }
    if (windows_dosyasi(path_name(path))) { windows_ac(path); return; }
#ifdef TALA_LINUX
    static const CH *web[] = {u"html", u"htm", u"xhtml", u"pdf", u"svg", u"png", u"jpg", u"jpeg", u"gif", u"webp", u"avif",
                              u"ico", u"mp4", u"webm", u"ogv", u"mp3", u"ogg", u"opus", u"wav", u"flac", u"m4a", u"xml"};
    for (UINTN i = 0; i < sizeof web / sizeof *web; i++)
        if (!sicmp(e, web[i])) { tarayici_ac(path); return; }
#endif
    if (!is_text_ext(e)) {
        static u8 head[512];
        int n = fs_read(path, head, sizeof head), bin = 0;
        for (int i = 0; i < n; i++) bin |= !head[i];
        if (bin || !sicmp(e, u"efi")) {
            alert(IC_EXEC, path_name(path), u"Bu tür bir dosyayı açabilecek uygulama yok.", u"Tamam", NULL, NULL, NULL);
            return;
        }
    }
    u64 sz = 0;
    fs_stat(path, &sz, NULL, NULL);
    if (sz > TE_CAP) {
        alert(IC_TEXTEDIT, path_name(path), u"Dosya Metin Düzenleyici için çok büyük (en fazla 32 KB).", u"Tamam", NULL, NULL, NULL);
        return;
    }
    open_app(APP_TEXTEDIT, path);
}

/* ---- uyku ve guc ---- */
static void sleep_now(void) {
    menu_close();
    cc_close();
    nc_close();
    saver_on = 0;
    asleep = 1;
    dirty_all();
}
static void power_off(int restart) {
    for (int i = 0; i < MAXWIN; i++)
        if (wins[i].used) win_destroy(&wins[i]);
    settings_save();
    screentime_save();
    /* karararak kapan */
    G = &back;
    clip_reset(G);
    for (int i = 0; i < 14; i++) {
        fill(0, 0, W, H, RGBA(0x000000, 70));
        present_rect(rect_(0, 0, W, H));
        BS->Stall(16000);
    }
    fill(0, 0, W, H, RGB(0x000000));
    logo(96, W / 2, H / 2 - 20, RGB(0xFFFFFF));
    present_rect(rect_(0, 0, W, H));
    BS->Stall(500000);
    if (!restart) acpi_power_off();
    RT->ResetSystem(restart ? 0 : 2, 0, 0, NULL);
}
static void shutdown_cb(int b, const CH *t) { (void)t; if (b == 1) power_off(0); }
static void restart_cb(int b, const CH *t) { (void)t; if (b == 1) power_off(1); }

/* ---- Dock menusu hedefi ---- */
static int dock_menu_app = -1;
static void dock_launch(int app) {
    if (app == APP_APPS) {
        if (lp_open && !lp_closing) launchpad_close();
        else launchpad_open();
        return;
    }
    if (lp_open) launchpad_close();
    if (app_window_count(app)) {
        int any = 0;
        for (int z = 0; z < nz; z++) any |= wins[zo[z]].app == app && !wins[zo[z]].minimized;
        if (any) {
            for (int z = 0, n = nz; z < n; z++) {
                Win *w = &wins[zo[z]];
                if (w->app == app && !w->minimized && w->anim != AN_CLOSE) { win_focus(w); }
            }
        } else {
            Win *w = app_window(app);
            if (w) win_restore(w);
        }
        return;
    }
    if (app == APP_STICKIES) stickies_launch();
    else open_app(app, NULL);
}

static void synth_key(CH c, int shift) {
    Win *w = win_active();
    if (!w || !APPS[w->app].key) return;
    Key k = {0, c, c, (u8)shift, 1, 0, 1};
    APPS[w->app].key(w, &k);
}

/* masaustundeki secili ogenin yolu */
static int desk_selected_path(CH *out, int cap) {
    int off = cfg.show_disk ? 1 : 0;
    if (dsel < 0 || dsel >= desk_count()) return 0;
    if (cfg.show_disk && dsel == 0) { scpy(out, u"\\", cap); return 1; }
    path_join(out, cap, DESKTOP_DIR, desk[dsel - off].name);
    return 1;
}
static void desk_open_selected(void) {
    CH p[260];
    if (desk_selected_path(p, 260)) open_path(p);
}

static void do_command(int cmd) {
    Win *w = win_active();
    CH p[260];
    if (cmd >= 3000 && cmd < 3100) { /* Sistem Ayarlari acilir menusu */
        popup_choose(cmd - 3000);
        return;
    }
    if (cmd >= 1000 && cmd < 1000 + MAXWIN) {
        Win *o = &wins[cmd - 1000];
        if (o->used) {
            if (o->minimized) win_restore(o);
            else win_focus(o);
        }
        return;
    }
    switch (cmd) {
    case C_NONE: return;
    case 2000: cfg.kb = KB_TRQ; settings_changed(); return;
    case 2001: cfg.kb = KB_US; settings_changed(); return;
    case 2003: cfg.kb = KB_TRF; settings_changed(); return;
    case 2002: settings_show(P_KEYBOARD); return;
    case C_ABOUT_PC: open_app(APP_ABOUT, NULL); return;
    case C_TASKS: open_app(APP_ACTIVITY, NULL); return;
    case C_SETTINGS: open_app(APP_SETTINGS, NULL); return;
    case C_SLEEP: sleep_now(); return;
    case C_RESTART:
        alert(IC_CAUTION, u"Bilgisayar yeniden başlatılsın mı?", u"Açık pencereler kapatılır; notlarınız kaydedilir.",
              u"Yeniden Başlat", u"Vazgeç", NULL, restart_cb);
        return;
    case C_SHUTDOWN:
        alert(IC_CAUTION, u"Bilgisayar kapatılsın mı?", u"Açık pencereler kapatılır; notlarınız kaydedilir.",
              u"Kapat", u"Vazgeç", NULL, shutdown_cb);
        return;
    case C_LOCK: lock_screen(0); return;
    case C_ABOUT_APP: {
        int a = w ? w->app : APP_FINDER;
        alert(APPS[a].icon, APPS[a].name, a == APP_BROWSER ? u"Firefox ESR (Mozilla).\nTALA-OS bu tarayıcıyı değiştirmeden kullanır." :
              a >= APP_DISARI ? u"Linux uygulaması.\nTALA-OS'un Linux katmanında çalışır." :
              u"Sürüm " TALA_VERSION u"\nTALA-OS ile birlikte gelir.", u"Tamam", NULL, NULL, NULL);
        return;
    }
    case C_QUIT: if (w && w->app != APP_FINDER) app_quit(w->app); return;
    case C_HIDE:
    case C_HIDE_OTHERS:
        if (!w) return;
        {
            int a = w->app;
            for (int i = 0; i < MAXWIN; i++)
                if (wins[i].used && !wins[i].minimized && (cmd == C_HIDE) == (wins[i].app == a)) win_minimize(&wins[i]);
        }
        return;
    case C_CLOSE: if (w) win_close(w); return;
    case C_ZOOM: if (w) win_zoom(w); return;
    case C_MINIMIZE: if (w) win_minimize(w); return;
    case C_MISSION: if (mc_mode) mc_exit(NULL); else if (nz) mc_enter(1); return;
    case C_SHOW_DESKTOP: if (mc_mode) mc_exit(NULL); else if (nz) mc_enter(2); return;
    case C_NEXTWIN:
        for (int z = 0; z < nz; z++) {
            Win *o = &wins[zo[z]];
            if (win_live(o) && o != w) { win_focus(o); break; }
        }
        return;
    case C_SCREENSHOT: screenshot(); return;
    case C_SPOTLIGHT: spot_open(); return;
    case C_LAUNCHPAD: dock_launch(APP_APPS); return;
    case C_HELP:
        alert(IC_SETTINGS, u"Klavye Kısayolları",
              u"⌘ = Ctrl veya sağ ⌘\n⌘Boşluk Spotlight · ⌘Tab uygulama\n⌘W kapat · ⌘Q çık · ⌘M küçült\nF3 Mission Control · F4 Uygulamalar\nF11 masaüstü · F12 ekran resmi\n⌘L kilitle · ⌃⌥oklar fareyi oynatır",
              u"Tamam", NULL, NULL, NULL);
        return;
    case C_WALLPAPER: settings_show(P_WALL); return;
    case C_DOCK_OPEN: if (dock_menu_app >= 0) dock_launch(dock_menu_app); return;
    case C_DOCK_QUIT: if (dock_menu_app >= 0) app_quit(dock_menu_app); return;
    case C_EMPTY_TRASH: if (trash_count) empty_trash_ask(); return;
    case C_DESK_OPEN: desk_open_selected(); return;
    case C_DESK_NEWFOLDER: new_folder_in(DESKTOP_DIR); redraw_app(APP_FINDER); return;
    case C_DESK_TRASH:
        if (desk_selected_path(p, 260) && !seq(p, u"\\")) { trash_item(p); redraw_app(APP_FINDER); }
        return;
    case C_DESK_RENAME: if (desk_selected_path(p, 260) && !seq(p, u"\\")) rename_ask(p); return;
    case C_DESK_INFO:
        if (desk_selected_path(p, 260)) info_show(p);
        else info_show(DESKTOP_DIR);
        return;
    case C_SORT: desk_gen = 0; return;
    }
    if (w && APPS[w->app].command && APPS[w->app].command(w, cmd)) return;
    if (w && w->dis) return;
    if (cmd == C_CUT) synth_key(u'x', 0);
    else if (cmd == C_COPY) synth_key(u'c', 0);
    else if (cmd == C_PASTE) synth_key(u'v', 0);
    else if (cmd == C_SELALL) synth_key(u'a', 0);
    else if (cmd == C_UNDO) synth_key(u'z', 0);
    else if (cmd == C_SAVE) synth_key(u's', 0);
    else if (cmd == C_NEW) {
        if (!w) open_app(APP_FINDER, NULL);
        else if (APPS[w->app].multi) open_app(w->app, NULL);
    } else if (cmd == C_NEWFOLDER) new_folder_in(DESKTOP_DIR);
}
