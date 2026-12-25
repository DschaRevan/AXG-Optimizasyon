// Ayar değiştiren tek dosya. Kural: önce eski değer diske yazılır, sonra değiştirilir; geri alma eski değeri kullanır.
#include "duzelt.hpp"
#include <powrprof.h>
#include <shellapi.h>
#include <tlhelp32.h>
#include <mutex>
#include <thread>
#include <memory>
#include <map>
#include <cmath>
#include "sistem.hpp"
#include "ping.hpp"
#include "hiz.hpp"
#include "kiyas.hpp"
#include "izle.hpp"
#include "izci.hpp"
#include "ayar.hpp"

static const GUID GUC_YUKSEK = {0x8c5e7fda, 0xe8bf, 0x4a96, {0x9a, 0x85, 0xa6, 0xe2, 0x3a, 0x8c, 0x63, 0x5c}};
static std::string metin(const char* s) { return s; }
static std::string guidYaz(const GUID& g) { wchar_t b[64]; StringFromGUID2(g, b, 64); return u8(b); }
static bool gucOku(GUID& g) { GUID* p = 0; if (PowerGetActiveScheme(0, &p) != ERROR_SUCCESS || !p) return false; g = *p; LocalFree(p); return true; }
static bool gucVar(const GUID& g) { wchar_t b[256]; DWORD n = sizeof b; return PowerReadFriendlyName(0, &g, 0, 0, (UCHAR*)b, &n) == ERROR_SUCCESS; }

// ---- Geri alma günlüğü: program ya da bilgisayar kapanırsa sonraki açılışta okunur ----
static std::wstring gunlukYol() { return g_klasor + L"\\geri-al.txt"; }
static std::map<std::string, std::string> satirlar(const std::string& s) { std::map<std::string, std::string> m; size_t a = 0; while (a < s.size()) { size_t z = s.find('\n', a); if (z == std::string::npos) z = s.size(); size_t e = s.find('=', a); if (e != std::string::npos && e < z) m[s.substr(a, e - a)] = s.substr(e + 1, z - e - 1); a = z + 1; } return m; }
static bool yazSatirlar(const std::wstring& y, const std::map<std::string, std::string>& m) { if (m.empty()) { DeleteFileW(y.c_str()); return true; } std::string s; for (auto& p : m) s += p.first + "=" + p.second + "\n"; return dosyaYaz(y, s); }

static std::string gucAc() {
    GUID e; if (!gucOku(e)) return "hata"; if (IsEqualGUID(e, GUC_YUKSEK)) return "zaten"; if (!gucVar(GUC_YUKSEK)) return "yok";
    auto g = satirlar(dosyaOku(gunlukYol(), 65536)); if (!g.count("guc")) { g["guc"] = guidYaz(e); if (!yazSatirlar(gunlukYol(), g)) return "hata"; }
    return PowerSetActiveScheme(0, &GUC_YUKSEK) == ERROR_SUCCESS ? "acik" : "hata";
}
static void gucKapat() {
    auto g = satirlar(dosyaOku(gunlukYol(), 65536)); auto i = g.find("guc"); if (i == g.end()) return; GUID e, s;
    // Kullanıcı bu arada planı kendisi değiştirdiyse onun seçimi kalır.
    if (SUCCEEDED(CLSIDFromString(u16(i->second).c_str(), &e)) && gucOku(s) && IsEqualGUID(s, GUC_YUKSEK) && PowerSetActiveScheme(0, &e) != ERROR_SUCCESS) return;
    g.erase(i); yazSatirlar(gunlukYol(), g);
}
static std::string oncelikAyar(DWORD pid, bool ac) {
    HANDLE h = OpenProcess(PROCESS_SET_INFORMATION | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid); if (!h) return GetLastError() == ERROR_ACCESS_DENIED ? "yetki" : "hata";
    BOOL k = SetPriorityClass(h, ac ? ABOVE_NORMAL_PRIORITY_CLASS : NORMAL_PRIORITY_CLASS);
    PROCESS_POWER_THROTTLING_STATE p{}; p.Version = PROCESS_POWER_THROTTLING_CURRENT_VERSION; p.ControlMask = ac ? PROCESS_POWER_THROTTLING_EXECUTION_SPEED | 0x4 /* zamanlayıcı isteğini yok sayma */ : 0; p.StateMask = 0;
    if (!SetProcessInformation(h, ProcessPowerThrottling, &p, sizeof p) && ac) { p.ControlMask = PROCESS_POWER_THROTTLING_EXECUTION_SPEED; SetProcessInformation(h, ProcessPowerThrottling, &p, sizeof p); }
    CloseHandle(h); return !k ? "hata" : ac ? "acik" : "kapali";
}
static std::wstring surecYolu(const wchar_t* ad) {
    HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0); if (s == INVALID_HANDLE_VALUE) return L""; PROCESSENTRY32W e; e.dwSize = sizeof e; std::wstring y;
    for (BOOL v = Process32FirstW(s, &e); v && y.empty(); v = Process32NextW(s, &e)) if (!_wcsicmp(e.szExeFile, ad)) { HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, e.th32ProcessID); if (h) { wchar_t b[1024]; DWORD n = 1024; if (QueryFullProcessImageNameW(h, 0, b, &n)) y = b; CloseHandle(h); } }
    CloseHandle(s); return y;
}
static bool baslat(const std::wstring& yol, const wchar_t* arg) { return (INT_PTR)ShellExecuteW(0, L"open", yol.c_str(), arg, 0, SW_SHOWMINNOACTIVE) > 32; }
static std::string onedriveKapat() {
    std::wstring y = surecYolu(L"OneDrive.exe"); if (y.empty()) return "yok";
    auto g = satirlar(dosyaOku(gunlukYol(), 65536)); g["onedrive"] = u8(y); if (!yazSatirlar(gunlukYol(), g)) return "hata";
    return baslat(y, L"/shutdown") ? "acik" : "hata";
}
static void onedriveAc() { auto g = satirlar(dosyaOku(gunlukYol(), 65536)); auto i = g.find("onedrive"); if (i == g.end()) return; if (surecYolu(L"OneDrive.exe").empty()) baslat(u16(i->second), L"/background"); g.erase(i); yazSatirlar(gunlukYol(), g); }

// ---- Bekçi ----
static std::mutex b_m; static ModAyar b_ayar; static Gonder b_gonder; static std::thread b_t; static std::atomic<bool> b_bit{false}, b_ask{false}; static std::string b_guc = "kapali", b_onc = "kapali", b_od = "kapali";
static DWORD b_pid = 0;
static void durumYolla() { std::lock_guard<std::mutex> k(b_m); if (b_gonder) b_gonder(Json().m("t", metin("mod")).b("hoi4", b_pid != 0).m("guc", b_guc).m("oncelik", b_onc).m("onedrive", b_od).son()); }
std::string modDurumu() { std::lock_guard<std::mutex> k(b_m); std::string s; if (b_guc == "acik") s += "guc"; if (b_onc == "acik") s += (s.empty() ? "" : "+") + metin("oncelik"); if (b_od == "acik") s += (s.empty() ? "" : "+") + metin("onedrive"); return s; }

struct Izleme {   // RP boyunca saniyede bir hafif ölçüm
    axg::OlayBulucu o; std::unique_ptr<Pingci> mod, dis; Sayac sy; axg::HizOlcer h; std::vector<Kuyruk> k; double t0 = anSaniye(), sonSurec = 0; SurecKopya on; double arka = -1; std::string csv = "saniye;oyun_tarihi;modem_ms;dis_ms;bos_ram_mb;arka_islemci;islemci_saati\n"; SYSTEMTIME bas; std::vector<std::pair<double, std::string>> suclu; size_t gonderilen = 0; double sonGon = 0;
    Izleme() { GetLocalTime(&bas); h.pencere = 1e12; AgBilgi a = agBilgi(); const char* ad[3] = AXG_HEDEF; if (a.gecit) mod.reset(new Pingci(a.gecit, 1, false)); dis.reset(new Pingci(inet_addr(ad[0]), 1, false)); std::wstring lk = belgelerHoi4() + L"\\logs\\"; for (auto* x : {L"game.log", L"ai.log", L"error.log"}) k.emplace_back(lk + x); on = surecKopya(); }
    void tik() {
        double t = anSaniye() - t0; for (auto& d : k) d.oku([&](const char* p, size_t n) { axg::Satir s; if (axg::satirCoz(p, n, s)) h.satir(s); });
        if (t - sonSurec >= 5) { sonSurec = t; SurecKopya y = surecKopya(); auto f = surecFark(on, y); double kul = y.toplam > on.toplam ? 100.0 * (1 - (double)(y.bos - on.bos) / (y.toplam - on.toplam)) : 0, oy = 0; const Kullanan* en = 0; for (auto& x : f) if (!_wcsicmp(x.ad.c_str(), L"hoi4.exe")) oy = x.islemci; else if (!en || x.islemci > en->islemci) en = &x; arka = std::max(0.0, kul - oy); if (arka > 25 && en) suclu.push_back({t, u8(isimBul(*en))}); on = y; }
        sy.al(); MEMORYSTATUSEX ms; ms.dwLength = sizeof ms; GlobalMemoryStatusEx(&ms); axg::IzOrnek x; x.t = t; x.modem = mod ? mod->sonuncu() : -2; x.dis = dis->sonuncu(); x.bosMB = ms.ullAvailPhys / 1048576.0; x.arkaCpu = arka; x.saat = sy.oku(sy.saat); x.oyunSaati = h.sonTarih(); o.ornek(x);
        char b[160]; snprintf(b, sizeof b, "%.0f;%s;%.1f;%.1f;%.0f;%.1f;%.0f\n", t, x.oyunSaati ? axg::tarihYaz(x.oyunSaati).c_str() : "", x.modem, x.dis, x.bosMB, x.arkaCpu, x.saat); if (csv.size() < 8 << 20) csv += b;
    }
    std::string json(bool bitti) {
        std::vector<std::string> v; for (auto& q : o.olaylar) { std::string kim; if (!strcmp(q.tur, "arka")) for (auto& s : suclu) if (s.first >= q.bas - 6 && s.first <= q.son + 6) kim = s.second; v.push_back(Json().m("tur", metin(q.tur)).n("bas", q.bas).n("sure", q.son - q.bas).n("tepe", q.tepe).b("suruyor", q.suruyor).m("kim", kim).son()); }
        if (v.size() > 200) v.erase(v.begin(), v.end() - 200);
        auto d = axg::pingOzetle(dis->kopya()); axg::PingOzet m; if (mod) m = axg::pingOzetle(mod->kopya()); char z[32]; snprintf(z, sizeof z, "%04d-%02d-%02d %02d:%02d:%02d", bas.wYear, bas.wMonth, bas.wDay, bas.wHour, bas.wMinute, bas.wSecond);
        return Json().m("t", metin("izle")).b("bitti", bitti).m("bas", metin(z)).n("sure", anSaniye() - t0).ham("olaylar", dizi(v)).n("disKayip", d.kayip).n("disOrt", d.ortanca).n("modemKayip", mod ? m.kayip : -1).m("tarih", h.sonTarih() ? axg::tarihYaz(h.sonTarih()) : "").n("anlik", h.anlik()).son();
    }
    void bitir() { o.bitir(); CreateDirectoryW((g_klasor + L"\\izleme").c_str(), 0); wchar_t y[80]; swprintf(y, 80, L"\\izleme\\rp-%04d%02d%02d-%02d%02d.csv", bas.wYear, bas.wMonth, bas.wDay, bas.wHour, bas.wMinute); dosyaYaz(g_klasor + y, "\xEF\xBB\xBF" + csv); }
};

static void geriAlHepsi(DWORD pid) { gucKapat(); if (pid) oncelikAyar(pid, false); onedriveAc(); std::lock_guard<std::mutex> k(b_m); b_guc = b_onc = b_od = "kapali"; }
static void bekciDongu() {
    std::unique_ptr<Izleme> iz; double son = 0; ModAyar u; DWORD upid = 0; std::string sonDurum;
    while (!b_bit) {
        Sleep(200); double t = anSaniye(); if (t - son < 1) continue;
        son = t; DWORD pid = hoi4Pid(); ModAyar a; { std::lock_guard<std::mutex> k(b_m); a = b_ayar; b_pid = pid; }
        if (!b_ask) {
            if (pid != upid) { std::lock_guard<std::mutex> k(b_m); b_onc = "kapali"; u.oncelik = false; }
            std::string g, o, d; bool gi = a.guc && pid, oi = a.oncelik && pid, di = a.onedrive && pid;
            if (gi != u.guc) { if (gi) g = gucAc(); else { gucKapat(); g = "kapali"; } u.guc = gi; }
            if (oi != u.oncelik) { o = pid ? oncelikAyar(pid, oi) : "kapali"; u.oncelik = oi; }
            if (di != u.onedrive) { if (di) d = onedriveKapat(); else { onedriveAc(); d = "kapali"; } u.onedrive = di; }
            { std::lock_guard<std::mutex> k(b_m); if (!g.empty()) b_guc = g; if (!o.empty()) b_onc = o; if (!d.empty()) b_od = d; } upid = pid;
        } else u = ModAyar();
        if (a.izle && pid && !iz) iz.reset(new Izleme());
        if (iz) { if (!pid || !a.izle) { iz->bitir(); b_gonder(iz->json(true)); iz.reset(); } else { iz->tik(); if (t - iz->sonGon >= 3) { iz->sonGon = t; b_gonder(iz->json(false)); } } }
        std::string dd; { std::lock_guard<std::mutex> k(b_m); dd = b_guc + b_onc + b_od + (pid ? "1" : "0"); } if (dd != sonDurum) { sonDurum = dd; durumYolla(); }
    }
    if (iz) { iz->bitir(); b_gonder(iz->json(true)); }
    geriAlHepsi(hoi4Pid());
}
void bekciBaslat(const Gonder& g) { if (b_t.joinable()) return; b_gonder = g; if (!hoi4Pid()) { gucKapat(); onedriveAc(); } b_t = std::thread(bekciDongu); }
void bekciAyarla(const ModAyar& a) { std::lock_guard<std::mutex> k(b_m); b_ayar = a; }
void bekciBitir() { b_bit = true; if (b_t.joinable()) b_t.join(); }

// ---- Kıyas testi ----
void kiyasTesti(const Gonder& gonder) {
    auto hata = [&](const char* m) { gonder(Json().m("t", metin("hata")).m("nerede", metin("kiyas")).m("metin", metin(m)).son()); };
    GUID e; bool gucOlur = gucOku(e) && !IsEqualGUID(e, GUC_YUKSEK) && gucVar(GUC_YUKSEK); { auto g = satirlar(dosyaOku(gunlukYol(), 65536)); if (g.count("guc")) gucOlur = true; }
    b_ask = true; Sleep(1300); DWORD pid = hoi4Pid(); geriAlHepsi(pid);
    axg::Kiyaslayici k; std::wstring lk = belgelerHoi4() + L"\\logs\\"; std::vector<Kuyruk> q; for (auto* a : {L"game.log", L"ai.log", L"error.log"}) q.emplace_back(lk + a);
    bool acik = false, yetki = true; double son = 0, t0 = anSaniye(), sonIler = t0; size_t sonN = 0; std::string sebep;
    while (!g_dur && !k.bitti) {
        for (auto& d : q) d.oku([&](const char* p, size_t n) { axg::Satir s; if (axg::satirCoz(p, n, s)) k.satir(s); });
        if (k.kayitDegisti) { sebep = "Test sırasında başka bir kayıt yüklendi. Kaydı açıp yeniden başlat."; break; }
        double t = anSaniye(); if (k.h.n.size() != sonN) { sonN = k.h.n.size(); sonIler = t; }
        if (t - son >= 1) {
            son = t; pid = hoi4Pid(); if (!pid && k.basladi()) { sebep = "HOI4 test bitmeden kapandı."; break; }
            if (!pid && t - t0 > 900) { sebep = "15 dakika içinde HOI4 açılmadı."; break; }
            gonder(Json().m("t", metin("kiyas")).b("hoi4", pid != 0).b("basladi", k.basladi()).i("bolum", k.bolum()).i("toplam", k.sira.size()).b("acik", acik).n("gecen", k.bolumGecen()).n("uzunluk", k.uzunluk + k.oturma).n("anlik", k.h.anlik()).m("tarih", k.h.sonTarih() ? axg::tarihYaz(k.h.sonTarih()) : "").i("tekrar", k.tekrar).n("sessiz", t - sonIler).son());
        }
        bool ol = k.acikOlmali(); if (pid && ol != acik) { acik = ol; if (gucOlur) { if (acik) gucAc(); else gucKapat(); } std::string r = oncelikAyar(pid, acik); if (r == "yetki") yetki = false; }
        Sleep(150);
    }
    geriAlHepsi(hoi4Pid()); b_ask = false;
    if (!sebep.empty()) { hata(sebep.c_str()); return; }
    if (g_dur) return;
    auto r = k.sonuc(); if (!r.var) { hata("Yeterli log satırı gelmedi, sonuç hesaplanamadı."); return; }
    std::vector<std::string> v; for (double x : k.hizlar) { char b[24]; snprintf(b, sizeof b, "%.2f", x); v.push_back(b); }
    SYSTEMTIME st; GetLocalTime(&st); char za[32]; snprintf(za, sizeof za, "%04d-%02d-%02d %02d:%02d", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute); MessageBeep(MB_ICONASTERISK);
    gonder(Json().m("t", metin("kiyasSonuc")).m("zaman", metin(za)).n("kazanc", r.kazanc).n("belirsizlik", r.belirsizlik).n("kapali", r.kapali).n("acik", r.acik).b("guc", gucOlur).b("oncelik", yetki).ham("hizlar", dizi(v)).i("tekrar", k.tekrar).son());
}

// ---- RP öncesi kontrol (20 sn) ----
void rpKontrol(const Gonder& gonder) {
    AgBilgi ag = agBilgi(); const char* ad[3] = AXG_HEDEF; std::unique_ptr<Pingci> mod(ag.gecit ? new Pingci(ag.gecit, 0.2) : 0); Pingci d(inet_addr(ad[0]), 0.2); SurecKopya k1 = surecKopya(); double t0 = anSaniye();
    auto say = [&](uint64_t& i, uint64_t& o) { MIB_IF_ROW2 r{}; r.InterfaceIndex = ag.idx; if (GetIfEntry2(&r) == NO_ERROR) { i = r.InOctets; o = r.OutOctets; return true; } return false; }; uint64_t i1 = 0, o1 = 0, i2 = 0, o2 = 0; bool sv = say(i1, o1);
    while (anSaniye() - t0 < 20 && !g_dur) { Sleep(500); gonder(Json().m("t", metin("rpk")).n("oran", (anSaniye() - t0) / 20).son()); }
    if (g_dur) return;
    double s = anSaniye() - t0; sv = say(i2, o2) && sv; SurecKopya k2 = surecKopya(); auto f = surecFark(k1, k2); d.dur(); if (mod) mod->dur(); auto od = axg::pingOzetle(d.kopya()); axg::PingOzet om; if (mod) om = axg::pingOzetle(mod->kopya());
    double kul = k2.toplam > k1.toplam ? 100.0 * (1 - (double)(k2.bos - k1.bos) / (k2.toplam - k1.toplam)) : 0, oy = 0; for (auto& x : f) if (!_wcsicmp(x.ad.c_str(), L"hoi4.exe")) oy = x.islemci;
    MEMORYSTATUSEX ms; ms.dwLength = sizeof ms; GlobalMemoryStatusEx(&ms); SYSTEM_POWER_STATUS ps{}; GetSystemPowerStatus(&ps); bool pil = !(ps.BatteryFlag & 128) && ps.BatteryFlag != 255;
    double acikDk = -1; DWORD pid = hoi4Pid(); if (pid) { HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid); FILETIME c, x, y, z, n; if (h) { if (GetProcessTimes(h, &c, &x, &y, &z)) { GetSystemTimeAsFileTime(&n); acikDk = ((((uint64_t)n.dwHighDateTime << 32) | n.dwLowDateTime) - (((uint64_t)c.dwHighDateTime << 32) | c.dwLowDateTime)) / 6e8; } CloseHandle(h); } }
    gonder(Json().m("t", metin("rpkSonuc")).b("pilde", pil && ps.ACLineStatus == 0).b("wifi", ag.wifi).b("vpn", ag.vpn).b("modemVar", om.gelen > om.giden / 2).n("modemKayip", om.kayip).n("modemP99", om.p99).n("disKayip", od.kayip).n("disPing", od.gelen ? od.ortanca : -1).n("disDalga", od.dalga).n("bosMB", ms.ullAvailPhys / 1048576.0).n("arkaCpu", std::max(0.0, kul - oy)).ham("cpuListe", kullananJson(f, false, 4)).n("inMbps", sv ? (i2 - i1) * 8 / s / 1e6 : -1).n("outMbps", sv ? (o2 - o1) * 8 / s / 1e6 : -1).n("hoi4Dk", acikDk).son());
}

// ---- Grafik ----
static std::wstring stYol() { return belgelerHoi4() + L"\\settings.txt"; }
static std::wstring pxYol() { return belgelerHoi4() + L"\\pdx_settings.txt"; }
static std::wstring eskiYol() { return g_klasor + L"\\grafik-eski.txt"; }
using Yol = std::vector<std::string>;
static const Yol Y_MSAA = {"graphics", "multi_sampling"}, Y_VS = {"graphics", "vsync"}, Y_PVS = {"Graphics", "vsync", "enabled"};
static const char* HAFIF[] = {"draw_shadows", "draw_water_reflections", "draw_weather_effects", "draw_bloom", "draw_citysprawl"};
std::string kurulumOku() {
    std::string s = dosyaOku(stYol(), 1 << 20); bool h = !s.empty(); for (auto* a : HAFIF) { std::string v = axg::ayarOku(s, {"mapRenderingOptions", a}); if (v != "no") h = false; }
    return Json().m("msaa", axg::ayarOku(s, Y_MSAA)).m("vsync", axg::ayarOku(s, Y_VS)).m("hafif", metin(s.empty() ? "" : h ? "yes" : "no")).son();
}
// Programın değiştirdiği ayarların ilk hâli: {"msaa":"8"}
std::string kurulumEski() { auto e = satirlar(dosyaOku(eskiYol(), 65536)); Json j; if (e.count("msaa")) j.m("msaa", e["msaa"]); if (e.count("vsync")) j.m("vsync", e["vsync"]); for (auto& k : e) if (k.first.rfind("draw_", 0) == 0) { j.m("hafif", metin("no")); break; } return j.son(); }
bool kurulumDegisti() { return GetFileAttributesW(eskiYol().c_str()) != INVALID_FILE_ATTRIBUTES; }
// Dosyayı yazar, geri okuyup doğrular. Yedek ilk değişiklikte alınır ve üstüne yazılmaz.
static bool guvenliYaz(const std::wstring& y, const std::string& yeni, const wchar_t* yedekAd) {
    std::wstring kl = g_klasor + L"\\yedek"; CreateDirectoryW(kl.c_str(), 0); CopyFileW(y.c_str(), (kl + L"\\" + yedekAd).c_str(), TRUE); if (GetFileAttributesW((kl + L"\\" + yedekAd).c_str()) == INVALID_FILE_ATTRIBUTES) return false;
    std::wstring g = y + L".axg"; if (!dosyaYaz(g, yeni)) return false;
    if (!MoveFileExW(g.c_str(), y.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) { DeleteFileW(g.c_str()); return false; }
    return dosyaOku(y, 1 << 20) == yeni;
}
static void kurYolla(const Gonder& g, const char* m, bool hata) { g(Json().m("t", metin("kur")).ham("kur", kurulumOku()).ham("eski", kurulumEski()).b("kurDegisti", kurulumDegisti()).b("hata", hata).m("metin", metin(m)).son()); }
static std::string degisiklik(std::string& s, std::string& p, const std::map<std::string, std::string>& m) {
    for (auto& k : m) {
        if (k.first == "msaa") { if (!axg::ayarYaz(s, Y_MSAA, k.second)) return "kenar yumuşatma satırı"; }
        else if (k.first == "vsync") { if (!axg::ayarYaz(s, Y_VS, k.second)) return "dikey eşitleme satırı"; }
        else if (k.first == "pvsync") { if (!p.empty()) axg::ayarYaz(p, Y_PVS, k.second); }
        else if (k.first.rfind("draw_", 0) == 0 && !axg::ayarYaz(s, {"mapRenderingOptions", k.first}, k.second)) return k.first + " satırı";
    }
    return "";
}
static bool uygulaGrafik(const std::map<std::string, std::string>& yeni, bool geri, const Gonder& g) {
    if (hoi4Pid()) { kurYolla(g, "HOI4 açık. Oyun kapanırken ayar dosyasını kendisi yazar, önce oyunu kapat.", true); return false; }
    std::string s = dosyaOku(stYol(), 1 << 20), p = dosyaOku(pxYol(), 1 << 20), s0 = s, p0 = p; if (s.empty()) { kurYolla(g, "HOI4'ün settings.txt dosyası bulunamadı.", true); return false; }
    if (!geri) { auto e = satirlar(dosyaOku(eskiYol(), 65536)); for (auto& k : yeni) if (!e.count(k.first)) { std::string v = k.first == "msaa" ? axg::ayarOku(s, Y_MSAA) : k.first == "vsync" ? axg::ayarOku(s, Y_VS) : k.first == "pvsync" ? axg::ayarOku(p, Y_PVS) : axg::ayarOku(s, {"mapRenderingOptions", k.first}); if (!v.empty()) e[k.first] = v; } if (!yazSatirlar(eskiYol(), e)) { kurYolla(g, "Eski değerler saklanamadı, hiçbir şey değiştirilmedi.", true); return false; } }
    std::string h = degisiklik(s, p, yeni); if (!h.empty()) { kurYolla(g, ("Ayar dosyasında " + h + " bulunamadı, hiçbir şey değiştirilmedi.").c_str(), true); return false; }
    if (s != s0 && !guvenliYaz(stYol(), s, L"settings.txt")) { kurYolla(g, "Ayar dosyası yazılamadı.", true); return false; }
    if (p != p0 && !guvenliYaz(pxYol(), p, L"pdx_settings.txt")) { guvenliYaz(stYol(), s0, L"settings.txt"); kurYolla(g, "Ayar dosyası yazılamadı, eski hâline döndürüldü.", true); return false; }
    return true;
}
void grafikYaz(const std::string& ne, const std::string& d, const Gonder& g) {
    std::map<std::string, std::string> m; bool ev = d == "yes", ha = d == "no";
    if (ne == "msaa" && (d == "0" || d == "2" || d == "4" || d == "8")) m["msaa"] = d;
    else if (ne == "vsync" && (ev || ha)) m["vsync"] = m["pvsync"] = d;
    else if (ne == "hafif" && ev) for (auto* a : HAFIF) m[a] = "no";
    else if (ne == "hafif" && ha) { auto e = satirlar(dosyaOku(eskiYol(), 65536)); for (auto* a : HAFIF) m[a] = e.count(a) ? e[a] : "yes"; }
    else return;
    if (uygulaGrafik(m, false, g)) kurYolla(g, "Ayar yazıldı. HOI4'ün sonraki açılışında geçerli olur.", false);
}
void grafikGeri(const Gonder& g) { auto e = satirlar(dosyaOku(eskiYol(), 65536)); if (e.empty()) { kurYolla(g, "Geri alınacak bir grafik değişikliği yok.", false); return; } if (uygulaGrafik(e, true, g)) { DeleteFileW(eskiYol().c_str()); kurYolla(g, "Grafik ayarların ilk hâline döndü.", false); } }

// ---- Tek seferlik düzeltmeler (yalnız bu kullanıcının kayıt defteri; eski değer saklanır) ----
static const wchar_t* DVR = L"Software\\Microsoft\\Windows\\CurrentVersion\\GameDVR"; static const wchar_t* GPU = L"Software\\Microsoft\\DirectX\\UserGpuPreferences";
static std::wstring tekYol() { return g_klasor + L"\\ayar-eski.txt"; }
bool dvrAcik() { DWORD v = 0, n = sizeof v; return RegGetValueW(HKEY_CURRENT_USER, DVR, L"HistoricalCaptureEnabled", RRF_RT_REG_DWORD, 0, &v, &n) == ERROR_SUCCESS && v == 1; }
bool tekAyarYapildi(const std::string& ne) { return satirlar(dosyaOku(tekYol(), 65536)).count(ne) > 0; }
void tekAyar(const std::string& ne, bool geri, const Gonder& g) {
    auto e = satirlar(dosyaOku(tekYol(), 65536)); bool ok = false; std::wstring exe = hoi4Kurulum() + L"\\steamapps\\common\\Hearts of Iron IV\\hoi4.exe";
    if (ne == "dvr") {
        DWORD v = geri ? 1 : 0; if (geri && !e.count(ne)) return;
        if (!geri) { if (!dvrAcik()) return; e[ne] = "1"; if (!yazSatirlar(tekYol(), e)) return; }
        ok = RegSetKeyValueW(HKEY_CURRENT_USER, DVR, L"HistoricalCaptureEnabled", REG_DWORD, &v, sizeof v) == ERROR_SUCCESS;
    } else if (ne == "gpu" && GetFileAttributesW(exe.c_str()) != INVALID_FILE_ATTRIBUTES) {
        if (!geri) { wchar_t b[256] = L""; DWORD n = sizeof b; RegGetValueW(HKEY_CURRENT_USER, GPU, exe.c_str(), RRF_RT_REG_SZ, 0, b, &n); if (!e.count(ne)) e[ne] = u8(b); if (!yazSatirlar(tekYol(), e)) return; const wchar_t* y = L"GpuPreference=2;"; ok = RegSetKeyValueW(HKEY_CURRENT_USER, GPU, exe.c_str(), REG_SZ, y, (DWORD)(wcslen(y) + 1) * 2) == ERROR_SUCCESS; }
        else if (e.count(ne)) { std::wstring y = u16(e[ne]); ok = (y.empty() ? RegDeleteKeyValueW(HKEY_CURRENT_USER, GPU, exe.c_str()) : RegSetKeyValueW(HKEY_CURRENT_USER, GPU, exe.c_str(), REG_SZ, y.c_str(), (DWORD)(y.size() + 1) * 2)) == ERROR_SUCCESS; }
    }
    if (geri && ok) { e.erase(ne); yazSatirlar(tekYol(), e); }
    g(Json().m("t", metin("tek")).m("ne", ne).b("yapildi", tekAyarYapildi(ne)).b("dvrAcik", dvrAcik()).b("hata", !ok).son());
}

// ---- Program kapatma: pencereye "kapan" der; kaydedilmemiş işi olan program kendisi sorar ----
bool kapatilabilir(const std::wstring& exe) {
    std::wstring a = exe; for (auto& c : a) c = towlower(c);
    // Ses, oyun, sistem, güvenlik, senkron ve engel aşma araçlarına dokunulmaz.
    for (auto* x : {L"discord", L"steam", L"hoi4", L"axg", L"guard", L"explorer", L"warp", L"goodbyedpi", L"winws", L"zapret", L"vpn", L"wireguard", L"syncthing", L"applicationframehost", L"textinputhost", L"systemsettings", L"shellexperience", L"searchhost", L"startmenu", L"taskmgr", L"lockapp", L"securityhealth", L"msmpeng", L"defender", L"trustedinstaller", L"audiodg", L"svchost", L"dwm", L"system", L"tiworker", L"searchindexer", L"avp", L"radeon", L"nvidia", L"teamspeak"}) if (a.find(x) != std::wstring::npos) return false;
    return true;
}
std::wstring gorunenAd(const std::wstring& yol, const std::wstring& exe) {
    // Windows'un kendi görevleri: dosyadaki İngilizce açıklama oyuncuya bir şey anlatmaz.
    static const std::pair<const wchar_t*, const wchar_t*> WIN[] = {{L"MsMpEng.exe", L"Windows Defender"}, {L"MpDefenderCoreService.exe", L"Windows Defender"}, {L"TiWorker.exe", L"Windows güncellemesi"}, {L"TrustedInstaller.exe", L"Windows güncellemesi"}, {L"SearchIndexer.exe", L"Windows araması"}, {L"svchost.exe", L"Windows hizmetleri"}, {L"System", L"Windows"}, {L"dwm.exe", L"Windows masaüstü"}, {L"explorer.exe", L"Dosya Gezgini"}, {L"audiodg.exe", L"Windows ses"}};
    for (auto& w : WIN) if (!_wcsicmp(exe.c_str(), w.first)) return w.second;
    DWORD b = 0, n = GetFileVersionInfoSizeW(yol.c_str(), &b); if (n) { std::vector<BYTE> v(n); struct { WORD d, k; }* t = 0; UINT u = 0; if (GetFileVersionInfoW(yol.c_str(), 0, n, v.data()) && VerQueryValueW(v.data(), L"\\VarFileInfo\\Translation", (void**)&t, &u) && u >= 4) { wchar_t q[80]; swprintf(q, 80, L"\\StringFileInfo\\%04x%04x\\FileDescription", t->d, t->k); wchar_t* s = 0; if (VerQueryValueW(v.data(), q, (void**)&s, &u) && u > 1 && s && *s) { std::wstring r(s); if (r.size() < 48) return r; } } }
    std::wstring r = exe; if (r.size() > 4) r.resize(r.size() - 4); if (!r.empty()) r[0] = towupper(r[0]); return r;
}
struct KapatAra { std::vector<DWORD> pid; std::vector<HWND> h; };
void programKapat(const std::string& adlar, const Gonder& g) {
    std::vector<std::string> kapandi, kaldi; size_t a = 0; std::vector<std::wstring> liste; while (a < adlar.size()) { size_t z = adlar.find(';', a); if (z == std::string::npos) z = adlar.size(); std::wstring x = u16(adlar.substr(a, z - a)); if (x.size() > 4 && kapatilabilir(x)) liste.push_back(x); a = z + 1; }
    auto bul = [](const std::wstring& ad) { KapatAra k; for (auto& s : surecKopya().s) if (!_wcsicmp(s.second.ad.c_str(), ad.c_str())) k.pid.push_back(s.first); EnumWindows([](HWND h, LPARAM l) -> BOOL { auto* k = (KapatAra*)l; DWORD p; GetWindowThreadProcessId(h, &p); if (IsWindowVisible(h) && !GetWindow(h, GW_OWNER)) for (DWORD q : k->pid) if (q == p) k->h.push_back(h); return TRUE; }, (LPARAM)&k); return k; };
    for (auto& ad : liste) for (HWND h : bul(ad).h) PostMessageW(h, WM_CLOSE, 0, 0);
    for (int i = 0; i < 16 && !g_dur; i++) { Sleep(500); bool var = false; for (auto& ad : liste) if (!bul(ad).h.empty()) var = true; if (!var) break; }
    for (auto& ad : liste) (bul(ad).h.empty() ? kapandi : kaldi).push_back(Json::kac(u8(ad)));
    g(Json().m("t", metin("kapandi")).ham("kapanan", dizi(kapandi)).ham("kalan", dizi(kaldi)).son());
}
