package tr.com.talaos.mobil;

import android.Manifest;
import android.app.*;
import android.content.*;
import android.graphics.*;
import android.os.Build;
import android.view.*;
import android.widget.*;
import java.util.*;
import java.util.regex.*;

/** Anımsatıcılar: masaüstüyle aynı dosya (TALA/REMINDERS.TXT: bitti|ss:dd|ad; saat yoksa 99). Saati gelince bildirim çıkar. */
final class Animsatici extends Ekran {
    static final class A { boolean bitti; int saat = -1, dk; String ad = ""; }
    private LinearLayout l;
    @Override String ad() { return Dil.c("Anımsatıcılar"); }
    static List<A> oku() {
        List<A> l = new ArrayList<>();
        for (String s : Dosya.oku(Dosya.tala("REMINDERS.TXT")).split("\n")) try {
            if (s.length() < 9) continue;
            A a = new A();
            a.bitti = s.charAt(0) == '1';
            a.saat = Integer.parseInt(s.substring(2, 4));
            a.dk = Integer.parseInt(s.substring(5, 7));
            if (a.saat > 23) { a.saat = -1; a.dk = 0; }
            a.ad = s.substring(8);
            l.add(a);
        } catch (RuntimeException ignored) { }
        return l;
    }
    static void yaz(Context c, List<A> l) {
        StringBuilder b = new StringBuilder();
        for (A a : l) if (!a.ad.trim().isEmpty()) b.append(String.format(Locale.ROOT, "%d|%02d:%02d|%s\n", a.bitti ? 1 : 0, a.saat < 0 ? 99 : a.saat, a.dk, kisalt(a.ad)));
        Dosya.yaz(Dosya.tala("REMINDERS.TXT"), b.toString());
        kur(c);
    }
    static String kisalt(String t) { t = t.replace("\n", " ").trim(); return t.length() > 63 ? t.substring(0, 63) : t; }
    /** en yakın anımsatıcı için uyanma kurar */
    static void kur(Context c) {
        long enYakin = Long.MAX_VALUE, simdi = System.currentTimeMillis();
        for (A a : oku()) if (!a.bitti && a.saat >= 0) enYakin = Math.min(enYakin, sonraki(a, simdi));
        AlarmManager m = c.getSystemService(AlarmManager.class);
        PendingIntent p = PendingIntent.getBroadcast(c, 1, new Intent(c, Alici.class).setAction("animsat"), PendingIntent.FLAG_UPDATE_CURRENT | PendingIntent.FLAG_IMMUTABLE);
        m.cancel(p);
        if (enYakin != Long.MAX_VALUE) Alici.zamanla(c, enYakin, p);
    }
    static long sonraki(A a, long simdi) {
        Calendar k = Calendar.getInstance();
        k.setTimeInMillis(simdi);
        k.set(Calendar.HOUR_OF_DAY, a.saat); k.set(Calendar.MINUTE, a.dk); k.set(Calendar.SECOND, 0); k.set(Calendar.MILLISECOND, 0);
        if (k.getTimeInMillis() <= simdi) k.add(Calendar.DAY_OF_MONTH, 1);
        return k.getTimeInMillis();
    }
    static void bildirimIzni(Taban a) {
        if (Build.VERSION.SDK_INT >= 33 && a.checkSelfPermission(Manifest.permission.POST_NOTIFICATIONS) != 0)
            a.izin(new String[]{Manifest.permission.POST_NOTIFICATIONS}, (k, i) -> { if (k != Activity.RESULT_OK) Ui.kisa(a, "Bildirim izni olmadan uyarı gösterilemez."); });
    }

    /* ---- ana sayfa: özet kartları ve listeler ---- */
    private static final int BUGUN = 0, TUMU = 1, BITEN = 2, LISTE = 3;
    private static boolean icinde(A x, int tur) { return tur == BITEN ? x.bitti : !x.bitti && (tur != BUGUN || x.saat >= 0); }
    @Override boolean buyukBaslik() { return false; }
    @Override View kur() {
        orta.setVisibility(View.GONE);
        l = sayfa();
        altDugme(this, () -> { Liste x = new Liste(LISTE); x.yeni = true; git(x); });
        return kaydir(l);
    }
    private static void altDugme(Ekran e, Runnable r) {
        LinearLayout t = e.altCubuk();
        t.setBackgroundColor(e.zemin());
        LinearLayout o = Ui.yatay(e.a);
        o.addView(Ui.simge(e.a, "artifill", 24, Ui.mavi), Ui.lp(26, 26, 16, 0, 8, 0));
        o.addView(Ui.yazi(e.a, Dil.c("Yeni Anımsatıcı"), 17, Ui.B, Ui.mavi));
        o.setAccessibilityDelegate(new Ui.DugmeErisim());
        o.setOnClickListener(v -> r.run());
        t.addView(Ui.solan(o), Ui.lp(-2, 49));
    }
    @Override void basla(String alt, Intent i) { if (i.getBooleanExtra("yeni", false)) { Liste x = new Liste(LISTE); x.yeni = true; git(x, false); } }
    @Override void goster() { super.goster(); doldur(); }
    private void doldur() {
        List<A> s = oku();
        int[] n = new int[3];
        for (A x : s) for (int i = 0; i < 3; i++) if (icinde(x, i)) n[i]++;
        l.removeAllViews();
        LinearLayout y = Ui.yatay(a);
        y.addView(ozet("Bugün", "calendar", Ui.mavi, n[0], BUGUN), Ui.lp(0, 84, 1));
        LinearLayout.LayoutParams p = Ui.lp(0, 84, 1);
        p.setMarginStart(Ui.dp(14));
        y.addView(ozet("Tümü", "tepsi", Ui.koyu ? 0xFF5B626A : 0xFF1C1C1E, n[1], TUMU), p);
        l.addView(y, Ui.lp(-1, -2, 0, 6, 0, 14));
        l.addView(ozet("Tamamlandı", "check", Ui.koyu ? 0xFF5B626A : 0xFF8E8E93, n[2], BITEN), Ui.lp(-1, 84));
        l.addView(Ui.yazi(a, Dil.c("Listelerim"), 22, Ui.B, Ui.yazi), Ui.lp(-2, -2, 4, 24, 0, 10));
        LinearLayout o = Ui.satir(a, null, 0, Dil.c("Anımsatıcılar"), null, Ui.deger(a, "" + n[1]), () -> git(new Liste(LISTE)));
        o.setMinimumHeight(Ui.dp(54));
        ImageView i = Ui.simge(a, "list", 18, -1);
        i.setBackground(Ui.kutu(Ui.mavi, 16));
        o.addView(i, 0, Ui.lp(32, 32, 0, 0, 14, 0));
        l.addView(Ui.grup(a, o));
    }
    private View ozet(String ad, String simge, int renk, int n, int tur) {
        FrameLayout k = new FrameLayout(a);
        k.setBackground(Ui.kutu(Ui.kart, 13));
        ImageView i = Ui.simge(a, simge, 19, -1);
        i.setBackground(Ui.kutu(renk, 17));
        k.addView(i, Ui.fp(33, 33, Gravity.TOP | Gravity.START, 12, 11, 0, 0));
        k.addView(Ui.yazi(a, "" + n, 28, Ui.B, Ui.yazi), Ui.fp(-2, -2, Gravity.TOP | Gravity.END, 0, 10, 14, 0));
        k.addView(Ui.yazi(a, Dil.c(ad), 17, Ui.S, Ui.yazi2), Ui.fp(-2, -2, Gravity.BOTTOM | Gravity.START, 12, 0, 0, 11));
        k.setContentDescription(Dil.c(ad) + ", " + n);
        k.setAccessibilityDelegate(new Ui.DugmeErisim());
        k.setOnClickListener(v -> git(new Liste(tur)));
        return Ui.solan(k, 0.55f);
    }

    /** bir liste: satırdaki daireye dokununca tamamlanır, ada dokununca ayrıntıları açılır */
    private static final class Liste extends Ekran {
        private final int tur;
        boolean yeni;
        private List<A> s = new ArrayList<>();
        private LinearLayout l;
        private final Set<A> yeniBiten = new HashSet<>();
        Liste(int tur) { this.tur = tur; }
        @Override String ad() { return Dil.c(new String[]{"Bugün", "Tümü", "Tamamlandı", "Anımsatıcılar"}[tur]); }
        @Override int zemin() { return Ui.bg; }
        @Override boolean buyukBaslik() { return true; }
        @Override int baslikRengi() { return tur == LISTE || tur == BUGUN ? Ui.mavi : Ui.yazi2; }
        @Override View kur() {
            LinearLayout k = Ui.dikey(a);
            Ui.ic(k, 0, 0, 0, 30);
            l = Ui.dikey(a);
            k.addView(l, Ui.lp(-1, 0, 1));
            if (tur != BITEN) altDugme(this, () -> ayrinti(null));
            else sagYazi("Sil", false, () -> { if (s.stream().anyMatch(x -> x.bitti)) Ui.sor(a, "Tamamlananlar silinsin mi?", "Bu işlemi geri alamazsınız.", "Sil", "Vazgeç", true, () -> { s.removeIf(x -> x.bitti); yaz(a, s); doldur(); }); });
            return kaydir(k);
        }
        @Override void goster() { super.goster(); s = oku(); doldur(); if (yeni) { yeni = false; kok.post(() -> ayrinti(null)); } }
        private void doldur() {
            l.removeAllViews();
            int n = 0;
            for (A x : s) if (icinde(x, tur) || yeniBiten.contains(x)) { if (n++ > 0) l.addView(Ui.cizgi(a), Ui.cizgiLp(54)); l.addView(satir(x)); }
            if (n == 0) l.addView(bos(null, null, tur == BITEN ? "Tamamlanan Anımsatıcı Yok" : "Anımsatıcı Yok"), Ui.lp(-1, 420));
        }
        private View satir(A x) {
            LinearLayout o = Ui.yatay(a);
            o.setMinimumHeight(Ui.dp(48));
            Halka h = new Halka(a, x.bitti);
            h.setContentDescription(x.ad + ", " + Dil.c(x.bitti ? "Tamamlandı" : "Yapılacak"));
            h.setOnClickListener(v -> {
                x.bitti = !x.bitti;
                h.git(x.bitti);
                h.performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY);
                yaz(a, s);
                if (x.bitti) { yeniBiten.add(x); h.postDelayed(() -> { if (x.bitti && yeniBiten.remove(x)) o.animate().alpha(0).setDuration(Ui.sure(260)).withEndAction(this::doldur); }, 1100); } else yeniBiten.remove(x);
            });
            o.addView(h, Ui.lp(54, 48));
            LinearLayout t = Ui.dikey(a);
            t.addView(Ui.yazi(a, x.ad, 17, Ui.R, x.bitti ? Ui.yazi2 : Ui.yazi));
            if (x.saat >= 0) t.addView(Ui.yazi(a, Dil.c("Bugün") + " " + Tarih.saat(x.saat, x.dk), 15, Ui.R, Ui.yazi2), Ui.lp(-2, -2, 0, 3, 0, 0));
            Ui.ic(t, 0, 11, 14, 11);
            o.addView(t, Ui.lp(0, -2, 1));
            o.setOnClickListener(v -> ayrinti(x));
            return new Kayar(a, o, Ui.bg, "Sil", Ui.kirmizi, () -> { s.remove(x); yaz(a, s); doldur(); });
        }
        /** x null: yeni anımsatıcı */
        private void ayrinti(A x) {
            A y = x == null ? new A() : x;
            LinearLayout k = Ui.dikey(a);
            Ui.ic(k, 16, 4, 16, 30);
            EditText e = Ui.alan(a, "Başlık", y.ad);
            e.setFilters(new android.text.InputFilter[]{new android.text.InputFilter.LengthFilter(63)});
            LinearLayout g1 = Ui.kart(a);
            g1.addView(e, Ui.lp(-1, 46));
            k.addView(g1, Ui.lp(-1, -2, 0, 0, 0, 22));
            int[] z = {y.saat, y.dk};
            Calendar n = Calendar.getInstance();
            FrameLayout sec = new FrameLayout(a);
            TextView deger = Ui.yazi(a, "", 13, Ui.R, Ui.mavi);
            Runnable guncelle = () -> { deger.setVisibility(z[0] < 0 ? View.GONE : View.VISIBLE); deger.setText(z[0] < 0 ? "" : Tarih.saat(z[0], z[1])); };
            Runnable ac = () -> { sec.removeAllViews(); if (z[0] >= 0) { sec.addView(Ui.cizgi(a), new FrameLayout.LayoutParams(-1, Math.max(1, Ui.dp(0.34f)))); sec.addView(Tekerlek.saat(a, z[0], z[1], false, (h, m) -> { z[0] = h; z[1] = m; guncelle.run(); })); } guncelle.run(); };
            LinearLayout g2 = Ui.kart(a), st = Ui.anahtarli(a, "clock", Ui.mavi, "Saat", null, z[0] >= 0, v -> { if (v) { z[0] = (n.get(Calendar.HOUR_OF_DAY) + 1) % 24; z[1] = 0; Ui.klavye(e, false); } else z[0] = -1; ac.run(); });
            ((LinearLayout) st.getChildAt(1)).addView(deger, Ui.lp(-2, -2, 0, 2, 0, 0));
            st.setMinimumHeight(Ui.dp(56));
            g2.addView(st);
            g2.addView(sec);
            k.addView(g2);
            k.addView(Ui.not(a, "Saat seçerseniz her gün o saatte bir bildirim alırsınız; tamamlayınca durur."));
            ac.run();
            ScrollView kay = new ScrollView(a);
            kay.addView(k);
            Yaprak[] p = new Yaprak[1];
            p[0] = new Yaprak(a, null, x == null ? "Yeni Anımsatıcı" : "Ayrıntılar", "Vazgeç", x == null ? "Ekle" : "Bitti", () -> {
                String t = e.getText().toString().trim();
                Matcher m = Pattern.compile("^(.*\\S)\\s+(\\d{1,2})[:.](\\d{2})$").matcher(t); /* "Su iç 18:30" */
                if (z[0] < 0 && m.matches() && Integer.parseInt(m.group(2)) < 24 && Integer.parseInt(m.group(3)) < 60) { t = m.group(1); z[0] = Integer.parseInt(m.group(2)); z[1] = Integer.parseInt(m.group(3)); }
                if (t.isEmpty()) { p[0].kapat(null); return; }
                y.ad = kisalt(t);
                y.saat = z[0];
                y.dk = z[0] < 0 ? 0 : z[1];
                if (x == null) s.add(y);
                yaz(a, s);
                doldur();
                p[0].kapat(() -> { if (y.saat >= 0) bildirimIzni(a); });
            }, kay, 0.92f).ac();
            if (x == null) Ui.klavye(e, true);
        }
    }
    /** boş daire ↔ içi dolu mavi daire */
    private static final class Halka extends View {
        private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
        private float t;
        private final Yay y;
        Halka(Context c, boolean v) { super(c); t = v ? 1 : 0; y = new Yay(0.28f, 0.7f, t, x -> { t = x; invalidate(); }); }
        void git(boolean v) { y.git(v ? 1 : 0, null); }
        @Override protected void onDraw(Canvas c) {
            float x = getWidth() / 2f, h = getHeight() / 2f, r = Ui.dpf(11);
            p.setStyle(Paint.Style.STROKE);
            p.setStrokeWidth(Ui.dpf(1.5f));
            p.setColor(Ui.karis(Ui.gri3, Ui.mavi, t));
            c.drawCircle(x, h, r, p);
            p.setStyle(Paint.Style.FILL);
            p.setColor(Ui.mavi);
            if (t > 0.01f) c.drawCircle(x, h, Ui.dpf(8) * t, p);
        }
    }
}
