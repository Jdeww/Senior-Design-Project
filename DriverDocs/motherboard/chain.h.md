# chain.h

Source: `Drivers/motherboard/chain.h`
Implementation: [chain.c](chain.c.md)

## What it does

Defines the board scanner's interface: finding daughter boards by their fixed I2C addresses, giving each one a slot, removing boards that drop out, and looking up which board is in each slot.

## Inputs and outputs

| Function | Inputs | Output |
|---|---|---|
| `chain_init()` | None | None. Empties the table and starts the scan at 0x08. |
| `chain_scan_all()` | None | None. Probes every address once and adds each board found. Blocks for about 15 to 20 ms. |
| `chain_scan_step(probes)` | How many addresses to try | The slot of a board it added, or 0 |
| `chain_remove(slot)` | Slot 1 to 4 | None. Empties the slot so its board can be found again. |
| `chain_count()` | None | Number of boards in the table, 0 to 4 |
| `chain_get(slot)` | Slot 1 to 4 | A pointer to that board's details, or a null pointer if the slot is empty |

`chain_board_t` holds `address` (0 for an empty slot), `type`, `input_count` and `fw_version`.

## How it works

Call these from the main loop only, with the tick running. The [module manager](module_manager.c.md) makes these calls in the real firmware, in this pattern:

```c
/* module_manager_init() */
chain_init();
chain_scan_all();

/* module_manager_task(), every SCAN_INTERVAL_MS */
slot = chain_scan_step(SCAN_PROBES_PER_STEP);   /* 8 addresses */

/* when a board fails too many polls */
chain_remove(slot);
```

Slots can have gaps: removing the board in slot 2 leaves slots 1, 3 and 4 as they were. The next board found takes the lowest free slot.
