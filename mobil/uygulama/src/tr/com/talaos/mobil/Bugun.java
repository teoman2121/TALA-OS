package tr.com.talaos.mobil;

import android.view.*;
import android.widget.*;

/** İlk sayfanın solundaki Bugün görünümü: arama ve araç takımları */
final class Bugun extends ScrollView {
    private final Ev ev;
    private final LinearLayout l;
    Bugun(Ev ev) { super(ev); this.ev = ev; setVerticalScrollBarEnabled(false); setClipToPadding(false); l = Ui.dikey(ev); addView(l); }
    void paylar() { setPadding(0, ev.ustPay + Ui.dp(8), 0, ev.altPay + Ui.dp(40)); }
    void doldur() {
        l.removeAllViews();
        Ui.ic(l, 20, 0, 20, 0);
        LinearLayout a = Ui.yatay(ev);
        a.setBackground(Ui.kutu(0x3DFFFFFF, 10));
        a.addView(Ui.simge(ev, "search", 17, 0xB3EBEBF5), Ui.lp(20, 20, 8, 0, 5, 0));
        a.addView(Ui.yazi(ev, Dil.c("Ara"), 17, Ui.R, 0xB3EBEBF5));
        a.setContentDescription(Dil.c("Ara"));
        a.setOnClickListener(v -> ev.spot.ac());
        l.addView(a, Ui.lp(-1, 40, 0, 0, 0, 20));
        LinearLayout i = Ui.yatay(ev);
        i.addView(arac("hava", 2), Ui.lp(0, 158, 1));
        LinearLayout.LayoutParams p = Ui.lp(0, 158, 1);
        p.setMarginStart(Ui.dp(20));
        i.addView(arac("pil", 2), p);
        l.addView(i, Ui.lp(-1, -2, 0, 0, 0, 20));
        for (String t : new String[]{"takvim", "animsatici", "notlar"}) l.addView(arac(t, 4), Ui.lp(-1, 158, 0, 0, 0, 20));
    }
    private View arac(String t, int en) { Arac a = new Arac(ev, t, en, null, 60, false); a.setOnClickListener(v -> ev.aracAc(a)); return a; }
}
