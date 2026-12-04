/*
 * daughter_protocol.c - See daughter_protocol.h.
 */
#include "motherboard/daughter_protocol.h"
#include "common/protocol.h"

#define REG_INFO_LEN    5u      /* REG_INPUT_TYPE through REG_ID_LO */

i2c_status_t dp_probe(uint8_t addr)
{
    if (!I2C_ADDR_IS_VALID(addr)) {
        return I2C_BAD_DATA;
    }
    return i2c_write(addr, 0, 0u);
}

i2c_status_t dp_read_info(uint8_t addr, dp_info_t *info)
{
    uint8_t raw[REG_INFO_LEN];
    i2c_status_t status;

    if (!I2C_ADDR_IS_VALID(addr)) {
        return I2C_BAD_DATA;
    }
    /* The daughter's register pointer auto-increments across this read. */
    status = i2c_read_reg(addr, REG_INPUT_TYPE, raw, REG_INFO_LEN);
    if (status != I2C_OK) {
        return status;
    }
    info->type = raw[REG_INPUT_TYPE];
    info->count = raw[REG_INPUT_COUNT];
    info->fw_version = raw[REG_FW_VERSION];
    info->address = raw[REG_ID_LO];

    /* A board answering for an address it doesn't own, or a garbled read. */
    if ((raw[REG_ID_HI] != 0u) || (info->address != addr) || !INPUT_TYPE_IS_VALID(info->type)) {
        return I2C_BAD_DATA;
    }
    return I2C_OK;
}

i2c_status_t dp_read_snapshot(uint8_t addr, uint8_t input, uint8_t *value)
{
    if (!I2C_ADDR_IS_VALID(addr)) {
        return I2C_BAD_DATA;
    }
    return i2c_read_reg(addr, (uint8_t)(REG_SNAPSHOT_BASE + input), value, 1u);
}

i2c_status_t dp_read_events(uint8_t addr, dp_event_t *events, uint8_t max, uint8_t *count)
{
    i2c_status_t status;
    uint8_t available = 0u;
    uint8_t wanted;
    uint8_t received = 0u;
    uint8_t trailing;

    *count = 0u;
    if (!I2C_ADDR_IS_VALID(addr)) {
        return I2C_BAD_DATA;
    }

    status = i2c_begin_read_reg(addr, REG_EVENTS);
    if (status != I2C_OK) {
        return status;      /* i2c_begin_read_reg() already cleaned up */
    }

    /* The count byte decides whether to ACK, so look at it first. A count the
     * FIFO could never hold means the read is corrupt: end it without taking
     * any events, so nothing is lost. */
    status = i2c_receive(&available);
    if (status != I2C_OK) {
        return i2c_abort(status);
    }
    if (available > EVENT_FIFO_DEPTH) {
        wanted = 0u;
    } else {
        wanted = (available < max) ? available : max;
    }
    status = i2c_acknowledge(wanted > 0u);

    /* The ACK after a value byte tells the daughter it can remove that event,
     * so an event only counts as received once that ACK has gone out. */
    while ((status == I2C_OK) && (received < wanted)) {
        status = i2c_receive(&events[received].index);
        if (status == I2C_OK) {
            status = i2c_acknowledge(true);
        }
        if (status == I2C_OK) {
            status = i2c_receive(&events[received].value);
        }
        if (status == I2C_OK) {
            status = i2c_acknowledge(true);
        }
        if (status == I2C_OK) {
            received++;
        }
    }

    /* Every value byte was ACKed, so the read has to end on one extra byte. It
     * gets the NACK and its contents are ignored. */
    if ((status == I2C_OK) && (wanted > 0u)) {
        status = i2c_receive(&trailing);
        if (status == I2C_OK) {
            status = i2c_acknowledge(false);
        }
    }
    if (status == I2C_OK) {
        status = i2c_stop();
    }

    /* Report what arrived even on an error: the daughter has already removed
     * these events and will not send them again. */
    *count = received;
    if (status != I2C_OK) {
        return i2c_abort(status);
    }
    return (available > EVENT_FIFO_DEPTH) ? I2C_BAD_DATA : I2C_OK;
}
