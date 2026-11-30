// t05_pots: FILTER and VOLUME pots.
// Wire: shaft toward you, lugs down: right lug -> 3V3, middle -> GPIO, left lug -> GND.
//       FILTER middle -> GPIO36 (VP), VOLUME middle -> GPIO39 (VN).
//       100 nF from each middle leg to GND.
// Pass: 0% fully left, 100% fully right, clockwise goes up, numbers sit still
//       (within about 1%) when you let go.
#include <Arduino.h>
#include "Inputs.h"
#include "pins.h"

static Pots pots;

static void bar(char *out, float v) {
  int n = (int)(v * 20 + 0.5f);
  for (int i = 0; i < 20; i++) out[i] = i < n ? '#' : '.';
  out[20] = 0;
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n=== t05_pots ===");
  pots.begin(PIN_POT_FILTER, PIN_POT_VOLUME);
}

void loop() {
  static uint32_t last = 0;
  pots.poll();
  if (millis() - last >= 100) {
    last = millis();
    char b0[21], b1[21];
    bar(b0, pots.norm(0));
    bar(b1, pots.norm(1));
    Serial.printf("FILTER raw %4d %3d%% [%s] (%+.2f)   VOLUME raw %4d %3d%% [%s]\n", pots.raw(0),
                  (int)(pots.norm(0) * 100 + 0.5f), b0, pots.filter(), pots.raw(1),
                  (int)(pots.norm(1) * 100 + 0.5f), b1);
  }
  delay(10);
}
