# arduino-uno-touch-display

A low-power secondary display that shows the status of jobs running on a PC,
built from an Arduino Uno and a 2.4" TFT touch shield.

The PC sends AT commands over USB serial; see [docs/protocol.md](docs/protocol.md).

- [x] Firmware: command parser and status board
- [ ] PC service and `status` command (Windows and Linux)
- [ ] Start the service automatically

The screen is in portrait, meant to stand with the USB cable hanging down. If it
is upside down on your shield, change `ROTATION` in `ui.cpp` from 2 to 0.

Touch is not used yet.

## Hardware

- Arduino Uno
- 2.4" TFT touch shield, 8-bit parallel interface (not SPI)

## Libraries

Install through the Arduino Library Manager:

- MCUFRIEND_kbv
- Adafruit GFX Library
- Adafruit BusIO

## Build and upload

Replace `COM12` with your board's port (on Linux, often `/dev/ttyACM0`).

```sh
arduino-cli compile --fqbn arduino:avr:uno .
arduino-cli upload --fqbn arduino:avr:uno -p COM12 .
```

The Arduino IDE also works.

## Try it by hand

Open the serial monitor at **9600 baud** with a line ending enabled, then send:

```
AT+TIME="14:32"
AT+TASK=1,"api-build",RUN,45,720,"compiling"
AT+TASK=2,"db-backup",FAIL,-1,95,"disk full"
AT+TASK=3,"tests",DONE,100,200,"214 passed"
```

`NO LINK` appears 30 seconds after the last command.
