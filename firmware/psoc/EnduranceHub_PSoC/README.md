# EnduranceHub PSoC firmware

Firmware for the **PSoC 6 WiFi-BT Pioneer Kit (CY8CKIT-062-WiFi-BT)** that goes with the EnduranceHub Qt application.
The board shows today's readiness score on its RGB LED (same thresholds as the label of the readiness gauge in the app) and talks to the application over UART (through the USB cable).
The code is based on Infineon's *HAL: Hello World* example (same initialisation of the debug UART with retarget-io);
the protocol and LED logic are our own. The Infineon licence is in `LICENSE`.

## What it does

| Readiness score | RGB LED |
|---|---|
| below 55 | red (recovery needed) |
| 55 to 77 | orange (moderately ready; red fully on, green dimmed with PWM) |
| 78 or higher | green (highly ready) |
| nothing received yet | off |

The user button (SW2) sends a message to the application.

## Protocol

UART via KitProg3, 115200 baud, 8N1. Every message is one line. The board ends its lines with `\r\n`; it accepts `\r` or
`\n` as the end of a line. The protocol is implemented on the application side in `src/models/PsocProtocol.h` and is
covered by `tests/test_psocprotocol.cpp`.

| Direction | Message | Meaning |
|---|---|---|
| application to board | `READY:<score>` | readiness score 0-100; the LED shows the colour |
| board to application | `ACK:<score>` | the score was received (the board clamps it to 0-100) |
| board to application | `BTN` | the user button was pressed |
| board to application | `LOG:<text>` | message from the firmware (ignored by the application) |

`WORKOUT:...` and `RECOVERY:...` are reserved for the display screens and are answered with `LOG:niet-ondersteund` for now.

## Build and flash

1. Install ModusToolbox and open this folder as an application (*Import Existing Application*), or run `make build` in it.
2. Connect the board with the USB cable and program it (`make program`, or *Program* in the IDE).
3. Find the COM port of the board in Windows Device Manager.

Quick test without the application: open a terminal program on that port (115200 baud) and type `READY:30`, `READY:55`
and `READY:82` followed by Enter. The LED turns red, orange and green and the board answers `ACK:<score>`.
Close the terminal program before starting the application, because only one program can use the port at a time.

## Files

- `main.c`: the firmware (UART protocol, RGB LED, button)
- `Makefile`, `bsps/`, `libs/`, `deps/`: ModusToolbox project and board support package
- `mtb_shared/` and `build/` are downloaded or generated and are not in git
