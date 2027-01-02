// Sesli Asistan'in yanit ureten yani: llama.cpp ile GGUF model. Java karsiligi: Beyin.java
#include <jni.h>
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <string>
#include <vector>
#include "llama.h"
#pragma clang diagnostic ignored "-Wdeprecated-declarations"

namespace {
struct Beyin {
    llama_model *m = nullptr;
    llama_context *c = nullptr;
    llama_sampler *s = nullptr;
    std::vector<llama_token> bellek; // baglamda duran isaretler: degismeyen bas kisim yeniden hesaplanmaz
};
std::string metin(JNIEnv *e, jbyteArray a) {
    std::string s(e->GetArrayLength(a), 0);
    e->GetByteArrayRegion(a, 0, (jsize)s.size(), (jbyte *)&s[0]);
    return s;
}
std::atomic<bool> dur{false}; // asistan ekrandan cekildi: uzun hazirlik ilk firsatta kesilir
/** baglamin durumunu once yanina yazar, sonra yerine koyar: yazarken surec biterse eski dosya saglam kalir */
void sakla(Beyin *b, const std::string &yol) {
    std::string g = yol + ".yeni";
    if (llama_state_seq_save_file(b->c, g.c_str(), 0, b->bellek.data(), b->bellek.size()) > 0) std::rename(g.c_str(), yol.c_str()); else std::remove(g.c_str());
}
void birak(Beyin *b) {
    if (b->s) llama_sampler_free(b->s);
    if (b->c) llama_free(b->c);
    if (b->m) llama_model_free(b->m);
    delete b;
}
}
extern "C" JNIEXPORT jlong JNICALL Java_tr_com_talaos_mobil_Beyin_ac(JNIEnv *e, jclass, jstring yol, jint is, jboolean genis) {
    static bool hazir = false;
    if (!hazir) { llama_log_set([](ggml_log_level, const char *, void *) {}, nullptr); llama_backend_init(); hazir = true; }
    const char *y = e->GetStringUTFChars(yol, nullptr);
    Beyin *b = new Beyin;
    llama_model_params mp = llama_model_default_params();
    mp.n_gpu_layers = 0;
    /* genis bellekte agirliklar islemciye gore yeniden dizilir (hizli); dar bellekte dosyadan okunur, sistem gerekince geri alabilir */
    mp.load_mode = genis ? LLAMA_LOAD_MODE_NONE : LLAMA_LOAD_MODE_MMAP;
    mp.use_extra_bufts = genis;
    b->m = llama_model_load_from_file(y, mp);
    e->ReleaseStringUTFChars(yol, y);
    if (!b->m) { birak(b); return 0; }
    llama_context_params cp = llama_context_default_params();
    cp.n_ctx = 3072; /* yonerge ve son uc konusma buna sigar; her 1024 isaret 80 MB tutar */
    cp.n_batch = cp.n_ubatch = 256;
    cp.n_threads = cp.n_threads_batch = is;
    cp.type_k = cp.type_v = GGML_TYPE_Q8_0;
    cp.flash_attn_type = LLAMA_FLASH_ATTN_TYPE_ENABLED;
    b->c = llama_init_from_model(b->m, cp);
    if (!b->c) { birak(b); return 0; }
    b->s = llama_sampler_chain_init(llama_sampler_chain_default_params());
    llama_sampler_chain_add(b->s, llama_sampler_init_top_k(20));
    llama_sampler_chain_add(b->s, llama_sampler_init_top_p(0.9f, 1));
    llama_sampler_chain_add(b->s, llama_sampler_init_temp(0.3f));
    llama_sampler_chain_add(b->s, llama_sampler_init_dist(LLAMA_DEFAULT_SEED));
    return (jlong)b;
}
extern "C" JNIEXPORT void JNICALL Java_tr_com_talaos_mobil_Beyin_dur(JNIEnv *, jclass, jboolean d) { dur = d; }
/** her soruda ayni olan baslangici (yonerge) onceden hesaplar. Dosya varsa oradan okur; yarim kalmissa kaldigi yerden surer. false: kesildi */
extern "C" JNIEXPORT jboolean JNICALL Java_tr_com_talaos_mobil_Beyin_isit(JNIEnv *e, jclass, jlong h, jbyteArray bas, jstring dosya) {
    Beyin *b = (Beyin *)h;
    std::string s = metin(e, bas);
    std::vector<llama_token> t(s.size() + 8), o(llama_n_ctx(b->c));
    int n = llama_tokenize(llama_model_get_vocab(b->m), s.data(), (int)s.size(), t.data(), (int)t.size(), false, true);
    if (n <= 1 || n + 64 > (int)llama_n_ctx(b->c)) return false;
    t.resize(n - 1); /* son isaret, ardindan gelen metinle birlesip degisebilir */
    const char *d = e->GetStringUTFChars(dosya, nullptr);
    std::string yol(d);
    e->ReleaseStringUTFChars(dosya, d);
    size_t k = 0;
    llama_memory_t bl = llama_get_memory(b->c);
    if (!llama_state_seq_load_file(b->c, yol.c_str(), 0, o.data(), o.size(), &k) || k > t.size() || !std::equal(o.begin(), o.begin() + k, t.begin())) { llama_memory_clear(bl, true); k = 0; }
    b->bellek.assign(t.begin(), t.begin() + k);
    if (k == t.size()) return true;
    while (b->bellek.size() < t.size() && !dur) {
        size_t i = b->bellek.size(), n = std::min<size_t>(32, t.size() - i); /* kucuk adim: asistan kapaninca en cok bir saniyede durur */
        if (llama_decode(b->c, llama_batch_get_one(t.data() + i, (int)n))) { llama_memory_clear(bl, true); b->bellek.clear(); return false; }
        b->bellek.insert(b->bellek.end(), t.begin() + i, t.begin() + i + n);
    }
    if (b->bellek.size() > k) sakla(b, yol);
    return b->bellek.size() == t.size();
}
/** istem: ChatML metni. Parcalar g.parca(byte[]) ile gelir; false donerse durur. Sonuc: 0 tamam, 1 durduruldu, <0 hata */
extern "C" JNIEXPORT jint JNICALL Java_tr_com_talaos_mobil_Beyin_sor(JNIEnv *e, jclass, jlong h, jbyteArray istem, jint enCok, jobject g) {
    Beyin *b = (Beyin *)h;
    const llama_vocab *v = llama_model_get_vocab(b->m);
    std::string s = metin(e, istem);
    std::vector<llama_token> t(s.size() + 8);
    int n = llama_tokenize(v, s.data(), (int)s.size(), t.data(), (int)t.size(), false, true);
    if (n <= 0 || n + enCok > (int)llama_n_ctx(b->c)) return -1;
    t.resize(n);
    size_t ortak = 0;
    while (ortak < b->bellek.size() && ortak + 1 < t.size() && b->bellek[ortak] == t[ortak]) ortak++;
    llama_memory_t bl = llama_get_memory(b->c);
    if (!llama_memory_seq_rm(bl, 0, (llama_pos)ortak, -1)) { llama_memory_clear(bl, true); ortak = 0; }
    b->bellek.resize(ortak);
    jmethodID parca = e->GetMethodID(e->GetObjectClass(g), "parca", "([B)Z");
    auto sur = [&](const char *p, int k) {
        jbyteArray a = e->NewByteArray(k);
        e->SetByteArrayRegion(a, 0, k, (const jbyte *)p);
        bool d = e->CallBooleanMethod(g, parca, a);
        e->DeleteLocalRef(a);
        return d && !e->ExceptionCheck();
    };
    for (size_t i = ortak; i < t.size();) {
        int k = (int)std::min<size_t>(256, t.size() - i);
        if (llama_decode(b->c, llama_batch_get_one(t.data() + i, k))) { llama_memory_clear(bl, true); b->bellek.clear(); return -2; }
        b->bellek.insert(b->bellek.end(), t.begin() + i, t.begin() + i + k);
        i += k;
        if (!sur("", 0)) return 1; /* uzun okumada da durdurulabilsin */
    }
    llama_sampler_reset(b->s);
    for (int i = 0; i < enCok; i++) {
        llama_token y = llama_sampler_sample(b->s, b->c, -1);
        if (llama_vocab_is_eog(v, y)) return 0;
        char p[256];
        int k = llama_token_to_piece(v, y, p, sizeof p, 0, false);
        if (k > 0 && !sur(p, k)) return 1;
        if (llama_decode(b->c, llama_batch_get_one(&y, 1))) { llama_memory_clear(bl, true); b->bellek.clear(); return -2; }
        b->bellek.push_back(y);
    }
    return 0;
}
extern "C" JNIEXPORT void JNICALL Java_tr_com_talaos_mobil_Beyin_kapat(JNIEnv *, jclass, jlong h) { if (h) birak((Beyin *)h); }
