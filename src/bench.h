/* Kare suresi olcumu. Yalnizca -DTALA_BENCH ile derlenir (tools/bench.sh);
   normal ISO/VDI derlemelerinde yer almaz. Acilista kendiliginden calisir,
   sabit senaryolari oynatir ve sonuclari ekrana yazar. */
typedef struct { const CH *name; u32 frames; u64 total, max, paint, compose, present; } Bench;
#define BENCH_N 14
static Bench bres[2][BENCH_N];
static int bench_res_w[2], bench_res_h[2];

static int bench_frame(Bench *b) {
    u64 p0 = bench_paint, c0 = bench_compose, s0 = bench_present;
    u64 t0 = now_us();
    last_input_us = t0;
    int busy = animate(t0);
    cursor_update();
    render_frame();
    u64 dt = now_us() - t0;
    if (b) {
        b->frames++;
        b->total += dt;
        if (dt > b->max) b->max = dt;
        b->paint += bench_paint - p0;
        b->compose += bench_compose - c0;
        b->present += bench_present - s0;
    }
    return busy;
}
/* animasyonlar bitene kadar */
static void bench_settle(Bench *b, int maxf) {
    for (int i = 0; i < maxf; i++)
        if (!bench_frame(b) && i > 2) break;
}
static void bench_wait(void) { bench_settle(NULL, 600); }

static void bench_scenarios(Bench *r) {
    int n = 0;
    Bench *b;
#define SCENARIO(nm) b = &r[n++]; b->name = nm;
    /* pencereler */
    open_app(APP_FINDER, NULL);
    bench_wait();
    open_app(APP_NOTES, NULL);
    bench_wait();
    open_app(APP_SETTINGS, NULL);
    bench_wait();
    Win *w = win_active();

    SCENARIO(u"Pencere sürükleme");
    drag.kind = 1;
    drag.win = win_index(w);
    drag.ox = 120;
    drag.oy = 14;
    for (int i = 0; i < 120; i++) {
        mouse_x = W / 2 - 300 + (int)(fsin_(i * 0.08f) * 260);
        mouse_y = H / 3 + (int)(fcos_(i * 0.08f) * 120);
        ptr_fx = (float)mouse_x;
        on_move();
        bench_frame(b);
    }
    drag.kind = 0;
    bench_wait();

    SCENARIO(u"Dock büyütme");
    dock_layout();
    for (int i = 0; i < 120; i++) {
        mouse_x = dock_bg.x + 20 + (dock_bg.w - 40) * i / 120;
        mouse_y = H - cfg.dock / 2 - 14;
        ptr_fx = (float)mouse_x;
        on_move();
        bench_frame(b);
    }
    mouse_x = W / 2;
    mouse_y = H / 2;
    ptr_fx = (float)mouse_x;
    on_move();
    bench_wait();

    SCENARIO(u"İmleç hareketi");
    for (int i = 0; i < 120; i++) {
        mouse_x = 200 + i * 9;
        mouse_y = 160 + (i % 30) * 9;
        ptr_fx = (float)mouse_x;
        on_move();
        bench_frame(b);
    }
    bench_wait();

    SCENARIO(u"Pencere içeriği yenileme");
    for (int i = 0; i < 40; i++) {
        w = win_active();
        if (w) w->redraw = 1;
        bench_frame(b);
    }

    SCENARIO(u"Tam ekran yenileme");
    for (int i = 0; i < 20; i++) {
        dirty_all();
        bench_frame(b);
    }

    SCENARIO(u"Spotlight");
    for (int k = 0; k < 2; k++) {
        spot_open();
        bench_settle(b, 100);
        panel_close(&spot);
        bench_settle(b, 100);
    }

    SCENARIO(u"Denetim Merkezi");
    for (int k = 0; k < 2; k++) {
        cc_open();
        bench_settle(b, 100);
        cc_close();
        bench_settle(b, 100);
    }

    SCENARIO(u"Mission Control");
    mc_enter(1);
    bench_settle(b, 200);
    mc_exit(NULL);
    bench_settle(b, 200);

    SCENARIO(u"Uygulamalar ekranı");
    for (int k = 0; k < 2; k++) {
        u64 t0 = now_us();
        launchpad_open();
        bench_frame(b);
        u64 open = now_us() - t0;
        if (open > b->max) b->max = open;
        bench_settle(b, 100);
        launchpad_close();
        bench_settle(b, 100);
    }

    SCENARIO(u"Küçült ve geri aç");
    w = win_active();
    if (w) {
        win_minimize(w);
        bench_settle(b, 300);
        win_restore(w);
        bench_settle(b, 300);
    }

    SCENARIO(u"Pencere aç ve kapat");
    open_app(APP_CALC, NULL);
    bench_settle(b, 400);
    w = win_active();
    if (w) win_close(w);
    bench_settle(b, 400);

    SCENARIO(u"Duvar kâğıdı geçişi");
    int old = cfg.wall;
    set_wallpaper((cfg.wall + 1) % nwall);
    bench_settle(b, 100);
    set_wallpaper(old);
    bench_settle(b, 100);
#undef SCENARIO
    /* bir sonraki tur icin pencereleri kapat */
    for (int i = 0; i < MAXWIN; i++)
        if (wins[i].used) win_close(&wins[i]);
    bench_wait();
}

static void bench_ms(CH *s, int cap, u64 us) { fmt(s, cap, u"%u,%u", us / 1000, us % 1000 / 100); }

static void bench_report(void) {
    G = &back;
    clip_reset(G);
    fill(0, 0, W, H, RGB(0x101014));
    const Font *f = FT(F_R14), *fb = FT(F_S15);
    text(fb, 40, 30, u"TALA-OS kare süresi ölçümü (ms; küçük olan iyi)", RGB(0xFFFFFF));
    int y = 80;
    for (int r = 0; r < 2; r++) {
        if (!bench_res_w[r]) continue;
        CH s[96];
        fmt(s, 96, u"%d × %d", bench_res_w[r], bench_res_h[r]);
        text(fb, 40, y, s, RGB(0xFF9F0A));
        static const CH *head[] = {u"kare", u"ortalama", u"en kötü", u"çizim", u"birleştirme", u"ekrana yazma"};
        for (int c = 0; c < 6; c++) text_r(f, 420 + c * 130, y, head[c], RGB(0x8E8E93));
        y += 28;
        for (int i = 0; i < BENCH_N && bres[r][i].name; i++, y += 22) {
            Bench *b = &bres[r][i];
            u32 n = b->frames ? b->frames : 1;
            text(f, 40, y, b->name, RGB(0xEBEBF0));
            fmt(s, 96, u"%d", (int)b->frames);
            text_r(f, 420, y, s, RGB(0xEBEBF0));
            u64 v[5] = {b->total / n, b->max, b->paint / n, b->compose / n, b->present / n};
            for (int c = 0; c < 5; c++) {
                bench_ms(s, 96, v[c]);
                text_r(f, 420 + (c + 1) * 130, y, s, c == 0 ? RGB(0x30D158) : RGB(0xEBEBF0));
            }
        }
        y += 30;
    }
    /* zamanlayici: sistem tiki ve bostaki bekleme araligi (imlec akiciligi buna bagli) */
    typedef struct { void *reg; STATUS (*set)(void *, u64); STATUS (*get)(void *, u64 *); } TIMERARCH;
    static GUID G_TIMER = {0x26baccb3, 0x6f42, 0x11d4, {0xbc, 0xe7, 0x00, 0x80, 0xc7, 0x3c, 0x88, 0x81}};
    TIMERARCH *tm = NULL;
    u64 period = 0;
    if (!ERR(BS->LocateProtocol(&G_TIMER, NULL, (void **)&tm)) && tm) tm->get(tm, &period);
    void *ev;
    BS->CreateEvent(0x80000000, 0, NULL, NULL, &ev);
    BS->SetTimer(ev, 1, 100000);
    UINTN idx;
    BS->WaitForEvent(1, &ev, &idx);
    u64 t0 = now_us();
    for (int i = 0; i < 50; i++) BS->WaitForEvent(1, &ev, &idx);
    u64 gap = (now_us() - t0) / 50;
    BS->SetTimer(ev, 0, 0);
    CH s[128];
    fmt(s, 128, u"sistem tiki: %u µs    bostaki bekleme araligi: %u µs    GOP bicimi: %d", period / 10, gap,
        (int)gop->mode->info->format);
    text(f, 40, y, s, RGB(0x64D2FF));
    present_rect(rect_(0, 0, W, H));
}

static void bench_run(void) {
    locked = 0;
    lock_t = 1;
    dirty_all();
    dirty_menubar();
    bench_wait();
    static const int res[2][2] = {{1920, 1080}, {2560, 1440}};
    for (int r = 0; r < 2; r++) {
        int k = find_mode(res[r][0], res[r][1]);
        if (k < 0) continue;
        if (W != res[r][0] || H != res[r][1]) {
            apply_mode(vmodes[k].mode);
            bench_wait();
        }
        bench_res_w[r] = W;
        bench_res_h[r] = H;
        bench_scenarios(bres[r]);
    }
    int k = find_mode(1920, 1080);
    if (k >= 0 && (W != 1920 || H != 1080)) apply_mode(vmodes[k].mode);
    bench_report();
    for (;;) BS->Stall(1000000);
}
