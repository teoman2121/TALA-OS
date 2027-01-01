package tr.com.talaos.mobil;

import android.content.Intent;
import android.net.Uri;
import android.os.Build;
import android.text.InputFilter;
import android.view.*;
import android.widget.*;
import java.io.*;
import java.net.*;
import java.nio.charset.StandardCharsets;
import java.util.*;
import org.json.*;

/** Destek: masaüstündekiyle aynı sunucu ucu. Yapay zekânın kapalı olduğu bölgelerde ve bağlantı yokken e-posta adresi gösterilir. */
final class Destek extends Ekran {
    private static final String ADRES = "https://tala-os.com.tr", POSTA = "support@tala-os.com.tr";
    private static final class M { boolean ben, uyari; String s; }
    private final List<M> l = new ArrayList<>();
    private LinearLayout liste;
    private ScrollView kay;
    private EditText soru;
    private View alt;
    private boolean bekle, yz;
    @Override String ad() { return Dil.c("Destek"); }
    @Override boolean buyukBaslik() { return false; }
    @Override int zemin() { return Ui.bg; }
    @Override void altPay(int b) { alt.setPadding(alt.getPaddingLeft(), Ui.dp(7), alt.getPaddingRight(), Ui.dp(7) + b); kay.setPadding(0, 0, 0, yz ? 0 : b); }
    @Override View kur() {
        LinearLayout k = Ui.dikey(a);
        liste = sayfa();
        kay = kaydir(liste);
        k.addView(kay, Ui.lp(-1, 0, 1));
        LinearLayout g = Ui.yatay(a), b = Ui.yatay(a); /* Mesajlar'daki gibi yuvarlak yazma alanı */
        g.setBackgroundColor(Ui.koyu ? 0xFF161617 : 0xFFF9F9F9);
        Ui.ic(g, 14, 7, 14, 7);
        android.graphics.drawable.GradientDrawable z = Ui.kutu(Ui.bg, 19);
        z.setStroke(Ui.dp(1), Ui.gri4);
        b.setBackground(z);
        soru = Ui.alan(a, "Sorunuzu yazın", "");
        soru.setFilters(new InputFilter[]{new InputFilter.LengthFilter(399)});
        soru.setImeOptions(android.view.inputmethod.EditorInfo.IME_ACTION_SEND);
        soru.setOnEditorActionListener((v, i, e) -> { gonder(); return true; });
        b.addView(soru, Ui.lp(0, 38, 1));
        ImageView s = Ui.simge(a, "up", 17, -1);
        s.setBackground(Ui.kutu(Ui.mavi, 15));
        s.setContentDescription(Dil.c("Gönder"));
        s.setOnClickListener(v -> gonder());
        b.addView(Ui.solan(s), Ui.lp(30, 30, 0, 0, 4, 0));
        g.addView(b, Ui.lp(0, 38, 1));
        alt = g;
        g.setVisibility(yz ? View.VISIBLE : View.GONE);
        k.addView(g, Ui.lp(-1, -2));
        if (!yz) bak(); else ciz();
        return k;
    }
    private void bak() {
        liste.removeAllViews();
        liste.addView(bos("sync", "Bağlanılıyor…", null), Ui.lp(-1, 420));
        new Thread(() -> {
            String m = "";
            try { m = new JSONObject(istek(null)[1]).optString("mod"); } catch (IOException | JSONException | RuntimeException ignored) { }
            String mod = m;
            a.runOnUiThread(() -> { yz = mod.equals("yz"); alt.setVisibility(yz ? View.VISIBLE : View.GONE); if (yz) ciz(); else posta(mod.isEmpty()); });
        }).start();
    }
    private void posta(boolean yok) {
        liste.removeAllViews();
        liste.addView(bos("at", "Bize Yazın", yok ? "Destek sunucusuna ulaşılamadı. Bize e-posta ile yazabilirsiniz." : "Bu bölgede sohbet kapalı. Bize e-posta ile yazabilirsiniz."), Ui.lp(-1, 300));
        liste.addView(Ui.dugme(a, POSTA, true, () -> {
            Intent i = new Intent(Intent.ACTION_SENDTO, Uri.parse("mailto:" + POSTA)).putExtra(Intent.EXTRA_SUBJECT, "TALA-OS " + Tala.SURUM).putExtra(Intent.EXTRA_TEXT, "\n\n—\nTALA-OS " + Tala.SURUM + ", Android " + Build.VERSION.RELEASE + ", " + Build.MODEL);
            a.ac(i);
        }), Ui.lp(-1, 52));
        if (yok) liste.addView(Ui.dugme(a, "Yeniden dene", false, this::bak), Ui.lp(-1, 52, 0, 10, 0, 0));
    }
    private void ciz() {
        liste.removeAllViews();
        liste.addView(Ui.not(a, "TALA-OS hakkında soru sorun. Sorularınız yanıt için Google Gemini'ye gönderilir; kişisel bilgi yazmayın."), Ui.lp(-1, -2, 0, 0, 0, 10));
        for (M m : l) balon(m.s, m.ben, m.uyari);
        if (bekle) balon("…", false, false);
        kay.post(() -> kay.fullScroll(View.FOCUS_DOWN));
    }
    private void balon(String s, boolean ben, boolean uyari) {
        TextView t = Ui.yazi(a, s, 17, Ui.R, ben ? -1 : uyari ? Ui.yazi2 : Ui.yazi);
        t.setTextIsSelectable(true);
        t.setBackground(Ui.kutu(ben ? Ui.mavi : Ui.gri5, 18));
        Ui.ic(t, 14, 9, 14, 9);
        t.setMaxWidth(a.getResources().getDisplayMetrics().widthPixels * 4 / 5);
        LinearLayout.LayoutParams p = Ui.lp(-2, -2, 0, 4, 0, 4);
        p.gravity = ben ? Gravity.END : Gravity.START;
        liste.addView(t, p);
    }
    private void gonder() {
        String s = soru.getText().toString().trim();
        if (s.isEmpty() || bekle) return;
        soru.setText("");
        ekle(s, true, false);
        bekle = true;
        ciz();
        JSONArray d = new JSONArray();
        try {
            List<M> son = new ArrayList<>();
            for (M m : l) if (!m.uyari) son.add(m);
            for (M m : son.subList(Math.max(0, son.size() - 8), son.size())) d.put(new JSONObject().put("rol", m.ben ? "user" : "model").put("metin", m.s.length() > 800 ? m.s.substring(0, 800) : m.s));
        } catch (JSONException ignored) { }
        new Thread(() -> {
            String y = null;
            String kod = "";
            try { String[] r = istek(new JSONObject().put("mesajlar", d).toString()); kod = r[0]; y = new JSONObject(r[1]).optString("yanit", null); } catch (IOException | JSONException | RuntimeException ignored) { }
            String yanit = y, k = kod;
            a.runOnUiThread(() -> {
                bekle = false;
                if (yanit != null && !yanit.isEmpty()) ekle(yanit.replace("**", ""), false, false);
                else ekle(Dil.c(k.equals("429") ? "Soru sınırına ulaşıldı. Daha sonra deneyin ya da support@tala-os.com.tr adresine yazın." : "Yanıt alınamadı. support@tala-os.com.tr adresine yazabilirsiniz."), false, true);
                ciz();
            });
        }).start();
    }
    private void ekle(String s, boolean ben, boolean uyari) { M m = new M(); m.s = s; m.ben = ben; m.uyari = uyari; l.add(m); if (l.size() > 40) l.remove(0); }
    private static String[] istek(String govde) throws IOException {
        HttpURLConnection c = (HttpURLConnection) new URL(ADRES + "/destek.php").openConnection();
        try {
            c.setConnectTimeout(12000);
            c.setReadTimeout(60000);
            c.setRequestProperty("User-Agent", "TALA-OS-Mobil");
            if (govde != null) {
                c.setDoOutput(true);
                c.setRequestProperty("Content-Type", "application/json");
                c.setRequestProperty("Origin", ADRES);
                try (OutputStream o = c.getOutputStream()) { o.write(govde.getBytes(StandardCharsets.UTF_8)); }
            }
            int k = c.getResponseCode();
            InputStream i = k < 400 ? c.getInputStream() : c.getErrorStream();
            return new String[]{"" + k, i == null ? "" : new String(Dosya.hepsi(i), StandardCharsets.UTF_8)};
        } finally { c.disconnect(); }
    }
}
