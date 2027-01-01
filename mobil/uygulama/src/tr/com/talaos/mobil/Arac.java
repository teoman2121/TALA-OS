package tr.com.talaos.mobil;

import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.graphics.*;
import android.os.BatteryManager;
import android.text.*;
import android.view.View;
import java.io.File;
import java.util.*;

/** Ana ekran araç takımı. en: 2 küçük, 4 orta (ikon sütunu). */
final class Arac extends View implements Kaynak {
    /** tür, ad, açtığı uygulama, orta boyu var mı */
    static final String[][] TUR = {{"hava", "Hava Durumu", "hava", "4"}, {"takvim", "Takvim", "takvim", "4"}, {"saat", "Saat", "saat", ""}, {"animsatici", "Anımsatıcılar", "animsatici", "4"}, {"notlar", "Notlar", "notlar", "4"}, {"pil", "Piller", "", ""}};
    final String tur;
    final int en;
    final Duzen.Y y;
    private final float boy;
    private final boolean adli;
    private boolean gizli, duzen;
    private final RectF k = new RectF();
    private final Path yol = new Path();
    private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final TextPaint t = new TextPaint(Paint.ANTI_ALIAS_FLAG);
    private static final TextPaint AD = new TextPaint(Paint.ANTI_ALIAS_FLAG);

    /** y null: Bugün sayfasındaki ya da galerideki örnek */
    Arac(Context c, String tur, int en, Duzen.Y y, float boyDp, boolean adli) {
        super(c);
        this.tur = tur; this.en = en; this.y = y; this.adli = adli;
        boy = Ui.dpf(boyDp);
        setClickable(true);
        setContentDescription(Dil.c(ad()));
        setAccessibilityDelegate(new Ui.DugmeErisim());
        AD.setTypeface(Ui.R); AD.setTextSize(Ui.dpf(12)); AD.setTextAlign(Paint.Align.CENTER); AD.setColor(-1); AD.setShadowLayer(Ui.dpf(2), 0, Ui.dpf(0.6f), 0x80000000);
    }
    private String[] bilgi() { for (String[] s : TUR) if (s[0].equals(tur)) return s; return TUR[2]; }
    String ad() { return bilgi()[1]; }
    String uygulama() { return bilgi()[2]; }
    private void karo() {
        if (!adli) { k.set(0, 0, getWidth(), getHeight()); return; }
        float hw = getWidth() / (float) en, hh = getHeight() / 2f, pay = (hw - boy) / 2, tam = 4 * hw - 2 * pay, w = en == 4 ? tam : (tam - Ui.dpf(22)) / 2, ust = Oge.ust(hh, boy);
        float sol = pay + (y == null || en == 4 ? 0 : y.x / 2f * (getWidth() - 2 * pay - w));
        k.set(sol, ust, sol + w, ust + hh + boy);
    }
    void duzen(boolean v) { if (duzen == v) return; duzen = v; Oge.titret(this, v); invalidate(); }
    boolean eksiMi(float x, float yy) { karo(); return duzen && x < k.left + Ui.dp(20) && yy < k.top + Ui.dp(20); }
    @Override public boolean yer(RectF q) { if (!isAttachedToWindow() || getWidth() == 0) return false; karo(); Ui.yer(this, q); q.set(q.left + k.left, q.top + k.top, q.left + k.right, q.top + k.bottom); return true; }
    @Override public float kose() { return Ui.dpf(22); }
    @Override public Bitmap resim() { karo(); Bitmap b = Bitmap.createBitmap(Math.max(1, Math.round(k.width())), Math.max(1, Math.round(k.height())), Bitmap.Config.ARGB_8888); ic(new Canvas(b), k.width(), k.height()); return b; }
    Bitmap gorunum() { Bitmap b = resim(), r = Bitmap.createBitmap(b.getWidth(), b.getHeight(), Bitmap.Config.ARGB_8888); Paint q = new Paint(Paint.ANTI_ALIAS_FLAG); q.setShader(new BitmapShader(b, Shader.TileMode.CLAMP, Shader.TileMode.CLAMP)); new Canvas(r).drawPath(Kose.yol(new Path(), 0, 0, b.getWidth(), b.getHeight(), kose()), q); return r; }
    @Override public void gizle(boolean v) { gizli = v; invalidate(); }
    @Override protected void onDraw(Canvas c) {
        karo();
        if (!gizli) {
            c.save();
            c.translate(k.left, k.top);
            c.clipPath(Kose.yol(yol, 0, 0, k.width(), k.height(), kose()));
            ic(c, k.width(), k.height());
            if (isPressed() && !duzen) c.drawColor(0x33000000);
            c.restore();
            if (duzen && y != null) {
                float q = k.left + Ui.dpf(3), w = k.top + Ui.dpf(3);
                p.setColor(Ui.koyu ? 0xF26E6E73 : 0xF2D6D6DB);
                c.drawCircle(q, w, Ui.dpf(12), p);
                p.setColor(Ui.koyu ? 0xFFFFFFFF : 0xFF1C1C1E);
                p.setStrokeWidth(Ui.dpf(2));
                c.drawLine(q - Ui.dpf(5), w, q + Ui.dpf(5), w, p);
            }
            if (tur.equals("saat")) postInvalidateDelayed(1000 - System.currentTimeMillis() % 1000);
        }
        if (adli) c.drawText(Dil.c(ad()), k.centerX(), k.bottom + Ui.dpf(16), AD);
    }
    @Override public void setPressed(boolean v) { boolean d = v != isPressed(); super.setPressed(v); if (d) invalidate(); }

    /* ---- içerikler ---- */
    private int z() { return Ui.koyu ? 0xFF1C1C1E : 0xFFFFFFFF; }
    private int on() { return Ui.koyu ? 0xFFFFFFFF : 0xFF000000; }
    private static final int SOLUK = 0xFF8E8E93;
    private TextPaint t(Typeface f, float b, int renk) { t.setTypeface(f); t.setTextSize(Ui.dpf(b)); t.setColor(renk); t.setTextAlign(Paint.Align.LEFT); return t; }
    private void yaz(Canvas c, String s, float x, float yy, float w) { c.drawText(TextUtils.ellipsize(s, t, w, TextUtils.TruncateAt.END).toString(), x, yy, t); }
    private void ic(Canvas c, float w, float h) {
        switch (tur) {
            case "saat": { float n = Math.min(w, h); c.drawColor(Ikonlar.kip() == 0 ? 0xFF19191B : 0xFF1F1F21); c.save(); c.translate((w - n) / 2, (h - n) / 2); Ikonlar.saatCiz(c, n, Ikonlar.kip(), Ikonlar.ton(), true); c.restore(); break; }
            case "takvim": takvim(c, w, h); break;
            case "hava": Hava.aracCiz(c, w, h, en == 4); break;
            case "animsatici": animsatici(c, w, h); break;
            case "notlar": notlar(c, w, h); break;
            default: pil(c, w, h);
        }
    }
    private void takvim(Canvas c, float w, float h) {
        c.drawColor(z());
        float m = Ui.dpf(16), sol = en == 4 ? w * 0.47f : w;
        Calendar n = Calendar.getInstance();
        t(Ui.S, 11.5f, 0xFFFF3B30);
        c.drawText(Tarih.gun(Tarih.haftaGunu(n)).toUpperCase(Dil.yerel()), m, m + Ui.dpf(9), t);
        t(Ui.R, 35, on());
        c.drawText("" + n.get(Calendar.DAY_OF_MONTH), m - Ui.dpf(1.5f), m + Ui.dpf(44), t);
        List<String[]> o = new ArrayList<>();
        for (Takvim.Olay x : Takvim.oku()) if (x.gunu(n)) o.add(new String[]{x.ad, Dil.c("tüm gün")});
        for (Animsatici.A x : Animsatici.oku()) if (!x.bitti && x.saat >= 0) o.add(new String[]{x.ad, Tarih.saat(x.saat, x.dk)});
        if (o.isEmpty()) { t(Ui.R, 13, SOLUK); StaticLayout s = StaticLayout.Builder.obtain(Dil.c("Bugün etkinlik yok"), 0, Dil.c("Bugün etkinlik yok").length(), t, (int) (sol - 2 * m)).setMaxLines(2).build(); c.save(); c.translate(m, h - m - s.getHeight()); s.draw(c); c.restore(); }
        else {
            float yy = m + Ui.dpf(60), sat = Ui.dpf(33);
            for (int i = 0; i < Math.min(2, o.size()); i++, yy += sat) {
                p.setColor(i % 2 == 0 ? Ui.mavi : Ui.mor);
                c.drawRoundRect(m, yy, m + Ui.dpf(3), yy + Ui.dpf(28), Ui.dpf(1.5f), Ui.dpf(1.5f), p);
                t(Ui.S, 13, on()); yaz(c, o.get(i)[0], m + Ui.dpf(8), yy + Ui.dpf(11.5f), sol - 2 * m - Ui.dpf(4));
                t(Ui.R, 12, SOLUK); c.drawText(o.get(i)[1], m + Ui.dpf(8), yy + Ui.dpf(26), t);
            }
        }
        if (en == 4) ayIzgara(c, sol, m - Ui.dpf(1), w - m, h - m + Ui.dpf(3), n, t, p, on());
    }
    /** ayın günleri; Takvim'in yıl görünümünde de kullanılır */
    static void ayIzgara(Canvas c, float l, float u, float r, float b, Calendar n, TextPaint t, Paint p, int on) {
        int yil = n.get(Calendar.YEAR), ay = n.get(Calendar.MONTH), pz = Ayar.sayi("weekstart", 0), ilk = (Tarih.haftaGunu(new GregorianCalendar(yil, ay, 1)) + pz) % 7, son = Tarih.ayUzunlugu(yil, ay), sat = (ilk + son + 6) / 7;
        float w = (r - l) / 7, bas = Ui.dpf(14), h = (b - u - bas) / (sat + 1f);
        t.setTextAlign(Paint.Align.LEFT); t.setTypeface(Ui.S); t.setTextSize(Ui.dpf(11.5f)); t.setColor(0xFFFF3B30);
        c.drawText(Tarih.ay(ay).toUpperCase(Dil.yerel()), l + w * 0.18f, u + Ui.dpf(10), t);
        t.setTextAlign(Paint.Align.CENTER);
        float q = Math.min(Ui.dpf(11.5f), h * 0.68f);
        t.setTextSize(q * 0.92f);
        for (int i = 0; i < 7; i++) { int g = (i + 7 - pz) % 7; t.setColor(g > 4 ? SOLUK : on); c.drawText(Tarih.gunKisa(g).substring(0, 1), l + (i + 0.5f) * w, u + bas + h * 0.5f + q * 0.36f, t); }
        t.setTextSize(q);
        for (int g = 1; g <= son; g++) {
            int x = ilk + g - 1, hg = (x % 7 + 7 - pz) % 7;
            float cx = l + (x % 7 + 0.5f) * w, cy = u + bas + (x / 7 + 1.5f) * h;
            boolean bu = g == n.get(Calendar.DAY_OF_MONTH);
            if (bu) { p.setColor(0xFFFF3B30); c.drawCircle(cx, cy, Math.min(w, h) * 0.52f, p); }
            t.setColor(bu ? -1 : hg > 4 ? SOLUK : on);
            c.drawText("" + g, cx, cy + q * 0.36f, t);
        }
    }
    private void animsatici(Canvas c, float w, float h) {
        c.drawColor(z());
        float m = Ui.dpf(16);
        List<Animsatici.A> l = new ArrayList<>();
        for (Animsatici.A a : Animsatici.oku()) if (!a.bitti) l.add(a);
        p.setColor(Ui.mavi);
        c.drawCircle(m + Ui.dpf(14), m + Ui.dpf(13), Ui.dpf(14), p);
        Simge s = new Simge("list", 17, -1);
        s.setBounds((int) (m + Ui.dpf(5.5f)), (int) (m + Ui.dpf(4.5f)), (int) (m + Ui.dpf(22.5f)), (int) (m + Ui.dpf(21.5f)));
        s.draw(c);
        t(Ui.B, 28, on()).setTextAlign(Paint.Align.RIGHT);
        c.drawText("" + l.size(), w - m, m + Ui.dpf(23), t);
        t(Ui.S, 14, Ui.mavi);
        yaz(c, Dil.c("Anımsatıcılar"), m, m + Ui.dpf(48), w - 2 * m);
        float yy = m + Ui.dpf(67), sat = Ui.dpf(23);
        if (l.isEmpty()) { t(Ui.R, 13, SOLUK); yaz(c, Dil.c("Anımsatıcı yok"), m, yy, w - 2 * m); return; }
        for (int i = 0; i < l.size() && yy < h - Ui.dpf(8); i++, yy += sat) {
            p.setStyle(Paint.Style.STROKE); p.setStrokeWidth(Ui.dpf(1.2f)); p.setColor(0xFFC7C7CC);
            c.drawCircle(m + Ui.dpf(7), yy - Ui.dpf(4.5f), Ui.dpf(6.5f), p);
            p.setStyle(Paint.Style.FILL);
            t(Ui.R, 13, on()); yaz(c, l.get(i).ad, m + Ui.dpf(20), yy, w - 2 * m - Ui.dpf(20));
        }
    }
    private void notlar(Canvas c, float w, float h) {
        c.drawColor(z());
        float m = Ui.dpf(14), b = Ui.dpf(38);
        p.setShader(new LinearGradient(0, 0, 0, b, 0xFFFFD83B, 0xFFFFC400, Shader.TileMode.CLAMP)); p.setColor(-1);
        c.drawRect(0, 0, w, b, p);
        p.setShader(null);
        t(Ui.S, 14, 0xFFFFFFFF); yaz(c, Dil.c("Notlar"), m, Ui.dpf(24), w - 2 * m);
        File[] d = Notlar.dosyalar();
        if (d.length == 0) { t(Ui.R, 13, SOLUK); yaz(c, Dil.c("Not yok"), m, b + Ui.dpf(26), w - 2 * m); return; }
        float yy = b + Ui.dpf(21);
        for (int i = 0; i < d.length && yy < h - Ui.dpf(20); i++, yy += Ui.dpf(41)) {
            String s = Dosya.oku(d[i]);
            t(Ui.S, 13, on()); yaz(c, Notlar.baslik(s), m, yy, w - 2 * m);
            t(Ui.R, 12, SOLUK); yaz(c, Tarih.kisa(d[i].lastModified()) + "  " + Notlar.ozet(s), m, yy + Ui.dpf(16), w - 2 * m);
        }
    }
    private void pil(Canvas c, float w, float h) {
        c.drawColor(z());
        Intent i = getContext().registerReceiver(null, new IntentFilter(Intent.ACTION_BATTERY_CHANGED));
        int y100 = i == null ? 0 : i.getIntExtra(BatteryManager.EXTRA_LEVEL, 0) * 100 / Math.max(1, i.getIntExtra(BatteryManager.EXTRA_SCALE, 100));
        boolean sarj = i != null && i.getIntExtra(BatteryManager.EXTRA_PLUGGED, 0) != 0;
        float r = Ui.dpf(29), x = Ui.dpf(16) + r, yy = Ui.dpf(16) + r;
        p.setStyle(Paint.Style.STROKE); p.setStrokeWidth(Ui.dpf(6)); p.setStrokeCap(Paint.Cap.ROUND);
        p.setColor(Ui.koyu ? 0xFF3A3A3C : 0xFFE5E5EA);
        c.drawCircle(x, yy, r - Ui.dpf(3), p);
        p.setColor(y100 <= 20 && !sarj ? 0xFFFF3B30 : 0xFF34C759);
        RectF q = new RectF(x - r + Ui.dpf(3), yy - r + Ui.dpf(3), x + r - Ui.dpf(3), yy + r - Ui.dpf(3));
        c.drawArc(q, -90, 3.6f * y100, false, p);
        p.setStyle(Paint.Style.STROKE); p.setStrokeWidth(Ui.dpf(2)); p.setColor(on());
        c.drawRoundRect(x - Ui.dpf(7), yy - Ui.dpf(12), x + Ui.dpf(7), yy + Ui.dpf(12), Ui.dpf(3.5f), Ui.dpf(3.5f), p);
        p.setStyle(Paint.Style.FILL);
        c.drawRoundRect(x - Ui.dpf(2.5f), yy - Ui.dpf(9), x + Ui.dpf(2.5f), yy - Ui.dpf(7.3f), 9, 9, p);
        if (sarj) { Simge s = new Simge("simsek", 14, 0xFF34C759); s.setBounds((int) (x - Ui.dpf(7)), (int) (yy - r - Ui.dpf(5)), (int) (x + Ui.dpf(7)), (int) (yy - r + Ui.dpf(9))); p.setColor(z()); c.drawCircle(x, yy - r + Ui.dpf(2.5f), Ui.dpf(8), p); s.draw(c); }
        t(Ui.R, 34, on());
        c.drawText(Dil.yuzde(y100), Ui.dpf(15), h - Ui.dpf(18), t);
    }
}
