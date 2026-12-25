#pragma once
#ifndef UNICODE
#define UNICODE
#endif
#define _WIN32_WINNT 0x0A00
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <string>
#include <vector>
#include <atomic>
#include <functional>
#include <cstdint>

std::string u8(const std::wstring&);
std::wstring u16(const std::string&);

// Küçük JSON yazıcı: yalnız nesne/dizi/metin/sayı/mantıksal.
struct Json {
    std::string s; bool ilk = true;
    static std::string kac(const std::string& v) {
        std::string o = "\""; char b[8];
        for (unsigned char c : v) { if (c == '"' || c == '\\') { o += '\\'; o += (char)c; } else if (c < 32) { snprintf(b, sizeof b, "\\u%04x", c); o += b; } else o += (char)c; }
        return o + "\"";
    }
    Json& ham(const char* k, const std::string& v) { s += ilk ? "{" : ","; ilk = false; s += kac(k) + ":" + v; return *this; }
    Json& m(const char* k, const std::string& v) { return ham(k, kac(v)); }
    Json& m(const char* k, const std::wstring& v) { return ham(k, kac(u8(v))); }
    Json& n(const char* k, double v) { if (!(v == v) || v > 1e15 || v < -1e15) return ham(k, "null"); char b[40]; snprintf(b, sizeof b, "%.6g", v); for (char* p = b; *p; p++) if (*p == ',') *p = '.'; return ham(k, b); }
    Json& i(const char* k, int64_t v) { return ham(k, std::to_string(v)); }
    Json& b(const char* k, bool v) { return ham(k, v ? "true" : "false"); }
    std::string son() const { return ilk ? "{}" : s + "}"; }
};
inline std::string dizi(const std::vector<std::string>& v) { std::string o = "["; for (size_t i = 0; i < v.size(); i++) { if (i) o += ","; o += v[i]; } return o + "]"; }

using Gonder = std::function<void(const std::string&)>;
extern std::atomic<bool> g_dur;     // çalışan testi durdur

std::wstring belgelerHoi4();                      // Belgeler\Paradox Interactive\Hearts of Iron IV
DWORD hoi4Pid();                                  // 0: kapalı
void sistemTara(const Gonder&);                   // {t:"sistem",...}
void internetTesti(const Gonder&);                // {t:"net",...} / {t:"netSonuc",...}
void islemciTesti(const Gonder&);                // {t:"islemci",...} / {t:"islemciSonuc",...}
void oyunTesti(const Gonder&);                    // {t:"oyun",...} / {t:"oyunSonuc",...}
