package tr.com.talaos.mobil;

import android.animation.ObjectAnimator;
import android.animation.ValueAnimator;
import android.content.Context;
import android.graphics.*;
import android.text.TextPaint;
import android.text.TextUtils;
import android.view.View;
import java.util.List;

/** Ana ekran, Dock, klasör ve Uygulama Arşivi'ndeki ikon (ya da klasör) ve altındaki ad */
final class Oge extends View implements Kaynak {
    static final float ETIKET = 19; /* ikonun altındaki ad için ayrılan boy, dp */
    final float boy;
    final boolean adli;
    Uygulamalar.U u;
    Duzen.Y y;
    int rozet;
    private Ikonlar.R r;
    private Bitmap[] mini;
    private String ad = "", sigan = "";
    private int siganW = -1;
    private boolean gizli, duzen;
    /** duvar kâğıdının hemen üstünde (ana ekran, Dock): cam görünümünde arkasını gerçekten gösterir */
    boolean duvarda;
    private float klasorlenme, etiket = 1;
    private ObjectAnimator tit;
    private final Path kose = new Path();
    private final RectF yer = new RectF();
    private static final Paint P = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG);
    private static final TextPaint T = new TextPaint(Paint.ANTI_ALIAS_FLAG), N = new TextPaint(Paint.ANTI_ALIAS_FLAG);

    Oge(Context c, float boyDp, boolean adli) {
        super(c);
        boy = Ui.dpf(boyDp);
        this.adli = adli;
        setClickable(true);
        setHapticFeedbackEnabled(true);
        setAccessibilityDelegate(new Ui.DugmeErisim());
        Kose.yol(kose, 0, 0, boy, boy, boy * Kose.IKON);
        T.setTypeface(Ui.R);
        T.setTextSize(Ui.dpf(12));
        T.setTextAlign(Paint.Align.CENTER);
        T.setColor(-1);
        T.setShadowLayer(Ui.dpf(2), 0, Ui.dpf(0.6f), 0x80000000);
        N.setTypeface(Ui.R);
        N.setTextSize(Ui.dpf(16));
        N.setTextAlign(Paint.Align.CENTER);
        N.setColor(-1);
    }
    Oge uygulama(Uygulamalar.U u) {
        if (this.u != u) r = null;
        this.u = u;
        mini = null;
        ad = u.ad();
        siganW = -1;
        rozet = Bildirimler.say(u.paket);
        setContentDescription(rozet > 0 ? ad + ", " + Dil.f("%d bildirim", rozet) : ad);
        Ikonlar.iste(getContext(), u, g -> { if (this.u == u) { r = g; invalidate(); } });
        invalidate();
        return this;
    }
    Oge klasor(Duzen.Y o) {
        u = null;
        r = null;
        ad = o.k;
        siganW = -1;
        rozet = 0;
        mini = new Bitmap[9];
        int n = 0;
        for (String k : o.ic) {
            Uygulamalar.U a = Uygulamalar.harita.get(k);
            if (a == null) continue;
            rozet += Bildirimler.say(a.paket);
            if (n < 9) { int i = n++; Bitmap[] m = mini; Ikonlar.iste(getContext(), a, g -> { m[i] = g.kesik; invalidate(); }); }
        }
        setContentDescription(Dil.f("%s klasörü", ad));
        invalidate();
        return this;
    }
    void ata(Duzen.Y o) { y = o; if (o.t == 'k') klasor(o); else { Uygulamalar.U a = Uygulamalar.harita.get(o.k); if (a != null) uygulama(a); } }
    void yenile() { if (y != null) ata(y); else if (u != null) uygulama(u); }
    Uygulamalar.U uyg() { return u; }
    void canli(Ikonlar.R g) { r = g; invalidate(); }
    boolean klasorMu() { return mini != null; }
    Bitmap kesik() { return r == null ? null : r.kesik; }

    static float ust(float h, float boy) { return Math.max(0, (h - boy - Ui.dpf(ETIKET)) / 2); }
    private float ikonUst() { return adli ? ust(getHeight(), boy) : (getHeight() - boy) / 2; }
    private float ikonSol() { return (getWidth() - boy) / 2; }

    /* ---- düzenleme kipi ---- */
    void duzen(boolean v) {
        if (duzen == v) return;
        duzen = v;
        titret(this, v);
        invalidate();
    }
    /** ikonların titremesi; her biri başka hızda ve başka anda */
    static void titret(View g, boolean v) {
        Object o = g.getTag();
        if (o instanceof ObjectAnimator) { ((ObjectAnimator) o).cancel(); g.setTag(null); }
        g.setRotation(0);
        if (!v || Ui.hareketAz()) return;
        int h = g.hashCode();
        float a = g instanceof Arac ? 0.6f : 1.7f;
        ObjectAnimator t = ObjectAnimator.ofFloat(g, ROTATION, -a, a);
        t.setDuration(118 + (h & 31));
        t.setRepeatCount(ValueAnimator.INFINITE);
        t.setRepeatMode(ValueAnimator.REVERSE);
        t.setInterpolator(Ui.ICDIS);
        t.start();
        t.setCurrentPlayTime((h >> 6 & 7) * 30L);
        g.setTag(t);
    }
    boolean eksiMi(float x, float yy) { return duzen && x < ikonSol() + Ui.dp(20) && yy < ikonUst() + Ui.dp(20); }
    /** üstüne bırakılınca klasör olacağını gösterir */
    void klasorlen(float v) { klasorlenme = v; invalidate(); }

    /* ---- Kaynak ---- */
    @Override public boolean yer(RectF q) { if (!isAttachedToWindow() || getWidth() == 0) return false; Ui.yer(this, q); q.left += ikonSol(); q.top += ikonUst(); q.right = q.left + boy; q.bottom = q.top + boy; return true; }
    @Override public float kose() { return boy * Kose.IKON; }
    @Override public Bitmap resim() {
        if (mini != null) { Bitmap b = Bitmap.createBitmap(Math.round(boy), Math.round(boy), Bitmap.Config.ARGB_8888); Canvas c = new Canvas(b); c.drawColor(Ui.koyu ? 0xFF3A3A3E : 0xFFB9BBC6); klasorCiz(c, boy); return b; }
        if (u != null && u.kimlik.equals("saat")) { Bitmap b = Bitmap.createBitmap(Ikonlar.N, Ikonlar.N, Bitmap.Config.ARGB_8888); Ikonlar.saatCiz(new Canvas(b), Ikonlar.N, Ikonlar.kip(), Ikonlar.ton(), true); return b; }
        return r == null ? null : r.tam;
    }
    @Override public void gizle(boolean v) { gizli = v; invalidate(); }
    /** öne çıkarılacak görüntü: yalnızca ikon, köşeli */
    Bitmap gorunum() {
        int n = Math.round(boy);
        Bitmap b = Bitmap.createBitmap(n, n, Bitmap.Config.ARGB_8888);
        Canvas c = new Canvas(b);
        ikonCiz(c);
        return b;
    }

    private void klasorCiz(Canvas c, float n) {
        float pay = n * 0.135f, m = n * 0.212f, ara = n * 0.047f;
        for (int i = 0; i < 9; i++) if (mini[i] != null) { float x = pay + i % 3 * (m + ara), yy = pay + i / 3 * (m + ara); yer.set(x, yy, x + m, yy + m); c.drawBitmap(mini[i], null, yer, P); }
    }
    private Bitmap saatHam, saat;
    private long saatAni;
    private final Paint saatP = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG);
    private Bitmap saatResmi() {
        int n = Math.round(boy), kip = Ikonlar.kip(), ton = Ikonlar.ton();
        long an = (System.currentTimeMillis() / 1000) * 31 + kip * 7L + ton;
        if (saat != null && saat.getWidth() == n && an == saatAni) return saat;
        if (saat == null || saat.getWidth() != n) {
            saatHam = Bitmap.createBitmap(n, n, Bitmap.Config.ARGB_8888);
            saat = Bitmap.createBitmap(n, n, Bitmap.Config.ARGB_8888);
        }
        saatAni = an;
        saatHam.eraseColor(0);
        Ikonlar.saatCiz(new Canvas(saatHam), n, kip == 3 ? 1 : kip, kip == 3 ? 0 : ton, true);
        saatP.setShader(new BitmapShader(kip == 3 ? Ikonlar.camla(saatHam, !duvarda) : saatHam, Shader.TileMode.CLAMP, Shader.TileMode.CLAMP));
        saat.eraseColor(0);
        new Canvas(saat).drawPath(Kose.yol(new Path(), 0, 0, n, n, n * Kose.IKON), saatP);
        return saat;
    }
    private void ikonCiz(Canvas c) {
        if (mini != null || klasorlenme > 0) {
            P.setColor(SiviCam.acik ? 0x1CFFFFFF : Ui.koyu ? 0x80404046 : 0x66F2F2F7);
            c.save();
            float s = mini != null ? 1 + 0.12f * klasorlenme : 0.85f + 0.3f * klasorlenme;
            c.scale(s, s, boy / 2, boy / 2);
            c.drawPath(kose, P);
            P.setColor(-1);
            if (SiviCam.acik) SiviCam.kenar(c, kose, boy, boy, 255);
            if (mini != null) klasorCiz(c, boy);
            c.restore();
            if (mini != null) return;
        }
        float s = 1 - 0.62f * klasorlenme;
        c.save();
        c.scale(s, s, boy * 0.5f, boy * 0.5f);
        if (r != null && r.isaret != null && duvarda && klasorlenme == 0) {
            Ui.yer(this, yer);
            if (SiviCam.ikon(c, kose, boy, yer.left + ikonSol(), yer.top + ikonUst())) {
                yer.set(0, 0, boy, boy);
                c.drawBitmap(u != null && u.kimlik.equals("saat") ? saatResmi() : r.isaret, null, yer, P);
                c.restore();
                return;
            }
        }
        if (u != null && u.kimlik.equals("saat") && c.isHardwareAccelerated() && !(duvarda && Ikonlar.kip() == 3)) { yer.set(0, 0, boy, boy); c.drawBitmap(saatResmi(), null, yer, P); }
        else if (r != null) { yer.set(0, 0, boy, boy); c.drawBitmap(r.kesik, null, yer, P); }
        c.restore();
    }
    @Override protected void onDraw(Canvas c) {
        float x = ikonSol(), t = ikonUst();
        if (!gizli) {
            c.save();
            c.translate(x, t);
            ikonCiz(c);
            if (isPressed() && !duzen) { P.setColor(0x52000000); c.drawPath(kose, P); P.setColor(-1); }
            c.restore();
            if (duzen && y != null) {
                float q = x + Ui.dpf(3), w = t + Ui.dpf(3);
                P.setColor(Ui.koyu ? 0xF26E6E73 : 0xF2D6D6DB);
                c.drawCircle(q, w, Ui.dpf(12), P);
                P.setColor(Ui.koyu ? 0xFFFFFFFF : 0xFF1C1C1E);
                P.setStrokeWidth(Ui.dpf(2));
                P.setStrokeCap(Paint.Cap.ROUND);
                c.drawLine(q - Ui.dpf(5), w, q + Ui.dpf(5), w, P);
                P.setColor(-1);
            } else if (rozet > 0 && !duzen) {
                String s = rozet > 999 ? "999+" : "" + rozet;
                float g = Math.max(Ui.dpf(24), N.measureText(s) + Ui.dpf(13)), sag = x + boy + Ui.dpf(9), ust = t - Ui.dpf(8);
                P.setColor(0xFFFF3B30);
                c.drawRoundRect(sag - g, ust, sag, ust + Ui.dpf(24), Ui.dpf(12), Ui.dpf(12), P);
                P.setColor(-1);
                c.drawText(s, sag - g / 2, ust + Ui.dpf(17.7f), N);
            }
            if (u != null && u.kimlik.equals("saat")) postInvalidateDelayed(1000 - System.currentTimeMillis() % 1000);
        }
        if (!adli) return;
        if (siganW != getWidth()) { siganW = getWidth(); sigan = TextUtils.ellipsize(ad, T, getWidth() + Ui.dp(3), TextUtils.TruncateAt.END).toString(); }
        T.setAlpha((int) (255 * etiket));
        c.drawText(sigan, getWidth() / 2f, t + boy + Ui.dpf(16), T);
    }
    @Override public void setPressed(boolean v) { boolean d = v != isPressed(); super.setPressed(v); if (d) invalidate(); }
    @Override protected void onDetachedFromWindow() { super.onDetachedFromWindow(); if (duzen) { duzen = false; titret(this, false); } }
}
