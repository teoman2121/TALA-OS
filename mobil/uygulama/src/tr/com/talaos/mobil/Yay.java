package tr.com.talaos.mobil;

import android.view.Choreographer;

/** iOS'taki gibi yay: tepki (sn) ve sönüm (1 = taşmasız). Yarıda kesilince hızını ve yerini korur. */
final class Yay implements Choreographer.FrameCallback {
    interface Adim { void oldu(float x); }
    private final float k, c;
    private final Adim adim;
    float x, v, hedef;
    private long son;
    private boolean calisiyor;
    private Runnable bitince;
    Yay(float tepki, float sonum, float ilk, Adim a) {
        double w = 2 * Math.PI / tepki;
        k = (float) (w * w);
        c = (float) (2 * sonum * w);
        x = hedef = ilk;
        adim = a;
    }
    boolean calisiyor() { return calisiyor; }
    void kur(float y) { dur(); x = hedef = y; v = 0; adim.oldu(y); }
    void dur() { calisiyor = false; bitince = null; Choreographer.getInstance().removeFrameCallback(this); }
    void git(float h, float hiz, Runnable son_) {
        hedef = h;
        v = hiz;
        bitince = son_;
        if (Ayar.sayi("motion", 0) == 1) { x = h; v = 0; adim.oldu(x); bitti(); return; }
        if (calisiyor) return;
        calisiyor = true;
        son = 0;
        Choreographer.getInstance().postFrameCallback(this);
    }
    void git(float h, Runnable r) { git(h, v, r); }
    private void bitti() { calisiyor = false; Runnable r = bitince; bitince = null; if (r != null) r.run(); }
    @Override public void doFrame(long t) {
        if (!calisiyor) return;
        float dt = son == 0 ? 1 / 120f : Math.min(0.04f, (t - son) / 1e9f);
        son = t;
        int n = Math.max(1, Math.round(dt * 960));
        for (int i = 0; i < n; i++) { float h = dt / n; v += (k * (hedef - x) - c * v) * h; x += v * h; }
        if (Math.abs(hedef - x) < 0.0008f && Math.abs(v) < 0.02f) { x = hedef; v = 0; adim.oldu(x); bitti(); return; }
        adim.oldu(x);
        Choreographer.getInstance().postFrameCallback(this);
    }
}
