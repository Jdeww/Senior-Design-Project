/*
 * debounce.c - See debounce.h.
 */
#include "common/debounce.h"

void debounce_init(debounce_t *d, uint8_t initial)
{
    uint8_t i;

    d->stable = initial;
    for (i = 0u; i < 8u; i++) {
        d->count[i] = 0u;
    }
}

uint8_t debounce_update(debounce_t *d, uint8_t raw, uint8_t scans)
{
    uint8_t changed = 0u;
    uint8_t differs = (uint8_t)(raw ^ d->stable);
    uint8_t mask = 1u;
    uint8_t i;

    for (i = 0u; i < 8u; i++) {
        if ((differs & mask) == 0u) {
            /* Back at the stable level: any bounce so far is forgotten. */
            d->count[i] = 0u;
        } else {
            d->count[i]++;
            if (d->count[i] >= scans) {
                d->count[i] = 0u;
                d->stable ^= mask;
                changed |= mask;
            }
        }
        mask = (uint8_t)(mask << 1);
    }
    return changed;
}
