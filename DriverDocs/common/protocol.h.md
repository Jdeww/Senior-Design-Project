# protocol.h

Source: `Drivers/common/protocol.h`

## What it does

Holds every constant the motherboard and daughter board firmware must agree on: addresses, register numbers, the daughter's EEPROM layout, timings and data formats. Both firmwares include this one file, so the two sides can't drift apart.

It contains only `#define`s and a few helper macros. It has no functions or variables, and it uses no memory unless a value is used by other code.

## Inputs and outputs

There are no runtime inputs or outputs. The file's only input is its own include, `<stdint.h>`, and its output is the set of constants below.

| Group | Key values | Used by |
|---|---|---|
| Firmware | `FW_VERSION` = 0x02 (fixed addresses) | Daughter register 0x02, the `0x11` reply |
| I2C bus | `I2C_BUS_HZ` = 100 kHz; `I2C_ADDR_MIN` 0x08 to `I2C_ADDR_MAX` 0x77; `I2C_ADDR_IS_VALID()` | Both boards |
| Slots | `MAX_SLOTS` = 4; `SLOT_MOTHERBOARD` = 0 | Motherboard |
| Daughter registers | `REG_INPUT_TYPE` 0x00 through `REG_EVENTS` 0x05, `REG_SNAPSHOT_BASE` 0x20, `SNAPSHOT_MAX` 8, `EVENT_FIFO_DEPTH` 16 | Both boards |
| Daughter configuration | `CFG_EE_MAGIC` 0, `CFG_EE_I2C_ADDR` 1, `CFG_EE_INPUT_TYPE` 2, `CFG_MAGIC` 0xC5 | Daughter ([config.c](../daughterboard/config.c.md)) |
| Input types | `INPUT_TYPE_*`, `INPUT_TYPE_IS_VALID()`, `INPUT_COUNT_*`, `ENCODER_COUNT`, `COCKPIT_POS_*` | Both boards |
| Encoder indices | `ENCODER_IDX_DETENTS(n)`, `ENCODER_IDX_BUTTON(n)`, `ENCODER_IDX_IS_BUTTON(i)` | Daughter input drivers, module manager |
| USB reports | `RPT_*` (0x01 to 0x06), `USB_REPORT_LEN`, `CMD_*` | Motherboard |
| USB reports | `USB_HID_USAGE_PAGE` | Not directly; the report descriptor in `usb_descriptors.c` writes 0xFF00 out |
| Timing | `TICK_MS`, `KEY_DEBOUNCE_SCANS`, `POLL_INTERVAL_MS`, `SCAN_INTERVAL_MS`, `SCAN_PROBES_PER_STEP`, `I2C_TIMEOUT_MS`, `NACK_LIMIT`, `BUS_RECOVERY_CLOCKS` | Motherboard |
| Timing | `COCKPIT_DEBOUNCE_MS`, `SLIDER_SAMPLE_MS`, `SLIDER_HYSTERESIS`, `ENCODER_REPORT_MS`, `ENCODER_COUNTS_PER_DETENT` | Daughter input drivers |

## How it works

### Addressing

Every daughter answers only on its own fixed 7-bit address, written to its EEPROM when it's programmed (see [config.h](../daughterboard/config.h.md)). The usable range is 0x08 to 0x77, 112 addresses, because the I2C standard reserves 0x00 to 0x07 and 0x78 to 0x7F. No two boards may share an address, so keep a list of which board got which.

The motherboard finds boards by probing each address and gives each one a slot, 1 to 4, in the order it finds them (see [chain.c](../motherboard/chain.c.md)). Slot 0 (`SLOT_MOTHERBOARD`) is the motherboard's own keys. It has no I2C address, and only appears in reports.

The hardware has no switch between boards, so physical order can't be detected. The PC identifies boards by address.

### Register map

| Register | Content |
|---|---|
| 0x00 | Input type, 1 to 4 |
| 0x01 | Input count: keys 8, encoders 6, sliders 2, cockpit switches 4 |
| 0x02 | Firmware version |
| 0x03, 0x04 | ID high, low: 0x00 and the board's own address |
| 0x05 | Event count, then the event stream |
| 0x20 + n | Current value of input n (sliders and cockpit switches) |

### Inputs on each board type

From the Final Design Review slides. Every board uses the same PCB with one input family fitted. Pins are listed in [daughterboard/board.h](../daughterboard/board.h.md).

| Type | Count | Report indices and values |
|---|---|---|
| Keys (`INPUT_TYPE_KEYS`) | 8 | Index 0..7; 1 = pressed, 0 = released. The motherboard has 8 keys too, at slot 0. |
| Encoders (`INPUT_TYPE_ENCODER`) | 3 encoders, 6 inputs | Interleaved: encoder n uses index 2n for its signed detent count since the last event (positive means A led B), and 2n + 1 for its button |
| Sliders (`INPUT_TYPE_SLIDER`) | 2 | Index 0..1; the position, 0 to 255 |
| Cockpit switches (`INPUT_TYPE_COCKPIT`) | 4, all three-position | Index 0..3; the position, `COCKPIT_POS_1` to `COCKPIT_POS_3` |

**Encoder resolution:** `ENCODER_COUNTS_PER_DETENT` = 2. The Bourns PEC11L datasheet gives the PEC11L-4220F-S0015 15 pulses and 30 detents per turn. Each pulse is a full quadrature cycle of 4 A/B edges, so a turn has 60 edges, 2 per detent.

### USB reports

| Type | Bytes |
|---|---|
| `RPT_INPUT_EVENT` 0x01 | `[01][slot][index][value]` |
| `RPT_ATTACH` 0x02 | `[02][slot][00][address][type][count]` |
| `RPT_DETACH` 0x03 | `[03][slot][00][address]` |
| `RPT_CHAIN_RESET` 0x04 | `[04]` |
| `RPT_CHAIN_COMPLETE` 0x05 | `[05][board count]` |
| `RPT_FW_VERSION` 0x06 | `[06][version]`, the answer to the PC's `0x11` command. The PC app must expect it. |

### What changed with fixed addresses

The gate-based handshake is gone: the discovery address 0x2F, the general call, RESET_CHAIN, HELLO, ACCEPT, REGENERATE, the 8-byte reply and its constants, `REG_POSITION`, `GATE_SETTLE_MS`, `HELLO_INTERVAL_MS`, `REPLY_RETRIES`, and the motherboard database's `EEPROM_*` constants.
