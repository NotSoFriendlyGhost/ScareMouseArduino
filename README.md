# ScareMouse Arduino

Firmware for ScareMouse, a system that plays a sound for a mouse and measures how strongly it startles. I built it for tinnitus research with Professor Wei-Ming Yu at Loyola University Chicago.

The Arduino reads the load cell under the mouse, draws the reading on a small screen and sends it over USB. The sound, the live graph and the spreadsheets are handled by the companion project, [ScareMousePi](https://github.com/NotSoFriendlyGhost/ScareMousePi).

## Hardware

- Arduino Uno
- Load cell and HX711 amplifier
- SSD1306 OLED screen, 128 x 64, I2C address `0x3C` (optional)
- Push button with a pull-down resistor

| Part | Pin | Arduino |
|---|---|---|
| HX711 | DT (data) | 2 |
| HX711 | SCK (clock) | 3 |
| Button | Output, HIGH when pressed | 8 |
| OLED | SDA | A4 |
| OLED | SCL | A5 |

The pins are set at the top of [`src/main.cpp`](src/main.cpp).

## Build and upload

With [PlatformIO](https://platformio.org/):

```sh
pio run                   # build
pio run --target upload   # upload to a connected Uno
pio device monitor        # watch the serial messages
```

## Calibration

`CALIBRATION_FACTOR` in `src/main.cpp` belongs to one particular load cell, so it has to be found again for any other.

1. Set the factor to `1`, upload, and start a trial with nothing on the load cell.
2. Place a known weight on it and note the reading.
3. Divide the reading by the weight. The result is the new factor.

Readings are in whatever unit the known weight was in.

## Serial messages

115200 baud, one message per line.

| Direction | Message | Meaning |
|---|---|---|
| To the Arduino | `S` | Set the load cell to zero and start a trial |
| To the Arduino | `R` | Stop the trial |
| From the Arduino | `READY` | The Arduino has started up |
| From the Arduino | `START` | The trial has begun; its clock is at zero |
| From the Arduino | `1062,3.47` | Milliseconds since `START`, then the reading |
| From the Arduino | `STOP` | The trial has ended |
| From the Arduino | `ERROR,...` | Something is wrong, such as an unplugged load cell |

The button also starts and stops a trial, so the load cell can be checked without a computer.

## Sampling rate

The HX711 takes about 10 readings per second by default, or 80 with its RATE pin set high. A startle is brief, so 80 is the better choice where the board allows it. Redrawing the screen takes longer than the gap between readings at that speed, so leave the screen unplugged or some readings will be missed.

## Status

This is a research prototype. The firmware was reorganized in December 2026 and has not been tested on the hardware since. It needs the matching version of ScareMousePi. The earlier version is at commit [`4ef87ce`](https://github.com/NotSoFriendlyGhost/ScareMouseArduino/tree/4ef87ce).

We presented the project at IEEE EMBC 2024: Caspar Y. Chen, Alice C. Yen and Wei-Ming Yu, "Designing Open-Source Systems for Assessing Tinnitus Relief in Mouse Models." The Arduino code shown on that poster reads the load cell through an analog Wheatstone bridge shield, which can be sampled faster. This repository has the HX711 version.
