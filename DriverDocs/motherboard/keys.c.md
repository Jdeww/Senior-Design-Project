# keys.c

Source: `Drivers/motherboard/keys.c`
Interface: [keys.h](keys.h.md)

## What it does

Reads the motherboard's 8 key switches, debounces them, detects presses and releases, and queues a report for each one.

## Inputs and outputs

The function-level inputs and outputs are listed in [keys.h](keys.h.md). This file also interacts with:

| Direction | Item | Use |
|---|---|---|
| Input | `KEYS_PORT` (`PORTA`) | Key levels |
| Input | `g_ms` | Runs the scan once per 1 ms tick |
| Output | `KEYS_ANSEL`, `KEYS_TRIS` | RA0..RA7 set to digital inputs |
| Output | `report_push_input()` | `[01][00][index][value]` reports |

## How it works

### Scanning

Once each time `g_ms` changes:

1. Reads `PORTA` and inverts it, because a pressed key reads low.
2. Passes the result to [debounce.c](../common/debounce.c.md) with `KEY_DEBOUNCE_SCANS` (5). A key changes only after 5 matching 1 ms scans.
3. Compares the debounced state with the state the PC has been sent, and queues a report for each key that differs, lowest key first.

If the loop falls behind, it scans once rather than catching up. The debounce only needs regular scans.

### Not losing presses

The file keeps the state the PC has been sent separate from the debounced state, and only updates it when the report queue accepts the report. If the queue is full, it stops and tries again on the next scan, so a change is delayed rather than lost. Only the latest state of each key is kept, so a key pressed and released while the queue stays full is reported as no change.

### Start-up

Every key starts as released, so a key held at power-up is reported as pressed once it has been stable for 5 scans.

The main loop's longest blocking work is now the start-up scan (about 15 to 20 ms) and a poll of 4 boards with full event queues (about 13 ms). Scans are late during those, but the debounce still works, because it counts scans rather than milliseconds.

## Testing

Builds with XC8 v4.00. It hasn't run on its own: its debounce is [debounce.c](../common/debounce.c.md), tested in the simulator, and it works the same way as the daughter key driver in [inputs.c](../daughterboard/inputs.c.md), which passed its tests, including a full queue. Real key bounce needs hardware.
