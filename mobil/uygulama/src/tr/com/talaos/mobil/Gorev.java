package tr.com.talaos.mobil;

import android.app.ActivityManager;
import android.content.*;
import android.graphics.*;
import android.net.TrafficStats;
import android.os.*;
import android.provider.Settings;
import android.view.*;
import android.widget.*;
import java.io.*;
import java.util.*;

/** Etkinlik Monitörü: bellek, işlemci, ağ, pil. Android başka uygulamaların süreçlerini göstermediği için süreç listesi yoktur. */
final class Gorev extends Ekran {
    private final Handler h = new Handler(Looper.getMainLooper());
    private Grafik bel, ag;
    private TextView talaT, asT, belT, agT, cpuT, pilT, sicT, sureT;
    private long alSon = -1, verSon, tSon;
    @Override String ad() { return Dil.c("Etkinlik Monitörü"); }
    @Override View kur() {
        LinearLayout l = sayfa();
        bel = new Grafik(a, 0xFF34C759);
        ag = new Grafik(a, 0xFF0A84FF);
        belT = Ui.deger(a, ""); agT = Ui.deger(a, ""); cpuT = Ui.deger(a, ""); pilT = Ui.deger(a, ""); sicT = Ui.deger(a, ""); sureT = Ui.deger(a, "");
        talaT = Ui.deger(a, ""); asT = Ui.deger(a, "");
        l.addView(bolme("Telefonun Belleği", belT, bel), Ui.lp(-1, -2, 0, 0, 0, 12));
        l.addView(Ui.grup(a, Ui.satir(a, "apps", 0xFF34C759, "TALA-OS", Dil.c("Ana ekran ve uygulamaları"), talaT, null), Ui.satir(a, "mik", 0xFFF3A765, Dil.c("Sesli Asistan"), Dil.c("Kapanınca bellekten tümüyle çıkar"), asT, null)), Ui.lp(-1, -2, 0, 0, 0, 4));
        l.addView(Ui.not(a, "Üstteki grafik Android’i ve açık bütün uygulamaları kapsar."), Ui.lp(-1, -2, 0, 0, 0, 12));
        l.addView(bolme("Ağ", agT, ag), Ui.lp(-1, -2, 0, 0, 0, 12));
        int n = Runtime.getRuntime().availableProcessors();
        l.addView(Ui.grup(a,
            Ui.satir(a, "cpu", 0xFF5E5CE6, Dil.c("İşlemci"), Dil.f("%d çekirdek", n), cpuT, null),
            Ui.satir(a, "battery", 0xFF34C759, Dil.c("Pil"), null, pilT, null),
            Ui.satir(a, "sunmin", 0xFFFF9500, Dil.c("Pil sıcaklığı"), null, sicT, null),
            Ui.satir(a, "clock", 0xFF8E8E93, Dil.c("Açık kalma süresi"), null, sureT, null)));
        l.addView(Ui.grup(a, Ui.satir(a, "apps", 0xFF0A84FF, Dil.c("Uygulamaları Yönet"), null, null, () -> a.ac(new Intent(Settings.ACTION_MANAGE_APPLICATIONS_SETTINGS)))), Ui.lp(-1, -2, 0, 12, 0, 0));
        return kaydir(l);
    }
    private View bolme(String ad, TextView d, Grafik g) {
        LinearLayout k = Ui.kart(a);
        Ui.ic(k, 16, 13, 16, 14);
        LinearLayout u = Ui.yatay(a);
        u.addView(Ui.yazi(a, Dil.c(ad), 17, Ui.S, Ui.yazi), Ui.lp(0, -2, 1));
        u.addView(d);
        k.addView(u);
        k.addView(g, Ui.lp(-1, 92, 0, 12, 0, 0));
        return k;
    }
    @Override void goster() { super.goster(); alSon = -1; h.removeCallbacksAndMessages(null); tik(); }
    @Override void gizle() { super.gizle(); h.removeCallbacksAndMessages(null); }
    private static long sayi(String yol) {
        try (BufferedReader r = new BufferedReader(new FileReader(yol))) { return Long.parseLong(r.readLine().trim()); } catch (IOException | RuntimeException e) { return -1; }
    }
    /** TALA-OS'un kendi süreçlerinin belleği; Android öteki uygulamalarınkini vermez */
    private void kendi() {
        new Thread(() -> {
            Debug.MemoryInfo m = new Debug.MemoryInfo();
            Debug.getMemoryInfo(m);
            long b = m.getTotalPss() * 1024L, s = 0;
            List<ActivityManager.RunningAppProcessInfo> l = a.getSystemService(ActivityManager.class).getRunningAppProcesses();
            if (l != null) for (ActivityManager.RunningAppProcessInfo p : l) if (p.processName.endsWith(":asistan")) s = ozel(p.pid);
            long as = s;
            h.post(() -> { talaT.setText(Dosya.boy(b)); asT.setText(as > 0 ? Dosya.boy(as) : Dil.c("Kapalı")); });
        }).start();
    }
    private static long ozel(int pid) {
        try (BufferedReader r = new BufferedReader(new FileReader("/proc/" + pid + "/status"))) { for (String x; (x = r.readLine()) != null;) if (x.startsWith("RssAnon")) return Long.parseLong(x.replaceAll("\\D", "")) * 1024; } catch (IOException | RuntimeException ignored) { }
        return 0;
    }
    private int tur;
    private void tik() {
        if (!gorunur) return;
        if (tur++ % 3 == 0) kendi();
        ActivityManager.MemoryInfo m = new ActivityManager.MemoryInfo();
        a.getSystemService(ActivityManager.class).getMemoryInfo(m);
        belT.setText(Dosya.boy(m.totalMem - m.availMem) + " / " + Dosya.boy(m.totalMem));
        bel.ekle((float) (m.totalMem - m.availMem) / m.totalMem, 1);
        long al = TrafficStats.getTotalRxBytes(), ver = TrafficStats.getTotalTxBytes(), t = SystemClock.elapsedRealtime();
        if (alSon >= 0) {
            float s = Math.max(0.2f, (t - tSon) / 1000f), x = (al - alSon) / s, y = (ver - verSon) / s;
            agT.setText("↓ " + Dosya.boy((long) x) + "/s   ↑ " + Dosya.boy((long) y) + "/s");
            ag.ekle(x + y, 0);
        }
        alSon = al; verSon = ver; tSon = t;
        long en = 0;
        for (int i = 0; i < Runtime.getRuntime().availableProcessors(); i++) en = Math.max(en, sayi("/sys/devices/system/cpu/cpu" + i + "/cpufreq/scaling_cur_freq"));
        cpuT.setText(en > 0 ? String.format(Dil.yerel(), "%.2f GHz", en / 1e6) : Dil.c("Okunamıyor"));
        Intent p = a.registerReceiver(null, new IntentFilter(Intent.ACTION_BATTERY_CHANGED));
        if (p != null) {
            pilT.setText(Dil.yuzde(p.getIntExtra(BatteryManager.EXTRA_LEVEL, 0) * 100 / Math.max(1, p.getIntExtra(BatteryManager.EXTRA_SCALE, 100))) + (p.getIntExtra(BatteryManager.EXTRA_PLUGGED, 0) != 0 ? " · " + Dil.c("Şarj oluyor") : ""));
            sicT.setText(String.format(Dil.yerel(), "%.1f °C", p.getIntExtra(BatteryManager.EXTRA_TEMPERATURE, 0) / 10f));
        }
        long dk = t / 60000;
        sureT.setText(dk >= 1440 ? Dil.f("%d gün %d sa", dk / 1440, dk / 60 % 24) : Dil.f("%d sa %d dk", dk / 60, dk % 60));
        h.postDelayed(this::tik, 1000);
    }
    private static final class Grafik extends View {
        private final ArrayDeque<Float> d = new ArrayDeque<>();
        private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final int renk;
        private float tavan;
        Grafik(Context c, int r) { super(c); renk = r; }
        void ekle(float v, float t) { d.add(v); if (d.size() > 60) d.poll(); tavan = t; invalidate(); }
        @Override protected void onDraw(Canvas c) {
            float w = getWidth(), h = getHeight(), en = tavan;
            if (en == 0) { en = 20000; for (float v : d) en = Math.max(en, v * 1.15f); }
            p.setStyle(Paint.Style.STROKE);
            p.setStrokeWidth(1);
            p.setColor(Ui.ayrac);
            for (int i = 0; i <= 3; i++) c.drawLine(0, 1 + i * (h - 2) / 3, w, 1 + i * (h - 2) / 3, p);
            if (d.isEmpty()) return;
            Path y = new Path();
            int i = 60 - d.size();
            float x0 = i * w / 59, x = x0;
            for (float v : d) { x = i * w / 59; float yy = h - 2 - v / en * (h - 4); if (i == 60 - d.size()) y.moveTo(x, yy); else y.lineTo(x, yy); i++; }
            p.setStrokeWidth(Ui.dp(2));
            p.setColor(renk);
            c.drawPath(y, p);
            y.lineTo(x, h); y.lineTo(x0, h); y.close();
            p.setStyle(Paint.Style.FILL);
            p.setColor(Ui.saydam(renk, 46));
            c.drawPath(y, p);
        }
    }
}
