/* Terminal, Hesap Makinesi, Takvim, Animsaticilar, Saat, Freeform, Etkinlik Monitoru, Yapiskan Notlar */

/* ---------------- Terminal ---------------- */
#define TC 200
#ifdef TALA_LINUX
#include "linux/ucbirim.h"
#define TL 1500
#else
#define TL 300
#endif
typedef struct {
    CH line[TL][TC];    /* halka: ilk satir bas'ta (bkz. tline) */
    int bas, n, scroll;
    CH in[TC];
    Editor ed;
    CH hist[32][TC];
    int hn, hpos;
    CH cwd[256];
#ifdef TALA_LINUX
    int kosan;          /* Linux komutu calisiyor: ekran uc'ta */
    CH komut[40];
    Uc uc;
    Hucre *renk;        /* renkli satirlarin hucreleri [TL][TC]; ilk Linux komutunda ayrilir */
    u8 renkli[TL];
#endif
} Term;

static CH *tline(Term *t, int i) { return t->line[(t->bas + i) % TL]; }
static void tput(Term *t, const CH *s) {
    int i = 0;
    do {
        if (t->n == TL) { t->bas = (t->bas + 1) % TL; t->n--; }
        CH *l = tline(t, t->n);
        DIS(t->renkli[(t->bas + t->n) % TL] = 0;)
        int k = 0;
        while (s[i] && s[i] != u'\n' && k < TC - 1) l[k++] = s[i++];
        l[k] = 0;
        t->n++;
        if (s[i] == u'\n') i++;
    } while (s[i]);
}
static void user_slug(CH *d, int cap) {
    int k = 0;
    for (const CH *p = cfg.user; *p && *p != u' ' && k < cap - 1; p++) {
        CH c = fold(*p);
        if ((c >= u'a' && c <= u'z') || (c >= u'0' && c <= u'9')) d[k++] = c;
    }
    d[k] = 0;
    if (!k) scpy(d, u"kullanici", cap);
}
static void term_prompt(const Term *t, CH *d, int cap) {
    CH u[32];
    user_slug(u, 32);
    fmt(d, cap, u"%s@TALA %s %% ", u, seq(t->cwd, u"\\") ? u"~" : path_name(t->cwd));
}
/* "a/../b" bicimindeki yolu cozer */
static void term_resolve(const Term *t, const CH *arg, CH *out, int cap) {
    CH work[520];
    if (arg[0] == u'~') fmt(work, 520, u"\\%s", arg + 1);
    else if (arg[0] == u'/' || arg[0] == u'\\') scpy(work, arg, 520);
    else path_join(work, 520, t->cwd, arg);
    out[0] = u'\\';
    out[1] = 0;
    int i = 0;
    while (work[i]) {
        while (work[i] == u'/' || work[i] == u'\\') i++;
        CH part[96];
        int k = 0;
        while (work[i] && work[i] != u'/' && work[i] != u'\\') { if (k < 95) part[k++] = work[i]; i++; }
        part[k] = 0;
        if (!k || seq(part, u".")) continue;
        if (seq(part, u"..")) {
            CH p[256];
            path_parent(out, p, 256);
            scpy(out, p, cap);
        } else {
            CH p[520];
            path_join(p, 520, out, part);
            scpy(out, p, cap);
        }
    }
}
static int term_split(CH *s, CH **av, int max) {
    int n = 0;
    while (*s && n < max) {
        while (*s == u' ') *s++ = 0;
        if (!*s) break;
        CH q = 0;
        if (*s == u'"') { q = *s; s++; }
        av[n++] = s;
        while (*s && (q ? *s != q : *s != u' ')) s++;
        if (*s) *s++ = 0;
    }
    return n;
}
static u64 boot_us;
#ifdef TALA_LINUX
/* Bilinmeyen komutlar Linux'ta, kendi ucunda calisir: etkilesimli programlar da (bash, sudo, nano, htop) bu pencerede acilir */
enum { NO_TERM = 4000 };
#define TERM_HW 8
#define TERM_HH 18
static int term_canli(const Win *w) { return w && w->app == APP_TERMINAL && w->st && ((Term *)w->st)->kosan; }
static void term_gecmis(void *v, const Hucre *h, int n) { /* yukari kayan satir, renkleriyle; uzun satirlar bolunur */
    Term *t = v;
    CH p[TC];
    int i = 0;
    while (n > 0 && h[n - 1].c == u' ' && !h[n - 1].arka) n--;
    do {
        int k = 0;
        for (; k < TC - 1 && i + k < n; k++) p[k] = h[i + k].c;
        p[k] = 0;
        tput(t, p);
        int y = (t->bas + t->n - 1) % TL;
        memcpy(t->renk + (UINTN)y * TC, h + i, sizeof(Hucre) * (UINTN)k);
        t->renkli[y] = 1;
        i += TC - 1;
    } while (i < n);
}
static void term_satir_ciz(Term *t, int i, int y, int wd, u32 zemin) {
    int r = (t->bas + i) % TL;
    if (!t->renkli[r]) { text_fit(FT(F_MONO), 10, y, wd - 20, t->line[r], T.text); return; }
    uc_hucreler(t->renk + (UINTN)r * TC, imin(slen(t->line[r]), (wd - 20) / TERM_HW), 10, y, TERM_HW, TERM_HH, -1, zemin);
}
static void term_olcu(const Win *w, int *sut, int *sat) {
    *sut = imax((w->f.w - 20) / TERM_HW, 20);
    *sat = imax((w->f.h - 40) / TERM_HH, 4);
}
static void term_linux(Term *t, Win *w, const CH *komut) {
    static char d[1100], k[800];
    int sut, sat;
    scopy8(d, fs_yol(t->cwd), 1100);
    k[utf16to8(komut, slen(komut), (u8 *)k, 790)] = 0;
    term_olcu(w, &sut, &sat);
    if (!t->renk) t->renk = xalloc(sizeof(Hucre) * TL * TC);
    t->uc.gecmis = term_gecmis;
    t->uc.sahip = t;
    t->uc.durum = t->uc.nyanit = 0;
    t->uc.baslik[0] = 0;
    uc_boyut(&t->uc, sut, sat);
    uc_sifirla(&t->uc);
    uc_sil(&t->uc, 0, 0, sut - 1, sat - 1);
    uc_git(&t->uc, 0, 0);
    scpy(t->komut, komut, 40);
    t->kosan = k_uc_ac(NO_TERM + win_index(w), d, k, sut, sat);
    if (!t->kosan) tput(t, u"tsh: komut başlatılamadı");
}
static void term_bitti(Term *t, Win *w) { /* ekranda kalanlar gecmise gecer, istem geri gelir */
    k_uc_kapat(NO_TERM + win_index(w));
    uc_yedek(&t->uc, 0);
    int n = uc_dolu(&t->uc);
    if (!t->uc.x && n == t->uc.y + 1) n--; /* imlec bos satirin basinda */
    for (int y = 0; y < n; y++) term_gecmis(t, uc_h(&t->uc, 0, y), t->uc.sut);
    t->kosan = 0;
    w->redraw = 1;
}
static void term_tick(Win *w, u64 now) {
    Term *t = w->st;
    static u8 b[16384];
    int no = NO_TERM + win_index(w), sut, sat, n = 0;
    (void)now;
    if (!t->kosan) return;
    term_olcu(w, &sut, &sat);
    if (w->anim == AN_NONE && !w->minimized && (sut != t->uc.sut || sat != t->uc.sat)) {
        uc_boyut(&t->uc, sut, sat);
        k_uc_boyut(no, t->uc.sut, t->uc.sat);
        w->redraw = 1;
    }
    int bitti = !k_calisiyor(no);
    for (int tur = 0; tur < 12 && (n = k_uc_oku(no, b, sizeof b)) > 0; tur++) {
        for (int i = 0; i < n; i++) uc_bayt(&t->uc, b[i]);
        w->redraw = 1;
    }
    if (t->uc.nyanit) { k_uc_yaz(no, t->uc.yanit, t->uc.nyanit); t->uc.nyanit = 0; }
    if (bitti && n <= 0) term_bitti(t, w);
}
static void term_yapistir(Term *t, int no) {
    static u8 b[8192 * 3 + 4];
    int n = utf16to8(clip_text, clip_len, b, sizeof b - 1);
    for (int i = 0; i < n; i++) if (b[i] == '\n') b[i] = '\r';
    if (t->uc.yapistir) k_uc_yaz(no, "\x1b[200~", 6);
    k_uc_yaz(no, b, n);
    if (t->uc.yapistir) k_uc_yaz(no, "\x1b[201~", 6);
}
static void term_close(Win *w) {
    Term *t = w->st;
    if (!t) return;
    if (t->kosan) k_uc_kapat(NO_TERM + win_index(w));
    xfree(t->renk);
    xfree(t->uc.e);
    xfree(t->uc.e2);
}
#endif
static void term_run(Term *t, Win *w) {
    CH line[TC + 80], p[80];
    term_prompt(t, p, 80);
    fmt(line, TC + 80, u"%s%s", p, t->in);
    tput(t, line);
    if (t->in[0]) {
        if (t->hn == 32) { for (int i = 1; i < 32; i++) scpy(t->hist[i - 1], t->hist[i], TC); t->hn--; }
        scpy(t->hist[t->hn++], t->in, TC);
    }
    t->hpos = t->hn;
    static CH buf[TC], raw[TC];
    scpy(buf, t->in, TC);
    scpy(raw, t->in, TC);
    CH *av[12];
    int ac = term_split(buf, av, 12);
    ed_set(&t->ed, u"");
    t->scroll = 0;
    if (!ac) return;
    CH c[32];
    scpy(c, av[0], 32);
    for (int i = 0; c[i]; i++) c[i] = fold(c[i]); /* sysınfo = sysinfo */
    CH full[256], full2[256], s[TC];
#ifdef TALA_LINUX
    for (const CH *q = raw; *q; q++) /* boru, zincir, degisken, joker: kabuk isi */
        if (*q == u'|' || *q == u'&' || *q == u';' || *q == u'`' || *q == u'$' || *q == u'<' || *q == u'*') { term_linux(t, w, raw); return; }
#endif
    if (seq(c, u"help") || seq(c, u"yardim")) {
        tput(t, u"ls [-l]   cd <klasör>   pwd   cat <dosya>   echo <metin> [> dosya]");
        tput(t, u"mkdir   touch   cp   mv   rm [-r]   df   lsusb   date   cal   uptime");
        tput(t, u"whoami   uname [-a]   sysinfo   open <dosya|uygulama>   history");
        tput(t, u"clear   screenshot   exit   reboot   shutdown");
        DIS(tput(t, u"Linux komutlarının hepsi de çalışır: bash, nano, ping, curl, top… (Ctrl+C durdurur)");)
        DIS(KDosya kd; if (k_dosya("/usr/bin/pacman", &kd)) tput(t, u"Paket kurmak için: sudo pacman -S <paket>   aramak için: pacman -Ss <ad>");)
    } else if (seq(c, u"ls")) {
        int lng = 0, ai = 1;
        int all = 0;
        while (ai < ac && av[ai][0] == u'-') {
            for (CH *q = av[ai] + 1; *q; q++) { if (*q == u'l') lng = 1; if (*q == u'a') all = 1; }
            ai++;
        }
        term_resolve(t, ai < ac ? av[ai] : t->cwd, full, 256);
        if (!fs_exists(full)) { fmt(s, TC, u"ls: %s: Böyle bir dosya ya da klasör yok", av[ai]); tput(t, s); return; }
        static Ent *e;
        if (!e) e = xalloc(sizeof(Ent) * 128);
        int n = fs_list(full, e, 128);
        if (!all) { /* noktayla baslayanlar gizli */
            int k = 0;
            for (int i = 0; i < n; i++)
                if (e[i].name[0] != u'.') e[k++] = e[i];
            n = k;
        }
        if (lng) {
            for (int i = 0; i < n; i++) {
                TIME tm = time_shift(e[i].time, cfg.tz);
                fmt(s, TC, u"%s  %8u  %02d %s %02d:%02d  %s%s", e[i].dir ? u"d" : u"-", e[i].size, tm.day,
                    MONTHS_S[(tm.month + 11) % 12], tm.hour, tm.minute, e[i].name, e[i].dir ? u"/" : u"");
                tput(t, s);
            }
        } else {
            s[0] = 0;
            for (int i = 0; i < n; i++) {
                if (slen(s) + slen(e[i].name) > 80 && s[0]) { tput(t, s); s[0] = 0; }
                scat(s, e[i].name, TC);
                scat(s, e[i].dir ? u"/  " : u"  ", TC);
            }
            if (s[0]) tput(t, s);
        }
    } else if (seq(c, u"cd")) {
        term_resolve(t, ac > 1 ? av[1] : u"~", full, 256);
        if (fs_isdir(full) || seq(full, u"\\")) scpy(t->cwd, full, 256);
        else { fmt(s, TC, u"cd: böyle bir klasör yok: %s", av[1]); tput(t, s); }
    } else if (seq(c, u"pwd")) {
        scpy(s, t->cwd, TC);
        for (CH *q = s; *q; q++) if (*q == u'\\') *q = u'/';
        tput(t, s);
    } else if (seq(c, u"cat") && ac > 1) {
        term_resolve(t, av[1], full, 256);
        u64 sz = 0;
        u8 *d = fs_isdir(full) ? NULL : fs_load(full, &sz);
        if (!d) { fmt(s, TC, u"cat: %s: Okunamadı", av[1]); tput(t, s); return; }
        static CH txt[8000];
        utf8to16(d, sz > 7999 ? 7999 : (int)sz, txt, 8000);
        xfree(d);
        tput(t, txt);
    } else if (seq(c, u"echo")) {
        CH *gt = NULL;
        for (CH *q = raw; *q; q++) if (*q == u'>') gt = q;
        CH *from = raw + 4;
        while (*from == u' ') from++;
        if (gt) {
            *gt = 0;
            CH *fn = gt + 1;
            while (*fn == u' ') fn++;
            term_resolve(t, fn, full, 256);
            static u8 b[TC * 3];
            int n = utf16to8(from, slen(from), b, sizeof b - 1);
            while (n && b[n - 1] == ' ') n--;
            b[n++] = '\n';
            if (!fs_write(full, b, n)) tput(t, u"echo: yazılamadı");
        } else tput(t, from);
    } else if (seq(c, u"mkdir") && ac > 1) {
        term_resolve(t, av[1], full, 256);
        if (fs_exists(full)) tput(t, u"mkdir: zaten var");
        else if (!fs_mkdir(full)) tput(t, u"mkdir: oluşturulamadı");
    } else if (seq(c, u"touch") && ac > 1) {
        term_resolve(t, av[1], full, 256);
        if (!fs_exists(full) && !fs_write(full, "", 0)) tput(t, u"touch: oluşturulamadı");
    } else if ((seq(c, u"rm") || seq(c, u"rmdir")) && ac > 1) {
        int rec = seq(c, u"rmdir"), ai = 1;
        while (ai < ac && av[ai][0] == u'-') { rec = 1; ai++; }
        if (ai >= ac) return;
        term_resolve(t, av[ai], full, 256);
        if (seq(full, u"\\") || sprefix(full, u"\\EFI") || sprefix(full, u"\\TALA")) tput(t, u"rm: sistem klasörü korunuyor");
        else if (!fs_exists(full)) tput(t, u"rm: böyle bir dosya yok");
        else if (fs_isdir(full) && !rec) tput(t, u"rm: bu bir klasör (rm -r kullanın)");
        else fs_delete(full);
    } else if ((seq(c, u"mv") || seq(c, u"cp")) && ac > 2) {
        term_resolve(t, av[1], full, 256);
        term_resolve(t, av[2], full2, 256);
        if (fs_isdir(full2)) {
            CH tmp[256];
            path_join(tmp, 256, full2, path_name(full));
            scpy(full2, tmp, 256);
        }
        int ok = fs_exists(full) && !fs_exists(full2) && (c[0] == u'm' ? fs_rename(full, full2) : fs_copy(full, full2));
        if (!ok) { fmt(s, TC, u"%s: başarısız (hedef var olabilir)", c); tput(t, s); }
    } else if (seq(c, u"clear")) t->n = 0;
    else if (seq(c, u"date")) {
        TIME n = now_t;
        fmt(s, TC, u"%d %s %d %s %02d:%02d:%02d +%02d00", n.day, MONTHS[n.month - 1], n.year,
            DAYS[weekday(n.year, n.month, n.day)], n.hour, n.minute, n.second, cfg.tz);
        tput(t, s);
    } else if (seq(c, u"cal")) {
        fmt(s, TC, u"      %s %d", MONTHS[now_t.month - 1], now_t.year);
        tput(t, s);
        tput(t, u"Pt Sa Ça Pe Cu Ct Pz");
        int first = weekday(now_t.year, now_t.month, 1), nd = mdays(now_t.year, now_t.month);
        s[0] = 0;
        for (int i = 0; i < first; i++) scat(s, u"   ", TC);
        for (int d = 1; d <= nd; d++) {
            CH n[8];
            fmt(n, 8, u"%2d ", d);
            scat(s, n, TC);
            if ((first + d) % 7 == 0 || d == nd) { tput(t, s); s[0] = 0; }
        }
    } else if (seq(c, u"uptime")) {
        u64 sec = (now_us() - boot_us) / 1000000;
        fmt(s, TC, u"çalışma süresi: %u dakika %u saniye, pencere: %d", sec / 60, sec % 60, nz);
        tput(t, s);
    } else if (seq(c, u"whoami")) { user_slug(s, TC); tput(t, s); }
#ifdef TALA_LINUX
    else if (seq(c, u"uname")) {
        if (ac > 1) fmt(s, TC, u"TALA-OS TALA %s %s %s", TALA_VERSION_, ST->vendor, ARCH_NAME);
        tput(t, ac > 1 ? s : u"TALA-OS");
    }
#else
    else if (seq(c, u"uname")) tput(t, ac > 1 ? u"TALA-OS TALA " TALA_VERSION_ u" UEFI " ARCH_NAME : u"TALA-OS");
#endif
    else if (seq(c, u"sysinfo") || seq(c, u"neofetch")) {
        u64 total, freeb;
        fs_space(&total, &freeb);
        tput(t, u"TALA-OS " TALA_VERSION_ u" (" ARCH_NAME u")");
        fmt(s, TC, u"Bilgisayar: %s   Kullanıcı: %s", cfg.computer, cfg.user);
        tput(t, s);
        fmt(s, TC, u"Ekran: %dx%d   Disk boş: %u MB / %u MB", W, H, freeb / 1000000, total / 1000000);
        tput(t, s);
        CH cpu[64];
        cpu_name(cpu, 64);
        fmt(s, TC, u"İşlemci: %s", cpu);
        tput(t, s);
    } else if (seq(c, u"df")) {
        u64 total, freeb;
        fs_space(&total, &freeb);
        CH a[32], b[32], u[32];
        size_text(a, 32, total);
        size_text(b, 32, total - freeb);
        size_text(u, 32, freeb);
        fmt(s, TC, u"TALA HD   toplam %s   kullanılan %s   boş %s", a, b, u);
        tput(t, s);
    } else if (seq(c, u"lsusb")) {
#ifdef TALA_LINUX
        char u8s[200];
        for (int i = 0; i < 32 && k_usb(i, u8s, 200); i++) { sfrom(s, u8s, TC); tput(t, s); }
#else
        for (int i = 0; i < 32 && usb_line(i, s, TC); i++) tput(t, s);
#endif
    } else if (seq(c, u"history")) {
        for (int i = 0; i < t->hn; i++) { fmt(s, TC, u"%4d  %s", i + 1, t->hist[i]); tput(t, s); }
    } else if (seq(c, u"open") && ac > 1) {
        for (int a = 0; a < napp; a++)
            if (uyg_listede(a) && !sicmp(APPS[a].name, av[1])) { open_app(a, NULL); return; }
        term_resolve(t, av[1], full, 256);
        if (seq(av[1], u".")) scpy(full, t->cwd, 256);
        if (fs_exists(full) || seq(full, u"\\")) open_path(full);
        else { fmt(s, TC, u"open: bulunamadı: %s", av[1]); tput(t, s); }
    } else if (seq(c, u"screenshot")) screenshot();
    else if (seq(c, u"exit")) win_close(w);
    else if (seq(c, u"reboot") || seq(c, u"yeniden")) do_command(C_RESTART);
    else if (seq(c, u"shutdown") || seq(c, u"kapat")) do_command(C_SHUTDOWN);
#ifdef TALA_LINUX
    else if (seq(c, u"gunluk")) term_linux(t, w, u"tail -n 60 ~/TALA/Onbellek/gunluk.txt");
    else term_linux(t, w, raw);
#else
    else if (seq(c, u"ping") || seq(c, u"curl") || seq(c, u"ssh")) tput(t, u"Ağ desteği yok.");
    else { fmt(s, TC, u"tsh: komut bulunamadı: %s", c); tput(t, s); }
#endif
}
static void term_open(Win *w, const CH *arg) {
    (void)arg;
    if (w->st) return;
    Term *t = w->st = xalloc(sizeof(Term));
    scpy(t->cwd, u"\\", 256);
    ed_init(&t->ed, t->in, TC, 0);
    CH s[120];
    fmt(s, 120, u"Son giriş: %d %s %02d:%02d — ttys000", now_t.day, MONTHS[now_t.month - 1], now_t.hour, now_t.minute);
    tput(t, s);
    tput(t, u"Komutlar için 'help' yazın.");
}
static void term_draw(Win *w, int wd, int h) {
    Term *t = w->st;
    CH title[96], u[32];
    user_slug(u, 32);
#ifdef TALA_LINUX
    if (t->kosan) fmt(title, 96, u"%s — %d×%d", t->uc.baslik[0] ? t->uc.baslik : t->komut, t->uc.sut, t->uc.sat);
    else
#endif
    fmt(title, 96, u"%s — tsh — %d×%d", u, (wd - 24) / 8, (h - 40) / 18);
    scpy(w->title, u"Terminal", 96);
    fill(0, 0, wd, h, cfg.dark ? RGB(0x1E1E1E) : RGB(0xFFFFFF));
    titlebar(w, title, 30);
    const Font *f = FT(F_MONO);
    int lh = 18, rows = (h - 40) / lh;
    CH pr[80];
    term_prompt(t, pr, 80);
#ifdef TALA_LINUX
    if (t->kosan) { /* gecmisin altinda canli ekran; tam ekran programlarda yalnizca o */
        u32 zemin = cfg.dark ? RGB(0x1E1E1E) : RGB(0xFFFFFF);
        int dolu = uc_dolu(&t->uc), ilk = t->uc.yedekte ? t->n : imax(t->n + dolu - rows - t->scroll, 0), y = 36;
        for (; ilk < t->n && y + lh <= h - 4; ilk++, y += lh) term_satir_ciz(t, ilk, y, wd, zemin);
        uc_ciz(&t->uc, 10, y, imax(ilk - t->n, 0), (h - 4 - y) / lh, TERM_HW, lh, win_active() == w, zemin);
        return;
    }
#endif
    int total = t->n + 1;
    int first = imax(total - rows - t->scroll, 0);
    int y = 36;
    for (int i = first; i < t->n && y + lh <= h - 4; i++, y += lh)
#ifdef TALA_LINUX
        term_satir_ciz(t, i, y, wd, cfg.dark ? RGB(0x1E1E1E) : RGB(0xFFFFFF));
#else
        text_fit(f, 10, y, wd - 20, tline(t, i), T.text);
#endif
    if (y + lh <= h - 2) {
        int x = text(f, 10, y, pr, T.text);
        ed_draw(&t->ed, x, y, wd - x - 10, lh, F_MONO, T.text, win_active() == w);
    }
}
static int term_key(Win *w, const Key *k) {
    Term *t = w->st;
#ifdef TALA_LINUX
    if (t->kosan) { /* tuslar calisan programa; ⌘ ile baslayanlar (Ctrl degil) Terminal'in */
        char b[16];
        int no = NO_TERM + win_index(w), n;
        if (k->cmd && !k->ctrl) {
            if (fold(k->raw) == u'v') term_yapistir(t, no);
            else if (fold(k->raw) == u'k') t->n = 0;
            else if (fold(k->raw) == u'n') open_app(APP_TERMINAL, NULL);
            else return 0;
        } else if ((n = uc_tus(&t->uc, k, b)) > 0) k_uc_yaz(no, b, n);
        t->scroll = 0;
        w->redraw = 1;
        return 1;
    }
#endif
    if (k->cmd && fold(k->raw) == u'k') { t->n = 0; w->redraw = 1; return 1; }
    if (k->cmd && fold(k->raw) == u'n') { open_app(APP_TERMINAL, NULL); return 1; }
    if (k->ctrl && fold(k->raw) == u'l') { t->n = 0; w->redraw = 1; return 1; }
    if (k->scan == 1 || k->scan == 2) {
        if (k->scan == 1 && t->hpos > 0) t->hpos--;
        else if (k->scan == 2 && t->hpos < t->hn) t->hpos++;
        ed_set(&t->ed, t->hpos < t->hn ? t->hist[t->hpos] : u"");
        w->redraw = 1;
        return 1;
    }
    if (k->ch == 13) { term_run(t, w); w->redraw = 1; return 1; }
    if (k->ch == 9) { /* sekme ile tamamlama */
        CH *sp = t->in + t->ed.len;
        while (sp > t->in && sp[-1] != u' ') sp--;
        CH dirpart[256], full[256];
        scpy(dirpart, sp, 256);
        CH *slash = NULL;
        for (CH *q = dirpart; *q; q++) if (*q == u'/' || *q == u'\\') slash = q;
        const CH *stem = dirpart;
        if (slash) { stem = sp + (slash - dirpart) + 1; slash[1] = 0; term_resolve(t, dirpart, full, 256); }
        else scpy(full, t->cwd, 256);
        static Ent *e;
        if (!e) e = xalloc(sizeof(Ent) * 128);
        int n = fs_list(full, e, 128);
        for (int i = 0; i < n; i++)
            if (sprefix(e[i].name, stem)) {
                int l = slen(stem);
                ed_insert(&t->ed, e[i].name + l, slen(e[i].name) - l);
                CH c = e[i].dir ? u'/' : u' ';
                ed_insert(&t->ed, &c, 1);
                break;
            }
        w->redraw = 1;
        return 1;
    }
    if (ed_key(&t->ed, k->scan, k->ch, k->raw, k->shift, k->alt, k->cmd)) { t->scroll = 0; w->redraw = 1; return 1; }
    return 0;
}
static void term_wheel(Win *w, int px, int x, int y) {
    Term *t = w->st;
    (void)x; (void)y;
#ifdef TALA_LINUX
    if (t->kosan && t->uc.yedekte) { /* tam ekran program: ok tuslari */
        int n = wheel_lines(px, 13);
        for (int i = 0; i < imin(n < 0 ? -n : n, 12); i++)
            k_uc_yaz(NO_TERM + win_index(w), t->uc.ok_uyg ? n < 0 ? "\x1bOA" : "\x1bOB" : n < 0 ? "\x1b[A" : "\x1b[B", 3);
        return;
    }
#endif
    t->scroll = iclamp(t->scroll - wheel_lines(px, 13), 0, imax(t->n - 5, 0));
    w->redraw = 1;
}
static void term_menus(Win *w, Menu *file, Menu *edit, Menu *view) {
    (void)w; (void)edit;
    menu_add(file, u"Yeni Pencere", C_NEW, u"⌘N", 0);
    DIS(menu_add(file, u"bash Başlat", C_BASH, NULL, ((Term *)w->st)->kosan ? MI_OFF : 0);)
    menu_add(view, u"Ekranı Temizle", C_CLEAR, u"⌘K", 0);
}
static int term_command(Win *w, int cmd) {
    Term *t = w->st;
    if (cmd == C_CLEAR) { t->n = 0; w->redraw = 1; return 1; }
    if (cmd == C_NEW) { open_app(APP_TERMINAL, NULL); return 1; }
    DIS(if (cmd == C_BASH && !t->kosan) { term_linux(t, w, u"bash"); w->redraw = 1; return 1; })
    DIS(if (cmd == C_PASTE && t->kosan) { term_yapistir(t, NO_TERM + win_index(w)); return 1; })
    return 0;
}

/* ---------------- Hesap Makinesi ---------------- */
typedef struct { double acc, cur; int op, typing, decimals, err; CH hist[64]; int flash; } Calc;

static void calc_apply(Calc *c) {
    if (c->op == u'+') c->acc += c->cur;
    else if (c->op == u'-') c->acc -= c->cur;
    else if (c->op == u'*') c->acc *= c->cur;
    else if (c->op == u'/') { if (c->cur == 0) c->err = 1; else c->acc /= c->cur; }
    else c->acc = c->cur;
}
static const CH *op_glyph(int op) { return op == u'+' ? u"+" : op == u'-' ? u"−" : op == u'*' ? u"×" : op == u'/' ? u"÷" : u""; }
static void calc_press(Calc *c, CH k) {
    if (k == u'c') { memset(c, 0, sizeof *c); return; }
    if (c->err) return;
    if (k >= u'0' && k <= u'9') {
        if (!c->typing) { c->cur = 0; c->typing = 1; c->decimals = 0; if (!c->op) c->hist[0] = 0; }
        double d = k - u'0';
        if (c->decimals) {
            if (c->decimals > 8) return;
            double s = 1;
            for (int i = 0; i < c->decimals; i++) s *= 10;
            c->cur += (c->cur < 0 ? -d : d) / s;
            c->decimals++;
        } else if (c->cur < 1e13 && c->cur > -1e13) c->cur = c->cur * 10 + (c->cur < 0 ? -d : d);
    } else if (k == u',' || k == u'.') {
        if (!c->typing) { c->cur = 0; c->typing = 1; }
        if (!c->decimals) c->decimals = 1;
    } else if (k == u'+' || k == u'-' || k == u'*' || k == u'/') {
        if (c->typing || !c->op) calc_apply(c);
        c->op = k;
        c->typing = 0;
        CH n[40];
        num_text(n, 40, c->acc);
        fmt(c->hist, 64, u"%s %s", n, op_glyph(k));
    } else if (k == u'=' || k == 13) {
        if (c->op) {
            CH a[40], b[40];
            num_text(a, 40, c->acc);
            num_text(b, 40, c->cur);
            fmt(c->hist, 64, u"%s %s %s", a, op_glyph(c->op), b);
            calc_apply(c);
            c->cur = c->acc;
            c->op = 0;
        }
        c->typing = 0;
    } else if (k == u'%') { c->cur /= 100; c->typing = 0; }
    else if (k == u'n') c->cur = -c->cur;
    else if (k == 8 && c->typing) {
        CH s[40];
        num_text(s, 40, c->cur);
        int n = slen(s);
        if (n) s[--n] = 0;
        double v = 0, f = 0.1;
        int neg = 0, dec = 0;
        for (int i = 0; i < n; i++) {
            if (s[i] == u'-') neg = 1;
            else if (s[i] == u',') dec = 1;
            else if (!dec) v = v * 10 + (s[i] - u'0');
            else { v += (s[i] - u'0') * f; f /= 10; }
        }
        c->cur = neg ? -v : v;
        int after = 0;
        for (int i = 0; i < n; i++) if (s[i] == u',') after = n - i;
        c->decimals = after;
    }
}
static const CH CALC_KEYS[] = u"cn%/789*456-123+h0,=";
static void calc_open(Win *w, const CH *arg) {
    (void)arg;
    if (!w->st) w->st = xalloc(sizeof(Calc));
    w->no_resize = 1;
}
static void calc_draw(Win *w, int wd, int h) {
    Calc *c = w->st;
    fill(0, 0, wd, h, RGB(0x1F1F21));
    w->titlebar = 40;
    int bw = 52, gap = 10, gx = (wd - (4 * bw + 3 * gap)) / 2, gy = h - 5 * (bw + gap) - 4;
    CH s[48];
    if (c->err) scpy(s, u"Sıfıra bölünemez", 48);
    else num_text(s, 48, c->typing || !c->op ? c->cur : c->acc);
    if (c->typing && c->decimals == 1) scat(s, u",", 48);
    const Font *big = FT(F_L44);
    int sw = textw(big, s);
    if (sw > wd - 30) text_r(FT(F_B22), wd - 18, gy - 40, s, RGB(0xFFFFFF));
    else text_r(big, wd - 18, gy - 58, s, RGB(0xFFFFFF));
    text_r(FT(F_R14), wd - 20, gy - 80, c->hist, RGB(0x8E8E93));
    static const CH *lab[] = {u"AC", u"±", u"%", u"÷", u"7", u"8", u"9", u"×", u"4", u"5", u"6", u"−",
                              u"1", u"2", u"3", u"+", u"←", u"0", u",", u"="};
    for (int i = 0; i < 20; i++) {
        int x = gx + (i % 4) * (bw + gap), y = gy + (i / 4) * (bw + gap);
        u32 col = i % 4 == 3 ? RGB(0xFF9F0A) : i < 3 ? RGB(0x5C5C60) : RGB(0x39393D);
        int on = c->op && !c->typing && i % 4 == 3 && i < 16 && CALC_KEYS[i] == c->op;
        if (on) col = RGB(0xFFFFFF);
        if (hov(x, y, bw, bw)) col = mixrgb(col, RGB(0xFFFFFF), 0.12f);
        circle(x + bw / 2.0f, y + bw / 2.0f, bw / 2.0f, col);
        u32 ink = on ? RGB(0xFF9F0A) : RGB(0xFFFFFF);
        const Font *f = FT(i % 4 == 3 ? F_B22 : F_R20);
        text_c(f, x + bw / 2, y + (bw - lineh(f)) / 2, lab[i], ink);
        hit(x, y, bw, bw, 10, i);
    }
}
static void calc_click(Win *w, int act, int arg, int x, int y, int btn, int clicks) {
    Calc *c = w->st;
    (void)x; (void)y; (void)btn; (void)clicks;
    if (act != 10) return;
    CH k = CALC_KEYS[arg];
    calc_press(c, k == u'h' ? 8 : k);
    w->redraw = 1;
}
static int calc_key(Win *w, const Key *k) {
    Calc *c = w->st;
    if (k->cmd) {
        if (fold(k->raw) == u'c') {
            num_text(clip_text, 64, c->typing || !c->op ? c->cur : c->acc);
            clip_len = slen(clip_text);
            return 1;
        }
        return 0;
    }
    CH ch = k->ch;
    if (ch == u'c' || ch == u'C') ch = u'c';
    if (k->scan == 8) ch = u'c';
    if (!ch) return 0;
    calc_press(c, ch);
    w->redraw = 1;
    return 1;
}
static void calc_menus(Win *w, Menu *file, Menu *edit, Menu *view) {
    (void)w; (void)file; (void)view;
    menu_add(edit, u"Kopyala", C_COPY, u"⌘C", 0);
}

/* ---------------- Takvim (etkinlikler genel) ---------------- */
typedef struct { u16 y; u8 m, d; CH title[48]; } Event;
#define EV_MAX 200
static Event events[EV_MAX];
static int nevents;
static const CH EVENTS_FILE[] = u"\\TALA\\EVENTS.TXT";

static void events_load(void) {
    static u8 b[20000];
    static CH t[20001];
    nevents = 0;
    int n = fs_read(EVENTS_FILE, b, sizeof b);
    if (n <= 0) return;
    int len = utf8to16(b, n, t, 20001), s = 0;
    for (int i = 0; i <= len; i++) {
        if (i < len && t[i] != u'\n') continue;
        t[i] = 0;
        CH *l = t + s;
        if (i - s > 11 && nevents < EV_MAX) {
            Event *e = &events[nevents++];
            e->y = atoi_(l);
            e->m = atoi_(l + 5);
            e->d = atoi_(l + 8);
            scpy(e->title, l + 11, 48);
        }
        s = i + 1;
    }
}
static void events_save(void) {
    static CH t[14000];
    static u8 b[40000];
    t[0] = 0;
    int k = 0;
    for (int i = 0; i < nevents && k < 13000; i++) {
        CH line[80];
        fmt(line, 80, u"%d-%02d-%02d %s\n", events[i].y, events[i].m, events[i].d, events[i].title);
        scpy(t + k, line, 14000 - k);
        k += slen(line);
    }
    fs_write(EVENTS_FILE, b, utf16to8(t, k, b, sizeof b));
}
typedef struct { int y, m, d; CH in[48]; Editor ed; int focus_in; int ctx; } Cal;

static int events_on(int y, int m, int d, int *idx, int max) {
    int n = 0;
    for (int i = 0; i < nevents && n < max; i++)
        if (events[i].y == y && events[i].m == m && events[i].d == d) idx[n++] = i;
    return n;
}
static void cal_shift(Cal *c, int d) {
    c->m += d;
    while (c->m < 1) { c->m += 12; c->y--; }
    while (c->m > 12) { c->m -= 12; c->y++; }
    c->d = imin(c->d, mdays(c->y, c->m));
}
static void cal_open(Win *w, const CH *arg) {
    (void)arg;
    if (w->st) return;
    Cal *c = w->st = xalloc(sizeof(Cal));
    c->y = now_t.year;
    c->m = now_t.month;
    c->d = now_t.day;
    c->focus_in = 1;
    ed_init(&c->ed, c->in, 48, 0);
}
static void mini_month(int x, int y, int cw, int yr, int mo, int selected) {
    for (int i = 0; i < 7; i++) text_c(FT(F_M11), x + i * cw + cw / 2, y, DAYS_1[i], T.text2);
    int first = weekday(yr, mo, 1), nd = mdays(yr, mo);
    for (int d = 1; d <= nd; d++) {
        int k = first + d - 1, cx = x + (k % 7) * cw + cw / 2, cy = y + 26 + (k / 7) * 22;
        int today = yr == now_t.year && mo == now_t.month && d == now_t.day;
        if (today) circle((float)cx, (float)cy, 10, RGB(0xFF3B30));
        else if (d == selected) circle((float)cx, (float)cy, 10, cfg.dark ? RGBA(0xFFFFFF, 40) : RGBA(0x000000, 30));
        CH n[4];
        fmt(n, 4, u"%d", d);
        text_c(FT(F_R11), cx, cy - 7, n, today ? RGB(0xFFFFFF) : T.text);
        hit(cx - 11, cy - 11, 22, 22, 12, d);
    }
}
static void cal_draw(Win *w, int wd, int h) {
    Cal *c = w->st;
    int sb = 210;
    int gx = sb, gy = 96, gw = wd - sb, gh = h - gy - 52;
    int first = weekday(c->y, c->m, 1), nd = mdays(c->y, c->m);
    int cw = gw / 7, ch = gh / 6;
    fill(sb, 0, gw, h, T.bg);
    CH s[64];
    fmt(s, 64, u"%s %d", MONTHS[c->m - 1], c->y);
    text(FT(F_B28), gx + 16, 30, s, T.text);
    button(wd - 188, 36, 30, 26, u"‹", 0, 10, 0);
    button(wd - 152, 36, 84, 26, u"Bugün", 0, 11, 0);
    button(wd - 62, 36, 30, 26, u"›", 0, 13, 0);
    for (int i = 0; i < 7; i++) text_r(FT(F_M11), gx + i * cw + cw - 8, gy - 18, DAYS_S[i], T.text2);
    int pm = c->m == 1 ? 12 : c->m - 1, py = c->m == 1 ? c->y - 1 : c->y;
    int pn = mdays(py, pm);
    for (int k = 0; k < 42; k++) {
        int d = k - first + 1;
        int x = gx + (k % 7) * cw, y = gy + (k / 7) * ch;
        fill(x, y, cw, 1, T.sep);
        if (k % 7) fill(x, y, 1, ch, T.sep);
        if (k % 7 >= 5) fill(x + 1, y + 1, cw - 1, ch - 1, T.stripe);
        int other = d < 1 || d > nd;
        int dn = d < 1 ? pn + d : d > nd ? d - nd : d;
        if (!other && d == c->d) rrect(x + 2, y + 2, cw - 3, ch - 3, 6, RGBA(T.accent & 0xFFFFFF, 34));
        CH n[4];
        fmt(n, 4, u"%d", dn);
        int today = !other && c->y == now_t.year && c->m == now_t.month && d == now_t.day;
        if (today) circle((float)(x + cw - 16), (float)(y + 16), 11.5f, RGB(0xFF3B30));
        text_r(FT(F_R13), x + cw - 10 + (today ? -1 : 0), y + 8, n, today ? RGB(0xFFFFFF) : other ? T.text3 : T.text);
        if (!other) {
            int idx[8], ne = events_on(c->y, c->m, d, idx, 8);
            for (int e = 0; e < ne && 32 + e * 18 + 16 < ch; e++) {
                int ey = y + 30 + e * 18;
                rrect(x + 4, ey, cw - 8, 16, 4, RGBA(T.accent & 0xFFFFFF, 56));
                fill(x + 7, ey + 3, 3, 10, T.accent);
                text_fit(FT(F_R11), x + 14, ey + 1, cw - 22, events[idx[e]].title, T.text);
            }
            hit(x, y, cw, ch, 12, d);
        }
    }
    /* alt: yeni etkinlik */
    int fy = h - 42;
    fill(sb, h - 52, gw, 1, T.sep);
    rrect(sb + 16, fy, gw - 32, 30, 8, T.field);
    rline(sb + 16, fy, gw - 32, 30, 8, 1, c->focus_in ? RGBA(T.accent & 0xFFFFFF, 160) : T.ctlb);
    fmt(s, 64, u"%d %s: yeni etkinlik yazıp Enter'a basın", c->d, MONTHS[c->m - 1]);
    hit(sb + 16, fy, gw - 32, 30, 14, 0);
    if (!c->in[0]) text(FT(F_R13), sb + 28, fy + 7, s, T.text3);
    ed_draw(&c->ed, sb + 28, fy + 7, gw - 56, 18, F_R13, T.text, c->focus_in && win_active() == w);
    /* kenar cubugu */
    sidebar_bg(sb, h);
    mini_month(14, 64, 26, c->y, c->m, c->d);
    int y = 64 + 26 + 6 * 22 + 20;
    text(FT(F_M11), 18, y, u"Yaklaşan", T.text3);
    y += 22;
    int shown = 0;
    for (int off = 0; off < 60 && shown < 6 && y < h - 40; off++) {
        TIME t = now_t;
        t.hour = 12;
        TIME d = time_shift(t, off * 24);
        int idx[6], ne = events_on(d.year, d.month, d.day, idx, 6);
        for (int e = 0; e < ne && shown < 6 && y < h - 40; e++, shown++) {
            fill(18, y + 2, 3, 28, T.accent);
            text_fit(FT(F_M13), 28, y, sb - 40, events[idx[e]].title, T.text);
            fmt(s, 64, u"%d %s", d.day, MONTHS[d.month - 1]);
            text(FT(F_R11), 28, y + 17, s, T.text2);
            y += 40;
        }
    }
    if (!shown) text(FT(F_R13), 18, y, u"Etkinlik yok", T.text3);
}
static int cal_ctx_day;
static void cal_click(Win *w, int act, int arg, int x, int y, int btn, int clicks) {
    Cal *c = w->st;
    (void)clicks;
    if (act == 10) cal_shift(c, -1);
    else if (act == 13) cal_shift(c, 1);
    else if (act == 11) { c->y = now_t.year; c->m = now_t.month; c->d = now_t.day; }
    else if (act == 12) {
        c->d = arg;
        c->focus_in = 1;
        if (btn == 2) {
            int idx[8], ne = events_on(c->y, c->m, arg, idx, 8);
            cal_ctx_day = arg;
            if (ne) {
                Menu m;
                memset(&m, 0, sizeof m);
                menu_add(&m, u"Günün Etkinliklerini Sil", C_DELETE_NOW, NULL, 0);
                win_menu(w, x, y, &m);
            }
        }
    } else if (act == 14) c->focus_in = 1;
    w->redraw = 1;
}
static int cal_command(Win *w, int cmd) {
    Cal *c = w->st;
    if (cmd != C_DELETE_NOW) return 0;
    for (int i = nevents - 1; i >= 0; i--)
        if (events[i].y == c->y && events[i].m == c->m && events[i].d == cal_ctx_day) {
            for (int k = i; k < nevents - 1; k++) events[k] = events[k + 1];
            nevents--;
        }
    events_save();
    w->redraw = 1;
    return 1;
}
static int cal_key(Win *w, const Key *k) {
    Cal *c = w->st;
    if (k->cmd) {
        if (k->scan == 4) { cal_shift(c, -1); w->redraw = 1; return 1; }
        if (k->scan == 3) { cal_shift(c, 1); w->redraw = 1; return 1; }
        if (fold(k->raw) == u't') { c->y = now_t.year; c->m = now_t.month; c->d = now_t.day; w->redraw = 1; return 1; }
    }
    if (k->ch == 13 && c->in[0]) {
        if (nevents < EV_MAX) {
            Event *e = &events[nevents++];
            e->y = c->y; e->m = c->m; e->d = c->d;
            scpy(e->title, c->in, 48);
            events_save();
        }
        ed_set(&c->ed, u"");
        w->redraw = 1;
        return 1;
    }
    if ((k->scan == 1 || k->scan == 2) || ((k->scan == 3 || k->scan == 4) && !c->in[0])) {
        int d = k->scan == 1 ? -7 : k->scan == 2 ? 7 : k->scan == 4 ? -1 : 1;
        c->d += d;
        if (c->d < 1) { cal_shift(c, -1); c->d = mdays(c->y, c->m) + c->d; }
        else if (c->d > mdays(c->y, c->m)) { int over_ = c->d - mdays(c->y, c->m); cal_shift(c, 1); c->d = over_; }
        w->redraw = 1;
        return 1;
    }
    if (ed_key(&c->ed, k->scan, k->ch, k->raw, k->shift, k->alt, k->cmd)) { w->redraw = 1; return 1; }
    return 0;
}

/* ---------------- Animsaticilar (genel liste) ---------------- */
typedef struct { u8 done; i8 hour; u8 minute, told; CH title[64]; } Rem;
#define REM_MAX 60
static Rem rems[REM_MAX];
static int nrems;
static const CH REM_FILE[] = u"\\TALA\\REMINDERS.TXT";

static void rem_save(void) {
    static CH t[6000];
    static u8 b[18000];
    int k = 0;
    for (int i = 0; i < nrems && k < 5800; i++) {
        CH line[96];
        fmt(line, 96, u"%d|%02d:%02d|%s\n", rems[i].done, rems[i].hour < 0 ? 99 : rems[i].hour, rems[i].minute, rems[i].title);
        scpy(t + k, line, 6000 - k);
        k += slen(line);
    }
    fs_write(REM_FILE, b, utf16to8(t, k, b, sizeof b));
}
static void rem_load(void) {
    static u8 b[12000];
    static CH t[12001];
    nrems = 0;
    int n = fs_read(REM_FILE, b, sizeof b);
    if (n <= 0) return;
    int len = utf8to16(b, n, t, 12001), s = 0;
    for (int i = 0; i <= len; i++) {
        if (i < len && t[i] != u'\n') continue;
        t[i] = 0;
        CH *l = t + s;
        if (i - s >= 8 && nrems < REM_MAX) {
            Rem *r = &rems[nrems++];
            r->done = l[0] == u'1';
            int hh = atoi_(l + 2);
            r->hour = hh > 23 ? -1 : hh;
            r->minute = atoi_(l + 5);
            r->told = 0;
            scpy(r->title, l + 8, 64);
        }
        s = i + 1;
    }
}
/* "Su ic 18:30" -> saat ayristir */
static void rem_add(const CH *s) {
    if (!s[0] || nrems >= REM_MAX) return;
    Rem *r = &rems[nrems++];
    memset(r, 0, sizeof *r);
    r->hour = -1;
    scpy(r->title, s, 64);
    int n = slen(r->title);
    if (n >= 4) {
        int i = n - 1;
        while (i >= 0 && r->title[i] != u' ') i--;
        CH *tm = r->title + i + 1;
        CH *colon = tm;
        while (*colon && *colon != u':') colon++;
        if (*colon == u':' && tm[0] >= u'0' && tm[0] <= u'9' && colon[1] >= u'0' && colon[1] <= u'9') {
            int h = atoi_(tm), m = atoi_(colon + 1);
            if (h < 24 && m < 60) {
                r->hour = h;
                r->minute = m;
                r->title[i < 0 ? 0 : i] = 0;
                if (!r->title[0]) scpy(r->title, u"Anımsatıcı", 64);
            }
        }
    }
    rem_save();
}
static void rem_check(void) {
    for (int i = 0; i < nrems; i++) {
        Rem *r = &rems[i];
        if (r->done || r->told || r->hour < 0 || r->hour != now_t.hour || r->minute != now_t.minute) continue;
        r->told = 1;
        notify(IC_REMINDERS, u"Anımsatıcılar", r->title);
    }
}
typedef struct { CH in[64]; Editor ed; int scroll; } RemSt;
static void rem_open(Win *w, const CH *arg) {
    (void)arg;
    if (w->st) return;
    RemSt *s = w->st = xalloc(sizeof(RemSt));
    ed_init(&s->ed, s->in, 64, 0);
}
static void rem_draw(Win *w, int wd, int h) {
    RemSt *s = w->st;
    w->titlebar = 52;
    fill(0, 0, wd, h, T.bg);
    int left = 0;
    for (int i = 0; i < nrems; i++) left += !rems[i].done;
    text(FT(F_B28), 24, 44, u"Anımsatıcılar", RGB(cfg.dark ? 0x0A84FF : 0x007AFF));
    CH n[16];
    fmt(n, 16, u"%d", left);
    text_r(FT(F_B28), wd - 24, 44, n, RGB(cfg.dark ? 0x0A84FF : 0x007AFF));
    Rect old = clip_push(rect_(0, 92, wd, h - 150));
    int y = 96 - s->scroll;
    for (int i = 0; i < nrems; i++) {
        Rem *r = &rems[i];
        if (y > 80 && y < h - 70) {
            checkbox_round(34, y + 20, r->done, T.accent);
            hit(20, y + 6, 30, 30, 10, i);
            text_fit(FT(F_R14), 58, y + (r->hour >= 0 ? 6 : 12), wd - 110, r->title, r->done ? T.text3 : T.text);
            if (r->hour >= 0) {
                fmt(n, 16, u"%02d:%02d", r->hour, r->minute);
                text(FT(F_R11), 58, y + 26, n, r->done ? T.text3 : T.text2);
            }
            if (hov(0, y, wd, 42)) {
                sym("xmark", 13, wd - 30, y + 20, T.text3);
                hit(wd - 42, y + 8, 26, 26, 11, i);
            }
            fill(58, y + 42, wd - 76, 1, T.sep);
        }
        y += 43;
    }
    clip_pop(old);
    if (!nrems) text_c(FT(F_R14), wd / 2, 180, u"Anımsatıcı yok", T.text3);
    int fy = h - 48;
    fill(0, h - 58, wd, 1, T.sep);
    sym("plus", 18, 30, fy + 16, T.accent);
    if (!s->in[0]) text(FT(F_R14), 58, fy + 8, u"Yeni anımsatıcı (ör. Su iç 18:30)", T.text3);
    ed_draw(&s->ed, 58, fy + 8, wd - 80, 18, F_R14, T.text, win_active() == w);
}
static void rem_click(Win *w, int act, int arg, int x, int y, int btn, int clicks) {
    (void)x; (void)y; (void)btn; (void)clicks;
    if (act == 10 && arg < nrems) { rems[arg].done = !rems[arg].done; rem_save(); }
    else if (act == 11 && arg < nrems) {
        for (int k = arg; k < nrems - 1; k++) rems[k] = rems[k + 1];
        nrems--;
        rem_save();
    }
    redraw_app(APP_REMINDERS);
    (void)w;
}
static int rem_key(Win *w, const Key *k) {
    RemSt *s = w->st;
    if (k->ch == 13 && s->in[0]) {
        rem_add(s->in);
        ed_set(&s->ed, u"");
        redraw_app(APP_REMINDERS);
        return 1;
    }
    if (ed_key(&s->ed, k->scan, k->ch, k->raw, k->shift, k->alt, k->cmd)) { w->redraw = 1; return 1; }
    return 0;
}
static void rem_wheel(Win *w, int px, int x, int y) {
    RemSt *s = w->st;
    (void)x; (void)y;
    s->scroll = iclamp(s->scroll + px, 0, imax(nrems * 43 - w->f.h + 180, 0));
    w->redraw = 1;
}

/* ---------------- Saat (kronometre ve zamanlayici genel) ---------------- */
static struct { int running; u64 start, acc; u64 lap[20]; int nlap; } sw;
static struct { int running; u64 end, total; int minutes; } tmr = {0, 0, 0, 5};

static u64 sw_elapsed(void) { return sw.acc + (sw.running ? now_us() - sw.start : 0); }
static void timer_check(void) {
    if (tmr.running && now_us() >= tmr.end) {
        tmr.running = 0;
        notify(IC_CLOCK, u"Zamanlayıcı", u"Süre doldu.");
        alert(IC_CLOCK, u"Süre doldu", u"Zamanlayıcı bitti.", u"Tamam", NULL, NULL, NULL);
        redraw_app(APP_CLOCK);
    }
}
typedef struct { int tab; u64 last; } ClockSt;
static void clock_open(Win *w, const CH *arg) {
    if (!w->st) w->st = xalloc(sizeof(ClockSt));
    ClockSt *c = w->st;
    if (arg) c->tab = atoi_(arg);
    w->no_resize = 1;
}
/* n. haftanin pazari (n<0: ayin son pazari) */
static int nth_sunday(int y, int m, int n) {
    int first = weekday(y, m, 1);
    int d = 1 + (6 - first + 7) % 7;
    if (n < 0) { while (d + 7 <= mdays(y, m)) d += 7; return d; }
    return d + (n - 1) * 7;
}
static int dst_on(int rule, TIME u) { /* 1: AB, 2: ABD, 3: Avustralya */
    int md = u.month * 100 + u.day;
    if (rule == 1) return md >= 300 + nth_sunday(u.year, 3, -1) && md < 1000 + nth_sunday(u.year, 10, -1);
    if (rule == 2) return md >= 300 + nth_sunday(u.year, 3, 2) && md < 1100 + nth_sunday(u.year, 11, 1);
    if (rule == 3) return md >= 1000 + nth_sunday(u.year, 10, 1) || md < 400 + nth_sunday(u.year, 4, 1);
    return 0;
}
static void analog_clock(float cx, float cy, float r, int h, int m, float s, int night) {
    circle(cx, cy + 2, r + 1, RGBA(0x000000, 40));
    circle(cx, cy, r, night ? RGB(0x1C1C1E) : RGB(0xFFFFFF));
    ring(cx, cy, r, 1.2f, RGBA(night ? 0xFFFFFF : 0x000000, 40));
    u32 ink = night ? RGB(0xF2F2F4) : RGB(0x1D1D1F);
    for (int i = 0; i < 60; i++) {
        float a = i * 0.10471976f;
        float r0 = i % 5 ? r - 5 : r - 9;
        line(cx + fsin_(a) * r0, cy - fcos_(a) * r0, cx + fsin_(a) * (r - 3), cy - fcos_(a) * (r - 3), i % 5 ? 0.8f : 1.8f,
             i % 5 ? RGBA(night ? 0xFFFFFF : 0x000000, 90) : ink);
    }
    float ah = ((h % 12) + m / 60.0f) * 0.5235988f, am = (m + s / 60.0f) * 0.10471976f, as = s * 0.10471976f;
    line(cx, cy, cx + fsin_(ah) * r * 0.52f, cy - fcos_(ah) * r * 0.52f, 4.5f, ink);
    line(cx, cy, cx + fsin_(am) * r * 0.76f, cy - fcos_(am) * r * 0.76f, 3.0f, ink);
    line(cx - fsin_(as) * r * 0.16f, cy + fcos_(as) * r * 0.16f, cx + fsin_(as) * r * 0.82f, cy - fcos_(as) * r * 0.82f, 1.4f, RGB(0xFF9500));
    circle(cx, cy, 4, RGB(0xFF9500));
    circle(cx, cy, 1.6f, night ? RGB(0x1C1C1E) : RGB(0xFFFFFF));
}
static void sw_text(CH *d, u64 us) {
    u64 cs = us / 10000;
    fmt(d, 32, u"%02u:%02u,%02u", cs / 6000, cs / 100 % 60, cs % 100);
}
static void clock_draw(Win *w, int wd, int h) {
    ClockSt *c = w->st;
    titlebar(w, u"", 52);
    static const CH *tabs[] = {u"Dünya Saati", u"Kronometre", u"Zamanlayıcı"};
    segmented((wd - 390) / 2, 12, 390, 28, tabs, 3, c->tab, 1, 10);
    if (c->tab == 0) {
        static const struct { const CH *city; int off, rule; } Z[] = {
            {u"İstanbul", 3, 0}, {u"Londra", 0, 1}, {u"New York", -5, 2}, {u"Tokyo", 9, 0}, {u"Sidney", 10, 3}};
        TIME u = utc_now();
        float sub = (now_us() % 1000000) / 1000000.0f;
        int cw = (wd - 40) / 5;
        for (int i = 0; i < 5; i++) {
            int off = Z[i].off + dst_on(Z[i].rule, u);
            TIME t = time_shift(u, off);
            float cx = 20 + cw * i + cw / 2.0f, cy = 150;
            analog_clock(cx, cy, imin(cw / 2 - 8, 62), t.hour, t.minute, t.second + sub, t.hour < 6 || t.hour >= 19);
            text_c(FT(F_S14), (int)cx, 228, Z[i].city, T.text);
            CH s[40];
            int diff = off - cfg.tz;
            const CH *day = t.day == now_t.day ? u"Bugün" : (t.day == time_shift(now_t, 24).day ? u"Yarın" : u"Dün");
            fmt(s, 40, u"%s, %s%d sa", day, diff < 0 ? u"−" : u"+", iabs(diff));
            text_c(FT(F_R11), (int)cx, 248, s, T.text2);
            clock_text(s, 40, t, 0);
            text_c(FT(F_B22), (int)cx, 268, s, T.text);
        }
    } else if (c->tab == 1) {
        CH s[32];
        sw_text(s, sw_elapsed());
        text_c(FT(F_L44), wd / 2, 80, s, T.text);
        button(wd / 2 - 130, 148, 120, 32, sw.running ? u"Tur" : u"Sıfırla", 0, 11, 0);
        button(wd / 2 + 10, 148, 120, 32, sw.running ? u"Durdur" : u"Başlat", 1, 12, 0);
        int y = 200;
        for (int i = sw.nlap - 1; i >= 0 && y < h - 24; i--, y += 28) {
            CH a[32], l[32];
            sw_text(a, sw.lap[i] - (i ? sw.lap[i - 1] : 0));
            fmt(l, 32, u"Tur %d", i + 1);
            fill(wd / 2 - 160, y + 22, 320, 1, T.sep);
            text(FT(F_R14), wd / 2 - 150, y + 2, l, T.text2);
            text_r(FT(F_R14), wd / 2 + 150, y + 2, a, T.text);
        }
    } else {
        float cx = wd / 2.0f, cy = 180, R = 96;
        u64 left = tmr.running ? (tmr.end > now_us() ? tmr.end - now_us() : 0) : (u64)tmr.minutes * 60000000ULL;
        float frac = tmr.running && tmr.total ? (float)left / tmr.total : 1;
        ring(cx, cy, R, 8, cfg.dark ? RGB(0x3A3A3C) : RGB(0xE5E5EA));
        int steps = (int)(frac * 180);
        for (int i = 0; i < steps; i++) {
            float a = i * 0.0349066f;
            circle(cx + fsin_(a) * (R - 4), cy - fcos_(a) * (R - 4), 4, RGB(0xFF9500));
        }
        CH s[32];
        u64 sec = (left + 999999) / 1000000;
        fmt(s, 32, u"%02u:%02u", sec / 60, sec % 60);
        text_c(FT(F_L44), (int)cx, (int)cy - 28, s, T.text);
        static const int pre[] = {1, 3, 5, 10, 25};
        for (int i = 0; i < 5; i++) {
            CH p[16];
            fmt(p, 16, u"%d dk", pre[i]);
            button(wd / 2 - 215 + i * 88, 300, 78, 28, p, !tmr.running && tmr.minutes == pre[i], 13, pre[i]);
        }
        if (tmr.running) button(wd / 2 - 60, 344, 120, 32, u"İptal", 0, 15, 0);
        else {
            button(wd / 2 - 130, 344, 50, 32, u"−", 0, 14, -1);
            button(wd / 2 - 60, 344, 120, 32, u"Başlat", 1, 15, 0);
            button(wd / 2 + 80, 344, 50, 32, u"+", 0, 14, 1);
        }
    }
}
static void clock_click(Win *w, int act, int arg, int x, int y, int btn, int clicks) {
    ClockSt *c = w->st;
    (void)x; (void)y; (void)btn; (void)clicks;
    if (act == 10) c->tab = arg;
    else if (act == 11) {
        if (sw.running) { if (sw.nlap < 20) sw.lap[sw.nlap++] = sw_elapsed(); }
        else { sw.acc = 0; sw.nlap = 0; }
    } else if (act == 12) {
        if (sw.running) sw.acc = sw_elapsed();
        else sw.start = now_us();
        sw.running = !sw.running;
    } else if (act == 13 && !tmr.running) tmr.minutes = arg;
    else if (act == 14) tmr.minutes = iclamp(tmr.minutes + arg, 1, 180);
    else if (act == 15) {
        if (tmr.running) tmr.running = 0;
        else {
            tmr.total = (u64)tmr.minutes * 60000000ULL;
            tmr.end = now_us() + tmr.total;
            tmr.running = 1;
        }
    }
    w->redraw = 1;
}
static void clock_tick(Win *w, u64 t) {
    ClockSt *c = w->st;
    u64 every = c->tab == 1 && sw.running ? 30000 : c->tab == 2 && tmr.running ? 200000 : c->tab == 0 ? 100000 : 1000000;
    if ((i64)(t - c->last) >= (i64)every) { c->last = t; w->redraw = 1; }
}
static int clock_key(Win *w, const Key *k) {
    ClockSt *c = w->st;
    if (k->ch == 32) {
        clock_click(w, c->tab == 2 ? 15 : 12, 0, 0, 0, 1, 1);
        return 1;
    }
    if (k->scan == 3 || k->scan == 4) { c->tab = (c->tab + (k->scan == 3 ? 1 : 2)) % 3; w->redraw = 1; return 1; }
    return 0;
}

/* ---------------- Freeform ---------------- */
#define CVW 1000
#define CVH 580
typedef struct { u32 *cv; int color, size, lx, ly, saved; } Paint;
static const u32 PAINT_COLORS[] = {0x1D1D1F, 0xFF3B30, 0xFF9500, 0xFFCC00, 0x34C759, 0x007AFF, 0xAF52DE, 0xFFFFFF};

static void paint_clear(Paint *p) { for (int i = 0; i < CVW * CVH; i++) p->cv[i] = 0xFFFFFFFF; }
static void paint_open(Win *w, const CH *arg) {
    (void)arg;
    if (w->st) return;
    Paint *p = w->st = xalloc(sizeof(Paint));
    p->cv = xalloc((u64)CVW * CVH * 4);
    paint_clear(p);
    p->size = 1;
    w->no_resize = 1;
}
static void paint_close(Win *w) { xfree(((Paint *)w->st)->cv); }
static void paint_draw(Win *w, int wd, int h) {
    Paint *p = w->st;
    titlebar(w, u"", 52);
    fill(0, 52, wd, h - 52, T.bg2);
    blit(0, 52, p->cv, CVW, CVH, 255);
    hit(0, 52, CVW, CVH, 10, 0);
    for (int i = 0; i < 8; i++) {
        int cx = 110 + i * 30;
        circle((float)cx, 26, 10.5f, RGB(PAINT_COLORS[i]));
        ring((float)cx, 26, 10.5f, 1, RGBA(0x000000, 60));
        if (i == p->color) ring((float)cx, 26, 14, 2, T.accent);
        hit(cx - 14, 12, 28, 28, 11, i);
    }
    static const float sz[] = {2, 5, 11};
    for (int i = 0; i < 3; i++) {
        int x = 376 + i * 34;
        if (i == p->size) rrect(x, 12, 30, 28, 7, T.hover);
        circle(x + 15.0f, 26, sz[i] / 2 + 1.5f, T.text);
        hit(x, 12, 30, 28, 12, i);
    }
    tool_btn(490, 12, "eraser", 13, 0, 1, p->color == 7);
    button(wd - 190, 13, 80, 26, u"Temizle", 0, 14, 0);
    button(wd - 100, 13, 84, 26, u"Kaydet", 0, 15, 0);
}
static void paint_stroke(Win *w, int x, int y, int start) {
    Paint *p = w->st;
    y -= 52;
    static const float sz[] = {2.5f, 6, 14};
    float wd = sz[p->size] * (p->color == 7 ? 3 : 1);
    if (start) { p->lx = x; p->ly = y; }
    Surf s = surf(p->cv, CVW, CVH);
    Surf *old = G;
    G = &s;
    line(p->lx + 0.5f, p->ly + 0.5f, x + 0.5f, y + 0.5f, wd, RGB(PAINT_COLORS[p->color]));
    G = old;
    p->lx = x;
    p->ly = y;
    w->redraw = 1;
}
static void paint_save(Win *w) {
    Paint *p = w->st;
    u64 rowb = (CVW * 3 + 3) & ~3, size = 54 + rowb * CVH;
    u8 *b = xalloc(size);
    if (!b) return;
    b[0] = 'B'; b[1] = 'M';
    u32 v[13] = {(u32)size, 0, 54, 40, CVW, CVH, 0x00180001, 0, (u32)(rowb * CVH), 2835, 2835, 0, 0};
    memcpy(b + 2, v, 52);
    for (int y = 0; y < CVH; y++) {
        u8 *d = b + 54 + rowb * (CVH - 1 - y);
        const u32 *s = p->cv + y * CVW;
        for (int x = 0; x < CVW; x++) { d[3 * x] = s[x]; d[3 * x + 1] = s[x] >> 8; d[3 * x + 2] = s[x] >> 16; }
    }
    CH path[200], name[96];
    fmt(name, 96, u"Freeform %d-%02d-%02d %02d.%02d.%02d.bmp", now_t.year, now_t.month, now_t.day, now_t.hour, now_t.minute, now_t.second);
    path_join(path, 200, u"\\Resimler", name);
    notify(IC_FREEFORM, u"Freeform", fs_write(path, b, size) ? u"Çizim Resimler klasörüne kaydedildi." : u"Çizim kaydedilemedi.");
    xfree(b);
    redraw_app(APP_PHOTOS);
    redraw_app(APP_FINDER);
}
static void paint_click(Win *w, int act, int arg, int x, int y, int btn, int clicks) {
    Paint *p = w->st;
    (void)btn; (void)clicks;
    if (act == 10) paint_stroke(w, x, y, 1);
    else if (act == 11) p->color = arg;
    else if (act == 12) p->size = arg;
    else if (act == 13) p->color = 7;
    else if (act == 14) paint_clear(p);
    else if (act == 15) paint_save(w);
    w->redraw = 1;
}
static void paint_drag(Win *w, int act, int arg, int x, int y, int phase) {
    (void)arg;
    if (act == 10 && phase == 1) paint_stroke(w, x, y, 0);
}
static int paint_key(Win *w, const Key *k) {
    if (k->cmd && fold(k->raw) == u's') { paint_save(w); return 1; }
    return 0;
}
static void paint_menus(Win *w, Menu *file, Menu *edit, Menu *view) {
    (void)w; (void)edit; (void)view;
    menu_add(file, u"Kaydet", C_SAVE, u"⌘S", 0);
    menu_add(file, u"Tuvali Temizle", C_CLEAR, NULL, 0);
}
static int paint_command(Win *w, int cmd) {
    if (cmd == C_SAVE) { paint_save(w); return 1; }
    if (cmd == C_CLEAR) { paint_clear(w->st); w->redraw = 1; return 1; }
    return 0;
}

/* ---------------- Etkinlik Monitoru ---------------- */
static float cpu_hist[60];
static u32 frame_us, frames_per_sec;
static u64 mem_total_mb;

/* ekran tamponlari en buyuk moda gore ayrilir */
static u64 screen_buffers(void) {
    u64 px = (u64)W * H;
    for (int m = 0; m < nvmodes; m++)
        if ((u64)vmodes[m].w * vmodes[m].h > px) px = (u64)vmodes[m].w * vmodes[m].h;
    return px * 4 * 9; /* arka tampon, duvar kagidi/bulanik katmanlar, ekran kopyasi */
}
static void activity_open(Win *w, const CH *arg) {
    (void)arg;
    if (!w->st) w->st = xalloc(8);
}
static void activity_draw(Win *w, int wd, int h) {
    titlebar(w, u"Görev Yöneticisi", 52);
    int colc = wd - 260, colm = wd - 120;
    text(FT(F_M11), 24, 62, u"Süreç Adı", T.text2);
    text_r(FT(F_M11), colc + 60, 62, u"Çizim (ms)", T.text2);
    text_r(FT(F_M11), colm + 100, 62, u"Bellek", T.text2);
    fill(0, 80, wd, 1, T.sep);
    int y = 84;
    CH s[64], sz[32];
    for (int z = nz - 1; z >= -2 && y < h - 190; z--) {
        const CH *name;
        u32 us;
        u64 bytes;
        int ic;
        if (z >= 0) {
            Win *o = &wins[zo[z]];
            if (!o->used) continue;
            name = o->title; us = o->draw_us; bytes = (u64)o->cap * 4; ic = APPS[o->app].icon;
        } else if (z == -1) { name = u"WindowServer"; us = frame_us; bytes = screen_buffers(); ic = IC_EXEC; }
        else { name = u"aygıt yazılımı (EDK II)"; us = 0; bytes = 0; ic = IC_EXEC; }
        if (((y - 84) / 26) & 1) rrect(10, y, wd - 20, 26, 6, T.stripe);
        icon(ic, 20, y + 4, 18, 255);
        text_fit(FT(F_R13), 46, y + 5, colc - 80, name, T.text);
        fmt(s, 64, u"%u,%u", (u64)us / 1000, (u64)us / 100 % 10);
        text_r(FT(F_R13), colc + 60, y + 5, s, T.text);
        size_text(sz, 32, bytes);
        text_r(FT(F_R13), colm + 100, y + 5, bytes ? sz : u"--", T.text);
        y += 26;
    }
    int gy = h - 170;
    fill(0, gy - 10, wd, 1, T.sep);
    text(FT(F_S13), 24, gy, u"İşlemci Yükü", T.text);
    int gx = 24, gw = wd - 260, gh = 120;
    rrect(gx, gy + 24, gw, gh, 8, cfg.dark ? RGB(0x151517) : RGB(0xF5F5F7));
    for (int i = 0; i < 60; i++) {
        float v = fclamp(cpu_hist[i], 0, 1);
        int x = gx + 4 + i * (gw - 8) / 60, bh = (int)(v * (gh - 8));
        fill(x, gy + 24 + gh - 4 - bh, imax((gw - 8) / 60 - 2, 1), bh, RGB(0x34C759));
    }
    int sx = wd - 210;
    fmt(s, 64, u"Yük: %d%%", (int)(cpu_hist[59] * 100));
    text(FT(F_R13), sx, gy + 30, s, T.text);
    /* kare/sn yalnizca ekran degisince artar; kare suresi asil hizi gosterir */
    fmt(s, 64, u"Kare/sn: %u · %u,%u ms", (u64)frames_per_sec, (u64)(frame_us / 1000), (u64)(frame_us % 1000 / 100));
    text(FT(F_R13), sx, gy + 54, s, T.text);
    fmt(s, 64, u"Bellek: %u MB", mem_total_mb);
    text(FT(F_R13), sx, gy + 78, s, T.text);
    u64 up = (now_us() - boot_us) / 1000000;
    fmt(s, 64, u"Açık kalma: %u dk %u sn", up / 60, up % 60);
    text(FT(F_R13), sx, gy + 102, s, T.text);
}

/* ---------------- Yapiskan Notlar ---------------- */
#define STICKY_CAP 1500
static const CH STICKY_DIR[] = u"\\TALA\\Yapışkanlar";
typedef struct { int id, color; CH buf[STICKY_CAP]; Editor ed; u32 saved; u64 edited; } Sticky;
static const u32 STICKY_COL[] = {0xFEF49C, 0xADF4FF, 0xB2FFA1, 0xFFC7C7, 0xB6CAFF, 0xEEEEEE};

static void sticky_path(int id, CH *p) {
    CH n[24];
    fmt(n, 24, u"%d.txt", id);
    path_join(p, 200, STICKY_DIR, n);
}
static void sticky_save(Sticky *s) {
    static u8 b[STICKY_CAP * 3 + 4];
    CH p[200];
    sticky_path(s->id, p);
    b[0] = '0' + s->color;
    b[1] = '\n';
    int n = utf16to8(s->buf, s->ed.len, b + 2, sizeof b - 2);
    fs_write(p, b, n + 2);
    s->saved = s->ed.changes;
}
static int sticky_free_id(void) {
    for (int id = 1; id < 100; id++) {
        CH p[200];
        sticky_path(id, p);
        if (fs_exists(p)) continue;
        int used = 0;
        for (int i = 0; i < MAXWIN; i++)
            if (wins[i].used && wins[i].app == APP_STICKIES && wins[i].st && ((Sticky *)wins[i].st)->id == id) used = 1;
        if (!used) return id;
    }
    return 99;
}
/* arg: "id" mevcut notu acar, NULL yeni not */
static void sticky_open(Win *w, const CH *arg) {
    if (w->st) return;
    Sticky *s = w->st = xalloc(sizeof(Sticky));
    if (arg) {
        s->id = atoi_(arg);
        CH p[200];
        sticky_path(s->id, p);
        static u8 b[STICKY_CAP * 3];
        int n = fs_read(p, b, sizeof b);
        if (n >= 2) { s->color = (b[0] - '0') % 6; utf8to16(b + 2, n - 2, s->buf, STICKY_CAP); }
    } else {
        s->id = sticky_free_id();
        s->color = (s->id - 1) % 6;
    }
    ed_init(&s->ed, s->buf, STICKY_CAP, 1);
    s->saved = s->ed.changes;
    w->no_resize = 1;
    w->radius = 6;
    w->f.x = iclamp(W - 320 - (s->id % 4) * 280, 20, W - 280);
    w->f.y = iclamp(MENU_H + 40 + (s->id % 3) * 270, MENU_H + 10, H - 340);
}
static void sticky_close(Win *w) {
    Sticky *s = w->st;
    CH p[200];
    sticky_path(s->id, p);
    if (s->ed.len) sticky_save(s);
    else if (fs_exists(p)) fs_delete(p);
}
static void sticky_draw(Win *w, int wd, int h) {
    Sticky *s = w->st;
    u32 c = RGB(STICKY_COL[s->color]);
    w->titlebar = 28;
    fill(0, 0, wd, h, c);
    fill(0, 0, wd, 28, mixrgb(c, RGB(0x000000), 0.07f));
    for (int i = 0; i < 6; i++) {
        int cx = wd - 16 - (5 - i) * 16;
        circle((float)cx, 14, 6, RGB(STICKY_COL[i]));
        ring((float)cx, 14, 6, 1, RGBA(0x000000, i == s->color ? 140 : 50));
        hit(cx - 8, 6, 16, 16, 10, i);
    }
    hit(0, 30, wd, h - 30, 11, 0);
    ed_draw(&s->ed, 12, 36, wd - 24, h - 46, F_R14, RGB(0x1D1D1F), win_active() == w);
    scpy(w->title, u"Yapışkan Not", 96);
}
static void sticky_click(Win *w, int act, int arg, int x, int y, int btn, int clicks) {
    Sticky *s = w->st;
    (void)btn; (void)clicks;
    if (act == 10) { s->color = arg; sticky_save(s); }
    else if (act == 11) s->ed.cur = s->ed.anc = ed_index_at(&s->ed, x, y);
    w->redraw = 1;
}
static int sticky_key(Win *w, const Key *k) {
    Sticky *s = w->st;
    if (k->cmd && fold(k->raw) == u'n') { open_app(APP_STICKIES, NULL); return 1; }
    if (ed_key(&s->ed, k->scan, k->ch, k->raw, k->shift, k->alt, k->cmd)) { s->edited = now_us(); w->redraw = 1; return 1; }
    return 0;
}
static void sticky_tick(Win *w, u64 t) {
    Sticky *s = w->st;
    if (s->ed.changes != s->saved && (i64)(t - s->edited) > 900000) sticky_save(s);
}
static void sticky_menus(Win *w, Menu *file, Menu *edit, Menu *view) {
    (void)w; (void)edit; (void)view;
    menu_add(file, u"Yeni Not", C_NEW, u"⌘N", 0);
}
static int sticky_command(Win *w, int cmd) {
    (void)w;
    if (cmd == C_NEW) { open_app(APP_STICKIES, NULL); return 1; }
    return 0;
}
/* Dock'tan acilinca kayitli notlarin hepsi gelir */
static void stickies_launch(void) {
    static Ent *e;
    if (!e) e = xalloc(sizeof(Ent) * 16);
    int n = fs_list(STICKY_DIR, e, 16), opened = 0;
    for (int i = 0; i < n && opened < 8; i++) {
        if (e[i].dir) continue;
        CH id[16];
        scpy(id, e[i].name, 16);
        open_app(APP_STICKIES, id);
        opened++;
    }
    if (!opened) open_app(APP_STICKIES, NULL);
}
