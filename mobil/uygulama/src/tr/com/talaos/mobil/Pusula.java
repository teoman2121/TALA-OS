package tr.com.talaos.mobil;

import android.content.Context;
import android.graphics.*;
import android.hardware.*;
import android.view.*;
import android.widget.*;

/** Pusula: dönen kadran, su terazisi, dokununca yön kilidi */
final class Pusula extends Ekran implements SensorEventListener {
    private final float[] R = new float[9], o = new float[3];
    private Kadran k;
    private TextView t, alt;
    private SensorManager m;
    private float yon, ex, ey;
    private boolean ilk = true;
    @Override String ad() { return ""; }
    @Override boolean koyuZemin() { return true; }
    @Override View kur() {
        LinearLayout l = Ui.dikey(a);
        k = new Kadran();
        l.addView(k, Ui.lp(-1, 0, 1));
        t = Ui.ortala(Ui.yazi(a, "—", 66, Ui.L, -1));
        l.addView(t, Ui.lp(-1, -2));
        alt = Ui.ortala(Ui.yazi(a, Dil.c("Manyetik kuzey"), 17, Ui.R, 0x99EBEBF5));
        l.addView(alt, Ui.lp(-1, -2, 0, 4, 0, 54));
        m = a.getSystemService(SensorManager.class);
        return l;
    }
    @Override void goster() {
        super.goster();
        Sensor s = m.getDefaultSensor(Sensor.TYPE_ROTATION_VECTOR);
        if (s == null || m.getDefaultSensor(Sensor.TYPE_MAGNETIC_FIELD) == null) { t.setText("—"); alt.setText(Dil.c("Bu telefonda pusula algılayıcısı yok.")); return; }
        m.registerListener(this, s, SensorManager.SENSOR_DELAY_GAME);
    }
    @Override void gizle() { super.gizle(); m.unregisterListener(this); }
    @Override public void onAccuracyChanged(Sensor s, int d) { if (alt != null) alt.setText(Dil.c(d == SensorManager.SENSOR_STATUS_ACCURACY_LOW ? "Ayarlamak için telefonu 8 çizerek hareket ettirin" : "Manyetik kuzey")); }
    @Override public void onSensorChanged(SensorEvent e) {
        SensorManager.getRotationMatrixFromVector(R, e.values);
        SensorManager.getOrientation(R, o);
        float h = (float) ((Math.toDegrees(o[0]) + 360) % 360), d = ((h - yon) % 360 + 540) % 360 - 180;
        yon = ilk ? h : (yon + d * 0.16f + 360) % 360;
        ilk = false;
        ex = Ui.ara(ex, Ui.sinir((float) Math.toDegrees(o[2]) / 25, -1, 1), 0.2f);
        ey = Ui.ara(ey, Ui.sinir((float) Math.toDegrees(o[1]) / 25, -1, 1), 0.2f);
        int g = Math.round(yon) % 360;
        String[] y = {"K", "KD", "D", "GD", "G", "GB", "B", "KB"};
        String s = g + "° " + Dil.c("yon:" + y[Math.round(g / 45f) % 8]).replace("yon:", "");
        if (!s.contentEquals(t.getText())) t.setText(s);
        k.invalidate();
    }
    private final class Kadran extends View {
        private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
        private float kilit = -1;
        Kadran() { super(a); setContentDescription(Dil.c("Pusula")); setOnClickListener(v -> { kilit = kilit < 0 ? yon : -1; performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY); invalidate(); }); }
        @Override protected void onDraw(Canvas c) {
            float x = getWidth() / 2f, y = getHeight() / 2f + Ui.dpf(4), r = Math.min(getWidth() / 2f - Ui.dpf(44), getHeight() / 2f - Ui.dpf(50));
            p.setStyle(Paint.Style.STROKE);
            p.setStrokeCap(Paint.Cap.BUTT);
            p.setColor(-1);
            p.setStrokeWidth(Ui.dpf(4));
            c.drawLine(x, y - r - Ui.dpf(11), x, y - r + Ui.dpf(27), p);
            if (kilit >= 0) { float d = ((yon - kilit) % 360 + 540) % 360 - 180; p.setColor(0xFFFF453A); p.setStrokeWidth(Ui.dpf(6)); c.drawArc(x - r - Ui.dpf(4), y - r - Ui.dpf(4), x + r + Ui.dpf(4), y + r + Ui.dpf(4), -90 - d, d, false, p); }
            c.save();
            c.rotate(-yon, x, y);
            for (int i = 0; i < 360; i += 2) {
                boolean b = i % 30 == 0;
                p.setColor(b ? -1 : 0x80FFFFFF);
                p.setStrokeWidth(Ui.dpf(b ? 2.4f : 1.3f));
                c.save();
                c.rotate(i, x, y);
                c.drawLine(x, y - r, x, y - r + Ui.dpf(b ? 19 : 16), p);
                c.restore();
            }
            p.setStyle(Paint.Style.FILL);
            p.setColor(0xFFFF3B30);
            Path u = new Path();
            u.moveTo(x, y - r - Ui.dpf(11)); u.lineTo(x - Ui.dpf(7), y - r - Ui.dpf(1)); u.lineTo(x + Ui.dpf(7), y - r - Ui.dpf(1)); u.close();
            c.drawPath(u, p);
            p.setTextAlign(Paint.Align.CENTER);
            p.setColor(-1);
            String[] d = {"K", "D", "G", "B"};
            for (int i = 0; i < 360; i += 30) {
                double q = Math.toRadians(i - 90);
                boolean ana = i % 90 == 0;
                if (ana) { yaz(c, Dil.c("yon:" + d[i / 90]).replace("yon:", ""), x + (float) Math.cos(q) * (r - Ui.dpf(42)), y + (float) Math.sin(q) * (r - Ui.dpf(42)), 28, Ui.R); }
                yaz(c, "" + i, x + (float) Math.cos(q) * (r + Ui.dpf(22)), y + (float) Math.sin(q) * (r + Ui.dpf(22)), 15, Ui.M);
            }
            c.restore();
            /* su terazisi */
            p.setColor(0x33FFFFFF);
            float s = Ui.dpf(34);
            c.drawCircle(x + ex * s, y - ey * s, s, p);
            p.setStyle(Paint.Style.STROKE);
            p.setColor(0xB3FFFFFF);
            p.setStrokeWidth(Ui.dpf(1));
            c.drawLine(x - r * 0.42f, y, x + r * 0.42f, y, p);
            c.drawLine(x, y - r * 0.42f, x, y + r * 0.42f, p);
            p.setColor(-1);
            p.setStrokeWidth(Ui.dpf(1.6f));
            c.drawLine(x + ex * s - Ui.dpf(7), y - ey * s, x + ex * s + Ui.dpf(7), y - ey * s, p);
            c.drawLine(x + ex * s, y - ey * s - Ui.dpf(7), x + ex * s, y - ey * s + Ui.dpf(7), p);
            p.setStyle(Paint.Style.FILL);
        }
        /** yazılar kadranla dönmez, dik kalır */
        private void yaz(Canvas c, String s, float x, float y, float b, Typeface f) { p.setTypeface(f); p.setTextSize(Ui.dpf(b)); c.save(); c.rotate(yon, x, y); c.drawText(s, x, y + Ui.dpf(b) * 0.35f, p); c.restore(); }
    }
}
