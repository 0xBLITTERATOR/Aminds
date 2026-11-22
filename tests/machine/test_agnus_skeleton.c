/*
 * test_agnus_skeleton.c
 *
 * Host-Side Automated Validation for R0409 - Custom Chipset: THE AGNUS
 * SKELETON (ADR-0025 revision 3 + condition pass). Same tiny,
 * dependency-free [PASS]/[FAIL] style as every other test file in this
 * project.
 *
 * These tests were written BEFORE the implementation existed (Manifest
 * Sec 5.1/5.5), against
 * releases/R0409_Agnus_Beam_And_Arbiter/specs/agnus_skeleton_implementation.md
 * (S-5) and the design document
 * releases/R0409_Agnus_Beam_And_Arbiter/docs/agnus_skeleton_design.md
 * Sec 5, whose six groups are the six groups below. The file did not
 * compile until am_chipset_beam_read, am_memory_attach_timing, the
 * dmacon field and AM_CHIPSET_INT_VERTB existed, which is the point.
 *
 * What is under test - Agnus's skeleton, the first three things the
 * machine can honestly claim about the chip whose DMA clients do not
 * exist yet:
 *
 *   master clock hpos/vpos -> VHPOSR $006 / VPOSR $004        [D2]
 *   DMACON $096 SET/CLR -> stored $07FF -> DMACONR $002       [D3]
 *   frame wrap -> INTREQ bit 5 (VERTB) -> level 3 -> $06C     [D5]
 *
 * THE SUBSTRATE, NAMED (ADR-0025 D7's restatement of ADR-0023 D7's
 * rider): H-M7 - the custom-register window's ARBITRATED class - is an
 * INFERENCE, and VHPOSR is the first register in this codebase whose
 * VALUE is a function of when the cycle is granted. So every beam
 * assertion below asserts the COMPOSITION - "the value equals the
 * counters at the CCK the transfer happened on" - and never a hardcoded
 * beam position reached by counting access costs. If H-M7 is corrected,
 * the numbers these tests compute with change and the assertions stay
 * true. The ONE timing property asserted as such is the emergent
 * consequence of the R0356 parity rule, which is checked data rather
 * than a hypothesis: a CPU-visible beam read always lands on an EVEN
 * hpos.
 *
 * A SEQUENCING RULE THIS FILE OBEYS THROUGHOUT, and it is not
 * pedantry - it was a real defect caught during Gate 3. A beam read and
 * the counters its expectation is built from must NEVER appear as the
 * two operands of one expression: C leaves their evaluation order
 * unspecified, the access itself MOVES the counters, and an assertion
 * whose truth depends on which side the compiler evaluated first is an
 * assertion about the compiler. Every such check below reads into a
 * NAMED LOCAL first and compares afterwards - the same discipline
 * am_memory.c's own word path states for its two byte reads.
 *
 * H-1 (the NTSC long-line PHASE) IS NEVER ASSERTED AS FACT: the
 * long-line case below finds hpos 227 by running the clock, and derives
 * its expectation from the public am_timing_line_length() rather than
 * from any vpos parity. The static current_line_length() that holds the
 * convention is unreachable from this translation unit, deliberately.
 *
 * DESIGN Sec 5 GROUP 6 - "existing suites" - is discharged OUTSIDE this
 * file, in tests/machine/test_machine_interrupts.c and
 * tests/machine/test_memory_map.c (the three documentary casualties'
 * text) and in the six other files defining machine_wiring_is_sound.
 * The sixth group below is this file's own share of it: the eight
 * claimed addresses as one set, the bench posture, the mixed wiring
 * state the predicate exists to exclude, and the new API's argument
 * contract.
 *
 * NO ORACLE COVERS ANY OF THIS: SingleStepTests and MCL68 are CPU-only
 * and never touch $DFF000. Disclosed per R0402 S-6's precedent - the
 * acceptance evidence below is purpose-built assertions against the
 * quoted AHRM nodes of the release's own research record F-AG1..F-AG20.
 */
#include "aminds/am_machine.h"
#include "aminds/am_bus.h"
#include "aminds/am_chipset.h"
#include "aminds/am_timing.h"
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
 * THE EIGHT CLAIMED ADDRESSES after this release (ADR-0025 D1 joining
 * ADR-0023 D2's four), spelled once. Five read-only and three
 * write-only: each responds in its documented direction and falls to
 * the window's placeholder in the other.
 */
#define REG_DMACONR  0x00DFF002u   /* R - R0409 */
#define REG_VPOSR    0x00DFF004u   /* R - R0409 */
#define REG_VHPOSR   0x00DFF006u   /* R - R0409 */
#define REG_INTENAR  0x00DFF01Cu   /* R - R0407 */
#define REG_INTREQR  0x00DFF01Eu   /* R - R0407 */
#define REG_DMACON   0x00DFF096u   /* W - R0409 */
#define REG_INTENA   0x00DFF09Au   /* W - R0407 */
#define REG_INTREQ   0x00DFF09Cu   /* W - R0407 */

/* The two the ADR deliberately does NOT claim (Decision 4), and one
 * that no release has claimed at all - H-M2's no-mirrors stance still
 * covers the rest of the window. */
#define REG_VPOSW    0x00DFF02Au
#define REG_VHPOSW   0x00DFF02Cu
#define REG_RESERVED 0x00DFF1F6u   /* R0427: the permanent witness (see below) */

/* Chip-RAM layout, copied from test_machine_interrupts.c so the VERTB
 * chain below enters through a handler of its own. */
#define PROGRAM_BASE  0x00000100u
#define HANDLER_BASE  0x00000200u
#define HANDLER_FOR(level)  (HANDLER_BASE + ((uint32_t)(level) * 16u))
#define INITIAL_SSP   0x00000300u

/* VERTB is INTREQ bit 5, level 3 (F-AG8 / F-II5). Spelled as a literal
 * here rather than imported from am_chipset.h: a test that takes its
 * oracle from the implementation proves nothing. */
#define VERTB_BIT     0x0020u

/* R0413's casualty repair, below at test_vertb_chain: AUD0-AUD3 are
 * INTREQ bits 7-10 (node016B / F-II5's level-4 row). Spelled as a
 * literal for VERTB_BIT's own reason - a test that takes its oracle
 * from the implementation proves nothing. */
#define AUD_BITS      0x0780u

/* --- Bus-path helpers, as R0407's suite spells them ---------------------- *
 *
 * Every probe is a TIMED access (ADR-0015 Decision 3): the custom
 * register window is a device window and the untimed storage sextet
 * refuses those by design (ADR-0016 U6), so the timed path is the only
 * path to the chips - which is exactly the routing under test.
 */
static uint16_t bus_read16(am_machine_t *m, uint32_t address)
{
    uint16_t value = 0xEEEEu;

    if (am_memory_read16(&m->memory, address, &value) != AM_OK) {
        return 0xEEEEu; /* a poison the assertions cannot mistake for $0000 */
    }
    return value;
}

static uint8_t bus_read8(am_machine_t *m, uint32_t address)
{
    uint8_t value = 0xEEu;

    if (am_memory_read8(&m->memory, address, &value) != AM_OK) {
        return 0xEEu;
    }
    return value;
}

static am_status_t bus_write16(am_machine_t *m, uint32_t address, uint16_t value)
{
    return am_memory_write16(&m->memory, address, value);
}

static am_status_t bus_write8(am_machine_t *m, uint32_t address, uint8_t value)
{
    return am_memory_write8(&m->memory, address, value);
}

/*
 * THE COMPOSITIONS, as the test's own oracle - transcribed from F-AG7's
 * bit layouts and node00A2's chip-ID field (F-AG16), not imported from
 * am_chipset.c.
 *
 *   VHPOSR = V7-V0 : H8-H1   (H8-H1 IS the CCK index - "horizontal
 *                             resolution is 1/160th of the screen
 *                             width" = 280 ns = one colour clock, and
 *                             there is no H0 bit)
 *   VPOSR  = LOF(15) : chip ID(14-8) : zeros(7-1) : V8(0)
 *
 * with LOF 0 - the SHORT field, ADR-0040 - and the chip ID per profile
 * - PAL $00, NTSC $10
 * (I-8 on node00A2). Both take the counters they are handed, so a test
 * calls them with the counters the machine was at WHEN THE TRANSFER
 * HAPPENED, never with a position predicted from an access cost.
 */
static uint16_t expected_vhposr(uint16_t vpos, uint16_t hpos)
{
    return (uint16_t)(((vpos & 0x00FFu) << 8) | (hpos & 0x00FFu));
}

static uint16_t expected_vposr(am_timing_standard_t standard, uint16_t vpos)
{
    uint16_t chip_id = (standard == AM_TIMING_STANDARD_NTSC) ? 0x10u : 0x00u;

    return (uint16_t)((0u << 15)                     /* LOF 0 - the short field,
                                                      * ADR-0040: this suite never
                                                      * writes LACE, so its every
                                                      * field is the short one */
                      | ((uint16_t)chip_id << 8)     /* bits 14-8, per profile */
                      | ((vpos >> 8) & 0x0001u));    /* V8 */
}

/*
 * PARK THE COPPER (added by R0411, ADR-0027, and the reason is worth
 * the paragraph because it is the release's own disclosed hazard
 * arriving in this suite's lap).
 *
 * Two assertions below turn on EVERY DMACON bit - once to prove the
 * register's stored width is exactly $07FF, once to prove the frame
 * wrap latches VERTB whatever DMACON holds. Neither is about DMA
 * behaviour, and when they were written (R0409) no enable bit gated
 * anything at all. Since R0411, bit 7 is COPEN: setting it together
 * with DMAEN on a freshly reset machine starts the Copper at PC 0 in
 * ZEROED chip RAM, where every instruction decodes as MOVE to offset
 * $000 - a destination the CDANG gate blocks, so the write is
 * suppressed and the Copper CONTINUES (convention CC-18), claiming
 * EVERY even colour clock for ever and re-armed each frame by the
 * vertical-blank reload, since COP1LC is zero too. That is ADR-0027's
 * own Sec 24.3 row, and it is faithful: F-CP8's "steals memory cycles
 * from ... the 680x0". It also means the next ARBITRATED CPU access
 * never returns.
 *
 * So this suite gives the Copper the manual's own documented stop
 * idiom before it enables anything - `WAIT $FFFF,$FFFE`, which is never
 * satisfied because the largest beam composite that can ever appear is
 * $FFE2 (node004B). The Copper fetches it, parks off the bus after two
 * slots, and every number in this file is untouched. NOTHING about the
 * assertions changed; what changed is that turning on a DMA channel now
 * means something, which is exactly what the milestone is for.
 */
#define COPPER_PARK_LIST 0x00001800u

static void park_the_copper(am_machine_t *m)
{
    (void)am_memory_storage_write16(&m->memory, COPPER_PARK_LIST, 0xFFFFu);
    (void)am_memory_storage_write16(&m->memory, COPPER_PARK_LIST + 2u, 0xFFFEu);
    (void)am_chipset_custom_write(&m->chipset, AM_CHIPSET_CUSTOM_COP1LCH, 0x0000u);
    (void)am_chipset_custom_write(&m->chipset, AM_CHIPSET_CUSTOM_COP1LCL,
                                  (uint16_t)(COPPER_PARK_LIST & 0xFFFEu));
    (void)am_chipset_custom_strobe(&m->chipset, AM_CHIPSET_CUSTOM_COPJMP1);
}

/* --- Clock-driving helpers ---------------------------------------------- *
 *
 * Machine time is advanced ONLY through the bus (ADR-0013 Decision 1 /
 * Decision 3(d)): nothing here writes timing.hpos or timing.vpos, which
 * is also the property Decision 4 turns into a register decision. One
 * colour clock at a time, so no assertion below rests on arithmetic
 * over line lengths - the loop simply stops when the beam is where the
 * test wants it.
 */
static int elapse_to_beam(am_machine_t *m, uint16_t vpos, uint16_t hpos)
{
    uint32_t guard = 2u * (uint32_t)AM_TIMING_CCK_PER_FRAME_PAL;

    if (am_bus_settle(&m->bus, &m->memory) != AM_OK) {
        return 0;
    }
    while (guard-- > 0u) {
        if (m->timing.vpos == vpos && m->timing.hpos == hpos) {
            return 1;
        }
        if (am_bus_elapse(&m->bus, 1u, &m->memory) != AM_OK) {
            return 0;
        }
    }
    return 0;
}

static int elapse_to_hpos(am_machine_t *m, uint16_t hpos)
{
    uint32_t guard = 2u * (uint32_t)AM_TIMING_CCK_PER_FRAME_PAL;

    if (am_bus_settle(&m->bus, &m->memory) != AM_OK) {
        return 0;
    }
    while (guard-- > 0u) {
        if (m->timing.hpos == hpos) {
            return 1;
        }
        if (am_bus_elapse(&m->bus, 1u, &m->memory) != AM_OK) {
            return 0;
        }
    }
    return 0;
}

/* --- State equality (ADR-0015 Decision 8; ADR-0025's eighth helper) ------ *
 *
 * Copied field for field rather than shared through a header, the same
 * deliberate duplication every whole-machine suite in this project
 * carries. The chipset memcmp covers R0409's new `dmacon` for nothing,
 * which is exactly why ADR-0025 required it to be a scalar (Alternative
 * B: no pointer may ever enter am_chipset_t).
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
        return 0;
    }
    if (memcmp(a->memory.chip, b->memory.chip, sizeof(a->memory.chip)) != 0) {
        return 0;
    }
    if (memcmp(a->memory.rom, b->memory.rom, sizeof(a->memory.rom)) != 0) {
        return 0;
    }
    if (memcmp(a->memory.slow, b->memory.slow, sizeof(a->memory.slow)) != 0) {
        return 0;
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
    if (a->bus.prev_ipl != b->bus.prev_ipl) {
        return 0;
    }
    if (a->bus.external_ipl != b->bus.external_ipl) {
        return 0; /* R0407 (ADR-0023 D4): the connector's raw drive */
    }
    if (a->bus.cpu_req_cck != b->bus.cpu_req_cck || a->bus.cpu_req_end != b->bus.cpu_req_end) {
        return 0; /* R0563 (ADR-0023 Amendment A2, G2 C-3): the 68000's sample point - the last bus cycle's request
                   * CCK and the step-end stamp - named here because the bus is compared field by field (R0407's
                   * predicate rule: every file that compares external_ipl compares these too). */
    }
    return 1;
}

/*
 * The wiring topology, per instance - the checked fact that licenses
 * excluding the wiring pointers from machine_state_equal above.
 *
 * R0409 (ADR-0025 Consequences) adds memory's THIRD pointer, and adds
 * it as an IDENTITY rather than as a non-NULL test: the hazard the
 * predicate has to exclude is not an absent clock but a DIFFERENT one -
 * memory->timing diverging from memory->bus->timing would give the beam
 * registers a clock the arbitration did not run on. This is the seventh
 * of the eight helpers; all eight learn the clause together.
 */
static int machine_wiring_is_sound(const am_machine_t *m)
{
    return m->memory.bus == &m->bus
        && m->memory.chipset == &m->chipset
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

/* --- Seeding helpers, copied from test_machine_interrupts.c -------------- */

static void seed_word(am_machine_t *m, uint32_t address, uint16_t value)
{
    am_memory_storage_write16(&m->memory, address, value);
}

static void seed_machine(am_machine_t *m)
{
    uint8_t level;
    uint32_t offset;

    am_machine_init(m);
    for (level = 1u; level <= 7u; level++) {
        am_memory_storage_write32(&m->memory, (uint32_t)(24u + level) * 4u,
                                  HANDLER_FOR(level));
        for (offset = 0u; offset < 16u; offset += 2u) {
            seed_word(m, HANDLER_FOR(level) + offset, AM_CPU_OPCODE_NOP);
        }
    }
}

static am_status_t machine_reset_dismissing_overlay(am_machine_t *m)
{
    unsigned char vector_image[8];
    am_status_t status;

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
    return am_memory_set_overlay(&m->memory, 0);
}

static void seed_move_to_sr(am_machine_t *m, uint32_t address, uint16_t new_sr)
{
    seed_word(m, address, AM_CPU_OPCODE_MOVE_SR_IMM_MATCH);
    seed_word(m, address + 2u, new_sr);
}

static uint8_t mask_of(const am_machine_t *m)
{
    return (uint8_t)((m->cpu.sr & AM_CPU_SR_IPL_MASK) >> AM_CPU_SR_IPL_SHIFT);
}

static uint8_t paula_level(const am_machine_t *m)
{
    uint8_t level = 0xFFu;

    if (am_chipset_ipl(&m->chipset, &level) != AM_OK) {
        return 0xFFu;
    }
    return level;
}

/* Composes a machine whose first step lowers the mask to 0, so every
 * level 1-7 is then strictly above it. */
static void compose_with_mask_zero(am_machine_t *m)
{
    seed_machine(m);
    seed_move_to_sr(m, PROGRAM_BASE, 0x2000u);
    seed_word(m, PROGRAM_BASE + 4u, AM_CPU_OPCODE_NOP);
    seed_word(m, PROGRAM_BASE + 6u, AM_CPU_OPCODE_NOP);
    seed_word(m, PROGRAM_BASE + 8u, AM_CPU_OPCODE_NOP);
    seed_word(m, PROGRAM_BASE + 10u, AM_CPU_OPCODE_NOP);
    (void)machine_reset_dismissing_overlay(m);
    (void)am_machine_step(m);
}

/* Composes a plain machine on a named profile and resets it. */
static void compose_profile(am_machine_t *m, const am_machine_profile_t *profile)
{
    am_machine_init_with_profile(m, profile);
    (void)am_machine_reset(m);
}

/* ------------------------------------------------------------------ */
/* 1. The beam (design Sec 5.1; ADR-0025 Decision 2)                  */
/* ------------------------------------------------------------------ */

static void test_the_beam_registers(void)
{
    static am_machine_t m;
    static am_memory_t bench;
    uint16_t w = 0u;
    uint16_t first = 0u;
    uint16_t second = 0u;
    uint16_t vpos_at_transfer = 0u;
    uint16_t hpos_at_transfer = 0u;
    uint32_t lw = 0u;
    uint16_t line_length = 0u;
    int all_even = 1;
    int moved = 0;
    unsigned i;

    printf("test_the_beam_registers\n");
    memset(&m, 0, sizeof(m));
    memset(&bench, 0, sizeof(bench));
    compose_profile(&m, &am_machine_profile_a500_pal);

    /*
     * THE COMPOSITION, at the instant of the transfer. An ARBITRATED
     * cycle leaves its two colour clocks as DEBT, so when the accessor
     * returns the clock still stands at the CCK the transfer happened
     * on - which is what makes "the value equals the counters" a
     * checkable claim rather than a prediction.
     */
    CHECK(elapse_to_beam(&m, 3u, 40u), "the beam is driven to line 3, slot 40");
    w = bus_read16(&m, REG_VHPOSR);
    vpos_at_transfer = m.timing.vpos;
    hpos_at_transfer = m.timing.hpos;
    CHECK(w == expected_vhposr(vpos_at_transfer, hpos_at_transfer),
          "*** VHPOSR $DFF006 IS the master clock's own counters - V7-V0 : H8-H1, "
          "composed at the CCK the transfer happened on (F-AG7)");
    CHECK((hpos_at_transfer & 1u) == 0u,
          "*** and the transfer happened on an EVEN hpos - the emergent observable of "
          "the R0356 parity rule: \"the 68000 uses only the even-numbered memory access "
          "cycles\" (F-AG3), so no CPU-visible beam read can ever see an odd one");
    CHECK((w >> 8) == 3u && (w & 0x00FFu) == hpos_at_transfer,
          "the high byte carries the line (3) and the low byte the colour-clock slot - "
          "H8-H1 is the CCK index, no H0 bit exists");

    /* The same read one line later moves, which is the whole of what
     * "live" means here. */
    CHECK(elapse_to_beam(&m, 4u, 40u), "the beam is driven one line on");
    first = w;
    w = bus_read16(&m, REG_VHPOSR);
    CHECK(w == expected_vhposr(m.timing.vpos, m.timing.hpos) && w != first,
          "*** VHPOSR moved with the beam - a LIVE register, not a placeholder that "
          "happens to read the same value twice");
    (void)am_bus_settle(&m.bus, &m.memory);

    /*
     * V8 - the reason VPOSR exists at all. On PAL, vpos >= 256 is
     * reachable (312 lines), and it is the ONE beam value the old
     * $DFF004 placeholder could never have produced.
     */
    CHECK(bus_read16(&m, REG_VPOSR) == 0x0000u,
          "at vpos < 256 a PAL VPOSR reads $0000 - LOF 0, the short field (ADR-0040; "
          "R0409's interpretation I-6 discharged there, the value unchanged), chip ID "
          "$00 (I-8, "
          "node00A2's PAL Agnus 8367/8371), bits 7-1 zero, V8 clear: byte-identical to "
          "the placeholder it replaced, which is why liveness is proven elsewhere");
    (void)am_bus_settle(&m.bus, &m.memory);
    CHECK(elapse_to_beam(&m, 261u, 8u), "the beam is driven to line 261 - V8 set");
    w = bus_read16(&m, REG_VPOSR);
    CHECK(w == expected_vposr(AM_TIMING_STANDARD_PAL, m.timing.vpos) && w == 0x0001u,
          "*** VPOSR reads $0001 at vpos 261 - bit 0 is V8, \"allows PAL line counts "
          "(313) to appear\" (F-AG7). A value the placeholder could not fake: liveness, "
          "assertable");
    w = bus_read16(&m, REG_VHPOSR);
    CHECK(w == expected_vhposr(m.timing.vpos, m.timing.hpos)
              && (m.timing.vpos & 0x00FFu) == 5u,
          "and VHPOSR's V7-V0 carries the low eight bits of 261 ($05) at the same "
          "moment - the two registers are two views of one counter pair");
    (void)am_bus_settle(&m.bus, &m.memory);

    /* Node018A's own worked example, run as a composition check rather
     * than as a beam position: V = 261 with hpos 0 encodes as $0500 in
     * VHPOSR, and the light-pen node's $10500 long word is VPOSR $0001
     * over it. Nothing here depends on where the beam is. */
    CHECK(expected_vhposr(261u, 0u) == 0x0500u
              && expected_vposr(AM_TIMING_STANDARD_PAL, 261u) == 0x0001u,
          "node018A's worked example ($10500 => V = 261) reproduces exactly under this "
          "release's composition - the oracle checks itself against the source");

    /*
     * THE LONG WORD (F-AG7: "The address pairs VPOSR,VHPOSR ... can be
     * read from and written to as long words, with the most significant
     * addresses being VPOSR"). Two word cycles, per ADR-0016 U1 -
     * DISCLOSED, not invented: hpos advances between them, exactly as
     * it does on hardware.
     */
    CHECK(elapse_to_beam(&m, 7u, 100u), "the beam is driven to line 7, slot 100");
    CHECK(am_memory_read32(&m.memory, REG_VPOSR, &lw) == AM_OK,
          "a 32-bit read at $DFF004 is accepted");
    first = (uint16_t)(lw >> 16);
    second = (uint16_t)(lw & 0xFFFFu);
    CHECK(first == expected_vposr(AM_TIMING_STANDARD_PAL, m.timing.vpos),
          "the long word's HIGH half is VPOSR - \"the most significant addresses being "
          "VPOSR\" (F-AG7)");
    CHECK(second == expected_vhposr(m.timing.vpos, m.timing.hpos),
          "*** and its LOW half is VHPOSR composed at the SECOND cycle's own grant - "
          "the two words are read a cycle apart and no atomicity is invented");
    CHECK((second & 0x00FFu) > 100u,
          "hpos really did advance between the two cycles - the disclosed consequence "
          "of the per-cycle resolution, stated in the design Sec 4");
    (void)am_bus_settle(&m.bus, &m.memory);

    /*
     * THE EVEN-hpos OBSERVABLE, as a property rather than as one
     * sample: whatever slot the beam is on when a read is issued, the
     * ARBITRATED grant lands on an even one.
     */
    for (i = 0u; i < 24u; i++) {
        (void)am_bus_settle(&m.bus, &m.memory);
        (void)am_bus_elapse(&m.bus, i, &m.memory);         /* both parities, every phase */
        w = bus_read16(&m, REG_VHPOSR);
        if (w != expected_vhposr(m.timing.vpos, m.timing.hpos)) {
            all_even = 0;
        }
    }
    CHECK(all_even,
          "*** twenty-four beam reads issued from every slot parity and every E phase "
          "ALL composed correctly at the slot of their grant - R0506: the grant lands "
          "on the first open slot of either parity, so the read sees the beam where "
          "it was issued (the even-landing rule of F-AG3 retired with H-3)");
    (void)am_bus_settle(&m.bus, &m.memory);

    /*
     * THE LONG LINE (Gate 2 condition 5), on NTSC, through
     * am_chipset_beam_read DIRECTLY - because slot 227 is odd and the
     * bus can never grant it. The expectation is DERIVED from the
     * public am_timing_line_length(): this suite must not assert H-1's
     * phase, only that the line the beam reached is in fact a long one.
     */
    {
        static am_machine_t ntsc;

        memset(&ntsc, 0, sizeof(ntsc));
        compose_profile(&ntsc, &am_machine_profile_a500_ntsc);
        w = bus_read16(&ntsc, REG_VPOSR);
        CHECK(w == 0x1000u
                  && w == expected_vposr(AM_TIMING_STANDARD_NTSC, ntsc.timing.vpos),
              "*** an NTSC machine's VPOSR reads $1000 at vpos < 256 - chip ID $10, "
              "\"8361 (regular NTSC) or 8370 (fat NTSC) = 10 for NTSC Agnus\" (F-AG16, "
              "node00A2). The ONE value that differs between the two profiles");
        (void)am_bus_settle(&ntsc.bus, &ntsc.memory);
        CHECK(elapse_to_hpos(&ntsc, 227u),
              "the NTSC beam is driven to slot 227 - reachable only on a long line");
        CHECK(am_timing_line_length(&ntsc.timing, &line_length) == AM_OK
                  && line_length == AM_TIMING_LINE_CCK_LONG,
              "and the line it is on IS a long one, DERIVED from the public "
              "am_timing_line_length() - H-1's phase is never asserted here");
        CHECK(am_chipset_beam_read(&ntsc.chipset, &ntsc.timing,
                                   AM_CHIPSET_CUSTOM_VHPOSR, &w) == AM_OK
                  && w == expected_vhposr(ntsc.timing.vpos, 227u)
                  && (w & 0x00FFu) == 227u,
              "*** VHPOSR encodes the long line's slot 227 with NO special case - eight "
              "bits carry 0..255 and H8-H1 is the CCK index (F-AG11's 0-$E3)");
        {
            uint16_t unreachable = expected_vhposr(ntsc.timing.vpos, 227u);

            CHECK(ntsc.timing.hpos == 227u,
                  "the clock is still standing on slot 227 - the direct read cost "
                  "nothing, because reading the beam is not a bus cycle");
            CHECK(bus_read16(&ntsc, REG_VHPOSR) == unreachable,
                  "...and the same read THROUGH THE BUS now sees it too - R0506: slot 227 "
                  "is open (no fixed channel, no claimant), so the grant lands on it and "
                  "the transfer reads 227 (F-AG3's 'unreachable' was H-3's parity)");
        }
    }

    /*
     * BENCH POSTURE, as a CONTRAST that can fail (NF-4). PAL VPOSR at
     * vpos < 256 is $0000 either way, so the contrast is carried by
     * VHPOSR: the composed machine's moves, the bench memory's does not.
     */
    CHECK(am_memory_init(&bench) == AM_OK
              && bench.chipset == NULL && bench.timing == NULL,
          "a bench memory initializes with NO chipset and NO clock attached - both "
          "zero-init values, stated rather than defaulted");
    moved = 0;
    for (i = 0u; i < 8u; i++) {
        uint16_t bench_value = 0xEEEEu;

        (void)am_bus_settle(&m.bus, &m.memory);
        (void)am_bus_elapse(&m.bus, 13u, &m.memory);
        if (am_memory_read16(&bench, REG_VHPOSR, &bench_value) != AM_OK
                || bench_value != 0x0000u) {
            moved = 1;   /* the bench must NOT move */
        }
        if (bus_read16(&m, REG_VHPOSR) == 0x0000u) {
            moved = 1;   /* the composed machine must */
        }
    }
    CHECK(!moved,
          "*** eight rounds: the bench memory's VHPOSR stayed $0000 every time and the "
          "composed machine's was never $0000 - the placeholder and the live register "
          "are told apart by an assertion that CAN fail");
    (void)am_bus_settle(&m.bus, &m.memory);
}

/* ------------------------------------------------------------------ */
/* 2. DMACON / DMACONR (design Sec 5.2; ADR-0025 Decision 3)          */
/* ------------------------------------------------------------------ */

static void test_dmacon_protocol(void)
{
    static am_machine_t m;
    static am_memory_t bench;
    uint16_t value = 0u;

    printf("test_dmacon_protocol\n");
    memset(&m, 0, sizeof(m));
    memset(&bench, 0, sizeof(bench));
    compose_profile(&m, &am_machine_profile_a500_pal);
    /*
     * R0411: parked BEFORE the first DMACON write, not before the
     * widest one, because the hazard is CUMULATIVE - this function sets
     * DMAEN with $8210 and adds COPEN with $8080 two assertions later,
     * and it is the PAIR that starts a runaway. See park_the_copper.
     */
    park_the_copper(&m);

    CHECK(bus_read16(&m, REG_DMACONR) == 0x0000u && m.chipset.dmacon == 0x0000u,
          "a reset machine's DMACONR reads $0000 - convention CC-13 over a genuine "
          "silence: node0171 sources THAT the chipset resets, no cached node states "
          "DMACON's power-on value");

    /* F-AG5 / node0166: one SET/CLR protocol for the interrupt
     * registers "as well as the DMA control register". */
    CHECK(bus_write16(&m, REG_DMACON, 0x8210u) == AM_OK
              && bus_read16(&m, REG_DMACONR) == 0x0210u,
          "*** DMACON := $8210 SETS DMAEN (9) and DSKEN (4) - bit 15 is the protocol "
          "bit and is never stored (F-AG5: \"bits written with a zero are unchanged\")");
    CHECK(bus_write16(&m, REG_DMACON, 0x8080u) == AM_OK
              && bus_read16(&m, REG_DMACONR) == 0x0290u,
          "a second SET adds COPEN (7) and leaves the two already set alone - the "
          "0-bits are untouched, which is what lets two programs share one register");
    CHECK(bus_write16(&m, REG_DMACON, 0x0200u) == AM_OK
              && bus_read16(&m, REG_DMACONR) == 0x0090u,
          "*** DMACON := $0200 CLEARS DMAEN only - bit 15 clear means the written "
          "1-bits are cleared, and the rest of the register does not move");
    CHECK(bus_write16(&m, REG_DMACON, 0x0000u) == AM_OK
              && bus_read16(&m, REG_DMACONR) == 0x0090u,
          "a write of $0000 changes nothing at all - no 1-bits, no effect");

    /* The stored width, interpretation-free: F-AG5's own bit list ends
     * at BLTPRI (10), so bits 10-0 are the register and nothing else. */
    CHECK(bus_write16(&m, REG_DMACON, 0xFFFFu) == AM_OK
              && bus_read16(&m, REG_DMACONR) == 0x07FFu,
          "*** a SET of every bit stores exactly $07FF - BLTPRI(10), DMAEN(9), "
          "BPLEN(8), COPEN(7), BLTEN(6), SPREN(5), DSKEN(4), AUD3-0(3-0) and nothing "
          "above them (F-AG5's Table 7-6)");
    CHECK((bus_read16(&m, REG_DMACONR) & 0x4000u) == 0u,
          "*** BBUSY (bit 14) reads 0 - interpretation I-7, SOURCED: the flag \"is set "
          "when a blit is in progress\" (F-AG17, node0123) and no blitter exists to "
          "start one");
    CHECK((bus_read16(&m, REG_DMACONR) & 0x2000u) == 0u,
          "*** BZERO (bit 13) reads 0 - I-7's second half: the flag \"is only valid "
          "after the blitter has completed its operation\" (F-AG18, node0126), and 0 is "
          "the deterministic rendering of a read the source calls invalid");
    CHECK((bus_read16(&m, REG_DMACONR) & 0x1800u) == 0u,
          "bits 12-11 read 0 - unassigned in Table 7-6, write-ignored and read-zero");
    CHECK((bus_read16(&m, REG_DMACONR) & 0x8000u) == 0u,
          "bit 15 reads 0 under the CC-8 precedent - the SET/CLR bit is protocol and "
          "never reaches storage, so the read is clean by construction");
    CHECK(bus_write16(&m, REG_DMACON, 0x9800u) == AM_OK
              && bus_read16(&m, REG_DMACONR) == 0x07FFu,
          "a SET aimed at bits 12-11 alone stores nothing and disturbs nothing - the "
          "unassigned bits are inert in both directions");
    CHECK(bus_write16(&m, REG_DMACON, 0x07FFu) == AM_OK
              && bus_read16(&m, REG_DMACONR) == 0x0000u,
          "and a CLR of every stored bit empties the register again");

    /* Direction, exactly as ADR-0023 D2 rules it for the other six. */
    CHECK(bus_write16(&m, REG_DMACON, 0x8155u) == AM_OK
              && bus_read16(&m, REG_DMACON) == 0x0000u,
          "*** READING the write-only $DFF096 gives the window's placeholder $0000, not "
          "the register - H-M2's stance applied to DIRECTION");
    CHECK(bus_write16(&m, REG_DMACONR, 0x8FFFu) == AM_OK
              && bus_read16(&m, REG_DMACONR) == 0x0155u,
          "and WRITING the read-only $DFF002 changes nothing - DMACONR still reads the "
          "$0155 the last legal write left");

    /* The lane rule (ADR-0023 D2), whose primary-source consumer is
     * node02D3's own MOVE.B VHPOSR(a0),d6. */
    CHECK(bus_read8(&m, REG_DMACONR) == 0x01u
              && bus_read8(&m, REG_DMACONR + 1u) == 0x55u,
          "*** a BYTE read takes the addressed lane - even byte = D15-8, odd byte = "
          "D7-0 (ADR-0023 D2; Commodore's own MOVE.B VHPOSR(a0),d6 at node02D3 is the "
          "primary-source consumer of exactly this rule)");
    CHECK(bus_write8(&m, REG_DMACON, 0x81u) == AM_OK
              && bus_read16(&m, REG_DMACONR) == 0x0155u,
          "a BYTE write to $DFF096 is IGNORED - convention CC-7, the genuine silence: "
          "no cached node states what a byte write to a custom register does");
    {
        uint8_t lane = bus_read8(&m, REG_VHPOSR);

        CHECK(lane == (uint8_t)(expected_vhposr(m.timing.vpos, m.timing.hpos) >> 8),
              "...and the same lane rule reaches the BEAM: a byte read at the even "
              "address $DFF006 returns V7-V0, which is what node02D3's code does");
    }

    /* Reset (CC-13), and the interrupt registers' independence. */
    CHECK(bus_write16(&m, REG_INTENA, 0xC000u) == AM_OK
              && bus_write16(&m, REG_DMACON, 0x83FFu) == AM_OK
              && paula_level(&m) == 0u,
          "a DMACON write re-runs the level derivation and derives the SAME level - a "
          "new CALLER of ADR-0023 D3's second derivation point, not a new point");
    CHECK(am_machine_reset(&m) == AM_OK
              && m.chipset.dmacon == 0x0000u && bus_read16(&m, REG_DMACONR) == 0x0000u,
          "*** a machine reset zeroes DMACON - node0171's \"works much like external "
          "reset or power on\" governs the whole chipset, and CC-13 supplies the value "
          "the sources do not");

    /* Bench posture (ADR-0025 D1 inheriting ADR-0023 D2's terms). */
    CHECK(am_memory_init(&bench) == AM_OK
              && am_memory_read16(&bench, REG_DMACONR, &value) == AM_OK
              && value == 0x0000u,
          "DMACONR reads $0000 on a bench memory - no chipset, no Agnus, the window's "
          "own placeholder");
    CHECK(am_memory_write16(&bench, REG_DMACON, 0xFFFFu) == AM_OK
              && am_memory_read16(&bench, REG_DMACONR, &value) == AM_OK
              && value == 0x0000u,
          "and a bench DMACON write is swallowed by the same placeholder");

    /* Stated plainly, because ADR-0025 D3 requires it to be: nothing is
     * gated yet. The bit is real, its consumer is not. */
    CHECK(bus_write16(&m, REG_DMACON, 0x8200u) == AM_OK
              && bus_read16(&m, REG_DMACONR) == 0x0200u,
          "DMAEN can be set...");
    {
        uint64_t before = m.timing.cck;

        (void)am_bus_settle(&m.bus, &m.memory);
        before = m.timing.cck;
        (void)am_memory_read16(&m.memory, 0x000000u, &value);
        (void)am_bus_settle(&m.bus, &m.memory);
        CHECK(m.timing.cck - before <= 3u,
              "*** ...and it gates NOTHING this release: a chip-RAM access costs what "
              "it cost before, because no production path consults any DMA enable bit. "
              "The register is stored and readable; the channels that will consult it "
              "do not exist (ADR-0025 D3, stated rather than pretended)");
    }
}

/* ------------------------------------------------------------------ */
/* 3. VERTB (design Sec 5.3; ADR-0025 Decision 5)                     */
/* ------------------------------------------------------------------ */

static void test_vertb_chain(void)
{
    static am_machine_t m;

    printf("test_vertb_chain\n");
    memset(&m, 0, sizeof(m));
    compose_profile(&m, &am_machine_profile_a500_pal);

    /* Sec 24.3's disclosed first-frame gap, asserted rather than
     * hidden: reset ends at CCK 20, so the chipset never observes CCK 0
     * and no VERTB latches in frame 0. */
    CHECK(m.timing.cck == 20u && m.timing.vpos == 0u && m.timing.hpos == 20u,
          "the machine leaves reset at CCK 20, on line 0 slot 20 (ADR-0015 D9)");
    CHECK((m.chipset.intreq & VERTB_BIT) == 0u,
          "*** no VERTB has latched: the chipset never observed CCK 0, so the first "
          "frame has no wrap of its own - the Sec 24.3 gap, disclosed, not hidden");

    CHECK(elapse_to_beam(&m, 311u, 226u),
          "machine time is advanced to the last colour clock of the last PAL line");
    CHECK((m.chipset.intreq & VERTB_BIT) == 0u,
          "one colour clock before the wrap, VERTB is still clear");
    CHECK(am_bus_elapse(&m.bus, 1u, &m.memory) == AM_OK
              && m.timing.vpos == 0u && m.timing.hpos == 0u && m.timing.frame == 1u,
          "one more colour clock wraps the frame");
    CHECK((m.chipset.intreq & VERTB_BIT) != 0u,
          "*** and VERTB latched AT the wrap - \"causes an interrupt at line 0 (start "
          "of vertical blank)\" (F-AG8, node0169). The latch instant is the wrap's own "
          "definition: event-accurate");
    CHECK(m.chipset.intena == 0x0000u,
          "*** it latched with INTENA at $0000 - a request latches regardless of the "
          "enable mask (the R0407 model: INTENA gates PRESENTATION, never latching)");
    CHECK(m.chipset.dmacon == 0x0000u,
          "*** and with DMACON at $0000 - a DERIVATION, stated: Table 7-6 enumerates "
          "what DMAEN enables (\"the channels at bits 8-0\") and the beam counter is "
          "not among them, so the frame wrap fires whatever DMACON holds");
    CHECK(paula_level(&m) == 0u,
          "no level is presented yet - INTEN is clear, so the latch is pending and "
          "invisible to the CPU");

    /* The same latch, with every DMA channel enabled: the derivation
     * above, checked in the other direction. R0411: the Copper is
     * parked first - see park_the_copper. */
    park_the_copper(&m);
    CHECK(bus_write16(&m, REG_INTREQ, VERTB_BIT) == AM_OK
              && bus_write16(&m, REG_DMACON, (uint16_t)(0x8000u | 0x07FFu)) == AM_OK
              && (m.chipset.intreq & VERTB_BIT) == 0u,
          "the bit is cleared by hand and every DMA channel is enabled");
    CHECK(elapse_to_beam(&m, 0u, 0u) && (m.chipset.intreq & VERTB_BIT) != 0u,
          "*** the next frame wrap latches VERTB again with DMACON at $07FF - enabled "
          "or disabled, the beam counter wraps either way");

    /*
     * A latch has many writers (ADR-0025 D5): the software route to
     * bit 5 is a CAPABILITY, verified once, not a second source.
     *
     * R0413's PREDICTED CASUALTY, REPAIRED HERE AND REPORTED. ADR-0029's
     * Consequences named this exact assertion in advance (F-15), and it
     * is the only one in the corpus that broke. The CHECK above enables
     * EVERY DMA channel, which since R0413 includes AUD3-AUD0: the four
     * audio channels arm on their zeroed registers, leave idle, fetch
     * from address 0 at their own slots ($0D-$13) and each raises its
     * LATCH INTERRUPT - INTREQ bits 7-10 - during the frame that CHECK
     * elapses. Nothing about VERTB changed.
     *
     * THE REPAIR MASKS THE EXPECTATION RATHER THAN PARKING THE
     * CHANNELS, and the choice is the smaller of the two: parking would
     * have to undo the "every DMA channel is enabled" premise that the
     * assertion above deliberately establishes and tests, whereas the
     * exact equality here was never this assertion's subject - bit 5
     * is. Bits 0-6 and 11-13 are still asserted clear, so the
     * capability being verified is verified exactly as before, and the
     * check count is unchanged.
     */
    CHECK(bus_write16(&m, REG_INTREQ, VERTB_BIT) == AM_OK
              && bus_write16(&m, REG_INTREQ, (uint16_t)(0x8000u | VERTB_BIT)) == AM_OK
              && (uint16_t)(bus_read16(&m, REG_INTREQR) & (uint16_t)~AUD_BITS)
                     == VERTB_BIT,
          "a SOFT-style INTREQ write can set bit 5 too - a capability of the latch, "
          "not a second hardware source (R0413: bits 7-10 masked out of the "
          "expectation - every DMA channel is enabled above, so the four audio "
          "channels latch their own)");

    /* THE WHOLE CHAIN, through the CPU. */
    {
        static am_machine_t chain;

        memset(&chain, 0, sizeof(chain));
        compose_with_mask_zero(&chain);
        CHECK(mask_of(&chain) == 0u && chain.cpu.pc == PROGRAM_BASE + 4u,
              "a second machine's preamble ran: the CPU loaded mask 0, so level 3 is "
              "above it");
        CHECK((24u + 3u) * 4u == 0x0000006Cu,
              "the level-3 autovector is vector 27 at $06C (Table 6-2) - the address "
              "this test's own seeding used");
        CHECK(bus_write16(&chain, REG_INTENA, (uint16_t)(0x8000u | 0x4000u | VERTB_BIT))
                  == AM_OK,
              "INTENA := INTEN + VERTB enables the source");
        CHECK(paula_level(&chain) == 0u,
              "...and presents nothing yet - enabling a source requests nothing");
        CHECK(elapse_to_beam(&chain, 0u, 0u),
              "machine time is advanced across the first true frame wrap");
        CHECK((chain.chipset.intreq & VERTB_BIT) != 0u && paula_level(&chain) == 3u,
              "*** the wrap latched INTREQ bit 5 and Paula now presents LEVEL 3 - "
              "F-II5's map, VERTB's own row");
        CHECK(am_machine_step(&chain) == AM_OK && chain.cpu.pc == HANDLER_FOR(3),
              "*** THE WHOLE CHAIN, in one step: a frame wrap in the master clock, "
              "INTREQ bit 5 latched by the chipset tick, gated by INTENA and INTEN, "
              "derived to level 3, read by the boundary poll and entered through the "
              "autovector at $06C - the FIRST custom-chip hardware interrupt source in "
              "this codebase");
        CHECK(mask_of(&chain) == 3u,
              "the mask was raised to the acknowledged level");
        CHECK(chain.cpu.ssp == INITIAL_SSP - 6u,
              "the ordinary 6-byte Group 1 frame was pushed - ADR-0012's entry is "
              "untouched by this release");
        CHECK((chain.chipset.intreq & VERTB_BIT) != 0u && paula_level(&chain) == 3u,
              "the entry cleared NOTHING in Paula - INTREQ is a latch (F-II1), which is "
              "why a VERTB handler must write INTREQ itself");
        CHECK(bus_write16(&chain, REG_INTREQ, VERTB_BIT) == AM_OK
                  && paula_level(&chain) == 0u,
              "the handler's own INTREQ clear drops the level to 0");

        /* INTENA-gated presentation, with the latch still arriving. */
        CHECK(bus_write16(&chain, REG_INTENA, VERTB_BIT) == AM_OK,
              "INTENA := clear VERTB disables the source's presentation");
        CHECK(elapse_to_beam(&chain, 0u, 0u)
                  && (chain.chipset.intreq & VERTB_BIT) != 0u
                  && paula_level(&chain) == 0u,
              "*** the next wrap latches bit 5 anyway and presents NOTHING - latching "
              "and presentation are two different questions with two different answers");
    }
}

/* ------------------------------------------------------------------ */
/* 4. VPOSW / VHPOSW - deliberately not claimed (ADR-0025 Decision 4)   */
/*    [R0565 ADR-0025 A1: except VPOSW bit 15, the frame flop]          */
/* ------------------------------------------------------------------ */

static void test_vposw_and_vhposw_are_not_claimed(void)
{
    static am_machine_t m;
    uint16_t before_vpos = 0u;
    uint16_t before_hpos = 0u;
    uint64_t before_cck = 0u;

    printf("test_vposw_and_vhposw_are_not_claimed\n");
    memset(&m, 0, sizeof(m));
    compose_profile(&m, &am_machine_profile_a500_pal);

    CHECK(elapse_to_beam(&m, 12u, 60u), "the beam is driven to line 12, slot 60");
    before_vpos = m.timing.vpos;
    before_hpos = m.timing.hpos;
    before_cck = m.timing.cck;

    CHECK(bus_write16(&m, REG_VPOSW, 0xFFFFu) == AM_OK,
          "a write to $DFF02A (VPOSW) is accepted by the window...");
    (void)am_bus_settle(&m.bus, &m.memory);
    /* R0565 ADR-0025 A1 = ADR-0040 A1 (G1, RATIFIED 2026-11-22): amended where it
     * lives, for bit 15. VPOSW's bit 15 IS claimed now - it writes the frame flop,
     * which is not a counter; V8 and VHPOSW stay unclaimed, and the assertions
     * below about the counters hold unchanged. Was: VPOSW unclaimed entirely. */
    CHECK(m.timing.lof == 1u,
          "*** R0565: the VPOSW write's bit 15 set the frame flop (LOF = 1, ADR-0040 A1 G1) - "
          "the one bit of VPOSW that is claimed");
    CHECK(bus_write16(&m, REG_VHPOSW, 0xFFFFu) == AM_OK,
          "...and so is one to $DFF02C (VHPOSW)");
    (void)am_bus_settle(&m.bus, &m.memory);
    CHECK(m.timing.vpos == before_vpos && m.timing.cck > before_cck,
          "*** and NEITHER moved the beam: the counters are Master Machine Time's own "
          "(ADR-0013's authority), and a device-window write that rewrote them would "
          "let a memory access move machine time BACKWARDS - a decision far above this "
          "release (ADR-0025 D4)");
    CHECK(m.timing.hpos > before_hpos && m.timing.vpos == before_vpos,
          "the only thing the two writes changed is the clock they COST - the beam is "
          "further along the same line, not at the $FF/$FFFF the writes carried");
    CHECK(bus_read16(&m, REG_VPOSW) == 0x0000u,
          "reading $DFF02A gives the placeholder - VPOSW is unclaimed in BOTH "
          "directions, not merely write-only");
    (void)am_bus_settle(&m.bus, &m.memory);
    CHECK(bus_read16(&m, REG_VHPOSW) == 0x0000u,
          "...and so does reading $DFF02C");
    (void)am_bus_settle(&m.bus, &m.memory);
    {
        uint16_t beam = bus_read16(&m, REG_VHPOSR);

        CHECK(beam == expected_vhposr(m.timing.vpos, m.timing.hpos),
              "*** and VHPOSR still composes from the untouched counters afterwards - "
              "the deferral is total, and its trigger is a real consumer (R0431 "
              "narrowed it: the interlace work arrived and needed neither register - "
              "the mechanism never writes the counters, ADR-0025 D4 as amended by "
              "ADR-0040 D4)");
    }
}

/* ------------------------------------------------------------------ */
/* 5. Determinism and wiring (design Sec 5.5)                         */
/* ------------------------------------------------------------------ */

static void test_determinism_and_wiring(void)
{
    static am_machine_t a;
    static am_machine_t b;
    unsigned i;
    int diverged = 0;

    printf("test_determinism_and_wiring\n");
    memset(&a, 0, sizeof(a));
    memset(&b, 0, sizeof(b));
    compose_profile(&a, &am_machine_profile_a500_pal);
    compose_profile(&b, &am_machine_profile_a500_pal);

    CHECK(machine_wiring_is_sound(&a) && machine_wiring_is_sound(&b),
          "*** both machines are wired soundly - INCLUDING memory.timing == &timing, "
          "R0409's third attach, asserted as pointer IDENTITY: the hazard is not an "
          "absent clock but a DIFFERENT one (ADR-0025 Consequences)");
    CHECK(a.memory.timing == a.bus.timing,
          "and memory's clock IS the bus's clock - the divergence the identity clause "
          "exists to exclude cannot be present");
    CHECK(machine_state_equal(&a, &b), "and the two start in equal state");

    for (i = 0u; i < 40u; i++) {
        (void)bus_read16(&a, REG_VHPOSR);
        (void)bus_read16(&b, REG_VHPOSR);
        (void)bus_write16(&a, REG_DMACON, (uint16_t)(0x8000u | (i & 0x07FFu)));
        (void)bus_write16(&b, REG_DMACON, (uint16_t)(0x8000u | (i & 0x07FFu)));
        (void)bus_read16(&a, REG_VPOSR);
        (void)bus_read16(&b, REG_VPOSR);
        (void)am_bus_elapse(&a.bus, (i % 7u) + 1u, &a.memory);
        (void)am_bus_elapse(&b.bus, (i % 7u) + 1u, &b.memory);
        if (!machine_state_equal(&a, &b)) {
            diverged = 1;
        }
    }
    CHECK(!diverged,
          "*** forty rounds of beam reads, DMACON writes and idle elapses leave the two "
          "machines state-identical at every round - dmacon is a scalar, so the chipset "
          "memcmp covers it for nothing (ADR-0025 Alternative B)");

    /* Across a frame wrap, where VERTB writes chipset state. */
    CHECK(elapse_to_beam(&a, 0u, 0u) && elapse_to_beam(&b, 0u, 0u),
          "both machines are advanced across a full frame wrap");
    CHECK((a.chipset.intreq & VERTB_BIT) != 0u && machine_state_equal(&a, &b),
          "*** and remain state-identical with VERTB latched in both - the tick's one "
          "compare-and-set is deterministic, like everything else on that path");

    /* The negative control: the comparison is not vacuous. */
    b.chipset.dmacon = (uint16_t)(b.chipset.dmacon ^ 0x0001u);
    CHECK(!machine_state_equal(&a, &b),
          "a single flipped DMACON bit makes the comparison fail - it is not vacuous");
    b.chipset.dmacon = (uint16_t)(b.chipset.dmacon ^ 0x0001u);
    CHECK(machine_state_equal(&a, &b), "and restoring it makes them equal again");
}

/* ------------------------------------------------------------------ */
/* 6. The claimed set, the bench posture, the mixed wiring state, and */
/*    the new API's argument contract (this file's share of design    */
/*    Sec 5.6 - the rest is in the two existing suites)               */
/* ------------------------------------------------------------------ */

static void test_the_claimed_set_and_the_new_api(void)
{
    static am_machine_t m;
    static am_memory_t mem;
    static am_memory_t uninitialized;
    static am_chipset_t chipset;
    static am_timing_t timing;
    static am_timing_t other_timing;
    uint16_t w = 0xEEEEu;
    uint16_t untouched = 0x5A5Au;

    printf("test_the_claimed_set_and_the_new_api\n");
    memset(&m, 0, sizeof(m));
    memset(&mem, 0, sizeof(mem));
    memset(&uninitialized, 0, sizeof(uninitialized));
    memset(&chipset, 0, sizeof(chipset));
    memset(&timing, 0, sizeof(timing));
    memset(&other_timing, 0, sizeof(other_timing));
    compose_profile(&m, &am_machine_profile_a500_pal);

    /* The set: four claimed word addresses became eight (ADR-0025 D1),
     * and the rest of the window did not move. */
    CHECK(bus_read16(&m, REG_INTENAR) == 0x0000u && bus_read16(&m, REG_INTREQR) == 0x0000u,
          "R0407's two read addresses still answer, unchanged by this release");
    CHECK(bus_read16(&m, REG_RESERVED) == 0x0000u
              && bus_write16(&m, REG_RESERVED, 0xFFFFu) == AM_OK
              && bus_read16(&m, REG_RESERVED) == 0x0000u,
          "an unclaimed address ($DFF1F6, inside node0060's RESERVED block) still "
          "reads and swallows the placeholder - EIGHT registers were claimed, not "
          "the window (H-M2). R0427 moved this probe off $DFF180: ADR-0037 D2 "
          "claims COLOR00 there, so the old address would have gone on PASSING "
          "while the sentence it makes went false - a CLAIM CORRECTION, no "
          "behaviour change");
    /*
     * R0416 (ADR-0031 Consequences, B-5/B-9): THIS WITNESS MOVED, and
     * the move is a repair rather than a tidy-up. It used to probe
     * $DFF008, labelled "DSKPTH's low word" - wrong on both counts:
     * $008 is DSKDATR, and R0416 CLAIMS it. Left where it was, the
     * assertion would have gone on PASSING while the claim it makes
     * went false, which is silent rot; R0416 is the release that
     * establishes $008's identity, so the correction belongs to it.
     *
     * $DFF1F6 IS A PERMANENT WITNESS, and its ground is stronger than
     * the absence the old one rested on (M-20): node0060's address
     * table lists 244 of the window's 256 even offsets, and the twelve
     * it never lists are $1E6-$1FC - a block the table's own terminal
     * rows declare RESERVED ("RESERVED 1110X", "RESERVED 1111X"). $1FE
     * is NOT among them; it is listed, as NO-OP(NULL). So this address
     * is unclaimed because the manual RESERVES it, not merely because
     * no register happened to be printed there.
     *
     * The second rot-prone witness in this file WAS $DFF180/COLOR00
     * above, NAMED for the Denise release in ADR-0031's rows-at-freeze
     * (m-20). R0427 IS that release: ADR-0037 D2 claims $180-$1BE, so
     * the probe moved to $DFF1F6 as well and BOTH witnesses in this file
     * now sit in the reserved block. R0416 established the
     * permanent-witness convention; Denise applied it, as m-20 said it
     * would.
     */
    CHECK(bus_read16(&m, 0x00DFF1F6u) == 0x0000u,
          "and so does $DFF1F6, one of the twelve even offsets node0060's address "
          "table never lists and its own terminal rows declare RESERVED - no mirrors, "
          "no ranges");

    /*
     * THE MIXED WIRING STATE (ADR-0025 Consequences) - the state with no
     * hardware analogue that the predicate exists to exclude. It is
     * reached here by a DELIBERATE, LABELLED perturbation of a composed
     * machine and undone immediately; am_machine_init remains the only
     * wiring site in production code (ADR-0015 D1).
     */
    m.memory.timing = NULL;
    CHECK(!machine_wiring_is_sound(&m),
          "*** with memory.timing NULL the wiring predicate FAILS - which is the whole "
          "reason ADR-0025 states the obligation by predicate rather than by count");
    CHECK(bus_read16(&m, REG_DMACONR) == 0x0000u && bus_read16(&m, REG_VPOSR) == 0x0000u
              && bus_read16(&m, REG_VHPOSR) == 0x0000u,
          "*** and the machine really is in the no-analogue state: $002 still live off "
          "the chipset, $004/$006 back to the placeholder because the beam read needs "
          "BOTH attachments. A test asserts it so the predicate's job is visible");
    m.memory.timing = &other_timing;
    CHECK(!machine_wiring_is_sound(&m),
          "*** a DIFFERENT, perfectly valid clock also fails the predicate - the clause "
          "is pointer IDENTITY, not non-NULL, because divergence from bus->timing is "
          "the real hazard");
    m.memory.timing = &m.timing;
    CHECK(machine_wiring_is_sound(&m) && bus_read16(&m, REG_VHPOSR) != 0x0000u,
          "restoring the attach restores both the predicate and the live beam");

    /* am_memory_attach_timing - the E3 attach pattern, verbatim from
     * its two predecessors. */
    CHECK(am_timing_init(&timing, AM_TIMING_STANDARD_PAL) == AM_OK
              && am_chipset_init(&chipset) == AM_OK
              && am_memory_init(&mem) == AM_OK,
          "a bench clock, chipset and memory are constructed");
    CHECK(am_memory_attach_timing(NULL, &timing) == AM_ERROR_INVALID_ARGUMENT,
          "am_memory_attach_timing(NULL, timing) is rejected");
    CHECK(am_memory_attach_timing(&mem, NULL) == AM_ERROR_INVALID_ARGUMENT,
          "am_memory_attach_timing with a NULL clock is rejected - detaching is not an "
          "operation this model has");
    CHECK(am_memory_attach_timing(&uninitialized, &timing) == AM_ERROR_NOT_INITIALIZED,
          "attaching to an uninitialized memory is rejected");
    CHECK(am_memory_attach_timing(&mem, &timing) == AM_OK && mem.timing == &timing,
          "and it attaches - the same pattern am_memory_attach_bus and "
          "am_memory_attach_chipset use");
    CHECK(am_memory_read16(&mem, REG_VHPOSR, &w) == AM_OK && w == 0x0000u,
          "a memory with a clock but NO chipset still reads the placeholder at $DFF006 "
          "- the beam read needs both, in either order of absence");
    CHECK(am_memory_reset(&mem) == AM_OK && mem.timing == &timing,
          "the attach survives a memory reset - wiring, not state (ADR-0015 D9)");

    /* am_chipset_beam_read - the argument contract. */
    w = 0xEEEEu;
    CHECK(am_chipset_beam_read(NULL, &timing, AM_CHIPSET_CUSTOM_VPOSR, &w)
              == AM_ERROR_INVALID_ARGUMENT
              && w == 0xEEEEu,
          "am_chipset_beam_read(NULL, ...) is rejected and leaves *out untouched");
    CHECK(am_chipset_beam_read(&chipset, NULL, AM_CHIPSET_CUSTOM_VPOSR, &w)
              == AM_ERROR_INVALID_ARGUMENT
              && w == 0xEEEEu,
          "a NULL clock is rejected - the beam has nothing to read without one");
    CHECK(am_chipset_beam_read(&chipset, &timing, AM_CHIPSET_CUSTOM_VPOSR, NULL)
              == AM_ERROR_INVALID_ARGUMENT,
          "a NULL out pointer is rejected");
    CHECK(am_chipset_beam_read(&chipset, &timing, AM_CHIPSET_CUSTOM_INTENAR, &w)
              == AM_ERROR_INVALID_ARGUMENT
              && w == 0xEEEEu,
          "*** a select this entry point does not own is a caller ROUTING DEFECT and is "
          "rejected, never coerced into the nearest legal one - am_cia_read's contract, "
          "applied to the beam");
    CHECK(am_chipset_custom_read(&chipset, AM_CHIPSET_CUSTOM_VPOSR, &w)
              == AM_ERROR_INVALID_ARGUMENT
              && w == 0xEEEEu,
          "and the rejection runs the other way too - a beam select handed to the "
          "custom-register entry point is refused");
    CHECK(am_chipset_custom_write(&chipset, AM_CHIPSET_CUSTOM_DMACONR, 0x8000u)
              == AM_ERROR_INVALID_ARGUMENT,
          "a READ select handed to the write entry point is refused - direction is part "
          "of the select");
    {
        static am_chipset_t fresh;

        memset(&fresh, 0, sizeof(fresh));
        CHECK(am_chipset_beam_read(&fresh, &timing, AM_CHIPSET_CUSTOM_VPOSR, &w)
                  == AM_ERROR_NOT_INITIALIZED
                  && w == 0xEEEEu,
              "*** an UNINITIALIZED chipset is rejected - which is the whole of what "
              "the `chipset` argument does this release: a forward provision for "
              "BPLCON0 and the light-pen latch, said rather than silent (Sec 7.2)");
    }
    CHECK(am_chipset_beam_read(&chipset, &timing, AM_CHIPSET_CUSTOM_VHPOSR, &untouched)
              == AM_OK
              && untouched == 0x0000u,
          "an initialized chipset and a freshly reset clock compose $0000 - vpos 0, "
          "hpos 0, and the composition is all there is");
}

int main(void)
{
    printf("=== R0409 Agnus Skeleton - beam, DMACON, VERTB ===\n\n");

    test_the_beam_registers();
    printf("\n");
    test_dmacon_protocol();
    printf("\n");
    test_vertb_chain();
    printf("\n");
    test_vposw_and_vhposw_are_not_claimed();
    printf("\n");
    test_determinism_and_wiring();
    printf("\n");
    test_the_claimed_set_and_the_new_api();

    printf("\n");
    if (g_failures == 0) {
        printf("ALL TESTS PASSED\n");
        return 0;
    }
    printf("%d TEST(S) FAILED\n", g_failures);
    return 1;
}
