package tr.com.talaos.mobil;

import android.content.*;
import android.graphics.*;
import android.media.*;
import android.net.*;
import android.net.wifi.WifiManager;
import android.os.*;
import android.provider.Settings;
import android.telephony.*;
import android.view.*;
import java.util.Calendar;

/** iOS durum çubuğu (saat, şebeke, Wi-Fi, pil) ve kamera deliğinin çevresindeki Dinamik Ada */
final class Durum extends View {
    private final Taban ev;
    /** kilitli ekran: saat yerine operatör adı, adada asma kilit */
    private final boolean kilit;
    boolean kilitAcik;
    private String operator = "";
    private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG), t = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final RectF q = new RectF();
    private float koyuluk; /* 0 beyaz yazı, 1 siyah yazı */
    private final Yay renk = new Yay(0.3f, 1, 0, x -> { koyuluk = x; invalidate(); });
    int pil = 100, wifi = -1, hucre = -1;
    boolean sarj, tasarruf, ucak, dnd;
    private boolean pilBilindi;
    /* ada */
    private final RectF delik = new RectF();
    private float adaX, adaY, adaB, gen = 1, boyu = 1, icerik;
    private final Yaylar ada = new Yaylar(2, 0.4f, this::adaCiz);
    private final Yay adaIc = new Yay(0.3f, 1, 0, x -> { icerik = x; invalidate(); });
    private String olay = ""; /* sarj, sessiz, zil, sayac, muzik */
    private final Handler el = new Handler(Looper.getMainLooper());
    private final Runnable olayBitti = () -> { olay = ""; surekli(); };
    private float dokX, dokY;

    Durum(Taban ev, boolean kilit) { super(ev); this.ev = ev; this.kilit = kilit; ada.ayar(0, 0.42f, 0.76f); ada.ayar(1, 0.42f, 0.76f); adaB = Ui.dpf(33); ada.kur(Ui.dpf(116), adaB); setImportantForAccessibility(IMPORTANT_FOR_ACCESSIBILITY_NO); }
    static boolean adaVar() { return Ayar.acik("ada", true); }
    /** kamera deliğinin yeri; yoksa ada üst ortada durur */
    void kesik(Rect r, int ustPay, int w) {
        adaX = w / 2f;
        float h = adaB;
        if (r != null && !r.isEmpty() && Math.abs(r.centerX() - w / 2f) < w * 0.1f) { adaX = r.centerX(); float m = Math.max(r.exactCenterY(), r.height() / 2f); adaY = Math.max(m, h / 2 + Ui.dpf(5)); } else adaY = Math.max(ustPay / 2f, h / 2 + Ui.dpf(7));
        invalidate();
    }
    /** ada ve durum çubuğunun altı */
    int alt(int ustPay) { return Math.max(ustPay, adaVar() ? Math.round(adaY + adaB / 2 + Ui.dpf(7)) : 0); }
    void yazi(boolean koyu) { if (renk.hedef != (koyu ? 1 : 0)) renk.git(koyu ? 1 : 0, null); }

    /* ---- bilgiler ---- */
    void oku() {
        ContentResolver c = ev.getContentResolver();
        try { ucak = Settings.Global.getInt(c, Settings.Global.AIRPLANE_MODE_ON, 0) == 1; } catch (RuntimeException ignored) { }
        tasarruf = ev.getSystemService(PowerManager.class).isPowerSaveMode();
        dnd = ev.getSystemService(android.app.NotificationManager.class).getCurrentInterruptionFilter() > 1;
        wifi = hucre = -1;
        try {
            ConnectivityManager m = ev.getSystemService(ConnectivityManager.class);
            Network n = m.getActiveNetwork();
            NetworkCapabilities a = n == null ? null : m.getNetworkCapabilities(n);
            if (a != null && a.hasTransport(NetworkCapabilities.TRANSPORT_WIFI)) { int d = Build.VERSION.SDK_INT >= 29 ? a.getSignalStrength() : -55; wifi = d < -126 || d > 0 ? 3 : WifiManager.calculateSignalLevel(d, 4); }
            TelephonyManager te = ev.getSystemService(TelephonyManager.class);
            if (!ucak && te != null && te.getSimState() == TelephonyManager.SIM_STATE_READY) { hucre = 4; if (Build.VERSION.SDK_INT >= 28) { SignalStrength s = te.getSignalStrength(); if (s != null) hucre = s.getLevel(); } }
            operator = hucre < 0 || te.getNetworkOperatorName() == null ? "" : te.getNetworkOperatorName();
        } catch (RuntimeException ignored) { }
        surekli();
        invalidate();
    }
    void pil(Intent i) {
        pil = i.getIntExtra(BatteryManager.EXTRA_LEVEL, 100) * 100 / Math.max(1, i.getIntExtra(BatteryManager.EXTRA_SCALE, 100));
        boolean s = i.getIntExtra(BatteryManager.EXTRA_PLUGGED, 0) != 0;
        if (s && !sarj && pilBilindi && isShown()) goster("sarj", 2600);
        pilBilindi = true;
        sarj = s;
        invalidate();
    }
    /** kısa süreliğine genişleyen olay: şarj, sessiz ... */
    void goster(String o, int ms) { olay = o; el.removeCallbacks(olayBitti); el.postDelayed(olayBitti, ms); adaYerlestir(); }
    private void surekli() {
        if (kilit) { olay = "kilit"; adaYerlestir(); return; }
        if (olay.equals("sarj") || olay.equals("sessiz") || olay.equals("zil")) return;
        long b = Ayar.yerel.getLong("sayac_bitis", 0);
        olay = b > System.currentTimeMillis() ? "sayac" : ev.getSystemService(AudioManager.class).isMusicActive() ? "muzik" : "";
        adaYerlestir();
    }
    private void adaYerlestir() {
        float w = olay.isEmpty() ? 116 : olay.equals("sarj") || olay.equals("sessiz") || olay.equals("zil") ? 262 : olay.equals("kilit") ? 150 : 196;
        ada.git(new float[]{Ui.dpf(w), adaB}, null, null);
        adaIc.git(olay.isEmpty() ? 0 : 1, null);
        if (olay.equals("sayac") || olay.equals("muzik")) postInvalidateDelayed(200);
    }
    private void adaCiz() { gen = ada.x[0]; boyu = ada.x[1]; invalidate(); }

    /* ---- çizim ---- */
    @Override protected void onDraw(Canvas c) {
        float w = getWidth(), y = adaVar() ? adaY : Math.max(Ui.dpf(18), ev.ustPay / 2f);
        int r = Ui.karis(0xFFFFFFFF, 0xFF000000, koyuluk);
        float kulak = (w - Ui.dpf(adaVar() ? 124 : 60)) / 2, yan = adaVar() ? Math.max(0, (gen - Ui.dpf(124)) / 2) : 0, al = Ui.sinir(1 - (yan - Ui.dpf(30)) / Ui.dpf(30), 0, 1);
        t.setTypeface(Ui.S);
        t.setTextAlign(Paint.Align.CENTER);
        t.setTextSize(Ui.dpf(17));
        t.setColor(r);
        t.setAlpha((int) (255 * al));
        Calendar n = Calendar.getInstance();
        int sa = n.get(Calendar.HOUR_OF_DAY);
        String s = kilit ? operator : Ayar.h24() ? String.format(java.util.Locale.ROOT, "%02d:%02d", sa, n.get(Calendar.MINUTE)) : String.format(java.util.Locale.ROOT, "%d:%02d", sa % 12 == 0 ? 12 : sa % 12, n.get(Calendar.MINUTE));
        float sx = kulak / 2 + Ui.dpf(3) - (dnd ? Ui.dpf(8) : 0);
        c.drawText(s, sx, y + Ui.dpf(6), t);
        if (dnd) { Simge m = new Simge("moon", 15, r); int k = (int) Ui.dpf(15), x = (int) (sx + t.measureText(s) / 2 + Ui.dpf(5)); m.setBounds(x, (int) (y - k / 2f), x + k, (int) (y + k / 2f)); m.setAlpha((int) (255 * al)); m.draw(c); }
        sag(c, w - kulak / 2 - Ui.dpf(3), y, r, al);
        if (adaVar() && gen > 2) adaGovde(c);
    }
    private void sag(Canvas c, float cx, float y, int r, float al) {
        float pw = Ui.dpf(25), sw = Ui.dpf(18), ww = Ui.dpf(17), ara = Ui.dpf(6), top = pw + Ui.dpf(2.5f) + (hucre >= 0 ? sw + ara : 0) + (wifi >= 0 ? ww + ara : 0) + (ucak ? Ui.dpf(18) + ara : 0), x = cx - top / 2;
        p.setStyle(Paint.Style.FILL);
        if (ucak) { Simge u = new Simge("ucak", 18, r); int k = (int) Ui.dpf(18); u.setBounds((int) x, (int) (y - k / 2f), (int) x + k, (int) (y + k / 2f)); u.draw(c); x += Ui.dpf(18) + ara; }
        if (hucre >= 0) {
            for (int i = 0; i < 4; i++) { float h = Ui.dpf(4.2f + i * 2.6f), bx = x + i * Ui.dpf(4.8f); p.setColor(r); p.setAlpha((int) ((i < hucre ? 255 : 76) * al)); c.drawRoundRect(bx, y + Ui.dpf(6) - h, bx + Ui.dpf(3.2f), y + Ui.dpf(6), Ui.dpf(1), Ui.dpf(1), p); }
            x += sw + ara;
        }
        if (wifi >= 0) {
            float mx = x + ww / 2, my = y + Ui.dpf(6);
            for (int i = 0; i < 3; i++) { /* üç dolu yay */
                float d = Ui.dpf(i == 0 ? 3.7f : i == 1 ? 8 : 12.3f);
                p.setColor(r);
                p.setAlpha((int) ((i <= wifi - 1 || i == 0 ? 255 : 76) * al));
                if (i == 0) { q.set(mx - d, my - d, mx + d, my + d); c.drawArc(q, 225, 90, true, p); }
                else { p.setStyle(Paint.Style.STROKE); p.setStrokeWidth(Ui.dpf(2.4f)); float z = d - Ui.dpf(1.2f); q.set(mx - z, my - z, mx + z, my + z); c.drawArc(q, 226, 88, false, p); p.setStyle(Paint.Style.FILL); }
            }
            x += ww + ara;
        }
        float h = Ui.dpf(13), u = y - h / 2, k = Ui.dpf(4.3f);
        int dolgu = sarj ? 0xFF34C759 : tasarruf ? 0xFFFFCC00 : pil <= 20 ? 0xFFFF3B30 : r;
        p.setColor(r);
        p.setAlpha((int) (102 * al));
        c.drawRoundRect(x, u, x + pw, u + h, k, k, p);
        q.set(x + pw + Ui.dpf(1), y - Ui.dpf(2.1f), x + pw + Ui.dpf(2.6f), y + Ui.dpf(2.1f));
        c.drawRoundRect(q, Ui.dpf(1), Ui.dpf(1), p);
        c.save();
        c.clipRect(x, u, x + pw * Math.max(0.12f, pil / 100f), u + h);
        p.setColor(dolgu);
        p.setAlpha((int) (255 * al));
        c.drawRoundRect(x, u, x + pw, u + h, k, k, p);
        c.restore();
        t.setTypeface(Ui.B);
        t.setTextSize(Ui.dpf(pil == 100 ? 10 : 11));
        t.setColor(sarj || pil <= 20 ? -1 : tasarruf ? 0xFF000000 : Ui.karis(0xFF000000, 0xFFFFFFFF, koyuluk));
        t.setAlpha((int) (255 * al));
        c.drawText("" + pil, x + pw / 2 - (sarj ? Ui.dpf(3) : 0), y + Ui.dpf(4), t);
        if (sarj) { Simge z = new Simge("simsek", 8, -1); int b = (int) Ui.dpf(8.5f); float bx = x + pw / 2 + t.measureText("" + pil) / 2 - Ui.dpf(3); z.setBounds((int) bx, (int) (y - b / 2f), (int) bx + b, (int) (y + b / 2f)); z.draw(c); }
    }
    private void simge(Canvas c, String ad, float x, float boy, int renk, float al) { Simge s = new Simge(ad, 20, renk); s.setAlpha((int) (255 * al)); s.setBounds((int) (x - boy / 2), (int) (adaY - boy / 2), (int) (x + boy / 2), (int) (adaY + boy / 2)); s.draw(c); }
    private void adaGovde(Canvas c) {
        p.setStyle(Paint.Style.FILL);
        p.setColor(0xFF000000);
        float l = adaX - gen / 2, r = adaX + gen / 2, u = adaY - boyu / 2, a = adaY + boyu / 2;
        c.drawRoundRect(l, u, r, a, boyu / 2, boyu / 2, p);
        if (icerik < 0.02f || olay.isEmpty() && icerik < 0.1f) return;
        t.setTypeface(Ui.S);
        t.setTextSize(Ui.dpf(14.5f));
        float pay = Ui.dpf(13);
        switch (olay) {
            case "sarj":
                t.setTextAlign(Paint.Align.LEFT); t.setColor(-1); t.setAlpha((int) (255 * icerik));
                c.drawText(Dil.c("Şarj Oluyor"), l + pay + Ui.dpf(2), adaY + Ui.dpf(5), t);
                t.setTextAlign(Paint.Align.RIGHT); t.setColor(0xFF34C759); t.setAlpha((int) (255 * icerik));
                c.drawText(Dil.yuzde(pil), r - pay, adaY + Ui.dpf(5), t);
                break;
            case "kilit": simge(c, kilitAcik ? "kilitacik" : "lock", l + Ui.dpf(20), Ui.dpf(17), -1, icerik); break;
            case "sessiz": case "zil": {
                boolean s = olay.equals("sessiz");
                simge(c, s ? "zilkapali" : "bell", l + Ui.dpf(23), Ui.dpf(19), s ? 0xFFFF453A : -1, icerik);
                t.setTextAlign(Paint.Align.RIGHT); t.setColor(s ? 0xFFFF453A : -1); t.setAlpha((int) (255 * icerik));
                c.drawText(Dil.c(s ? "Sessiz" : "Zil"), r - pay - Ui.dpf(2), adaY + Ui.dpf(5), t);
                break;
            }
            case "sayac": {
                long k = Ayar.yerel.getLong("sayac_bitis", 0) - System.currentTimeMillis();
                if (k <= 0) { el.post(() -> { olay = ""; surekli(); }); break; }
                simge(c, "timer", l + Ui.dpf(21), Ui.dpf(19), 0xFFFF9F0A, icerik);
                t.setTextAlign(Paint.Align.RIGHT); t.setColor(0xFFFF9F0A); t.setAlpha((int) (255 * icerik));
                c.drawText(Saat.sure(k + 999, false), r - pay, adaY + Ui.dpf(5), t);
                postInvalidateDelayed(500);
                break;
            }
            case "muzik": {
                simge(c, "nota", l + Ui.dpf(21), Ui.dpf(18), 0xFFFF6482, icerik);
                p.setColor(0xFFFF6482); p.setAlpha((int) (255 * icerik));
                double z = SystemClock.uptimeMillis() / 180.0;
                for (int i = 0; i < 5; i++) { float h = Ui.dpf(3.5f + 7 * (float) Math.abs(Math.sin(z + i * 1.3))), x = r - Ui.dpf(33) + i * Ui.dpf(4); c.drawRoundRect(x, adaY - h / 2 - Ui.dpf(1), x + Ui.dpf(2.3f), adaY + h / 2 + Ui.dpf(1), 9, 9, p); }
                postInvalidateDelayed(50);
                break;
            }
            default: break;
        }
    }
    /** adaya dokununca ilgili uygulama açılır; çubuğun gerisi dokunuşu alta bırakır */
    @Override public boolean onTouchEvent(MotionEvent e) {
        if (kilit) return false;
        if (e.getActionMasked() == MotionEvent.ACTION_DOWN) { dokX = e.getX(); dokY = e.getY(); return adaVar() && !olay.isEmpty() && Math.abs(dokX - adaX) < gen / 2 && Math.abs(dokY - adaY) < boyu / 2 + Ui.dp(6); }
        if (e.getActionMasked() == MotionEvent.ACTION_UP && Math.hypot(e.getX() - dokX, e.getY() - dokY) < Ui.dp(12)) {
            if (olay.equals("sayac")) ev.tala("saat", new Intent().putExtra("sekme", 3)); else if (olay.equals("muzik")) { Uygulamalar.U u = Uygulamalar.harita.get("muzik"); if (u != null) ((Ev) ev).ac(u, null); }
        }
        return true;
    }
}
