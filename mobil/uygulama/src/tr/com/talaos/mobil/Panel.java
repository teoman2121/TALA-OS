package tr.com.talaos.mobil;

import android.view.View;
import android.widget.FrameLayout;

/** Ana ekranın üstüne açılan yüzey (Denetim Merkezi, Bildirim Merkezi, Spotlight). t: 0 kapalı, 1 açık; parmağı izler. */
abstract class Panel extends FrameLayout {
    final Ev ev;
    final FrameLayout ic;
    private final Yay yay;
    float t;
    Panel(Ev ev, float tepki, float sonum) {
        super(ev);
        this.ev = ev;
        yay = new Yay(tepki, sonum, 0, this::konum);
        ic = new FrameLayout(ev);
        addView(ic, new LayoutParams(-1, -1));
        setVisibility(GONE);
        setClickable(true);
        setOnClickListener(v -> kapat());
    }
    /** açılmadan hemen önce içerik tazelenir */
    abstract void hazirlan();
    abstract void ciz(float t);
    void acildi() { }
    void kapandi() { }
    /** içerik o yönde daha fazla kaymıyorsa kapatma hareketi başlayabilir */
    boolean kapanabilir() { return true; }
    boolean acik() { return getVisibility() == VISIBLE && yay.hedef > 0; }
    void konum(float v) {
        if (v > 0 && getVisibility() != VISIBLE) { hazirlan(); setVisibility(VISIBLE); ev.panelAcildi(this, true); }
        t = v;
        ciz(v);
    }
    void parmak(float v) { yay.dur(); yay.x = v; yay.hedef = 1; konum(v); }
    void ac() { git(1, 0); }
    void kapat() { git(0, 0); }
    void git(float h, float hiz) {
        if (h == 0 && getVisibility() != VISIBLE) return;
        boolean acilis = h == 1;
        yay.git(h, hiz, () -> { if (!acilis) { setVisibility(GONE); ev.panelAcildi(this, false); kapandi(); } });
        if (acilis) acildi();
    }
    void dur() { yay.dur(); }
    /** animasyonsuz kapatır: başka uygulama öne geçtiğinde */
    void konumSifirla() { yay.kur(0); setVisibility(GONE); ev.panelAcildi(this, false); kapandi(); }
    static boolean kayar(View v, int yon) { return v.canScrollVertically(yon); }
}
