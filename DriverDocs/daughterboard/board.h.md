# board.h (daughter board)

Source: `Drivers/daughterboard/board.h`

## What it does

Holds the daughter board's hardware details in one place: its clock speed, its I2C pins, and which pins each input family uses. Other daughter files use these names instead of naming pins directly.

## Inputs and outputs

This file has no functions. It provides these names:

| Name | Value | Purpose |
|---|---|---|
| `_XTAL_FREQ` | 16000000 | CPU clock in Hz. Selects the Timer2 settings in [system_tick.c](../common/system_tick.c.md). |
| `I2C_SDA_ANS`, `I2C_SCL_ANS` | `ANSB0`, `ANSB1` | Analog/digital selection for the I2C pins |
| `I2C_SDA_TRIS`, `I2C_SCL_TRIS` | `TRISB0`, `TRISB1` | Pin direction for the I2C pins |
| `INPUT_PORT_A` | `PORTA` | Keys and cockpit switches: all 8 bits |
| `ENC_A_BITS()`, `ENC_B_BITS()`, `ENC_BUTTON_BITS()` | RB2..RB4, RC0..RC2, RA0..RA2 | Bit n of each is encoder n's A line, B line or button |
| `ENC_PORTA_MASK`, `ENC_PORTB_MASK`, `ENC_PORTC_MASK` | 0x07, 0x1C, 0x07 | The encoder pins on each port, for setting them up |
| `SLIDER_PORTA_MASK` | 0x03 | The slider pins, RA0 and RA1 (AN0 and AN1) |
| `BRINGUP_ANS`, `BRINGUP_TRIS`, `BRINGUP_LAT` | `ANSA1`, `TRISA1`, `LATA1` | Scope test pin, used only in builds with `BRINGUP_TICK_PIN` defined. **RA1 is an input on every board type, so this must move before the test runs with inputs fitted.** Test builds leave the input drivers out. |

[inputs.c](inputs.c.md) reads the pins through these names.

## How it works

- **Clock:** 16 MHz from the internal oscillator with no PLL, since daughters don't use USB. This file only states the frequency; [clock.c](../common/clock.c.md) configures the oscillator.
- **I2C pins:** SDA is RB0 and SCL is RB1, which are the chip's fixed MSSP pins. There are no latch or port names here because slave mode doesn't control the pins directly.
- **No chain gate:** the hardware has no gate between boards, so there's no gate pin. The old placeholder, RB2, is encoder 1's A input.

### Input pins

From the Final Design Review slides. Every board uses the same PCB with one input family fitted.

| Pin | Keys | Encoders | Switches | Sliders |
|---|---|---|---|---|
| RA0 | Key 1 | Encoder 1 button | Switch 1, first contact | Slider 1 (ADC) |
| RA1 | Key 2 | Encoder 2 button | Switch 2, first contact | Slider 2 (ADC) |
| RA2 | Key 3 | Encoder 3 button | Switch 3, first contact | |
| RA3 | Key 4 | | Switch 4, first contact | |
| RA4 | Key 5 | | Switch 1, second contact | |
| RA5 | Key 6 | | Switch 2, second contact | |
| RA6 | Key 7 | | Switch 3, second contact | |
| RA7 | Key 8 | | Switch 4, second contact | |
| RB2, RB3, RB4 | | Encoders 1–3, A | | |
| RC0, RC1, RC2 | | Encoders 1–3, B | | |

The slides give which pins each family uses, and the wiring of key 1, encoder 1, switch 1 and slider 1. The order of the rest is assumed to follow the same pattern; check it against the schematic.

- **Conditioning:** every input has a 10 kΩ pull-up to 3.3 V, a 1 kΩ series resistor and 0.1 µF to ground. Keys, encoder buttons and switch contacts read low when closed.
- **Encoder:** A leads B when it's turned toward A. The driver counts that direction as positive.
- **Three-position switch:**

  | Position | First contact | Second contact |
  |---|---|---|
  | 1 | High | Low |
  | 2 | High | High |
  | 3 | Low | High |

- **Slider:** a 10 kΩ slide pot. The 10 kΩ pull-up sits between the wiper and 3.3 V, so the reading isn't linear in position. The correction, with k = 1, is in [inputs.c](inputs.c.md).
- **RA6 and RA7** are free for inputs because the clock uses the internal oscillator (`FOSC = INTOSCIO`).
