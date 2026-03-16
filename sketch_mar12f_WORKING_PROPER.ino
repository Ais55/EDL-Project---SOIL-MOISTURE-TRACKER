#include <SPI.h>
#include <SdFat.h>
#include <Wire.h>
#include <U8x8lib.h>
#include "LowPower.h" 

U8X8_SSD1306_128X64_NONAME_HW_I2C u8x8(U8X8_PIN_NONE);

SdFat sd;
SdFile logFile;
const byte SD_CS = 10;
const byte wakeButton = 2; 
const byte sensorPin = A0;
const byte ledPin = 4;
char filename[13]; 

void wakeUp() { }

void setup() {
  Serial.begin(9600);
  pinMode(wakeButton, INPUT_PULLUP);
  pinMode(ledPin, OUTPUT);
  
  u8x8.begin();
  u8x8.setFont(u8x8_font_7x14B_1x2_r);
  u8x8.drawString(0, 0, "System Boot...");

  if (!sd.begin(SD_CS, SPI_HALF_SPEED)) {
    u8x8.drawString(0, 2, "SD Error!");
    while (1);
  }

  for (byte i = 0; i < 100; i++) {
    sprintf(filename, "LOG%02d.CSV", i);
    if (!sd.exists(filename)) {
      if (logFile.open(filename, O_WRONLY | O_CREAT | O_APPEND)) {
        logFile.println(F("Time_ms,ADC,Moisture_%"));
        logFile.close();
      }
      break;
    }
  }

  u8x8.clear();
  u8x8.drawString(0, 2, "SYSTEM READY!");
  u8x8.drawString(0, 4, "Press to Wake");
  delay(5000); 
  u8x8.setPowerSave(1); 
}

void loop() {
  // --- 1. SLEEP MODE ---
  Serial.println(F("Sleeping..."));
  Serial.flush(); 
  attachInterrupt(digitalPinToInterrupt(wakeButton), wakeUp, LOW);
  LowPower.powerDown(SLEEP_FOREVER, ADC_OFF, BOD_OFF);
  detachInterrupt(digitalPinToInterrupt(wakeButton));

  // --- 2. WAKE UP ---
  u8x8.setPowerSave(0); 
  Serial.println(F("Woke Up! Monitoring & Logging for 10s..."));

  // --- 3. LIVE UPDATE & LOGGING LOOP (10 Seconds) ---
  for (int i = 0; i < 10; i++) {
    int sensorValue = analogRead(sensorPin);
    byte moisture = constrain(map(sensorValue, 631, 414, 0, 100), 0, 100);

    // Update Display
    u8x8.clear();
    u8x8.drawString(0, 0, "MOISTURE:");
    u8x8.setCursor(0, 3);
    u8x8.print(moisture); 
    u8x8.print(F("% (Live)"));
    u8x8.setCursor(0, 6);
    u8x8.print(moisture < 40 ? F("Status: DRY") : F("Status: WET"));

    // Update Serial
    Serial.print(F("Time: ")); Serial.print(i+1);
    Serial.print(F("s | Moisture: ")); Serial.print(moisture); Serial.println(F("%"));

    // --- LOG EVERY SECOND TO SD ---
    if (logFile.open(filename, O_WRONLY | O_APPEND)) {
      logFile.print(millis());
      logFile.print(F(","));
      logFile.print(sensorValue);
      logFile.print(F(","));
      logFile.println(moisture);
      logFile.close(); // Close every time to ensure data is saved if battery dies
    } else {
      Serial.println(F("SD Write Error!"));
    }

    delay(1000); // Wait 1 second before next update/log
  }

  // --- 4. RETURN TO SLEEP ---
  u8x8.setPowerSave(1); 
}