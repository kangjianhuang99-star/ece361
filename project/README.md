# ECE 361 vending machine

A scenario-driven refrigerated vending machine. Drinks cost 150 cents.
The controller uses a state/event transition table, a humidity-keyed binary
search tree, and a growing event-history stack. See [SPEC.md](SPEC.md) for
the rules, design decisions, diagram, and expected report semantics.

## Build and run

Run these commands in the project directory on Ubuntu with GCC, make,
and a POSIX shell installed:

```sh
make
./vending scenarios/normal.txt
./vending scenarios/report.txt --report
make test
make clean
```

Normal mode prints one UTC trace line per tick to standard output. Entry
into JAM prints up to five recent events to standard error. Report mode
prints only the state-duration report. Invalid input returns a nonzero
exit status and a diagnostic on standard error.

make test builds unit tests and a replay executable with AddressSanitizer
and UndefinedBehaviorSanitizer, checks the scenario fixtures, and prints
a combined passed/failed count. It must be run from the project directory.

## Files

| Files | Responsibility |
|---|---|
| main.c | Replay, I/O, module integration, and command-line options |
| sensor.c, sensor.h | Timestamped temperature and humidity readings |
| fsm.c, fsm.h | Events, state transitions, timers, and output decisions |
| store.c, store.h | Humidity buckets in an opaque binary search tree |
| aux.c, aux.h | Growing stack of coin, sale, and jam events |
| report.c, report.h | Chronological time in each state |
| status.c, status.h, bits.c, bits.h | 32-bit status packing using HW1 operations |
| scenario.c, scenario.h | Scenario parser reused from HW6 |
| iom361_r4.c, iom361_r4.h | Unmodified supplied hardware model |
| scenarios/ | Seven required scenarios and their expected outputs |
| tests/ | Unit tests, replay checks, and invalid input fixtures |
| docs/state_machine.png | State transition drawing |
| AI_USAGE.md | Tools, scope of assistance, and a corrected mistake |
