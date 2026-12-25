// Oyun hızı testi: HOI4'ün log dosyalarındaki saat ve oyun tarihini izler. Oyuna dokunmaz.
#include "ortak.hpp"
#include <psapi.h>
#include <algorithm>
#include "sistem.hpp"
#include "hiz.hpp"
#include "kiyas.hpp"
#include "izci.hpp"
#include "duzelt.hpp"

static double simdi() { return GetTickCount64() / 1000.0; }

struct PencereAra { DWORD pid; HWND h; };
static BOOL CALLBACK pencereBul(HWND h, LPARAM l) { auto* a = (PencereAra*)l; DWORD p; GetWindowThreadProcessId(h, &p); if (p == a->pid && IsWindowVisible(h) && !GetWindow(h, GW_OWNER)) { a->h = h; return FALSE; } return TRUE; }

struct Ornek { double t, saat, bosMB, sayfa; bool kucuk; };

void oyunTesti(const Gonder& gonder) {
    auto hata = [&](const std::string& m) { gonder(Json().m("t", std::string("hata")).m("nerede", std::string("oyun")).m("metin", m).son()); };
    std::wstring lk = belgelerHoi4() + L"\\logs\\"; DWORD pid = hoi4Pid();
    if (GetFileAttributesW(lk.c_str()) == INVALID_FILE_ATTRIBUTES) { hata("HOI4'ün log klasörü bulunamadı. Oyun bu bilgisayarda en az bir kez açılmış olmalı."); return; }
    std::vector<Kuyruk> k; for (auto* a : {L"game.log", L"ai.log", L"error.log"}) k.emplace_back(lk + a);
    // Son açılan oyun tek oyunculu mu: çok oyunculuda ölçülen hız makinenin değil oturumundur.
    bool tekli = true; { std::string g = dosyaOku(lk + L"game.log", 32 << 20); size_t p = g.rfind("[[ Launching "); if (pid && p != std::string::npos) tekli = g.compare(p + 13, 12, "SINGLEPLAYER") == 0; }
    axg::HizOlcer o; Sayac sy; std::vector<Ornek> or_; SurecKopya bas, son; bool basAlindi = false; double sonOrnek = 0, sonIlerleme = simdi(), t0 = simdi(), olcumBas = 0; int64_t sonSaat = 0; HWND pen = 0;
    while (!g_dur) {
        for (auto& d : k) d.oku([&](const char* p, size_t n) {
            static const std::string iz = "[[ Launching "; std::string z(p, std::min<size_t>(n, 200)); size_t q = z.find(iz); if (q != std::string::npos) tekli = z.compare(q + iz.size(), 12, "SINGLEPLAYER") == 0;
            axg::Satir s; if (axg::satirCoz(p, n, s)) o.satir(s); });
        double t = simdi(); if (o.sonTarih() != sonSaat) { sonSaat = o.sonTarih(); sonIlerleme = t; }
        if (o.durum != axg::HizOlcer::Olcuyor && o.durum != axg::HizOlcer::Bitti && basAlindi) { basAlindi = false; or_.clear(); }
        if (o.durum == axg::HizOlcer::Olcuyor && !basAlindi) { basAlindi = true; bas = surecKopya(); olcumBas = t; or_.clear(); }
        if (t - sonOrnek >= 1) {
            sonOrnek = t; pid = hoi4Pid(); sy.al(); if (pid && (!pen || !IsWindow(pen))) { PencereAra a{pid, 0}; EnumWindows(pencereBul, (LPARAM)&a); pen = a.h; }
            MEMORYSTATUSEX ms; ms.dwLength = sizeof ms; GlobalMemoryStatusEx(&ms); Ornek x{t, sy.oku(sy.saat), ms.ullAvailPhys / 1048576.0, sy.oku(sy.sayfa), pen && IsIconic(pen)}; if (basAlindi) or_.push_back(x);
            const char* d = !pid ? "kapali" : o.durum == axg::HizOlcer::Bekliyor ? "bekliyor" : o.durum == axg::HizOlcer::Isiniyor ? "isiniyor" : "olcuyor";
            // Log satırı birkaç saniyede bir gelir; geri sayım saatle akar.
            double g = o.durum == axg::HizOlcer::Olcuyor ? std::min(o.pencere, t - olcumBas) : o.durum == axg::HizOlcer::Isiniyor ? o.isinmaGecen() : 0;
            gonder(Json().m("t", std::string("oyun")).m("durum", std::string(d)).m("tarih", sonSaat ? axg::tarihYaz(sonSaat) : "").n("anlik", o.anlik()).n("gecen", g).n("isinma", o.isinma).n("pencere", o.pencere).n("sessiz", t - sonIlerleme).i("yeniden", o.yenidenBasladi).m("sebep", o.sonSebep).b("tekli", tekli).b("kucuk", x.kucuk).n("bosMB", x.bosMB).n("saat", x.saat).son());
            if (!pid && t - t0 > 900) { hata("15 dakika içinde HOI4 açılmadı, test bırakıldı."); return; }
        }
        if (o.durum == axg::HizOlcer::Olcuyor && t - olcumBas > o.pencere + 15) o.zorlaBitir();
        if (o.durum == axg::HizOlcer::Bitti) break;
        Sleep(250);
    }
    if (g_dur) return;
    son = surecKopya(); auto f = surecFark(bas, son); double oyunCpu = 0, oyunMB = 0; for (auto& x : f) if (!_wcsicmp(x.ad.c_str(), L"hoi4.exe")) { oyunCpu = x.islemci; oyunMB = x.bellekMB; }
    double kul = son.toplam > bas.toplam ? 100.0 * (1 - (double)(son.bos - bas.bos) / (son.toplam - bas.toplam)) : 0;
    double enAz = 1e12, sayfaT = 0, bT = 0, sT = 0; int tasma = 0, bN = 0, sN = 0, kucuk = 0, sayfaN = 0; double ilk = or_.empty() ? 0 : or_.front().t, sonT = or_.empty() ? 0 : or_.back().t;
    for (auto& x : or_) { enAz = std::min(enAz, x.bosMB); if (x.sayfa >= 0) { sayfaT += x.sayfa; sayfaN++; if (x.sayfa > 500) tasma++; } if (x.saat > 0) { if (x.t - ilk < 10) { bT += x.saat; bN++; } if (sonT - x.t < 30) { sT += x.saat; sN++; } } kucuk += x.kucuk; }
    std::string kur = kurulumOku();
    SYSTEMTIME st; GetLocalTime(&st); char za[32]; snprintf(za, sizeof za, "%04d-%02d-%02d %02d:%02d", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute);
    MessageBeep(MB_ICONASTERISK);
    Json j; j.m("t", std::string("oyunSonuc")).m("zaman", std::string(za)).n("hiz", o.hiz).m("bas", axg::tarihYaz(o.basSaat)).m("son", axg::tarihYaz(o.sonSaat)).n("sure", o.olculenSure).i("nokta", o.noktaSayisi).i("yeniden", o.yenidenBasladi).b("tekli", tekli)
        .n("enAzMB", or_.empty() ? -1 : enAz).n("sayfaOrt", sayfaN ? sayfaT / sayfaN : -1).i("tasmaSn", tasma).n("saatOran", bN && sN ? 100 * (sT / sN) / (bT / bN) : -1).n("saatSon", sN ? sT / sN : -1).n("arkaCpu", std::max(0.0, kul - oyunCpu)).n("oyunCpu", oyunCpu).n("oyunMB", oyunMB).i("kucukSn", kucuk)
        .ham("kur", kur).m("mod", modDurumu()).ham("cpuListe", kullananJson(f, false, 6)).ham("bellekListe", kullananJson(f, true, 6));
    gonder(j.son());
}
