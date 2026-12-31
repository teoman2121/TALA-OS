/* fs.h'nin Linux karsiligi: "\Belgeler\a.txt" -> <kullanici klasoru>/Belgeler/a.txt */
static u32 fs_gen = 1; /* her degisiklikte artar */

typedef struct { CH name[96]; u8 dir; u64 size; TIME time; } Ent;

#define YOL_CAP 1024
static const char *fs_yol(const CH *p) {
    static char b[4][YOL_CAP];
    static int k;
    char *o = b[k = (k + 1) & 3];
    int n = 0;
    const CH *sys = u"\\TALA\\SYS";
    int s = sprefix(p, sys) && (!p[9] || p[9] == u'\\');
    for (const char *r = s ? k_sys() : k_kok(); *r && n < YOL_CAP - 4; r++) o[n++] = *r;
    n += utf16to8(p + (s ? 9 : 0), slen(p + (s ? 9 : 0)), (u8 *)o + n, YOL_CAP - n - 1);
    o[n] = 0;
    for (char *q = o; *q; q++)
        if (*q == '\\') *q = '/';
    return o;
}
static TIME fs_zaman(const int t[6]) {
    return (TIME){.year = (u16)t[0], .month = (u8)t[1], .day = (u8)t[2], .hour = (u8)t[3], .minute = (u8)t[4], .second = (u8)t[5]};
}
static int fs_stat(const CH *path, u64 *size, int *isdir, TIME *t) {
    KDosya d;
    if (!k_dosya(fs_yol(path), &d)) return 0;
    if (size) *size = d.boy;
    if (isdir) *isdir = d.dizin;
    if (t) *t = fs_zaman(d.zaman);
    return 1;
}
static int fs_exists(const CH *path) { return fs_stat(path, NULL, NULL, NULL); }
static int fs_isdir(const CH *path) { int d = 0; return fs_stat(path, NULL, &d, NULL) && d; }
static int fs_read(const CH *path, void *buf, int cap) { return (int)k_oku(fs_yol(path), buf, (u64)cap); }

static void *fs_load(const CH *path, u64 *size) {
    u64 sz = 0;
    int dir = 0;
    if (!fs_stat(path, &sz, &dir, NULL) || dir) return NULL;
    u8 *p = xalloc(sz + 1);
    if (!p) return NULL;
    if (k_oku(fs_yol(path), p, sz) != (i64)sz) { xfree(p); return NULL; }
    if (size) *size = sz;
    return p;
}
static int fs_delete_one(const CH *path) { return k_sil(fs_yol(path)); }
static int fs_write(const CH *path, const void *data, u64 len) {
    int ok = k_kaydet(fs_yol(path), data, len);
    fs_gen++;
    return ok;
}
static int fs_mkdir(const CH *path) {
    if (fs_exists(path)) return 1;
    int ok = k_klasor(fs_yol(path));
    fs_gen++;
    return ok;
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
    KDosya d;
    int n = 0;
    void *l = k_liste(fs_yol(path));
    if (!l) return 0;
    while (k_sonraki(l, &d)) {
        if (d.ad[0] == '.' || n >= max) continue; /* gizli dosyalar (tarayici profili vb.) */
        Ent *e = &out[n++];
        sfrom(e->name, d.ad, 96);
        e->dir = (u8)d.dizin;
        e->size = d.boy;
        e->time = fs_zaman(d.zaman);
    }
    fs_sort(out, n);
    return n;
}
static int fs_rename(const CH *from, const CH *to) {
    int ok = k_tasi(fs_yol(from), fs_yol(to));
    fs_gen++;
    return ok;
}
static int fs_delete(const CH *path) {
    int ok = k_sil(fs_yol(path));
    fs_gen++;
    return ok;
}
static int fs_copy(const CH *from, const CH *to) {
    int ok = k_kopya(fs_yol(from), fs_yol(to));
    fs_gen++;
    return ok;
}
static void fs_space(u64 *total, u64 *freeb) {
    k64 t = 0, b = 0;
    k_alan(k_kok(), &t, &b);
    *total = t;
    *freeb = b;
}
