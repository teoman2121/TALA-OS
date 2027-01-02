package tr.com.talaos.mobil;

/** Asistanın yanıt üreten yanı (llama.cpp): jni-asistan/beyin.cpp. Yalnızca :asistan sürecinde yüklenir. */
final class Beyin {
    static { System.loadLibrary("tala_beyin"); }
    private Beyin() {}
    interface Geri { boolean parca(byte[] b); }
    static native long ac(String yol, int is, boolean genis);
    static native int sor(long h, byte[] istem, int enCok, Geri g);
    static native void kapat(long h);
}
