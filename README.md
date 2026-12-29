# Mini Hava Durumu İstasyonu

Balıkesir Üniversitesi (BAUN) **Gömülü Sistemler** dersi final projesi.

ESP32, bir BME280 (sıcaklık, nem, basınç), bir GUVA-S12SD UV sensörü ve bir yağmur sensörü ile havayı ölçer. Verileri 0.96" OLED ekranda gösterir, Wi-Fi üzerinden **MQTT** ile gönderir ve **Node-RED** panelinde canlı olarak gösterir. Ölçümler arasında **deep sleep** (derin uyku) kullanır. Bir butona basılarak uykudan hemen uyandırılabilir.

```
 Sensörler ──► ESP32 ──► OLED ekran
 (BME280, UV,   │
  yağmur)       └──► Wi-Fi ──► MQTT broker ──► Node-RED paneli
```

## Demo videosu

[![Demo videosu](https://img.youtube.com/vi/5YO3zKb7BrU/hqdefault.jpg)](https://youtu.be/5YO3zKb7BrU)

İzlemek için görsele ya da [bu bağlantıya](https://youtu.be/5YO3zKb7BrU) tıklayın.

## İçindekiler

- [Demo videosu](#demo-videosu)
- [Donanım](#donanım)
- [Bağlantılar (kablolama)](#bağlantılar-kablolama)
- [Klasör yapısı](#klasör-yapısı)
- [Yazılım kurulumu](#yazılım-kurulumu)
- [MQTT veri biçimi](#mqtt-veri-biçimi)
- [Node-RED paneli](#node-red-paneli)
- [Deep sleep ve buton](#deep-sleep-ve-buton)
- [Kalibrasyon](#kalibrasyon)
- [Sorun giderme](#sorun-giderme)
- [Güvenlik notu](#güvenlik-notu)

## Donanım

| Parça | Görev | Çalışma gerilimi |
|---|---|---|
| ESP32 DevKit (30 pin, CP2102, micro-USB) | Ana denetleyici, Wi-Fi | USB 5 V ile beslenir |
| BME280 (GY-BME280 kartı) | Sıcaklık, nem, basınç | 3,3 V |
| GUVA-S12SD UV sensörü | UV şiddeti (analog) | 3,3 V |
| LM393 yağmur sensörü modülü + plaka | Yağmur / ıslaklık (analog) | 3,3 V |
| 0,96" SSD1306 OLED (I2C) | Anlık değerleri gösterir | 3,3 V |
| Push buton (isteğe bağlı) | Uykudan hemen uyandırır | – |
| Büyük breadboard, jumper kablolar | Bağlantılar | – |

**Güç:** Kart micro-USB ile 5 V'tan beslenir (adaptör, şarj aleti ya da bilgisayar). Tüm sensörler ve OLED kartın **3V3** pininden beslenir. **VIN (5 V) pinine hiçbir sensör bağlanmaz**, BME280 en fazla 3,6 V'a dayanır. Ek bir voltaj yükseltici (XL6009) kullanılmaz.

## Bağlantılar (kablolama)

Kartın `3V3` pinini breadboard'un **+** hattına, `GND` pinini **−** hattına bağlayın. Aşağıdaki tablodaki "3V3" ve "GND" bu hatlardır.

| Parça | Modül pini | ESP32 pini |
|---|---|---|
| **BME280** | VCC | 3V3 |
| | GND | GND |
| | SDA | **D21** (I2C SDA) |
| | SCL | **D22** (I2C SCL) |
| | CSB | 3V3 (I2C modu) |
| | SDO | GND (adres 0x76) |
| **OLED SSD1306** | VCC | 3V3 |
| | GND | GND |
| | SDA | **D21** (BME280 ile aynı hat) |
| | SCL | **D22** (BME280 ile aynı hat) |
| **GUVA-S12SD (UV)** | VCC | 3V3 |
| | GND | GND |
| | SIG | **D34** (yalnızca giriş, ADC1) |
| **Yağmur modülü (LM393)** | VCC | 3V3 |
| | GND | GND |
| | AO (analog çıkış) | **D35** (yalnızca giriş, ADC1) |
| | DO (dijital çıkış) | boş bırakılır |
| **Buton** (isteğe bağlı) | bir bacak | **D27** |
| | çapraz bacak | GND |

Notlar:

- **BME280 ve OLED aynı I2C hattını paylaşır** (SDA = D21, SCL = D22). Adresleri farklı olduğu için çakışmaz: OLED `0x3C`, BME280 `0x76`.
- **Pin sırası modülden modüle değişir.** BME280 kartında sıra `SDO, CSB, SDA, SCL, GND, VCC`, OLED kartında `VCC, GND, SCL, SDA`, UV sensöründe `SIG, GND, VCC`, yağmur modülünde `AO, DO, GND, VCC` şeklindedir. SDA ve SCL sırası iki kartta tersidir, takarken pin yazılarına bakın.
- Analog sensörler **D34 ve D35** pinlerine bağlıdır, çünkü Wi-Fi açıkken yalnızca ADC1 pinleri güvenle okunabilir. D34 ve D35 yalnızca giriş pinleridir.
- **Yağmur plakası** modüle iki telli bir kablo ile bağlanır. Modülün 2 pinli girişine takılır.
- **Buton 4 bacaklıdır.** Aynı taraftaki iki bacak içeriden bağlıdır, bu yüzden **çapraz** iki bacak kullanın. Buton breadboard'un orta oluğunu geçecek şekilde yerleştirilir. Kablo uçları breadboard'a girebilmesi için erkek (pinli) uçlu olmalıdır.
- Kullanılmaması gereken pinler: GPIO 6-11 (kartın flash belleği), 0, 2, 12, 15 (açılışta durumu etkiler).
- Kablolama yapılırken **USB çıkarılı** olmalıdır. Bir sensörün VCC'si yanlışlıkla VIN'e değerse sensör zarar görebilir.

## Klasör yapısı

```
mini_hava_durumu_istasyonu/
├── README.md
├── donanim_test/
│   └── donanim_test.ino             # Wi-Fi'siz donanım testi (I2C taraması, sensörler, OLED)
├── hava_istasyonu_web/
│   └── hava_istasyonu_web.ino       # ESP32'nin kendi web sayfası (Wi-Fi), uyku yok
├── hava_istasyonu_mqtt/
│   └── hava_istasyonu_mqtt.ino      # Wi-Fi + MQTT, uyku yok
├── hava_istasyonu_deepsleep/
│   └── hava_istasyonu_deepsleep.ino # Nihai sürüm: MQTT + deep sleep + buton
└── node_red/
    └── node_red_akis.json           # Node-RED dashboard akışı
```

Geliştirme sırası: önce `donanim_test` ile kablolama doğrulandı, sonra web sayfası, ardından MQTT ve en son deep sleep eklendi. **Nihai sürüm `hava_istasyonu_deepsleep`'tir.**

## Yazılım kurulumu

1. **Arduino IDE** (2.x) kurun.
2. *Boards Manager*'dan **esp32 (Espressif Systems)** paketini kurun. Kart olarak **ESP32 Dev Module** seçin.
3. *Library Manager*'dan şu kütüphaneleri kurun:
   - `Adafruit BME280 Library` (bağımlılıkları ile: Adafruit BusIO, Adafruit Unified Sensor)
   - `Adafruit SSD1306` (bağımlılığı ile: Adafruit GFX Library)
   - `PubSubClient` (Nick O'Leary)
4. Kartın USB sürücüsü yoksa Windows'ta **Silicon Labs CP210x VCP** sürücüsünü kurun. 64 bit Windows için `CP210xVCPInstaller_x64.exe` kullanılır. Kurulumdan sonra kart bir COM portu olarak görünür.
5. `hava_istasyonu_deepsleep.ino` dosyasını açın ve en üstteki iki satırı **kendi** Wi-Fi bilgilerinizle değiştirin:
   ```cpp
   const char* WIFI_SSID = "WIFI_ADINIZ";
   const char* WIFI_PASS = "WIFI_SIFRENIZ";
   ```
   ESP32 **yalnızca 2,4 GHz** Wi-Fi ağlarına bağlanır. Telefon hotspot'u kullanılıyorsa bandı 2,4 GHz yapın (iPhone'da "Uyumluluğu Maksimize Et").
6. Doğru COM portunu seçip **Upload** yapın. Seri çıktı için Serial Monitor'ü **115200 baud**'da açın.

Kodun başındaki ayarlar:

| Ayar | Varsayılan | Anlamı |
|---|---|---|
| `SLEEP_SEC` | 20 | Uyku süresi (saniye) |
| `SHOW_MS` | 10000 | Uyanıkken OLED'in yanık kalma süresi (ms) |
| `LIVE_INTERVAL_MS` | 2000 | Canlı modda ölçüm aralığı (ms) |
| `LIVE_MAX_MS` | 300000 | Canlı mod en fazla bu kadar sürer (5 dk), sonra otomatik uykuya geçer |
| `MQTT_SERVER` | `broker.hivemq.com` | MQTT broker adresi |
| `MQTT_TOPIC` | `baun/hava-ulku-7421/veri` | Verinin gönderildiği konu (topic) |
| `WAKE_BTN` | `GPIO_NUM_27` | Uyandırma butonu pini |

## MQTT veri biçimi

ESP32 her uyanışta aşağıdaki biçimde tek bir JSON mesajı yayınlar (`retained` olarak, yani panel sonradan açılsa da son değer görünür):

```json
{"sicaklik":23.4,"nem":37,"basinc":996.6,"uv":1.4,"uv_mv":142,"yagmur":0,"yagmur_mv":3134}
```

| Alan | Birim | Açıklama |
|---|---|---|
| `sicaklik` | °C | BME280 sıcaklığı |
| `nem` | % | Bağıl nem |
| `basinc` | hPa | Hava basıncı |
| `uv` | – | UV indeksi (yaklaşık, mV / 100) |
| `uv_mv` | mV | UV sensörünün ham çıkışı |
| `yagmur` | % | Yağmur yüzdesi (kalibrasyona bağlı) |
| `yagmur_mv` | mV | Yağmur sensörünün ham çıkışı |

Herkese açık bir broker kullanıldığı için topic'i kendinize özel tutun. `MQTT_TOPIC` ile Node-RED'deki topic **aynı olmalıdır**.

## Node-RED paneli

1. [Node.js](https://nodejs.org) kurulu olmalıdır. Komut isteminde:
   ```
   npm install -g node-red
   node-red
   ```
   Bu pencereyi kapatmayın, kapanırsa Node-RED durur ve panel "Lost connection" hatası verir.
2. Tarayıcıda `http://localhost:1880` adresini açın.
3. Menü (☰) → **Manage palette** → **Install** sekmesinden `@flowfuse/node-red-dashboard` paketini kurun.
4. Menü → **Import** ile [`node_red/node_red_akis.json`](node_red/node_red_akis.json) dosyasını içe aktarın ve **Deploy**'a basın.
5. Paneli `http://localhost:1880/dashboard` adresinde açın.

Panel tek ekrana sığar (kaydırma gerekmez). Arka plan **hava durumuna göre değişen bir gökyüzü sahnesidir**:

- **Yağmur sensörü ıslaklık gösterirse:** koyu bulutlu gökyüzü, yağan yağmur çizgileri ve yere düşen damla halkaları.
- **Gündüz UV 3 ve üzerindeyse:** mavi gökyüzünde parlayan güneş, dönen ışınlar ve parlama halkaları (UV arttıkça güneş büyür).
- **Gece (19:00-06:00):** yıldızlı gökyüzü, ay ve ara sıra kayan yıldız.
- **Sakin ve bulutlu hava:** yumuşak mavi gökyüzü ve akan bulutlar.
- **Nem yüksekse (%60 üstü):** ekran buğulanır. Fareyi gezdirerek camı silebilirsiniz, sis birkaç saniyede geri gelir. Nem arttıkça sis yoğunlaşır.

Ekranda büyük sıcaklık değeri, hava durumu yazısı, en düşük/en yüksek sıcaklık, nem, basınç, UV ve yağmur kartları ve sıcaklık ile nem geçmiş grafiği (son 90 ölçüm, tarayıcıda saklanır) bulunur. Üstte "Canlı · son güncelleme saati" göstergesi vardır.

Not: Eski bir sürümden güncelliyorsanız önce eski Node-RED sekmelerini silin, sonra yeni dosyayı içe aktarın.

## Deep sleep ve buton

Her döngüde ESP32 şunları yapar:

1. Uyanır, sensörleri okur.
2. Wi-Fi'ye bağlanır, MQTT ile gönderir.
3. OLED'de değerleri 10 saniye gösterir.
4. Ekranı ve Wi-Fi'yi kapatıp **20 saniye** deep sleep'e geçer.

Uyanma nedeni Serial Monitor'de yazar (`Sebep: zamanlayici` ya da `Sebep: BUTON`), uyanma sayısı da OLED'de görünür. Sayaç uykuda `RTC_DATA_ATTR` ile korunur.

**Buton = canlı mod anahtarı.** Kart normalde hep deep sleep döngüsünde kalır. Buton yalnızca canlı modu açıp kapatır:

- **Uykudayken bas:** kart hemen uyanır (`ext0`, GPIO27, basınca LOW), ekranda "CANLI MOD" yazar ve uyanık kalıp her 2 saniyede bir ölçüp gönderir (MQTT bağlantısı açık kalır).
- **Ekran açıkken (10 sn) bas:** aynı şekilde canlı moda geçer.
- **Canlı moddayken tekrar bas:** ekranda "CANLI MOD KAPANIYOR" yazar, kart deep sleep döngüsüne döner.
- Butona basılmazsa canlı mod 5 dakika sonra kendiliğinden kapanır.

Buton bir kesme (interrupt) ile okunur, bu yüzden Wi-Fi bağlanırken bile basış kaçmaz.

Not: Kart USB/adaptör ile beslendiği ve sensörler uyku sırasında da 3V3'te açık kaldığı için bu düzende gerçek bir enerji tasarrufu olmaz. Deep sleep işlevsel olarak gösterilmiştir. Gerçek tasarruf pille çalışmada anlamlıdır.

## Kalibrasyon

- **Yağmur:** Kodun başındaki `RAIN_DRY_MV` (kuru plaka, varsayılan 3000) ve `RAIN_WET_MV` (ıslak plaka, varsayılan 1000) değerleri ayarlanır. Plaka kuruyken ve üzerine su damlatılmışken Serial Monitor'deki `yagmur_mv` değerlerini okuyup bu iki sabiti güncelleyin.
- **UV:** GUVA-S12SD'nin çıkışı yaklaşık 100 mV/UV indeksi olarak yorumlanır. Telefon feneri ya da oda ışığı UV vermediği için sensör kapalı ortamda sıfıra yakın okur. Doğrulama için güneşe ya da UV lambasına tutun. Bu bir **yaklaşık** değerdir, kalibre bir UV ölçer yerine geçmez.

## Sorun giderme

| Belirti | Olası neden / çözüm |
|---|---|
| Kart bilgisayarda COM portu olarak görünmüyor | CP210x sürücüsü yok. 64 bit Windows için `_x64` yükleyicisini çalıştırın. Kablo yalnızca şarj kablosu olabilir, veri kablosu deneyin. |
| Serial Monitor'de bozuk karakter | Baud 115200 olmalı. |
| I2C taramasında 0x3C veya 0x76 yok | SDA/SCL ters takılmış olabilir (BME280 ve OLED'de sıra farklıdır), VCC/GND'yi kontrol edin. |
| `Wi-Fi: BAGLANAMADI` | Ağ 2,4 GHz olmalı. Ad ve şifreyi kontrol edin. Hotspot kullanıyorsanız açık olmalı. |
| `MQTT: gonderilemedi` | İnternet yok ya da broker'a ulaşılamıyor. Topic'in Node-RED'dekiyle aynı olduğunu kontrol edin. |
| Panel boş | Node-RED sağ taraftaki **debug** sekmesinde veri geliyor mu bakın. Topic ve Deploy'u kontrol edin. |
| Buton uyandırmıyor | Kablo **D27** sütununda olmalı (kart üzerindeki yazıya bakın). Kablo uçları erkek olmalı, bacaklar çapraz seçilmeli. Basışı 300 ms içinde tekrar saymaz (sıçrama koruması). |
| UV hep aynı | Kapalı ortamda normal. Güneşte ya da UV ışığında test edin. |

## Güvenlik notu

Koddaki Wi-Fi adı ve şifresi geliştirme sırasında kullanılan kendi test ağıma aittir. **Kendi ağınızın bilgilerini yazın.** Kendi projenizi herkese açık bir depoya koyacaksanız Wi-Fi bilgilerini yer tutucuyla (`WIFI_ADINIZ`, `WIFI_SIFRENIZ`) bırakın. Depoya bir kez yüklenen bilgi git geçmişinde kalır, bu durumda Wi-Fi şifresini değiştirmek gerekir.
