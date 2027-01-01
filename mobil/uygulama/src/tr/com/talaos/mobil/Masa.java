package tr.com.talaos.mobil;

import android.app.Activity;
import android.content.*;
import android.net.Uri;
import android.os.*;
import android.text.InputType;
import android.view.*;
import android.view.inputmethod.*;
import android.widget.*;
import java.io.*;
import java.nio.charset.StandardCharsets;

/** Masaüstü kipi: TALA-OS 3.1'in masaüstü (C) telefonda, yatay ekranda. Kendi sürecinde çalışır. */
public final class Masa extends Activity implements SurfaceHolder.Callback {
    private static final int TUS = 1, FARE = 2, DUGME = 4, TEKER = 5;
    private static Masa ben;
    private static int W, H;
    private Yuzey y;
    private final Handler h = new Handler(Looper.getMainLooper());

    static { System.loadLibrary("tala"); }
    static native void basla(String kok, String sys, int w, int h);
    static native void yuzey(Surface s);
    static native void olay(int tur, int a, int b, int c, int d, double x, double y);

    /** çekirdekten gelen istekler (başka iş parçacığından çağrılır) */
    static void istek(String ne, byte[] deger) {
        Masa m = ben;
        String d = new String(deger, StandardCharsets.UTF_8);
        if (m == null) return;
        m.runOnUiThread(() -> {
            switch (ne) {
                case "guc": m.finishAndRemoveTask(); m.h.postDelayed(() -> android.os.Process.killProcess(android.os.Process.myPid()), 400); break;
                case "tarayici": try { m.startActivity(new Intent(Intent.ACTION_VIEW, Uri.parse(d.startsWith("http") ? d : "https://tala-os.com.tr"))); } catch (ActivityNotFoundException e) { Ui.kisa(m, "Bunu açabilecek uygulama yok."); } break;
                case "pano": if (!d.isEmpty()) m.getSystemService(ClipboardManager.class).setPrimaryClip(ClipData.newPlainText("", d)); break;
                default: break;
            }
        });
    }
    @Override protected void onCreate(Bundle b) {
        super.onCreate(b);
        ben = this;
        Window w = getWindow();
        w.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        if (Build.VERSION.SDK_INT >= 28) { WindowManager.LayoutParams p = w.getAttributes(); p.layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_NEVER; w.setAttributes(p); }
        FrameLayout k = new FrameLayout(this);
        k.setBackgroundColor(0xFF000000);
        y = new Yuzey();
        k.addView(y, new FrameLayout.LayoutParams(-1, -1));
        LinearLayout t = Ui.yatay(this);
        t.setBackground(Ui.kutu(0x70000000, 22));
        ImageView kl = Ui.simge(this, "keyboard", 20, -1), ck = Ui.simge(this, "xmark", 18, -1);
        kl.setContentDescription(Dil.c("Klavye"));
        ck.setContentDescription(Dil.c("Masaüstünden çık"));
        kl.setOnClickListener(v -> { y.requestFocus(); getSystemService(InputMethodManager.class).toggleSoftInput(InputMethodManager.SHOW_FORCED, 0); });
        ck.setOnClickListener(v -> finish());
        t.addView(kl, Ui.lp(46, 42));
        t.addView(ck, Ui.lp(46, 42));
        t.setAlpha(0.75f);
        FrameLayout.LayoutParams p = Ui.fp(-2, -2, Gravity.BOTTOM | Gravity.RIGHT);
        p.setMargins(0, 0, Ui.dp(8), Ui.dp(8));
        k.addView(t, p);
        setContentView(k);
        y.getHolder().addCallback(this);
        y.requestFocus();
        k.addOnLayoutChangeListener((v, l, u, r, a, ol, ou, or, oa) -> { if (r - l > a - u && W == 0) boyut(r - l, a - u); });
    }
    /** masaüstü en az 720 satır ister; genişlik ekranın oranından bulunur, görüntüyü donanım büyütür */
    private void boyut(int w, int g) {
        H = 720;
        W = Math.max(1024, Math.min(2560, Math.round(720f * w / g))) & ~1;
        varlik();
        y.getHolder().setFixedSize(W, H);
        basla(Dosya.kok.getPath(), Dosya.sys.getPath(), W, H);
    }
    private void varlik() {
        Dosya.sys.mkdirs();
        File f = new File(Dosya.sys, "ASSETS.BIN");
        try (InputStream i = getAssets().open("sys/ASSETS.BIN")) { byte[] v = Dosya.hepsi(i); if (f.length() != v.length) Dosya.yaz(f, v); } catch (IOException e) { Ui.kisa(this, "Masaüstü dosyaları açılamadı."); }
        Dosya.yaz(Dosya.tala("Onbellek/sistem.tsv"), "dagitim\tAndroid " + Build.VERSION.RELEASE + "\n");
    }
    @Override public void surfaceCreated(SurfaceHolder s) { if (W > 0) s.setFixedSize(W, H); }
    @Override public void surfaceChanged(SurfaceHolder s, int f, int w, int g) { if (W > 0 && w == W) yuzey(s.getSurface()); }
    @Override public void surfaceDestroyed(SurfaceHolder s) { yuzey(null); }
    @Override public void onWindowFocusChanged(boolean v) {
        super.onWindowFocusChanged(v);
        if (v) getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY | View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_LAYOUT_STABLE | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION);
    }
    @Override protected void onDestroy() {
        super.onDestroy();
        if (ben == this) ben = null;
        /* ayarlar 0,7 sn sonra diske yazılır; süreç ondan sonra kapanır ki masaüstü sonraki açılışta telefonun ayarlarını okusun */
        if (isFinishing()) new Handler(Looper.getMainLooper()).postDelayed(() -> { if (ben == null) android.os.Process.killProcess(android.os.Process.myPid()); }, 1500);
    }
    @Override public void onBackPressed() { tus(0x17, 0, 0, 0); } /* geri: Esc */

    private static void tus(int tara, int harf, int us, int kip) { olay(TUS, tara, harf, us, kip, 0, 0); }
    private static int tara(int k) {
        switch (k) {
            case KeyEvent.KEYCODE_DPAD_UP: return 1; case KeyEvent.KEYCODE_DPAD_DOWN: return 2; case KeyEvent.KEYCODE_DPAD_RIGHT: return 3; case KeyEvent.KEYCODE_DPAD_LEFT: return 4;
            case KeyEvent.KEYCODE_MOVE_HOME: return 5; case KeyEvent.KEYCODE_MOVE_END: return 6; case KeyEvent.KEYCODE_INSERT: return 7; case KeyEvent.KEYCODE_FORWARD_DEL: return 8;
            case KeyEvent.KEYCODE_PAGE_UP: return 9; case KeyEvent.KEYCODE_PAGE_DOWN: return 10; case KeyEvent.KEYCODE_ESCAPE: return 0x17;
            default: return k >= KeyEvent.KEYCODE_F1 && k <= KeyEvent.KEYCODE_F10 ? 0x0B + k - KeyEvent.KEYCODE_F1 : k == KeyEvent.KEYCODE_F11 ? 0x15 : k == KeyEvent.KEYCODE_F12 ? 0x16 : 0;
        }
    }
    private boolean tusla(KeyEvent e) {
        int k = e.getKeyCode();
        if (k == KeyEvent.KEYCODE_BACK || k == KeyEvent.KEYCODE_VOLUME_UP || k == KeyEvent.KEYCODE_VOLUME_DOWN || k == KeyEvent.KEYCODE_POWER || KeyEvent.isModifierKey(k)) return false;
        int kip = (e.isShiftPressed() ? 1 : 0) | (e.isCtrlPressed() ? 2 : 0) | (e.isAltPressed() ? 4 : 0) | (e.isMetaPressed() ? 8 : 0);
        int t = tara(k), c = k == KeyEvent.KEYCODE_ENTER || k == KeyEvent.KEYCODE_NUMPAD_ENTER ? 13 : k == KeyEvent.KEYCODE_DEL ? 8 : k == KeyEvent.KEYCODE_TAB ? 9 : t != 0 ? 0 : e.getUnicodeChar(e.getMetaState() & ~(KeyEvent.META_CTRL_MASK | KeyEvent.META_META_MASK));
        int us = c == 13 || c == 8 || c == 9 ? c : e.getUnicodeChar(0);
        if (t == 0 && c == 0) return false;
        tus(t, c, us, kip);
        return true;
    }

    private final class Yuzey extends SurfaceView {
        private float ix, iy, ox, oy, sonX, sonY, tikX, tikY;
        private long tikT;
        private boolean bas, uzun, iki;
        private int dugmeler;
        private final int esik = ViewConfiguration.get(Masa.this).getScaledTouchSlop();
        private final Runnable uzunBas = () -> { uzun = true; performHapticFeedback(HapticFeedbackConstants.LONG_PRESS); dugme(2, true); dugme(2, false); };
        Yuzey() {
            super(Masa.this);
            setFocusable(true);
            setFocusableInTouchMode(true);
            setContentDescription(Dil.c("Masaüstü"));
            setPointerIcon(PointerIcon.getSystemIcon(Masa.this, PointerIcon.TYPE_NULL));
        }
        private void fare(float x, float y) { olay(FARE, 0, 0, 0, 0, Math.max(0, Math.min(1, x / Math.max(1, getWidth() - 1))), Math.max(0, Math.min(1, y / Math.max(1, getHeight() - 1)))); }
        private void dugme(int n, boolean v) { olay(DUGME, n, v ? 1 : 0, 0, 0, 0, 0); }
        @Override public boolean onTouchEvent(MotionEvent e) {
            if (W == 0) return true;
            if (e.isFromSource(InputDevice.SOURCE_MOUSE) || e.getToolType(0) == MotionEvent.TOOL_TYPE_MOUSE) return fareOlayi(e);
            switch (e.getActionMasked()) {
                case MotionEvent.ACTION_DOWN:
                    ix = e.getX(); iy = e.getY();
                    bas = uzun = iki = false;
                    if (e.getEventTime() - tikT < 320 && Math.hypot(ix - tikX, iy - tikY) < Ui.dp(26)) { ix = tikX; iy = tikY; } /* çift dokunuş aynı noktaya sayılır */
                    fare(ix, iy);
                    h.postDelayed(uzunBas, 480);
                    return true;
                case MotionEvent.ACTION_POINTER_DOWN:
                    h.removeCallbacks(uzunBas);
                    if (bas) { dugme(1, false); bas = false; }
                    iki = true;
                    sonX = (e.getX(0) + e.getX(1)) / 2; sonY = (e.getY(0) + e.getY(1)) / 2;
                    return true;
                case MotionEvent.ACTION_MOVE:
                    if (iki) {
                        if (e.getPointerCount() < 2) return true;
                        float x = (e.getX(0) + e.getX(1)) / 2, yy = (e.getY(0) + e.getY(1)) / 2, o = (float) H / Math.max(1, getHeight());
                        olay(TEKER, 0, 0, 1, 0, (x - sonX) * o, (yy - sonY) * o);
                        sonX = x; sonY = yy;
                        return true;
                    }
                    if (uzun) return true;
                    if (!bas && Math.hypot(e.getX() - ix, e.getY() - iy) > esik) { h.removeCallbacks(uzunBas); bas = true; dugme(1, true); }
                    if (bas) fare(e.getX(), e.getY());
                    return true;
                case MotionEvent.ACTION_UP:
                case MotionEvent.ACTION_CANCEL:
                    h.removeCallbacks(uzunBas);
                    if (iki || uzun) return true;
                    if (!bas && e.getActionMasked() == MotionEvent.ACTION_UP) { dugme(1, true); tikT = e.getEventTime(); tikX = ix; tikY = iy; bas = true; h.postDelayed(() -> dugme(1, false), 40); return true; }
                    if (bas) dugme(1, false);
                    return true;
                default: return true;
            }
        }
        private boolean fareOlayi(MotionEvent e) {
            fare(e.getX(), e.getY());
            int b = e.getButtonState();
            if (e.getActionMasked() == MotionEvent.ACTION_CANCEL) b = 0;
            int[][] m = {{MotionEvent.BUTTON_PRIMARY, 1}, {MotionEvent.BUTTON_SECONDARY, 2}};
            for (int[] x : m) if ((b & x[0]) != (dugmeler & x[0])) dugme(x[1], (b & x[0]) != 0);
            dugmeler = b;
            return true;
        }
        @Override public boolean onGenericMotionEvent(MotionEvent e) {
            if (e.getActionMasked() == MotionEvent.ACTION_SCROLL) { float v = e.getAxisValue(MotionEvent.AXIS_VSCROLL); olay(TEKER, 0, Math.round(v * 120), 0, 0, 0, v * 15); return true; }
            if (e.isFromSource(InputDevice.SOURCE_CLASS_POINTER)) return fareOlayi(e);
            return super.onGenericMotionEvent(e);
        }
        @Override public boolean onKeyDown(int k, KeyEvent e) { return tusla(e) || super.onKeyDown(k, e); }
        @Override public boolean onCheckIsTextEditor() { return true; }
        @Override public InputConnection onCreateInputConnection(EditorInfo i) {
            i.inputType = InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_VARIATION_VISIBLE_PASSWORD | InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS;
            i.imeOptions = EditorInfo.IME_FLAG_NO_EXTRACT_UI | EditorInfo.IME_FLAG_NO_FULLSCREEN | EditorInfo.IME_ACTION_NONE;
            return new BaseInputConnection(this, false) {
                private String taslak = "";
                private void yaz(CharSequence s) { for (int k = 0; k < s.length(); k++) { char c = s.charAt(k); int x = c == '\n' ? 13 : c; tus(0, x, x, 0); } }
                @Override public boolean commitText(CharSequence s, int n) { sil(taslak.length()); taslak = ""; yaz(s); return true; }
                @Override public boolean setComposingText(CharSequence s, int n) { sil(taslak.length()); taslak = s.toString(); yaz(s); return true; }
                @Override public boolean finishComposingText() { taslak = ""; return true; }
                @Override public boolean deleteSurroundingText(int a, int b) { sil(a); return true; }
                private void sil(int n) { for (int k = 0; k < n; k++) tus(0, 8, 8, 0); }
                @Override public boolean sendKeyEvent(KeyEvent e) { if (e.getAction() == KeyEvent.ACTION_DOWN) tusla(e); return true; }
            };
        }
    }
}
