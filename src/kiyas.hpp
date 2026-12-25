// Aynı oyunda ayarları dönüşümlü açıp kapatarak kazancı ölçer (kapalı, açık, açık, kapalı, kapalı, açık).
#pragma once
#include "hiz.hpp"
namespace axg {
struct KiyasSonuc { bool var = false; double kazanc = 0, belirsizlik = 0, kapali = 0, acik = 0; };
// Oyun ilerledikçe yavaşlar; bu eğilim ayrı bir terimle ayıklanır: hız = a + b*sıra + e*açık
inline KiyasSonuc kiyasHesap(const std::vector<double>& hiz, const std::vector<bool>& ac) {
    KiyasSonuc r; int n = (int)hiz.size(); if (n < 5) return r;
    double M[3][4] = {}; for (int i = 0; i < n; i++) { double x[3] = {1, (double)i, ac[i] ? 1.0 : 0.0}; for (int a = 0; a < 3; a++) { for (int b = 0; b < 3; b++) M[a][b] += x[a] * x[b]; M[a][3] += x[a] * hiz[i]; } }
    double T[3][6]; for (int a = 0; a < 3; a++) for (int b = 0; b < 6; b++) T[a][b] = b < 3 ? M[a][b] : (b - 3 == a);
    for (int p = 0; p < 3; p++) { int e = p; for (int a = p; a < 3; a++) if (std::fabs(T[a][p]) > std::fabs(T[e][p])) e = a; if (std::fabs(T[e][p]) < 1e-9) return r; std::swap(T[e], T[p]); double d = T[p][p]; for (double& v : T[p]) v /= d; for (int a = 0; a < 3; a++) if (a != p) { double k = T[a][p]; for (int b = 0; b < 6; b++) T[a][b] -= k * T[p][b]; } }
    double B[3] = {}; for (int a = 0; a < 3; a++) for (int b = 0; b < 3; b++) B[a] += T[a][3 + b] * M[b][3];
    double sse = 0, orta = 0; for (int i = 0; i < n; i++) { double f = B[0] + B[1] * i + B[2] * (ac[i] ? 1 : 0); sse += (hiz[i] - f) * (hiz[i] - f); orta += i; } orta /= n;
    double kap = B[0] + B[1] * orta; if (kap <= 0) return r;
    r.var = true; r.kapali = kap; r.acik = kap + B[2]; r.kazanc = 100 * B[2] / kap; r.belirsizlik = 100 * 2 * std::sqrt(sse / (n - 3) * T[2][5]) / kap; return r;
}
class Kiyaslayici {
public:
    std::vector<bool> sira = {false, true, true, false, false, true}; double uzunluk = 60, oturma = 5;
    std::vector<double> hizlar; bool bitti = false, kayitDegisti = false; int tekrar = 0; HizOlcer h;
    Kiyaslayici() { h.pencere = 1e12; }
    size_t bolum() const { return hizlar.size(); }
    bool acikOlmali() const { return bolum() < sira.size() && basladi_ && sira[bolum()]; }
    bool basladi() const { return basladi_; }
    double bolumGecen() const { return p_.empty() ? 0 : p_.back().t - bas_; }
    void satir(const Satir& s) {
        if (bitti || kayitDegisti) return;
        int y0 = h.yenidenBasladi; size_t n0 = h.n.size(); h.satir(s);
        if (h.yenidenBasladi != y0) { if (basladi_ && h.sonSebep[0] == 'B') { kayitDegisti = true; return; } if (basladi_) tekrar++; p_.clear(); bas_ = -1; return; }
        if (h.durum != HizOlcer::Olcuyor || h.n.size() == n0) return;
        Nokta q = h.n.back(); basladi_ = true; if (bas_ < 0) bas_ = q.t;
        p_.push_back(q); if (q.t < bas_ + uzunluk + oturma) return;
        hizlar.push_back(egim()); p_.clear(); bas_ = q.t; if (hizlar.size() == sira.size()) bitti = true;
    }
    KiyasSonuc sonuc() const { return kiyasHesap(hizlar, std::vector<bool>(sira.begin(), sira.begin() + hizlar.size())); }
private:
    std::vector<Nokta> p_; double bas_ = -1; bool basladi_ = false;
    double egim() const { double n = 0, x = 0, y = 0, xx = 0, xy = 0; for (auto& q : p_) { if (q.t < bas_ + oturma) continue; double a = q.t - bas_, b = (q.saat - p_[0].saat) / 24.0; n++; x += a; y += b; xx += a * a; xy += a * b; } double d = n * xx - x * x; return d > 0 ? 60 * (n * xy - x * y) / d : 0; }
};
}
