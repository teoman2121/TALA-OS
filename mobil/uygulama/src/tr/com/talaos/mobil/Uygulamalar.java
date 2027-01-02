package tr.com.talaos.mobil;

import android.content.*;
import android.content.pm.*;
import android.content.res.Resources;
import android.graphics.Rect;
import android.graphics.drawable.*;
import android.net.Uri;
import android.os.*;
import android.provider.*;
import android.telecom.TelecomManager;
import android.util.TypedValue;
import java.util.*;

/** Kendi uygulamalarımız ve telefonda yüklü Android uygulamaları tek listede */
final class Uygulamalar {
    static final class U {
        String kimlik, ad, paket, grup = "Diğer";
        ComponentName bilesen;
        UserHandle kul;
        boolean yerli, pencere; /* pencere: ana ekranın içinde açılır */
        long kurulum;
        String ad() { return yerli ? Dil.c(ad) : ad; }
    }
    private static final String IZ = "İzlenceler", UR = "Üretkenlik ve Finans", YA = "Yaratıcılık", SO = "Sosyal";
    /** kimlik, ad, küme, p: pencere / a: Android uygulamasına kısayol */
    static final String[][] YERLI = {
        {"telefon", "Telefon", SO, "a"}, {"mesajlar", "Mesajlar", SO, "a"}, {"tarayici", "Tarayıcı", IZ, "a"}, {"muzik", "Müzik", "Eğlence", "a"}, {"kamera", "Kamera", YA, "a"},
        {"posta", "Mail", UR, "a"}, {"haritalar", "Harita", "Seyahat", "a"}, {"kisiler", "Kişiler", SO, "a"}, {"magaza", "Mağaza", IZ, "a"},
        {"fotograflar", "Fotoğraflar", YA, "p"}, {"takvim", "Takvim", UR, "p"}, {"saat", "Saat", IZ, "p"}, {"notlar", "Notlar", UR, "p"}, {"animsatici", "Anımsatıcılar", UR, "p"},
        {"hava", "Hava Durumu", IZ, "p"}, {"hesap", "Hesap Makinesi", IZ, "p"}, {"dosyalar", "Dosyalar", UR, "p"}, {"pusula", "Pusula", IZ, "p"}, {"cizim", "Çizim", YA, "p"}, {"ayarlar", "Ayarlar", IZ, "p"},
        {"metin", "Metin Düzenleyici", UR, "p"}, {"satranc", "Satranç", "Oyunlar", "p"}, {"terminal", "Terminal", IZ, "p"}, {"gorev", "Etkinlik Monitörü", IZ, "p"}, {"masa", "Masaüstü", IZ, "a"}, {"destek", "Destek", IZ, "p"}, {"asistan", "Sesli Asistan", IZ, "a"}, {"bul", "Bul", IZ, "p"}};
    static final List<U> liste = new ArrayList<>();
    static final Map<String, U> harita = new HashMap<>();
    private Uygulamalar() {}

    static void yenile(Context c) {
        List<U> l = new ArrayList<>();
        Set<ComponentName> gizli = new HashSet<>();
        for (String[] t : YERLI) {
            U u = new U();
            u.kimlik = t[0]; u.ad = t[1]; u.grup = t[2]; u.yerli = true; u.pencere = t[3].equals("p");
            if (!u.pencere && !t[0].equals("masa") && !t[0].equals("asistan")) { /* kısayolun gösterdiği Android uygulaması listede ikinci kez görünmez; rozeti kısayolda çıkar */
                Intent i = niyet(c, t[0]);
                if (i == null) continue;
                ComponentName b = i.getComponent();
                if (b != null) { gizli.add(b); u.paket = b.getPackageName(); }
            }
            l.add(u);
        }
        LauncherApps la = c.getSystemService(LauncherApps.class);
        try {
            for (UserHandle k : la.getProfiles()) for (LauncherActivityInfo i : la.getActivityList(null, k)) {
                if (i.getApplicationInfo().packageName.equals(c.getPackageName()) || gizli.contains(i.getComponentName())) continue;
                U u = new U();
                u.bilesen = i.getComponentName();
                u.paket = u.bilesen.getPackageName();
                u.kul = k;
                u.ad = String.valueOf(i.getLabel());
                u.kurulum = (i.getApplicationInfo().flags & ApplicationInfo.FLAG_SYSTEM) != 0 ? 0 : i.getFirstInstallTime();
                u.grup = grup(i.getApplicationInfo());
                u.kimlik = "a:" + u.bilesen.flattenToShortString() + (k.equals(android.os.Process.myUserHandle()) ? "" : "#" + k.hashCode());
                l.add(u);
            }
        } catch (RuntimeException ignored) { } /* profil o sırada kilitli olabilir */
        java.text.Collator s = java.text.Collator.getInstance(Dil.yerel());
        l.sort((a, b) -> s.compare(a.ad(), b.ad()));
        liste.clear();
        liste.addAll(l);
        harita.clear();
        for (U u : l) harita.put(u.kimlik, u);
    }
    private static final String[][] BILINEN = {{SO, "whatsapp|telegram|discord|messaging|facebook|instagram|twitter|snapchat|dialer|contacts|reddit|signal"}, {"Eğlence", "youtube|netflix|spotify|music|tiktok|musically|twitch|video|tv"},
        {"Oyunlar", "game|gaming|roblox|minecraft|supercell"}, {YA, "camera|photo|gallery|capcut|lightroom|editor|creative"}, {UR, "docs|drive|gmail|mail|calendar|note|office|copilot|gemini|bard|chatgpt|claude|keep|myfiles|bank|wallet|pay"},
        {"Alışveriş ve Yiyecek", "shop|amazon|trendyol|hepsiburada|getir|yemek|food"}, {"Seyahat", "maps|uber|taxi|travel"}, {"Sağlık ve Fitness", "health|fitness"}, {IZ, "clock|calculator|settings|recorder|tools|bixby|terminal|root|kernel|vpn|cloudflare|browser|chrome|find|vending|store"}};
    private static String grup(ApplicationInfo i) {
        switch (i.category) {
            case ApplicationInfo.CATEGORY_GAME: return "Oyunlar";
            case ApplicationInfo.CATEGORY_AUDIO: case ApplicationInfo.CATEGORY_VIDEO: return "Eğlence";
            case ApplicationInfo.CATEGORY_IMAGE: return YA;
            case ApplicationInfo.CATEGORY_SOCIAL: return SO;
            case ApplicationInfo.CATEGORY_NEWS: return "Bilgi ve Okuma";
            case ApplicationInfo.CATEGORY_MAPS: return "Seyahat";
            case ApplicationInfo.CATEGORY_PRODUCTIVITY: return UR;
            default: break;
        }
        for (String[] b : BILINEN) for (String s : b[1].split("\\|")) if (i.packageName.contains(s)) return b[0];
        return "Diğer";
    }
    /** Öneriler: bu telefonda ana ekrandan en çok açılanlar; yalnızca sayı tutulur */
    static int sayac(U u) { return Ayar.yerel.getInt("n:" + u.kimlik, 0); }
    static void say(U u) { Ayar.yerel.edit().putInt("n:" + u.kimlik, sayac(u) + 1).apply(); }
    static List<U> oneriler(int n) { List<U> l = new ArrayList<>(liste); l.sort((a, b) -> Integer.compare(sayac(b), sayac(a))); return new ArrayList<>(l.subList(0, Math.min(n, l.size()))); }

    private static Intent baslatan(PackageManager p, String paket) { return paket == null ? null : p.getLaunchIntentForPackage(paket); }
    private static Intent sinif(PackageManager p, String k) { Intent i = Intent.makeMainSelectorActivity(Intent.ACTION_MAIN, k); ResolveInfo r = p.resolveActivity(i, 0); if (r == null) return null; Intent b = baslatan(p, r.activityInfo.packageName); return b != null ? b : i; }
    /** kısayolun açtığı Android uygulaması; yoksa null */
    static Intent niyet(Context c, String k) {
        PackageManager p = c.getPackageManager();
        switch (k) {
            case "telefon": { TelecomManager t = c.getSystemService(TelecomManager.class); Intent i = t == null ? null : baslatan(p, t.getDefaultDialerPackage()); return i != null ? i : new Intent(Intent.ACTION_DIAL).resolveActivity(p) != null ? new Intent(Intent.ACTION_DIAL) : null; }
            case "mesajlar": { Intent i = baslatan(p, Telephony.Sms.getDefaultSmsPackage(c)); return i != null ? i : sinif(p, Intent.CATEGORY_APP_MESSAGING); }
            case "kamera": { ResolveInfo r = p.resolveActivity(new Intent(MediaStore.INTENT_ACTION_STILL_IMAGE_CAMERA), 0); if (r == null) return null; Intent b = baslatan(p, r.activityInfo.packageName); return b != null ? b : new Intent(MediaStore.INTENT_ACTION_STILL_IMAGE_CAMERA); }
            case "tarayici": { ResolveInfo r = p.resolveActivity(new Intent(Intent.ACTION_VIEW, Uri.parse("https://example.com")), PackageManager.MATCH_DEFAULT_ONLY); Intent i = r == null ? null : baslatan(p, r.activityInfo.packageName); return i != null ? i : sinif(p, Intent.CATEGORY_APP_BROWSER); }
            case "muzik": return sinif(p, Intent.CATEGORY_APP_MUSIC);
            case "posta": return sinif(p, Intent.CATEGORY_APP_EMAIL);
            case "haritalar": return sinif(p, Intent.CATEGORY_APP_MAPS);
            case "kisiler": return sinif(p, Intent.CATEGORY_APP_CONTACTS);
            case "magaza": { Intent i = sinif(p, Intent.CATEGORY_APP_MARKET); if (i == null) i = baslatan(p, "com.android.vending"); return i != null ? i : baslatan(p, "org.fdroid.fdroid"); }
            case "masa": return new Intent(c, Masa.class);
            case "asistan": return new Intent(c, Asistan.class);
            default: return null;
        }
    }
    /** Android uygulamasını başlatır */
    static boolean baslat(Context c, U u, Rect yer, Bundle o) {
        try {
            if (!u.yerli) { c.getSystemService(LauncherApps.class).startMainActivity(u.bilesen, u.kul, yer, o); return true; }
            Intent i = niyet(c, u.kimlik);
            if (i != null) { i.setSourceBounds(yer); c.startActivity(i.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK), o); return true; }
        } catch (RuntimeException ignored) { }
        return false;
    }
    /** uygulamanın kendi açılış ekranının rengi: büyüyen kart bu renge döner, ardından uygulama belirir */
    static int acilisRengi(Context c, U u) {
        int yok = (c.getResources().getConfiguration().uiMode & 0x30) == 0x20 ? 0xFF000000 : 0xFFFFFFFF;
        try {
            ComponentName b = u.bilesen;
            if (b == null) { Intent i = niyet(c, u.kimlik); b = i == null ? null : i.getComponent(); }
            if (b == null) return yok;
            ActivityInfo a = c.getPackageManager().getActivityInfo(b, 0);
            Context pc = c.createPackageContext(b.getPackageName(), 0);
            Resources.Theme t = pc.getResources().newTheme();
            int id = a.getThemeResource();
            t.applyStyle(id != 0 ? id : android.R.style.Theme_DeviceDefault_DayNight, true);
            int[] at = Build.VERSION.SDK_INT >= 31 ? new int[]{android.R.attr.windowSplashScreenBackground, android.R.attr.windowBackground, android.R.attr.colorBackground} : new int[]{android.R.attr.windowBackground, android.R.attr.colorBackground};
            TypedValue v = new TypedValue();
            for (int x : at) {
                if (!t.resolveAttribute(x, v, true)) continue;
                if (v.type >= TypedValue.TYPE_FIRST_COLOR_INT && v.type <= TypedValue.TYPE_LAST_COLOR_INT) { if (v.data >>> 24 > 200) return v.data; continue; }
                if (v.resourceId == 0) continue;
                Drawable d = pc.getResources().getDrawable(v.resourceId, t);
                if (d instanceof ColorDrawable && ((ColorDrawable) d).getColor() >>> 24 > 200) return ((ColorDrawable) d).getColor();
            }
        } catch (PackageManager.NameNotFoundException | RuntimeException ignored) { }
        return yok;
    }
}
