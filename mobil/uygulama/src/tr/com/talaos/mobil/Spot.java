package tr.com.talaos.mobil;

import android.content.*;
import android.graphics.Bitmap;
import android.net.Uri;
import android.view.*;
import android.widget.*;
import java.io.File;
import java.util.*;

/** Spotlight: arama alanı klavyenin üstünde, öneriler ve sonuçlar yukarıda */
final class Spot extends Panel {
    private final Ui.Arama ara;
    private final LinearLayout sonuc;
    private final ScrollView kay;
    private Runnable ilk;
    Spot(Ev ev) {
        super(ev, 0.42f, 0.92f);
        LinearLayout l = Ui.dikey(ev);
        kay = new ScrollView(ev);
        kay.setVerticalScrollBarEnabled(false);
        sonuc = Ui.dikey(ev);
        Ui.ic(sonuc, 16, 0, 16, 20);
        kay.addView(sonuc);
        kay.setOnClickListener(v -> kapat());
        l.addView(kay, Ui.lp(-1, 0, 1));
        ara = new Ui.Arama(ev, "Ara", -1, 0xB3EBEBF5, 0x4DFFFFFF, this::bul);
        ara.setBackground(Ui.kutu(0x40FFFFFF, 14));
        ara.e.setImeOptions(android.view.inputmethod.EditorInfo.IME_ACTION_GO | android.view.inputmethod.EditorInfo.IME_FLAG_NO_EXTRACT_UI);
        ara.e.setOnEditorActionListener((v, i, e) -> { if (ilk != null) ilk.run(); return true; });
        l.addView(ara, Ui.lp(-1, 48, 12, 6, 12, 8));
        ic.addView(l, new LayoutParams(-1, -1));
    }
    void paylar() { ic.setPadding(0, ev.ustPay + Ui.dp(4), 0, Math.max(ev.klavye, ev.altPay)); }
    @Override boolean kapanabilir() { return !kayar(kay, 1); }
    @Override void hazirlan() { paylar(); ara.e.setHint(Dil.c("Ara")); bul(ara.e.getText().toString()); }
    @Override void acildi() { Ui.klavye(ara.e, true); }
    @Override void kapandi() { ara.e.setText(""); ara.e.clearFocus(); }
    @Override void git(float h, float hiz) { if (h == 0) Ui.klavye(ara.e, false); super.git(h, hiz); }
    @Override void ciz(float t) {
        float e = Ui.sinir(t, 0, 1);
        ev.panelBulanik(e, 0.34f);
        ic.setAlpha(Ui.sinir(e * 1.5f - 0.2f, 0, 1));
        kay.setTranslationY((1 - t) * -Ui.dpf(56));
        kay.setScaleX(0.94f + 0.06f * t);
        kay.setScaleY(0.94f + 0.06f * t);
        ara.setTranslationY((1 - t) * Ui.dpf(40));
    }
    private LinearLayout kart(String ad) {
        TextView t = Ui.yazi(ev, Dil.c(ad), 17, Ui.S, -1);
        sonuc.addView(t, Ui.lp(-2, -2, 4, 14, 0, 8));
        LinearLayout k = Ui.dikey(ev);
        k.setBackground(SiviCam.zemin(new Kose.Zemin(Ui.koyu ? 0x521C1C1E : 0x33FFFFFF, 16), 16));
        sonuc.addView(k, Ui.lp(-1, -2));
        return k;
    }
    private void satir(LinearLayout k, Bitmap b, String ad, String alt, Runnable r) {
        if (k.getChildCount() > 0) { View c = new View(ev); c.setBackgroundColor(0x26FFFFFF); k.addView(c, Ui.cizgiLp(62)); }
        LinearLayout o = Ui.yatay(ev);
        Ui.ic(o, 12, 8, 14, 8);
        o.setMinimumHeight(Ui.dp(54));
        ImageView i = new ImageView(ev);
        i.setImageBitmap(b);
        o.addView(i, Ui.lp(38, 38, 0, 0, 12, 0));
        LinearLayout t = Ui.dikey(ev);
        t.addView(Ui.tek(Ui.yazi(ev, ad, 17, Ui.R, -1)));
        if (alt != null && !alt.isEmpty()) t.addView(Ui.tek(Ui.yazi(ev, alt, 14, Ui.R, 0xB3EBEBF5)), Ui.lp(-1, -2, 0, 2, 0, 0));
        o.addView(t, Ui.lp(0, -2, 1));
        Ui.solan(o, 0.5f);
        o.setOnClickListener(v -> r.run());
        if (ilk == null) ilk = r;
        k.addView(o, Ui.lp(-1, -2));
    }
    private LinearLayout ikonlar(List<Uygulamalar.U> l) {
        LinearLayout k = Ui.dikey(ev);
        for (int y = 0; y * 4 < l.size(); y++) {
            LinearLayout s = Ui.yatay(ev);
            s.setClipChildren(false);
            for (int x = 0; x < 4; x++) {
                int n = y * 4 + x;
                if (n < l.size()) { Oge o = new Oge(ev, 60, true).uygulama(l.get(n)); ev.baglanArsiv(o); if (ilk == null && !ara.e.getText().toString().isEmpty()) ilk = o::performClick; s.addView(o, Ui.lp(0, 98, 1)); } else s.addView(new View(ev), Ui.lp(0, 98, 1));
            }
            k.addView(s, Ui.lp(-1, -2));
        }
        return k;
    }
    private void git(Runnable r) { Ui.klavye(ara.e, false); r.run(); kapat(); }
    private void bul(String s) {
        String q = Ui.duz(s.trim());
        sonuc.removeAllViews();
        ilk = null;
        if (q.isEmpty()) { LinearLayout k = kart("Öneriler"); Ui.ic(k, 4, 4, 4, 0); k.addView(ikonlar(Uygulamalar.oneriler(8))); return; }
        String h = Hesap.sonuc(s);
        if (h != null) satir(kart("Hesap Makinesi"), Ikonlar.simdi(ev, "hesap"), s.trim() + " = " + h, Dil.c("Kopyalamak için dokunun"), () -> { ev.getSystemService(ClipboardManager.class).setPrimaryClip(ClipData.newPlainText("", h)); Ui.kisa(ev, "Kopyalandı"); });
        List<Uygulamalar.U> on = new ArrayList<>(), ar = new ArrayList<>();
        for (Uygulamalar.U u : Uygulamalar.liste) { String a = Ui.duz(u.ad()); if (a.startsWith(q)) on.add(u); else if (a.contains(q) || u.yerli && Ui.duz(u.ad).contains(q)) ar.add(u); }
        on.addAll(ar);
        if (!on.isEmpty()) { LinearLayout k = kart("Uygulamalar"); Ui.ic(k, 4, 4, 4, 0); k.addView(ikonlar(on.subList(0, Math.min(4, on.size())))); }
        LinearLayout k = null;
        for (String[] a : Ayarlar.SAYFALAR) if (Ui.duz(Dil.c(a[1])).contains(q) || Ui.duz(a[1]).contains(q)) { if (k == null) k = kart("Ayarlar"); satir(k, Ikonlar.simdi(ev, "ayarlar"), Dil.c(a[1]), null, () -> git(() -> ev.tala("ayarlar/" + a[0], null))); }
        k = null;
        int n = 0;
        for (File f : Notlar.dosyalar()) { String t = Dosya.oku(f); if (!Ui.duz(t).contains(q) || n++ == 4) continue; if (k == null) k = kart("Notlar"); satir(k, Ikonlar.simdi(ev, "notlar"), Notlar.baslik(t), Notlar.ozet(t), () -> git(() -> ev.tala("notlar", new Intent().putExtra("dosya", f.getName())))); }
        List<File> d = new ArrayList<>();
        dosyaAra(Dosya.kok, q, d, 0);
        k = null;
        for (File f : d) { if (k == null) k = kart("Dosyalar"); satir(k, Ikonlar.simdi(ev, "dosyalar"), f.getName(), f.isDirectory() ? Dil.c("Klasör") : Dosya.boy(f.length()), () -> git(() -> ev.tala("dosyalar", new Intent().putExtra("yol", f.getPath())))); }
        satir(kart("Web’de Ara"), Ikonlar.simdi(ev, "tarayici"), s.trim(), Dil.c("İnternette ara"), () -> git(() -> {
            Intent i = new Intent(Intent.ACTION_WEB_SEARCH).putExtra("query", s.trim());
            ev.ac(i.resolveActivity(ev.getPackageManager()) != null ? i : new Intent(Intent.ACTION_VIEW, Uri.parse("https://duckduckgo.com/?q=" + Uri.encode(s.trim()))));
        }));
    }
    private static void dosyaAra(File d, String q, List<File> l, int derin) {
        for (File f : Dosya.liste(d)) {
            if (l.size() >= 5) return;
            if (f.getName().equals("TALA") && derin == 0) continue;
            if (Ui.duz(f.getName()).contains(q)) l.add(f);
            if (f.isDirectory() && derin < 5) dosyaAra(f, q, l, derin + 1);
        }
    }
}
