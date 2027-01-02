package tr.com.talaos.mobil;

import android.Manifest;
import android.app.*;
import android.app.job.*;
import android.content.*;
import android.content.pm.ServiceInfo;
import android.location.*;
import android.media.AudioManager;
import android.net.*;
import android.os.*;
import android.provider.Settings;
import android.view.*;
import android.widget.*;
import java.io.IOException;
import java.net.HttpURLConnection;
import java.util.*;
import java.util.concurrent.*;
import org.json.*;

/**
 * Bul: hesaptaki cihazlar ve telefonların son konumu. Konum yalnızca kullanıcı açarsa TALA sunucusuna gider; orada şifreli bir .json'da
 * yalnızca son durum tutulur, kapatınca silinir. Telefon boştayken 15 dakikada bir, biri Bul'a bakarken 10 saniyede bir bildirir.
 * "Ses Çal" beklemez: telefon sunucuda açık tek bir bağlantıda bekler (Nobetci), istek gelince hemen çalar.
 */
public final class Bul extends Ekran {
    static final String ACIK = "bul_acik", ANINDA = "bul_aninda";
    private static final int IS_NO = 71;
    private static final long CANLI = 9 * 60000L; /* Android bir göreve en çok 10 dakika verir; bakan varsa yenisi başlar */
    /** giriş yapınca "Bul'u Aç" denirse sayfa açılır açılmaz başlar */
    static boolean hemenAc;
    private LinearLayout l, cihazlar;
    private String sonListe = "";
    private final Handler el = new Handler(Looper.getMainLooper());
    @Override String ad() { return Dil.c("Bul"); }
    @Override View kur() { l = sayfa(); Ui.ic(l, 16, 14, 16, 40); return kaydir(l); }
    private final Runnable taze = new Runnable() { @Override public void run() { el.removeCallbacks(this); if (!gorunur || !Hesabim.var()) return; listele(); el.postDelayed(this, 10000); } };
    @Override void goster() {
        super.goster();
        bakiliyor = true;
        ciz();
        el.postDelayed(taze, 10000);
        if (hemenAc && Hesabim.var()) { hemenAc = false; ac(); } else baslat(a, CANLI);
    }
    @Override void gizle() { super.gizle(); bakiliyor = false; el.removeCallbacks(taze); }
    static boolean acik() { return Ayar.acik(ACIK, false) && Hesabim.var(); }

    private void not(String s) { l.addView(Ui.not(a, s)); l.addView(new View(a), Ui.lp(1, 16)); }
    private void uyari(String s, String dugme, Runnable r) { not(s); l.addView(Ui.grup(a, Ui.eylem(a, dugme, Ui.mavi, r))); l.addView(new View(a), Ui.lp(1, 24)); }
    private void ciz() {
        l.removeAllViews();
        if (!Hesabim.var()) {
            l.addView(Ui.ortala(Ui.yazi(a, Dil.c("Telefonunuzu bulun"), 22, Ui.B, Ui.yazi)), Ui.lp(-1, -2, 0, 24, 0, 8));
            l.addView(Ui.ortala(Ui.yazi(a, Dil.c("TALA Hesabınıza giriş yapın. Telefonunuzu kaybederseniz son konumunu başka bir telefondan ya da tala-os.com.tr’den görür, telefonu çaldırırsınız."), 16, Ui.R, Ui.yazi2)), Ui.lp(-1, -2, 8, 0, 8, 22));
            l.addView(Ui.dugme(a, "TALA Hesabı’na Giriş Yap", true, () -> git(new Hesabim())), Ui.lp(-1, 50));
            return;
        }
        l.addView(Ui.grup(a, Ui.anahtarli(a, null, 0, "Bu Telefonu Bul", null, acik(), v -> el.postDelayed(() -> { if (v) ac(); else kapat(); }, 220))));
        if (!acik()) not("Açarsanız telefonun son konumu, pil durumu, modeli ve bağlantı türü hesabınıza şifreli kaydedilir. Geçmiş tutulmaz; kapatınca silinir.");
        else if (!kesinVar(a)) uyari("Yalnızca yaklaşık konuma izin verilmiş: telefonunuz haritada 1–2 km uzakta görünebilir.", "Kesin Konuma İzin Ver", this::kesinIste);
        else if (!arkaVar(a)) uyari("Konum izni yalnızca TALA-OS açıkken geçerli. Telefon kullanılmazken de bulunması için izni “Her zaman” yapın.", "Konum İznini Değiştir", this::arkaIste);
        else not("Konum ve pil durumu hesabınıza şifreli kaydedilir: telefon boştayken yaklaşık 15 dakikada bir, biri Bul’a bakarken 10 saniyede bir. Geçmiş tutulmaz; kapatınca silinir.");
        if (acik()) {
            l.addView(Ui.grup(a, Ui.anahtarli(a, null, 0, "Anında Ses Çal", null, Ayar.acik(ANINDA, true), v -> { Ayar.acikYaz(ANINDA, v); if (v) nobet(a); else a.stopService(new Intent(a, Nobetci.class)); })));
            not("Telefon sunucuya bağlı bekler; Ses Çal’a basıldığı an çalar. Kapatırsanız pil biraz daha az harcanır, ama ses 15 dakikaya kadar gecikebilir.");
        }
        TextView b = Ui.bolum(a, "Cihazlarım");
        Ui.ic(b, 16, 0, 16, 7);
        l.addView(b);
        cihazlar = Ui.dikey(a);
        l.addView(cihazlar);
        sonListe = "";
        bekle("Yükleniyor…");
        listele();
    }
    private void bekle(String s) { cihazlar.removeAllViews(); cihazlar.addView(Ui.grup(a, Ui.satir(a, null, 0, Dil.c(s), null, null, null))); }
    private interface Is { JSONObject yap() throws IOException, JSONException; }
    /** ağ işi arka planda; ulaşılamazsa null, oturum kapanmışsa {"oturum":1} gelir */
    private void arka(Is i, java.util.function.Consumer<JSONObject> r) {
        new Thread(() -> {
            JSONObject o = null;
            try { o = i.yap(); } catch (IOException e) { if ("401".equals(e.getMessage())) try { o = new JSONObject("{\"oturum\":1}"); } catch (JSONException ignored) { } } catch (JSONException | RuntimeException ignored) { }
            JSONObject s = o;
            a.runOnUiThread(() -> r.accept(s));
        }).start();
    }
    static JSONObject istek(String is, Object... kv) throws IOException, JSONException { return istek(25, null, is, kv); }
    /** sn: yanıt en çok bu kadar beklenir; ver: bağlantı kesilebilsin diye çağırana verilir */
    private static JSONObject istek(int sn, java.util.function.Consumer<HttpURLConnection> ver, String is, Object... kv) throws IOException, JSONException {
        JSONObject g = Hesabim.govde().put("jeton", Ayar.yerel.getString("hesap_jeton", "")).put("is", is);
        for (int i = 0; i < kv.length; i += 2) if (kv[i + 1] != null) g.put((String) kv[i], kv[i + 1]);
        Object[] r = Hesabim.istek("bul", g, null, sn, ver);
        if ((int) r[0] != 200) throw new IOException("" + r[0]);
        return (JSONObject) r[1];
    }
    private void listele() {
        LinearLayout hedef = cihazlar;
        if (hedef == null) return;
        arka(() -> istek("liste", "hepsi", 1), o -> {
            if (hedef != cihazlar) return;
            if (o != null && o.has("oturum")) {
                hedef.removeAllViews();
                hedef.addView(Ui.grup(a, Ui.satir(a, null, 0, Dil.c("Oturumunuz kapanmış."), Dil.c("Bul’un çalışması için yeniden giriş yapın."), null, null), Ui.eylem(a, "Yeniden Giriş Yap", Ui.mavi, () -> { Hesabim.unut(a.getApplicationContext()); git(new Hesabim()); })));
                sonListe = "";
                return;
            }
            JSONArray c = o == null ? null : o.optJSONArray("cihazlar");
            if (c == null) { if (sonListe.isEmpty()) bekle("Liste alınamadı. Bağlantınızı kontrol edin."); return; }
            List<View> v = new ArrayList<>();
            StringBuilder s = new StringBuilder("-");
            List<Runnable> kur = new ArrayList<>();
            for (int i = 0; i < c.length(); i++) {
                JSONObject x = c.optJSONObject(i);
                String ad = x.optString("ad"), alt = ozet(x, o.optLong("simdi"));
                s.append(ad).append('|').append(alt).append('|').append(x.optString("no")).append('\n');
                kur.add(() -> v.add(Ui.satir(a, x.optString("tur").equals("bilgisayar") ? "desktop" : "mobil", x.optBoolean("acik") ? Ui.mavi : Ui.gri, ad, alt, null, () -> secenek(x))));
            }
            if (s.toString().equals(sonListe)) return; /* değişmediyse satırlar yeniden kurulmaz */
            sonListe = s.toString();
            for (Runnable r : kur) r.run();
            if (v.isEmpty()) { bekle("Bu hesapla giriş yapılmış cihaz yok."); return; }
            cihazlar.removeAllViews();
            cihazlar.addView(Ui.grup(a, v.toArray(new View[0])));
        });
    }
    private static String once(long sn) { return sn < 25 ? Dil.c("Canlı") : sn < 90 ? Dil.c("Az önce") : sn < 3600 ? Dil.f("%d dk önce", (int) (sn / 60)) : sn < 86400 ? Dil.f("%d saat önce", (int) (sn / 3600)) : Dil.f("%d gün önce", (int) (sn / 86400)); }
    private static String dogruluk(int m) { return m < 1000 ? "±" + Math.max(1, m) + " m" : String.format(Dil.yerel(), "±%.1f km", m / 1000f); }
    private static String ozet(JSONObject x, long simdi) {
        List<String> s = new ArrayList<>();
        if (!x.optBoolean("acik")) s.add(Dil.c(x.optString("tur").equals("bilgisayar") ? "Bilgisayar, konum göndermez" : "Bul kapalı"));
        else {
            JSONObject k = x.optJSONObject("konum");
            s.add(k == null ? Dil.c("Konum yok") : once(simdi - k.optLong("an")));
            if (k != null) s.add(dogruluk(k.optInt("hata")));
            if (x.optInt("pil", -1) >= 0) s.add(Dil.f("Pil %%%d", x.optInt("pil")) + (x.optInt("sarj") == 1 ? ", " + Dil.c("şarj oluyor") : ""));
        }
        if (x.optBoolean("bu")) s.add(Dil.c("Bu telefon"));
        return String.join(" · ", s);
    }
    private void secenek(JSONObject x) {
        String no = x.optString("no"), ad = x.optString("ad");
        if (!x.optBoolean("acik")) {
            String s = Dil.c(x.optString("tur").equals("bilgisayar") ? "Bilgisayarlar konum göndermez." : "Konumunu görmek için o telefonda Bul’u açın.");
            if (x.optBoolean("bu")) Ui.bildir(a, ad, s); else Uyari.sec(a, ad, s, new String[]{"Hesaptan Çıkar"}, -1, i -> cikar(no, ad));
            return;
        }
        JSONObject k = x.optJSONObject("konum");
        List<String> s = new ArrayList<>();
        for (String y : new String[]{x.optString("model"), x.optString("android").isEmpty() ? "" : "Android " + x.optString("android"), x.optString("bag").equals("wifi") ? "Wi-Fi" : x.optString("bag").equals("mobil") ? Dil.c("Mobil veri") : ""}) if (!y.isEmpty()) s.add(y);
        String ileti = String.join(" · ", s) + (k == null ? "" : "\n" + (x.optInt("kesin", 1) == 0 ? Dil.c("Yaklaşık konum: gerçek yer 1–2 km uzakta olabilir.") : Dil.f("Konum yaklaşık %d metre doğrulukta.", Math.max(1, k.optInt("hata")))));
        Uyari.sec(a, ad, ileti.trim(), new String[]{k == null ? null : "Haritada Göster", "Ses Çal", "İleti Göster", x.optBoolean("bu") ? null : "Hesaptan Çıkar"}, -1, i -> {
            if (i == 0) {
                String n = String.format(Locale.ROOT, "%.5f,%.5f", k.optDouble("en"), k.optDouble("boy"));
                try { a.startActivity(new Intent(Intent.ACTION_VIEW, Uri.parse("geo:" + n + "?q=" + n))); } catch (ActivityNotFoundException e) { a.ac(new Intent(Intent.ACTION_VIEW, Uri.parse("https://www.openstreetmap.org/?mlat=" + n.replace(",", "&mlon=")))); }
            } else if (i == 1) iste("cal", no, null);
            else if (i == 3) cikar(no, ad);
            else Ui.girdi(a, "İleti Göster", "Telefonda görünecek ileti", "", "Gönder", y -> { if (!y.trim().isEmpty()) iste("ileti", no, y.trim()); });
        });
    }
    private void iste(String is, String no, String ileti) {
        Ui.kisa(a, "Çaldırılıyor…");
        arka(() -> istek(is, "no", no, "ileti", ileti), o -> {
            if (o == null || o.has("oturum")) Ui.bildir(a, "Bul", "İstek gönderilemedi. Yeniden deneyin.");
            else if (o.optBoolean("caldi")) Ui.kisa(a, "Telefon çalıyor.");
            else Ui.bildir(a, "Bul", "Telefon şu anda bağlı değil. İnternete bağlanınca çalacak.");
        });
    }
    private void cikar(String no, String ad) { Ui.sor(a, Dil.f("“%s” hesaptan çıkarılsın mı?", ad), "Cihazın oturumu kapanır, kayıtlı konumu silinir.", "Çıkar", "Vazgeç", true, () -> arka(() -> istek("cikar", "no", no), o -> { if (o == null || o.has("oturum")) Ui.bildir(a, "Bul", "İstek gönderilemedi. Yeniden deneyin."); sonListe = ""; listele(); })); }

    /* ---- izinler, açma ve kapama ---- */
    private static boolean izin(Context c, String i) { return c.checkSelfPermission(i) == 0; }
    private static boolean izinVar(Context c) { return izin(c, Manifest.permission.ACCESS_COARSE_LOCATION); }
    /** yalnızca yaklaşık izin varken Android konumu bilerek 1–2 km kaydırır */
    static boolean kesinVar(Context c) { return izin(c, Manifest.permission.ACCESS_FINE_LOCATION); }
    private static boolean arkaVar(Context c) { return Build.VERSION.SDK_INT < 29 || izin(c, Manifest.permission.ACCESS_BACKGROUND_LOCATION); }
    private static final String[] KONUM = {Manifest.permission.ACCESS_FINE_LOCATION, Manifest.permission.ACCESS_COARSE_LOCATION};
    private void ac() {
        if (kesinVar(a)) { acSon(); return; }
        a.izin(KONUM, (k, i) -> {
            if (kesinVar(a)) acSon();
            else if (izinVar(a)) Uyari.sec(a, "Kesin konum kapalı", "Yaklaşık konumla telefonunuz haritada 1–2 km uzakta görünür.", new String[]{"Kesin Konuma İzin Ver", "Yaklaşık Konumla Aç"}, -1, n -> { if (n == 0) sayfayaGit(); acSon(); });
            else Ui.bildir(a, "Konum izni verilmedi", "Bul, telefonun yerini gösterebilmek için konum iznini kullanır.");
            ciz();
        });
    }
    private void acSon() {
        Ayar.acikYaz(ACIK, true);
        nobet(a);
        ciz();
        baslat(a, CANLI);
        if (kesinVar(a) && !arkaVar(a)) Ui.sor(a, "Telefon kullanılmazken de bulunsun mu?", "Bunun için Android’in sayfasında konum iznini “Her zaman izin ver” yapın.", "Devam", "Şimdi Değil", false, this::arkaIste);
    }
    private void sayfayaGit() { a.ac(new Intent(Settings.ACTION_APPLICATION_DETAILS_SETTINGS, Uri.fromParts("package", a.getPackageName(), null))); }
    private void kesinIste() {
        a.izin(KONUM, (k, i) -> {
            if (kesinVar(a)) { ciz(); baslat(a, CANLI); } /* Android bir daha sormuyorsa izin yalnızca ayarlardan açılır */
            else Ui.sor(a, "Kesin konum kapalı", "Açılan sayfada İzinler > Konum’a dokunun ve “Kesin konumu kullan”ı açın.", "Sayfayı Aç", "Şimdi Değil", false, this::sayfayaGit);
        });
    }
    private void arkaIste() { if (Build.VERSION.SDK_INT >= 29) a.izin(new String[]{Manifest.permission.ACCESS_BACKGROUND_LOCATION}, (k, i) -> ciz()); }
    private void kapat() {
        Ayar.acikYaz(ACIK, false);
        durdur(a);
        arka(() -> istek("kapat"), o -> { if (o == null) { Ayar.acikYaz(ACIK, true); zamanla(a); Ui.bildir(a, "Bul", "Sunucuya ulaşılamadı. Konumunuzun silinmesi için bağlantı gerekiyor; yeniden deneyin."); } ciz(); });
    }
    /** hesaptan çıkarken telefon hesaptan ayrılır, konumu ve adı sunucudan silinir; ulaşılamazsa false */
    static boolean cikarken(Context c) {
        try { istek("ayril"); } catch (IOException | JSONException e) { if (acik() && !"401".equals(e.getMessage())) return false; }
        kapa(c);
        return true;
    }
    static void kapa(Context c) { Ayar.acikYaz(ACIK, false); durdur(c); }
    private static JobInfo.Builder is(Context c, int no) { return new JobInfo.Builder(no, new ComponentName(c, Gorevli.class)).setRequiredNetworkType(JobInfo.NETWORK_TYPE_ANY); }
    static void zamanla(Context c) { c.getSystemService(JobScheduler.class).schedule(is(c, IS_NO).setPeriodic(15 * 60000L).setPersisted(true).build()); }
    private static void durdur(Context c) { JobScheduler j = c.getSystemService(JobScheduler.class); j.cancel(IS_NO); j.cancel(IS_NO + 1); kes = true; c.stopService(new Intent(c, Nobetci.class)); }

    /* ---- nöbet: telefon sunucuda açık bir bağlantıda bekler ---- */
    /** Bul açıksa görevi ve nöbeti başlatır; zaten çalışıyorsa bir şey yapmaz */
    static void nobet(Context c) {
        if (!acik()) return;
        if (c.getSystemService(JobScheduler.class).getPendingJob(IS_NO) == null) zamanla(c);
        if (Nobetci.ben == null && Ayar.acik(ANINDA, true)) try { c.startForegroundService(new Intent(c, Nobetci.class)); } catch (RuntimeException ignored) { } /* arka plandan başlatılamadı: ana ekran öne gelince başlar */
    }
    /** ana ekran öne gelince; önceki sürümden yaklaşık izinle açılmışsa bir kez sorulur */
    static void belki(Ev ev) {
        if (!acik()) return;
        nobet(ev);
        if (kesinVar(ev) || Ayar.acik("bul_kesin_soruldu", false)) return;
        ev.getWindow().getDecorView().postDelayed(() -> {
            if (kesinVar(ev) || !ev.hasWindowFocus() || Ayar.acik("bul_kesin_soruldu", false)) return;
            Ayar.acikYaz("bul_kesin_soruldu", true);
            Ui.sor(ev, "Bul telefonunuzu yanlış yerde gösterebilir", "Yalnızca yaklaşık konuma izin verilmiş. Doğru yeri göstermesi için kesin konuma izin verin.", "Devam", "Şimdi Değil", false, () -> ev.izin(KONUM, (k, i) -> baslat(ev, 0)));
        }, 1500);
    }
    /** Tek bir bağlantı 110 saniye sessizce bekler, sonra yenilenir; arada işlemci ve telsiz uyur. */
    public static final class Nobetci extends Service {
        static volatile Nobetci ben;
        private volatile boolean dur;
        private volatile HttpURLConnection bag;
        private PowerManager.WakeLock kilit;
        private Network son;
        private final Object uyku = new Object();
        private final ConnectivityManager.NetworkCallback ag = new ConnectivityManager.NetworkCallback() {
            @Override public void onAvailable(Network n) { boolean y = son != null && !n.equals(son); son = n; if (y) kopar(); uyan(); } /* ağ değişti: eski bağlantı ölü */
        };
        private final BroadcastReceiver olay = new BroadcastReceiver() { @Override public void onReceive(Context c, Intent i) { if (Intent.ACTION_BATTERY_LOW.equals(i.getAction())) baslat(c, 0); else uyan(); } }; /* pil bitmeden son konum */
        private void uyan() { synchronized (uyku) { uyku.notifyAll(); } }
        private void kopar() { HttpURLConnection b = bag; if (b != null) new Thread(b::disconnect).start(); }
        @Override public IBinder onBind(Intent i) { return null; }
        @Override public void onCreate() {
            super.onCreate();
            kilit = getSystemService(PowerManager.class).newWakeLock(PowerManager.PARTIAL_WAKE_LOCK, "tala:bul");
            kilit.setReferenceCounted(false);
        }
        @Override public int onStartCommand(Intent i, int f, int no) {
            if (!one()) { stopSelf(); return START_NOT_STICKY; }
            if (!acik()) { dur = true; stopSelf(); return START_NOT_STICKY; }
            if (ben == null) {
                ben = this;
                getSystemService(ConnectivityManager.class).registerDefaultNetworkCallback(ag);
                IntentFilter s = new IntentFilter(Intent.ACTION_BATTERY_LOW);
                s.addAction(Intent.ACTION_SCREEN_ON);
                registerReceiver(olay, s);
                new Thread(this::dongu, "bul-nobet").start();
            }
            return START_STICKY;
        }
        private boolean one() {
            Notification n = new Notification.Builder(this, "bul").setSmallIcon(R.drawable.ic_bildirim).setColor(0xFF34C759).setContentTitle(Dil.c("Bul açık")).setContentText(Dil.c("Telefonunuz hesabınızdan bulunabilir")).setOngoing(true).setShowWhen(false)
                .setContentIntent(PendingIntent.getActivity(this, 71, new Intent(Intent.ACTION_VIEW, Uri.parse("tala://bul"), this, Ev.class).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK), PendingIntent.FLAG_IMMUTABLE)).build();
            int ozel = Build.VERSION.SDK_INT >= 34 ? ServiceInfo.FOREGROUND_SERVICE_TYPE_SPECIAL_USE : 0;
            if (Build.VERSION.SDK_INT < 29) { startForeground(IS_NO, n); return true; }
            if (izinVar(this)) try { startForeground(IS_NO, n, ozel | ServiceInfo.FOREGROUND_SERVICE_TYPE_LOCATION); return true; } catch (RuntimeException ignored) { } /* arka planda konum izni yoksa yalnızca nöbet */
            try { if (ozel != 0) startForeground(IS_NO, n, ozel); else startForeground(IS_NO, n); return true; } catch (RuntimeException e) { return false; }
        }
        private void dongu() {
            int hata = 0;
            while (!dur && acik() && Ayar.acik(ANINDA, true)) {
                long ara = 0;
                try {
                    kilit.acquire(6000); /* istek gidene dek */
                    JSONObject o = istek(130, b -> bag = b, "bekle", "sn", 110, "canli", calisiyor ? "1" : "0");
                    kilit.acquire(20000); /* gelen iş yapılana dek */
                    hata = 0;
                    if (o.optBoolean("yaz") || yap(this, o) == 1 && !calisiyor) baslat(this, CANLI);
                    ara = o.optBoolean("yaz") ? 5000 : o.optLong("sonra") * 1000;
                } catch (IOException | JSONException | RuntimeException e) {
                    if ("401".equals(e.getMessage())) { Alici.bilgi(this, IS_NO + 1, Dil.c("Bul durdu"), Dil.c("TALA Hesabınızın oturumu kapanmış. Yeniden giriş yapın."), "tala://bul", false); break; }
                    ara = Math.min(300000, 2000L << Math.min(++hata, 8));
                }
                bag = null;
                if (ara <= 0 || dur) continue;
                kilit.acquire(500);
                synchronized (uyku) { try { uyku.wait(ara); } catch (InterruptedException ignored) { } } /* ağ gelince ya da ekran açılınca hemen sürer */
            }
            dur = true;
            stopSelf();
        }
        @Override public void onDestroy() {
            super.onDestroy();
            dur = true;
            if (ben == this) {
                ben = null;
                try { getSystemService(ConnectivityManager.class).unregisterNetworkCallback(ag); unregisterReceiver(olay); } catch (RuntimeException ignored) { }
            }
            kopar();
            uyan();
        }
    }

    /* ---- gönderme ---- */
    private static volatile boolean calisiyor, kes, bakiliyor;
    static void baslat(Context c, long sure) { Context u = c.getApplicationContext(); if (acik()) new Thread(() -> gonder(u, sure)).start(); }
    /** bir kez gönderir; hesaptan Bul'a bakan varsa o baktıkça 10 saniyede bir sürer. Süre dolduğunda hâlâ bakan varsa true */
    static boolean gonder(Context c, long sure) {
        synchronized (Bul.class) { if (calisiyor || !acik()) return false; calisiyor = true; kes = false; }
        PowerManager.WakeLock w = c.getSystemService(PowerManager.class).newWakeLock(PowerManager.PARTIAL_WAKE_LOCK, "tala:konum");
        w.acquire(sure + 90000);
        try {
            long bas = SystemClock.elapsedRealtime();
            int r = sure > 0 ? yaz(c, null) : 0, hata = 0; /* bakan bekliyor: uydu aranırken pil ve bağlantı hemen görünür */
            r = Math.max(r, yaz(c, konum(c)));
            if (sure <= 0 || r != 1 && !bakiliyor) return false;
            try (Izle z = new Izle(c, kesinVar(c), 5000, 0)) {
                while (acik() && !kes && (r != 0 || bakiliyor) && hata < 4) {
                    if (SystemClock.elapsedRealtime() - bas > sure) return true;
                    SystemClock.sleep(10000);
                    r = yaz(c, z.iyi);
                    hata = r < 0 ? hata + 1 : 0;
                }
            }
            return false;
        } finally { calisiyor = false; w.release(); }
    }
    /** telefonun durumunu yollar. 1: bakan var, 0: yok, -1: ulaşılamadı */
    private static int yaz(Context c, Location x) {
        try {
            Intent p = c.registerReceiver(null, new IntentFilter(Intent.ACTION_BATTERY_CHANGED));
            NetworkCapabilities n = null;
            ConnectivityManager m = c.getSystemService(ConnectivityManager.class);
            if (m.getActiveNetwork() != null) n = m.getNetworkCapabilities(m.getActiveNetwork());
            return yap(c, istek("yaz", "ad", ad(c), "model", Build.MANUFACTURER + " " + Build.MODEL, "android", Build.VERSION.RELEASE, "surum", Tala.SURUM,
                "pil", p == null ? -1 : p.getIntExtra(BatteryManager.EXTRA_LEVEL, 0) * 100 / Math.max(1, p.getIntExtra(BatteryManager.EXTRA_SCALE, 100)), "sarj", p != null && p.getIntExtra(BatteryManager.EXTRA_PLUGGED, 0) != 0 ? 1 : 0,
                "tasarruf", c.getSystemService(PowerManager.class).isPowerSaveMode() ? 1 : 0, "bag", n == null ? "" : n.hasTransport(NetworkCapabilities.TRANSPORT_WIFI) ? "wifi" : n.hasTransport(NetworkCapabilities.TRANSPORT_CELLULAR) ? "mobil" : "",
                "kesin", kesinVar(c) ? 1 : 0, "en", x == null ? null : x.getLatitude(), "boy", x == null ? null : x.getLongitude(), "hata", x == null ? null : Math.round(x.getAccuracy()),
                "yuk", x == null || !x.hasAltitude() ? null : Math.round(x.getAltitude()), "kaynak", x == null ? null : x.getProvider(), "an", x == null ? null : Math.round(System.currentTimeMillis() / 1000.0 - yas(x))));
        } catch (IOException | JSONException | RuntimeException e) { return -1; }
    }
    static String ad(Context c) { String s = Settings.Global.getString(c.getContentResolver(), "device_name"); return s == null || s.isEmpty() ? Build.MODEL : s; }
    /** sunucunun yanıtı: bekleyen istek yapılır */
    private static int yap(Context c, JSONObject o) {
        JSONObject is = o.optJSONObject("is");
        if (is != null && is.optInt("cal") == 1) {
            AudioManager m = c.getSystemService(AudioManager.class);
            if (!Ayar.yerel.contains("bul_ses")) Ayar.yerel.edit().putInt("bul_ses", m.getStreamVolume(AudioManager.STREAM_ALARM)).apply(); /* susturulunca eski düzeye döner */
            try { m.setStreamVolume(AudioManager.STREAM_ALARM, m.getStreamMaxVolume(AudioManager.STREAM_ALARM), 0); } catch (SecurityException ignored) { }
            Alici.bulCal(c, is.optString("ileti"));
        }
        JSONObject k = is == null ? null : is.optJSONObject("kod"); /* başka bir cihazda bu hesaba giriliyor */
        if (k != null && k.optLong("b") * 1000 > System.currentTimeMillis()) Alici.bilgi(c, IS_NO + 2, Dil.f("Giriş kodu: %s", k.optString("k")), Dil.f("TALA Hesabınıza %s üzerinden giriliyor. Siz değilseniz kodu kimseye vermeyin.", k.optString("yer")), "tala://bul", true);
        return o.optBoolean("canli") ? 1 : 0;
    }

    /* ---- konum ---- */
    private static double yas(Location x) { return Math.max(0, (SystemClock.elapsedRealtimeNanos() - x.getElapsedRealtimeNanos()) / 1e9); }
    /** küçük olan iyidir: doğruluk (m) ve geçen her saniye için yürüme hızı kadar belirsizlik */
    private static double puan(Location x) { return (x.hasAccuracy() ? x.getAccuracy() : 3000) + yas(x) * 1.4; }
    private static Location daha(Location a, Location b) { return a == null ? b : b == null ? a : puan(b) < puan(a) ? b : a; }
    private static long gpsBos; /* kapalı yerde uydu bulunamayınca bir süre yeniden denenmez */
    /** önce az pil harcayan kaynaklar (Wi-Fi, baz istasyonu); yeterince kesin değilse GPS. En çok 40 saniye, ana iş parçacığında çağrılmaz */
    private static Location konum(Context c) {
        if (!izinVar(c)) return null;
        Location iyi = null;
        LocationManager m = c.getSystemService(LocationManager.class);
        try { for (String s : m.getProviders(true)) iyi = daha(iyi, m.getLastKnownLocation(s)); } catch (SecurityException ignored) { }
        if (iyi != null && yas(iyi) < 90 && iyi.getAccuracy() <= 40) return iyi;
        try (Izle z = new Izle(c, false, 1000, 40)) { iyi = daha(iyi, z.bekle(8)); }
        if (!kesinVar(c) || iyi != null && yas(iyi) < 30 && iyi.getAccuracy() <= 40) return iyi;
        long an = SystemClock.elapsedRealtime();
        if (gpsBos > 0 && an - gpsBos < 45 * 60000L) return iyi;
        Location g;
        try (Izle z = new Izle(c, true, 1000, 20)) { g = z.bekle(30); }
        gpsBos = g == null || g.getAccuracy() > 100 ? an : 0;
        return daha(iyi, g);
    }
    /** konum kaynaklarını dinler, gelenlerin en iyisini tutar */
    private static final class Izle implements LocationListener, AutoCloseable {
        private final LocationManager m;
        private final HandlerThread t = new HandlerThread("bul");
        private final CountDownLatch k = new CountDownLatch(1);
        private final float yeter;
        volatile Location iyi;
        Izle(Context c, boolean kesin, long aralik, float yeter) {
            this.yeter = yeter;
            m = c.getSystemService(LocationManager.class);
            t.start();
            Handler h = new Handler(t.getLooper());
            List<String> p = m.getProviders(true);
            int n = 0;
            for (String s : new String[]{"fused", kesin ? LocationManager.GPS_PROVIDER : LocationManager.NETWORK_PROVIDER}) if (p.contains(s)) try {
                if (Build.VERSION.SDK_INT >= 31) m.requestLocationUpdates(s, new LocationRequest.Builder(aralik).setMinUpdateIntervalMillis(aralik / 2).setQuality(kesin ? LocationRequest.QUALITY_HIGH_ACCURACY : LocationRequest.QUALITY_BALANCED_POWER_ACCURACY).build(), h::post, this);
                else m.requestLocationUpdates(s, aralik, 0, this, t.getLooper());
                n++;
            } catch (SecurityException | IllegalArgumentException ignored) { }
            if (n == 0) k.countDown();
        }
        Location bekle(int sn) { try { k.await(sn, TimeUnit.SECONDS); } catch (InterruptedException ignored) { } return iyi; }
        @Override public void onLocationChanged(Location x) { iyi = daha(iyi, x); if (iyi.getAccuracy() <= yeter) k.countDown(); }
        @Override public void onStatusChanged(String s, int i, Bundle b) { }
        @Override public void onProviderEnabled(String s) { }
        @Override public void onProviderDisabled(String s) { }
        @Override public void close() { m.removeUpdates(this); t.quitSafely(); }
    }
    /** telefon kullanılmazken yaklaşık 15 dakikada bir; bakan varsa o baktıkça */
    public static final class Gorevli extends JobService {
        @Override public boolean onStartJob(JobParameters p) {
            Context c = getApplicationContext();
            new Thread(() -> {
                if (gonder(c, CANLI)) c.getSystemService(JobScheduler.class).schedule(is(c, IS_NO + 1).setMinimumLatency(1000).setOverrideDeadline(10000).build());
                jobFinished(p, false);
            }).start();
            return true;
        }
        @Override public boolean onStopJob(JobParameters p) { kes = true; return true; }
    }
}
