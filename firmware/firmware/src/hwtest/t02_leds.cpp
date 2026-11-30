// t02_leds: the 74HC595 and the 8 step LEDs.
// Wire: power rails, 74HC595 (16 -> 3V3, 10 -> 3V3, 8 -> GND, 14 -> GPIO16,
//       11 -> GPIO17, 12 -> GPIO4, 13 -> GPIO15 + 10k to 3V3), 8 LEDs with 330 ohm each.
// Pass: all LEDs dark at power-up, then LED 1 to 8 one at a time, then all on,
//       then counting in binary.
#include <Arduino.h>
#include "ShiftLeds.h"
#include "pins.h"

static ShiftLeds leds;

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n=== t02_leds ===");
  Serial.println("All 8 LEDs should be OFF right now (R19 keeps them off at boot).");
  delay(1500);
  leds.begin(PIN_SR_DATA, PIN_SR_CLK, PIN_SR_LATCH, PIN_SR_OE);
}

void loop() {
  Serial.println("Chase: LED 1 to 8, one at a time");
  for (int i = 0; i < 8; i++) {
    Serial.printf("  LED %d\n", i + 1);
    leds.show((uint8_t)(1 << i));
    delay(400);
  }
  Serial.println("All on");
  leds.show(0xFF);
  delay(1000);
  Serial.println("All off");
  leds.show(0x00);
  delay(500);
  Serial.println("Binary count 0-255 (LED 1 blinks fastest)");
  for (int v = 0; v < 256; v++) {
    leds.show((uint8_t)v);
    delay(15);
  }
  leds.show(0);
  delay(800);
}
