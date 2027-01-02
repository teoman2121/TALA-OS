package tr.com.talaos.mobil;

import android.content.Context;
import android.graphics.*;
import android.os.*;
import android.provider.Settings;
import android.view.*;
import android.widget.*;

/**
 * Android uygulamasından ana ekrana dönüş. Android kendi geçişini oynatırken üstüne kısa süreliğine bir örtü açılır;
 * orada pencere iOS'taki gibi ikonuna küçülür, dokunuşlar ana ekrana aktarılır. "Diğer uygulamaların üzerinde göster" izni yoksa kullanılmaz.
 */
final class Gecis {
    private static final int EN_AZ = 640; /* Android'in geçişi bitene dek örtü kalır (ms) */
    private final Ev ev;
    private Bitmap ikonlar; /* ana ekranın duvar kâğıtsız görüntüsü */
    private FrameLayout kat;
    Gecis(Ev ev) { this.ev = ev; }
    static boolean izin(Context c) { return Settings.canDrawOverlays(c); }
    /** ana ekran görünmezken çekilir; dönüşte örtüde kullanılır */
    void cek(View govde, View durum) {
        if (!izin(ev) || govde.getWidth() == 0) return;
        if (ikonlar == null || ikonlar.getWidth() != govde.getWidth() || ikonlar.getHeight() != govde.getHeight()) ikonlar = Bitmap.createBitmap(govde.getWidth(), govde.getHeight(), Bitmap.Config.ARGB_8888);
        ikonlar.eraseColor(0);
        try { govde.draw(new Canvas(ikonlar)); } catch (RuntimeException e) { ikonlar = null; }
    }
    void unut() { ikonlar = null; }
    boolean oynuyor() { return kat != null; }
    /** yer: ikonun ekrandaki yeri (null: ortada söner); resim: ikonun tam resmi */
    boolean oynat(RectF yer, float kose, Bitmap resim, int renk) {
        if (!izin(ev) || ikonlar == null || Duvar.resim == null || Ui.hareketAz()) return false;
        bitir();
        int W = ikonlar.getWidth(), H = ikonlar.getHeight();
        FrameLayout k = new FrameLayout(ev) { @Override public boolean dispatchTouchEvent(MotionEvent e) { ev.dokunus(e); return true; } };
        k.setBackgroundColor(0xFF000000);
        ImageView arka = new ImageView(ev), ik = new ImageView(ev);
        arka.setImageBitmap(Duvar.resim);
        ik.setImageBitmap(ikonlar);
        k.addView(arka, new FrameLayout.LayoutParams(-1, -1));
        FrameLayout ikKat = Bulanik.Kat.ekle(k);
        ikKat.addView(ik, new FrameLayout.LayoutParams(-1, -1));
        for (ImageView v : new ImageView[]{arka, ik}) v.setScaleType(ImageView.ScaleType.FIT_XY);
        View ust = new View(ev) { @Override protected void onDraw(Canvas c) { ev.durum.draw(c); } }; /* saat, pil ve ada: örtü kalkınca birden belirmesin */
        ust.setAlpha(0);
        Kart kart = new Kart(W, H, yer, kose, resim, renk, q -> {
            float s = 1 - 0.12f * q;
            ik.setScaleX(s); ik.setScaleY(s);
            arka.setScaleX(1 + 0.1f * q); arka.setScaleY(1 + 0.1f * q);
            Bulanik.yap(ikKat, q * Ui.dpf(12));
            ust.setAlpha(Ui.sinir((0.7f - q) / 0.5f, 0, 1)); /* uygulamanın kendi çubuğu çekilirken gelir */
            ust.invalidate();
        });
        k.addView(kart, new FrameLayout.LayoutParams(-1, -1));
        k.addView(ust, new FrameLayout.LayoutParams(-1, ev.durum.getHeight()));
        WindowManager.LayoutParams p = new WindowManager.LayoutParams(-1, -1, WindowManager.LayoutParams.TYPE_APPLICATION_OVERLAY, WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE | WindowManager.LayoutParams.FLAG_LAYOUT_IN_SCREEN | WindowManager.LayoutParams.FLAG_LAYOUT_NO_LIMITS | WindowManager.LayoutParams.FLAG_HARDWARE_ACCELERATED, PixelFormat.OPAQUE);
        p.width = W;
        p.height = H;
        p.gravity = Gravity.TOP | Gravity.LEFT;
        p.windowAnimations = 0;
        if (Build.VERSION.SDK_INT >= 28) p.layoutInDisplayCutoutMode = Build.VERSION.SDK_INT >= 30 ? WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_ALWAYS : WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
        if (Build.VERSION.SDK_INT >= 30) p.setFitInsetsTypes(0);
        p.setTitle("TALA-OS");
        try { ev.getSystemService(WindowManager.class).addView(k, p); } catch (RuntimeException e) { return false; }
        kat = k;
        long t = SystemClock.uptimeMillis();
        kart.baslat(() -> k.postDelayed(() -> { if (kat == k) bitir(); }, Math.max(16, EN_AZ - (SystemClock.uptimeMillis() - t))));
        return true;
    }
    void bitir() { FrameLayout k = kat; kat = null; if (k != null) try { ev.getSystemService(WindowManager.class).removeViewImmediate(k); } catch (RuntimeException ignored) { } }

    interface Derin { void oldu(float q); }
    /** ikonuna küçülen renkli pencere; hareketi Sahne.kapat ile aynıdır */
    private final class Kart extends View {
        private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG);
        private final Path yol = new Path();
        private final Rect s = new Rect();
        private final RectF d = new RectF(), h = new RectF();
        private final int W, H, renk;
        private final float kose;
        private final Bitmap b;
        private final boolean ortada;
        private final Yaylar y;
        private final Derin der;
        private Runnable bitti;
        Kart(int W, int H, RectF yer, float kose, Bitmap b, int renk, Derin der) {
            super(ev);
            this.W = W; this.H = H; this.kose = kose; this.b = b; this.renk = renk; this.der = der;
            ortada = yer == null || b == null;
            if (ortada) h.set(W * 0.35f, H * 0.35f, W * 0.65f, H * 0.65f); else h.set(yer);
            y = new Yaylar(4, 0.7f, () -> { der.oldu(q()); invalidate(); });
            y.ayar(0, 0.46f, 0.84f); y.ayar(1, 0.46f, 0.84f); y.ayar(2, 0.40f, 0.93f); y.ayar(3, 0.40f, 0.93f);
        }
        private float q() { return Ui.sinir((y.x[2] - h.width()) / Math.max(1, W - h.width()), 0, 1); }
        void baslat(Runnable r) {
            bitti = r;
            y.kur(W / 2f, H / 2f, W, H);
            /* ilk kare çizilince başlar: örtü belirdiğinde hareket baştan görünür */
            getViewTreeObserver().addOnPreDrawListener(new ViewTreeObserver.OnPreDrawListener() { @Override public boolean onPreDraw() { getViewTreeObserver().removeOnPreDrawListener(this); post(() -> y.git(new float[]{h.centerX(), h.centerY(), h.width(), h.height()}, null, bitti)); return true; } });
        }
        @Override protected void onDraw(Canvas c) {
            float q = q(), w = Math.max(1, y.x[2]), e = Math.max(1, y.x[3]), l = y.x[0] - w / 2, t = y.x[1] - e / 2;
            int a = ortada ? (int) (255 * Ui.sinir(q * 3.2f, 0, 1)) : 255;
            c.save();
            c.clipPath(Kose.yol(yol, l, t, l + w, t + e, Ui.ara(ortada ? Ui.dpf(20) : kose, ev.ekranKose, Ui.sinir(q * 1.25f, 0, 1))));
            p.setColor(renk);
            p.setAlpha(a);
            c.drawRect(l, t, l + w, t + e, p);
            float al = ortada ? 0 : Ui.sinir(1 - (q - 0.1f) / 0.55f, 0, 1);
            if (al > 0) {
                p.setColor(-1);
                p.setAlpha((int) (255 * al));
                float ih = w * h.height() / h.width(), u = (e - ih) / 2;
                if (u > 0) {
                    s.set(0, 0, b.getWidth(), 1); d.set(l, t, l + w, t + u + 1); c.drawBitmap(b, s, d, p);
                    s.set(0, b.getHeight() - 1, b.getWidth(), b.getHeight()); d.set(l, t + u + ih - 1, l + w, t + e + 1); c.drawBitmap(b, s, d, p);
                }
                d.set(l, t + u, l + w, t + u + ih);
                c.drawBitmap(b, null, d, p);
            }
            c.restore();
        }
    }
}
