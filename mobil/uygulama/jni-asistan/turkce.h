// Turkce metni ses isaretlerine cevirir. Turkce yazildigi gibi okundugundan sozluk gerekmez: hece yapisi, unlu uyumu,
// yumusak g ve vurgu kurallari yeter. Isaretler tr_TR-dfki sesinin bekledigi IPA harfleridir.
#pragma once
#include <cstdint>
#include <string>
#include <unordered_set>
#include <vector>

namespace turkce {
using S = std::u32string;
inline S ac(const std::string &s) {
    S r;
    for (size_t i = 0; i < s.size();) {
        unsigned char c = (unsigned char)s[i];
        int n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
        char32_t k = n == 1 ? c : c & (0xFF >> (n + 1));
        for (int j = 1; j < n && i + j < s.size(); j++) k = k << 6 | (s[i + j] & 0x3F);
        r += k;
        i += n;
    }
    return r;
}
inline bool iceriyor(const S &k, char32_t c) { return k.find(c) != S::npos; }
inline bool unlu(char32_t c) { return c && iceriyor(U"aeıioöuü", c); }
inline bool ince(char32_t c) { return iceriyor(U"eiöü", c); }
inline char32_t kucuk(char32_t c) {
    if (c == U'I') return U'ı';
    if (c == U'İ') return U'i';
    if (c < 128) return c >= 'A' && c <= 'Z' ? c + 32 : c;
    switch (c) { case U'Ç': return U'ç'; case U'Ğ': return U'ğ'; case U'Ö': return U'ö'; case U'Ş': return U'ş'; case U'Ü': return U'ü';
        case U'Â': case U'â': case U'á': case U'à': case U'ä': return U'a'; case U'Î': case U'î': case U'í': return U'i'; case U'Û': case U'û': case U'ú': return U'u'; case U'é': case U'è': return U'e'; case U'ñ': return U'n'; case U'ó': case U'ô': return U'o'; default: return c; }
}
inline bool harf(char32_t c) { return (c >= 'a' && c <= 'z') || iceriyor(U"çğıöşü", c); }
inline bool buyuk(char32_t c) { return (c >= 'A' && c <= 'Z') || iceriyor(U"ÇĞİÖŞÜ", c); }

/** 0..999.999.999.999 */
inline void sayi(uint64_t n, std::vector<S> &w) {
    static const S B[] = {U"", U"bir", U"iki", U"üç", U"dört", U"beş", U"altı", U"yedi", U"sekiz", U"dokuz"};
    static const S O[] = {U"", U"on", U"yirmi", U"otuz", U"kırk", U"elli", U"altmış", U"yetmiş", U"seksen", U"doksan"};
    if (!n) { w.push_back(U"sıfır"); return; }
    struct { uint64_t b; S ad; } K[] = {{1000000000ull, U"milyar"}, {1000000ull, U"milyon"}, {1000ull, U"bin"}, {1ull, U""}};
    for (auto &k : K) {
        uint64_t u = n / k.b; n %= k.b;
        if (!u) continue;
        if (u > 999) { sayi(u, w); w.push_back(k.ad); continue; }
        if (!(k.b == 1000 && u == 1)) {
            if (u / 100) { if (u / 100 > 1) w.push_back(B[u / 100]); w.push_back(U"yüz"); }
            if (u / 10 % 10) w.push_back(O[u / 10 % 10]);
            if (u % 10) w.push_back(B[u % 10]);
        }
        if (!k.ad.empty()) w.push_back(k.ad);
    }
}
inline bool bitiyor(const S &w, const S &e) { return w.size() > e.size() && w.compare(w.size() - e.size(), e.size(), e) == 0; }

/** vurgunun sondan kacinci hecede oldugu (0: son) */
inline int vurgu(const S &w, int hece) {
    static const std::unordered_set<S> BIR = {U"fazla", U"önce", U"bile", U"sadece", U"hale", U"yüksek", U"değil", U"kısa", U"neredeyse", U"ama", U"ise", U"almanya", U"hala", U"onları", U"bilim", U"ingiliz", U"ulaşım", U"öğrenme",
        U"insan", U"ingiltere", U"roma", U"erken", U"temmuz", U"durum", U"gece", U"fransa", U"eğitim", U"ince", U"deniz", U"iletişim", U"posta", U"belki", U"yalnız", U"yarın", U"şimdi", U"ankara", U"istanbul", U"izmir", U"dokuz", U"hangi", U"nasıl", U"niçin", U"evet", U"hayır", U"yalnızca", U"ayrıca", U"hemen", U"bazen", U"çünkü", U"henüz", U"sonra", U"asya", U"bugün", U"merhaba"},
        IKI = {U"veya", U"ile", U"avrupa", U"biçimde", U"burada", U"orada", U"şurada", U"nerede", U"türkiye", U"insanlar", U"sırada", U"araya", U"buraya", U"oraya", U"denizi", U"derece", U"böylece", U"bağımsızlık", U"mesela", U"sürece", U"önceden", U"fazladan"}, SIFIR = {U"sonra"};
    if (hece < 2) return 0;
    if (SIFIR.count(w)) return 0;
    if (BIR.count(w)) return 1;
    if (IKI.count(w) && hece > 2) return 2;
    int k = -1;
    size_t y = w.rfind(U"yor"); /* -iyor: vurgu kendinden onceki hecede */
    if (y != S::npos && y > 1 && unlu(w[y - 1])) { k = 1; for (size_t i = y + 3; i < w.size(); i++) k += unlu(w[i]); }
    else {
        static const S UC[] = {U"mayacak", U"meyecek"}, IK[] = {U"maya", U"meye", U"mayı", U"meyi", U"manın", U"menin", U"madan", U"meden", U"mada", U"mede", U"malar", U"meler", U"sınız", U"siniz", U"sunuz", U"sünüz", U"iniz", U"imiz", U"imi", U"ımı", U"umu", U"ladı", U"ledi"},
            BR[] = {U"dır", U"dir", U"dur", U"dür", U"tır", U"tir", U"tur", U"tür", U"yla", U"yle", U"la", U"le", U"ken", U"sız", U"siz", U"suz", U"süz", U"nce", U"nca", U"çe", U"ça", U"se", U"sa", U"lim", U"nma", U"nme", U"lma", U"lme"};
        for (auto &e : UC) if (bitiyor(w, e)) k = 3;
        if (k < 0) for (auto &e : IK) if (bitiyor(w, e)) k = 2;
        if (k < 0) for (auto &e : BR) if (bitiyor(w, e)) k = 1;
    }
    return k < 0 ? 0 : k < hece ? k : hece - 1;
}
/** tek kelime (kucuk harf) */
inline S kelime(const S &w0, bool vurgusuz = false) {
    S w;
    for (char32_t c : w0) { if (c == U'x') w += U"ks"; else w += c == U'w' ? U'v' : c == U'q' ? U'k' : c; }
    int hece = 0;
    for (char32_t c : w) hece += unlu(c);
    int hedef = vurgusuz || !hece ? -1 : hece - 1 - vurgu(w, hece), no = 0;
    S r;
    auto al = [&](size_t i) { return i < w.size() ? w[i] : U'\0'; };
    for (size_t i = 0; i < w.size(); i++) {
        char32_t c = w[i], n = al(i + 1), nn = al(i + 2), o = i ? w[i - 1] : 0;
        if (unlu(c)) {
            if (no++ == hedef) r += U'ˈ';
            bool cift = n && n == nn && iceriyor(U"bcdkpt", n);
            if (n == U'ğ') { /* yumusak g */
                bool s = unlu(nn);
                if (c == U'e' || c == U'i') { r += s ? c : c == U'e' ? U'ɛ' : U'ɪ'; continue; }
                char32_t a = al(i + 3), aa = al(i + 4);
                bool ayni = s && nn == c; /* uğu, üğü, ağa: tek uzun unlu olur */
                if (ayni && c != U'ı') {
                    if (no++ == hedef && r.back() != U'ˈ') r += U'ˈ';
                    bool acik = a && (unlu(a) || unlu(aa) || a == U'ğ');
                    r += c == U'u' ? (acik ? U'u' : U'ʊ') : c == U'ü' ? (acik ? U'y' : U'ø') : c == U'ö' ? U'œ' : c;
                    r += U'ː'; i += 2; continue;
                }
                if (c == U'ı') r += U"ɯɯ"; else { r += c == U'ö' ? U'œ' : c == U'ü' ? U'y' : c; r += U'ː'; }
                i++; continue;
            }
            bool acik = n && (unlu(n) || unlu(nn) || cift);
            switch (c) {
                case U'a': r += U'a'; break;
                case U'ı': r += U'ɯ'; break;
                case U'ö': r += U'œ'; break;
                case U'e': r += acik ? U'e' : iceriyor(U"nlm", n) && n ? U'æ' : U'ɛ'; break;
                case U'i': r += acik ? U'i' : U'ɪ'; break;
                case U'o': r += acik ? U'o' : U'ɔ'; break;
                case U'u': r += acik ? U'u' : U'ʊ'; break;
                default: r += acik ? U'y' : U'ø';
            }
            continue;
        }
        if (o == c && iceriyor(U"bcdkpt", c)) { r += U'ː'; continue; }
        char32_t ilerisi = 0, gerisi = 0;
        for (size_t j = i + 1; j < w.size() && !ilerisi; j++) if (unlu(w[j])) ilerisi = w[j];
        for (size_t j = i; j-- > 0 && !gerisi;) if (unlu(w[j])) gerisi = w[j];
        char32_t yakin = unlu(n) ? n : gerisi ? gerisi : ilerisi;
        switch (c) {
            case U'c': r += U"dʒ"; break;
            case U'ç': r += U"tʃ"; break;
            case U'ş': r += U'ʃ'; break;
            case U'j': r += U'ʒ'; break;
            case U'y': r += U'j'; break;
            case U'ğ': r += U'j'; break;
            case U'g': r += unlu(n) && ince(n) ? U'ɟ' : U'ɡ'; break;
            case U'l': r += ince(yakin) ? U'l' : U'ɫ'; break;
            case U'r': r += unlu(n) && i && (unlu(o) || o == U'ğ') ? U'ɾ' : U'r'; break;
            case U'k': r += n == U'e' && nn == U'n' && o == U'r' ? U'c' : U'k'; break;
            default: if (harf(c)) r += c;
        }
    }
    return r;
}
inline S harfle(const S &w) { /* kisaltma: harf harf */
    S r;
    for (char32_t c : w) { S h = unlu(c) ? S(1, c) : c == U'k' || c == U'h' ? S(1, c) + U"a" : S(1, c) + U"e"; if (!r.empty()) r += U' '; r += kelime(h); }
    return r;
}
inline S okunus(const std::string &metin) {
    static const std::unordered_set<S> EK = {U"ve", U"de", U"da", U"bir", U"mi", U"mı", U"mu", U"mü", U"ki", U"te", U"ta"};
    S s = ac(metin), r;
    auto bosluk = [&] { if (!r.empty() && r.back() != U' ') r += U' '; };
    for (size_t i = 0; i < s.size();) {
        char32_t c = s[i];
        if (c == U'%' && i + 1 < s.size() && s[i + 1] >= '0' && s[i + 1] <= '9') { bosluk(); r += kelime(U"yüzde"); i++; continue; }
        if (c >= '0' && c <= '9') {
            std::vector<S> w;
            for (;;) {
                uint64_t n = 0; size_t b = i;
                while (i < s.size() && ((s[i] >= '0' && s[i] <= '9') || (s[i] == '.' && i + 3 < s.size() && s[i + 1] >= '0' && s[i + 1] <= '9' && s[i + 2] >= '0' && s[i + 2] <= '9' && s[i + 3] >= '0' && s[i + 3] <= '9' && !(i + 4 < s.size() && s[i + 4] >= '0' && s[i + 4] <= '9')))) { if (s[i] != '.' && i - b < 15) n = n * 10 + (s[i] - '0'); i++; }
                sayi(n, w);
                bool dev = i + 1 < s.size() && s[i + 1] >= '0' && s[i + 1] <= '9';
                if (dev && s[i] == ',') { w.push_back(U"virgül"); i++; } else if (dev && s[i] == '.') { w.push_back(U"nokta"); i++; } else if (dev && s[i] == ':') i++; else break;
            }
            if (i + 1 < s.size() && (s[i] == U'\'' || s[i] == U'’') && harf(kucuk(s[i + 1]))) for (i++; i < s.size() && harf(kucuk(s[i])); i++) w.back() += kucuk(s[i]); /* 15'te */
            for (auto &k : w) { bosluk(); r += kelime(k); }
            if (i < s.size() && s[i] == U'%') i++;
            continue;
        }
        char32_t k = kucuk(c);
        if (harf(k)) {
            S w; int buy = 0, unl = 0;
            while (i < s.size() && (harf(kucuk(s[i])) || ((s[i] == U'\'' || s[i] == U'’') && i + 1 < s.size() && harf(kucuk(s[i + 1]))))) {
                if (harf(kucuk(s[i]))) { w += kucuk(s[i]); buy += buyuk(s[i]); unl += unlu(w.back()); }
                i++;
            }
            bosluk();
            if ((!unl && w.size() > 1) || w.size() == 1 && !unl || (buy > 1 && buy == (int)w.size() && w.size() < 4 && w != U"os")) r += harfle(w); else r += kelime(w, EK.count(w) > 0);
            continue;
        }
        if (iceriyor(U".,!?;:", c)) { while (!r.empty() && r.back() == U' ') r.pop_back(); if (!r.empty() && !iceriyor(U".,!?;:", r.back())) r += c; }
        else if (c == U'…') { if (!r.empty() && r.back() != U'.') r += U'.'; }
        else if (c == U'–' || c == U'—') { if (!r.empty() && r.back() == U' ') r.back() = U','; }
        else bosluk();
        i++;
    }
    while (!r.empty() && r.back() == U' ') r.pop_back();
    if (!r.empty() && !iceriyor(U".!?", r.back())) { if (iceriyor(U",;:", r.back())) r.back() = U'.'; else r += U'.'; }
    return r;
}
/** ses modelinin numaralari: ^ _ (isaret _)... $ */
inline std::vector<int64_t> isaretler(const S &s) {
    static const S A = U"_^$ !'(),-.:;?abcdefhijklmnopqrstuvwxyzæçðøħŋœ"; /* 0..45 */
    std::vector<int64_t> r = {1, 0};
    for (char32_t c : s) {
        size_t y = A.find(c);
        int64_t n = y != S::npos ? (int64_t)y : -1;
        switch (c) { case U'ɔ': n = 54; break; case U'ɛ': n = 61; break; case U'ɟ': n = 64; break; case U'ɡ': n = 66; break; case U'ɣ': n = 68; break; case U'ɪ': n = 74; break; case U'ɫ': n = 75; break;
            case U'ɯ': n = 79; break; case U'ɾ': n = 92; break; case U'ʃ': n = 96; break; case U'ʊ': n = 100; break; case U'ʒ': n = 108; break; case U'ˈ': n = 120; break; case U'ˌ': n = 121; break; case U'ː': n = 122; break; default: break; }
        if (n > 2) { r.push_back(n); r.push_back(0); }
    }
    r.push_back(2);
    return r;
}
}
