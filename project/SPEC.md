# Vending machine

One drink costs 150 cents. A scenario tick represents one second.

## States

| State | Meaning |
|---|---|
| IDLE | Wait for the first coin. This is the initial state. |
| ACCEPTING | Hold credit below 150 cents while waiting for another coin. |
| DISPENSING | Run the motor and wait for the drink to drop. |
| CHANGE | Return credit above 150 cents for one tick. |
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

Each record contains the timestamped sensor reading, the current machine
state, and the 32-bit status word. The K4 key is the integer part of the
relative humidity in percent. For example, 45.2% and 45.7% share key 45,
and 46.0% starts key 46.

Keep all records with the same key in insertion order so the original
timestamps and values remain available for reporting. The current sorted
array keeps those records adjacent. The binary search tree can keep them
in a list at each key while preserving the same public operations.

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
