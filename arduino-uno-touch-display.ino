/*
 * Hello World for an Arduino Uno with a 2.4" 8-bit parallel TFT touch shield.
 *
 * The shield uses D2-D9 for data and A0-A4 for control, so the hardware
 * UART (D0/D1) stays free for the USB serial link.
 */

#include <MCUFRIEND_kbv.h>

const uint32_t SERIAL_BAUD = 115200;

// RGB565 colours
const uint16_t COLOR_BLACK = 0x0000;
const uint16_t COLOR_WHITE = 0xFFFF;
const uint16_t COLOR_GREEN = 0x07E0;

MCUFRIEND_kbv tft;

// Draws one line of text centred horizontally at the given height.
void printCentered(const __FlashStringHelper *text, int16_t y,
                   uint8_t size, uint16_t color) {
  int16_t x1, y1;
  uint16_t width, height;

  tft.setTextSize(size);
  tft.setTextColor(color);
  tft.getTextBounds(text, 0, y, &x1, &y1, &width, &height);
  tft.setCursor((tft.width() - (int16_t)width) / 2, y);
  tft.print(text);
}

void setup() {
  Serial.begin(SERIAL_BAUD);

  uint16_t id = tft.readID();
  Serial.print(F("TFT controller ID: 0x"));
  Serial.println(id, HEX);

  // Some shields cannot be read back. ILI9341 is the usual 2.4" controller.
  if (id == 0x0000 || id == 0xFFFF || id == 0xD3D3) {
    id = 0x9341;
    Serial.println(F("ID unreadable, assuming 0x9341"));
  }

  tft.begin(id);
  tft.setRotation(3);  // landscape, 320x240
  tft.fillScreen(COLOR_BLACK);

  printCentered(F("Hello, World!"), 100, 3, COLOR_WHITE);
  printCentered(F("Arduino Uno"), 140, 2, COLOR_GREEN);

  Serial.println(F("Ready"));
}

void loop() {
}
