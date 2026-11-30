#include "Inputs.h"

// ---------------------------------------------------------------- Pads
void Pads::begin(const int pins[4], uint32_t lockoutMs) {
  lockout_ = lockoutMs;
  for (int i = 0; i < 4; i++) {
    pins_[i] = pins[i];
    pinMode(pins_[i], INPUT);  // the board has the pull-ups (34 and 35 can't do their own)
    state_[i] = digitalRead(pins_[i]) == LOW;
  }
}

int Pads::poll(uint32_t nowMs, PadEdge *out) {
  int n = 0;
  for (int i = 0; i < 4; i++) {
    bool down = digitalRead(pins_[i]) == LOW;
    if (down != state_[i] && nowMs - lastEdge_[i] >= lockout_) {
      state_[i] = down;
      lastEdge_[i] = nowMs;
      out[n++] = {(uint8_t)i, down};
    }
  }
  return n;
}

// ---------------------------------------------------------------- Encoder
volatile int32_t Encoder::count_ = 0;
volatile uint8_t Encoder::prev_ = 0;
int Encoder::pinA_ = -1;
int Encoder::pinB_ = -1;

// index = (old AB << 2) | new AB. Gray code 00 -> 01 -> 11 -> 10 counts up.
static const int8_t kQuad[16] = {0, 1, -1, 0, -1, 0, 0, 1, 1, 0, 0, -1, 0, -1, 1, 0};

void IRAM_ATTR Encoder::isr() {
  uint8_t now = (uint8_t)((digitalRead(pinA_) << 1) | digitalRead(pinB_));
  count_ += kQuad[(prev_ << 2) | now];
  prev_ = now;
}

void Encoder::begin(int pinA, int pinB, int pinSw, int stepsPerDetent, bool reverse) {
  pinA_ = pinA;
  pinB_ = pinB;
  sw_ = pinSw;
  steps_ = stepsPerDetent < 1 ? 1 : stepsPerDetent;
  reverse_ = reverse;
  pinMode(pinA_, INPUT);  // 10k pull-ups on the board
  pinMode(pinB_, INPUT);
  pinMode(sw_, INPUT);
  prev_ = (uint8_t)((digitalRead(pinA_) << 1) | digitalRead(pinB_));
  attachInterrupt(digitalPinToInterrupt(pinA_), isr, CHANGE);
  attachInterrupt(digitalPinToInterrupt(pinB_), isr, CHANGE);
}

int Encoder::readDetents() {
  int32_t delta = count_ - reported_;
  int clicks = delta / steps_;  // whole clicks only; leftovers wait for next time
  reported_ += clicks * steps_;
  return reverse_ ? -clicks : clicks;
}

void Encoder::pollButton(uint32_t nowMs) {
  bool down = digitalRead(sw_) == LOW;
  if (down != btn_ && nowMs - btnEdge_ >= 15) {
    btn_ = down;
    btnEdge_ = nowMs;
  }
}

// ---------------------------------------------------------------- Pots
namespace {
constexpr float kLow = 120.f;    // ADC reading that counts as 0%
constexpr float kHigh = 3970.f;  // ADC reading that counts as 100%
constexpr float kSmooth = 0.15f; // lower = smoother but slower
}  // namespace

void Pots::begin(int pinFilter, int pinVolume) {
  pins_[0] = pinFilter;
  pins_[1] = pinVolume;
  analogReadResolution(12);  // 0..4095
  analogSetPinAttenuation(pins_[0], ADC_11db);  // full 0-3.3 V range
  analogSetPinAttenuation(pins_[1], ADC_11db);
  first_ = true;
  poll();
}

void Pots::poll() {
  for (int i = 0; i < 2; i++) {
    raw_[i] = analogRead(pins_[i]);
    if (first_) ema_[i] = (float)raw_[i];
    else ema_[i] += kSmooth * ((float)raw_[i] - ema_[i]);
  }
  first_ = false;
}

float Pots::norm(int i) const {
  float v = (ema_[i] - kLow) / (kHigh - kLow);
  return v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
}

float Pots::filter() const { return norm(0) * 2.f - 1.f; }
float Pots::volume() const { return norm(1); }
