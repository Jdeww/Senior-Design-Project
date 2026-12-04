# main.c (daughter board)

Source: `Drivers/daughterboard/main.c`

## What it does

Starts the daughter board and holds its interrupt handlers and main loop. The board reads its I2C address and input type from EEPROM, joins the bus on that address, and runs the driver for its input type.

## Inputs and outputs

| Direction | Item | Use |
|---|---|---|
| Input | `config_load()` | The board's address and input type |
| Input | MSSP interrupt flag | Calls `i2c_slave_isr()` |
| Input | Timer2 interrupt flag | Calls `tick_isr()` |
| Input | `BRINGUP_TICK_PIN` (build option) | Turns on the scope test |
| Input | `BOARD_I2C_ADDR`, `BOARD_INPUT_TYPE` (build options) | Put the configuration into the `.hex` file (see [config.h](config.h.md)) |
| Output | `BRINGUP_LAT` (test builds only) | Toggles the test pin on every tick |

`main` takes no arguments and never returns.

## How it works

### Startup order

1. `clock_init()`: first, because all timing depends on it. If it fails, the firmware stops in an empty loop.
2. Sets up the test pin, in test builds only.
3. `tick_init()`: starts the 1 ms tick.
4. `config_load()`: reads the address and input type from EEPROM.
5. If that worked, `i2c_slave_init(address, type, inputs_count(type))`: joins the bus on the board's own address.
6. Enables interrupt priorities and global interrupts.
7. If configured, `inputs_init(type)`: sets up the input pins and takes the starting readings. This comes after interrupts are on so the tick is running.

**A board with no configuration stays off the bus** and runs no input driver. It can't safely guess an address, because a guess could clash with another board. Program its configuration and reset it.

A normal build drives no pins as outputs. Every input pin is an input.

### Interrupts

| Priority | Source | Handler |
|---|---|---|
| High | MSSP (I2C) | `i2c_slave_isr()` |
| Low | Timer2 | `tick_isr()` |

### Main loop

Calls `inputs_task()` on every pass, which scans the inputs once per 1 ms tick and queues events for the motherboard.

### Scope test

This works the same way as on the [motherboard](../motherboard/main.c.md): build with `BRINGUP_TICK_PIN` defined and look for a 500 Hz square wave on the test pin (RA1, a placeholder). RA1 is an input on every board type, so **test builds leave the input drivers out** and don't set up the input pins. The board still joins the bus if it's configured. Move the test pin to a free pin from the schematic before running the test with inputs fitted.

## Testing

Simulated in MPLAB X with `clock_init()` replaced by a version that returns `true`, because the simulator never reports the clock as ready. This was before the configuration and input drivers were added.

The test pin toggled at 3,991, 3,989 and 4,027 instruction cycles between edges, against an expected 4,000. The variation is up to about 10 µs, which comes from the toggle waiting for its turn in the main loop.

The input drivers have been tested separately; see [inputs.c](inputs.c.md). The full firmware builds with XC8 v4.00 with and without a configuration and in the scope-test build, but hasn't run as a whole.
