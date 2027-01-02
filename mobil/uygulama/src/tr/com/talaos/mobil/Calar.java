package tr.com.talaos.mobil;

import android.app.Activity;
import android.os.*;
import android.view.*;
import android.widget.*;
import java.util.Calendar;

/** Alarm çalarken tüm ekranı kaplayan sayfa; kilitliyken de görünür */
public final class Calar extends Activity {
    static Calar acik;
    @Override protected void onCreate(Bundle b) {
        super.onCreate(b);
        acik = this;
        if (Build.VERSION.SDK_INT >= 27) { setShowWhenLocked(true); setTurnScreenOn(true); } else getWindow().addFlags(WindowManager.LayoutParams.FLAG_SHOW_WHEN_LOCKED | WindowManager.LayoutParams.FLAG_TURN_SCREEN_ON);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_LAYOUT_STABLE | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY);
        String baslik = getIntent().getStringExtra("baslik"), metin = getIntent().getStringExtra("metin");
        boolean ertele = getIntent().getBooleanExtra("ertele", false);
        int no = getIntent().getIntExtra("no", Alici.ALARM);
        LinearLayout l = Ui.dikey(this);
        l.setGravity(Gravity.CENTER_HORIZONTAL);
        l.setBackgroundColor(0xFF000000);
        Ui.ic(l, 24, 110, 24, 70);
        l.addView(Ui.ortala(Ui.yazi(this, baslik, 27, Ui.S, 0xCCFFFFFF)), Ui.lp(-1, -2));
        TextView t = Ui.ortala(Ui.yazi(this, no == Alici.SAYAC ? "00:00" : Tarih.saatYalin(Calendar.getInstance()), 92, Ui.L, -1));
        l.addView(t, Ui.lp(-1, -2, 0, 2, 0, 0));
        if (no != Alici.ALARM) l.addView(Ui.ortala(Ui.yazi(this, metin, 20, Ui.R, 0x99FFFFFF)));
        l.addView(new View(this), Ui.lp(1, 0, 1));
        if (ertele) l.addView(dugme("Ertele", 0xFFFF9F0A, 0xFF000000, () -> { Alici.durdur(this, no); Alici.ertele(this, baslik, metin); finish(); }), Ui.lp(260, 76, 0, 0, 0, 18));
        l.addView(dugme("Durdur", ertele ? 0xFF2C2C2E : 0xFFFF9F0A, ertele ? -1 : 0xFF000000, () -> { Alici.durdur(this, no); finish(); }), Ui.lp(ertele ? 170 : 260, ertele ? 56 : 76));
        setContentView(l);
        if (!getIntent().getBooleanExtra("ses", false)) return;
        android.net.Uri u = android.media.RingtoneManager.getDefaultUri(android.media.RingtoneManager.TYPE_ALARM);
        if (u == null) u = android.media.RingtoneManager.getDefaultUri(android.media.RingtoneManager.TYPE_RINGTONE);
        try {
            calar = new android.media.MediaPlayer();
            calar.setAudioAttributes(new android.media.AudioAttributes.Builder().setUsage(android.media.AudioAttributes.USAGE_ALARM).setContentType(android.media.AudioAttributes.CONTENT_TYPE_SONIFICATION).build());
            calar.setDataSource(this, u);
            calar.setLooping(true);
            calar.prepare();
            calar.start();
        } catch (java.io.IOException | RuntimeException e) { calar = null; }
        titre = getSystemService(Vibrator.class);
        if (titre != null) titre.vibrate(VibrationEffect.createWaveform(new long[]{500, 500}, 0));
    }
    private android.media.MediaPlayer calar;
    private Vibrator titre;
    private TextView dugme(String s, int zemin, int yazi, Runnable r) {
        TextView t = Ui.ortala(Ui.yazi(this, Dil.c(s), 24, Ui.S, yazi));
        t.setBackground(Ui.kutu(zemin, 40));
        t.setAccessibilityDelegate(new Ui.DugmeErisim());
        t.setOnClickListener(v -> r.run());
        return Ui.solan(t, 0.6f);
    }
    @Override protected void onDestroy() { super.onDestroy(); if (calar != null) calar.release(); if (titre != null) titre.cancel(); if (acik == this) acik = null; }
    @Override public void onBackPressed() { }
}
