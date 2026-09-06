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

/* Forward decls for the Platform Output cost measurement (Research). */
struct am_display_sink;
struct am_audio_sink;

/*
 * Run the BUSY guest timed with the given sinks attached; returns the
 * real-time ratio x100 (e.g. 130 = 1.30x) or 0 on failure. `drain`, if
 * non-NULL, is called periodically so an audio device consumes its ring.
 */
unsigned guest_measure_busy(am_machine_t *m,
                            const struct am_display_sink *disp,
                            const struct am_audio_sink *aud,
                            void (*drain)(void *), void *drain_ctx);

#endif
