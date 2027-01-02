package tr.com.talaos.mobil;

/** Asistanın yanıt üreten yanı (llama.cpp): jni-asistan/beyin.cpp. Yalnızca :asistan sürecinde yüklenir. */
final class Beyin {
    static { System.loadLibrary("tala_beyin"); }
    private Beyin() {}
    interface Geri { boolean parca(byte[] b); }
    static native long ac(String yol, int is, boolean genis);
    static native int sor(long h, byte[] istem, int enCok, Geri g);
    /** sürmekte olan hazırlığı keser (true) ya da yeniden izin verir (false) */
    static native void dur(boolean d);
    /** her soruda aynı olan başlangıcı önceden hesaplar; dosya varsa oradan okur, yarımsa kaldığı yerden sürer. false: kesildi */
    static native boolean isit(long h, byte[] bas, String dosya);
    static native void kapat(long h);
}
