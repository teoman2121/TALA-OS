package tr.com.talaos.mobil;

import android.graphics.*;
import android.view.*;
import android.widget.*;
import java.io.*;
import java.text.SimpleDateFormat;
import java.util.*;

/** Çizim: noktalı tahta, altta iOS'un işaretleme araçları */
final class Cizim extends Ekran {
    private static final int[] RENK = {0xFF1D1D1F, 0xFF0A84FF, 0xFFFF3B30, 0xFF34C759, 0xFFFF9500, 0xFFAF52DE, 0xFFFFCC00};
    private static final class Iz { final List<Float> n = new ArrayList<>(); int renk; float en; final Path yol = new Path(); }
    private final List<Iz> izler = new ArrayList<>(), geriAlinan = new ArrayList<>();
    private int renk = RENK[0];
    private float en = 3;
    private boolean silgi, degisti;
    private Tahta t;
    private LinearLayout renkler;
    @Override String ad() { return Dil.c("Çizim"); }
    @Override boolean buyukBaslik() { return false; }
    @Override int zemin() { return Ui.bg; }
    private File f() { return Dosya.tala("freeform.txt"); }
    @Override View kur() {
        if (izler.isEmpty()) oku();
        solda.addView(Ui.simgeDugme(a, "undo", Ui.vurgu, "Geri Al", () -> { if (!izler.isEmpty()) { geriAlinan.add(izler.remove(izler.size() - 1)); degisti = true; t.invalidate(); } }), Ui.lp(40, 44, 6, 0, 0, 0));
        solda.addView(Ui.simgeDugme(a, "yinele", Ui.vurgu, "Yinele", () -> { if (!geriAlinan.isEmpty()) { izler.add(geriAlinan.remove(geriAlinan.size() - 1)); degisti = true; t.invalidate(); } }), Ui.lp(40, 44));
        sag("more", "Diğer", () -> Menu.ac(a, sagda, new Menu.S("Resimler’e Kaydet", "download", this::kaydetPng), new Menu.S("Tahtayı Temizle", "trash", () -> { if (!izler.isEmpty()) Ui.sor(a, "Çizim silinsin mi?", "Tahtadaki her şey silinir.", "Sil", "Vazgeç", true, () -> { izler.clear(); degisti = true; t.invalidate(); }); }).sil()));
        FrameLayout f = new FrameLayout(a);
        t = new Tahta();
        f.addView(t, new FrameLayout.LayoutParams(-1, -1));
        LinearLayout k = Ui.dikey(a);
        k.setClickable(true);
        k.setBackground(Ui.kutu(Ui.koyu ? 0xF52C2C2E : 0xFAF6F6F8, 22));
        k.setElevation(Ui.dp(10));
        kalemler = Ui.yatay(a);
        kalemler.setGravity(Gravity.BOTTOM | Gravity.CENTER_HORIZONTAL);
        kalemler.setLayoutDirection(View.LAYOUT_DIRECTION_LTR);
        renkler = Ui.yatay(a);
        renkler.setGravity(Gravity.CENTER);
        k.addView(renkler, Ui.lp(-1, 46, 0, 6, 0, 0));
        k.addView(kalemler, Ui.lp(-1, 74));
        k.setClipToOutline(true);
        f.addView(k, Ui.fp(330, -2, Gravity.BOTTOM | Gravity.CENTER_HORIZONTAL));
        takim = k;
        aletler();
        return f;
    }
    @Override void altPay(int b) { FrameLayout.LayoutParams q = (FrameLayout.LayoutParams) takim.getLayoutParams(); q.bottomMargin = b + Ui.dp(8); takim.setLayoutParams(q); }
    private LinearLayout kalemler, takim;
    private void aletler() {
        renkler.removeAllViews();
        kalemler.removeAllViews();
        for (int c : RENK) {
            boolean s = !silgi && renk == c;
            View v = new View(a) { @Override protected void onDraw(Canvas k) { Paint p = new Paint(Paint.ANTI_ALIAS_FLAG); p.setColor(c == RENK[0] && Ui.koyu ? -1 : c); float x = getWidth() / 2f, y = getHeight() / 2f; k.drawCircle(x, y, Ui.dpf(s ? 9 : 13), p); if (s) { p.setStyle(Paint.Style.STROKE); p.setStrokeWidth(Ui.dpf(2.5f)); k.drawCircle(x, y, Ui.dpf(14), p); } } };
            v.setContentDescription(Dil.c("Renk"));
            v.setOnClickListener(x -> { renk = c; silgi = false; aletler(); });
            renkler.addView(v, Ui.lp(42, 46));
        }
        float[] en_ = {3, 7, 14, 0};
        String[] ad = {"Kalem", "Keçeli Kalem", "Fosforlu Kalem", "Silgi"};
        for (int i = 0; i < 4; i++) {
            int n = i;
            boolean s = i == 3 ? silgi : !silgi && en == en_[i];
            View v = new View(a) {
                @Override protected void onDraw(Canvas k) { /* alttan çıkan kalem; seçili olan yükselir */
                    Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
                    float w = Ui.dpf(30), x = (getWidth() - w) / 2, u = Ui.dpf(s ? 6 : 22), h = getHeight();
                    int c = renk == RENK[0] && Ui.koyu ? 0xFFE5E5EA : renk;
                    p.setColor(Ui.koyu ? 0xFFD8D8DC : 0xFFFFFFFF);
                    p.setShadowLayer(Ui.dpf(3), 0, Ui.dpf(1), 0x55000000);
                    if (n == 3) { k.drawRoundRect(x, u, x + w, h + 20, Ui.dpf(5), Ui.dpf(5), p); p.clearShadowLayer(); p.setColor(0xFFF2A7B5); k.drawRoundRect(x, u, x + w, u + Ui.dpf(17), Ui.dpf(5), Ui.dpf(5), p); return; }
                    float omuz = Ui.dpf(n == 0 ? 24 : n == 1 ? 18 : 12), uc = Ui.dpf(n == 0 ? 3 : n == 1 ? 6 : 13);
                    Path y = new Path();
                    y.moveTo(getWidth() / 2f - uc / 2, u); y.lineTo(getWidth() / 2f + uc / 2, u); y.lineTo(x + w, u + omuz); y.lineTo(x + w, h + 20); y.lineTo(x, h + 20); y.lineTo(x, u + omuz); y.close();
                    k.drawPath(y, p);
                    p.clearShadowLayer();
                    p.setColor(c);
                    k.save(); k.clipPath(y); k.drawRect(0, u, getWidth(), u + Ui.dpf(n == 2 ? 9 : 8), p); k.drawRect(0, u + omuz + Ui.dpf(7), getWidth(), u + omuz + Ui.dpf(13), p); k.restore();
                }
            };
            v.setContentDescription(Dil.c(ad[i]));
            v.setSelected(s);
            v.setOnClickListener(x -> { silgi = n == 3; if (n < 3) en = en_[n]; aletler(); });
            kalemler.addView(v, Ui.lp(58, 74));
        }
    }
    private void oku() {
        for (String s : Dosya.oku(f()).split("\n")) try {
            String[] p = s.split(" ");
            if (p.length < 4) continue;
            Iz z = new Iz();
            z.renk = (int) Long.parseLong(p[0], 16);
            z.en = Float.parseFloat(p[1]);
            for (int i = 2; i < p.length; i++) z.n.add(Float.parseFloat(p[i]));
            yolKur(z);
            izler.add(z);
        } catch (RuntimeException ignored) { }
    }
    private static void yolKur(Iz z) {
        z.yol.reset();
        for (int i = 0; i + 1 < z.n.size(); i += 2) {
            float x = Ui.dp(1) * z.n.get(i), y = Ui.dp(1) * z.n.get(i + 1);
            if (i == 0) { z.yol.moveTo(x, y); z.yol.lineTo(x + 0.1f, y); }
            else { float ox = Ui.dp(1) * z.n.get(i - 2), oy = Ui.dp(1) * z.n.get(i - 1); z.yol.quadTo(ox, oy, (ox + x) / 2, (oy + y) / 2); }
        }
    }
    @Override void gizle() {
        super.gizle();
        if (!degisti) return;
        degisti = false;
        StringBuilder b = new StringBuilder();
        for (Iz z : izler) { b.append(Integer.toHexString(z.renk)).append(' ').append(z.en); for (float v : z.n) b.append(' ').append(Math.round(v * 10) / 10f); b.append('\n'); }
        Dosya.yaz(f(), b.toString());
    }
    private void kaydetPng() {
        if (izler.isEmpty()) { Ui.kisa(a, "Tahta boş"); return; }
        Bitmap b = Bitmap.createBitmap(t.getWidth(), t.getHeight(), Bitmap.Config.ARGB_8888);
        Canvas c = new Canvas(b);
        c.drawColor(-1);
        t.ciz(c, false);
        ByteArrayOutputStream o = new ByteArrayOutputStream();
        b.compress(Bitmap.CompressFormat.PNG, 100, o);
        File h = Dosya.bos(new File(Dosya.kok, "Resimler"), Dil.c("Çizim") + " " + new SimpleDateFormat("yyyy-MM-dd HH.mm", Locale.ROOT).format(new Date()) + ".png");
        Ui.kisa(a, Dosya.yaz(h, o.toByteArray()) ? "Resimler klasörüne kaydedildi" : "Kaydedilemedi: depolama dolu olabilir.");
    }
    private final class Tahta extends View {
        private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG), nokta = new Paint(Paint.ANTI_ALIAS_FLAG);
        private Iz z;
        Tahta() {
            super(a);
            setContentDescription(Dil.c("Çizim tahtası"));
            p.setStyle(Paint.Style.STROKE);
            p.setStrokeCap(Paint.Cap.ROUND);
            p.setStrokeJoin(Paint.Join.ROUND);
            nokta.setColor(Ui.koyu ? 0xFF35353A : 0xFFD9D9DF);
        }
        void ciz(Canvas c, boolean koyu) {
            for (Iz i : izler) { p.setColor(i.renk == RENK[0] && koyu ? 0xFFF2F2F4 : i.renk); p.setStrokeWidth(Ui.dp(i.en)); c.drawPath(i.yol, p); }
        }
        @Override protected void onDraw(Canvas c) {
            c.drawColor(Ui.bg);
            for (int y = Ui.dp(14); y < getHeight(); y += Ui.dp(26)) for (int x = Ui.dp(14); x < getWidth(); x += Ui.dp(26)) c.drawCircle(x, y, Ui.dp(1), nokta);
            ciz(c, Ui.koyu);
        }
        private void sil(float x, float y) {
            float r = 14;
            for (int i = izler.size() - 1; i >= 0; i--) {
                List<Float> n = izler.get(i).n;
                for (int k = 0; k + 1 < n.size(); k += 2) if (Math.hypot(n.get(k) - x, n.get(k + 1) - y) < r + izler.get(i).en / 2) { izler.remove(i); degisti = true; break; }
            }
        }
        @Override public boolean onTouchEvent(MotionEvent e) {
            float d = Ui.dp(1), x = e.getX() / d, y = e.getY() / d;
            int m = e.getActionMasked();
            if (silgi) { if (m != MotionEvent.ACTION_UP) sil(x, y); }
            else if (m == MotionEvent.ACTION_DOWN) { z = new Iz(); z.renk = renk; z.en = en; z.n.add(x); z.n.add(y); izler.add(z); geriAlinan.clear(); yolKur(z); degisti = true; }
            else if (m == MotionEvent.ACTION_MOVE && z != null) {
                for (int i = 0; i < e.getHistorySize(); i++) { z.n.add(e.getHistoricalX(i) / d); z.n.add(e.getHistoricalY(i) / d); }
                z.n.add(x); z.n.add(y);
                yolKur(z);
            }
            invalidate();
            return true;
        }
    }
}
