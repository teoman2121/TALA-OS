package tr.com.talaos.mobil;

import android.Manifest;
import android.app.job.*;
import android.content.*;
import android.location.*;
import android.media.AudioManager;
import android.net.Uri;
import android.os.*;
import android.provider.Settings;
import android.view.*;
import android.widget.*;
import java.util.*;
import java.util.concurrent.*;
import org.json.*;

/** Bul: hesaptaki telefonların son konumu. Yalnızca kullanıcı açarsa çalışır; sunucuda geçmiş tutulmaz, kapatınca konum silinir. */
public final class Bul extends Ekran {
    static final String ACIK = "bul_acik";
    private static final int IS_NO = 71;
    private LinearLayout l, cihazlar;
    private final Handler el = new Handler(Looper.getMainLooper());
    @Override String ad() { return Dil.c("Bul"); }
    @Override View kur() { l = sayfa(); Ui.ic(l, 16, 14, 16, 40); return kaydir(l); }
    @Override void goster() { super.goster(); ciz(); }
    static boolean acik() { return Ayar.acik(ACIK, false) && Hesabim.var(); }

    private void not(String s) { l.addView(Ui.not(a, s)); l.addView(new View(a), Ui.lp(1, 16)); }
    private void ciz() {
        l.removeAllViews();
        if (!Hesabim.var()) {
            l.addView(Ui.ortala(Ui.yazi(a, Dil.c("Telefonunuzu bulun"), 22, Ui.B, Ui.yazi)), Ui.lp(-1, -2, 0, 24, 0, 8));
            l.addView(Ui.ortala(Ui.yazi(a, Dil.c("TALA Hesabınıza giriş yapın. Telefonunuzu kaybederseniz son konumunu başka bir telefondan ya da tala-os.com.tr’den görür, telefonu çaldırırsınız."), 16, Ui.R, Ui.yazi2)), Ui.lp(-1, -2, 8, 0, 8, 22));
            l.addView(Ui.dugme(a, "TALA Hesabı’na Giriş Yap", true, () -> git(new Hesabim())), Ui.lp(-1, 50));
            return;
        }
        l.addView(Ui.grup(a, Ui.anahtarli(a, null, 0, "Bu Telefonu Bul", null, acik(), v -> el.postDelayed(() -> { if (v) ac(); else kapat(); }, 220))));
        not(acik() ? arkaVar(a) ? "Son konum ve pil düzeyi yaklaşık 15 dakikada bir hesabınıza şifreli kaydedilir. Yalnızca son konum tutulur; kapatınca silinir."
            : "Konum izni yalnızca TALA-OS açıkken geçerli. Telefon kullanılmazken de bulunması için izni “Her zaman” yapın."
            : "Açarsanız telefonun son konumu ve pil düzeyi hesabınıza şifreli kaydedilir. Yalnızca son konum tutulur; kapatınca silinir.");
        if (acik() && !arkaVar(a)) { l.addView(Ui.grup(a, Ui.eylem(a, "Konum İznini Değiştir", Ui.mavi, this::arkaIste))); l.addView(new View(a), Ui.lp(1, 24)); }
        TextView b = Ui.bolum(a, "Telefonlarım");
        Ui.ic(b, 16, 0, 16, 7);
        l.addView(b);
        cihazlar = Ui.dikey(a);
        l.addView(cihazlar);
        bekle("Yükleniyor…");
        listele();
    }
    private void bekle(String s) { cihazlar.removeAllViews(); cihazlar.addView(Ui.grup(a, Ui.satir(a, null, 0, Dil.c(s), null, null, null))); }
    private interface Is { JSONObject yap() throws java.io.IOException, JSONException; }
    private void arka(Is i, java.util.function.Consumer<JSONObject> r) {
        new Thread(() -> { JSONObject o = null; try { o = i.yap(); } catch (java.io.IOException | JSONException | RuntimeException ignored) { } JSONObject s = o; a.runOnUiThread(() -> r.accept(s)); }).start();
    }
    static JSONObject istek(String is, Object... kv) throws java.io.IOException, JSONException {
        JSONObject g = Hesabim.govde().put("jeton", Ayar.yerel.getString("hesap_jeton", "")).put("is", is);
        for (int i = 0; i < kv.length; i += 2) if (kv[i + 1] != null) g.put((String) kv[i], kv[i + 1]);
        Object[] r = Hesabim.istek("bul", g, null);
        if ((int) r[0] != 200) throw new java.io.IOException("" + r[0]);
        return (JSONObject) r[1];
    }
    private void listele() {
        LinearLayout hedef = cihazlar;
        arka(() -> istek("liste"), o -> {
            if (hedef != cihazlar) return;
            JSONArray c = o == null ? null : o.optJSONArray("cihazlar");
            if (c == null) { bekle("Liste alınamadı. Bağlantınızı kontrol edin."); return; }
            if (c.length() == 0) { bekle("Hesabınızda Bul’un açık olduğu telefon yok."); return; }
            List<View> v = new ArrayList<>();
            for (int i = 0; i < c.length(); i++) {
                JSONObject x = c.optJSONObject(i), k = x.optJSONObject("konum");
                int pil = x.optInt("pil", -1);
                String alt = (k == null ? Dil.c("Konum yok") : once(o.optLong("simdi") - k.optLong("an"))) + (pil < 0 ? "" : " · " + Dil.f("Pil %%%d", pil)) + (x.optBoolean("bu") ? " · " + Dil.c("Bu telefon") : "");
                v.add(Ui.satir(a, "mobil", Ui.mavi, x.optString("ad"), alt, null, () -> secenek(x)));
            }
            cihazlar.removeAllViews();
            cihazlar.addView(Ui.grup(a, v.toArray(new View[0])));
        });
    }
    private static String once(long sn) { return sn < 90 ? Dil.c("Az önce") : sn < 3600 ? Dil.f("%d dk önce", (int) (sn / 60)) : sn < 86400 ? Dil.f("%d saat önce", (int) (sn / 3600)) : Dil.f("%d gün önce", (int) (sn / 86400)); }
    private void secenek(JSONObject x) {
        JSONObject k = x.optJSONObject("konum");
        String no = x.optString("no"), ileti = k == null ? null : Dil.f("Konum yaklaşık %d metre doğrulukta.", Math.max(1, k.optInt("hata")));
        Uyari.sec(a, x.optString("ad"), ileti, new String[]{k == null ? null : "Haritada Göster", "Ses Çal", "İleti Göster"}, -1, i -> {
            if (i == 0) {
                String n = String.format(Locale.ROOT, "%.5f,%.5f", k.optDouble("en"), k.optDouble("boy"));
                try { a.startActivity(new Intent(Intent.ACTION_VIEW, Uri.parse("geo:" + n + "?q=" + n))); } catch (ActivityNotFoundException e) { a.ac(new Intent(Intent.ACTION_VIEW, Uri.parse("https://www.openstreetmap.org/?mlat=" + n.replace(",", "&mlon=")))); }
            } else if (i == 1) iste("cal", no, null);
            else Ui.girdi(a, "İleti Göster", "Telefonda görünecek ileti", "", "Gönder", s -> { if (!s.trim().isEmpty()) iste("ileti", no, s.trim()); });
        });
    }
    private void iste(String is, String no, String ileti) {
        arka(() -> istek(is, "no", no, "ileti", ileti), o -> Ui.bildir(a, "Bul", o == null ? "İstek gönderilemedi. Yeniden deneyin." : "Telefon bir sonraki bağlantısında çalacak. Bu en çok 15 dakika, derin uykudaysa daha uzun sürebilir."));
    }

    /* ---- açma ve kapama ---- */
    private static boolean izinVar(Context c) { return c.checkSelfPermission(Manifest.permission.ACCESS_COARSE_LOCATION) == 0; }
    static boolean arkaVar(Context c) { return izinVar(c) && (Build.VERSION.SDK_INT < 29 || c.checkSelfPermission(Manifest.permission.ACCESS_BACKGROUND_LOCATION) == 0); }
    private void ac() {
        if (!izinVar(a)) {
            a.izin(new String[]{Manifest.permission.ACCESS_FINE_LOCATION, Manifest.permission.ACCESS_COARSE_LOCATION}, (k, i) -> { if (izinVar(a)) ac(); else { Ui.bildir(a, "Konum izni verilmedi", "Bul, telefonun yerini gösterebilmek için konum iznini kullanır."); ciz(); } });
            return;
        }
        Ayar.acikYaz(ACIK, true);
        zamanla(a);
        ciz();
        arka(() -> { gonder(a.getApplicationContext()); return new JSONObject(); }, o -> { if (cihazlar != null) listele(); });
        if (!arkaVar(a)) Ui.sor(a, "Telefon kullanılmazken de bulunsun mu?", "Bunun için Android’in sayfasında konum iznini “Her zaman izin ver” yapın.", "Devam", "Şimdi Değil", false, this::arkaIste);
    }
    private void arkaIste() {
        if (Build.VERSION.SDK_INT < 29) return;
        a.izin(new String[]{Manifest.permission.ACCESS_BACKGROUND_LOCATION}, (k, i) -> ciz());
    }
    private void kapat() {
        Ayar.acikYaz(ACIK, false);
        durdur(a);
        arka(() -> istek("kapat"), o -> { if (o == null) { Ayar.acikYaz(ACIK, true); zamanla(a); Ui.bildir(a, "Bul", "Sunucuya ulaşılamadı. Konumunuzun silinmesi için bağlantı gerekiyor; yeniden deneyin."); } ciz(); });
    }
    /** hesaptan çıkarken: önce konum silinir */
    static void cikarken(Context c) {
        if (!acik()) return;
        Ayar.acikYaz(ACIK, false);
        durdur(c);
        try { istek("kapat"); } catch (java.io.IOException | JSONException ignored) { }
    }
    static void zamanla(Context c) {
        c.getSystemService(JobScheduler.class).schedule(new JobInfo.Builder(IS_NO, new ComponentName(c, Gorevli.class)).setPeriodic(15 * 60000L).setRequiredNetworkType(JobInfo.NETWORK_TYPE_ANY).setPersisted(true).build());
    }
    private static void durdur(Context c) { c.getSystemService(JobScheduler.class).cancel(IS_NO); }
    private static long sonGonderme;
    /** ana ekran öne gelince: bekleyen istek varsa hemen alınır */
    static void belki(Context c) {
        if (!acik() || SystemClock.elapsedRealtime() - sonGonderme < 120000 && sonGonderme > 0) return;
        Context u = c.getApplicationContext();
        new Thread(() -> gonder(u)).start();
    }
    static synchronized void gonder(Context c) {
        if (!acik()) return;
        sonGonderme = SystemClock.elapsedRealtime();
        Location x = konum(c);
        BatteryManager b = c.getSystemService(BatteryManager.class);
        String ad = Settings.Global.getString(c.getContentResolver(), "device_name");
        try {
            JSONObject o = istek("yaz", "ad", ad == null || ad.isEmpty() ? Build.MODEL : ad, "pil", b.getIntProperty(BatteryManager.BATTERY_PROPERTY_CAPACITY),
                "en", x == null ? null : x.getLatitude(), "boy", x == null ? null : x.getLongitude(), "hata", x == null ? null : Math.round(x.getAccuracy()), "an", x == null ? null : x.getTime() / 1000);
            JSONObject is = o.optJSONObject("is");
            if (is != null && is.optInt("cal") == 1) {
                AudioManager m = c.getSystemService(AudioManager.class);
                Ayar.yerel.edit().putInt("bul_ses", m.getStreamVolume(AudioManager.STREAM_ALARM)).apply(); /* susturulunca eski düzeye döner */
                try { m.setStreamVolume(AudioManager.STREAM_ALARM, m.getStreamMaxVolume(AudioManager.STREAM_ALARM), 0); } catch (SecurityException ignored) { }
                Alici.bulCal(c, is.optString("ileti"));
            }
        } catch (java.io.IOException | JSONException | RuntimeException ignored) { /* bir sonraki seferde */ }
    }
    private static Location konum(Context c) {
        if (!izinVar(c)) return null;
        LocationManager m = c.getSystemService(LocationManager.class);
        Location son = null;
        List<String> p = m.getProviders(true);
        try {
            for (String s : p) { Location x = m.getLastKnownLocation(s); if (x != null && (son == null || x.getTime() > son.getTime())) son = x; }
            if (son != null && System.currentTimeMillis() - son.getTime() < 120000) return son;
            if (Build.VERSION.SDK_INT >= 30) for (String s : new String[]{"fused", LocationManager.GPS_PROVIDER, LocationManager.NETWORK_PROVIDER}) {
                if (!p.contains(s)) continue;
                CountDownLatch k = new CountDownLatch(1);
                Location[] g = {null};
                CancellationSignal i = new CancellationSignal();
                m.getCurrentLocation(s, i, Runnable::run, x -> { g[0] = x; k.countDown(); });
                if (!k.await(15, TimeUnit.SECONDS)) i.cancel();
                if (g[0] != null) return g[0];
            }
        } catch (SecurityException | IllegalArgumentException | InterruptedException ignored) { }
        return son;
    }
    /** telefon kullanılmazken yaklaşık 15 dakikada bir */
    public static final class Gorevli extends JobService {
        @Override public boolean onStartJob(JobParameters p) { new Thread(() -> { gonder(getApplicationContext()); jobFinished(p, false); }).start(); return true; }
        @Override public boolean onStopJob(JobParameters p) { return true; }
    }
}
