/*
 * test_xd_light.c - R0572 T-XD-LIGHT (a) and (b) (ADR-0091 Amendment A1.1, ADR-0086 Amendment A3.8-A3.10; specs/external_drives_menu.txt 6.2-6.4,
 * 14.5): the light entry of the machine and the form function of the menu unit. Written BEFORE the code (it fails on B's text, docs/gate3/base_fail/).
 *   (a) am_machine_drive_light_unit: the drive's motor latch, its kept stamp and the machine's clock; refusals; it writes nothing;
 *   (b) am_dm_light_form (the menu unit's [pure] group): OFF, LIT, WRITE at phases 0 and 1, the window's edges, a stamp of the future, the
 *       motor off with a recent write; the phase changes exactly every 4 fields.
 * (c) the model run and (d) the closed menu's call count are in kickstart_r0572.c and test_xd_take.c.
 */
#include "../../../R0462_Drive_And_Medium/tests/host/drive_host_harness.h"
#include "am_disk_menu.h"
#include <stdlib.h>

#undef CHECK
#define CHECK(c, ...) do { g_checks++; if (!(c)) { g_failures++; printf("  [FAIL] "); printf(__VA_ARGS__); printf("  (line %d)\n", __LINE__); } } while (0)

#ifndef AM_EXT_DRIVES
#error "test_xd_light is the XD build's suite: link aminds_machine_xd (AM_EXT_DRIVES PUBLIC)"
#endif

#define W_CCK 568408ull   /* 8 x 71,051: spec 6.3 */

static am_machine_t g_snap;
static am_drive_t *unit_of(am_machine_t *m, unsigned u) { return (u == 0u) ? &m->drive : &m->ext[u - 1u]; }

int main(void)
{
    static am_machine_t machine;
    am_machine_t *m = &machine;
    am_drive_light_t L;
    unsigned u, f;

    printf("=== R0572 T-XD-LIGHT (a), (b) ===\n");

    printf("(a) the entry\n");
    CHECK(compose(m, &am_machine_profile_a500_pal_df1_df2), "a DF1-DF2 machine");
    for (u = 0; u <= 2u; u++) {
        am_drive_t *d = unit_of(m, u);
        d->motor = (uint8_t)(u & 1u); d->last_write_cck = 1000u + 7u * u; m->timing.cck = 5000000u + u;
        memset(&L, 0xA5, sizeof L);
        CHECK(am_machine_drive_light_unit(m, u, &L) == AM_OK, "unit entry returns AM_OK");
        CHECK(L.motor == (u & 1u) && L.last_write_cck == 1000u + 7u * u && L.now_cck == 5000000u + u,
              "unit returns the drive's motor, its stamp and the machine's clock (timing.cck)");
        d->motor = 0u; d->last_write_cck = 0u;
    }
    m->ext[1].motor = 1u;
    CHECK(am_machine_drive_light_unit(m, 2u, &L) == AM_OK && L.motor == 1u, "DF2's motor is DF2's own, not DF1's");
    CHECK(am_machine_drive_light_unit(m, 1u, &L) == AM_OK && L.motor == 0u, "DF1's is DF1's own");
    CHECK(am_machine_drive_light_unit(m, 3u, &L) == AM_ERROR_INVALID_ARGUMENT, "a unit above the profile's ext_drives: INVALID_ARGUMENT");
    CHECK(am_machine_drive_light_unit(m, 4u, &L) == AM_ERROR_INVALID_ARGUMENT, "unit 4: INVALID_ARGUMENT");
    CHECK(am_machine_drive_light_unit(NULL, 0u, &L) == AM_ERROR_INVALID_ARGUMENT, "a NULL machine: INVALID_ARGUMENT");
    CHECK(am_machine_drive_light_unit(m, 0u, NULL) == AM_ERROR_INVALID_ARGUMENT, "a NULL out: INVALID_ARGUMENT");
    {
        static am_machine_t cold;
        memset(&cold, 0, sizeof cold);
        CHECK(am_machine_drive_light_unit(&cold, 0u, &L) == AM_ERROR_NOT_INITIALIZED, "a machine not initialised: NOT_INITIALIZED");
    }
    {   /* the DF0 profile has no external unit */
        static am_machine_t m0;
        CHECK(compose(&m0, &am_machine_profile_a500_pal), "the DF0 profile");
        CHECK(am_machine_drive_light_unit(&m0, 0u, &L) == AM_OK && am_machine_drive_light_unit(&m0, 1u, &L) == AM_ERROR_INVALID_ARGUMENT,
              "DF0 profile: unit 0 reads, unit 1 refused");
    }
    m->ext[0].motor = 1u; m->ext[0].last_write_cck = 4242u; m->timing.cck = 99999u;
    memcpy(&g_snap, m, sizeof g_snap);
    for (u = 0; u <= 2u; u++) { (void)am_machine_drive_light_unit(m, u, &L); }
    (void)am_machine_drive_light_unit(m, 7u, &L); (void)am_machine_drive_light_unit(m, 0u, NULL);
    CHECK(memcmp(&g_snap, m, sizeof g_snap) == 0, "*** the entry writes nothing: the whole machine is byte-identical after seven calls");
    {   /* two runs identical */
        uint64_t a, b;
        (void)am_machine_drive_light_unit(m, 1u, &L); a = L.now_cck ^ L.last_write_cck ^ L.motor;
        (void)am_machine_drive_light_unit(m, 1u, &L); b = L.now_cck ^ L.last_write_cck ^ L.motor;
        CHECK(a == b, "two reads equal");
    }
    {   /* a stamp is KEPT by an eject (spec 6.2) */
        static am_disk_medium_t med;
        memset(&med, 0, sizeof med);
        CHECK(am_machine_disk_insert_unit(m, 1u, &med) == AM_OK, "a medium into DF1");
        m->ext[0].last_write_cck = 777u;
        CHECK(am_machine_disk_eject_unit(m, 1u) == AM_OK && am_machine_drive_light_unit(m, 1u, &L) == AM_OK && L.last_write_cck == 777u,
              "the stamp survives an eject");
    }

    printf("(b) the form function\n");
    CHECK(AM_DM_LIGHT_OFF == 0 && AM_DM_LIGHT_LIT == 1 && AM_DM_LIGHT_WRITE == 2, "the forms are 0, 1, 2");
    CHECK(AM_DM_LIGHT_WINDOW_CCK == W_CCK, "W = 8 x 71,051 = 568,408 colour clocks");
    for (f = 0; f < 64u; f++) {
        unsigned ph = (f >> 2) & 1u;
        unsigned off = am_dm_light_form(0u, 0u, 100u, f);
        unsigned lit = am_dm_light_form(1u, 0u, 100u, f);
        unsigned wr  = am_dm_light_form(1u, 1000u, 2000u, f);
        CHECK(off == 0u, "motor 0, never written: OFF (field %u)", f);
        CHECK(lit == 1u, "motor 1, never written (stamp 0): LIT whatever the phase (field %u)", f);
        CHECK(wr == (ph ? 2u : 1u), "motor 1, written 1,000 cck ago: WRITE at phase 1, LIT at phase 0 (field %u)", f);
        CHECK(am_dm_light_form(0u, 1000u, 2000u, f) == 0u, "motor off with a recent write: OFF, the light is the latch (field %u)", f);
    }
    for (f = 0; f < 4u; f++) {
        CHECK(am_dm_light_form(1u, 5u, 6u, f) == 1u && am_dm_light_form(1u, 5u, 6u, f + 4u) == 2u && am_dm_light_form(1u, 5u, 6u, f + 8u) == 1u,
              "the phase changes exactly every 4 fields (fields %u, %u, %u)", f, f + 4u, f + 8u);
    }
    CHECK(am_dm_light_form(1u, 100u, 100u + W_CCK, 4u) == 2u, "the window's edge: W exactly is written");
    CHECK(am_dm_light_form(1u, 100u, 100u + W_CCK + 1u, 4u) == 1u, "W + 1 is not (LIT at phase 1)");
    CHECK(am_dm_light_form(1u, 100u, 100u + W_CCK - 1u, 4u) == 2u, "W - 1 is written");
    CHECK(am_dm_light_form(1u, 0u, 50u, 4u) == 1u, "last_write 0 is never written");
    CHECK(am_dm_light_form(1u, 1u, 1u, 4u) == 2u, "stamp 1, now 1: written (difference 0)");
    CHECK(am_dm_light_form(1u, 5000u, 4000u, 4u) == 1u, "a stamp of the future (now < last_write): not written");
    CHECK(am_dm_light_form(1u, 5000u, 4999u, 4u) == 1u, "a stamp one clock in the future: not written");
    CHECK(am_dm_light_form(1u, 5000u, 4000u, 0u) == 1u, "a stamp of the future, phase 0: LIT");
    CHECK(am_dm_light_form(1u, (uint64_t)1 << 40, ((uint64_t)1 << 40) + W_CCK, 4u) == 2u, "64-bit clocks: the edge far from zero");
    CHECK(am_dm_light_form(0xFFu, 1000u, 2000u, 4u) == 0u || am_dm_light_form(0xFFu, 1000u, 2000u, 4u) == 2u, "(a non-0/1 motor is not an input: the entry returns 0 or 1)");

    printf("=== %d checks, %d failures ===\n", g_checks, g_failures);
    printf("  [%s] R0572 T-XD-LIGHT (a), (b)\n", g_failures ? "FAIL" : "PASS");
    return g_failures ? 1 : 0;
}
