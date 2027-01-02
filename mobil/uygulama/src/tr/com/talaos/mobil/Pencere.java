package tr.com.talaos.mobil;

import android.content.Intent;
import android.view.*;
import android.widget.FrameLayout;
import java.util.ArrayList;

/** Bir uygulamanın penceresi: ekran yığını, iOS itme geçişi ve sol kenardan sürükleyerek geri dönme */
final class Pencere {
    final Taban a;
    final String kimlik;
    final FrameLayout kok;
    private final ArrayList<Ekran> yigin = new ArrayList<>();
    private String gorunum = "";
    boolean onde;

    Pencere(Taban a, String kimlik) {
        this.a = a;
        this.kimlik = kimlik;
        kok = new Kok();
        kok.setBackgroundColor(Ui.sayfa);
    }
    static String imza() { return Ui.koyu + "|" + Dil.no + "|" + Ayar.sayi("contrast", 0) + Ayar.sayi("h24", 1) + Ayar.sayi("weekstart", 0); }
    /** uygulamanın vurgu rengi */
    static int renk(String k) {
        switch (k) {
            case "notlar": return Ui.koyu ? 0xFFFFD60A : 0xFFDDA200;
            case "takvim": return Ui.kirmizi;
            case "saat": case "hesap": return 0xFFFF9F0A;
            default: return Ui.mavi;
        }
    }
    private static Ekran uret(String k) {
        switch (k) {
            case "ayarlar": return new Ayarlar();
            case "notlar": return new Notlar();
            case "hesap": return new Hesap();
            case "takvim": return new Takvim();
            case "animsatici": return new Animsatici();
            case "saat": return new Saat();
            case "fotograflar": return new Fotograflar();
            case "dosyalar": return new Dosyalar(Dosya.kok);
            case "pusula": return new Pusula();
            case "hava": return new Hava();
            case "cizim": return new Cizim();
            case "satranc": return new Satranc();
            case "gorev": return new Gorev();
            case "terminal": return new Terminal();
            case "destek": return new Destek();
            case "bul": return new Bul();
            default: return new Metin(null);
        }
    }
    /** ilk açılış ya da yeni istek (ör. Spotlight'tan belirli bir not) */
    void ac(String alt, Intent i) {
        Ui.vurgu = renk(kimlik);
        gorunum = yigin.isEmpty() ? imza() : gorunum;
        boolean istek = !alt.isEmpty() || i != null;
        if (yigin.isEmpty()) git(uret(kimlik), false); else if (istek) koke();
        if (istek) yigin.get(0).basla(alt, i == null ? new Intent() : i);
    }
    void goster() {
        onde = true;
        Ui.vurgu = renk(kimlik);
        if (!gorunum.equals(imza())) yenidenKur(); else ust().goster();
        cubuk();
    }
    void gizle() { if (!onde) return; onde = false; ust().gizle(); }
    void cubuk() { a.cubuklar(!Ui.koyu && !ust().koyuZemin()); }
    /** dil ya da görünüm değişti: bütün ekranlar yeniden kurulur */
    void yenidenKur() {
        yay.dur();
        temizle();
        gorunum = imza();
        Ui.vurgu = renk(kimlik);
        kok.setBackgroundColor(Ui.sayfa);
        kok.setLayoutDirection(Dil.sagdan() ? View.LAYOUT_DIRECTION_RTL : View.LAYOUT_DIRECTION_LTR);
        kok.removeAllViews();
        for (Ekran e : yigin) { e.kok = null; View v = e.gorunum(this); v.setVisibility(e == ust() ? View.VISIBLE : View.GONE); kok.addView(v, new FrameLayout.LayoutParams(-1, -1)); e.paylar(); }
        ust().goster();
        cubuk();
    }
    void paylar() { kok.setPadding(0, 0, 0, a.klavye); for (Ekran e : yigin) e.paylar(); }
    int altPay() { return a.klavye > 0 ? 0 : a.altPay; }
    Ekran ust() { return yigin.get(yigin.size() - 1); }
    int sira(Ekran e) { return yigin.indexOf(e); }
    String oncekiAd(Ekran e) { int i = yigin.indexOf(e); return i > 0 ? yigin.get(i - 1).ad() : ""; }
    private void koke() {
        yay.dur();
        temizle();
        while (yigin.size() > 1) { Ekran e = yigin.remove(yigin.size() - 1); e.gizle(); kok.removeView(e.kok); }
        ust().kok.setVisibility(View.VISIBLE);
        ust().kok.setTranslationX(0);
    }
    /** true: geri hareketi pencerenin içinde kullanıldı */
    boolean geri() { if (ust().geri()) return true; if (yigin.size() < 2) return false; don(); return true; }

    /* ---- itme geçişi ---- */
    private final Yay yay = new Yay(0.41f, 1f, 0, this::kaydir);
    private View usteki, alttaki, golge; /* x: 0 üstteki yerinde, 1 sağa çıkmış */
    private void kaydir(float x) {
        int yon = Dil.sagdan() ? -1 : 1, w = Math.max(1, kok.getWidth());
        if (usteki != null) usteki.setTranslationX(yon * x * w);
        if (alttaki != null) { alttaki.setTranslationX(-yon * (1 - x) * w * 0.3f); golge.setTranslationX(alttaki.getTranslationX()); golge.setAlpha((1 - x) * 0.1f); }
    }
    private void hazirla(View u, View al) {
        yay.dur();
        temizle();
        usteki = u;
        alttaki = al;
        al.setVisibility(View.VISIBLE);
        golge = new View(a);
        golge.setBackgroundColor(0xFF000000);
        golge.setAlpha(0);
        kok.addView(golge, kok.indexOfChild(al) + 1, new FrameLayout.LayoutParams(-1, -1));
        u.setElevation(Ui.dp(6));
        u.setLayerType(View.LAYER_TYPE_HARDWARE, null);
        al.setLayerType(View.LAYER_TYPE_HARDWARE, null);
    }
    private void temizle() {
        if (golge != null) kok.removeView(golge);
        golge = null;
        for (View v : new View[]{usteki, alttaki}) if (v != null) { v.setLayerType(View.LAYER_TYPE_NONE, null); v.setTranslationX(0); v.setElevation(0); v.setVisibility(!yigin.isEmpty() && ust().kok == v ? View.VISIBLE : View.GONE); }
        usteki = alttaki = null;
    }
    void git(Ekran e) { git(e, true); }
    void git(Ekran e, boolean kay) {
        Ekran once = yigin.isEmpty() ? null : ust();
        if (once != null) once.gizle();
        yigin.add(e);
        View v = e.gorunum(this);
        kok.addView(v, new FrameLayout.LayoutParams(-1, -1));
        e.paylar();
        if (once != null || onde) { e.goster(); cubuk(); }
        if (once == null) return;
        if (!kay || kok.getWidth() == 0) { once.kok.setVisibility(View.GONE); return; }
        hazirla(v, once.kok);
        yay.kur(1);
        yay.git(0, 0, this::temizle);
    }
    void don() { don(0); }
    private void don(float hiz) {
        if (yigin.size() < 2) return;
        boolean suruyor = usteki == ust().kok && alttaki != null;
        Ekran e = yigin.remove(yigin.size() - 1);
        e.gizle();
        Ui.klavye(kok, false);
        Ekran u = ust();
        if (!suruyor) { hazirla(e.kok, u.kok); yay.kur(0); }
        u.goster();
        cubuk();
        View v = e.kok;
        yay.git(1, hiz, () -> { temizle(); kok.removeView(v); });
    }
    /** sol kenardan sürükleyince ekran parmakla birlikte geri gider */
    private final class Kok extends FrameLayout {
        private float ix, iy;
        private boolean aday, suruk;
        private VelocityTracker hiz;
        private final int esik;
        Kok() { super(a); esik = ViewConfiguration.get(a).getScaledTouchSlop(); setClickable(true); setLayoutDirection(Dil.sagdan() ? LAYOUT_DIRECTION_RTL : LAYOUT_DIRECTION_LTR); }
        private float x(MotionEvent e) { return Dil.sagdan() ? getWidth() - e.getX() : e.getX(); }
        @Override public boolean onInterceptTouchEvent(MotionEvent e) {
            if (e.getActionMasked() == MotionEvent.ACTION_DOWN) { ix = x(e); iy = e.getY(); aday = ix < Ui.dp(30) && yigin.size() > 1 && !yay.calisiyor(); suruk = false; return false; }
            if (!aday || e.getActionMasked() != MotionEvent.ACTION_MOVE || x(e) - ix < esik * 0.7f || Math.abs(e.getY() - iy) > x(e) - ix) return false;
            suruk = true;
            Ui.klavye(this, false);
            hazirla(ust().kok, yigin.get(yigin.size() - 2).kok);
            yay.kur(0);
            hiz = VelocityTracker.obtain();
            return true;
        }
        @Override public boolean onTouchEvent(MotionEvent e) {
            if (!suruk) return true;
            hiz.addMovement(e);
            float t = Math.max(0, (x(e) - ix) / Math.max(1, getWidth()));
            if (e.getActionMasked() == MotionEvent.ACTION_MOVE) { yay.x = t; kaydir(t); }
            else if (e.getActionMasked() == MotionEvent.ACTION_UP || e.getActionMasked() == MotionEvent.ACTION_CANCEL) {
                hiz.computeCurrentVelocity(1000);
                float v = hiz.getXVelocity() * (Dil.sagdan() ? -1 : 1) / Math.max(1, getWidth());
                hiz.recycle();
                suruk = false;
                yay.x = t;
                if ((v > 0.8f || t > 0.45f && v > -0.4f) && !ust().geri()) don(v); else yay.git(0, v, Pencere.this::temizle);
            }
            return true;
        }
    }
}
