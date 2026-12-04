# daughter_protocol.h

Source: `Drivers/motherboard/daughter_protocol.h`
Implementation: [daughter_protocol.c](daughter_protocol.c.md)

## What it does

Defines the functions the motherboard uses to talk to daughter boards, along with the data structures they return. Higher-level code such as the board scanner can call `dp_probe()` or `dp_read_events()` without handling raw I2C bytes.

## Inputs and outputs

Every function returns an `i2c_status_t`, described in [i2c_master.h](i2c_master.h.md). Each takes the board's 7-bit address, and returns `I2C_BAD_DATA` without touching the bus if it's outside 0x08..0x77.

| Function | Inputs | Output |
|---|---|---|
| `dp_probe(addr)` | Address | `I2C_OK` if a board acknowledged, `I2C_NACK` if none is there |
| `dp_read_info(addr, info)` | Address; where to store the info | Status; `*info` is set on success |
| `dp_read_snapshot(addr, input, value)` | Address; input number; where to store the value | Status; `*value` is set on success |
| `dp_read_events(addr, events, max, count)` | Address; event array; array size; where to store the number read | Status; `events[]` and `*count` are set |

### Data structures

| Structure | Fields |
|---|---|
| `dp_info_t` | `type`, `count`, `fw_version`, `address` (what the board reports as its own address) |
| `dp_event_t` | `index` (which input), `value` (its new value) |

## How it works

These functions are called by the [board scanner](chain.c.md) and the [module manager](module_manager.c.md). Adding a board looks like this:

```text
dp_probe(addr)          I2C_NACK here means no board has this address
dp_read_info(addr, &info)   checks the board reports this address and a valid type
```

### Status results that need care

| Call | Result | What the caller should do |
|---|---|---|
| `dp_probe()` | `I2C_NACK` | Normal for an unused address |
| `dp_read_info()` | `I2C_BAD_DATA` | Don't add the board; it reported the wrong address or an unknown type |
| `dp_read_events()` | Any error | Process the first `*count` events anyway, because the daughter has already removed them. Then count the error toward `NACK_LIMIT` (2 failed polls in a row remove the board). |
