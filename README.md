# AXG Optimizasyon

HOI4 çok oyunculu lobilerde bilgisayarın ve internetin oyuna yetişip yetişmediğini ölçer, yetişmiyorsa ne yapacağını sırayla söyler. Windows 10 ve 11 içindir.

*English: AXG measures whether a PC and its internet connection can keep up in Hearts of Iron IV multiplayer, explains what to fix, and applies reversible settings only when the user asks. AXG-Host adds a lobby planner for the host. Windows 10/11, no installation, no telemetry.*

## İndir

| Dosya | Kim için |
|---|---|
| [**AXG.exe**](https://github.com/DschaRevan/AXG-Optimizasyon/releases/latest/download/AXG.exe) | Oyuncular |
| [**AXG-Host.exe**](https://github.com/DschaRevan/AXG-Optimizasyon/releases/latest/download/AXG-Host.exe) | Yalnız host. Aynı program, üstüne lobi ekranı ve güvenilirlik testi |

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

## Windows "bilinmeyen yayıncı" uyarısı verirse
Uyarı virüs bulunduğu anlamına gelmez. Program yeni ve dijital imzası yok, Windows onu henüz tanımıyor.

1. Dosyayı yalnız bu sayfadan indir. Discord'dan ya da başka siteden gelen kopyayı açma.
2. Tarayıcı indirmeyi bekletirse indirme listesinde **Sakla** seçeneğini seç.
3. Yukarıdaki parmak izini karşılaştır. Tutmuyorsa açma.
4. Tutuyorsa mavi pencerede **Ek bilgi**, sonra **Yine de çalıştır** de.

Antivirüsünü ya da Windows korumasını kapatma. Antivirüsün bir virüs adı söylerse ya da "Yine de çalıştır" çıkmazsa programı açma, bize yaz.

## Kaldırma
Önce programın içinden değiştirdiğin ayarları geri al. Sonra exe'yi ve `%LOCALAPPDATA%\AXG Optimizasyon` klasörünü sil. Başka bir yere dosya koymaz.

## Notlar hakkında
Düşük not ceza sebebi değildir. Harf sınırlarının çoğu başlangıç tahminidir, gerçek ölçümlerle düzeltilir.

## Lisans ve imza
Kod [MIT lisansıyla](LICENSE) açıktır. Hazır alınan parçalar kendi lisanslarındadır: [UCUNCU-TARAF.md](UCUNCU-TARAF.md). İmza ve gizlilik: [Code signing policy](CODE_SIGNING_POLICY.md).

Yapımcı: Noyan Tukhachevsky. Paradox Interactive ya da Valve ile bağlantısı yoktur. Derlemek için: [GELISTIRME.md](GELISTIRME.md).
