// Ölçüm ve düzeltme modüllerini penceresiz dener (Wine). Güç planı sahtedir, dosyada tutulur.
#include "../src/ortak.hpp"
#include "../src/duzelt.hpp"
#include "../src/sistem.hpp"
#include <cstdio>
#include <powrprof.h>
std::atomic<bool> g_dur{false}; std::wstring g_klasor = L"C:\\axgtest";
bool dosyaYaz(const std::wstring& y, const std::string& s) { HANDLE h = CreateFileW(y.c_str(), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0); if (h == INVALID_HANDLE_VALUE) return false; DWORD n = 0; bool k = WriteFile(h, s.data(), (DWORD)s.size(), &n, 0) && n == s.size(); CloseHandle(h); return k; }
static const GUID DENGE = {0x381b4222, 0xf694, 0x41f0, {0x96, 0x85, 0xff, 0x5b, 0xb2, 0x60, 0xdf, 0x2e}};
static GUID plan() { std::string s = dosyaOku(L"C:\\axgtest\\plan.bin", 64); GUID g = DENGE; if (s.size() == sizeof g) memcpy(&g, s.data(), sizeof g); return g; }
extern "C" DWORD WINAPI sahteGet(HKEY, GUID** g) { *g = (GUID*)LocalAlloc(0, sizeof(GUID)); **g = plan(); return 0; }
extern "C" DWORD WINAPI sahteSet(HKEY, const GUID* g) { dosyaYaz(L"C:\\axgtest\\plan.bin", std::string((const char*)g, sizeof *g)); return 0; }
extern "C" DWORD WINAPI sahteAd(HKEY, const GUID*, const GUID*, const GUID*, UCHAR* b, DWORD* n) { wcscpy((wchar_t*)b, L"Plan"); *n = 10; return 0; }
static void yaz(const char* ne) { DWORD p = hoi4Pid(), c = 0; if (p) { HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, 0, p); c = GetPriorityClass(h); CloseHandle(h); } bool od = false; for (auto& s : surecKopya().s) if (s.second.ad == L"OneDrive.exe") od = true; GUID g = plan(); printf("%-22s plan=%s hoi4=%d oncelik=0x%lx onedrive=%d gunluk=[%s] mod=%s\n", ne, IsEqualGUID(g, DENGE) ? "dengeli" : "yuksek", p != 0, c, od, dosyaOku(L"C:\\axgtest\\geri-al.txt", 999).substr(0, 60).c_str(), modDurumu().c_str()); fflush(stdout); }
int main(int c, char** v) {
    WSADATA w; WSAStartup(MAKEWORD(2, 2), &w); CoInitialize(0); CreateDirectoryA("C:\\axgtest", 0); std::string a = c > 1 ? v[1] : "sistem"; int n = 0;
    auto g = [&](const std::string& s) { n++; if (s.find("Sonuc") != std::string::npos || s.find("\"hata\"") != std::string::npos || a == "sistem" || a == "grafik" || a[0] == 'b' || n % 40 == 1) { puts(s.c_str()); fflush(stdout); } };
    if (a == "net") internetTesti(g); else if (a == "oyun") oyunTesti(g); else if (a == "kiyas") { bekciBaslat(g); kiyasTesti(g); bekciBitir(); yaz("kiyas bitti"); } else if (a == "rpk") rpKontrol(g); else if (a == "islemci") islemciTesti(g);
    else if (a == "grafik") { for (int i = 2; i < c; i++) { std::string k = v[i]; size_t e = k.find('='); if (k == "geri") grafikGeri(g); else grafikYaz(k.substr(0, e), k.substr(e + 1), g); } }
    else if (a == "tek") { for (int i = 2; i < c; i++) { std::string k = v[i]; bool ge = k[0] == '-'; tekAyar(ge ? k.substr(1) : k, ge, [](const std::string& s) { puts(s.c_str()); }); } }
    else if (a == "kapat") programKapat(v[2], [](const std::string& s) { puts(s.c_str()); });
    else if (a == "bekci") { yaz("once"); bekciBaslat(g); yaz("baslayinca"); ModAyar m; m.guc = m.oncelik = m.onedrive = m.izle = true; bekciAyarla(m); int sn = atoi(v[2]); for (int i = 0; i < sn; i++) { Sleep(1000); if (i % 4 == 3) yaz(("sn " + std::to_string(i + 1)).c_str()); if (c > 3 && i == sn - 1) TerminateProcess(GetCurrentProcess(), 9); } bekciBitir(); yaz("bitince"); }
    else sistemTara(g);
    printf("mesaj %d\n", n);
}
