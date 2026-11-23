// DS1307 & TM1637 7-segment with Arduino
#include "TM1637.h"
#include "RTClib.h"

#define GROUP 67          // 本组组号
// pins definitions for TM1637 and can be changed to other ports
#define CLK 10
#define DIO 9
TM1637 tm1637(CLK, DIO);
// Holds current clock time
RTC_DS1307 RTC;
DateTime theTime;
int8_t TimeDisp[] = {0xff, 0xff, 0xff, 0xff};

void setup() {
  Serial.begin(9600);
  if (!RTC.begin()) {
    Serial.println("Couldn't find RTC");
    while (1);
  }
  if (!RTC.isrunning()) {
    Serial.println("RTC is NOT running!");
    RTC.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }
  tm1637.init();
  tm1637.set(2);         // TYPICAL = 2, DARKEST = 0, BRIGHTEST = 7;
  // 开机测试：显示 A b C d
  tm1637.display(0, 10);
  tm1637.display(1, 11);
  tm1637.display(2, 12);
  tm1637.display(3, 13);
  delay(3000);
}

int hour, minute, second;
unsigned char ClockPoint = 1;

void loop() {
  DateTime theTime = RTC.now();
  hour   = theTime.hour();    // get hours
  minute = theTime.minute();  // get minutes
  second = theTime.second();  // get seconds

  // ===== TM1637 显示“组号：分钟”，即 67:MM =====
  TimeDisp[0] = GROUP / 10;      // 6
  TimeDisp[1] = GROUP % 10;      // 7
  TimeDisp[2] = minute / 10;     // 分钟十位
  TimeDisp[3] = minute % 10;     // 分钟个位

  tm1637.display(0, TimeDisp[0]);
  tm1637.display(1, TimeDisp[1]);
  tm1637.display(2, TimeDisp[2]);
  tm1637.display(3, TimeDisp[3]);

  // ===== 先输出组号，再输出时间数据 =====
  Serial.print(F("Group: "));
  Serial.print(GROUP);
  Serial.print(F("  |  Time: "));
  Serial.print(hour);
  Serial.print(":");
  if (minute < 10) Serial.print("0");   // 分钟补零，显示更整齐
  Serial.print(minute);
  Serial.print(":");
  if (second < 10) Serial.print("0");   // 秒补零
  Serial.print(second);
  Serial.println();

  // 冒号（中点）每秒闪烁一次，模拟 67:MM 里的“:”
  ClockPoint = (~ClockPoint) & 0x01;
  if (ClockPoint) tm1637.point(POINT_ON);
  else tm1637.point(POINT_OFF);

  delay(1000);
}
