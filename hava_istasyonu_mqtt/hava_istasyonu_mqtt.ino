// Mini Hava Durumu Istasyonu - Wi-Fi + MQTT (web sayfasi da calismaya devam eder)
// Gerekli ek kutuphane: "PubSubClient" (Nick O'Leary)

#include <WiFi.h>
#include <WebServer.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_BME280.h>

// ====== BUNLARI KENDINIZE GORE DOLDURUN ======
<<<<<<< HEAD
const char* WIFI_SSID = "Xiaomi 14T";
const char* WIFI_PASS = "marsupilami";
// =============================================

#include "driver/rtc_io.h"

// ----- Ayarlar -----
const char* MQTT_SERVER = "broker.hivemq.com";
const int   MQTT_PORT   = 1883;
const char* MQTT_TOPIC  = "baun/hava-ulku-7421/veri";   // Node-RED'deki topic ile AYNI olmali
const uint32_t SLEEP_SEC   = 30;     // uyku suresi (saniye)
const unsigned long SHOW_MS = 10000; // OLED'de gosterme suresi (uyanik kalma)
const unsigned long WIFI_TIMEOUT_MS = 15000;

#define WAKE_BTN GPIO_NUM_27   // buton: bir bacagi D27, diger bacagi GND
=======
const char* WIFI_SSID = "WIFI_ADINIZ";
const char* WIFI_PASS = "WIFI_SIFRENIZ";
// =============================================

const char* MQTT_SERVER = "broker.hivemq.com";
const int   MQTT_PORT   = 1883;
const char* MQTT_TOPIC  = "baun/hava-ulku-7421/veri";   // Node-RED'deki topic ile AYNI olmali
const unsigned long PUBLISH_MS = 5000;

>>>>>>> b87f366cd4040e9214e6c47d2e4893123f7db1fc
#define UV_PIN 34
#define RAIN_PIN 35
#define RAIN_DRY_MV 3000
#define RAIN_WET_MV 1000

<<<<<<< HEAD
RTC_DATA_ATTR int bootCount = 0;   // uykuda bile korunur

Adafruit_SSD1306 display(128, 64, &Wire, -1);
Adafruit_BME280 bme;
=======
Adafruit_SSD1306 display(128, 64, &Wire, -1);
Adafruit_BME280 bme;
WebServer server(80);
>>>>>>> b87f366cd4040e9214e6c47d2e4893123f7db1fc
WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);

bool oledOk = false, bmeOk = false;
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

<<<<<<< HEAD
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
  mqtt.disconnect();
  return ok;
}

void showOled(bool wifiOk, bool mqttOk) {
  if (!oledOk) return;
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.printf("Sicaklik: %.1f C\n", t);
  display.printf("Nem: %.0f %%\n", h);
  display.printf("Basinc: %.1f hPa\n", p);
  display.printf("UV: %.1f (%d mV)\n", uvIndex, uvMv);
  display.printf("Yagmur: %d %%\n", rainPct);
  display.printf("WiFi:%s MQTT:%s\n", wifiOk ? "ok" : "yok", mqttOk ? "ok" : "yok");
  display.printf("Uyanma #%d  Uyku:%us", bootCount, SLEEP_SEC);
  display.display();
}

void goToSleep() {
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
=======
const char PAGE[] PROGMEM = R"HTML(
<!DOCTYPE html><html lang="tr"><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Mini Hava Istasyonu</title>
<style>
body{font-family:sans-serif;background:#0f172a;color:#e2e8f0;margin:0;padding:16px}
h1{font-size:20px;text-align:center}
.g{display:grid;grid-template-columns:1fr 1fr;gap:12px;max-width:500px;margin:auto}
.c{background:#1e293b;border-radius:12px;padding:16px;text-align:center}
.v{font-size:30px;font-weight:bold;margin-top:6px}
.l{font-size:13px;color:#94a3b8}
</style></head><body>
<h1>Mini Hava Durumu Istasyonu</h1>
<div class="g">
<div class="c"><div class="l">Sicaklik</div><div class="v"><span id="s">-</span> &deg;C</div></div>
<div class="c"><div class="l">Nem</div><div class="v">% <span id="n">-</span></div></div>
<div class="c"><div class="l">Basinc</div><div class="v"><span id="b">-</span> hPa</div></div>
<div class="c"><div class="l">UV Indeksi</div><div class="v"><span id="u">-</span></div></div>
<div class="c" style="grid-column:span 2"><div class="l">Yagmur</div><div class="v">% <span id="y">-</span></div></div>
</div>
<script>
async function g(){try{const r=await fetch('/data');const d=await r.json();
s.textContent=d.sicaklik;n.textContent=d.nem;b.textContent=d.basinc;u.textContent=d.uv;y.textContent=d.yagmur;}catch(e){}}
g();setInterval(g,2000);
</script></body></html>
)HTML";

void mqttReconnect() {
  if (mqtt.connected() || WiFi.status() != WL_CONNECTED) return;
  String id = "esp32-hava-" + String((uint32_t)ESP.getEfuseMac(), HEX);
  Serial.print("MQTT baglaniyor... ");
  if (mqtt.connect(id.c_str())) Serial.println("tamam");
  else Serial.printf("hata rc=%d\n", mqtt.state());
>>>>>>> b87f366cd4040e9214e6c47d2e4893123f7db1fc
}

void setup() {
  Serial.begin(115200);
<<<<<<< HEAD
  delay(200);
  bootCount++;
  Serial.printf("\n--- Uyanma #%d ---\n", bootCount);
  esp_sleep_wakeup_cause_t why = esp_sleep_get_wakeup_cause();
  if (why == ESP_SLEEP_WAKEUP_EXT0) Serial.println("Sebep: BUTON");
  else if (why == ESP_SLEEP_WAKEUP_TIMER) Serial.println("Sebep: zamanlayici");
  else Serial.println("Sebep: ilk acilis / reset");

=======
>>>>>>> b87f366cd4040e9214e6c47d2e4893123f7db1fc
  Wire.begin(21, 22);
  analogSetAttenuation(ADC_11db);

  oledOk = display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  bmeOk = bme.begin(0x76) || bme.begin(0x77);
  Serial.printf("OLED: %s, BME280: %s\n", oledOk ? "tamam" : "YOK", bmeOk ? "tamam" : "YOK");
<<<<<<< HEAD
  delay(150);                       // BME280 ilk olcum icin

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

  showOled(wifiOk, mqttOk);
  delay(SHOW_MS);
  goToSleep();
}

void loop() {
  // Deep sleep kullanildigi icin buraya hic gelinmez
=======

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("Wi-Fi baglaniyor");
  int tries = 0;
  while (WiFi.status() != WL_CONNECTED && tries < 40) {
    delay(500);
    Serial.print(".");
    tries++;
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("\nBaglandi. Adres: http://");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\nWi-Fi baglanamadi!");
  }

  server.on("/", []() { server.send_P(200, "text/html", PAGE); });
  server.on("/data", []() {
    readSensors();
    server.send(200, "application/json", jsonData());
  });
  server.begin();

  mqtt.setServer(MQTT_SERVER, MQTT_PORT);
}

unsigned long lastPub = 0, lastTry = 0;

void loop() {
  server.handleClient();

  if (!mqtt.connected() && millis() - lastTry > 5000) {
    lastTry = millis();
    mqttReconnect();
  }
  mqtt.loop();

  if (millis() - lastPub > PUBLISH_MS) {
    lastPub = millis();
    readSensors();
    String data = jsonData();
    Serial.println(data);
    if (mqtt.connected()) {
      bool ok = mqtt.publish(MQTT_TOPIC, data.c_str());
      Serial.println(ok ? "MQTT: gonderildi" : "MQTT: gonderilemedi");
    }
    if (oledOk) {
      display.clearDisplay();
      display.setTextSize(1);
      display.setTextColor(SSD1306_WHITE);
      display.setCursor(0, 0);
      display.printf("Sicaklik: %.1f C\n", t);
      display.printf("Nem: %.0f %%\n", h);
      display.printf("Basinc: %.1f hPa\n", p);
      display.printf("UV: %.1f (%d mV)\n", uvIndex, uvMv);
      display.printf("Yagmur: %d %%\n", rainPct);
      if (WiFi.status() == WL_CONNECTED) display.println(WiFi.localIP());
      else display.println("Wi-Fi yok");
      display.printf("MQTT: %s", mqtt.connected() ? "bagli" : "yok");
      display.display();
    }
  }
>>>>>>> b87f366cd4040e9214e6c47d2e4893123f7db1fc
}
