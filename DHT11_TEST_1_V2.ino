// Example testing sketch for various DHT humidity/temperature sensors
// Written by ladyada, public domain

// REQUIRES the following Arduino libraries:
// - DHT Sensor Library: https://github.com/adafruit/DHT-sensor-library
// - Adafruit Unified Sensor Lib: https://github.com/adafruit/Adafruit_Sensor

#include "DHT.h"
#define GROUP "csyzxy"
#define DHTPIN 2     // Digital pin connected to the DHT sensor
// Feather HUZZAH ESP8266 note: use pins 3, 4, 5, 12, 13 or 14 --
// Pin 15 can work but DHT must be disconnected during program upload.

// Uncomment whatever type you're using!
#define DHTTYPE DHT11   // DHT 11
//#define DHTTYPE DHT22   // DHT 22  (AM2302), AM2321
//#define DHTTYPE DHT21   // DHT 21 (AM2301)

// Connect pin 1 (on the left) of the sensor to +5V
// NOTE: If using a board with 3.3V logic like an Arduino Due connect pin 1
// to 3.3V instead of 5V!
// Connect pin 2 of the sensor to whatever your DHTPIN is
// Connect pin 4 (on the right) of the sensor to GROUND
// Connect a 10K resistor from pin 2 (data) to pin 1 (power) of the sensor

// Initialize DHT sensor.
// Note that older versions of this library took an optional third parameter to
// tweak the timings for faster processors.  This parameter is no longer needed
// as the current DHT reading algorithm adjusts itself to work on faster procs.
DHT dht(DHTPIN, DHTTYPE);

// 温度映射区间：把 10℃~40℃ 映射为闪烁间隔 1000ms~100ms
const float T_MIN = 20.0;   // 温度下限（对应最慢闪烁）
const float T_MAX = 40.0;   // 温度上限（对应最快闪烁）
const int INTERVAL_SLOW = 2000;  // 低温时：亮灭各 1000ms（慢）
const int INTERVAL_FAST = 150;   // 高温时：亮灭各 100ms（快）

float lastTemp = 0;         // 最近一次成功读到的温度
int ledState = LOW;         // 当前 LED 状态
unsigned long lastToggle = 0;   // 上次翻转 LED 的时间
unsigned long lastRead = 0;     // 上次读取传感器的时间

void setup() {
  Serial.begin(9600);
  Serial.println(F("DHTxx test!"));
  pinMode(LED_BUILTIN, OUTPUT);
  dht.begin();
}

void loop() {
  // 每 2 秒读取一次传感器（用 millis 实现，不阻塞 LED 闪烁）
  if (millis() - lastRead >= 2000) {
    lastRead = millis();

  // Reading temperature or humidity takes about 250 milliseconds!
  // Sensor readings may also be up to 2 seconds 'old' (its a very slow sensor)
  float h = dht.readHumidity();
  // Read temperature as Celsius (the default)
  float t = dht.readTemperature();
  // Read temperature as Fahrenheit (isFahrenheit = true)
  float f = dht.readTemperature(true);

  // Check if any reads failed and exit early (to try again).
  if (isnan(h) || isnan(t) || isnan(f)) {
    Serial.println(F("Failed to read from DHT sensor!"));
  }else{
    lastTemp = t;   // 记录温度，用于决定闪烁快慢

      float hif = dht.computeHeatIndex(f, h);
      float hic = dht.computeHeatIndex(t, h, false);

      // ===== 先输出组号，再输出传感器数据 =====
      Serial.print(F("Group: "));
      Serial.print(GROUP);
      Serial.print(F("  |  "));

      Serial.print(F("Humidity: "));
      Serial.print(h);
      Serial.print(F("%  Temperature: "));
      Serial.print(t);
      Serial.print(F("°C "));
      Serial.print(f);
      Serial.print(F("°F  Heat index: "));
      Serial.print(hic);
      Serial.print(F("°C "));
      Serial.print(hif);
      Serial.println(F("°F"));
    }
  }
  // ===== LED 闪烁：温度越高，间隔越短，闪得越快 =====
  // 把温度限制在 [T_MIN, T_MAX] 内，再反比映射到闪烁间隔
  float tConstrained = constrain(lastTemp, T_MIN, T_MAX);
  // 温度越高 → interval 越小 → 闪得越快
  int interval = map((int)(tConstrained * 10),
                     (int)(T_MIN * 10), (int)(T_MAX * 10),
                     INTERVAL_SLOW, INTERVAL_FAST);

  if (millis() - lastToggle >= interval) {
    lastToggle = millis();
    ledState = (ledState == LOW) ? HIGH : LOW;
    digitalWrite(LED_BUILTIN, ledState);
  }
}
