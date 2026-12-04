# debounce.c

Source: `Drivers/common/debounce.c`
Interface: [debounce.h](debounce.h.md)

## What it does

Turns noisy switch readings into clean on/off states. A contact bounces for a few milliseconds when it closes or opens, so a single press can read as several. This file only accepts a new level once it has read the same way on several scans in a row.

## Inputs and outputs

The function-level inputs and outputs are listed in [debounce.h](debounce.h.md). It touches no hardware; the caller passes in the raw levels.

## How it works

For each of the 8 bits on every scan:

| Raw level vs. stable level | Action |
|---|---|
| Same | Clear that input's counter. Any bounce so far is forgotten. |
| Different | Add 1 to the counter. When it reaches `scans`, flip the stable bit, clear the counter, and set the bit in the returned mask. |

So a change counts only after `scans` matching scans in a row, and a bounce back to the old level restarts the count.

## Testing

Run in the MPLAB X simulator as part of the daughter input test (see [inputs.c](../daughterboard/inputs.c.md)). All checks passed.

| Check | Result |
|---|---|
| No change after 4 matching scans, a change on the 5th | Pass |
| A bounce back to the old level restarts the count | Pass |
