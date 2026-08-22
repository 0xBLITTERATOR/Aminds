/*
 * test_timing_master_clock.c
 *
 * Host-Side Automated Validation for R0325 - Machine Timing: The CCK
 * Master Clock. Same tiny, dependency-free [PASS]/[FAIL] style as every
 * other test file in this project.
 *
 * What is under test: am_timing_t as the real master clock of the
 * virtual Amiga - a monotonic 64-bit colour-clock counter with the
 * derived beam counters hpos/vpos/frame, for both video standards the
 * Amiga 500 shipped in - and am_machine_step's new, historical meaning
 * (ADR-0013). The historical figures asserted here are transcribed from
 * the Amiga Hardware Reference Manual: "One horizontal count takes one
 * cycle of the system clock (processor is twice this)"; "Every other
 * line is a long line (228 color clocks, 0-$E3), with the others being
 * 227 color clocks long. In PAL, they are all 227 long."; "There are
 * actually 262 NTSC (312 PAL) possible vertical positions." The
 * per-frame totals (PAL 312 x 227 = 70,824 CCK; NTSC 131 x 227 + 131 x
 * 228 = 59,605 CCK) are exact arithmetic on those figures.
 *
 * H-1 (hypothesis, disclosed - Manifest Sec 6.4): the AHRM states that
 * NTSC lines alternate 227/228 but not WHICH line is the long one.
 * R0325 adopts the convention "odd vpos is long", isolated in one
 * function, and every check below whose outcome depends on that phase
 * names H-1 explicitly in its message.
 *
 * DECLARED FRAGILITY (Gate 2 condition C7): every assertion in this
 * file that fixes an exact CCK count per am_machine_step - one CCK per
 * step, and timing.cck == 1000 after 1,000 steps - encodes ADR-0013
 * Decision 2's clause (i), "not yet driven by the step". These
 * assertions are EXPECTED to be revised by the Release that implements
 * clauses (ii)-(iii) (R0327): after am_machine_reset on the all-zero
 * interim memory, pc is 0 and opcode 0x0000 is a decoded ORI.B #imm,Dn,
 * so once the CPU is driven by the step every step executes an
 * instruction and a step is no longer one CCK. R0327's edit of these
 * assertions is therefore the recorded expectation, not a regression.
 * The same declaration is carried by
 * releases/R0325_Machine_Timing_Master_Clock/specs/validation_strategy.md
 * and that Release's tests/README.md.
 *
 * These tests were written BEFORE the implementation existed (Manifest
 * Sec 5.1/5.5), against
 * releases/R0325_Machine_Timing_Master_Clock/specs/validation_strategy.md.
 *
 * NOT covered here, deliberately and by R0325's own explicit scope
 * boundary: any CPU, DMA, Copper, blitter or display participation in
 * the step; instruction timing data; the bus path, arbiter or wait
 * states; interrupt polling and the STOP state; interlace / long fields
 * (LOF) and the VHPOSR encoding; wrap behaviour of cck or frame (none
 * is specified, so none is tested); and any relationship between
 * machine time and host wall-clock time.
 */
#include "aminds/am_timing.h"
#include "aminds/am_machine.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int g_failures = 0;

#define CHECK(cond, message) \
    do { \
        if (cond) { \
            printf("  [PASS] %s\n", message); \
        } else { \
            printf("  [FAIL] %s\n", message); \
            g_failures++; \
        } \
    } while (0)

/*
 * Ticks the clock n times, returning 1 only if EVERY tick reported
 * AM_OK - so a long run validates the return code as well as the
 * counters.
 */
static int tick_n(am_timing_t *timing, uint64_t n)
{
    uint64_t i;

    for (i = 0u; i < n; i++) {
        if (am_timing_tick(timing) != AM_OK) {
            return 0;
        }
    }
    return 1;
}

/*
 * The expected (frame, vpos, hpos) after `ticks` ticks, derived in
 * CLOSED FORM from the documented per-frame totals and line lengths -
 * deliberately NOT by replaying the implementation's own incremental
 * algorithm, so the two derivations are independent of each other. The
 * NTSC branch encodes the same H-1 convention (even vpos short, odd
 * vpos long) the implementation does; that phase is a hypothesis in
 * both places, and the frame TOTAL it produces is independent of it
 * (262 is even, so 131 lines of each length either way).
 */
static void expected_position(am_timing_standard_t standard, uint64_t ticks,
                              uint32_t *out_frame, uint16_t *out_vpos,
                              uint16_t *out_hpos)
{
    uint64_t per_frame;
    uint64_t remainder;
    uint64_t pair;
    uint64_t pairs;
    uint64_t within;

    if (standard == AM_TIMING_STANDARD_PAL) {
        per_frame = (uint64_t)AM_TIMING_CCK_PER_FRAME_PAL;
        *out_frame = (uint32_t)(ticks / per_frame);
        remainder = ticks % per_frame;
        *out_vpos = (uint16_t)(remainder / (uint64_t)AM_TIMING_LINE_CCK_SHORT);
        *out_hpos = (uint16_t)(remainder % (uint64_t)AM_TIMING_LINE_CCK_SHORT);
        return;
    }

    per_frame = (uint64_t)AM_TIMING_CCK_PER_FRAME_NTSC;
    *out_frame = (uint32_t)(ticks / per_frame);
    remainder = ticks % per_frame;
    pair = (uint64_t)AM_TIMING_LINE_CCK_SHORT + (uint64_t)AM_TIMING_LINE_CCK_LONG;
    pairs = remainder / pair;
    within = remainder % pair;
    if (within < (uint64_t)AM_TIMING_LINE_CCK_SHORT) {
        *out_vpos = (uint16_t)(pairs * 2u);
        *out_hpos = (uint16_t)within;
    } else {
        *out_vpos = (uint16_t)(pairs * 2u + 1u);
        *out_hpos = (uint16_t)(within - (uint64_t)AM_TIMING_LINE_CCK_SHORT);
    }
}

/* --- Argument validation and lifecycle ---------------------------------- */

static void test_init_argument_validation(void)
{
    am_timing_t timing;
    am_timing_t before;

    printf("test_init_argument_validation\n");

    CHECK(am_timing_init(NULL, AM_TIMING_STANDARD_PAL) == AM_ERROR_INVALID_ARGUMENT,
          "am_timing_init(NULL, PAL) is rejected");

    /*
     * A recognizable non-zero fill proves the range check runs BEFORE
     * the zeroing (specification Sec 4.1): on rejection the struct must
     * be genuinely untouched, not zeroed-then-rejected.
     */
    memset(&timing, 0xAB, sizeof(timing));
    memcpy(&before, &timing, sizeof(before));
    CHECK(am_timing_init(&timing, (am_timing_standard_t)2) == AM_ERROR_INVALID_ARGUMENT,
          "an out-of-range video standard is rejected (no default, no clamping)");
    CHECK(memcmp(&timing, &before, sizeof(timing)) == 0,
          "a rejected init leaves the struct byte-for-byte untouched - the range "
          "check precedes the zeroing");
}

static void test_init_state_for_both_standards(void)
{
    am_timing_t pal;
    am_timing_t ntsc;

    printf("test_init_state_for_both_standards\n");

    memset(&pal, 0xAB, sizeof(pal));
    memset(&ntsc, 0xAB, sizeof(ntsc));
    CHECK(am_timing_init(&pal, AM_TIMING_STANDARD_PAL) == AM_OK,
          "am_timing_init with PAL returns AM_OK");
    CHECK(am_timing_init(&ntsc, AM_TIMING_STANDARD_NTSC) == AM_OK,
          "am_timing_init with NTSC returns AM_OK");

    CHECK(pal.initialized == 1, "PAL: initialized is 1 after init");
    CHECK(pal.standard == AM_TIMING_STANDARD_PAL, "PAL: the standard given at init is stored");
    CHECK(pal.cck == 0u && pal.hpos == 0u && pal.vpos == 0u && pal.frame == 0u,
          "PAL: cck, hpos, vpos and frame all start at the origin of machine time");

    CHECK(ntsc.initialized == 1, "NTSC: initialized is 1 after init");
    CHECK(ntsc.standard == AM_TIMING_STANDARD_NTSC, "NTSC: the standard given at init is stored");
    CHECK(ntsc.cck == 0u && ntsc.hpos == 0u && ntsc.vpos == 0u && ntsc.frame == 0u,
          "NTSC: cck, hpos, vpos and frame all start at the origin of machine time");
}

static void test_null_arguments_are_rejected(void)
{
    am_timing_t timing = {0};
    uint16_t out = 0xBEEFu;

    printf("test_null_arguments_are_rejected\n");
    am_timing_init(&timing, AM_TIMING_STANDARD_PAL);

    CHECK(am_timing_reset(NULL) == AM_ERROR_INVALID_ARGUMENT,
          "am_timing_reset(NULL) is rejected");
    CHECK(am_timing_tick(NULL) == AM_ERROR_INVALID_ARGUMENT,
          "am_timing_tick(NULL) is rejected");
    CHECK(am_timing_line_length(NULL, &out) == AM_ERROR_INVALID_ARGUMENT,
          "am_timing_line_length(NULL, out) is rejected");
    CHECK(am_timing_lines_per_frame(NULL, &out) == AM_ERROR_INVALID_ARGUMENT,
          "am_timing_lines_per_frame(NULL, out) is rejected");
    CHECK(am_timing_line_length(&timing, NULL) == AM_ERROR_INVALID_ARGUMENT,
          "am_timing_line_length with a NULL output pointer is rejected");
    CHECK(am_timing_lines_per_frame(&timing, NULL) == AM_ERROR_INVALID_ARGUMENT,
          "am_timing_lines_per_frame with a NULL output pointer is rejected");
    CHECK(out == 0xBEEFu, "no rejected call wrote through the output pointer");
}

static void test_uninitialized_use_is_rejected(void)
{
    am_timing_t timing;
    uint16_t out = 0xBEEFu;

    printf("test_uninitialized_use_is_rejected\n");
    memset(&timing, 0, sizeof(timing));

    CHECK(am_timing_reset(&timing) == AM_ERROR_NOT_INITIALIZED,
          "reset before init is rejected");
    CHECK(am_timing_tick(&timing) == AM_ERROR_NOT_INITIALIZED,
          "tick before init is rejected");
    CHECK(am_timing_line_length(&timing, &out) == AM_ERROR_NOT_INITIALIZED,
          "line-length query before init is rejected");
    CHECK(out == 0xBEEFu, "the rejected line-length query left its output unmodified");
    CHECK(am_timing_lines_per_frame(&timing, &out) == AM_ERROR_NOT_INITIALIZED,
          "lines-per-frame query before init is rejected");
    CHECK(out == 0xBEEFu, "the rejected lines-per-frame query left its output unmodified");
    CHECK(timing.cck == 0u, "no rejected call advanced the clock");
}

static void test_reset_semantics_and_idempotence(void)
{
    am_timing_t pal = {0};
    am_timing_t ntsc = {0};
    am_timing_t once = {0};
    am_timing_t twice = {0};

    printf("test_reset_semantics_and_idempotence\n");

    am_timing_init(&pal, AM_TIMING_STANDARD_PAL);
    CHECK(tick_n(&pal, 1000u), "PAL: 1,000 ticks all return AM_OK");
    CHECK(pal.cck == 1000u, "PAL: cck counts every successful tick");
    CHECK(am_timing_reset(&pal) == AM_OK, "PAL: reset returns AM_OK");
    CHECK(pal.cck == 0u && pal.hpos == 0u && pal.vpos == 0u && pal.frame == 0u,
          "PAL: reset returns all four counters to the origin of machine time");
    CHECK(pal.standard == AM_TIMING_STANDARD_PAL,
          "PAL: the video standard survives reset (it is fixed at init)");

    am_timing_init(&ntsc, AM_TIMING_STANDARD_NTSC);
    CHECK(tick_n(&ntsc, 1000u), "NTSC: 1,000 ticks all return AM_OK");
    CHECK(am_timing_reset(&ntsc) == AM_OK, "NTSC: reset returns AM_OK");
    CHECK(ntsc.cck == 0u && ntsc.hpos == 0u && ntsc.vpos == 0u && ntsc.frame == 0u,
          "NTSC: reset returns all four counters to the origin of machine time");
    CHECK(ntsc.standard == AM_TIMING_STANDARD_NTSC,
          "NTSC: the video standard survives reset (it is fixed at init)");

    am_timing_init(&once, AM_TIMING_STANDARD_PAL);
    am_timing_init(&twice, AM_TIMING_STANDARD_PAL);
    tick_n(&once, 500u);
    tick_n(&twice, 500u);
    CHECK(am_timing_reset(&once) == AM_OK, "first reset returns AM_OK");
    CHECK(am_timing_reset(&twice) == AM_OK, "first reset (2nd clock) returns AM_OK");
    CHECK(am_timing_reset(&twice) == AM_OK, "second reset (2nd clock) returns AM_OK");
    CHECK(memcmp(&once, &twice, sizeof(once)) == 0,
          "one reset and two resets leave identical state - reset is idempotent");
}

/* --- Tick semantics, PAL ------------------------------------------------- */

static void test_pal_line_boundary(void)
{
    am_timing_t timing = {0};

    printf("test_pal_line_boundary\n");
    am_timing_init(&timing, AM_TIMING_STANDARD_PAL);

    CHECK(tick_n(&timing, 226u), "PAL: 226 ticks all return AM_OK");
    CHECK(timing.hpos == 226u, "PAL: hpos is 226 after 226 ticks - still inside line 0");
    CHECK(timing.vpos == 0u, "PAL: vpos is still 0 after 226 ticks");
    CHECK(timing.cck == 226u, "PAL: cck is 226 after 226 ticks");

    CHECK(am_timing_tick(&timing) == AM_OK, "PAL: the 227th tick returns AM_OK");
    CHECK(timing.hpos == 0u, "PAL: hpos wraps to 0 on the 227th tick - a PAL line is 227 CCK");
    CHECK(timing.vpos == 1u, "PAL: vpos advances to 1 on the 227th tick");
    CHECK(timing.cck == 227u, "PAL: cck is 227 after 227 ticks");
    CHECK(timing.frame == 0u, "PAL: frame is still 0 at the first line boundary");
}

static void test_pal_line_length_is_constant(void)
{
    am_timing_t timing = {0};
    uint16_t length = 0u;

    printf("test_pal_line_length_is_constant\n");
    am_timing_init(&timing, AM_TIMING_STANDARD_PAL);

    CHECK(am_timing_line_length(&timing, &length) == AM_OK && length == 227u,
          "PAL line 0 is 227 CCK");
    tick_n(&timing, 227u);
    CHECK(timing.vpos == 1u && am_timing_line_length(&timing, &length) == AM_OK
          && length == 227u,
          "PAL line 1 is 227 CCK - PAL has no long lines");
    tick_n(&timing, 310u * 227u);
    CHECK(timing.vpos == 311u && am_timing_line_length(&timing, &length) == AM_OK
          && length == 227u,
          "PAL line 311, the last line of the frame, is 227 CCK");
}

static void test_pal_frame_boundary(void)
{
    am_timing_t timing = {0};

    printf("test_pal_frame_boundary\n");
    am_timing_init(&timing, AM_TIMING_STANDARD_PAL);

    CHECK(tick_n(&timing, 70823u), "PAL: 70,823 ticks all return AM_OK");
    CHECK(timing.frame == 0u, "PAL: frame is still 0 one CCK before the frame boundary");
    CHECK(timing.vpos == 311u, "PAL: vpos is 311 one CCK before the frame boundary");
    CHECK(timing.hpos == 226u, "PAL: hpos is 226 one CCK before the frame boundary");

    CHECK(am_timing_tick(&timing) == AM_OK, "PAL: the 70,824th tick returns AM_OK");
    CHECK(timing.frame == 1u,
          "PAL: frame is 1 after exactly 70,824 ticks - 312 lines x 227 CCK, one "
          "historical PAL frame of machine time");
    CHECK(timing.vpos == 0u, "PAL: vpos returns to 0 at the frame boundary");
    CHECK(timing.hpos == 0u, "PAL: hpos is 0 at the frame boundary");
    CHECK(timing.cck == 70824u, "PAL: cck is 70,824 - the clock never wraps at a frame");
}

/* --- Tick semantics, NTSC (H-1 convention) ------------------------------- */

static void test_ntsc_line_alternation(void)
{
    am_timing_t timing = {0};

    printf("test_ntsc_line_alternation\n");
    am_timing_init(&timing, AM_TIMING_STANDARD_NTSC);

    CHECK(tick_n(&timing, 227u), "NTSC: 227 ticks all return AM_OK");
    CHECK(timing.vpos == 1u && timing.hpos == 0u,
          "NTSC: line 0 is 227 CCK long (short) - the H-1 convention makes even lines short");

    CHECK(tick_n(&timing, 227u), "NTSC: 227 further ticks all return AM_OK");
    CHECK(timing.vpos == 1u && timing.hpos == 227u,
          "NTSC: line 1 has not ended after 227 CCK - slot index 227 exists on it, because "
          "under the H-1 convention odd lines are the long (228 CCK) ones");

    CHECK(am_timing_tick(&timing) == AM_OK, "NTSC: the 455th tick returns AM_OK");
    CHECK(timing.vpos == 2u && timing.hpos == 0u,
          "NTSC: line 1 ends after 228 CCK (H-1: odd lines are long)");
    CHECK(timing.cck == 455u,
          "NTSC: two lines cost 227 + 228 = 455 CCK");
}

static void test_ntsc_line_length_query(void)
{
    am_timing_t timing = {0};
    uint16_t length = 0u;

    printf("test_ntsc_line_length_query\n");
    am_timing_init(&timing, AM_TIMING_STANDARD_NTSC);

    CHECK(am_timing_line_length(&timing, &length) == AM_OK && length == 227u,
          "NTSC line 0 is 227 CCK (H-1: even lines short)");
    tick_n(&timing, 227u);
    CHECK(timing.vpos == 1u && am_timing_line_length(&timing, &length) == AM_OK
          && length == 228u,
          "NTSC line 1 is 228 CCK (H-1: odd lines long)");
    tick_n(&timing, 228u);
    CHECK(timing.vpos == 2u && am_timing_line_length(&timing, &length) == AM_OK
          && length == 227u,
          "NTSC line 2 is 227 CCK (H-1: even lines short)");
    tick_n(&timing, 129u * 455u + 227u);
    CHECK(timing.vpos == 261u && am_timing_line_length(&timing, &length) == AM_OK
          && length == 228u,
          "NTSC line 261, the last line of the frame, is 228 CCK (H-1: odd lines long)");
}

static void test_ntsc_frame_boundary(void)
{
    am_timing_t timing = {0};

    printf("test_ntsc_frame_boundary\n");
    am_timing_init(&timing, AM_TIMING_STANDARD_NTSC);

    CHECK(tick_n(&timing, 59604u), "NTSC: 59,604 ticks all return AM_OK");
    CHECK(timing.frame == 0u, "NTSC: frame is still 0 one CCK before the frame boundary");
    CHECK(timing.vpos == 261u, "NTSC: vpos is 261 one CCK before the frame boundary");
    CHECK(timing.hpos == 227u,
          "NTSC: hpos is 227 - not 226 - one CCK before the frame boundary, because line "
          "261 is odd and therefore 228 CCK long under the H-1 convention; this is the "
          "one place where H-1's phase is load-bearing");

    CHECK(am_timing_tick(&timing) == AM_OK, "NTSC: the 59,605th tick returns AM_OK");
    CHECK(timing.frame == 1u,
          "NTSC: frame is 1 after exactly 59,605 ticks - 131 x 227 + 131 x 228 CCK, a "
          "total independent of H-1's phase because 262 is even");
    CHECK(timing.vpos == 0u, "NTSC: vpos returns to 0 at the frame boundary");
    CHECK(timing.hpos == 0u, "NTSC: hpos is 0 at the frame boundary");
    CHECK(timing.cck == 59605u, "NTSC: cck is 59,605 - the clock never wraps at a frame");
}

static void test_lines_per_frame_query(void)
{
    am_timing_t pal = {0};
    am_timing_t ntsc = {0};
    uint16_t lines = 0u;

    printf("test_lines_per_frame_query\n");
    am_timing_init(&pal, AM_TIMING_STANDARD_PAL);
    am_timing_init(&ntsc, AM_TIMING_STANDARD_NTSC);

    CHECK(am_timing_lines_per_frame(&pal, &lines) == AM_OK && lines == 312u,
          "PAL has 312 vertical positions per non-interlaced frame");
    CHECK(am_timing_lines_per_frame(&ntsc, &lines) == AM_OK && lines == 262u,
          "NTSC has 262 vertical positions per non-interlaced frame");
}

/* --- Multi-frame determinism --------------------------------------------- */

static void test_multi_frame_determinism(void)
{
    am_timing_t pal_a = {0};
    am_timing_t pal_b = {0};
    am_timing_t ntsc_a = {0};
    am_timing_t ntsc_b = {0};
    uint32_t expected_frame = 0u;
    uint16_t expected_vpos = 0u;
    uint16_t expected_hpos = 0u;

    printf("test_multi_frame_determinism\n");

    am_timing_init(&pal_a, AM_TIMING_STANDARD_PAL);
    am_timing_init(&pal_b, AM_TIMING_STANDARD_PAL);
    CHECK(tick_n(&pal_a, 150000u) && tick_n(&pal_b, 150000u),
          "PAL: 150,000 ticks on each of two independent clocks all return AM_OK");
    CHECK(memcmp(&pal_a, &pal_b, sizeof(pal_a)) == 0,
          "PAL: two independently ticked clocks are byte-for-byte identical after "
          "150,000 CCK");
    CHECK(pal_a.cck == 150000u, "PAL: cck is exactly the number of ticks taken");
    expected_position(AM_TIMING_STANDARD_PAL, 150000u, &expected_frame, &expected_vpos,
                      &expected_hpos);
    CHECK(expected_frame == 2u,
          "PAL: 150,000 CCK spans two whole frames (cross-check derivation)");
    CHECK(pal_a.frame == expected_frame,
          "PAL: frame matches the closed-form derivation from the per-frame total");
    CHECK(pal_a.vpos == expected_vpos && pal_a.hpos == expected_hpos,
          "PAL: the residual vpos/hpos match the closed-form derivation from the "
          "per-frame total and the 227-CCK line length");

    am_timing_init(&ntsc_a, AM_TIMING_STANDARD_NTSC);
    am_timing_init(&ntsc_b, AM_TIMING_STANDARD_NTSC);
    CHECK(tick_n(&ntsc_a, 150000u) && tick_n(&ntsc_b, 150000u),
          "NTSC: 150,000 ticks on each of two independent clocks all return AM_OK");
    CHECK(memcmp(&ntsc_a, &ntsc_b, sizeof(ntsc_a)) == 0,
          "NTSC: two independently ticked clocks are byte-for-byte identical after "
          "150,000 CCK");
    CHECK(ntsc_a.cck == 150000u, "NTSC: cck is exactly the number of ticks taken");
    expected_position(AM_TIMING_STANDARD_NTSC, 150000u, &expected_frame, &expected_vpos,
                      &expected_hpos);
    CHECK(expected_frame == 2u,
          "NTSC: 150,000 CCK spans two whole frames (cross-check derivation)");
    CHECK(ntsc_a.frame == expected_frame,
          "NTSC: frame matches the closed-form derivation from the per-frame total");
    CHECK(ntsc_a.vpos == expected_vpos && ntsc_a.hpos == expected_hpos,
          "NTSC: the residual vpos/hpos match the closed-form derivation from the "
          "per-frame total and the alternating line lengths (H-1)");
}

/* --- Documentation constants (guarded against silent edits, Sec 7.2) ----- */

static void test_documentation_constants(void)
{
    printf("test_documentation_constants\n");

    CHECK(AM_TIMING_CCK_HZ_PAL == 3546895u,
          "AM_TIMING_CCK_HZ_PAL is 3,546,895 Hz");
    CHECK(AM_TIMING_CCK_HZ_NTSC == 3579545u,
          "AM_TIMING_CCK_HZ_NTSC is 3,579,545 Hz");
    CHECK(AM_TIMING_CPU_CLOCKS_PER_CCK == 2u,
          "the 68000 clock is exactly 2 x CCK (AHRM: \"processor is twice this\")");
    CHECK(AM_TIMING_LINE_CCK_SHORT == 227u, "a short line is 227 CCK");
    CHECK(AM_TIMING_LINE_CCK_LONG == 228u, "a long line is 228 CCK");
    CHECK(AM_TIMING_LINES_PER_FRAME_PAL == 312u, "PAL has 312 lines per frame");
    CHECK(AM_TIMING_LINES_PER_FRAME_NTSC == 262u, "NTSC has 262 lines per frame");
    CHECK(AM_TIMING_CCK_PER_FRAME_PAL == 312u * 227u,
          "AM_TIMING_CCK_PER_FRAME_PAL is exactly 312 x 227");
    CHECK(AM_TIMING_CCK_PER_FRAME_NTSC == 131u * 227u + 131u * 228u,
          "AM_TIMING_CCK_PER_FRAME_NTSC is exactly 131 x 227 + 131 x 228");
    CHECK(AM_MACHINE_VIDEO_STANDARD == AM_TIMING_STANDARD_PAL,
          "AM_MACHINE_VIDEO_STANDARD is PAL - the provisional reference configuration "
          "(ADR-0013 Decision 4)");
}

/* --- Machine integration ------------------------------------------------- */
/* DECLARED FRAGILITY (C7): see this file's header - the exact-CCK-per-step
 * assertions below encode ADR-0013 Decision 2 clause (i) and are expected to
 * be revised by R0327. */

static void test_machine_init_selects_the_video_standard(void)
{
    am_machine_t m = {0};

    printf("test_machine_init_selects_the_video_standard\n");
    CHECK(am_machine_init(&m) == AM_OK, "am_machine_init returns AM_OK");
    CHECK(m.timing.initialized == 1, "the machine's timing subsystem is initialized");
    CHECK(m.timing.standard == AM_MACHINE_VIDEO_STANDARD,
          "am_machine_init passes AM_MACHINE_VIDEO_STANDARD to the clock");
    CHECK(m.timing.cck == 0u && m.timing.hpos == 0u && m.timing.vpos == 0u
          && m.timing.frame == 0u,
          "a freshly initialized machine sits at the origin of machine time");
}

static void test_machine_step_is_one_cck(void)
{
    am_machine_t m = {0};
    am_cpu_t cpu_before;
    am_memory_t memory_before;
    am_chipset_t chipset_before;
    int i;
    int every_step_ok = 1;
    int every_step_advanced_by_one = 1;

    printf("test_machine_step_is_one_cck\n");
    am_machine_init(&m);
    memcpy(&cpu_before, &m.cpu, sizeof(cpu_before));
    memcpy(&memory_before, &m.memory, sizeof(memory_before));
    memcpy(&chipset_before, &m.chipset, sizeof(chipset_before));

    CHECK(am_machine_step(&m) == AM_OK, "the first step returns AM_OK");
    CHECK(m.timing.cck == 1u,
          "one am_machine_step is exactly one CCK (ADR-0013 Decision 2, clause (i): "
          "the CPU is not yet driven by the step)");

    for (i = 1; i < 100; i++) {
        uint64_t before = m.timing.cck;
        if (am_machine_step(&m) != AM_OK) {
            every_step_ok = 0;
        }
        if (m.timing.cck != before + 1u) {
            every_step_advanced_by_one = 0;
        }
    }
    CHECK(every_step_ok, "100 steps all return AM_OK");
    CHECK(every_step_advanced_by_one, "every step advances cck by exactly 1");
    CHECK(m.timing.cck == 100u, "cck is 100 after 100 steps");
    CHECK(m.timing.hpos == 100u && m.timing.vpos == 0u && m.timing.frame == 0u,
          "100 steps of a PAL machine leave the beam on slot 100 of line 0 of frame 0");

    CHECK(memcmp(&cpu_before, &m.cpu, sizeof(cpu_before)) == 0,
          "stepping the machine leaves the CPU byte-for-byte unchanged (no CPU "
          "participation in the step in this Release)");
    CHECK(memcmp(&memory_before, &m.memory, sizeof(memory_before)) == 0,
          "stepping the machine leaves Memory byte-for-byte unchanged");
    CHECK(memcmp(&chipset_before, &m.chipset, sizeof(chipset_before)) == 0,
          "stepping the machine leaves the chipset byte-for-byte unchanged");
}

static void test_machine_reset_returns_time_to_the_origin(void)
{
    am_machine_t m = {0};
    int i;

    printf("test_machine_reset_returns_time_to_the_origin\n");
    am_machine_init(&m);
    for (i = 0; i < 500; i++) {
        am_machine_step(&m);
    }
    CHECK(m.timing.cck == 500u, "cck is 500 after 500 steps");

    CHECK(am_machine_reset(&m) == AM_OK, "am_machine_reset returns AM_OK");
    CHECK(m.timing.cck == 0u && m.timing.hpos == 0u && m.timing.vpos == 0u
          && m.timing.frame == 0u,
          "am_machine_reset returns machine time to its origin");
    CHECK(m.timing.standard == AM_MACHINE_VIDEO_STANDARD,
          "am_machine_reset preserves the video standard");
}

/*
 * R0325's Observable Result (Release Document Sec 10), asserted rather
 * than argued. Also a C7-declared assertion: it fixes an exact CCK
 * count per am_machine_step and R0327 will revise it.
 */
static void test_machine_runs_one_pal_frame(void)
{
    am_machine_t m = {0};
    uint32_t i;
    int every_step_ok = 1;

    printf("test_machine_runs_one_pal_frame\n");
    am_machine_init(&m);
    am_machine_reset(&m);

    for (i = 0u; i < AM_TIMING_CCK_PER_FRAME_PAL; i++) {
        if (am_machine_step(&m) != AM_OK) {
            every_step_ok = 0;
        }
    }

    CHECK(every_step_ok, "70,824 machine steps all return AM_OK");
    CHECK(m.timing.cck == 70824u, "cck is 70,824 after 70,824 steps");
    CHECK(m.timing.frame == 1u,
          "frame is 1 - the machine has measured exactly one historical PAL frame "
          "of Amiga time");
    CHECK(m.timing.vpos == 0u, "vpos is back at the top of the frame");
    CHECK(m.timing.hpos == 0u, "hpos is back at the start of the line");
}

static void test_machine_stepping_is_deterministic(void)
{
    am_machine_t a = {0};
    am_machine_t b = {0};
    int i;

    printf("test_machine_stepping_is_deterministic\n");
    am_machine_init(&a);
    am_machine_init(&b);
    for (i = 0; i < 1000; i++) {
        am_machine_step(&a);
        am_machine_step(&b);
    }

    CHECK(memcmp(&a, &b, sizeof(a)) == 0,
          "two independently stepped machines are byte-for-byte identical after 1,000 steps");
    CHECK(a.timing.cck == 1000u,
          "1,000 steps are 1,000 CCK of machine time (ADR-0013 Decision 2, clause (i))");
}

int main(void)
{
    printf("=== Aminds R0325 Machine Timing - Master Clock verification ===\n\n");

    test_init_argument_validation();
    test_init_state_for_both_standards();
    test_null_arguments_are_rejected();
    test_uninitialized_use_is_rejected();
    test_reset_semantics_and_idempotence();

    test_pal_line_boundary();
    test_pal_line_length_is_constant();
    test_pal_frame_boundary();

    test_ntsc_line_alternation();
    test_ntsc_line_length_query();
    test_ntsc_frame_boundary();
    test_lines_per_frame_query();

    test_multi_frame_determinism();
    test_documentation_constants();

    test_machine_init_selects_the_video_standard();
    test_machine_step_is_one_cck();
    test_machine_reset_returns_time_to_the_origin();
    test_machine_runs_one_pal_frame();
    test_machine_stepping_is_deterministic();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
