package tr.com.talaos.mobil;

import android.content.Context;
import android.net.ConnectivityManager;
import android.os.SystemClock;
import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.io.RandomAccessFile;
import java.net.HttpURLConnection;
import java.net.URL;

/** Android'in indirme hizmeti başlamazsa dosyaları uygulama kendisi indirir; yarım kalan dosya kaldığı yerden sürer. */
final class Indir extends Thread {
    private static final Indir[] IS = new Indir[3]; /* konuşma tanıma, yapay zekâ, TALA-OS güncellemesi */
    private final Context c;
    private final String[] adres;
    private final File[] dosya;
    private final long[] boy;
    private final boolean kota;
    private volatile boolean dur;
    volatile boolean bitti, hata;

    private Indir(Context c, String[] adres, File[] dosya, long[] boy, boolean kota) { this.c = c.getApplicationContext(); this.adres = adres; this.dosya = dosya; this.boy = boy; this.kota = kota; setDaemon(true); }

    /** çalışan indirme; yoksa başlatır */
    static synchronized Indir al(Context c, int no, String[] adres, File[] dosya, long[] boy, boolean kota) {
        if (IS[no] == null || IS[no].dur || IS[no].hata) { IS[no] = new Indir(c, adres, dosya, boy, kota); IS[no].start(); }
        return IS[no];
    }
    static synchronized void durdur(int no) {
        Indir i = IS[no];
        if (i == null) return;
        i.dur = true;
        IS[no] = null;
    }
    boolean durdu() { return dur; }
    long inen() { long t = 0; for (int i = 0; i < dosya.length; i++) t += Math.min(boy[i], dosya[i].length()); return t; }

    private boolean uygun() { ConnectivityManager m = c.getSystemService(ConnectivityManager.class); return m.getActiveNetwork() != null && (kota || !m.isActiveNetworkMetered()); }

    @Override public void run() {
        int ust = 0;
        for (int i = 0; i < dosya.length; i++)
            while (!dur && dosya[i].length() != boy[i]) {
                if (!uygun()) { SystemClock.sleep(1500); continue; }
                long once = dosya[i].length();
                try { parca(adres[i], dosya[i], boy[i]); } catch (IOException | RuntimeException e) { /* bağlantı koptu: kaldığı yerden */ }
                if (dosya[i].length() != once) ust = 0; else if (++ust > 12) { hata = true; return; }
                if (!dur && dosya[i].length() != boy[i]) SystemClock.sleep(1000 + 500L * ust);
            }
        if (!dur) bitti = true;
    }
    private void parca(String a, File f, long b) throws IOException {
        long var = f.length();
        if (var > b) { f.delete(); var = 0; }
        HttpURLConnection h = (HttpURLConnection) new URL(a).openConnection();
        h.setConnectTimeout(15000);
        h.setReadTimeout(20000);
        h.setRequestProperty("Accept-Encoding", "identity");
        if (var > 0) h.setRequestProperty("Range", "bytes=" + var + "-");
        try {
            int k = h.getResponseCode();
            if (k != 200 && k != 206) throw new IOException("yanıt " + k);
            try (InputStream g = h.getInputStream(); RandomAccessFile y = new RandomAccessFile(f, "rw")) {
                if (k == 200) y.setLength(0); else y.seek(var);
                byte[] t = new byte[1 << 17];
                for (int n, s = 0; !dur && (n = g.read(t)) > 0; ) { y.write(t, 0, n); if (++s % 64 == 0 && !uygun()) return; }
            }
        } finally { h.disconnect(); }
    }
}
