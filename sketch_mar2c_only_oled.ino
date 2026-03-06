#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// OLED settings
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDR 0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Pins
int sensorPin = A0;
int ledPin = 4;

// Calibration values (adjust after testing)
#define DRY_VALUE 631
#define WET_VALUE 414

int sensorValue = 0;
int moisturePercent = 0;

void setup() {
  Serial.begin(9600);
  pinMode(ledPin, OUTPUT);

  // OLED INIT (correct mode for most I2C OLEDs)
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("OLED not found");
    while (true);
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);

  display.setCursor(0, 0);
  display.println("Soil Moisture");
  display.println("Tracker Ready");
  display.display();
  delay(2000);
}

void loop() {

  // Read sensor
  sensorValue = analogRead(sensorPin);

  // Convert ADC → percentage
  moisturePercent = map(sensorValue, DRY_VALUE, WET_VALUE, 0, 100);
  moisturePercent = constrain(moisturePercent, 0, 100);

  Serial.print("ADC Value: ");
  Serial.print(sensorValue);
  Serial.print(" | Moisture: ");
  Serial.print(moisturePercent);
  Serial.println("%");

  // LED ON if soil dry
  if (moisturePercent < 50) {
    digitalWrite(ledPin, HIGH);
  } else {
    digitalWrite(ledPin, LOW);
  }

  // -------- OLED DISPLAY --------
  display.clearDisplay();

  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("Soil Moisture");

  display.setCursor(0, 12);
  display.print("ADC: ");
  display.print(sensorValue);

  display.setTextSize(2);
  display.setCursor(0, 28);
  display.print(moisturePercent);
  display.print("%");

  display.setTextSize(1);
  display.setCursor(0, 52);
  if (moisturePercent < 40)
    display.println("Status: DRY");
  else
    display.println("Status: WET");

  display.display();

  delay(1000);
}