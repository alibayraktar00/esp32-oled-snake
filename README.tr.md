# ESP32 OLED Yılan 🐍

[English](README.md) | **Türkçe**

Klasik yılan oyunu bir **ESP32**, **2.42" OLED ekran** ve **analog joystick** üzerinde çalışıyor. Bilgisayar ya da uygulama gerekmez: USB'den güç verip oynarsın.

![Bitmiş devre](docs/photos/setup-side.jpg)

## Özellikler
- Skor çubuklu 128x64 oyun alanı (32 x 14 hücre)
- Joystickle akıcı kontrol; ölü bölge sayesinde yılan kendi kendine titremez
- Her yemde oyun biraz hızlanır
- Joystick butonuyla duraklatma ve devam etme
- Rekor ESP32'nin flash hafızasına kaydedilir, elektrik kesilince silinmez
- İsteğe bağlı "turbo" butonu: basılı tutunca iki kat hız
- Türkçe ya da İngilizce ekran yazıları (tek ayar)
- Ekranın **SPI** (7 pin) ve **I2C** (4 pin) sürümleriyle çalışır

## Malzeme listesi

| Parça | Adet | Not |
|-------|------|-----|
| ESP32 geliştirme kartı | 1 | Herhangi bir klasik ESP32 DevKit (ESP32-WROOM-32 / 32D, 30 ya da 38 pin) |
| 2.42" OLED ekran, 128x64, SSD1309 | 1 | Genelde "2.42 inç OLED SPI/I2C" diye satılır. Bu projede **7 pinli SPI** sürümü kullanıldı (pinler: GND VCC SCK SDA RES DC CS). Rengi fark etmez. |
| Analog joystick modülü (KY-023 ya da benzeri) | 1 | 5 pin: GND, +5V, VRx, VRy, SW |
| Breadboard, tam boy (830 delik) | 1 | ESP32 ve ekran için |
| Breadboard, yarım boy (400 delik) | 1 | Joystick için; kumanda gibi sabit durur |
| Jumper kablo | ~15 | Breadboard için erkek-erkek. Ekranın pinlerine doğrudan takacaksan dişi-erkek. |
| USB kablo | 1 | **Veri** kablosu olmalı, sadece şarj eden kablolar çalışmaz. Kartına göre Micro-USB ya da USB-C. |
| Push buton (isteğe bağlı) | 1 | GPIO26'ya bağlanan turbo butonu |

## Bağlantılar

![Bağlantı şeması](docs/wiring-diagram.svg)

> ⚠️ **Her şeyi ESP32'nin 3.3V pininden besle, 5V kullanma.**
> Joystickin üzerinde "+5V" yazar, ama VRx/VRy'den verdiği voltaj beslemesine eşittir. 5V verirsen ESP32'nin analog pinlerine 5V'a kadar sinyal gider. Bu pinler en fazla 3.3V kaldırır: okumalar bozulur, çip zarar görebilir.

### Joystick → ESP32

| Joystick | ESP32 |
|----------|-------|
| GND | GND |
| +5V | **3.3V** |
| VRx | GPIO34 |
| VRy | GPIO35 |
| SW | GPIO25 |

### OLED (SPI, 7 pin) → ESP32

| OLED | ESP32 | Görevi |
|------|-------|--------|
| GND | GND | Toprak |
| VCC | 3.3V | Besleme |
| SCK (bazı kartlarda SCL ya da D0 yazar) | GPIO18 | SPI saat sinyali |
| SDA (bazı kartlarda D1 yazar) | GPIO23 | SPI veri (MOSI) |
| RES | GPIO17 | Reset. Bağlı olmazsa ekran açılmayabilir. |
| DC | GPIO16 | Komut/veri seçimi |
| CS | GPIO5 | Çip seçimi |

SPI kartlarda pin adları çoğu zaman yine SCL/SDA diye yazılır. Bu modülde bunlar I2C değil, SPI'nin saat ve veri hatlarıdır.

### OLED (I2C, 4 pin) → ESP32
Ekranında 4 pin varsa ya da I2C'ye ayarlıysa kodda `#define USE_I2C 1` yap ve şöyle bağla:

| OLED | ESP32 |
|------|-------|
| GND | GND |
| VCC | 3.3V |
| SCL | GPIO22 |
| SDA | GPIO21 |
| RES (varsa) | GPIO17 |

### İsteğe bağlı turbo butonu
Bir bacağını **GPIO26**'ya, diğerini **GND**'ye bağla. Kod ESP32'nin dahili pull-up direncini açtığı için ayrıca direnç gerekmez. Buton olmadan da oyun sorunsuz çalışır.

### Breadboard düzeni
**İki breadboard** kullandım: biri tam, biri yarım boy.

![Üstten görünüm](docs/photos/setup-top.jpg)

1. **Tam breadboard:** ESP32 buna takılı. Kablolar pinlerinin yanındaki deliklere girer. Ekran hemen yanında durur, 7 pini ESP32'ye bağlanır.
2. **Yarım breadboard:** joystick pin başlığıyla buna takılı ve ana breadboard'un yanında duruyor. Böylece oynarken yerinden oynamaz, kabloları da pinlerinin hemen yanına takılır.
3. ESP32'nin **3.3V** ve **GND** pinlerini breadboard'un **+** ve **−** güç şeritlerine bağla. Joystick ve ekranın beslemesini her seferinde ESP32'ye gitmek yerine bu şeritlerden al.
4. Kalan sinyal kablolarını tablolardaki GPIO pinlerine doğrudan bağla.

İpucu: ESP32 DevKit geniş bir kart. Tek breadboard'da çoğu zaman sadece bir tarafında boş delik kalır. Böyle olursa o tarafı breadboard üzerinden bağla, diğer taraftaki pinlere dişi uçlu kablolarla bağlan ya da iki breadboard'u yan yana koy.

## Yazılım kurulumu

### 1. Arduino IDE
[Arduino IDE 2](https://www.arduino.cc/en/software)'yi kur.

### 2. ESP32 kart desteği
1. **Dosya → Tercihler → Ek kart yöneticisi URL'leri** alanına şunu ekle:
   ```
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```
2. **Araçlar → Kart → Kart Yöneticisi**'nde **esp32** ara ve **esp32 by Espressif Systems**'i kur (3.x sürümü).

### 3. U8g2 kütüphanesi
**Araçlar → Kütüphaneleri Yönet**'te **U8g2** ara ve **U8g2 by oliver**'ı kur.

### 4. Yükleme
1. `esp32_oled_snake/esp32_oled_snake.ino` dosyasını aç.
2. **Araçlar → Kart → esp32 → ESP32 Dev Module**
3. **Araçlar → Port** → ESP32'nin COM portunu seç.
4. **Yükle**'ye bas.

COM port görünmüyorsa kartındaki USB çipinin sürücüsünü kur: [CP210x](https://www.silabs.com/developers/usb-to-uart-bridge-vcp-drivers) ya da [CH340](https://www.wch-ic.com/downloads/CH341SER_EXE.html). Çipin adı USB girişinin yanındaki küçük çipin üzerinde yazar.

#### arduino-cli ile
```bash
arduino-cli core install esp32:esp32
arduino-cli lib install U8g2
arduino-cli compile --fqbn esp32:esp32:esp32 --upload -p COM5 esp32_oled_snake
```
`COM5` yerine kendi portunu yaz (Linux'ta `/dev/ttyUSB0`).

## Nasıl oynanır

| Kontrol | Görevi |
|---------|--------|
| Joystick | Yılanı yönlendir |
| Joystick butonu (aşağı bastır) | Başlat / duraklat / devam / tekrar oyna |
| Turbo butonu (basılı tut) | İki kat hız |

Yemleri yiyerek uza. Duvara ya da kendi gövdene çarparsan oyun biter. Bütün ekranı doldurursan kazanırsın.

## Ayarlar
Hepsi `esp32_oled_snake.ino` dosyasının başında:

| Ayar | Varsayılan | Anlamı |
|------|-----------|--------|
| `LANG_TR` | `1` | `1` = Türkçe yazılar, `0` = İngilizce |
| `USE_I2C` | `0` | `0` = SPI ekran, `1` = I2C ekran |
| `WRAP_WALLS` | `0` | `1` = duvar yok, yılan karşı taraftan çıkar |
| `INVERT_X` | `0` | Sağ-sol ters ise `1` yap |
| `INVERT_Y` | `0` | Yukarı-aşağı ters ise `1` yap |

Başlangıç hızı (`stepMs = 160`) `startGame()` içinde, her yemdeki hızlanma (`stepMs -= 4`) `moveSnake()` içinde.

## Neden bu seçimler?

**Neden U8g2?**
2.42" modüllerin çoğunda küçük 0.96" ekranlardaki SSD1306 değil, **SSD1309** sürücüsü var. Popüler Adafruit SSD1306 kütüphanesi bazen bunlarla çalışsa da çoğu zaman kaymış ya da bozuk görüntü verir. U8g2 SSD1309'u doğrudan destekler, hem SPI hem I2C ile çalışır ve içinde çok sayıda hazır font vardır. Tam ekran tampon modu (`_F_`) da sunar: her kare önce bellekte çizilip tek seferde gönderilir, böylece görüntü titremez.

**Neden I2C değil SPI?**
SPI kat kat daha hızlı. 128x64'lük bir kare donanım SPI'yle yaklaşık 1 milisaniyede gider, 400 kHz I2C ile 20 milisaniyeyi geçer. Oyun her döngüde bütün ekranı yeniden çizdiği için SPI akıcılığı korur. I2C de çalışır ve daha az kablo ister.

**Ekran için neden GPIO18 ve GPIO23?**
Bunlar ESP32'nin donanım SPI (VSPI) saat ve MOSI pinleri. Bu pinleri kullanınca işi yazılım yerine SPI donanımı yapar ve daha hızlı olur.

**Joystick için neden GPIO34 ve GPIO35?**
Bunlar **ADC1** üzerinde. ESP32'nin diğer ADC'si (ADC2) Wi-Fi açıkken kullanılamaz; ADC1 pinleri projeyi ileride Wi-Fi özelliklerine hazır tutar. GPIO34/35 sadece giriş pinidir; joystick için bu yeterli, diğer pinler de boşta kalır.

**Butonlar için neden GPIO25 ve GPIO26?**
Dahili pull-up direnci olan, açılışta özel bir görevi olmayan normal pinler. Bazı pinler (0, 2, 12, 15) ESP32'nin nasıl açılacağını etkiler, butonlarda bunlardan kaçınmak daha güvenli.

**Rekor için neden Preferences?**
`Preferences`, ESP32'de flash'a (NVS) küçük değerler kaydetmenin hazır yolu. Hafıza aşınmasını kendisi dengelediği için her oyundan sonra rekor yazmak güvenli.

## Sorun giderme

| Sorun | Çözüm |
|-------|-------|
| Ekran hiç açılmıyor | **RES** ve **CS** kablolarını kontrol et. VCC 3.3V'a gitmeli, GND ortak olmalı. Ekranın 4 pinliyse `USE_I2C 1` yap. |
| Görüntü kaymış, kenarlarda çöp var ya da karlı | Koddaki ekran satırında `NONAME0`'ı `NONAME2` yap. |
| Yılan ters yöne gidiyor | `INVERT_X` ya da `INVERT_Y`'yi `1` yap. |
| Yukarı-aşağı ile sağ-sol yer değiştirmiş | VRx ve VRy kablolarını yer değiştir (GPIO34 ↔ GPIO35). |
| Yılan kendi kendine dönüyor | Joystick ortada 2048'e yakın durmuyor. `readJoystick()` içindeki `DEADZONE`'u artır, örneğin 1300 yap. |
| Buton çalışmıyor | SW, GPIO25'e gitmeli; butonun diğer ucu joystickin GND'sidir. |
| COM port yok / yükleme başarısız | Veri kablosu kullan, CP210x ya da CH340 sürücüsünü kur. Yükleme "Connecting..." aşamasında takılırsa yazmaya başlayana kadar ESP32'deki **BOOT** butonuna basılı tut. |
| "U8g2lib.h: No such file" | U8g2 kütüphanesini kur (Yazılım kurulumu bölümüne bak). |

## Proje yapısı
```
esp32-oled-snake/
├── esp32_oled_snake/
│   └── esp32_oled_snake.ino   # oyun
├── docs/
│   ├── wiring-diagram.svg     # bağlantı şeması
│   └── photos/                # devrenin fotoğrafları
├── README.md                  # İngilizce
└── README.tr.md               # bu dosya (Türkçe)
```

## Kod nasıl çalışıyor
- **Durum makinesi:** oyun her an dört durumdan birindedir: `MENU`, `PLAYING`, `PAUSED`, `GAME_OVER`. Her döngüde o duruma ait girişler okunur, sonra ekranı çizilir.
- **`delay()` kullanmadan zamanlama:** yılan, `millis()` yeterli süre geçtiğini söylediğinde hareket eder. Böylece joystick ve butonlar sürekli okunur, gecikme hissedilmez.
- **Yılanın gövdesi:** iki dizi her parçanın x ve y konumunu tutar. Her adımda gövde bir kayar ve baş yeni hücresine konur. Yılan yem yediğinde uzunluk bir artar, kuyruk yerinde kalır.
- **Geri dönüş yok:** mevcut yönün tam tersi bir joystick hareketi yok sayılır, böylece yanlışlıkla kendi boynuna çarpmazsın.

## Sonraki adımlar için fikirler
- Yem ve oyun sonu sesleri için buzzer
- Aynı donanımda başka oyunlar: Pong, Tetris benzeri, Flappy, uzay atıcı
- Oyun ya da zorluk seçilen bir başlangıç menüsü
- Şarj modüllü LiPo pil ve 3D baskı kutuyla taşınabilir hale getirme

## Lisans

[MIT](LICENSE): ticari projeler dahil serbestçe kullanılabilir, değiştirilebilir ve paylaşılabilir. Telif hakkı bildirimi korunmalıdır.
