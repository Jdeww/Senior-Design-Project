/*
 * inputs.c - See inputs.h. Pins are listed in board.h.
 *
 * Every driver runs once per 1 ms tick from the main loop. Each one keeps the
 * state it last managed to queue ("reported") apart from the current state, and
 * only moves the reported state forward when the FIFO accepts the event. A full
 * FIFO therefore delays an event instead of losing it.
 */
#include "daughterboard/board.h"
#include "daughterboard/inputs.h"
#include "daughterboard/i2c_slave.h"
#include "common/debounce.h"
#include "common/protocol.h"
#include "common/system_tick.h"

#define ADC_WAIT_LIMIT      1000u
#define ADC_ACQT_4_TAD      2u
#define ADC_ADCS_FOSC_16    5u      /* 1 us per bit at 16 MHz          */
#define SLIDER_FILTER_SHIFT 2u      /* IIR: 1/4 of each new sample     */
#define SLIDER_START_READS  8u
#define POSITION_MAX        255u

static uint8_t    s_type;
static uint8_t    s_last_tick;
static debounce_t s_db;             /* keys, encoder buttons or cockpit pins */
static uint8_t    s_reported;       /* keys and encoder buttons: last queued */

/* ---------------------------------------------------------------- helpers */

/* Queues the differences between the debounced and reported states as on/off
 * events, lowest bit first. index_of() maps a bit to its event index. */
static void report_bits(uint8_t bit_count, uint8_t (*index_of)(uint8_t))
{
    uint8_t pending = (uint8_t)(s_db.stable ^ s_reported);
    uint8_t mask;
    uint8_t bit;

    for (bit = 0u; bit < bit_count; bit++) {
        mask = (uint8_t)(1u << bit);
        if ((pending & mask) != 0u) {
            if (!i2c_slave_push_event(index_of(bit), ((s_db.stable & mask) != 0u) ? 1u : 0u)) {
                return;     /* FIFO full: retry on the next scan */
            }
            s_reported ^= mask;
        }
    }
}

/* ---------------------------------------------------------------- keys */

static uint8_t key_index(uint8_t bit)
{
    return bit;
}

static void keys_init(void)
{
    ANSELA = 0x00u;
    TRISA = 0xFFu;
    debounce_init(&s_db, 0u);       /* start released */
    s_reported = 0u;
}

static void keys_scan(void)
{
    uint8_t pressed = (uint8_t)~INPUT_PORT_A;   /* active low */

    (void)debounce_update(&s_db, pressed, KEY_DEBOUNCE_SCANS);
    report_bits(INPUT_COUNT_KEYS, key_index);
}

/* ---------------------------------------------------------------- encoders */

/* Quadrature table, indexed by (previous state << 2) | new state, where a state
 * is (A << 1) | B. +1 is a step with A leading B (00 -> 10 -> 11 -> 01 -> 00).
 * A change on both lines at once is invalid and counts as 0, so bounce and
 * missed samples don't add steps. */
static const int8_t QUADRATURE[16] = {
     0, -1, +1,  0,
    +1,  0,  0, -1,
    -1,  0,  0, +1,
     0, +1, -1,  0
};

static uint8_t s_enc_state[ENCODER_COUNT];
static int8_t  s_enc_edges[ENCODER_COUNT];      /* edges toward the next detent */
static int16_t s_enc_detents[ENCODER_COUNT];    /* detents not yet queued       */
static uint8_t s_enc_report_ms;

static uint8_t encoder_state(uint8_t n)
{
    uint8_t a = (uint8_t)((ENC_A_BITS() >> n) & 1u);
    uint8_t b = (uint8_t)((ENC_B_BITS() >> n) & 1u);

    return (uint8_t)((a << 1) | b);
}

static uint8_t button_index(uint8_t bit)
{
    return ENCODER_IDX_BUTTON(bit);
}

static void encoders_init(void)
{
    uint8_t n;

    ANSELA &= (uint8_t)~ENC_PORTA_MASK;
    TRISA |= ENC_PORTA_MASK;
    ANSELB &= (uint8_t)~ENC_PORTB_MASK;
    TRISB |= ENC_PORTB_MASK;
    ANSELC &= (uint8_t)~ENC_PORTC_MASK;
    TRISC |= ENC_PORTC_MASK;

    for (n = 0u; n < ENCODER_COUNT; n++) {
        s_enc_state[n] = encoder_state(n);
        s_enc_edges[n] = 0;
        s_enc_detents[n] = 0;
    }
    s_enc_report_ms = 0u;
    debounce_init(&s_db, 0u);
    s_reported = 0u;
}

static void encoders_scan(void)
{
    uint8_t n;
    uint8_t now;
    int16_t send;

    for (n = 0u; n < ENCODER_COUNT; n++) {
        now = encoder_state(n);
        s_enc_edges[n] = (int8_t)(s_enc_edges[n]
                                  + QUADRATURE[(uint8_t)((s_enc_state[n] << 2) | now)]);
        s_enc_state[n] = now;

        if (s_enc_edges[n] >= (int8_t)ENCODER_COUNTS_PER_DETENT) {
            s_enc_edges[n] = (int8_t)(s_enc_edges[n] - (int8_t)ENCODER_COUNTS_PER_DETENT);
            if (s_enc_detents[n] < 1000) {
                s_enc_detents[n]++;
            }
        } else if (s_enc_edges[n] <= -(int8_t)ENCODER_COUNTS_PER_DETENT) {
            s_enc_edges[n] = (int8_t)(s_enc_edges[n] + (int8_t)ENCODER_COUNTS_PER_DETENT);
            if (s_enc_detents[n] > -1000) {
                s_enc_detents[n]--;
            }
        }
    }

    /* Detents are batched, so a fast spin makes a few events instead of filling
     * the FIFO. Each event carries the count since the previous one. */
    s_enc_report_ms++;
    if (s_enc_report_ms >= ENCODER_REPORT_MS) {
        s_enc_report_ms = 0u;
        for (n = 0u; n < ENCODER_COUNT; n++) {
            send = s_enc_detents[n];
            if (send == 0) {
                continue;
            }
            if (send > 127) {
                send = 127;
            } else if (send < -128) {
                send = -128;
            }
            if (i2c_slave_push_event(ENCODER_IDX_DETENTS(n), (uint8_t)(int8_t)send)) {
                s_enc_detents[n] = (int16_t)(s_enc_detents[n] - send);
            }
        }
    }

    /* Buttons use the key logic. */
    (void)debounce_update(&s_db, (uint8_t)(~ENC_BUTTON_BITS() & ENC_PORTA_MASK),
                          KEY_DEBOUNCE_SCANS);
    report_bits(ENCODER_COUNT, button_index);
}

/* ---------------------------------------------------------------- sliders */

/* The 10k pull-up on the wiper bends the reading. This is the inverse of
 *   y = (x + k x (1 - x)) / (1 + k x (1 - x)),  k = R_pot / R_pullup = 1,
 * i.e. x = 2y / (1 + k(1-y) + sqrt((1 + k(1-y))^2 - 4ky(1-y))), sampled at
 * ADC = 0, 32, 64 ... 1024 and scaled to 0..255. Interpolated in between. */
static const uint8_t SLIDER_CURVE[33] = {
      0,   4,   8,  13,  18,  23,  28,  33,  39,  45,  52,  58,  65,  73,  81,  89,
     98, 107, 116, 126, 136, 146, 157, 167, 178, 189, 199, 210, 220, 229, 238, 247,
    255
};

static uint16_t s_slider_filter[INPUT_COUNT_SLIDER];   /* ADC x 4              */
static uint8_t  s_slider_reported[INPUT_COUNT_SLIDER];
static uint8_t  s_slider_ms;
static uint8_t  s_slider_next;

static uint16_t adc_read(uint8_t channel)
{
    uint16_t wait = ADC_WAIT_LIMIT;

    ADCON0bits.CHS = channel;
    ADCON0bits.GO_nDONE = 1;
    while (ADCON0bits.GO_nDONE && (wait > 0u)) {
        wait--;
    }
    return (uint16_t)(((uint16_t)ADRESH << 8) | ADRESL);
}

static uint8_t slider_position(uint16_t adc)
{
    uint8_t idx = (uint8_t)(adc >> 5);          /* 0..31 */
    uint8_t frac = (uint8_t)(adc & 0x1Fu);
    uint8_t lo = SLIDER_CURVE[idx];
    uint8_t hi = SLIDER_CURVE[idx + 1u];

    return (uint8_t)(lo + (uint8_t)((((uint16_t)(hi - lo) * frac) + 16u) >> 5));
}

static void sliders_init(void)
{
    uint8_t ch;
    uint8_t i;
    uint8_t pos;

    ANSELA |= SLIDER_PORTA_MASK;
    TRISA |= SLIDER_PORTA_MASK;

    ADCON1 = 0x00u;                 /* reference VDD and VSS */
    ADCON2bits.ADFM = 1;            /* right-justified, 10 bits */
    ADCON2bits.ACQT = ADC_ACQT_4_TAD;
    ADCON2bits.ADCS = ADC_ADCS_FOSC_16;
    ADCON0bits.ADON = 1;

    for (ch = 0u; ch < INPUT_COUNT_SLIDER; ch++) {
        s_slider_filter[ch] = (uint16_t)(adc_read(ch) << SLIDER_FILTER_SHIFT);
        for (i = 0u; i < SLIDER_START_READS; i++) {
            s_slider_filter[ch] = (uint16_t)(s_slider_filter[ch]
                                  - (s_slider_filter[ch] >> SLIDER_FILTER_SHIFT)
                                  + adc_read(ch));
        }
        pos = slider_position((uint16_t)(s_slider_filter[ch] >> SLIDER_FILTER_SHIFT));
        s_slider_reported[ch] = pos;
        i2c_slave_set_snapshot(ch, pos);    /* starting state, no event */
    }
    s_slider_ms = 0u;
    s_slider_next = 0u;
}

static void sliders_scan(void)
{
    uint8_t ch;
    uint8_t pos;
    uint8_t last;
    uint8_t moved;

    s_slider_ms++;
    if (s_slider_ms < SLIDER_SAMPLE_MS) {
        return;
    }
    s_slider_ms = 0u;

    /* One slider per sample, taking turns. */
    ch = s_slider_next;
    s_slider_next = (uint8_t)((ch + 1u) % INPUT_COUNT_SLIDER);

    s_slider_filter[ch] = (uint16_t)(s_slider_filter[ch]
                          - (s_slider_filter[ch] >> SLIDER_FILTER_SHIFT)
                          + adc_read(ch));
    pos = slider_position((uint16_t)(s_slider_filter[ch] >> SLIDER_FILTER_SHIFT));

    /* Hysteresis stops noise from flickering between two values. The ends are
     * always reachable, so a slider pushed fully to a stop reads exactly 0 or 255. */
    last = s_slider_reported[ch];
    moved = (pos > last) ? (uint8_t)(pos - last) : (uint8_t)(last - pos);
    if ((moved > SLIDER_HYSTERESIS)
            || ((moved != 0u) && ((pos == 0u) || (pos == POSITION_MAX)))) {
        if (i2c_slave_push_event(ch, pos)) {
            s_slider_reported[ch] = pos;
            i2c_slave_set_snapshot(ch, pos);
        }
    }
}

/* ---------------------------------------------------------------- cockpit */

static uint8_t s_switch_reported[INPUT_COUNT_COCKPIT];

/* Position of switch n from the debounced pin levels, or 0 if both contacts
 * read low, which a working switch never does. */
static uint8_t switch_position(uint8_t levels, uint8_t n)
{
    bool first = ((levels >> n) & 1u) != 0u;
    bool second = ((levels >> (n + INPUT_COUNT_COCKPIT)) & 1u) != 0u;

    if (first && !second) {
        return COCKPIT_POS_1;
    }
    if (first && second) {
        return COCKPIT_POS_2;
    }
    if (!first && second) {
        return COCKPIT_POS_3;
    }
    return 0u;
}

static void cockpit_init(void)
{
    uint8_t n;
    uint8_t pos;

    ANSELA = 0x00u;
    TRISA = 0xFFu;
    debounce_init(&s_db, INPUT_PORT_A);

    for (n = 0u; n < INPUT_COUNT_COCKPIT; n++) {
        pos = switch_position(s_db.stable, n);
        s_switch_reported[n] = pos;
        if (pos != 0u) {
            i2c_slave_set_snapshot(n, pos);     /* starting state, no event */
        }
    }
}

static void cockpit_scan(void)
{
    uint8_t n;
    uint8_t pos;

    (void)debounce_update(&s_db, INPUT_PORT_A, COCKPIT_DEBOUNCE_MS);

    for (n = 0u; n < INPUT_COUNT_COCKPIT; n++) {
        pos = switch_position(s_db.stable, n);
        if ((pos != 0u) && (pos != s_switch_reported[n])) {
            if (!i2c_slave_push_event(n, pos)) {
                return;     /* FIFO full: retry on the next scan */
            }
            s_switch_reported[n] = pos;
            i2c_slave_set_snapshot(n, pos);
        }
    }
}

/* ---------------------------------------------------------------- public */

uint8_t inputs_count(uint8_t input_type)
{
    switch (input_type) {
        case INPUT_TYPE_KEYS:    return INPUT_COUNT_KEYS;
        case INPUT_TYPE_ENCODER: return INPUT_COUNT_ENCODER;
        case INPUT_TYPE_SLIDER:  return INPUT_COUNT_SLIDER;
        case INPUT_TYPE_COCKPIT: return INPUT_COUNT_COCKPIT;
        default:                 return 0u;
    }
}

void inputs_init(uint8_t input_type)
{
    s_type = input_type;
    s_last_tick = (uint8_t)g_ms;

    switch (s_type) {
        case INPUT_TYPE_KEYS:    keys_init();     break;
        case INPUT_TYPE_ENCODER: encoders_init(); break;
        case INPUT_TYPE_SLIDER:  sliders_init();  break;
        case INPUT_TYPE_COCKPIT: cockpit_init();  break;
        default:                                  break;
    }
}

void inputs_task(void)
{
    uint8_t tick = (uint8_t)g_ms;

    if (tick == s_last_tick) {
        return;
    }
    /* If the loop fell behind, scan once now; the debounce and filters only
     * need regular scans, not a scan for every missed tick. */
    s_last_tick = tick;

    switch (s_type) {
        case INPUT_TYPE_KEYS:    keys_scan();     break;
        case INPUT_TYPE_ENCODER: encoders_scan(); break;
        case INPUT_TYPE_SLIDER:  sliders_scan();  break;
        case INPUT_TYPE_COCKPIT: cockpit_scan();  break;
        default:                                  break;
    }
}
