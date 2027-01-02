package tr.com.talaos.mobil;

import android.content.Context;
import android.content.SharedPreferences;
import java.io.File;
import java.util.*;

/**
 * Ortak ayarlar masaüstünün dosyasında (TALA/SETTINGS.TXT, anahtar=değer) durur; Masaüstü kipi aynı adı, dili, görünümü kullanır.
 * Yalnızca telefona özgü olanlar SharedPreferences'tadır.
 */
final class Ayar {
    static SharedPreferences yerel;
    private static final LinkedHashMap<String, String> m = new LinkedHashMap<>();
    private static long okunan;
    private Ayar() {}

    static File dosya() { return Dosya.tala("SETTINGS.TXT"); }
    static void hazirla(Context c) {
        yerel = c.getSharedPreferences("mobil", Context.MODE_PRIVATE);
        oku();
    }
    /** Masaüstü kipi dosyayı değiştirmiş olabilir */
    static boolean oku() {
        long t = dosya().lastModified();
        if (t == okunan && okunan != 0) return false;
        okunan = t;
        m.clear();
        for (String s : Dosya.oku(dosya()).split("\n")) {
            int i = s.indexOf('=');
            if (i > 0) m.put(s.substring(0, i), s.substring(i + 1));
        }
        return true;
    }
    static boolean ilk() { return !"1".equals(m.get("kurulum")); }
    static int sayi(String k, int yok) {
        try { return Integer.parseInt(m.getOrDefault(k, "" + yok)); } catch (NumberFormatException e) { return yok; }
    }
    static String metin(String k, String yok) { String s = m.get(k); return s == null || s.isEmpty() ? yok : s; }
    static void yaz(Object... kv) {
        oku();
        for (int i = 0; i + 1 < kv.length; i += 2) m.put((String) kv[i], String.valueOf(kv[i + 1]).replace("\n", " "));
        StringBuilder b = new StringBuilder();
        m.forEach((k, v) -> b.append(k).append('=').append(v).append('\n'));
        Dosya.yaz(dosya(), b.toString());
        okunan = dosya().lastModified();
    }
    static boolean acik(String k, boolean yok) { return yerel.getBoolean(k, yok); }
    /** adı bilerek farklı: acik(k, boolean) okur, aynı adla yazmak sessizce okumaya dönüşüyordu */
    static void acikYaz(String k, boolean v) { yerel.edit().putBoolean(k, v).apply(); }

    static boolean koyu() {
        if (sayi("autodark", 0) == 1) { int h = Calendar.getInstance().get(Calendar.HOUR_OF_DAY); return h >= 19 || h < 7; }
        return sayi("dark", 0) == 1;
    }
    static boolean h24() { return sayi("h24", 1) == 1; }
    static String ad() { return metin("user", Dil.c("Kullanıcı")); }
}
