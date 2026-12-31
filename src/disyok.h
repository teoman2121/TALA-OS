/* Linux katmani calismiyorken (hafif kip): tarayici ve AppImage neden acilmiyor, anlatilir */
static const CH *linux_neden = u"Tarayıcı ve AppImage uygulamaları TALA-OS'un Linux katmanında çalışır; bu açılışta o katman yüklenmedi.";

static void linux_yok(int ic, const CH *ad) { alert(ic, ad, linux_neden, u"Tamam", NULL, NULL, NULL); }
static void tarayici_ac(const CH *arg) { (void)arg; linux_yok(IC_BROWSER, u"Tarayıcı açılamıyor"); }
static void appimage_ac(const CH *path) { linux_yok(IC_APPIMAGE, path_name(path)); }
static void uyg_ac(int app, const CH *arg) { (void)app; tarayici_ac(arg); }
