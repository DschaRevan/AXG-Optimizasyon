# AXG Optimizasyon ve AXG Host 1.3.1

Aynı kaynaktan iki program: `AXG.exe` oyuncu için (ölçer, düzeltir, sonuç kodu verir), `AXG-Host.exe` host için (hepsi + lobi tablosu, host'luk puanı). Fark: `-DAXG_HOST` ve arayüzde `HOST`. İkisi aynı veri klasörünü kullanır, aynı anda açılmaz. Tek exe, kurulum istemez. Oyuna DLL sokmaz, belleğini okumaz, tuş basmaz.

## Derleme (Linux, MinGW)
`apt install mingw-w64 nodejs python3`, sonra `bash derle.sh`. Çıktı: `cikti/AXG.exe` ve `cikti/AXG-Host.exe`. Birim testleri derlemeden önce çalışır.
`bash derle.sh test` ayrıca Wine'da denemek için `konsol.exe`, sahte `hoi4.exe` ve sahte `OneDrive.exe` üretir. `test/ekran.py` bütün ekranları örnek veriyle çizer (Playwright).

## Dosyalar
| Dosya | İş |
|---|---|
| `src/hiz.hpp` | log satırından oyun hızı, ping istatistiği |
| `src/kiyas.hpp` | dönüşümlü aç/kapa kıyası, eğilim ayıklama |
| `src/izle.hpp` | RP sırasında olay bulma |
| `src/ayar.hpp` | HOI4 ayar dosyasında tek değer değiştirme |
| `src/sistem.cpp`, `internet.cpp`, `oyun.cpp`, `islemci.cpp` | yalnız ölçer |
| `src/duzelt.cpp` | ayar değiştiren tek dosya; geri alma günlüğü burada |
| `src/main.cpp` | pencere (WebView2) ve komut köprüsü |
| `ui/puan.js` | puan listesi, öneriler, sonuç kodu, lobi tablosu |
| `ui/emir.js` | ölçümden hüküm, sıralı emir ve değer açıklaması üretir; oyuncunun okuduğu metinlerin çoğu burada |
| `ui/index.src.html` | giriş ekranı ve bölümler; `ui/birlestir.py` iki programın sayfasını üretir |

Logo: `logo/ciz.py` SVG'leri hesaplar, `logo/ikon.py` PNG'leri ve `src/axg.ico`'yu üretir.

## Kullanıcı verisi
`%LOCALAPPDATA%\AXG Optimizasyon`: `sonuclar.json`, `izleme\*.csv`, `yedek\` (HOI4 ayarlarının ilk hâli), `geri-al.txt` (yarım kalan geçici ayarlar), `grafik-eski.txt` ve `ayar-eski.txt` (değiştirilen ayarların eski değerleri).

## Metin kuralı
Oyuncu terim bilmez. Her emir ne yapılacağını, neden gerektiğini ve oyunda neyi değiştireceğini söyler. Programın yapabildiği iş düğmeyle, yapamadığı adım adım anlatılır. Antivirüs, VPN ve DNS için kapat ya da değiştir denmez.

Yazı tipleri: Sofia Sans, Besley (SIL OFL, `ui/font`). `sdk/`: Microsoft WebView2.

## Sürüm çıkarma
`src/main.cpp` içindeki `SURUM` ve `src/axg.rc` içindeki sürüm artırılır, `main`'e gönderilir. GitHub derler ve taslak indirme sayfasını hazırlar; taslak elle yayınlanır.
