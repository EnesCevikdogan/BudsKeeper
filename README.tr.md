![BudsKeeper — Windows 11 için Otomatik Geçiş](docs/banner.svg)

<div align="center">

[English](README.md) · **Türkçe**　 |　 [v0.1.0 indir](https://github.com/EnesCevikdogan/BudsKeeper/releases/download/v0.1.0/BudsKeeper-0.1.0-win-x64.zip) · [Sürüm notları](https://github.com/EnesCevikdogan/BudsKeeper/releases/tag/v0.1.0) · [Sorun bildir](https://github.com/EnesCevikdogan/BudsKeeper/issues)

</div>

# BudsKeeper

**Kulaklığın Windows’ta eşleşmiş görünüyor ama Galaxy Connect onu desteklenmeyenler listesine mi koyuyor?** BudsKeeper, bu sorunun nedeni Otomatik Geçiş için gereken yerel işaretin kapanmasıysa yardımcı olur. Seçtiğin cihazları izler ve gerektiğinde bu işareti yeniden açar. Telefon ile bilgisayar arasındaki ses geçişini Samsung yönetir.

**Windows 11 x64** · **211 KB** · **Yönetici yetkisi gerekmez** · **Telemetri yok**

> [!IMPORTANT]
> Bu bağımsız araç belirli bir sorun için geliştirildi. Uyumsuz donanıma Otomatik Geçiş desteği ekleyemez veya Samsung Cloud eşitlemesini onaramaz. Geçiş zaten sorunsuz çalışıyorsa ayarlarını değiştirmene gerek yok.

## Kurulum

1. **Kulaklığını eşleştir.** Windows’ta bağlantıyı kur ve **Galaxy Connect → Otomatik Geçiş** sayfasını aç. Telefon ve bilgisayarda aynı Samsung hesabını kullandığını kontrol et.
2. **[Windows ZIP paketini indir](https://github.com/EnesCevikdogan/BudsKeeper/releases/download/v0.1.0/BudsKeeper-0.1.0-win-x64.zip)** ve içeriğini çıkar. `BudsKeeper.exe` dosyasını `%LOCALAPPDATA%\Programs\BudsKeeper` gibi kalıcı bir klasöre koy. Windows, oturum açtığında programı buradan başlatır.
3. **Kulaklığını seç.** Programı aç, cihazı seç ve **Etkinleştir** düğmesine bas. Onay penceresindeki açıklamayı oku. Başka bir cihaz için aynı işlemi tekrarlayabilirsin. Pencereyi kapatınca izleyici çalışmaya devam eder.
4. **Otomatik Geçiş sayfasını yeniden aç.** Anahtar görünüyorsa aç. Bilgisayarda oynatmayı duraklatıp telefonda bir video başlat. Sonra telefonu duraklatıp bilgisayarda bir şey oynat. Test boyunca Bluetooth menüsünden elle bağlantı kurma.

Program imzasızdır. [Sürüm sayfasındaki](https://github.com/EnesCevikdogan/BudsKeeper/releases/tag/v0.1.0) SHA-256 değerlerini kontrol edebilir veya [kaynak kodundan derleyebilirsin](#derleme-ve-test). Windows’un görüntüleme dili veya bölgesel dil ayarı Türkçeyse arayüz Türkçe, diğer durumlarda İngilizcedir.

## Ekrandaki durumlar

| BudsKeeper’da gördüğün mesaj | Ne yapabilirsin? |
| --- | --- |
| **Eşleştirilmiş Buds bulunamadı** | Eşleştirmeden sonra Galaxy Connect’i aç ve **Yenile** düğmesine bas. Tanınmayan kayıt biçimleri de atlanır. |
| **Auto Switch ayarı henüz oluşmadı** | Tek seferlik ilk deneme için **Etkinleştir** düğmesine bas. Ardından Samsung’un ayarı oluşturabilmesi için Galaxy Connect’i yeniden aç. |
| **Galaxy Connect’te Auto Switch kapalı** | Geçişi istiyorsan Galaxy Connect’ten aç. BudsKeeper kapattığın anahtarı kendiliğinden açmaz. |
| **İzleniyor** ve **Yerel işaret açık** | Yerel ayar hazır. İki yönde de medya oynatarak geçişi dene. |
| **Erişilemiyor veya eşleşme kaldırılmış** | Eski seçimi devre dışı bırak. Yeniden eşleştirdikten sonra yeni kaydı seçip etkinleştir. |

**Denenen cihazlar** · Windows 11 ve Galaxy Connect 4.6.1327.0 kullanan bir bilgisayarda Galaxy Buds4 Pro ile Galaxy S24+ arasında iki yönlü geçiş gözlendi. Birden fazla cihaz ve farklı model kodları örnek kayıtlarla test edildi. Diğer donanımlardaki sonuçlar henüz doğrulanmadı.

## Nasıl çalışır?

BudsKeeper, Windows’un kayıt defteri değişiklik bildirimlerini bekler. Ses dinlemez, ağ bağlantısı kurmaz ve Bluetooth bağlantısını yönetmez. Varsayılan ses çıkışına ve Samsung dosyalarına dokunmaz.

| Geçerli kullanıcının kayıt defterindeki konum | İşlem |
| --- | --- |
| `Software\Samsung\SamsungSettingsExtension\BudsDeviceInfo` | Eşleştirilmiş kayıtları okur. Yalnızca seçili kaydın `IsCloudData` alanını değiştirir. |
| `Software\Samsung\SamsungSettingsExtension\AutoSwitchData` | `OnOff` alanını okur. Arka planda düzeltme yapması için değerin `true` olması gerekir. |
| `Software\BudsKeeper` | Yerel seçim kimliklerini, model kodlarını ve işareti kendisinin değiştirip değiştirmediğini saklar. |
| `Software\Microsoft\Windows\CurrentVersion\Run` | Oturum açılışında izleyiciyi başlatmak için tek bir `BudsKeeper` değeri kullanır. |

İzleyici yazmadan önce modeli ve eşleşmeyi yeniden kontrol eder. Değişiklikleri Windows kayıt defteri işlemleriyle uygular. Bir dakikada cihaz başına en fazla beş arka plan düzeltmesi yapar. Her Windows profilinin seçimleri ayrıdır. İkinci bilgisayara kayıt taşımadan o bilgisayarda cihaz seçimi yap.

## Durdurma, kaldırma ve güncelleme

`BudsKeeper.exe` dosyasını aç, izlenen cihazı seç ve **Devre dışı bırak** düğmesine bas. Yardımcı işareti değiştirmişse iki seçenek sunar.

- **Hayır** mevcut değeri korur. Samsung Cloud sonradan eşitlenmiş olabilirse bunu seç.
- **Evet** yalnızca bu cihazın yerel işaretini `false` değerine döndürür. Kulaklık tekrar desteklenmeyenler listesine girebilir.

Son seçimi kaldırınca izleyici kapanır ve başlangıç girdisi silinir. Dosyayı silmeden, değiştirmeden veya taşımadan önce pencereyi kapat. İzleyiciyi geçici olarak durdurmak için `BudsKeeper.exe /stop` komutunu kullanabilirsin. Sonraki oturum açılışında veya **Etkinleştir** düğmesine tekrar bastığında çalışmaya devam edebilir.

## Derleme ve test

Visual Studio 2022’nin C++ derleme araçlarını ve Windows SDK’yı içeren **x64 Native Tools Command Prompt** ortamında proje klasörünü aç. Aşağıdaki komutları çalıştır.

```bat
build.cmd
build.cmd test
```

İlk komut `build\BudsKeeper.exe` dosyasını, ikincisi ayrı bir test uygulamasını oluşturur. Aynı klasörde PowerShell’den testleri çalıştır.

```powershell
.\tests\Integration.ps1
```

Testler `HKCU\Software\BudsKeeper_Test_A65BF3` altında ayrı kayıtlar ve bir deneme başlangıç girdisi kullanır. Cihaz keşfi, bozuk veri, çoklu cihaz, başlangıç, tercihler ve kaldırma sınanır. Fiziksel Bluetooth geçişi ayrıca denenmelidir.

## Uyumluluğu geliştirmeye yardımcı ol

[Sorun bildirirken](https://github.com/EnesCevikdogan/BudsKeeper/issues/new) kulaklık modelini, Windows derlemesini, Galaxy Connect sürümünü ve geçişin hangi yönde başarısız olduğunu yaz. Cihaz adlarını, Bluetooth adreslerini ve hesap bilgilerini gizle. Kayıt defteri dökümlerini paylaşma.

<sub>BudsKeeper bağımsız bir projedir. Samsung ile bağlantısı veya Samsung’un resmî onayı yoktur.</sub>
