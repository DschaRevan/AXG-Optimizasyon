#pragma once
#include "ortak.hpp"
#include <map>
struct Surec { std::wstring ad; DWORD pid = 0; uint64_t islemci = 0, bellek = 0; };
struct SurecKopya { uint64_t bos = 0, toplam = 0; std::map<DWORD, Surec> s; };
struct Kullanan { std::wstring ad; double islemci = 0, bellekMB = 0; DWORD pid = 0; };
SurecKopya surecKopya();
std::wstring isimBul(const Kullanan&);     // görev adı yerine programın kendi adı
std::vector<Kullanan> surecFark(const SurecKopya&, const SurecKopya&);
std::string kullananJson(std::vector<Kullanan>, bool bellek, size_t kac);
std::string dosyaOku(const std::wstring&, int64_t enCok);
struct AgBilgi { bool var = false, wifi = false, vpn = false; std::wstring ad, vpnAd; double mbps = 0; DWORD gecit = 0, idx = 0; };
AgBilgi agBilgi();
