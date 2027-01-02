package tr.com.talaos.mobil;

import android.app.*;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.graphics.*;
import android.graphics.drawable.Drawable;
import android.os.*;
import android.provider.Settings;
import android.service.notification.StatusBarNotification;
import android.view.*;
import android.widget.*;
import java.util.*;

/** Bildirim Merkezi: kilitli ekran gibi yukarıdan inen örtü; büyük saat, altında uygulamaya göre yığılmış bildirimler */
final class Bildirim extends Panel {
    private final LinearLayout l;
    private final ScrollView kay;
    private final Set<String> acikYigin = new HashSet<>();
    private final Paint p = new Paint(Paint.FILTER_BITMAP_FLAG);
    private float kose;
    Bildirim(Ev ev) {
        super(ev, 0.45f, 1f);
        setWillNotDraw(false);
        /* inerken alt köşeler ekranın köşeleri gibi yuvarlaktır; üsttekiler görünmez */
        setOutlineProvider(new ViewOutlineProvider() { @Override public void getOutline(View v, Outline o) { int r = Math.round(kose); o.setRoundRect(0, -r, v.getWidth(), v.getHeight(), kose); } });
        l = Ui.dikey(ev);
        kay = new ScrollView(ev);
        kay.setVerticalScrollBarEnabled(false);
        kay.setClipToPadding(false);
        kay.addView(l);
        kay.setOnScrollChangeListener((v, x, y, ox, oy) -> { if (SiviCam.acik || Ayar.acik("kilit_cam_saat", false)) SiviCam.tazele(l); }); /* cam, altından geçen yeri gösterir */
        ic.addView(kay, new LayoutParams(-1, -1));
    }
    void paylar() { kay.setPadding(0, ev.ustPay + Ui.dp(10), 0, ev.altPay + Ui.dp(40)); Ui.ic(l, 12, 0, 12, 0); }
    @Override boolean kapanabilir() { return !kayar(kay, 1); }
    @Override void ciz(float t) {
        setTranslationY((Math.min(t, 1) - 1) * Math.max(1, ev.boyH()));
        float k = ev.ekranKose * Ui.sinir((1 - t) * 14, 0, 1); /* son anda düzleşir: açıkken ekranı tam kaplar */
        if (k != kose) { kose = k; setClipToOutline(k > 0); invalidateOutline(); }
        ev.ortuRenk(t > 0.5f);
    }
    @Override protected void onDraw(Canvas c) { if (Duvar.resim != null) c.drawBitmap(Duvar.resim, null, new Rect(0, 0, getWidth(), getHeight()), p); else c.drawColor(0xFF1B1740); c.drawColor(0x1F000000); }
    private LinearLayout kart() { LinearLayout k = Ui.yatay(ev); k.setGravity(Gravity.TOP); k.setBackground(yuzey(k, Ui.koyu ? 0xB82A2A2D : 0xC7F4F4F7, 23)); Ui.ic(k, 12, 12, 14, 13); return k; }
    private android.graphics.drawable.Drawable yuzey(View v, int renk, float r) { return SiviCam.acik ? new SiviCam.Yuz(v, this, r) : new Kose.Zemin(renk, r); }
    private int yaz1() { return Ui.koyu || SiviCam.acik ? 0xFFFFFFFF : 0xFF000000; }
    private int yaz2() { return SiviCam.acik ? 0xD9FFFFFF : Ui.koyu ? 0x99EBEBF5 : 0x993C3C43; }
    @Override void hazirlan() {
        paylar();
        l.removeAllViews();
        Calendar c = Calendar.getInstance();
        l.addView(Ui.ortala(Ui.yazi(ev, Tarih.uzun(c), 21, Ui.S, 0xF2FFFFFF)), Ui.lp(-1, -2, 0, 14, 0, 0));
        if (Ayar.acik("kilit_cam_saat", false)) { SiviCam.CamSaat z = new SiviCam.CamSaat(ev, this, 96); z.yaz(Tarih.saatYalin(c)); l.addView(z, Ui.lp(-1, -2, 0, -10, 0, 22)); }
        else l.addView(Ui.ortala(Ui.yazi(ev, Tarih.saatYalin(c), 96, Ui.S, 0xF7FFFFFF)), Ui.lp(-1, -2, 0, -10, 0, 22));
        if (Bildirimler.var(ev) && !Bildirimler.izin(ev)) {
            LinearLayout k = Ui.dikey(ev);
            k.setBackground(yuzey(k, Ui.koyu ? 0xB82A2A2D : 0xC7F4F4F7, 23));
            Ui.ic(k, 18, 16, 18, 16);
            k.addView(Ui.yazi(ev, Dil.c("Bildirimleri burada görün"), 17, Ui.S, yaz1()));
            k.addView(Ui.yazi(ev, Dil.c("Telefonunuzdaki bildirimleri göstermek için bildirim erişimi verin. Bildirimler telefonunuzdan çıkmaz ve kaydedilmez."), 15, Ui.R, yaz2()), Ui.lp(-1, -2, 0, 4, 0, 14));
            k.addView(Ui.dugme(ev, "Ayarları Aç", true, () -> ev.ac(new Intent(Settings.ACTION_NOTIFICATION_LISTENER_SETTINGS))), Ui.lp(-1, 50));
            l.addView(k, Ui.lp(-1, -2));
            return;
        }
        LinkedHashMap<String, List<StatusBarNotification>> g = new LinkedHashMap<>();
        for (StatusBarNotification s : Bildirimler.liste()) g.computeIfAbsent(s.getPackageName(), x -> new ArrayList<>()).add(s);
        if (g.isEmpty()) { l.addView(Ui.ortala(Ui.yazi(ev, Dil.c("Eski Bildirim Yok"), 17, Ui.R, 0xB3FFFFFF)), Ui.lp(-1, -2, 0, 50, 0, 0)); return; }
        LinearLayout b = Ui.yatay(ev);
        b.addView(Ui.yazi(ev, Dil.c("Bildirim Merkezi"), 22, Ui.B, -1), Ui.lp(0, -2, 1));
        ImageView x = Ui.simge(ev, "xmark", 14, yaz1());
        x.setBackground(yuzey(x, Ui.koyu ? 0xB82A2A2D : 0xC7F4F4F7, 15));
        x.setContentDescription(Dil.c("Tümünü Temizle"));
        x.setOnClickListener(v -> { if (Bildirimler.ben != null) Bildirimler.ben.cancelAllNotifications(); });
        b.addView(Ui.solan(x), Ui.lp(30, 30));
        l.addView(b, Ui.lp(-1, 40, 6, 0, 4, 8));
        for (Map.Entry<String, List<StatusBarNotification>> e : g.entrySet()) {
            List<StatusBarNotification> n = e.getValue();
            boolean acik = n.size() == 1 || acikYigin.contains(e.getKey());
            if (!acik) { /* yığın: altta iki kart ucu */
                FrameLayout f = new FrameLayout(ev);
                for (int i = Math.min(2, n.size() - 1); i >= 1; i--) { View a = new View(ev); a.setBackground(yuzey(a, Ui.koyu ? 0x802A2A2D : 0x8FF4F4F7, 20)); f.addView(a, Ui.fp(-1, 44, Gravity.BOTTOM, 12 * i, 0, 12 * i, 0)); ((LayoutParams) a.getLayoutParams()).bottomMargin = Ui.dp((2 - i) * 8 + (n.size() == 2 ? -8 : 0)); }
                LinearLayout k = bildirim(n.get(0), n.size());
                f.addView(k, Ui.fp(-1, -2, Gravity.TOP, 0, 0, 0, n.size() == 2 ? 8 : 16));
                k.setOnClickListener(v -> { acikYigin.add(e.getKey()); hazirlan(); });
                l.addView(f, Ui.lp(-1, -2, 0, 0, 0, 8));
            } else for (StatusBarNotification s : n) { LinearLayout k = bildirim(s, 1); kaydirSil(k, s, s.getNotification()); l.addView(k, Ui.lp(-1, -2, 0, 0, 0, 8)); }
        }
    }
    @Override void kapandi() { acikYigin.clear(); kay.scrollTo(0, 0); }
    private LinearLayout bildirim(StatusBarNotification s, int adet) {
        PackageManager pm = ev.getPackageManager();
        Notification n = s.getNotification();
        LinearLayout k = kart();
        ImageView i = new ImageView(ev);
        Bitmap b = null;
        for (Uygulamalar.U u : Uygulamalar.liste) if (s.getPackageName().equals(u.paket)) { Ikonlar.iste(ev, u, r -> i.setImageBitmap(r.kesik)); b = Bitmap.createBitmap(1, 1, Bitmap.Config.ARGB_8888); break; }
        CharSequence ad = s.getPackageName();
        try { ad = pm.getApplicationLabel(pm.getApplicationInfo(s.getPackageName(), 0)); if (b == null) { Drawable d = pm.getApplicationIcon(s.getPackageName()); i.setImageDrawable(d); } } catch (PackageManager.NameNotFoundException ignored) { }
        k.addView(i, Ui.lp(38, 38, 0, 1, 11, 0));
        LinearLayout t = Ui.dikey(ev), u = Ui.yatay(ev);
        CharSequence bas = n.extras.getCharSequence("android.title"), met = n.extras.getCharSequence("android.text");
        u.addView(Ui.tek(Ui.yazi(ev, bas != null && bas.length() > 0 ? bas.toString() : ad, 15, Ui.S, yaz1())), Ui.lp(0, -2, 1));
        u.addView(Ui.yazi(ev, Tarih.once(s.getPostTime()), 13, Ui.R, yaz2()), Ui.lp(-2, -2, 8, 0, 0, 0));
        t.addView(u);
        if (met != null) { TextView x = Ui.yazi(ev, met.toString(), 15, Ui.R, yaz1()); x.setMaxLines(4); x.setEllipsize(android.text.TextUtils.TruncateAt.END); t.addView(x, Ui.lp(-1, -2, 0, 2, 0, 0)); }
        if (adet > 1) t.addView(Ui.yazi(ev, Dil.f("%d bildirim daha", adet - 1), 13, Ui.R, yaz2()), Ui.lp(-2, -2, 0, 4, 0, 0));
        k.addView(t, Ui.lp(0, -2, 1));
        return k;
    }
    private void gonder(StatusBarNotification s, Notification x) {
        if (x.contentIntent == null) return;
        try {
            Bundle b = Build.VERSION.SDK_INT >= 34 ? ActivityOptions.makeBasic().setPendingIntentBackgroundActivityStartMode(ActivityOptions.MODE_BACKGROUND_ACTIVITY_START_ALLOWED).toBundle() : null;
            x.contentIntent.send(ev, 0, null, null, null, null, b);
            if ((x.flags & Notification.FLAG_AUTO_CANCEL) != 0 && Bildirimler.ben != null) Bildirimler.ben.cancelNotification(s.getKey());
            postDelayed(this::kapat, 250);
        } catch (PendingIntent.CanceledException e) { Ui.kisa(ev, "Uygulama açılamadı."); }
    }
    private void kaydirSil(View k, StatusBarNotification s, Notification x) {
        k.setOnClickListener(v -> gonder(s, x));
        k.setOnTouchListener(new OnTouchListener() {
            private float ix;
            private boolean kay_;
            @Override public boolean onTouch(View v, MotionEvent e) {
                switch (e.getActionMasked()) {
                    case MotionEvent.ACTION_DOWN: ix = e.getRawX(); kay_ = false; return false;
                    case MotionEvent.ACTION_MOVE:
                        if (!kay_ && Math.abs(e.getRawX() - ix) > Ui.dp(12)) { kay_ = true; v.getParent().requestDisallowInterceptTouchEvent(true); v.setPressed(false); }
                        if (kay_) v.setTranslationX(Math.min(0, e.getRawX() - ix));
                        return kay_;
                    case MotionEvent.ACTION_UP: case MotionEvent.ACTION_CANCEL:
                        if (!kay_) return false;
                        if (v.getTranslationX() < -v.getWidth() * 0.35f) v.animate().translationX(-v.getWidth() * 1.1f).setDuration(Ui.sure(200)).withEndAction(() -> { v.setVisibility(GONE); if (Bildirimler.ben != null) Bildirimler.ben.cancelNotification(s.getKey()); });
                        else v.animate().translationX(0).setDuration(Ui.sure(300)).setInterpolator(Ui.EGRI);
                        return true;
                    default: return false;
                }
            }
        });
    }
}
