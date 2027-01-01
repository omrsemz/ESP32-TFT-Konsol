# Donanım ve bağlantılar

## Gerekli parçalar

- ESP32 geliştirme kartı
- ST7735 sürücülü SPI TFT ekran
- Kızılötesi (IR) alıcı modül ve uyumlu kumanda
- Jumper kablolar, gerekirse breadboard
- ESP32 için USB veri kablosu

## TFT ekran bağlantıları

Aşağıdaki ilk üç GPIO doğrudan proje kodunda tanımlıdır. SPI pinleri klasik ESP32 için örnek bağlantılardır. Kart modelinizin ve Arduino kart ayarlarının varsayılan SPI pinlerini kontrol edin.

| TFT pini | ESP32 bağlantısı | Açıklama |
| --- | --- | --- |
| CS / ST7735_CS | GPIO 5 | Kodda tanımlı |
| RST / RES | GPIO 4 | Kodda tanımlı |
| DC / A0 | GPIO 2 | Kodda tanımlı |
| SCK / SCL / CLK | GPIO 18 | Örnek SPI saat pini |
| MOSI / SDA / DIN | GPIO 23 | Örnek SPI veri pini |
| MISO / SDO | Genellikle gerekmez | Ekran veri çıkışı kullanılmıyorsa boş bırakılabilir |
| GND | GND | Ortak toprak |
| VCC | Modülün uygun beslemesi | Modül üzerindeki gerilim bilgisini kontrol edin |
| BL / LED | Modüle göre değişir | Arka aydınlatma bağlantısı için ekranın dokümanını kontrol edin |

## IR alıcı bağlantıları

| IR alıcı pini | ESP32 bağlantısı |
| --- | --- |
| OUT / SIG | GPIO 15 |
| GND | GND |
| VCC | Alıcı modülünün desteklediği besleme |

ESP32 GPIO girişleri 3,3 V seviyesindedir. Alıcının çıkış seviyesini kontrol edin ve 5 V sinyali doğrudan GPIO'ya bağlamayın. Modül üzerindeki pin sıralaması değişebilir.

## Arduino IDE ve kütüphaneler

Önce Kart Yöneticisi üzerinden **esp32 by Espressif Systems** paketini kurun ve kullandığınız ESP32 kartını seçin.

Kütüphane Yöneticisi üzerinden aşağıdakileri yükleyin.

| Kütüphane | Kullanım |
| --- | --- |
| Adafruit GFX Library | Grafik ve metin çizimi |
| Adafruit ST7735 and ST7789 Library | ST7735 TFT ekran sürücüsü |
| Adafruit BusIO | Adafruit ekran kütüphanesinin bağımlılığı |
| ArduinoJson | Hava durumu ve finans verilerini okuma |
| IRremote | IR kumanda sinyallerini alma |

Aşağıdaki başlıklar ESP32 kart paketi veya Arduino araç zinciriyle gelir. Ayrı kütüphane kurulumu genellikle gerekmez.

| Başlık | Kullanım |
| --- | --- |
| WiFi.h | Wi-Fi bağlantısı |
| HTTPClient.h | Web API istekleri |
| ESPmDNS.h | mDNS |
| WiFiUdp.h | UDP |
| ArduinoOTA.h | Kablosuz güncelleme |
| Preferences.h | Kalıcı ayarlar |
| SPI.h | SPI iletişimi |
| time.h | Tarih ve saat |
| string.h | Metin işlemleri |

IRremote ve ArduinoJson sürümlerinde API değişiklikleri olabilir. Derleme hatası alırsanız kurulu sürümün kaynak koddaki çağrılarla uyumunu kontrol edin.
## İlk çalıştırma

1. USB bağlantısı kesikken kabloları bağlayın.
2. Arduino IDE'de ESP32 kartını seçin ve gerekli kütüphaneleri yükleyin.
3. `esp32/esp32.ino` dosyasındaki Wi-Fi ve API alanlarını doldurun.
4. Kodu yükleyin. Ekranın açıldığını ve kumanda tuşlarının menüde çalıştığını kontrol edin.

Ekran görüntüsü ters veya kaymışsa ekran modülünüze uygun ST7735 başlatma seçeneğini kontrol edin. Kod şu anda `INITR_BLACKTAB` kullanır. Kumanda tuşları çalışmıyorsa kumandanızın IR kodlarının projedeki komutlarla eşleştiğini kontrol edin.

Bu bağlantı tablosu kaynak koddaki pin tanımlarına dayanır.
