/*
 * keys.c - See keys.h.
 *
 * Each key has a 10k pull-up, a 1k series resistor and 0.1 uF to ground, and
 * reads low when pressed. A change counts after KEY_DEBOUNCE_SCANS matching
 * 1 ms scans.
 */
#include "motherboard/board.h"
#include "motherboard/keys.h"
#include "motherboard/report_queue.h"
#include "common/debounce.h"
#include "common/protocol.h"
#include "common/system_tick.h"

static debounce_t s_db;
static uint8_t s_reported;      /* the key states the PC has been sent */
static uint8_t s_last_tick;

void keys_init(void)
{
    KEYS_ANSEL = 0x00u;
    KEYS_TRIS = 0xFFu;
    debounce_init(&s_db, 0u);   /* start released */
    s_reported = 0u;
    s_last_tick = (uint8_t)g_ms;
}

void keys_task(void)
{
    uint8_t tick = (uint8_t)g_ms;
    uint8_t pending;
    uint8_t mask;
    uint8_t key;

    if (tick == s_last_tick) {
        return;
    }
    /* If the loop fell behind, scan once now; the debounce only needs regular
     * scans, not one for every missed tick. */
    s_last_tick = tick;

    (void)debounce_update(&s_db, (uint8_t)~KEYS_PORT, KEY_DEBOUNCE_SCANS);

    pending = (uint8_t)(s_db.stable ^ s_reported);
    for (key = 0u; key < INPUT_COUNT_KEYS; key++) {
        mask = (uint8_t)(1u << key);
        if ((pending & mask) != 0u) {
            if (!report_push_input(SLOT_MOTHERBOARD, key,
                                   ((s_db.stable & mask) != 0u) ? 1u : 0u)) {
                return;     /* queue full: retry on the next scan */
            }
            s_reported ^= mask;
        }
    }
}
