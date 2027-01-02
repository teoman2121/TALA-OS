package tr.com.talaos.mobil;

import android.content.Intent;
import android.database.Cursor;
import android.graphics.*;
import android.net.Uri;
import android.provider.OpenableColumns;
import android.view.*;
import android.widget.*;
import java.io.*;
import java.util.*;

/** Dosyalar: TALA HD'deki klasörler. Kök sayfada konumlar, klasörlerde ızgara ya da liste görünümü. */
final class Dosyalar extends Ekran {
    private final File dizin;
    private final boolean goz; /* "Göz At" sayfası */
    private LinearLayout ic;
    private String q = "";
    private static File pano;
    private static boolean kes;
    Dosyalar(File d) { this(d, d.equals(Dosya.kok)); }
    private Dosyalar(File d, boolean goz) { dizin = d; this.goz = goz; }
    private boolean kokte() { return dizin.equals(Dosya.kok); }
    private boolean copte() { return dizin.equals(Dosya.tala("TRASH")); }
    private static String gorunenAd(File f) { return f.getParentFile().equals(Dosya.kok) ? Dil.c(f.getName()) : f.getName(); }
    @Override String ad() { return goz ? Dil.c("Göz At") : kokte() ? Dil.c("Telefonumda") : copte() ? Dil.c("Son Silinenler") : gorunenAd(dizin); }
    @Override int zemin() { return goz ? Ui.sayfa : Ui.bg; }
    @Override View kur() {
        if (!goz) sag("more", "Diğer", () -> {
            boolean liste = Ayar.acik("dosya_liste", false);
            int s = Ayar.yerel.getInt("dosya_sira", 0);
            if (copte()) { Menu.ac(a, sagda, new Menu.S("Tümünü Sil", "trash", this::bosalt).sil()); return; }
            Menu.ac(a, sagda, new Menu.S("Yeni Klasör", "folder", this::yeniKlasor), new Menu.S("Telefondan Dosya Al", "download", this::al), pano != null && pano.exists() ? new Menu.S("Yapıştır", "clipboard", this::yapistir) : null,
                new Menu.S("Simgeler", "grid", () -> { Ayar.acikYaz("dosya_liste", false); doldur(); }).secili(!liste).bolum(), new Menu.S("Liste", "list", () -> { Ayar.acikYaz("dosya_liste", true); doldur(); }).secili(liste),
                sira("Ad", 0, s).bolum(), sira("Tarih", 1, s), sira("Boyut", 2, s));
        });
        LinearLayout l = sayfa();
        l.addView(new Ui.Arama(a, "Ara", Ui.yazi, Ui.yazi2, Ui.alan, s -> { q = s.trim(); doldur(); }), Ui.lp(-1, 36, 0, 0, 0, 12));
        ic = Ui.dikey(a);
        l.addView(ic, Ui.lp(-1, 0, 1));
        return kaydir(l);
    }
    @Override boolean buyukBaslik() { return true; }
    private Menu.S sira(String s, int n, int secili) { return new Menu.S(s, null, () -> { Ayar.yerel.edit().putInt("dosya_sira", n).apply(); doldur(); }).secili(n == secili); }
    @Override void basla(String alt, Intent i) {
        String y = i.getStringExtra("yol");
        if (y == null) return;
        File f = new File(y);
        try { if (!f.getCanonicalPath().startsWith(Dosya.kok.getCanonicalPath())) return; } catch (IOException e) { return; }
        if (f.isDirectory()) git(new Dosyalar(f, false), false); else ac(f);
    }
    @Override void goster() { super.goster(); doldur(); }
    private void ara(File d, List<File> l) { for (File f : Dosya.liste(d)) { if (f.getName().equals("TALA") && d.equals(Dosya.kok) || f.getName().endsWith(".tala-yeni")) continue; if (Ui.duz(f.getName()).contains(Ui.duz(q))) l.add(f); if (f.isDirectory() && l.size() < 200) ara(f, l); } }
    private void doldur() {
        ic.removeAllViews();
        if (!q.isEmpty()) { List<File> l = new ArrayList<>(); ara(dizin, l); if (l.isEmpty()) ic.addView(bos("search", "Sonuç Yok", null), Ui.lp(-1, 320)); else izgara(l); return; }
        if (goz) { gozAt(); return; }
        List<File> l = new ArrayList<>();
        for (File f : Dosya.liste(dizin)) if (!(kokte() && f.getName().equals("TALA") || f.getName().endsWith(".tala-yeni"))) l.add(f);
        int s = Ayar.yerel.getInt("dosya_sira", 0);
        if (s == 1) l.sort((x, y) -> Long.compare(y.lastModified(), x.lastModified()));
        if (s == 2) l.sort((x, y) -> Long.compare(boyut(y), boyut(x)));
        if (l.isEmpty()) ic.addView(bos("folder", copte() ? "Öğe Yok" : "Klasör Boş", null), Ui.lp(-1, 440));
        else if (Ayar.acik("dosya_liste", false)) liste(l);
        else izgara(l);
        if (!l.isEmpty()) ic.addView(Ui.ortala(Ui.yazi(a, Dil.f("%d öğe", l.size()) + (kokte() ? ", " + Dil.f("%s boş", Dosya.boy(Dosya.kok.getUsableSpace())) : ""), 13, Ui.R, Ui.yazi2)), Ui.lp(-1, -2, 0, 24, 0, 0));
    }
    private void gozAt() {
        int n = Dosya.liste(Dosya.tala("TRASH")).length;
        ic.addView(baslikYap("Konumlar"));
        ic.addView(Ui.grup(a, konum("mobil", "Telefonumda", null, () -> git(new Dosyalar(Dosya.kok, false))), konum("drive", "Android Deposu", null, () -> a.ac(new Intent(Intent.ACTION_VIEW).setDataAndType(Uri.parse("content://com.android.externalstorage.documents/root/primary"), "vnd.android.document/root"))), konum("trash", "Son Silinenler", n > 0 ? "" + n : null, () -> git(new Dosyalar(Dosya.tala("TRASH"), false)))));
        List<View> v = new ArrayList<>();
        for (File f : Dosya.liste(Dosya.kok)) if (f.isDirectory() && !f.getName().equals("TALA")) v.add(konum("folder", gorunenAd(f), null, () -> git(new Dosyalar(f, false))));
        ic.addView(baslikYap("Sık Kullanılanlar"));
        ic.addView(Ui.grup(a, v.toArray(new View[0])));
    }
    private View baslikYap(String s) { TextView t = Ui.yazi(a, Dil.c(s), 22, Ui.B, Ui.yazi); t.setLayoutParams(Ui.lp(-2, -2, 2, 16, 0, 10)); return t; }
    private View konum(String simge, String ad, String deger, Runnable r) {
        LinearLayout o = Ui.satir(a, null, 0, Dil.c(ad), null, deger == null ? null : Ui.deger(a, deger), r);
        o.addView(Ui.simge(a, simge, 23, Ui.mavi), 0, Ui.lp(28, 28, 0, 0, 14, 0));
        return o;
    }
    private void liste(List<File> l) {
        for (File f : l) {
            LinearLayout o = Ui.yatay(a);
            Ui.ic(o, 2, 7, 2, 7);
            o.addView(new Kucuk(f, 46), Ui.lp(46, 46, 0, 0, 14, 0));
            LinearLayout t = Ui.dikey(a);
            t.addView(Ui.tek(Ui.yazi(a, gorunenAd(f), 17, Ui.R, Ui.yazi)));
            t.addView(Ui.yazi(a, Tarih.kisa(f.lastModified()) + " – " + altYazi(f), 13, Ui.R, Ui.yazi2), Ui.lp(-2, -2, 0, 3, 0, 0));
            o.addView(t, Ui.lp(0, -2, 1));
            if (f.isDirectory()) o.addView(Ui.ok(a), Ui.lp(9, 15, 8, 0, 2, 0));
            bagla(o, f);
            ic.addView(kokte() || copte() ? o : new Kayar(a, o, Ui.bg, "Sil", Ui.kirmizi, () -> { if (!copeAt(f)) Ui.kisa(a, "Taşınamadı"); doldur(); }));
            ic.addView(Ui.cizgi(a), Ui.cizgiLp(62));
        }
    }
    private static String altYazi(File f) { File[] x = f.isDirectory() ? f.listFiles() : null; return f.isDirectory() ? Dil.f("%d öğe", x == null ? 0 : x.length) : Dosya.boy(f.length()); }
    private void izgara(List<File> l) {
        int n = Math.max(3, (int) (a.getResources().getDisplayMetrics().widthPixels / Ui.yogunluk / 130));
        for (int i = 0; i < l.size(); i += n) {
            LinearLayout r = Ui.yatay(a);
            r.setGravity(Gravity.TOP);
            for (int k = 0; k < n; k++) {
                if (i + k >= l.size()) { r.addView(new View(a), Ui.lp(0, 1, 1)); continue; }
                File f = l.get(i + k);
                LinearLayout o = Ui.dikey(a);
                o.setGravity(Gravity.CENTER_HORIZONTAL);
                Ui.ic(o, 4, 6, 4, 8);
                o.addView(new Kucuk(f, 88), Ui.lp(88, 80));
                TextView t = Ui.ortala(Ui.yazi(a, gorunenAd(f), 14, Ui.R, Ui.yazi));
                t.setMaxLines(2);
                t.setEllipsize(android.text.TextUtils.TruncateAt.MIDDLE);
                o.addView(t, Ui.lp(-1, -2, 0, 4, 0, 3));
                if (!f.isDirectory()) o.addView(Ui.ortala(Ui.yazi(a, Tarih.kisa(f.lastModified()), 12, Ui.R, Ui.yazi2)), Ui.lp(-1, -2));
                o.addView(Ui.ortala(Ui.yazi(a, altYazi(f), 12, Ui.R, Ui.yazi2)), Ui.lp(-1, -2));
                bagla(o, f);
                r.addView(Ui.solan(o, 0.6f), Ui.lp(0, -2, 1));
            }
            ic.addView(r, Ui.lp(-1, -2, 0, 0, 0, 8));
        }
    }
    private void bagla(View o, File f) {
        o.setOnClickListener(v -> { if (copte()) menu(v, f); else if (f.isDirectory()) git(new Dosyalar(f, false)); else ac(f); });
        o.setOnLongClickListener(v -> { menu(v, f); return true; });
    }
    /** klasör, belge ya da görüntünün küçük resmi */
    private final class Kucuk extends View {
        private final File f;
        private Bitmap b;
        private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG);
        Kucuk(File f, int dp) { super(a); this.f = f; if (!f.isDirectory() && Dosya.resim(f)) new Thread(() -> { Bitmap k = Resim.oku(a, Uri.fromFile(f), Ui.dp(dp) * 2); a.runOnUiThread(() -> { b = k; invalidate(); }); }).start(); }
        @Override protected void onDraw(Canvas c) {
            float w = getWidth(), h = getHeight();
            p.setShader(null);
            if (f.isDirectory()) {
                float s = Math.min(w, h * 1.15f) * 0.94f, x = (w - s) / 2, y = (h - s * 0.8f) / 2, r = s * 0.07f;
                p.setColor(0xFF54B9F2);
                Path t = new Path();
                t.addRoundRect(x, y, x + s * 0.44f, y + s * 0.3f, r, r, Path.Direction.CW);
                t.addRoundRect(x, y + s * 0.09f, x + s, y + s * 0.5f, r, r, Path.Direction.CW);
                c.drawPath(t, p);
                p.setShader(new LinearGradient(0, y + s * 0.17f, 0, y + s * 0.8f, 0xFF8AD5FB, 0xFF5FC2F7, Shader.TileMode.CLAMP));
                p.setColor(-1);
                c.drawRoundRect(x, y + s * 0.17f, x + s, y + s * 0.8f, r, r, p);
                return;
            }
            if (b != null) {
                float k = Math.min(w / b.getWidth(), h / b.getHeight()) * 0.94f, x = (w - b.getWidth() * k) / 2, y = (h - b.getHeight() * k) / 2;
                BitmapShader s = new BitmapShader(b, Shader.TileMode.CLAMP, Shader.TileMode.CLAMP);
                Matrix m = new Matrix();
                m.setScale(k, k);
                m.postTranslate(x, y);
                s.setLocalMatrix(m);
                p.setShader(s);
                p.setColor(-1);
                c.drawRoundRect(x, y, w - x, h - y, Ui.dpf(4), Ui.dpf(4), p);
                return;
            }
            float ph = h * 0.94f, pw = ph * 0.77f, x = (w - pw) / 2, y = (h - ph) / 2;
            p.setColor(-1);
            p.setShadowLayer(Ui.dpf(3), 0, Ui.dpf(1), 0x40000000);
            c.drawRoundRect(x, y, x + pw, y + ph, Ui.dpf(4), Ui.dpf(4), p);
            p.clearShadowLayer();
            p.setColor(0xFFD1D1D6);
            for (int i = 0; i < 4; i++) c.drawRect(x + pw * 0.16f, y + ph * (0.16f + i * 0.11f), x + pw * (i == 3 ? 0.55f : 0.84f), y + ph * (0.195f + i * 0.11f), p);
            p.setTypeface(Ui.B); p.setTextSize(ph * 0.17f); p.setTextAlign(Paint.Align.CENTER); p.setColor(0xFF8E8E93);
            String u = Dosya.uzanti(f).toUpperCase(Locale.ROOT);
            c.drawText(u.length() > 4 ? u.substring(0, 4) : u, w / 2, y + ph * 0.84f, p);
        }
    }
    private void menu(View v, File f) {
        if (copte()) {
            Menu.oge(a, v, 10, new Menu.S("Kurtar", "undo", () -> { geriKoy(f); doldur(); }), new Menu.S("Hemen Sil", "trash", () -> Ui.sor(a, "Kalıcı olarak silinsin mi?", "Bu işlemi geri alamazsınız.", "Sil", "Vazgeç", true, () -> { Dosya.sil(f); doldur(); })).sil());
            return;
        }
        boolean ana = f.getParentFile().equals(Dosya.kok); /* ana klasörlerin adı değişmez, silinmez: masaüstü de bunları kullanır */
        Menu.oge(a, v, 10, new Menu.S("Kopyala", "copy", () -> { pano = f; kes = false; Ui.kisa(a, "Kopyalandı"); }), ana ? null : new Menu.S("Taşı", "scissors", () -> { pano = f; kes = true; Ui.kisa(a, "Bir klasörde Diğer menüsünden yapıştırın"); }), ana ? null : new Menu.S("Çoğalt", "plus", () -> { Dosya.kopya(f, Dosya.bos(dizin, f.getName())); doldur(); }),
            f.isDirectory() ? null : new Menu.S("Paylaş", "share", () -> a.ac(Intent.createChooser(new Intent(Intent.ACTION_SEND).setType(Saglayici.tur(f)).putExtra(Intent.EXTRA_STREAM, Saglayici.uri(f)).addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION), null))),
            ana ? null : new Menu.S("Yeniden Adlandır", "pencil", () -> Ui.girdi(a, "Yeniden Adlandır", "Ad", f.getName(), "Kaydet", s -> { File y = new File(f.getParentFile(), Dosya.temiz(s)); if (Dosya.temiz(s).isEmpty() || y.exists() || !f.renameTo(y)) Ui.bildir(a, "Yeniden adlandırılamadı", "Bu adda bir öğe zaten olabilir."); doldur(); })),
            new Menu.S("Bilgi Ver", "info", () -> bilgi(f)), ana ? null : new Menu.S("Sil", "trash", () -> { if (!copeAt(f)) Ui.kisa(a, "Taşınamadı"); doldur(); }).sil().bolum());
    }
    private void bilgi(File f) {
        LinearLayout l = Ui.dikey(a);
        Ui.ic(l, 16, 4, 16, 24);
        LinearLayout u = Ui.dikey(a);
        u.setGravity(Gravity.CENTER_HORIZONTAL);
        u.addView(new Kucuk(f, 96), Ui.lp(110, 100));
        u.addView(Ui.ortala(Ui.yazi(a, gorunenAd(f), 20, Ui.S, Ui.yazi)), Ui.lp(-1, -2, 0, 8, 0, 18));
        l.addView(u);
        String y = f.getParent().substring(Dosya.kok.getPath().length());
        l.addView(Ui.grup(a, Ui.satir(a, null, 0, Dil.c("Tür"), null, Ui.deger(a, Dil.c(f.isDirectory() ? "Klasör" : "Belge") + (Dosya.uzanti(f).isEmpty() ? "" : " (" + Dosya.uzanti(f).toUpperCase(Locale.ROOT) + ")")), null), Ui.satir(a, null, 0, Dil.c("Boyut"), null, Ui.deger(a, Dosya.boy(boyut(f))), null), Ui.satir(a, null, 0, Dil.c("Konum"), null, Ui.deger(a, y.isEmpty() ? Dil.c("Telefonumda") : y.substring(1)), null), Ui.satir(a, null, 0, Dil.c("Değiştirilme"), null, Ui.deger(a, Tarih.kisa(f.lastModified())), null)));
        new Yaprak(a, null, "Bilgi", null, "Bitti", null, l, 0.6f).ac();
    }
    private static long boyut(File f) { if (!f.isDirectory()) return f.length(); long n = 0; for (File g : Dosya.liste(f)) n += boyut(g); return n; }
    private void ac(File f) {
        if (Dosya.resim(f)) { git(new Resim(Uri.fromFile(f), f.getName())); return; }
        if (Dosya.metin(f)) { git(new Metin(f)); return; }
        try { a.startActivity(new Intent(Intent.ACTION_VIEW).setDataAndType(Saglayici.uri(f), Saglayici.tur(f)).addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION)); } catch (android.content.ActivityNotFoundException e) { Ui.bildir(a, f.getName(), "Bu tür bir dosyayı açabilecek uygulama yok."); }
    }
    private void yeniKlasor() { Ui.girdi(a, "Yeni Klasör", "Ad", "", "Tamam", s -> { String n = Dosya.temiz(s); if (!n.isEmpty()) Dosya.bos(dizin, n).mkdir(); doldur(); }); }
    private void bosalt() { Ui.sor(a, "Tüm öğeler kalıcı olarak silinsin mi?", "Bu işlemi geri alamazsınız.", "Sil", "Vazgeç", true, () -> { for (File f : Dosya.liste(dizin)) Dosya.sil(f); Dosya.yaz(Dosya.tala("TRASHINFO.TXT"), ""); doldur(); }); }
    private void yapistir() {
        if (pano == null || !pano.exists()) return;
        if ((dizin.getPath() + "/").startsWith(pano.getPath() + "/")) { Ui.kisa(a, "Bir klasör kendi içine taşınamaz"); return; }
        File h = Dosya.bos(dizin, pano.getName());
        boolean ok = kes ? pano.renameTo(h) : Dosya.kopya(pano, h);
        if (kes) pano = null;
        if (!ok) Ui.kisa(a, "Taşınamadı");
        doldur();
    }
    private void al() {
        a.iste(new Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType("*/*").putExtra(Intent.EXTRA_ALLOW_MULTIPLE, true), (kod, r) -> {
            if (r == null) return;
            List<Uri> l = new ArrayList<>();
            if (r.getClipData() != null) for (int k = 0; k < r.getClipData().getItemCount(); k++) l.add(r.getClipData().getItemAt(k).getUri()); else if (r.getData() != null) l.add(r.getData());
            Ui.kisa(a, "Kopyalanıyor…");
            new Thread(() -> {
                int hata = 0;
                for (Uri u : l) {
                    String ad = "Adsız";
                    try (Cursor c = a.getContentResolver().query(u, new String[]{OpenableColumns.DISPLAY_NAME}, null, null, null)) { if (c != null && c.moveToFirst() && c.getString(0) != null) ad = c.getString(0); }
                    File h = Dosya.bos(dizin, Dosya.temiz(ad));
                    try (InputStream g = a.getContentResolver().openInputStream(u); OutputStream o = new FileOutputStream(h)) { byte[] b = new byte[65536]; for (int n; (n = g.read(b)) > 0;) o.write(b, 0, n); } catch (IOException | RuntimeException e) { h.delete(); hata++; }
                }
                int x = hata;
                a.runOnUiThread(() -> { if (x > 0) Ui.kisa(a, "Bazı dosyalar alınamadı"); doldur(); });
            }).start();
        });
    }
    /* ---- Çöp Sepeti: masaüstüyle aynı kayıt (TRASHINFO.TXT: ad|eski yol) ---- */
    static boolean copeAt(File f) {
        File h = Dosya.bos(Dosya.tala("TRASH"), f.getName());
        if (!f.renameTo(h)) return false;
        File k = Dosya.tala("TRASHINFO.TXT");
        Dosya.yaz(k, Dosya.oku(k) + h.getName() + "|" + f.getPath().substring(Dosya.kok.getPath().length()).replace('/', '\\') + "\n");
        return true;
    }
    private void geriKoy(File f) {
        File h = new File(new File(Dosya.kok, "Masaüstü"), f.getName()), k = Dosya.tala("TRASHINFO.TXT");
        StringBuilder kalan = new StringBuilder();
        for (String s : Dosya.oku(k).split("\n")) {
            if (s.startsWith(f.getName() + "|")) h = new File(Dosya.kok, s.substring(f.getName().length() + 1).replace('\\', '/').substring(1));
            else if (!s.isEmpty()) kalan.append(s).append('\n');
        }
        h.getParentFile().mkdirs();
        if (f.renameTo(Dosya.bos(h.getParentFile(), h.getName()))) Dosya.yaz(k, kalan.toString()); else Ui.kisa(a, "Taşınamadı");
    }
}
