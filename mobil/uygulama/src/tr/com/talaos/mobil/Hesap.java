package tr.com.talaos.mobil;

import android.content.*;
import android.graphics.drawable.*;
import android.view.*;
import android.widget.*;
import java.math.*;
import java.text.DecimalFormatSymbols;
import java.util.*;

/** Hesap Makinesi: temel ve bilimsel kip, geçmiş. İşlem çözücüyü Spotlight da kullanır. */
final class Hesap extends Ekran {
    private static final int RAKAM = 0xFF333336, YAN = 0xFF5C5C60, ISLEM = 0xFFFF9F0A;
    private String yazi = "";
    private boolean bitti, bilimsel = Ayar.acik("hesap_bilimsel", false), ikinci;
    private static boolean radyan = Ayar.acik("hesap_radyan", false);
    private TextView ust, alt, ac;
    private LinearLayout tuslar;
    private static final List<String> gecmis = new ArrayList<>();
    @Override String ad() { return ""; }
    @Override boolean koyuZemin() { return true; }
    @Override View kur() {
        solda.addView(Ui.simgeDugme(a, "list", ISLEM, "Geçmiş", this::gecmisAc), Ui.lp(44, 44, 8, 0, 0, 0));
        if (gecmis.isEmpty()) for (String s : Ayar.yerel.getString("hesap_gecmis", "").split("\n")) if (s.contains("=")) gecmis.add(s);
        LinearLayout l = Ui.dikey(a);
        LinearLayout e = Ui.dikey(a);
        e.setGravity(Gravity.BOTTOM);
        ust = Ui.yazi(a, "", 28, Ui.R, 0xFF8E8E93);
        alt = Ui.yazi(a, "0", 78, Ui.L, -1);
        for (TextView t : new TextView[]{ust, alt}) { t.setGravity(Gravity.END | Gravity.BOTTOM); t.setTextAlignment(View.TEXT_ALIGNMENT_GRAVITY); t.setMaxLines(1); t.setTextDirection(View.TEXT_DIRECTION_LTR); }
        ust.setEllipsize(android.text.TextUtils.TruncateAt.START);
        alt.setAutoSizeTextTypeUniformWithConfiguration(30, 78, 2, android.util.TypedValue.COMPLEX_UNIT_SP);
        alt.setOnLongClickListener(v -> {
            ClipboardManager p = a.getSystemService(ClipboardManager.class);
            Menu.ac(a, alt, new Menu.S("Kopyala", "copy", () -> { p.setPrimaryClip(ClipData.newPlainText("", alt.getText())); Ui.kisa(a, "Kopyalandı"); }), new Menu.S("Yapıştır", "clipboard", () -> { CharSequence s = p.getPrimaryClip() == null ? null : p.getPrimaryClip().getItemAt(0).coerceToText(a); String y = s == null ? "" : ham(s.toString()); if (y.matches("-?\\d+(\\.\\d+)?")) { yazi = y; bitti = false; yenile(); } }));
            return true;
        });
        e.addView(ust, Ui.lp(-1, -2, 0, 0, 0, 2));
        e.addView(alt, Ui.lp(-1, 96));
        Ui.ic(e, 22, 0, 22, 8);
        l.addView(e, Ui.lp(-1, 0, 1));
        tuslar = Ui.dikey(a);
        tuslar.setLayoutDirection(View.LAYOUT_DIRECTION_LTR);
        Ui.ic(tuslar, 10, 0, 10, 14);
        l.addView(tuslar);
        tusKur();
        yenile();
        return l;
    }
    private void tusKur() {
        tuslar.removeAllViews();
        float en = Math.min(a.getResources().getDisplayMetrics().widthPixels / Ui.yogunluk, 440) - 20, d = en / 4;
        if (bilimsel) {
            String[][] b = {{"(", ")", "x²", "x³", "xʸ"}, {ikinci ? "sin⁻¹" : "sin", ikinci ? "cos⁻¹" : "cos", ikinci ? "tan⁻¹" : "tan", ikinci ? "eˣ" : "ln", ikinci ? "10ˣ" : "log"}, {"2ⁿᵈ", "√", "¹⁄ₓ", "x!", "π"}, {radyan ? "Deg" : "Rad", "∛", "e", "EE", "Rand"}};
            for (String[] s : b) { LinearLayout r = Ui.yatay(a); for (String k : s) r.addView(tus(k, 17.5f, k.equals("2ⁿᵈ") && ikinci ? 0xFFA5A5AA : 0xFF212123, 24), pay(4)); tuslar.addView(r, Ui.lp(-1, 46)); }
        }
        float h = bilimsel ? d * 0.74f : d;
        String[][] t = {{"AC", "±", "%", "÷"}, {"7", "8", "9", "×"}, {"4", "5", "6", "−"}, {"1", "2", "3", "+"}, {"kip", "0", ",", "="}};
        for (int i = 0; i < t.length; i++) { LinearLayout r = Ui.yatay(a); for (String k : t[i]) r.addView(tus(k, "÷×−+=".contains(k) ? 38 : i == 0 ? 30 : 34, "÷×−+=".contains(k) ? ISLEM : i == 0 ? YAN : RAKAM, 60), pay(6.5f)); tuslar.addView(r, Ui.lp(-1, h)); }
    }
    private static LinearLayout.LayoutParams pay(float b) { LinearLayout.LayoutParams p = Ui.lp(0, -1, 1); int m = Ui.dp(b); p.setMargins(m, m, m, m); return p; }
    private View tus(String k, float boy, int zemin, float r) {
        View v;
        if (k.equals("kip")) { v = Ui.simge(a, "hesap", 28, -1); v.setContentDescription(Dil.c("Hesap makinesi kipi")); }
        else { TextView x = Ui.ortala(Ui.yazi(a, k.equals(",") ? "" + ondalik() : k, boy, Ui.R, zemin == 0xFFA5A5AA ? 0xFF000000 : -1)); x.setTextSize(android.util.TypedValue.COMPLEX_UNIT_DIP, boy); v = x; if (k.equals("AC")) ac = x; }
        StateListDrawable d = new StateListDrawable(); /* basınca açılır, bırakınca yavaşça söner */
        d.addState(new int[]{android.R.attr.state_pressed}, Ui.kutu(Ui.karis(zemin, 0xFFFFFFFF, 0.38f), r));
        d.addState(new int[]{}, Ui.kutu(zemin, r));
        d.setExitFadeDuration(320);
        v.setBackground(d);
        v.setAccessibilityDelegate(new Ui.DugmeErisim());
        v.setOnClickListener(x -> { x.performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP); if (k.equals("kip")) kipMenu(x); else bas(k); });
        if (k.equals("AC")) v.setOnLongClickListener(x -> { yazi = ""; bitti = false; yenile(); return true; });
        return v;
    }
    private void kipMenu(View v) { Menu.ac(a, v, new Menu.S("Temel", "hesap", () -> kip(false)).secili(!bilimsel), new Menu.S("Bilimsel", "fx", () -> kip(true)).secili(bilimsel)); }
    private void kip(boolean b) { if (bilimsel == b) return; bilimsel = b; Ayar.acikYaz("hesap_bilimsel", b); tusKur(); yenile(); }
    private void gecmisAc() {
        Ui.koyuKur(() -> {
            LinearLayout l = Ui.dikey(a);
            Yaprak[] p = new Yaprak[1];
            if (gecmis.isEmpty()) l.addView(bos("clock", "Geçmiş Yok", null), Ui.lp(-1, 340));
            for (String s : gecmis) {
                String[] x = s.split("=", 2);
                LinearLayout o = Ui.dikey(a);
                Ui.ic(o, 20, 10, 20, 10);
                o.addView(Ui.tek(Ui.yazi(a, goster(x[0]), 15, Ui.R, 0x99EBEBF5)));
                o.addView(Ui.tek(Ui.yazi(a, goster(x[1]), 20, Ui.R, -1)), Ui.lp(-1, -2, 0, 3, 0, 0));
                o.setBackground(Ui.satirZemin(0));
                o.setOnClickListener(v -> { yazi = x[1]; bitti = true; yenile(); p[0].kapat(null); });
                l.addView(o);
                l.addView(Ui.cizgi(a), Ui.cizgiLp(20));
            }
            ScrollView s = new ScrollView(a);
            s.addView(l);
            p[0] = new Yaprak(a, null, "Geçmiş", gecmis.isEmpty() ? null : "Temizle", "Bitti", null, s, 0.62f).ac();
            if (!gecmis.isEmpty()) p[0].kapaninca = null;
            p[0].solIs = () -> { gecmis.clear(); Ayar.yerel.edit().remove("hesap_gecmis").apply(); };
        });
    }
    private static char ondalik() { return DecimalFormatSymbols.getInstance(Dil.yerel()).getDecimalSeparator(); }
    private static char binlik() { char c = DecimalFormatSymbols.getInstance(Dil.yerel()).getGroupingSeparator(); return c == ondalik() ? ' ' : c; }
    private static String ham(String s) { return s.trim().replace("" + binlik(), "").replace(ondalik(), '.').replace('−', '-').replace(" ", ""); }
    /** ekrana yazılışı: binlik ayraçlar ve yerel ondalık işareti */
    static String goster(String s) {
        StringBuilder b = new StringBuilder();
        for (int i = 0; i < s.length();) {
            if (!Character.isDigit(s.charAt(i))) { b.append(s.charAt(i) == '.' ? ondalik() : s.charAt(i) == '-' ? '−' : s.charAt(i)); i++; continue; }
            int j = i;
            while (j < s.length() && Character.isDigit(s.charAt(j))) j++;
            boolean kesir = i > 0 && s.charAt(i - 1) == '.';
            for (int k = i; k < j; k++) { b.append(s.charAt(k)); if (!kesir && (j - k - 1) % 3 == 0 && k < j - 1) b.append(binlik()); }
            i = j;
        }
        return b.toString();
    }
    private static boolean sonSayi(char c) { return Character.isDigit(c) || c == ')' || c == '%' || c == 'π' || c == 'e' || c == '!' || c == '.'; }
    private void ekle(String s) { if (yazi.length() < 160) yazi += s; }
    /** son sayının başladığı yer */
    private int sayiBasi() { int i = yazi.length(); while (i > 0 && (Character.isDigit(yazi.charAt(i - 1)) || yazi.charAt(i - 1) == '.')) i--; return i; }
    private void bas(String k) {
        char son = yazi.isEmpty() ? 0 : yazi.charAt(yazi.length() - 1);
        boolean rakam = k.length() == 1 && Character.isDigit(k.charAt(0));
        if (bitti && (rakam || k.equals(",") || k.equals("π") || k.equals("e") || k.equals("(") || k.startsWith("sin") || k.startsWith("cos") || k.startsWith("tan") || k.equals("ln") || k.equals("log") || k.equals("√") || k.equals("∛") || k.equals("Rand"))) { yazi = ""; son = 0; }
        boolean b = bitti;
        bitti = false;
        String carp = son != 0 && sonSayi(son) ? "×" : "";
        switch (k) {
            case "AC": if (yazi.isEmpty() || b) yazi = ""; else { yazi = yazi.replaceFirst("(sin|cos|tan|asin|acos|atan|ln|log|√|∛)\\($", "("); yazi = yazi.substring(0, yazi.length() - 1); } break;
            case "±": { int i = sayiBasi(); if (i == yazi.length()) { if (son != ')') ekle("-"); break; } if (i > 0 && yazi.charAt(i - 1) == '-' && (i == 1 || "÷×−+(^".indexOf(yazi.charAt(i - 2)) >= 0)) yazi = yazi.substring(0, i - 1) + yazi.substring(i); else yazi = yazi.substring(0, i) + "-" + yazi.substring(i); break; }
            case "=": {
                String s = coz(yazi);
                if (s != null) { gecmis.add(0, yazi + "=" + s); if (gecmis.size() > 40) gecmis.remove(40); Ayar.yerel.edit().putString("hesap_gecmis", String.join("\n", gecmis)).putString("hesap_son", goster(s)).apply(); ust.setText(goster(yazi)); ust.setVisibility(View.VISIBLE); yazi = s; bitti = true; alt.setText(goster(s)); ac.setText("AC"); return; }
                if (!yazi.isEmpty() && yazi.matches(".*[÷×−+^(].*")) { ust.setText(goster(yazi)); alt.setText(Dil.c("Hata")); yazi = ""; bitti = true; ac.setText("AC"); return; }
                break;
            }
            case ",": { int i = sayiBasi(); if (yazi.indexOf('.', i) < 0) ekle(i == yazi.length() ? carp + "0." : "."); break; }
            case "÷": case "×": case "+": case "−": if (yazi.isEmpty()) { if (k.equals("−")) ekle("-"); else ekle("0" + k); } else if (son == '(') { if (k.equals("−")) ekle("-"); } else if ("÷×−+^-".indexOf(son) >= 0) yazi = yazi.substring(0, yazi.length() - 1) + k; else ekle(k); break;
            case "%": if (sonSayi(son)) ekle("%"); break;
            case "(": ekle(carp + "("); break;
            case ")": if (yazi.chars().filter(c -> c == '(').count() > yazi.chars().filter(c -> c == ')').count() && sonSayi(son)) ekle(")"); break;
            case "x²": if (sonSayi(son)) ekle("^2"); break;
            case "x³": if (sonSayi(son)) ekle("^3"); break;
            case "xʸ": if (sonSayi(son)) ekle("^"); break;
            case "x!": if (sonSayi(son)) ekle("!"); break;
            case "EE": if (sonSayi(son)) ekle("×10^"); break;
            case "eˣ": ekle(carp + "e^"); break;
            case "10ˣ": ekle(carp + "10^"); break;
            case "¹⁄ₓ": if (!yazi.isEmpty()) yazi = "1÷(" + yazi + ")"; break;
            case "sin": case "cos": case "tan": case "ln": case "log": case "√": case "∛": ekle(carp + k + "("); break;
            case "sin⁻¹": ekle(carp + "asin("); break;
            case "cos⁻¹": ekle(carp + "acos("); break;
            case "tan⁻¹": ekle(carp + "atan("); break;
            case "π": case "e": ekle(carp + k); break;
            case "Rand": ekle(carp + new BigDecimal(Math.random()).setScale(9, RoundingMode.DOWN).toPlainString()); break;
            case "2ⁿᵈ": ikinci = !ikinci; tusKur(); break;
            case "Rad": case "Deg": radyan = !radyan; Ayar.acikYaz("hesap_radyan", radyan); tusKur(); break;
            default: if (sonSayi(son) && !Character.isDigit(son) && son != '.') ekle("×" + k); else { int i = sayiBasi(); if (yazi.length() - i == 1 && son == '0') yazi = yazi.substring(0, i) + k; else if (yazi.length() - i < 16) ekle(k); }
        }
        yenile();
    }
    private void yenile() {
        if (alt == null) return;
        alt.setText(yazi.isEmpty() ? "0" : goster(yazi));
        ust.setText("");
        ac.setText(yazi.isEmpty() || bitti ? "AC" : "⌫");
        ac.setContentDescription(Dil.c(yazi.isEmpty() || bitti ? "Tümünü temizle" : "Sil"));
    }

    /** Spotlight için: yalnızca dört işlemli ifadeler; işlem değilse ya da hatalıysa null */
    static String sonuc(String s) {
        String t = s.replace(" ", "").replace('x', '×').replace('*', '×').replace('/', '÷').replace(':', '÷').replace(ondalik(), '.');
        if (!t.matches("[-−+×÷%().\\d^]+") || !t.matches(".*\\d.*") || !t.substring(1).matches(".*[-−+×÷%^].*")) return null;
        String y = coz(t);
        return y == null ? null : goster(y);
    }
    private static String coz(String s) {
        try {
            int ek = (int) (s.chars().filter(c -> c == '(').count() - s.chars().filter(c -> c == ')').count()); /* eksik parantezler kapanır */
            StringBuilder b = new StringBuilder(s);
            for (int i = 0; i < ek; i++) b.append(')');
            Coz c = new Coz(b.toString().replace('−', '-'));
            if (c.s.isEmpty()) return null;
            BigDecimal v = c.toplam();
            if (c.i < c.s.length()) return null;
            v = v.round(new MathContext(12)).stripTrailingZeros();
            if (v.signum() == 0) return "0";
            return Math.abs(v.precision() - v.scale()) > 15 ? v.toString().replace("E+", "e") : v.toPlainString();
        } catch (ArithmeticException | IllegalStateException | NumberFormatException e) { return null; }
    }
    private static final class Coz {
        final String s;
        int i, derin;
        Coz(String s) { this.s = s; }
        private boolean gec(char c) { if (i < s.length() && s.charAt(i) == c) { i++; return true; } return false; }
        private static BigDecimal say(double d) { if (Double.isNaN(d) || Double.isInfinite(d)) throw new ArithmeticException(); return new BigDecimal(d, MathContext.DECIMAL64).setScale(15, RoundingMode.HALF_EVEN); }
        BigDecimal toplam() {
            BigDecimal v = carpim();
            for (;;) {
                boolean arti = gec('+');
                if (!arti && !gec('-')) return v;
                int b = i;
                BigDecimal y = carpim();
                if (s.substring(b, i).matches("[\\d.]+%")) y = v.multiply(y); /* 200+%10 = 220 */
                v = arti ? v.add(y) : v.subtract(y);
            }
        }
        BigDecimal carpim() {
            BigDecimal v = tek();
            for (;;) { if (gec('×')) v = v.multiply(tek(), MathContext.DECIMAL128); else if (gec('÷')) v = v.divide(tek(), MathContext.DECIMAL64); else return v; }
        }
        BigDecimal tek() {
            if (++derin > 200) throw new IllegalStateException();
            try {
                if (gec('-')) return tek().negate();
                if (gec('+')) return tek();
                BigDecimal v = deger();
                for (;;) {
                    if (gec('%')) v = v.movePointLeft(2);
                    else if (gec('!')) { int n = v.intValueExact(); if (n < 0 || n > 170) throw new ArithmeticException(); BigDecimal f = BigDecimal.ONE; for (int k = 2; k <= n; k++) f = f.multiply(BigDecimal.valueOf(k)); v = f; }
                    else if (gec('^')) { BigDecimal u = tek(); v = u.stripTrailingZeros().scale() <= 0 && u.abs().compareTo(BigDecimal.valueOf(999)) <= 0 ? (u.signum() < 0 ? BigDecimal.ONE.divide(v.pow(-u.intValueExact(), MathContext.DECIMAL128), MathContext.DECIMAL64) : v.pow(u.intValueExact(), MathContext.DECIMAL128)) : new BigDecimal(Math.pow(v.doubleValue(), u.doubleValue()), MathContext.DECIMAL64); }
                    else return v;
                }
            } finally { derin--; }
        }
        private static final String[] ISLEV = {"asin(", "acos(", "atan(", "sin(", "cos(", "tan(", "ln(", "log(", "√(", "∛("};
        private BigDecimal deger() {
            if (gec('π')) return new BigDecimal("3.14159265358979323846");
            if (gec('e')) return new BigDecimal("2.71828182845904523536");
            for (int k = 0; k < ISLEV.length; k++) if (s.startsWith(ISLEV[k], i)) {
                i += ISLEV[k].length();
                double x = toplam().doubleValue(), r = radyan ? x : Math.toRadians(x);
                if (!gec(')')) throw new IllegalStateException();
                switch (k) {
                    case 0: return say(radyan ? Math.asin(x) : Math.toDegrees(Math.asin(x)));
                    case 1: return say(radyan ? Math.acos(x) : Math.toDegrees(Math.acos(x)));
                    case 2: return say(radyan ? Math.atan(x) : Math.toDegrees(Math.atan(x)));
                    case 3: return say(Math.sin(r));
                    case 4: return say(Math.cos(r));
                    case 5: if (Math.abs(Math.cos(r)) < 1e-15) throw new ArithmeticException(); return say(Math.tan(r));
                    case 6: return say(Math.log(x));
                    case 7: return say(Math.log10(x));
                    case 8: return say(Math.sqrt(x));
                    default: return say(Math.cbrt(x));
                }
            }
            if (gec('(')) { BigDecimal v = toplam(); if (!gec(')')) throw new IllegalStateException(); return v; }
            int b = i;
            while (i < s.length() && (Character.isDigit(s.charAt(i)) || s.charAt(i) == '.')) i++;
            if (b == i) throw new IllegalStateException();
            BigDecimal v = new BigDecimal(s.substring(b, i));
            if (i < s.length() && s.charAt(i) == 'e' && i + 1 < s.length() && Character.isDigit(s.charAt(i + 1))) { int c = ++i; while (i < s.length() && Character.isDigit(s.charAt(i))) i++; v = v.scaleByPowerOfTen(Integer.parseInt(s.substring(c, i))); } /* 1,2e15 */
            return v;
        }
    }
}
