// t07_lcd: the 16x4 LCD.
// Wire: same as t06 (run t06 first).
// Pass: 4 rows of text, each starting at the far left, nothing cut off or
//       shifted. A bar animates on row 4. The backlight blinks 3 times.
#include <Arduino.h>
#include "Lcd1604.h"
#include "config.h"
#include "pins.h"

static Lcd1604 lcd;
static bool ok = false;

// 5 custom characters: a bar that fills 1 to 5 pixel columns
static void makeBars() {
  for (int c = 0; c < 5; c++) {
    uint8_t px[8];
    uint8_t row = (uint8_t)(0x1F << (4 - c)) & 0x1F;
    for (int i = 0; i < 8; i++) px[i] = row;
    lcd.createChar((uint8_t)c, px);
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n=== t07_lcd ===");
  ok = lcd.begin(PIN_LCD_SDA, PIN_LCD_SCL, LCD_ADDR, LCD_COLS, LCD_ROWS);
  if (!ok) {
    Serial.println("No LCD backpack answered. Run t06_i2c_scan first.");
    return;
  }
  Serial.printf("LCD at 0x%02X\n", lcd.address());
  lcd.printRow(0, "ROW1 0123456789");
  lcd.printRow(1, "ROW2 abcdefghij");
  lcd.printRow(2, "ROW3 ABCDEFGHIJ");
  lcd.printRow(3, "ROW4 !?#%&*+-=<");
  Serial.println("Check: 4 rows, each starts at the far left, all 16 columns used.");
  Serial.println("Blank screen with the backlight on? Turn the contrast screw on the backpack.");
  delay(4000);
  for (int i = 0; i < 3; i++) {
    lcd.backlight(false); delay(300);
    lcd.backlight(true); delay(300);
  }
  makeBars();
  lcd.clear();
}

void loop() {
  if (!ok) { delay(1000); return; }
  static uint32_t n = 0;
  char line[17];
  lcd.printRow(0, "t07 LCD OK");
  snprintf(line, sizeof line, "addr 0x%02X", lcd.address());
  lcd.printRow(1, line);
  snprintf(line, sizeof line, "up %lu s", (unsigned long)(millis() / 1000));
  lcd.printRow(2, line);
  // Row 4: a bar 0..80 pixels wide using the custom characters
  int px = (int)(n % 81);
  lcd.setCursor(0, 3);
  for (int c = 0; c < 16; c++) {
    int fill = px - c * 5;
    if (fill >= 5) lcd.write(4);
    else if (fill > 0) lcd.write((uint8_t)(fill - 1));
    else lcd.write(' ');
  }
  n++;
  delay(40);
}
