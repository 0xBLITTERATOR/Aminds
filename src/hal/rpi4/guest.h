/*
 * guest.h -- R0375. Runs R0362's frozen timed guest on the target.
 *
 * Confined to src/hal/rpi4/ per ADR-0008 and Manifest Sec 15.7: the
 * TRAP #15 hostcall service is a HARNESS, not part of the machine
 * model, and that separation survives the port.
 */
#ifndef AMINDS_HAL_RPI4_GUEST_H
#define AMINDS_HAL_RPI4_GUEST_H

#include "aminds/am_machine.h"

/* Returns 0 when every check passed. The machine is caller-owned and
 * must live in static storage or .bss - ADR-0016 C10. */
int guest_run(am_machine_t *m);

#endif
