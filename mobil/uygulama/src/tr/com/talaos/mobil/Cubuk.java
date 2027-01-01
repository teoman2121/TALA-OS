package tr.com.talaos.mobil;

import android.os.Build;
import android.view.*;

/**
 * Tam ekranda kenardan kaydırınca Android kendi durum ve gezinme çubuklarını birkaç saniyeliğine gösterir.
 * Parmak kenardayken çubukların denetimi alınır ve görünmez tutulur; böylece kendi panellerimizin üstüne binmezler.
 * Android 24 dp'lik kaydırmada denetimi bir kez geri alır, hemen yeniden istenir.
 */
final class Cubuk {
    private final Window w;
    private Object denet;
    private boolean gezinme;
    private int deneme;
    boolean istenen;
    Cubuk(Window w) { this.w = w; }
    void tut(boolean gezinme) {
        if (Build.VERSION.SDK_INT < 30 || istenen) return;
        istenen = true;
        this.gezinme = gezinme;
        deneme = 0;
        Yeni.tut(this);
    }
    void birak() {
        istenen = false;
        if (Build.VERSION.SDK_INT >= 30) Yeni.birak(this);
    }
    private static final class Yeni {
        static int turler(Cubuk c) { return WindowInsets.Type.statusBars() | (c.gezinme ? WindowInsets.Type.navigationBars() : 0); }
        static void tut(Cubuk c) {
            WindowInsetsController k = c.w.getInsetsController();
            if (k == null || !c.istenen) return;
            k.controlWindowInsetsAnimation(turler(c), -1, null, null, new WindowInsetsAnimationControlListener() {
                @Override public void onReady(WindowInsetsAnimationController a, int t) { c.denet = a; a.setInsetsAndAlpha(a.getHiddenStateInsets(), 0, 0); if (!c.istenen) birak(c); }
                @Override public void onFinished(WindowInsetsAnimationController a) { if (c.denet == a) c.denet = null; }
                @Override public void onCancelled(WindowInsetsAnimationController a) { if (c.denet == a) c.denet = null; if (c.istenen && ++c.deneme < 6) c.w.getDecorView().post(() -> tut(c)); }
            });
        }
        static void birak(Cubuk c) {
            WindowInsetsAnimationController a = (WindowInsetsAnimationController) c.denet;
            c.denet = null;
            if (a != null && !a.isFinished() && !a.isCancelled()) a.finish(false);
            WindowInsetsController k = c.w.getInsetsController();
            if (k != null) k.hide(turler(c));
        }
    }
}
