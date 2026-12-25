// RP sırasında saniyelik örneklerden olay çıkarır: Wi-Fi/modem, dışarısı, RAM, arka plan, ısınma, oyunun durması.
#pragma once
#include <vector>
#include <deque>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <string>
namespace axg {
struct IzOrnek { double t = 0, modem = -2, dis = -2, bosMB = -1, arkaCpu = -1, saat = -1; int64_t oyunSaati = 0; };  // ping: -1 kayıp, -2 ölçülmüyor
struct IzOlay { const char* tur; double bas, son, tepe; bool suruyor; };
class OlayBulucu {
public:
    std::vector<IzOlay> olaylar;
    void ornek(const IzOrnek& o) {
        auto tab = [](const std::deque<double>& d) { if (d.size() < 15) return -1.0; std::vector<double> v(d.begin(), d.end()); std::nth_element(v.begin(), v.begin() + v.size() / 2, v.end()); return v[v.size() / 2]; };
        double mt = tab(mt_), dt = tab(dt_);
        bool mk = o.modem == -1 || (o.modem >= 0 && mt >= 0 && o.modem > std::max(30.0, mt + 30)), dk = o.dis == -1 || (o.dis >= 0 && dt >= 0 && o.dis > dt + 100);
        kural(0, "wifi", o.t, mk, o.modem, 2, false); kural(1, "disari", o.t, dk && !mk, o.dis, 2, false);
        kural(2, "ram", o.t, o.bosMB >= 0 && o.bosMB < 700, o.bosMB, 5, true); kural(3, "arka", o.t, o.arkaCpu > 25, o.arkaCpu, 5, false);
        if (o.saat > 0) { if (sn_ < 60) { s0_ += o.saat; sn_++; } else kural(4, "isi", o.t, o.saat < 0.75 * s0_ / sn_, 100 * o.saat / (s0_ / sn_), 5, true); }
        if (!mk && o.modem >= 0) ekle(mt_, o.modem);
        if (!dk && o.dis >= 0) ekle(dt_, o.dis);
        // Oyun tarihi: önce akıyor olmalı, sonra 10 sn ve üstü durursa olay (elle duraklatma da buraya düşer).
        if (o.oyunSaati > saat_) { if (saat_ && akti_ && o.t - sonAkis_ >= 10) { if (dur_ >= 0) { olaylar[dur_].son = o.t; olaylar[dur_].suruyor = false; olaylar[dur_].tepe = o.t - olaylar[dur_].bas; } } dur_ = -1; if (saat_ && o.t - sonAkis_ < 5) akti_ = true; saat_ = o.oyunSaati; sonAkis_ = o.t; }
        else if (o.oyunSaati && o.oyunSaati < saat_ - 120) { saat_ = o.oyunSaati; sonAkis_ = o.t; akti_ = false; dur_ = -1; }
        else if (akti_ && saat_ && o.t - sonAkis_ >= 10) { if (dur_ < 0) { olaylar.push_back({"oyun", sonAkis_, o.t, 0, true}); dur_ = (int)olaylar.size() - 1; } olaylar[dur_].son = o.t; olaylar[dur_].tepe = o.t - sonAkis_; }
    }
    void bitir() { for (auto& o : olaylar) o.suruyor = false; }
private:
    struct K { std::deque<bool> g; int acik = -1; double sonKotu = 0; } k_[5]; std::deque<double> mt_, dt_; double s0_ = 0, sonAkis_ = 0; int sn_ = 0, dur_ = -1; int64_t saat_ = 0; bool akti_ = false;
    static void ekle(std::deque<double>& d, double v) { d.push_back(v); if (d.size() > 120) d.pop_front(); }
    void kural(int i, const char* ad, double t, bool kotu, double deger, int gerek, bool azKotu) {
        K& k = k_[i]; k.g.push_back(kotu); if (k.g.size() > 5) k.g.pop_front(); if (kotu) k.sonKotu = t;
        if (k.acik < 0) { if ((int)std::count(k.g.begin(), k.g.end(), true) >= gerek) { olaylar.push_back({ad, t - (gerek - 1), t, deger, true}); k.acik = (int)olaylar.size() - 1; } return; }
        IzOlay& o = olaylar[k.acik]; if (kotu) { o.son = t; if (deger >= 0) o.tepe = o.tepe < 0 ? deger : azKotu ? std::min(o.tepe, deger) : std::max(o.tepe, deger); } else if (t - k.sonKotu >= 10) { o.suruyor = false; k.acik = -1; }
    }
};
}
