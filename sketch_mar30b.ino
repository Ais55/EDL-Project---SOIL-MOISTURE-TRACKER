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

  // OLED Init
  u8x8.begin();
  u8x8.setFont(u8x8_font_7x14B_1x2_r);
  u8x8.drawString(0, 0, "System Boot...");

  // SD Init
  if (!sd.begin(SD_CS, SPI_HALF_SPEED)) {
    u8x8.drawString(0, 2, "SD Error!");
    while (1);
  }

  // Create unique file
  for (byte i = 0; i < 100; i++) {
    sprintf(filename, "LOG%02d.CSV", i);

    if (!sd.exists(filename)) {
      if (logFile.open(filename, O_WRONLY | O_CREAT | O_APPEND)) {
        logFile.println(F("Time_ms,Type,Value"));  // Updated header
        logFile.close();
      }
      break;
    }
  }

  // Ready message
  u8x8.clear();
  u8x8.drawString(0, 2, "SYSTEM READY!");
  u8x8.drawString(0, 4, "Press to Wake");

  delay(5000);

  // Turn OFF display (power save)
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
  Serial.println(F("Woke Up! Monitoring for 10s..."));

  int sumMoisture = 0;

  // --- 3. READ & DISPLAY LIVE VALUES ---
  for (int i = 0; i < 10; i++) {

    int sensorValue = analogRead(sensorPin);

    byte moisture = constrain(
      map(sensorValue, 645, 485, 0, 100),
      0, 100
    );

    sumMoisture += moisture;

    // OLED Live Display
    u8x8.clear();
    u8x8.drawString(0, 0, "MOISTURE:");
    
    u8x8.setCursor(0, 3);
    u8x8.print(moisture);
    u8x8.print(F("% (Live)"));

    u8x8.setCursor(0, 6);
    u8x8.print(moisture < 40 ? F("Status: DRY") : F("Status: WET"));

    // Serial Output
    Serial.print(F("Time: "));
    Serial.print(i + 1);
    Serial.print(F("s | Moisture: "));
    Serial.print(moisture);
    Serial.println(F("%"));

    delay(1000);
  }

  // --- 4. CALCULATE AVERAGE ---
  byte avgMoisture = sumMoisture / 10;

  Serial.print(F("Average Moisture: "));
  Serial.print(avgMoisture);
  Serial.println(F("%"));

  // --- 5. DISPLAY AVERAGE ---
  u8x8.clear();
  u8x8.drawString(0, 0, "AVERAGE:");

  u8x8.setCursor(0, 3);
  u8x8.print(avgMoisture);
  u8x8.print(F("%"));

  u8x8.setCursor(0, 6);
  u8x8.print(avgMoisture < 40 ? F("Status: DRY") : F("Status: WET"));

  delay(5000);  // Show average for 5 sec

  // --- 6. STORE AVERAGE IN SD ---
  if (logFile.open(filename, O_WRONLY | O_APPEND)) {
    logFile.print(millis());
    logFile.print(F(",AVG,"));
    logFile.println(avgMoisture);
    logFile.close();
  } 
  else {
    Serial.println(F("SD Write Error!"));
  }

  // --- 7. GO BACK TO SLEEP ---
  u8x8.setPowerSave(1); 
}