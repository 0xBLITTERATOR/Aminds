/*
 * guest.c -- R0375. R0362's timed 68000 guest, on the target.
 *
 * SAME BINARY, SAME MACHINE, DIFFERENT PLATFORM. Nothing else changed,
 * so any divergence in the output is a PORTING DEFECT and can be
 * nothing else. That is the whole design of this release.
 *
 * WHAT HAD TO BE PORTED, and it is two things rather than one. The
 * obvious half is the TRAP #15 hostcall service, which lives outside the
 * machine model (Manifest Sec 15.7) and whose target counterpart belongs
 * here. The half easy to forget is the MEASURING half: the host harness
 * also reads the machine's clock at each line and produces the
 * per-interval CCK figures that are the release's actual success
 * criterion. Without them the target would print twenty lines of text
 * and prove almost nothing.
 */
#include "guest.h"
#include "guest_image.h"
#include "guest_image_busy.h"
#include "guest_image_scale.h"   /* R0447: the listening guest */
#include "aminds/am_display_sink.h"
#include "aminds/am_audio_sink.h"
#include "uart0.h"

#include "aminds/am_machine.h"
#include "aminds/am_memory.h"
#include "aminds/am_cpu.h"
#include "aminds/am_timing.h"

#include <stdint.h>

/* R0359's hostcall micro-ABI and R0362's boot addresses, unchanged. */
#define HOSTSTUB_ADDRESS 0x00000FFCu
#define BOOT_SSP         0x00078000u
#define LOAD_ADDRESS     0x00000FFCu
#define ENTRY_ADDRESS    0x00001000u
#define STEP_CAP         400000000ull

#define EXPECTED_LINES 20
#define TARGET_CCK     ((uint64_t)2u * (uint64_t)AM_TIMING_CCK_HZ_PAL)
#define TOLERANCE_CCK  ((uint64_t)709u)

static char g_line[256];

/* R0454 (ADR-0056 D8): the run-end hook (guest.h). */
static void (*g_run_end_hook)(void *);
static void *g_run_end_ctx;

void guest_set_run_end_hook(void (*hook)(void *), void *ctx)
{
    g_run_end_hook = hook;
    g_run_end_ctx = ctx;
}

static void run_end(void)
{
    if (g_run_end_hook != NULL) {
        g_run_end_hook(g_run_end_ctx);
    }
}

/* ---- small formatters; the model's snprintf is not wanted here ---- */

static void put_dec_width(uint64_t v, int width)
{
    char tmp[24];
    int n = 0;
    int i;

    if (v == 0u) {
        tmp[n++] = '0';
    }
    while (v != 0u && n < 24) {
        tmp[n++] = (char)('0' + (int)(v % 10u));
        v /= 10u;
    }
    for (i = n; i < width; i++) {
        uart0_putc(' ');
    }
    while (n > 0) {
        n--;
        uart0_putc(tmp[n]);
    }
}

static void put_signed(int64_t v)
{
    if (v < 0) {
        uart0_putc('-');
        put_dec_width((uint64_t)(-v), 0);
    } else {
        uart0_putc('+');
        put_dec_width((uint64_t)v, 0);
    }
}

/* ---- the ARM generic timer: wall clock, and only wall clock -------- */

static uint64_t timer_now(void)
{
    uint64_t v;
    __asm__ volatile("isb" ::: "memory");
    __asm__ volatile("mrs %0, cntpct_el0" : "=r"(v));
    return v;
}

static uint64_t timer_hz(void)
{
    uint64_t v;
    __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(v));
    return v;
}

/* ------------------------------------------------------------------ */

int guest_run(am_machine_t *m)
{
    unsigned char vector_image[8];
    uint64_t steps = 0;
    uint64_t previous_cck = 0;
    uint64_t t0;
    uint64_t t1;
    uint64_t hz;
    uint32_t address = LOAD_ADDRESS;
    unsigned i;
    int lines = 0;
    int line_len = 0;
    int failures = 0;

    if (am_machine_init(m) != AM_OK) {
        uart0_puts("[FAIL] am_machine_init\n");
        return 4;
    }

    /* The guest, byte-for-byte from kernel8.img - no filesystem here. */
    for (i = 0u; i < GUEST_IMAGE_SIZE; i++) {
        if (am_memory_storage_write8(&m->memory, address, k_guest_image[i]) != AM_OK) {
            uart0_puts("[FAIL] guest load failed\n");
            return 4;
        }
        address++;
    }

    /* The historical boot (R0357), exactly as the host harness performs it. */
    vector_image[0] = (unsigned char)(BOOT_SSP >> 24);
    vector_image[1] = (unsigned char)((BOOT_SSP >> 16) & 0xFFu);
    vector_image[2] = (unsigned char)((BOOT_SSP >> 8) & 0xFFu);
    vector_image[3] = (unsigned char)(BOOT_SSP & 0xFFu);
    vector_image[4] = (unsigned char)(ENTRY_ADDRESS >> 24);
    vector_image[5] = (unsigned char)((ENTRY_ADDRESS >> 16) & 0xFFu);
    vector_image[6] = (unsigned char)((ENTRY_ADDRESS >> 8) & 0xFFu);
    vector_image[7] = (unsigned char)(ENTRY_ADDRESS & 0xFFu);
    if (am_memory_load_rom(&m->memory, vector_image, 8u) != AM_OK
            || am_machine_reset(m) != AM_OK
            || am_memory_set_overlay(&m->memory, 0) != AM_OK) {
        uart0_puts("[FAIL] historical boot\n");
        return 4;
    }

    uart0_puts("R0362: two seconds of Amiga time is ");
    put_dec_width(TARGET_CCK, 0);
    uart0_puts(" colour clocks (tolerance +/- ");
    put_dec_width(TOLERANCE_CCK, 0);
    uart0_puts(")\n");
    uart0_puts("The first line proves life; the rest arrive about two seconds\n");
    uart0_puts("of Amiga time apart. If nothing appears for minutes, it is hung.\n\n");

    hz = timer_hz();
    t0 = timer_now();

    while (!m->cpu.stopped) {
        if (steps++ >= STEP_CAP) {
            uart0_puts("[FAIL] step cap hit\n");
            return 3;
        }
        if (am_machine_step(m) != AM_OK) {
            uart0_puts("[FAIL] step failed\n");
            return 2;
        }
        if (m->cpu.pc == HOSTSTUB_ADDRESS) {
            char c = (char)(m->cpu.d[0] & 0xFFu);

            if (line_len < (int)sizeof(g_line) - 1) {
                g_line[line_len++] = c;
            }
            if (c == '\n') {
                g_line[line_len] = '\0';
                lines++;

                /* The text, checked character by character against
                 * R0362's own expectation. */
                {
                    static const char expected[] = "Amind Rulez!!\n";
                    int k = 0;
                    int same = 1;
                    while (expected[k] != '\0') {
                        if (g_line[k] != expected[k]) { same = 0; break; }
                        k++;
                    }
                    if (!same || g_line[k] != '\0') {
                        uart0_puts("  [FAIL] line text differs\n");
                        failures++;
                    }
                }

                /* THE MEASURING HALF. Same format as the host harness,
                 * so the two are diffable line for line. */
                uart0_puts("  line ");
                put_dec_width((uint64_t)lines, 2);
                uart0_puts(" at cck ");
                put_dec_width(m->timing.cck, 10);
                if (lines == 1) {
                    uart0_puts(" (first line: no interval yet)\n");
                } else {
                    uint64_t delta = m->timing.cck - previous_cck;

                    if (delta > TARGET_CCK + TOLERANCE_CCK
                            || delta + TOLERANCE_CCK < TARGET_CCK) {
                        uart0_puts("\n  [FAIL] interval ");
                        put_dec_width(delta, 0);
                        uart0_puts(" cck out of tolerance\n");
                        failures++;
                    } else {
                        uart0_puts("  interval ");
                        put_dec_width(delta, 0);
                        uart0_puts(" cck  (");
                        put_signed((int64_t)delta - (int64_t)TARGET_CCK);
                        uart0_puts(" from two seconds)\n");
                    }
                }
                previous_cck = m->timing.cck;
                line_len = 0;
            }
        }
    }

    t1 = timer_now();

    if (lines != EXPECTED_LINES) {
        uart0_puts("  [FAIL] wrong number of lines\n");
        failures++;
    }

    uart0_puts("\n");
    put_dec_width((uint64_t)lines, 0);
    uart0_puts(" lines, ");
    put_dec_width(steps, 0);
    uart0_puts(" steps, ");
    put_dec_width(m->timing.cck, 0);
    uart0_puts(" colour clocks = ");
    /* Computed from the clock, never hardcoded: a hardcoded 38.000
     * would keep printing while the cck beside it drifted, which is
     * exactly the kind of quietly-wrong output Sec 7.2 forbids. */
    {
        uint64_t milli = (m->timing.cck * 1000u) / (uint64_t)AM_TIMING_CCK_HZ_PAL;

        put_dec_width(milli / 1000u, 0);
        uart0_putc('.');
        put_dec_width((milli % 1000u) / 100u, 0);
        put_dec_width((milli % 100u) / 10u, 0);
        put_dec_width(milli % 10u, 0);
    }
    uart0_puts(" s of Amiga time\n");

    /* ---- The measurement, with its configuration attached ----------
     * R0363's rule: a performance number is published WITH the build
     * configuration on the same line, because R0362 once published
     * 0.469x without saying it was a -O0 build. */
    {
        uint64_t ticks = t1 - t0;
        uint64_t ms = (hz != 0u) ? ((ticks * 1000u) / hz) : 0u;
        uint64_t amiga_ms = 38000u;
        uint64_t ratio_x100 = (ms != 0u) ? ((amiga_ms * 100u) / ms) : 0u;

        uart0_puts("host wall clock ");
        put_dec_width(ms / 1000u, 0);
        uart0_putc('.');
        put_dec_width((ms % 1000u) / 100u, 0);
        put_dec_width((ms % 100u) / 10u, 0);
        put_dec_width(ms % 10u, 0);
        uart0_puts(" s (generic timer at ");
        put_dec_width(hz, 0);
        uart0_puts(" Hz) -> this machine runs at ");
        put_dec_width(ratio_x100 / 100u, 0);
        uart0_putc('.');
        put_dec_width((ratio_x100 % 100u) / 10u, 0);
        put_dec_width(ratio_x100 % 10u, 0);
        uart0_puts("x real Amiga speed on a Raspberry Pi 4,\n");
        uart0_puts("built -O3 -mcpu=cortex-a72 -flto, freestanding AArch64, MMU and both caches enabled.\n");
    }

    if (failures == 0) {
        uart0_puts("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    uart0_puts("=== RESULT: CHECKS FAILED ===\n");
    return 1;
}


/*
 * R-PO (Research: Platform Output cost) — run the BUSY guest timed with the
 * given HAL sinks attached, returning the real-time ratio x100 (130 =
 * 1.30x) or 0 on failure. Same frozen R0375 method as guest_run (fixed
 * 134,782,603-CCK budget, wall clock via the generic timer), but: the busy
 * guest (which opens a display, runs a Copper colour-bar list and plays
 * audio itself), no per-line interval report, and optional sinks whose
 * per-line framebuffer fill and per-64-CCK audio tap+drain are exactly the
 * Platform Output cost being measured. `drain` (if non-NULL) is called
 * every DRAIN_EVERY steps so the audio device consumes the ring at its own
 * rate without blocking the timed run. Detaches both sinks before returning.
 *
 * R0447 (boot 2 of 2026-09-09): the cadence is a DELIVERY requirement, not
 * a convenience. The PWM FIFO holds 16 words = 8 stereo pairs; at the tap's
 * 55,420 pairs/s (ADR-0046 D2, matched by R0447) it empties in 144 us, and
 * an empty FIFO makes the PWM insert gaps (PWM_STA GAPO) that no ring
 * counter sees. The busy guest executes ~707k steps/s (26.9M steps in 38 s),
 * so 144 us ~ 100 steps; the old 4096 (~5.8 ms) delivered ~5,900 pairs/s of
 * 55,420 (boot 2: drained=223,142 of produced+dropped=2.1M). 32 steps
 * (~45 us, a 3x margin under the FIFO time) keeps it fed; the call is a few
 * MMIO writes and costs <0.1 % of the run. The audio cost R-PO measures is
 * therefore the REAL delivery cost from here on.
 *
 * *[R0454, ADR-0056: the FIFO is 64 words = 32 pairs, about 577 us (the
 * datasheet's Figure 14 and section 8.1; R0447 boot 2's own 34 pairs per
 * refill from empty; R-AD3, pending its direct VERIFY), so the 16-word /
 * 144 us figure above was 4x conservative. It is kept, as a CONSERVATIVE
 * rule, for the polled fallback only (ADR-0056 D7), and so is DRAIN_EVERY.
 * On the DMA path `drain` is the producer: it refills the chain's free
 * segments (each 4.6 ms), and a call with nothing free costs a handful of
 * register reads.]*
 */
#define DRAIN_EVERY 32u

unsigned guest_measure_busy(am_machine_t *m,
                            const am_display_sink_t *disp,
                            const am_audio_sink_t *aud,
                            void (*drain)(void *), void *drain_ctx)
{
    unsigned char vector_image[8];
    uint64_t steps = 0;
    uint64_t t0;
    uint64_t t1;
    uint32_t address = LOAD_ADDRESS;
    unsigned i;
    int lines = 0;
    uint64_t ms;

    if (am_machine_init(m) != AM_OK) {
        return 0u;
    }
    for (i = 0u; i < GUEST_IMAGE_BUSY_SIZE; i++) {
        if (am_memory_storage_write8(&m->memory, address,
                                     k_guest_image_busy[i]) != AM_OK) {
            (void)am_machine_shutdown(m);
            return 0u;
        }
        address++;
    }
    vector_image[0] = (unsigned char)(BOOT_SSP >> 24);
    vector_image[1] = (unsigned char)((BOOT_SSP >> 16) & 0xFFu);
    vector_image[2] = (unsigned char)((BOOT_SSP >> 8) & 0xFFu);
    vector_image[3] = (unsigned char)(BOOT_SSP & 0xFFu);
    vector_image[4] = (unsigned char)(ENTRY_ADDRESS >> 24);
    vector_image[5] = (unsigned char)((ENTRY_ADDRESS >> 16) & 0xFFu);
    vector_image[6] = (unsigned char)((ENTRY_ADDRESS >> 8) & 0xFFu);
    vector_image[7] = (unsigned char)(ENTRY_ADDRESS & 0xFFu);
    if (am_memory_load_rom(&m->memory, vector_image, 8u) != AM_OK
            || am_machine_reset(m) != AM_OK
            || am_memory_set_overlay(&m->memory, 0) != AM_OK) {
        (void)am_machine_shutdown(m);
        return 0u;
    }

    /* Attach the configured HAL sinks (the machine-layer helpers, E3). */
    if (disp != NULL) {
        (void)am_machine_attach_display_sink(m, disp);
    }
    if (aud != NULL) {
        (void)am_machine_attach_audio_sink(m, aud);
    }

    t0 = timer_now();
    while (!m->cpu.stopped) {
        if (steps++ >= STEP_CAP) {
            break;
        }
        if (am_machine_step(m) != AM_OK) {
            break;
        }
        if (m->cpu.pc == HOSTSTUB_ADDRESS) {
            if ((char)(m->cpu.d[0] & 0xFFu) == '\n') {
                lines++;
            }
        }
        if (drain != NULL && (steps % DRAIN_EVERY) == 0u) {
            drain(drain_ctx);
        }
    }
    t1 = timer_now();

    if (aud != NULL) {
        (void)am_machine_detach_audio_sink(m);
    }
    if (disp != NULL) {
        (void)am_machine_detach_display_sink(m);
    }
    /* SHUTDOWN so the NEXT guest_measure_busy's am_machine_init succeeds.
     * Without this the 2nd/3rd runs saw AM_ERROR_ALREADY_INITIALIZED and
     * returned 0 - the +fb=0/+fb+audio=0 in the first R-PO capture. */
    (void)am_machine_shutdown(m);

    if (lines != EXPECTED_LINES) {
        return 0u;   /* the guest did not complete its 20 lines */
    }
    ms = ((t1 - t0) * 1000u) / timer_hz();
    /* Diagnostic: steps (instructions) and cck are the WORKLOAD; wall_ms is
     * the TIME. If steps/cck are constant run to run but wall_ms grows, the
     * CPU got slower (thermal/DVFS); if steps grow, the machine ran more
     * (a determinism/reset bug in this measurement). */
    uart0_puts("        [run] steps=");
    put_dec_width(steps, 0);
    uart0_puts(" cck=");
    put_dec_width(m->timing.cck, 0);
    uart0_puts(" wall_ms=");
    put_dec_width(ms, 0);
    uart0_puts("\n");
    if (ms == 0u) {
        return 0u;
    }
    return (unsigned)((38000u * 100u) / ms);   /* ratio x100 */
}

/*
 * R0444 (ADR-0052 D5 / §4): the busy guest timed with the governor's
 * per-field code path attached. Structurally identical to
 * guest_measure_busy (the frozen R0375 method, same fixed CCK budget, same
 * wall clock, same boot/load), with ONE addition: `on_field(field_ctx)` is
 * invoked at each PAL field boundary - the model's frame counter advancing.
 * That callback carries the whole governor per-field cost (deadline
 * arithmetic + zero-copy flip round-trip + elastic controller), and, in the
 * paced variant, the throttle busy-wait; this function times the run around
 * it and reports the resulting ratio x100. It is deliberately a separate
 * function, not a new parameter on guest_measure_busy: that would churn ~14
 * frozen R-PO/PMU call sites for no behavioural gain (Manifest 6.5,
 * smallest correct change).
 */
unsigned guest_measure_pacing(am_machine_t *m,
                              const am_display_sink_t *disp,
                              const am_audio_sink_t *aud,
                              void (*drain)(void *), void *drain_ctx,
                              void (*on_field)(void *), void *field_ctx)
{
    unsigned char vector_image[8];
    uint64_t steps = 0;
    uint64_t t0;
    uint64_t t1;
    uint32_t address = LOAD_ADDRESS;
    uint32_t last_frame;
    unsigned i;
    int lines = 0;
    uint64_t ms;

    if (am_machine_init(m) != AM_OK) {
        return 0u;
    }
    for (i = 0u; i < GUEST_IMAGE_BUSY_SIZE; i++) {
        if (am_memory_storage_write8(&m->memory, address,
                                     k_guest_image_busy[i]) != AM_OK) {
            (void)am_machine_shutdown(m);
            return 0u;
        }
        address++;
    }
    vector_image[0] = (unsigned char)(BOOT_SSP >> 24);
    vector_image[1] = (unsigned char)((BOOT_SSP >> 16) & 0xFFu);
    vector_image[2] = (unsigned char)((BOOT_SSP >> 8) & 0xFFu);
    vector_image[3] = (unsigned char)(BOOT_SSP & 0xFFu);
    vector_image[4] = (unsigned char)(ENTRY_ADDRESS >> 24);
    vector_image[5] = (unsigned char)((ENTRY_ADDRESS >> 16) & 0xFFu);
    vector_image[6] = (unsigned char)((ENTRY_ADDRESS >> 8) & 0xFFu);
    vector_image[7] = (unsigned char)(ENTRY_ADDRESS & 0xFFu);
    if (am_memory_load_rom(&m->memory, vector_image, 8u) != AM_OK
            || am_machine_reset(m) != AM_OK
            || am_memory_set_overlay(&m->memory, 0) != AM_OK) {
        (void)am_machine_shutdown(m);
        return 0u;
    }

    if (disp != NULL) {
        (void)am_machine_attach_display_sink(m, disp);
    }
    if (aud != NULL) {
        (void)am_machine_attach_audio_sink(m, aud);
    }

    last_frame = m->timing.frame;
    t0 = timer_now();
    while (!m->cpu.stopped) {
        if (steps++ >= STEP_CAP) {
            break;
        }
        if (am_machine_step(m) != AM_OK) {
            break;
        }
        /* The governor's per-field work at the field boundary. */
        if (m->timing.frame != last_frame) {
            last_frame = m->timing.frame;
            if (on_field != NULL) {
                on_field(field_ctx);
            }
        }
        if (m->cpu.pc == HOSTSTUB_ADDRESS) {
            if ((char)(m->cpu.d[0] & 0xFFu) == '\n') {
                lines++;
            }
        }
        if (drain != NULL && (steps % DRAIN_EVERY) == 0u) {
            drain(drain_ctx);
        }
    }
    t1 = timer_now();
    run_end();   /* R0454 (ADR-0056 D8): the run's end, before any print */

    if (aud != NULL) {
        (void)am_machine_detach_audio_sink(m);
    }
    if (disp != NULL) {
        (void)am_machine_detach_display_sink(m);
    }
    (void)am_machine_shutdown(m);

    if (lines != EXPECTED_LINES) {
        return 0u;
    }
    ms = ((t1 - t0) * 1000u) / timer_hz();
    uart0_puts("        [pacing run] steps=");
    put_dec_width(steps, 0);
    uart0_puts(" cck=");
    put_dec_width(m->timing.cck, 0);
    uart0_puts(" wall_ms=");
    put_dec_width(ms, 0);
    uart0_puts("\n");
    if (ms == 0u) {
        return 0u;
    }
    return (unsigned)((38000u * 100u) / ms);   /* ratio x100 */
}

/*
 * R0447 - THE LISTENING RUN. The scale guest (tests/execution/scale.c: a
 * C-major scale on AUD0, forever, no display) run with the audio sink
 * attached and the governor's paced per-field callback, for `budget_cck`
 * colour clocks of Amiga time (10 s = 35,468,950), so what the ear hears is
 * the model's own audio through the R0447 delivery path at real time. Same
 * loader and loop as guest_measure_pacing; no line count (the guest prints
 * nothing) and a time budget instead of the guest's own STOP. Returns the
 * real-time ratio x100 (expect ~100 when paced), 0 on failure.
 */
unsigned guest_play_scale(am_machine_t *m,
                          const am_audio_sink_t *aud,
                          void (*drain)(void *), void *drain_ctx,
                          void (*on_field)(void *), void *field_ctx,
                          uint64_t budget_cck)
{
    unsigned char vector_image[8];
    uint64_t steps = 0;
    uint64_t t0;
    uint64_t t1;
    uint32_t address = LOAD_ADDRESS;
    uint32_t last_frame;
    unsigned i;
    uint64_t ms;

    if (am_machine_init(m) != AM_OK) {
        return 0u;
    }
    for (i = 0u; i < GUEST_IMAGE_SCALE_SIZE; i++) {
        if (am_memory_storage_write8(&m->memory, address,
                                     k_guest_image_scale[i]) != AM_OK) {
            (void)am_machine_shutdown(m);
            return 0u;
        }
        address++;
    }
    vector_image[0] = (unsigned char)(BOOT_SSP >> 24);
    vector_image[1] = (unsigned char)((BOOT_SSP >> 16) & 0xFFu);
    vector_image[2] = (unsigned char)((BOOT_SSP >> 8) & 0xFFu);
    vector_image[3] = (unsigned char)(BOOT_SSP & 0xFFu);
    vector_image[4] = (unsigned char)(ENTRY_ADDRESS >> 24);
    vector_image[5] = (unsigned char)((ENTRY_ADDRESS >> 16) & 0xFFu);
    vector_image[6] = (unsigned char)((ENTRY_ADDRESS >> 8) & 0xFFu);
    vector_image[7] = (unsigned char)(ENTRY_ADDRESS & 0xFFu);
    if (am_memory_load_rom(&m->memory, vector_image, 8u) != AM_OK
            || am_machine_reset(m) != AM_OK
            || am_memory_set_overlay(&m->memory, 0) != AM_OK) {
        (void)am_machine_shutdown(m);
        return 0u;
    }
    if (aud != NULL) {
        (void)am_machine_attach_audio_sink(m, aud);
    }

    last_frame = m->timing.frame;
    t0 = timer_now();
    {
        uint64_t next_mark = (uint64_t)AM_TIMING_CCK_HZ_PAL;   /* one Amiga second */
        while (!m->cpu.stopped && m->timing.cck < budget_cck) {
            if (steps++ >= STEP_CAP) {
                break;
            }
            if (am_machine_step(m) != AM_OK) {
                break;
            }
            if (m->timing.frame != last_frame) {
                last_frame = m->timing.frame;
                if (on_field != NULL) {
                    on_field(field_ctx);
                }
            }
            if (drain != NULL && (steps % DRAIN_EVERY) == 0u) {
                drain(drain_ctx);
            }
            /* R0453: ONE STATUS LINE PER AMIGA SECOND, DURING THE AUDIO.
             * R0447 boot 6 removed these lines because the polled UART blocked
             * the core ~3 ms per line against the PWM FIFO's 144 us *[R0454:
             * 64 words, about 577 us - ADR-0056 R-AD3]* and
             * Francesco heard each one as a crackle. Since R0453 the UART's
             * TX wait runs the audio drain (uart0_set_wait_hook), so the lines
             * are back - as the release's own audible test: the scale must
             * stay clean by ear with them, and fifo_empty_drains stay 0. */
            if (m->timing.cck >= next_mark) {
                uart0_puts("        [scale] second ");
                put_dec_width(next_mark / (uint64_t)AM_TIMING_CCK_HZ_PAL, 0);
                uart0_puts(" cck=");
                put_dec_width(m->timing.cck, 0);
                uart0_puts("\n");
                next_mark += (uint64_t)AM_TIMING_CCK_HZ_PAL;
            }
        }
    }
    t1 = timer_now();
    run_end();   /* R0454 (ADR-0056 D8): the run's end, before any print */

    if (aud != NULL) {
        (void)am_machine_detach_audio_sink(m);
    }
    (void)am_machine_shutdown(m);

    ms = ((t1 - t0) * 1000u) / timer_hz();
    uart0_puts("        [scale run] steps=");
    put_dec_width(steps, 0);
    uart0_puts(" cck=");
    put_dec_width(m->timing.cck, 0);
    uart0_puts(" wall_ms=");
    put_dec_width(ms, 0);
    uart0_puts("\n");
    if (ms == 0u) {
        return 0u;
    }
    /* ratio x100 = (Amiga ms / wall ms) x 100; Amiga ms = cck * 1000 / CCK_HZ */
    return (unsigned)(((m->timing.cck * 1000u / AM_TIMING_CCK_HZ_PAL) * 100u) / ms);
}
