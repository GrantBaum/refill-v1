// t06_i2c_scan: find the LCD backpack.
// Wire: LCD through the Q1/Q2 level shifters (see TESTING.md, section 7).
// Pass: exactly one address shows up, usually 0x27 or 0x3F.
#include <Arduino.h>
#include <Wire.h>
#include "pins.h"

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n=== t06_i2c_scan ===");
  Wire.begin(PIN_LCD_SDA, PIN_LCD_SCL, 100000);
}

void loop() {
  int found = 0;
  Serial.println("Scanning 0x01-0x7E...");
  for (uint8_t a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) {
      found++;
      const char *what = (a >= 0x20 && a <= 0x27) ? "PCF8574 backpack"
                         : (a >= 0x38 && a <= 0x3F) ? "PCF8574A backpack"
                                                    : "something else";
      Serial.printf("  found 0x%02X  (%s)\n", a, what);
    }
  }
  if (!found) {
    Serial.println("  nothing. Check: 5V and GND on the backpack, SDA/SCL not swapped,");
    Serial.println("  2N7000 flat side facing you = S G D, gates on 3V3, both 5.1k pull-ups per line.");
  }
  delay(3000);
}
