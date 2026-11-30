#pragma once
#include <Arduino.h>

// ---------------------------------------------------------------- Pads
// 4 switches, active LOW (pressed = 0 V), 10k pull-ups on the board.
// A press counts the instant the pin goes LOW (no waiting = no lag).
// After any change we ignore that pad for a few ms, which hides switch bounce.
struct PadEdge {
  uint8_t pad;
  bool down;
};

class Pads {
public:
  void begin(const int pins[4], uint32_t lockoutMs);
  int poll(uint32_t nowMs, PadEdge *out);  // writes up to 4 edges, returns how many
  bool isDown(int i) const { return state_[i]; }
  int rawLevel(int i) const { return digitalRead(pins_[i]); }

private:
  int pins_[4] = {-1, -1, -1, -1};
  bool state_[4] = {false, false, false, false};
  uint32_t lastEdge_[4] = {0, 0, 0, 0};
  uint32_t lockout_ = 8;
};

// ---------------------------------------------------------------- Encoder
// A and B are two switches that open and close a quarter step apart.
// Which one changes first tells you the direction. An interrupt fires on
// every change and a lookup table turns (old state, new state) into +1 / -1.
// The push switch is polled and debounced.
class Encoder {
public:
  void begin(int pinA, int pinB, int pinSw, int stepsPerDetent, bool reverse);
  int readDetents();            // clicks since the last call, + = clockwise
  int32_t rawCount() const { return count_; }
  void pollButton(uint32_t nowMs);
  bool button() const { return btn_; }

private:
  static void IRAM_ATTR isr();
  static volatile int32_t count_;
  static volatile uint8_t prev_;
  static int pinA_, pinB_;
  int32_t reported_ = 0;
  int steps_ = 4;
  bool reverse_ = false;
  int sw_ = -1;
  bool btn_ = false;
  uint32_t btnEdge_ = 0;
};

// ---------------------------------------------------------------- Pots
// Two pots on the ESP32's ADC. The ADC is noisy, so readings are smoothed.
// The very ends of the ADC range are mushy, so a little is trimmed off each
// end to make sure 0% and 100% are both reachable.
class Pots {
public:
  void begin(int pinFilter, int pinVolume);
  void poll();                 // call every ~10 ms
  float filter() const;        // -1..1, 0 at the middle
  float volume() const;        // 0..1
  float norm(int i) const;     // 0..1 for pot i (0 = FILTER, 1 = VOLUME)
  int raw(int i) const { return raw_[i]; }

private:
  int pins_[2] = {-1, -1};
  int raw_[2] = {0, 0};
  float ema_[2] = {2048.f, 2048.f};
  bool first_ = true;
};
