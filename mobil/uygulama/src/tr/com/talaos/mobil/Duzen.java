package tr.com.talaos.mobil;

import java.util.*;
import org.json.*;

/** Ana ekran düzeni (iOS 18): ikonlar ızgarada istenen hücrede durur, arada boşluk kalabilir. Ö: uygulama, klasör ya da araç takımı. */
final class Duzen {
    static final class Y {
        char t; /* u uygulama, k klasör, w araç takımı */
        String k; /* uygulama kimliği, klasör adı ya da araç türü */
        List<String> ic = new ArrayList<>(); /* klasördekiler */
        int s, x, y, w = 1, h = 1;
        Y(char t, String k) { this.t = t; this.k = k; }
        boolean kapsar(int px, int py) { return px >= x && px < x + w && py >= y && py < y + h; }
        boolean kesisir(int ox, int oy, int ow, int oh) { return ox < x + w && x < ox + ow && oy < y + h && y < oy + oh; }
    }
    static final int SUT = 4, DOCK = 4;
    int sat = 6;
    final List<Y> l = new ArrayList<>(), dock = new ArrayList<>();

    int sayfa() { int n = 0; for (Y o : l) n = Math.max(n, o.s); return n + 1; }
    Y bul(int s, int x, int y) { for (Y o : l) if (o.s == s && o.kapsar(x, y)) return o; return null; }
    private boolean bos(int s, int x, int y, int w, int h, Y haric) {
        if (x + w > SUT || y + h > sat) return false;
        for (Y o : l) if (o != haric && o.s == s && o.kesisir(x, y, w, h)) return false;
        return true;
    }
    /** s'den başlayarak okuma sırasındaki ilk boş yer */
    int[] ilkBos(int s, int w, int h) {
        for (;; s++) for (int y = 0; y + h <= sat; y++) for (int x = 0; x + w <= SUT; x++) if (bos(s, x, y, w, h, null)) return new int[]{s, x, y};
    }
    Y ekle(Y o, int s) { int[] b = ilkBos(s, o.w, o.h); o.s = b[0]; o.x = b[1]; o.y = b[2]; l.add(o); return o; }
    boolean var(String kimlik) { for (List<Y> d : Arrays.asList(l, dock)) for (Y o : d) if (o.t == 'u' && o.k.equals(kimlik) || o.ic.contains(kimlik)) return true; return false; }
    void kaldir(String kimlik) {
        for (List<Y> d : Arrays.asList(l, dock)) {
            d.removeIf(o -> o.t == 'u' && o.k.equals(kimlik));
            for (Y o : d) o.ic.remove(kimlik);
            d.removeIf(o -> o.t == 'k' && o.ic.isEmpty());
        }
    }
    /** boş kalan sayfaları kapatır */
    void sikistir() {
        for (int s = 0; s < sayfa(); s++) { int n = 0; for (Y o : l) if (o.s == s) n++; if (n == 0 && sayfa() > 1) { for (Y o : l) if (o.s > s) o.s--; s--; } }
    }
    /** öğeyi hücreye koyar; dolu yerdekiler en yakın boşluğa doğru birer kayar */
    void koy(Y o, int s, int x, int y) {
        l.remove(o);
        if (o.w > 1 || o.h > 1) {
            x = Math.max(0, Math.min(SUT - o.w, x));
            y = Math.max(0, Math.min(sat - o.h, y));
            List<Y> c = new ArrayList<>();
            for (Y q : l) if (q.s == s && q.kesisir(x, y, o.w, o.h)) c.add(q);
            l.removeAll(c);
            o.s = s; o.x = x; o.y = y;
            l.add(o);
            c.sort((a, b) -> a.y != b.y ? a.y - b.y : a.x - b.x);
            for (Y q : c) ekle(q, s);
            return;
        }
        List<int[]> h = new ArrayList<>();
        List<Y> d = new ArrayList<>();
        int hedef = -1;
        float en = 1e9f;
        for (int yy = 0; yy < sat; yy++) for (int xx = 0; xx < SUT; xx++) {
            Y q = bul(s, xx, yy);
            if (q != null && (q.w > 1 || q.h > 1)) continue;
            float u = (xx - x) * (xx - x) + (yy - y) * (yy - y);
            if (u < en) { en = u; hedef = h.size(); }
            h.add(new int[]{xx, yy});
            d.add(q);
        }
        if (hedef < 0) { ekle(o, s + 1); return; }
        if (d.get(hedef) != null) {
            int sag = hedef, sol = hedef;
            while (sag < d.size() && d.get(sag) != null) sag++;
            while (sol >= 0 && d.get(sol) != null) sol--;
            boolean sv = sag < d.size(), lv = sol >= 0;
            if (sv && (!lv || sag - hedef <= hedef - sol)) for (int i = sag; i > hedef; i--) tasi(d.get(i - 1), h.get(i));
            else if (lv) for (int i = sol; i < hedef; i++) tasi(d.get(i + 1), h.get(i));
            else { /* sayfa dolu: sondaki sonraki sayfaya geçer */
                Y son = d.get(d.size() - 1);
                for (int i = d.size() - 1; i > hedef; i--) tasi(d.get(i - 1), h.get(i));
                l.remove(son);
                ekle(son, s + 1);
            }
        }
        o.s = s; o.x = h.get(hedef)[0]; o.y = h.get(hedef)[1];
        l.add(o);
    }
    private static void tasi(Y o, int[] h) { o.x = h[0]; o.y = h[1]; }

    /* ---- kayıt ---- */
    private static JSONObject yaz(Y o) throws JSONException { JSONObject j = new JSONObject().put("t", "" + o.t).put("k", o.k).put("s", o.s).put("x", o.x).put("y", o.y).put("w", o.w).put("h", o.h); if (o.t == 'k') j.put("i", new JSONArray(o.ic)); return j; }
    private static Y oku(JSONObject j) throws JSONException {
        Y o = new Y(j.getString("t").charAt(0), j.getString("k"));
        o.s = j.optInt("s"); o.x = j.optInt("x"); o.y = j.optInt("y"); o.w = Math.max(1, j.optInt("w", 1)); o.h = Math.max(1, j.optInt("h", 1));
        JSONArray i = j.optJSONArray("i");
        for (int n = 0; i != null && n < i.length(); n++) o.ic.add(i.getString(n));
        return o;
    }
    String metin() {
        try {
            JSONArray a = new JSONArray(), b = new JSONArray();
            for (Y o : l) a.put(yaz(o));
            for (Y o : dock) b.put(yaz(o));
            return new JSONObject().put("s", a).put("d", b).toString();
        } catch (JSONException e) { return ""; }
    }
    void oku(String m) {
        l.clear();
        dock.clear();
        try {
            JSONObject j = new JSONObject(m);
            JSONArray a = j.getJSONArray("s"), b = j.getJSONArray("d");
            for (int i = 0; i < a.length(); i++) l.add(oku(a.getJSONObject(i)));
            for (int i = 0; i < b.length(); i++) dock.add(oku(b.getJSONObject(i)));
        } catch (JSONException e) { l.clear(); dock.clear(); }
    }
    void kaydet() { Ayar.yerel.edit().putString("duzen18", metin()).apply(); }
    private static Y arac(String tur, int s, int x, int y, int w) { Y o = new Y('w', tur); o.s = s; o.x = x; o.y = y; o.w = w; o.h = 2; return o; }
    /** ilk düzen: yeni bir iPhone'daki gibi; telefona sonradan yüklenen uygulamalar sonraki sayfalarda */
    private void ilk() {
        l.clear();
        dock.clear();
        l.add(arac("hava", 0, 0, 0, 2));
        l.add(arac("takvim", 0, 2, 0, 2));
        for (String k : "takvim,fotograflar,kamera,posta,notlar,animsatici,saat,haritalar,kisiler,magaza,hesap,ayarlar,dosyalar,hava,pusula,cizim".split(",")) if (Uygulamalar.harita.containsKey(k)) ekle(new Y('u', k), 0);
        for (String k : "telefon,tarayici,mesajlar,muzik".split(",")) if (Uygulamalar.harita.containsKey(k)) dock.add(new Y('u', k));
        List<Uygulamalar.U> y = new ArrayList<>();
        for (Uygulamalar.U u : Uygulamalar.liste) if (!u.yerli && u.kurulum > 0) y.add(u);
        y.sort((a, b) -> Long.compare(a.kurulum, b.kurulum));
        for (Uygulamalar.U u : y) ekle(new Y('u', u.kimlik), 1);
        Y k = new Y('k', Dil.c("İzlenceler"));
        for (String x : "terminal,gorev,metin,satranc,masa,destek".split(",")) k.ic.add(x);
        ekle(k, 1);
    }
    /** kayıttan okur; satır sayısı ekrana göre değişebilir, sığmayanlar sonraki boş yere geçer */
    void yukle(int satir) {
        sat = satir;
        oku(Ayar.yerel.getString("duzen18", ""));
        if (l.isEmpty() && dock.isEmpty()) { ilk(); kaydet(); }
        List<Y> t = new ArrayList<>();
        for (Y o : new ArrayList<>(l)) if (o.y + o.h > sat || o.x + o.w > SUT) { l.remove(o); t.add(o); }
        for (Y o : t) { o.h = Math.min(o.h, sat); ekle(o, o.s); }
        /* kaldırılmış uygulamalar gösterilmez ama kaydı durur: geçici olarak erişilemiyor olabilirler */
    }
    /** yeni yüklenen uygulama son sayfadaki ilk boş yere gelir */
    boolean yeniler(Set<String> bilinen) {
        boolean d = false;
        if (!Ayar.acik("yeni_ekle", true)) return false; /* yalnızca Uygulama Arşivi'nde */
        for (Uygulamalar.U u : Uygulamalar.liste) if (!u.yerli && u.kurulum > 0 && !bilinen.contains(u.kimlik) && !var(u.kimlik)) { ekle(new Y('u', u.kimlik), Math.max(1, sayfa() - 1)); d = true; }
        return d;
    }
}
