/*
 * debounce.h - Debounces up to 8 digital inputs at once, used on both boards.
 *
 * Call debounce_update() once per scan with the raw input levels. A bit only
 * changes in the stable state after it has read the same new value on
 * `scans` scans in a row, so contact bounce shorter than that is ignored.
 *
 * Main loop only. Each debounce_t is independent.
 */
#ifndef DEBOUNCE_H
#define DEBOUNCE_H

#include <stdint.h>

typedef struct {
    uint8_t stable;         /* the debounced levels, one bit per input  */
    uint8_t count[8];       /* matching scans so far for each input     */
} debounce_t;

/* Starts every input in the given state, with no change pending. */
void debounce_init(debounce_t *d, uint8_t initial);

/* Feeds one scan of raw levels. Returns a mask of the bits whose stable state
 * changed on this scan. */
uint8_t debounce_update(debounce_t *d, uint8_t raw, uint8_t scans);

#endif /* DEBOUNCE_H */
