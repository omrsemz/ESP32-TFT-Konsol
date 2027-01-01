# ESP32 TFT Konsol

ESP32 ve ST7735 TFT ekran ile hazırlanmış, kızılötesi kumandayla yönetilen mini konsol ve bilgi paneli.

## Özellikler

- Hava durumu, saat, tarih ve haftanın günleri
- Euro ve gram altın bilgileri
- Simon Says, 3D labirent, Dino ve gizli bir oyun
- Hesap makinesi ve kronometre
- Menü, kilit ekranı ve kalıcı ayarlar
- Wi-Fi bağlantısı olmadığında oyunlara erişim

## Donanım

- ESP32
- ST7735 SPI TFT ekran
- IR alıcı ve kumanda

Kodda TFT CS GPIO 5, RST GPIO 4, DC GPIO 2 ve IR alıcı GPIO 15 olarak tanımlıdır. SPI bağlantılarını kullandığınız ESP32 kartına göre yapın.

## Kurulum

1. Arduino IDE'de `esp32/esp32.ino` dosyasını açın.
2. ESP32 kart paketini ve Adafruit GFX Library, Adafruit ST7735 and ST7789 Library, ArduinoJson ve IRremote kütüphanelerini yükleyin.
3. Dosyanın başındaki Wi-Fi ve API yer tutucularını kendi bilgilerinizle doldurun. Hava durumu OpenWeatherMap, euro kuru ExchangeRate-API, altın GoldAPI üzerinden alınır.
4. Kartınızı ve bağlantı noktanızı seçip yükleyin.

Hava ve finans verileri için internet bağlantısı ve ilgili API erişimi gerekir. Kumanda tuşlarının kodlarını kendi kumandanıza göre uyarlamanız gerekebilir.

## Not

Bu proje tek bir Arduino sketch dosyası olarak paylaşılmıştır. Donanım üzerinde bu kopya ayrıca test edilmemiştir.

## Donanım bağlantıları

Ayrıntılı parça listesi ve pin tablosu için [Donanım ve bağlantılar](DONANIM.md) dosyasına bakın.


