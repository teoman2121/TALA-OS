package tr.com.talaos.mobil;

import android.graphics.*;
import android.view.*;
import android.widget.*;
import java.util.*;

/** iOS bağlam menüsü: basılan öğe öne çıkar, arka bulanıklaşır, menü öğenin yanından yayla açılır. Düğme menülerinde bulanıklık yoktur. */
final class Menu extends FrameLayout {
    static final class S {
        final String ad, simge; final Runnable is; Bitmap resim; boolean sil, kalinAyrac, secili;
        S(String ad, String simge, Runnable is) { this.ad = ad; this.simge = simge; this.is = is; }
        S sil() { sil = true; return this; }
        S bolum() { kalinAyrac = true; return this; }
        S secili(boolean v) { secili = v; return this; }
    }
    private static final int EN = 250, SATIR = 44;
    private final Taban a;
    private final Yay yay;
    private final View kart;
    private final ImageView on;
    private final boolean bulanik;
    private final Runnable bitince;
    private final View karart;
    private boolean kapandi;

    /** capa: öğenin ekrandaki yeri; resim: öne çıkarılacak görüntü (null: düğme menüsü) */
    private Menu(Taban a, RectF capa, Bitmap resim, List<S> l, Runnable bitince) {
        super(a);
        this.a = a;
        this.bitince = bitince;
        bulanik = resim != null;
        karart = new View(a);
        karart.setBackgroundColor(bulanik ? (Ui.koyu ? 0x66000000 : 0x33000000) : 0x00000000);
        addView(karart, new LayoutParams(-1, -1));
        on = new ImageView(a);
        if (resim != null) {
            on.setImageBitmap(resim);
            on.setScaleType(ImageView.ScaleType.FIT_XY);
            LayoutParams p = new LayoutParams(Math.round(capa.width()), Math.round(capa.height()));
            p.leftMargin = Math.round(capa.left);
            p.topMargin = Math.round(capa.top);
            addView(on, p);
        }
        LinearLayout k = Ui.dikey(a);
        k.setBackground(Ui.kutu(Ui.koyu ? 0xF5252527 : 0xF7F5F5F7, 13));
        k.setClipToOutline(true);
        int h = 0;
        for (S s : l) {
            if (k.getChildCount() > 0) { View c = new View(a); c.setBackgroundColor(s.kalinAyrac ? (Ui.koyu ? 0xFF161618 : 0x1F000000) : Ui.ayrac); int b = s.kalinAyrac ? Ui.dp(8) : Math.max(1, Ui.dp(0.34f)); k.addView(c, new LinearLayout.LayoutParams(-1, b)); h += b; }
            k.addView(satir(s), Ui.lp(-1, SATIR));
            h += Ui.dp(SATIR);
        }
        kart = k;
        int W = a.ustKat().getWidth(), H = a.ustKat().getHeight(), w = Ui.dp(EN), ara = Ui.dp(bulanik ? 12 : 6), pay = Ui.dp(12);
        boolean alta = capa.bottom + ara + h < H - Math.max(a.altPay, pay) - Ui.dp(10) || capa.top - ara - h < a.ustPay;
        int x = (int) Ui.sinir(capa.centerX() < W * 0.4f ? capa.left : capa.centerX() > W * 0.6f ? capa.right - w : capa.centerX() - w / 2f, pay, W - w - pay);
        int y = (int) Ui.sinir(alta ? capa.bottom + ara : capa.top - ara - h, a.ustPay, H - h - pay);
        LayoutParams p = new LayoutParams(w, -2);
        p.leftMargin = x;
        p.topMargin = y;
        addView(k, p);
        k.setElevation(Ui.dp(bulanik ? 8 : 20));
        k.setPivotX(Ui.sinir(capa.centerX() - x, 0, w));
        k.setPivotY(alta ? 0 : h);
        setLayoutDirection(LAYOUT_DIRECTION_LTR);
        setOnClickListener(v -> kapat(null));
        yay = new Yay(0.34f, 0.82f, 0, t -> {
            float e = Ui.sinir(t, 0, 1);
            kart.setScaleX(0.2f + 0.8f * t);
            kart.setScaleY(0.2f + 0.8f * t);
            kart.setAlpha(Ui.sinir(t * 2.2f, 0, 1));
            karart.setAlpha(e);
            on.setScaleX(1 + 0.07f * t);
            on.setScaleY(1 + 0.07f * t);
            if (bulanik) Bulanik.yap(a.arkaKat(), e * Ui.dpf(13));
        });
    }
    private View satir(S s) {
        LinearLayout o = Ui.yatay(a);
        Ui.ic(o, s.secili ? 8 : 16, 0, 16, 0);
        int c = s.sil ? Ui.kirmizi : Ui.yazi;
        if (s.secili) o.addView(Ui.simge(a, "check", 15, c), Ui.lp(18, 18, 0, 0, 6, 0));
        o.addView(Ui.tek(Ui.yazi(a, Dil.c(s.ad), 17, Ui.R, c)), Ui.lp(0, -2, 1));
        if (s.resim != null) { ImageView i = new ImageView(a); i.setImageBitmap(s.resim); o.addView(i, Ui.lp(24, 24)); }
        else if (s.simge != null) o.addView(Ui.simge(a, s.simge, 20, c), Ui.lp(24, 24));
        o.setBackground(Ui.satirZemin(0));
        o.setAccessibilityDelegate(new Ui.DugmeErisim());
        o.setOnClickListener(v -> kapat(s.is));
        return o;
    }
    static Menu ac(Taban a, RectF capa, Bitmap resim, List<S> l, Runnable bitince) {
        Menu m = new Menu(a, capa, resim, l, bitince);
        a.katEkle(m, () -> m.kapat(null));
        m.yay.kur(0);
        m.yay.git(1, null);
        return m;
    }
    /** uzun basılan satır ya da küçük resim öne çıkar */
    static Menu oge(Taban a, View v, float kose, S... l) {
        v.performHapticFeedback(HapticFeedbackConstants.LONG_PRESS);
        v.setPressed(false);
        v.jumpDrawablesToCurrentState();
        Bitmap b = Bitmap.createBitmap(Math.max(1, v.getWidth()), Math.max(1, v.getHeight()), Bitmap.Config.ARGB_8888), r = Bitmap.createBitmap(b.getWidth(), b.getHeight(), Bitmap.Config.ARGB_8888);
        Canvas c = new Canvas(b);
        if (v.getBackground() == null || !(v instanceof ImageView)) c.drawColor(Ui.kart);
        v.draw(c);
        Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
        p.setShader(new BitmapShader(b, Shader.TileMode.CLAMP, Shader.TileMode.CLAMP));
        new Canvas(r).drawRoundRect(0, 0, b.getWidth(), b.getHeight(), Ui.dpf(kose), Ui.dpf(kose), p);
        int[] k = new int[2];
        v.getLocationInWindow(k);
        List<S> s = new ArrayList<>();
        for (S x : l) if (x != null) s.add(x);
        return ac(a, new RectF(k[0], k[1], k[0] + v.getWidth(), k[1] + v.getHeight()), r, s, null);
    }
    /** düğmenin yanından açılan menü */
    static Menu ac(Taban a, View dugme, S... l) { RectF r = new RectF(); Ui.yer(dugme, r); int[] k = new int[2]; dugme.getLocationInWindow(k); r.offsetTo(k[0], k[1]); List<S> s = new ArrayList<>(); for (S x : l) if (x != null) s.add(x); return ac(a, r, null, s, null); }
    void kapat(Runnable is) {
        if (kapandi) return;
        kapandi = true;
        setClickable(false);
        kart.setEnabled(false);
        if (is != null) is.run();
        yay.git(0, () -> { a.katCikar(this); if (bulanik) Bulanik.yap(a.arkaKat(), 0); if (bitince != null) bitince.run(); });
    }
}
