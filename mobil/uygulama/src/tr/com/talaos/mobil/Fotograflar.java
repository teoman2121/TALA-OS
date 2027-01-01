package tr.com.talaos.mobil;

import android.Manifest;
import android.content.*;
import android.content.pm.PackageManager;
import android.database.Cursor;
import android.graphics.*;
import android.net.Uri;
import android.os.Build;
import android.provider.*;
import android.util.*;
import android.view.*;
import android.widget.*;
import java.util.*;
import java.util.concurrent.*;

/** Fotoğraflar: albümler ve kitaplık; telefondaki görüntü ve videolar izinle okunur, hiçbir yere gönderilmez */
final class Fotograflar extends Ekran {
    static final class F { Uri u; long t, sure; String kova; }
    private static List<F> hepsi = new ArrayList<>();
    private static final LruCache<Uri, Bitmap> bellek = new LruCache<Uri, Bitmap>(64 << 20) { @Override protected int sizeOf(Uri u, Bitmap b) { return b.getByteCount(); } };
    private static final ExecutorService is = Executors.newFixedThreadPool(4);
    private FrameLayout dis;
    private Izgara g;
    @Override String ad() { return ""; }
    @Override int zemin() { return Ui.bg; }
    private static String[] izinler() {
        if (Build.VERSION.SDK_INT >= 34) return new String[]{Manifest.permission.READ_MEDIA_IMAGES, Manifest.permission.READ_MEDIA_VIDEO, Manifest.permission.READ_MEDIA_VISUAL_USER_SELECTED};
        if (Build.VERSION.SDK_INT >= 33) return new String[]{Manifest.permission.READ_MEDIA_IMAGES, Manifest.permission.READ_MEDIA_VIDEO};
        return new String[]{Manifest.permission.READ_EXTERNAL_STORAGE};
    }
    private boolean izinVar() { for (String s : izinler()) if (a.checkSelfPermission(s) == PackageManager.PERMISSION_GRANTED) return true; return false; }
    @Override View kur() {
        cubuk.setVisibility(View.GONE);
        cizgi.setVisibility(View.GONE);
        dis = new FrameLayout(a);
        g = new Izgara(this, true);
        dis.addView(g, new FrameLayout.LayoutParams(-1, -1));
        return dis;
    }
    @Override void altPay(int b) { g.setPadding(0, a.ustPay, 0, b); }
    @Override void goster() {
        super.goster();
        while (dis.getChildCount() > 1) dis.removeViewAt(1);
        if (!izinVar()) {
            g.ver(new ArrayList<>());
            LinearLayout k = bos("photo", "Fotoğraflarınızı Görün", "Telefonunuzdaki fotoğraf ve videoları göstermek için izin verin. Hiçbiri telefonunuzdan çıkmaz.");
            k.getChildAt(2).setLayoutParams(Ui.lp(-2, -2, 36, 0, 36, 20));
            k.addView(Ui.dugme(a, "İzin Ver", true, () -> a.izin(izinler(), (kod, i) -> { if (izinVar()) goster(); else Ui.sor(a, "İzin verilmedi", "İzni Android ayarlarından da verebilirsiniz.", "Ayarları Aç", "Vazgeç", false, () -> a.ac(new Intent(Settings.ACTION_APPLICATION_DETAILS_SETTINGS, Uri.parse("package:" + a.getPackageName())))); })), Ui.lp(200, 50, 0, 0, 0, 60));
            dis.addView(k, new FrameLayout.LayoutParams(-1, -1));
            return;
        }
        if (!hepsi.isEmpty()) g.ver(hepsi);
        is.execute(() -> {
            List<F> y = new ArrayList<>();
            String[] s = {MediaStore.Files.FileColumns._ID, MediaStore.Files.FileColumns.MEDIA_TYPE, MediaStore.Files.FileColumns.DATE_ADDED, "bucket_display_name", "duration"};
            try (Cursor c = a.getContentResolver().query(MediaStore.Files.getContentUri("external"), s, "media_type IN (1,3)", null, MediaStore.Files.FileColumns.DATE_ADDED + " DESC")) {
                while (c != null && c.moveToNext()) {
                    F f = new F();
                    boolean v = c.getInt(1) == 3;
                    f.u = ContentUris.withAppendedId(v ? MediaStore.Video.Media.EXTERNAL_CONTENT_URI : MediaStore.Images.Media.EXTERNAL_CONTENT_URI, c.getLong(0));
                    f.t = c.getLong(2) * 1000;
                    f.kova = c.getString(3);
                    f.sure = v ? Math.max(1, c.getLong(4)) : 0;
                    y.add(f);
                }
            } catch (RuntimeException ignored) { }
            a.runOnUiThread(() -> { hepsi = y; if (gorunur) { g.ver(y); if (y.isEmpty() && dis.getChildCount() == 1) dis.addView(bos("photo", "Fotoğraf veya Video Yok", "Kamerayla çektiğiniz fotoğraf ve videolar burada görünür."), new FrameLayout.LayoutParams(-1, -1)); } });
        });
    }
    static void kucuk(Taban a, Uri u, ImageView v, int boy) {
        v.setTag(u);
        Bitmap b = bellek.get(u);
        v.setImageBitmap(b);
        if (b != null) return;
        is.execute(() -> {
            if (v.getTag() != u) return;
            Bitmap k = null;
            try { k = Build.VERSION.SDK_INT >= 29 ? a.getContentResolver().loadThumbnail(u, new Size(boy, boy), null) : MediaStore.Images.Thumbnails.getThumbnail(a.getContentResolver(), ContentUris.parseId(u), MediaStore.Images.Thumbnails.MINI_KIND, null); } catch (java.io.IOException | RuntimeException ignored) { }
            Bitmap r = k;
            if (r != null) { bellek.put(u, r); a.runOnUiThread(() -> { if (v.getTag() == u) v.setImageBitmap(r); }); }
        });
    }
    static void videoAc(Taban a, Uri u) { a.ac(new Intent(Intent.ACTION_VIEW).setDataAndType(u, "video/*").addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION)); }

    /** üç sütunlu, satır satır yüklenen ızgara */
    private static final class Izgara extends ListView {
        private static final int SUTUN = 3;
        private final Ekran e;
        private final boolean ana;
        private final LinearLayout bas;
        private List<F> l = new ArrayList<>();
        private final BaseAdapter ad = new BaseAdapter() {
            @Override public int getCount() { return (l.size() + SUTUN - 1) / SUTUN; }
            @Override public Object getItem(int i) { return i; }
            @Override public long getItemId(int i) { return i; }
            @Override public View getView(int i, View v, ViewGroup p) {
                LinearLayout s = (LinearLayout) v;
                int boy = (getWidth() - (SUTUN - 1) * Ui.dp(2)) / SUTUN;
                if (s == null) {
                    s = Ui.yatay(e.a);
                    for (int k = 0; k < SUTUN; k++) {
                        FrameLayout f = new FrameLayout(e.a);
                        ImageView r = new ImageView(e.a);
                        r.setScaleType(ImageView.ScaleType.CENTER_CROP);
                        r.setBackgroundColor(Ui.gri6);
                        f.addView(r, new FrameLayout.LayoutParams(-1, -1));
                        TextView t = Ui.yazi(e.a, "", 12.5f, Ui.S, -1);
                        t.setShadowLayer(Ui.dpf(3), 0, 1, 0x99000000);
                        f.addView(t, Ui.fp(-2, -2, Gravity.BOTTOM | Gravity.END, 0, 0, 6, 5));
                        LinearLayout.LayoutParams q = new LinearLayout.LayoutParams(boy, boy);
                        q.setMarginEnd(k < SUTUN - 1 ? Ui.dp(2) : 0);
                        q.bottomMargin = Ui.dp(2);
                        s.addView(f, q);
                    }
                }
                for (int k = 0; k < SUTUN; k++) {
                    int n = i * SUTUN + k;
                    FrameLayout f = (FrameLayout) s.getChildAt(k);
                    f.getLayoutParams().width = f.getLayoutParams().height = boy;
                    f.setVisibility(n < l.size() ? VISIBLE : INVISIBLE);
                    if (n >= l.size()) continue;
                    F x = l.get(n);
                    kucuk(e.a, x.u, (ImageView) f.getChildAt(0), 360);
                    ((TextView) f.getChildAt(1)).setText(x.sure > 0 ? Saat.sure(x.sure, false).replaceFirst("^0", "") : "");
                    f.setContentDescription(Dil.c(x.sure > 0 ? "Video" : "Fotoğraf") + ", " + Tarih.kisa(x.t));
                    f.setOnClickListener(w -> { if (x.sure > 0) videoAc(e.a, x.u); else ac(x); });
                }
                return s;
            }
        };
        Izgara(Ekran e, boolean ana) {
            super(e.a);
            this.e = e;
            this.ana = ana;
            setDivider(null);
            setSelector(new android.graphics.drawable.ColorDrawable(0));
            setClipToPadding(false);
            setVerticalScrollBarEnabled(false);
            bas = Ui.dikey(e.a);
            addHeaderView(bas, null, false);
            setAdapter(ad);
        }
        private void ac(F x) {
            List<Uri> u = new ArrayList<>();
            for (F f : l) if (f.sure == 0) u.add(f.u);
            e.git(new Resim(u, u.indexOf(x.u), ""));
        }
        void ver(List<F> y) {
            l = y;
            bas.removeAllViews();
            if (ana) {
                bas.addView(Ui.yazi(e.a, Dil.c("Fotoğraflar"), 34, Ui.B, Ui.yazi), Ui.lp(-2, -2, 16, 14, 16, 0));
                int v = 0;
                for (F f : y) if (f.sure > 0) v++;
                if (!y.isEmpty()) bas.addView(Ui.yazi(e.a, Dil.f("%d Öğe", y.size()), 15, Ui.S, Ui.yazi2), Ui.lp(-2, -2, 16, 2, 16, 12));
                LinkedHashMap<String, List<F>> k = new LinkedHashMap<>();
                for (F f : y) if (f.kova != null) k.computeIfAbsent(f.kova, z -> new ArrayList<>()).add(f);
                if (v > 0) { List<F> vd = new ArrayList<>(); for (F f : y) if (f.sure > 0) vd.add(f); k.put(Dil.c("Videolar"), vd); }
                if (k.size() > 1) {
                    bas.addView(Ui.yazi(e.a, Dil.c("Albümler"), 21, Ui.B, Ui.yazi), Ui.lp(-2, -2, 16, 6, 16, 9));
                    HorizontalScrollView h = new HorizontalScrollView(e.a);
                    h.setHorizontalScrollBarEnabled(false);
                    LinearLayout s = Ui.yatay(e.a);
                    Ui.ic(s, 16, 0, 6, 0);
                    for (Map.Entry<String, List<F>> x : k.entrySet()) {
                        LinearLayout o = Ui.dikey(e.a);
                        ImageView r = new ImageView(e.a);
                        r.setScaleType(ImageView.ScaleType.CENTER_CROP);
                        r.setBackground(Ui.kutu(Ui.gri6, 10));
                        r.setClipToOutline(true);
                        kucuk(e.a, x.getValue().get(0).u, r, 360);
                        o.addView(r, Ui.lp(138, 138));
                        o.addView(Ui.tek(Ui.yazi(e.a, x.getKey(), 15, Ui.R, Ui.yazi)), Ui.lp(138, -2, 0, 6, 0, 0));
                        o.addView(Ui.yazi(e.a, "" + x.getValue().size(), 13, Ui.R, Ui.yazi2), Ui.lp(-2, -2, 0, 2, 0, 0));
                        o.setOnClickListener(w -> e.git(new Album(x.getKey(), x.getValue())));
                        s.addView(Ui.solan(o, 0.6f), Ui.lp(-2, -2, 0, 0, 10, 0));
                    }
                    h.addView(s);
                    bas.addView(h);
                    bas.addView(Ui.yazi(e.a, Dil.c("Kitaplık"), 21, Ui.B, Ui.yazi), Ui.lp(-2, -2, 16, 22, 16, 9));
                }
            }
            ad.notifyDataSetChanged();
        }
        @Override protected void onSizeChanged(int w, int h, int ow, int oh) { super.onSizeChanged(w, h, ow, oh); post(ad::notifyDataSetChanged); }
    }
    private static final class Album extends Ekran {
        private final String s;
        private final List<F> l;
        private Izgara g;
        Album(String s, List<F> l) { this.s = s; this.l = l; }
        @Override String ad() { return s; }
        @Override int zemin() { return Ui.bg; }
        @Override View kur() { g = new Izgara(this, false); g.ver(l); return g; }
    }
}
