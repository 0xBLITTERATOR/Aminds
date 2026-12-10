/*
 * test_xd_units.c - R0570's bench suite: DF1-DF3 as machine profiles (ADR-0091, RATIFIED by Francesco 2026-11-24, "a: sì, ratifico
 * (Recommended)"; D-PBON (b) confirmed, "b: confermo la convenzione (Recommended)"; releases/R0570_External_Drives_Profile/specs/
 * external_drives_machine.txt section 12.5, 12.6, 8.4). Linked against aminds_machine_xd (AM_EXT_DRIVES, PUBLIC). R0462's drive harness is
 * reused by inclusion; its seed_rotation is NOT used here (it writes DF0's schedule behind the merged word's back), the units' own seed
 * below recomputes the word.
 *
 * THE ORACLE RULE (R0467's, ADR-0061 A1.5): every expected value is transcribed from a source sentence, from the ratified text, or from
 * arithmetic - never read back from the model under test.
 *
 *   (a) the profile and the wiring (ADR-0091 D2, D4.1-D4.2; spec 2, 3)
 *   (b) each drive's motor latch at its OWN select's fall (node018F Table 8-5; node01AA MTRXD-), its step, its deselected memory
 *   (c) the sense lines composed in the bus: none, one, two selected; the bench bus's $38/$3C (D4.4; ADR-0055 A2)
 *   (d) the identification over node01AB's 32-iteration sequence: $FFFF FFFF after node0111's inversion, $0000 0000 for an absent unit
 *   (e) reset and DRESB stop every drive (node018F "All drive motors turn off after system reset"; node01AA DRESB-)
 *   (f) the merged word: its invariant, its refusals, site A's loud path, no lost boundary (D4.7; spec 6, 12.6)
 *   (g) two drives selected: the deliver flag, twosel, writes not suppressed (D5; spec 7)
 *   (h) D-PBON (b): the declared convention and its consequences, the counter (D4.6; spec 5.5b, 12.5)
 *   (i) the hash: nothing added on the DF0 profile, the perturbation test, the unit fold (D7; spec 8)
 */
#include "../../../R0462_Drive_And_Medium/tests/host/drive_host_harness.h"
#include <stdlib.h>

#ifndef AM_EXT_DRIVES
#error "test_xd_units is the XD build's suite: link aminds_machine_xd (AM_EXT_DRIVES PUBLIC)"
#endif

#define CIAB_CRA   CIAB_REG(AM_CIA_REG_CRA)
#define CIAB_TALO  CIAB_REG(AM_CIA_REG_TALO)
#define CIAB_TAHI  CIAB_REG(AM_CIA_REG_TAHI)
#define SEL(u)     ((uint8_t)(0x08u << (u)))          /* SEL0*..SEL3* = PB3..PB6 (node0117, Table 8-5) */
#define PRB_SEL_ON(u)  ((uint8_t)(0x7Fu & (uint8_t)~SEL(u)))   /* unit u selected, MTRXD* low  */
#define PRB_SEL_OFF(u) ((uint8_t)(0xFFu & (uint8_t)~SEL(u)))   /* unit u selected, MTRXD* high */

static am_disk_medium_t g_media[4];   /* DF1-DF3's (g_medium, the harness's, is DF0's) */

/*
 * [R0561's rebase onto main, 2026-12-07 (ADR-0022 Amendment A1 D8 T1, RATIFIED 2026-11-15, "R0561: ratifico; Q1 a; Q2 a; Q3 b;
 * Q4 a"; releases/R0561_Lazy_CIA/docs/rebase_record.txt). Under A1 a chipset's CIAs AS STORED are exact only with the deferred E
 * ticks paid, and only the chipset's entries pay and re-arm. This suite reached a chipset's CIA-B directly at three places (group
 * (c)'s bench-bus DDRB/PRB writes with am_cia_write, group (g)'s ICR read with am_cia_read and its two reads of icr_data); they go
 * through am_chipset_cia_write / am_chipset_cia_read (O3 / O2) and the exact view, am_chipset_cia_exact (O8), now. The values were
 * not wrong on this suite's histories (no timer runs there, and FLAG is not a deferred bit), but A1's closed set admits no direct
 * access (tests/check_cia_lazy_structure.sh (a)). The assertions are unchanged. Amended where it lives (R0561's T1 practice).]
 */
static am_cia_t r0561_exact_b(const am_machine_t *m)
{
    am_cia_t e;

    memset(&e, 0, sizeof e);
    (void)am_chipset_cia_exact(&m->chipset, 1u, &e);
    return e;
}

static am_drive_t *unit_of(am_machine_t *m, unsigned u) { return (u == 0u) ? &m->drive : &m->ext[u - 1u]; }

/* the CIA port B as an output, everything deselected, the motor line high */
static void ports_out(am_machine_t *m)
{
    prb(m, 0xFFu);
    wr8(m, CIAB_DDRB, 0xFFu);
    prb(m, 0xFFu);
    (void)elapse(m, 8u);
}

/* Table 8-5's order: the motor line first, then the select's fall latches it */
static void unit_power(am_machine_t *m, unsigned u)
{
    ports_out(m);
    prb(m, 0x7Fu);
    (void)elapse(m, 8u);
    prb(m, PRB_SEL_ON(u));
    (void)elapse(m, 8u);
}

static uint64_t earliest(const am_machine_t *m)
{
    uint64_t e = am_drive_next_boundary_cck(&m->drive);
    unsigned u;
    for (u = 1u; u <= 3u; u++) {
        if (m->bus.ext[u - 1u] != NULL && am_drive_next_boundary_cck(m->bus.ext[u - 1u]) < e) {
            e = am_drive_next_boundary_cck(m->bus.ext[u - 1u]);
        }
    }
    return e;
}

/* ------------------------------------------------------------------ */
static void group_a_profile(void)
{
    am_machine_t *m = &g_machine;
    static const am_machine_profile_t four = { AM_TIMING_STANDARD_PAL, 4u };
    unsigned u;

    printf("(a) the profile and the wiring (ADR-0091 D2, D4.1-D4.2)\n");
    CHECK(am_machine_profile_a500_pal.ext_drives == 0u && am_machine_profile_a500_pal_df1.ext_drives == 1u
              && am_machine_profile_a500_pal_df1_df2.ext_drives == 2u && am_machine_profile_a500_pal_df1_df3.ext_drives == 3u
              && am_machine_profile_a500_ntsc.ext_drives == 0u,
          "*** the four PAL objects carry 0, 1, 2, 3 external drives and NTSC 0 (his M3 a; D2.2)");
    CHECK(am_machine_profile_a500_pal_df1.video_standard == AM_TIMING_STANDARD_PAL
              && am_machine_profile_a500_pal_df1_df2.video_standard == AM_TIMING_STANDARD_PAL
              && am_machine_profile_a500_pal_df1_df3.video_standard == AM_TIMING_STANDARD_PAL,
          "each external-drive object is PAL");

    memset(m, 0, sizeof *m);
    CHECK(am_machine_init_with_profile(m, &four) == AM_ERROR_INVALID_ARGUMENT && m->initialized == 0
              && m->cpu.initialized == 0 && m->memory.initialized == 0 && m->bus.initialized == 0,
          "*** a profile with ext_drives 4 is REFUSED before the machine is touched (spec 2.3): no component initialised");

    CHECK(compose(m, &am_machine_profile_a500_pal), "the DF0 profile composes");
    CHECK(m->bus.ext[0] == NULL && m->bus.ext[1] == NULL && m->bus.ext[2] == NULL && m->bus.drive == &m->drive,
          "on the DF0 profile no external drive is wired; DF0 is");
    CHECK(m->bus.drv_next == UINT64_MAX && m->bus.twosel == 0u && m->bus.pbon_sel3 == 0u,
          "the merged word is UINT64_MAX with every motor off; both counters are zero");
    for (u = 1u; u <= 3u; u++) {
        const am_drive_t *e = &m->ext[u - 1u];
        CHECK(e->sel_pin == (uint8_t)(0x08u << u) && e->external == 1u && e->unit == u
                  && e->prev_pins == (uint8_t)(0x87u | (0x08u << u)) && e->trk_len == AM_DRIVE_TRACK_WORDS_PAL
                  && e->motor == 0u && e->chng == 1u && e->medium == NULL && e->next_boundary_cck == UINT64_MAX,
              "*** every unit is initialised whether or not it is attached: its own select bit ($10/$20/$40), external, its unit number, "
              "its pins at the reset level $87 | select, power-up posture (spec 3.2, 4.1)");
    }
    CHECK(m->drive.sel_pin == 0x08u && m->drive.external == 0u && m->drive.unit == 0u && m->drive.prev_pins == 0x8Fu,
          "DF0 keeps SEL0* ($08), is not external, unit 0, its pins $8F as before");

    CHECK(compose(m, &am_machine_profile_a500_pal_df1), "the DF1 profile composes");
    CHECK(m->bus.ext[0] == &m->ext[0] && m->bus.ext[1] == NULL && m->bus.ext[2] == NULL, "DF1 alone is wired");
    CHECK(compose(m, &am_machine_profile_a500_pal_df1_df2), "the DF1-DF2 profile composes");
    CHECK(m->bus.ext[0] == &m->ext[0] && m->bus.ext[1] == &m->ext[1] && m->bus.ext[2] == NULL, "DF1 and DF2 are wired, consecutive from DF1");
    CHECK(compose(m, &am_machine_profile_a500_pal_df1_df3), "the DF1-DF3 profile composes");
    CHECK(m->bus.ext[0] == &m->ext[0] && m->bus.ext[1] == &m->ext[1] && m->bus.ext[2] == &m->ext[2]
              && m->profile == &am_machine_profile_a500_pal_df1_df3,
          "DF1-DF3 are wired; the machine records the profile object");
    CHECK(am_machine_disk_insert_unit(m, 4u, &g_media[1]) == AM_ERROR_INVALID_ARGUMENT, "unit 4 does not exist");
    CHECK(compose(m, &am_machine_profile_a500_pal_df1), "the DF1 profile again");
    CHECK(am_machine_disk_insert_unit(m, 2u, &g_media[2]) == AM_ERROR_INVALID_ARGUMENT
              && am_machine_disk_eject_unit(m, 3u) == AM_ERROR_INVALID_ARGUMENT && am_machine_medium_id_unit(m, 2u) == 0u,
          "*** a unit above the profile's ext_drives is AM_ERROR_INVALID_ARGUMENT (medium_id: 0) (spec 9.1)");
}

/* ------------------------------------------------------------------ */
static void group_b_mechanism(void)
{
    am_machine_t *m = &g_machine;

    printf("(b) each drive latches MTRXD* at its OWN select's fall (Table 8-5: \"Each drive will latch the motor signal at the time its "
           "select signal turns on\")\n");
    CHECK(compose(m, &am_machine_profile_a500_pal_df1_df3), "a DF1-DF3 machine");
    ports_out(m);
    prb(m, 0x7Fu);                    /* MTRXD* low, nothing selected */
    (void)elapse(m, 8u);
    CHECK(m->drive.motor == 0u && m->ext[0].motor == 0u && m->ext[1].motor == 0u && m->ext[2].motor == 0u,
          "pulling MTRXD* low with nothing selected turns no motor on");
    prb(m, PRB_SEL_ON(1u));
    (void)elapse(m, 8u);
    CHECK(m->ext[0].motor == 1u && m->drive.motor == 0u && m->ext[1].motor == 0u && m->ext[2].motor == 0u,
          "*** SEL1* falling with MTRXD* low turns DF1's motor on, and ONLY DF1's");
    CHECK(m->ext[0].next_boundary_cck != UINT64_MAX && m->bus.drv_next == m->ext[0].next_boundary_cck,
          "DF1 is armed and the merged word follows it (the minimum of the attached drives' boundaries)");
    prb(m, 0x7Fu);
    (void)elapse(m, 8u);
    CHECK(m->ext[0].motor == 1u, "*** deselected, DF1 REMEMBERS its motor (Table 8-5: \"The drive will 'remember' the state of its motor\")");
    /* [R0584 (ADR-0061 A4, C-DM11', RATIFIED 2026-12-10): the latch takes ON if MTRXD* was low in the PREVIOUS pin state OR is low in the new one. This
     * step used to select DF2 straight after the 0x7F above, i.e. with MTRXD* low in the previous state and high in the new one - which C-DM11' latches ON
     * (Crazy Cars II's pair). The premise of the assertion below is "high before, high after: off", so the previous state is made all-high first; the
     * assertion is unchanged. Amended where it lives. Was: no prb(m, 0xFFu) here.] */
    prb(m, 0xFFu);
    (void)elapse(m, 8u);
    prb(m, PRB_SEL_OFF(2u));
    (void)elapse(m, 8u);
    prb(m, PRB_SEL_ON(2u));          /* MTRXD* low while DF2 is ALREADY selected */
    (void)elapse(m, 8u);
    CHECK(m->ext[1].motor == 0u && m->ext[0].motor == 1u,
          "*** MTRXD* moving low while DF2 is already selected does nothing: only the fall of DF2's own select clocks its latch");
    prb(m, 0xFFu);
    (void)elapse(m, 8u);
    prb(m, PRB_SEL_ON(3u));
    (void)elapse(m, 8u);
    CHECK(m->ext[2].motor == 1u && m->ext[0].motor == 1u && m->ext[1].motor == 0u && m->drive.motor == 0u,
          "SEL3* falling with MTRXD* low turns DF3's on; DF1 still remembers its own");
    prb(m, 0xFFu);
    (void)elapse(m, 8u);
    prb(m, PRB_SEL_OFF(1u));          /* SEL1* falls with MTRXD* high */
    (void)elapse(m, 8u);
    CHECK(m->ext[0].motor == 0u && m->ext[0].next_boundary_cck == UINT64_MAX && m->ext[2].motor == 1u,
          "*** SEL1* falling with MTRXD* HIGH turns DF1 off and disarms it (I-1); DF3 keeps spinning");

    /* the step, judged on the unit's own select (C-DM3 per unit) */
    prb(m, 0xFFu);
    (void)elapse(m, 8u);
    prb(m, (uint8_t)(PRB_SEL_OFF(1u) & 0xFDu));   /* DF1 selected, DIREC low (inward), STEP high */
    (void)elapse(m, 6u);
    prb(m, (uint8_t)(PRB_SEL_OFF(1u) & 0xFCu));   /* STEP low */
    (void)elapse(m, 6u);
    prb(m, (uint8_t)(PRB_SEL_OFF(1u) & 0xFDu));
    (void)elapse(m, 6u);
    CHECK(m->ext[0].cyl == 1u && m->drive.cyl == 0u && m->ext[1].cyl == 0u && m->ext[2].cyl == 0u,
          "*** a step pulse with SEL1* low steps DF1 alone: \"a quick pulse\" on DSKSTEP* moves the SELECTED drive's head (Table 8-5)");
}

/* ------------------------------------------------------------------ */
static unsigned sense_now(am_machine_t *m) { return sense(m); }

static void group_c_sense(void)
{
    am_machine_t *m = &g_machine;

    printf("(c) the sense lines composed in the bus (ADR-0091 D4.4, ADR-0055 A2): the AND of the selected attached drives\n");
    CHECK(compose(m, &am_machine_profile_a500_pal_df1_df3), "a DF1-DF3 machine, every drive empty, motor off, at cylinder 0");
    ports_out(m);
    CHECK(sense_now(m) == 0x0Fu, "*** nothing selected: PA5..PA2 = 1111, every line at its pull-up (node01A9; ADR-0055 D2's row 2)");
    prb(m, PRB_SEL_OFF(1u));
    (void)elapse(m, 8u);
    CHECK(sense_now(m) == 0x02u,
          "*** DF1 alone selected, motor off, empty, at cylinder 0: RDY* LOW (the identification, $FFFF FFFF after node0111's inversion "
          "[INF]), TK0* low, CHNG* low (set at power-up, node01AA), WPRO* high - PA5..PA2 = 0010");
    prb(m, PRB_SEL_OFF(0u));
    (void)elapse(m, 8u);
    CHECK(sense_now(m) == 0x0Au, "DF0 alone selected: its own answer, RDY* high with the motor off (C-DK2 unchanged) - 1010");
    prb(m, (uint8_t)(0xFFu & (uint8_t)~(SEL(0u) | SEL(1u))));
    (void)elapse(m, 8u);
    CHECK(sense_now(m) == 0x02u, "*** DF0 and DF1 selected together: the AND of 1010 and 0010 = 0010 [INF: two open collectors on one line]");
    prb(m, PRB_SEL_OFF(3u));
    (void)elapse(m, 8u);
    CHECK(sense_now(m) == 0x02u, "DF3 alone: the same identification answer on SEL3*");

    CHECK(compose(m, &am_machine_profile_a500_pal_df1), "a DF1 machine");
    ports_out(m);
    prb(m, PRB_SEL_OFF(2u));
    (void)elapse(m, 8u);
    CHECK(sense_now(m) == 0x0Fu, "*** SEL2* low on a DF1 profile selects NOTHING: DF2 is not attached, the lines stay at their pull-ups");
    CHECK(compose(m, &am_machine_profile_a500_pal), "the DF0 profile");
    ports_out(m);
    prb(m, PRB_SEL_OFF(1u));
    (void)elapse(m, 8u);
    CHECK(sense_now(m) == 0x0Fu, "on the DF0 profile SEL1* selects nothing (ADR-0055 D1 (i) for the reference profile)");
    prb(m, PRB_SEL_OFF(0u));
    (void)elapse(m, 8u);
    CHECK(sense_now(m) == 0x0Au, "and SEL0* selects DF0 exactly as before");

    {   /* the bench bus: no drive attached - ADR-0055 D2's two rows, the select applied by the bus now */
        static am_timing_t clk;
        static am_chipset_t chip;
        static am_bus_t bench;
        CHECK(am_timing_init(&clk, AM_TIMING_STANDARD_PAL) == AM_OK && am_chipset_init(&chip) == AM_OK && am_bus_init(&bench, &clk, &chip) == AM_OK,
              "a bench bus with no drive");
        CHECK(am_bus_drive_sense_bits(&bench) == 0x3Cu, "*** the bench bus, SEL0* at its pull-up: $3C");
        (void)am_chipset_cia_write(&chip, 1u, AM_CIA_REG_DDRB, 0xFFu);
        (void)am_chipset_cia_write(&chip, 1u, AM_CIA_REG_PRB, 0xF7u);
        CHECK(am_bus_drive_sense_bits(&bench) == 0x38u, "*** the bench bus, SEL0* low: $38 (ADR-0055 D2's ratified row)");
        (void)am_chipset_cia_write(&chip, 1u, AM_CIA_REG_PRB, 0xEFu);
        CHECK(am_bus_drive_sense_bits(&bench) == 0x3Cu, "the bench bus, SEL1* low: $3C (no drive attached on it)");
        CHECK(am_bus_drive_sense_bits(NULL) == 0x38u, "a NULL bus: $38, the function's stated total answer");
        CHECK(am_bus_drive_pins_event(&bench) == AM_OK && bench.drv_next == UINT64_MAX, "the bench bus's pins event: AM_OK, nothing scheduled");
    }
}

/* ------------------------------------------------------------------ */
/* node01AB's sequence, verbatim in order: 1 MTRXD- low, 2 SELxB- low, 3 SELxB- high, 4 MTRXD- high, 5 SELxB- low, 6 SELxB- high; then
 * 32 x (7 SELxB- low, 8 read RDY, 9 SELxB- high), most significant bit first (node0111); node0111's inversion applied at the end */
static uint32_t identify(am_machine_t *m, unsigned u)
{
    uint32_t raw = 0u;
    unsigned i;

    prb(m, 0x7Fu); (void)elapse(m, 8u);
    prb(m, PRB_SEL_ON(u)); (void)elapse(m, 8u);
    prb(m, 0x7Fu); (void)elapse(m, 8u);
    prb(m, 0xFFu); (void)elapse(m, 8u);
    prb(m, PRB_SEL_OFF(u)); (void)elapse(m, 8u);
    prb(m, 0xFFu); (void)elapse(m, 8u);
    for (i = 0u; i < 32u; i++) {
        prb(m, PRB_SEL_OFF(u));
        (void)elapse(m, 8u);
        raw = (raw << 1) | ((rd8(m, CIAA_PRA) & 0x20u) ? 1u : 0u);   /* PA5 = RDY* */
        prb(m, 0xFFu);
        (void)elapse(m, 8u);
    }
    return ~raw;   /* "The serial input data is active low and must therefore be inverted" (node0111) */
}

static void group_d_identification(void)
{
    am_machine_t *m = &g_machine;
    unsigned u;

    printf("(d) the identification, node01AB's 32 iterations, node0111's inversion (ADR-0091 D4.3 [INF], Context 3)\n");
    CHECK(compose(m, &am_machine_profile_a500_pal_df1_df3), "a DF1-DF3 machine");
    ports_out(m);
    for (u = 1u; u <= 3u; u++) {
        uint32_t id = identify(m, u);
        CHECK(id == 0xFFFFFFFFu, "*** an attached external drive identifies as $FFFF FFFF, \"Amiga standard\" (node0111's table)");
        CHECK(unit_of(m, u)->motor == 0u, "and the sequence leaves its motor latch off (step 5 latched MTRXD* high)");
    }
    CHECK(compose(m, &am_machine_profile_a500_pal_df1), "a DF1 machine");
    ports_out(m);
    CHECK(identify(m, 1u) == 0xFFFFFFFFu, "DF1 identifies as $FFFF FFFF");
    CHECK(identify(m, 2u) == 0x00000000u && identify(m, 3u) == 0x00000000u,
          "*** the unattached lines decode as $0000 0000, \"no drive present\": RDY* at its pull-up on all 32 iterations");
    CHECK(compose(m, &am_machine_profile_a500_pal), "the DF0 profile");
    ports_out(m);
    CHECK(identify(m, 1u) == 0u && identify(m, 2u) == 0u && identify(m, 3u) == 0u,
          "on the DF0 profile every external line decodes as no drive present - the run byte-identical to today's (ADR-0055 D2's B-1)");
    CHECK(identify(m, 0u) == 0u, "DF0 presents RDY* high with the motor off (C-DK2, unchanged): $0000 0000");
}

/* ------------------------------------------------------------------ */
static void group_e_resets(void)
{
    am_machine_t *m = &g_machine;
    unsigned u;
    int all;

    printf("(e) reset and DRESB stop every drive (Table 8-5: \"All drive motors turn off after system reset\"; node01AA DRESB-)\n");
    CHECK(compose(m, &am_machine_profile_a500_pal_df1_df3), "a DF1-DF3 machine");
    for (u = 0u; u <= 3u; u++) {
        unit_power(m, u);
    }
    all = 1;
    for (u = 0u; u <= 3u; u++) { if (unit_of(m, u)->motor != 1u) all = 0; }
    CHECK(all, "precondition: all four motors on");
    CHECK(am_machine_reset(m) == AM_OK, "am_machine_reset");
    all = 1;
    for (u = 0u; u <= 3u; u++) {
        const am_drive_t *d = unit_of(m, u);
        if (d->motor != 0u || d->next_boundary_cck != UINT64_MAX || d->prev_pins != (uint8_t)(0x87u | (0x08u << u))) all = 0;
    }
    CHECK(all && m->bus.drv_next == UINT64_MAX,
          "*** am_machine_reset: every motor off, every schedule disarmed, every unit's pins at its reset level, the merged word UINT64_MAX");

    for (u = 0u; u <= 3u; u++) {
        unit_power(m, u);
    }
    CHECK(m->bus.drv_next != UINT64_MAX, "precondition: the four spin again and the merged word is armed");
    wr8(m, CIAA_DDRA, 0x03u);            /* the overlay lifted as Kickstart lifts it (ADR-0022 D6), so $000100 reads chip RAM */
    wr8(m, CIAA_PRA, 0x00u);
    (void)am_memory_storage_write16(&m->memory, 0x00000100u, 0x4E70u);   /* RESET */
    m->cpu.pc = 0x00000100u;
    CHECK(am_machine_step(m) == AM_OK, "the guest executes RESET");
    all = 1;
    for (u = 0u; u <= 3u; u++) {
        const am_drive_t *d = unit_of(m, u);
        if (d->motor != 0u || d->next_boundary_cck != UINT64_MAX || d->prev_pins != (uint8_t)(0x87u | (0x08u << u))) all = 0;
    }
    CHECK(all && m->bus.drv_next == UINT64_MAX,
          "*** the RESET instruction: DRESB stops every drive's motor, the CIA reset raises every select (site B tells every drive), the "
          "merged word UINT64_MAX");

    /* the bus's DRESB entry ends with the recompute (12.6's third mutant): no site-B event follows it here */
    for (u = 1u; u <= 3u; u++) {
        unit_power(m, u);
    }
    CHECK(m->bus.drv_next != UINT64_MAX && m->bus.drv_next == earliest(m), "precondition: DF1-DF3 spin, the merged word their earliest");
    CHECK(am_bus_drive_units_dresb(&m->bus, m->timing.cck) == AM_OK, "am_bus_drive_units_dresb alone");
    CHECK(m->ext[0].motor == 0u && m->ext[1].motor == 0u && m->ext[2].motor == 0u && m->bus.drv_next == UINT64_MAX,
          "*** after DRESB of the units, with no pins event behind it, the merged word is UINT64_MAX: the recompute is DRESB's own (D4.7)");
    for (u = 1u; u <= 3u; u++) {
        unit_power(m, u);
    }
    CHECK(am_bus_drive_units_reset(&m->bus) == AM_OK && m->bus.drv_next == UINT64_MAX,
          "and after the units' reset alone the merged word is UINT64_MAX too");
}

/* ------------------------------------------------------------------ */
static void group_f_merged_word(void)
{
    am_machine_t *m = &g_machine;
    uint64_t t0;
    uint16_t w0;
    uint16_t w1;
    am_status_t st;

    printf("(f) the merged word: the minimum at every event, no lost boundary, every refusal loud (ADR-0091 D4.7; spec 6, 12.6)\n");
    CHECK(compose(m, &am_machine_profile_a500_pal_df1), "a DF1 machine");
    unit_power(m, 1u);
    CHECK(m->bus.drv_next == m->ext[0].next_boundary_cck && m->bus.drv_next == earliest(m),
          "*** right after the PRB write that armed DF1, the merged word is DF1's boundary: the pins event recomputes it");
    w1 = m->ext[0].word;
    t0 = m->timing.cck;
    (void)elapse(m, 3u * AM_DRIVE_WORD_CCK + 5u);
    CHECK((uint16_t)(m->ext[0].word - w1) >= 3u,
          "*** with no further event, DF1's boundaries are served (its word advances by at least 3 in 3 x 112 + 5 colour clocks): no lost "
          "boundary (12.6, the recompute after a pins event)");
    CHECK(m->bus.drv_next == m->ext[0].next_boundary_cck && m->ext[0].next_boundary_cck > m->timing.cck,
          "after each match the word is recomputed to DF1's next boundary");
    unit_power(m, 0u);              /* DF0 spins too, at another phase */
    CHECK(m->bus.drv_next == earliest(m) && m->ext[0].motor == 1u && m->drive.motor == 1u,
          "DF0 and DF1 spin: the merged word is the earlier of the two");
    w0 = m->drive.word;
    w1 = m->ext[0].word;
    t0 = m->timing.cck;
    (void)elapse(m, 10u * AM_DRIVE_WORD_CCK);
    CHECK((uint16_t)(m->drive.word - w0) == 10u && (uint16_t)(m->ext[0].word - w1) == 10u,
          "*** over 10 x 112 colour clocks each drive's word advances by exactly 10: both schedules are served from the one word");
    (void)t0;

    /* insert and eject propagate the recompute's refusal */
    seed_medium(&g_media[1]);
    m->ext[0].next_boundary_cck = m->timing.cck - 5u;   /* a stale schedule, injected */
    CHECK(am_machine_disk_insert_unit(m, 1u, &g_media[1]) == AM_ERROR_NOT_INITIALIZED,
          "*** an insert with a stale drive schedule REFUSES (AM_ERROR_NOT_INITIALIZED): the recompute after an insert, propagated (12.6)");
    CHECK(am_machine_disk_eject_unit(m, 1u) == AM_ERROR_NOT_INITIALIZED,
          "and so does an eject (the recompute after an eject)");
    m->ext[0].next_boundary_cck = m->timing.cck + 7u;
    CHECK(am_bus_drive_recompute(&m->bus) == AM_OK && m->bus.drv_next == earliest(m), "the schedule repaired, the recompute passes");

    /* the match refuses a stale drive */
    m->ext[0].next_boundary_cck = m->timing.cck - 3u;
    m->bus.drv_next = m->timing.cck + 2u;                /* a stale merged word: a match will come */
    if (m->drive.next_boundary_cck <= m->timing.cck + 2u) { m->drive.next_boundary_cck = m->timing.cck + 50u; }
    st = am_bus_elapse(&m->bus, 2u, &m->memory);
    CHECK(st == AM_ERROR_NOT_INITIALIZED,
          "*** a match that finds an attached drive whose boundary is BELOW the clock refuses, out of enter_one_cck, as the drive's own "
          "refusal (I-1) does (D4.7)");

    /* site A's loud path (review B2-1) */
    CHECK(compose(m, &am_machine_profile_a500_pal_df1), "a fresh DF1 machine");
    unit_power(m, 1u);
    m->ext[0].next_boundary_cck = m->timing.cck - 1u;   /* stale */
    prb(m, PRB_SEL_ON(1u));                              /* a CIA-B PRB write: hook site A, whose status memory discards */
    CHECK(m->bus.drv_next == m->timing.cck + 1u,
          "*** site A: the recompute refused, and the pins event set the merged word to the NEXT colour clock (its status is discarded "
          "by memory, so the refusal must be made loud another way)");
    st = am_bus_elapse(&m->bus, 1u, &m->memory);
    CHECK(st == AM_ERROR_NOT_INITIALIZED,
          "*** and the refusal SURFACES from enter_one_cck within one colour clock (12.6, review B2-1)");
}

/* ------------------------------------------------------------------ */
static void group_g_two_selected(void)
{
    am_machine_t *m = &g_machine;
    uint32_t t0;
    uint16_t w1;
    unsigned k;

    printf("(g) two drives selected: the lowest-numbered serving drive delivers, twosel, writes not suppressed (ADR-0091 D5; spec 7)\n");

    /* the drive's entry: deliver 0 suppresses the read word and the index, nothing else */
    seed_medium(&g_media[1]);
    CHECK(compose(m, &am_machine_profile_a500_pal_df1), "a DF1 machine");
    CHECK(am_machine_disk_insert_unit(m, 1u, &g_media[1]) == AM_OK, "a diskette in DF1");
    unit_power(m, 1u);
    (void)elapse(m, 2u * AM_DRIVE_WORD_CCK);
    {
        am_drive_t *d = &m->ext[0];
        uint64_t now;
        uint16_t dat;
        d->word = 0u;                                    /* the index word */
        now = d->next_boundary_cck;
        /* bounded: a boundary is at most 112 colour clocks away while the drive spins (a test-authoring fix at Gate 3: this loop was
         * unbounded, and mutant M15, which never arms DF1, hung it until the runner's timeout) */
        CHECK(d->motor == 1u && now != UINT64_MAX && now <= m->timing.cck + AM_DRIVE_WORD_CCK, "precondition: DF1 spins, its next boundary within one word");
        if (now == UINT64_MAX || now > m->timing.cck + AM_DRIVE_WORD_CCK) { now = m->timing.cck + 1u; d->next_boundary_cck = now; d->motor = 1u; }
        while (m->timing.cck + 1u < now) { (void)elapse(m, 1u); }
        m->bus.drv_next = UINT64_MAX;                    /* this boundary is called by hand below, not by the bus */
        m->chipset.dsk_dat = 0x1234u; dat = m->chipset.dsk_dat;
        (void)am_chipset_cia_read(&m->chipset, 1u, AM_CIA_REG_ICR, &(uint8_t){0});   /* FLAG cleared */
        CHECK(am_drive_word_boundary_ex(d, &m->chipset, now, 0, -1) == AM_OK, "a serving DF1 boundary entered with deliver 0");
        CHECK(m->chipset.dsk_dat == dat && (r0561_exact_b(m).icr_data & AM_CIA_ICR_FLAG) == 0u && d->word == 1u
                  && d->next_boundary_cck == now + AM_DRIVE_WORD_CCK,
              "*** deliver 0: no word reaches the data register, no index pulse reaches FLAG - and the rotation still advances");
        now = d->next_boundary_cck;
        d->word = 0u;
        CHECK(am_drive_word_boundary_ex(d, &m->chipset, now, 1, -1) == AM_OK, "the same with deliver 1");
        CHECK(m->chipset.dsk_dat == d->trk[0] && (r0561_exact_b(m).icr_data & AM_CIA_ICR_FLAG) != 0u,
              "*** deliver 1: the word under the head reaches the data register and word 0's index pulse reaches FLAG");
        (void)am_bus_drive_recompute(&m->bus);
    }

    /* the bus decides: DF0 and DF1 both serving - DF0 delivers, DF1 counts */
    seed_medium(&g_medium);
    CHECK(compose(m, &am_machine_profile_a500_pal_df1), "a fresh DF1 machine");
    CHECK(am_machine_disk_insert_unit(m, 0u, &g_medium) == AM_OK && am_machine_disk_insert_unit(m, 1u, &g_media[1]) == AM_OK,
          "diskettes in DF0 and DF1");
    unit_power(m, 0u);
    unit_power(m, 1u);                                   /* DF1 on, DF0 remembers its motor, DF0 now deselected */
    t0 = m->bus.twosel;
    (void)elapse(m, 5u * AM_DRIVE_WORD_CCK);
    CHECK(m->bus.twosel == t0, "*** DF0 spinning but DESELECTED is not serving: DF1 alone delivers, twosel does not move (review C2-3)");
    prb(m, (uint8_t)(0x7Fu & (uint8_t)~(SEL(0u) | SEL(1u))));   /* both selected, MTRXD* low */
    (void)elapse(m, 8u);
    w1 = m->ext[0].word;
    t0 = m->bus.twosel;
    (void)elapse(m, 7u * AM_DRIVE_WORD_CCK);
    CHECK((uint32_t)(m->bus.twosel - t0) == (uint32_t)(uint16_t)(m->ext[0].word - w1) && m->bus.twosel - t0 == 7u,
          "*** DF0 and DF1 both serving: every one of DF1's 7 boundaries is entered with deliver 0 and counted in twosel (M4 a's "
          "convention: the lowest-numbered serving drive delivers)");
    /* writes are not suppressed: every serving drive stores the presented word (node01AA "Data is written only to selected drives") */
    for (k = 0u; k < 64u; k++) { (void)am_memory_storage_write16(&m->memory, READ_BUFFER + 2u * k, (uint16_t)(0x4489u ^ k)); }
    arm_dma(m, READ_BUFFER, 64u, 1);
    (void)elapse(m, 30u * AM_DRIVE_WORD_CCK);
    CHECK(m->drive.trk_dirty == 1u && m->ext[0].trk_dirty == 1u && m->drive.last_write_cck != 0u && m->ext[0].last_write_cck != 0u,
          "*** a write with both serving is stored by BOTH drives: suppression is about reads alone");
    m->bus.twosel = UINT32_MAX - 1u;
    (void)elapse(m, 3u * AM_DRIVE_WORD_CCK);
    CHECK(m->bus.twosel == UINT32_MAX, "twosel SATURATES at UINT32_MAX (as bad_sectors does; review N-7)");
}

/* ------------------------------------------------------------------ */
/* CIA-B timer A on PB6 = SEL3*, one-shot toggle: a TAHI write loads AND starts it (node0137), which sets the toggle HIGH (node0136); at the
 * underflow the toggle flips LOW and the one-shot stops, so PB6 stays low while PBON stays set (node0135: "overrides the DDRB control bit") */
static void pbon_arm(am_machine_t *m)
{
    wr8(m, CIAB_TALO, 0x01u);
    wr8(m, CIAB_CRA, (uint8_t)(AM_CIA_CR_PBON | AM_CIA_CR_OUTMODE | AM_CIA_CR_RUNMODE));
}
static int sel3_live_low(am_machine_t *m) { return (am_chipset_disk_drive_pins(&m->chipset) & 0x40u) == 0u; }
static void pbon_rise_then_fall(am_machine_t *m, int wait_fall)
{
    unsigned n = 0u;
    wr8(m, CIAB_TAHI, 0x00u);      /* load and start: the toggle HIGH, PB6 HIGH - a timer-made rise */
    while (wait_fall && !sel3_live_low(m) && n < 400u) { (void)elapse(m, 1u); n++; }
}

static void group_h_pbon(void)
{
    am_machine_t *m = &g_machine;
    uint16_t first_run;
    unsigned n;

    printf("(h) D-PBON (b): a SEL3* edge made by CIA-B timer A alone is not a drive event; DF3 reads its select live at its boundaries "
           "(ADR-0091 D4.6; spec 5.5b)\n");

    /* consequence (1): the fall's latch is late - taken at the next PRB write, only if the stored select is high and the live select low */
    CHECK(compose(m, &am_machine_profile_a500_pal_df1_df3), "a DF1-DF3 machine");
    ports_out(m);
    prb(m, 0x7Fu);                          /* MTRXD* low; DF3's stored select HIGH */
    (void)elapse(m, 8u);
    pbon_arm(m);
    pbon_rise_then_fall(m, 1);
    CHECK(sel3_live_low(m) && (m->ext[2].prev_pins & 0x40u) != 0u,
          "precondition: timer A has driven SEL3* LOW with no PRB write, and DF3's stored select still reads high");
    CHECK(m->ext[2].motor == 0u, "*** the timer-made fall latched NOTHING: it is not a drive event (the convention [CONV])");
    prb(m, 0x7Fu);                          /* the next PRB write: MTRXD* low, the stored select high, the live select low */
    (void)elapse(m, 8u);
    CHECK(m->ext[2].motor == 1u,
          "*** consequence (1): the fall is latched LATE, at the next PRB write, on MTRXD* as it is then (low: the motor on)");

    /* consequence (1): lost at a RESET */
    CHECK(compose(m, &am_machine_profile_a500_pal_df1_df3), "a fresh DF1-DF3 machine");
    ports_out(m);
    prb(m, 0x7Fu);
    (void)elapse(m, 8u);
    pbon_arm(m);
    pbon_rise_then_fall(m, 1);
    CHECK(sel3_live_low(m) && m->ext[2].motor == 0u, "precondition: a timer-made fall pending, DF3's motor off");
    wr8(m, CIAA_DDRA, 0x03u);
    wr8(m, CIAA_PRA, 0x00u);
    (void)am_memory_storage_write16(&m->memory, 0x00000100u, 0x4E70u);
    m->cpu.pc = 0x00000100u;
    CHECK(am_machine_step(m) == AM_OK, "the guest executes RESET (the CIA reset clears CRA: PBON off, SEL3* at its pull-up)");
    CHECK(m->ext[2].motor == 0u && !sel3_live_low(m), "*** consequence (1): a fall pending at a RESET is LOST - DF3's motor did not change");

    /* consequence (1): a fall following a timer-made rise is lost */
    CHECK(compose(m, &am_machine_profile_a500_pal_df1_df3), "a fresh DF1-DF3 machine");
    ports_out(m);
    prb(m, PRB_SEL_OFF(3u));                /* DF3 selected by a PRB write, MTRXD* high: its stored select LOW, motor off */
    (void)elapse(m, 8u);
    pbon_arm(m);
    pbon_rise_then_fall(m, 1);              /* a timer-made rise, then a timer-made fall */
    CHECK(sel3_live_low(m), "precondition: the timer raised SEL3* and lowered it again");
    prb(m, PRB_SEL_ON(3u));                 /* the next PRB write: MTRXD* low - stored low, live low: no edge */
    (void)elapse(m, 8u);
    CHECK(m->ext[2].motor == 0u, "*** consequence (1): a fall that follows a timer-made rise is LOST - DF3's motor unchanged");

    /* consequence (2): a timer-made rise during a write ends DF3's run at DF3's next boundary; a reselect makes a second run */
    seed_medium(&g_media[3]);
    CHECK(compose(m, &am_machine_profile_a500_pal_df1_df3), "a fresh DF1-DF3 machine");
    CHECK(am_machine_disk_insert_unit(m, 3u, &g_media[3]) == AM_OK, "a diskette in DF3");
    unit_power(m, 3u);
    (void)elapse(m, 2u * AM_DRIVE_WORD_CCK);
    for (n = 0u; n < 2000u; n++) { (void)am_memory_storage_write16(&m->memory, READ_BUFFER + 2u * n, (uint16_t)(0x2000u + n)); }
    arm_dma(m, READ_BUFFER, 2000u, 1);
    (void)elapse(m, 20u * AM_DRIVE_WORD_CCK);
    CHECK(m->ext[2].recording == 1u, "precondition: DF3, selected by PRB, has an open written run");
    first_run = m->ext[2].wspan_first;
    pbon_arm(m);
    wr8(m, CIAB_TAHI, 0x30u);               /* a long one-shot: the rise now, the fall about 0x3001 E periods later */
    CHECK(!sel3_live_low(m) && m->ext[2].recording == 1u,
          "*** the timer raised SEL3* and the run is NOT ended at the rise itself (no event)");
    (void)elapse(m, AM_DRIVE_WORD_CCK);
    CHECK(m->ext[2].recording == 0u && m->ext[2].trk_dirty == 0u,
          "*** consequence (2): the run ended at DF3's next word boundary (at most 111 colour clocks after the rise) and was decoded");
    {   /* the fall: the timer's own underflow, with the controller still writing */
        unsigned g = 0u;
        while (!sel3_live_low(m) && g < 0x3002u * 5u + 50u) { (void)elapse(m, 5u); g++; }
    }
    (void)elapse(m, 3u * AM_DRIVE_WORD_CCK);
    CHECK(sel3_live_low(m) && m->ext[2].recording == 1u && m->ext[2].wspan_first != first_run,
          "*** reselected by the timer inside the same write, DF3 opened a SECOND run at the word it resumed on: the gap is never decoded "
          "as written (review B2-2)");

    /* DF3's work gate follows a PBON-held SEL3* */
    CHECK(compose(m, &am_machine_profile_a500_pal_df1_df3), "a fresh DF1-DF3 machine");
    CHECK(am_machine_disk_insert_unit(m, 3u, &g_media[3]) == AM_OK, "a diskette in DF3");
    unit_power(m, 3u);
    prb(m, 0x7Fu);                          /* deselected by PRB: the stored select HIGH, the motor remembered on */
    (void)elapse(m, 2u * AM_DRIVE_WORD_CCK);
    for (n = 0u; n < 200u; n++) { (void)am_memory_storage_write16(&m->memory, READ_BUFFER + 2u * n, (uint16_t)(0x3000u + n)); }
    arm_dma(m, READ_BUFFER, 200u, 1);
    (void)elapse(m, 5u * AM_DRIVE_WORD_CCK);
    CHECK(m->ext[2].trk_dirty == 0u, "deselected (PRB and live), DF3 stores nothing");
    pbon_arm(m);
    pbon_rise_then_fall(m, 1);
    (void)elapse(m, 5u * AM_DRIVE_WORD_CCK);
    CHECK((m->ext[2].prev_pins & 0x40u) != 0u && sel3_live_low(m) && m->ext[2].trk_dirty == 1u && m->ext[2].recording == 1u,
          "*** with SEL3* held LOW by timer A, DF3's work gate opens on the live select (its stored select still says high): it stores");

    /* the counter */
    CHECK(compose(m, &am_machine_profile_a500_pal_df1_df3), "a fresh DF1-DF3 machine");
    wr8(m, CIAB_CRA, AM_CIA_CR_PBON);
    wr8(m, CIAB_CRA, (uint8_t)(AM_CIA_CR_PBON | AM_CIA_CR_OUTMODE));
    wr8(m, CIAB_CRA, 0x00u);
    CHECK(m->bus.pbon_sel3 == 2u, "*** pbon_sel3 counts every CIA-B CRA write with PBON set while DF3 is attached (2 of 3 writes)");
    wr8(m, CIAB_REG(AM_CIA_REG_CRB), AM_CIA_CR_PBON);
    wr8(m, 0x00BFE001u + ((uint32_t)AM_CIA_REG_CRA << 8), AM_CIA_CR_PBON);
    CHECK(m->bus.pbon_sel3 == 2u, "a CRB write (PB7's timer) and a CIA-A CRA write (the parallel port's PB6) do not count");
    m->bus.pbon_sel3 = UINT32_MAX - 1u;
    wr8(m, CIAB_CRA, AM_CIA_CR_PBON);
    wr8(m, CIAB_CRA, AM_CIA_CR_PBON);
    CHECK(m->bus.pbon_sel3 == UINT32_MAX, "pbon_sel3 SATURATES at UINT32_MAX");
    CHECK(compose(m, &am_machine_profile_a500_pal_df1_df2), "a DF1-DF2 machine (no DF3)");
    wr8(m, CIAB_CRA, AM_CIA_CR_PBON);
    CHECK(m->bus.pbon_sel3 == 0u, "*** without DF3 attached the counter does not move");
}

/* ------------------------------------------------------------------ */
/* the hash after one line, of a machine composed and perturbed by `perturb` (ADR-0069 D10's harness shape: attach, advance, barriers) */
static am_line_t g_line;
static uint64_t g_last_hash;
static void on_bar(void *ctx, uint32_t f, uint16_t v, uint64_t s, uint64_t h) { (void)ctx; (void)f; (void)v; (void)s; g_last_hash = h; }
static uint64_t hash_after(const am_machine_profile_t *p, void (*perturb)(am_machine_t *, int), int k, int *ok)
{
    am_machine_t *m = &g_machine;
    *ok = compose(m, p);
    if (perturb) { perturb(m, k); }
    memset(&g_line, 0, sizeof g_line);
    g_line.on_barrier = on_bar;
    g_last_hash = 0u;
    if (am_line_attach(m, &g_line) != AM_OK) { *ok = 0; return 0u; }
    if (am_machine_line_advance(m, &g_line) != AM_OK || am_machine_line_barriers(m, &g_line) != AM_OK) { *ok = 0; }
    (void)am_line_detach(m, &g_line);
    return g_last_hash;
}
#define N_PERTURB 27
static void perturb_one(am_machine_t *m, int k)
{
    am_drive_t *e = &m->ext[0];
    switch (k) {
    case 0: e->cyl = 9u; break;
    case 1: e->side = 1u; break;
    case 2: e->motor = 1u; break;               /* armed-with-motor-on is not entered in one line: next stays far */
    case 3: e->trk_dirty = 1u; break;
    case 4: e->chng = 0u; break;
    case 5: e->prev_pins = 0x87u; break;
    case 6: e->rot_hold = 17u; break;
    case 7: e->word = 33u; break;
    case 8: e->trk_cyl = 4u; break;
    case 9: e->trk_side = 1u; break;
    case 10: e->trk_valid = 1u; break;
    case 11: e->wspan_first = 5u; break;
    case 12: e->wspan_len = 6u; break;
    case 13: e->wspan_last = 7u; break;
    case 14: e->recording = 1u; break;
    case 15: e->last_write_cck = 1234u; break;
    case 16: e->bad_sectors = 2u; break;
    case 17: e->trk_len = AM_DRIVE_TRACK_WORDS_NTSC; break;
    case 18: e->next_boundary_cck = UINT64_MAX - 7u; (void)am_bus_drive_recompute(&m->bus); break;
    case 19: e->medium = &g_media[1]; break;    /* the presence bit */
    case 20: e->medium_id = 0x55u; break;
    case 21: e->sel_pin = 0x20u; break;
    case 22: e->external = 0u; break;
    case 23: e->unit = 2u; break;
    case 24: m->bus.twosel = 3u; break;
    case 25: m->bus.drv_next = UINT64_MAX - 9u; break;
    case 26: m->bus.pbon_sel3 = 4u; break;
    }
}
static const char *const k_pert_name[N_PERTURB] = {
    "cyl", "side", "motor", "trk_dirty", "chng", "prev_pins", "rot_hold", "word", "trk_cyl", "trk_side", "trk_valid", "wspan_first",
    "wspan_len", "wspan_last", "recording", "last_write_cck", "bad_sectors", "trk_len", "next_boundary_cck", "the medium's presence",
    "medium_id", "sel_pin", "external", "unit", "bus.twosel", "bus.drv_next", "bus.pbon_sel3" };

static void track_unit(am_machine_t *m, unsigned u, uint16_t *out_word, uint16_t *out_value, int *ok)
{
    /* one stored word on unit u, with a line attached: stop at the first track-write tap call */
    unsigned n;
    seed_medium(&g_media[u]);
    *ok = compose(m, &am_machine_profile_a500_pal_df1) && am_machine_disk_insert_unit(m, u, &g_media[u]) == AM_OK;
    unit_power(m, u);
    (void)elapse(m, 2u * AM_DRIVE_WORD_CCK);
    for (n = 0u; n < 16u; n++) { (void)am_memory_storage_write16(&m->memory, READ_BUFFER + 2u * n, (uint16_t)(0xA500u + n)); }
    memset(&g_line, 0, sizeof g_line);
    g_line.on_barrier = on_bar;
    if (am_line_attach(m, &g_line) != AM_OK) { *ok = 0; return; }
    arm_dma(m, READ_BUFFER, 16u, 1);
    for (n = 0u; n < 20000u && g_line.trk_writes == 0u; n++) { (void)elapse(m, 1u); }
    *out_word = unit_of(m, u)->wspan_last;
    *out_value = unit_of(m, u)->trk[*out_word];
}

static void group_i_hash(void)
{
    int ok = 1, ok2 = 1, k, changed = 0, missing = 0;
    uint64_t base0, base1, h;
    char msg[200];

    printf("(i) the hash: nothing added with no external drive attached; every hashed member of an attached unit reaches it; the unit "
           "folded first (ADR-0091 D7; spec 8)\n");
    base0 = hash_after(&am_machine_profile_a500_pal, NULL, 0, &ok);
    CHECK(ok && base0 != 0u, "the DF0 profile's barrier hash after one line");
    for (k = 0; k < N_PERTURB; k++) {
        h = hash_after(&am_machine_profile_a500_pal, perturb_one, k, &ok2);
        if (!ok2 || h != base0) changed++;
    }
    CHECK(changed == 0, "*** on the DF0 profile no member of the UNATTACHED units and none of the three bus words enters the hash (D7.1: every "
                       "group computed as today)");
    base1 = hash_after(&am_machine_profile_a500_pal_df1, NULL, 0, &ok);
    CHECK(ok && base1 != base0, "the DF1 profile's hash differs from the DF0 profile's (DF1 is hashed)");
    for (k = 0; k < N_PERTURB; k++) {
        h = hash_after(&am_machine_profile_a500_pal_df1, perturb_one, k, &ok2);
        if (!ok2 || h == base1) {
            missing++;
            snprintf(msg, sizeof msg, "    perturbation of ext[0].%s: %s", k_pert_name[k], ok2 ? "the hash did NOT change" : "the line failed");
            printf("%s\n", msg);
        }
    }
    CHECK(missing == 0, "*** the perturbation test (spec 8.4): each of the 24 hashed members of an attached unit, changed alone, and each of "
                        "the three bus words, changes the barrier hash");

    {   /* the unit fold: DF1's track write folds the unit byte first; DF0's exactly as before */
        am_machine_t *m = &g_machine;
        uint16_t w = 0u, v = 0u;
        uint8_t u8 = 1u;
        uint64_t want;
        track_unit(m, 1u, &w, &v, &ok);
        want = am_line_fnv1a64(am_line_fnv1a64(am_line_fnv1a64(AM_LINE_FNV_INIT, &u8, 1u), &w, 2u), &v, 2u);
        CHECK(ok && g_line.trk_writes == 1u && g_line.trk_stream == want,
              "*** DF1's stored word reaches the track-write stream as FNV(unit byte 1, word, value) (D6.3)");
        (void)am_line_detach(m, &g_line);
        track_unit(m, 0u, &w, &v, &ok);
        want = am_line_fnv1a64(am_line_fnv1a64(AM_LINE_FNV_INIT, &w, 2u), &v, 2u);
        CHECK(ok && g_line.trk_writes == 1u && g_line.trk_stream == want,
              "*** DF0's stored word folds exactly as R0521's tap does: (word, value), no unit byte");
        (void)am_line_detach(m, &g_line);
    }
}

int main(void)
{
    printf("R0570 test_xd_units - DF1-DF3 as machine profiles (ADR-0091; aminds_machine_xd)\n");
    group_a_profile();
    group_b_mechanism();
    group_c_sense();
    group_d_identification();
    group_e_resets();
    group_f_merged_word();
    group_g_two_selected();
    group_h_pbon();
    group_i_hash();
    printf("\ntest_xd_units: %d checks, %d failed\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
