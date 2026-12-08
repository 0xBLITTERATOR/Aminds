/*
 * R0583 T-DEN-DIFF's DIRTY SHIM (specs/neon_paths.md revision 4, NP-5.8 (c), mutant MS22). TEST ONLY, host only.
 * AAPCS64 leaves the bits above a narrow argument's width unspecified; a compiled caller happens to pass them clean, so a kernel that read
 * them would pass every compiled-caller test. This shim is called as
 *   uint8_t r0583_den_dirty(const void *blk1, void *blk2, unsigned q, uint16_t c, uint64_t garbage)
 * and puts `garbage` into bits 32-63 of x2 (q) and bits 16-63 of x3 (c) before branching to the kernel, which must read only q's bit 0 and
 * c's low 16 bits. Model in force: Opus 5.5. Gate 3, 2026-12-08.
 */
    .text
    .balign 4
    .global r0583_den_dirty
    .type   r0583_den_dirty, %function
r0583_den_dirty:
    mov     w2, w2
    orr     x2, x2, x4, lsl #32
    and     x3, x3, #0xffff
    orr     x3, x3, x4, lsl #16
    b       am_den_spr_step_neon
    .size   r0583_den_dirty, . - r0583_den_dirty
#if defined(__linux__) && defined(__ELF__)
    .section .note.GNU-stack, "", %progbits
#endif
