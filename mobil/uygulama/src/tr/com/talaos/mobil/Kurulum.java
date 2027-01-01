package tr.com.talaos.mobil;

import android.content.Intent;
import android.graphics.*;
import android.os.*;
import android.view.*;
import android.widget.*;
import java.util.*;

/** İlk açılış: "Merhaba", dil, görünüm, ana ekran izni, hareketler */
public final class Kurulum extends Taban {
    private FrameLayout kok, ust, govde;
    private int adim, dil, koyu;
    private final Handler el = new Handler(Looper.getMainLooper());
    private static final String[] MERHABA = {"Merhaba", "Hello", "Hallo", "Bonjour", "Hola", "Ciao", "Olá", "Hoi", "Cześć", "Привет", "Привіт", "Γεια σας", "مرحبا", "سلام", "नमस्ते", "你好", "こんにちは", "안녕하세요", "Halo", "Xin chào", "Salam"};
    @Override protected void onCreate(Bundle b) {
        super.onCreate(b);
        dil = Ayar.sayi("dil", Dil.telefonun());
        koyu = Ayar.sayi("dark", 0);
        if (b != null) { adim = b.getInt("adim"); koyu = b.getInt("koyu"); dil = b.getInt("dil"); }
        getWindow().setStatusBarColor(0);
        getWindow().setNavigationBarColor(0);
        if (Build.VERSION.SDK_INT >= 29) getWindow().setNavigationBarContrastEnforced(false);
        kok = new FrameLayout(this);
        govde = new FrameLayout(this);
        ust = new FrameLayout(this);
        kok.addView(govde, new FrameLayout.LayoutParams(-1, -1));
        kok.addView(ust, new FrameLayout.LayoutParams(-1, -1));
        kok.setOnApplyWindowInsetsListener((v, i) -> {
            if (Build.VERSION.SDK_INT >= 30) { android.graphics.Insets s = i.getInsets(WindowInsets.Type.systemBars() | WindowInsets.Type.displayCutout()); ustPay = s.top; altPay = s.bottom; } else { ustPay = i.getSystemWindowInsetTop(); altPay = i.getSystemWindowInsetBottom(); }
            govde.setPadding(0, ustPay, 0, altPay);
            return i;
        });
        setContentView(kok);
        ciz(0);
    }
    @Override protected void onSaveInstanceState(Bundle b) { super.onSaveInstanceState(b); b.putInt("adim", adim); b.putInt("koyu", koyu); b.putInt("dil", dil); }
    private void yaz() {
        Ayar.yaz("dil", dil, "dark", koyu == 1 ? 1 : 0, "autodark", koyu == 2 ? 1 : 0, "tz", Math.round(TimeZone.getDefault().getOffset(System.currentTimeMillis()) / 3600000f), "h24", android.text.format.DateFormat.is24HourFormat(this) ? 1 : 0, "kayit", 0);
        Tala.yenile(this);
    }
    private void git(int n) { int y = n > adim ? 1 : -1; adim = n; yaz(); ciz(y); }
    /** her adım iOS'taki gibi yandan kayarak gelir */
    private void ciz(int yon) {
        el.removeCallbacksAndMessages(null);
        kok.setBackgroundColor(Ui.bg);
        cubuklar(!Ui.koyu);
        kok.setLayoutDirection(Dil.sagdan() ? View.LAYOUT_DIRECTION_RTL : View.LAYOUT_DIRECTION_LTR);
        View eski = govde.getChildAt(govde.getChildCount() - 1), yeni = adim == 0 ? merhaba() : adim == 1 ? diller() : adim == 2 ? gorunum() : adim == 3 ? ana() : son();
        govde.addView(yeni, new FrameLayout.LayoutParams(-1, -1));
        if (eski == null || yon == 0) { govde.removeView(eski); return; }
        int w = kok.getWidth() * (Dil.sagdan() ? -yon : yon);
        yeni.setTranslationX(w);
        new Yay(0.45f, 1, 0, t -> { yeni.setTranslationX((1 - t) * w); eski.setTranslationX(-t * w * 0.3f); eski.setAlpha(1 - t); }).git(1, () -> govde.removeView(eski));
    }
    private View merhaba() {
        FrameLayout f = new FrameLayout(this);
        TextView t = Ui.ortala(Ui.yazi(this, MERHABA[dil], 74, Typeface.create("cursive", Typeface.NORMAL), Ui.yazi));
        t.setMaxLines(1);
        t.setAutoSizeTextTypeUniformWithConfiguration(28, 74, 2, android.util.TypedValue.COMPLEX_UNIT_SP);
        f.addView(t, Ui.fp(-1, 130, Gravity.CENTER, 20, 0, 20, 60));
        int[] n = {dil};
        Runnable[] r = new Runnable[1];
        r[0] = () -> t.animate().alpha(0).setDuration(500).withEndAction(() -> { n[0] = (n[0] + 1) % MERHABA.length; t.setText(MERHABA[n[0]]); t.animate().alpha(1).setDuration(700); el.postDelayed(r[0], 2400); });
        el.postDelayed(r[0], 2600);
        TextView a = Ui.ortala(Ui.yazi(this, Dil.c("Başlamak için dokunun"), 17, Ui.S, Ui.yazi2));
        f.addView(a, Ui.fp(-1, -2, Gravity.BOTTOM, 20, 0, 20, 34));
        f.setOnClickListener(v -> git(1));
        return f;
    }
    private LinearLayout sayfa(String simge, String baslik, String metin, View ic, String dugme, Runnable r, String ikinci, Runnable r2) {
        LinearLayout l = Ui.dikey(this);
        FrameLayout b = new FrameLayout(this);
        LinearLayout g = Ui.yatay(this);
        g.addView(Ui.simge(this, Dil.sagdan() ? "right" : "left", 23, Ui.mavi), Ui.lp(24, 44));
        g.addView(Ui.yazi(this, Dil.c("Geri"), 17, Ui.R, Ui.mavi));
        g.setOnClickListener(v -> onBackPressed());
        b.addView(Ui.solan(g), Ui.fp(-2, 44, Gravity.START, 8, 0, 0, 0));
        l.addView(b);
        LinearLayout k = Ui.dikey(this);
        k.setGravity(Gravity.CENTER_HORIZONTAL);
        if (simge != null) k.addView(Ui.simge(this, simge, 54, Ui.mavi), Ui.lp(70, 70, 0, 4, 0, 10));
        k.addView(Ui.ortala(Ui.yazi(this, Dil.c(baslik), 31, Ui.B, Ui.yazi)), Ui.lp(-1, -2, 26, 0, 26, 8));
        if (metin != null) { TextView t = Ui.ortala(Ui.yazi(this, Dil.c(metin), 17, Ui.R, Ui.yazi)); t.setLineSpacing(0, 1.08f); k.addView(t, Ui.lp(-1, -2, 30, 0, 30, 16)); }
        k.addView(ic, Ui.lp(-1, -2, 20, 8, 20, 16));
        ScrollView s = new ScrollView(this);
        s.setVerticalScrollBarEnabled(false);
        s.addView(k);
        l.addView(s, Ui.lp(-1, 0, 1));
        if (dugme != null) l.addView(Ui.dugme(this, dugme, true, r), Ui.lp(-1, 50, 24, 8, 24, ikinci == null ? 24 : 4));
        if (ikinci != null) { TextView t = Ui.yaziDugme(this, ikinci, true, r2); l.addView(t, Ui.lp(-1, 50, 24, 0, 24, 10)); }
        return l;
    }
    private View diller() {
        View[] v = new View[Dil.KOD.length];
        for (int i = 0; i < v.length; i++) { int n = i; v[i] = Ui.satir(this, null, 0, Dil.AD[i], null, n == dil ? Ui.simge(this, "check", 18, Ui.mavi) : Ui.ok(this), null); v[i].setBackground(Ui.satirZemin(0)); v[i].setOnClickListener(x -> { dil = n; git(2); }); }
        LinearLayout g = Ui.grup(this, v);
        g.setBackground(Ui.kutu(Ui.koyu ? Ui.kart : Ui.kart2, 10));
        return sayfa("globe", "Dil", null, g, null, null, null, null);
    }
    private View gorunum() {
        LinearLayout y = Ui.yatay(this);
        String[] ad = {"Açık", "Koyu", "Otomatik"};
        for (int i = 0; i < 3; i++) {
            int n = i;
            LinearLayout o = Ui.dikey(this);
            o.setGravity(Gravity.CENTER_HORIZONTAL);
            ImageView r = new ImageView(this);
            r.setImageBitmap(onizleme(i));
            o.addView(r, Ui.lp(84, 172));
            o.addView(Ui.ortala(Ui.yazi(this, Dil.c(ad[i]), 16, Ui.M, Ui.yazi)), Ui.lp(-1, -2, 0, 12, 0, 10));
            ImageView s = Ui.simge(this, koyu == i ? "checkfill" : "circle", 23, koyu == i ? Ui.mavi : Ui.gri3);
            o.addView(s, Ui.lp(26, 26));
            o.setContentDescription(Dil.c(ad[i]));
            o.setSelected(koyu == i);
            o.setOnClickListener(v -> { koyu = n; yaz(); ciz(0); });
            y.addView(o, Ui.lp(0, -2, 1));
        }
        return sayfa(null, "Görünüm", "Ekranın nasıl görüneceğini seçin. Bunu sonra Ayarlar’dan değiştirebilirsiniz.", y, "Sürdür", () -> git(3), null, null);
    }
    private Bitmap onizleme(int i) {
        int w = Ui.dp(84), h = Ui.dp(172);
        Bitmap a = Duvar.uret(7, w, h, false), k = Duvar.uret(7, w, h, true), r = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888);
        Canvas c = new Canvas(r);
        Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
        c.clipPath(Kose.yol(new Path(), 0, 0, w, h, Ui.dpf(16)));
        c.drawBitmap(i == 1 ? k : a, 0, 0, p);
        if (i == 2) { c.save(); c.clipRect(w / 2, 0, w, h); c.drawBitmap(k, 0, 0, p); c.restore(); }
        p.setTextAlign(Paint.Align.CENTER); p.setTypeface(Ui.S); p.setColor(-1); p.setTextSize(Ui.dpf(25));
        c.drawText("9:41", w / 2f, Ui.dpf(44), p);
        for (int n = 0; n < 2; n++) { p.setColor(i == 1 || i == 2 && n == 1 ? 0xCC2A2A2D : 0xCCF4F4F7); c.drawRoundRect(Ui.dpf(7), h - Ui.dpf(58) + n * Ui.dpf(22), w - Ui.dpf(7), h - Ui.dpf(40) + n * Ui.dpf(22), Ui.dpf(6), Ui.dpf(6), p); }
        return r;
    }
    private View ana() {
        LinearLayout k = Ui.dikey(this);
        String[][] x = {{"apps", "Ana ekranınız değişir", "Android sonraki pencerede ana ekran uygulamasını sorar; TALA-OS’u seçin."}, {"shield", "Hiçbir şey silinmez", "Uygulamalarınız ve dosyalarınız yerinde kalır."}, {"undo", "Geri dönebilirsiniz", "Ayarlar’dan istediğiniz zaman eski ana ekranınıza dönebilirsiniz."}};
        for (String[] s : x) k.addView(ozellik(s));
        boolean t = Ev.anaMi(this);
        return sayfa("home", "Ana Ekranınız Olsun", null, k, t ? "Sürdür" : "Ana Ekran Yap", () -> { if (t) { git(4); return; } iste(Ev.anaYap(this), (kod, i) -> { if (Ev.anaMi(this)) git(4); else ciz(0); }); }, t ? null : "Şimdi Değil", () -> git(4));
    }
    private View ozellik(String[] s) {
        LinearLayout o = Ui.yatay(this);
        o.addView(Ui.simge(this, s[0], 31, Ui.mavi), Ui.lp(42, 42, 6, 0, 16, 0));
        LinearLayout t = Ui.dikey(this);
        t.addView(Ui.yazi(this, Dil.c(s[1]), 16, Ui.S, Ui.yazi));
        t.addView(Ui.yazi(this, Dil.c(s[2]), 16, Ui.R, Ui.yazi2), Ui.lp(-2, -2, 0, 3, 0, 0));
        o.addView(t, Ui.lp(0, -2, 1));
        Ui.ic(o, 0, 11, 0, 11);
        return o;
    }
    private View son() {
        LinearLayout k = Ui.dikey(this);
        String[][] x = {{"down", "Ekranın ortasından aşağı kaydırın", "Arama açılır."}, {"bell", "Sol üstten aşağı kaydırın", "Bildirim Merkezi açılır."}, {"gear", "Sağ üstten aşağı kaydırın", "Denetim Merkezi açılır."}, {"home", "Alttaki çizgiden yukarı kaydırın", "Uygulama ikonuna geri döner."}, {"apps", "Ana ekranda boş yere uzun basın", "İkonları ve araç takımlarını düzenlersiniz."}};
        for (String[] s : x) k.addView(ozellik(s));
        return sayfa(null, "TALA-OS’a Hoş Geldiniz", null, k, "Başlayın", this::bitir, null, null);
    }
    private void bitir() { yaz(); Ayar.yaz("kurulum", 1); startActivity(new Intent(this, Ev.class).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)); finish(); }
    @Override FrameLayout ustKat() { return ust; }
    @Override View arkaKat() { return govde; }
    @Override void tala(String yol, Intent ek) { }
    @Override void cubuklar(boolean koyu) { getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_LAYOUT_STABLE | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION | (koyu ? View.SYSTEM_UI_FLAG_LIGHT_STATUS_BAR | View.SYSTEM_UI_FLAG_LIGHT_NAVIGATION_BAR : 0)); }
    @Override void gorunumDegisti() { ciz(0); }
    @Override public void onBackPressed() { if (katGeri()) return; if (adim > 0) git(adim - 1); else if (!Ev.anaMi(this)) finishAffinity(); }
}
