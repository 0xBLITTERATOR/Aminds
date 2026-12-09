/*
 * am_den_neon.S - R0583 (ADR-0094, RATIFIED by Francesco 2026-12-08, "a: assembly, forma B (Recommended)", "a: ratifico (Recommended)";
 * releases/R0583_NEON_Paths/specs/neon_paths.md revision 4, NP-3, NP-5.8, NP-6.7). Denise's second translation unit: the sprite phase's
 * STEP 1 and STEP 2 for the eight converters at once, one lane per channel. AArch64 Advanced SIMD, integer only; assembled only where the build
 * defines AM_SIMD_NEON (the board images with AMINDS_SMP, whose cores all have FPEN set; an aarch64 host's machine libraries).
 *
 * THE CONTRACT IS THE SCALAR TEXT, den_spr_step_scalar in am_denise.c (NP-2.1): for EVERY state and argument this routine leaves the same
 * bytes and returns the same presence byte, reachable or not. The differentials (releases/R0583_NEON_Paths/tests/host/test_den_spr_neon.c)
 * run THIS file, assembled on the aarch64 host, against that text; the image runs the same instructions (NP-5.1 (ii)).
 *
 *   uint8_t am_den_spr_step_neon(const void *blk1, void *blk2, unsigned q, uint16_t c)       (am_den_neon_layout.h)
 *   x0 = block 1 (position, control, the two data words: 8 x 16 bits each; the armed bytes: 8 x 8 bits), read only
 *   x1 = block 2 (shifter a, shifter b: 8 x 16 bits each; the counter, the output code: 8 x 8 bits each), written on an even q only
 *   w2 = q (bit 0 only is read), w3 = c (the low 16 bits only are read): AAPCS64 leaves the bits above a narrow argument's width
 *        unspecified, so x2 and x3 are never read (NP-5.8 (c), mutant MS22)
 *   w0 = the presence byte
 * The offsets are the layout header's, pinned by _Static_assert in am_denise.c; this file names no structure member and defines no number.
 * Registers: v0-v7 and v16-v26, x9 - caller-saved under AAPCS64, so there is no prologue and no operand among the callee-saved registers 8 to 15 (NP-5.8 (c),
 * T-OBJ). Leaf: no call. No instruction here reads FPCR or writes FPSR (E10; every one is on tools/rpi4_fpsimd_permitted.txt with its page).
 * The exactness table, each instruction against the scalar line it computes (E1-E10 re-anchored, NP-5.8 (e)), is in
 * releases/R0583_NEON_Paths/docs/gate3/gate3_implementation_notes.txt section 3.
 */
#include "am_den_neon_layout.h"

    .text
    .balign 16
    .global am_den_spr_step_neon
    .type   am_den_spr_step_neon, %function
am_den_spr_step_neon:
    tbnz    w2, #0, 1f                           // an odd q: STEP 1 does not run, the codes HOLD (E8)
    /* ---- STEP 1, the eight converters at once (E1: no lane reads another) ---- */
    ldr     q0, [x0, #AM_DENN_B1_POS]            // position words
    ldr     q1, [x0, #AM_DENN_B1_CTL]            // control words
    ldr     q6, [x0, #AM_DENN_B1_DATA]           // data words (loaded unconditionally; only the matched lanes are used, E4)
    ldr     q7, [x0, #AM_DENN_B1_DATB]           // data b words
    ldr     d5, [x0, #AM_DENN_B1_ARMED]          // armed bytes
    ldr     q2, [x1, #AM_DENN_B2_SR_A]           // shifter a
    ldr     q3, [x1, #AM_DENN_B2_SR_B]           // shifter b
    ldr     d4, [x1, #AM_DENN_B2_LEFT]           // counters
    /* E2: hstart = ((position & 0x00FF) << 1) | (control & 1), per lane, in 16 bits */
    bic     v0.8h, #0xff, lsl #8                 // position & 0x00FF
    shl     v0.8h, v0.8h, #1                     // << 1 (at most 510: no bit lost)
    movi    v16.8h, #0x1
    and     v1.16b, v1.16b, v16.16b              // control & 1
    orr     v0.16b, v0.16b, v1.16b               // hstart
    /* E3: the match = armed != 0 && c == hstart, as a halfword mask */
    dup     v17.8h, w3                           // c, its low 16 bits in every lane
    cmeq    v0.8h, v0.8h, v17.8h                 // c == hstart: 0xFFFF / 0
    cmtst   v5.8b, v5.8b, v5.8b                  // armed != 0 (EVERY non-zero byte): 0xFF / 0
    sxtl    v5.8h, v5.8b                         // widened WITH SIGN: 0xFF -> 0xFFFF (a zero extension would give 0x00FF, MD17)
    and     v0.16b, v0.16b, v5.16b               // the match, halfword mask
    xtn     v18.8b, v0.8h                        // the match, byte mask (0xFFFF -> 0xFF)
    /* E4: the load - where the mask is set the shifters take the data words and the counter 16 */
    bit     v2.16b, v6.16b, v0.16b               // shifter a := data       where matched
    bit     v3.16b, v7.16b, v0.16b               // shifter b := data b     where matched
    movi    v19.8b, #0x10
    bit     v4.8b, v19.8b, v18.8b                // counter := 16           where matched
    /* E5: the shift gate, counter != 0 after the load */
    cmtst   v20.8b, v4.8b, v4.8b                 // active: 0xFF / 0 (bytes)
    sxtl    v21.8h, v20.8b                       // active, halfword mask
    /* E6: the output code from the shifters AFTER the load and BEFORE the shift: (b >> 15) << 1 | (a >> 15) */
    ushr    v22.8h, v3.8h, #15
    shl     v22.8h, v22.8h, #1
    ushr    v23.8h, v2.8h, #15
    orr     v22.16b, v22.16b, v23.16b
    xtn     v22.8b, v22.8h                       // 0..3 per lane, whole in a byte
    and     v22.8b, v22.8b, v20.8b               // 0 where the counter is 0: the scalar's else branch (E5)
    /* E7: the shift, where active; the counter decrements, where active */
    shl     v24.8h, v2.8h, #1                    // (uint16_t)(a << 1)
    shl     v25.8h, v3.8h, #1                    // (uint16_t)(b << 1)
    bit     v2.16b, v24.16b, v21.16b             // shifter a := a << 1     where active
    bit     v3.16b, v25.16b, v21.16b             // shifter b := b << 1     where active
    add     v4.8b, v4.8b, v20.8b                 // counter + 0xFF = counter - 1 (modulo 2^8) where active, + 0 elsewhere
    /* E9: the stores, the same bytes to the same places */
    str     q2, [x1, #AM_DENN_B2_SR_A]
    str     q3, [x1, #AM_DENN_B2_SR_B]
    str     d4, [x1, #AM_DENN_B2_LEFT]
    str     d22, [x1, #AM_DENN_B2_OUT]
    b       2f
1:  ldr     d22, [x1, #AM_DENN_B2_OUT]           // an odd q: the codes as the last even period left them
    /* ---- STEP 2, presence, every period (E8): bit n set where code n != 0 ---- */
2:  adrp    x9, .Lden_bits
    ldr     d26, [x9, #:lo12:.Lden_bits]         // { 1, 2, 4, ..., 128 }
    cmtst   v22.8b, v22.8b, v22.8b               // code != 0: 0xFF / 0
    and     v22.8b, v22.8b, v26.8b               // the lane's own bit
    addv    b22, v22.8b                          // distinct powers of two: the sum is the OR, no carry
    umov    w0, v22.b[0]
    ret
    .size   am_den_spr_step_neon, . - am_den_spr_step_neon

    .section .rodata
    .balign 8
.Lden_bits:
    .byte   1, 2, 4, 8, 16, 32, 64, 128

#if defined(__linux__) && defined(__ELF__)
    .section .note.GNU-stack, "", %progbits      /* an aarch64 Linux host: no executable stack (no content, not allocated) */
#endif
