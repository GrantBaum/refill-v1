#include "Lcd1604.h"
#include <Wire.h>

namespace {
constexpr uint8_t RS = 0x01;
constexpr uint8_t EN = 0x04;
}  // namespace

uint8_t Lcd1604::findBackpack() {
  // PCF8574 lives at 0x20-0x27, PCF8574A at 0x38-0x3F. 0x27 and 0x3F are the
  // most common, so try those first.
  const uint8_t tryFirst[] = {0x27, 0x3F};
  for (uint8_t a : tryFirst) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) return a;
  }
  for (uint8_t a = 0x20; a <= 0x3F; a++) {
    if (a > 0x27 && a < 0x38) continue;
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) return a;
  }
  return 0;
}

void Lcd1604::expanderWrite(const uint8_t *bytes, int n) {
  // Several bytes in one I2C message: each byte sets all 8 backpack pins.
  // At 100 kHz each byte takes ~90 us, which is also a nice slow EN pulse.
  Wire.beginTransmission(addr_);
  Wire.write(bytes, n);
  Wire.endTransmission();
}

void Lcd1604::nibble(uint8_t highBits, uint8_t rs) {
  uint8_t b = (highBits & 0xF0) | rs | bl_;
  uint8_t seq[2] = {(uint8_t)(b | EN), b};  // EN high, then low: the LCD reads on the fall
  expanderWrite(seq, 2);
}

void Lcd1604::send(uint8_t value, uint8_t rs) {
  uint8_t hi = (value & 0xF0) | rs | bl_;
  uint8_t lo = ((value << 4) & 0xF0) | rs | bl_;
  uint8_t seq[4] = {(uint8_t)(hi | EN), hi, (uint8_t)(lo | EN), lo};
  expanderWrite(seq, 4);
}

void Lcd1604::command(uint8_t c) { send(c, 0); }

bool Lcd1604::begin(int sda, int scl, uint8_t addr, uint8_t cols, uint8_t rows) {
  Wire.begin(sda, scl, 100000);  // the PCF8574 is only rated for 100 kHz
  addr_ = addr ? addr : findBackpack();
  if (addr_ == 0) return false;
  Wire.beginTransmission(addr_);
  if (Wire.endTransmission() != 0) return false;

  cols_ = cols;
  rows_ = rows > 4 ? 4 : rows;
  // Row start addresses: 0x00, 0x40, then right after rows 1 and 2.
  // 16 wide -> 0x10, 0x50. 20 wide -> 0x14, 0x54.
  rowOffset_[0] = 0x00;
  rowOffset_[1] = 0x40;
  rowOffset_[2] = cols_;
  rowOffset_[3] = 0x40 + cols_;

  // The HD44780 wake-up dance for 4-bit mode (from its datasheet).
  delay(50);
  uint8_t idle = bl_;
  expanderWrite(&idle, 1);
  nibble(0x30, 0); delayMicroseconds(4500);
  nibble(0x30, 0); delayMicroseconds(4500);
  nibble(0x30, 0); delayMicroseconds(150);
  nibble(0x20, 0);           // now in 4-bit mode
  command(0x28);             // 4-bit, "2 line" mode (4-line screens use this too), 5x8 font
  command(0x0C);             // display on, no cursor, no blink
  clear();
  command(0x06);             // move right after each character
  return true;
}

void Lcd1604::clear() {
  command(0x01);
  delay(2);  // clear is slow
}

void Lcd1604::setCursor(uint8_t col, uint8_t row) {
  if (row >= rows_) row = rows_ - 1;
  command(0x80 | (uint8_t)(rowOffset_[row] + col));
}

void Lcd1604::write(uint8_t c) { send(c, RS); }

void Lcd1604::print(const char *s) {
  while (*s) write((uint8_t)*s++);
}

void Lcd1604::printRow(uint8_t row, const char *s) {
  setCursor(0, row);
  uint8_t i = 0;
  for (; i < cols_ && s[i]; i++) write((uint8_t)s[i]);
  for (; i < cols_; i++) write(' ');
}

void Lcd1604::createChar(uint8_t slot, const uint8_t pixels[8]) {
  command(0x40 | ((slot & 7) << 3));
  for (int i = 0; i < 8; i++) write(pixels[i]);
  command(0x80);  // back to the screen
}

void Lcd1604::backlight(bool on) {
  bl_ = on ? 0x08 : 0x00;
  expanderWrite(&bl_, 1);
}
