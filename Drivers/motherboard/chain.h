/*
 * chain.h - Finds daughter boards by scanning their fixed I2C addresses, and
 * keeps the table of which board is in each slot.
 *
 * Every daughter answers on its own address, written to it when it was
 * programmed. A board that acknowledges its address and reads back sensibly
 * gets the lowest free slot, 1 to MAX_SLOTS. The scan goes up from 0x08, so the
 * same set of boards gets the same slots at every power-up.
 *
 * Main loop only. The system tick must be running with interrupts enabled first.
 */
#ifndef CHAIN_H
#define CHAIN_H

#include <stdint.h>
#include <stdbool.h>

typedef struct {
    uint8_t address;    /* 0 = slot empty */
    uint8_t type;
    uint8_t input_count;
    uint8_t fw_version;
} chain_board_t;

/* Empties the table and starts the scan at the lowest address. */
void chain_init(void);

/* Probes every address once, adding each board found, until the table is full.
 * Blocks for about 15 to 20 ms. Use it at start-up. */
void chain_scan_all(void);

/* Probes up to `probes` more addresses, carrying on from where the last call
 * stopped and wrapping round. Addresses already in the table are skipped. Stops
 * early after adding one board. Returns that board's slot, or 0 if none was
 * added. Does nothing when the table is full. */
uint8_t chain_scan_step(uint8_t probes);

/* Empties a slot so its board can be found again later. */
void chain_remove(uint8_t slot);

uint8_t chain_count(void);

/* Returns the board in slot 1..MAX_SLOTS, or a null pointer if it is empty. */
const chain_board_t *chain_get(uint8_t slot);

#endif /* CHAIN_H */
