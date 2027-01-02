package tr.com.talaos.mobil;

import android.graphics.RectF;
import android.os.Handler;
import android.os.Looper;
import android.view.*;
import java.util.*;

/** Ana ekran sayfaları: solda Bugün, ortada ikon sayfaları, sağda Uygulama Arşivi */
final class Sayfalar extends Sayfali {
    private final Ev ev;
    final Map<Duzen.Y, View> gor = new IdentityHashMap<>();
    private final Map<View, float[]> eski = new HashMap<>();
    final View bugun, kitaplik;
    Duzen.Y gizli; /* sürüklenen öğe yerinde çizilmez */
    private final Handler el = new Handler(Looper.getMainLooper());
    private float ix, iy;
    private boolean duzendeydi;
    private final Runnable bosUzun = this::bosUzun;
    private void bosUzun() { if (!kayiyor && !ev.duzende()) { performHapticFeedback(HapticFeedbackConstants.LONG_PRESS); ev.duzen(true); } }

    Sayfalar(Ev ev, View bugun, View kitaplik) { super(ev); this.ev = ev; this.bugun = bugun; this.kitaplik = kitaplik; addView(bugun); addView(kitaplik); setClipChildren(false); }
    /** ikon sayfası sayısı; düzenlerken sonda bir boş sayfa daha olur */
    int ikonSayfa() { return ev.duzen.sayfa() + (ev.duzende() ? 1 : 0); }
    @Override int enAz() { return ev.duzende() ? 0 : -1; }
    @Override int enCok() { return ev.duzende() ? ikonSayfa() - 1 : ikonSayfa(); }
    @Override void konum(float x) {
        super.konum(x);
        ev.kaydi(x, ikonSayfa());
        if (Ikonlar.kip() == 3) for (Map.Entry<Duzen.Y, View> e : gor.entrySet()) if (Math.abs(e.getKey().s - x) < 1.2f && e.getValue() instanceof Oge) e.getValue().invalidate(); /* cam, altından geçen yeri gösterir */
    }
    boolean ikonda() { return sayfa >= 0 && sayfa < ikonSayfa(); }

    /** düzen değişti: görünümler eşlenir; hareketli ise eski yerinden yenisine kayar */
    void yerlestir(boolean hareketli) {
        Set<Duzen.Y> var = Collections.newSetFromMap(new IdentityHashMap<>());
        var.addAll(ev.duzen.l);
        for (Iterator<Map.Entry<Duzen.Y, View>> i = gor.entrySet().iterator(); i.hasNext();) { Map.Entry<Duzen.Y, View> e = i.next(); if (!var.contains(e.getKey())) { removeView(e.getValue()); i.remove(); } }
        eski.clear();
        if (hareketli) for (View v : gor.values()) eski.put(v, new float[]{v.getLeft() + v.getTranslationX(), v.getTop() + v.getTranslationY()});
        for (Duzen.Y o : ev.duzen.l) {
            if (o.t == 'u' && !Uygulamalar.harita.containsKey(o.k)) { View v = gor.remove(o); if (v != null) removeView(v); continue; }
            View v = gor.get(o);
            if (v == null) {
                if (o.t == 'w') v = new Arac(ev, o.k, o.w, o, Ev.IKON, true); else { Oge g = new Oge(ev, Ev.IKON, true); g.duvarda = true; g.ata(o); v = g; }
                ev.baglan(v, o);
                gor.put(o, v);
                addView(v);
                if (ev.duzende()) titret(v, true);
            } else if (v instanceof Oge && o.t == 'k') ((Oge) v).klasor(o);
            v.setVisibility(o == gizli ? INVISIBLE : VISIBLE);
        }
        requestLayout();
        invalidate();
    }
    static void titret(View v, boolean a) { if (v instanceof Oge) ((Oge) v).duzen(a); else ((Arac) v).duzen(a); }
    void duzen(boolean v) { for (View g : gor.values()) titret(g, v); requestLayout(); if (!v && !yay.calisiyor()) git(sayfa, 0); }
    void yenile() { for (View v : gor.values()) if (v instanceof Oge) ((Oge) v).yenile(); else v.invalidate(); }
    void hucre(int s, int x, int y, int w, int h, RectF r) { float l = s * getWidth() + ev.pay + x * ev.hucreW, t = ev.izgaraUst + y * ev.hucreH; r.set(l, t, l + w * ev.hucreW, t + h * ev.hucreH); }
    @Override protected void onMeasure(int wm, int hm) {
        setMeasuredDimension(MeasureSpec.getSize(wm), MeasureSpec.getSize(hm));
        int a = MeasureSpec.makeMeasureSpec(getMeasuredWidth(), MeasureSpec.EXACTLY), b = MeasureSpec.makeMeasureSpec(getMeasuredHeight(), MeasureSpec.EXACTLY);
        bugun.measure(a, b);
        kitaplik.measure(a, b);
        for (Map.Entry<Duzen.Y, View> e : gor.entrySet()) e.getValue().measure(MeasureSpec.makeMeasureSpec(Math.round(e.getKey().w * ev.hucreW), MeasureSpec.EXACTLY), MeasureSpec.makeMeasureSpec(Math.round(e.getKey().h * ev.hucreH), MeasureSpec.EXACTLY));
    }
    @Override protected void onLayout(boolean d, int l, int t, int r, int b) {
        int w = r - l, n = ikonSayfa();
        bugun.layout(-w, 0, 0, b - t);
        kitaplik.layout(n * w, 0, (n + 1) * w, b - t);
        kitaplik.setVisibility(ev.duzende() ? INVISIBLE : VISIBLE);
        RectF q = new RectF();
        for (Map.Entry<Duzen.Y, View> e : gor.entrySet()) {
            Duzen.Y o = e.getKey();
            View v = e.getValue();
            hucre(o.s, o.x, o.y, o.w, o.h, q);
            int x = Math.round(q.left), y = Math.round(q.top);
            v.layout(x, y, x + v.getMeasuredWidth(), y + v.getMeasuredHeight());
            float[] k = eski.get(v);
            if (k != null && (Math.abs(k[0] - x) > 1 || Math.abs(k[1] - y) > 1)) {
                v.setTranslationX(k[0] - x);
                v.setTranslationY(k[1] - y);
                v.animate().translationX(0).translationY(0).setDuration(Ui.sure(420)).setInterpolator(Ui.EGRI);
            } else if (k == null) { v.setTranslationX(0); v.setTranslationY(0); }
        }
        eski.clear();
        if (!yay.calisiyor() && !kayiyor) { if (sayfa > enCok()) sayfa = enCok(); yay.kur(sayfa); }
    }
    @Override void git(int s, float h) { int e = sayfa; super.git(s, h); if (e != sayfa) performHapticFeedback(HapticFeedbackConstants.CLOCK_TICK); }
    @Override public boolean dispatchTouchEvent(MotionEvent e) {
        int a = e.getActionMasked();
        if (a == MotionEvent.ACTION_DOWN) { ix = e.getX(); iy = e.getY(); }
        else if (a != MotionEvent.ACTION_MOVE || Math.hypot(e.getX() - ix, e.getY() - iy) > Ui.dp(9)) el.removeCallbacks(bosUzun);
        return super.dispatchTouchEvent(e);
    }
    @Override public boolean onTouchEvent(MotionEvent e) {
        if (e.getActionMasked() == MotionEvent.ACTION_DOWN) { duzendeydi = ev.duzende(); if (ikonda()) el.postDelayed(bosUzun, 480); }
        if (e.getActionMasked() == MotionEvent.ACTION_UP && !kayiyor && duzendeydi && ev.duzende() && Math.hypot(e.getX() - ix, e.getY() - iy) < Ui.dp(9)) ev.duzen(false); /* boşluğa dokununca biter */
        return super.onTouchEvent(e);
    }
}
