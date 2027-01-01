/* TALA-OS - UEFI masaustu (ARM64, x86_64, i686, ARM32, RISC-V, LoongArch) */
#include "uefi.h"
#ifdef TALA_LINUX
#include "linux/konak.h"
#endif
#include "arch.h"
#include "base.h"
#ifdef TALA_LINUX
#include "linux/taklit.h"
#endif
#include "gfx.h"
#include "fs.h"
#include "assets.h"
#include "ui.h"
#include "core.h"
#include "wm.h"
#include "shell.h"
#include "apps_files.h"
#include "apps_tools.h"
#include "settings.h"
#include "chess.h"
#include "destek.h"
#include "apps.h"
#include "kurulum.h"
#include "input.h"
#ifdef TALA_LINUX
#include "linux/dis.h"
#include "linux/magaza.h"
#include "linux/gorev.h"
#else
#include "disyok.h"
#endif

static void get_now(void) { now_t = time_shift(utc_now(), cfg.tz); }

/* ---- hata ekrani ---- */
static u64 image_base, image_size;
#if defined(__aarch64__) && !defined(TALA_LINUX)
static void panic_line(int y, const CH *s, u32 c) {
    if (fnt[F_R13].h) text_c(FT(F_R13), W / 2, y, s, c);
}
static void panic_handler(UINTN type, u64 *ctx) {
    static int in_panic;
    if (in_panic) for (;;) {}
    in_panic = 1;
    u64 elr = ctx[96], esr = ctx[99], far = ctx[100], fp = ctx[29], lr = ctx[30];
    cfg.safe_blit = 0;
    cfg.night = cfg.invert = cfg.gray = 0;
    cfg.brightness = 100;
    cfg.zoom_on = 0;
    asleep = 0;
    G = &back;
    clip_reset(G);
    fill(0, 0, W, H, RGB(0x141416));
    if (fnt[F_B22].h) text_c(FT(F_B22), W / 2, H / 2 - 120, u"TALA-OS bir sorun nedeniyle yeniden başlatılacak.", RGB(0xF2F2F4));
    panic_line(H / 2 - 70, u"20 saniye içinde otomatik olarak yeniden başlar.", RGB(0x9C9CA3));
    CH s[160];
    fmt(s, 160, u"tür %d   ESR %u   FAR %u", (int)type, esr, far);
    panic_line(H / 2 - 20, s, RGB(0x8E8E93));
    fmt(s, 160, u"PC +%u   LR +%u", elr - image_base, lr - image_base);
    panic_line(H / 2 + 4, s, RGB(0x8E8E93));
    scpy(s, u"yığın:", 160);
    for (int i = 0; i < 8 && fp && !(fp & 7); i++) {
        u64 ret = ((u64 *)fp)[1];
        if (ret < image_base || ret >= image_base + image_size) break;
        CH t[24];
        fmt(t, 24, u" +%u", ret - image_base);
        scat(s, t, 160);
        fp = ((u64 *)fp)[0];
    }
    panic_line(H / 2 + 28, s, RGB(0x8E8E93));
    present_rect(rect_(0, 0, W, H));
    for (int i = 0; i < 20; i++) BS->Stall(1000000);
    RT->ResetSystem(0, 0, 0, NULL);
}
static void install_panic_handler(void) {
    CPUARCH *cpu = NULL;
    if (!ERR(BS->LocateProtocol(&G_CPU, NULL, (void **)&cpu)) && cpu) cpu->Register(cpu, 0, panic_handler);
}
#else
static void install_panic_handler(void) {}
#endif

/* Sanal SVGA aygitlari: dogrudan yazilan kare tamponunun yenilenmesi icin izleme acik olmali */
#ifdef X86_KAPI
static void port_out(u16 port, u32 v) { __asm__ volatile("outl %0, %1" : : "a"(v), "Nd"(port)); }
static u32 port_in(u16 port) {
    u32 v;
    __asm__ volatile("inl %1, %0" : "=a"(v) : "Nd"(port));
    return v;
}
#endif
static void svga_enable_traces(void) {
    UINTN n = 0;
    HANDLE *h = NULL;
    if (ERR(BS->LocateHandleBuffer(2, &G_PCIIO, NULL, &n, &h))) return;
    for (UINTN i = 0; i < n; i++) {
        PCIIO *p;
        u32 id = 0, v = 0;
        if (ERR(BS->HandleProtocol(h[i], &G_PCIIO, (void **)&p))) continue;
        p->CfgRead(p, 2, 0, 1, &id);
        if (id == 0x040615AD) { /* VMSVGA3 (VirtualBox ARM): kayitlar bellek uzerinden */
            if (!ERR(p->MemRead(p, 2, 0, 45 * 4, 1, &v)) && !v) {
                v = 1;
                p->MemWrite(p, 2, 0, 45 * 4, 1, &v);
            }
        }
#ifdef X86_KAPI
        else if (id == 0x040515AD) { /* VMSVGA2 (x86): sira ve deger kapilari */
            u32 bar = 0;
            p->CfgRead(p, 2, 0x10, 1, &bar);
            if (bar & 1) {
                u16 io = (u16)(bar & ~3u);
                port_out(io, 45);
                if (!port_in(io + 1)) {
                    port_out(io, 45);
                    port_out(io + 1, 1);
                }
            }
        }
#endif
    }
    BS->FreePool(h);
}

/* ---- guc ---- */
#ifdef X86_KAPI
static u32 rd32(const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; }
static const u8 *acpi_table(const u8 *root, int entry, const char *sig) {
    for (u32 o = 36; o + entry <= rd32(root + 4); o += entry) {
        const u8 *t = (const u8 *)(UINTN)rd32(root + o); /* tablolar 4 GB altinda */
        if (t && !memcmp(t, sig, 4)) return t;
    }
    return NULL;
}
/* VirtualBox'in x86 aygit yazilimi ResetSystem(kapat) cagrisinda takilip kalir; orada gucu
 * ACPI'nin PM1a yazmacindan keseriz (deger DSDT'deki _S5 paketinden). Diger makinelere dokunmaz. */
static void acpi_power_off(void) {
    const CONFTAB *ct = ST->tables;
    const u8 *rsdp = NULL;
    for (UINTN i = 0; i < ST->ntables; i++)
        if (!memcmp(&ct[i].guid, &G_ACPI, sizeof(GUID))) rsdp = ct[i].table;
    if (!rsdp || memcmp(rsdp + 9, "VBOX", 4)) return;
    int x = rsdp[15] >= 2 && rd32(rsdp + 24);
    const u8 *facp = acpi_table((const u8 *)(UINTN)rd32(rsdp + (x ? 24 : 16)), x ? 8 : 4, "FACP");
    if (!facp) return;
    const u8 *dsdt = (const u8 *)(UINTN)rd32(facp + 40);
    u16 pm1a = (u16)rd32(facp + 64);
    if (!dsdt || !pm1a) return;
    for (u32 i = 36; i + 9 < rd32(dsdt + 4); i++) {
        const u8 *p = dsdt + i;
        if (memcmp(p, "_S5_", 4) || p[4] != 0x12) continue;
        p += 5 + (p[5] >> 6) + 2; /* PkgLength ve oge sayisi */
        u8 typ = p[0] == 0x0A ? p[1] : p[0];
        __asm__ volatile("outw %0, %1" : : "a"((u16)((typ & 7) << 10 | 0x2000)), "Nd"(pm1a));
        BS->Stall(1000000);
        return;
    }
}
#else
static void acpi_power_off(void) {}
#endif

/* ---- ekran modlari ---- */
static void list_modes(void) {
    nvmodes = 0;
    for (int pass = 0; pass < 2 && !nvmodes; pass++) /* once 1024x720 ve ustu, yoksa kucukler */
        for (u32 i = 0; i < gop->mode->max; i++) {
            GOPINFO *info;
            UINTN sz;
            if (ERR(gop->QueryMode(gop, i, &sz, &info))) continue;
            int w = info->w, h = info->h;
            u32 format = info->format;
            BS->FreePool(info);
            if (w > 2560 || h > 1600 || w < (pass ? 640 : 1024) || h < (pass ? 480 : 720)) continue;
            int k = 0;
            while (k < nvmodes && (vmodes[k].w != w || vmodes[k].h != h)) k++;
            if (k < nvmodes) {
                if (format == 1) vmodes[k].mode = i;
                continue;
            }
            /* alana gore buyukten kucuge sirali ekle */
            int at = 0;
            while (at < nvmodes && (u32)vmodes[at].w * vmodes[at].h >= (u32)w * h) at++;
            if (at >= 24) continue;
            if (nvmodes < 24) nvmodes++;
            for (int j = nvmodes - 1; j > at; j--) vmodes[j] = vmodes[j - 1];
            vmodes[at].mode = i;
            vmodes[at].w = w;
            vmodes[at].h = h;
        }
}
static int find_mode(int w, int h) {
    for (int i = 0; i < nvmodes; i++)
        if (vmodes[i].w == w && vmodes[i].h == h) return i;
    return -1;
}
static void set_mode(void) {
    int pick = cfg.res_w ? find_mode(cfg.res_w, cfg.res_h) : -1;
    if (pick < 0) pick = find_mode(1920, 1080);
    int cw = gop->mode->info->w, ch = gop->mode->info->h;
    if (pick < 0 && (cw < 1024 || ch < 720 || cw > 2560 || ch > 1600))
        for (int i = 0; i < nvmodes && pick < 0; i++)
            if ((u32)vmodes[i].w * vmodes[i].h <= 1920u * 1200u) pick = i;
    if (pick >= 0 && vmodes[pick].mode != gop->mode->mode) gop->SetMode(gop, vmodes[pick].mode);
    W = gop->mode->info->w;
    H = gop->mode->info->h;
}
/* tum tamponlar en buyuk moda gore bir kez ayrilir */
static u64 max_pixels(void) {
    u64 m = (u64)gop->mode->info->w * gop->mode->info->h;
    for (int i = 0; i < nvmodes; i++)
        if ((u64)vmodes[i].w * vmodes[i].h > m) m = (u64)vmodes[i].w * vmodes[i].h;
    return m;
}

#ifdef TALA_LINUX
static u64 total_memory_mb(void) { return (u64)k_bellek_mb(); }
#else
static u64 total_memory_mb(void) {
    UINTN size = 0, mkey, dsize = 0;
    u64 pages = 0;
    u32 ver;
    u8 *map = NULL;
    BS->GetMemoryMap(&size, NULL, &mkey, &dsize, &ver);
    size += 4096;
    if (ERR(BS->AllocatePool(2, size, (void **)&map))) return 0;
    if (!ERR(BS->GetMemoryMap(&size, map, &mkey, &dsize, &ver)))
        for (UINTN o = 0; o < size; o += dsize) {
            u32 type = *(u32 *)(map + o);
            if ((type >= 1 && type <= 7) || type == 9 || type == 10) pages += *(u64 *)(map + o + 24);
        }
    BS->FreePool(map);
    return pages / 256;
}
#endif

/* ---- acilis ekrani ---- */
static float boot_p;
static void boot_draw(int full) {
    G = &back;
    clip_reset(G);
    int bx = W / 2 - 110, by = H / 2 + 92;
    if (full) {
        fill(0, 0, W, H, RGB(0x000000));
        logo(96, W / 2, H / 2 - 30, RGB(0xFFFFFF));
    }
    fill(bx - 2, by - 2, 224, 10, RGB(0x000000));
    rrect(bx, by, 220, 6, 3, RGB(0x3A3A3C));
    int w = (int)(220 * fclamp(boot_p, 0, 1));
    if (w >= 6) rrect(bx, by, w, 6, 3, RGB(0xF2F2F4));
    present_rect(full ? rect_(0, 0, W, H) : rect_(bx - 2, by - 2, 224, 10));
}
/* cubugun altinda kisa aciklama */
static void boot_yazi(const CH *s) {
    G = &back;
    clip_reset(G);
    fill(0, H / 2 + 116, W, 30, RGB(0x000000));
    text_c(FT(F_R13), W / 2, H / 2 + 120, s, RGB(0x98989D));
    present_rect(rect_(0, H / 2 + 116, W, 30));
}
/* ilerleme cubugunu yumusakca hedefe getirir (gecen sure gercek bekleme icinde) */
static void boot_to(float target, int ms) {
#ifdef TALA_LINUX
    target = 0.55f + target * 0.45f;
    ms /= 5;
#endif
    float from = boot_p;
    u64 t0 = now_us(), dur = ms * 1000ULL;
    for (;;) {
        float k = (float)(now_us() - t0) / dur;
        if (k >= 1) break;
        boot_p = from + (target - from) * ease_io(k);
        boot_draw(0);
        BS->Stall(16000);
    }
    boot_p = target;
    boot_draw(0);
}

#ifndef TALA_LINUX
#include "yukleyici.h"
#endif

static void first_run_files(void) {
    fs_mkdir(u"\\TALA");
    fs_mkdir(u"\\TALA\\TRASH");
    fs_mkdir(NOTES_DIR);
    fs_mkdir(STICKY_DIR);
    fs_mkdir(DESKTOP_DIR);
    fs_mkdir(u"\\Belgeler");
    fs_mkdir(u"\\İndirilenler");
    fs_mkdir(u"\\Resimler");
    DIS(fs_mkdir(UYG_DIR); fs_mkdir(UYG_ONBELLEK);)
}
static void welcome_file(void) {
    static const CH text_[] =
        u"TALA-OS " TALA_VERSION u"'e hoş geldiniz.\n\n"
        u"Dock: uygulamaları açar. Üstüne gelince büyür.\n"
        u"Menü çubuğu: sol üstteki TALA menüsünden sistem komutları.\n\n"
        u"Klavye (⌘ = Ctrl veya sağ ⌘)\n"
        u"  ⌘Boşluk   Spotlight\n"
        u"  ⌘Tab      Uygulama değiştir\n"
        u"  ⌘W / ⌘Q   Kapat / Çık\n"
        u"  ⌘M        Küçült\n"
        u"  F3 / F4   Mission Control / Uygulamalar\n"
        u"  F12       Ekran resmi\n"
        u"  ⌘L        Ekranı kilitle\n\n"
        u"Tarayıcı: Dock'taki küre simgesi.\n"
        u"Linux uygulamaları: indirdiğiniz .AppImage dosyasını Finder'da çift tıklayın.\n"
        u"Çözünürlük: Sistem Ayarları > Ekranlar.\n"
        u"Notlar, ayarlar ve dosyalar diske kaydedilir.\n";
    static u8 b[2000];
    fs_write(u"\\Masaüstü\\Hoş Geldiniz.txt", b, utf16to8(text_, slen(text_), b, sizeof b));
}

/* ---- animasyonlar ---- */
static int animate(u64 t) {
    int busy = wm_animate(t);
    static int lmx, lmy;
    /* otomatik gizlenen Dock: alt kenara gelince cikar */
    int over_dock = mouse_x >= dock_bg.x - 24 && mouse_x < dock_bg.x + dock_bg.w + 24;
    int tam = tam_ekran();
    int cubuk = !tam || mouse_y < 1 || (mb_show > 0.5f && mouse_y < MENU_H + 2) || (panel_live(&menup) && !menu_from_dock) ||
                panel_live(&ccp) || panel_live(&ncenter);
    if (approach(&mb_show, cubuk ? 1.0f : 0.0f, 0.3f)) { dirty(rect_(0, 0, W, MENU_H)); busy = 1; }
    int want = (!cfg.autohide && !tam) || mouse_y >= H - (tam ? 1 : 3) || (menu_from_dock && panel_live(&menup)) ||
               (dock_show > 0.5f && over_dock && mouse_y >= dock_bg.y - 10);
    if (approach(&dock_show, want ? 1.0f : 0.0f, 0.3f)) {
        dock_layout();
        dirty_dock();
        busy = 1;
    }
    int near = !locked && !asleep && !panel_live(&alertp) && !panel_live(&menup) && drag.kind != 1 && drag.kind != 2 &&
               cfg.magnify && dock_show > 0.9f && over_dock &&
               mouse_y >= dock_bg.y - 6 - (dock_mag > 0.5f ? cfg.magsize - cfg.dock : 0);
    if (approach(&dock_mag, near ? 1.0f : 0.0f, 0.26f)) { dirty_dock(); busy = 1; }
    else if (dock_mag > 0 && (mouse_x != lmx || mouse_y != lmy)) dirty_dock();
    lmx = mouse_x;
    lmy = mouse_y;
    for (int a = 0; a < APP_MAX; a++) {
        if (!bounce_t[a]) continue;
        if ((i64)(t - bounce_t[a]) > 1500000) bounce_t[a] = 0;
        dirty_dock();
        busy = 1;
    }
    busy |= panel_anim(&menup, 0.5f);
    busy |= panel_anim(&spot, 0.34f);
    busy |= panel_anim(&ccp, 0.28f);
    busy |= panel_anim(&ncenter, 0.2f);
    busy |= panel_anim(&banner, 0.2f);
    busy |= panel_anim(&alertp, 0.28f);
    busy |= panel_anim(&switcher, 0.45f);
    busy |= panel_anim(&thumb, 0.2f);
    if (panel_live(&banner) && (i64)(t - banner_t0) > 4500000) panel_close(&banner);
    if (panel_live(&thumb) && (i64)(t - thumb_t) > 4000000) panel_close(&thumb);
    if (panel_live(&switcher) && (i64)(t - sw_t) > 900000) switcher_commit();
    if (approach(&alert_dim, panel_live(&alertp) ? 1.0f : 0.0f, 0.25f)) { dirty_all(); busy = 1; }
    if (lp_open) {
        if (approach(&lp_t, lp_closing ? 0.0f : 1.0f, 0.22f)) { dirty_all(); busy = 1; }
        if (lp_closing && lp_t <= 0.01f) { lp_open = 0; lp_closing = 0; dirty_all(); }
    }
    if (locked == 3) {
        if (approach(&lock_t, 1, 0.16f)) { dirty_all(); busy = 1; }
        if (lock_t >= 0.999f) { locked = 1; lock_t = 1; dirty_all(); }
    } else if (locked == 2) {
        if (approach(&lock_t, 0, 0.13f)) { dirty_all(); busy = 1; }
        if (lock_t <= 0.01f) { locked = 0; lock_t = 1; dirty_all(); }
    }
    if (wall_fade < 1) {
        wall_fade = fclamp(wall_fade + 0.07f, 0, 1);
        blur_crossfade();
        dirty_all();
        busy = 1;
    }
    if (flash_t > 0) {
        flash_t = fclamp(flash_t - 0.09f, 0, 1);
        dirty_all();
        busy = 1;
    }
    if (locked == 1 && kur_acik && kur_ui.animating) { lock_redraw = 1; busy = 1; }
    if (lock_shake) {
        if ((i64)(t - lock_shake) > 420000) lock_shake = 0;
        lock_redraw = 1;
        busy = 1;
    }
    busy |= glide_step();
    if (saver_on) { /* ~30 kare/sn yeterli */
        static u64 last;
        if (t - last >= 33000) {
            last = t;
            dirty_all();
        }
    }
    return busy;
}

/* sistem tiki 10 ms'den 2 ms'ye: USB fare raporlari ve zamanlayicilar 5 kat hizli islenir */
static void fast_timer(void) {
    TIMERARCH *tm = NULL;
    u64 period = 0;
    if (!ERR(BS->LocateProtocol(&G_TIMER, NULL, (void **)&tm)) && tm && !ERR(tm->get(tm, &period)) && period > 20000)
        tm->set(tm, 20000);
}

/* oturum acilinca secili uygulamalari ac */
static void open_login_items(void) {
    for (int a = 0; a < APP_COUNT; a++) {
        if (!(cfg.login_mask >> a & 1) || a == APP_APPS || a == APP_ABOUT || a == APP_DISARI || app_window_count(a)) continue;
        if (a == APP_STICKIES) stickies_launch();
        else open_app(a, NULL);
    }
}

/* saniyede bir: ekran suresi, gunluk sinir, otomatik gorunum, duvar kagidi degisimi */
static void every_second(u64 t) {
    static int tick_n, warned_day;
    static u64 shuffle_at;
    if (st_day != today_key()) {
        st_day = today_key();
        memset(st_sec, 0, sizeof st_sec);
    }
    if (!locked && !asleep && !saver_on && (i64)(t - last_input_us) < 300000000) {
        Win *w = win_active();
        if (w) st_sec[w->app]++;
    }
    if (++tick_n >= 60) {
        tick_n = 0;
        screentime_save();
    }
    if (cfg.st_limit && !locked && warned_day != st_day && st_total() >= (u32)cfg.st_limit * 60) {
        warned_day = st_day;
        notify(IC_SETTINGS, u"Ekran Süresi", u"Bugünkü süre sınırınıza ulaştınız.");
    }
    if (cfg.auto_dark) {
        int dark = now_t.hour >= 19 || now_t.hour < 7;
        if (dark != cfg.dark) {
            cfg.dark = dark;
            appearance_changed();
        }
    }
    if (cfg.shuffle && nwall > 1) {
        if (!shuffle_at) shuffle_at = t + (u64)cfg.shuffle * 60000000;
        else if ((i64)(t - shuffle_at) >= 0 && !locked && !asleep) {
            shuffle_at = t + (u64)cfg.shuffle * 60000000;
            set_wallpaper((cfg.wall + 1) % nwall);
        }
    } else shuffle_at = 0;
}

static void periodic(u64 t) {
    static u64 last_second, last_tick, last_scan, blink_phase;
    static int scans;
    static int last_min = -1, told_events;
    if (t - last_second >= 250000) {
        last_second = t;
        get_now();
        int key = now_t.minute * 60 + (cfg.seconds ? now_t.second : 0);
        if (key != last_min) {
            last_min = key;
            dirty_menubar();
            if (locked) lock_redraw = 1;
            dirty_dock();
            rem_check();
            redraw_app(APP_CALENDAR);
        }
    }
    if (t - last_tick >= 1000000) {
        last_tick = t;
        every_second(t);
    }
    if (!locked && !told_events) {
        told_events = 1;
        open_login_items();
        for (int i = 0; i < nevents; i++)
            if (events[i].y == now_t.year && events[i].m == now_t.month && events[i].d == now_t.day)
                notify(IC_CALENDAR, u"Bugün", events[i].title);
    }
    timer_check();
    res_tick(t);
    /* ilk ~10 saniye: gec gelen USB aygitlari (Kilitli Mod kilit ekraninda yeni aygit kabul etmez) */
    if (scans < 20 && t - last_scan > 500000 && !(cfg.lockdown && locked && nkbd)) {
        last_scan = t;
        scans++;
        if (!nmice || !nkbd || usb_devices < 2) {
            connect_all();
            find_devices();
        }
    }
    settings_flush(t);
    desk_refresh();
    i64 idle = (i64)(t - last_input_us);
    if (cfg.saver_after && !saver_on && !asleep && idle > (i64)cfg.saver_after * 60000000) saver_start();
    if (cfg.sleep_after && !asleep && idle > (i64)cfg.sleep_after * 60000000) sleep_now();
    int al_min = effective_autolock();
    if (al_min && !locked && !asleep && idle > (i64)al_min * 60000000) lock_screen(0);
    if (t / 530000 != blink_phase) {
        blink_phase = t / 530000;
        Win *w = win_active();
        if (w && w->ui.has_caret && !locked) w->redraw = 1;
        if (spot.open) spot.redraw = 1;
        if (alertp.open && al.has_field) alertp.redraw = 1;
        if (lp_open && lp_query[0]) dirty_all();
        if (locked == 1 && (cfg.pass_hash[0] || (kur_acik && kur_ui.has_caret))) lock_redraw = 1;
    }
    if (mouse_btn == 0 && drag.kind) drag.kind = 0;
    for (int i = 0; i < MAXWIN; i++)
        if (wins[i].used && APPS[wins[i].app].tick) APPS[wins[i].app].tick(&wins[i], t);
}

#ifdef TALA_BENCH
#include "bench.h"
#endif

STATUS efi_main(HANDLE image, SYSTAB *st) {
    ST = st;
    BS = st->bs;
    RT = st->rt;
    BS->SetWatchdogTimer(0, 0, 0, NULL);
    timer_calibrate();
    fast_timer();
    BS->CreateEvent(0, 0, NULL, NULL, &input_ev);
    boot_us = now_us();
    if (ERR(BS->LocateProtocol(&G_GOP, NULL, (void **)&gop))) return EFI_ERR(3);
    cfg_defaults();

    /* ayarlar (cozunurluk dahil) ekran modundan once okunur */
#ifndef TALA_LINUX
    LOADED *li;
    SFS *fs;
    if (!ERR(BS->HandleProtocol(image, &G_LOADED, (void **)&li))) {
        image_base = (u64)(UINTN)li->base;
        image_size = li->size;
        if (!ERR(BS->HandleProtocol(li->device, &G_SFS, (void **)&fs)) && ERR(fs->OpenVolume(fs, &root))) root = NULL;
    }
#endif
    int had_settings = settings_load();
    theme_apply();
    list_modes();
    set_mode();
    u64 bytes = max_pixels() * 4;
    u32 *bp = xalloc(bytes);
    if (!bp) return EFI_ERR(9);
    back = surf(bp, W, H);
    vram_copy = xalloc(bytes); /* 0: hicbir piksel ekranda bilinmiyor */
    max_frame_bytes = bytes;
    svga_enable_traces();
    for (u64 i = 0; i < (u64)W * H; i++) bp[i] = 0xFF000000u;
    present_rect(rect_(0, 0, W, H));
    install_panic_handler();
    if (!assets_load()) {
        struct { STATUS (*Reset)(void *, u8); STATUS (*Out)(void *, CH *); } *con = st->out;
        con->Out(con, (CH *)u"\r\nTALA-OS: \\TALA\\SYS\\ASSETS.BIN okunamadi.\r\n");
        for (;;) BS->Stall(1000000);
    }
    yazi_tipleri = fnt;
    dil_uygula();
    DIS(k_dil(DILLER[cfg.dil].kod);)
#ifndef TALA_LINUX
    boot_draw(1);
    linux_baslat(image);
#else
    boot_p = 0.55f; /* cubugun yarisini yukleyici doldurdu */
    boot_draw(1);
#endif
    u64 boot_start = now_us();
    boot_to(0.12f, 250);

    blur_wall = xalloc(bytes);
    wall_px = xalloc(bytes);
    wall_old = xalloc(bytes);
    lock_px = xalloc(bytes);
    lp_bg = xalloc(bytes);
    blur_from = xalloc(bytes);
    blur_to = xalloc(bytes);
    if (!blur_wall || !wall_px || !wall_old || !lock_px || !lp_bg || !blur_from || !blur_to) return EFI_ERR(9);
    get_now();
    if (cfg.auto_dark) {
        cfg.dark = now_t.hour >= 19 || now_t.hour < 7;
        theme_apply();
    }
    if (cfg.wall >= nwall) cfg.wall = 0;
    wallpaper_load(cfg.wall, wall_px);
    boot_to(0.34f, 200);
    make_blur_wall();
    G = &back;
    boot_to(0.45f, 150);

    connect_all();
    boot_to(0.62f, 700);
    connect_all();
    boot_to(0.72f, 500);
    find_devices();
    boot_to(0.8f, 200);

    first_run_files();
    if (had_settings && !cfg.kurulum && cfg.pass_hash[0]) cfg.kurulum = 1; /* eski surumden gelen, parolasi olan kurulum: kilit ekrani atlanmasin */
    if (!had_settings) {
        welcome_file();
        settings_save();
    }
    events_load();
    rem_load();
    screentime_load();
    desk = xalloc(sizeof(Ent) * 64);
    desk_refresh();
    ram_mb = total_memory_mb();
    mem_total_mb = ram_mb;
    ptr_fx = W / 2.0f;
    ptr_fy = H / 2.0f;
    mouse_x = W / 2;
    mouse_y = H / 2;
    panel_open(&menubar, rect_(0, 0, W, MENU_H), 0);
    menubar.t = 1;
    dock_show = cfg.autohide ? 0 : 1;
    dock_layout();
    boot_to(1.0f, 300);
#ifndef TALA_LINUX
    while (now_us() - boot_start < 2600000) BS->Stall(20000);
#endif

    /* acilis ekranindan kilit ekranina capraz gecis */
    locked = 1;
    lock_t = 1;
    if (!cfg.kurulum) kurulum_ac(0);
    render_lock();
    u32 *splash = xalloc(bytes);
    if (splash) memcpy(splash, back.px, (u64)W * H * 4);
    int frames = cfg.reduce_motion ? 0 : 22;
    for (int f = 1; f <= frames && splash; f++) {
        u64 t0 = now_us();
        u32 k = (u32)(256 * ease_io((float)f / frames));
        for (u64 i = 0; i < (u64)W * H; i++) back.px[i] = lerp32(splash[i], lock_px[i], k);
        present_rect(rect_(0, 0, W, H));
        while (now_us() - t0 < 16667) BS->Stall(1000);
    }
    xfree(splash);
    lock_redraw = 0;
    dirty_all();
    dirty_menubar();
    cur_shown = -1;
    last_input_us = now_us();

    void *wake_ev[2];
    BS->CreateEvent(0x80000000, 0, NULL, NULL, &wake_ev[0]);
    BS->SetTimer(wake_ev[0], 1, 40000); /* 4 ms: klavye ve saat isleri */
    wake_ev[1] = input_ev;            /* fare: aninda */
    u64 stat_t = now_us(), busy_us = 0;
    u32 frames_count = 0;
#ifdef TALA_BENCH
    bench_run();
#endif
    for (;;) {
        u64 t0 = now_us();
        poll_keyboard();
        poll_mouse();
        DIS(konak_olaylari();)
        u64 t = now_us(); /* girdiyle baslayan animasyonlar bu andan once baslamis olur */
        periodic(t);
        int moving = animate(t);
        cursor_update();
        DIS(dis_esitle(t);)
        u64 r0 = now_us();
        if (render_frame()) {
            frames_count++;
            frame_us = (frame_us * 7 + (u32)(now_us() - r0)) / 8;
        }
        u64 t1 = now_us();
        busy_us += t1 - t0;
        if (t1 - stat_t >= 1000000) {
            for (int i = 0; i < 59; i++) cpu_hist[i] = cpu_hist[i + 1];
            cpu_hist[59] = fclamp((float)busy_us / (float)(t1 - stat_t), 0, 1);
            frames_per_sec = frames_count;
            frames_count = 0;
            busy_us = 0;
            stat_t = t1;
        }
        if (moving) { /* animasyon: tam 60 kare/sn */
#ifdef TALA_LINUX
            k_kare_bekle(t0);
#else
            for (u64 e = now_us() - t0; e < 16667; e = now_us() - t0) BS->Stall(e < 15600 ? 1000 : 100);
#endif
        } else { /* surukleme dahil: girdi gelir gelmez ciz */
            UINTN idx;
            BS->WaitForEvent(input_ev ? 2 : 1, wake_ev, &idx);
        }
    }
}

/* GCC (ELF) ile derlenen mimariler: aygit yazilimi kayan nokta birimini acik birakmayabilir.
   efi_main'in kendisi kayan nokta yazmaclari kaydedebildigi icin bu, ondan once yapilir. */
#if defined(__ELF__) && !defined(TALA_LINUX)
#if defined(__riscv)
__asm__(".section .text.start, \"ax\", @progbits\n"
        ".globl _start\n"
        ".type _start, @function\n"
        "_start:\n"
        "    li t0, 0x2000\n" /* sstatus.FS = Initial */
        "    csrs sstatus, t0\n"
        "    fscsr zero\n"
        "    tail efi_main\n"
        ".previous\n");
#elif defined(__loongarch__)
__asm__(".section .text.start, \"ax\", @progbits\n"
        ".globl _start\n"
        ".type _start, @function\n"
        "_start:\n"
        "    li.w $t0, 1\n" /* EUEN.FPE */
        "    csrxchg $t0, $t0, 0x2\n"
        "    movgr2fcsr $fcsr0, $zero\n"
        "    b efi_main\n"
        ".previous\n");
#elif defined(__arm__)
__asm__(".section .text.start, \"ax\", %progbits\n"
        ".arm\n"
        ".fpu vfpv3-d16\n"
        ".globl _start\n"
        ".type _start, %function\n"
        "_start:\n"
        "    mrc p15, 0, r2, c1, c0, 2\n" /* CPACR: cp10/cp11 acik */
        "    orr r2, r2, #0x00F00000\n"
        "    mcr p15, 0, r2, c1, c0, 2\n"
        "    isb\n"
        "    mov r2, #0x40000000\n" /* FPEXC.EN */
        "    vmsr fpexc, r2\n"
        "    mov r2, #0\n"
        "    vmsr fpscr, r2\n"
        "    b efi_main\n"
        ".previous\n");
#endif
#endif
