#include <SPI.h>
#include <SdFat.h>
#include <Wire.h>
#include <RTClib.h>
#include <U8x8lib.h>
#include "LowPower.h"

U8X8_SSD1306_128X64_NONAME_HW_I2C u8x8(U8X8_PIN_NONE);
RTC_DS1307 rtc;
SdFat sd;
SdFile logFile;

const byte SD_CS      = 10;
const byte wakeButton = 2;
const byte sensorPin  = A0;
const byte ledPin     = 4;

const byte LOG_INTERVAL_MIN = 1;

char     filename[13];
volatile bool buttonFlag = false;
uint32_t lastLogUnix    = 0;

void wakeUp() {
  buttonFlag = true;
}

void oledPad2(byte v) {
  if (v < 10) u8x8.print('0');
  u8x8.print(v);
}

void serialPad2(byte v) {
  if (v < 10) Serial.print('0');
  Serial.print(v);
}

void sdTimestamp(SdFile& f, const DateTime& dt) {
  f.print(dt.year());  f.print('/');
  if (dt.month()  < 10) f.print('0'); f.print(dt.month());  f.print('/');
  if (dt.day()    < 10) f.print('0'); f.print(dt.day());
  f.print(',');
  if (dt.hour()   < 10) f.print('0'); f.print(dt.hour());   f.print(':');
  if (dt.minute() < 10) f.print('0'); f.print(dt.minute()); f.print(':');
  if (dt.second() < 10) f.print('0'); f.print(dt.second());
}

byte readMoisture() {
  return (byte)constrain(map(analogRead(sensorPin), 645, 485, 0, 100), 0, 100);
}

void oledShowTime(const DateTime& dt) {
  u8x8.setCursor(0, 0);
  oledPad2(dt.hour());   u8x8.print(':');
  oledPad2(dt.minute()); u8x8.print(':');
  oledPad2(dt.second());
}

// Returns a short status string based on moisture %
const __FlashStringHelper* moistureStatus(byte m) {
  if (m < 30) return F("VERY DRY");
  if (m < 50) return F("DRY     ");
  if (m < 75) return F("MOIST   ");
  return           F("WET     ");
}

void handleButton() {
  u8x8.setPowerSave(0);
  Serial.println(F("=== BUTTON PRESS - 10s Live Monitoring ==="));

  int sum = 0;

  for (byte i = 0; i < 10; i++) {
    DateTime now = rtc.now();
    byte m = readMoisture();
    sum += m;

    // --- OLED: Live reading (updates each second, no sample counter) ---
    u8x8.clear();

    // Row 0: current time
    oledShowTime(now);

    // Row 2: label
    u8x8.setCursor(0, 2);
    u8x8.print(F("LIVE READING"));

    // Row 4: moisture value
    u8x8.setCursor(0, 4);
    u8x8.print(m);
    u8x8.print(F("%"));

    // Row 6: status word
    u8x8.setCursor(0, 6);
    u8x8.print(moistureStatus(m));
    // --- end OLED ---

    Serial.print(F("  Sample "));
    Serial.print(i + 1);
    Serial.print(F(" | "));
    serialPad2(now.hour());   Serial.print(':');
    serialPad2(now.minute()); Serial.print(':');
    serialPad2(now.second());
    Serial.print(F(" | Moisture: "));
    Serial.print(m);
    Serial.println(F("%"));

    delay(1000);
  }

  byte avg = (byte)(sum / 10);
  DateTime now = rtc.now();

  // --- OLED: Average result screen ---
  u8x8.clear();

  // Row 0: current time
  oledShowTime(now);

  // Row 2: label
  u8x8.setCursor(0, 2);
  u8x8.print(F("AVERAGE"));

  // Row 4: averaged moisture value
  u8x8.setCursor(0, 4);
  u8x8.print(avg);
  u8x8.print(F("%"));

  // Row 6: status word
  u8x8.setCursor(0, 6);
  u8x8.print(moistureStatus(avg));
  // --- end OLED ---

  Serial.print(F("  >> BTN Average: "));
  Serial.print(avg);
  Serial.println(F("%"));

  if (logFile.open(filename, O_WRONLY | O_APPEND)) {
    sdTimestamp(logFile, now);
    logFile.print(F(",BTN,"));
    logFile.println(avg);
    logFile.close();
    Serial.println(F("  >> SD saved (BTN)"));

    // Update row 6 to show saved confirmation
    u8x8.setCursor(0, 6);
    u8x8.print(F("Saved to SD "));

  } else {
    Serial.println(F("  >> SD Write Error!"));
    u8x8.setCursor(0, 6);
    u8x8.print(F("SD Error!   "));
  }

  delay(3000);
  u8x8.setPowerSave(1);

  lastLogUnix = rtc.now().unixtime();
}

void handleRTCLog() {
  u8x8.setPowerSave(0);
  DateTime now = rtc.now();

  byte m = readMoisture();

  // --- OLED: Auto log screen ---
  u8x8.clear();

  // Row 0: current time
  oledShowTime(now);

  // Row 2: label
  u8x8.setCursor(0, 2);
  u8x8.print(F("AUTO LOG"));

  // Row 4: moisture value
  u8x8.setCursor(0, 4);
  u8x8.print(m);
  u8x8.print(F("%"));

  // Row 6: status word
  u8x8.setCursor(0, 6);
  u8x8.print(moistureStatus(m));
  // --- end OLED ---

  Serial.print(F("=== RTC AUTO-LOG | "));
  serialPad2(now.hour());   Serial.print(':');
  serialPad2(now.minute()); Serial.print(':');
  serialPad2(now.second());
  Serial.print(F(" | Moisture: "));
  Serial.print(m);
  Serial.println(F("%"));

  if (logFile.open(filename, O_WRONLY | O_APPEND)) {
    sdTimestamp(logFile, now);
    logFile.print(F(",RTC,"));
    logFile.println(m);
    logFile.close();
    Serial.println(F("  >> SD saved (RTC)"));

    // Update row 6 to show saved confirmation
    u8x8.setCursor(0, 6);
    u8x8.print(F("Saved to SD "));

  } else {
    Serial.println(F("  >> SD Write Error!"));
    u8x8.setCursor(0, 6);
    u8x8.print(F("SD Error!   "));
  }

  delay(3000);
  u8x8.setPowerSave(1);

  lastLogUnix = now.unixtime();
}

void setup() {
  Serial.begin(9600);
  Wire.begin();

  pinMode(wakeButton, INPUT_PULLUP);
  pinMode(ledPin, OUTPUT);

  u8x8.begin();
  u8x8.setFont(u8x8_font_7x14B_1x2_r);

  // --- OLED: Boot splash ---
  u8x8.clear();
  u8x8.drawString(0, 0, "SOIL TRACKER");
  u8x8.drawString(0, 2, "Booting...");
  // --- end OLED ---

  if (!rtc.begin()) {
    u8x8.clear();
    u8x8.drawString(0, 0, "RTC Error!");
    while (1);
  }
  if (!rtc.isrunning()) {
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }

  if (!sd.begin(SD_CS, SPI_HALF_SPEED)) {
    u8x8.clear();
    u8x8.drawString(0, 0, "SD Error!");
    while (1);
  }

  for (byte i = 0; i < 100; i++) {
    sprintf(filename, "LOG%02d.CSV", i);
    if (!sd.exists(filename)) {
      if (logFile.open(filename, O_WRONLY | O_CREAT | O_APPEND)) {
        logFile.println(F("Date,Time,Type,Moisture_pct"));
        logFile.close();
      }
      break;
    }
  }

  lastLogUnix = rtc.now().unixtime();

  // --- OLED: System ready screen ---
  u8x8.clear();
  u8x8.drawString(0, 0, "SOIL TRACKER");
  u8x8.drawString(0, 2, "RTC  OK");
  u8x8.drawString(0, 4, "SD   OK");
  u8x8.drawString(0, 6, "Log: 1 min");
  // --- end OLED ---

  delay(3000);
  u8x8.setPowerSave(1);

  Serial.println(F("=== System Ready - RTC interval: 1 min ==="));
}

void loop() {
  buttonFlag = false;
  attachInterrupt(digitalPinToInterrupt(wakeButton), wakeUp, LOW);
  LowPower.powerDown(SLEEP_4S, ADC_OFF, BOD_OFF);
  detachInterrupt(digitalPinToInterrupt(wakeButton));

  if (buttonFlag) {
    buttonFlag = false;
    while (digitalRead(wakeButton) == LOW) delay(10);
    delay(50);
    handleButton();
    return;
  }

  uint32_t nowUnix = rtc.now().unixtime();
  if ((nowUnix - lastLogUnix) >= (uint32_t)LOG_INTERVAL_MIN * 60UL) {
    handleRTCLog();
  }
}