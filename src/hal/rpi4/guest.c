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
#include "am_pmu_rpi4.h"
#include "guest.h"
#include "guest_image.h"
#include "guest_image_busy.h"
#include "guest_image_scale.h"   /* R0447: the listening guest */
#include "guest_image_valkyries.h"   /* R0459: the music guest */
#include "aminds/am_display_sink.h"
#include "aminds/am_audio_sink.h"
#include "uart0.h"
#ifdef AM_CORES_C0P
#include "core0_probe.h"   /* R0562 (his Q2 a): the core-0 probe, AMINDS_CORE0_PROBE only */
#endif
#ifdef AMINDS_SMP_BARRIER
#include "smp_bar.h"        /* R0536 (ADR-0075): the barrier instrument - Kickstart bench images with AMINDS_SMP_BARRIER only */
#endif
#ifdef AM_CORES_USB
#include "usb_boot.h"       /* R0568 (ADR-0090 D14.3 as corrected by his G3-F1 a): usb0_after_status, AMINDS_USB_HOST only */
#endif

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

/* R0528 (ADR-0072 D1): the Kickstart run's log (guest.h), or NULL */
static struct am_present_log *g_ks_plog;

void guest_set_present_log(struct am_present_log *log)
{
    g_ks_plog = log;
}
#ifdef AM_EXT_DRIVES
/* R0571 (ADR-0092 D3.1; spec 3.2): the stage's profile (guest.h), or NULL = a500_pal; read only by the composition below */
static const am_machine_profile_t *g_ks_profile;

void guest_set_machine_profile(const am_machine_profile_t *p)
{
    g_ks_profile = p;
}
#endif

/* R0532 (ADR-0072 A1.D3): the Kickstart run's copy range (guest.h); win_pers 0 = none declared */
static unsigned g_ks_win_line0, g_ks_win_lines, g_ks_win_per0, g_ks_win_pers;

void guest_set_present_window(unsigned first_line, unsigned lines, unsigned first_period, unsigned periods)
{
    g_ks_win_line0 = first_line; g_ks_win_lines = lines; g_ks_win_per0 = first_period; g_ks_win_pers = periods;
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

                /* R0460 (ADR-0057 D2.2): the PMU's wrap poll, here and
                 * nowhere else. The event counters are 32-bit and
                 * INST_RETIRED reaches 2^32 in about 1.33 s on this
                 * board; these boundaries are ~0.63 s apart even on the
                 * slowest image, a 2.1x margin against the double wrap
                 * that would lose a count. It is OUTSIDE the model's step
                 * loop - twenty reads in a whole run - and it is a no-op
                 * unless am_pmu_rpi4_begin() succeeded. */
                am_pmu_rpi4_poll();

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
/*
 * R0459: the listening run above, for ANY embedded audio guest - the image
 * and the label its per-second lines carry are parameters. The scale runs
 * through it unchanged (guest_play_scale below), and so does the music
 * guest (guest_play_music). The guest may also end on its own: crt0's STOP
 * ends the loop, as the budget does.
 */
static unsigned guest_play_image(am_machine_t *m,
                                 const unsigned char *image, uint32_t image_size,
                                 const char *tag,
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
    for (i = 0u; i < image_size; i++) {
        if (am_memory_storage_write8(&m->memory, address,
                                     image[i]) != AM_OK) {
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
                uart0_puts("        [");
                uart0_puts(tag);
                uart0_puts("] second ");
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
    uart0_puts("        [");
    uart0_puts(tag);
    uart0_puts(" run] steps=");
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

unsigned guest_play_scale(am_machine_t *m,
                          const am_audio_sink_t *aud,
                          void (*drain)(void *), void *drain_ctx,
                          void (*on_field)(void *), void *field_ctx,
                          uint64_t budget_cck)
{
    return guest_play_image(m, k_guest_image_scale, GUEST_IMAGE_SCALE_SIZE, "scale",
                            aud, drain, drain_ctx, on_field, field_ctx, budget_cck);
}

/*
 * R0459 - THE MUSIC RUN. Wagner's "Walkurenritt" (public domain), the
 * project's own four-voice stereo reduction of its opening 30 s
 * (tests/execution/valkyries.c): AUD0 and AUD3 on the left, AUD1 and AUD2
 * on the right. The guest times itself by the beam (1500 frames) and ends
 * with STOP; the budget is a bound.
 */
unsigned guest_play_music(am_machine_t *m,
                          const am_audio_sink_t *aud,
                          void (*drain)(void *), void *drain_ctx,
                          void (*on_field)(void *), void *field_ctx,
                          uint64_t budget_cck)
{
    return guest_play_image(m, k_guest_image_valkyries, GUEST_IMAGE_VALKYRIES_SIZE, "music",
                            aud, drain, drain_ctx, on_field, field_ctx, budget_cck);
}

#ifdef AMINDS_KICKSTART
/*
 * R0449 - THE KICKSTART STAGE. The real System ROM, executed from reset on
 * the target, under the shipped governor, until power-off.
 *
 * R0592 (ADR-0097 D2, D5, RATIFIED by Francesco 2026-12-15; spec KS-6.3, KS-6.4): no image embeds the ROM. The generated header
 * kickstart_image.h and its symbol are gone (ADR-0097, KS-4.1); the bytes are the card's, read and recognised by main.c's ROM step
 * before the machine is composed and handed in by guest_set_kickstart_rom. Nothing in this block is compiled into an image configured
 * without AMINDS_KICKSTART_ROM (now a boolean: the Kickstart image).
 */
#include "aminds/am_cia.h"

/* R0592 (KS-6.3): the card's ROM, set once by main.c's ROM step on OK (the guest_set_machine_profile shape); read only by the composition */
static const uint8_t *g_ks_rom;
static uint32_t g_ks_rom_size;
static const char *g_ks_rom_sha;

void guest_set_kickstart_rom(const uint8_t *rom, uint32_t size, const char sha256_hex[65])
{
    g_ks_rom = rom;
    g_ks_rom_size = size;
    g_ks_rom_sha = sha256_hex;
}

/* Finding 5: the stage's UNIQUE banner. Under -flto the runner may be
 * inlined away, so Gate 4 proves this block present or absent by grepping
 * kernel8.img for this string, never by `nm`. It must appear nowhere else. */
#define KS_BANNER "=== Aminds R0449 - Kickstart 1.3 cold start ==="

/* One status line every 5 s of Amiga time (scope item 4(b)). */
#define KS_STATUS_CCK ((uint64_t)5u * (uint64_t)AM_TIMING_CCK_HZ_PAL)

/* R0520 (ADR-0068 D3, Decision 1(b)): set by guest_request_halt() from inside
 * a boundary callback; the Kickstart loop returns 2 on it. */
static int g_ks_halt_requested;

void guest_request_halt(void)
{
    g_ks_halt_requested = 1;
}

#ifdef AMINDS_BOARD_HASH
/*
 * R0522 (ADR-0070 D2, D4, ratified 2026-10-04) - THE HASH IMAGE. Compiled only
 * with AMINDS_BOARD_HASH=ON; the bench images carry none of this block nor
 * the four marked places in guest_run_kickstart below.
 *
 * THE LINE is the board's, attached between the ROM load and the reset, as
 * the exporter attaches it (ADR-0068 D6), so the reset's record is hashed. It
 * is a file-scope static, not a local of guest_run_kickstart as ADR-0070 D2
 * words it, because guest_line_terms() must reach it; guest_run_kickstart is
 * still its only attacher.
 *
 * THE BOUNDARY'S KEY - the watch's field count and timing.vpos - is captured
 * at boundary entry, before on_field/on_boundary, and bh_boundary_key emits
 * [BK] by D4's two rules (board_hash.c: one code with R0522's host harness).
 *
 * THE BARRIERS run after the callbacks - after ks_field's write-through - and
 * before the rebase; on_barrier feeds the field partition, and the [BH] line
 * of each partition the call closed is appended after it returns. A failing
 * barriers call takes the halt path (ADR-0068 D3's mechanism), which drains
 * the RAM buffer before it stops.
 */
#include "board_hash.h"

static am_line_t g_ks_line;
static uint64_t  g_ks_key_field;
static uint16_t  g_ks_key_line;

static void ks_hash_on_barrier(void *ctx, uint32_t frame, uint16_t vpos,
                               uint64_t line_index, uint64_t hash)
{
    (void)ctx;
    (void)vpos;
    bh_barrier(frame, line_index, hash);
}

void guest_boundary_key(uint64_t *field, uint16_t *line)
{
    *field = g_ks_key_field;
    *line = g_ks_key_line;
}

am_line_t *guest_line_terms(void)
{
    return &g_ks_line;
}
#endif /* AMINDS_BOARD_HASH */
#ifdef AM_CORES
#include "board_cores.h"   /* R0542 (ADR-0081 D17): every cores image (C, H, W, K); outside the hash block */
#endif

static void ks_put_hex(uint32_t v, int digits)
{
    static const char hex[] = "0123456789ABCDEF";
    int i;

    for (i = digits - 1; i >= 0; i--) {
        uart0_putc(hex[(v >> (4 * i)) & 0xFu]);
    }
}

int guest_run_kickstart(am_machine_t *m,
                        const am_display_sink_t *disp,
                        const am_audio_sink_t *aud,
                        void (*drain)(void *), void *drain_ctx,
                        void (*on_start)(void *),
                        void (*on_field)(void *),
                        void (*on_boundary)(void *),
                        void (*on_status)(void *, uint64_t), void *ctx)
{
    uint64_t steps = 0;
    uint64_t next_status = KS_STATUS_CCK;
    uint64_t mark_cck;
    uint64_t mark_t;
    uint64_t max_step_cck = 0;
    uint64_t pmu_prev[AM_PMU_RPI4_COUNTERS + 1u];   /* R0532 A2.D2: the last status line's totals: cycles, then the six events; written whole by the baseline snapshot before any use (pmu_ok), and NOT zero-initialised: under -flto an initialiser of this size becomes a call to memset, which the image does not link */
    int pmu_ok;
    uint64_t hz = timer_hz();
    am_line_watch_t watch;   /* R0520 (ADR-0068 D5): replaces last_frame; R0521 (ADR-0069 D6): its FIELD is the bus's wrap counter */
    int led;
    int i;

    /* R0532 A2.D2: the counters run from here to power-off, begun before everything the stage does so that the probe's spin is in no window. */
    pmu_ok = am_pmu_rpi4_begin();
#ifdef AMINDS_SMP_BARRIER
    smp_bar_part_a(pmu_ok);   /* R0536 (ADR-0075 D6): the boot micro-benchmark, before the machine exists; the governor is primed after it (on_start) */
#endif
    /* R0592 (KS-6.3): defence - the stage can never run ROM-less (main.c's ROM step hands the card's ROM in on OK before this call) */
    if (g_ks_rom == NULL) {
        uart0_puts("[R0449 KS] [FAIL] no ROM handed in\n");
        return 4;
    }
#ifdef AM_EXT_DRIVES
    /* R0571 (ADR-0092 D3.2; spec 3.2): the composition with the profile the boot stop chose from /aminds/drives.txt */
    if (am_machine_init_with_profile(m, g_ks_profile != NULL ? g_ks_profile : &am_machine_profile_a500_pal) != AM_OK) {
        uart0_puts("[R0449 KS] [FAIL] am_machine_init\n");
        return 4;
    }
#else
    if (am_machine_init(m) != AM_OK) {
        uart0_puts("[R0449 KS] [FAIL] am_machine_init\n");
        return 4;
    }
#endif
    /* The ROM into the 256 KB window at $FC0000, then the reset: the
     * overlay (ADR-0016 D4) maps it at $000000, so the reset vectors are
     * the ROM's own. The overlay is the ROM's to release through CIA-A
     * PA0 - unlike the RAM guests above, this runner never clears it. */
    /* R0522 (ADR-0070 D2): the load and the reset were one `if` expression;
     * split, so the hash image can attach its line between them. Both
     * branches print the line the combined test printed. */
    if (am_memory_load_rom(&m->memory, g_ks_rom, g_ks_rom_size) != AM_OK) {
        uart0_puts("[R0449 KS] [FAIL] ROM load or reset\n");
        (void)am_machine_shutdown(m);
        return 4;
    }
#ifdef AMINDS_BOARD_HASH
    g_ks_line.on_barrier = ks_hash_on_barrier;
    g_ks_line.on_barrier_ctx = NULL;
    if (am_line_attach(m, &g_ks_line) != AM_OK) {
        uart0_puts("[R0522 KS] [FAIL] am_line_attach\n");
        (void)am_machine_shutdown(m);
        return 4;
    }
#endif
    if (am_machine_reset(m) != AM_OK) {
        uart0_puts("[R0449 KS] [FAIL] ROM load or reset\n");
        (void)am_machine_shutdown(m);
        return 4;
    }

    /* THE OPENING LINE: the banner, the ROM's size, a sha256 prefix and the
     * reset PC. NOT the SSP or any header word - identification words stay
     * unprinted until Francesco rules on them (state file §3, m-13). The
     * sha is the one CMake verified the file against at configure time. */
    uart0_puts("\n" KS_BANNER " ROM ");
    put_dec_width((uint64_t)g_ks_rom_size, 0);
    uart0_puts(" bytes, sha256 ");
    for (i = 0; i < 16 && g_ks_rom_sha[i] != '\0'; i++) {
        uart0_putc(g_ks_rom_sha[i]);
    }
    uart0_puts("... (checked at run time), reset PC=$");
    ks_put_hex(m->cpu.pc, 8);
    uart0_puts("\n");

    /* CIA-A PA1 drives the power LED (scope item 4(a)): its level at reset,
     * then every change as it happens. Sampled after EVERY step: on the host
     * model the ROM produces a 15-CCK pulse on this pin that a sparser
     * sampler misses (gate3_notes.md). The level is reported, not read as
     * bright or dim. */
    led = am_cia_port_a_pin(&m->chipset.cia_a, 1u);
    uart0_puts("[R0449 KS] LED: CIA-A PA1 pin=");
    put_dec_width((uint64_t)led, 0);
    uart0_puts(" at reset\n");

    if (disp != NULL) {
        (void)am_machine_attach_display_sink(m, disp);
    }
    if (aud != NULL) {
        (void)am_machine_attach_audio_sink(m, aud);
    }
    /* R0528 (ADR-0072 D1): the presentation log, AFTER both sinks are attached - from here every step's
     * rows and samples reach the sinks at the step's end (the drain), outside the clock */
    if (g_ks_plog != NULL && am_machine_present_start(m, g_ks_plog) != AM_OK) {
        uart0_puts("[R0528 KS] [FAIL] am_machine_present_start\n");
        (void)am_machine_shutdown(m);
        return 4;
    }
    /* R0532 (ADR-0072 A1.D3): the copy range the sink reads, declared before the first step */
    if (g_ks_plog != NULL && g_ks_win_pers != 0u &&
        am_machine_present_window(m, g_ks_win_line0, g_ks_win_lines, g_ks_win_per0, g_ks_win_pers) != AM_OK) {
        uart0_puts("[R0532 KS] [FAIL] am_machine_present_window\n");
        (void)am_machine_shutdown(m);
        return 4;
    }
#ifdef AM_CORES
    {   /* R0542 (ADR-0081 D17.3 (c); ADR-0080 D15.6): the cores schedule starts after the window call and before the first step. A refused
         * start leaves the machine not started, so the shutdown here is legal; after a SUCCESSFUL start the stage never calls
         * am_machine_shutdown (G0 F-J; ADR-0081 A-Q1 (xlvi)). */
        const am_cores_clock_t clk = board_cores_clock();

        if (am_machine_cores_start(m, &clk) != AM_OK) {
            uart0_puts("[R0542 KS] [FAIL] am_machine_cores_start\n");
            (void)am_machine_shutdown(m);
            return 4;
        }
    }
#endif

    /* The governor prime and the audio counters' reset, AFTER the load, the
     * reset and the prints above (R0447's procedure): the counters see the
     * stage's own stepping and nothing before it. */
    if (on_start != NULL) {
        on_start(ctx);
    }

    am_line_watch_init(&watch, m);
    mark_cck = m->timing.cck;
    mark_t = timer_now();
    pmu_ok = pmu_ok && am_pmu_rpi4_snapshot(&pmu_prev[0], &pmu_prev[1]);   /* R0532 A2.D2: the first window's baseline */
#ifdef AM_CORES_C0P
    c0p_calibrate();   /* R0562 (specs/core0_probe.md section 6): before the loop, so that no window holds it */
#endif
    for (;;) {
        uint32_t pc = m->cpu.pc;
        uint64_t cck0 = m->timing.cck;
#ifdef AM_CORES_C0P
        uint64_t c0p_ts = c0p_begin();   /* R0562: the step bracket (specs/core0_probe.md section 4) */
#endif
        am_status_t st = am_machine_step(m);
#ifdef AM_CORES_C0P
        c0p_end(C0P_STEP, c0p_ts);
#endif

        if (st != AM_OK) {
#ifdef AM_CORES
            if (st == AM_ERROR_WORKER_STALLED) {   /* R0542 (ADR-0081 D7.4; ADR-0080 D10.4): the stall record, by value - the printer takes it, not m */
                am_cores_stall_t sr = m->bus.stall;
                board_cores_fatal_line(&sr, BOARD_CORES_SITE_STEP);
            }
#endif
            uart0_puts("\n[R0449 KS] [FAIL] am_machine_step -> status ");
            put_dec_width((uint64_t)(unsigned)st, 0);
            uart0_puts(" at PC=$");
            ks_put_hex(pc, 8);
            uart0_puts(" frame=");
            put_dec_width((uint64_t)m->timing.frame, 0);
            uart0_puts(" cck=");
            put_dec_width(m->timing.cck, 0);
            uart0_puts(" - halting\n");
#ifdef AMINDS_BOARD_HASH
            bh_flush();         /* R0522 (ADR-0070 D2): the RAM buffer first */
#endif
            uart0_tx_flush();   /* R0483: the loop that drained the ring is ending */
            return 2;
        }
#ifdef AM_CORES_FRAME_HASH
        /* R0542 (ADR-0081 D8.2): the [BF] line, right after each am_machine_step return at which fb_on_frame set the flag - before the
         * boundary processing, the exporter's order (its F line is written after the advance, before the next one) */
        if (bh_frame_pending()) {
            bh_frame_emit();
        }
#endif
        /* The longest single step of the window, in colour clocks: no drain
         * can run inside a step, so a step longer than the PWM FIFO's 144 us
         * is where fifo_empty_drains would come from (gate3_notes.md). */
        if (m->timing.cck - cck0 > max_step_cck) {
            max_step_cck = m->timing.cck - cck0;
        }
        steps++;
        /*
         * R0520 (ADR-0068 D5): THE BOUNDARY, after every step that closes a
         * line. The step itself has already run the boundary's machine-side
         * duties (the collision merge, the rows - ADR-0068 D1); the callbacks
         * run the HAL-side models' machine-facing steps there, between steps:
         * on_field when the bus closed a field (R0521, ADR-0069 D6: the watch's
         * FIELD keys on bus.fields_closed, the bus's wrap predicate - a field
         * closes only at the line wrap, so FIELD always closes a line; in case
         * (a), a RESET instruction ending at hpos 226 of a field's last line,
         * no field is closed and ks_field waits for the next one, C-0069-FLD),
         * on_boundary otherwise.
         * Then the rebase: a /KBRST reset inside on_field closes the open
         * record as reset-only and changes the serial, and without it the
         * next step would report a boundary that did not happen. Then the
         * halt a callback may have asked for (ADR-0068 D3, Decision 1(b)).
         */
        {
            unsigned b = am_line_watch_step(&watch, m);

            if (b & AM_LINE_WATCH_LINE) {
#ifdef AM_CORES_C0P
                c0p_line();   /* R0562: the window's line count */
#endif
                /* R0532 (ADR-0072 A2.D2, amending ADR-0057 D2.2): the PMU's wrap poll, at EVERY line boundary of this
                 * stage's loop (outside am_machine_step and src/machine, inside the stage's own step loop - the
                 * amendment). The gap between two polls is one line plus the longest step: 12.8 ms of machine time at
                 * the 45,210-CCK step seen on the board, against INST_RETIRED's 1.33 s wrap (0.95 s at the core's
                 * 3-issue ceiling). A no-op unless am_pmu_rpi4_begin() succeeded: one mrs, an msr only on a wrap. */
                am_pmu_rpi4_poll();
#ifdef AMINDS_SMP_BARRIER
                /* R0536 (ADR-0075 D7): the shadow barrier, beside the poll - outside am_machine_step and src/machine, naming no machine
                 * object: the watch's serial (this stage's own local) and whether this boundary closed a field. Core 0 only. */
                smp_bar_boundary(watch.serial, (b & AM_LINE_WATCH_FIELD) != 0u);
#endif
#ifdef AMINDS_BOARD_HASH
                /* R0522 (ADR-0070 D2, D4): the key at boundary entry, [BK] by both rules */
                g_ks_key_field = watch.fields;
                g_ks_key_line = m->timing.vpos;
                bh_boundary_key(g_ks_key_field, g_ks_key_line);
#endif
                if (b & AM_LINE_WATCH_FIELD) {
#ifdef AM_CORES_SWITCH
                    {   /* R0542 (ADR-0081 D10.2 (a), D7.4; SPEC 5.5.2 item 5): the class of the interval that begins here. A worker stall in the
                         * P -> S drain is the ratified stall (R-Q3-RETURN), not an instrument stop; any other refusal is FATAL cores-class. */
                        am_status_t cs;
                        const int want_p = board_cores_k_class(watch.fields);

                        board_cores_k_switch_begin(m->bus.den_cores != 0u, want_p);   /* R0555 (ADR-0085 D8.1) as amended by R0558 (A2.1): drain-switch's ticks join W, a class CHANGE only */
                        cs = am_machine_cores_set_class(m, want_p);
                        board_cores_k_switch_end();

                        if (cs == AM_ERROR_WORKER_STALLED) {
                            am_cores_stall_t sr = m->bus.stall;
                            board_cores_fatal_line(&sr, BOARD_CORES_SITE_SWITCH);
                            uart0_tx_flush();
                            return 2;
                        }
                        if (cs != AM_OK) {
                            board_cores_k_class_fatal(watch.fields);
                            uart0_tx_flush();
                            return 2;
                        }
                    }
#endif
                    if (on_field != NULL) {
#ifdef AM_CORES_C0P
                        uint64_t c0p_tf = c0p_begin();   /* R0562: the field bracket */
#endif
                        on_field(ctx);
#ifdef AM_CORES_C0P
                        c0p_end(C0P_FIELD, c0p_tf);
#endif
                    }
#ifdef AM_CORES_SWITCH
                    {   /* R0542 (ADR-0081 D10.2 (c), D10.5): the field-end read - machine words copied into a HAL sample, nothing else */
                        board_cores_obs_t o;
                        o.fqw = m->bus.fqw; o.ww = m->bus.ww; o.mw = m->bus.mw;
                        o.wws = m->bus.wait_spun[AM_CORES_W_WRAP];
                        o.fqt = m->bus.fqw_t; o.wwt = m->bus.ww_t; o.mwt = m->bus.mw_t;
                        o.pub = m->cores.P.pub; o.repl = m->denise.replayed_serial;
                        board_cores_k_field_end(&o, watch.fields, watch.serial);   /* the watch's serial: the interval's lines (D10.5) */
                    }
#endif
                } else if (on_boundary != NULL) {
#ifdef AM_CORES_C0P
                    uint64_t c0p_tb = c0p_begin();   /* R0562: the boundary bracket */
#endif
                    on_boundary(ctx);
#ifdef AM_CORES_C0P
                    c0p_end(C0P_BOUND, c0p_tb);
#endif
                }
#ifdef AMINDS_BOARD_HASH
                /* R0522 (ADR-0070 D2): the barriers after the callbacks, before the rebase */
                if (am_machine_line_barriers(m, &g_ks_line) != AM_OK) {
                    uart0_puts("\n[R0522 KS] [FAIL] am_machine_line_barriers\n");
                    guest_request_halt();
                }
                bh_barriers_done();
#endif
                am_line_watch_rebase(&watch, m);
                if (g_ks_halt_requested) {
                    uart0_puts("\n[R0520 KS] [FAIL] halt requested at the boundary, frame=");
                    put_dec_width((uint64_t)m->timing.frame, 0);
                    uart0_puts(" cck=");
                    put_dec_width(m->timing.cck, 0);
                    uart0_puts(" - halting\n");
#ifdef AMINDS_BOARD_HASH
                    bh_flush();     /* R0522 (ADR-0070 D2): the RAM buffer first */
#endif
                    uart0_tx_flush();
                    return 2;
                }
            }
        }
        /*
         * R0475: MACHINE TIME CAN REWIND. on_field is where a /KBRST
         * reset is taken (main.c's ks_field), and am_machine_reset
         * returns timing.cck and timing.frame to zero beneath this loop
         * - while mark_cck and last_frame are baselines INTO machine
         * time. (R0520: last_frame is now the line watch's baseline,
         * rebased after every callback above and here. R0521, ADR-0069 D6:
         * the watch's field baseline is bus.fields_closed, which no reset
         * rewinds; its serial baseline still needs the rebase.)
         *
         * Unfixed, `m->timing.cck - mark_cck` below is an UNSIGNED
         * subtraction that underflows to about 2^64, and that value is
         * the numerator of the `ratio=` the status line prints. The
         * line would not fall silent; it would lie, and a sitting reads
         * ratio first.
         *
         * Written generally rather than as "after a reset": the loop no
         * longer assumes machine time only ever climbs, whatever moved
         * it.
         *
         * R0475 GATE 4: THE LOOP HELD THREE BASELINES INTO MACHINE TIME
         * AND THIS GUARD FIRST REWOUND ONE. `mark_cck`/`mark_t` are
         * here; `next_status` is rewound just below; the THIRD lives in
         * main.c's governor (`g_gov.cck0`/`t0`), is not this file's to
         * touch, and is re-anchored by ks_field calling gov_prime() at
         * the reset. The machine model had already foreseen the rewind -
         * am_drive zeroes `last_write_cck` at reset because "a kept
         * stamp would lie in the future" - so the gap was never in the
         * model, only in the loop that presents it.
         */
        if (m->timing.cck < mark_cck) {
            mark_cck   = m->timing.cck;
            mark_t     = timer_now();
            am_line_watch_rebase(&watch, m);   /* R0520: was last_frame */
            if (pmu_ok) {   /* R0532 A2.D2: the PMU window restarts with the status window. AFTER the three baselines above, whose
                             * sequence tests/check_kbd_reset.sh reads as text: that check failed on the first draft that put this between them */
                pmu_ok = am_pmu_rpi4_snapshot(&pmu_prev[0], &pmu_prev[1]);
            }
            /*
             * R0475 GATE 4, FROM THE BOARD - THE SECOND BASELINE.
             *
             * `next_status` is a threshold in MACHINE time, and the
             * first version of this guard did not rewind it. Francesco's
             * sitting of 2026-09-20 shows what that costs: the reset
             * landed between t=75s and t=80s, machine time returned to
             * zero beneath a threshold still standing at 283,751,600
             * cck, and THE STATUS LINE WENT SILENT FOR THE WHOLE 75
             * SECONDS the machine had been running - then resumed
             * printing `t=80s` for a machine 80 seconds past its RESET.
             * The label did not stop; it quietly changed what it
             * measured from, which is the same defect as the lying
             * ratio and is harder to see.
             *
             * Re-based here, the label restarts from the reset, which is
             * what machine time itself did. The line below says so, once
             * per rewind, so no capture has to infer it.
             */
            next_status = m->timing.cck + KS_STATUS_CCK;
            uart0_puts("[R0449 KS] MACHINE TIME REWOUND (reset): t= and the"
                       " status window restart from here; the governor"
                       " re-anchors on its next field\n");
#ifdef AM_CORES_SWITCH
            board_cores_k_taint();   /* R0542 (ADR-0081 D10.6): a print of the loop voids the interval and the 31 after */
#endif
        }
        if (drain != NULL && (steps % DRAIN_EVERY) == 0u) {
#ifdef AM_CORES_C0P
            uint64_t c0p_td = c0p_begin();   /* R0562: the drain bracket */
#endif
            drain(drain_ctx);
#ifdef AM_CORES_C0P
            c0p_end(C0P_DRAIN, c0p_td);
#endif
        }
        {
            int p = am_cia_port_a_pin(&m->chipset.cia_a, 1u);

            if (p != led) {
                uart0_puts("[R0449 KS] LED: CIA-A PA1 pin ");
                put_dec_width((uint64_t)led, 0);
                uart0_puts("->");
                put_dec_width((uint64_t)p, 0);
                uart0_puts(" at frame ");
                put_dec_width((uint64_t)m->timing.frame, 0);
                uart0_puts(" cck ");
                put_dec_width(m->timing.cck, 0);
                uart0_puts("\n");
#ifdef AM_CORES_SWITCH
                board_cores_k_taint();   /* R0542 (ADR-0081 D10.6) */
#endif
                led = p;
            }
        }
        if (m->timing.cck >= next_status) {
#ifdef AM_CORES
            /* R0542 (ADR-0080 D3.5 (2), D15.6; ADR-0081 D17.3 (c)): the drain behind the colour[0] read below - a second call site of D9's
             * quiesce. It updates only the bus's hash-excluded instrument words (N9). A stall is the ratified FATAL, site=status. */
            if (am_bus_cores_quiesce(&m->bus) != AM_OK) {
                am_cores_stall_t sr = m->bus.stall;
                board_cores_fatal_line(&sr, BOARD_CORES_SITE_STATUS);
#ifdef AMINDS_BOARD_HASH
                bh_flush();     /* ADR-0081 A-Q1 (xliv), CE (i): the hash images' halt paths drain the RAM buffer first */
#endif
                uart0_tx_flush();
                return 2;
            }
#endif
            uint64_t now = timer_now();
            uint64_t pcy, pev[AM_PMU_RPI4_COUNTERS];   /* R0532 A2.D2: read at the same instant as `now`; written whole by a successful snapshot, used only then */
            int pmu_valid = pmu_ok && am_pmu_rpi4_snapshot(&pcy, pev);
            uint64_t d_cck = m->timing.cck - mark_cck;
            uint64_t d_t = now - mark_t;
            /* Amiga time over wall time for THIS 5 s window, x100, rounded
             * to nearest: 100 = exactly real time. Per window, not since the
             * start, so a slow stretch cannot hide in an average. */
            uint64_t den = (uint64_t)AM_TIMING_CCK_HZ_PAL * d_t;
            uint64_t ratio = (den != 0u)
                ? ((d_cck * hz * 100u) + den / 2u) / den : 0u;

            uart0_puts("[R0449 KS] t=");
            put_dec_width(next_status / (uint64_t)AM_TIMING_CCK_HZ_PAL, 0);
            uart0_puts("s frame=");
            put_dec_width((uint64_t)m->timing.frame, 0);
            uart0_puts(" pc=$");
            ks_put_hex(m->cpu.pc, 8);
            uart0_puts(" dmacon=$");
            ks_put_hex(m->chipset.dmacon, 4);
            uart0_puts(" bplcon0=$");
            ks_put_hex(m->chipset.bplcon0, 4);
            uart0_puts(" color00=$");
            ks_put_hex(m->denise.colour[0], 4);   /* R0518: the colour table lives in am_denise_t (ADR-0066 D1) */
            uart0_puts(" ratio=");
            put_dec_width(ratio, 0);
            uart0_puts(" max_step_cck=");
            put_dec_width(max_step_cck, 0);
            /*
             * R0469 (specs/disk_fifo_disclosure_counters.md §2 and §3): the
             * disk FIFO's two disclosures, C-F1 and C-F2. They are maintained
             * in am_chipset.c and were printed by NOWHERE until this release,
             * so their registered trigger - either above 0 - could not be
             * satisfied or refuted by any capture.
             *
             * THE CEILING IS RENDERED, NOT JUST THE NUMBER. Both counters
             * saturate at exactly 65535 (am_chipset.c:3251, :5867 increment
             * only while below 0xFFFF), so a bare 65535 cannot be told from an
             * exact count. "65535+" reads as "65535 or more", which is what it
             * means. The house already renders a distinguished value specially
             * rather than bare - main.c prints min_fresh_segments=none for its
             * sentinel - and the suffix is that same discipline for a value
             * which is real and merely pinned, where a word would lose it.
             *
             * They sit with the other chipset fields above and BEFORE the
             * on_status callback's HAL-side ones, and inside the same physical
             * line: ADR-0059 D3, the status line is not split.
             */
            uart0_puts(" dsk_overflows=");
            put_dec_width((uint64_t)m->chipset.dsk_overflows, 0);
            if (m->chipset.dsk_overflows == 0xFFFFu) {
                uart0_puts("+");
            }
            uart0_puts(" dsk_underruns=");
            put_dec_width((uint64_t)m->chipset.dsk_underruns, 0);
            if (m->chipset.dsk_underruns == 0xFFFFu) {
                uart0_puts("+");
            }
            /*
             * R0484: THE DRIVE AND THE CONTROLLER, so a capture can say what a
             * guest waiting on the disk is waiting FOR. Francesco's sitting of
             * 2026-09-22 ended with Workbench's busy pointer up for good after
             * a write-then-read, and nothing on this line could say whether
             * the motor was on, which track the head sat on, or whether the
             * controller was armed. `dsk` prints motor, cylinder, side, the
             * track buffer's dirty flag, the controller's armed flag and
             * DSKLEN as last written; `chng` is the DSKCHANGE latch.
             */
            uart0_puts(" dsk=m");
            put_dec_width((uint64_t)m->drive.motor, 0);
            uart0_puts("c");
            put_dec_width((uint64_t)m->drive.cyl, 0);
            uart0_puts("s");
            put_dec_width((uint64_t)m->drive.side, 0);
            uart0_puts("d");
            put_dec_width((uint64_t)m->drive.trk_dirty, 0);
            uart0_puts("a");
            put_dec_width((uint64_t)m->chipset.dsk_active, 0);
            uart0_puts("l$");
            ks_put_hex(m->chipset.dsk_len, 4);
            uart0_puts(" chng=");
            put_dec_width((uint64_t)m->drive.chng, 0);
            uart0_puts(" gen=");
            put_dec_width((uint64_t)((m->drive.medium != NULL)
                                     ? m->drive.medium->generation : 0u), 0);
#ifdef AM_EXT_DRIVES
            {
                /* R0572 (ADR-0091 A1 / ADR-0086 A3; spec 9.4; R0570's C2-4 obligation): the machine's two diagnostic counters, read through the machine's own entry
                 * (a driver never reads the struct): twosel - boundaries at which a serving unit was called with deliver 0; pbon_sel3 - CIA-B CRA writes with
                 * PBON set while DF3 is attached (ADR-0091 D5, D4.6). Information for the sitting's boot 3. */
                uint32_t ts = 0u, pb = 0u;

                (void)am_machine_xd_counters(m, &ts, &pb);
                uart0_puts(" xd: twosel=");
                put_dec_width((uint64_t)ts, 0);
                uart0_puts(" pbon_sel3");   /* the name and the "=" in two strings: tests/check_drive_event_closure.sh reads `pbon_sel3 =` in a src/ line as a write of the counter */
                uart0_puts("=");
                put_dec_width((uint64_t)pb, 0);
            }
#endif
            if (pmu_valid) {
                /* R0532 A2.D2: this window's PMU deltas (wrap-corrected 64-bit totals differenced against the previous
                 * status line's snapshot, which tiles with `mark_t`), then each counter's cumulative wrap count */
                uint64_t d_inst = pev[0] - pmu_prev[1];
                uint64_t d_cyc = pcy - pmu_prev[0];

                uart0_puts(" pmu: inst=");
                put_dec_width(d_inst, 0);
                uart0_puts(" cyc=");
                put_dec_width(d_cyc, 0);
                uart0_puts(" brmis=");
                put_dec_width(pev[3] - pmu_prev[4], 0);
                uart0_puts(" brpred=");
                put_dec_width(pev[4] - pmu_prev[5], 0);
                uart0_puts(" l1d=");
                put_dec_width(pev[5] - pmu_prev[6], 0);
                uart0_puts(" ipc_x100=");
                put_dec_width(am_pmu_ipc_x100(d_inst, d_cyc), 0);
                uart0_puts(" w=");
                for (i = 0; i < (int)AM_PMU_RPI4_COUNTERS; i++) {
                    if (i != 0) {
                        uart0_puts("/");
                    }
                    put_dec_width((uint64_t)am_pmu_rpi4_wraps((unsigned)i), 0);
                }
                pmu_prev[0] = pcy;
                for (i = 0; i < (int)AM_PMU_RPI4_COUNTERS; i++) {
                    pmu_prev[i + 1] = pev[i];
                }
            } else {
                uart0_puts(" pmu=void");
            }
            if (on_status != NULL) {
                /* The same seconds value the line itself printed above -
                 * computed once, passed, never re-derived (R0454, A2.2(1)). */
                on_status(ctx, next_status / (uint64_t)AM_TIMING_CCK_HZ_PAL);
            }
#if defined(AM_CORES_FRAME_HASH) || defined(AM_CORES_SWITCH)
            {   /* R0542 (ADR-0081 D7.1-D7.2, D17.3 (d); CE (ii): H, W and K, never image C): the cores: block, the line's last field - the
                 * machine words copied into a HAL struct by plain lvalue reads (class (I)), printed by the HAL */
                board_cores_obs_t o;
                o.fqw = m->bus.fqw; o.ww = m->bus.ww; o.mw = m->bus.mw;
                o.wws = m->bus.wait_spun[AM_CORES_W_WRAP];
                o.fqt = m->bus.fqw_t; o.wwt = m->bus.ww_t; o.mwt = m->bus.mw_t;
                o.pub = m->cores.P.pub; o.repl = m->denise.replayed_serial;
                board_cores_status_print(&o);
                uart0_puts("\n");
#ifdef AM_CORES_SWITCH
                board_cores_k_status(&o, next_status / (uint64_t)AM_TIMING_CCK_HZ_PAL);   /* SPEC 5.5.2 item 4 (R0542 Part B): after the newline, the three [CK] lines of the window labelled t - the same value the line printed (R0454) - and [CH] at t = 200 */
#endif
            }
#else
            uart0_puts("\n");
#endif
#ifdef AM_CORES_USB
            /* R0568 (spec revision 5, 3.3 (e); ADR-0090 D14.3 as corrected by his G3-F1 "a: subito dopo la riga di stato
             * (Recommended)"): just after the status line's newline, the USB host's whole lines - the lost line, core 0's disable
             * ("> D disable" flushed before the Command write) and the bounded log drain - so the line itself is never split */
            usb0_after_status();
#endif
#ifdef AM_CORES_C0P
            c0p_window_print(next_status / (uint64_t)AM_TIMING_CCK_HZ_PAL);   /* R0562 (specs/core0_probe.md section 5): the W and S lines, labelled with the t the line above printed (R0454) */
#endif
            next_status += KS_STATUS_CCK;
            max_step_cck = 0;
            /* The next window starts where this one was measured, so the
             * windows tile wall time: the line's own print time (the machine
             * stands still while the UART sends it) is charged to the next
             * window, whose governor catches it up. */
            mark_cck = m->timing.cck;
            mark_t = now;
        }
    }
}
#endif /* AMINDS_KICKSTART */
