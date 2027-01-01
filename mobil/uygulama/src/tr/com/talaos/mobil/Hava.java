package tr.com.talaos.mobil;

import android.Manifest;
import android.content.*;
import android.graphics.*;
import android.location.*;
import android.os.*;
import android.text.*;
import android.view.*;
import android.widget.*;
import java.io.*;
import java.net.*;
import java.nio.charset.StandardCharsets;
import java.util.*;
import java.util.concurrent.*;
import org.json.*;

/**
 * Hava Durumu. Veriler Open-Meteo.com'dan gelir (CC BY 4.0). Kullanıcı bir yer seçmeden hiçbir istek yapılmaz;
 * istekte yalnızca o yerin iki haneye yuvarlanmış koordinatı (yaklaşık 1 km) bulunur.
 */
final class Hava extends Ekran {
    /* ================= veri ================= */
    static final class Yer { String ad = ""; double en, boy; boolean konum; Veri v; }
    static final class Veri {
        double t, his, nem, ruz, yon, basinc, yagis, gorus; int kod; boolean gun; long zaman;
        double[] st; int[] sk, sy; boolean[] sg; String[] ss; int ilk; /* saatlik */
        double[] gy, gd, uv, top; int[] gk, go; String[] gt, dogus, batis; int fark;
    }
    private static List<Yer> yerler;
    private static final ExecutorService is = Executors.newSingleThreadExecutor();
    private static final Handler ana = new Handler(Looper.getMainLooper());
    private static File onbellek(Yer y) { return Dosya.tala(String.format(Locale.ROOT, "Onbellek/hava-%.2f-%.2f.json", y.en, y.boy)); }
    static List<Yer> yerler() {
        if (yerler != null) return yerler;
        List<Yer> l = new ArrayList<>();
        try {
            JSONArray j = new JSONArray(Ayar.yerel.getString("hava", "[]"));
            for (int i = 0; i < j.length(); i++) { JSONObject o = j.getJSONObject(i); Yer y = new Yer(); y.ad = o.getString("ad"); y.en = o.getDouble("en"); y.boy = o.getDouble("boy"); y.konum = o.optBoolean("konum"); String s = Dosya.oku(onbellek(y)); if (!s.isEmpty()) y.v = coz(s, onbellek(y).lastModified()); l.add(y); }
        } catch (JSONException ignored) { }
        return yerler = l;
    }
    private static void yaz() {
        JSONArray j = new JSONArray();
        try { for (Yer y : yerler()) j.put(new JSONObject().put("ad", y.ad).put("en", y.en).put("boy", y.boy).put("konum", y.konum)); } catch (JSONException ignored) { }
        Ayar.yerel.edit().putString("hava", j.toString()).apply();
    }
    private static double yuvar(double x) { return Math.round(x * 100) / 100.0; }
    private static String indir(String u) throws IOException {
        HttpURLConnection c = (HttpURLConnection) new URL(u).openConnection();
        try {
            c.setConnectTimeout(10000);
            c.setReadTimeout(15000);
            c.setRequestProperty("User-Agent", "TALA-OS-Mobil");
            if (c.getResponseCode() != 200) throw new IOException("" + c.getResponseCode());
            try (InputStream i = c.getInputStream()) { return new String(Dosya.hepsi(i), StandardCharsets.UTF_8); }
        } finally { c.disconnect(); }
    }
    private static double[] sayi(JSONArray a) { double[] d = new double[a.length()]; for (int i = 0; i < d.length; i++) d[i] = a.optDouble(i, 0); return d; }
    private static int[] tam(JSONArray a) { int[] d = new int[a.length()]; for (int i = 0; i < d.length; i++) d[i] = a.optInt(i, 0); return d; }
    private static String[] yazi(JSONArray a) { String[] d = new String[a.length()]; for (int i = 0; i < d.length; i++) d[i] = a.optString(i); return d; }
    private static Veri coz(String s, long zaman) {
        try {
            JSONObject o = new JSONObject(s), c = o.getJSONObject("current"), h = o.getJSONObject("hourly"), d = o.getJSONObject("daily");
            Veri v = new Veri();
            v.zaman = zaman;
            v.fark = o.optInt("utc_offset_seconds");
            v.t = c.getDouble("temperature_2m"); v.his = c.optDouble("apparent_temperature", v.t); v.nem = c.optDouble("relative_humidity_2m"); v.ruz = c.optDouble("wind_speed_10m"); v.yon = c.optDouble("wind_direction_10m"); v.basinc = c.optDouble("surface_pressure"); v.kod = c.optInt("weather_code"); v.gun = c.optInt("is_day", 1) == 1;
            v.st = sayi(h.getJSONArray("temperature_2m")); v.sk = tam(h.getJSONArray("weather_code")); v.sy = tam(h.getJSONArray("precipitation_probability")); int[] g = tam(h.getJSONArray("is_day")); v.sg = new boolean[g.length]; for (int i = 0; i < g.length; i++) v.sg[i] = g[i] == 1; v.ss = yazi(h.getJSONArray("time"));
            v.gy = sayi(d.getJSONArray("temperature_2m_max")); v.gd = sayi(d.getJSONArray("temperature_2m_min")); v.gk = tam(d.getJSONArray("weather_code")); v.go = tam(d.getJSONArray("precipitation_probability_max")); v.uv = sayi(d.getJSONArray("uv_index_max")); v.top = sayi(d.getJSONArray("precipitation_sum")); v.gt = yazi(d.getJSONArray("time")); v.dogus = yazi(d.getJSONArray("sunrise")); v.batis = yazi(d.getJSONArray("sunset"));
            JSONArray gr = h.optJSONArray("visibility");
            String simdi = zaman(v, System.currentTimeMillis()).substring(0, 13);
            for (int i = 0; i < v.ss.length; i++) if (v.ss[i].startsWith(simdi)) v.ilk = i;
            v.gorus = gr == null ? 0 : gr.optDouble(v.ilk) / 1000;
            return v;
        } catch (JSONException | RuntimeException e) { return null; }
    }
    /** yerin kendi saatiyle yyyy-aa-ggTss:dd */
    private static String zaman(Veri v, long t) { Calendar c = Calendar.getInstance(TimeZone.getTimeZone("UTC")); c.setTimeInMillis(t + v.fark * 1000L); return String.format(Locale.ROOT, "%04d-%02d-%02dT%02d:%02d", c.get(Calendar.YEAR), c.get(Calendar.MONTH) + 1, c.get(Calendar.DAY_OF_MONTH), c.get(Calendar.HOUR_OF_DAY), c.get(Calendar.MINUTE)); }
    /** yarım saatten eskiyse yeniler */
    static void tazele(Context c, Runnable bitince) { for (Yer y : new ArrayList<>(yerler())) if (y.v == null || System.currentTimeMillis() - y.v.zaman > 30 * 60000) al(y, ok -> { if (ok) bitince.run(); }); }
    private static void al(Yer y, Ui.Secim r) {
        is.execute(() -> {
            Veri v = null;
            try {
                String s = indir(String.format(Locale.ROOT, "https://api.open-meteo.com/v1/forecast?latitude=%.2f&longitude=%.2f&current=temperature_2m,apparent_temperature,relative_humidity_2m,is_day,weather_code,wind_speed_10m,wind_direction_10m,surface_pressure&hourly=temperature_2m,weather_code,precipitation_probability,is_day,visibility&daily=weather_code,temperature_2m_max,temperature_2m_min,sunrise,sunset,uv_index_max,precipitation_probability_max,precipitation_sum&timezone=auto&forecast_days=10", y.en, y.boy));
                v = coz(s, System.currentTimeMillis());
                if (v != null) Dosya.yaz(onbellek(y), s);
            } catch (IOException | RuntimeException ignored) { }
            Veri n = v;
            ana.post(() -> { if (n != null) y.v = n; r.oldu(n != null); });
        });
    }
    static String durum(int k) {
        if (k == 0) return "Açık";
        if (k == 1) return "Çoğunlukla Açık";
        if (k == 2) return "Parçalı Bulutlu";
        if (k == 3) return "Bulutlu";
        if (k == 45 || k == 48) return "Sisli";
        if (k <= 57) return "Çisenti";
        if (k <= 67) return "Yağmurlu";
        if (k <= 77) return "Karlı";
        if (k <= 82) return "Sağanak Yağmurlu";
        if (k <= 86) return "Kar Sağanağı";
        return "Gök Gürültülü";
    }
    private static String derece(double d) { long x = Math.round(d); return (x == 0 ? 0 : x) + "°"; }
    private static String saat(String iso, boolean kisa) { int s = Integer.parseInt(iso.substring(11, 13)), d = Integer.parseInt(iso.substring(14, 16)); return kisa ? (Ayar.h24() ? String.format(Locale.ROOT, "%02d", s) : (s % 12 == 0 ? 12 : s % 12) + Dil.c(s < 12 ? "ÖÖ" : "ÖS")) : Tarih.saat(s, d); }

    /* ================= çizim ================= */
    private static int[] gok(int k, boolean g) {
        if (k >= 95) return new int[]{0xFF262B38, 0xFF4B5364};
        if (k >= 71 && k <= 77 || k == 85 || k == 86) return g ? new int[]{0xFF6F8AA6, 0xFFB4C6D8} : new int[]{0xFF2A3547, 0xFF55647A};
        if (k >= 51) return g ? new int[]{0xFF46586B, 0xFF7A8C9D} : new int[]{0xFF1C2431, 0xFF3C485A};
        if (k == 45 || k == 48) return g ? new int[]{0xFF7C8B99, 0xFFAEBAC4} : new int[]{0xFF2B333E, 0xFF505B69};
        if (k == 3) return g ? new int[]{0xFF6682A0, 0xFF9DB2C6} : new int[]{0xFF1D2535, 0xFF424E63};
        return g ? new int[]{0xFF2C74CE, 0xFF83BDF0} : new int[]{0xFF0A0F2C, 0xFF303C70};
    }
    private static final Paint P = new Paint(Paint.ANTI_ALIAS_FLAG);
    private static void bulut(Canvas c, float x, float y, float s, int renk) { P.setColor(renk); c.drawCircle(x - s * 0.24f, y + s * 0.06f, s * 0.17f, P); c.drawCircle(x + s * 0.25f, y + s * 0.07f, s * 0.16f, P); c.drawCircle(x - s * 0.01f, y - s * 0.07f, s * 0.24f, P); c.drawRoundRect(x - s * 0.41f, y, x + s * 0.41f, y + s * 0.23f, s * 0.115f, s * 0.115f, P); }
    /** çok renkli hava simgesi; x, y orta nokta */
    static void simge(Canvas c, int k, boolean g, float x, float y, float s) {
        P.setShader(null);
        P.setStyle(Paint.Style.FILL);
        P.setStrokeCap(Paint.Cap.ROUND);
        if (k <= 1) { gunes(c, g, x, y, s); return; }
        if (k == 2) { gunes(c, g, x + s * 0.17f, y - s * 0.13f, s * 0.72f); bulut(c, x - s * 0.06f, y + s * 0.1f, s * 0.92f, 0xFFFFFFFF); return; }
        float u = k == 3 ? y - s * 0.02f : y - s * 0.13f;
        bulut(c, x, u, s, 0xFFFFFFFF);
        P.setStrokeWidth(s * 0.055f);
        float a = y + s * 0.2f;
        if (k == 45 || k == 48) { P.setColor(0xB3FFFFFF); for (int i = 0; i < 2; i++) c.drawLine(x - s * (0.34f - i * 0.08f), a + i * s * 0.14f, x + s * (0.34f - i * 0.02f), a + i * s * 0.14f, P); }
        else if (k >= 71 && k <= 77 || k == 85 || k == 86) { P.setColor(-1); for (int i = 0; i < 3; i++) c.drawCircle(x + (i - 1) * s * 0.22f, a + s * (i == 1 ? 0.16f : 0.06f), s * 0.05f, P); }
        else if (k >= 51) { P.setColor(0xFF5AC8FA); for (int i = 0; i < 3; i++) c.drawLine(x + (i - 1) * s * 0.22f + s * 0.04f, a - s * 0.01f, x + (i - 1) * s * 0.22f - s * 0.03f, a + s * 0.17f, P); }
        if (k >= 95) { Path p = new Path(); p.moveTo(x + s * 0.05f, y + s * 0.02f); p.lineTo(x - s * 0.1f, y + s * 0.24f); p.lineTo(x, y + s * 0.24f); p.lineTo(x - s * 0.05f, y + s * 0.44f); p.lineTo(x + s * 0.13f, y + s * 0.18f); p.lineTo(x + s * 0.03f, y + s * 0.18f); p.close(); P.setColor(0xFFFFD60A); c.drawPath(p, P); }
    }
    private static void gunes(Canvas c, boolean g, float x, float y, float s) {
        if (!g) { Path p = new Path(), q = new Path(); p.addCircle(x, y, s * 0.32f, Path.Direction.CW); q.addCircle(x + s * 0.17f, y - s * 0.13f, s * 0.28f, Path.Direction.CW); p.op(q, Path.Op.DIFFERENCE); P.setColor(0xFFF2F2F7); c.drawPath(p, P); return; }
        P.setColor(0xFFFFD60A);
        c.drawCircle(x, y, s * 0.215f, P);
        P.setStrokeWidth(s * 0.065f);
        for (int i = 0; i < 8; i++) { double a = i * Math.PI / 4; float m = (float) Math.cos(a), n = (float) Math.sin(a); c.drawLine(x + m * s * 0.33f, y + n * s * 0.33f, x + m * s * 0.42f, y + n * s * 0.42f, P); }
    }
    private static String yd(Veri v) { return Dil.c("Y:") + derece(v.gy[0]) + " " + Dil.c("D:") + derece(v.gd[0]); }
    /** ana ekran araç takımı */
    static void aracCiz(Canvas c, float w, float h, boolean orta) {
        List<Yer> l = yerler();
        Veri v = l.isEmpty() ? null : l.get(0).v;
        TextPaint t = new TextPaint(Paint.ANTI_ALIAS_FLAG);
        int[] g = v == null ? new int[]{0xFF2C74CE, 0xFF83BDF0} : gok(v.kod, v.gun);
        P.setShader(new LinearGradient(0, 0, 0, h, g[0], g[1], Shader.TileMode.CLAMP));
        P.setColor(-1);
        P.setStyle(Paint.Style.FILL);
        c.drawRect(0, 0, w, h, P);
        P.setShader(null);
        float m = Ui.dpf(16);
        t.setColor(-1);
        if (v == null) {
            simge(c, 2, true, m + Ui.dpf(17), m + Ui.dpf(16), Ui.dpf(38));
            t.setTypeface(Ui.S); t.setTextSize(Ui.dpf(15));
            String s = Dil.c(l.isEmpty() ? "Hava durumu için bir şehir seçin" : "Hava durumu alınamadı");
            StaticLayout y = StaticLayout.Builder.obtain(s, 0, s.length(), t, (int) (w - 2 * m)).build();
            c.save(); c.translate(m, h - m - y.getHeight()); y.draw(c); c.restore();
            return;
        }
        t.setTypeface(Ui.S); t.setTextSize(Ui.dpf(16));
        c.drawText(TextUtils.ellipsize(l.get(0).ad, t, (orta ? w * 0.6f : w) - 2 * m, TextUtils.TruncateAt.END).toString(), m, m + Ui.dpf(12), t);
        t.setTypeface(Ui.L); t.setTextSize(Ui.dpf(46));
        c.drawText(derece(v.t), m - Ui.dpf(2), m + Ui.dpf(56), t);
        t.setTypeface(Ui.S); t.setTextSize(Ui.dpf(13));
        String d = TextUtils.ellipsize(Dil.c(durum(v.kod)), t, orta ? w * 0.45f : w - 2 * m, TextUtils.TruncateAt.END).toString();
        if (!orta) {
            simge(c, v.kod, v.gun, m + Ui.dpf(9), h - m - Ui.dpf(41), Ui.dpf(23));
            c.drawText(d, m, h - m - Ui.dpf(17), t);
            c.drawText(yd(v), m, h - m, t);
            return;
        }
        t.setTextAlign(Paint.Align.RIGHT);
        simge(c, v.kod, v.gun, w - m - Ui.dpf(9), m + Ui.dpf(7), Ui.dpf(23));
        c.drawText(d, w - m, m + Ui.dpf(36), t);
        c.drawText(yd(v), w - m, m + Ui.dpf(53), t);
        t.setTextAlign(Paint.Align.CENTER);
        for (int i = 0; i < 6 && v.ilk + i + 1 < v.ss.length; i++) {
            int n = v.ilk + i + 1;
            float x = m + (w - 2 * m) * (i + 0.5f) / 6;
            t.setTypeface(Ui.S); t.setTextSize(Ui.dpf(12)); t.setColor(0xB3FFFFFF);
            c.drawText(saat(v.ss[n], true), x, h - Ui.dpf(58), t);
            simge(c, v.sk[n], v.sg[n], x, h - Ui.dpf(41), Ui.dpf(22));
            t.setTextSize(Ui.dpf(15)); t.setColor(-1);
            c.drawText(derece(v.st[n]), x + Ui.dpf(1.5f), h - Ui.dpf(15), t);
        }
    }
    /** gökyüzü: renk geçişi, güneş parıltısı, yıldız, bulut, yağmur ve kar */
    private static final class Gok extends View {
        private Veri v;
        private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final float[] r = new float[360];
        private boolean oynat;
        private Bitmap bulut;
        Gok(Context c) { super(c); Random z = new Random(7); for (int i = 0; i < r.length; i++) r[i] = z.nextFloat(); }
        void ver(Veri v) { this.v = v; invalidate(); }
        void oynat(boolean b) { oynat = b; invalidate(); }
        @Override protected void onDraw(Canvas c) {
            float w = getWidth(), h = getHeight(), t = SystemClock.uptimeMillis() / 1000f;
            int k = v == null ? 1 : v.kod;
            boolean g = v == null || v.gun, hareket = false;
            int[] q = gok(k, g);
            p.setShader(new LinearGradient(0, 0, 0, h, q[0], q[1], Shader.TileMode.CLAMP));
            p.setAlpha(255);
            p.setStyle(Paint.Style.FILL);
            c.drawRect(0, 0, w, h, p);
            p.setShader(null);
            if (k <= 2 && g) { p.setShader(new RadialGradient(w * 0.84f, h * 0.05f, w * 0.75f, new int[]{0xCCFFF6D8, 0x40FFE9A8, 0}, new float[]{0, 0.28f, 1}, Shader.TileMode.CLAMP)); c.drawRect(0, 0, w, h, p); p.setShader(null); }
            if (k <= 2 && !g) { p.setColor(-1); for (int i = 0; i < 90; i++) { p.setAlpha((int) (70 + 150 * Math.abs(Math.sin(t * 0.6f + i)) * r[i])); c.drawCircle(r[i] * w, r[i + 90] * h * 0.7f, Ui.dpf(0.5f + r[i + 180] * 0.8f), p); } hareket = true; }
            if (k >= 2) {
                if (bulut == null) bulut = bulutYap();
                p.setAlpha(k == 2 ? 120 : g ? 150 : 70);
                for (int i = 0; i < (k == 2 ? 3 : 6); i++) { float s = w * (0.9f + r[i] * 0.7f), x = (r[i + 20] * (w + s) + t * Ui.dpf(5 + 5 * r[i + 40])) % (w + s) - s; c.drawBitmap(bulut, null, new RectF(x, h * (0.02f + r[i + 60] * 0.3f), x + s, h * (0.02f + r[i + 60] * 0.3f) + s * 0.5f), p); }
                hareket = true;
            }
            boolean kar = k >= 71 && k <= 77 || k == 85 || k == 86;
            if (k >= 51) {
                p.setColor(-1);
                p.setStrokeWidth(Ui.dpf(1.1f));
                for (int i = 0; i < 110; i++) {
                    float hiz = kar ? 0.07f + 0.06f * r[i + 110] : 1.1f + 0.7f * r[i + 110], y = (r[i] + t * hiz) % 1 * h * 1.05f, x = r[i + 220] * w * 1.1f + (kar ? (float) Math.sin(t + i) * Ui.dpf(9) : -y * 0.06f);
                    if (kar) { p.setAlpha(190); c.drawCircle(x, y, Ui.dpf(1.2f + 1.6f * r[i + 110]), p); } else { p.setAlpha(70); c.drawLine(x, y, x - Ui.dpf(1.2f), y + Ui.dpf(17), p); }
                }
                hareket = true;
            }
            if (oynat && hareket && !Ui.hareketAz()) postInvalidateDelayed(k >= 51 && !kar ? 16 : 33);
        }
        private static Bitmap bulutYap() {
            Bitmap b = Bitmap.createBitmap(300, 150, Bitmap.Config.ARGB_8888);
            Canvas c = new Canvas(b);
            Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
            float[][] t = {{80, 90, 62}, {140, 66, 66}, {205, 84, 64}, {250, 100, 46}, {45, 104, 42}, {150, 104, 46}};
            for (float[] x : t) { p.setShader(new RadialGradient(x[0], x[1], x[2], new int[]{0xB3FFFFFF, 0x66FFFFFF, 0}, new float[]{0, 0.5f, 1}, Shader.TileMode.CLAMP)); c.drawCircle(x[0], x[1], x[2], p); }
            return b;
        }
    }

    /* ================= ekran ================= */
    private Gok gok;
    private FrameLayout dis;
    private int sira;
    private LinearLayout nokta;
    private ScrollView kay;
    private float ix, iy;
    @Override String ad() { return ""; }
    @Override boolean koyuZemin() { return true; }
    @Override int zemin() { return 0xFF2C74CE; }
    @Override void kaydi(int y, int ilk) { }
    @Override View kur() {
        kok.setBackgroundColor(0);
        cubuk.setVisibility(View.GONE);
        cizgi.setVisibility(View.GONE);
        gok = new Gok(a);
        dis = new FrameLayout(a);
        LinearLayout t = altCubuk();
        t.setBackgroundColor(0x33000000);
        t.addView(new View(a), Ui.lp(56, 1));
        nokta = Ui.yatay(a);
        nokta.setGravity(Gravity.CENTER);
        t.addView(nokta, Ui.lp(0, 49, 1));
        t.addView(Ui.simgeDugme(a, "list", -1, "Şehirler", () -> git(new Liste())), Ui.lp(56, 49));
        return dis;
    }
    /** gökyüzü alt çubuğun da altına uzanır */
    @Override View gorunum(Pencere p) {
        View l = super.gorunum(p);
        FrameLayout f = new FrameLayout(a);
        f.addView(gok, new FrameLayout.LayoutParams(-1, -1));
        f.addView(l, new FrameLayout.LayoutParams(-1, -1));
        kok = f;
        return f;
    }
    @Override void altPay(int b) { }
    @Override void paylar() { super.paylar(); if (kok == null) return; dis.setPadding(0, a.ustPay, 0, 0); }
    @Override void goster() { super.goster(); sira = Math.min(sira, Math.max(0, yerler().size() - 1)); ciz(); gok.oynat(true); tazele(a, this::ciz); }
    @Override void gizle() { super.gizle(); gok.oynat(false); }
    private void ciz() {
        if (dis == null) return;
        List<Yer> l = yerler();
        nokta.removeAllViews();
        for (int i = 0; i < l.size() && l.size() > 1; i++) { if (l.get(i).konum) nokta.addView(Ui.simge(a, "pointer", 10, i == sira ? -1 : 0x66FFFFFF), Ui.lp(12, 12, 4, 0, 4, 0)); else { View v = new View(a); v.setBackground(Ui.kutu(i == sira ? -1 : 0x66FFFFFF, 4)); nokta.addView(v, Ui.lp(7, 7, 4, 0, 4, 0)); } }
        int eski = kay == null ? 0 : kay.getScrollY();
        dis.removeAllViews();
        kay = null;
        if (l.isEmpty()) { gok.ver(null); dis.addView(karsila()); return; }
        Yer y = l.get(sira);
        gok.ver(y.v);
        kay = new ScrollView(a) {
            @Override public boolean onInterceptTouchEvent(MotionEvent e) {
                if (e.getActionMasked() == MotionEvent.ACTION_DOWN) { ix = e.getX(); iy = e.getY(); }
                return super.onInterceptTouchEvent(e);
            }
            @Override public boolean onTouchEvent(MotionEvent e) { if (e.getActionMasked() == MotionEvent.ACTION_UP && Math.abs(e.getX() - ix) > Ui.dp(70) && Math.abs(e.getX() - ix) > Math.abs(e.getY() - iy) * 2) gec(e.getX() < ix ? 1 : -1); return super.onTouchEvent(e); }
        };
        kay.setVerticalScrollBarEnabled(false);
        kay.addView(sayfaYap(y));
        dis.addView(kay, new FrameLayout.LayoutParams(-1, -1));
        ScrollView k = kay;
        if (eski > 0) k.post(() -> k.scrollTo(0, eski));
    }
    private void gec(int n) {
        int y = sira + n * (Dil.sagdan() ? -1 : 1);
        if (y < 0 || y >= yerler().size()) return;
        sira = y;
        kay = null;
        float w = dis.getWidth() * n;
        dis.animate().translationX(-w).alpha(0).setDuration(Ui.sure(150)).withEndAction(() -> { ciz(); dis.setTranslationX(w); new Yay(0.4f, 1, 0, t -> { dis.setTranslationX((1 - t) * w); dis.setAlpha(Ui.sinir(t * 1.5f, 0, 1)); }).git(1, null); });
    }
    private View karsila() {
        LinearLayout l = Ui.dikey(a);
        l.setGravity(Gravity.CENTER);
        Ui.ic(l, 32, 0, 32, 40);
        View s = new View(a) { @Override protected void onDraw(Canvas c) { simge(c, 2, true, getWidth() / 2f, getHeight() / 2f, getHeight()); } };
        l.addView(s, Ui.lp(120, 120));
        l.addView(Ui.ortala(Ui.yazi(a, Dil.c("Hava Durumu"), 32, Ui.B, -1)), Ui.lp(-1, -2, 0, 10, 0, 8));
        l.addView(Ui.ortala(Ui.yazi(a, Dil.c("Tahmin için bulunduğunuz yeri kullanın ya da bir şehir arayın. Seçtiğiniz yerin yaklaşık koordinatı hava verisi almak için open-meteo.com’a gönderilir."), 16, Ui.R, 0xE6FFFFFF)), Ui.lp(-1, -2, 0, 0, 0, 26));
        TextView k = Ui.ortala(Ui.yazi(a, Dil.c("Konumumu Kullan"), 17, Ui.S, 0xFF1F66BF)), b = Ui.ortala(Ui.yazi(a, Dil.c("Şehir Ara"), 17, Ui.S, -1));
        k.setBackground(Ui.kutu(-1, 12));
        b.setBackground(Ui.kutu(0x33FFFFFF, 12));
        k.setOnClickListener(v -> konumAl());
        b.setOnClickListener(v -> git(new Liste()));
        l.addView(Ui.solan(k, 0.6f), Ui.lp(-1, 50, 0, 0, 0, 10));
        l.addView(Ui.solan(b, 0.6f), Ui.lp(-1, 50));
        return l;
    }
    private void konumAl() {
        if (a.checkSelfPermission(Manifest.permission.ACCESS_COARSE_LOCATION) != 0) { a.izin(new String[]{Manifest.permission.ACCESS_COARSE_LOCATION}, (k, i) -> { if (a.checkSelfPermission(Manifest.permission.ACCESS_COARSE_LOCATION) == 0) konumAl(); else Ui.bildir(a, "Konum izni verilmedi", "Bunun yerine şehir arayabilirsiniz."); }); return; }
        LocationManager m = a.getSystemService(LocationManager.class);
        Ui.kisa(a, "Konum alınıyor…");
        Location son = null;
        String sag = null;
        for (String p : m.getProviders(true)) { try { Location x = m.getLastKnownLocation(p); if (x != null && (son == null || x.getTime() > son.getTime())) son = x; } catch (SecurityException ignored) { } if (!p.equals(LocationManager.PASSIVE_PROVIDER) && (sag == null || p.equals(LocationManager.NETWORK_PROVIDER))) sag = p; }
        if (son != null && System.currentTimeMillis() - son.getTime() < 6 * 3600000L) { konumGeldi(son); return; }
        if (sag == null) { Ui.bildir(a, "Konum kapalı", "Telefonun konum özelliğini açın ya da şehir arayın."); return; }
        Location eski = son;
        boolean[] bitti = {false};
        LocationListener d = new LocationListener() {
            @Override public void onLocationChanged(Location x) { if (!bitti[0]) { bitti[0] = true; m.removeUpdates(this); konumGeldi(x); } }
            @Override public void onStatusChanged(String p, int s, Bundle b) { } @Override public void onProviderEnabled(String p) { } @Override public void onProviderDisabled(String p) { }
        };
        try { m.requestLocationUpdates(sag, 0, 0, d, Looper.getMainLooper()); } catch (SecurityException | IllegalArgumentException e) { return; }
        ana.postDelayed(() -> { if (!bitti[0]) { bitti[0] = true; m.removeUpdates(d); if (eski != null) konumGeldi(eski); else Ui.bildir(a, "Konum alınamadı", "Bunun yerine şehir arayabilirsiniz."); } }, 15000);
    }
    private void konumGeldi(Location x) {
        Yer y = new Yer();
        y.konum = true; y.en = yuvar(x.getLatitude()); y.boy = yuvar(x.getLongitude()); y.ad = Dil.c("Konumum");
        new Thread(() -> {
            if (Geocoder.isPresent()) try { List<Address> l = new Geocoder(a, Dil.yerel()).getFromLocation(y.en, y.boy, 1); if (l != null && !l.isEmpty()) { Address d = l.get(0); String s = d.getLocality() != null ? d.getLocality() : d.getSubAdminArea() != null ? d.getSubAdminArea() : d.getAdminArea(); if (s != null) y.ad = s; } } catch (IOException | RuntimeException ignored) { }
            ana.post(() -> { yerler().removeIf(o -> o.konum); yerler().add(0, y); yaz(); sira = 0; ciz(); tazele(a, this::ciz); });
        }).start();
    }
    private LinearLayout kartYap(String simge, String ad) {
        LinearLayout k = Ui.dikey(a);
        k.setBackground(Ui.kutu(0x2E0C2A4D, 15));
        Ui.ic(k, 14, 11, 14, 12);
        LinearLayout b = Ui.yatay(a);
        b.addView(Ui.simge(a, simge, 13, 0x99FFFFFF), Ui.lp(15, 15, 0, 0, 5, 0));
        b.addView(Ui.tek(Ui.yazi(a, Dil.c(ad).toUpperCase(Dil.yerel()), 12, Ui.S, 0x99FFFFFF)), Ui.lp(0, -2, 1));
        k.addView(b);
        return k;
    }
    private View sayfaYap(Yer y) {
        LinearLayout l = Ui.dikey(a);
        Ui.ic(l, 16, 20, 16, 30);
        Veri v = y.v;
        if (y.konum) l.addView(Ui.ortala(Ui.yazi(a, Dil.c("Konumum").toUpperCase(Dil.yerel()), 12, Ui.S, -1)));
        l.addView(Ui.tek(Ui.ortala(Ui.yazi(a, y.ad, 35, Ui.R, -1))), Ui.lp(-1, -2));
        if (v == null) { l.addView(Ui.ortala(Ui.yazi(a, Dil.c("Yükleniyor…"), 20, Ui.R, 0xCCFFFFFF)), Ui.lp(-1, -2, 0, 12, 0, 0)); l.addView(Ui.ortala(Ui.yazi(a, Dil.c("İnternet bağlantınızı denetleyin."), 15, Ui.R, 0x99FFFFFF)), Ui.lp(-1, -2, 0, 8, 0, 0)); return l; }
        TextView t = Ui.ortala(Ui.yazi(a, derece(v.t), 100, Ui.L, -1));
        Ui.ic(t, 24, 0, 0, 0);
        l.addView(t, Ui.lp(-1, -2, 0, -6, 0, -4));
        l.addView(Ui.ortala(Ui.yazi(a, Dil.c(durum(v.kod)), 20, Ui.M, 0xE6FFFFFF)));
        l.addView(Ui.ortala(Ui.yazi(a, yd(v), 20, Ui.M, -1)), Ui.lp(-1, -2, 0, 3, 0, 40));
        /* saatlik */
        LinearLayout k = kartYap("clock", "Saatlik Tahmin");
        HorizontalScrollView hs = new HorizontalScrollView(a);
        hs.setHorizontalScrollBarEnabled(false);
        LinearLayout s = Ui.yatay(a);
        String dogus = null, batis = null;
        for (int i = 0; i < 25 && v.ilk + i < v.ss.length; i++) {
            int n = v.ilk + i;
            s.addView(saatlik(i == 0 ? Dil.c("Şimdi") : saat(v.ss[n], true), v.sk[n], v.sg[n], v.sy[n], i == 0 ? derece(v.t) : derece(v.st[n])), Ui.lp(-2, -2));
            for (int g = 0; g < v.dogus.length; g++) {
                if (v.dogus[g].startsWith(v.ss[n].substring(0, 13)) && !v.dogus[g].equals(dogus)) { dogus = v.dogus[g]; s.addView(saatlik(saat(dogus, false), -1, true, 0, Dil.c("Gün Doğumu"))); }
                if (v.batis[g].startsWith(v.ss[n].substring(0, 13)) && !v.batis[g].equals(batis)) { batis = v.batis[g]; s.addView(saatlik(saat(batis, false), -2, true, 0, Dil.c("Gün Batımı"))); }
            }
        }
        hs.addView(s);
        View c0 = new View(a);
        c0.setBackgroundColor(0x33FFFFFF);
        k.addView(c0, Ui.lp(-1, 0.5f, 0, 9, 0, 0));
        k.addView(hs, Ui.lp(-1, -2, -6, 10, -6, 0));
        l.addView(k);
        /* 10 günlük */
        LinearLayout g = kartYap("calendar", "10 Günlük Tahmin");
        double enAz = 99, enCok = -99;
        for (double x : v.gd) enAz = Math.min(enAz, x);
        for (double x : v.gy) enCok = Math.max(enCok, x);
        for (int i = 0; i < v.gt.length; i++) {
            int n = i;
            View c = new View(a);
            c.setBackgroundColor(0x33FFFFFF);
            g.addView(c, Ui.lp(-1, 0.5f, 0, i == 0 ? 9 : 0, 0, 0));
            double az = enAz, cok = enCok;
            String gunAd = i == 0 ? Dil.c("Bugün") : Tarih.gunKisa(Tarih.haftaGunu(new GregorianCalendar(Integer.parseInt(v.gt[i].substring(0, 4)), Integer.parseInt(v.gt[i].substring(5, 7)) - 1, Integer.parseInt(v.gt[i].substring(8, 10)))));
            View r = new View(a) {
                private final TextPaint q = new TextPaint(Paint.ANTI_ALIAS_FLAG);
                @Override protected void onDraw(Canvas x) {
                    float w = getWidth(), m = getHeight() / 2f, o = m + Ui.dpf(7);
                    q.setTypeface(Ui.S); q.setTextSize(Ui.dpf(20)); q.setColor(-1); q.setTextAlign(Paint.Align.LEFT);
                    x.drawText(gunAd, 0, o, q);
                    boolean yag = v.go[n] >= 20 && v.gk[n] >= 51;
                    simge(x, v.gk[n], true, w * 0.33f, yag ? m - Ui.dpf(6) : m, Ui.dpf(29));
                    if (yag) { q.setTextSize(Ui.dpf(11.5f)); q.setColor(0xFF8AD8FF); q.setTextAlign(Paint.Align.CENTER); x.drawText(Dil.yuzde(v.go[n]), w * 0.33f, m + Ui.dpf(19), q); }
                    q.setTextAlign(Paint.Align.RIGHT); q.setTextSize(Ui.dpf(20)); q.setColor(0x99FFFFFF);
                    x.drawText(derece(v.gd[n]), w * 0.54f, o, q);
                    q.setColor(-1);
                    x.drawText(derece(v.gy[n]), w, o, q);
                    float b = w * 0.57f, e = w - Ui.dpf(46), k = Math.max(0.1f, (float) (cok - az)), s0 = b + (float) (v.gd[n] - az) / k * (e - b), s1 = b + (float) (v.gy[n] - az) / k * (e - b), y = Ui.dpf(2.3f);
                    P.setShader(null); P.setStyle(Paint.Style.FILL); P.setColor(0x33000000);
                    x.drawRoundRect(b, m - y, e, m + y, y, y, P);
                    P.setShader(new LinearGradient(s0, 0, Math.max(s0 + 1, s1), 0, sicak(v.gd[n]), sicak(v.gy[n]), Shader.TileMode.CLAMP));
                    P.setColor(-1);
                    x.drawRoundRect(s0, m - y, Math.max(s0 + 2 * y, s1), m + y, y, y, P);
                    P.setShader(null);
                    if (n == 0) { float z = b + (float) Ui.sinir((float) (v.t - az) / k, 0, 1) * (e - b); P.setColor(0x66000000); x.drawCircle(z, m, y * 1.9f, P); P.setColor(-1); x.drawCircle(z, m, y * 1.25f, P); }
                }
            };
            r.setContentDescription(gunAd + ", " + Dil.c(durum(v.gk[i])) + ", " + derece(v.gd[i]) + " / " + derece(v.gy[i]));
            g.addView(r, Ui.lp(-1, 47));
        }
        l.addView(g, Ui.lp(-1, -2, 0, 10, 0, 0));
        /* kareler */
        boolean gunduz = v.gun;
        double uv = v.uv[0];
        String simdi = zaman(v, System.currentTimeMillis());
        boolean batacak = simdi.compareTo(v.batis[0]) < 0 && simdi.compareTo(v.dogus[0]) >= 0;
        String[][] q = {
            {"sunmin", "UV İndeksi", "" + Math.round(uv), uv < 3 ? "Düşük" : uv < 6 ? "Orta" : uv < 8 ? "Yüksek" : "Çok Yüksek", "Günün en yüksek değeri."},
            {"sunmin", batacak ? "Gün Batımı" : "Gün Doğumu", saat(batacak ? v.batis[0] : simdi.compareTo(v.dogus[0]) < 0 ? v.dogus[0] : v.dogus[Math.min(1, v.dogus.length - 1)], false), null, Dil.c(batacak ? "Gün doğumu:" : "Gün batımı:") + " " + saat(batacak ? v.dogus[0] : v.batis[0], false)},
            {"wave", "Rüzgâr", Math.round(v.ruz) + "", "km/sa", Dil.c("Yön:") + " " + yon(v.yon)},
            {"drop", "Yağış", String.format(Dil.yerel(), v.top[0] < 10 ? "%.1f" : "%.0f", v.top[0]), "mm", "Bugün beklenen toplam."},
            {"timer", "Hissedilen", derece(v.his), null, v.his > v.t + 1 ? "Nem havayı daha sıcak hissettiriyor." : v.his < v.t - 1 ? "Rüzgâr havayı daha soğuk hissettiriyor." : "Gerçek sıcaklığa yakın."},
            {"drop", "Nem", Dil.yuzde(Math.round(v.nem)), null, null},
            {"eye", "Görüş", v.gorus >= 10 ? Math.round(v.gorus) + "" : String.format(Dil.yerel(), "%.1f", v.gorus), "km", v.gorus >= 10 ? "Görüş açık." : "Görüş azalmış."},
            {"stopwatch", "Basınç", String.format(Dil.yerel(), "%,d", Math.round(v.basinc)), "hPa", null}};
        for (int i = 0; i < q.length; i += 2) {
            LinearLayout r = Ui.yatay(a);
            for (int j = 0; j < 2; j++) {
                String[] x = q[i + j];
                LinearLayout o = kartYap(x[0], x[1]);
                o.addView(Ui.yazi(a, x[2], 33, Ui.R, -1), Ui.lp(-2, -2, 0, 7, 0, 0));
                if (x[3] != null) o.addView(Ui.yazi(a, Dil.c(x[3]), 20, Ui.S, -1));
                o.addView(new View(a), Ui.lp(1, 0, 1));
                if (x[4] != null) o.addView(Ui.yazi(a, Dil.c(x[4]), 15, Ui.R, -1));
                r.addView(o, Ui.lp(0, 168, 1));
                if (j == 0) r.addView(new View(a), Ui.lp(10, 1));
            }
            l.addView(r, Ui.lp(-1, -2, 0, 10, 0, 0));
        }
        l.addView(Ui.ortala(Ui.yazi(a, Dil.f("Hava verileri: Open-Meteo.com (CC BY 4.0)\nGüncellendi: %s", Tarih.kisa(v.zaman)), 12.5f, Ui.R, 0x99FFFFFF)), Ui.lp(-1, -2, 0, 20, 0, 0));
        return l;
    }
    private View saatlik(String ust, int k, boolean g, int olasilik, String alt) {
        LinearLayout o = Ui.dikey(a);
        o.setGravity(Gravity.CENTER_HORIZONTAL);
        Ui.ic(o, 8, 0, 8, 0);
        o.setMinimumWidth(Ui.dp(56));
        o.addView(Ui.yazi(a, ust, 15, Ui.S, -1));
        boolean yag = olasilik >= 20 && k >= 51;
        View s = new View(a) {
            @Override protected void onDraw(Canvas c) {
                float x = getWidth() / 2f, y = getHeight() / 2f;
                if (k >= 0) { simge(c, k, g, x, yag ? y - Ui.dpf(6) : y, Ui.dpf(29)); if (yag) { TextPaint q = new TextPaint(Paint.ANTI_ALIAS_FLAG); q.setTypeface(Ui.S); q.setTextSize(Ui.dpf(11.5f)); q.setColor(0xFF8AD8FF); q.setTextAlign(Paint.Align.CENTER); c.drawText(Dil.yuzde(olasilik), x, y + Ui.dpf(19), q); } return; }
                P.setShader(null); P.setStyle(Paint.Style.FILL); P.setColor(0xFFFFD60A);
                c.save(); c.clipRect(0, 0, getWidth(), y + Ui.dpf(5)); c.drawCircle(x, y + Ui.dpf(5), Ui.dpf(7), P); c.restore();
                P.setColor(-1); P.setStrokeWidth(Ui.dpf(2)); c.drawLine(x - Ui.dpf(12), y + Ui.dpf(8), x + Ui.dpf(12), y + Ui.dpf(8), P);
                float q = y - Ui.dpf(9), d = Ui.dpf(3.5f) * (k == -1 ? 1 : -1); c.drawLine(x, q - Ui.dpf(3.5f), x, q + Ui.dpf(3.5f), P); c.drawLine(x - Ui.dpf(3.5f), q, x, q - d, P); c.drawLine(x + Ui.dpf(3.5f), q, x, q - d, P);
            }
        };
        o.addView(s, Ui.lp(36, 46));
        o.addView(Ui.yazi(a, alt, k < 0 ? 17 : 20, Ui.S, -1));
        return o;
    }
    private static int sicak(double d) {
        double[] s = {-10, 0, 10, 18, 25, 32, 40};
        int[] r = {0xFF5E7CE2, 0xFF4BA3F5, 0xFF52CDD8, 0xFF8FDA6A, 0xFFF7D13E, 0xFFF99D30, 0xFFF0503A};
        if (d <= s[0]) return r[0];
        for (int i = 1; i < s.length; i++) if (d <= s[i]) return Ui.karis(r[i - 1], r[i], (float) ((d - s[i - 1]) / (s[i] - s[i - 1])));
        return r[6];
    }
    private static String yon(double d) { String[] y = {"K", "KD", "D", "GD", "G", "GB", "B", "KB"}; return Dil.c("yon:" + y[(int) Math.round(d / 45) % 8]).replace("yon:", ""); }

    /* ================= şehir listesi ================= */
    private final class Liste extends Ekran {
        private LinearLayout l;
        private String q = "";
        private int no;
        @Override String ad() { return Dil.c("Hava Durumu"); }
        @Override boolean koyuZemin() { return true; }
        @Override boolean buyukBaslik() { return true; }
        @Override View kur() {
            LinearLayout k = sayfa();
            k.addView(new Ui.Arama(a, "Şehir arayın", -1, 0x99EBEBF5, 0x3D767680, s -> { q = s.trim(); ara(); }), Ui.lp(-1, 36, 0, 0, 0, 14));
            l = Ui.dikey(a);
            k.addView(l);
            return kaydir(k);
        }
        @Override void goster() { super.goster(); doldur(); }
        private void doldur() {
            l.removeAllViews();
            if (yerler().stream().noneMatch(y -> y.konum)) l.addView(satir("Konumumu Kullan", "pointer", () -> { don(); konumAl(); }), Ui.lp(-1, 50, 0, 0, 0, 10));
            for (Yer y : new ArrayList<>(yerler())) {
                FrameLayout f = new FrameLayout(a);
                Veri v = y.v;
                int[] g = gok(v == null ? 1 : v.kod, v == null || v.gun);
                android.graphics.drawable.GradientDrawable d = new android.graphics.drawable.GradientDrawable(android.graphics.drawable.GradientDrawable.Orientation.TOP_BOTTOM, g);
                d.setCornerRadius(Ui.dpf(22));
                LinearLayout s = Ui.dikey(a);
                s.addView(Ui.tek(Ui.yazi(a, y.ad, 24, Ui.B, -1)));
                if (v != null) s.addView(Ui.yazi(a, y.konum ? Dil.c("Konumum") : saat(zaman(v, System.currentTimeMillis()), false), 15, Ui.S, 0xE6FFFFFF));
                f.addView(s, Ui.fp(210, -2, Gravity.TOP | Gravity.START, 16, 12, 0, 0));
                if (v != null) {
                    f.addView(Ui.yazi(a, derece(v.t), 52, Ui.L, -1), Ui.fp(-2, -2, Gravity.TOP | Gravity.END, 0, 6, 14, 0));
                    f.addView(Ui.yazi(a, Dil.c(durum(v.kod)), 15, Ui.M, -1), Ui.fp(-2, -2, Gravity.BOTTOM | Gravity.START, 16, 0, 0, 12));
                    f.addView(Ui.yazi(a, yd(v), 15, Ui.M, -1), Ui.fp(-2, -2, Gravity.BOTTOM | Gravity.END, 0, 0, 16, 12));
                }
                f.setOnClickListener(w -> { sira = yerler().indexOf(y); don(); });
                Kayar k = new Kayar(a, f, 0, "Sil", 0xFFFF453A, () -> { yerler().remove(y); yaz(); doldur(); });
                f.setBackground(d);
                k.setBackground(Ui.kutu(0xFFFF453A, 22));
                k.setClipToOutline(true);
                f.getLayoutParams().height = -1;
                l.addView(k, Ui.lp(-1, 116, 0, 0, 0, 10));
            }
        }
        private View satir(String s, String simge, Runnable r) { LinearLayout o = Ui.yatay(a); o.setBackground(Ui.kutu(0xFF1C1C1E, 12)); o.addView(Ui.simge(a, simge, 19, 0xFF0A84FF), Ui.lp(22, 22, 16, 0, 12, 0)); o.addView(Ui.yazi(a, Dil.c(s), 17, Ui.R, 0xFF0A84FF)); o.setOnClickListener(v -> r.run()); return Ui.solan(o, 0.6f); }
        private void ara() {
            int n = ++no;
            if (q.length() < 2) { doldur(); return; }
            String s = q;
            ana.postDelayed(() -> { if (n == no) is.execute(() -> {
                List<Yer> b = new ArrayList<>();
                List<String> alt = new ArrayList<>();
                boolean hata = false;
                try {
                    JSONArray j = new JSONObject(indir("https://geocoding-api.open-meteo.com/v1/search?count=10&format=json&language=" + Dil.KOD[Dil.no] + "&name=" + URLEncoder.encode(s, "UTF-8"))).optJSONArray("results");
                    for (int i = 0; j != null && i < j.length(); i++) { JSONObject o = j.getJSONObject(i); Yer y = new Yer(); y.ad = o.getString("name"); y.en = yuvar(o.getDouble("latitude")); y.boy = yuvar(o.getDouble("longitude")); b.add(y); String e = o.optString("admin1"), u = o.optString("country"); alt.add((e.isEmpty() || e.equals(y.ad) ? "" : e + ", ") + u); }
                } catch (IOException | JSONException | RuntimeException e) { hata = true; }
                boolean h = hata;
                ana.post(() -> {
                    if (n != no) return;
                    l.removeAllViews();
                    if (b.isEmpty()) { l.addView(Ui.ortala(Ui.yazi(a, Dil.c(h ? "Bağlantı kurulamadı." : "Sonuç Yok"), 17, Ui.R, 0x99EBEBF5)), Ui.lp(-1, 120)); return; }
                    for (int i = 0; i < b.size(); i++) {
                        Yer y = b.get(i);
                        LinearLayout o = Ui.dikey(a);
                        Ui.ic(o, 4, 11, 4, 11);
                        o.addView(Ui.yazi(a, y.ad, 17, Ui.S, -1));
                        o.addView(Ui.yazi(a, alt.get(i), 14, Ui.R, 0x99EBEBF5), Ui.lp(-2, -2, 0, 2, 0, 0));
                        o.setOnClickListener(v -> { Ui.klavye(o, false); if (yerler().stream().noneMatch(x -> x.en == y.en && x.boy == y.boy)) { yerler().add(y); yaz(); } sira = yerler().size() - 1; don(); });
                        l.addView(Ui.solan(o));
                        View c = new View(a);
                        c.setBackgroundColor(0xA6545458);
                        l.addView(c, Ui.lp(-1, 0.5f));
                    }
                });
            }); }, 350);
        }
    }
}
