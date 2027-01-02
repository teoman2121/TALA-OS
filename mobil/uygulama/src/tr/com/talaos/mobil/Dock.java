package tr.com.talaos.mobil;

import android.graphics.RectF;
import android.view.*;
import java.util.*;

/** Ekranın altındaki Dock: en çok dört öğe, adları yazılmaz */
final class Dock extends ViewGroup {
    private final Ev ev;
    final Map<Duzen.Y, Oge> gor = new IdentityHashMap<>();
    private final Map<View, Float> eski = new HashMap<>();
    Duzen.Y gizli;
    Dock(Ev ev) { super(ev); this.ev = ev; setClipChildren(false); setLayoutDirection(LAYOUT_DIRECTION_LTR); zemin(); }
    void zemin() { setBackground(new Duvar.Cam(this, 36, Ui.koyu ? 0x4D1C1C1E : 0x59FFFFFF)); }
    void yerlestir(boolean hareketli) {
        List<Duzen.Y> l = ev.duzen.dock;
        for (Iterator<Map.Entry<Duzen.Y, Oge>> i = gor.entrySet().iterator(); i.hasNext();) { Map.Entry<Duzen.Y, Oge> e = i.next(); boolean var = false; for (Duzen.Y o : l) var |= o == e.getKey(); if (!var) { removeView(e.getValue()); i.remove(); } }
        eski.clear();
        if (hareketli) for (View v : gor.values()) eski.put(v, v.getLeft() + v.getTranslationX());
        for (Duzen.Y o : l) {
            if (o.t == 'u' && !Uygulamalar.harita.containsKey(o.k)) continue;
            Oge g = gor.get(o);
            if (g == null) { g = new Oge(ev, Ev.IKON, false); g.duvarda = true; g.ata(o); ev.baglan(g, o); gor.put(o, g); addView(g); if (ev.duzende()) g.duzen(true); }
            g.setVisibility(o == gizli ? INVISIBLE : VISIBLE);
        }
        requestLayout();
        invalidate();
    }
    private List<Duzen.Y> gorunen() { List<Duzen.Y> l = new ArrayList<>(); for (Duzen.Y o : ev.duzen.dock) if (gor.containsKey(o)) l.add(o); return l; }
    void duzen(boolean v) { for (Oge g : gor.values()) g.duzen(v); }
    void yenile() { for (Oge g : gor.values()) g.yenile(); }
    /** ekran x'ine göre bırakılacağı sıra */
    int sira(float x) { int n = gorunen().size(); float w = ev.hucreW, sol = getLeft() + (getWidth() - n * w) / 2; return (int) Ui.sinir(Math.round((x - sol) / w - 0.5f), 0, Math.max(0, n - 1)); }
    /** n öğelik Dock'ta i. ikonun ekrandaki yeri */
    void yer(int i, int n, RectF r) { float w = ev.hucreW, x = getLeft() + (getWidth() - n * w) / 2 + i * w, b = Ui.dpf(Ev.IKON); r.left = x + (w - b) / 2; r.top = getTop() + (getHeight() - b) / 2f; r.right = r.left + b; r.bottom = r.top + b; }
    @Override protected void onMeasure(int w, int h) { setMeasuredDimension(MeasureSpec.getSize(w), MeasureSpec.getSize(h)); for (Oge g : gor.values()) g.measure(MeasureSpec.makeMeasureSpec(Math.round(ev.hucreW), MeasureSpec.EXACTLY), MeasureSpec.makeMeasureSpec(getMeasuredHeight(), MeasureSpec.EXACTLY)); }
    @Override protected void onLayout(boolean d, int l, int t, int r, int b) {
        List<Duzen.Y> g = gorunen();
        float w = ev.hucreW, x0 = (r - l - g.size() * w) / 2;
        for (int i = 0; i < g.size(); i++) {
            Oge o = gor.get(g.get(i));
            int x = Math.round(x0 + i * w);
            o.layout(x, 0, x + o.getMeasuredWidth(), b - t);
            Float e = eski.get(o);
            if (e != null && Math.abs(e - x) > 1) { o.setTranslationX(e - x); o.animate().translationX(0).setDuration(Ui.sure(420)).setInterpolator(Ui.EGRI); } else if (e == null) o.setTranslationX(0);
        }
        eski.clear();
    }
}
