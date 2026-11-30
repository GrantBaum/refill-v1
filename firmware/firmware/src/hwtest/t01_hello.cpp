// t01_hello: is the ESP32 alive, and which pin is 5V?
// Wire: nothing. Just USB.
// Pass: a line every second in the serial monitor.
#include <Arduino.h>

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n=== t01_hello ===");
  Serial.println("If you can read this, upload and serial both work.");
  Serial.println("Now find the 5V pin: black probe on GND, red probe on each of pins 16-20");
  Serial.println("on the 3V3 side. The one reading about 5 V (4.6 to 5.1 is fine) is 5V.");
}

void loop() {
  static unsigned long n = 0;
  Serial.printf("[%lu] %s rev %d, %d cores, %lu MHz, flash %lu KB, free RAM %lu bytes\n", n++,
                ESP.getChipModel(), (int)ESP.getChipRevision(), (int)ESP.getChipCores(),
                (unsigned long)ESP.getCpuFreqMHz(), (unsigned long)(ESP.getFlashChipSize() / 1024),
                (unsigned long)ESP.getFreeHeap());
  delay(1000);
}
