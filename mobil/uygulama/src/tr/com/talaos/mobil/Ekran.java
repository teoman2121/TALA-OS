package tr.com.talaos.mobil;

import android.content.Intent;
import android.view.*;
import android.widget.*;

/** Bir ekran: iOS gezinme çubuğu (kaydırınca küçülen büyük başlık), içerik, isteğe bağlı alt çubuk */
abstract class Ekran {
    Taban a;
    Pencere p;
    View kok;
    LinearLayout cubuk, solda, sagda, altCubuk;
    TextView baslik, orta;
    FrameLayout govde;
    View cizgi;
    boolean gorunur;

    abstract String ad();
    abstract View kur();
    void basla(String alt, Intent i) { }
    void goster() { gorunur = true; }
    void gizle() { gorunur = false; }
    /** true: geri hareketi ekranın içinde kullanıldı */
    boolean geri() { return false; }
    /** siyah zeminli ekran (Saat, Hesap Makinesi ...): yazılar açık */
    boolean koyuZemin() { return false; }
    int zemin() { return koyuZemin() ? 0xFF000000 : Ui.sayfa; }
    int yaziRengi() { return koyuZemin() ? -1 : Ui.yazi; }
    int baslikRengi() { return yaziRengi(); }
    boolean buyukBaslik() { return p.sira(this) == 0 && !ad().isEmpty(); }
    void git(Ekran e) { p.git(e); }
    void git(Ekran e, boolean kay) { p.git(e, kay); }
    void don() { p.don(); }

    View gorunum(Pencere p) {
        this.p = p;
        a = p.a;
        Ui.vurgu = Pencere.renk(p.kimlik);
        LinearLayout l = Ui.dikey(a);
        l.setBackgroundColor(zemin());
        l.setClickable(true);
        kok = l;
        cubuk = Ui.yatay(a);
        solda = Ui.yatay(a);
        if (p.sira(this) > 0) { /* ‹ önceki ekranın adı */
            LinearLayout g = Ui.yatay(a);
            g.addView(Ui.simge(a, Dil.sagdan() ? "right" : "left", 23, Ui.vurgu), Ui.lp(24, 44, 4, 0, 1, 0));
            String s = p.oncekiAd(this);
            g.addView(Ui.tek(Ui.yazi(a, s.length() > 13 || s.isEmpty() ? Dil.c("Geri") : s, 17, Ui.R, Ui.vurgu)));
            g.setContentDescription(Dil.c("Geri"));
            g.setAccessibilityDelegate(new Ui.DugmeErisim());
            g.setOnClickListener(v -> { if (!geri()) don(); });
            solda.addView(Ui.solan(g));
        }
        cubuk.addView(solda, Ui.lp(0, 44, 1));
        orta = Ui.tek(Ui.ortala(Ui.yazi(a, ad(), 17, Ui.S, yaziRengi())));
        cubuk.addView(orta, Ui.lp(0, -2, ad().isEmpty() ? 0 : 1.45f));
        sagda = Ui.yatay(a);
        sagda.setGravity(Gravity.END | Gravity.CENTER_VERTICAL);
        cubuk.addView(sagda, Ui.lp(0, 44, 1));
        Ui.ic(cubuk, 4, 0, 8, 0);
        l.addView(cubuk, Ui.lp(-1, -2));
        cizgi = Ui.cizgi(a);
        cizgi.setAlpha(0);
        l.addView(cizgi, Ui.cizgiLp(0));
        govde = new FrameLayout(a);
        l.addView(govde, Ui.lp(-1, 0, 1));
        boolean buyuk = buyukBaslik();
        baslik = Ui.tek(Ui.yazi(a, ad(), 34, Ui.B, baslikRengi()));
        orta.setAlpha(buyuk ? 0 : 1);
        View ic = kur();
        govde.addView(ic, new FrameLayout.LayoutParams(-1, -1));
        if (buyuk) {
            if (ic instanceof ScrollView) {
                ScrollView s = (ScrollView) ic;
                View v = s.getChildAt(0);
                s.removeView(v);
                LinearLayout k = Ui.dikey(a);
                k.addView(baslik, Ui.lp(-1, -2, 16, 3, 16, 8));
                k.addView(v, Ui.lp(-1, 0, 1));
                s.addView(k, new FrameLayout.LayoutParams(-1, -2));
            } else l.addView(baslik, 2, Ui.lp(-1, -2, 16, 3, 16, 8));
        }
        if (ic instanceof ScrollView) {
            ScrollView s = (ScrollView) ic;
            s.setVerticalScrollBarEnabled(false);
            s.setOnScrollChangeListener((v, x, y, ox, oy) -> kaydi(y, buyuk ? Ui.dp(28) : 0));
        }
        if (altCubuk != null) { l.addView(Ui.cizgi(a), Ui.cizgiLp(0)); l.addView(altCubuk, Ui.lp(-1, -2)); }
        return l;
    }
    /** kaydırınca çubuk opaklaşır, büyük başlık ortaya geçer */
    void kaydi(int y, int ilk) {
        float t = Ui.sinir((y - ilk) / (float) Ui.dp(12), 0, 1);
        if (buyukBaslik()) orta.setAlpha(t);
        cizgi.setAlpha(t);
        cubuk.setBackgroundColor(Ui.karis(zemin(), koyuZemin() || Ui.koyu ? 0xFF161617 : 0xFFF9F9F9, t));
    }
    /** başlık sonradan değişince */
    void adla() { baslik.setText(ad()); orta.setText(ad()); }
    void sag(String simge, String aciklama, Runnable r) { sagda.addView(Ui.simgeDugme(a, simge, Ui.vurgu, aciklama, r), Ui.lp(40, 44)); }
    TextView sagYazi(String s, boolean kalin, Runnable r) { TextView t = Ui.yaziDugme(a, s, kalin, r); sagda.addView(t); return t; }
    /** alttaki araç çubuğu */
    LinearLayout altCubuk() { altCubuk = Ui.yatay(a); altCubuk.setBackgroundColor(koyuZemin() || Ui.koyu ? 0xFF161617 : 0xFFF9F9F9); altCubuk.setMinimumHeight(Ui.dp(49)); return altCubuk; }
    /** sekme çubuğu */
    LinearLayout sekmeler(String[] simge, String[] ad, int secili, Ui.Sira r) {
        LinearLayout l = altCubuk == null ? altCubuk() : altCubuk;
        l.removeAllViews();
        for (int i = 0; i < ad.length; i++) {
            int n = i, c = i == secili ? Ui.vurgu : Ui.gri;
            LinearLayout o = Ui.dikey(a);
            o.setGravity(Gravity.CENTER_HORIZONTAL);
            o.addView(Ui.simge(a, simge[i], 26, c), Ui.lp(-1, 30, 0, 4, 0, 1));
            o.addView(Ui.tek(Ui.ortala(Ui.yazi(a, Dil.c(ad[i]), 10.5f, Ui.M, c))));
            o.setContentDescription(Dil.c(ad[i]));
            o.setSelected(i == secili);
            o.setOnClickListener(v -> r.oldu(n));
            l.addView(o, Ui.lp(0, 49, 1));
        }
        return l;
    }
    void paylar() {
        if (kok == null) return;
        cubuk.setPaddingRelative(cubuk.getPaddingStart(), a.ustPay, cubuk.getPaddingEnd(), 0);
        cubuk.setMinimumHeight(a.ustPay + Ui.dp(44));
        int alt = p.altPay();
        if (altCubuk != null) { altCubuk.setPadding(altCubuk.getPaddingLeft(), 0, altCubuk.getPaddingRight(), alt); altPay(0); } else altPay(alt);
    }
    /** alttaki boşluk; kaydırılan içerik altından geçer */
    void altPay(int b) {
        View v = govde.getChildAt(0);
        if (v instanceof ScrollView || v instanceof AbsListView) ((ViewGroup) v).setClipToPadding(false);
        v.setPadding(v.getPaddingLeft(), v.getPaddingTop(), v.getPaddingRight(), b);
    }
    ScrollView kaydir(View ic) {
        ScrollView s = new ScrollView(a);
        s.setFillViewport(true);
        s.addView(ic, new FrameLayout.LayoutParams(-1, -2));
        return s;
    }
    LinearLayout sayfa() { LinearLayout l = Ui.dikey(a); Ui.ic(l, 16, 0, 16, 32); return l; }
    /** boş durum */
    LinearLayout bos(String simge, String bas, String metin) {
        LinearLayout l = Ui.dikey(a);
        l.setGravity(Gravity.CENTER);
        if (simge != null) l.addView(Ui.simge(a, simge, 46, Ui.gri), Ui.lp(60, 60, 0, 0, 0, 8));
        if (bas != null) l.addView(Ui.ortala(Ui.yazi(a, Dil.c(bas), 22, Ui.B, yaziRengi())), Ui.lp(-2, -2, 30, 0, 30, 5));
        if (metin != null) l.addView(Ui.ortala(Ui.yazi(a, Dil.c(metin), 15, Ui.R, koyuZemin() ? 0x99EBEBF5 : Ui.yazi2)), Ui.lp(-2, -2, 36, 0, 36, 60));
        return l;
    }
}
