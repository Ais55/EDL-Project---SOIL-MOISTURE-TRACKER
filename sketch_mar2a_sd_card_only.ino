#include <SPI.h>
#include <SD.h>

#define SENSOR_PIN A0
#define SD_CS 10


// Calibration values (adjust after testing)
#define DRY_VALUE 631
#define WET_VALUE 414

File logFile;
char filename[15];

void setup() {
  Serial.begin(9600);

  // Required for Nano SPI
  pinMode(10, OUTPUT);
  digitalWrite(10, HIGH);

  Serial.println("Initializing SD Card...");

  if (!SD.begin(SD_CS)) {
    Serial.println("SD Card Failed!");
    while (1);
  }

  Serial.println("SD Card Ready");

  // -------- Create new file LOG00.CSV, LOG01.CSV ... --------
  int fileNumber = 0;

  while (fileNumber < 100) {
    sprintf(filename, "LOG%02d.CSV", fileNumber);

    if (!SD.exists(filename)) {
      logFile = SD.open(filename, FILE_WRITE);
      if (logFile) {
        logFile.println("Time_ms,ADC,Moisture_percent");
        logFile.close();
        Serial.print("Created file: ");
        Serial.println(filename);
      }
      break;
    }
    fileNumber++;
  }
}

void loop() {

  int sensorValue = analogRead(SENSOR_PIN);

  int moisturePercent = map(sensorValue, DRY_VALUE, WET_VALUE, 0, 100);
  moisturePercent = constrain(moisturePercent, 0, 100);

  Serial.print("ADC: ");
  Serial.print(sensorValue);
  Serial.print("  Moisture: ");
  Serial.print(moisturePercent);
  Serial.println("%");

  // -------- Write to SD --------
  logFile = SD.open(filename, FILE_WRITE);

  if (logFile) {
    logFile.print(millis());
    logFile.print(",");
    logFile.print(sensorValue);
    logFile.print(",");
    logFile.println(moisturePercent);
    logFile.close();

    Serial.println("Data Logged");
  } 
  else {
    Serial.println("Write Error!");
  }

  delay(2000);   // log every 2 seconds
}