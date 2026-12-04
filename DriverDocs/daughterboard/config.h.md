# config.h

Source: `Drivers/daughterboard/config.h`
Implementation: [config.c](config.c.md)

## What it does

Declares how the daughter board gets its I2C address and input type. Both are written to the board's data EEPROM when it's programmed, because every board needs its own address.

## Inputs and outputs

| Function | Inputs | Output |
|---|---|---|
| `config_load(i2c_addr, input_type)` | Where to store the address and type | `true` with both set, or `false` if the EEPROM is blank or holds an invalid address or type. The outputs are left alone on `false`. |

The EEPROM layout, from [protocol.h](../common/protocol.h.md):

| EEPROM byte | Content |
|---|---|
| 0 | `CFG_MAGIC` (0xC5), showing the board has been set up |
| 1 | I2C address, 0x08 to 0x77 |
| 2 | Input type: 1 keys, 2 encoders, 3 sliders, 4 cockpit switches |

## How it works

### Giving a board its configuration

There are two ways. Either works with the PICkit 5.

**At build time:** build the daughter firmware with both values defined. The bytes go into the `.hex` file's EEPROM section, so programming the board writes them.

```text
xc8-cc ... -DBOARD_I2C_ADDR=0x22 -DBOARD_INPUT_TYPE=1
```

This means one build per board. A build that defines only one of the two, an address outside 0x08..0x77, or a type outside 1..4 fails to compile.

**In MPLAB IPE:** build once without the defines, then set EEPROM bytes 0 to 2 to `C5`, the address and the type before programming each board.

### Rules

- **No two boards may share an address.** They would both answer and corrupt every read. Keep a list of which board has which address.
- **A board with no configuration stays off the bus.** Answering on a guessed address could clash with another board. See [main.c](main.c.md).
