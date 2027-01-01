package tr.com.talaos.mobil;

import android.graphics.*;
import android.os.Handler;
import android.os.Looper;
import android.view.*;
import android.widget.*;
import java.util.*;

/** İkon ve araç takımı taşıma: sayfalar ve Dock arasında, klasöre bırakarak, klasörden dışarı */
final class Surukle {
    private final Ev ev;
    private final Handler el = new Handler(Looper.getMainLooper());
    private Duzen.Y o;
    private ImageView g;
    private float dx, dy, cx, cy;
    /* sürükleme başlamadan önceki düzen (sürüklenen öğe hariç) */
    private final List<Duzen.Y> bazL = new ArrayList<>(), bazD = new ArrayList<>();
    private final Map<Duzen.Y, int[]> bazYer = new IdentityHashMap<>();
    private String hedef = ""; /* "d:sıra", "s:sayfa:x:y", "k" */
    private Duzen.Y klasor;
    private long kenarT;
    private final Runnable uygula = this::uygulaHedef;
    Surukle(Ev ev) { this.ev = ev; }
    boolean etkin() { return g != null; }

    /** v: kaldırılan görünüm; y: düzendeki karşılığı (açık klasörden alınmışsa yeni öğe) */
    void basla(View v, Duzen.Y y, float x, float yy) {
        o = y;
        Kaynak k = (Kaynak) v;
        RectF r = new RectF();
        k.yer(r);
        g = new ImageView(ev);
        g.setImageBitmap(v instanceof Arac ? ((Arac) v).gorunum() : ((Oge) v).gorunum());
        g.setScaleType(ImageView.ScaleType.FIT_XY);
        FrameLayout.LayoutParams p = new FrameLayout.LayoutParams(Math.round(r.width()), Math.round(r.height()));
        ev.surukKat.addView(g, p);
        g.setOutlineProvider(new ViewOutlineProvider() { @Override public void getOutline(View w, Outline q) { q.setRoundRect(0, 0, w.getWidth(), w.getHeight(), k.kose()); q.setAlpha(0.6f); } });
        g.setElevation(Ui.dp(10));
        dx = r.centerX() - x;
        dy = r.centerY() - yy;
        g.setTranslationX(r.left);
        g.setTranslationY(r.top);
        g.animate().scaleX(1.13f).scaleY(1.13f).alpha(0.92f).setDuration(Ui.sure(180)).setInterpolator(Ui.EGRI);
        ev.duzen.l.remove(o);
        ev.duzen.dock.remove(o);
        bazL.clear(); bazL.addAll(ev.duzen.l);
        bazD.clear(); bazD.addAll(ev.duzen.dock);
        bazYer.clear();
        for (Duzen.Y q : bazL) bazYer.put(q, new int[]{q.s, q.x, q.y});
        ev.sayfalar.gizli = ev.dock.gizli = o;
        ev.sayfalar.performHapticFeedback(HapticFeedbackConstants.LONG_PRESS);
        hedef = "";
        klasor = null;
        tasi(x, yy);
        /* ilk hedef kendi yeridir: öteki ikonlar hemen oynamaz */
        el.removeCallbacks(uygula);
        el.postDelayed(uygula, 220);
    }
    boolean olay(MotionEvent e) {
        int a = e.getActionMasked();
        if (a == MotionEvent.ACTION_MOVE) tasi(e.getX(), e.getY());
        else if (a == MotionEvent.ACTION_UP || a == MotionEvent.ACTION_CANCEL) birak();
        return true;
    }
    private void tasi(float x, float yy) {
        cx = x + dx;
        cy = yy + dy;
        g.setTranslationX(cx - g.getLayoutParams().width / 2f);
        g.setTranslationY(cy - g.getLayoutParams().height / 2f);
        float W = ev.sayfalar.getWidth();
        long n = System.currentTimeMillis();
        int kenar = x < Ui.dp(20) ? -1 : x > W - Ui.dp(20) ? 1 : 0;
        if (kenar == 0) kenarT = n;
        else if (n - kenarT > 620) { kenarT = n; int s = ev.sayfalar.sayfa + kenar; if (s >= 0 && s < ev.sayfalar.ikonSayfa()) ev.sayfalar.git(s, 0); }
        if (ev.klasorAcik()) { if (!ev.klasorIci(x, yy)) ev.klasorKapat(); return; }
        if (!ev.sayfalar.yay.calisiyor()) hedefle();
    }
    private void hedefle() {
        boolean tek = o.w == 1 && o.h == 1;
        String y;
        Duzen.Y kl = null;
        if (tek && cy > ev.dock.getTop() - Ui.dp(14) && bazD.size() < Duzen.DOCK) {
            int n = bazD.size() + 1;
            float w = ev.hucreW, sol = ev.dock.getLeft() + (ev.dock.getWidth() - n * w) / 2;
            y = "d:" + (int) Ui.sinir((float) Math.floor((cx - sol) / w), 0, n - 1);
        } else {
            int s = (int) Ui.sinir(ev.sayfalar.sayfa, 0, ev.sayfalar.ikonSayfa() - 1);
            if (!tek) {
                int hx = Math.round((cx - g.getLayoutParams().width / 2f - ev.pay) / ev.hucreW), hy = Math.round((cy - g.getLayoutParams().height / 2f - ev.izgaraUst) / ev.hucreH);
                y = "s:" + s + ":" + (int) Ui.sinir(hx, 0, Duzen.SUT - o.w) + ":" + (int) Ui.sinir(hy, 0, ev.duzen.sat - o.h);
            } else {
                float fx = (cx - ev.pay) / ev.hucreW, fy = (cy - ev.izgaraUst + Ui.dpf(Oge.ETIKET) / 2) / ev.hucreH;
                int hx = (int) Ui.sinir((float) Math.floor(fx), 0, Duzen.SUT - 1), hy = (int) Ui.sinir((float) Math.floor(fy), 0, ev.duzen.sat - 1);
                Duzen.Y q = bazda(s, hx, hy);
                float kx = fx - hx - 0.5f, ky = fy - hy - 0.5f;
                if (q != null && q.t != 'w' && o.t == 'u' && Math.abs(kx) < 0.2f && Math.abs(ky) < 0.24f) { kl = q; y = "k:" + s + ":" + hx + ":" + hy; }
                else { if (q != null && q.t != 'w' && kx > 0.2f && hx < Duzen.SUT - 1) hx++; y = "s:" + s + ":" + hx + ":" + hy; }
            }
        }
        if (y.equals(hedef)) return;
        hedef = y;
        klasorVur(null);
        klasorAday = kl;
        el.removeCallbacks(uygula);
        el.postDelayed(uygula, kl != null ? 360 : 190);
    }
    private Duzen.Y klasorAday;
    private Duzen.Y bazda(int s, int x, int y) { for (Duzen.Y q : bazL) { int[] k = bazYer.get(q); if (k[0] == s && x >= k[1] && x < k[1] + q.w && y >= k[2] && y < k[2] + q.h) return q; } return null; }
    private void klasorVur(Duzen.Y q) {
        if (klasor == q) return;
        for (Duzen.Y x : new Duzen.Y[]{klasor, q}) if (x != null) { View v = ev.sayfalar.gor.get(x); if (v instanceof Oge) { Oge w = (Oge) v; boolean ac = x == q; android.animation.ValueAnimator a = android.animation.ValueAnimator.ofFloat(ac ? 0 : 1, ac ? 1 : 0); a.setDuration(Ui.sure(220)); a.addUpdateListener(z -> w.klasorlen((float) z.getAnimatedValue())); a.start(); } }
        klasor = q;
        if (q != null) g.animate().scaleX(0.8f).scaleY(0.8f).setDuration(Ui.sure(200)); else g.animate().scaleX(1.13f).scaleY(1.13f).setDuration(Ui.sure(200));
    }
    private void geriYukle() {
        ev.duzen.l.clear();
        ev.duzen.l.addAll(bazL);
        for (Map.Entry<Duzen.Y, int[]> e : bazYer.entrySet()) { int[] k = e.getValue(); e.getKey().s = k[0]; e.getKey().x = k[1]; e.getKey().y = k[2]; }
        ev.duzen.dock.clear();
        ev.duzen.dock.addAll(bazD);
    }
    private void uygulaHedef() {
        if (g == null) return;
        geriYukle();
        String[] p = hedef.split(":");
        if (hedef.startsWith("d")) ev.duzen.dock.add(Integer.parseInt(p[1]), o);
        else if (hedef.startsWith("s")) ev.duzen.koy(o, Integer.parseInt(p[1]), Integer.parseInt(p[2]), Integer.parseInt(p[3]));
        else if (hedef.startsWith("k")) { klasorVur(klasorAday); }
        ev.sayfalar.yerlestir(true);
        ev.dock.yerlestir(true);
    }
    private void birak() {
        el.removeCallbacks(uygula);
        if (hedef.isEmpty()) hedefle();
        el.removeCallbacks(uygula);
        Duzen.Y kl = klasor;
        ImageView s = g;
        if (kl != null) { /* klasöre bırakıldı */
            geriYukle();
            if (kl.t == 'k') kl.ic.add(o.k);
            else {
                Duzen.Y n = new Duzen.Y('k', klasorAdi(kl.k, o.k));
                n.s = kl.s; n.x = kl.x; n.y = kl.y;
                n.ic.add(kl.k);
                n.ic.add(o.k);
                ev.duzen.l.remove(kl);
                ev.duzen.l.add(n);
            }
            bitir();
            s.animate().scaleX(0.2f).scaleY(0.2f).alpha(0).setDuration(Ui.sure(200)).withEndAction(() -> ev.surukKat.removeView(s));
            return;
        }
        if (hedef.startsWith("k")) { String[] p = hedef.split(":"); hedef = "s:" + p[1] + ":" + p[2] + ":" + p[3]; }
        uygulaHedef();
        Duzen.Y q = o;
        RectF r = new RectF();
        int i = ev.duzen.dock.indexOf(q);
        if (i >= 0) ev.dock.yer(i, ev.duzen.dock.size(), r);
        else {
            ev.sayfalar.hucre(q.s, q.x, q.y, q.w, q.h, r);
            r.offset(-ev.sayfalar.sayfa * ev.sayfalar.getWidth(), 0);
            float b = Ui.dpf(Ev.IKON), sol = r.left + (ev.hucreW - b) / 2, ust = r.top + Oge.ust(ev.hucreH, b);
            if (q.t != 'w') r.set(sol, ust, sol + b, ust + b); else { float w = s.getLayoutParams().width, kay = q.w == 4 ? 0 : q.x / 2f * (q.w * ev.hucreW - (ev.hucreW - b) - w); r.set(sol + kay, ust, sol + kay + w, ust + s.getLayoutParams().height); }
        }
        s.animate().translationX(r.left).translationY(r.top).scaleX(1).scaleY(1).alpha(1).setDuration(Ui.sure(300)).setInterpolator(Ui.EGRI).withEndAction(() -> { ev.sayfalar.gizli = ev.dock.gizli = null; ev.sayfalar.yerlestir(false); ev.dock.yerlestir(false); ev.surukKat.removeView(s); });
        g = null;
        klasor = null;
        ev.duzen.kaydet();
    }
    private void bitir() { g = null; klasor = null; ev.sayfalar.gizli = ev.dock.gizli = null; ev.sayfalar.yerlestir(true); ev.dock.yerlestir(true); ev.duzen.kaydet(); }
    /** yeni klasörün adı içindekilerin kümesinden gelir */
    private static String klasorAdi(String a, String b) { Uygulamalar.U x = Uygulamalar.harita.get(a), y = Uygulamalar.harita.get(b); return Dil.c(x != null && y != null && x.grup.equals(y.grup) ? x.grup : x != null ? x.grup : "Klasör"); }
}
