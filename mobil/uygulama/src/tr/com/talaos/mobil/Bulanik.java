package tr.com.talaos.mobil;

import android.graphics.RenderEffect;
import android.graphics.Shader;
import android.os.Build;
import android.view.View;

/** Gerçek arka plan bulanıklığı (Android 12 ve üstü); eskilerde yalnızca karartma kalır */
final class Bulanik {
    private static final int ADIM = 3; /* piksel: her karede yeni efekt üretmemek için */
    private Bulanik() {}
    static void yap(View v, float yaricap) {
        if (Build.VERSION.SDK_INT < 31) return;
        int n = Math.round(yaricap / ADIM);
        Object o = v.getTag(R.id.bulanik);
        if (o instanceof Integer ? (int) o == n : n == 0) return;
        v.setTag(R.id.bulanik, n);
        v.setRenderEffect(n <= 0 ? null : RenderEffect.createBlurEffect(n * ADIM, n * ADIM, Shader.TileMode.CLAMP));
    }
}
