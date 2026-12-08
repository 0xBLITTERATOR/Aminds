/*
 * R0583 T-REPLAY, the synthetic half (specs/neon_paths.md revision 4, NP-10.3): R0553's test_denise_sprq.c - the sprite-heavy cases
 * (armed with zero data, multiplexed re-arms, the line wrap, attached pairs; the gated machine against the ungated comparator, at every
 * inter-tick instant) - INCLUDED UNCHANGED, with the kernel in den_sprites (AM_SIMD_NEON) and the selftest comparator armed
 * (AM_DENISE_SPR_NEON_SELFTEST): every period of every case runs den_spr_step_scalar and am_den_spr_step_neon on the same state, and the
 * first difference aborts the run here. R0553's own assertions then run on the kernel's results. (A new release's test in its own file,
 * reusing the older harness by inclusion: Francesco's rule of 2026-09-22.) Model in force: Opus 5.5. Gate 3, 2026-12-08.
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#ifndef AM_SIMD_NEON
#define AM_SIMD_NEON 1
#endif
#define AM_DENISE_SPR_NEON_SELFTEST 1
#include "test_denise_sprq.c"

static unsigned long g_r0583_fired;
void am_den_spr_neon_selftest_fail(const am_denise_t *den, unsigned q, uint16_t c, uint8_t present_neon, uint8_t present_scalar)
{
    g_r0583_fired++;
    fprintf(stderr, "[FAIL] R0583 T-REPLAY (R0553's cases): the kernel differs from the scalar text at line vpos %u, c %u, q %u "
            "(presence neon 0x%02x, scalar 0x%02x)\n", (unsigned)den->den_line_vpos, (unsigned)c, q, present_neon, present_scalar);
    exit(1);
}
