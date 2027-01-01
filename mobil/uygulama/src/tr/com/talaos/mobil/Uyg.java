package tr.com.talaos.mobil;

import android.content.Intent;
import android.net.Uri;
import android.os.*;
import android.view.*;
import android.widget.FrameLayout;

/** Başka uygulamalardan paylaşılan metin ve açılan belgeler için ayrı pencere; öteki her şey ana ekranın içinde açılır. */
public final class Uyg extends Taban {
    private FrameLayout kok, ust;
    private Pencere p;
    @Override protected void onCreate(Bundle b) {
        super.onCreate(b);
        Tala.yenile(this);
        getWindow().setStatusBarColor(0);
        getWindow().setNavigationBarColor(0);
        kok = new FrameLayout(this);
        ust = new FrameLayout(this);
        Intent i = getIntent();
        Uri u = i.getData();
        boolean paylas = Intent.ACTION_SEND.equals(i.getAction());
        p = new Pencere(this, paylas ? "notlar" : "metin");
        p.ac("", paylas ? new Intent().putExtra("metin", i.getStringExtra(Intent.EXTRA_TEXT)) : u == null ? null : new Intent().putExtra("uri", u.toString()).addFlags(i.getFlags()));
        kok.addView(p.kok, new FrameLayout.LayoutParams(-1, -1));
        kok.addView(ust, new FrameLayout.LayoutParams(-1, -1));
        kok.setOnApplyWindowInsetsListener((v, s) -> {
            if (Build.VERSION.SDK_INT >= 30) { android.graphics.Insets c = s.getInsets(WindowInsets.Type.systemBars() | WindowInsets.Type.displayCutout()); ustPay = c.top; altPay = c.bottom; klavye = s.getInsets(WindowInsets.Type.ime()).bottom; }
            else { ustPay = s.getSystemWindowInsetTop(); altPay = s.getSystemWindowInsetBottom(); klavye = altPay > Ui.dp(140) ? altPay : 0; }
            p.paylar();
            katPay();
            return s;
        });
        setContentView(kok);
    }
    @Override FrameLayout ustKat() { return ust; }
    @Override View arkaKat() { return p.kok; }
    @Override void tala(String yol, Intent ek) { Intent i = new Intent(this, Ev.class).setAction(Intent.ACTION_VIEW).setData(Uri.parse("tala://" + yol)).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK); if (ek != null) i.putExtras(ek); startActivity(i); }
    @Override void cubuklar(boolean koyu) { getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_LAYOUT_STABLE | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION | (koyu ? View.SYSTEM_UI_FLAG_LIGHT_STATUS_BAR | View.SYSTEM_UI_FLAG_LIGHT_NAVIGATION_BAR : 0)); }
    @Override void gorunumDegisti() { Tala.yenile(this); p.yenidenKur(); }
    @Override protected void onResume() { super.onResume(); p.goster(); }
    @Override protected void onPause() { super.onPause(); p.gizle(); }
    @Override public void onBackPressed() { if (!katGeri() && !p.geri()) finish(); }
}
