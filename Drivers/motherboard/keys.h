/*
 * keys.h - Scanner for the motherboard's own 8 key switches on RA0..RA7.
 *
 * Wiring it into the firmware:
 *   - call keys_init() at boot
 *   - call keys_task() on every main loop pass; it does its own 1 ms timing
 *
 * Each debounced change is reported as [01][00][index][value] (slot 0). If the
 * report queue is full, the change is held back and sent on a later scan, so a
 * busy PC doesn't lose key presses.
 */
#ifndef KEYS_H
#define KEYS_H

void keys_init(void);

/* Main loop only. */
void keys_task(void);

#endif /* KEYS_H */
