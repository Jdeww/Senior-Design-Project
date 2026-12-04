# Driver To-Do List

What's left to do on the macro pad firmware, in the suggested order. Check items off as they're finished.

## 1. Before the first flash

These need the schematic or datasheet, and getting them wrong could stop a board working or drive the wrong pin.

- [x] **Set the gate pin.** Resolved: the hardware has no chain gate, so the gate pin was removed. RB2, the old placeholder, is encoder 1's A input.
- [ ] **Change the scope test pin.** The test pin is the one output the scope test writes a 500 Hz square wave to. It's RA1 in both `board.h` files, a placeholder, and RA1 is an input on every board type (key 2, encoder 2's button, switch 2, slider 2). Test builds leave the input drivers and key scanner out for now so they don't fight over the pin. Any free digital pin works.
  - [ ] Pick the pin. Slide 9 leaves RB5, RC6 and RC7 unused. Don't use an input pin: its 0.1 µF capacitor would round off the square wave and load the pin.
  - [ ] Check on the schematic that the pin is brought out to a pad or test point you can probe, and that nothing else is connected to it.
  - [ ] Change `BRINGUP_ANS`, `BRINGUP_TRIS` and `BRINGUP_LAT` in both [motherboard/board.h](motherboard/board.h.md) and [daughterboard/board.h](daughterboard/board.h.md). RB5 and RC6/RC7 use `ANSELB`/`ANSELC`, `TRISB`/`TRISC` and `LATB`/`LATC`.
  - [ ] Let test builds run the input drivers and key scanner again, by removing the `#ifndef BRINGUP_TICK_PIN` guards around them in both `main.c` files.
  - [ ] Update the pin named in both `board.h.md` pages, both `main.c.md` pages, and the README's check-before-flashing list.
  - [ ] Build both firmwares with `BRINGUP_TICK_PIN` defined to confirm the new names compile.
- [x] **Check the programmer against `LVP`.** The team uses a PICkit 5, which supplies high voltage on MCLR, so `LVP = OFF` is fine.
- [ ] **Add a 10 kΩ pull-up from MCLR to 3.3 V on every board.** `MCLRE` is on, so without it the chip may keep resetting. Place it within 6 mm of the pin (datasheet section 2.3). Don't put a capacitor straight on MCLR, because it slows the PICkit 5's programming signal.
- [ ] **Tie VUSB3V3 to 3.3 V on every board.** On the LF part the internal regulator is off, so VUSB3V3 must be connected to VDD (datasheet section 2.4) and kept within 0.3 V of it. This applies to the daughters too, even though they don't use USB.
- [ ] **Check the clock startup sequence against the datasheet.** The `OSCTUNE`, `OSCCON` and `ACTCON` sequence in `common/clock.c` comes from memory of Microchip's USB demo code.
- [ ] **Give every daughter its address and input type.** See [config.h](daughterboard/config.h.md).
  - [ ] Keep a list of which address each board was given, 0x08 to 0x77, so no two boards share one. Two boards on the same address answer together and corrupt every read.
  - [ ] Program each board, either with a build using `-DBOARD_I2C_ADDR=0x.. -DBOARD_INPUT_TYPE=..`, or by setting EEPROM bytes 0 to 2 to `C5`, the address and the type in MPLAB IPE.
  - [ ] Label each board with its address, so the PC app's layout can be matched to the hardware.

## 2. Hardware design

- [x] **Replace gate-based registration with fixed I2C addresses.** Done. Each daughter has its own fixed 7-bit address, written when it's programmed, and the motherboard scans 0x08 to 0x77 to find boards. Physical order can't be detected on this hardware, so the PC app tells boards apart by address. See [chain.c](motherboard/chain.c.md) and [i2c_slave.c](daughterboard/i2c_slave.c.md).

  **Address width:** an I2C address on the bus is 7 bits, not 16, which leaves 112 usable addresses, plenty for this use. If more were ever needed, the PIC's MSSP also supports 10-bit addressing (1,024 addresses), at the cost of one extra address byte on every transaction.
- [x] **Decide on downstream pull-ups.** Resolved by the design review: every board has its own 10 kΩ pull-up on SDA and SCL. With 5 boards in parallel that's about 2 kΩ, within the I2C spec at 100 kHz.
- [ ] **Tie the I2C pull-ups to 3.3 V, not 5 V.** USB's 5 V splits in two on each board: one branch feeds the switching regulator that makes the MCU's 3.3 V, and the other carries 5 V down the expansion connector to the next board. The I2C simulation (slide 17) also pulls SDA and SCL up to 5 V. The datasheet's absolute maximum for RB0 and RB1 is VDD + 0.3 V, 3.6 V here, and no I/O pin is 5 V tolerant. With 5 V pull-ups, current flows into every PIC's protection diodes on every high bit. The pull-ups should go to each board's 3.3 V. If the bus must run at 5 V, it needs a level shifter.
- [x] **Confirm how a board's input type is detected.** Decided: no ID resistor. Each board has its type written to its EEPROM when it's programmed.

## 3. First tests on real boards

- [ ] **Run the scope test on each board type.** Build with `BRINGUP_TICK_PIN` defined and probe the test pin. See [motherboard/main.c](motherboard/main.c.md) for what the results mean. This is the first check that `clock_init()` really completes, which the simulator can't show.
- [ ] **Confirm the real clock speed.** A 500 Hz square wave means the clock and tick are right.

## 4. Firmware

### Motherboard

- [x] **Board scanner.** Written and tested against fake boards. Replaces the gate-based chain enumerator. See [chain.c](motherboard/chain.c.md).
- [x] **Daughter database.** Removed. It existed to recognise returning boards through the HELLO handshake; with fixed addresses, the address is the board's identity, and scanning upward from 0x08 gives the same slots at every power-up. The motherboard ID went with it.
- [x] **Polling schedule.** Written and tested against fake boards. See [module_manager.c](motherboard/module_manager.c.md).
- [x] **Module manager and event aggregator.** Written and tested against fake boards, in the same file. A lost board now only frees its own slot.
- [x] **USB driver.** Written and builds. See [usb_app.c](motherboard/usb_app.c.md) and [mla_usb](motherboard/mla_usb.md). Microchip's stack runs in the high-priority interrupt, so the main loop's blocking work doesn't delay the PC's control requests. Only reports wait.
- [x] **Key scanner.** Written. See [keys.c](motherboard/keys.c.md). 8 keys on RA0 to RA7, debounced over 5 scans, reported as `[01][00][index][value]`. A change waits for room in a full report queue instead of being lost, and nothing empties the queue any more.
- [ ] **USB follow-ups.**
  - Replace the placeholder VID/PID (Microchip's demo pair) with a sublicensed PID in [usb_descriptors.c](motherboard/usb_descriptors.c.md).
  - Power request: decided at 200 mA for a full chain, requested once when the device connects. Adding modules must never drop the USB connection, so the request never changes. Section 5 has the checks that the real boards stay within it.
  - Decide on suspend. The USB specification limits a suspended device to 2.5 mA, and the firmware currently keeps running. Most PCs rarely suspend a HID device, but the chain could still be powered down, or its polling stopped, while suspended.
  - Reports move only when the main loop runs, so the start-up scan (about 15 to 20 ms) or a poll pass with four full queues (about 13 ms) delays them. Confirm the delay is acceptable once it runs.
- [ ] **Key scanner follow-ups.**
  - Confirm the order of keys 2 to 8 on RA1 to RA7 against the schematic.
  - Decide whether slot 0 gets an attach report, and add it to the `0x10` replay in `replay_layout()` if so, since the PC clears its layout on a chain reset.
- [ ] **Unused pins.** The design says to drive unused pins low at boot, which isn't done yet because it needs the final pin list from the schematic.

### Daughter board

- [x] **Real identity storage.** No longer needed: with fixed addresses there are no random IDs to store. `identity.h` and `identity_stub.c` were deleted.
- [x] **Read the stored address and input type.** Written. See [config.c](daughterboard/config.c.md). EEPROM bytes 0 to 2 hold `[C5][address][type]`. A blank or invalid EEPROM keeps the board off the bus, because a guessed address could clash with another board.
- [x] **Input drivers.** Written and tested in the simulator. See [inputs.c](daughterboard/inputs.c.md): keys, 3 encoders at 2 edges per detent, 2 sliders with the k = 1 pull-up correction, and 4 three-position switches.
- [ ] **Input driver follow-ups.**
  - Confirm the pin order of keys 2 to 8, encoders 2 and 3, switches 2 to 4 and slider 2 against the schematic. Only the first of each is on the slides.
  - Encoders: a corrupted I2C ACK can deliver an event twice. That's mostly harmless for keys, but a repeated detent count adds extra steps. Decide whether that's acceptable.
  - Sliders: check that the ends really read 0 and 255. The design summary mentions calibrated end stops; add them if the real readings fall short.
  - Encoders: confirm the turning direction the PC sees as positive (A leading B) is the one the PC app expects.

## 5. Tests once the I2C traffic is running

The I2C and USB drivers have only been compiled so far, and have not run on hardware or in a simulator.

- [ ] **Test USB enumeration.** Plug in the motherboard and confirm the PC finds a HID device with VID 0x04D8 and PID 0x003F, including during the start-up scan. If enumeration fails, check the clock first: active clock tuning only locks once the PC is sending frames.
- [ ] **Test the reports and commands** with a small hidapi script: the boot reports, key events from slot 0 and from daughters, `0x10` replaying the layout, and `0x11` answering `[06][02]`.
- [ ] **Test board discovery** with a logic analyzer. Confirm the scan finds each board at its programmed address, an unconfigured board stays silent, a board plugged in later is found within about 70 ms, and a removed board's slot is freed.
- [ ] **Check a programmed board's EEPROM.** Read it back in MPLAB IPE to confirm bytes 0 to 2 hold `C5`, the address and the type.
- [ ] **Check the full chain stays within 200 mA.** The descriptor asks the PC for 200 mA, and the chain must never draw more. Measure on the USB 5 V line, with a USB power meter or an ammeter in series:
  - [ ] Each board type on its own (motherboard, keys, encoders, sliders, switches), idle and with inputs active.
  - [ ] The motherboard plus 4 daughters, in the heaviest mix of types.
  - [ ] Worst case: everything connected, USB sending reports, and the bus busy polling, with inputs being pressed and turned.
  - [ ] Plugging a board in while running, to see the inrush spike.
  - [ ] Confirm the worst case stays below 200 mA with some margin. If it doesn't, decide whether to raise the request (up to 500 mA) or limit the number of boards.
  - [ ] Record the results in [usb_descriptors.c](motherboard/usb_descriptors.c.md).
- [ ] **Test hot-swap on real boards.** Unplug a board with keys held. Confirm the PC gets releases and a detach for that board only, the other boards keep working without interruption, and the board comes back (possibly in a different slot) once it's reconnected.
- [ ] **Test every input type on real hardware:** key bounce, a fast encoder spin with no lost or extra detents, the slider's ends and linearity, and all three positions of each switch.
- [ ] **Test the event retry.** Disconnect a board in the middle of a read and confirm that no event is lost.
- [ ] **Test bus recovery.** Force a stuck bus and confirm the motherboard frees it.
- [ ] **Check the bus load.** The end-to-end simulation measured about 40% of the 100 kHz bus in use with 3 idle boards: 600 polls and 1,600 address probes per second (see the [README](README.md)). The background scan is about 40% of that. Four full event queues take about 13 ms, so polling briefly falls behind. Confirm that's acceptable on real boards. If the bus needs freeing up, lower `SCAN_PROBES_PER_STEP` (4 probes would halve the scan's share and find a new board within about 140 ms instead of 70 ms).

## 6. Open design questions

- [x] **I2C bus speed.** Decided: 100 kHz.
- [x] **Motherboard inputs.** Decided: the motherboard has inputs of its own, and they're regular key switches only.
- [x] **Cockpit switch count.** Decided: 4 switches per board, all three-position.
- [x] **Inputs per board.** Decided: 8 keys, 3 encoders, 2 sliders or 4 switches, one family per board, all on the same PCB. The motherboard has 8 keys.
- [x] **Encoder report layout.** Decided: interleaved, with encoder n's detents at index 2n and its button at 2n + 1.
- [x] **Encoder resolution.** Checked against the Bourns PEC11L datasheet: 15 pulses and 30 detents per turn, so 2 A/B edges per detent.
- [x] **Daughter configuration storage.** Decided: EEPROM bytes 0 to 2, `[C5][address][type]`; a blank EEPROM keeps the board off the bus.
- [x] **Daughter registers 0x03, 0x04 and 0x06.** Decided: 0x03 and 0x04 return 0x00 and the board's address, and 0x06 (the old chain position) is gone.

## 7. Documents to update

The documents in `Claude Instructions Drivers/` were rewritten on Dec 4, 2026 to match the current design. The Oct 30 versions are in its `archive (Oct 30 2026)` folder.

- [x] **Firmware Driver Summary and Driver Summary.** Match the fixed-address design, the input drivers, the key scanner and the removed database.
- [x] **Handshake and keystroke diagrams (`.puml`).** The gate, the ID resistor and the single encoder are gone. The handshake diagram is replaced by `board_discovery_sequence.puml`, which shows the fixed-address scan.
- [ ] **Re-render the `.puml` diagrams.** The updated diagrams haven't been rendered to images yet, so check them in a PlantUML viewer before putting them on slides.
- [ ] **Tell the PC app team** about: boards identified by address (`[02][slot][00][address][type][count]`); slots not matching physical order, and a returning board possibly taking a different slot; encoder detents as signed counts since the last event at even indices; cockpit positions 1 to 3; and the `[06][version]` reply, now version 2.
- [ ] **`DriverDocs` pages.** These don't update automatically, so edit them whenever the drivers change.

## 8. Development setup

- [ ] **Set up the MPLAB projects.** Use one project per board, with the source files and include paths listed in the [README](README.md). For the daughter, add a configuration per board with its `BOARD_I2C_ADDR` and `BOARD_INPUT_TYPE`, or program the EEPROM in MPLAB IPE.
- [ ] **Fix the VS Code include paths (optional).** The `cannot open source file` errors come from IntelliSense not knowing where the XC8 headers and the `Drivers` folder are. They don't affect the build.
