# keys.h

Source: `Drivers/motherboard/keys.h`
Implementation: [keys.c](keys.c.md)

## What it does

Declares the scanner for the motherboard's own 8 key switches on RA0 to RA7. These are reported at slot 0 and never use the I2C bus.

## Inputs and outputs

| Function | Inputs | Output |
|---|---|---|
| `keys_init()` | None | None. Sets RA0..RA7 to digital inputs and starts every key as released. |
| `keys_task()` | None | None. Scans once per 1 ms tick and queues a report for each debounced change. |

Each change becomes `[01][00][index][value]` in the [report queue](report_queue.h.md): index 0 to 7, value 1 for pressed and 0 for released.

## How it works

```c
keys_init();
tick_init();
/* enable interrupts */

for (;;) {
    keys_task();
}
```

Call `keys_task()` on every main loop pass. It does its own timing. If the report queue is full, a change is held back and sent on a later scan, so a busy PC doesn't lose key presses.
