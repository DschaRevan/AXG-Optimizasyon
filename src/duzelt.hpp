#pragma once
#include "ortak.hpp"
// Oyun modu: HOI4 açıkken geçerli, kapanınca geri alınan ayarlar.
struct ModAyar { bool guc = false, oncelik = false, onedrive = false, izle = false; };
void bekciBaslat(const Gonder&);           // arka plan döngüsünü kurar; yarım kalan ayarı geri alır
void bekciAyarla(const ModAyar&);
void bekciBitir();                         // her şeyi geri alır
std::string modDurumu();                   // şu an etkili olanlar, "guc+oncelik" gibi
void kiyasTesti(const Gonder&);            // güç ve önceliği dönüşümlü açıp kapatarak ölçer
void rpKontrol(const Gonder&);
// Kalıcı grafik ayarları (settings.txt)
std::string kurulumOku();                  // {"msaa":"8","vsync":"yes","hafif":"no"}
std::string kurulumEski();
bool kurulumDegisti();                     // geri alınabilecek bir değişiklik var mı
void grafikYaz(const std::string& ne, const std::string& deger, const Gonder&);
void grafikGeri(const Gonder&);
// Tek seferlik düzeltmeler: ne = "dvr" (arka planda ekran kaydı) ya da "gpu" (HOI4'ü güçlü ekran kartına ver)
void tekAyar(const std::string& ne, bool geri, const Gonder&);
bool tekAyarYapildi(const std::string& ne);
bool dvrAcik();
void programKapat(const std::string& adlar, const Gonder&);   // "chrome.exe;opera.exe": pencerelerine kapan der, zorlamaz
bool kapatilabilir(const std::wstring& exe);
std::wstring gorunenAd(const std::wstring& yol, const std::wstring& exe);
std::wstring hoi4Kurulum();
extern std::wstring g_klasor;
bool dosyaYaz(const std::wstring&, const std::string&);
