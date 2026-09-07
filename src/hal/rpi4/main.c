/*
 * main.c
 *
 * R0374 target-configuration entry point. Boots into the final
 * execution environment, links the Aminds machine model into
 * kernel8.img, initialises and resets a machine, and prints a result
 * that DISTINGUISHES SUCCESS FROM SILENCE.
 *
 * The boot trace below replaces the staged-release structure Francesco
 * struck out of the campaign brief. This release changes the execution
 * environment and links 55,096 new lines at once; if it produced
 * silence there would be a dozen candidate causes and no way to
 * separate them. So each stage announces itself, and WHERE THE OUTPUT
 * STOPS IS THE DIAGNOSIS.
 */
#include "uart0.h"
#include "mmu.h"
#include "guest.h"
#include "am_fb_rpi4.h"    /* R0436 (ADR-0044) - the VideoCore framebuffer sink */
#include "am_audio_rpi4.h" /* R0438 (ADR-0046) - the PWM audio device + ring    */
#ifdef AM_ENGINE_PROFILE
#include "am_pmu_rpi4.h"               /* research: the A72 PMU cycle source  */
#include "aminds/am_engine_profile.h"  /* research: per-engine accumulators   */
#endif

#include "aminds/am_machine.h"
#include "aminds/am_memory.h"
#include "aminds/am_cpu.h"
#include "aminds/am_bus.h"
#include "aminds/am_input_bridge.h"
#include "aminds/am_kbd_model.h"

#include <stdint.h>
#include <stddef.h>

void kernel_main(uint64_t entry_exception_level);

/*
 * ADR-0016 C10: on the target, machine instances live in static storage
 * or .bss, never on the 16 KiB stack link.ld reserves. am_machine_t is
 * 1,311,496 bytes. This declaration is where that written rule stops
 * being written and starts being linked.
 *
 * R0398 - THE FIGURE IS NOW ASSERTED, NOT WRITTEN DOWN. It was
 * 1,310,912 until R0394 added one pointer, and both this comment and
 * mmu.h's went on stating the old number: a safety-relevant figure
 * that nothing checked. The assertion below fails the build the next
 * time am_machine_t changes, which is the only way a number in a
 * comment stays true. Raised by ADR-0020's independent Gate 2 review,
 * finding F-3.
 *
 * ERRATUM 2026-09-02 - AN ASSERTION NOBODY EVALUATED IS A COMMENT.
 * The figure went from 1,310,928 to 1,311,416 across R0406-R0418, as
 * eleven chipset releases each grew am_chipset_t, and this assertion
 * did not fail once: it lives in the CROSS build, which host `verify`
 * never runs and which nothing ran between R0398 and Francesco's
 * R0422 hardware attempt. R0398's own remedy therefore had exactly the
 * defect it was written to cure, one level up. The repair is not a
 * bigger number - it is that tools/check_rpi4_driver_syntax.sh now
 * syntax-checks THIS FILE with the host compiler in freestanding mode,
 * inside `verify`, so the next struct growth fails a build somebody
 * actually runs. The figure below is measured, not carried forward:
 * aarch64-none-elf-gcc 15.2.1 and the host compiler agree on it.
 *
 * R0426: 1,311,416 -> 1,311,496, the blitter's own scalars
 * (ADR-0036 Decision 1: eighty bytes of am_chipset_t, no allocation
 * and no pointer). ADR-0036 D11's bounds do not list this file, and
 * they could not: the assertion below is what FORCES a struct growth
 * to be noticed, so a release that grows the struct must move the
 * figure or fail the freestanding check inside `verify` - the
 * erratum's own remedy working as intended. The deviation is recorded
 * in releases/R0426_Blitter/docs/gate3_implementation_notes.md.
 *
 * R0427: 1,311,496 -> 1,317,112, Denise's playfield state (ADR-0037
 * Decision 1: 5,616 bytes of am_chipset_t - two 912-entry line buffers
 * of 12-bit colour and six-bit planar code, the thirty-two colour
 * registers, the six serializers and their 64-bit histories, and the
 * boundary scalars; still no allocation and no pointer). ADR-0037 D8
 * DOES list this file and mmu.h, exactly because R0426 had to record
 * the omission as a deviation: the bounds now name the two places the
 * figure is written.
 *
 * R0428: 1,317,112 -> 1,318,984, Denise's SPRITE state (ADR-0038
 * Decision 1: 1,872 bytes of am_chipset_t - a third 912-entry line
 * buffer carrying one sprite-presence byte per hires period, 1,824
 * bytes, plus 48 for the eight channels' two 16-bit converters, bit
 * counter and held two-bit output; still no allocation and no pointer).
 * The ADR PREDICTED 1,318,984 and said the figure written here is the
 * COMPILER'S rather than the prediction - both terms are multiples of 8
 * and the struct's alignment is 8 by den_hist, so the two agree, and
 * the rule is what matters rather than the agreement. ADR-0038 D8 lists
 * this file and mmu.h, as ADR-0037 D8 did.
 *
 * R0429 (ADR-0039 D1) adds Denise's TWO COLLISION SCALARS - clxcon and
 * clxdat, four bytes of payload - and the figure below is again the
 * COMPILER'S: 1,318,992, which is eight more and not four, because the
 * two u16 sit between den_hist and bplcon1 and the struct's alignment
 * is 8. The prediction was "4 bytes of payload" and it is exactly that;
 * the SIZE is the compiler's arithmetic and is written here as read off
 * a failing build, per D1's own rule. ADR-0039 D5 lists this file and
 * mmu.h, as its two predecessors did.
 *
 * R0431 (ADR-0040 D1) is the first of these entries that does NOT grow
 * am_chipset_t: it adds THREE uint8_t TO am_timing_t - the LACE
 * request, the field flop (LOF) and the NTSC line flop - and the figure
 * below is the COMPILER'S again: 1,319,000, which is EIGHT more and not
 * three. am_timing_t goes 24 -> 32 because its alignment is 8 (uint64_t
 * cck) and the three bytes appended after `frame` do not fit the four
 * bytes of tail padding a 24-byte layout leaves. The prediction was
 * "three bytes plus padding"; the SIZE is read off a failing build, per
 * the rule R0428 wrote. ADR-0040 D6 lists this file. It does NOT list
 * mmu.h, which carries the same figure in prose - the assertion message
 * right below says to update both, so both are updated and the
 * discrepancy with D6's bounds is recorded as a deviation in
 * releases/R0431_Interlace_Timing/docs/gate3_implementation_notes.md.
 *
 * R0436 (ADR-0044 D2/D6) grows the struct for the FIRST time via a
 * POINTER on am_bus_t rather than payload on am_chipset_t or am_timing_t:
 * the optional HAL display-sink hook (const struct am_display_sink *).
 * 1,319,000 -> 1,319,008, eight more, one pointer, no allocation.
 *
 * R0438 (ADR-0046 D2/D6) grows it AGAIN by exactly one pointer, for the
 * same reason and in the same place: the optional HAL audio-sink hook
 * (const struct am_audio_sink *) on am_bus_t. 1,319,008 -> 1,319,016,
 * eight more, one pointer, no allocation. Both figures are read off the
 * failing freestanding check inside `verify`, per the rule R0428 wrote -
 * the erratum's own remedy working as intended. ADR-0046 D6 lists this
 * file and mmu.h among its bounds.
 *
 * The bound that actually matters is the second one: whatever the
 * struct's size, it must not fit the reserved stack, or ADR-0016 C10's
 * rule would be advice rather than arithmetic.
 */
_Static_assert(sizeof(am_machine_t) == 1319016u,
               "am_machine_t changed size: update the figure in this comment "
               "and in mmu.h, both of which state it (R0398/F-3)");
_Static_assert(sizeof(am_machine_t) > 16u * 1024u,
               "am_machine_t must not fit link.ld's 16 KiB stack - ADR-0016 C10 "
               "is arithmetic, not advice");

static am_machine_t g_machine;

/* Room for am_cpu_dump_state's three lines. */
static char g_dump[512];

/* ------------------------------------------------------------------ */

static void put_hex32(uint32_t v)
{
    static const char digits[] = "0123456789ABCDEF";
    int i;

    for (i = 7; i >= 0; i--) {
        uart0_putc(digits[(v >> (i * 4)) & 0xFu]);
    }
}

static void put_hex64(uint64_t v)
{
    put_hex32((uint32_t)(v >> 32));
    put_hex32((uint32_t)(v & 0xFFFFFFFFu));
}

static void put_dec(uint64_t v)
{
    char tmp[20];
    int n = 0;

    if (v == 0u) {
        uart0_putc('0');
        return;
    }
    while (v != 0u && n < 20) {
        tmp[n] = (char)('0' + (int)(v % 10u));
        n++;
        v /= 10u;
    }
    while (n > 0) {
        n--;
        uart0_putc(tmp[n]);
    }
}

#ifndef AM_ENGINE_PROFILE   /* the R-PO stage's own sinks; the stage is skipped in the research image */
/* R-PO: the drain callback guest_measure_busy calls periodically so the PWM
 * device consumes its ring during the timed run (opportunistic; the cost of
 * the tap+drain is what is being measured). */
static void audio_drain_cb(void *ctx)
{
    am_audio_rpi4_drain((am_audio_rpi4_t *)ctx);
}

/*
 * R0440 (ADR-0048 D6, and the ADR's own Consequences): the R-PO stage's two
 * RESEARCH VARIANTS - `nullfill` (a sink that copies nothing, to split the
 * per-line hook from the pixel copy) and `efficient_on_line` (a non-volatile,
 * batchable fill) - are REMOVED with this release. They answered their
 * question: the efficient fill cost the same as the naive one, so the ~6 %
 * is bandwidth and not instructions (research/Platform_Output_Cost/
 * findings.md, which keeps their record). Neither will ship, and the stage
 * below is now the TARGET CONFIGURATION and its thermal controls only.
 */

#endif /* !AM_ENGINE_PROFILE */

/* R-PO: print the SoC's core temperature and throttle flags, to answer
 * thermal-vs-not directly. throttled bit1 = ARM freq capped NOW, bit2 =
 * currently throttled, bit3 = soft temp limit; bits 17/18/19 = occurred
 * since boot. If temp climbs toward ~85C and a live bit sets as wall_ms
 * jumps, it is thermal; if temp stays low, it is not. */
static void print_health(const char *when)
{
    uint32_t temp_mC = 0u;
    uint32_t thr = 0u;

    if (am_fb_rpi4_query_health(&temp_mC, &thr)) {
        uart0_puts("        [health ");
        uart0_puts(when);
        uart0_puts("] temp_mC=");
        put_dec((uint64_t)temp_mC);
        uart0_puts(" throttled=0x");
        put_hex32(thr);
        uart0_puts("\n");
    } else {
        uart0_puts("        [health ");
        uart0_puts(when);
        uart0_puts("] query failed\n");
    }
}

/*
 * The status codes this release can produce, named rather than printed
 * as bare integers. A number Francesco has to look up is a defect in
 * the release, not in him.
 */
static const char *status_name(am_status_t s)
{
    switch (s) {
    case AM_OK:                           return "AM_OK";
    case AM_ERROR_INVALID_ARGUMENT:       return "AM_ERROR_INVALID_ARGUMENT";
    case AM_ERROR_NOT_INITIALIZED:        return "AM_ERROR_NOT_INITIALIZED";
    case AM_ERROR_ALREADY_INITIALIZED:    return "AM_ERROR_ALREADY_INITIALIZED";
    case AM_ERROR_OPCODE_NOT_IMPLEMENTED: return "AM_ERROR_OPCODE_NOT_IMPLEMENTED";
    default:                              return "(unknown status)";
    }
}

static void marker(const char *text)
{
    uart0_puts("[BOOT] ");
    uart0_puts(text);
    uart0_puts("\n");
}

/* ------------------------------------------------------------------ */

/*
 * The synthetic reset ROM image (campaign brief Sec 3.4).
 *
 * WHY THIS EXISTS. With no ROM loaded, the reset vectors read as zero
 * through the overlay, so SSP and PC print as 00000000 - and every other
 * register is zero from am_machine_init anyway. A machine that did
 * NOTHING AT ALL would print almost the same thing, leaving cck as the
 * only discriminating field. That is far too thin for a hands-on
 * validation.
 *
 * With these bytes at offsets 0 and 4, the printed SSP and PC are values
 * that can ONLY have arrived by running the reset through the timed bus,
 * through the overlay, and through the ROM window.
 */
#define SYNTHETIC_SSP 0x00071234u
#define SYNTHETIC_PC  0x00FC5678u

static const unsigned char k_synthetic_rom[8] = {
    (unsigned char)(SYNTHETIC_SSP >> 24), (unsigned char)(SYNTHETIC_SSP >> 16),
    (unsigned char)(SYNTHETIC_SSP >> 8),  (unsigned char)(SYNTHETIC_SSP),
    (unsigned char)(SYNTHETIC_PC >> 24),  (unsigned char)(SYNTHETIC_PC >> 16),
    (unsigned char)(SYNTHETIC_PC >> 8),   (unsigned char)(SYNTHETIC_PC)
};

/*
 * R0436 (ADR-0044) framebuffer bring-up state. Static for the same
 * ADR-0016 C10 no-heap-on-target reason as the machine and keyboard
 * state above. The sink is a plain value the machine borrows.
 */
static am_fb_rpi4_t     g_fb;
static am_display_sink_t g_fb_sink;

/*
 * R0438 (ADR-0046) audio-device bring-up state. Static for the same
 * ADR-0016 C10 no-heap-on-target reason; am_audio_rpi4_t carries the SPSC
 * ring inline, so it is a few KiB of .bss, not the stack.
 */
static am_audio_rpi4_t  g_audio;
static am_audio_sink_t  g_audio_sink;

#ifndef AM_ENGINE_PROFILE   /* the R-PO stage's helpers; the stage is skipped
                             * in the research image */
/* R0440: reset the DMA path's per-RUN state, so each configuration in the
 * R-PO stage reports its own counters and not the accumulation of all of
 * them (ADR-0048 D4 item 4 - "reset per run"). */
static void dma_run_reset(void)
{
    am_dma_rpi4_reset_counters(&g_fb.dma);
    g_fb.lines_dma = 0u;
}

/* R0440: the DMA counters after one configuration. `lines` is the
 * completeness detector - one armed line per published line - and `path`
 * says whether the figure just printed belongs to the DMA sink at all. */
static void print_dma_counters(const char *label)
{
    uart0_puts("        [dma ");
    uart0_puts(label);
    uart0_puts("] path=");
    uart0_puts(g_fb.dma_path ? "dma" : "fallback");
    uart0_puts(" lines=");
    put_dec((uint64_t)g_fb.lines_dma);
    uart0_puts(" stalls=");
    put_dec((uint64_t)g_fb.dma.stalls);
    uart0_puts(" timeouts=");
    put_dec((uint64_t)g_fb.dma.timeouts);
    uart0_puts(" errors=");
    put_dec((uint64_t)g_fb.dma.errors);
    uart0_puts("\n");
}
#endif /* !AM_ENGINE_PROFILE */

/* ------------------------------------------------------------------ */

/* ------------------------------------------------------------------ */
/*
 * R0422 bring-up stage. Its state is static for the same ADR-0016 C10
 * reason g_machine is: nothing large lives on link.ld's 16 KiB stack.
 */
static am_input_bridge_t g_kbd_bridge;
static am_kbd_model_t    g_kbd_model;
static uint32_t          g_events;

static void put_hex8(uint8_t v)
{
    static const char digits[] = "0123456789ABCDEF";
    uart0_putc(digits[(v >> 4) & 0xFu]);
    uart0_putc(digits[v & 0xFu]);
}

/* Every decoded event, printed as it arrives, and posted into a real
 * keyboard model so the whole documented path runs and not just the
 * decoder. The model is deliberately UNBOUND (no CIA): it accepts and
 * queues events without a receiver, which is what lets this stage exist
 * outside a running machine. */
static void smoke_on_event(void *ctx, am_kbd_event_t ev)
{
    (void)ctx;
    g_events++;
    switch (ev.kind) {
    case AM_KBD_EV_MAKE:
        uart0_puts("  MAKE   raw=0x"); put_hex8(ev.code); break;
    case AM_KBD_EV_BREAK:
        uart0_puts("  BREAK  raw=0x"); put_hex8(ev.code); break;
    case AM_KBD_EV_STATUS:
        uart0_puts(ev.code != 0u ? "  STATUS attached" : "  STATUS detached");
        break;
    case AM_KBD_EV_RESET:
        uart0_puts("  RESET  (Ctrl-Amiga-Amiga)"); break;
    default:
        uart0_puts("  ??? unknown event kind"); break;
    }
    uart0_puts("\n");
    (void)am_kbd_post_event(&g_kbd_model, ev);
}

static void smoke_on_reset(void *ctx)
{
    (void)ctx;
    g_events++;
    uart0_puts("  RESET  delivered to the keyboard model\n");
    am_kbd_post_reset(&g_kbd_model);
}

/*
 * The counters are RUNNING TOTALS SINCE BOOT, and the label has to say
 * so. Francesco read a line of this stage on 2026-09-03 as if it were a
 * per-interval report and concluded that fast typing was producing
 * framing errors; the figures had in fact been standing still, at
 * values accumulated before the capture began while the line was still
 * floating. A counter whose label does not say "total" will be read as
 * a rate by whoever is holding the keyboard.
 */
static void print_counters(void)
{
    uart0_puts("  [totals since boot] events=");
    put_dec(g_events);
    uart0_puts("  bad_sync=");
    put_dec(g_kbd_bridge.bad_sync);
    uart0_puts("  bad_frame=");
    put_dec(g_kbd_bridge.bad_frame);
    uart0_puts("  bad_version=");
    put_dec(g_kbd_bridge.bad_version);
    uart0_puts("  seq_gaps=");
    put_dec(g_kbd_bridge.seq_gaps);
    uart0_puts("  present=");
    uart0_puts(g_kbd_bridge.present ? "true" : "false");
    uart0_puts("\n");
}

/*
 * The drain loop. Non-blocking on the UART exactly as kbd_input_poll is,
 * because a blocking read would make "nothing arrived" indistinguishable
 * from "the board hung" - which is the single most expensive confusion
 * available during a bring-up.
 */
static void kbd_ingest_loop(void)
{
    uint32_t idle = 0u;

    for (;;) {
        int c = uart0_getc_nb();

        if (c >= 0) {
            am_input_bridge_byte(&g_kbd_bridge, (uint8_t)c);
            continue;
        }
        idle++;
        if (idle >= 5000000u) {
            idle = 0u;
            print_counters();
        }
    }
}

#ifdef AM_ENGINE_PROFILE
/* R-PMU: print a milli-unit fixed-point value as "int.fff". */
static void put_milli(uint64_t m)
{
    uint64_t frac = m % 1000u;

    put_dec(m / 1000u);
    uart0_putc('.');
    uart0_putc((char)('0' + (frac / 100u)));
    uart0_putc((char)('0' + ((frac / 10u) % 10u)));
    uart0_putc((char)('0' + (frac % 10u)));
}
#endif

void kernel_main(uint64_t entry_exception_level)
{
    am_status_t status_init;
    am_status_t status_rom;
    am_status_t status_reset;
    am_status_t status_dump;
    uint64_t current_el;

    /* Stage 1-2. boot.S has already settled the exception level and
     * cleared .bss; C could not have run before either. This is the
     * first output of the release, and if it does not appear the fault
     * is firmware, SD card or UART clock - exactly as in R0123. */
    uart0_init();
    uart0_puts("\n");
    uart0_puts("=== Aminds R0374 - Target Configuration ===\n");

    uart0_puts("[BOOT] 1-2 entry reached, .bss cleared; firmware entry EL=");
    put_dec(entry_exception_level);
    __asm__ volatile("mrs %0, CurrentEL" : "=r"(current_el));
    uart0_puts(", running at EL");
    put_dec((current_el >> 2) & 3u);
    uart0_puts("\n");

    marker("3 building translation tables, enabling MMU + D-cache + I-cache");

    mmu_enable();

    /*
     * Stage 4. THE CRITICAL MARKER. This is the first output produced
     * through the new memory attributes; its appearance proves the
     * PL011 window is still mapped Device-nGnRnE and that execution
     * survived the translation regime change. Marker 3 printing and
     * marker 4 not is a page-table or attribute fault, and nothing else.
     */
    marker("4 MMU and caches ENABLED - this line came through the new mapping");

    marker("5 C environment live, machine model linked");

    status_init = am_machine_init(&g_machine);
    uart0_puts("[BOOT] 6 am_machine_init -> ");
    uart0_puts(status_name(status_init));
    uart0_puts("\n");
    if (status_init != AM_OK) {
        if (status_init == AM_ERROR_ALREADY_INITIALIZED) {
            uart0_puts("       *** This status means the .bss clear did not work. ***\n");
            uart0_puts("       am_machine_init cannot tell 'genuinely already\n");
            uart0_puts("       initialized' from 'storage never zeroed', so a\n");
            uart0_puts("       defective bss_clear_loop presents HERE, not as a\n");
            uart0_puts("       crash and not as garbage. Check __bss_start,\n");
            uart0_puts("       __bss_end and their alignment in link.ld.\n");
        }
        uart0_puts("*** R0374 FAILED at init ***\n");
        return;
    }

    status_rom = am_memory_load_rom(&g_machine.memory, k_synthetic_rom,
                                    (uint32_t)sizeof k_synthetic_rom);
    uart0_puts("[BOOT] 7 am_memory_load_rom -> ");
    uart0_puts(status_name(status_rom));
    uart0_puts("\n");
    if (status_rom != AM_OK) {
        uart0_puts("*** R0374 FAILED at ROM load ***\n");
        return;
    }

    status_reset = am_machine_reset(&g_machine);
    uart0_puts("[BOOT] 8 am_machine_reset -> ");
    uart0_puts(status_name(status_reset));
    uart0_puts("\n");
    if (status_reset != AM_OK) {
        uart0_puts("*** R0374 FAILED at reset ***\n");
        return;
    }

    /* ---- The result ---- */

    uart0_puts("\n--- CPU state after reset ---\n");
    status_dump = am_cpu_dump_state(&g_machine.cpu, g_dump, sizeof g_dump);
    if (status_dump == AM_OK) {
        uart0_puts(g_dump);
    } else {
        uart0_puts("am_cpu_dump_state -> ");
        uart0_puts(status_name(status_dump));
        uart0_puts("\n");
    }

    uart0_puts("\n--- Timing after reset ---\n");
    uart0_puts("cck=");
    put_dec(g_machine.timing.cck);
    uart0_puts("  hpos=");
    put_dec((uint64_t)g_machine.timing.hpos);
    uart0_puts("  vpos=");
    put_dec((uint64_t)g_machine.timing.vpos);
    uart0_puts("  frame=");
    put_dec((uint64_t)g_machine.timing.frame);
    uart0_puts("\n");

    uart0_puts("\n--- Expected ---\n");
    uart0_puts("SSP=");
    put_hex32(SYNTHETIC_SSP);
    uart0_puts("  PC=");
    put_hex32(SYNTHETIC_PC);
    uart0_puts("  cck=20  hpos=20  vpos=0  frame=0\n");

    if (g_machine.cpu.ssp == SYNTHETIC_SSP
            && g_machine.cpu.pc == SYNTHETIC_PC
            && g_machine.timing.cck == 20u) {
        uart0_puts("\n*** R0374 PASS: the reset ran through the bus, the overlay\n");
        uart0_puts("    and the ROM window, on the target, with MMU and caches on.\n");
    } else {
        uart0_puts("\n*** R0374 MISMATCH - see the diagnosis table in the\n");
        uart0_puts("    validation report; do not interpret this yourself. ***\n");
    }

    /* ---------------------------------------------------------------
     * R0375. Everything above is R0374's environment validation and is
     * unchanged - its frozen report describes exactly that prefix. What
     * follows runs R0362's frozen guest binary on this hardware.
     *
     * The machine is shut down and handed to guest_run, which
     * reinitialises it: am_machine_shutdown is symmetric with
     * am_machine_init, and one 1.31 MB instance reused is better than
     * two linked side by side.
     * --------------------------------------------------------------- */
    (void)am_machine_shutdown(&g_machine);

    uart0_puts("\n=== Aminds R0375 - R0362's timed guest, on this board ===\n");
    uart0_puts("Same binary, same machine, different platform: any divergence\n");
    uart0_puts("below is a porting defect, because nothing else changed.\n\n");

    if (guest_run(&g_machine) == 0) {
        uart0_puts("\n*** R0375 PASS ***\n");
    } else {
        uart0_puts("\n*** R0375 FAILED - send the capture, do not interpret it ***\n");
    }

    /* ---------------------------------------------------------------
     * R0436 (ADR-0044) BRING-UP STAGE - the VideoCore framebuffer, on the
     * board. THIS IS FRANCESCO'S BARE-METAL TARGET VALIDATION (D4, §34.5):
     * the mailbox tag sequence, the returned base/pitch/geometry and the
     * cache/bus-address coherency are confirmed HERE, on silicon. The host
     * mock (tests/machine/test_display_sink.c) already proved the model
     * side with no hardware; what this stage adds is the one thing that
     * cannot be host-tested - that the firmware yields a linear
     * framebuffer and Denise's picture reaches it.
     *
     * It wires the display sink through the machine layer (E3,
     * am_machine_attach_display_sink) - the same boundary the host mock
     * uses - so a green host run and this stage exercise one code path.
     * Free-running and ungoverned (D3): the machine is driven for a few
     * fields and each completed line is drawn straight into the single
     * framebuffer, tearing on scan-out by design. No pacing decision is
     * made here; measuring the refresh/tearing/latency this produces is
     * the pacing release's, and this stage is its instrument (F-PO3).
     * --------------------------------------------------------------- */
    uart0_puts("\n=== Aminds R0436 - Denise to the VideoCore framebuffer ===\n");
    (void)am_machine_shutdown(&g_machine);

    {
        int fb_status = am_fb_rpi4_init(&g_fb);

        uart0_puts("[R0436] mailbox framebuffer init -> ");
        if (fb_status == 0) {
            uart0_puts("OK (attempt ");
            put_dec((uint64_t)g_fb.attempt);
            uart0_puts(")  base=0x");
            put_hex64((uint64_t)(uintptr_t)g_fb.base);
            uart0_puts(" pitch=");
            put_dec((uint64_t)g_fb.pitch);
            uart0_puts(" ");
            put_dec((uint64_t)g_fb.width);
            uart0_putc('x');
            put_dec((uint64_t)g_fb.height);
            uart0_puts("@");
            put_dec((uint64_t)g_fb.depth);
            uart0_puts("bpp (granted geometry)\n");
        } else {
            uart0_puts("FAILED code=");
            put_dec((uint64_t)fb_status);
            uart0_puts(" - the mailbox VERIFY item (D4).\n");
        }
        /*
         * The firmware's OWN words, printed on both paths - this is the D4
         * capture. A response code of 0x80000000 is success, 0x80000001 is
         * "error parsing request buffer" (the request shape is wrong for
         * this firmware); a success code with base=0 means the allocate
         * gave no buffer (a display/mode problem, not a request problem).
         */
        uart0_puts("[R0436] D4: one-message resp=0x");
        put_hex64((uint64_t)g_fb.resp_combined);
        uart0_puts(" base=0x");
        put_hex64((uint64_t)g_fb.base_combined);
        uart0_puts(" pitch=");
        put_dec((uint64_t)g_fb.pitch_combined);
        uart0_puts("\n        split cfg-resp=0x");
        put_hex64((uint64_t)g_fb.resp_cfg);
        uart0_puts(" alloc-resp=0x");
        put_hex64((uint64_t)g_fb.resp_alloc);
        uart0_puts(" base=0x");
        put_hex64((uint64_t)g_fb.base_split);
        uart0_puts(" pitch=");
        put_dec((uint64_t)g_fb.pitch_split);
        uart0_puts("\n");

        if (fb_status == 0 && am_machine_init(&g_machine) == AM_OK) {
            /*
             * A VISIBLE, UNAMBIGUOUS bring-up pattern. A bare reset
             * machine emits COLOR00, which resets to $000 - black
             * (am_chipset.h "COLOR00 = $000 everywhere ... which is what
             * an unprogrammed machine shows"). A black field on the HDMI
             * output cannot be told apart from a framebuffer that never
             * drew, so the bare reset makes for an inconclusive session -
             * and a bare-metal session is the project's scarcest resource.
             *
             * So we paint HORIZONTAL COLOUR BANDS the faithful way: no
             * bitplanes, no guest program, just COLOR00 rewritten through
             * the real custom-register decode (am_chipset_custom_write_offset,
             * $180) between chunked field-elapses, exactly as a CPU write
             * to $DFF180 would reach it. With no bitplane DMA, Denise
             * emits COLOR00 across the whole line, so each band is a full
             * 912-period-wide stripe. Reading top to bottom, the bands
             * prove three things at once: pixels reach the display, the
             * granted geometry's full extent is drawn (912x313 unless the
             * firmware granted less - the rectangle's size IS the D4
             * datum), and vpos maps to framebuffer rows IN ORDER. It does
             * NOT prove per-column playfield mapping - that needs real
             * bitplane content and is a later Platform Output release's.
             *
             * Single-buffered and free-running (ADR-0044 D3): tearing and
             * the real refresh rate are expected, not defects.
             */
            static const uint16_t k_band_hue[8] = {
                0x0F00u, 0x00F0u, 0x000Fu, 0x0FF0u,   /* R G B yellow  */
                0x00FFu, 0x0F0Fu, 0x0FFFu, 0x0F80u    /* cyan magenta white orange */
            };
            uint32_t start_frame;
            int32_t  last_line;
            uint32_t guard;

            g_fb_sink = am_fb_rpi4_sink(&g_fb);
            (void)am_machine_attach_display_sink(&g_machine, &g_fb_sink);
            (void)am_machine_reset(&g_machine);

            /* R0440 (ADR-0048 D4 item 4): the counters are per RUN, so this
             * field reports its own stalls/timeouts/errors and not the
             * accumulation of everything since boot. am_fb_rpi4_init has just
             * zeroed lines_dma; it is zeroed again here so the count belongs
             * to this field whatever ran before it. */
            am_dma_rpi4_reset_counters(&g_fb.dma);
            g_fb.lines_dma = 0u;

            /*
             * Paint eight COLOR00 bands, LINE-ALIGNED and for EXACTLY ONE
             * field. The first bring-up elapsed a fixed 227*40 CCK per band
             * (8*40 = 320 lines), which overran the 312/313-line PAL field
             * so band 7 (orange) wrapped over row 0 (orange showing at the
             * top as well as the bottom), and changed COLOR00 mid-scanline
             * (the reset leaves hpos != 0), so every band boundary fell
             * mid-line and left a vertical seam. Instead: step the bus one
             * colour clock at a time, rewrite COLOR00 only when a NEW LINE
             * starts (vpos changed, so hpos ~ 0), pick the band from the
             * real vpos, and stop the instant the field wraps (frame ticks).
             * The band edges now land on line boundaries and none wraps. A
             * guard bounds the loop to two fields' worth of colour clocks.
             */
            start_frame = g_machine.timing.frame;
            last_line = -1;
            for (guard = 0u; guard < 2u * 313u * 227u; guard++) {
                int32_t vpos = (int32_t)g_machine.timing.vpos;
                if (vpos != last_line) {
                    uint32_t band = ((uint32_t)vpos * 8u) / 313u;
                    if (band > 7u) {
                        band = 7u;
                    }
                    (void)am_chipset_custom_write_offset(&g_machine.chipset,
                                                         0x180u, k_band_hue[band]);
                    last_line = vpos;
                }
                (void)am_bus_elapse(&g_machine.bus, 1u, &g_machine.memory);
                if (g_machine.timing.frame != start_frame) {
                    break;   /* exactly one field drawn */
                }
            }
            /* Push every drawn pixel out of the D-cache to scan-out RAM
             * (D4 coherency; the first capture showed torn/stale streaks
             * where cache lines had not yet been evicted). */
            am_fb_rpi4_flush(&g_fb);

            /*
             * R0440 (ADR-0048 D4 items 1, 2 and 4) - THE DMA DIAGNOSTIC
             * LINE. Everything Francesco's one boot needs to read the bands
             * capture: which channels the firmware offered, which was taken,
             * the two legacy bus addresses the engine was given and whether
             * both lie in the 30-bit engines' 1 GB window, the DEBUG/CS
             * readback taken once after the FIRST transfer, and the three
             * counters for this field alone. `lines` is the completeness
             * detector the photograph cannot be: a dropped line is invisible
             * in a static picture, so `lines` should equal the granted
             * height (313 rows published in one field) with timeouts 0.
             */
            uart0_puts("[R0440] dma: mask=0x");
            put_hex32(g_fb.dma.mask);
            uart0_puts(" channel=");
            if (g_fb.dma.channel >= 0) {
                put_dec((uint64_t)g_fb.dma.channel);
            } else {
                uart0_puts("none, direct draw");
            }
            uart0_puts(" bus_stage=0x");
            put_hex32(g_fb.dma.bus_stage);
            uart0_puts(" bus_fb=0x");
            put_hex32(g_fb.dma.bus_fb);
            uart0_puts("\n        below1G=");
            uart0_puts(g_fb.dma.range_ok ? "yes" : "NO");
            uart0_puts(" debug=0x");
            put_hex32(g_fb.dma.debug0);
            uart0_puts(" cs_err=0x");
            put_hex32(g_fb.dma.cs_err);
            uart0_puts(" stalls=");
            put_dec((uint64_t)g_fb.dma.stalls);
            uart0_puts(" timeouts=");
            put_dec((uint64_t)g_fb.dma.timeouts);
            uart0_puts(" errors=");
            put_dec((uint64_t)g_fb.dma.errors);
            uart0_puts(" lines=");
            put_dec((uint64_t)g_fb.lines_dma);
            uart0_puts(" path=");
            uart0_puts(g_fb.dma_path ? "dma\n" : "fallback\n");
            uart0_puts("        EXPECTED: a channel 0-6, below1G=yes,"
                       " debug=0x00000000,\n"
                       "        cs_err with bit 8 CLEAR, stalls/timeouts/errors"
                       " 0 0 0, lines=");
            put_dec((uint64_t)g_fb.height);
            uart0_puts(" or one less\n        (one armed line per PUBLISHED"
                       " line, and the field starts mid-line),"
                       "\n        path=dma.\n        mask=0x00000000 means the firmware"
                       " offered no channel (or the\n        query failed);"
                       " path=fallback means the R0436 direct draw ran and"
                       "\n        the R-PO numbers below are NOT the DMA"
                       " path's.\n"
                       "        The bands themselves must be PIXEL-IDENTICAL"
                       " to R0436's capture:\n        a streak means a"
                       " coherency step is missing, a wrong colour means an"
                       "\n        addressing error (the mapping is unchanged"
                       " - ADR-0048 D4 item 3).\n");

            uart0_puts("[R0436] painted eight line-aligned COLOR00 bands over one\n");
            uart0_puts("        field with the framebuffer sink attached - expect\n");
            uart0_puts("        EIGHT clean horizontal stripes (red, green, blue,\n");
            uart0_puts("        yellow, cyan, magenta, white, orange) top-to-bottom,\n");
            uart0_puts("        orange ONLY at the bottom, no mid-line seam. That IS\n");
            uart0_puts("        the pixel path; a black screen means it FAILED.\n");
            (void)am_machine_detach_display_sink(&g_machine);
            (void)am_machine_shutdown(&g_machine);
        }
    }

    /* ---------------------------------------------------------------
     * R0438 (ADR-0046) BRING-UP STAGE - the PWM audio device, on the
     * board. THIS IS FRANCESCO'S BARE-METAL TARGET VALIDATION (D5, §34.5):
     * the device choice (PWM-to-jack vs I2S vs HDMI), the clock divisor,
     * the sample range/format, the GPIO routing, and whether the
     * free-running rate is audibly acceptable are confirmed HERE, on
     * silicon. The host mock (tests/machine/test_audio_sink.c) already
     * proved the model side with no hardware; what this stage adds is the
     * one thing that cannot be host-tested - that Paula's audio reaches the
     * jack.
     *
     * It wires the audio sink through the machine layer (E3,
     * am_machine_attach_audio_sink) - the same boundary the host mock uses
     * - so a green host run and this stage exercise one code path.
     * Free-running and ungoverned (D3): the machine is driven, each tap
     * (cck % 64) writes one mixed stereo sample into the device's SPSC ring,
     * and the drain feeds the PWM FIFO, holding the last sample on underrun
     * (R1/C6 - an output-layer convention, not machine state). The rate,
     * latency and drift/underrun this produces are the measurements the
     * elastic release consumes (F-AS4); this stage is its instrument.
     * --------------------------------------------------------------- */
    uart0_puts("\n=== Aminds R0438 - Paula to the PWM audio device ===\n");
    {
        int au_status = am_audio_rpi4_init(&g_audio);

        uart0_puts("[R0438] PWM audio init -> ");
        if (au_status == 0) {
            uart0_puts("OK (ring cap=");
            put_dec((uint64_t)AM_AUDIO_RPI4_RING_CAP);
            uart0_puts(")\n");
            /*
             * D5 diagnostics so a silent PWM is pinpointed, not guessed:
             * CM_PWMCTL bit 7 (0x80) is the clock BUSY/running flag - if it
             * is clear, the PWM has no clock and can never drain the FIFO
             * (that is the drained=32-and-stuck symptom). PWM_STA bit 0
             * (0x1) is FULL1.
             */
            uart0_puts("[R0438] D5: CM_PWMCTL=0x");
            put_hex32(g_audio.dbg_clk_ctl);
            uart0_puts(" (BUSY/running=");
            put_dec((uint64_t)((g_audio.dbg_clk_ctl >> 7) & 1u));
            uart0_puts(") CM_PWMDIV=0x");
            put_hex32(g_audio.dbg_clk_div);
            uart0_puts(" PWM_CTL=0x");
            put_hex32(g_audio.dbg_pwm_ctl);
            uart0_puts(" PWM_STA=0x");
            put_hex32(g_audio.dbg_pwm_sta);
            uart0_puts("\n");
        } else {
            uart0_puts("FAILED code=");
            put_dec((uint64_t)au_status);
            uart0_puts(" - the PWM/clock VERIFY item (D5).\n");
        }

        if (au_status == 0 && am_machine_init(&g_machine) == AM_OK) {
            /*
             * A KNOWN Paula waveform: channel 0 (a LEFT channel) plays
             * node02D9's sinewave, the same the host mock and the R0437
             * suite use, so a listener hears a steady tone the moment the
             * pixel/audio paths are both live. No guest program - just the
             * real custom-register decode driving Paula's DMA, exactly as a
             * CPU write to $DFFxxx would.
             *
             * node02D9's eight samples (0,90,127,90,0,-90,-127,-90), two
             * per word, laid at chip address 0x2000; the Copper parked so
             * it cannot reach the registers under test (the R0437 idiom).
             */
            static const uint16_t k_sine[4] = { 0x005Au, 0x7F5Au, 0x00A6u, 0x81A6u };
            uint32_t i;

            /* Reset FIRST, then arm the tone - so the reset does not wipe
             * the DMACON/AUD0 setup below (the first attempt reset after
             * the setup and produced silence). */
            (void)am_machine_reset(&g_machine);

            (void)am_memory_storage_write16(&g_machine.memory, 0x2800u, 0xFFFFu);
            (void)am_memory_storage_write16(&g_machine.memory, 0x2802u, 0xFFFEu);
            (void)am_chipset_custom_write(&g_machine.chipset,
                                          AM_CHIPSET_CUSTOM_COP1LCH, 0x0000u);
            (void)am_chipset_custom_write(&g_machine.chipset,
                                          AM_CHIPSET_CUSTOM_COP1LCL, 0x2800u);
            (void)am_chipset_custom_strobe(&g_machine.chipset,
                                           AM_CHIPSET_CUSTOM_COPJMP1);
            for (i = 0u; i < 4u; i++) {
                (void)am_memory_storage_write16(&g_machine.memory,
                                                0x2000u + 2u * i, k_sine[i]);
            }
            (void)am_chipset_custom_write(&g_machine.chipset,
                                          AM_CHIPSET_CUSTOM_AUD0LCH, 0x0000u);
            (void)am_chipset_custom_write(&g_machine.chipset,
                                          AM_CHIPSET_CUSTOM_AUD0LCL, 0x2000u);
            (void)am_chipset_custom_write(&g_machine.chipset,
                                          AM_CHIPSET_CUSTOM_AUD0LEN, 4u);
            (void)am_chipset_custom_write(&g_machine.chipset,
                                          AM_CHIPSET_CUSTOM_AUD0PER, 447u);
            (void)am_chipset_custom_write(&g_machine.chipset,
                                          AM_CHIPSET_CUSTOM_AUD0VOL, 64u);
            (void)am_chipset_custom_write(&g_machine.chipset,
                                          AM_CHIPSET_CUSTOM_DMACON,
                                          (uint16_t)(0x8000u | 0x0200u | 0x0001u));

            g_audio_sink = am_audio_rpi4_sink(&g_audio);
            (void)am_machine_attach_audio_sink(&g_machine, &g_audio_sink);

            /*
             * PACE THE BRING-UP TO REAL TIME so a tone is actually
             * AUDIBLE. The first attempt drove ~8 fields in a tight CPU
             * loop, far faster than the PWM plays: the ring overflowed
             * (produced=4126, drained=31, dropped=4755) and only ~0.5 ms
             * of audio reached the jack. The PWM FIFO drains at the real
             * hardware rate, so it is the pace-maker: produce into the ring
             * ONLY while it has room, drain into the FIFO whenever it has
             * room, and run for a few wall-clock seconds off the ARM
             * generic timer (the same clock R0375 measures with). This is
             * crude BRING-UP pacing to make the VERIFY audible - NOT the
             * elastic resampler (still deferred, D3/§A.3).
             *
             * (Note the earlier draft reset the machine AFTER the tone
             * setup, wiping DMACON and the AUD0 registers, so the tap read
             * held zeros - silence. The reset now runs BEFORE the setup,
             * above, so AUD0 is actually playing when the tap samples it.)
             */
            {
                uint64_t freq;
                uint64_t now;
                uint64_t end;

                __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(freq));
                __asm__ volatile("mrs %0, cntpct_el0" : "=r"(now));
                end = now + freq * 3u;   /* ~3 seconds of tone */

                do {
                    /* Refill the ring while it has room (each 64-CCK
                     * elapse crosses one cck%64 tap == one stereo sample). */
                    while (am_audio_rpi4_ring_free(&g_audio) >= 2u) {
                        (void)am_bus_elapse(&g_machine.bus, 64u,
                                            &g_machine.memory);
                    }
                    /* Feed the PWM FIFO from the ring (real-time paced by
                     * the FIFO-full hardware flag inside the drain). */
                    am_audio_rpi4_drain(&g_audio);
                    __asm__ volatile("mrs %0, cntpct_el0" : "=r"(now));
                } while (now < end);
            }

            uart0_puts("[R0438] paced ~3s with the audio sink attached: produced=");
            put_dec((uint64_t)g_audio.produced);
            uart0_puts(" drained=");
            put_dec((uint64_t)g_audio.drained);
            uart0_puts(" underruns=");
            put_dec((uint64_t)g_audio.underruns);
            uart0_puts(" dropped=");
            put_dec((uint64_t)g_audio.dropped);
            /* Live FIFO status after the loop: if PWM_STA bit 0 (FULL1) is
             * still 1 and drained is tiny, the PWM never consumed the FIFO
             * (clock not running) — the D5 root cause to chase next. */
            uart0_puts(" PWM_STA=0x");
            put_hex32(am_audio_rpi4_pwm_sta());
            uart0_puts("\n        ~3s tone on the LEFT channel of the 3.5mm jack"
                       " (AUD0 is a\n        LEFT-side channel). drained should be"
                       " large and dropped ~0 now\n        the loop is paced to the"
                       " PWM; rate/latency/drift are the elastic\n        release's"
                       " (D5, F-AS4).\n");
            (void)am_machine_detach_audio_sink(&g_machine);
            (void)am_machine_shutdown(&g_machine);
        }
    }

#ifndef AM_ENGINE_PROFILE
    /* (skipped in the build-rpi4-pmu research image: measured twice already,
     * and the PMU runs carry their own ratio/MHz controls - ~5 min saved) */
    /* ---------------------------------------------------------------
     * R-PO MEASUREMENT STAGE - the Platform Output cost for RTF-3
     * (research/Platform_Output_Cost/design.md), REDUCED BY R0440 TO ITS
     * TARGET CONFIGURATION (ADR-0048 D5, D6).
     *
     * Five runs, in this order: `none`, `+fb` (the DMA sink as shipped),
     * `none`, `+fb+audio`, `none` - the frozen R0375 method, the frozen busy
     * guest, the same 134,782,603-CCK budget in every run, the machine
     * re-inited by each so they are independent and like-for-like. The three
     * interleaved `none` controls are the thermal instrument the stage
     * already had; the research variants that used to sit between them
     * (`+hook`, the efficient fill) are removed - they will not ship and
     * their record is research/Platform_Output_Cost/findings.md.
     *
     * This is the measurement ADR-0047 D5 named and ADR-0048 D5 pre-declared
     * the reading rule for. It is Francesco's ONE boot: the numbers, the
     * counters and the bands photograph are the deliverable, and the rule is
     * printed below so the capture carries its own interpretation.
     */
    uart0_puts("\n=== Aminds R-PO - Platform Output cost (RTF-3),"
               " the DMA sink ===\n");
    if (am_fb_rpi4_init(&g_fb) == 0 && am_audio_rpi4_init(&g_audio) == 0) {
        unsigned r_fb;
        unsigned r_all;

        g_fb_sink = am_fb_rpi4_sink(&g_fb);
        g_audio_sink = am_audio_rpi4_sink(&g_audio);

        /* R0440: which path this stage's `+fb` figure actually belongs to.
         * am_fb_rpi4_init has just run for the SECOND time in this image
         * (the bands stage was the first), so the channel has been reset
         * again and the control blocks re-prefilled - ADR-0048 D2. */
        uart0_puts("[R0440] dma: mask=0x");
        put_hex32(g_fb.dma.mask);
        uart0_puts(" channel=");
        if (g_fb.dma.channel >= 0) {
            put_dec((uint64_t)g_fb.dma.channel);
        } else {
            uart0_puts("none, direct draw");
        }
        uart0_puts(" below1G=");
        uart0_puts(g_fb.dma.range_ok ? "yes" : "NO");
        uart0_puts(" path=");
        uart0_puts(g_fb.dma_path ? "dma\n" : "fallback\n");

        /* Print the granted framebuffer base+pitch: if the fill cost is
         * anomalously high, the first question is whether this base maps
         * cached (first 3 GB = Normal WB) or lands in an uncached/device
         * region — the cache attribute decides whether ~70 ns/pixel is real. */
        uart0_puts("[R-PO] fb base=0x");
        put_hex64((uint64_t)(uintptr_t)g_fb.base);
        uart0_puts(" pitch=");
        put_dec((uint64_t)g_fb.pitch);
        uart0_puts(" ");
        put_dec((uint64_t)g_fb.width);
        uart0_putc('x');
        put_dec((uint64_t)g_fb.height);
        uart0_puts("\n");

        {
            /* THERMAL CONTROL. The A72 throttles under sustained load, so
             * back-to-back runs decay from heat, not only from the sink.
             * A `none` control runs BEFORE each configuration so each cost is
             * (config - its preceding none) at nearly the same temperature;
             * the three `none` values also trace the thermal decay directly,
             * and ADR-0048 D5 makes them the block's VALIDITY criterion. */
            unsigned n0, n1, n2;

            print_health("before n0 (cold)");
            dma_run_reset();
            n0 = guest_measure_busy(&g_machine, NULL, NULL, NULL, NULL);
            print_dma_counters("none#1");
            print_health("after n0");

            dma_run_reset();
            r_fb = guest_measure_busy(&g_machine, &g_fb_sink, NULL, NULL, NULL);
            print_dma_counters("+fb");
            print_health("after +fb");

            dma_run_reset();
            n1 = guest_measure_busy(&g_machine, NULL, NULL, NULL, NULL);
            print_dma_counters("none#2");

            dma_run_reset();
            r_all = guest_measure_busy(&g_machine, &g_fb_sink, &g_audio_sink,
                                       audio_drain_cb, &g_audio);
            print_dma_counters("+fb+audio");
            print_health("after +fb+audio");

            dma_run_reset();
            n2 = guest_measure_busy(&g_machine, NULL, NULL, NULL, NULL);
            print_dma_counters("none#3");
            print_health("after n2 (end)");

            uart0_puts("[R-PO] thermal control - none x3 (run order): ");
            put_dec((uint64_t)n0);
            uart0_putc(' ');
            put_dec((uint64_t)n1);
            uart0_putc(' ');
            put_dec((uint64_t)n2);
            uart0_puts("\n        VALIDITY FIRST (ADR-0048 D5): these three must be"
                       " FLAT WITHIN 1\n        AND NONE BELOW 124. A spread greater"
                       " than 1, or any control below\n        124, VOIDS this block"
                       " - the capture is still sent and recorded as\n        void, no"
                       " case of the rule fires, and the re-run is a new session.\n");
            uart0_puts("[R-PO] config vs its PRECEDING none (thermal-matched):\n");
            uart0_puts("        +fb=");
            put_dec((uint64_t)r_fb);
            uart0_puts(" (vs none ");
            put_dec((uint64_t)n0);
            uart0_puts(")   +fb+audio=");
            put_dec((uint64_t)r_all);
            uart0_puts(" (vs none ");
            put_dec((uint64_t)n1);
            uart0_puts(")\n");
            uart0_puts("        THIS RELEASE'S OWN ACCEPTANCE, read first:"
                       " +fb >= 118 on the DMA\n        path - strictly better than"
                       " the best direct-draw figure, 117 (the\n        efficient"
                       " fill; the naive fill read 118) - at identical guest"
                       "\n        workload (the same steps and cck as findings.md's"
                       " runs, or\n        normalised per cck), with the bands"
                       " pixel-identical and the counters\n        at zero. IF IT DOES"
                       " NOT, THE DMA PATH IS NOT SHIPPED: dma_path is\n        forced"
                       " to 0 on the release branch, the driver kept and unarmed, the"
                       "\n        release recorded as implemented, measured, not"
                       " shipped, and the rule\n        below is read on the"
                       " direct-draw numbers as they stand.\n");
            uart0_puts("        THEN THE RULE (ADR-0048 D5, Francesco's, unchanged),"
                       " on +fb+audio:\n"
                       "          >= 125 (with the controls at 125) -> RTF-3 CLOSES;"
                       " this release freezes.\n"
                       "          124-125, at the line -> the margin is Francesco's"
                       " own recorded\n            decision, taken first; Q-DN-COST's"
                       " trigger is conditionally met and\n            is resolved by"
                       " it. This release freezes as the shipped output path.\n"
                       "          < 124 -> RTF-3 stays open and Q-DN-COST's evaluation"
                       " opens; the\n            16-bpp lever and the 2D-batching lever"
                       " are evaluated inside it,\n            on the presentation side,"
                       " before the model side is touched.\n"
                       "        No margin revisitation; the busy guest is the"
                       " referent.\n");
        }
    } else {
        uart0_puts("[R-PO] device init failed - cannot measure (send the capture)\n");
    }
#endif /* !AM_ENGINE_PROFILE */

#ifdef AM_ENGINE_PROFILE
    /* ---------------------------------------------------------------
     * R-PMU - THE PER-ENGINE, PER-CLASS CYCLE PROFILE OF am_chipset_tick
     * (research; research/Platform_Output_Cost/pmu_profile.md). E1's
     * evaluation was OPENED on 2026-09-06 by RTF-3's pre-declared
     * re-measure rule (busy+output 1.16x < 1.25x with the shippable
     * fill); E1's own rule quantifies its ADR from a per-engine profile
     * measured on the target, never from projection. Session 1 gave each
     * engine's TOTAL cost (Denise ~42% of the busy run); this session 2
     * adds the CLASS of every call - computed at the call site from the
     * machine state before the call, outside the measured interval - so
     * one boot yields both the idle FRACTIONS (calls per class) and the
     * per-class COSTS, and E1's recovery bound is a number, not a guess.
     * It exists only in the build-rpi4-pmu research image and neither
     * widens nor decides E1.
     *
     * METHOD. Ten busy-guest runs under the frozen R0375 method, ONE
     * engine wrapped per run. Run 0 wraps an EMPTY interval ('cal') = the
     * instrument's fixed per-call overhead (9.000 cycles on the A72 in
     * session 1), subtracted from every class. Every wrapped site runs
     * once per colour clock, so cycles/call IS cycles/CCK. 'contrib' is
     * the class's net cycles over the run's total PMCCNTR cycles. The
     * E1 bound sums the STRICTLY IDLE classes (the engine has nothing to
     * do: Denise vertical-closed, audio all-quiet, fetch idle or
     * gate-open-outside-DDF, Copper DMA-off or WAIT-not-met, CIA non-E);
     * Denise's BORDER is listed apart - it is not idle (every period still
     * emits the border colour) but a run of identical units is batchable.
     */
    uart0_puts("\n=== Aminds R-PMU/2 - per-engine per-class cycle profile of"
               " am_chipset_tick (E1 bound) ===\n");
    uart0_puts("[PMU] enabling the A72 cycle counter"
               " (PMCCFILTR/PMCNTENSET/PMCR.E|C|LC)...\n");
    if (am_pmu_rpi4_enable()) {
        static const char *const k_names[AM_ENGINE_PROF_COUNT] = {
            "cal", "cia", "aud", "dsk", "ser", "bpl", "cop", "spr", "den", "blt"
        };
        static const char *const k_cls[AM_ENGINE_PROF_COUNT][AM_ENGINE_PROF_CLASSES] = {
            { "all",     "-",           "-",       "-"     },   /* cal */
            { "noE",     "Etick",       "-",       "-"     },   /* cia */
            { "quiet",   "1ch",         "2ch",     "3-4ch" },   /* aud */
            { "all",     "-",           "-",       "-"     },   /* dsk */
            { "all",     "-",           "-",       "-"     },   /* ser */
            { "idle",    "open-outDDF", "inDDF",   "-"     },   /* bpl */
            { "dmaoff",  "wait",        "active",  "-"     },   /* cop */
            { "all",     "-",           "-",       "-"     },   /* spr */
            { "vclosed", "border",      "window",  "-"     },   /* den */
            { "all",     "-",           "-",       "-"     }    /* blt */
        };
        /* Bit c set = class c is STRICTLY IDLE for E1 (engine has nothing to do). */
        static const unsigned k_idle[AM_ENGINE_PROF_COUNT] = {
            0u, 0x1u, 0x1u, 0u, 0u, 0x3u, 0x3u, 0u, 0x1u, 0u
        };
        uint64_t cyc[AM_ENGINE_PROF_COUNT][AM_ENGINE_PROF_CLASSES];
        uint64_t calls[AM_ENGINE_PROF_COUNT][AM_ENGINE_PROF_CLASSES];
        uint64_t run_cyc[AM_ENGINE_PROF_COUNT];
        unsigned ratio[AM_ENGINE_PROF_COUNT];
        uint64_t cal_m;          /* instrument overhead, milli-cycles/call */
        uint64_t idle_pct_m = 0u;    /* E1 bound, strictly idle classes, milli-% */
        uint64_t border_pct_m = 0u;  /* Denise border, batchable, milli-%       */
        uint64_t total_cck = 0u;
        int id;
        unsigned c;

        uart0_puts("[PMU] counter advancing: yes. Ten busy-guest runs, one engine"
                   " each;\n      run 0 ('cal') wraps an EMPTY interval = the"
                   " instrument's overhead.\n");
        print_health("before PMU runs");
        for (id = 0; id < (int)AM_ENGINE_PROF_COUNT; id++) {
            uint64_t c0;
            uint64_t c1;

            am_engine_prof_reset();
            am_engine_prof_active = id;
            c0 = am_pmu_rpi4_cycles();
            ratio[id] = guest_measure_busy(&g_machine, NULL, NULL, NULL, NULL);
            c1 = am_pmu_rpi4_cycles();
            am_engine_prof_active = -1;
            run_cyc[id] = c1 - c0;
            uart0_puts("[PMU] ");
            uart0_puts(k_names[id]);
            uart0_puts(": run_cycles=");
            put_dec(run_cyc[id]);
            uart0_puts(" ratio=");
            put_dec((uint64_t)ratio[id]);
            /* MHz = run_cycles / wall_us, wall_ms = 3,800,000 / ratio
             * (R0375's 38 s of Amiga time; ratio is x100). */
            uart0_puts(" MHz~");
            put_dec(ratio[id] != 0u
                    ? ((run_cyc[id] / 1000000u) * (uint64_t)ratio[id]) / 3800u
                    : 0u);
            for (c = 0u; c < AM_ENGINE_PROF_CLASSES; c++) {
                cyc[id][c] = am_engine_prof_cycles[id][c];
                calls[id][c] = am_engine_prof_calls[id][c];
                if (calls[id][c] != 0u) {
                    uart0_puts("\n        ");
                    uart0_puts(k_cls[id][c]);
                    uart0_puts(": calls=");
                    put_dec(calls[id][c]);
                    uart0_puts(" cycles=");
                    put_dec(cyc[id][c]);
                }
            }
            uart0_puts("\n");
        }
        print_health("after PMU runs");

        for (c = 0u; c < AM_ENGINE_PROF_CLASSES; c++) {
            total_cck += calls[AM_ENGINE_PROF_DEN][c];
        }
        cal_m = (calls[AM_ENGINE_PROF_CAL][0] != 0u)
                ? (cyc[AM_ENGINE_PROF_CAL][0] * 1000u) / calls[AM_ENGINE_PROF_CAL][0]
                : 0u;
        uart0_puts("[PMU] instrument overhead ('cal') = ");
        put_milli(cal_m);
        uart0_puts(" cycles/call, subtracted from each class below; CCK/run=");
        put_dec(total_cck);
        uart0_puts("\n[PMU] engine:class   %ofCCK   net_cyc/CCK   net_ns/CCK   contrib_%run\n");
        for (id = 1; id < (int)AM_ENGINE_PROF_COUNT; id++) {
            for (c = 0u; c < AM_ENGINE_PROF_CLASSES; c++) {
                uint64_t raw_m;
                uint64_t net_m;
                uint64_t net_cycles;
                uint64_t frac_m;
                uint64_t pct_m;

                if (calls[id][c] == 0u) {
                    continue;
                }
                raw_m = (cyc[id][c] * 1000u) / calls[id][c];
                net_m = (raw_m > cal_m) ? raw_m - cal_m : 0u;
                net_cycles = (net_m * calls[id][c]) / 1000u;
                frac_m = (total_cck != 0u) ? (calls[id][c] * 100000u) / total_cck : 0u;
                pct_m = (run_cyc[id] != 0u) ? (net_cycles * 100000u) / run_cyc[id] : 0u;
                if ((k_idle[id] >> c) & 1u) {
                    idle_pct_m += pct_m;
                }
                if (id == (int)AM_ENGINE_PROF_DEN && c == 1u) {
                    border_pct_m = pct_m;
                }
                uart0_puts("[PMU] ");
                uart0_puts(k_names[id]);
                uart0_putc(':');
                uart0_puts(k_cls[id][c]);
                uart0_puts("   ");
                put_milli(frac_m);
                uart0_puts("%   ");
                put_milli(net_m);
                uart0_puts("   ");
                put_milli((net_m * 2u) / 3u);          /* /1.5 GHz -> milli-ns */
                uart0_puts("   ");
                put_milli(pct_m);
                uart0_puts("%");
                if ((k_idle[id] >> c) & 1u) {
                    uart0_puts("  [idle]");
                }
                uart0_puts("\n");
            }
        }
        uart0_puts("[PMU] E1 BOUND (strictly idle classes summed) = ");
        put_milli(idle_pct_m);
        uart0_puts("% of the run\n[PMU] + Denise border (batchable, not idle) = ");
        put_milli(border_pct_m);
        uart0_puts("%  -> together ");
        put_milli(idle_pct_m + border_pct_m);
        uart0_puts("%\n        NEEDED: >= 7.2% (1.16x -> 1.25x, no margin). contrib_%run"
                   " uses the\n        instrumented run as denominator (~6.5% larger"
                   " against the real run).\n");
    } else {
        uart0_puts("[PMU] counter NOT advancing - PMU inaccessible at EL1; no profile.\n"
                   "      (send the capture)\n");
    }
#endif /* AM_ENGINE_PROFILE */

    /* ---------------------------------------------------------------
     * R0422 (R-c) BRING-UP STAGE - the UART-ingest check, on the board.
     *
     * WHY IT IS HERE AND NOT IN A RELEASE OF ITS OWN. R0422's own
     * hand-off names exactly this: "the one thing that cannot be
     * host-tested is that the RPi4's UART0 physically receives the
     * bytes the RP2040 sends", and it points at kbd_input_bridge()'s
     * counters "for a standalone smoke test". This is that smoke test.
     * It is a VALIDATION HARNESS, not the machine wiring: binding the
     * keyboard into a RUNNING Amiga (the poll site, the event
     * boundary) is R-e and is deliberately NOT done here.
     *
     * WHAT IT DOES NOT PROVE, stated so nobody reads more into a green
     * run than it carries: the sinks below are this stage's own, not
     * kbd_input.c's. They do what that driver's sinks do - post each
     * event into a real am_kbd_model_t - but they also print, which is
     * the only reason they exist. The decoder underneath IS the shipped
     * one (src/hal/am_input_bridge.c), byte for byte.
     * --------------------------------------------------------------- */
    uart0_puts("\n=== Aminds R0422 - keyboard UART ingest, on this board ===\n");
    uart0_puts("Wire the RP2040's UART TX to GPIO15 (RXD0), 115200 8N1,\n");
    uart0_puts("grounds common. Every decoded packet prints below.\n");
    uart0_puts("Counters print every 5,000,000 polls whatever happens, so\n");
    uart0_puts("silence is distinguishable from a hung loop. They are RUNNING\n");
    uart0_puts("TOTALS since boot, not per-interval: what matters is whether a\n");
    uart0_puts("figure MOVES while you type, never the figure itself.\n\n");

    am_kbd_model_init(&g_kbd_model);
    am_input_bridge_init(&g_kbd_bridge, smoke_on_event, smoke_on_reset,
                         (void *)0);
    kbd_ingest_loop();

    uart0_puts("\n[BOOT] done. Halting.\n");
    (void)put_hex64;
}
