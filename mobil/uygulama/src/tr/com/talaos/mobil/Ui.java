package tr.com.talaos.mobil;

import android.animation.ObjectAnimator;
import android.animation.StateListAnimator;
import android.content.Context;
import android.graphics.*;
import android.graphics.drawable.*;
import android.text.InputType;
import android.text.TextUtils;
import android.util.TypedValue;
import android.view.*;
import android.view.accessibility.AccessibilityNodeInfo;
import android.view.animation.Interpolator;
import android.view.animation.PathInterpolator;
import android.view.inputmethod.*;
import android.widget.*;

/** iOS 18 renkleri, yazı boyları ve bileşenleri */
final class Ui {
    static Typeface L, R, M, S, B, X, MONO;
    static boolean koyu;
    static float yogunluk = 3;
    /* anlamsal renkler */
    static int bg, sayfa, kart, kart2, yazi, yazi2, yazi3, ayrac, alan, basili, vurgu;
    /* sistem renkleri */
    static int mavi, yesil, indigo, turuncu, pembe, mor, kirmizi, camgobegi, turkuaz, nane, kahve, sari, gri, gri2, gri3, gri4, gri5, gri6;
    /** iOS'un varsayılan hareket eğrisi */
    static final Interpolator EGRI = new PathInterpolator(0.2f, 0, 0, 1), ICDIS = new PathInterpolator(0.42f, 0, 0.58f, 1);
    private Ui() {}

    static void hazirla(Context c) {
        yogunluk = c.getResources().getDisplayMetrics().density;
        if (android.os.Build.VERSION.SDK_INT >= 28) {
            Typeface t = Typeface.create("sans-serif", Typeface.NORMAL);
            L = Typeface.create(t, 300, false); R = Typeface.create(t, 400, false); M = Typeface.create(t, 500, false);
            S = Typeface.create(t, 600, false); B = Typeface.create(t, 700, false); X = Typeface.create(t, 800, false);
        } else {
            L = Typeface.create("sans-serif-light", Typeface.NORMAL); R = Typeface.create("sans-serif", Typeface.NORMAL); M = Typeface.create("sans-serif-medium", Typeface.NORMAL);
            S = M; B = Typeface.create("sans-serif", Typeface.BOLD); X = B;
        }
        Typeface m = new Typeface.Builder(c.getAssets(), "yazi/mono.ttc").setTtcIndex(1).build();
        MONO = m == null ? Typeface.MONOSPACE : m;
    }
    static void tema() { tema(Ayar.koyu()); }
    /** her zaman koyu duran uygulamaların (Saat ...) sayfaları: bileşenler koyu renklerle kurulur */
    static void koyuKur(Runnable r) { boolean k = koyu; int v = vurgu; tema(true); vurgu = v; try { r.run(); } finally { tema(k); vurgu = v; } }
    private static void tema(boolean kk) {
        koyu = kk;
        boolean k = koyu, kont = Ayar.sayi("contrast", 0) == 1;
        bg = k ? 0xFF000000 : 0xFFFFFFFF;
        sayfa = k ? 0xFF000000 : 0xFFF2F2F7;
        kart = k ? 0xFF1C1C1E : 0xFFFFFFFF;
        kart2 = k ? 0xFF2C2C2E : 0xFFF2F2F7;
        yazi = k ? 0xFFFFFFFF : 0xFF000000;
        yazi2 = k ? (kont ? 0xCCEBEBF5 : 0x99EBEBF5) : (kont ? 0xCC3C3C43 : 0x993C3C43);
        yazi3 = k ? (kont ? 0x99EBEBF5 : 0x4DEBEBF5) : (kont ? 0x993C3C43 : 0x4D3C3C43);
        ayrac = k ? (kont ? 0xFF8E8E93 : 0xA6545458) : (kont ? 0xFF8E8E93 : 0x4A3C3C43);
        alan = k ? 0x3D767680 : 0x1F767680;
        basili = k ? 0xFF3A3A3C : 0xFFD1D1D6;
        mavi = k ? 0xFF0A84FF : 0xFF007AFF; yesil = k ? 0xFF30D158 : 0xFF34C759; indigo = k ? 0xFF5E5CE6 : 0xFF5856D6; turuncu = k ? 0xFFFF9F0A : 0xFFFF9500;
        pembe = k ? 0xFFFF375F : 0xFFFF2D55; mor = k ? 0xFFBF5AF2 : 0xFFAF52DE; kirmizi = k ? 0xFFFF453A : 0xFFFF3B30; camgobegi = k ? 0xFF64D2FF : 0xFF32ADE6;
        turkuaz = k ? 0xFF40C8E0 : 0xFF30B0C7; nane = k ? 0xFF63E6E2 : 0xFF00C7BE; kahve = k ? 0xFFAC8E68 : 0xFFA2845E; sari = k ? 0xFFFFD60A : 0xFFFFCC00;
        gri = 0xFF8E8E93; gri2 = k ? 0xFF636366 : 0xFFAEAEB2; gri3 = k ? 0xFF48484A : 0xFFC7C7CC; gri4 = k ? 0xFF3A3A3C : 0xFFD1D1D6; gri5 = k ? 0xFF2C2C2E : 0xFFE5E5EA; gri6 = k ? 0xFF1C1C1E : 0xFFF2F2F7;
        vurgu = mavi;
    }
    static boolean hareketAz() { return Ayar.sayi("motion", 0) == 1; }
    static long sure(int ms) { return hareketAz() ? 1 : ms; }
    static int dp(float v) { return Math.round(v * yogunluk); }
    static float dpf(float v) { return v * yogunluk; }
    static float sinir(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
    static float ara(float a, float b, float t) { return a + (b - a) * t; }
    static int karis(int a, int b, float t) {
        t = sinir(t, 0, 1);
        return Color.argb((int) ara(Color.alpha(a), Color.alpha(b), t), (int) ara(Color.red(a), Color.red(b), t), (int) ara(Color.green(a), Color.green(b), t), (int) ara(Color.blue(a), Color.blue(b), t));
    }
    static int saydam(int c, int a) { return c & 0xFFFFFF | a << 24; }
    /** görünümün ekrandaki yeri; üst katların o anki küçülmesi sayılmaz (geçiş bitince duracağı yer) */
    static void yer(View v, RectF r) {
        float x = 0, y = 0;
        for (View p = v;;) {
            x += p.getLeft() + p.getTranslationX();
            y += p.getTop() + p.getTranslationY();
            ViewParent q = p.getParent();
            if (!(q instanceof View)) break;
            p = (View) q;
            x -= p.getScrollX();
            y -= p.getScrollY();
        }
        r.set(x, y, x + v.getWidth(), y + v.getHeight());
    }

    /* ---- yüzeyler ---- */
    static GradientDrawable kutu(int renk, float r) { GradientDrawable g = new GradientDrawable(); g.setColor(renk); g.setCornerRadius(dpf(r)); return g; }
    /** liste satırı: basınca grileşir, bırakınca söner */
    static Drawable satirZemin(int renk) {
        StateListDrawable d = new StateListDrawable();
        d.addState(new int[]{android.R.attr.state_pressed}, new ColorDrawable(basili));
        d.addState(new int[]{}, new ColorDrawable(renk));
        d.setExitFadeDuration(260);
        return d;
    }
    /** düğme: basınca solar */
    static <T extends View> T solan(T v) { return solan(v, 0.35f); }
    static <T extends View> T solan(T v, float en) {
        StateListAnimator a = new StateListAnimator();
        a.addState(new int[]{android.R.attr.state_pressed}, ObjectAnimator.ofFloat(v, "alpha", en).setDuration(30));
        a.addState(new int[]{}, ObjectAnimator.ofFloat(v, "alpha", 1).setDuration(260));
        v.setStateListAnimator(a);
        return v;
    }

    /* ---- yerleşim ---- */
    static LinearLayout dikey(Context c) { LinearLayout l = new LinearLayout(c); l.setOrientation(LinearLayout.VERTICAL); return l; }
    static LinearLayout yatay(Context c) { LinearLayout l = new LinearLayout(c); l.setGravity(Gravity.CENTER_VERTICAL); return l; }
    static LinearLayout.LayoutParams lp(float w, float h) { return new LinearLayout.LayoutParams(w > 0 ? dp(w) : (int) w, h > 0 ? dp(h) : (int) h); }
    static LinearLayout.LayoutParams lp(float w, float h, float pay) { LinearLayout.LayoutParams p = lp(w, h); p.weight = pay; return p; }
    static LinearLayout.LayoutParams lp(float w, float h, float l, float t, float r, float b) { LinearLayout.LayoutParams p = lp(w, h); p.setMarginStart(dp(l)); p.topMargin = dp(t); p.setMarginEnd(dp(r)); p.bottomMargin = dp(b); return p; }
    static FrameLayout.LayoutParams fp(float w, float h, int g) { return new FrameLayout.LayoutParams(w > 0 ? dp(w) : (int) w, h > 0 ? dp(h) : (int) h, g); }
    static FrameLayout.LayoutParams fp(float w, float h, int g, float l, float t, float r, float b) { FrameLayout.LayoutParams p = fp(w, h, g); p.setMarginStart(dp(l)); p.topMargin = dp(t); p.setMarginEnd(dp(r)); p.bottomMargin = dp(b); return p; }
    static <T extends View> T ic(T v, float l, float t, float r, float b) { v.setPaddingRelative(dp(l), dp(t), dp(r), dp(b)); return v; }
    static View cizgi(Context c) { View v = new View(c); v.setBackgroundColor(ayrac); return v; }
    static LinearLayout.LayoutParams cizgiLp(float sol) { LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(-1, Math.max(1, dp(0.34f))); p.setMarginStart(dp(sol)); return p; }

    /* ---- yazı, simge, düğme ---- */
    static TextView yazi(Context c, CharSequence s, float boy, Typeface t, int renk) {
        TextView v = new TextView(c);
        v.setText(s);
        v.setTextSize(TypedValue.COMPLEX_UNIT_SP, boy);
        v.setTypeface(t);
        v.setTextColor(renk);
        v.setIncludeFontPadding(false);
        v.setTextAlignment(View.TEXT_ALIGNMENT_VIEW_START);
        if (boy <= 17.5f) v.setLetterSpacing(-0.008f);
        return v;
    }
    static <T extends TextView> T ortala(T t) { t.setGravity(Gravity.CENTER); t.setTextAlignment(View.TEXT_ALIGNMENT_GRAVITY); return t; }
    static <T extends TextView> T tek(T t) { t.setMaxLines(1); t.setEllipsize(TextUtils.TruncateAt.END); return t; }
    static ImageView simge(Context c, String ad, float boy, int renk) {
        ImageView v = new ImageView(c);
        v.setImageDrawable(new Simge(ad, boy, renk));
        v.setScaleType(ImageView.ScaleType.CENTER);
        return v;
    }
    static final class DugmeErisim extends View.AccessibilityDelegate {
        @Override public void onInitializeAccessibilityNodeInfo(View h, AccessibilityNodeInfo i) { super.onInitializeAccessibilityNodeInfo(h, i); i.setClassName("android.widget.Button"); }
    }
    static ImageView simgeDugme(Context c, String ad, int renk, String aciklama, Runnable r) {
        ImageView v = simge(c, ad, 23, renk);
        v.setContentDescription(Dil.c(aciklama));
        v.setMinimumWidth(dp(44));
        v.setMinimumHeight(dp(44));
        v.setAccessibilityDelegate(new DugmeErisim());
        v.setOnClickListener(x -> r.run());
        return solan(v);
    }
    /** dolgulu (birincil) ya da gri büyük düğme */
    static TextView dugme(Context c, String s, boolean birincil, Runnable r) {
        TextView v = ortala(yazi(c, Dil.c(s), 17, S, birincil ? -1 : vurgu));
        ic(v, 20, 0, 20, 0);
        v.setMinHeight(dp(50));
        v.setBackground(kutu(birincil ? vurgu : alan, 12));
        v.setAccessibilityDelegate(new DugmeErisim());
        v.setOnClickListener(x -> r.run());
        return solan(v, 0.6f);
    }
    /** çubuktaki yazı düğmesi */
    static TextView yaziDugme(Context c, String s, boolean kalin, Runnable r) {
        TextView v = ortala(yazi(c, Dil.c(s), 17, kalin ? S : R, vurgu));
        ic(v, 8, 0, 8, 0);
        v.setMinHeight(dp(44));
        v.setMaxLines(1);
        v.setAccessibilityDelegate(new DugmeErisim());
        v.setOnClickListener(x -> r.run());
        return solan(v);
    }

    /* ---- gruplu listeler ---- */
    static LinearLayout kart(Context c) { LinearLayout l = dikey(c); l.setBackground(kutu(kart, 10)); l.setClipToOutline(true); return l; }
    static TextView bolum(Context c, String s) { TextView t = yazi(c, Dil.c(s).toUpperCase(Dil.yerel()), 13, R, yazi2); return ic(t, 16, 16, 16, 7); }
    static TextView not(Context c, String s) { TextView t = yazi(c, Dil.c(s), 13, R, yazi2); t.setLineSpacing(0, 1.06f); return ic(t, 16, 7, 16, 6); }
    /** simge: 29'luk renkli kare; alt: küçük açıklama; sag: değer, anahtar ...; tıklanıyorsa sağda ok */
    static LinearLayout satir(Context c, String simge, int renk, CharSequence ad, CharSequence alt, View sag, Runnable r) {
        LinearLayout l = yatay(c);
        ic(l, 16, 7, 16, 7);
        l.setMinimumHeight(dp(alt != null && alt.length() > 0 ? 58 : 44));
        if (simge != null) { ImageView i = simge(c, simge, 19, -1); i.setBackground(kutu(renk, 6.5f)); l.addView(i, lp(29, 29, 0, 0, 15, 0)); }
        LinearLayout o = dikey(c);
        o.addView(yazi(c, ad, 17, R, yazi));
        if (alt != null && alt.length() > 0) o.addView(yazi(c, alt, 13, R, yazi2), lp(-2, -2, 0, 3, 0, 0));
        l.addView(o, lp(0, -2, 1));
        if (sag != null) l.addView(sag, sag.getClass() == View.class ? lp(1, 1) : lp(-2, -2, 10, 0, 0, 0)); /* boş View: ok çizilmesin diye */
        if (r != null) {
            if (sag == null || sag instanceof TextView) l.addView(ok(c), lp(9, 15, sag == null ? 10 : 8, 0, 0, 0));
            l.setBackground(satirZemin(0));
            l.setOnClickListener(x -> r.run());
        }
        return l;
    }
    /** listelerin sağındaki ince ok */
    static View ok(Context c) {
        return new View(c) {
            private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
            { p.setStyle(Paint.Style.STROKE); p.setStrokeWidth(dpf(2.1f)); p.setStrokeCap(Paint.Cap.ROUND); p.setStrokeJoin(Paint.Join.ROUND); p.setColor(yazi3); }
            @Override protected void onMeasure(int w, int h) { setMeasuredDimension(dp(9), dp(15)); }
            @Override protected void onDraw(Canvas k) {
                float h = getHeight(), b = dpf(5.2f), x = Dil.sagdan() ? dpf(7) : dpf(1.5f), d = Dil.sagdan() ? -b : b;
                Path y = new Path();
                y.moveTo(x, h / 2 - b); y.lineTo(x + d, h / 2); y.lineTo(x, h / 2 + b);
                k.drawPath(y, p);
            }
        };
    }
    static TextView deger(Context c, CharSequence s) { TextView t = yazi(c, s, 17, R, yazi2); t.setMaxWidth(dp(210)); t.setMaxLines(2); t.setGravity(Gravity.END); t.setTextAlignment(View.TEXT_ALIGNMENT_GRAVITY); return t; }
    /** mavi ya da kırmızı yazılı eylem satırı */
    static View eylem(Context c, String s, int renk, Runnable r) { TextView t = yazi(c, Dil.c(s), 17, R, renk); ic(t, 16, 0, 16, 0); t.setGravity(Gravity.CENTER_VERTICAL); t.setMinHeight(dp(44)); t.setBackground(satirZemin(0)); t.setOnClickListener(x -> r.run()); return t; }
    static LinearLayout grup(Context c, View... s) {
        LinearLayout k = kart(c);
        for (View v : s) {
            if (v == null) continue;
            if (k.getChildCount() > 0) {
                float sol = 16;
                if (v instanceof LinearLayout && ((LinearLayout) v).getChildAt(0) instanceof ImageView) { LinearLayout.LayoutParams m = (LinearLayout.LayoutParams) ((LinearLayout) v).getChildAt(0).getLayoutParams(); sol = 16 + (m.width + m.getMarginEnd()) / yogunluk; }
                k.addView(cizgi(c), cizgiLp(sol));
            }
            k.addView(v, lp(-1, -2));
        }
        return k;
    }

    interface Secim { void oldu(boolean v); }
    interface Yazili { void oldu(String s); }
    interface Sira { void oldu(int i); }
    static LinearLayout anahtarli(Context c, String simge, int renk, String ad, String alt, boolean acik, Secim s) {
        Anahtar a = new Anahtar(c, acik, s);
        a.setContentDescription(Dil.c(ad));
        return satir(c, simge, renk, Dil.c(ad), alt == null ? null : Dil.c(alt), a, null);
    }
    /** iOS aç/kapat düğmesi: basınca topuz uzar, yayla kayar */
    static final class Anahtar extends CompoundButton {
        private float t, uzun;
        private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Yay y, u;
        private float ix;
        private boolean kaydi;
        private final int kapali = koyu ? 0xFF39393D : 0xFFE9E9EA, acikRenk = yesil;
        Anahtar(Context c, boolean acik, Secim s) {
            super(c);
            setChecked(acik);
            t = acik ? 1 : 0;
            y = new Yay(0.3f, 0.9f, t, v -> { t = v; invalidate(); });
            u = new Yay(0.25f, 0.9f, 0, v -> { uzun = v; invalidate(); });
            setOnCheckedChangeListener((b, v) -> { performHapticFeedback(HapticFeedbackConstants.CLOCK_TICK); y.git(v ? 1 : 0, null); s.oldu(v); });
        }
        @Override protected void onMeasure(int w, int h) { setMeasuredDimension(dp(51), dp(31)); }
        @Override public CharSequence getAccessibilityClassName() { return "android.widget.Switch"; }
        @Override public boolean onTouchEvent(MotionEvent e) {
            switch (e.getActionMasked()) {
                case MotionEvent.ACTION_DOWN: ix = e.getX(); kaydi = false; u.git(1, null); getParent().requestDisallowInterceptTouchEvent(true); return true;
                case MotionEvent.ACTION_MOVE: if (Math.abs(e.getX() - ix) > dp(12)) { boolean v = e.getX() > ix; ix = e.getX(); kaydi = true; if (v != isChecked()) setChecked(v); } return true;
                case MotionEvent.ACTION_UP: u.git(0, null); if (!kaydi) toggle(); return true;
                case MotionEvent.ACTION_CANCEL: u.git(0, null); return true;
                default: return true;
            }
        }
        @Override public boolean performClick() { toggle(); return true; }
        @Override protected void onDraw(Canvas c) {
            float h = getHeight(), w = getWidth(), r = h / 2, d = dpf(2), e = dpf(6) * uzun;
            p.clearShadowLayer();
            p.setColor(karis(kapali, acikRenk, t));
            c.drawRoundRect(0, 0, w, h, r, r, p);
            float gen = h - 2 * d + e, x = d + t * (w - 2 * d - gen);
            p.setColor(-1);
            p.setShadowLayer(dpf(3), 0, dpf(2), 0x33000000);
            c.drawRoundRect(x, d, x + gen, h - d, r, r, p);
        }
    }
    /** parçalı denetim */
    static final class Parcali extends View {
        private final String[] ad;
        private final Sira s;
        private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
        private int sec;
        private float x;
        private final Yay y;
        Parcali(Context c, String[] ad, int ilk, Sira s) {
            super(c);
            this.ad = ad;
            this.s = s;
            sec = ilk;
            x = ilk;
            y = new Yay(0.32f, 0.88f, ilk, v -> { x = v; invalidate(); });
            p.setTextAlign(Paint.Align.CENTER);
            p.setTextSize(dpf(13));
            setContentDescription(Dil.c(ad[ilk]));
        }
        @Override protected void onMeasure(int w, int h) { setMeasuredDimension(MeasureSpec.getSize(w), dp(32)); }
        @Override public boolean onTouchEvent(MotionEvent e) {
            if (e.getActionMasked() == MotionEvent.ACTION_DOWN) { getParent().requestDisallowInterceptTouchEvent(true); return true; }
            if (e.getActionMasked() != MotionEvent.ACTION_UP && e.getActionMasked() != MotionEvent.ACTION_MOVE) return true;
            int n = (int) sinir(e.getX() * ad.length / getWidth(), 0, ad.length - 1);
            if (n != sec) { sec = n; performHapticFeedback(HapticFeedbackConstants.CLOCK_TICK); y.git(n, null); setContentDescription(Dil.c(ad[n])); s.oldu(n); }
            return true;
        }
        @Override protected void onDraw(Canvas c) {
            float w = (float) getWidth() / ad.length, h = getHeight(), d = dpf(2);
            p.clearShadowLayer();
            p.setColor(alan);
            c.drawRoundRect(0, 0, getWidth(), h, dpf(9), dpf(9), p);
            p.setColor(ayrac);
            for (int i = 1; i < ad.length; i++) if (Math.abs(i - 0.5f - x) > 0.9f) c.drawRect(i * w - 0.5f, h * 0.28f, i * w + 0.8f, h * 0.72f, p);
            p.setColor(koyu ? 0xFF636366 : 0xFFFFFFFF);
            p.setShadowLayer(dpf(3), 0, dpf(1.5f), 0x26000000);
            c.drawRoundRect(x * w + d, d, (x + 1) * w - d, h - d, dpf(7), dpf(7), p);
            p.clearShadowLayer();
            for (int i = 0; i < ad.length; i++) { p.setColor(yazi); p.setTypeface(i == sec ? S : M); c.drawText(TextUtils.ellipsize(Dil.c(ad[i]), new android.text.TextPaint(p), w - dp(6), TextUtils.TruncateAt.END).toString(), (i + 0.5f) * w, h / 2 + dpf(4.6f), p); }
        }
    }
    interface Kayan { void oldu(float v, boolean birakti); }
    /** iOS kaydırıcısı */
    static final class Kaydirici extends View {
        private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Kayan k;
        private int renk;
        private float t, ix, it;
        void renk(int r) { renk = r; invalidate(); }
        Kaydirici(Context c, float ilk, int renk, Kayan k) { super(c); t = ilk; this.k = k; this.renk = renk; }
        @Override protected void onMeasure(int w, int h) { setMeasuredDimension(MeasureSpec.getSize(w), dp(44)); }
        @Override protected void onDraw(Canvas c) {
            float r = dpf(14), y = getHeight() / 2f, x = r + t * (getWidth() - 2 * r), b = dpf(2);
            p.clearShadowLayer();
            p.setColor(koyu ? 0x5C787880 : 0x33787880);
            c.drawRoundRect(dpf(2), y - b, getWidth() - dpf(2), y + b, b, b, p);
            p.setColor(renk);
            c.drawRoundRect(dpf(2), y - b, x, y + b, b, b, p);
            p.setColor(-1);
            p.setShadowLayer(dpf(5), 0, dpf(2.5f), 0x40000000);
            c.drawCircle(x, y, dpf(13.5f), p);
        }
        @Override public boolean onTouchEvent(MotionEvent e) {
            int a = e.getActionMasked();
            if (a == MotionEvent.ACTION_DOWN) { ix = e.getX(); it = t; getParent().requestDisallowInterceptTouchEvent(true); return true; }
            t = sinir(it + (e.getX() - ix) / (getWidth() - dpf(28)), 0, 1);
            invalidate();
            k.oldu(t, a == MotionEvent.ACTION_UP || a == MotionEvent.ACTION_CANCEL);
            return true;
        }
    }

    /* ---- metin girişi ---- */
    static EditText alan(Context c, String ipucu, String deger) {
        EditText e = new EditText(c);
        e.setTypeface(R);
        e.setTextSize(TypedValue.COMPLEX_UNIT_SP, 17);
        e.setLetterSpacing(-0.008f);
        e.setTextColor(yazi);
        e.setHintTextColor(yazi3);
        e.setHint(Dil.c(ipucu));
        e.setText(deger);
        e.setSingleLine(true);
        e.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_FLAG_CAP_SENTENCES);
        e.setBackground(null);
        ic(e, 14, 0, 14, 0);
        e.setSelection(e.length());
        imlec(e, vurgu);
        return e;
    }
    static void imlec(EditText e, int renk) {
        e.setHighlightColor(saydam(renk, 64));
        if (android.os.Build.VERSION.SDK_INT >= 29) { GradientDrawable d = kutu(renk, 1); d.setSize(dp(2), dp(20)); e.setTextCursorDrawable(d); }
    }
    /** iOS arama alanı: büyüteç, yazı, temizleme düğmesi */
    static final class Arama extends LinearLayout {
        final EditText e;
        final ImageView temizle;
        Arama(Context c, String ipucu, int yaziRengi, int ipucuRengi, int zemin, Yazili s) {
            super(c);
            setGravity(Gravity.CENTER_VERTICAL);
            setBackground(kutu(zemin, 10));
            addView(simge(c, "search", 17, ipucuRengi), lp(20, 20, 8, 0, 5, 0));
            e = Ui.alan(c, ipucu, "");
            e.setTextColor(yaziRengi);
            e.setHintTextColor(ipucuRengi);
            e.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS);
            e.setImeOptions(EditorInfo.IME_ACTION_SEARCH | EditorInfo.IME_FLAG_NO_EXTRACT_UI);
            ic(e, 0, 0, 4, 0);
            addView(e, lp(0, -1, 1));
            temizle = simge(c, "silfill", 17, ipucuRengi);
            temizle.setContentDescription(Dil.c("Temizle"));
            temizle.setVisibility(GONE);
            temizle.setOnClickListener(v -> e.setText(""));
            addView(temizle, lp(32, 36));
            e.addTextChangedListener(new Izle(x -> { temizle.setVisibility(x.isEmpty() ? GONE : VISIBLE); s.oldu(x); }));
        }
    }
    static final class Izle implements android.text.TextWatcher {
        private final Yazili d;
        Izle(Yazili d) { this.d = d; }
        @Override public void beforeTextChanged(CharSequence s, int a, int b, int c) { }
        @Override public void onTextChanged(CharSequence s, int a, int b, int c) { }
        @Override public void afterTextChanged(android.text.Editable e) { d.oldu(e.toString()); }
    }
    static void klavye(View v, boolean ac) {
        InputMethodManager m = v.getContext().getSystemService(InputMethodManager.class);
        if (ac) { v.requestFocus(); v.postDelayed(() -> m.showSoftInput(v, 0), 60); } else if (v.getWindowToken() != null) m.hideSoftInputFromWindow(v.getWindowToken(), 0);
    }
    /** Türkçe harfleri de eşleyen sade karşılaştırma */
    static String duz(String s) { return java.text.Normalizer.normalize(s.toLowerCase(Dil.no == 0 ? new java.util.Locale("tr") : java.util.Locale.ROOT), java.text.Normalizer.Form.NFD).replaceAll("\\p{M}", "").replace('ı', 'i'); }

    /* ---- uyarılar: Uyari.java ---- */
    static void sor(Taban a, String baslik, String ileti, String tamam, String vazgec, boolean sil, Runnable r) { Uyari.sor(a, baslik, ileti, tamam, vazgec, sil, r); }
    static void bildir(Taban a, String baslik, String ileti) { Uyari.sor(a, baslik, ileti, "Tamam", null, false, null); }
    static void girdi(Taban a, String baslik, String ipucu, String deger, String tamam, Yazili r) { Uyari.girdi(a, baslik, null, ipucu, deger, tamam, r); }
    static void secenek(Taban a, String baslik, String[] simgeler, String[] adlar, int secili, Sira r) { Uyari.secenek(a, baslik, simgeler, adlar, secili, r); }
    static void kisa(Context c, String s) { if (c instanceof Taban) Uyari.hap((Taban) c, Dil.c(s)); else Toast.makeText(c, Dil.c(s), Toast.LENGTH_SHORT).show(); }
}
