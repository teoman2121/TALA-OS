package tr.com.talaos.mobil;

import java.util.*;

/** Ay ve gün adları: masaüstünün çevirilerinden */
final class Tarih {
    static final String[] AY = {"Ocak", "Şubat", "Mart", "Nisan", "Mayıs", "Haziran", "Temmuz", "Ağustos", "Eylül", "Ekim", "Kasım", "Aralık"};
    static final String[] AY_K = {"Oca", "Şub", "Mar", "Nis", "May", "Haz", "Tem", "Ağu", "Eyl", "Eki", "Kas", "Ara"};
    static final String[] GUN = {"Pazartesi", "Salı", "Çarşamba", "Perşembe", "Cuma", "Cumartesi", "Pazar"};
    static final String[] GUN_K = {"Pzt", "Sal", "Çar", "Per", "Cum", "Cmt", "Paz"};
    private Tarih() {}
    static String ay(int i) { return Dil.c(AY[i]); }
    static String ayKisa(int i) { return Dil.no == 0 ? AY_K[i] : Dil.c("ay:" + (i + 1)); }
    static String gun(int i) { return Dil.c(GUN[i]); }
    static String gunKisa(int i) { return Dil.no == 0 ? GUN_K[i] : Dil.c("gun:" + (i + 1)); }
    /** 0 = Pazartesi */
    static int haftaGunu(Calendar c) { return (c.get(Calendar.DAY_OF_WEEK) + 5) % 7; }
    static int ayUzunlugu(int y, int a) { return new GregorianCalendar(y, a, 1).getActualMaximum(Calendar.DAY_OF_MONTH); }
    static String uzun(Calendar c) { return c.get(Calendar.DAY_OF_MONTH) + " " + ay(c.get(Calendar.MONTH)) + " " + gun(haftaGunu(c)); }
    static String saat(int s, int d) {
        if (Ayar.h24()) return String.format(Locale.ROOT, "%02d:%02d", s, d);
        return String.format(Locale.ROOT, "%d:%02d %s", s % 12 == 0 ? 12 : s % 12, d, Dil.c(s < 12 ? "ÖÖ" : "ÖS"));
    }
    /** kilitli ekrandaki büyük saat: ÖÖ/ÖS yazılmaz */
    static String saatYalin(Calendar c) { int s = c.get(Calendar.HOUR_OF_DAY), d = c.get(Calendar.MINUTE); return Ayar.h24() ? String.format(Locale.ROOT, "%02d:%02d", s, d) : String.format(Locale.ROOT, "%d:%02d", s % 12 == 0 ? 12 : s % 12, d); }
    /** "şimdi", "5 dk önce", "2 sa önce" */
    static String once(long t) { long d = Math.max(0, System.currentTimeMillis() - t) / 60000; return d < 1 ? Dil.c("şimdi") : d < 60 ? Dil.f("%d dk önce", d) : d < 1440 ? Dil.f("%d sa önce", d / 60) : kisa(t); }
    static String saat(Calendar c) { return saat(c.get(Calendar.HOUR_OF_DAY), c.get(Calendar.MINUTE)); }
    static String kisa(long t) {
        Calendar c = Calendar.getInstance(), n = Calendar.getInstance();
        c.setTimeInMillis(t);
        if (c.get(Calendar.YEAR) == n.get(Calendar.YEAR) && c.get(Calendar.DAY_OF_YEAR) == n.get(Calendar.DAY_OF_YEAR)) return saat(c);
        return c.get(Calendar.DAY_OF_MONTH) + " " + ayKisa(c.get(Calendar.MONTH)) + (c.get(Calendar.YEAR) == n.get(Calendar.YEAR) ? "" : " " + c.get(Calendar.YEAR));
    }
}
