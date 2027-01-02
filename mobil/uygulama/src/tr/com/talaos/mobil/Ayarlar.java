package tr.com.talaos.mobil;

import android.app.WallpaperManager;
import android.content.*;
import android.graphics.*;
import android.graphics.drawable.GradientDrawable;
import android.media.AudioManager;
import android.net.*;
import android.net.wifi.WifiManager;
import android.os.*;
import android.provider.Settings;
import android.view.*;
import android.widget.*;
import java.io.IOException;
import java.util.*;

/** Ayarlar: iOS 18 düzeni. Görünümle ilgili sayfalar burada, telefonun kendi ayarları Android'in sayfalarında açılır. */
final class Ayarlar extends Ekran {
    /** kimlik, ad, simge, renk, üst karttaki açıklama (Spotlight da bu listeyi kullanır) */
    static final String[][] SAYFALAR = {
        {"genel", "Genel", "gear", "FF8E8E93", "Telefonunuzun genel ayarlarını ve tercihlerini yönetin: dil, tarih ve saat, depolama ve sürüm bilgisi."},
        {"erisim", "Erişilebilirlik", "access", "FF007AFF", "Görme, hareket, işitme ve dokunma gereksinimlerinize göre TALA-OS’u kişiselleştirin."},
        {"denetim", "Denetim Merkezi", "cc", "FF8E8E93", "Denetim Merkezi’ni açmak için ekranın sağ üst köşesinden aşağı kaydırın. Hangi denetimlerin görüneceğini buradan seçin."},
        {"duvar", "Duvar Kâğıdı", "wall", "FF32ADE6", "Ana ekranınızın ve kilitli ekranınızın görünümünü seçin."},
        {"ekran", "Ekran ve Parlaklık", "display", "FF007AFF", null},
        {"ana", "Ana Ekran ve Uygulama Arşivi", "apps", "FF3A5BE0", "İkonların boyunu, görünümünü ve yeni uygulamaların nereye ekleneceğini seçin."},
        {"cam", "Sıvı Cam", "drop", "FF32ADE6", "Buzlu cam yerine arkasını net gösteren, kenarları ışığı kıran cam kullanın. Ne kadar bulanık, kırık ve parlak olacağını siz ayarlayın."},
        {"kilit", "Kilitli Ekran", "lock", "FF34C759", "Ekran açılınca saat ve bildirimlerle birlikte görünür. Telefonunuzun PIN, parola ya da parmak izi kilidi aynen çalışmaya devam eder."},
        {"bildirim", "Bildirimler", "bell", "FFFF3B30", "Bildirimlerin nasıl görüneceğini seçin. Bildirimler telefonunuzdan çıkmaz ve kaydedilmez."},
        {"ses", "Sesler ve Dokunuşlar", "speaker", "FFFF2D55", null},
        {"hakkinda", "Hakkında", "info", "FF8E8E93", null}, {"dil", "Dil ve Bölge", "globe", "FF8E8E93", null}, {"tarih", "Tarih ve Saat", "clock", "FF8E8E93", null}};
    private final String s;
    private String q = "";
    private LinearLayout l;
    Ayarlar() { this(""); }
    private Ayarlar(String s) { this.s = s; }
    private static String[] sayfaBul(String k) { for (String[] x : SAYFALAR) if (x[0].equals(k)) return x; return null; }
    @Override String ad() { String[] x = sayfaBul(s); return Dil.c(x == null ? "Ayarlar" : x[1]); }
    @Override void basla(String alt, Intent i) { if (sayfaBul(alt) != null) git(new Ayarlar(alt), false); else if (alt.equals("gorunum")) git(new Ayarlar("ekran"), false); else if (alt.equals("guncelle")) git(new Guncelle(), false); }
    @Override View kur() {
        LinearLayout k = sayfa();
        if (s.isEmpty()) k.addView(new Ui.Arama(a, "Ara", Ui.yazi, Ui.yazi2, Ui.alan, x -> { q = x.trim(); doldur(); }), Ui.lp(-1, 36, 0, 0, 0, 18));
        l = Ui.dikey(a);
        k.addView(l);
        if (!s.isEmpty()) Ui.ic(k, 16, 14, 16, 40);
        return kaydir(k);
    }
    @Override void goster() { super.goster(); doldur(); }
    private void doldur() {
        l.removeAllViews();
        String[] x = sayfaBul(s);
        if (x != null && x[4] != null) ustKart(x);
        switch (s) {
            case "genel": genel(); break;
            case "erisim": erisim(); break;
            case "denetim": denetim(); break;
            case "duvar": duvar(); break;
            case "ekran": ekran(); break;
            case "ana": ana(); break;
            case "cam": cam(); break;
            case "kilit": kilit(); break;
            case "bildirim": bildirim(); break;
            case "ses": ses(); break;
            case "hakkinda": hakkinda(); break;
            case "dil": dil(); break;
            case "tarih": tarih(); break;
            default: if (q.isEmpty()) kokSayfa(); else ara();
        }
    }
    /* ---- yapı taşları ---- */
    private void grup(View... v) { l.addView(Ui.grup(a, v), Ui.lp(-1, -2)); bosluk(); }
    private void bosluk() { l.addView(new View(a), Ui.lp(1, 24)); }
    /** grubun hemen altındaki açıklama */
    private void not(String t) { l.removeViewAt(l.getChildCount() - 1); l.addView(Ui.not(a, t)); l.addView(new View(a), Ui.lp(1, 18)); }
    private void bas(String t) { TextView v = Ui.bolum(a, t); Ui.ic(v, 16, 0, 16, 7); l.addView(v); }
    private static int renk(String h) { return (int) Long.parseLong(h, 16); }
    private void android(String e) { if (new Intent(e).resolveActivity(a.getPackageManager()) == null) e = Settings.ACTION_SETTINGS; a.ac(new Intent(e)); }
    private LinearLayout git_(String k) { String[] x = sayfaBul(k); return Ui.satir(a, x[2], renk(x[3]), Dil.c(x[1]), null, null, () -> git(new Ayarlar(k))); }
    private LinearLayout dis(String simge, int renk, String ad, String deger, String eylem) { return Ui.satir(a, simge, renk, Dil.c(ad), null, deger == null ? null : Ui.deger(a, Dil.c(deger)), () -> android(eylem)); }
    private LinearLayout dis(String ad, String eylem) { return dis(null, 0, ad, null, eylem); }
    private View bilgi(String ad, String d) { return Ui.satir(a, null, 0, Dil.c(ad), null, Ui.deger(a, d), null); }
    private View secim(String ad, boolean secili, Runnable r) { LinearLayout o = Ui.satir(a, null, 0, Dil.c(ad), null, secili ? Ui.simge(a, "check", 17, Ui.mavi) : new View(a), r); return o; }
    /** iOS 18: sayfanın başındaki simgeli açıklama kartı */
    private void ustKart(String[] x) {
        LinearLayout k = Ui.kart(a);
        k.setGravity(Gravity.CENTER_HORIZONTAL);
        Ui.ic(k, 20, 20, 20, 20);
        ImageView i = Ui.simge(a, x[2], 38, -1);
        i.setBackground(new Kose.Zemin(renk(x[3]), 15));
        k.addView(i, Ui.lp(60, 60, 0, 0, 0, 10));
        k.addView(Ui.ortala(Ui.yazi(a, Dil.c(x[1]), 22, Ui.B, Ui.yazi)), Ui.lp(-1, -2, 0, 0, 0, 6));
        TextView t = Ui.ortala(Ui.yazi(a, Dil.c(x[4]), 15, Ui.R, Ui.yazi));
        t.setLineSpacing(0, 1.1f);
        k.addView(t, Ui.lp(-1, -2));
        l.addView(k, Ui.lp(-1, -2));
        bosluk();
    }

    /* ---- kök ---- */
    private int genelAyar(String k) { try { return Settings.Global.getInt(a.getContentResolver(), k, 0); } catch (RuntimeException e) { return 0; } }
    private void kokSayfa() {
        LinearLayout p = Ui.yatay(a);
        Ui.ic(p, 16, 11, 16, 11);
        String ad = Ayar.metin("user", "");
        TextView h = Ui.ortala(Ui.yazi(a, ad.isEmpty() ? "" : ad.substring(0, ad.offsetByCodePoints(0, 1)).toUpperCase(Dil.yerel()), 28, Ui.S, -1));
        GradientDrawable g = new GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM, new int[]{0xFFA7ADB9, 0xFF878B95});
        g.setShape(GradientDrawable.OVAL);
        FrameLayout f = new FrameLayout(a);
        f.setBackground(g);
        if (ad.isEmpty()) f.addView(Ui.simge(a, "person", 36, -1), new FrameLayout.LayoutParams(-1, -1)); else f.addView(h, new FrameLayout.LayoutParams(-1, -1));
        p.addView(f, Ui.lp(60, 60, 0, 0, 13, 0));
        LinearLayout t = Ui.dikey(a);
        t.addView(Ui.yazi(a, ad.isEmpty() ? Dil.c("Adınızı Ekleyin") : ad, 20, Ui.S, ad.isEmpty() ? Ui.mavi : Ui.yazi));
        t.addView(Ui.yazi(a, Dil.c("Bu telefonda görünen adınız"), 13.5f, Ui.R, Ui.yazi2), Ui.lp(-2, -2, 0, 4, 0, 0));
        p.addView(t, Ui.lp(0, -2, 1));
        p.addView(Ui.ok(a), Ui.lp(9, 15, 8, 0, 0, 0));
        p.setBackground(Ui.satirZemin(0));
        p.setOnClickListener(v -> Ui.girdi(a, "Adınız", "Ad", ad, "Kaydet", x -> { Ayar.yaz("user", x.length() > 31 ? x.substring(0, 31) : x); doldur(); }));
        grup(p);
        grup(Ui.satir(a, "person", Ui.mavi, "TALA Hesabı", null, Ui.deger(a, Hesabim.var() ? Hesabim.eposta() : Dil.c("Giriş yapın")), () -> git(new Hesabim())));
        if (!Ev.anaMi(a)) grup(Ui.satir(a, "home", Ui.mavi, Dil.c("TALA-OS’u Ana Ekran Yap"), Dil.c("İstediğiniz zaman geri alabilirsiniz."), null, this::anaYap));
        boolean ucak = genelAyar("airplane_mode_on") == 1;
        grup(dis("ucak", Ui.turuncu, "Uçak Modu", ucak ? "Açık" : "Kapalı", Settings.ACTION_AIRPLANE_MODE_SETTINGS), dis("wifi", Ui.mavi, "Wi-Fi", genelAyar("wifi_on") == 0 ? "Kapalı" : wifiBagli() ? "Bağlı" : "Bağlı Değil", Settings.ACTION_WIFI_SETTINGS),
            dis("bluetooth", Ui.mavi, "Bluetooth", genelAyar("bluetooth_on") == 1 ? "Açık" : "Kapalı", Settings.ACTION_BLUETOOTH_SETTINGS), dis("antenna", Ui.yesil, "Hücresel", null, Settings.ACTION_NETWORK_OPERATOR_SETTINGS), dis("battery", Ui.yesil, "Pil", null, Intent.ACTION_POWER_USAGE_SUMMARY));
        grup(git_("genel"), git_("erisim"), git_("denetim"), git_("duvar"), git_("ekran"), git_("ana"), git_("kilit"));
        grup(git_("bildirim"), git_("ses"), dis("moon", Ui.indigo, "Odak", null, "android.settings.ZEN_MODE_SETTINGS"), dis("hourglass", Ui.indigo, "Ekran Süresi", null, "android.settings.action.USAGE_ACCESS_SETTINGS"));
        grup(dis("lock", Ui.yesil, "Ekran Kilidi ve Parola", null, Settings.ACTION_SECURITY_SETTINGS), dis("hand", Ui.mavi, "Gizlilik ve Güvenlik", null, Settings.ACTION_PRIVACY_SETTINGS));
        grup(dis("grid", Ui.gri, "Uygulamalar", null, Settings.ACTION_MANAGE_APPLICATIONS_SETTINGS), dis("gear", Ui.gri, "Bütün Android Ayarları", null, Settings.ACTION_SETTINGS));
    }
    private boolean wifiBagli() { ConnectivityManager m = a.getSystemService(ConnectivityManager.class); NetworkCapabilities c = m.getNetworkCapabilities(m.getActiveNetwork()); return c != null && c.hasTransport(NetworkCapabilities.TRANSPORT_WIFI); }
    private void ara() {
        List<View> v = new ArrayList<>();
        for (String[] x : SAYFALAR) if (Ui.duz(Dil.c(x[1])).contains(Ui.duz(q)) || x[4] != null && Ui.duz(Dil.c(x[4])).contains(Ui.duz(q))) v.add(git_(x[0]));
        if (v.isEmpty()) l.addView(bos("search", "Sonuç Yok", "Yazımı denetleyin ya da başka bir şey arayın."), Ui.lp(-1, 320)); else grup(v.toArray(new View[0]));
    }
    private void anaYap() { a.iste(Ev.anaYap(a), (k, i) -> doldur()); }

    /* ---- sayfalar ---- */
    private void genel() {
        grup(git_s("hakkinda"), Ui.satir(a, null, 0, Dil.c("Yazılım Güncelleme"), null, Guncelle.yeni(a) == null ? null : Ui.deger(a, Dil.c("Yeni sürüm var")), () -> git(new Guncelle())));
        grup(dis("Telefon Depolaması", Settings.ACTION_INTERNAL_STORAGE_SETTINGS), dis("Varsayılan Uygulamalar", Settings.ACTION_MANAGE_DEFAULT_APPS_SETTINGS));
        grup(git_s("tarih"), dis("Klavye", Settings.ACTION_INPUT_METHOD_SETTINGS), git_s("dil"));
        grup(Ui.eylem(a, "Ana Ekran Düzenini Sıfırla", Ui.mavi, () -> Ui.sor(a, "Düzen sıfırlansın mı?", "Ana ekran ve Dock ilk hâline döner. Uygulamalarınız silinmez.", "Sıfırla", "Vazgeç", true, () -> { Ayar.yerel.edit().remove("duzen18").apply(); if (a instanceof Ev) ((Ev) a).duzenSifirla(); Ui.kisa(a, "Düzen sıfırlandı"); })));
    }
    private LinearLayout git_s(String k) { return Ui.satir(a, null, 0, Dil.c(sayfaBul(k)[1]), null, null, () -> git(new Ayarlar(k))); }
    private void erisim() {
        bas("Görme");
        grup(dis("Ekran ve Metin Puntosu", Settings.ACTION_DISPLAY_SETTINGS), Ui.anahtarli(a, null, 0, "Kontrastı Artır", null, Ayar.sayi("contrast", 0) == 1, v -> { Ayar.yaz("contrast", v ? 1 : 0); l.postDelayed(a::gorunumDegisti, 260); }));
        bas("Hareket");
        grup(Ui.anahtarli(a, null, 0, "Hareketi Azalt", null, Ayar.sayi("motion", 0) == 1, v -> Ayar.yaz("motion", v ? 1 : 0)));
        not("Uygulamaların ikonlarından açılması gibi animasyonları kapatır.");
        grup(dis("Android’in Erişilebilirlik Ayarları", Settings.ACTION_ACCESSIBILITY_SETTINGS));
    }
    private void denetim() {
        List<String> s = new ArrayList<>(Arrays.asList(Denetim.secili()));
        View[] v = new View[Denetim.EK.length];
        for (int i = 0; i < v.length; i++) { String[] x = Denetim.EK[i]; v[i] = Ui.anahtarli(a, x[1], Ui.gri, x[2], null, s.contains(x[0]), b -> { s.remove(x[0]); if (b) s.add(x[0]); s.removeIf(String::isEmpty); Ayar.yerel.edit().putString("denetimler", String.join(",", s)).apply(); }); }
        bas("Denetimler");
        grup(v);
    }
    private void ekran() {
        int kip = Ayar.sayi("autodark", 0) == 1 ? 2 : Ayar.sayi("dark", 0);
        bas("Görünüm");
        LinearLayout b = Ui.yatay(a), k = Ui.kart(a);
        Ui.ic(b, 30, 16, 30, 12);
        for (int i = 0; i < 2; i++) {
            int n = i;
            LinearLayout o = Ui.dikey(a);
            o.setGravity(Gravity.CENTER_HORIZONTAL);
            ImageView r = new ImageView(a);
            new Thread(() -> { Bitmap z = telefon(Ui.dp(74), Ui.dp(150), n == 1, false); a.runOnUiThread(() -> r.setImageBitmap(z)); }).start();
            o.addView(r, Ui.lp(74, 150));
            o.addView(Ui.ortala(Ui.yazi(a, Dil.c(n == 0 ? "Açık" : "Koyu"), 15, Ui.R, Ui.yazi)), Ui.lp(-1, -2, 0, 10, 0, 8));
            boolean sec = (Ui.koyu ? 1 : 0) == n;
            o.addView(Ui.simge(a, sec ? "checkfill" : "circle", 23, sec ? Ui.mavi : Ui.gri3), Ui.lp(26, 26));
            o.setContentDescription(Dil.c(n == 0 ? "Açık" : "Koyu"));
            o.setSelected(sec);
            o.setOnClickListener(v -> { Ayar.yaz("autodark", 0, "dark", n); a.gorunumDegisti(); });
            b.addView(o, Ui.lp(0, -2, 1));
        }
        k.addView(b);
        k.addView(Ui.cizgi(a), Ui.cizgiLp(16));
        k.addView(Ui.anahtarli(a, null, 0, "Otomatik", null, kip == 2, v -> { Ayar.yaz("autodark", v ? 1 : 0, "dark", Ui.koyu ? 1 : 0); l.postDelayed(a::gorunumDegisti, 260); }));
        l.addView(k, Ui.lp(-1, -2));
        bosluk();
        not("Otomatik görünüm 19.00 ile 07.00 arasında koyudur.");
        bas("Parlaklık");
        int par = Settings.System.getInt(a.getContentResolver(), Settings.System.SCREEN_BRIGHTNESS, 128);
        LinearLayout y = Ui.yatay(a);
        Ui.ic(y, 16, 2, 16, 2);
        y.addView(Ui.simge(a, "sunmin", 17, Ui.gri), Ui.lp(22, 22, 0, 0, 6, 0));
        y.addView(new Ui.Kaydirici(a, (float) Math.sqrt(par / 255f), Ui.koyu ? 0xFF636366 : 0xFF8E8E93, (v, bitti) -> {
            if (!Settings.System.canWrite(a)) { if (bitti) Ui.sor(a, "Sistem ayarlarına izin verin", "Parlaklığı değiştirebilmek için Android bu izni sizden ister.", "Ayarları Aç", "Şimdi Değil", false, () -> a.ac(new Intent(Settings.ACTION_MANAGE_WRITE_SETTINGS, Uri.parse("package:" + a.getPackageName())))); return; }
            Settings.System.putInt(a.getContentResolver(), Settings.System.SCREEN_BRIGHTNESS_MODE, 0);
            Settings.System.putInt(a.getContentResolver(), Settings.System.SCREEN_BRIGHTNESS, Math.max(2, Math.round(v * v * 255)));
        }), Ui.lp(0, -2, 1));
        y.addView(Ui.simge(a, "display", 23, Ui.gri), Ui.lp(26, 26, 6, 0, 0, 0));
        grup(y);
        grup(dis("Metin Puntosu", Settings.ACTION_DISPLAY_SETTINGS), dis("Otomatik Kilit", Settings.ACTION_DISPLAY_SETTINGS));
    }
    /** küçük telefon önizlemesi: kilitli ekran ya da ana ekran */
    private Bitmap telefon(int w, int h, boolean koyu, boolean ana) {
        Bitmap d = Duvar.kendiMi() ? Duvar.kirp(Duvar.kendi(), w, h) : null;
        if (d == null) d = Duvar.uret(Duvar.no(), w, h, koyu);
        Bitmap r = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888);
        Canvas c = new Canvas(r);
        Paint p = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG);
        float k = w * 0.17f;
        p.setShader(new BitmapShader(d, Shader.TileMode.CLAMP, Shader.TileMode.CLAMP));
        c.drawPath(Kose.yol(new Path(), 0, 0, w, h, k), p);
        p.setShader(null);
        if (ana) {
            String[] ik = {"takvim", "fotograflar", "kamera", "posta", "notlar", "animsatici", "saat", "haritalar", "kisiler", "hesap", "ayarlar", "dosyalar", "telefon", "tarayici", "mesajlar", "muzik"};
            float b = w * 0.16f, m = w * 0.075f, ad = (w - 2 * m - b) / 3;
            for (int i = 0; i < 16; i++) { Bitmap x = Ikonlar.ornek(a, ik[i], koyu ? 1 : 0); float X = m + i % 4 * ad, Y = i < 12 ? h * 0.1f + i / 4 * ad * 1.16f : h - m * 1.3f - b; if (i == 12) { p.setColor(0x55FFFFFF); c.drawRoundRect(m * 0.5f, Y - m * 0.7f, w - m * 0.5f, Y + b + m * 0.7f, w * 0.1f, w * 0.1f, p); } if (x != null) { p.setColor(-1); c.drawBitmap(x, null, new RectF(X, Y, X + b, Y + b), p); } }
        } else {
            p.setColor(0xF7FFFFFF); p.setTypeface(Ui.S); p.setTextAlign(Paint.Align.CENTER); p.setTextSize(w * 0.065f);
            c.drawText(Tarih.uzun(Calendar.getInstance()), w / 2f, h * 0.13f, p);
            p.setTextSize(w * 0.28f);
            c.drawText("09:41", w / 2f, h * 0.255f, p);
            p.setColor(koyu ? 0xB82A2A2D : 0xC7F4F4F7);
            for (int i = 0; i < 2; i++) c.drawRoundRect(w * 0.07f, h * (0.7f + i * 0.1f), w * 0.93f, h * (0.785f + i * 0.1f), w * 0.06f, w * 0.06f, p);
        }
        return r;
    }
    private void duvar() {
        LinearLayout k = Ui.kart(a), b = Ui.yatay(a);
        b.setGravity(Gravity.CENTER);
        Ui.ic(b, 20, 20, 20, 16);
        for (int i = 0; i < 2; i++) {
            int n = i;
            LinearLayout o = Ui.dikey(a);
            o.setGravity(Gravity.CENTER_HORIZONTAL);
            ImageView r = new ImageView(a);
            new Thread(() -> { Bitmap z = telefon(Ui.dp(132), Ui.dp(276), Ui.koyu, n == 1); a.runOnUiThread(() -> r.setImageBitmap(z)); }).start();
            o.addView(r, Ui.lp(132, 276));
            o.addView(Ui.ortala(Ui.yazi(a, Dil.c(n == 0 ? "Kilitli Ekran" : "Ana Ekran"), 13, Ui.R, Ui.yazi2)), Ui.lp(-1, -2, 0, 9, 0, 0));
            b.addView(o, Ui.lp(-2, -2, n == 0 ? 0 : 18, 0, 0, 0));
        }
        k.addView(b);
        l.addView(k, Ui.lp(-1, -2));
        bosluk();
        bas("Koleksiyon");
        GridLayout g = new GridLayout(a);
        g.setColumnCount(3);
        int w = (Math.min(a.getResources().getDisplayMetrics().widthPixels, Ui.dp(560)) - Ui.dp(32)) / 3;
        boolean kendi = Duvar.kendiMi();
        int[] sira = {7, 8, 9, 10, 0, 1, 2, 3, 4, 5, 6, -1};
        for (int no : sira) {
            boolean sec = no < 0 ? kendi : !kendi && Duvar.no() == no;
            LinearLayout o = Ui.dikey(a);
            o.setGravity(Gravity.CENTER_HORIZONTAL);
            Ui.ic(o, 4, 0, 4, 12);
            FrameLayout f = new FrameLayout(a);
            GradientDrawable d = Ui.kutu(0, 19);
            d.setStroke(Ui.dp(3), sec ? Ui.mavi : 0);
            f.setBackground(d);
            Ui.ic(f, 5, 5, 5, 5);
            ImageView r = new ImageView(a);
            r.setScaleType(ImageView.ScaleType.CENTER_CROP);
            r.setBackground(Ui.kutu(Ui.kart, 14));
            r.setClipToOutline(true);
            f.addView(r, new FrameLayout.LayoutParams(-1, -1));
            o.addView(f, Ui.lp(-1, 190));
            o.addView(Ui.tek(Ui.ortala(Ui.yazi(a, Dil.c(no < 0 ? "Fotoğraf Seç" : Duvar.ADLAR[no]), 13, Ui.R, sec ? Ui.mavi : Ui.yazi))), Ui.lp(-1, -2, 0, 5, 0, 0));
            if (no >= 0) {
                new Thread(() -> { Bitmap z = Duvar.uret(no, 216, 380); a.runOnUiThread(() -> r.setImageBitmap(z)); }).start();
                o.setOnClickListener(v -> { Duvar.sec(no); a.gorunumDegisti(); doldur(); });
            } else {
                if (Duvar.kendi().exists()) r.setImageBitmap(Duvar.kirp(Duvar.kendi(), 216, 380)); else { r.setScaleType(ImageView.ScaleType.CENTER); r.setImageDrawable(new Simge("photo", 32, Ui.mavi)); }
                o.setOnClickListener(v -> a.iste(new Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType("image/*"), (kod, i) -> { if (i != null && i.getData() != null) Resim.duvarYap(a, i.getData(), this::doldur); }));
            }
            o.setContentDescription(Dil.c(no < 0 ? "Fotoğraf Seç" : Duvar.ADLAR[no]));
            g.addView(Ui.solan(o, 0.6f), new ViewGroup.LayoutParams(w, -2));
        }
        l.addView(g);
        bosluk();
        grup(Ui.eylem(a, "Android’in Duvar Kâğıdı da Bu Olsun", Ui.mavi, this::androidDuvar));
        not("Android uygulamalarına girip çıkarken kısa süre Android’in duvar kâğıdı görünür. Aynı olursa geçişler kesintisiz olur.");
    }
    private void androidDuvar() {
        new Thread(() -> {
            Point p = new Point();
            a.getWindowManager().getDefaultDisplay().getRealSize(p);
            Bitmap b = Duvar.kendiMi() ? Duvar.kirp(Duvar.kendi(), p.x, p.y) : Duvar.uret(Duvar.no(), p.x, p.y);
            boolean ok = b != null;
            try { if (ok) WallpaperManager.getInstance(a).setBitmap(b); } catch (IOException | RuntimeException e) { ok = false; }
            boolean x = ok;
            a.runOnUiThread(() -> Ui.kisa(a, x ? "Duvar kâğıdı değişti" : "Duvar kâğıdı değiştirilemedi"));
        }).start();
    }
    private void ana() {
        bas("İkonlar");
        grup(secim("Küçük", !Ayar.acik("ikon_buyuk", false), () -> { Ayar.acikYaz("ikon_buyuk", false); a.gorunumDegisti(); doldur(); }), secim("Büyük", Ayar.acik("ikon_buyuk", false), () -> { Ayar.acikYaz("ikon_buyuk", true); a.gorunumDegisti(); doldur(); }));
        bas("Yeni İndirilen Uygulamalar");
        boolean e = Ayar.acik("yeni_ekle", true);
        grup(secim("Ana Ekrana Ekle", e, () -> { Ayar.acikYaz("yeni_ekle", true); doldur(); }), secim("Yalnızca Uygulama Arşivi", !e, () -> { Ayar.acikYaz("yeni_ekle", false); doldur(); }));
        bas("Ekran");
        grup(Ui.anahtarli(a, null, 0, "Dinamik Ada", null, Ayar.acik("ada", true), v -> { Ayar.acikYaz("ada", v); l.postDelayed(a::gorunumDegisti, 260); }),
            Ui.anahtarli(a, null, 0, "Android’in Gezinme Çubuğunu Gizle", null, Ayar.acik("tam_ekran", true), v -> { Ayar.acikYaz("tam_ekran", v); l.postDelayed(a::gorunumDegisti, 260); }));
        not("Çubuk gizliyken uygulamalardan çıkmak için ekranın altındaki çizgiyi yukarı kaydırın.");
        bas("Geçişler");
        grup(Ui.satir(a, null, 0, Dil.c("Kesintisiz Geçişler"), null, Ui.deger(a, Dil.c(Gecis.izin(a) ? "Açık" : "Kapalı")), () -> a.ac(new Intent(Settings.ACTION_MANAGE_OVERLAY_PERMISSION, Uri.parse("package:" + a.getPackageName())))));
        not("Android uygulamalarından çıkarken pencerenin ikonuna geri dönmesi için “Diğer uygulamaların üzerinde göster” izni gerekir. İzin yalnızca bu geçişte ve ekran kapanınca Kilitli Ekran’ı açmakta kullanılır.");
        boolean ana = Ev.anaMi(a);
        grup(Ui.satir(a, null, 0, Dil.c("Varsayılan Ana Ekran"), null, Ui.deger(a, ana ? "TALA-OS" : Dil.c("Başka")), ana ? () -> android(Settings.ACTION_HOME_SETTINGS) : this::anaYap));
    }
    private LinearLayout surgu(String ad, float ilk, Ui.Kayan k) {
        LinearLayout o = Ui.dikey(a), u = Ui.yatay(a);
        Ui.ic(o, 16, 10, 16, 2);
        TextView d = Ui.yazi(a, "%" + Math.round(ilk * 100), 17, Ui.R, Ui.yazi2);
        u.addView(Ui.yazi(a, Dil.c(ad), 17, Ui.R, Ui.yazi), Ui.lp(0, -2, 1));
        u.addView(d);
        o.addView(u, Ui.lp(-1, -2));
        Ui.Kaydirici s = new Ui.Kaydirici(a, ilk, Ui.mavi, (v, b) -> { d.setText("%" + Math.round(v * 100)); k.oldu(v, b); });
        s.setContentDescription(Dil.c(ad));
        o.addView(s, Ui.lp(-1, 44));
        return o;
    }
    private void cam() {
        FrameLayout f = new FrameLayout(a);
        f.setBackground(Ui.kutu(Ui.kart, 14));
        f.setClipToOutline(true);
        SiviCam.Ornek o = new SiviCam.Ornek(a);
        f.addView(o);
        l.addView(f, Ui.lp(-1, -2));
        bosluk();
        not("Camı parmağınızla gezdirin.");
        grup(Ui.anahtarli(a, null, 0, "Sıvı Cam", null, SiviCam.acik, v -> { SiviCam.acik = v; SiviCam.kaydet(); o.invalidate(); l.postDelayed(() -> { a.gorunumDegisti(); doldur(); }, 260); }));
        not("Dock, arama düğmesi, klasörler, Uygulama Arşivi, Denetim Merkezi ve Bildirim Merkezi’nde kullanılır.");
        if (SiviCam.acik) {
            Runnable son = () -> { SiviCam.kaydet(); if (a instanceof Ev) ((Ev) a).camDegisti(); };
            grup(surgu("Bulanıklık", SiviCam.bul, (v, b) -> { SiviCam.bul = v; o.invalidate(); if (b) son.run(); }), surgu("Kırılma", SiviCam.kir, (v, b) -> { SiviCam.kir = v; o.invalidate(); if (b) son.run(); }),
                surgu("Parlaklık", SiviCam.par, (v, b) -> { SiviCam.par = v; o.invalidate(); if (b) son.run(); }));
            not("Bulanıklık sıfırken camın arkası tamamen net görünür.");
            grup(Ui.eylem(a, "Varsayılana Dön", Ui.mavi, () -> { SiviCam.bul = 0; SiviCam.kir = SiviCam.par = 0.6f; son.run(); doldur(); }));
        }
        grup(git_("kilit"));
    }
    private void kilit() {
        LinearLayout z = Ui.kart(a);
        z.setGravity(Gravity.CENTER_HORIZONTAL);
        Ui.ic(z, 20, 20, 20, 20);
        z.addView(SiviCam.kilitOrnek(a, Tarih.saatYalin(Calendar.getInstance()), Tarih.uzun(Calendar.getInstance())), Ui.lp(210, 330));
        l.addView(z, Ui.lp(-1, -2));
        bosluk();
        bas("Sıvı Cam");
        grup(Ui.anahtarli(a, null, 0, "Cam Saat", null, Ayar.acik("kilit_cam_saat", false), v -> { Ayar.acikYaz("kilit_cam_saat", v); l.postDelayed(this::doldur, 260); }),
            Ui.anahtarli(a, null, 0, "Cam Düğmeler ve Bildirimler", null, Ayar.acik("kilit_cam", false), v -> { Ayar.acikYaz("kilit_cam", v); l.postDelayed(this::doldur, 260); }), git_("cam"));
        grup(Ui.anahtarli(a, null, 0, "Kilitli Ekran", null, Ayar.acik("kilit", true), v -> Ayar.acikYaz("kilit", v)));
        grup(Ui.satir(a, null, 0, Dil.c("Kilitli Ekran İletisi"), null, Ui.deger(a, Ayar.metin("lockmsg", Dil.c("Yok"))), () -> Ui.girdi(a, "Kilitli Ekran İletisi", "İleti", Ayar.metin("lockmsg", ""), "Kaydet", t -> { Ayar.yaz("lockmsg", t.length() > 63 ? t.substring(0, 63) : t); doldur(); })),
            Ayar.metin("lockmsg", "").isEmpty() ? null : Ui.eylem(a, "İletiyi Kaldır", Ui.kirmizi, () -> { Ayar.yaz("lockmsg", ""); doldur(); }));
        grup(dis("Ekran Kilidi ve Parola", Settings.ACTION_SECURITY_SETTINGS));
    }
    private void bildirim() {
        boolean v = Bildirimler.izin(a);
        if (Bildirimler.var(a)) { grup(Ui.satir(a, null, 0, Dil.c("Bildirim Erişimi"), null, Ui.deger(a, Dil.c(v ? "Açık" : "Kapalı")), () -> android(Settings.ACTION_NOTIFICATION_LISTENER_SETTINGS)));
        not("Açıkken bildirimleriniz Bildirim Merkezi’nde ve ikonlardaki rozetlerde görünür."); }
        grup(Ui.satir(a, null, 0, Dil.c("Alarm ve Anımsatıcı Uyarıları"), null, null, () -> a.ac(new Intent(Settings.ACTION_APP_NOTIFICATION_SETTINGS).putExtra(Settings.EXTRA_APP_PACKAGE, a.getPackageName()))), dis("Uygulamaların Bildirimleri", "android.settings.ALL_APPS_NOTIFICATION_SETTINGS"));
    }
    private View sesli(String ad, int akis) {
        AudioManager m = a.getSystemService(AudioManager.class);
        int en = Math.max(1, m.getStreamMaxVolume(akis));
        LinearLayout o = Ui.dikey(a), y = Ui.yatay(a);
        Ui.ic(o, 16, 10, 16, 2);
        o.addView(Ui.yazi(a, Dil.c(ad), 17, Ui.R, Ui.yazi));
        y.addView(Ui.simge(a, "speaker", 15, Ui.gri), Ui.lp(20, 20, 0, 0, 6, 0));
        y.addView(new Ui.Kaydirici(a, (float) m.getStreamVolume(akis) / en, Ui.mavi, (v, b) -> { try { m.setStreamVolume(akis, Math.round(v * en), b && akis != AudioManager.STREAM_MUSIC ? AudioManager.FLAG_PLAY_SOUND : 0); } catch (SecurityException e) { if (b) android(Settings.ACTION_NOTIFICATION_POLICY_ACCESS_SETTINGS); } }), Ui.lp(0, -2, 1));
        o.addView(y);
        return o;
    }
    private void ses() {
        bas("Ses Düzeyi");
        grup(sesli("Zil Sesi ve Uyarılar", AudioManager.STREAM_RING), sesli("Ortam", AudioManager.STREAM_MUSIC), sesli("Alarm", AudioManager.STREAM_ALARM));
        grup(dis("Zil Sesi ve Titreşim", Settings.ACTION_SOUND_SETTINGS));
    }
    private void dil() {
        bas("Telefon Dili");
        View[] v = new View[Dil.KOD.length];
        for (int i = 0; i < v.length; i++) { int n = i; v[i] = Ui.satir(a, null, 0, Dil.AD[i], null, Dil.no == i ? Ui.simge(a, "check", 17, Ui.mavi) : new View(a), () -> { Ayar.yaz("dil", n); a.gorunumDegisti(); }); }
        grup(v);
        not("Türkçe ve İngilizce eksiksizdir; öteki dillerde çevrilmemiş metinler İngilizce görünür.");
    }
    private void tarih() {
        grup(Ui.anahtarli(a, null, 0, "24 Saat Biçimi", null, Ayar.h24(), v -> Ayar.yaz("h24", v ? 1 : 0)), Ui.anahtarli(a, null, 0, "Hafta Pazar Günü Başlasın", null, Ayar.sayi("weekstart", 0) == 1, v -> Ayar.yaz("weekstart", v ? 1 : 0)));
        grup(Ui.satir(a, null, 0, Dil.c("Saat Dilimi"), null, Ui.deger(a, TimeZone.getDefault().getDisplayName(Dil.yerel())), () -> android(Settings.ACTION_DATE_SETTINGS)));
    }
    private void hakkinda() {
        android.app.ActivityManager.MemoryInfo m = new android.app.ActivityManager.MemoryInfo();
        a.getSystemService(android.app.ActivityManager.class).getMemoryInfo(m);
        String cip = Build.VERSION.SDK_INT >= 31 ? Build.SOC_MANUFACTURER + " " + Build.SOC_MODEL : Build.HARDWARE, ad = Settings.Global.getString(a.getContentResolver(), "device_name");
        grup(bilgi("Ad", ad == null ? Build.MODEL : ad), bilgi("TALA-OS Sürümü", Tala.SURUM), bilgi("Android Sürümü", Build.VERSION.RELEASE), bilgi("Model", Build.MANUFACTURER + " " + Build.MODEL), bilgi("İşlemci", cip));
        int foto = 0;
        grup(bilgi("Uygulamalar", "" + Uygulamalar.liste.size()), bilgi("Toplam Kapasite", Dosya.boy(Dosya.kok.getTotalSpace())), bilgi("Kullanılabilir", Dosya.boy(Dosya.kok.getUsableSpace())), bilgi("Bellek", Dosya.boy(m.totalMem)), bilgi("Çekirdek", System.getProperty("os.version", "")));
        not("TALA-OS, Android’in üzerinde çalışan bir ana ekran ve uygulama takımıdır; Android’in kendisini değiştirmez.\n\nYazı tipi: PT Mono (ParaType Free Font License). Hava verileri: Open-Meteo.com (CC BY 4.0).\n\nTALA-OS bağımsız bir projedir; Apple, Google ya da Samsung ile ilişkisi yoktur.");
    }
}
