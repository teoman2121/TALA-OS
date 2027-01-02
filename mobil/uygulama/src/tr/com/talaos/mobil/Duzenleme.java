package tr.com.talaos.mobil;

import android.content.*;
import android.content.pm.*;
import android.graphics.*;
import android.graphics.drawable.Drawable;
import android.net.Uri;
import android.provider.Settings;
import android.view.*;
import android.widget.*;
import java.util.*;

/** Ana ekran menüleri: öğe menüsü, kaldırma uyarısı, araç takımı galerisi, ikon görünümü */
final class Duzenleme {
    private Duzenleme() {}
    /** kendi uygulamalarımızın hızlı eylemleri: uygulama, ad, simge, yol, ek ad, ek değer */
    private static final Object[][] HIZLI = {{"notlar", "Yeni Not", "compose", "notlar", "yeni", true}, {"animsatici", "Yeni Anımsatıcı", "plus", "animsatici", "yeni", true}, {"takvim", "Etkinlik Ekle", "plus", "takvim", "yeni", true},
        {"saat", "Sayaç Başlat", "timer", "saat", "sekme", 3}, {"saat", "Kronometre", "stopwatch", "saat", "sekme", 2}, {"saat", "Alarm", "clock", "saat", "sekme", 1}, {"hesap", "Son Sonucu Kopyala", "copy", "", "", 0}};

    static Menu ogeMenusu(Ev ev, View v, Duzen.Y o, Runnable bitince) {
        List<Menu.S> l = new ArrayList<>();
        Uygulamalar.U u = o.t == 'u' ? Uygulamalar.harita.get(o.k) : null;
        if (u != null) {
            for (Object[] h : HIZLI) if (h[0].equals(u.kimlik)) {
                if (h[3].equals("")) { String s = Ayar.yerel.getString("hesap_son", ""); if (!s.isEmpty()) l.add(new Menu.S((String) h[1], (String) h[2], () -> { ev.getSystemService(ClipboardManager.class).setPrimaryClip(ClipData.newPlainText("", s)); Ui.kisa(ev, "Kopyalandı"); })); continue; }
                Intent i = new Intent();
                if (h[5] instanceof Boolean) i.putExtra((String) h[4], (boolean) h[5]); else i.putExtra((String) h[4], (int) h[5]);
                l.add(new Menu.S((String) h[1], (String) h[2], () -> ev.tala((String) h[3], i)));
            }
            kisayollar(ev, u, l);
        }
        boolean ana = ev.duzen.l.contains(o) || ev.duzen.dock.contains(o), ilk = l.isEmpty();
        if (o.t == 'w') for (String[] t : Arac.TUR) if (t[0].equals(o.k) && !t[3].isEmpty()) { l.add(new Menu.S("Küçük", "kucuk", () -> boyut(ev, o, 2)).secili(o.w == 2)); l.add(new Menu.S("Orta", "orta", () -> boyut(ev, o, 4)).secili(o.w == 4)); ilk = false; }
        if (ana) { Menu.S s = new Menu.S("Ana Ekranı Düzenle", "apps", () -> ev.duzen(true)); l.add(ilk ? s : s.bolum()); }
        else if (u != null && !ev.duzen.var(o.k)) { Menu.S s = new Menu.S("Ana Ekrana Ekle", "plus", () -> { ev.duzen.ekle(new Duzen.Y('u', o.k), Math.max(0, ev.duzen.sayfa() - 1)); ev.duzenDegisti(); Ui.kisa(ev, "Ana ekrana eklendi"); }); l.add(ilk ? s : s.bolum()); }
        if (o.t == 'k') l.add(new Menu.S("Yeniden Adlandır", "pencil", () -> Ui.girdi(ev, "Klasör Adı", "Ad", o.k, "Kaydet", a -> { o.k = a; ev.duzenDegisti(); })));
        if (u != null && u.paket != null) l.add(new Menu.S("Uygulama Bilgisi", "info", () -> ev.ac(new Intent(Settings.ACTION_APPLICATION_DETAILS_SETTINGS, Uri.fromParts("package", u.paket, null)))));
        if (ana) l.add(new Menu.S(o.t == 'w' ? "Araç Takımını Kaldır" : o.t == 'k' ? "Klasörü Kaldır" : "Uygulamayı Kaldır", "eksifill", () -> kaldirSor(ev, o)).sil());
        else if (u != null && !u.yerli && u.kurulum > 0) l.add(new Menu.S("Uygulamayı Sil", "trash", () -> paketSil(ev, u)).sil());
        RectF r = new RectF();
        ((Kaynak) v).yer(r);
        v.setPressed(false);
        return Menu.ac(ev, r, v instanceof Oge ? ((Oge) v).gorunum() : ((Arac) v).gorunum(), l, bitince);
    }
    /** Android uygulamalarının kendi kısayolları (ör. "Yeni sekme") */
    private static void kisayollar(Ev ev, Uygulamalar.U u, List<Menu.S> l) {
        LauncherApps a = ev.getSystemService(LauncherApps.class);
        if (u.paket == null) return;
        try {
            if (!a.hasShortcutHostPermission()) return;
            List<ShortcutInfo> s = a.getShortcuts(new LauncherApps.ShortcutQuery().setPackage(u.paket).setQueryFlags(LauncherApps.ShortcutQuery.FLAG_MATCH_DYNAMIC | LauncherApps.ShortcutQuery.FLAG_MATCH_MANIFEST), u.kul != null ? u.kul : android.os.Process.myUserHandle());
            if (s == null) return;
            s = new ArrayList<>(s);
            s.sort((x, y) -> x.isDeclaredInManifest() != y.isDeclaredInManifest() ? (x.isDeclaredInManifest() ? -1 : 1) : Integer.compare(x.getRank(), y.getRank()));
            for (ShortcutInfo i : s.subList(0, Math.min(4, s.size()))) {
                if (!i.isEnabled() || i.getShortLabel() == null) continue;
                Menu.S m = new Menu.S(i.getShortLabel().toString(), null, () -> { try { a.startShortcut(i, null, null); } catch (RuntimeException e) { Ui.kisa(ev, "Uygulama açılamadı."); } });
                Drawable d = a.getShortcutIconDrawable(i, 0);
                if (d != null) { int n = Ui.dp(24); m.resim = Bitmap.createBitmap(n, n, Bitmap.Config.ARGB_8888); d.setBounds(0, 0, n, n); d.draw(new Canvas(m.resim)); }
                l.add(m);
            }
        } catch (RuntimeException ignored) { }
    }
    private static void boyut(Ev ev, Duzen.Y o, int w) {
        if (o.w == w) return;
        Duzen.Y n = new Duzen.Y('w', o.k);
        n.w = w;
        n.h = 2;
        ev.duzen.l.remove(o);
        ev.duzen.koy(n, o.s, w == 4 ? 0 : o.x, o.y);
        ev.duzenDegisti();
    }
    private static void paketSil(Ev ev, Uygulamalar.U u) { ev.ac(new Intent(Intent.ACTION_DELETE, Uri.fromParts("package", u.paket, null))); }
    static void kaldirSor(Ev ev, Duzen.Y o) {
        Runnable ana = () -> { ev.duzen.l.remove(o); ev.duzen.dock.remove(o); ev.duzenDegisti(); };
        if (o.t == 'w') { for (String[] t : Arac.TUR) if (t[0].equals(o.k)) Ui.sor(ev, Dil.f("“%s” araç takımı kaldırılsın mı?", Dil.c(t[1])), "Araç takımını kaldırmak uygulamasını ya da verilerini silmez.", "Kaldır", "Vazgeç", true, ana); return; }
        if (o.t == 'k') { Ui.sor(ev, Dil.f("“%s” klasörü kaldırılsın mı?", o.k), "İçindeki uygulamalar Uygulama Arşivi’nde kalır.", "Kaldır", "Vazgeç", true, ana); return; }
        Uygulamalar.U u = Uygulamalar.harita.get(o.k);
        if (u == null) { ana.run(); return; }
        boolean sil = !u.yerli && u.kurulum > 0;
        Uyari.sec(ev, Dil.f("“%s” kaldırılsın mı?", u.ad()), "Ana ekrandan kaldırırsanız uygulama, Uygulama Arşivi’nde kalır.", new String[]{sil ? "Uygulamayı Sil" : null, "Ana Ekrandan Kaldır"}, 0, i -> { if (i == 0) paketSil(ev, u); else ana.run(); });
    }
    /** düzenleme kipinde sol üstteki düğme */
    static void menu(Ev ev, View d) {
        Menu.ac(ev, d, new Menu.S("Araç Takımı Ekle", "apprect", () -> galeri(ev)), new Menu.S("Özelleştir", "brush", () -> ozellestir(ev)), new Menu.S("Duvar Kâğıdını Düzenle", "wall", () -> { ev.duzen(false); ev.tala("ayarlar/duvar", null); }));
    }
    private static void galeri(Ev ev) {
        LinearLayout l = Ui.dikey(ev);
        Ui.ic(l, 20, 4, 20, 30);
        Yaprak[] y = new Yaprak[1];
        float w = (ev.boyW() / Ui.yogunluk - 40 - 18) / 2;
        for (String[] t : Arac.TUR) {
            l.addView(Ui.yazi(ev, Dil.c(t[1]), 20, Ui.B, Ui.yazi), Ui.lp(-2, -2, 0, 12, 0, 10));
            LinearLayout s = Ui.yatay(ev);
            s.addView(ornek(ev, t[0], 2, y), Ui.lp(w, w));
            l.addView(s);
            if (!t[3].isEmpty()) l.addView(ornek(ev, t[0], 4, y), Ui.lp(-1, w, 0, 14, 0, 0));
        }
        ScrollView s = new ScrollView(ev);
        s.setVerticalScrollBarEnabled(false);
        s.addView(l);
        y[0] = new Yaprak(ev, null, "Araç Takımları", "Vazgeç", null, null, s, 0.92f).ac();
    }
    private static View ornek(Ev ev, String tur, int en, Yaprak[] y) {
        Arac a = new Arac(ev, tur, en, null, 60, false);
        a.setOnClickListener(v -> y[0].kapat(() -> {
            Duzen.Y o = new Duzen.Y('w', tur);
            o.w = en;
            o.h = 2;
            ev.duzen.koy(o, Math.max(0, ev.sayfalar.sayfa), 0, 0);
            ev.duzenDegisti();
        }));
        return a;
    }
    /** iOS 18: ikon boyu ve görünümü */
    private static void ozellestir(Ev ev) {
        LinearLayout l = Ui.dikey(ev);
        Ui.ic(l, 20, 4, 20, 30);
        l.addView(new Ui.Parcali(ev, new String[]{"Küçük", "Büyük"}, Ayar.acik("ikon_buyuk", false) ? 1 : 0, i -> { Ayar.acikYaz("ikon_buyuk", i == 1); ev.gorunumDegisti(); }), Ui.lp(-1, 32, 0, 2, 0, 20));
        LinearLayout d = Ui.yatay(ev), ton = Ui.dikey(ev);
        String[] ad = {"Otomatik", "Koyu", "Açık", "Renklendirilmiş", "Cam"};
        Runnable[] ciz = new Runnable[1];
        ImageView[] sonuncu = new ImageView[1];
        ciz[0] = () -> {
            d.removeAllViews();
            int sec = Ayar.yerel.getInt("ikon_kip", 0);
            for (int i = 0; i < 5; i++) {
                int n = i;
                LinearLayout o = Ui.dikey(ev);
                o.setGravity(Gravity.CENTER_HORIZONTAL);
                ImageView r = new ImageView(ev);
                if (i == 3) sonuncu[0] = r;
                int kip = i == 0 ? (Ui.koyu ? 1 : 0) : i == 1 ? 1 : i == 2 ? 0 : 2;
                r.setImageBitmap(i == 4 ? Ikonlar.ornekCam(ev, "animsatici") : Ikonlar.ornek(ev, "animsatici", kip));
                o.addView(r, Ui.lp(56, 56));
                TextView t = Ui.ortala(Ui.yazi(ev, Dil.c(ad[i]), 12, sec == i ? Ui.S : Ui.R, sec == i ? Ui.mavi : Ui.yazi));
                t.setMaxLines(1);
                t.setAutoSizeTextTypeUniformWithConfiguration(8, 12, 1, android.util.TypedValue.COMPLEX_UNIT_SP); /* uzun ad beşte bire sığsın */
                o.addView(t, Ui.lp(-1, 17, 0, 8, 0, 0));
                o.setOnClickListener(v -> { Ayar.yerel.edit().putInt("ikon_kip", n).apply(); ev.gorunumDegisti(); ciz[0].run(); });
                d.addView(o, Ui.lp(0, -2, 1));
            }
            ton.setVisibility(sec == 3 ? View.VISIBLE : View.GONE);
        };
        ciz[0].run();
        l.addView(d);
        float[] h = new float[3];
        Color.colorToHSV(Ikonlar.ton(), h);
        Ui.Kaydirici[] k = new Ui.Kaydirici[2];
        /* parmak kayarken ikonlar, örnek ve çubuklar o rengi alır; kalkınca kaydedilir */
        Ui.Kayan renk = (v, b) -> {
            int t = Color.HSVToColor(h);
            for (Ui.Kaydirici x : k) x.renk(t);
            if (b) { Ayar.yerel.edit().putInt("ikon_ton", t).apply(); ev.tonBitti(); ciz[0].run(); return; }
            ev.tonCanli(t);
            if (sonuncu[0] != null) sonuncu[0].setImageBitmap(Ikonlar.ornek(ev, "animsatici", 2));
        };
        k[0] = new Ui.Kaydirici(ev, h[0] / 360, Ikonlar.ton(), (v, b) -> { h[0] = v * 359; renk.oldu(v, b); });
        k[1] = new Ui.Kaydirici(ev, h[1], Ikonlar.ton(), (v, b) -> { h[1] = v; renk.oldu(v, b); });
        ton.addView(k[0], Ui.lp(-1, 44, 0, 14, 0, 0));
        ton.addView(k[1], Ui.lp(-1, 44));
        l.addView(ton);
        new Yaprak(ev, null, "Özelleştir", null, "Bitti", null, l, 0.46f).ac();
    }
}
