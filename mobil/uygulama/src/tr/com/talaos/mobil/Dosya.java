package tr.com.talaos.mobil;

import android.content.Context;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.util.*;

/** TALA HD: masaüstüyle aynı klasör düzeni (Belgeler, Resimler, TALA/Notlar …). */
final class Dosya {
    static File kok, sys;
    private Dosya() {}

    static void hazirla(Context c) {
        kok = new File(c.getFilesDir(), "TALA-HD");
        sys = new File(c.getFilesDir(), "sys");
        for (String s : new String[]{"Masaüstü", "Belgeler", "İndirilenler", "Resimler", "TALA/Notlar", "TALA/Yapışkanlar", "TALA/TRASH", "TALA/Onbellek"})
            new File(kok, s).mkdirs();
    }
    static File tala(String ad) { return new File(kok, "TALA/" + ad); }

    static String oku(File f) {
        try (InputStream i = new FileInputStream(f)) { return new String(hepsi(i), StandardCharsets.UTF_8); }
        catch (IOException e) { return ""; }
    }
    static byte[] hepsi(InputStream i) throws IOException {
        ByteArrayOutputStream o = new ByteArrayOutputStream();
        byte[] b = new byte[65536];
        for (int n; (n = i.read(b)) > 0;) o.write(b, 0, n);
        return o.toByteArray();
    }
    /** önce yanına yazar, sonra yer değiştirir: yarıda kalırsa eski dosya bozulmaz */
    static boolean yaz(File f, byte[] v) {
        File g = new File(f.getPath() + ".tala-yeni");
        try (FileOutputStream o = new FileOutputStream(g)) { o.write(v); o.getFD().sync(); }
        catch (IOException e) { g.delete(); return false; }
        return g.renameTo(f);
    }
    static boolean yaz(File f, String s) { return yaz(f, s.getBytes(StandardCharsets.UTF_8)); }

    static File[] liste(File d) {
        File[] l = d.listFiles();
        if (l == null) return new File[0];
        java.text.Collator k = java.text.Collator.getInstance(Dil.yerel());
        Arrays.sort(l, (a, b) -> a.isDirectory() != b.isDirectory() ? (a.isDirectory() ? -1 : 1) : k.compare(a.getName(), b.getName()));
        return l;
    }
    static boolean sil(File f) {
        if (f.isDirectory()) for (File g : liste(f)) sil(g);
        return f.delete();
    }
    static boolean kopya(File a, File b) {
        if (a.isDirectory()) {
            boolean ok = b.mkdirs();
            for (File f : liste(a)) ok &= kopya(f, new File(b, f.getName()));
            return ok;
        }
        try (InputStream i = new FileInputStream(a); OutputStream o = new FileOutputStream(b)) {
            byte[] t = new byte[65536];
            for (int n; (n = i.read(t)) > 0;) o.write(t, 0, n);
            return true;
        } catch (IOException e) { b.delete(); return false; }
    }
    static String temiz(String ad) {
        ad = ad.trim().replaceAll("[\\\\/:*?\"<>|\\p{Cntrl}]", "-");
        while (ad.startsWith(".")) ad = ad.substring(1);
        return ad.length() > 90 ? ad.substring(0, 90) : ad;
    }
    /** "ad", "ad 2", "ad 3" … */
    static File bos(File dizin, String ad) {
        File f = new File(dizin, ad);
        int n = ad.lastIndexOf('.');
        String g = n > 0 ? ad.substring(0, n) : ad, u = n > 0 ? ad.substring(n) : "";
        for (int i = 2; f.exists(); i++) f = new File(dizin, g + " " + i + u);
        return f;
    }
    static boolean copte(File f) { return f.getPath().startsWith(tala("TRASH").getPath() + "/"); }
    static boolean sistem(File f) { return f.equals(kok) || f.getPath().startsWith(tala("").getPath()) && !copte(f); }
    static String uzanti(File f) {
        int n = f.getName().lastIndexOf('.');
        return n < 0 ? "" : f.getName().substring(n + 1).toLowerCase(Locale.ROOT);
    }
    static boolean resim(File f) { return Arrays.asList("png", "jpg", "jpeg", "webp", "gif", "bmp", "heic").contains(uzanti(f)); }
    static boolean metin(File f) {
        if (f.length() > 1 << 20) return false;
        byte[] b = new byte[512];
        try (InputStream i = new FileInputStream(f)) {
            int n = i.read(b);
            for (int k = 0; k < n; k++) if (b[k] == 0) return false;
            return true;
        } catch (IOException e) { return false; }
    }
    static String boy(long b) {
        if (b < 1000) return b + " " + Dil.c("bayt");
        if (b < 1000000) return (b + 500) / 1000 + " KB";
        return String.format(Dil.yerel(), b < 1000000000L ? "%.1f MB" : "%.1f GB", b < 1000000000L ? b / 1e6 : b / 1e9);
    }
}
