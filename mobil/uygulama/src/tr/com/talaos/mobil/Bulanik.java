package tr.com.talaos.mobil;

import android.content.Context;
import android.graphics.RenderEffect;
import android.graphics.Shader;
import android.os.Build;
import android.view.View;
import android.view.ViewGroup;
import android.widget.FrameLayout;

/** Gerçek arka plan bulanıklığı (Android 12 ve üstü); eskilerde yalnızca karartma kalır */
final class Bulanik {
    private Bulanik() {}
    /** yarıçapın basamağı: küçükken sık, büyükken seyrek; basamak değişmedikçe efekt yeniden üretilmez */
    private static int basamak(float r) { return r < 1 ? 0 : (int) Math.round(8 * Math.log(1 + r / 8)); }
    private static float yaricap(int n) { return 8 * (float) (Math.exp(n / 8.0) - 1); }
    static void yap(View v, float r) {
        if (Build.VERSION.SDK_INT < 31) return;
        int n = basamak(r);
        Object o = v.getTag(R.id.bulanik);
        if (o instanceof Integer ? (int) o == n : n == 0) return;
        v.setTag(R.id.bulanik, n);
        if (v.getParent() instanceof Kat) ((Kat) v.getParent()).yap(yaricap(n));
        else v.setRenderEffect(n <= 0 ? null : RenderEffect.createBlurEffect(yaricap(n), yaricap(n), Shader.TileMode.CLAMP));
    }

    /**
     * Tam ekran katmanların bulanıklığı düşük çözünürlükte hesaplanır: katman 1/k boyunda çizilip bulanıklaşır, sonra k kat büyütülür.
     * Bulanık görüntüde ayrıntı kalmadığından sonuç aynı görünür; ekran kartının işi k² kat azalır. İçerik 'ic'e eklenir.
     */
    static final class Kat extends FrameLayout {
        final FrameLayout ic;
        private int k = 1;
        Kat(Context c) {
            super(c);
            setClipChildren(false);
            ic = new FrameLayout(c);
            ic.setClipChildren(false);
            addView(ic, new LayoutParams(-1, -1));
            for (View v : new View[]{this, ic}) { v.setPivotX(0); v.setPivotY(0); }
        }
        static FrameLayout ekle(ViewGroup ust) { Kat t = new Kat(ust.getContext()); ust.addView(t, new FrameLayout.LayoutParams(-1, -1)); return t.ic; }
        private void yap(float r) {
            int y = r < 3 ? 1 : r < 10 ? 2 : 4;
            if (y != k) {
                k = y;
                boyla();
                setScaleX(k); setScaleY(k);
                ic.setScaleX(1f / k); ic.setScaleY(1f / k);
            }
            setRenderEffect(r <= 0 ? null : RenderEffect.createBlurEffect(r / k, r / k, Shader.TileMode.CLAMP));
        }
        private void boyla() { setRight(getLeft() + (getMeasuredWidth() + k - 1) / k); setBottom(getTop() + (getMeasuredHeight() + k - 1) / k); }
        @Override protected void onLayout(boolean d, int l, int t, int r, int b) { super.onLayout(d, l, t, r, b); if (k > 1) boyla(); }
    }
}
