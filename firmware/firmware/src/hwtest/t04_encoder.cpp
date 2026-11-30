// t04_encoder: the TEMPO encoder.
// Wire: A -> GPIO25, B -> GPIO26, push -> GPIO27, each with 10k to 3V3.
//       Encoder middle pin (C) and the other push pin -> GND.
// Pass: one click = one step. Clockwise counts up. Push prints down and up.
//       "raw steps" per click tells you ENC_STEPS_PER_DETENT (usually 4).
#include <Arduino.h>
#include "Inputs.h"
#include "config.h"
#include "pins.h"

static Encoder enc;

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n=== t04_encoder ===");
  enc.begin(PIN_ENC_A, PIN_ENC_B, PIN_ENC_SW, ENC_STEPS_PER_DETENT, ENC_REVERSE);
  Serial.printf("Steps per click set to %d. Turn it one click at a time.\n", ENC_STEPS_PER_DETENT);
}

void loop() {
  static long total = 0;
  static int32_t lastRaw = 0;
  static bool lastBtn = false;
  static uint32_t downAt = 0;
  uint32_t now = millis();

  int clicks = enc.readDetents();
  if (clicks) {
    total += clicks;
    int32_t raw = enc.rawCount();
    Serial.printf("%s  clicks %+d  total %ld  (raw steps since last: %ld)\n",
                  clicks > 0 ? "CLOCKWISE    " : "COUNTER-CLOCK", clicks, total, (long)(raw - lastRaw));
    lastRaw = raw;
  }
  enc.pollButton(now);
  bool b = enc.button();
  if (b != lastBtn) {
    lastBtn = b;
    if (b) { downAt = now; Serial.println("push DOWN"); }
    else Serial.printf("push UP (held %lu ms)\n", (unsigned long)(now - downAt));
  }
  delay(1);
}
