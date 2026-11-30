// t08_display: the 8-digit display.
// FIRST: read the chip name on the display board and set DISPLAY_CHIP in
// platformio.ini (1 = MAX7219, 2 = TM1638, 3 = TM1637).
// Wire: through the Q3/Q4/Q5 level shifters (see TESTING.md, section 8).
// Pass:
//   1. every segment and dot lights ("8.8.8.8.8.8.8.8.")
//   2. digits fill in 1, 12, 123 ... 12345678 from the LEFT
//      (if they fill from the right, set DISPLAY_REVERSE=1)
//   3. it dims and brightens
//   4. "rEFiLL", then "128.00  1" counting beats 1-4
//   TM1638 only: pressing a key prints it and lights the LED above it.
#include <Arduino.h>
#include "SegDisplay.h"
#include "config.h"
#include "pins.h"

static SegDisplay *d;

static void keysFor(uint32_t ms) {
  uint32_t end = millis() + ms;
  static uint32_t lastKeys = 0;
  while ((int32_t)(end - millis()) > 0) {
    uint32_t k = d->readKeys();
    if (k != lastKeys) {
      lastKeys = k;
      if (k) {
        Serial.print("  keys:");
        for (int i = 0; i < 8; i++) if (k & (1u << i)) Serial.printf(" S%d", i + 1);
        Serial.println();
      }
      d->setLeds((uint8_t)k);
    }
    delay(20);
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n=== t08_display ===");
  d = makeDisplay(DISPLAY_CHIP, PIN_DISP_D1, PIN_DISP_D2, PIN_DISP_D3, DISPLAY_BIT_US);
  d->reverse = DISPLAY_REVERSE;
  d->begin();
  Serial.printf("Driver: %s. D1 = GPIO%d, D2 = GPIO%d, D3 = GPIO%d\n", d->name(), PIN_DISP_D1,
                PIN_DISP_D2, PIN_DISP_D3);
  if (DISPLAY_CHIP == CHIP_MAX7219) Serial.println("MAX7219: D1 = DIN, D2 = CS, D3 = CLK");
  if (DISPLAY_CHIP == CHIP_TM1638) Serial.println("TM1638: D1 = STB, D2 = CLK, D3 = DIO. Try the keys.");
  if (DISPLAY_CHIP == CHIP_TM1637) Serial.println("TM1637: D1 = CLK, D2 = DIO (up to 6 digits)");
}

void loop() {
  Serial.println("1. all segments + dots");
  d->setBrightness(7);
  d->showText("8.8.8.8.8.8.8.8.");
  keysFor(2500);

  Serial.println("2. digit order: should fill from the LEFT");
  const char *digits = "12345678";
  for (int i = 1; i <= d->digits(); i++) {
    char buf[9];
    memcpy(buf, digits, i);
    buf[i] = 0;
    d->showText(buf);
    keysFor(400);
  }

  Serial.println("3. brightness 0 to 7");
  d->showText("bright");
  for (int b = 0; b <= 7; b++) { d->setBrightness((uint8_t)b); keysFor(300); }
  for (int b = 7; b >= 0; b--) { d->setBrightness((uint8_t)b); keysFor(150); }
  d->setBrightness(4);

  Serial.println("4. text and a BPM readout");
  d->showText("rEFiLL");
  keysFor(1500);
  for (int beat = 0; beat < 8; beat++) {
    char buf[16];
    snprintf(buf, sizeof buf, "%6.2f  %d", 128.0, beat % 4 + 1);
    d->showText(buf);
    keysFor(469);  // one beat at 128 BPM
  }
  d->clear();
  keysFor(500);
}
