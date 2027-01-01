package tr.com.talaos.mobil;

import android.content.ComponentName;
import android.content.Context;
import android.os.*;
import android.provider.Settings;
import android.service.notification.*;
import java.util.*;

/** Android bildirimlerini Bildirim Merkezi'ne taşır; yalnızca kullanıcı izin verirse çalışır. İçerik hiçbir yere kaydedilmez. */
public final class Bildirimler extends NotificationListenerService {
    static volatile Bildirimler ben;
    static final Set<String> paketler = Collections.synchronizedSet(new LinkedHashSet<>());
    private static final Map<String, Integer> sayi = new java.util.concurrent.ConcurrentHashMap<>();
    /** ikon rozeti: uygulamanın bekleyen bildirim sayısı */
    static int say(String paket) { Integer n = paket == null ? null : sayi.get(paket); return n == null ? 0 : n; }
    static Runnable dinle;
    private final Handler ana = new Handler(Looper.getMainLooper());
    private final Runnable bildir = () -> {
        paketler.clear();
        sayi.clear();
        for (StatusBarNotification n : liste()) { paketler.add(n.getPackageName()); sayi.merge(n.getPackageName(), 1, Integer::sum); }
        if (dinle != null) dinle.run();
    };
    private void degisti() { ana.removeCallbacks(bildir); ana.postDelayed(bildir, 150); }
    @Override public void onListenerConnected() { ben = this; degisti(); }
    @Override public void onListenerDisconnected() { ben = null; paketler.clear(); sayi.clear(); if (dinle != null) ana.post(dinle); }
    @Override public void onNotificationPosted(StatusBarNotification n) { degisti(); }
    @Override public void onNotificationRemoved(StatusBarNotification n) { degisti(); }

    /** hafif sürümde bildirim erişimi hiç yoktur (bkz. derle.sh, HAFIF=1) */
    static boolean var(Context c) { try { c.getPackageManager().getServiceInfo(new ComponentName(c, Bildirimler.class), 0); return true; } catch (android.content.pm.PackageManager.NameNotFoundException e) { return false; } }
    static boolean izin(Context c) {
        if (!var(c)) return false;
        String s = Settings.Secure.getString(c.getContentResolver(), "enabled_notification_listeners");
        return s != null && s.contains(new ComponentName(c, Bildirimler.class).flattenToString());
    }
    static List<StatusBarNotification> liste() {
        List<StatusBarNotification> l = new ArrayList<>();
        Bildirimler b = ben;
        if (b == null) return l;
        try {
            StatusBarNotification[] a = b.getActiveNotifications();
            if (a != null) for (StatusBarNotification n : a) {
                if ((n.getNotification().flags & android.app.Notification.FLAG_GROUP_SUMMARY) != 0 || !n.isClearable()) continue;
                CharSequence s = n.getNotification().extras.getCharSequence("android.title"), t = n.getNotification().extras.getCharSequence("android.text");
                if (s != null || t != null) l.add(n);
            }
        } catch (RuntimeException ignored) { }
        l.sort((x, y) -> Long.compare(y.getPostTime(), x.getPostTime()));
        return l;
    }
}
