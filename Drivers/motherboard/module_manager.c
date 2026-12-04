/*
 * module_manager.c - See module_manager.h.
 *
 * Three rules keep the PC's view consistent:
 *
 * - A board is only polled once it has been announced, so the PC always gets its
 *   attach report before any of its events.
 *
 * - Events are only read when the queue has room for them. Otherwise they wait in
 *   the daughter's FIFO, so a slow PC does not lose them. Polling continues with
 *   room for none, because the poll is also how a dropped board is noticed.
 *
 * - A lost board is only removed once its releases and detach report all fit in
 *   the queue, so nothing already queued is ever thrown away.
 */
#include "motherboard/module_manager.h"
#include "motherboard/chain.h"
#include "motherboard/daughter_protocol.h"
#include "motherboard/report_queue.h"
#include "common/protocol.h"
#include "common/system_tick.h"

#define MAX_HELD_INPUTS     8u

/* Removing a board must be able to fit: a release per held input and a detach. */
#if REPORT_QUEUE_DEPTH < (MAX_HELD_INPUTS + 1u)
    #error "module_manager: report queue is too small to remove a board"
#endif

static uint8_t  s_held[MAX_SLOTS];          /* one bit per held input     */
static uint8_t  s_failures[MAX_SLOTS];      /* failed polls in a row      */
static bool     s_announced[MAX_SLOTS];     /* the PC knows about it      */
static bool     s_complete_due;
static bool     s_replay_due;               /* PC asked to list modules   */
static uint16_t s_last_poll;
static uint16_t s_last_scan;

static dp_event_t s_events[EVENT_FIFO_DEPTH];

static uint8_t snapshots_to_send(const chain_board_t *board)
{
    if ((board->type != INPUT_TYPE_SLIDER) && (board->type != INPUT_TYPE_COCKPIT)) {
        return 0u;
    }
    return (board->input_count < SNAPSHOT_MAX) ? board->input_count : SNAPSHOT_MAX;
}

static void reset_slot_state(uint8_t slot)
{
    s_held[slot - 1u] = 0u;
    s_failures[slot - 1u] = 0u;
    s_announced[slot - 1u] = false;
}

/* Sends an attach report for each board the PC doesn't know about yet, followed
 * by the current state of its sliders and switches so the PC starts in sync. A
 * board waits until all of its reports fit. */
static void announce_boards(void)
{
    const chain_board_t *board;
    uint8_t snapshots;
    uint8_t slot;
    uint8_t value;
    uint8_t i;

    for (slot = 1u; slot <= MAX_SLOTS; slot++) {
        board = chain_get(slot);
        if ((board == 0) || s_announced[slot - 1u]) {
            continue;
        }
        snapshots = snapshots_to_send(board);
        if (report_queue_free() < (uint8_t)(snapshots + 1u)) {
            return;
        }
        (void)report_push_attach(slot, board->address, board->type, board->input_count);
        for (i = 0u; i < snapshots; i++) {
            if (dp_read_snapshot(board->address, i, &value) == I2C_OK) {
                (void)report_push_input(slot, i, value);
            }
        }
        s_announced[slot - 1u] = true;
    }

    /* Only reached once every board in the table has been announced. */
    if (s_complete_due && (report_queue_free() > 0u)) {
        (void)report_push_chain_complete(chain_count());
        s_complete_due = false;
    }
}

/* Remembers which inputs are held, so they can be released if the board drops out.
 * Only key switches and encoder buttons (odd encoder indices) are held. Sliders and
 * cockpit switches stay where they are set, and an encoder's detent count (even
 * index) isn't a pressed state. */
static void track_held(uint8_t slot, uint8_t type, uint8_t index, uint8_t value)
{
    uint8_t mask;

    if (index >= MAX_HELD_INPUTS) {
        return;
    }
    if ((type == INPUT_TYPE_KEYS)
            || ((type == INPUT_TYPE_ENCODER) && (index < INPUT_COUNT_ENCODER)
                && ENCODER_IDX_IS_BUTTON(index))) {
        mask = (uint8_t)(1u << index);
        if (value != 0u) {
            s_held[slot - 1u] |= mask;
        } else {
            s_held[slot - 1u] &= (uint8_t)~mask;
        }
    }
}

/* Releases the board's held inputs, sends a detach report and frees the slot.
 * Returns false, changing nothing, if those reports don't fit yet. */
static bool remove_board(uint8_t slot, const chain_board_t *board)
{
    uint8_t held = s_held[slot - 1u];
    uint8_t needed = 1u;    /* the detach */
    uint8_t bit;

    for (bit = 0u; bit < MAX_HELD_INPUTS; bit++) {
        if ((held & (uint8_t)(1u << bit)) != 0u) {
            needed++;
        }
    }
    if (report_queue_free() < needed) {
        return false;
    }
    for (bit = 0u; bit < MAX_HELD_INPUTS; bit++) {
        if ((held & (uint8_t)(1u << bit)) != 0u) {
            (void)report_push_input(slot, bit, 0u);
        }
    }
    (void)report_push_detach(slot, board->address);
    chain_remove(slot);
    reset_slot_state(slot);
    return true;
}

static void poll_boards(void)
{
    const chain_board_t *board;
    i2c_status_t status;
    uint8_t slot;
    uint8_t room;
    uint8_t count;
    uint8_t i;

    for (slot = 1u; slot <= MAX_SLOTS; slot++) {
        board = chain_get(slot);
        if ((board == 0) || !s_announced[slot - 1u]) {
            continue;
        }

        /* A board that has already failed too often is only removed, not read. */
        if (s_failures[slot - 1u] >= NACK_LIMIT) {
            (void)remove_board(slot, board);
            continue;
        }

        room = report_queue_free();
        if (room > EVENT_FIFO_DEPTH) {
            room = EVENT_FIFO_DEPTH;
        }
        status = dp_read_events(board->address, s_events, room, &count);

        /* The daughter has already removed these, even if the read then failed. */
        for (i = 0u; i < count; i++) {
            track_held(slot, board->type, s_events[i].index, s_events[i].value);
            (void)report_push_input(slot, s_events[i].index, s_events[i].value);
        }

        /* A board unplugged part way through a read can give a timeout or a corrupt
         * count instead of a NACK, so any failure counts. */
        if (status == I2C_OK) {
            s_failures[slot - 1u] = 0u;
        } else {
            s_failures[slot - 1u]++;
            if (s_failures[slot - 1u] >= NACK_LIMIT) {
                (void)remove_board(slot, board);
            }
        }
    }
}

/* Sends the layout to the PC again by re-announcing every board. Boards are not
 * polled again until they have been re-announced, which keeps every board's
 * attach report ahead of its events. */
static void replay_layout(void)
{
    uint8_t slot;

    if (!report_push_chain_reset()) {
        return;     /* queue full: try again on the next pass */
    }
    s_replay_due = false;
    for (slot = 1u; slot <= MAX_SLOTS; slot++) {
        s_announced[slot - 1u] = false;
    }
    s_complete_due = true;
}

void module_manager_list_modules(void)
{
    s_replay_due = true;
}

void module_manager_init(void)
{
    uint8_t slot;

    for (slot = 1u; slot <= MAX_SLOTS; slot++) {
        reset_slot_state(slot);
    }
    report_queue_clear();
    (void)report_push_chain_reset();

    chain_init();
    chain_scan_all();
    s_complete_due = true;

    s_last_poll = tick_now();
    s_last_scan = s_last_poll;
}

void module_manager_task(void)
{
    uint16_t now = tick_now();
    uint8_t slot;

    if (s_replay_due) {
        replay_layout();
    }
    announce_boards();

    if ((uint16_t)(now - s_last_poll) >= POLL_INTERVAL_MS) {
        s_last_poll = now;
        poll_boards();
    }

    /* A few addresses at a time, so a board plugged in later is found within
     * about one sweep without blocking the loop. */
    if ((uint16_t)(now - s_last_scan) >= SCAN_INTERVAL_MS) {
        s_last_scan = now;
        slot = chain_scan_step(SCAN_PROBES_PER_STEP);
        if (slot != 0u) {
            reset_slot_state(slot);     /* announced on the next pass */
        }
    }
}
