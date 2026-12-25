/*
 * PC job status board on an Arduino Uno with a 2.4" 8-bit parallel TFT shield.
 *
 * The PC sends AT commands over USB serial (see docs/protocol.md). The shield
 * uses D2-D9 and A0-A4, so the hardware UART (D0/D1) stays free for that link.
 */

#include "jobs.h"
#include "protocol.h"
#include "ui.h"

// Kept low on purpose: the Uno buffers only 64 received bytes, which at this
// speed is about 66 ms of data, enough to cover any single drawing step.
const uint32_t SERIAL_BAUD = 9600;

const uint32_t LINK_TIMEOUT_MS = 30000;
const uint32_t REFRESH_MS = 500;

Board board;

char line[96];
uint8_t lineLength = 0;
bool lineReady = false;
bool lineTooLong = false;
uint32_t lastRender = 0;

// Moves received bytes into the line buffer. Also called while drawing.
void pumpSerial() {
  while (!lineReady && Serial.available()) {
    char c = Serial.read();
    if (c == '\r' || c == '\n') {
      if (lineLength || lineTooLong) {
        line[lineLength] = '\0';
        lineReady = true;
      }
    } else if (lineLength < sizeof(line) - 1) {
      line[lineLength++] = c;
    } else {
      lineTooLong = true;
    }
  }
}

void render() {
  uiRender(board);
  lastRender = millis();
}

void processLine() {
  const __FlashStringHelper *error =
      lineTooLong ? F("line too long") : handleCommand(line, board);
  lineLength = 0;
  lineTooLong = false;
  lineReady = false;

  if (error) {
    Serial.print(F("+ERR:"));
    Serial.println(error);
    Serial.println(F("ERROR"));
    return;
  }

  board.lastRx = millis();
  board.linkSeen = board.linkUp = true;
  // Draw before replying: the PC waits for OK before sending the next command.
  render();
  Serial.println(F("OK"));
}

void setup() {
  Serial.begin(SERIAL_BAUD);
  uiBegin(pumpSerial);
  render();
  Serial.println(F("+READY"));  // tells the PC to (re)send its jobs
}

void loop() {
  pumpSerial();
  if (lineReady) processLine();

  if (board.linkUp && millis() - board.lastRx >= LINK_TIMEOUT_MS) {
    board.linkUp = false;
    // Freeze running timers at the moment the link was declared lost.
    board.lastRx += LINK_TIMEOUT_MS;
    render();
  }

  if (millis() - lastRender >= REFRESH_MS) render();
}
