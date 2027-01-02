package tr.com.talaos.mobil;

import android.content.Context;
import android.text.InputType;
import android.view.*;
import android.widget.*;
import java.io.*;
import java.net.*;
import java.nio.charset.StandardCharsets;
import java.security.SecureRandom;
import java.util.*;
import org.json.*;

/** TALA Hesabı: masaüstüyle aynı hesap. Dil ve görünüm gibi tercihler hesaba kaydedilir; dosyalar, notlar ve parola telefonda saklanmaz ya da gönderilmez. */
final class Hesabim extends Ekran {
    private static final String ADRES = "https://tala-os.com.tr/hesap.php?y=";
    /** masaüstüyle ortak ayarlardan telefonda karşılığı olanlar */
    private static final String[] ESIT = {"dil", "h24", "weekstart", "dark", "autodark", "contrast", "motion"};
    private LinearLayout l;
    private boolean yeni, bekle;
    @Override String ad() { return Dil.c("TALA Hesabı"); }
    @Override View kur() { l = sayfa(); Ui.ic(l, 16, 14, 16, 40); ciz(); return kaydir(l); }
    static boolean var() { return Ayar.yerel.contains("hesap_jeton"); }
    static String eposta() { return Ayar.yerel.getString("hesap_eposta", ""); }

    private void not(String s) { l.addView(Ui.not(a, s)); l.addView(new View(a), Ui.lp(1, 14)); }
    private void ciz() {
        l.removeAllViews();
        if (var()) {
            String ad = Ayar.yerel.getString("hesap_ad", "");
            List<View> v = new ArrayList<>();
            if (!ad.isEmpty()) v.add(Ui.satir(a, null, 0, Dil.c("Ad"), null, Ui.deger(a, ad), null));
            v.add(Ui.satir(a, null, 0, Dil.c("E-posta"), null, Ui.deger(a, eposta()), null));
            l.addView(Ui.grup(a, v.toArray(new View[0])));
            not("Dil, görünüm, saat biçimi ve hareket tercihleriniz hesabınıza kaydedilir; masaüstünde aynı hesapla giriş yapınca orada da geçerli olur. Dosyalarınız ve notlarınız eşitlenmez.");
            l.addView(Ui.grup(a, Ui.eylem(a, "Bu Telefonun Tercihlerini Kaydet", Ui.mavi, () -> esitle(true)), Ui.eylem(a, "Hesaptaki Tercihleri Getir", Ui.mavi, () -> esitle(false))));
            l.addView(new View(a), Ui.lp(1, 24));
            l.addView(Ui.grup(a, Ui.satir(a, "haritaigne", 0xFFE0703C, Dil.c("Bul"), null, Ui.deger(a, Dil.c(Bul.acik() ? "Açık" : "Kapalı")), () -> git(new Bul()))));
            l.addView(new View(a), Ui.lp(1, 24));
            l.addView(Ui.grup(a, Ui.eylem(a, "Çıkış Yap", Ui.kirmizi, () -> Ui.sor(a, "Çıkış yapılsın mı?", "Tercihleriniz bu telefonda kalır.", "Çıkış Yap", "Vazgeç", true, this::cik))));
            return;
        }
        if (!bilet().isEmpty()) { kodCiz(); return; }
        EditText ad = Ui.alan(a, "Ad", Ayar.metin("user", "")), e = Ui.alan(a, "E-posta", eposta()), p = Ui.alan(a, "Parola", "");
        e.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_VARIATION_EMAIL_ADDRESS);
        p.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_VARIATION_PASSWORD);
        e.setAutofillHints(View.AUTOFILL_HINT_EMAIL_ADDRESS);
        p.setAutofillHints(View.AUTOFILL_HINT_PASSWORD);
        for (EditText x : new EditText[]{ad, e, p}) { x.setMinHeight(Ui.dp(46)); x.setSaveEnabled(false); }
        l.addView(yeni ? Ui.grup(a, ad, e, p) : Ui.grup(a, e, p));
        not(yeni ? "Parolanız en az 8 karakter olmalı. E-postanıza 6 haneli bir onay kodu gönderilir." : "Masaüstündeki TALA-OS’ta ya da tala-os.com.tr’de açtığınız hesabı kullanın. Güvenliğiniz için e-postanıza 6 haneli bir kod gönderilir.");
        l.addView(Ui.dugme(a, yeni ? "Hesap Oluştur" : "Giriş Yap", true, () -> gonder(ad.getText().toString().trim(), e.getText().toString().trim(), p.getText().toString())), Ui.lp(-1, 50));
        l.addView(Ui.dugme(a, yeni ? "Hesabım Var" : "Hesap Oluştur", false, () -> { yeni = !yeni; ciz(); }), Ui.lp(-1, 50, 0, 10, 0, 0));
        if (!yeni) l.addView(Ui.dugme(a, "Parolamı Unuttum", false, () -> unuttum(e.getText().toString().trim())), Ui.lp(-1, 50, 0, 10, 0, 14));
        not("Giriş yapınca bu telefona sunucumuzda gizli bir numara verilir; numarayla birlikte telefonun adı, giriş tarihi, sürüm, işlemci türü ve dil şifreli saklanır. Hesap isteğe bağlıdır.");
    }
    private interface Is { String yap() throws IOException, JSONException; }
    /** ağ işi arka planda; dönen metin boşsa başarılı */
    private void calistir(Is i, Runnable tamam) {
        if (bekle) return;
        bekle = true;
        Ui.klavye(kok, false);
        Ui.kisa(a, "Bağlanılıyor…");
        new Thread(() -> {
            String s;
            try { s = i.yap(); } catch (IOException | JSONException | RuntimeException e) { s = "Sunucuya ulaşılamadı. Bağlantınızı kontrol edin."; }
            String h = s;
            a.runOnUiThread(() -> { bekle = false; if (h.isEmpty()) tamam.run(); else { if (kodda && bilet().isEmpty()) ciz(); Ui.bildir(a, "TALA Hesabı", h); } });
        }).start();
    }
    private void gonder(String ad, String e, String p) {
        if (!e.contains("@")) { Ui.bildir(a, "TALA Hesabı", "Geçerli bir e-posta yazın."); return; }
        if (p.length() < 8) { Ui.bildir(a, "TALA Hesabı", "Parola en az 8 karakter olmalı."); return; }
        boolean y = yeni;
        oturum(() -> istek(y ? "signup" : "token", govde().put("email", e).put("username", e).put("password", p).put("ad", ad).put("ikili", "1").put("cad", Bul.ad(a)), null), e, ad);
    }
    private interface Cevap { Object[] al() throws IOException, JSONException; }
    /** giriş yanıtı: kod istendiyse kod sayfası gelir, oturum açıldıysa anahtarı saklanır */
    private void oturum(Cevap c, String e, String ad) {
        boolean[] s = {false, false}; /* kod istendi, hesapta tercih var */
        calistir(() -> {
            String h = cihaz();
            if (!h.isEmpty()) return h;
            Object[] r = c.al();
            JSONObject o = (JSONObject) r[1];
            if (o.optString("error").equals("kodeski")) biletSil();
            if ((int) r[0] != 200) return hata((int) r[0], o);
            if (o.optBoolean("ikili")) {
                Ayar.yerel.edit().putString("hesap_bilet", o.optString("bilet")).putLong("hesap_bilet_son", System.currentTimeMillis() + o.optInt("sure", 600) * 1000L).putString("hesap_bilet_eposta", e).putString("hesap_bilet_ad", ad).apply();
                s[0] = true;
                return "";
            }
            String j = o.optString("refresh_token");
            if (j.isEmpty()) return "Giriş yapılamadı. Yeniden deneyin.";
            Ayar.yerel.edit().putString("hesap_jeton", j).putString("hesap_eposta", e).putString("hesap_ad", o.optString("ad", ad)).apply();
            biletSil();
            try { s[1] = !tercih(null).isEmpty(); } catch (IOException ignored) { }
            return "";
        }, () -> {
            ciz();
            if (s[0]) return;
            if (s[1]) Uyari.sec(a, "Tercihler getirilsin mi?", "Hesabınızda kayıtlı dil ve görünüm tercihleri var.", new String[]{"Getir", "Şimdi Değil"}, -1, i -> { if (i == 0) esitle(false); bulSor(); });
            else { esitle(true); bulSor(); }
        });
    }
    private void bulSor() { if (!Bul.acik()) Ui.sor(a, "Bul açılsın mı?", "Telefonunuzu kaybederseniz hesabınızdan son konumunu görür, hemen ses çaldırırsınız. Konum ve pil durumu hesabınıza şifreli kaydedilir; istediğiniz zaman kapatabilirsiniz.", "Aç", "Şimdi Değil", false, () -> { Bul.hemenAc = true; git(new Bul()); }); }

    /* ---- iki adımlı giriş: e-postaya gelen kod ---- */
    private boolean kodda;
    /** posta uygulamasına geçip dönünce giriş kaldığı yerden sürer */
    private static String bilet() { return Ayar.yerel.getLong("hesap_bilet_son", 0) > System.currentTimeMillis() ? Ayar.yerel.getString("hesap_bilet", "") : ""; }
    private static void biletSil() { Ayar.yerel.edit().remove("hesap_bilet").remove("hesap_bilet_son").remove("hesap_bilet_eposta").remove("hesap_bilet_ad").apply(); }
    private void kodCiz() {
        kodda = true;
        l.addView(Ui.ortala(Ui.yazi(a, Dil.c("Kodu Girin"), 24, Ui.B, Ui.yazi)), Ui.lp(-1, -2, 0, 18, 0, 6));
        l.addView(Ui.ortala(Ui.yazi(a, Dil.f("%s adresine 6 haneli bir kod gönderdik.", Ayar.yerel.getString("hesap_bilet_eposta", "")), 16, Ui.R, Ui.yazi2)), Ui.lp(-1, -2, 8, 0, 8, 18));
        EditText k = Ui.alan(a, "Kod", "");
        k.setInputType(InputType.TYPE_CLASS_NUMBER);
        k.setFilters(new android.text.InputFilter[]{(c, b, e, h, hb, he) -> c.toString().replaceAll("\\D", ""), new android.text.InputFilter.LengthFilter(6)});
        k.setTextSize(28);
        k.setLetterSpacing(0.35f);
        k.setGravity(Gravity.CENTER);
        k.setMinHeight(Ui.dp(64));
        k.setSaveEnabled(false);
        k.addTextChangedListener(new android.text.TextWatcher() {
            @Override public void beforeTextChanged(CharSequence s, int b, int n, int y) { }
            @Override public void onTextChanged(CharSequence s, int b, int n, int y) { }
            @Override public void afterTextChanged(android.text.Editable s) { if (s.length() == 6) kodGir(s.toString()); }
        });
        l.addView(Ui.grup(a, k));
        not("Kod 10 dakika geçerlidir. Gelmediyse istenmeyen posta klasörüne bakın. Bul’u açık başka bir telefonunuz varsa kod orada da bildirim olarak çıkar.");
        l.addView(Ui.dugme(a, "Devam", true, () -> kodGir(k.getText().toString())), Ui.lp(-1, 50));
        l.addView(Ui.dugme(a, "Kodu Yeniden Gönder", false, () -> calistir(() -> {
            Object[] r = istek("kodyeni", govde().put("bilet", bilet()), null);
            JSONObject o = (JSONObject) r[1];
            if (o.optString("error").equals("kodeski")) biletSil();
            if ((int) r[0] != 200) return o.optString("error").equals("rate") ? "Yeni kod istemek için biraz bekleyin." : hata((int) r[0], o);
            Ayar.yerel.edit().putLong("hesap_bilet_son", System.currentTimeMillis() + o.optInt("sure", 600) * 1000L).apply();
            return "";
        }, () -> { k.setText(""); Ui.kisa(a, "Yeni kod gönderildi."); })), Ui.lp(-1, 50, 0, 10, 0, 0));
        l.addView(Ui.dugme(a, "Vazgeç", false, () -> { biletSil(); ciz(); }), Ui.lp(-1, 50, 0, 10, 0, 14));
        k.requestFocus();
        Ui.klavye(k, true);
    }
    private void kodGir(String kod) {
        if (kod.length() != 6) { Ui.bildir(a, "TALA Hesabı", "Kod 6 hanelidir."); return; }
        oturum(() -> istek("kod", govde().put("bilet", bilet()).put("kod", kod).put("cad", Bul.ad(a)), null), Ayar.yerel.getString("hesap_bilet_eposta", ""), Ayar.yerel.getString("hesap_bilet_ad", ""));
    }
    private void unuttum(String e) {
        if (!e.contains("@")) { Ui.bildir(a, "TALA Hesabı", "Önce e-postanızı yazın."); return; }
        calistir(() -> { Object[] r = istek("recover", new JSONObject().put("email", e), null); return (int) r[0] == 200 ? "" : hata((int) r[0], (JSONObject) r[1]); }, () -> Ui.bildir(a, "TALA Hesabı", "Bu e-postayla bir hesap varsa sıfırlama bağlantısı gönderildi."));
    }
    /** telefon hesaptan ayrılır: konumu, adı ve oturumu sunucudan silinir */
    private void cik() {
        Ui.kisa(a, "Bağlanılıyor…");
        Context u = a.getApplicationContext();
        new Thread(() -> {
            boolean t = Bul.cikarken(u);
            a.runOnUiThread(() -> { if (t) cikSon(); else Ui.sor(a, "Sunucuya ulaşılamadı", "Şimdi çıkarsanız telefonun son konumu hesabınızda kalır. Sonradan başka bir telefondaki Bul’dan bu cihazı hesaptan çıkarıp silebilirsiniz.", "Yine de Çık", "Vazgeç", true, this::cikSon); });
        }).start();
    }
    private void cikSon() { Bul.kapa(a.getApplicationContext()); Ayar.yerel.edit().remove("hesap_jeton").remove("hesap_ad").remove("hesap_eposta").apply(); ciz(); }
    /** oturum başka yerden kapatılmış */
    static void unut(Context c) { Bul.kapa(c); Ayar.yerel.edit().remove("hesap_jeton").remove("hesap_ad").apply(); }
    private void esitle(boolean yaz) {
        String[] gelen = {""};
        calistir(() -> {
            String s = tercih(null);
            if (!yaz) { gelen[0] = s; return s.isEmpty() ? "Hesabınızda kayıtlı tercih yok." : ""; }
            Map<String, String> m = coz(s); /* masaüstünün öteki tercihleri korunur */
            for (String k : ESIT) { String v = Ayar.metin(k, ""); if (k.equals("dil") && v.isEmpty()) v = "" + Dil.no; if (v.matches("-?\\d{1,5}")) m.put(k, v); }
            StringBuilder b = new StringBuilder();
            m.forEach((k, v) -> b.append(b.length() > 0 ? ";" : "").append(k).append('=').append(v));
            tercih(b.toString());
            return "";
        }, () -> {
            if (yaz) { Ui.kisa(a, "Tercihler kaydedildi."); return; }
            Map<String, String> m = coz(gelen[0]);
            List<Object> kv = new ArrayList<>();
            for (String k : ESIT) if (m.containsKey(k) && Integer.parseInt(m.get(k)) >= 0 && Integer.parseInt(m.get(k)) <= (k.equals("dil") ? Dil.KOD.length - 1 : 6)) { kv.add(k); kv.add(m.get(k)); }
            Ayar.yaz(kv.toArray());
            a.gorunumDegisti();
            Ui.kisa(a, "Tercihler getirildi.");
        });
    }
    private static Map<String, String> coz(String s) { Map<String, String> m = new LinkedHashMap<>(); for (String x : s.split(";")) { int i = x.indexOf('='); if (i > 0 && x.substring(i + 1).matches("-?\\d{1,5}")) m.put(x.substring(0, i), x.substring(i + 1)); } return m; }

    /* ---- sunucu ---- */
    private static String tercih(String yaz) throws IOException, JSONException {
        JSONObject g = govde().put("jeton", Ayar.yerel.getString("hesap_jeton", ""));
        if (yaz != null) g.put("tercih", yaz);
        Object[] r = istek("tercih", g, null);
        if ((int) r[0] != 200) throw new IOException("" + r[0]);
        return ((JSONObject) r[1]).optString("tercih");
    }
    static JSONObject govde() throws JSONException { return new JSONObject().put("kaynak", "os").put("cihaz", Ayar.yerel.getString("cihaz_id", "")).put("gizli", Ayar.yerel.getString("cihaz_gizli", "")); }
    /** telefonun gizli numarası: ilk girişte bir kez alınır; ekranda ve günlükte gösterilmez */
    private static String cihaz() throws IOException, JSONException {
        if (Ayar.yerel.contains("cihaz_id")) return "";
        String k = Ayar.yerel.getString("cihaz_kurulum", "");
        if (k.isEmpty()) { byte[] b = new byte[16]; new SecureRandom().nextBytes(b); StringBuilder s = new StringBuilder(); for (byte x : b) s.append(String.format("%02x", x)); k = s.toString(); Ayar.yerel.edit().putString("cihaz_kurulum", k).apply(); }
        Object[] r = istek("cihaz", new JSONObject().put("kurulum", k).put("surum", "mobil-" + Tala.SURUM).put("mimari", android.os.Build.SUPPORTED_ABIS[0].replace('-', '_')).put("dil", Dil.KOD[Dil.no]), null);
        JSONObject o = (JSONObject) r[1];
        if ((int) r[0] != 200 || o.optString("id").isEmpty()) return hata((int) r[0], o);
        Ayar.yerel.edit().putString("cihaz_id", o.getString("id")).putString("cihaz_gizli", o.getString("gizli")).apply();
        return "";
    }
    private static String hata(int k, JSONObject o) {
        String e = o.optString("error");
        if (k == 429) return "Çok fazla deneme yapıldı. Biraz sonra yeniden deneyin.";
        if (e.contains("invalid_grant") || e.equals("token")) return "E-posta veya parola hatalı.";
        if (e.equals("kodyanlis")) return "Kod yanlış. Yeniden deneyin.";
        if (e.equals("kodeski")) return "Kodun süresi doldu ya da çok kez yanlış girildi. Yeniden giriş yapın.";
        if (e.equals("posta")) return "Kod e-postası gönderilemedi. Biraz sonra yeniden deneyin.";
        if (e.contains("already registered")) return "Bu e-posta ile zaten bir hesap var.";
        if (e.equals("email")) return "Geçerli bir e-posta yazın.";
        if (e.contains("password length")) return "Parola en az 8 karakter olmalı.";
        return "İşlem yapılamadı. Yeniden deneyin.";
    }
    static Object[] istek(String y, JSONObject g, String jeton) throws IOException { return istek(y, g, jeton, 25, null); }
    /** sn: yanıt en çok bu kadar beklenir; ver: bağlantı, kesilebilsin diye çağırana verilir */
    static Object[] istek(String y, JSONObject g, String jeton, int sn, java.util.function.Consumer<HttpURLConnection> ver) throws IOException {
        HttpURLConnection c = (HttpURLConnection) new URL(ADRES + y).openConnection();
        if (ver != null) ver.accept(c);
        boolean tamam = false;
        try {
            c.setConnectTimeout(12000);
            c.setReadTimeout(sn * 1000);
            c.setInstanceFollowRedirects(false);
            c.setRequestProperty("User-Agent", "TALA-OS-Mobil");
            if (jeton != null) c.setRequestProperty("Authorization", "Bearer " + jeton);
            if (g != null) { c.setDoOutput(true); c.setRequestProperty("Content-Type", "application/json"); try (OutputStream o = c.getOutputStream()) { o.write(g.toString().getBytes(StandardCharsets.UTF_8)); } }
            int k = c.getResponseCode();
            InputStream i = k < 400 ? c.getInputStream() : c.getErrorStream();
            JSONObject o;
            try { o = new JSONObject(i == null ? "{}" : new String(Dosya.hepsi(i), StandardCharsets.UTF_8)); } catch (JSONException e) { o = new JSONObject(); }
            tamam = true;
            return new Object[]{k, o};
        } finally { if (!tamam) c.disconnect(); } /* okunan bağlantı açık kalır: sonraki istek yeniden el sıkışmaz */
    }
}
