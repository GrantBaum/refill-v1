#pragma once
#include <Arduino.h>

// 16x4 character LCD on an I2C "backpack" (a PCF8574 chip).
//
// The backpack turns 2 wires (SDA, SCL) into the 8 wires the LCD wants.
// We talk to the LCD 4 bits at a time:
//   backpack pin P0 = RS, P1 = RW, P2 = EN, P3 = backlight, P4-P7 = D4-D7
// That's how almost every blue/green backpack is wired.
//
// Why not a library? Most LiquidCrystal_I2C libraries assume a 20x4 screen
// when you ask for 4 rows, so rows 3 and 4 of a 16x4 come out shifted by
// 4 characters. This driver gets the 16x4 row addresses right.
class Lcd1604 {
public:
  // addr = 0 finds the backpack by itself. Returns false if nothing answers.
  bool begin(int sda, int scl, uint8_t addr = 0, uint8_t cols = 16, uint8_t rows = 4);
  uint8_t address() const { return addr_; }

  void clear();
  void setCursor(uint8_t col, uint8_t row);
  void write(uint8_t c);
  void print(const char *s);
  void printRow(uint8_t row, const char *s);  // whole row, padded with spaces
  void createChar(uint8_t slot, const uint8_t pixels[8]);  // slots 0..7
  void backlight(bool on);

  static uint8_t findBackpack();  // first PCF8574 address that answers, or 0

private:
  void command(uint8_t c);
  void send(uint8_t value, uint8_t rs);
  void nibble(uint8_t highBits, uint8_t rs);
  void expanderWrite(const uint8_t *bytes, int n);

  uint8_t addr_ = 0, cols_ = 16, rows_ = 4;
  uint8_t bl_ = 0x08;
  uint8_t rowOffset_[4] = {0x00, 0x40, 0x10, 0x50};
};
