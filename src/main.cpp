// ScareMouse firmware for the Arduino Uno.
//
// Reads a load cell through an HX711 amplifier, draws the reading on a small
// OLED screen and sends it over USB to the ScareMousePi interface.
// The serial messages are described in README.md.

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Arduino.h>
#include <HX711.h>
#include <Wire.h>

// Wiring
const uint8_t LOAD_CELL_DATA_PIN = 2;
const uint8_t LOAD_CELL_CLOCK_PIN = 3;
const uint8_t BUTTON_PIN = 8;  // Reads HIGH while pressed; needs a pull-down resistor
const uint8_t SCREEN_ADDRESS = 0x3C;

// Raw HX711 counts per unit of weight. Find it again for every load cell:
// see "Calibration" in README.md.
const float CALIBRATION_FACTOR = 452.17;

const unsigned long BAUD_RATE = 115200;
const unsigned long LOAD_CELL_TIMEOUT_MS = 1000;
const unsigned long DEBOUNCE_MS = 50;

const int SCREEN_WIDTH = 128;
const int SCREEN_HEIGHT = 64;
const int GRAPH_BOTTOM = 47;  // The rows below this hold the status text
const int GRAPH_ZERO = 32;    // Height of a zero reading; one pixel per unit

HX711 loadCell;
Adafruit_SSD1306 screen(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

bool screenFound = false;
bool collecting = false;
unsigned long trialStart = 0;
int graphX = 0;
int previousY = GRAPH_ZERO;

void showMessage(const __FlashStringHelper *message) {
  if (!screenFound) return;
  screen.clearDisplay();
  screen.setCursor(0, 10);
  screen.println(message);
  screen.display();
}

void clearGraph() {
  graphX = 0;
  if (!screenFound) return;
  screen.clearDisplay();
  screen.setCursor(0, 55);
  screen.print(F("Collecting..."));
}

void drawReading(float reading) {
  if (!screenFound) return;
  if (graphX >= SCREEN_WIDTH) clearGraph();

  // Limit the reading before converting it, so a huge one cannot overflow an int.
  int y = GRAPH_ZERO - (int)constrain(reading, -100.0f, 100.0f);
  y = constrain(y, 0, GRAPH_BOTTOM);
  if (graphX == 0) {
    screen.drawPixel(graphX, y, SSD1306_WHITE);
  } else {
    screen.drawLine(graphX - 1, previousY, graphX, y, SSD1306_WHITE);
  }
  screen.display();
  previousY = y;
  graphX++;
}

void startTrial() {
  if (!loadCell.wait_ready_timeout(LOAD_CELL_TIMEOUT_MS)) {
    Serial.println(F("ERROR,Load cell not found"));
    showMessage(F("Load cell not found. Check the wiring."));
    return;
  }
  showMessage(F("Setting zero..."));
  loadCell.tare();
  clearGraph();
  collecting = true;
  trialStart = millis();
  Serial.println(F("START"));
}

void stopTrial() {
  collecting = false;
  Serial.println(F("STOP"));
  showMessage(F("Done. Press the button to start again."));
}

// True once for each press, however long the button is held.
bool buttonPressed() {
  static bool wasDown = false;
  static unsigned long lastChange = 0;

  bool isDown = digitalRead(BUTTON_PIN) == HIGH;
  if (isDown == wasDown || millis() - lastChange < DEBOUNCE_MS) return false;
  wasDown = isDown;
  lastChange = millis();
  return isDown;
}

void setup() {
  Serial.begin(BAUD_RATE);
  pinMode(BUTTON_PIN, INPUT);
  loadCell.begin(LOAD_CELL_DATA_PIN, LOAD_CELL_CLOCK_PIN);
  loadCell.set_scale(CALIBRATION_FACTOR);

  screenFound = screen.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS);
  if (screenFound) {
    screen.setTextSize(1);
    screen.setTextColor(SSD1306_WHITE);
  }
  showMessage(F("Welcome to ScareMouse! Press the button to start."));
  Serial.println(F("READY"));
}

void loop() {
  int command = Serial.read();  // -1 when nothing has arrived
  bool pressed = buttonPressed();

  if (command == 'S' || (pressed && !collecting)) {
    startTrial();
  } else if (collecting && (command == 'R' || pressed)) {
    stopTrial();
  }

  // The HX711 sets the pace. Reading only when it has something new keeps the
  // button and the serial port responsive in between.
  if (collecting && loadCell.is_ready()) {
    unsigned long elapsed = millis() - trialStart;
    float reading = loadCell.get_units();
    Serial.print(elapsed);
    Serial.print(',');
    Serial.println(reading, 2);
    drawReading(reading);
  }
}
