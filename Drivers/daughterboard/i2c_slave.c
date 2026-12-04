/*
 * i2c_slave.c - See i2c_slave.h.
 *
 * The board answers only on its own fixed address, so there is no handshake:
 * a write sets the register pointer, and a read returns registers from there,
 * or the event stream if the read starts at REG_EVENTS.
 */
#include "daughterboard/board.h"
#include "daughterboard/i2c_slave.h"
#include "common/protocol.h"

#define SSPCON1_SLAVE       0x36u   /* SSPEN = 1, CKP = 1, SSPM = 0110 (7-bit)  */
#define SSPSTAT_100KHZ      0x80u   /* SMP = 1: slew control off below 400 kHz  */
#define SSP_ADDR(a)         ((uint8_t)((a) << 1))

#define FIFO_MASK           (EVENT_FIFO_DEPTH - 1u)
#define READ_PAD            0xFFu

/* Current transaction, used only by the interrupt. */
static bool    s_reg_selected;      /* the first write byte has set s_reg */
static uint8_t s_reg;
static bool    s_in_stream;
static bool    s_stream_on_value;
static bool    s_stream_value_sent;
static uint8_t s_stream_left;

/* Fixed at init. */
static uint8_t s_address;
static uint8_t s_input_type;
static uint8_t s_input_count;

static volatile uint8_t s_snapshot[I2C_SLAVE_SNAPSHOT_COUNT];

/* Event FIFO. The main loop only writes head and the interrupt only writes
 * tail. Both run freely and wrap, so head - tail is always the count. */
static volatile uint8_t s_fifo_index[EVENT_FIFO_DEPTH];
static volatile uint8_t s_fifo_value[EVENT_FIFO_DEPTH];
static volatile uint8_t s_fifo_head;
static volatile uint8_t s_fifo_tail;

void i2c_slave_init(uint8_t address, uint8_t input_type, uint8_t input_count)
{
    uint8_t i;

    s_address = address;
    s_input_type = input_type;
    s_input_count = input_count;
    s_reg = 0u;
    for (i = 0u; i < I2C_SLAVE_SNAPSHOT_COUNT; i++) {
        s_snapshot[i] = READ_PAD;
    }

    I2C_SDA_ANS = 0;
    I2C_SCL_ANS = 0;
    I2C_SDA_TRIS = 1;
    I2C_SCL_TRIS = 1;

    SSP1ADD = SSP_ADDR(address);
    SSP1MSK = 0xFFu;
    SSP1STAT = SSPSTAT_100KHZ;
    SSP1CON2 = 0;
    SSP1CON2bits.SEN = 1;       /* hold the clock after every byte           */
    SSP1CON3 = 0;
    SSP1CON1 = SSPCON1_SLAVE;

    PIR1bits.SSPIF = 0;
    IPR1bits.SSPIP = 1;         /* high priority                             */
    PIE1bits.SSPIE = 1;
}

/* ---------------------------------------------------------------- reading */

static uint8_t read_register(uint8_t reg)
{
    if ((reg >= REG_SNAPSHOT_BASE) && (reg < (REG_SNAPSHOT_BASE + I2C_SLAVE_SNAPSHOT_COUNT))) {
        return s_snapshot[reg - REG_SNAPSHOT_BASE];
    }
    switch (reg) {
        case REG_INPUT_TYPE:  return s_input_type;
        case REG_INPUT_COUNT: return s_input_count;
        case REG_FW_VERSION:  return FW_VERSION;
        case REG_ID_HI:       return 0x00u;
        case REG_ID_LO:       return s_address;
        case REG_EVENTS:      return (uint8_t)(s_fifo_head - s_fifo_tail);
        default:              return READ_PAD;
    }
}

/* Called only after the master ACKs the previous byte. An event leaves the FIFO
 * once its value byte has been ACKed, so a read that fails at any point leaves
 * the unconfirmed event queued to be sent again on the next poll. */
static uint8_t next_stream_byte(void)
{
    uint8_t slot;

    if (s_stream_value_sent) {
        s_stream_value_sent = false;
        s_fifo_tail = (uint8_t)(s_fifo_tail + 1u);
        s_stream_left--;
    }
    if (s_stream_left == 0u) {
        return READ_PAD;
    }
    slot = s_fifo_tail & FIFO_MASK;
    if (!s_stream_on_value) {
        s_stream_on_value = true;
        return s_fifo_index[slot];
    }
    s_stream_on_value = false;
    s_stream_value_sent = true;
    return s_fifo_value[slot];
}

static uint8_t next_read_byte(void)
{
    uint8_t out;

    if (s_in_stream) {
        return next_stream_byte();
    }
    out = read_register(s_reg);
    s_reg++;
    return out;
}

/* Called on a read address match. */
static void begin_read(void)
{
    s_in_stream = (s_reg == REG_EVENTS);
    if (s_in_stream) {
        s_stream_on_value = false;
        s_stream_value_sent = false;
        s_stream_left = (uint8_t)(s_fifo_head - s_fifo_tail);
        SSP1BUF = s_stream_left;
    } else {
        SSP1BUF = next_read_byte();
    }
    SSP1CON1bits.CKP = 1;
}

/* ---------------------------------------------------------------- interrupt */

void i2c_slave_isr(void)
{
    uint8_t value;

    PIR1bits.SSPIF = 0;

    if (SSP1CON1bits.SSPOV || SSP1CON1bits.WCOL) {
        (void)SSP1BUF;
        SSP1CON1bits.SSPOV = 0;
        SSP1CON1bits.WCOL = 0;
        SSP1CON1bits.CKP = 1;
        return;
    }

    if (!SSP1STATbits.D_nA) {
        (void)SSP1BUF;          /* the address byte; reading it clears BF */
        if (SSP1STATbits.R_nW) {
            begin_read();
        } else {
            s_reg_selected = false;
            SSP1CON1bits.CKP = 1;
        }
    } else if (SSP1STATbits.R_nW) {
        /* ACKSTAT set means the master NACKed: the read is over, send nothing. */
        if (!SSP1CON2bits.ACKSTAT) {
            SSP1BUF = next_read_byte();
        }
        SSP1CON1bits.CKP = 1;
    } else if (SSP1STATbits.BF) {
        /* The first byte written selects the register. Any further bytes are
         * ignored; nothing on this board is writable. */
        value = SSP1BUF;
        if (!s_reg_selected) {
            s_reg = value;
            s_reg_selected = true;
        }
        SSP1CON1bits.CKP = 1;
    } else {
        /* A master NACK can also land here: R_nW is only valid up to a NACK,
         * and no byte was received. Nothing to do but release the clock. */
        SSP1CON1bits.CKP = 1;
    }
}

/* ---------------------------------------------------------------- main loop */

bool i2c_slave_push_event(uint8_t index, uint8_t value)
{
    uint8_t head = s_fifo_head;
    uint8_t slot;

    if ((uint8_t)(head - s_fifo_tail) >= EVENT_FIFO_DEPTH) {
        return false;
    }
    slot = head & FIFO_MASK;
    s_fifo_index[slot] = index;
    s_fifo_value[slot] = value;
    s_fifo_head = (uint8_t)(head + 1u);     /* publish only after the data */
    return true;
}

void i2c_slave_set_snapshot(uint8_t input, uint8_t value)
{
    if (input < I2C_SLAVE_SNAPSHOT_COUNT) {
        s_snapshot[input] = value;
    }
}
