// Oyun hızı hesabı. Windows'a bağlı değildir; test/hiz_test.cpp Linux'ta da çalışır.
#pragma once
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>
#include <algorithm>
#include <cmath>

namespace axg {

struct Satir { int gunSaniyesi = -1; bool tarihVar = false; bool tarihYok = false; int64_t oyunSaati = 0; };

// HOI4 takviminde artık yıl yoktur: her yıl 365 gün.
inline int64_t oyunSaatine(int y, int a, int g, int s) {
    static const int once[12] = {0,31,59,90,120,151,181,212,243,273,304,334};
    return ((int64_t)y * 365 + once[a - 1] + (g - 1)) * 24 + s;
}
inline std::string tarihYaz(int64_t saat) {
    static const int gun[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
    int64_t g = saat / 24; int y = (int)(g / 365); int k = (int)(g % 365); int a = 0;
    while (k >= gun[a]) { k -= gun[a]; a++; }
    char b[32]; snprintf(b, sizeof b, "%d.%02d.%02d", y, a + 1, k + 1); return b;
}

// "[07:59:41][1936.01.04.17]: ..." biçimi. Milisaniyeli damgayı da kabul eder.
inline bool satirCoz(const char* p, size_t n, Satir& s) {
    s = Satir();
    if (n < 11 || p[0] != '[') return false;
    auto r = [&](size_t i) { return i < n && p[i] >= '0' && p[i] <= '9'; };
    if (!(r(1) && r(2) && p[3] == ':' && r(4) && r(5) && p[6] == ':' && r(7) && r(8))) return false;
    int h = (p[1]-'0')*10 + p[2]-'0', m = (p[4]-'0')*10 + p[5]-'0', sn = (p[7]-'0')*10 + p[8]-'0';
    if (h > 23 || m > 59 || sn > 60) return false;
    size_t i = 9;
    if (i < n && p[i] == '.') { i++; while (r(i)) i++; }
    if (i >= n || p[i] != ']') return false;
    s.gunSaniyesi = h * 3600 + m * 60 + sn;
    i++;
    if (i >= n || p[i] != '[') return true;
    i++;
    if (n - i >= 12 && std::string(p + i, 12) == "no_game_date") { s.tarihYok = true; return true; }
    int d[4];
    for (int k = 0; k < 4; k++) {
        if (!r(i)) return true;
        int v = 0, c = 0; while (r(i) && c < 5) { v = v * 10 + (p[i] - '0'); i++; c++; }
        d[k] = v;
        if (i >= n || p[i] != (k < 3 ? '.' : ']')) return true;
        i++;
    }
    if (d[0] < 1800 || d[1] < 1 || d[1] > 12 || d[2] < 1 || d[2] > 31 || d[3] > 24) return true;
    s.tarihVar = true; s.oyunSaati = oyunSaatine(d[0], d[1], d[2], d[3]);
    return true;
}

struct Nokta { double t; int64_t saat; };

// Tarihli log satırlarından gün/dk çıkarır: önce ısınma, sonra ölçüm penceresi.
class HizOlcer {
public:
    double isinma = 30, pencere = 120;
    enum Durum { Bekliyor, Isiniyor, Olcuyor, Bitti };
    Durum durum = Bekliyor;
    int yenidenBasladi = 0;      // duraklatma ya da kayıt yükleme yüzünden
    std::string sonSebep;
    std::vector<Nokta> n;        // parçadaki ilerleyen noktalar
    double hiz = 0;              // gün/dk (bitince)
    int64_t basSaat = 0, sonSaat = 0;
    int noktaSayisi = 0;
    double olculenSure = 0;

    void sifirla(const char* sebep) {
        if (durum == Isiniyor || durum == Olcuyor) { yenidenBasladi++; sonSebep = sebep; }
        n.clear(); durum = Bekliyor; bas_ = -1;
    }
    void satir(const Satir& s) {
        if (durum == Bitti || s.gunSaniyesi < 0) return;
        double t = s.gunSaniyesi + gunEki_;
        if (sonT_ >= 0 && t < sonT_ - 43200) { gunEki_ += 86400; t += 86400; }
        if (sonT_ >= 0 && t < sonT_) t = sonT_;   // birkaç dosya birleşince küçük sıra kaymaları
        sonT_ = t;
        // Ana menü ya da kayıt yükleme: HOI4 bu satırlara tarih yazmaz.
        if (s.tarihYok) { if (!n.empty()) sifirla("Başka bir kayıt yüklendi"); return; }
        if (!s.tarihVar) return;
        if (n.empty()) { n.push_back({t, s.oyunSaati}); return; }
        Nokta son = n.back();
        if (s.oyunSaati < son.saat) {
            // Aynı saniyelerde yazılan iki dosya 1-2 oyun günü geri görünebilir; fazlası yeni kayıttır.
            if (son.saat - s.oyunSaati > 5 * 24) { sifirla("Başka bir kayıt yüklendi"); n.push_back({t, s.oyunSaati}); }
            return;
        }
        if (s.oyunSaati == son.saat) { if (n.size() == 1) n[0].t = t; return; }
        double dt = t - son.t; int64_t dh = s.oyunSaati - son.saat;
        if (dh > 20 * 24 && dh / 24.0 / std::max(dt, 1.0) > 8) { sifirla("Başka bir kayıt yüklendi"); n.push_back({t, s.oyunSaati}); return; }
        if (n.size() >= 4 && dt >= 10) {
            double onceki = (n.back().saat - n.front().saat) / std::max(1.0, n.back().t - n.front().t);
            if (dh / dt < onceki * 0.3) { sifirla("Oyun duraklatıldı ya da takıldı"); n.push_back({t, s.oyunSaati}); return; }
        }
        n.push_back({t, s.oyunSaati});
        if (durum == Bekliyor) { durum = Isiniyor; ilk_ = t; }
        if (durum == Isiniyor && t >= ilk_ + isinma) { durum = Olcuyor; bas_ = (int)n.size() - 1; }
        if (durum == Olcuyor && t >= n[bas_].t + pencere) bitir();
    }
    // Pencere dolduğu hâlde yeni satır gelmiyorsa elde yeterli veri varsa bitirir.
    bool zorlaBitir() {
        if (durum != Olcuyor || (int)n.size() - 1 - bas_ < 5 || n.back().t - n[bas_].t < pencere * 0.75) return false;
        bitir(); return true;
    }
    double gecen() const { return durum == Olcuyor ? n.back().t - n[bas_].t : 0; }
    double isinmaGecen() const { return durum == Isiniyor ? n.back().t - ilk_ : 0; }
    int64_t sonTarih() const { return n.empty() ? 0 : n.back().saat; }
    // Son ~30 saniyenin hızı, canlı gösterim için.
    double anlik() const {
        if (n.size() < 2) return 0;
        size_t i = n.size() - 1; while (i > 0 && n.back().t - n[i].t < 30) i--;
        double dt = n.back().t - n[i].t; return dt < 5 ? 0 : (n.back().saat - n[i].saat) / 24.0 / (dt / 60);
    }
private:
    double gunEki_ = 0, sonT_ = -1, ilk_ = 0; int bas_ = -1;
    void bitir() {
        basSaat = n[bas_].saat; sonSaat = n.back().saat; olculenSure = n.back().t - n[bas_].t;
        noktaSayisi = (int)n.size() - bas_;
        hiz = (sonSaat - basSaat) / 24.0 / (olculenSure / 60); durum = Bitti;
    }
};

// ---- Ping istatistiği ----
struct PingOzet { int giden = 0, gelen = 0; double kayip = 0, ortanca = 0, ortalama = 0, dalga = 0, p99 = 0, enYuksek = 0; };
// ms < 0: cevap gelmedi.
inline PingOzet pingOzetle(const std::vector<double>& v) {
    PingOzet o; o.giden = (int)v.size(); std::vector<double> g; double onceki = -1, fark = 0; int farkN = 0;
    for (double x : v) { if (x < 0) { onceki = -1; continue; } g.push_back(x); if (onceki >= 0) { fark += std::fabs(x - onceki); farkN++; } onceki = x; }
    o.gelen = (int)g.size(); o.kayip = o.giden ? 100.0 * (o.giden - o.gelen) / o.giden : 0;
    if (g.empty()) return o;
    double t = 0; for (double x : g) t += x;
    o.ortalama = t / g.size(); o.dalga = farkN ? fark / farkN : 0;
    std::sort(g.begin(), g.end());
    o.ortanca = g[g.size() / 2]; o.p99 = g[std::min(g.size() - 1, (size_t)std::ceil(g.size() * 0.99) - 1)]; o.enYuksek = g.back();
    return o;
}
}
