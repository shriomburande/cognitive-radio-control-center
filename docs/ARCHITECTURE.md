# Architecture and implementation map

## The desktop layers

| Layer | Files / components | Responsibility |
| --- | --- | --- |
| App bootstrap | main.cpp, mainwindow.* | QApplication, tabs, controls and signal/slot wiring |
| Virtual radio model | simulationengine.*, channelmonitor.* | Periodic packet attempts, virtual RSSI, counters, synthetic channel quality and selection |
| Embedded model | virtualesp32.*, devicemonitor.* | Device power, virtual GPIO and OLED/LED outputs, finite states and simulated recovery |
| User messages | packet.h, messenger.* | Simulated DATA/ACK communication, CRC, retries and log entries |
| Monitoring | livegraphs.*, linkanalyzer.*, analysispage.* | Time-series display and rolling statistical / rule-based link analysis |
| Persistence | reportsdatabase.*, reportspage.* | Local simulation sessions, telemetry, events and message-log history |
| Hardware path | hardwarepage.*, hardwareprotocol.* | Two independent non-blocking serial links, bounded framing and firmware response validation |
| Verification | validationpage.*, validationmetrics.h | Offline checks, scenario control, live counter comparisons, result reports |

The GUI does not replace an RF frontend. SimulationEngine and virtual device
models provide software telemetry. Hardware mode explicitly pauses and disables
the simulator tabs; hardware data enter solely through the Hardware interface.

## Simulation control flow

```mermaid
sequenceDiagram
    participant User
    participant UI as Qt controls
    participant Model as SimulationEngine
    participant View as Live displays
    participant SQL as Reports database
    User->>UI: Start
    UI->>Model: Start simulation
    loop Approximately every 500 ms
        Model->>Model: Attempt virtual probe and update counters
        Model->>UI: Telemetry signal
        UI->>View: Refresh virtual GPIO, graphs and analysis
        UI->>SQL: Observe counter increments and status
    end
    User->>UI: Stop
    UI->>Model: Stop
    UI->>SQL: Close session
```

The actual local project is the source of truth. The diagram describes its
documented logical flow and is not a timing trace.

## Key measurements

- PDR = 100 × successful observed probe attempts / observed attempts.
- PLR = 100 − PDR; undefined when no attempts occurred.
- RSSI is a virtual model reading in simulation. The latest physical frame
  RSSI is a local board reading in hardware mode.
- Channel-quality values are synthetic simulation values, including when
  the virtual receiver is off; quality is not equivalent to delivery.
- The Validation page derives per-stage counts from single valid counter
  increments. Duplicate samples are skipped; resets and gaps are flagged.
- Database rows are simulated session observations. Saved PDR/PLR can differ
  from the Dashboard's cumulative counters. Messages are log entries, not
  counts of uniquely delivered messages.
- Recovery time is the wall-clock time from requesting restored power to the
  first successful observed probe with virtual devices ready. It includes
  scheduling and recovery, not per-message one-way latency or RTT.

The simulator observes the virtual channel space (channels 1–13); no RF
spectrum is sampled by the desktop application. Simulated degradation is a
software control, not deliberate RF interference.

## Storage and privacy

The existing Step 8 Reports module uses
`cognitive_radio_simulation.sqlite` under Qt's writable AppLocalDataLocation.
It stores sessions, telemetry, messages and events. The actual path is
displayed in the Reports page. Keep this database and exported private
logs outside public source control. The hardware log is separate, and it is
not persisted in the simulation database.

## Boundary between modes

The Step 9 serial protocol uses 115200 baud, bounded newline-framed input,
firmware role identification and station MAC exchange. A real physical peer
ACK is not substituted for merely writing to USB. In the absence of a board,
live physical telemetry remains unavailable. The firmware is fixed-channel,
unencrypted and intended for experiments between the author's own boards.
