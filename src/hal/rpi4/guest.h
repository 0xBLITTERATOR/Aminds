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

/*
 * R0444 (ADR-0052 D5 / §4): the same busy-guest timed run as
 * guest_measure_busy, but with the governor's per-field code path attached.
 * `on_field(field_ctx)` is called at every PAL field boundary (the model's
 * frame counter advancing) - main.c uses it to run the governor's per-field
 * work: the real-time deadline arithmetic, the zero-copy flip round-trip and
 * the elastic controller. Whether that callback ALSO busy-waits the throttle
 * is main.c's choice: with the wait it is the paced field-rate check (D4c,
 * reads ~1.0x); WITHOUT the wait it is the D5 capacity measurement (the
 * governor's compute+flip+resampler cost only, every real-time-sync idle
 * excluded - N1). Returns the real-time ratio x100 exactly as
 * guest_measure_busy, or 0 on failure.
 */
unsigned guest_measure_pacing(am_machine_t *m,
                              const struct am_display_sink *disp,
                              const struct am_audio_sink *aud,
                              void (*drain)(void *), void *drain_ctx,
                              void (*on_field)(void *), void *field_ctx);

/*
 * R0454 (ADR-0056 D8): a hook called at the END of each paced run
 * (guest_measure_pacing, guest_play_scale) - right after the run's loop,
 * outside its timed interval and BEFORE the run's own "[... run]" line, so
 * the audio driver can snapshot its counters "at the run's end, before any
 * print". Installed once by main.c; NULL uninstalls. guest.c knows nothing
 * of audio - it runs whatever is installed, or nothing (the shape of
 * uart0_set_wait_hook and am_fb_rpi4_set_wait_hook).
 */
void guest_set_run_end_hook(void (*hook)(void *), void *ctx);

/* R0447: the listening run - the scale guest, audio sink + governor callback,
 * for budget_cck colour clocks of Amiga time; returns the ratio x100. */
unsigned guest_play_scale(am_machine_t *m,
                          const am_audio_sink_t *aud,
                          void (*drain)(void *), void *drain_ctx,
                          void (*on_field)(void *), void *field_ctx,
                          uint64_t budget_cck);

#endif
