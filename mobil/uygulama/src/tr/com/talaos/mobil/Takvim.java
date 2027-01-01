package tr.com.talaos.mobil;

import android.content.Intent;
import android.graphics.*;
import android.text.TextPaint;
import android.view.*;
import android.widget.*;
import java.util.*;

/** Takvim: ay, yıl ve günün etkinlikleri. Etkinlikler masaüstüyle aynı dosyada (TALA/EVENTS.TXT: yyyy-aa-gg ad). */
final class Takvim extends Ekran {
    static final class Olay { int y, ay, g; String ad; boolean gunu(Calendar c) { return y == c.get(Calendar.YEAR) && ay == c.get(Calendar.MONTH) && g == c.get(Calendar.DAY_OF_MONTH); } }
    static List<Olay> oku() {
        List<Olay> l = new ArrayList<>();
        for (String s : Dosya.oku(Dosya.tala("EVENTS.TXT")).split("\n")) try {
            if (s.length() < 12) continue;
            Olay o = new Olay();
            String[] t = s.substring(0, 10).split("-");
            o.y = Integer.parseInt(t[0]); o.ay = Integer.parseInt(t[1]) - 1; o.g = Integer.parseInt(t[2]); o.ad = s.substring(11);
            l.add(o);
        } catch (RuntimeException ignored) { }
        return l;
    }
    static void yaz(List<Olay> l) {
        StringBuilder b = new StringBuilder();
        for (Olay o : l) b.append(String.format(Locale.ROOT, "%d-%02d-%02d %s\n", o.y, o.ay + 1, o.g, o.ad));
        Dosya.yaz(Dosya.tala("EVENTS.TXT"), b.toString());
    }
    private final Calendar sec = Calendar.getInstance();
    private int ay = no(sec); /* yıl * 12 + ay */
    private TextView yilAd;
    private View yilDugme;
    private Izgara izgara;
    private LinearLayout ayKat, gun;
    private View yilKat;
    private FrameLayout dis;
    private List<Olay> olaylar = new ArrayList<>();
    private static int no(Calendar c) { return c.get(Calendar.YEAR) * 12 + c.get(Calendar.MONTH); }
    @Override String ad() { return ""; }
    @Override int zemin() { return Ui.bg; }
    @Override void basla(String alt, Intent i) { if (i.getBooleanExtra("yeni", false)) kok.post(() -> duzenle(null)); }
    @Override View kur() {
        LinearLayout g = Ui.yatay(a);
        g.addView(Ui.simge(a, Dil.sagdan() ? "right" : "left", 23, Ui.kirmizi), Ui.lp(24, 44, 4, 0, 1, 0));
        yilAd = Ui.yazi(a, "", 17, Ui.R, Ui.kirmizi);
        g.addView(yilAd);
        g.setOnClickListener(v -> yil(true));
        g.setAccessibilityDelegate(new Ui.DugmeErisim());
        solda.addView(Ui.solan(g));
        yilDugme = g;
        sag("plus", "Etkinlik Ekle", () -> duzenle(null));
        dis = new FrameLayout(a);
        ayKat = Ui.dikey(a);
        izgara = new Izgara();
        ayKat.addView(izgara, Ui.lp(-1, -2));
        ayKat.addView(Ui.cizgi(a), Ui.cizgiLp(0));
        gun = Ui.dikey(a);
        ScrollView s = new ScrollView(a);
        s.setVerticalScrollBarEnabled(false);
        s.addView(gun);
        ayKat.addView(s, Ui.lp(-1, 0, 1));
        dis.addView(ayKat, new FrameLayout.LayoutParams(-1, -1));
        LinearLayout t = altCubuk();
        t.addView(Ui.yaziDugme(a, "Bugün", false, () -> { sec.setTimeInMillis(System.currentTimeMillis()); if (yilKat != null) { ay = no(sec); yil(false); } else izgara.git(no(sec)); yenile(); }), Ui.lp(-2, 49, 8, 0, 0, 0));
        if (yilKat != null) { yilKat = null; yil(true); }
        return dis;
    }
    @Override void altPay(int p) { }
    @Override void goster() { super.goster(); yenile(); }
    @Override boolean geri() { if (yilKat == null) return false; yil(false); return true; }
    private void yenile() {
        olaylar = oku();
        yilAd.setText("" + ay / 12);
        izgara.invalidate();
        gun.removeAllViews();
        int n = 0;
        for (Olay o : olaylar) if (o.gunu(sec)) {
            if (n++ > 0) gun.addView(Ui.cizgi(a), Ui.cizgiLp(16));
            LinearLayout r = Ui.yatay(a);
            r.setMinimumHeight(Ui.dp(52));
            Ui.ic(r, 16, 8, 16, 8);
            View c = new View(a);
            c.setBackground(Ui.kutu(Ui.mavi, 2));
            r.addView(c, Ui.lp(4, 34, 0, 0, 10, 0));
            r.addView(Ui.yazi(a, o.ad, 17, Ui.S, Ui.yazi), Ui.lp(0, -2, 1));
            r.addView(Ui.yazi(a, Dil.c("tüm gün"), 14, Ui.R, Ui.yazi2));
            r.setOnClickListener(v -> duzenle(o));
            gun.addView(new Kayar(a, r, Ui.bg, "Sil", Ui.kirmizi, () -> { olaylar.remove(o); yaz(olaylar); yenile(); }));
        }
        if (n == 0) gun.addView(Ui.ortala(Ui.yazi(a, Dil.c("Etkinlik Yok"), 20, Ui.R, Ui.yazi3)), Ui.lp(-1, 130));
    }
    private static String kisalt(String t) { t = t.replace("\n", " ").trim(); return t.length() > 47 ? t.substring(0, 47) : t; }
    /** e null: yeni etkinlik */
    private void duzenle(Olay e) {
        int[] z = e == null ? new int[]{sec.get(Calendar.YEAR), sec.get(Calendar.MONTH), sec.get(Calendar.DAY_OF_MONTH)} : new int[]{e.y, e.ay, e.g};
        LinearLayout k = Ui.dikey(a);
        Ui.ic(k, 16, 4, 16, 30);
        EditText ad = Ui.alan(a, "Başlık", e == null ? "" : e.ad);
        ad.setFilters(new android.text.InputFilter[]{new android.text.InputFilter.LengthFilter(47)});
        LinearLayout g1 = Ui.kart(a);
        g1.addView(ad, Ui.lp(-1, 46));
        k.addView(g1, Ui.lp(-1, -2, 0, 0, 0, 22));
        LinearLayout g2 = Ui.kart(a);
        TextView d = Ui.ortala(Ui.yazi(a, "", 17, Ui.R, Ui.yazi));
        Ui.ic(d, 11, 6, 11, 6);
        d.setBackground(Ui.kutu(Ui.alan, 6));
        Runnable yazT = () -> d.setText(z[2] + " " + Tarih.ayKisa(z[1]) + " " + z[0]);
        yazT.run();
        g2.addView(Ui.satir(a, null, 0, Dil.c("Tüm gün"), null, d, null));
        g2.addView(Ui.cizgi(a), Ui.cizgiLp(16));
        g2.addView(Tekerlek.tarih(a, z[0], z[1], z[2], (y, m, g) -> { z[0] = y; z[1] = m; z[2] = g; yazT.run(); }));
        k.addView(g2);
        Yaprak[] p = new Yaprak[1];
        if (e != null) k.addView(Ui.grup(a, Ui.ortala((TextView) Ui.eylem(a, "Etkinliği Sil", Ui.kirmizi, () -> p[0].kapat(() -> { olaylar.remove(e); yaz(olaylar); yenile(); })))), Ui.lp(-1, -2, 0, 24, 0, 0));
        ScrollView s = new ScrollView(a);
        s.addView(k);
        p[0] = new Yaprak(a, null, e == null ? "Yeni" : "Etkinlik", "Vazgeç", e == null ? "Ekle" : "Bitti", () -> {
            String t = kisalt(ad.getText().toString());
            if (t.isEmpty()) { if (e != null) { p[0].kapat(null); return; } t = Dil.c("Yeni Etkinlik"); }
            Olay o = e == null ? new Olay() : e;
            o.ad = t; o.y = z[0]; o.ay = z[1]; o.g = z[2];
            if (e == null) olaylar.add(o);
            yaz(olaylar);
            sec.set(z[0], z[1], z[2]);
            izgara.git(no(sec));
            yenile();
            p[0].kapat(null);
        }, s, 0.92f).ac();
        if (e == null) Ui.klavye(ad, true);
    }
    /** yıl görünümü: aylar küçülerek yerlerine gider */
    private void yil(boolean ac) {
        if (ac == (yilKat != null)) return;
        if (ac) {
            LinearLayout l = Ui.dikey(a);
            TextPaint t = new TextPaint(Paint.ANTI_ALIAS_FLAG);
            Paint q = new Paint(Paint.ANTI_ALIAS_FLAG);
            Calendar n = Calendar.getInstance();
            View hedef = null;
            for (int y = ay / 12 - 1; y <= ay / 12 + 1; y++) {
                int yy = y;
                TextView b = Ui.yazi(a, "" + y, 34, Ui.B, y == n.get(Calendar.YEAR) ? Ui.kirmizi : Ui.yazi);
                l.addView(b, Ui.lp(-1, -2, 16, 8, 16, 6));
                if (y == ay / 12) hedef = b;
                l.addView(Ui.cizgi(a), Ui.cizgiLp(16));
                for (int s = 0; s < 4; s++) {
                    LinearLayout r = Ui.yatay(a);
                    Ui.ic(r, 10, 6, 10, 0);
                    for (int i = 0; i < 3; i++) {
                        int m = s * 3 + i;
                        Calendar c = new GregorianCalendar(yy, m, yy * 12 + m == no(n) ? n.get(Calendar.DAY_OF_MONTH) : 1);
                        boolean bu = yy * 12 + m == no(n);
                        View v = new View(a) { @Override protected void onDraw(Canvas k) { kucukAy(k, getWidth(), getHeight(), c, bu, t, q); } };
                        v.setContentDescription(Tarih.ay(m) + " " + yy);
                        v.setOnClickListener(x -> { ay = yy * 12 + m; if (ay == no(n)) sec.setTimeInMillis(n.getTimeInMillis()); else sec.set(yy, m, 1); yil(false); yenile(); });
                        r.addView(v, Ui.lp(0, 132, 1));
                    }
                    l.addView(r);
                }
            }
            ScrollView s = new ScrollView(a);
            s.setVerticalScrollBarEnabled(false);
            s.setBackgroundColor(Ui.bg);
            s.addView(l);
            View h = hedef;
            s.post(() -> s.scrollTo(0, h == null ? 0 : h.getTop() - Ui.dp(8)));
            yilKat = s;
            dis.addView(s, new FrameLayout.LayoutParams(-1, -1));
            s.setAlpha(0);
        }
        View y = yilKat;
        int m = ay % 12;
        float px = (m % 3 + 0.5f) / 3, py = 0.14f + (m / 3 + 0.4f) * 0.2f;
        y.setPivotX(dis.getWidth() * px);
        y.setPivotY(dis.getHeight() * py);
        ayKat.setPivotX(dis.getWidth() * px);
        ayKat.setPivotY(dis.getHeight() * py);
        izgara.kur(ay);
        solda.animate().alpha(ac ? 0 : 1).setDuration(Ui.sure(200));
        yilDugme.setClickable(!ac);
        new Yay(0.42f, 1, ac ? 0 : 1, t -> {
            y.setScaleX(3 - 2 * t); y.setScaleY(3 - 2 * t); y.setAlpha(Ui.sinir(t * 1.5f - 0.3f, 0, 1));
            ayKat.setScaleX(1 - 0.67f * t); ayKat.setScaleY(1 - 0.67f * t); ayKat.setAlpha(1 - Ui.sinir(t * 1.6f, 0, 1));
        }).git(ac ? 1 : 0, () -> { if (!ac) { dis.removeView(y); if (yilKat == y) yilKat = null; } });
        if (!ac) { yilAd.setText("" + ay / 12); yilKat = null; }
    }
    private static void kucukAy(Canvas c, float w, float h, Calendar ay, boolean bu, TextPaint t, Paint p) {
        int y = ay.get(Calendar.YEAR), m = ay.get(Calendar.MONTH), pz = Ayar.sayi("weekstart", 0), ilk = (Tarih.haftaGunu(new GregorianCalendar(y, m, 1)) + pz) % 7, son = Tarih.ayUzunlugu(y, m);
        float pay = Ui.dpf(7), k = (w - 2 * pay) / 7, s = Ui.dpf(15.5f);
        t.setTextAlign(Paint.Align.LEFT); t.setTypeface(Ui.S); t.setTextSize(Ui.dpf(19)); t.setColor(bu ? Ui.kirmizi : Ui.yazi);
        c.drawText(Dil.no == 0 ? Tarih.ay(m) : Tarih.ayKisa(m), pay + Ui.dpf(2), Ui.dpf(20), t);
        t.setTextAlign(Paint.Align.CENTER); t.setTypeface(Ui.M); t.setTextSize(Ui.dpf(9.3f));
        for (int g = 1; g <= son; g++) {
            int x = ilk + g - 1;
            float cx = pay + (x % 7 + 0.5f) * k, cy = Ui.dpf(37) + x / 7 * s;
            boolean b = bu && g == ay.get(Calendar.DAY_OF_MONTH);
            if (b) { p.setColor(Ui.kirmizi); c.drawCircle(cx, cy - Ui.dpf(3.3f), Ui.dpf(7.2f), p); }
            t.setColor(b ? -1 : Ui.yazi);
            c.drawText("" + g, cx, cy, t);
        }
    }

    /** yana kayan ay ızgarası */
    private final class Izgara extends View {
        private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final int esik = ViewConfiguration.get(a).getScaledTouchSlop();
        private float ix, iy, ik, k;
        private boolean kay;
        private VelocityTracker hiz;
        private final Yay y = new Yay(0.4f, 1, 0, v -> { k = v; int n = Math.round(v); if (n != ay) { ay = n; yilAd.setText("" + ay / 12); } invalidate(); });
        Izgara() { super(a); p.setTextAlign(Paint.Align.CENTER); setLayoutDirection(LAYOUT_DIRECTION_LTR); setContentDescription(Dil.c("Takvim")); k = ay; y.x = ay; }
        void kur(int n) { y.kur(n); }
        void git(int n) { if (Math.abs(n - k) > 1.5f) y.kur(n - Math.signum(n - k)); y.git(n, null); }
        private int ilk(int m) { return (Tarih.haftaGunu(new GregorianCalendar(m / 12, m % 12, 1)) + Ayar.sayi("weekstart", 0)) % 7; }
        private float bas() { return Ui.dpf(76); }
        private float sat() { return Ui.dpf(52); }
        @Override protected void onMeasure(int w, int h) { setMeasuredDimension(MeasureSpec.getSize(w), (int) (bas() + 6 * sat() + Ui.dpf(4))); }
        @Override protected void onDraw(Canvas c) {
            int w = getWidth(), m = (int) Math.floor(k), pz = Ayar.sayi("weekstart", 0);
            p.setTextAlign(Paint.Align.CENTER);
            p.setTypeface(Ui.S);
            p.setTextSize(Ui.dpf(11));
            for (int i = 0; i < 7; i++) { int g = (i + 7 - pz) % 7; p.setColor(g > 4 ? Ui.yazi2 : Ui.yazi); c.drawText(Tarih.gunKisa(g).substring(0, 1).toUpperCase(Dil.yerel()), (i + 0.5f) * w / 7, Ui.dpf(64), p); }
            p.setColor(Ui.ayrac);
            c.drawRect(0, Ui.dpf(73), w, Ui.dpf(73.4f), p);
            for (int i = m; i <= m + 1; i++) { float x = (i - k) * w; if (Math.abs(x) >= w) continue; c.save(); c.translate(x, 0); ayCiz(c, i, w); c.restore(); }
        }
        private void ayCiz(Canvas c, int m, int W) {
            float w = W / 7f, s = sat();
            Calendar n = Calendar.getInstance();
            int son = Tarih.ayUzunlugu(m / 12, m % 12), ilk = ilk(m), pz = Ayar.sayi("weekstart", 0);
            p.setTextAlign(Paint.Align.LEFT);
            p.setTypeface(Ui.B);
            p.setTextSize(Ui.dpf(34));
            p.setColor(m == no(n) ? Ui.kirmizi : Ui.yazi);
            c.drawText(Tarih.ay(m % 12), Ui.dpf(16), Ui.dpf(36), p);
            p.setTextAlign(Paint.Align.CENTER);
            for (int g = 1; g <= son; g++) {
                int i = ilk + g - 1, hg = (i % 7 + 7 - pz) % 7;
                float x = (i % 7 + 0.5f) * w, y = bas() + i / 7 * s + Ui.dpf(21);
                boolean bu = m == no(sec) && g == sec.get(Calendar.DAY_OF_MONTH), bugun = m == no(n) && g == n.get(Calendar.DAY_OF_MONTH);
                if (i / 7 > 0 && (i % 7 == 0 || g == 1)) { p.setColor(Ui.ayrac); c.drawRect(0, y - Ui.dpf(23), W, y - Ui.dpf(22.6f), p); }
                if (bu) { p.setColor(bugun ? Ui.kirmizi : Ui.yazi); c.drawCircle(x, y, Ui.dpf(18), p); }
                p.setTypeface(bu || bugun ? Ui.S : Ui.R);
                p.setTextSize(Ui.dpf(20));
                p.setColor(bu ? (bugun ? -1 : Ui.bg) : bugun ? Ui.kirmizi : hg > 4 ? Ui.yazi2 : Ui.yazi);
                c.drawText("" + g, x, y + Ui.dpf(7), p);
                for (Olay o : olaylar) if (o.y * 12 + o.ay == m && o.g == g) { p.setColor(Ui.yazi3); c.drawCircle(x, y + Ui.dpf(24), Ui.dpf(3), p); break; }
            }
        }
        @Override public boolean onTouchEvent(MotionEvent e) {
            int w = Math.max(1, getWidth());
            switch (e.getActionMasked()) {
                case MotionEvent.ACTION_DOWN: y.dur(); ix = e.getX(); iy = e.getY(); ik = k; kay = false; hiz = VelocityTracker.obtain(); hiz.addMovement(e); return true;
                case MotionEvent.ACTION_MOVE:
                    hiz.addMovement(e);
                    if (!kay && Math.abs(e.getX() - ix) > esik) { kay = true; ix = e.getX(); getParent().requestDisallowInterceptTouchEvent(true); }
                    if (kay) { y.x = ik - (e.getX() - ix) / w; k = y.x; invalidate(); }
                    return true;
                case MotionEvent.ACTION_UP: case MotionEvent.ACTION_CANCEL: {
                    hiz.addMovement(e);
                    hiz.computeCurrentVelocity(1000);
                    float v = -hiz.getXVelocity() / w;
                    hiz.recycle();
                    if (kay || k != Math.round(k)) { int h = Math.abs(v) > 0.6f ? (v > 0 ? (int) Math.floor(ik + 0.01f) + 1 : (int) Math.ceil(ik - 0.01f) - 1) : Math.round(k); y.git(h, v, null); return true; }
                    int s = (int) ((e.getY() - bas()) / sat()), g = s * 7 + (int) (e.getX() * 7 / w) - ilk(ay) + 1;
                    if (e.getActionMasked() == MotionEvent.ACTION_UP && e.getY() > bas() && g >= 1 && g <= Tarih.ayUzunlugu(ay / 12, ay % 12)) { sec.set(ay / 12, ay % 12, g); performHapticFeedback(HapticFeedbackConstants.CLOCK_TICK); yenile(); }
                    return true;
                }
                default: return true;
            }
        }
    }
}
