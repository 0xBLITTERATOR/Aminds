/*
 * test_disk_sense.c
 *
 * Host-Side Automated Validation for R0452 - the internal drive, present
 * and empty: the disk sense lines on CIA-A PA2-PA5, derived from CIA-B's
 * SEL0* before every guest read (ADR-0055, RATIFIED 2026-09-10). Same
 * tiny, dependency-free [PASS]/[FAIL] style as every other test file in
 * this project.
 *
 * WRITTEN BEFORE THE IMPLEMENTATION (Manifest Sec 5.1/5.5), against
 * ADR-0055 D2 (the table), D3 (where and when) and D5 (the eleven cases,
 * numbered here exactly as D5 numbers them). A case that D5 states in one
 * line may carry several CHECKs; the case count is D5's, the check count
 * is whatever the RESULT line prints.
 *
 * THE PATH UNDER TEST IS THE MACHINE'S TIMED CIA PATH, as D5 requires:
 * every guest-visible probe is am_memory_read8/am_memory_write8 on a
 * composed machine - the same entry the 68000's own byte accesses use -
 * reading CIA-A PRA at $BFE001 and writing CIA-B PRB/DDRB at $BFD100 and
 * $BFD300. The unit entries (case 11) are the only calls made on a bare
 * chip or a bare chipset.
 *
 * WHAT THE FOUR LINES ARE (D2), so the expectations below read against a
 * table rather than against a memory of one:
 *
 *   selected       PA2 CHNG*  PA3 WPRO*  PA4 TK0*  PA5 RDY*   PA5..PA2
 *   DF0 (PB3 = 0)      0          1          0         1        1010
 *   not DF0            1          1          1         1        1111
 *
 * R0462 (ADR-0061 D3.6) RE-DERIVED THE DF0 ROW, and this file is the
 * ratified suite that had to change with it. ADR-0055 shipped DF0 as a
 * CONSTANT $38 because the model had no head, no motor and no diskette;
 * R0462 gives it all three, so a COMPOSED MACHINE NOW ANSWERS FROM A
 * REAL DRIVE. At reset that drive is: no diskette (CHNG* low, as
 * before), head AT CYLINDER 0 (C-DM6) - so TK0* IS LOW, where C-DK1 used
 * to hold it high - motor off with no diskette (RDY* high), and writable
 * (WPRO* high). PA5..PA2 = 1010, not 1110.
 *
 * THE ELEVEN CASES ARE ADR-0055 D5's, UNCHANGED IN MEANING: every one of
 * them asks the same question about the same path. What changed is the
 * EXPECTED VALUE of the DF0-selected answers, and every changed
 * assertion is listed with its reason in the release document. Nothing
 * was weakened: no assertion was deleted, none became an inequality, and
 * the two cases that do not involve a selected DF0 (1 and 4) are
 * untouched.
 *
 * ONE ASSERTION CHANGED FOR A SECOND REASON, and it is worth naming here
 * because it is the subtlest: case 8 drives PA2 as an OUTPUT while DF0 is
 * selected, and used to read 1111 because PA2's latch was the only bit
 * that differed. It now reads 1011 - the latch still wins on PA2, and
 * TK0* is low underneath on PA4. The case's point (an output bit
 * overrides the derived input) is exactly as sharp.
 *
 * "PB3" is the PIN (ADR-0055 D3): the latch where DDRB makes it an
 * output, the pulled-up input where it does not.
 *
 * NO ORACLE COVERS ANY OF THIS: the SingleStepTests corpus and MCL68 are
 * CPU-only and never touch the CIA windows; the ROM run that motivates
 * the release (ADR-0055 D6) is a Gate 3/4 instrument run outside
 * `verify`, because the ROM never enters the tree. The evidence here is
 * purpose-built assertions against the ratified table.
 */
#include "aminds/am_machine.h"
#include "aminds/am_bus.h"
#include "aminds/am_cia.h"
#include "aminds/am_chipset.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/*
 * R0561 (ADR-0022 Amendment A1 D8 T1, 2026-11-15; RATIFIED with his "R0561: ratifico; Q1 a; Q2 a; Q3 b; Q4 a"):
 * a chipset's CIAs AS STORED are exact only when the deferred E ticks are paid, so this suite's reads of
 * a chipset CIA's deferred quantities (PB6 under PBON and the Timer A toggle and pulse) are made through the exact view, am_chipset_cia_exact,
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
static int g_checks = 0;

#define CHECK(cond, message) \
    do { \
        g_checks++; \
        if (cond) { \
            printf("  [PASS] %s\n", message); \
        } else { \
            printf("  [FAIL] %s\n", message); \
            g_failures++; \
        } \
    } while (0)

/* The decode, spelled once - test_machine_cia.c's own macros (ADR-0022
 * D3): CIA-A answers at ODD bytes of $BFE000-$BFEFFF, CIA-B at EVEN bytes
 * of $BFD000-$BFDFFF, register select A11-A8. */
#define CIAA_REG(r)  (0x00BFE001u + ((uint32_t)(r) << 8))
#define CIAB_REG(r)  (0x00BFD000u + ((uint32_t)(r) << 8))

#define CIAA_PRA   CIAA_REG(AM_CIA_REG_PRA)    /* $BFE001 */
#define CIAA_DDRA  CIAA_REG(AM_CIA_REG_DDRA)   /* $BFE201 */
#define CIAB_PRB   CIAB_REG(AM_CIA_REG_PRB)    /* $BFD100 */
#define CIAB_DDRB  CIAB_REG(AM_CIA_REG_DDRB)   /* $BFD300 */

/* PA5..PA2 as the four-bit field the D2 table prints. */
#define SENSE_NONE  0x0Fu   /* 1111 - nothing selected, or an absent unit */
/* R0462: 1010, not 1110 - a composed machine's DF0 has a head, and it is
 * at cylinder 0, so TK0* is low beside CHNG*. */
#define SENSE_DF0   0x0Au   /* 1010 - DF0 selected, empty, head at cylinder 0 */

/* The bits the derivation must never touch: PA0 OVL, PA1 LED, PA6/PA7
 * the two fire buttons (node0117). */
#define PA_OTHER    0xC3u

/* Where the seeded program lives and the synthetic reset vectors that
 * reach it (test_machine_cia.c's own image; NOT a Kickstart - the ROM
 * never enters the tree, milestone rule 1). */
#define PROGRAM_BASE  0x00000100u
#define INITIAL_SSP   0x00000300u

static const unsigned char k_rom_image[8] = {
    0x00u, 0x00u, 0x03u, 0x00u,   /* $0: SSP = $00000300 */
    0x00u, 0x00u, 0x01u, 0x00u    /* $4: PC  = $00000100 */
};

static uint8_t bus_read8(am_machine_t *m, uint32_t address)
{
    uint8_t value = 0xEEu;

    if (am_memory_read8(&m->memory, address, &value) != AM_OK) {
        return 0xEEu; /* a poison: (0xEE >> 2) & 0xF = 1011, neither answer */
    }
    return value;
}

static uint16_t bus_read16(am_machine_t *m, uint32_t address)
{
    uint16_t value = 0xEEEEu;

    if (am_memory_read16(&m->memory, address, &value) != AM_OK) {
        return 0xEEEEu;
    }
    return value;
}

static int bus_write8(am_machine_t *m, uint32_t address, uint8_t value)
{
    return am_memory_write8(&m->memory, address, value) == AM_OK;
}

/* One guest read of CIA-A PRA, reduced to PA5..PA2. */
static unsigned sense(am_machine_t *m)
{
    return (unsigned)((bus_read8(m, CIAA_PRA) >> 2) & 0x0Fu);
}

/* Composes and resets a machine. The synthetic image carries only the
 * two reset vectors; nothing here executes an instruction except case 9. */
static int compose(am_machine_t *m)
{
    memset(m, 0, sizeof(*m));
    return am_machine_init(m) == AM_OK
        && am_memory_load_rom(&m->memory, k_rom_image,
                              (uint32_t)sizeof(k_rom_image)) == AM_OK
        && am_machine_reset(m) == AM_OK;
}

/* ------------------------------------------------------------------ */
/* Case 1 - reset: nothing selected, the lines at their pull-ups.      */
/* ------------------------------------------------------------------ */

static void test_01_reset_reads_pullups(void)
{
    static am_machine_t m;

    printf("case 1: reset -> PA5..PA2 read 1111\n");

    CHECK(compose(&m), "machine composed and reset");
    CHECK(m.chipset.cia_a.ddra == 0x00u && m.chipset.cia_b.ddrb == 0x00u,
          "precondition: both DDRs are node0153's all-inputs");
    CHECK(am_cia_port_b_pin(&m.chipset.cia_b, 3u) == 1,
          "*** SEL0* (CIA-B PB3) reads its pull-up at reset: an INPUT pin, "
          "so no drive is selected (ADR-0055 D3, node0153)");
    CHECK(sense(&m) == SENSE_NONE,
          "*** PA5..PA2 read 1111 - every sense line is driven only by \"a "
          "selected drive\" (node01AA); unselected, they sit at their "
          "pull-ups (node01A9) - D2's not-DF0 row");
    CHECK(bus_read8(&m, CIAA_PRA) == 0xFFu,
          "the whole PRA byte is $FF - unchanged from the pre-ADR model "
          "whenever DF0 is not selected");
    CHECK(m.chipset.cia_a.port_a_input == 0xFFu,
          "port_a_input is still $FF after the refresh - $3C written under "
          "mask $3C over $FF changes nothing");
}

/* ------------------------------------------------------------------ */
/* Case 2 - DF0 selected by PB3 as an output driving 0.                */
/* ------------------------------------------------------------------ */

static void test_02_df0_selected_by_pb3(void)
{
    static am_machine_t m;

    printf("case 2: DDRB bit 3 output, PRB bit 3 low -> 1110; high -> 1111\n");

    CHECK(compose(&m), "machine composed and reset");
    /* The latch first, then the direction, so PB3 is never driven low
     * by accident: node0153's reset latch is $00. */
    CHECK(bus_write8(&m, CIAB_PRB, 0xFFu) && bus_write8(&m, CIAB_DDRB, 0x08u),
          "PRB := $FF, then DDRB := $08 (PB3 an output driving 1)");
    CHECK(sense(&m) == SENSE_NONE,
          "PB3 an output driving 1: DF0 not selected -> 1111");

    CHECK(bus_write8(&m, CIAB_PRB, 0xF7u), "PRB := $F7 (PB3 = 0, SEL0* asserted)");
    CHECK(sense(&m) == SENSE_DF0,
          "*** DF0 selected -> PA5..PA2 read 1010: CHNG* low (node01AA: the "
          "latch \"is set ... whenever there is no diskette in the drive\"), "
          "WPRO* high, TK0* LOW (R0462: the head is at cylinder 0 - C-DK1 "
          "retired), RDY* high (motor off, no diskette: C-DK2 extended)");
    CHECK(bus_read8(&m, CIAA_PRA) == 0xEBu,
          "the whole PRA byte is $EB - PA2 and PA4 differ from $FF");
    CHECK(bus_read16(&m, 0x00BFE000u) == 0x00EBu,
          "*** a WORD read at $BFE000 carries the same answer on D7-0 (CC-1's "
          "composition): the word path reaches the refresh through the same "
          "byte read");

    CHECK(bus_write8(&m, CIAB_PRB, 0xFFu), "PRB := $FF (PB3 = 1, SEL0* released)");
    CHECK(sense(&m) == SENSE_NONE, "*** deselected again -> 1111");
    CHECK(bus_read8(&m, CIAA_PRA) == 0xFFu, "and the whole byte is $FF again");
}

/* ------------------------------------------------------------------ */
/* Case 3 - ordering: the PIN, not the latch, and not the write.       */
/* ------------------------------------------------------------------ */

static void test_03_ordering_pin_not_latch(void)
{
    static am_machine_t m;

    printf("case 3: PRB bit 3 low FIRST with DDRB input -> 1111; DDRB output -> "
           "1110 with no PRB write; DDRB input -> 1111\n");

    CHECK(compose(&m), "machine composed and reset");
    CHECK(bus_write8(&m, CIAB_PRB, 0xF7u), "PRB := $F7 while DDRB bit 3 is an input");
    CHECK(m.chipset.cia_b.prb == 0xF7u, "the LATCH holds PB3 = 0");
    CHECK(sense(&m) == SENSE_NONE,
          "*** 1111: the latch drives nothing while DDRB makes PB3 an input - "
          "the pin reads its pull-up, so SEL0* is NOT asserted (D3: \"the "
          "pin, not the register\")");

    CHECK(bus_write8(&m, CIAB_DDRB, 0x08u), "DDRB := $08, and NO PRB write");
    CHECK(m.chipset.cia_a.port_a_input == 0xFFu,
          "port_a_input is still $FF between reads - a cache of the wiring as "
          "of the LAST PRA read (D3), not re-derived at the DDRB write (E1 "
          "rejected)");
    CHECK(bus_read8(&m, CIAA_DDRA) == 0x00u
              && bus_read8(&m, CIAB_REG(AM_CIA_REG_PRA)) == 0xFFu
              && m.chipset.cia_a.port_a_input == 0xFFu,
          "a read of CIA-A DDRA, or of CIA-B's PRA, does not refresh it either "
          "- the refresh belongs to CIA-A PRA alone (D3's call site)");
    CHECK(sense(&m) == SENSE_DF0,
          "*** 1010 on the NEXT PRA read: the direction change alone selected "
          "DF0, and the read derived it from the pin");
    CHECK(m.chipset.cia_a.port_a_input == 0xEBu,
          "and the cache now holds the derived $EB");

    CHECK(bus_write8(&m, CIAB_DDRB, 0x00u), "DDRB := $00 (PB3 back to an input)");
    CHECK(sense(&m) == SENSE_NONE, "*** 1111: the pull-up again, the latch still $F7");
    CHECK(m.chipset.cia_b.prb == 0xF7u, "the latch was never rewritten");
}

/* ------------------------------------------------------------------ */
/* Case 4 - the external selects select nothing on this machine.      */
/* ------------------------------------------------------------------ */

static void test_04_external_selects_answer_nothing(void)
{
    static am_machine_t m;
    static const uint8_t prb_values[4] = {
        0xEFu,   /* SEL1* (PB4) low alone */
        0xDFu,   /* SEL2* (PB5) low alone */
        0xBFu,   /* SEL3* (PB6) low alone */
        0x8Fu    /* all three low together, SEL0* high */
    };
    static const char *const names[4] = {
        "*** SEL1* (PB4) low alone -> 1111: no first external drive (D1)",
        "*** SEL2* (PB5) low alone -> 1111: no second external drive (D1)",
        "*** SEL3* (PB6) low alone -> 1111: no third external drive (D1)",
        "SEL1*-SEL3* low together, SEL0* high -> 1111"
    };
    unsigned i;

    printf("case 4: SEL1*/SEL2*/SEL3* each low alone (outputs) -> 1111\n");

    CHECK(compose(&m), "machine composed and reset");
    CHECK(bus_write8(&m, CIAB_PRB, 0xFFu) && bus_write8(&m, CIAB_DDRB, 0xFFu),
          "PRB := $FF, DDRB := $FF (every PB line an output driving 1)");
    for (i = 0u; i < 4u; i++) {
        (void)bus_write8(&m, CIAB_PRB, prb_values[i]);
        CHECK(sense(&m) == SENSE_NONE, names[i]);
    }
    CHECK(bus_write8(&m, CIAB_PRB, 0x87u) && sense(&m) == SENSE_DF0,
          "control: with SEL0* ALSO low the answer is DF0's 1110 - the gate is "
          "PB3 and nothing else (alternative E rejected)");
}

/* ------------------------------------------------------------------ */
/* Case 5 - MTR* does not change the answer.                          */
/* ------------------------------------------------------------------ */

static void test_05_motor_line_is_irrelevant(void)
{
    static am_machine_t m;

    printf("case 5: the answer is identical with PB7 (MTR*) low or high\n");

    CHECK(compose(&m), "machine composed and reset");
    CHECK(bus_write8(&m, CIAB_PRB, 0xFFu) && bus_write8(&m, CIAB_DDRB, 0xFFu),
          "every PB line an output driving 1");

    CHECK(bus_write8(&m, CIAB_PRB, 0xF7u) && sense(&m) == SENSE_DF0,
          "MTR* high (motor off), SEL0* low -> 1010");
    CHECK(bus_write8(&m, CIAB_PRB, 0x77u) && sense(&m) == SENSE_DF0,
          "*** MTR* low (motor on), SEL0* low -> 1010: RDY* stays high - "
          "nothing is \"installed and rotating\" (node01AA), because there is "
          "no diskette. R0462 adds a second reason the answer cannot move "
          "here: the motor latch takes MTRXD* at SEL0*'s FALLING edge, and "
          "SEL0* was already low");
    CHECK(bus_write8(&m, CIAB_PRB, 0x7Fu) && sense(&m) == SENSE_NONE,
          "MTR* low, SEL0* high -> 1111");
    CHECK(bus_write8(&m, CIAB_PRB, 0xFFu) && sense(&m) == SENSE_NONE,
          "MTR* high, SEL0* high -> 1111");
}

/* ------------------------------------------------------------------ */
/* Case 6 - the overlay hazard, output form.                           */
/* ------------------------------------------------------------------ */

static void test_06_overlay_hazard_output_form(void)
{
    static am_machine_t m;
    uint8_t before;

    printf("case 6: DDRA = $03, PRA = $02 (the ROM's values at its OVL release); "
           "a DF0 read leaves PA0, PA1, PA6, PA7 and the overlay alone\n");

    CHECK(compose(&m), "machine composed and reset");
    CHECK(m.memory.overlay == 1, "precondition: the overlay is asserted at reset");
    CHECK(bus_write8(&m, CIAA_DDRA, 0x03u) && bus_write8(&m, CIAA_REG(AM_CIA_REG_PRA), 0x02u),
          "CIA-A DDRA := $03, PRA := $02");
    CHECK(m.memory.overlay == 0, "the overlay is released (PA0 an output driving 0)");
    CHECK(bus_write8(&m, CIAB_PRB, 0xF7u) && bus_write8(&m, CIAB_DDRB, 0x08u),
          "DF0 selected (PRB := $F7, DDRB := $08)");

    before = m.chipset.cia_a.port_a_input;
    CHECK(bus_read8(&m, CIAA_PRA) == 0xEAu,
          "PRA reads $EA: PA1..PA0 from the latch ($02), PA2 = 0 and PA4 = 0 "
          "(DF0, empty, at cylinder 0), the rest pulled up");
    CHECK((m.chipset.cia_a.port_a_input & PA_OTHER) == (before & PA_OTHER),
          "*** port_a_input bits 0, 1, 6, 7 are UNCHANGED across the read - "
          "the derivation writes under the literal mask $3C only (D3)");
    CHECK(m.memory.overlay == 0, "*** and the memory overlay state is unchanged");

    /* The same with PA6/PA7 pulled low by wiring - the fire buttons a
     * future driver would own (D5's m-5). A mask that only happened to
     * write 1s into those bits would pass the first half and fail here. */
    m.chipset.cia_a.port_a_input = (uint8_t)(m.chipset.cia_a.port_a_input & 0x3Fu);
    before = m.chipset.cia_a.port_a_input;
    CHECK(bus_read8(&m, CIAA_PRA) == 0x2Au,
          "with PA6/PA7 wired low PRA reads $2A (both fire buttons, DF0's "
          "CHNG* and TK0*, the latch's $02)");
    CHECK((m.chipset.cia_a.port_a_input & PA_OTHER) == (before & PA_OTHER),
          "*** PA6/PA7 stay LOW across the refresh: the derivation neither "
          "clears nor sets a bit outside PA2-PA5");
    CHECK(m.memory.overlay == 0, "the overlay is still released");
}

/* ------------------------------------------------------------------ */
/* Case 7 - the overlay hazard, reset form (C-2).                      */
/* ------------------------------------------------------------------ */

static void test_07_overlay_hazard_reset_form(void)
{
    static am_machine_t m;

    printf("case 7: from reset (PA0 an input, overlay asserted), select DF0, "
           "read PRA, write DDRA = $00 -> overlay still asserted, PA0 input 1\n");

    CHECK(compose(&m), "machine composed and reset");
    CHECK(m.memory.overlay == 1 && m.chipset.cia_a.ddra == 0x00u,
          "precondition: DDRA = $00, the overlay asserted by PA0's pull-up");
    CHECK(bus_write8(&m, CIAB_DDRB, 0x08u),
          "DDRB := $08 - the reset latch's PB3 = 0 now drives SEL0* low");
    CHECK(sense(&m) == SENSE_DF0, "DF0 selected, read -> 1110");
    CHECK(bus_write8(&m, CIAA_DDRA, 0x00u),
          "CIA-A DDRA := $00 - memory re-derives OVL from PA0's pin "
          "(am_memory.c, the OVL clause)");
    CHECK(m.memory.overlay == 1,
          "*** the overlay is STILL asserted: the refresh left PA0's input at "
          "its pull-up, so the re-derivation saw 1");
    CHECK((m.chipset.cia_a.port_a_input & 0x01u) == 0x01u
              && am_cia_port_a_pin(&m.chipset.cia_a, 0u) == 1,
          "*** port_a_input bit 0 is still 1, and PA0's pin reads 1");
}

/* ------------------------------------------------------------------ */
/* Case 8 - a CIA-A output bit among 2-5 overrides the derived input.  */
/* ------------------------------------------------------------------ */

static void test_08_ddra_output_overrides(void)
{
    static am_machine_t m;

    printf("case 8: a CIA-A DDRA output bit among 2-5 overrides the derived input\n");

    CHECK(compose(&m), "machine composed and reset");
    CHECK(bus_write8(&m, CIAA_REG(AM_CIA_REG_PRA), 0x04u) && bus_write8(&m, CIAA_DDRA, 0x04u),
          "CIA-A PRA := $04, DDRA := $04 (PA2 an output driving 1)");
    CHECK(bus_write8(&m, CIAB_DDRB, 0x08u), "DF0 selected (DDRB := $08, latch PB3 = 0)");
    CHECK(sense(&m) == 0x0Bu,
          "*** PA2 reads 1 with DF0 selected: an OUTPUT pin reads its latch "
          "(node0131), whatever the wiring presents - 1011, with TK0* still "
          "LOW underneath on PA4, which is an INPUT (R0462)");
    CHECK((m.chipset.cia_a.port_a_input & 0x3Cu) == 0x28u,
          "while the derived INPUT underneath is DF0's $28 - the refresh ran, "
          "the DDR chose the latch");

    CHECK(bus_write8(&m, CIAA_REG(AM_CIA_REG_PRA), 0x00u) && bus_write8(&m, CIAB_DDRB, 0x00u),
          "PRA := $00 (PA2 latch 0), and DF0 deselected (DDRB := $00)");
    CHECK(sense(&m) == 0x0Eu,
          "*** PA2 reads 0 with NOTHING selected - the latch again, not the "
          "pull-up the derivation wrote");
    CHECK((m.chipset.cia_a.port_a_input & 0x3Cu) == 0x3Cu,
          "and the derived input underneath is the deselected $3C");
}

/* ------------------------------------------------------------------ */
/* Case 9 - the RESET instruction.                                     */
/* ------------------------------------------------------------------ */

static void test_09_reset_instruction(void)
{
    static am_machine_t m;

    printf("case 9: DF0 selected and read, then RESET -> the next read 1111\n");

    memset(&m, 0, sizeof(m));
    CHECK(am_machine_init(&m) == AM_OK
              && am_memory_load_rom(&m.memory, k_rom_image,
                                    (uint32_t)sizeof(k_rom_image)) == AM_OK,
          "machine composed");
    am_memory_storage_write16(&m.memory, PROGRAM_BASE, 0x4E70u);       /* RESET */
    am_memory_storage_write16(&m.memory, PROGRAM_BASE + 2u, 0x4E71u);  /* NOP   */
    CHECK(am_machine_reset(&m) == AM_OK && m.cpu.pc == PROGRAM_BASE,
          "machine reset, pc at the seeded RESET");
    CHECK(bus_write8(&m, CIAA_DDRA, 0x03u) && m.memory.overlay == 0,
          "the overlay dismissed so the seeded program is what the step fetches");

    CHECK(bus_write8(&m, CIAB_DDRB, 0x08u), "DF0 selected (DDRB := $08, latch PB3 = 0)");
    CHECK(sense(&m) == SENSE_DF0 && m.chipset.cia_a.port_a_input == 0xEBu,
          "read -> 1010, and the cache holds $EB");

    CHECK(am_machine_step(&m) == AM_OK && m.cpu.reset_line == 1,
          "one step executes RESET (am_machine.c -> am_chipset_reset -> both "
          "CIAs re-initialised)");
    CHECK(m.chipset.cia_b.ddrb == 0x00u && m.chipset.cia_a.port_a_input == 0xFFu,
          "both CIAs are back at node0153's reset state: DDRB = $00, the "
          "wiring cache $FF");
    CHECK(sense(&m) == SENSE_NONE,
          "*** the next read -> 1111: PB3 is an input again, nothing is "
          "selected, and no stale DF0 answer survived the RESET");
    CHECK(m.memory.overlay == 1,
          "and the overlay is asserted again by the same RESET (unchanged "
          "behaviour, ADR-0022 D6)");
}

/* ------------------------------------------------------------------ */
/* Case 10 - PBON: timer underflows on PB6 do not reach the answer.    */
/* ------------------------------------------------------------------ */

static void test_10_pbon(void)
{
    static am_machine_t m;
    unsigned i;
    unsigned toggles = 0u;
    unsigned highs = 0u;
    unsigned lows = 0u;
    int prev_pin = -1;
    int follows = 1;
    int answer_df0 = 1;
    int answer_none = 1;
    int pin;
    am_cia_t cia_b_exact;   /* R0561: the exact CIA-B (am_chipset_cia_exact) */

    printf("case 10: CIA-B CRA PBON with Timer A running - the DF0 answer is "
           "unaffected, and am_cia_port_b_pin(cia_b, 6) follows the timer\n");

    CHECK(compose(&m), "machine composed and reset");
    CHECK(bus_write8(&m, CIAB_DDRB, 0x08u), "DF0 selected (DDRB := $08, latch PB3 = 0)");
    CHECK(bus_write8(&m, CIAB_REG(AM_CIA_REG_TALO), 0x02u)
              && bus_write8(&m, CIAB_REG(AM_CIA_REG_TAHI), 0x00u)
              && bus_write8(&m, CIAB_REG(AM_CIA_REG_CRA),
                            (uint8_t)(AM_CIA_CR_START | AM_CIA_CR_PBON
                                      | AM_CIA_CR_OUTMODE)),
          "CIA-B timer A: latch 2, continuous, PBON + toggle output on PB6 "
          "(SEL3*), started");

    for (i = 0u; i < 60u; i++) {
        if (am_bus_elapse(&m.bus, 5u, &m.memory) != AM_OK) {
            follows = 0;
            break;
        }
        cia_b_exact = r0561_exact(&m.chipset, 1u);
        pin = am_cia_port_b_pin(&cia_b_exact, 6u);
        if (pin != (cia_b_exact.ta.pb_toggle ? 1 : 0)) {
            follows = 0;
        }
        if (prev_pin >= 0 && pin != prev_pin) {
            toggles++;
        }
        prev_pin = pin;
        if (pin) {
            highs++;
        } else {
            lows++;
        }
        if (am_cia_port_b_pin(&m.chipset.cia_b, 3u) != 0) {
            answer_df0 = 0;
        }
        if (sense(&m) != SENSE_DF0) {
            answer_df0 = 0;
        }
    }
    CHECK(follows,
          "*** am_cia_port_b_pin(cia_b, 6) equals the timer's toggle output at "
          "every sample - node0135's PBON override, through the one spelling "
          "prb_read");
    CHECK(toggles >= 4u && highs > 0u && lows > 0u,
          "the run really exercised the override: PB6 (SEL3*) toggled at least "
          "four times and spent time at both levels");
    CHECK(answer_df0,
          "*** DF0's 1110 at every read across those underflows - PB3 is not a "
          "PBON bit, and SEL3* going low under the timer selects no drive (D1)");

    /* Deselected, the same run must keep answering 1111 even while the
     * timer drives SEL3* low. */
    CHECK(bus_write8(&m, CIAB_REG(AM_CIA_REG_PRB), 0x08u), "PB3 latch := 1 (DF0 deselected)");
    for (i = 0u; i < 60u; i++) {
        if (am_bus_elapse(&m.bus, 5u, &m.memory) != AM_OK || sense(&m) != SENSE_NONE) {
            answer_none = 0;
            break;
        }
    }
    CHECK(answer_none,
          "*** deselected, 1111 at every read while the timer toggles SEL3* - "
          "an absent unit selected by a timer answers nothing");

    /* Pulse output mode (OUTMODE = 0): the pin is the one-E pulse. */
    CHECK(bus_write8(&m, CIAB_REG(AM_CIA_REG_CRA),
                     (uint8_t)(AM_CIA_CR_START | AM_CIA_CR_PBON)),
          "OUTMODE := pulse");
    follows = 1;
    highs = 0u;
    for (i = 0u; i < 60u; i++) {
        if (am_bus_elapse(&m.bus, 5u, &m.memory) != AM_OK) {
            follows = 0;
            break;
        }
        cia_b_exact = r0561_exact(&m.chipset, 1u);
        pin = am_cia_port_b_pin(&cia_b_exact, 6u);
        if (pin != (cia_b_exact.ta.pb_pulse ? 1 : 0)) {
            follows = 0;
        }
        if (pin) {
            highs++;
        }
    }
    CHECK(follows && highs > 0u,
          "*** in pulse mode the pin follows pb_pulse, and the pulse was seen");
}

/* ------------------------------------------------------------------ */
/* Case 11 - the unit entries.                                         */
/* ------------------------------------------------------------------ */

static void test_11_unit_entries(void)
{
    static am_cia_t cia;
    static am_cia_t uninit;
    static am_chipset_t chipset;
    static am_chipset_t chipset_uninit;
    unsigned field;
    unsigned value;
    unsigned mask;
    unsigned prb;
    unsigned ddrb;
    unsigned cr;
    unsigned bit;
    int ok_3c = 1;
    int ok_general = 1;
    int ok_status = 1;
    int ok_pin = 1;
    uint8_t reg = 0u;

    printf("case 11: the unit entries - am_cia_port_a_input_bits, "
           "am_cia_port_b_pin, am_chipset_disk_sense\n");

    /* am_cia_port_a_input_bits with mask $3C, every field x every value. */
    CHECK(am_cia_init(&cia) == AM_OK, "a bare 8520 initialises");
    for (field = 0u; field < 256u; field++) {
        for (value = 0u; value < 256u; value++) {
            cia.port_a_input = (uint8_t)field;
            if (am_cia_port_a_input_bits(&cia, 0x3Cu, (uint8_t)value) != AM_OK) {
                ok_status = 0;
            }
            if ((cia.port_a_input & PA_OTHER) != (field & PA_OTHER)
                    || (cia.port_a_input & 0x3Cu) != (value & 0x3Cu)) {
                ok_3c = 0;
            }
        }
    }
    CHECK(ok_status, "every one of the 65,536 calls returns AM_OK");
    CHECK(ok_3c,
          "*** mask $3C NEVER changes bits 0, 1, 6, 7 - for all 256 starting "
          "fields x all 256 values - and sets bits 2-5 to the value's");

    /* The general contract, every mask x every value over one field. */
    for (mask = 0u; mask < 256u; mask++) {
        for (value = 0u; value < 256u; value++) {
            cia.port_a_input = 0xA5u;
            (void)am_cia_port_a_input_bits(&cia, (uint8_t)mask, (uint8_t)value);
            if (cia.port_a_input
                    != (uint8_t)((0xA5u & ~mask) | (value & mask))) {
                ok_general = 0;
            }
        }
    }
    CHECK(ok_general,
          "for every mask: only the mask bits change, to the value's - "
          "(field & ~mask) | (value & mask)");

    CHECK(am_cia_port_a_input_bits(NULL, 0x3Cu, 0x38u) == AM_ERROR_INVALID_ARGUMENT,
          "*** am_cia_port_a_input_bits(NULL, ...) is rejected");
    memset(&uninit, 0, sizeof(uninit));
    uninit.port_a_input = 0x5Au;
    CHECK(am_cia_port_a_input_bits(&uninit, 0x3Cu, 0x38u) == AM_ERROR_NOT_INITIALIZED
              && uninit.port_a_input == 0x5Au,
          "*** an uninitialised chip is rejected, and its field is untouched");

    /* am_cia_port_b_pin: the SAME value as the PRB register read, for
     * every latch x direction x timer-output configuration. */
    CHECK(am_cia_init(&cia) == AM_OK, "a fresh 8520");
    for (prb = 0u; prb < 256u && ok_pin; prb++) {
        for (ddrb = 0u; ddrb < 256u && ok_pin; ddrb++) {
            for (cr = 0u; cr < 16u; cr++) {
                cia.prb = (uint8_t)prb;
                cia.ddrb = (uint8_t)ddrb;
                cia.port_b_input = (uint8_t)(prb ^ 0x5Au); /* wiring != latch */
                cia.cra = (uint8_t)(((cr & 1u) ? AM_CIA_CR_PBON : 0u)
                                    | ((cr & 2u) ? AM_CIA_CR_OUTMODE : 0u));
                cia.crb = (uint8_t)(((cr & 4u) ? AM_CIA_CR_PBON : 0u)
                                    | ((cr & 8u) ? AM_CIA_CR_OUTMODE : 0u));
                cia.ta.pb_toggle = (uint8_t)((prb >> 1) & 1u);
                cia.ta.pb_pulse = (uint8_t)((prb >> 2) & 1u);
                cia.tb.pb_toggle = (uint8_t)((ddrb >> 1) & 1u);
                cia.tb.pb_pulse = (uint8_t)((ddrb >> 2) & 1u);
                if (am_cia_read(&cia, AM_CIA_REG_PRB, &reg) != AM_OK) {
                    ok_pin = 0;
                    break;
                }
                for (bit = 0u; bit < 8u; bit++) {
                    if (am_cia_port_b_pin(&cia, (uint8_t)bit) != (int)((reg >> bit) & 1u)) {
                        ok_pin = 0;
                    }
                }
            }
        }
    }
    CHECK(ok_pin,
          "*** am_cia_port_b_pin(bit) equals bit `bit` of the PRB register read "
          "for every latch x DDRB x PBON/OUTMODE configuration - ONE spelling "
          "of the pin (D3: the entry reuses prb_read)");
    CHECK(am_cia_port_b_pin(NULL, 3u) == 1,
          "am_cia_port_b_pin(NULL, 3) reads 1 - a floating, pulled-up line "
          "(am_cia_port_a_pin's defensive shape)");
    CHECK(am_cia_port_b_pin(&uninit, 3u) == 1, "an uninitialised chip reads 1");
    cia.prb = 0x00u;
    cia.ddrb = 0xFFu;
    cia.cra = 0u;
    cia.crb = 0u;
    CHECK(am_cia_port_b_pin(&cia, 8u) == 1 && am_cia_port_b_pin(&cia, 255u) == 1,
          "a bit above 7 reads 1 even where every real pin reads 0");

    /* am_chipset_disk_sense: the three statuses (m-6), and the derivation
     * on a bare chipset. */
    memset(&chipset, 0, sizeof(chipset));
    memset(&chipset_uninit, 0, sizeof(chipset_uninit));
    CHECK(am_chipset_disk_sense(NULL, 0x38u) == AM_ERROR_INVALID_ARGUMENT,
          "*** am_chipset_disk_sense(NULL, ...) is rejected (INVALID_ARGUMENT)");
    chipset_uninit.cia_a.port_a_input = 0x5Au;
    CHECK(am_chipset_disk_sense(&chipset_uninit, 0x38u) == AM_ERROR_NOT_INITIALIZED
              && chipset_uninit.cia_a.port_a_input == 0x5Au,
          "*** an uninitialised chipset is rejected (NOT_INITIALIZED), and CIA-A "
          "is untouched");
    CHECK(am_chipset_init(&chipset) == AM_OK, "a bare chipset initialises");
    CHECK(am_chipset_disk_sense(&chipset, 0x38u) == AM_OK
              && chipset.cia_a.port_a_input == 0xFFu,
          "AM_OK on a live chipset; nothing selected -> bits 2-5 = $3C, the "
          "field stays $FF - the SENSE VALUE IS IGNORED while SEL0* is high, "
          "which is the half of the derivation that is still the chipset's "
          "own (R0462, ADR-0061 D3.6)");
    chipset.cia_b.ddrb = 0x08u;
    chipset.cia_b.prb = 0x00u;
    chipset.cia_a.port_a_input = 0x00u;
    CHECK(am_chipset_disk_sense(&chipset, 0x38u) == AM_OK
              && chipset.cia_a.port_a_input == 0x38u,
          "*** SEL0* asserted -> bits 2-5 = the CALLER'S $38 exactly, bits 0, "
          "1, 6, 7 of a $00 field left at 0 - the ratified constant, now passed "
          "in, which is why a bus with no drive behaves as before");
    chipset.cia_a.port_a_input = 0x00u;
    CHECK(am_chipset_disk_sense(&chipset, 0x28u) == AM_OK
              && chipset.cia_a.port_a_input == 0x28u,
          "*** SEL0* asserted with a REAL DRIVE's $28 (CHNG* and TK0* low) -> "
          "bits 2-5 = $28: the chipset carries whatever the drive answers and "
          "composes none of it itself");
    chipset.cia_a.port_a_input = 0x00u;
    CHECK(am_chipset_disk_sense(&chipset, 0xFFu) == AM_OK
              && chipset.cia_a.port_a_input == 0x3Cu,
          "*** a value with bits OUTSIDE $3C cannot reach PA0, PA1, PA6 or PA7 "
          "- am_cia_port_a_input_bits' literal mask confines it (C-2), which is "
          "why the entry applies no second mask of its own");
    chipset.cia_b.prb = 0x08u;
    chipset.cia_a.port_a_input = 0x00u;
    CHECK(am_chipset_disk_sense(&chipset, 0x28u) == AM_OK
              && chipset.cia_a.port_a_input == 0x3Cu,
          "SEL0* released -> bits 2-5 = $3C, the drive's answer discarded");
}

int main(void)
{
    printf("=== Aminds R0452 - the disk sense lines, DF0 present and empty "
           "(ADR-0055) ===\n\n");

    test_01_reset_reads_pullups();
    test_02_df0_selected_by_pb3();
    test_03_ordering_pin_not_latch();
    test_04_external_selects_answer_nothing();
    test_05_motor_line_is_irrelevant();
    test_06_overlay_hazard_output_form();
    test_07_overlay_hazard_reset_form();
    test_08_ddra_output_overrides();
    test_09_reset_instruction();
    test_10_pbon();
    test_11_unit_entries();

    printf("\n%d checks in 11 cases\n", g_checks);
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
