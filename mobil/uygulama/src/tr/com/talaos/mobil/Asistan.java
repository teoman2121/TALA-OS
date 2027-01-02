package tr.com.talaos.mobil;

import android.Manifest;
import android.app.*;
import android.content.*;
import android.content.pm.PackageManager;
import android.database.Cursor;
import android.graphics.*;
import android.graphics.drawable.GradientDrawable;
import android.net.ConnectivityManager;
import android.net.Uri;
import android.os.*;
import android.view.*;
import android.view.inputmethod.EditorInfo;
import android.widget.*;
import java.io.File;
import java.util.*;

/**
 * Sesli Asistan: hangi uygulama açık olursa olsun ekranın altından yükselir, dinler, yapar ya da yanıtlar.
 * Duyma, düşünme ve konuşma Motor'da (ayrı süreç) ve yalnızca telefonda yapılır.
 */
public final class Asistan extends Activity {
    private static final String GH = "https://github.com/teoman2121/TALA-OS/releases/download/asistan-v1.0/", HF = "https://huggingface.co/ggerganov/whisper.cpp/resolve/5359861c739e955e79d9a303bcbc70fb988958b1/";
    private static final int BOS = 0, DINLE = 1, DUSUN = 2, KONUS = 3;
    private final Handler el = new Handler(Looper.getMainLooper());
    private FrameLayout kok;
    private LinearLayout icerik;
    private TextView soru, yanit, durum;
    private EditText yazi;
    private Dalga dalga;
    private int mod;
    private boolean kapaniyor;

    /* ---- motorla bağlantı: asistan ekrandan çekilince hemen kopar, motorun süreci biter ve bellek boşalır ---- */
    private static Messenger motor;
    private static Asistan on;
    private static boolean bagli, kuruluyor; /* kuruluyor: indirilen dosyalar denetleniyor, bu iş bitmeden motor kapanmaz */
    private static Context uyg;
    private static void birak() { if (on == null && bagli && !kuruluyor) { bagli = false; motor = null; uyg.unbindService(BAG); } }
    private static final ServiceConnection BAG = new ServiceConnection() {
        @Override public void onServiceConnected(ComponentName c, IBinder b) { motor = new Messenger(b); if (on != null) { on.yolla(Motor.MERHABA, null, 0); on.basla(); } }
        @Override public void onServiceDisconnected(ComponentName c) { motor = null; if (on != null && on.mod != BOS) { on.mod(BOS); on.goster(null, "Asistan kapandı. Telefonda yeterli boş bellek olmayabilir."); } }
    };
    private static final Messenger GELEN = new Messenger(new Handler(Looper.getMainLooper(), m -> { if (m.what == Motor.KURULDU) kuruluyor = false; if (on != null) on.geldi(m.what, m.arg1, m.peekData() == null ? null : m.getData().getString("s")); else birak(); return true; }));
    static boolean uygun(Context c) {
        if (Build.VERSION.SDK_INT < 28 || !Build.SUPPORTED_ABIS[0].equals("arm64-v8a")) return false;
        try (java.io.BufferedReader r = new java.io.BufferedReader(new java.io.FileReader("/proc/cpuinfo"))) { for (String s; (s = r.readLine()) != null;) if (s.contains("asimddp")) return true; } catch (java.io.IOException ignored) { }
        return false;
    }
    /** yapay zekâ için en az 6 GB'lık telefon (sistemin gördüğü 5,3 GB) */
    private boolean bellekVar() { ActivityManager.MemoryInfo m = new ActivityManager.MemoryInfo(); getSystemService(ActivityManager.class).getMemoryInfo(m); return m.totalMem > 5_300_000_000L; }
    private void yolla(int ne, String s, int a) {
        if (motor == null) return;
        Message m = Message.obtain(null, ne, a, 0);
        m.replyTo = GELEN;
        if (s != null) { Bundle b = new Bundle(); b.putString("s", s); m.setData(b); }
        try { motor.send(m); } catch (RemoteException ignored) { }
    }

    @Override protected void onCreate(Bundle b) {
        super.onCreate(b);
        Ayar.oku();
        Dil.uygula(this);
        Window w = getWindow();
        w.setStatusBarColor(0);
        w.setNavigationBarColor(0);
        if (Build.VERSION.SDK_INT >= 29) w.setNavigationBarContrastEnforced(false);
        if (Build.VERSION.SDK_INT >= 30) w.setDecorFitsSystemWindows(false);
        kok = new FrameLayout(this);
        kok.setBackground(new GradientDrawable(GradientDrawable.Orientation.BOTTOM_TOP, new int[]{0xFA0E0918, 0xE60E0918, 0xBF0E0918}));
        kok.setOnClickListener(v -> kapat());
        dalga = new Dalga();
        dalga.setContentDescription("Konuşmak için dokunun");
        dalga.setOnClickListener(v -> dokun());
        kok.addView(dalga, Ui.fp(-1, 210, Gravity.BOTTOM));
        LinearLayout l = Ui.dikey(this);
        ScrollView k = new ScrollView(this);
        k.setFillViewport(true);
        k.setVerticalScrollBarEnabled(false);
        icerik = Ui.dikey(this);
        icerik.setGravity(Gravity.BOTTOM);
        icerik.setOnClickListener(v -> kapat());
        Ui.ic(icerik, 22, 60, 22, 10);
        soru = Ui.yazi(this, "", 17, Ui.R, 0xB3FFFFFF);
        yanit = Ui.yazi(this, "", 24, Ui.M, -1);
        yanit.setLineSpacing(0, 1.12f);
        yanit.setTextIsSelectable(true);
        yanit.setAccessibilityLiveRegion(View.ACCESSIBILITY_LIVE_REGION_POLITE);
        icerik.addView(soru, Ui.lp(-1, -2, 0, 0, 0, 10));
        icerik.addView(yanit, Ui.lp(-1, -2));
        k.addView(icerik, new FrameLayout.LayoutParams(-1, -1));
        l.addView(k, Ui.lp(-1, 0, 1));
        durum = Ui.ortala(Ui.yazi(this, "", 15, Ui.M, 0xCCFFFFFF));
        l.addView(durum, Ui.lp(-1, -2, 0, 8, 0, 96));
        yazi = Ui.alan(this, "", "");
        yazi.setHint("Ya da yazın");
        yazi.setTextColor(-1);
        yazi.setHintTextColor(0x99FFFFFF);
        yazi.setBackground(Ui.kutu(0x33FFFFFF, 23));
        yazi.setImeOptions(EditorInfo.IME_ACTION_SEND);
        yazi.setOnEditorActionListener((v, i, e) -> { String s = yazi.getText().toString().trim(); if (!s.isEmpty()) { yazi.setText(""); anla(s); } return true; });
        l.addView(yazi, Ui.lp(-1, 46, 20, 0, 20, 14));
        kok.addView(l, new FrameLayout.LayoutParams(-1, -1));
        kok.setOnApplyWindowInsetsListener((v, i) -> {
            int ust = i.getSystemWindowInsetTop(), alt = i.getSystemWindowInsetBottom();
            if (Build.VERSION.SDK_INT >= 30) { android.graphics.Insets s = i.getInsets(WindowInsets.Type.systemBars() | WindowInsets.Type.ime()); ust = s.top; alt = s.bottom; }
            l.setPadding(0, ust, 0, alt);
            return i;
        });
        setContentView(kok);
        if (Build.VERSION.SDK_INT >= 30 && w.getInsetsController() != null) { w.getInsetsController().setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE); w.getInsetsController().hide(WindowInsets.Type.statusBars()); }
        if (!Ui.hareketAz()) { kok.setAlpha(0); kok.animate().alpha(1).setDuration(180); l.setTranslationY(Ui.dp(70)); l.animate().translationY(0).setDuration(320).setInterpolator(new android.view.animation.DecelerateInterpolator(2)); dalga.setTranslationY(Ui.dp(210)); dalga.animate().translationY(0).setDuration(420).setInterpolator(new android.view.animation.DecelerateInterpolator(2)); }
        on = this;
        uyg = getApplicationContext();
        if (!uygun(this)) { mod(BOS); goster(null, "Konuşma bu telefonun işlemcisinde çalışmıyor. İsteğinizi aşağıya yazabilirsiniz: sayaç, alarm, not, anımsatıcı ya da uygulama açma."); return; }
        if (!bagli) bagli = getApplicationContext().bindService(new Intent(this, Motor.class), BAG, BIND_AUTO_CREATE | BIND_IMPORTANT);
        else if (motor != null) { yolla(Motor.MERHABA, null, 0); basla(); }
    }
    /** hazırsa hemen dinler; eksik varsa neyin indirileceğini gösterir */
    private void basla() {
        if (!Motor.kulakVar(this)) { kurulum(); return; }
        if (checkSelfPermission(Manifest.permission.RECORD_AUDIO) != PackageManager.PERMISSION_GRANTED) { mod(BOS); goster(null, "Sizi duyabilmem için mikrofon izni gerekiyor. Sesiniz telefondan çıkmaz."); requestPermissions(new String[]{Manifest.permission.RECORD_AUDIO}, 1); return; }
        dinle();
    }
    @Override public void onRequestPermissionsResult(int k, String[] p, int[] r) { if (r.length > 0 && r[0] == PackageManager.PERMISSION_GRANTED) dinle(); else goster(null, "Mikrofon izni verilmedi. İsteğinizi yazabilirsiniz."); }
    @Override protected void onNewIntent(Intent i) { super.onNewIntent(i); if (mod == BOS) basla(); }
    private final Runnable cekil = this::finish;
    @Override protected void onStart() { super.onStart(); el.removeCallbacks(cekil); }
    /** başka uygulamaya geçildi ya da ekran kapandı: asistan kapanır, yapay zekâ bellekte kalmaz */
    @Override protected void onStop() { super.onStop(); if (isChangingConfigurations()) return; if (mod != BOS) { yolla(Motor.SUS, null, 0); mod(BOS); } el.postDelayed(cekil, 400); }
    @Override public void onBackPressed() { kapat(); }
    @Override protected void onDestroy() {
        super.onDestroy();
        el.removeCallbacksAndMessages(null);
        if (on != this) return;
        on = null;
        yolla(Motor.SUS, null, 0);
        birak();
    }
    void kapat() {
        if (kapaniyor) return;
        kapaniyor = true;
        yolla(Motor.SUS, null, 0);
        kok.animate().alpha(0).setDuration(Ui.sure(160)).withEndAction(() -> { finish(); overridePendingTransition(0, 0); });
    }

    /* ---- konuşma akışı ---- */
    private boolean hazirlik; /* model yönergeyi ilk kez okuyor */
    private void mod(int m) {
        mod = m;
        durum.setText(m == DINLE ? "Dinliyorum" : m == DUSUN ? hazirlik ? "İlk kullanım için hazırlanıyor, birkaç dakika sürebilir" : "Düşünüyorum" : m == BOS && Motor.kulakVar(this) && uygun(this) ? "Konuşmak için dalgaya dokunun" : "");
        dalga.seviye(m == DUSUN ? 0.2f : 0.06f);
        getWindow().getDecorView().setKeepScreenOn(m != BOS);
    }
    void goster(String s, String y) { if (s != null) soru.setText(s); yanit.setText(y == null ? "" : y); }
    private void dinle() { if (motor == null) return; goster("", null); mod(DINLE); yolla(Motor.DINLE, null, 0); }
    private void dokun() {
        if (!uygun(this) || !Motor.kulakVar(this)) return;
        if (mod == DINLE) yolla(Motor.BITIR, null, 0); else { yolla(Motor.SUS, null, 0); basla(); }
    }
    void olmadi(String s) { goster(null, s); }
    private void anla(String s) { goster("“" + s + "”", null); Komut k = Komut.bul(this, s); if (k != null) yap(k); else dusun(s); }
    private void yap(Komut k) {
        goster(null, k.yanit);
        if (k.is != null) k.is.run();
        if (motor == null) { mod(BOS); return; }
        mod(KONUS);
        yolla(Motor.SOYLE, k.soz.replace("°", " derece"), 0);
    }
    private void dusun(String s) {
        if (motor == null || !Motor.beyinVar(this)) { mod(BOS); goster(null, "Bunu yanıtlamak için yapay zekâ modeli gerekiyor."); if (uygun(this)) kurulum(); return; }
        mod(DUSUN);
        yolla(Motor.SOR, s, 0);
    }
    private void geldi(int ne, int a, String s) {
        switch (ne) {
            case Motor.SEVIYE: if (a < 0) mod(DUSUN); else if (mod == DINLE || mod == KONUS) dalga.seviye(0.08f + a / 1000f); break;
            case Motor.DUYDU: if (s == null || s.isEmpty()) { mod(BOS); goster("", "Sizi duyamadım."); } else anla(s); break;
            case Motor.KOMUT: { Komut k = Komut.arac(this, s); if (k != null) yap(k); else { mod(KONUS); goster(null, "Bunu yapamıyorum."); yolla(Motor.SOYLE, "Bunu yapamıyorum.", 0); } break; }
            case Motor.CUMLE: if (mod == DUSUN && yanit.length() > 0) yanit.setText(""); yanit.setText(yanit.length() == 0 ? s : yanit.getText() + " " + s); break;
            case Motor.KONUSUYOR: if (a == 1) mod(KONUS); break;
            case Motor.BITTI: mod(BOS); break;
            case Motor.HAZIRLIK: hazirlik = a == 1; if (mod == DUSUN) mod(DUSUN); break;
            case Motor.HATA: mod(BOS); goster(null, s); break;
            case Motor.KURULDU: el.removeCallbacksAndMessages(null); if (a == 0) { goster(null, "İndirilen dosya bozuk çıktı. Yeniden deneyin."); } else { yolla(Motor.MERHABA, null, 0); goster("", s.equals("beyin") ? "Yapay zekâ hazır. Ne istediğinizi doğal biçimde söyleyebilirsiniz." : "Artık sizi duyabiliyorum."); } kurulum(); break;
            default: break;
        }
    }
    /** uygulama açar, sonra çekilir */
    void uygulama(String kimlik) {
        Uygulamalar.U u = Uygulamalar.harita.get(kimlik);
        el.postDelayed(() -> {
            if (u == null || u.pencere) startActivity(new Intent(Intent.ACTION_VIEW, Uri.parse("tala://" + kimlik), this, Ev.class).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK));
            else if (!Uygulamalar.baslat(this, u, null, null)) { olmadi("Uygulama açılamadı."); return; }
            finish();
        }, 900);
    }
    void git(Intent i) { el.postDelayed(() -> { try { startActivity(i.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)); finish(); } catch (ActivityNotFoundException e) { olmadi("Bunu açacak bir uygulama yok."); } }, 900); }

    /* ---- ilk kurulum: konuşma tanıma ve yapay zekâ ayrı ayrı indirilir ---- */
    private LinearLayout kur;
    private void kurulum() {
        if (kur != null) icerik.removeView(kur);
        kur = Ui.dikey(this);
        boolean k = Motor.kulakVar(this), b = Motor.beyinVar(this);
        mod(BOS);
        if (k && b) { kur = null; el.postDelayed(() -> { if (mod == BOS) mod(BOS); }, 10); return; }
        if (yanit.length() == 0) goster("", "Asistan telefonunuzda çalışır; sesiniz ve sorularınız dışarı gönderilmez. Bunun için modelleri bir kez indirmeniz gerekiyor.");
        if (!k) satir("Konuşma tanıma", "190 MB · sayaç, alarm, not ve uygulama açma", false);
        if (!b) { if (bellekVar()) satir("Yapay zekâ", "2,5 GB · ne istediğinizi anlar, sorularınızı yanıtlar", true); else kur.addView(Ui.yazi(this, "Yapay zekâ için en az 6 GB bellekli bir telefon gerekiyor. Öteki özellikler çalışır.", 15, Ui.R, 0xB3FFFFFF), Ui.lp(-1, -2, 0, 14, 0, 0)); }
        kur.addView(Ui.yazi(this, "Wi-Fi önerilir. Modeller: Whisper (MIT), Qwen3-4B (Apache 2.0)", 13, Ui.R, 0x99FFFFFF), Ui.lp(-1, -2, 0, 12, 0, 0));
        icerik.addView(kur, Ui.lp(-1, -2, 0, 16, 0, 0));
    }
    private void satir(String ad, String alt, boolean beyin) {
        LinearLayout s = Ui.yatay(this), t = Ui.dikey(this);
        s.setBackground(Ui.kutu(0x24FFFFFF, 18));
        Ui.ic(s, 16, 12, 12, 12);
        t.addView(Ui.yazi(this, ad, 17, Ui.S, -1));
        TextView d = Ui.yazi(this, alt, 14, Ui.R, 0xB3FFFFFF);
        t.addView(d, Ui.lp(-1, -2, 0, 2, 0, 0));
        s.addView(t, Ui.lp(0, -2, 1));
        TextView i = Ui.ortala(Ui.yazi(this, "İndir", 15, Ui.S, 0xFF2A1420));
        i.setBackground(Ui.kutu(0xFFF3A765, 17));
        i.setMinWidth(Ui.dp(74));
        Ui.ic(i, 14, 0, 14, 0);
        s.addView(i, Ui.lp(-2, 34, 12, 0, 0, 0));
        long[] no = nolar(beyin);
        if (no[0] != 0) izle(beyin, d, i);
        else if (kuruluyor) { d.setText("Denetleniyor…"); i.setVisibility(View.GONE); }
        i.setOnClickListener(v -> {
            boolean yine = i.getText().toString().equals(YINE); /* mobil veriden indirmeyi kullanıcı açıkça istedi */
            if (nolar(beyin)[0] != 0) { iptal(beyin); if (!yine) { kurulum(); return; } }
            if (!yine && kotali()) { kotaSor(beyin, d, i); return; }
            indir(beyin, d, i, yine);
        });
        kur.addView(s, Ui.lp(-1, -2, 0, 10, 0, 0));
    }
    private static final String YINE = "Yine de indir";
    /** etkin bağlantı mobil veri, başka telefonun paylaşımı ya da kotalı işaretlenmiş bir Wi-Fi mi */
    private boolean kotali() { ConnectivityManager c = getSystemService(ConnectivityManager.class); return c.getActiveNetwork() != null && c.isActiveNetworkMetered(); }
    private void kotaSor(boolean b, TextView d, TextView i) { d.setText("Wi-Fi yok ya da kotalı (mobil veri, hotspot). " + Dosya.boy(b ? Motor.BEYIN_BOY : Motor.KULAK_BOY) + " kotanızdan düşer."); i.setText(YINE); }
    private static String anahtar(boolean b) { return b ? "asistan_beyin" : "asistan_kulak"; }
    private long[] nolar(boolean b) { String[] s = Ayar.yerel.getString(anahtar(b), "0,0").split(","); return new long[]{Long.parseLong(s[0]), Long.parseLong(s[1])}; }
    private void iptal(boolean b) { DownloadManager m = getSystemService(DownloadManager.class); Indir.durdur(b ? 1 : 0); for (long n : nolar(b)) if (n > 0) m.remove(n); Ayar.yerel.edit().remove(anahtar(b)).apply(); }
    private long iste(String adres, String ad, String baslik, boolean kota) {
        new File(Motor.klasor(this), ad).delete();
        return getSystemService(DownloadManager.class).enqueue(new DownloadManager.Request(Uri.parse(adres)).setTitle(baslik).setAllowedOverMetered(kota).setAllowedOverRoaming(false).setNotificationVisibility(DownloadManager.Request.VISIBILITY_VISIBLE).setDestinationInExternalFilesDir(this, "asistan", ad));
    }
    private File[] parcalar(boolean b) { File k = Motor.klasor(this); return b ? new File[]{new File(k, Motor.BEYIN + ".parca1"), new File(k, Motor.BEYIN + ".parca2")} : new File[]{new File(k, Motor.KULAK + ".indi")}; }
    private static long[] boylar(boolean b) { return b ? new long[]{Motor.PARCA_BOY, Motor.BEYIN_BOY - Motor.PARCA_BOY} : new long[]{Motor.KULAK_BOY}; }
    /** daha önce inmiş parçalar duruyorsa yeniden indirilmez; özeti tutmazsa motor siler */
    private boolean tamMi(boolean b) {
        File[] f = parcalar(b);
        long[] l = boylar(b);
        if (b && (f[0].length() == Motor.BEYIN_BOY && !f[1].exists() || f[0].length() > l[0] && f[1].length() == l[1])) return true; /* birleştirme ya da denetleme yarıda kalmış */
        for (int i = 0; i < f.length; i++) if (f[i].length() != l[i]) return false;
        return true;
    }
    private void kur(boolean b, TextView d, TextView i) { kuruluyor = true; Ayar.yerel.edit().remove(anahtar(b)).apply(); d.setText("Denetleniyor…"); i.setVisibility(View.GONE); yolla(Motor.BIRLESTIR, null, b ? 1 : 0); }
    private Indir kendi(boolean b) {
        boolean kota = Ayar.yerel.getBoolean(anahtar(b) + "_kota", false);
        return b ? Indir.al(this, 1, new String[]{GH + Motor.BEYIN + ".parca1", GH + Motor.BEYIN + ".parca2"}, parcalar(b), boylar(b), kota)
            : Indir.al(this, 0, new String[]{HF + Motor.KULAK}, parcalar(b), boylar(b), kota);
    }
    private void indir(boolean b, TextView d, TextView i, boolean kota) {
        boolean yer = Motor.klasor(this).getUsableSpace() > 700_000_000L; /* ikinci parça birincinin sonuna eklenir */
        if (yer && tamMi(b)) { kur(b, d, i); return; }
        long gerek = b ? Motor.BEYIN_BOY + 1_000_000_000L : Motor.KULAK_BOY + 200_000_000L;
        if (Motor.klasor(this).getUsableSpace() < gerek) { d.setText("Yeterli yer yok: " + Dosya.boy(gerek) + " boş alan gerekiyor."); return; }
        try {
            long x = b ? iste(GH + Motor.BEYIN + ".parca1", Motor.BEYIN + ".parca1", "TALA-OS yapay zekâ (1/2)", kota) : iste(HF + Motor.KULAK, Motor.KULAK + ".indi", "TALA-OS konuşma tanıma", kota), y = b ? iste(GH + Motor.BEYIN + ".parca2", Motor.BEYIN + ".parca2", "TALA-OS yapay zekâ (2/2)", kota) : 0;
            Ayar.yerel.edit().putString(anahtar(b), x + "," + y).putBoolean(anahtar(b) + "_kota", kota).apply();
        } catch (RuntimeException e) { Ayar.yerel.edit().putString(anahtar(b), "-1,0").putBoolean(anahtar(b) + "_kota", kota).apply(); } /* indirme hizmeti kapalı: uygulama kendisi indirir */
        izle(b, d, i);
    }
    private void izle(boolean b, TextView d, TextView i) {
        i.setText("Durdur");
        long top = b ? Motor.BEYIN_BOY : Motor.KULAK_BOY;
        long[] son = {-1, SystemClock.uptimeMillis()}; /* son ilerleme: bayt, an */
        el.post(new Runnable() { @Override public void run() {
            long[] n = nolar(b);
            if (n[0] == 0 || kuruluyor) return;
            long inen = 0;
            int biten = 0, hata = 0, kac = n[1] == 0 ? 1 : 2;
            boolean bekliyor = false;
            if (n[0] == -1) { Indir k = kendi(b); inen = k.inen(); if (k.bitti) biten = kac; else if (k.hata) hata = 1; }
            else try (Cursor c = getSystemService(DownloadManager.class).query(new DownloadManager.Query().setFilterById(kac == 1 ? new long[]{n[0]} : n))) {
                if (c == null || c.getCount() < kac) hata = 1;
                while (c != null && c.moveToNext()) {
                    inen += Math.max(0, c.getLong(c.getColumnIndexOrThrow(DownloadManager.COLUMN_BYTES_DOWNLOADED_SO_FAR)));
                    int s = c.getInt(c.getColumnIndexOrThrow(DownloadManager.COLUMN_STATUS));
                    if (s == DownloadManager.STATUS_SUCCESSFUL) biten++; else if (s == DownloadManager.STATUS_FAILED) hata = 1; else if (s == DownloadManager.STATUS_PAUSED) bekliyor = true;
                }
            }
            if (hata > 0) { iptal(b); d.setText("İndirilemedi. Yeniden deneyin."); i.setText("İndir"); return; }
            if (biten == kac) { kur(b, d, i); return; }
            if (inen != son[0]) { son[0] = inen; son[1] = SystemClock.uptimeMillis(); }
            String oran = "%" + inen * 100 / top + " · " + Dosya.boy(inen) + " / " + Dosya.boy(top);
            i.setText("Durdur");
            if (!bekliyor && SystemClock.uptimeMillis() - son[1] < 3000) d.setText(oran);
            else if (getSystemService(ConnectivityManager.class).getActiveNetwork() == null) d.setText("İnternet bağlantısı bekleniyor · " + oran);
            else if (kotali() && !Ayar.yerel.getBoolean(anahtar(b) + "_kota", false)) { if (inen == 0) kotaSor(b, d, i); else d.setText("Wi-Fi bekleniyor · " + oran); }
            else {
                d.setText("Bağlanılıyor… · " + oran);
                if (n[0] > 0 && inen == 0 && SystemClock.uptimeMillis() - son[1] > 7000) { /* Android'in indirme hizmeti başlamadı */
                    iptal(b);
                    for (File f : parcalar(b)) f.delete(); /* o hizmet dosyayı baştan tam boyda ayırır, sürdürülemez */
                    Ayar.yerel.edit().putString(anahtar(b), "-1,0").apply();
                    son[1] = SystemClock.uptimeMillis();
                }
            }
            el.postDelayed(this, 700);
        } });
    }

    /** TALA'nın gün batımı dalgaları: sesle yükselir, düşünürken yavaşça akar */
    private final class Dalga extends View {
        private final int[] renk = {0xDCF3A765, 0xDCDD6A4D, 0xDC94406A, 0xE64A2A63, 0xFF1B1230};
        private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Path y = new Path();
        private float s = 0.06f, h = 0.06f;
        Dalga() { super(Asistan.this); setAccessibilityDelegate(new Ui.DugmeErisim()); }
        void seviye(float v) { h = Math.min(1, v); }
        @Override protected void onDraw(Canvas c) {
            float w = getWidth(), b = getHeight(), d = Ui.dpf(1);
            double t = SystemClock.uptimeMillis();
            s += (h - s) * 0.16f;
            for (int i = 0; i < renk.length; i++) {
                float u = d * (58 + i * 21), g = d * (8 + s * 50) * (1 - i * 0.13f);
                double v = t / (1400 + i * 380) * (i % 2 == 0 ? 1 : -1);
                y.rewind();
                y.moveTo(0, b);
                for (float x = 0; x <= w + 10 * d; x += 10 * d) y.lineTo(x, (float) (u + g * (Math.sin(x / d / (105 + i * 24) + v + i) * 0.62 + Math.sin(x / d / (44 + i * 7) - v * 1.7) * 0.38)));
                y.lineTo(w, b);
                y.close();
                p.setColor(renk[i]);
                c.drawPath(y, p);
            }
            if (!Ui.hareketAz() || mod != BOS) postInvalidateOnAnimation();
        }
    }
}
