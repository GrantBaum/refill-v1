// refill Snare Roll FX: main firmware
//
// How it's split up:
//   audio task  (core 0, top priority)  renders sound 64 samples at a time and owns the engine
//   input task  (core 1, priority 3)    reads pads, encoder and pots every 1 ms
//   loop()      (core 1, priority 1)    updates the LEDs, the LCD and the 8-digit display
//
// The input task never touches the engine directly. It sends events through a
// FreeRTOS queue. The audio task applies them between blocks. So only one core
// ever changes the engine, and slow screen updates can't delay a pad press.
//
// Controls
//   hold a pad            roll at that pad's rate: 1/4, 1/8, 1/16, 1/32
//   turn TEMPO            BPM +-0.1 per click (spin fast for +-1)
//   tap TEMPO             tap tempo. Every tap also lines up the beat.
//                         The first tap after a 2 s pause is beat 1 of the bar.
//   hold TEMPO + turn     nudge the beat a few ms later / earlier
//   hold TEMPO ~1 s       metronome click on/off (cue it to check sync)
//   FILTER                left = low-pass, right = high-pass, middle = off
//   VOLUME                roll volume
#include <Arduino.h>
#include <cmath>
#include "AudioEngine.h"
#include "AudioOut.h"
#include "Inputs.h"
#include "Lcd1604.h"
#include "SegDisplay.h"
#include "ShiftLeds.h"
#include "config.h"
#include "pins.h"

#define DBG(...) do { if (DEBUG_PRINTS) Serial.printf(__VA_ARGS__); } while (0)

static AudioEngine engine(SAMPLE_RATE, LATENCY_FRAMES);
static AudioOut audio;
static Lcd1604 lcd;
static SegDisplay *disp = nullptr;
static ShiftLeds leds;
static Pads pads;
static Encoder enc;
static Pots pots;

static QueueHandle_t events;
static portMUX_TYPE statusMux = portMUX_INITIALIZER_UNLOCKED;
static EngineStatus shared = {};
static volatile float gFilter = 0.f;
static volatile float gVolume = 0.8f;
static bool lcdOk = false;

static EngineStatus readStatus() {
  portENTER_CRITICAL(&statusMux);
  EngineStatus s = shared;
  portEXIT_CRITICAL(&statusMux);
  return s;
}

// The sample you're hearing right now (rendering runs LATENCY_FRAMES ahead).
static int64_t heardNow() { return readStatus().sample - LATENCY_FRAMES; }

static void send(EngineEvent::Type t, int pad, int64_t sample, float value) {
  EngineEvent e;
  e.type = t;
  e.pad = (int8_t)pad;
  e.sample = sample;
  e.value = value;
  xQueueSend(events, &e, 0);
}

// ---------------------------------------------------------------- audio task
static void audioTask(void *) {
  float buf[AUDIO_BLOCK];
  for (;;) {
    EngineEvent e;
    while (xQueueReceive(events, &e, 0) == pdTRUE) engine.handle(e);
    engine.setFilter(gFilter);
    engine.setVolume(gVolume);
    engine.render(buf, AUDIO_BLOCK);
    EngineStatus s = engine.status();
    portENTER_CRITICAL(&statusMux);
    shared = s;
    portEXIT_CRITICAL(&statusMux);
    audio.write(buf, AUDIO_BLOCK);  // waits for room in the DMA buffer
  }
}

// ---------------------------------------------------------------- input task
static void inputTask(void *) {
  uint32_t lastPots = 0, lastTurn = 0, downAt = 0;
  bool held = false, turnedWhileHeld = false, longDone = false;
  int64_t downSample = 0;

  for (;;) {
    uint32_t now = millis();

    PadEdge edges[4];
    int n = pads.poll(now, edges);
    for (int i = 0; i < n; i++) {
      send(edges[i].down ? EngineEvent::PadDown : EngineEvent::PadUp, edges[i].pad, heardNow(), 0.f);
      DBG("pad %d %s\n", edges[i].pad + 1, edges[i].down ? "down" : "up");
    }

    int clicks = enc.readDetents();
    if (clicks != 0) {
      if (held) {
        send(EngineEvent::Nudge, 0, 0, clicks * NUDGE_MS_PER_CLICK);
        turnedWhileHeld = true;
        DBG("nudge %+.1f ms\n", clicks * NUDGE_MS_PER_CLICK);
      } else {
        float step = (now - lastTurn < FAST_TURN_MS) ? BPM_STEP_FAST : BPM_STEP_SLOW;
        send(EngineEvent::AddBpm, 0, 0, clicks * step);
        lastTurn = now;
      }
    }

    bool was = held;
    enc.pollButton(now);
    held = enc.button();
    if (held && !was) {
      downAt = now;
      downSample = heardNow();  // a tap counts from the moment you press, not release
      turnedWhileHeld = false;
      longDone = false;
    }
    if (held && !turnedWhileHeld && !longDone && now - downAt >= LONG_PRESS_MS) {
      send(EngineEvent::ToggleClick, 0, 0, 0.f);
      longDone = true;
      DBG("click toggled\n");
    }
    if (!held && was && !turnedWhileHeld && !longDone) {
      send(EngineEvent::Tap, 0, downSample, 0.f);
      DBG("tap\n");
    }

    if (now - lastPots >= 10) {
      lastPots = now;
      pots.poll();
      gFilter = pots.filter();
      gVolume = pots.volume();
    }
    vTaskDelay(1);  // 1 ms
  }
}

// ---------------------------------------------------------------- screens
static void filterText(float f, char *out, size_t len) {
  float a = std::fabs(f);
  if (a < 0.06f) snprintf(out, len, "FLT --");
  else snprintf(out, len, "%s %3d%%", f < 0 ? "LP" : "HP", (int)std::lround(a * 100));
}

static void updateLcd(const EngineStatus &s) {
  static char prev[LCD_ROWS][LCD_COLS + 1];
  char rows[LCD_ROWS][LCD_COLS + 1];
  char flt[12];
  int beatInBar = (((int)std::floor(s.beat)) % 4 + 4) % 4 + 1;
  filterText(s.filter, flt, sizeof flt);
  snprintf(rows[0], LCD_COLS + 1, "%s", s.click ? "refill    CLICK" : "refill  SNARE FX");
  snprintf(rows[1], LCD_COLS + 1, "BPM %6.2f beat%d", s.bpm, beatInBar);
  snprintf(rows[2], LCD_COLS + 1, "ROLL %-4s %s", rateName(s.rate), s.rolling ? "LIVE" : "");
  snprintf(rows[3], LCD_COLS + 1, "%-7s VOL%3d%%", flt, (int)std::lround(s.volume * 100));
  for (int r = 0; r < LCD_ROWS; r++) {
    if (strcmp(rows[r], prev[r]) != 0) {
      lcd.printRow(r, rows[r]);
      strcpy(prev[r], rows[r]);
    }
  }
}

// ---------------------------------------------------------------- setup
void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\nrefill Snare Roll FX");

  leds.begin(PIN_SR_DATA, PIN_SR_CLK, PIN_SR_LATCH, PIN_SR_OE);

  lcdOk = lcd.begin(PIN_LCD_SDA, PIN_LCD_SCL, LCD_ADDR, LCD_COLS, LCD_ROWS);
  if (lcdOk) {
    Serial.printf("LCD found at 0x%02X\n", lcd.address());
    lcd.printRow(0, "refill  SNARE FX");
    lcd.printRow(1, "hold a pad");
    lcd.printRow(2, "to roll");
  } else {
    Serial.println("LCD not found. Run test t06_i2c_scan. Carrying on without it.");
  }

  disp = makeDisplay(DISPLAY_CHIP, PIN_DISP_D1, PIN_DISP_D2, PIN_DISP_D3, DISPLAY_BIT_US);
  disp->reverse = DISPLAY_REVERSE;
  disp->begin();
  disp->showText("rEFiLL");
  Serial.printf("8-digit display: %s\n", disp->name());

  pads.begin(PIN_PADS, PAD_LOCKOUT_MS);
  enc.begin(PIN_ENC_A, PIN_ENC_B, PIN_ENC_SW, ENC_STEPS_PER_DETENT, ENC_REVERSE);
  pots.begin(PIN_POT_FILTER, PIN_POT_VOLUME);
  gFilter = pots.filter();
  gVolume = pots.volume();

  if (!audio.begin(PIN_I2S_BCK, PIN_I2S_LRCK, PIN_I2S_DIN, SAMPLE_RATE, DMA_BUFFERS, DMA_BUFFER_LEN,
                   AUDIO_SWAP_LR)) {
    Serial.println("I2S failed to start");
  }

  events = xQueueCreate(32, sizeof(EngineEvent));
  shared = engine.status();
  xTaskCreatePinnedToCore(audioTask, "audio", 6144, nullptr, 5, nullptr, 0);
  xTaskCreatePinnedToCore(inputTask, "input", 4096, nullptr, 3, nullptr, 1);

  delay(700);  // let the splash show
  if (lcdOk) lcd.clear();
  Serial.println("ready");
}

// ---------------------------------------------------------------- loop
void loop() {
  static uint32_t lastScreens = 0, lastHits = 0, flashUntil = 0, lastPrint = 0;
  static char prevSeg[16] = "";
  uint32_t now = millis();
  EngineStatus s = readStatus();

  // Step LEDs: one LED per 1/8 note across the bar. All flash on roll hits.
  if (s.hits != lastHits) {
    lastHits = s.hits;
    flashUntil = now + 25;
  }
  int step = (((int)std::floor(s.beat * 2.0)) % 8 + 8) % 8;
  uint8_t mask = (uint8_t)(1u << step);
  if (s.rolling && (int32_t)(flashUntil - now) > 0) mask = 0xFF;
  leds.show(mask);
  disp->setLeds(mask);  // TM1638 boards have their own 8 LEDs. Others ignore this.

  if (now - lastScreens >= 100) {
    lastScreens = now;
    int beatInBar = (((int)std::floor(s.beat)) % 4 + 4) % 4 + 1;
    char seg[16];
    snprintf(seg, sizeof seg, "%6.2f  %d", s.bpm, beatInBar);  // "128.00  3"
    if (strcmp(seg, prevSeg) != 0) {
      disp->showText(seg);
      strcpy(prevSeg, seg);
    }
    if (lcdOk) updateLcd(s);
  }

  if (DEBUG_PRINTS && now - lastPrint >= 2000) {
    lastPrint = now;
    Serial.printf("bpm %.2f  beat %.2f  rate %s%s  filter %+.2f  vol %.2f%s\n", s.bpm, s.beat,
                  rateName(s.rate), s.rolling ? " LIVE" : "", s.filter, s.volume, s.click ? "  click" : "");
  }
  vTaskDelay(2);
}
