#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <MAX30105.h>
#include "heartRate.h"

LiquidCrystal_I2C lcd(0x27, 16, 2);
MAX30105 particleSensor;

byte heartChar[8] = {
  0b00000,
  0b01010,
  0b11111,
  0b11111,
  0b01110,
  0b00100,
  0b00000,
  0b00000
};

byte rates[2];
byte rateSpot = 0;
long lastBeat = 0;
float beatsPerMinute = 0;
int beatAvg = 0;

void setup() {
  lcd.init();
  lcd.backlight();
  lcd.createChar(0, heartChar);

  lcd.setCursor(0,0); lcd.print("Initializing...");
  delay(1500);

  if (!particleSensor.begin(Wire)) {
    lcd.clear(); lcd.print("MAX30105 err");
    while (1);
  }
  particleSensor.setup();
  particleSensor.setPulseAmplitudeRed(0x0A);
  particleSensor.setPulseAmplitudeGreen(0);
  lcd.clear(); lcd.print("Ready!");
  delay(1000);
}

void loop() {
  long irValue = particleSensor.getIR();
  if (irValue > 7000) {
    lcd.clear();
    lcd.setCursor(0,0); lcd.print("BPM: "); lcd.print(beatAvg);
    lcd.setCursor(10,0); lcd.write(byte(0));
    lcd.setCursor(0,1); lcd.print("Pulse detected!");
    if (checkForBeat(irValue) == true) {
      lcd.setCursor(12, 0); lcd.write(byte(0));
      delay(100);
      lcd.setCursor(12, 0); lcd.print(" ");
      long delta = millis() - lastBeat;
      lastBeat  = millis();
      beatsPerMinute = 60 / (delta / 1000.0);
      if (beatsPerMinute < 255 && beatsPerMinute > 20) {
        rates[rateSpot++] = (byte)beatsPerMinute;
        rateSpot %= 2;
        beatAvg = 0;
        for (byte x = 0 ; x < 2 ; x++) beatAvg += rates[x];
        beatAvg /= 2;
      }
    }
    delay(200);
  } else {
    beatAvg = 0;
    lcd.clear(); lcd.setCursor(1,0); lcd.print("Place finger");
    lcd.setCursor(1,1); lcd.print("on sensor...");
    delay(1000);
  }
}

