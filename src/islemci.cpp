// İşlemci testi (yalnız AXG Host): tek çekirdekte iş hızı ve bellek gecikmesi, yaklaşık 10 saniye.
// HOI4'ün hızını tek çekirdek ve bellek belirler. Sonucu puana çeviren kural ui/puan.js içinde.
#include "ortak.hpp"
#include "sistem.hpp"
#include <algorithm>
#include <memory>

static double sn() { static LARGE_INTEGER f = [] { LARGE_INTEGER x; QueryPerformanceFrequency(&x); return x; }(); LARGE_INTEGER t; QueryPerformanceCounter(&t); return (double)t.QuadPart / f.QuadPart; }
static volatile uint64_t g_yut;     // derleyici işi silmesin

// Dallanan, küçük bellek okuyup yazan tam sayı işi. Milyon adım / saniye.
static double isHizi(std::vector<uint32_t>& a, double sure) {
    uint64_t x = 88172645463325252ull, s = 0, n = 0; double b = sn(), g;
    do {
        for (int i = 0; i < 200000; i++) { x ^= x << 13; x ^= x >> 7; x ^= x << 17; uint32_t& v = a[x & (a.size() - 1)]; if ((v ^ (uint32_t)(x >> 40)) & 3) s += v * 3u; else s ^= v >> 3; v = (uint32_t)(s + i); }
        n += 200000; g = sn() - b;
    } while (g < sure);
    g_yut = s; return n / g / 1e6;
}
// Her adımı öncekinin sonucuna bağlı rastgele bellek okuması. Nanosaniye / okuma.
static double bellekGecikme(const std::vector<uint32_t>& z, double sure) {
    uint32_t p = 0; uint64_t n = 0; double b = sn(), g;
    do { for (int i = 0; i < 100000; i++) p = z[(size_t)p * 16]; n += 100000; g = sn() - b; } while (g < sure);
    g_yut = p; return g / n * 1e9;
}

void islemciTesti(const Gonder& gonder) {
    auto hata = [&](const char* m) { gonder(Json().m("t", std::string("hata")).m("nerede", std::string("guven")).m("metin", std::string(m)).son()); };
    if (hoi4Pid()) { hata("HOI4 açık. Oyunu kapatıp yeniden dene, yoksa sonuç düşük çıkar."); return; }
    auto ilerle = [&](double o) { gonder(Json().m("t", std::string("islemci")).n("oran", o).son()); };
    ilerle(0); std::vector<uint32_t> a(1 << 16), z;                       // 256 KB iş alanı
    const uint32_t N = 2 * 1024 * 1024; try { z.assign((size_t)N * 16, 0); } catch (...) { hata("Test için 128 MB boş bellek bulunamadı. Açık programları kapatıp yeniden dene."); return; }
    { std::vector<uint32_t> s(N); for (uint32_t i = 0; i < N; i++) s[i] = i; uint32_t x = 2463534242u; for (uint32_t i = N - 1; i > 0; i--) { x ^= x << 13; x ^= x >> 17; x ^= x << 5; std::swap(s[i], s[x % i]); } for (uint32_t i = 0; i < N; i++) z[(size_t)i * 16] = s[i]; }   // tek büyük çevrim
    const int TUR = 8; std::vector<double> is, ns;
    for (int i = 0; i < TUR && !g_dur; i++) { is.push_back(isHizi(a, 0.7)); ns.push_back(bellekGecikme(z, 0.4)); ilerle((i + 1.0) / TUR); }
    if (g_dur) return;
    std::sort(is.begin(), is.end()); std::sort(ns.begin(), ns.end());   // ortanca: anlık takılma sonucu bozmasın
    gonder(Json().m("t", std::string("islemciSonuc")).n("is", (is[3] + is[4]) / 2).n("ns", (ns[3] + ns[4]) / 2).n("oynama", (is.back() - is.front()) / is.back() * 100).son());
}
