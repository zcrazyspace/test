const byte LED_PIN = 9;        // UNO 上带 ~ 的 PWM 引脚
const int  STEP_MS = 10;       // 每级停留时间，越大呼吸越慢

void setup() {
  pinMode(LED_PIN, OUTPUT);
}

void loop() {
  // 吸气：0 → 255 渐亮
  for (int b = 0; b <= 255; b++) {
    analogWrite(LED_PIN, b);
    delay(STEP_MS);
  }
  // 呼气：255 → 0 渐灭
  for (int b = 255; b >= 0; b--) {
    analogWrite(LED_PIN, b);
    delay(STEP_MS);
  }
}
