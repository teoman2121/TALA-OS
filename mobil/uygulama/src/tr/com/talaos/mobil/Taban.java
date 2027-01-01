package tr.com.talaos.mobil;

import android.app.Activity;
import android.content.Intent;
import android.view.*;
import android.widget.FrameLayout;
import java.util.*;

/** Pencereleri taşıyan etkinliklerin ortak yanı: üste açılan katlar, sonuç ve izin bekleme */
abstract class Taban extends Activity {
    interface Sonuc { void geldi(int kod, Intent i); }
    int ustPay, altPay, klavye;
    private final Map<Integer, Sonuc> bekleyen = new HashMap<>();
    private int istekNo = 100;
    private final ArrayList<Object[]> katlar = new ArrayList<>(); /* {görünüm, kapatan iş} */

    /** uyarı, menü ve sayfaların eklendiği en üst kat */
    abstract FrameLayout ustKat();
    /** menü açılınca bulanıklaşan içerik */
    abstract View arkaKat();
    /** kendi uygulamalarımızdan birini açar; yol: "ayarlar/duvar" gibi */
    abstract void tala(String yol, Intent ek);
    /** durum çubuğundaki yazılar koyu mu açık mı */
    abstract void cubuklar(boolean koyuYazi);
    /** dil ya da görünüm değişti */
    abstract void gorunumDegisti();

    void katEkle(View v, Runnable kapat) { katlar.add(new Object[]{v, kapat}); ustKat().addView(v, new FrameLayout.LayoutParams(-1, -1)); v.setPadding(0, 0, 0, klavye); }
    void katCikar(View v) { katlar.removeIf(k -> k[0] == v); ustKat().removeView(v); }
    boolean katVar() { return !katlar.isEmpty(); }
    /** en üstteki katı kapatır (geri hareketi, ana ekran tuşu) */
    boolean katGeri() { if (katlar.isEmpty()) return false; ((Runnable) katlar.get(katlar.size() - 1)[1]).run(); return true; }
    void katlariKapat() { for (Object[] k : new ArrayList<>(katlar)) ustKat().removeView((View) k[0]); katlar.clear(); Bulanik.yap(arkaKat(), 0); }
    /** klavye açılınca katların altı yukarı çekilir */
    void katPay() { for (Object[] k : katlar) ((View) k[0]).setPadding(0, 0, 0, klavye); }

    void iste(Intent i, Sonuc s) {
        bekleyen.put(++istekNo, s);
        try { startActivityForResult(i, istekNo); } catch (RuntimeException e) { bekleyen.remove(istekNo); Ui.kisa(this, "Bunu açabilecek uygulama yok."); }
    }
    @Override protected void onActivityResult(int n, int kod, Intent i) { super.onActivityResult(n, kod, i); Sonuc s = bekleyen.remove(n); if (s != null) s.geldi(kod, i); }
    void izin(String[] p, Sonuc s) { bekleyen.put(++istekNo, s); requestPermissions(p, istekNo); }
    @Override public void onRequestPermissionsResult(int n, String[] p, int[] r) {
        super.onRequestPermissionsResult(n, p, r);
        Sonuc s = bekleyen.remove(n);
        boolean ok = r.length > 0;
        for (int x : r) ok &= x == 0;
        if (s != null) s.geldi(ok ? RESULT_OK : RESULT_CANCELED, null);
    }
    boolean ac(Intent i) { try { startActivity(i); return true; } catch (RuntimeException e) { Ui.kisa(this, "Bunu açabilecek uygulama yok."); return false; } }
}
