#pragma once
#include <Arduino.h>

// 8-digit 7-segment display. Three common chips are supported. They hang off
// the same 3 board pins (D1, D2, D3) but use them differently:
//
//   chip      D1    D2    D3
//   MAX7219   DIN   CS    CLK
//   TM1638    STB   CLK   DIO
//   TM1637    CLK   DIO   (not used)
//
// Segment bits, used everywhere in here:
//   bit0 = A (top), B, C, D (bottom), E, F, bit6 = G (middle), bit7 = DP (dot)
//
//      AAA
//     F   B
//      GGG
//     E   C
//      DDD  .DP
class SegDisplay {
public:
  virtual ~SegDisplay() {}
  virtual const char *name() const = 0;
  virtual void begin() = 0;
  virtual void setBrightness(uint8_t level) = 0;           // 0..7
  virtual void writeRaw(const uint8_t *segs, int n) = 0;   // left to right
  virtual int digits() const { return 8; }
  virtual uint32_t readKeys() { return 0; }  // TM1638 boards only: bit 0 = key 1
  virtual void setLeds(uint8_t mask) { (void)mask; }  // TM1638 boards only

  // Show text, left to right. A '.' turns on the dot of the digit before it,
  // so "128.00" uses 5 digits.
  void showText(const char *s);
  void clear();
  static uint8_t font(char c);

  bool reverse = false;  // flip digit order (some MAX7219 boards)
};

// Makes the right driver for the chip. chip: 1 = MAX7219, 2 = TM1638, 3 = TM1637
SegDisplay *makeDisplay(int chip, int d1, int d2, int d3, int bitUs);
