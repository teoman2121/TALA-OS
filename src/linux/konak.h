/* TALA masaustu (os.c) ile Linux ana programi (konak) arasindaki kopru.
 * Iki taraf ayri derlenir: os.c sistem basliklarini, konak TALA'nin ic adlarini gormez.
 * Metinler ve yollar UTF-8'dir. */
#ifndef TALA_KONAK_H
#define TALA_KONAK_H

typedef unsigned long long k64;

/* ---- olaylar: konak biriktirir, TALA ana dongude okur ---- */
enum {
    KO_YOK,
    KO_TUS,      /* a: UEFI tarama kodu, b: harf, c: US harfi, d: KM_* */
    KO_FARE,     /* x, y: 0..1 mutlak konum */
    KO_FARE_G,   /* x, y: goreli hareket (piksel) */
    KO_DUGME,    /* a: 1 sol 2 sag 3 orta 4 geri 5 ileri, b: basili */
    KO_TEKER,    /* x, y: kaydirma, a, b: adim (120 = bir tik), c: kaynak */
    KO_PENCERE,  /* id: yeni pencere */
    KO_KAPANDI,  /* id: pencere gitti */
    KO_HASAR,    /* id: icerik degisti */
    KO_BASLIK,   /* id: ad degisti */
    KO_BOYUT,    /* id: uygulama a x b boyuna gecti */
    KO_TASI,     /* id: baslik cubugundan suruklemek istiyor */
    KO_KENAR,    /* id: a kenarlarindan boyutlandirmak istiyor (KK_*) */
    KO_BUYUT,    /* id: a 1 buyut, 0 eski boy */
    KO_KUCULT,   /* id */
    KO_TAM,      /* id: a 1 tam ekran */
    KO_ODAK,     /* id: one gelmek istiyor */
    KO_KATMAN,   /* a, b, c, d: ekranda acilir pencere degisen kutu */
    KO_IMLEC,    /* imlec bicimi degisti */
    KO_AC,       /* metin: acilacak yol ya da adres */
    KO_BILDIRIM, /* metin: baslik\ngovde */
    KO_PANO,     /* pano baska bir uygulamadan degisti */
    KO_BITTI,    /* id: k_baslat'taki numara, a: cikis kodu */
    KO_EKRAN,    /* ekran modlari degisti */
    KO_BIRAK     /* degistirici tuslarin hepsi birakildi */
};
enum { KM_SHIFT = 1, KM_CTRL = 2, KM_ALT = 4, KM_CMD = 8 };
enum { KK_UST = 1, KK_ALT = 2, KK_SOL = 4, KK_SAG = 8 };
typedef struct { int tur, id, a, b, c, d; double x, y; } KOlay; /* KO_TUS: x = 1 basili tutulan tusun tekrari */
int k_olay(KOlay *o);              /* 0: olay kalmadi */
const char *k_metin(void);         /* son olayin metni */

/* ---- zaman ve guc ---- */
k64 k_us(void);
void k_bekle(unsigned us);         /* olaylari isleyerek bekler */
void k_uyu(unsigned us);           /* olay gelince erken doner */
void k_kare_bekle(k64 t0);         /* ekran sonraki kareye hazir olana kadar */
void k_saat(int t[6]);             /* UTC: yil ay gun saat dakika saniye */
void k_guc(int ne);                /* 0 yeniden baslat, 1 aygit yazilimi ayarlari, 2 kapat */

/* ---- sistem bilgisi ---- */
void *k_ayir(k64 n);
void k_birak(void *p);
int k_bellek_mb(void);
int k_bos_mb(void);
void k_islemci(char *out, int cap);
void k_cekirdek(char *out, int cap);
int k_usb(int i, char *out, int cap);               /* 0: bitti */
int k_saklama(void);                                /* 1: dosyalar diskte; 0: gecici bellekte */
typedef struct { char ad[32], mac[20], ip[48]; int kablo, kablosuz; } KAg;
int k_ag(KAg *out, int max);

/* ---- cekirdekler ---- */
int k_cekirdek_sayisi(void);                        /* ayni anda calisacak serit sayisi (en cok 6) */
void k_paralel(void (*is)(int i), int n);           /* is(0..n-1); hepsi bitince doner */

/* ---- ekran ---- */
int k_mod(int i, int *w, int *h);                   /* 0: boyle bir mod yok */
int k_mod_simdiki(void);
int k_mod_sec(int i);
void k_yaz(const unsigned *px, int adim, int x, int y, int w, int h);

/* ---- dosyalar ---- */
typedef struct { char ad[256]; int dizin; k64 boy; int zaman[6]; } KDosya;
int k_dosya(const char *yol, KDosya *out);
long long k_oku(const char *yol, void *buf, k64 cap);
long long k_oku_son(const char *yol, void *buf, k64 cap); /* dosyanin sonu */
long long k_oku_yer(const char *yol, void *buf, k64 cap, k64 yer);
int k_kaydet(const char *yol, const void *veri, k64 n);
int k_kopya(const char *a, const char *b);
int k_tasi(const char *a, const char *b);
int k_sil(const char *yol);
int k_klasor(const char *yol);
void *k_liste(const char *yol);
int k_sonraki(void *l, KDosya *out);                /* 0: bitti (listeyi kapatir) */
void k_alan(const char *yol, k64 *toplam, k64 *bos);
const char *k_kok(void);                            /* TALA HD: kullanicinin klasoru */
const char *k_sys(void);                            /* \TALA\SYS */

/* ---- uygulama baslatma ---- */
void k_dil(const char *kod);                        /* baslatilan uygulamalarin dili */
int k_baslat_girdi(int no, const char *const *arg, const char *girdi); /* girdi programa borudan verilir (parola) */
int k_baslat(int no, const char *const *arg);       /* no: pencerelere verilecek uygulama numarasi */
int k_calisiyor(int no);
void k_bitir(int no);                               /* SIGTERM */

/* ---- ucbirim: komut kendi ucunda (pty) calisir ---- */
int k_uc_ac(int no, const char *dizin, const char *komut, int sut, int sat);
int k_uc_oku(int no, void *b, int n);               /* 0: simdilik yok; -1: kapandi */
void k_uc_yaz(int no, const void *b, int n);
void k_uc_boyut(int no, int sut, int sat);
void k_uc_kapat(int no);                            /* icindeki programlar da kapanir */

/* ---- surecler ve olcumler (Gorev Yoneticisi) ---- */
typedef struct {
    int pid, ust, sahip;           /* sahip: kullanici numarasi; 0 yonetici */
    int uyg;                       /* k_baslat numarasi; -1: sistem */
    int serit;                     /* is parcacigi sayisi */
    char durum;                    /* R S D T Z */
    char ad[64];
    k64 cpu;                       /* birikmis islemci suresi, us */
    k64 bellek;                    /* paylasilmayan bellek, bayt */
} KSurec;
int k_surecler(KSurec *out, int max);
typedef struct {
    int ncek;
    k64 cek[64][2];                /* cekirdek basina: toplam, bos (us) */
    k64 top, bos, sistem;          /* hepsinin toplami */
    k64 bel_top, bel_bos, bel_onbellek, takas_top, takas_dolu; /* bayt */
    k64 disk_oku, disk_yaz, ag_al, ag_ver; /* acilistan beri, bayt */
    double yuk;                    /* son 1 dakikanin ortalamasi */
} KOlcum;
void k_olc(KOlcum *o);
int k_sonlandir(int pid, int zorla);                /* 0: tamam; 1: izin yok; 2: surec yok */
int k_surec_uyg(int pid);

/* ---- Linux pencereleri ---- */
typedef struct {
    int w, h, min_w, min_h;
    int cerceve;                   /* 1: baslik cubugunu TALA cizer */
    int sabit;                     /* boyutu degismez */
    int ust;                       /* sahibi olan pencere (iletisim kutusu) */
    int uyg;                       /* k_baslat numarasi; -1: bilinmiyor */
    char baslik[192], sinif[96];
} KPencere;
enum { KD_ETKIN = 1, KD_BUYUK = 2, KD_TAM = 4, KD_GIZLI = 8 };
int k_pencere(int id, KPencere *out);
/* icerigi mem'e (w x h, ust y0 satir bosluk) isler; kutu: degisen yer. tam: yalnizca degiseni degil hepsini */
int k_ciz(int id, unsigned *mem, int w, int h, int y0, int tam, int kutu[4]);
/* acilir pencereler: id'ninkiler (ox, oy pencerenin ekrandaki yeri); id 0: X11 menuleri */
void k_katman_ciz(int id, unsigned *px, int adim, const int kirp[4], int ox, int oy);
int k_katman_var(int id, int x, int y);             /* id 0: ekran konumu; aksi halde pencereye gore */
void k_boyut(int id, int w, int h);
void k_konum(int id, int x, int y);
void k_durum(int id, int bayrak);
void k_kapat(int id);
void k_zorla(int id);
void k_unut(int id);               /* TALA penceresi kalkti */
void k_alan_bildir(int x, int y, int w, int h);     /* menulerin sigacagi alan */

/* ---- girdi yonlendirme ---- */
void k_klavye(int id);             /* tuslar bu pencereye gider; 0: TALA'ya */
void k_duzen(int kb);              /* 0 TR-Q, 1 US, 2 TR-F */
void k_tekrar(int hiz, int ms);    /* basili tutulan tus: saniyede kac kez, kac ms sonra */
void k_ustunde(int id, int x, int y); /* imlec bu pencerenin (ya da acilir penceresinin) ustunde; 0: degil */
void k_dugme(int b, int basili);
void k_kisayol(int id, int tus, int mod);           /* menuden: Linux girdi kodu ve KM_* */
void k_teker(const KOlay *o, int ters);
void k_menuleri_kapat(void);
int k_surukleniyor(void);          /* bir uygulamadan oge surukleniyor */
int k_uyanik(void);                /* video vb.: ekran koruyucu ve uyku beklesin */
const unsigned *k_imlec(int *w, int *h, int *hx, int *hy, int *tur); /* NULL: TALA cizer (tur: CUR_*) */

/* ---- pano, tema, ses ---- */
void k_pano_yaz(const char *s);
const char *k_pano_oku(void);
void k_tema(int koyu, unsigned vurgu);
int k_ses_karti(char *out, int cap); /* 0: ses aygiti yok */

/* os.c'nin girisi */
void tala_basla(void);

#endif
