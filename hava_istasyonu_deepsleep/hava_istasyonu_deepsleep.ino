// Mini Hava Durumu Istasyonu - Deep Sleep surumu (Wi-Fi + MQTT)
// Dongu: uyan -> olc -> Wi-Fi/MQTT ile gonder -> OLED'de goster -> uyku. Buton: canli mod ac/kapat
#include <WiFi.h>
#include <WebServer.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_BME280.h>

// ====== BUNLARI KENDINIZE GORE DOLDURUN ======
const char* WIFI_SSID = "WIFI_ADINIZ";
const char* WIFI_PASS = "WIFI_SIFRENIZ";
// =============================================


#include "driver/rtc_io.h"

// ----- Ayarlar -----
const char* MQTT_SERVER = "broker.hivemq.com";
const int   MQTT_PORT   = 1883;
const char* MQTT_TOPIC  = "baun/hava-ulku-7421/veri";   // Node-RED'deki topic ile AYNI olmali
const uint32_t SLEEP_SEC   = 20;     // uyku suresi (saniye)
const unsigned long SHOW_MS = 10000; // normal uyanista ekranda gorunme suresi (butona basilirsa canli mod)
const unsigned long WIFI_TIMEOUT_MS = 15000;
const unsigned long LIVE_INTERVAL_MS = 2000;   // canli modda olcum araligi
const unsigned long LIVE_MAX_MS = 300000;      // canli mod en fazla 5 dk, sonra otomatik uyku

#define WAKE_BTN GPIO_NUM_27   // buton: bir bacagi D27, diger bacagi GND
#define BTN_PIN 27
#define UV_PIN 34
#define RAIN_PIN 35
#define RAIN_DRY_MV 3000
#define RAIN_WET_MV 1000

RTC_DATA_ATTR int bootCount = 0;   // uykuda bile korunur

Adafruit_SSD1306 display(128, 64, &Wire, -1);
Adafruit_BME280 bme;
WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);

bool oledOk = false, bmeOk = false;
bool keepMqtt = false;   // canli modda MQTT baglantisi acik kalir (hizli guncelleme)
float t = 0, h = 0, p = 0, uvIndex = 0;
int uvMv = 0, rainMv = 0, rainPct = 0;

void readSensors() {
  if (bmeOk) {
    t = bme.readTemperature();
    h = bme.readHumidity();
    p = bme.readPressure() / 100.0F;
  }
  uvMv = analogReadMilliVolts(UV_PIN);
  uvIndex = uvMv / 100.0;
  rainMv = analogReadMilliVolts(RAIN_PIN);
  rainPct = constrain(map(rainMv, RAIN_DRY_MV, RAIN_WET_MV, 0, 100), 0, 100);
}

String jsonData() {
  String s = "{";
  s += "\"sicaklik\":" + String(t, 1) + ",";
  s += "\"nem\":" + String(h, 0) + ",";
  s += "\"basinc\":" + String(p, 1) + ",";
  s += "\"uv\":" + String(uvIndex, 1) + ",";
  s += "\"uv_mv\":" + String(uvMv) + ",";
  s += "\"yagmur\":" + String(rainPct) + ",";
  s += "\"yagmur_mv\":" + String(rainMv);
  s += "}";
  return s;
}

bool connectWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < WIFI_TIMEOUT_MS) {
    delay(200);
  }
  return WiFi.status() == WL_CONNECTED;
}

bool sendMqtt(const String& data) {
  mqtt.setServer(MQTT_SERVER, MQTT_PORT);
  String id = "esp32-hava-" + String((uint32_t)ESP.getEfuseMac(), HEX);
  for (int i = 0; i < 3 && !mqtt.connected(); i++) {
    if (!mqtt.connect(id.c_str())) delay(500);
  }
  if (!mqtt.connected()) return false;
  // retained=true: panel acilinca son deger hemen gorunur
  bool ok = mqtt.publish(MQTT_TOPIC, data.c_str(), true);
  mqtt.loop();
  delay(200);          // paketin gitmesi icin kisa bekleme
  if (!keepMqtt) mqtt.disconnect();
  return ok;
}

// ----- Buton (kesme ile, aninda algilanir) -----
volatile bool btnFlag = false;
volatile unsigned long lastBtn = 0;
void IRAM_ATTR onBtn() {
  unsigned long n = millis();
  if (n - lastBtn > 300) { btnFlag = true; lastBtn = n; }
}

bool buttonDown() { return digitalRead(BTN_PIN) == LOW; }

void waitRelease() {                 // butondan el cekilene kadar bekle
  while (buttonDown()) delay(10);
  delay(60);
}

bool waitPress(unsigned long ms) {   // ms icinde butona basildi mi?
  unsigned long s = millis();
  while (millis() - s < ms) {
    if (btnFlag) { btnFlag = false; return true; }
    delay(5);
  }
  return false;
}

void showOled(bool wifiOk, bool mqttOk, bool live, int kalanSn) {
  if (!oledOk) return;
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  if (live) display.printf("** CANLI MOD ** %ds\n", kalanSn);
  else display.printf("Sicaklik: %.1f C\n", t);
  if (live) display.printf("Sicaklik: %.1f C\n", t);
  display.printf("Nem: %.0f %%\n", h);
  display.printf("Basinc: %.1f hPa\n", p);
  display.printf("UV: %.1f (%d mV)\n", uvIndex, uvMv);
  display.printf("Yagmur: %d %%\n", rainPct);
  display.printf("WiFi:%s MQTT:%s\n", wifiOk ? "ok" : "yok", mqttOk ? "ok" : "yok");
  if (live) display.printf("Cikis: butona bas");
  else display.printf("Uyanma #%d Uyku:%us", bootCount, SLEEP_SEC);
  display.display();
}

void oledMsg(const char* a, const char* b) {
  if (!oledOk) return;
  display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 20); display.print(a);
  display.setCursor(0, 36); display.print(b);
  display.display();
}

void goToSleep() {
  detachInterrupt(digitalPinToInterrupt(BTN_PIN));
  waitRelease();                      // buton basili kalmissa hemen uyanmasin
  Serial.printf("Uyku basliyor (%u sn)...\n", SLEEP_SEC);
  Serial.flush();
  if (oledOk) {
    display.clearDisplay();
    display.display();
    display.ssd1306_command(SSD1306_DISPLAYOFF);   // ekrani kapat
  }
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  esp_sleep_enable_timer_wakeup(SLEEP_SEC * 1000000ULL);
  // Buton ile aninda uyandirma (basinca pin LOW olur)
  rtc_gpio_init(WAKE_BTN);
  rtc_gpio_set_direction(WAKE_BTN, RTC_GPIO_MODE_INPUT_ONLY);
  rtc_gpio_pullup_en(WAKE_BTN);
  rtc_gpio_pulldown_dis(WAKE_BTN);
  esp_sleep_enable_ext0_wakeup(WAKE_BTN, 0);
  esp_deep_sleep_start();
}

// Canli mod: uyanik kal, her LIVE_INTERVAL_MS'de olc ve gonder. Butona basinca ya da sure dolunca cik.
void liveMode() {
  Serial.println("CANLI MOD basladi (cikis: butona bas)");
  keepMqtt = true;
  unsigned long start = millis();
  while (millis() - start < LIVE_MAX_MS) {
    readSensors();
    String data = jsonData();
    Serial.println(data);
    bool wifiOk = (WiFi.status() == WL_CONNECTED) ? true : connectWifi();
    bool mqttOk = wifiOk && sendMqtt(data);
    int kalan = (int)((LIVE_MAX_MS - (millis() - start)) / 1000);
    showOled(wifiOk, mqttOk, true, kalan);
    if (waitPress(LIVE_INTERVAL_MS)) {
      Serial.println("CANLI MOD: butonla cikildi");
      oledMsg("CANLI MOD KAPANIYOR", "Uykuya geciliyor...");
      delay(1500);
      return;
    }
  }
  Serial.println("CANLI MOD: sure doldu");
  oledMsg("CANLI MOD KAPANIYOR", "Sure doldu, uyku...");
  delay(1500);
}

void setup() {
  esp_sleep_wakeup_cause_t why = esp_sleep_get_wakeup_cause();
  rtc_gpio_deinit(WAKE_BTN);          // uykuda RTC'ye verilen pini normal GPIO'ya geri al
  pinMode(BTN_PIN, INPUT_PULLUP);
  lastBtn = millis();
  attachInterrupt(digitalPinToInterrupt(BTN_PIN), onBtn, FALLING);

  Wire.begin(21, 22);
  oledOk = display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  if (why == ESP_SLEEP_WAKEUP_EXT0) oledMsg("** CANLI MOD **", "aciliyor...");   // butona basinca hemen geri bildirim

  Serial.begin(115200);
  bootCount++;
  Serial.printf("\n--- Uyanma #%d ---\n", bootCount);
  if (why == ESP_SLEEP_WAKEUP_EXT0) Serial.println("Sebep: BUTON");
  else if (why == ESP_SLEEP_WAKEUP_TIMER) Serial.println("Sebep: zamanlayici");
  else Serial.println("Sebep: ilk acilis / reset");

  analogSetAttenuation(ADC_11db);
  bmeOk = bme.begin(0x76) || bme.begin(0x77);
  Serial.printf("OLED: %s, BME280: %s\n", oledOk ? "tamam" : "YOK", bmeOk ? "tamam" : "YOK");
  delay(150);                         // BME280 ilk olcum icin

  readSensors();
  String data = jsonData();
  Serial.println(data);

  bool wifiOk = connectWifi();
  Serial.println(wifiOk ? "Wi-Fi: baglandi" : "Wi-Fi: BAGLANAMADI");

  bool mqttOk = false;
  if (wifiOk) {
    mqttOk = sendMqtt(data);
    Serial.println(mqttOk ? "MQTT: gonderildi" : "MQTT: gonderilemedi");
  }

  showOled(wifiOk, mqttOk, false, 0);
  if (why == ESP_SLEEP_WAKEUP_EXT0) { waitRelease(); btnFlag = false; }  // uyandiran basisi say

  // Butonla uyandiysa direkt canli mod; degilse kisa sure icinde butona basilirsa canli mod, yoksa uyku
  bool canli = (why == ESP_SLEEP_WAKEUP_EXT0) ? true : waitPress(SHOW_MS);
  if (canli) liveMode();
  goToSleep();
}

void loop() {
  // Deep sleep kullanildigi icin buraya hic gelinmez
}
