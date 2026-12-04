/*
 * i2c_slave.h - MSSP I2C slave on the board's fixed address, with the register
 * map and event FIFO.
 *
 * Wiring it into the firmware:
 *   - call i2c_slave_init() at boot with the address from config_load(), then
 *     set RCONbits.IPEN and enable interrupts
 *   - in the high-priority ISR: if (PIR1bits.SSPIF) i2c_slave_isr();
 *
 * Registers auto-increment during a read, so several can be read in one
 * transaction. The event stream only runs when a read starts at REG_EVENTS.
 */
#ifndef I2C_SLAVE_H
#define I2C_SLAVE_H

#include <stdint.h>
#include <stdbool.h>
#include "common/protocol.h"

#define I2C_SLAVE_SNAPSHOT_COUNT    SNAPSHOT_MAX

/* address is the 7-bit address, 0x08..0x77. */
void i2c_slave_init(uint8_t address, uint8_t input_type, uint8_t input_count);
void i2c_slave_isr(void);

/* Main loop only. Returns false if the FIFO is full and the event was not queued. */
bool i2c_slave_push_event(uint8_t index, uint8_t value);

/* Main loop only. Sets the value of input n readable at REG_SNAPSHOT_BASE + n. */
void i2c_slave_set_snapshot(uint8_t input, uint8_t value);

#endif /* I2C_SLAVE_H */
