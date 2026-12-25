#pragma once
#include "ortak.hpp"
#include <pdh.h>
#include <pdhmsg.h>
struct Kuyruk {   // büyüyen log dosyasını sondan okur; dosya sıfırlanırsa baştan başlar
    std::wstring yol; int64_t yer = 0; std::string yarim;
    explicit Kuyruk(const std::wstring& y) : yol(y) { WIN32_FILE_ATTRIBUTE_DATA d; if (GetFileAttributesExW(y.c_str(), GetFileExInfoStandard, &d)) yer = ((int64_t)d.nFileSizeHigh << 32) | d.nFileSizeLow; }
    template <class F> void oku(F f) {
        HANDLE h = CreateFileW(yol.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, 0, OPEN_EXISTING, 0, 0); if (h == INVALID_HANDLE_VALUE) return;
        LARGE_INTEGER b; GetFileSizeEx(h, &b); if (b.QuadPart < yer) { yer = 0; yarim.clear(); }
        if (b.QuadPart - yer > 8 << 20) { yer = b.QuadPart - (8 << 20); yarim.clear(); }
        LARGE_INTEGER p; p.QuadPart = yer; SetFilePointerEx(h, p, 0, FILE_BEGIN); char t[65536]; DWORD n;
        while (ReadFile(h, t, sizeof t, &n, 0) && n) { yer += n; yarim.append(t, n); }
        CloseHandle(h); size_t a = 0, z; while ((z = yarim.find('\n', a)) != std::string::npos) { f(yarim.data() + a, z - a); a = z + 1; } yarim.erase(0, a); if (yarim.size() > 1 << 20) yarim.clear();
    }
};

struct Sayac {    // performans sayaçları; İngilizce adla açılır, Türkçe Windows'ta da çalışır
    PDH_HQUERY q = 0; PDH_HCOUNTER saat = 0, sayfa = 0;
    Sayac() { if (PdhOpenQueryW(0, 0, &q) == ERROR_SUCCESS) { if (PdhAddEnglishCounterW(q, L"\\Processor Information(_Total)\\% Processor Performance", 0, &saat)) saat = 0; if (PdhAddEnglishCounterW(q, L"\\Memory\\Pages Input/sec", 0, &sayfa)) sayfa = 0; PdhCollectQueryData(q); } }
    ~Sayac() { if (q) PdhCloseQuery(q); }
    void al() { if (q) PdhCollectQueryData(q); }
    double oku(PDH_HCOUNTER c) { PDH_FMT_COUNTERVALUE v; if (!c || PdhGetFormattedCounterValue(c, PDH_FMT_DOUBLE | PDH_FMT_NOCAP100, 0, &v) || v.CStatus > 1) return -1; return v.doubleValue; }
};

// system.log içinde bir anahtarın son değerini verir.
inline std::string logSon(const std::string& s, const char* a) { size_t p = s.rfind(a); if (p == std::string::npos) return {}; p += strlen(a); size_t z = s.find_first_of("\r\n", p); return s.substr(p, z == std::string::npos ? z : z - p); }
