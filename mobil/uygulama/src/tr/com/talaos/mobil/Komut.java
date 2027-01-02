package tr.com.talaos.mobil;

import android.content.*;
import android.hardware.camera2.*;
import android.media.AudioManager;
import android.net.Uri;
import android.view.KeyEvent;
import java.io.File;
import java.text.SimpleDateFormat;
import java.util.*;
import java.util.regex.*;

/** Asistanın telefonda yapabildiği işler. Söylenen cümle bunlardan birine uyarsa yapay zekâya sorulmadan hemen yapılır. */
final class Komut {
    /** yanit: ekrana; soz: sese (rakamların okunuşu farklıysa) */
    final String yanit, soz;
    final Runnable is;
    private Komut(String yanit, String soz, Runnable is) { this.yanit = yanit; this.soz = soz == null ? yanit : soz; this.is = is; }
    private static final Locale TR = new Locale("tr");
    private static final String[] B = {"sıfır", "bir", "iki", "üç", "dört", "beş", "altı", "yedi", "sekiz", "dokuz"}, O = {"", "on", "yirmi", "otuz", "kırk", "elli", "altmış", "yetmiş", "seksen", "doksan"};

    /** "on beş", "15", "yediye", "sekiz'de" -> sayı; sayı değilse -1. u[0]: kaç sözcük kullanıldı */
    private static int sayi(String[] w, int i, int[] u) {
        u[0] = 0;
        if (i >= w.length) return -1;
        Matcher m = Pattern.compile("(\\d{1,4})(?:'?\\p{L}{0,4})?").matcher(w[i]);
        if (m.matches()) { u[0] = 1; return Integer.parseInt(m.group(1)); }
        int top = -1;
        for (; i < w.length; i++) {
            int v = -1;
            for (int k = 1; k < 10 && v < 0; k++) if (uyar(w[i], O[k])) v = k * 10;
            for (int k = 0; k < 10 && v < 0; k++) if (uyar(w[i], B[k])) v = k;
            if (v < 0 || v >= 10 && top >= 0 || v < 10 && top >= 0 && top % 10 != 0) break;
            top = Math.max(top, 0) + v;
            u[0]++;
            if (v < 10) break;
        }
        return top;
    }
    private static boolean uyar(String w, String k) { if (w.equals(k)) return true; String g = k.equals("dört") ? "dörd" : k; return w.startsWith(g) && w.length() - g.length() <= 4 && w.substring(g.length()).matches("'?(?:[yn]?[aeıiuü]|[dt][ae]|[dt][ae]n|[iıuü]n)"); }
    /** cümledeki saat: {saat, dakika}; yoksa null */
    private static int[] saat(String s) {
        boolean ogledenSonra = s.matches(".*\\b(akşam|öğleden sonra|ikindi)\\b.*"), gece = s.contains("gece");
        Matcher m = Pattern.compile("(\\d{1,2})[:.](\\d{2})").matcher(s);
        int h = -1, d = 0;
        if (m.find()) { h = Integer.parseInt(m.group(1)); d = Integer.parseInt(m.group(2)); }
        else {
            String[] w = s.split(" ");
            int[] u = {0};
            for (int i = 0; i < w.length && h < 0; i++) {
                int x = sayi(w, i, u);
                if (x < 0 || x > 23) continue;
                int j = i + u[0];
                if (j < w.length && w[j].matches("(dakika|saniye|gün|hafta|ay|yıl|tane|kilo|litre).*")) { i = j; continue; }
                h = x;
                if (j < w.length && w[j].startsWith("buçu")) d = 30;
                else { int y = sayi(w, j, u); if (y >= 0 && y < 60) d = y; }
            }
        }
        if (h < 0 || h > 23 || d > 59) return null;
        if (ogledenSonra && h < 12) h += 12;
        if (gece && h == 12) h = 0;
        return new int[]{h, d};
    }
    private static String sd(int[] z) { return String.format(Locale.ROOT, "%02d.%02d", z[0], z[1]); }
    private static String sdSoz(int[] z) { return z[0] + (z[1] == 0 ? "" : " " + z[1]); }
    private static boolean gecti(int[] z) { Calendar c = Calendar.getInstance(); return z[0] * 60 + z[1] <= c.get(Calendar.HOUR_OF_DAY) * 60 + c.get(Calendar.MINUTE); }

    static Komut bul(Asistan a, String ham) {
        String s = ham.toLowerCase(TR).replace('’', '\'').replaceAll("[!?,;\"“”]", " ").replaceAll("\\.(?!\\d)", " ").replaceAll("\\s+", " ").trim().replaceAll("^(hey |merhaba )?(tala|asistan) ", "").replaceAll(" (lütfen|misin|mısın|musun|bana)$", "");
        String[] w = s.split(" ");
        AudioManager ses = a.getSystemService(AudioManager.class);
        Matcher m;

        /* saat ve tarih */
        if (s.matches("(şu an |şimdi )?saat(in)? kaç.*")) { Calendar c = Calendar.getInstance(); int[] z = {c.get(Calendar.HOUR_OF_DAY), c.get(Calendar.MINUTE)}; return new Komut("Saat " + sd(z) + ".", "Saat " + sdSoz(z) + ".", null); }
        if (s.matches("(bugün )?(günlerden ne|ayın kaçı|hangi gün|tarih ne).*")) return new Komut("Bugün " + new SimpleDateFormat("d MMMM yyyy, EEEE", TR).format(new Date()) + ".", null, null);

        /* sayaç */
        if (s.contains("sayaç") || s.contains("sayac") || s.contains("geri say")) {
            if (s.matches(".*(iptal|durdur|kapat|sil).*")) return new Komut("Sayacı durdurdum.", null, () -> { Ayar.yerel.edit().remove("sayac_bitis").remove("sayac_kalan").apply(); a.getSystemService(android.app.AlarmManager.class).cancel(Alici.sayac(a)); });
            long sn = 0;
            StringBuilder ad = new StringBuilder();
            int[] u = {0};
            for (int i = 0; i < w.length; i++) {
                int x = sayi(w, i, u), j = i + u[0];
                boolean yarim = w[i].equals("yarım");
                if (yarim) { x = 0; j = i + 1; }
                if (x < 0) continue;
                boolean bucuk = j < w.length && w[j].startsWith("buçu");
                if (bucuk) j++;
                if (j >= w.length) break;
                int k = w[j].startsWith("saniye") ? 1 : w[j].startsWith("dakika") ? 60 : w[j].startsWith("saat") ? 3600 : 0;
                if (k == 0) continue;
                sn += (long) x * k + (bucuk || yarim ? k / 2 : 0);
                ad.append(ad.length() > 0 ? " " : "").append(yarim ? "yarım" : "" + x).append(bucuk ? " buçuk" : "").append(k == 1 ? " saniye" : k == 60 ? " dakika" : " saat");
                i = j;
            }
            if (sn < 1 || sn > 86399) return new Komut("Sayaç için bir süre söyleyin, örneğin on dakika.", null, null);
            long ms = sn * 1000;
            ad.setCharAt(0, Character.toTitleCase(ad.charAt(0)));
            return new Komut(ad + " için sayaç kurdum.", null, () -> { long b = System.currentTimeMillis() + ms; Ayar.yerel.edit().putLong("sayac_bitis", b).putLong("sayac_toplam", ms).remove("sayac_kalan").apply(); Alici.alarmSaati(a, b, Alici.sayac(a)); });
        }
        /* alarm */
        if (s.matches(".*\\balarm.*") && s.matches(".*(kur|ekle|koy|ayarla|uyandır).*") || s.contains("uyandır")) {
            int[] z = saat(s);
            if (z == null) return new Komut("Alarm için bir saat söyleyin, örneğin yedi buçuk.", null, null);
            if (s.contains("yarın") && !gecti(z)) return new Komut("Alarm ilk gelen saatte çalar, yarın için bugünden kuramıyorum.", null, null);
            return new Komut("Alarmı " + sd(z) + " için kurdum.", "Alarmı saat " + sdSoz(z) + " için kurdum.", () -> { List<Saat.Alarm> l = Saat.alarmOku(); Saat.Alarm x = new Saat.Alarm(); x.s = z[0]; x.d = z[1]; l.add(x); Saat.alarmYaz(a, l); });
        }
        /* not ve anımsatıcı */
        m = Pattern.compile("^(?:şunu )?not (?:al|et|yaz|ekle)[: ]+(.+)$|^(.+?)(?: diye)? not (?:al|et|yaz)$").matcher(s);
        if (m.matches()) {
            String n = (m.group(1) != null ? m.group(1) : m.group(2)).trim();
            String t = n.substring(0, 1).toUpperCase(TR) + n.substring(1);
            return new Komut("Not aldım: " + t, null, () -> Dosya.yaz(Notlar.yeni(), t));
        }
        m = Pattern.compile("^(?:bana )?(.+?)(?:'?[yn]?[ıiuü])?(?: diye)? (?:hatırlat|anımsat)$|^(?:hatırlat|anımsat)[: ]+(.+)$").matcher(s.replaceAll("meyi(?= (?:diye )?(?:hatırlat|anımsat))", "mek").replaceAll("mayı(?= (?:diye )?(?:hatırlat|anımsat))", "mak"));
        if (m.matches()) {
            String n = m.group(1) != null ? m.group(1) : m.group(2);
            int[] z = n.contains("saat ") || n.matches(".*\\d[:.]\\d\\d.*") || n.matches(".*\\b(akşam|sabah|öğlen)\\b.*") ? saat(n) : null;
            if (z != null && z[0] > 0 && z[0] < 12 && gecti(z) && !n.matches(".*\\b(sabah|gece|yarın|0\\d).*")) z[0] += 12; /* öğleden sonra söylenen "beşte" 17.00'dir */
            if (z != null && n.contains("yarın") && !gecti(z)) return new Komut("Anımsatıcı ilk gelen saatte uyarır, yarın için bugünden kuramıyorum.", null, null);
            if (z != null) n = n.replaceAll("\\b(bugün|yarın|akşam|sabah|öğlen|öğleden sonra|gece)\\b", "").replaceAll("saat ", "").replaceAll("^\\s*(\\d{1,2}([:.]\\d\\d)?('?\\p{L}{1,3})?|(" + String.join("|", B) + "|on|yirmi)('?\\p{L}{1,3})?( buçukta)?)\\s+", "").trim();
            if (n.isEmpty()) return new Komut("Neyi anımsatayım?", null, null);
            String t = n.substring(0, 1).toUpperCase(TR) + n.substring(1);
            return new Komut((z == null ? "Listeye ekledim: " : sd(z) + " için anımsatıcı ekledim: ") + t, (z == null ? "Listeye ekledim: " : "Saat " + sdSoz(z) + " için anımsatıcı ekledim: ") + t, () -> {
                List<Animsatici.A> l = Animsatici.oku(); Animsatici.A x = new Animsatici.A(); x.ad = t; if (z != null) { x.saat = z[0]; x.dk = z[1]; } l.add(x); Animsatici.yaz(a, l);
            });
        }
        /* telefon */
        if (s.matches(".*(el )?feneri?n?i? .*(aç|yak|kapat|söndür).*")) {
            boolean ac = !s.matches(".*(kapat|söndür).*");
            return new Komut(ac ? "El fenerini yaktım." : "El fenerini kapattım.", null, () -> {
                CameraManager k = a.getSystemService(CameraManager.class);
                try { for (String n : k.getCameraIdList()) if (Boolean.TRUE.equals(k.getCameraCharacteristics(n).get(CameraCharacteristics.FLASH_INFO_AVAILABLE))) { k.setTorchMode(n, ac); return; } } catch (CameraAccessException | RuntimeException ignored) { }
                a.olmadi("El feneri şu anda kullanılamıyor.");
            });
        }
        if (s.matches("ses(i|ini)? .*(aç|yükselt|artır|kıs|azalt|kapat).*")) {
            boolean art = s.matches(".*(aç|yükselt|artır).*"), kapat = s.contains("kapat");
            return new Komut(kapat ? "Sesi kapattım." : art ? "Sesi açtım." : "Sesi kıstım.", null, () -> { int en = ses.getStreamMaxVolume(AudioManager.STREAM_MUSIC), v = ses.getStreamVolume(AudioManager.STREAM_MUSIC); ses.setStreamVolume(AudioManager.STREAM_MUSIC, kapat ? 0 : Math.max(0, Math.min(en, v + (art ? 1 : -1) * Math.max(1, en / 5))), 0); });
        }
        if (s.matches(".*(müzi|şarkı|parça).*(durdur|duraklat|devam|çal|sonraki|geç|önceki).*|(sonraki|önceki) (şarkı|parça).*")) {
            int k = s.matches(".*(sonraki|geç).*") ? KeyEvent.KEYCODE_MEDIA_NEXT : s.contains("önceki") ? KeyEvent.KEYCODE_MEDIA_PREVIOUS : s.matches(".*(durdur|duraklat).*") ? KeyEvent.KEYCODE_MEDIA_PAUSE : KeyEvent.KEYCODE_MEDIA_PLAY;
            return new Komut("Tamam.", null, () -> { ses.dispatchMediaKeyEvent(new KeyEvent(KeyEvent.ACTION_DOWN, k)); ses.dispatchMediaKeyEvent(new KeyEvent(KeyEvent.ACTION_UP, k)); });
        }
        /* hava */
        if (s.matches(".*\\bhava(lar)?( durumu)?\\b.*(nasıl|kaç derece|durumu|söyle).*|.*kaç derece.*")) {
            if (s.matches(".*(yarın|hafta).*")) return ac(a, "hava", "Tahmini açıyorum.");
            List<Hava.Yer> l = Hava.yerler();
            if (l.isEmpty() || l.get(0).v == null) return ac(a, "hava", "Önce Hava Durumu'nda bir şehir seçin.");
            Hava.Yer y = l.get(0);
            long t = Math.round(y.v.t), u = Math.round(y.v.gy[0]), e = Math.round(y.v.gd[0]);
            String d = Hava.durum(y.v.kod).toLowerCase(TR);
            return new Komut(y.ad + ": " + t + "°, " + d + ". En yüksek " + u + "°, en düşük " + e + "°.", y.ad + " " + eksi(t) + " derece, " + d + ". En yüksek " + eksi(u) + ", en düşük " + eksi(e) + " derece.", null);
        }
        /* internette ara */
        m = Pattern.compile("^(?:internette|web'?de|google'?da) (.+?)(?:'?[yn]?[ıiuü])? (?:ara|bul|arat)$").matcher(s);
        if (m.matches()) { String q = m.group(1); return new Komut("İnternette arıyorum: " + q, null, () -> a.git(new Intent(Intent.ACTION_VIEW, Uri.parse("https://duckduckgo.com/?q=" + Uri.encode(q))))); }
        /* uygulama aç */
        m = Pattern.compile("^(.+?)(?: uygulamasını| uygulamayı)? (?:aç|açar|açsana|başlat|göster)$").matcher(s);
        if (m.matches()) {
            String q = Ui.duz(m.group(1)).replace("'", "");
            if (q.matches("internet.*|tarayici.*")) q = "tarayici";
            Uygulamalar.U en = null;
            int boy = 0;
            for (Uygulamalar.U u : Uygulamalar.liste) for (String n : new String[]{Ui.duz(u.ad()), Ui.duz(u.ad)}) {
                n = n.replace("'", "");
                if (n.length() < 2 || n.length() <= boy) continue;
                String yum = n.endsWith("k") ? n.substring(0, n.length() - 1) + "g" : n;
                for (String k : new String[]{n, yum}) if (q.startsWith(k) && q.substring(k.length()).matches("(?:[yns]?[ieu](?:n[ieu])?)?")) { en = u; boy = n.length(); }
            }
            if (en != null) return ac(a, en.kimlik, en.ad() + " açılıyor.");
        }
        return null;
    }
    /** yapay zekânın çağırdığı araç: {"name": ..., "arguments": {...}} */
    static Komut arac(Asistan a, String j) {
        try {
            org.json.JSONObject o = new org.json.JSONObject(j), g = o.optJSONObject("arguments");
            if (g == null) g = new org.json.JSONObject();
            switch (o.optString("name")) {
                case "sayac_kur": { double d = g.optDouble("dakika", 0); long sn = Math.round(d * 60); return bul(a, (sn >= 3600 ? sn / 3600 + " saat " : "") + (sn % 3600 >= 60 ? sn % 3600 / 60 + " dakika " : "") + (sn % 60 > 0 ? sn % 60 + " saniye " : "") + "sayaç kur"); }
                case "sayac_durdur": return bul(a, "sayacı durdur");
                case "alarm_kur": return bul(a, g.optString("saat") + " alarm kur");
                case "animsat": { String z = g.optString("saat"), n = g.optString("is"); return bul(a, (z.matches("\\d{1,2}[:.]\\d\\d") ? "hatırlat: saat " + z + " " : "hatırlat: ") + n); }
                case "not_al": return bul(a, "not al " + g.optString("metin"));
                case "uygulama_ac": { Komut k = bul(a, esad(g.optString("ad")) + " aç"); return k != null ? k : new Komut(g.optString("ad") + " bu telefonda yüklü değil.", null, null); }
                case "fener": return bul(a, g.optString("durum").equals("kapat") ? "el fenerini kapat" : "el fenerini aç");
                case "ses_duzeyi": return bul(a, "sesi " + (g.optString("yon").equals("azalt") ? "kıs" : g.optString("yon").equals("kapat") ? "kapat" : "yükselt"));
                case "muzik": { String i = g.optString("islem"); if (i.equals("artir") || i.equals("azalt")) return bul(a, i.equals("artir") ? "sesi yükselt" : "sesi kıs"); return bul(a, i.equals("durdur") ? "müziği durdur" : i.equals("sonraki") ? "sonraki şarkı" : i.equals("onceki") ? "önceki şarkı" : "müziği çal"); }
                case "hava_durumu": return bul(a, "hava durumu nasıl");
                case "saat_tarih": return bul(a, g.optString("hangisi").equals("tarih") ? "günlerden ne" : "saat kaç");
                case "internette_ara": return bul(a, "internette " + g.optString("sorgu") + " ara");
                case "hesapla": { Double x = hesapla(g.optString("islem")); if (x == null) return new Komut("Bu işlemi hesaplayamadım.", null, null); String y = new java.text.DecimalFormat("#,##0.######", new java.text.DecimalFormatSymbols(TR)).format(x); String g1 = g.optString("islem").replace("**", "^").replaceAll("\\s*([*x×])\\s*", " × ").replaceAll("\\s*/\\s*", " ÷ "); return new Komut(g1 + " = " + y, y, null); } /* işlem de görünür: yanlış duyduysa anlaşılır */
                default: return null;
            }
        } catch (org.json.JSONException | RuntimeException e) { return null; }
    }
    private static String esad(String s) { String k = Ui.duz(s); return k.startsWith("hesap") ? "hesap makinesi" : k.startsWith("galeri") || k.startsWith("foto") || k.startsWith("resim") ? "fotoğraflar" : k.startsWith("mesaj") || k.equals("sms") ? "mesajlar" : k.contains("alarm") ? "saat" : k.contains("rehber") ? "kişiler" : k.contains("e-posta") || k.contains("eposta") ? "mail" : s; }
    /** + - * / ^ % ve parantez; geçersizse null */
    static Double hesapla(String s) {
        String t = s.replace('×', '*').replace('x', '*').replace('÷', '/').replace(':', '/').replace("²", "^2").replaceAll("(?<=\\d),(?=\\d)", ".").replaceAll("[\\s=?]", "");
        if (t.isEmpty() || t.length() > 120 || !t.matches("[-+*/^%().\\d]+")) return null;
        try {
            int[] i = {0};
            double x = topla(t, i);
            return i[0] == t.length() && !Double.isNaN(x) && !Double.isInfinite(x) ? x : null;
        } catch (RuntimeException e) { return null; }
    }
    private static double topla(String t, int[] i) { double x = carp(t, i); while (i[0] < t.length() && (t.charAt(i[0]) == '+' || t.charAt(i[0]) == '-')) { boolean a = t.charAt(i[0]++) == '+'; double y = carp(t, i); x = a ? x + y : x - y; } return x; }
    private static double carp(String t, int[] i) { double x = us(t, i); while (i[0] < t.length() && (t.charAt(i[0]) == '*' || t.charAt(i[0]) == '/')) { boolean a = t.charAt(i[0]++) == '*'; double y = us(t, i); x = a ? x * y : x / y; } return x; }
    private static double us(String t, int[] i) { double x = tek(t, i); if (i[0] < t.length() && t.charAt(i[0]) == '^') { i[0]++; x = Math.pow(x, us(t, i)); } return x; }
    private static double tek(String t, int[] i) {
        if (t.charAt(i[0]) == '-') { i[0]++; return -us(t, i); }
        double x;
        if (t.charAt(i[0]) == '(') { i[0]++; x = topla(t, i); if (t.charAt(i[0]++) != ')') throw new IllegalArgumentException(); }
        else { int b = i[0]; while (i[0] < t.length() && (Character.isDigit(t.charAt(i[0])) || t.charAt(i[0]) == '.')) i[0]++; x = Double.parseDouble(t.substring(b, i[0])); }
        if (i[0] < t.length() && t.charAt(i[0]) == '%') { i[0]++; x /= 100; }
        return x;
    }
    private static String eksi(long x) { return x < 0 ? "eksi " + -x : "" + x; }
    private static Komut ac(Asistan a, String kimlik, String yanit) { return new Komut(yanit, null, () -> a.uygulama(kimlik)); }
}
