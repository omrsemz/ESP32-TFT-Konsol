#include <ESPmDNS.h>
#include <WiFiUdp.h>
#include <ArduinoOTA.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "time.h"
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <SPI.h>
#include <IRremote.h>
#include <Preferences.h>
#include <string.h>
// WIFI VE API AYARLARI
const char* ssid = "WIFI_ADI";
const char* password = "WIFI_SIFRESI";
const char* weatherApiKey = "HAVA_API_ANAHTARI";
const char* eurApiKey = "EUR_API_ANAHTARI";
const char* goldApiKey = "ALTIN_API_ANAHTARI";
const char* city = "Atakum,TR";

// Wi-Fi acilista 20 saniye denenir; baglanamazsa oyunlar yine acilir.
unsigned long lastWifiAttempt = 0;
const unsigned long wifiRetryInterval = 10000;
bool wasWifiConnected = false;
bool networkServicesStarted = false;

// =====================================================
// TFT VE IR
// =====================================================
#define TFT_CS 5
#define TFT_RST 4
#define TFT_DC 2
#define IR_RECEIVE_PIN 15
Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);

// =====================================================
// RENKLER
// =====================================================
#define COLOR_BG ST77XX_BLACK
#define COLOR_TEXT ST77XX_WHITE
#define COLOR_WEATHER 0x051D
#define COLOR_TIME 0xF800
#define COLOR_DATE 0x07E0
#define COLOR_TASK 0xFC00
#define COLOR_DAYS 0xF81F
#define ST7735_GRAY 0x7BEF

// =====================================================
// ZAMAN
// =====================================================
const char* ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 10800;
const int daylightOffset_sec = 0;
int lastSecond = -1;

// =====================================================
// MODLAR VE TELEFON TARZI MENU
// =====================================================
#define MODE_MENU       0
#define MODE_HOME       1
#define MODE_SIMON      2
#define MODE_MAZE       3
#define MODE_CALCULATOR 4
#define MODE_STOPWATCH  5
#define MODE_SETTINGS   6
#define MODE_LOCK       7
#define MODE_BLACKJACK  8
#define MODE_DINO       9

int currentMode = MODE_LOCK;
String enteredPassword = "";
bool lockScreenNeedsUpdate = true;

const int MENU_COUNT = 7;
int menuSelection = 0;
bool menuNeedsUpdate = true;

unsigned long previousMillis = 0;
const unsigned long interval = 5000;
int screenState = 0;        // Home bilgi sayfalari: hava, saat, tarih, gunler, finans
bool screenNeedsUpdate = true;

// Ayarlar flash/NVS bellekte saklanir.
Preferences preferences;
int settingSelection = 0;   // 0=Simon Says, 1=Labirent
uint8_t simonDifficulty = 1;    // 0=Kolay, 1=Normal, 2=Zor
uint8_t mazeDifficulty = 1;

// Hesap makinesi: sayi -> islem sec -> ikinci sayi -> sonuc
int calcStage = 0;          // 0=ilk sayi gir, 2=ikinci sayi gir, 3=sonuc
String calcEntry = "";
long calcA = 0;
long calcB = 0;
double calcResult = 0.0;
uint8_t calcOperator = 0;    // 0=+, 1=-, 2=x, 3=/
bool calcDivideByZero = false;

// Kronometre
bool stopwatchRunning = false;
unsigned long stopwatchStart = 0;
unsigned long stopwatchAccumulated = 0;
unsigned long lastStopwatchDraw = 0;

// =====================================================
// CYBER T-REX / DINO OYUNU
// =====================================================
bool dinoGameOver = false;
int dinoScore = 0;
int dinoHighScore = 0;
float dinoY = 88.0f;
float dinoVY = 0.0f;
bool isJumping = false;
float obstacleX1 = 180.0f;
float obstacleX2 = 310.0f;
int obstacleType1 = 0;
int obstacleType2 = 1;
unsigned long lastDinoFrame = 0;
unsigned long lastDinoScoreTick = 0;
const unsigned long dinoFrameInterval = 35;
uint8_t dinoDifficulty = 1; // 0=Kolay, 1=Normal, 2=Zor

// =====================================================
// HAVA DURUMU VE FINANS
// =====================================================
unsigned long lastWeatherUpdate = 0;
const long weatherInterval = 600000;
float currentTemp = 0.0;
String weatherDesc = "Wi-Fi bekleniyor";
bool hasWeatherData = false;
float euroRate = 0.0;
float gold24 = 0.0;
unsigned long lastFinanceUpdate = 0;
const long financeInterval = 3600000;

// =====================================================
// SIMON SAYS
// Indeksler: 0=kirmizi, 1=yesil, 2=mavi, 3=sari
// Tuslar: yukari=kirmizi, sag=yesil, asagi=sari, sol=mavi
// =====================================================
#define MAX_SEQUENCE 50
int simonSequence[MAX_SEQUENCE];
int playerSequence[MAX_SEQUENCE];
int sequenceLength = 0;
int playerStep = 0;
bool isShowingSequence = false;
int score = 0;
int highScore = 0;
bool gameLost = false;

// =====================================================
// 3D LABIRENT
// =====================================================
#define MAP_WIDTH 12
#define MAP_HEIGHT 12
int mazeMap[MAP_WIDTH][MAP_HEIGHT] = {
  {1,1,1,1,1,1,1,1,1,1,1,1},
  {1,0,3,0,0,1,0,0,3,0,0,1},
  {1,0,1,1,0,1,0,1,1,1,0,1},
  {1,0,1,0,0,0,0,0,0,1,0,1},
  {1,0,1,0,1,1,1,1,0,1,0,1},
  {1,0,0,3,1,0,0,1,0,0,0,1},
  {1,0,1,0,1,0,0,1,0,1,0,1},
  {1,0,1,0,1,1,0,1,0,1,0,1},
  {1,0,1,0,0,0,0,0,0,1,0,1},
  {1,0,1,1,1,1,1,1,1,1,0,1},
  {1,0,0,0,0,0,0,0,0,0,2,1},
  {1,1,1,1,1,1,1,1,1,1,1,1}
};
const int mazeMapTemplate[MAP_WIDTH][MAP_HEIGHT] = {
  {1,1,1,1,1,1,1,1,1,1,1,1},
  {1,0,3,0,0,1,0,0,3,0,0,1},
  {1,0,1,1,0,1,0,1,1,1,0,1},
  {1,0,1,0,0,0,0,0,0,1,0,1},
  {1,0,1,0,1,1,1,1,0,1,0,1},
  {1,0,0,3,1,0,0,1,0,0,0,1},
  {1,0,1,0,1,0,0,1,0,1,0,1},
  {1,0,1,0,1,1,0,1,0,1,0,1},
  {1,0,1,0,0,0,0,0,0,1,0,1},
  {1,0,1,1,1,1,1,1,1,1,0,1},
  {1,0,0,0,0,0,0,0,0,0,2,1},
  {1,1,1,1,1,1,1,1,1,1,1,1}
};
float px = 1.5, py = 1.5, pa = 0.0;
bool mazeWon = false;
bool mazeNeedsUpdate = false;
int chestsCollected = 0;
int totalChests = 3;
int mazeRequiredChests = 2;
unsigned long mazeStatusUntil = 0;

// =====================================================
// BLACKJACK (Gizli kombinasyon kaldirildi; 9 tusu acar)
// =====================================================
int bjMoney = 500;
int bjGold = 0;
int playerHand[6];
int dealerHand[6];
uint8_t playerSuit[6];  // 0=Kupa, 1=Karo, 2=Sinek, 3=Maca
uint8_t dealerSuit[6];
int playerCount = 0;
int dealerCount = 0;
int bjBet = 50;
String bjMessage = "YUKARI=KART ASAGI=KAL";
bool bjGameOver = false;

// Kart dagitimi animasyonu icin durum.
bool bjAnimActive = false;
bool bjAnimDealer = false;
int bjAnimIndex = -1;
int bjAnimX = 0;
int bjAnimY = 0;

// Blackjack masasi renkleri (RGB565).
const uint16_t BJ_FELT = 0x0328;
const uint16_t BJ_FELT_DARK = 0x01E5;
const uint16_t BJ_GOLD = 0xFEA0;
const uint16_t BJ_RED = 0xF800;
const uint16_t BJ_CARD_BACK = 0x001F;

// =====================================================
// FONKSIYON ON TANIMLARI
// =====================================================
void initGame();
void showSequence();
void drawSimonBoard(int flashColor);
void drawSimonLegend();
void initMazeGame();
void render3DMaze();
void initDinoGame();
void drawDinoGameFrame();
void drawCactus(int cx, int type, uint16_t color);
void initBlackjack();
void drawBlackjackScreen();
void playerHit();
void dealerTurn();
int calculateHand(int hand[], int count);
int getCardVal(int card);
String getCardName(int card);
void drawCardBox(int x, int y, int cardRank, uint8_t suit, bool hidden);
void drawSuitSymbol(int cx, int cy, uint8_t suit, uint16_t color);
void animateCardDeal(bool dealer, int cardIndex);
int blackjackCardX(int count, int index);
void fetchWeather();
void fetchFinance();
void drawHeader(String title, uint16_t color);
void drawWeatherScreen();
void drawTimeScreen();
void updateTimeDynamic();
void drawDateScreen();
void drawDaysScreen();
void drawFinanceScreen();
void drawLockScreen();
void drawHint(String hint);
String cleanTurkishChars(String str);
void startNetworkServices();
void manageNetwork(unsigned long now);
void refreshOnlineData(unsigned long now);
void loadUserSettings();
void saveUserSettings();
void drawMenuScreen();
void drawAppIcon(int app, int x, int y, uint16_t color);
void openSelectedApp();
void handleMenuCommand(uint8_t command);
void drawSettingsScreen();
void handleSettingsCommand(uint8_t command);
void adjustSelectedSetting(int direction);
const char* difficultyLabel(uint8_t difficulty);
int digitFromCommand(uint8_t command);
void initCalculator();
void handleCalculatorCommand(uint8_t command);
void drawCalculatorScreen();
String calcOperatorText();
void calculateResult();
void drawStopwatchScreen();
void updateStopwatchScreen();
void handleStopwatchCommand(uint8_t command);
void drawHomeFooter();
void resetMazeMap();

// =====================================================
// AG SERVISLERI
// =====================================================
void startNetworkServices() {
  if (WiFi.status() != WL_CONNECTED || networkServicesStarted) return;

  ArduinoOTA.onStart([]() { Serial.println("OTA guncellemesi basliyor..."); });
  ArduinoOTA.onEnd([]() { Serial.println("OTA guncellemesi bitti."); });
  ArduinoOTA.onError([](ota_error_t error) {
    Serial.printf("OTA hatasi: %u\n", error);
  });
  ArduinoOTA.setHostname("ESP32_Konsol");
  ArduinoOTA.setPassword("OTA_SIFRESINI_BURAYA_YAZ");
  ArduinoOTA.begin();

  if (MDNS.begin("esp32konsol")) Serial.println("mDNS hazir.");
  networkServicesStarted = true;
  Serial.println("Ag servisleri baslatildi.");
}

void manageNetwork(unsigned long now) {
  bool connected = (WiFi.status() == WL_CONNECTED);

  if (!connected) {
    if (wasWifiConnected) Serial.println("Wi-Fi baglantisi kesildi.");
    wasWifiConnected = false;

    // Wi-Fi begin() acilista daima cagrilir; burasi tekrar denemeleri yonetir.
    if (now - lastWifiAttempt >= wifiRetryInterval) {
      lastWifiAttempt = now;
      Serial.println("Wi-Fi yeniden deneniyor...");
      WiFi.begin(ssid, password);
    }
    return;
  }

  if (!wasWifiConnected) {
    wasWifiConnected = true;
    Serial.print("Wi-Fi baglandi. IP: ");
    Serial.println(WiFi.localIP());
    configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
    lastWeatherUpdate = 0;
    lastFinanceUpdate = 0;
    startNetworkServices();
  }

  if (!networkServicesStarted) startNetworkServices();
}

void refreshOnlineData(unsigned long now) {
  // API istekleri oyunlari bekletmesin; yalnizca normal bilgi ekraninda calissin.
  if (currentMode != MODE_HOME || WiFi.status() != WL_CONNECTED) return;

  if (lastWeatherUpdate == 0 || now - lastWeatherUpdate >= (unsigned long)weatherInterval) {
    fetchWeather();
    lastWeatherUpdate = millis();
    if (screenState == 0) screenNeedsUpdate = true;
    return;
  }

  if (lastFinanceUpdate == 0 || now - lastFinanceUpdate >= (unsigned long)financeInterval) {
    fetchFinance();
    lastFinanceUpdate = millis();
    if (screenState == 4) screenNeedsUpdate = true;
  }
}

// =====================================================
// SETUP
// =====================================================
void setup() {
  Serial.begin(115200);

  // Kullanici ayarlarini kalici NVS belleginden yukle.
  preferences.begin("omeros", false);
  loadUserSettings();

  tft.initR(INITR_BLACKTAB);
  tft.setRotation(1);
  tft.fillScreen(COLOR_BG);

  tft.setTextColor(COLOR_TEXT);
  tft.setTextSize(1);
  tft.setCursor(10, 35);
  tft.println("Wi-Fi baglantisi");
  tft.setCursor(10, 50);
  tft.println("deneniyor...");

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.setSleep(false);
  Serial.println("Wi-Fi baglantisi baslatiliyor...");
  WiFi.begin(ssid, password);

  unsigned long wifiStart = millis();
  unsigned long lastStatusPrint = 0;
  while (WiFi.status() != WL_CONNECTED && millis() - wifiStart < 20000) {
    if (millis() - lastStatusPrint >= 1000) {
      lastStatusPrint = millis();
      Serial.printf("Wi-Fi bekleniyor. Durum kodu: %d\n", (int)WiFi.status());
      tft.fillRect(10, 70, 145, 15, COLOR_BG);
      tft.setCursor(10, 70);
      tft.print("Bekleme: ");
      tft.print((millis() - wifiStart) / 1000);
      tft.print("/20 sn");
    }
    delay(50);
  }

  lastWifiAttempt = millis();
  tft.fillScreen(COLOR_BG);

  if (WiFi.status() == WL_CONNECTED) {
    wasWifiConnected = true;
    Serial.print("Wi-Fi baglandi. IP: ");
    Serial.println(WiFi.localIP());

    tft.setTextSize(2);
    tft.setTextColor(COLOR_DATE);
    tft.setCursor(15, 30);
    tft.println("BAGLANDI!");
    tft.setTextSize(1);
    tft.setTextColor(COLOR_TEXT);
    tft.setCursor(5, 65);
    tft.println("IP adresi:");
    tft.setCursor(5, 80);
    tft.println(WiFi.localIP());

    configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
    tft.setCursor(5, 105);
    tft.println("Saat esleniyor...");
    struct tm timeinfo;
    for (int i = 0; i < 10; i++) {
      if (getLocalTime(&timeinfo, 50)) break;
      delay(50);
    }
    startNetworkServices();
    delay(1000);
  } else {
    wasWifiConnected = false;
    Serial.println("20 saniyede Wi-Fi baglanamadi; cevrimdisi devam edilecek.");
    Serial.println("SSID/sifreyi ve 2.4 GHz agini kontrol et.");
    tft.setTextColor(ST77XX_YELLOW);
    tft.setTextSize(2);
    tft.setCursor(15, 25);
    tft.println("OFFLINE");
    tft.setTextColor(COLOR_TEXT);
    tft.setTextSize(1);
    tft.setCursor(5, 60);
    tft.println("Wi-Fi baglanamadi.");
    tft.setCursor(5, 80);
    tft.println("Oyunlar aciliyor...");
    tft.setCursor(5, 100);
    tft.println("Sonra yeniden denenecek.");
    delay(1200);
  }

  IrReceiver.begin(IR_RECEIVE_PIN, ENABLE_LED_FEEDBACK);
  randomSeed(micros());
  currentMode = MODE_LOCK;
  lockScreenNeedsUpdate = true;
  Serial.println("Sistem hazir.");
}

// =====================================================
// ANA DONGU
// =====================================================
void loop() {
  unsigned long currentMillis = millis();
  manageNetwork(currentMillis);

  if (networkServicesStarted && WiFi.status() == WL_CONNECTED) {
    ArduinoOTA.handle();
  }

  if (IrReceiver.decode()) {
    if (IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT) {
      IrReceiver.resume();
    } else {
      uint8_t command = IrReceiver.decodedIRData.command;
      Serial.printf("IR komutu: 0x%02X\n", command);

      // Kilit ekraninda tuslar sadece sifre girisi icin kullanilir.
      if (currentMode == MODE_LOCK) {
        int digit = digitFromCommand(command);
        if (digit >= 0) {
          enteredPassword += String(digit);
          lockScreenNeedsUpdate = true;

          if (enteredPassword.length() >= 4) {
            drawLockScreen();
            delay(250);
            if (enteredPassword == "4602") {
              currentMode = MODE_MENU;
              menuNeedsUpdate = true;
              menuSelection = 0;
            } else {
              tft.fillScreen(COLOR_BG);
              drawHeader("HATA!", ST77XX_RED);
              tft.setTextColor(COLOR_TEXT);
              tft.setTextSize(2);
              tft.setCursor(15, 60);
              tft.print("Yanlis sifre");
              delay(900);
              lockScreenNeedsUpdate = true;
            }
            enteredPassword = "";
          }
        }
        IrReceiver.resume();
        return;
      }

      // Gizli Blackjack: yalnizca AYARLAR ekraninda 9 tusuyla acilir.
      // Diger ekranlarda 9 normal tus davranisini korur.
      if (command == 0x09 && currentMode == MODE_SETTINGS) {
        currentMode = MODE_BLACKJACK;
        initBlackjack();
        IrReceiver.resume();
        return;
      }

      // 1 tusu uygulamalardan eski telefonlardaki Geri/Menu tusu gibi cikis yapar.
      // Hesap makinesinde 1 sayi girisi olarak kullanildigi icin istisnadir.
      if (command == 0x45 &&
          currentMode != MODE_MENU &&
          currentMode != MODE_CALCULATOR) {
        currentMode = MODE_MENU;
        menuNeedsUpdate = true;
        IrReceiver.resume();
        return;
      }

      if (currentMode == MODE_MENU) {
        handleMenuCommand(command);
      }
      else if (currentMode == MODE_HOME) {
        if (command == 0x1C) {
          currentMode = MODE_MENU;
          menuNeedsUpdate = true;
        }
        else if (command == 0x08) {
          screenState = (screenState + 4) % 5;
          previousMillis = millis();
          screenNeedsUpdate = true;
        }
        else if (command == 0x5A) {
          screenState = (screenState + 1) % 5;
          previousMillis = millis();
          screenNeedsUpdate = true;
        }
      }
      else if (currentMode == MODE_CALCULATOR) {
        handleCalculatorCommand(command);
      }
      else if (currentMode == MODE_STOPWATCH) {
        handleStopwatchCommand(command);
      }
      else if (currentMode == MODE_SETTINGS) {
        handleSettingsCommand(command);
      }
      else if (currentMode == MODE_SIMON) {
        if (command == 0x1C) {
          initGame();
        }
        else if (!gameLost && !isShowingSequence) {
          int btn = -1;
          if (command == 0x18) btn = 0;       // Yukari = kirmizi
          else if (command == 0x5A) btn = 1;  // Sag = yesil
          else if (command == 0x52) btn = 3;  // Asagi = sari
          else if (command == 0x08) btn = 2;  // Sol = mavi

          if (btn != -1) {
            drawSimonBoard(btn);
            drawSimonLegend();
            delay(150);
            drawSimonBoard(-1);
            drawSimonLegend();

            if (btn == simonSequence[playerStep]) {
              playerStep++;
              if (playerStep == sequenceLength) {
                score = sequenceLength;
                if (score > highScore) highScore = score;

                if (sequenceLength < MAX_SEQUENCE) {
                  simonSequence[sequenceLength] = random(0, 4);
                  sequenceLength++;
                  playerStep = 0;
                  isShowingSequence = true;
                } else {
                  gameLost = true;
                }
              }
            } else {
              gameLost = true;
              tft.fillScreen(COLOR_BG);
              drawHeader("OYUN BITTI!", ST77XX_RED);
              tft.setTextColor(COLOR_TEXT);
              tft.setTextSize(2);
              tft.setCursor(25, 48);
              tft.print("Skor: "); tft.print(score);
              tft.setTextSize(1);
              tft.setCursor(10, 81);
              tft.print("Rekor: "); tft.print(highScore);
              drawHint("OK: Yeniden  1:Menu");
            }
          }
        }
      }
      else if (currentMode == MODE_MAZE) {
        if (command == 0x1C) {
          initMazeGame();
        }
        else if (!mazeWon) {
          String cmd = "";
          if (command == 0x18) cmd = "F";
          else if (command == 0x52) cmd = "B";
          else if (command == 0x08) cmd = "L";
          else if (command == 0x5A) cmd = "R";

          if (cmd != "") {
            float moveSpeed = (mazeDifficulty == 2) ? 0.20f : 0.25f;
            float rotSpeed = 0.20f;
            float newX = px, newY = py;

            if (cmd == "F") { newX += cos(pa) * moveSpeed; newY += sin(pa) * moveSpeed; }
            else if (cmd == "B") { newX -= cos(pa) * moveSpeed; newY -= sin(pa) * moveSpeed; }
            else if (cmd == "L") { pa -= rotSpeed; if (pa < 0) pa += 2 * PI; }
            else if (cmd == "R") { pa += rotSpeed; if (pa > 2 * PI) pa -= 2 * PI; }

            if (cmd == "F" || cmd == "B") {
              if (newX >= 0 && newX < MAP_WIDTH && newY >= 0 && newY < MAP_HEIGHT &&
                  mazeMap[(int)newY][(int)newX] != 1) {
                if (mazeMap[(int)newY][(int)newX] == 2 && chestsCollected < mazeRequiredChests) {
                  mazeStatusUntil = millis() + 1200;
                } else {
                  px = newX;
                  py = newY;
                }
              }
            }

            if (mazeMap[(int)py][(int)px] == 3) {
              mazeMap[(int)py][(int)px] = 0;
              chestsCollected++;
            }
            if (mazeMap[(int)py][(int)px] == 2 && chestsCollected >= mazeRequiredChests) {
              mazeWon = true;
            }
            mazeNeedsUpdate = true;
          }
        }
      }
      else if (currentMode == MODE_DINO) {
        if (dinoGameOver && command == 0x1C) {
          initDinoGame();
        } else if (!dinoGameOver && (command == 0x18 || command == 0x1C)) {
          if (!isJumping) {
            dinoVY = (dinoDifficulty == 2) ? -8.0f : -8.6f;
            isJumping = true;
          }
        }
      }
      else if (currentMode == MODE_BLACKJACK) {
        if (command == 0x1C && bjGameOver) {
          initBlackjack();
        } else if (!bjGameOver) {
          if (command == 0x18) playerHit();
          else if (command == 0x52) dealerTurn();
        }
      }

      IrReceiver.resume();
    }
  }

  // ===================================================
  // EKRAN GUNCELLEMELERI
  // ===================================================
  if (currentMode == MODE_LOCK) {
    if (lockScreenNeedsUpdate) {
      drawLockScreen();
      drawHint("Sifreyi girin");
      lockScreenNeedsUpdate = false;
    }
  }
  else if (currentMode == MODE_MENU) {
    if (menuNeedsUpdate) {
      drawMenuScreen();
      menuNeedsUpdate = false;
    }
  }
  else if (currentMode == MODE_HOME) {
    if (currentMillis - previousMillis >= interval) {
      previousMillis = currentMillis;
      screenState = (screenState + 1) % 5;
      screenNeedsUpdate = true;
      lastSecond = -1;
    }

    if (screenNeedsUpdate) {
      tft.fillScreen(COLOR_BG);
      if (screenState == 0) drawWeatherScreen();
      else if (screenState == 1) drawTimeScreen();
      else if (screenState == 2) drawDateScreen();
      else if (screenState == 3) drawDaysScreen();
      else if (screenState == 4) drawFinanceScreen();
      drawHomeFooter();
      screenNeedsUpdate = false;
    } else if (screenState == 1) {
      updateTimeDynamic();
    }
  }
  else if (currentMode == MODE_SIMON) {
    if (!gameLost && isShowingSequence) showSequence();
  }
  else if (currentMode == MODE_MAZE) {
    if (mazeNeedsUpdate) {
      render3DMaze();
      mazeNeedsUpdate = false;
    }
  }
  else if (currentMode == MODE_DINO) {
    if (currentMillis - lastDinoFrame >= dinoFrameInterval) {
      lastDinoFrame = currentMillis;
      drawDinoGameFrame();
    }
  }
  else if (currentMode == MODE_CALCULATOR) {
    // Ekran tus girisleri geldikce cizilir.
  }
  else if (currentMode == MODE_STOPWATCH) {
    updateStopwatchScreen();
  }
  else if (currentMode == MODE_SETTINGS) {
    // Ayarlar ekrani degisikliklerde yeniden cizilir.
  }

  refreshOnlineData(millis());
}

// =====================================================
// AYARLAR / MENU / HESAP MAKINESI / KRONOMETRE
// =====================================================
void loadUserSettings() {
  simonDifficulty = preferences.getUChar("simon", 1);
  mazeDifficulty = preferences.getUChar("maze", 1);
  dinoDifficulty = preferences.getUChar("dino", 1);
  dinoHighScore = preferences.getInt("dinohi", 0);

  if (simonDifficulty > 2) simonDifficulty = 1;
  if (mazeDifficulty > 2) mazeDifficulty = 1;
  if (dinoDifficulty > 2) dinoDifficulty = 1;
}

void saveUserSettings() {
  preferences.putUChar("simon", simonDifficulty);
  preferences.putUChar("maze", mazeDifficulty);
  preferences.putUChar("dino", dinoDifficulty);
}

const char* difficultyLabel(uint8_t difficulty) {
  if (difficulty == 0) return "KOLAY";
  if (difficulty == 2) return "ZOR";
  return "NORMAL";
}

void drawAppIcon(int app, int x, int y, uint16_t color) {
  // 15x15 ikonlar: Ana ekran, Simon, Labirent, Dino, hesap,
  // kronometre ve ayarlar.
  if (app == 0) { // Ana ekran
    tft.drawLine(x, y + 6, x + 7, y, color);
    tft.drawLine(x + 7, y, x + 14, y + 6, color);
    tft.drawRect(x + 2, y + 6, 11, 9, color);
    tft.fillRect(x + 6, y + 10, 3, 5, color);
  } else if (app == 1) { // Simon Says
    tft.fillRect(x, y, 6, 6, ST77XX_RED);
    tft.fillRect(x + 8, y, 6, 6, ST77XX_GREEN);
    tft.fillRect(x, y + 8, 6, 6, ST77XX_BLUE);
    tft.fillRect(x + 8, y + 8, 6, 6, ST77XX_YELLOW);
  } else if (app == 2) { // Labirent
    tft.drawRect(x, y, 15, 15, color);
    tft.drawLine(x + 5, y, x + 5, y + 9, color);
    tft.drawLine(x + 5, y + 9, x + 11, y + 9, color);
    tft.drawLine(x + 11, y + 4, x + 11, y + 14, color);
  } else if (app == 3) { // Cyber T-Rex
    tft.fillRect(x + 5, y + 2, 8, 5, color);
    tft.fillRect(x + 3, y + 7, 10, 5, color);
    tft.fillRect(x + 1, y + 6, 3, 4, color);
    tft.drawPixel(x + 10, y + 4, COLOR_BG);
    tft.drawLine(x + 5, y + 12, x + 4, y + 14, color);
    tft.drawLine(x + 10, y + 12, x + 12, y + 14, color);
  } else if (app == 4) { // Hesap makinesi
    tft.drawRoundRect(x, y, 15, 15, 2, color);
    tft.fillRect(x + 3, y + 3, 9, 3, color);
    tft.drawPixel(x + 4, y + 9, color);
    tft.drawPixel(x + 8, y + 9, color);
    tft.drawPixel(x + 11, y + 9, color);
    tft.drawPixel(x + 4, y + 12, color);
    tft.drawPixel(x + 8, y + 12, color);
    tft.drawPixel(x + 11, y + 12, color);
  } else if (app == 5) { // Kronometre
    tft.drawCircle(x + 7, y + 8, 6, color);
    tft.drawFastVLine(x + 7, y + 3, 6, color);
    tft.drawFastHLine(x + 7, y + 8, 4, color);
    tft.drawFastHLine(x + 5, y, 5, color);
  } else { // Ayarlar
    tft.drawCircle(x + 7, y + 7, 6, color);
    tft.drawCircle(x + 7, y + 7, 2, color);
    for (int a = 0; a < 4; a++) {
      int xx = x + 7;
      int yy = y + 7;
      if (a == 0) yy -= 8;
      else if (a == 1) xx += 8;
      else if (a == 2) yy += 8;
      else xx -= 8;
      tft.drawPixel(xx, yy, color);
    }
  }
}

void drawMenuScreen() {
  tft.fillScreen(0x0008);
  drawHeader("UYGULAMALAR", 0x2128);

  const char* labels[MENU_COUNT] = {
    "Ana Ekran", "Simon S.", "Labirent", "T-Rex",
    "Hesap Mak", "Kronomet", "Ayarlar"
  };
  const uint16_t accents[MENU_COUNT] = {
    0x07FF, 0xF800, 0xA855, 0x07E0, 0xFFE0, 0x07E0, 0xF81F
  };

  for (int i = 0; i < MENU_COUNT; i++) {
    int col = i % 2;
    int row = i / 2;
    int x = 3 + col * 78;
    int y = 28 + row * 21;
    bool selected = (i == menuSelection);

    if (selected) {
      tft.fillRoundRect(x, y, 76, 19, 3, 0x2104);
      tft.drawRoundRect(x, y, 76, 19, 3, 0xFFE0);
    } else {
      tft.drawRoundRect(x, y, 76, 19, 3, 0x4208);
    }

    drawAppIcon(i, x + 3, y + 2, accents[i]);
    tft.setTextSize(1);
    tft.setTextColor(selected ? ST77XX_WHITE : 0xBDF7);
    tft.setCursor(x + 21, y + 7);
    tft.print(labels[i]);
  }

  // Gizli Blackjack burada gosterilmez.
  tft.fillRect(0, 116, 160, 12, 0x18C3);
  tft.setTextSize(1);
  tft.setTextColor(WiFi.status() == WL_CONNECTED ? ST77XX_GREEN : ST77XX_RED);
  tft.setCursor(4, 118);
  tft.print(WiFi.status() == WL_CONNECTED ? "ONLINE" : "OFFLINE");
  tft.setTextColor(ST77XX_WHITE);
  tft.setCursor(52, 118);
  tft.print("OK: AC  OKLAR: SEC");
}

void openSelectedApp() {
  switch (menuSelection) {
    case 0:
      currentMode = MODE_HOME;
      screenState = 1; // Saat sayfasinda acilsin.
      previousMillis = millis();
      screenNeedsUpdate = true;
      lastSecond = -1;
      break;
    case 1:
      currentMode = MODE_SIMON;
      initGame();
      break;
    case 2:
      currentMode = MODE_MAZE;
      initMazeGame();
      break;
    case 3:
      currentMode = MODE_DINO;
      initDinoGame();
      break;
    case 4:
      currentMode = MODE_CALCULATOR;
      initCalculator();
      break;
    case 5:
      currentMode = MODE_STOPWATCH;
      lastStopwatchDraw = 0;
      drawStopwatchScreen();
      break;
    case 6:
      currentMode = MODE_SETTINGS;
      settingSelection = 0;
      drawSettingsScreen();
      break;
  }
}

void handleMenuCommand(uint8_t command) {
  if (command == 0x18) { // Yukari: bir ust satir
    if (menuSelection >= 2) menuSelection -= 2;
    else if (menuSelection == 0) menuSelection = 6;
    else menuSelection = 5;
    menuNeedsUpdate = true;
  } else if (command == 0x52) { // Asagi: bir alt satir
    if (menuSelection + 2 < MENU_COUNT) menuSelection += 2;
    else menuSelection = (menuSelection % 2 == 0) ? 0 : 1;
    menuNeedsUpdate = true;
  } else if (command == 0x08) { // Sol: sol sutuna gec
    if (menuSelection % 2 == 1) menuSelection--;
    menuNeedsUpdate = true;
  } else if (command == 0x5A) { // Sag: sag sutuna gec
    if (menuSelection % 2 == 0 && menuSelection + 1 < MENU_COUNT) menuSelection++;
    menuNeedsUpdate = true;
  } else if (command == 0x1C) {
    openSelectedApp();
  }
}

void drawSettingsScreen() {
  tft.fillScreen(COLOR_BG);
  drawHeader("AYARLAR", 0x780F);

  const char* names[3] = {"Simon Says", "Labirent", "Cyber T-Rex"};
  String values[3] = {
    String(difficultyLabel(simonDifficulty)),
    String(difficultyLabel(mazeDifficulty)),
    String(difficultyLabel(dinoDifficulty))
  };

  for (int i = 0; i < 3; i++) {
    int y = 32 + i * 27;
    bool selected = (i == settingSelection);

    if (selected) {
      tft.fillRoundRect(4, y, 152, 23, 4, 0x2104);
      tft.drawRoundRect(4, y, 152, 23, 4, 0xFFE0);
      tft.setTextColor(ST77XX_WHITE);
    } else {
      tft.drawRoundRect(4, y, 152, 23, 4, 0x4208);
      tft.setTextColor(0xBDF7);
    }

    tft.setTextSize(1);
    tft.setCursor(10, y + 8);
    tft.print(names[i]);

    tft.setTextColor(selected ? 0xFFE0 : 0x7DFF);
    tft.setCursor(99, y + 8);
    tft.print(values[i]);
  }

  drawHint("OK/SAG:+  SOL:-  1:Menu");
}

void adjustSelectedSetting(int direction) {
  if (settingSelection == 0) {
    simonDifficulty = (simonDifficulty + direction + 3) % 3;
  } else if (settingSelection == 1) {
    mazeDifficulty = (mazeDifficulty + direction + 3) % 3;
  } else {
    dinoDifficulty = (dinoDifficulty + direction + 3) % 3;
  }

  saveUserSettings();
  drawSettingsScreen();
}

void handleSettingsCommand(uint8_t command) {
  if (command == 0x18) { // Yukari
    settingSelection = (settingSelection + 2) % 3;
    drawSettingsScreen();
  } else if (command == 0x52) { // Asagi
    settingSelection = (settingSelection + 1) % 3;
    drawSettingsScreen();
  } else if (command == 0x08) {
    adjustSelectedSetting(-1);
  } else if (command == 0x5A || command == 0x1C) {
    adjustSelectedSetting(1);
  }
}

int digitFromCommand(uint8_t command) {
  if (command == 0x19) return 0;
  if (command == 0x45) return 1;
  if (command == 0x46) return 2;
  if (command == 0x47) return 3;
  if (command == 0x44) return 4;
  if (command == 0x40) return 5;
  if (command == 0x43) return 6;
  if (command == 0x07) return 7;
  if (command == 0x15) return 8;
  if (command == 0x09) return 9;
  return -1;
}

String calcOperatorText() {
  if (calcOperator == 0) return "+";
  if (calcOperator == 1) return "-";
  if (calcOperator == 2) return "x";
  return "/";
}

void initCalculator() {
  calcStage = 0;
  calcEntry = "";
  calcA = 0;
  calcB = 0;
  calcResult = 0;
  calcOperator = 0;
  calcDivideByZero = false;
  drawCalculatorScreen();
}

void calculateResult() {
  calcB = calcEntry.toInt();
  calcDivideByZero = false;
  if (calcOperator == 0) calcResult = (double)calcA + (double)calcB;
  else if (calcOperator == 1) calcResult = (double)calcA - (double)calcB;
  else if (calcOperator == 2) calcResult = (double)calcA * (double)calcB;
  else if (calcB == 0) calcDivideByZero = true;
  else calcResult = (double)calcA / (double)calcB;
  calcStage = 3;
  drawCalculatorScreen();
}

void drawCalculatorScreen() {
  tft.fillScreen(COLOR_BG);
  drawHeader("HESAP MAKINESI", 0x05E0);

  tft.fillRoundRect(5, 30, 150, 49, 5, 0x1082);
  tft.drawRoundRect(5, 30, 150, 49, 5, 0x7DFF);

  tft.setTextSize(1);
  tft.setTextColor(0x7DFF);

  if (calcStage == 0) {
    tft.setCursor(12, 36);
    tft.print("ILK SAYI (A)");

    tft.setTextColor(ST77XX_WHITE);
    tft.setTextSize(2);
    tft.setCursor(12, 50);
    tft.print(calcEntry.length() ? calcEntry : "0");
  }
  else if (calcStage == 2) {
    tft.setCursor(12, 36);
    tft.print("ISLEM: ");
    tft.print(calcA);
    tft.print(" ");
    tft.print(calcOperatorText());

    tft.setTextColor(ST77XX_WHITE);
    tft.setTextSize(2);
    tft.setCursor(12, 50);
    tft.print(calcEntry.length() ? calcEntry : "0");
  }
  else {
    tft.setCursor(12, 36);
    tft.print(calcA);
    tft.print(" ");
    tft.print(calcOperatorText());
    tft.print(" ");
    tft.print(calcB);

    tft.setTextColor(0xFFE0);
    tft.setTextSize(2);
    tft.setCursor(10, 50);
    if (calcDivideByZero) {
      tft.setTextSize(1);
      tft.print("SIFIRA BOLUNMEZ");
    } else {
      String resultText = String(calcResult, 2);
      if (resultText.length() > 12) resultText = String(calcResult, 1);
      if (resultText.length() > 12) resultText = String(calcResult, 0);
      tft.print(resultText);
    }
  }

  // Her yon tusu sabit bir aritmetik isleme karsilik gelir.
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_WHITE);
  tft.setCursor(8, 86);
  tft.print("YUKARI: +   ASAGI: -");
  tft.setCursor(8, 100);
  tft.print("SAG: x      SOL: /");

  if (calcStage == 0) {
    drawHint("Sayi gir, yonle islem sec");
  } else if (calcStage == 2) {
    drawHint("OK: HESAPLA");
  } else {
    drawHint("OK: Yeni islem");
  }
}

void handleCalculatorCommand(uint8_t command) {
  int digit = digitFromCommand(command);

  // Sayilar sadece kumandanin sayi tuslarindan girilir.
  if (digit >= 0) {
    if (calcStage == 3) {
      // Sonuc ekranindayken yeni bir hesaplamaya basla.
      calcStage = 0;
      calcEntry = "";
      calcA = 0;
      calcB = 0;
      calcResult = 0;
      calcDivideByZero = false;
    }

    if (calcEntry.length() < 9) {
      calcEntry += String(digit);
    }

    drawCalculatorScreen();
    return;
  }

  // Yon tuslari: Yukari=toplama, Asagi=cikarma,
  // Sag=carpma, Sol=bolme.
  bool isOperatorKey =
    command == 0x18 || command == 0x52 ||
    command == 0x5A || command == 0x08;

  if (isOperatorKey) {
    uint8_t requestedOperator;

    if (command == 0x18) requestedOperator = 0;      // +
    else if (command == 0x52) requestedOperator = 1; // -
    else if (command == 0x5A) requestedOperator = 2; // x
    else requestedOperator = 3;                      // /

    if (calcStage == 0 && calcEntry.length() > 0) {
      calcA = calcEntry.toInt();
      calcEntry = "";
      calcOperator = requestedOperator;
      calcStage = 2;
    } else if (calcStage == 2) {
      // Ikinci sayiyi girerken baska bir yone basarsan islem degisir.
      calcOperator = requestedOperator;
    }

    drawCalculatorScreen();
    return;
  }

  if (command == 0x1C) { // OK
    if (calcStage == 2 && calcEntry.length() > 0) {
      calculateResult();
      return;
    }

    if (calcStage == 3) {
      initCalculator();
      return;
    }

    // Bos hesap makinesi ekraninda OK, menuye geri doner.
    if (calcStage == 0 && calcEntry.length() == 0) {
      currentMode = MODE_MENU;
      menuNeedsUpdate = true;
      return;
    }

    drawCalculatorScreen();
  }
}

void drawStopwatchScreen() {
  tft.fillScreen(COLOR_BG);
  drawHeader("KRONOMETRE", 0x3106);
  tft.drawRoundRect(5, 37, 150, 49, 6, 0x5D9F);
  tft.setTextColor(0x7DFF);
  tft.setTextSize(1);
  tft.setCursor(10, 28);
  tft.print(stopwatchRunning ? "CALISIYOR" : "DURAKLATILDI");
  updateStopwatchScreen();
  drawHint("OK: Baslat/Dur Asagi:Sifir");
}

void updateStopwatchScreen() {
  unsigned long now = millis();
  if (now - lastStopwatchDraw < 80) return;
  lastStopwatchDraw = now;
  unsigned long elapsed = stopwatchAccumulated;
  if (stopwatchRunning) elapsed += now - stopwatchStart;

  unsigned long minutes = elapsed / 60000UL;
  unsigned long seconds = (elapsed / 1000UL) % 60UL;
  unsigned long centiseconds = (elapsed / 10UL) % 100UL;
  char buf[16];
  snprintf(buf, sizeof(buf), "%02lu:%02lu.%02lu", minutes, seconds, centiseconds);

  tft.fillRect(8, 47, 144, 32, COLOR_BG);
  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(2);
  int x = (160 - (strlen(buf) * 12)) / 2;
  if (x < 2) x = 2;
  tft.setCursor(x, 55);
  tft.print(buf);

  tft.fillRect(8, 28, 100, 8, COLOR_BG);
  tft.setTextSize(1);
  tft.setTextColor(stopwatchRunning ? ST77XX_GREEN : 0xFFE0);
  tft.setCursor(10, 28);
  tft.print(stopwatchRunning ? "CALISIYOR" : "DURAKLATILDI");
}

void handleStopwatchCommand(uint8_t command) {
  if (command == 0x1C) {
    if (stopwatchRunning) {
      stopwatchAccumulated += millis() - stopwatchStart;
      stopwatchRunning = false;
    } else {
      stopwatchStart = millis();
      stopwatchRunning = true;
    }
    lastStopwatchDraw = 0;
    drawStopwatchScreen();
  } else if (command == 0x52) {
    stopwatchAccumulated = 0;
    if (stopwatchRunning) stopwatchStart = millis();
    lastStopwatchDraw = 0;
    drawStopwatchScreen();
  }
}

void drawHomeFooter() {
  drawHint("1: MENU  SOL/SAG: SAYFA");
}

void resetMazeMap() {
  memcpy(mazeMap, mazeMapTemplate, sizeof(mazeMap));
}

// =====================================================
// KILIT EKRANI VE IPUCU
// =====================================================
void drawLockScreen() {
  tft.fillScreen(COLOR_BG);
  drawHeader("SISTEM KILITLI", ST77XX_RED);
  tft.setTextColor(COLOR_TEXT);
  tft.setTextSize(2);
  tft.setCursor(30, 50);
  tft.print("SIFRE:");
  tft.setCursor(40, 80);
  tft.setTextColor(ST77XX_YELLOW);
  for (int i = 0; i < 4; i++) {
    if (i < enteredPassword.length()) tft.print("* ");
    else tft.print("_ ");
  }
}

void drawHint(String hint) {
  tft.fillRect(0, 118, 160, 10, 0x18C3);
  tft.setTextColor(COLOR_TEXT);
  tft.setTextSize(1);
  int xPos = (160 - (hint.length() * 6)) / 2;
  if (xPos < 0) xPos = 2;
  tft.setCursor(xPos, 119);
  tft.print(hint);
}

// =====================================================
// SIMON SAYS EKRANI VE TUS REHBERI
// =====================================================
void drawSimonBoard(int flashColor) {
  uint16_t red = (flashColor == 0) ? ST77XX_RED : 0x5000;
  uint16_t green = (flashColor == 1) ? ST77XX_GREEN : 0x0200;
  uint16_t blue = (flashColor == 2) ? ST77XX_BLUE : 0x000A;
  uint16_t yellow = (flashColor == 3) ? ST77XX_YELLOW : 0x5280;

  tft.fillRoundRect(8, 30, 70, 28, 4, red);
  tft.fillRoundRect(82, 30, 70, 28, 4, green);
  tft.fillRoundRect(8, 61, 70, 28, 4, blue);
  tft.fillRoundRect(82, 61, 70, 28, 4, yellow);
}

void drawSimonLegend() {
  tft.fillRect(0, 92, 160, 26, COLOR_BG);
  tft.setTextColor(COLOR_TEXT);
  tft.setTextSize(1);
  tft.setCursor(2, 95);
  tft.print("YUKARI=KIRMIZI SAG=YESIL");
  tft.setCursor(2, 107);
  tft.print("ASAGI=SARI SOL=MAVI");
}

void initGame() {
  sequenceLength = 1;
  playerStep = 0;
  score = 0;
  gameLost = false;
  isShowingSequence = true;
  simonSequence[0] = random(0, 4);
  tft.fillScreen(COLOR_BG);
  drawHeader("SIMON SAYS", COLOR_TASK);
  drawSimonBoard(-1);
  drawSimonLegend();
}

void showSequence() {
  tft.fillScreen(COLOR_BG);
  drawHeader("EZBERLE!", COLOR_TASK);
  drawSimonLegend();
  delay(350);

  int flashMs = (simonDifficulty == 0) ? 750 : ((simonDifficulty == 1) ? 500 : 280);
  int gapMs = (simonDifficulty == 0) ? 280 : ((simonDifficulty == 1) ? 170 : 90);

  for (int i = 0; i < sequenceLength; i++) {
    drawSimonBoard(simonSequence[i]);
    drawSimonLegend();
    delay(flashMs);
    drawSimonBoard(-1);
    drawSimonLegend();
    delay(gapMs);
  }

  drawHeader("SIRA SENDE!", COLOR_DATE);
  drawSimonBoard(-1);
  drawSimonLegend();
  isShowingSequence = false;
}

// =====================================================
// 3D LABIRENT
// =====================================================
void initMazeGame() {
  resetMazeMap();
  px = 1.5;
  py = 1.5;
  pa = 0.0;
  mazeWon = false;
  mazeNeedsUpdate = true;
  chestsCollected = 0;
  mazeStatusUntil = 0;

  // Zorluk: kolay sandik zorunlu degil, normal 2, zor 3.
  mazeRequiredChests = (mazeDifficulty == 0) ? 0 : ((mazeDifficulty == 1) ? 2 : 3);

  tft.fillScreen(COLOR_BG);
  drawHint("Oklari kullan  1:Menu");
}

void render3DMaze() {
  if (mazeWon) {
    tft.fillScreen(COLOR_BG);
    drawHeader("HAZINE BULUNDU!", 0x07E0);
    tft.setTextColor(COLOR_TEXT);
    tft.setTextSize(2);
    tft.setCursor(15, 55);
    tft.print("TEBRIKLER!");
    tft.setTextSize(1);
    tft.setTextColor(0x07FF);
    tft.setCursor(10, 95);
    tft.print("Tum sandiklar toplandi.");
    drawHint("OK: Yeniden  1: Menu");
    return;
  }

  int viewHeight = 90;
  int startY = 25;
  int numRays = 80;
  float fov = 1.0472;
  float maxViewDistance = (mazeDifficulty == 0) ? 12.0f : ((mazeDifficulty == 1) ? 9.0f : 6.5f);
  if (millis() < mazeStatusUntil) {
    drawHeader("SANDIKLARI TOPLA!", ST77XX_RED);
  } else {
    drawHeader("LABIRENT " + String(chestsCollected) + "/3", 0xA855);
  }

  for (int r = 0; r < numRays; r++) {
    float rayAngle = (pa - fov / 2.0) + ((float)r / (float)numRays) * fov;
    float distanceToWall = 0;
    bool hitWall = false, hitExit = false, hitChest = false;
    float eyeX = cos(rayAngle), eyeY = sin(rayAngle);
    while (!hitWall && distanceToWall < maxViewDistance) {
      distanceToWall += 0.08;
      int testX = (int)(px + eyeX * distanceToWall);
      int testY = (int)(py + eyeY * distanceToWall);
      if (testX < 0 || testX >= MAP_WIDTH || testY < 0 || testY >= MAP_HEIGHT) {
        hitWall = true; distanceToWall = maxViewDistance;
      } else if (mazeMap[testY][testX] == 1) {
        hitWall = true;
      } else if (mazeMap[testY][testX] == 2) {
        hitWall = true; hitExit = true;
      } else if (mazeMap[testY][testX] == 3) {
        hitWall = true; hitChest = true;
      }
    }
    float correctedDist = distanceToWall * cos(rayAngle - pa);
    if (correctedDist < 0.1) correctedDist = 0.1;
    int wallHeight = (int)(viewHeight / correctedDist);
    if (wallHeight > viewHeight) wallHeight = viewHeight;
    int ceiling = (viewHeight - wallHeight) / 2;
    int floorLine = viewHeight - ceiling;
    uint16_t wallColor;
    if (hitExit) wallColor = ST77XX_YELLOW;
    else if (hitChest) wallColor = ST77XX_RED;
    else {
      int shade = 31 - (int)(correctedDist * 2.5);
      if (shade < 4) shade = 4;
      wallColor = tft.color565(0, shade * 4, shade * 8);
    }
    int x1 = r * 2, x2 = x1 + 1;
    tft.drawFastVLine(x1, startY, ceiling, 0x10A2);
    tft.drawFastVLine(x2, startY, ceiling, 0x10A2);
    tft.drawFastVLine(x1, startY + ceiling, wallHeight, wallColor);
    tft.drawFastVLine(x2, startY + ceiling, wallHeight, wallColor);
    tft.drawFastVLine(x1, startY + floorLine, viewHeight - floorLine, 0x18C3);
    tft.drawFastVLine(x2, startY + floorLine, viewHeight - floorLine, 0x18C3);
  }

  int mapStartX = 132, mapStartY = 28;
  for (int my = 0; my < MAP_HEIGHT; my++) {
    for (int mx = 0; mx < MAP_WIDTH; mx++) {
      uint16_t mc = COLOR_BG;
      if (mazeMap[my][mx] == 1) mc = 0x421F;
      else if (mazeMap[my][mx] == 2) mc = ST77XX_YELLOW;
      else if (mazeMap[my][mx] == 3) mc = ST77XX_RED;
      if ((int)px == mx && (int)py == my) mc = ST77XX_GREEN;
      tft.fillRect(mapStartX + mx * 2, mapStartY + my * 2, 2, 2, mc);
    }
  }
  drawHint("OK: Yeniden  1: Menu");
}

// =====================================================
// CYBER T-REX (DINO) OYUNU
// =====================================================
void initDinoGame() {
  dinoY = 88.0f;
  dinoVY = 0.0f;
  isJumping = false;
  dinoGameOver = false;
  dinoScore = 0;
  obstacleX1 = 180.0f;
  obstacleX2 = 310.0f;
  obstacleType1 = random(0, 2);
  obstacleType2 = random(0, 2);
  lastDinoFrame = millis();
  lastDinoScoreTick = millis();

  tft.fillScreen(COLOR_BG);
  drawHeader("CYBER T-REX", 0x07E0);
  drawHint("OK/YUKARI: ZIPLA  1: MENU");
}

void drawCactus(int cx, int type, uint16_t color) {
  if (type == 0) {
    tft.fillRect(cx, 102, 6, 12, color);
    tft.fillRect(cx - 4, 105, 4, 4, color);
    tft.fillRect(cx + 6, 103, 4, 5, color);
  } else {
    tft.fillRect(cx, 98, 6, 16, color);
    tft.fillRect(cx - 4, 104, 4, 6, color);
    tft.fillRect(cx + 6, 100, 4, 6, color);
    tft.fillRect(cx + 10, 106, 4, 8, color);
  }
}

void drawDinoGameFrame() {
  if (dinoGameOver) return;

  unsigned long now = millis();

  // Puan zamanla artar, kare hizina bagli degildir.
  if (now - lastDinoScoreTick >= 100) {
    dinoScore += (now - lastDinoScoreTick) / 100;
    lastDinoScoreTick += ((now - lastDinoScoreTick) / 100) * 100;
  }

  // Fizik: yercekimi ve ziplama.
  dinoVY += 0.62f;
  dinoY += dinoVY;
  if (dinoY >= 88.0f) {
    dinoY = 88.0f;
    dinoVY = 0.0f;
    isJumping = false;
  }

  float baseSpeed = (dinoDifficulty == 0) ? 2.4f : ((dinoDifficulty == 1) ? 3.1f : 3.9f);
  float speed = baseSpeed + (dinoScore * 0.0015f);
  if (speed > 6.0f) speed = 6.0f;

  obstacleX1 -= speed;
  obstacleX2 -= speed;

  int minGap = (dinoDifficulty == 0) ? 135 : ((dinoDifficulty == 1) ? 112 : 88);
  int maxGap = minGap + ((dinoDifficulty == 0) ? 65 : 48);

  // Ekrandan cikan engel en sagdaki engelin arkasina yeniden yerlestirilir.
  if (obstacleX1 < -18) {
    obstacleX1 = max(obstacleX1, obstacleX2) + random(minGap, maxGap + 1);
    obstacleType1 = random(0, 2);
  }
  if (obstacleX2 < -18) {
    obstacleX2 = max(obstacleX1, obstacleX2) + random(minGap, maxGap + 1);
    obstacleType2 = random(0, 2);
  }

  bool isNight = (dinoScore / 150) % 2 == 1;
  uint16_t bg = isNight ? ST77XX_BLACK : ST77XX_WHITE;
  uint16_t fg = isNight ? ST77XX_WHITE : ST77XX_BLACK;

  // Carpisma hitboxlari: dino yatay alanı x=16..40.
  bool hit = false;
  int dinoLeft = 16;
  int dinoRight = 40;
  int dinoBottom = (int)dinoY + 26;

  for (int i = 0; i < 2; i++) {
    int ox = (int)((i == 0) ? obstacleX1 : obstacleX2);
    int type = (i == 0) ? obstacleType1 : obstacleType2;
    int cactusLeft = ox - 4;
    int cactusRight = ox + ((type == 0) ? 10 : 14);
    int cactusTop = (type == 0) ? 102 : 98;

    if (cactusRight >= dinoLeft && cactusLeft <= dinoRight && dinoBottom >= cactusTop) {
      hit = true;
      break;
    }
  }

  if (hit) {
    dinoGameOver = true;
    if (dinoScore > dinoHighScore) {
      dinoHighScore = dinoScore;
      preferences.putInt("dinohi", dinoHighScore);
    }

    tft.fillScreen(ST7735_BLACK);
    drawHeader("OYUN BITTI!", ST7735_RED);
    tft.setTextColor(ST7735_WHITE);
    tft.setTextSize(2);
    tft.setCursor(18, 48);
    tft.print("Skor: ");
    tft.print(dinoScore);
    tft.setTextSize(1);
    tft.setTextColor(ST7735_YELLOW);
    tft.setCursor(18, 77);
    tft.print("Rekor: ");
    tft.print(dinoHighScore);
    drawHint("OK: Yeniden  1: Menu");
    return;
  }

  // Kare cizimi.
  tft.fillRect(0, 25, 160, 93, bg);
  tft.fillRect(0, 114, 160, 2, fg);

  tft.setTextColor(fg);
  tft.setTextSize(1);
  tft.setCursor(91, 29);
  tft.print("HI ");
  tft.print(dinoHighScore);
  tft.setCursor(91, 40);
  tft.print("SC ");
  tft.print(dinoScore);

  if (obstacleX1 >= -15 && obstacleX1 < 160) {
    drawCactus((int)obstacleX1, obstacleType1, fg);
  }
  if (obstacleX2 >= -15 && obstacleX2 < 160) {
    drawCactus((int)obstacleX2, obstacleType2, fg);
  }

  // Piksel T-Rex.
  int dx = 18;
  int dy = (int)dinoY;
  tft.fillRect(dx + 10, dy, 8, 6, fg);
  tft.drawPixel(dx + 12, dy + 2, bg);
  tft.fillRect(dx + 10, dy + 6, 10, 4, fg);
  tft.fillRect(dx + 6, dy + 6, 4, 12, fg);
  tft.fillRect(dx + 2, dy + 10, 12, 10, fg);
  tft.fillRect(dx, dy + 8, 4, 8, fg);
  tft.fillRect(dx + 14, dy + 12, 4, 2, fg);

  // Kosma animasyonu / ziplama pozu.
  if (isJumping) {
    tft.fillRect(dx + 4, dy + 20, 3, 4, fg);
    tft.fillRect(dx + 10, dy + 20, 3, 4, fg);
  } else if ((now / 100) % 2 == 0) {
    tft.fillRect(dx + 4, dy + 20, 3, 4, fg);
    tft.fillRect(dx + 10, dy + 20, 3, 6, fg);
  } else {
    tft.fillRect(dx + 4, dy + 20, 3, 6, fg);
    tft.fillRect(dx + 10, dy + 20, 3, 4, fg);
  }

  drawHint("OK/YUKARI: ZIPLA  1: MENU");
}

// =====================================================
// BLACKJACK - RENKLI KARTLAR VE DAGITIM ANIMASYONU
// =====================================================

void initBlackjack() {
  bjGameOver = false;
  bjAnimActive = false;
  playerCount = 0;
  dealerCount = 0;
  bjMessage = "KARTLAR DAGITILIYOR";

  drawBlackjackScreen();

  // Ilk dagitim: oyuncu, krupiye, oyuncu, krupiye.
  playerHand[playerCount] = random(1, 14);
  playerSuit[playerCount] = random(0, 4);
  int idx = playerCount++;
  animateCardDeal(false, idx);

  dealerHand[dealerCount] = random(1, 14);
  dealerSuit[dealerCount] = random(0, 4);
  idx = dealerCount++;
  animateCardDeal(true, idx);

  playerHand[playerCount] = random(1, 14);
  playerSuit[playerCount] = random(0, 4);
  idx = playerCount++;
  animateCardDeal(false, idx);

  dealerHand[dealerCount] = random(1, 14);
  dealerSuit[dealerCount] = random(0, 4);
  idx = dealerCount++;
  animateCardDeal(true, idx);

  int pTotal = calculateHand(playerHand, playerCount);
  bjMessage = (pTotal == 21) ? "21! ASAGI=KAL" : "YUKARI=KART ASAGI=KAL";
  drawBlackjackScreen();
}

int getCardVal(int card) {
  if (card == 1) return 11;       // As
  if (card >= 10) return 10;      // Vale, Kiz, Papaz
  return card;
}

String getCardName(int card) {
  if (card == 1) return "A";
  if (card == 11) return "J";
  if (card == 12) return "Q";
  if (card == 13) return "K";
  return String(card);
}

int calculateHand(int hand[], int count) {
  int total = 0;
  int aces = 0;

  for (int i = 0; i < count; i++) {
    total += getCardVal(hand[i]);
    if (hand[i] == 1) aces++;
  }

  // As, 21'i asmamak icin gerekirse 11 yerine 1 sayilir.
  while (total > 21 && aces > 0) {
    total -= 10;
    aces--;
  }

  return total;
}

int blackjackCardX(int count, int index) {
  const int cardW = 22;
  const int gap = 2;
  int totalW = count * cardW + (count > 0 ? (count - 1) * gap : 0);
  int startX = (160 - totalW) / 2;
  if (startX < 2) startX = 2;
  return startX + index * (cardW + gap);
}

// Kucuk, ozel cizilmis kart sembolleri: kupa, karo, sinek, maca.
void drawSuitSymbol(int cx, int cy, uint8_t suit, uint16_t color) {
  switch (suit) {
    case 0: // Kupa
      tft.fillCircle(cx - 2, cy - 1, 2, color);
      tft.fillCircle(cx + 2, cy - 1, 2, color);
      tft.fillTriangle(cx - 4, cy, cx + 4, cy, cx, cy + 5, color);
      break;

    case 1: // Karo
      tft.fillTriangle(cx, cy - 5, cx - 4, cy, cx, cy + 5, color);
      tft.fillTriangle(cx, cy - 5, cx + 4, cy, cx, cy + 5, color);
      break;

    case 2: // Sinek
      tft.fillCircle(cx, cy - 2, 2, color);
      tft.fillCircle(cx - 3, cy + 1, 2, color);
      tft.fillCircle(cx + 3, cy + 1, 2, color);
      tft.fillTriangle(cx - 2, cy + 1, cx + 2, cy + 1, cx, cy + 5, color);
      break;

    default: // Maca
      tft.fillTriangle(cx, cy - 5, cx - 4, cy + 1, cx + 4, cy + 1, color);
      tft.fillCircle(cx - 2, cy, 2, color);
      tft.fillCircle(cx + 2, cy, 2, color);
      tft.fillTriangle(cx - 2, cy + 1, cx + 2, cy + 1, cx, cy + 5, color);
      break;
  }
}

void drawCardBox(int x, int y, int cardRank, uint8_t suit, bool hidden) {
  const int cardW = 22;
  const int cardH = 30;

  if (hidden) {
    // Mavi kart sirti, altin cerceve ve capraz desen.
    tft.fillRoundRect(x, y, cardW, cardH, 3, BJ_CARD_BACK);
    tft.drawRoundRect(x, y, cardW, cardH, 3, ST77XX_WHITE);
    tft.drawRoundRect(x + 3, y + 3, cardW - 6, cardH - 6, 2, BJ_GOLD);
    tft.drawLine(x + 5, y + 6, x + 17, y + 22, BJ_GOLD);
    tft.drawLine(x + 5, y + 13, x + 13, y + 24, BJ_GOLD);
    tft.drawLine(x + 9, y + 5, x + 17, y + 16, BJ_GOLD);
    tft.setTextSize(1);
    tft.setTextColor(ST77XX_WHITE);
    tft.setCursor(x + 8, y + 11);
    tft.print("?");
    return;
  }

  uint16_t ink = (suit == 0 || suit == 1) ? BJ_RED : ST77XX_BLACK;

  // Kart yuzu: krem-beyaz zemin, ince dis ve ic cerceve.
  tft.fillRoundRect(x, y, cardW, cardH, 3, 0xFFFF);
  tft.drawRoundRect(x, y, cardW, cardH, 3, BJ_GOLD);
  tft.drawRoundRect(x + 1, y + 1, cardW - 2, cardH - 2, 2, 0x9CF3);

  // Sol ustte buyuk okunabilir kart degeri.
  tft.setTextColor(ink);
  tft.setTextSize(1);
  tft.setCursor(x + 2, y + 3);
  tft.print(getCardName(cardRank));

  // Ortada renkli takimi goster.
  drawSuitSymbol(x + 11, y + 17, suit, ink);

  // Alt sagda kucuk takim isareti.
  drawSuitSymbol(x + 17, y + 25, suit, ink);
}

void drawBlackjackScreen() {
  // Yesil kumasa benzeyen masa ve kenarlik.
  tft.fillScreen(BJ_FELT);
  tft.drawRoundRect(1, 1, 158, 126, 5, BJ_GOLD);

  // Baslik.
  tft.fillRect(3, 3, 154, 17, BJ_FELT_DARK);
  tft.setTextColor(BJ_GOLD);
  tft.setTextSize(2);
  tft.setCursor(25, 4);
  tft.print("BLACKJACK");
  tft.drawFastHLine(4, 20, 152, BJ_GOLD);

  // Para / altin gostergesi.
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_WHITE);
  tft.setCursor(7, 25);
  tft.print("PARA:");
  tft.setTextColor(BJ_GOLD);
  tft.print(bjMoney);

  tft.setTextColor(ST77XX_WHITE);
  tft.setCursor(100, 25);
  tft.print("ALTIN:");
  tft.setTextColor(BJ_GOLD);
  tft.print(bjGold);

  // Krupiye etiketi ve puani.
  tft.setTextColor(0xDFFB);
  tft.setCursor(6, 35);
  tft.print("KRUPIYE");

  int dTotal = calculateHand(dealerHand, dealerCount);
  tft.setCursor(101, 35);
  if (bjGameOver) {
    tft.setTextColor(BJ_GOLD);
    tft.print("PUAN:");
    tft.print(dTotal);
  } else {
    tft.setTextColor(0xAEB7);
    tft.print("KAPALI");
  }

  // Krupiye kartlari.
  for (int i = 0; i < dealerCount; i++) {
    if (bjAnimActive && bjAnimDealer && bjAnimIndex == i) continue;
    int x = blackjackCardX(dealerCount, i);
    bool hide = (!bjGameOver && i == 1);
    drawCardBox(x, 43, dealerHand[i], dealerSuit[i], hide);
  }

  // Orta ayirici.
  tft.drawFastHLine(7, 77, 146, BJ_GOLD);
  tft.fillCircle(80, 77, 2, BJ_GOLD);

  // Oyuncu etiketi ve puani.
  int pTotal = calculateHand(playerHand, playerCount);
  tft.setTextColor(0xDFFB);
  tft.setCursor(6, 79);
  tft.print("SEN");
  tft.setCursor(118, 79);
  tft.setTextColor(pTotal > 21 ? BJ_RED : BJ_GOLD);
  tft.print("PUAN:");
  tft.print(pTotal);

  // Oyuncu kartlari.
  for (int i = 0; i < playerCount; i++) {
    if (bjAnimActive && !bjAnimDealer && bjAnimIndex == i) continue;
    int x = blackjackCardX(playerCount, i);
    drawCardBox(x, 87, playerHand[i], playerSuit[i], false);
  }

  // Dagitilan karti hareketli ciz.
  if (bjAnimActive && bjAnimIndex >= 0) {
    int rank = bjAnimDealer ? dealerHand[bjAnimIndex] : playerHand[bjAnimIndex];
    uint8_t suit = bjAnimDealer ? dealerSuit[bjAnimIndex] : playerSuit[bjAnimIndex];
    bool hide = bjAnimDealer && !bjGameOver && bjAnimIndex == 1;
    drawCardBox(bjAnimX, bjAnimY, rank, suit, hide);
  }

  // Alt kontrol / sonuc satiri.
  tft.fillRect(3, 119, 154, 7, BJ_FELT_DARK);
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_WHITE);
  int hintX = (160 - (bjMessage.length() * 6)) / 2;
  if (hintX < 4) hintX = 4;
  tft.setCursor(hintX, 120);
  tft.print(bjMessage);
}

void animateCardDeal(bool dealer, int cardIndex) {
  bjAnimActive = true;
  bjAnimDealer = dealer;
  bjAnimIndex = cardIndex;

  int targetX = blackjackCardX(dealer ? dealerCount : playerCount, cardIndex);
  int targetY = dealer ? 43 : 87;
  const int startX = 132;
  const int startY = 25;
  const int frames = 7;

  for (int frame = 0; frame <= frames; frame++) {
    float t = (float)frame / (float)frames;
    // Yumusak ease-out hareketi.
    float eased = 1.0f - (1.0f - t) * (1.0f - t);
    bjAnimX = startX + (int)((targetX - startX) * eased);
    bjAnimY = startY + (int)((targetY - startY) * eased);
    drawBlackjackScreen();
    delay(18);
  }

  bjAnimActive = false;
  bjAnimIndex = -1;
  drawBlackjackScreen();
}

void playerHit() {
  if (bjGameOver) return;

  if (playerCount >= 6) {
    bjMessage = "6 KART! ASAGI=KAL";
    drawBlackjackScreen();
    return;
  }

  int idx = playerCount;
  playerHand[idx] = random(1, 14);
  playerSuit[idx] = random(0, 4);
  playerCount++;

  int pTotal = calculateHand(playerHand, playerCount);

  if (pTotal > 21) {
    bjGameOver = true;
    bjMoney -= bjBet;
    if (bjMoney < 0) bjMoney = 0;
    bjMessage = "BUST! OK=YENI";
  } else if (pTotal == 21) {
    bjMessage = "21! ASAGI=KAL";
  } else {
    bjMessage = "YUKARI=KART ASAGI=KAL";
  }

  animateCardDeal(false, idx);
}

void dealerTurn() {
  if (bjGameOver) return;

  int dTotal = calculateHand(dealerHand, dealerCount);
  int dealerStandAt = 17; // Standart Blackjack: krupiye 17 veya ustunde kalir.
  while (dTotal < dealerStandAt && dealerCount < 6) {
    int idx = dealerCount;
    dealerHand[idx] = random(1, 14);
    dealerSuit[idx] = random(0, 4);
    dealerCount++;
    bjMessage = "KRUPIYE KART CEKIYOR";
    animateCardDeal(true, idx);
    dTotal = calculateHand(dealerHand, dealerCount);
  }

  int pTotal = calculateHand(playerHand, playerCount);
  bjGameOver = true;

  if (dTotal > 21 || pTotal > dTotal) {
    bjMessage = "KAZANDIN! +50";
    bjMoney += 50;
    if (bjMoney > 9999) {
      bjGold++;
      bjMoney = 0;
      bjMessage = "ALTIN KAZANDIN!";
    }
  } else if (pTotal < dTotal) {
    bjMessage = "KAYBETTIN! OK=YENI";
    bjMoney -= bjBet;
    if (bjMoney < 0) bjMoney = 0;
  } else {
    bjMessage = "BERABERE! OK=YENI";
  }

  drawBlackjackScreen();
}

// =====================================================
// BILGI EKRANLARI
// =====================================================
void drawWeatherScreen() {
  drawHeader("HAVA DURUMU  1/5", 0x18E3);

  tft.setTextColor(0x7DFF);
  tft.setTextSize(1);
  tft.setCursor(8, 31);
  tft.print("ATAKUM / SAMSUN");

  tft.drawRoundRect(5, 43, 150, 54, 6, 0x3D7F);
  if (hasWeatherData) {
    tft.setTextColor(ST77XX_WHITE);
    tft.setTextSize(3);
    tft.setCursor(15, 53);
    tft.print(currentTemp, 1);
    tft.print("C");
    tft.setTextSize(1);
    tft.setTextColor(0xFFE0);
    tft.setCursor(85, 57);
    tft.print(weatherDesc.substring(0, 11));
    tft.setCursor(85, 72);
    tft.print("Guncel veri");
  } else {
    tft.setTextColor(ST77XX_WHITE);
    tft.setTextSize(2);
    tft.setCursor(20, 57);
    tft.print("--.- C");
    tft.setTextSize(1);
    tft.setCursor(20, 81);
    tft.print(WiFi.status() == WL_CONNECTED ? "Hava verisi bekleniyor" : "Wi-Fi yok / son veri yok");
  }
  tft.setTextSize(1);
  tft.setTextColor(WiFi.status() == WL_CONNECTED ? ST77XX_GREEN : ST77XX_RED);
  tft.setCursor(8, 103);
  tft.print(WiFi.status() == WL_CONNECTED ? "> ONLINE" : "> OFFLINE");
}

void drawTimeScreen() {
  drawHeader("SAAT  2/5", 0x3106);
  tft.drawRoundRect(5, 37, 150, 50, 6, 0x5D9F);

  struct tm timeinfo;
  if (getLocalTime(&timeinfo, 10)) {
    char hm[6];
    char sec[4];
    strftime(hm, sizeof(hm), "%H:%M", &timeinfo);
    strftime(sec, sizeof(sec), "%S", &timeinfo);
    tft.setTextColor(ST77XX_WHITE);
    tft.setTextSize(3);
    tft.setCursor(12, 50);
    tft.print(hm);
    tft.setTextSize(2);
    tft.setTextColor(0x7DFF);
    tft.setCursor(112, 55);
    tft.print(sec);

    const char* daysShort[7] = {"PAZAR", "PAZARTESI", "SALI", "CARSAMBA", "PERSEMBE", "CUMA", "CUMARTESI"};
    tft.setTextColor(0xFFE0);
    tft.setTextSize(1);
    tft.setCursor(8, 98);
    tft.print(daysShort[timeinfo.tm_wday]);
    tft.setCursor(105, 98);
    tft.print(timeinfo.tm_mday);
    tft.print("/");
    tft.print(timeinfo.tm_mon + 1);
  } else {
    tft.setTextColor(ST77XX_WHITE);
    tft.setTextSize(2);
    tft.setCursor(22, 55);
    tft.print("--:--:--");
    tft.setTextSize(1);
    tft.setCursor(14, 96);
    tft.print("Saat icin internet gerekli");
  }
}

void updateTimeDynamic() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo, 10)) return;
  if (timeinfo.tm_sec != lastSecond) {
    lastSecond = timeinfo.tm_sec;
    tft.fillRect(8, 44, 144, 37, COLOR_BG);
    tft.drawRoundRect(5, 37, 150, 50, 6, 0x5D9F);
    char hm[6];
    char sec[4];
    strftime(hm, sizeof(hm), "%H:%M", &timeinfo);
    strftime(sec, sizeof(sec), "%S", &timeinfo);
    tft.setTextColor(ST77XX_WHITE);
    tft.setTextSize(3);
    tft.setCursor(12, 50);
    tft.print(hm);
    tft.setTextSize(2);
    tft.setTextColor(0x7DFF);
    tft.setCursor(112, 55);
    tft.print(sec);
  }
}

void drawDateScreen() {
  drawHeader("TARIH  3/5", 0x05E0);
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo, 10)) {
    tft.setTextColor(COLOR_TEXT);
    tft.setCursor(10, 55);
    tft.print("Saat icin internet gerekli");
    return;
  }

  const char* months[12] = {"OCAK", "SUBAT", "MART", "NISAN", "MAYIS", "HAZIRAN", "TEMMUZ", "AGUSTOS", "EYLUL", "EKIM", "KASIM", "ARALIK"};
  tft.drawRoundRect(20, 32, 120, 72, 8, 0x45F5);
  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(4);
  tft.setCursor(54, 41);
  if (timeinfo.tm_mday < 10) tft.print("0");
  tft.print(timeinfo.tm_mday);
  tft.setTextSize(2);
  tft.setTextColor(0xFFE0);
  int mx = (160 - (strlen(months[timeinfo.tm_mon]) * 12)) / 2;
  if (mx < 3) mx = 3;
  tft.setCursor(mx, 76);
  tft.print(months[timeinfo.tm_mon]);
  tft.setTextSize(1);
  tft.setTextColor(0x7DFF);
  tft.setCursor(60, 93);
  tft.print(timeinfo.tm_year + 1900);
}

void drawDaysScreen() {
  drawHeader("HAFTANIN GUNLERI  4/5", 0x780F);
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo, 10)) {
    tft.setTextColor(COLOR_TEXT);
    tft.setCursor(10, 55);
    tft.print("Saat icin internet gerekli");
    return;
  }

  const char* days[7] = {"PAZAR", "PAZARTESI", "SALI", "CARSAMBA", "PERSEMBE", "CUMA", "CUMARTESI"};
  for (int i = 0; i < 7; i++) {
    int y = 29 + i * 12;
    bool today = (i == timeinfo.tm_wday);
    if (today) {
      tft.fillRoundRect(8, y, 144, 11, 3, 0x780F);
      tft.setTextColor(ST77XX_WHITE);
    } else {
      tft.setTextColor(0xA514);
    }
    tft.setTextSize(1);
    tft.setCursor(15, y + 2);
    tft.print(days[i]);
    if (today) {
      tft.setCursor(112, y + 2);
      tft.print("BUGUN");
    }
  }
}

void drawFinanceScreen() {
  drawHeader("PIYASA  5/5", 0xFD20);
  tft.setTextSize(1);
  tft.setTextColor(0x7DFF);
  tft.setCursor(8, 31);
  tft.print("SON ALINAN DEGERLER");

  tft.drawRoundRect(5, 43, 150, 26, 5, 0xFD20);
  tft.setTextColor(ST77XX_WHITE);
  tft.setCursor(13, 53);
  tft.print("EUR / TRY");
  tft.setTextColor(0xFFE0);
  tft.setCursor(91, 53);
  tft.print(euroRate, 2);

  tft.drawRoundRect(5, 74, 150, 26, 5, 0xFD20);
  tft.setTextColor(ST77XX_WHITE);
  tft.setCursor(13, 84);
  tft.print("24K ALTIN");
  tft.setTextColor(0xFFE0);
  tft.setCursor(91, 84);
  tft.print(gold24, 0);
  tft.print(" TL/g");

  tft.setTextColor(WiFi.status() == WL_CONNECTED ? ST77XX_GREEN : ST77XX_RED);
  tft.setCursor(8, 104);
  tft.print(WiFi.status() == WL_CONNECTED ? "ONLINE" : "OFFLINE - SON VERI");
}

void drawHeader(String title, uint16_t color) {
  tft.fillRect(0, 0, 160, 25, color);
  tft.setTextColor(COLOR_TEXT);
  tft.setTextSize(1);
  int xPos = (160 - (title.length() * 6)) / 2;
  if (xPos < 2) xPos = 2;
  tft.setCursor(xPos, 8);
  tft.print(title.substring(0, 26));
}

// =====================================================
// INTERNET API FONKSIYONLARI
// =====================================================
void fetchWeather() {
  if (WiFi.status() != WL_CONNECTED) { weatherDesc = "Cevrimdisi"; return; }
  HTTPClient http;
  String url = "http://api.openweathermap.org/data/2.5/weather?q=" + String(city) + "&units=metric&appid=" + String(weatherApiKey) + "&lang=tr";
  http.setConnectTimeout(2500); http.setTimeout(2500);
  if (!http.begin(url)) return;
  int httpCode = http.GET();
  if (httpCode > 0) {
    String payload = http.getString();
    DynamicJsonDocument doc(2048);
    DeserializationError error = deserializeJson(doc, payload);
    if (!error && doc.containsKey("main")) {
      currentTemp = doc["main"]["temp"].as<float>();
      String rawDesc = doc["weather"][0]["description"].as<String>();
      weatherDesc = cleanTurkishChars(rawDesc);
      hasWeatherData = true;
    } else Serial.println("Hava durumu JSON verisi okunamadi.");
  } else Serial.printf("Hava durumu HTTP hatasi: %d\n", httpCode);
  http.end();
}

void fetchFinance() {
  if (WiFi.status() != WL_CONNECTED) return;
  HTTPClient http;
  String payload;
  String eurUrl = "https://v6.exchangerate-api.com/v6/" + String(eurApiKey) + "/latest/EUR";
  http.setConnectTimeout(3000); http.setTimeout(3000);
  if (http.begin(eurUrl)) {
    int code = http.GET();
    if (code > 0) {
      payload = http.getString();
      DynamicJsonDocument doc(2048);
      DeserializationError error = deserializeJson(doc, payload);
      if (!error && !doc["conversion_rates"]["TRY"].isNull()) euroRate = doc["conversion_rates"]["TRY"].as<float>();
    }
    http.end();
  }

  String goldUrl = "https://www.goldapi.io/api/XAU/TRY";
  http.setConnectTimeout(3000); http.setTimeout(3000);
  if (http.begin(goldUrl)) {
    // Bu degeri GoldAPI panelindeki gecerli token ile eslestir.
    http.addHeader("x-access-token", goldApiKey);
    http.addHeader("Content-Type", "application/json");
    int code = http.GET();
    if (code == 200) {
      payload = http.getString();
      DynamicJsonDocument doc(1024);
      DeserializationError error = deserializeJson(doc, payload);
      if (!error && !doc["price_gram_24k"].isNull()) gold24 = doc["price_gram_24k"].as<float>();
    } else Serial.printf("Altin API HTTP hatasi: %d\n", code);
    http.end();
  }
}

String cleanTurkishChars(String str) {
  str.replace("ç", "c"); str.replace("Ç", "C");
  str.replace("ğ", "g"); str.replace("Ğ", "G");
  str.replace("ı", "i"); str.replace("İ", "I");
  str.replace("ö", "o"); str.replace("Ö", "O");
  str.replace("ş", "s"); str.replace("Ş", "S");
  str.replace("ü", "u"); str.replace("Ü", "U");
  if (str.length() > 0) str[0] = toupper(str[0]);
  return str;
}

