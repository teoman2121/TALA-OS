package tr.com.talaos.mobil;

import android.app.*;
import android.content.*;
import android.net.Uri;
import android.os.Build;
import java.util.*;

/** Anımsatıcı, alarm ve sayaç uyarıları; telefon açılınca yeniden kurar */
public final class Alici extends BroadcastReceiver {
    static final int ALARM = 91, SAYAC = 90, BUL = 92;
    private static boolean kesin(Context c) { return Build.VERSION.SDK_INT < 31 || c.getSystemService(AlarmManager.class).canScheduleExactAlarms(); }
    static void zamanla(Context c, long ne, PendingIntent p) {
        AlarmManager m = c.getSystemService(AlarmManager.class);
        if (kesin(c)) m.setExactAndAllowWhileIdle(AlarmManager.RTC_WAKEUP, ne, p); else m.setAndAllowWhileIdle(AlarmManager.RTC_WAKEUP, ne, p);
    }
    /** alarm ve sayaç: telefon derin uykudayken de tam zamanında */
    static void alarmSaati(Context c, long ne, PendingIntent p) {
        if (!kesin(c)) { zamanla(c, ne, p); return; }
        c.getSystemService(AlarmManager.class).setAlarmClock(new AlarmManager.AlarmClockInfo(ne, ac(c, "saat", 7)), p);
    }
    private static PendingIntent ac(Context c, String yol, int no) { return PendingIntent.getActivity(c, no, new Intent(Intent.ACTION_VIEW, Uri.parse("tala://" + yol), c, Ev.class).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK), PendingIntent.FLAG_UPDATE_CURRENT | PendingIntent.FLAG_IMMUTABLE); }
    private static PendingIntent yayin(Context c, String eylem, int no, Intent ek) { Intent i = new Intent(c, Alici.class).setAction(eylem); if (ek != null) i.putExtras(ek); return PendingIntent.getBroadcast(c, no, i, PendingIntent.FLAG_UPDATE_CURRENT | PendingIntent.FLAG_IMMUTABLE); }
    static PendingIntent sayac(Context c) { return yayin(c, "sayac", 2, null); }
    /** ses ve titreşim bildirimin kendisinden gelir; susturulana kadar çalar */
    private static void cal(Context c, int no, String baslik, String metin, boolean ertele) {
        Intent ek = new Intent().putExtra("no", no).putExtra("baslik", baslik).putExtra("metin", metin).putExtra("ertele", ertele);
        PendingIntent tam = PendingIntent.getActivity(c, no, new Intent(c, Calar.class).putExtras(ek).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_NO_USER_ACTION), PendingIntent.FLAG_UPDATE_CURRENT | PendingIntent.FLAG_IMMUTABLE);
        if (!c.getSystemService(NotificationManager.class).areNotificationsEnabled()) { /* bildirim izni yoksa sayfa doğrudan açılır ve sesi kendisi çalar */
            try { c.startActivity(new Intent(c, Calar.class).putExtras(ek).putExtra("ses", true).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)); } catch (RuntimeException ignored) { }
            return;
        }
        Notification.Builder b = new Notification.Builder(c, "alarm18").setSmallIcon(R.drawable.ic_bildirim).setColor(0xFFFF9F0A).setContentTitle(baslik).setContentText(metin).setContentIntent(tam).setFullScreenIntent(tam, true).setOngoing(true)
            .setCategory(Notification.CATEGORY_ALARM).setVisibility(Notification.VISIBILITY_PUBLIC).setTimeoutAfter(10 * 60000);
        if (ertele) b.addAction(new Notification.Action.Builder(null, Dil.c("Ertele"), yayin(c, "ertele", 5, ek)).build());
        b.addAction(new Notification.Action.Builder(null, Dil.c("Durdur"), yayin(c, "durdur", 6, ek)).build());
        Notification n = b.build();
        n.flags |= Notification.FLAG_INSISTENT;
        c.getSystemService(NotificationManager.class).notify(no, n);
    }
    static void bulCal(Context c, String ileti) { cal(c, BUL, Dil.c("Bu telefon aranıyor"), ileti.isEmpty() ? Dil.c("Sahibi TALA Hesabından ses çaldırdı") : ileti, false); }
    /** dokununca yol'daki sayfayı açan tek bildirim; ozel: kilit ekranında içeriği gizlenir */
    static void bilgi(Context c, int no, String baslik, String metin, String yol, boolean ozel) {
        Intent i = new Intent(Intent.ACTION_VIEW, Uri.parse(yol), c, Ev.class).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
        c.getSystemService(NotificationManager.class).notify(no, new Notification.Builder(c, "hesap").setSmallIcon(R.drawable.ic_bildirim).setColor(0xFF007AFF).setContentTitle(baslik).setContentText(metin).setStyle(new Notification.BigTextStyle().bigText(metin))
            .setContentIntent(PendingIntent.getActivity(c, no, i, PendingIntent.FLAG_UPDATE_CURRENT | PendingIntent.FLAG_IMMUTABLE)).setAutoCancel(true).setVisibility(ozel ? Notification.VISIBILITY_PRIVATE : Notification.VISIBILITY_PUBLIC).setTimeoutAfter(ozel ? 600000 : 0).build());
    }
    static void durdur(Context c, int no) { if (no == BUL && Ayar.yerel.contains("bul_ses")) { try { c.getSystemService(android.media.AudioManager.class).setStreamVolume(android.media.AudioManager.STREAM_ALARM, Ayar.yerel.getInt("bul_ses", 5), 0); } catch (SecurityException ignored) { } Ayar.yerel.edit().remove("bul_ses").apply(); } c.getSystemService(NotificationManager.class).cancel(no); if (Calar.acik != null) Calar.acik.finish(); }
    static void ertele(Context c, String baslik, String metin) { alarmSaati(c, System.currentTimeMillis() + 9 * 60000, yayin(c, "ertelenen", 4, new Intent().putExtra("baslik", baslik).putExtra("metin", metin))); }
    @Override public void onReceive(Context c, Intent i) {
        String e = String.valueOf(i.getAction());
        long simdi = System.currentTimeMillis();
        switch (e) {
            case "animsat": {
                int k = 100;
                for (Animsatici.A a : Animsatici.oku()) {
                    k++;
                    if (a.bitti || a.saat < 0 || Animsatici.sonraki(a, simdi - 15 * 60000) > simdi) continue;
                    String gun = java.time.LocalDate.now() + "|" + a.saat + ":" + a.dk + "|" + a.ad; /* aynı anımsatıcı günde bir kez */
                    Set<String> s = new HashSet<>(Ayar.yerel.getStringSet("bildirilen", new HashSet<>()));
                    s.removeIf(x -> !x.startsWith(java.time.LocalDate.now().toString()));
                    if (!s.add(gun)) continue;
                    Ayar.yerel.edit().putStringSet("bildirilen", s).apply();
                    c.getSystemService(NotificationManager.class).notify(k, new Notification.Builder(c, "animsatici").setSmallIcon(R.drawable.ic_bildirim).setColor(0xFF007AFF).setContentTitle(a.ad).setContentText(Dil.c("Anımsatıcılar")).setContentIntent(ac(c, "animsatici", k)).setAutoCancel(true).setCategory(Notification.CATEGORY_REMINDER).build());
                }
                break;
            }
            case "alarm": {
                List<Saat.Alarm> l = Saat.alarmOku();
                for (Saat.Alarm x : l) if (x.acik && Saat.sonraki(x, simdi - 5 * 60000) <= simdi + 2000) { if (x.gunler == 0) x.acik = false; cal(c, ALARM, x.ad.isEmpty() ? Dil.c("Alarm") : x.ad, Tarih.saat(x.s, x.d), x.ertele); }
                Saat.alarmYaz(c, l);
                break;
            }
            case "ertelenen": cal(c, ALARM, i.getStringExtra("baslik"), Tarih.saat(Calendar.getInstance()), true); break;
            case "ertele": durdur(c, i.getIntExtra("no", ALARM)); ertele(c, i.getStringExtra("baslik"), i.getStringExtra("metin")); break;
            case "durdur": durdur(c, i.getIntExtra("no", ALARM)); break;
            case "sayac":
                if (Ayar.yerel.getLong("sayac_bitis", 0) == 0) break;
                Ayar.yerel.edit().remove("sayac_bitis").apply();
                cal(c, SAYAC, Dil.c("Sayaç"), Dil.c("Süre doldu"), false);
                break;
            case "kurulum": Guncelle.yanit(c, i); return;
            case Intent.ACTION_MY_PACKAGE_REPLACED: Guncelle.kuruldu(c); Bul.nobet(c); break; /* uygulama güncellendi */
            case Intent.ACTION_BOOT_COMPLETED: { Bul.nobet(c); long s = Ayar.yerel.getLong("sayac_bitis", 0); if (s > 0) alarmSaati(c, Math.max(s, simdi + 1000), sayac(c)); break; }
            default: break;
        }
        if (!e.equals("alarm")) Saat.alarmKur(c);
        Animsatici.kur(c);
    }
}
