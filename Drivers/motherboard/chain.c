/*
 * chain.c - See chain.h.
 *
 * The hardware has no switch between boards, so every board hears every
 * transaction. Each board having its own address is what keeps their replies
 * apart. Physical order can't be detected; the PC identifies boards by address.
 */
#include "motherboard/chain.h"
#include "motherboard/daughter_protocol.h"
#include "common/protocol.h"

static chain_board_t s_slots[MAX_SLOTS];
static uint8_t s_next_addr;

static bool address_in_table(uint8_t addr)
{
    uint8_t i;

    for (i = 0u; i < MAX_SLOTS; i++) {
        if (s_slots[i].address == addr) {
            return true;
        }
    }
    return false;
}

static uint8_t free_slot(void)
{
    uint8_t i;

    for (i = 0u; i < MAX_SLOTS; i++) {
        if (s_slots[i].address == 0u) {
            return (uint8_t)(i + 1u);
        }
    }
    return 0u;
}

/* Probes one address and adds the board if it answers properly. Returns its
 * slot, or 0. */
static uint8_t try_address(uint8_t addr)
{
    dp_info_t info;
    uint8_t slot;

    if (address_in_table(addr) || (dp_probe(addr) != I2C_OK)) {
        return 0u;
    }
    /* A board that ACKs but reads back wrongly isn't added. The next sweep will
     * try it again. */
    if (dp_read_info(addr, &info) != I2C_OK) {
        return 0u;
    }
    slot = free_slot();
    if (slot == 0u) {
        return 0u;
    }
    s_slots[slot - 1u].address = addr;
    s_slots[slot - 1u].type = info.type;
    s_slots[slot - 1u].input_count = info.count;
    s_slots[slot - 1u].fw_version = info.fw_version;
    return slot;
}

static void advance(void)
{
    s_next_addr = (s_next_addr >= I2C_ADDR_MAX) ? I2C_ADDR_MIN : (uint8_t)(s_next_addr + 1u);
}

void chain_init(void)
{
    uint8_t i;

    for (i = 0u; i < MAX_SLOTS; i++) {
        s_slots[i].address = 0u;
    }
    s_next_addr = I2C_ADDR_MIN;
}

void chain_scan_all(void)
{
    uint8_t addr;

    for (addr = I2C_ADDR_MIN; addr <= I2C_ADDR_MAX; addr++) {
        if (free_slot() == 0u) {
            break;
        }
        (void)try_address(addr);
    }
    s_next_addr = I2C_ADDR_MIN;
}

uint8_t chain_scan_step(uint8_t probes)
{
    uint8_t slot;

    while ((probes > 0u) && (free_slot() != 0u)) {
        slot = try_address(s_next_addr);
        advance();
        probes--;
        if (slot != 0u) {
            return slot;
        }
    }
    return 0u;
}

void chain_remove(uint8_t slot)
{
    if ((slot >= 1u) && (slot <= MAX_SLOTS)) {
        s_slots[slot - 1u].address = 0u;
    }
}

uint8_t chain_count(void)
{
    uint8_t i;
    uint8_t n = 0u;

    for (i = 0u; i < MAX_SLOTS; i++) {
        if (s_slots[i].address != 0u) {
            n++;
        }
    }
    return n;
}

const chain_board_t *chain_get(uint8_t slot)
{
    if ((slot < 1u) || (slot > MAX_SLOTS) || (s_slots[slot - 1u].address == 0u)) {
        return 0;
    }
    return &s_slots[slot - 1u];
}
