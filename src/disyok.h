/* Linux katmani calismiyorken (hafif kip): tarayici ve AppImage neden acilmiyor, anlatilir */
static CH linux_neden[300] = u"Tarayıcı, Uygulama Mağazası ve AppImage'lar TALA-OS'un Linux katmanında çalışır; bu açılışta o katman yüklenmedi.";

static void linux_yok(int ic, const CH *ad) { alert(ic, ad, linux_neden, u"Tamam", NULL, NULL, NULL); }
static void tarayici_ac(const CH *arg) { (void)arg; linux_yok(IC_BROWSER, u"Tarayıcı açılamıyor"); }
static void appimage_ac(const CH *path) { linux_yok(IC_APPIMAGE, path_name(path)); }
static void windows_ac(const CH *path) { linux_yok(IC_WINEXE, path_name(path)); }
static int uyg_sabit(int app) { (void)app; return 0; }
static void uyg_ac(int app, const CH *arg) {
    if (app == APP_STORE) linux_yok(IC_STORE, u"Uygulama Mağazası açılamıyor");
    else tarayici_ac(arg);
}
