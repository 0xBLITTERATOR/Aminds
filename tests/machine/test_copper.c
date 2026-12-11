/*
 * test_copper.c
 *
 * Host-Side Automated Validation for R0411 - Custom Chipset: THE COPPER
 * (ADR-0027 revision 2, Accepted subject to ratification after a failed
 * Gate 2 and a re-attempt that passed with twelve conditions). Same
 * tiny, dependency-free [PASS]/[FAIL] style as every other test file
 * here.
 *
 * The NINE groups below are the nine
 * releases/R0411_Copper/docs/copper_design.md Sec 6 names, in its
 * order, and specification S-5
 * (releases/R0411_Copper/specs/copper_implementation.md) makes that
 * list binding.
 *
 * WHAT IS UNDER TEST. The Copper is the machine's first
 * GUEST-PROGRAMMABLE agent, so unlike every previous chipset suite the
 * subject here is a PROGRAM: lists assembled into chip RAM by the test
 * and executed by the model. Every assertion below is about one of
 *
 *   which colour clocks the Copper CLAIMS   (cop_claimed, and the CPU
 *                                            denials that follow)
 *   what its MOVEs reach, and what the CDANG gate stops them reaching
 *   when its WAIT and SKIP comparisons are satisfied
 *   where cop_pc ends up  (the strobes, the programmed jump, the VB
 *                          reload, the skip distance)
 *
 * THE COMPARISON ORACLE IS THE MANUAL'S OWN, AND THAT IS THE POINT.
 * Revision 1 of ADR-0027 shipped a mask that zeroed VP7, and its
 * proposed group 4 could not detect the error: every assertion it named
 * passed under the broken formula. So group 4 here is built from
 * printed listings and printed line numbers - node0054's
 * `DC.W $9601,$FF00` waiting for LINE 150, node004D's WAIT (0,255)
 * firing at LINE 255, node005B's two loops, node004B's own $FFE2
 * ceiling - and each of those vectors is annotated with what the
 * withdrawn formula would have produced instead. A test that took its
 * expectation from am_chipset.c would prove nothing; a test that took
 * it from the ADR would have proved the wrong thing twice.
 *
 * ONE VECTOR IS DELIBERATELY NOT THE MANUAL'S COMMENT. node005B's
 * second-loop skip is printed as `DC.W $FF01,$FE01 ; Skip if VP>=255`,
 * but IR2 $FE01 has VE0 = 0, so VP0 is not enabled and the encoding
 * skips from VP >= 254. The vector below is written FROM THE ENCODING
 * and the manual's comment is recorded as loose (the Gate 2 re-attempt's
 * NF-8) - the model is not bent to a comment.
 *
 * THE TWO WRITE PATHS, and why both, exactly as R0410's suite uses them:
 *
 *   chip_write() - am_chipset_custom_write / _strobe directly. Costs NO
 *                  machine time, so a list can be armed at an exactly
 *                  known colour clock. Every timing assertion below
 *                  needs that precision, and a bus write - which is
 *                  ARBITRATED and whose cost depends on the very theft
 *                  under test - could not give it.
 *   bus_*()      - am_memory_read/write through $DFF000, the
 *                  historically faithful path. Group 1 drives the
 *                  DECODE with it, including the read-strobe, the byte
 *                  lanes and the long-word idiom.
 *
 * PAL IS THE PROFILE THROUGHOUT (am_machine_init's own): every line is
 * 227 CCK and the frame is 312 lines, so hpos runs $00-$E2 and the
 * largest beam composite the comparison can ever see is $FFE2 - which
 * is node004B's own printed figure, and the reason the documented stop
 * idiom stops.
 *
 * NO ORACLE COVERS ANY OF THIS: SingleStepTests and MCL68 are CPU-only
 * and never touch $DFF000 or Agnus. Disclosed per R0402 S-6's
 * precedent - the evidence below is purpose-built assertions against
 * the quoted AHRM nodes of the release's own research record
 * F-CP1..F-CP13.
 */
#include "aminds/am_machine.h"
#include "aminds/am_bus.h"
#include "aminds/am_chipset.h"
#include "aminds/am_timing.h"
#include "aminds/am_cpu.h"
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

/* ------------------------------------------------------------------ *
 * The addresses this release adds (ADR-0027 Decision 1) and the ones it
 * writes through. Spelled as literals: a test that imports its oracle
 * from the implementation proves nothing.
 * ------------------------------------------------------------------ */
#define REG_DMACONR   0x00DFF002u
#define REG_COPCON    0x00DFF02Eu
#define REG_COP1LCH   0x00DFF080u
#define REG_COP1LCL   0x00DFF082u
#define REG_COP2LCH   0x00DFF084u
#define REG_COP2LCL   0x00DFF086u
#define REG_COPJMP1   0x00DFF088u
#define REG_COPJMP2   0x00DFF08Au
#define REG_COPINS    0x00DFF08Cu   /* NOT claimed - node002A's dummy address */
#define REG_DIWSTRT   0x00DFF08Eu
#define REG_DIWSTOP   0x00DFF090u
#define REG_DDFSTRT   0x00DFF092u
#define REG_DDFSTOP   0x00DFF094u
#define REG_DMACON    0x00DFF096u
#define REG_INTENA    0x00DFF09Au
#define REG_INTREQ    0x00DFF09Cu
#define REG_BPLCON0   0x00DFF100u
#define REG_BPL1MOD   0x00DFF108u
#define REG_BPL2MOD   0x00DFF10Au

/* The MOVE destination field is a REGISTER OFFSET (IR1 bits 8-1, F-CP2),
 * so a Copper list names $108 where the CPU names $DFF108. */
#define OFF_BLTDDAT   0x0000u   /* $00-$3E: never writable (node0052) */
#define OFF_COPCON    0x002Eu   /* inside the never range - the source's own irony */
#define OFF_BLTCON0   0x0040u   /* $40-$7E: CDANG's range */
#define OFF_COP1LCH   0x0080u
#define OFF_COP1LCL   0x0082u
#define OFF_COP2LCH   0x0084u
#define OFF_COP2LCL   0x0086u
#define OFF_COPJMP1   0x0088u
#define OFF_COPJMP2   0x008Au
#define OFF_DMACON    0x0096u
#define OFF_INTREQ    0x009Cu
#define OFF_BPLCON0   0x0100u
#define OFF_BPL1MOD   0x0108u
#define OFF_BPL2MOD   0x010Au
/* R0427 (ADR-0037 D2): this was OFF_UNCLAIMED $0180 until Denise claimed
 * the thirty-two colour registers. Every use below needs an offset that
 * is >= $80 (so CDANG does not block it) AND unclaimed (so the MOVE
 * vanishes and only the Copper's own progress is observable). $01F6 is
 * both, permanently: it is one of the twelve even offsets node0060's
 * address table never lists, and its terminal rows declare $1E6-$1FC
 * RESERVED. A CLAIM CORRECTION at every site - the assertions are about
 * the COPPER, and none of them was ever about COLOR00. */
#define OFF_UNCLAIMED 0x01F6u   /* >= $80, RESERVED: allowed, and vanishes */

#define DMACON_SET    0x8000u
#define DMACON_DMAEN  0x0200u   /* F-AG5 Table 7-6 bit 9 */
#define DMACON_BPLEN  0x0100u   /* F-AG5 Table 7-6 bit 8 */
#define DMACON_COPEN  0x0080u   /* F-AG5 Table 7-6 bit 7 - F-CP7's own stop switch */
#define COPCON_CDANG  0x0002u   /* node0029: COPCON "is a 1-bit register" */
#define BPLCON0_HIRES 0x8000u
#define BPU(n)        ((uint16_t)((uint16_t)(n) << 12))

/* INTREQ bit 4 is COPER, level 3 (node0036's register summary). node005E's
 * own Table 2-1 labels it "COPEN", which is DMACON bit 7's name - the
 * recorded misprint (F-CP9), corroborated by node005B's own
 * `DC.W INTREQ,$8010`. */
#define INT_SETCLR    0x8000u
#define INT_INTEN     0x4000u
#define INT_COPER     0x0010u

/* The 18-bit word pointer's live field, bits 18:1 (F-CP6, BPLxPT's shape). */
#define PT_MASK       0x0007FFFEu

/* Chip-RAM layout. The two lists sit far from the CPU's own program and
 * from every bitplane pointer used below. */
#define LIST1         0x00002000u
#define LIST2         0x00002400u
#define LIST3         0x00002800u
#define CHIP_PROBE    0x00040000u

/* Markers a MOVE leaves in a register the test can read back. BPL1MOD
 * and BPL2MOD are chosen because they are write-only registers with no
 * effect at all while bitplane DMA is off. */
#define MARK1         0x4711
#define MARK2         0x1234

/* PAL: 227 CCK per line, 312 lines. */
#define LINE_CCK      227u
#define FRAME_LINES   312u
#define HMAX          256

/* ------------------------------------------------------------------ *
 * Instruction encoders - THE TEST'S OWN, transcribed from F-CP2/3/4 and
 * node005F's encoding table, never imported.
 *
 *   MOVE  IR1 = DA8-1 (bit 0 = 0)              IR2 = the 16 data bits
 *   WAIT  IR1 = VP:VP7-0, HP:HP8-1, bit 0 = 1  IR2 = BFD:VE:HE, bit 0 = 0
 *   SKIP  as WAIT, with IR2 bit 0 = 1
 * ------------------------------------------------------------------ */
static uint16_t move_ir1(uint16_t offset) { return (uint16_t)(offset & 0x01FEu); }

static uint16_t wait_ir1(uint16_t vp, uint16_t hp)
{
    return (uint16_t)(((vp & 0xFFu) << 8) | (hp & 0xFEu) | 1u);
}

static uint16_t wait_ir2(uint16_t ve, uint16_t he)
{
    /* Bit 15 is BFD, not VE7 - node005F's table, and the reason VP7 can
     * never be masked. Set here as the manual's own listings set it
     * ("Normally, this bit is a 1", node004B); it has no effect this
     * release, with no blitter to be finished (I-7's BBUSY = 0). */
    return (uint16_t)(0x8000u | ((ve & 0x7Fu) << 8) | (he & 0xFEu));
}

static uint16_t skip_ir2(uint16_t ve, uint16_t he)
{
    return (uint16_t)(wait_ir2(ve, he) | 1u);
}

/* ------------------------------------------------------------------ *
 * Bus-path and chipset-path helpers
 * ------------------------------------------------------------------ */
static am_status_t bus_write16(am_machine_t *m, uint32_t address, uint16_t value)
{
    return am_memory_write16(&m->memory, address, value);
}

static uint16_t bus_read16(am_machine_t *m, uint32_t address)
{
    uint16_t value = 0xEEEEu;

    if (am_memory_read16(&m->memory, address, &value) != AM_OK) {
        return 0xEEEEu;   /* a poison the assertions cannot mistake for $0000 */
    }
    return value;
}

static void chip_write(am_machine_t *m, uint8_t sel, uint16_t value)
{
    (void)am_chipset_custom_write(&m->chipset, sel, value);
}

static am_status_t compose(am_machine_t *m)
{
    memset(m, 0, sizeof(*m));
    return am_machine_init(m);
}

/* One Copper instruction into chip RAM, through the UNTIMED storage
 * path so that assembling a list costs no machine time. */
static void list_put(am_machine_t *m, uint32_t base, unsigned index,
                     uint16_t ir1, uint16_t ir2)
{
    (void)am_memory_storage_write16(&m->memory, base + (uint32_t)index * 4u, ir1);
    (void)am_memory_storage_write16(&m->memory, base + (uint32_t)index * 4u + 2u, ir2);
}

/*
 * Arms a list: COP1LC := base, then the jump strobe, then the enables -
 * node0056's own documented startup order ("you must initialize one of
 * the Copper location registers ... before Copper DMA is turned on").
 * Every step is a direct chipset call, so the beam does not move and
 * the caller decides exactly which colour clock the Copper starts on.
 */
static void arm(am_machine_t *m, uint32_t base)
{
    chip_write(m, AM_CHIPSET_CUSTOM_COP1LCH, (uint16_t)((base >> 16) & 0x0007u));
    chip_write(m, AM_CHIPSET_CUSTOM_COP1LCL, (uint16_t)(base & 0xFFFEu));
    (void)am_chipset_custom_strobe(&m->chipset, AM_CHIPSET_CUSTOM_COPJMP1);
    chip_write(m, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_COPEN));
}

/*
 * Machine time is advanced ONLY through the bus (ADR-0013 Decision 1 /
 * 3(d)); nothing here writes timing.hpos or timing.vpos.
 */
static int drive_to(am_machine_t *m, uint16_t vpos, uint16_t hpos)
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

static int drive_to_hpos(am_machine_t *m, uint16_t hpos)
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

/* n consecutive colour clocks of Copper claim, starting with the one
 * the machine is standing on. */
static int scan_claims(am_machine_t *m, uint8_t *claims, unsigned n)
{
    unsigned i;

    claims[0] = (uint8_t)(am_chipset_copper_claims(&m->chipset) ? 1 : 0);
    for (i = 1u; i < n; i++) {
        if (am_bus_elapse(&m->bus, 1u, &m->memory) != AM_OK) {
            return 0;
        }
        claims[i] = (uint8_t)(am_chipset_copper_claims(&m->chipset) ? 1 : 0);
    }
    return 1;
}

/* Runs until BPL1MOD carries MARK1, reporting the beam position at the
 * colour clock the write landed on. */
static int run_to_mark(am_machine_t *m, uint32_t guard, uint16_t *out_v, uint16_t *out_h)
{
    while (guard-- > 0u) {
        if (am_bus_elapse(&m->bus, 1u, &m->memory) != AM_OK) {
            return 0;
        }
        if (m->chipset.bpl1mod == (int16_t)MARK1) {
            if (out_v != NULL) {
                *out_v = m->timing.vpos;
            }
            if (out_h != NULL) {
                *out_h = m->timing.hpos;
            }
            return 1;
        }
    }
    return 0;
}

/*
 * Runs until the Copper LEAVES the WAITING state, reporting the beam
 * position at that colour clock - which IS the instant the comparison
 * was satisfied.
 *
 * ADDED DURING GATE 3, AND THE REASON IS RECORDED because it caught a
 * real test-authoring error rather than a style preference. Two of
 * group 4's vectors were first written against the position at which
 * the WAIT's following MOVE lands, and that is four colour clocks
 * later: node005B's `$80E3,$80FE` is satisfied at (line 128, hpos $E2)
 * - the manual's own answer, and what the model does - but its MOVE
 * marks its register at (line 129, hpos $02), because $E2 is the last
 * colour clock of a PAL line. The vectors are about WHEN THE
 * COMPARISON IS SATISFIED, so they are asserted on that instant
 * directly instead of on a consequence of it.
 */
static int run_to_wake(am_machine_t *m, uint32_t guard, uint16_t *out_v,
                       uint16_t *out_h)
{
    int waited = 0;

    while (guard-- > 0u) {
        if (am_bus_elapse(&m->bus, 1u, &m->memory) != AM_OK) {
            return 0;
        }
        if (m->chipset.cop_state == (uint8_t)AM_CHIPSET_COP_WAITING) {
            waited = 1;
            continue;
        }
        if (waited) {
            *out_v = m->timing.vpos;
            *out_h = m->timing.hpos;
            return 1;
        }
    }
    return 0;
}

/* ------------------------------------------------------------------ *
 * State equality and wiring (ADR-0015 D8), copied field for field the
 * way every whole-machine suite in this project copies them. This is
 * the TENTH such implementation, and the chipset memcmp covers all
 * EIGHT of R0411's new fields for nothing - which is exactly why
 * ADR-0027 D2 kept every one of them a scalar.
 * ------------------------------------------------------------------ */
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
        return 0;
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

/* Shared machines. am_machine_t carries a megabyte of storage, so the
 * suite keeps its instances in static storage rather than on the
 * stack. */
static am_machine_t g_m;
static am_machine_t g_a;
static am_machine_t g_b;

/* ================================================================== *
 * GROUP 1 - the registers: the composing pairs, COPCON's one bit, and
 *           THE STROBE ON BOTH DIRECTIONS (the group's centrepiece)
 * ================================================================== */
static void test_group1_registers(void)
{
    printf("test_group1_registers\n");

    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    CHECK(machine_wiring_is_sound(&g_m), "and is wired the way am_machine_init wires it");

    /* COPCON: one bit, and a SOURCED reset value. */
    CHECK(g_m.chipset.copcon == 0x0000u,
          "*** COPCON resets to 0 and the zero is SOURCED, not conventional: "
          "\"This bit is cleared by power-on reset\" (node0029, F-CP13)");
    CHECK(bus_write16(&g_m, REG_COPCON, 0xFFFFu) == AM_OK
              && g_m.chipset.copcon == COPCON_CDANG,
          "*** COPCON stores bit 1 and nothing else - node0029: \"This is a 1-bit "
          "register\", so $FFFF leaves $0002 and every other bit is write-ignored");
    CHECK(bus_write16(&g_m, REG_COPCON, 0x0000u) == AM_OK && g_m.chipset.copcon == 0u,
          "...and it clears again: a plain register, no SET/CLR protocol");
    CHECK(bus_read16(&g_m, REG_COPCON) == 0x0000u,
          "COPCON is WRITE-ONLY: a read is a direction mismatch and falls to the "
          "window's placeholder");

    /* The two composing pairs - BPLxPT's shape exactly (F-CP6). */
    CHECK(bus_write16(&g_m, REG_COP1LCH, 0xFFFFu) == AM_OK
              && g_m.chipset.cop1lc == 0x00070000u,
          "*** COP1LCH contributes bits 18:16 ONLY - F-CP6's \"high 3 bits\", the same "
          "composition BPLxPT uses, so $FFFF leaves $00070000");
    CHECK(bus_write16(&g_m, REG_COP1LCL, 0xFFFFu) == AM_OK
              && g_m.chipset.cop1lc == 0x0007FFFEu,
          "*** COP1LCL contributes bits 15:1 with bit 0 FORCED 0 - the pointer is "
          "always even, and neither half disturbs the other's bits");
    CHECK(bus_write16(&g_m, REG_COP2LCH, 0x0002u) == AM_OK
              && bus_write16(&g_m, REG_COP2LCL, 0x1235u) == AM_OK
              && g_m.chipset.cop2lc == 0x00021234u,
          "COP2LC composes the same way and is a separate register");
    CHECK(g_m.chipset.cop1lc == 0x0007FFFEu,
          "...and writing COP2LC left COP1LC alone");
    CHECK(am_memory_write32(&g_m.memory, REG_COP1LCH, 0x00051235u) == AM_OK
              && g_m.chipset.cop1lc == 0x00051234u,
          "*** the AHRM's own long-word idiom (F-CP6: written \"as one long word\" to "
          "the H register) decomposes into COP1LCH then COP1LCL through the EXISTING "
          "two-word path - no new mechanism, and bit 0 still forced");

    /*
     * THE CENTREPIECE (F-CP12, the rev-1 blocker): the strobe fires on
     * ANY access. The manual's own startup code is a READ -
     * `MOVE.W COPJMP1(a1),d0 ; Causes copper to load PC from COP1LC`
     * (node0056), and node002B's Appendix A direction column prints
     * COPJMP1/2 as "S" where every other register is R, W or R/W.
     */
    CHECK(compose(&g_m) == AM_OK, "a fresh machine composes");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COP1LCH, 0x0000u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COP1LCL, 0x1000u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COP2LCH, 0x0001u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COP2LCL, 0x2000u);
    CHECK(g_m.chipset.cop_pc == 0u && g_m.chipset.cop_state == 0u,
          "the Copper starts at PC 0 in state FETCH1 - convention CC-17, over a "
          "silence node002A itself admits, with FETCH1 PINNED at 0 so init's memset "
          "and reset's explicit lines agree");
    CHECK(bus_write16(&g_m, REG_COPJMP1, 0x0000u) == AM_OK
              && g_m.chipset.cop_pc == 0x00001000u,
          "a WRITE to COPJMP1 reloads the PC from COP1LC (F-CP6)");
    CHECK(bus_read16(&g_m, REG_COPJMP2) == 0x0000u
              && g_m.chipset.cop_pc == 0x00012000u,
          "*** AND SO DOES A READ: a read of COPJMP2 returns the window's placeholder "
          "$0000 and STROBES - the manual's own startup idiom `MOVE.W COPJMP1(a1),d0` "
          "(node0056, F-CP12), with node002B's \"when written to\" the recorded outlier");
    {
        uint8_t byte_value = 0xEEu;

        g_m.chipset.cop_pc = 0u;
        CHECK(am_memory_read8(&g_m.memory, REG_COPJMP1 + 1u, &byte_value) == AM_OK
                  && byte_value == 0x00u && g_m.chipset.cop_pc == 0x00001000u,
              "*** a BYTE read of the ODD lane $089 strobes ONCE too - the same select "
              "through the window's word mask - and returns the placeholder byte");
        g_m.chipset.cop_pc = 0u;
        CHECK(am_memory_write8(&g_m.memory, REG_COPJMP1, 0x12u) == AM_OK
                  && g_m.chipset.cop_pc == 0x00001000u,
              "*** a BYTE WRITE strobes as well: convention CC-7 ignores a byte write "
              "to a register that HOLDS a value, and a strobe holds none - there is no "
              "half of one to write, and the sources say ANY access");
        g_m.chipset.cop_pc = 0u;
        CHECK(am_memory_write32(&g_m.memory, REG_COPJMP1, 0x00000000u) == AM_OK
                  && g_m.chipset.cop_pc == 0x00012000u,
              "*** a LONG-WORD access at $088 is two word cycles - COPJMP1 then "
              "COPJMP2, two strobes, the PC ending at COP2LC - the same shape a "
              "long word at $09A gives INTENA then INTREQ");
    }
    CHECK(g_m.chipset.cop_state == 0u,
          "every strobe leaves the state at FETCH1: the reloaded PC is fetched from, "
          "not resumed into");

    /* COPINS is NOT claimed - node002A's dummy address (Decision 1). The
     * comparison is field by field rather than a whole-struct memcmp,
     * because a bus access advances machine time and the two CIAs tick
     * with it - a memcmp here would assert something else entirely. */
    {
        uint32_t pc_before;
        uint16_t ir1_before;
        uint16_t ir2_before;
        uint32_t lc1_before;

        pc_before = g_m.chipset.cop_pc;
        ir1_before = g_m.chipset.cop_ir1;
        ir2_before = g_m.chipset.cop_ir2;
        lc1_before = g_m.chipset.cop1lc;
        CHECK(bus_read16(&g_m, REG_COPINS) == 0x0000u
                  && g_m.chipset.cop_pc == pc_before,
              "COPINS $08C reads the window's placeholder, and does NOT strobe");
        CHECK(bus_write16(&g_m, REG_COPINS, 0xBEEFu) == AM_OK
                  && g_m.chipset.cop_pc == pc_before
                  && g_m.chipset.cop_ir1 == ir1_before
                  && g_m.chipset.cop_ir2 == ir2_before
                  && g_m.chipset.cop1lc == lc1_before,
              "*** and a write to COPINS reaches NO Copper state - it is not a "
              "register: node002A calls it \"a dummy address that is generated by the "
              "Copper whenever it is loading instructions into its own instruction "
              "register\", so claiming it would invent a register the map lacks");
    }

    /* The decode table's own contract (ADR-0027 D4a). */
    {
        uint8_t sel = 0xFFu;
        uint8_t cls = 0xFFu;

        CHECK(am_chipset_custom_decode(0x0088u, &sel, &cls) == AM_OK
                  && cls == (uint8_t)AM_CHIPSET_CUSTOM_CLASS_STROBE,
              "the ONE decode table reports $088 as the STROBE class");
        CHECK(am_chipset_custom_decode(0x0004u, &sel, &cls) == AM_OK
                  && cls == (uint8_t)AM_CHIPSET_CUSTOM_CLASS_BEAM,
              "...$004 as the BEAM class, whose entry point needs the clock as well");
        CHECK(am_chipset_custom_decode(0x008Cu, &sel, &cls) == AM_OK
                  && cls == (uint8_t)AM_CHIPSET_CUSTOM_CLASS_NONE,
              "...$08C (COPINS) as unclaimed");
        CHECK(am_chipset_custom_decode(0x0083u, &sel, &cls) == AM_OK
                  && cls == (uint8_t)AM_CHIPSET_CUSTOM_CLASS_NONE,
              "*** and an ODD offset as unclaimed - never masked into the even one "
              "next door, which would answer a question nobody asked");
        CHECK(am_chipset_custom_decode(0x0088u, NULL, &cls) == AM_ERROR_INVALID_ARGUMENT
                  && am_chipset_custom_decode(0x0088u, &sel, NULL)
                         == AM_ERROR_INVALID_ARGUMENT,
              "the lookup is pure but not careless: a NULL out pointer is rejected");
        CHECK(am_chipset_custom_strobe(&g_m.chipset, AM_CHIPSET_CUSTOM_DMACON)
                  == AM_ERROR_INVALID_ARGUMENT
                  && am_chipset_custom_strobe(NULL, AM_CHIPSET_CUSTOM_COPJMP1)
                         == AM_ERROR_INVALID_ARGUMENT,
              "the strobe entry point owns exactly two selects and rejects the rest - "
              "a caller routing defect, never coerced");
        CHECK(am_chipset_custom_write(&g_m.chipset, AM_CHIPSET_CUSTOM_COPJMP1, 0u)
                  == AM_ERROR_INVALID_ARGUMENT,
              "...and the strobes are NOT am_chipset_custom_write's, exactly as the "
              "beam selects are not am_chipset_custom_read's");
    }
}

/* ================================================================== *
 * GROUP 2 - MOVE end to end, and F-CP1's printed four colour clocks
 * ================================================================== */
static void test_group2_move(void)
{
    uint8_t claims[32];

    printf("test_group2_move\n");

    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    list_put(&g_m, LIST1, 0u, move_ir1(OFF_BPL1MOD), (uint16_t)MARK1);
    list_put(&g_m, LIST1, 1u, move_ir1(OFF_BPL2MOD), (uint16_t)MARK2);
    list_put(&g_m, LIST1, 2u, wait_ir1(0xFFu, 0xFEu), wait_ir2(0x7Fu, 0xFEu));

    if (drive_to_hpos(&g_m, 0x0020u)) {
        arm(&g_m, LIST1);
        CHECK(am_bus_elapse(&g_m.bus, 20u, &g_m.memory) == AM_OK
                  && g_m.chipset.bpl1mod == (int16_t)MARK1
                  && g_m.chipset.bpl2mod == (int16_t)MARK2,
              "*** a list in chip RAM MOVEs values into two registers through the "
              "ratified direct-register path - the Copper's fetch reads chip storage "
              "through R0410's threaded view and nothing new was plumbed for it");
    } else {
        CHECK(0, "the machine reached hpos $20");
    }

    /* THE FOUR COLOUR CLOCKS, F-CP1's own printed figure. */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    list_put(&g_m, LIST1, 0u, move_ir1(OFF_UNCLAIMED), 0x0F00u);
    list_put(&g_m, LIST1, 1u, move_ir1(OFF_UNCLAIMED), 0x0E00u);
    list_put(&g_m, LIST1, 2u, move_ir1(OFF_UNCLAIMED), 0x0D00u);
    list_put(&g_m, LIST1, 3u, wait_ir1(0xFFu, 0xFEu), wait_ir2(0x7Fu, 0xFEu));
    if (drive_to_hpos(&g_m, 0x001Fu)) {
        arm(&g_m, LIST1);
        if (scan_claims(&g_m, claims, 16u)) {
            /* Standing on the ODD clock $1F: the first claim is the even
             * one that follows, and every claim after it is two clocks
             * later than the last. */
            CHECK(claims[0] == 0u && claims[1] == 1u && claims[2] == 0u
                      && claims[3] == 1u && claims[4] == 0u && claims[5] == 1u
                      && claims[6] == 0u && claims[7] == 1u,
                  "*** the Copper claims EVEN colour clocks only, one every two - "
                  "Figure 6-9's open boxes are \"Slots available for Blitter, Copper "
                  "and 68000\" and the 68000's class is the even one (F-CP11; "
                  "node0048's \"odd memory cycles\" is F-13's recorded outlier)");
            CHECK(claims[9] == 1u && claims[11] == 1u,
                  "*** and it never pauses between them: two fetches per instruction, "
                  "two clocks apart, so a MOVE spans FOUR colour clocks - F-CP1's "
                  "printed \"four memory cycle times ... per instruction\", available "
                  "here on every free even slot");
        }
    } else {
        CHECK(0, "the machine reached hpos $1F");
    }

    /* The instruction register is observable state, and it is the LAST
     * instruction fetched - COPINS's referent (Decision 2). Fifteen
     * colour clocks past hpos $1F the three MOVEs have run and the stop
     * WAIT's own two words are in the register. */
    CHECK(g_m.chipset.cop_ir1 == wait_ir1(0xFFu, 0xFEu)
              && g_m.chipset.cop_ir2 == wait_ir2(0x7Fu, 0xFEu),
          "cop_ir1/cop_ir2 hold the instruction the Copper last fetched - internal "
          "state the model exposes, where the hardware exposes only COPINS's dummy "
          "address on the bus");

    /* A MOVE to an offset the map does not claim VANISHES - and $1F6 is
     * one of node0060's own RESERVED offsets, which no release can
     * claim (R0427 moved this probe off COLOR00 $180, which ADR-0037 D2
     * claims). */
    {
        CHECK(compose(&g_m) == AM_OK, "a machine composes");
        list_put(&g_m, LIST1, 0u, move_ir1(OFF_UNCLAIMED), 0xABCDu);
        list_put(&g_m, LIST1, 1u, wait_ir1(0xFFu, 0xFEu), wait_ir2(0x7Fu, 0xFEu));
        if (drive_to_hpos(&g_m, 0x0020u)) {
            arm(&g_m, LIST1);
            (void)am_bus_elapse(&g_m.bus, 16u, &g_m.memory);
            CHECK(g_m.chipset.cop_pc == LIST1 + 8u
                      && g_m.chipset.bplcon0 == 0u && g_m.chipset.bpl1mod == 0
                      && g_m.chipset.bpl2mod == 0 && g_m.chipset.intreq == 0u
                      && g_m.chipset.copcon == 0u && g_m.chipset.ddfstrt == 0u
                      && g_m.chipset.diwstrt == 0u && g_m.chipset.bpl_dat[0] == 0u,
                  "*** a MOVE to an offset the map does not claim changes nothing but "
                  "the Copper's own progress - the RESERVED $1F6 is allowed (>= $80) "
                  "and vanishes, because node0060's address table never lists it and "
                  "no register lives there to store into");
        } else {
            CHECK(0, "the machine reached hpos $20");
        }
    }

    /* The bench posture: a NULL storage view fetches nothing AND claims
     * nothing (the Gate 2 re-attempt's NF-7b). */
    {
        CHECK(compose(&g_m) == AM_OK, "a machine composes");
        list_put(&g_m, LIST1, 0u, move_ir1(OFF_BPL1MOD), (uint16_t)MARK1);
        if (drive_to_hpos(&g_m, 0x0020u)) {
            arm(&g_m, LIST1);
            CHECK(am_bus_elapse(&g_m.bus, 32u, NULL) == AM_OK
                      && g_m.chipset.bpl1mod == 0
                      && g_m.chipset.cop_pc == LIST1
                      && !am_chipset_copper_claims(&g_m.chipset),
                  "*** a NULL storage view leaves the Copper FROZEN in FETCH1 and "
                  "CLAIMING NOTHING - bpl_tick's own bench posture, stated because the "
                  "answer is CPU-timing-visible: a bench machine's timing is exactly "
                  "what it was before the Copper existed");
        } else {
            CHECK(0, "the machine reached hpos $20");
        }
    }
}

/* ================================================================== *
 * GROUP 3 - the CDANG gate: A REFUSED MOVE HALTS THE COPPER
 *           (CC-18', R0458 / ADR-0027 Amendment A1, ratified
 *           2026-09-11; it replaced CC-18 "suppress and continue")
 * ================================================================== */

/* Elapses one colour clock at a time until the Copper is HALTED; the
 * beam position of that colour clock is reported. */
static int run_to_halt(am_machine_t *m, uint32_t guard, uint16_t *out_h)
{
    while (guard-- > 0u) {
        if (am_bus_elapse(&m->bus, 1u, &m->memory) != AM_OK) {
            return 0;
        }
        if (m->chipset.cop_state == (uint8_t)AM_CHIPSET_COP_HALTED) {
            if (out_h != NULL) {
                *out_h = m->timing.hpos;
            }
            return 1;
        }
    }
    return 0;
}

static void test_group3_cdang(void)
{
    printf("test_group3_cdang\n");

    /* A refused MOVE, then an allowed one: the list must HALT. */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    list_put(&g_m, LIST1, 0u, move_ir1(OFF_BLTDDAT), 0xFFFFu);   /* $000 - never */
    list_put(&g_m, LIST1, 1u, move_ir1(OFF_BPL1MOD), (uint16_t)MARK1);
    list_put(&g_m, LIST1, 2u, wait_ir1(0xFFu, 0xFEu), wait_ir2(0x7Fu, 0xFEu));
    if (drive_to_hpos(&g_m, 0x0020u)) {
        arm(&g_m, LIST1);
        CHECK(am_bus_elapse(&g_m.bus, 20u, &g_m.memory) == AM_OK
                  && g_m.chipset.cop_state == (uint8_t)AM_CHIPSET_COP_HALTED
                  && g_m.chipset.bpl1mod != (int16_t)MARK1
                  && g_m.chipset.cop_pc == LIST1 + 4u,
              "*** a MOVE to $000 is REFUSED and THE COPPER HALTS: the next "
              "instruction never executes, and the PC stands past the refused pair - "
              "CC-18' (ADR-0027 A1): the primary sources are silent on a refused MOVE; "
              "Kickstart 1.3 relies on the halt (copinit + $A0), Francesco's A500 "
              "shows no garbage, WinUAE and vAmiga halt");
    } else {
        CHECK(0, "the machine reached hpos $20");
    }

    /* ...and it still costs its two slots: the halt lands on the IR2
     * cycle, exactly where an allowed MOVE's write lands. */
    {
        uint16_t h_halt = 0u;
        uint16_t h_plain = 0u;
        int got_halt;
        int got_plain;

        CHECK(compose(&g_m) == AM_OK, "a machine composes");
        list_put(&g_m, LIST1, 0u, move_ir1(OFF_BLTDDAT), 0xFFFFu);
        list_put(&g_m, LIST1, 1u, wait_ir1(0xFFu, 0xFEu), wait_ir2(0x7Fu, 0xFEu));
        got_halt = drive_to_hpos(&g_m, 0x0020u);
        if (got_halt) {
            arm(&g_m, LIST1);
            got_halt = run_to_halt(&g_m, 64u, &h_halt);
        }
        CHECK(compose(&g_a) == AM_OK, "a second machine composes");
        list_put(&g_a, LIST1, 0u, move_ir1(OFF_BPL1MOD), (uint16_t)MARK1);
        list_put(&g_a, LIST1, 1u, wait_ir1(0xFFu, 0xFEu), wait_ir2(0x7Fu, 0xFEu));
        got_plain = drive_to_hpos(&g_a, 0x0020u);
        if (got_plain) {
            arm(&g_a, LIST1);
            got_plain = run_to_mark(&g_a, 64u, NULL, &h_plain);
        }
        CHECK(got_halt && got_plain && h_halt == h_plain,
              "*** and the REFUSED MOVE STILL COSTS ITS TWO SLOTS: the halt takes effect "
              "on the colour clock an allowed MOVE's write lands on - node002A: \"RD = "
              "RAM data moved by MOVE instruction at IR2 time\"; the gate blocks the "
              "destination, never the cycle");
    }

    /* COPCON's own address is inside the never-range: a list cannot
     * grant itself CDANG - and now the attempt halts it. */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    list_put(&g_m, LIST1, 0u, move_ir1(OFF_COPCON), COPCON_CDANG);
    list_put(&g_m, LIST1, 1u, move_ir1(OFF_BPL1MOD), (uint16_t)MARK1);
    list_put(&g_m, LIST1, 2u, wait_ir1(0xFFu, 0xFEu), wait_ir2(0x7Fu, 0xFEu));
    if (drive_to_hpos(&g_m, 0x0020u)) {
        arm(&g_m, LIST1);
        (void)am_bus_elapse(&g_m.bus, 20u, &g_m.memory);
        CHECK(g_m.chipset.copcon == 0x0000u && g_m.chipset.bpl1mod != (int16_t)MARK1
                  && g_m.chipset.cop_state == (uint8_t)AM_CHIPSET_COP_HALTED,
              "*** a Copper list CANNOT GRANT ITSELF CDANG: COPCON's own address $02E "
              "is inside node0052's never-range ($00-$3E) - and under CC-18' the "
              "attempt halts the list");
    } else {
        CHECK(0, "the machine reached hpos $20");
    }

    /* $40-$7E: the CDANG range. Without CDANG the MOVE is refused and
     * the Copper halts; with it the list runs on. */
    {
        int halted_without;
        int continued_with;

        CHECK(compose(&g_m) == AM_OK, "a machine composes");
        list_put(&g_m, LIST1, 0u, move_ir1(OFF_BLTCON0), 0xFFFFu);
        list_put(&g_m, LIST1, 1u, move_ir1(OFF_BPL1MOD), (uint16_t)MARK1);
        list_put(&g_m, LIST1, 2u, wait_ir1(0xFFu, 0xFEu), wait_ir2(0x7Fu, 0xFEu));
        halted_without = drive_to_hpos(&g_m, 0x0020u);
        if (halted_without) {
            arm(&g_m, LIST1);
            (void)am_bus_elapse(&g_m.bus, 20u, &g_m.memory);
            halted_without = (g_m.chipset.bpl1mod != (int16_t)MARK1
                              && g_m.chipset.cop_state == (uint8_t)AM_CHIPSET_COP_HALTED);
        }
        CHECK(compose(&g_a) == AM_OK, "a machine composes");
        list_put(&g_a, LIST1, 0u, move_ir1(OFF_BLTCON0), 0xFFFFu);
        list_put(&g_a, LIST1, 1u, move_ir1(OFF_BPL1MOD), (uint16_t)MARK1);
        list_put(&g_a, LIST1, 2u, wait_ir1(0xFFu, 0xFEu), wait_ir2(0x7Fu, 0xFEu));
        continued_with = drive_to_hpos(&g_a, 0x0020u);
        if (continued_with) {
            chip_write(&g_a, AM_CHIPSET_CUSTOM_COPCON, COPCON_CDANG);
            arm(&g_a, LIST1);
            (void)am_bus_elapse(&g_a.bus, 20u, &g_a.memory);
            continued_with = (g_a.chipset.bpl1mod == (int16_t)MARK1);
        }
        CHECK(halted_without && continued_with,
              "*** the $40-$7E range is the gate's own: WITHOUT CDANG a MOVE there is "
              "refused and the Copper halts; WITH CDANG the list runs on - SRC-2 on "
              "node0052's ranges ($00-$3E never, $40-$7E under CDANG, $80+ always)");
        CHECK(g_a.chipset.copcon == COPCON_CDANG && g_m.chipset.copcon == 0u,
              "...and the CPU's own path to COPCON is never CDANG-gated: the two "
              "machines differ in exactly the bit the test set");
    }

    /* >= $80 is always allowed, and $100/$180 are the manual's own
     * evidence that node0052's printed "$FF" ceiling is wrong. */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    list_put(&g_m, LIST1, 0u, move_ir1(OFF_BPLCON0), 0x1234u);
    list_put(&g_m, LIST1, 1u, wait_ir1(0xFFu, 0xFEu), wait_ir2(0x7Fu, 0xFEu));
    if (drive_to_hpos(&g_m, 0x0020u)) {
        arm(&g_m, LIST1);
        (void)am_bus_elapse(&g_m.bus, 16u, &g_m.memory);
        CHECK(g_m.chipset.bplcon0 == 0x1234u,
              "*** a MOVE to $100 (BPLCON0) is ALWAYS allowed, CDANG or not - which is "
              "also the check on node0052's printed \"$80 through $FF\" ceiling: the "
              "manual's own sample list (node0054) MOVEs to BPLCON0 $100 and COLOR00 "
              "$180 with CDANG never set, so \"$80 and above\" is the working reading "
              "and the ceiling is recorded as contradicted");
    } else {
        CHECK(0, "the machine reached hpos $20");
    }
}

/* ================================================================== *
 * GROUP 3b - HALTED: off the bus, and its two exits (R0458)
 * ================================================================== */
static int halt_at_list1(am_machine_t *m)
{
    if (compose(m) != AM_OK) {
        return 0;
    }
    list_put(m, LIST1, 0u, move_ir1(OFF_BLTDDAT), 0xFFFFu);
    list_put(m, LIST1, 1u, move_ir1(OFF_BPL1MOD), (uint16_t)MARK1);
    list_put(m, LIST1, 2u, wait_ir1(0xFFu, 0xFEu), wait_ir2(0x7Fu, 0xFEu));
    if (!drive_to_hpos(m, 0x0020u)) {
        return 0;
    }
    arm(m, LIST1);
    return run_to_halt(m, 64u, NULL);
}

static void test_group3b_halted(void)
{
    unsigned i;
    int off_bus;

    printf("test_group3b_halted\n");

    /* Off the bus: no Copper claim on any colour clock, no fetch. */
    CHECK(halt_at_list1(&g_m), "the Copper halts on a refused MOVE");
    off_bus = 1;
    for (i = 0u; i < 400u && off_bus; i++) {
        if (am_bus_elapse(&g_m.bus, 1u, &g_m.memory) != AM_OK
                || am_chipset_copper_claims(&g_m.chipset)
                || g_m.chipset.cop_pc != LIST1 + 4u) {
            off_bus = 0;
        }
    }
    CHECK(off_bus && g_m.chipset.cop_state == (uint8_t)AM_CHIPSET_COP_HALTED,
          "*** a HALTED Copper is OFF THE BUS: no slot claimed and no word fetched "
          "over 400 colour clocks - every even slot is the CPU's again");

    /* A COPEN toggle does not restart it (left open by A1.3, with the
     * trigger; the model keeps it halted until an exit). */
    CHECK(halt_at_list1(&g_m), "the Copper halts on a refused MOVE");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON, (uint16_t)DMACON_COPEN);   /* clear */
    (void)am_bus_elapse(&g_m.bus, 8u, &g_m.memory);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON, (uint16_t)(DMACON_SET | DMACON_COPEN));
    (void)am_bus_elapse(&g_m.bus, 40u, &g_m.memory);
    CHECK(g_m.chipset.cop_state == (uint8_t)AM_CHIPSET_COP_HALTED
              && g_m.chipset.bpl1mod != (int16_t)MARK1,
          "*** a COPEN toggle KEEPS the Copper HALTED (ADR-0027 A1.3, left open with "
          "the hardware trigger)");

    /* Exit 1: the vertical-blank reload, even with COPEN off. */
    CHECK(halt_at_list1(&g_m), "the Copper halts on a refused MOVE");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON, (uint16_t)DMACON_COPEN);   /* clear */
    CHECK(drive_to(&g_m, 0u, 2u), "the beam reaches the next frame's (0, 2)");
    CHECK(g_m.chipset.cop_state == (uint8_t)AM_CHIPSET_COP_FETCH1
              && g_m.chipset.cop_pc == LIST1,
          "*** the VERTICAL-BLANK RELOAD clears HALTED, COPEN off or not: the state is "
          "FETCH1 and the PC is COP1LC again (D5, node002A: \"COP1LC is automatically "
          "used at the beginning of each vertical blank time\")");

    /* Exit 2: a CPU READ of COPJMP1 (F-4: the manual's own startup strobes
     * with a read), through the bus. */
    CHECK(halt_at_list1(&g_m), "the Copper halts on a refused MOVE");
    list_put(&g_m, LIST2, 0u, move_ir1(OFF_BPL1MOD), (uint16_t)MARK1);
    list_put(&g_m, LIST2, 1u, wait_ir1(0xFFu, 0xFEu), wait_ir2(0x7Fu, 0xFEu));
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COP1LCH, (uint16_t)((LIST2 >> 16) & 0x0007u));
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COP1LCL, (uint16_t)(LIST2 & 0xFFFEu));
    (void)bus_read16(&g_m, 0x00DFF000u + OFF_COPJMP1);
    CHECK(run_to_mark(&g_m, 64u, NULL, NULL),
          "*** a CPU READ of COPJMP1 RESUMES a halted Copper at COP1LC (node0050/"
          "node0051; F-4's read strobe): the new list's MOVE lands");

    /* SKIP over a refused MOVE: [R0585, ADR-0027 A2, CC-50: was: the model never
     * fetches the skipped pair, so it does NOT halt (recorded divergence, ADR-0027
     * A1.3). A taken SKIP now leaves the PC on a MOVE the Copper may not write; the
     * MOVE is fetched (its two slots spent) and refused, and the Copper HALTS, as
     * WinUAE and vAmiga do. This release's own tests (T-S1..T-S12) cover the rule;
     * this line keeps the case where it lives.] */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    list_put(&g_m, LIST1, 0u, wait_ir1(0x00u, 0x00u), skip_ir2(0x7Fu, 0xFEu));   /* always skips */
    list_put(&g_m, LIST1, 1u, move_ir1(OFF_BLTDDAT), 0xFFFFu);
    list_put(&g_m, LIST1, 2u, move_ir1(OFF_BPL1MOD), (uint16_t)MARK1);
    list_put(&g_m, LIST1, 3u, wait_ir1(0xFFu, 0xFEu), wait_ir2(0x7Fu, 0xFEu));
    if (drive_to_hpos(&g_m, 0x0020u)) {
        arm(&g_m, LIST1);
        /* R0585 (ADR-0027 A2, CC-50; was: run_to_mark(...) && cop_state != HALTED,
         * "a satisfied SKIP over a refused MOVE does NOT halt") */
        CHECK(run_to_halt(&g_m, 64u, NULL)
                  && g_m.chipset.cop_state == (uint8_t)AM_CHIPSET_COP_HALTED
                  && g_m.chipset.bpl1mod != (int16_t)MARK1,
              "*** a satisfied SKIP over a refused MOVE HALTS the Copper [R0585, ADR-0027 "
              "A2, CC-50; was: does NOT halt, the recorded divergence of ADR-0027 A1.3]: "
              "the MOVE is fetched and refused, as WinUAE and vAmiga do");
    } else {
        CHECK(0, "the machine reached hpos $20");
    }
}

/* ================================================================== *
 * GROUP 4 - WAIT: THE MANUAL'S OWN VECTORS
 *
 * Each of the five below is a printed listing with a printed result,
 * and each one SEPARATES the corrected mask from revision 1's. The
 * withdrawn formula's answer is named in every assertion, because the
 * whole reason group 4 was rewritten is that the first version of it
 * could not tell the two apart.
 * ================================================================== */

/*
 * Arms a two-instruction list - the WAIT under test, then a MOVE that
 * marks BPL1MOD - at the start of line `v`, and reports whether the
 * mark lands before that line ends.
 *
 * The vectors below are all vertical-only or vertical-dominant, so
 * "satisfied on this line" is exactly the question the manual's own
 * line numbers answer.
 */
static int wait_fires_on_line(am_machine_t *m, uint16_t ir1, uint16_t ir2, uint16_t v)
{
    chip_write(m, AM_CHIPSET_CUSTOM_BPL1MOD, 0x0000u);
    list_put(m, LIST1, 0u, ir1, ir2);
    list_put(m, LIST1, 1u, move_ir1(OFF_BPL1MOD), (uint16_t)MARK1);
    list_put(m, LIST1, 2u, wait_ir1(0xFFu, 0xFEu), wait_ir2(0x7Fu, 0xFEu));
    if (!drive_to(m, v, 0u)) {
        return -1;
    }
    arm(m, LIST1);
    if (am_bus_elapse(&m->bus, LINE_CCK - 2u, &m->memory) != AM_OK) {
        return -1;
    }
    return (m->chipset.bpl1mod == (int16_t)MARK1) ? 1 : 0;
}

static void test_group4_wait_vectors(void)
{
    uint16_t v;
    uint16_t first;
    uint16_t count;
    int r;

    printf("test_group4_wait_vectors\n");

    /* ---- node0054 / F-CP3: DC.W $9601,$FF00 - "Wait for line 150" ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    first = 0xFFFFu;
    count = 0u;
    for (v = 0u; v < (uint16_t)FRAME_LINES; v++) {
        r = wait_fires_on_line(&g_m, 0x9601u, 0xFF00u, v);
        if (r < 0) {
            break;
        }
        if (r == 1) {
            count++;
            if (first == 0xFFFFu) {
                first = v;
            }
        }
    }
    CHECK(first == 150u,
          "*** node0054's own `DC.W $9601,$FF00` is satisfied FIRST AT LINE 150, which "
          "is the line the manual prints beside it. Revision 1's mask - the one that "
          "zeroed VP7 - fired it at LINE 22, and this is the assertion that says so: "
          "\"the V7 comparison cannot be masked\" (node002A), \"you can not mask the "
          "most significant bit\" (node005A), and node005F's table has no VE7 to clear");
    CHECK(count == 106u,
          "*** and it is satisfied on exactly 106 lines - 150 through 255 - not on "
          "lines 256-311: V8 IS NOT COMPARABLE, sourced, not a model limitation "
          "(\"line 256 will appear as a zero in the comparison\", node004B; \"only "
          "eight bits of resolution\", node004D). A wait for line 150 is blind to the "
          "PAL frame's last 56 lines");

    /* ---- node004D's canonical WAIT (h=0, v=255) ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    first = 0xFFFFu;
    count = 0u;
    for (v = 0u; v < (uint16_t)FRAME_LINES; v++) {
        r = wait_fires_on_line(&g_m, wait_ir1(255u, 0u), wait_ir2(0x7Fu, 0xFEu), v);
        if (r < 0) {
            break;
        }
        if (r == 1) {
            count++;
            if (first == 0xFFFFu) {
                first = v;
            }
        }
    }
    CHECK(first == 255u && count == 1u,
          "*** node004D's WAIT (0,255) with every enable set fires on EXACTLY ONE LINE "
          "of the frame, and that line is 255. Revision 1's mask fired it on two - "
          "lines 127 AND 255 - because with VP7 masked away $7F is the only value it "
          "could see");

    /* ---- node005B's numeric sentence, the case that falsifies rev 1 ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    count = 0u;
    for (v = 128u; v <= 255u; v++) {
        r = wait_fires_on_line(&g_m, wait_ir1(0x0Fu, 0u), wait_ir2(0x0Fu, 0u), v);
        if (r < 0) {
            break;
        }
        if (r == 1) {
            count++;
        }
    }
    CHECK(count == 128u,
          "*** node005B states it as arithmetic and the model reproduces it exactly: "
          "\"When the Copper is waiting for $0F and the vertical position is past 128 "
          "(hex $80), this test will always be true. In this case, the minimum value "
          "in the comparison will be $80, which is always greater than $0F.\" All 128 "
          "lines, because VP7 is in the comparison whether the program enabled it or "
          "not. Revision 1's mask satisfied 8 of the 128 - the ones whose low nibble "
          "happened to be $F - and node005B's second loop collapsed into its first");

    /* ---- node005B loop 2: DC.W $8F01,$8F00, 'VP=1xxx1111' ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    first = 0xFFFFu;
    for (v = 0u; v < 256u; v++) {
        r = wait_fires_on_line(&g_m, 0x8F01u, 0x8F00u, v);
        if (r < 0) {
            break;
        }
        if (r == 1 && first == 0xFFFFu) {
            first = v;
        }
    }
    CHECK(first == 143u,
          "*** node005B's second loop waits on `DC.W $8F01,$8F00` - VP masked to "
          "1xxx1111 - and is first satisfied at LINE 143. Revision 1's mask fired it "
          "at line 15");

    /* ---- node005B loop 2: DC.W $80E3,$80FE, 'Wait for Horizontal $E2' ---- */
    {
        uint16_t hit_v = 0u;
        uint16_t hit_h = 0u;
        int fired;

        CHECK(compose(&g_m) == AM_OK, "a machine composes");
        list_put(&g_m, LIST1, 0u, 0x80E3u, 0x80FEu);
        list_put(&g_m, LIST1, 1u, move_ir1(OFF_BPL1MOD), (uint16_t)MARK1);
        list_put(&g_m, LIST1, 2u, wait_ir1(0xFFu, 0xFEu), wait_ir2(0x7Fu, 0xFEu));
        fired = drive_to(&g_m, 100u, 0u);
        if (fired) {
            arm(&g_m, LIST1);
            fired = run_to_wake(&g_m, 3u * (uint32_t)AM_TIMING_CCK_PER_FRAME_PAL,
                                &hit_v, &hit_h);
        }
        CHECK(fired && hit_v == 128u && hit_h == 0x00E2u,
              "*** node005B's `DC.W $80E3,$80FE` - vertical masked to bit 7 alone, "
              "horizontal $E2 - waits from line 100 until LINE 128, hpos $E2: the "
              "first colour clock at which BOTH halves of the composite are satisfied, "
              "and the first line whose VP7 is set. Revision 1's mask satisfied it on "
              "line 0");
        CHECK(fired && (hit_h & 1u) == 0u,
              "...and the wake-up claims THAT colour clock, not the one after: the "
              "composite can only change at an even hpos (it is built from "
              "`hpos & $FE`, and vpos changes at hpos 0), so the satisfying edge always "
              "lands on a slot of the Copper's own class - which is what makes "
              "ADR-0027 D4's \"the first eligible slot AT OR AFTER satisfaction\" "
              "usually AT");
    }

    /* ---- H0 is never compared: structural, on both sides ---- */
    CHECK(wait_ir1(100u, 0x12u) == wait_ir1(100u, 0x13u),
          "*** H0 IS NOT IN THE ENCODING: IR1 bit 0 is the WAIT/SKIP flag, so a "
          "\"wait for HP $13\" cannot even be written - it assembles to the same word "
          "as HP $12 (node004C: \"The least significant bit is not used in the "
          "comparison\")");
    {
        uint16_t hit_v = 0u;
        uint16_t hit_h = 0u;
        int fired;

        CHECK(compose(&g_m) == AM_OK, "a machine composes");
        list_put(&g_m, LIST1, 0u, wait_ir1(60u, 0x40u), wait_ir2(0x7Fu, 0xFEu));
        list_put(&g_m, LIST1, 1u, move_ir1(OFF_BPL1MOD), (uint16_t)MARK1);
        list_put(&g_m, LIST1, 2u, wait_ir1(0xFFu, 0xFEu), wait_ir2(0x7Fu, 0xFEu));
        fired = drive_to(&g_m, 60u, 0u);
        if (fired) {
            arm(&g_m, LIST1);
            fired = run_to_mark(&g_m, LINE_CCK, &hit_v, &hit_h);
        }
        CHECK(fired && hit_v == 60u && hit_h >= 0x40u && (hit_h & 1u) == 0u,
              "...and the beam side drops it too - the composite is built from "
              "`hpos & $FE` - so a mid-line wait is satisfied at an EVEN colour clock "
              "and its wake-up lands on one");
    }

    /* ---- off the bus while waiting (F-CP3), and the 6-CCK figure ---- */
    {
        uint8_t claims[64];
        unsigned i;
        int quiet = 1;

        CHECK(compose(&g_m) == AM_OK, "a machine composes");
        list_put(&g_m, LIST1, 0u, wait_ir1(200u, 0u), wait_ir2(0x7Fu, 0xFEu));
        list_put(&g_m, LIST1, 1u, move_ir1(OFF_BPL1MOD), (uint16_t)MARK1);
        if (drive_to(&g_m, 100u, 0x001Fu)) {
            arm(&g_m, LIST1);
            if (scan_claims(&g_m, claims, 64u)) {
                for (i = 4u; i < 64u; i++) {
                    if (claims[i] != 0u) {
                        quiet = 0;
                    }
                }
                CHECK(claims[1] == 1u && claims[3] == 1u && quiet,
                      "*** WHILE WAITING THE COPPER IS OFF THE BUS: two claimed slots "
                      "fetch the WAIT, and then not one colour clock is claimed for as "
                      "long as the condition is false - \"While waiting, the Copper is "
                      "off the bus and not using memory cycles\" (F-CP3, node004B)");
            }
        } else {
            CHECK(0, "the machine reached line 100, hpos $1F");
        }
    }
    {
        uint8_t claims[16];

        CHECK(compose(&g_m) == AM_OK, "a machine composes");
        /* A wait whose condition is ALREADY satisfied when IR2 is
         * fetched - the precondition F-CP1's printed six colour clocks
         * holds under. */
        list_put(&g_m, LIST1, 0u, wait_ir1(0u, 0u), wait_ir2(0x7Fu, 0xFEu));
        list_put(&g_m, LIST1, 1u, move_ir1(OFF_BPL1MOD), (uint16_t)MARK1);
        list_put(&g_m, LIST1, 2u, wait_ir1(0xFFu, 0xFEu), wait_ir2(0x7Fu, 0xFEu));
        if (drive_to(&g_m, 100u, 0x001Fu)) {
            arm(&g_m, LIST1);
            if (scan_claims(&g_m, claims, 12u)) {
                CHECK(claims[1] == 1u && claims[3] == 1u && claims[5] == 1u
                          && claims[7] == 1u,
                      "*** WAIT = THREE MEMORY CYCLES AND SIX COLOUR CLOCKS, under its "
                      "precondition: two fetch slots and a WAKE-UP slot two clocks "
                      "later, with the next instruction's first fetch at the sixth - "
                      "F-CP1's \"three memory cycles and six memory cycle times; it "
                      "takes one extra memory cycle to wake up\", the extra cycle "
                      "confirmed a real bus cycle by node002A");
            }
        } else {
            CHECK(0, "the machine reached line 100, hpos $1F");
        }
    }
}

/* ================================================================== *
 * GROUP 5 - SKIP: both directions, and exactly one instruction
 * ================================================================== */

/* [SKIP][MOVE BPL1MOD,MARK1][MOVE BPL2MOD,MARK2][stop]. If the skip
 * fires, only the second MOVE runs. */
static int skip_fires_on_line(am_machine_t *m, uint16_t ir1, uint16_t ir2, uint16_t v)
{
    chip_write(m, AM_CHIPSET_CUSTOM_BPL1MOD, 0x0000u);
    chip_write(m, AM_CHIPSET_CUSTOM_BPL2MOD, 0x0000u);
    list_put(m, LIST1, 0u, ir1, ir2);
    list_put(m, LIST1, 1u, move_ir1(OFF_BPL1MOD), (uint16_t)MARK1);
    list_put(m, LIST1, 2u, move_ir1(OFF_BPL2MOD), (uint16_t)MARK2);
    list_put(m, LIST1, 3u, wait_ir1(0xFFu, 0xFEu), wait_ir2(0x7Fu, 0xFEu));
    if (!drive_to(m, v, 0u)) {
        return -1;
    }
    arm(m, LIST1);
    if (am_bus_elapse(&m->bus, 40u, &m->memory) != AM_OK) {
        return -1;
    }
    if (m->chipset.bpl2mod != (int16_t)MARK2) {
        return -1;   /* the list did not get far enough to answer */
    }
    return (m->chipset.bpl1mod == (int16_t)MARK1) ? 0 : 1;
}

static void test_group5_skip(void)
{
    uint16_t v;
    uint16_t first;
    uint16_t count;
    int r;

    printf("test_group5_skip\n");

    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    CHECK(skip_fires_on_line(&g_m, wait_ir1(50u, 0u), skip_ir2(0x7Fu, 0xFEu), 100u) == 1,
          "*** a SKIP whose condition is satisfied skips the next instruction - "
          "\"causes the Copper to skip the next instruction if the video beam counters "
          "are equal to or greater than the value given\" (F-CP4, node0059) - and the "
          "instruction AFTER it still runs, so exactly one was skipped, four bytes");
    CHECK(skip_fires_on_line(&g_m, wait_ir1(200u, 0u), skip_ir2(0x7Fu, 0xFEu), 100u) == 0,
          "...and an unsatisfied SKIP skips nothing: both MOVEs run");

    /* node005B loop 1: DC.W $7F01,$7F01 - 'Skip if VP>=127'. */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    first = 0xFFFFu;
    count = 0u;
    for (v = 0u; v < (uint16_t)FRAME_LINES; v++) {
        r = skip_fires_on_line(&g_m, 0x7F01u, 0x7F01u, v);
        if (r < 0) {
            break;
        }
        if (r == 1) {
            count++;
            if (first == 0xFFFFu) {
                first = v;
            }
        }
    }
    CHECK(first == 127u && count == 129u,
          "*** node005B's first loop guards itself with `DC.W $7F01,$7F01` and the "
          "model skips on 129 of the frame's 312 lines - 127 through 255, and none "
          "above, the V8 blind spot again. Revision 1's mask skipped on TWO lines, "
          "{127, 255}, which is what made node005B's program collapse");

    /* node005B loop 2: DC.W $FF01,$FE01 - written FROM THE ENCODING. */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    first = 0xFFFFu;
    count = 0u;
    for (v = 0u; v < (uint16_t)FRAME_LINES; v++) {
        r = skip_fires_on_line(&g_m, 0xFF01u, 0xFE01u, v);
        if (r < 0) {
            break;
        }
        if (r == 1) {
            count++;
            if (first == 0xFFFFu) {
                first = v;
            }
        }
    }
    CHECK(first == 254u && count == 2u,
          "*** node005B's second loop prints `DC.W $FF01,$FE01 ; Skip if VP>=255`, and "
          "the ENCODING says otherwise: IR2 $FE01 has VE0 = 0, so VP0 is not enabled "
          "and the skip fires from VP >= 254 - lines 254 and 255. The vector is "
          "written from the encoding and the manual's comment is recorded as loose "
          "(the Gate 2 re-attempt's NF-8); the model is not bent to a comment");

    /* The skip distance is exactly one instruction, whatever it is. */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    list_put(&g_m, LIST1, 0u, wait_ir1(50u, 0u), skip_ir2(0x7Fu, 0xFEu));
    list_put(&g_m, LIST1, 1u, wait_ir1(0xFFu, 0xFEu), wait_ir2(0x7Fu, 0xFEu)); /* skipped */
    list_put(&g_m, LIST1, 2u, move_ir1(OFF_BPL1MOD), (uint16_t)MARK1);
    list_put(&g_m, LIST1, 3u, wait_ir1(0xFFu, 0xFEu), wait_ir2(0x7Fu, 0xFEu));
    if (drive_to(&g_m, 100u, 0u)) {
        arm(&g_m, LIST1);
        (void)am_bus_elapse(&g_m.bus, 40u, &g_m.memory);
        CHECK(g_m.chipset.bpl1mod == (int16_t)MARK1,
              "*** the skip is FOUR BYTES, not \"the next MOVE\": a satisfied SKIP over "
              "the documented stop idiom steps clean past it, because every Copper "
              "instruction is two words (F-CP1) and the skip distance is the "
              "instruction's, not the opcode's");
    } else {
        CHECK(0, "the machine reached line 100");
    }
}

/* ================================================================== *
 * GROUP 6 - the programmed jump: MOVE COP2LC, then MOVE COPJMP2
 * ================================================================== */
static void test_group6_programmed_jump(void)
{
    printf("test_group6_programmed_jump\n");

    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    /* List 1 points COP2LC at list 2 and strobes it - F-CP6's own
     * idiom: "The Copper can write its own location registers and
     * strobe addresses to perform programmed jumps." */
    list_put(&g_m, LIST1, 0u, move_ir1(OFF_COP2LCH), (uint16_t)((LIST2 >> 16) & 7u));
    list_put(&g_m, LIST1, 1u, move_ir1(OFF_COP2LCL), (uint16_t)(LIST2 & 0xFFFEu));
    list_put(&g_m, LIST1, 2u, move_ir1(OFF_COPJMP2), 0x0000u);
    list_put(&g_m, LIST1, 3u, move_ir1(OFF_BPL2MOD), (uint16_t)MARK2);  /* must NOT run */
    list_put(&g_m, LIST1, 4u, wait_ir1(0xFFu, 0xFEu), wait_ir2(0x7Fu, 0xFEu));
    list_put(&g_m, LIST2, 0u, move_ir1(OFF_BPL1MOD), (uint16_t)MARK1);
    list_put(&g_m, LIST2, 1u, wait_ir1(0xFFu, 0xFEu), wait_ir2(0x7Fu, 0xFEu));

    if (drive_to_hpos(&g_m, 0x0020u)) {
        arm(&g_m, LIST1);
        (void)am_bus_elapse(&g_m.bus, 40u, &g_m.memory);
        CHECK(g_m.chipset.cop2lc == LIST2 && g_m.chipset.bpl1mod == (int16_t)MARK1,
              "*** THE PROGRAMMED JUMP, exactly as F-CP6 describes it: the list writes "
              "its own COP2LC and then MOVEs to the strobe address $08A - both are "
              ">= $80, so CDANG never enters - and execution continues in the second "
              "list");
        CHECK(g_m.chipset.bpl2mod == 0,
              "*** and the instruction AFTER the strobe never ran: the strobe's reload "
              "is committed after the PC has already advanced past the MOVE, so the "
              "next fetch comes from the NEW list (advance-then-commit)");
    } else {
        CHECK(0, "the machine reached hpos $20");
    }

    /* The CPU's strobe reaches the same mechanism, mid-list. */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    list_put(&g_m, LIST1, 0u, wait_ir1(200u, 0u), wait_ir2(0x7Fu, 0xFEu));
    list_put(&g_m, LIST1, 1u, move_ir1(OFF_BPL2MOD), (uint16_t)MARK2);
    list_put(&g_m, LIST3, 0u, move_ir1(OFF_BPL1MOD), (uint16_t)MARK1);
    list_put(&g_m, LIST3, 1u, wait_ir1(0xFFu, 0xFEu), wait_ir2(0x7Fu, 0xFEu));
    if (drive_to(&g_m, 100u, 0x0020u)) {
        arm(&g_m, LIST1);
        (void)am_bus_elapse(&g_m.bus, 16u, &g_m.memory);
        chip_write(&g_m, AM_CHIPSET_CUSTOM_COP2LCH, (uint16_t)((LIST3 >> 16) & 7u));
        chip_write(&g_m, AM_CHIPSET_CUSTOM_COP2LCL, (uint16_t)(LIST3 & 0xFFFEu));
        (void)am_chipset_custom_strobe(&g_m.chipset, AM_CHIPSET_CUSTOM_COPJMP2);
        (void)am_bus_elapse(&g_m.bus, 16u, &g_m.memory);
        CHECK(g_m.chipset.bpl1mod == (int16_t)MARK1 && g_m.chipset.bpl2mod == 0,
              "*** a strobe RESTARTS A WAITING COPPER: the list was parked on a WAIT "
              "for line 200, the strobe reloaded the PC and set FETCH1, and the new "
              "list ran - which is the mechanism the stop idiom is released by");
    } else {
        CHECK(0, "the machine reached line 100");
    }
}

/* ================================================================== *
 * GROUP 7 - the stop idiom, the $FFE2 ceiling, and the VB reload
 * ================================================================== */
static void test_group7_stop_and_vb(void)
{
    printf("test_group7_stop_and_vb\n");

    /* WAIT VP=$FF, HP=$FE never satisfies - node0057's own idiom. */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    list_put(&g_m, LIST1, 0u, move_ir1(OFF_BPL1MOD), (uint16_t)MARK1);
    list_put(&g_m, LIST1, 1u, 0xFFFFu, 0xFFFEu);        /* the stop idiom */
    list_put(&g_m, LIST1, 2u, move_ir1(OFF_BPL2MOD), (uint16_t)MARK2);
    if (drive_to(&g_m, 0u, 0x0020u)) {
        arm(&g_m, LIST1);
        (void)am_bus_elapse(&g_m.bus, (uint32_t)AM_TIMING_CCK_PER_FRAME_PAL - 300u,
                            &g_m.memory);
        CHECK(g_m.chipset.bpl1mod == (int16_t)MARK1 && g_m.chipset.bpl2mod == 0,
              "*** the documented stop idiom stops: `WAIT $FFFF,$FFFE` is never "
              "satisfied anywhere in a PAL frame, so the instruction after it never "
              "runs. \"No stop instruction is provided for the Copper\" (node0057) - "
              "this is what programs use instead");
        CHECK(g_m.chipset.cop_state == 2u && !am_chipset_copper_claims(&g_m.chipset),
              "...and it is parked in WAITING, off the bus, for the rest of the frame");
    } else {
        CHECK(0, "the machine reached line 0, hpos $20");
    }

    /* THE CEILING, node004B's own figure: the largest composite the
     * comparison will ever see is $FFE2. */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    list_put(&g_m, LIST1, 0u, 0xFFE3u, 0xFFFEu);        /* target composite $FFE2 */
    list_put(&g_m, LIST1, 1u, move_ir1(OFF_BPL1MOD), (uint16_t)MARK1);
    list_put(&g_m, LIST1, 2u, wait_ir1(0xFFu, 0xFEu), wait_ir2(0x7Fu, 0xFEu));
    if (drive_to(&g_m, 250u, 0u)) {
        uint16_t hit_v = 0u;
        uint16_t hit_h = 0u;

        arm(&g_m, LIST1);
        CHECK(run_to_wake(&g_m, 20u * LINE_CCK, &hit_v, &hit_h)
                  && hit_v == 255u && hit_h == 0x00E2u,
              "*** and the reason it stops is arithmetic, not a special case: a wait "
              "for the composite $FFE2 IS satisfied - at line 255, hpos $E2 - because "
              "\"the largest number that will ever appear in the comparison is $FFE2\" "
              "(node004B). $FFFE is one step past the top of the machine");
    } else {
        CHECK(0, "the machine reached line 250");
    }

    /* THE VERTICAL-BLANK RELOAD - unconditional, at the frame wrap. */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    list_put(&g_m, LIST1, 0u, move_ir1(OFF_BPL1MOD), (uint16_t)MARK1);
    list_put(&g_m, LIST1, 1u, 0xFFFFu, 0xFFFEu);
    if (drive_to(&g_m, 10u, 0x0020u)) {
        arm(&g_m, LIST1);
        (void)am_bus_elapse(&g_m.bus, 20u, &g_m.memory);
        CHECK(g_m.chipset.bpl1mod == (int16_t)MARK1, "the list ran once");
        chip_write(&g_m, AM_CHIPSET_CUSTOM_BPL1MOD, 0x0000u);
        CHECK(drive_to(&g_m, 0u, 0x0020u) && g_m.chipset.bpl1mod == (int16_t)MARK1,
              "*** THE VERTICAL BLANK RESTARTS IT: \"COP1LC is automatically used at "
              "the beginning of each vertical blank time\" (node002A), and \"at line 0 "
              "(start of vertical blank)\" (node0169) is the frame wrap this tick "
              "already observes - so a Copper parked on the stop idiom runs its list "
              "again every frame, which is how a display list works at all");
    } else {
        CHECK(0, "the machine reached line 10");
    }

    /* The reload is UNCONDITIONAL - it does not consult DMACON. */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COP1LCH, 0x0000u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COP1LCL, (uint16_t)(LIST2 & 0xFFFEu));
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COP2LCH, 0x0000u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COP2LCL, (uint16_t)(LIST3 & 0xFFFEu));
    (void)am_chipset_custom_strobe(&g_m.chipset, AM_CHIPSET_CUSTOM_COPJMP2);
    CHECK(g_m.chipset.cop_pc == LIST3 && g_m.chipset.dmacon == 0x0000u,
          "a strobe points the PC at the second list, with DMACON still $0000");
    /* Away from the origin first: a machine composes standing ON (0,0)
     * and has not ticked there, so driving to it would cross no wrap at
     * all - the frame's first true wrap is R0409's own disclosed gap. */
    if (drive_to(&g_m, 10u, 0u) && drive_to(&g_m, 0u, 0u)) {
        CHECK(g_m.chipset.cop_pc == LIST2 && g_m.chipset.cop_state == 0u,
              "*** and it is UNCONDITIONAL: with DMACON at $0000 - no DMAEN, no "
              "COPEN - the wrap still reloads the PC from COP1LC and sets FETCH1. "
              "Table 7-6 enumerates what DMAEN enables and the beam counter is not "
              "among them, so the wrap happens whatever the DMA register holds");
    } else {
        CHECK(0, "the machine reached a frame wrap");
    }
}

/* ================================================================== *
 * GROUP 8 - THE CROWN: the full documented chain, list to autovector
 * ================================================================== */

#define PROGRAM_BASE  0x00000100u
#define HANDLER_BASE  0x00000600u
#define HANDLER_FOR(level)  (HANDLER_BASE + ((uint32_t)(level) * 16u))
#define INITIAL_SSP   0x00000500u

static void seed_word(am_machine_t *m, uint32_t address, uint16_t value)
{
    (void)am_memory_storage_write16(&m->memory, address, value);
}

static void seed_machine(am_machine_t *m)
{
    uint8_t level;
    uint32_t offset;

    memset(m, 0, sizeof(*m));
    (void)am_machine_init(m);
    for (level = 1u; level <= 7u; level++) {
        (void)am_memory_storage_write32(&m->memory, (uint32_t)(24u + level) * 4u,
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

static void test_group8_the_coper_chain(void)
{
    uint8_t level = 0xFFu;

    printf("test_group8_the_coper_chain\n");

    seed_machine(&g_m);
    seed_word(&g_m, PROGRAM_BASE, AM_CPU_OPCODE_MOVE_SR_IMM_MATCH);
    seed_word(&g_m, PROGRAM_BASE + 2u, 0x2000u);       /* mask := 0 */
    seed_word(&g_m, PROGRAM_BASE + 4u, AM_CPU_OPCODE_NOP);
    seed_word(&g_m, PROGRAM_BASE + 6u, AM_CPU_OPCODE_NOP);
    seed_word(&g_m, PROGRAM_BASE + 8u, AM_CPU_OPCODE_NOP);
    CHECK(machine_reset_dismissing_overlay(&g_m) == AM_OK, "a machine resets");
    CHECK(am_machine_step(&g_m) == AM_OK
              && ((g_m.cpu.sr & AM_CPU_SR_IPL_MASK) >> AM_CPU_SR_IPL_SHIFT) == 0u,
          "its preamble lowered the interrupt mask to 0, so level 3 is above it");
    CHECK(g_m.chipset.cop_pc == 0u && g_m.chipset.copcon == 0u
              && g_m.chipset.cop1lc == 0u && g_m.chipset.cop_state == 0u,
          "*** am_chipset_reset zeroed EVERY one of the Copper's eight fields - it may "
          "not memset, because `initialized` has to survive a RESET instruction, and "
          "one omission is a non-deterministic machine");

    CHECK((24u + 3u) * 4u == 0x0000006Cu,
          "the level-3 autovector is vector 27 at $06C (Table 6-2) - the address this "
          "test's own seeding used");
    CHECK(bus_write16(&g_m, REG_INTENA, (uint16_t)(INT_SETCLR | INT_INTEN | INT_COPER))
              == AM_OK,
          "INTENA := INTEN + COPER enables the source. node005E's Table 2-1 prints bit "
          "4 as \"COPEN\", which is DMACON bit 7's name: node0036's register summary "
          "wins and the label is the recorded misprint (F-CP9)");
    CHECK(am_chipset_ipl(&g_m.chipset, &level) == AM_OK && level == 0u,
          "...and nothing is presented yet - enabling a source requests nothing");

    /* The list: wait for a beam position, then SET|COPER into INTREQ -
     * node005B's own `DC.W INTREQ,$8010`. */
    list_put(&g_m, LIST1, 0u, wait_ir1(100u, 0u), wait_ir2(0x7Fu, 0xFEu));
    list_put(&g_m, LIST1, 1u, move_ir1(OFF_INTREQ), (uint16_t)(INT_SETCLR | INT_COPER));
    list_put(&g_m, LIST1, 2u, wait_ir1(0xFFu, 0xFEu), wait_ir2(0x7Fu, 0xFEu));
    if (drive_to(&g_m, 50u, 0x0020u)) {
        arm(&g_m, LIST1);
        CHECK((g_m.chipset.intreq & INT_COPER) == 0u,
              "before line 100 the request is not there");
        CHECK(drive_to(&g_m, 100u, 0x0040u)
                  && (g_m.chipset.intreq & INT_COPER) != 0u,
              "*** the WAIT was satisfied at line 100 and the next MOVE latched INTREQ "
              "bit 4 through the ratified SET/CLR path - the same protocol a CPU write "
              "uses, reached from a guest program in chip RAM");
        CHECK(am_chipset_ipl(&g_m.chipset, &level) == AM_OK && level == 3u,
              "*** and Paula derives LEVEL 3 from it - F-II5's map, COPER's own row - "
              "through am_chipset_custom_write's EXISTING derivation tail, so this "
              "release adds a new CALLER and not a third derivation point");
        CHECK(am_machine_step(&g_m) == AM_OK && g_m.cpu.pc == HANDLER_FOR(3),
              "*** THE WHOLE DOCUMENTED CHAIN, end to end: a Copper list in chip RAM "
              "waits for a beam position, MOVEs SET|COPER into INTREQ, Paula gates it "
              "through INTENA and INTEN, derives level 3, the boundary poll reads it "
              "and the 68000 enters the autovector at $06C. The first fully "
              "guest-driven interrupt in this machine");
        CHECK(((g_m.cpu.sr & AM_CPU_SR_IPL_MASK) >> AM_CPU_SR_IPL_SHIFT) == 3u
                  && g_m.cpu.ssp == INITIAL_SSP - 6u,
              "the mask was raised to the acknowledged level and the ordinary 6-byte "
              "Group 1 frame was pushed");
        CHECK((g_m.chipset.intreq & INT_COPER) != 0u,
              "the entry cleared nothing in Paula - INTREQ is a latch (F-II1), so a "
              "COPER handler must write INTREQ itself exactly as a VERTB one must");
    } else {
        CHECK(0, "the machine reached line 50");
    }
}

/* ================================================================== *
 * GROUP 9 - determinism, and the priority the release is really about
 * ================================================================== */
static void test_group9_priority_and_determinism(void)
{
    static am_bus_trace_record_t rec[64];
    am_bus_trace_t tr;
    unsigned i;

    printf("test_group9_priority_and_determinism\n");

    /* ---- determinism over a whole frame with a live list ---- */
    CHECK(compose(&g_a) == AM_OK && compose(&g_b) == AM_OK, "two machines compose");
    CHECK(machine_wiring_is_sound(&g_a) && machine_wiring_is_sound(&g_b),
          "both are wired the way am_machine_init wires a machine, and the wiring "
          "pointers are what machine_state_equal excludes");
    for (i = 0u; i < 8u; i++) {
        list_put(&g_a, LIST1, i, move_ir1(OFF_UNCLAIMED), (uint16_t)(0x0100u + i));
        list_put(&g_b, LIST1, i, move_ir1(OFF_UNCLAIMED), (uint16_t)(0x0100u + i));
    }
    list_put(&g_a, LIST1, 8u, wait_ir1(200u, 0u), wait_ir2(0x7Fu, 0xFEu));
    list_put(&g_b, LIST1, 8u, wait_ir1(200u, 0u), wait_ir2(0x7Fu, 0xFEu));
    list_put(&g_a, LIST1, 9u, move_ir1(OFF_BPL1MOD), (uint16_t)MARK1);
    list_put(&g_b, LIST1, 9u, move_ir1(OFF_BPL1MOD), (uint16_t)MARK1);
    list_put(&g_a, LIST1, 10u, 0xFFFFu, 0xFFFEu);
    list_put(&g_b, LIST1, 10u, 0xFFFFu, 0xFFFEu);
    arm(&g_a, LIST1);
    arm(&g_b, LIST1);
    CHECK(machine_state_equal(&g_a, &g_b),
          "identically armed, they are byte-identical before the frame");
    for (i = 0u; i < FRAME_LINES; i++) {
        (void)am_bus_elapse(&g_a.bus, LINE_CCK, &g_a.memory);
        (void)am_bus_elapse(&g_b.bus, LINE_CCK, &g_b.memory);
    }
    CHECK(machine_state_equal(&g_a, &g_b),
          "*** and byte-identical after a WHOLE PAL FRAME with a live Copper list - "
          "70,824 colour clocks, a WAIT, a wake-up and a vertical-blank reload - which "
          "is the property ADR-0027 D2 kept every one of the eight fields a scalar to "
          "preserve");
    CHECK(g_a.chipset.bpl1mod == (int16_t)MARK1,
          "...and the frame really did execute the list");

    /*
     * ---- TOTAL CPU STARVATION UNDER A MOVE RUN, and progress at the
     * WAIT. This is the assertion that replaces R0410's bounded-denial
     * comfort claim, which four correct decisions of this release
     * jointly RETIRED.
     *
     * The arithmetic is exact. Standing on the odd clock H+1 with the
     * Copper starting at H+2: four MOVEs and one WAIT are five
     * instructions, ten claimed even slots at H+2 .. H+20, so the
     * access is denied on every clock from H+1 to H+21 - ten thefts and
     * eleven mis-phases - and granted at H+22, the first even slot
     * after the Copper goes off the bus.
     */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    for (i = 0u; i < 4u; i++) {
        list_put(&g_m, LIST1, i, move_ir1(OFF_UNCLAIMED), (uint16_t)(0x0200u + i));
    }
    list_put(&g_m, LIST1, 4u, 0xFFFFu, 0xFFFEu);        /* the stop idiom */
    if (drive_to_hpos(&g_m, 0x0020u)) {
        uint64_t before;
        uint64_t spent;
        uint16_t probe = 0u;
        am_status_t st;

        arm(&g_m, LIST1);
        CHECK(am_bus_trace_attach(&g_m.bus, &tr, rec, 64u) == AM_OK, "a trace attaches");
        (void)am_bus_elapse(&g_m.bus, 1u, &g_m.memory);   /* stand on the odd clock */
        before = g_m.timing.cck;
        st = am_memory_read16(&g_m.memory, CHIP_PROBE, &probe);
        spent = g_m.timing.cck - before;
        CHECK(st == AM_OK && spent == 0u,
              "*** R0506: THE 68000 IS NOT STARVED BY A MOVE RUN - the Copper takes the "
              "even slots (F-CP8's theft, still modelled) and the 68000 is granted the "
              "odd slot it stands on, at once. Under the retired even-only rule this "
              "access waited 21 colour clocks; State of the Art's dancers were drawn at "
              "half speed by exactly that difference");
        CHECK(tr.count == 1u && rec[0].steal_wait == 0u && rec[0].waits == 0u,
              "*** and the trace records neither theft nor wait (R0506). Before it: ten thefts (the Copper's ten "
              "claimed even slots) and eleven mis-phases - `steal_wait` widened to "
              "cover either Agnus claimant, H-3's own observable untouched, the record "
              "still 24 bytes and per-thief attribution deferred");
        (void)am_bus_trace_detach(&g_m.bus);
    } else {
        CHECK(0, "the machine reached hpos $20");
    }

    /* ---- BPU=4 HIRES LOCKS THE COPPER OUT OF THE WHOLE DDF WINDOW ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    for (i = 0u; i < 40u; i++) {
        list_put(&g_m, LIST1, i, move_ir1(OFF_UNCLAIMED), (uint16_t)(0x0300u + i));
    }
    list_put(&g_m, LIST1, 40u, 0xFFFFu, 0xFFFEu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTRT, 0x0081u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTOP, 0x2CC1u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DDFSTRT, 0x0038u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DDFSTOP, 0x00D0u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BPLCON0, (uint16_t)(BPLCON0_HIRES | BPU(4)));
    for (i = 0u; i < 6u; i++) {
        chip_write(&g_m, (uint8_t)(AM_CHIPSET_CUSTOM_BPL1PTH + i * 2u), 0x0000u);
        chip_write(&g_m, (uint8_t)(AM_CHIPSET_CUSTOM_BPL1PTL + i * 2u),
                   (uint16_t)(0x8000u + i * 0x400u));
    }
    if (drive_to_hpos(&g_m, 0x0038u)) {
        uint8_t claims[HMAX];
        uint16_t h;
        int locked_out = 1;

        arm(&g_m, LIST1);
        chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON,
                   (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_BPLEN | DMACON_COPEN));
        if (scan_claims(&g_m, claims, 0xA0u)) {
            for (h = 0u; h < 0xA0u; h++) {
                if (claims[h] != 0u) {
                    locked_out = 0;
                }
            }
        }
        CHECK(locked_out,
              "*** BPU=4 HIRES LOCKS THE COPPER OUT OF THE ENTIRE FETCH WINDOW: every "
              "cell of the hires pattern carries a plane, the even ones included, so "
              "there is nothing left for the Copper anywhere between $38 and $D8. That "
              "is node012B's own joint lockout - \"This effectively locks out the 68000 "
              "(as well as the blitter or Copper) from any memory access during the "
              "display\" - and it is the single most convincing consequence of the even "
              "reading, which the withdrawn odd reading inverted");
    } else {
        CHECK(0, "the machine reached hpos $38");
    }

    /* ---- >4-plane LORES: the Copper keeps the even cells the display
     *      does not take (cells 0 and 4 of Figure 6-11's eight) ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    for (i = 0u; i < 40u; i++) {
        list_put(&g_m, LIST1, i, move_ir1(OFF_UNCLAIMED), (uint16_t)(0x0400u + i));
    }
    list_put(&g_m, LIST1, 40u, 0xFFFFu, 0xFFFEu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTRT, 0x0081u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTOP, 0x2CC1u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DDFSTRT, 0x0038u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DDFSTOP, 0x00D0u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BPLCON0, BPU(6));
    for (i = 0u; i < 6u; i++) {
        chip_write(&g_m, (uint8_t)(AM_CHIPSET_CUSTOM_BPL1PTH + i * 2u), 0x0000u);
        chip_write(&g_m, (uint8_t)(AM_CHIPSET_CUSTOM_BPL1PTL + i * 2u),
                   (uint16_t)(0x8000u + i * 0x400u));
    }
    if (drive_to_hpos(&g_m, 0x0038u)) {
        uint8_t claims[HMAX];
        uint16_t h;
        unsigned claimed = 0u;
        int only_free_cells = 1;

        arm(&g_m, LIST1);
        chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON,
                   (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_BPLEN | DMACON_COPEN));
        if (scan_claims(&g_m, claims, 0x60u)) {
            for (h = 0u; h < 0x60u; h++) {
                if (claims[h] == 0u) {
                    continue;
                }
                claimed++;
                if ((h & 7u) != 0u && (h & 7u) != 4u) {
                    only_free_cells = 0;
                }
            }
        }
        CHECK(claimed > 0u && only_free_cells,
              "*** and under SIX lores planes it is IMPEDED, not locked out: the "
              "display's even claims are Figure 6-11's cells 2 and 6, so the Copper "
              "runs on cells 0 and 4 and on nothing else - half its usual rate, which "
              "is exactly what \"bitplane DMA will begin to steal cycles from the "
              "68000\" (F-BP3) costs the Copper too");
    } else {
        CHECK(0, "the machine reached hpos $38");
    }

    /* ---- the ordering contract: a Copper write is seen by the fetch
     *      engine at N+1, never at N ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    list_put(&g_m, LIST1, 0u, move_ir1(OFF_BPLCON0), (uint16_t)(BPLCON0_HIRES | BPU(4)));
    list_put(&g_m, LIST1, 1u, 0xFFFFu, 0xFFFEu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTRT, 0x0081u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTOP, 0x2CC1u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DDFSTRT, 0x0038u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DDFSTOP, 0x00D0u);
    if (drive_to_hpos(&g_m, 0x0040u)) {
        int seen_at_n;
        int seen_after;

        arm(&g_m, LIST1);
        chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON,
                   (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_BPLEN | DMACON_COPEN));
        /* Two claimed slots fetch the MOVE; the write lands on the
         * second of them, which is the colour clock under test. */
        (void)am_bus_elapse(&g_m.bus, 4u, &g_m.memory);
        seen_at_n = (g_m.chipset.bplcon0 == (uint16_t)(BPLCON0_HIRES | BPU(4)))
                    && !am_chipset_bitplane_claims(&g_m.chipset);
        (void)am_bus_elapse(&g_m.bus, 1u, &g_m.memory);
        seen_after = am_chipset_bitplane_claims(&g_m.chipset);
        CHECK(seen_at_n && seen_after,
              "*** THE ORDERING CONTRACT, asserted rather than assumed: a Copper MOVE "
              "that turns bitplane DMA on at colour clock N leaves BPLCON0 changed at "
              "N, and the fetch engine - which had already run for N - first acts on "
              "it at N+1. The Copper stage is placed after bpl_tick so that its slot "
              "test reads a decision instead of predicting one");
    } else {
        CHECK(0, "the machine reached hpos $40");
    }

    /* ---- the claim predicate reads a recorded fact ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    list_put(&g_m, LIST1, 0u, move_ir1(OFF_UNCLAIMED), 0x0F00u);
    list_put(&g_m, LIST1, 1u, move_ir1(OFF_UNCLAIMED), 0x0E00u);
    list_put(&g_m, LIST1, 2u, 0xFFFFu, 0xFFFEu);
    if (drive_to_hpos(&g_m, 0x0020u)) {
        arm(&g_m, LIST1);
        (void)am_bus_elapse(&g_m.bus, 2u, &g_m.memory);
        CHECK(am_chipset_copper_claims(&g_m.chipset) == 1
                  && g_m.chipset.cop_claimed == 1u,
              "*** am_chipset_copper_claims READS cop_claimed and recomputes nothing - "
              "one spelling of the decision, made by the tick that arrived at this "
              "colour clock, exactly as bitplane_claims does");
        chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON, DMACON_COPEN);   /* CLR COPEN */
        CHECK(am_chipset_copper_claims(&g_m.chipset) == 1,
              "...and a register write at the SAME colour clock cannot desynchronize "
              "them: the arbiter still sees the decision the tick actually took");
        (void)am_bus_elapse(&g_m.bus, 2u, &g_m.memory);
        CHECK(!am_chipset_copper_claims(&g_m.chipset),
              "*** clearing COPEN stops it at the NEXT slot and takes nothing back - "
              "the enables are evaluated per slot, which is one of only two ways to "
              "stop a Copper (node0057)");
    } else {
        CHECK(0, "the machine reached hpos $20");
    }
}

int main(void)
{
    printf("=== R0411 The Copper - the first guest-programmable agent, and the "
           "arbiter's second competitor ===\n\n");

    test_group1_registers();
    printf("\n");
    test_group2_move();
    printf("\n");
    test_group3_cdang();
    test_group3b_halted();
    printf("\n");
    test_group4_wait_vectors();
    printf("\n");
    test_group5_skip();
    printf("\n");
    test_group6_programmed_jump();
    printf("\n");
    test_group7_stop_and_vb();
    printf("\n");
    test_group8_the_coper_chain();
    printf("\n");
    test_group9_priority_and_determinism();

    printf("\n");
    if (g_failures == 0) {
        printf("ALL TESTS PASSED\n");
        return 0;
    }
    printf("%d TEST(S) FAILED\n", g_failures);
    return 1;
}
