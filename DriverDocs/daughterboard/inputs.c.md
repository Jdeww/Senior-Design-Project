# inputs.c

Source: `Drivers/daughterboard/inputs.c`
Interface: [inputs.h](inputs.h.md)

## What it does

Reads the daughter board's inputs and turns every change into an `[index][value]` event for the motherboard. It holds four drivers, and the board's stored input type picks which one runs.

## Inputs and outputs

The function-level inputs and outputs are listed in [inputs.h](inputs.h.md). This file also interacts with:

| Direction | Item | Use |
|---|---|---|
| Input | `PORTA`, `PORTB`, `PORTC` (through the names in [board.h](board.h.md)) | Key, button, encoder and switch levels |
| Input | ADC channels AN0 and AN1 | Slider positions |
| Input | `g_ms` | Runs the scan once per 1 ms tick |
| Output | `ANSELA/B/C`, `TRISA/B/C` | Pins set to digital or analog inputs for the type |
| Output | `ADCON0/1/2` | ADC setup, for sliders only |
| Output | `i2c_slave_push_event()` | Events |
| Output | `i2c_slave_set_snapshot()` | Current slider and switch positions |

## How it works

### Timing and held-back events

`inputs_task()` scans once each time `g_ms` changes. If the loop falls behind, it scans once rather than catching up, because the debounce and filters only need regular scans.

Each driver keeps the state it last managed to queue separate from the current state. It only moves the queued state forward when the FIFO accepts the event, so a full FIFO delays an event instead of losing it.

### Key switches (type 1)

| Item | Detail |
|---|---|
| Pins | RA0 to RA7, all digital |
| Reading | Active low: a pressed key reads 0 |
| Debounce | `KEY_DEBOUNCE_SCANS` (5) matching 1 ms scans, through [debounce.c](../common/debounce.c.md) |
| Event | `[key index][1]` on press, `[key index][0]` on release, lowest key first |

Every key starts as released, so a key held at power-up is reported once it has been stable for 5 scans.

### Rotary encoders (type 2)

| Item | Detail |
|---|---|
| Pins | Encoder n: A on RB(2+n), B on RC(n), button on RA(n) |
| Decoding | Each scan, the A/B state is compared with the last one using a 16-entry table |
| Resolution | 2 A/B edges per detent (`ENCODER_COUNTS_PER_DETENT`), for the PEC11L-4220F-S0015 |
| Direction | Positive when A leads B: 00 → 10 → 11 → 01 → 00 |
| Detent event | `[2n][signed count]`, queued at most every `ENCODER_REPORT_MS` (5 ms) with the detents since the last event, limited to −128..127 |
| Button event | `[2n + 1][1 or 0]`, debounced like a key |

The table counts a change on both lines at once as 0. That's an invalid step, caused by bounce or a missed sample, so it can't add a false detent. A bounce back and forth on one line adds +1 then −1, so it cancels out. The datasheet allows up to 10 ms of contact bounce at 60 RPM, and the board's 1 kΩ and 0.1 µF filter on each line also helps.

Detents are batched every 5 ms, so a fast spin produces a few events rather than filling the FIFO. Each event carries only the change since the previous one, so the PC adds them up. Up to ±1000 detents can be held back while the FIFO is full.

### Slide potentiometers (type 3)

| Item | Detail |
|---|---|
| Pins | Slider n on RA(n) / AN(n), analog |
| ADC | 10-bit, right-justified, VDD and VSS as reference, 1 µs per bit (Fosc/16), 4 bit-times of acquisition |
| Sampling | One slider every `SLIDER_SAMPLE_MS` (2 ms), taking turns, so each is read every 4 ms |
| Filter | IIR: each new reading counts for a quarter |
| Correction | Undoes the bend from the 10 kΩ pull-up on the wiper (below) |
| Hysteresis | Queues `[slider index][position]` only when the position moves more than `SLIDER_HYSTERESIS` (2) from the last one sent. A move to exactly 0 or 255 is always sent, so the ends are reachable. |
| Snapshot | Updated with every position sent, and set at start-up without an event |

The slider is a 10 kΩ pot, and the 10 kΩ pull-up on the same pin pulls the wiper up. The reading y = Vw / Vdd is therefore not linear in the position x:

```text
y = (x + k x (1 - x)) / (1 + k x (1 - x)),   k = R_pot / R_pullup = 1
```

The inverse, from the design review slides, is x = 2y / (1 + k(1 − y) + √((1 + k(1 − y))² − 4ky(1 − y))). Square roots are slow on this chip, so the inverse is stored as a 33-point table, `SLIDER_CURVE[]`, at ADC readings 0, 32, 64 and so on up to 1024, scaled to 0..255. The driver interpolates between points. If the pot or pull-up value changes, recompute the table from the formula.

### Cockpit switches (type 4)

| Item | Detail |
|---|---|
| Pins | Switch n: first contact on RA(n), second on RA(n+4), all digital |
| Debounce | `COCKPIT_DEBOUNCE_MS` (20) matching 1 ms scans on all 8 pins |
| Event | `[switch index][1, 2 or 3]` on change |
| Snapshot | Updated with every position sent, and set at start-up without an event |

| Position | First contact | Second contact |
|---|---|---|
| 1 | High | Low |
| 2 | High | High |
| 3 | Low | High |

Both contacts low can't happen with a working switch, so that reading is ignored and the last position stands.

## Testing

The real `inputs.c` and `debounce.c` were run in the MPLAB X simulator, with the port pins replaced by variables and the I2C slave's FIFO by a fake. All 41 checks passed. The test files aren't in the repository.

| Area | What was checked |
|---|---|
| Keys | A press is reported on the 5th scan, not the 4th; a release held back by a full FIFO is sent once there's room; two keys at once are reported lowest first |
| Encoders | A full cycle forward is +2 detents and backward is −2, each on the right index; bounce on one line and an invalid jump add nothing; 6 detents held back by a full FIFO all arrive later; a button is reported at its odd index |
| Cockpit switches | Starting positions go to the snapshots with no events; a change is reported on the 20th scan, not the 19th; both contacts low reports nothing |
| Slider curve | 0 gives 0, 1023 gives 255, 0.6 × VDD gives half travel, and the curve never goes down |

**Not tested:** the slider's ADC readings and start-up, because the simulator has no analog input; and real switch bounce and pin levels, which need hardware.
