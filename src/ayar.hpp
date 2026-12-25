// HOI4 ayar dosyalarında (settings.txt, pdx_settings.txt) tek bir değeri bulur ve değiştirir.
// Dosyanın geri kalanı bayt bayt aynı kalır. Windows'a bağlı değildir.
#pragma once
#include <string>
#include <vector>
#include <cstring>
namespace axg {
struct Yer { size_t bas = std::string::npos, uz = 0; bool var() const { return bas != std::string::npos; } };
// yol: {"graphics","multi_sampling"} ya da {"Graphics","vsync","enabled"}
inline Yer ayarBul(const std::string& s, const std::vector<std::string>& yol) {
    std::vector<std::string> yigin; size_t i = 0, n = s.size(); std::string son; bool esit = false;
    auto uyar = [&](const std::string& a) { if (yigin.size() + 1 != yol.size()) return false; for (size_t k = 0; k < yigin.size(); k++) if (yigin[k] != yol[k]) return false; return a == yol.back(); };
    while (i < n) {
        char c = s[i];
        if (c == '#') { while (i < n && s[i] != '\n') i++; continue; }
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') { i++; continue; }
        if (c == '=') { esit = true; i++; continue; }
        if (c == '{') { yigin.push_back(esit ? son : ""); son.clear(); esit = false; i++; continue; }
        if (c == '}') { if (!yigin.empty()) yigin.pop_back(); son.clear(); esit = false; i++; continue; }
        size_t b = i; std::string t;
        if (c == '"') { i++; while (i < n && s[i] != '"') t += s[i++]; if (i < n) i++; }
        else while (i < n && !strchr(" \t\r\n={}\"#", s[i])) t += s[i++];
        if (esit) { if (uyar(son)) return {b, i - b}; son.clear(); esit = false; } else son = t;
    }
    return {};
}
inline std::string ayarOku(const std::string& s, const std::vector<std::string>& yol) { Yer y = ayarBul(s, yol); if (!y.var()) return ""; std::string v = s.substr(y.bas, y.uz); if (v.size() >= 2 && v[0] == '"') v = v.substr(1, v.size() - 2); return v; }
inline bool ayarYaz(std::string& s, const std::vector<std::string>& yol, const std::string& deger) { Yer y = ayarBul(s, yol); if (!y.var()) return false; bool tirnak = s[y.bas] == '"'; s.replace(y.bas, y.uz, tirnak ? "\"" + deger + "\"" : deger); return true; }
}
