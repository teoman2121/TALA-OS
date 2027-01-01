package tr.com.talaos.mobil;

import android.view.Choreographer;

/** Birkaç değeri (yer, en, boy) aynı karede taşıyan yaylar; her eksenin tepkisi ve sönümü ayrıdır. Birim: piksel. */
final class Yaylar implements Choreographer.FrameCallback {
    interface Adim { void oldu(); }
    final float[] x, v, hedef;
    private final float[] k, c;
    private final Adim adim;
    private final float esik;
    private long son;
    private boolean calisiyor;
    private Runnable bitince;
    Yaylar(int n, float esik, Adim a) { x = new float[n]; v = new float[n]; hedef = new float[n]; k = new float[n]; c = new float[n]; adim = a; this.esik = esik; }
    void ayar(int i, float tepki, float sonum) { double w = 2 * Math.PI / tepki; k[i] = (float) (w * w); c[i] = (float) (2 * sonum * w); }
    boolean calisiyor() { return calisiyor; }
    void dur() { calisiyor = false; bitince = null; Choreographer.getInstance().removeFrameCallback(this); }
    void kur(float... y) { dur(); for (int i = 0; i < x.length; i++) { x[i] = hedef[i] = y[i]; v[i] = 0; } adim.oldu(); }
    /** hiz null: eldeki hız korunur */
    void git(float[] h, float[] hiz, Runnable r) {
        System.arraycopy(h, 0, hedef, 0, h.length);
        if (hiz != null) System.arraycopy(hiz, 0, v, 0, hiz.length);
        bitince = r;
        if (Ayar.sayi("motion", 0) == 1) { kurBitir(); return; }
        if (calisiyor) return;
        calisiyor = true;
        son = 0;
        Choreographer.getInstance().postFrameCallback(this);
    }
    private void kurBitir() {
        for (int i = 0; i < x.length; i++) { x[i] = hedef[i]; v[i] = 0; }
        calisiyor = false;
        adim.oldu();
        Runnable r = bitince;
        bitince = null;
        if (r != null) r.run();
    }
    @Override public void doFrame(long t) {
        if (!calisiyor) return;
        float dt = son == 0 ? 1 / 120f : Math.min(0.034f, (t - son) / 1e9f);
        son = t;
        int n = Math.max(1, Math.round(dt * 960));
        float h = dt / n;
        boolean bitti = true;
        for (int i = 0; i < x.length; i++) {
            for (int j = 0; j < n; j++) { v[i] += (k[i] * (hedef[i] - x[i]) - c[i] * v[i]) * h; x[i] += v[i] * h; }
            bitti &= Math.abs(hedef[i] - x[i]) < esik && Math.abs(v[i]) < esik * 24;
        }
        if (bitti) { kurBitir(); return; }
        adim.oldu();
        if (calisiyor) Choreographer.getInstance().postFrameCallback(this);
    }
}
