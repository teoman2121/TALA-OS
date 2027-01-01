/* Acilis diski (FAT) uzerinde dosya islemleri; Linux'ta linux/dosya.h */
#ifdef TALA_LINUX
#include "linux/dosya.h"
#else
static FILEP *root;
static u32 fs_gen = 1; /* her degisiklikte artar */

typedef struct { CH name[96]; u8 dir; u64 size; TIME time; } Ent;

#define MODE_R 1ULL
#define MODE_RW 3ULL
#define MODE_CREATE (3ULL | (1ULL << 63))
#define ATTR_DIR 0x10ULL

static FILEP *fs_open(const CH *path, u64 mode, u64 attr) {
    FILEP *f = NULL;
    if (!root || ERR(root->Open(root, &f, (CH *)path, mode, attr))) return NULL;
    return f;
}

static int fs_stat(const CH *path, u64 *size, int *isdir, TIME *t) {
    static u64 buf[80];
    FILEP *f = fs_open(path, MODE_R, 0);
    if (!f) return 0;
    UINTN n = sizeof buf;
    int ok = !ERR(f->GetInfo(f, &G_FILEINFO, &n, buf));
    f->Close(f);
    if (!ok) return 0;
    FINFO *fi = (FINFO *)buf;
    if (size) *size = fi->fsize;
    if (isdir) *isdir = (fi->attr & ATTR_DIR) != 0;
    if (t) *t = fi->m;
    return 1;
}
static int fs_exists(const CH *path) { return fs_stat(path, NULL, NULL, NULL); }
static int fs_isdir(const CH *path) { int d = 0; return fs_stat(path, NULL, &d, NULL) && d; }

static int fs_read(const CH *path, void *buf, int cap) {
    FILEP *f = fs_open(path, MODE_R, 0);
    if (!f) return -1;
    UINTN n = cap;
    STATUS s = f->Read(f, &n, buf);
    f->Close(f);
    return ERR(s) ? -1 : (int)n;
}

static void *fs_load(const CH *path, u64 *size) {
    u64 sz = 0;
    if (!fs_stat(path, &sz, NULL, NULL)) return NULL;
    u8 *p = xalloc(sz + 1);
    if (!p) return NULL;
    FILEP *f = fs_open(path, MODE_R, 0);
    u64 done = 0;
    while (f && done < sz) {
        UINTN n = (UINTN)(sz - done > 0x100000 ? 0x100000 : sz - done);
        if (ERR(f->Read(f, &n, p + done)) || !n) break;
        done += n;
    }
    if (f) f->Close(f);
    if (done != sz) { xfree(p); return NULL; }
    if (size) *size = sz;
    return p;
}

static int fs_delete_one(const CH *path) {
    FILEP *f = fs_open(path, MODE_RW, 0);
    if (!f) return 0;
    return !ERR(f->Delete(f)); /* Delete tutamaci da kapatir */
}

static int fs_write(const CH *path, const void *data, u64 len) {
    if (fs_exists(path) && !fs_delete_one(path)) return 0;
    FILEP *f = fs_open(path, MODE_CREATE, 0);
    if (!f) return 0;
    UINTN n = (UINTN)len;
    STATUS s = len ? f->Write(f, &n, (void *)data) : 0;
    STATUS s2 = f->Flush(f);
    f->Close(f);
    fs_gen++;
    return !ERR(s) && !ERR(s2) && n == len;
}

static int fs_mkdir(const CH *path) {
    if (fs_exists(path)) return 1;
    FILEP *f = fs_open(path, MODE_CREATE, ATTR_DIR);
    if (!f) return 0;
    f->Close(f);
    fs_gen++;
    return 1;
}

/* ada gore sirala */
static void fs_sort(Ent *out, int n) {
    for (int i = 1; i < n; i++) {
        static Ent t;
        t = out[i];
        int j = i;
        while (j > 0 && sicmp(out[j - 1].name, t.name) > 0) { out[j] = out[j - 1]; j--; }
        out[j] = t;
    }
}
static int fs_list(const CH *path, Ent *out, int max) {
    static u64 buf[160];
    FILEP *d = fs_open(path, MODE_R, 0);
    int n = 0;
    if (!d) return 0;
    while (n < max) {
        UINTN sz = sizeof buf;
        if (ERR(d->Read(d, &sz, buf)) || !sz) break;
        FINFO *fi = (FINFO *)buf;
        if (seq(fi->name, u".") || seq(fi->name, u"..") || sprefix(fi->name, u"._")) continue; /* macOS artiklari */
        Ent *e = &out[n++];
        scpy(e->name, fi->name, 96);
        e->dir = (fi->attr & ATTR_DIR) != 0;
        e->size = fi->fsize;
        e->time = fi->m;
    }
    d->Close(d);
    fs_sort(out, n);
    return n;
}

/* yeniden adlandirma ve ayni diskte tasima */
static int fs_rename(const CH *from, const CH *to) {
    static u64 buf[160];
    FILEP *f = fs_open(from, MODE_RW, 0);
    if (!f) return 0;
    UINTN n = sizeof buf;
    if (ERR(f->GetInfo(f, &G_FILEINFO, &n, buf))) { f->Close(f); return 0; }
    FINFO *fi = (FINFO *)buf;
    scpy(fi->name, to, 260);
    fi->size = (u64)((u8 *)fi->name - (u8 *)fi) + (u64)(slen(to) + 1) * 2;
    STATUS s = f->SetInfo(f, &G_FILEINFO, (UINTN)fi->size, fi);
    f->Flush(f);
    f->Close(f);
    fs_gen++;
    return !ERR(s);
}

static void fs_space(u64 *total, u64 *freeb) {
    static u64 buf[64];
    UINTN n = sizeof buf;
    *total = *freeb = 0;
    if (root && !ERR(root->GetInfo(root, &G_FSINFO, &n, buf))) {
        FSINFO *fi = (FSINFO *)buf;
        *total = fi->vsize;
        *freeb = fi->free;
    }
}
#endif

static void path_join(CH *out, int cap, const CH *dir, const CH *name) {
    scpy(out, dir, cap);
    if (slen(out) > 1 || out[0] != u'\\') scat(out, u"\\", cap);
    scat(out, name, cap);
}
static const CH *path_name(const CH *p) {
    const CH *n = p;
    for (; *p; p++)
        if (*p == u'\\' && p[1]) n = p + 1;
    return n;
}
static void path_parent(const CH *p, CH *out, int cap) {
    scpy(out, p, cap);
    int n = slen(out);
    while (n > 1 && out[n - 1] != u'\\') n--;
    if (n > 1) n--;
    out[n] = 0;
}

#ifndef TALA_LINUX
static int fs_delete(const CH *path) {
    if (fs_isdir(path)) {
        Ent *e = xalloc(sizeof(Ent) * 128);
        if (!e) return 0;
        int n = fs_list(path, e, 128);
        for (int i = 0; i < n; i++) {
            CH sub[260];
            path_join(sub, 260, path, e[i].name);
            fs_delete(sub);
        }
        xfree(e);
    }
    fs_gen++;
    return fs_delete_one(path);
}

static int fs_copy(const CH *from, const CH *to) {
    if (fs_isdir(from)) {
        if (!fs_mkdir(to)) return 0;
        Ent *e = xalloc(sizeof(Ent) * 128);
        int n = e ? fs_list(from, e, 128) : 0, ok = 1;
        for (int i = 0; i < n; i++) {
            CH a[260], b[260];
            path_join(a, 260, from, e[i].name);
            path_join(b, 260, to, e[i].name);
            ok &= fs_copy(a, b);
        }
        xfree(e);
        return ok;
    }
    u64 sz = 0;
    void *p = fs_load(from, &sz);
    if (!p) return 0;
    int ok = fs_write(to, p, sz);
    xfree(p);
    return ok;
}
#endif

/* FAT'te gecersiz karakterleri temizle */
static void fs_clean_name(CH *s) {
    for (int i = 0; s[i]; i++)
        if (s[i] < 32 || s[i] == u'\\' || s[i] == u'/' || s[i] == u':' || s[i] == u'*' || s[i] == u'?' ||
            s[i] == u'"' || s[i] == u'<' || s[i] == u'>' || s[i] == u'|') s[i] = u'-';
    int n = slen(s);
    while (n && (s[n - 1] == u' ' || s[n - 1] == u'.')) s[--n] = 0;
}

/* "ad", "ad 2", "ad 3" ... */
static void fs_unique(const CH *dir, const CH *stem, const CH *ext, CH *out, int cap) {
    CH name[120];
    for (int i = 1; i < 1000; i++) {
        if (i == 1) fmt(name, 120, u"%s%s", stem, ext);
        else fmt(name, 120, u"%s %d%s", stem, i, ext);
        path_join(out, cap, dir, name);
        if (!fs_exists(out)) return;
    }
}
