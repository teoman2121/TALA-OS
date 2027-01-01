package tr.com.talaos.mobil;

/** TALA-OS çekirdeğinin (C) telefonda kullanılan parçaları: android/jni/yerel.c */
final class Yerel {
    static { System.loadLibrary("tala"); }
    private Yerel() {}
    static native void duvar(int no, int[] px, int w, int h);
    static native void bulanik(int[] px, int w, int h, int gecis);
    static native void satYeni();
    static native byte[] satTahta();
    static native byte[] satHedef(int kare);
    static native boolean satOyna(int a, int b);
    static native void satRakip();
    static native void satGeri();
    static native String satDurum();
    static native byte[] satGecmis();
}
