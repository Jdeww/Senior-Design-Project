# i2c_slave.c

Source: `Drivers/daughterboard/i2c_slave.c`
Interface: [i2c_slave.h](i2c_slave.h.md)

## What it does

Runs the daughter board's side of the I2C bus. It answers the motherboard on the board's own fixed address, using the MSSP in slave mode, and serves the register map and the 16-entry event queue.

There's no handshake. Each board has its own address, written to its EEPROM when it was programmed (see [config.h](config.h.md)), so boards never answer together.

## Inputs and outputs

The function-level inputs and outputs are listed in [i2c_slave.h](i2c_slave.h.md). This file also has these connections:

| Direction | Item | Use |
|---|---|---|
| Input | I2C writes | The register to read from |
| Input | `i2c_slave_push_event()`, `i2c_slave_set_snapshot()` | Input data from the main loop |
| Output | I2C reads | Register values and events |
| Output | `SSP1ADD` | The address this board answers on |

## How it works

### Setup: `i2c_slave_init()`

Stores the address, input type and count, sets every snapshot to 0xFF, then:

- Sets RB0 and RB1 to digital inputs.
- Sets the address (`SSP1ADD` holds the address shifted left one bit).
- Turns on clock stretching (`SEN`), so the clock is held after every byte until the firmware releases it.
- Enables the MSSP in 7-bit slave mode and makes its interrupt high priority.

General call is off, because nothing is broadcast to the daughters any more.

### Transactions

| Transaction from the motherboard | What happens |
|---|---|
| Address only, then STOP | The motherboard's probe. The board acknowledges its address and nothing else changes. |
| Write one byte | Sets the register pointer |
| Write one byte, RESTART, read | Reads registers from that one, moving forward one register per byte. If the pointer is `REG_EVENTS`, runs the event stream instead. |

Only the first byte of a write is used. Nothing on the board is writable, so further bytes are ignored.

### The interrupt: `i2c_slave_isr()`

Each MSSP event runs the interrupt once. It works out what happened in this order:

| Check | Meaning | Action |
|---|---|---|
| `SSPOV` or `WCOL` set | Hardware overflow or write collision | Clear the errors and release the clock |
| `D_nA` = 0, `R_nW` = 1 | Address match, read | `begin_read()` loads the first byte |
| `D_nA` = 0, `R_nW` = 0 | Address match, write | Get ready for the register byte |
| `D_nA` = 1, `R_nW` = 1 | The master finished a byte of a read | Load the next byte if it sent ACK; send nothing if it sent NACK |
| `D_nA` = 1, `BF` = 1 | Data byte received | The first one becomes the register pointer |
| Otherwise | Master NACK, seen with `R_nW` already cleared | Release the clock |

The last case exists because `R_nW` is only valid up to a NACK, so a NACK can show up with `R_nW` = 0 and no byte received.

### Register map

| Register | Returns |
|---|---|
| 0x00 | Input type |
| 0x01 | Input count |
| 0x02 | Firmware version |
| 0x03, 0x04 | 0x00, then the board's own address. The motherboard checks this matches the address it read from. |
| 0x05 | Event count; also starts the event stream if the read begins here |
| 0x20..0x27 | Snapshot values for inputs 0..7 (0xFF until the input driver sets one) |
| Anything else | 0xFF |

### Event queue

The queue holds 16 `[index][value]` entries and is safe to share between the main loop and interrupt without turning interrupts off:

- Only the main loop writes `s_fifo_head`, and it updates the head only after writing the data.
- Only the interrupt writes `s_fifo_tail`.
- Both are free-running 8-bit counters, so `head - tail` is always the count, even after they wrap. `counter & 15` gives the slot.

A read that begins at `REG_EVENTS` sends the count first, then each index and value. `next_stream_byte()` runs only after the motherboard ACKs the previous byte, and it removes an event once its value byte has been ACKed. If a read fails at any point, the unconfirmed event stays queued and is sent again on the next poll.

The motherboard ends the read by NACKing one extra byte after the last value. That byte is 0xFF, or the next event's index if more are queued. Either way, the NACK means nothing further is removed.

If the motherboard's ACK after a value byte gets corrupted on the bus, the event stays queued and is sent twice. See [daughter_protocol.c](../motherboard/daughter_protocol.c.md) for what that means for the caller.

## Testing

Builds with XC8 v4.00. It has not run in the simulator or on hardware: the motherboard tests replace the whole daughter with fake boards, so the first real test of this file is on the bus.
