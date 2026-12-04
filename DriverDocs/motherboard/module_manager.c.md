# module_manager.c

Source: `Drivers/motherboard/module_manager.c`
Interface: [module_manager.h](module_manager.h.md)

## What it does

Runs the motherboard's schedule for the daughter boards. It combines three parts from the design: the polling schedule, the event aggregator (which adds the slot to each event and tracks held keys), and the module manager (which handles boards joining and dropping out).

## Inputs and outputs

The function-level inputs and outputs are listed in [module_manager.h](module_manager.h.md). This file also interacts with:

| Direction | Item | Use |
|---|---|---|
| Input | `tick_now()` | Timing of polls and the background scan |
| Input | [daughter_protocol](daughter_protocol.h.md) | Events and slider or switch states from each board |
| Input and output | [chain](chain.h.md) | Which board is in each slot; scanning and removing |
| Output | [report_queue](report_queue.h.md) | Every report for the PC |

## How it works

### Start-up

`module_manager_init()` clears every slot's state, empties the report queue, queues a chain reset, and runs a full address scan with `chain_scan_all()`. The attach reports and chain complete follow on the first `module_manager_task()` call.

### Schedule

| When | Action |
|---|---|
| Every call, if the PC asked | Start the list modules replay |
| Every call | Announce any boards the PC doesn't know about yet |
| Every 5 ms | Read events from each announced board |
| Every 5 ms | Probe the next 8 addresses for a newly connected board, so a full sweep takes about 70 ms |

### Announcing boards

A new board's attach report, `[02][slot][00][address][type][count]`, goes out followed by its current state if it's a slider or cockpit board, so the PC starts in sync. Boards are announced in slot order.

- **A board waits until all of its reports fit in the queue,** so they stay together.
- **A board isn't polled until it has been announced,** so the PC always gets its attach report before any of its events.
- **At most `SNAPSHOT_MAX` (8) states are read for each board,** whatever input count it reports, so a bad count can't stall the queue.

After the start-up scan and after a list modules replay, a chain complete report follows the last attach. A board found later by the background scan gets only an attach.

### Listing modules for the PC

The PC's `0x10` command reaches this file through `module_manager_list_modules()`, which only sets a flag. On the next `module_manager_task()` call, `replay_layout()`:

1. Queues a chain reset. If the queue is full, it tries again on the next call.
2. Marks every board as not announced, and chain complete as due.

The normal announcing step then sends every attach report and the slider and switch states again, followed by chain complete. Nothing happens on the bus apart from re-reading those states.

Boards aren't polled until they're announced again, which keeps each attach report ahead of that board's events. Their events wait on the daughter boards in the meantime. Held inputs are kept, so a board that drops out later still gets its releases.

### Polling

For each announced board, in slot order:

1. Works out how many events the report queue has room for, up to 16.
2. Calls `dp_read_events()` with that limit.
3. Sends every event received as `[01][slot][index][value]` and updates the held inputs, even if the read then returned an error, because the daughter has already removed those events.
4. Clears the board's failure count if the read succeeded, or adds to it if not.

**When the queue is full,** the limit is 0. The poll still happens, because it's also how a dropped board is noticed, but it takes no events. They wait on the daughter, in order, so a slow PC doesn't lose them. If the daughter's own 16-entry queue then fills, its input driver holds the changes back until there's room.

### Held inputs

One bit per input tracks what's currently held on each board:

| Input | Tracked as held? |
|---|---|
| Key switches | Yes |
| Encoder buttons (odd indices 1, 3, 5) | Yes |
| Encoder detent counts (even indices 0, 2, 4) | No, they aren't a pressed state |
| Sliders and cockpit switches | No, they stay where they're set |

### When a board drops out

A board counts as lost after `NACK_LIMIT` (2) failed polls in a row, which takes about 10 ms. Any failure counts, not only a NACK, because a board unplugged part way through a read can look like a timeout or a corrupt count. `remove_board()` then queues:

1. A release for each of that board's held inputs
2. A detach, `[03][slot][00][address]`

and frees the slot. **Only that board is affected.** The other boards keep their addresses and slots, so there's no chain reset and nothing is re-registered.

A lost board is only removed once all of its reports fit in the queue. Until then it stays in its slot and isn't read, and removal is retried on every poll. Nothing already queued is ever thrown away.

A board that's plugged back in is found by the background scan and takes the lowest free slot, which may not be its old one.

## Testing

The real `module_manager.c`, `chain.c` and `report_queue.c` were run in the MPLAB X simulator against fake daughter boards that replace `daughter_protocol.c`. All 49 checks passed.

| Area | What was checked |
|---|---|
| Start-up | All 112 addresses probed; exact report order: chain reset, three attaches in slot order with the slider's two states, chain complete with a count of 3; a board with an invalid type is left out |
| Events | A key press and an encoder's button and detent count arrive with the right slot, in order |
| Drop-out | One failed poll is ignored; the second removes the board with a release for its held key, then a detach |
| Held inputs | An encoder board that drops with its button held gets a release for the button (odd index) but not for the detent count |
| New boards | A board at 0x10 plugged in later is found within 100 ms, takes the lowest free slot, and is announced with its 4 switch states; another board keeps its slot |
| List modules | Chain reset, then each board's attach and states in slot order, then chain complete with the right count |
| Full queue | Events wait on the board; a lost board isn't removed while its detach won't fit, then is removed once there's room |

**Not tested:** real boards over a real bus, or real USB. The test files aren't in the repository.
