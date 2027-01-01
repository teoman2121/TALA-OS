package tr.com.talaos.mobil;

import android.animation.ValueAnimator;
import android.view.*;
import android.widget.*;

/** Sola kaydırınca altından renkli düğmesi ("Sil") çıkan liste satırı; sonuna dek kaydırınca doğrudan uygulanır */
final class Kayar extends FrameLayout {
    private static Kayar acik;
    private final View on;
    private final TextView ad;
    private final Runnable r;
    private final Yay yay = new Yay(0.36f, 0.92f, 0, this::konum);
    private final int esik;
    private float ix, iy, ilk;
    private boolean suruk, tam;
    private VelocityTracker hiz;
    Kayar(Taban a, View on, int zemin, String dugme, int renk, Runnable r) {
        super(a);
        this.on = on;
        this.r = r;
        esik = ViewConfiguration.get(a).getScaledTouchSlop();
        setBackgroundColor(renk);
        ad = Ui.ortala(Ui.yazi(a, Dil.c(dugme), 17, Ui.R, -1));
        ad.setOnClickListener(v -> uygula());
        addView(ad, Ui.fp(-2, -1, Gravity.LEFT));
        Ui.ic(ad, 18, 0, 18, 0);
        on.setBackground(Ui.satirZemin(zemin));
        addView(on, new LayoutParams(-1, -2));
    }
    private int yon() { return Dil.sagdan() ? -1 : 1; }
    /** x: açılan genişlik (piksel, pozitif) */
    private void konum(float x) {
        on.setTranslationX(-x * yon());
        float w = ad.getWidth(), kay = tam || x < w ? x : w; /* sonuna yaklaşınca düğme satırın kenarına yapışır */
        ad.setTranslationX(yon() > 0 ? getWidth() - kay : kay - w);
    }
    private void uygula() {
        yay.git(getWidth(), 0, null);
        int h = getHeight();
        ValueAnimator v = ValueAnimator.ofFloat(1, 0);
        v.setDuration(Ui.sure(260));
        v.setStartDelay(Ui.sure(90));
        v.setInterpolator(Ui.EGRI);
        v.addUpdateListener(q -> { getLayoutParams().height = Math.max(1, (int) (h * (float) q.getAnimatedValue())); requestLayout(); });
        v.addListener(new android.animation.AnimatorListenerAdapter() { @Override public void onAnimationEnd(android.animation.Animator q) { r.run(); } });
        v.start();
        acik = null;
    }
    private void kapa() { yay.git(0, null); if (acik == this) acik = null; }
    @Override public boolean onInterceptTouchEvent(MotionEvent e) {
        switch (e.getActionMasked()) {
            case MotionEvent.ACTION_DOWN:
                ix = e.getX(); iy = e.getY(); suruk = false; ilk = yay.x;
                if (acik != null && acik != this) { acik.kapa(); }
                if (acik == this && (yon() > 0 ? ix < getWidth() - yay.x : ix > yay.x)) { kapa(); suruk = false; return true; }
                return false;
            case MotionEvent.ACTION_MOVE: {
                float dx = (e.getX() - ix) * yon(), dy = Math.abs(e.getY() - iy);
                if (Math.abs(dx) < esik || Math.abs(dx) < dy * 1.2f || dx > 0 && ilk == 0) return false;
                suruk = true;
                ix = e.getX();
                hiz = VelocityTracker.obtain();
                getParent().requestDisallowInterceptTouchEvent(true);
                on.setPressed(false);
                return true;
            }
            default: return false;
        }
    }
    @Override public boolean onTouchEvent(MotionEvent e) {
        if (!suruk) return true;
        hiz.addMovement(e);
        float x = Math.max(0, ilk - (e.getX() - ix) * yon()), w = getWidth();
        boolean t = x > w * 0.56f;
        if (t != tam) { tam = t; performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY); }
        if (e.getActionMasked() == MotionEvent.ACTION_MOVE) { yay.dur(); yay.x = x; konum(x); }
        else if (e.getActionMasked() == MotionEvent.ACTION_UP || e.getActionMasked() == MotionEvent.ACTION_CANCEL) {
            hiz.computeCurrentVelocity(1000);
            float v = -hiz.getXVelocity() * yon();
            hiz.recycle();
            suruk = false;
            if (tam) { uygula(); return true; }
            boolean ac = v > Ui.dp(250) || v > -Ui.dp(250) && x > ad.getWidth() * 0.5f;
            if (ac) { acik = this; yay.git(ad.getWidth(), v, null); } else { yay.git(0, v, null); if (acik == this) acik = null; }
        }
        return true;
    }
}
