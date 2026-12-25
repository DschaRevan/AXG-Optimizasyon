// İnternet testi: boşta ping, indirme, yükleme. Yalnız HOI4 kapalıyken çalışır.
#include "ortak.hpp"
#include <iphlpapi.h>
#include <winhttp.h>
#include <thread>
#include <memory>
#include <algorithm>
#include "sistem.hpp"
#include "hiz.hpp"
#include "ping.hpp"

#ifndef AXG_SUNUCU
#define AXG_SUNUCU L"speed.cloudflare.com"
#define AXG_KAPI INTERNET_DEFAULT_HTTPS_PORT
#define AXG_BAYRAK WINHTTP_FLAG_SECURE
#endif
struct Hat { std::atomic<int64_t> bayt{0}; std::atomic<int> hata{0}, tamam{0}; std::atomic<bool> bit{false}; std::vector<std::thread> t; };
static void hatIsi(Hat& h, HINTERNET oturum, bool yukle) {
    HINTERNET b = WinHttpConnect(oturum, AXG_SUNUCU, AXG_KAPI, 0); if (!b) { h.hata++; return; }
    std::vector<char> t(64 * 1024); uint32_t x = GetTickCount() | 1; for (auto& c : t) { x ^= x << 13; x ^= x >> 17; x ^= x << 5; c = (char)x; }
    const DWORD parca = 25000000; int ust = 0;
    while (!h.bit && !g_dur && ust < 3) {
        HINTERNET r = WinHttpOpenRequest(b, yukle ? L"POST" : L"GET", yukle ? L"/__up" : L"/__down?bytes=25000000", 0, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, AXG_BAYRAK | WINHTTP_FLAG_REFRESH);
        if (!r) { h.hata++; break; }
        bool iyi = WinHttpSendRequest(r, yukle ? L"Content-Type: application/octet-stream" : WINHTTP_NO_ADDITIONAL_HEADERS, yukle ? (DWORD)-1 : 0, 0, 0, yukle ? parca : 0, 0);
        if (iyi && yukle) for (DWORD g = 0; g < parca && !h.bit && !g_dur;) { DWORD n = 0; if (!WinHttpWriteData(r, t.data(), std::min<DWORD>((DWORD)t.size(), parca - g), &n) || !n) { iyi = false; break; } g += n; h.bayt += n; }
        if (iyi && !h.bit && !g_dur) {
            iyi = WinHttpReceiveResponse(r, 0); DWORD kod = 0, kn = sizeof kod; if (iyi) WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, 0, &kod, &kn, 0); iyi = iyi && kod == 200;
            while (iyi && !yukle && !h.bit && !g_dur) { DWORD n = 0; if (!WinHttpReadData(r, t.data(), (DWORD)t.size(), &n)) { iyi = false; break; } if (!n) break; h.bayt += n; }
        }
        WinHttpCloseHandle(r); if (iyi) { h.tamam++; ust = 0; } else if (!h.bit) { h.hata++; ust++; Sleep(200); }
    }
    WinHttpCloseHandle(b);
}

static std::string ozetJson(const axg::PingOzet& o) { return Json().i("giden", o.giden).i("gelen", o.gelen).n("kayip", o.kayip).n("ortanca", o.ortanca).n("ortalama", o.ortalama).n("dalga", o.dalga).n("p99", o.p99).n("enYuksek", o.enYuksek).son(); }

void internetTesti(const Gonder& gonder) {
    auto hata = [&](const char* m) { gonder(Json().m("t", std::string("hata")).m("nerede", std::string("net")).m("metin", std::string(m)).son()); };
    if (hoi4Pid()) { hata("HOI4 açık. İnternet testi hattı doldurur, oyunu kapatıp yeniden dene."); return; }
    AgBilgi ag = agBilgi(); if (!ag.var) { hata("İnternete bağlı bir ağ kartı bulunamadı."); return; }
    const double T_ARKA = 5, T_BOS = 100, T_HAT = 14, T_ISIN = 4, TOP = T_ARKA + T_BOS + 2 * T_HAT; const int64_t TAVAN = 300ll * 1000 * 1000;
    double gecen0 = 0; auto canli = [&](const char* faz, double g, double ping, double mbps) { gonder(Json().m("t", std::string("net")).m("faz", std::string(faz)).n("oran", std::min(1.0, (gecen0 + g) / TOP)).n("kalan", std::max(0.0, TOP - gecen0 - g)).n("ping", ping).n("mbps", mbps).son()); };

    // 1) Test başlamadan hattı kullanan var mı
    auto say = [&](uint64_t& i, uint64_t& o) { MIB_IF_ROW2 r{}; r.InterfaceIndex = ag.idx; if (GetIfEntry2(&r) == NO_ERROR) { i = r.InOctets; o = r.OutOctets; return true; } return false; };
    uint64_t i1 = 0, o1 = 0, i2 = 0, o2 = 0; bool sv = say(i1, o1); double t0 = anSaniye(); while (anSaniye() - t0 < T_ARKA && !g_dur) { canli("arka", anSaniye() - t0, -1, -1); Sleep(500); }
    sv = say(i2, o2) && sv; double sure = anSaniye() - t0, arkaIn = sv ? (i2 - i1) * 8 / sure / 1e6 : -1, arkaOut = sv ? (o2 - o1) * 8 / sure / 1e6 : -1; gecen0 = T_ARKA;

    // 2) Boşta ping
    const char* hedefAd[3] = AXG_HEDEF; std::unique_ptr<Pingci> mod(ag.gecit ? new Pingci(ag.gecit) : 0), dis[3];
    for (int k = 0; k < 3; k++) dis[k].reset(new Pingci(inet_addr(hedefAd[k])));
    t0 = anSaniye(); while (anSaniye() - t0 < T_BOS && !g_dur) { Sleep(500); auto v = dis[0]->kopya(); canli("bos", anSaniye() - t0, v.empty() ? -1 : v.back(), -1); }
    if (mod) mod->dur();
    for (auto& d : dis) d->dur();
    if (g_dur) return;
    axg::PingOzet mo; bool modVar = false; if (mod) { mo = axg::pingOzetle(mod->kopya()); modVar = mo.gelen > mo.giden / 2; }
    int en = -1; axg::PingOzet eo; for (int k = 0; k < 3; k++) { auto o = axg::pingOzetle(dis[k]->kopya()); if (!o.gelen) continue; if (en < 0 || o.kayip < eo.kayip - 1e-9 || (o.kayip < eo.kayip + 1e-9 && o.ortanca < eo.ortanca)) { en = k; eo = o; } }
    gecen0 += T_BOS; if (en < 0) { hata("Dış adreslerin hiçbiri ping'e cevap vermedi. İnternet kesik olabilir ya da bir güvenlik programı ping'i engelliyor."); return; }

    // 3) İndirme ve yükleme; aynı anda ping
    HINTERNET ot = WinHttpOpen(L"AXG-Optimizasyon/1.0", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, 0, 0, 0); if (ot) WinHttpSetTimeouts(ot, 5000, 5000, 5000, 5000);
    double hiz[2] = {-1, -1}, dolu[2] = {-1, -1}; int64_t veri = 0;
    for (int y = 0; y < 2 && ot && !g_dur; y++) {
        Hat h; for (int k = 0; k < 6; k++) h.t.emplace_back(hatIsi, std::ref(h), ot, y == 1);
        double s0 = anSaniye(), b0 = 0; int64_t bb = 0, son = 0; double sonT = s0; std::unique_ptr<Pingci> p; bool isindi = false;
        while (anSaniye() - s0 < T_HAT && !g_dur) {
            Sleep(250); double g = anSaniye() - s0; int64_t b = h.bayt; double an = (b - son) * 8 / (anSaniye() - sonT) / 1e6; son = b; sonT = anSaniye();
            if (!isindi && g >= T_ISIN) { isindi = true; b0 = anSaniye(); bb = b; p.reset(new Pingci(inet_addr(hedefAd[en]))); }
            canli(y ? "yukleme" : "indirme", g, -1, an); if (b > TAVAN && isindi && anSaniye() - b0 > 1.6) break; if (h.hata > 12 && !b) break;
        }
        if (isindi && h.bayt > bb) hiz[y] = (h.bayt - bb) * 8 / (anSaniye() - b0) / 1e6;
        h.bit = true; if (p) { p->dur(); auto o = axg::pingOzetle(p->kopya()); if (o.gelen >= 10) dolu[y] = o.ortalama; }
        for (auto& t : h.t) t.join();
        veri += h.bayt; gecen0 += T_HAT; Sleep(1500);
    }
    if (ot) WinHttpCloseHandle(ot);
    if (g_dur) return;
    Json j; j.m("t", std::string("netSonuc")).b("wifi", ag.wifi).b("vpn", ag.vpn).n("arkaIn", arkaIn).n("arkaOut", arkaOut).b("modemVar", modVar).ham("modem", ozetJson(mo)).m("hedef", std::string(hedefAd[en])).ham("dis", ozetJson(eo));
    j.n("indirme", hiz[0]).n("yukleme", hiz[1]).n("doluIndirme", dolu[0]).n("doluYukleme", dolu[1]).n("veriMB", veri / 1e6); gonder(j.son());
}
