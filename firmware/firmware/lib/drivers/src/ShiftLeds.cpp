#include "ShiftLeds.h"

void ShiftLeds::begin(int data, int clk, int latch, int oe) {
  data_ = data; clk_ = clk; latch_ = latch; oe_ = oe;
  pinMode(oe_, OUTPUT);
  digitalWrite(oe_, HIGH);  // outputs off while we clear
  pinMode(data_, OUTPUT);
  pinMode(clk_, OUTPUT);
  pinMode(latch_, OUTPUT);
  digitalWrite(clk_, LOW);
  push(0);
  digitalWrite(oe_, LOW);   // outputs on
}

void ShiftLeds::push(uint8_t mask) {
  digitalWrite(latch_, LOW);
  // MSB first: bit 7 goes in first and ends up at QH after 8 clocks.
  shiftOut(data_, clk_, MSBFIRST, mask);
  digitalWrite(latch_, HIGH);  // copy the shifted bits to the outputs
  mask_ = mask;
}

void ShiftLeds::show(uint8_t mask) {
  if (mask != mask_) push(mask);
}
