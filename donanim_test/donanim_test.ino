// Mini hava durumu istasyonu - donanim testi (Wi-Fi/MQTT yok)
// Kart: ESP32 Dev Module
// Baglanti: SDA=GPIO21, SCL=GPIO22, GUVA SIG=GPIO34, Yagmur AO=GPIO35

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_BME280.h>

#define SDA_PIN 21
#define SCL_PIN 22
#define UV_PIN 34
#define RAIN_PIN 35

// Yagmur sensoru kalibrasyonu (mV). Once kuru ve islak degerleri seri monitorden okuyup guncelleyin.
#define RAIN_DRY_MV 3000
#define RAIN_WET_MV 1000

Adafruit_SSD1306 display(128, 64, &Wire, -1);
Adafruit_BME280 bme;
bool oledOk = false;
bool bmeOk = false;

void scanI2C() {
  Serial.println("I2C taramasi:");
  int found = 0;
  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.printf("  bulundu: 0x%02X\n", addr);
      found++;
    }
  }
  if (found == 0) Serial.println("  hic cihaz yok! SDA/SCL ve guc kablolarini kontrol edin.");
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Wire.begin(SDA_PIN, SCL_PIN);

  analogSetAttenuation(ADC_11db);
  pinMode(UV_PIN, INPUT);
  pinMode(RAIN_PIN, INPUT);

  scanI2C();

  oledOk = display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  Serial.println(oledOk ? "OLED: tamam (0x3C)" : "OLED: BULUNAMADI");

  bmeOk = bme.begin(0x76);
  if (!bmeOk) bmeOk = bme.begin(0x77);
  Serial.println(bmeOk ? "BME280: tamam" : "BME280: BULUNAMADI");
}

void loop() {
  float t = NAN, h = NAN, p = NAN;
  if (bmeOk) {
    t = bme.readTemperature();
    h = bme.readHumidity();
    p = bme.readPressure() / 100.0F;
  }

  int uvMv = analogReadMilliVolts(UV_PIN);
  float uvIndex = uvMv / 100.0;

  int rainMv = analogReadMilliVolts(RAIN_PIN);
  int rainPct = constrain(map(rainMv, RAIN_DRY_MV, RAIN_WET_MV, 0, 100), 0, 100);

  Serial.printf("T=%.1f C  Nem=%.0f %%  Basinc=%.1f hPa  UV=%d mV (~%.1f)  Yagmur=%d mV (%d %%)\n",
                t, h, p, uvMv, uvIndex, rainMv, rainPct);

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
    display.display();
  }

  delay(2000);
}
