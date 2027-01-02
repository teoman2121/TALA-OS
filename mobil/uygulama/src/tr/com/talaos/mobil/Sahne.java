package tr.com.talaos.mobil;

import android.graphics.*;
import android.os.Build;
import android.view.*;
import android.widget.*;

/**
 * iOS pencere hareketleri. Pencere, ikonun yerinden büyür; kapanınca ikonuna döner; alttaki çizgiden sürüklenince parmağı izler.
 * Dört yay (yatay ve dikey merkez, en, boy) her an yarıda kesilip yön değiştirebilir.
 */
final class Sahne extends FrameLayout {
    static final int KAPALI = 0, ACILIYOR = 1, ACIK = 2, KAPANIYOR = 3, SURUK = 4;
    private final Ev ev;
    final FrameLayout kap;
    private final IkonKat ikon;
    private final Yaylar yay = new Yaylar(4, 0.7f, this::uygula);
    Pencere p;
    private Kaynak k;
    private int durum;
    private boolean sahte, ortadan;
    private Runnable bitince;
    private final RectF ik = new RectF();
    private float ikKose, kirpH, kirpR, bx, by;
    private boolean kucuk;
    private final Path yol = new Path();

    Sahne(Ev ev) {
        super(ev);
        this.ev = ev;
        kap = new FrameLayout(ev);
        kap.setVisibility(GONE);
        kap.setOutlineProvider(new ViewOutlineProvider() {
            @Override public void getOutline(View v, Outline o) {
                int h = Math.max(1, Math.round(kirpH));
                if (Build.VERSION.SDK_INT >= 33 && kucuk) o.setPath(Kose.yol(yol, 0, 0, v.getWidth(), kirpH, kirpR)); else o.setRoundRect(0, 0, v.getWidth(), h, kirpR);
            }
        });
        ikon = new IkonKat();
        ikon.setImportantForAccessibility(IMPORTANT_FOR_ACCESSIBILITY_NO);
        addView(kap, new LayoutParams(-1, -1));
    }
    /** ikonun resmi pencerenin ortasında durur; üstü ve altı kenar renkleriyle uzar, böylece pencere baştan ikonun kendisi gibi görünür */
    private final class IkonKat extends View {
        private Bitmap b;
        private final Paint q = new Paint(Paint.FILTER_BITMAP_FLAG);
        private final Rect s = new Rect();
        private final RectF d = new RectF();
        IkonKat() { super(ev); }
        @Override protected void onDraw(Canvas c) {
            if (b == null) return;
            float w = getWidth(), h = w * ik.height() / Math.max(1, ik.width()), u = (kirpH - h) / 2;
            if (u > 0) {
                s.set(0, 0, b.getWidth(), 1); d.set(0, 0, w, u + 1); c.drawBitmap(b, s, d, q);
                s.set(0, b.getHeight() - 1, b.getWidth(), b.getHeight()); d.set(0, u + h - 1, w, kirpH + 1); c.drawBitmap(b, s, d, q);
            }
            d.set(0, u, w, u + h);
            c.drawBitmap(b, null, d, q);
        }
    }
    int durum() { return durum; }
    boolean acik() { return durum != KAPALI; }
    /** pencere ekranı kaplıyor ve girdi alıyor */
    boolean tam() { return durum == ACIK; }
    boolean sahteMi() { return sahte; }
    private int kartRengi;
    int renk() { return kartRengi; }
    /** pencerenin döneceği ikon (o sırada yerinde gizlidir) */
    Kaynak kaynak() { return ev.kaynakBul(p != null ? p.kimlik : null, k); }
    void kaynakGoster(boolean v) { if (k != null) k.gizle(!v); }
    private float ekranKose() { return ev.ekranKose; }

    private void uygula() {
        float W = Math.max(1, getWidth()), cx = yay.x[0], cy = yay.x[1], w = Math.max(1, yay.x[2]), h = Math.max(1, yay.x[3]), s = w / W;
        kap.setPivotX(0);
        kap.setPivotY(0);
        kap.setScaleX(s);
        kap.setScaleY(s);
        kap.setTranslationX(cx - w / 2);
        kap.setTranslationY(cy - h / 2);
        float q = Ui.sinir((w - ik.width()) / Math.max(1, W - ik.width()), 0, 1);
        kirpH = h / s;
        kucuk = q < 0.2f;
        kirpR = Ui.ara(ikKose, ekranKose(), Ui.sinir(q * 1.25f, 0, 1)) / s;
        kap.invalidateOutline();
        float al = ortadan ? 0 : Ui.sinir(1 - (q - 0.05f) / 0.33f, 0, 1);
        ikon.setAlpha(al);
        ikon.setVisibility(al > 0 ? VISIBLE : INVISIBLE);
        if (al > 0) ikon.invalidate();
        kap.setAlpha(ortadan ? Ui.sinir(q * 3.2f, 0, 1) : 1);
        ev.derinlik(durum == KAPALI ? 0 : q);
    }
    private void kaynakKur(Kaynak yeni) {
        if (k != null && k != yeni) k.gizle(false);
        k = yeni;
        ortadan = k == null || !k.yer(ik) || ik.right <= 0 || ik.left >= getWidth() || ik.bottom <= 0 || ik.top >= getHeight();
        if (ortadan) { float w = getWidth() * 0.3f, h = getHeight() * 0.3f; ik.set((getWidth() - w) / 2, (getHeight() - h) / 2, (getWidth() + w) / 2, (getHeight() + h) / 2); ikKose = Ui.dp(20); if (k != null) { k.gizle(false); k = null; } }
        else { ikKose = k.kose(); ikon.b = k.resim(); k.gizle(true); }
        if (ikon.getParent() == null) kap.addView(ikon, new LayoutParams(-1, -1));
        ikon.bringToFront();
    }
    /** yeni: gösterilecek pencere; null: Android uygulaması için renk kartı (sahte) */
    void ac(Pencere yeni, Kaynak kaynak, int renk, Runnable bitti) {
        if (durum == KAPANIYOR && yeni != null && yeni == p) { /* kapanırken yeniden dokunuldu: olduğu yerden geri büyür */
            bitince = bitti;
            durum = ACILIYOR;
            p.goster();
            buyu();
            return;
        }
        if (durum != KAPALI) hemenKapat();
        p = yeni;
        sahte = yeni == null;
        bitince = bitti;
        kap.removeAllViews();
        if (p != null) { ViewGroup e = (ViewGroup) p.kok.getParent(); if (e != null) e.removeView(p.kok); kap.addView(p.kok, new LayoutParams(-1, -1)); kap.setBackgroundColor(Ui.sayfa); }
        else { kartRengi = renk; kap.setBackgroundColor(renk); }
        kaynakKur(kaynak);
        kap.setClipToOutline(true);
        kap.setVisibility(VISIBLE);
        durum = ACILIYOR;
        if (p != null) p.goster();
        yay.kur(ik.centerX(), ik.centerY(), ik.width(), ik.height());
        buyu();
    }
    private void buyu() {
        yay.ayar(0, 0.40f, 0.92f);
        yay.ayar(1, 0.40f, 0.92f);
        yay.ayar(2, 0.42f, 0.95f);
        yay.ayar(3, 0.42f, 0.95f);
        yay.git(new float[]{getWidth() / 2f, getHeight() / 2f, getWidth(), getHeight()}, null, this::acildi);
    }
    private void acildi() {
        durum = ACIK;
        kap.setClipToOutline(false);
        ikon.setVisibility(INVISIBLE);
        ev.kapladi(true);
        Runnable r = bitince;
        bitince = null;
        if (r != null) r.run();
    }
    /** ana ekrana dönüş; hiz null: elde kalan hız */
    void kapat(float[] hiz) {
        if (durum == KAPALI || durum == KAPANIYOR) return;
        ev.kapladi(false);
        if (p != null) { p.gizle(); Ui.klavye(p.kok, false); }
        kaynakKur(ev.kaynakBul(p != null ? p.kimlik : null, k));
        durum = KAPANIYOR;
        kap.setClipToOutline(true);
        yay.ayar(0, 0.46f, 0.84f);
        yay.ayar(1, 0.46f, 0.84f);
        yay.ayar(2, 0.40f, 0.93f);
        yay.ayar(3, 0.40f, 0.93f);
        ev.cubuklar(false);
        yay.git(new float[]{ik.centerX(), ik.centerY(), ik.width(), ik.height()}, hiz, this::kapandi);
    }
    private void kapandi() {
        durum = KAPALI;
        kap.setVisibility(GONE);
        kap.removeAllViews();
        if (k != null) k.gizle(false);
        k = null;
        p = null;
        sahte = false;
        ev.derinlik(0);
        ev.pencereKapandi();
    }
    /** animasyonsuz kapatır (Android uygulaması öne geçtiğinde ya da araya başka pencere girdiğinde) */
    void hemenKapat() { if (durum == KAPALI) return; yay.dur(); if (p != null) p.gizle(); ev.kapladi(false); kapandi(); }
    /** ekran boyu değişti */
    @Override protected void onSizeChanged(int w, int h, int ow, int oh) { super.onSizeChanged(w, h, ow, oh); if (durum == ACIK && ow > 0) post(() -> yay.kur(w / 2f, h / 2f, w, h)); }

    /* ---- alttaki çizgiden sürükleme ---- */
    void tut(float x, float y) {
        ev.kapladi(false);
        if (p != null) Ui.klavye(p.kok, false);
        durum = SURUK;
        kap.setClipToOutline(true);
        bx = x;
        by = y;
        yay.dur();
        Kaynak h = ev.kaynakBul(p != null ? p.kimlik : null, k);
        kaynakKur(h);
    }
    void surukle(float x, float y) {
        float W = getWidth(), H = getHeight(), u = Ui.sinir((by - y) / H, -0.05f, 1), s = 1 - 0.74f * (1 - (float) Math.pow(1 - Math.max(0, u), 1.7f));
        float alt = H + (y - by) * 0.64f;
        yay.x[2] = W * s;
        yay.x[3] = H * s;
        yay.x[0] = W / 2 + (x - bx) * 0.95f;
        yay.x[1] = alt - yay.x[3] / 2;
        uygula();
    }
    /** vx, vy: parmağın hızı (piksel/sn) */
    void birak(float x, float y, float vx, float vy) {
        float u = (by - y) / getHeight();
        if (vy < -Ui.dp(300) || u > 0.2f && vy < Ui.dp(200)) { durum = ACIK; kapat(new float[]{vx * 0.7f, Ui.sinir(vy, -Ui.dp(3200), Ui.dp(600)) * 0.55f, -Math.abs(vy) * 0.25f, -Math.abs(vy) * 0.5f}); }
        else { durum = ACILIYOR; buyu(); }
    }
}
