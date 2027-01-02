package tr.com.talaos.mobil;

import android.content.Context;
import android.graphics.*;
import android.graphics.drawable.Drawable;
import java.io.*;
import java.util.*;

/** Masaüstünün simgeleri (tools/openart.h, SYMS): 24×24 ızgarada çizgi ve dolgular; her boyda keskin çizilir. */
final class Simge extends Drawable {
    private static final HashMap<String, String> tanim = new HashMap<>();
    private static final class Kat { boolean cizgi, sil; final Path yol = new Path(); }
    private static final HashMap<String, List<Kat>> hazir = new HashMap<>();
    private final List<Kat> kat;
    private final int boy;
    private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final boolean silen;
    private static final PorterDuffXfermode SIL = new PorterDuffXfermode(PorterDuff.Mode.CLEAR);
    private final RectF yer = new RectF();

    static void hazirla(Context c) {
        for (String d : new String[]{"simgeler.txt", "simgeler-mobil.txt"}) try (BufferedReader r = new BufferedReader(new InputStreamReader(c.getAssets().open(d)))) {
            for (String s; (s = r.readLine()) != null;) { int i = s.indexOf('\t'); if (i > 0) tanim.put(s.substring(0, i), s.substring(i + 1)); }
        } catch (IOException ignored) { }
    }
    Simge(String ad, float dp, int renk) {
        kat = hazir.computeIfAbsent(ad, Simge::oku);
        boy = Ui.dp(dp);
        p.setColor(renk);
        p.setStrokeWidth(2);
        p.setStrokeCap(Paint.Cap.ROUND);
        p.setStrokeJoin(Paint.Join.ROUND);
        boolean s = false;
        for (Kat k : kat) s |= k.sil;
        silen = s;
    }
    private static List<Kat> oku(String ad) {
        List<Kat> l = new ArrayList<>();
        for (String s : tanim.getOrDefault(ad, "s O 12 12 9").split("\\|")) {
            Kat k = new Kat();
            char kip = s.charAt(0);
            k.cizgi = kip == 's' || kip == 'c';
            k.sil = kip == 'c' || kip == 'k';
            StringTokenizer t = new StringTokenizer(s.substring(1));
            while (t.hasMoreTokens()) {
                char c = t.nextToken().charAt(0);
                int n = c == 'Z' ? 0 : c == 'M' || c == 'L' ? 2 : c == 'O' ? 3 : c == 'Q' ? 4 : c == 'C' ? 6 : 5;
                float[] v = new float[n];
                for (int i = 0; i < n; i++) v[i] = Float.parseFloat(t.nextToken());
                switch (c) {
                    case 'M': k.yol.moveTo(v[0], v[1]); break;
                    case 'L': k.yol.lineTo(v[0], v[1]); break;
                    case 'Q': k.yol.quadTo(v[0], v[1], v[2], v[3]); break;
                    case 'C': k.yol.cubicTo(v[0], v[1], v[2], v[3], v[4], v[5]); break;
                    case 'Z': k.yol.close(); break;
                    case 'O': k.yol.addCircle(v[0], v[1], v[2], Path.Direction.CW); break;
                    case 'R': { float r = Math.min(v[4], Math.min(v[2], v[3]) / 2); k.yol.addRoundRect(v[0], v[1], v[0] + v[2], v[1] + v[3], r, r, Path.Direction.CW); break; }
                    case 'A': k.yol.addArc(v[0] - v[2], v[1] - v[2], v[0] + v[2], v[1] + v[2], v[3], v[4] - v[3]); break;
                    case 'G': {
                        int dis = (int) v[4];
                        for (int i = 0; i < dis * 4; i++) {
                            double a = 2 * Math.PI * (i + 0.5) / (dis * 4), r = i % 4 == 1 || i % 4 == 2 ? v[2] : v[3];
                            float x = (float) (v[0] + r * Math.cos(a)), y = (float) (v[1] + r * Math.sin(a));
                            if (i == 0) k.yol.moveTo(x, y); else k.yol.lineTo(x, y);
                        }
                        k.yol.close();
                        break;
                    }
                    default: break;
                }
            }
            l.add(k);
        }
        return l;
    }
    @Override public void draw(Canvas c) {
        Rect b = getBounds();
        float s = Math.min(b.width(), b.height()) / 24f;
        yer.set(b);
        int n = silen ? c.saveLayer(yer, null) : c.save();
        c.translate(b.centerX() - 12 * s, b.centerY() - 12 * s);
        c.scale(s, s);
        for (Kat k : kat) {
            p.setStyle(k.cizgi ? Paint.Style.STROKE : Paint.Style.FILL);
            p.setXfermode(k.sil ? SIL : null);
            c.drawPath(k.yol, p);
        }
        c.restoreToCount(n);
    }
    @Override public int getIntrinsicWidth() { return boy; }
    @Override public int getIntrinsicHeight() { return boy; }
    @Override public void setAlpha(int a) { p.setAlpha(a); invalidateSelf(); }
    @Override public void setColorFilter(ColorFilter f) { p.setColorFilter(f); invalidateSelf(); }
    @Override public int getOpacity() { return PixelFormat.TRANSLUCENT; }
}
