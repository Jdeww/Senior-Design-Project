/*
 * main.c - Daughter board startup, interrupt handlers and main loop.
 *
 * The board reads its I2C address and input type from EEPROM (see config.h),
 * joins the bus on that address, and runs the driver for its input type. A board
 * that has not been given a configuration stays off the bus, because answering
 * on a guessed address could clash with another board.
 *
 * Build with BRINGUP_TICK_PIN defined to toggle the test pin in board.h on every
 * tick. A scope should show a 500 Hz square wave, 1 ms high and 1 ms low. The
 * test pin is a placeholder that shares RA1 with an input on every board type,
 * so test builds leave the input drivers out.
 */
#include "daughterboard/board.h"
#include "daughterboard/config.h"
#include "daughterboard/i2c_slave.h"
#include "daughterboard/inputs.h"
#include "common/clock.h"
#include "common/protocol.h"
#include "common/system_tick.h"

void __interrupt(high_priority) high_isr(void)
{
    if (PIR1bits.SSPIF) {
        i2c_slave_isr();
    }
}

void __interrupt(low_priority) low_isr(void)
{
    if (PIR1bits.TMR2IF) {
        tick_isr();
    }
}

void main(void)
{
    uint8_t address = 0u;
    uint8_t input_type = INPUT_TYPE_NONE;
    bool configured;
#ifdef BRINGUP_TICK_PIN
    uint8_t last_tick = 0u;
#endif

    if (!clock_init()) {
        /* Nothing that follows can work at the wrong clock speed. */
        for (;;) {
        }
    }

#ifdef BRINGUP_TICK_PIN
    BRINGUP_ANS = 0;
    BRINGUP_LAT = 0;
    BRINGUP_TRIS = 0;
#endif

    tick_init();
    configured = config_load(&address, &input_type);
    if (configured) {
        i2c_slave_init(address, input_type, inputs_count(input_type));
    }

    RCONbits.IPEN = 1;
    INTCONbits.GIEH = 1;
    INTCONbits.GIEL = 1;

    /* After interrupts are on, so the tick is running for the slider's start-up
     * readings and the starting snapshots can be published. */
#ifndef BRINGUP_TICK_PIN
    if (configured) {
        inputs_init(input_type);
    }
#endif

    for (;;) {
#ifndef BRINGUP_TICK_PIN
        if (configured) {
            inputs_task();
        }
#endif

#ifdef BRINGUP_TICK_PIN
        if ((uint8_t)g_ms != last_tick) {
            last_tick = (uint8_t)g_ms;
            BRINGUP_LAT = !BRINGUP_LAT;
        }
#endif
    }
}
