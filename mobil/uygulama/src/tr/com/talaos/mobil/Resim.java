package tr.com.talaos.mobil;

import android.content.Intent;
import android.graphics.*;
import android.net.Uri;
import android.os.Build;
import android.provider.MediaStore;
import android.view.*;
import android.widget.*;
import java.io.*;
import java.util.*;

/** Tam ekran görüntü: yana kaydırınca sonraki, iki parmakla ya da çift dokununca yakınlaşır, aşağı çekince kapanır */
final class Resim extends Ekran {
    private final List<Uri> l;
    private final String ad;
    private int no;
    private Gor g;
    private boolean cubuklar = true;
    Resim(List<Uri> l, int no, String ad) { this.l = new ArrayList<>(l); this.no = Math.max(0, no); this.ad = ad; }
    Resim(Uri u, String ad) { this(Collections.singletonList(u), 0, ad); }
    @Override String ad() { return ad; }
    @Override int zemin() { return Ui.bg; }
    @Override boolean koyuZemin() { return !cubuklar || Ui.koyu; }
    @Override void altPay(int b) { }
    @Override View kur() {
        sag("wall", "Duvar Kâğıdı Yap", () -> duvarYap(a, l.get(no), () -> Ui.kisa(a, "Duvar kâğıdı değişti")));
        LinearLayout t = altCubuk();
        t.addView(Ui.simgeDugme(a, "share", Ui.vurgu, "Paylaş", () -> {
            Uri u = l.get(no), p = "file".equals(u.getScheme()) ? Saglayici.uri(new File(u.getPath())) : u;
            a.ac(Intent.createChooser(new Intent(Intent.ACTION_SEND).setType("image/*").putExtra(Intent.EXTRA_STREAM, p).addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION), null));
        }), Ui.lp(56, 49));
        t.addView(new View(a), Ui.lp(0, 1, 1));
        if (Build.VERSION.SDK_INT >= 30 && "content".equals(l.get(no).getScheme())) t.addView(Ui.simgeDugme(a, "trash", Ui.vurgu, "Sil", () -> {
            try { a.startIntentSenderForResult(MediaStore.createTrashRequest(a.getContentResolver(), Collections.singletonList(l.get(no)), true).getIntentSender(), 7, null, 0, 0, 0); silinen = l.get(no); } catch (android.content.IntentSender.SendIntentException | RuntimeException e) { Ui.kisa(a, "Silinemedi"); }
        }), Ui.lp(56, 49));
        g = new Gor();
        return g;
    }
    private Uri silinen;
    @Override void goster() {
        super.goster();
        if (silinen == null) return;
        Uri u = silinen;
        silinen = null;
        new Thread(() -> { /* çöpe gittiyse listeden de çıkar */
            boolean var = true;
            try (android.database.Cursor c = a.getContentResolver().query(u, new String[]{MediaStore.MediaColumns._ID}, null, null, null)) { var = c != null && c.getCount() > 0; } catch (RuntimeException ignored) { }
            boolean v = var;
            a.runOnUiThread(() -> { if (v) return; l.remove(u); if (l.isEmpty()) { don(); return; } no = Math.min(no, l.size() - 1); g.temizle(); });
        }).start();
    }
    private void cubukDegis() {
        cubuklar = !cubuklar;
        float t = cubuklar ? 1 : 0;
        for (View v : new View[]{cubuk, altCubuk}) v.animate().alpha(t).setDuration(Ui.sure(200));
        kok.setBackgroundColor(cubuklar ? Ui.bg : 0xFF000000);
        p.cubuk();
    }
    static Bitmap oku(Taban a, Uri u, int enBuyuk) {
        try {
            if (Build.VERSION.SDK_INT >= 28) {
                ImageDecoder.Source s = "file".equals(u.getScheme()) ? ImageDecoder.createSource(new File(u.getPath())) : ImageDecoder.createSource(a.getContentResolver(), u);
                return ImageDecoder.decodeBitmap(s, (d, i, x) -> {
                    d.setAllocator(ImageDecoder.ALLOCATOR_SOFTWARE);
                    int w = i.getSize().getWidth(), h = i.getSize().getHeight();
                    float k = Math.min(1, (float) enBuyuk / Math.max(w, h));
                    d.setTargetSize(Math.max(1, (int) (w * k)), Math.max(1, (int) (h * k)));
                });
            }
            BitmapFactory.Options o = new BitmapFactory.Options();
            o.inSampleSize = 2;
            try (InputStream i = a.getContentResolver().openInputStream(u)) { return BitmapFactory.decodeStream(i, null, o); }
        } catch (IOException | RuntimeException e) { return null; }
    }
    static void duvarYap(Taban a, Uri u, Runnable bitince) {
        new Thread(() -> {
            Bitmap r = oku(a, u, 3200);
            boolean ok = false;
            if (r != null) { ByteArrayOutputStream o = new ByteArrayOutputStream(); r.compress(Bitmap.CompressFormat.JPEG, 92, o); ok = Dosya.yaz(Duvar.kendi(), o.toByteArray()); }
            boolean x = ok;
            a.runOnUiThread(() -> { if (x) { Ayar.acikYaz("duvar_kendi", true); a.gorunumDegisti(); bitince.run(); } else Ui.kisa(a, "Görüntü açılamadı"); });
        }).start();
    }

    private final class Gor extends View {
        private final Map<Integer, Bitmap> b = new HashMap<>();
        private final Set<Integer> istenen = new HashSet<>();
        private final Paint q = new Paint(Paint.FILTER_BITMAP_FLAG);
        private final ScaleGestureDetector buyut;
        private final GestureDetector tut;
        private float s = 1, dx, dy, kay, asagi; /* s: sığmaya göre büyütme; kay: sayfa kayması (genişlik) */
        private boolean sayfa, kapat;
        private VelocityTracker hiz;
        private float ix, iy;
        private final Yay ky = new Yay(0.36f, 1, 0, v -> { kay = v; invalidate(); });
        Gor() {
            super(a);
            setContentDescription(ad);
            buyut = new ScaleGestureDetector(a, new ScaleGestureDetector.SimpleOnScaleGestureListener() { @Override public boolean onScale(ScaleGestureDetector d) { olcekle(d.getScaleFactor(), d.getFocusX(), d.getFocusY()); return true; } });
            tut = new GestureDetector(a, new GestureDetector.SimpleOnGestureListener() {
                @Override public boolean onSingleTapConfirmed(MotionEvent e) { cubukDegis(); return true; }
                @Override public boolean onDoubleTap(MotionEvent e) { float h = s > 1.1f ? 1 : 2.6f, x = e.getX(), y = e.getY(), s0 = s; new Yay(0.3f, 1, 0, t -> { float k = Ui.ara(s0, h, t) / s; olcekle(k, x, y); }).git(1, null); return true; }
            });
        }
        void temizle() { b.clear(); istenen.clear(); s = 1; dx = dy = 0; invalidate(); }
        private void iste(int i) {
            if (i < 0 || i >= l.size() || !istenen.add(i)) return;
            new Thread(() -> { Bitmap r = oku(a, l.get(i), 2400); a.runOnUiThread(() -> { if (r != null) b.put(i, r); else if (i == no) Ui.kisa(a, "Görüntü açılamadı"); invalidate(); }); }).start();
        }
        private RectF yer(Bitmap r) { float k = Math.min((float) getWidth() / r.getWidth(), (float) getHeight() / r.getHeight()), w = r.getWidth() * k, h = r.getHeight() * k; return new RectF((getWidth() - w) / 2, (getHeight() - h) / 2, (getWidth() + w) / 2, (getHeight() + h) / 2); }
        private void olcekle(float k, float x, float y) { float h = Ui.sinir(s * k, 1, 8), o = h / s; dx = x - getWidth() / 2f - (x - getWidth() / 2f - dx) * o; dy = y - getHeight() / 2f - (y - getHeight() / 2f - dy) * o; s = h; duzelt(); }
        private void duzelt() {
            Bitmap r = b.get(no);
            if (r == null) return;
            RectF y = yer(r);
            float fx = Math.max(0, (y.width() * s - getWidth()) / 2), fy = Math.max(0, (y.height() * s - getHeight()) / 2);
            dx = Ui.sinir(dx, -fx, fx);
            dy = Ui.sinir(dy, -fy, fy);
            invalidate();
        }
        @Override protected void onDraw(Canvas c) {
            for (int i = -1; i <= 1; i++) iste(no + i);
            b.keySet().removeIf(i -> Math.abs(i - no) > 2);
            istenen.removeIf(i -> Math.abs(i - no) > 2);
            float w = getWidth() + Ui.dpf(20);
            for (int i = -1; i <= 1; i++) {
                Bitmap r = b.get(no + i);
                float x = (i + kay) * w;
                if (r == null || Math.abs(x) >= w) continue;
                RectF y = yer(r);
                c.save();
                c.translate(x, 0);
                if (i == 0) { float k = s * (1 - Math.min(0.35f, asagi / getHeight() * 0.6f)); c.translate(getWidth() / 2f + dx, getHeight() / 2f + dy + asagi); c.scale(k, k); c.translate(-getWidth() / 2f, -getHeight() / 2f); }
                c.drawBitmap(r, null, y, q);
                c.restore();
            }
        }
        @Override public boolean onTouchEvent(MotionEvent e) {
            buyut.onTouchEvent(e);
            tut.onTouchEvent(e);
            switch (e.getActionMasked()) {
                case MotionEvent.ACTION_DOWN: ix = e.getX(); iy = e.getY(); sayfa = kapat = false; hiz = VelocityTracker.obtain(); hiz.addMovement(e); break;
                case MotionEvent.ACTION_POINTER_DOWN: case MotionEvent.ACTION_POINTER_UP: { int i = e.getActionMasked() == MotionEvent.ACTION_POINTER_UP && e.getActionIndex() == 0 ? 1 : 0; ix = e.getX(i); iy = e.getY(i); break; }
                case MotionEvent.ACTION_MOVE: {
                    hiz.addMovement(e);
                    if (buyut.isInProgress() || e.getPointerCount() > 1) { ix = e.getX(); iy = e.getY(); break; }
                    float x = e.getX() - ix, y = e.getY() - iy;
                    if (s > 1.02f) { dx += x; dy += y; ix = e.getX(); iy = e.getY(); duzelt(); break; }
                    if (!sayfa && !kapat && Math.hypot(x, y) > Ui.dp(9)) { if (Math.abs(x) > Math.abs(y)) sayfa = true; else if (y > 0) kapat = true; ix = e.getX(); iy = e.getY(); ky.dur(); x = y = 0; }
                    if (sayfa) { float k = x / getWidth(); if (no == 0 && k > 0 || no == l.size() - 1 && k < 0) k = Math.signum(k) * Sayfali.lastik(Math.abs(k)) * 0.4f; kay = ky.x = k; invalidate(); }
                    if (kapat) { asagi = Math.max(0, y); invalidate(); }
                    break;
                }
                case MotionEvent.ACTION_UP: case MotionEvent.ACTION_CANCEL: {
                    hiz.addMovement(e);
                    hiz.computeCurrentVelocity(1000);
                    float vx = hiz.getXVelocity() / getWidth(), vy = hiz.getYVelocity();
                    hiz.recycle();
                    if (sayfa) {
                        int h = (kay < -0.4f || vx < -0.6f) && no < l.size() - 1 ? -1 : (kay > 0.4f || vx > 0.6f) && no > 0 ? 1 : 0;
                        ky.git(h, vx, () -> { if (h != 0) { no -= h; s = 1; dx = dy = 0; } kay = 0; ky.x = ky.hedef = 0; invalidate(); });
                    }
                    if (kapat) { if (asagi > Ui.dp(110) || vy > Ui.dp(700)) { don(); return true; } float b0 = asagi; new Yay(0.3f, 1, 0, t -> { asagi = b0 * (1 - t); invalidate(); }).git(1, null); }
                    break;
                }
                default: break;
            }
            return true;
        }
    }
}
