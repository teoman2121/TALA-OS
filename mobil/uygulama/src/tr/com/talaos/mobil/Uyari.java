package tr.com.talaos.mobil;

import android.view.*;
import android.view.inputmethod.EditorInfo;
import android.widget.*;

/** iOS uyarı kutusu, eylem sayfası ve kısa bilgi hapı */
final class Uyari {
    private Uyari() {}

    private static FrameLayout ortu(Taban a, Runnable disari) {
        FrameLayout o = new FrameLayout(a);
        View k = new View(a);
        k.setBackgroundColor(Ui.koyu ? 0x7A000000 : 0x33000000);
        k.setAlpha(0);
        k.animate().alpha(1).setDuration(Ui.sure(220));
        o.addView(k, new FrameLayout.LayoutParams(-1, -1));
        o.setClickable(true);
        if (disari != null) o.setOnClickListener(v -> disari.run());
        o.setLayoutDirection(Dil.sagdan() ? View.LAYOUT_DIRECTION_RTL : View.LAYOUT_DIRECTION_LTR);
        return o;
    }
    private static LinearLayout kutu(Taban a, String baslik, String ileti) {
        LinearLayout l = Ui.dikey(a);
        l.setBackground(Ui.kutu(Ui.koyu ? 0xF5252527 : 0xF8F2F2F3, 14));
        l.setClipToOutline(true);
        l.setClickable(true);
        l.addView(Ui.ortala(Ui.yazi(a, Dil.c(baslik), 17, Ui.S, Ui.yazi)), Ui.lp(-1, -2, 16, 19, 16, ileti == null ? 19 : 2));
        if (ileti != null) {
            TextView t = Ui.ortala(Ui.yazi(a, Dil.c(ileti), 13, Ui.R, Ui.yazi));
            t.setLineSpacing(0, 1.05f);
            ScrollView s = new ScrollView(a);
            s.addView(t);
            LinearLayout.LayoutParams p = Ui.lp(-1, -2, 16, 0, 16, 19);
            p.weight = 1;
            l.addView(s, p);
        }
        return l;
    }
    private static void dugmeler(Taban a, LinearLayout l, String sol, String sag, int renk, Runnable rs, Runnable r) {
        l.addView(Ui.cizgi(a), Ui.cizgiLp(0));
        boolean alta = sol != null && (Dil.c(sol).length() > 15 || Dil.c(sag).length() > 15), sil = renk == Ui.kirmizi;
        LinearLayout d = alta ? Ui.dikey(a) : Ui.yatay(a);
        for (int i = 0; i < 2; i++) {
            boolean s = alta ? i == 0 : i == 1;
            if (!s && sol == null) continue;
            if (d.getChildCount() > 0) d.addView(Ui.cizgi(a), alta ? Ui.cizgiLp(0) : new LinearLayout.LayoutParams(Math.max(1, Ui.dp(0.34f)), Ui.dp(44)));
            TextView t = Ui.ortala(Ui.yazi(a, Dil.c(s ? sag : sol), 17, s != sil ? Ui.S : Ui.R, s ? renk : Ui.mavi)); /* silme uyarısında kalın olan vazgeçmektir */
            t.setBackground(Ui.satirZemin(0));
            t.setAccessibilityDelegate(new Ui.DugmeErisim());
            t.setOnClickListener(v -> (s ? r : rs).run());
            d.addView(t, alta ? Ui.lp(-1, 44) : Ui.lp(0, 44, 1));
        }
        l.addView(d, Ui.lp(-1, -2));
    }
    private static void goster(Taban a, FrameLayout o, View l, Runnable kapat) {
        o.addView(l, Ui.fp(270, -2, Gravity.CENTER, 0, 40, 0, 40));
        a.katEkle(o, kapat);
        l.setAlpha(0);
        new Yay(0.3f, 0.86f, 0, x -> { l.setScaleX(1.16f - 0.16f * x); l.setScaleY(1.16f - 0.16f * x); l.setAlpha(Ui.sinir(x * 1.6f, 0, 1)); }).git(1, null);
    }
    private static void sondur(Taban a, FrameLayout o) { o.setClickable(false); o.animate().alpha(0).setDuration(Ui.sure(180)).withEndAction(() -> a.katCikar(o)); }

    static void sor(Taban a, String baslik, String ileti, String tamam, String vazgec, boolean sil, Runnable r) {
        LinearLayout l = kutu(a, baslik, ileti);
        FrameLayout o = ortu(a, null);
        Runnable kapat = () -> sondur(a, o);
        dugmeler(a, l, vazgec, tamam, sil ? Ui.kirmizi : Ui.mavi, kapat, () -> { kapat.run(); if (r != null) r.run(); });
        goster(a, o, l, kapat);
    }
    /** alt alta düğmeli uyarı; sil: kırmızı yazılacak sıra (-1: yok). Son düğme her zaman Vazgeç'tir. */
    static void sec(Taban a, String baslik, String ileti, String[] ad, int sil, Ui.Sira r) {
        LinearLayout l = kutu(a, baslik, ileti);
        FrameLayout o = ortu(a, null);
        Runnable kapat = () -> sondur(a, o);
        for (int i = 0; i <= ad.length; i++) {
            int n = i;
            boolean v = i == ad.length;
            if (!v && ad[i] == null) continue;
            l.addView(Ui.cizgi(a), Ui.cizgiLp(0));
            TextView t = Ui.ortala(Ui.yazi(a, Dil.c(v ? "Vazgeç" : ad[i]), 17, v ? Ui.S : Ui.R, i == sil ? Ui.kirmizi : Ui.mavi));
            t.setBackground(Ui.satirZemin(0));
            t.setAccessibilityDelegate(new Ui.DugmeErisim());
            t.setOnClickListener(x -> { kapat.run(); if (!v) r.oldu(n); });
            l.addView(t, Ui.lp(-1, 44));
        }
        goster(a, o, l, kapat);
    }
    static void girdi(Taban a, String baslik, String ileti, String ipucu, String deger, String tamam, Ui.Yazili r) {
        LinearLayout l = kutu(a, baslik, ileti);
        EditText e = Ui.alan(a, ipucu, deger);
        e.setTextSize(15);
        e.setBackground(Ui.kutu(Ui.koyu ? 0xFF1C1C1E : 0xFFFFFFFF, 7));
        Ui.ic(e, 8, 0, 8, 0);
        l.addView(e, Ui.lp(-1, 34, 16, -4, 16, 18));
        FrameLayout o = ortu(a, null);
        Runnable kapat = () -> { Ui.klavye(e, false); sondur(a, o); };
        Runnable ok = () -> { String s = e.getText().toString().trim(); if (s.isEmpty()) return; kapat.run(); r.oldu(s); };
        dugmeler(a, l, "Vazgeç", tamam, Ui.mavi, kapat, ok);
        e.setImeOptions(EditorInfo.IME_ACTION_DONE);
        e.setOnEditorActionListener((v, i, k) -> { ok.run(); return true; });
        goster(a, o, l, kapat);
        Ui.klavye(e, true);
    }
    /** alttan gelen eylem sayfası; çok seçenek varsa kaydırılan liste */
    static void secenek(Taban a, String baslik, String[] simgeler, String[] adlar, int secili, Ui.Sira r) {
        int n = 0;
        for (String s : adlar) if (s != null) n++;
        LinearLayout d = Ui.dikey(a), l = Ui.dikey(a);
        Runnable[] kapat = new Runnable[1];
        FrameLayout o = ortu(a, () -> kapat[0].run());
        if (baslik != null) l.addView(Ui.ortala(Ui.yazi(a, baslik, 13, Ui.S, Ui.yazi2)), Ui.lp(-1, -2, 20, 15, 20, 14));
        for (int i = 0; i < adlar.length; i++) {
            if (adlar[i] == null) continue;
            int k = i;
            if (l.getChildCount() > 0) l.addView(Ui.cizgi(a), Ui.cizgiLp(0));
            boolean sil = simgeler != null && "trash".equals(simgeler[i]);
            TextView t = Ui.ortala(Ui.yazi(a, Dil.c(adlar[i]) + (i == secili ? "  ✓" : ""), n > 8 ? 18 : 20, Ui.R, sil ? Ui.kirmizi : Ui.mavi));
            t.setBackground(Ui.satirZemin(0));
            t.setAccessibilityDelegate(new Ui.DugmeErisim());
            t.setOnClickListener(v -> { kapat[0].run(); r.oldu(k); });
            l.addView(t, Ui.lp(-1, n > 8 ? 50 : 57));
        }
        ScrollView s = new ScrollView(a);
        s.setVerticalScrollBarEnabled(false);
        s.addView(l);
        s.setBackground(Ui.kutu(Ui.koyu ? 0xF5252527 : 0xF8F2F2F3, 13));
        s.setClipToOutline(true);
        d.addView(s, n > 8 ? Ui.lp(-1, 440) : Ui.lp(-1, -2));
        TextView v = Ui.ortala(Ui.yazi(a, Dil.c("Vazgeç"), 20, Ui.S, Ui.mavi));
        v.setBackground(Ui.kutu(Ui.koyu ? 0xFF1C1C1E : 0xFFFFFFFF, 13));
        v.setOnClickListener(x -> kapat[0].run());
        Ui.solan(v, 0.7f);
        d.addView(v, Ui.lp(-1, 57, 0, 8, 0, 0));
        FrameLayout.LayoutParams p = Ui.fp(-1, -2, Gravity.BOTTOM, 8, 0, 8, 0);
        p.bottomMargin = Math.max(a.altPay, Ui.dp(10));
        o.addView(d, p);
        Yay y = new Yay(0.36f, 0.92f, 0, x -> d.setTranslationY((1 - x) * (d.getHeight() == 0 ? Ui.dp(700) : d.getHeight() + Ui.dp(60))));
        kapat[0] = () -> { o.setClickable(false); o.getChildAt(0).animate().alpha(0).setDuration(Ui.sure(220)); y.git(0, () -> a.katCikar(o)); };
        d.setTranslationY(Ui.dp(900));
        a.katEkle(o, kapat[0]);
        d.post(() -> y.git(1, null));
    }
    /** yukarıdan inen kısa bilgi hapı ("Kopyalandı") */
    static void hap(Taban a, String s) {
        TextView t = Ui.ortala(Ui.yazi(a, s, 15, Ui.S, Ui.koyu ? -1 : 0xFF1C1C1E));
        Ui.ic(t, 20, 0, 20, 0);
        t.setMaxWidth(Ui.dp(330));
        t.setMaxLines(2);
        t.setMinHeight(Ui.dp(44));
        t.setBackground(Ui.kutu(Ui.koyu ? 0xF52C2C2E : 0xFAFFFFFF, 22));
        t.setElevation(Ui.dp(12));
        t.setAccessibilityLiveRegion(View.ACCESSIBILITY_LIVE_REGION_POLITE);
        FrameLayout.LayoutParams p = Ui.fp(-2, -2, Gravity.TOP | Gravity.CENTER_HORIZONTAL);
        p.topMargin = a.ustPay + Ui.dp(8);
        a.ustKat().addView(t, p);
        Yay y = new Yay(0.42f, 0.8f, 0, x -> { t.setTranslationY((1 - x) * -(p.topMargin + Ui.dp(70))); t.setScaleX(0.7f + 0.3f * x); t.setScaleY(0.7f + 0.3f * x); });
        t.setTranslationY(-Ui.dp(300));
        y.git(1, null);
        t.postDelayed(() -> y.git(0, () -> a.ustKat().removeView(t)), 1900);
    }
}
