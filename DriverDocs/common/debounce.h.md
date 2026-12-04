# debounce.h

Source: `Drivers/common/debounce.h`
Implementation: [debounce.c](debounce.c.md)

## What it does

Declares a small debouncer for up to 8 digital inputs at once. Both boards use it: the motherboard's [key scanner](../motherboard/keys.c.md), and the daughter's key, encoder button and cockpit switch drivers in [inputs.c](../daughterboard/inputs.c.md).

## Inputs and outputs

| Function | Inputs | Output |
|---|---|---|
| `debounce_init(d, initial)` | The debouncer; the starting levels, one bit per input | None |
| `debounce_update(d, raw, scans)` | The debouncer; this scan's raw levels; how many matching scans a change needs | A mask of the bits whose stable state changed on this scan |

`debounce_t` holds `stable`, the debounced levels, and a scan counter for each of the 8 inputs. Read `d.stable` for the current debounced state.

## How it works

Call `debounce_update()` once per scan, usually every 1 ms, from the main loop. Each `debounce_t` is independent, so a board can keep as many as it needs.

| Caller | `scans` | Debounce time |
|---|---|---|
| Keys and encoder buttons | `KEY_DEBOUNCE_SCANS` (5) | 5 ms |
| Cockpit switches | `COCKPIT_DEBOUNCE_MS` (20) | 20 ms |
