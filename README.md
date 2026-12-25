# arduino-uno-touch-display

Display text sent over USB serial on an Arduino Uno with a 2.4" TFT touch shield.

Current step: the sketch shows "Hello, World!" on the screen. Displaying
received serial text is not implemented yet.

## Hardware

- Arduino Uno
- 2.4" TFT touch shield, 8-bit parallel interface (not SPI)

## Libraries

Install through the Arduino Library Manager:

- MCUFRIEND_kbv
- Adafruit GFX Library
- Adafruit BusIO

## Build and upload

Replace `COM12` with your board's port.

```sh
arduino-cli compile --fqbn arduino:avr:uno .
arduino-cli upload --fqbn arduino:avr:uno -p COM12 .
```

The Arduino IDE also works. The serial monitor runs at 115200 baud and prints
the display controller ID at startup.
