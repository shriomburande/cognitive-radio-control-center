# Validation protocol and observed results

## Verification tiers

1. **Portable C++ unit tests.** Counter delta / PDR calculations and radio codec
   encoding, decoding, size limits and invalid-packet rejection.
2. **Qt offline self-check.** Hardware protocol parser validation and a temporary
   in-memory SQLite query, plus counter math. These are not physical RF tests.
3. **GUI scenario test.** Existing simulation counters are sampled, not replaced
   by a second synthetic dataset. Four stages switch the existing virtual
   controls; the original settings are restored when the test ends.
4. **Manual acceptance.** All nine tabs, mode switching, database persistence,
   clean release launch, and (when available) controlled hardware testing.
   Use tests/manual_acceptance.csv as a blank result sheet.

## Reproduce the automated suite

1. Open the desktop program and enable simulation mode.
2. Make sure the virtual transmitter is powered on, both virtual devices are
   available for normal operation and no message is pending.
3. Stop the simulator in Dashboard and open Validation.
4. Run offline self-tests. Investigate any failures.
5. Click Run automated suite. Allow roughly 60 seconds.
6. Export results CSV and save the validation report. Inspect counter gaps and
   configuration mismatches before interpreting percentages.
7. Repeat multiple runs under the same conditions. Preserve all runs; compute
   aggregate counts and uncertainty rather than selecting only the strongest
   result. Change one condition at a time.

Each stage settles for 5 s and measures for 10 s. The current example normal
PDR target is 80%, with at least 10 valid measured probe attempts and no
counter gaps/mismatches. Degradation is recorded without a forced loss target.
Outage checks for no delivered probes; recovery checks for a successful observed
probe after power is restored plus a delivery during the measured period.

## Observed run — 19 December 2026

The figures below were transcribed from the author's completed GUI screenshot;
the CSV is a reconstruction of that displayed run, not the original application
export. The source is a simulation run, not a physical experiment.

| Scenario | Attempts | Successful | Lost | PDR | PLR | Result |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| Normal / near | 20 | 12 | 8 | 60% | 40% | REVIEW |
| Simulated degradation | 20 | 15 | 5 | 75% | 25% | MEASURED |
| Receiver power OFF | 20 | 0 | 20 | 0% | 100% | PASS |
| Receiver recovery | 20 | 19 | 1 | 95% | 5% | PASS |

The one run had 80 measured attempts, 46 deliveries and 34 losses. Pooled PDR
including intentional outage is 57.5%; it is not a baseline or typical
operating PDR. The receiver recovered in 1,623 ms; channels 1 and 6 were observed
during the recovery scenario. Every stage had zero counter gaps and zero
configuration mismatches. The screenshot also showed PASS for the serial parser
and the in-memory SQLite driver check.

The normal result was below the example target; the degraded run happened to
show higher PDR. Neither result establishes a reliable comparative advantage
from a single small-sample run. Repeated, controlled measurements are needed.

The mean virtual RSSI values, synthetic quality, channels and other fields
from the visible table are preserved in
[observed_simulation_run.csv](../tests/observed_simulation_run.csv).

## Portable tests and GitHub Actions

For a repository with the desktop source imported, run from its root with g++:

```sh
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror tests/validationmetrics_test.cpp -o validationmetrics-test
./validationmetrics-test
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror tests/radioframe_test.cpp -o radioframe-test
./radioframe-test
```

On Windows, name the outputs with `.exe` and launch them from your terminal.
Do not include these test files in the GUI's add_executable target: each
standalone test has its own main function.

The workflow at .github/workflows/portable-tests.yml runs these two portable
tests on Linux. It does not verify Windows deployment, Qt GUI behaviour or
Arduino hardware.

## Pending hardware verification

When compatible boards are available, perform pair identification, message
delivery in both directions, receiver disconnection/reconnection and USB
disconnection recovery under controlled conditions. Record actual RSSI,
matching probe ACK counts and message outcomes separately from model data.
Do not present a simulated channel change as physical frequency hopping.
