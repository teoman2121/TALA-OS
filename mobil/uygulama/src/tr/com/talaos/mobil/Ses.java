package tr.com.talaos.mobil;

/** Asistanın kulağı (whisper.cpp) ve ağzı (Türkçe ses, ONNX): jni-asistan/ses.cpp */
final class Ses {
    static { System.loadLibrary("onnxruntime"); System.loadLibrary("tala_ses"); }
    private Ses() {}
    static native long kulakAc(String yol);
    static native byte[] duy(long h, float[] pcm, int is);
    static native void kulakKapat(long h);
    static native long agizAc(int fd, long yer, long boy, int is);
    static native short[] soyle(long h, byte[] metin);
    static native void agizKapat(long h);
}
