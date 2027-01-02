package tr.com.talaos.mobil;

import android.graphics.*;
import android.view.*;
import android.widget.*;
import java.util.*;

/** Uygulama Arşivi: uygulamalar kendiliğinden kümelenir; arama alanı abece sıralı listeyi açar */
final class Kitaplik extends FrameLayout {
    private final Ev ev;
    private final LinearLayout kumeler;
    private final ScrollView kay;
    private final ListView liste;
    private final Ui.Arama ara;
    private final TextView vazgec;
    private final View dizin;
    private final LinearLayout ust;
    private final List<Uygulamalar.U> suz = new ArrayList<>();
    private boolean listede;
    private final BaseAdapter ad = new BaseAdapter() {
        @Override public int getCount() { return suz.size(); }
        @Override public Object getItem(int i) { return suz.get(i); }
        @Override public long getItemId(int i) { return i; }
        @Override public View getView(int i, View v, ViewGroup g) {
            LinearLayout o = (LinearLayout) v;
            if (o == null) {
                o = Ui.yatay(ev);
                o.setLayoutParams(new AbsListView.LayoutParams(-1, Ui.dp(61)));
                Oge q = new Oge(ev, 42, false);
                ev.baglanArsiv(q);
                o.addView(q, Ui.lp(54, -1, 14, 0, 6, 0));
                o.addView(Ui.tek(Ui.yazi(ev, "", 17, Ui.R, -1)), Ui.lp(0, -2, 1));
                o.setOnClickListener(x -> q.performClick());
                o.setOnLongClickListener(x -> q.performLongClick());
            }
            ((Oge) o.getChildAt(0)).uygulama(suz.get(i));
            ((TextView) o.getChildAt(1)).setText(suz.get(i).ad());
            return o;
        }
    };
    Kitaplik(Ev ev) {
        super(ev);
        this.ev = ev;
        kumeler = Ui.dikey(ev);
        kay = new ScrollView(ev);
        kay.setVerticalScrollBarEnabled(false);
        kay.setClipToPadding(false);
        kay.addView(kumeler);
        addView(kay, new LayoutParams(-1, -1));
        liste = new ListView(ev);
        liste.setDivider(new android.graphics.drawable.InsetDrawable(new android.graphics.drawable.ColorDrawable(0x33FFFFFF), Ui.dp(74), 0, 0, 0));
        liste.setDividerHeight(Math.max(1, Ui.dp(0.34f)));
        liste.setVerticalScrollBarEnabled(false);
        liste.setSelector(new android.graphics.drawable.ColorDrawable(0));
        liste.setClipToPadding(false);
        liste.setAdapter(ad);
        liste.setAlpha(0);
        liste.setVisibility(GONE);
        addView(liste, new LayoutParams(-1, -1));
        dizin = new View(ev) {
            private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
            private List<String> harf() { List<String> l = new ArrayList<>(); for (Uygulamalar.U u : suz) { String h = ilk(u.ad()); if (!l.contains(h)) l.add(h); } return l; }
            @Override protected void onDraw(Canvas c) { List<String> l = harf(); p.setTypeface(Ui.S); p.setTextSize(Ui.dpf(11)); p.setTextAlign(Paint.Align.CENTER); p.setColor(-1); float h = Ui.dpf(14.5f), y = (getHeight() - h * l.size()) / 2; for (int i = 0; i < l.size(); i++) c.drawText(l.get(i), getWidth() / 2f, y + (i + 0.8f) * h, p); }
            @Override public boolean onTouchEvent(MotionEvent e) {
                getParent().requestDisallowInterceptTouchEvent(true);
                List<String> l = harf();
                if (l.isEmpty()) return true;
                float h = Ui.dpf(14.5f), y = (getHeight() - h * l.size()) / 2;
                String s = l.get((int) Ui.sinir((e.getY() - y) / h, 0, l.size() - 1));
                for (int i = 0; i < suz.size(); i++) if (ilk(suz.get(i).ad()).equals(s)) { liste.setSelection(i); break; }
                return true;
            }
        };
        dizin.setVisibility(GONE);
        addView(dizin, Ui.fp(24, 420, Gravity.END | Gravity.CENTER_VERTICAL));
        ust = Ui.yatay(ev);
        ara = new Ui.Arama(ev, "Uygulama Arşivi", -1, 0xB3EBEBF5, 0x3DFFFFFF, s -> suz(s));
        ara.e.setOnFocusChangeListener((v, f) -> { if (f) listeAc(true); });
        ara.e.setOnEditorActionListener((v, i, e) -> { if (!suz.isEmpty()) ev.ac(suz.get(0), null); return true; });
        ust.addView(ara, Ui.lp(0, 40, 1));
        vazgec = Ui.yaziDugme(ev, "Vazgeç", false, () -> listeAc(false));
        vazgec.setTextColor(-1);
        vazgec.setVisibility(GONE);
        ust.addView(vazgec);
        addView(ust, Ui.fp(-1, 40, Gravity.TOP, 20, 0, 20, 0));
    }
    private static String ilk(String s) { s = s.trim().toUpperCase(Dil.yerel()); return s.isEmpty() || !Character.isLetter(s.charAt(0)) ? "#" : s.substring(0, 1); }
    void paylar() {
        ((LayoutParams) ust.getLayoutParams()).topMargin = ev.ustPay + Ui.dp(8);
        int b = ev.ustPay + Ui.dp(64);
        kay.setPadding(0, b, 0, ev.altPay + Ui.dp(30));
        liste.setPadding(0, b, 0, Math.max(ev.klavye, ev.altPay) + Ui.dp(10));
        requestLayout();
    }
    private void suz(String q) {
        String d = Ui.duz(q.trim());
        suz.clear();
        for (Uygulamalar.U u : Uygulamalar.liste) if (d.isEmpty() || Ui.duz(u.ad()).contains(d)) suz.add(u);
        ad.notifyDataSetChanged();
        dizin.setVisibility(listede && d.isEmpty() ? VISIBLE : GONE);
        dizin.invalidate();
    }
    boolean listede() { return listede; }
    void listeAc(boolean v) {
        if (listede == v) return;
        listede = v;
        suz(ara.e.getText().toString());
        vazgec.setVisibility(v ? VISIBLE : GONE);
        View gel = v ? liste : kay, git = v ? kay : liste;
        gel.setVisibility(VISIBLE);
        gel.animate().alpha(1).scaleX(1).scaleY(1).setDuration(Ui.sure(260)).setInterpolator(Ui.EGRI).withEndAction(null);
        git.animate().alpha(0).scaleX(v ? 0.94f : 1).scaleY(v ? 0.94f : 1).setDuration(Ui.sure(200)).withEndAction(() -> git.setVisibility(GONE));
        if (v) Ui.klavye(ara.e, true); else { ara.e.setText(""); ara.e.clearFocus(); Ui.klavye(ara.e, false); liste.setSelection(0); }
    }
    void doldur() {
        kumeler.removeAllViews();
        Ui.ic(kumeler, 20, 0, 20, 0);
        ara.e.setHint(Dil.c("Uygulama Arşivi"));
        vazgec.setText(Dil.c("Vazgeç"));
        LinkedHashMap<String, List<Uygulamalar.U>> g = new LinkedHashMap<>();
        List<Uygulamalar.U> yeni = new ArrayList<>();
        for (Uygulamalar.U u : Uygulamalar.liste) if (u.kurulum > 0) yeni.add(u);
        yeni.sort((x, y) -> Long.compare(y.kurulum, x.kurulum));
        g.put("Öneriler", Uygulamalar.oneriler(4));
        g.put("Son Eklenenler", new ArrayList<>(yeni.subList(0, Math.min(16, yeni.size()))));
        for (String s : new String[]{"Sosyal", "Üretkenlik ve Finans", "İzlenceler", "Yaratıcılık", "Eğlence", "Bilgi ve Okuma", "Alışveriş ve Yiyecek", "Seyahat", "Sağlık ve Fitness", "Oyunlar", "Diğer"}) {
            List<Uygulamalar.U> l = new ArrayList<>();
            for (Uygulamalar.U u : Uygulamalar.liste) if (u.grup.equals(s)) l.add(u);
            l.sort((x, y) -> Integer.compare(Uygulamalar.sayac(y), Uygulamalar.sayac(x)));
            g.put(s, l);
        }
        LinearLayout satir = null;
        int i = 0;
        for (Map.Entry<String, List<Uygulamalar.U>> e : g.entrySet()) {
            if (e.getValue().isEmpty()) continue;
            if (i++ % 2 == 0) { satir = Ui.yatay(ev); satir.setGravity(Gravity.TOP); satir.setClipChildren(false); kumeler.addView(satir, Ui.lp(-1, -2, 0, 0, 0, 13)); }
            satir.addView(kume(e.getKey(), e.getValue()), Ui.lp(0, -2, 1));
        }
        if (i % 2 == 1) satir.addView(new View(ev), Ui.lp(0, 1, 1));
    }
    private View kume(String ad, List<Uygulamalar.U> u) {
        LinearLayout o = Ui.dikey(ev);
        Ui.ic(o, 9, 0, 9, 0);
        FrameLayout k = new FrameLayout(ev) { @Override protected void onMeasure(int w, int h) { super.onMeasure(w, MeasureSpec.makeMeasureSpec(MeasureSpec.getSize(w), MeasureSpec.EXACTLY)); } };
        k.setBackground(SiviCam.zemin(new Kose.Zemin(Ui.koyu ? 0x52606068 : 0x40F2F2F7, 25), 25));
        Ui.ic(k, 8, 8, 8, 8);
        LinearLayout ic = Ui.dikey(ev);
        boolean dort = ad.equals("Öneriler") || u.size() <= 4;
        for (int y = 0; y < 2; y++) {
            LinearLayout s = Ui.yatay(ev);
            for (int x = 0; x < 2; x++) {
                int n = y * 2 + x;
                View v;
                if (n < (dort ? 4 : 3)) { if (n < u.size()) { Oge q = new Oge(ev, 60, false).uygulama(u.get(n)); ev.baglanArsiv(q); v = q; } else v = new View(ev); }
                else v = kucukler(ad, u);
                s.addView(v, Ui.lp(0, -1, 1));
            }
            ic.addView(s, Ui.lp(-1, 0, 1));
        }
        k.addView(ic, new LayoutParams(-1, -1));
        o.addView(k, Ui.lp(-1, -2));
        o.addView(Ui.tek(Ui.ortala(Ui.yazi(ev, Dil.c(ad), 12, Ui.R, -1))), Ui.lp(-1, -2, 0, 7, 0, 0));
        return o;
    }
    /** dördüncü yer: kalanların küçük ikonları; dokununca küme açılır */
    private View kucukler(String ad, List<Uygulamalar.U> u) {
        final class K extends View implements Kaynak {
            final Bitmap[] b = new Bitmap[4];
            boolean gizli;
            final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG);
            K() { super(ev); }
            @Override protected void onDraw(Canvas c) {
                if (gizli) return;
                float s = Ui.dpf(26.5f), a = Ui.dpf(7), x0 = (getWidth() - 2 * s - a) / 2, y0 = (getHeight() - 2 * s - a) / 2;
                for (int i = 0; i < 4; i++) if (b[i] != null) { float x = x0 + i % 2 * (s + a), y = y0 + i / 2 * (s + a); c.drawBitmap(b[i], null, new RectF(x, y, x + s, y + s), p); }
            }
            @Override public boolean yer(RectF r) { if (getWidth() == 0) return false; Ui.yer(this, r); float s = Ui.dpf(60); r.set(r.centerX() - s / 2, r.centerY() - s / 2, r.centerX() + s / 2, r.centerY() + s / 2); return true; }
            @Override public float kose() { return Ui.dpf(13); }
            @Override public Bitmap resim() { return null; }
            @Override public void gizle(boolean v) { gizli = v; invalidate(); }
        }
        K v = new K();
        for (int i = 0; i < 4 && 3 + i < u.size(); i++) { int n = i; Ikonlar.iste(ev, u.get(3 + i), r -> { v.b[n] = r.kesik; v.invalidate(); }); }
        v.setContentDescription(Dil.c(ad));
        v.setOnClickListener(x -> { List<String> l = new ArrayList<>(); for (Uygulamalar.U q : u) l.add(q.kimlik); ev.klasorAc(null, Dil.c(ad), l, v); });
        return v;
    }
}
