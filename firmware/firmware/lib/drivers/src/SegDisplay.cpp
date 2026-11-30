#include "SegDisplay.h"

// ---------------------------------------------------------------- font
uint8_t SegDisplay::font(char c) {
  switch (c) {
    case '0': return 0x3F; case '1': return 0x06; case '2': return 0x5B; case '3': return 0x4F;
    case '4': return 0x66; case '5': return 0x6D; case '6': return 0x7D; case '7': return 0x07;
    case '8': return 0x7F; case '9': return 0x6F;
    case '-': return 0x40; case '_': return 0x08; case ' ': return 0x00;
    case 'A': case 'a': return 0x77;
    case 'B': case 'b': return 0x7C;
    case 'C': return 0x39; case 'c': return 0x58;
    case 'D': case 'd': return 0x5E;
    case 'E': case 'e': return 0x79;
    case 'F': case 'f': return 0x71;
    case 'G': case 'g': return 0x3D;
    case 'H': return 0x76; case 'h': return 0x74;
    case 'I': case 'i': return 0x30;
    case 'J': case 'j': return 0x1E;
    case 'L': case 'l': return 0x38;
    case 'N': case 'n': return 0x54;
    case 'O': return 0x3F; case 'o': return 0x5C;
    case 'P': case 'p': return 0x73;
    case 'R': case 'r': return 0x50;
    case 'S': case 's': return 0x6D;
    case 'T': case 't': return 0x78;
    case 'U': return 0x3E; case 'u': return 0x1C;
    case 'Y': case 'y': return 0x6E;
    default: return 0x00;
  }
}

void SegDisplay::showText(const char *s) {
  uint8_t segs[8] = {0};
  int n = digits();
  if (n > 8) n = 8;
  int pos = 0;
  for (; *s && pos <= n; s++) {
    if (*s == '.') {
      if (pos == 0) { segs[0] = 0x80; pos = 1; }  // a dot on its own at the start
      else segs[pos - 1] |= 0x80;
      continue;
    }
    if (pos == n) break;
    segs[pos++] = font(*s);
  }
  if (reverse) {
    for (int i = 0; i < n / 2; i++) {
      uint8_t t = segs[i]; segs[i] = segs[n - 1 - i]; segs[n - 1 - i] = t;
    }
  }
  writeRaw(segs, n);
}

void SegDisplay::clear() {
  uint8_t segs[8] = {0};
  writeRaw(segs, digits() > 8 ? 8 : digits());
}

// ---------------------------------------------------------------- MAX7219
// Plain shift register style: 16 bits per write (register, then data),
// MSB first, read on the rising clock edge, latched when CS goes high.
class Max7219 : public SegDisplay {
public:
  Max7219(int din, int cs, int clk, int us) : din_(din), cs_(cs), clk_(clk), us_(us) {}
  const char *name() const override { return "MAX7219"; }
  void begin() override {
    pinMode(din_, OUTPUT); pinMode(cs_, OUTPUT); pinMode(clk_, OUTPUT);
    digitalWrite(cs_, HIGH); digitalWrite(clk_, LOW);
    reg(0x0F, 0x00);  // display test off
    reg(0x0C, 0x01);  // wake up
    reg(0x0B, 0x07);  // scan all 8 digits
    reg(0x09, 0x00);  // no BCD decode: we send raw segments
    setBrightness(4);
    clear();
  }
  void setBrightness(uint8_t level) override { reg(0x0A, (uint8_t)((level > 7 ? 7 : level) * 2 + 1)); }
  void writeRaw(const uint8_t *segs, int n) override {
    for (int i = 0; i < 8; i++) {
      uint8_t s = i < n ? segs[i] : 0;
      // MAX7219 bit order is DP A B C D E F G (bit 7 down to bit 0)
      uint8_t m = (s & 0x80) | ((s & 0x01) << 6) | ((s & 0x02) << 4) | ((s & 0x04) << 2) |
                  (s & 0x08) | ((s & 0x10) >> 2) | ((s & 0x20) >> 4) | ((s & 0x40) >> 6);
      // Digit registers 1..8. On most 8-digit boards register 1 is the RIGHT digit.
      reg((uint8_t)(8 - i), m);
    }
  }

private:
  void bit(bool b) {
    digitalWrite(din_, b ? HIGH : LOW);
    delayMicroseconds(us_);
    digitalWrite(clk_, HIGH);
    delayMicroseconds(us_);
    digitalWrite(clk_, LOW);
  }
  void reg(uint8_t r, uint8_t v) {
    digitalWrite(cs_, LOW);
    for (int i = 7; i >= 0; i--) bit((r >> i) & 1);
    for (int i = 7; i >= 0; i--) bit((v >> i) & 1);
    delayMicroseconds(us_);
    digitalWrite(cs_, HIGH);
    delayMicroseconds(us_);
  }
  int din_, cs_, clk_, us_;
};

// ---------------------------------------------------------------- TM1638
// "LED & KEY" style boards: 8 digits, 8 LEDs, 8 buttons.
// LSB first, read on the rising clock edge, STB low during a command.
// Memory: digit i at address 2*i, LED i at address 2*i+1.
class Tm1638 : public SegDisplay {
public:
  Tm1638(int stb, int clk, int dio, int us) : stb_(stb), clk_(clk), dio_(dio), us_(us) {}
  const char *name() const override { return "TM1638"; }
  void begin() override {
    pinMode(stb_, OUTPUT); pinMode(clk_, OUTPUT); pinMode(dio_, OUTPUT);
    digitalWrite(stb_, HIGH); digitalWrite(clk_, HIGH); digitalWrite(dio_, HIGH);
    setBrightness(4);
    clear();
  }
  void setBrightness(uint8_t level) override {
    bright_ = level > 7 ? 7 : level;
    cmd(0x88 | bright_);  // display on + brightness
  }
  void writeRaw(const uint8_t *segs, int n) override {
    for (int i = 0; i < 8; i++) segs_[i] = i < n ? segs[i] : 0;
    flush();
  }
  void setLeds(uint8_t mask) override {
    if (mask == leds_) return;
    leds_ = mask;
    flush();
  }
  uint32_t readKeys() override {
    digitalWrite(stb_, LOW);
    delayMicroseconds(us_);
    writeByte(0x42);  // "read keys"
    pinMode(dio_, INPUT);  // let the chip drive DIO
    delayMicroseconds(us_ * 2);
    uint8_t b[4];
    for (int k = 0; k < 4; k++) {
      uint8_t v = 0;
      for (int i = 0; i < 8; i++) {
        digitalWrite(clk_, LOW);
        delayMicroseconds(us_);
        if (digitalRead(dio_)) v |= (1 << i);
        digitalWrite(clk_, HIGH);
        delayMicroseconds(us_);
      }
      b[k] = v;
    }
    pinMode(dio_, OUTPUT);
    digitalWrite(dio_, HIGH);
    digitalWrite(stb_, HIGH);
    // Keys 1-4 are bit 0 of bytes 0-3. Keys 5-8 are bit 4 of bytes 0-3.
    uint32_t keys = 0;
    for (int k = 0; k < 4; k++) {
      if (b[k] & 0x01) keys |= 1u << k;
      if (b[k] & 0x10) keys |= 1u << (k + 4);
    }
    return keys;
  }

private:
  void writeByte(uint8_t v) {
    for (int i = 0; i < 8; i++) {
      digitalWrite(clk_, LOW);
      digitalWrite(dio_, (v >> i) & 1 ? HIGH : LOW);
      delayMicroseconds(us_);
      digitalWrite(clk_, HIGH);
      delayMicroseconds(us_);
    }
  }
  void cmd(uint8_t c) {
    digitalWrite(stb_, LOW);
    delayMicroseconds(us_);
    writeByte(c);
    digitalWrite(stb_, HIGH);
    delayMicroseconds(us_);
  }
  void flush() {
    cmd(0x40);  // write, auto-increment address
    digitalWrite(stb_, LOW);
    delayMicroseconds(us_);
    writeByte(0xC0);  // start at address 0
    for (int i = 0; i < 8; i++) {
      writeByte(segs_[i]);
      writeByte((leds_ >> i) & 1);
    }
    digitalWrite(stb_, HIGH);
    delayMicroseconds(us_);
  }
  int stb_, clk_, dio_, us_;
  uint8_t segs_[8] = {0};
  uint8_t leds_ = 0, bright_ = 4;
};

// ---------------------------------------------------------------- TM1637
// Usually 4 or 6 digits. I2C-like but not real I2C: start, LSB first, ack, stop.
class Tm1637 : public SegDisplay {
public:
  Tm1637(int clk, int dio, int us) : clk_(clk), dio_(dio), us_(us) {}
  const char *name() const override { return "TM1637"; }
  int digits() const override { return 6; }
  void begin() override {
    pinMode(clk_, OUTPUT); pinMode(dio_, OUTPUT);
    digitalWrite(clk_, HIGH); digitalWrite(dio_, HIGH);
    setBrightness(4);
    clear();
  }
  void setBrightness(uint8_t level) override {
    bright_ = level > 7 ? 7 : level;
    start(); writeByte(0x88 | bright_); stop();
  }
  void writeRaw(const uint8_t *segs, int n) override {
    start(); writeByte(0x40); stop();  // write, auto-increment
    start(); writeByte(0xC0);
    for (int i = 0; i < 6; i++) writeByte(i < n ? segs[i] : 0);
    stop();
    start(); writeByte(0x88 | bright_); stop();
  }

private:
  void start() {
    digitalWrite(dio_, HIGH); digitalWrite(clk_, HIGH); delayMicroseconds(us_);
    digitalWrite(dio_, LOW); delayMicroseconds(us_);
    digitalWrite(clk_, LOW); delayMicroseconds(us_);
  }
  void stop() {
    digitalWrite(clk_, LOW); digitalWrite(dio_, LOW); delayMicroseconds(us_);
    digitalWrite(clk_, HIGH); delayMicroseconds(us_);
    digitalWrite(dio_, HIGH); delayMicroseconds(us_);
  }
  void writeByte(uint8_t v) {
    for (int i = 0; i < 8; i++) {
      digitalWrite(clk_, LOW);
      digitalWrite(dio_, (v >> i) & 1 ? HIGH : LOW);
      delayMicroseconds(us_);
      digitalWrite(clk_, HIGH);
      delayMicroseconds(us_);
    }
    // ack clock: the chip pulls DIO low
    digitalWrite(clk_, LOW);
    pinMode(dio_, INPUT);
    delayMicroseconds(us_);
    digitalWrite(clk_, HIGH);
    delayMicroseconds(us_);
    digitalWrite(clk_, LOW);
    pinMode(dio_, OUTPUT);
  }
  int clk_, dio_, us_;
  uint8_t bright_ = 4;
};

SegDisplay *makeDisplay(int chip, int d1, int d2, int d3, int bitUs) {
  switch (chip) {
    case 2: return new Tm1638(d1, d2, d3, bitUs);  // STB, CLK, DIO
    case 3: return new Tm1637(d1, d2, bitUs);      // CLK, DIO
    default: return new Max7219(d1, d2, d3, bitUs);  // DIN, CS, CLK
  }
}
