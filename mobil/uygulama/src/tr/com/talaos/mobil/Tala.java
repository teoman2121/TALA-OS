package tr.com.talaos.mobil;

import android.app.*;
import android.content.Context;
import android.media.AudioAttributes;
import android.media.RingtoneManager;
import android.net.Uri;
import android.os.Build;

public final class Tala extends Application {
    static final String SURUM = "2.1";
    @Override public void onCreate() {
        super.onCreate();
        Dosya.hazirla(this);
        Ayar.hazirla(this);
        Ui.hazirla(this);
        Dil.uygula(this);
        Ui.tema();
        Simge.hazirla(this);
        if (Build.VERSION.SDK_INT >= 28 && !getProcessName().equals(getPackageName())) return;
        Uygulamalar.yenile(this);
        kanallar(this);
    }
    static void yenile(Context c) { Ayar.oku(); Dil.uygula(c); Ui.tema(); }
    private static void kanallar(Context c) {
        NotificationManager n = c.getSystemService(NotificationManager.class);
        n.createNotificationChannel(new NotificationChannel("animsatici", Dil.c("Anımsatıcılar"), NotificationManager.IMPORTANCE_HIGH));
        NotificationChannel a = new NotificationChannel("alarm18", Dil.c("Alarm ve sayaç"), NotificationManager.IMPORTANCE_HIGH);
        Uri u = RingtoneManager.getDefaultUri(RingtoneManager.TYPE_ALARM);
        a.setSound(u != null ? u : RingtoneManager.getDefaultUri(RingtoneManager.TYPE_RINGTONE), new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_ALARM).setContentType(AudioAttributes.CONTENT_TYPE_SONIFICATION).build());
        a.enableVibration(true);
        a.setVibrationPattern(new long[]{0, 500, 500, 500});
        a.setBypassDnd(true);
        a.setLockscreenVisibility(Notification.VISIBILITY_PUBLIC);
        n.createNotificationChannel(a);
        n.createNotificationChannel(new NotificationChannel("bul", Dil.c("Bul açık"), NotificationManager.IMPORTANCE_MIN));
        n.createNotificationChannel(new NotificationChannel("hesap", Dil.c("TALA Hesabı"), NotificationManager.IMPORTANCE_HIGH));
    }
}
