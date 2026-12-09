/*
 * R0583 T-REPLAY (specs/neon_paths.md revision 4, NP-10.3) - THE COMPARATOR'S HOOK for the exporter refexport_r0583_st, whose machine library
 * (aminds_machine_r0583_st) is built with AM_DENISE_SPR_NEON_SELFTEST: den_sprites runs den_spr_step_scalar on a copy of the eight
 * converters' state and the kernel on the live state at EVERY period, and calls this on the first difference. It ABORTS the run (exit 70)
 * naming the period: Denise's line (den_line_vpos), the lores position c and the period q. A run that completes therefore had no
 * difference at any period of any line of any field it replayed. Model in force: Opus 5.5. Gate 3, 2026-12-08.
 */
#include "aminds/am_denise.h"
#include <stdio.h>
#include <stdlib.h>

void am_den_spr_neon_selftest_fail(const am_denise_t *den, unsigned q, uint16_t c, uint8_t present_neon, uint8_t present_scalar);

void am_den_spr_neon_selftest_fail(const am_denise_t *den, unsigned q, uint16_t c, uint8_t present_neon, uint8_t present_scalar)
{
    fprintf(stderr, "R0583 T-REPLAY: THE KERNEL DIFFERS FROM THE SCALAR TEXT at line vpos %u, c %u, q %u (presence neon 0x%02x, scalar 0x%02x)\n",
            (unsigned)den->den_line_vpos, (unsigned)c, q, present_neon, present_scalar);
    fflush(stderr);
    exit(70);
}
