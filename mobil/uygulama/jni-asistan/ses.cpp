// Sesli Asistan'in kulagi ve agzi: whisper.cpp ile konusma tanima, Piper sesi (ONNX) ile Turkce seslendirme. Java karsiligi: Ses.java
#include <jni.h>
#include <sys/mman.h>
#include <unistd.h>
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "onnxruntime_cxx_api.h"
#include "turkce.h"
#include "whisper.h"

namespace {
std::string metin(JNIEnv *e, jbyteArray a) {
    std::string s(e->GetArrayLength(a), 0);
    e->GetByteArrayRegion(a, 0, (jsize)s.size(), (jbyte *)&s[0]);
    return s;
}
jbyteArray bayt(JNIEnv *e, const std::string &s) {
    jbyteArray a = e->NewByteArray((jsize)s.size());
    e->SetByteArrayRegion(a, 0, (jsize)s.size(), (const jbyte *)s.data());
    return a;
}
Ort::Env &ortam() { static Ort::Env o(ORT_LOGGING_LEVEL_ERROR, "tala"); return o; }
}
extern "C" JNIEXPORT jlong JNICALL Java_tr_com_talaos_mobil_Ses_kulakAc(JNIEnv *e, jclass, jstring yol) {
    whisper_log_set([](ggml_log_level, const char *, void *) {}, nullptr);
    whisper_context_params p = whisper_context_default_params();
    p.use_gpu = false;
    const char *y = e->GetStringUTFChars(yol, nullptr);
    whisper_context *c = whisper_init_from_file_with_params(y, p);
    e->ReleaseStringUTFChars(yol, y);
    return (jlong)c;
}
/** pcm: 16 kHz, tek kanal, -1..1 */
extern "C" JNIEXPORT jbyteArray JNICALL Java_tr_com_talaos_mobil_Ses_duy(JNIEnv *e, jclass, jlong h, jfloatArray pcm, jint is) {
    whisper_context *c = (whisper_context *)h;
    std::vector<float> d(e->GetArrayLength(pcm));
    e->GetFloatArrayRegion(pcm, 0, (jsize)d.size(), d.data());
    if (d.size() < 17600) d.resize(17600, 0.f); /* en az bir saniye ister */
    whisper_full_params p = whisper_full_default_params(WHISPER_SAMPLING_GREEDY);
    p.language = "tr";
    p.n_threads = is;
    p.no_timestamps = true;
    p.no_context = true;
    p.suppress_nst = true;
    p.print_progress = p.print_realtime = p.print_timestamps = p.print_special = false;
    /* pencere 30 sn'dir; kisa kayitta kalan sessizlik hesaplanmaz */
    p.audio_ctx = std::min(1500, (int)(d.size() / 320) + 128);
    std::string s;
    if (whisper_full(c, p, d.data(), (int)d.size()) == 0)
        for (int i = 0; i < whisper_full_n_segments(c); i++) s += whisper_full_get_segment_text(c, i);
    return bayt(e, s);
}
extern "C" JNIEXPORT void JNICALL Java_tr_com_talaos_mobil_Ses_kulakKapat(JNIEnv *, jclass, jlong h) { if (h) whisper_free((whisper_context *)h); }

/** ses dosyasi APK'nin icinde sikistirilmadan durur: fd + yer + boy */
extern "C" JNIEXPORT jlong JNICALL Java_tr_com_talaos_mobil_Ses_agizAc(JNIEnv *, jclass, jint fd, jlong yer, jlong boy, jint is) {
    long say = sysconf(_SC_PAGESIZE);
    off_t bas = (off_t)(yer / say * say);
    size_t n = (size_t)(boy + (yer - bas));
    void *p = mmap(nullptr, n, PROT_READ, MAP_PRIVATE, fd, bas);
    if (p == MAP_FAILED) return 0;
    Ort::Session *s = nullptr;
    try {
        Ort::SessionOptions o;
        o.SetIntraOpNumThreads(is);
        o.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_EXTENDED);
        s = new Ort::Session(ortam(), (char *)p + (yer - bas), (size_t)boy, o);
    } catch (const Ort::Exception &) { }
    munmap(p, n);
    return (jlong)s;
}
/** tek cumle; sonuc 22050 Hz, 16 bit */
extern "C" JNIEXPORT jshortArray JNICALL Java_tr_com_talaos_mobil_Ses_soyle(JNIEnv *e, jclass, jlong h, jbyteArray m) {
    try {
        std::vector<int64_t> id = turkce::isaretler(turkce::okunus(metin(e, m)));
        int64_t boy[] = {1, (int64_t)id.size()}, bir[] = {1}, uc[] = {3}, n = (int64_t)id.size();
        float o[] = {0.5f, 1.0f, 0.333f};
        Ort::MemoryInfo b = Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault);
        Ort::Value g[] = {Ort::Value::CreateTensor<int64_t>(b, id.data(), id.size(), boy, 2), Ort::Value::CreateTensor<int64_t>(b, &n, 1, bir, 1), Ort::Value::CreateTensor<float>(b, o, 3, uc, 1)};
        const char *ad[] = {"input", "input_lengths", "scales"}, *cik[] = {"output"};
        auto r = ((Ort::Session *)h)->Run(Ort::RunOptions{nullptr}, ad, g, 3, cik, 1);
        const float *f = r[0].GetTensorData<float>();
        size_t k = r[0].GetTensorTypeAndShapeInfo().GetElementCount();
        float en = 0.01f;
        for (size_t i = 0; i < k; i++) en = std::max(en, std::fabs(f[i]));
        std::vector<jshort> y(k);
        for (size_t i = 0; i < k; i++) y[i] = (jshort)(f[i] / en * 31000);
        jshortArray a = e->NewShortArray((jsize)k);
        e->SetShortArrayRegion(a, 0, (jsize)k, y.data());
        return a;
    } catch (const Ort::Exception &) { return nullptr; }
}
extern "C" JNIEXPORT void JNICALL Java_tr_com_talaos_mobil_Ses_agizKapat(JNIEnv *, jclass, jlong h) { delete (Ort::Session *)h; }
