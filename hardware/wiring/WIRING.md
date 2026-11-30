# ESP32 wiring, rev C

![ESP32 wiring diagram](esp32_wiring_revC.svg)

Every connection here matches the rev C PCB. Ref numbers like R9, Q1 and J7 match the silkscreen. The same wiring works on a breadboard. On a breadboard you add the on-board parts yourself, same values, same spots.

## ESP32 pins in use

Pins are counted from the antenna end. The 3V3 side starts with 3V3. The GND side starts with GND.

| Side | Pin | Printed label | GPIO | Goes to |
|---|---|---|---|---|
| 3V3 side | 1 | 3V3 | 3V3 | 3V3 rail |
| 3V3 side | 3 | VP 36 | GPIO36 | FILTER pot wiper |
| 3V3 side | 4 | VN 39 | GPIO39 | VOLUME pot wiper |
| 3V3 side | 5 | 34 | GPIO34 | PAD 1 |
| 3V3 side | 6 | 35 | GPIO35 | PAD 2 |
| 3V3 side | 7 | 32 | GPIO32 | PAD 3 |
| 3V3 side | 8 | 33 | GPIO33 | PAD 4 |
| 3V3 side | 9 | 25 | GPIO25 | encoder A |
| 3V3 side | 10 | 26 | GPIO26 | encoder B |
| 3V3 side | 11 | 27 | GPIO27 | encoder push |
| 3V3 side | 12 | 14 | GPIO14 | display D1 (via Q3) |
| 3V3 side | 14 | GND | GND | GND |
| 3V3 side | 15 | 13 | GPIO13 | display D2 (via Q4) |
| GND side | 1 | GND | GND | GND |
| GND side | 2 | 23 | GPIO23 | DAC DIN |
| GND side | 3 | 22 | GPIO22 | LCD SCL (via Q2) |
| GND side | 6 | 21 | GPIO21 | LCD SDA (via Q1) |
| GND side | 7 | GND | GND | GND |
| GND side | 8 | 19 | GPIO19 | DAC LCK |
| GND side | 9 | 18 | GPIO18 | DAC BCK |
| GND side | 10 | 5 | GPIO5 | display D3 (via Q5) |
| GND side | 11 | 17 | GPIO17 | 595 clock (pin 11) |
| GND side | 12 | 16 | GPIO16 | 595 data (pin 14) |
| GND side | 13 | 4 | GPIO4 | 595 latch (pin 12) |
| GND side | 16 | 15 | GPIO15 | 595 enable OE (pin 13) |
| 3V3 side | 16-20 | ? | | The one printed 5V feeds the 5V rail. On the PCB, bridge only the JP16-JP20 jumper next to it. |

Not used: EN, 12, TX, RX, 0, 2 and GND side pins 17-20. Leave them open. 0, 2 and 12 change how the board boots.

## Panel headers on the PCB

| Header | Pin | Signal | Wire it to |
|---|---|---|---|
| J1 FILTER pot | 1 | 3V3 | pot outer leg |
|  | 2 | wiper | pot middle leg |
|  | 3 | GND | pot other outer leg |
| J2 VOLUME pot | 1 | 3V3 | pot outer leg |
|  | 2 | wiper | pot middle leg |
|  | 3 | GND | pot other outer leg |
| J3 TEMPO encoder | 1 | A | encoder pin A |
|  | 2 | B | encoder pin B |
|  | 3 | SW | one push pin |
|  | 4 | GND | encoder middle pin C and the other push pin |
| J4 pads | 1-4 | PAD 1-4 | one leg of each MX switch |
|  | 5 | GND | the other leg of all 4 switches |
| J6 DAC | 1 | SCK | DAC SCK (tied to GND) |
|  | 2 | BCK | DAC BCK |
|  | 3 | DIN | DAC DIN |
|  | 4 | LCK | DAC LCK |
|  | 5 | GND | DAC GND |
|  | 6 | 5V | DAC VIN |
| J7 LCD | 1 | GND | backpack GND |
|  | 2 | 5V | backpack VCC |
|  | 3 | SDA | backpack SDA |
|  | 4 | SCL | backpack SCL |
| J8 display | 1 | DISP VCC | display VCC |
|  | 2 | GND | display GND |
|  | 3 | D1 | MAX7219 DIN / TM1638 STB / TM1637 CLK |
|  | 4 | D2 | MAX7219 CS / TM1638 CLK / TM1637 DIO |
|  | 5 | D3 | MAX7219 CLK / TM1638 DIO / TM1637 not used |
| J9 LEDs | 1-8 | LED 1-8 | long leg of LED 1-8 |
|  | 9 | GND | all 8 short legs |

## Parts on the board

| Ref | Part | Job |
|---|---|---|
| U1 | Freenove ESP32 WROOM-32E | the brain, plugs into the socket |
| U2 | 74HC595 | drives the 8 step LEDs from 3 pins |
| Q1-Q5 | 2N7000 | level shifters, 3V3 ESP32 side to 5V parts |
| R1-R8 | 330 ohm | LED current limit |
| R9, R11, R13, R15, R17 | 5.1k | shifter pull-ups, 3V3 side |
| R10, R12 | 5.1k | shifter pull-ups, LCD 5V side |
| R14, R16, R18 | 5.1k | shifter pull-ups, display side (DISP VCC) |
| R19 | 10k | holds 595 OE high so the LEDs stay off while it boots |
| R20-R22 | 10k | encoder pull-ups |
| R23-R26 | 10k | pad pull-ups (34 and 35 have none built in) |
| C1 | 100µF | 5V bulk, soaks up spikes |
| C2 | 100nF | 5V bypass |
| C3, C4 | 100nF | 3V3 bypass |
| C5, C6 | 100nF | smooths the pot readings |
| JP1 / JP2 | solder jumper | display power: bridge ONE. JP1 = 5V (MAX7219), JP2 = 3V3 |
| JP16-JP20 | solder jumper | 5V pin select: bridge only the one next to the pin printed 5V |

## Rules

- Every GND ties together.
- Never put 5V on a GPIO. The LCD and display only talk through Q1-Q5.
- 34, 35, 36 and 39 are input only.
- 2N7000: flat face toward you, legs down = S G D. S to the ESP32 side, D to the 5V side, G to 3V3.
- DAC silent? Check the 4 solder pads on its back: 1 = L, 2 = L, 3 = H, 4 = L.
- Breadboard: build one block at a time and test it with its own sketch before the next.
