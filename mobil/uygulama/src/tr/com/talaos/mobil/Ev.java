package tr.com.talaos.mobil;

import android.app.ActivityOptions;
import android.app.role.RoleManager;
import android.content.*;
import android.content.pm.*;
import android.graphics.*;
import android.media.AudioManager;
import android.net.*;
import android.os.*;
import android.provider.Settings;
import android.view.*;
import android.widget.*;
import java.util.*;

/** Ana ekran: Android'in ana ekranının (HOME) yerine geçer; kendi uygulamalarımız bunun içinde pencere olarak açılır. */
public final class Ev extends Taban {
    static float IKON = 60;
    float hucreW = 1, hucreH = 1, pay, izgaraUst, ekranKose;
    private Kok kok;
    private FrameLayout altKat, evKat, govde, klasorKat, menuKat;
    FrameLayout surukKat;
    private ImageView arka, arkaCam;
    private View golge, karart, cizgi;
    Sayfalar sayfalar;
    Dock dock;
    private Hap hap;
    private TextView bitti, duzenle;
    private Sahne sahne;
    Durum durum;
    private Bugun bugun;
    private Kitaplik kitaplik;
    Denetim denetim;
    private Bildirim bildirim;
    Spot spot;
    final Duzen duzen = new Duzen();
    private final Surukle surukle = new Surukle(this);
    private Klasor klasor;
    private final LinkedHashMap<String, Pencere> acikler = new LinkedHashMap<>(8, 0.75f, true);
    private final Map<String, Integer> renkler = new java.util.concurrent.ConcurrentHashMap<>();
    private final Handler el = new Handler(Looper.getMainLooper());
    private LauncherApps.Callback izle;
    private ConnectivityManager.NetworkCallback ag;
    private String gorunum = "", sahteKimlik;
    private boolean duzende, durdu, kendiCizgi, ortuAcik;
    private float pencereQ, klasorQ, sayfaQ;
    private View tutulan;
    private Duzen.Y tutulanY;
    private Menu menu;
    private final Rect kesik = new Rect();
    private Cubuk cubuk;

    /* ================= kuruluş ================= */
    @Override protected void onCreate(Bundle b) {
        super.onCreate(b);
        if (getResources().getConfiguration().smallestScreenWidthDp < 600) setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_PORTRAIT);
        Window w = getWindow();
        w.setStatusBarColor(0);
        w.setNavigationBarColor(0);
        if (Build.VERSION.SDK_INT >= 29) { w.setNavigationBarContrastEnforced(false); w.setStatusBarContrastEnforced(false); }
        if (Build.VERSION.SDK_INT >= 30) w.setDecorFitsSystemWindows(false);
        if (Build.VERSION.SDK_INT >= 28) { WindowManager.LayoutParams p = w.getAttributes(); p.layoutInDisplayCutoutMode = Build.VERSION.SDK_INT >= 30 ? WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_ALWAYS : WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES; w.setAttributes(p); }
        ekranKose = Ui.dpf(40);
        IKON = Ayar.acik("ikon_buyuk", false) ? 68 : 60;
        SiviCam.oku();
        cubuk = new Cubuk(getWindow());
        kur();
        setContentView(kok);
        tamEkran();
        dinle();
        Intent i = getIntent();
        if (i.getData() != null) el.postDelayed(() -> uriAc(i), 400);
    }
    private FrameLayout kat(FrameLayout ust) { FrameLayout f = new FrameLayout(this); f.setClipChildren(false); ust.addView(f, new FrameLayout.LayoutParams(-1, -1)); return f; }
    private View ortu(FrameLayout ust, int renk) { View v = new View(this); v.setBackgroundColor(renk); v.setAlpha(0); ust.addView(v, new FrameLayout.LayoutParams(-1, -1)); return v; }
    private void kur() {
        kok = new Kok();
        kok.setBackgroundColor(0xFF000000);
        kok.setClipChildren(false);
        altKat = Bulanik.Kat.ekle(kok);
        evKat = Bulanik.Kat.ekle(altKat);
        arka = new ImageView(this);
        arkaCam = new ImageView(this);
        for (ImageView v : new ImageView[]{arka, arkaCam}) { v.setScaleType(ImageView.ScaleType.FIT_XY); v.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO); evKat.addView(v, new FrameLayout.LayoutParams(-1, -1)); }
        arkaCam.setAlpha(0f);
        golge = ortu(evKat, 0xFF000000);
        govde = kat(evKat);
        bugun = new Bugun(this);
        kitaplik = new Kitaplik(this);
        sayfalar = new Sayfalar(this, bugun, kitaplik);
        govde.addView(sayfalar, new FrameLayout.LayoutParams(-1, -1));
        hap = new Hap();
        hap.setOnClickListener(v -> spot.ac());
        hap.setOnLongClickListener(v -> { startActivity(new Intent(this, Asistan.class)); return true; }); /* basılı tutunca Sesli Asistan */
        govde.addView(hap, Ui.fp(74, 30, Gravity.TOP | Gravity.CENTER_HORIZONTAL));
        dock = new Dock(this);
        govde.addView(dock, Ui.fp(-1, 92, Gravity.TOP));
        bitti = duzenHap("Bitti", v -> duzen(false));
        duzenle = duzenHap("Düzenle", v -> Duzenleme.menu(this, v));
        govde.addView(bitti, Ui.fp(-2, 30, Gravity.TOP | Gravity.RIGHT));
        govde.addView(duzenle, Ui.fp(-2, 30, Gravity.TOP | Gravity.LEFT));
        klasorKat = kat(altKat);
        sahne = new Sahne(this);
        altKat.addView(sahne, new FrameLayout.LayoutParams(-1, -1));
        surukKat = kat(kok);
        cizgi = new View(this);
        cizgi.setBackground(Ui.kutu(-1, 3));
        cizgi.setAlpha(0);
        kok.addView(cizgi, Ui.fp(139, 5, Gravity.BOTTOM | Gravity.CENTER_HORIZONTAL, 0, 0, 0, 8));
        karart = ortu(kok, 0xFF000000);
        spot = new Spot(this);
        bildirim = new Bildirim(this);
        denetim = new Denetim(this);
        kok.addView(spot, new FrameLayout.LayoutParams(-1, -1));
        menuKat = kat(kok);
        kok.addView(bildirim, new FrameLayout.LayoutParams(-1, -1));
        kok.addView(denetim, new FrameLayout.LayoutParams(-1, -1));
        durum = new Durum(this, false);
        kok.addView(durum, new FrameLayout.LayoutParams(-1, Ui.dp(70)));
        kok.setOnApplyWindowInsetsListener((v, i) -> { paylar(i); return i; });
        kok.addOnLayoutChangeListener((v, l, t, r, a, ol, ot, or, ob) -> { if (r - l != or - ol || a - t != ob - ot) kok.post(this::olc); });
    }
    private TextView duzenHap(String s, View.OnClickListener r) {
        TextView t = Ui.ortala(Ui.yazi(this, Dil.c(s), 15, Ui.S, -1));
        Ui.ic(t, 15, 0, 15, 0);
        t.setBackground(new Duvar.Cam(t, 15, 0x4DFFFFFF));
        t.setAccessibilityDelegate(new Ui.DugmeErisim());
        t.setOnClickListener(r);
        t.setVisibility(View.GONE);
        return t;
    }
    /** Android'in çubukları gizlenir; tuşlu gezinmede ekranın altından kaydırınca geçici olarak görünürler */
    private void tamEkran() {
        boolean hareketli = Settings.Secure.getInt(getContentResolver(), "navigation_mode", 0) == 2, tam = Ayar.acik("tam_ekran", true);
        kendiCizgi = !hareketli && tam;
        if (Build.VERSION.SDK_INT >= 30) {
            WindowInsetsController c = getWindow().getInsetsController();
            if (c == null) return;
            c.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
            c.hide(WindowInsets.Type.statusBars());
            if (kendiCizgi) c.hide(WindowInsets.Type.navigationBars()); else c.show(WindowInsets.Type.navigationBars());
            c.setSystemBarsAppearance(0, WindowInsetsController.APPEARANCE_LIGHT_STATUS_BARS | WindowInsetsController.APPEARANCE_LIGHT_NAVIGATION_BARS);
        } else getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_LAYOUT_STABLE | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY | (kendiCizgi ? View.SYSTEM_UI_FLAG_HIDE_NAVIGATION : 0));
    }
    private void paylar(WindowInsets i) {
        int ust, alt;
        if (Build.VERSION.SDK_INT >= 30) {
            ust = i.getInsetsIgnoringVisibility(WindowInsets.Type.statusBars() | WindowInsets.Type.displayCutout()).top;
            alt = kendiCizgi ? 0 : i.getInsets(WindowInsets.Type.navigationBars()).bottom;
            klavye = i.getInsets(WindowInsets.Type.ime()).bottom;
            if (Build.VERSION.SDK_INT >= 31) { RoundedCorner k = i.getRoundedCorner(RoundedCorner.POSITION_TOP_LEFT); if (k != null && k.getRadius() > 0) ekranKose = k.getRadius(); }
        } else { ust = Math.max(i.getSystemWindowInsetTop(), Ui.dp(24)); alt = kendiCizgi ? 0 : i.getSystemWindowInsetBottom(); klavye = alt > Ui.dp(140) ? alt : 0; if (klavye > 0) alt = 0; }
        if (Build.VERSION.SDK_INT >= 29 && i.getDisplayCutout() != null) kesik.set(i.getDisplayCutout().getBoundingRectTop()); else kesik.setEmpty();
        int w = kok.getWidth() > 0 ? kok.getWidth() : getResources().getDisplayMetrics().widthPixels;
        durum.kesik(kesik, ust, w);
        ustPay = durum.alt(ust);
        altPay = kendiCizgi ? Ui.dp(30) : alt;
        katPay();
        for (Pencere p : acikler.values()) p.paylar();
        bugun.paylar();
        kitaplik.paylar();
        spot.paylar();
        if (denetim.acik()) denetim.paylar();
        olc();
    }
    int boyH() { return kok.getHeight(); }
    int boyW() { return kok.getWidth(); }
    /** ızgaranın ölçüleri: kenar boşluğu, hücre boyu, Dock ve arama hapının yeri */
    private void olc() {
        int W = kok.getWidth(), H = kok.getHeight();
        if (W == 0 || H == 0) return;
        float yan = W * 0.0687f, adim = (W - 2 * yan - Ui.dpf(IKON)) / 3;
        hucreW = adim;
        pay = yan - (adim - Ui.dpf(IKON)) / 2;
        int da = kendiCizgi || altPay == 0 ? Ui.dp(12) : altPay + Ui.dp(4), db = Ui.dp(IKON + 32), du = H - da - db;
        FrameLayout.LayoutParams p = (FrameLayout.LayoutParams) dock.getLayoutParams();
        p.height = db; p.topMargin = du; p.leftMargin = p.rightMargin = Ui.dp(12); p.setMarginStart(Ui.dp(12)); p.setMarginEnd(Ui.dp(12));
        dock.setLayoutParams(p);
        FrameLayout.LayoutParams h = (FrameLayout.LayoutParams) hap.getLayoutParams();
        h.topMargin = du - Ui.dp(38);
        hap.setLayoutParams(h);
        for (View v : new View[]{bitti, duzenle}) { FrameLayout.LayoutParams q = (FrameLayout.LayoutParams) v.getLayoutParams(); q.topMargin = Math.max(Ui.dp(4), ustPay - Ui.dp(36)); q.leftMargin = q.rightMargin = Ui.dp(18); v.setLayoutParams(q); }
        float ust = ustPay + Ui.dpf(12), alt = du - Ui.dpf(44);
        int sat = (int) Ui.sinir((alt - ust) / Ui.dpf(88), 4, 6);
        hucreH = Math.min((alt - ust) / sat, Ui.dpf(103));
        izgaraUst = ust + (alt - ust - hucreH * sat) / 2;
        if (duzen.l.isEmpty() && duzen.dock.isEmpty() || duzen.sat != sat) duzen.yukle(sat);
        if (!Ayar.acik("asistan_ikon", false)) { Ayar.acikYaz("asistan_ikon", true); if (!duzen.var("asistan")) { duzen.ekle(new Duzen.Y('u', "asistan"), 0); duzen.kaydet(); } }
        if (!Ayar.acik("bul_ikon", false)) { Ayar.acikYaz("bul_ikon", true); if (!duzen.var("bul")) { duzen.ekle(new Duzen.Y('u', "bul"), 0); duzen.kaydet(); } } /* 1.9: ana ekrandaki ilk boş yere */
        sayfalar.yerlestir(false);
        dock.yerlestir(false);
        duvar();
    }
    private void duvar() {
        Duvar.hazirla(kok.getWidth(), kok.getHeight(), () -> {
            arka.setImageBitmap(Duvar.resim);
            arkaCam.setImageBitmap(Duvar.cam);
            for (View v : new View[]{dock, hap, bitti, duzenle}) v.invalidate();
            if (Ikonlar.kip() == 3) { for (View v : sayfalar.gor.values()) v.invalidate(); for (View v : dock.gor.values()) v.invalidate(); } /* cam ikonlar duvar kâğıdını bekliyordu */
        });
    }
    private void dinle() {
        izle = new LauncherApps.Callback() {
            @Override public void onPackageRemoved(String p, UserHandle u) { degisti(p, true); }
            @Override public void onPackageAdded(String p, UserHandle u) { degisti(p, false); }
            @Override public void onPackageChanged(String p, UserHandle u) { degisti(p, false); }
            @Override public void onPackagesAvailable(String[] p, UserHandle u, boolean r) { degisti(null, false); }
            @Override public void onPackagesUnavailable(String[] p, UserHandle u, boolean r) { degisti(null, false); }
        };
        getSystemService(LauncherApps.class).registerCallback(izle);
        IntentFilter f = new IntentFilter();
        for (String s : new String[]{Intent.ACTION_TIME_TICK, Intent.ACTION_TIME_CHANGED, Intent.ACTION_TIMEZONE_CHANGED, Intent.ACTION_BATTERY_CHANGED, Intent.ACTION_SCREEN_OFF, Intent.ACTION_AIRPLANE_MODE_CHANGED, AudioManager.RINGER_MODE_CHANGED_ACTION, PowerManager.ACTION_POWER_SAVE_MODE_CHANGED}) f.addAction(s);
        registerReceiver(alici, f);
        ag = new ConnectivityManager.NetworkCallback() { @Override public void onCapabilitiesChanged(Network n, NetworkCapabilities c) { el.post(() -> durum.oku()); } @Override public void onLost(Network n) { el.post(() -> durum.oku()); } };
        try { getSystemService(ConnectivityManager.class).registerDefaultNetworkCallback(ag); } catch (RuntimeException ignored) { }
    }
    private final BroadcastReceiver alici = new BroadcastReceiver() {
        private int gun = Calendar.getInstance().get(Calendar.DAY_OF_YEAR), zil = -1;
        @Override public void onReceive(Context c, Intent i) {
            String a = String.valueOf(i.getAction());
            switch (a) {
                case Intent.ACTION_SCREEN_OFF: if (Ayar.acik("kilit", true) && !Ayar.ilk()) try { startActivity(new Intent(Ev.this, Kilit.class).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_NO_ANIMATION)); } catch (RuntimeException ignored) { } return;
                case Intent.ACTION_BATTERY_CHANGED: durum.pil(i); return;
                case AudioManager.RINGER_MODE_CHANGED_ACTION: { int z = getSystemService(AudioManager.class).getRingerMode(); if (zil >= 0 && z != zil && !durdu) durum.goster(z == AudioManager.RINGER_MODE_NORMAL ? "zil" : "sessiz", 1900); zil = z; return; }
                case Intent.ACTION_TIME_TICK: case Intent.ACTION_TIME_CHANGED: case Intent.ACTION_TIMEZONE_CHANGED: {
                    int g = Calendar.getInstance().get(Calendar.DAY_OF_YEAR);
                    if (g != gun || !a.equals(Intent.ACTION_TIME_TICK)) { gun = g; yenile(); } else for (View v : sayfalar.gor.values()) if (v instanceof Arac) v.invalidate();
                    if (!gorunumAnahtari().equals(gorunum)) gorunumDegisti();
                    if (bildirim.acik()) bildirim.hazirlan();
                    durum.oku();
                    return;
                }
                default: durum.oku(); if (denetim.acik()) denetim.hazirlan();
            }
        }
    };
    private void degisti(String paket, boolean silindi) {
        Ikonlar.unut(paket);
        Set<String> once = new HashSet<>(Uygulamalar.harita.keySet());
        Uygulamalar.yenile(this);
        if (silindi) for (String k : once) if (k.startsWith("a:" + paket + "/") && !Uygulamalar.harita.containsKey(k)) duzen.kaldir(k);
        duzen.yeniler(once);
        duzenDegisti();
        kitaplik.doldur();
    }
    /** Ayarlar'dan: ikonlar ilk yerlerine döner */
    void duzenSifirla() { duzen.yukle(duzen.sat); duzenDegisti(); }
    void duzenDegisti() { duzen.kaydet(); sayfalar.yerlestir(true); dock.yerlestir(true); }
    private void yenile() { sayfalar.yenile(); dock.yenile(); bugun.doldur(); kitaplik.doldur(); }
    private String gorunumAnahtari() { return Ayar.koyu() + "|" + Ayar.sayi("dil", -1) + "|" + Duvar.no() + Duvar.kendiMi() + Duvar.kendi().lastModified() + "|" + Ayar.sayi("h24", 1) + Ayar.sayi("weekstart", 0) + "|" + Ayar.yerel.getInt("ikon_kip", 0) + Ayar.yerel.getInt("ikon_ton", 0) + Ayar.acik("ikon_buyuk", false) + Ayar.acik("ada", true) + Ayar.acik("tam_ekran", true) + SiviCam.anahtar(); }
    /** cam ayarı kaydırılırken: yalnızca camlar yeniden çizilir */
    void camDegisti() { gorunum = gorunumAnahtari(); for (View v : new View[]{dock, hap, bitti, duzenle}) v.invalidate(); }
    private boolean tonIs;
    /** renk kaydırılırken görünen ikonlar hemen boyanır; biri bitmeden gelen renklerin yalnızca sonuncusu işlenir */
    void tonCanli(int renk) { Ikonlar.canli = renk; if (!tonIs) { tonIs = true; tonAdim(); } }
    private void tonAdim() {
        int t = Ikonlar.canli;
        List<Oge> l = new ArrayList<>(dock.gor.values());
        for (Map.Entry<Duzen.Y, View> e : sayfalar.gor.entrySet()) if (e.getKey().s == sayfalar.sayfa && e.getValue() instanceof Oge) l.add((Oge) e.getValue());
        Ikonlar.canliBoya(this, l, t, () -> { if (Ikonlar.canli != 0 && Ikonlar.canli != t) tonAdim(); else tonIs = false; });
    }
    void tonBitti() { Ikonlar.canli = 0; Ikonlar.tabanlar.clear(); gorunum = gorunumAnahtari(); yenile(); }
    /** dil, görünüm, duvar kâğıdı ya da ikon ayarı değişti */
    @Override void gorunumDegisti() {
        int d = Dil.no;
        gorunum = gorunumAnahtari();
        Tala.yenile(this);
        IKON = Ayar.acik("ikon_buyuk", false) ? 68 : 60;
        SiviCam.oku();
        if (d != Dil.no) Uygulamalar.yenile(this);
        for (Duzen.Y o : new ArrayList<>(sayfalar.gor.keySet())) sayfalar.removeView(sayfalar.gor.remove(o));
        for (Duzen.Y o : new ArrayList<>(dock.gor.keySet())) dock.removeView(dock.gor.remove(o));
        dock.zemin();
        bitti.setText(Dil.c("Bitti"));
        duzenle.setText(Dil.c("Düzenle"));
        hap.invalidate();
        bugun.doldur();
        kitaplik.doldur();
        tamEkran();
        kok.requestApplyInsets();
        olc();
        if (sahne.tam() && sahne.p != null) sahne.p.goster();
    }

    /* ================= yaşam döngüsü ================= */
    @Override protected void onStart() {
        super.onStart();
        boolean d = durdu;
        durdu = false;
        if (d) { donusAn = android.os.SystemClock.uptimeMillis(); sahteDonus = sahne != null && sahne.sahteMi(); }
        if (Kilit.acildi) { Kilit.acildi = false; if (!sahne.acik()) giris(); }
        if (sahne == null || !sahne.sahteMi() || !d) return;
        /* Android uygulamasından dönülüyor: izin varsa örtüde, yoksa pencerenin içinde ikonuna küçülür */
        Kaynak k = sahne.kaynak();
        RectF r = new RectF();
        boolean var = k != null && k.yer(r) && r.centerX() > 0 && r.centerX() < kok.getWidth();
        if (gecis.oynat(var ? r : null, var ? k.kose() : 0, var ? k.resim() : null, sahne.renk())) sahne.hemenKapat();
        else el.post(() -> { if (sahne.sahteMi()) sahne.kapat(null); });
    }
    private final Gecis gecis = new Gecis(this);
    /** dönüş örtüsüne gelen dokunuş */
    void dokunus(MotionEvent e) { kok.dispatchTouchEvent(e); }
    /** ana ekran görünmezken, dönüş geçişi için görüntüsü çekilir */
    private void goruntuCek() {
        el.post(() -> {
            if (!durdu || !sahne.sahteMi()) return;
            float s = govde.getScaleX();
            govde.setScaleX(1); govde.setScaleY(1);
            sahne.kaynakGoster(true);
            gecis.cek(govde, durum);
            sahne.kaynakGoster(false);
            govde.setScaleX(s); govde.setScaleY(s);
        });
    }
    /** kilit açılınca ikonlar öne doğru gelip yerlerine oturur */
    private void giris() { new Yay(0.55f, 0.86f, 0, t -> { float s = 1.45f - 0.45f * t; govde.setScaleX(s); govde.setScaleY(s); govde.setAlpha(Ui.sinir(t * 1.5f, 0, 1)); arka.setScaleX(1.12f - 0.12f * t); arka.setScaleY(1.12f - 0.12f * t); }).git(1, null); }
    @Override protected void onResume() {
        super.onResume();
        tamEkran();
        Ayar.oku();
        if (Ayar.ilk()) { startActivity(new Intent(this, Kurulum.class)); return; }
        if (!gorunumAnahtari().equals(gorunum)) gorunumDegisti();
        for (View v : sayfalar.gor.values()) if (v instanceof Arac) v.invalidate();
        durum.oku();
        Bildirimler.dinle = () -> { sayfalar.yenile(); dock.yenile(); if (bildirim.acik()) bildirim.hazirlan(); };
        Bildirimler.dinle.run();
        if (denetim.acik()) denetim.hazirlan();
        if (sahne.p != null && sahne.tam()) sahne.p.goster();
        Bul.belki(this);
        el.postDelayed(() -> Guncelle.belki(this), 2500);
        Hava.tazele(this, () -> { for (View v : sayfalar.gor.values()) v.invalidate(); });
        /* uygulama hiç öne gelmediyse (iletişim kutusu gibi açıldıysa) kart geri kapanır */
        el.postDelayed(() -> { if (!durdu && hasWindowFocus() && sahne.sahteMi() && sahne.tam()) sahne.kapat(null); }, 900);
    }
    /** ana ekranda açık hiçbir şey yok: soru sorulabilir */
    boolean bosta() { return !durdu && hasWindowFocus() && !Ayar.ilk() && !sahne.acik() && acikPanel() == null && !katVar() && klasor == null && !duzende; }
    @Override public void onTrimMemory(int n) { super.onTrimMemory(n); if (n >= TRIM_MEMORY_UI_HIDDEN) Ikonlar.bosalt(n >= TRIM_MEMORY_BACKGROUND ? 0 : 12 << 20); }
    @Override protected void onPause() { super.onPause(); if (sahne.p != null && sahne.tam()) sahne.p.gizle(); }
    @Override protected void onStop() { super.onStop(); durdu = true; if (sahne.sahteMi()) goruntuCek(); if (menu != null) { menu.kapat(null); menu = null; } if (spot.acik()) spot.konumSifirla(); if (denetim.acik()) denetim.konumSifirla(); if (bildirim.acik()) bildirim.konumSifirla(); }
    @Override protected void onDestroy() {
        super.onDestroy();
        gecis.bitir();
        unregisterReceiver(alici);
        getSystemService(LauncherApps.class).unregisterCallback(izle);
        try { getSystemService(ConnectivityManager.class).unregisterNetworkCallback(ag); } catch (RuntimeException ignored) { }
        Bildirimler.dinle = null;
    }
    @Override public void onWindowFocusChanged(boolean v) { super.onWindowFocusChanged(v); if (v) tamEkran(); }
    private void uriAc(Intent i) { Uri u = i.getData(); if (u != null && "tala".equals(u.getScheme())) tala(u.getHost() + (u.getPath() == null ? "" : u.getPath()), i.getExtras() == null ? null : i); }
    @Override protected void onNewIntent(Intent i) { /* ana ekran tuşu ya da bildirimden gelen istek */
        super.onNewIntent(i);
        setIntent(i);
        if (i.getData() != null) { uriAc(i); return; }
        if (!durdu) anaEkran(android.os.SystemClock.uptimeMillis() - donusAn < 800);
    }
    private long donusAn;
    private boolean sahteDonus;
    /** ana ekran tuşu: en üstteki şeyi kapatır, uygulamayı ikonuna döndürür, zaten ana ekrandaysa ilk sayfaya gider. donus: başka uygulamadan gelindi, açıldığı sayfada kalınır */
    void anaEkran(boolean donus) {
        if (donus && sahteDonus) return;
        boolean kat = katVar();
        for (int n = 0; n < 6 && katVar(); n++) if (!katGeri()) break;
        Panel p = acikPanel();
        if (p != null) p.kapat();
        if (sahne.acik()) { if (!sahne.sahteMi()) sahne.kapat(null); return; }
        if (kat || p != null || donus) return;
        if (klasor != null) { klasorKapat(); return; }
        if (duzende) { duzen(false); return; }
        if (kitaplik.listede()) kitaplik.listeAc(false);
        if (sayfalar.sayfa != 0) sayfalar.git(0, 0);
    }
    @Override public void onBackPressed() {
        if (katGeri()) return;
        Panel p = acikPanel();
        if (p != null) { p.kapat(); return; }
        if (sahne.acik()) { if (sahne.p != null && sahne.tam() && sahne.p.geri()) return; sahne.kapat(null); return; }
        if (klasor != null) { klasorKapat(); return; }
        if (duzende) { duzen(false); return; }
        if (kitaplik.listede()) { kitaplik.listeAc(false); return; }
        if (sayfalar.sayfa != 0) sayfalar.git(0, 0);
    }

    /* ================= Taban ================= */
    @Override FrameLayout ustKat() { return menuKat; }
    @Override View arkaKat() { return spot.acik() ? spot.ic : altKat; }
    @Override void cubuklar(boolean koyu) { cubukKoyu = koyu; cubukGuncelle(); }
    private boolean cubukKoyu;
    void ortuRenk(boolean v) { if (ortuAcik != v) { ortuAcik = v; cubukGuncelle(); } }
    private void cubukGuncelle() {
        boolean k = cubukKoyu && sahne.acik() && acikPanel() == null && !ortuAcik;
        durum.yazi(k);
        ((android.graphics.drawable.GradientDrawable) cizgi.getBackground()).setColor(k ? 0xFF000000 : 0xFFFFFFFF);
    }
    @Override void tala(String yol, Intent ek) {
        int i = yol.indexOf('/');
        String k = i < 0 ? yol : yol.substring(0, i), alt = i < 0 ? "" : yol.substring(i + 1);
        Uygulamalar.U u = Uygulamalar.harita.get(k);
        if (u != null) Uygulamalar.say(u);
        if (u != null && !u.pencere) { androidAc(u, kaynakBul(k, null)); return; }
        pencere(k, alt, ek, null);
    }

    /* ================= uygulama açma ================= */
    void ac(Uygulamalar.U u, Kaynak k) {
        Uygulamalar.say(u);
        if (u.pencere) pencere(u.kimlik, "", null, k != null ? k : kaynakBul(u.kimlik, null)); else androidAc(u, k != null ? k : kaynakBul(u.kimlik, null));
    }
    private void pencere(String kimlik, String alt, Intent i, Kaynak k) {
        Pencere p = acikler.get(kimlik);
        if (p == null) {
            p = new Pencere(this, kimlik);
            acikler.put(kimlik, p);
            if (acikler.size() > 7) for (Iterator<Pencere> x = acikler.values().iterator(); x.hasNext();) { Pencere e = x.next(); if (e != sahne.p && e != p) { x.remove(); break; } }
        }
        boolean ayni = sahne.acik() && sahne.p == p;
        p.ac(alt, i);
        p.paylar();
        if (ayni && sahne.tam()) { p.goster(); return; }
        if (sahne.acik() && !ayni) sahne.hemenKapat();
        sahne.ac(p, k != null ? k : kaynakBul(kimlik, null), 0, null);
    }
    /** parmak ikona değer değmez hazırlık: pencere kurulur ya da uygulamanın açılış rengi okunur */
    private void isit(Uygulamalar.U u) {
        if (u.pencere) { if (!acikler.containsKey(u.kimlik)) { Pencere p = new Pencere(this, u.kimlik); acikler.put(u.kimlik, p); p.ac("", null); p.paylar(); } }
        else if (!renkler.containsKey(u.kimlik)) new Thread(() -> renkler.put(u.kimlik, Uygulamalar.acilisRengi(getApplicationContext(), u))).start();
    }
    private void androidAc(Uygulamalar.U u, Kaynak k) {
        sahteKimlik = u.kimlik;
        Integer renk = renkler.get(u.kimlik);
        if (renk == null) renkler.put(u.kimlik, renk = Uygulamalar.acilisRengi(this, u));
        RectF r = new RectF();
        Rect yer = k != null && k.yer(r) ? new Rect((int) r.left, (int) r.top, (int) r.right, (int) r.bottom) : null;
        ActivityOptions o = ActivityOptions.makeBasic();
        if (Build.VERSION.SDK_INT >= 33) o.setSplashScreenStyle(android.window.SplashScreen.SPLASH_SCREEN_STYLE_SOLID_COLOR);
        sahne.ac(null, k, renk, null);
        el.postDelayed(() -> { if (!Uygulamalar.baslat(this, u, yer, o.toBundle())) { sahne.kapat(null); Ui.kisa(this, "Uygulama açılamadı."); } }, Ui.hareketAz() ? 0 : 140);
    }
    /** pencerenin döneceği ikon: açıldığı yer duruyorsa o, yoksa Dock'ta, açık klasörde ya da bu sayfadaki karşılığı */
    Kaynak kaynakBul(String kimlik, Kaynak eski) {
        RectF r = new RectF();
        if (eski instanceof View && ((View) eski).isShown() && !icinde((View) eski, spot) && eski.yer(r) && r.centerX() > 0 && r.centerX() < kok.getWidth()) return eski;
        if (kimlik == null) kimlik = sahteKimlik;
        if (kimlik == null) return null;
        for (Oge g : dock.gor.values()) if (g.u != null && g.u.kimlik.equals(kimlik)) return g;
        if (klasor != null) { Oge g = klasor.bul(kimlik); if (g != null) return g; }
        if (sayfalar.ikonda()) for (Map.Entry<Duzen.Y, View> e : sayfalar.gor.entrySet()) { Duzen.Y o = e.getKey(); if (o.s == sayfalar.sayfa && e.getValue() instanceof Oge && (o.t == 'u' && o.k.equals(kimlik) || o.ic.contains(kimlik))) return (Oge) e.getValue(); }
        return null;
    }
    private static boolean icinde(View v, View ust) { for (ViewParent p = v.getParent(); p != null; p = p.getParent()) if (p == ust) return true; return false; }

    /* ---- derinlik ve bulanıklık ---- */
    /** q: 0 ana ekran, 1 uygulama ekranı kaplıyor */
    void derinlik(float q) {
        pencereQ = q;
        float s = 1 - 0.12f * q;
        govde.setScaleX(s);
        govde.setScaleY(s);
        klasorKat.setScaleX(s);
        klasorKat.setScaleY(s);
        klasorKat.setAlpha(1 - Ui.sinir(q * 1.5f, 0, 1));
        arka.setScaleX(1 + 0.1f * q);
        arka.setScaleY(1 + 0.1f * q);
        evBulanik();
        cizgi.setAlpha(kendiCizgi && !sahne.sahteMi() ? Ui.sinir(q * 1.6f - 0.6f, 0, 1) : 0);
        if (q > 0.5f != cizgiKoyu) { cizgiKoyu = q > 0.5f; cubukGuncelle(); }
    }
    private boolean cizgiKoyu;
    void klasorDerinlik(float e) { klasorQ = e; evBulanik(); }
    private void evBulanik() { float b = Math.max(pencereQ * Ui.dpf(12), klasorQ * Ui.dpf(20)); Bulanik.yap(evKat, b); golge.setAlpha(Math.max(Math.max(pencereQ * 0.24f, klasorQ * 0.16f), sayfaQ * 0.14f)); }
    /** uygulama ekranı tam kapladı: alttaki ana ekran çizilmez */
    void kapladi(boolean v) { evKat.setVisibility(v ? View.INVISIBLE : View.VISIBLE); klasorKat.setVisibility(v ? View.INVISIBLE : View.VISIBLE); }
    void pencereKapandi() { cubuklar(false); for (View v : sayfalar.gor.values()) if (v instanceof Arac) v.invalidate(); }
    /** Denetim Merkezi ve Spotlight'ın arkası: uygulama açıkken de gerçek içerik bulanıklaşır */
    void panelBulanik(float e, float koyuluk) { Bulanik.yap(altKat, e * Ui.dpf(30)); karart.setAlpha(e * koyuluk); }
    void panelAcildi(Panel p, boolean v) { cubukGuncelle(); altKat.setImportantForAccessibility(v ? View.IMPORTANT_FOR_ACCESSIBILITY_NO_HIDE_DESCENDANTS : View.IMPORTANT_FOR_ACCESSIBILITY_AUTO); }
    private Panel acikPanel() { for (Panel p : new Panel[]{denetim, bildirim, spot}) if (p != null && p.acik()) return p; return null; }
    /** sayfa kaydı: Dock, Uygulama Arşivi'ne ve Bugün'e geçerken ikon sayfalarıyla birlikte gider */
    void kaydi(float x, int n) {
        float sag = duzende ? 0 : Ui.sinir(x - (n - 1), 0, 1), sol = Ui.sinir(-x, 0, 1), u = Math.max(sag, sol), W = kok.getWidth();
        for (View v : new View[]{dock, hap}) { v.setTranslationX((sol - sag) * W); v.setVisibility(u > 0.995f ? View.INVISIBLE : View.VISIBLE); }
        arkaCam.setAlpha(u);
        arka.setVisibility(u >= 1 && Duvar.cam != null ? View.INVISIBLE : View.VISIBLE); /* üstü tümüyle örtülü */
        sayfaQ = u;
        evBulanik();
        hap.konum(x, n);
    }

    /* ================= klasör ================= */
    void klasorAc(Duzen.Y o, String ad, List<String> ic, Kaynak k) {
        if (klasor != null) return;
        klasor = new Klasor(this, o, ad, ic, k);
        klasorKat.addView(klasor, new FrameLayout.LayoutParams(-1, -1));
        klasor.ac();
    }
    void klasorKapat() { Klasor k = klasor; if (k == null) return; klasor = null; k.kapat(() -> klasorKat.removeView(k)); }
    boolean klasorAcik() { return klasor != null; }
    boolean klasorIci(float x, float y) { return klasor != null && klasor.icinde(x, y); }

    /* ================= düzenleme kipi ================= */
    boolean duzende() { return duzende; }
    void duzen(boolean v) {
        if (duzende == v) return;
        duzende = v;
        if (!v) { duzen.sikistir(); duzen.kaydet(); sayfalar.yerlestir(true); }
        sayfalar.duzen(v);
        dock.duzen(v);
        if (klasor != null) klasor.duzen(v);
        for (View x : new View[]{bitti, duzenle}) {
            x.animate().cancel();
            if (v) { x.setVisibility(View.VISIBLE); x.setAlpha(0); x.setScaleX(0.7f); x.setScaleY(0.7f); x.animate().alpha(1).scaleX(1).scaleY(1).setDuration(Ui.sure(320)).setInterpolator(Ui.EGRI).withEndAction(null); }
            else x.animate().alpha(0).setDuration(Ui.sure(160)).withEndAction(() -> x.setVisibility(View.GONE));
        }
        durum.animate().alpha(v ? 0 : 1).setDuration(Ui.sure(200));
        kaydi(sayfalar.yay.x, sayfalar.ikonSayfa());
    }
    /** ikon, klasör ve araç takımlarının dokunuşları */
    void baglan(View v, Duzen.Y o) {
        float[] son = new float[2];
        Runnable kaldir = () -> { if (!surukle.etkin()) surukleBasla(v, o, dokX, dokY); };
        v.setOnTouchListener((w, e) -> {
            int a = e.getActionMasked();
            if (a == MotionEvent.ACTION_DOWN) { son[0] = e.getX(); son[1] = e.getY(); if (duzende) el.postDelayed(kaldir, 190); else if (o.t == 'u') { Uygulamalar.U u = Uygulamalar.harita.get(o.k); if (u != null) el.post(() -> isit(u)); } }
            else if (a != MotionEvent.ACTION_MOVE || Math.hypot(e.getX() - son[0], e.getY() - son[1]) > Ui.dp(10)) el.removeCallbacks(kaldir);
            return false;
        });
        v.setOnClickListener(w -> {
            if (duzende) { if (v instanceof Oge ? ((Oge) v).eksiMi(son[0], son[1]) : ((Arac) v).eksiMi(son[0], son[1])) Duzenleme.kaldirSor(this, o); else if (o.t == 'k') klasorAc(o, o.k, o.ic, (Kaynak) v); return; }
            if (o.t == 'k') klasorAc(o, o.k, o.ic, (Kaynak) v);
            else if (o.t == 'w') aracAc((Arac) v);
            else { Uygulamalar.U u = Uygulamalar.harita.get(o.k); if (u != null) ac(u, (Kaynak) v); }
        });
        v.setOnLongClickListener(w -> {
            if (duzende || sayfalar.kayiyor) return true;
            w.performHapticFeedback(HapticFeedbackConstants.LONG_PRESS);
            tutulan = v;
            tutulanY = o;
            menu = Duzenleme.ogeMenusu(this, v, o, () -> menu = null);
            return true;
        });
    }
    /** Uygulama Arşivi ve Spotlight'taki ikonlar: taşınabilir ama yerleri değişmez */
    void baglanArsiv(Oge g) {
        g.setOnTouchListener((w, e) -> { if (e.getActionMasked() == MotionEvent.ACTION_DOWN && g.u != null) { Uygulamalar.U u = g.u; el.post(() -> isit(u)); } return false; });
        g.setOnClickListener(w -> { if (g.u == null) return; Ui.klavye(g, false); ac(g.u, g); if (spot.acik()) spot.kapat(); });
        g.setOnLongClickListener(w -> {
            if (g.u == null) return true;
            w.performHapticFeedback(HapticFeedbackConstants.LONG_PRESS);
            Duzen.Y o = new Duzen.Y('u', g.u.kimlik);
            boolean arsiv = !icinde(g, spot);
            if (arsiv) { tutulan = g; tutulanY = o; }
            menu = Duzenleme.ogeMenusu(this, g, o, () -> menu = null);
            return true;
        });
    }
    void aracAc(Arac a) { if (a.uygulama().isEmpty()) return; Uygulamalar.U u = Uygulamalar.harita.get(a.uygulama()); if (u != null) ac(u, a); }
    private void surukleBasla(View v, Duzen.Y o, float x, float y) {
        kok.iptal();
        duzen(true);
        if (klasor != null && klasor.o != null && klasor.o.ic.remove(o.k)) { if (klasor.o.ic.isEmpty()) { duzen.l.remove(klasor.o); duzen.dock.remove(klasor.o); } }
        else if (!duzen.l.contains(o) && !duzen.dock.contains(o)) { /* arşivden alındı: ana ekranın son sayfasına geçilir */
            if (duzen.var(o.k)) duzen.kaldir(o.k);
            if (klasor != null) klasorKapat();
            kitaplik.listeAc(false);
            sayfalar.git(Math.max(0, duzen.sayfa() - 1), 0);
        }
        surukle.basla(v, o, x, y);
        sayfalar.yerlestir(true);
        dock.yerlestir(true);
    }
    private float dokX, dokY;

    /* ================= hareketler ================= */
    private final class Kok extends FrameLayout {
        private final int esik = ViewConfiguration.get(Ev.this).getScaledTouchSlop();
        private float ix, iy, bas, yol;
        private Panel p;
        private boolean eve;
        private VelocityTracker hiz;
        Kok() { super(Ev.this); setMotionEventSplittingEnabled(false); }
        void iptal() { long t = SystemClock.uptimeMillis(); MotionEvent c = MotionEvent.obtain(t, t, MotionEvent.ACTION_CANCEL, dokX, dokY, 0); super.dispatchTouchEvent(c); c.recycle(); }
        @Override public boolean dispatchTouchEvent(MotionEvent e) {
            dokX = e.getX();
            dokY = e.getY();
            if (surukle.etkin()) return surukle.olay(e);
            int a = e.getActionMasked();
            if (a == MotionEvent.ACTION_DOWN) {
                ix = dokX; iy = dokY; tutulan = null;
                if (iy < ustPay + Ui.dp(12) || kendiCizgi && iy > getHeight() - Ui.dp(40)) cubuk.tut(kendiCizgi);
            }
            else if (tutulan != null && a == MotionEvent.ACTION_MOVE && Math.hypot(dokX - ix, dokY - iy) > esik * 1.6f) { /* menü açıkken parmak oynadı: sürükleme başlar */
                View v = tutulan;
                tutulan = null;
                if (menu != null) { menu.kapat(null); menu = null; }
                surukleBasla(v, tutulanY, dokX, dokY);
                return true;
            } else if (a == MotionEvent.ACTION_UP || a == MotionEvent.ACTION_CANCEL) { tutulan = null; if (cubuk.istenen) postDelayed(cubuk::birak, 60); }
            return super.dispatchTouchEvent(e);
        }
        @Override public boolean onInterceptTouchEvent(MotionEvent e) {
            if (e.getActionMasked() == MotionEvent.ACTION_DOWN) { p = null; eve = false; return false; }
            if (e.getActionMasked() != MotionEvent.ACTION_MOVE) return false;
            float dx = e.getX() - ix, dy = e.getY() - iy;
            Panel a = acikPanel();
            if (a == null && !katVar() && kendiCizgi && sahne.tam() && !sahne.sahteMi() && iy > getHeight() - Ui.dp(34) && -dy > esik * 0.5f && -dy > Math.abs(dx) * 0.5f) { /* alttaki çizgiden yukarı: eve dönüş */
                eve = true;
                hiz = VelocityTracker.obtain();
                sahne.tut(ix, iy);
                return true;
            }
            if (Math.abs(dy) < esik * (a != null ? 0.75f : 0.9f) || Math.abs(dy) < Math.abs(dx) * 1.15f) return false;
            if (a != null) {
                if (dy > 0 || !a.kapanabilir()) return false;
                p = a;
                bas = 1;
            } else {
                if (dy < 0 || katVar()) return false;
                boolean ust = iy < ustPay + Ui.dp(4);
                if (ust) p = ix < getWidth() / 2f ? bildirim : denetim;
                else if (!sahne.acik() && klasor == null && !duzende && sayfalar.ikonda()) p = spot;
                else return false;
                bas = 0;
            }
            yol = p == bildirim ? getHeight() : getHeight() * 0.32f;
            if (p == bildirim && bas == 0) bas = iy / getHeight() - 0;
            p.dur();
            iy = e.getY();
            hiz = VelocityTracker.obtain();
            return true;
        }
        @Override public boolean onTouchEvent(MotionEvent e) {
            if (eve) {
                hiz.addMovement(e);
                if (e.getActionMasked() == MotionEvent.ACTION_MOVE) sahne.surukle(e.getX(), e.getY());
                else if (e.getActionMasked() == MotionEvent.ACTION_UP || e.getActionMasked() == MotionEvent.ACTION_CANCEL) { hiz.computeCurrentVelocity(1000); sahne.birak(e.getX(), e.getY(), hiz.getXVelocity(), hiz.getYVelocity()); hiz.recycle(); eve = false; }
                return true;
            }
            if (p == null) return true;
            hiz.addMovement(e);
            float t = bas + (e.getY() - iy) / yol;
            t = t < 0 ? 0 : t > 1 ? 1 + Sayfali.lastik(t - 1) * 0.16f : t;
            if (e.getActionMasked() == MotionEvent.ACTION_MOVE) p.parmak(Math.max(0.001f, t));
            else if (e.getActionMasked() == MotionEvent.ACTION_UP || e.getActionMasked() == MotionEvent.ACTION_CANCEL) {
                hiz.computeCurrentVelocity(1000);
                float v = hiz.getYVelocity();
                p.git(Math.abs(v) > Ui.dp(280) ? (v > 0 ? 1 : 0) : t > 0.45f ? 1 : 0, v / yol);
                hiz.recycle();
                p = null;
            }
            return true;
        }
    }
    /** Dock'un üstündeki hap: dururken "Ara", sayfa kayarken sayfa noktaları */
    private final class Hap extends View {
        private final Paint q = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Simge buyutec = new Simge("search", 12, -1);
        private float x, nokta;
        private int n = 1;
        private final Yay g = new Yay(0.35f, 1, 0, v -> { nokta = v; invalidate(); });
        private final Runnable don = () -> g.git(0, null);
        Hap() { super(Ev.this); setBackground(new Duvar.Cam(this, 15, 0x33FFFFFF)); setContentDescription(Dil.c("Ara")); setAccessibilityDelegate(new Ui.DugmeErisim()); }
        void konum(float k, int s) {
            boolean oynuyor = Math.abs(k - Math.round(k)) > 0.004f;
            x = k;
            n = s;
            if (oynuyor && g.hedef != 1) g.git(1, null);
            el.removeCallbacks(don);
            if (!duzende) el.postDelayed(don, oynuyor ? 1400 : 900);
            invalidate();
        }
        @Override protected void onDraw(Canvas c) {
            float w = getWidth(), h = getHeight();
            if (nokta < 0.99f) {
                int a = (int) (255 * (1 - Math.min(1, nokta * 1.6f)));
                if (a > 0) {
                    q.setTypeface(Ui.M);
                    q.setTextSize(Ui.dpf(13));
                    q.setColor(-1);
                    q.setAlpha(a);
                    String s = Dil.c("Ara");
                    float tw = q.measureText(s), sol = (w - tw - Ui.dpf(16)) / 2;
                    Simge m = buyutec;
                    m.setAlpha(a);
                    m.setBounds((int) sol, (int) (h / 2 - Ui.dpf(6)), (int) (sol + Ui.dpf(12)), (int) (h / 2 + Ui.dpf(6)));
                    m.draw(c);
                    c.drawText(s, sol + Ui.dpf(16), h / 2 + Ui.dpf(4.7f), q);
                }
            }
            if (nokta > 0.02f) {
                float ara = Math.min(Ui.dpf(14), (w - Ui.dpf(20)) / Math.max(1, n)), b = (w - (n - 1) * ara) / 2;
                for (int i = 0; i < n; i++) { float u = Ui.sinir(1 - Math.abs(x - i), 0, 1); q.setColor(-1); q.setAlpha((int) (Ui.ara(90, 255, u) * Math.min(1, nokta))); c.drawCircle(b + i * ara, h / 2, Ui.dpf(3.6f), q); }
            }
        }
    }

    /* ================= varsayılan ana ekran ================= */
    static Intent anaYap(Context c) {
        if (Build.VERSION.SDK_INT >= 29) { RoleManager m = c.getSystemService(RoleManager.class); if (m != null && m.isRoleAvailable(RoleManager.ROLE_HOME) && !m.isRoleHeld(RoleManager.ROLE_HOME)) return m.createRequestRoleIntent(RoleManager.ROLE_HOME); }
        return new Intent(Settings.ACTION_HOME_SETTINGS);
    }
    static boolean anaMi(Context c) { ResolveInfo r = c.getPackageManager().resolveActivity(new Intent(Intent.ACTION_MAIN).addCategory(Intent.CATEGORY_HOME), PackageManager.MATCH_DEFAULT_ONLY); return r != null && r.activityInfo.packageName.equals(c.getPackageName()); }
}
