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

/*
 * R0528 (ADR-0072 D1): the Kickstart run's presentation log. Installed once by
 * main.c before guest_run_kickstart, which gives the machine the log
 * (am_machine_present_start) right after it attaches the sinks, so the sinks
 * run at every step's end, outside the clock. NULL (the default) leaves the
 * machine without one: the sinks run in the clock. A setter, not a parameter
 * of guest_run_kickstart, for the reason R0470 gave for composing locally
 * (main.c, ks_field): the function's signature stays as it was. The log is
 * the caller's static storage (0.96 MB).
 */
struct am_present_log;
void guest_set_present_log(struct am_present_log *log);
#ifdef AM_EXT_DRIVES
/*
 * R0571 (ADR-0092 D3.1-D3.2, RATIFIED by Francesco 2026-11-24, "a: ratifico (Recommended)"; spec 3.2): THE PROFILE THE KICKSTART STAGE
 * COMPOSES WITH, chosen by main.c's boot stop from /aminds/drives.txt before guest_run_kickstart. A STAGE setter, the R0528 pattern above:
 * called once, before the composition, read only by the composition; it sets no field of a profile object and nothing in a composed
 * machine (ADR-0020 D1, ADR-0091 D2.4). NULL, or never called: am_machine_profile_a500_pal.
 */
void guest_set_machine_profile(const am_machine_profile_t *p);
#endif

#ifdef AMINDS_KICKSTART
/*
 * R0592 (ADR-0097 D5, KS-6.3, RATIFIED by Francesco 2026-12-15, "a: ratifico (Recommended)"): THE ROM THE KICKSTART STAGE LOADS, read from the card
 * and recognised by main.c's ROM step before the composition (the guest_set_machine_profile shape). Called once, on OK only; the bytes are the card's
 * (the buffer main.c owns), `sha256_hex` the 64 hex characters of their digest, printed in the opening banner's 16-hex prefix. The stage hands them to
 * am_memory_load_rom unchanged (KS-6.4) and never learns where they came from. Without a call guest_run_kickstart returns 4.
 */
void guest_set_kickstart_rom(const uint8_t *rom, uint32_t size, const char sha256_hex[65]);
#endif

/*
 * R0532 (ADR-0072 A1.D3): the log's copy range, the lines and periods the board's
 * display sink reads. Installed once by main.c beside guest_set_present_log;
 * guest_run_kickstart declares it right after am_machine_present_start. All zero
 * (the default) declares none: the whole row.
 */
void guest_set_present_window(unsigned first_line, unsigned lines, unsigned first_period, unsigned periods);

/* R0447: the listening run - the scale guest, audio sink + governor callback,
 * for budget_cck colour clocks of Amiga time; returns the ratio x100. */
unsigned guest_play_scale(am_machine_t *m,
                          const am_audio_sink_t *aud,
                          void (*drain)(void *), void *drain_ctx,
                          void (*on_field)(void *), void *field_ctx,
                          uint64_t budget_cck);

/* R0459: the music guest (Wagner, "Walkurenritt", four voices in stereo,
 * 30 s of Amiga time, timed by the guest itself) - the listening run's
 * loader and loop, labelled "[music]". */
unsigned guest_play_music(am_machine_t *m,
                          const am_audio_sink_t *aud,
                          void (*drain)(void *), void *drain_ctx,
                          void (*on_field)(void *), void *field_ctx,
                          uint64_t budget_cck);

#ifdef AMINDS_KICKSTART
/*
 * R0449 - THE KICKSTART STAGE (release document scope item 3; compiled only
 * into the image configured with AMINDS_KICKSTART_ROM). Loads the ROM the card gave
 * (R0592: guest_set_kickstart_rom; no image embeds it), resets the machine and steps it FOR EVER under
 * the paced governor with the display and audio sinks attached - no keyboard
 * (finding 1), no guest seed, no HOSTSTUB stop, no step cap. Returns only on
 * failure (a failing step prints its PC first); the caller then halts.
 *
 * The HAL's own halves stay in main.c and arrive as callbacks, all with ctx:
 *   drain(drain_ctx) - every DRAIN_EVERY steps (the audio FIFO feed);
 *   on_start(ctx)    - once, after the load, the reset and the sinks' attach,
 *                      before the first step: the governor prime and the
 *                      audio counters' reset;
 *   on_field(ctx)    - at every PAL field boundary: the paced governor;
 *   on_status(ctx, s) - inside each 5 s status line, after the machine-side
 *                      fields: appends the HAL-side ones (the audio counters,
 *                      the SoC's throttle flags); the runner ends the line.
 *                      `s` is the line's own elapsed time in SECONDS of
 *                      Amiga time, the same number the line prints.
 *
 *                      R0454 (ADR-0056 D8, Amendment A2.2(1), RATIFIED
 *                      2026-09-11) is why it is passed. This stage NEVER
 *                      ENDS, so D8's window [prime, run end] has no natural
 *                      end and the amendment DECLARED one: the t = 60 s
 *                      status. The HAL half has to recognise that instant,
 *                      and the only honest way for it to do so is to be
 *                      told which status this is - counting callbacks and
 *                      calling the twelfth "60 s" would encode the runner's
 *                      cadence in the caller, which is exactly the hidden
 *                      constant No Magic forbids (Manifest 7.2).
 *
 * R0520 (ADR-0068 D5): the loop watches the machine's line serial through
 * am_line_watch_t (am_machine.h) and, after every step that closes a line,
 * calls on_field(ctx) when the bus closed a field (R0521, ADR-0069 D6:
 * bus.fields_closed, not timing.frame) and on_boundary(ctx) otherwise
 * - the boundary the HAL-side models' machine-facing steps run at - then
 * rebases the watch (a /KBRST reset inside the callback changes the serial).
 * After either callback it checks guest_request_halt(): if a callback asked
 * for a halt, the loop prints its line and returns 2, the path a failing
 * step takes.
 */
int guest_run_kickstart(am_machine_t *m,
                        const am_display_sink_t *disp,
                        const am_audio_sink_t *aud,
                        void (*drain)(void *), void *drain_ctx,
                        void (*on_start)(void *),
                        void (*on_field)(void *),
                        void (*on_boundary)(void *),
                        void (*on_status)(void *, uint64_t), void *ctx);

/*
 * R0520 (ADR-0068 D3, Decision 1(b)): a boundary callback whose machine is no
 * longer in a defined state (the /KBRST am_machine_reset failed) asks the
 * Kickstart loop to stop. The callbacks are void; the loop checks the request
 * after every on_field/on_boundary and returns 2, reaching main.c's "the
 * Kickstart stage STOPPED" line and its halt.
 */
void guest_request_halt(void);

#ifdef AMINDS_BOARD_HASH
/*
 * R0522 (ADR-0070 D2, ratified 2026-10-04) - THE HASH IMAGE'S ACCESSORS
 * (compiled only with AMINDS_BOARD_HASH=ON). The HAL code in main.c and
 * kbd_input.c reads no am_bus_t field (Manifest Sec 14.2): guest.c captures
 * the boundary's key at boundary entry - the line watch's field count
 * (am_line_watch_t.fields, the documented copy of bus.fields_closed:
 * ADR-0070's reading of Sec 14.2, Decision (b)) and timing.vpos - and owns
 * the board's am_line_t.
 *
 *   guest_boundary_key  the key of the boundary being run (the record sink
 *                       keys its [BI] line with it);
 *   guest_line_terms    the line, for its driver terms: main.c writes
 *                       model_hash (once per boundary, immediately after
 *                       am_input_port_boundary returns), the record sink
 *                       folds pub_digest/pub_count. Nothing else writes them.
 */
void       guest_boundary_key(uint64_t *field, uint16_t *line);
am_line_t *guest_line_terms(void);
#endif
#endif

#endif
