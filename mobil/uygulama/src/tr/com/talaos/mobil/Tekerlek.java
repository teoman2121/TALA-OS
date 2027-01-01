package tr.com.talaos.mobil;

import android.content.Context;
import android.graphics.*;
import android.os.Bundle;
import android.view.*;
import android.view.accessibility.AccessibilityNodeInfo;
import android.widget.FrameLayout;
import android.widget.LinearLayout;

/** iOS tekerlek seçicisi: silindire sarılı satırlar, savurma ve satıra oturma */
final class Tekerlek extends View {
    private static final float SATIR = 33, ACI = (float) Math.PI / 9;
    private final String[] d;
    private final boolean dongu;
    private final Ui.Sira s;
    private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final int renk;
    private final Paint.Align hiza;
    private float konum, iy, ik;
    private int bildirilen;
    private Yay yay;
    private VelocityTracker hiz;
    Tekerlek(Context c, String[] d, int ilk, boolean dongu, Paint.Align hiza, int renk, Ui.Sira s) {
        super(c);
        this.d = d; this.dongu = dongu; this.s = s; this.renk = renk; this.hiza = hiza;
        konum = bildirilen = ilk;
        p.setTypeface(Ui.R);
        p.setTextSize(Ui.dpf(23));
        p.setTextAlign(hiza);
        setContentDescription(d[ilk]);
    }
    private int sec(float k) { int n = Math.round(k) % d.length; return n < 0 ? n + d.length : n; }
    private void git(float k) {
        konum = k;
        int n = sec(dongu ? k : Ui.sinir(k, 0, d.length - 1));
        if (n != bildirilen) { bildirilen = n; performHapticFeedback(HapticFeedbackConstants.CLOCK_TICK); setContentDescription(d[n]); s.oldu(n); }
        invalidate();
    }
    @Override protected void onMeasure(int w, int h) { setMeasuredDimension(MeasureSpec.getSize(w), Ui.dp(206)); }
    @Override protected void onDraw(Canvas c) {
        float sat = Ui.dpf(SATIR), R = sat / ACI, cy = getHeight() / 2f, x = hiza == Paint.Align.CENTER ? getWidth() / 2f : hiza == Paint.Align.RIGHT ? getWidth() - Ui.dpf(6) : Ui.dpf(6);
        int o = Math.round(konum);
        for (int i = o - 4; i <= o + 4; i++) {
            if (!dongu && (i < 0 || i >= d.length)) continue;
            float a = (i - konum) * ACI, k = (float) Math.cos(a);
            if (k <= 0.06f) continue;
            float u = Math.abs(i - konum);
            p.setColor(renk);
            p.setAlpha((int) (255 * (u < 0.5f ? 1 : Ui.sinir(0.5f * k, 0.1f, 0.5f))));
            c.save();
            c.translate(x, cy + R * (float) Math.sin(a));
            c.scale(0.94f + 0.06f * k, k);
            c.drawText(d[sec(i)], 0, Ui.dpf(8), p);
            c.restore();
        }
    }
    @Override public boolean onTouchEvent(MotionEvent e) {
        float sat = Ui.dpf(SATIR);
        switch (e.getActionMasked()) {
            case MotionEvent.ACTION_DOWN: if (yay != null) yay.dur(); getParent().requestDisallowInterceptTouchEvent(true); iy = e.getY(); ik = konum; hiz = VelocityTracker.obtain(); hiz.addMovement(e); return true;
            case MotionEvent.ACTION_MOVE: {
                hiz.addMovement(e);
                float k = ik - (e.getY() - iy) / sat;
                if (!dongu) k = k < 0 ? k * 0.35f : k > d.length - 1 ? d.length - 1 + (k - d.length + 1) * 0.35f : k;
                git(k);
                return true;
            }
            case MotionEvent.ACTION_UP: case MotionEvent.ACTION_CANCEL: {
                hiz.addMovement(e);
                hiz.computeCurrentVelocity(1000);
                float v = -hiz.getYVelocity() / sat, h;
                hiz.recycle();
                if (Math.abs(e.getY() - iy) < Ui.dp(6)) { h = Math.round(konum + (e.getY() - getHeight() / 2f) / sat); v = 0; } else h = Math.round(konum + v * 0.22f); /* dokunulan satıra da gider */
                if (!dongu) h = Ui.sinir(h, 0, d.length - 1);
                yay = new Yay(Ui.sinir(0.4f + Math.abs(h - konum) * 0.03f, 0.4f, 1.2f), 1, konum, this::git);
                yay.v = v;
                yay.git(h, v, null);
                return true;
            }
            default: return true;
        }
    }
    @Override public CharSequence getAccessibilityClassName() { return "android.widget.NumberPicker"; }
    @Override public void onInitializeAccessibilityNodeInfo(AccessibilityNodeInfo i) { super.onInitializeAccessibilityNodeInfo(i); i.setScrollable(true); i.addAction(AccessibilityNodeInfo.AccessibilityAction.ACTION_SCROLL_FORWARD); i.addAction(AccessibilityNodeInfo.AccessibilityAction.ACTION_SCROLL_BACKWARD); }
    @Override public boolean performAccessibilityAction(int a, Bundle b) { int y = a == AccessibilityNodeInfo.ACTION_SCROLL_FORWARD ? 1 : a == AccessibilityNodeInfo.ACTION_SCROLL_BACKWARD ? -1 : 0; if (y == 0) return super.performAccessibilityAction(a, b); git(dongu ? konum + y : Ui.sinir(konum + y, 0, d.length - 1)); return true; }

    /** tekerlekleri yan yana, ortadaki seçim bandıyla dizer */
    static FrameLayout kutu(Context c, int band, View... v) {
        FrameLayout f = new FrameLayout(c);
        View b = new View(c);
        b.setBackground(Ui.kutu(band, 8));
        f.addView(b, Ui.fp(-1, 34, Gravity.CENTER, 9, 0, 9, 0));
        LinearLayout l = Ui.yatay(c);
        l.setLayoutDirection(View.LAYOUT_DIRECTION_LTR);
        l.setGravity(Gravity.CENTER);
        for (View x : v) l.addView(x, x.getLayoutParams() != null ? x.getLayoutParams() : Ui.lp(74, -2));
        f.addView(l, new FrameLayout.LayoutParams(-1, -2, Gravity.CENTER));
        return f;
    }
    static String[] sayilar(int n, boolean iki) { String[] s = new String[n]; for (int i = 0; i < n; i++) s[i] = iki && i < 10 ? "0" + i : "" + i; return s; }
    interface Zaman { void oldu(int saat, int dk); }
    /** saat seçici; 12 saatlik biçimde ÖÖ/ÖS tekerleği eklenir */
    static View saat(Context c, int s, int dk, boolean koyu, Zaman z) {
        int renk = koyu ? -1 : Ui.yazi, band = koyu ? 0x3D767680 : Ui.alan;
        int[] v = {s, dk};
        Tekerlek d = new Tekerlek(c, sayilar(60, true), dk, true, Paint.Align.CENTER, renk, i -> { v[1] = i; z.oldu(v[0], v[1]); });
        if (Ayar.h24()) return kutu(c, band, new Tekerlek(c, sayilar(24, true), s, true, Paint.Align.CENTER, renk, i -> { v[0] = i; z.oldu(v[0], v[1]); }), d);
        String[] on = new String[12];
        for (int i = 0; i < 12; i++) on[i] = "" + (i == 0 ? 12 : i);
        int[] y = {s % 12, s / 12};
        Runnable r = () -> { v[0] = y[0] + 12 * y[1]; z.oldu(v[0], v[1]); };
        return kutu(c, band, new Tekerlek(c, on, y[0], true, Paint.Align.CENTER, renk, i -> { y[0] = i; r.run(); }), d, new Tekerlek(c, new String[]{Dil.c("ÖÖ"), Dil.c("ÖS")}, y[1], false, Paint.Align.CENTER, renk, i -> { y[1] = i; r.run(); }));
    }
    interface Gun { void oldu(int y, int ay, int g); }
    static View tarih(Context c, int y, int ay, int g, Gun z) {
        int[] v = {y, ay, g};
        String[] yil = new String[201], aylar = new String[12], gun = new String[31];
        for (int i = 0; i < 201; i++) yil[i] = "" + (1900 + i);
        for (int i = 0; i < 12; i++) aylar[i] = Tarih.ay(i);
        for (int i = 0; i < 31; i++) gun[i] = "" + (i + 1);
        Runnable r = () -> z.oldu(v[0], v[1], Math.min(v[2], Tarih.ayUzunlugu(v[0], v[1])));
        Tekerlek a = new Tekerlek(c, aylar, ay, true, Paint.Align.CENTER, Ui.yazi, i -> { v[1] = i; r.run(); });
        a.setLayoutParams(Ui.lp(130, -2));
        return kutu(c, Ui.alan, new Tekerlek(c, gun, g - 1, true, Paint.Align.CENTER, Ui.yazi, i -> { v[2] = i + 1; r.run(); }), a, new Tekerlek(c, yil, Math.max(0, Math.min(200, y - 1900)), false, Paint.Align.CENTER, Ui.yazi, i -> { v[0] = 1900 + i; r.run(); }));
    }
}
