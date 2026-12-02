#include "TM1637.h"          // init / set / display / point 这套

// ---- 引脚 ----
const byte PIN_RED    = 4;
const byte PIN_YELLOW = 6;
const byte PIN_GREEN  = 5;
const byte CLK = 7;          // 由 D2 挪来，给中断让路
const byte DIO = 3;          // 保持
const byte PIN_EMG = 2;      // INT0，紧急触发导线

TM1637 tm1637(CLK, DIO);

// ---- 相位 ----
enum Phase { PH_RED, PH_GREEN, PH_YELLOW };
const unsigned long DURATION[] = {10000, 8000, 3000};   // ms

// ---- 中断只干一件事：置标志 ----
volatile bool emgChanged = false;
void isrEmg() { emgChanged = true; }   // 严禁 Serial / tm1637 / delay / 复杂判断

bool emergency = false;
unsigned long lastBeat = 0;

Phase phase = PH_RED;
unsigned long phaseStart = 0;
unsigned long lastDisplay = 0;

const byte SEG_MINUS = 0x40;   // g 段 = "-"，0xff = 熄灭

void allOff() {
  digitalWrite(PIN_RED,    LOW);
  digitalWrite(PIN_YELLOW, LOW);
  digitalWrite(PIN_GREEN,  LOW);
}

void showCountdown(unsigned long remainMs) {
  int sec = (remainMs + 999) / 1000;
  if (sec > 99) sec = 99;
  tm1637.display(0, sec / 10);
  tm1637.display(1, sec % 10);
  tm1637.display(2, 0xff);
  tm1637.display(3, 0xff);
}

void showEmergency() {
  for (byte i = 0; i < 4; i++) tm1637.display(i, SEG_MINUS);   // ----
  tm1637.point(POINT_OFF);
}

// 以下两个函数在 loop / setup 里调用，不在 ISR 里，可以放心调库和串口
void enterEmergency() {
  emergency = true;
  allOff();
  digitalWrite(PIN_RED, HIGH);          // 紧急：红灯常亮，禁止通行
  showEmergency();
  Serial.println(F(">>> EMERGENCY ON   | RED HOLD, YEL/GREEN OFF, disp ----"));
  lastBeat = millis();
}

void leaveEmergency() {
  emergency = false;
  allOff();
  phase = PH_RED;                       // 恢复后从红灯重新放行
  phaseStart = millis();
  lastDisplay = 0;                      // 立刻刷新倒计时
  tm1637.point(POINT_OFF);
  Serial.println(F("<<< EMERGENCY OFF  | resume from RED 10s"));
}

void setup() {
  Serial.begin(9600);
  delay(200);                           // 等串口稳定再打印

  pinMode(PIN_RED,    OUTPUT);
  pinMode(PIN_YELLOW, OUTPUT);
  pinMode(PIN_GREEN,  OUTPUT);
  allOff();

  tm1637.init();
  tm1637.set(2);
  tm1637.point(POINT_OFF);

  pinMode(PIN_EMG, INPUT_PULLUP);       // 悬空=HIGH, 接地=LOW
  attachInterrupt(digitalPinToInterrupt(PIN_EMG), isrEmg, CHANGE);

  phaseStart = millis();
  // 上电时导线已经插着，也要立刻进紧急
  if (digitalRead(PIN_EMG) == LOW) enterEmergency();
  else showCountdown(DURATION[phase]);

  Serial.println(F("READY | D2 wire -> GND = EMERGENCY, pull out = RESUME | send '?' for state"));
}

void loop() {
  unsigned long now = millis();

  // 1) 中断标志在这里落地 + 软件消抖（拔插会抖，CHANGE 会来好几次）
  if (emgChanged) {
    emgChanged = false;
    delay(30);
    bool on = (digitalRead(PIN_EMG) == LOW);   // 读稳定电平，不靠边沿计数
    if (on  && !emergency) enterEmergency();
    if (!on && emergency)  leaveEmergency();
  }

  // 2) 串口查询（发 '?' 或 's' 回当前状态）
  if (Serial.available()) {
    char c = Serial.read();
    if (c == '?' || c == 's') {
      Serial.print(F("STATE @ "));  Serial.print(now);  Serial.print(F("ms : "));
      if (emergency) Serial.println(F("EMERGENCY / RED HOLD / disp ----"));
      else {
        Serial.print(F("NORMAL / phase="));  Serial.print(phase);
        Serial.print(F(" / remain="));       Serial.println(DURATION[phase] - (now - phaseStart));
      }
    }
  }

  // 3) 紧急态：每秒串口心跳，不跑正常时序
  if (emergency) {
    if (now - lastBeat >= 1000) {
      lastBeat = now;
      Serial.print(F("EMERGENCY t="));  Serial.print(now);
      Serial.println(F("ms  RED=ON  YEL=OFF  GREEN=OFF  disp=----"));
    }
    return;
  }

  // 4) 正常时序（与上一版一致）
  unsigned long elapsed = now - phaseStart;
  if (elapsed >= DURATION[phase]) {
    allOff();
    phase = (Phase)((phase + 1) % 3);
    phaseStart = now;
    elapsed = 0;
    lastDisplay = 0;
  }
  unsigned long remain = DURATION[phase] - elapsed;

  switch (phase) {
    case PH_RED:    digitalWrite(PIN_RED, HIGH); break;
    case PH_GREEN:  digitalWrite(PIN_GREEN, HIGH); break;   // 绿相位全程不碰 8 脚
    case PH_YELLOW: digitalWrite(PIN_YELLOW, (elapsed / 500) % 2 ? LOW : HIGH); break;
    // 硬件排查阶段可改成：digitalWrite(PIN_YELLOW, HIGH);
  }

  if (now - lastDisplay >= 200) {
    lastDisplay = now;
    showCountdown(remain);
    tm1637.point(((now / 1000) % 2) ? POINT_ON : POINT_OFF);
  }
}