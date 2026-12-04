/*
 * inputs.h - The daughter board's input drivers: key switches, rotary encoders,
 * slide potentiometers and three-position cockpit switches. Only the driver for
 * the board's stored input type runs.
 *
 * Wiring it into the firmware:
 *   - call inputs_init() at boot with the stored type, after tick_init() and
 *     i2c_slave_init(), so the starting snapshot values can be published
 *   - call inputs_task() on every main loop pass; it does its own 1 ms timing
 *
 * Events go into the I2C slave's FIFO with i2c_slave_push_event(). If the FIFO
 * is full, a change is held back and retried on the next scan, so nothing is
 * lost while the motherboard catches up.
 */
#ifndef INPUTS_H
#define INPUTS_H

#include <stdint.h>

/* Sets up the pins for this input type and reads the starting state. */
void inputs_init(uint8_t input_type);

/* Main loop only. */
void inputs_task(void);

/* The number of inputs the type reports, for register 0x01. */
uint8_t inputs_count(uint8_t input_type);

#endif /* INPUTS_H */
