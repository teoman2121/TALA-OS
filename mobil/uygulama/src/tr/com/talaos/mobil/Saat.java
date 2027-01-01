package tr.com.talaos.mobil;

import android.app.*;
import android.content.*;
import android.graphics.*;
import android.os.*;
import android.view.*;
import android.widget.*;
import java.util.*;
import org.json.*;

/** Saat: dünya saatleri, alarmlar, kronometre ve sayaç. iOS'taki gibi her zaman siyah. */
final class Saat extends Ekran {
    private static final int KART = 0xFF1C1C1E, AYRAC = 0xA6545458, Y2 = 0x99EBEBF5, TURUNCU = 0xFFFF9F0A;
    private static final String[][] SEHIR = {{"İstanbul", "Europe/Istanbul"}, {"Ankara", "Europe/Istanbul"}, {"Bakü", "Asia/Baku"}, {"Londra", "Europe/London"}, {"Berlin", "Europe/Berlin"}, {"Paris", "Europe/Paris"}, {"Amsterdam", "Europe/Amsterdam"}, {"Roma", "Europe/Rome"}, {"Madrid", "Europe/Madrid"}, {"Atina", "Europe/Athens"},
        {"Moskova", "Europe/Moscow"}, {"New York", "America/New_York"}, {"Los Angeles", "America/Los_Angeles"}, {"Toronto", "America/Toronto"}, {"Mexico City", "America/Mexico_City"}, {"São Paulo", "America/Sao_Paulo"}, {"Kahire", "Africa/Cairo"}, {"Dubai", "Asia/Dubai"}, {"Tahran", "Asia/Tehran"}, {"Delhi", "Asia/Kolkata"}, {"Cakarta", "Asia/Jakarta"}, {"Hanoi", "Asia/Ho_Chi_Minh"}, {"Pekin", "Asia/Shanghai"}, {"Seul", "Asia/Seoul"}, {"Tokyo", "Asia/Tokyo"}, {"Sidney", "Australia/Sydney"}};
    private int sekme;
    private FrameLayout ic;
    private final Handler h = new Handler(Looper.getMainLooper());
    private static long krBas, krBirikim;
    private static final List<Long> tur = new ArrayList<>();
    private int[] sec = {0, 5, 0};
    @Override String ad() { return ""; }
    @Override boolean koyuZemin() { return true; }
    @Override View kur() { ic = new FrameLayout(a); sec(sekme); return ic; }
    @Override void altPay(int b) { }
    @Override void basla(String alt, Intent i) { if (i.hasExtra("sekme")) sec(i.getIntExtra("sekme", 0)); }
    @Override void goster() { super.goster(); sec(sekme); }
    @Override void gizle() { super.gizle(); h.removeCallbacksAndMessages(null); }
    private void dongu(int ms, Runnable r) {
        h.removeCallbacksAndMessages(null);
        new Runnable() { @Override public void run() { r.run(); if (gorunur) h.postDelayed(this, ms); } }.run();
    }
    private void sec(int i) {
        sekme = i;
        h.removeCallbacksAndMessages(null);
        sagda.removeAllViews();
        solda.removeAllViews();
        ic.removeAllViews();
        sekmeler(new String[]{"globe", "alarm", "stopwatch", "timer"}, new String[]{"Dünya Saati", "Alarmlar", "Kronometre", "Sayaçlar"}, i, this::sec);
        altCubuk.setBackgroundColor(0xFF161617);
        View v = i == 0 ? dunya() : i == 1 ? alarmlar() : i == 2 ? krono() : sayac();
        ic.addView(v, new FrameLayout.LayoutParams(-1, -1));
    }
    static String sure(long ms, boolean salise) {
        long s = ms / 1000;
        String t = s >= 3600 ? String.format(Locale.ROOT, "%d:%02d:%02d", s / 3600, s / 60 % 60, s % 60) : String.format(Locale.ROOT, "%02d:%02d", s / 60, s % 60);
        return salise ? t + "," + String.format(Locale.ROOT, "%02d", ms / 10 % 100) : t;
    }
    private ScrollView liste(String baslik, LinearLayout l) {
        l.addView(Ui.yazi(a, Dil.c(baslik), 34, Ui.B, -1), 0, Ui.lp(-1, -2, 16, 3, 16, 10));
        Ui.ic(l, 0, 0, 0, 24);
        ScrollView s = new ScrollView(a);
        s.setVerticalScrollBarEnabled(false);
        s.addView(l);
        return s;
    }
    private View cizgi(float sol) { View v = new View(a); v.setBackgroundColor(AYRAC); v.setLayoutParams(Ui.cizgiLp(sol)); return v; }

    /* ================= Dünya Saati ================= */
    private List<String> sehirler() {
        List<String> l = new ArrayList<>();
        for (String s : Ayar.yerel.getString("sehirler18", "İstanbul,Londra,New York,Tokyo").split(",")) for (String[] c : SEHIR) if (c[0].equals(s)) l.add(s);
        return l;
    }
    private void sehirYaz(List<String> l) { Ayar.yerel.edit().putString("sehirler18", String.join(",", l)).apply(); }
    private static String dilim(String ad) { for (String[] c : SEHIR) if (c[0].equals(ad)) return c[1]; return "UTC"; }
    private View dunya() {
        sag("plus", "Şehir Ekle", this::sehirEkle);
        LinearLayout l = Ui.dikey(a);
        List<TextView> t = new ArrayList<>();
        List<String> s = sehirler();
        for (String x : s) {
            TimeZone z = TimeZone.getTimeZone(dilim(x));
            Calendar c = Calendar.getInstance(z), y = Calendar.getInstance();
            int fark = (z.getOffset(System.currentTimeMillis()) - TimeZone.getDefault().getOffset(System.currentTimeMillis())) / 60000, g = c.get(Calendar.DAY_OF_YEAR) == y.get(Calendar.DAY_OF_YEAR) ? 0 : fark > 0 ? 1 : -1;
            LinearLayout o = Ui.yatay(a), sol = Ui.dikey(a);
            Ui.ic(o, 16, 0, 16, 0);
            sol.addView(Ui.yazi(a, Dil.c(g == 0 ? "Bugün" : g > 0 ? "Yarın" : "Dün") + ", " + (fark < 0 ? "−" : "+") + Math.abs(fark) / 60 + (fark % 60 != 0 ? ":" + String.format(Locale.ROOT, "%02d", Math.abs(fark) % 60) : "") + Dil.c("SA"), 15, Ui.R, Y2));
            sol.addView(Ui.tek(Ui.yazi(a, Dil.c(x), 27, Ui.R, -1)), Ui.lp(-1, -2, 0, 2, 0, 0));
            o.addView(sol, Ui.lp(0, -2, 1));
            TextView v = Ui.yazi(a, "", 54, Ui.L, -1);
            v.setFontFeatureSettings("tnum");
            v.setTag(z);
            t.add(v);
            o.addView(v);
            l.addView(cizgi(16));
            l.addView(new Kayar(a, o, 0xFF000000, "Sil", 0xFFFF453A, () -> { s.remove(x); sehirYaz(s); sec(0); }), Ui.lp(-1, 92));
            o.getLayoutParams().height = -1;
        }
        l.addView(cizgi(0));
        dongu(1000, () -> { for (TextView v : t) v.setText(Tarih.saatYalin(Calendar.getInstance((TimeZone) v.getTag()))); });
        return liste("Dünya Saati", l);
    }
    private void sehirEkle() {
        Ui.koyuKur(() -> {
            LinearLayout k = Ui.dikey(a), l = Ui.dikey(a);
            List<String> s = sehirler();
            Yaprak[] p = new Yaprak[1];
            Ui.Yazili ara = q -> {
                l.removeAllViews();
                List<String> ad = new ArrayList<>();
                for (String[] c : SEHIR) if (!s.contains(c[0]) && Ui.duz(Dil.c(c[0])).contains(Ui.duz(q.trim()))) ad.add(c[0]);
                ad.sort((x, y) -> java.text.Collator.getInstance(Dil.yerel()).compare(Dil.c(x), Dil.c(y)));
                for (String x : ad) { TextView t = Ui.yazi(a, Dil.c(x), 17, Ui.R, -1); t.setGravity(Gravity.CENTER_VERTICAL); Ui.ic(t, 16, 0, 16, 0); t.setBackground(new android.graphics.drawable.RippleDrawable(android.content.res.ColorStateList.valueOf(0x33FFFFFF), null, new android.graphics.drawable.ColorDrawable(-1))); t.setOnClickListener(v -> { s.add(x); sehirYaz(s); p[0].kapat(null); sec(0); }); l.addView(t, Ui.lp(-1, 44)); l.addView(cizgi(16)); }
            };
            k.addView(new Ui.Arama(a, "Ara", -1, Y2, 0x3D767680, ara), Ui.lp(-1, 36, 16, 0, 16, 10));
            ScrollView c = new ScrollView(a);
            c.addView(l);
            k.addView(c, Ui.lp(-1, 0, 1));
            ara.oldu("");
            p[0] = new Yaprak(a, null, "Şehir Seçin", null, "Vazgeç", null, k, 0.92f).ac();
        });
    }

    /* ================= Alarmlar ================= */
    static final class Alarm { int s, d, gunler; String ad = ""; boolean acik = true, ertele = true; }
    static List<Alarm> alarmOku() {
        List<Alarm> l = new ArrayList<>();
        try { JSONArray j = new JSONArray(Ayar.yerel.getString("alarmlar", "[]")); for (int i = 0; i < j.length(); i++) { JSONObject o = j.getJSONObject(i); Alarm x = new Alarm(); x.s = o.getInt("s"); x.d = o.getInt("d"); x.gunler = o.optInt("g"); x.ad = o.optString("ad"); x.acik = o.optBoolean("acik"); x.ertele = o.optBoolean("ertele", true); l.add(x); } } catch (JSONException ignored) { }
        return l;
    }
    static void alarmYaz(Context c, List<Alarm> l) {
        JSONArray j = new JSONArray();
        l.sort((x, y) -> Integer.compare(x.s * 60 + x.d, y.s * 60 + y.d));
        try { for (Alarm x : l) j.put(new JSONObject().put("s", x.s).put("d", x.d).put("g", x.gunler).put("ad", x.ad).put("acik", x.acik).put("ertele", x.ertele)); } catch (JSONException ignored) { }
        Ayar.yerel.edit().putString("alarmlar", j.toString()).apply();
        alarmKur(c);
    }
    /** o andan sonraki ilk çalış */
    static long sonraki(Alarm x, long simdi) {
        Calendar k = Calendar.getInstance();
        k.setTimeInMillis(simdi);
        k.set(Calendar.HOUR_OF_DAY, x.s); k.set(Calendar.MINUTE, x.d); k.set(Calendar.SECOND, 0); k.set(Calendar.MILLISECOND, 0);
        if (k.getTimeInMillis() <= simdi) k.add(Calendar.DAY_OF_MONTH, 1);
        if (x.gunler != 0) for (int i = 0; i < 7 && (x.gunler >> Tarih.haftaGunu(k) & 1) == 0; i++) k.add(Calendar.DAY_OF_MONTH, 1);
        return k.getTimeInMillis();
    }
    /** en yakın alarm için sistem uyanması: ekranda alarm simgesi görünür, uyku kipinde de çalar */
    static void alarmKur(Context c) {
        long ne = Long.MAX_VALUE, simdi = System.currentTimeMillis();
        for (Alarm x : alarmOku()) if (x.acik) ne = Math.min(ne, sonraki(x, simdi));
        AlarmManager m = c.getSystemService(AlarmManager.class);
        PendingIntent p = PendingIntent.getBroadcast(c, 3, new Intent(c, Alici.class).setAction("alarm"), PendingIntent.FLAG_UPDATE_CURRENT | PendingIntent.FLAG_IMMUTABLE);
        m.cancel(p);
        if (ne != Long.MAX_VALUE) Alici.alarmSaati(c, ne, p);
    }
    private static String tekrar(int g) {
        if (g == 127) return Dil.c("Her gün");
        if (g == 31) return Dil.c("Hafta içi her gün");
        if (g == 96) return Dil.c("Hafta sonları");
        StringBuilder b = new StringBuilder();
        for (int i = 0; i < 7; i++) if ((g >> i & 1) != 0) b.append(b.length() > 0 ? " " : "").append(Tarih.gunKisa(i));
        return b.toString();
    }
    private View alarmlar() {
        sag("plus", "Alarm Ekle", () -> alarmDuzenle(null));
        LinearLayout l = Ui.dikey(a);
        List<Alarm> s = alarmOku();
        if (s.isEmpty()) { LinearLayout b = bos("alarm", "Alarm Yok", "Yeni bir alarm kurmak için + düğmesine dokunun."); l.addView(b, Ui.lp(-1, 420)); }
        for (Alarm x : s) {
            LinearLayout o = Ui.yatay(a), sol = Ui.dikey(a);
            Ui.ic(o, 16, 0, 16, 0);
            int c = x.acik ? -1 : 0xFF8E8E93;
            LinearLayout u = Ui.yatay(a);
            u.setBaselineAligned(true);
            u.addView(Ui.yazi(a, Ayar.h24() ? Tarih.saat(x.s, x.d) : String.format(Locale.ROOT, "%d:%02d", x.s % 12 == 0 ? 12 : x.s % 12, x.d), 58, Ui.L, c));
            if (!Ayar.h24()) u.addView(Ui.yazi(a, Dil.c(x.s < 12 ? "ÖÖ" : "ÖS"), 27, Ui.L, c), Ui.lp(-2, -2, 3, 0, 0, 0));
            sol.addView(u);
            sol.addView(Ui.tek(Ui.yazi(a, (x.ad.isEmpty() ? Dil.c("Alarm") : x.ad) + (x.gunler != 0 ? ", " + tekrar(x.gunler) : ""), 15, Ui.R, c)), Ui.lp(-1, -2, 0, -2, 0, 0));
            o.addView(sol, Ui.lp(0, -2, 1));
            Ui.koyuKur(() -> { Ui.Anahtar k = new Ui.Anahtar(a, x.acik, v -> { x.acik = v; alarmYaz(a, s); if (v) Animsatici.bildirimIzni(a); h.postDelayed(() -> { if (sekme == 1) sec(1); }, 260); }); k.setContentDescription(Dil.c("Alarm") + " " + Tarih.saat(x.s, x.d)); o.addView(k); });
            l.addView(cizgi(16));
            Kayar k = new Kayar(a, o, 0xFF000000, "Sil", 0xFFFF453A, () -> { s.remove(x); alarmYaz(a, s); sec(1); });
            l.addView(k, Ui.lp(-1, 104));
            o.getLayoutParams().height = -1;
            o.setOnClickListener(v -> alarmDuzenle(x));
        }
        if (!s.isEmpty()) l.addView(cizgi(0));
        return liste("Alarmlar", l);
    }
    private void alarmDuzenle(Alarm e) {
        Ui.koyuKur(() -> {
            List<Alarm> s = alarmOku();
            Alarm x = new Alarm();
            Calendar n = Calendar.getInstance();
            x.s = n.get(Calendar.HOUR_OF_DAY); x.d = n.get(Calendar.MINUTE);
            int yer = -1;
            if (e != null) for (int i = 0; i < s.size(); i++) { Alarm y = s.get(i); if (y.s == e.s && y.d == e.d && y.ad.equals(e.ad) && y.gunler == e.gunler) yer = i; }
            if (e != null) { x.s = e.s; x.d = e.d; x.ad = e.ad; x.gunler = e.gunler; x.ertele = e.ertele; }
            int k0 = yer;
            LinearLayout k = Ui.dikey(a);
            Ui.ic(k, 16, 0, 16, 30);
            k.addView(Tekerlek.saat(a, x.s, x.d, true, (h, m) -> { x.s = h; x.d = m; }), Ui.lp(-1, -2, 0, 6, 0, 18));
            LinearLayout g = Ui.kart(a), gunler = Ui.yatay(a);
            g.setBackground(Ui.kutu(0xFF2C2C2E, 10));
            TextView tek = Ui.deger(a, x.gunler == 0 ? Dil.c("Asla") : tekrar(x.gunler));
            g.addView(Ui.satir(a, null, 0, Dil.c("Tekrarla"), null, tek, null));
            Ui.ic(gunler, 12, 2, 12, 12);
            for (int i = 0; i < 7; i++) {
                int z = i;
                TextView t = Ui.ortala(Ui.yazi(a, Tarih.gunKisa(i).substring(0, Math.min(2, Tarih.gunKisa(i).length())), 14, Ui.S, -1));
                Runnable boya = () -> t.setBackground(Ui.kutu((x.gunler >> z & 1) != 0 ? TURUNCU : 0xFF48484A, 19));
                boya.run();
                t.setContentDescription(Tarih.gun(i));
                t.setOnClickListener(v -> { x.gunler ^= 1 << z; boya.run(); tek.setText(x.gunler == 0 ? Dil.c("Asla") : tekrar(x.gunler)); });
                LinearLayout b = Ui.yatay(a);
                b.setGravity(Gravity.CENTER);
                b.addView(t, Ui.lp(38, 38));
                gunler.addView(b, Ui.lp(0, -2, 1));
            }
            g.addView(gunler);
            g.addView(Ui.cizgi(a), Ui.cizgiLp(16));
            LinearLayout et = Ui.yatay(a);
            et.addView(Ui.yazi(a, Dil.c("Etiket"), 17, Ui.R, -1), Ui.lp(-2, -2, 16, 0, 0, 0));
            EditText ad = Ui.alan(a, "Alarm", x.ad);
            ad.setGravity(Gravity.END | Gravity.CENTER_VERTICAL);
            ad.setTextColor(Y2);
            ad.setFilters(new android.text.InputFilter[]{new android.text.InputFilter.LengthFilter(40)});
            et.addView(ad, Ui.lp(0, 44, 1));
            g.addView(et);
            g.addView(Ui.cizgi(a), Ui.cizgiLp(16));
            g.addView(Ui.anahtarli(a, null, 0, "Ertele", null, x.ertele, v -> x.ertele = v));
            k.addView(g);
            Yaprak[] p = new Yaprak[1];
            if (e != null) { TextView t = Ui.ortala((TextView) Ui.eylem(a, "Alarmı Sil", 0xFFFF453A, () -> p[0].kapat(() -> { if (k0 >= 0) s.remove(k0); alarmYaz(a, s); sec(1); }))); t.setBackground(Ui.kutu(0xFF2C2C2E, 10)); k.addView(t, Ui.lp(-1, 44, 0, 34, 0, 0)); }
            ScrollView c = new ScrollView(a);
            c.addView(k);
            p[0] = new Yaprak(a, null, e == null ? "Alarm Ekle" : "Alarmı Düzenle", "Vazgeç", "Kaydet", () -> {
                x.ad = ad.getText().toString().trim();
                x.acik = true;
                if (k0 >= 0) s.set(k0, x); else s.add(x);
                alarmYaz(a, s);
                p[0].kapat(() -> Animsatici.bildirimIzni(a));
                sec(1);
            }, c, 0.92f).ac();
        });
    }

    /* ================= Kronometre ================= */
    private TextView buyuk(float boy) {
        TextView t = Ui.ortala(Ui.yazi(a, "00:00,00", boy, Ui.L, -1));
        t.setFontFeatureSettings("tnum");
        t.setMaxLines(1);
        t.setAutoSizeTextTypeUniformWithConfiguration(30, (int) boy, 2, android.util.TypedValue.COMPLEX_UNIT_SP);
        return t;
    }
    /** çevresi halkalı yuvarlak düğme */
    private View yuvar(String s, int yazi, int zemin, boolean etkin, Runnable r) {
        TextView t = Ui.ortala(Ui.yazi(a, Dil.c(s), 16.5f, Ui.R, yazi));
        t.setMaxLines(1);
        t.setBackground(new android.graphics.drawable.Drawable() {
            private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
            @Override public void draw(Canvas c) { float x = getBounds().exactCenterX(), b = getBounds().width() / 2f; p.setColor(zemin); p.setStyle(Paint.Style.FILL); c.drawCircle(x, x, b - Ui.dpf(4), p); p.setStyle(Paint.Style.STROKE); p.setStrokeWidth(Ui.dpf(2)); c.drawCircle(x, x, b - Ui.dpf(1), p); }
            @Override public void setAlpha(int v) { } @Override public void setColorFilter(ColorFilter f) { } @Override public int getOpacity() { return PixelFormat.TRANSLUCENT; }
        });
        t.setAccessibilityDelegate(new Ui.DugmeErisim());
        t.setEnabled(etkin);
        t.setAlpha(etkin ? 1 : 0.5f);
        if (etkin) { t.setOnClickListener(v -> { v.performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY); r.run(); }); Ui.solan(t, 0.6f); }
        return t;
    }
    private static final int YESIL = 0xFF30D158, YESILZ = 0xFF0B2A12, KIRMIZI = 0xFFFF453A, KIRMIZIZ = 0xFF330E0B, GRIZ = 0xFF333335;
    private LinearLayout dugmeler(View sol, View sag) { LinearLayout d = Ui.yatay(a); Ui.ic(d, 16, 0, 16, 0); d.addView(sol, Ui.lp(84, 84)); d.addView(new View(a), Ui.lp(0, 1, 1)); d.addView(sag, Ui.lp(84, 84)); return d; }
    private View krono() {
        LinearLayout l = Ui.dikey(a);
        TextView t = buyuk(88);
        l.addView(t, Ui.lp(-1, 0, 10, 0, 10, 0));
        ((LinearLayout.LayoutParams) t.getLayoutParams()).weight = 1;
        boolean calis = krBas > 0, var = calis || krBirikim > 0;
        l.addView(dugmeler(yuvar(calis || !var ? "Tur" : "Sıfırla", -1, GRIZ, var, () -> { if (krBas > 0) tur.add(0, krBirikim + SystemClock.elapsedRealtime() - krBas); else { krBirikim = 0; tur.clear(); } sec(2); }),
            yuvar(calis ? "Durdur" : "Başlat", calis ? KIRMIZI : YESIL, calis ? KIRMIZIZ : YESILZ, true, () -> { long n = SystemClock.elapsedRealtime(); if (krBas > 0) { krBirikim += n - krBas; krBas = 0; } else krBas = n; sec(2); })));
        LinearLayout s = Ui.dikey(a);
        long enAz = Long.MAX_VALUE, enCok = 0;
        long[] sureler = new long[tur.size()];
        for (int i = 0; i < sureler.length; i++) { sureler[i] = tur.get(i) - (i + 1 < tur.size() ? tur.get(i + 1) : 0); enAz = Math.min(enAz, sureler[i]); enCok = Math.max(enCok, sureler[i]); }
        TextView suren = null;
        if (var) { suren = turSatir(s, tur.size() + 1, "", -1); }
        for (int i = 0; i < sureler.length; i++) turSatir(s, sureler.length - i, sure(sureler[i], true), sureler.length < 2 ? -1 : sureler[i] == enAz ? YESIL : sureler[i] == enCok ? KIRMIZI : -1);
        s.addView(cizgi(16));
        ScrollView k = new ScrollView(a);
        k.setVerticalScrollBarEnabled(false);
        k.addView(s);
        l.addView(k, Ui.lp(-1, 0, 0, 16, 0, 0));
        ((LinearLayout.LayoutParams) k.getLayoutParams()).weight = 1;
        TextView su = suren;
        dongu(calis ? 16 : 3600000, () -> { long g = krBirikim + (krBas > 0 ? SystemClock.elapsedRealtime() - krBas : 0); t.setText(sure(g, true)); if (su != null) su.setText(sure(g - (tur.isEmpty() ? 0 : tur.get(0)), true)); });
        return l;
    }
    private TextView turSatir(LinearLayout s, int no, String d, int renk) {
        s.addView(cizgi(16));
        LinearLayout o = Ui.yatay(a);
        Ui.ic(o, 16, 0, 16, 0);
        o.addView(Ui.yazi(a, Dil.c("Tur") + " " + no, 17, Ui.R, renk), Ui.lp(0, -2, 1));
        TextView t = Ui.yazi(a, d, 17, Ui.R, renk);
        t.setFontFeatureSettings("tnum");
        o.addView(t);
        s.addView(o, Ui.lp(-1, 44));
        return t;
    }

    /* ================= Sayaçlar ================= */
    private void sayacBaslat(long ms, long toplam) {
        long bitis = System.currentTimeMillis() + ms;
        Ayar.yerel.edit().putLong("sayac_bitis", bitis).putLong("sayac_toplam", toplam).remove("sayac_kalan").apply();
        Alici.alarmSaati(a, bitis, Alici.sayac(a));
    }
    private void sayacDur(boolean sil) {
        long k = Ayar.yerel.getLong("sayac_bitis", 0) - System.currentTimeMillis();
        SharedPreferences.Editor e = Ayar.yerel.edit().remove("sayac_bitis");
        if (sil) e.remove("sayac_kalan"); else e.putLong("sayac_kalan", Math.max(1000, k));
        e.apply();
        a.getSystemService(AlarmManager.class).cancel(Alici.sayac(a));
    }
    private View sayac() {
        long bitis = Ayar.yerel.getLong("sayac_bitis", 0), kalan = Ayar.yerel.getLong("sayac_kalan", 0), top = Math.max(1, Ayar.yerel.getLong("sayac_toplam", 1));
        LinearLayout l = Ui.dikey(a);
        if (bitis > System.currentTimeMillis() || kalan > 0) { /* süren ya da duraklatılmış sayaç */
            FrameLayout f = new FrameLayout(a);
            float[] t = {1};
            View halka = new View(a) {
                private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
                @Override protected void onDraw(Canvas c) {
                    float r = Math.min(getWidth(), getHeight()) / 2f - Ui.dpf(6), x = getWidth() / 2f, y = getHeight() / 2f;
                    p.setStyle(Paint.Style.STROKE); p.setStrokeWidth(Ui.dpf(8)); p.setStrokeCap(Paint.Cap.ROUND);
                    p.setColor(0xFF2C2C2E);
                    c.drawCircle(x, y, r, p);
                    p.setColor(TURUNCU);
                    c.drawArc(x - r, y - r, x + r, y + r, -90, -360 * t[0], false, p);
                }
            };
            f.addView(halka, Ui.fp(316, 316, Gravity.CENTER));
            TextView s = buyuk(76);
            s.setText(sure(0, false));
            f.addView(s, Ui.fp(250, 100, Gravity.CENTER));
            LinearLayout b = Ui.yatay(a);
            b.addView(Ui.simge(a, "bell", 15, Y2), Ui.lp(18, 18, 0, 0, 5, 0));
            TextView bt = Ui.yazi(a, "", 17, Ui.R, Y2);
            b.addView(bt);
            f.addView(b, Ui.fp(-2, -2, Gravity.CENTER, 0, 130, 0, 0));
            l.addView(f, Ui.lp(-1, 0, 1));
            boolean dur = kalan > 0;
            l.addView(dugmeler(yuvar("Vazgeç", -1, GRIZ, true, () -> { sayacDur(true); sec(3); }), yuvar(dur ? "Sürdür" : "Duraklat", dur ? YESIL : TURUNCU, dur ? YESILZ : 0xFF332003, true, () -> { if (dur) sayacBaslat(kalan, top); else sayacDur(false); sec(3); })), Ui.lp(-1, -2, 0, 10, 0, 40));
            dongu(dur ? 3600000 : 33, () -> {
                long k = dur ? kalan : bitis - System.currentTimeMillis();
                if (k <= 0) { h.post(() -> { if (sekme == 3) sec(3); }); return; }
                t[0] = (float) k / top;
                halka.invalidate();
                s.setText(sure(k + 999, false));
                Calendar c = Calendar.getInstance();
                c.setTimeInMillis(System.currentTimeMillis() + k);
                bt.setText(Tarih.saat(c));
            });
            return l;
        }
        String[] ad = {"saat", "dk", "sn"};
        View[] v = new View[3];
        for (int i = 0; i < 3; i++) {
            int n = i;
            LinearLayout o = Ui.yatay(a);
            o.addView(new Tekerlek(a, Tekerlek.sayilar(i == 0 ? 24 : 60, false), sec[i], true, Paint.Align.RIGHT, -1, x -> sec[n] = x), Ui.lp(44, -2));
            o.addView(Ui.yazi(a, Dil.c(ad[i]), 17, Ui.S, -1), Ui.lp(-2, -2, 2, 0, 0, 0));
            o.setLayoutParams(Ui.lp(104, -2));
            v[i] = o;
        }
        l.addView(Tekerlek.kutu(a, 0x3D767680, v), Ui.lp(-1, -2, 0, 20, 0, 20));
        l.addView(dugmeler(yuvar("Vazgeç", -1, GRIZ, false, null), yuvar("Başlat", YESIL, YESILZ, true, () -> basla(sec[0] * 3600L + sec[1] * 60 + sec[2]))));
        List<String> son = new ArrayList<>(Arrays.asList(Ayar.yerel.getString("sayac_son", "300,600,900").split(",")));
        son.removeIf(String::isEmpty);
        LinearLayout r = Ui.dikey(a);
        r.addView(Ui.yazi(a, Dil.c("Son Kullanılanlar"), 20, Ui.B, -1), Ui.lp(-2, -2, 16, 26, 16, 8));
        for (String x : son) {
            long sn = Long.parseLong(x);
            LinearLayout o = Ui.yatay(a), sol = Ui.dikey(a);
            Ui.ic(o, 16, 0, 16, 0);
            sol.addView(Ui.yazi(a, sure(sn * 1000, false).replaceFirst("^0", ""), 46, Ui.L, -1));
            sol.addView(Ui.yazi(a, okunus(sn), 15, Ui.R, Y2));
            o.addView(sol, Ui.lp(0, -2, 1));
            ImageView b = Ui.simge(a, "play", 20, YESIL);
            b.setBackground(Ui.kutu(YESILZ, 25));
            b.setContentDescription(Dil.c("Başlat") + " " + okunus(sn));
            b.setOnClickListener(w -> basla(sn));
            o.addView(Ui.solan(b), Ui.lp(50, 50));
            r.addView(cizgi(16));
            r.addView(new Kayar(a, o, 0xFF000000, "Sil", KIRMIZI, () -> { son.remove(x); Ayar.yerel.edit().putString("sayac_son", String.join(",", son)).apply(); sec(3); }), Ui.lp(-1, 92));
            o.getLayoutParams().height = -1;
        }
        l.addView(r);
        return liste("Sayaçlar", l);
    }
    private static String okunus(long sn) { StringBuilder b = new StringBuilder(); if (sn >= 3600) b.append(Dil.f("%d sa", sn / 3600)); if (sn / 60 % 60 > 0) b.append(b.length() > 0 ? " " : "").append(Dil.f("%d dk", sn / 60 % 60)); if (sn % 60 > 0) b.append(b.length() > 0 ? " " : "").append(Dil.f("%d sn", sn % 60)); return b.toString(); }
    private void basla(long sn) {
        if (sn <= 0) return;
        List<String> son = new ArrayList<>(Arrays.asList(Ayar.yerel.getString("sayac_son", "300,600,900").split(",")));
        son.remove("" + sn);
        son.add(0, "" + sn);
        son.removeIf(String::isEmpty);
        Ayar.yerel.edit().putString("sayac_son", String.join(",", son.subList(0, Math.min(5, son.size())))).apply();
        sayacBaslat(sn * 1000, sn * 1000);
        Animsatici.bildirimIzni(a);
        sec(3);
    }
}
