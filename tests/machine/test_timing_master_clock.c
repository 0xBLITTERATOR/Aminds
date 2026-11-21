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
 * R0325 adopted the convention "line 0 is short", isolated in one
 * function, and every check below whose outcome depends on that phase
 * names H-1 explicitly in its message.
 *
 * R0431 (ADR-0040) CHANGES THE CARRIER AND NOT THE PHASE, so every
 * assertion in this file is unchanged and every message that named the
 * MECHANISM is corrected. The alternation is now a FREE-RUNNING LINE
 * FLOP toggled at each line wrap and reset to 0, not a test of vpos's
 * parity: node004D's four-field pattern is reproducible only by a flop
 * (finding F-IL3). Under LACE = 0 - which is every clock in this file,
 * all of them bare am_timing_t instances with no chipset to write
 * BPLCON0 - the two are INDISTINGUISHABLE, because 262 is even and a
 * flop toggled once per line returns to its reset value at every field
 * boundary. So the outcomes below are exactly R0325's; only their
 * stated cause is corrected, and H-1's phase stays open under its own
 * trigger.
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
 * R0352 UPDATE - THE FORETOLD REVISION, AND ONE MORE BESIDE IT. The
 * Release that implemented clause (iii) is R0352, not R0327 (the
 * bus-wiring Release was renumbered; ADR-0013's editorial note carries
 * the mapping). Three of this file's machine-integration tests are
 * revised here, and the causes are DISTINCT and separately disclosed -
 * conflating them would put a false cause in the record:
 *
 *   (a) C7's own foretold cause, exactly as declared above:
 *       test_machine_step_is_one_cck and test_machine_runs_one_pal_frame
 *       fixed an exact CCK count per step. A step is now one
 *       INSTRUCTION, so those counts are rewritten in terms of what an
 *       instruction costs. Recorded expectation, not regression.
 *   (b) ADR-0015 Decision 8, which C7 did NOT foresee:
 *       test_machine_stepping_is_deterministic compared two machines
 *       with a cross-instance whole-struct memcmp. am_machine_t now
 *       contains wiring pointers, which differ between instances by
 *       construction, so the determinism property is asserted as STATE
 *       EQUALITY with the wiring asserted separately.
 *   (c) ADR-0015 Decision 9, a revision OUTSIDE the per-step
 *       declaration's scope and disclosed on its own account:
 *       am_machine_reset no longer ends at cck 0. It charges Table
 *       8-14's RESET row, 40(6/0), and ends at cck 20. The test that
 *       asserted the origin is rewritten - not replaced - to assert the
 *       documented reset cost, following R0345's precedent for a frozen
 *       test whose subject survives in a new form.
 *
 * These tests were written BEFORE the implementation existed (Manifest
 * Sec 5.1/5.5), against
 * releases/R0325_Machine_Timing_Master_Clock/specs/validation_strategy.md.
 *
 * NOT covered here, deliberately and by R0325's own explicit scope
 * boundary: any CPU, DMA, Copper, blitter or display participation in
 * the step; instruction timing data; the bus path, arbiter or wait
 * states; interrupt polling and the STOP state; interlace / long fields
 * (LOF - R0431's own suite, tests/machine/test_interlace_timing.c) and
 * the VHPOSR encoding; wrap behaviour of cck or frame (none
 * is specified, so none is tested); and any relationship between
 * machine time and host wall-clock time.
 */
#include "aminds/am_timing.h"
#include "aminds/am_machine.h"
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* R0518 (ADR-0066 R-DN2): the Denise image is replayed from the line record,
 * so a read of it from outside the model goes through the test-only
 * continuation first - the discipline R0446's sync had, one level down. */
static const am_denise_t *den(am_machine_t *m)
{
    (void)am_machine_denise_continue(m);
    return &m->denise;
}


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
 * NTSC branch derives the line length from vpos's PARITY (even short,
 * odd long) and KEEPS DOING SO SINCE R0431, which is the point: the
 * implementation now carries H-1's phase in a free-running flop, this
 * oracle still computes it from the parity, and their continued
 * agreement under LACE = 0 IS finding F-IL3's indistinguishability
 * claim - checked by an oracle written before the claim existed
 * (ADR-0040 obligation 1). The frame TOTAL is independent of the phase
 * either way (262 is even, so 131 lines of each length).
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

/*
 * The state-equality helper (R0352, ADR-0015 Decision 8 - revision
 * cause (b) in this file's header). Compares everything machine
 * execution can change, excluding the wiring pointers, whose topology
 * machine_wiring_is_sound asserts separately so that the exclusion
 * rests on a checked fact rather than an exemption.
 */
static int machine_state_equal(const am_machine_t *a, const am_machine_t *b)
{
    if (a->initialized != b->initialized) {
        return 0;
    }
    if (memcmp(&a->cpu, &b->cpu, sizeof(a->cpu)) != 0) {
        return 0;
    }
    if (a->memory.initialized != b->memory.initialized) {
        return 0;
    }
    if (a->memory.overlay != b->memory.overlay) {
        return 0; /* R0357: the overlay is owned decode STATE, not wiring */
    }
    /* R0355 (ADR-0016): the interim store became the historical map's
     * two storage windows - state equality compares both. */
    if (memcmp(a->memory.chip, b->memory.chip, sizeof(a->memory.chip)) != 0) {
        return 0;
    }
    if (memcmp(a->memory.rom, b->memory.rom, sizeof(a->memory.rom)) != 0) {
        return 0;
    }
    if (memcmp(a->memory.slow, b->memory.slow, sizeof(a->memory.slow)) != 0) {
        return 0; /* R0358: the third storage window */
    }
    if (memcmp(&a->timing, &b->timing, sizeof(a->timing)) != 0) {
        return 0;
    }
    if (!(am_chipset_state_equal(&a->chipset, &b->chipset) && am_paula_state_equal(&a->paula, &b->paula) /* R0519 (ADR-0067 R-PA2) */)) {
        return 0;
    }
    if (a->bus.initialized != b->bus.initialized) {
        return 0;
    }
    if (a->bus.cpu_word_cycles != b->bus.cpu_word_cycles) {
        return 0;
    }
    if (a->bus.cycle_cck_debt != b->bus.cycle_cck_debt) {
        return 0;
    }
    if (a->bus.external_ipl != b->bus.external_ipl) {
        return 0; /* R0407 (ADR-0023 D4): the expansion connector's raw
                   * drive. The bus is compared FIELD BY FIELD, so unlike
                   * the memcmp'd chipset it is covered NOWHERE until it
                   * is named here - in every one of these helpers. R0407
                   * wrote "all five"; there were seven by R0408 and are
                   * EIGHT with R0409's own suite, so the count is
                   * replaced by the predicate the ADR states it with
                   * (ADR-0025 Consequences: by predicate, not by count). */
    }
    if (a->bus.cpu_req_cck != b->bus.cpu_req_cck || a->bus.cpu_req_end != b->bus.cpu_req_end) {
        return 0; /* R0563 (ADR-0023 Amendment A2, G2 C-3): the 68000's sample point - the last bus cycle's request
                   * CCK and the step-end stamp - named here because the bus is compared field by field (R0407's
                   * predicate rule: every file that compares external_ipl compares these too). */
    }
    return 1;
}

static int machine_wiring_is_sound(const am_machine_t *m)
{
    return m->memory.bus == &m->bus
        /* R0406 (ADR-0022 D3): memory's second wiring pointer, named in
         * the ADR's Consequences so every one of these helpers learns it
         * together. (R0406 wrote "all four" and there were five even
         * then; R0409, which adds the third pointer below, corrects the
         * count to the obligation it was always standing in for.)
         * Wiring, not state - the equality helper above still excludes
         * memory's pointers and this is the checked fact that licenses
         * the exclusion. */
        && m->memory.chipset == &m->chipset
        /* R0409 (ADR-0025 Consequences): memory's THIRD wiring pointer,
         * and the obligation is stated by PREDICATE - every file
         * defining this helper learns it, all eight of them. Asserted as
         * pointer IDENTITY rather than non-NULL: the hazard is not an
         * absent clock but a DIFFERENT one, diverging from the clock the
         * bus arbitrated on. */
        && m->memory.timing == &m->timing
        && m->bus.timing == &m->timing
        && m->bus.chipset == &m->chipset
        && m->bus.initialized == 1
        /* [R0563 / ADR-0023 Amendment A3 (RATIFIED by Francesco 2026-11-21, "ratifico, tutte a (Recommended)"), D-A3.3, G2 C-2:
         * the chipset's wiring pointer to Master Machine Time, read by the register-write note, asserted as pointer
         * IDENTITY (ADR-0025 Consequences' form): the hazard is a divergent clock, not an absent one. Thirteen files define
         * this helper at R0563 (grep; R0409's "all eight of them" was its own count), each amended where it lives.] */
        && m->chipset.ipl_clock_src == &m->timing;
}

/*
 * Prepares a composed machine whose reset vectors and program are
 * seeded through the UNTIMED storage path, so that the preparation
 * itself costs no machine time (ADR-0015 Decision 3). The program is a
 * run of NOPs: Table 8-12's 4(1/0), one word bus cycle, so each step
 * from an even slot costs exactly 2 CCK and leaves the next boundary
 * even again.
 *
 * `nop_count` must fit: the interim backing store is 1,024 bytes and
 * the program starts at 0x100, so AT MOST 384 NOPs can be seeded, and a
 * run of steps must stop before pc reaches the end of the store or the
 * opcode fetch is legitimately rejected as out of range. (A
 * test-authoring bug caught by this file's own first R0352 run asked
 * for 512 - the surplus writes were rejected, the surplus NOPs were
 * never there, and the run ran off the end at step 384. Recorded rather
 * than silently corrected.)
 */
#define R0352_PROGRAM_BASE 0x00000100u
#define R0352_INITIAL_SSP  0x00000300u
#define R0352_RESET_CCK    20u

static void seed_nop_machine(am_machine_t *m, uint32_t nop_count)
{
    unsigned char vector_image[8];
    uint32_t i;

    am_machine_init(m);
    /* R0357 (ADR-0016 U4/C3): the vector pair moves into a synthetic
     * ROM image - the composed reset reads it through the overlay, and
     * the helper performs the software dismissal afterwards so the
     * chip-seeded NOP program is visible (disclosed bypass of the
     * future CIA write path). */
    vector_image[0] = (unsigned char)(R0352_INITIAL_SSP >> 24);
    vector_image[1] = (unsigned char)((R0352_INITIAL_SSP >> 16) & 0xFFu);
    vector_image[2] = (unsigned char)((R0352_INITIAL_SSP >> 8) & 0xFFu);
    vector_image[3] = (unsigned char)(R0352_INITIAL_SSP & 0xFFu);
    vector_image[4] = (unsigned char)(R0352_PROGRAM_BASE >> 24);
    vector_image[5] = (unsigned char)((R0352_PROGRAM_BASE >> 16) & 0xFFu);
    vector_image[6] = (unsigned char)((R0352_PROGRAM_BASE >> 8) & 0xFFu);
    vector_image[7] = (unsigned char)(R0352_PROGRAM_BASE & 0xFFu);
    am_memory_load_rom(&m->memory, vector_image, 8u);
    for (i = 0u; i < nop_count; i++) {
        am_memory_storage_write16(&m->memory, R0352_PROGRAM_BASE + (i * 2u),
                                  AM_CPU_OPCODE_NOP);
    }
    am_machine_reset(m);
    am_memory_set_overlay(&m->memory, 0); /* R0357: the dismissal half of the pair */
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

/* --- Tick semantics, NTSC (H-1's phase, carried by R0431's line flop) ---- */

static void test_ntsc_line_alternation(void)
{
    am_timing_t timing = {0};

    printf("test_ntsc_line_alternation\n");
    am_timing_init(&timing, AM_TIMING_STANDARD_NTSC);

    CHECK(tick_n(&timing, 227u), "NTSC: 227 ticks all return AM_OK");
    CHECK(timing.vpos == 1u && timing.hpos == 0u,
          "NTSC: line 0 is 227 CCK long (short) - the line flop resets to 0, which is "
          "H-1's phase (C-IL4)");

    CHECK(tick_n(&timing, 227u), "NTSC: 227 further ticks all return AM_OK");
    CHECK(timing.vpos == 1u && timing.hpos == 227u,
          "NTSC: line 1 has not ended after 227 CCK - slot index 227 exists on it, because "
          "the line flop toggled at line 0's wrap and line 1 is therefore the long "
          "(228 CCK) one");

    CHECK(am_timing_tick(&timing) == AM_OK, "NTSC: the 455th tick returns AM_OK");
    CHECK(timing.vpos == 2u && timing.hpos == 0u,
          "NTSC: line 1 ends after 228 CCK (the flop is set on it; H-1's phase, one "
          "line on)");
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
          "NTSC line 0 is 227 CCK (the flop at its reset value - H-1's phase)");
    tick_n(&timing, 227u);
    CHECK(timing.vpos == 1u && am_timing_line_length(&timing, &length) == AM_OK
          && length == 228u,
          "NTSC line 1 is 228 CCK (the flop toggled once)");
    tick_n(&timing, 228u);
    CHECK(timing.vpos == 2u && am_timing_line_length(&timing, &length) == AM_OK
          && length == 227u,
          "NTSC line 2 is 227 CCK (the flop toggled twice, back to its reset value)");
    tick_n(&timing, 129u * 455u + 227u);
    CHECK(timing.vpos == 261u && am_timing_line_length(&timing, &length) == AM_OK
          && length == 228u,
          "NTSC line 261, the last line of the frame, is 228 CCK - the flop has "
          "toggled 261 times and is set. With LACE = 1 this is the line node004D's "
          "four-field pattern speaks about, and R0431's own suite asserts it there");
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
          "NTSC: hpos is 227 - not 226 - one CCK before the frame boundary, because "
          "the line flop is set on line 261, which is therefore 228 CCK long; this is "
          "the one place in this file where H-1's phase is load-bearing, and R0431 "
          "changed the carrier of that phase without changing the phase");

    CHECK(am_timing_tick(&timing) == AM_OK, "NTSC: the 59,605th tick returns AM_OK");
    CHECK(timing.frame == 1u,
          "NTSC: frame is 1 after exactly 59,605 ticks - 131 x 227 + 131 x 228 CCK, a "
          "total independent of H-1's phase because 262 is even (and, since R0431, "
          "the SHORT field's total: a long NTSC field is 263 lines and is not a fixed "
          "CCK figure at all)");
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
          "PAL has 312 vertical positions per non-interlaced frame - since R0431 the "
          "SHORT field's count, and a long field is 313 (node004D)");
    CHECK(am_timing_lines_per_frame(&ntsc, &lines) == AM_OK && lines == 262u,
          "NTSC has 262 vertical positions per non-interlaced frame - since R0431 the "
          "SHORT field's count, and a long field is 263 (node004D)");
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
          "per-frame total and the alternating line lengths (H-1's phase, carried by "
          "the line flop since R0431 and reproduced here from the parity - the two "
          "agree under LACE = 0)");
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
    CHECK(AM_TIMING_LINES_PER_FRAME_PAL == 312u,
          "PAL has 312 lines per SHORT field (R0431 re-documented the constant; the "
          "value is R0325's)");
    CHECK(AM_TIMING_LINES_PER_FRAME_NTSC == 262u,
          "NTSC has 262 lines per SHORT field (likewise)");
    CHECK(AM_TIMING_CCK_PER_FRAME_PAL == 312u * 227u,
          "AM_TIMING_CCK_PER_FRAME_PAL is exactly 312 x 227");
    CHECK(AM_TIMING_CCK_PER_FRAME_NTSC == 131u * 227u + 131u * 228u,
          "AM_TIMING_CCK_PER_FRAME_NTSC is exactly 131 x 227 + 131 x 228");
    /* R0394: the compile-time macro is gone, absorbed by the profile
     * mechanism (ADR-0020). The reference configuration is now a named
     * profile, and this asserts the same fact about it. */
    CHECK(am_machine_profile_a500_pal.video_standard == AM_TIMING_STANDARD_PAL,
          "the reference profile is PAL - Francesco's confirmed A500 baseline "
          "(ADR-0013 Decision 4, ADR-0020 Decision 4)");
    CHECK(am_machine_profile_a500_ntsc.video_standard == AM_TIMING_STANDARD_NTSC,
          "and an NTSC profile ships too, because the clock implements both and a "
          "mechanism with one profile proves nothing (ADR-0020 Decision 3)");
}

/* --- Machine integration ------------------------------------------------- */
/* DECLARED FRAGILITY (C7): see this file's header - the exact-CCK-per-step
 * assertions below encode ADR-0013 Decision 2 clause (i) and are expected to
 * be revised by R0327. */

/*
 * R0394 / ADR-0020 - THE CAPABILITY THE PROFILE MECHANISM ADDS.
 *
 * am_timing_t has implemented and tested BOTH standards since R0325,
 * but no COMPOSED machine could be NTSC: am_machine_init hard-coded
 * PAL. So the NTSC path was exercised only at the clock's own unit
 * boundary, never through the parts that consume it. Agnus will
 * consume it.
 *
 * This is the test that could not be written before.
 */
static void test_an_ntsc_machine_composes_end_to_end(void)
{
    am_machine_t pal = {0};
    am_machine_t ntsc = {0};
    uint16_t pal_lines = 0u;

    printf("test_an_ntsc_machine_composes_end_to_end\n");
    /* R0518 (ADR-0066, ratified 2026-10-03): the new machine is PAL only -
     * Denise's line record is sized and stamped for the 227-clock PAL line -
     * so the NTSC profile is REFUSED at composition, not composed. R0394's
     * end-to-end NTSC composition remains validated on the Frozen Reference
     * (reference/), where this function's previous body still runs. */
    CHECK(am_machine_init_with_profile(&ntsc, &am_machine_profile_a500_ntsc) == AM_ERROR_INVALID_ARGUMENT,
          "*** an NTSC machine is REFUSED by the new machine (ADR-0066: PAL only)");
    CHECK(ntsc.initialized == 0 && ntsc.profile == NULL,
          "and the refused machine is left uncomposed - it does not know a profile");

    CHECK(am_machine_init(&pal) == AM_OK, "a reference machine composes alongside it");
    CHECK(pal.timing.standard == AM_TIMING_STANDARD_PAL,
          "*** and it is PAL - the only standard the new machine composes");
    CHECK(am_timing_lines_per_frame(&pal.timing, &pal_lines) == AM_OK && pal_lines == 312u,
          "and the composed machine answers for its own frame geometry: 312 lines");
}

/*
 * R0394 - a machine composed from no profile is REFUSED, not defaulted.
 * It would have no answer to give when the chipset asks what it is.
 */
static void test_a_null_profile_is_refused(void)
{
    am_machine_t m = {0};

    printf("test_a_null_profile_is_refused\n");
    CHECK(am_machine_init_with_profile(&m, NULL) == AM_ERROR_INVALID_ARGUMENT,
          "*** a NULL profile is an invalid argument, never a silent default to PAL");
    CHECK(m.initialized == 0 && m.profile == NULL,
          "and the machine is left untouched by the refusal");
}

/*
 * R0398 - THE MUTANT THAT SURVIVED.
 *
 * ADR-0020's independent Gate 2 review mutation-tested the release and
 * found four wrong implementations killed and one alive: moving
 * `machine->profile = profile` from AFTER the last fallible step to
 * immediately after the `initialized` guard passed every machine test
 * in the suite. The source comment asserts "a machine that failed to
 * compose must not look like one that knows what it is"; nothing
 * checked it (finding F-7).
 *
 * Nothing checked it because until R0394 there was nothing to check:
 * every subsystem init inside am_machine_init could fail only on NULL
 * (impossible - every argument is &machine->x) or on a precondition the
 * sequence guarantees. A caller-supplied profile reaches
 * am_timing_init's range check, which makes partial composition
 * reachable for the first time (finding F-8).
 *
 * So this one test closes both: it exercises the new failure surface
 * and asserts the ordering invariant that surface makes observable.
 */
static void test_a_bad_profile_leaves_no_machine_that_knows_what_it_is(void)
{
    am_machine_t m = {0};
    static const am_machine_profile_t nonsense = { (am_timing_standard_t)42 };

    printf("test_a_bad_profile_leaves_no_machine_that_knows_what_it_is\n");
    CHECK(am_machine_init_with_profile(&m, &nonsense) == AM_ERROR_INVALID_ARGUMENT,
          "a profile carrying an out-of-range video standard is refused - the "
          "clock's own range check, reached for the first time by R0394");
    CHECK(m.initialized == 0,
          "the machine is not initialized");
    CHECK(m.profile == NULL,
          "*** and it does NOT record the profile that failed it. This is the "
          "assertion the surviving mutant M4 would break: recording the profile "
          "before the last fallible step leaves a half-composed machine claiming "
          "to know what it is");
    CHECK(am_machine_step(&m) == AM_ERROR_NOT_INITIALIZED
          && am_machine_reset(&m) == AM_ERROR_NOT_INITIALIZED,
          "the half-composed machine is inert - step and reset both refuse it");
    CHECK(am_machine_init(&m) == AM_OK && m.profile == &am_machine_profile_a500_pal,
          "*** and it is RECOVERABLE: a retry with a valid profile composes "
          "normally, so a rejected profile poisons nothing");
}

static void test_a_null_machine_is_refused(void)
{
    printf("test_a_null_machine_is_refused\n");
    CHECK(am_machine_init_with_profile(NULL, &am_machine_profile_a500_pal)
              == AM_ERROR_INVALID_ARGUMENT,
          "a NULL machine is an invalid argument on the profile entry point too");
}

static void test_machine_init_selects_the_video_standard(void)
{
    am_machine_t m = {0};

    printf("test_machine_init_selects_the_video_standard\n");
    CHECK(am_machine_init(&m) == AM_OK, "am_machine_init returns AM_OK");
    CHECK(m.timing.initialized == 1, "the machine's timing subsystem is initialized");
    CHECK(m.timing.standard == am_machine_profile_a500_pal.video_standard,
          "am_machine_init passes the reference profile's standard to the clock");
    CHECK(m.profile == &am_machine_profile_a500_pal,
          "*** and the composed machine records WHICH profile built it, by pointer "
          "- so the chipset can ask instead of reaching for a macro");
    CHECK(m.timing.cck == 0u && m.timing.hpos == 0u && m.timing.vpos == 0u
          && m.timing.frame == 0u,
          "a freshly initialized machine sits at the origin of machine time");
}

/*
 * R0352 REVISION, cause (a) - C7's own foretold one. R0325 asserted
 * "one am_machine_step is exactly one CCK". A step is now one
 * INSTRUCTION (clause (iii)), so the assertion is rewritten in terms of
 * what an instruction costs: NOP is Table 8-12's 4(1/0) - one word bus
 * cycle and a zero remainder - so from an even, CPU-eligible slot a NOP
 * step is exactly 2 CCK, and consecutive word cycles run at full speed
 * on alternate slots (F-6). The function is renamed to say what it now
 * asserts; R0345's precedent for rewriting rather than replacing a
 * frozen test.
 */
static void test_machine_step_is_one_instruction(void)
{
    am_machine_t m = {0};
    am_memory_t memory_before;
    am_chipset_t chipset_before;
    int i;
    int every_step_ok = 1;
    int every_step_advanced_by_two = 1;

    printf("test_machine_step_is_one_instruction\n");
    seed_nop_machine(&m, 100u);
    memcpy(&memory_before, &m.memory, sizeof(memory_before));
    memcpy(&chipset_before, &m.chipset, sizeof(chipset_before));

    CHECK(am_machine_step(&m) == AM_OK, "the first step returns AM_OK");
    CHECK(m.timing.cck == R0352_RESET_CCK + 2u,
          "one am_machine_step is one INSTRUCTION (ADR-0013 Decision 2, clause (iii)): a "
          "NOP from an even boundary costs exactly its documented 4 clocks = 2 CCK");

    for (i = 1; i < 100; i++) {
        uint64_t before = m.timing.cck;
        if (am_machine_step(&m) != AM_OK) {
            every_step_ok = 0;
        }
        if (m.timing.cck != before + 2u) {
            every_step_advanced_by_two = 0;
        }
    }
    CHECK(every_step_ok, "100 steps all return AM_OK");
    CHECK(every_step_advanced_by_two,
          "every NOP step advances cck by exactly 2 - no parity wait is ever incurred, "
          "because a 2-CCK instruction leaves the next boundary on an even slot too");
    CHECK(m.timing.cck == R0352_RESET_CCK + 200u,
          "cck is the reset cost plus 200 after 100 NOP steps");
    CHECK(m.timing.hpos == R0352_RESET_CCK + 200u && m.timing.vpos == 0u
          && m.timing.frame == 0u,
          "100 NOP steps of a PAL machine leave the beam on slot 220 of line 0 of frame 0");

    /* The CPU DID change - that is now the point of the step, and the
     * inverse of what R0325 asserted here. */
    CHECK(m.cpu.pc == R0352_PROGRAM_BASE + 200u,
          "the CPU really executed 100 instructions: pc advanced by 100 opcode words");
    CHECK(memcmp(&memory_before, &m.memory, sizeof(memory_before)) == 0,
          "stepping the machine leaves Memory byte-for-byte unchanged - NOP writes nothing, "
          "and a READ leaves the storage untouched however much machine time it costs");
    /*
     * R0427 (ADR-0037) - A CLAIM CORRECTION, AND A DEVIATION FROM THAT
     * RELEASE'S OWN BOUNDS, RECORDED HERE RATHER THAN APPLIED SILENTLY.
     *
     * This assertion used to memcmp the WHOLE chipset and say the
     * per-CCK participant hook is "a genuine no-op". That sentence was
     * true from R0325 to R0426 because every engine behind the hook is
     * GATED - by DMACON, by a window, by a state machine - and a NOP
     * step programs none of them. R0427 puts DENISE behind the same
     * hook, and Denise is gated by nothing: it emits one colour and one
     * planar code per hires pixel period, four per colour clock, for
     * every colour clock the machine ever runs. A machine displaying
     * black is still a machine displaying, which is exactly what
     * Manifest Sec 19.3 asks for.
     *
     * So the assertion is SPLIT rather than deleted, and neither half
     * is weaker than the whole was:
     *
     *   (a) everything the chipset held BEFORE R0427 is still
     *       byte-for-byte unchanged - the comparison runs over the
     *       struct's prefix, up to the first Denise field, which is
     *       every scalar of the CIAs, Paula, the beam, the fetch
     *       engine, the Copper, the sprites, audio, disk, the UART, the
     *       ports and the blitter;
     *   (b) Denise's own counter DID advance, by exactly the number of
     *       periods the elapsed colour clocks owe: 100 NOP steps are
     *       200 colour clocks at four periods each, on top of the
     *       eighty periods am_machine_reset's own twenty colour clocks
     *       emit (ADR-0037 D1).
     *
     * ADR-0037 D8 lists FIVE witness sites and calls its bounds
     * exhaustive; this is a SIXTH, and it is recorded as a deviation in
     * releases/R0427_Denise_Playfield/docs/gate3_implementation_notes.md
     * rather than folded in quietly. It could not be avoided by any
     * implementation choice: making den_tick idle when nothing is
     * programmed would invent a rule the corpus does not state AND
     * break D8's own obligation 11, which requires the first published
     * line to be 904 periods and den_units to be 80 after reset.
     */
    CHECK(memcmp(&chipset_before, &m.chipset,
                 offsetof(am_chipset_t, clxdat)) == 0 /* R0518: the Denise block left for am_denise_t; clxdat is now its first field */,
          "stepping the machine leaves every PRE-R0427 chipset field byte-for-byte "
          "unchanged - the per-CCK participant hook is a real call, and every engine "
          "behind it is gated by a register a NOP step never writes");
    /* R0446 (ADR-0054 D4): den_units is Denise pipeline state read
     * DIRECTLY, from outside the model, so the pending run is replayed
     * first. The sync is observationally neutral (D1), so what this
     * still asserts is what it always asserted - the count the elapsed
     * colour clocks owe. */
    (void)am_machine_denise_continue(&m);
    CHECK(den(&m)->den_units == 880u,
          "*** and the ONE participant that is gated by nothing did its work: Denise "
          "emitted 4 x 200 = 800 hires pixel periods over the 100 NOP steps' 200 "
          "colour clocks, on top of the 80 am_machine_reset itself emits. R0427 is "
          "where 'the chipset tick is a no-op for an unprogrammed machine' stops "
          "being true, because an unprogrammed machine still displays - black "
          "(ADR-0037 D1/D3)");
}

/*
 * R0352 REVISION, cause (c) - ADR-0015 Decision 9, OUTSIDE the C7
 * per-step declaration's scope and disclosed on its own account.
 *
 * R0325's test_machine_reset_returns_time_to_the_origin asserted
 * cck == 0 after am_machine_reset. That is no longer true, and the
 * reason is a decision rather than a drift: reset is a documented
 * MC68000 sequence with a documented cost - Table 8-14's RESET row,
 * 40(6/0) - and the machine now charges it. The clock is still returned
 * to the origin FIRST (am_timing_reset is unchanged, and its own tests
 * above still assert cck == 0 for it); what has changed is that the
 * machine then spends the 20 CCK the reset sequence takes.
 *
 * Rewritten, not replaced: the fact it fixed - "am_machine_reset puts
 * machine time in a known, documented place" - survives in its new
 * form, so the test survives with it under a name that says what it now
 * asserts (R0345's precedent).
 */
static void test_machine_reset_ends_at_the_documented_reset_cost(void)
{
    am_machine_t m = {0};
    int i;

    printf("test_machine_reset_ends_at_the_documented_reset_cost\n");
    seed_nop_machine(&m, 100u);
    for (i = 0; i < 50; i++) {
        am_machine_step(&m);
    }
    CHECK(m.timing.cck == R0352_RESET_CCK + 100u,
          "cck is the reset cost plus 100 after 50 NOP steps");

    CHECK(am_machine_reset(&m) == AM_OK, "am_machine_reset returns AM_OK");
    CHECK(m.timing.cck == R0352_RESET_CCK,
          "am_machine_reset ends at cck == 20 - the clock IS returned to the origin first, "
          "and the machine then charges Table 8-14's RESET row, 40(6/0) = 20 CCK "
          "(ADR-0015 Decision 9)");
    CHECK(m.timing.hpos == R0352_RESET_CCK && m.timing.vpos == 0u && m.timing.frame == 0u,
          "and leaves the beam on slot 20 of line 0 of frame 0 - an even, CPU-eligible slot");
    CHECK(m.timing.standard == am_machine_profile_a500_pal.video_standard,
          "am_machine_reset preserves the video standard");
    CHECK(m.cpu.pc == R0352_PROGRAM_BASE,
          "the reset really re-read its vectors through the timed path");
}

/*
 * R0325's Observable Result (Release Document Sec 10), asserted rather
 * than argued.
 *
 * R0352 REVISION, cause (a) - C7's foretold one. R0325 stepped 70,824
 * times and asserted cck == 70,824, one CCK per step. A step is now an
 * instruction, so the observable result is restated in the form it
 * actually has: the machine EXECUTES INSTRUCTIONS until one historical
 * PAL frame of Amiga time has elapsed. The frame boundary now falls
 * INSIDE a step - it is a property of the clock, not of the step - so
 * the overshoot is bounded rather than zero, and the bound is itself
 * asserted.
 *
 * The program is a BRA.B self-loop (displacement -2: target is
 * (pc + 2) - 2 = pc), the smallest bounded program that runs forever.
 * BRA is Table 8-9's 10(2/0) = 5 CCK, of which this model spends one
 * word cycle (the byte form carries its displacement inside the opcode
 * - X-P8), so a step costs 5 or 6 CCK depending on the parity it starts
 * on: 6 is the bound.
 */
static void test_machine_runs_one_pal_frame(void)
{
    am_machine_t m = {0};
    uint32_t steps = 0u;
    int every_step_ok = 1;

    printf("test_machine_runs_one_pal_frame\n");
    am_machine_init(&m);
    am_memory_storage_write32(&m.memory, 0x00000000u, R0352_INITIAL_SSP);
    am_memory_storage_write32(&m.memory, 0x00000004u, R0352_PROGRAM_BASE);
    am_memory_storage_write16(&m.memory, R0352_PROGRAM_BASE,
                              (uint16_t)(AM_CPU_OPCODE_BRA_MATCH | 0x00FEu));
    am_machine_reset(&m);

    while (m.timing.frame == 0u && steps < AM_TIMING_CCK_PER_FRAME_PAL) {
        if (am_machine_step(&m) != AM_OK) {
            every_step_ok = 0;
            break;
        }
        steps++;
    }

    CHECK(every_step_ok, "every machine step of a whole PAL frame returns AM_OK");
    CHECK(m.timing.frame == 1u,
          "frame is 1 - the machine has measured exactly one historical PAL frame "
          "of Amiga time, by executing instructions");
    CHECK(m.timing.cck >= (uint64_t)AM_TIMING_CCK_PER_FRAME_PAL,
          "cck has passed 70,824 - 312 lines x 227 CCK");
    CHECK(m.timing.cck < (uint64_t)AM_TIMING_CCK_PER_FRAME_PAL + 6u,
          "and has passed it by less than one instruction's charge: the frame boundary falls "
          "INSIDE a step, because it is a property of the clock and not of the step");
    CHECK(m.timing.vpos == 0u, "vpos is back at the top of the frame");
    CHECK((uint64_t)m.timing.hpos == m.timing.cck - (uint64_t)AM_TIMING_CCK_PER_FRAME_PAL,
          "hpos is exactly the overshoot past the frame boundary");
    CHECK(steps * 6u >= (uint32_t)AM_TIMING_CCK_PER_FRAME_PAL,
          "and a whole frame took FEWER steps than colour clocks - the direct consequence of "
          "a step no longer being one CCK");
}

/*
 * R0352 REVISION, TWO distinct causes at once, and they are recorded
 * separately because conflating them would put a false cause in the
 * record:
 *   - cause (b), ADR-0015 Decision 8: the cross-instance whole-struct
 *     memcmp becomes state equality, because am_machine_t now holds
 *     wiring pointers that differ between instances by construction.
 *     C7 did NOT foresee this one.
 *   - cause (a), C7's own: "1,000 steps are 1,000 CCK" fixed an exact
 *     CCK count per step.
 */
static void test_machine_stepping_is_deterministic(void)
{
    static am_machine_t a;
    static am_machine_t b;
    int i;
    int every_step_ok = 1;

    printf("test_machine_stepping_is_deterministic\n");
    seed_nop_machine(&a, 384u);
    seed_nop_machine(&b, 384u);
    for (i = 0; i < 300; i++) {
        if (am_machine_step(&a) != AM_OK || am_machine_step(&b) != AM_OK) {
            every_step_ok = 0;
        }
    }

    CHECK(every_step_ok, "300 steps on each of two independent machines all return AM_OK");
    CHECK(machine_state_equal(&a, &b),
          "two independently stepped machines are STATE-identical after 300 steps");
    CHECK(machine_wiring_is_sound(&a) && machine_wiring_is_sound(&b),
          "each machine's wiring is sound and points only into itself - the checked fact "
          "the state comparison's exclusion rests on");
    CHECK(a.memory.bus != b.memory.bus,
          "and the two machines' wiring pointers genuinely DIFFER - which is exactly why a "
          "cross-instance whole-struct memcmp can no longer be this assertion");
    /*
     * Derived, not recorded: 300 NOP steps are 300 x 2 = 600 CCK of
     * instruction time, PLUS exactly one parity-denial CCK for every
     * PAL line boundary the run crosses. A PAL line is 227 CCK - an ODD
     * number - so slot 226 is followed by slot 0 of the next line and
     * the even-slot grid RE-PHASES against absolute CCK (am_bus.h says
     * so in as many words: the parity is a property of hpos, never of
     * cck). Starting at cck 20 the run crosses the boundaries at cck 227
     * and cck 454, and no others: 600 + 2 = 602. The vpos check below is
     * the independent confirmation that it really was two.
     */
    CHECK(a.timing.cck == R0352_RESET_CCK + 602u && b.timing.cck == a.timing.cck,
          "300 NOP steps are 600 CCK of instruction time plus 2 CCK of parity wait - one "
          "per PAL line boundary crossed, because a 227-CCK line re-phases the even-slot "
          "grid (ADR-0013 Decision 2, clause (iii): bus waits included)");
    CHECK(a.timing.vpos == 2u,
          "and the run really did cross exactly two line boundaries - the independent "
          "cross-check on the 2 CCK of wait above");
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
    test_an_ntsc_machine_composes_end_to_end();
    test_a_null_profile_is_refused();
    test_a_bad_profile_leaves_no_machine_that_knows_what_it_is();
    test_a_null_machine_is_refused();
    test_machine_step_is_one_instruction();
    test_machine_reset_ends_at_the_documented_reset_cost();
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
