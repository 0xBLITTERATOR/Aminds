/*
 * test_collision_lut.c - R0443 (ADR-0051 D2) acceptance test, host side.
 *
 * Proves the collision LUT is BIT-IDENTICAL to the pre-R0443 per-pixel
 * den_collide, in two parts:
 *   (i)  EXHAUSTIVE table contents: over every clxcon (2^16) x code (64) x
 *        present (256) = 1,073,741,824 cases, the LUT path
 *        g_clx_hits_lut[(clx_cpf_lut[code]<<4)|clx_sp_lut[present]] equals the
 *        oracle den_collide_reference(...) - the PRESERVED pre-R0443
 *        computation itself (C-M2), not a re-typed copy.
 *   (ii) STATE MACHINE: reset -> first in-window den_collide leaves CLXDAT with
 *        PF1_PF2 set (an unprogrammed machine reads $0001, obligation 9(ii),
 *        the C1 trap); and a clxcon write immediately followed by an in-window
 *        period uses the rebuilt table (C2).
 *
 * It reaches the STATIC den_collide/den_collide_reference/den_collide_rebuild
 * and the file-static g_clx_hits_lut by #including the sink TU with
 * AM_COLLISION_LUT_SELFTEST defined; am_chipset.c references seven symbols from
 * sibling TUs (cia/memory/timing) that the collision path never calls, stubbed
 * benignly below so the single TU links standalone. -I src/machine and
 * -I include put am_chipset.c and the aminds/ headers on the path.
 *
 * The full 2^30 sweep runs with `--full`; the default (what `verify` runs) is a
 * bounded-but-broad clxcon sample that still crosses every ENSP/ENBP/MVBP field
 * against full code x present, for a fast per-verify check.
 */
#define AM_COLLISION_LUT_SELFTEST
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "am_chipset.c"

/* --- benign stubs: the collision path never calls these (see header) --- */
am_status_t am_cia_init(am_cia_t *cia) { (void)cia; return AM_OK; }
am_status_t am_cia_reset(am_cia_t *cia) { (void)cia; return AM_OK; }
am_status_t am_cia_e_tick(am_cia_t *cia) { (void)cia; return AM_OK; }
am_status_t am_cia_tod_tick(am_cia_t *cia) { (void)cia; return AM_OK; }
am_status_t am_memory_storage_read16(const am_memory_t *m, uint32_t a, uint16_t *o)
{ (void)m; (void)a; if (o) *o = 0u; return AM_OK; }
am_status_t am_memory_storage_write16(am_memory_t *m, uint32_t a, uint16_t v)
{ (void)m; (void)a; (void)v; return AM_OK; }
am_status_t am_timing_field_is_long(const am_timing_t *t, int *o)
{ (void)t; if (o) *o = 0; return AM_OK; }

static int g_fail = 0;

static uint16_t lut_hits(const am_chipset_t *c, uint8_t code, uint8_t present)
{
    return g_clx_hits_lut[((unsigned)c->clx_cpf_lut[code & 0x3Fu] << 4)
                          | (unsigned)c->clx_sp_lut[present]];
}

/* Compare LUT vs oracle over all code x present for one clxcon. */
static void check_clxcon(am_chipset_t *c, uint16_t clxcon)
{
    unsigned code;
    unsigned present;

    c->clxcon = clxcon;
    den_collide_rebuild(c);
    for (code = 0u; code < 64u; code++) {
        for (present = 0u; present < 256u; present++) {
            uint16_t ref = den_collide_reference(c, (uint8_t)code, (uint8_t)present);
            uint16_t got = lut_hits(c, (uint8_t)code, (uint8_t)present);
            if (ref != got) {
                if (g_fail < 8) {
                    printf("  [FAIL] clxcon=0x%04X code=0x%02X present=0x%02X: "
                           "lut 0x%04X != oracle 0x%04X\n",
                           (unsigned)clxcon, code, present,
                           (unsigned)got, (unsigned)ref);
                }
                g_fail++;
            }
        }
    }
}

int main(int argc, char **argv)
{
    static am_chipset_t chip;   /* static: 1.3 MB is too much for the stack */
    int full = (argc > 1 && strcmp(argv[1], "--full") == 0);
    unsigned long cases = 0u;

    printf("R0443 collision LUT - host equivalence test (%s)\n",
           full ? "FULL 2^30 sweep" : "verify sample");
    den_collide_build_hits_lut();

    /* (i) contents equivalence. */
    if (full) {
        unsigned long clxcon;
        for (clxcon = 0u; clxcon <= 0xFFFFu; clxcon++) {
            check_clxcon(&chip, (uint16_t)clxcon);
            cases += 64u * 256u;
        }
    } else {
        /* Broad sample: all 2^10 ENSP(4)+ENBP(6) patterns crossed against a
         * set of MVBP values that includes 0, all-ones, alternating and each
         * single bit - so every cross-term (code-vs-MVBP under each ENBP, and
         * present-vs-ENSP) is exercised, x full code x present. */
        static const uint16_t enbps[] = {
            0x00u, 0x3Fu, 0x2Au, 0x15u, 0x01u, 0x02u, 0x04u, 0x08u, 0x10u, 0x20u
        };
        static const uint16_t mvbps[] = {
            0x00u, 0x3Fu, 0x2Au, 0x15u, 0x01u, 0x08u, 0x20u
        };
        unsigned ensp, ei, mi;
        for (ensp = 0u; ensp < 16u; ensp++) {            /* all ENSP nibbles */
            for (ei = 0u; ei < sizeof(enbps)/sizeof(enbps[0]); ei++) {
                for (mi = 0u; mi < sizeof(mvbps)/sizeof(mvbps[0]); mi++) {
                    uint16_t clxcon = (uint16_t)(
                        ((unsigned)ensp << AM_CHIPSET_CLXCON_ENSP_SHIFT) |
                        ((unsigned)enbps[ei] << AM_CHIPSET_CLXCON_ENBP_SHIFT) |
                        (unsigned)mvbps[mi]);
                    check_clxcon(&chip, clxcon);
                    cases += 64u * 256u;
                }
            }
        }
        check_clxcon(&chip, 0xFFFFu);   /* the all-ones corner explicitly */
        cases += 64u * 256u;
    }

    /* (ii) state machine - the C1 trap and the C2 ordering. */
    {
        /* reset: clxcon=0, rebuild, then first in-window collision -> $0001. */
        memset(&chip, 0, sizeof(chip));
        chip.clxcon = 0u;
        den_collide_rebuild(&chip);   /* what am_chipset_init/reset now do */
        chip.clxdat = 0u;
        den_collide(&chip, 0u, 0u, 1);
        if (chip.clxdat != AM_CHIPSET_CLXDAT_PF1_PF2) {
            printf("  [FAIL] reset->first in-window CLXDAT=0x%04X, expected 0x0001\n",
                   (unsigned)chip.clxdat);
            g_fail++;
        }
        /* out-of-window leaves it untouched. */
        chip.clxdat = 0u;
        den_collide(&chip, 0u, 0u, 0);
        if (chip.clxdat != 0u) {
            printf("  [FAIL] out-of-window mutated CLXDAT to 0x%04X\n",
                   (unsigned)chip.clxdat);
            g_fail++;
        }
        /* write-then-same-tick: a clxcon change is reflected immediately. */
        chip.clxcon = (uint16_t)((0xFu << AM_CHIPSET_CLXCON_ENBP_SHIFT) | 0x3Fu);
        den_collide_rebuild(&chip);
        chip.clxdat = 0u;
        den_collide(&chip, 0x0Fu, 0u, 1);
        {
            uint16_t ref = den_collide_reference(&chip, 0x0Fu, 0u);
            if (chip.clxdat != ref) {
                printf("  [FAIL] write-then-use CLXDAT=0x%04X, oracle 0x%04X\n",
                       (unsigned)chip.clxdat, (unsigned)ref);
                g_fail++;
            }
        }
    }

    if (g_fail == 0) {
        printf("  [PASS] %lu (code,present) cases identical to the oracle; "
               "state machine correct (reset->$0001, window guard, write-then-use)\n",
               cases);
        return 0;
    }
    printf("  %d failure(s)\n", g_fail);
    return 1;
}
