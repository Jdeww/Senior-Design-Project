/*
 * config.c - See config.h.
 */
#include "daughterboard/board.h"
#include "daughterboard/config.h"
#include "common/eeprom.h"
#include "common/protocol.h"

#if defined(BOARD_I2C_ADDR) && defined(BOARD_INPUT_TYPE)
    #if !I2C_ADDR_IS_VALID(BOARD_I2C_ADDR)
        #error "config: BOARD_I2C_ADDR must be 0x08..0x77"
    #endif
    #if !INPUT_TYPE_IS_VALID(BOARD_INPUT_TYPE)
        #error "config: BOARD_INPUT_TYPE must be 1 (keys) to 4 (cockpit switches)"
    #endif
    /* Placed in the .hex file's EEPROM section (0xF00000 on PIC18), so
     * programming the board writes it to EEPROM bytes 0..2 = [C5][addr][type].
     * XC8's __EEPROM_DATA() macro isn't available for PIC18 in C99 mode, so this
     * uses an assembler psect instead. The order must match CFG_EE_* in
     * protocol.h. */
    #define CONFIG_STR2(x)  #x
    #define CONFIG_STR(x)   CONFIG_STR2(x)
    asm("\tpsect eeprom_data,class=EEDATA,noexec");
    asm("\tdb 0xC5," CONFIG_STR(BOARD_I2C_ADDR) "," CONFIG_STR(BOARD_INPUT_TYPE));
    #if CFG_MAGIC != 0xC5u
        #error "config: update the magic byte in the asm line above"
    #endif
#elif defined(BOARD_I2C_ADDR) || defined(BOARD_INPUT_TYPE)
    #error "config: define both BOARD_I2C_ADDR and BOARD_INPUT_TYPE, or neither"
#endif

bool config_load(uint8_t *i2c_addr, uint8_t *input_type)
{
    uint8_t addr;
    uint8_t type;

    if (eeprom_read_byte(CFG_EE_MAGIC) != CFG_MAGIC) {
        return false;
    }
    addr = eeprom_read_byte(CFG_EE_I2C_ADDR);
    type = eeprom_read_byte(CFG_EE_INPUT_TYPE);
    if (!I2C_ADDR_IS_VALID(addr) || !INPUT_TYPE_IS_VALID(type)) {
        return false;
    }
    *i2c_addr = addr;
    *input_type = type;
    return true;
}
