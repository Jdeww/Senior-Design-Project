# config.c

Source: `Drivers/daughterboard/config.c`
Interface: [config.h](config.h.md)

## What it does

Reads the daughter's stored I2C address and input type from its data EEPROM, and optionally puts them into the firmware's `.hex` file at build time.

## Inputs and outputs

The function-level inputs and outputs are listed in [config.h](config.h.md). This file also interacts with:

| Direction | Item | Use |
|---|---|---|
| Input | `eeprom_read_byte()` | Reads EEPROM bytes 0 to 2 |
| Input | `BOARD_I2C_ADDR`, `BOARD_INPUT_TYPE` (build options) | Values to place in the `.hex` file's EEPROM section |
| Output | The `.hex` file's EEPROM section (0xF00000) | `[C5][address][type]`, written when the board is programmed |

## How it works

### Reading: `config_load()`

1. Reads byte 0. If it isn't `CFG_MAGIC`, the board hasn't been set up, so it returns `false`.
2. Reads the address and type from bytes 1 and 2.
3. Returns `false` if the address is outside 0x08..0x77 or the type outside 1..4, and `true` otherwise.

A blank EEPROM reads 0xFF everywhere, which fails step 1.

### Writing at build time

When both `BOARD_I2C_ADDR` and `BOARD_INPUT_TYPE` are defined, the file checks them with the preprocessor and emits the three bytes into the `eeprom_data` section with an assembler directive. XC8's `__EEPROM_DATA()` macro isn't available for PIC18 in C99 mode, which is why this uses assembly. The byte order must match the `CFG_EE_*` positions in `protocol.h`, and a check fails the build if `CFG_MAGIC` changes without the assembly line being updated.

## Testing

| Check | Method | Result |
|---|---|---|
| Bytes in the `.hex` file | Built with `-DBOARD_I2C_ADDR=0x22 -DBOARD_INPUT_TYPE=1` and read the `.hex` | `C5 22 01` at 0xF00000 |
| Bad address rejected | Built with `-DBOARD_I2C_ADDR=0x05` | Fails with "BOARD_I2C_ADDR must be 0x08..0x77" |
| Reading on real hardware | Not tested | Needs a programmed board |
