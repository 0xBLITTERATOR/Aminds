/*
 * am_den_neon_layout.h - R0583 (ADR-0094, RATIFIED by Francesco 2026-12-08, "a: assembly, forma B (Recommended)", "a: ratifico (Recommended)";
 * releases/R0583_NEON_Paths/specs/neon_paths.md revision 4, NP-3, NP-5.8). PRIVATE to src/machine: the C/.S interface of Denise's sprite kernel.
 *
 * WHY THIS HEADER EXISTS (NP-5.8). am_den_neon.S cannot evaluate offsetof, and am_denise_t has TWO struct texts (include/aminds/am_denise.h,
 * #ifdef AM_CORES ... #else ...) which one .S serves. So the .S never sees the structure: the C call site passes the base address of each of
 * the two contiguous blocks of sprite state, and the in-block offsets below are written ONCE, here, and read by both languages - the .S through
 * the C preprocessor (a .S is preprocessed, as boot.S and smp_entry.S are), the C through the _Static_asserts at the end, which pin every
 * number against offsetof in EVERY translation unit that includes this header: am_denise.c, under AM_SIMD_NEON, in every configuration it is
 * built in (the serial host library, the AM_CORES host libraries, AM_CORES_USB_PAD2, the board images). A member that moves, a block that stops
 * being contiguous or an array that changes size fails the BUILD of that unit (T-LAYOUT, mutants MS19-MS21), never a run.
 *
 * Block 1 (read only): spr_pos[8], spr_ctl[8], spr_data[8], spr_datb[8] (uint16_t), spr_armed[8] (uint8_t), from &den->spr_pos[0].
 * Block 2 (read and written on an even period): spr_sr_a[8], spr_sr_b[8] (uint16_t), spr_sr_left[8], spr_out[8] (uint8_t), from &den->spr_sr_a[0].
 */
#ifndef AM_DEN_NEON_LAYOUT_H
#define AM_DEN_NEON_LAYOUT_H

/* block 1: byte offsets from &spr_pos[0] */
#define AM_DENN_B1_POS    0
#define AM_DENN_B1_CTL    16
#define AM_DENN_B1_DATA   32
#define AM_DENN_B1_DATB   48
#define AM_DENN_B1_ARMED  64
/* block 2: byte offsets from &spr_sr_a[0] */
#define AM_DENN_B2_SR_A   0
#define AM_DENN_B2_SR_B   16
#define AM_DENN_B2_LEFT   32
#define AM_DENN_B2_OUT    40

#ifndef __ASSEMBLER__
#include <stddef.h>
#include <stdint.h>
#include "aminds/am_denise.h"

#define AM_DENN_OFF(m) (offsetof(am_denise_t, m))
_Static_assert(AM_DENN_OFF(spr_pos) - AM_DENN_OFF(spr_pos) == AM_DENN_B1_POS, "R0583 NP-5.8: spr_pos is block 1's first member");
_Static_assert(AM_DENN_OFF(spr_ctl) - AM_DENN_OFF(spr_pos) == AM_DENN_B1_CTL, "R0583 NP-5.8: spr_ctl's offset in block 1");
_Static_assert(AM_DENN_OFF(spr_data) - AM_DENN_OFF(spr_pos) == AM_DENN_B1_DATA, "R0583 NP-5.8: spr_data's offset in block 1");
_Static_assert(AM_DENN_OFF(spr_datb) - AM_DENN_OFF(spr_pos) == AM_DENN_B1_DATB, "R0583 NP-5.8: spr_datb's offset in block 1");
_Static_assert(AM_DENN_OFF(spr_armed) - AM_DENN_OFF(spr_pos) == AM_DENN_B1_ARMED, "R0583 NP-5.8: spr_armed's offset in block 1");
_Static_assert(AM_DENN_OFF(spr_sr_b) - AM_DENN_OFF(spr_sr_a) == AM_DENN_B2_SR_B, "R0583 NP-5.8: spr_sr_b's offset in block 2");
_Static_assert(AM_DENN_OFF(spr_sr_left) - AM_DENN_OFF(spr_sr_a) == AM_DENN_B2_LEFT, "R0583 NP-5.8: spr_sr_left's offset in block 2");
_Static_assert(AM_DENN_OFF(spr_out) - AM_DENN_OFF(spr_sr_a) == AM_DENN_B2_OUT, "R0583 NP-5.8: spr_out's offset in block 2");
/* the sizes and element types the kernel's loads assume: eight 16-bit lanes (one Q register) or eight bytes (one D register) per member */
_Static_assert(sizeof(((am_denise_t *)0)->spr_pos) == 16u && sizeof(((am_denise_t *)0)->spr_ctl) == 16u
               && sizeof(((am_denise_t *)0)->spr_data) == 16u && sizeof(((am_denise_t *)0)->spr_datb) == 16u
               && sizeof(((am_denise_t *)0)->spr_pos[0]) == 2u && sizeof(((am_denise_t *)0)->spr_datb[0]) == 2u,
               "R0583 NP-5.8: block 1's four halfword arrays are 8 x uint16_t");
_Static_assert(sizeof(((am_denise_t *)0)->spr_armed) == 8u && sizeof(((am_denise_t *)0)->spr_armed[0]) == 1u,
               "R0583 NP-5.8: spr_armed is 8 x uint8_t");
_Static_assert(sizeof(((am_denise_t *)0)->spr_sr_a) == 16u && sizeof(((am_denise_t *)0)->spr_sr_b) == 16u
               && sizeof(((am_denise_t *)0)->spr_sr_a[0]) == 2u && sizeof(((am_denise_t *)0)->spr_sr_b[0]) == 2u,
               "R0583 NP-5.8: block 2's shifters are 8 x uint16_t");
_Static_assert(sizeof(((am_denise_t *)0)->spr_sr_left) == 8u && sizeof(((am_denise_t *)0)->spr_out) == 8u
               && sizeof(((am_denise_t *)0)->spr_sr_left[0]) == 1u && sizeof(((am_denise_t *)0)->spr_out[0]) == 1u,
               "R0583 NP-5.8: spr_sr_left and spr_out are 8 x uint8_t");
#undef AM_DENN_OFF

/*
 * The kernel (src/machine/am_den_neon.S): den_sprites' STEP 1 and STEP 2 for the eight channels at once (NP-3.3), the scalar
 * den_spr_step_scalar's contract (NP-2.1). blk1 = &den->spr_pos[0] (read only), blk2 = &den->spr_sr_a[0] (written only when q is even);
 * q's bit 0 and c's low 16 bits are the only bits read (AAPCS64: the bits above a narrow argument's width are unspecified, NP-5.8 (c)).
 * Returns the presence byte (bit n set where spr_out[n] != 0 after the step).
 */
uint8_t am_den_spr_step_neon(const void *blk1, void *blk2, unsigned q, uint16_t c);
#endif /* __ASSEMBLER__ */

#endif /* AM_DEN_NEON_LAYOUT_H */
