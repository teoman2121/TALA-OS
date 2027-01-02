package tr.com.talaos.mobil;

import android.content.Context;
import android.graphics.*;
import android.graphics.drawable.Drawable;
import android.os.Handler;
import android.os.Looper;
import android.view.View;
import java.io.File;
import java.util.*;
import java.util.concurrent.*;

/** Duvar kâğıdı ve buzlu cam. Görüntüyü çekirdek (walls.h) telefonun çözünürlüğünde hesaplar. */
final class Duvar {
    static final String[] ADLAR = {"Sabah Dalgaları", "Gece Dalgaları", "Mavi Ufuk", "Mor Tepeler", "Kuzey Işıkları", "Kum ve Güneş", "Derin Siyah", "Azur", "Gün Işığı", "Pembe", "Mor"};
    static Bitmap resim, cam;
    static int w, h;
    private static String hazir = "";
    private static final ExecutorService is = Executors.newSingleThreadExecutor();
    private static final Handler ana = new Handler(Looper.getMainLooper());
    private static final Set<Runnable> bekleyen = new LinkedHashSet<>();
    private Duvar() {}

    static File kendi() { return Dosya.tala("duvar.jpg"); }
    static int no() { return Ayar.yerel.getInt("duvar18", 7); }
    /** ilk yedisi Masaüstü kipinde de vardır; orada da aynısı görünsün diye ortak ayara yazılır */
    static void sec(int n) { Ayar.yerel.edit().putInt("duvar18", n).putBoolean("duvar_kendi", false).apply(); if (n < 7) Ayar.yaz("wall", n); }
    static boolean kendiMi() { return Ayar.acik("duvar_kendi", false) && kendi().exists(); }

    /** 7 ve sonrası açık/koyu görünüme göre değişir */
    static Bitmap uret(int no, int w, int h) { return uret(no, w, h, Ui.koyu); }
    static Bitmap uret(int no, int w, int h, boolean koyu) {
        int[] px = new int[w * h];
        synchronized (Duvar.class) { Yerel.duvar(no >= 7 && koyu ? no + 100 : no, px, w, h); }
        return Bitmap.createBitmap(px, w, h, Bitmap.Config.ARGB_8888);
    }
    /** ekran boyu ya da seçim değiştiyse yeniden üretir; hazır olunca 'bitince' çağrılır */
    static void hazirla(int gw, int gh, Runnable bitince) {
        if (gw < 1 || gh < 1) return;
        boolean kendi = kendiMi();
        int no = no();
        boolean koyu = Ui.koyu;
        String k = (kendi ? "k" + Duvar.kendi().lastModified() : no + (no >= 7 && koyu ? "k" : "")) + ":" + gw + "x" + gh;
        if (bitince != null) bekleyen.add(bitince);
        if (k.equals(hazir) && resim != null) { ana.post(Duvar::bildir); return; }
        is.execute(() -> {
            Bitmap r = kendi ? kirp(Duvar.kendi(), gw, gh) : null;
            if (r == null) r = uret(no, gw, gh, koyu);
            Bitmap c = bulanik(r), rr = r;
            ana.post(() -> { resim = rr; cam = c; w = gw; h = gh; hazir = k; bildir(); });
        });
    }
    private static void bildir() {
        List<Runnable> l = new ArrayList<>(bekleyen);
        bekleyen.clear();
        for (Runnable r : l) r.run();
    }
    static Bitmap kirp(File f, int gw, int gh) {
        BitmapFactory.Options o = new BitmapFactory.Options();
        o.inJustDecodeBounds = true;
        BitmapFactory.decodeFile(f.getPath(), o);
        if (o.outWidth < 1) return null;
        o.inJustDecodeBounds = false;
        o.inSampleSize = 1;
        while (o.outWidth / (o.inSampleSize * 2) >= gw && o.outHeight / (o.inSampleSize * 2) >= gh) o.inSampleSize *= 2;
        Bitmap b = BitmapFactory.decodeFile(f.getPath(), o);
        if (b == null) return null;
        Bitmap r = Bitmap.createBitmap(gw, gh, Bitmap.Config.ARGB_8888);
        float s = Math.max((float) gw / b.getWidth(), (float) gh / b.getHeight());
        Matrix m = new Matrix();
        m.setScale(s, s);
        m.postTranslate((gw - b.getWidth() * s) / 2, (gh - b.getHeight() * s) / 2);
        new Canvas(r).drawBitmap(b, m, new Paint(Paint.FILTER_BITMAP_FLAG));
        return r;
    }
    static Bitmap bulanik(Bitmap b) {
        int kw = Math.max(b.getWidth() / 10, 8), kh = Math.max(b.getHeight() / 10, 8);
        Bitmap k = Bitmap.createScaledBitmap(b, kw, kh, true);
        int[] px = new int[kw * kh];
        k.getPixels(px, 0, kw, 0, 0, kw, kh);
        Yerel.bulanik(px, kw, kh, 5);
        return Bitmap.createBitmap(px, kw, kh, Bitmap.Config.ARGB_8888);
    }

    /** iOS malzemesi: arkasındaki duvar kâğıdını bulanık ve tonlu gösterir (Dock, arama hapı, klasör) */
    static final class Cam extends Drawable {
        private final View v;
        private final float r;
        private final int ton;
        private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG), t = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final RectF yer = new RectF();
        private final Matrix m = new Matrix();
        private final Path y = new Path();
        private Bitmap son;
        private BitmapShader s;
        private int alfa = 255;
        private final SiviCam.Cizer sivi = new SiviCam.Cizer();
        Cam(View v, float rdp, int ton) { this.v = v; r = Ui.dpf(rdp); this.ton = ton; t.setColor(ton); }
        @Override protected void onBoundsChange(Rect b) { Kose.yol(y, b.left, b.top, b.right, b.bottom, r); }
        @Override public void draw(Canvas c) {
            if (SiviCam.acik && cam != null && resim != null) {
                Ui.yer(v, yer);
                sivi.ciz(c, y, getBounds().width(), getBounds().height(), r, resim, cam, w, h, yer.left, yer.top, Color.alpha(ton) / 9 << 24 | ton & 0xFFFFFF, alfa);
                return;
            }
            if (cam != null) {
                if (son != cam) { son = cam; s = new BitmapShader(cam, Shader.TileMode.CLAMP, Shader.TileMode.CLAMP); p.setShader(s); }
                Ui.yer(v, yer);
                m.setScale((float) w / cam.getWidth(), (float) h / cam.getHeight());
                m.postTranslate(-yer.left, -yer.top);
                s.setLocalMatrix(m);
                p.setAlpha(alfa);
                c.drawPath(y, p);
            }
            t.setAlpha(Color.alpha(ton) * alfa / 255);
            c.drawPath(y, t);
        }
        @Override public void setAlpha(int a) { alfa = a; invalidateSelf(); }
        @Override public void setColorFilter(ColorFilter f) { }
        @Override public int getOpacity() { return PixelFormat.TRANSLUCENT; }
    }
}
