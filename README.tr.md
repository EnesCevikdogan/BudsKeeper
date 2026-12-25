![BudsKeeper — Windows 11 için Otomatik Geçiş](docs/banner.svg)

<div align="center">

[English](README.md) · **Türkçe**　 |　 [v0.1.1 indir](https://github.com/EnesCevikdogan/BudsKeeper/releases/download/v0.1.1/BudsKeeper.exe) · [Sürüm notları](https://github.com/EnesCevikdogan/BudsKeeper/releases/tag/v0.1.1) · [Sorun bildir](https://github.com/EnesCevikdogan/BudsKeeper/issues)

</div>

# BudsKeeper

**Windows 11’de Samsung Galaxy Buds Otomatik Geçiş (Auto Switch) çalışmıyor mu?** Kulaklığın Bluetooth üzerinden ses veriyor ama Galaxy Connect’te desteklenmeyenler listesinde görünüyorsa BudsKeeper yardımcı olabilir. Galaxy Connect’in seçtiğin kulaklığı tanımasını sağlayan yerel ayarı düzeltir. Telefonla bilgisayar arasındaki ses geçişini Samsung yönetir.

**Windows 11 x64** · **Tek EXE** · [GPLv3](LICENSE) · **Yönetici yetkisi gerekmez** · **Telemetri yok**

> [!IMPORTANT]
> Bu bağımsız araç belirli bir sorun için geliştirildi. Uyumsuz donanıma Otomatik Geçiş desteği ekleyemez veya Samsung Cloud eşitlemesini onaramaz. Geçiş zaten sorunsuz çalışıyorsa ayarlarını değiştirmene gerek yok.

## Samsung dışı bir bilgisayarda Galaxy Buds Otomatik Geçiş nasıl kullanılır?

1. **Kulaklığını eşleştir.** Windows’ta bağlantıyı kur ve **Galaxy Connect → Otomatik Geçiş** sayfasını aç. Telefon ve bilgisayarda aynı Samsung hesabını kullandığını kontrol et.
2. **[BudsKeeper.exe dosyasını indir](https://github.com/EnesCevikdogan/BudsKeeper/releases/download/v0.1.1/BudsKeeper.exe)** ve çalıştır. İlk açılışta yalnızca cihaz listesi görüntülenir. Arşiv çıkarmana gerek yok.
3. **Cihazını seç ve Etkinleştir düğmesine bas.** Kurulum yolunu kontrol edip onayla. BudsKeeper, Windows hesabına kurulur ve Başlat menüsüne bir kısayol ekler. Oturum açtığında kurulu kopya çalışır. Diğer cihazlar için aynı işlemi tekrarlayabilirsin.
4. Galaxy Connect’te **Otomatik Geçiş** sayfasını yeniden aç. Anahtar görünüyorsa aç ve [geçişi iki yönde dene](#telefon-ve-bilgisayar-arasında-otomatik-geçiş-olmuyor).

Kurulumdan sonra **Başlat → BudsKeeper** üzerinden programa ulaşabilirsin. İndirdiğin dosyayı silebilirsin. Kurulu kopya `%LOCALAPPDATA%\Programs\BudsKeeper\BudsKeeper.exe` konumunda kalır.

Uygulama imzasızdır. GitHub [sürüm sayfasında](https://github.com/EnesCevikdogan/BudsKeeper/releases/tag/v0.1.1) EXE dosyasının yanında SHA-256 değerini gösterir. İstersen programı [kaynak kodundan derleyebilirsin](#derleme-ve-test). Windows’un görüntüleme dili veya bölgesel dil ayarı Türkçeyse arayüz Türkçe, diğer durumlarda İngilizcedir.

## Sorun giderme

### Galaxy Connect kulaklığımı desteklenmeyenler listesinde gösteriyor

Önce kulaklığı elle bağladığında ses gelip gelmediğini kontrol et. Ses geliyorsa **Başlat → BudsKeeper** üzerinden uygulamayı aç ve **Yenile** düğmesine bas. Cihazın yanında gördüğün mesaja göre aşağıdaki adımları dene.

| BudsKeeper’da gördüğün mesaj | Ne yapabilirsin? |
| --- | --- |
| **Eşleştirilmiş Buds bulunamadı** | Eşleştirmeden sonra Galaxy Connect’i aç ve **Yenile** düğmesine bas. Tanınmayan kayıt biçimleri de atlanır. |
| **Auto Switch ayarı henüz oluşmadı** | Tek seferlik ilk deneme için **Etkinleştir** düğmesine bas. Ardından Samsung’un ayarı oluşturabilmesi için Galaxy Connect’i yeniden aç. |
| **Galaxy Connect’te Auto Switch kapalı** | Geçişi istiyorsan Galaxy Connect’ten aç. BudsKeeper kapattığın anahtarı kendiliğinden açmaz. |
| **İzleniyor** ve **Yerel işaret açık** | Yerel ayar hazır. İki yönde de medya oynatarak geçişi dene. |
| **Erişilemiyor veya eşleşme kaldırılmış** | Eski seçimi devre dışı bırak. Yeniden eşleştirdikten sonra yeni kaydı seçip etkinleştir. |

### Telefon ve bilgisayar arasında otomatik geçiş olmuyor

- **Bilgisayardan telefona** · Windows’ta oynatmayı duraklat, ardından telefonda bir video başlat.
- **Telefondan bilgisayara** · Videoyu duraklat, ardından Windows’ta ses oynat.

Test sırasında Bluetooth menüsünden elle bağlantı kurma. Geçiş tek yönde çalışıyorsa önce hangi cihazın ses verdiğini ve kulaklığın desteklenenler listesinde kalıp kalmadığını not et. **Yerel işaret açık** mesajı yalnızca Windows’taki ayarı doğrular.

**Denenen cihazlar** · Windows 11 ve Galaxy Connect 4.6.1327.0 yüklü, Samsung dışı bir dizüstü bilgisayarda Galaxy Buds4 Pro ile Galaxy S24+ arasında iki yönlü geçiş gözlendi. Birden fazla cihaz ve farklı model kodları örnek kayıtlarla test edildi. Diğer donanımlardaki sonuçlar henüz doğrulanmadı.

## Nasıl çalışır?

BudsKeeper, Windows’un kayıt defteri değişiklik bildirimlerini bekler. Ses dinlemez, ağ bağlantısı kurmaz ve Bluetooth bağlantısını yönetmez. Varsayılan ses çıkışına ve Samsung dosyalarına dokunmaz.

| Geçerli kullanıcının kayıt defterindeki konum | İşlem |
| --- | --- |
| `Software\Samsung\SamsungSettingsExtension\BudsDeviceInfo` | Eşleştirilmiş kayıtları okur. Yalnızca seçili kaydın `IsCloudData` alanını değiştirir. |
| `Software\Samsung\SamsungSettingsExtension\AutoSwitchData` | `OnOff` alanını okur. Arka planda düzeltme yapması için değerin `true` olması gerekir. |
| `Software\BudsKeeper` | Yerel seçim kimliklerini, model kodlarını ve işareti kendisinin değiştirip değiştirmediğini saklar. |
| `Software\Microsoft\Windows\CurrentVersion\Run` | Oturum açılışında izleyiciyi başlatmak için tek bir `BudsKeeper` değeri kullanır. |

İzleyici yazmadan önce modeli ve eşleşmeyi yeniden kontrol eder. Değişiklikleri Windows kayıt defteri işlemleriyle uygular. Bir dakikada cihaz başına en fazla beş arka plan düzeltmesi yapar. Her Windows profilinin seçimleri ayrıdır. İkinci bilgisayara kayıt taşımadan o bilgisayarda cihaz seçimi yap.

## v0.1.0 sürümünden güncelleme

Eski yönetim penceresini kapat, yeni EXE’yi indir ve aç. Eşleştirilmiş bir cihaz seçip **Etkinleştir** düğmesine bas ve güncellemeyi onayla. Cihaz seçimlerin korunur. Eski başlangıç kaydı geçici bir klasörü gösterse bile yeni kayıt kalıcı kopyayı kullanır. Yeni sürüm çalışınca kurulum klasörü dışındaki eski taşınabilir kopyayı silebilirsin.

## Durdurma ve kaldırma

`BudsKeeper.exe` dosyasını aç, izlenen cihazı seç ve **Devre dışı bırak** düğmesine bas. Yardımcı işareti değiştirmişse iki seçenek sunar.

- **Hayır** mevcut değeri korur. Samsung Cloud sonradan eşitlenmiş olabilirse bunu seç.
- **Evet** yalnızca bu cihazın yerel işaretini `false` değerine döndürür. Kulaklık tekrar desteklenmeyenler listesine girebilir.

Son cihazı devre dışı bıraktığında izleyici kapanır, başlangıç girdisi ve Başlat menüsü kısayolu kaldırılır. Programı tamamen kaldırmak için pencereyi kapatıp `%LOCALAPPDATA%\Programs\BudsKeeper\BudsKeeper.exe` dosyasını sil. Geçici olarak durdurmak için kurulum klasöründe `BudsKeeper.exe /stop` komutunu kullanabilirsin. Sonraki oturumda veya tekrar etkinleştirdiğinde izleyici çalışmaya devam eder.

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

Testler `HKCU\Software\BudsKeeper_Test_A65BF3` altında ayrı kayıtlar ve bir deneme başlangıç girdisi kullanır. Geçici klasörden kurulum, kısayol oluşturma, indirilen dosyanın silinmesi, çevrimdışı lisans penceresi, cihaz keşfi, bozuk veri, çoklu cihaz, başlangıç, tercihler ve kaldırma sınanır. Fiziksel Bluetooth geçişi ayrıca denenmelidir.

## Uyumluluğu geliştirmeye yardımcı ol

[Sorun bildirirken](https://github.com/EnesCevikdogan/BudsKeeper/issues/new) kulaklık modelini, Windows derlemesini, Galaxy Connect sürümünü ve geçişin hangi yönde başarısız olduğunu yaz. Cihaz adlarını, Bluetooth adreslerini ve hesap bilgilerini gizle. Kayıt defteri dökümlerini paylaşma.

## Lisans

Telif hakkı © 2026 EnesCevikdogan. BudsKeeper, [GNU Genel Kamu Lisansı’nın yalnızca 3. sürümü](LICENSE) (`GPL-3.0-only`) kapsamında, garanti verilmeksizin dağıtılır. Tam metin için uygulamadaki **Lisans** düğmesine basabilirsin. [v0.1.1 kaynak kodu](https://github.com/EnesCevikdogan/BudsKeeper/tree/v0.1.1).

<sub>BudsKeeper bağımsız bir projedir. Samsung ile bağlantısı veya Samsung’un resmî onayı yoktur.</sub>
