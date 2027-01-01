package tr.com.talaos.mobil;

import android.content.Context;
import android.view.*;

/** Yan yana sayfalar: parmağı izler, bırakınca yayla en yakın sayfaya oturur, uçta lastik gibi direnir */
class Sayfali extends ViewGroup {
    interface Dinle { void oldu(float konum); }
    final Yay yay;
    int sayfa;
    Dinle dinle;
    boolean kilitli;
    private final int esik;
    private float ix, iy, sx, bas;
    boolean kayiyor;
    private VelocityTracker hiz;
    Sayfali(Context c) { super(c); esik = ViewConfiguration.get(c).getScaledTouchSlop(); yay = new Yay(0.37f, 1f, 0, this::konum); setLayoutDirection(LAYOUT_DIRECTION_LTR); }
    int enAz() { return 0; }
    int enCok() { return getChildCount() - 1; }
    void konum(float x) { scrollTo(Math.round(x * getWidth()), 0); if (dinle != null) dinle.oldu(x); }
    void git(int s, float h) { s = Math.max(enAz(), Math.min(enCok(), s)); sayfa = s; yay.git(s, h, null); }
    void kur(int s) { sayfa = Math.max(enAz(), Math.min(enCok(), s)); yay.kur(sayfa); }
    @Override protected void onMeasure(int w, int h) { setMeasuredDimension(MeasureSpec.getSize(w), MeasureSpec.getSize(h)); int a = MeasureSpec.makeMeasureSpec(getMeasuredWidth(), MeasureSpec.EXACTLY), b = MeasureSpec.makeMeasureSpec(getMeasuredHeight(), MeasureSpec.EXACTLY); for (int i = 0; i < getChildCount(); i++) getChildAt(i).measure(a, b); }
    @Override protected void onLayout(boolean d, int l, int t, int r, int b) { for (int i = 0; i < getChildCount(); i++) getChildAt(i).layout(i * (r - l), 0, (i + 1) * (r - l), b - t); if (d && !yay.calisiyor()) yay.kur(sayfa); }
    private boolean yatay(MotionEvent e) { return Math.abs(e.getX() - ix) > esik * 0.8f && Math.abs(e.getX() - ix) > Math.abs(e.getY() - iy); }
    private void kay(MotionEvent e) {
        kayiyor = true;
        sx = e.getX();
        bas = yay.x;
        yay.dur();
        getParent().requestDisallowInterceptTouchEvent(true);
        hiz = VelocityTracker.obtain();
    }
    @Override public boolean onInterceptTouchEvent(MotionEvent e) {
        if (kilitli) return false;
        if (e.getActionMasked() == MotionEvent.ACTION_DOWN) { ix = e.getX(); iy = e.getY(); kayiyor = false; if (yay.calisiyor() && Math.abs(yay.x - yay.hedef) > 0.03f) { kay(e); return true; } return false; }
        if (e.getActionMasked() == MotionEvent.ACTION_MOVE && yatay(e)) { kay(e); return true; }
        return false;
    }
    @Override public boolean onTouchEvent(MotionEvent e) {
        if (kilitli) return false;
        int a = e.getActionMasked();
        if (a == MotionEvent.ACTION_DOWN) return true;
        if (a == MotionEvent.ACTION_MOVE) {
            if (!kayiyor && yatay(e)) kay(e);
            if (!kayiyor) return true;
            hiz.addMovement(e);
            float x = bas + (sx - e.getX()) / Math.max(1, getWidth()), az = enAz(), cok = enCok();
            if (x < az) x = az - lastik(az - x); else if (x > cok) x = cok + lastik(x - cok);
            yay.x = yay.hedef = x;
            konum(x);
            return true;
        }
        if (!kayiyor) return true;
        hiz.addMovement(e);
        hiz.computeCurrentVelocity(1000);
        float v = -hiz.getXVelocity() / Math.max(1, getWidth());
        hiz.recycle();
        kayiyor = false;
        int b = Math.round(bas), s = Math.abs(v) > 0.6f ? (v > 0 ? (int) Math.floor(yay.x) + 1 : (int) Math.ceil(yay.x) - 1) : Math.round(yay.x);
        git(Math.max(b - 1, Math.min(b + 1, s)), v);
        return true;
    }
    static float lastik(float x) { return 1 - 1 / (x * 0.55f + 1); }
    @Override public boolean shouldDelayChildPressedState() { return true; }
}
