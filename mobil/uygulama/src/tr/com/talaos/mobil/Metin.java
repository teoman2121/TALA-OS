package tr.com.talaos.mobil;

import android.content.Intent;
import android.net.Uri;
import android.view.View;
import android.widget.EditText;
import java.io.*;
import java.nio.charset.StandardCharsets;

/** Metin Düzenleyici */
final class Metin extends Ekran {
    private File f;
    private String metin = "", kayitli = "";
    private EditText e;
    Metin(File f) { this.f = f; if (f != null) metin = kayitli = Dosya.oku(f); }
    @Override String ad() { return f == null ? Dil.c("Adsız") : f.getName(); }
    @Override boolean buyukBaslik() { return false; }
    @Override int zemin() { return Ui.bg; }
    @Override View kur() {
        if (p.sira(this) == 0) solda.addView(Ui.simgeDugme(a, "folder", Ui.vurgu, "Aç", () -> git(new Dosyalar(new File(Dosya.kok, "Belgeler")))), Ui.lp(44, 44));
        sag("share", "Paylaş", () -> Notlar.paylas(a, metin));
        sagYazi("Kaydet", true, this::kaydet);
        e = Notlar.Duzenleyici.yaziAlani(a, metin);
        e.setHint(Dil.c("Yazmaya başlayın"));
        e.addTextChangedListener(new Ui.Izle(s -> metin = s));
        return e;
    }
    @Override void altPay(int b) { e.setPadding(e.getPaddingLeft(), e.getPaddingTop(), e.getPaddingRight(), b + Ui.dp(16)); }
    @Override void basla(String alt, Intent i) {
        String u = i.getStringExtra("uri");
        if (u == null) return;
        try (InputStream s = a.getContentResolver().openInputStream(Uri.parse(u))) {
            byte[] b = Dosya.hepsi(s);
            if (b.length > 1 << 20) { Ui.bildir(a, "Dosya çok büyük", "En fazla 1 MB'lık metin dosyaları açılabilir."); return; }
            metin = new String(b, StandardCharsets.UTF_8); /* kaydedilince Belgeler'e kopya yazılır */
            e.setText(metin);
        } catch (IOException | RuntimeException x) { Ui.bildir(a, "Dosya açılamadı", "Dosyayı paylaşan uygulama erişim vermemiş olabilir."); }
    }
    private void kaydet() {
        if (f != null) { yaz(); return; }
        Ui.girdi(a, "Farklı Kaydet", "Ad", "", "Kaydet", s -> {
            String n = Dosya.temiz(s);
            if (n.isEmpty()) return;
            f = Dosya.bos(new File(Dosya.kok, "Belgeler"), n.contains(".") ? n : n + ".txt");
            yaz();
            adla();
        });
    }
    private void yaz() { if (Dosya.yaz(f, metin)) { kayitli = metin; Ui.kisa(a, "Kaydedildi"); } else Ui.bildir(a, "Belge kaydedilemedi", "Depolama dolu olabilir."); }
    @Override void gizle() { super.gizle(); if (f != null && !metin.equals(kayitli) && Dosya.yaz(f, metin)) kayitli = metin; Ui.klavye(e, false); }
    @Override boolean geri() {
        if (f != null || metin.trim().isEmpty() || p.sira(this) == 0) return false;
        Ui.sor(a, "Değişiklikler silinsin mi?", "Bu belge henüz kaydedilmedi.", "Sil", "Vazgeç", true, () -> { metin = ""; don(); });
        return true;
    }
}
