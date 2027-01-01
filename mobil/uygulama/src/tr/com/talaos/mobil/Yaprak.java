package tr.com.talaos.mobil;

import android.view.*;
import android.widget.*;

/** iOS sayfası: alttan gelir, arkadaki ekran küçülüp geriye çekilir, aşağı sürükleyince kapanır */
final class Yaprak extends FrameLayout {
    private final Taban a;
    private final View arka;
    private final View karart;
    private final LinearLayout kart;
    private final FrameLayout ic;
    private final Yay yay;
    private final float boy;
    private float ix, iy;
    private boolean suruk;
    private VelocityTracker hiz;
    Runnable kapaninca, solIs;
    TextView sag;

    /** boy: 1 tam sayfa, 0,5 yarım; arka: küçülecek ekran (null: küçülmez) */
    Yaprak(Taban a, View arka, String baslik, String solAd, String sagAd, Runnable sagIs, View icerik, float boy) {
        super(a);
        this.a = a;
        this.arka = boy > 0.95f ? arka : null;
        this.boy = boy;
        karart = new View(a);
        karart.setBackgroundColor(0xFF000000);
        karart.setAlpha(0);
        addView(karart, new LayoutParams(-1, -1));
        kart = Ui.dikey(a);
        android.graphics.drawable.GradientDrawable g = Ui.kutu(Ui.koyu ? 0xFF1C1C1E : 0xFFF2F2F7, 0);
        float r = Ui.dpf(11);
        g.setCornerRadii(new float[]{r, r, r, r, 0, 0, 0, 0});
        kart.setBackground(g);
        kart.setClipToOutline(false);
        kart.setClickable(true);
        if (boy < 0.95f) { View t = new View(a); t.setBackground(Ui.kutu(Ui.gri3, 3)); LinearLayout.LayoutParams p = Ui.lp(36, 5, 0, 5, 0, 0); p.gravity = Gravity.CENTER_HORIZONTAL; kart.addView(t, p); }
        if (baslik != null || solAd != null || sagAd != null) {
            FrameLayout c = new FrameLayout(a);
            if (solAd != null) c.addView(Ui.yaziDugme(a, solAd, false, () -> { if (solIs != null) solIs.run(); kapat(null); }), Ui.fp(-2, 44, Gravity.START | Gravity.CENTER_VERTICAL, 8, 0, 0, 0));
            if (baslik != null) c.addView(Ui.tek(Ui.ortala(Ui.yazi(a, Dil.c(baslik), 17, Ui.S, Ui.yazi))), Ui.fp(210, -2, Gravity.CENTER));
            if (sagAd != null) { sag = Ui.yaziDugme(a, sagAd, true, sagIs != null ? sagIs : () -> kapat(null)); c.addView(sag, Ui.fp(-2, 44, Gravity.END | Gravity.CENTER_VERTICAL, 0, 0, 8, 0)); }
            kart.addView(c, Ui.lp(-1, 54));
        }
        ic = new FrameLayout(a);
        ic.addView(icerik, new LayoutParams(-1, -1));
        kart.addView(ic, Ui.lp(-1, 0, 1));
        addView(kart, new LayoutParams(-1, -1));
        karart.setOnClickListener(v -> kapat(null));
        setLayoutDirection(Dil.sagdan() ? LAYOUT_DIRECTION_RTL : LAYOUT_DIRECTION_LTR);
        yay = new Yay(0.42f, 0.94f, 0, this::t);
    }
    private void t(float x) {
        float h = kart.getHeight() == 0 ? a.ustKat().getHeight() : kart.getHeight(), e = Ui.sinir(x, 0, 1);
        kart.setTranslationY((1 - x) * h);
        karart.setAlpha(e * (arka != null ? 0.18f : 0.28f));
        if (arka != null) {
            float s = 1 - 0.075f * e;
            arka.setScaleX(s);
            arka.setScaleY(s);
            arka.setTranslationY(e * (a.ustPay * 0.25f));
        }
    }
    @Override protected void onLayout(boolean d, int l, int t, int r, int b) {
        int h = b - t - getPaddingBottom(), ust = boy > 0.95f ? a.ustPay + Ui.dp(12) : (int) ((b - t) * (1 - boy));
        if (getPaddingBottom() > 0) ust = Math.min(ust, a.ustPay + Ui.dp(12));
        karart.layout(0, 0, r - l, b - t);
        kart.measure(MeasureSpec.makeMeasureSpec(r - l, MeasureSpec.EXACTLY), MeasureSpec.makeMeasureSpec(h - ust, MeasureSpec.EXACTLY));
        kart.layout(0, ust, r - l, h);
    }
    Yaprak ac() {
        if (arka != null) { arka.setPivotX(arka.getWidth() / 2f); arka.setPivotY(0); arka.setClipToOutline(true); arka.setOutlineProvider(new ViewOutlineProvider() { @Override public void getOutline(View v, android.graphics.Outline o) { o.setRoundRect(0, 0, v.getWidth(), v.getHeight() + Ui.dp(40), Ui.dp(12)); } }); }
        kart.setTranslationY(Ui.dp(1200));
        a.katEkle(this, () -> kapat(null));
        post(() -> yay.git(1, null));
        return this;
    }
    void kapat(Runnable r) { kapat(r, 0); }
    private void kapat(Runnable r, float v) {
        Ui.klavye(this, false);
        karart.setOnClickListener(null);
        yay.git(0, v, () -> {
            a.katCikar(this);
            if (arka != null) { arka.setClipToOutline(false); arka.setScaleX(1); arka.setScaleY(1); arka.setTranslationY(0); }
            if (kapaninca != null) kapaninca.run();
            if (r != null) r.run();
        });
    }
    /** içerik en üstteyken aşağı sürükleme sayfayı kapatır */
    private static boolean kayabilir(View v, float x, float y) {
        if (v.canScrollVertically(-1)) return true;
        if (v instanceof ViewGroup) for (int i = ((ViewGroup) v).getChildCount() - 1; i >= 0; i--) {
            View c = ((ViewGroup) v).getChildAt(i);
            float cx = x + v.getScrollX() - c.getLeft(), cy = y + v.getScrollY() - c.getTop();
            if (cx >= 0 && cy >= 0 && cx < c.getWidth() && cy < c.getHeight() && c.getVisibility() == VISIBLE) return kayabilir(c, cx, cy);
        }
        return false;
    }
    @Override public boolean onInterceptTouchEvent(MotionEvent e) {
        if (e.getActionMasked() == MotionEvent.ACTION_DOWN) { ix = e.getX(); iy = e.getY(); suruk = false; return false; }
        if (e.getActionMasked() != MotionEvent.ACTION_MOVE || iy < kart.getTop()) return false;
        float dx = e.getX() - ix, dy = e.getY() - iy;
        if (dy < Ui.dp(7) || dy < Math.abs(dx) * 1.3f || kayabilir(kart, ix, iy - kart.getTop())) return false;
        suruk = true;
        iy = e.getY();
        yay.dur();
        hiz = VelocityTracker.obtain();
        return true;
    }
    @Override public boolean onTouchEvent(MotionEvent e) {
        if (!suruk) return super.onTouchEvent(e);
        hiz.addMovement(e);
        float h = Math.max(1, kart.getHeight()), d = (e.getY() - iy) / h;
        if (e.getActionMasked() == MotionEvent.ACTION_MOVE) { yay.x = 1 - Math.max(0, d); t(yay.x); }
        else if (e.getActionMasked() == MotionEvent.ACTION_UP || e.getActionMasked() == MotionEvent.ACTION_CANCEL) {
            hiz.computeCurrentVelocity(1000);
            float v = -hiz.getYVelocity() / h;
            hiz.recycle();
            suruk = false;
            if (v < -1.1f || d > 0.4f) kapat(null, v); else yay.git(1, v, null);
        }
        return true;
    }
}
