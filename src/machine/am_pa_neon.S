/*
 * am_pa_neon.S - R0583 (ADR-0094, RATIFIED by Francesco 2026-12-08, "a: assembly, forma B (Recommended)", "a: ratifico (Recommended)";
 * releases/R0583_NEON_Paths/specs/neon_paths.md revision 4, NP-4, NP-5.8, NP-6.7). Paula's second translation unit: one TAP entry's volume
 * clamp and product, the side mix and the five-pole output filter (two biquads and a real pole, ADR-0045 Amendment A1), for the LEFT and
 * the RIGHT side at once, one 64-bit accumulator lane per side. AArch64 Advanced SIMD, integer only; assembled only where the build defines
 * AM_SIMD_NEON.
 *
 * THE CONTRACT IS THE SCALAR TEXT, pa_tap_scalar in am_paula.c (pa_stage_output, the mix, pa_filter; NP-2.1): for EVERY state and entry on
 * which that text's C behaviour is defined (no signed overflow: the accumulators within int64, y + 2048 within int32) this routine leaves the same state
 * bytes and the same two outputs. The differentials (releases/R0583_NEON_Paths/tests/host/test_pa_tap_neon.c) run THIS file on the aarch64
 * host against that text.
 *
 *   void am_pa_tap_neon(int32_t *flt, const void *eos, int16_t *fl, int16_t *fr)       (am_pa_neon_layout.h)
 *   x0 = the filter state (the two biquads' then the pole's, int32, the layout header's block), read and written
 *   x1 = the entry's four samples (int8) with its four volumes (uint16) at +4, read only; the 8-byte loads at +0 and +4 end inside the
 *        14-byte entry (P0, pinned in the layout header)
 *   x2, x3 = the two outputs, one halfword each
 * The offsets are the layout header's; the coefficients are am_pa_coef.h's, the same macros am_paula.c's tables are written from, so the
 * pool below and the C tables are one text. This file names no structure member.
 * Registers: v0-v7, v16-v31, x9 - caller-saved under AAPCS64: no prologue, no operand among the callee-saved registers 8 to 15 (NP-5.8 (c), T-OBJ).
 * Leaf: no call. No instruction here reads FPCR or writes FPSR (every one is on tools/rpi4_fpsimd_permitted.txt with its page); SHRN and
 * SRSHR are the NON-saturating forms (SQSHRN/SQRSHRN set FPSR.QC and are excluded, NP-6.7).
 * The exactness table, each instruction against the scalar line it computes (P0-P9 re-anchored, NP-5.8 (e)), is in
 * releases/R0583_NEON_Paths/docs/gate3/gate3_implementation_notes.txt section 4.
 *
 * WHY THE ORDER OF THE PRODUCTS MAY DIFFER FROM THE SCALAR'S (P4). SMLAL/SMLSL add a full 64-bit signed product into a 64-bit lane modulo
 * 2^64 (no saturation, no flag); the scalar adds the same five products and the rounding constant in int64. Where the scalar is defined
 * (no intermediate overflow), the exact sum fits int64 and every order of modular additions yields it. SHRN #30 keeps bits 61..30 of the
 * lane; the scalar's (int32_t)((acc + RND) >> 30) keeps the same bits (an arithmetic and a logical shift differ only above bit 33).
 */
#include "am_pa_neon_layout.h"
#include "am_pa_coef.h"

/* one biquad section, both sides: in = {xL, xR} (.2s), out = {yL, yR} (.2s); BQ_L/BQ_R the section's offsets in the state block;
 * KB12 = {b1,b1,b2,b2}, KA12 = {a1,a1,a2,a2}, KB0 = {b0,b0}. Scratch: v4-v7, v16-v21. */
.macro pa_biquad in, out, bq_l, bq_r, kb12, ka12, kb0
    ldr     q4, [x0, #\bq_l]                     // {x1, x2, y1, y2} LEFT
    ldr     q5, [x0, #\bq_r]                     // {x1, x2, y1, y2} RIGHT
    zip1    v6.4s, v4.4s, v5.4s                  // {x1L, x1R, x2L, x2R}
    zip2    v7.4s, v4.4s, v5.4s                  // {y1L, y1R, y2L, y2R}
    mov     v16.16b, v31.16b                     // acc = RND, per side (the scalar's + AUD_FLT_RND)
    smlal   v16.2d, \in\().2s, \kb0\().2s        // + b0 * x
    smlal   v16.2d, v6.2s, \kb12\().2s           // + b1 * x1
    smlal2  v16.2d, v6.4s, \kb12\().4s           // + b2 * x2
    smlsl   v16.2d, v7.2s, \ka12\().2s           // - a1 * y1
    smlsl2  v16.2d, v7.4s, \ka12\().4s           // - a2 * y2
    shrn    \out\().2s, v16.2d, #AUD_FLT_Q       // y = (int32_t)((acc + RND) >> 30)
    zip1    v18.2s, \in\().2s, v6.2s             // LEFT  {st[0], st[1]} := {x, x1}
    zip2    v19.2s, \in\().2s, v6.2s             // RIGHT {x, x1}
    zip1    v20.2s, \out\().2s, v7.2s            // LEFT  {st[2], st[3]} := {y, y1}
    zip2    v21.2s, \out\().2s, v7.2s            // RIGHT {y, y1}
    stp     d18, d20, [x0, #\bq_l]
    stp     d19, d21, [x0, #\bq_r]
.endm

    .text
    .balign 16
    .global am_pa_tap_neon
    .type   am_pa_tap_neon, %function
am_pa_tap_neon:
    /* ---- the coefficient pool (P5) ---- */
    adrp    x9, .Lpa_pool
    add     x9, x9, #:lo12:.Lpa_pool
    ldr     q31, [x9]                            // {RND, RND} (64-bit lanes)
    ldp     q24, q25, [x9, #16]                  // section 0: {b1,b1,b2,b2}, {a1,a1,a2,a2}
    ldp     q26, q27, [x9, #48]                  // section 1: the same
    ldp     d28, d29, [x9, #80]                  // {b0,b0} of section 0, of section 1
    ldp     d22, d23, [x9, #96]                  // the pole: {k0,k0}, {k1,k1}
    ldr     d30, [x9, #112]                      // the pole: {k2,k2}
    /* ---- pa_stage_output and the mix (P1-P3) ---- */
    ldr     d0, [x1, #AM_PAN_E_SAMPLE]           // bytes 0..3: the four samples (bytes 4..7 unused)
    ldur    d1, [x1, #AM_PAN_E_VOL]              // the four raw volumes
    sxtl    v0.8h, v0.8b                         // each sample as an int, in 16 bits
    movi    v2.4h, #0x7f
    and     v1.8b, v1.8b, v2.8b                  // masked = volume & 0x7F
    movi    v3.4h, #0x40
    umin    v1.4h, v1.4h, v3.4h                  // masked > 64 ? 64 : masked
    mul     v0.4h, v0.4h, v1.4h                  // sample x volume: -8192..8128, exact in 16 bits
    rev64   v1.4h, v0.4h                         // {s3, s2, s1, s0}
    add     v0.4h, v0.4h, v1.4h                  // lane 0 = s0 + s3 = LEFT, lane 1 = s1 + s2 = RIGHT (k_side {L,R,R,L}): -16384..16256
    sxtl    v0.4s, v0.4h                         // (int32_t)(int16_t)left, right
    shl     v0.2s, v0.2s, #AUD_FLT_SHIFT         // x = in << 12 (at most 2^26 in magnitude)
    /* ---- pa_filter: two sections, then the real pole (P4-P7) ---- */
    pa_biquad v0, v17, AM_PAN_BQ_L0, AM_PAN_BQ_R0, v24, v25, v28
    pa_biquad v17, v0, AM_PAN_BQ_L1, AM_PAN_BQ_R1, v26, v27, v29
    ldp     d4, d5, [x0, #AM_PAN_OP_L]           // {x1L, y1L}, {x1R, y1R}
    zip1    v6.2s, v4.2s, v5.2s                  // {x1L, x1R}
    zip2    v7.2s, v4.2s, v5.2s                  // {y1L, y1R}
    mov     v16.16b, v31.16b                     // acc = RND
    smlal   v16.2d, v0.2s, v22.2s                // + k0 * x
    smlal   v16.2d, v6.2s, v23.2s                // + k1 * op[0]
    smlsl   v16.2d, v7.2s, v30.2s                // - k2 * op[1]
    shrn    v17.2s, v16.2d, #AUD_FLT_Q           // y
    zip1    v18.2s, v0.2s, v17.2s                // LEFT  {op[0], op[1]} := {x, y}
    zip2    v19.2s, v0.2s, v17.2s                // RIGHT {x, y}
    stp     d18, d19, [x0, #AM_PAN_OP_L]
    /* ---- the output: (y + 2048) >> 12, the clamp, the narrowing (P8, P9) ---- */
    srshr   v17.2s, v17.2s, #AUD_FLT_SHIFT       // (y + (1 << 11)) >> 12, the sum formed without overflow
    mvni    v18.2s, #0x7f, msl #8                // -32768
    movi    v19.2s, #0x7f, msl #8                // 32767
    smax    v17.2s, v17.2s, v18.2s               // if (y < -32768) y = -32768
    smin    v17.2s, v17.2s, v19.2s               // if (y > 32767) y = 32767 (the two bounds are disjoint: the order is free)
    str     h17, [x2]                            // *fl = (int16_t)y LEFT
    mov     h18, v17.h[2]                        // the RIGHT lane's low halfword
    str     h18, [x3]                            // *fr
    ret
    .size   am_pa_tap_neon, . - am_pa_tap_neon

    .section .rodata
    .balign 16
.Lpa_pool:
    .quad   (1 << (AUD_FLT_Q - 1)), (1 << (AUD_FLT_Q - 1))                                   // +0   RND
    .word   AM_PA_K_BQ0_B1, AM_PA_K_BQ0_B1, AM_PA_K_BQ0_B2, AM_PA_K_BQ0_B2                   // +16  section 0
    .word   AM_PA_K_BQ0_A1, AM_PA_K_BQ0_A1, AM_PA_K_BQ0_A2, AM_PA_K_BQ0_A2                   // +32
    .word   AM_PA_K_BQ1_B1, AM_PA_K_BQ1_B1, AM_PA_K_BQ1_B2, AM_PA_K_BQ1_B2                   // +48  section 1
    .word   AM_PA_K_BQ1_A1, AM_PA_K_BQ1_A1, AM_PA_K_BQ1_A2, AM_PA_K_BQ1_A2                   // +64
    .word   AM_PA_K_BQ0_B0, AM_PA_K_BQ0_B0, AM_PA_K_BQ1_B0, AM_PA_K_BQ1_B0                   // +80  the two b0 pairs
    .word   AM_PA_K_OP_B0, AM_PA_K_OP_B0, AM_PA_K_OP_B1, AM_PA_K_OP_B1                       // +96  the pole's k0, k1
    .word   AM_PA_K_OP_A1, AM_PA_K_OP_A1, 0, 0                                               // +112 the pole's k2 (and padding)

#if defined(__linux__) && defined(__ELF__)
    .section .note.GNU-stack, "", %progbits      /* an aarch64 Linux host: no executable stack (no content, not allocated) */
#endif
