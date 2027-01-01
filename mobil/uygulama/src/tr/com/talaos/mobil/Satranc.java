package tr.com.talaos.mobil;

import android.graphics.*;
import android.util.Base64;
import android.view.*;
import android.widget.*;
import java.util.concurrent.*;

/** Satranç: kurallar ve rakip masaüstünün C kodunda (chess.h) */
final class Satranc extends Ekran {
    private static final ExecutorService is = Executors.newSingleThreadExecutor(); /* çekirdeğe hep aynı iş parçacığından girilir */
    private static boolean kurulu;
    private byte[] b = new byte[69], hedef = new byte[64];
    private int sec = -1;
    private boolean dusunuyor;
    private TextView durum;
    private Tahta t;
    private final Bitmap[] tas = new Bitmap[12];
    @Override String ad() { return Dil.c("Satranç"); }
    @Override boolean buyukBaslik() { return false; }
    @Override View kur() {
        for (int i = 0; i < 12; i++) try (java.io.InputStream s = a.getAssets().open("tas/" + i + ".png")) { tas[i] = BitmapFactory.decodeStream(s); } catch (java.io.IOException ignored) { }
        sag("more", "Diğer", () -> Menu.ac(a, sagda, new Menu.S("Hamleyi Geri Al", "undo", () -> { if (!dusunuyor) is(Yerel::satGeri); }), new Menu.S("Yeni Oyun", "plus", this::yeniOyun).bolum()));
        LinearLayout l = Ui.dikey(a);
        l.setGravity(Gravity.CENTER_HORIZONTAL);
        durum = Ui.ortala(Ui.yazi(a, "", 20, Ui.S, Ui.yazi));
        durum.setAccessibilityLiveRegion(View.ACCESSIBILITY_LIVE_REGION_POLITE);
        l.addView(durum, Ui.lp(-1, -2, 16, 30, 16, 20));
        t = new Tahta();
        l.addView(t, Ui.lp(-1, 0, 8, 0, 8, 0));
        t.getLayoutParams().height = -2;
        LinearLayout d = Ui.yatay(a);
        d.addView(Ui.dugme(a, "Geri Al", false, () -> { if (!dusunuyor) is(Yerel::satGeri); }), Ui.lp(0, 50, 1));
        LinearLayout.LayoutParams p = Ui.lp(0, 50, 1);
        p.setMarginStart(Ui.dp(12));
        d.addView(Ui.dugme(a, "Yeni Oyun", true, this::yeniOyun), p);
        l.addView(d, Ui.lp(-1, -2, 16, 24, 16, 16));
        is(() -> {
            if (kurulu) return;
            kurulu = true;
            Yerel.satYeni();
            byte[] g = Base64.decode(Ayar.yerel.getString("satranc", ""), 0);
            for (int i = 0; i + 1 < g.length; i += 2) if (!Yerel.satOyna(g[i], g[i + 1])) break;
        });
        return kaydir(l);
    }
    private void yeniOyun() { Ui.sor(a, "Yeni oyun başlasın mı?", "Süren oyun silinir.", "Yeni Oyun", "Vazgeç", false, () -> { if (!dusunuyor) is(Yerel::satYeni); }); }
    /** çekirdekte çalıştırır, sonra tahtayı yeniler; sıra siyahtaysa rakip oynar */
    private void is(Runnable r) {
        sec = -1;
        is.execute(() -> {
            r.run();
            tazele();
            if (b[64] == 1 && b[65] == 0) { Yerel.satRakip(); tazele(); }
        });
    }
    private void tazele() {
        byte[] n = Yerel.satTahta();
        String d = Yerel.satDurum();
        Ayar.yerel.edit().putString("satranc", Base64.encodeToString(Yerel.satGecmis(), Base64.NO_WRAP)).apply();
        b = n;
        a.runOnUiThread(() -> { dusunuyor = n[64] == 1 && n[65] == 0; durum.setText(Dil.c(d)); t.invalidate(); });
    }
    private final class Tahta extends View {
        private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG);
        Tahta() { super(a); setContentDescription(Dil.c("Satranç")); }
        @Override protected void onMeasure(int w, int h) { int n = Math.min(MeasureSpec.getSize(w), Ui.dp(560)); setMeasuredDimension(n, n); }
        @Override protected void onDraw(Canvas c) {
            float k = getWidth() / 8f;
            Path y = new Path();
            y.addRoundRect(0, 0, getWidth(), getHeight(), Ui.dp(8), Ui.dp(8), Path.Direction.CW);
            c.clipPath(y);
            for (int s = 0; s < 64; s++) {
                float x = s % 8 * k, yy = s / 8 * k;
                int r = (s % 8 + s / 8 & 1) == 1 ? 0xFFB58863 : 0xFFF0D9B5;
                if (s == (b[66] & 255) || s == (b[67] & 255)) r = Ui.karis(r, 0xFFF7F769, 0.45f);
                if (s == sec) r = Ui.karis(r, 0xFF2F6FDB, 0.5f);
                p.setColor(r);
                c.drawRect(x, yy, x + k, yy + k, p);
                if (s == (b[68] & 255)) { p.setColor(0x80FF3B30); c.drawCircle(x + k / 2, yy + k / 2, k * 0.48f, p); }
                p.setColor(-1);
                if (b[s] > 0 && tas[b[s] - 1] != null) c.drawBitmap(tas[b[s] - 1], null, new RectF(x - k * 0.05f, yy - k * 0.09f, x + k * 1.05f, yy + k * 1.01f), p);
                if (sec >= 0 && hedef[s] != 0) {
                    p.setColor(0x801D4ED8);
                    if (b[s] > 0) { p.setStyle(Paint.Style.STROKE); p.setStrokeWidth(k * 0.08f); c.drawCircle(x + k / 2, yy + k / 2, k * 0.45f, p); p.setStyle(Paint.Style.FILL); } else c.drawCircle(x + k / 2, yy + k / 2, k * 0.15f, p);
                }
            }
        }
        @Override public boolean onTouchEvent(MotionEvent e) {
            if (e.getActionMasked() != MotionEvent.ACTION_UP) return true;
            int s = Math.min(7, (int) (e.getY() * 8 / getHeight())) * 8 + Math.min(7, (int) (e.getX() * 8 / getWidth()));
            if (s < 0 || s > 63 || dusunuyor || b[65] != 0) return true;
            if (sec >= 0 && hedef[s] != 0) { int n = sec; dusunuyor = true; performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY); is(() -> Yerel.satOyna(n, s)); }
            else if (b[s] >= 1 && b[s] <= 6) { sec = s; java.util.Arrays.fill(hedef, (byte) 0); is.execute(() -> { byte[] h = Yerel.satHedef(s); a.runOnUiThread(() -> { hedef = h; invalidate(); }); }); }
            else sec = -1;
            invalidate();
            return true;
        }
    }
}
