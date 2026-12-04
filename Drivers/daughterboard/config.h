/*
 * config.h - The daughter board's I2C address and input type, written to its
 * data EEPROM when the board is programmed.
 *
 * Every board needs its own address, so each one is programmed individually.
 * Either build with both of these defined, which puts the values into the .hex
 * file's EEPROM section:
 *
 *     -DBOARD_I2C_ADDR=0x22 -DBOARD_INPUT_TYPE=1
 *
 * or build without them and set EEPROM bytes 0..2 to [C5][address][type] in
 * MPLAB IPE before programming. Keep a list of which address each board got:
 * two boards with the same address corrupt each other's replies.
 */
#ifndef CONFIG_H
#define CONFIG_H

#include <stdint.h>
#include <stdbool.h>

/* Reads the stored configuration. Returns false, leaving the outputs alone, if
 * the EEPROM is blank or holds an invalid address or type. */
bool config_load(uint8_t *i2c_addr, uint8_t *input_type);

#endif /* CONFIG_H */
