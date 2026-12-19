# Hardware mode — controlled ESP32 experiments

The virtual application does not require physical boards. This guide applies
only when two compatible classic ESP32 boards with the Step 9 firmware are
available. Full firmware compilation and physical tests remain pending.

## Components per pair

- Two classic ESP32-WROOM-32-compatible development boards and USB data cables.
- Optional per board: a 128×64 SSD1306 OLED, three LEDs with 220–330 Ω series
  resistors, push button, breadboard and jumper wires.
- Arduino IDE with ESP32 Arduino core 3.x, Adafruit GFX and Adafruit SSD1306
  libraries for the provided sketch.
- Windows laptop with the Qt application and appropriate USB serial drivers.

Verify your specific board pinout and 3.3 V power requirements before connecting
components. Disconnect power while wiring.

| Component (each board) | Connection |
| --- | --- |
| Green LED | GPIO25 → series resistor → anode; cathode to GND |
| Yellow LED | GPIO26 → series resistor → anode; cathode to GND |
| Red LED | GPIO27 → series resistor → anode; cathode to GND |
| Push button | GPIO32 to GND, internal pull-up, active-low |
| OLED SDA/SCL | GPIO21/GPIO22 |
| OLED address | 0x3C |
| OLED power | Compatible 3.3 V supply; GND to board GND |
| Board power and serial | USB data cable to laptop |

## Firmware and connection

1. Open `firmware/CognitiveRadioESP32/CognitiveRadioESP32.ino`; keep
   `radioframe.h` in the same sketch folder.
2. Back up any older working sketch. Choose the matching ESP32 board type and
   build with the stated ESP32 Arduino core.
3. Upload with `DEVICE_ROLE 'A'` to board A, and `DEVICE_ROLE 'B'` to board B.
4. Close any Arduino Serial Monitor before opening the Qt serial connections.
5. Open the Hardware tab and enable hardware mode. Refresh COM ports.
6. Select two distinct ports and connect each panel to the corresponding role.
7. Press Pair A and B and wait for firmware confirmation. Pairing is held in RAM
   and may need repeating after a board resets.
8. Send harmless test text from A to B and then B to A. Observe matching
   firmware RX and ACKED events. Test unplug/reconnect without changing the
   model database or confusing USB-open state with wireless-link state.

ESP-NOW is the device-to-device radio link; USB is the host-to-device command
and telemetry path. There is no router or internet dependency for this lab link.

## Serial protocol summary

The Step 9 protocol is version 1, newline-terminated CSV-like ASCII with
hex-encoded UTF-8 message bodies. It is not compatible with the earlier
legacy METRIC output. Lines and payloads are bounded; message body limit is
200 UTF-8 bytes.

| Direction | Examples / meaning |
| --- | --- |
| PC → firmware | `INFO`; `PAIR,<peer MAC>`; `SEND,<id>,<hex UTF-8 text>` |
| Firmware → PC | HELLO (role, station MAC, initialized state) |
| Firmware → PC | PAIR (pairing outcome), STAT (probe statistics and RSSI) |
| Firmware → PC | RX (incoming message), TX (ACKED/TIMEOUT/ERROR/BUSY/NOT_PAIRED) |
| Firmware → PC | ERR (firmware error) |

Actual station MAC addresses are exchanged locally by the GUI. Do not publish
real device identifiers or private message content in a repository.

The firmware reports physical link status and matched probe ACK counts. Missing
or stale data are not replaced with simulated readings. An application ACK
does not certify that a person saw the message.

## Scope and safety

The provided firmware operates on fixed Wi-Fi channel 1 with an unencrypted
peer link and periodic probes. It does not perform real spectrum sensing,
adaptive RF channel hopping, jammer generation, encryption or authentication.
Use only your own boards in an appropriate educational test environment.
The optional push button changes the display view; it does not deliberately
interfere with RF. Hardware telemetry remains separate from SQLite simulation
history. Physical hardware availability and validation are future work.
