package tr.com.talaos.mobil;

import android.content.Context;
import android.content.pm.*;
import android.graphics.*;
import android.graphics.drawable.*;
import android.os.*;
import java.util.*;
import java.util.concurrent.*;

/** İkonların iOS 18 görünümleri: açık, koyu, renklendirilmiş. Android ikonları da aynı biçime girer. */
final class Ikonlar {
    static final int N = 256;
    static final class R {
        final Bitmap tam, kesik;
        /** Cam görünümünde zeminsiz işaret; ötekilerde boş */
        Bitmap isaret;
        R(Bitmap t) { tam = kucult(t); kesik = kes(tam); kesik.setHasMipMap(true); }
        R(Bitmap t, Bitmap i) { this(t); isaret = kes(kucult(i)); isaret.setHasMipMap(true); }
        int boy() { return tam.getAllocationByteCount() + (kesik.getAllocationByteCount() + (isaret == null ? 0 : isaret.getAllocationByteCount())) * 4 / 3; }
    }
    interface Gelen { void geldi(R r); }
    /** son kullanılanlar; ekranda duran ikonlar resimlerini ayrıca tutar, eski görünümlerinkiler kendiliğinden çıkar */
    private static final android.util.LruCache<String, R> bellek = new android.util.LruCache<String, R>(40 << 20) { @Override protected int sizeOf(String k, R r) { return r.boy(); } };
    static void bosalt(int kalan) { bellek.trimToSize(kalan); }
    /** en büyük ikonun ekrandaki boyundan fazlası saklanmaz */
    private static Bitmap kucult(Bitmap b) { int n = Math.min(N, Math.round(Ui.dpf(68))); return b.getWidth() <= n ? b : Bitmap.createScaledBitmap(b, n, n, true); }
    private static final ExecutorService is = Executors.newFixedThreadPool(3);
    private static final Handler ana = new Handler(Looper.getMainLooper());
    private Ikonlar() {}

    /** 0 açık, 1 koyu, 2 renklendirilmiş, 3 cam. Ayar: 0 Otomatik, 1 Koyu, 2 Açık, 3 Renklendirilmiş, 4 Cam */
    static int kip() { switch (Ayar.yerel.getInt("ikon_kip", 0)) { case 1: return 1; case 2: return 0; case 3: return 2; case 4: return 3; default: return Ui.koyu ? 1 : 0; } }
    /** renk kaydırılırken geçerli olan ton; 0: kayıtlı olan */
    static volatile int canli;
    static final Map<String, Bitmap> tabanlar = new ConcurrentHashMap<>();
    static int ton() { return canli != 0 ? canli : Ayar.yerel.getInt("ikon_ton", 0xFF8E9BFF); }
    private static String anahtar(Uygulamalar.U u) {
        int k = kip();
        return u.kimlik + "|" + k + (k == 2 ? Integer.toHexString(ton()) : "") + (u.kimlik.equals("takvim") ? Calendar.getInstance().get(Calendar.DAY_OF_YEAR) + "|" + Dil.no : "");
    }
    static void unut(String paket) { for (String k : bellek.snapshot().keySet()) if (paket == null || k.startsWith("a:" + paket + "/")) bellek.remove(k); }
    static R hazir(Uygulamalar.U u) { return bellek.get(anahtar(u)); }
    static void iste(Context c, Uygulamalar.U u, Gelen g) {
        String a = anahtar(u);
        R r = bellek.get(a);
        if (r != null) { g.geldi(r); return; }
        Context uc = c.getApplicationContext();
        int k = kip(), t = ton();
        is.execute(() -> {
            R n = bellek.get(a);
            if (n == null && k == 3) { Bitmap h = ham(uc, u); if (h != null) bellek.put(a, n = new R(camla(h, true), camla(h, false))); }
            else if (n == null) { Bitmap b = u.yerli ? yerli(uc, u.kimlik, k, t) : android(uc, u, k, t); if (b != null) bellek.put(a, n = new R(b)); }
            R s = n;
            if (s != null) ana.post(() -> g.geldi(s));
        });
    }
    /** görünen ikonları küçük boyda hızlıca boyar; asıl boyu parmak kalkınca üretilir */
    static void canliBoya(Context c, List<Oge> l, int t, Runnable bitince) {
        Context uc = c.getApplicationContext();
        java.util.concurrent.atomic.AtomicInteger n = new java.util.concurrent.atomic.AtomicInteger(1);
        Runnable bir = () -> { if (n.decrementAndGet() == 0) ana.post(bitince); };
        for (Oge g : l) {
            Uygulamalar.U u = g.uyg();
            if (u == null) continue;
            n.incrementAndGet();
            is.execute(() -> {
                try {
                    boolean kendi = u.kimlik.equals("saat") || u.kimlik.equals("takvim");
                    Bitmap b = kendi ? yerli(uc, u.kimlik, 2, t) : tabanlar.computeIfAbsent(u.kimlik, k -> { Bitmap x = u.yerli ? yerli(uc, u.kimlik, 2, 0) : android(uc, u, 2, 0); return x == null ? null : Bitmap.createScaledBitmap(x, N / 2, N / 2, true); });
                    R r = b == null ? null : new R(kendi ? b : boya(b, t));
                    if (r != null) ana.post(() -> { if (canli != 0) g.canli(r); });
                } finally { bir.run(); }
            });
        }
        bir.run();
    }
    /** hemen gereken yerler için (menü, arama) */
    static Bitmap simdi(Context c, String kimlik) { Uygulamalar.U u = Uygulamalar.harita.get(kimlik); if (u == null) return null; R r = hazir(u); if (r == null) { Bitmap b = u.yerli ? yerli(c, kimlik, kip(), ton()) : android(c, u, kip(), ton()); if (b == null) return null; bellek.put(anahtar(u), r = new R(b)); } return r.kesik; }

    /** görünüm seçicideki örnek */
    static Bitmap ornek(Context c, String ad, int kip) { Bitmap b = yerli(c, ad, kip, ton()); return b == null ? null : kes(b); }
    /** seçicideki cam örneği: duvar kâğıdından bir parçanın üstünde */
    static Bitmap ornekCam(Context c, String ad) {
        Bitmap b = yerli(c, ad, 3, 0), d = Duvar.resim;
        if (b == null) return null;
        Bitmap r = Bitmap.createBitmap(N, N, Bitmap.Config.ARGB_8888);
        Canvas v = new Canvas(r);
        Paint p = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG);
        if (d == null) v.drawColor(0xFF3F7FE0); else { int k = Math.min(d.getWidth(), d.getHeight()) / 2, x = (d.getWidth() - k) / 2, y = d.getHeight() / 2; v.drawBitmap(d, new Rect(x, y, x + k, Math.min(d.getHeight(), y + k)), new Rect(0, 0, N, N), p); }
        v.drawBitmap(b, 0, 0, p);
        SiviCam.kenar(v, Kose.yol(new Path(), 0, 0, N, N, N * Kose.IKON), N, N, 255);
        return kes(r);
    }
    static Bitmap varlik(Context c, String ad) {
        try (java.io.InputStream i = c.getAssets().open("ikon/" + ad + ".png")) { return BitmapFactory.decodeStream(i); } catch (java.io.IOException e) { return null; }
    }
    static Bitmap kes(Bitmap b) {
        int n = b.getWidth();
        Bitmap r = Bitmap.createBitmap(n, n, Bitmap.Config.ARGB_8888);
        Paint p = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG);
        p.setShader(new BitmapShader(b, Shader.TileMode.CLAMP, Shader.TileMode.CLAMP));
        new Canvas(r).drawPath(Kose.yol(new Path(), 0, 0, n, n, n * Kose.IKON), p);
        return r;
    }
    static void koyuZemin(Canvas c, float n) { Paint p = new Paint(); p.setShader(new LinearGradient(0, 0, 0, n, 0xFF313133, 0xFF141415, Shader.TileMode.CLAMP)); c.drawRect(0, 0, n, n, p); }

    /** koyu zeminde açık işaret: cam ikonun işareti bundan çıkarılır */
    private static Bitmap ham(Context c, Uygulamalar.U u) { return u.yerli ? yerli(c, u.kimlik, 1, 0) : android(c, u, 2, 0); }
    /** aydınlık yerler beyaz işaret, koyu yerler saydam olur; zemin: arkasındakini gösteremeyen yerler için hafif dolgu */
    static Bitmap camla(Bitmap b, boolean zemin) {
        int w = b.getWidth(), h = b.getHeight();
        int[] px = new int[w * h];
        b.getPixels(px, 0, w, 0, 0, w, h);
        float z = zemin ? 0.2f : 0;
        for (int i = 0; i < px.length; i++) {
            int c = px[i];
            float v = Math.max(Color.red(c), Math.max(Color.green(c), Color.blue(c))) / 255f, l = (0.35f * Color.red(c) + 0.5f * Color.green(c) + 0.15f * Color.blue(c)) / 255f;
            float a = Ui.sinir((v - 0.24f) / 0.3f, 0, 1) * (0.42f + 0.58f * Math.max(l, v * 0.72f)) * Color.alpha(c) / 255f;
            px[i] = Math.round(255 * (a + (1 - a) * z)) << 24 | 0xFFFFFF;
        }
        return Bitmap.createBitmap(px, w, h, Bitmap.Config.ARGB_8888);
    }
    private static Bitmap yerli(Context c, String ad, int kip, int ton) {
        if (kip == 3) { Bitmap b = yerli(c, ad, 1, 0); return b == null ? null : camla(b, true); }
        if (ad.equals("saat") || ad.equals("takvim")) {
            Bitmap b = Bitmap.createBitmap(N, N, Bitmap.Config.ARGB_8888);
            if (ad.equals("saat")) saatCiz(new Canvas(b), N, kip, ton, false); else takvimCiz(new Canvas(b), N, kip, ton);
            return b;
        }
        Bitmap b = varlik(c, kip == 0 ? ad : ad + "-k");
        return b == null ? null : kip == 2 ? boya(b, ton) : b;
    }
    /** koyu ikonun aydınlık yerlerini tek renge boyar */
    private static Bitmap boya(Bitmap b, int ton) {
        if (ton == 0) return b; /* boyanmamış hâli isteniyor */
        int w = b.getWidth(), h = b.getHeight();
        int[] px = new int[w * h];
        b.getPixels(px, 0, w, 0, 0, w, h);
        float[] s = new float[3];
        Color.colorToHSV(ton, s);
        int ac = Color.HSVToColor(new float[]{s[0], s[1] * 0.55f, 1}), ko = Color.HSVToColor(new float[]{s[0], s[1], 0.72f});
        for (int y = 0; y < h; y++) {
            int z = Ui.karis(0xFF2B2B2E, 0xFF131314, (float) y / h), r = Ui.karis(ac, ko, (float) y / h);
            for (int x = 0; x < w; x++) {
                int c = px[y * w + x];
                float v = Math.max(Color.red(c), Math.max(Color.green(c), Color.blue(c))) / 255f, l = (0.35f * Color.red(c) + 0.5f * Color.green(c) + 0.15f * Color.blue(c)) / 255f;
                float t = Ui.sinir((v - 0.24f) / 0.3f, 0, 1);
                px[y * w + x] = t <= 0 ? z : Ui.karis(z, Ui.karis(0xFF1A1A1C, r, 0.35f + 0.65f * Math.max(l, v * 0.75f)), t);
            }
        }
        return Bitmap.createBitmap(px, w, h, Bitmap.Config.ARGB_8888);
    }
    private static Bitmap katman(Drawable d, Rect r) { Bitmap b = Bitmap.createBitmap(N, N, Bitmap.Config.ARGB_8888); if (d != null) { d = d.mutate(); d.setBounds(r); d.draw(new Canvas(b)); } return b; }
    /** {doluluk, ortalama kırmızı, yeşil, mavi, açık renkli payı} */
    private static float[] olc(Bitmap b) {
        int[] px = new int[32 * 32];
        Bitmap k = Bitmap.createScaledBitmap(b, 32, 32, true);
        k.getPixels(px, 0, 32, 0, 0, 32, 32);
        float n = 0, r = 0, g = 0, m = 0, ak = 0;
        for (int c : px) { if (Color.alpha(c) < 128) continue; n++; r += Color.red(c); g += Color.green(c); m += Color.blue(c); if (Math.min(Color.red(c), Math.min(Color.green(c), Color.blue(c))) > 200) ak++; }
        return n == 0 ? new float[5] : new float[]{n / 1024f, r / n, g / n, m / n, ak / n};
    }
    private static Bitmap android(Context c, Uygulamalar.U u, int kip, int ton) {
        if (kip == 3) return camla(android(c, u, 2, 0), true);
        Drawable d = null;
        try { for (LauncherActivityInfo i : c.getSystemService(LauncherApps.class).getActivityList(u.paket, u.kul)) if (i.getComponentName().equals(u.bilesen)) d = i.getIcon(0); } catch (RuntimeException ignored) { }
        if (d == null) d = c.getPackageManager().getDefaultActivityIcon();
        Bitmap b = Bitmap.createBitmap(N, N, Bitmap.Config.ARGB_8888);
        Canvas v = new Canvas(b);
        Paint p = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG);
        if (!(d instanceof AdaptiveIconDrawable)) { /* eski biçim: açık zemine oturur */
            if (kip == 0) v.drawColor(-1); else koyuZemin(v, N);
            int e = N * 13 / 100;
            d.setBounds(e, e, N - e, N - e);
            d.draw(v);
            return kip == 2 ? boya(b, ton) : b;
        }
        AdaptiveIconDrawable a = (AdaptiveIconDrawable) d;
        int e = N * 18 / 72; /* katmanlar 108, görünen kısım 72 */
        Rect r = new Rect(-e, -e, N + e, N + e);
        Bitmap on = katman(a.getForeground(), r), arka = katman(a.getBackground(), r);
        if (kip == 0) { v.drawColor(-1); v.drawBitmap(arka, 0, 0, p); v.drawBitmap(on, 0, 0, p); return b; }
        if (kip == 2 && Build.VERSION.SDK_INT >= 33 && a.getMonochrome() != null) {
            Bitmap m = katman(a.getMonochrome(), r);
            koyuZemin(v, N);
            p.setColorFilter(new PorterDuffColorFilter(-1, PorterDuff.Mode.SRC_IN));
            v.drawBitmap(m, 0, 0, p);
            return boya(b, ton);
        }
        float[] o = olc(on), z = olc(arka);
        if (o[0] > 0.82f || o[0] < 0.02f) { v.drawColor(-1); v.drawBitmap(arka, 0, 0, p); v.drawBitmap(on, 0, 0, p); v.drawColor(0x33000000); return kip == 2 ? boya(b, ton) : b; }
        koyuZemin(v, N);
        float[] hz = new float[3], ho = new float[3];
        Color.colorToHSV(Color.rgb((int) z[1], (int) z[2], (int) z[3]), hz);
        Color.colorToHSV(Color.rgb((int) o[1], (int) o[2], (int) o[3]), ho);
        if (o[4] > 0.6f && hz[1] > 0.25f) p.setColorFilter(new PorterDuffColorFilter(Color.HSVToColor(new float[]{hz[0], hz[1] * 0.9f, Math.max(0.92f, hz[2])}), PorterDuff.Mode.MULTIPLY)); /* beyaz işaret, uygulamanın rengini alır */
        else if (ho[2] < 0.32f) p.setColorFilter(new ColorMatrixColorFilter(new float[]{-1, 0, 0, 0, 255, 0, -1, 0, 0, 255, 0, 0, -1, 0, 255, 0, 0, 0, 1, 0})); /* siyah işaret koyu zeminde beyaza döner */
        v.drawBitmap(on, 0, 0, p);
        return kip == 2 ? boya(b, ton) : b;
    }

    /* ---- canlı ikonlar ---- */
    private static final Paint C = new Paint(Paint.ANTI_ALIAS_FLAG), Y = new Paint(Paint.ANTI_ALIAS_FLAG);
    private static void el(Canvas c, float o, double a, float r0, float r1, float w, int renk) { float s = (float) Math.sin(a), k = (float) -Math.cos(a); C.setStrokeWidth(w); C.setColor(renk); C.setStrokeCap(Paint.Cap.ROUND); c.drawLine(o + s * r0, o + k * r0, o + s * r1, o + k * r1, C); }
    static synchronized void saatCiz(Canvas c, float n, int kip, int ton, boolean saniye) {
        C.setShader(null);
        if (kip == 0) { C.setShader(new LinearGradient(0, 0, 0, n, 0xFF2A2A2C, 0xFF0A0A0B, Shader.TileMode.CLAMP)); C.setStyle(Paint.Style.FILL); C.setColor(-1); c.drawRect(0, 0, n, n, C); C.setShader(null); } else koyuZemin(c, n);
        float o = n / 2, r = n * 0.415f;
        int kadran = kip == 0 ? 0xFFFFFFFF : kip == 1 ? 0xFF1F1F21 : Ui.karis(0xFF202022, ton, 0.28f), yazi = kip == 0 ? 0xFF111112 : kip == 1 ? -1 : Ui.karis(-1, ton, 0.55f);
        C.setColor(kadran);
        c.drawCircle(o, o, r, C);
        Y.setTypeface(Ui.S);
        Y.setTextAlign(Paint.Align.CENTER);
        Y.setTextSize(n * 0.093f);
        Y.setColor(yazi);
        for (int i = 1; i <= 12; i++) { double a = i * Math.PI / 6; c.drawText("" + i, o + (float) Math.sin(a) * r * 0.8f, o - (float) Math.cos(a) * r * 0.8f + n * 0.034f, Y); }
        Calendar t = Calendar.getInstance();
        double s = t.get(Calendar.SECOND), d = t.get(Calendar.MINUTE) + s / 60, h = t.get(Calendar.HOUR) + d / 60;
        el(c, o, h * Math.PI / 6, 0, r * 0.5f, n * 0.026f, yazi);
        el(c, o, d * Math.PI / 30, 0, r * 0.76f, n * 0.022f, yazi);
        if (saniye) el(c, o, s * Math.PI / 30, -r * 0.16f, r * 0.82f, n * 0.009f, kip == 2 ? ton : 0xFFFF9500);
        C.setColor(kip == 2 ? ton : 0xFFFF9500);
        c.drawCircle(o, o, n * 0.018f, C);
    }
    static synchronized void takvimCiz(Canvas c, float n, int kip, int ton) {
        if (kip == 0) c.drawColor(-1); else koyuZemin(c, n);
        Calendar t = Calendar.getInstance();
        Y.setTextAlign(Paint.Align.CENTER);
        Y.setTypeface(Ui.S);
        Y.setTextSize(n * 0.17f);
        Y.setColor(kip == 2 ? ton : 0xFFFF3B30);
        c.drawText(Tarih.gunKisa(Tarih.haftaGunu(t)).toUpperCase(Dil.yerel()), n / 2, n * 0.27f, Y);
        Y.setTypeface(Ui.L);
        Y.setTextSize(n * 0.64f);
        Y.setColor(kip == 0 ? 0xFF111112 : kip == 1 ? -1 : Ui.karis(-1, ton, 0.45f));
        c.drawText("" + t.get(Calendar.DAY_OF_MONTH), n / 2, n * 0.835f, Y);
    }
}
