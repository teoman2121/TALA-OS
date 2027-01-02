/* Sistem Ayarlari (macOS duzeninde) ve "Bu Bilgisayar Hakkinda" */

#define TALA_VERSION TALA_VERSION_
static u64 ram_mb;

typedef struct { int pane, scroll, maxscroll, side_scroll, side_max, focus_search, drag_row; CH q[48]; Editor search; } SettingsSt;

static const struct { const char *s; u32 col; } PANE_ICON[P_COUNT] = {
    {"person", 0x8E8E93}, {"wifi", 0x007AFF}, {"antenna", 0x007AFF}, {"net", 0x007AFF}, {"battery", 0x34C759},
    {"gear", 0x8E8E93}, {"access", 0x007AFF}, {"brush", 0x1D1D1F}, {"wave", 0xAF52DE}, {"cc", 0x8E8E93},
    {"dock", 0x1D1D1F}, {"display", 0x007AFF}, {"sparkles", 0x32ADE6}, {"search", 0x8E8E93}, {"wall", 0x32ADE6},
    {"bell", 0xFF3B30}, {"speaker", 0xFF2D55}, {"moon", 0x5856D6}, {"hourglass", 0x5856D6}, {"lock", 0x1D1D1F},
    {"hand", 0x007AFF}, {"key", 0xFF3B30}, {"users", 0x007AFF}, {"at", 0x007AFF}, {"game", 0xFF9500},
    {"card", 0x1D1D1F}, {"keyboard", 0x8E8E93}, {"mouse", 0x8E8E93}, {"tap", 0x8E8E93}, {"printer", 0x8E8E93},
    {"info", 0x8E8E93}, {"sync", 0x8E8E93}, {"drive", 0x8E8E93}, {"airdrop", 0x007AFF}, {"listr", 0x8E8E93},
    {"globe", 0x007AFF}, {"calclock", 0x007AFF}, {"share", 0x007AFF}, {"backup", 0x34C759}, {"reset", 0x8E8E93},
    {"extdrive", 0x8E8E93}};

/* kenar cubugu sirasi; -1: grup arasi */
static const i8 SIDEBAR[] = {P_ACCOUNT, -1, P_WIFI, P_BT, P_NET, P_BATTERY, -1, P_GENERAL, P_ACCESS, P_APPEARANCE,
    P_SIRI, P_CC, P_DOCK, P_DISPLAYS, P_SAVER, P_SPOTLIGHT, P_WALL, -1, P_NOTIF, P_SOUND, P_FOCUS, P_SCREENTIME, -1,
    P_LOCK, P_PRIVACY, P_PASSWORD, P_USERS, -1, P_ACCOUNTS, P_GAMECENTER, P_WALLET, -1, P_KEYBOARD, P_MOUSE,
    P_TRACKPAD, P_PRINTERS};
#define NSIDEBAR ((int)sizeof SIDEBAR)

/* ---- ekran suresi (bugun, saniye) ---- */
static u32 st_sec[APP_MAX];

static u32 st_total(void) {
    u32 t = 0;
    for (int a = 0; a < APP_MAX; a++) t += st_sec[a];
    return t;
}
static void duration_text(CH *out, int cap, u32 sec) {
    if (sec < 60) fmt(out, cap, u"%d sn", (int)sec);
    else if (sec < 3600) fmt(out, cap, u"%d dk", (int)(sec / 60));
    else fmt(out, cap, u"%d sa %d dk", (int)(sec / 3600), (int)(sec / 60 % 60));
}

/* ================= satirlar ================= */
enum { R_NOTE, R_TITLE, R_TOGGLE, R_VALUE, R_SEG, R_SLIDER, R_BUTTON, R_CHECK, R_LINK, R_POPUP, R_BAR, R_STEP, R_CUSTOM };
enum { CU_AVATAR, CU_APPEARANCE, CU_ACCENT, CU_WALLGRID, CU_DISPLAY, CU_STORAGE, CU_LOCKDOWN, CU_COMPUTER, CU_TALA };
enum {
    B_NAME, B_COMPUTER, B_PASS_SET, B_PASS_REMOVE, B_EMPTY_TRASH, B_DELETE_SHOTS, B_BACKUP, B_RESTORE, B_ERASE,
    B_FIRMWARE, B_RESTART, B_LOCK_MSG, B_TEST_NOTIF, B_LOCKDOWN_ON, B_LOCKDOWN_OFF, B_SAVER_NOW, B_ST_RESET, B_SHUTDOWN, B_SURUMLER, B_HESAP,
    B_GUNCEL_BAK, B_GUNCELLE, B_SISTEM_SIFIRLA, B_TALA_GIRIS, B_TALA_CIKIS, B_EKRAN, B_NVIDIA, B_ASISTAN,
    B_DISK, /* ve sonraki numaralar: bos diskler */
    B_UYG = B_DISK + 16 /* ve sonraki numaralar: kurulu uygulamalar */
};
typedef struct {
    u8 kind, off;
    i16 id;
    int *var;
    int min, max, val;
    const CH *label, *value;
    const CH *const *opts;
    const int *vals;
    int nopts;
} Row;
#define NROWS 96
static Row rows[NROWS];
static int nrows;
static CH rtxt[NROWS][128];

static Row *radd(int kind, const CH *label) {
    Row *r = &rows[nrows < NROWS - 1 ? nrows++ : NROWS - 1];
    memset(r, 0, sizeof *r);
    r->kind = kind;
    r->label = label;
    rtxt[r - rows][0] = 0;
    return r;
}
static CH *rbuf(Row *r) { return rtxt[r - rows]; }
static Row *r_value(const CH *label, const CH *v) {
    Row *r = radd(R_VALUE, label);
    scpy(rbuf(r), v, 128);
    r->value = rbuf(r);
    return r;
}
static void r_toggle(const CH *label, int *var) { radd(R_TOGGLE, label)->var = var; }
static void r_note(const CH *t) { radd(R_NOTE, t); }
static void r_title(const CH *t) { radd(R_TITLE, t); }
static void r_custom(int id) { radd(R_CUSTOM, NULL)->id = id; }
static void r_button(const CH *label, const CH *btn, int id) {
    Row *r = radd(R_BUTTON, label);
    r->value = btn;
    r->id = id;
}
static void r_link(const CH *label, int pane) { radd(R_LINK, label)->id = pane; }
static void r_popup(const CH *label, int *var, const CH *const *opts, const int *vals, int n) {
    Row *r = radd(R_POPUP, label);
    r->var = var;
    r->opts = opts;
    r->vals = vals;
    r->nopts = n;
}
static void r_seg(const CH *label, int *var, const CH *const *opts, const int *vals, int n) {
    Row *r = radd(R_SEG, label);
    r->var = var;
    r->opts = opts;
    r->vals = vals;
    r->nopts = n;
}
static void r_slider(const CH *label, int *var, int lo, int hi) {
    Row *r = radd(R_SLIDER, label);
    r->var = var;
    r->min = lo;
    r->max = hi;
}

static void dil_sec(int d) {
    cfg.dil = iclamp(d, 0, NDIL - 1);
    dil_uygula();
    DIS(k_dil(DILLER[cfg.dil].kod);)
}

/* ---- secenek listeleri ---- */
static const CH *O_SLEEP[] = {u"Asla", u"1 dakika", u"5 dakika", u"10 dakika", u"30 dakika"};
static const int V_SLEEP[] = {0, 1, 5, 10, 30};
static const CH *O_SAVER_AFTER[] = {u"Asla", u"1 dakika", u"2 dakika", u"5 dakika", u"10 dakika", u"20 dakika"};
static const int V_SAVER_AFTER[] = {0, 1, 2, 5, 10, 20};
static const CH *O_SHUFFLE[] = {u"Kapalı", u"Her dakika", u"5 dakikada bir", u"15 dakikada bir", u"Saatte bir"};
static const int V_SHUFFLE[] = {0, 1, 5, 15, 60};
static const CH *O_CORNER[] = {u"—", u"Mission Control", u"Masaüstünü Göster", u"Uygulamalar", u"Ekranı Kilitle",
                               u"Ekranı Uyut", u"Ekran Koruyucu", u"Bildirim Merkezi", u"Hızlı Not"};
static const int V_CORNER[] = {0, 1, 2, 3, 4, 5, 6, 7, 8};
static const CH *O_CURSOR[] = {u"Normal", u"Büyük", u"Çok büyük"};
static const int V_012[] = {0, 1, 2};
static const CH *O_MINFX[] = {u"Genie efekti", u"Ölçek efekti"};
static const CH *O_SAVER[] = {u"Saat", u"Süzülen duvar kâğıdı"};
static const CH *O_STLIMIT[] = {u"Sınır yok", u"30 dakika", u"1 saat", u"2 saat", u"4 saat"};
static const int V_STLIMIT[] = {0, 30, 60, 120, 240};
static const CH *O_FROM[] = {u"20:00", u"21:00", u"22:00", u"23:00", u"00:00"};
static const int V_FROM[] = {20, 21, 22, 23, 0};
static const CH *O_TO[] = {u"05:00", u"06:00", u"07:00", u"08:00", u"09:00"};
static const int V_TO[] = {5, 6, 7, 8, 9};
static const CH *O_DCLICK[] = {u"Hızlı", u"Normal", u"Yavaş"};
static const CH *O_KB[] = {u"Türkçe Q", u"US", u"Türkçe F"};
static const CH *O_WEEK[] = {u"Pazartesi", u"Pazar"};
static const CH *O_DATEFMT[] = {u"31 Ara", u"31.12"};
static const int V_01[] = {0, 1};

static int login_flags[APP_COUNT];

/* ---- ag ve klasor boyutu ---- */
static int net_adapters(SNPMODE **out, int max) {
    UINTN n = 0;
    HANDLE *h = NULL;
    int k = 0;
    if (ERR(BS->LocateHandleBuffer(2, &G_SNP, NULL, &n, &h))) return 0;
    for (UINTN i = 0; i < n && k < max; i++) {
        SNP *s;
        if (!ERR(BS->HandleProtocol(h[i], &G_SNP, (void **)&s)) && s->mode) out[k++] = s->mode;
    }
    BS->FreePool(h);
    return k;
}
static u64 dir_size(const CH *path, int depth) {
    if (depth > 4) return 0;
    Ent *e = xalloc(sizeof(Ent) * 96);
    if (!e) return 0;
    int n = fs_list(path, e, 96);
    u64 total = 0;
    for (int i = 0; i < n; i++) {
        if (e[i].dir) {
            CH sub[260];
            path_join(sub, 260, path, e[i].name);
            total += dir_size(sub, depth + 1);
        } else total += e[i].size;
    }
    xfree(e);
    return total;
}

/* ---- yedekleme (Zaman Makinesi) ---- */
static const CH BACKUP_DIR[] = u"\\Yedekler";
static const struct { const CH *from, *name; } BACKUP_SET[] = {
    {u"\\Masaüstü", u"Masaüstü"}, {u"\\Belgeler", u"Belgeler"}, {u"\\Resimler", u"Resimler"},
    {u"\\TALA\\Notlar", u"Notlar"}};

static int latest_backup(CH *out, int cap) {
    static Ent *e;
    if (!e) e = xalloc(sizeof(Ent) * 64);
    int n = fs_list(BACKUP_DIR, e, 64);
    for (int i = n - 1; i >= 0; i--)
        if (e[i].dir) {
            path_join(out, cap, BACKUP_DIR, e[i].name);
            return 1;
        }
    return 0;
}
static void backup_now(void) {
    CH name[64], dir[260];
    fmt(name, 64, u"%d-%02d-%02d %02d.%02d.%02d", now_t.year, now_t.month, now_t.day, now_t.hour, now_t.minute, now_t.second);
    fs_mkdir(BACKUP_DIR);
    path_join(dir, 260, BACKUP_DIR, name);
    int ok = fs_mkdir(dir);
    for (int i = 0; i < 4 && ok; i++) {
        CH to[260];
        path_join(to, 260, dir, BACKUP_SET[i].name);
        if (fs_exists(BACKUP_SET[i].from)) ok = fs_copy(BACKUP_SET[i].from, to);
    }
    notify(IC_DISK, u"Zaman Makinesi", ok ? u"Yedekleme tamamlandı." : u"Yedekleme başarısız oldu (disk dolu olabilir).");
}
static void restore_cb(int b, const CH *t) {
    (void)t;
    CH dir[260];
    if (b != 1 || !latest_backup(dir, 260)) return;
    int ok = 1;
    for (int i = 0; i < 4; i++) {
        CH from[260];
        path_join(from, 260, dir, BACKUP_SET[i].name);
        if (fs_exists(from)) ok &= fs_copy(from, BACKUP_SET[i].from);
    }
    notify(IC_DISK, u"Zaman Makinesi", ok ? u"Son yedek geri yüklendi." : u"Geri yükleme tamamlanamadı.");
    redraw_app(APP_FINDER);
}

/* ---- silme ve aygit yazilimi ---- */
static void wipe_dir(const CH *path) {
    Ent *e = xalloc(sizeof(Ent) * 128);
    if (!e) return;
    int n = fs_list(path, e, 128);
    for (int i = 0; i < n; i++) {
        CH p[260];
        path_join(p, 260, path, e[i].name);
        fs_delete(p);
    }
    xfree(e);
}
static void erase_all_cb(int b, const CH *t) {
    (void)t;
    if (b != 1) return;
    for (int i = 0; i < MAXWIN; i++)
        if (wins[i].used) win_destroy(&wins[i]); /* acik pencereler once kaydeder */
    static const CH *d[] = {u"\\Masaüstü", u"\\Belgeler", u"\\İndirilenler", u"\\Resimler", u"\\Yedekler",
                            u"\\TALA\\Notlar", u"\\TALA\\Yapışkanlar", u"\\TALA\\TRASH"};
    for (int i = 0; i < 8; i++) wipe_dir(d[i]);
    static const CH *f[] = {u"\\TALA\\SETTINGS.TXT", u"\\TALA\\REMINDERS.TXT", u"\\TALA\\EVENTS.TXT",
                            u"\\TALA\\SCREENTIME.TXT", u"\\TALA\\TRASHINFO.TXT", u"\\TALA\\HESAP.TXT"};
    for (int i = 0; i < 6; i++)
        if (fs_exists(f[i])) fs_delete_one(f[i]);
    RT->ResetSystem(0, 0, 0, NULL);
}
static void firmware_setup(void) {
    u64 sup = 0, cur = 0;
    UINTN n = 8;
    u32 attr = 0;
    if (ERR(RT->GetVariable((CH *)u"OsIndicationsSupported", &G_GLOBAL, &attr, &n, &sup)) || !(sup & 1)) {
        alert(IC_CAUTION, u"Desteklenmiyor", u"Bu aygıt yazılımı ayar ekranına yeniden başlatmayı desteklemiyor.", u"Tamam", NULL, NULL, NULL);
        return;
    }
    n = 8;
    if (ERR(RT->GetVariable((CH *)u"OsIndications", &G_GLOBAL, &attr, &n, &cur))) cur = 0;
    cur |= 1;
    if (ERR(RT->SetVariable((CH *)u"OsIndications", &G_GLOBAL, 7, 8, &cur))) {
        alert(IC_CAUTION, u"Ayarlanamadı", u"Aygıt yazılımı değişkeni yazılamadı.", u"Tamam", NULL, NULL, NULL);
        return;
    }
    power_off(1);
}

/* ---- Kilitli Mod ---- */
static void lockdown_on_cb(int b, const CH *t) {
    (void)t;
    if (b != 1) return;
    cfg.lockdown = 1;
    power_off(1);
}
static void lockdown_off_cb(int b, const CH *t) {
    (void)t;
    if (b != 1) return;
    cfg.lockdown = 0;
    power_off(1);
}
static void lockdown_confirm(void) {
    alert(IC_CAUTION, u"Kilitli Mod açılsın mı?",
          u"Dosya önizlemeleri ve indirilenleri açma kapatılır, ekran 1 dakikada kilitlenir, pano silinir, kilitliyken yeni USB aygıtları tanınmaz. Bilgisayar yeniden başlar.",
          u"Aç", u"Vazgeç", NULL, lockdown_on_cb);
}
static void lockdown_pass_cb(int b, const CH *t) {
    if (b != 1 || !t[0]) return;
    set_password(t);
    settings_changed();
    lockdown_confirm();
}

/* ---- metin alanli eylemler ---- */
static void user_name_cb(int b, const CH *t) {
    if (b != 1 || !t[0]) return;
    scpy(cfg.user, t, 32);
    settings_changed();
}
static void computer_cb(int b, const CH *t) {
    if (b != 1 || !t[0]) return;
    scpy(cfg.computer, t, 32);
    settings_changed();
}
static void lockmsg_cb(int b, const CH *t) {
    if (b != 1) return;
    scpy(cfg.lockmsg, t, 64);
    settings_changed();
}
static void password_cb(int b, const CH *t) {
    if (b != 1 || !t[0]) return;
    set_password(t);
    settings_changed();
}
static void remove_password_cb(int b, const CH *t) {
    if (b != 1) return;
    if (!check_password(t)) {
        alert(IC_CAUTION, u"Yanlış parola", u"Parola kaldırılmadı.", u"Tamam", NULL, NULL, NULL);
        return;
    }
    set_password(u"");
    settings_changed();
}

#ifdef TALA_LINUX
static struct { CH aygit[32], ad[64]; u64 boy; } bosdisk[6]; /* kalici saklama icin onerilebilecek bos diskler */
static int nbosdisk;
#include "linux/ayar.h"
#endif

/* ================= bolum icerikleri ================= */
static void build_pane(SettingsSt *s) {
    nrows = 0;
    CH v[128], a[32];
    DIS(if (ayar_bolum(s->pane)) return;)
    switch (s->pane) {
    case P_ACCOUNT:
        r_custom(CU_AVATAR);
        r_button(u"Ad", u"Adı Değiştir", B_NAME);
        r_link(u"Parola", P_PASSWORD);
#ifndef TALA_LINUX
        r_note(u"Bu hesap yalnızca bu bilgisayarda bulunur. Bulut hesabı ve eşzamanlama yoktur.");
#endif
        r_title(u"TALA Hesabı");
        r_custom(CU_TALA);
#ifdef TALA_LINUX
        r_value(u"Giriş yapılan hesap", hesap_eposta[0] ? hesap_eposta : u"Yok");
        r_button(u"TALA Hesabı", hesap_eposta[0] ? u"Çıkış Yap" : u"Giriş Yap…", hesap_eposta[0] ? B_TALA_CIKIS : B_TALA_GIRIS);
        if (hesap_eposta[0]) r_value(u"Tercihler", esit.durum == ES_OTURUM ? u"Yeniden giriş yapın" : esit.durum == ES_TAMAM ? u"Hesabınıza kaydedildi" : u"Bekliyor");
        r_note(u"Giriş yaparsanız dil ve görünüm gibi tercihleriniz hesabınıza kaydedilir; dosyalarınız eşitlenmez.");
        r_value(u"Makine kaydı", makine_kayitli[0] ? u"Kayıtlı" : u"Kayıtlı değil");
        r_button(u"Hesap sayfası", u"Tarayıcıda Aç", B_HESAP);
#endif
        break;
    case P_WIFI:
        r_value(u"Wi-Fi", u"Donanım yok");
        r_note(u"Bu sistemde Wi-Fi sürücüsü yoktur; sanal makinelerde kablosuz bağdaştırıcı da bulunmaz.");
        break;
    case P_BT:
        r_value(u"Bluetooth", u"Donanım yok");
        r_note(u"Bluetooth sürücüsü yoktur. Klavye ve fare USB üzerinden çalışır.");
        break;
#ifdef TALA_LINUX
    case P_NET: {
        KAg g[6];
        int n = k_ag(g, 6), bagli = 0;
        for (int i = 0; i < n; i++) {
            CH ad[32], adr[48];
            sfrom(ad, g[i].ad, 32);
            sfrom(adr, g[i].ip[0] ? g[i].ip : g[i].mac, 48);
            bagli |= g[i].ip[0] != 0;
            fmt(v, 128, u"%s", g[i].ip[0] ? adr : g[i].kablo ? u"Adres bekleniyor…" : u"Kablo takılı değil");
            Row *r = r_value(u"", v);
            fmt(rbuf(r) + 64, 64, u"%s (%s)", g[i].kablosuz ? u"Wi-Fi" : u"Ethernet", ad);
            r->label = rbuf(r) + 64;
            sfrom(adr, g[i].mac, 48);
            r_value(u"    Donanım adresi", adr);
        }
        if (!n) r_value(u"Ethernet", u"Bağdaştırıcı yok");
        r_value(u"İnternet", bagli ? u"Bağlı" : u"Bağlı değil");
        ayar_ag();
        r_note(u"Ağ adresi otomatik alınır (DHCP). Sanal makinede ağ kartının takılı olması yeterlidir.");
        break;
    }
#else
    case P_NET: {
        SNPMODE *m[4];
        int n = net_adapters(m, 4);
        if (!n) r_value(u"Ethernet", u"Bağdaştırıcı yok");
        for (int i = 0; i < n; i++) {
            const u8 *mac = m[i]->current.a;
            static const CH *hx = u"0123456789abcdef";
            CH t[24];
            for (int k = 0; k < 6; k++) {
                t[3 * k] = hx[mac[k] >> 4];
                t[3 * k + 1] = hx[mac[k] & 15];
                t[3 * k + 2] = k < 5 ? u':' : 0;
            }
            Row *r = r_value(u"", t);
            fmt(rbuf(r) + 64, 64, u"Ethernet %d (%s)", i + 1, m[i]->media ? u"kablo takılı" : u"kablo yok");
            r->label = rbuf(r) + 64;
        }
        r_value(u"İnternet", u"Desteklenmiyor");
        r_note(u"Bağdaştırıcı bilgisi aygıt yazılımından okunur. Hafif kipte ağ yığını yoktur; internet için Linux katmanıyla açın.");
        break;
    }
#endif
    case P_BATTERY:
        r_value(u"Pil durumu", u"Okunamıyor");
        r_popup(u"Ekranı uyut", &cfg.sleep_after, O_SLEEP, V_SLEEP, 5);
        r_popup(u"Ekran koruyucu", &cfg.saver_after, O_SAVER_AFTER, V_SAVER_AFTER, 6);
        r_note(u"UEFI'de standart bir pil arayüzü yoktur; dizüstünde pil yüzdesi gösterilemez.");
        break;
    case P_GENERAL:
        r_link(u"Hakkında", P_ABOUT);
        r_link(u"Yazılım Güncelleme", P_UPDATE);
        r_link(u"Depolama", P_STORAGE);
        r_link(u"Yakınla Paylaşım", P_SHARE);
        r_link(u"Oturum Açma Öğeleri", P_LOGIN);
        r_link(u"Dil ve Bölge", P_LANGUAGE);
        r_link(u"Tarih ve Saat", P_DATETIME);
        r_link(u"Paylaşma", P_SHARING);
        r_link(u"Zaman Makinesi", P_BACKUP);
        r_link(u"Aktar veya Sıfırla", P_RESET);
        r_link(u"Başlangıç Diski", P_STARTUP);
        break;
    case P_ACCESS:
        r_title(u"Görme");
        r_toggle(u"Hareketi azalt (animasyonları kapat)", &cfg.reduce_motion);
        r_toggle(u"Saydamlığı azalt", &cfg.reduce_transp);
        r_toggle(u"Kontrastı artır", &cfg.contrast);
        r_toggle(u"Renkleri ters çevir", &cfg.invert);
        r_toggle(u"Gri tonlama", &cfg.gray);
        r_toggle(u"Yakınlaştırma (⌃⌥ + / −, ⌃⌥0 sıfırlar)", &cfg.zoom_on);
        r_popup(u"İmleç boyutu", &cfg.cursor_size, O_CURSOR, V_012, 3);
        r_title(u"Fiziksel ve Motor");
        r_toggle(u"Fare Tuşları (8/2/4/6 ve 5)", &cfg.mousekeys);
        r_note(u"⌃⌥ + ok tuşları imleci her zaman oynatır; ⌃⌥↩ tıklar, ⌃⌥Boşluk basılı tutar.");
        break;
    case P_APPEARANCE:
        r_custom(CU_APPEARANCE);
        r_custom(CU_ACCENT);
        break;
    case P_SIRI:
#ifdef TALA_LINUX
        r_button(u"Sesli Asistan", u"Aç", B_ASISTAN);
        r_note(u"Türkçe konuşarak ya da yazarak soru sorun, uygulama açtırın. Her şey bu bilgisayarda çalışır; sesiniz ve sorularınız internete gönderilmez.");
        r_note(u"İlk açılışta 2,8 GB'lık modelleri indirmeniz istenir. En az 6 GB bellek gerekir. Yanıtlar yanlış olabilir; önemli bilgileri doğrulayın.");
#else
        r_value(u"Sesli asistan", u"Hafif kipte yok");
#endif
        break;
    case P_CC:
        r_title(u"Menü Çubuğunda Göster");
        r_toggle(u"Spotlight simgesi", &cfg.show_spot);
        r_toggle(u"Denetim Merkezi simgesi", &cfg.show_cc);
        r_toggle(u"Klavye dili", &cfg.show_input);
        r_toggle(u"Tarih", &cfg.show_date);
        r_toggle(u"Saniyeler", &cfg.seconds);
        break;
    case P_DOCK:
        r_title(u"Dock");
        r_slider(u"Boyut", &cfg.dock, 40, 80);
        r_toggle(u"Büyütme", &cfg.magnify);
        r_slider(u"Büyütme boyutu", &cfg.magsize, 64, 128);
        r_toggle(u"Dock'u otomatik gizle", &cfg.autohide);
        r_popup(u"Pencereleri küçültme efekti", &cfg.min_effect, O_MINFX, V_01, 2);
        r_toggle(u"Açık uygulama göstergeleri", &cfg.indicators);
        r_title(u"Masaüstü");
        r_toggle(u"Diskleri göster", &cfg.show_disk);
        r_toggle(u"Duvar kâğıdına tıklayınca masaüstünü göster", &cfg.reveal);
        r_title(u"Sıcak Köşeler");
        r_popup(u"Sol üst", &cfg.corner[0], O_CORNER, V_CORNER, 9);
        r_popup(u"Sağ üst", &cfg.corner[1], O_CORNER, V_CORNER, 9);
        r_popup(u"Sol alt", &cfg.corner[2], O_CORNER, V_CORNER, 9);
        r_popup(u"Sağ alt", &cfg.corner[3], O_CORNER, V_CORNER, 9);
        break;
    case P_DISPLAYS: {
        r_custom(CU_DISPLAY);
#ifdef TALA_LINUX
        if (basit_ekran()) {
            r_button(u"Basit ekran sürücüsü", u"Kartın Sürücüsünü Dene…", B_EKRAN);
            r_note(u"Ekran kartınızın sürücüsü masaüstünü açamadığı için bilgisayarın kendi ekran kipi kullanılıyor. Çözünürlük değişmez, oyunlar yavaş çalışır.");
        } else if (nvidia_kapali()) {
            r_button(u"NVIDIA sürücüsü", u"Dene…", B_NVIDIA);
            r_note(u"NVIDIA kartların açık kaynak sürücüsü bazı bilgisayarlarda açılışta takıldığı için kapalıdır. Kapalıyken çözünürlük değişmez, oyunlar yavaş çalışır.");
        }
#endif
        r_title(u"Çözünürlük");
        for (int i = 0; i < nvmodes; i++) {
            Row *r = radd(R_CHECK, NULL);
            int wd = vmodes[i].w, ht = vmodes[i].h;
            const CH *asp = wd * 9 == ht * 16 ? u"16:9" : wd * 10 == ht * 16 ? u"16:10" : wd * 3 == ht * 4 ? u"4:3" : wd * 4 == ht * 5 ? u"5:4" : u"";
            fmt(rbuf(r), 128, u"%d × %d   %s", wd, ht, asp);
            r->label = rbuf(r);
            r->val = wd == W && ht == H;
            r->id = i;
        }
        r_title(u"Parlaklık ve Renk");
        r_slider(u"Parlaklık", &cfg.brightness, 30, 100);
        r_toggle(u"Gece Işığı (sıcak renkler)", &cfg.night);
        r_slider(u"Sıcaklık", &cfg.warmth, 0, 100);
        r_toggle(u"Güvenli çizim (ekran donarsa; ⌃⌥B)", &cfg.safe_blit);
        break;
    }
    case P_SAVER:
        r_popup(u"Ekran koruyucu", &cfg.saver_style, O_SAVER, V_01, 2);
        r_popup(u"Şu kadar süre sonra başlat", &cfg.saver_after, O_SAVER_AFTER, V_SAVER_AFTER, 6);
        r_button(u"Önizleme", u"Şimdi Dene", B_SAVER_NOW);
        break;
    case P_SPOTLIGHT:
        r_title(u"Arama sonuçlarında göster");
        r_toggle(u"Uygulamalar", &cfg.spot_apps);
        r_toggle(u"Dosya ve klasörler", &cfg.spot_files);
        r_toggle(u"Sistem Ayarları", &cfg.spot_settings);
        r_toggle(u"Hesap makinesi", &cfg.spot_calc);
        r_note(u"Spotlight'ı ⌘Boşluk ile açın.");
        break;
    case P_WALL:
        r_custom(CU_WALLGRID);
        r_popup(u"Duvar kâğıdını otomatik değiştir", &cfg.shuffle, O_SHUFFLE, V_SHUFFLE, 5);
        break;
    case P_NOTIF:
        r_toggle(u"Rahatsız Etme", &cfg.dnd);
        r_toggle(u"Kilit ekranında bildirimleri göster", &cfg.notif_lock);
        r_title(u"Uygulama Bildirimleri");
        r_toggle(u"Anımsatıcılar", &cfg.notif_rem);
        r_toggle(u"Takvim", &cfg.notif_cal);
        r_toggle(u"Saat", &cfg.notif_clock);
        r_toggle(u"Sistem", &cfg.notif_sys);
        r_button(u"Bildirimleri dene", u"Deneme Bildirimi", B_TEST_NOTIF);
        break;
    case P_SOUND:
#ifdef TALA_LINUX
        ;
        char kart[64];
        if (k_ses_karti(kart, 64)) {
            sfrom(v, kart, 128);
            r_value(u"Çıkış aygıtı", v);
            r_slider(u"Ses düzeyi", &cfg.ses, 0, 100);
            r_note(u"Tarayıcıdaki videolar ve Linux uygulamaları bu aygıttan duyulur.");
            break;
        }
#endif
        r_value(u"Çıkış aygıtı", u"Yok");
        r_value(u"Giriş aygıtı", u"Yok");
        r_note(u"Ses aygıtı bulunamadı; uyarılar ekranda gösterilir.");
        break;
    case P_FOCUS:
        r_toggle(u"Rahatsız Etme", &cfg.dnd);
        r_toggle(u"Zamanlanmış odak", &cfg.focus_sched);
        r_popup(u"Başlangıç", &cfg.focus_from, O_FROM, V_FROM, 5);
        r_popup(u"Bitiş", &cfg.focus_to, O_TO, V_TO, 5);
        r_note(u"Odak açıkken bildirim afişleri gösterilmez; Bildirim Merkezi'nde birikir.");
        break;
    case P_SCREENTIME: {
        duration_text(a, 32, st_total());
        r_value(u"Bugün toplam", a);
        u32 max = 1;
        for (int i = 0; i < napp; i++) max = st_sec[i] > max ? st_sec[i] : max;
        r_title(u"En çok kullanılanlar");
        int any = 0;
        for (int i = 0; i < napp; i++) {
            if (st_sec[i] < 1 || !APPS[i].name) continue;
            any = 1;
            Row *r = radd(R_BAR, APPS[i].name);
            r->val = (int)(st_sec[i] * 1000u / max);
            r->id = i;
            duration_text(rbuf(r), 128, st_sec[i]);
            r->value = rbuf(r);
        }
        if (!any) r_value(u"Henüz veri yok", u"");
        r_popup(u"Günlük sınır", &cfg.st_limit, O_STLIMIT, V_STLIMIT, 5);
        r_button(u"Bugünün verisi", u"Sıfırla", B_ST_RESET);
        break;
    }
    case P_LOCK:
        r_popup(u"Boştayken ekranı kilitle", &cfg.autolock, O_SLEEP, V_SLEEP, 5);
        r_popup(u"Boştayken ekranı uyut", &cfg.sleep_after, O_SLEEP, V_SLEEP, 5);
        r_toggle(u"Kilit ekranında büyük saat", &cfg.big_clock);
        r_button(u"Kilit ekranı mesajı", u"Düzenle", B_LOCK_MSG);
        r_link(u"Parola", P_PASSWORD);
        if (cfg.lockdown) r_note(u"Kilitli Mod açık: ekran en geç 1 dakikada kilitlenir.");
        break;
    case P_PRIVACY:
#ifdef TALA_LINUX
        ayar_gizlilik();
#else
        r_value(u"Konum Servisleri", u"Donanım yok");
        r_value(u"Kamera", u"Donanım yok");
        r_value(u"Mikrofon", u"Donanım yok");
#endif
        r_value(u"Analiz ve İyileştirme", u"Veri toplanmaz");
        DIS(r_value(u"Makine kaydı", makine_kayitli[0] ? u"Kayıtlı" : u"Kayıtlı değil");)
        r_value(u"Disk Şifreleme", u"Kapalı (desteklenmiyor)");
        r_title(u"Güvenlik");
        r_custom(CU_LOCKDOWN);
        if (cfg.lockdown) r_button(u"Kilitli Mod açık", u"Kapat…", B_LOCKDOWN_OFF);
        else r_button(u"Kilitli Mod", u"Aç…", B_LOCKDOWN_ON);
        r_note(u"Apple'ın Lockdown Mode'unun basit bir karşılığıdır; gerçek bir güvenlik garantisi vermez. Disk şifrelenmediği için diske erişen biri ayarları silebilir.");
        break;
    case P_PASSWORD:
        r_value(u"Parola", cfg.pass_hash[0] ? u"Ayarlı" : u"Yok");
        r_button(u"Parola", cfg.pass_hash[0] ? u"Değiştir" : u"Parola Belirle", B_PASS_SET);
        if (cfg.pass_hash[0] && !cfg.lockdown) r_button(u"Parolayı kaldır", u"Kaldır", B_PASS_REMOVE);
        r_note(u"Parola tuzlanmış SHA-256 özeti olarak saklanır. Parmak izi okuyucu desteklenmez.");
        break;
    case P_USERS:
        r_custom(CU_AVATAR);
        r_value(u"Hesap türü", u"Yönetici");
        r_button(u"Kullanıcı adı", u"Adı Değiştir", B_NAME);
        r_link(u"Parola", P_PASSWORD);
        DIS(r_value(u"Linux kullanıcısı", u"tala");
            r_value(u"Yönetici yetkisi (sudo)", cfg.pass_hash[0] ? u"Kilit ekranı parolanızla" : u"Parola belirlenmedi, sorulmaz");)
        break;
    case P_ACCOUNTS:
        r_value(u"E-posta, takvim ve kişiler", u"Desteklenmiyor");
        r_link(u"TALA Hesabı", P_ACCOUNT);
        r_note(u"E-posta ve takvim hesaplarınızı tarayıcıda kullanabilirsiniz. TALA Hesabı'na web'den giriş yapılır.");
        break;
    case P_GAMECENTER:
        r_value(u"Oyun Merkezi", u"Desteklenmiyor");
        r_note(u"Çevrimiçi oyun hizmeti ağ gerektirir. Satranç çevrimdışı oynanır.");
        break;
    case P_WALLET:
        r_value(u"Ödeme yöntemleri", u"Desteklenmiyor");
        r_note(u"Ödeme için ağ, güvenli öğe ve NFC donanımı gerekir; TALA-OS hiçbir ödeme bilgisi tutmaz.");
        break;
    case P_KEYBOARD: {
        r_seg(u"Giriş kaynağı", &cfg.kb, O_KB, V_012, 3);
        r_title(u"Klavye Kısayolları (⌘ = Ctrl veya sağ ⌘)");
        static const CH *sc[][2] = {
            {u"Spotlight", u"⌘Boşluk"}, {u"Uygulama değiştir", u"⌘Tab"}, {u"Pencereyi kapat", u"⌘W"},
            {u"Uygulamadan çık", u"⌘Q"}, {u"Küçült (Shift: ağır çekim)", u"⌘M"}, {u"Mission Control", u"F3"},
            {u"Uygulamalar", u"F4"}, {u"Masaüstünü göster", u"F11"}, {u"Ekran resmi", u"⌘⇧3 / F12"},
            {u"Ekranı kilitle", u"⌘L"}, {u"Güvenli çizim", u"⌃⌥B"}};
        for (int i = 0; i < 11; i++) r_value(sc[i][0], sc[i][1]);
#ifdef TALA_LINUX
        r_title(u"Tuş yineleme");
        r_popup(u"Yineleme hızı", &cfg.tekrar, O_TEKRAR, V_012, 3);
        r_popup(u"Yinelemeden önceki gecikme", &cfg.gecikme, O_GECIKME, V_012, 3);
#else
        r_note(u"Tuş yineleme hızı aygıt yazılımı tarafından belirlenir.");
#endif
        break;
    }
    case P_MOUSE:
        r_toggle(u"Doğal kaydırma", &cfg.natural);
        r_slider(u"İmleç hızı (göreli fare)", &cfg.tracking, 1, 10);
        r_popup(u"Çift tıklama hızı", &cfg.dclick, O_DCLICK, V_012, 3);
        r_toggle(u"Sağ tuşu birincil yap", &cfg.swap);
        r_note(u"Sanal tablette imleç hızını ana bilgisayar belirler.");
        break;
    case P_TRACKPAD:
        r_value(u"İzleme dörtgeni", u"Bağlı değil");
        r_note(u"USB fare veya tablet kullanılır. İki parmak hareketleri desteklenmez.");
        break;
    case P_PRINTERS:
        r_value(u"Yazıcılar", u"Yok");
        r_note(u"Yazıcı ve tarayıcı desteği yoktur: USB yazıcı sürücüsü ve ağ bulunmaz.");
        break;
    case P_ABOUT:
        r_custom(CU_COMPUTER);
        cpu_name(v, 128);
        r_value(u"İşlemci", v);
        fmt(v, 128, u"%d GB", (int)((ram_mb + 512) / 1024));
        r_value(u"Bellek", v);
        r_value(u"Mimari", ARCH_LONG);
        fmt(v, 128, u"%d × %d", W, H);
        r_value(u"Ekran", v);
#ifdef TALA_LINUX
        ayar_hakkinda();
#else
        r_value(u"Aygıt yazılımı", ST->vendor);
#endif
        r_value(u"Bilgisayar adı", cfg.computer);
        r_value(u"TALA-OS", TALA_VERSION);
        r_link(u"Depolama", P_STORAGE);
        break;
    case P_UPDATE:
        r_value(u"Yüklü sürüm", u"TALA-OS " TALA_VERSION);
        r_value(u"Otomatik güncelleme", u"Yok");
        r_note(u"Yeni sürümler tala-os.com.tr adresinde yayınlanır. Uygulamalar Uygulama Mağazası'ndan güncellenir.");
        DIS(r_button(u"Yeni sürümler", u"Sürüm Sayfasını Aç", B_SURUMLER);)
        break;
    case P_STORAGE: {
        r_custom(CU_STORAGE);
#ifdef TALA_LINUX
        r_value(u"Dosyaların yeri", k_saklama() ? u"Disk (kalıcı)" : u"Geçici bellek (kapatınca silinir)");
        for (int i = 0; i < nbosdisk && !k_saklama(); i++) {
            size_text(a, 32, bosdisk[i].boy);
            Row *r = radd(R_BUTTON, NULL);
            fmt(rbuf(r), 128, u"Boş disk: %s, %s", bosdisk[i].ad[0] ? bosdisk[i].ad : bosdisk[i].aygit, a);
            r->label = rbuf(r);
            r->value = u"Bu Diski Kullan…";
            r->id = (i16)(B_DISK + i);
        }
        if (!k_saklama() && !nbosdisk) r_note(u"Kalıcı saklamak için sanal makineye boş bir disk ekleyin ya da ISO'yu USB belleğe yazıp oradan açın.");
#endif
        static const struct { const CH *n, *p; } cat[] = {{u"Notlar", u"\\TALA\\Notlar"}, {u"Belgeler", u"\\Belgeler"},
            {u"Resimler", u"\\Resimler"}, {u"Yedekler", u"\\Yedekler"}, {u"Çöp Sepeti", u"\\TALA\\TRASH"},
            {u"Sistem", u"\\TALA\\SYS"}};
        static u64 sizes[6];
        static u32 gen;
        if (gen != fs_gen) {
            gen = fs_gen;
            for (int i = 0; i < 6; i++) sizes[i] = dir_size(cat[i].p, 0);
        }
        for (int i = 0; i < 6; i++) {
            size_text(a, 32, sizes[i]);
            r_value(cat[i].n, a);
        }
        r_button(u"Çöp Sepeti", u"Boşalt", B_EMPTY_TRASH);
        r_button(u"Ekran resimleri", u"Tümünü Sil", B_DELETE_SHOTS);
        break;
    }
    case P_SHARE:
        r_value(u"Yakınla paylaşım", u"Desteklenmiyor");
        r_note(u"Yakındaki aygıtlarla paylaşım için Wi-Fi ve Bluetooth gerekir.");
        break;
    case P_LOGIN:
        r_title(u"Oturum açınca şu uygulamaları aç");
        for (int i = 0; i < APP_COUNT; i++) {
            if (!uyg_listede(i)) continue;
            login_flags[i] = (cfg.login_mask >> i) & 1;
            r_toggle(APPS[i].name, &login_flags[i]);
        }
        break;
    case P_LANGUAGE:
        for (int i = 0; i < NDIL; i++) {
            Row *r = radd(R_CHECK, NULL);
            const CH *ad = dil_bul(&dil_ad, dil_ozet(DILLER[i].ad));
            scpy(rbuf(r), ad ? ad : DILLER[i].ad, 64);
            r->label = rbuf(r);
            r->val = cfg.dil == i;
            r->id = (i16)(1000 + i);
        }
        r_title(u"Bölge");
        r_seg(u"Haftanın ilk günü", &cfg.week_start, O_WEEK, V_01, 2);
        r_seg(u"Menü çubuğu tarih biçimi", &cfg.date_fmt, O_DATEFMT, V_01, 2);
        r_toggle(u"24 saat biçimi", &cfg.h24);
        r_note(u"Açık Linux uygulamaları yeni dili yeniden açılınca kullanır.");
        break;
    case P_DATETIME: {
        Row *r = radd(R_STEP, u"Saat dilimi");
        r->var = &cfg.tz;
        r->min = -12;
        r->max = 14;
        fmt(rbuf(r), 128, u"UTC%s%d", cfg.tz < 0 ? u"−" : u"+", iabs(cfg.tz));
        r->value = rbuf(r);
        r_toggle(u"24 saat biçimi", &cfg.h24);
        r_toggle(u"Saniyeleri göster", &cfg.seconds);
        CH t[24];
        clock_text(t, 24, now_t, 1);
        fmt(v, 128, u"%d %s %d, %s", now_t.day, AY((now_t.month + 11) % 12), now_t.year, t);
        r_value(u"Şu an", v);
#ifdef TALA_LINUX
        r_value(u"Sistemin saat dilimi", sis.dilim);
        r_value(u"İnternet saatiyle eşitleme", sis.esitlendi ? u"Eşitlendi" : u"Henüz eşitlenmedi");
        r_note(u"Seçtiğiniz saat dilimi Arch Linux'a da yazılır; açık uygulamalar yeniden açılınca kullanır.");
#else
        r_note(u"Saat, aygıt yazılımının gerçek zaman saatinden (UTC) okunur.");
#endif
        break;
    }
    case P_SHARING:
        r_value(u"Bilgisayar adı", cfg.computer);
        r_button(u"Ad", u"Değiştir", B_COMPUTER);
        r_value(u"Dosya ve ekran paylaşımı", u"Desteklenmiyor");
#ifdef TALA_LINUX
        r_value(u"Ağdaki ad", sis.ad);
        r_note(u"Bilgisayar adı Arch Linux'a da yazılır; ağdaki ad bundan türetilir.");
#else
        r_note(u"Paylaşım hizmetleri ağ gerektirir. Bilgisayar adı Terminal'de görünür.");
#endif
        break;
    case P_BACKUP: {
        CH dir[260];
        r_value(u"Son yedek", latest_backup(dir, 260) ? path_name(dir) : u"Yok");
        r_button(u"Masaüstü, Belgeler, Resimler, Notlar", u"Şimdi Yedekle", B_BACKUP);
        r_button(u"Son yedeği geri yükle", u"Geri Yükle…", B_RESTORE);
        r_note(u"Yedekler aynı diskte \\Yedekler klasöründe tutulur; diskin kaybına karşı korumaz.");
        break;
    }
    case P_RESET:
        r_note(u"Tüm belgeler, resimler, notlar, anımsatıcılar, takvim etkinlikleri, yedekler ve ayarlar kalıcı olarak silinir.");
        r_button(u"Tüm İçeriği ve Ayarları Sil", u"Sil…", B_ERASE);
#ifdef TALA_LINUX
        if (sis.pacman) {
            r_title(u"Arch Linux");
            if (k_saklama()) r_button(u"pacman ile yapılan değişiklikler", u"Sıfırla…", B_SISTEM_SIFIRLA);
            r_note(k_saklama() ? u"Yalnızca sistem ilk günkü hâline döner; dosyalarınız ve ayarlarınız kalır." : u"Bu oturum geçici olduğu için sistem değişiklikleri kapatınca kendiliğinden silinir.");
        }
#endif
        break;
    case P_STARTUP:
        r_value(u"Başlangıç diski", u"TALA HD");
        r_button(u"Bilgisayar", u"Yeniden Başlat", B_RESTART);
        r_button(u"Bilgisayar", u"Kapat", B_SHUTDOWN);
        r_button(u"Aygıt yazılımı ayarları", u"Yeniden Başlat", B_FIRMWARE);
        break;
    }
}

/* ================= cizim ================= */
static int gx_, gw_;
static int row_h(const Row *r) { return r->kind == R_CHECK ? 34 : r->kind == R_BAR ? 32 : 40; }
static int is_boxed(const Row *r) { return r->kind >= R_TOGGLE && r->kind <= R_STEP; }

static int draw_custom(const Row *r, int y) {
    CH v[96], a[32], b[32];
    switch (r->id) {
    case CU_AVATAR:
        avatar(gx_ + gw_ / 2, y + 42, 36);
        text_c(FT(F_B22), gx_ + gw_ / 2, y + 88, cfg.user, T.text);
        text_c(FT(F_R11), gx_ + gw_ / 2, y + 116, u"Yönetici", T.text2);
        return 146;
    case CU_TALA: { /* hesap sayfasi: karekod ve adres (tools/mkassets.m, account-url.txt) */
        const AEntry *q = asset("qr"), *u = asset("url");
        int k = q ? imax(148 / ((int)q->w + 8), 1) : 0, box = q ? ((int)q->w + 8) * k : 0, h = imax(box + 28, 120);
        int tx = gx_ + 14 + (box ? box + 16 : 0), tw = gx_ + gw_ - 14 - tx;
        rrect(gx_, y, gw_, h, 10, T.card);
        if (q) { /* kod koyu temada da beyaz zemin uzerinde okunur */
            const u8 *m = apack + q->off;
            rrect(gx_ + 14, y + 14, box, box, 6, RGB(0xFFFFFF));
            for (u32 j = 0; j < q->h; j++)
                for (u32 i = 0; i < q->w; i++)
                    if (m[j * q->w + i]) fill(gx_ + 14 + ((int)i + 4) * k, y + 14 + ((int)j + 4) * k, k, k, RGB(0x111113));
        }
#ifdef TALA_LINUX
        text(FT(F_S14), tx, y + 16, u"Tercihleriniz hesabınıza kaydedilir", T.text);
#else
        text(FT(F_S14), tx, y + 16, u"Şu anda bulut yok, yalnızca giriş var", T.text);
#endif
        int n = wrap_text(FT(F_R11), 
#ifdef TALA_LINUX
                          u"Aşağıdaki düğme hesap sayfasını tarayıcıda açar; karekodu telefonunuzla da okutabilirsiniz. Notlarınız ve dosyalarınız bu bilgisayarda kalır."
#else
                          u"Hafif kipte internet olmadığı için buradan giriş yapılamaz. Karekodu telefonunuzla okutun veya adresi başka bir tarayıcıda açın. Notlarınız, dosyalarınız ve ayarlarınız bu bilgisayarda kalır."
#endif
                          ,
                          tw, tx, y + 40, 16, T.text2, 1, 0);
        CH adres[128] = u"Hesap adresi bu derlemeye eklenmemiş.";
        if (u) sfrom(adres, (const char *)(apack + u->off), 128);
        text_fit(FT(F_M13), tx, y + 48 + n * 16, tw, adres, T.accent);
        return h + 16;
    }
    case CU_COMPUTER:
        rrect(gx_, y, gw_, 92, 10, T.card);
        icon(IC_COMPUTER, gx_ + 14, y + 14, 64, 255);
        text(FT(F_S15), gx_ + 92, y + 22, cfg.computer, T.text);
        fmt(v, 96, u"TALA-OS %s · %s", TALA_VERSION, ARCH_NAME);
        text(FT(F_R13), gx_ + 92, y + 46, v, T.text2);
        return 108;
    case CU_APPEARANCE: {
        rrect(gx_, y, gw_, 130, 10, T.card);
        text(FT(F_R13), gx_ + 14, y + 16, u"Görünüş", T.text);
        static const CH *names[] = {u"Açık tema", u"Koyu", u"Otomatik"};
        int cur = cfg.auto_dark ? 2 : cfg.dark;
        for (int i = 0; i < 3; i++) {
            int x = gx_ + gw_ - 300 + i * 100, yy = y + 16;
            if (cur == i) rline(x - 4, yy - 4, 96, 70, 11, 3, T.accent);
            u32 bg = i == 1 ? RGB(0x2A2A2E) : RGB(0xDDE3EC);
            rrect(x, yy, 88, 62, 8, bg);
            if (i == 2) rrect_full(x + 44, yy, 44, 62, 0, 8, 8, 0, RGB(0x2A2A2E), RGB(0x2A2A2E));
            rrect(x + 14, yy + 13, 74, 49, 6, i == 1 ? RGB(0x46464C) : RGB(0xFFFFFF));
            if (i == 2) rrect_full(x + 44, yy + 13, 44, 49, 0, 6, 6, 0, RGB(0x46464C), RGB(0x46464C));
            circle(x + 21.0f, yy + 20.0f, 2.4f, RGB(0xFF5F57));
            circle(x + 28.0f, yy + 20.0f, 2.4f, RGB(0xFEBC2E));
            circle(x + 35.0f, yy + 20.0f, 2.4f, RGB(0x28C840));
            rrect(x + 21, yy + 30, 48, 5, 2, i == 1 ? RGB(0x8E8E93) : RGB(0xC7C7CC));
            rrect(x + 21, yy + 40, 34, 5, 2, T.accent);
            text_c(FT(F_R13), x + 44, yy + 72, names[i], T.text);
            hit(x, yy, 88, 90, 110, i);
        }
        return 146;
    }
    case CU_ACCENT:
        rrect(gx_, y, gw_, 56, 10, T.card);
        text(FT(F_R13), gx_ + 14, y + 20, u"Vurgu rengi", T.text);
        for (int i = 0; i < 8; i++) {
            float cx = (float)(gx_ + gw_ - 24 - (7 - i) * 28), cy = y + 28.0f;
            circle(cx, cy, 10, RGB(ACCENTS[i][cfg.dark]));
            ring(cx, cy, 10, 1, RGBA(0x000000, 40));
            if (cfg.accent == i) circle(cx, cy, 3.5f, RGB(0xFFFFFF));
            hit((int)cx - 12, (int)cy - 12, 24, 24, 111, i);
        }
        return 72;
    case CU_WALLGRID: {
        rrect(gx_, y, gw_, 140, 10, T.card);
        int i = iclamp(cfg.wall, 0, imax(nwall - 1, 0));
        blit(gx_ + 14, y + 14, wall_thumb[i], 200, 112, 255);
        text(FT(F_S15), gx_ + 230, y + 46, wall_names[i], T.text);
        text(FT(F_R13), gx_ + 230, y + 72, wall_from_mac ? u"Bu Mac'in duvar kâğıdı" : u"TALA duvar kâğıdı", T.text2);
        int yy = y + 156, cols = imax((gw_ + 12) / 172, 1);
        for (int k = 0; k < nwall; k++) {
            int x = gx_ + (k % cols) * 172, ty = yy + (k / cols) * 126;
            if (k == cfg.wall) rline(x - 3, ty - 3, 166, 96, 10, 3, T.accent);
            blit_scaled((float)x, (float)ty, 160, 90, wall_thumb[k], 200, 112, 200, 255);
            text_cfit(FT(F_R11), x + 80, ty + 98, 160, wall_names[k], T.text2);
            hit(x, ty, 160, 112, 113, k);
        }
        return 156 + ((nwall + cols - 1) / cols) * 126 + 4;
    }
    case CU_DISPLAY: {
        rrect(gx_, y, gw_, 150, 10, T.card);
        int bw = iclamp(100 * W / imax(H, 1), 100, 200);
        rrect(gx_ + gw_ / 2 - bw / 2 - 6, y + 14, bw + 12, 112, 8, RGB(0x1D1D1F));
        blit_scaled((float)(gx_ + gw_ / 2 - bw / 2), (float)(y + 20), (float)bw, 100,
                    wall_thumb[iclamp(cfg.wall, 0, imax(nwall - 1, 0))], 200, 112, 200, 255);
        fmt(v, 96, u"Ekran · %d × %d", W, H);
        text_c(FT(F_R11), gx_ + gw_ / 2, y + 132, v, T.text2);
        return 166;
    }
    case CU_STORAGE: {
        u64 total, freeb;
        fs_space(&total, &freeb);
        rrect(gx_, y, gw_, 70, 10, T.card);
        size_text(a, 32, total - freeb);
        size_text(b, 32, total);
        fmt(v, 96, u"TALA HD — %s / %s kullanılıyor", a, b);
        text(FT(F_R13), gx_ + 14, y + 12, v, T.text);
        int bw = gw_ - 28;
        rrect(gx_ + 14, y + 40, bw, 14, 4, cfg.dark ? RGB(0x48484A) : RGB(0xE5E5EA));
        if (total >= 1000) rrect(gx_ + 14, y + 40, imax((int)((total - freeb) / (total / 1000)) * bw / 1000, 8), 14, 4, T.accent);
        return 86;
    }
    case CU_LOCKDOWN:
        rrect(gx_, y, gw_, 100, 10, T.card);
        circle(gx_ + 36.0f, y + 36.0f, 20, cfg.lockdown ? RGB(0xFF9F0A) : RGB(0x8E8E93));
        sym("shield", 18, gx_ + 36, y + 36, RGB(0xFFFFFF));
        text(FT(F_S14), gx_ + 70, y + 18, cfg.lockdown ? u"Kilitli Mod açık" : u"Kilitli Mod kapalı", T.text);
        wrap_text(FT(F_R11), u"Saldırı yüzeyini küçültür: dosya önizlemeleri ve indirilenlerden açma kapatılır, ekran 1 dakikada kilitlenir, kilitlerken pano silinir, kilit ekranında bildirim gösterilmez ve kilitliyken yeni USB aygıtları tanınmaz.",
                  gw_ - 86, gx_ + 70, y + 40, 15, T.text2, 1, 0);
        return 116;
    }
    return 0;
}

static void settings_row(const Row *r, int i, int y, int h) {
    const Font *f = FT(F_R13);
    int ty = y + (h - lineh(f)) / 2, right = gx_ + gw_ - 14;
    switch (r->kind) {
    case R_TOGGLE:
        text_fit(f, gx_ + 14, ty, gw_ - 90, r->label, T.text);
        toggle(gx_ + gw_ - 54, y + (h - 22) / 2, *r->var, 100 + i, 101, i);
        break;
    case R_VALUE:
        text_fit(f, gx_ + 14, ty, gw_ / 2, r->label, T.text);
        text_r(f, right, ty, r->value, T.text2);
        break;
    case R_SEG: {
        text_fit(f, gx_ + 14, ty, gw_ - 300, r->label, T.text);
        int sw_ = r->nopts * 88, x = right - sw_;
        int sel = 0;
        for (int k = 0; k < r->nopts; k++)
            if (*r->var == (r->vals ? r->vals[k] : k)) sel = k;
        segmented(x, y + 6, sw_, 28, r->opts, r->nopts, sel, 8 + i, 0);
        for (int k = 0; k < r->nopts; k++) hit(x + k * 88, y + 6, 88, 28, 103, i * 16 + k);
        break;
    }
    case R_SLIDER:
        text_fit(f, gx_ + 14, ty, gw_ - 270, r->label, T.text);
        slider(right - 236, y + (h - 22) / 2, 236, (*r->var - r->min) * 1000 / imax(r->max - r->min, 1), 102, i);
        break;
    case R_BUTTON: {
        int bw = textw(FT(F_R13), r->value) + 32;
        text_fit(f, gx_ + 14, ty, gw_ - bw - 40, r->label, T.text);
        button(right - bw, y + (h - 26) / 2, bw, 26, r->value, 0, 104, i);
        break;
    }
    case R_CHECK:
        if (hov(gx_, y, gw_, h)) fill(gx_ + 4, y + 2, gw_ - 8, h - 4, T.hover);
        if (r->val) sym("check", 13, gx_ + 22, y + h / 2, T.accent);
        text(f, gx_ + 40, ty, r->label, T.text);
        hit(gx_, y, gw_, h, 105, i);
        break;
    case R_LINK:
        if (hov(gx_, y, gw_, h)) fill(gx_ + 4, y + 2, gw_ - 8, h - 4, T.hover);
        rrect(gx_ + 14, y + 10, 20, 20, 5, RGB(PANE_ICON[r->id].col));
        sym(PANE_ICON[r->id].s, 13, gx_ + 24, y + 20, RGB(0xFFFFFF));
        text(f, gx_ + 44, ty, r->label, T.text);
        sym("right", 13, right - 6, y + h / 2, T.text3);
        hit(gx_, y, gw_, h, 116, i);
        break;
    case R_POPUP: {
        const CH *cur = u"";
        for (int k = 0; k < r->nopts; k++)
            if (*r->var == r->vals[k]) cur = r->opts[k];
        text_fit(f, gx_ + 14, ty, gw_ / 2, r->label, T.text);
        sym("updown", 13, right - 6, y + h / 2, T.text2);
        text_r(f, right - 20, ty, cur, T.text2);
        hit(gx_ + gw_ / 2, y, gw_ / 2, h, 106, i);
        break;
    }
    case R_BAR:
        icon(APPS[r->id].icon, gx_ + 14, y + 7, 18, 255);
        text_fit(f, gx_ + 40, ty, 150, r->label, T.text);
        rrect(gx_ + 200, y + h / 2 - 4, gw_ - 290, 8, 4, cfg.dark ? RGB(0x48484A) : RGB(0xE5E5EA));
        rrect(gx_ + 200, y + h / 2 - 4, imax((gw_ - 290) * r->val / 1000, 8), 8, 4, T.accent);
        text_r(f, right, ty, r->value, T.text2);
        break;
    case R_STEP:
        text(f, gx_ + 14, ty, r->label, T.text);
        button(right - 156, y + 7, 32, 26, u"−", 0, 115, i * 16);
        text_c(FT(F_M13), right - 78, ty, r->value, T.text);
        button(right - 32, y + 7, 32, 26, u"+", 0, 115, i * 16 + 1);
        break;
    }
}

static void settings_content(SettingsSt *s, int top, int h) {
    build_pane(s);
    int y = top - s->scroll;
    for (int i = 0; i < nrows;) {
        Row *r = &rows[i];
        if (r->kind == R_NOTE) {
            int lines = wrap_text(FT(F_R11), r->label, gw_ - 8, gx_ + 4, y, 15, T.text2, 1, 0);
            y += lines * 15 + 14;
            i++;
        } else if (r->kind == R_TITLE) {
            y += 4;
            text(FT(F_S14), gx_ + 2, y, r->label, T.text);
            y += 26;
            i++;
        } else if (r->kind == R_CUSTOM) {
            y += draw_custom(r, y);
            i++;
        } else {
            int j = i, total = 0;
            while (j < nrows && is_boxed(&rows[j])) total += row_h(&rows[j++]);
            rrect(gx_, y, gw_, total, 10, T.card);
            rline(gx_, y, gw_, total, 10, 1, cfg.dark ? RGBA(0xFFFFFF, 16) : RGBA(0x000000, 16));
            for (int k = i; k < j; k++) {
                int rh = row_h(&rows[k]);
                if (k > i) fill(gx_ + 14, y, gw_ - 28, 1, T.sep);
                if (y + rh > 52 && y < h) settings_row(&rows[k], k, y, rh);
                y += rh;
            }
            y += 16;
            i = j;
        }
    }
    s->maxscroll = imax(y + s->scroll - h + 6, 0);
}

static void settings_sidebar(Win *w, SettingsSt *s, int sb, int h) {
    sidebar_bg(sb, h);
    rrect(12, 46, sb - 24, 28, 7, cfg.dark ? RGBA(0xFFFFFF, 22) : RGBA(0x000000, 16));
    sym("search", 13, 26, 60, T.text2);
    hit(12, 46, sb - 24, 28, 112, 0);
    if (s->q[0] || s->focus_search) ed_draw(&s->search, 40, 52, sb - 58, 18, F_R13, T.text, s->focus_search && win_active() == w);
    else text(FT(F_R13), 40, 52, u"Ara", T.text2);
    Rect old = clip_push(rect_(0, 80, sb, h - 80));
    int y = 84 - s->side_scroll;
    int sel_pane = s->pane >= P_ABOUT ? P_GENERAL : s->pane;
    for (int i = 0; i < NSIDEBAR; i++) {
        int p = SIDEBAR[i];
        if (p < 0) { if (!s->q[0]) y += 10; continue; }
        if (s->q[0] && !ad_uyar(PANE_NAMES[p], s->q)) continue;
        int sel = sel_pane == p;
        int ht = p == P_ACCOUNT ? 50 : 30;
        if (y + ht > 80 && y < h) {
            if (p == P_ACCOUNT) {
                if (sel) rrect(10, y, sb - 20, 50, 9, T.accent);
                avatar(34, y + 25, 18);
                text_fit(FT(F_S13), 60, y + 9, sb - 74, cfg.user, sel ? RGB(0xFFFFFF) : T.text);
                text(FT(F_R11), 60, y + 28, u"Kullanıcı Hesabı", sel ? RGBA(0xFFFFFF, 210) : T.text2);
            } else {
                if (sel) rrect(10, y, sb - 20, 30, 7, T.accent);
                else if (hov(10, y, sb - 20, 30)) rrect(10, y, sb - 20, 30, 7, T.hover);
                rrect(18, y + 5, 20, 20, 5, RGB(PANE_ICON[p].col));
                sym(PANE_ICON[p].s, 13, 28, y + 15, RGB(0xFFFFFF));
                text_fit(FT(F_R13), 46, y + 7, sb - 58, PANE_NAMES[p], sel ? RGB(0xFFFFFF) : T.text);
            }
            hit(10, imax(y, 80), sb - 20, y + ht - imax(y, 80), 100, p);
        }
        y += p == P_ACCOUNT ? 54 : 31;
    }
    s->side_max = imax(y + s->side_scroll - h + 12, 0);
    clip_pop(old);
}

static void settings_draw(Win *w, int wd, int h) {
    SettingsSt *s = w->st;
    int sb = 230;
    fill(sb, 0, wd - sb, h, T.bg2);
    gx_ = sb + 20;
    gw_ = wd - sb - 40;
    Rect view = rect_(sb + 1, 52, wd - sb, h - 52);
    Rect old = clip_push(view);
    int first = U->n;
    settings_content(s, 60, h);
    for (int i = first; i < U->n; i++) U->h[i].r = rinter(U->h[i].r, view); /* basligin altinda kalanlar tiklanmaz */
    s->scroll = iclamp(s->scroll, 0, s->maxscroll);
    clip_pop(old);
    fill(sb, 0, wd - sb, 52, T.bg2);
    int tx = sb + 22;
    if (s->pane >= P_ABOUT) {
        tool_btn(sb + 10, 12, "left", 114, 0, 1, 0);
        tx = sb + 50;
    }
    text(FT(F_S15), tx, 26 - lineh(FT(F_S15)) / 2, PANE_NAMES[s->pane], T.text);
    scpy(w->title, u"Sistem Ayarları", 96);
    settings_sidebar(w, s, sb, h);
}

static void settings_open(Win *w, const CH *arg) {
    if (!w->st) {
        SettingsSt *s = w->st = xalloc(sizeof(SettingsSt));
        ed_init(&s->search, s->q, 48, 0);
        s->pane = P_GENERAL;
    }
    if (arg) ((SettingsSt *)w->st)->pane = iclamp(atoi_(arg), 0, P_COUNT - 1);
}
static void settings_show(int pane) {
    Win *w = open_app(APP_SETTINGS, NULL);
    if (!w) return;
    SettingsSt *s = w->st;
    s->pane = pane;
    s->scroll = 0;
    w->redraw = 1;
}
static void settings_slider(Win *w, const Row *r, int x) {
    int v = slider_val(gx_ + gw_ - 14 - 236, 236, x);
    *r->var = r->min + v * (r->max - r->min) / 1000;
    settings_changed();
    w->redraw = 1;
}

/* acilir secim menusu: sonuc do_command(3000 + i) */
static int *popup_var;
static const int *popup_vals;
static void popup_open(Win *w, const Row *r, int y) {
    Menu m;
    memset(&m, 0, sizeof m);
    popup_var = r->var;
    popup_vals = r->vals;
    for (int k = 0; k < r->nopts; k++) menu_add(&m, r->opts[k], 3000 + k, NULL, *r->var == r->vals[k] ? MI_CHECK : 0);
    popup_menu(w->f.x + gx_ + gw_ - 200, w->f.y + y - 4, &m, 0);
}
static void popup_choose(int i) {
    if (!popup_var || i < 0) return;
    *popup_var = popup_vals[i];
    if (popup_var == &cfg.shuffle) cfg.shuffle = popup_vals[i];
    settings_changed();
}

static void settings_button(int id) {
#ifdef TALA_LINUX
    if (id >= B_UYG) { open_app(id - B_UYG, NULL); return; }
    if (id >= B_DISK) { disk_sor(id - B_DISK); return; }
    if (id == B_NVIDIA) {
        alert(IC_SETTINGS, u"NVIDIA sürücüsü denensin mi?", u"Bilgisayar yeniden başlar. Ekran 1 dakika içinde gelmezse bilgisayarı kapatıp açın; TALA-OS sürücüyü kendiliğinden kapatır.",
              u"Yeniden Başlat", u"Vazgeç", NULL, nvidia_cb);
        return;
    }
    if (id == B_EKRAN) {
        alert(IC_SETTINGS, u"Ekran kartının sürücüsü denensin mi?", u"Bilgisayar yeniden başlar. Görüntü yine gelmezse TALA-OS bir sonraki açılışta basit ekran sürücüsüne kendiliğinden döner.",
              u"Yeniden Başlat", u"Vazgeç", NULL, ekran_dogal_cb);
        return;
    }
    if (id == B_TALA_GIRIS) { lock_screen(1); kurulum_ac(1); return; }
    if (id == B_TALA_CIKIS) { const char *a[] = {"sudo", "-n", "/usr/lib/tala/yonet", "hesap", "cikis", NULL}; k_baslat(2402, a); return; }
    if (id == B_GUNCEL_BAK) { guncelleme_bak(); return; }
    if (id == B_GUNCELLE) { guncelleme_sor(); return; }
    if (id == B_SISTEM_SIFIRLA) { sistem_sifirla_sor(); return; }
#endif
    switch (id) {
    case B_NAME: alert(IC_USER, u"Kullanıcı Adı", u"Yeni adı yazın.", u"Kaydet", u"Vazgeç", cfg.user, user_name_cb); break;
    case B_COMPUTER: alert(IC_COMPUTER, u"Bilgisayar Adı", u"Yeni adı yazın.", u"Kaydet", u"Vazgeç", cfg.computer, computer_cb); break;
    case B_PASS_SET: alert(IC_SETTINGS, u"Parola Belirle", u"Yeni parolayı yazın.", u"Kaydet", u"Vazgeç", u"", password_cb); break;
    case B_PASS_REMOVE: alert(IC_SETTINGS, u"Parolayı Kaldır", u"Devam etmek için mevcut parolayı yazın.", u"Kaldır", u"Vazgeç", u"", remove_password_cb); break;
    case B_EMPTY_TRASH: empty_trash_ask(); break;
    case B_DELETE_SHOTS: {
        static Ent *e;
        if (!e) e = xalloc(sizeof(Ent) * 128);
        int n = fs_list(u"\\Resimler", e, 128), k = 0;
        for (int i = 0; i < n; i++)
            if (sprefix(e[i].name, u"Ekran Resmi")) {
                CH p[260];
                path_join(p, 260, u"\\Resimler", e[i].name);
                trash_item(p);
                k++;
            }
        CH msg[64];
        fmt(msg, 64, u"%d ekran resmi Çöp Sepeti'ne taşındı.", k);
        notify(IC_PHOTOS, u"Depolama", msg);
        break;
    }
    case B_BACKUP: backup_now(); break;
    case B_RESTORE: {
        CH dir[260];
        if (latest_backup(dir, 260))
            alert(IC_DISK, u"Son yedek geri yüklensin mi?", u"Aynı adlı dosyaların üzerine yedekteki sürüm yazılır.", u"Geri Yükle", u"Vazgeç", NULL, restore_cb);
        else alert(IC_DISK, u"Yedek yok", u"Önce \"Şimdi Yedekle\" ile bir yedek alın.", u"Tamam", NULL, NULL, NULL);
        break;
    }
    case B_ERASE:
        alert(IC_CAUTION, u"Her şey silinsin mi?",
              u"Masaüstü, Belgeler, İndirilenler, Resimler, notlar, anımsatıcılar, takvim, yedekler ve ayarlar kalıcı olarak silinir. Bu işlem geri alınamaz.",
              u"Hepsini Sil", u"Vazgeç", NULL, erase_all_cb);
        break;
    case B_FIRMWARE: firmware_setup(); break;
    case B_RESTART: do_command(C_RESTART); break;
    case B_SHUTDOWN: do_command(C_SHUTDOWN); break;
    case B_LOCK_MSG: alert(IC_SETTINGS, u"Kilit Ekranı Mesajı", u"Kilit ekranında gösterilecek metni yazın (boş bırakılabilir).", u"Kaydet", u"Vazgeç", cfg.lockmsg, lockmsg_cb); break;
    case B_TEST_NOTIF: notify(IC_SETTINGS, u"Sistem Ayarları", u"Bildirimler çalışıyor."); break;
    case B_LOCKDOWN_ON:
        if (!cfg.pass_hash[0]) alert(IC_CAUTION, u"Önce parola belirleyin", u"Kilitli Mod parola gerektirir.", u"Devam", u"Vazgeç", u"", lockdown_pass_cb);
        else lockdown_confirm();
        break;
    case B_LOCKDOWN_OFF:
        alert(IC_CAUTION, u"Kilitli Mod kapatılsın mı?", u"Bilgisayar yeniden başlar.", u"Kapat", u"Vazgeç", NULL, lockdown_off_cb);
        break;
#ifdef TALA_LINUX
    case B_ASISTAN: {
        int a = kurulu_bul(u"sesli-asistan.desktop");
        if (a >= 0) open_app(a, NULL);
        else alert(IC_SETTINGS, u"Sesli Asistan", u"Sesli Asistan bu sistemde kurulu değil.", u"Tamam", NULL, NULL, NULL);
        break;
    }
#endif
    case B_SAVER_NOW: saver_start(); break;
    case B_ST_RESET: memset(st_sec, 0, sizeof st_sec); break;
    case B_SURUMLER: tarayici_ac(u"https://tala-os.com.tr/#indir"); break;
    case B_HESAP: {
        const AEntry *u = asset("url");
        CH adres[128];
        if (!u) break;
        sfrom(adres, (const char *)(apack + u->off), 128);
        tarayici_ac(adres);
        break;
    }
    }
}
static void settings_click(Win *w, int act, int arg, int x, int y, int btn, int clicks) {
    SettingsSt *s = w->st;
    (void)btn; (void)clicks;
    if ((act >= 101 && act <= 106) || act == 115 || act == 116) build_pane(s);
    switch (act) {
    case 100: s->pane = arg; s->scroll = 0; s->focus_search = 0; break;
    case 101: {
        Row *r = &rows[arg];
        *r->var = !*r->var;
        if (r->var >= login_flags && r->var < login_flags + APP_COUNT) {
            int mask_ = 0;
            for (int i = 0; i < APP_COUNT; i++)
                if (login_flags[i]) mask_ |= 1 << i;
            cfg.login_mask = mask_;
        }
        settings_changed();
        break;
    }
    case 102: s->drag_row = arg; settings_slider(w, &rows[arg], x); break;
    case 103: {
        Row *r = &rows[arg / 16];
        *r->var = r->vals ? r->vals[arg % 16] : arg % 16;
        settings_changed();
        break;
    }
    case 104: settings_button(rows[arg].id); break;
    case 105:
        if (rows[arg].id >= 1000) { dil_sec(rows[arg].id - 1000); settings_changed(); }
        else set_resolution(rows[arg].id);
        break;
    case 106: popup_open(w, &rows[arg], y); break;
    case 110:
        cfg.auto_dark = arg == 2;
        if (arg < 2) cfg.dark = arg;
        appearance_changed();
        break;
    case 111: cfg.accent = arg; settings_changed(); break;
    case 112: s->focus_search = 1; s->search.cur = s->search.anc = s->search.len; break;
    case 113: set_wallpaper(arg); break;
    case 114: s->pane = P_GENERAL; s->scroll = 0; break;
    case 115: {
        Row *r = &rows[arg / 16];
        *r->var = iclamp(*r->var + (arg % 16 ? 1 : -1), r->min, r->max);
        settings_changed();
        break;
    }
    case 116: s->pane = rows[arg].id; s->scroll = 0; break;
    }
    w->redraw = 1;
}
static void settings_drag(Win *w, int act, int arg, int x, int y, int phase) {
    SettingsSt *s = w->st;
    (void)y; (void)arg;
    if (act == 102 && phase == 1) {
        build_pane(s);
        settings_slider(w, &rows[s->drag_row], x);
    }
}
static int settings_key(Win *w, const Key *k) {
    SettingsSt *s = w->st;
    if (s->focus_search) {
        if (k->scan == 0x17) { s->focus_search = 0; ed_set(&s->search, u""); w->redraw = 1; return 1; }
        if (k->ch == 13) {
            for (int i = 0; i < P_COUNT; i++)
                if (s->q[0] && ad_uyar(PANE_NAMES[i], s->q)) { s->pane = i; s->scroll = 0; break; }
            ed_set(&s->search, u"");
            s->focus_search = 0;
            w->redraw = 1;
            return 1;
        }
        if (ed_key(&s->search, k->scan, k->ch, k->raw, k->shift, k->alt, k->cmd)) { w->redraw = 1; return 1; }
        return 0;
    }
    if (k->cmd && fold(k->raw) == u'f') { s->focus_search = 1; w->redraw = 1; return 1; }
    if (k->scan == 1 || k->scan == 2) {
        int i = 0, cur = s->pane >= P_ABOUT ? P_GENERAL : s->pane;
        while (i < NSIDEBAR && SIDEBAR[i] != cur) i++;
        int d = k->scan == 1 ? -1 : 1;
        do { i += d; } while (i >= 0 && i < NSIDEBAR && SIDEBAR[i] < 0);
        if (i >= 0 && i < NSIDEBAR) {
            s->pane = SIDEBAR[i];
            s->scroll = 0;
            s->side_scroll = iclamp(i * 30 - w->f.h / 2 + 80, 0, imax(s->side_max, 0));
            w->redraw = 1;
        }
        return 1;
    }
    if (k->scan == 9 || k->scan == 10) { /* sayfa yukari/asagi */
        s->scroll = iclamp(s->scroll + (k->scan == 9 ? -200 : 200), 0, s->maxscroll);
        w->redraw = 1;
        return 1;
    }
    if (k->scan == 4 && s->pane >= P_ABOUT) { s->pane = P_GENERAL; w->redraw = 1; return 1; }
    return 0;
}
static void settings_wheel(Win *w, int px, int x, int y) {
    SettingsSt *s = w->st;
    (void)y;
    if (x < 230) s->side_scroll = iclamp(s->side_scroll + px, 0, s->side_max);
    else s->scroll = iclamp(s->scroll + px, 0, s->maxscroll);
    w->redraw = 1;
}

/* ---------------- Bu Bilgisayar Hakkinda ---------------- */
static void about_open(Win *w, const CH *arg) {
    (void)arg;
    if (!w->st) w->st = xalloc(8);
    w->no_resize = 1;
}
static void about_draw(Win *w, int wd, int h) {
    (void)h;
    w->titlebar = 40;
    scpy(w->title, u"Bu Bilgisayar Hakkında", 96);
    icon(IC_COMPUTER, wd / 2 - 64, 34, 128, 255);
    text_c(FT(F_B22), wd / 2, 172, cfg.computer, T.text);
    text_c(FT(F_R11), wd / 2, 202, ARCH_LONG, T.text2);
    CH mem[24], cpu[64];
    fmt(mem, 24, u"%d GB", (int)((ram_mb + 512) / 1024));
    cpu_name(cpu, 64);
    const CH *k[] = {u"İşlemci", u"Bellek", u"Başlangıç diski", u"TALA-OS"};
    const CH *v[] = {cpu, mem, u"TALA HD", TALA_VERSION};
    for (int i = 0; i < 4; i++) {
        int y = 232 + i * 22;
        text_r(FT(F_M13), wd / 2 - 30, y, k[i], T.text);
        text_fit(FT(F_R13), wd / 2 - 18, y, wd / 2 + 10, v[i], T.text2);
    }
    button(wd / 2 - 80, 336, 160, 26, u"Daha Fazla Bilgi…", 0, 10, 0);
    text_c(FT(F_R11), wd / 2, 392, u"TALA-OS bağımsız bir projedir;", T.text3);
    text_c(FT(F_R11), wd / 2, 408, u"Apple ile ilişkisi yoktur.", T.text3);
}
static void about_click(Win *w, int act, int arg, int x, int y, int btn, int clicks) {
    (void)arg; (void)x; (void)y; (void)btn; (void)clicks;
    if (act == 10) settings_show(P_ABOUT);
    (void)w;
}
