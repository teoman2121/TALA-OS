package tr.com.talaos.mobil;

import android.app.Service;
import android.content.Context;
import android.content.Intent;
import android.content.res.AssetFileDescriptor;
import android.media.*;
import android.os.*;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.util.*;
import java.util.concurrent.*;

/**
 * Asistanın motoru: dinler, yazıya çevirir, yanıt üretir, seslendirir. Ayrı süreçte (:asistan) çalışır; model birkaç GB bellek kullandığından
 * ana ekranı etkilemez, asistan kapanınca süreç hemen biter ve bellek boşalır; model yalnızca depolamada durur. Ses ve metin telefondan çıkmaz.
 */
public final class Motor extends Service {
    static final int MERHABA = 1, DINLE = 2, BITIR = 3, SOR = 4, SOYLE = 5, SUS = 6, BIRLESTIR = 7;
    static final int SEVIYE = 12, DUYDU = 13, CUMLE = 14, KONUSUYOR = 15, BITTI = 16, HATA = 17, KURULDU = 18, KOMUT = 19, HAZIRLIK = 20;
    static final String BEYIN = "Qwen3-4B-Q4_K_M.gguf", KULAK = "ggml-small-q5_1.bin";
    static final long BEYIN_BOY = 2497280256L, PARCA_BOY = 1992294400L, KULAK_BOY = 190085487L;
    static final String BEYIN_OZET = "7485fe6f11af29433bc51cab58009521f205840f5b4ae3a32fa7f92e8534fdf5", KULAK_OZET = "ae85e4a935d7a567bd102fe55afc16bb595bdb618e11b2fc7591bc08120411bb";
    private static final int IS = Math.max(2, Math.min(4, Runtime.getRuntime().availableProcessors() / 2));
    static File klasor(Context c) { File f = c.getExternalFilesDir("asistan"); return f != null ? f : new File(c.getFilesDir(), "asistan"); }
    static boolean kulakVar(Context c) { return new File(klasor(c), KULAK).length() == KULAK_BOY; }
    static boolean beyinVar(Context c) { return new File(klasor(c), BEYIN).length() == BEYIN_BOY; }

    /* asistan kapanıp hemen yeniden açılırsa aynı süreçte yeni bir Motor kurulur: açık modeller onun da olur */
    private static final ExecutorService is = Executors.newSingleThreadExecutor(), beyinIs = Executors.newSingleThreadExecutor(), agizIs = Executors.newSingleThreadExecutor();
    private static long kulak, beyin, agiz;
    private static volatile int nesil;
    private static volatile boolean isiniyor;
    private Messenger karsi;
    /** artınca sürmekte olan dinleme, yanıt ve ses durur */
    private volatile int tur;
    private volatile boolean bitir;
    private final List<String[]> gecmis = new ArrayList<>();
    private final Messenger ben = new Messenger(new Handler(Looper.getMainLooper(), m -> {
        karsi = m.replyTo != null ? m.replyTo : karsi;
        Bundle b = m.getData();
        int t;
        switch (m.what) {
            case MERHABA: is.execute(this::kulakYukle); agizIs.execute(this::agizYukle); if (beyinVar(this)) beyinIs.execute(this::beyinYukle); break; /* siz konuşurken model hazırlanır */
            case DINLE: t = ++tur; bitir = false; is.execute(() -> dinle(t)); break;
            case BITIR: bitir = true; break;
            case SOR: t = ++tur; beyinIs.execute(() -> sor(t, b.getString("s"))); break;
            case SOYLE: t = ++tur; agizIs.execute(() -> { soyle(t, b.getString("s")); if (t == tur) yolla(BITTI, 0, null); }); break;
            case SUS: tur++; bitir = true; break;
            case BIRLESTIR: { boolean by = m.arg1 == 1; is.execute(() -> birlestir(by)); break; } /* ileti dönünce sıfırlanır: değeri şimdi alınır */
            default: break;
        }
        return true;
    }));
    private void yolla(int ne, int a, String s) {
        Messenger k = karsi;
        if (k == null) return;
        Message m = Message.obtain(null, ne, a, 0);
        if (s != null) { Bundle b = new Bundle(); b.putString("s", s); m.setData(b); }
        try { k.send(m); } catch (RemoteException e) { karsi = null; }
    }
    @Override public IBinder onBind(Intent i) { return ben.getBinder(); }
    @Override public void onCreate() { super.onCreate(); nesil++; if (isiniyor) Beyin.dur(false); }
    /** asistan kapandı: model belleği ancak süreç bitince eksiksiz geri verilir. Yarım kalan ilk hazırlık önce depolamaya yazılır. */
    @Override public void onDestroy() {
        super.onDestroy();
        tur++;
        bitir = true;
        int n = nesil;
        if (isiniyor) Beyin.dur(true);
        new Thread(() -> {
            for (int i = 0; i < 300 && isiniyor && n == nesil; i++) SystemClock.sleep(20);
            if (n == nesil) android.os.Process.killProcess(android.os.Process.myPid());
        }).start();
    }

    private void kulakYukle() { if (kulak == 0 && kulakVar(this)) kulak = Ses.kulakAc(new File(klasor(this), KULAK).getPath()); }
    private void beyinYukle() { if (beyin == 0 && beyinVar(this)) beyin = Beyin.ac(new File(klasor(this), BEYIN).getPath(), IS, false); /* belleğe kopyalanmaz: gereken yeri depolamadan okunur */
        /* yönerge bir kez hesaplanır ve saklanır; sonraki açılışlarda dosyadan gelir */
        if (beyin != 0 && !isindi) {
            String ad = "asistan-yonerge-" + Integer.toHexString(yonerge().hashCode());
            File h = new File(getCacheDir(), ad + ".bin"), tam = new File(getCacheDir(), ad + ".tam");
            File[] eski = getCacheDir().listFiles((d, x) -> x.startsWith("asistan-yonerge-") && !x.startsWith(ad));
            if (eski != null) for (File f : eski) f.delete();
            if (!tam.exists()) yolla(HAZIRLIK, 1, null);
            isiniyor = true;
            try { Beyin.dur(false); isindi = Beyin.isit(beyin, yonerge().getBytes(StandardCharsets.UTF_8), h.getPath()); if (isindi) tam.createNewFile(); } catch (IOException ignored) { } finally { isiniyor = false; }
            yolla(HAZIRLIK, 0, null);
        }
    }
    private static boolean isindi;
    private void agizYukle() {
        if (agiz != 0) return;
        try (AssetFileDescriptor f = getAssets().openFd("ses/tr_TR-dfki-medium.onnx")) { agiz = Ses.agizAc(f.getParcelFileDescriptor().getFd(), f.getStartOffset(), f.getLength(), 2); } catch (IOException ignored) { }
    }

    /* ---- dinleme: konuşup susunca biter ---- */
    private void dinle(int t) {
        if (t != tur) return;
        kulakYukle();
        if (kulak == 0) { yolla(HATA, 0, "Konuşma tanıma açılamadı."); return; }
        final int HZ = 16000, P = 480;
        short[] b = new short[P], d = new short[HZ * 30];
        int n = 0, sessiz = 0, konusma = 0;
        AudioRecord r = null;
        try {
            r = new AudioRecord(MediaRecorder.AudioSource.VOICE_RECOGNITION, HZ, AudioFormat.CHANNEL_IN_MONO, AudioFormat.ENCODING_PCM_16BIT, Math.max(AudioRecord.getMinBufferSize(HZ, AudioFormat.CHANNEL_IN_MONO, AudioFormat.ENCODING_PCM_16BIT), P * 8));
            if (r.getState() != AudioRecord.STATE_INITIALIZED) { yolla(HATA, 0, "Mikrofon açılamadı."); return; }
            r.startRecording();
            double taban = 250;
            for (int i = 0; n + P <= d.length && t == tur && !bitir; i++) {
                int k = r.read(b, 0, P);
                if (k <= 0) break;
                System.arraycopy(b, 0, d, n, k);
                n += k;
                double g = 0;
                for (int j = 0; j < k; j++) g += (double) b[j] * b[j];
                g = Math.sqrt(g / k);
                if (i > 2 && i < 10) taban = Math.max(120, Math.min(900, (taban + g) / 2));
                boolean ses = g > Math.max(380, taban * 2.2);
                if (ses) { konusma++; sessiz = 0; } else sessiz++;
                if (i % 2 == 0) yolla(SEVIYE, (int) Math.min(1000, g / 5), null);
                if (konusma > 8 && sessiz > 40 || konusma <= 8 && i > 260) break; /* 1,2 sn sustu ya da 8 sn hiç konuşmadı */
            }
        } catch (SecurityException e) { yolla(HATA, 0, "Mikrofon izni yok."); return;
        } finally { if (r != null) { try { r.stop(); } catch (IllegalStateException ignored) { } r.release(); } }
        if (t != tur) return;
        yolla(SEVIYE, -1, null); /* dinleme bitti */
        if (konusma <= 8) { yolla(DUYDU, 0, ""); return; }
        float[] f = new float[n];
        for (int i = 0; i < n; i++) f[i] = d[i] / 32768f;
        String s = new String(Ses.duy(kulak, f, IS), StandardCharsets.UTF_8).replaceAll("[\\[(][^\\])]*[\\])]", "").replaceAll("\\s+", " ").trim();
        if (t == tur) yolla(DUYDU, 0, s);
    }

    /* ---- yanıt ---- */
    private String sistem; /* assets/asistan/sistem.txt: modelin niyeti nasıl anlayacağı orada yazar */
    private String yonerge() {
        if (sistem == null) try (InputStream i = getAssets().open("asistan/sistem.txt")) { sistem = new String(Dosya.hepsi(i), StandardCharsets.UTF_8); } catch (IOException e) { sistem = ""; }
        return sistem;
    }
    private String sistem() {
        return yonerge() + "<|im_start|>system\nBugün " + new java.text.SimpleDateFormat("d MMMM yyyy EEEE", new Locale("tr")).format(new Date()) + ".";
    }
    private void sor(int t, String soru) {
        if (t != tur) return;
        beyinYukle();
        if (beyin == 0) { yolla(HATA, 0, "Yapay zekâ modeli açılamadı. Telefonda yeterli boş bellek olmayabilir."); return; }
        StringBuilder m = new StringBuilder(sistem()).append("<|im_end|>\n");
        for (String[] g : gecmis) m.append("<|im_start|>").append(g[0]).append(g[0].equals("user") ? "\n" : "\n<think>\n\n</think>\n\n").append(g[1]).append("<|im_end|>\n");
        m.append("<|im_start|>user\n").append(soru.replace("<|", "")).append("<|im_end|>\n<|im_start|>assistant\n<think>\n\n</think>\n\n");
        ByteArrayOutputStream o = new ByteArrayOutputStream();
        StringBuilder tum = new StringBuilder();
        int[] okunan = {0};
        String tekrar = duz(soru);
        int k = Beyin.sor(beyin, m.toString().getBytes(StandardCharsets.UTF_8), 280, p -> {
            if (t != tur) return false;
            o.write(p, 0, p.length);
            String ham = o.toString(), s = ham.replaceAll("[*_#`]", "");
            if (ham.trim().startsWith("<") || ham.contains("<tool_call>") || ham.trim().isEmpty()) return !ham.contains("</tool_call>"); /* iş isteniyor: aracın tamamı beklenir */
            for (int b; (b = cumleSonu(s, okunan[0])) > 0; okunan[0] = b) cumle(t, s.substring(okunan[0], b), tum);
            return true;
        });
        if (t != tur) return;
        if (k == -1 && !gecmis.isEmpty()) { gecmis.clear(); sor(t, soru); return; } /* konuşma uzadı: baştan */
        if (k < 0) { gecmis.clear(); yolla(HATA, 0, "Yanıt üretilemedi. Yeniden deneyin."); return; }
        String ham = o.toString(), s = ham.replaceAll("[*_#`]", "");
        int arac = ham.indexOf("<tool_call>"); /* araç adlarında alt çizgi var: ham metinden okunur */
        if (arac >= 0) {
            String y = ham.substring(arac + 11).replace("</tool_call>", "").trim();
            gecmis.add(new String[]{"user", soru});
            gecmis.add(new String[]{"assistant", "<tool_call>\n" + y + "\n</tool_call>"});
            yolla(KOMUT, 0, y);
            return;
        }
        if (okunan[0] == 0 && duz(s).equals(tekrar)) s = "Anlıyorum. Bu konuda size nasıl yardımcı olabilirim?"; /* model sözü geri söylerse */
        if (okunan[0] < s.length()) cumle(t, s.substring(okunan[0]), tum);
        gecmis.add(new String[]{"user", soru});
        gecmis.add(new String[]{"assistant", tum.toString().trim()});
        while (gecmis.size() > 6) { gecmis.remove(0); gecmis.remove(0); }
        agizIs.execute(() -> { if (t == tur) yolla(BITTI, 0, null); });
    }
    private static String duz(String s) { return s.toLowerCase(new Locale("tr")).replaceAll("[^\\p{L}\\d]", ""); }
    private void cumle(int t, String s, StringBuilder tum) {
        String c = s.trim();
        if (c.isEmpty() || tum.indexOf(c) >= 0) return; /* model kendini tekrarlarsa bir kez söylenir */
        tum.append(c).append(' ');
        yolla(CUMLE, 0, c);
        agizIs.execute(() -> soyle(t, c));
    }
    /** bas'tan sonra biten ilk cümlenin sonu; yoksa -1 */
    static int cumleSonu(String s, int bas) {
        for (int i = bas + 10; i + 1 < s.length(); i++) {
            char c = s.charAt(i);
            if ((c == '.' || c == '!' || c == '?' || c == '…') && Character.isWhitespace(s.charAt(i + 1)) && !Character.isDigit(s.charAt(i - 1))) return i + 1;
        }
        return -1;
    }

    /* ---- seslendirme ---- */
    private void soyle(int t, String s) {
        if (t != tur || s == null) return;
        agizYukle();
        short[] d = agiz == 0 ? null : Ses.soyle(agiz, s.getBytes(StandardCharsets.UTF_8));
        if (d == null || t != tur) return;
        final int HZ = 22050, P = 735;
        AudioTrack c = new AudioTrack.Builder().setAudioAttributes(new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_ASSISTANT).setContentType(AudioAttributes.CONTENT_TYPE_SPEECH).build())
            .setAudioFormat(new AudioFormat.Builder().setSampleRate(HZ).setEncoding(AudioFormat.ENCODING_PCM_16BIT).setChannelMask(AudioFormat.CHANNEL_OUT_MONO).build())
            .setBufferSizeInBytes(Math.max(AudioTrack.getMinBufferSize(HZ, AudioFormat.CHANNEL_OUT_MONO, AudioFormat.ENCODING_PCM_16BIT), P * 8)).setTransferMode(AudioTrack.MODE_STREAM).build();
        try {
            c.play();
            yolla(KONUSUYOR, 1, null);
            for (int i = 0; i < d.length && t == tur; i += P) {
                int n = Math.min(P, d.length - i);
                double g = 0;
                for (int j = i; j < i + n; j++) g += (double) d[j] * d[j];
                c.write(d, i, n);
                if (i / P % 2 == 0) yolla(SEVIYE, (int) Math.min(1000, Math.sqrt(g / n) / 9), null);
            }
            if (t == tur) { /* son parçalar da duyulsun */
                c.stop();
                for (int i = 0; i < 60 && t == tur && c.getPlaybackHeadPosition() < d.length - 200; i++) SystemClock.sleep(20);
            } else { c.pause(); c.flush(); }
        } catch (IllegalStateException ignored) {
        } finally { c.release(); yolla(KONUSUYOR, 0, null); }
    }

    /* ---- indirilen dosyalar: parçalar birleşir, özet tutmazsa silinir ---- */
    private void birlestir(boolean b) {
        File k = klasor(this), h = new File(k, b ? BEYIN : KULAK), i = new File(k, h.getName() + (b ? ".parca1" : ".indi")), j = new File(k, h.getName() + ".parca2");
        try {
            if (b && j.exists()) { /* önceki birleştirme yarıda kesilmiş olabilir: ek baştan yazılır */
                if (i.length() < PARCA_BOY || j.length() != BEYIN_BOY - PARCA_BOY) throw new IOException("eksik");
                try (FileInputStream g = new FileInputStream(j); RandomAccessFile c = new RandomAccessFile(i, "rw")) { c.setLength(PARCA_BOY); c.seek(PARCA_BOY); byte[] t = new byte[1 << 20]; for (int n; (n = g.read(t)) > 0;) c.write(t, 0, n); }
                j.delete();
            }
            MessageDigest m = MessageDigest.getInstance("SHA-256");
            try (FileInputStream g = new FileInputStream(i)) { byte[] t = new byte[1 << 20]; for (int n; (n = g.read(t)) > 0;) m.update(t, 0, n); }
            StringBuilder s = new StringBuilder();
            for (byte x : m.digest()) s.append(String.format("%02x", x));
            boolean tamam = s.toString().equals(b ? BEYIN_OZET : KULAK_OZET) && i.renameTo(h);
            if (!tamam) i.delete();
            yolla(KURULDU, tamam ? 1 : 0, b ? "beyin" : "kulak");
        } catch (IOException | java.security.NoSuchAlgorithmException e) { yolla(KURULDU, 0, b ? "beyin" : "kulak"); } /* dosyalar durur, yeniden denenince sürer */
    }
}
