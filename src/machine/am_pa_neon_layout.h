/*
 * am_pa_neon_layout.h - R0583 (ADR-0094, RATIFIED by Francesco 2026-12-08, "a: assembly, forma B (Recommended)", "a: ratifico (Recommended)";
 * releases/R0583_NEON_Paths/specs/neon_paths.md revision 4, NP-4, NP-5.8). PRIVATE to src/machine: the C/.S interface of Paula's tap kernel.
 *
 * As am_den_neon_layout.h (NP-5.8): the .S never sees am_paula_t or am_pa_entry_t. The C call site passes flt = &p->aud_flt_bq[0][0][0] (the
 * filter state; aud_flt_op follows it) and eos = &e->outsample[0] (the entry's four samples; the four volumes follow them). The offsets are
 * written ONCE, here, and pinned by _Static_assert in am_paula.c, under AM_SIMD_NEON, in every configuration it is built in.
 *
 * The state block, from flt (int32_t, ADR-0045 A1's layout, NOT changed, NP-4.7): aud_flt_bq[side][sec][0..3] = x1, x2, y1, y2 at
 * 32*side + 16*sec; aud_flt_op[side][0..1] = x1, y1 at 64 + 8*side. Side 0 is LEFT, 1 RIGHT (ADR-0045 D4).
 * The entry, from eos: outsample[0..3] (int8_t) at 0, vol[0..3] (uint16_t) at 4. The kernel's 8-byte load at eos reads the entry's bytes 2..9
 * and its 8-byte load at eos + 4 the bytes 6..13: both wholly inside the 14-byte entry (P0; the size is pinned below).
 */
#ifndef AM_PA_NEON_LAYOUT_H
#define AM_PA_NEON_LAYOUT_H

/* the state block: byte offsets from &aud_flt_bq[0][0][0] */
#define AM_PAN_BQ_L0   0     /* aud_flt_bq[0][0][0..3] */
#define AM_PAN_BQ_L1   16    /* aud_flt_bq[0][1][0..3] */
#define AM_PAN_BQ_R0   32    /* aud_flt_bq[1][0][0..3] */
#define AM_PAN_BQ_R1   48    /* aud_flt_bq[1][1][0..3] */
#define AM_PAN_OP_L    64    /* aud_flt_op[0][0..1]    */
#define AM_PAN_OP_R    72    /* aud_flt_op[1][0..1]    */
/* the entry: byte offsets from &outsample[0] */
#define AM_PAN_E_SAMPLE  0
#define AM_PAN_E_VOL     4

#ifndef __ASSEMBLER__
#include <stddef.h>
#include <stdint.h>
#include "aminds/am_paula.h"

#define AM_PAN_OFF(m) (offsetof(am_paula_t, m))
_Static_assert(AM_PAN_OFF(aud_flt_bq[0][0][0]) - AM_PAN_OFF(aud_flt_bq) == AM_PAN_BQ_L0, "R0583 NP-5.8: aud_flt_bq[0][0]'s offset in the state block");
_Static_assert(AM_PAN_OFF(aud_flt_bq[0][1][0]) - AM_PAN_OFF(aud_flt_bq) == AM_PAN_BQ_L1, "R0583 NP-5.8: aud_flt_bq[0][1]'s offset in the state block");
_Static_assert(AM_PAN_OFF(aud_flt_bq[1][0][0]) - AM_PAN_OFF(aud_flt_bq) == AM_PAN_BQ_R0, "R0583 NP-5.8: aud_flt_bq[1][0]'s offset in the state block");
_Static_assert(AM_PAN_OFF(aud_flt_bq[1][1][0]) - AM_PAN_OFF(aud_flt_bq) == AM_PAN_BQ_R1, "R0583 NP-5.8: aud_flt_bq[1][1]'s offset in the state block");
_Static_assert(AM_PAN_OFF(aud_flt_op[0][0]) - AM_PAN_OFF(aud_flt_bq) == AM_PAN_OP_L, "R0583 NP-5.8: aud_flt_op[0] follows aud_flt_bq at +64");
_Static_assert(AM_PAN_OFF(aud_flt_op[1][0]) - AM_PAN_OFF(aud_flt_bq) == AM_PAN_OP_R, "R0583 NP-5.8: aud_flt_op[1] at +72");
_Static_assert(sizeof(((am_paula_t *)0)->aud_flt_bq) == 64u && sizeof(((am_paula_t *)0)->aud_flt_op) == 16u
               && sizeof(((am_paula_t *)0)->aud_flt_bq[0][0][0]) == 4u && sizeof(((am_paula_t *)0)->aud_flt_op[0][0]) == 4u,
               "R0583 NP-5.8: the filter state is int32_t[2][2][4] then int32_t[2][2]");
_Static_assert(offsetof(am_pa_entry_t, outsample) - offsetof(am_pa_entry_t, outsample) == AM_PAN_E_SAMPLE
               && offsetof(am_pa_entry_t, vol) - offsetof(am_pa_entry_t, outsample) == AM_PAN_E_VOL,
               "R0583 NP-5.8: the entry's volumes follow its four samples at +4");
_Static_assert(sizeof(((am_pa_entry_t *)0)->outsample) == 4u && sizeof(((am_pa_entry_t *)0)->outsample[0]) == 1u
               && sizeof(((am_pa_entry_t *)0)->vol) == 8u && sizeof(((am_pa_entry_t *)0)->vol[0]) == 2u,
               "R0583 NP-5.8: four int8_t samples and four uint16_t volumes");
_Static_assert(sizeof(am_pa_entry_t) == 14u && offsetof(am_pa_entry_t, outsample) == 2u,
               "R0583 P0: the 14-byte entry, samples at byte 2: the kernel's 8-byte loads at +0 and +4 from them end at byte 9 and byte 13, inside the entry");
#undef AM_PAN_OFF

/*
 * The kernel (src/machine/am_pa_neon.S): the TAP entry's volume clamp and product, the side mix and the five-pole filter for the two sides at
 * once (NP-4.3), the scalar pa_tap_scalar's contract (NP-2.1). Writes the filter state and *fl, *fr; reads nothing else.
 */
void am_pa_tap_neon(int32_t *flt, const void *eos, int16_t *fl, int16_t *fr);
#endif /* __ASSEMBLER__ */

#endif /* AM_PA_NEON_LAYOUT_H */
