/*
 * test_machine_cia.c
 *
 * Host-Side Automated Validation for R0406 - Custom Chipset: the 8520
 * pair WIRED INTO THE MACHINE (ADR-0022 rev 2). Same tiny,
 * dependency-free [PASS]/[FAIL] style as every other test file in this
 * project.
 *
 * These tests were written BEFORE the implementation existed (Manifest
 * Sec 5.1/5.5), against releases/R0406_CIA_Implementation/specs/
 * cia_implementation.md (S-6) and the frozen design document
 * releases/R0405_CIA_Architecture/docs/cia_architecture.md.
 *
 * The CHIP is tested by test_cia_core.c as a pure component. What is
 * under test HERE is everything the chip core deliberately does not
 * know (am_cia.h's own "WHAT THIS MODULE DOES NOT KNOW"):
 *
 *   - the memory decode of the two windows and the two-behaviour
 *     coverage obligation ADR-0022 records: the CIA map rows behave
 *     one way with a chipset attached and another on a bench memory,
 *     and test_memory_map.c's one-probe-per-row suite covers only the
 *     unattached half;
 *   - the OVL wire (ADR-0022 D6): memory re-derives the effective
 *     level from CIA-A port A bit 0 after any PRA/DDRA write and
 *     applies it to ITSELF - the CIA never calls memory;
 *   - the RESET re-route (ADR-0022 D6, ADR-0016 D5 discharged): the
 *     CPU latches a pulse, the machine READS it, resets both CIAs and
 *     re-applies the derived overlay - and writes no CPU state;
 *   - the tick derivations (ADR-0022 D4): E = CCK/5 exact (F-CC1) with
 *     phase 0 at reset (convention CC-3), CIA-B TOD on line wrap
 *     (F-CC3, verified), CIA-A TOD on frame wrap (convention CC-2);
 *   - determinism, now that the chipset memcmp covers two CIAs.
 *
 * NOT covered here, by ADR-0022 D7's own scope boundary: INTENA/
 * INTREQ, IPL derivation, /IRQ consumption, E-SYNCHRONIZED ACCESS
 * TIMING (the CIA pages stay UNCONDITIONED - a live, disclosed
 * fidelity debt from this release forward, repaid by the E-sync
 * release), SDR shifting, and every external pin driver.
 *
 * NO ORACLE COVERS ANY OF THIS: the SingleStepTests corpus and MCL68
 * are CPU-only and never touch the CIA windows. Disclosed per R0402
 * S-6's precedent - the acceptance evidence below is purpose-built
 * assertions against the quoted sources.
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
 * a chipset CIA's deferred quantities (the timer counters, ICR data) are made through the exact view, am_chipset_cia_exact,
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
 * The decode, spelled once (ADR-0022 D3; node014A/node014B as rescued,
 * node012E's register maps): register select is A11-A8, CIA-A answers
 * at ODD bytes of $BFE000-$BFEFFF (DB7-DB0 on the 68000's D7-0,
 * "BFEr01") and CIA-B at EVEN bytes of $BFD000-$BFDFFF (DB7-DB0 on
 * D15-8, "BFDr00"). Every other address bit inside a window is a
 * documented don't-care.
 */
#define CIAA_REG(r)  (0x00BFE001u + ((uint32_t)(r) << 8))
#define CIAB_REG(r)  (0x00BFD000u + ((uint32_t)(r) << 8))

/* Where this file's seeded programs live, and the reset SSP/PC the
 * synthetic ROM image below supplies. Both inside chip RAM. */
#define PROGRAM_BASE  0x00000100u
#define INITIAL_SSP   0x00000300u

/* The machine's documented reset end state (ADR-0015 Decision 9): 40
 * clock periods = 20 CCK. Named here because 20 is a multiple of 5,
 * which is what makes the E phase after a reset predictable. */
#define RESET_END_CCK 20u

/*
 * A synthetic ROM image: reset vectors plus a sentinel word at offset 8
 * that the chip RAM underneath is seeded to contradict, so "is the
 * overlay on?" is a question about a byte the test can see rather than
 * about a flag.
 */
#define ROM_SENTINEL   0x5AA5u
#define CHIP_SENTINEL  0xC1A5u
#define SENTINEL_AT    0x00000008u

static const unsigned char k_rom_image[10] = {
    0x00u, 0x00u, 0x03u, 0x00u,   /* $0: SSP = $00000300 */
    0x00u, 0x00u, 0x01u, 0x00u,   /* $4: PC  = $00000100 */
    0x5Au, 0xA5u                  /* $8: the sentinel */
};

/* --- Bus-path helpers ---------------------------------------------------- *
 *
 * Every probe below is a TIMED access (ADR-0015 Decision 3): a CIA
 * register lives in a device window, and the storage sextet refuses
 * device windows by design (ADR-0016 U6), so the timed path is the only
 * path to a CIA - which is exactly the routing under test.
 */
static uint8_t bus_read8(am_machine_t *m, uint32_t address)
{
    uint8_t value = 0xEEu;

    if (am_memory_read8(&m->memory, address, &value) != AM_OK) {
        return 0xEEu; /* a poison the assertions cannot mistake for $00 or $FF */
    }
    return value;
}

static am_status_t bus_write8(am_machine_t *m, uint32_t address, uint8_t value)
{
    return am_memory_write8(&m->memory, address, value);
}

static uint16_t bus_read16(am_machine_t *m, uint32_t address)
{
    uint16_t value = 0xEEEEu;

    if (am_memory_read16(&m->memory, address, &value) != AM_OK) {
        return 0xEEEEu;
    }
    return value;
}

/*
 * State equality, copied field for field from test_machine_boundary_
 * poll.c rather than shared through a header - the same deliberate
 * duplication every whole-machine suite in this project carries, so
 * that a suite's own idea of "the same state" is visible in the suite.
 * The chipset memcmp is what now covers BOTH CIAs, which is only legal
 * because ADR-0022 D2 forbids any pointer inside am_chipset_t; the
 * negative control in test_determinism asserts the coverage directly.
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

/* The wiring topology, per instance - now including the pointer R0406
 * adds (ADR-0022 D3), which is the checked fact that licenses excluding
 * memory's pointers from the comparison above. */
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

/* Composes a machine, loads the synthetic ROM image and seeds the chip
 * sentinel. Does NOT reset: each test resets when its seeding is done. */
static void compose(am_machine_t *m)
{
    am_machine_init(m);
    am_memory_load_rom(&m->memory, k_rom_image, (uint32_t)sizeof(k_rom_image));
    am_memory_storage_write16(&m->memory, SENTINEL_AT, CHIP_SENTINEL);
}

/* ------------------------------------------------------------------ */
/* 1. The attached windows - the two-behaviour coverage obligation     */
/*    ADR-0022's Consequences record.                                  */
/* ------------------------------------------------------------------ */

static void test_attached_window_probes(void)
{
    am_machine_t m = {0};
    uint8_t byte_value = 0u;

    printf("test_attached_window_probes\n");

    CHECK(am_machine_init(&m) == AM_OK, "composed machine initializes");
    CHECK(machine_wiring_is_sound(&m),
          "*** am_machine_init attached the chipset to memory - the ONE wiring site "
          "(ADR-0015 Decision 1), and the new pointer joins the four checked ones");

    /* node0153: "The port pins are set as inputs and port registers to
     * zero (although a read of the ports will return all highs because
     * of passive pull-ups)." */
    CHECK(bus_read8(&m, CIAA_REG(AM_CIA_REG_PRA)) == 0xFFu,
          "*** CIA-A PRA at $BFE001 reads $FF at reset - the pins, not the latch "
          "(node0131), pulled up because DDRA=0 makes them inputs (node0153)");
    CHECK(bus_read8(&m, CIAB_REG(AM_CIA_REG_PRA)) == 0xFFu,
          "CIA-B PRA at $BFD000 reads $FF for the same reason - one chip model, "
          "two instances (ADR-0022 D1)");

    /* Wrong parity selects no chip: the placeholder convention stated in
     * ADR-0022 D3, the same value CC-1's undriven lane returns. */
    CHECK(bus_read8(&m, 0x00BFE000u) == 0x00u,
          "an EVEN byte in CIA-A's window selects no chip: $00, the window's own "
          "placeholder (ADR-0022 D3's stated convention)");
    CHECK(bus_read8(&m, 0x00BFD001u) == 0x00u,
          "an ODD byte in CIA-B's window selects no chip: $00");
    CHECK(bus_write8(&m, 0x00BFE000u, 0xFFu) == AM_OK
              && bus_read8(&m, CIAA_REG(AM_CIA_REG_PRA)) == 0xFFu
              && m.chipset.cia_a.pra == 0x00u,
          "a wrong-parity WRITE is ignored - it reached no register");

    /* Register select is A11-A8; A7-A1 are documented don't-cares
     * within the window (F-CC7 / node014B). */
    CHECK(bus_write8(&m, CIAA_REG(AM_CIA_REG_DDRB), 0x5Au) == AM_OK,
          "DDRB written through $BFE301");
    CHECK(bus_read8(&m, 0x00BFE3FFu) == 0x5Au,
          "*** and read back through $BFE3FF - A7-A1 are DON'T-CARES inside the "
          "window, so the mirror reaches the same register (F-CC7)");
    CHECK(bus_read8(&m, CIAB_REG(AM_CIA_REG_DDRB)) == 0x00u,
          "CIA-B's DDRB is untouched: two independent instances, not one shared "
          "register file");

    /* A11-A8 really is the select: SDR ($C) is a distinct register. */
    CHECK(bus_write8(&m, CIAA_REG(AM_CIA_REG_SDR), 0xA5u) == AM_OK
              && bus_read8(&m, CIAA_REG(AM_CIA_REG_SDR)) == 0xA5u,
          "register select = A11-A8: $BFEC01 is SDR and stores its own byte");

    /*
     * CC-1 by COMPOSITION, not by new word-level routing: a word access
     * resolves each byte independently, so the selected chip's lane
     * carries the register and the undriven lane reads the window's
     * placeholder $00 (ADR-0022 D3).
     */
    CHECK(bus_read16(&m, 0x00BFE000u) == 0x00FFu,
          "*** a word read at $BFE000 composes $00 (the undriven D15-8 lane) with "
          "CIA-A's PRA on D7-0 - convention CC-1");
    CHECK(bus_read16(&m, 0x00BFD000u) == 0xFF00u,
          "*** and at $BFD000 composes CIA-B's PRA on D15-8 with $00 - the same "
          "convention, the other lane");

    /* The window class is untouched by this release (ADR-0022 D7): the
     * pages stay UNCONDITIONED, which is the disclosed fidelity debt. */
    CHECK(am_memory_read8(&m.memory, CIAA_REG(AM_CIA_REG_PRA), &byte_value) == AM_OK,
          "a CIA access is still an ordinary granted bus cycle - the E-synchronized "
          "access timing is deliberately NOT modelled this release (ADR-0022 D7)");
}

/* ------------------------------------------------------------------ */
/* 2. The OVL wire (ADR-0022 D6): derived from the chip, applied by    */
/*    memory to itself.                                                */
/* ------------------------------------------------------------------ */

static void test_ovl_is_derived_from_cia_a(void)
{
    am_machine_t m = {0};

    printf("test_ovl_is_derived_from_cia_a\n");

    compose(&m);
    CHECK(am_machine_reset(&m) == AM_OK, "composed reset returns AM_OK");
    CHECK(m.memory.overlay == 1,
          "power-on asserts the overlay (ADR-0016 D4) - am_machine_reset resets the "
          "chipset BEFORE memory, and the two authorities agree by construction");
    CHECK(am_cia_port_a_pin(&m.chipset.cia_a, 0u) == 1,
          "*** and CIA-A AGREES: DDRA=0 makes bit 0 an input reading its passive "
          "pull-up, so OVL is 1 by SOURCED construction (node0153), not by convention");
    CHECK(bus_read16(&m, SENTINEL_AT) == ROM_SENTINEL,
          "with the overlay on, $000008 reads the ROM image");

    /*
     * Kickstart's own unmapping sequence (design Sec 5): DDRA := $03,
     * PRA bit 0 := 0. The DDRA write alone is what drops the overlay -
     * the PRA latch is already 0 at reset, so making bit 0 an OUTPUT is
     * the moment the pin stops reading its pull-up (node0131's
     * read-the-pins rule). Written through a DON'T-CARE mirror.
     */
    CHECK(bus_write8(&m, 0x00BFE2FFu, 0x03u) == AM_OK, "DDRA := $03 through $BFE2FF");
    CHECK(m.memory.overlay == 0,
          "*** the overlay DROPPED, re-derived by memory from am_cia_port_a_pin - "
          "bit 0 is now an output driving the PRA latch's 0 (ADR-0022 D6)");
    CHECK(bus_read16(&m, SENTINEL_AT) == CHIP_SENTINEL,
          "...and the ROM has vanished from the $000000 read path: chip RAM again");

    CHECK(bus_write8(&m, 0x00BFE0FFu, 0x00u) == AM_OK, "PRA bit 0 := 0 explicitly");
    CHECK(m.memory.overlay == 0, "the overlay stays down - the derived level is unchanged");

    CHECK(bus_write8(&m, CIAA_REG(AM_CIA_REG_PRA), 0x01u) == AM_OK, "PRA bit 0 := 1");
    CHECK(m.memory.overlay == 1,
          "*** and the overlay RETURNS - one authority, re-derived after every "
          "PRA/DDRA write, never set behind the chip's back");
    CHECK(bus_read16(&m, SENTINEL_AT) == ROM_SENTINEL, "the ROM responds at $000008 again");

    /* Only PRA and DDRA carry OVL. */
    CHECK(bus_write8(&m, CIAA_REG(AM_CIA_REG_SDR), 0x00u) == AM_OK
              && m.memory.overlay == 1,
          "a write to another CIA-A register does not re-derive anything");
    CHECK(bus_write8(&m, CIAB_REG(AM_CIA_REG_DDRA), 0x03u) == AM_OK
              && bus_write8(&m, CIAB_REG(AM_CIA_REG_PRA), 0x00u) == AM_OK
              && m.memory.overlay == 1,
          "*** and CIA-B's own PRA/DDRA drive NOTHING: OVL is CIA-A's port A bit 0 "
          "and no other pin (F-CC8) - wiring is per-instance DATA (ADR-0022 D1)");

    /* The arrow is one-way: the CIA never calls memory. A write that
     * reaches the chip through the storage path cannot exist - the
     * sextet refuses device windows (ADR-0016 U6) - so the ONLY route
     * to a CIA register is the timed one that re-derives. */
    CHECK(am_memory_storage_write8(&m.memory, CIAA_REG(AM_CIA_REG_PRA), 0x00u)
              == AM_ERROR_INVALID_ARGUMENT,
          "the UNTIMED storage path still refuses the CIA window, so no write can "
          "reach a CIA register without the overlay re-derivation that follows it");
}

/* ------------------------------------------------------------------ */
/* 3. The RESET re-route (ADR-0022 D6; ADR-0016 D5 discharged).        */
/* ------------------------------------------------------------------ */

static void test_reset_instruction_routes_through_the_cias(void)
{
    am_machine_t m = {0};

    printf("test_reset_instruction_routes_through_the_cias\n");

    compose(&m);
    am_memory_storage_write16(&m.memory, PROGRAM_BASE, 0x4E70u);       /* RESET */
    am_memory_storage_write16(&m.memory, PROGRAM_BASE + 2u, 0x4E71u);  /* NOP   */
    CHECK(am_machine_reset(&m) == AM_OK, "machine reset returns AM_OK");
    CHECK(m.cpu.pc == PROGRAM_BASE && m.cpu.ssp == INITIAL_SSP,
          "the reset vectors came from the ROM image through the timed path");
    CHECK(m.cpu.reset_line == 0,
          "am_cpu_reset zeroes the pulse, exactly as it zeroes `stopped`");

    /* Unmap the ROM the historical way, so the seeded program is what
     * the next fetch actually reads. */
    CHECK(bus_write8(&m, CIAA_REG(AM_CIA_REG_DDRA), 0x03u) == AM_OK
              && m.memory.overlay == 0,
          "the program's own overlay dismissal, through CIA-A");
    CHECK(bus_write8(&m, CIAA_REG(AM_CIA_REG_TALO), 0x37u) == AM_OK
              && m.chipset.cia_b.ta.latch == 0xFFFFu,
          "CIA-A's timer A latch is dirtied before the RESET; CIA-B's is still "
          "node0153's all-ones");
    CHECK(m.chipset.cia_a.ta.latch == 0xFF37u, "...and CIA-A's is not");

    CHECK(am_machine_step(&m) == AM_OK, "one machine step executes the RESET instruction");
    CHECK(m.cpu.pc == PROGRAM_BASE + 2u, "pc advanced past the RESET opcode");
    CHECK(m.cpu.reset_line == 1,
          "*** the CPU LATCHED the pulse and the machine only READ it - the machine "
          "loop writes no CPU state (ADR-0022 D6, the invariant `stopped` documents)");
    CHECK(m.chipset.cia_a.ta.latch == 0xFFFFu && m.chipset.cia_b.ta.latch == 0xFFFFu,
          "*** BOTH CIAs are back at node0153's reset state - \"the timer latches to "
          "all ones\" (node0171: RESET \"works much like external reset or power on\")");
    CHECK(bus_read8(&m, CIAA_REG(AM_CIA_REG_DDRA)) == 0x00u
              && bus_read8(&m, CIAA_REG(AM_CIA_REG_PRA)) == 0xFFu,
          "...ports back to inputs reading their pull-ups");
    CHECK(m.memory.overlay == 1,
          "*** and the overlay is asserted again - DERIVED from CIA-A's pin, not set "
          "directly: handle_reset's am_memory_set_overlay call is GONE");

    /*
     * THE COHERENCE PROPERTY, which is the whole reason the re-route
     * exists (design Sec 5): revision 1 left post-RESET state real
     * hardware cannot occupy - overlay on, CIA-A saying off - where the
     * next PRA write would silently drop the ROM mid-boot.
     */
    CHECK(am_cia_port_a_pin(&m.chipset.cia_a, 0u) == 1,
          "the two authorities AGREE after RESET, they do not merely coincide");
    CHECK(bus_write8(&m, CIAA_REG(AM_CIA_REG_PRA), 0x00u) == AM_OK
              && m.memory.overlay == 1,
          "*** an identical PRA:=$00 write after RESET does NOT flip the overlay - "
          "DDRA=0 keeps bit 0 an input on its pull-up. Revision 1's divergent state "
          "is UNREACHABLE, not merely untested");

    /* The pulse is a pulse: it survives exactly until the next
     * execution begins, and is cleared by the CPU, not by the machine. */
    CHECK(m.cpu.reset_line == 1, "the pulse is still set - nothing else has executed");
    CHECK(bus_write8(&m, CIAA_REG(AM_CIA_REG_DDRA), 0x03u) == AM_OK
              && m.memory.overlay == 0,
          "the program dismisses the overlay again so the NOP at $000102 is fetchable");
    CHECK(am_machine_step(&m) == AM_OK, "the next step executes the NOP");
    CHECK(m.cpu.reset_line == 0,
          "*** and the pulse is CLEARED at the top of that execution - a pulse, not "
          "a level (ADR-0022 D6's writer discipline)");
    CHECK(m.memory.overlay == 0 && m.chipset.cia_a.ddra == 0x03u,
          "...and the consumed pulse acted exactly once: the NOP's step reset nothing");
}

static void test_reset_pulse_writer_discipline(void)
{
    am_machine_t m = {0};

    printf("test_reset_pulse_writer_discipline\n");

    compose(&m);
    am_memory_storage_write16(&m.memory, PROGRAM_BASE, 0x4E70u);      /* RESET */
    am_memory_storage_write32(&m.memory, 8u * 4u, 0x00000280u);       /* vector 8 */
    am_memory_storage_write16(&m.memory, 0x00000280u, 0x4E71u);       /* its handler */
    CHECK(am_machine_reset(&m) == AM_OK, "machine reset returns AM_OK");
    CHECK(bus_write8(&m, CIAA_REG(AM_CIA_REG_DDRA), 0x03u) == AM_OK
              && m.memory.overlay == 0,
          "overlay dismissed so the seeded program is reachable");

    /* U9: a privilege failure leaves the cpu untouched, and the pulse
     * is set AFTER the privilege check. */
    m.cpu.sr = 0x0000u; /* user mode */
    m.cpu.usp = INITIAL_SSP;
    m.cpu.ssp = INITIAL_SSP;
    m.cpu.pc = PROGRAM_BASE;
    CHECK(am_machine_step(&m) == AM_OK,
          "a user-mode RESET step returns AM_OK - the Privilege Violation completes");
    CHECK(m.cpu.pc == 0x00000280u, "pc came from vector 8, not from RESET's own effect");
    CHECK(m.cpu.reset_line == 0,
          "*** the pulse was NOT set: it is latched after the privilege check (U9), "
          "so a privilege failure leaves the cpu untouched");
    CHECK(m.memory.overlay == 0 && m.chipset.cia_a.ddra == 0x03u,
          "...and nothing reset the CIAs or the overlay either");
}

/* ------------------------------------------------------------------ */
/* 4. The tick derivations (ADR-0022 D4).                              */
/* ------------------------------------------------------------------ */

static void test_e_period_is_cck_over_five(void)
{
    am_machine_t m = {0};
    uint64_t cck_before;
    uint16_t counter_before;
    uint32_t e_periods;

    printf("test_e_period_is_cck_over_five\n");

    compose(&m);
    CHECK(am_machine_reset(&m) == AM_OK, "machine reset returns AM_OK");
    CHECK(m.timing.cck == RESET_END_CCK,
          "precondition: reset ends at CCK 20 (ADR-0015 Decision 9)");
    CHECK(bus_write8(&m, CIAA_REG(AM_CIA_REG_DDRA), 0x03u) == AM_OK,
          "overlay dismissed (the program's own step; irrelevant to the timers)");

    /* Continuous mode, E input, counter loaded from the latch by the
     * high-byte write while stopped (node0139), then started. */
    CHECK(bus_write8(&m, CIAA_REG(AM_CIA_REG_TALO), 0xFFu) == AM_OK
              && bus_write8(&m, CIAA_REG(AM_CIA_REG_TAHI), 0xFFu) == AM_OK
              && bus_write8(&m, CIAA_REG(AM_CIA_REG_CRA), AM_CIA_CR_START) == AM_OK,
          "CIA-A timer A: latch $FFFF, loaded while stopped, then START");

    CHECK(am_bus_settle(&m.bus, &m.memory) == AM_OK, "the machine catches up to its last granted cycle");
    cck_before = m.timing.cck;
    counter_before = r0561_exact(&m.chipset, 0u).ta.counter;

    CHECK(am_bus_elapse(&m.bus, 1000u, &m.memory) == AM_OK, "1,000 idle colour clocks elapse");
    e_periods = (uint32_t)((m.timing.cck / 5u) - (cck_before / 5u));
    CHECK(e_periods == 200u,
          "1,000 CCK is exactly 200 E periods - E = CPU clock/10 = 2*CCK/10 = CCK/5 "
          "(node014D; F-CC1 reproduces the AHRM's own 709,379 Hz PAL figure exactly)");
    CHECK(r0561_exact(&m.chipset, 0u).ta.counter == (uint16_t)(counter_before - 200u),
          "*** timer A decremented exactly 200 times - once per E period and not "
          "once more");
    CHECK(r0561_exact(&m.chipset, 1u).ta.counter == 0x0000u,
          "CIA-B's timer A did not move: START is clear there (node0146), and the E "
          "feed reaches both instances but drives neither by itself");

    /*
     * Convention CC-3, made observable: the phase is derived STATELESSLY
     * from the master clock, fixed at cck % 5 == 0. The M68000 UM's own
     * "impossible to guarantee phase relationship of E to CLK" (F-CC2)
     * is the licence; this is a permanent reproducibility convention
     * with no discharge trigger.
     */
    while (m.timing.cck % 5u != 0u) {
        CHECK(am_bus_elapse(&m.bus, 1u, &m.memory) == AM_OK, "stepping to the E boundary");
    }
    counter_before = r0561_exact(&m.chipset, 0u).ta.counter;
    CHECK(am_bus_elapse(&m.bus, 1u, &m.memory) == AM_OK, "one CCK past the boundary");
    CHECK(r0561_exact(&m.chipset, 0u).ta.counter == counter_before, "no E fires at cck % 5 == 1");
    CHECK(am_bus_elapse(&m.bus, 3u, &m.memory) == AM_OK, "three more");
    CHECK(r0561_exact(&m.chipset, 0u).ta.counter == counter_before, "none at 2, 3 or 4 either");
    CHECK(am_bus_elapse(&m.bus, 1u, &m.memory) == AM_OK, "the fifth");
    CHECK(r0561_exact(&m.chipset, 0u).ta.counter == (uint16_t)(counter_before - 1u),
          "*** and the decrement lands exactly on cck % 5 == 0 - E phase 0 at reset, "
          "convention CC-3, derived from the master clock with nothing to reset");
}

static void test_tod_sources_are_the_beam(void)
{
    am_machine_t m = {0};
    uint32_t tod_a_before;
    uint32_t tod_b_before;
    uint32_t line_wraps = 0u;
    uint32_t frame_before;
    uint64_t last_wrap_cck = 0u;
    int line_length_is_pal_short = 1;
    unsigned i;

    printf("test_tod_sources_are_the_beam\n");

    compose(&m);
    CHECK(am_machine_reset(&m) == AM_OK, "machine reset returns AM_OK");
    CHECK(am_bus_settle(&m.bus, &m.memory) == AM_OK, "settled before the beam probes");
    CHECK(m.chipset.cia_a.tod == 0u && m.chipset.cia_b.tod == 0u,
          "both TOD counters start at zero, and both are RUNNING (inference I-1: "
          "node013C makes stopping a consequence of a time write, and none occurred)");

    /* Exactly three PAL lines' worth of colour clocks contains exactly
     * three line wraps, whatever hpos the walk starts on. */
    tod_b_before = m.chipset.cia_b.tod;
    for (i = 0u; i < 3u * AM_TIMING_LINE_CCK_SHORT; i++) {
        if (am_bus_elapse(&m.bus, 1u, &m.memory) != AM_OK) {
            break;
        }
        if (m.timing.hpos == 0u) {
            if (line_wraps > 0u
                    && m.timing.cck - last_wrap_cck != AM_TIMING_LINE_CCK_SHORT) {
                line_length_is_pal_short = 0;
            }
            last_wrap_cck = m.timing.cck;
            line_wraps++;
        }
    }
    CHECK(line_wraps == 3u, "three PAL lines' worth of CCK wrapped hpos exactly three times");
    CHECK(line_length_is_pal_short,
          "and consecutive wraps are 227 CCK apart - \"In PAL, they are all 227 long\"");
    CHECK(m.chipset.cia_b.tod - tod_b_before == line_wraps,
          "*** CIA-B's TOD advanced exactly once per HORIZONTAL LINE WRAP (F-CC3 "
          "limb 1, verified) - and by nothing else");
    CHECK(m.chipset.cia_a.tod == 0u,
          "*** while CIA-A's TOD has not moved at all: its source is the FRAME, not "
          "the line (convention CC-2 under H-9 limb 2)");

    /* One full PAL frame: exactly one frame wrap and 312 line wraps. */
    tod_a_before = m.chipset.cia_a.tod;
    tod_b_before = m.chipset.cia_b.tod;
    frame_before = m.timing.frame;
    CHECK(am_bus_elapse(&m.bus, AM_TIMING_CCK_PER_FRAME_PAL, &m.memory) == AM_OK,
          "one PAL frame of colour clocks elapses (70,824)");
    CHECK(m.timing.frame == frame_before + 1u, "exactly one frame wrapped");
    CHECK(m.chipset.cia_a.tod - tod_a_before == 1u,
          "*** CIA-A's TOD advanced exactly ONCE - VSync-locked at 50.08 Hz PAL, the "
          "OBSERVABLE consequence of convention CC-2 (a mains tick would be 50.00 Hz "
          "and the two drift apart over long runs)");
    CHECK(m.chipset.cia_b.tod - tod_b_before == AM_TIMING_LINES_PER_FRAME_PAL,
          "...and CIA-B's advanced 312 times in the same frame - one per line");
}

/* ------------------------------------------------------------------ */
/* 5. Determinism, now that the chipset memcmp covers two CIAs.        */
/* ------------------------------------------------------------------ */

static void test_two_machines_stay_state_identical(void)
{
    static am_machine_t a;
    static am_machine_t b;
    unsigned i;
    int steps_ok = 1;

    printf("test_two_machines_stay_state_identical\n");

    memset(&a, 0, sizeof(a));
    memset(&b, 0, sizeof(b));
    compose(&a);
    compose(&b);
    am_memory_storage_write16(&a.memory, PROGRAM_BASE, 0x4E71u);
    am_memory_storage_write16(&b.memory, PROGRAM_BASE, 0x4E71u);
    CHECK(am_machine_reset(&a) == AM_OK && am_machine_reset(&b) == AM_OK,
          "two independently composed machines reset");
    CHECK(machine_state_equal(&a, &b), "and are state-identical at the reset boundary");

    /* An identical program of CIA traffic plus NOP steps. */
    bus_write8(&a, CIAA_REG(AM_CIA_REG_DDRA), 0x03u);
    bus_write8(&b, CIAA_REG(AM_CIA_REG_DDRA), 0x03u);
    bus_write8(&a, CIAA_REG(AM_CIA_REG_TALO), 0x10u);
    bus_write8(&b, CIAA_REG(AM_CIA_REG_TALO), 0x10u);
    bus_write8(&a, CIAA_REG(AM_CIA_REG_TAHI), 0x00u);
    bus_write8(&b, CIAA_REG(AM_CIA_REG_TAHI), 0x00u);
    bus_write8(&a, CIAA_REG(AM_CIA_REG_CRA), AM_CIA_CR_START);
    bus_write8(&b, CIAA_REG(AM_CIA_REG_CRA), AM_CIA_CR_START);
    for (i = 0u; i < 500u; i++) {
        a.cpu.pc = PROGRAM_BASE;
        b.cpu.pc = PROGRAM_BASE;
        if (am_machine_step(&a) != AM_OK || am_machine_step(&b) != AM_OK) {
            steps_ok = 0;
            break;
        }
    }
    CHECK(steps_ok, "500 identical steps run on both machines");
    CHECK(r0561_exact(&a.chipset, 0u).icr_data != 0u,
          "the run really exercised the CIAs: timer A underflowed and raised ICR TA");
    CHECK(machine_state_equal(&a, &b),
          "*** the two machines are still STATE-IDENTICAL - the chipset memcmp now "
          "covers both 8520s, which is only legal because ADR-0022 D2 forbids any "
          "pointer inside am_chipset_t");
    CHECK(machine_wiring_is_sound(&a) && machine_wiring_is_sound(&b),
          "each machine's wiring still points only into itself");

    /* The negative control: proof that the comparison really covers the
     * new state, rather than passing because it cannot see it. */
    b.chipset.cia_a.sdr = (uint8_t)(b.chipset.cia_a.sdr ^ 0xFFu);
    CHECK(!machine_state_equal(&a, &b),
          "*** a one-byte divergence inside CIA-A is DETECTED - determinism coverage "
          "was inherited for free (ADR-0022 D2(c)), and this asserts it directly");
}

/* ------------------------------------------------------------------ */
/* 6. The bench posture, stated rather than defaulted (ADR-0022 D3).   */
/* ------------------------------------------------------------------ */

static void test_bench_memory_keeps_the_placeholder(void)
{
    static am_memory_t mem;
    static am_memory_t uninitialized;
    static am_chipset_t chipset;
    uint8_t byte_value = 0u;

    printf("test_bench_memory_keeps_the_placeholder\n");

    memset(&mem, 0, sizeof(mem));
    memset(&uninitialized, 0, sizeof(uninitialized));
    memset(&chipset, 0, sizeof(chipset));

    CHECK(am_memory_init(&mem) == AM_OK, "bench memory initializes");
    CHECK(mem.chipset == NULL,
          "*** am_memory_init leaves NO chipset attached - the bench posture is the "
          "zero-init value, stated rather than defaulted (ADR-0022 D3)");
    CHECK(am_memory_read8(&mem, 0x00BFE001u, &byte_value) == AM_OK && byte_value == 0x00u,
          "CIA-A PRA reads $00 on a bench memory - the DEVICE placeholder, exactly "
          "as before this release");
    CHECK(am_memory_read8(&mem, 0x00BFD000u, &byte_value) == AM_OK && byte_value == 0x00u,
          "CIA-B PRA reads $00 for the same reason");
    CHECK(am_memory_write8(&mem, 0x00BFE001u, 0xFFu) == AM_OK
              && am_memory_read8(&mem, 0x00BFE001u, &byte_value) == AM_OK
              && byte_value == 0x00u,
          "the write is ignored and nothing is stored (H-M3)");
    CHECK(mem.overlay == 0,
          "*** and a CIA-window write on a bench memory cannot touch the overlay - "
          "there is no chip to derive OVL from");

    CHECK(am_memory_attach_chipset(NULL, &chipset) == AM_ERROR_INVALID_ARGUMENT,
          "am_memory_attach_chipset(NULL, chipset) is rejected");
    CHECK(am_memory_attach_chipset(&mem, NULL) == AM_ERROR_INVALID_ARGUMENT,
          "attaching a NULL chipset is rejected - detaching is not an operation this "
          "model has, exactly as for the bus");
    CHECK(am_memory_attach_chipset(&uninitialized, &chipset) == AM_ERROR_NOT_INITIALIZED,
          "attaching to an uninitialized memory is rejected");
    CHECK(mem.chipset == NULL, "no rejected attach disturbed the wiring");

    CHECK(am_chipset_init(&chipset) == AM_OK, "a standalone chipset initializes");
    CHECK(am_memory_attach_chipset(&mem, &chipset) == AM_OK && mem.chipset == &chipset,
          "and attaches - the same attach pattern am_memory_attach_bus uses");
    CHECK(am_memory_read8(&mem, 0x00BFE001u, &byte_value) == AM_OK && byte_value == 0xFFu,
          "*** the very same address now reads CIA-A's PRA - the TWO-BEHAVIOUR "
          "coverage obligation ADR-0022 records, both halves asserted");
}

static void test_chipset_owns_two_initialized_instances(void)
{
    static am_chipset_t chipset;
    static am_timing_t timing;

    printf("test_chipset_owns_two_initialized_instances\n");

    memset(&chipset, 0, sizeof(chipset));
    CHECK(am_chipset_init(&chipset) == AM_OK, "chipset initializes");
    CHECK(chipset.cia_a.initialized == 1 && chipset.cia_b.initialized == 1,
          "*** am_chipset_init initialized BOTH 8520 instances (ADR-0022 D2)");
    CHECK(chipset.cia_a.ta.latch == 0xFFFFu && chipset.cia_b.tb.latch == 0xFFFFu,
          "each at node0153's documented reset state - \"the timer latches to all ones\"");

    chipset.cia_a.sdr = 0x5Au;
    chipset.cia_b.tod = 0x123456u;
    CHECK(am_chipset_reset(&chipset) == AM_OK, "chipset reset returns AM_OK");
    CHECK(chipset.cia_a.sdr == 0x00u && chipset.cia_b.tod == 0u,
          "*** am_chipset_reset resets both instances (node0153 via am_cia_reset)");
    CHECK(chipset.initialized == 1, "and `initialized` survives reset, as it always has");

    CHECK(am_timing_init(&timing, AM_TIMING_STANDARD_PAL) == AM_OK, "a clock to tick against");
    CHECK(am_chipset_tick(NULL, &timing, NULL) == AM_ERROR_INVALID_ARGUMENT,
          "am_chipset_tick(NULL, timing) is still rejected");
    CHECK(am_chipset_tick(&chipset, NULL, NULL) == AM_ERROR_INVALID_ARGUMENT,
          "and a NULL clock is rejected too - the parameter R0352 parked is now READ");
    CHECK(am_chipset_tick(&chipset, &timing, NULL) == AM_OK,
          "*** a tick on a live chipset returns AM_OK - the tick path may add NO new "
          "failure mode (design Sec 3's infallibility rule: enter_one_cck advances "
          "the clock BEFORE the chipset sees the CCK, so a failure would lose it)");
}

int main(void)
{
    printf("=== Aminds R0406 Custom Chipset - the 8520 pair wired into the machine ===\n\n");

    test_attached_window_probes();
    test_ovl_is_derived_from_cia_a();
    test_reset_instruction_routes_through_the_cias();
    test_reset_pulse_writer_discipline();
    test_e_period_is_cck_over_five();
    test_tod_sources_are_the_beam();
    test_two_machines_stay_state_identical();
    test_bench_memory_keeps_the_placeholder();
    test_chipset_owns_two_initialized_instances();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
