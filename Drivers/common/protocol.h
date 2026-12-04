/*
 * protocol.h - Constants shared by the motherboard and daughter board firmware.
 *
 * Both firmwares include this file, so every byte value, address and timing
 * that the two sides must agree on lives here and nowhere else.
 *
 * Sources: "Macro Pad Firmware Driver Summary" (updated Dec 4, 2026), and the
 * Final Design Review slides (Dec 2026) for input counts and pins.
 */
#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>

/* ------------------------------------------------------------------------ */
/* Firmware                                                                 */
/* ------------------------------------------------------------------------ */
#define FW_VERSION                  0x02u   /* 2 = fixed addresses           */

/* ------------------------------------------------------------------------ */
/* I2C bus                                                                  */
/* ------------------------------------------------------------------------ */
/* 100 kHz is more forgiving of pogo pins and long chains. */
#define I2C_BUS_HZ                  100000UL

/* Each daughter has its own fixed 7-bit address, written to its EEPROM when it
 * is programmed. 0x00..0x07 and 0x78..0x7F are reserved by the I2C standard. */
#define I2C_ADDR_MIN                0x08u
#define I2C_ADDR_MAX                0x77u
#define I2C_ADDR_IS_VALID(a)        (((a) >= I2C_ADDR_MIN) && ((a) <= I2C_ADDR_MAX))

/* Boards found on the bus are given slots 1..4 in the order they are found.
 * Slot 0 is the motherboard's own keys and only appears in reports. */
#define MAX_SLOTS                   4u
#define SLOT_MOTHERBOARD            0u

/* ------------------------------------------------------------------------ */
/* Daughter register map (at the board's own address)                       */
/* ------------------------------------------------------------------------ */
#define REG_INPUT_TYPE              0x00u   /* 1..4                          */
#define REG_INPUT_COUNT             0x01u
#define REG_FW_VERSION              0x02u
#define REG_ID_HI                   0x03u   /* always 0x00                   */
#define REG_ID_LO                   0x04u   /* the board's own I2C address   */
#define REG_EVENTS                  0x05u   /* [count] then [index][value]...*/
#define REG_SNAPSHOT_BASE           0x20u   /* 0x20 + n = current value of n */
#define SNAPSHOT_MAX                8u      /* registers 0x20..0x27          */

#define EVENT_FIFO_DEPTH            16u     /* entries of [index][value]     */

/* Reading REG_EVENTS: the master ACKs every value byte, which is what removes
 * that event from the FIFO. If any events were read, it then reads one extra
 * byte and NACKs it to end the read. */

/* ------------------------------------------------------------------------ */
/* Daughter configuration in its data EEPROM, written at programming         */
/* ------------------------------------------------------------------------ */
#define CFG_EE_MAGIC                0x00u   /* holds CFG_MAGIC when set up   */
#define CFG_EE_I2C_ADDR             0x01u
#define CFG_EE_INPUT_TYPE           0x02u
#define CFG_MAGIC                   0xC5u

/* ------------------------------------------------------------------------ */
/* Input types                                                              */
/* ------------------------------------------------------------------------ */
#define INPUT_TYPE_NONE             0u
#define INPUT_TYPE_KEYS             1u
#define INPUT_TYPE_ENCODER          2u
#define INPUT_TYPE_SLIDER           3u
#define INPUT_TYPE_COCKPIT          4u
#define INPUT_TYPE_IS_VALID(t)      (((t) >= INPUT_TYPE_KEYS) && ((t) <= INPUT_TYPE_COCKPIT))

/* One PCB, one input family fitted per board. The motherboard has 8 keys. */
#define INPUT_COUNT_KEYS            8u
#define ENCODER_COUNT               3u      /* encoders per board            */
#define INPUT_COUNT_ENCODER         6u      /* a detent count + button each  */
#define INPUT_COUNT_SLIDER          2u
#define INPUT_COUNT_COCKPIT         4u      /* all three-position            */

/* Encoder indices are interleaved: encoder n (0..2) reports its signed 8-bit
 * detent count at 2n and its button at 2n + 1. A positive count means A led B. */
#define ENCODER_IDX_DETENTS(n)      ((uint8_t)((n) * 2u))
#define ENCODER_IDX_BUTTON(n)       ((uint8_t)(((n) * 2u) + 1u))
#define ENCODER_IDX_IS_BUTTON(i)    (((i) & 1u) != 0u)

/* Cockpit switch values: the position the switch is in. */
#define COCKPIT_POS_1               1u
#define COCKPIT_POS_2               2u
#define COCKPIT_POS_3               3u

/* ------------------------------------------------------------------------ */
/* USB reports (device -> PC, 8 bytes, unused bytes 0)                      */
/* ------------------------------------------------------------------------ */
#define USB_REPORT_LEN              8u

#define RPT_INPUT_EVENT             0x01u   /* [01][slot][index][value]      */
#define RPT_ATTACH                  0x02u   /* [02][slot][00][addr][type][count] */
#define RPT_DETACH                  0x03u   /* [03][slot][00][addr]          */
#define RPT_CHAIN_RESET             0x04u   /* [04]                          */
#define RPT_CHAIN_COMPLETE          0x05u   /* [05][board count]             */
#define RPT_FW_VERSION              0x06u   /* [06][version], answers 0x11   */

/* PC -> device (OUT) commands */
#define CMD_LIST_MODULES            0x10u
#define CMD_FW_VERSION              0x11u

#define USB_HID_USAGE_PAGE          0xFF00u /* vendor-defined                */

/* ------------------------------------------------------------------------ */
/* Timing (ms unless noted)                                                 */
/* ------------------------------------------------------------------------ */
#define TICK_MS                     1u      /* Timer2 system tick            */
#define KEY_DEBOUNCE_SCANS          5u      /* 5 matching 1 ms scans         */

/* Motherboard */
#define POLL_INTERVAL_MS            5u      /* read events from each board   */
#define SCAN_INTERVAL_MS            5u      /* probe a few more addresses    */
#define SCAN_PROBES_PER_STEP        8u      /* full sweep about every 70 ms  */
#define I2C_TIMEOUT_MS              2u      /* every MSSP wait               */
#define NACK_LIMIT                  2u      /* failed polls -> board removed */
#define BUS_RECOVERY_CLOCKS         9u

/* Daughter */
#define COCKPIT_DEBOUNCE_MS         20u
#define SLIDER_SAMPLE_MS            2u      /* each slider every 4 ms        */
#define SLIDER_HYSTERESIS           2u      /* +/- counts                    */
#define ENCODER_REPORT_MS           5u      /* queue a detent count at most this often */
/* PEC11L-4220F-S0015: 15 quadrature pulses and 30 detents per turn, so 60
 * A/B edges per turn and 2 per detent. */
#define ENCODER_COUNTS_PER_DETENT   2u

#endif /* PROTOCOL_H */
