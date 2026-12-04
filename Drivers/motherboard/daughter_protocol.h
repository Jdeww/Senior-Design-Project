/*
 * daughter_protocol.h - The daughter boards' registers as simple calls, so the
 * rest of the firmware never handles raw I2C bytes.
 *
 * Every board is addressed by its own fixed 7-bit address. Each call returns
 * I2C_OK or an error from i2c_master.h. Two results need particular handling:
 *   - I2C_NACK from dp_probe() just means no board has that address.
 *   - Any error from dp_read_events() counts toward NACK_LIMIT.
 */
#ifndef DAUGHTER_PROTOCOL_H
#define DAUGHTER_PROTOCOL_H

#include <stdint.h>
#include "motherboard/i2c_master.h"

typedef struct {
    uint8_t  type;
    uint8_t  count;
    uint8_t  fw_version;
    uint8_t  address;   /* what the board reports as its own address */
} dp_info_t;

typedef struct {
    uint8_t index;
    uint8_t value;
} dp_event_t;

/* All of these return I2C_BAD_DATA without touching the bus if addr is outside
 * 0x08..0x77. */

/* Sends the address alone. I2C_OK means a board acknowledged it. */
i2c_status_t dp_probe(uint8_t addr);

/* Reads registers 0x00..0x04. Returns I2C_BAD_DATA if the board reports a
 * different address or an unknown input type. */
i2c_status_t dp_read_info(uint8_t addr, dp_info_t *info);

i2c_status_t dp_read_snapshot(uint8_t addr, uint8_t input, uint8_t *value);

/* Reads up to max events into events[] and sets *count. Events beyond max stay
 * in the daughter's FIFO for the next poll.
 *
 * *count is valid even when this returns an error: process those events first,
 * because the daughter has already removed them and will not send them again. */
i2c_status_t dp_read_events(uint8_t addr, dp_event_t *events, uint8_t max, uint8_t *count);

#endif /* DAUGHTER_PROTOCOL_H */
