# Cognitive Radio Control Center

**A C++/Qt desktop simulation and hardware-ready ESP32 communication testbed.**

![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C)
![Qt](https://img.shields.io/badge/Qt-6-41CD52)
![CMake](https://img.shields.io/badge/CMake-build-064F8C)
![SQLite](https://img.shields.io/badge/SQLite-3-003B57)
![ESP32](https://img.shields.io/badge/ESP32-hardware--ready-E7352C)
![Platform](https://img.shields.io/badge/Platform-Windows%20x64-0078D4)

Cognitive Radio Control Center is an electronics and telecommunication engineering
project that demonstrates adaptive communication concepts using two virtual
ESP32 devices. The application combines simulated link telemetry, channel
selection, embedded device states, bidirectional messaging, local history and an
automated test suite in a single desktop interface.

A separate Qt SerialPort interface and ESP32 firmware prepare the system for
future controlled hardware experiments. **No physical ESP32 is needed to run
simulation mode.**

> **Project scope:** The adaptive channel selection, RSSI, link quality and prediction
> in simulation mode are model outputs. The hardware firmware uses fixed Wi-Fi
> channel 1 and has not yet been validated on physical boards in this project.
> This is an educational prototype, not a certified RF or security product.

## Table of contents

- [Features](#features)
- [System architecture](#system-architecture)
- [Technology stack](#technology-stack)
- [Build and run](#build-and-run)
- [Validation results](#validation-results)
- [Hardware mode](#hardware-mode)
- [Windows distribution](#windows-distribution)
- [Repository structure](#repository-structure)
- [Limitations and roadmap](#limitations-and-roadmap)

## Features

| Module | Purpose |
| --- | --- |
| Dashboard | Monitor virtual transmitter/receiver, RSSI, PDR, PLR, packet counts and link status |
| Live Graphs | Visualize model telemetry over time |
| Messenger | Simulated bidirectional DATA/ACK messaging, CRC and retry handling |
| Channel Monitor | Observe synthetic quality on Wi-Fi channels 1–13 and adaptive virtual channel selection |
| Embedded Devices | Independent virtual GPIO, LED/OLED, power, finite-state-machine and recovery behaviour |
| Intelligent Analysis | Rolling link statistics and rule/statistical prediction, not a trained AI model |
| Reports | SQLite simulation sessions, communication history, events, CSV export and text summaries |
| Hardware | Two independent USB COM connections, protocol parsing and actual-device telemetry when boards are present |
| Validation | Offline checks, four automated simulation scenarios and exportable test results |

### Operating modes

- **Simulation (default):** Virtual devices and a software link model. Use all
  simulation features offline without physical radios.
- **Hardware:** Pause simulation, connect two compatible ESP32 boards through
  USB, and view separately sourced firmware telemetry and messages. Selecting
  simulation again closes the GUI's serial ports; the boards may still be powered
  and transmitting their own probes.

## System architecture

```mermaid
flowchart TD
    GUI["C++17 / Qt Widgets control center"] --> MODE{"Operating mode"}
    MODE --> SIM["Simulation"]
    MODE --> HW["Hardware"]
    SIM --> ENG["SimulationEngine"]
    ENG --> TX["Virtual ESP32 A"]
    ENG --> RX["Virtual ESP32 B"]
    TX <-->|"Modeled packet / ACK link"| RX
    CH["ChannelMonitor"] --> ENG
    ENG --> GR["Live graphs"]
    ENG --> AN["Statistical link analysis"]
    ENG --> DB["SQLite reports"]
    ENG --> VAL["Validation suite"]
    MSG["Virtual messenger"] --> DB
    HW --> PORT["Qt SerialPort / USB"]
    PORT --> A["ESP32 A firmware"]
    PORT --> B["ESP32 B firmware"]
    A <-->|"ESP-NOW fixed channel 1"| B
```

See [architecture and data flow](docs/ARCHITECTURE.md) for the module map,
counter definitions, and separation between simulated and real telemetry.

## Technology stack

| Layer | Technology |
| --- | --- |
| Desktop language | C++17 |
| User interface | Qt 6 Widgets and Qt Charts |
| Build | CMake and MinGW x64 (tested project kit: Qt 6.12.1) |
| Embedded modelling | Virtual ESP32 devices, GPIO and finite state machines |
| Persistence | Qt SQL / SQLite |
| Host-to-device link | Qt SerialPort, USB serial 115200 baud |
| Device-to-device firmware | ESP32 Arduino core 3.x, ESP-NOW |
| Validation | Portable C++ unit tests plus GUI-driven simulation scenarios |
| Distribution | Windows Release build and `windeployqt` |

## Build and run

### Requirements

- Windows x64, Qt Creator or CMake and a matching C++17 toolchain.
- Qt 6 with Widgets, Charts, Sql and SerialPort.
- QSQLITE plugin available in the selected Qt kit.
- The completed desktop source files at the repository root (including
  `CMakeLists.txt` and `main.cpp`).
- Optional: Arduino IDE and compatible ESP32 boards for firmware only.

### Qt Creator

1. Open the root `CMakeLists.txt` as a project.
2. Select Desktop Qt 6.12.1 MinGW 64-bit (or a compatible Qt 6 kit with all modules).
3. Configure, build, and run.
4. Open Dashboard, keep the virtual receiver powered on, and press **START**.
5. Use the other tabs to inspect telemetry, send test messages, view channel
   changes, and export reports.
6. Stop the simulator before running the Validation suite.

For terminal-only compilation, deployment, and clean-machine testing, see
[the build and deployment guide](docs/BUILD_AND_DEPLOY.md).

### Desktop preview

### Simulation Dashboard

![Dashboard](docs/assets/dashboard.png)

### Live Graphs

![Live Graphs](docs/assets/graphs.png)

### Wireless Messenger

![Messenger](docs/assets/messenger.png)

### Adaptive Channel Monitoring

![Channel Monitor](docs/assets/channels.png)

### Virtual Embedded Devices

![Embedded Devices](docs/assets/embedded-devices.png)

### Intelligent Link Analysis

![Analysis](docs/assets/analysis.png)

### SQLite Reports

![Reports](docs/assets/reports.png)

### ESP32 Hardware Interface

![Hardware](docs/assets/hardware.png)

### Automated Validation

![Validation](docs/assets/validation.png)

## Validation results

One completed run of the four-scenario virtual validation suite was observed
on 19 December 2026. Each scenario used 5 seconds of settling and 10 seconds of
measurement, with 20 observed probe attempts per measurement window.

| Scenario | Sent | Delivered | Lost | PDR | PLR | Mean modeled RSSI | Mean synthetic quality | Outcome |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Normal / near | 20 | 12 | 8 | 60% | 40% | -34.5 dBm | 77.3% | REVIEW |
| Degraded | 20 | 15 | 5 | 75% | 25% | -55.7 dBm | 76.7% | MEASURED |
| Receiver power off | 20 | 0 | 20 | 0% | 100% | N/A | 69.8% | PASS |
| Receiver recovery | 20 | 19 | 1 | 95% | 5% | -35.1 dBm | 90.2% | PASS |

- First successful observed probe after receiver power restoration: **1,623 ms**.
- Observed channels during recovery: **1 and 6**.
- Counter gaps / scenario mismatches: **0 / 0** in every scenario.
- Summary: **2 pass, 1 review, 1 measured, 0 incomplete**.
- Serial parser and in-memory SQLite checks displayed PASS.
- The normal-link PDR was below the example 80% target. Repeat controlled
  experiments before drawing conclusions about link improvements. A higher PDR
  in the degraded scenario of this single run does not prove a causal gain.

These are simulation measurements, not physical RF measurements. Recovery
time includes virtual boot/recovery and probe scheduling; it is not one-way
packet latency or RTT.

See [validation protocol and reproducibility](docs/VALIDATION.md) and the
[observed run CSV](tests/observed_simulation_run.csv).

### Portable unit tests

The GitHub Actions workflow compiles the packet counter and RF frame codec
unit tests using a C++17 compiler. It does **not** build the Qt GUI, simulate
the physical radio, or validate the Arduino firmware.

## Hardware mode

The [firmware directory](firmware/CognitiveRadioESP32/) contains the Step 9
ESP32 sketch and bounded packet codec. Use the two roles A and B on compatible
boards. Pair them from the Hardware tab after identification.

- Fixed Wi-Fi channel 1; no real adaptive hopping or spectrum sensing.
- Actual link RSSI and probe acknowledgement counts when boards are present.
- Unencrypted educational messages; do not transmit private data.
- Hardware readings remain separate from the simulated SQLite reports.
- Physical radio and full firmware validation are pending.

See the [wiring, setup and protocol guide](docs/HARDWARE.md).

## Windows distribution

Use a Release build and the same Qt/MinGW kit's `windeployqt` to collect the
runtime libraries and plugins. Include the complete deployment folder with
the executable, DLLs and platform/SQLite plugins.

The deployment succeeded on the author's laptop and the Release application
window was launched. A clean Windows computer without Qt installed still needs
a functional launch and regression test before distribution is advertised as
fully portable.

Use [Deploy-Windows.ps1](scripts/Deploy-Windows.ps1) or the
[manual deployment guide](docs/BUILD_AND_DEPLOY.md). Do not commit build output,
private databases, or executable packages into source control.

## Repository structure

```text
cognitive-radio-control-center/
├── CMakeLists.txt                 # desktop build configuration
├── main.cpp                       # application entry point
├── mainwindow.h / .cpp
├── simulationengine.h / .cpp
├── livegraphs.h / .cpp
├── packet.h
├── messenger.h / .cpp
├── channelmonitor.h / .cpp
├── virtualesp32.h / .cpp
├── devicemonitor.h / .cpp
├── linkanalyzer.h / .cpp
├── analysispage.h / .cpp
├── reportsdatabase.h / .cpp
├── reportspage.h / .cpp
├── hardwareprotocol.h / .cpp
├── hardwarepage.h / .cpp
├── validationmetrics.h
├── validationpage.h / .cpp
├── firmware/
│   └── CognitiveRadioESP32/       # physical board sketch and RF codec
├── tests/                         # unit tests, manual checks, observed data
├── scripts/                       # source import and Windows deployment
├── docs/                          # architecture, build, hardware and test guides
├── .github/                       # CI and issue templates
├── .gitignore
└── README.md
```

The source import helper is for the original author's existing Windows project.
The deployed executable and generated database intentionally do not belong in
this source tree.

## Limitations and roadmap

| Item | Status |
| --- | --- |
| Integrated simulation GUI | Working prototype |
| Virtual fault-recovery demonstration | Observed in one completed automated run |
| Repeatable baseline PDR above target | Needs investigation / repeated trials |
| Windows Release launch | Observed on the author's laptop |
| Portability on clean Windows | Not yet verified |
| Physical ESP32 communication validation | Pending hardware availability |
| Hardware telemetry persistence | Future enhancement |
| Real spectrum sensing and adaptive RF channel changes | Not implemented |
| Secure/authenticated physical messaging | Not implemented |

### Data privacy and attribution

The application stores simulation history in a writable local application-data
directory. The database and private message log are not included in the
repository. Third-party Qt, Arduino, Espressif and Adafruit components retain
their applicable licensing terms; see [publication and licensing notes](docs/PUBLISHING.md).

**Maintainer:** Shriom Burande — Electronics and Telecommunication Engineering.

Before public release, confirm the ownership/attribution of all team and
institutional contributions and select an appropriate license. No new
open-source license has been assigned by this preparation package.
