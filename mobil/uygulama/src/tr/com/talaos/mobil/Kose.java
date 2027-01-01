package tr.com.talaos.mobil;

import android.graphics.*;
import android.graphics.drawable.Drawable;

/** iOS'un sürekli eğrili köşesi: eğri düz kenara birden değil, kademeli bağlanır */
final class Kose {
    private static final float A = 1.528665f, B = 1.08849296f, C = 0.86840694f, D = 0.63149379f, E = 0.07491139f, F = 0.37282383f, G = 0.16905956f;
    private Kose() {}
    static Path yol(Path p, float l, float t, float r, float b, float y) {
        float kisa = Math.min(r - l, b - t) / 2;
        p.rewind();
        if (y * A > kisa) { y = Math.min(y, kisa); p.addRoundRect(l, t, r, b, y, y, Path.Direction.CW); return p; }
        p.moveTo(l + A * y, t);
        p.lineTo(r - A * y, t);
        p.cubicTo(r - B * y, t, r - C * y, t, r - D * y, t + E * y);
        p.cubicTo(r - F * y, t + G * y, r - G * y, t + F * y, r - E * y, t + D * y);
        p.cubicTo(r, t + C * y, r, t + B * y, r, t + A * y);
        p.lineTo(r, b - A * y);
        p.cubicTo(r, b - B * y, r, b - C * y, r - E * y, b - D * y);
        p.cubicTo(r - G * y, b - F * y, r - F * y, b - G * y, r - D * y, b - E * y);
        p.cubicTo(r - C * y, b, r - B * y, b, r - A * y, b);
        p.lineTo(l + A * y, b);
        p.cubicTo(l + B * y, b, l + C * y, b, l + D * y, b - E * y);
        p.cubicTo(l + F * y, b - G * y, l + G * y, b - F * y, l + E * y, b - D * y);
        p.cubicTo(l, b - C * y, l, b - B * y, l, b - A * y);
        p.lineTo(l, t + A * y);
        p.cubicTo(l, t + B * y, l, t + C * y, l + E * y, t + D * y);
        p.cubicTo(l + G * y, t + F * y, l + F * y, t + G * y, l + D * y, t + E * y);
        p.cubicTo(l + C * y, t, l + B * y, t, l + A * y, t);
        p.close();
        return p;
    }
    /** ikonların köşesi: kenarın %22,37'si */
    static final float IKON = 0.2237f;

    /** sürekli köşeli düz renk zemin */
    static final class Zemin extends Drawable {
        private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Path y = new Path();
        private final float r;
        private int renk;
        Zemin(int renk, float rdp) { this.renk = renk; p.setColor(renk); r = Ui.dp(rdp); }
        void renk(int c) { renk = c; p.setColor(c); invalidateSelf(); }
        @Override protected void onBoundsChange(Rect b) { yol(y, b.left, b.top, b.right, b.bottom, r); }
        @Override public void draw(Canvas c) { c.drawPath(y, p); }
        @Override public void setAlpha(int a) { p.setAlpha(Color.alpha(renk) * a / 255); invalidateSelf(); }
        @Override public void setColorFilter(ColorFilter f) { p.setColorFilter(f); }
        @Override public int getOpacity() { return PixelFormat.TRANSLUCENT; }
        @Override public void getOutline(Outline o) { Rect b = getBounds(); o.setRoundRect(b, Math.min(r, Math.min(b.width(), b.height()) / 2f)); }
    }
}
