/* Finder, Metin Duzenleyici, Notlar, Onizleme, Fotograflar */

static void sidebar_bg(int width, int h) {
    setfill(0, 0, width, h, T.sidebar);
    fill(width, 0, 1, h, T.sep);
}
static void sidebar_header(int y, const CH *label) { text(FT(F_M11), 18, y, label, T.text3); }
static void sidebar_row(int y, int width, const char *s, const CH *label, int selected, int act, int arg) {
    if (selected) rrect(10, y, width - 20, 28, 6, cfg.dark ? RGBA(0xFFFFFF, 30) : RGBA(0x000000, 20));
    else if (hov(10, y, width - 20, 28)) rrect(10, y, width - 20, 28, 6, T.hover);
    sym(s, 13, 28, y + 14, T.accent);
    text_fit(FT(F_R13), 44, y + 14 - lineh(FT(F_R13)) / 2, width - 56, label, T.text);
    hit(10, y, width - 20, 28, act, arg);
}
/* pencere icindeki noktayi ekrana cevirip menu ac */
static void win_menu(Win *w, int x, int y, Menu *m) { popup_menu(w->f.x + x, w->f.y + y, m, 0); }

/* ---------------- cop sepeti ---------------- */
static const CH TRASH_INFO[] = u"\\TALA\\TRASHINFO.TXT";

static int trash_item(const CH *path) {
    CH dst[260], stem[96], ext[16];
    scpy(stem, path_name(path), 96);
    ext[0] = 0;
    if (!fs_isdir(path)) {
        int n = slen(stem);
        for (int i = n - 1; i > 0; i--)
            if (stem[i] == u'.') { scpy(ext, stem + i, 16); stem[i] = 0; break; }
    }
    fs_unique(TRASH_DIR, stem, ext, dst, 260);
    if (!fs_rename(path, dst)) return 0;
    static u8 b[16000];
    int n = fs_read(TRASH_INFO, b, 15000);
    if (n < 0) n = 0;
    CH line[600];
    fmt(line, 600, u"%s|%s\n", path_name(dst), path);
    n += utf16to8(line, slen(line), b + n, 16000 - n);
    fs_write(TRASH_INFO, b, n);
    return 1;
}
static void trash_restore(const CH *name) {
    static u8 b[16000];
    static CH t[16001];
    int n = fs_read(TRASH_INFO, b, 16000);
    CH from[260], to[260];
    path_join(from, 260, TRASH_DIR, name);
    path_join(to, 260, DESKTOP_DIR, name);
    if (n > 0) {
        int len = utf8to16(b, n, t, 16001), s = 0;
        for (int i = 0; i <= len; i++) {
            if (i < len && t[i] != u'\n') continue;
            t[i] = 0;
            CH *bar = t + s;
            while (*bar && *bar != u'|') bar++;
            if (*bar) {
                *bar = 0;
                if (seq(t + s, name)) scpy(to, bar + 1, 260);
                *bar = u'|';
            }
            s = i + 1;
        }
    }
    CH parent[260];
    path_parent(to, parent, 260);
    if (!fs_exists(parent) || fs_exists(to)) path_join(to, 260, DESKTOP_DIR, name);
    fs_rename(from, to);
}
static void trash_empty(void) {
    static Ent *e;
    if (!e) e = xalloc(sizeof(Ent) * 128);
    int n = fs_list(TRASH_DIR, e, 128);
    for (int i = 0; i < n; i++) {
        CH p[260];
        path_join(p, 260, TRASH_DIR, e[i].name);
        fs_delete(p);
    }
    fs_write(TRASH_INFO, "", 0);
}
static void empty_trash_cb(int b, const CH *t) {
    (void)t;
    if (b != 1) return;
    trash_empty();
    redraw_app(APP_FINDER);
}
static void empty_trash_ask(void) {
    alert(IC_TRASHFULL, u"Çöp Sepetindeki öğeler kalıcı olarak silinsin mi?", u"Bu işlemi geri alamazsınız.",
          u"Çöp Sepetini Boşalt", u"Vazgeç", NULL, empty_trash_cb);
}

/* ---------------- Finder ---------------- */
typedef struct {
    CH path[256];
    int apps;                 /* sanal Uygulamalar klasoru */
    Ent *ent;
    int n, sel, view, scroll, maxscroll;
    u32 gen;
    CH hist[20][256];
    int hp, hn;
} Finder;

static const struct { const char *s; const CH *label; const CH *path; } PLACES[] = {
    {"apps", u"Uygulamalar", u":apps"}, {"desktop", u"Masaüstü", u"\\Masaüstü"}, {"doc", u"Belgeler", u"\\Belgeler"},
    {"download", u"İndirilenler", u"\\İndirilenler"}, {"photo", u"Resimler", u"\\Resimler"},
    {"drive", u"TALA HD", u"\\"}, {"trash", u"Çöp Sepeti", u"\\TALA\\TRASH"}};

static int finder_is_trash(const Finder *f) { return !f->apps && seq(f->path, TRASH_DIR); }
static const CH *folder_title(const CH *path) {
    if (seq(path, u"\\")) return u"TALA HD";
    if (seq(path, TRASH_DIR)) return u"Çöp Sepeti";
    return path_name(path);
}
static void finder_load(Finder *f) {
    if (f->apps) {
        f->n = 0;
        for (int a = 0; a < napp; a++) {
            if (!uyg_listede(a) || a == APP_FINDER) continue;
            Ent *e = &f->ent[f->n++];
            scpy(e->name, APPS[a].name, 96);
            e->dir = 0;
            e->size = a;
        }
    } else f->n = fs_list(f->path, f->ent, 256);
    f->gen = fs_gen;
    if (f->sel >= f->n) f->sel = f->n - 1;
}
static void finder_go(Win *w, const CH *path, int push) {
    Finder *f = w->st;
    if (push && f->hn) {
        if (f->hp >= 19) { for (int i = 1; i < 20; i++) scpy(f->hist[i - 1], f->hist[i], 256); f->hp--; }
        f->hp++;
        f->hn = f->hp + 1;
    } else if (!f->hn) { f->hp = 0; f->hn = 1; }
    if (push || !f->hist[f->hp][0]) scpy(f->hist[f->hp], path, 256);
    f->apps = seq(path, u":apps");
    scpy(f->path, f->apps ? u"" : path, 256);
    f->sel = -1;
    f->scroll = 0;
    finder_load(f);
    scpy(w->title, f->apps ? u"Uygulamalar" : folder_title(f->path), 96);
    w->redraw = 1;
}
static void finder_open(Win *w, const CH *arg) {
    if (!w->st) {
        Finder *f = xalloc(sizeof(Finder));
        f->ent = xalloc(sizeof(Ent) * 256);
        w->st = f;
        finder_go(w, arg ? arg : u"\\Masaüstü", 1);
    } else if (arg) finder_go(w, arg, 1);
}
static void finder_close(Win *w) {
    Finder *f = w->st;
    xfree(f->ent);
}
static void date_short(CH *d, int cap, TIME t) {
    TIME l = time_shift(t, cfg.tz);
    fmt(d, cap, u"%d %s %d %02d:%02d", l.day, MONTHS_S[(l.month + 11) % 12], l.year, l.hour, l.minute);
}
static void finder_draw(Win *wn, int w, int h) {
    Finder *f = wn->st;
    if (f->gen != fs_gen) finder_load(f);
    int sb = 200;
    int top = 52, bot = h - 28;
    /* icerik */
    int cx0 = sb + 1, cw = w - cx0;
    Rect old = clip_push(rect_(cx0, top, cw, bot - top));
    hit(cx0, top, cw, bot - top, 21, 0);
    if (!f->view) {
        int cell = 112, cols = imax((cw - 16) / cell, 1);
        int rows = (f->n + cols - 1) / cols;
        f->maxscroll = imax(rows * 112 + 20 - (bot - top), 0);
        f->scroll = iclamp(f->scroll, 0, f->maxscroll);
        for (int i = 0; i < f->n; i++) {
            int x = cx0 + 8 + (i % cols) * cell, y = top + 10 + (i / cols) * 112 - f->scroll;
            if (y > bot || y + 112 < top) continue;
            int ic = f->apps ? APPS[f->ent[i].size].icon : file_icon(f->ent[i].name, f->ent[i].dir);
            if (i == f->sel) rrect(x + 20, y, 72, 70, 8, cfg.dark ? RGBA(0xFFFFFF, 26) : RGBA(0x000000, 18));
            icon(ic, x + 24, y + 3, 64, 255);
            label2(x + 56, y + 73, 100, f->ent[i].name, i == f->sel ? RGB(0xFFFFFF) : T.text, 0, i == f->sel ? T.accent : 0);
            int hy = imax(y, top);
            hit(x + 4, hy, cell - 8, imin(y + 108, bot) - hy, 20, i);
        }
    } else {
        int rh = 24;
        f->maxscroll = imax(f->n * rh + 30 - (bot - top), 0);
        f->scroll = iclamp(f->scroll, 0, f->maxscroll);
        int colm = cx0 + cw - 300, cols_ = cx0 + cw - 110;
        for (int i = 0; i < f->n; i++) {
            int y = top + 28 + i * rh - f->scroll;
            if (y > bot || y + rh < top + 24) continue;
            if (i == f->sel) rrect(cx0 + 8, y, cw - 16, rh, 5, T.accent);
            else if (i & 1) rrect(cx0 + 8, y, cw - 16, rh, 5, T.stripe);
            u32 c = i == f->sel ? RGB(0xFFFFFF) : T.text, c2 = i == f->sel ? RGBA(0xFFFFFF, 220) : T.text2;
            int ic = f->apps ? APPS[f->ent[i].size].icon : file_icon(f->ent[i].name, f->ent[i].dir);
            icon(ic, cx0 + 18, y + 3, 18, 255);
            text_fit(FT(F_R13), cx0 + 44, y + 4, colm - cx0 - 56, f->ent[i].name, c);
            CH s[64];
            if (f->apps) scpy(s, u"--", 64);
            else date_short(s, 64, f->ent[i].time);
            text(FT(F_R13), colm, y + 4, s, c2);
            if (f->apps) scpy(s, u"Uygulama", 64);
            else if (f->ent[i].dir) scpy(s, u"--", 64);
            else size_text(s, 64, f->ent[i].size);
            text(FT(F_R13), cols_, y + 4, s, c2);
            int hy = imax(y, top + 24);
            hit(cx0 + 8, hy, cw - 16, imin(y + rh, bot) - hy, 20, i);
        }
        fill(cx0, top, cw, 26, T.bg);
        fill(cx0, top + 26, cw, 1, T.sep);
        text(FT(F_M11), cx0 + 44, top + 7, u"Ad", T.text2);
        text(FT(F_M11), colm, top + 7, u"Değiştirilme Tarihi", T.text2);
        text(FT(F_M11), cols_, top + 7, u"Boyut", T.text2);
    }
    if (!f->n) text_c(FT(F_R13), cx0 + cw / 2, top + (bot - top) / 2 - 8, finder_is_trash(f) ? u"Çöp Sepeti boş" : u"Bu klasör boş", T.text3);
    clip_pop(old);
    /* kaydirma cubugu */
    if (f->maxscroll > 0) {
        int th = imax((bot - top) * (bot - top) / (bot - top + f->maxscroll), 30);
        int ty = top + (bot - top - th) * f->scroll / f->maxscroll;
        rrect(w - 9, ty + 2, 6, th - 4, 3, RGBA(T.text & 0xFFFFFF, 80));
    }
    /* arac cubugu */
    fill(cx0, 0, cw, top, T.toolbar);
    fill(cx0, top - 1, cw, 1, T.sep);
    tool_btn(sb + 12, 12, "left", 11, 0, f->hp > 0, 0);
    tool_btn(sb + 46, 12, "right", 12, 0, f->hp + 1 < f->hn, 0);
    text_fit(FT(F_S15), sb + 90, 26 - lineh(FT(F_S15)) / 2, cw - 250, wn->title, T.text);
    tool_btn(w - 84, 12, "grid", 13, 0, 1, !f->view);
    tool_btn(w - 48, 12, "list", 13, 1, 1, f->view);
    if (finder_is_trash(f) && f->n) button(w - 180, 13, 80, 26, u"Boşalt", 0, 14, 0);
    /* kenar cubugu */
    sidebar_bg(sb, h);
    sidebar_header(60, u"Favoriler");
    for (int i = 0; i < 7; i++) {
        int y = i < 5 ? 80 + i * 30 : 80 + 5 * 30 + 30 + (i - 5) * 30;
        int sel = seq(PLACES[i].path, u":apps") ? f->apps : (!f->apps && seq(PLACES[i].path, f->path));
        sidebar_row(y, sb, PLACES[i].s, PLACES[i].label, sel, 10, i);
    }
    sidebar_header(80 + 5 * 30 + 10, u"Konumlar");
    /* durum cubugu */
    fill(cx0, bot, cw, h - bot, T.toolbar);
    fill(cx0, bot, cw, 1, T.sep);
    u64 total, freeb;
    fs_space(&total, &freeb);
    CH st[64], fs_[32];
    size_text(fs_, 32, freeb);
    fmt(st, 64, u"%d öğe, %s boş", f->n, fs_);
    text_c(FT(F_R11), cx0 + cw / 2, bot + 8, st, T.text2);
}
/* secili ogenin yolu; Uygulamalar gorunumunde yalnizca AppImage'larin dosyasi vardir */
static void finder_full(const Finder *f, int i, CH *out, int cap) {
    out[0] = 0;
    if (!f->apps) { path_join(out, cap, f->path, f->ent[i].name); return; }
    DIS(if (f->ent[i].size >= APP_COUNT) uyg_yolu((int)f->ent[i].size, out, cap);)
}
static void finder_open_item(Win *w, int i) {
    Finder *f = w->st;
    if (i < 0 || i >= f->n) return;
    if (f->apps) { open_app((int)f->ent[i].size, NULL); return; }
    CH full[256];
    finder_full(f, i, full, 256);
    if (finder_is_trash(f)) {
        alert(IC_TRASHFULL, f->ent[i].name, u"Çöp Sepeti'ndeki bir öğeyi açmak için önce geri koyun.", u"Tamam", NULL, NULL, NULL);
        return;
    }
    if (f->ent[i].dir) finder_go(w, full, 1);
    else open_path(full);
}
static CH pending_path[260];
static void rename_cb(int b, const CH *name) {
    if (b != 1 || !name[0]) return;
    CH clean[96], parent[260], dst[260];
    scpy(clean, name, 96);
    fs_clean_name(clean);
    path_parent(pending_path, parent, 260);
    path_join(dst, 260, parent, clean);
    if (seq(dst, pending_path)) return;
    if (fs_exists(dst) || !fs_rename(pending_path, dst))
        alert(IC_CAUTION, u"Yeniden adlandırılamadı", u"Bu adda bir öğe zaten olabilir.", u"Tamam", NULL, NULL, NULL);
    redraw_app(APP_FINDER);
}
static void rename_ask(const CH *path) {
    scpy(pending_path, path, 260);
    alert(file_icon(path_name(path), fs_isdir(path)), u"Yeniden Adlandır", u"Yeni adı yazın.", u"Adlandır", u"Vazgeç", path_name(path), rename_cb);
}
static void info_show(const CH *path) {
    u64 sz = 0;
    int dir = 0;
    TIME t;
    memset(&t, 0, sizeof t);
    fs_stat(path, &sz, &dir, &t);
    CH msg[400], s[40], d[64], parent[260];
    path_parent(path, parent, 260);
    size_text(s, 40, sz);
    date_short(d, 64, t);
    fmt(msg, 400, u"Tür: %s\nBoyut: %s\nKonum: %s\nDeğiştirilme: %s",
        dir ? u"Klasör" : u"Belge", dir ? u"--" : s, folder_title(parent), d);
    alert(file_icon(path_name(path), dir), path_name(path), msg, u"Tamam", NULL, NULL, NULL);
}
static void new_folder_in(const CH *dir) {
    CH p[260];
    fs_unique(dir, u"Yeni Klasör", u"", p, 260);
    fs_mkdir(p);
}
static int finder_command(Win *w, int cmd) {
    Finder *f = w->st;
    CH full[260];
    if (f->sel >= 0 && f->sel < f->n) finder_full(f, f->sel, full, 260);
    else full[0] = 0;
    switch (cmd) {
    case C_NEW: open_app(APP_FINDER, NULL); return 1;
    case C_OPEN_ITEM: finder_open_item(w, f->sel); return 1;
    case C_NEWFOLDER:
        if (!f->apps && !finder_is_trash(f)) { new_folder_in(f->path); finder_load(f); }
        break;
    case C_RENAME: if (full[0] && !f->apps) rename_ask(full); break;
    case C_TRASH: if (full[0] && !finder_is_trash(f)) { trash_item(full); finder_load(f); f->sel = -1; } break;
    case C_INFO: if (full[0]) info_show(full); else if (!f->apps) info_show(f->path); break;
    case C_RESTORE_ITEM: if (full[0]) { trash_restore(f->ent[f->sel].name); finder_load(f); f->sel = -1; } break;
    case C_DELETE_NOW: if (full[0]) { fs_delete(full); finder_load(f); f->sel = -1; } break;
    case C_EMPTY_TRASH: empty_trash_ask(); return 1;
    case C_VIEW_ICONS: f->view = 0; break;
    case C_VIEW_LIST: f->view = 1; break;
    case C_DUP:
        if (full[0] && !f->apps) {
            CH dst[260], stem[96], ext[16];
            scpy(stem, f->ent[f->sel].name, 96);
            ext[0] = 0;
            for (int i = slen(stem) - 1; i > 0 && !f->ent[f->sel].dir; i--)
                if (stem[i] == u'.') { scpy(ext, stem + i, 16); stem[i] = 0; break; }
            scat(stem, u" kopyası", 96);
            fs_unique(f->path, stem, ext, dst, 260);
            fs_copy(full, dst);
            finder_load(f);
        }
        break;
    default: return 0;
    }
    w->redraw = 1;
    return 1;
}
static void finder_context(Win *w, int x, int y) {
    Finder *f = w->st;
    Menu m;
    memset(&m, 0, sizeof m);
    if (f->sel >= 0 && f->apps) {
        menu_add(&m, u"Aç", C_OPEN_ITEM, NULL, 0);
        if (f->ent[f->sel].size >= APP_COUNT) { /* AppImage: kaldirmak icin dosyasi cope atilir */
            menu_sep(&m);
            menu_add(&m, u"Çöp Sepetine Taşı", C_TRASH, u"⌘⌫", 0);
            menu_add(&m, u"Bilgi Ver", C_INFO, u"⌘I", 0);
        }
    }
    else if (f->sel >= 0 && finder_is_trash(f)) {
        menu_add(&m, u"Geri Koy", C_RESTORE_ITEM, NULL, 0);
        menu_add(&m, u"Hemen Sil", C_DELETE_NOW, NULL, 0);
        menu_sep(&m);
        menu_add(&m, u"Bilgi Ver", C_INFO, u"⌘I", 0);
    } else if (f->sel >= 0) {
        menu_add(&m, u"Aç", C_OPEN_ITEM, u"⌘O", 0);
        menu_sep(&m);
        menu_add(&m, u"Çöp Sepetine Taşı", C_TRASH, u"⌘⌫", 0);
        menu_sep(&m);
        menu_add(&m, u"Bilgi Ver", C_INFO, u"⌘I", 0);
        menu_add(&m, u"Yeniden Adlandır", C_RENAME, NULL, 0);
        menu_add(&m, u"Çoğalt", C_DUP, u"⌘D", 0);
    } else if (finder_is_trash(f)) menu_add(&m, u"Çöp Sepetini Boşalt", C_EMPTY_TRASH, NULL, f->n ? 0 : MI_OFF);
    else {
        menu_add(&m, u"Yeni Klasör", C_NEWFOLDER, u"⇧⌘N", f->apps ? MI_OFF : 0);
        menu_add(&m, u"Bilgi Ver", C_INFO, NULL, f->apps ? MI_OFF : 0);
        menu_sep(&m);
        menu_add(&m, u"Simge Olarak", C_VIEW_ICONS, NULL, f->view ? 0 : MI_CHECK);
        menu_add(&m, u"Liste Olarak", C_VIEW_LIST, NULL, f->view ? MI_CHECK : 0);
    }
    win_menu(w, x, y, &m);
}
static void finder_click(Win *w, int act, int arg, int x, int y, int btn, int clicks) {
    Finder *f = w->st;
    if (act == 10) finder_go(w, PLACES[arg].path, 1);
    else if (act == 11 && f->hp > 0) { f->hp--; finder_go(w, f->hist[f->hp], 0); }
    else if (act == 12 && f->hp + 1 < f->hn) { f->hp++; finder_go(w, f->hist[f->hp], 0); }
    else if (act == 13) f->view = arg;
    else if (act == 14) empty_trash_ask();
    else if (act == 20) {
        f->sel = arg;
        if (btn == 2) finder_context(w, x, y);
        else if (clicks == 2) finder_open_item(w, arg);
    } else if (act == 21) {
        f->sel = -1;
        if (btn == 2) finder_context(w, x, y);
    }
    w->redraw = 1;
}
static void finder_wheel(Win *w, int px, int x, int y) {
    Finder *f = w->st;
    (void)x; (void)y;
    f->scroll = iclamp(f->scroll + px, 0, f->maxscroll);
    w->redraw = 1;
}
static int finder_key(Win *w, const Key *k) {
    Finder *f = w->st;
    if (k->cmd) {
        CH r = fold(k->raw);
        if (r == u'n') return finder_command(w, k->shift ? C_NEWFOLDER : C_NEW);
        if (r == u'o' || k->scan == 2) return finder_command(w, C_OPEN_ITEM);
        if (r == u'i') return finder_command(w, C_INFO);
        if (r == u'd') return finder_command(w, C_DUP);
        if (k->ch == 8 || k->scan == 8) return finder_command(w, finder_is_trash(f) ? C_DELETE_NOW : C_TRASH);
        if (k->scan == 1) {
            if (!f->apps && !seq(f->path, u"\\")) { CH p[256]; path_parent(f->path, p, 256); finder_go(w, p, 1); }
            return 1;
        }
        return 0;
    }
    if (k->ch == 13) return finder_command(w, f->apps ? C_OPEN_ITEM : C_RENAME);
    if (k->scan >= 1 && k->scan <= 4 && f->n) {
        int cols = f->view ? 1 : imax((w->f.w - 201 - 16) / 112, 1);
        int d = k->scan == 4 ? -1 : k->scan == 3 ? 1 : k->scan == 1 ? -cols : cols;
        f->sel = f->sel < 0 ? 0 : iclamp(f->sel + d, 0, f->n - 1);
        w->redraw = 1;
        return 1;
    }
    return 0;
}
static void finder_menus(Win *w, Menu *file, Menu *edit, Menu *view) {
    Finder *f = w->st;
    (void)edit;
    int no = f->sel < 0 ? MI_OFF : 0;
    menu_add(file, u"Yeni Finder Penceresi", C_NEW, u"⌘N", 0);
    menu_add(file, u"Yeni Klasör", C_NEWFOLDER, u"⇧⌘N", f->apps ? MI_OFF : 0);
    menu_add(file, u"Aç", C_OPEN_ITEM, u"⌘O", no);
    menu_sep(file);
    menu_add(file, u"Bilgi Ver", C_INFO, u"⌘I", 0);
    menu_add(file, u"Yeniden Adlandır", C_RENAME, NULL, no);
    menu_add(file, u"Çoğalt", C_DUP, u"⌘D", no);
    menu_add(file, u"Çöp Sepetine Taşı", C_TRASH, u"⌘⌫", no);
    menu_add(file, u"Çöp Sepetini Boşalt", C_EMPTY_TRASH, NULL, trash_count ? 0 : MI_OFF);
    menu_add(view, u"Simge Olarak", C_VIEW_ICONS, NULL, f->view ? 0 : MI_CHECK);
    menu_add(view, u"Liste Olarak", C_VIEW_LIST, NULL, f->view ? MI_CHECK : 0);
}

/* ---------------- Metin Duzenleyici ---------------- */
#define TE_CAP 32000
typedef struct {
    CH path[256];
    CH *buf;
    Editor ed;
    u32 saved;
} TextDoc;

static void textedit_load(Win *w, const CH *path) {
    TextDoc *d = w->st;
    scpy(d->path, path, 256);
    u64 sz = 0;
    u8 *p = fs_load(path, &sz);
    if (p) utf8to16(p, (int)(sz > TE_CAP * 2 ? TE_CAP * 2 : sz), d->buf, TE_CAP);
    else d->buf[0] = 0;
    xfree(p);
    ed_init(&d->ed, d->buf, TE_CAP, 1);
    d->ed.cur = d->ed.anc = 0;
    d->saved = d->ed.changes;
    scpy(w->title, path_name(path), 96);
}
static void textedit_open(Win *w, const CH *arg) {
    if (!w->st) {
        TextDoc *d = xalloc(sizeof(TextDoc));
        d->buf = xalloc(TE_CAP * 2);
        w->st = d;
        ed_init(&d->ed, d->buf, TE_CAP, 1);
        scpy(w->title, u"Adsız", 96);
    }
    if (arg) textedit_load(w, arg);
}
static void textedit_close(Win *w) {
    TextDoc *d = w->st;
    if (d->path[0] && d->ed.changes != d->saved) {
        static u8 b[TE_CAP * 3];
        fs_write(d->path, b, utf16to8(d->buf, d->ed.len, b, sizeof b));
    }
    xfree(d->buf);
}
static TextDoc *te_pending;
static void textedit_write(TextDoc *d) {
    static u8 b[TE_CAP * 3];
    if (fs_write(d->path, b, utf16to8(d->buf, d->ed.len, b, sizeof b))) d->saved = d->ed.changes;
    else alert(IC_CAUTION, u"Belge kaydedilemedi", u"Disk salt okunur veya dolu olabilir.", u"Tamam", NULL, NULL, NULL);
}
static void textedit_saveas_cb(int b, const CH *name) {
    if (b != 1 || !name[0]) return;
    for (int i = 0; i < MAXWIN; i++) {
        Win *w = &wins[i];
        if (!w->used || w->st != te_pending) continue;
        CH clean[96], fn[104];
        scpy(clean, name, 96);
        fs_clean_name(clean);
        fmt(fn, 104, u"%s%s", clean, ext_of(clean)[0] ? u"" : u".txt");
        path_join(te_pending->path, 256, u"\\Belgeler", fn);
        scpy(w->title, fn, 96);
        textedit_write(te_pending);
        w->redraw = 1;
    }
}
static void textedit_save(Win *w) {
    TextDoc *d = w->st;
    if (!d->path[0]) {
        te_pending = d;
        alert(IC_TEXTEDIT, u"Farklı Kaydet", u"Belge, Belgeler klasörüne kaydedilir.", u"Kaydet", u"Vazgeç", u"Adsız", textedit_saveas_cb);
        return;
    }
    textedit_write(d);
    w->redraw = 1;
}
static void textedit_draw(Win *w, int wd, int h) {
    TextDoc *d = w->st;
    titlebar(w, u"", 52);
    CH t[140];
    fmt(t, 140, u"%s%s", w->title, d->ed.changes != d->saved ? u" — Düzenlendi" : u"");
    text_cfit(FT(F_S13), wd / 2, 18, wd - 320, t, win_active() == w ? T.text : T.text3);
    button(wd - 180, 13, 74, 26, u"Aç", 0, 10, 0);
    button(wd - 96, 13, 80, 26, u"Kaydet", 0, 11, 0);
    hit(0, 52, wd, h - 52, 12, 0);
    ed_draw(&d->ed, 26, 68, wd - 52, h - 84, F_R14, T.text, win_active() == w);
}
static void textedit_click(Win *w, int act, int arg, int x, int y, int btn, int clicks) {
    TextDoc *d = w->st;
    (void)arg;
    if (act == 10) open_app(APP_FINDER, u"\\Belgeler");
    else if (act == 11) textedit_save(w);
    else if (act == 12) {
        int i = ed_index_at(&d->ed, x, y);
        d->ed.cur = d->ed.anc = i;
        if (clicks == 2) {
            int a = i, b = i;
            while (a > 0 && is_word(d->buf[a - 1])) a--;
            while (b < d->ed.len && is_word(d->buf[b])) b++;
            d->ed.anc = a; d->ed.cur = b;
        }
        if (btn == 2) {
            Menu m;
            memset(&m, 0, sizeof m);
            menu_add(&m, u"Kes", C_CUT, u"⌘X", 0);
            menu_add(&m, u"Kopyala", C_COPY, u"⌘C", 0);
            menu_add(&m, u"Yapıştır", C_PASTE, u"⌘V", clip_len ? 0 : MI_OFF);
            menu_add(&m, u"Tümünü Seç", C_SELALL, u"⌘A", 0);
            win_menu(w, x, y, &m);
        }
        w->redraw = 1;
    }
}
static void textedit_drag(Win *w, int act, int arg, int x, int y, int phase) {
    TextDoc *d = w->st;
    (void)arg;
    if (act != 12 || phase != 1) return;
    d->ed.cur = ed_index_at(&d->ed, x, y);
    d->ed.follow = 1;
    w->redraw = 1;
}
static int textedit_key(Win *w, const Key *k) {
    TextDoc *d = w->st;
    if (k->cmd) {
        CH r = fold(k->raw);
        if (r == u's') { textedit_save(w); return 1; }
        if (r == u'n') { open_app(APP_TEXTEDIT, NULL); return 1; }
        if (r == u'o') { open_app(APP_FINDER, u"\\Belgeler"); return 1; }
    }
    if (ed_key(&d->ed, k->scan, k->ch, k->raw, k->shift, k->alt, k->cmd)) { w->redraw = 1; return 1; }
    return 0;
}
static void textedit_wheel(Win *w, int px, int x, int y) {
    TextDoc *d = w->st;
    (void)x; (void)y;
    d->ed.scroll = iclamp(d->ed.scroll + wheel_lines(px, 20), 0, imax(d->ed.nlines - 3, 0));
    w->redraw = 1;
}
static int textedit_command(Win *w, int cmd) {
    if (cmd == C_SAVE) { textedit_save(w); return 1; }
    if (cmd == C_NEW) { open_app(APP_TEXTEDIT, NULL); return 1; }
    if (cmd == C_OPEN) { open_app(APP_FINDER, u"\\Belgeler"); return 1; }
    return 0;
}
static void textedit_menus(Win *w, Menu *file, Menu *edit, Menu *view) {
    (void)w; (void)edit; (void)view;
    menu_add(file, u"Yeni", C_NEW, u"⌘N", 0);
    menu_add(file, u"Aç…", C_OPEN, u"⌘O", 0);
    menu_add(file, u"Kaydet", C_SAVE, u"⌘S", 0);
}

/* ---------------- Notlar ---------------- */
#define NOTE_CAP 8000
#define NOTE_MAX 60
static const CH NOTES_DIR[] = u"\\TALA\\Notlar";
typedef struct {
    CH file[NOTE_MAX][96];
    CH title[NOTE_MAX][64];
    CH snip[NOTE_MAX][64];
    TIME when[NOTE_MAX];
    int n, sel, scroll;
    CH buf[NOTE_CAP];
    Editor ed;
    u32 saved;
    u64 edited_at;
    CH q[64];
    Editor search;
    int focus_search;
} Notes;

static void note_summary(Notes *s, int i, const CH *text) {
    const CH *p = text;
    while (*p == u'\n' || *p == u' ') p++;
    int k = 0;
    while (*p && *p != u'\n' && k < 63) s->title[i][k++] = *p++;
    s->title[i][k] = 0;
    if (!k) scpy(s->title[i], u"Yeni Not", 64);
    while (*p == u'\n' || *p == u' ') p++;
    k = 0;
    while (*p && *p != u'\n' && k < 63) s->snip[i][k++] = *p++;
    s->snip[i][k] = 0;
}
static void notes_list(Notes *s) {
    static Ent *e;
    if (!e) e = xalloc(sizeof(Ent) * NOTE_MAX);
    int n = fs_list(NOTES_DIR, e, NOTE_MAX);
    s->n = 0;
    static u8 b[2000];
    static CH t[2001];
    for (int i = 0; i < n; i++) {
        if (e[i].dir) continue;
        int k = s->n++;
        scpy(s->file[k], e[i].name, 96);
        s->when[k] = e[i].time;
        CH p[260];
        path_join(p, 260, NOTES_DIR, e[i].name);
        int len = fs_read(p, b, sizeof b);
        utf8to16(b, len > 0 ? len : 0, t, 2001);
        note_summary(s, k, t);
    }
    /* yeni olan ustte (dosya adi zaman damgali) */
    for (int i = 0; i < s->n / 2; i++) {
        int j = s->n - 1 - i;
        static CH tf[96], tt[64], ts[64];
        TIME tw = s->when[i];
        scpy(tf, s->file[i], 96); scpy(tt, s->title[i], 64); scpy(ts, s->snip[i], 64);
        scpy(s->file[i], s->file[j], 96); scpy(s->title[i], s->title[j], 64); scpy(s->snip[i], s->snip[j], 64);
        s->when[i] = s->when[j];
        scpy(s->file[j], tf, 96); scpy(s->title[j], tt, 64); scpy(s->snip[j], ts, 64);
        s->when[j] = tw;
    }
}
static void notes_save(Notes *s) {
    if (s->sel < 0 || s->ed.changes == s->saved) return;
    static u8 b[NOTE_CAP * 3];
    CH p[260];
    path_join(p, 260, NOTES_DIR, s->file[s->sel]);
    fs_write(p, b, utf16to8(s->buf, s->ed.len, b, sizeof b));
    s->saved = s->ed.changes;
    note_summary(s, s->sel, s->buf);
    s->when[s->sel] = utc_now();
}
static void notes_select(Notes *s, int i) {
    notes_save(s);
    s->sel = i;
    s->buf[0] = 0;
    if (i >= 0) {
        static u8 b[NOTE_CAP * 3];
        CH p[260];
        path_join(p, 260, NOTES_DIR, s->file[i]);
        int len = fs_read(p, b, sizeof b);
        utf8to16(b, len > 0 ? len : 0, s->buf, NOTE_CAP);
    }
    ed_init(&s->ed, s->buf, NOTE_CAP, 1);
    s->saved = s->ed.changes;
}
static void notes_new(Notes *s) {
    notes_save(s);
    CH name[96];
    TIME t = now_t;
    fmt(name, 96, u"Not %d%02d%02d-%02d%02d%02d.txt", t.year, t.month, t.day, t.hour, t.minute, t.second);
    CH p[260];
    path_join(p, 260, NOTES_DIR, name);
    fs_write(p, "", 0);
    notes_list(s);
    s->sel = -1;
    for (int i = 0; i < s->n; i++)
        if (seq(s->file[i], name)) { notes_select(s, i); break; }
    s->focus_search = 0;
}
static void notes_open(Win *w, const CH *arg) {
    Notes *s = w->st;
    if (!s) {
        s = w->st = xalloc(sizeof(Notes));
        s->sel = -1;
        ed_init(&s->search, s->q, 64, 0);
        notes_list(s);
        if (s->n) notes_select(s, 0);
        else ed_init(&s->ed, s->buf, NOTE_CAP, 1);
    }
    if (arg)
        for (int i = 0; i < s->n; i++)
            if (seq(s->file[i], path_name(arg))) notes_select(s, i);
}
static void notes_close(Win *w) { notes_save(w->st); }
static void notes_delete(Win *w) {
    Notes *s = w->st;
    if (s->sel < 0) return;
    CH p[260];
    path_join(p, 260, NOTES_DIR, s->file[s->sel]);
    trash_item(p);
    int keep = s->sel;
    s->sel = -1;
    notes_list(s);
    notes_select(s, s->n ? iclamp(keep, 0, s->n - 1) : -1);
    w->redraw = 1;
}
static void notes_draw(Win *w, int wd, int h) {
    Notes *s = w->st;
    int sb = 260, top = 52;
    fill(sb, 0, wd - sb, h, T.bg);
    int focused = win_active() == w;
    /* duzenleyici */
    if (s->sel >= 0) {
        CH d[64];
        TIME t = time_shift(s->when[s->sel], cfg.tz);
        fmt(d, 64, u"%d %s %d %02d:%02d", t.day, MONTHS[(t.month + 11) % 12], t.year, t.hour, t.minute);
        text_c(FT(F_R11), sb + (wd - sb) / 2, top + 10, d, T.text3);
        hit(sb + 1, top, wd - sb, h - top, 12, 0);
        ed_draw(&s->ed, sb + 28, top + 36, wd - sb - 52, h - top - 48, F_R14, T.text, focused && !s->focus_search);
        if (!s->ed.len) text(FT(F_R14), sb + 32, top + 38, u"Yazmaya başlayın", T.text3);
    } else text_c(FT(F_R14), sb + (wd - sb) / 2, h / 2 - 10, u"Not yok — yeni not için ⌘N", T.text3);
    fill(sb, 0, wd - sb, top, T.bg);
    fill(sb, top - 1, wd - sb, 1, T.sep);
    tool_btn(sb + 14, 12, "trash", 10, 0, s->sel >= 0, 0);
    tool_btn(sb + 50, 12, "compose", 11, 0, 1, 0);
    int fx = wd - 196;
    rrect(fx, 13, 180, 26, 7, T.field);
    rline(fx, 13, 180, 26, 7, 1, T.ctlb);
    sym("search", 13, fx + 14, 26, T.text2);
    hit(fx, 13, 180, 26, 13, 0);
    if (s->q[0] || s->focus_search) ed_draw(&s->search, fx + 28, 18, 144, 18, F_R13, T.text, focused && s->focus_search);
    else text(FT(F_R13), fx + 28, 18, u"Ara", T.text3);
    /* liste */
    sidebar_bg(sb, h);
    text(FT(F_S14), 82, 18, u"Notlar", T.text);
    int y = 58 - s->scroll;
    Rect old = clip_push(rect_(0, 50, sb, h - 50));
    for (int i = 0; i < s->n; i++) {
        if (s->q[0] && !scontains(s->title[i], s->q) && !scontains(s->snip[i], s->q)) continue;
        if (y + 60 > 50 && y < h) {
            if (i == s->sel) rrect(10, y, sb - 20, 56, 9, cfg.dark ? RGBA(0xE0A500, 190) : RGBA(0xFFD54A, 220));
            text_fit(FT(F_S13), 22, y + 10, sb - 44, s->title[i], T.text);
            CH d[32], line2[120];
            TIME t = time_shift(s->when[i], cfg.tz);
            if (t.day == now_t.day && t.month == now_t.month) fmt(d, 32, u"%02d:%02d", t.hour, t.minute);
            else fmt(d, 32, u"%d.%02d.%d", t.day, t.month, t.year);
            fmt(line2, 120, u"%s  %s", d, s->snip[i]);
            text_fit(FT(F_R13), 22, y + 32, sb - 44, line2, i == s->sel ? T.text : T.text2);
            if (y >= 50) hit(10, y, sb - 20, 56, 20, i);
        }
        y += 60;
    }
    clip_pop(old);
}
static void notes_click(Win *w, int act, int arg, int x, int y, int btn, int clicks) {
    Notes *s = w->st;
    (void)btn; (void)clicks;
    if (act == 10) notes_delete(w);
    else if (act == 11) notes_new(s);
    else if (act == 12) {
        s->focus_search = 0;
        s->ed.cur = s->ed.anc = ed_index_at(&s->ed, x, y);
    } else if (act == 13) {
        s->focus_search = 1;
        s->search.cur = s->search.anc = ed_index_at(&s->search, x, y);
    } else if (act == 20) { s->focus_search = 0; notes_select(s, arg); }
    w->redraw = 1;
}
static void notes_drag(Win *w, int act, int arg, int x, int y, int phase) {
    Notes *s = w->st;
    (void)arg;
    if (act == 12 && phase == 1) { s->ed.cur = ed_index_at(&s->ed, x, y); w->redraw = 1; }
}
static int notes_key(Win *w, const Key *k) {
    Notes *s = w->st;
    if (k->cmd) {
        CH r = fold(k->raw);
        if (r == u'n') { notes_new(s); w->redraw = 1; return 1; }
        if (r == u'f') { s->focus_search = 1; w->redraw = 1; return 1; }
    }
    if (s->focus_search) {
        if (k->ch == 13 || k->scan == 0x17) { s->focus_search = 0; w->redraw = 1; return 1; }
        if (ed_key(&s->search, k->scan, k->ch, k->raw, k->shift, k->alt, k->cmd)) { w->redraw = 1; return 1; }
        return 0;
    }
    if (s->sel < 0 && k->ch >= 32 && !k->cmd) notes_new(s);
    if (s->sel >= 0 && ed_key(&s->ed, k->scan, k->ch, k->raw, k->shift, k->alt, k->cmd)) {
        note_summary(s, s->sel, s->buf);
        s->edited_at = now_us();
        w->redraw = 1;
        return 1;
    }
    return 0;
}
static void notes_tick(Win *w, u64 t) {
    Notes *s = w->st;
    if (s->sel >= 0 && s->ed.changes != s->saved && (i64)(t - s->edited_at) > 900000) notes_save(s);
}
static void notes_wheel(Win *w, int px, int x, int y) {
    Notes *s = w->st;
    (void)y;
    if (x < 260) s->scroll = iclamp(s->scroll + px, 0, imax(s->n * 60 - w->f.h + 80, 0));
    else s->ed.scroll = iclamp(s->ed.scroll + wheel_lines(px, 20), 0, imax(s->ed.nlines - 3, 0));
    w->redraw = 1;
}
static int notes_command(Win *w, int cmd) {
    Notes *s = w->st;
    if (cmd == C_NEW) { notes_new(s); w->redraw = 1; return 1; }
    if (cmd == C_TRASH) { notes_delete(w); return 1; }
    return 0;
}
static void notes_menus(Win *w, Menu *file, Menu *edit, Menu *view) {
    Notes *s = w->st;
    (void)edit; (void)view;
    menu_add(file, u"Yeni Not", C_NEW, u"⌘N", 0);
    menu_add(file, u"Notu Sil", C_TRASH, NULL, s->sel < 0 ? MI_OFF : 0);
}

/* ---------------- gorseller: BMP ve duvar kagidi ---------------- */
/* 24/32 bit sikistirmasiz BMP'yi en cok maxw genisligine indirerek yukler */
static u32 *bmp_load(const CH *path, int maxw, int *ow, int *oh) {
    u64 sz = 0;
    u8 *p = fs_load(path, &sz);
    if (!p || sz < 54 || p[0] != 'B' || p[1] != 'M') { xfree(p); return NULL; }
    u32 off = p[10] | p[11] << 8 | p[12] << 16 | (u32)p[13] << 24;
    i32 bw = p[18] | p[19] << 8 | p[20] << 16 | (u32)p[21] << 24;
    i32 bh = p[22] | p[23] << 8 | p[24] << 16 | (u32)p[25] << 24;
    int bpp = p[28] | p[29] << 8;
    int top = bh < 0;
    if (top) bh = -bh;
    u64 rowb = (u64)((bw * bpp / 8 + 3) & ~3);
    if ((bpp != 24 && bpp != 32) || bw <= 0 || bh <= 0 || bw > 8000 || bh > 8000 || off + rowb * bh > sz) { xfree(p); return NULL; }
    int k = 1;
    while (bw / k > maxw) k++;
    int w = bw / k, h = bh / k;
    u32 *out = xalloc((u64)imax(w * h, 1) * 4);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            u32 r = 0, g = 0, b = 0;
            for (int j = 0; j < k; j++) {
                int sy = y * k + j;
                const u8 *row = p + off + rowb * (top ? sy : bh - 1 - sy);
                for (int i = 0; i < k; i++) {
                    const u8 *q = row + (x * k + i) * (bpp / 8);
                    b += q[0]; g += q[1]; r += q[2];
                }
            }
            int n = k * k;
            out[y * w + x] = 0xFF000000u | (r / n) << 16 | (g / n) << 8 | (b / n);
        }
    xfree(p);
    *ow = w;
    *oh = h;
    return out;
}

typedef struct { u32 *px; int w, h, wall; CH path[256]; } PreviewSt;

static void preview_load(Win *w, const CH *arg) {
    PreviewSt *s = w->st;
    xfree(s->px);
    s->px = NULL;
    s->wall = -1;
    if (sprefix(arg, u"wall:")) {
        s->wall = iclamp(atoi_(arg + 5), 0, imax(nwall - 1, 0));
        u32 *full = xalloc((u64)W * H * 4); /* cozunurluk degisebilir: her seferinde ayrilir */
        s->w = W / 2;
        s->h = H / 2;
        s->px = xalloc((u64)s->w * s->h * 4);
        if (full && s->px) {
            wallpaper_load(s->wall, full);
            for (int y = 0; y < s->h; y++)
                for (int x = 0; x < s->w; x++)
                    s->px[y * s->w + x] = lerp32(full[(u64)(y * 2) * W + x * 2], full[(u64)(y * 2 + 1) * W + x * 2 + 1], 128);
        }
        xfree(full);
        scpy(w->title, wall_names[s->wall], 96);
    } else {
        scpy(s->path, arg, 256);
        s->px = cfg.lockdown ? NULL : bmp_load(arg, 1280, &s->w, &s->h);
        scpy(w->title, path_name(arg), 96);
    }
}
static void preview_open(Win *w, const CH *arg) {
    if (!w->st) w->st = xalloc(sizeof(PreviewSt));
    if (arg) preview_load(w, arg);
}
static void preview_close(Win *w) { xfree(((PreviewSt *)w->st)->px); }
static void preview_draw(Win *w, int wd, int h) {
    PreviewSt *s = w->st;
    titlebar(w, w->title, 52);
    fill(0, 52, wd, h - 52, cfg.dark ? RGB(0x141416) : RGB(0xE9E9EC));
    if (!s->px) {
        text_c(FT(F_R14), wd / 2, h / 2, u"Gösterilecek görüntü yok. Fotoğraflar'dan bir görüntü açın.", T.text2);
        button(wd / 2 - 80, h / 2 + 34, 160, 28, u"Fotoğraflar'ı Aç", 0, 10, 0);
        return;
    }
    float k = (float)(wd - 40) / s->w, k2 = (float)(h - 92) / s->h;
    if (k2 < k) k = k2;
    float iw = s->w * k, ih = s->h * k;
    float x = (wd - iw) / 2, y = 52 + (h - 52 - ih) / 2;
    shadow(rect_((int)x, (int)y, (int)iw, (int)ih), 2, 18, 4, 80);
    blit_scaled(x, y, iw, ih, s->px, s->w, s->h, s->w, 255);
    if (s->wall >= 0) button(wd - 176, 13, 160, 26, u"Duvar Kâğıdı Yap", 0, 11, 0);
}
static void preview_click(Win *w, int act, int arg, int x, int y, int btn, int clicks) {
    PreviewSt *s = w->st;
    (void)arg; (void)x; (void)y; (void)btn; (void)clicks;
    if (act == 10) open_app(APP_PHOTOS, NULL);
    else if (act == 11 && s->wall >= 0) set_wallpaper(s->wall);
}

typedef struct { CH path[24][200]; u32 *thumb[24]; int tw[24], th[24]; int n, scroll; u32 gen; } Photos;

static void photos_scan(Photos *p) {
    for (int i = 0; i < p->n; i++) xfree(p->thumb[i]);
    p->n = 0;
    static Ent *e;
    if (!e) e = xalloc(sizeof(Ent) * 128);
    int n = cfg.lockdown ? 0 : fs_list(u"\\Resimler", e, 128); /* Kilitli Mod: onizleme yok */
    for (int i = n - 1; i >= 0 && p->n < 24; i--) {
        if (e[i].dir || sicmp(ext_of(e[i].name), u"bmp")) continue;
        path_join(p->path[p->n], 200, u"\\Resimler", e[i].name);
        p->thumb[p->n] = bmp_load(p->path[p->n], 200, &p->tw[p->n], &p->th[p->n]);
        if (p->thumb[p->n]) p->n++;
    }
    p->gen = fs_gen;
}
static void photos_open(Win *w, const CH *arg) {
    (void)arg;
    if (!w->st) {
        w->st = xalloc(sizeof(Photos));
        photos_scan(w->st);
    }
}
static void photos_close(Win *w) {
    Photos *p = w->st;
    for (int i = 0; i < p->n; i++) xfree(p->thumb[i]);
}
static void photos_draw(Win *w, int wd, int h) {
    Photos *p = w->st;
    if (p->gen != fs_gen) photos_scan(p);
    int cols = imax((wd - 30) / 214, 1), x0 = (wd - cols * 214) / 2 + 7;
    int y = 66 - p->scroll;
    text(FT(F_S17), x0, y, u"Duvar Kâğıtları", T.text);
    y += 32;
    for (int i = 0; i < nwall; i++) {
        int x = x0 + (i % cols) * 214, yy = y + (i / cols) * 146;
        if (hov(x, yy, 200, 112)) rrect(x - 4, yy - 4, 208, 120, 10, T.accent);
        blit(x, yy, wall_thumb[i], 200, 112, 255);
        text_cfit(FT(F_R11), x + 100, yy + 118, 196, wall_names[i], T.text2);
        if (yy + 112 > 52) hit(x, yy, 200, 112, 10, i);
    }
    y += ((nwall + cols - 1) / cols) * 146 + 14;
    text(FT(F_S17), x0, y, u"Ekran Resimleri", T.text);
    y += 32;
    for (int i = 0; i < p->n; i++) {
        int x = x0 + (i % cols) * 214, yy = y + (i / cols) * 146;
        if (hov(x, yy, 200, 112)) rrect(x - 4, yy - 4, 208, 120, 10, T.accent);
        fill(x, yy, 200, 112, RGB(0x000000));
        blit_scaled((float)x, (float)yy, 200, 112, p->thumb[i], p->tw[i], p->th[i], p->tw[i], 255);
        text_cfit(FT(F_R11), x + 100, yy + 118, 196, path_name(p->path[i]), T.text2);
        if (yy + 112 > 52) hit(x, yy, 200, 112, 11, i);
    }
    if (!p->n)
        text(FT(F_R13), x0, y, cfg.lockdown ? u"Kilitli Mod açık: resimlerinizin önizlemesi kapalı."
                                            : u"Henüz ekran resmi yok. ⌘⇧3 veya F12 ile alabilirsiniz.", T.text2);
    titlebar(w, u"Fotoğraflar", 52);
}
static void photos_click(Win *w, int act, int arg, int x, int y, int btn, int clicks) {
    Photos *p = w->st;
    (void)x; (void)y; (void)btn; (void)clicks;
    if (act == 10) {
        CH a[16];
        fmt(a, 16, u"wall:%d", arg);
        open_app(APP_PREVIEW, a);
    } else if (act == 11 && arg < p->n) open_app(APP_PREVIEW, p->path[arg]);
}
static void photos_wheel(Win *w, int px, int x, int y) {
    Photos *p = w->st;
    (void)x; (void)y;
    p->scroll = iclamp(p->scroll + px, 0, 900);
    w->redraw = 1;
}
