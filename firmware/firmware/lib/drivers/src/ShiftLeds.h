#pragma once
#include <Arduino.h>

// 8 LEDs through a 74HC595 shift register. 3 pins drive 8 LEDs.
// Bit 0 = LED 1 (QA) ... bit 7 = LED 8 (QH).
// OE is active LOW. R19 holds it HIGH at power-up, so the LEDs stay dark
// until begin() has cleared the register. Then we pull OE LOW to turn them on.
class ShiftLeds {
public:
  void begin(int data, int clk, int latch, int oe);
  void show(uint8_t mask);  // only touches the pins when the pattern changes
  uint8_t current() const { return mask_; }

private:
  void push(uint8_t mask);
  int data_ = -1, clk_ = -1, latch_ = -1, oe_ = -1;
  uint8_t mask_ = 0;
};
