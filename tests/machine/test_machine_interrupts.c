/*
 * test_machine_interrupts.c
 *
 * Host-Side Automated Validation for R0407 - Custom Chipset: THE
 * INTERRUPT BACKBONE (ADR-0023 revision 2 + condition pass). Same tiny,
 * dependency-free [PASS]/[FAIL] style as every other test file in this
 * project.
 *
 * These tests were written BEFORE the implementation existed (Manifest
 * Sec 5.1/5.5), against
 * releases/R0407_Interrupt_Integration/specs/interrupt_backbone_implementation.md
 * (S-5) and the frozen design document
 * releases/R0407_Interrupt_Integration/docs/interrupt_backbone_design.md
 * Sec 7, whose eight groups are the eight groups below.
 *
 * What is under test - the chain RKM node0303 documents, end to end,
 * for the first time in this codebase:
 *
 *   CIA event -> ICR (DATA & MASK) -> /IRQ level        [R0406, exists]
 *     -> /IRQ level observed per CCK -> INTREQ bit 3/13     [D5, I-5]
 *     -> INTREQ & INTENA & INTEN -> highest level           [D3]
 *     -> poll reads (chipset level | bus.external_ipl)      [D4, CC-9]
 *     -> boundary poll -> autovector $064-$07C entry    [R0353, exists]
 *
 * ORDERING AND REACHABILITY, NEVER EXACT CCK TOTALS. ADR-0023 D7's
 * restated rider: this is the first test corpus to encode CIA access
 * timing (H-M4's UNCONDITIONED debt) and the $DFF000 window's
 * ARBITRATED class (H-M7, which this release promotes from an
 * unobservable inference to the live timing class of four registers).
 * Both are OPEN hypotheses that later releases change, so not one
 * assertion below rests on a colour-clock total. Where machine time has
 * to pass, it is elapsed generously and only its CONSEQUENCE is
 * asserted.
 *
 * NOT covered here, by ADR-0023 D7's own scope boundary: every INTREQ
 * source that is not SOFT, PORTS or EXTER (VERTB is Agnus's beam, one
 * release away); E-synchronized CIA access timing; the level-7 EDGE
 * rule and the R0353 poll mechanics themselves, which live in
 * test_machine_boundary_poll.c and are exercised here only through the
 * connector composition of group 7.
 *
 * NO ORACLE COVERS ANY OF THIS: the SingleStepTests corpus and MCL68
 * are CPU-only and never touch $DFF000. Disclosed per R0402 S-6's
 * precedent - the acceptance evidence below is purpose-built assertions
 * against the quoted AHRM/RKM nodes.
 */
#include "aminds/am_machine.h"
#include "aminds/am_bus.h"
#include "aminds/am_cia.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/*
 * R0561 (ADR-0022 Amendment A1 D8 T1, 2026-11-15; RATIFIED with his "R0561: ratifico; Q1 a; Q2 a; Q3 b; Q4 a"):
 * a chipset's CIAs AS STORED are exact only when the deferred E ticks are paid, so this suite's reads of
 * a chipset CIA's deferred quantities (ICR data) are made through the exact view, am_chipset_cia_exact,
 * and its accesses through the chipset's entries; the assertions are unchanged. Amended where they live.
 */
static am_cia_t r0561_exact(const am_chipset_t *chipset, unsigned which)
{
    am_cia_t e;

    memset(&e, 0, sizeof e);
    (void)am_chipset_cia_exact(chipset, which, &e);
    return e;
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
 * The four claimed addresses (ADR-0023 D2), spelled once. Two read-only
 * and two write-only: each responds in its documented direction and
 * falls to the window's placeholder in the other.
 */
#define REG_INTENAR  0x00DFF01Cu   /* R */
#define REG_INTREQR  0x00DFF01Eu   /* R */
#define REG_INTENA   0x00DFF09Au   /* W */
#define REG_INTREQ   0x00DFF09Cu   /* W */

/*
 * H-M2's no-mirrors stance, in the same window.
 *
 * DOCUMENTARY CASUALTY, REWORDED AT R0409 (the R0400 precedent): this
 * block used to call BOTH of these "unclaimed", naming DMACONR $DFF002
 * as a register that "really exists in the hardware and really does not
 * exist here yet". R0409 (ADR-0025 D1) claims it, so the words became
 * false while the VALUE did not - a reset machine's DMACONR reads
 * $0000, which is what this file's probe has always asserted. The
 * address is kept, the sentence is corrected, and nothing numeric moves.
 *
 * $DFF1F6 is the one still genuinely unclaimed, and it is what carries
 * the no-mirrors assertion from here on. It used to be $DFF180
 * (COLOR00, Denise's) until R0427 (ADR-0037 D2) claimed the thirty-two
 * colour registers; the probe moved to the reserved block $1E6-$1FC,
 * which node0060's own terminal rows declare RESERVED and no release
 * can claim. A CLAIM CORRECTION, not a behaviour change: a swallowed
 * write to an unclaimed address is still a swallowed write.
 */
#define REG_DMACONR      0x00DFF002u   /* claimed by R0409 (Agnus) */
#define REG_UNCLAIMED_W  0x00DFF1F6u   /* reserved block - permanently unclaimed */

/* The CIA decode, as test_machine_cia.c spells it (ADR-0022 D3). */
#define CIAA_REG(r)  (0x00BFE001u + ((uint32_t)(r) << 8))
#define CIAB_REG(r)  (0x00BFD000u + ((uint32_t)(r) << 8))

/* Chip-RAM layout. PROGRAM_BASE runs the mask-lowering preamble; each
 * autovector gets its OWN 16-byte handler, so "which vector fired" is a
 * question about pc rather than about a shared landing pad. Level 7's
 * handler ends at $277, well below the stack that grows down from
 * $300. */
#define PROGRAM_BASE  0x00000100u
#define HANDLER_BASE  0x00000200u
#define HANDLER_FOR(level)  (HANDLER_BASE + ((uint32_t)(level) * 16u))
#define INITIAL_SSP   0x00000300u

/*
 * F-II5's bit -> level map, transcribed here as the test's own oracle
 * rather than imported from the implementation: a table that checks
 * itself proves nothing. AHRM node0036/node0037's names are carried so
 * a failure says which source moved.
 */
static const uint8_t k_f_ii5_level[14] = {
    1u, 1u, 1u,          /* 0 TBE, 1 DSKBLK, 2 SOFT               */
    2u,                  /* 3 PORTS                                */
    3u, 3u, 3u,          /* 4 COPER, 5 VERTB, 6 BLIT               */
    4u, 4u, 4u, 4u,      /* 7 AUD0, 8 AUD1, 9 AUD2, 10 AUD3        */
    5u, 5u,              /* 11 RBF, 12 DSKSYN                      */
    6u                   /* 13 EXTER                               */
};

/* --- Bus-path helpers ---------------------------------------------------- *
 *
 * Every probe is a TIMED access (ADR-0015 Decision 3): the custom
 * register window is a device window and the untimed storage sextet
 * refuses those by design (ADR-0016 U6), so the timed path is the only
 * path to Paula - which is exactly the routing under test.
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

/* The level PAULA presents, through the unchanged R0353 accessor - which
 * since ADR-0023 D3 reports a DERIVED level rather than test-driven
 * interface state. */
static uint8_t paula_level(const am_machine_t *m)
{
    uint8_t level = 0xFFu;

    if (am_chipset_ipl(&m->chipset, &level) != AM_OK) {
        return 0xFFu;
    }
    return level;
}

/*
 * What the WIRES carry - convention CC-9, the bitwise OR of the two
 * drivers' 3-bit encodings, which is exactly what am_machine_step's
 * boundary poll composes at the read point (ADR-0023 D4).
 */
static uint8_t wired_level(const am_machine_t *m)
{
    return (uint8_t)(paula_level(m) | m->bus.external_ipl);
}

/* --- State equality (ADR-0015 Decision 8; the fifth of these helpers    -- *
 * when R0407 wrote it, the EIGHTH now that R0408 and R0409 have added
 * their own suites; the number was never the point, the obligation is) -- *
 *
 * Copied field for field rather than shared through a header, the same
 * deliberate duplication every whole-machine suite in this project
 * carries. The chipset memcmp covers intena/intreq/ipl/irq_prev_* for
 * free (ADR-0022 D2 forbids any pointer inside am_chipset_t); the bus
 * is compared FIELD BY FIELD, which is why external_ipl has to be
 * named explicitly here and in four other files.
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

static int machine_wiring_is_sound(const am_machine_t *m)
{
    return m->memory.bus == &m->bus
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

/* --- Seeding helpers ----------------------------------------------------- */

static void seed_word(am_machine_t *m, uint32_t address, uint16_t value)
{
    am_memory_storage_write16(&m->memory, address, value);
}

/*
 * Initializes a machine, points every autovector (levels 1-7 -> vectors
 * 25-31, Table 6-2) at its OWN handler, and fills each handler with
 * NOPs. Does NOT reset: each test resets when its own seeding is done.
 */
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

/*
 * R0357 (ADR-0016 U4/C3), copied from test_machine_boundary_poll.c: the
 * composed reset performs the historical sequence, so the SSP/PC pair
 * has to live in a synthetic ROM image; the software dismissal
 * afterwards is the same DISCLOSED bypass that file documents.
 */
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

/* MOVE #new_sr,SR - the only historically honest way this suite lowers
 * the mask reset leaves at 7. */
static void seed_move_to_sr(am_machine_t *m, uint32_t address, uint16_t new_sr)
{
    seed_word(m, address, AM_CPU_OPCODE_MOVE_SR_IMM_MATCH);
    seed_word(m, address + 2u, new_sr);
}

static uint8_t mask_of(const am_machine_t *m)
{
    return (uint8_t)((m->cpu.sr & AM_CPU_SR_IPL_MASK) >> AM_CPU_SR_IPL_SHIFT);
}

/*
 * Composes a machine whose first step lowers the mask to 0, so every
 * level 1-7 is then strictly above it. Returns with that step already
 * taken and pc at PROGRAM_BASE + 4.
 */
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

/*
 * Arms CIA-A to raise /IRQ from a timer-A underflow, using Commodore's
 * own one-shot idiom (node02E1's 8520_timing.asm, as test_cia_core.c
 * exercises it): set RUNMODE but never START, write TALO then TAHI -
 * "a write to timer-high will transfer the timer latch to the counter
 * and initiate counting regardless of the start bit" (node0137).
 */
static void arm_cia_a_timer(am_machine_t *m)
{
    (void)bus_write8(m, CIAA_REG(AM_CIA_REG_ICR),
                     (uint8_t)(AM_CIA_ICR_IR | AM_CIA_ICR_TA));
    (void)bus_write8(m, CIAA_REG(AM_CIA_REG_CRA), AM_CIA_CR_RUNMODE);
    (void)bus_write8(m, CIAA_REG(AM_CIA_REG_TALO), 0x02u);
    (void)bus_write8(m, CIAA_REG(AM_CIA_REG_TAHI), 0x00u);
}

/* Re-arms an already-configured one-shot: the TAHI write alone reloads
 * and restarts it, which is the second CIA EVENT group 5 needs. */
static void rearm_cia_a_timer(am_machine_t *m)
{
    (void)bus_write8(m, CIAA_REG(AM_CIA_REG_TALO), 0x02u);
    (void)bus_write8(m, CIAA_REG(AM_CIA_REG_TAHI), 0x00u);
}

/*
 * Enough colour clocks for the armed timer to underflow several times
 * over. A GENEROUS elapse, deliberately: E = CCK/5 exactly (F-CC1) and
 * the counter is 2, so three E periods suffice - but no assertion in
 * this file may depend on that arithmetic (D7's rider), so the tests
 * elapse far more than they need and assert only the consequence.
 */
#define GENEROUS_CCK  200u

/* ------------------------------------------------------------------ */
/* 1. The register protocol (design Sec 7.1; ADR-0023 D1/D2)          */
/* ------------------------------------------------------------------ */

static void test_register_protocol(void)
{
    static am_machine_t m;
    static am_memory_t bench;
    uint16_t value = 0u;

    printf("test_register_protocol\n");
    memset(&m, 0, sizeof(m));
    memset(&bench, 0, sizeof(bench));
    seed_machine(&m);
    CHECK(machine_wiring_is_sound(&m),
          "the composed machine's wiring is sound - the chipset memory decodes to is "
          "the same one the bus ticks");
    CHECK(machine_reset_dismissing_overlay(&m) == AM_OK, "composed reset returns AM_OK");

    CHECK(bus_read16(&m, REG_INTENAR) == 0x0000u && bus_read16(&m, REG_INTREQR) == 0x0000u,
          "a reset Paula reads $0000 from both INTENAR and INTREQR - am_chipset_reset "
          "zeroes the two registers explicitly (ADR-0023 D6)");

    /* F-II2's SET/CLR protocol, transcribed: bit 15 decides, the 1-bits
     * are set or cleared, the 0-bits are never touched. */
    CHECK(bus_write16(&m, REG_INTENA, 0x8001u) == AM_OK
              && bus_read16(&m, REG_INTENAR) == 0x0001u,
          "INTENA $8001 SETS bit 0 - \"if bit 15 is a 1, then the bits that are 1 are set\" "
          "(F-II2)");
    CHECK(bus_write16(&m, REG_INTENA, 0x8002u) == AM_OK
              && bus_read16(&m, REG_INTENAR) == 0x0003u,
          "*** INTENA $8002 adds bit 1 and LEAVES BIT 0 ALONE - the 0-bits of a SET/CLR "
          "write are never touched, which is the whole point of the protocol");
    CHECK(bus_write16(&m, REG_INTENA, 0x0001u) == AM_OK
              && bus_read16(&m, REG_INTENAR) == 0x0002u,
          "INTENA $0001 CLEARS bit 0 and leaves bit 1 - \"if bit 15 is a 0 ... cleared\"");
    CHECK(bus_write16(&m, REG_INTENA, 0x7FFFu) == AM_OK
              && bus_read16(&m, REG_INTENAR) == 0x0000u,
          "a clear-everything write empties INTENA");

    CHECK(bus_write16(&m, REG_INTENA, 0xFFFFu) == AM_OK
              && bus_read16(&m, REG_INTENAR) == 0x7FFFu,
          "*** INTENA $FFFF sets bits 14-0 and NOT bit 15 - the SET/CLR bit is the "
          "protocol, never a stored datum, and INTENAR's bit 15 reads 0 (CC-8: \"has no "
          "meaning in the read-only addresses\", F-II1)");
    CHECK(bus_write16(&m, REG_INTENA, 0x7FFFu) == AM_OK
              && bus_read16(&m, REG_INTENAR) == 0x0000u,
          "...and clearing bits 14-0 empties it again");

    /* I-3, the observable: INTREQ stores bits 13-0 only, because bit 14
     * is "Master interrupt (enable only, no request)" (node0036). */
    CHECK(bus_write16(&m, REG_INTREQ, 0xFFFFu) == AM_OK
              && bus_read16(&m, REG_INTREQR) == 0x3FFFu,
          "*** INTREQ $FFFF stores bits 13-0 and no more - interpretation I-3 over "
          "node0036's PARTIAL statement, and its stated observable");
    CHECK(bus_write16(&m, REG_INTREQ, 0x3FFFu) == AM_OK
              && bus_read16(&m, REG_INTREQR) == 0x0000u, "...cleared again");
    CHECK(bus_write16(&m, REG_INTREQ, 0xC000u) == AM_OK
              && bus_read16(&m, REG_INTREQR) == 0x0000u,
          "*** I-3's own worked observable: writing $C000 to INTREQ reads back $0000 "
          "from INTREQR - there is no functionless bit-14 latch to read");

    /* The byte-lane rule (ADR-0022 D3's model, not a new convention):
     * a 16-bit register drives both lanes and the 68000 latches the
     * addressed one. */
    CHECK(bus_write16(&m, REG_INTENA, 0x9234u) == AM_OK
              && bus_read16(&m, REG_INTENAR) == 0x1234u,
          "INTENAR is loaded with $1234 for the lane probes");
    CHECK(bus_read8(&m, REG_INTENAR) == 0x12u,
          "*** the EVEN byte of INTENAR reads its HIGH half - even byte = D15-8, the "
          "lane rule the project already reasons with");
    CHECK(bus_read8(&m, REG_INTENAR + 1u) == 0x34u,
          "*** and the ODD byte reads the LOW half: `move.b $DFF01D,D0` reads INTENAR's "
          "low byte (ADR-0023 D2)");

    /* CC-7, restricted to byte WRITES - the genuine silence. */
    CHECK(bus_write8(&m, REG_INTENA, 0x80u) == AM_OK
              && bus_read16(&m, REG_INTENAR) == 0x1234u,
          "*** a BYTE write to a claimed custom register is IGNORED (convention CC-7) - "
          "the even byte reached nothing");
    CHECK(bus_write8(&m, REG_INTENA + 1u, 0xFFu) == AM_OK
              && bus_read16(&m, REG_INTENAR) == 0x1234u,
          "...and so is the odd byte: no cached node states custom-register byte-write "
          "behaviour, so the deterministic choice is silence");

    /* Direction mismatches (ADR-0023 D2, decided): the four addresses
     * respond in their documented direction only. */
    CHECK(bus_read16(&m, REG_INTENA) == 0x0000u && bus_read16(&m, REG_INTREQ) == 0x0000u,
          "*** READING a write-only address ($DFF09A/$DFF09C) gives the window's "
          "placeholder $0000, not the register - H-M2's stance applied to DIRECTION");
    CHECK(bus_write16(&m, REG_INTENAR, 0x8FFFu) == AM_OK
              && bus_read16(&m, REG_INTENAR) == 0x1234u,
          "*** and WRITING a read-only address ($DFF01C) changes nothing - INTENAR is "
          "still $1234");
    CHECK(bus_write16(&m, REG_INTREQR, 0x8FFFu) == AM_OK
              && bus_read16(&m, REG_INTREQR) == 0x0000u,
          "...the same for $DFF01E");

    /* H-M2's no-mirrors stance, unchanged: the rest of the window is
     * still a named placeholder.
     *
     * DOCUMENTARY CASUALTY, REWORDED AT R0409. This assertion used to
     * read "an UNCLAIMED window address ($DFF002, DMACONR) still reads
     * the placeholder $0000 - four registers were claimed, not the
     * window (H-M2)". Both halves went stale together when ADR-0025
     * claimed $DFF002 and took the claimed set from four to eight. The
     * VALUE is untouched and was verified so before the words were
     * changed: DMACONR reads $0000 here because dmacon resets to 0
     * (convention CC-13), not because the address is unclaimed - and
     * distinguishing those two is exactly why the sentence had to
     * change rather than merely survive. */
    CHECK(bus_read16(&m, REG_DMACONR) == 0x0000u,
          "$DFF002 (DMACONR) reads $0000 - CLAIMED by R0409 now, and reading zero "
          "because Agnus's DMA control register resets to zero, not because nothing "
          "answers there");
    CHECK(bus_write16(&m, REG_UNCLAIMED_W, 0xFFFFu) == AM_OK
              && bus_read16(&m, REG_UNCLAIMED_W) == 0x0000u,
          "and an unclaimed write address ($DFF1F6, node0060's RESERVED block) still "
          "swallows its write");

    /* A 32-bit access is TWO word cycles - faithful, per the existing
     * per-cycle resolution (design Sec 3). */
    CHECK(bus_write16(&m, REG_INTENA, 0x7FFFu) == AM_OK
              && am_memory_write32(&m.memory, REG_INTENA, 0x80048008u) == AM_OK,
          "a 32-bit write at $DFF09A is accepted");
    CHECK(bus_read16(&m, REG_INTENAR) == 0x0004u && bus_read16(&m, REG_INTREQR) == 0x0008u,
          "*** ...and it landed as TWO word cycles - $8004 into INTENA at $DFF09A and "
          "$8008 into INTREQ at $DFF09C, which is what the hardware does");

    /* Bench posture (ADR-0023 D2): a memory with no chipset attached
     * keeps the DEVICE placeholder it has had since R0355. */
    CHECK(am_memory_init(&bench) == AM_OK && bench.chipset == NULL,
          "a bench memory initializes with NO chipset attached - the zero-init value, "
          "stated rather than defaulted");
    CHECK(am_memory_read16(&bench, REG_INTENAR, &value) == AM_OK && value == 0x0000u,
          "*** INTENAR reads $0000 on a bench memory - no chipset, no Paula, the window's "
          "own placeholder");
    CHECK(am_memory_write16(&bench, REG_INTENA, 0xFFFFu) == AM_OK
              && am_memory_read16(&bench, REG_INTENAR, &value) == AM_OK && value == 0x0000u,
          "...and a write to INTENA there reaches nothing at all");
}

/* ------------------------------------------------------------------ */
/* 2. The level derivation (design Sec 7.2; ADR-0023 D3)              */
/* ------------------------------------------------------------------ */

static void test_level_derivation(void)
{
    static am_machine_t m;
    unsigned bit;
    int every_bit_correct = 1;
    int every_bit_needs_inten = 1;

    printf("test_level_derivation\n");
    memset(&m, 0, sizeof(m));
    seed_machine(&m);
    CHECK(machine_reset_dismissing_overlay(&m) == AM_OK, "composed reset returns AM_OK");
    CHECK(paula_level(&m) == 0u,
          "a reset Paula presents level 0 - both registers empty, so the derivation has "
          "nothing to present (and `ipl` is now DERIVED, superseding R0353's contract)");

    for (bit = 0u; bit < 14u; bit++) {
        uint16_t one = (uint16_t)(1u << bit);

        /* Clear both registers, then enable and request exactly one
         * source with the master enable on. */
        (void)bus_write16(&m, REG_INTENA, 0x7FFFu);
        (void)bus_write16(&m, REG_INTREQ, 0x3FFFu);
        (void)bus_write16(&m, REG_INTENA, (uint16_t)(0x8000u | 0x4000u | one));
        (void)bus_write16(&m, REG_INTREQ, (uint16_t)(0x8000u | one));
        if (paula_level(&m) != k_f_ii5_level[bit]) {
            every_bit_correct = 0;
        }
        /* ...and with INTEN alone taken away, the same state presents
         * nothing: F-II3's master enable. */
        (void)bus_write16(&m, REG_INTENA, 0x4000u);
        if (paula_level(&m) != 0u) {
            every_bit_needs_inten = 0;
        }
    }
    CHECK(every_bit_correct,
          "*** each of the fourteen INTREQ bits, ALONE, presents its own documented "
          "level - F-II5's map exactly: bits 0-2 -> 1, bit 3 -> 2, bits 4-6 -> 3, bits "
          "7-10 -> 4, bits 11-12 -> 5, bit 13 -> 6");
    CHECK(every_bit_needs_inten,
          "*** and every one of the fourteen presents NOTHING once INTEN (bit 14) is "
          "cleared - \"the master interrupt enable bit ... disables all interrupts\" "
          "(F-II3), checked for each source rather than for one");

    /* "Highest", the inference (rkm_0303's one encoded level; rkm_0304's
     * nesting only upward). */
    (void)bus_write16(&m, REG_INTENA, 0x7FFFu);
    (void)bus_write16(&m, REG_INTREQ, 0x3FFFu);
    (void)bus_write16(&m, REG_INTENA, (uint16_t)(0x8000u | 0x4000u | 0x0004u | 0x2000u));
    (void)bus_write16(&m, REG_INTREQ, (uint16_t)(0x8000u | 0x0004u | 0x2000u));
    CHECK(paula_level(&m) == 6u,
          "*** SOFT (level 1) and EXTER (level 6) pending together present SIX - three "
          "lines encode ONE level (rkm_0303), so the HIGHEST is what is placed on them");
    CHECK(bus_write16(&m, REG_INTREQ, 0x2000u) == AM_OK && paula_level(&m) == 1u,
          "*** clearing EXTER drops the presented level to 1: the lower request STAYED "
          "LATCHED underneath and presents afterwards (rkm_0304's nesting direction, "
          "F-II1's \"not automatically reset\")");

    /* The two half-conditions, each on its own. */
    (void)bus_write16(&m, REG_INTENA, 0x7FFFu);
    (void)bus_write16(&m, REG_INTREQ, 0x3FFFu);
    CHECK(bus_write16(&m, REG_INTENA, (uint16_t)(0x8000u | 0x4000u | 0x0008u)) == AM_OK
              && paula_level(&m) == 0u,
          "ENABLED but not requested presents nothing - INTENA is a mask, not a request");
    CHECK(bus_write16(&m, REG_INTREQ, (uint16_t)(0x8000u | 0x0010u)) == AM_OK
              && paula_level(&m) == 0u,
          "REQUESTED but not enabled presents nothing either - the gate is the AND of "
          "both registers (rkm_030A: \"the 4703 INTENAR and INTREQR registers values "
          "AND'ed together\")");
    CHECK(bus_write16(&m, REG_INTREQ, (uint16_t)(0x8000u | 0x0008u)) == AM_OK
              && paula_level(&m) == 2u,
          "...and requesting the bit that IS enabled presents level 2 at once - the "
          "derivation runs at the end of every custom write (ADR-0023 D3)");

    /* INTEN off, then on again, with the request untouched. */
    CHECK(bus_write16(&m, REG_INTENA, 0x4000u) == AM_OK && paula_level(&m) == 0u,
          "clearing INTEN alone silences a live level-2 request");
    CHECK(bus_write16(&m, REG_INTENA, 0xC000u) == AM_OK && paula_level(&m) == 2u,
          "*** and restoring INTEN brings it straight back - INTEN gates, it does not "
          "clear, so nothing was lost while it was off");
}

/* ------------------------------------------------------------------ */
/* 3. The soft interrupt, end to end (design Sec 7.3; ADR-0023 D7)    */
/* ------------------------------------------------------------------ */

static void test_soft_interrupt_end_to_end(void)
{
    static am_machine_t m;

    printf("test_soft_interrupt_end_to_end\n");
    memset(&m, 0, sizeof(m));
    compose_with_mask_zero(&m);
    CHECK(mask_of(&m) == 0u && m.cpu.pc == PROGRAM_BASE + 4u,
          "the preamble ran: the CPU itself loaded mask 0, so every level 1-7 is above it");
    CHECK((24u + 1u) * 4u == 0x00000064u,
          "the level-1 autovector is vector 25 at $064 (Table 6-2) - the address this "
          "test's own seeding used");

    CHECK(bus_write16(&m, REG_INTENA, 0xC004u) == AM_OK && paula_level(&m) == 0u,
          "INTENA := INTEN + SOFT enables the source but requests nothing");
    CHECK(bus_write16(&m, REG_INTREQ, 0x8004u) == AM_OK && paula_level(&m) == 1u,
          "*** INTREQ := SOFT forces the request in software - \"to force a certain kind "
          "of interrupt to be processed\" (F-II1) - and Paula presents level 1");
    CHECK(bus_read16(&m, REG_INTREQR) == 0x0004u,
          "and INTREQR reads the bit back: a latch, visible to the handler");

    /* [R0563 / ADR-0023 Amendment A2, convention CC-41 (RATIFIED by Francesco 2026-11-18): a level change made by a register write is
     * hidden from every 68000 sample earlier than the write's CCK + 3, the sample being the request CCK of the CPU's last bus cycle. The
     * harness's INTREQ write and INTREQR read are bus cycles made at the CCK the preamble's step ended on, so the next boundary's sample
     * (the read's CCK) still sees level 0 and one NOP runs; the boundary after it takes the interrupt. Amended where it lives because a
     * ratified rule changed: one executed NOP between the write and the expected entry, every other assertion as it was. Was: "the next
     * machine step returns AM_OK" and the entry asserted after it.] */
    CHECK(am_machine_step(&m) == AM_OK && m.cpu.pc == PROGRAM_BASE + 6u,
          "*** R0563 (CC-41): the next boundary does NOT take it - the harness's write is inside its own window at "
          "that boundary's sample - and one NOP runs");
    CHECK(am_machine_step(&m) == AM_OK, "the machine step after it returns AM_OK");
    CHECK(m.cpu.pc == HANDLER_FOR(1),
          "*** THE WHOLE CHAIN, one boundary later (R0563, CC-41): a software-set INTREQ bit, gated by INTENA "
          "and INTEN, derived to level 1, read by the boundary poll and entered through "
          "the autovector at $064 - pc is the level-1 handler and no other");
    CHECK(mask_of(&m) == 1u, "the mask was raised to the acknowledged level");
    CHECK(m.cpu.ssp == INITIAL_SSP - 6u,
          "the ordinary 6-byte Group 1 frame was pushed - ADR-0012's entry is untouched "
          "by this release (F-II6 confirms it verbatim)");
    CHECK(m.bus.prev_ipl == 1u, "and the poll recorded the level it presented");

    /* F-II1: "not automatically reset" - the handler must clear it, and
     * until it does the level is still presented. */
    CHECK((m.chipset.intreq & 0x0004u) != 0u && paula_level(&m) == 1u,
          "*** the entry cleared NOTHING in Paula - INTREQ is a latch and the level is "
          "still presented, which is why an unclearing handler re-enters for ever");
    CHECK(bus_write16(&m, REG_INTREQ, 0x0004u) == AM_OK && paula_level(&m) == 0u,
          "the handler's own INTREQ clear drops the level to 0");
    CHECK(am_machine_step(&m) == AM_OK && m.cpu.pc == HANDLER_FOR(1) + 2u,
          "...and the following step is an ordinary instruction inside the handler, not "
          "a re-entry");
}

/* ------------------------------------------------------------------ */
/* 4. The full CIA chain (design Sec 7.4; ADR-0023 D5)                */
/* ------------------------------------------------------------------ */

static void test_the_full_cia_chain(void)
{
    static am_machine_t m;
    uint8_t icr;

    printf("test_the_full_cia_chain\n");
    memset(&m, 0, sizeof(m));
    compose_with_mask_zero(&m);
    CHECK((24u + 2u) * 4u == 0x00000068u,
          "the level-2 autovector is vector 26 at $068 (Table 6-2)");

    CHECK(bus_write16(&m, REG_INTENA, 0xC008u) == AM_OK && paula_level(&m) == 0u,
          "INTENA := INTEN + PORTS enables CIA-A's line and nothing is pending yet");
    arm_cia_a_timer(&m);
    CHECK(m.chipset.cia_a.irq_line == 0u && (m.chipset.intreq & 0x0008u) == 0u,
          "the armed timer has not underflowed yet: no /IRQ, no INTREQ bit");

    CHECK(am_bus_elapse(&m.bus, GENEROUS_CCK, &m.memory) == AM_OK,
          "colour clocks elapse (generously - no assertion here rests on a total, "
          "ADR-0023 D7's rider against H-M4/H-M7)");
    CHECK(r0561_exact(&m.chipset, 0u).icr_data != 0u && m.chipset.cia_a.irq_line == 1u,
          "*** the timer underflowed, ICR TA latched, and the ENABLED source pulled "
          "CIA-A's /IRQ low (node0142) - R0406's chain, unchanged");
    CHECK((m.chipset.intreq & 0x0008u) != 0u,
          "*** and the chipset's per-CCK observer turned that asserted /IRQ line into INTREQ "
          "bit 3, PORTS (F-II4: the bit \"becomes a 1 WHEN the system line ... BECOMES a "
          "logic 0\" - interpretation I-5, the bit follows the line's LEVEL)");
    CHECK(bus_read16(&m, REG_INTREQR) == 0x0008u,
          "the program can see it: INTREQR reads PORTS");
    CHECK(paula_level(&m) == 2u, "and Paula presents level 2 - PORTS' documented level");
    CHECK(m.chipset.irq_prev_a == 1u && m.chipset.irq_prev_b == 0u,
          "the previous-level memory holds CIA-A asserted and CIA-B released - two "
          "scalars, so the determinism memcmp covers them for free");

    CHECK(am_machine_step(&m) == AM_OK, "the next machine step returns AM_OK");
    CHECK(m.cpu.pc == HANDLER_FOR(2),
          "*** THE FULL CHAIN: CIA-A timer underflow -> ICR (masked) -> /IRQ "
          "asserted -> INTREQ.PORTS -> INTENA gate -> level 2 -> boundary poll -> the "
          "autovector entry at $068. Test-reachable end to end for the first time");
    CHECK(mask_of(&m) == 2u, "the mask was raised to 2");

    /* Inside the handler: the two authorities are independent, and the
     * system discipline is ICR first (node030C). */
    CHECK((m.chipset.intreq & 0x0008u) != 0u && m.chipset.cia_a.irq_line == 1u,
          "on entry BOTH are still asserted - Paula's latch and the CIA's line, which is "
          "exactly why the order the handler clears them in matters");
    icr = bus_read8(&m, CIAA_REG(AM_CIA_REG_ICR));
    CHECK((icr & AM_CIA_ICR_IR) != 0u && (icr & AM_CIA_ICR_TA) != 0u,
          "the handler's ICR read reports IR and the TA source (node0142)");
    CHECK(m.chipset.cia_a.irq_line == 0u,
          "*** and RELEASES /IRQ - \"the pin returns high only on an ICR read\"");
    CHECK((m.chipset.intreq & 0x0008u) != 0u && paula_level(&m) == 2u,
          "*** but INTREQ.PORTS is STILL SET and level 2 is STILL PRESENTED: a CIA line "
          "dropping changes no derivation input, because INTREQ is a LATCH (F-II1). The "
          "two clears are two separate obligations");
    CHECK(bus_write16(&m, REG_INTREQ, 0x0008u) == AM_OK
              && bus_read16(&m, REG_INTREQR) == 0x0000u && paula_level(&m) == 0u,
          "the handler's INTREQ clear finally drops the level");
    CHECK(am_bus_elapse(&m.bus, GENEROUS_CCK, &m.memory) == AM_OK
              && (m.chipset.intreq & 0x0008u) == 0u && m.chipset.irq_prev_a == 0u,
          "*** and it STICKS: the line was released before the bit was cleared, so nothing "
          "re-raises it and the previous-level memory has caught up. This is the "
          "order node030C prescribes, working");
}

/* ------------------------------------------------------------------ */
/* 5. I-5's observable, in BOTH orders (design Sec 7.5; R0530 A1.D6) */
/* ------------------------------------------------------------------ */

static void test_level_latch_in_both_orders(void)
{
    static am_machine_t m;

    printf("test_level_latch_in_both_orders\n");

    /* --- Order A: clear INTREQ while the CIA still holds /IRQ. --- */
    memset(&m, 0, sizeof(m));
    compose_with_mask_zero(&m);
    (void)bus_write16(&m, REG_INTENA, 0xC008u);
    arm_cia_a_timer(&m);
    CHECK(am_bus_elapse(&m.bus, GENEROUS_CCK, &m.memory) == AM_OK
              && (m.chipset.intreq & 0x0008u) != 0u && m.chipset.cia_a.irq_line == 1u,
          "order A setup: PORTS is latched and CIA-A is still holding its line low");

    /* R0530 (ADR-0023 Amendment A1, A1.D6): under I-4 this order LOST the interrupt
     * (the edge had fallen while the bit was set, so the program's clear erased it
     * for good). Under I-5 the bit follows the line's level, and a clear written while
     * the line is still low is undone IN THE SAME COLOUR CLOCK (A1.D2). Order B below
     * stands unchanged. */
    CHECK(bus_write16(&m, REG_INTREQ, 0x0008u) == AM_OK
              && bus_read16(&m, REG_INTREQR) == 0x0008u,
          "the program clears INTREQ.PORTS WITHOUT reading the CIA's ICR first, and the "
          "clear is UNDONE IN THE SAME COLOUR CLOCK: INTREQR reads PORTS again (A1.D2)");
    CHECK(m.chipset.cia_a.irq_line == 1u,
          "the CIA's line is still low - nothing about clearing Paula's latch touches it");
    CHECK(paula_level(&m) == 2u,
          "*** and the level is still 2 straight after the write - node030C's documented "
          "hazard cannot bite here, because under I-5 the bit follows the line's level "
          "and the clear never holds while the line is low");
    CHECK(am_bus_elapse(&m.bus, GENEROUS_CCK, &m.memory) == AM_OK
              && (m.chipset.intreq & 0x0008u) != 0u && paula_level(&m) == 2u,
          "*** THE BIT STAYS SET AND THE INTERRUPT IS KEPT over the following colour "
          "clocks too: the line is still asking for service and nothing was lost");
    CHECK(m.chipset.irq_prev_a == 1u,
          "and the previous-level memory still records the line as asserted (observed "
          "state: no decision reads it any more, A1.D4)");
    CHECK(am_machine_step(&m) == AM_OK && m.cpu.pc == HANDLER_FOR(2),
          "the CPU takes the interrupt: the machine has a CIA asking for service and "
          "the handler is entered, whatever the program wrote to INTREQ meanwhile");

    /* --- Order B: read the ICR first, then a fresh CIA event. --- */
    memset(&m, 0, sizeof(m));
    compose_with_mask_zero(&m);
    (void)bus_write16(&m, REG_INTENA, 0xC008u);
    arm_cia_a_timer(&m);
    CHECK(am_bus_elapse(&m.bus, GENEROUS_CCK, &m.memory) == AM_OK
              && (m.chipset.intreq & 0x0008u) != 0u && m.chipset.cia_a.irq_line == 1u,
          "order B setup: identical starting state");

    CHECK(bus_read8(&m, CIAA_REG(AM_CIA_REG_ICR)) != 0x00u
              && m.chipset.cia_a.irq_line == 0u,
          "the program reads the ICR FIRST - the system discipline - and the line rises");
    CHECK(bus_write16(&m, REG_INTREQ, 0x0008u) == AM_OK
              && bus_read16(&m, REG_INTREQR) == 0x0000u && paula_level(&m) == 0u,
          "...and THEN clears INTREQ.PORTS: level 0, nothing pending anywhere");
    CHECK(am_bus_elapse(&m.bus, GENEROUS_CCK, &m.memory) == AM_OK && m.chipset.irq_prev_a == 0u,
          "the previous-level memory follows the released line down to 0 - the machine "
          "is armed for the next event");

    rearm_cia_a_timer(&m);
    CHECK(am_bus_elapse(&m.bus, GENEROUS_CCK, &m.memory) == AM_OK
              && m.chipset.cia_a.irq_line == 1u,
          "a SECOND CIA event: the one-shot reloaded by its TAHI write underflows again "
          "and pulls /IRQ low");
    CHECK((m.chipset.intreq & 0x0008u) != 0u && paula_level(&m) == 2u,
          "*** and the asserted line sets INTREQ.PORTS again - the ICR-first order "
          "works correctly, which is the other half of I-5's observable and the reason "
          "the documented discipline is the documented discipline");
    CHECK(am_machine_step(&m) == AM_OK && m.cpu.pc == HANDLER_FOR(2),
          "the level-2 entry happens again, from the same handler address as before");
}

/* ------------------------------------------------------------------ */
/* 6. The RESET clause (design Sec 7.6; ADR-0023 D6)                  */
/* ------------------------------------------------------------------ */

static void test_reset_instruction_clears_the_backbone(void)
{
    static am_machine_t m;

    printf("test_reset_instruction_clears_the_backbone\n");
    memset(&m, 0, sizeof(m));
    seed_machine(&m);
    seed_word(&m, PROGRAM_BASE, 0x4E70u);              /* RESET */
    /* R0425 (ADR-0035): the SECOND RESET is seeded up front, at
     * PROGRAM_BASE+2, because the first RESET's tail fetch-ahead reads
     * that word during the first step. Seeding it late (after the step)
     * would leave the prefetch holding the stale placeholder - faithful
     * 68000 prefetch, so the real second instruction goes down first. */
    seed_word(&m, PROGRAM_BASE + 2u, 0x4E70u);         /* a second RESET */
    CHECK(machine_reset_dismissing_overlay(&m) == AM_OK, "composed reset returns AM_OK");

    /* Drive every piece of new state away from its reset value, through
     * the program's own routes. */
    (void)bus_write16(&m, REG_INTENA, 0xC008u);
    arm_cia_a_timer(&m);
    (void)am_bus_elapse(&m.bus, GENEROUS_CCK, &m.memory);
    CHECK(m.chipset.intena == 0x4008u && m.chipset.intreq == 0x0008u
              && m.chipset.ipl == 2u && m.chipset.irq_prev_a == 1u,
          "before the RESET: INTENA, INTREQ, the derived level and the previous-level "
          "memory are all non-zero");
    CHECK(m.chipset.cia_a.ta.latch != 0xFFFFu,
          "...and CIA-A's timer latch is dirtied away from node0153's all-ones");
    CHECK(am_memory_set_overlay(&m.memory, 0) == AM_OK && m.memory.overlay == 0,
          "the overlay is down, so the seeded RESET instruction is what the CPU fetches");

    CHECK(am_machine_step(&m) == AM_OK && m.cpu.pc == PROGRAM_BASE + 2u,
          "one machine step executes the RESET instruction");
    CHECK(m.cpu.reset_line == 1,
          "the CPU LATCHED the pulse and the machine only READ it (ADR-0022 D6's writer "
          "discipline, unchanged)");
    CHECK(m.chipset.intena == 0x0000u && m.chipset.intreq == 0x0000u,
          "*** RESET reaches PAULA's registers too: both are zero - \"the 68000 RESET "
          "instruction works much like external reset or power on\" (node0171), and a "
          "power-on machine cannot hold INTENA=$C000 with a latched request");
    CHECK(m.chipset.ipl == 0u && paula_level(&m) == 0u,
          "...so the derived level is 0 as well");
    CHECK(m.chipset.irq_prev_a == 0u && m.chipset.irq_prev_b == 0u,
          "...and the previous-level memory is cleared with them, so the machine is in "
          "its power-on state");
    CHECK(m.chipset.cia_a.ta.latch == 0xFFFFu && m.chipset.cia_b.ta.latch == 0xFFFFu,
          "*** BOTH CIAs are back at node0153's state - one entry point, "
          "am_chipset_reset, resets the WHOLE chipset (ADR-0023 D6, Sec 14.2): the "
          "machine no longer selects chip internals from outside the boundary");
    CHECK(m.memory.overlay == 1 && am_cia_port_a_pin(&m.chipset.cia_a, 0u) == 1,
          "...and R0406's overlay re-derivation still follows it, with the two "
          "authorities agreeing rather than coinciding");

    /* D4's boundary, from the other side: the connector is not the
     * chipset's, so the RESET instruction does not touch it. */
    m.bus.external_ipl = 5u;
    CHECK(bus_write16(&m, REG_INTENA, 0xC004u) == AM_OK
              && bus_write16(&m, REG_INTREQ, 0x8004u) == AM_OK
              && paula_level(&m) == 1u,
          "Paula is programmed again after the RESET, and a connector level is driven");
    /* the second RESET was seeded up front (prefetch, above) */
    CHECK(am_memory_set_overlay(&m.memory, 0) == AM_OK
              && am_machine_step(&m) == AM_OK
              && m.chipset.intena == 0x0000u && m.chipset.intreq == 0x0000u,
          "a second RESET clears Paula again");
    CHECK(m.bus.external_ipl == 5u,
          "*** but the connector's drive is UNTOUCHED by the RESET instruction - it is "
          "not the chipset's state (ADR-0023 D4/D6), and only am_bus_reset clears it");
}

/* ------------------------------------------------------------------ */
/* 7. The connector and CC-9's composition (design Sec 7.7)           */
/* ------------------------------------------------------------------ */

static void test_connector_composition(void)
{
    static am_machine_t m;
    uint32_t pc_before;

    printf("test_connector_composition\n");
    memset(&m, 0, sizeof(m));
    seed_machine(&m);
    seed_move_to_sr(&m, PROGRAM_BASE, 0x2000u);
    seed_word(&m, PROGRAM_BASE + 4u, AM_CPU_OPCODE_NOP);
    seed_word(&m, PROGRAM_BASE + 6u, AM_CPU_OPCODE_NOP);
    /* The NMI handler lowers the mask back to 0, so the "held 7 masks
     * Paula" assertion below is about the WIRES and not about the SR. */
    seed_move_to_sr(&m, HANDLER_FOR(7), 0x2000u);
    CHECK(machine_reset_dismissing_overlay(&m) == AM_OK, "composed reset returns AM_OK");
    CHECK(am_machine_step(&m) == AM_OK && mask_of(&m) == 0u, "the preamble lowered the mask to 0");
    CHECK((24u + 7u) * 4u == 0x0000007Cu,
          "the level-7 autovector is vector 31 at $07C (Table 6-2)");

    CHECK(m.bus.external_ipl == 0u,
          "a reset machine's connector drives nothing - am_bus_reset's power-on posture "
          "(ADR-0023 D4)");
    CHECK(bus_write16(&m, REG_INTENA, 0xC008u) == AM_OK
              && bus_write16(&m, REG_INTREQ, 0x8008u) == AM_OK
              && paula_level(&m) == 2u,
          "Paula is made to present level 2 (PORTS), the way group 2 established");
    /* [R0563 / ADR-0023 Amendment A2, convention CC-41 (RATIFIED by Francesco 2026-11-18): the two harness writes above are register
     * writes, so Paula's level 2 is hidden from the 68000's samples until the second write's CCK + 3. Two NOPs run first (their polls
     * sample inside the window and take nothing), so that the composition below meets Paula's level as presented; with the connector
     * driven at once, the first poll would read 0 | 5 and take level 5. Amended where it lives because a ratified rule changed; every
     * other assertion is as it was. Was: the connector driven directly after the writes.] */
    CHECK(am_machine_step(&m) == AM_OK && am_machine_step(&m) == AM_OK && m.cpu.pc == PROGRAM_BASE + 8u,
          "*** R0563 (CC-41): two NOPs run and take nothing - their polls sample inside the writes' window");

    m.bus.external_ipl = 5u;
    CHECK(paula_level(&m) == 2u && wired_level(&m) == 7u,
          "*** CC-9: Paula presents 2, the connector drives 5, and the WIRES carry 7 - "
          "the bitwise OR of two 3-bit encodings, composed at the READ point");
    CHECK(am_machine_step(&m) == AM_OK && m.cpu.pc == HANDLER_FOR(7),
          "*** ...and the machine takes the NMI at $07C. THE DISCLOSED CONSEQUENCE, "
          "ASSERTED (ADR-0023 D4): bitwise OR makes level 7 - the unmaskable exception - "
          "SYNTHESISABLE from two sub-7, individually maskable drivers. Any release that "
          "gives external_ipl a real driver must confront rkm_0305's warning");
    CHECK(m.bus.prev_ipl == 7u,
          "the sample history holds the COMPOSED level, not either driver's own");

    /* Consequence (ii): a held 7 masks Paula while the hold lasts. */
    CHECK(am_machine_step(&m) == AM_OK && mask_of(&m) == 0u,
          "the NMI handler's first instruction lowers the mask back to 0 - so nothing "
          "below is explained by the CPU's own mask");
    CHECK(paula_level(&m) == 2u && m.bus.external_ipl == 5u && wired_level(&m) == 7u,
          "Paula's level-2 request is still latched and the connector is still held");
    pc_before = m.cpu.pc;
    CHECK(am_machine_step(&m) == AM_OK && am_machine_step(&m) == AM_OK
              && m.cpu.pc == pc_before + 4u,
          "*** two further steps execute the handler's own NOPs and take NOTHING - a "
          "held composed 7 does not retrigger (the level-7 edge rule) and Paula's "
          "pending level 2 is MASKED while the hold lasts: the faithful behaviour of "
          "holding all three lines low, disclosed in advance and asserted here");

    m.bus.external_ipl = 0u;
    CHECK(wired_level(&m) == 2u,
          "the connector releases and the wires carry Paula's own level again");
    CHECK(am_machine_step(&m) == AM_OK && m.cpu.pc == HANDLER_FOR(2),
          "*** ...and the level-2 request that was masked all along is taken at once - "
          "nothing about it was lost, it was only outvoted on the wires");

    /* The bus field is the connector's, and nothing else writes it. */
    CHECK(am_machine_reset(&m) == AM_OK && m.bus.external_ipl == 0u,
          "*** am_machine_reset clears the connector's drive - am_bus_reset returns the "
          "model to power-on posture and a held external drive is not state that "
          "survives it (ADR-0023 D4, re-attempt condition 9)");
}

/* ------------------------------------------------------------------ */
/* 8. Determinism across the whole chain (design Sec 7.8)             */
/* ------------------------------------------------------------------ */

static void test_two_machines_stay_state_identical(void)
{
    static am_machine_t a;
    static am_machine_t b;
    unsigned i;
    unsigned entries_seen = 0u;
    int steps_ok = 1;
    int backbone_was_live = 0;

    printf("test_two_machines_stay_state_identical\n");
    memset(&a, 0, sizeof(a));
    memset(&b, 0, sizeof(b));
    compose_with_mask_zero(&a);
    compose_with_mask_zero(&b);
    CHECK(machine_state_equal(&a, &b),
          "two independently composed machines are state-identical after the same "
          "preamble step");

    (void)bus_write16(&a, REG_INTENA, 0xC00Cu);
    (void)bus_write16(&b, REG_INTENA, 0xC00Cu);
    arm_cia_a_timer(&a);
    arm_cia_a_timer(&b);
    (void)bus_write16(&a, REG_INTREQ, 0x8004u);
    (void)bus_write16(&b, REG_INTREQ, 0x8004u);
    for (i = 0u; i < 200u; i++) {
        /*
         * pc is pinned to the same NOP every iteration - R0406's own
         * idiom in test_machine_cia.c - so that every step is either a
         * KNOWN instruction or an interrupt entry. Left free-running,
         * the CPU walks off the end of the seeded handlers into
         * unseeded chip RAM, and a determinism suite about INTERRUPTS
         * would then also be asserting something about how illegal
         * opcodes behave, which is not its question.
         */
        a.cpu.pc = PROGRAM_BASE + 4u;
        b.cpu.pc = PROGRAM_BASE + 4u;
        if (am_machine_step(&a) != AM_OK || am_machine_step(&b) != AM_OK) {
            steps_ok = 0;
            break;
        }
        /*
         * LIVENESS, OBSERVED DURING THE RUN AND NOT AFTER IT. The first
         * draft of this suite asserted at the END that the backbone had
         * been exercised - and failed, correctly: the i == 40 cleanup
         * below is the test's own, and it clears every field the
         * end-state check was reading. A guard against a vacuous
         * determinism test must sample while the state it is guarding
         * still exists (recorded rather than silently corrected, per the
         * project's habit with test-authoring bugs).
         */
        if (a.chipset.intreq != 0u || a.chipset.cia_a.irq_line != 0u) {
            backbone_was_live = 1;
        }
        if (a.cpu.pc != PROGRAM_BASE + 6u) {
            entries_seen++;   /* pc is a handler's, so this step WAS an entry */
        }
        if (i == 40u) {
            (void)bus_write16(&a, REG_INTREQ, 0x000Cu);
            (void)bus_write16(&b, REG_INTREQ, 0x000Cu);
            (void)bus_read8(&a, CIAA_REG(AM_CIA_REG_ICR));
            (void)bus_read8(&b, CIAA_REG(AM_CIA_REG_ICR));
        }
        if (i == 80u) {
            a.bus.external_ipl = 3u;
            b.bus.external_ipl = 3u;
        }
        if (i == 90u) {
            a.bus.external_ipl = 0u;
            b.bus.external_ipl = 0u;
        }
    }
    CHECK(steps_ok, "200 identical steps run on each machine, through soft interrupts, "
                    "a real CIA chain and a connector drive");
    CHECK(backbone_was_live && entries_seen >= 2u,
          "*** the run really exercised the backbone rather than idling past it: a request "
          "was live during it, and at least TWO autovector entries were taken - the "
          "software SOFT one and the CIA's own PORTS one");
    CHECK(machine_state_equal(&a, &b),
          "*** the two machines are STILL STATE-IDENTICAL - intena, intreq, ipl and the "
          "two prev-line scalars joined the determinism surface for free, because "
          "ADR-0022 D2 forbids any pointer inside am_chipset_t");
    CHECK(machine_wiring_is_sound(&a) && machine_wiring_is_sound(&b),
          "each machine's wiring still points only into itself");

    /* Two negative controls: one for the memcmp'd chipset state, one for
     * the field-by-field bus comparison, which is the half that has to
     * be maintained by hand in five files. */
    b.chipset.intreq = (uint16_t)(b.chipset.intreq ^ 0x0100u);
    CHECK(!machine_state_equal(&a, &b),
          "*** a one-bit divergence in INTREQ is DETECTED - the chipset memcmp really "
          "covers the new registers");
    b.chipset.intreq = a.chipset.intreq;
    b.bus.external_ipl = (uint8_t)(b.bus.external_ipl ^ 0x07u);
    CHECK(!machine_state_equal(&a, &b),
          "*** and so is a divergence in bus.external_ipl - the bus is compared FIELD BY "
          "FIELD, so this is the assertion that proves all five helpers were updated "
          "rather than assumed (ADR-0023's Consequences, re-attempt condition 8)");
}

/* ------------------------------------------------------------------ */
/* 9. Argument validation for the new public surface                  */
/* ------------------------------------------------------------------ */

static void test_new_api_argument_validation(void)
{
    static am_machine_t m;
    static am_chipset_t uninitialized;
    uint16_t value = 0xA5A5u;

    printf("test_new_api_argument_validation\n");
    memset(&m, 0, sizeof(m));
    memset(&uninitialized, 0, sizeof(uninitialized));
    seed_machine(&m);
    CHECK(machine_reset_dismissing_overlay(&m) == AM_OK, "composed reset returns AM_OK");

    CHECK(am_chipset_custom_read(NULL, AM_CHIPSET_CUSTOM_INTENAR, &value)
              == AM_ERROR_INVALID_ARGUMENT,
          "am_chipset_custom_read(NULL, ...) is rejected");
    CHECK(am_chipset_custom_read(&m.chipset, AM_CHIPSET_CUSTOM_INTENAR, NULL)
              == AM_ERROR_INVALID_ARGUMENT,
          "...and so is a NULL output pointer: the value is the whole result");
    CHECK(am_chipset_custom_read(&uninitialized, AM_CHIPSET_CUSTOM_INTENAR, &value)
              == AM_ERROR_NOT_INITIALIZED,
          "...and an uninitialized chipset");
    CHECK(am_chipset_custom_read(&m.chipset, AM_CHIPSET_CUSTOM_INTENA, &value)
              == AM_ERROR_INVALID_ARGUMENT,
          "*** READING a write-only select is the CALLER's routing defect and is "
          "REJECTED, never masked - the same contract am_cia_read gives a register "
          "select above 15 (the memory decode never produces this)");
    CHECK(value == 0xA5A5u, "no rejected read wrote through the output pointer");

    CHECK(am_chipset_custom_write(NULL, AM_CHIPSET_CUSTOM_INTENA, 0x8001u)
              == AM_ERROR_INVALID_ARGUMENT,
          "am_chipset_custom_write(NULL, ...) is rejected");
    CHECK(am_chipset_custom_write(&uninitialized, AM_CHIPSET_CUSTOM_INTENA, 0x8001u)
              == AM_ERROR_NOT_INITIALIZED,
          "...and an uninitialized chipset");
    CHECK(am_chipset_custom_write(&m.chipset, AM_CHIPSET_CUSTOM_INTENAR, 0x8001u)
              == AM_ERROR_INVALID_ARGUMENT,
          "*** WRITING a read-only select is rejected for the same reason");
    CHECK(am_chipset_custom_write(&m.chipset, 200u, 0x8001u) == AM_ERROR_INVALID_ARGUMENT
              && am_chipset_custom_read(&m.chipset, 200u, &value)
                     == AM_ERROR_INVALID_ARGUMENT,
          "a select outside the four claimed registers is rejected by both entry points");
    CHECK(m.chipset.intena == 0u && m.chipset.intreq == 0u,
          "and no rejected call changed any register");

    CHECK(am_chipset_custom_write(&m.chipset, AM_CHIPSET_CUSTOM_INTENA, 0xC008u) == AM_OK
              && am_chipset_custom_read(&m.chipset, AM_CHIPSET_CUSTOM_INTENAR, &value)
                     == AM_OK && value == 0x4008u,
          "a live chipset accepts the pair and reads the stored value back");
    CHECK(am_chipset_tick(&m.chipset, &m.timing, &m.memory) == AM_OK,
          "am_chipset_tick still returns AM_OK - the edge sampling and derivation are "
          "infallible on the real-work path (ADR-0022's stated rule, unchanged)");
    CHECK(m.chipset.ipl == 0u,
          "...and this tick presented nothing: enabled but not requested is level 0");
}

int main(void)
{
    printf("=== Aminds R0407 Custom Chipset - the interrupt backbone (ADR-0023) "
           "verification ===\n\n");

    test_register_protocol();
    test_level_derivation();
    test_soft_interrupt_end_to_end();
    test_the_full_cia_chain();
    test_level_latch_in_both_orders();
    test_reset_instruction_clears_the_backbone();
    test_connector_composition();
    test_two_machines_stay_state_identical();
    test_new_api_argument_validation();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
