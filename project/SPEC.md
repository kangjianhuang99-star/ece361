# Vending machine

One drink costs 150 cents. A scenario tick represents one second.

## States

| State | Meaning |
|---|---|
| IDLE | Wait for the first coin. This is the initial state. |
| ACCEPTING | Hold credit below 150 cents while waiting for another coin. |
| DISPENSING | Run the motor and wait for the drink to drop. |
| CHANGE | Return excess payment or refund the full credit for one tick. |
| JAM | Take the machine out of service until a service reset. |

## Events

| Event | Trigger or meaning |
|---|---|
| Quarter inserted | Switch 0 changes from 0 to 1. Add 25 cents when accepting coins. |
| Dollar inserted | Switch 1 changes from 0 to 1. Add 100 cents when accepting coins. |
| Price reached | Accepted credit reaches or exceeds 150 cents. Start dispensing. |
| Drink detected | Switch 2 is on during dispensing. The drink has dropped. |
| Drop timeout | Five ticks have elapsed since dispensing started without a detected drop. Enter JAM. |
| Change completed | One tick has elapsed in CHANGE. |
| Service reset | Switch 3 changes from 0 to 1. Clear a jam. |
| Cabinet too warm | The temperature rises above 8.0 degrees C. Refuse coins and turn on OUT_OF_SERVICE. |
| Cabinet cooled | After a warm lockout, the temperature reaches 6.0 degrees C or lower. Release the temperature lockout. |

The temperature lockout stays active while the cabinet cools through the interval above 6.0 and up to 8.0 degrees C. Every tick still produces a reading.

## Reading storage

The public record type in store.h is:

```c
typedef struct {
    reading_t reading;
    state_t state;
    uint32_t status;
} record_t;
```

Each record contains the timestamped sensor reading, the current machine
state, and the 32-bit status word. The K4 key is the integer part of the
relative humidity in percent. For example, 45.2% and 45.7% share key 45,
and 46.0% starts key 46.

Keep all records with the same key in insertion order so the original
timestamps and values remain available for reporting. Each binary search
tree node holds a linked list with a head and tail pointer for its key.
Appending an equal-key record to that list preserves duplicates, including
records with identical timestamps. A count alone would lose their values.

The tree adapts insertion, lookup, height, and destruction from HW8 bst.c.
Insertion uses record_compare to choose a child or the equal-key list.
The original sorted-array public operations remain available, with
store_height added. Height counts the nodes on the longest root-to-leaf
path, as in HW8. Empty height is zero and leaf height is one. Duplicate
records do not add tree levels. store_count counts all records.

The in-order walk visits left subtree, the node's records in insertion
order, and right subtree. Destruction frees both child subtrees and every
record in the node before freeing the node itself.

Insertion and key lookup take O(h), plus O(k) to return k matching records.
Traversal and destruction take O(n), for n records. The tree is unbalanced,
so ordered distinct keys can produce a chain. Valid humidity keys range
from 0 to 100, limiting the tree to 101 distinct-key nodes and its height
to at most 101. Extra readings increase record-list lengths.

## Event history stack

aux.c adapts the dynamic array in HW7 istack.c to hold aux_event_t records.
Each event contains a relative scenario tick and its kind, QUARTER,
DOLLAR, SALE, or JAM. The representation is opaque outside aux.c.

The initial allocated capacity is eight events. When full, double the
capacity after checking size arithmetic for overflow. Reallocation uses
a temporary pointer so allocation failure preserves the original data.
Successful pushes append an event and pops remove the last event.

Record every coin's rising edge, including rejected coins. A SALE event
marks a confirmed successful drop. A JAM event marks entry into JAM,
including overheating during dispensing. Same-tick events are pushed in
quarter, dollar, sale, jam order.

On entry into JAM, main prints up to five events from newest to oldest,
including the new JAM event. The diagnostic lines use standard error
and have the form history tick=30 event=JAM. The trace on standard output
still contains exactly one line per tick. No events are removed by printing,
and remaining in JAM does not print the same history again.

Push is O(1) amortized and O(n) when reallocation copies the array.
Pop, peek, indexed peek, count, and is_empty are O(1). Storage is O(n).
A linked stack also has O(1) push, pop, and top peek, with one allocation
per push and a link per event. Its indexed peek is O(depth), while the
array can directly index the last five events. The array supports the
required growth policy and frequent recent-history inspection.

## Status word

The status word is a uint32_t. status.c packs and unpacks it using
get_field and set_field from HW1 bits.c.

| Bits | Field | Meaning |
|---|---|---|
| 0-2 | State | IDLE=0, ACCEPTING=1, DISPENSING=2, CHANGE=3, JAM=4 |
| 3 | MOTOR | Dispense motor is running |
| 4 | COIN_RETURN | Coins are being returned |
| 5 | OUT_OF_SERVICE | Sales are refused |
| 6 | Credit nonzero | The held credit is greater than zero |
| 7-31 | Unused | Written as zero and ignored on unpack |

For example, DISPENSING with the motor on and nonzero credit is 0x0000004A.
Packing requires a valid machine state. Unpacking preserves state encodings
5-7 so that a caller can detect an invalid state instead of treating it as IDLE.

## Scenario replay

The scenario parser is reused from HW6. It accepts comments and blank
lines, a start timestamp, and at most 1000 input rows with strictly
increasing nonnegative ticks. The last row's tick is included in the run.
Input values hold between rows. Before the first row applies, the model's
initial inputs remain in force.

Run ./vending scenarios/normal.txt for one trace line per tick.
The main loop reads the sensor and switches through iom361, advances the
controller, writes the LEDs and RGB LED, and copies a record into the store.
The record and trace describe the state and outputs after processing the tick.
Trace timestamps use gmtime and strftime in UTC. Invalid input or a failed
register access ends the program with a nonzero exit status and a diagnostic
on standard error.

## RGB state colors

The RGB LED is enabled on every tick and shows the controller state.
The OUT_OF_SERVICE LED separately indicates temperature lockout.

| State | Color | Red | Green | Blue |
|---|---|---|---|---|
| IDLE | Green | 0 | 255 | 0 |
| ACCEPTING | Blue | 0 | 0 | 255 |
| DISPENSING | Yellow | 255 | 255 | 0 |
| CHANGE | Cyan | 0 | 255 | 255 |
| JAM | Red | 255 | 0 | 0 |

## State time report

Run ./vending scenario.txt --report to replay the same inputs and print only
the final report. This mode suppresses the per-tick trace and JAM history.
Operational failures still produce diagnostics and a nonzero exit status.

report.c accesses history only through store_count and store_walk in
store.h. It copies records and sorts them by timestamp because the tree's
humidity order is independent of time order.

For consecutive chronological records at t[i] and t[i+1], add
t[i+1] - t[i] seconds to the state at t[i]. Stop at the last reading's
timestamp. The final reading contributes no additional second. Repeated
readings of a final state therefore count all elapsed time up to the
last reading, even if the run ends before that state completes.
For example, readings from tick 0 through tick 36 give 36 total ticks.

An empty history or a single reading has zero total elapsed time and
zero percentages. Equal timestamps with the same state add zero time.
Conflicting states at one timestamp are rejected as ambiguous.

Print IDLE, ACCEPTING, DISPENSING, CHANGE, JAM in that order, including
every zero-duration state, followed by TOTAL ticks. Each state line
contains integer elapsed ticks and its percentage of the total, rounded
individually to two decimal places. One tick equals one second.

The report scenario has 37 readings and ends during DISPENSING.
Its 36 elapsed ticks comprise 19 IDLE, 10 ACCEPTING, 6 DISPENSING,
1 CHANGE, and 0 JAM ticks. The growth scenario also tests report-only
output after jams.


## State machine behavior

fsm.c converts a reading and the switch word into one event per tick.
Keeping this logic beside the table lets tests exercise the complete
controller without the I/O model. The controller computes outputs from the
resulting state, including the temperature interlock and any rejected coin.

- A quarter and a dollar pressed in the same tick contribute 125 cents together.
- Each coin and service reset counts only on a 0-to-1 edge. A held coin is
  never counted again, including when the temperature lock clears.
- DROP_SENSOR is a level. It is checked on ticks after entry to DISPENSING.
  A level already on at entry can confirm a drop on the following tick.
- The motor has five seconds from entry into DISPENSING. A detected drop
  at exactly five seconds wins over timeout. A later drop cannot clear JAM.
- A successful drop subtracts 150 cents. Exact payment goes to IDLE.
  Excess credit remains in CHANGE for one tick and is then cleared.
- Coins pressed during DISPENSING, CHANGE, JAM, or temperature lockout are
  returned immediately. They never increase credit. COIN_RETURN is on
  during that tick. A coin pressed on the tick CHANGE ends is also returned.
- Above 8.0 degrees C, lock out sales. Stay locked until a reading at or
  below 6.0 degrees C. Starting at 8.0 or in the band from above 6.0 to 8.0
  without a prior hot reading leaves the temperature lock clear.
- Warming during ACCEPTING sends the full credit to CHANGE for refund.
  Warming during DISPENSING immediately stops the motor and enters JAM,
  retaining the full credit until service reset.
- A timeout also retains the full credit in JAM. A fresh service reset
  sends that credit to CHANGE for a one-tick full refund.
- A service reset never clears the temperature lock. A cooled machine
  still needs a service reset to leave JAM.
- OUT_OF_SERVICE is on in JAM or while temperature lockout is active.
- Ignore DROP_SENSOR outside DISPENSING and service reset outside JAM.
- Temperature intervention takes priority over drop confirmation and
  coins. JAM reset is next, then drop/timeout, then change completion,
  then eligible coins. A reset on the same tick a new jam occurs is ignored.
- No humidity cutoff is specified by the three operating rules. Record
  humidity on every tick and use it for the K4 storage key.

## State machine drawing

![State machine](docs/state_machine.png)

The drawing shows transitions that change state. The complete table below
also lists self-loops. E_READY in IDLE is defined in the table, although a
fresh IDLE machine cannot receive 150 cents from the two coin switches in
one tick. Temperature lockout is a separate flag that affects outputs and
coin acceptance in all five states.

The five states separate waiting, collecting payment, driving the motor,
returning money, and waiting for service. This makes motor timing and
refund timing explicit. Temperature lockout is orthogonal: it can coexist
with any transaction state, so a separate flag avoids duplicating the five
states. CHANGE handles both excess payment and a full refund; its held
credit determines the amount. JAM covers both a missing drop and an
overheated dispensing operation. Sensor readings and event history help
distinguish those causes, but a larger controller could use separate fault
codes if service diagnostics required them.

## The 2038 question

If time_t were a signed 32-bit count of Unix seconds, its last representable
instant would be 2038-01-19 03:14:07 UTC. The next second would be outside
that range. Unchecked signed arithmetic overflow is undefined in C; on a
system that wraps the representation, the apparent date could jump back
to December 1901. Incorrect or reversed timestamps would break dispense
timeouts, change timing, trace dates, and state-duration reports.

The parser checks that the scenario start fits time_t. Before replay,
main checks addition in intmax_t and verifies that the final timestamp fits
time_t by converting it back. An unrepresentable run is rejected rather
than replayed. A platform with a sufficiently wide time_t can represent
dates after the 2038 boundary.

## Required scenarios

| File in scenarios/ | Purpose | Expected output |
|---|---|---|
| normal.txt | Two sales, exact payment and excess payment | normal.expected |
| growth.txt | More than eight history events, repeated jams and resets | growth.expected, growth.history.expected, growth.report.expected |
| thresholds.txt | Exact 8.0 and 6.0 degree boundaries and hysteresis | thresholds.expected |
| temperature_lockout.txt | Refuse sales while warm and resume after cooling | temperature_lockout.expected |
| unexpected.txt | Rising and falling edges of all four switches in each state; held coins and a late drop | unexpected.expected, unexpected.history.expected |
| report.txt | 37 readings, unused JAM state, and a run ending during dispensing | report.report.expected |
| midnight.txt | Start at 23:59:40 UTC and cross midnight | midnight.expected |

tests/test_scenario.c checks all 40 combinations of state, switch, and edge
direction in unexpected.txt, using the state before processing each tick.
tests/test_replay.sh compares the expected traces, JAM history, and reports.
The unit tests also cover empty and single-record reports, duplicate keys,
tree height, stack growth, status fields, sensor conversion, and FSM rules.
make test runs the binaries with AddressSanitizer and UndefinedBehaviorSanitizer
and ends with one combined passed/failed count.

## Transition actions

| Action | Effect |
|---|---|
| A_NONE | Keep credit |
| A_ADD_CREDIT | Add this tick's eligible coins |
| A_START_MOTOR | Add eligible coins and start the dispensing timer |
| A_COMPLETE_SALE | Subtract the price after an exact-payment drop |
| A_RETURN_CHANGE | Subtract the price and enter CHANGE with the excess |
| A_CLEAR_CREDIT | Finish returning credit and clear it |
| A_JAM | Stop the motor and retain the credit for service |
| A_REFUND | Enter CHANGE with the full credit |

Events describe the complete input condition for a transition. E_CREDIT
means coins were pressed with resulting credit below 150 cents. E_READY
means the resulting credit reaches 150 cents. E_DROP_EXACT and
E_DROP_CHANGE distinguish the remaining credit after a successful drop.
E_WARM means temperature lockout requires intervention during a sale.
E_NONE covers ticks with no applicable event.

## Transition table

Each cell in the C table contains both the next state and the action.
Timers are set to the reading timestamp on each state change.

| State | Event | Next state | Action |
|---|---|---|---|
| IDLE | E_NONE | IDLE | A_NONE |
| IDLE | E_CREDIT | ACCEPTING | A_ADD_CREDIT |
| IDLE | E_READY | DISPENSING | A_START_MOTOR |
| IDLE | E_DROP_EXACT | IDLE | A_NONE |
| IDLE | E_DROP_CHANGE | IDLE | A_NONE |
| IDLE | E_TIMEOUT | IDLE | A_NONE |
| IDLE | E_CHANGE_DONE | IDLE | A_NONE |
| IDLE | E_RESET | IDLE | A_NONE |
| IDLE | E_WARM | IDLE | A_NONE |
| ACCEPTING | E_NONE | ACCEPTING | A_NONE |
| ACCEPTING | E_CREDIT | ACCEPTING | A_ADD_CREDIT |
| ACCEPTING | E_READY | DISPENSING | A_START_MOTOR |
| ACCEPTING | E_DROP_EXACT | ACCEPTING | A_NONE |
| ACCEPTING | E_DROP_CHANGE | ACCEPTING | A_NONE |
| ACCEPTING | E_TIMEOUT | ACCEPTING | A_NONE |
| ACCEPTING | E_CHANGE_DONE | ACCEPTING | A_NONE |
| ACCEPTING | E_RESET | ACCEPTING | A_NONE |
| ACCEPTING | E_WARM | CHANGE | A_REFUND |
| DISPENSING | E_NONE | DISPENSING | A_NONE |
| DISPENSING | E_CREDIT | DISPENSING | A_NONE |
| DISPENSING | E_READY | DISPENSING | A_NONE |
| DISPENSING | E_DROP_EXACT | IDLE | A_COMPLETE_SALE |
| DISPENSING | E_DROP_CHANGE | CHANGE | A_RETURN_CHANGE |
| DISPENSING | E_TIMEOUT | JAM | A_JAM |
| DISPENSING | E_CHANGE_DONE | DISPENSING | A_NONE |
| DISPENSING | E_RESET | DISPENSING | A_NONE |
| DISPENSING | E_WARM | JAM | A_JAM |
| CHANGE | E_NONE | CHANGE | A_NONE |
| CHANGE | E_CREDIT | CHANGE | A_NONE |
| CHANGE | E_READY | CHANGE | A_NONE |
| CHANGE | E_DROP_EXACT | CHANGE | A_NONE |
| CHANGE | E_DROP_CHANGE | CHANGE | A_NONE |
| CHANGE | E_TIMEOUT | CHANGE | A_NONE |
| CHANGE | E_CHANGE_DONE | IDLE | A_CLEAR_CREDIT |
| CHANGE | E_RESET | CHANGE | A_NONE |
| CHANGE | E_WARM | CHANGE | A_NONE |
| JAM | E_NONE | JAM | A_NONE |
| JAM | E_CREDIT | JAM | A_NONE |
| JAM | E_READY | JAM | A_NONE |
| JAM | E_DROP_EXACT | JAM | A_NONE |
| JAM | E_DROP_CHANGE | JAM | A_NONE |
| JAM | E_TIMEOUT | JAM | A_NONE |
| JAM | E_CHANGE_DONE | JAM | A_NONE |
| JAM | E_RESET | CHANGE | A_REFUND |
| JAM | E_WARM | JAM | A_NONE |
