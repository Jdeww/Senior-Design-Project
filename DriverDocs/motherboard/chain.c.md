# chain.c

Source: `Drivers/motherboard/chain.c`
Interface: [chain.h](chain.h.md)

## What it does

Finds daughter boards and keeps the table of which board is in each slot. Every daughter answers on its own fixed I2C address, written to it when it was programmed, so finding boards just means checking which addresses answer.

The hardware has no switch between boards, so every board hears every transaction. Each board having its own address is what keeps their replies apart. Physical order can't be detected, so the PC identifies boards by address.

## Inputs and outputs

The function-level inputs and outputs are listed in [chain.h](chain.h.md). This file also interacts with:

| Direction | Item | Use |
|---|---|---|
| Input and output | [daughter_protocol](daughter_protocol.h.md) | `dp_probe()` and `dp_read_info()` |

## How it works

### Trying one address

1. Skips the address if a board in the table already has it.
2. Probes it with `dp_probe()`, which sends the address alone. No acknowledge means no board.
3. Reads the board's registers 0x00 to 0x04 with `dp_read_info()`. That call rejects a board that reports a different address or an unknown input type.
4. Puts the board in the lowest free slot.

A board that acknowledges but reads back wrongly isn't added. The next sweep tries it again.

### A full sweep at start-up: `chain_scan_all()`

Tries every address from 0x08 to 0x77 in order, stopping early only if all 4 slots fill. That's 112 probes, about 15 to 20 ms at 100 kHz. Because it goes up from 0x08, the same set of boards gets the same slots at every power-up.

### The background scan: `chain_scan_step()`

Tries up to the given number of addresses, carrying on from where the last call stopped and wrapping from 0x77 back to 0x08. It returns as soon as it adds a board. The module manager calls it every 5 ms with 8 addresses, so a full sweep takes about 70 ms and a board plugged in later is found within that time. It does nothing while all 4 slots are full.

### Removing a board: `chain_remove()`

Clears the slot. The other boards keep their slots and addresses, so nothing else is re-registered.

### Limits

- **Two boards with the same address** both acknowledge the probe and both reply to every read, so their data collides. The scanner can't detect this reliably; the team keeps a list so it can't happen.
- **A fifth board** is never probed while all 4 slots are full. If a board drops out, the next sweep can find the fifth one.

## Testing

The real `chain.c`, `module_manager.c` and `report_queue.c` were run in the MPLAB X simulator against fake daughter boards that replace `daughter_protocol.c`. All 49 checks passed; see [module_manager.c](module_manager.c.md) for the full list.

| Area | What was checked |
|---|---|
| Start-up scan | All 112 addresses probed; boards at 0x21, 0x22 and 0x50 get slots 1, 2 and 3 in address order; a board with an invalid type is left out |
| Removal | The slot empties and the others are unchanged |
| Background scan | A board added at 0x10 is found within 100 ms and takes the lowest free slot, while the board in slot 3 keeps its slot |

**Not tested:** the scan talking to real daughter firmware over a real bus. The fake boards replace all of the I2C code. The test files aren't in the repository.
