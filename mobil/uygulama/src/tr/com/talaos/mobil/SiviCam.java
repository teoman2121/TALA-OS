package tr.com.talaos.mobil;

import android.content.Context;
import android.graphics.*;
import android.graphics.drawable.Drawable;
import android.os.Build;
import android.view.*;

/**
 * Sıvı cam: buzlu değildir, arkası net görünür; kenarları ışığı mercek gibi kırar ve parlar.
 * Bulanıklık, kırılma ve parlaklık Ayarlar > Sıvı Cam'dan değişir. Android 13'ten eskisinde kırılma çizilmez, gerisi aynıdır.
 */
final class SiviCam {
    static boolean acik;
    static float bul, kir = 0.6f, par = 0.6f;
    private SiviCam() {}
    static void oku() { acik = Ayar.acik("cam_sivi", false); bul = Ayar.yerel.getInt("cam_bul", 0) / 100f; kir = Ayar.yerel.getInt("cam_kir", 60) / 100f; par = Ayar.yerel.getInt("cam_par", 60) / 100f; }
    static void kaydet() { Ayar.yerel.edit().putBoolean("cam_sivi", acik).putInt("cam_bul", Math.round(bul * 100)).putInt("cam_kir", Math.round(kir * 100)).putInt("cam_par", Math.round(par * 100)).apply(); }
    static String anahtar() { return "|" + Ayar.acik("cam_sivi", false) + Ayar.yerel.getInt("cam_bul", 0) + "," + Ayar.yerel.getInt("cam_kir", 60) + "," + Ayar.yerel.getInt("cam_par", 60); }

    private static final String KOD =
        "uniform shader net; uniform shader buz; uniform float2 boy; uniform float r; uniform float kir; uniform float par; uniform float bul; uniform float dp; uniform float4 ton;\n" +
        "float uz(float2 c, float2 h) { float2 q = abs(c) - h + r; return length(max(q, float2(0.0))) + min(max(q.x, q.y), 0.0) - r; }\n" +
        "float3 al(float2 p) {\n" +
        "  float3 t = float3(net.eval(p).rgb);\n" +
        "  if (bul < 0.01) return t;\n" +
        "  for (int i = 0; i < 12; i++) { float a = float(i) * 2.39996; float u = bul * 9.0 * dp * sqrt((float(i) + 0.5) / 12.0); t += float3(net.eval(p + u * float2(cos(a), sin(a))).rgb); }\n" +
        "  return mix(t / 13.0, float3(buz.eval(p).rgb), smoothstep(0.35, 1.0, bul));\n" +
        "}\n" +
        "half4 main(float2 p) {\n" +
        "  float2 h = boy * 0.5; float2 c = p - h;\n" +
        "  float d = uz(c, h);\n" +
        "  float2 n = float2(uz(c + float2(1.0, 0.0), h) - uz(c - float2(1.0, 0.0), h), uz(c + float2(0.0, 1.0), h) - uz(c - float2(0.0, 1.0), h));\n" +
        "  float l = length(n); n = l > 0.0001 ? n / l : float2(0.0);\n" +
        "  float g = min(min(h.x, h.y), 13.0 * dp);\n" +
        "  float k = clamp(1.0 + d / g, 0.0, 1.0);\n" +
        "  float m = (1.0 - sqrt(max(0.0, 1.0 - k * k))) * kir;\n" +
        "  float2 s = p - n * m * min(46.0 * dp, 1.1 * min(h.x, h.y)); float2 f = n * m * 3.2 * dp;\n" +
        "  float3 o = al(s);\n" +
        "  if (kir > 0.01) { o.r = al(s - f).r; o.b = al(s + f).b; }\n" +
        "  o = mix(o, ton.rgb, ton.a);\n" +
        "  float i = dot(n, float2(-0.55, -0.83));\n" +
        "  float e = smoothstep(-2.0 * dp, -0.4 * dp, d);\n" +
        "  o *= 1.0 - 0.16 * par * smoothstep(-7.0 * dp, -2.0 * dp, d) * (1.0 - e);\n" + /* kenarın hemen içindeki ince gölge: açık zeminde de seçilir */
        "  o += float3(par * (e * (0.28 + 0.72 * i * i) + k * k * k * max(i, 0.0) * 0.16 + 0.015));\n" +
        "  return half4(half3(clamp(o, 0.0, 1.0)), 1.0);\n" +
        "}";

    /** bir yüzeyin camını çizer. net ve buz aynı görüntünün net ve bulanık hâlidir; gw x gh boyunda, (-ox, -oy)'de durur */
    static final class Cizer {
        private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG);
        private final Matrix m = new Matrix();
        private Bitmap sonNet, sonBuz;
        private BitmapShader net, buz;
        private RuntimeShader gl;
        private boolean olmaz = Build.VERSION.SDK_INT < 33;
        void ciz(Canvas c, Path y, float w, float h, float r, Bitmap n, Bitmap z, int gw, int gh, float ox, float oy, int ton, int alfa) {
            if (sonNet != n) { sonNet = n; net = new BitmapShader(n, Shader.TileMode.CLAMP, Shader.TileMode.CLAMP); if (Build.VERSION.SDK_INT >= 33) net.setFilterMode(BitmapShader.FILTER_MODE_LINEAR); }
            if (sonBuz != z) { sonBuz = z; buz = new BitmapShader(z, Shader.TileMode.CLAMP, Shader.TileMode.CLAMP); if (Build.VERSION.SDK_INT >= 33) buz.setFilterMode(BitmapShader.FILTER_MODE_LINEAR); }
            for (int i = 0; i < 2; i++) {
                Bitmap b = i == 0 ? n : z;
                m.setScale((float) gw / b.getWidth(), (float) gh / b.getHeight());
                m.postTranslate(-ox, -oy);
                (i == 0 ? net : buz).setLocalMatrix(m);
            }
            p.setAlpha(alfa);
            if (Build.VERSION.SDK_INT >= 33 && !olmaz && c.isHardwareAccelerated()) try {
                if (gl == null) gl = new RuntimeShader(KOD);
                gl.setInputShader("net", net);
                gl.setInputShader("buz", buz);
                gl.setFloatUniform("boy", w, h);
                gl.setFloatUniform("r", Math.min(r, Math.min(w, h) / 2));
                gl.setFloatUniform("kir", kir);
                gl.setFloatUniform("par", par);
                gl.setFloatUniform("bul", bul);
                gl.setFloatUniform("dp", Ui.dpf(1));
                gl.setFloatUniform("ton", Color.red(ton) / 255f, Color.green(ton) / 255f, Color.blue(ton) / 255f, Color.alpha(ton) / 255f);
                p.setShader(gl);
                c.drawPath(y, p);
                return;
            } catch (IllegalArgumentException e) { olmaz = true; }
            p.setShader(bul > 0.5f ? buz : net);
            c.drawPath(y, p);
            p.setShader(null);
            p.setColor(ton);
            p.setAlpha(Color.alpha(ton) * alfa / 255);
            c.drawPath(y, p);
            p.setColor(-1);
            kenar(c, y, w, h, alfa);
        }
    }

    private static final Cizer IKON = new Cizer();
    /** ikonun camı; c'nin başlangıcı ikonun sol üstüdür, (ox, oy) ekrandaki yeri */
    static boolean ikon(Canvas c, Path y, float boy, float ox, float oy) {
        Kay q = Kay.duvar();
        if (q == null || !c.isHardwareAccelerated()) return false;
        IKON.ciz(c, y, boy, boy, boy * Kose.IKON, q.net, q.buz, q.w, q.h, ox, oy, 0x1AFFFFFF, 255);
        return true;
    }
    private static final Paint K = new Paint(Paint.ANTI_ALIAS_FLAG);
    private static float kw, kh, kp = -1;
    /** sol üstten gelen ışığın camın kenarındaki izi */
    static void kenar(Canvas c, Path y, float w, float h, int alfa) {
        if (kw != w || kh != h || kp != par) {
            kw = w; kh = h; kp = par;
            int a = Math.round(par * 235), b = Math.round(par * 60);
            K.setStyle(Paint.Style.STROKE);
            K.setStrokeWidth(Ui.dpf(2.4f)); /* dışarıda kalan yarısı kırpılır */
            K.setShader(new LinearGradient(0, 0, w, h, new int[]{a << 24 | 0xFFFFFF, b << 24 | 0xFFFFFF, b << 24 | 0xFFFFFF, a * 3 / 4 << 24 | 0xFFFFFF}, new float[]{0, 0.35f, 0.65f, 1}, Shader.TileMode.CLAMP));
        }
        K.setAlpha(alfa);
        c.save();
        c.clipPath(y);
        c.drawPath(y, K);
        c.restore();
    }

    /** camın arkasındaki görüntü */
    static final class Kay {
        final Bitmap net, buz;
        final int w, h;
        Kay(Bitmap net, Bitmap buz, int w, int h) { this.net = net; this.buz = buz; this.w = w; this.h = h; }
        private static Kay son;
        static Kay duvar() { if (Duvar.resim == null || Duvar.cam == null) return null; if (son == null || son.net != Duvar.resim || son.buz != Duvar.cam) son = new Kay(Duvar.resim, Duvar.cam, Duvar.w, Duvar.h); return son; }
    }

    private static final String SAAT =
        "uniform shader net; uniform shader buz; uniform shader keskin; uniform shader tepe; uniform float kir; uniform float par; uniform float bul; uniform float dp;\n" +
        "half4 main(float2 p) {\n" +
        "  float a = float(keskin.eval(p).a); float h = float(tepe.eval(p).a);\n" +
        "  float2 g = float2(float(tepe.eval(p + float2(dp, 0.0)).a) - float(tepe.eval(p - float2(dp, 0.0)).a), float(tepe.eval(p + float2(0.0, dp)).a) - float(tepe.eval(p - float2(0.0, dp)).a));\n" +
        "  float l = length(g); float2 n = l > 0.0005 ? -g / l : float2(0.0);\n" +
        "  float k = 1.0 - smoothstep(0.5, 0.97, h);\n" +
        "  float2 s = p - n * k * k * kir * 30.0 * dp; float2 f = n * k * kir * 2.4 * dp;\n" +
        "  float3 o = float3(float(net.eval(s - f).r), float(net.eval(s).g), float(net.eval(s + f).b));\n" +
        "  o = mix(o, float3(buz.eval(p).rgb), bul);\n" +
        "  o = mix(o, float3(1.0), 0.3);\n" +
        "  float i = dot(n, float2(-0.55, -0.83));\n" +
        "  o += float3((0.25 + par) * smoothstep(0.55, 1.0, k) * (0.22 + 0.78 * i * i));\n" +
        "  o = clamp(o, 0.0, 1.0);\n" +
        "  float b = a + (1.0 - a) * h * 0.22;\n" + /* çevresinde hafif gölge */
        "  return half4(half3(o * a), b);\n" +
        "}";
    /** sıvı camdan saat: rakamların içinden duvar kâğıdı net görünür, kenarları kırılır ve parlar */
    static final class CamSaat extends View {
        private final View taban;
        private final Paint yz = new Paint(Paint.ANTI_ALIAS_FLAG), p = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG);
        private final RectF a = new RectF(), b = new RectF();
        private final Matrix m = new Matrix();
        private String s = "";
        private BitmapShader keskin, tepe, net, buz;
        private Bitmap sonNet;
        private RuntimeShader gl;
        private boolean olmaz = Build.VERSION.SDK_INT < 33;
        Kay k;
        CamSaat(Context c, View taban, float sp) {
            super(c);
            this.taban = taban;
            yz.setTypeface(Ui.S);
            yz.setTextSize(Ui.dpf(sp));
            yz.setTextAlign(Paint.Align.CENTER);
            yz.setLetterSpacing(-0.02f);
            yz.setColor(-1);
        }
        void yaz(String t) { if (t.equals(s)) return; s = t; setContentDescription(t); keskin = null; invalidate(); }
        @Override protected void onMeasure(int w, int h) { Paint.FontMetrics f = yz.getFontMetrics(); setMeasuredDimension(MeasureSpec.getSize(w), (int) Math.ceil(f.bottom - f.top)); }
        @Override protected void onSizeChanged(int w, int h, int ow, int oh) { keskin = null; }
        private void maske() {
            int w = getWidth(), h = getHeight();
            float y = -yz.getFontMetrics().top;
            Bitmap x = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888), t = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888);
            new Canvas(x).drawText(s, w / 2f, y, yz);
            yz.setMaskFilter(new BlurMaskFilter(yz.getTextSize() * 0.045f, BlurMaskFilter.Blur.NORMAL));
            new Canvas(t).drawText(s, w / 2f, y, yz);
            yz.setMaskFilter(null);
            keskin = new BitmapShader(x, Shader.TileMode.CLAMP, Shader.TileMode.CLAMP);
            tepe = new BitmapShader(t, Shader.TileMode.CLAMP, Shader.TileMode.CLAMP);
        }
        @Override protected void onDraw(Canvas c) {
            Kay q = k != null ? k : Kay.duvar();
            if (q == null || s.isEmpty() || getWidth() < 1) return;
            if (Build.VERSION.SDK_INT >= 33 && !olmaz && c.isHardwareAccelerated()) try {
                if (keskin == null) maske();
                if (sonNet != q.net) {
                    sonNet = q.net;
                    net = new BitmapShader(q.net, Shader.TileMode.CLAMP, Shader.TileMode.CLAMP);
                    buz = new BitmapShader(q.buz, Shader.TileMode.CLAMP, Shader.TileMode.CLAMP);
                    net.setFilterMode(BitmapShader.FILTER_MODE_LINEAR);
                    buz.setFilterMode(BitmapShader.FILTER_MODE_LINEAR);
                }
                Ui.yer(this, a);
                Ui.yer(taban, b);
                for (int i = 0; i < 2; i++) {
                    Bitmap x = i == 0 ? q.net : q.buz;
                    m.setScale((float) q.w / x.getWidth(), (float) q.h / x.getHeight());
                    m.postTranslate(b.left - a.left, b.top - a.top);
                    (i == 0 ? net : buz).setLocalMatrix(m);
                }
                if (gl == null) gl = new RuntimeShader(SAAT);
                gl.setInputShader("net", net);
                gl.setInputShader("buz", buz);
                gl.setInputShader("keskin", keskin);
                gl.setInputShader("tepe", tepe);
                gl.setFloatUniform("kir", kir);
                gl.setFloatUniform("par", par);
                gl.setFloatUniform("bul", bul);
                gl.setFloatUniform("dp", Ui.dpf(1));
                p.setShader(gl);
                c.drawRect(0, 0, getWidth(), getHeight(), p);
                return;
            } catch (IllegalArgumentException e) { olmaz = true; }
            float y = -yz.getFontMetrics().top;
            yz.setColor(0x66FFFFFF);
            c.drawText(s, getWidth() / 2f, y, yz);
            yz.setStyle(Paint.Style.STROKE);
            yz.setStrokeWidth(Ui.dpf(1.2f));
            yz.setColor(Math.round(120 + par * 135) << 24 | 0xFFFFFF);
            c.drawText(s, getWidth() / 2f, y, yz);
            yz.setStyle(Paint.Style.FILL);
            yz.setColor(-1);
        }
    }
    /** Ayarlar > Kilitli Ekran'daki küçük telefon: gerçek saat ve düğmelerle */
    static View kilitOrnek(Context c, String saat, String tarih) {
        android.widget.FrameLayout f = new android.widget.FrameLayout(c);
        int w = Ui.dp(210), h = Ui.dp(330);
        f.setBackground(Ui.kutu(0xFF2A4BA0, 34));
        f.setClipToOutline(true);
        android.widget.ImageView d = new android.widget.ImageView(c);
        d.setScaleType(android.widget.ImageView.ScaleType.FIT_XY);
        f.addView(d, new android.widget.FrameLayout.LayoutParams(-1, -1));
        boolean cs = Ayar.acik("kilit_cam_saat", false), cd = Ayar.acik("kilit_cam", false);
        f.addView(Ui.ortala(Ui.yazi(c, tarih, 12, Ui.S, 0xF2FFFFFF)), Ui.fp(-1, -2, Gravity.TOP, 0, 26, 0, 0));
        CamSaat s = new CamSaat(c, d, 62);
        View z = s;
        if (!cs) { z = Ui.ortala(Ui.yazi(c, saat, 62, Ui.S, 0xF7FFFFFF)); } else s.yaz(saat);
        f.addView(z, Ui.fp(-1, -2, Gravity.TOP, 0, 38, 0, 0));
        View n = new View(c), e = Ui.simge(c, "fener", 19, -1), k = Ui.simge(c, "camera", 19, -1);
        View[] v = {n, e, k};
        float[] r = {16, 19, 19};
        Yuz[] y = new Yuz[3];
        for (int i = 0; i < 3; i++) { if (cd) v[i].setBackground(y[i] = new Yuz(v[i], d, r[i])); else v[i].setBackground(Ui.kutu(i == 0 ? Ui.koyu ? 0xB82A2A2D : 0xC7F4F4F7 : 0x59101014, r[i])); }
        f.addView(n, Ui.fp(-1, 44, Gravity.BOTTOM, 12, 0, 12, 74));
        f.addView(e, Ui.fp(38, 38, Gravity.BOTTOM | Gravity.START, 24, 0, 0, 20));
        f.addView(k, Ui.fp(38, 38, Gravity.BOTTOM | Gravity.END, 0, 0, 24, 20));
        new Thread(() -> {
            Bitmap g = Duvar.resim;
            if (g == null) return;
            Bitmap x = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888);
            int b = Math.min(g.getHeight(), g.getWidth() * h / w);
            new Canvas(x).drawBitmap(g, new Rect(0, (g.getHeight() - b) / 2, g.getWidth(), (g.getHeight() + b) / 2), new Rect(0, 0, w, h), new Paint(Paint.FILTER_BITMAP_FLAG));
            Kay q = new Kay(x, Duvar.bulanik(x), w, h);
            f.post(() -> { d.setImageBitmap(x); s.k = q; s.invalidate(); for (int i = 0; i < 3; i++) if (y[i] != null) { y[i].k = q; v[i].invalidate(); } });
        }).start();
        return f;
    }

    /** arkasında duvar kâğıdı duran yüzey; taban: duvar kâğıdını çizen görünüm */
    static final class Yuz extends Drawable {
        private final View v, taban;
        private final float r;
        Kay k;
        private final Path y = new Path();
        private final Cizer z = new Cizer();
        private final RectF a = new RectF(), b = new RectF();
        private int alfa = 255;
        Yuz(View v, View taban, float rdp) { this.v = v; this.taban = taban; r = Ui.dpf(rdp); }
        @Override protected void onBoundsChange(Rect q) { Kose.yol(y, 0, 0, q.width(), q.height(), r); }
        @Override public void draw(Canvas c) {
            Kay q = k != null ? k : Kay.duvar();
            if (q == null) return;
            Ui.yer(v, a);
            Ui.yer(taban, b);
            z.ciz(c, y, getBounds().width(), getBounds().height(), r, q.net, q.buz, q.w, q.h, a.left - b.left, a.top - b.top, 0x14000000, alfa);
        }
        @Override public void setAlpha(int q) { alfa = q; invalidateSelf(); }
        @Override public void setColorFilter(ColorFilter f) { }
        @Override public int getOpacity() { return PixelFormat.TRANSLUCENT; }
    }
    /** arkasındakini kendi göremeyen yüzey (Denetim Merkezi, Uygulama Arşivi): saydam dolgu ve parlak kenar */
    static final class Ince extends Drawable {
        private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Path y = new Path();
        private final float r;
        private int alfa = 255;
        Ince(float rdp) { r = Ui.dpf(rdp); }
        @Override protected void onBoundsChange(Rect q) { Kose.yol(y, q.left, q.top, q.right, q.bottom, r); }
        @Override public void draw(Canvas c) { dolgu(c, y, getBounds().width(), getBounds().height(), p, alfa); }
        @Override public void setAlpha(int q) { alfa = q; invalidateSelf(); }
        @Override public void setColorFilter(ColorFilter f) { }
        @Override public int getOpacity() { return PixelFormat.TRANSLUCENT; }
        @Override public void getOutline(Outline o) { Rect b = getBounds(); o.setRoundRect(b, Math.min(r, Math.min(b.width(), b.height()) / 2f)); }
    }
    static void dolgu(Canvas c, Path y, float w, float h, Paint p, int alfa) { p.setColor(0x1CFFFFFF); p.setAlpha(0x1C * alfa / 255); c.drawPath(y, p); kenar(c, y, w, h, alfa); p.setColor(-1); }
    /** cam açıksa onu, kapalıysa önceki zemini verir */
    static Drawable zemin(Drawable eski, float rdp) { return acik ? new Ince(rdp) : eski; }
    static void tazele(View v) {
        if (v.getBackground() instanceof Yuz || v instanceof CamSaat) v.invalidate();
        if (v instanceof ViewGroup) for (int i = 0; i < ((ViewGroup) v).getChildCount(); i++) tazele(((ViewGroup) v).getChildAt(i));
    }

    /** Ayarlar'daki önizleme: cam parmakla gezdirilir, altındakini nasıl gösterdiği görülür */
    static final class Ornek extends View {
        private final Cizer z = new Cizer();
        private final Path y = new Path();
        private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG);
        private Bitmap net, buz;
        private float x = -1, yy, ix, iy;
        Ornek(Context c) { super(c); setContentDescription(Dil.c("Önizleme")); }
        @Override protected void onMeasure(int w, int h) { setMeasuredDimension(MeasureSpec.getSize(w), Ui.dp(230)); }
        @Override protected void onSizeChanged(int w, int h, int ow, int oh) {
            x = -1;
            if (w < 1 || h < 1) return;
            Context c = getContext().getApplicationContext();
            boolean koyu = Ui.koyu;
            new Thread(() -> {
                Bitmap d = Duvar.resim, n = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888);
                Canvas k = new Canvas(n);
                Paint q = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG);
                if (d != null) { int b = Math.min(d.getHeight(), d.getWidth() * h / w), t = (d.getHeight() - b) / 2; k.drawBitmap(d, new Rect(0, t, d.getWidth(), t + b), new Rect(0, 0, w, h), q); } else k.drawColor(0xFF2A4BA0);
                String[] ad = {"takvim", "fotograflar", "haritalar", "notlar", "posta", "hava", "muzik", "animsatici"};
                float b = Ui.dpf(54), ara = (w - 4 * b) / 5;
                for (int i = 0; i < 8; i++) { Bitmap s = Ikonlar.ornek(c, ad[i], koyu ? 1 : 0); if (s == null) continue; float l = ara + i % 4 * (b + ara), t = h * (i < 4 ? 0.1f : 0.58f); k.drawBitmap(s, null, new RectF(l, t, l + b, t + b), q); }
                Bitmap z = Duvar.bulanik(n);
                post(() -> { net = n; buz = z; invalidate(); });
            }).start();
        }
        private float gen() { return Math.min(getWidth() * 0.62f, Ui.dpf(230)); }
        private float yuk() { return Ui.dpf(84); }
        @Override protected void onDraw(Canvas c) {
            if (net == null) return;
            float g = gen(), h = yuk(), r = Ui.dpf(36);
            if (x < 0) { x = (getWidth() - g) / 2; yy = (getHeight() - h) / 2; }
            c.drawBitmap(net, 0, 0, p);
            c.save();
            c.translate(x, yy);
            Kose.yol(y, 0, 0, g, h, r);
            p.setShadowLayer(Ui.dpf(14), 0, Ui.dpf(7), 0x38000000); /* cam zeminin üstünde durur: yumuşak gölge */
            p.setColor(0xFF808080);
            c.drawPath(y, p);
            p.clearShadowLayer();
            p.setColor(-1);
            if (acik) z.ciz(c, y, g, h, r, net, buz, getWidth(), getHeight(), x, yy, 0x0AFFFFFF, 255);
            else {
                BitmapShader s = new BitmapShader(buz, Shader.TileMode.CLAMP, Shader.TileMode.CLAMP);
                Matrix m = new Matrix();
                m.setScale((float) getWidth() / buz.getWidth(), (float) getHeight() / buz.getHeight());
                m.postTranslate(-x, -yy);
                s.setLocalMatrix(m);
                p.setShader(s);
                c.drawPath(y, p);
                p.setShader(null);
                p.setColor(Ui.koyu ? 0x4D1C1C1E : 0x59FFFFFF);
                c.drawPath(y, p);
                p.setColor(-1);
            }
            c.restore();
        }
        @Override public boolean onTouchEvent(MotionEvent e) {
            if (e.getActionMasked() == MotionEvent.ACTION_DOWN) { ix = e.getX() - x; iy = e.getY() - yy; getParent().requestDisallowInterceptTouchEvent(true); return true; }
            x = Ui.sinir(e.getX() - ix, 0, Math.max(0, getWidth() - gen()));
            yy = Ui.sinir(e.getY() - iy, 0, Math.max(0, getHeight() - yuk()));
            invalidate();
            return true;
        }
    }
}
