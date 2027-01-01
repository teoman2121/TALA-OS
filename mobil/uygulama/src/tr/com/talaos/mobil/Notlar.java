package tr.com.talaos.mobil;

import android.content.*;
import android.content.ClipboardManager;
import android.text.*;
import android.text.style.*;
import android.view.*;
import android.widget.*;
import java.io.File;
import java.text.SimpleDateFormat;
import java.util.*;

/** Notlar: masaüstüyle aynı dosyalar (TALA/Notlar/Not yyyymmdd-hhmmss.txt) */
final class Notlar extends Ekran {
    static final int SINIR = 7900; /* masaüstündeki not boyu */
    private LinearLayout liste;
    private TextView adet;
    private String q = "";
    @Override String ad() { return Dil.c("Notlar"); }
    static String baslik(String t) { String s = t.trim().split("\n", 2)[0].trim(); return s.isEmpty() ? Dil.c("Yeni Not") : s; }
    static String ozet(String t) { String[] p = t.trim().split("\n\\s*", 2); String s = p.length > 1 ? p[1].trim().split("\n", 2)[0].trim() : ""; return s.isEmpty() ? Dil.c("Ek metin yok") : s; }
    static File yeni() { return Dosya.bos(Dosya.tala("Notlar"), new SimpleDateFormat("'Not 'yyyyMMdd-HHmmss'.txt'", Locale.ROOT).format(new Date())); }
    /** en yeni önce */
    static File[] dosyalar() {
        File[] d = Dosya.tala("Notlar").listFiles((x, n) -> n.endsWith(".txt"));
        if (d == null) return new File[0];
        Arrays.sort(d, (x, y) -> Long.compare(y.lastModified(), x.lastModified()));
        return d;
    }
    @Override View kur() {
        LinearLayout l = sayfa();
        Ui.Arama e = new Ui.Arama(a, "Ara", Ui.yazi, Ui.yazi2, Ui.alan, s -> { q = s; doldur(); });
        l.addView(e, Ui.lp(-1, 36, 0, 0, 0, 6));
        liste = Ui.dikey(a);
        l.addView(liste, Ui.lp(-1, 0, 1));
        LinearLayout t = altCubuk();
        t.addView(new View(a), Ui.lp(56, 1));
        adet = Ui.ortala(Ui.yazi(a, "", 11.5f, Ui.R, Ui.yazi));
        t.addView(adet, Ui.lp(0, -2, 1));
        t.addView(Ui.simgeDugme(a, "compose", Ui.vurgu, "Yeni Not", () -> git(new Duzenleyici(yeni(), ""))), Ui.lp(56, 49));
        return kaydir(l);
    }
    @Override void basla(String alt, Intent i) {
        if (i.hasExtra("dosya")) { File f = new File(Dosya.tala("Notlar"), new File(i.getStringExtra("dosya")).getName()); if (f.exists()) git(new Duzenleyici(f, Dosya.oku(f)), false); }
        else if (i.getBooleanExtra("yeni", false)) git(new Duzenleyici(yeni(), ""), false);
        else if (i.getStringExtra("metin") != null) { String m = i.getStringExtra("metin"); git(new Duzenleyici(yeni(), m.substring(0, Math.min(m.length(), SINIR))), false); }
    }
    @Override void goster() { super.goster(); doldur(); }
    /** iOS'taki gibi: Bugün, Dün, Önceki 7 Gün, Önceki 30 Gün, sonra aylar ve yıllar */
    private static String bolum(long t) {
        Calendar n = Calendar.getInstance(), c = Calendar.getInstance();
        n.set(Calendar.HOUR_OF_DAY, 0); n.set(Calendar.MINUTE, 0); n.set(Calendar.SECOND, 0); n.set(Calendar.MILLISECOND, 0);
        c.setTimeInMillis(t);
        long gun = (n.getTimeInMillis() - t + 86399999) / 86400000;
        if (gun <= 0) return Dil.c("Bugün");
        if (gun == 1) return Dil.c("Dün");
        if (gun <= 7) return Dil.c("Önceki 7 Gün");
        if (gun <= 30) return Dil.c("Önceki 30 Gün");
        return c.get(Calendar.YEAR) == n.get(Calendar.YEAR) ? Tarih.ay(c.get(Calendar.MONTH)) : "" + c.get(Calendar.YEAR);
    }
    private void doldur() {
        liste.removeAllViews();
        LinkedHashMap<String, List<View>> g = new LinkedHashMap<>();
        File[] d = dosyalar();
        int n = 0;
        for (File f : d) {
            String t = Dosya.oku(f);
            if (!q.isEmpty() && !Ui.duz(t).contains(Ui.duz(q.trim()))) continue;
            n++;
            LinearLayout o = Ui.dikey(a);
            Ui.ic(o, 16, 10, 16, 11);
            o.addView(Ui.tek(Ui.yazi(a, baslik(t), 17, Ui.S, Ui.yazi)));
            LinearLayout y = Ui.yatay(a);
            y.addView(Ui.yazi(a, Tarih.kisa(f.lastModified()), 15, Ui.R, Ui.yazi), Ui.lp(-2, -2, 0, 0, 7, 0));
            y.addView(Ui.tek(Ui.yazi(a, ozet(t), 15, Ui.R, Ui.yazi2)), Ui.lp(0, -2, 1));
            o.addView(y, Ui.lp(-1, -2, 0, 4, 0, 0));
            o.setOnClickListener(v -> git(new Duzenleyici(f, t)));
            Runnable sil = () -> { Dosyalar.copeAt(f); doldur(); };
            Kayar k = new Kayar(a, o, Ui.kart, "Sil", Ui.kirmizi, sil);
            o.setOnLongClickListener(v -> { Menu.oge(a, v, 12, new Menu.S("Kopyala", "copy", () -> { a.getSystemService(ClipboardManager.class).setPrimaryClip(ClipData.newPlainText("", t)); Ui.kisa(a, "Kopyalandı"); }), new Menu.S("Paylaş", "share", () -> paylas(a, t)), new Menu.S("Sil", "trash", sil).sil()); return true; });
            g.computeIfAbsent(bolum(f.lastModified()), x -> new ArrayList<>()).add(k);
        }
        adet.setText(n == 0 && q.isEmpty() ? Dil.c("Not Yok") : Dil.f("%d Not", n));
        if (n == 0) { liste.addView(q.isEmpty() ? bos("note", "Not Yok", "Yeni bir not yazmak için sağ alttaki düğmeye dokunun.") : bos("search", "Sonuç Yok", "Yazımı denetleyin ya da başka bir şey arayın."), Ui.lp(-1, 420)); return; }
        for (Map.Entry<String, List<View>> e : g.entrySet()) {
            liste.addView(Ui.yazi(a, e.getKey(), 20, Ui.B, Ui.yazi), Ui.lp(-2, -2, 4, 14, 4, 8));
            liste.addView(Ui.grup(a, e.getValue().toArray(new View[0])));
        }
    }
    static void paylas(Taban a, String t) { a.ac(Intent.createChooser(new Intent(Intent.ACTION_SEND).setType("text/plain").putExtra(Intent.EXTRA_TEXT, t), null)); }

    /** not sayfası: üstte tarih, ilk satır başlık boyunda */
    static final class Duzenleyici extends Ekran {
        private final File f;
        private String kayitli, metin;
        private EditText e;
        private TextView bitti;
        private final Runnable kaydet = this::kaydet;
        Duzenleyici(File f, String t) { this.f = f; metin = t; kayitli = f.exists() ? t : ""; }
        @Override String ad() { return ""; }
        @Override int zemin() { return Ui.bg; }
        @Override View kur() {
            sag("share", "Paylaş", () -> { if (!metin.trim().isEmpty()) paylas(a, metin); });
            sag("more", "Diğer", () -> Menu.ac(a, sagda.getChildAt(1), new Menu.S("Kopyala", "copy", () -> { a.getSystemService(ClipboardManager.class).setPrimaryClip(ClipData.newPlainText("", metin)); Ui.kisa(a, "Kopyalandı"); }), new Menu.S("Sil", "trash", this::sil).sil().bolum()));
            bitti = sagYazi("Bitti", true, () -> { Ui.klavye(e, false); e.clearFocus(); });
            bitti.setVisibility(View.GONE);
            LinearLayout l = Ui.dikey(a);
            Calendar c = Calendar.getInstance();
            if (f.exists()) c.setTimeInMillis(f.lastModified());
            l.addView(Ui.ortala(Ui.yazi(a, c.get(Calendar.DAY_OF_MONTH) + " " + Tarih.ay(c.get(Calendar.MONTH)) + " " + c.get(Calendar.YEAR) + " " + Tarih.saat(c), 13, Ui.R, Ui.yazi2)), Ui.lp(-1, -2, 0, 4, 0, 6));
            e = yaziAlani(a, metin);
            e.setFilters(new InputFilter[]{new InputFilter.LengthFilter(SINIR)});
            bicimle();
            e.addTextChangedListener(new Ui.Izle(s -> { metin = s; bicimle(); e.removeCallbacks(kaydet); e.postDelayed(kaydet, 700); }));
            e.setOnTouchListener((v, m) -> { /* yapılacaklar kutusuna dokununca işaretlenir */
                if (m.getActionMasked() != MotionEvent.ACTION_UP) return false;
                int i = e.getOffsetForPosition(m.getX(), m.getY()), s = metin.lastIndexOf('\n', Math.max(0, i - 1)) + 1;
                if (s >= metin.length() || "☐☑".indexOf(metin.charAt(s)) < 0 || i - s > 1 || m.getX() > e.getPaddingLeft() + Ui.dp(30)) return false;
                e.getText().replace(s, s + 1, metin.charAt(s) == '☐' ? "☑" : "☐");
                e.performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY);
                return true;
            });
            l.addView(e, Ui.lp(-1, 0, 1));
            LinearLayout t = altCubuk();
            t.setBackgroundColor(Ui.bg);
            t.addView(Ui.simgeDugme(a, "list", Ui.vurgu, "Yapılacaklar listesi", this::kutucuk), Ui.lp(0, 49, 1));
            t.addView(Ui.simgeDugme(a, "trash", Ui.vurgu, "Sil", this::sil), Ui.lp(0, 49, 1));
            t.addView(Ui.simgeDugme(a, "compose", Ui.vurgu, "Yeni Not", () -> { kaydet(); git(new Duzenleyici(yeni(), "")); }), Ui.lp(0, 49, 1));
            return kaydir(l);
        }
        static EditText yaziAlani(Taban a, String t) {
            EditText e = Ui.alan(a, "", t);
            e.setSingleLine(false);
            e.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_FLAG_MULTI_LINE | InputType.TYPE_TEXT_FLAG_CAP_SENTENCES);
            e.setLineSpacing(0, 1.14f);
            e.setGravity(Gravity.TOP | Gravity.START);
            Ui.ic(e, 16, 6, 16, 24);
            return e;
        }
        /** ilk satır 28 punto kalın */
        private void bicimle() {
            Editable s = e.getText();
            for (Object o : s.getSpans(0, s.length(), Baslik.class)) s.removeSpan(o);
            int n = TextUtils.indexOf(s, '\n');
            if (n < 0) n = s.length();
            if (n > 0) s.setSpan(new Baslik(), 0, n, Spanned.SPAN_INCLUSIVE_INCLUSIVE);
        }
        private static final class Baslik extends MetricAffectingSpan {
            @Override public void updateMeasureState(TextPaint p) { p.setTextSize(Ui.dpf(28)); p.setTypeface(Ui.B); }
            @Override public void updateDrawState(TextPaint p) { updateMeasureState(p); }
        }
        private void kutucuk() {
            int i = Math.max(0, e.getSelectionStart()), s = metin.lastIndexOf('\n', Math.max(0, i - 1)) + 1;
            if (i == 0) s = 0;
            boolean var = s < metin.length() && "☐☑".indexOf(metin.charAt(s)) >= 0;
            if (var) e.getText().delete(s, Math.min(metin.length(), s + 2)); else e.getText().insert(s, "☐ ");
        }
        private void sil() { Ui.sor(a, "Not silinsin mi?", "Not, Son Silinenler’e taşınır.", "Sil", "Vazgeç", true, () -> { kaydet(); if (f.exists()) Dosyalar.copeAt(f); metin = kayitli = ""; don(); }); }
        private void kaydet() {
            if (metin.equals(kayitli)) return;
            if (metin.trim().isEmpty()) { if (f.exists()) f.delete(); } else if (!Dosya.yaz(f, metin)) { Ui.kisa(a, "Kaydedilemedi: depolama dolu olabilir."); return; }
            kayitli = metin;
        }
        @Override void paylar() { super.paylar(); if (bitti != null) bitti.setVisibility(a.klavye > 0 ? View.VISIBLE : View.GONE); }
        @Override void goster() { super.goster(); if (metin.isEmpty()) Ui.klavye(e, true); }
        @Override void gizle() { super.gizle(); kaydet(); Ui.klavye(e, false); }
    }
}
