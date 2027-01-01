package tr.com.talaos.mobil;

import android.graphics.Bitmap;
import android.graphics.RectF;

/** Pencerenin içinden büyüdüğü ve geri küçüldüğü yer: ikon ya da araç takımı */
interface Kaynak {
    /** ekrandaki yeri (üst katların küçülmesi sayılmaz); görünmüyorsa false */
    boolean yer(RectF r);
    float kose();
    /** köşeleri kesilmemiş tam resim */
    Bitmap resim();
    /** geçiş sürerken yerinde görünmez */
    void gizle(boolean v);
}
