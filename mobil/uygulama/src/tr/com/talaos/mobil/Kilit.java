package tr.com.talaos.mobil;

import android.app.KeyguardManager;
import android.content.*;
import android.content.pm.PackageManager;
import android.graphics.Rect;
import android.hardware.camera2.*;
import android.os.*;
import android.view.*;
import android.widget.*;
import java.util.*;

/** Kilitli ekran. Android'in kilidinin önünde durur; güvenlik Android'dedir: yukarı kaydırınca PIN ya da parmak izi istenir. */
public final class Kilit extends Taban {
    /** ana ekran görünürken ikonlar yerine otursun */
    static boolean acildi;
    private FrameLayout kok, ust;
    private LinearLayout ic, alt;
    private LinearLayout liste;
    private TextView saat, tarih, ipucu;
    private SiviCam.CamSaat camSaat;
    private ImageView duvar;
    private View cizgi;
    private Durum durum;
    private float iy, ilk;
    private VelocityTracker hiz;
    private boolean yanik, cikiyor, isteniyor, kilitliydi;
    private final Yay yay = new Yay(0.36f, 0.86f, 0, this::konum);
    private final BroadcastReceiver al = new BroadcastReceiver() {
        @Override public void onReceive(Context c, Intent i) {
            String a = String.valueOf(i.getAction());
            if (a.equals(Intent.ACTION_USER_PRESENT)) { if (kilitliydi) cik(); } /* ekran kilidi olmayan telefonda ekran açılınca da gelir */
            else if (a.equals(Intent.ACTION_SCREEN_ON)) { kilitliydi |= getSystemService(KeyguardManager.class).isKeyguardLocked(); bastir(); }
            else if (a.equals(Intent.ACTION_BATTERY_CHANGED)) durum.pil(i);
            else if (a.equals(Intent.ACTION_POWER_CONNECTED)) { Intent p = registerReceiver(null, new IntentFilter(Intent.ACTION_BATTERY_CHANGED)); tarih.setText(Dil.f("%%%d Şarj Oldu", p == null ? 0 : p.getIntExtra(BatteryManager.EXTRA_LEVEL, 0))); kok.postDelayed(Kilit.this::yenile, 3200); }
            else yenile();
        }
    };
    @Override protected void onCreate(Bundle b) {
        super.onCreate(b);
        setRequestedOrientation(getResources().getConfiguration().smallestScreenWidthDp < 600 ? android.content.pm.ActivityInfo.SCREEN_ORIENTATION_PORTRAIT : android.content.pm.ActivityInfo.SCREEN_ORIENTATION_UNSPECIFIED);
        if (Build.VERSION.SDK_INT >= 27) setShowWhenLocked(true); else getWindow().addFlags(WindowManager.LayoutParams.FLAG_SHOW_WHEN_LOCKED);
        Window w = getWindow();
        w.setStatusBarColor(0);
        w.setNavigationBarColor(0);
        if (Build.VERSION.SDK_INT >= 29) { w.setNavigationBarContrastEnforced(false); w.setStatusBarContrastEnforced(false); }
        if (Build.VERSION.SDK_INT >= 30) w.setDecorFitsSystemWindows(false);
        if (Build.VERSION.SDK_INT >= 28) { WindowManager.LayoutParams p = w.getAttributes(); p.layoutInDisplayCutoutMode = Build.VERSION.SDK_INT >= 30 ? WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_ALWAYS : WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES; w.setAttributes(p); }
        cubuk = new Cubuk(w);
        kok = new FrameLayout(this) { @Override public boolean onTouchEvent(MotionEvent e) { return hareket(e); } };
        kok.setBackgroundColor(0xFF10131C);
        ImageView d = new ImageView(this);
        duvar = d;
        d.setScaleType(ImageView.ScaleType.FIT_XY);
        kok.addView(d, new FrameLayout.LayoutParams(-1, -1));
        kok.addOnLayoutChangeListener((v, l, t, r, a, ol, ot, or, ob) -> { if (r - l != or - ol || a - t != ob - ot) Duvar.hazirla(r - l, a - t, () -> { d.setImageBitmap(Duvar.resim); SiviCam.tazele(kok); }); });
        ic = Ui.dikey(this);
        ic.setGravity(Gravity.CENTER_HORIZONTAL);
        tarih = Ui.ortala(Ui.yazi(this, "", 21, Ui.S, 0xF2FFFFFF));
        saat = Ui.ortala(Ui.yazi(this, "", 96, Ui.S, 0xF7FFFFFF));
        saat.setMaxLines(1);
        ic.addView(tarih, Ui.lp(-1, -2, 0, 14, 0, 0));
        ic.addView(saat, Ui.lp(-1, -2, 0, -10, 0, 0));
        camSaat = new SiviCam.CamSaat(this, d, 96);
        ic.addView(camSaat, Ui.lp(-1, -2, 0, -10, 0, 0));
        ic.addView(new View(this), Ui.lp(1, 0, 1));
        liste = Ui.dikey(this);
        ic.addView(liste, Ui.lp(-1, -2, 12, 0, 12, 128));
        kok.addView(ic, new FrameLayout.LayoutParams(-1, -1));
        alt = Ui.yatay(this);
        alt.addView(yuvar("fener", "El Feneri", this::fener), Ui.lp(50, 50));
        alt.addView(new View(this), Ui.lp(0, 1, 1));
        alt.addView(yuvar("camera", "Kamera", () -> ac(new Intent(android.provider.MediaStore.INTENT_ACTION_STILL_IMAGE_CAMERA_SECURE))), Ui.lp(50, 50));
        kok.addView(alt, Ui.fp(-1, 50, Gravity.BOTTOM, 46, 0, 46, 50));
        ipucu = Ui.ortala(Ui.yazi(this, Dil.c("Açmak için yukarı kaydırın"), 15, Ui.M, 0xD9FFFFFF));
        kok.addView(ipucu, Ui.fp(-1, -2, Gravity.BOTTOM, 100, 0, 100, 28));
        cizgi = new View(this);
        cizgi.setBackground(Ui.kutu(-1, 3));
        kok.addView(cizgi, Ui.fp(139, 5, Gravity.BOTTOM | Gravity.CENTER_HORIZONTAL, 0, 0, 0, 8));
        ust = new FrameLayout(this);
        kok.addView(ust, new FrameLayout.LayoutParams(-1, -1));
        durum = new Durum(this, true);
        kok.addView(durum, new FrameLayout.LayoutParams(-1, Ui.dp(70)));
        kok.setOnApplyWindowInsetsListener((v, i) -> {
            int u = i.getSystemWindowInsetTop();
            if (Build.VERSION.SDK_INT >= 30) u = i.getInsetsIgnoringVisibility(WindowInsets.Type.statusBars() | WindowInsets.Type.displayCutout()).top;
            Rect k = Build.VERSION.SDK_INT >= 29 && i.getDisplayCutout() != null ? i.getDisplayCutout().getBoundingRectTop() : new Rect();
            durum.kesik(k, u, kok.getWidth() > 0 ? kok.getWidth() : getResources().getDisplayMetrics().widthPixels);
            ustPay = durum.alt(u);
            ic.setPadding(0, ustPay + Ui.dp(10), 0, 0);
            return i;
        });
        kok.setContentDescription(Dil.c("Kilidi açmak için yukarı kaydırın"));
        setContentView(kok);
        tamEkran();
        IntentFilter f = new IntentFilter(Intent.ACTION_USER_PRESENT);
        for (String s : new String[]{Intent.ACTION_SCREEN_ON, Intent.ACTION_TIME_TICK, Intent.ACTION_BATTERY_CHANGED, Intent.ACTION_POWER_CONNECTED}) f.addAction(s);
        registerReceiver(al, f);
        yenile();
    }
    private void tamEkran() {
        if (Build.VERSION.SDK_INT >= 30) {
            WindowInsetsController c = getWindow().getInsetsController();
            if (c == null) return;
            c.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
            c.hide(WindowInsets.Type.systemBars());
        } else getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_LAYOUT_STABLE | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY);
    }
    @Override public void onWindowFocusChanged(boolean v) { super.onWindowFocusChanged(v); if (v) { tamEkran(); bastir(); } }
    /** ekran açılınca Android gezinme çubuğunu birkaç saniye gösterir; burada görünmez tutulur */
    private void bastir() { cubuk.tut(true); kok.removeCallbacks(birak); kok.postDelayed(birak, 900); }
    private Cubuk cubuk;
    private final Runnable birak = () -> cubuk.birak();
    @Override protected void onDestroy() { super.onDestroy(); unregisterReceiver(al); }
    @Override protected void onNewIntent(Intent i) { super.onNewIntent(i); cikiyor = isteniyor = kilitliydi = false; yay.kur(0); yenile(); }
    @Override protected void onResume() {
        super.onResume();
        tamEkran();
        kilitliydi |= getSystemService(KeyguardManager.class).isKeyguardLocked();
        if (isteniyor) { isteniyor = false; if (!getSystemService(KeyguardManager.class).isKeyguardLocked()) { cik(); return; } }
        if (!cikiyor) yay.kur(0);
        durum.kilitAcik = false;
        durum.oku();
        yenile();
    }
    private void yenile() {
        Calendar c = Calendar.getInstance();
        saat.setText(Tarih.saatYalin(c));
        SiviCam.oku();
        boolean cs = Ayar.acik("kilit_cam_saat", false), cam = Ayar.acik("kilit_cam", false);
        camSaat.yaz(Tarih.saatYalin(c));
        camSaat.setVisibility(cs ? View.VISIBLE : View.GONE);
        saat.setVisibility(cs ? View.GONE : View.VISIBLE);
        for (int i = yanik ? 2 : 0; i < 3; i += 2) { View v = alt.getChildAt(i); v.setBackground(cam ? new SiviCam.Yuz(v, duvar, 25) : Ui.kutu(0x59101014, 30)); }
        tarih.setText(Tarih.uzun(c));
        durum.invalidate();
        /* bildirimlerin içeriği kilitliyken gösterilmez (iOS'un varsayılanı): yalnızca hangi uygulamadan geldiği */
        liste.removeAllViews();
        int n = 0;
        for (String k : new ArrayList<>(Bildirimler.paketler)) {
            if (n++ == 4) break;
            PackageManager m = getPackageManager();
            LinearLayout o = Ui.yatay(this);
            o.setBackground(cam ? new SiviCam.Yuz(o, duvar, 23) : new Kose.Zemin(Ui.koyu ? 0xB82A2A2D : 0xC7F4F4F7, 23));
            Ui.ic(o, 12, 12, 14, 12);
            ImageView i = new ImageView(this);
            CharSequence ad;
            try { i.setImageDrawable(m.getApplicationIcon(k)); ad = m.getApplicationLabel(m.getApplicationInfo(k, 0)); } catch (PackageManager.NameNotFoundException e) { continue; }
            for (Uygulamalar.U u : Uygulamalar.liste) if (k.equals(u.paket)) { Ikonlar.iste(this, u, r -> i.setImageBitmap(r.kesik)); break; }
            o.addView(i, Ui.lp(38, 38, 0, 0, 11, 0));
            LinearLayout t = Ui.dikey(this);
            t.addView(Ui.tek(Ui.yazi(this, ad, 15, Ui.S, Ui.koyu || cam ? -1 : 0xFF000000)));
            int a = Math.max(1, Bildirimler.say(k));
            t.addView(Ui.yazi(this, a == 1 ? Dil.c("Bildirim") : Dil.f("%d Bildirim", a), 15, Ui.R, Ui.koyu || cam ? 0xCCFFFFFF : 0xCC000000), Ui.lp(-2, -2, 0, 2, 0, 0));
            o.addView(t, Ui.lp(0, -2, 1));
            liste.addView(o, 0, Ui.lp(-1, -2, 0, 8, 0, 0));
        }
        String m = Ayar.metin("lockmsg", "");
        ipucu.setText(m.isEmpty() ? Dil.c("Açmak için yukarı kaydırın") : m);
    }
    private View yuvar(String simge, String ad, Runnable r) {
        ImageView i = Ui.simge(this, simge, 25, -1);
        i.setBackground(Ui.kutu(0x59101014, 30));
        i.setContentDescription(Dil.c(ad));
        i.setAccessibilityDelegate(new Ui.DugmeErisim());
        i.setOnTouchListener((v, e) -> { int a = e.getActionMasked(); if (a == MotionEvent.ACTION_DOWN) v.animate().scaleX(1.18f).scaleY(1.18f).setDuration(Ui.sure(180)); else if (a == MotionEvent.ACTION_UP || a == MotionEvent.ACTION_CANCEL) v.animate().scaleX(1).scaleY(1).setDuration(Ui.sure(260)); return false; });
        i.setOnClickListener(v -> { v.performHapticFeedback(HapticFeedbackConstants.LONG_PRESS); r.run(); });
        return i;
    }
    private void fener() {
        CameraManager m = getSystemService(CameraManager.class);
        try { for (String n : m.getCameraIdList()) if (Boolean.TRUE.equals(m.getCameraCharacteristics(n).get(CameraCharacteristics.FLASH_INFO_AVAILABLE))) { m.setTorchMode(n, yanik = !yanik); ImageView v = (ImageView) alt.getChildAt(0); v.setImageDrawable(new Simge("fener", 25, yanik ? 0xFF000000 : -1)); v.setBackground(Ui.kutu(yanik ? 0xF7FFFFFF : 0x59101014, 30)); return; } }
        catch (CameraAccessException | RuntimeException e) { Ui.kisa(this, "El feneri şu anda kullanılamıyor."); }
    }
    /** x: 0 yerinde, 1 ekranın üstüne çıkmış */
    private void konum(float x) {
        float h = Math.max(1, kok.getHeight());
        if (cikiyor) { kok.setTranslationY(-x * h); return; }
        kok.setTranslationY(0);
        ic.setTranslationY(-x * h * 0.9f);
        alt.setTranslationY(-x * h * 0.9f);
        ipucu.setTranslationY(-x * h * 0.9f);
        float a = Ui.sinir(1 - x * 2.2f, 0, 1);
        for (View v : new View[]{ic, alt, ipucu}) v.setAlpha(a);
        SiviCam.tazele(ic);
        SiviCam.tazele(alt);
    }
    private boolean hareket(MotionEvent e) {
        if (cikiyor) return true;
        if (hiz == null) hiz = VelocityTracker.obtain();
        hiz.addMovement(e);
        float h = Math.max(1, kok.getHeight());
        switch (e.getActionMasked()) {
            case MotionEvent.ACTION_DOWN: yay.dur(); iy = e.getY(); ilk = yay.x; break;
            case MotionEvent.ACTION_MOVE: yay.x = Math.max(0, ilk + (iy - e.getY()) / h); konum(yay.x); break;
            case MotionEvent.ACTION_UP: case MotionEvent.ACTION_CANCEL:
                hiz.computeCurrentVelocity(1000);
                float v = -hiz.getYVelocity() / h;
                hiz.recycle();
                hiz = null;
                if (yay.x > 0.2f || v > 0.9f) iste(); else yay.git(0, v, null);
                break;
            default: break;
        }
        return true;
    }
    private void iste() {
        KeyguardManager k = getSystemService(KeyguardManager.class);
        if (!k.isKeyguardLocked()) { cik(); return; }
        isteniyor = true;
        k.requestDismissKeyguard(this, new KeyguardManager.KeyguardDismissCallback() {
            @Override public void onDismissSucceeded() { cik(); }
            @Override public void onDismissCancelled() { isteniyor = false; yay.git(0, null); }
            @Override public void onDismissError() { cik(); }
        });
    }
    /** örtü yukarı kayar, altından ana ekran (ya da kilitlenmeden önceki uygulama) çıkar */
    private void cik() {
        if (cikiyor || isFinishing()) return;
        cikiyor = acildi = true;
        isteniyor = false;
        durum.kilitAcik = true;
        durum.invalidate();
        boolean saydam = Build.VERSION.SDK_INT >= 30 && setTranslucent(true);
        if (!saydam) { bitir(); return; }
        getWindow().setBackgroundDrawable(new android.graphics.drawable.ColorDrawable(0));
        float b = yay.x;
        yay.kur(0);
        for (View v : new View[]{ic, alt, ipucu}) { v.setTranslationY(-Math.min(1, b) * kok.getHeight() * 0.9f); v.setAlpha(Ui.sinir(1 - b * 2.2f, 0, 1)); }
        kok.postDelayed(() -> yay.git(1.02f, 2.2f, this::bitir), 90);
    }
    private void bitir() { if (isFinishing()) return; finish(); overridePendingTransition(0, 0); }
    @Override FrameLayout ustKat() { return ust; }
    @Override View arkaKat() { return ic; }
    @Override void tala(String yol, Intent ek) { }
    @Override void cubuklar(boolean k) { }
    @Override void gorunumDegisti() { yenile(); }
    @Override public void onBackPressed() { }
}
