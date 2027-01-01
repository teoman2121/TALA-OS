package tr.com.talaos.mobil;

import android.text.InputType;
import android.view.*;
import android.view.inputmethod.EditorInfo;
import android.widget.*;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.util.*;

/** Terminal: Android'in kabuğu (sh), uygulamanın kendi yetkisiyle. Tam ekran programlar için Masaüstü kipindeki Terminal kullanılır. */
final class Terminal extends Ekran {
    private static final String SON = "\u0001";
    private TextView cikti;
    private EditText satir;
    private ScrollView kay;
    private Process p;
    private OutputStream gir;
    private String dizin = Dosya.kok.getPath();
    private final StringBuilder m = new StringBuilder();
    private final List<String> gecmis = new ArrayList<>();
    private int yer;
    private boolean mesgul;
    @Override String ad() { return Dil.c("Terminal"); }
    @Override boolean buyukBaslik() { return false; }
    @Override void altPay(int b) { alt.setPadding(0, 0, 0, b); }
    private LinearLayout alt;
    @Override boolean koyuZemin() { return true; }
    @Override int zemin() { return 0xFF000000; }
    @Override View kur() {
        sag("stop", "Durdur", () -> { if (mesgul) { yaz("^C\n"); baslat(); istem(); } });
        sag("trash", "Temizle", () -> { m.setLength(0); if (!mesgul) istem(); else goruntule(); });
        LinearLayout l = Ui.dikey(a);
        kay = new ScrollView(a);
        cikti = Ui.yazi(a, "", 13.5f, Ui.MONO, 0xFFE6E8EC);
        cikti.setTextIsSelectable(true);
        cikti.setLayoutDirection(View.LAYOUT_DIRECTION_LTR);
        Ui.ic(cikti, 14, 6, 14, 10);
        kay.addView(cikti);
        kay.setFillViewport(true);
        l.addView(kay, Ui.lp(-1, 0, 1));
        LinearLayout t = Ui.yatay(a);
        t.setLayoutDirection(View.LAYOUT_DIRECTION_LTR);
        t.setBackgroundColor(0xFF1C1C1E);
        TextView i = Ui.yazi(a, "$", 16, Ui.MONO, 0xFF7BE38B);
        t.addView(i, Ui.lp(-2, -2, 14, 0, 0, 0));
        satir = Ui.alan(a, "komut", "");
        satir.setTypeface(Ui.MONO);
        satir.setTextSize(15);
        satir.setTextColor(0xFFF2F2F4);
        satir.setHintTextColor(0xFF8E939E);
        satir.setBackground(null);
        satir.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS | InputType.TYPE_TEXT_VARIATION_VISIBLE_PASSWORD);
        satir.setImeOptions(EditorInfo.IME_ACTION_SEND | EditorInfo.IME_FLAG_NO_EXTRACT_UI);
        satir.setOnEditorActionListener((v, n, e) -> { if (e == null || e.getAction() == KeyEvent.ACTION_DOWN) calistir(); return true; });
        t.addView(satir, Ui.lp(0, 52, 1));
        t.addView(Ui.simgeDugme(a, "up", 0xFFB9BEC9, "Önceki komut", () -> gez(-1)), Ui.lp(46, 52));
        t.addView(Ui.simgeDugme(a, "down", 0xFFB9BEC9, "Sonraki komut", () -> gez(1)), Ui.lp(46, 52));
        alt = t;
        l.addView(t, Ui.lp(-1, -2));
        if (m.length() == 0) { m.append("TALA-OS ").append(Tala.SURUM).append(" — Android ").append(android.os.Build.VERSION.RELEASE).append("\n"); istem(); } else goruntule();
        return l;
    }
    private void gez(int n) { if (gecmis.isEmpty()) return; yer = Math.max(0, Math.min(gecmis.size(), yer + n)); satir.setText(yer < gecmis.size() ? gecmis.get(yer) : ""); satir.setSelection(satir.length()); }
    private void istem() { mesgul = false; String d = dizin.startsWith(Dosya.kok.getPath()) ? "~" + dizin.substring(Dosya.kok.getPath().length()) : dizin; yaz("\n" + d + " $ "); }
    private void yaz(String s) { m.append(s.replaceAll("\u001b\\[[0-9;?]*[A-Za-z]", "").replace("\r", "")); if (m.length() > 60000) m.delete(0, m.length() - 50000); goruntule(); }
    private void goruntule() { cikti.setText(m); kay.post(() -> kay.fullScroll(View.FOCUS_DOWN)); }
    private void baslat() {
        kapat();
        try {
            ProcessBuilder b = new ProcessBuilder("/system/bin/sh").directory(new File(dizin).isDirectory() ? new File(dizin) : Dosya.kok).redirectErrorStream(true);
            b.environment().put("HOME", Dosya.kok.getPath());
            b.environment().put("TMPDIR", a.getCacheDir().getPath());
            b.environment().put("TERM", "dumb");
            p = b.start();
            gir = p.getOutputStream();
            Process bu = p;
            new Thread(() -> {
                try (Reader r = new InputStreamReader(bu.getInputStream(), StandardCharsets.UTF_8)) {
                    char[] t = new char[8192];
                    for (int n; (n = r.read(t)) > 0;) { String s = new String(t, 0, n); a.runOnUiThread(() -> { if (p == bu) geldi(s); }); }
                } catch (IOException ignored) { }
                a.runOnUiThread(() -> { if (p == bu) { p = null; if (mesgul) istem(); } });
            }).start();
        } catch (IOException e) { p = null; yaz(Dil.c("Kabuk başlatılamadı") + ": " + e.getMessage() + "\n"); }
    }
    private String artan = "";
    private void geldi(String s) { /* komut bitince kabuk \1dizin\1 yazar */
        s = artan + s;
        artan = "";
        int i = s.indexOf(SON);
        if (i < 0) { yaz(s); return; }
        int k = s.indexOf(SON, i + 1);
        if (i > 0) yaz(s.substring(0, i));
        if (k < 0) { artan = s.substring(i); return; }
        dizin = s.substring(i + 1, k);
        istem();
    }
    private void calistir() {
        String k = satir.getText().toString();
        satir.setText("");
        try {
            if (mesgul) { yaz(k + "\n"); gir.write((k + "\n").getBytes(StandardCharsets.UTF_8)); gir.flush(); return; } /* süren programa girdi */
            yaz(k + "\n");
            if (k.trim().isEmpty()) { istem(); return; }
            gecmis.remove(k);
            gecmis.add(k);
            yer = gecmis.size();
            if (k.trim().equals("clear")) { m.setLength(0); istem(); return; }
            if (p == null) baslat();
            if (p == null) { istem(); return; }
            mesgul = true;
            gir.write((k + "\nprintf '\\001%s\\001' \"$PWD\"\n").getBytes(StandardCharsets.UTF_8));
            gir.flush();
        } catch (IOException e) { p = null; istem(); }
    }
    private void kapat() { if (p != null) { Process x = p; p = null; artan = ""; x.destroy(); } }
    @Override void gizle() { super.gizle(); Ui.klavye(satir, false); if (a.isFinishing()) kapat(); }
}
