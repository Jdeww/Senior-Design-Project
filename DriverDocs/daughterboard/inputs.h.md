# inputs.h

Source: `Drivers/daughterboard/inputs.h`
Implementation: [inputs.c](inputs.c.md)

## What it does

Declares the daughter board's input drivers: 8 key switches, 3 rotary encoders, 2 slide potentiometers or 4 three-position cockpit switches. Only the driver for the board's stored input type runs.

## Inputs and outputs

| Function | Inputs | Output |
|---|---|---|
| `inputs_init(input_type)` | The stored input type | None. Sets up the pins, reads the starting state, and publishes starting snapshots for sliders and switches. |
| `inputs_task()` | None | None. Scans once per 1 ms tick and queues events. |
| `inputs_count(input_type)` | An input type | The number of inputs it reports, for register 0x01: 8, 6, 2 or 4, or 0 for an unknown type |

Events go to the motherboard through `i2c_slave_push_event()`, and slider and switch positions through `i2c_slave_set_snapshot()` (see [i2c_slave.h](i2c_slave.h.md)).

## How it works

```c
tick_init();
i2c_slave_init(address, type, inputs_count(type));
/* enable interrupts */
inputs_init(type);

for (;;) {
    inputs_task();
}
```

Call `inputs_init()` after interrupts are on, because the slider driver takes its starting readings there. Then call `inputs_task()` on every main loop pass. It does its own timing.

If the I2C slave's 16-entry FIFO is full, a change is held back and queued on a later scan, so nothing is lost while the motherboard catches up.
