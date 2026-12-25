// Bilgisayarın okunması. Yalnız okur; hiçbir ayarı değiştirmez, oyunun belleğine dokunmaz.
#include "ortak.hpp"
#include <iphlpapi.h>
#include <tlhelp32.h>
#include <psapi.h>
#include <shlobj.h>
#include <winioctl.h>
#include <powrprof.h>
#include <dxgi.h>
#include <mutex>
#include <map>
#include <algorithm>
#include "sistem.hpp"
#include "izci.hpp"
#include "duzelt.hpp"

std::string u8(const std::wstring& w) { if (w.empty()) return {}; int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), 0, 0, 0, 0); std::string s(n, 0); WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), &s[0], n, 0, 0); return s; }
std::wstring u16(const std::string& s) { if (s.empty()) return {}; int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), 0, 0); std::wstring w(n, 0); MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], n); return w; }

static std::wstring regMetin(HKEY k, const wchar_t* yol, const wchar_t* ad) {
    wchar_t b[1024]; DWORD n = sizeof b;
    if (RegGetValueW(k, yol, ad, RRF_RT_REG_SZ, 0, b, &n) != ERROR_SUCCESS) return L"";
    std::wstring s = b; while (!s.empty() && s.back() == L' ') s.pop_back(); return s;
}

std::string dosyaOku(const std::wstring& yol, int64_t enCok) {
    HANDLE h = CreateFileW(yol.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, 0, OPEN_EXISTING, 0, 0);
    if (h == INVALID_HANDLE_VALUE) return {};
    LARGE_INTEGER b; GetFileSizeEx(h, &b); std::string s((size_t)std::min<int64_t>(b.QuadPart, enCok), 0); DWORD o = 0;
    if (!s.empty()) ReadFile(h, &s[0], (DWORD)s.size(), &o, 0);
    s.resize(o); CloseHandle(h); return s;
}

std::wstring belgelerHoi4() {
    static std::wstring y;
    if (y.empty()) { PWSTR p = 0; if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Documents, 0, 0, &p))) y = std::wstring(p) + L"\\Paradox Interactive\\Hearts of Iron IV"; CoTaskMemFree(p); }
    return y;
}
DWORD hoi4Pid() {
    HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0); if (s == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32W e; e.dwSize = sizeof e; DWORD pid = 0;
    for (BOOL v = Process32FirstW(s, &e); v; v = Process32NextW(s, &e)) if (!_wcsicmp(e.szExeFile, L"hoi4.exe")) { pid = e.th32ProcessID; break; }
    CloseHandle(s); return pid;
}

static uint64_t ft(const FILETIME& f) { return ((uint64_t)f.dwHighDateTime << 32) | f.dwLowDateTime; }
SurecKopya surecKopya() {
    SurecKopya k; FILETIME a, b, c; GetSystemTimes(&a, &b, &c); k.bos = ft(a); k.toplam = ft(b) + ft(c);
    HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0); if (s == INVALID_HANDLE_VALUE) return k;
    PROCESSENTRY32W e; e.dwSize = sizeof e;
    for (BOOL v = Process32FirstW(s, &e); v; v = Process32NextW(s, &e)) {
        if (!e.th32ProcessID) continue;
        HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, e.th32ProcessID); if (!h) continue;
        FILETIME x, y, kr, us; PROCESS_MEMORY_COUNTERS_EX m; m.cb = sizeof m; Surec q; q.ad = e.szExeFile; q.pid = e.th32ProcessID;
        if (GetProcessTimes(h, &x, &y, &kr, &us)) q.islemci = ft(kr) + ft(us);
        if (GetProcessMemoryInfo(h, (PROCESS_MEMORY_COUNTERS*)&m, sizeof m)) q.bellek = m.PrivateUsage;
        CloseHandle(h); k.s[q.pid] = q;
    }
    CloseHandle(s); return k;
}
// İki kopya arasında programların işlemci payı (bütün makineye göre %) ve son bellekleri.
std::vector<Kullanan> surecFark(const SurecKopya& a, const SurecKopya& b) {
    std::map<std::wstring, Kullanan> t; double top = (double)(b.toplam - a.toplam); if (top <= 0) top = 1; DWORD ben = GetCurrentProcessId();
    for (auto& p : b.s) {
        if (p.first == ben) continue;
        auto& k = t[p.second.ad]; k.ad = p.second.ad; k.pid = p.first; k.bellekMB += p.second.bellek / 1048576.0;
        auto i = a.s.find(p.first); if (i != a.s.end() && i->second.ad == p.second.ad && p.second.islemci > i->second.islemci) k.islemci += 100.0 * (p.second.islemci - i->second.islemci) / top;
    }
    std::vector<Kullanan> v; for (auto& p : t) v.push_back(p.second); return v;
}
// Görev adı yerine programın kendi adı: chrome.exe -> Google Chrome
std::wstring isimBul(const Kullanan& k) {
    static std::map<std::wstring, std::wstring> bellek; static std::mutex m; std::lock_guard<std::mutex> kl(m); auto i = bellek.find(k.ad); if (i != bellek.end()) return i->second;
    std::wstring y; HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, k.pid); if (h) { wchar_t b[1024]; DWORD n = 1024; if (QueryFullProcessImageNameW(h, 0, b, &n)) y = b; CloseHandle(h); }
    return bellek[k.ad] = gorunenAd(y, k.ad);
}
// Penceresi açık, kapatılması sakıncasız programlar
static std::string acikProgramlar(std::vector<Kullanan> v) {
    static std::map<DWORD, bool> pen; pen.clear(); EnumWindows([](HWND h, LPARAM) -> BOOL { if (IsWindowVisible(h) && !GetWindow(h, GW_OWNER) && GetWindowTextLengthW(h) > 0) { DWORD p; GetWindowThreadProcessId(h, &p); pen[p] = true; } return TRUE; }, 0);
    std::map<std::wstring, bool> ad; for (auto& s : surecKopya().s) if (pen.count(s.first)) ad[s.second.ad] = true;
    std::sort(v.begin(), v.end(), [](const Kullanan& a, const Kullanan& b) { return a.bellekMB + 100 * a.islemci > b.bellekMB + 100 * b.islemci; }); std::vector<std::string> o;
    for (auto& k : v) if (o.size() < 8 && ad.count(k.ad) && kapatilabilir(k.ad) && (k.bellekMB > 150 || k.islemci > 1)) o.push_back(Json().m("ad", k.ad).m("isim", isimBul(k)).n("cpu", k.islemci).n("mb", k.bellekMB).son());
    return dizi(o);
}
// En güçlü ekran kartı ve oyunun kullandığı kart
struct Kart { std::wstring ad; uint64_t bellek = 0; };
static std::vector<Kart> kartlar() {
    std::vector<Kart> v; IDXGIFactory1* f = 0; HMODULE m = LoadLibraryW(L"dxgi.dll"); using F = HRESULT(WINAPI*)(REFIID, void**); auto y = m ? (F)(void*)GetProcAddress(m, "CreateDXGIFactory1") : 0; IID id; IIDFromString(L"{770aae78-f26f-4dba-a829-253c83d1b387}", &id);
    if (y && SUCCEEDED(y(id, (void**)&f)) && f) { IDXGIAdapter1* a = 0; for (UINT i = 0; f->EnumAdapters1(i, &a) == S_OK; i++) { DXGI_ADAPTER_DESC1 d; if (SUCCEEDED(a->GetDesc1(&d)) && !(d.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)) v.push_back({d.Description, (uint64_t)d.DedicatedVideoMemory}); a->Release(); } f->Release(); }
    return v;
}
static bool steamIndiriyor() {
    HKEY k; if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam\\Apps", 0, KEY_READ, &k)) return false; wchar_t b[64]; bool r = false;
    for (DWORD i = 0, n = 64; RegEnumKeyExW(k, i, b, &n, 0, 0, 0, 0) == ERROR_SUCCESS; i++, n = 64) { DWORD v = 0, s = sizeof v; if (RegGetValueW(k, b, L"Updating", RRF_RT_REG_DWORD, 0, &v, &s) == ERROR_SUCCESS && v) { r = true; break; } }
    RegCloseKey(k); return r;
}
std::string kullananJson(std::vector<Kullanan> v, bool bellek, size_t kac) {
    std::sort(v.begin(), v.end(), [&](const Kullanan& a, const Kullanan& b) { return bellek ? a.bellekMB > b.bellekMB : a.islemci > b.islemci; });
    std::vector<std::string> o;
    for (auto& k : v) { if (!_wcsicmp(k.ad.c_str(), L"hoi4.exe")) continue; if (o.size() >= kac) break; if (!bellek && k.islemci < 0.3) break; o.push_back(Json().m("ad", k.ad).m("isim", isimBul(k)).n("cpu", k.islemci).n("mb", k.bellekMB).b("kapat", kapatilabilir(k.ad)).son()); }
    return dizi(o);
}

// ---- RAM modülleri (SMBIOS tip 17) ----
static std::string ramModulleri() {
    DWORD n = GetSystemFirmwareTable(0x52534D42, 0, 0, 0); if (n < 16 || n > 4 << 20) return "[]";
    std::vector<BYTE> b(n); if (GetSystemFirmwareTable(0x52534D42, 0, b.data(), n) != n) return "[]";
    DWORD uz = *(DWORD*)&b[4]; size_t p = 8, son = std::min<size_t>(n, 8 + (size_t)uz); std::vector<std::string> o;
    while (p + 4 <= son) {
        BYTE tip = b[p], len = b[p + 1]; if (len < 4 || p + len > son) break; size_t q = p + len;
        std::vector<std::string> m; while (q < son && b[q]) { std::string x; while (q < son && b[q]) x += (char)b[q++]; q++; m.push_back(x); }
        if (m.empty()) q++;
        q++;
        if (tip == 17 && len >= 0x17) {
            auto w = [&](int k) { return k + 1 < len ? (int)*(WORD*)&b[p + k] : 0; };
            int64_t mb = w(0x0C); if (mb == 0x7FFF && len >= 0x20) mb = *(DWORD*)&b[p + 0x1C] & 0x7FFFFFFF; else if (mb & 0x8000) mb = (mb & 0x7FFF) / 1024;
            if (mb > 0 && mb != 0xFFFF) {
                BYTE d = b[p + 0x12]; std::string ddr = d == 0x18 ? "DDR3" : d == 0x1A ? "DDR4" : d == 0x22 ? "DDR5" : d == 0x1E ? "LPDDR4" : d == 0x23 ? "LPDDR5" : "";
                int parca = len > 0x1A ? b[p + 0x1A] : 0; std::string pn = parca > 0 && parca <= (int)m.size() ? m[parca - 1] : ""; while (!pn.empty() && pn.back() == ' ') pn.pop_back();
                for (char& c : pn) if ((unsigned char)c > 126 || (unsigned char)c < 32) c = '?';
                o.push_back(Json().i("mb", mb).m("tur", ddr).i("nominal", w(0x15)).i("calisan", len > 0x21 ? w(0x20) : 0).m("parca", pn).son());
            }
        }
        if (tip == 127) break;
        p = q;
    }
    return dizi(o);
}

// ---- Disk ----
static std::string diskBilgi(const std::wstring& yol, const char* ne) {
    if (yol.size() < 2 || yol[1] != L':') return "";
    std::wstring kok = yol.substr(0, 2); ULARGE_INTEGER bos{}, top{}; GetDiskFreeSpaceExW((kok + L"\\").c_str(), &bos, &top, 0);
    HANDLE h = CreateFileW((L"\\\\.\\" + kok).c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_EXISTING, 0, 0); int ssd = -1;
    if (h != INVALID_HANDLE_VALUE) {
        STORAGE_PROPERTY_QUERY s{}; s.PropertyId = StorageDeviceSeekPenaltyProperty; s.QueryType = PropertyStandardQuery; DEVICE_SEEK_PENALTY_DESCRIPTOR d{}; DWORD n = 0;
        if (DeviceIoControl(h, IOCTL_STORAGE_QUERY_PROPERTY, &s, sizeof s, &d, sizeof d, &n, 0) && n >= sizeof d) ssd = d.IncursSeekPenalty ? 0 : 1;
        CloseHandle(h);
    }
    return Json().m("ne", ne).m("harf", kok).i("ssd", ssd).n("bosGB", bos.QuadPart / 1073741824.0).son();
}
std::wstring hoi4Kurulum() {
    std::wstring st = regMetin(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", L"SteamPath"); if (st.empty()) return L"";
    for (auto& c : st) if (c == L'/') c = L'\\';
    std::vector<std::wstring> k = {st}; std::string v = dosyaOku(st + L"\\steamapps\\libraryfolders.vdf", 1 << 20); size_t p = 0;
    while ((p = v.find("\"path\"", p)) != std::string::npos) { size_t a = v.find('"', p + 6), z = a == std::string::npos ? a : v.find('"', a + 1); if (z == std::string::npos) break; std::string y = v.substr(a + 1, z - a - 1), t; for (size_t i = 0; i < y.size(); i++) { t += y[i]; if (y[i] == '\\' && i + 1 < y.size() && y[i + 1] == '\\') i++; } k.push_back(u16(t)); p = z; }
    for (auto& y : k) if (GetFileAttributesW((y + L"\\steamapps\\appmanifest_394360.acf").c_str()) != INVALID_FILE_ATTRIBUTES) return y;
    return L"";
}

// ---- Ağ ----
AgBilgi agBilgi() {
    AgBilgi g; DWORD hedef = inet_addr("1.1.1.1"), idx = 0; GetBestInterface(hedef, &idx);
    ULONG n = 64 * 1024; std::vector<BYTE> b(n); ULONG bay = GAA_FLAG_INCLUDE_GATEWAYS | GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST;
    ULONG r = GetAdaptersAddresses(AF_INET, bay, 0, (IP_ADAPTER_ADDRESSES*)b.data(), &n); if (r == ERROR_BUFFER_OVERFLOW) { b.resize(n); r = GetAdaptersAddresses(AF_INET, bay, 0, (IP_ADAPTER_ADDRESSES*)b.data(), &n); }
    if (r != NO_ERROR) return g;
    IP_ADAPTER_ADDRESSES *enIyi = 0, *fiziksel = 0;
    for (auto* a = (IP_ADAPTER_ADDRESSES*)b.data(); a; a = a->Next) {
        if (a->OperStatus != IfOperStatusUp || a->IfType == IF_TYPE_SOFTWARE_LOOPBACK) continue;
        if (a->IfIndex == idx) enIyi = a;
        std::wstring d = a->Description; for (auto& c : d) c = towlower(c);
        bool sanal = d.find(L"virtual") != std::wstring::npos || d.find(L"hyper-v") != std::wstring::npos || d.find(L"vmware") != std::wstring::npos || d.find(L"tap-") != std::wstring::npos || d.find(L"wireguard") != std::wstring::npos;
        if (!sanal && (a->IfType == IF_TYPE_ETHERNET_CSMACD || a->IfType == IF_TYPE_IEEE80211) && a->FirstGatewayAddress && (!fiziksel || a->Ipv4Metric < fiziksel->Ipv4Metric)) fiziksel = a;
    }
    if (enIyi && fiziksel && enIyi != fiziksel) g.vpn = true;
    IP_ADAPTER_ADDRESSES* f = fiziksel ? fiziksel : enIyi; if (!f) return g;
    g.var = true; g.ad = f->Description; g.wifi = f->IfType == IF_TYPE_IEEE80211; g.mbps = f->ReceiveLinkSpeed == ~0ull ? 0 : f->ReceiveLinkSpeed / 1e6; g.idx = f->IfIndex;
    if (g.vpn) g.vpnAd = enIyi->Description;
    if (f->FirstGatewayAddress && f->FirstGatewayAddress->Address.lpSockaddr->sa_family == AF_INET) g.gecit = ((sockaddr_in*)f->FirstGatewayAddress->Address.lpSockaddr)->sin_addr.S_un.S_addr;
    return g;
}

void sistemTara(const Gonder& gonder) {
    Json j; j.m("t", std::string("sistem"));
    const wchar_t* cv = L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion"; DWORD yapi = _wtoi(regMetin(HKEY_LOCAL_MACHINE, cv, L"CurrentBuildNumber").c_str());
    j.m("windows", std::string(yapi >= 22000 ? "Windows 11" : "Windows 10") + " " + u8(regMetin(HKEY_LOCAL_MACHINE, cv, L"DisplayVersion")));
    j.m("islemci", regMetin(HKEY_LOCAL_MACHINE, L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", L"ProcessorNameString"));
    DWORD n = 0; GetLogicalProcessorInformation(0, &n); std::vector<SYSTEM_LOGICAL_PROCESSOR_INFORMATION> li(n / sizeof(SYSTEM_LOGICAL_PROCESSOR_INFORMATION) + 1); int cek = 0;
    if (GetLogicalProcessorInformation(li.data(), &n)) for (size_t i = 0; i < n / sizeof li[0]; i++) if (li[i].Relationship == RelationProcessorCore) cek++;
    SYSTEM_INFO si; GetSystemInfo(&si); j.i("cekirdek", cek).i("izlek", si.dwNumberOfProcessors);
    MEMORYSTATUSEX ms; ms.dwLength = sizeof ms; GlobalMemoryStatusEx(&ms);
    j.n("ramGB", ms.ullTotalPhys / 1073741824.0).n("bosMB", ms.ullAvailPhys / 1048576.0).n("sayfaGB", (ms.ullTotalPageFile > ms.ullTotalPhys ? ms.ullTotalPageFile - ms.ullTotalPhys : 0) / 1073741824.0).ham("moduller", ramModulleri());
    std::wstring gpu; DISPLAY_DEVICEW dd; dd.cb = sizeof dd; for (DWORD i = 0; EnumDisplayDevicesW(0, i, &dd, 0); i++) if (dd.StateFlags & DISPLAY_DEVICE_PRIMARY_DEVICE) gpu = dd.DeviceString;
    j.m("ekran", gpu);

    SYSTEM_POWER_STATUS ps{}; GetSystemPowerStatus(&ps); bool pilVar = !(ps.BatteryFlag & 128) && ps.BatteryFlag != 255; j.b("dizustu", pilVar).b("pilde", pilVar && ps.ACLineStatus == 0);
    GUID* pg = 0; std::wstring pad; std::string ptur = "ozel";
    if (PowerGetActiveScheme(0, &pg) == ERROR_SUCCESS && pg) {
        static const GUID GD = {0x381b4222, 0xf694, 0x41f0, {0x96, 0x85, 0xff, 0x5b, 0xb2, 0x60, 0xdf, 0x2e}}, GY = {0x8c5e7fda, 0xe8bf, 0x4a96, {0x9a, 0x85, 0xa6, 0xe2, 0x3a, 0x8c, 0x63, 0x5c}}, GT = {0xa1841308, 0x3541, 0x4fab, {0xbc, 0x81, 0xf7, 0x15, 0x56, 0xf2, 0x0b, 0x4a}};
        if (*pg == GD) ptur = "dengeli"; else if (*pg == GY) ptur = "yuksek"; else if (*pg == GT) ptur = "tasarruf";
        wchar_t ab[256] = L""; DWORD an = sizeof ab; if (PowerReadFriendlyName(0, pg, 0, 0, (UCHAR*)ab, &an) == ERROR_SUCCESS) pad = ab; LocalFree(pg);
    }
    j.m("gucAd", pad).m("gucTur", ptur);

    std::wstring h4 = belgelerHoi4(), kur = hoi4Kurulum(); std::vector<std::string> ds; std::string d1 = diskBilgi(kur, "HOI4"), d2 = diskBilgi(h4, "Kayıtlar");
    if (!d1.empty()) ds.push_back(d1);
    if (!d2.empty()) ds.push_back(d2);
    j.ham("diskler", dizi(ds)).b("hoi4Kurulu", !kur.empty()).b("belgeOneDrive", h4.find(L"OneDrive") != std::wstring::npos);

    std::string sl = dosyaOku(h4 + L"\\logs\\system.log", 4 << 20); j.ham("kur", kurulumOku()).ham("eski", kurulumEski()).b("kurDegisti", kurulumDegisti()).m("cozunurluk", logSon(sl, "Resolution="));
    // "Version: Operation Postern v1.20.2.1.0f3f (3e7a) build time: ...": parantez içi, modla birlikte hesaplanan sağlama.
    std::string sv = logSon(sl, "Version: "); size_t v0 = sv.find(" v"), pa = sv.find('('), pk = sv.find(')'); std::string ver; if (v0 != std::string::npos && pa != std::string::npos && pk != std::string::npos && pa > v0) { ver = sv.substr(v0 + 2, pa - v0 - 3); int nk = 0; for (size_t q = 0; q < ver.size(); q++) if (ver[q] == '.' && ++nk == 3) { ver.resize(q); break; } }
    j.m("surum", ver).m("saglama", pa != std::string::npos && pk != std::string::npos && pk > pa ? sv.substr(pa + 1, pk - pa - 1) : std::string());
    // HOI4 zayıf ekran kartında mı çalışıyor (iki kartlı laptoplar)
    std::string kul4 = logSon(sl, "Video adapter: "); std::wstring guclu; uint64_t enCok = 0, oyunKart = 0; for (auto& q : kartlar()) { if (q.bellek > enCok) { enCok = q.bellek; guclu = q.ad; } if (u8(q.ad) == kul4) oyunKart = std::max(oyunKart, q.bellek); }
    j.m("oyunKarti", kul4).m("gucluKart", guclu).b("yanlisKart", !kul4.empty() && !guclu.empty() && kul4 != u8(guclu) && oyunKart * 2 < enCok).b("gpuYapildi", tekAyarYapildi("gpu")).b("dvrAcik", dvrAcik()).b("dvrYapildi", tekAyarYapildi("dvr")).b("steamIndiriyor", steamIndiriyor());
    AgBilgi a = agBilgi(); Json aj; aj.b("var", a.var).b("wifi", a.wifi).m("ad", a.ad).n("mbps", a.mbps).b("vpn", a.vpn).m("vpnAd", a.vpnAd); j.ham("ag", aj.son());

    SurecKopya k1 = surecKopya(); for (int i = 0; i < 30 && !g_dur; i++) Sleep(100); SurecKopya k2 = surecKopya(); auto f = surecFark(k1, k2);
    double kul = 0; if (k2.toplam > k1.toplam) kul = 100.0 * (1 - (double)(k2.bos - k1.bos) / (k2.toplam - k1.toplam)); double oyun = 0; for (auto& x : f) if (!_wcsicmp(x.ad.c_str(), L"hoi4.exe")) oyun = x.islemci;
    j.n("arkaCpu", std::max(0.0, kul - oyun)).ham("cpuListe", kullananJson(f, false, 6)).ham("bellekListe", kullananJson(f, true, 6)).ham("programlar", acikProgramlar(f)).b("hoi4", hoi4Pid() != 0);
    gonder(j.son());
}
