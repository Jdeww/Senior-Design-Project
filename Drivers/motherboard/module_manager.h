/*
 * module_manager.h - Keeps the boards running: polls each one for events, turns
 * them into reports for the PC, scans for boards being plugged in, and removes
 * boards that stop answering.
 *
 * Main loop only. The system tick must be running with interrupts enabled first.
 */
#ifndef MODULE_MANAGER_H
#define MODULE_MANAGER_H

/* Call once at boot. Scans every address and queues the start-up reports. */
void module_manager_init(void);

/* Call on every main loop pass. Does its own timing. */
void module_manager_task(void);

/* The PC's list modules command (0x10). On a later module_manager_task() call,
 * sends a chain reset, then every board's attach report and slider and switch
 * states again, then chain complete. Nothing on the bus changes. */
void module_manager_list_modules(void);

#endif /* MODULE_MANAGER_H */
