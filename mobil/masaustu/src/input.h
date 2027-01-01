/* Klavye (TextInputEx), USB tablet surucusu, olaylarin dagitimi */
#define NDEV 8
static TIEX *kbds[NDEV];
static int nkbd;
static USBIO *mice[NDEV];
static int nmice;
static APTR *aps[NDEV];
static SPTR *sps[NDEV];
static int naps, nsps, usb_devices;

/* USB kesme geri cagrisindan ana donguye halka kuyrugu */
typedef struct { u16 x, y; u8 btn, abs; i16 dx, dy; i8 wheel; } MEvent;
static volatile MEvent mq[128];
static volatile u32 mq_head, mq_tail;
static void *input_ev; /* fare raporu gelince ana donguyu hemen uyandirir */

static inline void mouse_push(MEvent e) {
    u32 next = (mq_head + 1) & 127;
    if (next == mq_tail) return;
    mq[mq_head] = e;
    mq_head = next;
}

/* rapor bicimleri */
enum { MF_BOOT, MF_VBOX, MF_QEMU };
static STATUS mouse_report(void *data, UINTN len, void *ctx, u32 status) {
    const u8 *d = data;
    int kind = (int)(UINTN)ctx;
    if (status || !d || len < 3) return 0;
    MEvent e;
    e.btn = d[0] & 7;
    e.abs = 0;
    e.x = e.y = 0;
    e.dx = e.dy = e.wheel = 0;
    if (kind == MF_VBOX && len >= 8) { /* VirtualBox tableti: dugme, dz, dw, 0, x16, y16 */
        e.abs = 1;
        e.x = d[4] | d[5] << 8;
        e.y = d[6] | d[7] << 8;
        e.wheel = -(i8)d[1];
    } else if (kind == MF_QEMU && len >= 5) { /* QEMU tableti: dugme, x16, y16, tekerlek */
        e.abs = 1;
        e.x = d[1] | d[2] << 8;
        e.y = d[3] | d[4] << 8;
        e.wheel = len >= 6 ? -(i8)d[5] : 0;
    } else { /* standart (boot) fare */
        e.dx = (i8)d[1];
        e.dy = (i8)d[2];
        e.wheel = len >= 4 ? -(i8)d[3] : 0;
    }
    mouse_push(e);
    if (input_ev) BS->SignalEvent(input_ev);
    return 0;
}

#ifdef X86_KAPI
/* PS/2 fare (i8042): x86 VirtualBox'in varsayilan isaretcisi ve cogu dizustu dokunmatik yuzeyi;
 * aygit yazilimlarinda surucusu bulunmaz. Klavye baytlari (durum biti 5 = 0) aygit yazilimina birakilir. */
static struct { int on, n, size; u8 b[4]; } ps2;
static u8 ps2_status(void) { u8 v; __asm__ volatile("inb $0x64, %0" : "=a"(v)); return v; }
static u8 ps2_data(void) { u8 v; __asm__ volatile("inb $0x60, %0" : "=a"(v)); return v; }
static int ps2_send(int data, u8 v) { /* 0: 0x64 komut kapisi, 1: 0x60 veri kapisi */
    for (int i = 0; ps2_status() & 2; i++) {
        if (i >= 5000) return 0;
        BS->Stall(10);
    }
    if (data) __asm__ volatile("outb %0, $0x60" : : "a"(v));
    else __asm__ volatile("outb %0, $0x64" : : "a"(v));
    return 1;
}
static int ps2_wait(u8 aux) { /* yanit bayti; gelmezse -1 */
    for (int i = 0; i < 2500; i++) {
        if ((ps2_status() & 0x21) == (0x01 | aux)) return ps2_data();
        BS->Stall(20);
    }
    return -1;
}
static int ps2_mouse(u8 c) { return ps2_send(0, 0xD4) && ps2_send(1, c) && ps2_wait(0x20) == 0xFA; }
static void ps2_init(void) {
    static int tried;
    static const u8 seq_[] = {0xF3, 200, 0xF3, 100, 0xF3, 80}; /* tekerlekli fareyi acan dizi */
    if (tried || ps2_status() == 0xFF) return;
    tried = 1;
    UINTN tpl = BS->RaiseTPL(16); /* TPL_NOTIFY: klavye surucusunun zamanlayicisi araya girmesin */
    for (int i = 0; i < 32 && (ps2_status() & 1); i++) ps2_data();
    int conf = ps2_send(0, 0xA8) && ps2_send(0, 0x20) ? ps2_wait(0) : -1;
    if (conf >= 0 && ps2_send(0, 0x60) && ps2_send(1, (u8)(conf & ~0x22)) && ps2_mouse(0xF6)) {
        int ok = 1;
        for (UINTN i = 0; i < sizeof seq_ && ok; i++) ok = ps2_mouse(seq_[i]);
        ps2.size = ok && ps2_mouse(0xF2) && ps2_wait(0x20) == 3 ? 4 : 3;
        ps2_mouse(0xF3); ps2_mouse(100); /* saniyede 100 rapor */
        ps2_mouse(0xE8); ps2_mouse(3);   /* 8 adim/mm */
        ps2.on = ps2_mouse(0xF4);
    }
    BS->RestoreTPL(tpl);
}
static void ps2_poll(void) {
    for (int i = 0, wait = 0; ps2.on && i < 64;) {
        if ((ps2_status() & 0x21) != 0x21) {
            if (!ps2.n || ++wait > 40) break;
            BS->Stall(50); /* yarim paketin kalani gercek donanimda ~1 ms arayla gelir */
            continue;
        }
        u8 v = ps2_data();
        i++;
        wait = 0;
        if (!ps2.n && !(v & 8)) continue; /* paket basi degil: esitlen */
        ps2.b[ps2.n++] = v;
        if (ps2.n < ps2.size) continue;
        ps2.n = 0;
        if (ps2.b[0] & 0xC0) continue; /* tasma */
        MEvent e = {0, 0, ps2.b[0] & 7, 0, 0, 0, 0};
        e.dx = (i16)(ps2.b[1] - (ps2.b[0] << 4 & 0x100));
        e.dy = (i16)((ps2.b[0] << 3 & 0x100) - ps2.b[2]);
        if (ps2.size == 4) e.wheel = (i8)-((i8)(ps2.b[3] << 4) >> 4);
        mouse_push(e);
    }
}
#else
static void ps2_init(void) {}
static void ps2_poll(void) {}
#endif

static void connect_all(void) {
    UINTN n = 0;
    HANDLE *h = NULL;
    if (ERR(BS->LocateHandleBuffer(0, NULL, NULL, &n, &h))) return;
    for (UINTN i = 0; i < n; i++) BS->ConnectController(h[i], NULL, NULL, 1);
    BS->FreePool(h);
}
static int scan(GUID *g, void **list, int max) {
    UINTN n = 0;
    HANDLE *h = NULL;
    int k = 0;
    if (ERR(BS->LocateHandleBuffer(2, g, NULL, &n, &h))) return 0;
    for (UINTN i = 0; i < n && k < max; i++)
        if (!ERR(BS->HandleProtocol(h[i], g, &list[k]))) k++;
    BS->FreePool(h);
    return k;
}
/* Bazi aygit yazilimlarinda (ARM) USB fare surucusu yok: fare ve tabletleri dogrudan okuruz.
 * Yalnizca bicimi bilinen aygitlar: standart fareler ve sanal tabletler (klavyelerin ek
 * arayuzleri fare sanilmasin). */
static void find_usb_mice(void) {
    UINTN n = 0;
    HANDLE *h = NULL;
    usb_devices = 0;
    if (ERR(BS->LocateHandleBuffer(2, &G_USBIO, NULL, &n, &h))) return;
    usb_devices = (int)n;
    for (UINTN i = 0; i < n && nmice < NDEV; i++) {
        USBIO *io;
        IFDESC itf;
        if (ERR(BS->HandleProtocol(h[i], &G_USBIO, (void **)&io)) || ERR(io->GetInterface(io, &itf))) continue;
        if (itf.cls != 3 || itf.proto == 1) continue;
        int known = 0;
        for (int k = 0; k < nmice; k++) known |= mice[k] == io;
        if (known) continue;
        DEVDESC dd;
        u32 vid = ERR(io->GetDevice(io, &dd)) ? 0 : (u32)(dd.vid_lo | dd.vid_hi << 8);
        int kind;
        if (itf.sub == 1 && itf.proto == 2) kind = MF_BOOT;
        else if (vid == 0x80EE) kind = MF_VBOX;
        else if (vid == 0x0627) kind = MF_QEMU;
        else continue;
        for (u8 e = 0; e < itf.neps; e++) {
            EPDESC ep;
            if (ERR(io->GetEndpoint(io, e, &ep)) || (ep.attr & 3) != 3 || !(ep.addr & 0x80)) continue;
            UINTN size = ep.mps_lo | ep.mps_hi << 8;
            if (size > 64) size = 64;
            if (!ERR(io->AsyncInt(io, ep.addr, 1, 8, size, mouse_report, (void *)(UINTN)kind))) {
                mice[nmice++] = io;
                if (kind == MF_BOOT) { /* SET_PROTOCOL(boot) */
                    USBREQ rq = {0x21, 0x0B, 0, itf.num, 0};
                    u32 st_ = 0;
                    io->Control(io, &rq, 2, 100, NULL, 0, &st_);
                }
            }
            break;
        }
    }
    BS->FreePool(h);
}
/* gercek isaretci aygiti var mi: aygit yazilimi, fare olmasa da aygit yolu bulunmayan sanal birini yayinlar */
static int real_pointer(GUID *g) {
    UINTN n = 0;
    HANDLE *h = NULL;
    void *path;
    int k = 0;
    if (ERR(BS->LocateHandleBuffer(2, g, NULL, &n, &h))) return 0;
    for (UINTN i = 0; i < n; i++) k += !ERR(BS->HandleProtocol(h[i], &G_DEVPATH, &path));
    BS->FreePool(h);
    return k;
}
/* Terminal'deki lsusb: i. USB arayuzunun aciklamasi; 0 ise bitti */
static int usb_line(int i, CH *out, int cap) {
    UINTN n = 0;
    HANDLE *h = NULL;
    USBIO *io;
    DEVDESC d;
    IFDESC f;
    if (!i) {
#ifdef X86_KAPI
        int p2 = ps2.on;
#else
        int p2 = 0;
#endif
        fmt(out, cap, u"Klavye: %d   USB fare/tablet: %d   PS/2 fare: %s   İşaretçi: %d", nkbd, nmice,
            p2 ? u"var" : u"yok", real_pointer(&G_SPTR) + real_pointer(&G_APTR));
        return 1;
    }
    if (ERR(BS->LocateHandleBuffer(2, &G_USBIO, NULL, &n, &h))) return 0;
    int ok = (UINTN)i <= n && !ERR(BS->HandleProtocol(h[i - 1], &G_USBIO, (void **)&io)) && !ERR(io->GetDevice(io, &d)) &&
             !ERR(io->GetInterface(io, &f));
    BS->FreePool(h);
    if (!ok) return 0;
    static const CH hx[] = u"0123456789abcdef";
    CH id[10];
    u32 v = (u32)d.vid_hi << 24 | (u32)d.vid_lo << 16 | (u32)d.pid_hi << 8 | d.pid_lo;
    for (int k = 0; k < 9; k++) id[k] = k == 4 ? u':' : hx[v >> (28 - (k > 4 ? k - 1 : k) * 4) & 15];
    id[9] = 0;
    int used = 0;
    for (int k = 0; k < nmice; k++) used |= mice[k] == io;
    const CH *kind = f.cls == 3 ? (f.sub == 1 && f.proto == 1 ? u"klavye" : f.sub == 1 && f.proto == 2 ? u"fare" : u"HID aygıtı")
                   : f.cls == 8 ? u"depolama" : f.cls == 9 ? u"hub" : u"aygıt";
    fmt(out, cap, u"%s   %s (%d/%d/%d)%s", id, kind, f.cls, f.sub, f.proto, used ? u"   kullanılıyor" : u"");
    return 1;
}
static void find_devices(void) {
    nkbd = scan(&G_TIEX, (void **)kbds, NDEV);
    naps = scan(&G_APTR, (void **)aps, NDEV);
    nsps = scan(&G_SPTR, (void **)sps, NDEV);
    find_usb_mice();
    if (!nmice && !real_pointer(&G_APTR) && !real_pointer(&G_SPTR)) ps2_init();
}

/* ================= olaylar ================= */
static struct { int kind, win, act, arg, ox, oy; Rect kutu; } drag; /* 1 pencere tasima, 2 uygulama, 3 panel kaydirici, 4 kenardan boyutlandirma, 5 Linux penceresi */
static u64 last_click_us;
static int last_click_x, last_click_y, click_count;
static int hover_win = -1;

static void wake(void) {
    asleep = 0;
    lock_screen(1);
    dirty_all();
}
static u64 double_click_us(void) { return cfg.dclick == 0 ? 300000 : cfg.dclick == 2 ? 650000 : 450000; }

/* sicak koseler: imlec koseye degince bir kez calisir */
static int corner_armed = -1;
static void hot_corner_check(void) {
    int x = mouse_x, y = mouse_y, c = -1;
    if (x <= 1 && y <= 1) c = 0;
    else if (x >= W - 2 && y <= 1) c = 1;
    else if (x <= 1 && y >= H - 2) c = 2;
    else if (x >= W - 2 && y >= H - 2) c = 3;
    if (c < 0 || c == corner_armed) {
        corner_armed = c;
        return;
    }
    corner_armed = c;
    if (locked || saver_on || asleep || drag.kind || mouse_btn || panel_live(&alertp)) return;
    switch (cfg.corner[c]) {
    case 1: do_command(C_MISSION); break;
    case 2: do_command(C_SHOW_DESKTOP); break;
    case 3: do_command(C_LAUNCHPAD); break;
    case 4: lock_screen(0); break;
    case 5: sleep_now(); break;
    case 6: saver_start(); break;
    case 7: if (!panel_live(&ncenter)) nc_open(); break;
    case 8: open_app(APP_STICKIES, NULL); break;
    }
}

/* fare altindaki en ustteki pencere */
static Win *win_at(int x, int y) {
    for (int z = nz - 1; z >= 0; z--) {
        Win *w = &wins[zo[z]];
        DIS(if (w->dis && win_live(w) && k_katman_var(w->dis, x - w->f.x, y - w->f.y - (w->tam ? 0 : w->icerik_y))) return w;)
        if (win_live(w) && rhit(w->f, x, y)) return w;
    }
    return NULL;
}
/* pencerenin kenarindan boyutlandirma: imlecin yakin oldugu kenarlar (KE_*) */
static int kenar_at(const Win *w, int x, int y) {
    if (w->no_resize || w->tam || w->anim != AN_NONE || !rhit(w->f, x, y)) return 0;
    int l = x - w->f.x, r = w->f.x + w->f.w - 1 - x, u = y - w->f.y, a = w->f.y + w->f.h - 1 - y, k = 0;
    if (l >= 4 && r >= 4 && u >= 3 && a >= 4) return 0;
    if (u < 3 || (u < 14 && (l < 4 || r < 4))) k |= KE_UST;
    if (a < 4 || (a < 14 && (l < 4 || r < 4))) k |= KE_ALT;
    if (l < 4 || (l < 14 && (u < 3 || a < 4))) k |= KE_SOL;
    if (r < 4 || (r < 14 && (u < 3 || a < 4))) k |= KE_SAG;
    return k;
}
static void kenar_basla(Win *w, int kenar) {
    drag.kind = 4;
    drag.win = win_index(w);
    drag.act = kenar;
    drag.ox = mouse_x;
    drag.oy = mouse_y;
    drag.kutu = w->f;
    w->zoomed = 0;
}
static void kenar_tasi(void) {
    Win *w = &wins[drag.win];
    Rect r = drag.kutu;
    int dx = mouse_x - drag.ox, dy = mouse_y - drag.oy;
    int mw = w->dis ? imax(w->min_w, 160) : APPS[w->app].w * 7 / 10, mh = w->dis ? imax(w->min_h, 80) : APPS[w->app].h * 7 / 10;
    if (drag.act & KE_SAG) r.w = imax(r.w + dx, mw);
    if (drag.act & KE_ALT) r.h = imax(r.h + dy, mh);
    if (drag.act & KE_SOL) { r.w = imax(r.w - dx, mw); r.x = drag.kutu.x + drag.kutu.w - r.w; }
    if (drag.act & KE_UST) {
        r.h = iclamp(r.h - dy, mh, drag.kutu.y + drag.kutu.h - MENU_H);
        r.y = drag.kutu.y + drag.kutu.h - r.h;
    }
    if (r.w == w->f.w && r.h == w->f.h) return;
#ifdef TALA_LINUX
    if (w->dis) { /* onceki istek cizilmeden yenisi gonderilmez */
        if (!w->hedef_t || now_us() - w->hedef_t > 120000) dis_boyutlandir(w, r, 0);
        return;
    }
#endif
    dirty_win(w);
    w->f = r;
    win_buffer(w);
    w->redraw = 1;
    dirty_win(w);
}
static int kenar_imleci(int k) {
    if ((k & (KE_UST | KE_SOL)) == (KE_UST | KE_SOL) || (k & (KE_ALT | KE_SAG)) == (KE_ALT | KE_SAG)) return CUR_NWSE;
    if ((k & (KE_UST | KE_SAG)) == (KE_UST | KE_SAG) || (k & (KE_ALT | KE_SOL)) == (KE_ALT | KE_SOL)) return CUR_NESW;
    return k & (KE_UST | KE_ALT) ? CUR_NS : CUR_EW;
}
static void cursor_update(void) {
    int kind = CUR_ARROW;
    const Ui *u = NULL;
    int lx = 0, ly = 0;
    if (drag.kind == 1) kind = CUR_ARROW;
    else if (drag.kind == 4) kind = kenar_imleci(drag.act);
    else if (panel_live(&alertp) && rhit(alertp.r, mouse_x, mouse_y)) { u = &alertp.ui; lx = mouse_x - alertp.r.x; ly = mouse_y - alertp.r.y; }
    else if (panel_live(&spot) && rhit(spot.r, mouse_x, mouse_y)) { u = &spot.ui; lx = mouse_x - spot.r.x; ly = mouse_y - spot.r.y; }
    else if (!locked && !lp_open && !panel_live(&menup)) {
        Win *w = win_at(mouse_x, mouse_y);
        if (w) {
            u = &w->ui;
            lx = mouse_x - w->f.x;
            ly = mouse_y - w->f.y;
            int k = drag.kind || mc_mode || dock_item_at(mouse_x, mouse_y) >= 0 ? 0 : kenar_at(w, mouse_x, mouse_y);
            if (k) { kind = kenar_imleci(k); u = NULL; }
        }
    }
#ifdef TALA_LINUX
    cursor_hidden = 0;
    if (dis_ustte && kind == CUR_ARROW) { /* imlecin bicimini altindaki uygulama secer */
        int cw, ch, hx, hy, tur;
        const u32 *px = k_imlec(&cw, &ch, &hx, &hy, &tur);
        if (px && cw <= CUR_MAX && ch <= CUR_MAX) {
            cursors[CUR_DIS].px = px;
            cursors[CUR_DIS].w = cw;
            cursors[CUR_DIS].h = ch;
            cursors[CUR_DIS].hx = hx;
            cursors[CUR_DIS].hy = hy;
            kind = CUR_DIS;
        } else if (tur < 0) cursor_hidden = 1;
        else kind = tur < CUR_DIS ? tur : CUR_ARROW;
    }
#endif
    if (u)
        for (int i = 0; i < u->ntext; i++)
            if (rhit(u->trect[i], lx, ly)) kind = CUR_IBEAM;
    cursor_kind = kind;
}

static void menu_exec(int i) {
    if (i < 0 || i >= cur_menu.n || (cur_menu.it[i].flags & (MI_SEP | MI_OFF))) return;
    int cmd = cur_menu.it[i].cmd;
    menu_close();
    do_command(cmd);
}
static void cc_action(int act, int arg, int x) {
    if (act == 1) { cfg.dark = !cfg.dark; appearance_changed(); redraw_app(APP_SETTINGS); return; }
    else if (act == 2) cfg.night = !cfg.night;
    else if (act == 3) cfg.dnd = !cfg.dnd;
    else if (act == 4) cfg.mousekeys = !cfg.mousekeys;
    else if (act == 5) cfg.brightness = 30 + slider_val(44, ccp.r.w - 96, x - ccp.r.x) * 70 / 1000;
    else if (act == 6) cfg.kb = arg;
    else if (act == 7) { cc_close(); screenshot(); return; }
    else if (act == 8) { lock_screen(0); return; }
    settings_changed();
    redraw_app(APP_SETTINGS);
}
static void spot_changed(void) {
    spot_search();
    spot_resize();
    spot.redraw = 1;
}

static void dock_click(int i, int button) {
    DItem d = ditems[i];
    if (d.kind == 0) {
        if (button == 2) {
            Menu m;
            memset(&m, 0, sizeof m);
            dock_menu_app = d.app;
            menu_add(&m, u"Aç", C_DOCK_OPEN, NULL, 0);
            menu_add(&m, u"Çık", C_DOCK_QUIT, NULL, app_window_count(d.app) && d.app != APP_FINDER ? 0 : MI_OFF);
            popup_menu((int)(d.x + d.size / 2) - 90, dock_bg.y - 6, &m, 1);
            menu_from_dock = 1;
            return;
        }
        dock_launch(d.app);
    } else if (d.kind == 2) win_restore(&wins[d.win]);
    else if (d.kind == 3) {
        if (lp_open) launchpad_close();
        if (button == 2) {
            Menu m;
            memset(&m, 0, sizeof m);
            dock_menu_app = APP_FINDER;
            menu_add(&m, u"Çöp Sepetini Boşalt", C_EMPTY_TRASH, NULL, trash_count ? 0 : MI_OFF);
            popup_menu((int)(d.x + d.size / 2) - 90, dock_bg.y - 6, &m, 1);
            menu_from_dock = 1;
            return;
        }
        open_app(APP_FINDER, TRASH_DIR);
    }
}

static void desktop_menu(int x, int y, int on_item) {
    Menu m;
    memset(&m, 0, sizeof m);
    if (on_item) {
        int disk = cfg.show_disk && dsel == 0;
        menu_add(&m, u"Aç", C_DESK_OPEN, NULL, 0);
        menu_sep(&m);
        menu_add(&m, u"Çöp Sepetine Taşı", C_DESK_TRASH, NULL, disk ? MI_OFF : 0);
        menu_sep(&m);
        menu_add(&m, u"Bilgi Ver", C_DESK_INFO, NULL, 0);
        menu_add(&m, u"Yeniden Adlandır", C_DESK_RENAME, NULL, disk ? MI_OFF : 0);
    } else {
        menu_add(&m, u"Yeni Klasör", C_DESK_NEWFOLDER, NULL, 0);
        menu_add(&m, u"Bilgi Ver", C_DESK_INFO, NULL, 0);
        menu_sep(&m);
        menu_add(&m, u"Duvar Kâğıdını Değiştir…", C_WALLPAPER, NULL, 0);
        menu_add(&m, u"Masaüstünü Göster", C_SHOW_DESKTOP, u"F11", nz ? 0 : MI_OFF);
        menu_add(&m, u"Ekran Resmi Al", C_SCREENSHOT, u"F12", 0);
    }
    popup_menu(x, y, &m, 0);
}

static void on_move(void) {
    int x = mouse_x, y = mouse_y;
    hot_corner_check();
    if (locked == 1 && kur_acik) kur_fare();
    if (asleep || locked || saver_on) return;
    if (drag.kind == 1) {
        Win *w = &wins[drag.win];
        dirty_win(w);
        w->f.x = iclamp(x - drag.ox, 80 - w->f.w, W - 80);
        w->f.y = iclamp(y - drag.oy, MENU_H, H - 40);
        w->zoomed = 0;
        dirty_win(w);
        return;
    }
    if (drag.kind == 2) {
        Win *w = &wins[drag.win];
        if (w->used && APPS[w->app].drag) APPS[w->app].drag(w, drag.act, drag.arg, x - w->f.x, y - w->f.y, 1);
        return;
    }
    if (drag.kind == 3) { cc_action(5, 0, x); return; }
    if (drag.kind == 4) { kenar_tasi(); return; }
    if (drag.kind == 5) return;
    panel_hover(&menup, x, y);
    if (panel_live(&menup)) {
        int h = panel_hit(&menup, x, y);
        int s = h >= 0 ? menup.ui.h[h].arg : -1;
        if (rhit(menup.r, x, y) && s != menu_sel) { menu_sel = s; menup.redraw = 1; }
        if (y < MENU_H && menu_open >= MB_LOGO && menu_open <= MB_HELP) {
            int m = panel_hit(&menubar, x, y);
            if (m >= 0) {
                int which = menubar.ui.h[m].arg;
                if (which != menu_open && which <= MB_HELP) open_bar_menu(which);
            }
        }
    }
    panel_hover(&ccp, x, y);
    panel_hover(&ncenter, x, y);
    panel_hover(&alertp, x, y);
    if (panel_live(&spot)) {
        int h = panel_hit(&spot, x, y);
        if (h >= 0 && spot.ui.h[h].arg != spot_sel) { spot_sel = spot.ui.h[h].arg; spot.redraw = 1; }
    }
    if (lp_open) {
        int h = lp_at(x, y);
        if (h != lp_hover) { lp_hover = h; dirty_all(); }
    }
    if (mc_mode == 1) {
        int h = -1;
        for (int z = nz - 1; z >= 0 && h < 0; z--)
            if (win_live(&wins[zo[z]]) && rhit(mc_rect(&wins[zo[z]]), x, y)) h = zo[z];
        if (h != mc_hover) { mc_hover = h; dirty_all(); }
    }
    dock_layout();
    int dh = panel_live(&menup) || panel_live(&alertp) ? -1 : dock_item_at(x, y);
    if (dh != dock_hover) { dock_hover = dh; dirty_dock(); }
    /* pencere uzerinde gezinme vurgusu */
    Win *w = panel_live(&menup) || panel_live(&alertp) || lp_open || mc_mode || dh >= 0 ? NULL : win_at(x, y);
    int wi = w ? win_index(w) : -1;
    if (hover_win >= 0 && hover_win != wi && wins[hover_win].used) {
        Win *o = &wins[hover_win];
        if (hit_find(&o->ui, o->ui.mx, o->ui.my) >= 0) o->redraw = 1;
        o->ui.mx = o->ui.my = -10000;
    }
    hover_win = wi;
    if (w) {
        int before = hit_find(&w->ui, w->ui.mx, w->ui.my);
        int lights = w->ui.mx >= 10 && w->ui.mx < 76 && w->ui.my < w->titlebar;
        w->ui.mx = x - w->f.x;
        w->ui.my = y - w->f.y;
        int after = hit_find(&w->ui, w->ui.mx, w->ui.my);
        if (before != after || lights != (w->ui.mx >= 10 && w->ui.mx < 76 && w->ui.my < w->titlebar)) w->redraw = 1;
    }
}

static void on_down(int button) {
    int x = mouse_x, y = mouse_y;
    u64 t = now_us();
    if (t - last_click_us < double_click_us() && iabs(x - last_click_x) < 8 && iabs(y - last_click_y) < 8) click_count++;
    else click_count = 1;
    last_click_us = t;
    last_click_x = x;
    last_click_y = y;
    if (asleep) { wake(); return; }
    if (saver_on) { saver_stop(); return; }
    if (locked) {
        if (locked == 1 && kur_acik) kur_tikla();
        else if (locked == 1 && !cfg.pass_hash[0]) unlock_try();
        return;
    }
    if (panel_live(&alertp)) {
        int h = panel_hit(&alertp, x, y);
        if (h >= 0) alert_finish(alertp.ui.h[h].arg);
        else if (h == -2 && al.has_field) {
            al.ed.cur = al.ed.anc = ed_index_at(&al.ed, x - alertp.r.x, y - alertp.r.y);
            alertp.redraw = 1;
        }
        return;
    }
    if (panel_live(&thumb) && rhit(thumb.r, x, y)) {
        panel_close(&thumb);
        open_app(APP_PREVIEW, shot_path);
        return;
    }
    if (panel_live(&banner) && rhit(banner.r, x, y)) { panel_close(&banner); return; }
    if (panel_live(&switcher)) {
        if (rhit(switcher.r, x, y)) {
            sw_sel = iclamp((x - switcher.r.x - 16) / 112, 0, sw_n - 1);
            switcher_commit();
        } else panel_close(&switcher);
        return;
    }
    if (panel_live(&menup)) {
        int h = panel_hit(&menup, x, y);
        if (h >= 0) { menu_exec(menup.ui.h[h].arg); return; }
        if (h == -2) return;
        int was = menu_open;
        menu_close();
        if (y < MENU_H) {
            int m = panel_hit(&menubar, x, y);
            if (m >= 0 && menubar.ui.h[m].arg != was && menubar.ui.h[m].arg <= MB_HELP) open_bar_menu(menubar.ui.h[m].arg);
        }
        return;
    }
    if (y < MENU_H && !lp_open && mb_show > 0.5f) {
        int m = panel_hit(&menubar, x, y);
        panel_close(&spot);
        if (m < 0) { cc_close(); nc_close(); return; }
        int which = menubar.ui.h[m].arg;
        if (which == MB_CC) { nc_close(); cc_open(); }
        else if (which == MB_CLOCK) { cc_close(); nc_open(); }
        else {
            cc_close();
            nc_close();
            if (which == MB_SPOT) spot_open();
            else open_bar_menu(which);
        }
        return;
    }
    dock_layout();
    int di = dock_item_at(x, y);
    if (panel_live(&spot)) {
        int h = panel_hit(&spot, x, y);
        if (h >= 0) spot_activate(spot.ui.h[h].arg);
        else if (h == -1) panel_close(&spot);
        return;
    }
    if (panel_live(&ccp)) {
        int h = panel_hit(&ccp, x, y);
        if (h >= 0) {
            Hit k = ccp.ui.h[h];
            if (k.act == 5) drag.kind = 3;
            cc_action(k.act, k.arg, x);
            ccp.redraw = 1;
        } else if (h == -1) cc_close();
        return;
    }
    if (panel_live(&ncenter)) {
        int h = panel_hit(&ncenter, x, y);
        if (h >= 0 && ncenter.ui.h[h].arg == 1) { nn = 0; ncenter.redraw = 1; }
        else if (h == -1) nc_close();
        return;
    }
    if (lp_open) {
        if (di >= 0) { if (ditems[di].kind != 0 || ditems[di].app != APP_APPS) launchpad_close(); dock_click(di, button); return; }
        int i = lp_at(x, y);
        if (i >= 0) {
            int app = lp_list[i];
            launchpad_close();
            dock_launch(app);
        } else if (!rhit(rect_((W - 260) / 2, 110, 260, 30), x, y)) launchpad_close();
        return;
    }
    if (mc_mode) {
        if (di >= 0) { mc_exit(NULL); dock_click(di, button); return; }
        Win *pick = NULL;
        if (mc_mode == 1)
            for (int z = nz - 1; z >= 0 && !pick; z--)
                if (win_live(&wins[zo[z]]) && rhit(mc_rect(&wins[zo[z]]), x, y)) pick = &wins[zo[z]];
        mc_exit(pick);
        return;
    }
    if (di >= 0) { dock_click(di, button); return; }
    if (rhit(dock_bg, x, y)) return;
#ifdef TALA_LINUX
    if (x11_menu()) { /* X11 uygulamasinin acik menusu: ekrandaki en ust katman */
        k_ustunde(-1, x, y);
        k_dugme(button, 1);
        drag.kind = 5;
        drag.arg |= 1 << button;
        return;
    }
#endif
    Win *w = win_at(x, y);
    if (w) {
        int kenar = button == 1 ? kenar_at(w, x, y) : 0;
        win_focus(w);
        dsel = -1;
        DIS(if (!kenar && w->dis && dis_basildi(w, button)) return;)
        if (kenar) { kenar_basla(w, kenar); return; }
        int lx = x - w->f.x, ly = y - w->f.y;
        w->ui.mx = lx;
        w->ui.my = ly;
        int h = hit_find(&w->ui, lx, ly);
        if (h >= 0) {
            Hit k = w->ui.h[h];
            if (k.act == A_CLOSE) { win_close(w); return; }
            if (k.act == A_MIN) { win_minimize(w); return; }
            if (k.act == A_ZOOM) { win_zoom(w); return; }
            drag.kind = 2;
            drag.win = win_index(w);
            drag.act = k.act;
            drag.arg = k.arg;
            if (APPS[w->app].click) APPS[w->app].click(w, k.act, k.arg, lx, ly, button, click_count);
        } else if (ly < w->titlebar && button == 1) {
            if (click_count == 2) win_zoom(w);
            else {
                drag.kind = 1;
                drag.win = win_index(w);
                drag.ox = lx;
                drag.oy = ly;
            }
        }
        return;
    }
    int d = desk_hit(x, y);
    if (d != dsel) { dsel = d; dirty_all(); }
    Win *a = win_active();
    if (a) a->redraw = 1;
    if (button == 2) desktop_menu(x, y, d >= 0);
    else if (d >= 0 && click_count == 2) desk_open_selected();
    else if (d < 0 && cfg.reveal && a && click_count == 1) mc_enter(2); /* duvar kagidi: masaustunu goster */
}

static void on_up(int button) {
#ifdef TALA_LINUX
    if (drag.kind == 5) { dis_birakildi(button); return; }
    if (drag.kind == 4 && wins[drag.win].used && wins[drag.win].dis) { wins[drag.win].hedef_t = 0; kenar_tasi(); }
#endif
    if (button != 1) return;
    if (drag.kind == 2) {
        Win *w = &wins[drag.win];
        if (w->used && APPS[w->app].drag) APPS[w->app].drag(w, drag.act, drag.arg, mouse_x - w->f.x, mouse_y - w->f.y, 2);
    }
    drag.kind = 0;
}

/* akici kaydirma: tekerlek adimi piksele cevrilir ve birkac karede yumusakca uygulanir */
static struct { int win, left, x, y; u32 serial; } glide;
static int glide_step(void) {
    if (!glide.left) return 0;
    Win *w = &wins[glide.win];
    if (!w->used || w->serial != glide.serial || !APPS[w->app].wheel) { glide.left = 0; return 0; }
    int step = cfg.reduce_motion ? glide.left : glide.left / 4;
    if (!step) step = glide.left > 0 ? imin(glide.left, 4) : imax(glide.left, -4);
    glide.left -= step;
    APPS[w->app].wheel(w, step, glide.x, glide.y);
    return 1;
}
static void on_wheel(int dz) {
    if (asleep || locked || saver_on) return;
    int x = mouse_x, y = mouse_y;
    if (panel_live(&ncenter) || panel_live(&ccp) || panel_live(&menup)) return;
    Win *w = win_at(x, y);
    if (!w || !APPS[w->app].wheel) return;
    int px = iclamp(dz, -8, 8) * 40, wi = win_index(w);
    if (glide.win != wi || glide.serial != w->serial || (px > 0) != (glide.left > 0)) glide.left = 0;
    glide.win = wi;
    glide.serial = w->serial;
    glide.left = iclamp(glide.left + px, -1200, 1200);
    glide.x = x - w->f.x;
    glide.y = y - w->f.y;
}

/* ================= klavye ================= */
/* UEFI klavyeyi US dizilimi olarak verir; Turkce Q'ya cevir */
static CH trq(CH c) {
    static const CH from[] = u"`-=[];'\\,./i~@#$^&*()_+{}:\"|<>?";
    static const CH to[] = u"\"*-ğüşi,öç.ıé'^+&/()=?_ĞÜŞİ;ÖÇ:";
    for (int i = 0; from[i]; i++)
        if (from[i] == c) return to[i];
    return c;
}

/* Turkce F (ayni fiziksel tuslar) */
static CH trf(CH c) {
    static const CH from[] = u"`1234567890-=qwertyuiop[]asdfghjkl;'\\zxcvbnm,./~!@#$%^&*()_+QWERTYUIOP{}ASDFGHJKL:\"|ZXCVBNM<>?";
    static const CH to[] = u"+1234567890/-fgğıodrnhpqwuieaütkmlyşxjövcçzsb.,*!\"^$%&'()=?_FGĞIODRNHPQWUİEAÜTKMLYŞXJÖVCÇZSB:;";
    for (int i = 0; from[i]; i++)
        if (from[i] == c) return to[i];
    return c;
}
static CH layout_char(CH c) { return cfg.kb == KB_US ? c : cfg.kb == KB_TRF ? trf(c) : trq(c); }

static void pointer_move_to(float x, float y) {
    ptr_fx = fclamp(x, 0, (float)(W - 1));
    ptr_fy = fclamp(y, 0, (float)(H - 1));
    mouse_x = (int)ptr_fx;
    mouse_y = (int)ptr_fy;
    on_move();
}
static void set_button(int mask_, int down) {
    int was = mouse_btn & mask_;
    if (down && !was) { mouse_btn |= mask_; on_down(mask_ == 2 ? 2 : 1); dirty_dock(); }
    else if (!down && was) { mouse_btn &= ~mask_; on_up(mask_ == 2 ? 2 : 1); dirty_dock(); }
}

/* Fare Tuslari: 1 ise tus tuketildi */
static int mouse_keys(const Key *k) {
    int combo = k->ctrl && k->alt, on = cfg.mousekeys && !k->cmd;
    if (!combo && !on) return 0;
    float step = k->shift ? 48.0f : 12.0f, x = ptr_fx, y = ptr_fy;
    int up = (combo && k->scan == 1) || (on && k->raw == u'8');
    int down = (combo && k->scan == 2) || (on && k->raw == u'2');
    int left = (combo && k->scan == 4) || (on && k->raw == u'4');
    int right = (combo && k->scan == 3) || (on && k->raw == u'6');
    if (up || down || left || right) {
        pointer_move_to(x + (right - left) * step, y + (down - up) * step);
        return 1;
    }
    if ((combo && k->ch == 13) || (on && k->raw == u'5')) { set_button(1, 1); set_button(1, 0); return 1; }
    if ((combo && k->ch == 32) || (on && k->raw == u'0')) { set_button(1, !(mouse_btn & 1)); return 1; }
    if ((combo && fold(k->raw) == u'r') || (on && k->raw == u'.')) { set_button(2, 1); set_button(2, 0); return 1; }
    return 0;
}

static void menu_move(int d) {
    int i = menu_sel;
    for (int n = 0; n < cur_menu.n; n++) {
        i = (i + d + cur_menu.n) % cur_menu.n;
        if (i < 0) i = cur_menu.n - 1;
        if (!(cur_menu.it[i].flags & (MI_SEP | MI_OFF))) break;
    }
    menu_sel = i;
    menup.redraw = 1;
}

static void on_key(const Key *k) {
    CH r = fold(k->raw);
    if (asleep) { wake(); return; }
    if (saver_on) { saver_stop(); return; }
    if (locked) {
        if (locked != 1) return;
        if (kur_acik) { kur_tus(k); return; }
        if (!cfg.pass_hash[0]) { unlock_try(); return; }
        if (k->ch == 13) unlock_try();
        else if (k->scan == 0x17) ed_set(&lock_ed, u"");
        else ed_key(&lock_ed, k->scan, k->ch, k->raw, k->shift, k->alt, k->cmd);
        lock_redraw = 1;
        return;
    }
    /* acil durum: ekran yenilenmiyorsa yavas ama kesin cizim yoluna gec */
    if (k->ctrl && k->alt && r == u'b') { cfg.safe_blit = !cfg.safe_blit; settings_changed(); return; }
    if (cfg.zoom_on && k->ctrl && k->alt) { /* yakinlastirma */
        CH z = layout_char(k->raw);
        int in = z == u'+' || z == u'=' || z == u'*' || k->scan == 9, out = z == u'-' || z == u'_' || k->scan == 10; /* TR-Q: * ve - yan yana */
        if (in || out || z == u'0') {
            zoom_level = z == u'0' ? 100 : iclamp(zoom_level + (in ? 50 : -50), 100, 600);
            dirty_all();
            return;
        }
    }
    if ((k->scan == 0x17 && ((k->ctrl && k->shift) || (k->cmd && k->alt))) || (k->scan == 8 && k->ctrl && k->alt)) { do_command(C_TASKS); return; }
    if (mouse_keys(k)) return;
    if (k->scan == 0x16 || (k->cmd && k->shift && (k->raw == u'3' || k->raw == u'#'))) { screenshot(); return; }
    int in_term = win_active() && win_active()->app == APP_TERMINAL && !panel_live(&spot);
    if (k->cmd && r == u'l' && !(in_term && k->ctrl)) { lock_screen(0); return; }
    if (panel_live(&alertp)) {
        if (k->scan == 0x17) alert_finish(al.cancel[0] ? 0 : 1);
        else if (k->ch == 13) alert_finish(1);
        else if (al.has_field && ed_key(&al.ed, k->scan, k->ch, k->raw, k->shift, k->alt, k->cmd)) alertp.redraw = 1;
        return;
    }
    if ((k->cmd || k->alt) && k->ch == 9) { switcher_step(k->shift ? -1 : 1); return; }
    if (panel_live(&switcher)) {
        if (k->ch == 13 || k->ch == 32) switcher_commit();
        else if (k->scan == 0x17) panel_close(&switcher);
        else if (k->scan == 3) switcher_step(1);
        else if (k->scan == 4) switcher_step(-1);
        return;
    }
    if (panel_live(&menup)) {
        if (k->scan == 0x17) menu_close();
        else if (k->scan == 1) menu_move(-1);
        else if (k->scan == 2) menu_move(1);
        else if ((k->scan == 3 || k->scan == 4) && menu_open >= MB_LOGO && menu_open <= MB_HELP) {
            int m = menu_open + (k->scan == 3 ? 1 : -1);
            open_bar_menu(m < MB_LOGO ? MB_HELP : m > MB_HELP ? MB_LOGO : m);
            menu_sel = -1;
            menu_move(1);
        } else if (k->ch == 13 || k->ch == 32) menu_exec(menu_sel);
        return;
    }
#ifdef TALA_LINUX
    /* Terminal'de program calisiyor: Ctrl'li tuslar ve islev tuslari onun; ⌘ ve Ctrl+Bosluk TALA'nin */
    if (in_term && term_canli(win_active()) && !lp_open && !mc_mode && !(k->cmd && (!k->ctrl || k->ch == 32))) { term_key(win_active(), k); return; }
#endif
    if (k->scan == 0x14) { open_bar_menu(MB_LOGO); menu_move(1); return; } /* F10: menu cubugu */
    if (k->cmd && k->ch == 32) { cc_close(); nc_close(); launchpad_close(); spot_open(); return; }
    if (panel_live(&spot)) {
        if (k->scan == 0x17) panel_close(&spot);
        else if (k->scan == 1) { spot_sel = imax(spot_sel - 1, 0); spot.redraw = 1; }
        else if (k->scan == 2) { spot_sel = imin(spot_sel + 1, imax(nres - 1, 0)); spot.redraw = 1; }
        else if (k->ch == 13) spot_activate(spot_sel);
        else if (ed_key(&spot_ed, k->scan, k->ch, k->raw, k->shift, k->alt, k->cmd)) spot_changed();
        return;
    }
    if (k->scan == 0x0D) { do_command(C_MISSION); return; }
    if (k->scan == 0x0E) { do_command(C_LAUNCHPAD); return; }
    if (k->scan == 0x15) { do_command(C_SHOW_DESKTOP); return; }
    if (k->scan == 0x0B) { do_command(C_HELP); return; }
    if (lp_open) {
        if (k->scan == 0x17) launchpad_close();
        else if (k->ch == 13) {
            if (lp_n) { int app = lp_list[lp_sel]; launchpad_close(); dock_launch(app); }
        } else if (k->scan >= 1 && k->scan <= 4) {
            int d = k->scan == 1 ? -lp_cols() : k->scan == 2 ? lp_cols() : k->scan == 3 ? 1 : -1;
            lp_sel = iclamp(lp_sel + d, 0, imax(lp_n - 1, 0));
            dirty_all();
        } else if (ed_key(&lp_ed, k->scan, k->ch, k->raw, k->shift, k->alt, k->cmd)) {
            lp_sel = 0;
            lp_filter();
            dirty_all();
        }
        return;
    }
    if (mc_mode) {
        if (k->scan == 0x17 || k->ch == 13) mc_exit(NULL);
        return;
    }
    if (panel_live(&ccp) || panel_live(&ncenter)) {
        if (k->scan == 0x17) { cc_close(); nc_close(); return; }
    }
    Win *w = win_active();
    if (k->cmd) {
        if (r == u'w' && w) { win_close(w); return; }
        if (r == u'q' && w) { do_command(C_QUIT); return; }
        if (r == u'm' && w) { slow_anim = k->shift; win_minimize(w); slow_anim = 0; return; }
        if (r == u'h' && w) { do_command(C_HIDE); return; }
        if (k->raw == u'`' && w) { do_command(C_NEXTWIN); return; }
        if (k->raw == u',') { do_command(C_SETTINGS); return; }
        if (r == u'f' && k->ctrl && k->alt && w) { win_zoom(w); return; }
        if (k->scan == 1 && (!w || (w->app != APP_FINDER && w->app != APP_NOTES && w->app != APP_TEXTEDIT))) {
            do_command(C_MISSION);
            return;
        }
    }
    if (w) {
        if (APPS[w->app].key && APPS[w->app].key(w, k)) return;
        if (k->cmd && r == u'n') { do_command(C_NEW); return; }
        return;
    }
    /* masaustu */
    if (k->cmd && r == u'n') { if (k->shift) do_command(C_DESK_NEWFOLDER); else open_app(APP_FINDER, NULL); return; }
    int rows = imax((H - MENU_H - dock_reserved() - 20) / 106, 1);
    if (k->scan >= 1 && k->scan <= 4 && desk_count()) {
        int d = k->scan == 1 ? -1 : k->scan == 2 ? 1 : k->scan == 3 ? -rows : rows;
        dsel = dsel < 0 ? 0 : iclamp(dsel + d, 0, desk_count() - 1);
        dirty_all();
    } else if (k->ch == 13) desk_open_selected();
    else if (k->scan == 0x17) { dsel = -1; dirty_all(); }
}

/* bir tus olayini isle; shift: TextInputEx durum bitleri */
static void key_event(u16 scan, CH uni, u32 state) {
    u32 s = state & 0x80000000u ? state : 0;
    Key k;
    k.scan = scan;
    k.ch = uni;
    k.shift = (s & 3) != 0;
    k.ctrl = (s & 0x0C) != 0;
    k.alt = (s & 0x30) != 0;
    k.cmd = k.ctrl || (s & 0xC0) != 0;
    if (!k.scan && !k.ch) return;
    if (k.ctrl && k.ch >= 1 && k.ch <= 26 && k.ch != 8 && k.ch != 9 && k.ch != 13) k.ch = 'a' + k.ch - 1;
    k.raw = k.ch;
    /* aygit yazilimi, karakteri degistiren Shift'i bildirmez */
    if (k.cmd && k.raw >= u'A' && k.raw <= u'Z') k.shift = 1;
    if (k.cmd && k.raw == u'#') { k.raw = k.ch = u'3'; k.shift = 1; }
    if (!k.cmd && k.ch) k.ch = layout_char(k.ch);
    last_input_us = now_us();
    on_key(&k);
}
static void poll_keyboard(void) {
    for (int d = 0; d < nkbd; d++)
        for (int i = 0; i < 24; i++) {
            KEYDATA kd;
            memset(&kd, 0, sizeof kd);
            if (ERR(kbds[d]->ReadKey(kbds[d], &kd))) break;
            key_event(kd.key.scan, kd.key.uni, kd.shift);
        }
    if (!nkbd && ST->in) /* TextInputEx yoksa standart konsol girdisi (degistirici tuslar yok) */
        for (int i = 0; i < 24; i++) {
            KEY k = {0, 0};
            if (ERR(ST->in->ReadKey(ST->in, &k))) break;
            key_event(k.scan, k.uni, 0);
        }
}

static void poll_mouse(void) {
    int moved = 0;
    ps2_poll();
    while (mq_tail != mq_head) {
        MEvent e = mq[mq_tail];
        mq_tail = (mq_tail + 1) & 127;
        last_input_us = now_us();
        float nx = ptr_fx, ny = ptr_fy;
        if (e.abs) {
            nx = (float)e.x * (W - 1) / 32767.0f;
            ny = (float)e.y * (H - 1) / 32767.0f;
        } else {
            nx += e.dx * 0.28f * cfg.tracking;
            ny += e.dy * 0.28f * cfg.tracking;
        }
        nx = fclamp(nx, 0, (float)(W - 1));
        ny = fclamp(ny, 0, (float)(H - 1));
        if (nx != ptr_fx || ny != ptr_fy) {
            ptr_fx = nx;
            ptr_fy = ny;
            mouse_x = (int)nx;
            mouse_y = (int)ny;
            moved = 1;
            if (asleep) wake();
            if (saver_on) saver_stop();
        }
        int left = e.btn & 1, right = e.btn & 2;
        if (cfg.swap) {
            int l = right ? 1 : 0;
            right = left ? 2 : 0;
            left = l;
        }
        if ((left != (mouse_btn & 1)) || (right != (mouse_btn & 2))) {
            if (moved) { on_move(); moved = 0; }
            set_button(1, left != 0);
            set_button(2, right != 0);
        }
        if (e.wheel) on_wheel(cfg.natural ? e.wheel : -e.wheel);
    }
    /* diger aygit yazilimlarinda standart isaretci protokolleri */
    if (!nmice) {
        for (int i = 0; i < naps; i++) {
            APSTATE s;
            APMODE *m = aps[i]->mode;
            if (m->maxx <= m->minx || m->maxy <= m->miny || ERR(aps[i]->GetState(aps[i], &s))) continue;
            ptr_fx = (float)(s.x - m->minx) * (W - 1) / (float)(m->maxx - m->minx);
            ptr_fy = (float)(s.y - m->miny) * (H - 1) / (float)(m->maxy - m->miny);
            int nx = (int)ptr_fx, ny = (int)ptr_fy, b = (int)(s.buttons & 1);
            if (nx != mouse_x || ny != mouse_y || b != (mouse_btn & 1)) {
                last_input_us = now_us();
                if (saver_on) saver_stop();
                if (asleep) wake();
            }
            mouse_x = nx;
            mouse_y = ny;
            moved = 1;
            set_button(cfg.swap ? 2 : 1, b);
        }
        for (int i = 0; i < nsps; i++) {
            SPSTATE s;
            if (ERR(sps[i]->GetState(sps[i], &s))) continue;
            u64 rx = sps[i]->mode && sps[i]->mode->rx ? sps[i]->mode->rx : 1;
            float k = (rx > 64 ? 4.0f / rx : 1.0f) * cfg.tracking / 5.0f;
            last_input_us = now_us();
            if (saver_on) saver_stop();
            if (asleep) wake();
            ptr_fx = fclamp(ptr_fx + s.x * k, 0, (float)(W - 1));
            ptr_fy = fclamp(ptr_fy + s.y * k, 0, (float)(H - 1));
            mouse_x = (int)ptr_fx;
            mouse_y = (int)ptr_fy;
            moved = 1;
            set_button(cfg.swap ? 2 : 1, s.left);
            set_button(cfg.swap ? 1 : 2, s.right);
        }
    }
    if (moved) on_move();
}
