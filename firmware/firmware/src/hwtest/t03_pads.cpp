// t03_pads: the 4 pads (kit buttons on the breadboard, MX switches on the PCB).
// Wire: each button between its GPIO and GND, plus 10k from the GPIO to 3V3.
//       PAD1 = 34, PAD2 = 35, PAD3 = 32, PAD4 = 33.
// Pass: each press prints the right pad once, each release prints once,
//       nothing prints when you don't touch anything.
#include <Arduino.h>
#include "Inputs.h"
#include "config.h"
#include "pins.h"

static Pads pads;
static uint32_t downAt[4];

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n=== t03_pads ===");
  pads.begin(PIN_PADS, PAD_LOCKOUT_MS);
  Serial.println("Idle levels (should all be 1 = HIGH, pull-ups working):");
  for (int i = 0; i < 4; i++)
    Serial.printf("  PAD %d (GPIO%d) = %d%s\n", i + 1, PIN_PADS[i], pads.rawLevel(i),
                  pads.rawLevel(i) ? "" : "   <-- LOW at idle: missing pull-up or shorted button");
  Serial.println("Press the pads...");
}

void loop() {
  PadEdge e[4];
  uint32_t now = millis();
  int n = pads.poll(now, e);
  for (int i = 0; i < n; i++) {
    if (e[i].down) {
      downAt[e[i].pad] = now;
      Serial.printf("PAD %d down   (t = %lu ms)\n", e[i].pad + 1, (unsigned long)now);
    } else {
      Serial.printf("PAD %d up     (held %lu ms)\n", e[i].pad + 1, (unsigned long)(now - downAt[e[i].pad]));
    }
  }
  delay(1);
}
