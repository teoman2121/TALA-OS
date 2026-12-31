/* Linux ustunde calisirken os.c'nin bekledigi UEFI hizmetleri: hepsi konaga (konak.h) gider.
 * Bulunmayan protokoller hata doner; TALA'nin UEFI yolu bunu zaten "aygit yok" sayar. */
static STATUS tk_yok(void) { return EFI_ERR(14); } /* bulunamadi */
static STATUS tk_ayir(u32 t, UINTN n, void **p) { (void)t; return (*p = k_ayir(n)) ? 0 : EFI_ERR(9); }
static STATUS tk_birak(void *p) { k_birak(p); return 0; }
static STATUS tk_bekle(UINTN us) { k_bekle((unsigned)us); return 0; }
static STATUS tk_tamam(void) { return 0; }
static STATUS tk_uyu(UINTN n, void **ev, UINTN *i) { (void)n; (void)ev; *i = 0; k_uyu(10000); return 0; }
static STATUS tk_saat(TIME *t, void *c) {
    int v[6];
    (void)c;
    k_saat(v);
    t->year = (u16)v[0]; t->month = (u8)v[1]; t->day = (u8)v[2]; t->hour = (u8)v[3]; t->minute = (u8)v[4]; t->second = (u8)v[5];
    return 0;
}
static void tk_guc(u32 tur, STATUS s, UINTN n, void *v) { (void)s; (void)n; (void)v; k_guc((int)tur); }

/* ekran: yalnizca Blt (bicim 3); degisen kutular konaga kopyalanir */
static GOPINFO tk_info;
static GOPMODE tk_mode = {0, 0, &tk_info, sizeof(GOPINFO), 0, 0};
static STATUS tk_mod_sor(GOP *g, u32 i, UINTN *sz, GOPINFO **out) {
    int w, h;
    (void)g;
    if (!k_mod((int)i, &w, &h) || !(*out = k_ayir(sizeof(GOPINFO)))) return EFI_ERR(2);
    **out = (GOPINFO){0, (u32)w, (u32)h, 3, 0, 0, 0, 0, (u32)w};
    *sz = sizeof(GOPINFO);
    return 0;
}
static void tk_mod_oku(void) {
    int w = 0, h = 0;
    tk_mode.max = 0;
    while (k_mod((int)tk_mode.max, &w, &h)) tk_mode.max++;
    tk_mode.mode = (u32)k_mod_simdiki();
    k_mod((int)tk_mode.mode, &w, &h);
    tk_info = (GOPINFO){0, (u32)w, (u32)h, 3, 0, 0, 0, 0, (u32)w};
}
static STATUS tk_mod_sec(GOP *g, u32 i) {
    (void)g;
    if (!k_mod_sec((int)i)) return EFI_ERR(7);
    tk_mod_oku();
    return 0;
}
static STATUS tk_blt(GOP *g, u32 *b, u32 op, UINTN sx, UINTN sy, UINTN dx, UINTN dy, UINTN w, UINTN h, UINTN adim) {
    (void)g; (void)op;
    int p = (int)(adim ? adim / 4 : w);
    k_yaz(b + sy * (UINTN)p + sx, p, (int)dx, (int)dy, (int)w, (int)h);
    return 0;
}
static GOP tk_gop = {tk_mod_sor, tk_mod_sec, tk_blt, &tk_mode};
static STATUS tk_bul(GUID *g, void *r, void **out) {
    (void)r;
    if (g != &G_GOP) return tk_yok();
    tk_mod_oku();
    *out = &tk_gop;
    return 0;
}

static CH tk_satici[64];
static BOOT tk_bs;
static RUNTIME tk_rt;
static SYSTAB tk_st;
STATUS efi_main(HANDLE image, SYSTAB *st);
void tala_basla(void) {
    char ad[64];
    tk_bs.GetMemoryMap = (void *)tk_yok;
    tk_bs.AllocatePool = tk_ayir;
    tk_bs.FreePool = tk_birak;
    tk_bs.CreateEvent = (void *)tk_tamam;
    tk_bs.SetTimer = (void *)tk_tamam;
    tk_bs.WaitForEvent = tk_uyu;
    tk_bs.SignalEvent = (void *)tk_tamam;
    tk_bs.HandleProtocol = (void *)tk_yok;
    tk_bs.Stall = tk_bekle;
    tk_bs.SetWatchdogTimer = (void *)tk_tamam;
    tk_bs.ConnectController = (void *)tk_yok;
    tk_bs.LocateHandleBuffer = (void *)tk_yok;
    tk_bs.LocateProtocol = tk_bul;
    tk_rt.GetTime = tk_saat;
    tk_rt.GetVariable = (void *)tk_yok;
    tk_rt.SetVariable = (void *)tk_yok;
    tk_rt.ResetSystem = tk_guc;
    k_cekirdek(ad, 64);
    sfrom(tk_satici, ad, 64);
    tk_st.vendor = tk_satici;
    tk_st.rt = &tk_rt;
    tk_st.bs = &tk_bs;
    efi_main(NULL, &tk_st);
}
