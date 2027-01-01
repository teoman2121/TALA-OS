package tr.com.talaos.mobil;

import android.graphics.RectF;
import android.view.*;
import android.widget.*;
import java.util.*;

/** Açık klasör: ikonunun yerinden büyüyen 3×3'lük cam panel; Uygulama Arşivi kümeleri de böyle açılır */
final class Klasor extends FrameLayout {
    private final Ev ev;
    final Duzen.Y o; /* null: arşiv kümesi, düzenlenmez */
    private final FrameLayout panel;
    private final TextView baslik;
    private final List<Oge> ikonlar = new ArrayList<>();
    private final Kaynak kaynak;
    private final RectF kr = new RectF();
    private final Yay yay = new Yay(0.4f, 0.86f, 0, this::t);
    private LinearLayout nokta;

    Klasor(Ev ev, Duzen.Y o, String ad, List<String> ic, Kaynak k) {
        super(ev);
        this.ev = ev;
        this.o = o;
        kaynak = k;
        baslik = Ui.tek(Ui.ortala(Ui.yazi(ev, ad, 34, Ui.M, -1)));
        addView(baslik, Ui.fp(-1, 60, Gravity.TOP, 30, 0, 30, 0));
        panel = new FrameLayout(ev);
        panel.setBackground(new Duvar.Cam(panel, 38, Ui.koyu ? 0x66303036 : 0x59F2F2F7));
        panel.setClickable(true);
        List<Uygulamalar.U> l = new ArrayList<>();
        for (String s : ic) { Uygulamalar.U u = Uygulamalar.harita.get(s); if (u != null) l.add(u); }
        if (o != null) {
            Sayfali s = new Sayfali(ev);
            for (int i = 0; i < Math.max(1, l.size()); i += 9) s.addView(izgara(l.subList(Math.min(i, l.size()), Math.min(l.size(), i + 9)), 3));
            panel.addView(s, new LayoutParams(-1, -1));
            if (s.getChildCount() > 1) {
                nokta = Ui.yatay(ev);
                for (int i = 0; i < s.getChildCount(); i++) nokta.addView(new View(ev), Ui.lp(7, 7, 4, 0, 4, 0));
                addView(nokta, Ui.fp(-2, 20, Gravity.TOP | Gravity.CENTER_HORIZONTAL));
                s.dinle = x -> { for (int i = 0; i < nokta.getChildCount(); i++) nokta.getChildAt(i).setBackground(Ui.kutu(i == Math.round(x) ? 0xFFFFFFFF : 0x66FFFFFF, 4)); };
                s.dinle.oldu(0);
            } else s.kilitli = true;
            baslik.setOnClickListener(v -> Ui.girdi(ev, "Klasör Adı", "Ad", o.k, "Bitti", a -> { o.k = a; baslik.setText(a); ev.duzenDegisti(); }));
        } else {
            ScrollView s = new ScrollView(ev);
            s.setVerticalScrollBarEnabled(false);
            s.addView(izgara(l, 3));
            panel.addView(s, new LayoutParams(-1, -1));
        }
        addView(panel);
        setOnClickListener(v -> ev.klasorKapat());
        setAlpha(1);
    }
    private ViewGroup izgara(List<Uygulamalar.U> l, int sut) {
        ViewGroup g = new ViewGroup(ev) {
            @Override protected void onMeasure(int w, int h) {
                int gen = MeasureSpec.getSize(w), cw = (gen - Ui.dp(22)) / sut, ch = Math.round(ev.hucreH);
                int sat = Math.max(3, (getChildCount() + sut - 1) / sut);
                if (o != null) ch = (MeasureSpec.getSize(h) - Ui.dp(20)) / 3;
                for (int i = 0; i < getChildCount(); i++) getChildAt(i).measure(MeasureSpec.makeMeasureSpec(cw, MeasureSpec.EXACTLY), MeasureSpec.makeMeasureSpec(ch, MeasureSpec.EXACTLY));
                setMeasuredDimension(gen, o != null ? MeasureSpec.getSize(h) : sat * ch + Ui.dp(20));
            }
            @Override protected void onLayout(boolean d, int a, int b, int c, int e) { for (int i = 0; i < getChildCount(); i++) { View v = getChildAt(i); int x = Ui.dp(11) + i % sut * v.getMeasuredWidth(), y = Ui.dp(10) + i / sut * v.getMeasuredHeight(); v.layout(x, y, x + v.getMeasuredWidth(), y + v.getMeasuredHeight()); } }
        };
        g.setClipChildren(false);
        for (Uygulamalar.U u : l) {
            Oge q = new Oge(ev, 60, true).uygulama(u);
            if (o != null) { Duzen.Y y = new Duzen.Y('u', u.kimlik); q.y = y; ev.baglan(q, y); q.duzen(ev.duzende()); } else ev.baglanArsiv(q);
            ikonlar.add(q);
            g.addView(q);
        }
        return g;
    }
    @Override protected void onMeasure(int w, int h) {
        int W = MeasureSpec.getSize(w), H = MeasureSpec.getSize(h), pw = Math.min(W - Ui.dp(64), Ui.dp(336)), ph = o != null ? Math.round(pw * 1.03f) : Math.min(H - Ui.dp(300), Math.round(Math.max(3, Math.min(5, (ikonlar.size() + 2) / 3)) * ev.hucreH) + Ui.dp(20));
        panel.setLayoutParams(new LayoutParams(pw, ph, Gravity.TOP | Gravity.LEFT));
        LayoutParams b = (LayoutParams) baslik.getLayoutParams();
        b.topMargin = (H - ph) / 2 - Ui.dp(92);
        if (nokta != null) ((LayoutParams) nokta.getLayoutParams()).topMargin = (H - ph) / 2 - Ui.dp(20) + ph + Ui.dp(10);
        super.onMeasure(w, h);
    }
    @Override protected void onLayout(boolean d, int l, int t, int r, int b) { super.onLayout(d, l, t, r, b); int x = (r - l - panel.getMeasuredWidth()) / 2, y = (b - t - panel.getMeasuredHeight()) / 2 - Ui.dp(20); panel.layout(x, y, x + panel.getMeasuredWidth(), y + panel.getMeasuredHeight()); if (d) t(yay.x); }
    private void t(float x) {
        if (panel.getWidth() == 0) return;
        float s = Ui.ara(kr.width() / panel.getWidth(), 1, x), e = Ui.sinir(x, 0, 1);
        panel.setPivotX(0);
        panel.setPivotY(0);
        panel.setScaleX(s);
        panel.setScaleY(s);
        panel.setTranslationX((1 - x) * (kr.left - panel.getLeft()));
        panel.setTranslationY((1 - x) * (kr.top - panel.getTop()));
        baslik.setAlpha(Ui.sinir(x * 2 - 1, 0, 1));
        if (nokta != null) nokta.setAlpha(baslik.getAlpha());
        ev.klasorDerinlik(e);
    }
    void ac() {
        if (!kaynak.yer(kr)) kr.set(getWidth() / 2f - 1, getHeight() / 2f - 1, getWidth() / 2f + 1, getHeight() / 2f + 1);
        kaynak.gizle(true);
        post(() -> { t(0); yay.git(1, null); });
    }
    void kapat(Runnable r) { setClickable(false); panel.setClickable(false); yay.git(0, () -> { kaynak.gizle(false); ev.klasorDerinlik(0); r.run(); }); }
    boolean icinde(float x, float y) { return x > panel.getLeft() && x < panel.getRight() && y > panel.getTop() && y < panel.getBottom(); }
    void duzen(boolean v) { for (Oge g : ikonlar) g.duzen(v); }
    Oge bul(String kimlik) { for (Oge g : ikonlar) if (g.u != null && g.u.kimlik.equals(kimlik)) return g; return null; }
}
