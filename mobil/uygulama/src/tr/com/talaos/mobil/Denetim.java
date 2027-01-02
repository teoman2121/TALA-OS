package tr.com.talaos.mobil;

import android.app.NotificationManager;
import android.content.*;
import android.graphics.*;
import android.hardware.camera2.*;
import android.media.AudioManager;
import android.media.MediaMetadata;
import android.media.session.MediaController;
import android.media.session.MediaSessionManager;
import android.net.Uri;
import android.os.*;
import android.provider.Settings;
import android.view.*;
import android.view.accessibility.AccessibilityNodeInfo;
import android.widget.FrameLayout;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.TextView;
import java.util.*;

/** iOS 18 Denetim Merkezi: dört sütunlu karelerde bağlantılar, çalan parça, dikey kaydırıcılar ve yuvarlak denetimler */
final class Denetim extends Panel {
    private static final int MAVI = 0xFF0A84FF, YESIL = 0xFF30D158, TURUNCU = 0xFFFF9F0A, CAM = 0x66262629;
    /** sonradan eklenebilen denetimler: kimlik, simge, ad */
    static final String[][] EK = {{"fener", "fener", "El Feneri"}, {"sayac", "timer", "Sayaç"}, {"hesap", "hesap", "Hesap Makinesi"}, {"kamera", "camera", "Kamera"}, {"not", "compose", "Hızlı Not"}, {"krono", "stopwatch", "Kronometre"}, {"alarm", "clock", "Alarm"}, {"pusula", "pointer", "Pusula"}, {"ara", "search", "Ara"}, {"pil", "battery", "Düşük Güç Modu"}};
    private final Izgara g;
    private final LinearLayout ust;
    private final FrameLayout genis;
    private boolean fener;
    private String fenerNo;
    Denetim(Ev ev) {
        super(ev, 0.44f, 0.84f);
        ust = Ui.yatay(ev);
        ust.addView(Ui.simgeDugme(ev, "plus", -1, "Denetim ekle", this::ekle), Ui.lp(44, 44));
        ust.addView(new View(ev), Ui.lp(0, 1, 1));
        ust.addView(Ui.simgeDugme(ev, "gear", -1, "Ayarlar", () -> { kapat(); ev.tala("ayarlar", null); }), Ui.lp(44, 44));
        ic.addView(ust, Ui.fp(-1, 44, Gravity.TOP, 22, 0, 22, 0));
        g = new Izgara();
        ic.addView(g, Ui.fp(-1, -2, Gravity.TOP, 30, 0, 30, 0));
        genis = new FrameLayout(ev);
        genis.setVisibility(GONE);
        genis.setOnClickListener(v -> daralt());
        ic.addView(genis, new LayoutParams(-1, -1));
        CameraManager m = ev.getSystemService(CameraManager.class);
        try {
            for (String n : m.getCameraIdList()) if (Boolean.TRUE.equals(m.getCameraCharacteristics(n).get(CameraCharacteristics.FLASH_INFO_AVAILABLE))) { fenerNo = n; break; }
            if (fenerNo != null) m.registerTorchCallback(new CameraManager.TorchCallback() { @Override public void onTorchModeChanged(String n, boolean a) { if (n.equals(fenerNo) && a != fener) { fener = a; if (acik()) hazirlan(); } } }, null);
        } catch (CameraAccessException | RuntimeException ignored) { }
    }
    void paylar() { ((LayoutParams) ust.getLayoutParams()).topMargin = ev.ustPay + Ui.dp(6); ((LayoutParams) g.getLayoutParams()).topMargin = ev.ustPay + Ui.dp(58); requestLayout(); }
    @Override void ciz(float t) {
        float e = Ui.sinir(t, 0, 1);
        ev.panelBulanik(e, 0.4f);
        ic.setAlpha(Ui.sinir(e * 1.7f, 0, 1));
        g.setPivotX(g.getWidth());
        g.setPivotY(0);
        g.setScaleX(0.72f + 0.28f * t);
        g.setScaleY(0.72f + 0.28f * t);
        g.setTranslationY((1 - t) * -Ui.dpf(70));
        ust.setTranslationY((1 - t) * -Ui.dpf(30));
    }
    @Override void kapandi() { genis.removeAllViews(); genis.setVisibility(GONE); g.setAlpha(1); }

    /** 4 sütun; her denetim (x, y, en, boy) karesini kaplar */
    private final class Izgara extends ViewGroup {
        Izgara() { super(ev); setLayoutDirection(LAYOUT_DIRECTION_LTR); setClipChildren(false); }
        void ekle(View v, int x, int y, int w, int h) { v.setTag(new int[]{x, y, w, h}); addView(v); }
        private float kare(int w) { return (w - 3 * Ui.dpf(15)) / 4; }
        @Override protected void onMeasure(int wm, int hm) {
            int w = Math.min(MeasureSpec.getSize(wm), Ui.dp(400)), son = 0;
            float k = kare(w), a = Ui.dpf(15);
            for (int i = 0; i < getChildCount(); i++) { int[] q = (int[]) getChildAt(i).getTag(); getChildAt(i).measure(MeasureSpec.makeMeasureSpec((int) (q[2] * k + (q[2] - 1) * a), MeasureSpec.EXACTLY), MeasureSpec.makeMeasureSpec((int) (q[3] * k + (q[3] - 1) * a), MeasureSpec.EXACTLY)); son = Math.max(son, q[1] + q[3]); }
            setMeasuredDimension(w, (int) (son * k + Math.max(0, son - 1) * a));
        }
        @Override protected void onLayout(boolean d, int l, int t, int r, int b) { float k = kare(r - l) + Ui.dpf(15); for (int i = 0; i < getChildCount(); i++) { View v = getChildAt(i); int[] q = (int[]) v.getTag(); int x = (int) (q[0] * k), y = (int) (q[1] * k); v.layout(x, y, x + v.getMeasuredWidth(), y + v.getMeasuredHeight()); } }
    }
    private int genel(String k) { try { return Settings.Global.getInt(ev.getContentResolver(), k, 0); } catch (SecurityException e) { return 0; } }
    private boolean mobilVeri() { try { return ev.getSystemService(android.telephony.TelephonyManager.class).isDataEnabled(); } catch (RuntimeException e) { return false; } }
    private void ayar(String eylem) { kapat(); if (new Intent(eylem).resolveActivity(ev.getPackageManager()) == null) eylem = Settings.ACTION_SETTINGS; ev.ac(new Intent(eylem)); }
    private void yazmaIzni() { Ui.sor(ev, "Sistem ayarlarına izin verin", "Parlaklığı ve ekran döndürmeyi değiştirebilmek için Android bu izni sizden ister.", "Ayarları Aç", "Şimdi Değil", false, () -> ev.ac(new Intent(Settings.ACTION_MANAGE_WRITE_SETTINGS, Uri.parse("package:" + ev.getPackageName())))); }
    static String[] secili() { return Ayar.yerel.getString("denetimler", "fener,sayac,hesap,kamera").split(","); }

    @Override void hazirlan() {
        paylar();
        g.removeAllViews();
        boolean q = Build.VERSION.SDK_INT >= 29, wifi = genel("wifi_on") != 0, bt = genel("bluetooth_on") != 0, ucak = genel("airplane_mode_on") != 0, veri = mobilVeri() && !ucak;
        LinearLayout b = Ui.dikey(ev);
        b.setBackground(SiviCam.zemin(new Kose.Zemin(CAM, 35), 35));
        Ui.ic(b, 9, 9, 9, 9);
        View[][] s = {{yuvar("ucak", "Uçak Modu", ucak, TURUNCU, -1, () -> ayar(Settings.ACTION_AIRPLANE_MODE_SETTINGS), false), yuvar("antenna", "Hücresel Veri", veri, YESIL, -1, () -> ayar(q ? Settings.Panel.ACTION_INTERNET_CONNECTIVITY : Settings.ACTION_DATA_ROAMING_SETTINGS), false)},
            {yuvar("wifi", "Wi-Fi", wifi, MAVI, -1, () -> ayar(q ? Settings.Panel.ACTION_WIFI : Settings.ACTION_WIFI_SETTINGS), false), yuvar("bluetooth", "Bluetooth", bt, MAVI, -1, () -> ayar(Settings.ACTION_BLUETOOTH_SETTINGS), false)}};
        for (View[] r : s) { LinearLayout y = Ui.yatay(ev); for (View v : r) { LinearLayout.LayoutParams p = Ui.lp(0, -1, 1); int m = Ui.dp(5); p.setMargins(m, m, m, m); v.setOnLongClickListener(x -> { genislet(b); return true; }); y.addView(v, p); } b.addView(y, Ui.lp(-1, 0, 1)); }
        b.setOnLongClickListener(x -> { genislet(b); return true; });
        g.ekle(b, 0, 0, 2, 2);
        g.ekle(muzik(), 2, 0, 2, 2);
        boolean don = Settings.System.getInt(ev.getContentResolver(), Settings.System.ACCELEROMETER_ROTATION, 0) == 1;
        g.ekle(yuvar("kilityon", "Yön Kilidi", !don, -1, 0xFFFF3B30, () -> { if (!Settings.System.canWrite(ev)) { yazmaIzni(); return; } Settings.System.putInt(ev.getContentResolver(), Settings.System.ACCELEROMETER_ROTATION, don ? 0 : 1); hazirlan(); }, true), 0, 2, 1, 1);
        g.ekle(yuvar("koyu", "Koyu Mod", Ui.koyu, -1, 0xFF1C1C1E, () -> { Ayar.yaz("autodark", 0, "dark", Ayar.koyu() ? 0 : 1); ev.gorunumDegisti(); hazirlan(); }, true), 1, 2, 1, 1);
        int par = Settings.System.getInt(ev.getContentResolver(), Settings.System.SCREEN_BRIGHTNESS, 128);
        g.ekle(new Surgu("display", "Parlaklık", (float) Math.sqrt(par / 255f), v -> {
            if (!Settings.System.canWrite(ev)) return false;
            Settings.System.putInt(ev.getContentResolver(), Settings.System.SCREEN_BRIGHTNESS_MODE, 0);
            return Settings.System.putInt(ev.getContentResolver(), Settings.System.SCREEN_BRIGHTNESS, Math.max(2, Math.round(v * v * 255)));
        }), 2, 2, 1, 2);
        AudioManager a = ev.getSystemService(AudioManager.class);
        int en = Math.max(1, a.getStreamMaxVolume(AudioManager.STREAM_MUSIC));
        g.ekle(new Surgu("speaker", "Ses", (float) a.getStreamVolume(AudioManager.STREAM_MUSIC) / en, v -> { a.setStreamVolume(AudioManager.STREAM_MUSIC, Math.round(v * en), 0); return true; }), 3, 2, 1, 2);
        NotificationManager n = ev.getSystemService(NotificationManager.class);
        boolean dnd = n.getCurrentInterruptionFilter() > NotificationManager.INTERRUPTION_FILTER_ALL;
        LinearLayout o = Ui.yatay(ev);
        o.setBackground(dnd ? Ui.kutu(0xF2FFFFFF, 60) : SiviCam.zemin(Ui.kutu(CAM, 60), 60));
        Ui.ic(o, 11, 0, 12, 0);
        ImageView i = Ui.simge(ev, "moon", 21, -1);
        i.setBackground(Ui.kutu(dnd ? 0xFF5E5CE6 : 0x40FFFFFF, 30));
        o.addView(i, Ui.lp(46, 46, 0, 0, 10, 0));
        o.addView(Ui.yazi(ev, Dil.c("Odak"), 15, Ui.S, dnd ? 0xFF000000 : -1), Ui.lp(0, -2, 1));
        o.setContentDescription(Dil.c("Odak") + ", " + Dil.c(dnd ? "Açık" : "Kapalı"));
        o.setOnClickListener(v -> {
            if (!n.isNotificationPolicyAccessGranted()) { ayar(Settings.ACTION_NOTIFICATION_POLICY_ACCESS_SETTINGS); return; }
            n.setInterruptionFilter(dnd ? NotificationManager.INTERRUPTION_FILTER_ALL : NotificationManager.INTERRUPTION_FILTER_PRIORITY);
            postDelayed(() -> { hazirlan(); ev.durum.oku(); }, 250);
        });
        basil(o);
        g.ekle(o, 0, 3, 2, 1);
        int k = 0;
        for (String e : secili()) for (String[] x : EK) if (x[0].equals(e) && (fenerNo != null || !e.equals("fener"))) { g.ekle(ek(x), k % 4, 4 + k / 4, 1, 1); k++; }
    }
    private View ek(String[] x) {
        boolean f = x[0].equals("fener"), p = x[0].equals("pil"), dus = ev.getSystemService(PowerManager.class).isPowerSaveMode();
        return yuvar(x[1], x[2], f ? fener : p && dus, -1, f ? MAVI : 0xFFFFCC00, () -> {
            switch (x[0]) {
                case "fener": try { ev.getSystemService(CameraManager.class).setTorchMode(fenerNo, !fener); } catch (CameraAccessException | RuntimeException e) { Ui.kisa(ev, "El feneri şu anda kullanılamıyor."); } return;
                case "pil": ayar(Settings.ACTION_BATTERY_SAVER_SETTINGS); return;
                case "ara": kapat(); ev.spot.ac(); return;
                case "kamera": kapat(); Uygulamalar.U u = Uygulamalar.harita.get("kamera"); if (u != null) ev.ac(u, null); return;
                case "sayac": kapat(); ev.tala("saat", new Intent().putExtra("sekme", 3)); return;
                case "krono": kapat(); ev.tala("saat", new Intent().putExtra("sekme", 2)); return;
                case "alarm": kapat(); ev.tala("saat", new Intent().putExtra("sekme", 1)); return;
                case "not": kapat(); ev.tala("notlar", new Intent().putExtra("yeni", true)); return;
                default: kapat(); ev.tala(x[0], null);
            }
        }, true);
    }
    private void ekle() {
        LinearLayout l = Ui.dikey(ev);
        Ui.ic(l, 16, 4, 16, 24);
        List<String> s = new ArrayList<>(Arrays.asList(secili()));
        View[] v = new View[EK.length];
        for (int i = 0; i < EK.length; i++) { String[] x = EK[i]; v[i] = Ui.anahtarli(ev, x[1], Ui.gri, x[2], null, s.contains(x[0]), a -> { s.remove(x[0]); if (a) s.add(x[0]); s.removeIf(String::isEmpty); Ayar.yerel.edit().putString("denetimler", String.join(",", s)).apply(); hazirlan(); }); }
        l.addView(Ui.grup(ev, v));
        android.widget.ScrollView k = new android.widget.ScrollView(ev);
        k.addView(l);
        new Yaprak(ev, null, "Denetim Ekle", null, "Bitti", null, k, 0.7f).ac();
    }
    /** basınca yayla küçülür */
    private static void basil(View v) {
        v.setOnTouchListener((w, e) -> {
            int a = e.getActionMasked();
            if (a == MotionEvent.ACTION_DOWN) w.animate().scaleX(0.92f).scaleY(0.92f).setDuration(Ui.sure(120)).setInterpolator(Ui.EGRI);
            else if (a == MotionEvent.ACTION_UP || a == MotionEvent.ACTION_CANCEL) w.animate().scaleX(1).scaleY(1).setDuration(Ui.sure(360)).setInterpolator(new android.view.animation.OvershootInterpolator(2.2f));
            return false;
        });
    }
    private ImageView yuvar(String simge, String ad, boolean acik, int renk, int isaret, Runnable r, boolean cam) {
        ImageView i = Ui.simge(ev, simge, 27, acik ? isaret : -1);
        i.setBackground(!acik && cam ? SiviCam.zemin(Ui.kutu(CAM, 80), 80) : Ui.kutu(acik ? renk : 0x40FFFFFF, 80));
        i.setContentDescription(Dil.c(ad) + ", " + Dil.c(acik ? "Açık" : "Kapalı"));
        i.setAccessibilityDelegate(new Ui.DugmeErisim());
        i.setOnClickListener(v -> { v.performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY); r.run(); });
        basil(i);
        return i;
    }
    /** uzun basınca bağlantılar adlarıyla büyür */
    private void genislet(View kaynak) {
        kaynak.performHapticFeedback(HapticFeedbackConstants.LONG_PRESS);
        boolean q = Build.VERSION.SDK_INT >= 29, ucak = genel("airplane_mode_on") != 0;
        LinearLayout k = Ui.dikey(ev);
        k.setBackground(new Kose.Zemin(0x80262629, 40));
        k.setClickable(true);
        Ui.ic(k, 20, 24, 20, 18);
        Object[][] s = {{"ucak", "Uçak Modu", ucak, TURUNCU, Settings.ACTION_AIRPLANE_MODE_SETTINGS}, {"antenna", "Hücresel Veri", mobilVeri() && !ucak, YESIL, q ? Settings.Panel.ACTION_INTERNET_CONNECTIVITY : Settings.ACTION_DATA_ROAMING_SETTINGS}, {"wifi", "Wi-Fi", genel("wifi_on") != 0, MAVI, q ? Settings.Panel.ACTION_WIFI : Settings.ACTION_WIFI_SETTINGS},
            {"bluetooth", "Bluetooth", genel("bluetooth_on") != 0, MAVI, Settings.ACTION_BLUETOOTH_SETTINGS}, {"airdrop", "Yakınla Paylaş", false, MAVI, "android.settings.NFC_SHARING_SETTINGS"}, {"net", "Kişisel Erişim Noktası", false, YESIL, Settings.ACTION_WIRELESS_SETTINGS}};
        for (int y = 0; y < 3; y++) {
            LinearLayout r = Ui.yatay(ev);
            r.setGravity(Gravity.TOP);
            for (int x = 0; x < 2; x++) {
                Object[] o = s[y * 2 + x];
                LinearLayout d = Ui.dikey(ev);
                d.setGravity(Gravity.CENTER_HORIZONTAL);
                d.addView(yuvar((String) o[0], (String) o[1], (boolean) o[2], (int) o[3], -1, () -> ayar((String) o[4]), false), Ui.lp(58, 58));
                d.addView(Ui.ortala(Ui.yazi(ev, Dil.c((String) o[1]), 13, Ui.R, -1)), Ui.lp(-2, -2, 0, 7, 0, 0));
                d.addView(Ui.ortala(Ui.yazi(ev, Dil.c((boolean) o[2] ? "Açık" : "Kapalı"), 12, Ui.R, 0x99EBEBF5)), Ui.lp(-2, -2, 0, 2, 0, 14));
                r.addView(d, Ui.lp(0, -2, 1));
            }
            k.addView(r, Ui.lp(-1, -2));
        }
        genis.removeAllViews();
        genis.addView(k, Ui.fp(300, -2, Gravity.CENTER));
        genis.setVisibility(VISIBLE);
        new Yay(0.4f, 0.8f, 0, t -> { k.setScaleX(0.5f + 0.5f * t); k.setScaleY(0.5f + 0.5f * t); k.setAlpha(Ui.sinir(t * 1.6f, 0, 1)); g.setAlpha(Ui.sinir(1 - t * 1.4f, 0, 1)); }).git(1, null);
    }
    private void daralt() { View k = genis.getChildAt(0); if (k == null) return; new Yay(0.3f, 1, 1, t -> { k.setScaleX(0.6f + 0.4f * t); k.setScaleY(0.6f + 0.4f * t); k.setAlpha(Ui.sinir(t, 0, 1)); g.setAlpha(1 - Ui.sinir(t, 0, 1)); }).git(0, () -> { genis.removeAllViews(); genis.setVisibility(GONE); }); }

    /* ---- çalan parça: bildirim erişimi varsa adı ve kapağı da görünür ---- */
    private MediaController calan() {
        if (!Bildirimler.izin(ev)) return null;
        try { List<MediaController> l = ev.getSystemService(MediaSessionManager.class).getActiveSessions(new ComponentName(ev, Bildirimler.class)); return l.isEmpty() ? null : l.get(0); } catch (RuntimeException e) { return null; }
    }
    private void tus(int k) { AudioManager a = ev.getSystemService(AudioManager.class); a.dispatchMediaKeyEvent(new KeyEvent(KeyEvent.ACTION_DOWN, k)); a.dispatchMediaKeyEvent(new KeyEvent(KeyEvent.ACTION_UP, k)); postDelayed(() -> { if (acik()) hazirlan(); }, 450); }
    private View muzik() {
        MediaController c = calan();
        MediaMetadata m = c == null ? null : c.getMetadata();
        boolean cal = ev.getSystemService(AudioManager.class).isMusicActive();
        LinearLayout o = Ui.dikey(ev);
        o.setBackground(SiviCam.zemin(new Kose.Zemin(CAM, 35), 35));
        Ui.ic(o, 17, 17, 17, 9);
        String ad = m == null ? null : m.getString(MediaMetadata.METADATA_KEY_TITLE), kim = m == null ? null : m.getString(MediaMetadata.METADATA_KEY_ARTIST);
        Bitmap kapak = m == null ? null : m.getBitmap(MediaMetadata.METADATA_KEY_ALBUM_ART);
        if (kapak != null) { ImageView i = new ImageView(ev); i.setImageBitmap(kapak); i.setBackground(Ui.kutu(0x33FFFFFF, 7)); i.setClipToOutline(true); o.addView(i, Ui.lp(40, 40, 0, 0, 0, 8)); }
        TextView t = Ui.yazi(ev, ad != null ? ad : Dil.c(cal ? "Çalıyor" : "Çalınmıyor"), 15, Ui.S, ad != null || cal ? -1 : 0x99EBEBF5);
        t.setMaxLines(kapak != null ? 1 : 2);
        t.setEllipsize(android.text.TextUtils.TruncateAt.END);
        o.addView(t);
        if (kim != null) o.addView(Ui.tek(Ui.yazi(ev, kim, 13, Ui.R, 0x99EBEBF5)), Ui.lp(-1, -2, 0, 2, 0, 0));
        o.addView(new View(ev), Ui.lp(1, 0, 1));
        LinearLayout d = Ui.yatay(ev);
        d.addView(Ui.simgeDugme(ev, "onceki", -1, "Önceki parça", () -> tus(KeyEvent.KEYCODE_MEDIA_PREVIOUS)), Ui.lp(0, 44, 1));
        d.addView(Ui.simgeDugme(ev, cal ? "pause" : "play", -1, cal ? "Duraklat" : "Çal", () -> tus(KeyEvent.KEYCODE_MEDIA_PLAY_PAUSE)), Ui.lp(0, 44, 1));
        d.addView(Ui.simgeDugme(ev, "sonraki", -1, "Sonraki parça", () -> tus(KeyEvent.KEYCODE_MEDIA_NEXT)), Ui.lp(0, 44, 1));
        o.addView(d, Ui.lp(-1, 44));
        return o;
    }

    interface Degis { boolean oldu(float v); }
    /** dikey, dolan kaydırıcı; uçta esner */
    private final class Surgu extends View {
        private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Path yol = new Path();
        private final Degis d;
        private final Simge ak, ko;
        private float t, iy, it;
        private final Yay esne = new Yay(0.35f, 0.6f, 0, x -> { setScaleY(1 + x); setScaleX(1 - x * 0.6f); });
        Surgu(String s, String ad, float ilk, Degis d) { super(ev); this.d = d; t = ilk; ak = new Simge(s, 27, -1); ko = new Simge(s, 27, 0xFF6E6E73); setContentDescription(Dil.c(ad)); }
        @Override protected void onDraw(Canvas c) {
            float w = getWidth(), h = getHeight();
            c.save();
            c.clipPath(Kose.yol(yol, 0, 0, w, h, Ui.dpf(33)));
            if (SiviCam.acik) SiviCam.dolgu(c, yol, w, h, p, 255); else { p.setColor(CAM); c.drawRect(0, 0, w, h, p); }
            int b = Ui.dp(27), sx = (int) (w - b) / 2, sy = (int) h - Ui.dp(20) - b;
            for (Simge x : new Simge[]{ak, ko}) { /* dolgunun altında kalan kısım gri görünür */
                if (x == ko) { c.clipRect(0, h * (1 - t), w, h); p.setColor(0xF7FFFFFF); c.drawRect(0, 0, w, h, p); }
                x.setBounds(sx, sy, sx + b, sy + b);
                x.draw(c);
            }
            c.restore();
        }
        @Override public boolean onTouchEvent(MotionEvent e) {
            int a = e.getActionMasked();
            if (a == MotionEvent.ACTION_DOWN) { iy = e.getY(); it = t; getParent().requestDisallowInterceptTouchEvent(true); esne.dur(); return true; }
            if (a == MotionEvent.ACTION_MOVE) {
                float y = it + (iy - e.getY()) / getHeight(), k = Ui.sinir(y, 0, 1);
                if (d.oldu(k)) { t = k; invalidate(); }
                float f = y - k;
                setPivotY(f > 0 ? getHeight() : 0);
                setPivotX(getWidth() / 2f);
                esne.kur(Math.min(0.09f, (1 - 1 / (Math.abs(f) * 0.8f + 1)) * 0.28f));
            } else if (a == MotionEvent.ACTION_UP || a == MotionEvent.ACTION_CANCEL) { esne.git(0, null); if (a == MotionEvent.ACTION_UP && !d.oldu(t)) yazmaIzni(); }
            return true;
        }
        @Override public CharSequence getAccessibilityClassName() { return "android.widget.SeekBar"; }
        @Override public void onInitializeAccessibilityNodeInfo(AccessibilityNodeInfo i) { super.onInitializeAccessibilityNodeInfo(i); i.setRangeInfo(AccessibilityNodeInfo.RangeInfo.obtain(AccessibilityNodeInfo.RangeInfo.RANGE_TYPE_PERCENT, 0, 100, t * 100)); i.addAction(AccessibilityNodeInfo.AccessibilityAction.ACTION_SCROLL_FORWARD); i.addAction(AccessibilityNodeInfo.AccessibilityAction.ACTION_SCROLL_BACKWARD); }
        @Override public boolean performAccessibilityAction(int a, Bundle b) { int y = a == AccessibilityNodeInfo.ACTION_SCROLL_FORWARD ? 1 : a == AccessibilityNodeInfo.ACTION_SCROLL_BACKWARD ? -1 : 0; if (y == 0) return super.performAccessibilityAction(a, b); float k = Ui.sinir(t + y * 0.1f, 0, 1); if (d.oldu(k)) { t = k; invalidate(); } else yazmaIzni(); return true; }
    }
}
