package tr.com.talaos.mobil;

import android.app.PendingIntent;
import android.content.*;
import android.content.pm.*;
import android.net.ConnectivityManager;
import android.net.Uri;
import android.os.*;
import android.provider.Settings;
import android.view.*;
import android.widget.*;
import java.io.*;
import java.net.HttpURLConnection;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import org.json.*;

/**
 * Yazılım Güncelleme: yeni sürümü GitHub'daki surum.json'dan öğrenir, sorar, APK'yı indirir, özetini denetler ve kurulumu Android'e verir.
 * Android bu uygulamanın üstüne yalnızca aynı anahtarla imzalanmış bir APK kurar.
 */
final class Guncelle extends Ekran {
    private static final String ADRES = "https://raw.githubusercontent.com/teoman2121/TALA-OS/main/mobil/surum.json";
    static final int BILDIRIM = 95;
    private static final int BOS = 0, BAKIYOR = 1, INIYOR = 2, KURUYOR = 3;
    /** iş sayfa kapansa da sürer */
    private static int is;
    private static boolean indi, izinBekliyor;
    private static String hata = "";
    private static Indir inen;
    private static Guncelle acik;
    /** "İndirilsin mi?" sorusuna evet denince sayfa açılır açılmaz indirmeye başlar */
    static boolean hemen;
    private static final Handler ana = new Handler(Looper.getMainLooper());
    private LinearLayout l;

    /** surum.json'daki bilgi */
    static final class S {
        final int kod;
        final long boy;
        final String ad, adres, ozet, not;
        S(JSONObject o, boolean hafif) throws JSONException {
            kod = o.getInt("kod");
            ad = o.getString("surum");
            JSONObject a = o.getJSONObject(hafif ? "hafif" : "apk"), n = o.optJSONObject("not");
            adres = a.getString("adres");
            boy = a.getLong("boy");
            ozet = a.getString("sha256");
            not = n == null ? "" : n.optString(Dil.KOD[Dil.no].equals("tr") ? "tr" : "en", n.optString("tr"));
        }
    }
    private static int kod(Context c) { try { return c.getPackageManager().getPackageInfo(c.getPackageName(), 0).versionCode; } catch (PackageManager.NameNotFoundException e) { return Integer.MAX_VALUE; } }
    /** Hafif sürüm kendi APK'sıyla güncellenir */
    private static boolean hafif(Context c) { try { c.getPackageManager().getServiceInfo(new ComponentName(c, Bildirimler.class), 0); return false; } catch (PackageManager.NameNotFoundException e) { return true; } }
    /** bilinen son sürüm kuruludan yeniyse o, değilse null */
    static S yeni(Context c) { try { S s = new S(new JSONObject(Ayar.yerel.getString("gun_bilgi", "{}")), hafif(c)); return s.kod > kod(c) ? s : null; } catch (JSONException e) { return null; } }
    private static File klasor(Context c) { File k = new File(c.getCacheDir(), "guncelleme"); k.mkdirs(); return k; }
    private static File dosya(Context c, S s) { return new File(klasor(c), "tala-" + s.kod + ".apk"); }

    /** 1: yeni sürüm var, 0: güncel, -1: ulaşılamadı */
    private static void bak(Context c, java.util.function.IntConsumer r) {
        Context u = c.getApplicationContext();
        Ayar.yerel.edit().putLong("gun_deneme", System.currentTimeMillis()).apply();
        new Thread(() -> {
            int s = -1;
            try {
                HttpURLConnection h = (HttpURLConnection) new URL(ADRES).openConnection();
                h.setConnectTimeout(12000);
                h.setReadTimeout(15000);
                h.setUseCaches(false);
                try {
                    if (h.getResponseCode() != 200) throw new IOException("yanıt " + h.getResponseCode());
                    String m = new String(Dosya.hepsi(h.getInputStream()), StandardCharsets.UTF_8);
                    new S(new JSONObject(m), false); /* okunamıyorsa saklanmaz */
                    Ayar.yerel.edit().putString("gun_bilgi", m).putLong("gun_an", System.currentTimeMillis()).apply();
                    s = yeni(u) != null ? 1 : 0;
                } finally { h.disconnect(); }
            } catch (IOException | JSONException | RuntimeException ignored) { }
            int n = s;
            ana.post(() -> r.accept(n));
        }).start();
    }
    /** ana ekran öne gelince günde iki kez bakılır; yeni sürüm bir kez sorulur, "Sonra" denirse üç gün sonra yeniden */
    static void belki(Ev ev) {
        if (!Ayar.acik("gun_haber", true)) return;
        long an = System.currentTimeMillis();
        if (an - Ayar.yerel.getLong("gun_an", 0) < 12 * 3600000L || an - Ayar.yerel.getLong("gun_deneme", 0) < 30 * 60000L) sor(ev); else bak(ev, n -> sor(ev));
    }
    private static void sor(Ev ev) {
        S s = yeni(ev);
        long an = System.currentTimeMillis();
        if (s == null || is != BOS || !ev.bosta() || Ayar.yerel.getInt("gun_soruldu", 0) == s.kod && an - Ayar.yerel.getLong("gun_soruldu_an", 0) < 3 * 86400000L) return;
        Ayar.yerel.edit().putInt("gun_soruldu", s.kod).putLong("gun_soruldu_an", an).apply();
        Ui.sor(ev, Dil.f("TALA-OS %s çıktı. İndirilsin mi?", s.ad), (s.not.isEmpty() ? "" : s.not + "\n\n") + Dil.f("İndirme boyutu %s.", Dosya.boy(s.boy)), "İndir", "Sonra", false, () -> { hemen = true; ev.tala("ayarlar/guncelle", null); });
    }

    /* ---- sayfa ---- */
    @Override String ad() { return Dil.c("Yazılım Güncelleme"); }
    @Override View kur() { l = sayfa(); Ui.ic(l, 16, 14, 16, 40); return kaydir(l); }
    @Override void goster() {
        super.goster();
        acik = this;
        boolean izin = a.getPackageManager().canRequestPackageInstalls();
        if (izinBekliyor && izin || indi && is == BOS) { izinBekliyor = false; yukle(); }
        else if (hemen) { hemen = false; indir(false); }
        else if (is == BOS && System.currentTimeMillis() - Ayar.yerel.getLong("gun_an", 0) > 60000) denetle();
        ciz();
    }
    @Override void gizle() { super.gizle(); if (acik == this) acik = null; }
    private static void tazele() { Guncelle g = acik; if (g != null && g.gorunur) g.ciz(); }
    private void denetle() { is = BAKIYOR; hata = ""; ciz(); bak(a, n -> { if (is == BAKIYOR) is = BOS; if (n < 0) hata = "Yeni sürüm olup olmadığına bakılamadı. Bağlantınızı kontrol edin."; tazele(); }); }
    private void ciz() {
        l.removeAllViews();
        S s = yeni(a);
        LinearLayout k = Ui.kart(a);
        Ui.ic(k, 18, 18, 18, 18);
        String bas = s == null ? "TALA-OS " + Tala.SURUM : "TALA-OS " + s.ad, alt = s != null ? Dil.f("Kurulu sürüm %s · İndirme boyutu %s", Tala.SURUM, Dosya.boy(s.boy)) : Dil.c(is == BAKIYOR ? "Denetleniyor…" : "TALA-OS güncel.");
        k.addView(Ui.yazi(a, bas, 24, Ui.B, Ui.yazi));
        k.addView(Ui.yazi(a, alt, 15, Ui.R, Ui.yazi2), Ui.lp(-1, -2, 0, 4, 0, 0));
        if (s != null && !s.not.isEmpty()) k.addView(Ui.yazi(a, s.not, 16, Ui.R, Ui.yazi), Ui.lp(-1, -2, 0, 14, 0, 0));
        if (is == INIYOR || is == KURUYOR) {
            ProgressBar c = new ProgressBar(a, null, android.R.attr.progressBarStyleHorizontal);
            c.setMax(1000);
            c.setProgressTintList(android.content.res.ColorStateList.valueOf(Ui.mavi));
            TextView d = Ui.yazi(a, "", 15, Ui.R, Ui.yazi2);
            k.addView(c, Ui.lp(-1, 20, 0, 14, 0, 0));
            k.addView(d, Ui.lp(-1, -2, 0, 4, 0, 0));
            c.setIndeterminate(is == KURUYOR);
            if (is == KURUYOR) d.setText(Dil.c("Kuruluyor… Bitince TALA-OS kendiliğinden yeniden açılır."));
            else d.post(new Runnable() { @Override public void run() {
                if (is != INIYOR || !gorunur || d.getParent() == null || inen == null || s == null) return;
                long n = inen.inen();
                c.setProgress((int) (n * 1000 / s.boy));
                d.setText(Dil.yuzde((int) (n * 100 / s.boy)) + " · " + Dosya.boy(n) + " / " + Dosya.boy(s.boy));
                d.postDelayed(this, 300);
            } });
        }
        l.addView(k, Ui.lp(-1, -2, 0, 0, 0, 14));
        if (!hata.isEmpty()) l.addView(Ui.not(a, hata), Ui.lp(-1, -2, 0, 0, 0, 14));
        if (is == INIYOR) l.addView(Ui.dugme(a, "Durdur", false, () -> { Indir.durdur(2); is = BOS; ciz(); }), Ui.lp(-1, 50));
        else if (is == BOS && s != null) l.addView(Ui.dugme(a, "İndir ve Kur", true, () -> indir(false)), Ui.lp(-1, 50));
        else if (is == BOS) l.addView(Ui.dugme(a, "Şimdi Denetle", false, this::denetle), Ui.lp(-1, 50));
        l.addView(new View(a), Ui.lp(1, 24));
        l.addView(Ui.grup(a, Ui.anahtarli(a, null, 0, "Yeni Sürümü Haber Ver", null, Ayar.acik("gun_haber", true), v -> Ayar.acikYaz("gun_haber", v)),
            Ui.satir(a, null, 0, Dil.c("Android Güncellemesi"), null, null, () -> a.ac(new Intent("android.settings.SYSTEM_UPDATE_SETTINGS")))));
        l.addView(Ui.not(a, "Güncellemeler TALA-OS’un GitHub sayfasından indirilir. Ayarlarınız, notlarınız ve indirdiğiniz yapay zekâ silinmez."));
    }

    /* ---- indirme ve kurma ---- */
    private void indir(boolean kota) {
        S s = yeni(a);
        if (s == null || is == INIYOR || is == KURUYOR) return;
        if (!kota && a.getSystemService(ConnectivityManager.class).isActiveNetworkMetered()) {
            Ui.sor(a, "Mobil veriyle indirilsin mi?", Dil.f("Wi-Fi yok ya da bağlantınız kotalı. %s kotanızdan düşer.", Dosya.boy(s.boy)), "İndir", "Vazgeç", false, () -> indir(true));
            return;
        }
        Context u = a.getApplicationContext();
        File f = dosya(a, s);
        File[] eski = klasor(a).listFiles((d, x) -> !x.equals(f.getName()));
        if (eski != null) for (File e : eski) e.delete();
        is = INIYOR;
        hata = "";
        Indir i = inen = Indir.al(u, 2, new String[]{s.adres}, new File[]{f}, new long[]{s.boy}, kota);
        new Thread(() -> {
            while (!i.bitti && !i.hata && !i.durdu()) SystemClock.sleep(150);
            if (i.durdu()) return; /* yarım dosya durur: yeniden başlayınca sürer */
            Indir.durdur(2);
            String h = i.hata ? "İndirilemedi. Bağlantınızı kontrol edip yeniden deneyin." : saglam(u, f, s) ? "" : "İndirilen dosya bozuk çıktı. Yeniden deneyin.";
            ana.post(() -> {
                is = BOS;
                hata = h;
                if (h.isEmpty()) { indi = true; if (acik != null) acik.yukle(); else Alici.bilgi(u, BILDIRIM, Dil.f("TALA-OS %s indirildi", s.ad), Dil.c("Kurmak için dokunun."), "tala://ayarlar/guncelle", false); }
                else if (!i.hata) f.delete();
                tazele();
            });
        }).start();
        ciz();
    }
    /** indirilen dosya yayımlananla aynı mı */
    private static boolean saglam(Context c, File f, S s) {
        try (InputStream g = new FileInputStream(f)) {
            MessageDigest m = MessageDigest.getInstance("SHA-256");
            byte[] t = new byte[1 << 20];
            for (int n; (n = g.read(t)) > 0;) m.update(t, 0, n);
            StringBuilder b = new StringBuilder();
            for (byte x : m.digest()) b.append(String.format("%02x", x));
            PackageInfo p = c.getPackageManager().getPackageArchiveInfo(f.getPath(), 0);
            return b.toString().equals(s.ozet) && p != null && p.versionCode == s.kod && c.getPackageName().equals(p.packageName);
        } catch (IOException | java.security.NoSuchAlgorithmException | RuntimeException e) { return false; }
    }
    private void yukle() {
        S s = yeni(a);
        File f = s == null ? null : dosya(a, s);
        if (f == null || f.length() != s.boy || is == KURUYOR) { indi = false; return; }
        if (!a.getPackageManager().canRequestPackageInstalls()) {
            izinBekliyor = true;
            Ui.sor(a, "Kurulum izni gerekiyor", "Açılan sayfada “Bu kaynaktan izin ver”i açıp geri dönün. TALA-OS bu izni yalnızca kendi güncellemesi için kullanır.", "Sayfayı Aç", "Vazgeç", false, () -> a.ac(new Intent(Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES, Uri.fromParts("package", a.getPackageName(), null))));
            return;
        }
        is = KURUYOR;
        hata = "";
        ciz();
        Context u = a.getApplicationContext();
        Ayar.yerel.edit().putString("gun_kuruluyor", s.ad).commit(); /* kurulum bu süreci bitirir */
        new Thread(() -> {
            try {
                PackageInstaller p = u.getPackageManager().getPackageInstaller();
                for (PackageInstaller.SessionInfo x : p.getMySessions()) p.abandonSession(x.getSessionId());
                PackageInstaller.SessionParams b = new PackageInstaller.SessionParams(PackageInstaller.SessionParams.MODE_FULL_INSTALL);
                b.setAppPackageName(u.getPackageName());
                b.setSize(f.length());
                if (Build.VERSION.SDK_INT >= 31) b.setRequireUserAction(PackageInstaller.SessionParams.USER_ACTION_NOT_REQUIRED); /* izin verildiyse Android ikinci kez sormaz */
                try (PackageInstaller.Session o = p.openSession(p.createSession(b))) {
                    try (OutputStream y = o.openWrite("tala", 0, f.length()); InputStream g = new FileInputStream(f)) { byte[] t = new byte[1 << 20]; for (int n; (n = g.read(t)) > 0;) y.write(t, 0, n); o.fsync(y); }
                    o.commit(PendingIntent.getBroadcast(u, BILDIRIM, new Intent(u, Alici.class).setAction("kurulum"), PendingIntent.FLAG_UPDATE_CURRENT | (Build.VERSION.SDK_INT >= 31 ? PendingIntent.FLAG_MUTABLE : 0)).getIntentSender());
                }
            } catch (IOException | RuntimeException e) { ana.post(() -> olmadi("Kurulum başlatılamadı. Yeniden deneyin.")); }
        }).start();
    }
    private static void olmadi(String s) { is = BOS; hata = s; Ayar.yerel.edit().remove("gun_kuruluyor").apply(); tazele(); }
    /** Android'in kurulum yanıtı */
    @SuppressWarnings("deprecation") static void yanit(Context c, Intent i) {
        int k = i.getIntExtra(PackageInstaller.EXTRA_STATUS, PackageInstaller.STATUS_FAILURE);
        if (k == PackageInstaller.STATUS_SUCCESS) return;
        if (k != PackageInstaller.STATUS_PENDING_USER_ACTION) { indi = false; olmadi(k == PackageInstaller.STATUS_FAILURE_ABORTED ? "Kurulum iptal edildi." : k == PackageInstaller.STATUS_FAILURE_STORAGE ? "Telefonda yeterli boş yer yok." : "Android güncellemeyi kurmadı. Yeniden deneyin."); return; }
        Intent o = i.getParcelableExtra(Intent.EXTRA_INTENT);
        try { c.startActivity(o.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)); } catch (RuntimeException e) { olmadi("Kurulum başlatılamadı. Yeniden deneyin."); }
    }
    /** yeni sürüm ilk kez çalışıyor */
    static void kuruldu(Context c) {
        File[] e = klasor(c).listFiles();
        if (e != null) for (File f : e) f.delete();
        if (!Ayar.yerel.contains("gun_kuruluyor")) return;
        Ayar.yerel.edit().remove("gun_kuruluyor").apply();
        Alici.bilgi(c, BILDIRIM, Dil.c("TALA-OS güncellendi"), Dil.f("Sürüm %s kuruldu.", Tala.SURUM), "tala://ayarlar/guncelle", false);
    }
}
