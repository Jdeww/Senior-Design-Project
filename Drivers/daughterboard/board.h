/*
 * board.h - Daughter board clock and pins.
 */
#ifndef BOARD_H
#define BOARD_H

#include <xc.h>
#include <stdint.h>

/* 16 MHz internal oscillator, no PLL. */
#define _XTAL_FREQ      16000000UL

/* MSSP I2C pins (fixed by the chip). */
#define I2C_SDA_ANS     ANSELBbits.ANSB0
#define I2C_SDA_TRIS    TRISBbits.TRISB0
#define I2C_SCL_ANS     ANSELBbits.ANSB1
#define I2C_SCL_TRIS    TRISBbits.TRISB1

/*
 * Input pins, from the Final Design Review slides. Every board uses the same
 * PCB with one input family fitted. Each input has a 10k pull-up to 3.3 V, a 1k
 * series resistor and 0.1 uF to ground, and reads low when pressed or closed.
 *
 *   Keys (8)        key n = RA(n), n = 0..7
 *   Encoders (3)    encoder n = 0..2: A = RB(2+n), B = RC(n), button = RA(n)
 *   Switches (4)    switch n = 0..3: RA(n) and RA(n+4), three-position
 *                     position 1: RA(n) high, RA(n+4) low
 *                     position 2: both high
 *                     position 3: RA(n) low,  RA(n+4) high
 *   Sliders (2)     slider n = RA(n) = AN(n), n = 0..1, a 10k pot whose wiper
 *                   also has the 10k pull-up (corrected for in inputs.c)
 *
 * The slides give the pins each family uses and the full wiring of key 1,
 * encoder 1, switch 1 and slider 1. The order of the others is assumed to
 * follow the same pattern; check it against the schematic.
 *
 * There is no chain gate in the hardware, so there is no gate pin.
 */

/* Keys and cockpit switches: all 8 bits of PORTA. */
#define INPUT_PORT_A        PORTA

/* Encoders: bit n of each of these is encoder n (0..2). */
#define ENC_A_BITS()        ((uint8_t)((PORTB >> 2) & 0x07u))   /* RB2..RB4 */
#define ENC_B_BITS()        ((uint8_t)(PORTC & 0x07u))          /* RC0..RC2 */
#define ENC_BUTTON_BITS()   ((uint8_t)(PORTA & 0x07u))          /* RA0..RA2 */
#define ENC_PORTB_MASK      0x1Cu
#define ENC_PORTC_MASK      0x07u
#define ENC_PORTA_MASK      0x07u

/* Sliders: ADC channel n is AN(n) on RA(n). */
#define SLIDER_PORTA_MASK   0x03u

/* Scope test pin, driven only in builds with BRINGUP_TICK_PIN defined.
 * PLACEHOLDER PIN: RA1 is an input on every board type (key 2, encoder 2's
 * button, switch 2, slider 2). Move this to a pin the schematic leaves free
 * before running the test with inputs fitted. */
#define BRINGUP_ANS     ANSELAbits.ANSA1
#define BRINGUP_TRIS    TRISAbits.TRISA1
#define BRINGUP_LAT     LATAbits.LATA1

#endif /* BOARD_H */
