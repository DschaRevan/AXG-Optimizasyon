# AXG Optimizasyon

HOI4 çok oyunculu lobilerde bilgisayarın ve internetin oyuna yetişip yetişmediğini ölçer, yetişmiyorsa ne yapacağını sırayla söyler. Windows 10 ve 11 içindir.

## İndir

| Dosya | Kim için |
|---|---|
| [**AXG.exe**](https://github.com/DschaRevan/AXG-Optimizasyon/raw/main/AXG.exe) | Oyuncular |
| [**AXG-Host.exe**](https://github.com/DschaRevan/AXG-Optimizasyon/raw/main/AXG-Host.exe) | Yalnız host. Aynı program, üstüne lobi ekranı ve güvenilirlik testi |

Kurulum yok. İndirip açman yeter.

## Ne yapar
- İnterneti ve oyun hızını ölçer.
- Yalnız senin bastığın ayarları değiştirir: HOI4 grafik ayarı, Windows güç planı, arka plan ekran kaydı, ekran kartı seçimi. Eski değeri saklar, tek düğmeyle geri alır.
- İstersen gereksiz programlara kapanma isteği gönderir, zorla kapatmaz.

## Ne yapmaz
- Oyunun içine girmez, belleğini okumaz, dosyalarına ek koymaz, tuş basmaz.
- Yönetici izni istemez, Windows ile kendiliğinden başlamaz.
- Antivirüse, VPN'e ve DNS ayarına dokunmaz.
- Sonuçlarını hiçbir yere göndermez. Host'a yalnız senin kopyalayıp attığın kod gider.

## Nereye bağlanır
- `speed.cloudflare.com`: indirme ve yükleme testi.
- Modemine, 1.1.1.1, 8.8.8.8 ve 9.9.9.9 adreslerine ping.

Pencereyi Windows'un WebView2 bileşeni çizer.

## İndirdiğin dosya doğru mu
Exe'ler bu depodaki koddan GitHub'da derlenir. Parmak izini [SHA256.txt](SHA256.txt) ile karşılaştır:

    certutil -hashfile AXG.exe SHA256

Exe'ler şu an imzasız. Windows "bilinmeyen yayıncı" uyarısı verebilir.

## Notlar hakkında
Düşük not ceza sebebi değildir. Harf sınırlarının çoğu başlangıç tahminidir, gerçek ölçümlerle düzeltilir.

Yapımcı: Noyan Tukhachevsky. Paradox Interactive ya da Valve ile bağlantısı yoktur. Derlemek için: [GELISTIRME.md](GELISTIRME.md). Hazır alınan parçalar: [UCUNCU-TARAF.md](UCUNCU-TARAF.md).
