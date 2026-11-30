#pragma once
// Rev C pin map. Same on the breadboard and on the PCB.
// See hardware/wiring/WIRING_revC.pdf

// Pots (ADC1, input only)
constexpr int PIN_POT_FILTER = 36;  // VP
constexpr int PIN_POT_VOLUME = 39;  // VN

// Pads, active LOW, 10k pull-ups to 3V3 (34 and 35 have no internal pull-ups)
constexpr int PIN_PADS[4] = {34, 35, 32, 33};

// TEMPO encoder, 10k pull-ups to 3V3
constexpr int PIN_ENC_A = 25;
constexpr int PIN_ENC_B = 26;
constexpr int PIN_ENC_SW = 27;

// I2S to the PCM5102A
constexpr int PIN_I2S_BCK = 18;
constexpr int PIN_I2S_LRCK = 19;
constexpr int PIN_I2S_DIN = 23;

// LCD backpack through level shifters Q1 and Q2
constexpr int PIN_LCD_SDA = 21;
constexpr int PIN_LCD_SCL = 22;

// 8-digit display through level shifters Q3, Q4 and Q5
constexpr int PIN_DISP_D1 = 14;
constexpr int PIN_DISP_D2 = 13;
constexpr int PIN_DISP_D3 = 5;

// 74HC595 for the 8 step LEDs
constexpr int PIN_SR_DATA = 16;
constexpr int PIN_SR_CLK = 17;
constexpr int PIN_SR_LATCH = 4;
constexpr int PIN_SR_OE = 15;  // active LOW, R19 holds it HIGH (LEDs off) at boot
