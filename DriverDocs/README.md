# Driver Docs

One page for each `.c` and `.h` file in `Drivers/`, in the same folder layout. Each page covers what the file does, its inputs and outputs, and how it works.

**Status:** every driver in the design is written, and both firmwares build for the PIC18LF25K50 with XC8 v4.00. Nothing has run on hardware yet. In the MPLAB X simulator:
- the tick ran with the clock wait skipped;
- the address scan, module manager and report queue ran against fake daughter boards;
- the daughter's input drivers and the debounce ran with the pins replaced by variables;
- an end-to-end test ran both firmwares together (see below).

The I2C master driver and the USB drivers have only been compiled.

### End-to-end test

Three daughters (encoders at 0x21, keys at 0x22, cockpit switches at 0x30) and the motherboard ran their real firmware together on one simulated PIC, connected by an emulated I2C bus. Each daughter ran the real `inputs.c` and `i2c_slave.c`, with its pins and MSSP slave registers replaced by variables. The motherboard ran the real `daughter_protocol.c`, `chain.c`, `module_manager.c`, `report_queue.c` and `keys.c`, with `i2c_master.c` replaced by the bus emulator. The PC was played by taking one report per 1 ms, as USB does. All 40 checks passed.

| Scenario | Result | Time from pin change to report |
|---|---|---|
| Power-up | Chain reset, attaches in slot order, the switches' starting positions, chain complete | |
| Key on a daughter | Press and release reported at slot 2 | 6 ms |
| Key on the motherboard | Press and release reported at slot 0 | 5 ms |
| Encoder turned a full cycle each way | +2 and −2 detents at the right index | 10 ms, including the 8 ms spent turning |
| Encoder button | Press and release at its odd index | |
| Cockpit switch moved | New position reported | 20 ms, mostly the 20 ms debounce |
| Key board unplugged with a key held | Release, then detach, for that board only; the others kept working | 11 ms |
| Key board plugged back in | Attach in its old slot, then the release it queued while unplugged | 31 ms |
| 50 key events while the PC wasn't reading | All 50 arrived, in order | |
| List modules (`0x10`) | Full layout replayed with the current switch positions | |

Idle bus traffic with 3 boards: 3,958 bytes and 2,758 START conditions per second, roughly 40% of the 100 kHz bus. About 60% of that is polling and 40% the background scan.

**Not covered:** the real `i2c_master.c` and MSSP timing, clock stretching, real bus errors and recovery, USB, the ADC, `config.c` reading real EEPROM, and real pin levels and bounce. Those need hardware. The test files aren't in the repository. Each page's Testing section, where it has one, gives the details. Remaining work is in the [to-do list](TODO.md).

**Hardware design:** input counts, pins and the programmer come from the Final Design Review slides. The hardware has no chain gate, so each daughter is given its own fixed I2C address when it's programmed, and the motherboard finds boards by scanning the addresses.

## Files

| Doc | Runs on | Summary |
|---|---|---|
| [common/protocol.h](common/protocol.h.md) | Both boards | Addresses, registers, EEPROM layout and timings that both boards must agree on |
| [common/clock.h](common/clock.h.md) | Both boards | Public interface of oscillator startup |
| [common/clock.c](common/clock.c.md) | Both boards | Sets the configuration bits and starts the oscillator |
| [common/debounce.h](common/debounce.h.md) | Both boards | Public interface of the debouncer |
| [common/debounce.c](common/debounce.c.md) | Both boards | Debounces up to 8 digital inputs |
| [common/eeprom.h](common/eeprom.h.md) | Both boards | Public interface of the data EEPROM |
| [common/eeprom.c](common/eeprom.c.md) | Daughter | Reads and writes EEPROM bytes, skipping unchanged ones |
| [common/system_tick.h](common/system_tick.h.md) | Both boards | Public interface of the 1 ms time base |
| [common/system_tick.c](common/system_tick.c.md) | Both boards | Runs Timer2 and counts milliseconds in `g_ms` |
| [motherboard/board.h](motherboard/board.h.md) | Motherboard | Clock speed, I2C pins and key pins |
| [motherboard/main.c](motherboard/main.c.md) | Motherboard | Startup, interrupt handler and main loop |
| [motherboard/keys.h](motherboard/keys.h.md) | Motherboard | Public interface of the key scanner |
| [motherboard/keys.c](motherboard/keys.c.md) | Motherboard | Scans and debounces the motherboard's 8 keys |
| [motherboard/module_manager.h](motherboard/module_manager.h.md) | Motherboard | Public interface of the module manager |
| [motherboard/module_manager.c](motherboard/module_manager.c.md) | Motherboard | Polls boards, builds reports, and handles boards joining and dropping out |
| [motherboard/usb_app.h](motherboard/usb_app.h.md) | Motherboard | Public interface of the USB connection to the PC |
| [motherboard/usb_app.c](motherboard/usb_app.c.md) | Motherboard | Sends reports to the PC and runs its commands |
| [motherboard/usb_config.h](motherboard/usb_config.h.md) | Motherboard | Settings for the MLA USB stack |
| [motherboard/usb_descriptors.c](motherboard/usb_descriptors.c.md) | Motherboard | USB descriptors: vendor-defined HID, 8-byte reports |
| [motherboard/mla_usb/](motherboard/mla_usb.md) | Motherboard | Microchip's USB device stack, copied unchanged |
| [motherboard/report_queue.h](motherboard/report_queue.h.md) | Motherboard | Public interface of the queue of reports for the PC |
| [motherboard/report_queue.c](motherboard/report_queue.c.md) | Motherboard | Stores reports in order and builds their bytes |
| [motherboard/chain.h](motherboard/chain.h.md) | Motherboard | Public interface of the board scanner |
| [motherboard/chain.c](motherboard/chain.c.md) | Motherboard | Finds boards by address and keeps the slot table |
| [motherboard/i2c_master.h](motherboard/i2c_master.h.md) | Motherboard | Public interface of the I2C master, including status codes |
| [motherboard/i2c_master.c](motherboard/i2c_master.c.md) | Motherboard | Drives the bus using the MSSP hardware and recovers a stuck bus |
| [motherboard/daughter_protocol.h](motherboard/daughter_protocol.h.md) | Motherboard | Public interface for talking to daughter boards |
| [motherboard/daughter_protocol.c](motherboard/daughter_protocol.c.md) | Motherboard | Probes addresses and reads daughter registers and events |
| [daughterboard/board.h](daughterboard/board.h.md) | Daughter | Clock speed, I2C pins and input pins |
| [daughterboard/main.c](daughterboard/main.c.md) | Daughter | Startup, interrupt handlers and main loop |
| [daughterboard/config.h](daughterboard/config.h.md) | Daughter | Public interface of the stored address and input type |
| [daughterboard/config.c](daughterboard/config.c.md) | Daughter | Reads the address and type from EEPROM, or builds them into the `.hex` |
| [daughterboard/inputs.h](daughterboard/inputs.h.md) | Daughter | Public interface of the input drivers |
| [daughterboard/inputs.c](daughterboard/inputs.c.md) | Daughter | Key, encoder, slider and cockpit switch drivers |
| [daughterboard/i2c_slave.h](daughterboard/i2c_slave.h.md) | Daughter | Public interface of the I2C slave |
| [daughterboard/i2c_slave.c](daughterboard/i2c_slave.c.md) | Daughter | Answers on the board's address, serves registers and queues events |

## How the files fit together

```text
MOTHERBOARD                                 DAUGHTER BOARD

main.c                                      main.c  <--  config.c (address, type)
  |                                           |
  +-- keys.c  ---------+                    inputs.c (keys, encoders, sliders, switches)
  |                    v                      |
module_manager.c  -->  report_queue.c         |
  |                    usb_app.c --> mla_usb (PC)
chain.c (address scan)                        |
  |                                           |
daughter_protocol.c                         i2c_slave.c
  |                                           |
i2c_master.c                                MSSP hardware (slave mode)
  |                                           |
MSSP hardware (master mode)  ====== I2C bus ==+
```

`common/protocol.h` is included on both sides, so the two firmwares use the same values. `common/system_tick` and `common/debounce` run on both boards. The motherboard's I2C timeouts depend on the tick.

The motherboard has 8 key switches of its own on RA0 to RA7, with no other input types. Its key scanner puts their events straight into the report queue at slot 0, without using the I2C bus.

Every daughter uses the same PCB with one input family fitted: 8 keys, 3 rotary encoders, 2 sliders or 4 three-position switches. See [daughterboard/board.h](daughterboard/board.h.md) for the pins.

## Terms

| Term | Meaning |
|---|---|
| MSSP | The PIC's built-in serial hardware, used here in I2C mode |
| Address | A daughter's own 7-bit I2C address, 0x08 to 0x77, written to it when it's programmed. It's also the board's ID in reports. |
| Slot | Where a board sits in the motherboard's table, 1 to 4, given in the order boards are found. Slot 0 means the motherboard's own keys, and only appears in reports. Slots are not physical order. |
| Scan | Probing each address in turn to see which ones a board answers |
| Clock stretching | A daughter holds SCL low to make the motherboard wait |
| ACK / NACK | The receiver's response after each byte: ACK means received, NACK means no answer or stop sending |

## Building

Each firmware is its own build, with its own board folder on the include path.

| Firmware | Source files | Include paths |
|---|---|---|
| Motherboard | `motherboard/main.c`, `keys.c`, `module_manager.c`, `report_queue.c`, `chain.c`, `daughter_protocol.c`, `i2c_master.c`, `usb_app.c`, `usb_descriptors.c`, `mla_usb/src/usb_device.c`, `mla_usb/src/usb_device_hid.c`, `common/clock.c`, `common/debounce.c`, `common/system_tick.c` | `Drivers`, `Drivers/motherboard`, `Drivers/motherboard/mla_usb/inc`, `Drivers/motherboard/mla_usb/src` |
| Daughter | `daughterboard/main.c`, `config.c`, `inputs.c`, `i2c_slave.c`, `common/clock.c`, `common/debounce.c`, `common/eeprom.c`, `common/system_tick.c` | `Drivers`, `Drivers/daughterboard` |

Includes are written from the `Drivers` folder, such as `"common/protocol.h"` or `"motherboard/chain.h"`. There are two exceptions:

- `"board.h"` in the `common` source files. They build for both boards, so each build's board folder decides which `board.h` they get.
- The USB stack's headers, such as `"usb.h"` and `"usb_config.h"`. Microchip's files include them with no folder, so the stack's `inc` and `src` folders are on the include path, and `usb_config.h` sits in `Drivers/motherboard`.

### Build options

| Option | Firmware | Effect |
|---|---|---|
| `BOARD_I2C_ADDR=0x..` and `BOARD_INPUT_TYPE=1..4` | Daughter | Puts the board's address and input type into the `.hex` file's EEPROM section. One build per board; see [config.h](daughterboard/config.h.md). Without them, set the EEPROM in MPLAB IPE instead. |
| `BRINGUP_TICK_PIN` | Both | Builds the scope test. It leaves the key scanner and input drivers out, because the placeholder test pin is an input pin. |

From the command line, `xc8-cc -mcpu=18LF25K50` also needs `-mdfp` pointing at the PIC18F-K device pack, for example `-mdfp="C:/Program Files/Microchip/MPLABX/v6.35/packs/Microchip/PIC18F-K_DFP/1.16.308/xc8"`.

## Check before flashing

- **Daughter configuration:** every daughter needs its own address and input type in EEPROM. A board without one stays off the bus. No two boards may share an address, so keep a list.
- **Test pin:** RA1, driven only in test builds, is a placeholder and is an input on every board type. Move it before testing with inputs fitted.
- **Programmer:** `LVP` is off, so programming needs high voltage on MCLR. The team's PICkit 5 supplies it.
- **MCLR:** the reset pin is enabled, so every board needs a 10 kΩ pull-up from MCLR to 3.3 V.
- **VUSB3V3:** on the LF part this pin must be tied to 3.3 V on every board, including daughters that don't use USB.
- **I2C pull-ups:** must go to 3.3 V. RB0 and RB1 aren't 5 V tolerant.
- **USB IDs:** the VID and PID in `usb_descriptors.c` are Microchip's demo values, fine for bench testing only.
