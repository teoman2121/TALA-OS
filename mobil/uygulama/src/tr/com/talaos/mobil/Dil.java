package tr.com.talaos.mobil;

import android.content.Context;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.util.*;

/** Metinler kodda Türkçedir; karşılıkları masaüstünün çeviri dosyalarından okunur (tools/dil/*.tsv). Çevirisi olmayan metin İngilizce görünür. */
final class Dil {
    static final String[] KOD = {"tr", "en", "de", "fr", "es", "it", "pt", "nl", "pl", "ru", "uk", "el", "ar", "fa", "hi", "zh", "ja", "ko", "id", "vi", "az"};
    static final String[] AD = {"Türkçe", "English", "Deutsch", "Français", "Español", "Italiano", "Português", "Nederlands", "Polski", "Русский", "Українська",
        "Ελληνικά", "العربية", "فارسی", "हिन्दी", "中文", "日本語", "한국어", "Indonesia", "Tiếng Việt", "Azərbaycan"};
    static int no;
    private static int yuklu = -1;
    private static final HashMap<String, String> en = new HashMap<>(), secili = new HashMap<>();
    private Dil() {}

    static int telefonun() {
        String k = Locale.getDefault().getLanguage();
        if (k.equals("in")) k = "id";
        for (int i = 0; i < KOD.length; i++) if (KOD[i].equals(k)) return i;
        return 1;
    }
    static void uygula(Context c) {
        no = Math.max(0, Math.min(KOD.length - 1, Ayar.sayi("dil", telefonun())));
        if (no == yuklu) return;
        yuklu = no;
        secili.clear();
        if (no > 0 && en.isEmpty()) { yukle(c, "en", en); yukle(c, "en-mobil", en); }
        if (no > 1) yukle(c, KOD[no], secili);
    }
    private static void yukle(Context c, String ad, Map<String, String> m) {
        try (BufferedReader r = new BufferedReader(new InputStreamReader(c.getAssets().open("dil/" + ad + ".tsv"), StandardCharsets.UTF_8))) {
            for (String s; (s = r.readLine()) != null;) {
                int i = s.indexOf('\t');
                if (i > 0) m.put(coz(s.substring(0, i)), coz(s.substring(i + 1)));
            }
        } catch (IOException ignored) { }
    }
    private static String coz(String s) { return s.replace("\\n", "\n").replace("\\\"", "\"").replace("\\\\", "\\"); }
    static String c(String s) {
        if (no == 0) return s;
        String v = secili.get(s);
        return v != null || (v = en.get(s)) != null ? v : s;
    }
    static String f(String s, Object... a) { return String.format(yerel(), c(s), a); }
    /** Türkçede %80, öteki dillerde 80% */
    static String yuzde(long n) { return no == 0 ? "%" + n : n + "%"; }
    static Locale yerel() { return new Locale(KOD[no]); }
    static boolean sagdan() { return no == 12 || no == 13; }
}
