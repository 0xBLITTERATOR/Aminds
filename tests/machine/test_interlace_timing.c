/*
 * test_interlace_timing.c
 *
 * Host-Side Automated Validation for R0431 - Custom Chipset: INTERLACE
 * TIMING (LACE, the field flop LOF, the NTSC line flop). Same tiny,
 * dependency-free [PASS]/[FAIL] style as every other test file here.
 *
 * WRITTEN BEFORE THE IMPLEMENTATION (Manifest Sec 5.1 / 5.5), against
 * releases/R0431_Interlace_Timing/specs/interlace_timing_implementation.md,
 * which restates ADR-0040 D1-D6. Ten groups, one per ADR-0040 Gate 4
 * obligation 1-10, in the specification's own order (S-8). Obligation 11
 * - the frozen R0375 per-component measurement (ratification condition
 * C-R1) - is Gate 4's hand-off and is deliberately NOT attempted here:
 * its execution is bare-metal and Francesco's alone.
 *
 * WHAT IS UNDER TEST, in one paragraph. The master clock gains its
 * FIRST INPUT FROM A PARTICIPANT: BPLCON0 bit 2 (LACE), published by
 * the bus at step (0) of every colour clock and consulted by the clock
 * only at the field wrap. Two flops carry the consequences: `lof`, the
 * FIELD flop (1 = the long field, 313 PAL / 263 NTSC lines), which is
 * the bit VPOSR reports and which retires interpretation I-6's literal
 * 0; and `long_line`, the NTSC LINE flop, which replaces the `vpos & 1`
 * parity test because node004D's four-field pattern is reproducible
 * only by a FREE-RUNNING flop (F-IL3).
 *
 * THE ORACLES ARE THE MANUAL'S OWN:
 *   node004D  "There are alternating long and short lines, there are
 *             also long and short fields (interlace only). In NTSC, the
 *             fields are 262, then 263 lines and in PAL, 312, then 313
 *             lines." and the four-field pattern quoted in group 3.
 *   node0045  "VPOSR ... Read vertical most significant bit (and frame
 *             flop) ... LOF=Long frame (auto toggle control bit in
 *             BPLCON0)".
 *   node018A  "VPOSR: Bit 15 Long frame/short frame. 0=short frame".
 *   node015F  Table 7-5: V8 "Allows PAL line counts (313) to appear in
 *             PAL versions of the Amiga."
 *   node0069 / node0092  "Bit 2 - LACE (interlace enable)".
 *   node02CD  hires_playfield.asm - Commodore's own LOF protocol, run
 *             here on the model's own 68000 (group 5).
 *   node005C  the Copper across fields, quoted in group 9.
 *   node0085  Table 3-13 (the interlaced pair sums to 525 / 625).
 * Findings F-IL1..F-IL9 and conventions C-IL1..C-IL5 are defined in
 * releases/R0431_Interlace_Timing/docs/research_gate0.md.
 *
 * WHAT IS DELIBERATELY NOT ASSERTED:
 *   - THE HALF-LINE VSYNC OFFSET (F-IL4). It is a sync-shape fact and
 *     this model has no physical output; the Platform Output milestone
 *     consumes it.
 *   - ANY ECS BEHAVIOUR (BEAMCON0, VTOTAL, LOL readback, HCENTER) -
 *     Roadmap Sec 12.
 *   - VPOSW / VHPOSW. Still unclaimed (ADR-0025 D4, trigger narrowed by
 *     this release to "a real consumer"); the mechanism never writes
 *     the counters.
 *   - H-1'S PHASE. The line flop's reset value is R0325's convention
 *     carried over (C-IL4); under LACE = 0 the flop and the parity are
 *     indistinguishable (262 is even), so nothing here can settle it.
 *   - BARE-METAL TARGET VALIDATION, including obligation 11's own
 *     measurement. Francesco's alone.
 *
 * PAL IS THE PROFILE except where a group says NTSC (the NTSC line
 * alternation only exists there).
 *
 * NO EXTERNAL ORACLE COVERS ANY OF THIS: SingleStepTests and MCL68 are
 * CPU-only and never touch $DFF000, Agnus or the beam counters.
 */
#include "aminds/am_timing.h"
#include "aminds/am_machine.h"
#include "aminds/am_chipset.h"
#include "aminds/am_memory.h"
#include "aminds/am_bus.h"
#include "aminds/am_cpu.h"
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


/*
 * R0518 (ADR-0066, ratified 2026-10-03): the new machine is PAL only and
 * REFUSES the NTSC profile at am_machine_init_with_profile. The NTSC bodies
 * of this suite are kept in place behind AM_R0518_NTSC_ADMITTED (0) so that
 * a Roadmap revision admitting NTSC restores them by flipping one switch;
 * until then each one is replaced by the refusal it now meets. The NTSC
 * behaviour they measured is the Frozen Reference's (reference/), unchanged.
 * Residual R-DN5 in SCANLINE_SKELETON_MILESTONE_STATE.md.
 */
#ifndef AM_R0518_NTSC_ADMITTED
#define AM_R0518_NTSC_ADMITTED 0
#endif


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

/* ------------------------------------------------------------------ *
 * Addresses and bit maps, spelled as literals from node0060's own
 * address table and node0022's bit maps: a test that imports its oracle
 * from the implementation proves nothing.
 * ------------------------------------------------------------------ */
#define REG_VPOSR    0x00DFF004u
#define REG_VHPOSR   0x00DFF006u
#define REG_BPLCON0  0x00DFF100u
#define REG_INTREQR  0x00DFF01Eu

#define BPLCON0_LACE  0x0004u   /* node0092: "Bit 2 - LACE (interlace enable)" */
#define BPLCON0_HIRES 0x8000u
#define BPU(n)        ((uint16_t)((uint16_t)(n) << 12))

#define VPOSR_LOF     0x8000u   /* node018A: bit 15, 0 = short frame  */
#define VPOSR_V8      0x0001u   /* node015F Table 7-5: bit 0 is V8    */

/* Copper instruction words (F-CP2's own encoding). */
#define OFF_INTREQ   0x009Cu
#define OFF_COLOR01  0x0182u

#define INT_SETCLR   0x8000u
#define INT_INTEN    0x4000u
#define INT_VERTB    0x0020u   /* node0166 bit 5  */
#define INT_COPER    0x0010u   /* node0166 bit 4  */

#define DMACON_SET   0x8000u
#define DMACON_DMAEN 0x0200u
#define DMACON_BPLEN 0x0100u
#define DMACON_COPEN 0x0080u

/* PAL and NTSC, from am_timing.h's own documented constants - which
 * this release re-documents as the SHORT field's. The LONG field is
 * base + 1 (node004D), and no long-field constant exists on purpose
 * (ADR-0040 Alternative D). */
#define PAL_SHORT_LINES   312u
#define PAL_LONG_LINES    313u
#define NTSC_SHORT_LINES  262u
#define NTSC_LONG_LINES   263u
#define LINE_CCK          227u
#define LINE_CCK_LONG     228u
#define PAL_SHORT_CCK     (PAL_SHORT_LINES * LINE_CCK)   /* 70,824 */
#define PAL_LONG_CCK      (PAL_LONG_LINES * LINE_CCK)    /* 71,051 */

/* Chip-RAM layout for groups 5 and 9. FILL_BASE is the listing's own
 * $20000 - `LEA $20000,a1` in node02CD's words - and its two arms load
 * BPL1PTH with FILL_BASE (long field) or FILL_BASE + 80 (short). */
#define LIST1         0x00002000u
#define LIST2         0x00002400u
#define FILL_BASE     0x00020000u
#define PROGRAM_BASE  0x00010000u
#define INITIAL_SSP   0x00020000u
#define HALT_ADDR     0x0001F000u
#define HANDLER_BASE  0x0001E000u
#define HANDLER_FOR(level)  (HANDLER_BASE + ((uint32_t)(level) * 32u))

static am_machine_t g_m;

/* ------------------------------------------------------------------ *
 * Harness - the idioms every chipset suite since R0410 uses, unchanged
 * in shape.
 * ------------------------------------------------------------------ */
static am_status_t compose(am_machine_t *m)
{
    memset(m, 0, sizeof(*m));
    return am_machine_init(m);
}

#if AM_R0518_NTSC_ADMITTED
static am_status_t compose_ntsc(am_machine_t *m)
{
    memset(m, 0, sizeof(*m));
    return am_machine_init_with_profile(m, &am_machine_profile_a500_ntsc);
}
#endif

/* am_chipset_custom_write directly: costs NO machine time, so a
 * register can be written at an exactly known colour clock. */
static void chip_write(am_machine_t *m, uint8_t sel, uint16_t value)
{
    (void)am_chipset_custom_write(&m->chipset, sel, value);
}

static uint16_t bus_read16(am_machine_t *m, uint32_t address)
{
    uint16_t value = 0xEEEEu;

    if (am_memory_read16(&m->memory, address, &value) != AM_OK) {
        return 0xEEEEu;   /* a poison the assertions cannot mistake for $0000 */
    }
    return value;
}

/* One word into chip RAM through the UNTIMED storage path. */
static void put(am_machine_t *m, uint32_t address, uint16_t value)
{
    (void)am_memory_storage_write16(&m->memory, address, value);
}

static int elapse(am_machine_t *m, uint32_t cck)
{
    return am_bus_elapse(&m->bus, cck, &m->memory) == AM_OK;
}

static void list_put(am_machine_t *m, uint32_t base, unsigned index,
                     uint16_t ir1, uint16_t ir2)
{
    put(m, base + (uint32_t)index * 4u, ir1);
    put(m, base + (uint32_t)index * 4u + 2u, ir2);
}

static uint16_t move_ir1(uint16_t offset) { return (uint16_t)(offset & 0x01FEu); }

static uint16_t wait_ir1(uint16_t vp, uint16_t hp)
{
    return (uint16_t)(((vp & 0xFFu) << 8) | (hp & 0xFEu) | 1u);
}

static uint16_t wait_ir2(uint16_t ve, uint16_t he)
{
    return (uint16_t)(0x8000u | ((ve & 0x7Fu) << 8) | (he & 0xFEu));
}

/* Arms a Copper list - node0056's documented startup order. */
static void arm_copper(am_machine_t *m, uint32_t base)
{
    chip_write(m, AM_CHIPSET_CUSTOM_COP1LCH, (uint16_t)((base >> 16) & 0x0007u));
    chip_write(m, AM_CHIPSET_CUSTOM_COP1LCL, (uint16_t)(base & 0xFFFEu));
    (void)am_chipset_custom_strobe(&m->chipset, AM_CHIPSET_CUSTOM_COPJMP1);
    chip_write(m, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_COPEN));
}

/* Advances to the next field boundary and stops ON it: (hpos 0, vpos 0)
 * of the next field, the colour clock at which the wrap has just
 * happened and the flops already describe the NEW field. */
static int run_to_wrap(am_machine_t *m)
{
    uint32_t frame = m->timing.frame;
    uint32_t guard = 0u;

    while (m->timing.frame == frame && guard < 4u * PAL_LONG_CCK) {
        if (!elapse(m, 1u)) {
            return 0;
        }
        guard++;
    }
    return m->timing.frame != frame;
}

/*
 * THE FIELD MEASUREMENT, and every length in this file comes from it.
 *
 * It elapses one colour clock at a time to the next field boundary and
 * reports: the field's length in COLOUR CLOCKS, measured from the
 * caller's own ANCHOR - the `timing.cck` at which the field began - the
 * highest `vpos` the field reached (312 says PAL long, 311 says PAL
 * short) and the length of the field's LAST LINE, which is what
 * node004D's four-field pattern is stated in.
 *
 * THE ANCHOR IS A PARAMETER RATHER THAN THE CALL SITE, and that is a
 * test-authoring bug this suite found in itself: measuring from the
 * call would report only the REMAINDER of a field whenever the caller
 * had driven the machine partway into it - which is exactly what the
 * mid-field-write groups do - and would also lose the colour clocks a
 * deferred bus-cycle debt pays at the next access. Measured from the
 * boundary the field began at, both are inside the count, which is
 * what makes 70,824 and 71,051 mean what they say. run_field() is the
 * convenience form for a caller that is standing ON the boundary.
 */
static int run_field_from(am_machine_t *m, uint64_t anchor, uint32_t *out_cck,
                          uint16_t *out_max_vpos, uint16_t *out_last_line_cck)
{
    uint64_t start = anchor;
    uint32_t frame = m->timing.frame;
    uint16_t max_vpos = m->timing.vpos;
    uint16_t line_cck = 0u;
    uint32_t guard = 0u;

    (void)am_timing_line_length(&m->timing, &line_cck);
    while (guard < 4u * PAL_LONG_CCK) {
        uint16_t here = 0u;

        if (m->timing.vpos > max_vpos) {
            max_vpos = m->timing.vpos;
        }
        if (!elapse(m, 1u)) {
            return 0;
        }
        guard++;
        if (m->timing.frame != frame) {
            break;                     /* the wrap: `line_cck` still holds
                                        * the length of the line just left */
        }
        if (m->timing.hpos == 0u) {
            (void)am_timing_line_length(&m->timing, &here);
            line_cck = here;
        }
    }
    if (m->timing.frame == frame) {
        return 0;
    }
    *out_cck = (uint32_t)(m->timing.cck - start);
    *out_max_vpos = max_vpos;
    *out_last_line_cck = line_cck;
    return 1;
}

static int run_field(am_machine_t *m, uint32_t *out_cck, uint16_t *out_max_vpos,
                     uint16_t *out_last_line_cck)
{
    return run_field_from(m, m->timing.cck, out_cck, out_max_vpos, out_last_line_cck);
}

/* ================================================================== *
 * GROUP 1 - THE BENCH (obligation 9)
 * ================================================================== *
 *
 * A bare am_timing_t with no bus and no chipset: the clock's own
 * entry points, its reset, and the field alternation driven through the
 * setter deliberately (ADR-0040 D3, attempt 2's C-6 - every PRE-R0431
 * bench keeps its posture, `lace` 0 for ever; this one is the exception
 * that sets it on purpose).
 */
static void test_group1_bench(void)
{
    am_timing_t t;
    int is_long = 0x5A;
    uint16_t lines = 0u;
    uint64_t i;
    unsigned wraps = 0u;
    uint32_t last_frame;

    printf("test_group1_bench\n");

    CHECK(am_timing_set_interlace(NULL, 1) == AM_ERROR_INVALID_ARGUMENT,
          "am_timing_set_interlace rejects a NULL clock - the same contract every "
          "other entry point of am_timing has (ADR-0040 D3)");
    memset(&t, 0, sizeof(t));
    CHECK(am_timing_set_interlace(&t, 1) == AM_ERROR_NOT_INITIALIZED && t.lace == 0u,
          "...and an UNINITIALIZED clock, leaving the struct untouched");
    CHECK(am_timing_field_is_long(NULL, &is_long) == AM_ERROR_INVALID_ARGUMENT
              && am_timing_field_is_long(&t, NULL) == AM_ERROR_INVALID_ARGUMENT,
          "am_timing_field_is_long rejects a NULL clock and a NULL out-pointer "
          "(Manifest Sec 15.7, the two existing queries' own shape)");
    CHECK(am_timing_field_is_long(&t, &is_long) == AM_ERROR_NOT_INITIALIZED
              && is_long == 0x5A,
          "...and an uninitialized clock, leaving *out UNMODIFIED - am_timing.h's "
          "\"All three leave *out unmodified on error\"");

    CHECK(am_timing_init(&t, AM_TIMING_STANDARD_PAL) == AM_OK
              && t.lace == 0u && t.lof == 0u && t.long_line == 0u,
          "*** a freshly initialized clock has all three flops at 0: LACE is \"reset "
          "on power up\" (F-IL5, node0022), LOF 0 is the SHORT field (F-IL1's "
          "\"0=short frame\", F-IL2's two sources for the normal frame being the "
          "short one), and the line flop's 0 is H-1's inherited phase (C-IL4)");
    is_long = 0x5A;
    CHECK(am_timing_field_is_long(&t, &is_long) == AM_OK && is_long == 0,
          "...and the new query reports the SHORT field, which is what VPOSR's LOF "
          "bit now reads (D4 - interpretation I-6's literal retired)");

    CHECK(am_timing_set_interlace(&t, 42) == AM_OK && t.lace == 1u,
          "the setter normalises any non-zero request to 1 - the C convention, so "
          "the stored bit is never anything but 0 or 1");
    CHECK(t.cck == 0u && t.hpos == 0u && t.vpos == 0u && t.frame == 0u,
          "...and it ADVANCES NOTHING: the setter is an input, not a tick");
    (void)am_timing_tick(&t);
    (void)am_timing_tick(&t);
    CHECK(am_timing_reset(&t) == AM_OK
              && t.lace == 0u && t.lof == 0u && t.long_line == 0u
              && t.cck == 0u && t.hpos == 0u && t.vpos == 0u && t.frame == 0u,
          "*** am_timing_reset clears ALL THREE flops as well as the counters - it "
          "may not memset (`standard` and `initialized` survive), so each has its "
          "own line, and a RESET instruction therefore restores the non-interlaced "
          "machine exactly");
    CHECK(t.standard == AM_TIMING_STANDARD_PAL,
          "...and the video standard survives the reset, as it always has");

    /* (312 + 313) x 227 = 141,875 colour clocks: two wraps, and the
     * three fields are short, long, short. */
    CHECK(am_timing_set_interlace(&t, 1) == AM_OK, "LACE is published to the clock");
    last_frame = t.frame;
    for (i = 0u; i < (uint64_t)(PAL_SHORT_CCK + PAL_LONG_CCK); i++) {
        if (am_timing_tick(&t) != AM_OK) {
            break;
        }
        if (t.frame != last_frame) {
            wraps++;
            last_frame = t.frame;
            if (wraps == 1u) {
                (void)am_timing_field_is_long(&t, &is_long);
                CHECK(t.cck == (uint64_t)PAL_SHORT_CCK && is_long == 1
                          && am_timing_lines_per_frame(&t, &lines) == AM_OK
                          && lines == PAL_LONG_LINES,
                      "*** the FIRST wrap is at 70,824 CCK - 312 lines of 227, the "
                      "field in progress keeping the length it began with (C-IL1) - "
                      "and the field it opens is the LONG one: 313 lines, LOF = 1 "
                      "(C-IL2, node004D's \"312, then 313\" order)");
            } else if (wraps == 2u) {
                (void)am_timing_field_is_long(&t, &is_long);
                CHECK(t.cck == (uint64_t)(PAL_SHORT_CCK + PAL_LONG_CCK) && is_long == 0
                          && am_timing_lines_per_frame(&t, &lines) == AM_OK
                          && lines == PAL_SHORT_LINES,
                      "*** and the SECOND is 313 x 227 = 71,051 CCK later, at exactly "
                      "141,875 - the long field ran its extra line - and the flop is "
                      "back to 0: the fields alternate at every wrap");
            }
        }
    }
    CHECK(wraps == 2u && t.frame == 2u,
          "*** (312 + 313) x 227 = 141,875 colour clocks contain EXACTLY TWO field "
          "wraps, not three: obligation 9's own arithmetic, and `frame` counts "
          "FIELDS (C-IL5)");

    /*
     * THE RESET ASSERTION ABOVE RAN ON A CLOCK WHOSE `lof` AND
     * `long_line` HAPPENED TO BE 0 ALREADY, so it could not have seen a
     * missing reset line for either - which is precisely what mutation
     * testing found (deleting `timing->lof = 0u;` from am_timing_reset
     * failed nothing). This one runs on a clock DIRTY IN ALL THREE
     * FLOPS AT ONCE, which is the only state in which the three lines
     * are individually observable.
     */
    {
        uint64_t guard = 0u;

        while (!(t.lace != 0u && t.lof != 0u && t.long_line != 0u)
                   && guard < 4u * (uint64_t)PAL_LONG_CCK) {
            (void)am_timing_tick(&t);
            guard++;
        }
        CHECK(t.lace == 1u && t.lof == 1u && t.long_line == 1u,
              "the clock is driven into a long field on an odd line, so ALL THREE "
              "flops are set at once");
        CHECK(am_timing_reset(&t) == AM_OK && t.lace == 0u && t.lof == 0u
                  && t.long_line == 0u && t.cck == 0u && t.vpos == 0u,
              "*** and am_timing_reset clears all three FROM A DIRTY STATE - one "
              "omitted line here is a machine that resumes an interlaced field after "
              "a RESET instruction, which no other assertion in this file can see");
    }

    /* The NTSC line flop, at the source: 262 toggles return it to 0,
     * which is F-IL3's indistinguishability argument in one assertion. */
    memset(&t, 0, sizeof(t));
    (void)am_timing_init(&t, AM_TIMING_STANDARD_NTSC);
    for (i = 0u; i < (uint64_t)AM_TIMING_CCK_PER_FRAME_NTSC; i++) {
        (void)am_timing_tick(&t);
    }
    CHECK(t.frame == 1u && t.vpos == 0u && t.hpos == 0u && t.long_line == 0u
              && t.lof == 0u,
          "*** an NTSC field with LACE = 0 is 59,605 CCK and leaves the LINE FLOP at "
          "0 again: 262 is even, so a flop toggled once per line returns to its "
          "start and every field opens on a short line - which is exactly why the "
          "flop and H-1's parity are INDISTINGUISHABLE under LACE = 0 (F-IL3), and "
          "why this release cannot discharge H-1's phase");
}

/* ================================================================== *
 * GROUP 2 - PAL ALTERNATION (obligation 2, node004D)
 * ================================================================== */
static void test_group2_pal_alternation(void)
{
    uint32_t cck = 0u;
    uint16_t max_vpos = 0u;
    uint16_t last_len = 0u;
    uint16_t lines = 0u;
    uint16_t vposr;
    uint64_t field_start;

    printf("test_group2_pal_alternation\n");

    CHECK(compose(&g_m) == AM_OK, "a PAL machine composes");
    CHECK(run_to_wrap(&g_m), "and runs to a field boundary, so every field below is "
                             "measured from its own first colour clock");
    field_start = g_m.timing.cck;

    /* The write lands mid-field, through the register path. */
    CHECK(elapse(&g_m, 10u * LINE_CCK + 50u), "ten lines and fifty colour clocks in");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BPLCON0, (uint16_t)BPLCON0_LACE);
    CHECK(g_m.chipset.bplcon0 == (uint16_t)BPLCON0_LACE
              && g_m.timing.lace == 0u,
          "BPLCON0 bit 2 is written mid-field - and the clock has not seen it yet, "
          "because the publication is the BUS's step (0) and no colour clock has "
          "been entered since the write (ADR-0015 Decision 4 as amended)");
    CHECK(elapse(&g_m, 1u) && g_m.timing.lace == 1u,
          "*** one colour clock later the clock HOLDS it: step (0) compares BPLCON0's "
          "LACE with the clock's own `lace` before every tick and publishes on a "
          "change (ratification condition C-R2) - one bit, participant to clock");

    chip_write(&g_m, AM_CHIPSET_CUSTOM_INTREQ, (uint16_t)INT_VERTB);
    CHECK((g_m.chipset.intreq & INT_VERTB) == 0u,
          "VERTB is cleared first, so the latch asserted below is this wrap's own");
    CHECK(run_field_from(&g_m, field_start, &cck, &max_vpos, &last_len)
              && cck == PAL_SHORT_CCK && max_vpos == PAL_SHORT_LINES - 1u,
          "*** THE FIELD IN PROGRESS ENDS AT 312 LINES (70,824 CCK, highest vpos 311): "
          "LACE is sampled at the wrap ONLY, so a field keeps the length it began "
          "with (C-IL1)");
    CHECK(am_timing_lines_per_frame(&g_m.timing, &lines) == AM_OK
              && lines == PAL_LONG_LINES && g_m.timing.lof == 1u,
          "...and at that wrap the field flop toggled: the NEXT field is 313 lines "
          "(C-IL2, node004D: \"in PAL, 312, then 313 lines\")");

    /* F-IL8's own protocol: LOF read right after VERTB, through the bus. */
    CHECK((g_m.chipset.intreq & INT_VERTB) != 0u,
          "VERTB is latched at this very colour clock - (hpos 0, vpos 0) is the frame "
          "wrap's own definition (F-AG8), and the tick ran BEFORE the chipset, so the "
          "flop already describes the new field");
    field_start = g_m.timing.cck;
    vposr = bus_read16(&g_m, REG_VPOSR);
    CHECK((vposr & VPOSR_LOF) != 0u,
          "*** and VPOSR read THROUGH THE BUS right after VERTB reports LOF = 1 - "
          "F-IL8's protocol as Commodore's own listing performs it, on the long "
          "field it describes (node018A: \"0=short frame\")");

    CHECK(run_field_from(&g_m, field_start, &cck, &max_vpos, &last_len)
              && cck == PAL_LONG_CCK && max_vpos == PAL_LONG_LINES - 1u,
          "*** THE LONG FIELD RUNS 313 LINES - 71,051 CCK, and vpos reaches 312, a "
          "line this model has never produced before (ADR-0025 Decision 1's \"the "
          "literal 313 is unreachable in a 312-line model\" is retired)");
    field_start = g_m.timing.cck;
    vposr = bus_read16(&g_m, REG_VPOSR);
    CHECK((vposr & VPOSR_LOF) == 0u && g_m.timing.lof == 0u
              && am_timing_lines_per_frame(&g_m.timing, &lines) == AM_OK
              && lines == PAL_SHORT_LINES,
          "...and the field after it is SHORT again with LOF = 0: the flop toggles at "
          "every wrap while LACE stands");
    CHECK(run_field_from(&g_m, field_start, &cck, &max_vpos, &last_len)
              && cck == PAL_SHORT_CCK && max_vpos == PAL_SHORT_LINES - 1u,
          "*** 312, 313, 312: the alternation is the mechanism, not a one-off");
    CHECK(last_len == LINE_CCK,
          "and every PAL line of it was 227 colour clocks - \"In PAL, they are all 227 "
          "long\" (F-AG11): the line flop toggles on PAL too, and PAL never consults "
          "it");
}

/* ================================================================== *
 * GROUP 3 - THE NTSC FOUR-FIELD PATTERN (obligation 3, node004D)
 * ================================================================== *
 *
 * node004D, verbatim, and it is the oracle: "This alternation of lines
 * and fields produces the standard NTSC 4 field repeating pattern:
 * short field ending on short line / long field ending on long line /
 * short field ending on long line / long field ending on short line /
 * and back to the beginning..."
 *
 * The starting point is the FIRST SHORT FIELD AFTER ENABLING, and it is
 * well-founded from reset (ADR-0040 obligation 3, attempt 2's C-2):
 * every pre-enable NTSC field is 262 lines, an even number, so the flop
 * re-enters each field at the same phase; the long field that follows
 * the enabling wrap therefore begins at an even total line count and
 * the first short field after it at an odd one - exactly the condition
 * for a 262-line field to end on a short line.
 *
 * A 263-LINE NTSC FIELD IS NOT A FIXED CCK TOTAL - it is 59,832 or
 * 59,833 by the line flop's phase at its first line - so this group
 * asserts the FOUR-FIELD total (238,875) and never a per-field figure
 * (Francesco's Sec 4 observation, carried into the ADR).
 */
static void test_group3_ntsc_four_fields(void)
{
    printf("test_group3_ntsc_four_fields\n");
    {   /* R0518: NTSC refused (ADR-0066) */
        static am_machine_t r0518_ntsc;
        memset(&r0518_ntsc, 0, sizeof(r0518_ntsc));
        CHECK(am_machine_init_with_profile(&r0518_ntsc, &am_machine_profile_a500_ntsc) == AM_ERROR_INVALID_ARGUMENT
                  && r0518_ntsc.initialized == 0,
              "R0518: the NTSC profile is REFUSED by the new machine (ADR-0066: PAL only)");
    }
#if AM_R0518_NTSC_ADMITTED
    uint32_t cck[4];
    uint16_t max_vpos[4];
    uint16_t last_len[4];
    uint32_t scratch_cck = 0u;
    uint16_t scratch_vpos = 0u;
    uint16_t scratch_len = 0u;
    unsigned i;
    int ok = 1;


    CHECK(compose_ntsc(&g_m) == AM_OK, "an NTSC machine composes");
    CHECK(run_to_wrap(&g_m), "and runs to a field boundary");
    CHECK(elapse(&g_m, 100u * LINE_CCK), "a hundred lines in");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BPLCON0, (uint16_t)BPLCON0_LACE);
    CHECK(elapse(&g_m, 1u) && g_m.timing.lace == 1u, "LACE reaches the clock");

    /* The field in progress (262, C-IL1), then the enabling wrap's long
     * field (263): the first SHORT field after enabling opens next. */
    CHECK(run_field(&g_m, &scratch_cck, &scratch_vpos, &scratch_len)
              && scratch_vpos == NTSC_SHORT_LINES - 1u,
          "the field in progress completes at 262 lines (C-IL1)");
    CHECK(run_field(&g_m, &scratch_cck, &scratch_vpos, &scratch_len)
              && scratch_vpos == NTSC_LONG_LINES - 1u && g_m.timing.lof == 0u,
          "the field after the enabling wrap is the LONG one, 263 lines (C-IL2, "
          "node004D's \"262, then 263\"), and the field opening now is SHORT - the "
          "pattern's own starting point");

    for (i = 0u; i < 4u; i++) {
        if (!run_field(&g_m, &cck[i], &max_vpos[i], &last_len[i])) {
            ok = 0;
            break;
        }
    }
    CHECK(ok, "four NTSC fields run from that starting point");
    if (!ok) {
        return;
    }

    CHECK(max_vpos[0] == NTSC_SHORT_LINES - 1u && last_len[0] == LINE_CCK,
          "*** (1) SHORT FIELD ENDING ON SHORT LINE - 262 lines, the last of them 227 "
          "colour clocks (node004D's four-field pattern, entry 1)");
    CHECK(max_vpos[1] == NTSC_LONG_LINES - 1u && last_len[1] == LINE_CCK_LONG,
          "*** (2) LONG FIELD ENDING ON LONG LINE - 263 lines, the last of them 228 "
          "(entry 2)");
    CHECK(max_vpos[2] == NTSC_SHORT_LINES - 1u && last_len[2] == LINE_CCK_LONG,
          "*** (3) SHORT FIELD ENDING ON LONG LINE - 262 lines, the last of them 228 "
          "(entry 3). THIS is the entry the parity model cannot produce: line 261 is "
          "odd, and under \"odd vpos is long\" a 262-line field could only ever end "
          "long - the two models diverge here (F-IL3)");
    CHECK(max_vpos[3] == NTSC_LONG_LINES - 1u && last_len[3] == LINE_CCK,
          "*** (4) LONG FIELD ENDING ON SHORT LINE - 263 lines, the last of them 227 "
          "(entry 4), and the cycle returns to entry 1");
    CHECK(cck[0] + cck[1] + cck[2] + cck[3] == 238875u,
          "*** THE FOUR FIELDS TOTAL EXACTLY 238,875 COLOUR CLOCKS - 2 x 525 lines at "
          "227 1/2, which is what \"the standard NTSC 4 field repeating pattern\" "
          "means as a colour-framing statement. The parity model gives 238,874: one "
          "CCK short per two frames, and that difference is the whole of F-IL3");
    CHECK(cck[0] == AM_TIMING_CCK_PER_FRAME_NTSC
              && cck[2] == AM_TIMING_CCK_PER_FRAME_NTSC,
          "...the two SHORT fields are 59,605 CCK each - AM_TIMING_CCK_PER_FRAME_NTSC "
          "is re-documented by this release as the SHORT field's total, and it still "
          "holds exactly");
    CHECK((cck[1] > cck[3] ? cck[1] - cck[3] : cck[3] - cck[1]) == 1u,
          "*** ...and the two LONG fields DIFFER BY ONE COLOUR CLOCK - a 263-line "
          "field is 132 long lines and 131 short, or the reverse, by the flop's phase "
          "at its first line. That is why no per-field NTSC figure is asserted "
          "anywhere in this release: only the four-field total is invariant");
#endif
}

/* ================================================================== *
 * GROUP 4 - LOF AND vpos 312 IN THE REGISTERS (obligation 4)
 * ================================================================== */
static void test_group4_vposr(void)
{
    uint16_t vposr;
    uint16_t vhposr;
    uint32_t guard = 0u;

    printf("test_group4_vposr\n");

    CHECK(compose(&g_m) == AM_OK, "a PAL machine composes");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BPLCON0, (uint16_t)BPLCON0_LACE);
    CHECK(run_to_wrap(&g_m) && g_m.timing.lof == 1u,
          "and its FIRST wrap under LACE opens the long field (C-IL2)");

    while (g_m.timing.vpos != 312u && guard < PAL_LONG_CCK) {
        if (!elapse(&g_m, 1u)) {
            break;
        }
        guard++;
    }
    CHECK(g_m.timing.vpos == 312u,
          "*** the beam reaches VERTICAL POSITION 312 - the 313th line, which exists "
          "only in a long field");
    CHECK(elapse(&g_m, 10u), "ten colour clocks into it");

    vposr = bus_read16(&g_m, REG_VPOSR);
    vhposr = bus_read16(&g_m, REG_VHPOSR);
    CHECK(g_m.timing.vpos == 312u,
          "...and both register reads landed inside that line (227 CCK is room "
          "enough), so the composition below is line 312's own");
    CHECK((vposr & VPOSR_LOF) != 0u,
          "*** VPOSR bit 15 reads 1: the FIELD FLOP, not a literal. Interpretation "
          "I-6 is discharged - its value survives as the flop's reset value "
          "(ADR-0040 D4; R0565 ADR-0040 A1: no longer a forced value, C-IL3 keeps it)");
    CHECK((vposr & VPOSR_V8) != 0u,
          "*** VPOSR bit 0 reads 1: V8, the line counter's ninth bit, \"Allows PAL "
          "line counts (313) to appear in PAL versions of the Amiga\" (F-IL1, "
          "node015F Table 7-5) - the bit whose own gloss this release finally makes "
          "load-bearing");
    CHECK(vposr == (uint16_t)(VPOSR_LOF | VPOSR_V8),
          "...and the whole word is $8001: LOF 1, the PAL chip ID $00 in bits 14-8 "
          "(I-8), zeros in 7-1 and V8 in bit 0");
    CHECK(((vhposr >> 8) & 0x00FFu) == 56u,
          "*** VHPOSR's V7-V0 read 56 - $138 is 312, whose low byte is $38 - so a "
          "program composes vpos 312 from the two registers exactly as it composes "
          "any other line (F-AG7)");
}

/* ================================================================== *
 * GROUP 5 - hires_playfield.asm's TWO ARMS (obligation 5, node02CD)
 * ================================================================== *
 *
 * Commodore's own interlaced listing, run on the model's own 68000.
 * R0427 runs the same program and recorded, as a Gate 3 fact, that its
 * LOF = 1 arm was UNREACHABLE. This is the release that makes it
 * reachable, and this group is the assertion that both arms execute.
 *
 * The words are the same array test_denise_playfield.c carries,
 * assembled from node02CD by the R0427 procedure and copied rather than
 * shared for R0428's own reason: a test file that #includes another
 * test file's data couples two suites' lifetimes for nothing.
 *
 * F-IL8, the listing's own comment: "If LOF = 0, this is a short frame
 * and the bitplane pointers are set to point to $20050. If LOF = 1,
 * then this is a long frame and the bitplane pointers are set to point
 * to $20000."
 */
static const uint16_t k_hires[103] = {
    0x41F9u, 0x00DFu, 0xF000u, 0x317Cu, 0x9204u, 0x0100u, 0x317Cu, 0x0000u,
    0x0102u, 0x317Cu, 0x0050u, 0x0108u, 0x317Cu, 0x0050u, 0x010Au, 0x317Cu,
    0x003Cu, 0x0092u, 0x317Cu, 0x00D4u, 0x0094u, 0x317Cu, 0x2C81u, 0x008Eu,
    0x317Cu, 0xF4C1u, 0x0090u, 0x317Cu, 0x000Fu, 0x0180u, 0x317Cu, 0x0FFFu,
    0x0182u, 0x43F9u, 0x0002u, 0x0000u, 0x45FAu, 0x0060u, 0x323Cu, 0x0190u,
    0x303Cu, 0x0014u, 0x22D2u, 0x51C8u, 0xFFFCu, 0x303Cu, 0x0014u, 0x588Au,
    0x0C92u, 0xFFFFu, 0xFFFFu, 0x6600u, 0x0006u, 0x45FAu, 0x003Eu, 0x51C9u,
    0xFFE4u, 0x317Cu, 0x8300u, 0x0096u, 0x3028u, 0x001Eu, 0x0240u, 0x0020u,
    0x6700u, 0xFFF6u, 0x317Cu, 0x0020u, 0x009Cu, 0x3028u, 0x0004u, 0x6A00u,
    0x000Eu, 0x217Cu, 0x0002u, 0x0000u, 0x00E0u, 0x6000u, 0xFFDCu, 0x217Cu,
    0x0002u, 0x0050u, 0x00E0u, 0x6000u, 0xFFD0u, 0x18FCu, 0x3DF0u, 0x3C66u,
    0x66D8u, 0x3C66u, 0xC0CCu, 0x667Cu, 0xC0CCu, 0x7E66u, 0xC0CCu, 0xC366u,
    0x66D8u, 0xC3FCu, 0x3DF0u, 0x0000u, 0x0000u, 0xFFFFu, 0xFFFFu
};

/* The listing's own CHARLIST, transcribed from node02CD - the oracle's
 * data, so the assertion does not read it back out of the memory the
 * program under test wrote. */
static const uint32_t k_charlist[8] = {
    0x18FC3DF0u, 0x3C6666D8u, 0x3C66C0CCu, 0x667CC0CCu,
    0x7E66C0CCu, 0xC36666D8u, 0xC3FC3DF0u, 0x00000000u
};

static am_status_t load_listing(am_machine_t *m, const uint16_t *words, unsigned count)
{
    unsigned char vector_image[8];
    am_status_t status;
    unsigned i;

    status = compose(m);
    if (status != AM_OK) {
        return status;
    }
    vector_image[0] = (unsigned char)(INITIAL_SSP >> 24);
    vector_image[1] = (unsigned char)((INITIAL_SSP >> 16) & 0xFFu);
    vector_image[2] = (unsigned char)((INITIAL_SSP >> 8) & 0xFFu);
    vector_image[3] = (unsigned char)(INITIAL_SSP & 0xFFu);
    vector_image[4] = (unsigned char)(PROGRAM_BASE >> 24);
    vector_image[5] = (unsigned char)((PROGRAM_BASE >> 16) & 0xFFu);
    vector_image[6] = (unsigned char)((PROGRAM_BASE >> 8) & 0xFFu);
    vector_image[7] = (unsigned char)(PROGRAM_BASE & 0xFFu);
    status = am_memory_load_rom(&m->memory, vector_image, 8u);
    if (status != AM_OK) {
        return status;
    }
    status = am_machine_reset(m);
    if (status != AM_OK) {
        return status;
    }
    status = am_memory_set_overlay(&m->memory, 0);
    if (status != AM_OK) {
        return status;
    }
    for (i = 0u; i < count; i++) {
        put(m, PROGRAM_BASE + 2u * (uint32_t)i, words[i]);
    }
    m->cpu.pc = PROGRAM_BASE;
    m->cpu.ssp -= 4u;
    (void)am_memory_storage_write32(&m->memory, m->cpu.ssp, HALT_ADDR);
    return AM_OK;
}

/* The listing never returns: its display is sampled while it runs, or
 * its own VLOOP would stop servicing VERTB and the bitplane pointer
 * would never be reloaded (the R0427 idiom). */
static int step_to_completed_line(am_machine_t *m, uint16_t vpos, unsigned limit)
{
    unsigned steps = 0u;

    while (steps < limit) {
        if (m->timing.vpos == (uint16_t)(vpos + 1u)) {
            return 1;
        }
        if (am_machine_step(m) != AM_OK) {
            return 0;
        }
        steps++;
    }
    return 0;
}

static int step_to_frame(am_machine_t *m, uint32_t frame, uint16_t vpos, unsigned limit)
{
    unsigned steps = 0u;

    while (steps < limit) {
        if (m->timing.frame > frame
                || (m->timing.frame == frame && m->timing.vpos >= vpos)) {
            return 1;
        }
        if (am_machine_step(m) != AM_OK) {
            return 0;
        }
        steps++;
    }
    return 0;
}

/* Displayed line j's pixels, from the listing's own DBRA arithmetic
 * (ADR-0037 D8.1): 401 blocks of 84 bytes, block b holding 21 copies of
 * CHARLIST[b mod 8]; BPL1MOD 80 advances the pointer 160 bytes per
 * displayed line; `base` is the byte offset the LOF arm chose - 0 on a
 * long field ($20000), 80 on a short one ($20050). */
static int hires_shape_ok(const am_display_line_t *line, unsigned j, unsigned base)
{
    unsigned i;

    for (i = 0u; i < 640u; i++) {
        unsigned m = base + 160u * j + 4u * (i / 32u);
        unsigned bit = 31u - (i % 32u);
        uint16_t want = ((k_charlist[(m / 84u) % 8u] >> bit) & 1u) ? 0x0FFFu : 0x000Fu;

        if (line->colour[258u + i] != want) {
            return 0;
        }
    }
    return 1;
}

static void test_group5_hires_two_arms(void)
{
    am_display_line_t line;
    unsigned steps = 0u;
    unsigned arm_seen[2];
    unsigned pass;

    printf("test_group5_hires_two_arms\n");

    arm_seen[0] = 0u;
    arm_seen[1] = 0u;

    CHECK(load_listing(&g_m, k_hires, 103u) == AM_OK,
          "node02CD's hires_playfield.asm loads");
    while (g_m.chipset.dmacon == 0u && steps < 2000000u) {
        if (am_machine_step(&g_m) != AM_OK) {
            break;
        }
        steps++;
    }
    CHECK(g_m.chipset.dmacon == 0x0300u && g_m.chipset.bplcon0 == 0x9204u,
          "*** it runs its 401-block fill on the model's own 68000 and reaches its "
          "DMACON write, with BPLCON0 $9204 - HIRES, one bitplane, and LACE, which "
          "this release CONSUMES");
    CHECK(g_m.timing.lace == 1u,
          "...so the clock now holds the interlace request the listing made: the "
          "program that has run in every Denise suite since R0427 turns out to have "
          "been asking for an interlaced display all along (F-IL8)");

    /* Two consecutive fields: the listing reloads BPL1PT from its own
     * LOF arm at each VERTB, so the two fields must take DIFFERENT arms
     * and produce pictures one bitplane line apart. */
    for (pass = 0u; pass < 2u; pass++) {
        uint32_t field = g_m.timing.frame;
        uint16_t vposr = 0xFFFFu;
        int is_long;
        unsigned base;
        unsigned j;
        int shape_ok = 1;

        CHECK(step_to_frame(&g_m, field + 1u, 20u, 4000000u),
              "the listing services a VERTB at a field wrap and its VLOOP reloads the "
              "bitplane pointer");
        (void)am_chipset_beam_read(&g_m.chipset, &g_m.timing,
                                   AM_CHIPSET_CUSTOM_VPOSR, &vposr);
        is_long = (vposr & VPOSR_LOF) != 0u;
        base = is_long ? 0u : 80u;
        arm_seen[is_long ? 1u : 0u] += 1u;

        CHECK(g_m.chipset.bpl_pt[0] == (uint32_t)(FILL_BASE + base),
              is_long
                  ? "*** LOF = 1: the listing took its LONG-FRAME arm and loaded "
                    "BPL1PTH with $20000 - the arm that was UNREACHABLE in this model "
                    "from R0427 until this release (F-IL8, node02CD)"
                  : "*** LOF = 0: the listing took its SHORT-FRAME arm and loaded "
                    "BPL1PTH with $20050 - byte 80 of the fill, one hires line of the "
                    "160-byte interlaced stride further in");

        for (j = 0u; j < 3u; j++) {
            if (!step_to_completed_line(&g_m, (uint16_t)(44u + j), 4000000u)) {
                shape_ok = 0;
                break;
            }
            memset(&line, 0, sizeof(line));
            (void)am_machine_last_row(&g_m, &line);
            if (line.vpos != (uint16_t)(44u + j) || !hires_shape_ok(&line, j, base)) {
                shape_ok = 0;
                break;
            }
        }
        CHECK(shape_ok,
              is_long
                  ? "*** ...and all 640 hires pixels of the first three displayed "
                    "lines follow ADR-0037 D8.1's formula with byte offset 160j - the "
                    "long field shows the picture's line 0, node005C's \"odd field\", "
                    "first line first (F-IL8 iii)"
                  : "*** ...and all 640 hires pixels of the first three displayed "
                    "lines follow the same formula with byte offset 80 + 160j - the "
                    "short field's picture is the long field's shifted by exactly one "
                    "bitplane line, which is what keeps \"the long and short frames in "
                    "the right relationship to each other\" (node02CD's own comment)");
    }
    CHECK(arm_seen[0] == 1u && arm_seen[1] == 1u,
          "*** BOTH ARMS OF COMMODORE'S OWN LISTING EXECUTED, one per field, in one "
          "run - the R0427 Gate 3 fact \"the LOF = 1 arm is unreachable in this "
          "model\" closes here");
}

/* ================================================================== *
 * GROUP 6 - PER-FIELD EVENTS (obligation 6, F-IL6)
 * ================================================================== *
 *
 * Four events are per FIELD and stay one per field whatever its length;
 * one is per LINE and therefore counts 313 in a 313-line field. The
 * latter is faithful, and besides LOF it is the one observable a
 * program could use to tell the field lengths apart.
 *
 * THE CIA-B CLAUSE IS CONDITIONAL ON HYPOTHESIS H-9 (the CIAs' TOD
 * wiring - limb 1 verified, limb 2 corrected at R0404, residual: the
 * TICK pin's physical origin, A500 schematics). It is asserted against
 * the model's own HSYNC-derived wiring, and the dependency is named
 * here rather than built on (ADR-0040 obligation 6, Francesco's Sec 4).
 */
struct field_events {
    unsigned vertb;
    unsigned coper;
    unsigned cia_a_tod;
    unsigned cia_b_tod;
    unsigned sprite_restart;
    unsigned lines;
};

/* Runs one whole field from a boundary, counting the five events. The
 * two probes are white-box on purpose: the sprite state is DIRTIED
 * after every observation so that CC-21's restart is counted rather
 * than assumed, and INTREQ's two bits are cleared after every
 * observation so that a latch is counted once. */
static int run_field_counting(am_machine_t *m, struct field_events *ev)
{
    uint32_t frame = m->timing.frame;
    uint32_t tod_a = m->chipset.cia_a.tod;
    uint32_t tod_b = m->chipset.cia_b.tod;
    uint32_t guard = 0u;
    uint16_t last_vpos = m->timing.vpos;

    memset(ev, 0, sizeof(*ev));
    m->chipset.spr_state[0] = (uint8_t)AM_CHIPSET_SPR_ACTIVE;
    /* INTREQ is a LATCH whose only clears are a program's own write and
     * am_chipset_reset (F-II1), so the VERTB of the wrap this field
     * begins on - and the previous field's COPER - are still standing
     * here. Cleared first, so what follows counts THIS field's events.
     * (Found by the first run: without this the counts were 2.) */
    chip_write(m, AM_CHIPSET_CUSTOM_INTREQ, (uint16_t)(INT_VERTB | INT_COPER));
    while (guard < 4u * PAL_LONG_CCK) {
        if (!elapse(m, 1u)) {
            return 0;
        }
        guard++;
        if ((m->chipset.intreq & INT_VERTB) != 0u) {
            ev->vertb++;
            chip_write(m, AM_CHIPSET_CUSTOM_INTREQ, (uint16_t)INT_VERTB);
        }
        if ((m->chipset.intreq & INT_COPER) != 0u) {
            ev->coper++;
            chip_write(m, AM_CHIPSET_CUSTOM_INTREQ, (uint16_t)INT_COPER);
        }
        if (m->chipset.spr_state[0] == (uint8_t)AM_CHIPSET_SPR_FETCH_CONTROL) {
            ev->sprite_restart++;
            m->chipset.spr_state[0] = (uint8_t)AM_CHIPSET_SPR_ACTIVE;
        }
        if (m->timing.vpos != last_vpos) {
            ev->lines++;
            last_vpos = m->timing.vpos;
        }
        if (m->timing.frame != frame) {
            break;
        }
    }
    ev->cia_a_tod = (unsigned)(m->chipset.cia_a.tod - tod_a);
    ev->cia_b_tod = (unsigned)(m->chipset.cia_b.tod - tod_b);
    return m->timing.frame != frame;
}

static void test_group6_per_field_events(void)
{
    struct field_events longf;
    struct field_events shortf;

    printf("test_group6_per_field_events\n");

    CHECK(compose(&g_m) == AM_OK, "a PAL machine composes");
    /* A Copper list that raises COPER once per field and then parks:
     * its second execution can only follow the COP1LC RESTART, which is
     * what makes the count evidence of the restart (F-IL6). */
    list_put(&g_m, LIST1, 0u, wait_ir1(100u, 0u), wait_ir2(0x7Fu, 0xFEu));
    list_put(&g_m, LIST1, 1u, move_ir1(OFF_INTREQ), (uint16_t)(INT_SETCLR | INT_COPER));
    list_put(&g_m, LIST1, 2u, wait_ir1(0xFFu, 0xFEu), wait_ir2(0x7Fu, 0xFEu));
    arm_copper(&g_m, LIST1);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BPLCON0, (uint16_t)BPLCON0_LACE);
    CHECK(run_to_wrap(&g_m) && g_m.timing.lof == 1u,
          "and its first wrap under LACE opens a LONG field, with its Copper list "
          "armed");

    CHECK(run_field_counting(&g_m, &longf) && longf.lines == PAL_LONG_LINES,
          "a whole 313-line field runs");
    CHECK(g_m.timing.lof == 0u && run_field_counting(&g_m, &shortf)
              && shortf.lines == PAL_SHORT_LINES,
          "and a whole 312-line field after it");

    CHECK(longf.vertb == 1u && shortf.vertb == 1u,
          "*** VERTB latches EXACTLY ONCE PER FIELD, of either length - \"an interrupt "
          "at line 0 (start of vertical blank) of the video display frame\" (F-AG8), "
          "and a 313-line field has exactly one line 0");
    CHECK(longf.coper == 1u && shortf.coper == 1u,
          "*** the Copper list runs ONCE PER FIELD of either length: it ends on a WAIT "
          "that never wakes, so a second execution can only follow the COP1LC RESTART "
          "at (hpos 0, vpos 0) - \"during the vertical blanking interval, COP1LC will "
          "be automatically reset\" (F-IL6, node005C)");
    CHECK(longf.cia_a_tod == 1u && shortf.cia_a_tod == 1u,
          "*** CIA-A's TOD ticks ONCE PER FIELD of either length - it is the "
          "VSync-derived one (convention CC-2), so an interlaced machine's clock keeps "
          "counting fields, not lines");
    CHECK(longf.sprite_restart == 1u && shortf.sprite_restart == 1u,
          "*** the sprite engine's CC-21 field restart happens ONCE PER FIELD of "
          "either length - at the vpos 0 -> 1 boundary, which a 313-line field crosses "
          "exactly once (the probe dirties spr_state after every observation, so this "
          "counts restarts rather than assuming them)");
    CHECK(longf.cia_b_tod == PAL_LONG_LINES && shortf.cia_b_tod == PAL_SHORT_LINES,
          "*** ...while CIA-B's TOD ticks 313 TIMES IN THE LONG FIELD and 312 in the "
          "short one, because it is the HSYNC-derived, per-LINE counter (F-CC3): "
          "faithful, and besides LOF the one observable a program could use to tell "
          "the two field lengths apart. CONDITIONAL ON HYPOTHESIS H-9 (the TICK pin's "
          "physical origin, A500 schematics) - the count follows the model's wiring, "
          "and the wiring is the hypothesis");
}

/* ================================================================== *
 * GROUP 7 - C-IL1 AND C-IL3 (obligation 7)
 * ================================================================== */
static void test_group7_mid_field(void)
{
    uint32_t cck = 0u;
    uint16_t max_vpos = 0u;
    uint16_t last_len = 0u;
    uint16_t lines = 0u;
    uint64_t field_start;

    printf("test_group7_mid_field\n");

    /* (a) C-IL1 - a write mid-field changes nothing until the wrap. */
    CHECK(compose(&g_m) == AM_OK && run_to_wrap(&g_m), "a PAL machine at a boundary");
    field_start = g_m.timing.cck;
    CHECK(elapse(&g_m, 200u * LINE_CCK), "two hundred lines into the field");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BPLCON0, (uint16_t)BPLCON0_LACE);
    CHECK(elapse(&g_m, 1u) && g_m.timing.lace == 1u && g_m.timing.lof == 0u
              && am_timing_lines_per_frame(&g_m.timing, &lines) == AM_OK
              && lines == PAL_SHORT_LINES,
          "*** LACE is published immediately, and the FIELD IN PROGRESS IS UNAFFECTED: "
          "its line count is still 312 and LOF is still 0 (C-IL1 - the corpus is "
          "silent on mid-field sampling, F-IL9 a, and this is the convention over "
          "that silence)");
    CHECK(run_field_from(&g_m, field_start, &cck, &max_vpos, &last_len)
              && cck == PAL_SHORT_CCK,
          "...and it ends at 312 lines exactly, as if LACE had never been written");
    CHECK(g_m.timing.lof == 1u,
          "the NEXT field is the long one - the wrap is the only place LACE is read");

    /* (b) C-IL3 - LACE cleared during a long field. */
    field_start = g_m.timing.cck;
    CHECK(elapse(&g_m, 100u * LINE_CCK), "a hundred lines into the LONG field");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BPLCON0, 0x0000u);
    CHECK(elapse(&g_m, 1u) && g_m.timing.lace == 0u && g_m.timing.lof == 1u
              && am_timing_lines_per_frame(&g_m.timing, &lines) == AM_OK
              && lines == PAL_LONG_LINES,
          "*** LACE is CLEARED mid-field and the clock sees it at once - step (0) "
          "publishes on a change in either direction - but the long field in progress "
          "keeps its 313 lines (C-IL3)");
    CHECK(run_field_from(&g_m, field_start, &cck, &max_vpos, &last_len)
              && cck == PAL_LONG_CCK && max_vpos == PAL_LONG_LINES - 1u,
          "...and completes at 313, its 312th line displayed like any other");
    /* R0565 ADR-0040 A1 (C-IL3 re-decided, RATIFIED 2026-11-22, his Q3 a):
     * amended where it lives. A wrap that finds LACE clear now KEEPS the flop,
     * so the long field's LOF = 1 survives and every non-interlaced field after
     * it is 313. Was: the flop FORCED to 0 at that wrap (`lof = lace ? !lof : 0`)
     * and every field after it 312 with LOF = 0. */
    CHECK(g_m.timing.lof == 1u,
          "*** at that wrap the flop is KEPT, not toggled and not forced: `lof = lace "
          "? !lof : lof` (R0565 ADR-0040 A1, C-IL3 re-decided; was forced to 0)");
    CHECK(run_field(&g_m, &cck, &max_vpos, &last_len) && cck == PAL_LONG_CCK
              && g_m.timing.lof == 1u,
          "and every field after it is 313 with LOF = 1 - the flop stays where the "
          "last interlaced wrap left it (R0565; was 312 with LOF = 0)");
    CHECK(run_field(&g_m, &cck, &max_vpos, &last_len) && cck == PAL_LONG_CCK
              && g_m.timing.lof == 1u,
          "...and the one after that too: with LACE down nothing moves the flop "
          "(R0565 ADR-0040 A1)");

    /*
     * (c) THE BOUNDARY CASE ADR-0040 D3 STATES IN SO MANY WORDS, and
     * this suite did not assert until mutation testing found it
     * missing: "a BPLCON0 write landing on the LAST colour clock of a
     * field, by either writer, is seen by that field's wrap, because
     * the next enter_one_cck publishes first and its tick IS the wrap."
     * It is the one observation that distinguishes step (0) BEFORE the
     * tick from step (0) after it - anywhere else in a field the two
     * are indistinguishable, and a one-field-late LACE would go
     * unnoticed.
     */
    {
        uint32_t frame_before;

        /* R0565 ADR-0040 A1 (C-IL3 re-decided): amended where it lives. (b) now leaves the flop at 1 (kept), so a SHORT field with LACE
         * down is no longer what (b) ends on; a fresh machine at its first wrap is (power-on LOF 0, G3). Was: (c) ran on (b)'s machine. */
        CHECK(compose(&g_m) == AM_OK && run_to_wrap(&g_m), "a fresh PAL machine at a boundary (R0565: LOF 0 from power-on)");
        CHECK(g_m.timing.lof == 0u && g_m.chipset.bplcon0 == 0u,
              "a short field with LACE down, and the beam driven to its very last "
              "colour clock");
        while (!(g_m.timing.vpos == PAL_SHORT_LINES - 1u
                     && g_m.timing.hpos == LINE_CCK - 1u)) {
            if (!elapse(&g_m, 1u)) {
                break;
            }
        }
        CHECK(g_m.timing.vpos == PAL_SHORT_LINES - 1u
                  && g_m.timing.hpos == LINE_CCK - 1u,
              "...(vpos 311, hpos 226 - the last colour clock of the last line of a "
              "312-line field)");
        frame_before = g_m.timing.frame;
        chip_write(&g_m, AM_CHIPSET_CUSTOM_BPLCON0, (uint16_t)BPLCON0_LACE);
        CHECK(elapse(&g_m, 1u) && g_m.timing.frame == frame_before + 1u,
              "one more colour clock IS the field wrap");
        CHECK(g_m.timing.lace == 1u && g_m.timing.lof == 1u,
              "*** and that wrap SEES the write: BPLCON0's LACE was written on the "
              "field's last colour clock and the field that opens is already the LONG "
              "one. This is what step (0) being BEFORE the tick buys - the publication "
              "precedes every tick, so no latency is invented (ADR-0040 D3; ADR-0015 "
              "Decision 4 as amended)");
        CHECK(run_field(&g_m, &cck, &max_vpos, &last_len) && cck == PAL_LONG_CCK,
              "...and it runs its 313 lines");
    }
}

/* ================================================================== *
 * GROUP 8 - THE 313th LINE THROUGH THE DISPLAY REPRESENTATION
 * (obligation 8)
 * ================================================================== */
static void test_group8_the_313th_line(void)
{
    am_display_line_t line;
    unsigned i;
    int border_ok = 1;

    printf("test_group8_the_313th_line\n");

    CHECK(compose(&g_m) == AM_OK, "a PAL machine composes");
    /* The standard window of every chapter-3 listing: DIWSTRT $2C81 =
     * VSTART 44 / HSTART $81, DIWSTOP $2CC1 = VSTOP 300 (V8 forced to
     * /V7 = 1) / HSTOP $C1 + 256. */
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTRT, 0x2C81u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTOP, 0x2CC1u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COLOR00, 0x0F00u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BPLCON0, (uint16_t)(BPLCON0_LACE | BPU(1)));
    CHECK(run_to_wrap(&g_m) && g_m.timing.lof == 1u,
          "and its first wrap under LACE opens a long field, with the standard window "
          "programmed");

    /* Line 312 is PUBLISHED at hpos 0 of the line after it - which, on
     * the last line of a field, is the wrap itself. */
    CHECK(run_to_wrap(&g_m), "the long field completes");
    memset(&line, 0, sizeof(line));
    CHECK(am_machine_last_row(&g_m, &line) == AM_OK && line.vpos == 312u,
          "*** the Display Representation publishes a line whose own vpos is 312 - the "
          "313th line of the long field, reaching the display path exactly as the "
          "other 312 do (ADR-0037 D5; the representation already carried the line's "
          "vpos, so nothing in it changes)");
    CHECK(line.units == 908u,
          "...and it carries 908 periods, a full 227-CCK PAL line's worth: the extra "
          "line is an ordinary line, not a fragment");
    for (i = 0u; i < line.units; i++) {
        if (line.colour[i] != 0x0F00u) {
            border_ok = 0;
        }
    }
    CHECK(border_ok,
          "*** and every one of its periods is COLOR00 - the border. VSTOP is 300 "
          "under the standard window, so line 312 is outside the vertical display "
          "window and \"COLOR00 ... is also displayed outside the defined display "
          "window, in the border area\" (F-DN4, node0067)");
}

/* ================================================================== *
 * GROUP 9 - THE COPPER ACROSS FIELDS (obligation 10, node005C)
 * ================================================================== *
 *
 * node005C, verbatim, and it is the whole technique: "This is
 * accomplished by having a separate Copper instruction list for each
 * field to manage displaying the data. To get the Copper to execute the
 * correct list, you set an interrupt to the 680x0 just after the first
 * line of the display. When the interrupt is executed, you change the
 * contents of the COP1LC location register to point to the second list.
 * Then, during the vertical blanking interval, COP1LC will be
 * automatically reset to point to the original list."
 *
 * The model's part of it is the RESTART, which R0411 already
 * implements; this group demonstrates that the whole documented
 * technique works across fields OF BOTH LENGTHS, which is what
 * ADR-0027 Decision 7's banked "interlace Copper behaviour" amounts to.
 * (The node's last sentence describes software that swaps COP1LC back
 * each field; the handler here swaps it once, which is the same
 * mechanism observed one step at a time.)
 */
#define MARK_COLOUR 0x0ABCu

static void seed_word(am_machine_t *m, uint32_t address, uint16_t value)
{
    (void)am_memory_storage_write16(&m->memory, address, value);
}

static void test_group9_copper_across_fields(void)
{
    unsigned steps = 0u;
    unsigned pass;

    printf("test_group9_copper_across_fields\n");

    CHECK(load_listing(&g_m, NULL, 0u) == AM_OK,
          "a machine boots through the reset vectors with the overlay dismissed");

    /* The 68000: lower the interrupt mask, then spin. */
    seed_word(&g_m, PROGRAM_BASE, AM_CPU_OPCODE_MOVE_SR_IMM_MATCH);
    seed_word(&g_m, PROGRAM_BASE + 2u, 0x2000u);
    seed_word(&g_m, PROGRAM_BASE + 4u, 0x60FEu);            /* BRA.S * */
    /* The level-3 autovector (vector 27, $06C - Table 6-2) and its
     * handler: clear COPER, point COP1LC at the second list, RTE. */
    (void)am_memory_storage_write32(&g_m.memory, (uint32_t)(24u + 3u) * 4u,
                                    HANDLER_FOR(3));
    seed_word(&g_m, HANDLER_FOR(3) + 0u, 0x33FCu);          /* MOVE.W #imm,(xxx).L */
    seed_word(&g_m, HANDLER_FOR(3) + 2u, (uint16_t)INT_COPER);
    seed_word(&g_m, HANDLER_FOR(3) + 4u, 0x00DFu);
    seed_word(&g_m, HANDLER_FOR(3) + 6u, 0xF09Cu);          /* -> INTREQ, clear */
    seed_word(&g_m, HANDLER_FOR(3) + 8u, 0x33FCu);
    seed_word(&g_m, HANDLER_FOR(3) + 10u, (uint16_t)((LIST2 >> 16) & 0x0007u));
    seed_word(&g_m, HANDLER_FOR(3) + 12u, 0x00DFu);
    seed_word(&g_m, HANDLER_FOR(3) + 14u, 0xF080u);         /* -> COP1LCH */
    seed_word(&g_m, HANDLER_FOR(3) + 16u, 0x33FCu);
    seed_word(&g_m, HANDLER_FOR(3) + 18u, (uint16_t)(LIST2 & 0xFFFEu));
    seed_word(&g_m, HANDLER_FOR(3) + 20u, 0x00DFu);
    seed_word(&g_m, HANDLER_FOR(3) + 22u, 0xF082u);         /* -> COP1LCL */
    seed_word(&g_m, HANDLER_FOR(3) + 24u, 0x4E73u);         /* RTE */

    /* List 1: WAIT for line 45 - "just after the first line of the
     * display", the standard window's VSTART being 44 - then MOVE
     * SET|COPER into INTREQ (node005B's own DC.W INTREQ,$8010), then
     * park. List 2: WAIT for line 50, then MOVE the mark into COLOR01. */
    list_put(&g_m, LIST1, 0u, wait_ir1(45u, 0u), wait_ir2(0x7Fu, 0xFEu));
    list_put(&g_m, LIST1, 1u, move_ir1(OFF_INTREQ), (uint16_t)(INT_SETCLR | INT_COPER));
    list_put(&g_m, LIST1, 2u, wait_ir1(0xFFu, 0xFEu), wait_ir2(0x7Fu, 0xFEu));
    list_put(&g_m, LIST2, 0u, wait_ir1(50u, 0u), wait_ir2(0x7Fu, 0xFEu));
    list_put(&g_m, LIST2, 1u, move_ir1(OFF_COLOR01), MARK_COLOUR);
    list_put(&g_m, LIST2, 2u, wait_ir1(0xFFu, 0xFEu), wait_ir2(0x7Fu, 0xFEu));

    chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTRT, 0x2C81u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTOP, 0x2CC1u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BPLCON0, (uint16_t)BPLCON0_LACE);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_INTENA,
               (uint16_t)(INT_SETCLR | INT_INTEN | INT_COPER));
    arm_copper(&g_m, LIST1);

    CHECK(am_machine_step(&g_m) == AM_OK
              && ((g_m.cpu.sr & AM_CPU_SR_IPL_MASK) >> AM_CPU_SR_IPL_SHIFT) == 0u,
          "the 68000 lowers its interrupt mask to 0, so level 3 is above it");
    CHECK(g_m.chipset.cop1lc == LIST1, "and the Copper is running the FIRST list");

    while (g_m.chipset.cop1lc != LIST2 && steps < 3000000u) {
        if (am_machine_step(&g_m) != AM_OK) {
            break;
        }
        steps++;
    }
    CHECK(g_m.chipset.cop1lc == LIST2,
          "*** THE WHOLE OF node005C's TECHNIQUE, end to end: the Copper waited for "
          "the line just after the display's first, MOVEd SET|COPER into INTREQ, "
          "Paula derived level 3, the 68000 entered the autovector at $06C and its "
          "handler \"change[s] the contents of the COP1LC location register to point "
          "to the second list\"");
    CHECK(g_m.timing.lace == 1u,
          "...on an INTERLACED machine: LACE is set, so the fields alternate under it");

    for (pass = 0u; pass < 2u; pass++) {
        uint32_t field = g_m.timing.frame;
        int was_long;

        /* THE PROBE, CLEARED - and since R0446 (ADR-0054 D1) through the
         * REGISTER PATH rather than by assigning den_color[1] directly.
         * This is a LIVE, TICKING machine, so a direct assignment would
         * change a Denise input behind the deferral's back: it survived
         * only because this scenario never reads COLOR01 (BPU = 0). The
         * write flushes, which is the contract; check 18 of
         * tests/check_denise_structure.sh now keeps that population
         * empty rather than leaving it to luck. */
        chip_write(&g_m, AM_CHIPSET_CUSTOM_COLOR01, 0x0000u);
        steps = 0u;
        while (g_m.timing.frame == field && steps < 3000000u) {
            if (am_machine_step(&g_m) != AM_OK) {
                break;
            }
            steps++;
        }
        was_long = (g_m.timing.lof == 0u);       /* the field just LEFT */
        steps = 0u;
        while (g_m.timing.vpos < 60u && steps < 3000000u) {
            if (am_machine_step(&g_m) != AM_OK) {
                break;
            }
            steps++;
        }
        CHECK(den(&g_m)->colour[1] == MARK_COLOUR,
              was_long
                  ? "*** and after the wrap out of a LONG field the restart fetches "
                    "from the SWAPPED COP1LC: the second list runs, its MOVE reaches "
                    "COLOR01, and the 313-line field changed nothing about the restart "
                    "(F-IL6: the restart is per field, whatever its length)"
                  : "*** and after the wrap out of a SHORT field likewise - the second "
                    "list runs in fields of both lengths, which is the whole of "
                    "ADR-0027 Decision 7's banked interlace Copper behaviour, taken");
    }
}

/* ================================================================== *
 * GROUP 10 - LACE = 0 INVARIANCE (obligation 1)
 * ================================================================== *
 *
 * The obligation itself is `verify`: every pre-R0431 assertion green
 * and unchanged except the named claim corrections. What a suite can
 * hold is the part that names the numbers, and one property no frozen
 * suite states in these words: with LACE never written, the flop model
 * and R0325's parity model produce THE SAME MACHINE.
 */
static void test_group10_lace_zero_invariance(void)
{
    am_timing_t t;
    uint16_t length = 0u;
    uint16_t lines = 0u;
    uint64_t i;
    int pattern_ok = 1;

    printf("test_group10_lace_zero_invariance\n");

    memset(&t, 0, sizeof(t));
    (void)am_timing_init(&t, AM_TIMING_STANDARD_PAL);
    for (i = 0u; i < (uint64_t)AM_TIMING_CCK_PER_FRAME_PAL; i++) {
        (void)am_timing_tick(&t);
    }
    CHECK(t.frame == 1u && t.cck == 70824u && t.lof == 0u && t.lace == 0u,
          "*** a PAL field with LACE = 0 is 70,824 CCK and ends with LOF = 0: 312 x "
          "227, R0430's own number, and the flop was KEPT at its power-on 0 at the "
          "wrap (C-IL3's arm as re-decided by R0565 ADR-0040 A1; was 'FORCED to 0')");
    CHECK(am_timing_lines_per_frame(&t, &lines) == AM_OK && lines == PAL_SHORT_LINES,
          "...and the field length is the standard's base with nothing added: "
          "AM_TIMING_LINES_PER_FRAME_PAL is re-documented by this release as the "
          "SHORT field's count, and base + lof is base");

    memset(&t, 0, sizeof(t));
    (void)am_timing_init(&t, AM_TIMING_STANDARD_NTSC);
    for (i = 0u; i < 262u; i++) {
        uint16_t want = ((i % 2u) == 0u) ? LINE_CCK : LINE_CCK_LONG;
        uint16_t got = 0u;

        if (am_timing_line_length(&t, &got) != AM_OK || got != want
                || t.vpos != (uint16_t)i) {
            pattern_ok = 0;
        }
        /* one whole line, whatever its length */
        do {
            (void)am_timing_tick(&t);
        } while (t.hpos != 0u);
    }
    CHECK(pattern_ok,
          "*** and with LACE = 0 the NTSC line pattern is UNCHANGED, line by line for "
          "a whole field: 227 on even vpos, 228 on odd. The flop reproduces H-1's "
          "phase exactly, because it resets to 0 and 262 is even - the "
          "indistinguishability F-IL3 argues, checked against the parity the frozen "
          "R0325 oracle still derives its positions from");
    CHECK(t.frame == 1u && t.cck == 59605u && t.long_line == 0u,
          "...and the field totals 59,605 CCK with the line flop back at its reset "
          "value, ready to open the next field on a short line");
    CHECK(am_timing_line_length(&t, &length) == AM_OK && length == LINE_CCK,
          "line 0 of the next field is short, as it has been since R0325");

    CHECK(compose(&g_m) == AM_OK && elapse(&g_m, AM_TIMING_CCK_PER_FRAME_PAL),
          "a whole composed PAL machine runs a field without a single BPLCON0 write");
    CHECK(g_m.timing.lace == 0u && g_m.timing.lof == 0u && g_m.timing.long_line == 0u
              && g_m.chipset.bplcon0 == 0u,
          "*** and the three flops are all 0 afterwards: step (0) compared BPLCON0's "
          "LACE with the clock's own `lace` at every one of 70,824 colour clocks and "
          "found them equal every time, so the setter was never called - the "
          "publish-on-change design of ratification condition C-R2");
}

/* ------------------------------------------------------------------ */

int main(void)
{
    printf("=== R0431 - Custom Chipset: interlace timing (LACE, LOF, the line flop) "
           "acceptance tests ===\n");
    printf("Ten groups, one per ADR-0040 Gate 4 obligation 1-10. Obligation 11 (the "
           "R0375\n");
    printf("per-component measurement, ratification condition C-R1) is Gate 4's "
           "hand-off:\n");
    printf("its execution is bare-metal and Francesco's alone, and nothing here "
           "attempts it.\n\n");

    test_group1_bench();
    test_group2_pal_alternation();
    test_group3_ntsc_four_fields();
    test_group4_vposr();
    test_group5_hires_two_arms();
    test_group6_per_field_events();
    test_group7_mid_field();
    test_group8_the_313th_line();
    test_group9_copper_across_fields();
    test_group10_lace_zero_invariance();

    printf("\n=== %s ===\n", (g_failures == 0) ? "ALL CHECKS PASSED" : "FAILURES");
    if (g_failures != 0) {
        printf("%d check(s) failed\n", g_failures);
        return 1;
    }
    return 0;
}
