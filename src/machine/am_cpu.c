#include "aminds/am_cpu.h"
#include <inttypes.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

am_status_t am_cpu_init(am_cpu_t *cpu)
{
    if (cpu == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    memset(cpu, 0, sizeof(*cpu));
    cpu->initialized = 1;
    return AM_OK;
}

am_status_t am_cpu_get_a7(const am_cpu_t *cpu, uint32_t *out_value)
{
    if (cpu == NULL || out_value == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!cpu->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    *out_value = ((cpu->sr & AM_CPU_SR_SUPERVISOR) != 0u) ? cpu->ssp : cpu->usp;
    return AM_OK;
}

am_status_t am_cpu_set_a7(am_cpu_t *cpu, uint32_t value)
{
    if (cpu == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!cpu->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    if ((cpu->sr & AM_CPU_SR_SUPERVISOR) != 0u) {
        cpu->ssp = value;
    } else {
        cpu->usp = value;
    }
    return AM_OK;
}

am_status_t am_cpu_reset(am_cpu_t *cpu, const am_memory_t *memory)
{
    am_status_t status;
    uint32_t new_ssp;
    uint32_t new_pc;

    if (cpu == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!cpu->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    status = am_memory_read32(memory, 0x00000000u, &new_ssp);
    if (status != AM_OK) {
        return status; /* propagates memory's own status, not forced */
    }
    status = am_memory_read32(memory, 0x00000004u, &new_pc);
    if (status != AM_OK) {
        return status;
    }

    /* Both reads succeeded: commit state. D0-D7, A0-A6 and usp are
     * deliberately left untouched - real MC68000 RESET does not
     * modify them. */
    cpu->ssp = new_ssp;
    cpu->pc = new_pc;
    cpu->sr = (uint16_t)(AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);
    return AM_OK;
}

am_status_t am_cpu_dump_state(const am_cpu_t *cpu, char *buffer,
                               size_t buffer_size)
{
    int written;

    if (cpu == NULL || buffer == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!cpu->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    written = snprintf(buffer, buffer_size,
        "D0=%08" PRIX32 " D1=%08" PRIX32 " D2=%08" PRIX32 " D3=%08" PRIX32
        " D4=%08" PRIX32 " D5=%08" PRIX32 " D6=%08" PRIX32 " D7=%08" PRIX32 "\n"
        "A0=%08" PRIX32 " A1=%08" PRIX32 " A2=%08" PRIX32 " A3=%08" PRIX32
        " A4=%08" PRIX32 " A5=%08" PRIX32 " A6=%08" PRIX32 "\n"
        "USP=%08" PRIX32 " SSP=%08" PRIX32 " PC=%08" PRIX32 " SR=%04" PRIX32 "\n",
        cpu->d[0], cpu->d[1], cpu->d[2], cpu->d[3],
        cpu->d[4], cpu->d[5], cpu->d[6], cpu->d[7],
        cpu->a[0], cpu->a[1], cpu->a[2], cpu->a[3], cpu->a[4], cpu->a[5], cpu->a[6],
        cpu->usp, cpu->ssp, cpu->pc, (uint32_t)cpu->sr);

    if (written < 0 || (size_t)written >= buffer_size) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    return AM_OK;
}

/*
 * Sets N and Z in cpu->sr from a computed 32-bit result, leaving every
 * other bit (V, C, the system byte, and the still-undefined X)
 * untouched. File-local: nothing outside am_cpu.c needs this yet,
 * and it is exercised immediately by handle_moveq below - not
 * speculative ahead-of-need surface (Manifest Sec 4.6), just avoiding
 * duplicating the same 3-line bit-mask block inline (Manifest Sec 6.5).
 */
static void set_nz_flags(am_cpu_t *cpu, uint32_t result)
{
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_N | AM_CPU_SR_Z));
    if ((result & 0x80000000u) != 0u) {
        cpu->sr |= AM_CPU_SR_N;
    }
    if (result == 0u) {
        cpu->sr |= AM_CPU_SR_Z;
    }
}

/*
 * BTST/BCHG/BCLR/BSET's own Z definition (R0243): "Z: Set if the bit
 * tested is zero. Cleared otherwise. N, V, C: Not affected." - the
 * FIRST mnemonic family in this project's own history where Z is NOT
 * "the result equals zero". set_nz_flags is deliberately not reused
 * here: it would compute Z from the wrong value (the modified result,
 * not the pre-modification tested bit) and would incorrectly touch N.
 * File-local: exercised immediately by handle_btst_dn_dn below.
 */
static void set_z_flag_from_tested_bit(am_cpu_t *cpu, int bit_is_zero)
{
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)AM_CPU_SR_Z);
    if (bit_is_zero) {
        cpu->sr |= AM_CPU_SR_Z;
    }
}

/*
 * Reads an address register's own current value, resolving the A7
 * alias correctly (R0022's am_cpu_get_a7): cpu->a[] holds only A0-A6
 * (7 entries) - indexing it directly with reg==7 would be an
 * out-of-bounds array access, not merely a semantic error. This is
 * the first private helper any memory-addressing-mode instruction
 * using an An register field must go through, starting with
 * MOVE.L (An),Dn (R0025) - every future addressing mode reusing An
 * (postincrement, predecrement, displacement, indexed) reuses this
 * same helper rather than re-deriving the A7 special case each time.
 * File-local: exercised immediately by handle_move_l_ai_dn below.
 */
static uint32_t read_address_register(const am_cpu_t *cpu, uint8_t reg)
{
    if (reg == 7u) {
        uint32_t value = 0u;
        (void)am_cpu_get_a7(cpu, &value); /* cannot fail: cpu already validated by the caller's own caller */
        return value;
    }
    return cpu->a[reg];
}

/*
 * Writes a new value into an address register, resolving the A7 alias
 * correctly (R0022's am_cpu_set_a7) - the write-side mirror of
 * read_address_register above. Introduced by R0029 - CPU Move
 * Postincrement: MOVE.L (An)+,Dn is the first instruction that must
 * WRITE BACK a new value into whichever An the opcode's own register
 * field selects (a naive cpu->a[reg] = value would be an out-of-bounds
 * array write when reg==7). Every future addressing mode that modifies
 * its own An (predecrement, and any future auto-indexing form) reuses
 * this helper rather than re-deriving the A7 write-back case each
 * time. File-local: exercised immediately by handle_move_l_pi_dn
 * below.
 */
static void write_address_register(am_cpu_t *cpu, uint8_t reg, uint32_t value)
{
    if (reg == 7u) {
        (void)am_cpu_set_a7(cpu, value); /* cannot fail: cpu already validated by the caller's own caller */
        return;
    }
    cpu->a[reg] = value;
}

/*
 * Returns the correct postincrement amount for a BYTE-sized operand,
 * resolving the real MC68000 A7 exception: A7 must always remain even
 * (word-aligned), so a byte-sized postincrement of A7 advances it by
 * 2, not 1 - every other register (A0-A6) always advances by exactly
 * 1. Introduced by R0031 - CPU Move Postincrement Byte/Word: deferred
 * explicitly (not silently assumed) by R0029 and R0030, both `.L`-
 * only, where the increment is uniformly 4 regardless of register and
 * this exception does not apply. WORD size needs no equivalent
 * helper: its own increment (2) is already even for every register,
 * identical to what A7's own byte-size exception produces, so
 * handle_move_w_pi_dn hardcodes a flat +2 directly rather than
 * calling through a helper with no actual conditional in it.
 * File-local: exercised immediately by handle_move_b_pi_dn below.
 */
static uint32_t postincrement_byte_amount(uint8_t reg)
{
    return (reg == 7u) ? 2u : 1u;
}

/*
 * Returns the correct predecrement amount for a BYTE-sized operand,
 * resolving the real MC68000 A7 exception on the DECREMENT side: A7
 * must always remain even, so a byte-sized predecrement of A7
 * decrements by 2, not 1 - every other register decrements by exactly
 * 1. Introduced by R0035 - CPU Move Predecrement Byte/Word.
 *
 * Deliberately a SEPARATE function from postincrement_byte_amount
 * above, even though the two compute an identical magnitude (2 for
 * reg==7, 1 otherwise) - per R0033's own explicit reasoning (see
 * AM_CPU_OPCODE_MOVE_L_PD_DN_MASK's own doc comment in am_cpu.h),
 * calling a function named for the opposite mechanism from a
 * predecrement handler would read as a copy-paste error at the call
 * site, even where the value happens to be correct. WORD size needs
 * no equivalent helper, the same reasoning postincrement_byte_amount's
 * own doc comment already gives. File-local: exercised immediately by
 * handle_move_b_pd_dn below.
 */
static uint32_t predecrement_byte_amount(uint8_t reg)
{
    return (reg == 7u) ? 2u : 1u;
}

/*
 * NOP handler. Byte-identical to R0004's original inline logic - a
 * pure refactor into the dispatch table (ADR-0007), not a behavior
 * change. memory and opcode are unused by NOP.
 */
static am_status_t handle_nop(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    (void)memory;
    (void)opcode;
    cpu->pc += 2u; /* opcode word only; NOP has no extension words */
    return AM_OK;
}

/*
 * MOVEQ handler (Motorola MC68000 Family Programmer's Reference
 * Manual): sign-extends the opcode's 8-bit immediate (bits 7-0) into
 * the destination data register (bits 11-9), sets N/Z from the
 * result, unconditionally clears V and C, leaves X and every other
 * register untouched. No extension words: pc advances by exactly 2.
 * See releases/R0005_CPU_Instruction_Decoding/specs/moveq_semantics.md.
 */
static am_status_t handle_moveq(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg;
    int32_t value;

    (void)memory;

    reg = (uint8_t)((opcode >> 9) & 0x07u);
    value = (int32_t)(int8_t)(opcode & 0x00FFu); /* sign-extend imm8 -> 32 bits */

    cpu->d[reg] = (uint32_t)value;
    set_nz_flags(cpu, (uint32_t)value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; MOVEQ has no extension words */
    return AM_OK;
}

/*
 * CLR.L handler (Motorola MC68000 Family Programmer's Reference
 * Manual): sets the destination data register to 0. N/Z are therefore
 * architecturally fixed (N=0, Z=1) - not data-dependent the way every
 * other handler's call to set_nz_flags is. The call is still reused
 * here, rather than hand-setting cpu->sr bits directly, so every
 * handler body follows the identical shape (Manifest Sec 6.5) - see
 * releases/R0006_CPU_Register_Direct_Instructions/specs/clr_semantics.md
 * for the fixed-vs-data-dependent distinction and its dedicated test.
 * V and C unconditionally cleared, X and every other register
 * untouched. No extension words: pc advances by exactly 2.
 */
static am_status_t handle_clr_l(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg;

    (void)memory;

    reg = (uint8_t)(opcode & 0x0007u);
    cpu->d[reg] = 0u;
    set_nz_flags(cpu, 0u);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; CLR.L has no extension words */
    return AM_OK;
}

/*
 * NOT.L handler (Motorola MC68000 Family Programmer's Reference
 * Manual): bitwise-complements the destination data register in
 * place. N/Z set from the complemented result, V and C unconditionally
 * cleared, X and every other register untouched. No extension words:
 * pc advances by exactly 2. See
 * releases/R0006_CPU_Register_Direct_Instructions/specs/not_semantics.md.
 */
static am_status_t handle_not_l(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg;
    uint32_t result;

    (void)memory;

    reg = (uint8_t)(opcode & 0x0007u);
    result = ~cpu->d[reg];
    cpu->d[reg] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; NOT.L has no extension words */
    return AM_OK;
}

/*
 * CLR.B / CLR.W handlers (Motorola MC68000 Family Programmer's
 * Reference Manual): R0006's own byte/word second wave. The result is
 * a fixed literal zero at every width, so N/Z are computed identically
 * to the `.L` form - no width-specific sign-extension is needed. Only
 * the destination register's own low byte/word is cleared; the upper
 * bits are preserved unchanged, the same two-sided partial-width idiom
 * MOVE.B/W Dn,Dn (R0009) and ADD.B/W Dn,Dn (R0013) established. See
 * AM_CPU_OPCODE_CLR_B_MASK's own doc comment in am_cpu.h for the full
 * derivation and rationale.
 */
static am_status_t handle_clr_b(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg;

    (void)memory;

    reg = (uint8_t)(opcode & 0x0007u);
    cpu->d[reg] = cpu->d[reg] & 0xFFFFFF00u;
    set_nz_flags(cpu, 0u);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; CLR.B has no extension words */
    return AM_OK;
}

static am_status_t handle_clr_w(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg;

    (void)memory;

    reg = (uint8_t)(opcode & 0x0007u);
    cpu->d[reg] = cpu->d[reg] & 0xFFFF0000u;
    set_nz_flags(cpu, 0u);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; CLR.W has no extension words */
    return AM_OK;
}

/*
 * NOT.B / NOT.W handlers (Motorola MC68000 Family Programmer's
 * Reference Manual): R0006's own byte/word second wave. Genuine narrow
 * bitwise complement plus sign-extension for N, mirroring ADD.B/W
 * Dn,Dn's own established idiom - the destination register's own
 * upper bits are preserved unchanged. See
 * AM_CPU_OPCODE_NOT_B_MASK's own doc comment in am_cpu.h for the full
 * derivation and rationale.
 */
static am_status_t handle_not_b(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg;
    uint8_t byte_result;

    (void)memory;

    reg = (uint8_t)(opcode & 0x0007u);
    byte_result = (uint8_t)(~(cpu->d[reg] & 0x000000FFu));
    cpu->d[reg] = (cpu->d[reg] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; NOT.B has no extension words */
    return AM_OK;
}

static am_status_t handle_not_w(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg;
    uint16_t word_result;

    (void)memory;

    reg = (uint8_t)(opcode & 0x0007u);
    word_result = (uint16_t)(~(cpu->d[reg] & 0x0000FFFFu));
    cpu->d[reg] = (cpu->d[reg] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; NOT.W has no extension words */
    return AM_OK;
}

/*
 * SWAP handler (Motorola MC68000 Family Programmer's Reference
 * Manual): exchanges the two 16-bit halves of the destination data
 * register. N/Z set from the resulting 32-bit value, V and C
 * unconditionally cleared, X and every other register untouched. No
 * size field (SWAP is architecturally a single form) and no extension
 * words: pc advances by exactly 2. See
 * releases/R0006_CPU_Register_Direct_Instructions/specs/swap_semantics.md.
 */
static am_status_t handle_swap(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg;
    uint32_t value;
    uint32_t result;

    (void)memory;

    reg = (uint8_t)(opcode & 0x0007u);
    value = cpu->d[reg];
    result = (uint32_t)((value << 16) | (value >> 16));
    cpu->d[reg] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; SWAP has no extension words */
    return AM_OK;
}

/*
 * EXT.W handler (Motorola MC68000 Family Programmer's Reference
 * Manual): sign-extends the LOW BYTE of the destination data register
 * (bits 7-0) into a 16-bit word, and overwrites ONLY the low word
 * (bits 15-0) of that register - bits 31-16 are real MC68000 behavior
 * left exactly as they were (EXT.W does not sign-extend into the
 * upper word; that is EXT.L's job, on a different source width).
 *
 * N/Z must reflect the 16-bit WORD result, not cpu->d[reg] after the
 * store below - the register's upper 16 bits are stale, unrelated
 * prior data and must not leak into either test. Widening
 * word_result to int32_t sign-extends bit 15 through bits 16-31, so
 * set_nz_flags' existing bit-31/zero test correctly evaluates the
 * WORD's own sign and zero-ness - the same widen-then-reuse idiom
 * handle_moveq already applies to its own narrower (8-bit) immediate.
 * See releases/R0007_CPU_Sign_Extension/specs/ext_semantics.md.
 *
 * V and C unconditionally cleared, X and every other register
 * untouched. No extension words: pc advances by exactly 2.
 */
static am_status_t handle_ext_w(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg;
    int16_t word_result;

    (void)memory;

    reg = (uint8_t)(opcode & 0x0007u);
    /* Source: the LOW BYTE of Dn only (bits 7-0). */
    word_result = (int16_t)(int8_t)(cpu->d[reg] & 0x000000FFu);

    /* Store: overwrite ONLY the low word; bits 31-16 survive untouched. */
    cpu->d[reg] = (cpu->d[reg] & 0xFFFF0000u) | (uint16_t)word_result;

    /* Flags: from the word value itself, NOT from cpu->d[reg] above. */
    set_nz_flags(cpu, (uint32_t)(int32_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; EXT.W has no extension words */
    return AM_OK;
}

/*
 * EXT.L handler (Motorola MC68000 Family Programmer's Reference
 * Manual): sign-extends the LOW WORD of the destination data register
 * (bits 15-0) into a 32-bit value and overwrites the ENTIRE register.
 * N/Z set from the resulting full 32-bit value - ordinary
 * set_nz_flags usage, identical in shape to CLR.L/NOT.L/SWAP, with no
 * stale-bits subtlety (unlike EXT.W, above). V and C unconditionally
 * cleared, X and every other register untouched. No extension words:
 * pc advances by exactly 2. See
 * releases/R0007_CPU_Sign_Extension/specs/ext_semantics.md.
 */
static am_status_t handle_ext_l(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg;
    int32_t result;

    (void)memory;

    reg = (uint8_t)(opcode & 0x0007u);
    /* Source: the LOW WORD of Dn only (bits 15-0). */
    result = (int32_t)(int16_t)(cpu->d[reg] & 0x0000FFFFu);

    cpu->d[reg] = (uint32_t)result; /* overwrites the entire register */
    set_nz_flags(cpu, (uint32_t)result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; EXT.L has no extension words */
    return AM_OK;
}

/*
 * MOVE.L Dn,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): copies the 32-bit value of the SOURCE data
 * register (bits 2-0) into the DESTINATION data register (bits
 * 11-9), unmodified. This project's first instruction that reads one
 * register and writes a DIFFERENT one - every prior handler read
 * and/or wrote exactly one register identified by a single opcode
 * field. Source register is left completely unchanged (a copy, not
 * an exchange - contrast with SWAP). If reg_src == reg_dst (e.g.
 * MOVE.L D3,D3, a legal if degenerate real encoding), the copy is a
 * natural no-op on the value; nothing special-cased.
 *
 * N/Z set from the copied value, V and C unconditionally cleared, X
 * and every other register untouched. No extension words: pc
 * advances by exactly 2. See
 * releases/R0008_CPU_Register_To_Register_Move/specs/move_semantics.md.
 */
static am_status_t handle_move_l_dn_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint32_t value;

    (void)memory;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    value = cpu->d[reg_src];
    cpu->d[reg_dst] = value;
    set_nz_flags(cpu, value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; MOVE.L Dn,Dn has no extension words */
    return AM_OK;
}

/*
 * MOVE.B Dn,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): copies the LOW BYTE (bits 7-0) of the SOURCE
 * data register into the LOW BYTE of the DESTINATION data register.
 * Bits 31-8 of the destination survive completely untouched - real
 * MC68000 behavior; MOVE.B never sign- or zero-extends its stored
 * result, unlike EXT (R0007). The source register's own upper 24 bits
 * are stale, unrelated data and must not leak into the copied value
 * or into N/Z.
 *
 * N/Z must reflect the 8-bit BYTE value actually moved - not
 * cpu->d[reg_dst] after the store (whose upper 24 bits are the
 * destination's own stale data). Widening the byte to int32_t for the
 * set_nz_flags call only mirrors the byte's own sign/zero-ness onto
 * bit 31 / "== 0" - the same widen-for-flags-only idiom handle_ext_w
 * already applies (R0007). The value actually STORED below is the
 * plain, unmodified byte - never sign-extended: only the FLAG
 * computation borrows EXT's trick, the stored result does not.
 *
 * V and C unconditionally cleared, X and every other register
 * untouched. No extension words: pc advances by exactly 2. See
 * releases/R0009_CPU_Move_Byte_Word/specs/move_semantics_bw.md.
 */
static am_status_t handle_move_b_dn_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint8_t byte_result;

    (void)memory;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    /* Source: the LOW BYTE of the source Dn only (bits 7-0). */
    byte_result = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    /* Store: overwrite ONLY the low byte of the destination; bits
     * 31-8 survive untouched (masked-preserve idiom, EXT.W's shape). */
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;

    /* Flags: from the byte's own sign/zero-ness (widen-for-flags-only
     * idiom) - NOT from the stored cpu->d[reg_dst], and the stored
     * value above is NOT sign-extended. */
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; MOVE.B Dn,Dn has no extension words */
    return AM_OK;
}

/*
 * MOVE.W Dn,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): identical shape to handle_move_b_dn_dn, one size
 * class wider - copies the LOW WORD (bits 15-0) of the SOURCE data
 * register into the LOW WORD of the DESTINATION data register. Bits
 * 31-16 of the destination survive untouched; the source's own upper
 * 16 bits never leak into the copied value or N/Z. As with MOVE.B,
 * flags reflect the WORD value via the widen-for-flags-only idiom,
 * but the value actually stored is the plain unmodified word, never
 * sign-extended (unlike EXT.L, which sign-extends the low word into
 * the FULL register - MOVE.W only ever touches its own 16 bits).
 *
 * V and C unconditionally cleared, X and every other register
 * untouched. No extension words: pc advances by exactly 2. See
 * releases/R0009_CPU_Move_Byte_Word/specs/move_semantics_bw.md.
 */
static am_status_t handle_move_w_dn_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint16_t word_result;

    (void)memory;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    /* Source: the LOW WORD of the source Dn only (bits 15-0). */
    word_result = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    /* Store: overwrite ONLY the low word of the destination; bits
     * 31-16 survive untouched. */
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;

    /* Flags: from the word's own sign/zero-ness - the stored value
     * above is NOT sign-extended. */
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; MOVE.W Dn,Dn has no extension words */
    return AM_OK;
}

/*
 * MOVE.L (An),Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the CPU Architecture milestone's first memory-
 * addressing-mode instruction. Reads the source address register's
 * own current value (via read_address_register, correctly resolving
 * A7's own usp/ssp alias rather than indexing cpu->a[] directly), then
 * fetches a 32-bit value from Memory at that address and stores it
 * into the destination Dn - otherwise identical to handle_move_l_dn_dn's
 * own N/Z/V/C shape (R0008). The address register itself is NEVER
 * modified (no side effect on An - that is postincrement/predecrement
 * addressing's own distinct future behavior, not plain indirect's).
 *
 * On a failed Memory read (address out of range), cpu is left
 * completely unmodified and the failure status is propagated - the
 * same non-partial-update discipline every prior handler-initiated
 * Memory access has honored (R0020's BRA, R0022's BSR/RTS). See
 * releases/R0025_CPU_Move_Address_Register_Indirect/specs/move_ai_semantics.md.
 */
static am_status_t handle_move_l_ai_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint32_t address;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_src);

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change */
    }

    cpu->d[reg_dst] = value;
    set_nz_flags(cpu, value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; MOVE.L (An),Dn has no extension words */
    return AM_OK;
}

/*
 * MOVE.L Dn,(An) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the reverse of handle_move_l_ai_dn above - the
 * first MOVE handler whose destination is Memory, and the first MOVE
 * handler to itself call am_memory_write32 (R0022's BSR was the
 * project's own first handler-initiated Memory write; this is MOVE's
 * own first). Reuses read_address_register unchanged, now resolving
 * the DESTINATION'S own address register (A7 aliasing applies
 * identically regardless of which role - source or destination - the
 * register plays).
 *
 * Value and address are both computed into local variables before the
 * write is attempted; cpu is touched only after the write succeeds -
 * the same non-partial-update discipline handle_bsr's own push
 * already established. am_memory_write32 itself checks bounds before
 * writing any byte (confirmed by reading its own implementation), so
 * a failed write never partially modifies Memory either.
 *
 * CCR: N/Z from the MOVED value (computed from the source register,
 * same as always), V/C unconditionally cleared, X unaffected -
 * identical shape to every other MOVE handler; the destination being
 * Memory instead of a register doesn't change which value the flags
 * reflect. See
 * releases/R0026_CPU_Move_To_Address_Register_Indirect/specs/move_dn_ai_semantics.md.
 */
static am_status_t handle_move_l_dn_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst_an;
    uint8_t reg_src;
    uint32_t address;
    uint32_t value;
    am_status_t status;

    reg_dst_an = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    value = cpu->d[reg_src];
    address = read_address_register(cpu, reg_dst_an);

    status = am_memory_write32(memory, address, value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the write failed before any state change */
    }

    set_nz_flags(cpu, value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; MOVE.L Dn,(An) has no extension words */
    return AM_OK;
}

/*
 * MOVE.B (An),Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0025's own handle_move_l_ai_dn, narrowed to a
 * single byte, combined with MOVE.B Dn,Dn's own (handle_move_b_dn_dn,
 * R0009) two-sided partial-width write idiom. Reads the source address
 * register's own current value (read_address_register, A7-aware),
 * fetches a single byte from Memory at that address via the project's
 * first byte-granular Memory primitive (am_memory_read8), and writes
 * it into ONLY the destination Dn's own low byte - bits 31-8 survive
 * untouched, the reverse of MOVE.L (An),Dn's full-register overwrite.
 *
 * On a failed Memory read, cpu is left completely unmodified - the
 * same non-partial-update discipline every prior handler-initiated
 * Memory access has honored. See
 * releases/R0027_CPU_Move_Address_Register_Indirect_Byte_Word/specs/move_ai_dn_semantics_bw.md.
 */
static am_status_t handle_move_b_ai_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint32_t address;
    uint8_t byte_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_src);

    status = am_memory_read8(memory, address, &byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change */
    }

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; MOVE.B (An),Dn has no extension words */
    return AM_OK;
}

/*
 * MOVE.W (An),Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): identical shape to handle_move_b_ai_dn, one size
 * class wider - fetches a 16-bit value from Memory via the
 * already-existing am_memory_read16 (no new Memory primitive needed
 * for this size, unlike the byte form) and writes it into only the
 * destination Dn's own low word; bits 31-16 survive untouched. See
 * releases/R0027_CPU_Move_Address_Register_Indirect_Byte_Word/specs/move_ai_dn_semantics_bw.md.
 */
static am_status_t handle_move_w_ai_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint32_t address;
    uint16_t word_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_src);

    status = am_memory_read16(memory, address, &word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change */
    }

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; MOVE.W (An),Dn has no extension words */
    return AM_OK;
}

/*
 * MOVE.B Dn,(An) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0026's own handle_move_l_dn_ai, narrowed to a
 * single byte, combined with MOVE.B Dn,Dn's own (handle_move_b_dn_dn,
 * R0009) source-side narrowing. Resolves the destination address
 * register's own current value (read_address_register, A7-aware),
 * extracts only the source Dn's own low byte, and writes that single
 * byte to Memory via am_memory_write8 (R0027) - no partial-width
 * preserve is needed on the Memory side, unlike handle_move_b_ai_dn's
 * own destination-register write: a byte write to Memory fully
 * determines every byte it touches.
 *
 * Value and address are both computed into local variables before the
 * write is attempted; cpu is touched only after the write succeeds -
 * the same non-partial-update discipline handle_move_l_dn_ai's own
 * write already established. See
 * releases/R0028_CPU_Move_To_Address_Register_Indirect_Byte_Word/specs/move_dn_ai_semantics_bw.md.
 */
static am_status_t handle_move_b_dn_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst_an;
    uint8_t reg_src;
    uint32_t address;
    uint8_t byte_value;
    am_status_t status;

    reg_dst_an = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    byte_value = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);
    address = read_address_register(cpu, reg_dst_an);

    status = am_memory_write8(memory, address, byte_value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the write failed before any state change */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; MOVE.B Dn,(An) has no extension words */
    return AM_OK;
}

/*
 * MOVE.W Dn,(An) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): identical shape to handle_move_b_dn_ai, one size
 * class wider - extracts the source Dn's own low word and writes it
 * to Memory via the already-existing am_memory_write16 (R0004). See
 * releases/R0028_CPU_Move_To_Address_Register_Indirect_Byte_Word/specs/move_dn_ai_semantics_bw.md.
 */
static am_status_t handle_move_w_dn_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst_an;
    uint8_t reg_src;
    uint32_t address;
    uint16_t word_value;
    am_status_t status;

    reg_dst_an = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    word_value = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);
    address = read_address_register(cpu, reg_dst_an);

    status = am_memory_write16(memory, address, word_value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the write failed before any state change */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; MOVE.W Dn,(An) has no extension words */
    return AM_OK;
}

/*
 * MOVE.L (An)+,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the project's first Address Register Indirect
 * with Postincrement instruction. Resolves the source address
 * register's own CURRENT value (read_address_register, A7-aware),
 * fetches a 32-bit value from Memory at that address, and - only on a
 * successful read - stores the value into the destination Dn AND
 * increments the source address register by 4 (the operand's own
 * size in bytes) via write_address_register (also A7-aware). The
 * increment uses the address computed BEFORE the read, never a value
 * that could have been mutated by the read itself.
 *
 * On a failed Memory read, cpu is left completely unmodified - the
 * address register is explicitly NOT incremented, the same non-
 * partial-update discipline every prior handler-initiated Memory
 * access has honored (R0025's own MOVE.L (An),Dn among them). See
 * releases/R0029_CPU_Move_Postincrement/specs/move_pi_dn_semantics.md.
 */
static am_status_t handle_move_l_pi_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t address;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_src_an);

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change - the address register is NOT incremented */
    }

    cpu->d[reg_dst] = value;
    write_address_register(cpu, reg_src_an, address + 4u);
    set_nz_flags(cpu, value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; MOVE.L (An)+,Dn has no extension words */
    return AM_OK;
}

/*
 * MOVE.L Dn,(An)+ handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the reverse of handle_move_l_pi_dn above -
 * destination is Memory (via An, postincremented after a successful
 * write) rather than a register. Combines handle_move_l_dn_ai's own
 * (R0026) write-path discipline with write_address_register (R0029),
 * reused unchanged - no new mechanism of its own.
 *
 * Value and address (An's CURRENT value, via read_address_register)
 * are both computed into locals before the write is attempted; only
 * on success is the address register incremented by 4 (via
 * write_address_register). On a failed write, cpu is left completely
 * unmodified - the address register is NOT incremented. See
 * releases/R0030_CPU_Move_Postincrement_Write/specs/move_dn_pi_semantics.md.
 */
static am_status_t handle_move_l_dn_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst_an;
    uint8_t reg_src;
    uint32_t address;
    uint32_t value;
    am_status_t status;

    reg_dst_an = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    value = cpu->d[reg_src];
    address = read_address_register(cpu, reg_dst_an);

    status = am_memory_write32(memory, address, value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the write failed before any state change - the address register is NOT incremented */
    }

    write_address_register(cpu, reg_dst_an, address + 4u);
    set_nz_flags(cpu, value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; MOVE.L Dn,(An)+ has no extension words */
    return AM_OK;
}

/*
 * MOVE.B (An)+,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0029's own handle_move_l_pi_dn, narrowed to a
 * single byte, combined with MOVE.B (An),Dn's own (handle_move_b_ai_dn,
 * R0027) two-sided partial-width write idiom. THE FIRST HANDLER TO
 * IMPLEMENT THE REAL A7 BYTE-SIZE POSTINCREMENT EXCEPTION: the
 * increment amount comes from postincrement_byte_amount, not a flat
 * +1, so A7 correctly advances by 2 (staying word-aligned) while every
 * other register advances by 1.
 *
 * On a failed read, cpu is completely unmodified - the address
 * register is NOT incremented. See
 * releases/R0031_CPU_Move_Postincrement_Byte_Word/specs/move_pi_dn_semantics_bw.md.
 */
static am_status_t handle_move_b_pi_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t address;
    uint8_t byte_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_src_an);

    status = am_memory_read8(memory, address, &byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change - the address register is NOT incremented */
    }

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    write_address_register(cpu, reg_src_an, address + postincrement_byte_amount(reg_src_an));
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; MOVE.B (An)+,Dn has no extension words */
    return AM_OK;
}

/*
 * MOVE.W (An)+,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): identical shape to handle_move_b_pi_dn, one size
 * class wider. WORD size needs no A7 exception - the increment (2) is
 * already even for every register, so this handler hardcodes a flat
 * +2 rather than calling postincrement_byte_amount (which has no
 * meaningful answer for a non-byte width). See
 * releases/R0031_CPU_Move_Postincrement_Byte_Word/specs/move_pi_dn_semantics_bw.md.
 */
static am_status_t handle_move_w_pi_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t address;
    uint16_t word_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_src_an);

    status = am_memory_read16(memory, address, &word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change - the address register is NOT incremented */
    }

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    write_address_register(cpu, reg_src_an, address + 2u);
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; MOVE.W (An)+,Dn has no extension words */
    return AM_OK;
}

/*
 * MOVE.B Dn,(An)+ handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0030's own handle_move_l_dn_pi, narrowed to a
 * single byte, combined with MOVE.B Dn,(An)'s own (handle_move_b_dn_ai,
 * R0028) source-side narrowing. Reuses postincrement_byte_amount
 * (R0031) unchanged, now on the DESTINATION register - the first
 * REUSE of that helper rather than a re-derivation, confirming it was
 * built generally enough.
 *
 * On a failed write, cpu is completely unmodified - the address
 * register is NOT incremented. See
 * releases/R0032_CPU_Move_Postincrement_Write_Byte_Word/specs/move_dn_pi_semantics_bw.md.
 */
static am_status_t handle_move_b_dn_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst_an;
    uint8_t reg_src;
    uint32_t address;
    uint8_t byte_value;
    am_status_t status;

    reg_dst_an = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    byte_value = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);
    address = read_address_register(cpu, reg_dst_an);

    status = am_memory_write8(memory, address, byte_value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the write failed before any state change - the address register is NOT incremented */
    }

    write_address_register(cpu, reg_dst_an, address + postincrement_byte_amount(reg_dst_an));
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; MOVE.B Dn,(An)+ has no extension words */
    return AM_OK;
}

/*
 * MOVE.W Dn,(An)+ handler (Motorola MC68000 Family Programmer's
 * Reference Manual): identical shape to handle_move_b_dn_pi, one size
 * class wider. WORD size needs no A7 exception - hardcodes a flat +2,
 * matching handle_move_w_pi_dn's own established style. See
 * releases/R0032_CPU_Move_Postincrement_Write_Byte_Word/specs/move_dn_pi_semantics_bw.md.
 */
static am_status_t handle_move_w_dn_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst_an;
    uint8_t reg_src;
    uint32_t address;
    uint16_t word_value;
    am_status_t status;

    reg_dst_an = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    word_value = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);
    address = read_address_register(cpu, reg_dst_an);

    status = am_memory_write16(memory, address, word_value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the write failed before any state change - the address register is NOT incremented */
    }

    write_address_register(cpu, reg_dst_an, address + 2u);
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; MOVE.W Dn,(An)+ has no extension words */
    return AM_OK;
}

/*
 * MOVE.L -(An),Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the project's first Address Register Indirect
 * with Predecrement instruction. DECREMENT-BEFORE-ACCESS, the mirror
 * image of postincrement's own access-before-increment
 * (handle_move_l_pi_dn, R0029): the NEW (already-decremented) address
 * is computed first and is the address the Memory read is performed
 * at - never the OLD address. Only on a successful read are both
 * cpu->d[] and the address register (via write_address_register, now
 * holding the decremented value) committed. On a failed read, cpu is
 * completely unmodified - the address register is NOT decremented.
 * See
 * releases/R0033_CPU_Move_Predecrement/specs/move_pd_dn_semantics.md.
 */
static am_status_t handle_move_l_pd_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t new_address;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_src_an) - 4u;

    status = am_memory_read32(memory, new_address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change - the address register is NOT decremented */
    }

    cpu->d[reg_dst] = value;
    write_address_register(cpu, reg_src_an, new_address);
    set_nz_flags(cpu, value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; MOVE.L -(An),Dn has no extension words */
    return AM_OK;
}

/*
 * MOVE.L Dn,-(An) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the reverse of handle_move_l_pd_dn above -
 * destination is Memory (via An, predecremented BEFORE a successful
 * write) rather than a register. Combines handle_move_l_dn_ai's own
 * (R0026) write-path discipline with handle_move_l_pd_dn's own
 * (R0033) decrement-before-access ordering - no new mechanism of its
 * own.
 *
 * The new (already-decremented) address is computed into a local
 * BEFORE the write is attempted; only on success are both the address
 * register (via write_address_register, now holding the decremented
 * value) committed. On a failed write, cpu AND memory are both left
 * completely unmodified - the address register is NOT decremented.
 * See
 * releases/R0034_CPU_Move_Predecrement_Write/specs/move_dn_pd_semantics.md.
 */
static am_status_t handle_move_l_dn_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst_an;
    uint8_t reg_src;
    uint32_t new_address;
    uint32_t value;
    am_status_t status;

    reg_dst_an = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    value = cpu->d[reg_src];
    new_address = read_address_register(cpu, reg_dst_an) - 4u;

    status = am_memory_write32(memory, new_address, value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the write failed before any state change - the address register is NOT decremented */
    }

    write_address_register(cpu, reg_dst_an, new_address);
    set_nz_flags(cpu, value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; MOVE.L Dn,-(An) has no extension words */
    return AM_OK;
}

/*
 * MOVE.B -(An),Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0033's own handle_move_l_pd_dn, narrowed to a
 * single byte, combined with MOVE.B (An),Dn's own (handle_move_b_ai_dn,
 * R0027) two-sided partial-width write idiom. THE FIRST HANDLER TO
 * IMPLEMENT THE REAL A7 BYTE-SIZE PREDECREMENT EXCEPTION: the
 * decrement amount comes from predecrement_byte_amount (a FRESH
 * helper, deliberately not a reuse of postincrement_byte_amount - see
 * predecrement_byte_amount's own doc comment above), so A7 correctly
 * decrements by 2 while every other register decrements by 1.
 *
 * On a failed read, cpu is completely unmodified - the address
 * register is NOT decremented. See
 * releases/R0035_CPU_Move_Predecrement_Byte_Word/specs/move_pd_dn_semantics_bw.md.
 */
static am_status_t handle_move_b_pd_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t new_address;
    uint8_t byte_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_src_an) - predecrement_byte_amount(reg_src_an);

    status = am_memory_read8(memory, new_address, &byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change - the address register is NOT decremented */
    }

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    write_address_register(cpu, reg_src_an, new_address);
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; MOVE.B -(An),Dn has no extension words */
    return AM_OK;
}

/*
 * MOVE.W -(An),Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): identical shape to handle_move_b_pd_dn, one size
 * class wider. WORD size needs no A7 exception - hardcodes a flat -2,
 * matching handle_move_w_pi_dn's own established style. See
 * releases/R0035_CPU_Move_Predecrement_Byte_Word/specs/move_pd_dn_semantics_bw.md.
 */
static am_status_t handle_move_w_pd_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t new_address;
    uint16_t word_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_src_an) - 2u;

    status = am_memory_read16(memory, new_address, &word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change - the address register is NOT decremented */
    }

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    write_address_register(cpu, reg_src_an, new_address);
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; MOVE.W -(An),Dn has no extension words */
    return AM_OK;
}

/*
 * MOVE.B Dn,-(An) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0034's own handle_move_l_dn_pd, narrowed to a
 * single byte, combined with MOVE.B Dn,(An)'s own (handle_move_b_dn_ai,
 * R0028) source-side narrowing. Reuses predecrement_byte_amount
 * (R0035) unchanged, now on the DESTINATION register - the write-side
 * reuse, mirroring R0032's own reuse of postincrement_byte_amount.
 *
 * On a failed write, cpu AND memory are both left completely
 * unmodified - the address register is NOT decremented. See
 * releases/R0036_CPU_Move_Predecrement_Write_Byte_Word/specs/move_dn_pd_semantics_bw.md.
 */
static am_status_t handle_move_b_dn_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst_an;
    uint8_t reg_src;
    uint32_t new_address;
    uint8_t byte_value;
    am_status_t status;

    reg_dst_an = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    byte_value = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);
    new_address = read_address_register(cpu, reg_dst_an) - predecrement_byte_amount(reg_dst_an);

    status = am_memory_write8(memory, new_address, byte_value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the write failed before any state change - the address register is NOT decremented */
    }

    write_address_register(cpu, reg_dst_an, new_address);
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; MOVE.B Dn,-(An) has no extension words */
    return AM_OK;
}

/*
 * MOVE.W Dn,-(An) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): identical shape to handle_move_b_dn_pd, one size
 * class wider. WORD size needs no A7 exception - hardcodes a flat -2,
 * matching handle_move_w_dn_pi's own established style. See
 * releases/R0036_CPU_Move_Predecrement_Write_Byte_Word/specs/move_dn_pd_semantics_bw.md.
 */
static am_status_t handle_move_w_dn_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst_an;
    uint8_t reg_src;
    uint32_t new_address;
    uint16_t word_value;
    am_status_t status;

    reg_dst_an = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    word_value = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);
    new_address = read_address_register(cpu, reg_dst_an) - 2u;

    status = am_memory_write16(memory, new_address, word_value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the write failed before any state change - the address register is NOT decremented */
    }

    write_address_register(cpu, reg_dst_an, new_address);
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; MOVE.W Dn,-(An) has no extension words */
    return AM_OK;
}

/*
 * MOVE.L (d16,An),Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the project's first Address Register Indirect
 * with Displacement instruction. Reads a 16-bit extension word at
 * pc+2, sign-extends it, adds it to An's own value (read_address_
 * register, unchanged reuse), and fetches the resulting effective
 * address's own long value into Dn. Two sequential fallible Memory
 * reads: on EITHER failure, cpu is left completely unmodified - pc is
 * NOT advanced even if the extension word was already read, since
 * nothing commits until BOTH reads succeed. See
 * AM_CPU_OPCODE_MOVE_L_DI_DN_MASK's own doc comment in am_cpu.h for
 * the full derivation and rationale.
 */
static am_status_t handle_move_l_di_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    cpu->d[reg_dst] = value;
    set_nz_flags(cpu, value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

/*
 * MOVE.L Dn,(d16,An) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the reverse of handle_move_l_di_dn above - the
 * destination is Memory (at An+displacement) instead of a register.
 * Combines R0026's own handler-initiated write-path discipline with
 * R0037's own extension-word-read-then-sign-extend-then-add
 * computation, now applied to the DESTINATION address. An is only
 * READ (read_address_register, unchanged), never written back. See
 * AM_CPU_OPCODE_MOVE_L_DN_DI_MASK's own doc comment in am_cpu.h for
 * the full derivation and rationale.
 */
static am_status_t handle_move_l_dn_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst_an;
    uint8_t reg_src;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint32_t value;
    am_status_t status;

    reg_dst_an = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_dst_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);
    value = cpu->d[reg_src];

    status = am_memory_write32(memory, address, value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    set_nz_flags(cpu, value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

/*
 * MOVE.B (d16,An),Dn / MOVE.W (d16,An),Dn handlers (Motorola MC68000
 * Family Programmer's Reference Manual): R0037's own byte/word second
 * wave - combine R0037's own extension-word-read-then-sign-extend-
 * then-add computation with R0009's own two-sided partial-width write
 * idiom (destination Dn's stale upper bits preserved). See
 * AM_CPU_OPCODE_MOVE_B_DI_DN_MASK's own doc comment in am_cpu.h for
 * the full derivation and rationale.
 */
static am_status_t handle_move_b_di_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint8_t byte_value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read8(memory, address, &byte_value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_value;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_move_w_di_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint16_t word_value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read16(memory, address, &word_value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_value;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

/*
 * MOVE.B Dn,(d16,An) / MOVE.W Dn,(d16,An) handlers (Motorola MC68000
 * Family Programmer's Reference Manual): R0038's own byte/word second
 * wave - combine R0038's own extension-word-read-then-sign-extend-
 * then-add computation (applied to the destination address) with
 * R0028's own source-side narrowing idiom. See
 * AM_CPU_OPCODE_MOVE_B_DN_DI_MASK's own doc comment in am_cpu.h for
 * the full derivation and rationale.
 */
static am_status_t handle_move_b_dn_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst_an;
    uint8_t reg_src;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint8_t byte_value;
    am_status_t status;

    reg_dst_an = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_dst_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);
    byte_value = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    status = am_memory_write8(memory, address, byte_value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_move_w_dn_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst_an;
    uint8_t reg_src;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint16_t word_value;
    am_status_t status;

    reg_dst_an = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_dst_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);
    word_value = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    status = am_memory_write16(memory, address, word_value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

/*
 * MOVE.L (d8,An,Xn),Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): decodes the brief-format extension word's own
 * sub-fields (index register type/number, W/L size, 8-bit
 * displacement) and computes An + Xn(sign-extended per its own size
 * bit) + d8 as a three-term sum. See
 * AM_CPU_OPCODE_MOVE_L_IX_DN_MASK's own doc comment in am_cpu.h for
 * the full derivation, the brief-extension-word bit layout, and the
 * Musashi cross-check.
 */
static am_status_t handle_move_l_ix_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    cpu->d[reg_dst] = value;
    set_nz_flags(cpu, value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

/*
 * MOVE.L Dn,(d8,An,Xn) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the reverse of handle_move_l_ix_dn above - the
 * destination is Memory (at An+Xn+d8) instead of a register. Combines
 * R0026's own handler-initiated write-path discipline with R0041's
 * own brief-extension-word-decode-plus-three-term-sum computation,
 * now applied to the DESTINATION address. See
 * AM_CPU_OPCODE_MOVE_L_DN_IX_MASK's own doc comment in am_cpu.h for
 * the full derivation and rationale.
 */
static am_status_t handle_move_l_dn_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst_an;
    uint8_t reg_src;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint32_t value;
    am_status_t status;

    reg_dst_an = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_dst_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);
    value = cpu->d[reg_src];

    status = am_memory_write32(memory, address, value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    set_nz_flags(cpu, value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

/*
 * MOVE.B (d8,An,Xn),Dn / MOVE.W (d8,An,Xn),Dn handlers (Motorola
 * MC68000 Family Programmer's Reference Manual): R0041's own
 * byte/word read wave - combine R0041's own extension-word-decode-
 * plus-three-term-sum computation with R0009's own two-sided
 * partial-width write idiom. See AM_CPU_OPCODE_MOVE_B_IX_DN_MASK's
 * own doc comment in am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_move_b_ix_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint8_t byte_value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read8(memory, address, &byte_value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_value;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

static am_status_t handle_move_w_ix_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint16_t word_value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read16(memory, address, &word_value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_value;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

/*
 * MOVE.B Dn,(d8,An,Xn) / MOVE.W Dn,(d8,An,Xn) handlers (Motorola
 * MC68000 Family Programmer's Reference Manual): R0042's own
 * byte/word write wave - combine R0028's own source-side narrowing
 * write idiom with R0042's own extension-word-decode-plus-three-term-
 * sum computation, applied to the destination address. See
 * AM_CPU_OPCODE_MOVE_B_DN_IX_MASK's own doc comment in am_cpu.h for
 * the full derivation and rationale.
 */
static am_status_t handle_move_b_dn_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst_an;
    uint8_t reg_src;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint8_t byte_value;
    am_status_t status;

    reg_dst_an = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_dst_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);
    byte_value = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    status = am_memory_write8(memory, address, byte_value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

static am_status_t handle_move_w_dn_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst_an;
    uint8_t reg_src;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint16_t word_value;
    am_status_t status;

    reg_dst_an = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_dst_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);
    word_value = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    status = am_memory_write16(memory, address, word_value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

/*
 * MOVE.L (xxx).W,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the project's first addressing-mode handler with
 * NO register read for its own address computation - the effective
 * address is simply the extension word, sign-extended to 32 bits. See
 * AM_CPU_OPCODE_MOVE_L_AW_DN_MASK's own doc comment in am_cpu.h for
 * the full derivation and rationale.
 */
static am_status_t handle_move_l_aw_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint32_t address;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    cpu->d[reg_dst] = value;
    set_nz_flags(cpu, value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit absolute-address extension word */
    return AM_OK;
}

/*
 * MOVE.L Dn,(xxx).W handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the reverse direction of handle_move_l_aw_dn -
 * no register read for the DESTINATION address computation either,
 * the extension word sign-extended to 32 bits IS the write address.
 * See AM_CPU_OPCODE_MOVE_L_DN_AW_MASK's own doc comment in am_cpu.h
 * for the full derivation and rationale.
 */
static am_status_t handle_move_l_dn_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint16_t ext_word;
    uint32_t address;
    uint32_t value;
    am_status_t status;

    reg_src = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;
    value = cpu->d[reg_src];

    status = am_memory_write32(memory, address, value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    set_nz_flags(cpu, value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit absolute-address extension word */
    return AM_OK;
}

/*
 * MOVE.B (xxx).W,Dn / MOVE.W (xxx).W,Dn handlers (Motorola MC68000
 * Family Programmer's Reference Manual): R0045's own byte/word second
 * wave for the read direction - combine R0045's own sign-extend-as-
 * address computation with R0009's own two-sided partial-width write
 * idiom (destination Dn's stale upper bits preserved). See
 * AM_CPU_OPCODE_MOVE_B_AW_DN_MASK's own doc comment in am_cpu.h for
 * the full derivation and rationale.
 */
static am_status_t handle_move_b_aw_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint32_t address;
    uint8_t byte_value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;

    status = am_memory_read8(memory, address, &byte_value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_value;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit absolute-address extension word */
    return AM_OK;
}

static am_status_t handle_move_w_aw_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint32_t address;
    uint16_t word_value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;

    status = am_memory_read16(memory, address, &word_value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_value;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit absolute-address extension word */
    return AM_OK;
}

/*
 * MOVE.B Dn,(xxx).W / MOVE.W Dn,(xxx).W handlers (Motorola MC68000
 * Family Programmer's Reference Manual): R0046's own byte/word second
 * wave for the write direction - combine R0046's own sign-extend-as-
 * write-address computation with the narrow-value-extraction half of
 * R0009's own two-sided partial-width idiom. See
 * AM_CPU_OPCODE_MOVE_B_DN_AW_MASK's own doc comment in am_cpu.h for
 * the full derivation and rationale.
 */
static am_status_t handle_move_b_dn_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint16_t ext_word;
    uint32_t address;
    uint8_t byte_value;
    am_status_t status;

    reg_src = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;
    byte_value = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    status = am_memory_write8(memory, address, byte_value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit absolute-address extension word */
    return AM_OK;
}

static am_status_t handle_move_w_dn_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint16_t ext_word;
    uint32_t address;
    uint16_t word_value;
    am_status_t status;

    reg_src = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;
    word_value = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    status = am_memory_write16(memory, address, word_value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit absolute-address extension word */
    return AM_OK;
}

/*
 * MOVE.L (xxx).L,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the project's SEVENTH addressing-mode mechanism
 * - Absolute Long. The 32-bit effective address is read with a SINGLE
 * am_memory_read32 call (already big-endian, matching the real
 * MC68000's own instruction-stream word order for a value spanning
 * two extension words) - no sign-extension, no manual word assembly.
 * See AM_CPU_OPCODE_MOVE_L_AL_DN_MASK's own doc comment in am_cpu.h
 * for the full derivation and rationale.
 */
static am_status_t handle_move_l_al_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t address;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the address word was already read */
    }

    cpu->d[reg_dst] = value;
    set_nz_flags(cpu, value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 6u; /* opcode word + four bytes forming the 32-bit absolute address */
    return AM_OK;
}

/*
 * MOVE.L Dn,(xxx).L handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the reverse direction of handle_move_l_al_dn -
 * no register read for the DESTINATION address computation either,
 * a single am_memory_read32 call at pc+2 forms the write address.
 * See AM_CPU_OPCODE_MOVE_L_DN_AL_MASK's own doc comment in am_cpu.h
 * for the full derivation and rationale.
 */
static am_status_t handle_move_l_dn_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint32_t address;
    uint32_t value;
    am_status_t status;

    reg_src = (uint8_t)(opcode & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }
    value = cpu->d[reg_src];

    status = am_memory_write32(memory, address, value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the address word was already read */
    }

    set_nz_flags(cpu, value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 6u; /* opcode word + four bytes forming the 32-bit absolute address */
    return AM_OK;
}

/*
 * MOVE.B (xxx).L,Dn / MOVE.W (xxx).L,Dn handlers (Motorola MC68000
 * Family Programmer's Reference Manual): R0049's own byte/word second
 * wave for the read direction - combine R0049's own single-32-bit-
 * address-read computation with R0009's own two-sided partial-width
 * write idiom (destination Dn's stale upper bits preserved). See
 * AM_CPU_OPCODE_MOVE_B_AL_DN_MASK's own doc comment in am_cpu.h for
 * the full derivation and rationale.
 */
static am_status_t handle_move_b_al_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t address;
    uint8_t byte_value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }

    status = am_memory_read8(memory, address, &byte_value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the address word was already read */
    }

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_value;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 6u; /* opcode word + four bytes forming the 32-bit absolute address */
    return AM_OK;
}

static am_status_t handle_move_w_al_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t address;
    uint16_t word_value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }

    status = am_memory_read16(memory, address, &word_value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the address word was already read */
    }

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_value;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 6u; /* opcode word + four bytes forming the 32-bit absolute address */
    return AM_OK;
}

/*
 * MOVE.B Dn,(xxx).L / MOVE.W Dn,(xxx).L handlers (Motorola MC68000
 * Family Programmer's Reference Manual): R0050's own byte/word second
 * wave for the write direction - combine R0050's own single-32-bit-
 * read write-address computation with the narrow-value-extraction
 * half of R0009's own two-sided partial-width idiom. See
 * AM_CPU_OPCODE_MOVE_B_DN_AL_MASK's own doc comment in am_cpu.h for
 * the full derivation and rationale.
 */
static am_status_t handle_move_b_dn_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint32_t address;
    uint8_t byte_value;
    am_status_t status;

    reg_src = (uint8_t)(opcode & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }
    byte_value = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    status = am_memory_write8(memory, address, byte_value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the address word was already read */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 6u; /* opcode word + four bytes forming the 32-bit absolute address */
    return AM_OK;
}

static am_status_t handle_move_w_dn_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint32_t address;
    uint16_t word_value;
    am_status_t status;

    reg_src = (uint8_t)(opcode & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }
    word_value = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    status = am_memory_write16(memory, address, word_value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the address word was already read */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 6u; /* opcode word + four bytes forming the 32-bit absolute address */
    return AM_OK;
}

/*
 * MOVE.L (d16,PC),Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the project's EIGHTH addressing-mode mechanism -
 * Program Counter Indirect with Displacement. The base is cpu->pc + 2
 * (the address of the extension word itself, verified against
 * Musashi's own m68ki_get_ea_pcdi), NOT any read_address_register
 * call - the first addressing-mode handler to use the program counter
 * itself as an arithmetic base. See
 * AM_CPU_OPCODE_MOVE_L_PCDI_DN_MASK's own doc comment in am_cpu.h for
 * the full derivation and rationale.
 */
static am_status_t handle_move_l_pcdi_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    cpu->d[reg_dst] = value;
    set_nz_flags(cpu, value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

/*
 * MOVE.B (d16,PC),Dn / MOVE.W (d16,PC),Dn handlers (Motorola MC68000
 * Family Programmer's Reference Manual): R0053's own byte/word second
 * wave for the (only) read direction - combine R0053's own
 * pc+2-relative address computation with R0009's own two-sided
 * partial-width write idiom (destination Dn's stale upper bits
 * preserved). See AM_CPU_OPCODE_MOVE_B_PCDI_DN_MASK's own doc comment
 * in am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_move_b_pcdi_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint8_t byte_value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read8(memory, address, &byte_value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_value;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_move_w_pcdi_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint16_t word_value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read16(memory, address, &word_value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_value;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

/*
 * MOVE.L (d8,PC,Xn),Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): combines R0041's own brief-extension-word decode
 * (index register type/number, W/L size, 8-bit displacement) with
 * R0053's own program-counter base (cpu->pc + 2), verified fresh
 * against Musashi's own m68ki_get_ea_pcix (which calls the same
 * m68ki_get_ea_ix function R0041's own handler is grounded in, passing
 * REG_PC as the base by value - captured before its own extension-word
 * read advances it). See AM_CPU_OPCODE_MOVE_L_PCIX_DN_MASK's own doc
 * comment in am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_move_l_pcix_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    cpu->d[reg_dst] = value;
    set_nz_flags(cpu, value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

/*
 * MOVE.B (d8,PC,Xn),Dn / MOVE.W (d8,PC,Xn),Dn handlers (Motorola
 * MC68000 Family Programmer's Reference Manual): R0055's own byte/word
 * second wave for the (only) read direction - combine R0055's own
 * extension-word-decode/three-term-sum computation with R0009's own
 * two-sided partial-width write idiom (destination Dn's stale upper
 * bits preserved). See AM_CPU_OPCODE_MOVE_B_PCIX_DN_MASK's own doc
 * comment in am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_move_b_pcix_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint8_t byte_value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read8(memory, address, &byte_value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_value;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

static am_status_t handle_move_w_pcix_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint16_t word_value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read16(memory, address, &word_value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_value;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

/*
 * MOVE.L #imm,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the value IS the extension words themselves - no
 * effective-address computation, no read_address_register call, only
 * ONE fallible Memory operation (the 32-bit immediate read itself).
 * See AM_CPU_OPCODE_MOVE_L_IMM_DN_MASK's own doc comment in am_cpu.h
 * for the full derivation and rationale.
 */
static am_status_t handle_move_l_imm_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the immediate read failed */
    }

    cpu->d[reg_dst] = value;
    set_nz_flags(cpu, value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 6u; /* opcode word + two 16-bit immediate extension words */
    return AM_OK;
}

/*
 * MOVE.B #imm,Dn / MOVE.W #imm,Dn handlers (Motorola MC68000 Family
 * Programmer's Reference Manual): R0057's own byte/word second wave
 * for the (only) read direction. The byte form reads a FULL 16-bit
 * extension word (am_memory_read16) and masks to its own low byte -
 * NOT am_memory_read8 - matching Musashi's own m68ki_read_imm_8
 * (MASK_OUT_ABOVE_8(m68ki_read_imm_16())). See
 * AM_CPU_OPCODE_MOVE_B_IMM_DN_MASK's own doc comment in am_cpu.h for
 * the full derivation and rationale.
 */
static am_status_t handle_move_b_imm_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint8_t byte_value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the immediate read failed */
    }
    byte_value = (uint8_t)(ext_word & 0x00FFu);

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_value;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit immediate extension word */
    return AM_OK;
}

static am_status_t handle_move_w_imm_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t word_value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &word_value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the immediate read failed */
    }

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_value;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit immediate extension word */
    return AM_OK;
}

/*
 * ADD.L Dn,Dn handler (Motorola MC68000 Family Programmer's Reference
 * Manual): adds the SOURCE data register (bits 2-0) to the
 * DESTINATION data register (bits 11-9), storing the sum back into
 * the destination. The source register is left unchanged - a real
 * two-operand read, same shape as MOVE.L's, but this is the first
 * handler where the destination is also a genuine input (result
 * depends on both registers' prior values, not just a copy/transform
 * of one). If reg_src == reg_dst (e.g. ADD.L D3,D3), this is legal
 * real hardware behavior - doubling the register - and is NOT a
 * no-op, unlike MOVE's same-register case.
 *
 * This is the project's first instruction with genuine, data-dependent
 * V and C computation - every prior handler unconditionally cleared
 * both:
 *
 *   - C (unsigned carry out of bit 31): computed by widening both
 *     operands to 64 bits and checking whether the sum exceeds 32
 *     bits. Verified by hand: 0xFFFFFFFF + 1 -> carry (wraps past
 *     2^32); 0x7FFFFFFF + 1 -> no carry (fits in 32 bits unsigned).
 *
 *   - V (signed overflow): the standard bit-trick for addition
 *     overflow - overflow occurs exactly when both operands share a
 *     sign and the result's sign differs from theirs:
 *     (~(a^b) & (a^result) & 0x80000000) != 0. Verified by hand:
 *     0x7FFFFFFF + 1 = 0x80000000 -> overflow (positive+positive
 *     yields a negative-looking result); 0xFFFFFFFF + 1 = 0 -> no
 *     overflow (-1 + 1 = 0 is correct signed arithmetic, despite
 *     unsigned carry occurring in the same case - V and C are
 *     independent, not derived from one another).
 *
 * V and C are computed independently and are NOT factored into a
 * shared helper (unlike set_nz_flags): with only this one caller so
 * far, a shared helper would be speculative surface ahead of need
 * (Manifest Sec 4.6) - see
 * releases/R0010_CPU_Add_Long/docs/README.md.
 *
 * X is set identically to C - the first handler to touch X at all
 * (AM_CPU_SR_X, defined for the first time this Release). N/Z follow
 * the standard set_nz_flags shape, from the full 32-bit result. No
 * extension words: pc advances by exactly 2. See
 * releases/R0010_CPU_Add_Long/specs/add_semantics.md.
 */
static am_status_t handle_add_l_dn_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_carry;
    int is_overflow;

    (void)memory;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    a = cpu->d[reg_dst];
    b = cpu->d[reg_src];
    result = a + b;

    is_carry = (((uint64_t)a + (uint64_t)b) >> 32) != 0u;
    is_overflow = ((~(a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; ADD.L Dn,Dn has no extension words */
    return AM_OK;
}

/*
 * ADD.B Dn,Dn handler (Motorola MC68000 Family Programmer's Reference
 * Manual): adds the low BYTE of the SOURCE data register to the low
 * BYTE of the DESTINATION data register, storing the sum back into
 * the destination's low byte. Combines, for the first time in one
 * handler, three previously separate idioms: two-sided partial-width
 * read/write (source's stale upper 24 bits discarded, destination's
 * stale upper 24 bits preserved - handle_move_b_dn_dn's shape, R0009),
 * widen-for-flags-only for N/Z (handle_ext_w's shape, R0007), and
 * real V/C/X computation (handle_add_l_dn_dn's shape, R0010) - but
 * computed AT BYTE WIDTH itself, not derived from a 32-bit
 * computation: `a`/`b`/`byte_result` are all uint8_t, and the
 * overflow/carry bit-tricks use the byte's own sign bit (0x80) and
 * width (0xFF), not the long's (0x80000000/could-overflow-32-bits).
 *
 * Hand-verified boundary values (see
 * releases/R0013_CPU_Add_Byte_Word/specs/add_semantics_bw.md):
 * 0x7F+0x01=0x80 (V=1,C=0); 0x80+0x81=0x01 (V=1,C=1); 0xFF+0x01=0x00
 * (V=0,C=1); ordinary sums have V=0,C=0.
 *
 * If reg_src == reg_dst (e.g. ADD.B D0,D0), this doubles the low byte
 * - legal, real hardware behavior, same shape as ADD.L D3,D3.
 *
 * X is set identically to C. No extension words: pc advances by
 * exactly 2. See
 * releases/R0013_CPU_Add_Byte_Word/specs/add_semantics_bw.md.
 */
static am_status_t handle_add_b_dn_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    uint32_t sum;
    int is_carry;
    int is_overflow;

    (void)memory;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    a = (uint8_t)(cpu->d[reg_dst] & 0x000000FFu);
    b = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);
    sum = (uint32_t)a + (uint32_t)b;
    byte_result = (uint8_t)sum;

    is_carry = sum > 0xFFu;
    is_overflow = ((~(a ^ b) & (a ^ byte_result)) & 0x80u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; ADD.B Dn,Dn has no extension words */
    return AM_OK;
}

/*
 * ADD.W Dn,Dn handler (Motorola MC68000 Family Programmer's Reference
 * Manual): identical shape to handle_add_b_dn_dn, one size class
 * wider - adds the low WORD of the SOURCE to the low WORD of the
 * DESTINATION, storing the sum back into the destination's low word.
 * All arithmetic (sum, overflow, carry) is computed at WORD width
 * (sign bit 0x8000, width 0xFFFF), not derived from a 32-bit
 * computation.
 *
 * Hand-verified boundary values (see
 * releases/R0013_CPU_Add_Byte_Word/specs/add_semantics_bw.md):
 * 0x7FFF+1=0x8000 (V=1,C=0); 0x8000+0x8001=0x0001 (V=1,C=1);
 * 0xFFFF+1=0x0000 (V=0,C=1); ordinary sums have V=0,C=0.
 *
 * X is set identically to C. No extension words: pc advances by
 * exactly 2. See
 * releases/R0013_CPU_Add_Byte_Word/specs/add_semantics_bw.md.
 */
static am_status_t handle_add_w_dn_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    uint32_t sum;
    int is_carry;
    int is_overflow;

    (void)memory;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    a = (uint16_t)(cpu->d[reg_dst] & 0x0000FFFFu);
    b = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);
    sum = (uint32_t)a + (uint32_t)b;
    word_result = (uint16_t)sum;

    is_carry = sum > 0xFFFFu;
    is_overflow = ((~(a ^ b) & (a ^ word_result)) & 0x8000u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; ADD.W Dn,Dn has no extension words */
    return AM_OK;
}

/*
 * ADD.L (An),Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): reuses R0025's own read_address_register call
 * and am_memory_read32 call unchanged for the source operand, then
 * combines that fetched value with handle_add_l_dn_dn's own CCR
 * formula unchanged. See AM_CPU_OPCODE_ADD_L_AI_DN_MASK's own doc
 * comment in am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_add_l_ai_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read32(memory, read_address_register(cpu, reg_src_an), &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed */
    }

    a = cpu->d[reg_dst];
    result = a + b;

    is_carry = (((uint64_t)a + (uint64_t)b) >> 32) != 0u;
    is_overflow = ((~(a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Address Register Indirect has no extension word */
    return AM_OK;
}

/*
 * ADD.L Dn,(An) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): a genuine READ-MODIFY-WRITE - reads the
 * destination Memory location's own current value, adds Dn (which is
 * never itself modified), and writes the sum back to that same
 * address. See AM_CPU_OPCODE_ADD_L_DN_AI_MASK's own doc comment in
 * am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_add_l_dn_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t address;
    uint32_t src;
    uint32_t dst;
    uint32_t result;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_dst_an);
    src = cpu->d[reg_src];

    status = am_memory_read32(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    result = src + dst;

    is_carry = (((uint64_t)src + (uint64_t)dst) >> 32) != 0u;
    is_overflow = ((~(src ^ dst) & (src ^ result)) & 0x80000000u) != 0u;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Address Register Indirect has no extension word */
    return AM_OK;
}

/*
 * ADD.B (An),Dn / ADD.W (An),Dn handlers (Motorola MC68000 Family
 * Programmer's Reference Manual): R0059's own byte/word second wave
 * for the read direction - reuse read_address_register/
 * am_memory_read8/read16 unchanged, combined with R0013's own byte/
 * word ADD CCR formula unchanged. See AM_CPU_OPCODE_ADD_B_AI_DN_MASK's
 * own doc comment in am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_add_b_ai_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    uint32_t sum;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read8(memory, read_address_register(cpu, reg_src_an), &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed */
    }

    a = (uint8_t)(cpu->d[reg_dst] & 0x000000FFu);
    sum = (uint32_t)a + (uint32_t)b;
    byte_result = (uint8_t)sum;

    is_carry = sum > 0xFFu;
    is_overflow = ((~(a ^ b) & (a ^ byte_result)) & 0x80u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Address Register Indirect has no extension word */
    return AM_OK;
}

static am_status_t handle_add_w_ai_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    uint32_t sum;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, read_address_register(cpu, reg_src_an), &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed */
    }

    a = (uint16_t)(cpu->d[reg_dst] & 0x0000FFFFu);
    sum = (uint32_t)a + (uint32_t)b;
    word_result = (uint16_t)sum;

    is_carry = sum > 0xFFFFu;
    is_overflow = ((~(a ^ b) & (a ^ word_result)) & 0x8000u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Address Register Indirect has no extension word */
    return AM_OK;
}

/*
 * ADD.B Dn,(An) / ADD.W Dn,(An) handlers (Motorola MC68000 Family
 * Programmer's Reference Manual): R0060's own byte/word second wave
 * for the write (read-modify-write) direction - genuine narrow reads/
 * writes at the destination address, mirroring handle_add_l_dn_ai's
 * own shape exactly, one size class narrower. See
 * AM_CPU_OPCODE_ADD_B_DN_AI_MASK's own doc comment in am_cpu.h for the
 * full derivation and rationale.
 */
static am_status_t handle_add_b_dn_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t address;
    uint8_t src;
    uint8_t dst;
    uint8_t byte_result;
    uint32_t sum;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_dst_an);
    src = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    status = am_memory_read8(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    sum = (uint32_t)src + (uint32_t)dst;
    byte_result = (uint8_t)sum;

    is_carry = sum > 0xFFu;
    is_overflow = ((~(src ^ dst) & (src ^ byte_result)) & 0x80u) != 0u;

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Address Register Indirect has no extension word */
    return AM_OK;
}

static am_status_t handle_add_w_dn_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t address;
    uint16_t src;
    uint16_t dst;
    uint16_t word_result;
    uint32_t sum;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_dst_an);
    src = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    status = am_memory_read16(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    sum = (uint32_t)src + (uint32_t)dst;
    word_result = (uint16_t)sum;

    is_carry = sum > 0xFFFFu;
    is_overflow = ((~(src ^ dst) & (src ^ word_result)) & 0x8000u) != 0u;

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Address Register Indirect has no extension word */
    return AM_OK;
}

/*
 * ADD.L (An)+,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): reads from the CURRENT address held in An, THEN
 * (only on a successful read) increments An by 4 - the identical
 * ordering handle_move_l_pi_dn (R0029) already established, reused
 * unchanged at a genuinely new (ADD's own) call site. See
 * AM_CPU_OPCODE_ADD_L_PI_DN_MASK's own doc comment in am_cpu.h for
 * the full derivation and rationale.
 */
static am_status_t handle_add_l_pi_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_src_an);

    status = am_memory_read32(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change - the address register is NOT incremented */
    }

    write_address_register(cpu, reg_src_an, address + 4u);

    a = cpu->d[reg_dst];
    result = a + b;

    is_carry = (((uint64_t)a + (uint64_t)b) >> 32) != 0u;
    is_overflow = ((~(a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Postincrement has no extension word */
    return AM_OK;
}

/*
 * ADD.L Dn,(An)+ handler (Motorola MC68000 Family Programmer's
 * Reference Manual): a read-modify-write (like handle_add_l_dn_ai,
 * R0060) at the address register's own CURRENT value, PLUS a
 * postincrement side effect deferred until the write succeeds. See
 * AM_CPU_OPCODE_ADD_L_DN_PI_MASK's own doc comment in am_cpu.h for
 * the full derivation and rationale.
 */
static am_status_t handle_add_l_dn_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t address;
    uint32_t src;
    uint32_t dst;
    uint32_t result;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_dst_an);
    src = cpu->d[reg_src];

    status = am_memory_read32(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT incremented */
    }

    result = src + dst;

    is_carry = (((uint64_t)src + (uint64_t)dst) >> 32) != 0u;
    is_overflow = ((~(src ^ dst) & (src ^ result)) & 0x80000000u) != 0u;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn and the address register were never touched */
    }

    write_address_register(cpu, reg_dst_an, address + 4u);

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Postincrement has no extension word */
    return AM_OK;
}

/*
 * ADD.B (An)+,Dn / ADD.W (An)+,Dn handlers (Motorola MC68000 Family
 * Programmer's Reference Manual): R0063's own byte/word second wave
 * for the read direction - reuse read_address_register/
 * am_memory_read8/read16/postincrement_byte_amount unchanged, combined
 * with R0013's own byte/word ADD CCR formula unchanged. See
 * AM_CPU_OPCODE_ADD_B_PI_DN_MASK's own doc comment in am_cpu.h for the
 * full derivation and rationale.
 */
static am_status_t handle_add_b_pi_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t address;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    uint32_t sum;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_src_an);

    status = am_memory_read8(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - the address register is NOT incremented */
    }

    write_address_register(cpu, reg_src_an, address + postincrement_byte_amount(reg_src_an));

    a = (uint8_t)(cpu->d[reg_dst] & 0x000000FFu);
    sum = (uint32_t)a + (uint32_t)b;
    byte_result = (uint8_t)sum;

    is_carry = sum > 0xFFu;
    is_overflow = ((~(a ^ b) & (a ^ byte_result)) & 0x80u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Postincrement has no extension word */
    return AM_OK;
}

static am_status_t handle_add_w_pi_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t address;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    uint32_t sum;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_src_an);

    status = am_memory_read16(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - the address register is NOT incremented */
    }

    write_address_register(cpu, reg_src_an, address + 2u); /* WORD size: no A7 exception, the increment is already even */

    a = (uint16_t)(cpu->d[reg_dst] & 0x0000FFFFu);
    sum = (uint32_t)a + (uint32_t)b;
    word_result = (uint16_t)sum;

    is_carry = sum > 0xFFFFu;
    is_overflow = ((~(a ^ b) & (a ^ word_result)) & 0x8000u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Postincrement has no extension word */
    return AM_OK;
}

/*
 * ADD.B Dn,(An)+ / ADD.W Dn,(An)+ handlers (Motorola MC68000 Family
 * Programmer's Reference Manual): R0064's own byte/word second wave
 * for the write (read-modify-write-plus-postincrement) direction -
 * genuine narrow reads/writes at the destination address, mirroring
 * handle_add_l_dn_pi's own shape exactly, one size class narrower,
 * with postincrement_byte_amount supplying the A7-aware byte-size
 * increment. See AM_CPU_OPCODE_ADD_B_DN_PI_MASK's own doc comment in
 * am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_add_b_dn_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t address;
    uint8_t src;
    uint8_t dst;
    uint8_t byte_result;
    uint32_t sum;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_dst_an);
    src = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    status = am_memory_read8(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT incremented */
    }

    sum = (uint32_t)src + (uint32_t)dst;
    byte_result = (uint8_t)sum;

    is_carry = sum > 0xFFu;
    is_overflow = ((~(src ^ dst) & (src ^ byte_result)) & 0x80u) != 0u;

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn and the address register were never touched */
    }

    write_address_register(cpu, reg_dst_an, address + postincrement_byte_amount(reg_dst_an));

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Postincrement has no extension word */
    return AM_OK;
}

static am_status_t handle_add_w_dn_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t address;
    uint16_t src;
    uint16_t dst;
    uint16_t word_result;
    uint32_t sum;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_dst_an);
    src = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    status = am_memory_read16(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT incremented */
    }

    sum = (uint32_t)src + (uint32_t)dst;
    word_result = (uint16_t)sum;

    is_carry = sum > 0xFFFFu;
    is_overflow = ((~(src ^ dst) & (src ^ word_result)) & 0x8000u) != 0u;

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn and the address register were never touched */
    }

    write_address_register(cpu, reg_dst_an, address + 2u); /* WORD size: no A7 exception, the increment is already even */

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Postincrement has no extension word */
    return AM_OK;
}

/*
 * ADD.L -(An),Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the THIRD ADD addressing-mode mechanism -
 * Predecrement. Decrement-before-access: the NEW (already-decremented)
 * address is computed first and is the address the Memory read is
 * performed at - never the OLD address. Only on a successful read are
 * both cpu->d[] and the address register (via write_address_register,
 * now holding the decremented value) committed. See
 * AM_CPU_OPCODE_ADD_L_PD_DN_MASK's own doc comment in am_cpu.h for the
 * full derivation and rationale.
 */
static am_status_t handle_add_l_pd_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t new_address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_src_an) - 4u;

    status = am_memory_read32(memory, new_address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change - the address register is NOT decremented */
    }

    write_address_register(cpu, reg_src_an, new_address);

    a = cpu->d[reg_dst];
    result = a + b;

    is_carry = (((uint64_t)a + (uint64_t)b) >> 32) != 0u;
    is_overflow = ((~(a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Predecrement has no extension word */
    return AM_OK;
}

/*
 * ADD.L Dn,-(An) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): a read-modify-write (like handle_add_l_dn_ai,
 * R0060, and handle_add_l_dn_pi, R0064) at the NEW (decremented)
 * address, computed FIRST. Only on a successful write are both the
 * result and the decremented address register committed. See
 * AM_CPU_OPCODE_ADD_L_DN_PD_MASK's own doc comment in am_cpu.h for
 * the full derivation and rationale.
 */
static am_status_t handle_add_l_dn_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t new_address;
    uint32_t src;
    uint32_t dst;
    uint32_t result;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_dst_an) - 4u;
    src = cpu->d[reg_src];

    status = am_memory_read32(memory, new_address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT decremented */
    }

    result = src + dst;

    is_carry = (((uint64_t)src + (uint64_t)dst) >> 32) != 0u;
    is_overflow = ((~(src ^ dst) & (src ^ result)) & 0x80000000u) != 0u;

    status = am_memory_write32(memory, new_address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn and the address register were never touched */
    }

    write_address_register(cpu, reg_dst_an, new_address);

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Predecrement has no extension word */
    return AM_OK;
}

/*
 * ADD.B -(An),Dn / ADD.W -(An),Dn handlers (Motorola MC68000 Family
 * Programmer's Reference Manual): R0066's own byte/word second wave
 * for the read direction - reuse read_address_register/
 * am_memory_read8/read16/predecrement_byte_amount unchanged, combined
 * with R0013's own byte/word ADD CCR formula unchanged. See
 * AM_CPU_OPCODE_ADD_B_PD_DN_MASK's own doc comment in am_cpu.h for the
 * full derivation and rationale.
 */
static am_status_t handle_add_b_pd_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t new_address;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    uint32_t sum;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_src_an) - predecrement_byte_amount(reg_src_an);

    status = am_memory_read8(memory, new_address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - the address register is NOT decremented */
    }

    write_address_register(cpu, reg_src_an, new_address);

    a = (uint8_t)(cpu->d[reg_dst] & 0x000000FFu);
    sum = (uint32_t)a + (uint32_t)b;
    byte_result = (uint8_t)sum;

    is_carry = sum > 0xFFu;
    is_overflow = ((~(a ^ b) & (a ^ byte_result)) & 0x80u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Predecrement has no extension word */
    return AM_OK;
}

static am_status_t handle_add_w_pd_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t new_address;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    uint32_t sum;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_src_an) - 2u; /* WORD size: no A7 exception, the decrement is already even */

    status = am_memory_read16(memory, new_address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - the address register is NOT decremented */
    }

    write_address_register(cpu, reg_src_an, new_address);

    a = (uint16_t)(cpu->d[reg_dst] & 0x0000FFFFu);
    sum = (uint32_t)a + (uint32_t)b;
    word_result = (uint16_t)sum;

    is_carry = sum > 0xFFFFu;
    is_overflow = ((~(a ^ b) & (a ^ word_result)) & 0x8000u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Predecrement has no extension word */
    return AM_OK;
}

/*
 * ADD.B Dn,-(An) / ADD.W Dn,-(An) handlers (Motorola MC68000 Family
 * Programmer's Reference Manual): R0067's own byte/word second wave
 * for the write (read-modify-write-plus-decrement) direction -
 * genuine narrow reads/writes at the new (decremented) address,
 * mirroring handle_add_l_dn_pd's own shape exactly, one size class
 * narrower, with predecrement_byte_amount supplying the A7-aware
 * byte-size decrement. See AM_CPU_OPCODE_ADD_B_DN_PD_MASK's own doc
 * comment in am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_add_b_dn_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t new_address;
    uint8_t src;
    uint8_t dst;
    uint8_t byte_result;
    uint32_t sum;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_dst_an) - predecrement_byte_amount(reg_dst_an);
    src = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    status = am_memory_read8(memory, new_address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT decremented */
    }

    sum = (uint32_t)src + (uint32_t)dst;
    byte_result = (uint8_t)sum;

    is_carry = sum > 0xFFu;
    is_overflow = ((~(src ^ dst) & (src ^ byte_result)) & 0x80u) != 0u;

    status = am_memory_write8(memory, new_address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn and the address register were never touched */
    }

    write_address_register(cpu, reg_dst_an, new_address);

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Predecrement has no extension word */
    return AM_OK;
}

static am_status_t handle_add_w_dn_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t new_address;
    uint16_t src;
    uint16_t dst;
    uint16_t word_result;
    uint32_t sum;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_dst_an) - 2u; /* WORD size: no A7 exception, the decrement is already even */
    src = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    status = am_memory_read16(memory, new_address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT decremented */
    }

    sum = (uint32_t)src + (uint32_t)dst;
    word_result = (uint16_t)sum;

    is_carry = sum > 0xFFFFu;
    is_overflow = ((~(src ^ dst) & (src ^ word_result)) & 0x8000u) != 0u;

    status = am_memory_write16(memory, new_address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn and the address register were never touched */
    }

    write_address_register(cpu, reg_dst_an, new_address);

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Predecrement has no extension word */
    return AM_OK;
}

/*
 * ADD.L (d16,An),Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the FOURTH ADD addressing-mode mechanism -
 * Displacement. Reads a 16-bit extension word at pc+2, sign-extends
 * it, adds it to An's own value (read_address_register, unchanged
 * reuse), and fetches the resulting effective address's own long
 * value. Two sequential fallible Memory reads: on EITHER failure, cpu
 * is left completely unmodified - pc is NOT advanced even if the
 * extension word was already read, since nothing commits until BOTH
 * reads succeed. See AM_CPU_OPCODE_ADD_L_DI_DN_MASK's own doc comment
 * in am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_add_l_di_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read32(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = cpu->d[reg_dst];
    result = a + b;

    is_carry = (((uint64_t)a + (uint64_t)b) >> 32) != 0u;
    is_overflow = ((~(a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

/*
 * ADD.L Dn,(d16,An) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): a read-modify-write (like handle_add_l_dn_ai,
 * R0060) at the extension-word-derived effective address, combined
 * with R0069's own extension-word-fetch-first ordering. THREE
 * fallible Memory operations: the extension-word read, the
 * destination read, and the destination write. See
 * AM_CPU_OPCODE_ADD_L_DN_DI_MASK's own doc comment in am_cpu.h for the
 * full derivation and rationale.
 */
static am_status_t handle_add_l_dn_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint32_t src;
    uint32_t dst;
    uint32_t result;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_dst_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);
    src = cpu->d[reg_src];

    status = am_memory_read32(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    result = src + dst;

    is_carry = (((uint64_t)src + (uint64_t)dst) >> 32) != 0u;
    is_overflow = ((~(src ^ dst) & (src ^ result)) & 0x80000000u) != 0u;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

/*
 * ADD.B (d16,An),Dn / ADD.W (d16,An),Dn handlers (Motorola MC68000
 * Family Programmer's Reference Manual): R0069's own byte/word second
 * wave for the read direction - reuse read_address_register/
 * am_memory_read16/read8 unchanged, combined with R0013's own byte/
 * word ADD CCR formula unchanged. See AM_CPU_OPCODE_ADD_B_DI_DN_MASK's
 * own doc comment in am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_add_b_di_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    uint32_t sum;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read8(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - pc is NOT advanced */
    }

    a = (uint8_t)(cpu->d[reg_dst] & 0x000000FFu);
    sum = (uint32_t)a + (uint32_t)b;
    byte_result = (uint8_t)sum;

    is_carry = sum > 0xFFu;
    is_overflow = ((~(a ^ b) & (a ^ byte_result)) & 0x80u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_add_w_di_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    uint32_t sum;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read16(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - pc is NOT advanced */
    }

    a = (uint16_t)(cpu->d[reg_dst] & 0x0000FFFFu);
    sum = (uint32_t)a + (uint32_t)b;
    word_result = (uint16_t)sum;

    is_carry = sum > 0xFFFFu;
    is_overflow = ((~(a ^ b) & (a ^ word_result)) & 0x8000u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

/*
 * ADD.B Dn,(d16,An) / ADD.W Dn,(d16,An) handlers (Motorola MC68000
 * Family Programmer's Reference Manual): R0070's own byte/word second
 * wave for the write (read-modify-write-plus-extension-word)
 * direction - genuine narrow reads/writes at the extension-word-
 * derived effective address, mirroring handle_add_l_dn_di's own shape
 * exactly, one size class narrower. See
 * AM_CPU_OPCODE_ADD_B_DN_DI_MASK's own doc comment in am_cpu.h for the
 * full derivation and rationale.
 */
static am_status_t handle_add_b_dn_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint8_t src;
    uint8_t dst;
    uint8_t byte_result;
    uint32_t sum;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_dst_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);
    src = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    status = am_memory_read8(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    sum = (uint32_t)src + (uint32_t)dst;
    byte_result = (uint8_t)sum;

    is_carry = sum > 0xFFu;
    is_overflow = ((~(src ^ dst) & (src ^ byte_result)) & 0x80u) != 0u;

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_add_w_dn_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint16_t src;
    uint16_t dst;
    uint16_t word_result;
    uint32_t sum;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_dst_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);
    src = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    status = am_memory_read16(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    sum = (uint32_t)src + (uint32_t)dst;
    word_result = (uint16_t)sum;

    is_carry = sum > 0xFFFFu;
    is_overflow = ((~(src ^ dst) & (src ^ word_result)) & 0x8000u) != 0u;

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

/*
 * ADD.L (d8,An,Xn),Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the FIFTH ADD addressing-mode mechanism -
 * Indexed. Decodes the brief-format extension word's own sub-fields
 * (index register type/number, W/L size, 8-bit displacement) and
 * computes An + Xn(sign-extended per its own size bit) + d8 as a
 * three-term sum, reused unchanged from handle_move_l_ix_dn's own
 * shape (R0041). See AM_CPU_OPCODE_ADD_L_IX_DN_MASK's own doc comment
 * in am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_add_l_ix_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read32(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = cpu->d[reg_dst];
    result = a + b;

    is_carry = (((uint64_t)a + (uint64_t)b) >> 32) != 0u;
    is_overflow = ((~(a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

/*
 * ADD.L Dn,(d8,An,Xn) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): a read-modify-write (like handle_add_l_dn_ai,
 * R0060) at the brief-extension-word-derived effective address,
 * combined with R0072's own extension-word-fetch-first ordering.
 * THREE fallible Memory operations: the extension-word read, the
 * destination read, and the destination write. See
 * AM_CPU_OPCODE_ADD_L_DN_IX_MASK's own doc comment in am_cpu.h for the
 * full derivation and rationale.
 */
static am_status_t handle_add_l_dn_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint32_t src;
    uint32_t dst;
    uint32_t result;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_dst_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);
    src = cpu->d[reg_src];

    status = am_memory_read32(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    result = src + dst;

    is_carry = (((uint64_t)src + (uint64_t)dst) >> 32) != 0u;
    is_overflow = ((~(src ^ dst) & (src ^ result)) & 0x80000000u) != 0u;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

/*
 * ADD.B (d8,An,Xn),Dn / ADD.W (d8,An,Xn),Dn handlers (Motorola MC68000
 * Family Programmer's Reference Manual): R0072's own byte/word second
 * wave for the read direction - reuse read_address_register/
 * am_memory_read16/read8 unchanged, combined with R0013's own byte/
 * word ADD CCR formula unchanged. See AM_CPU_OPCODE_ADD_B_IX_DN_MASK's
 * own doc comment in am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_add_b_ix_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    uint32_t sum;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read8(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - pc is NOT advanced */
    }

    a = (uint8_t)(cpu->d[reg_dst] & 0x000000FFu);
    sum = (uint32_t)a + (uint32_t)b;
    byte_result = (uint8_t)sum;

    is_carry = sum > 0xFFu;
    is_overflow = ((~(a ^ b) & (a ^ byte_result)) & 0x80u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

static am_status_t handle_add_w_ix_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    uint32_t sum;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read16(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - pc is NOT advanced */
    }

    a = (uint16_t)(cpu->d[reg_dst] & 0x0000FFFFu);
    sum = (uint32_t)a + (uint32_t)b;
    word_result = (uint16_t)sum;

    is_carry = sum > 0xFFFFu;
    is_overflow = ((~(a ^ b) & (a ^ word_result)) & 0x8000u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

/*
 * ADD.B Dn,(d8,An,Xn) / ADD.W Dn,(d8,An,Xn) handlers (Motorola
 * MC68000 Family Programmer's Reference Manual): R0073's own byte/
 * word second wave for the write (read-modify-write-plus-brief-
 * extension-word) direction - genuine narrow reads/writes at the
 * three-term-sum effective address, mirroring handle_add_l_dn_ix's
 * own shape exactly, one size class narrower. See
 * AM_CPU_OPCODE_ADD_B_DN_IX_MASK's own doc comment in am_cpu.h for the
 * full derivation and rationale.
 */
static am_status_t handle_add_b_dn_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint8_t src;
    uint8_t dst;
    uint8_t byte_result;
    uint32_t sum;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_dst_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);
    src = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    status = am_memory_read8(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    sum = (uint32_t)src + (uint32_t)dst;
    byte_result = (uint8_t)sum;

    is_carry = sum > 0xFFu;
    is_overflow = ((~(src ^ dst) & (src ^ byte_result)) & 0x80u) != 0u;

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

static am_status_t handle_add_w_dn_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint16_t src;
    uint16_t dst;
    uint16_t word_result;
    uint32_t sum;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_dst_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);
    src = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    status = am_memory_read16(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    sum = (uint32_t)src + (uint32_t)dst;
    word_result = (uint16_t)sum;

    is_carry = sum > 0xFFFFu;
    is_overflow = ((~(src ^ dst) & (src ^ word_result)) & 0x8000u) != 0u;

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

/*
 * ADD.L (xxx).W,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the SIXTH ADD addressing-mode mechanism -
 * Absolute Short. No register read for its own address computation -
 * the effective address is simply the extension word, sign-extended
 * to 32 bits. See AM_CPU_OPCODE_ADD_L_AW_DN_MASK's own doc comment in
 * am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_add_l_aw_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;

    status = am_memory_read32(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = cpu->d[reg_dst];
    result = a + b;

    is_carry = (((uint64_t)a + (uint64_t)b) >> 32) != 0u;
    is_overflow = ((~(a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit absolute-address extension word */
    return AM_OK;
}

/*
 * ADD.L Dn,(xxx).W handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the write-direction mirror of handle_add_l_aw_dn
 * - a read-modify-write, combining R0070's own extension-word-first
 * read-modify-write ordering with R0075's own no-base-register address
 * computation. See AM_CPU_OPCODE_ADD_L_DN_AW_MASK's own doc comment in
 * am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_add_l_dn_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint16_t ext_word;
    uint32_t address;
    uint32_t src;
    uint32_t dst;
    uint32_t result;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;
    src = cpu->d[reg_src];

    status = am_memory_read32(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    result = src + dst;

    is_carry = (((uint64_t)src + (uint64_t)dst) >> 32) != 0u;
    is_overflow = ((~(src ^ dst) & (src ^ result)) & 0x80000000u) != 0u;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit absolute-address extension word */
    return AM_OK;
}

/*
 * ADD.B (xxx).W,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0075's own byte second wave for the read
 * direction. See AM_CPU_OPCODE_ADD_B_AW_DN_MASK's own doc comment in
 * am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_add_b_aw_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint32_t address;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    uint32_t sum;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;

    status = am_memory_read8(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = (uint8_t)(cpu->d[reg_dst] & 0x000000FFu);
    sum = (uint32_t)a + (uint32_t)b;
    byte_result = (uint8_t)sum;

    is_carry = sum > 0xFFu;
    is_overflow = ((~(a ^ b) & (a ^ byte_result)) & 0x80u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit absolute-address extension word */
    return AM_OK;
}

/*
 * ADD.W (xxx).W,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0075's own word second wave for the read
 * direction. See AM_CPU_OPCODE_ADD_W_AW_DN_MASK's own doc comment in
 * am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_add_w_aw_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint32_t address;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    uint32_t sum;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;

    status = am_memory_read16(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = (uint16_t)(cpu->d[reg_dst] & 0x0000FFFFu);
    sum = (uint32_t)a + (uint32_t)b;
    word_result = (uint16_t)sum;

    is_carry = sum > 0xFFFFu;
    is_overflow = ((~(a ^ b) & (a ^ word_result)) & 0x8000u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit absolute-address extension word */
    return AM_OK;
}

/*
 * ADD.B Dn,(xxx).W handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0076's own byte second wave for the write
 * (read-modify-write) direction. See AM_CPU_OPCODE_ADD_B_DN_AW_MASK's
 * own doc comment in am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_add_b_dn_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint16_t ext_word;
    uint32_t address;
    uint8_t src;
    uint8_t dst;
    uint8_t byte_result;
    uint32_t sum;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;
    src = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    status = am_memory_read8(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    sum = (uint32_t)src + (uint32_t)dst;
    byte_result = (uint8_t)sum;

    is_carry = sum > 0xFFu;
    is_overflow = ((~(src ^ dst) & (src ^ byte_result)) & 0x80u) != 0u;

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit absolute-address extension word */
    return AM_OK;
}

/*
 * ADD.W Dn,(xxx).W handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0076's own word second wave for the write
 * (read-modify-write) direction. See AM_CPU_OPCODE_ADD_W_DN_AW_MASK's
 * own doc comment in am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_add_w_dn_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint16_t ext_word;
    uint32_t address;
    uint16_t src;
    uint16_t dst;
    uint16_t word_result;
    uint32_t sum;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;
    src = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    status = am_memory_read16(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    sum = (uint32_t)src + (uint32_t)dst;
    word_result = (uint16_t)sum;

    is_carry = sum > 0xFFFFu;
    is_overflow = ((~(src ^ dst) & (src ^ word_result)) & 0x8000u) != 0u;

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit absolute-address extension word */
    return AM_OK;
}

/*
 * ADD.L (xxx).L,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the SEVENTH ADD addressing-mode mechanism -
 * Absolute Long. A single am_memory_read32 call at pc+2 forms the
 * effective address directly (already reads big-endian, exactly the
 * real MC68000's own two-extension-word convention) - no sign-
 * extension, no separate word-order assembly. See
 * AM_CPU_OPCODE_ADD_L_AL_DN_MASK's own doc comment in am_cpu.h for the
 * full derivation and rationale.
 */
static am_status_t handle_add_l_al_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }

    status = am_memory_read32(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the address word was already read */
    }

    a = cpu->d[reg_dst];
    result = a + b;

    is_carry = (((uint64_t)a + (uint64_t)b) >> 32) != 0u;
    is_overflow = ((~(a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 6u; /* opcode word + four bytes forming the 32-bit absolute address */
    return AM_OK;
}

/*
 * ADD.L Dn,(xxx).L handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the write-direction mirror of handle_add_l_al_dn
 * - a read-modify-write, combining R0060's own read-modify-write shape
 * with R0078's own single-32-bit-read, no-base-register address
 * formula. See AM_CPU_OPCODE_ADD_L_DN_AL_MASK's own doc comment in
 * am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_add_l_dn_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint32_t address;
    uint32_t src;
    uint32_t dst;
    uint32_t result;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }
    src = cpu->d[reg_src];

    status = am_memory_read32(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    result = src + dst;

    is_carry = (((uint64_t)src + (uint64_t)dst) >> 32) != 0u;
    is_overflow = ((~(src ^ dst) & (src ^ result)) & 0x80000000u) != 0u;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 6u; /* opcode word + four bytes forming the 32-bit absolute address */
    return AM_OK;
}

/*
 * ADD.B (xxx).L,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0078's own byte second wave for the read
 * direction. See AM_CPU_OPCODE_ADD_B_AL_DN_MASK's own doc comment in
 * am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_add_b_al_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t address;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    uint32_t sum;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }

    status = am_memory_read8(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the address word was already read */
    }

    a = (uint8_t)(cpu->d[reg_dst] & 0x000000FFu);
    sum = (uint32_t)a + (uint32_t)b;
    byte_result = (uint8_t)sum;

    is_carry = sum > 0xFFu;
    is_overflow = ((~(a ^ b) & (a ^ byte_result)) & 0x80u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 6u; /* opcode word + four bytes forming the 32-bit absolute address */
    return AM_OK;
}

/*
 * ADD.W (xxx).L,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0078's own word second wave for the read
 * direction. See AM_CPU_OPCODE_ADD_W_AL_DN_MASK's own doc comment in
 * am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_add_w_al_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t address;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    uint32_t sum;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }

    status = am_memory_read16(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the address word was already read */
    }

    a = (uint16_t)(cpu->d[reg_dst] & 0x0000FFFFu);
    sum = (uint32_t)a + (uint32_t)b;
    word_result = (uint16_t)sum;

    is_carry = sum > 0xFFFFu;
    is_overflow = ((~(a ^ b) & (a ^ word_result)) & 0x8000u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 6u; /* opcode word + four bytes forming the 32-bit absolute address */
    return AM_OK;
}

/*
 * ADD.B Dn,(xxx).L handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0079's own byte second wave for the write
 * (read-modify-write) direction. See AM_CPU_OPCODE_ADD_B_DN_AL_MASK's
 * own doc comment in am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_add_b_dn_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint32_t address;
    uint8_t src;
    uint8_t dst;
    uint8_t byte_result;
    uint32_t sum;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }
    src = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    status = am_memory_read8(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    sum = (uint32_t)src + (uint32_t)dst;
    byte_result = (uint8_t)sum;

    is_carry = sum > 0xFFu;
    is_overflow = ((~(src ^ dst) & (src ^ byte_result)) & 0x80u) != 0u;

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 6u; /* opcode word + four bytes forming the 32-bit absolute address */
    return AM_OK;
}

/*
 * ADD.W Dn,(xxx).L handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0079's own word second wave for the write
 * (read-modify-write) direction. See AM_CPU_OPCODE_ADD_W_DN_AL_MASK's
 * own doc comment in am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_add_w_dn_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint32_t address;
    uint16_t src;
    uint16_t dst;
    uint16_t word_result;
    uint32_t sum;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }
    src = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    status = am_memory_read16(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    sum = (uint32_t)src + (uint32_t)dst;
    word_result = (uint16_t)sum;

    is_carry = sum > 0xFFFFu;
    is_overflow = ((~(src ^ dst) & (src ^ word_result)) & 0x8000u) != 0u;

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 6u; /* opcode word + four bytes forming the 32-bit absolute address */
    return AM_OK;
}

/*
 * ADD.L (d16,PC),Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the EIGHTH ADD addressing-mode mechanism -
 * Program Counter Indirect with Displacement. The base is `cpu->pc +
 * 2` (the extension word's own address), reused directly from MOVE's
 * own R0053 finding - no `read_address_register` call at all, since
 * the base is the program counter, not any entry in `cpu->d[]`/
 * `cpu->a[]`. See AM_CPU_OPCODE_ADD_L_PCDI_DN_MASK's own doc comment
 * in am_cpu.h for the full derivation and rationale, including why
 * this mechanism has NO write direction by real hardware construction.
 */
static am_status_t handle_add_l_pcdi_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read32(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = cpu->d[reg_dst];
    result = a + b;

    is_carry = (((uint64_t)a + (uint64_t)b) >> 32) != 0u;
    is_overflow = ((~(a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

/*
 * ADD.B (d16,PC),Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0081's own byte second wave for the read
 * direction. See AM_CPU_OPCODE_ADD_B_PCDI_DN_MASK's own doc comment in
 * am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_add_b_pcdi_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    uint32_t sum;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read8(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = (uint8_t)(cpu->d[reg_dst] & 0x000000FFu);
    sum = (uint32_t)a + (uint32_t)b;
    byte_result = (uint8_t)sum;

    is_carry = sum > 0xFFu;
    is_overflow = ((~(a ^ b) & (a ^ byte_result)) & 0x80u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

/*
 * ADD.W (d16,PC),Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0081's own word second wave for the read
 * direction. See AM_CPU_OPCODE_ADD_W_PCDI_DN_MASK's own doc comment in
 * am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_add_w_pcdi_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    uint32_t sum;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read16(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = (uint16_t)(cpu->d[reg_dst] & 0x0000FFFFu);
    sum = (uint32_t)a + (uint32_t)b;
    word_result = (uint16_t)sum;

    is_carry = sum > 0xFFFFu;
    is_overflow = ((~(a ^ b) & (a ^ word_result)) & 0x8000u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

/*
 * ADD.L (d8,PC,Xn),Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the NINTH ADD addressing-mode mechanism - Program
 * Counter Indirect with Index. Combines R0072's own index-decode
 * machinery unchanged with R0081's own program-counter-as-base
 * machinery (`cpu->pc + 2` substituted for
 * `read_address_register(cpu, reg_an)` as the base term only - the
 * index term still reads a real register via `read_address_register`/
 * `cpu->d[]`). See AM_CPU_OPCODE_ADD_L_PCIX_DN_MASK's own doc comment
 * in am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_add_l_pcix_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read32(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = cpu->d[reg_dst];
    result = a + b;

    is_carry = (((uint64_t)a + (uint64_t)b) >> 32) != 0u;
    is_overflow = ((~(a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

/*
 * ADD.B (d8,PC,Xn),Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0083's own byte second wave for the read
 * direction. See AM_CPU_OPCODE_ADD_B_PCIX_DN_MASK's own doc comment in
 * am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_add_b_pcix_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    uint32_t sum;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read8(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = (uint8_t)(cpu->d[reg_dst] & 0x000000FFu);
    sum = (uint32_t)a + (uint32_t)b;
    byte_result = (uint8_t)sum;

    is_carry = sum > 0xFFu;
    is_overflow = ((~(a ^ b) & (a ^ byte_result)) & 0x80u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

/*
 * ADD.W (d8,PC,Xn),Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0083's own word second wave for the read
 * direction. See AM_CPU_OPCODE_ADD_W_PCIX_DN_MASK's own doc comment in
 * am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_add_w_pcix_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    uint32_t sum;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read16(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = (uint16_t)(cpu->d[reg_dst] & 0x0000FFFFu);
    sum = (uint32_t)a + (uint32_t)b;
    word_result = (uint16_t)sum;

    is_carry = sum > 0xFFFFu;
    is_overflow = ((~(a ^ b) & (a ^ word_result)) & 0x8000u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

/*
 * ADD.L #imm,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the TENTH AND FINAL ADD addressing-mode
 * mechanism - Immediate. No effective address at all - the two
 * extension words themselves ARE the operand's own value, reused
 * directly from MOVE's own R0057 finding. See
 * AM_CPU_OPCODE_ADD_L_IMM_DN_MASK's own doc comment in am_cpu.h for
 * the full derivation and rationale, including why this mechanism has
 * NO write direction at all, for a genuinely different reason than
 * either PC-relative mechanism.
 */
static am_status_t handle_add_l_imm_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the immediate read failed */
    }

    a = cpu->d[reg_dst];
    result = a + b;

    is_carry = (((uint64_t)a + (uint64_t)b) >> 32) != 0u;
    is_overflow = ((~(a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 6u; /* opcode word + two 16-bit immediate extension words */
    return AM_OK;
}

static am_status_t handle_add_b_imm_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    uint32_t sum;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the immediate read failed */
    }
    b = (uint8_t)(ext_word & 0x00FFu);

    a = (uint8_t)(cpu->d[reg_dst] & 0x000000FFu);
    sum = (uint32_t)a + (uint32_t)b;
    byte_result = (uint8_t)sum;

    is_carry = sum > 0xFFu;
    is_overflow = ((~(a ^ b) & (a ^ byte_result)) & 0x80u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit immediate extension word */
    return AM_OK;
}

static am_status_t handle_add_w_imm_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    uint32_t sum;
    int is_carry;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the immediate read failed */
    }

    a = (uint16_t)(cpu->d[reg_dst] & 0x0000FFFFu);
    sum = (uint32_t)a + (uint32_t)b;
    word_result = (uint16_t)sum;

    is_carry = sum > 0xFFFFu;
    is_overflow = ((~(a ^ b) & (a ^ word_result)) & 0x8000u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit immediate extension word */
    return AM_OK;
}

/*
 * SUB.L Dn,Dn handler (Motorola MC68000 Family Programmer's Reference
 * Manual): subtracts the SOURCE data register (bits 2-0) from the
 * DESTINATION data register (bits 11-9), storing the difference back
 * into the destination (Dn - <ea> -> Dn, the same "Dn is the real
 * accumulator" shape as handle_add_l_dn_dn). The source register is
 * left unchanged. If reg_src == reg_dst (e.g. SUB.L D3,D3), the
 * result is ALWAYS exactly zero (Dn - Dn = 0 for any value) -
 * deterministic, unlike ADD.L's same-register case, which doubles the
 * value and is data-dependent.
 *
 * V/C/X computation is genuinely different from handle_add_l_dn_dn's,
 * not a copy with signs flipped:
 *
 *   - C (borrow): set when the destination is unsigned-less-than the
 *     source - a i.e. `a < b` on the plain uint32_t operands. Simpler
 *     than ADD.L's 64-bit-widening carry trick: a subtraction borrow
 *     doesn't need widening the way an addition carry does. Verified
 *     by hand: 3 - 5 -> borrow (3 < 5); 10 - 3 -> no borrow.
 *
 *   - V (signed overflow): (a^b) & (a^result) & 0x80000000 - note the
 *     missing "~" compared to ADD.L's formula. Subtraction overflows
 *     when the operands have DIFFERENT signs and the result's sign
 *     differs from the minuend's (a's); addition overflows when they
 *     share a sign. Verified by hand: 0x7FFFFFFF - 0xFFFFFFFF (i.e.
 *     0x7FFFFFFF - (-1)) = 0x80000000 -> overflow (positive minus
 *     negative wrapped to negative); 0x80000000 - 1 = 0x7FFFFFFF ->
 *     overflow (very negative minus positive wrapped to positive);
 *     3 - 5 = -2 -> no overflow (fits, despite the borrow); 10 - 3 = 7
 *     -> no overflow. All four V/C combinations occur, at different
 *     operand patterns than ADD.L's own matrix.
 *
 * V and C are computed independently, same rationale as
 * handle_add_l_dn_dn for not sharing a helper: the two formulas
 * differ enough (widening vs. plain comparison; negated vs.
 * non-negated XOR term) that a shared helper would need a branch
 * parameter, no cleaner than two short, independent straight-line
 * blocks - see releases/R0011_CPU_Sub_Long/docs/README.md.
 *
 * X is set identically to C (borrow) - an initial web search claiming
 * SUB does not affect X was checked and discarded during this
 * Release's planning: that is CMP's behavior (which explicitly
 * excludes X), not SUB's. N/Z follow the standard set_nz_flags shape,
 * from the full 32-bit result. No extension words: pc advances by
 * exactly 2. See releases/R0011_CPU_Sub_Long/specs/sub_semantics.md.
 */
static am_status_t handle_sub_l_dn_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;

    (void)memory;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    a = cpu->d[reg_dst];
    b = cpu->d[reg_src];
    result = a - b;

    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; SUB.L Dn,Dn has no extension words */
    return AM_OK;
}

/*
 * SUB.B Dn,Dn handler (Motorola MC68000 Family Programmer's Reference
 * Manual): subtracts the low BYTE of the SOURCE data register from the
 * low BYTE of the DESTINATION data register, storing the difference
 * back into the destination's low byte. Combines the same three
 * idioms handle_add_b_dn_dn combines (R0013): two-sided partial-width
 * read/write, widen-for-flags-only N/Z, and real V/C/X computation -
 * but using SUB.L's borrow/overflow formulas (plain comparison for
 * borrow, no "~" in the overflow trick), not ADD's.
 *
 * If reg_src == reg_dst (e.g. SUB.B D0,D0), the low byte is always
 * exactly zero regardless of D0's value - the same fact SUB.L D3,D3
 * established (R0011), unlike ADD.B's same-register case, which
 * doubles the value (R0013).
 *
 * Hand-verified boundary values (see
 * releases/R0014_CPU_Sub_Byte_Word/specs/sub_semantics_bw.md):
 * 0x7F-0xFF=0x80 (V=1,C=1); 0x80-0x01=0x7F (V=1,C=0); 3-5=0xFE
 * (V=0,C=1); ordinary differences have V=0,C=0.
 *
 * X is set identically to C (borrow). No extension words: pc advances
 * by exactly 2. See
 * releases/R0014_CPU_Sub_Byte_Word/specs/sub_semantics_bw.md.
 */
static am_status_t handle_sub_b_dn_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    int is_borrow;
    int is_overflow;

    (void)memory;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    a = (uint8_t)(cpu->d[reg_dst] & 0x000000FFu);
    b = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);
    byte_result = (uint8_t)(a - b);

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ byte_result) & 0x80u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; SUB.B Dn,Dn has no extension words */
    return AM_OK;
}

/*
 * SUB.W Dn,Dn handler (Motorola MC68000 Family Programmer's Reference
 * Manual): identical shape to handle_sub_b_dn_dn, one size class
 * wider. All arithmetic is computed at WORD width (sign bit 0x8000,
 * width 0xFFFF).
 *
 * Hand-verified boundary values (see
 * releases/R0014_CPU_Sub_Byte_Word/specs/sub_semantics_bw.md):
 * 0x7FFF-0xFFFF=0x8000 (V=1,C=1); 0x8000-0x0001=0x7FFF (V=1,C=0);
 * 3-5=0xFFFE (V=0,C=1); ordinary differences have V=0,C=0.
 *
 * X is set identically to C. No extension words: pc advances by
 * exactly 2. See
 * releases/R0014_CPU_Sub_Byte_Word/specs/sub_semantics_bw.md.
 */
static am_status_t handle_sub_w_dn_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    int is_borrow;
    int is_overflow;

    (void)memory;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    a = (uint16_t)(cpu->d[reg_dst] & 0x0000FFFFu);
    b = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);
    word_result = (uint16_t)(a - b);

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ word_result) & 0x8000u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; SUB.W Dn,Dn has no extension words */
    return AM_OK;
}

static am_status_t handle_sub_l_ai_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read32(memory, read_address_register(cpu, reg_src_an), &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed */
    }

    a = cpu->d[reg_dst];
    result = a - b;

    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Address Register Indirect has no extension word */
    return AM_OK;
}

static am_status_t handle_sub_l_dn_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t address;
    uint32_t src;
    uint32_t dst;
    uint32_t result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_dst_an);
    src = cpu->d[reg_src];

    status = am_memory_read32(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    result = dst - src;

    is_borrow = dst < src;
    is_overflow = (((dst ^ src) & (dst ^ result)) & 0x80000000u) != 0u;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Address Register Indirect has no extension word */
    return AM_OK;
}

static am_status_t handle_sub_b_ai_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read8(memory, read_address_register(cpu, reg_src_an), &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed */
    }

    a = (uint8_t)(cpu->d[reg_dst] & 0x000000FFu);
    byte_result = (uint8_t)(a - b);

    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ byte_result)) & 0x80u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Address Register Indirect has no extension word */
    return AM_OK;
}

static am_status_t handle_sub_w_ai_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, read_address_register(cpu, reg_src_an), &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed */
    }

    a = (uint16_t)(cpu->d[reg_dst] & 0x0000FFFFu);
    word_result = (uint16_t)(a - b);

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ word_result) & 0x8000u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Address Register Indirect has no extension word */
    return AM_OK;
}

static am_status_t handle_sub_b_dn_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t address;
    uint8_t src;
    uint8_t dst;
    uint8_t byte_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_dst_an);
    src = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    status = am_memory_read8(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    byte_result = (uint8_t)(dst - src);

    is_borrow = dst < src;
    is_overflow = (((dst ^ src) & (dst ^ byte_result)) & 0x80u) != 0u;

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Address Register Indirect has no extension word */
    return AM_OK;
}

static am_status_t handle_sub_w_dn_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t address;
    uint16_t src;
    uint16_t dst;
    uint16_t word_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_dst_an);
    src = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    status = am_memory_read16(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    word_result = (uint16_t)(dst - src);

    is_borrow = dst < src;
    is_overflow = ((dst ^ src) & (dst ^ word_result) & 0x8000u) != 0u;

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Address Register Indirect has no extension word */
    return AM_OK;
}

static am_status_t handle_sub_l_pi_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_src_an);

    status = am_memory_read32(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change - the address register is NOT incremented */
    }

    write_address_register(cpu, reg_src_an, address + 4u);

    a = cpu->d[reg_dst];
    result = a - b;

    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Postincrement has no extension word */
    return AM_OK;
}

static am_status_t handle_sub_b_pi_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t address;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_src_an);

    status = am_memory_read8(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - the address register is NOT incremented */
    }

    write_address_register(cpu, reg_src_an, address + postincrement_byte_amount(reg_src_an));

    a = (uint8_t)(cpu->d[reg_dst] & 0x000000FFu);
    byte_result = (uint8_t)(a - b);

    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ byte_result)) & 0x80u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Postincrement has no extension word */
    return AM_OK;
}

static am_status_t handle_sub_w_pi_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t address;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_src_an);

    status = am_memory_read16(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - the address register is NOT incremented */
    }

    write_address_register(cpu, reg_src_an, address + 2u); /* WORD size: no A7 exception, the increment is already even */

    a = (uint16_t)(cpu->d[reg_dst] & 0x0000FFFFu);
    word_result = (uint16_t)(a - b);

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ word_result) & 0x8000u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Postincrement has no extension word */
    return AM_OK;
}

static am_status_t handle_sub_l_dn_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t address;
    uint32_t src;
    uint32_t dst;
    uint32_t result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_dst_an);
    src = cpu->d[reg_src];

    status = am_memory_read32(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT incremented */
    }

    result = dst - src;

    is_borrow = dst < src;
    is_overflow = (((dst ^ src) & (dst ^ result)) & 0x80000000u) != 0u;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn and the address register were never touched */
    }

    write_address_register(cpu, reg_dst_an, address + 4u);

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Postincrement has no extension word */
    return AM_OK;
}

static am_status_t handle_sub_b_dn_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t address;
    uint8_t src;
    uint8_t dst;
    uint8_t byte_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_dst_an);
    src = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    status = am_memory_read8(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT incremented */
    }

    byte_result = (uint8_t)(dst - src);

    is_borrow = dst < src;
    is_overflow = (((dst ^ src) & (dst ^ byte_result)) & 0x80u) != 0u;

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn and the address register were never touched */
    }

    write_address_register(cpu, reg_dst_an, address + postincrement_byte_amount(reg_dst_an));

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Postincrement has no extension word */
    return AM_OK;
}

static am_status_t handle_sub_w_dn_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t address;
    uint16_t src;
    uint16_t dst;
    uint16_t word_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_dst_an);
    src = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    status = am_memory_read16(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT incremented */
    }

    word_result = (uint16_t)(dst - src);

    is_borrow = dst < src;
    is_overflow = ((dst ^ src) & (dst ^ word_result) & 0x8000u) != 0u;

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn and the address register were never touched */
    }

    write_address_register(cpu, reg_dst_an, address + 2u); /* WORD size: no A7 exception, the increment is already even */

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Postincrement has no extension word */
    return AM_OK;
}

static am_status_t handle_sub_l_pd_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t new_address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_src_an) - 4u;

    status = am_memory_read32(memory, new_address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change - the address register is NOT decremented */
    }

    write_address_register(cpu, reg_src_an, new_address);

    a = cpu->d[reg_dst];
    result = a - b;

    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Predecrement has no extension word */
    return AM_OK;
}

static am_status_t handle_sub_l_dn_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t new_address;
    uint32_t src;
    uint32_t dst;
    uint32_t result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_dst_an) - 4u;
    src = cpu->d[reg_src];

    status = am_memory_read32(memory, new_address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT decremented */
    }

    result = dst - src;

    is_borrow = dst < src;
    is_overflow = (((dst ^ src) & (dst ^ result)) & 0x80000000u) != 0u;

    status = am_memory_write32(memory, new_address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn and the address register were never touched */
    }

    write_address_register(cpu, reg_dst_an, new_address);

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Predecrement has no extension word */
    return AM_OK;
}

static am_status_t handle_sub_b_pd_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t new_address;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_src_an) - predecrement_byte_amount(reg_src_an);

    status = am_memory_read8(memory, new_address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - the address register is NOT decremented */
    }

    write_address_register(cpu, reg_src_an, new_address);

    a = (uint8_t)(cpu->d[reg_dst] & 0x000000FFu);
    byte_result = (uint8_t)(a - b);

    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ byte_result)) & 0x80u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Predecrement has no extension word */
    return AM_OK;
}

static am_status_t handle_sub_w_pd_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t new_address;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_src_an) - 2u; /* WORD size: no A7 exception, the decrement is already even */

    status = am_memory_read16(memory, new_address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - the address register is NOT decremented */
    }

    write_address_register(cpu, reg_src_an, new_address);

    a = (uint16_t)(cpu->d[reg_dst] & 0x0000FFFFu);
    word_result = (uint16_t)(a - b);

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ word_result) & 0x8000u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Predecrement has no extension word */
    return AM_OK;
}

static am_status_t handle_sub_b_dn_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t new_address;
    uint8_t src;
    uint8_t dst;
    uint8_t byte_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_dst_an) - predecrement_byte_amount(reg_dst_an);
    src = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    status = am_memory_read8(memory, new_address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT decremented */
    }

    byte_result = (uint8_t)(dst - src);

    is_borrow = dst < src;
    is_overflow = (((dst ^ src) & (dst ^ byte_result)) & 0x80u) != 0u;

    status = am_memory_write8(memory, new_address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn and the address register were never touched */
    }

    write_address_register(cpu, reg_dst_an, new_address);

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Predecrement has no extension word */
    return AM_OK;
}

static am_status_t handle_sub_w_dn_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t new_address;
    uint16_t src;
    uint16_t dst;
    uint16_t word_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_dst_an) - 2u; /* WORD size: no A7 exception, the decrement is already even */
    src = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    status = am_memory_read16(memory, new_address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT decremented */
    }

    word_result = (uint16_t)(dst - src);

    is_borrow = dst < src;
    is_overflow = (((dst ^ src) & (dst ^ word_result)) & 0x8000u) != 0u;

    status = am_memory_write16(memory, new_address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn and the address register were never touched */
    }

    write_address_register(cpu, reg_dst_an, new_address);

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Predecrement has no extension word */
    return AM_OK;
}

/*
 * SUB.L (d16,An),Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the FOURTH SUB addressing-mode mechanism -
 * Displacement. Reads a 16-bit extension word at pc+2, sign-extends
 * it, adds it to An's own value (read_address_register, unchanged
 * reuse), and fetches the resulting effective address's own long
 * value. Two sequential fallible Memory reads: on EITHER failure, cpu
 * is left completely unmodified - pc is NOT advanced even if the
 * extension word was already read, since nothing commits until BOTH
 * reads succeed. See AM_CPU_OPCODE_SUB_L_DI_DN_MASK's own doc comment
 * in am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_sub_l_di_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read32(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = cpu->d[reg_dst];
    result = a - b;

    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

/*
 * SUB.L Dn,(d16,An) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0099's own write-direction mirror - a
 * read-modify-write PLUS an extension-word fetch. Reads a 16-bit
 * extension word at pc+2, sign-extends it, adds it to An's own value
 * to form the effective address, reads the OLD 32-bit value there,
 * subtracts Dn from it, and writes the result back to that SAME
 * address. Three sequential fallible Memory operations: on ANY
 * failure, cpu is left completely unmodified - pc is NOT advanced even
 * if earlier operations already succeeded. See
 * AM_CPU_OPCODE_SUB_L_DN_DI_MASK's own doc comment in am_cpu.h for the
 * full derivation and rationale.
 */
static am_status_t handle_sub_l_dn_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint32_t src;
    uint32_t dst;
    uint32_t result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_dst_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);
    src = cpu->d[reg_src];

    status = am_memory_read32(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    result = dst - src;

    is_borrow = dst < src;
    is_overflow = (((dst ^ src) & (dst ^ result)) & 0x80000000u) != 0u;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_sub_b_di_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read8(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - pc is NOT advanced */
    }

    a = (uint8_t)(cpu->d[reg_dst] & 0x000000FFu);
    byte_result = (uint8_t)(a - b);

    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ byte_result)) & 0x80u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_sub_w_di_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read16(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - pc is NOT advanced */
    }

    a = (uint16_t)(cpu->d[reg_dst] & 0x0000FFFFu);
    word_result = (uint16_t)(a - b);

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ word_result) & 0x8000u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_sub_b_dn_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint8_t src;
    uint8_t dst;
    uint8_t byte_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_dst_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);
    src = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    status = am_memory_read8(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    byte_result = (uint8_t)(dst - src);

    is_borrow = dst < src;
    is_overflow = (((dst ^ src) & (dst ^ byte_result)) & 0x80u) != 0u;

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_sub_w_dn_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint16_t src;
    uint16_t dst;
    uint16_t word_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_dst_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);
    src = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    status = am_memory_read16(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    word_result = (uint16_t)(dst - src);

    is_borrow = dst < src;
    is_overflow = (((dst ^ src) & (dst ^ word_result)) & 0x8000u) != 0u;

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

/*
 * SUB.L (d8,An,Xn),Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the FIFTH SUB addressing-mode mechanism -
 * Indexed. Reads a 16-bit brief extension word at pc+2 (index register
 * type/number/size bits plus an 8-bit signed displacement), computes
 * the effective address as base + index + displacement, and fetches
 * that address's own long value. Two sequential fallible Memory reads:
 * on EITHER failure, cpu is left completely unmodified - pc is NOT
 * advanced even if the extension word was already read. See
 * AM_CPU_OPCODE_SUB_L_IX_DN_MASK's own doc comment in am_cpu.h for the
 * full derivation and rationale.
 */
static am_status_t handle_sub_l_ix_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read32(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = cpu->d[reg_dst];
    result = a - b;

    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

/*
 * SUB.L Dn,(d8,An,Xn) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the write-direction mirror of handle_sub_l_ix_dn
 * above - a read-modify-write (like handle_sub_l_dn_an's own shape)
 * PLUS the brief-extension-word fetch handle_sub_l_ix_dn already
 * established. Three sequential fallible Memory operations: the
 * extension-word read (first, at pc+2), then the destination read (at
 * the three-term-sum effective address), then the destination write
 * (at that same address). On ANY of the three failing, cpu is left
 * completely unmodified and pc is NOT advanced. See
 * AM_CPU_OPCODE_SUB_L_DN_IX_MASK's own doc comment in am_cpu.h for the
 * full derivation and rationale.
 */
static am_status_t handle_sub_l_dn_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_dst_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);
    b = cpu->d[reg_src];

    status = am_memory_read32(memory, address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    result = a - b;
    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though both reads already succeeded */
    }

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

/*
 * SUB.B (d8,An,Xn),Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0105's own byte second wave, combining R0105's
 * own Indexed address-computation machinery with R0089's own narrow
 * read. See AM_CPU_OPCODE_SUB_B_IX_DN_MASK's own doc comment in
 * am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_sub_b_ix_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read8(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = (uint8_t)(cpu->d[reg_dst] & 0x000000FFu);
    byte_result = (uint8_t)(a - b);

    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ byte_result)) & 0x80u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

/*
 * SUB.W (d8,An,Xn),Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0105's own word second wave, combining R0105's
 * own Indexed address-computation machinery with R0089's own narrow
 * read. See AM_CPU_OPCODE_SUB_W_IX_DN_MASK's own doc comment in
 * am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_sub_w_ix_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read16(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = (uint16_t)(cpu->d[reg_dst] & 0x0000FFFFu);
    word_result = (uint16_t)(a - b);

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ word_result) & 0x8000u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

/*
 * SUB.B Dn,(d8,An,Xn) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the write-direction mirror of handle_sub_b_ix_dn
 * above, combining R0106's own read-modify-write-plus-extension-word
 * ordering with R0090's own narrow-width write-direction shape. See
 * AM_CPU_OPCODE_SUB_B_DN_IX_MASK's own doc comment in am_cpu.h for the
 * full derivation and rationale.
 */
static am_status_t handle_sub_b_dn_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint8_t src;
    uint8_t dst;
    uint8_t byte_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_dst_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);
    src = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    status = am_memory_read8(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    byte_result = (uint8_t)(dst - src);
    is_borrow = dst < src;
    is_overflow = (((dst ^ src) & (dst ^ byte_result)) & 0x80u) != 0u;

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though both reads already succeeded */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

/*
 * SUB.W Dn,(d8,An,Xn) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the write-direction mirror of handle_sub_w_ix_dn
 * above, combining R0106's own read-modify-write-plus-extension-word
 * ordering with R0090's own narrow-width write-direction shape. See
 * AM_CPU_OPCODE_SUB_W_DN_IX_MASK's own doc comment in am_cpu.h for the
 * full derivation and rationale.
 */
static am_status_t handle_sub_w_dn_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint16_t src;
    uint16_t dst;
    uint16_t word_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_dst_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);
    src = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    status = am_memory_read16(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    word_result = (uint16_t)(dst - src);
    is_borrow = dst < src;
    is_overflow = ((dst ^ src) & (dst ^ word_result) & 0x8000u) != 0u;

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though both reads already succeeded */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

/*
 * SUB.L (xxx).W,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the SIXTH SUB addressing-mode mechanism -
 * Absolute Short. No `read_address_register` call at all: the
 * effective address IS the sign-extended 16-bit extension word. See
 * AM_CPU_OPCODE_SUB_L_AW_DN_MASK's own doc comment in am_cpu.h for
 * the full derivation and rationale.
 */
static am_status_t handle_sub_l_aw_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;

    status = am_memory_read32(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = cpu->d[reg_dst];
    result = a - b;

    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit absolute-address extension word */
    return AM_OK;
}

/*
 * SUB.L Dn,(xxx).W handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the write-direction mirror of
 * handle_sub_l_aw_dn above - a read-modify-write with no base
 * register at all. See AM_CPU_OPCODE_SUB_L_DN_AW_MASK's own doc
 * comment in am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_sub_l_dn_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint16_t ext_word;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;
    b = cpu->d[reg_src];

    status = am_memory_read32(memory, address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    result = a - b;
    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit absolute-address extension word */
    return AM_OK;
}

/*
 * SUB.B (xxx).W,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0109's own byte second wave, combining R0109's
 * own no-base-register address computation with R0089's own narrow
 * read. See AM_CPU_OPCODE_SUB_B_AW_DN_MASK's own doc comment in
 * am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_sub_b_aw_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint32_t address;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;

    status = am_memory_read8(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = (uint8_t)(cpu->d[reg_dst] & 0x000000FFu);
    byte_result = (uint8_t)(a - b);

    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ byte_result)) & 0x80u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit absolute-address extension word */
    return AM_OK;
}

/*
 * SUB.W (xxx).W,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0109's own word second wave, combining R0109's
 * own no-base-register address computation with R0089's own narrow
 * read. See AM_CPU_OPCODE_SUB_W_AW_DN_MASK's own doc comment in
 * am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_sub_w_aw_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint32_t address;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;

    status = am_memory_read16(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = (uint16_t)(cpu->d[reg_dst] & 0x0000FFFFu);
    word_result = (uint16_t)(a - b);

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ word_result) & 0x8000u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit absolute-address extension word */
    return AM_OK;
}

/*
 * SUB.B Dn,(xxx).W handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the write-direction mirror of handle_sub_b_aw_dn
 * above, combining R0110's own extension-word-first read-modify-write
 * ordering with R0090's own narrow-width write-direction shape. See
 * AM_CPU_OPCODE_SUB_B_DN_AW_MASK's own doc comment in am_cpu.h for the
 * full derivation and rationale.
 */
static am_status_t handle_sub_b_dn_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint16_t ext_word;
    uint32_t address;
    uint8_t src;
    uint8_t dst;
    uint8_t byte_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;
    src = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    status = am_memory_read8(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    byte_result = (uint8_t)(dst - src);
    is_borrow = dst < src;
    is_overflow = (((dst ^ src) & (dst ^ byte_result)) & 0x80u) != 0u;

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit absolute-address extension word */
    return AM_OK;
}

/*
 * SUB.W Dn,(xxx).W handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the write-direction mirror of handle_sub_w_aw_dn
 * above, combining R0110's own extension-word-first read-modify-write
 * ordering with R0090's own narrow-width write-direction shape. See
 * AM_CPU_OPCODE_SUB_W_DN_AW_MASK's own doc comment in am_cpu.h for the
 * full derivation and rationale.
 */
static am_status_t handle_sub_w_dn_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint16_t ext_word;
    uint32_t address;
    uint16_t src;
    uint16_t dst;
    uint16_t word_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;
    src = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    status = am_memory_read16(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    word_result = (uint16_t)(dst - src);
    is_borrow = dst < src;
    is_overflow = ((dst ^ src) & (dst ^ word_result) & 0x8000u) != 0u;

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit absolute-address extension word */
    return AM_OK;
}

/*
 * SUB.L (xxx).L,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the SEVENTH SUB addressing-mode mechanism -
 * Absolute Long. Reads the 32-bit absolute address directly via a
 * single am_memory_read32 call - no sign-extension needed, already
 * full-width. See AM_CPU_OPCODE_SUB_L_AL_DN_MASK's own doc comment in
 * am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_sub_l_al_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }

    status = am_memory_read32(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the address word was already read */
    }

    a = cpu->d[reg_dst];
    result = a - b;

    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 6u; /* opcode word + four bytes forming the 32-bit absolute address */
    return AM_OK;
}

/*
 * SUB.L Dn,(xxx).L handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the write-direction mirror of handle_sub_l_al_dn
 * above - a read-modify-write with no base register at all, using
 * R0113's own single-32-bit-read address formula. See
 * AM_CPU_OPCODE_SUB_L_DN_AL_MASK's own doc comment in am_cpu.h for the
 * full derivation and rationale.
 */
static am_status_t handle_sub_l_dn_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }
    b = cpu->d[reg_src];

    status = am_memory_read32(memory, address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    result = a - b;
    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 6u; /* opcode word + four bytes forming the 32-bit absolute address */
    return AM_OK;
}

/*
 * SUB.B (xxx).L,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0113's own byte second wave, combining R0113's
 * own no-base-register/no-sign-extension address computation with
 * R0089's own narrow read. See AM_CPU_OPCODE_SUB_B_AL_DN_MASK's own
 * doc comment in am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_sub_b_al_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t address;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }

    status = am_memory_read8(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the address word was already read */
    }

    a = (uint8_t)(cpu->d[reg_dst] & 0x000000FFu);
    byte_result = (uint8_t)(a - b);

    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ byte_result)) & 0x80u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 6u; /* opcode word + four bytes forming the 32-bit absolute address */
    return AM_OK;
}

/*
 * SUB.W (xxx).L,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0113's own word second wave, combining R0113's
 * own no-base-register/no-sign-extension address computation with
 * R0089's own narrow read. See AM_CPU_OPCODE_SUB_W_AL_DN_MASK's own
 * doc comment in am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_sub_w_al_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t address;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }

    status = am_memory_read16(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the address word was already read */
    }

    a = (uint16_t)(cpu->d[reg_dst] & 0x0000FFFFu);
    word_result = (uint16_t)(a - b);

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ word_result) & 0x8000u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 6u; /* opcode word + four bytes forming the 32-bit absolute address */
    return AM_OK;
}

/*
 * SUB.B Dn,(xxx).L handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the write-direction mirror of handle_sub_b_al_dn
 * above, combining R0114's own address-word-first read-modify-write
 * ordering with R0090's own narrow-width write-direction shape. See
 * AM_CPU_OPCODE_SUB_B_DN_AL_MASK's own doc comment in am_cpu.h for the
 * full derivation and rationale.
 */
static am_status_t handle_sub_b_dn_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint32_t address;
    uint8_t src;
    uint8_t dst;
    uint8_t byte_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }
    src = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    status = am_memory_read8(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    byte_result = (uint8_t)(dst - src);
    is_borrow = dst < src;
    is_overflow = (((dst ^ src) & (dst ^ byte_result)) & 0x80u) != 0u;

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 6u; /* opcode word + four bytes forming the 32-bit absolute address */
    return AM_OK;
}

/*
 * SUB.W Dn,(xxx).L handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the write-direction mirror of handle_sub_w_al_dn
 * above, combining R0114's own address-word-first read-modify-write
 * ordering with R0090's own narrow-width write-direction shape. See
 * AM_CPU_OPCODE_SUB_W_DN_AL_MASK's own doc comment in am_cpu.h for the
 * full derivation and rationale.
 */
static am_status_t handle_sub_w_dn_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint32_t address;
    uint16_t src;
    uint16_t dst;
    uint16_t word_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }
    src = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    status = am_memory_read16(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    word_result = (uint16_t)(dst - src);
    is_borrow = dst < src;
    is_overflow = ((dst ^ src) & (dst ^ word_result) & 0x8000u) != 0u;

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 6u; /* opcode word + four bytes forming the 32-bit absolute address */
    return AM_OK;
}

/*
 * SUB.L (d16,PC),Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the EIGHTH SUB addressing-mode mechanism -
 * PC-relative Displacement. The base is cpu->pc + 2 (the address of
 * the extension word itself), not any entry in cpu->d[]/cpu->a[]. See
 * AM_CPU_OPCODE_SUB_L_PCDI_DN_MASK's own doc comment in am_cpu.h for
 * the full derivation and rationale.
 */
static am_status_t handle_sub_l_pcdi_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read32(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = cpu->d[reg_dst];
    result = a - b;

    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

/*
 * SUB.B/W (d16,PC),Dn handlers (Motorola MC68000 Family Programmer's
 * Reference Manual): PC-relative Displacement's own byte/word wave,
 * its only direction. Same base formula as handle_sub_l_pcdi_dn
 * (cpu->pc + 2), narrowed to byte/word width. See
 * AM_CPU_OPCODE_SUB_B_PCDI_DN_MASK's own doc comment in am_cpu.h for
 * the full derivation and rationale.
 */
static am_status_t handle_sub_b_pcdi_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read8(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = (uint8_t)(cpu->d[reg_dst] & 0x000000FFu);
    byte_result = (uint8_t)(a - b);

    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ byte_result)) & 0x80u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_sub_w_pcdi_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read16(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = (uint16_t)(cpu->d[reg_dst] & 0x0000FFFFu);
    word_result = (uint16_t)(a - b);

    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ word_result)) & 0x8000u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

/*
 * SUB.L (d8,PC,Xn),Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the NINTH SUB addressing-mode mechanism - Program
 * Counter Indirect with Index. Combines R0105's own index-decode
 * machinery unchanged with R0117's own program-counter-as-base
 * machinery (`cpu->pc + 2` substituted for
 * `read_address_register(cpu, reg_an)` as the base term only - the
 * index term still reads a real register via `read_address_register`/
 * `cpu->d[]`). See AM_CPU_OPCODE_SUB_L_PCIX_DN_MASK's own doc comment
 * in am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_sub_l_pcix_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read32(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = cpu->d[reg_dst];
    result = a - b;

    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

/*
 * SUB.B/W (d8,PC,Xn),Dn handlers (Motorola MC68000 Family Programmer's
 * Reference Manual): PC-relative Indexed's own byte/word wave, its
 * only direction. Same base/index-decode formula as
 * handle_sub_l_pcix_dn, narrowed to byte/word width. See
 * AM_CPU_OPCODE_SUB_B_PCIX_DN_MASK's own doc comment in am_cpu.h for
 * the full derivation and rationale.
 */
static am_status_t handle_sub_b_pcix_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read8(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = (uint8_t)(cpu->d[reg_dst] & 0x000000FFu);
    byte_result = (uint8_t)(a - b);

    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ byte_result)) & 0x80u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

static am_status_t handle_sub_w_pcix_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read16(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = (uint16_t)(cpu->d[reg_dst] & 0x0000FFFFu);
    word_result = (uint16_t)(a - b);

    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ word_result)) & 0x8000u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

/*
 * SUB.L #imm,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the TENTH AND FINAL SUB addressing-mode
 * mechanism - Immediate. No effective address at all - the two
 * extension words themselves ARE the operand's own value, reused
 * directly from ADD's own R0085/MOVE's own R0057 finding. See
 * AM_CPU_OPCODE_SUB_L_IMM_DN_MASK's own doc comment in am_cpu.h for
 * the full derivation and rationale, including why this mechanism has
 * NO write direction at all, for a genuinely different reason than
 * either PC-relative mechanism.
 */
static am_status_t handle_sub_l_imm_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the immediate read failed */
    }

    a = cpu->d[reg_dst];
    result = a - b;

    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 6u; /* opcode word + two 16-bit immediate extension words */
    return AM_OK;
}

/*
 * SUB.B/W #imm,Dn handlers (Motorola MC68000 Family Programmer's
 * Reference Manual): Immediate's own byte/word wave, its only
 * direction. The byte form reads a FULL 16-bit extension word and
 * masks to the low 8 bits - real MC68000 hardware never fetches a
 * standalone 8-bit extension word. See
 * AM_CPU_OPCODE_SUB_B_IMM_DN_MASK's own doc comment in am_cpu.h for
 * the full derivation and rationale.
 */
static am_status_t handle_sub_b_imm_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the immediate read failed */
    }
    b = (uint8_t)(ext_word & 0x00FFu);

    a = (uint8_t)(cpu->d[reg_dst] & 0x000000FFu);
    byte_result = (uint8_t)(a - b);

    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ byte_result)) & 0x80u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit immediate extension word */
    return AM_OK;
}

static am_status_t handle_sub_w_imm_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the immediate read failed */
    }

    a = (uint16_t)(cpu->d[reg_dst] & 0x0000FFFFu);
    word_result = (uint16_t)(a - b);

    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ word_result)) & 0x8000u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit immediate extension word */
    return AM_OK;
}

/*
 * CMP.L Dn,Dn handler (Motorola MC68000 Family Programmer's Reference
 * Manual): computes DESTINATION - SOURCE purely to set N/Z/V/C - this
 * is the project's first instruction that computes a result and NEVER
 * STORES it anywhere. Every prior handler (back to handle_moveq,
 * R0005) wrote to at least one register; handle_cmp_l_dn_dn writes to
 * none. Both operand registers are only ever read.
 *
 * V/C formulas are reused verbatim from handle_sub_l_dn_dn's (the
 * same underlying subtraction, "as if the source operand were
 * subtracted from the destination"): C is a plain unsigned comparison
 * (a < b, borrow), V is (a^b) & (a^result) & 0x80000000 (no "~", the
 * subtraction-overflow shape). Re-verified independently this
 * Release rather than trusted by inheritance from SUB.L - a
 * copy-paste sign error would be a real, easy, silent mistake here.
 *
 * X is explicitly NOT affected - the defining difference from
 * handle_sub_l_dn_dn, which sets X identically to C. This handler
 * deliberately does not touch AM_CPU_SR_X at all, the same
 * leave-alone shape handle_move_l_dn_dn/handle_move_b_dn_dn/
 * handle_move_w_dn_dn use for X, not SUB.L's active-computation shape.
 *
 * N/Z follow the standard set_nz_flags shape, from the computed (but
 * discarded) result. No extension words: pc advances by exactly 2.
 * See releases/R0012_CPU_Cmp_Long/specs/cmp_semantics.md.
 */
static am_status_t handle_cmp_l_dn_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;

    (void)memory;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    a = cpu->d[reg_dst];
    b = cpu->d[reg_src];
    result = a - b; /* computed for flags only - never stored */

    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 2u; /* opcode word only; CMP.L Dn,Dn has no extension words */
    return AM_OK;
}

/*
 * CMP.B Dn,Dn handler (Motorola MC68000 Family Programmer's Reference
 * Manual): computes low-BYTE(DESTINATION) - low-BYTE(SOURCE) purely
 * to set N/Z/V/C at byte width - never stored anywhere, same
 * "compute but never store" shape as handle_cmp_l_dn_dn. Combines the
 * simplest form of the two-sided idiom: only a partial-width READ is
 * needed (no masked-preserve store, since nothing is ever written),
 * widen-for-flags-only N/Z, and real byte-width V/C computation using
 * handle_sub_b_dn_dn's own formulas (R0014).
 *
 * X is explicitly NOT touched - same convention as handle_cmp_l_dn_dn,
 * unlike handle_sub_b_dn_dn's X-mirrors-C. If reg_src == reg_dst
 * (e.g. CMP.B D0,D0), the low bytes are always equal - Z is always
 * set, and nothing is modified at all (not even to a computed zero
 * the way SUB.B D0,D0 still writes).
 *
 * Hand-verified boundary values (reused from
 * releases/R0014_CPU_Sub_Byte_Word/specs/sub_semantics_bw.md, same
 * underlying subtraction): 0x7F-0xFF=0x80 (V=1,C=1); 0x80-0x01=0x7F
 * (V=1,C=0); 3-5=0xFE (V=0,C=1); ordinary differences have V=0,C=0.
 *
 * No extension words: pc advances by exactly 2. See
 * releases/R0015_CPU_Cmp_Byte_Word/specs/cmp_semantics_bw.md.
 */
static am_status_t handle_cmp_b_dn_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    int is_borrow;
    int is_overflow;

    (void)memory;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    a = (uint8_t)(cpu->d[reg_dst] & 0x000000FFu);
    b = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);
    byte_result = (uint8_t)(a - b); /* computed for flags only - never stored */

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ byte_result) & 0x80u) != 0u;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 2u; /* opcode word only; CMP.B Dn,Dn has no extension words */
    return AM_OK;
}

/*
 * CMP.W Dn,Dn handler (Motorola MC68000 Family Programmer's Reference
 * Manual): identical shape to handle_cmp_b_dn_dn, one size class
 * wider. All arithmetic is computed at WORD width (sign bit 0x8000,
 * width 0xFFFF), using handle_sub_w_dn_dn's own formulas (R0014).
 *
 * Hand-verified boundary values (reused from sub_semantics_bw.md):
 * 0x7FFF-0xFFFF=0x8000 (V=1,C=1); 0x8000-0x0001=0x7FFF (V=1,C=0);
 * 3-5=0xFFFE (V=0,C=1); ordinary differences have V=0,C=0.
 *
 * No extension words: pc advances by exactly 2. See
 * releases/R0015_CPU_Cmp_Byte_Word/specs/cmp_semantics_bw.md.
 */
static am_status_t handle_cmp_w_dn_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    int is_borrow;
    int is_overflow;

    (void)memory;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    a = (uint16_t)(cpu->d[reg_dst] & 0x0000FFFFu);
    b = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);
    word_result = (uint16_t)(a - b); /* computed for flags only - never stored */

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ word_result) & 0x8000u) != 0u;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 2u; /* opcode word only; CMP.W Dn,Dn has no extension words */
    return AM_OK;
}

/*
 * CMP.L (An),Dn handler - see AM_CPU_OPCODE_CMP_L_AI_DN_MASK's own doc
 * comment in am_cpu.h for the full derivation. Result is computed
 * purely for flags and never stored (CMP's own defining shape); X is
 * never touched.
 */
static am_status_t handle_cmp_l_ai_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read32(memory, read_address_register(cpu, reg_src_an), &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed */
    }

    a = cpu->d[reg_dst];
    result = a - b; /* computed for flags only - never stored, per CMP's own semantics */

    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 2u; /* opcode word only; Address Register Indirect has no extension word */
    return AM_OK;
}

/*
 * CMP.B (An),Dn / CMP.W (An),Dn handlers - see
 * AM_CPU_OPCODE_CMP_B_AI_DN_MASK's own doc comment in am_cpu.h for the
 * full derivation. Same "compute but never store, X never touched"
 * shape as handle_cmp_l_ai_dn, narrowed to byte/word width.
 */
static am_status_t handle_cmp_b_ai_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read8(memory, read_address_register(cpu, reg_src_an), &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed */
    }

    a = (uint8_t)(cpu->d[reg_dst] & 0x000000FFu);
    byte_result = (uint8_t)(a - b); /* computed for flags only - never stored */

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ byte_result) & 0x80u) != 0u;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 2u; /* opcode word only; Address Register Indirect has no extension word */
    return AM_OK;
}

static am_status_t handle_cmp_w_ai_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, read_address_register(cpu, reg_src_an), &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed */
    }

    a = (uint16_t)(cpu->d[reg_dst] & 0x0000FFFFu);
    word_result = (uint16_t)(a - b); /* computed for flags only - never stored */

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ word_result) & 0x8000u) != 0u;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 2u; /* opcode word only; Address Register Indirect has no extension word */
    return AM_OK;
}

/*
 * CMP.L (An)+,Dn handler - see AM_CPU_OPCODE_CMP_L_PI_DN_MASK's own
 * doc comment in am_cpu.h for the full derivation. The comparison
 * result is never stored, but An IS incremented by 4 after the read -
 * two independent facts, not one.
 */
static am_status_t handle_cmp_l_pi_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_src_an);

    status = am_memory_read32(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change - the address register is NOT incremented */
    }

    write_address_register(cpu, reg_src_an, address + 4u);

    a = cpu->d[reg_dst];
    result = a - b; /* computed for flags only - never stored, per CMP's own semantics */

    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 2u; /* opcode word only; Postincrement has no extension word */
    return AM_OK;
}

/*
 * CMP.B (An)+,Dn / CMP.W (An)+,Dn handlers - see
 * AM_CPU_OPCODE_CMP_B_PI_DN_MASK's own doc comment in am_cpu.h for
 * the full derivation.
 */
static am_status_t handle_cmp_b_pi_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t address;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_src_an);

    status = am_memory_read8(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - the address register is NOT incremented */
    }

    write_address_register(cpu, reg_src_an, address + postincrement_byte_amount(reg_src_an));

    a = (uint8_t)(cpu->d[reg_dst] & 0x000000FFu);
    byte_result = (uint8_t)(a - b); /* computed for flags only - never stored */

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ byte_result) & 0x80u) != 0u;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 2u; /* opcode word only; Postincrement has no extension word */
    return AM_OK;
}

static am_status_t handle_cmp_w_pi_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t address;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_src_an);

    status = am_memory_read16(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - the address register is NOT incremented */
    }

    write_address_register(cpu, reg_src_an, address + 2u); /* WORD size: no A7 exception, the increment is already even */

    a = (uint16_t)(cpu->d[reg_dst] & 0x0000FFFFu);
    word_result = (uint16_t)(a - b); /* computed for flags only - never stored */

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ word_result) & 0x8000u) != 0u;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 2u; /* opcode word only; Postincrement has no extension word */
    return AM_OK;
}

/*
 * CMP.L -(An),Dn handler - see AM_CPU_OPCODE_CMP_L_PD_DN_MASK's own
 * doc comment in am_cpu.h for the full derivation. The new
 * (decremented) address is computed first but only committed to An
 * after a successful read.
 */
static am_status_t handle_cmp_l_pd_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t new_address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_src_an) - 4u;

    status = am_memory_read32(memory, new_address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change - the address register is NOT decremented */
    }

    write_address_register(cpu, reg_src_an, new_address);

    a = cpu->d[reg_dst];
    result = a - b; /* computed for flags only - never stored, per CMP's own semantics */

    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 2u; /* opcode word only; Predecrement has no extension word */
    return AM_OK;
}

/*
 * CMP.B -(An),Dn / CMP.W -(An),Dn handlers - see
 * AM_CPU_OPCODE_CMP_B_PD_DN_MASK's own doc comment in am_cpu.h for
 * the full derivation.
 */
static am_status_t handle_cmp_b_pd_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t new_address;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_src_an) - predecrement_byte_amount(reg_src_an);

    status = am_memory_read8(memory, new_address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - the address register is NOT decremented */
    }

    write_address_register(cpu, reg_src_an, new_address);

    a = (uint8_t)(cpu->d[reg_dst] & 0x000000FFu);
    byte_result = (uint8_t)(a - b); /* computed for flags only - never stored */

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ byte_result) & 0x80u) != 0u;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 2u; /* opcode word only; Predecrement has no extension word */
    return AM_OK;
}

static am_status_t handle_cmp_w_pd_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t new_address;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_src_an) - 2u; /* WORD size: no A7 exception, the decrement is already even */

    status = am_memory_read16(memory, new_address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - the address register is NOT decremented */
    }

    write_address_register(cpu, reg_src_an, new_address);

    a = (uint16_t)(cpu->d[reg_dst] & 0x0000FFFFu);
    word_result = (uint16_t)(a - b); /* computed for flags only - never stored */

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ word_result) & 0x8000u) != 0u;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 2u; /* opcode word only; Predecrement has no extension word */
    return AM_OK;
}

/*
 * CMP.L (d16,An),Dn handler - see AM_CPU_OPCODE_CMP_L_DI_DN_MASK's own
 * doc comment in am_cpu.h for the full derivation. TWO fallible
 * operations (extension word, then effective address).
 */
static am_status_t handle_cmp_l_di_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read32(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = cpu->d[reg_dst];
    result = a - b; /* computed for flags only - never stored, per CMP's own semantics */

    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

/*
 * CMP.B (d16,An),Dn / CMP.W (d16,An),Dn handlers - see
 * AM_CPU_OPCODE_CMP_B_DI_DN_MASK's own doc comment in am_cpu.h for
 * the full derivation.
 */
static am_status_t handle_cmp_b_di_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read8(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - pc is NOT advanced */
    }

    a = (uint8_t)(cpu->d[reg_dst] & 0x000000FFu);
    byte_result = (uint8_t)(a - b); /* computed for flags only - never stored */

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ byte_result) & 0x80u) != 0u;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_cmp_w_di_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read16(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - pc is NOT advanced */
    }

    a = (uint16_t)(cpu->d[reg_dst] & 0x0000FFFFu);
    word_result = (uint16_t)(a - b); /* computed for flags only - never stored */

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ word_result) & 0x8000u) != 0u;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

/*
 * CMP.L (d8,An,Xn),Dn handler - see AM_CPU_OPCODE_CMP_L_IX_DN_MASK's
 * own doc comment in am_cpu.h for the full derivation.
 */
static am_status_t handle_cmp_l_ix_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read32(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = cpu->d[reg_dst];
    result = a - b; /* computed for flags only - never stored, per CMP's own semantics */

    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

/*
 * CMP.B (d8,An,Xn),Dn / CMP.W (d8,An,Xn),Dn handlers - see
 * AM_CPU_OPCODE_CMP_B_IX_DN_MASK's own doc comment in am_cpu.h for
 * the full derivation.
 */
static am_status_t handle_cmp_b_ix_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read8(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = (uint8_t)(cpu->d[reg_dst] & 0x000000FFu);
    byte_result = (uint8_t)(a - b); /* computed for flags only - never stored */

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ byte_result) & 0x80u) != 0u;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

static am_status_t handle_cmp_w_ix_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read16(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = (uint16_t)(cpu->d[reg_dst] & 0x0000FFFFu);
    word_result = (uint16_t)(a - b); /* computed for flags only - never stored */

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ word_result) & 0x8000u) != 0u;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

static am_status_t handle_cmp_l_aw_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;

    status = am_memory_read32(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = cpu->d[reg_dst];
    result = a - b; /* computed for flags only - never stored */

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ result) & 0x80000000u) != 0u;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 4u; /* opcode word + one 16-bit absolute-address extension word */
    return AM_OK;
}

static am_status_t handle_cmp_b_aw_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint32_t address;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status;
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;

    status = am_memory_read8(memory, address, &b);
    if (status != AM_OK) {
        return status;
    }

    a = (uint8_t)(cpu->d[reg_dst] & 0x000000FFu);
    byte_result = (uint8_t)(a - b);

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ byte_result) & 0x80u) != 0u;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 4u;
    return AM_OK;
}

static am_status_t handle_cmp_w_aw_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint32_t address;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status;
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;

    status = am_memory_read16(memory, address, &b);
    if (status != AM_OK) {
        return status;
    }

    a = (uint16_t)(cpu->d[reg_dst] & 0x0000FFFFu);
    word_result = (uint16_t)(a - b);

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ word_result) & 0x8000u) != 0u;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 4u;
    return AM_OK;
}

static am_status_t handle_cmp_l_al_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }

    status = am_memory_read32(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the address word was already read */
    }

    a = cpu->d[reg_dst];
    result = a - b; /* computed for flags only - never stored */

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ result) & 0x80000000u) != 0u;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 6u; /* opcode word + four bytes forming the 32-bit absolute address */
    return AM_OK;
}

static am_status_t handle_cmp_b_al_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t address;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status;
    }

    status = am_memory_read8(memory, address, &b);
    if (status != AM_OK) {
        return status;
    }

    a = (uint8_t)(cpu->d[reg_dst] & 0x000000FFu);
    byte_result = (uint8_t)(a - b);

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ byte_result) & 0x80u) != 0u;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 6u;
    return AM_OK;
}

static am_status_t handle_cmp_w_al_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t address;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status;
    }

    status = am_memory_read16(memory, address, &b);
    if (status != AM_OK) {
        return status;
    }

    a = (uint16_t)(cpu->d[reg_dst] & 0x0000FFFFu);
    word_result = (uint16_t)(a - b);

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ word_result) & 0x8000u) != 0u;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 6u;
    return AM_OK;
}

static am_status_t handle_cmp_l_pcdi_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read32(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = cpu->d[reg_dst];
    result = a - b; /* computed for flags only - never stored */

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ result) & 0x80000000u) != 0u;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_cmp_b_pcdi_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status;
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = cpu->pc + 2u;
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read8(memory, address, &b);
    if (status != AM_OK) {
        return status;
    }

    a = (uint8_t)(cpu->d[reg_dst] & 0x000000FFu);
    byte_result = (uint8_t)(a - b);

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ byte_result) & 0x80u) != 0u;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 4u;
    return AM_OK;
}

static am_status_t handle_cmp_w_pcdi_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status;
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = cpu->pc + 2u;
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read16(memory, address, &b);
    if (status != AM_OK) {
        return status;
    }

    a = (uint16_t)(cpu->d[reg_dst] & 0x0000FFFFu);
    word_result = (uint16_t)(a - b);

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ word_result) & 0x8000u) != 0u;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 4u;
    return AM_OK;
}

static am_status_t handle_cmp_l_pcix_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read32(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = cpu->d[reg_dst];
    result = a - b; /* computed for flags only - never stored */

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ result) & 0x80000000u) != 0u;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

static am_status_t handle_cmp_b_pcix_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status;
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = cpu->pc + 2u;
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read8(memory, address, &b);
    if (status != AM_OK) {
        return status;
    }

    a = (uint8_t)(cpu->d[reg_dst] & 0x000000FFu);
    byte_result = (uint8_t)(a - b);

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ byte_result) & 0x80u) != 0u;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 4u;
    return AM_OK;
}

static am_status_t handle_cmp_w_pcix_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status;
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = cpu->pc + 2u;
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read16(memory, address, &b);
    if (status != AM_OK) {
        return status;
    }

    a = (uint16_t)(cpu->d[reg_dst] & 0x0000FFFFu);
    word_result = (uint16_t)(a - b);

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ word_result) & 0x8000u) != 0u;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 4u;
    return AM_OK;
}

static am_status_t handle_cmp_l_imm_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the immediate read failed */
    }

    a = cpu->d[reg_dst];
    result = a - b; /* computed for flags only - never stored */

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ result) & 0x80000000u) != 0u;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 6u; /* opcode word + two 16-bit immediate extension words */
    return AM_OK;
}

static am_status_t handle_cmp_b_imm_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the immediate read failed */
    }
    b = (uint8_t)(ext_word & 0x00FFu);

    a = (uint8_t)(cpu->d[reg_dst] & 0x000000FFu);
    byte_result = (uint8_t)(a - b);

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ byte_result) & 0x80u) != 0u;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 4u; /* opcode word + one 16-bit immediate extension word */
    return AM_OK;
}

static am_status_t handle_cmp_w_imm_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t b;
    uint16_t a;
    uint16_t word_result;
    int is_borrow;
    int is_overflow;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the immediate read failed */
    }

    a = (uint16_t)(cpu->d[reg_dst] & 0x0000FFFFu);
    word_result = (uint16_t)(a - b);

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ word_result) & 0x8000u) != 0u;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 4u; /* opcode word + one 16-bit immediate extension word */
    return AM_OK;
}

/*
 * AND.L Dn,Dn handler (Motorola MC68000 Family Programmer's Reference
 * Manual): first Logical-family instruction. ANDs the SOURCE data
 * register (bits 2-0) into the DESTINATION data register (bits 11-9),
 * storing the result back into the destination - same forward-form
 * register roles as ADD.L/SUB.L/CMP.L. If reg_src == reg_dst (e.g.
 * AND.L D3,D3), the value is numerically unchanged (Dn & Dn == Dn) -
 * a "value no-op," but NOT a "flags no-op": N/Z are still freshly
 * computed from that unchanged value, the same framing as MOVE.L's
 * own same-register case (R0008).
 *
 * N/Z set from the result, V and C unconditionally cleared, X and
 * every other register untouched - identical CCR shape to
 * handle_clr_l/handle_not_l/handle_swap (R0006), now on a two-operand
 * instruction; no boundary-matrix testing needed since V/C are fixed,
 * not data-dependent. No extension words: pc advances by exactly 2.
 * See
 * releases/R0016_CPU_Logical_And_Or_Long/specs/logical_semantics.md.
 */
static am_status_t handle_and_l_dn_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint32_t result;

    (void)memory;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    result = cpu->d[reg_dst] & cpu->d[reg_src];
    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; AND.L Dn,Dn has no extension words */
    return AM_OK;
}

/*
 * OR.L Dn,Dn handler (Motorola MC68000 Family Programmer's Reference
 * Manual): identical shape to handle_and_l_dn_dn, bitwise OR instead
 * of AND. Same forward-form register roles, same "value no-op, not a
 * flags no-op" same-register case, same fixed V/C-clear CCR shape. No
 * extension words: pc advances by exactly 2. See
 * releases/R0016_CPU_Logical_And_Or_Long/specs/logical_semantics.md.
 */
static am_status_t handle_or_l_dn_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint32_t result;

    (void)memory;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    result = cpu->d[reg_dst] | cpu->d[reg_src];
    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; OR.L Dn,Dn has no extension words */
    return AM_OK;
}

/*
 * AND.B Dn,Dn handler (Motorola MC68000 Family Programmer's Reference
 * Manual): identical shape to handle_and_l_dn_dn, restricted to the
 * low BYTE of both operands - combines the two-sided partial-width
 * idiom (ADD.B/W's own shape, R0013) with AND's own forward roles and
 * fixed V/C-clear CCR (its own .L shape, R0016). Source's stale upper
 * bits are discarded on read; destination's stale upper bits are
 * preserved on write. No extension words: pc advances by exactly 2.
 * See
 * releases/R0019_CPU_Logical_And_Or_Byte_Word/specs/logical_and_or_semantics_bw.md.
 */
static am_status_t handle_and_b_dn_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;

    (void)memory;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    a = (uint8_t)(cpu->d[reg_dst] & 0x000000FFu);
    b = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);
    byte_result = (uint8_t)(a & b);

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; AND.B Dn,Dn has no extension words */
    return AM_OK;
}

/*
 * AND.W Dn,Dn handler: identical shape to handle_and_b_dn_dn, one
 * size class wider (low WORD of both operands). See
 * releases/R0019_CPU_Logical_And_Or_Byte_Word/specs/logical_and_or_semantics_bw.md.
 */
static am_status_t handle_and_w_dn_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;

    (void)memory;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    a = (uint16_t)(cpu->d[reg_dst] & 0x0000FFFFu);
    b = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);
    word_result = (uint16_t)(a & b);

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; AND.W Dn,Dn has no extension words */
    return AM_OK;
}

/*
 * OR.B Dn,Dn handler: identical shape to handle_and_b_dn_dn, bitwise
 * OR instead of AND. See
 * releases/R0019_CPU_Logical_And_Or_Byte_Word/specs/logical_and_or_semantics_bw.md.
 */
static am_status_t handle_or_b_dn_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;

    (void)memory;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    a = (uint8_t)(cpu->d[reg_dst] & 0x000000FFu);
    b = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);
    byte_result = (uint8_t)(a | b);

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; OR.B Dn,Dn has no extension words */
    return AM_OK;
}

/*
 * OR.W Dn,Dn handler: identical shape to handle_or_b_dn_dn, one size
 * class wider (low WORD of both operands). See
 * releases/R0019_CPU_Logical_And_Or_Byte_Word/specs/logical_and_or_semantics_bw.md.
 */
static am_status_t handle_or_w_dn_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;

    (void)memory;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    a = (uint16_t)(cpu->d[reg_dst] & 0x0000FFFFu);
    b = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);
    word_result = (uint16_t)(a | b);

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; OR.W Dn,Dn has no extension words */
    return AM_OK;
}

static am_status_t handle_and_l_ai_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t b;
    uint32_t result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read32(memory, read_address_register(cpu, reg_src_an), &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed */
    }

    result = cpu->d[reg_dst] & b;
    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; Address Register Indirect has no extension word */
    return AM_OK;
}

static am_status_t handle_and_l_dn_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t address;
    uint32_t src;
    uint32_t dst;
    uint32_t result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_dst_an);
    src = cpu->d[reg_src];

    status = am_memory_read32(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    result = src & dst;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; Address Register Indirect has no extension word */
    return AM_OK;
}

static am_status_t handle_and_b_ai_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint8_t b;
    uint8_t byte_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read8(memory, read_address_register(cpu, reg_src_an), &b);
    if (status != AM_OK) {
        return status;
    }

    byte_result = (uint8_t)((cpu->d[reg_dst] & 0x000000FFu) & b);
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u;
    return AM_OK;
}

static am_status_t handle_and_w_ai_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t b;
    uint16_t word_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, read_address_register(cpu, reg_src_an), &b);
    if (status != AM_OK) {
        return status;
    }

    word_result = (uint16_t)((cpu->d[reg_dst] & 0x0000FFFFu) & b);
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u;
    return AM_OK;
}

static am_status_t handle_and_b_dn_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t address;
    uint8_t src;
    uint8_t dst;
    uint8_t byte_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_dst_an);
    src = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    status = am_memory_read8(memory, address, &dst);
    if (status != AM_OK) {
        return status;
    }

    byte_result = (uint8_t)(src & dst);

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status;
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u;
    return AM_OK;
}

static am_status_t handle_and_w_dn_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t address;
    uint16_t src;
    uint16_t dst;
    uint16_t word_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_dst_an);
    src = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    status = am_memory_read16(memory, address, &dst);
    if (status != AM_OK) {
        return status;
    }

    word_result = (uint16_t)(src & dst);

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status;
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u;
    return AM_OK;
}

static am_status_t handle_and_l_pi_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t address;
    uint32_t b;
    uint32_t result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_src_an);

    status = am_memory_read32(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change - the address register is NOT incremented */
    }

    write_address_register(cpu, reg_src_an, address + 4u);

    result = cpu->d[reg_dst] & b;
    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; Postincrement has no extension word */
    return AM_OK;
}

static am_status_t handle_and_l_dn_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t address;
    uint32_t src;
    uint32_t dst;
    uint32_t result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_dst_an);
    src = cpu->d[reg_src];

    status = am_memory_read32(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT incremented */
    }

    result = src & dst;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn and the address register were never touched */
    }

    write_address_register(cpu, reg_dst_an, address + 4u);

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; Postincrement has no extension word */
    return AM_OK;
}

static am_status_t handle_and_b_pi_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t address;
    uint8_t b;
    uint8_t byte_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_src_an);

    status = am_memory_read8(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - the address register is NOT incremented */
    }

    write_address_register(cpu, reg_src_an, address + postincrement_byte_amount(reg_src_an));

    byte_result = (uint8_t)((cpu->d[reg_dst] & 0x000000FFu) & b);
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u;
    return AM_OK;
}

static am_status_t handle_and_w_pi_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t address;
    uint16_t b;
    uint16_t word_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_src_an);

    status = am_memory_read16(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - the address register is NOT incremented */
    }

    write_address_register(cpu, reg_src_an, address + 2u);

    word_result = (uint16_t)((cpu->d[reg_dst] & 0x0000FFFFu) & b);
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u;
    return AM_OK;
}

static am_status_t handle_and_b_dn_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t address;
    uint8_t src;
    uint8_t dst;
    uint8_t byte_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_dst_an);
    src = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    status = am_memory_read8(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT incremented */
    }

    byte_result = (uint8_t)(src & dst);

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn and the address register were never touched */
    }

    write_address_register(cpu, reg_dst_an, address + postincrement_byte_amount(reg_dst_an));

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u;
    return AM_OK;
}

static am_status_t handle_and_w_dn_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t address;
    uint16_t src;
    uint16_t dst;
    uint16_t word_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_dst_an);
    src = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    status = am_memory_read16(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT incremented */
    }

    word_result = (uint16_t)(src & dst);

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn and the address register were never touched */
    }

    write_address_register(cpu, reg_dst_an, address + 2u); /* WORD size: no A7 exception, the increment is already even */

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u;
    return AM_OK;
}

static am_status_t handle_and_l_pd_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t new_address;
    uint32_t b;
    uint32_t result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_src_an) - 4u;

    status = am_memory_read32(memory, new_address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change - the address register is NOT decremented */
    }

    write_address_register(cpu, reg_src_an, new_address);

    result = cpu->d[reg_dst] & b;
    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; Predecrement has no extension word */
    return AM_OK;
}

static am_status_t handle_and_l_dn_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t new_address;
    uint32_t src;
    uint32_t dst;
    uint32_t result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_dst_an) - 4u;
    src = cpu->d[reg_src];

    status = am_memory_read32(memory, new_address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT decremented */
    }

    result = src & dst;

    status = am_memory_write32(memory, new_address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn and the address register were never touched */
    }

    write_address_register(cpu, reg_dst_an, new_address);

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; Predecrement has no extension word */
    return AM_OK;
}

static am_status_t handle_and_b_pd_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t new_address;
    uint8_t b;
    uint8_t byte_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_src_an) - predecrement_byte_amount(reg_src_an);

    status = am_memory_read8(memory, new_address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - the address register is NOT decremented */
    }

    write_address_register(cpu, reg_src_an, new_address);

    byte_result = (uint8_t)((cpu->d[reg_dst] & 0x000000FFu) & b);
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u;
    return AM_OK;
}

static am_status_t handle_and_w_pd_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t new_address;
    uint16_t b;
    uint16_t word_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_src_an) - 2u;

    status = am_memory_read16(memory, new_address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - the address register is NOT decremented */
    }

    write_address_register(cpu, reg_src_an, new_address);

    word_result = (uint16_t)((cpu->d[reg_dst] & 0x0000FFFFu) & b);
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u;
    return AM_OK;
}

static am_status_t handle_and_b_dn_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t new_address;
    uint8_t src;
    uint8_t dst;
    uint8_t byte_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_dst_an) - predecrement_byte_amount(reg_dst_an);
    src = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    status = am_memory_read8(memory, new_address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT decremented */
    }

    byte_result = (uint8_t)(src & dst);

    status = am_memory_write8(memory, new_address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn and the address register were never touched */
    }

    write_address_register(cpu, reg_dst_an, new_address);

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u;
    return AM_OK;
}

static am_status_t handle_and_w_dn_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t new_address;
    uint16_t src;
    uint16_t dst;
    uint16_t word_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_dst_an) - 2u;
    src = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    status = am_memory_read16(memory, new_address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT decremented */
    }

    word_result = (uint16_t)(src & dst);

    status = am_memory_write16(memory, new_address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn and the address register were never touched */
    }

    write_address_register(cpu, reg_dst_an, new_address); /* WORD size: no A7 exception, the decrement is already even */

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u;
    return AM_OK;
}

static am_status_t handle_and_l_di_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint32_t b;
    uint32_t result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read32(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    result = cpu->d[reg_dst] & b;
    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_and_l_dn_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint32_t src;
    uint32_t dst;
    uint32_t result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_dst_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);
    src = cpu->d[reg_src];

    status = am_memory_read32(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    result = src & dst;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_and_b_di_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint8_t b;
    uint8_t byte_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read8(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - pc is NOT advanced */
    }

    byte_result = (uint8_t)((cpu->d[reg_dst] & 0x000000FFu) & b);
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_and_w_di_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint16_t b;
    uint16_t word_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read16(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - pc is NOT advanced */
    }

    word_result = (uint16_t)((cpu->d[reg_dst] & 0x0000FFFFu) & b);
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_and_b_dn_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint8_t src;
    uint8_t dst;
    uint8_t byte_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_dst_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);
    src = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    status = am_memory_read8(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    byte_result = (uint8_t)(src & dst);

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_and_w_dn_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint16_t src;
    uint16_t dst;
    uint16_t word_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_dst_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);
    src = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    status = am_memory_read16(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    word_result = (uint16_t)(src & dst);

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_and_l_ix_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint32_t b;
    uint32_t result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read32(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    result = cpu->d[reg_dst] & b;
    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one brief extension word */
    return AM_OK;
}

static am_status_t handle_and_l_dn_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint32_t src;
    uint32_t dst;
    uint32_t result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_dst_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);
    src = cpu->d[reg_src];

    status = am_memory_read32(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    result = src & dst;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one brief extension word */
    return AM_OK;
}

static am_status_t handle_and_b_ix_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint8_t b;
    uint8_t byte_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read8(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - pc is NOT advanced */
    }

    byte_result = (uint8_t)((cpu->d[reg_dst] & 0x000000FFu) & b);
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one brief extension word */
    return AM_OK;
}

static am_status_t handle_and_w_ix_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint16_t b;
    uint16_t word_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read16(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - pc is NOT advanced */
    }

    word_result = (uint16_t)((cpu->d[reg_dst] & 0x0000FFFFu) & b);
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one brief extension word */
    return AM_OK;
}

static am_status_t handle_and_b_dn_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint8_t src;
    uint8_t dst;
    uint8_t byte_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_dst_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);
    src = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    status = am_memory_read8(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    byte_result = (uint8_t)(src & dst);

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one brief extension word */
    return AM_OK;
}

static am_status_t handle_and_w_dn_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint16_t src;
    uint16_t dst;
    uint16_t word_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_dst_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);
    src = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    status = am_memory_read16(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    word_result = (uint16_t)(src & dst);

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one brief extension word */
    return AM_OK;
}

static am_status_t handle_and_l_aw_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;

    status = am_memory_read32(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = cpu->d[reg_dst];
    result = a & b;

    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit absolute-address extension word */
    return AM_OK;
}

static am_status_t handle_and_l_dn_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint16_t ext_word;
    uint32_t address;
    uint32_t src;
    uint32_t dst;
    uint32_t result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;
    src = cpu->d[reg_src];

    status = am_memory_read32(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    result = src & dst;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit absolute-address extension word */
    return AM_OK;
}

static am_status_t handle_and_b_aw_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint32_t address;
    uint8_t b;
    uint8_t byte_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;

    status = am_memory_read8(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    byte_result = (uint8_t)((cpu->d[reg_dst] & 0x000000FFu) & b);
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit absolute-address extension word */
    return AM_OK;
}

static am_status_t handle_and_w_aw_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint32_t address;
    uint16_t b;
    uint16_t word_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;

    status = am_memory_read16(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    word_result = (uint16_t)((cpu->d[reg_dst] & 0x0000FFFFu) & b);
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit absolute-address extension word */
    return AM_OK;
}

static am_status_t handle_and_b_dn_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint16_t ext_word;
    uint32_t address;
    uint8_t src;
    uint8_t dst;
    uint8_t byte_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;
    src = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    status = am_memory_read8(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    byte_result = (uint8_t)(src & dst);

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit absolute-address extension word */
    return AM_OK;
}

static am_status_t handle_and_w_dn_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint16_t ext_word;
    uint32_t address;
    uint16_t src;
    uint16_t dst;
    uint16_t word_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;
    src = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    status = am_memory_read16(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    word_result = (uint16_t)(src & dst);

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit absolute-address extension word */
    return AM_OK;
}

static am_status_t handle_and_l_al_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }

    status = am_memory_read32(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the address word was already read */
    }

    a = cpu->d[reg_dst];
    result = a & b;

    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 6u; /* opcode word + four bytes forming the 32-bit absolute address */
    return AM_OK;
}

static am_status_t handle_and_l_dn_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint32_t address;
    uint32_t src;
    uint32_t dst;
    uint32_t result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }
    src = cpu->d[reg_src];

    status = am_memory_read32(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    result = src & dst;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 6u; /* opcode word + four bytes forming the 32-bit absolute address */
    return AM_OK;
}

static am_status_t handle_and_b_al_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t address;
    uint8_t b;
    uint8_t byte_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }

    status = am_memory_read8(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the address word was already read */
    }

    byte_result = (uint8_t)((cpu->d[reg_dst] & 0x000000FFu) & b);
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 6u; /* opcode word + four bytes forming the 32-bit absolute address */
    return AM_OK;
}

static am_status_t handle_and_w_al_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t address;
    uint16_t b;
    uint16_t word_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }

    status = am_memory_read16(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the address word was already read */
    }

    word_result = (uint16_t)((cpu->d[reg_dst] & 0x0000FFFFu) & b);
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 6u; /* opcode word + four bytes forming the 32-bit absolute address */
    return AM_OK;
}

static am_status_t handle_and_b_dn_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint32_t address;
    uint8_t src;
    uint8_t dst;
    uint8_t byte_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }
    src = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    status = am_memory_read8(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    byte_result = (uint8_t)(src & dst);

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 6u; /* opcode word + four bytes forming the 32-bit absolute address */
    return AM_OK;
}

static am_status_t handle_and_w_dn_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint32_t address;
    uint16_t src;
    uint16_t dst;
    uint16_t word_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }
    src = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    status = am_memory_read16(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    word_result = (uint16_t)(src & dst);

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 6u; /* opcode word + four bytes forming the 32-bit absolute address */
    return AM_OK;
}

static am_status_t handle_and_l_pcdi_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read32(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = cpu->d[reg_dst];
    result = a & b;

    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

/*
 * AND.L (d8,PC,Xn),Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the NINTH AND addressing-mode mechanism - Program
 * Counter Indirect with Index. Combines R0160's own index-decode
 * machinery unchanged with R0172's own program-counter-as-base
 * machinery (`cpu->pc + 2` substituted for
 * `read_address_register(cpu, reg_an)` as the base term only - the
 * index term still reads a real register via `read_address_register`/
 * `cpu->d[]`). See AM_CPU_OPCODE_AND_L_PCIX_DN_MASK's own doc comment
 * in am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_and_l_pcix_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read32(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = cpu->d[reg_dst];
    result = a & b;

    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one brief extension word */
    return AM_OK;
}

/*
 * AND.B (d8,PC,Xn),Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0173's own byte second wave for the read
 * direction. See AM_CPU_OPCODE_AND_B_PCIX_DN_MASK's own doc comment in
 * am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_and_b_pcix_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint8_t b;
    uint8_t byte_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read8(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    byte_result = (uint8_t)((cpu->d[reg_dst] & 0x000000FFu) & b);
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one brief extension word */
    return AM_OK;
}

/*
 * AND.W (d8,PC,Xn),Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0173's own word second wave for the read
 * direction. See AM_CPU_OPCODE_AND_W_PCIX_DN_MASK's own doc comment in
 * am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_and_w_pcix_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint16_t b;
    uint16_t word_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read16(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    word_result = (uint16_t)((cpu->d[reg_dst] & 0x0000FFFFu) & b);
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one brief extension word */
    return AM_OK;
}

/*
 * AND.L #imm,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the TENTH AND FINAL AND addressing-mode
 * mechanism - Immediate. The extension word IS the operand's own
 * value - no address computation, no `read_address_register` call at
 * all. See AM_CPU_OPCODE_AND_L_IMM_DN_MASK's own doc comment in
 * am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_and_l_imm_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the immediate read failed */
    }

    a = cpu->d[reg_dst];
    result = a & b;

    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 6u; /* opcode word + two 16-bit immediate extension words */
    return AM_OK;
}

/*
 * AND.B #imm,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0175's own byte second wave. The byte-size
 * extension word is STILL read as a full 16-bit `am_memory_read16`
 * and masked to the low 8 bits, never a direct 8-bit read. See
 * AM_CPU_OPCODE_AND_B_IMM_DN_MASK's own doc comment in am_cpu.h for
 * the full derivation and rationale.
 */
static am_status_t handle_and_b_imm_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint8_t b;
    uint8_t byte_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the immediate read failed */
    }
    b = (uint8_t)(ext_word & 0x00FFu);

    byte_result = (uint8_t)((cpu->d[reg_dst] & 0x000000FFu) & b);
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit immediate extension word */
    return AM_OK;
}

/*
 * AND.W #imm,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0175's own word second wave. See
 * AM_CPU_OPCODE_AND_W_IMM_DN_MASK's own doc comment in am_cpu.h for
 * the full derivation and rationale.
 */
static am_status_t handle_and_w_imm_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t b;
    uint16_t word_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the immediate read failed */
    }

    word_result = (uint16_t)((cpu->d[reg_dst] & 0x0000FFFFu) & b);
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit immediate extension word */
    return AM_OK;
}

/*
 * OR.L (An),Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): OR's own FIRST addressing-mode mechanism,
 * Address Register Indirect. Mirrors AND's own `handle_and_l_ai_dn`
 * exactly, with `|` in place of `&`. See
 * AM_CPU_OPCODE_OR_L_AI_DN_MASK's own doc comment in am_cpu.h for the
 * full derivation and rationale.
 */
static am_status_t handle_or_l_ai_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t b;
    uint32_t result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read32(memory, read_address_register(cpu, reg_src_an), &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed */
    }

    result = cpu->d[reg_dst] | b;
    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; Address Register Indirect has no extension word */
    return AM_OK;
}

/*
 * OR.L Dn,(An) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the write-direction mirror of OR.L (An),Dn
 * (R0177). Mirrors AND's own `handle_and_l_dn_ai` exactly, with `|` in
 * place of `&`. See AM_CPU_OPCODE_OR_L_DN_AI_MASK's own doc comment in
 * am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_or_l_dn_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t address;
    uint32_t src;
    uint32_t dst;
    uint32_t result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_dst_an);
    src = cpu->d[reg_src];

    status = am_memory_read32(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    result = src | dst;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; Address Register Indirect has no extension word */
    return AM_OK;
}

/*
 * OR.B (An),Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): Address Register Indirect's own byte read wave.
 * Mirrors AND's own `handle_and_b_ai_dn` exactly, with `|` in place of
 * `&`. See AM_CPU_OPCODE_OR_B_AI_DN_MASK's own doc comment in
 * am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_or_b_ai_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint8_t b;
    uint8_t byte_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read8(memory, read_address_register(cpu, reg_src_an), &b);
    if (status != AM_OK) {
        return status;
    }

    byte_result = (uint8_t)((cpu->d[reg_dst] & 0x000000FFu) | b);
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u;
    return AM_OK;
}

/*
 * OR.W (An),Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): Address Register Indirect's own word read wave.
 * Mirrors AND's own `handle_and_w_ai_dn` exactly, with `|` in place of
 * `&`. See AM_CPU_OPCODE_OR_W_AI_DN_MASK's own doc comment in
 * am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_or_w_ai_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t b;
    uint16_t word_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, read_address_register(cpu, reg_src_an), &b);
    if (status != AM_OK) {
        return status;
    }

    word_result = (uint16_t)((cpu->d[reg_dst] & 0x0000FFFFu) | b);
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u;
    return AM_OK;
}

/*
 * OR.B Dn,(An) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): Address Register Indirect's own byte write wave.
 * Mirrors AND's own `handle_and_b_dn_ai` exactly, with `|` in place of
 * `&`. See AM_CPU_OPCODE_OR_B_DN_AI_MASK's own doc comment in
 * am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_or_b_dn_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t address;
    uint8_t src;
    uint8_t dst;
    uint8_t byte_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_dst_an);
    src = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    status = am_memory_read8(memory, address, &dst);
    if (status != AM_OK) {
        return status;
    }

    byte_result = (uint8_t)(src | dst);

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status;
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u;
    return AM_OK;
}

/*
 * OR.W Dn,(An) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): Address Register Indirect's own word write wave.
 * Mirrors AND's own `handle_and_w_dn_ai` exactly, with `|` in place of
 * `&`. See AM_CPU_OPCODE_OR_W_DN_AI_MASK's own doc comment in
 * am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_or_w_dn_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t address;
    uint16_t src;
    uint16_t dst;
    uint16_t word_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_dst_an);
    src = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    status = am_memory_read16(memory, address, &dst);
    if (status != AM_OK) {
        return status;
    }

    word_result = (uint16_t)(src | dst);

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status;
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u;
    return AM_OK;
}

/*
 * OR.L (An)+,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): OR's own SECOND addressing-mode mechanism,
 * Postincrement. Mirrors AND's own `handle_and_l_pi_dn` exactly, with
 * `|` in place of `&`. See AM_CPU_OPCODE_OR_L_PI_DN_MASK's own doc
 * comment in am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_or_l_pi_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t address;
    uint32_t b;
    uint32_t result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_src_an);

    status = am_memory_read32(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change - the address register is NOT incremented */
    }

    write_address_register(cpu, reg_src_an, address + 4u);

    result = cpu->d[reg_dst] | b;
    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; Postincrement has no extension word */
    return AM_OK;
}

/*
 * OR.L Dn,(An)+ handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the write-direction mirror of OR.L (An)+,Dn
 * (R0181). Mirrors AND's own `handle_and_l_dn_pi` exactly, with `|` in
 * place of `&`. See AM_CPU_OPCODE_OR_L_DN_PI_MASK's own doc comment in
 * am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_or_l_dn_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t address;
    uint32_t src;
    uint32_t dst;
    uint32_t result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_dst_an);
    src = cpu->d[reg_src];

    status = am_memory_read32(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT incremented */
    }

    result = src | dst;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn and the address register were never touched */
    }

    write_address_register(cpu, reg_dst_an, address + 4u);

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; Postincrement has no extension word */
    return AM_OK;
}

/*
 * OR.B (An)+,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): Postincrement's own byte read wave. Mirrors
 * AND's own `handle_and_b_pi_dn` exactly, with `|` in place of `&`,
 * including the byte-size A7 stack-alignment exception
 * (`postincrement_byte_amount`). See AM_CPU_OPCODE_OR_B_PI_DN_MASK's
 * own doc comment in am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_or_b_pi_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t address;
    uint8_t b;
    uint8_t byte_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_src_an);

    status = am_memory_read8(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - the address register is NOT incremented */
    }

    write_address_register(cpu, reg_src_an, address + postincrement_byte_amount(reg_src_an));

    byte_result = (uint8_t)((cpu->d[reg_dst] & 0x000000FFu) | b);
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u;
    return AM_OK;
}

/*
 * OR.W (An)+,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): Postincrement's own word read wave. Mirrors
 * AND's own `handle_and_w_pi_dn` exactly, with `|` in place of `&`.
 * See AM_CPU_OPCODE_OR_W_PI_DN_MASK's own doc comment in am_cpu.h for
 * the full derivation and rationale.
 */
static am_status_t handle_or_w_pi_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t address;
    uint16_t b;
    uint16_t word_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_src_an);

    status = am_memory_read16(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - the address register is NOT incremented */
    }

    write_address_register(cpu, reg_src_an, address + 2u);

    word_result = (uint16_t)((cpu->d[reg_dst] & 0x0000FFFFu) | b);
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u;
    return AM_OK;
}

/*
 * OR.B Dn,(An)+ handler (Motorola MC68000 Family Programmer's
 * Reference Manual): Postincrement's own byte write wave. Mirrors
 * AND's own `handle_and_b_dn_pi` exactly, with `|` in place of `&`,
 * including the byte-size A7 stack-alignment exception
 * (`postincrement_byte_amount`). See AM_CPU_OPCODE_OR_B_DN_PI_MASK's
 * own doc comment in am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_or_b_dn_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t address;
    uint8_t src;
    uint8_t dst;
    uint8_t byte_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_dst_an);
    src = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    status = am_memory_read8(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT incremented */
    }

    byte_result = (uint8_t)(src | dst);

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn and the address register were never touched */
    }

    write_address_register(cpu, reg_dst_an, address + postincrement_byte_amount(reg_dst_an));

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u;
    return AM_OK;
}

/*
 * OR.W Dn,(An)+ handler (Motorola MC68000 Family Programmer's
 * Reference Manual): Postincrement's own word write wave. Mirrors
 * AND's own `handle_and_w_dn_pi` exactly, with `|` in place of `&`.
 * See AM_CPU_OPCODE_OR_W_DN_PI_MASK's own doc comment in am_cpu.h for
 * the full derivation and rationale.
 */
static am_status_t handle_or_w_dn_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t address;
    uint16_t src;
    uint16_t dst;
    uint16_t word_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_dst_an);
    src = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    status = am_memory_read16(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT incremented */
    }

    word_result = (uint16_t)(src | dst);

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn and the address register were never touched */
    }

    write_address_register(cpu, reg_dst_an, address + 2u); /* WORD size: no A7 exception, the increment is already even */

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u;
    return AM_OK;
}

/*
 * OR.L -(An),Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): OR's own THIRD addressing-mode mechanism,
 * Predecrement. Mirrors AND's own `handle_and_l_pd_dn` exactly, with
 * `|` in place of `&`. See AM_CPU_OPCODE_OR_L_PD_DN_MASK's own doc
 * comment in am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_or_l_pd_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t new_address;
    uint32_t b;
    uint32_t result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_src_an) - 4u;

    status = am_memory_read32(memory, new_address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change - the address register is NOT decremented */
    }

    write_address_register(cpu, reg_src_an, new_address);

    result = cpu->d[reg_dst] | b;
    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; Predecrement has no extension word */
    return AM_OK;
}

/*
 * OR.L Dn,-(An) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the write-direction mirror of OR.L -(An),Dn.
 * Mirrors AND's own `handle_and_l_dn_pd` exactly, with `|` in place of
 * `&`. See AM_CPU_OPCODE_OR_L_DN_PD_MASK's own doc comment in am_cpu.h
 * for the full derivation and rationale.
 */
static am_status_t handle_or_l_dn_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t new_address;
    uint32_t src;
    uint32_t dst;
    uint32_t result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_dst_an) - 4u;
    src = cpu->d[reg_src];

    status = am_memory_read32(memory, new_address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT decremented */
    }

    result = src | dst;

    status = am_memory_write32(memory, new_address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn and the address register were never touched */
    }

    write_address_register(cpu, reg_dst_an, new_address);

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; Predecrement has no extension word */
    return AM_OK;
}

/*
 * OR.B -(An),Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): Predecrement's own byte read wave. Mirrors AND's
 * own `handle_and_b_pd_dn` exactly, with `|` in place of `&`,
 * including the byte-size A7 stack-alignment exception
 * (`predecrement_byte_amount`). See AM_CPU_OPCODE_OR_B_PD_DN_MASK's
 * own doc comment in am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_or_b_pd_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t new_address;
    uint8_t b;
    uint8_t byte_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_src_an) - predecrement_byte_amount(reg_src_an);

    status = am_memory_read8(memory, new_address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - the address register is NOT decremented */
    }

    write_address_register(cpu, reg_src_an, new_address);

    byte_result = (uint8_t)((cpu->d[reg_dst] & 0x000000FFu) | b);
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u;
    return AM_OK;
}

/*
 * OR.W -(An),Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): Predecrement's own word read wave. Mirrors AND's
 * own `handle_and_w_pd_dn` exactly, with `|` in place of `&`. See
 * AM_CPU_OPCODE_OR_W_PD_DN_MASK's own doc comment in am_cpu.h for the
 * full derivation and rationale.
 */
static am_status_t handle_or_w_pd_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t new_address;
    uint16_t b;
    uint16_t word_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_src_an) - 2u;

    status = am_memory_read16(memory, new_address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - the address register is NOT decremented */
    }

    write_address_register(cpu, reg_src_an, new_address);

    word_result = (uint16_t)((cpu->d[reg_dst] & 0x0000FFFFu) | b);
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u;
    return AM_OK;
}

/*
 * OR.B Dn,-(An) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): Predecrement's own byte write wave. Mirrors
 * AND's own `handle_and_b_dn_pd` exactly, with `|` in place of `&`,
 * including the byte-size A7 stack-alignment exception
 * (`predecrement_byte_amount`). See AM_CPU_OPCODE_OR_B_DN_PD_MASK's
 * own doc comment in am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_or_b_dn_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t new_address;
    uint8_t src;
    uint8_t dst;
    uint8_t byte_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_dst_an) - predecrement_byte_amount(reg_dst_an);
    src = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    status = am_memory_read8(memory, new_address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT decremented */
    }

    byte_result = (uint8_t)(src | dst);

    status = am_memory_write8(memory, new_address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn and the address register were never touched */
    }

    write_address_register(cpu, reg_dst_an, new_address);

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u;
    return AM_OK;
}

/*
 * OR.W Dn,-(An) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): Predecrement's own word write wave. Mirrors
 * AND's own `handle_and_w_dn_pd` exactly, with `|` in place of `&`.
 * See AM_CPU_OPCODE_OR_W_DN_PD_MASK's own doc comment in am_cpu.h for
 * the full derivation and rationale.
 */
static am_status_t handle_or_w_dn_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t new_address;
    uint16_t src;
    uint16_t dst;
    uint16_t word_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_dst_an) - 2u;
    src = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    status = am_memory_read16(memory, new_address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT decremented */
    }

    word_result = (uint16_t)(src | dst);

    status = am_memory_write16(memory, new_address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn and the address register were never touched */
    }

    write_address_register(cpu, reg_dst_an, new_address); /* WORD size: no A7 exception, the decrement is already even */

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u;
    return AM_OK;
}

/*
 * OR.L (d16,An),Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): OR's own FOURTH addressing-mode mechanism,
 * Displacement. Mirrors AND's own `handle_and_l_di_dn` exactly, with
 * `|` in place of `&`. See AM_CPU_OPCODE_OR_L_DI_DN_MASK's own doc
 * comment in am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_or_l_di_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint32_t b;
    uint32_t result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read32(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    result = cpu->d[reg_dst] | b;
    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

/*
 * OR.L Dn,(d16,An) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the write-direction mirror of OR.L (d16,An),Dn.
 * Mirrors AND's own `handle_and_l_dn_di` exactly, with `|` in place of
 * `&`. See AM_CPU_OPCODE_OR_L_DN_DI_MASK's own doc comment in
 * am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_or_l_dn_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint32_t src;
    uint32_t dst;
    uint32_t result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_dst_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);
    src = cpu->d[reg_src];

    status = am_memory_read32(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    result = src | dst;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

/*
 * OR.B (d16,An),Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): Displacement's own byte read wave. Mirrors AND's
 * own `handle_and_b_di_dn` exactly, with `|` in place of `&`. See
 * AM_CPU_OPCODE_OR_B_DI_DN_MASK's own doc comment in am_cpu.h for the
 * full derivation and rationale.
 */
static am_status_t handle_or_b_di_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint8_t b;
    uint8_t byte_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read8(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - pc is NOT advanced */
    }

    byte_result = (uint8_t)((cpu->d[reg_dst] & 0x000000FFu) | b);
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

/*
 * OR.W (d16,An),Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): Displacement's own word read wave. Mirrors AND's
 * own `handle_and_w_di_dn` exactly, with `|` in place of `&`. See
 * AM_CPU_OPCODE_OR_W_DI_DN_MASK's own doc comment in am_cpu.h for the
 * full derivation and rationale.
 */
static am_status_t handle_or_w_di_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint16_t b;
    uint16_t word_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read16(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - pc is NOT advanced */
    }

    word_result = (uint16_t)((cpu->d[reg_dst] & 0x0000FFFFu) | b);
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

/*
 * OR.B Dn,(d16,An) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): Displacement's own byte write wave. Mirrors
 * AND's own `handle_and_b_dn_di` exactly, with `|` in place of `&`.
 * See AM_CPU_OPCODE_OR_B_DN_DI_MASK's own doc comment in am_cpu.h for
 * the full derivation and rationale.
 */
static am_status_t handle_or_b_dn_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint8_t src;
    uint8_t dst;
    uint8_t byte_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_dst_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);
    src = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    status = am_memory_read8(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    byte_result = (uint8_t)(src | dst);

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

/*
 * OR.W Dn,(d16,An) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): Displacement's own word write wave. Mirrors
 * AND's own `handle_and_w_dn_di` exactly, with `|` in place of `&`.
 * See AM_CPU_OPCODE_OR_W_DN_DI_MASK's own doc comment in am_cpu.h for
 * the full derivation and rationale.
 */
static am_status_t handle_or_w_dn_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint16_t src;
    uint16_t dst;
    uint16_t word_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_dst_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);
    src = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    status = am_memory_read16(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    word_result = (uint16_t)(src | dst);

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

/*
 * OR.L (d8,An,Xn),Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): OR's own FIFTH addressing-mode mechanism,
 * Indexed. Mirrors AND's own `handle_and_l_ix_dn` exactly, with `|`
 * in place of `&`. See AM_CPU_OPCODE_OR_L_IX_DN_MASK's own doc
 * comment in am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_or_l_ix_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint32_t b;
    uint32_t result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read32(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    result = cpu->d[reg_dst] | b;
    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one brief extension word */
    return AM_OK;
}

static am_status_t handle_or_l_dn_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint32_t src;
    uint32_t dst;
    uint32_t result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_dst_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);
    src = cpu->d[reg_src];

    status = am_memory_read32(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    result = src | dst;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one brief extension word */
    return AM_OK;
}

static am_status_t handle_or_b_ix_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint8_t b;
    uint8_t byte_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read8(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - pc is NOT advanced */
    }

    byte_result = (uint8_t)((cpu->d[reg_dst] & 0x000000FFu) | b);
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one brief extension word */
    return AM_OK;
}

static am_status_t handle_or_w_ix_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint16_t b;
    uint16_t word_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read16(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - pc is NOT advanced */
    }

    word_result = (uint16_t)((cpu->d[reg_dst] & 0x0000FFFFu) | b);
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one brief extension word */
    return AM_OK;
}

static am_status_t handle_or_b_dn_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint8_t src;
    uint8_t dst;
    uint8_t byte_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_dst_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);
    src = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    status = am_memory_read8(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    byte_result = (uint8_t)(src | dst);

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one brief extension word */
    return AM_OK;
}

static am_status_t handle_or_w_dn_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint16_t src;
    uint16_t dst;
    uint16_t word_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_dst_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);
    src = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    status = am_memory_read16(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    word_result = (uint16_t)(src | dst);

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one brief extension word */
    return AM_OK;
}

static am_status_t handle_or_l_aw_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;

    status = am_memory_read32(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = cpu->d[reg_dst];
    result = a | b;

    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit absolute-address extension word */
    return AM_OK;
}

static am_status_t handle_or_l_dn_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint16_t ext_word;
    uint32_t address;
    uint32_t src;
    uint32_t dst;
    uint32_t result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;
    src = cpu->d[reg_src];

    status = am_memory_read32(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    result = src | dst;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit absolute-address extension word */
    return AM_OK;
}

static am_status_t handle_or_b_aw_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint32_t address;
    uint8_t b;
    uint8_t byte_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;

    status = am_memory_read8(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    byte_result = (uint8_t)((cpu->d[reg_dst] & 0x000000FFu) | b);
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit absolute-address extension word */
    return AM_OK;
}

static am_status_t handle_or_w_aw_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint32_t address;
    uint16_t b;
    uint16_t word_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;

    status = am_memory_read16(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    word_result = (uint16_t)((cpu->d[reg_dst] & 0x0000FFFFu) | b);
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit absolute-address extension word */
    return AM_OK;
}

static am_status_t handle_or_b_dn_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint16_t ext_word;
    uint32_t address;
    uint8_t src;
    uint8_t dst;
    uint8_t byte_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;
    src = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    status = am_memory_read8(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    byte_result = (uint8_t)(src | dst);

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit absolute-address extension word */
    return AM_OK;
}

static am_status_t handle_or_w_dn_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint16_t ext_word;
    uint32_t address;
    uint16_t src;
    uint16_t dst;
    uint16_t word_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;
    src = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    status = am_memory_read16(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    word_result = (uint16_t)(src | dst);

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit absolute-address extension word */
    return AM_OK;
}

static am_status_t handle_or_l_al_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }

    status = am_memory_read32(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the address word was already read */
    }

    a = cpu->d[reg_dst];
    result = a | b;

    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 6u; /* opcode word + four bytes forming the 32-bit absolute address */
    return AM_OK;
}

static am_status_t handle_or_l_dn_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint32_t address;
    uint32_t src;
    uint32_t dst;
    uint32_t result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }
    src = cpu->d[reg_src];

    status = am_memory_read32(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    result = src | dst;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 6u; /* opcode word + four bytes forming the 32-bit absolute address */
    return AM_OK;
}

static am_status_t handle_or_b_al_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t address;
    uint8_t b;
    uint8_t byte_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }

    status = am_memory_read8(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the address word was already read */
    }

    byte_result = (uint8_t)((cpu->d[reg_dst] & 0x000000FFu) | b);
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 6u; /* opcode word + four bytes forming the 32-bit absolute address */
    return AM_OK;
}

static am_status_t handle_or_w_al_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t address;
    uint16_t b;
    uint16_t word_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }

    status = am_memory_read16(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the address word was already read */
    }

    word_result = (uint16_t)((cpu->d[reg_dst] & 0x0000FFFFu) | b);
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 6u; /* opcode word + four bytes forming the 32-bit absolute address */
    return AM_OK;
}

static am_status_t handle_or_b_dn_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint32_t address;
    uint8_t src;
    uint8_t dst;
    uint8_t byte_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }
    src = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    status = am_memory_read8(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    byte_result = (uint8_t)(src | dst);

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 6u; /* opcode word + four bytes forming the 32-bit absolute address */
    return AM_OK;
}

static am_status_t handle_or_w_dn_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint32_t address;
    uint16_t src;
    uint16_t dst;
    uint16_t word_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }
    src = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    status = am_memory_read16(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    word_result = (uint16_t)(src | dst);

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 6u; /* opcode word + four bytes forming the 32-bit absolute address */
    return AM_OK;
}

static am_status_t handle_or_l_pcdi_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read32(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = cpu->d[reg_dst];
    result = a | b;

    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_or_b_pcdi_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint8_t b;
    uint8_t byte_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read8(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    byte_result = (uint8_t)((cpu->d[reg_dst] & 0x000000FFu) | b);
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_or_w_pcdi_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint16_t b;
    uint16_t word_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read16(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    word_result = (uint16_t)((cpu->d[reg_dst] & 0x0000FFFFu) | b);
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_or_l_pcix_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read32(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = cpu->d[reg_dst];
    result = a | b;

    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one brief extension word */
    return AM_OK;
}

static am_status_t handle_or_b_pcix_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint8_t b;
    uint8_t byte_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read8(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    byte_result = (uint8_t)((cpu->d[reg_dst] & 0x000000FFu) | b);
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one brief extension word */
    return AM_OK;
}

static am_status_t handle_or_w_pcix_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint16_t b;
    uint16_t word_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read16(memory, address, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    word_result = (uint16_t)((cpu->d[reg_dst] & 0x0000FFFFu) | b);
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one brief extension word */
    return AM_OK;
}

static am_status_t handle_or_l_imm_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the immediate read failed */
    }

    a = cpu->d[reg_dst];
    result = a | b;

    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 6u; /* opcode word + two 16-bit immediate extension words */
    return AM_OK;
}

static am_status_t handle_or_b_imm_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint8_t b;
    uint8_t byte_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the immediate read failed */
    }
    b = (uint8_t)(ext_word & 0x00FFu);

    byte_result = (uint8_t)((cpu->d[reg_dst] & 0x000000FFu) | b);
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit immediate extension word */
    return AM_OK;
}

static am_status_t handle_or_w_imm_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t b;
    uint16_t word_result;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &b);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the immediate read failed */
    }

    word_result = (uint16_t)((cpu->d[reg_dst] & 0x0000FFFFu) | b);
    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit immediate extension word */
    return AM_OK;
}

/*
 * EOR.L Dn,Dn handler (Motorola MC68000 Family Programmer's Reference
 * Manual): the mnemonic R0016 deliberately deferred.
 *
 * *** REGISTER ROLES ARE REVERSED FROM EVERY OTHER TWO-OPERAND
 * HANDLER IN THIS FILE. *** EOR has no forward form - "EOR Dn,<ea>"
 * is its only syntax: Dn (bits 11-9) is the SOURCE, <ea> (bits 2-0,
 * Dn-direct for this Release's scope) is the DESTINATION that
 * receives the write - confirmed directly: "Source XOR Destination
 * -> Destination." handle_move_l_dn_dn/handle_add_l_dn_dn/
 * handle_sub_l_dn_dn/handle_cmp_l_dn_dn/handle_and_l_dn_dn/
 * handle_or_l_dn_dn all have bits 11-9 as the DESTINATION - do not
 * copy that shape here. reg_src/reg_dst are named and commented
 * explicitly below to make this unmissable in the diff.
 *
 * If the Dn field and <ea> field select the SAME register (e.g.
 * "EOR D3,D3"), the result is D3 XOR D3, always exactly zero for any
 * value - the same surface fact as handle_sub_l_dn_dn's own
 * always-zero same-register case (R0011), but for a genuinely
 * different reason (XOR-with-self is definitionally zero;
 * subtraction-from-self is arithmetically zero).
 *
 * N/Z set from the result, V and C unconditionally cleared, X and
 * every other register untouched - identical CCR shape to
 * handle_and_l_dn_dn/handle_or_l_dn_dn (R0016). No extension words:
 * pc advances by exactly 2. See
 * releases/R0017_CPU_Logical_Eor_Long/specs/logical_eor_semantics.md.
 */
static am_status_t handle_eor_l_dn_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src; /* Dn field, bits 11-9 - SOURCE for EOR (reversed
                       * from every other two-operand handler) */
    uint8_t reg_dst; /* <ea> field, bits 2-0 - DESTINATION for EOR */
    uint32_t result;

    (void)memory;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst = (uint8_t)(opcode & 0x07u);

    result = cpu->d[reg_dst] ^ cpu->d[reg_src];
    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; EOR.L Dn,Dn has no extension words */
    return AM_OK;
}

/*
 * EOR.B Dn,Dn handler (Motorola MC68000 Family Programmer's Reference
 * Manual): the deferred "second wave" R0017 itself named. Combines,
 * for the first time, two previously-separate idioms: EOR.L's own
 * reversed roles (Dn field, bits 11-9, is the SOURCE; <ea> field,
 * bits 2-0, is the DESTINATION - R0017) and the two-sided
 * partial-width idiom MOVE.B/W (R0009) established and ADD.B/W
 * (R0013)/SUB.B/W (R0014) reused: the SOURCE's stale upper 24 bits
 * are discarded on read, the DESTINATION's stale upper 24 bits are
 * preserved on write - applied to the swapped fields, not the usual
 * ones.
 *
 * If the Dn field and <ea> field select the SAME register (e.g.
 * "EOR.B D3,D3"), the low byte is always exactly zero regardless of
 * value - the same fact handle_eor_l_dn_dn's own same-register case
 * established (R0017), now at byte width. Notably, opcode 0xB100
 * (Dn=D0,<ea>=D0) is the exact opcode
 * tests/machine/test_cpu_cmp.c's own regression test predicted would
 * need correcting once this handler existed - see that file's
 * updated test_cmp_does_not_misdecode_opmode_100_shaped_opcode.
 *
 * N/Z set from the byte result, V and C unconditionally cleared, X
 * untouched. No extension words: pc advances by exactly 2. See
 * releases/R0018_CPU_Logical_Eor_Byte_Word/specs/logical_eor_semantics_bw.md.
 */
static am_status_t handle_eor_b_dn_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src; /* Dn field, bits 11-9 - SOURCE for EOR */
    uint8_t reg_dst; /* <ea> field, bits 2-0 - DESTINATION for EOR */
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;

    (void)memory;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst = (uint8_t)(opcode & 0x07u);

    a = (uint8_t)(cpu->d[reg_dst] & 0x000000FFu);
    b = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);
    byte_result = (uint8_t)(a ^ b);

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; EOR.B Dn,Dn has no extension words */
    return AM_OK;
}

/*
 * EOR.W Dn,Dn handler (Motorola MC68000 Family Programmer's Reference
 * Manual): identical shape to handle_eor_b_dn_dn, one size class
 * wider. All arithmetic is computed at WORD width. No extension
 * words: pc advances by exactly 2. See
 * releases/R0018_CPU_Logical_Eor_Byte_Word/specs/logical_eor_semantics_bw.md.
 */
static am_status_t handle_eor_w_dn_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src; /* Dn field, bits 11-9 - SOURCE for EOR */
    uint8_t reg_dst; /* <ea> field, bits 2-0 - DESTINATION for EOR */
    uint16_t a;
    uint16_t b;
    uint16_t word_result;

    (void)memory;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst = (uint8_t)(opcode & 0x07u);

    a = (uint16_t)(cpu->d[reg_dst] & 0x0000FFFFu);
    b = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);
    word_result = (uint16_t)(a ^ b);

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; EOR.W Dn,Dn has no extension words */
    return AM_OK;
}

/*
 * EOR.L Dn,(An) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): EOR's own FIRST addressing-mode mechanism,
 * Address Register Indirect. See AM_CPU_OPCODE_EOR_L_DN_AI_MASK's own
 * doc comment in am_cpu.h for the full derivation and rationale -
 * ONLY ONE direction exists for EOR's own `<ea>` forms
 * (read-modify-write at `<ea>`, `<ea> = Dn ^ <ea>`), a structural
 * mirror image of AND's/OR's own WRITE direction.
 */
static am_status_t handle_eor_l_dn_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src; /* Dn field, bits 11-9 - SOURCE for EOR */
    uint8_t reg_dst_an; /* <ea> field, bits 2-0 - the An holding the DESTINATION address */
    uint32_t address;
    uint32_t src;
    uint32_t dst;
    uint32_t result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_dst_an);
    src = cpu->d[reg_src];

    status = am_memory_read32(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    result = dst ^ src;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; Address Register Indirect has no extension words */
    return AM_OK;
}

/*
 * EOR.B Dn,(An) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): Address Register Indirect's own byte write wave,
 * EOR's own only direction. See AM_CPU_OPCODE_EOR_B_DN_AI_MASK's own
 * doc comment in am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_eor_b_dn_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t address;
    uint8_t src;
    uint8_t dst;
    uint8_t byte_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_dst_an);
    src = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    status = am_memory_read8(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    byte_result = (uint8_t)(dst ^ src);

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; Address Register Indirect has no extension words */
    return AM_OK;
}

/*
 * EOR.W Dn,(An) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): Address Register Indirect's own word write wave,
 * EOR's own only direction. See AM_CPU_OPCODE_EOR_W_DN_AI_MASK's own
 * doc comment in am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_eor_w_dn_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t address;
    uint16_t src;
    uint16_t dst;
    uint16_t word_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_dst_an);
    src = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    status = am_memory_read16(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    word_result = (uint16_t)(dst ^ src);

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; Address Register Indirect has no extension words */
    return AM_OK;
}

/*
 * EOR.L Dn,(An)+ handler (R0213). Read-modify-write at the
 * PRE-increment address, then increment An by 4 only after a
 * successful write - mirrors AND's own `handle_and_l_dn_pi` exactly,
 * with EOR's own reversed roles substituted (`^` in place of `&`, Dn
 * is source, <ea> is destination). See
 * AM_CPU_OPCODE_EOR_L_DN_PI_MASK's own doc comment in am_cpu.h for the
 * full derivation and rationale.
 */
static am_status_t handle_eor_l_dn_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t address;
    uint32_t src;
    uint32_t dst;
    uint32_t result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_dst_an);
    src = cpu->d[reg_src];

    status = am_memory_read32(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT incremented */
    }

    result = dst ^ src;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn and the address register were never touched */
    }

    write_address_register(cpu, reg_dst_an, address + 4u);

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; Postincrement has no extension word */
    return AM_OK;
}

/*
 * EOR.B Dn,(An)+ / EOR.W Dn,(An)+ handlers (R0214). Read-modify-write
 * at the pre-increment address, then increment An only after a
 * successful write - mirrors AND's own `handle_and_b_dn_pi`/
 * `handle_and_w_dn_pi` exactly, with EOR's own reversed roles
 * substituted (`^` in place of `&`). The byte handler reuses
 * `postincrement_byte_amount` unchanged for the A7 stack-alignment
 * exception - the first time this exception becomes observable in
 * EOR's own history. See AM_CPU_OPCODE_EOR_B_DN_PI_MASK's own doc
 * comment in am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_eor_b_dn_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t address;
    uint8_t src;
    uint8_t dst;
    uint8_t byte_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_dst_an);
    src = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    status = am_memory_read8(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT incremented */
    }

    byte_result = (uint8_t)(dst ^ src);

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn and the address register were never touched */
    }

    write_address_register(cpu, reg_dst_an, address + postincrement_byte_amount(reg_dst_an));

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u;
    return AM_OK;
}

static am_status_t handle_eor_w_dn_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t address;
    uint16_t src;
    uint16_t dst;
    uint16_t word_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_dst_an);
    src = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    status = am_memory_read16(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT incremented */
    }

    word_result = (uint16_t)(dst ^ src);

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn and the address register were never touched */
    }

    write_address_register(cpu, reg_dst_an, address + 2u);

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u;
    return AM_OK;
}

/*
 * EOR.L Dn,(An)- handler (R0215). Compute the decremented address
 * FIRST, read-modify-write at that address, then commit the
 * decremented address to An only after a successful write - mirrors
 * AND's own `handle_and_l_dn_pd` exactly, with EOR's own reversed
 * roles substituted (`^` in place of `&`). See
 * AM_CPU_OPCODE_EOR_L_DN_PD_MASK's own doc comment in am_cpu.h for the
 * full derivation and rationale.
 */
static am_status_t handle_eor_l_dn_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t new_address;
    uint32_t src;
    uint32_t dst;
    uint32_t result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_dst_an) - 4u;
    src = cpu->d[reg_src];

    status = am_memory_read32(memory, new_address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT decremented */
    }

    result = dst ^ src;

    status = am_memory_write32(memory, new_address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn and the address register were never touched */
    }

    write_address_register(cpu, reg_dst_an, new_address);

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; Predecrement has no extension word */
    return AM_OK;
}

/*
 * EOR.B Dn,-(An) / EOR.W Dn,-(An) handlers (R0216). Compute the
 * decremented address FIRST, read-modify-write at that address, then
 * commit the decremented address to An only after a successful write
 * - mirrors AND's own `handle_and_b_dn_pd`/`handle_and_w_dn_pd`
 * exactly, with EOR's own reversed roles substituted (`^` in place of
 * `&`). The byte handler reuses `predecrement_byte_amount` unchanged
 * for the A7 stack-alignment exception - the first time this
 * exception becomes observable in EOR's own Predecrement history. See
 * AM_CPU_OPCODE_EOR_B_DN_PD_MASK's own doc comment in am_cpu.h for the
 * full derivation and rationale.
 */
static am_status_t handle_eor_b_dn_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t new_address;
    uint8_t src;
    uint8_t dst;
    uint8_t byte_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_dst_an) - predecrement_byte_amount(reg_dst_an);
    src = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    status = am_memory_read8(memory, new_address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT decremented */
    }

    byte_result = (uint8_t)(dst ^ src);

    status = am_memory_write8(memory, new_address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn and the address register were never touched */
    }

    write_address_register(cpu, reg_dst_an, new_address);

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u;
    return AM_OK;
}

static am_status_t handle_eor_w_dn_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint32_t new_address;
    uint16_t src;
    uint16_t dst;
    uint16_t word_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_dst_an) - 2u;
    src = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    status = am_memory_read16(memory, new_address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT decremented */
    }

    word_result = (uint16_t)(dst ^ src);

    status = am_memory_write16(memory, new_address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn and the address register were never touched */
    }

    write_address_register(cpu, reg_dst_an, new_address);

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u;
    return AM_OK;
}

/*
 * EOR.L Dn,(d16,An) handler (R0217). Extension-word-first
 * read-modify-write: the displacement extension word is read FIRST,
 * then the destination is read and written at the SAME computed
 * address - mirrors AND's own `handle_and_l_dn_di` exactly, with
 * EOR's own reversed roles substituted (`^` in place of `&`). See
 * AM_CPU_OPCODE_EOR_L_DN_DI_MASK's own doc comment in am_cpu.h for the
 * full derivation and rationale.
 */
static am_status_t handle_eor_l_dn_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint32_t src;
    uint32_t dst;
    uint32_t result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_dst_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);
    src = cpu->d[reg_src];

    status = am_memory_read32(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    result = dst ^ src;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

/*
 * EOR.B Dn,(d16,An) / EOR.W Dn,(d16,An) handlers (R0218). Combine
 * R0217's own extension-word-first three-fallible-operation shape
 * with the narrow-width write idiom - mirrors AND's own
 * `handle_and_b_dn_di`/`handle_and_w_dn_di` exactly, with EOR's own
 * reversed roles substituted (`^` in place of `&`). See
 * AM_CPU_OPCODE_EOR_B_DN_DI_MASK's own doc comment in am_cpu.h for the
 * full derivation and rationale.
 */
static am_status_t handle_eor_b_dn_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint8_t src;
    uint8_t dst;
    uint8_t byte_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_dst_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);
    src = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    status = am_memory_read8(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    byte_result = (uint8_t)(dst ^ src);

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_eor_w_dn_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint16_t src;
    uint16_t dst;
    uint16_t word_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_dst_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);
    src = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    status = am_memory_read16(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    word_result = (uint16_t)(dst ^ src);

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

/*
 * EOR.L Dn,(d8,An,Xn) handler (R0219). Brief-extension-word index
 * decode combined with R0217's own extension-word-first
 * read-modify-write shape - mirrors AND's own `handle_and_l_dn_ix`
 * exactly, with EOR's own reversed roles substituted (`^` in place of
 * `&`). See AM_CPU_OPCODE_EOR_L_DN_IX_MASK's own doc comment in
 * am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_eor_l_dn_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint32_t src;
    uint32_t dst;
    uint32_t result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_dst_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);
    src = cpu->d[reg_src];

    status = am_memory_read32(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    result = dst ^ src;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one brief extension word */
    return AM_OK;
}

/*
 * EOR.B Dn,(d8,An,Xn) / EOR.W Dn,(d8,An,Xn) handlers (R0220). Combine
 * R0219's own brief-extension-word index-decode shape with the
 * narrow-width write idiom - mirrors AND's own `handle_and_b_dn_ix`/
 * `handle_and_w_dn_ix` exactly, with EOR's own reversed roles
 * substituted (`^` in place of `&`). See
 * AM_CPU_OPCODE_EOR_B_DN_IX_MASK's own doc comment in am_cpu.h for the
 * full derivation and rationale.
 */
static am_status_t handle_eor_b_dn_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint8_t src;
    uint8_t dst;
    uint8_t byte_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_dst_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);
    src = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    status = am_memory_read8(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    byte_result = (uint8_t)(dst ^ src);

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one brief extension word */
    return AM_OK;
}

static am_status_t handle_eor_w_dn_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint16_t src;
    uint16_t dst;
    uint16_t word_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_dst_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);
    src = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    status = am_memory_read16(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    word_result = (uint16_t)(dst ^ src);

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one brief extension word */
    return AM_OK;
}

/*
 * EOR.L Dn,(xxx).W handler (R0221). No base-register read at all -
 * the effective address is the sign-extended 16-bit extension word
 * itself - combined with the established extension-word-first
 * read-modify-write ordering. Mirrors AND's own `handle_and_l_dn_aw`
 * exactly, with EOR's own reversed roles substituted (`^` in place of
 * `&`). See AM_CPU_OPCODE_EOR_L_DN_AW_MASK's own doc comment in
 * am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_eor_l_dn_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint16_t ext_word;
    uint32_t address;
    uint32_t src;
    uint32_t dst;
    uint32_t result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;
    src = cpu->d[reg_src];

    status = am_memory_read32(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    result = dst ^ src;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit extension word */
    return AM_OK;
}

/*
 * EOR.B Dn,(xxx).W / EOR.W Dn,(xxx).W handlers (R0222). No base-
 * register read at all, combined with the narrow-width write idiom -
 * mirrors AND's own `handle_and_b_dn_aw`/`handle_and_w_dn_aw` exactly,
 * with EOR's own reversed roles substituted (`^` in place of `&`). See
 * AM_CPU_OPCODE_EOR_B_DN_AW_MASK's own doc comment in am_cpu.h for the
 * full derivation and rationale.
 */
static am_status_t handle_eor_b_dn_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint16_t ext_word;
    uint32_t address;
    uint8_t src;
    uint8_t dst;
    uint8_t byte_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;
    src = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    status = am_memory_read8(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    byte_result = (uint8_t)(dst ^ src);

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit extension word */
    return AM_OK;
}

static am_status_t handle_eor_w_dn_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint16_t ext_word;
    uint32_t address;
    uint16_t src;
    uint16_t dst;
    uint16_t word_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;
    src = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    status = am_memory_read16(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    word_result = (uint16_t)(dst ^ src);

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 4u; /* opcode word + one 16-bit extension word */
    return AM_OK;
}

/*
 * EOR.L Dn,(xxx).L handler (R0223). No base-register read; the
 * effective address is a single 32-bit read at pc+2 (no
 * sign-extension, unlike Absolute Short's own 16-bit value). Mirrors
 * AND's own `handle_and_l_dn_al` exactly, with EOR's own reversed
 * roles substituted (`^` in place of `&`). See
 * AM_CPU_OPCODE_EOR_L_DN_AL_MASK's own doc comment in am_cpu.h for the
 * full derivation and rationale.
 */
static am_status_t handle_eor_l_dn_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint32_t address;
    uint32_t src;
    uint32_t dst;
    uint32_t result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }
    src = cpu->d[reg_src];

    status = am_memory_read32(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    result = dst ^ src;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 6u; /* opcode word + FOUR bytes forming the 32-bit absolute address */
    return AM_OK;
}

/*
 * EOR.B Dn,(xxx).L / EOR.W Dn,(xxx).L handlers (R0224). No base-
 * register read, no sign-extension, combined with the narrow-width
 * write idiom - mirrors AND's own `handle_and_b_dn_al`/
 * `handle_and_w_dn_al` exactly, with EOR's own reversed roles
 * substituted (`^` in place of `&`). This closes EOR's own ENTIRE
 * addressing-mode surface. See AM_CPU_OPCODE_EOR_B_DN_AL_MASK's own
 * doc comment in am_cpu.h for the full derivation and rationale.
 */
static am_status_t handle_eor_b_dn_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint32_t address;
    uint8_t src;
    uint8_t dst;
    uint8_t byte_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }
    src = (uint8_t)(cpu->d[reg_src] & 0x000000FFu);

    status = am_memory_read8(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    byte_result = (uint8_t)(dst ^ src);

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 6u; /* opcode word + FOUR bytes forming the 32-bit absolute address */
    return AM_OK;
}

static am_status_t handle_eor_w_dn_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint32_t address;
    uint16_t src;
    uint16_t dst;
    uint16_t word_result;
    am_status_t status;

    reg_src = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }
    src = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);

    status = am_memory_read16(memory, address, &dst);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    word_result = (uint16_t)(dst ^ src);

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, Dn was never touched */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 6u; /* opcode word + FOUR bytes forming the 32-bit absolute address */
    return AM_OK;
}

/*
 * ADDQ.L #<data>,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): opens the ADDQ/SUBQ family, R0225. The quick
 * data field (bits 11-9) encodes 1-8, with a field value of 0 meaning
 * 8, not 0 - `(((opcode >> 9) - 1) & 7) + 1`, confirmed via direct
 * Musashi inspection (`M68KMAKE_OP(addq, 32, ., d)`). CCR computation
 * is pixel-identical to handle_add_l_dn_dn's own formula (R0010),
 * with the quick data value substituted for the second Dn's own
 * value - not factored into a shared helper yet (only one caller so
 * far, matching R0010's own "no shared helper ahead of a second
 * caller" reasoning).
 */
static am_status_t handle_addq_l_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t data;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_carry;
    int is_overflow;

    (void)memory;

    reg_dst = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    a = cpu->d[reg_dst];
    b = data;
    result = a + b;

    is_carry = (((uint64_t)a + (uint64_t)b) >> 32) != 0u;
    is_overflow = ((~(a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; ADDQ.L #<data>,Dn has no extension words */
    return AM_OK;
}

/*
 * ADDQ.B #<data>,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0226, identical shape to handle_addq_l_dn, one
 * size class narrower - all arithmetic (sum, overflow, carry) computed
 * at BYTE width (sign bit 0x80, width 0xFF), reusing
 * handle_add_b_dn_dn's own R0013 partial-width idiom (stale upper 24
 * bits of the destination preserved on write) with the quick data
 * value substituted for the second Dn's own value.
 */
static am_status_t handle_addq_b_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t data;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    uint32_t sum;
    int is_carry;
    int is_overflow;

    (void)memory;

    reg_dst = (uint8_t)(opcode & 0x07u);
    data = (uint8_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    a = (uint8_t)(cpu->d[reg_dst] & 0x000000FFu);
    b = data;
    sum = (uint32_t)a + (uint32_t)b;
    byte_result = (uint8_t)sum;

    is_carry = sum > 0xFFu;
    is_overflow = ((~(a ^ b) & (a ^ byte_result)) & 0x80u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; ADDQ.B #<data>,Dn has no extension words */
    return AM_OK;
}

/*
 * ADDQ.W #<data>,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0226, identical shape to handle_addq_b_dn, one
 * size class wider - all arithmetic computed at WORD width (sign bit
 * 0x8000, width 0xFFFF), reusing handle_add_w_dn_dn's own R0013
 * partial-width idiom.
 */
static am_status_t handle_addq_w_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t data;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    uint32_t sum;
    int is_carry;
    int is_overflow;

    (void)memory;

    reg_dst = (uint8_t)(opcode & 0x07u);
    data = (uint16_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    a = (uint16_t)(cpu->d[reg_dst] & 0x0000FFFFu);
    b = data;
    sum = (uint32_t)a + (uint32_t)b;
    word_result = (uint16_t)sum;

    is_carry = sum > 0xFFFFu;
    is_overflow = ((~(a ^ b) & (a ^ word_result)) & 0x8000u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; ADDQ.W #<data>,Dn has no extension words */
    return AM_OK;
}

/*
 * SUBQ.L #<data>,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0227, mirrors handle_addq_l_dn's own shape
 * exactly, substituting handle_sub_l_dn_dn's own R0011 CCR formula
 * (non-negated overflow XOR term, plain unsigned-less-than borrow) for
 * ADD's. Computes `Dn - data -> Dn`, confirmed via direct Musashi
 * inspection (`M68KMAKE_OP(subq, 32, ., d)`).
 */
static am_status_t handle_subq_l_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t data;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;

    (void)memory;

    reg_dst = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    a = cpu->d[reg_dst];
    b = data;
    result = a - b;

    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    cpu->d[reg_dst] = result;
    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; SUBQ.L #<data>,Dn has no extension words */
    return AM_OK;
}

/*
 * SUBQ.B #<data>,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0228, identical shape to handle_subq_l_dn, one
 * size class narrower - all arithmetic (difference, overflow, borrow)
 * computed at BYTE width, reusing handle_sub_b_dn_dn's own R0014
 * partial-width idiom with the quick data value substituted for the
 * source Dn's own value.
 */
static am_status_t handle_subq_b_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t data;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    int is_borrow;
    int is_overflow;

    (void)memory;

    reg_dst = (uint8_t)(opcode & 0x07u);
    data = (uint8_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    a = (uint8_t)(cpu->d[reg_dst] & 0x000000FFu);
    b = data;
    byte_result = (uint8_t)(a - b);

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ byte_result) & 0x80u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; SUBQ.B #<data>,Dn has no extension words */
    return AM_OK;
}

/*
 * SUBQ.W #<data>,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0228, identical shape to handle_subq_b_dn, one
 * size class wider - all arithmetic computed at WORD width, reusing
 * handle_sub_w_dn_dn's own R0014 partial-width idiom.
 */
static am_status_t handle_subq_w_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t data;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    int is_borrow;
    int is_overflow;

    (void)memory;

    reg_dst = (uint8_t)(opcode & 0x07u);
    data = (uint16_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    a = (uint16_t)(cpu->d[reg_dst] & 0x0000FFFFu);
    b = data;
    word_result = (uint16_t)(a - b);

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ word_result) & 0x8000u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | word_result;
    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; SUBQ.W #<data>,Dn has no extension words */
    return AM_OK;
}

/*
 * ADDQ.W #<data>,An handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0229, this project's first-ever address-
 * register-destination arithmetic implementation. Confirmed via
 * direct Musashi inspection (`M68KMAKE_OP(addq, 16, ., a)`): the
 * FULL 32-bit An value is updated, not just its low 16 bits - real
 * hardware always manipulates address registers as full 32-bit
 * values. The CCR is COMPLETELY UNTOUCHED - not even N/Z, the first
 * handler in this project's own history to write zero flag bits.
 * Reuses read_address_register/write_address_register (R0025/R0029)
 * for correct A7/usp/ssp aliasing.
 */
static am_status_t handle_addq_w_an(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint32_t data;
    uint32_t value;

    (void)memory;

    reg_an = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    value = read_address_register(cpu, reg_an);
    write_address_register(cpu, reg_an, value + data);

    cpu->pc += 2u; /* opcode word only; ADDQ.W #<data>,An has no extension words */
    return AM_OK;
}

/*
 * ADDQ.L #<data>,An handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0229, IDENTICAL computation to
 * handle_addq_w_an (confirmed via direct Musashi inspection: the
 * size field distinguishes only which opcode bit pattern dispatches
 * here, not any difference in arithmetic width - both the `.W` and
 * `.L` forms always update the full 32-bit An value). Kept as its
 * own handler function, per this project's own consistent "one
 * handler per table row" convention.
 */
static am_status_t handle_addq_l_an(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint32_t data;
    uint32_t value;

    (void)memory;

    reg_an = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    value = read_address_register(cpu, reg_an);
    write_address_register(cpu, reg_an, value + data);

    cpu->pc += 2u; /* opcode word only; ADDQ.L #<data>,An has no extension words */
    return AM_OK;
}

/*
 * SUBQ.W #<data>,An handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0229, mirrors handle_addq_w_an's own shape
 * exactly, subtracting instead of adding. CCR completely untouched.
 */
static am_status_t handle_subq_w_an(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint32_t data;
    uint32_t value;

    (void)memory;

    reg_an = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    value = read_address_register(cpu, reg_an);
    write_address_register(cpu, reg_an, value - data);

    cpu->pc += 2u; /* opcode word only; SUBQ.W #<data>,An has no extension words */
    return AM_OK;
}

/*
 * SUBQ.L #<data>,An handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0229, IDENTICAL computation to
 * handle_subq_w_an, same rationale as handle_addq_l_an's own doc
 * comment for why the `.W`/`.L` forms are kept as separate handlers
 * despite computing identically.
 */
static am_status_t handle_subq_l_an(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint32_t data;
    uint32_t value;

    (void)memory;

    reg_an = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    value = read_address_register(cpu, reg_an);
    write_address_register(cpu, reg_an, value - data);

    cpu->pc += 2u; /* opcode word only; SUBQ.L #<data>,An has no extension words */
    return AM_OK;
}

/*
 * ADDQ.L #<data>,(An) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0230, opens ADDQ's own `<ea>` memory-destination
 * phase, Address Register Indirect. Genuinely DIFFERENT CCR shape
 * from handle_addq_l_an (R0229): full CCR computation, reusing
 * handle_add_l_dn_dn's own R0010 formula, not the flag-untouched
 * An-direct shape - confirmed via direct Musashi inspection that the
 * `<ea>` memory form always computes real flags, unlike the An-direct
 * register form.
 */
static am_status_t handle_addq_l_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint32_t data;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    am_status_t status;
    int is_carry;
    int is_overflow;

    reg_an = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    address = read_address_register(cpu, reg_an);

    status = am_memory_read32(memory, address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    b = data;
    result = a + b;

    is_carry = (((uint64_t)a + (uint64_t)b) >> 32) != 0u;
    is_overflow = ((~(a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Address Register Indirect has no extension words */
    return AM_OK;
}

/*
 * SUBQ.L #<data>,(An) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0230, mirrors handle_addq_l_ai's own shape
 * exactly, reusing handle_sub_l_dn_dn's own R0011 CCR formula.
 */
static am_status_t handle_subq_l_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint32_t data;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    am_status_t status;
    int is_borrow;
    int is_overflow;

    reg_an = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    address = read_address_register(cpu, reg_an);

    status = am_memory_read32(memory, address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    b = data;
    result = a - b;

    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Address Register Indirect has no extension words */
    return AM_OK;
}

/*
 * ADDQ.B #<data>,(An) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0231, combines handle_addq_l_ai's own <ea>
 * read-modify-write shape with handle_add_b_dn_dn's own R0013
 * partial-width CCR idiom.
 */
static am_status_t handle_addq_b_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint8_t data;
    uint32_t address;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    am_status_t status;
    int is_carry;
    int is_overflow;

    reg_an = (uint8_t)(opcode & 0x07u);
    data = (uint8_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    address = read_address_register(cpu, reg_an);

    status = am_memory_read8(memory, address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    b = data;
    byte_result = (uint8_t)(a + b);

    is_carry = ((uint32_t)a + (uint32_t)b) > 0xFFu;
    is_overflow = ((~(a ^ b) & (a ^ byte_result)) & 0x80u) != 0u;

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Address Register Indirect has no extension words */
    return AM_OK;
}

/*
 * ADDQ.W #<data>,(An) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0231, identical shape to handle_addq_b_ai, one
 * size class wider - reuses handle_add_w_dn_dn's own R0013 idiom.
 */
static am_status_t handle_addq_w_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint16_t data;
    uint32_t address;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    am_status_t status;
    int is_carry;
    int is_overflow;

    reg_an = (uint8_t)(opcode & 0x07u);
    data = (uint16_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    address = read_address_register(cpu, reg_an);

    status = am_memory_read16(memory, address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    b = data;
    word_result = (uint16_t)(a + b);

    is_carry = ((uint32_t)a + (uint32_t)b) > 0xFFFFu;
    is_overflow = ((~(a ^ b) & (a ^ word_result)) & 0x8000u) != 0u;

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Address Register Indirect has no extension words */
    return AM_OK;
}

/*
 * SUBQ.B #<data>,(An) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0231, mirrors handle_addq_b_ai's own shape
 * exactly, reusing handle_sub_b_dn_dn's own R0014 idiom.
 */
static am_status_t handle_subq_b_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint8_t data;
    uint32_t address;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    am_status_t status;
    int is_borrow;
    int is_overflow;

    reg_an = (uint8_t)(opcode & 0x07u);
    data = (uint8_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    address = read_address_register(cpu, reg_an);

    status = am_memory_read8(memory, address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    b = data;
    byte_result = (uint8_t)(a - b);

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ byte_result) & 0x80u) != 0u;

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Address Register Indirect has no extension words */
    return AM_OK;
}

/*
 * SUBQ.W #<data>,(An) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0231, identical shape to handle_subq_b_ai, one
 * size class wider - reuses handle_sub_w_dn_dn's own R0014 idiom.
 */
static am_status_t handle_subq_w_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint16_t data;
    uint32_t address;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    am_status_t status;
    int is_borrow;
    int is_overflow;

    reg_an = (uint8_t)(opcode & 0x07u);
    data = (uint16_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    address = read_address_register(cpu, reg_an);

    status = am_memory_read16(memory, address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    b = data;
    word_result = (uint16_t)(a - b);

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ word_result) & 0x8000u) != 0u;

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Address Register Indirect has no extension words */
    return AM_OK;
}

/*
 * ADDQ.L #<data>,(An)+ handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0232, opens Postincrement, mirroring
 * handle_eor_l_dn_pi's own R0213 shape exactly: read-modify-write at
 * the PRE-increment address, then increment An by 4 only AFTER a
 * successful write.
 */
static am_status_t handle_addq_l_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint32_t data;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    am_status_t status;
    int is_carry;
    int is_overflow;

    reg_an = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    address = read_address_register(cpu, reg_an);

    status = am_memory_read32(memory, address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT incremented */
    }

    b = data;
    result = a + b;

    is_carry = (((uint64_t)a + (uint64_t)b) >> 32) != 0u;
    is_overflow = ((~(a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, the address register was never touched */
    }

    write_address_register(cpu, reg_an, address + 4u);

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Postincrement has no extension word */
    return AM_OK;
}

/*
 * SUBQ.L #<data>,(An)+ handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0232, mirrors handle_addq_l_pi's own shape
 * exactly, reusing handle_sub_l_dn_dn's own R0011 CCR formula.
 */
static am_status_t handle_subq_l_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint32_t data;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    am_status_t status;
    int is_borrow;
    int is_overflow;

    reg_an = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    address = read_address_register(cpu, reg_an);

    status = am_memory_read32(memory, address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT incremented */
    }

    b = data;
    result = a - b;

    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, the address register was never touched */
    }

    write_address_register(cpu, reg_an, address + 4u);

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Postincrement has no extension word */
    return AM_OK;
}

/*
 * ADDQ.B #<data>,(An)+ handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0233, combines handle_addq_l_pi's own
 * postincrement shape with handle_addq_b_ai's own R0231 partial-width
 * CCR idiom. Reuses postincrement_byte_amount unchanged for the A7
 * stack-alignment exception - the first time this exception becomes
 * observable in ADDQ's own history.
 */
static am_status_t handle_addq_b_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint8_t data;
    uint32_t address;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    am_status_t status;
    int is_carry;
    int is_overflow;

    reg_an = (uint8_t)(opcode & 0x07u);
    data = (uint8_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    address = read_address_register(cpu, reg_an);

    status = am_memory_read8(memory, address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT incremented */
    }

    b = data;
    byte_result = (uint8_t)(a + b);

    is_carry = ((uint32_t)a + (uint32_t)b) > 0xFFu;
    is_overflow = ((~(a ^ b) & (a ^ byte_result)) & 0x80u) != 0u;

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, the address register was never touched */
    }

    write_address_register(cpu, reg_an, address + postincrement_byte_amount(reg_an));

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Postincrement has no extension word */
    return AM_OK;
}

/*
 * ADDQ.W #<data>,(An)+ handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0233, identical shape to handle_addq_b_pi, one
 * size class wider - `.W` always advances by exactly 2 for every
 * register including A7, no postincrement_byte_amount-style exception
 * needed here.
 */
static am_status_t handle_addq_w_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint16_t data;
    uint32_t address;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    am_status_t status;
    int is_carry;
    int is_overflow;

    reg_an = (uint8_t)(opcode & 0x07u);
    data = (uint16_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    address = read_address_register(cpu, reg_an);

    status = am_memory_read16(memory, address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT incremented */
    }

    b = data;
    word_result = (uint16_t)(a + b);

    is_carry = ((uint32_t)a + (uint32_t)b) > 0xFFFFu;
    is_overflow = ((~(a ^ b) & (a ^ word_result)) & 0x8000u) != 0u;

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, the address register was never touched */
    }

    write_address_register(cpu, reg_an, address + 2u);

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Postincrement has no extension word */
    return AM_OK;
}

/*
 * SUBQ.B #<data>,(An)+ handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0233, mirrors handle_addq_b_pi's own shape
 * exactly, reusing handle_sub_b_dn_dn's own R0014 idiom.
 */
static am_status_t handle_subq_b_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint8_t data;
    uint32_t address;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    am_status_t status;
    int is_borrow;
    int is_overflow;

    reg_an = (uint8_t)(opcode & 0x07u);
    data = (uint8_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    address = read_address_register(cpu, reg_an);

    status = am_memory_read8(memory, address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT incremented */
    }

    b = data;
    byte_result = (uint8_t)(a - b);

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ byte_result) & 0x80u) != 0u;

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, the address register was never touched */
    }

    write_address_register(cpu, reg_an, address + postincrement_byte_amount(reg_an));

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Postincrement has no extension word */
    return AM_OK;
}

/*
 * SUBQ.W #<data>,(An)+ handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0233, identical shape to handle_subq_b_pi, one
 * size class wider.
 */
static am_status_t handle_subq_w_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint16_t data;
    uint32_t address;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    am_status_t status;
    int is_borrow;
    int is_overflow;

    reg_an = (uint8_t)(opcode & 0x07u);
    data = (uint16_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    address = read_address_register(cpu, reg_an);

    status = am_memory_read16(memory, address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT incremented */
    }

    b = data;
    word_result = (uint16_t)(a - b);

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ word_result) & 0x8000u) != 0u;

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, the address register was never touched */
    }

    write_address_register(cpu, reg_an, address + 2u);

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Postincrement has no extension word */
    return AM_OK;
}

/*
 * ADDQ.L #<data>,-(An) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0234, opens Predecrement, mirroring
 * handle_eor_l_dn_pd's own R0215 shape exactly: the decremented
 * address is computed FIRST (into a local variable, NOT yet written
 * back to An), used for the read-modify-write, and committed to An
 * only AFTER a successful write.
 */
static am_status_t handle_addq_l_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint32_t data;
    uint32_t new_address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    am_status_t status;
    int is_carry;
    int is_overflow;

    reg_an = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    new_address = read_address_register(cpu, reg_an) - 4u;

    status = am_memory_read32(memory, new_address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT decremented */
    }

    b = data;
    result = a + b;

    is_carry = (((uint64_t)a + (uint64_t)b) >> 32) != 0u;
    is_overflow = ((~(a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    status = am_memory_write32(memory, new_address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, the address register was never touched */
    }

    write_address_register(cpu, reg_an, new_address);

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Predecrement has no extension word */
    return AM_OK;
}

/*
 * SUBQ.L #<data>,-(An) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0234, mirrors handle_addq_l_pd's own shape
 * exactly, reusing handle_sub_l_dn_dn's own R0011 CCR formula.
 */
static am_status_t handle_subq_l_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint32_t data;
    uint32_t new_address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    am_status_t status;
    int is_borrow;
    int is_overflow;

    reg_an = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    new_address = read_address_register(cpu, reg_an) - 4u;

    status = am_memory_read32(memory, new_address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT decremented */
    }

    b = data;
    result = a - b;

    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    status = am_memory_write32(memory, new_address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, the address register was never touched */
    }

    write_address_register(cpu, reg_an, new_address);

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Predecrement has no extension word */
    return AM_OK;
}

/*
 * ADDQ.B #<data>,-(An) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0235, combines handle_addq_l_pd's own
 * decrement-before-access shape with handle_addq_b_pi's own R0233
 * partial-width CCR idiom. Reuses predecrement_byte_amount unchanged
 * for the A7 stack-alignment exception - the first time this
 * exception becomes observable in ADDQ's own Predecrement history.
 */
static am_status_t handle_addq_b_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint8_t data;
    uint32_t new_address;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    am_status_t status;
    int is_carry;
    int is_overflow;

    reg_an = (uint8_t)(opcode & 0x07u);
    data = (uint8_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    new_address = read_address_register(cpu, reg_an) - predecrement_byte_amount(reg_an);

    status = am_memory_read8(memory, new_address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT decremented */
    }

    b = data;
    byte_result = (uint8_t)(a + b);

    is_carry = ((uint32_t)a + (uint32_t)b) > 0xFFu;
    is_overflow = ((~(a ^ b) & (a ^ byte_result)) & 0x80u) != 0u;

    status = am_memory_write8(memory, new_address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, the address register was never touched */
    }

    write_address_register(cpu, reg_an, new_address);

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Predecrement has no extension word */
    return AM_OK;
}

/*
 * ADDQ.W #<data>,-(An) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0235, identical shape to handle_addq_b_pd, one
 * size class wider - `.W` always decrements by exactly 2 for every
 * register including A7, no predecrement_byte_amount-style exception
 * needed here.
 */
static am_status_t handle_addq_w_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint16_t data;
    uint32_t new_address;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    am_status_t status;
    int is_carry;
    int is_overflow;

    reg_an = (uint8_t)(opcode & 0x07u);
    data = (uint16_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    new_address = read_address_register(cpu, reg_an) - 2u;

    status = am_memory_read16(memory, new_address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT decremented */
    }

    b = data;
    word_result = (uint16_t)(a + b);

    is_carry = ((uint32_t)a + (uint32_t)b) > 0xFFFFu;
    is_overflow = ((~(a ^ b) & (a ^ word_result)) & 0x8000u) != 0u;

    status = am_memory_write16(memory, new_address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, the address register was never touched */
    }

    write_address_register(cpu, reg_an, new_address);

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Predecrement has no extension word */
    return AM_OK;
}

/*
 * SUBQ.B #<data>,-(An) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0235, mirrors handle_addq_b_pd's own shape
 * exactly, reusing handle_sub_b_dn_dn's own R0014 idiom.
 */
static am_status_t handle_subq_b_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint8_t data;
    uint32_t new_address;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    am_status_t status;
    int is_borrow;
    int is_overflow;

    reg_an = (uint8_t)(opcode & 0x07u);
    data = (uint8_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    new_address = read_address_register(cpu, reg_an) - predecrement_byte_amount(reg_an);

    status = am_memory_read8(memory, new_address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT decremented */
    }

    b = data;
    byte_result = (uint8_t)(a - b);

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ byte_result) & 0x80u) != 0u;

    status = am_memory_write8(memory, new_address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, the address register was never touched */
    }

    write_address_register(cpu, reg_an, new_address);

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Predecrement has no extension word */
    return AM_OK;
}

/*
 * SUBQ.W #<data>,-(An) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0235, identical shape to handle_subq_b_pd, one
 * size class wider.
 */
static am_status_t handle_subq_w_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint16_t data;
    uint32_t new_address;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    am_status_t status;
    int is_borrow;
    int is_overflow;

    reg_an = (uint8_t)(opcode & 0x07u);
    data = (uint16_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    new_address = read_address_register(cpu, reg_an) - 2u;

    status = am_memory_read16(memory, new_address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT decremented */
    }

    b = data;
    word_result = (uint16_t)(a - b);

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ word_result) & 0x8000u) != 0u;

    status = am_memory_write16(memory, new_address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, the address register was never touched */
    }

    write_address_register(cpu, reg_an, new_address);

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; Predecrement has no extension word */
    return AM_OK;
}

/*
 * ADDQ.L #<data>,(d16,An) handler (Motorola MC68000 Family
 * Programmer's Reference Manual): R0236, opens Displacement,
 * ADDQ's/SUBQ's own first `<ea>` mechanism with an extension word.
 * Mirrors handle_eor_l_dn_di's own R0217 shape exactly: the
 * displacement extension word is read FIRST, then the destination is
 * read and written at the computed (base + displacement) address. No
 * auto-modify at all - the address register is never written back.
 */
static am_status_t handle_addq_l_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint32_t data;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    am_status_t status;
    int is_carry;
    int is_overflow;

    reg_an = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read32(memory, address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    b = data;
    result = a + b;

    is_carry = (((uint64_t)a + (uint64_t)b) >> 32) != 0u;
    is_overflow = ((~(a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

/*
 * SUBQ.L #<data>,(d16,An) handler (Motorola MC68000 Family
 * Programmer's Reference Manual): R0236, mirrors handle_addq_l_di's
 * own shape exactly, reusing handle_sub_l_dn_dn's own R0011 CCR
 * formula.
 */
static am_status_t handle_subq_l_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint32_t data;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    am_status_t status;
    int is_borrow;
    int is_overflow;

    reg_an = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read32(memory, address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    b = data;
    result = a - b;

    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

/*
 * ADDQ.B #<data>,(d16,An) handler (Motorola MC68000 Family
 * Programmer's Reference Manual): R0237, combines handle_addq_l_di's
 * own R0236 extension-word-first three-fallible-operation shape with
 * handle_addq_b_ai's own R0231 byte-width partial-width CCR idiom.
 */
static am_status_t handle_addq_b_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint8_t data;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    am_status_t status;
    int is_carry;
    int is_overflow;

    reg_an = (uint8_t)(opcode & 0x07u);
    data = (uint8_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read8(memory, address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    b = data;
    byte_result = (uint8_t)(a + b);

    is_carry = ((uint32_t)a + (uint32_t)b) > 0xFFu;
    is_overflow = ((~(a ^ b) & (a ^ byte_result)) & 0x80u) != 0u;

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

/*
 * ADDQ.W #<data>,(d16,An) handler (Motorola MC68000 Family
 * Programmer's Reference Manual): R0237, identical shape to
 * handle_addq_b_di, one size class wider.
 */
static am_status_t handle_addq_w_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint16_t data;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    am_status_t status;
    int is_carry;
    int is_overflow;

    reg_an = (uint8_t)(opcode & 0x07u);
    data = (uint16_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read16(memory, address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    b = data;
    word_result = (uint16_t)(a + b);

    is_carry = ((uint32_t)a + (uint32_t)b) > 0xFFFFu;
    is_overflow = ((~(a ^ b) & (a ^ word_result)) & 0x8000u) != 0u;

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

/*
 * SUBQ.B #<data>,(d16,An) handler (Motorola MC68000 Family
 * Programmer's Reference Manual): R0237, mirrors handle_addq_b_di's
 * own shape exactly, reusing handle_subq_b_ai's own R0231 idiom.
 */
static am_status_t handle_subq_b_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint8_t data;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    am_status_t status;
    int is_borrow;
    int is_overflow;

    reg_an = (uint8_t)(opcode & 0x07u);
    data = (uint8_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read8(memory, address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    b = data;
    byte_result = (uint8_t)(a - b);

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ byte_result) & 0x80u) != 0u;

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

/*
 * SUBQ.W #<data>,(d16,An) handler (Motorola MC68000 Family
 * Programmer's Reference Manual): R0237, identical shape to
 * handle_subq_b_di, one size class wider.
 */
static am_status_t handle_subq_w_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint16_t data;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    am_status_t status;
    int is_borrow;
    int is_overflow;

    reg_an = (uint8_t)(opcode & 0x07u);
    data = (uint16_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read16(memory, address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    b = data;
    word_result = (uint16_t)(a - b);

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ word_result) & 0x8000u) != 0u;

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

/*
 * ADDQ.L #<data>,(d8,An,Xn) handler (Motorola MC68000 Family
 * Programmer's Reference Manual): R0238, opens Indexed. Combines the
 * brief-extension-word index-decode shape mirrored from
 * handle_eor_l_dn_ix's own R0219 source with handle_addq_l_ai's own
 * R0230 full-32-bit CCR idiom.
 */
static am_status_t handle_addq_l_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint32_t data;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    am_status_t status;
    int is_carry;
    int is_overflow;

    reg_an = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read32(memory, address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    b = data;
    result = a + b;

    is_carry = (((uint64_t)a + (uint64_t)b) >> 32) != 0u;
    is_overflow = ((~(a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

/*
 * SUBQ.L #<data>,(d8,An,Xn) handler (Motorola MC68000 Family
 * Programmer's Reference Manual): R0238, mirrors handle_addq_l_ix's
 * own shape exactly, reusing handle_subq_l_ai's own R0230 idiom.
 */
static am_status_t handle_subq_l_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint32_t data;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    am_status_t status;
    int is_borrow;
    int is_overflow;

    reg_an = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read32(memory, address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    b = data;
    result = a - b;

    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

/*
 * ADDQ.B #<data>,(d8,An,Xn) handler (Motorola MC68000 Family
 * Programmer's Reference Manual): R0239, combines handle_addq_l_ix's
 * own R0238 brief-extension-word index-decode shape with
 * handle_addq_b_ai's own R0231 byte-width partial-width CCR idiom.
 */
static am_status_t handle_addq_b_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint8_t data;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    am_status_t status;
    int is_carry;
    int is_overflow;

    reg_an = (uint8_t)(opcode & 0x07u);
    data = (uint8_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read8(memory, address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    b = data;
    byte_result = (uint8_t)(a + b);

    is_carry = ((uint32_t)a + (uint32_t)b) > 0xFFu;
    is_overflow = ((~(a ^ b) & (a ^ byte_result)) & 0x80u) != 0u;

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

/*
 * ADDQ.W #<data>,(d8,An,Xn) handler (Motorola MC68000 Family
 * Programmer's Reference Manual): R0239, identical shape to
 * handle_addq_b_ix, one size class wider.
 */
static am_status_t handle_addq_w_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint16_t data;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    am_status_t status;
    int is_carry;
    int is_overflow;

    reg_an = (uint8_t)(opcode & 0x07u);
    data = (uint16_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read16(memory, address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    b = data;
    word_result = (uint16_t)(a + b);

    is_carry = ((uint32_t)a + (uint32_t)b) > 0xFFFFu;
    is_overflow = ((~(a ^ b) & (a ^ word_result)) & 0x8000u) != 0u;

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

/*
 * SUBQ.B #<data>,(d8,An,Xn) handler (Motorola MC68000 Family
 * Programmer's Reference Manual): R0239, mirrors handle_addq_b_ix's
 * own shape exactly, reusing handle_subq_b_ai's own R0231 idiom.
 */
static am_status_t handle_subq_b_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint8_t data;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    am_status_t status;
    int is_borrow;
    int is_overflow;

    reg_an = (uint8_t)(opcode & 0x07u);
    data = (uint8_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read8(memory, address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    b = data;
    byte_result = (uint8_t)(a - b);

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ byte_result) & 0x80u) != 0u;

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

/*
 * SUBQ.W #<data>,(d8,An,Xn) handler (Motorola MC68000 Family
 * Programmer's Reference Manual): R0239, identical shape to
 * handle_subq_b_ix, one size class wider.
 */
static am_status_t handle_subq_w_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint16_t data;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    am_status_t status;
    int is_borrow;
    int is_overflow;

    reg_an = (uint8_t)(opcode & 0x07u);
    data = (uint16_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read16(memory, address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    b = data;
    word_result = (uint16_t)(a - b);

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ word_result) & 0x8000u) != 0u;

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

/*
 * ADDQ/SUBQ #<data>,(xxx).W (Absolute Short) and #<data>,(xxx).L
 * (Absolute Long) handlers, ALL THREE SIZES, BOTH MNEMONICS (R0240).
 * No register operand at all for the destination - the address comes
 * purely from the extension word(s). AW sign-extends a single 16-bit
 * extension word (handle_eor_l_dn_aw's own R0221 shape); AL reads a
 * full 32-bit extension address directly (handle_eor_l_dn_al's own
 * R0223 shape, pc += 6). CCR reuses handle_addq_l_ai's/
 * handle_addq_b_ai's/handle_addq_w_ai's own R0230/R0231 idioms
 * unchanged (SUBQ mirrors with `-`/borrow/non-negated overflow).
 */
static am_status_t handle_addq_b_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t data;
    uint16_t ext_word;
    uint32_t address;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    am_status_t status;
    int is_carry;
    int is_overflow;

    data = (uint8_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;

    status = am_memory_read8(memory, address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    b = data;
    byte_result = (uint8_t)(a + b);

    is_carry = ((uint32_t)a + (uint32_t)b) > 0xFFu;
    is_overflow = ((~(a ^ b) & (a ^ byte_result)) & 0x80u) != 0u;

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit (sign-extended) absolute address */
    return AM_OK;
}

static am_status_t handle_addq_w_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint16_t data;
    uint16_t ext_word;
    uint32_t address;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    am_status_t status;
    int is_carry;
    int is_overflow;

    data = (uint16_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;

    status = am_memory_read16(memory, address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    b = data;
    word_result = (uint16_t)(a + b);

    is_carry = ((uint32_t)a + (uint32_t)b) > 0xFFFFu;
    is_overflow = ((~(a ^ b) & (a ^ word_result)) & 0x8000u) != 0u;

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit (sign-extended) absolute address */
    return AM_OK;
}

static am_status_t handle_addq_l_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint32_t data;
    uint16_t ext_word;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    am_status_t status;
    int is_carry;
    int is_overflow;

    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;

    status = am_memory_read32(memory, address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    b = data;
    result = a + b;

    is_carry = (((uint64_t)a + (uint64_t)b) >> 32) != 0u;
    is_overflow = ((~(a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit (sign-extended) absolute address */
    return AM_OK;
}

static am_status_t handle_subq_b_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t data;
    uint16_t ext_word;
    uint32_t address;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    am_status_t status;
    int is_borrow;
    int is_overflow;

    data = (uint8_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;

    status = am_memory_read8(memory, address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    b = data;
    byte_result = (uint8_t)(a - b);

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ byte_result) & 0x80u) != 0u;

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit (sign-extended) absolute address */
    return AM_OK;
}

static am_status_t handle_subq_w_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint16_t data;
    uint16_t ext_word;
    uint32_t address;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    am_status_t status;
    int is_borrow;
    int is_overflow;

    data = (uint16_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;

    status = am_memory_read16(memory, address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    b = data;
    word_result = (uint16_t)(a - b);

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ word_result) & 0x8000u) != 0u;

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit (sign-extended) absolute address */
    return AM_OK;
}

static am_status_t handle_subq_l_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint32_t data;
    uint16_t ext_word;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    am_status_t status;
    int is_borrow;
    int is_overflow;

    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;

    status = am_memory_read32(memory, address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    b = data;
    result = a - b;

    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 4u; /* opcode word + one 16-bit (sign-extended) absolute address */
    return AM_OK;
}

static am_status_t handle_addq_b_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t data;
    uint32_t address;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    am_status_t status;
    int is_carry;
    int is_overflow;

    data = (uint8_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }

    status = am_memory_read8(memory, address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    b = data;
    byte_result = (uint8_t)(a + b);

    is_carry = ((uint32_t)a + (uint32_t)b) > 0xFFu;
    is_overflow = ((~(a ^ b) & (a ^ byte_result)) & 0x80u) != 0u;

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 6u; /* opcode word + FOUR bytes forming the 32-bit absolute address */
    return AM_OK;
}

static am_status_t handle_addq_w_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint16_t data;
    uint32_t address;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    am_status_t status;
    int is_carry;
    int is_overflow;

    data = (uint16_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }

    status = am_memory_read16(memory, address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    b = data;
    word_result = (uint16_t)(a + b);

    is_carry = ((uint32_t)a + (uint32_t)b) > 0xFFFFu;
    is_overflow = ((~(a ^ b) & (a ^ word_result)) & 0x8000u) != 0u;

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 6u; /* opcode word + FOUR bytes forming the 32-bit absolute address */
    return AM_OK;
}

static am_status_t handle_addq_l_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint32_t data;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    am_status_t status;
    int is_carry;
    int is_overflow;

    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }

    status = am_memory_read32(memory, address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    b = data;
    result = a + b;

    is_carry = (((uint64_t)a + (uint64_t)b) >> 32) != 0u;
    is_overflow = ((~(a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 6u; /* opcode word + FOUR bytes forming the 32-bit absolute address */
    return AM_OK;
}

static am_status_t handle_subq_b_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t data;
    uint32_t address;
    uint8_t a;
    uint8_t b;
    uint8_t byte_result;
    am_status_t status;
    int is_borrow;
    int is_overflow;

    data = (uint8_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }

    status = am_memory_read8(memory, address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    b = data;
    byte_result = (uint8_t)(a - b);

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ byte_result) & 0x80u) != 0u;

    status = am_memory_write8(memory, address, byte_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 6u; /* opcode word + FOUR bytes forming the 32-bit absolute address */
    return AM_OK;
}

static am_status_t handle_subq_w_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint16_t data;
    uint32_t address;
    uint16_t a;
    uint16_t b;
    uint16_t word_result;
    am_status_t status;
    int is_borrow;
    int is_overflow;

    data = (uint16_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }

    status = am_memory_read16(memory, address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    b = data;
    word_result = (uint16_t)(a - b);

    is_borrow = a < b;
    is_overflow = ((a ^ b) & (a ^ word_result) & 0x8000u) != 0u;

    status = am_memory_write16(memory, address, word_result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)word_result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 6u; /* opcode word + FOUR bytes forming the 32-bit absolute address */
    return AM_OK;
}

static am_status_t handle_subq_l_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint32_t data;
    uint32_t address;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    am_status_t status;
    int is_borrow;
    int is_overflow;

    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }

    status = am_memory_read32(memory, address, &a);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    b = data;
    result = a - b;

    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    status = am_memory_write32(memory, address, result);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 6u; /* opcode word + FOUR bytes forming the 32-bit absolute address */
    return AM_OK;
}

/*
 * LEA <ea>,An handlers (Motorola MC68000 Family Programmer's
 * Reference Manual): R0241, the first genuinely new instruction
 * family since ADDQ/SUBQ. LEA never reads or writes the destination
 * through Memory, and never touches the CCR - it only computes an
 * address and stores it directly into An via write_address_register.
 * Each handler's own address-computation shape is reused unchanged
 * from the already-proven per-submode `<ea>` formulas established at
 * R0230 (AI), R0236 (DI), R0238 (IX), R0240 (AW/AL), and MOVE's own
 * R0053/R0055 (PCDI/PCIX).
 */
static am_status_t handle_lea_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst;
    uint32_t address;

    (void)memory;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_src);
    write_address_register(cpu, reg_dst, address);

    cpu->pc += 2u; /* opcode word only; Address Register Indirect has no extension words */
    return AM_OK;
}

static am_status_t handle_lea_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_src);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    write_address_register(cpu, reg_dst, address);
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_lea_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint8_t reg_dst;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_src);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    write_address_register(cpu, reg_dst, address);
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

static am_status_t handle_lea_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint32_t address;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;

    write_address_register(cpu, reg_dst, address);
    cpu->pc += 4u; /* opcode word + one 16-bit (sign-extended) absolute address */
    return AM_OK;
}

static am_status_t handle_lea_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t address;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }

    write_address_register(cpu, reg_dst, address);
    cpu->pc += 6u; /* opcode word + FOUR bytes forming the 32-bit absolute address */
    return AM_OK;
}

static am_status_t handle_lea_pcdi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    write_address_register(cpu, reg_dst, address);
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_lea_pcix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    write_address_register(cpu, reg_dst, address);
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

/*
 * PEA <ea> handlers (Motorola MC68000 Family Programmer's Reference
 * Manual): R0242, the natural companion to LEA. Each handler reuses
 * its own corresponding handle_lea_*'s own R0241 address-computation
 * shape byte-for-byte, then pushes the result onto A7's own current
 * stack via am_cpu_get_a7/am_cpu_set_a7 - the exact same discipline
 * handle_bsr's own R0022 handler established: decrement by 4 BEFORE
 * the write, commit the new A7 only AFTER a successful write.
 */
static am_status_t handle_pea_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint32_t address;
    uint32_t old_a7;
    uint32_t new_a7;
    am_status_t status;

    reg_src = (uint8_t)(opcode & 0x07u);
    address = read_address_register(cpu, reg_src);

    status = am_cpu_get_a7(cpu, &old_a7);
    if (status != AM_OK) {
        return status;
    }
    new_a7 = old_a7 - 4u;

    status = am_memory_write32(memory, new_a7, address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the push failed before any state change */
    }

    (void)am_cpu_set_a7(cpu, new_a7); /* cannot fail: cpu already validated above */
    cpu->pc += 2u; /* opcode word only; Address Register Indirect has no extension words */
    return AM_OK;
}

static am_status_t handle_pea_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint32_t old_a7;
    uint32_t new_a7;
    am_status_t status;

    reg_src = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_src);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_cpu_get_a7(cpu, &old_a7);
    if (status != AM_OK) {
        return status;
    }
    new_a7 = old_a7 - 4u;

    status = am_memory_write32(memory, new_a7, address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the push failed before any state change */
    }

    (void)am_cpu_set_a7(cpu, new_a7);
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_pea_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_src;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint32_t old_a7;
    uint32_t new_a7;
    am_status_t status;

    reg_src = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_src);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_cpu_get_a7(cpu, &old_a7);
    if (status != AM_OK) {
        return status;
    }
    new_a7 = old_a7 - 4u;

    status = am_memory_write32(memory, new_a7, address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the push failed before any state change */
    }

    (void)am_cpu_set_a7(cpu, new_a7);
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

static am_status_t handle_pea_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint16_t ext_word;
    uint32_t address;
    uint32_t old_a7;
    uint32_t new_a7;
    am_status_t status;

    (void)opcode;

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;

    status = am_cpu_get_a7(cpu, &old_a7);
    if (status != AM_OK) {
        return status;
    }
    new_a7 = old_a7 - 4u;

    status = am_memory_write32(memory, new_a7, address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the push failed before any state change */
    }

    (void)am_cpu_set_a7(cpu, new_a7);
    cpu->pc += 4u; /* opcode word + one 16-bit (sign-extended) absolute address */
    return AM_OK;
}

static am_status_t handle_pea_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint32_t address;
    uint32_t old_a7;
    uint32_t new_a7;
    am_status_t status;

    (void)opcode;

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }

    status = am_cpu_get_a7(cpu, &old_a7);
    if (status != AM_OK) {
        return status;
    }
    new_a7 = old_a7 - 4u;

    status = am_memory_write32(memory, new_a7, address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the push failed before any state change */
    }

    (void)am_cpu_set_a7(cpu, new_a7);
    cpu->pc += 6u; /* opcode word + FOUR bytes forming the 32-bit absolute address */
    return AM_OK;
}

static am_status_t handle_pea_pcdi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint32_t old_a7;
    uint32_t new_a7;
    am_status_t status;

    (void)opcode;

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_cpu_get_a7(cpu, &old_a7);
    if (status != AM_OK) {
        return status;
    }
    new_a7 = old_a7 - 4u;

    status = am_memory_write32(memory, new_a7, address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the push failed before any state change */
    }

    (void)am_cpu_set_a7(cpu, new_a7);
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_pea_pcix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint32_t old_a7;
    uint32_t new_a7;
    am_status_t status;

    (void)opcode;

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_cpu_get_a7(cpu, &old_a7);
    if (status != AM_OK) {
        return status;
    }
    new_a7 = old_a7 - 4u;

    status = am_memory_write32(memory, new_a7, address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the push failed before any state change */
    }

    (void)am_cpu_set_a7(cpu, new_a7);
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

/*
 * BTST Dn,Dn handler (Motorola MC68000 Family Programmer's Reference
 * Manual): R0243, opens the Bit Manipulation family. The bit number
 * is taken modulo 32 (the full Dn destination width). Z is set from
 * the tested bit's own value; N/V/C are untouched; BTST modifies
 * nothing in the destination.
 */
static am_status_t handle_btst_dn_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_bitnum;
    uint8_t reg_dst;
    uint8_t bit_number;
    int bit_is_zero;

    (void)memory;

    reg_bitnum = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst = (uint8_t)(opcode & 0x07u);

    bit_number = (uint8_t)(cpu->d[reg_bitnum] % 32u);
    bit_is_zero = ((cpu->d[reg_dst] >> bit_number) & 0x01u) == 0u;

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 2u; /* opcode word only; the register bit-number form has no extension word */
    return AM_OK;
}

/*
 * BCHG Dn,Dn handler (Motorola MC68000 Family Programmer's Reference
 * Manual): R0243, mirrors handle_btst_dn_dn's own bit-number
 * extraction and Z-flag shape, but complements the tested bit in the
 * destination.
 */
static am_status_t handle_bchg_dn_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_bitnum;
    uint8_t reg_dst;
    uint8_t bit_number;
    uint32_t bit_mask;
    int bit_is_zero;

    (void)memory;

    reg_bitnum = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst = (uint8_t)(opcode & 0x07u);

    bit_number = (uint8_t)(cpu->d[reg_bitnum] % 32u);
    bit_mask = (uint32_t)1u << bit_number;
    bit_is_zero = (cpu->d[reg_dst] & bit_mask) == 0u;

    cpu->d[reg_dst] ^= bit_mask;

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 2u; /* opcode word only; the register bit-number form has no extension word */
    return AM_OK;
}

/*
 * BCLR Dn,Dn handler (Motorola MC68000 Family Programmer's Reference
 * Manual): R0243, mirrors handle_btst_dn_dn's own bit-number
 * extraction and Z-flag shape, but clears the tested bit in the
 * destination.
 */
static am_status_t handle_bclr_dn_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_bitnum;
    uint8_t reg_dst;
    uint8_t bit_number;
    uint32_t bit_mask;
    int bit_is_zero;

    (void)memory;

    reg_bitnum = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst = (uint8_t)(opcode & 0x07u);

    bit_number = (uint8_t)(cpu->d[reg_bitnum] % 32u);
    bit_mask = (uint32_t)1u << bit_number;
    bit_is_zero = (cpu->d[reg_dst] & bit_mask) == 0u;

    cpu->d[reg_dst] &= ~bit_mask;

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 2u; /* opcode word only; the register bit-number form has no extension word */
    return AM_OK;
}

/*
 * BSET Dn,Dn handler (Motorola MC68000 Family Programmer's Reference
 * Manual): R0243, mirrors handle_btst_dn_dn's own bit-number
 * extraction and Z-flag shape, but sets the tested bit in the
 * destination.
 */
static am_status_t handle_bset_dn_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_bitnum;
    uint8_t reg_dst;
    uint8_t bit_number;
    uint32_t bit_mask;
    int bit_is_zero;

    (void)memory;

    reg_bitnum = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst = (uint8_t)(opcode & 0x07u);

    bit_number = (uint8_t)(cpu->d[reg_bitnum] % 32u);
    bit_mask = (uint32_t)1u << bit_number;
    bit_is_zero = (cpu->d[reg_dst] & bit_mask) == 0u;

    cpu->d[reg_dst] |= bit_mask;

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 2u; /* opcode word only; the register bit-number form has no extension word */
    return AM_OK;
}

/*
 * BTST #<data>,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0244, mirrors handle_btst_dn_dn's own R0243
 * shape, reading the bit number from an extension word instead of a
 * source register.
 */
static am_status_t handle_btst_imm_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint8_t bit_number;
    int bit_is_zero;
    am_status_t status;

    reg_dst = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    bit_number = (uint8_t)((ext_word & 0x00FFu) % 32u);
    bit_is_zero = ((cpu->d[reg_dst] >> bit_number) & 0x01u) == 0u;

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 4u; /* opcode word + one 16-bit extension word */
    return AM_OK;
}

/*
 * BCHG #<data>,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0244, mirrors handle_bchg_dn_dn's own R0243
 * shape, reading the bit number from an extension word.
 */
static am_status_t handle_bchg_imm_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint8_t bit_number;
    uint32_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    reg_dst = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    bit_number = (uint8_t)((ext_word & 0x00FFu) % 32u);
    bit_mask = (uint32_t)1u << bit_number;
    bit_is_zero = (cpu->d[reg_dst] & bit_mask) == 0u;

    cpu->d[reg_dst] ^= bit_mask;

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 4u; /* opcode word + one 16-bit extension word */
    return AM_OK;
}

/*
 * BCLR #<data>,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0244, mirrors handle_bclr_dn_dn's own R0243
 * shape, reading the bit number from an extension word.
 */
static am_status_t handle_bclr_imm_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint8_t bit_number;
    uint32_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    reg_dst = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    bit_number = (uint8_t)((ext_word & 0x00FFu) % 32u);
    bit_mask = (uint32_t)1u << bit_number;
    bit_is_zero = (cpu->d[reg_dst] & bit_mask) == 0u;

    cpu->d[reg_dst] &= ~bit_mask;

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 4u; /* opcode word + one 16-bit extension word */
    return AM_OK;
}

/*
 * BSET #<data>,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0244, mirrors handle_bset_dn_dn's own R0243
 * shape, reading the bit number from an extension word.
 */
static am_status_t handle_bset_imm_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint8_t bit_number;
    uint32_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    reg_dst = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    bit_number = (uint8_t)((ext_word & 0x00FFu) % 32u);
    bit_mask = (uint32_t)1u << bit_number;
    bit_is_zero = (cpu->d[reg_dst] & bit_mask) == 0u;

    cpu->d[reg_dst] |= bit_mask;

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 4u; /* opcode word + one 16-bit extension word */
    return AM_OK;
}

/*
 * BTST Dn,(An) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0253, the first Bit Manipulation handler with a
 * Memory `<ea>` destination. Re-derived from Musashi's own
 * `btst,8,r` handler: bit number modulo 8 (not 32, since the
 * destination is a single byte), Z set from the tested bit's own
 * pre-modification value, no write at all (matching BTST's own Dn
 * form, which also never writes its destination).
 */
static am_status_t handle_btst_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_bitnum;
    uint8_t reg_an;
    uint32_t address;
    uint8_t bit_number;
    uint8_t dst_byte;
    int bit_is_zero;
    am_status_t status;

    reg_bitnum = (uint8_t)((opcode >> 9) & 0x07u);
    reg_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_an);

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    bit_number = (uint8_t)(cpu->d[reg_bitnum] % 8u);
    bit_is_zero = ((dst_byte >> bit_number) & 0x01u) == 0u;

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 2u; /* opcode word only; Address Register Indirect has no extension words */
    return AM_OK;
}

/*
 * BCHG Dn,(An) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0253, mirrors handle_btst_ai's own bit-number
 * extraction and destination read, but performs a genuine Memory
 * read-modify-write - reusing the exact same "read, compute, write,
 * commit only after both succeed" idiom handle_addq_b_ai's own R0230
 * shape established - complementing the tested bit before writing it
 * back.
 */
static am_status_t handle_bchg_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_bitnum;
    uint8_t reg_an;
    uint32_t address;
    uint8_t bit_number;
    uint8_t bit_mask;
    uint8_t dst_byte;
    int bit_is_zero;
    am_status_t status;

    reg_bitnum = (uint8_t)((opcode >> 9) & 0x07u);
    reg_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_an);

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    bit_number = (uint8_t)(cpu->d[reg_bitnum] % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, address, (uint8_t)(dst_byte ^ bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 2u; /* opcode word only; Address Register Indirect has no extension words */
    return AM_OK;
}

/*
 * BCLR Dn,(An) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0253, mirrors handle_bchg_ai's own shape, but
 * clears the tested bit before writing it back.
 */
static am_status_t handle_bclr_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_bitnum;
    uint8_t reg_an;
    uint32_t address;
    uint8_t bit_number;
    uint8_t bit_mask;
    uint8_t dst_byte;
    int bit_is_zero;
    am_status_t status;

    reg_bitnum = (uint8_t)((opcode >> 9) & 0x07u);
    reg_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_an);

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    bit_number = (uint8_t)(cpu->d[reg_bitnum] % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, address, (uint8_t)(dst_byte & (uint8_t)~bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 2u; /* opcode word only; Address Register Indirect has no extension words */
    return AM_OK;
}

/*
 * BSET Dn,(An) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0253, mirrors handle_bchg_ai's own shape, but
 * sets the tested bit before writing it back.
 */
static am_status_t handle_bset_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_bitnum;
    uint8_t reg_an;
    uint32_t address;
    uint8_t bit_number;
    uint8_t bit_mask;
    uint8_t dst_byte;
    int bit_is_zero;
    am_status_t status;

    reg_bitnum = (uint8_t)((opcode >> 9) & 0x07u);
    reg_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_an);

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    bit_number = (uint8_t)(cpu->d[reg_bitnum] % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, address, (uint8_t)(dst_byte | bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 2u; /* opcode word only; Address Register Indirect has no extension words */
    return AM_OK;
}

/*
 * BTST/BCHG/BCLR/BSET Dn,<ea> handlers for the remaining data-
 * alterable Memory `<ea>` submodes (Post-Increment, Pre-Decrement,
 * Displacement, Indexed, Absolute Short, Absolute Long): R0254. Each
 * handler's own addressing computation and read/write sequencing is
 * copied VERBATIM from the corresponding ADDQ.B handler (R0230-R0240),
 * substituting the bit-test-and-modify computation (modulo 8, see
 * R0253) for the arithmetic one. See
 * releases/R0254_CPU_Bit_Manipulation_Memory_Ea/specs/ for the full
 * derivation.
 */

static am_status_t handle_btst_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_bitnum;
    uint8_t reg_an;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    int bit_is_zero;
    am_status_t status;

    reg_bitnum = (uint8_t)((opcode >> 9) & 0x07u);
    reg_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_an);

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT incremented */
    }

    write_address_register(cpu, reg_an, address + postincrement_byte_amount(reg_an));

    bit_number = (uint8_t)(cpu->d[reg_bitnum] % 8u);
    bit_is_zero = ((dst_byte >> bit_number) & 0x01u) == 0u;

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 2u; /* opcode word only; Postincrement has no extension word */
    return AM_OK;
}

static am_status_t handle_btst_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_bitnum;
    uint8_t reg_an;
    uint32_t new_address;
    uint8_t dst_byte;
    uint8_t bit_number;
    int bit_is_zero;
    am_status_t status;

    reg_bitnum = (uint8_t)((opcode >> 9) & 0x07u);
    reg_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_an) - predecrement_byte_amount(reg_an);

    status = am_memory_read8(memory, new_address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT decremented */
    }

    write_address_register(cpu, reg_an, new_address);

    bit_number = (uint8_t)(cpu->d[reg_bitnum] % 8u);
    bit_is_zero = ((dst_byte >> bit_number) & 0x01u) == 0u;

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 2u; /* opcode word only; Predecrement has no extension word */
    return AM_OK;
}

static am_status_t handle_btst_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_bitnum;
    uint8_t reg_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    int bit_is_zero;
    am_status_t status;

    reg_bitnum = (uint8_t)((opcode >> 9) & 0x07u);
    reg_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    bit_number = (uint8_t)(cpu->d[reg_bitnum] % 8u);
    bit_is_zero = ((dst_byte >> bit_number) & 0x01u) == 0u;

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_btst_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_bitnum;
    uint8_t reg_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    int bit_is_zero;
    am_status_t status;

    reg_bitnum = (uint8_t)((opcode >> 9) & 0x07u);
    reg_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    bit_number = (uint8_t)(cpu->d[reg_bitnum] % 8u);
    bit_is_zero = ((dst_byte >> bit_number) & 0x01u) == 0u;

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

static am_status_t handle_btst_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_bitnum;
    uint16_t ext_word;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    int bit_is_zero;
    am_status_t status;

    reg_bitnum = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    bit_number = (uint8_t)(cpu->d[reg_bitnum] % 8u);
    bit_is_zero = ((dst_byte >> bit_number) & 0x01u) == 0u;

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 4u; /* opcode word + one 16-bit (sign-extended) absolute address */
    return AM_OK;
}

static am_status_t handle_btst_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_bitnum;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    int bit_is_zero;
    am_status_t status;

    reg_bitnum = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    bit_number = (uint8_t)(cpu->d[reg_bitnum] % 8u);
    bit_is_zero = ((dst_byte >> bit_number) & 0x01u) == 0u;

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 6u; /* opcode word + FOUR bytes forming the 32-bit absolute address */
    return AM_OK;
}

static am_status_t handle_bchg_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_bitnum;
    uint8_t reg_an;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    uint8_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    reg_bitnum = (uint8_t)((opcode >> 9) & 0x07u);
    reg_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_an);

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT incremented */
    }

    bit_number = (uint8_t)(cpu->d[reg_bitnum] % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, address, (uint8_t)(dst_byte ^ bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, the address register was never touched */
    }

    write_address_register(cpu, reg_an, address + postincrement_byte_amount(reg_an));

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 2u; /* opcode word only; Postincrement has no extension word */
    return AM_OK;
}

static am_status_t handle_bchg_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_bitnum;
    uint8_t reg_an;
    uint32_t new_address;
    uint8_t dst_byte;
    uint8_t bit_number;
    uint8_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    reg_bitnum = (uint8_t)((opcode >> 9) & 0x07u);
    reg_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_an) - predecrement_byte_amount(reg_an);

    status = am_memory_read8(memory, new_address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT decremented */
    }

    bit_number = (uint8_t)(cpu->d[reg_bitnum] % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, new_address, (uint8_t)(dst_byte ^ bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, the address register was never touched */
    }

    write_address_register(cpu, reg_an, new_address);

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 2u; /* opcode word only; Predecrement has no extension word */
    return AM_OK;
}

static am_status_t handle_bchg_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_bitnum;
    uint8_t reg_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    uint8_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    reg_bitnum = (uint8_t)((opcode >> 9) & 0x07u);
    reg_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    bit_number = (uint8_t)(cpu->d[reg_bitnum] % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, address, (uint8_t)(dst_byte ^ bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_bchg_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_bitnum;
    uint8_t reg_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    uint8_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    reg_bitnum = (uint8_t)((opcode >> 9) & 0x07u);
    reg_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    bit_number = (uint8_t)(cpu->d[reg_bitnum] % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, address, (uint8_t)(dst_byte ^ bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

static am_status_t handle_bchg_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_bitnum;
    uint16_t ext_word;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    uint8_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    reg_bitnum = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    bit_number = (uint8_t)(cpu->d[reg_bitnum] % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, address, (uint8_t)(dst_byte ^ bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 4u; /* opcode word + one 16-bit (sign-extended) absolute address */
    return AM_OK;
}

static am_status_t handle_bchg_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_bitnum;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    uint8_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    reg_bitnum = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    bit_number = (uint8_t)(cpu->d[reg_bitnum] % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, address, (uint8_t)(dst_byte ^ bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 6u; /* opcode word + FOUR bytes forming the 32-bit absolute address */
    return AM_OK;
}

static am_status_t handle_bclr_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_bitnum;
    uint8_t reg_an;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    uint8_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    reg_bitnum = (uint8_t)((opcode >> 9) & 0x07u);
    reg_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_an);

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT incremented */
    }

    bit_number = (uint8_t)(cpu->d[reg_bitnum] % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, address, (uint8_t)(dst_byte & (uint8_t)~bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, the address register was never touched */
    }

    write_address_register(cpu, reg_an, address + postincrement_byte_amount(reg_an));

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 2u; /* opcode word only; Postincrement has no extension word */
    return AM_OK;
}

static am_status_t handle_bclr_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_bitnum;
    uint8_t reg_an;
    uint32_t new_address;
    uint8_t dst_byte;
    uint8_t bit_number;
    uint8_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    reg_bitnum = (uint8_t)((opcode >> 9) & 0x07u);
    reg_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_an) - predecrement_byte_amount(reg_an);

    status = am_memory_read8(memory, new_address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT decremented */
    }

    bit_number = (uint8_t)(cpu->d[reg_bitnum] % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, new_address, (uint8_t)(dst_byte & (uint8_t)~bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, the address register was never touched */
    }

    write_address_register(cpu, reg_an, new_address);

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 2u; /* opcode word only; Predecrement has no extension word */
    return AM_OK;
}

static am_status_t handle_bclr_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_bitnum;
    uint8_t reg_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    uint8_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    reg_bitnum = (uint8_t)((opcode >> 9) & 0x07u);
    reg_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    bit_number = (uint8_t)(cpu->d[reg_bitnum] % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, address, (uint8_t)(dst_byte & (uint8_t)~bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_bclr_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_bitnum;
    uint8_t reg_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    uint8_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    reg_bitnum = (uint8_t)((opcode >> 9) & 0x07u);
    reg_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    bit_number = (uint8_t)(cpu->d[reg_bitnum] % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, address, (uint8_t)(dst_byte & (uint8_t)~bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

static am_status_t handle_bclr_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_bitnum;
    uint16_t ext_word;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    uint8_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    reg_bitnum = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    bit_number = (uint8_t)(cpu->d[reg_bitnum] % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, address, (uint8_t)(dst_byte & (uint8_t)~bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 4u; /* opcode word + one 16-bit (sign-extended) absolute address */
    return AM_OK;
}

static am_status_t handle_bclr_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_bitnum;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    uint8_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    reg_bitnum = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    bit_number = (uint8_t)(cpu->d[reg_bitnum] % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, address, (uint8_t)(dst_byte & (uint8_t)~bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 6u; /* opcode word + FOUR bytes forming the 32-bit absolute address */
    return AM_OK;
}

static am_status_t handle_bset_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_bitnum;
    uint8_t reg_an;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    uint8_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    reg_bitnum = (uint8_t)((opcode >> 9) & 0x07u);
    reg_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_an);

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT incremented */
    }

    bit_number = (uint8_t)(cpu->d[reg_bitnum] % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, address, (uint8_t)(dst_byte | bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, the address register was never touched */
    }

    write_address_register(cpu, reg_an, address + postincrement_byte_amount(reg_an));

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 2u; /* opcode word only; Postincrement has no extension word */
    return AM_OK;
}

static am_status_t handle_bset_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_bitnum;
    uint8_t reg_an;
    uint32_t new_address;
    uint8_t dst_byte;
    uint8_t bit_number;
    uint8_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    reg_bitnum = (uint8_t)((opcode >> 9) & 0x07u);
    reg_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_an) - predecrement_byte_amount(reg_an);

    status = am_memory_read8(memory, new_address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT decremented */
    }

    bit_number = (uint8_t)(cpu->d[reg_bitnum] % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, new_address, (uint8_t)(dst_byte | bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, the address register was never touched */
    }

    write_address_register(cpu, reg_an, new_address);

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 2u; /* opcode word only; Predecrement has no extension word */
    return AM_OK;
}

static am_status_t handle_bset_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_bitnum;
    uint8_t reg_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    uint8_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    reg_bitnum = (uint8_t)((opcode >> 9) & 0x07u);
    reg_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    bit_number = (uint8_t)(cpu->d[reg_bitnum] % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, address, (uint8_t)(dst_byte | bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_bset_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_bitnum;
    uint8_t reg_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    uint8_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    reg_bitnum = (uint8_t)((opcode >> 9) & 0x07u);
    reg_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    bit_number = (uint8_t)(cpu->d[reg_bitnum] % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, address, (uint8_t)(dst_byte | bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

static am_status_t handle_bset_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_bitnum;
    uint16_t ext_word;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    uint8_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    reg_bitnum = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    bit_number = (uint8_t)(cpu->d[reg_bitnum] % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, address, (uint8_t)(dst_byte | bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 4u; /* opcode word + one 16-bit (sign-extended) absolute address */
    return AM_OK;
}

static am_status_t handle_bset_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_bitnum;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    uint8_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    reg_bitnum = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    bit_number = (uint8_t)(cpu->d[reg_bitnum] % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, address, (uint8_t)(dst_byte | bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 6u; /* opcode word + FOUR bytes forming the 32-bit absolute address */
    return AM_OK;
}

/*
 * BTST/BCHG/BCLR/BSET #<data>,(An) handlers (immediate bit-number
 * form, Address Register Indirect Memory destination) (Motorola
 * MC68000 Family Programmer's Reference Manual): R0255. The bit-
 * number extension word is read FIRST (immediately after the opcode
 * word), before the destination address is computed or read - re-
 * derived from Musashi's own `btst,8,s`/`bchg,8,s`/`bclr,8,s`/
 * `bset,8,s` handlers, which read the immediate operand before the
 * `<ea>` in every case. Bit number modulo 8 (R0253's own finding).
 */

static am_status_t handle_btst_imm_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint16_t ext_word;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    int bit_is_zero;
    am_status_t status;

    reg_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the bit-number extension-word read failed first */
    }

    address = read_address_register(cpu, reg_an);

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    bit_number = (uint8_t)((ext_word & 0x00FFu) % 8u);
    bit_is_zero = ((dst_byte >> bit_number) & 0x01u) == 0u;

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 4u; /* opcode word + one 16-bit bit-number extension word; AI itself has no extension word */
    return AM_OK;
}

static am_status_t handle_bchg_imm_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint16_t ext_word;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    uint8_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    reg_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the bit-number extension-word read failed first */
    }

    address = read_address_register(cpu, reg_an);

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    bit_number = (uint8_t)((ext_word & 0x00FFu) % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, address, (uint8_t)(dst_byte ^ bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 4u; /* opcode word + one 16-bit bit-number extension word; AI itself has no extension word */
    return AM_OK;
}

static am_status_t handle_bclr_imm_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint16_t ext_word;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    uint8_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    reg_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the bit-number extension-word read failed first */
    }

    address = read_address_register(cpu, reg_an);

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    bit_number = (uint8_t)((ext_word & 0x00FFu) % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, address, (uint8_t)(dst_byte & (uint8_t)~bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 4u; /* opcode word + one 16-bit bit-number extension word; AI itself has no extension word */
    return AM_OK;
}

static am_status_t handle_bset_imm_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint16_t ext_word;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    uint8_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    reg_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the bit-number extension-word read failed first */
    }

    address = read_address_register(cpu, reg_an);

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    bit_number = (uint8_t)((ext_word & 0x00FFu) % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, address, (uint8_t)(dst_byte | bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 4u; /* opcode word + one 16-bit bit-number extension word; AI itself has no extension word */
    return AM_OK;
}

/*
 * BTST/BCHG/BCLR/BSET #<data>,<ea> handlers for the remaining
 * data-alterable Memory `<ea>` submodes of the immediate bit-number
 * form (Post-Increment, Pre-Decrement, Displacement, Indexed,
 * Absolute Short, Absolute Long): R0256. The bit-number extension
 * word is ALWAYS read first, at `pc + 2`; each submode's own
 * addressing extension word(s), if any, begin at `pc + 4`. See
 * releases/R0256_CPU_Bit_Manipulation_Immediate_Memory_Ea/specs/ for
 * the full derivation.
 */

static am_status_t handle_btst_imm_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint16_t ext_word;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    int bit_is_zero;
    am_status_t status;

    reg_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the bit-number extension-word read failed first */
    }

    address = read_address_register(cpu, reg_an);

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT incremented */
    }

    write_address_register(cpu, reg_an, address + postincrement_byte_amount(reg_an));

    bit_number = (uint8_t)((ext_word & 0x00FFu) % 8u);
    bit_is_zero = ((dst_byte >> bit_number) & 0x01u) == 0u;

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 4u; /* opcode word + bit-number extension word; Postincrement has no addressing extension word */
    return AM_OK;
}

static am_status_t handle_btst_imm_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint16_t ext_word;
    uint32_t new_address;
    uint8_t dst_byte;
    uint8_t bit_number;
    int bit_is_zero;
    am_status_t status;

    reg_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the bit-number extension-word read failed first */
    }

    new_address = read_address_register(cpu, reg_an) - predecrement_byte_amount(reg_an);

    status = am_memory_read8(memory, new_address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT decremented */
    }

    write_address_register(cpu, reg_an, new_address);

    bit_number = (uint8_t)((ext_word & 0x00FFu) % 8u);
    bit_is_zero = ((dst_byte >> bit_number) & 0x01u) == 0u;

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 4u; /* opcode word + bit-number extension word; Predecrement has no addressing extension word */
    return AM_OK;
}

static am_status_t handle_btst_imm_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint16_t ext_word;
    uint16_t disp_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    int bit_is_zero;
    am_status_t status;

    reg_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the bit-number extension-word read failed first */
    }

    status = am_memory_read16(memory, cpu->pc + 4u, &disp_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the displacement extension-word read failed */
    }
    displacement = (int32_t)(int16_t)disp_word;

    base = read_address_register(cpu, reg_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    bit_number = (uint8_t)((ext_word & 0x00FFu) % 8u);
    bit_is_zero = ((dst_byte >> bit_number) & 0x01u) == 0u;

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 6u; /* opcode word + bit-number extension word + displacement extension word */
    return AM_OK;
}

static am_status_t handle_btst_imm_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint16_t ext_word;
    uint16_t brief_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    int bit_is_zero;
    am_status_t status;

    reg_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the bit-number extension-word read failed first */
    }

    status = am_memory_read16(memory, cpu->pc + 4u, &brief_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the brief extension-word read failed */
    }

    index_is_an = (uint8_t)((brief_word >> 15) & 0x01u);
    index_reg = (uint8_t)((brief_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((brief_word >> 11) & 0x01u);
    disp8 = (int8_t)(brief_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    bit_number = (uint8_t)((ext_word & 0x00FFu) % 8u);
    bit_is_zero = ((dst_byte >> bit_number) & 0x01u) == 0u;

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 6u; /* opcode word + bit-number extension word + brief extension word */
    return AM_OK;
}

static am_status_t handle_btst_imm_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint16_t ext_word;
    uint16_t addr_word;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    int bit_is_zero;
    am_status_t status;

    (void)opcode;

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the bit-number extension-word read failed first */
    }

    status = am_memory_read16(memory, cpu->pc + 4u, &addr_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the absolute-address extension-word read failed */
    }
    address = (uint32_t)(int32_t)(int16_t)addr_word;

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    bit_number = (uint8_t)((ext_word & 0x00FFu) % 8u);
    bit_is_zero = ((dst_byte >> bit_number) & 0x01u) == 0u;

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 6u; /* opcode word + bit-number extension word + one 16-bit (sign-extended) absolute address */
    return AM_OK;
}

static am_status_t handle_btst_imm_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint16_t ext_word;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    int bit_is_zero;
    am_status_t status;

    (void)opcode;

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the bit-number extension-word read failed first */
    }

    status = am_memory_read32(memory, cpu->pc + 4u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed */
    }

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - pc is NOT advanced */
    }

    bit_number = (uint8_t)((ext_word & 0x00FFu) % 8u);
    bit_is_zero = ((dst_byte >> bit_number) & 0x01u) == 0u;

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 8u; /* opcode word + bit-number extension word + FOUR bytes forming the 32-bit absolute address */
    return AM_OK;
}

static am_status_t handle_bchg_imm_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint16_t ext_word;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    uint8_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    reg_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the bit-number extension-word read failed first */
    }

    address = read_address_register(cpu, reg_an);

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT incremented */
    }

    bit_number = (uint8_t)((ext_word & 0x00FFu) % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, address, (uint8_t)(dst_byte ^ bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, the address register was never touched */
    }

    write_address_register(cpu, reg_an, address + postincrement_byte_amount(reg_an));

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 4u; /* opcode word + bit-number extension word; Postincrement has no addressing extension word */
    return AM_OK;
}

static am_status_t handle_bchg_imm_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint16_t ext_word;
    uint32_t new_address;
    uint8_t dst_byte;
    uint8_t bit_number;
    uint8_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    reg_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the bit-number extension-word read failed first */
    }

    new_address = read_address_register(cpu, reg_an) - predecrement_byte_amount(reg_an);

    status = am_memory_read8(memory, new_address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT decremented */
    }

    bit_number = (uint8_t)((ext_word & 0x00FFu) % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, new_address, (uint8_t)(dst_byte ^ bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, the address register was never touched */
    }

    write_address_register(cpu, reg_an, new_address);

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 4u; /* opcode word + bit-number extension word; Predecrement has no addressing extension word */
    return AM_OK;
}

static am_status_t handle_bchg_imm_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint16_t ext_word;
    uint16_t disp_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    uint8_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    reg_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the bit-number extension-word read failed first */
    }

    status = am_memory_read16(memory, cpu->pc + 4u, &disp_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the displacement extension-word read failed */
    }
    displacement = (int32_t)(int16_t)disp_word;

    base = read_address_register(cpu, reg_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    bit_number = (uint8_t)((ext_word & 0x00FFu) % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, address, (uint8_t)(dst_byte ^ bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 6u; /* opcode word + bit-number extension word + displacement extension word */
    return AM_OK;
}

static am_status_t handle_bchg_imm_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint16_t ext_word;
    uint16_t brief_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    uint8_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    reg_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the bit-number extension-word read failed first */
    }

    status = am_memory_read16(memory, cpu->pc + 4u, &brief_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the brief extension-word read failed */
    }

    index_is_an = (uint8_t)((brief_word >> 15) & 0x01u);
    index_reg = (uint8_t)((brief_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((brief_word >> 11) & 0x01u);
    disp8 = (int8_t)(brief_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    bit_number = (uint8_t)((ext_word & 0x00FFu) % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, address, (uint8_t)(dst_byte ^ bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 6u; /* opcode word + bit-number extension word + brief extension word */
    return AM_OK;
}

static am_status_t handle_bchg_imm_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint16_t ext_word;
    uint16_t addr_word;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    uint8_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    (void)opcode;

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the bit-number extension-word read failed first */
    }

    status = am_memory_read16(memory, cpu->pc + 4u, &addr_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the absolute-address extension-word read failed */
    }
    address = (uint32_t)(int32_t)(int16_t)addr_word;

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    bit_number = (uint8_t)((ext_word & 0x00FFu) % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, address, (uint8_t)(dst_byte ^ bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 6u; /* opcode word + bit-number extension word + one 16-bit (sign-extended) absolute address */
    return AM_OK;
}

static am_status_t handle_bchg_imm_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint16_t ext_word;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    uint8_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    (void)opcode;

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the bit-number extension-word read failed first */
    }

    status = am_memory_read32(memory, cpu->pc + 4u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed */
    }

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    bit_number = (uint8_t)((ext_word & 0x00FFu) % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, address, (uint8_t)(dst_byte ^ bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 8u; /* opcode word + bit-number extension word + FOUR bytes forming the 32-bit absolute address */
    return AM_OK;
}

static am_status_t handle_bclr_imm_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint16_t ext_word;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    uint8_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    reg_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the bit-number extension-word read failed first */
    }

    address = read_address_register(cpu, reg_an);

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT incremented */
    }

    bit_number = (uint8_t)((ext_word & 0x00FFu) % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, address, (uint8_t)(dst_byte & (uint8_t)~bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, the address register was never touched */
    }

    write_address_register(cpu, reg_an, address + postincrement_byte_amount(reg_an));

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 4u; /* opcode word + bit-number extension word; Postincrement has no addressing extension word */
    return AM_OK;
}

static am_status_t handle_bclr_imm_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint16_t ext_word;
    uint32_t new_address;
    uint8_t dst_byte;
    uint8_t bit_number;
    uint8_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    reg_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the bit-number extension-word read failed first */
    }

    new_address = read_address_register(cpu, reg_an) - predecrement_byte_amount(reg_an);

    status = am_memory_read8(memory, new_address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT decremented */
    }

    bit_number = (uint8_t)((ext_word & 0x00FFu) % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, new_address, (uint8_t)(dst_byte & (uint8_t)~bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, the address register was never touched */
    }

    write_address_register(cpu, reg_an, new_address);

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 4u; /* opcode word + bit-number extension word; Predecrement has no addressing extension word */
    return AM_OK;
}

static am_status_t handle_bclr_imm_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint16_t ext_word;
    uint16_t disp_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    uint8_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    reg_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the bit-number extension-word read failed first */
    }

    status = am_memory_read16(memory, cpu->pc + 4u, &disp_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the displacement extension-word read failed */
    }
    displacement = (int32_t)(int16_t)disp_word;

    base = read_address_register(cpu, reg_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    bit_number = (uint8_t)((ext_word & 0x00FFu) % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, address, (uint8_t)(dst_byte & (uint8_t)~bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 6u; /* opcode word + bit-number extension word + displacement extension word */
    return AM_OK;
}

static am_status_t handle_bclr_imm_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint16_t ext_word;
    uint16_t brief_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    uint8_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    reg_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the bit-number extension-word read failed first */
    }

    status = am_memory_read16(memory, cpu->pc + 4u, &brief_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the brief extension-word read failed */
    }

    index_is_an = (uint8_t)((brief_word >> 15) & 0x01u);
    index_reg = (uint8_t)((brief_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((brief_word >> 11) & 0x01u);
    disp8 = (int8_t)(brief_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    bit_number = (uint8_t)((ext_word & 0x00FFu) % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, address, (uint8_t)(dst_byte & (uint8_t)~bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 6u; /* opcode word + bit-number extension word + brief extension word */
    return AM_OK;
}

static am_status_t handle_bclr_imm_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint16_t ext_word;
    uint16_t addr_word;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    uint8_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    (void)opcode;

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the bit-number extension-word read failed first */
    }

    status = am_memory_read16(memory, cpu->pc + 4u, &addr_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the absolute-address extension-word read failed */
    }
    address = (uint32_t)(int32_t)(int16_t)addr_word;

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    bit_number = (uint8_t)((ext_word & 0x00FFu) % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, address, (uint8_t)(dst_byte & (uint8_t)~bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 6u; /* opcode word + bit-number extension word + one 16-bit (sign-extended) absolute address */
    return AM_OK;
}

static am_status_t handle_bclr_imm_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint16_t ext_word;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    uint8_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    (void)opcode;

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the bit-number extension-word read failed first */
    }

    status = am_memory_read32(memory, cpu->pc + 4u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed */
    }

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    bit_number = (uint8_t)((ext_word & 0x00FFu) % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, address, (uint8_t)(dst_byte & (uint8_t)~bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 8u; /* opcode word + bit-number extension word + FOUR bytes forming the 32-bit absolute address */
    return AM_OK;
}

static am_status_t handle_bset_imm_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint16_t ext_word;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    uint8_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    reg_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the bit-number extension-word read failed first */
    }

    address = read_address_register(cpu, reg_an);

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT incremented */
    }

    bit_number = (uint8_t)((ext_word & 0x00FFu) % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, address, (uint8_t)(dst_byte | bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, the address register was never touched */
    }

    write_address_register(cpu, reg_an, address + postincrement_byte_amount(reg_an));

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 4u; /* opcode word + bit-number extension word; Postincrement has no addressing extension word */
    return AM_OK;
}

static am_status_t handle_bset_imm_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint16_t ext_word;
    uint32_t new_address;
    uint8_t dst_byte;
    uint8_t bit_number;
    uint8_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    reg_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the bit-number extension-word read failed first */
    }

    new_address = read_address_register(cpu, reg_an) - predecrement_byte_amount(reg_an);

    status = am_memory_read8(memory, new_address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed - the address register is NOT decremented */
    }

    bit_number = (uint8_t)((ext_word & 0x00FFu) % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, new_address, (uint8_t)(dst_byte | bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed, the address register was never touched */
    }

    write_address_register(cpu, reg_an, new_address);

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 4u; /* opcode word + bit-number extension word; Predecrement has no addressing extension word */
    return AM_OK;
}

static am_status_t handle_bset_imm_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint16_t ext_word;
    uint16_t disp_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    uint8_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    reg_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the bit-number extension-word read failed first */
    }

    status = am_memory_read16(memory, cpu->pc + 4u, &disp_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the displacement extension-word read failed */
    }
    displacement = (int32_t)(int16_t)disp_word;

    base = read_address_register(cpu, reg_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    bit_number = (uint8_t)((ext_word & 0x00FFu) % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, address, (uint8_t)(dst_byte | bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 6u; /* opcode word + bit-number extension word + displacement extension word */
    return AM_OK;
}

static am_status_t handle_bset_imm_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_an;
    uint16_t ext_word;
    uint16_t brief_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    uint8_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    reg_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the bit-number extension-word read failed first */
    }

    status = am_memory_read16(memory, cpu->pc + 4u, &brief_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the brief extension-word read failed */
    }

    index_is_an = (uint8_t)((brief_word >> 15) & 0x01u);
    index_reg = (uint8_t)((brief_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((brief_word >> 11) & 0x01u);
    disp8 = (int8_t)(brief_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    bit_number = (uint8_t)((ext_word & 0x00FFu) % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, address, (uint8_t)(dst_byte | bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 6u; /* opcode word + bit-number extension word + brief extension word */
    return AM_OK;
}

static am_status_t handle_bset_imm_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint16_t ext_word;
    uint16_t addr_word;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    uint8_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    (void)opcode;

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the bit-number extension-word read failed first */
    }

    status = am_memory_read16(memory, cpu->pc + 4u, &addr_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the absolute-address extension-word read failed */
    }
    address = (uint32_t)(int32_t)(int16_t)addr_word;

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    bit_number = (uint8_t)((ext_word & 0x00FFu) % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, address, (uint8_t)(dst_byte | bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 6u; /* opcode word + bit-number extension word + one 16-bit (sign-extended) absolute address */
    return AM_OK;
}

static am_status_t handle_bset_imm_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint16_t ext_word;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    uint8_t bit_mask;
    int bit_is_zero;
    am_status_t status;

    (void)opcode;

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the bit-number extension-word read failed first */
    }

    status = am_memory_read32(memory, cpu->pc + 4u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed */
    }

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination read failed */
    }

    bit_number = (uint8_t)((ext_word & 0x00FFu) % 8u);
    bit_mask = (uint8_t)(1u << bit_number);
    bit_is_zero = (dst_byte & bit_mask) == 0u;

    status = am_memory_write8(memory, address, (uint8_t)(dst_byte | bit_mask));
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the destination write failed */
    }

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 8u; /* opcode word + bit-number extension word + FOUR bytes forming the 32-bit absolute address */
    return AM_OK;
}

/*
 * BTST Dn,(d16,PC) / BTST Dn,(d8,PC,Xn) / BTST #<data>,(d16,PC) /
 * BTST #<data>,(d8,PC,Xn) handlers (Motorola MC68000 Family
 * Programmer's Reference Manual): R0257, closes Bit Manipulation's
 * own last remaining gap. Reuses LEA's/PEA's own PC-relative base-
 * address computation (`base = cpu->pc + 2u`) verbatim; BTST alone
 * among Bit Manipulation's own mnemonics can use these submodes,
 * since it never writes back.
 */

static am_status_t handle_btst_pcdi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_bitnum;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    int bit_is_zero;
    am_status_t status;

    reg_bitnum = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the displacement extension-word read failed */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - pc is NOT advanced */
    }

    bit_number = (uint8_t)(cpu->d[reg_bitnum] % 8u);
    bit_is_zero = ((dst_byte >> bit_number) & 0x01u) == 0u;

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word; no bit-number extension word for the register form */
    return AM_OK;
}

static am_status_t handle_btst_pcix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_bitnum;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    int bit_is_zero;
    am_status_t status;

    reg_bitnum = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the brief extension-word read failed */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - pc is NOT advanced */
    }

    bit_number = (uint8_t)(cpu->d[reg_bitnum] % 8u);
    bit_is_zero = ((dst_byte >> bit_number) & 0x01u) == 0u;

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word; no bit-number extension word for the register form */
    return AM_OK;
}

static am_status_t handle_btst_imm_pcdi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint16_t bitnum_word;
    uint16_t disp_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    int bit_is_zero;
    am_status_t status;

    (void)opcode;

    status = am_memory_read16(memory, cpu->pc + 2u, &bitnum_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the bit-number extension-word read failed first */
    }

    status = am_memory_read16(memory, cpu->pc + 4u, &disp_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the displacement extension-word read failed */
    }
    displacement = (int32_t)(int16_t)disp_word;

    base = cpu->pc + 4u; /* PC-relative base = the address of the DISPLACEMENT extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - pc is NOT advanced */
    }

    bit_number = (uint8_t)((bitnum_word & 0x00FFu) % 8u);
    bit_is_zero = ((dst_byte >> bit_number) & 0x01u) == 0u;

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 6u; /* opcode word + bit-number extension word + displacement extension word */
    return AM_OK;
}

static am_status_t handle_btst_imm_pcix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint16_t bitnum_word;
    uint16_t brief_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint8_t dst_byte;
    uint8_t bit_number;
    int bit_is_zero;
    am_status_t status;

    (void)opcode;

    status = am_memory_read16(memory, cpu->pc + 2u, &bitnum_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the bit-number extension-word read failed first */
    }

    status = am_memory_read16(memory, cpu->pc + 4u, &brief_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the brief extension-word read failed */
    }

    index_is_an = (uint8_t)((brief_word >> 15) & 0x01u);
    index_reg = (uint8_t)((brief_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((brief_word >> 11) & 0x01u);
    disp8 = (int8_t)(brief_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = cpu->pc + 4u; /* PC-relative base = the address of the BRIEF extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read8(memory, address, &dst_byte);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the source read failed - pc is NOT advanced */
    }

    bit_number = (uint8_t)((bitnum_word & 0x00FFu) % 8u);
    bit_is_zero = ((dst_byte >> bit_number) & 0x01u) == 0u;

    set_z_flag_from_tested_bit(cpu, bit_is_zero);
    cpu->pc += 6u; /* opcode word + bit-number extension word + brief extension word */
    return AM_OK;
}

/*
 * ASL.L #<data>,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0245, opens the Shift/Rotate family. Re-derived
 * from Musashi's own `asl,32,s` handler, not assumed from any prior
 * arithmetic mnemonic's own CCR shape. X = C = the last bit shifted
 * out of the top; V is set unless the top (data+1) bits of the
 * ORIGINAL value are all identical (the sign bit changed at some
 * point during the shift).
 */
static am_status_t handle_asl_l_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t data;
    uint32_t a;
    uint32_t result;
    uint32_t top_bits_mask;
    uint32_t top_bits;
    int is_carry;
    int is_overflow;

    (void)memory;

    reg_dst = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    a = cpu->d[reg_dst];
    result = a << data;

    is_carry = ((a >> (32u - data)) & 0x01u) != 0u;
    top_bits_mask = 0xFFFFFFFFu << (32u - (data + 1u));
    top_bits = a & top_bits_mask;
    is_overflow = !(top_bits == 0u || top_bits == top_bits_mask);

    cpu->d[reg_dst] = result;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; the quick-immediate-count register form has no extension word */
    return AM_OK;
}

/*
 * ASR.L #<data>,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0245, mirrors handle_asl_l_dn's own shape,
 * re-derived from Musashi's own `asr,32,s` handler. V is ALWAYS
 * CLEAR (arithmetic right shift can never overflow). The result is
 * computed as an explicit, portable sign-extending right shift rather
 * than a raw C signed right-shift operator.
 */
static am_status_t handle_asr_l_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t data;
    uint32_t a;
    uint32_t result;
    int is_negative;
    int is_carry;

    (void)memory;

    reg_dst = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    a = cpu->d[reg_dst];
    is_negative = (a & 0x80000000u) != 0u;
    result = a >> data;
    if (is_negative) {
        result |= 0xFFFFFFFFu << (32u - data);
    }

    is_carry = ((a >> (data - 1u)) & 0x01u) != 0u;

    cpu->d[reg_dst] = result;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; the quick-immediate-count register form has no extension word */
    return AM_OK;
}

/*
 * LSL.L #<data>,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0246, identical to handle_asl_l_dn's own shape
 * except V is ALWAYS CLEAR (re-derived from Musashi's own `lsl,32,s`
 * handler, not assumed).
 */
static am_status_t handle_lsl_l_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t data;
    uint32_t a;
    uint32_t result;
    int is_carry;

    (void)memory;

    reg_dst = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    a = cpu->d[reg_dst];
    result = a << data;

    is_carry = ((a >> (32u - data)) & 0x01u) != 0u;

    cpu->d[reg_dst] = result;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; the quick-immediate-count register form has no extension word */
    return AM_OK;
}

/*
 * LSR.L #<data>,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0246, identical to handle_asr_l_dn's own shape
 * except the result is a plain UNSIGNED right shift (zero fill, no
 * sign-extension), re-derived from Musashi's own `lsr,32,s` handler.
 * V is ALWAYS CLEAR, matching ASR's own R0245 finding.
 */
static am_status_t handle_lsr_l_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t data;
    uint32_t a;
    uint32_t result;
    int is_carry;

    (void)memory;

    reg_dst = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    a = cpu->d[reg_dst];
    result = a >> data;

    is_carry = ((a >> (data - 1u)) & 0x01u) != 0u;

    cpu->d[reg_dst] = result;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; the quick-immediate-count register form has no extension word */
    return AM_OK;
}

/*
 * ROL.L #<data>,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0247, re-derived from Musashi's own `rol,32,s`
 * handler. *** X IS NOT TOUCHED AT ALL *** - unlike every Shift
 * handler (ASL/ASR/LSL/LSR), Rotate only ever affects C, never X, so
 * AM_CPU_SR_X is deliberately excluded from the flag-clearing mask.
 */
static am_status_t handle_rol_l_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t data;
    uint32_t a;
    uint32_t result;
    int is_carry;

    (void)memory;

    reg_dst = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    a = cpu->d[reg_dst];
    result = (a << data) | (a >> (32u - data));

    is_carry = ((a >> (32u - data)) & 0x01u) != 0u;

    cpu->d[reg_dst] = result;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C)); /* X deliberately left untouched */
    if (is_carry) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 2u; /* opcode word only; the quick-immediate-count register form has no extension word */
    return AM_OK;
}

/*
 * ROR.L #<data>,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0247, re-derived from Musashi's own `ror,32,s`
 * handler. X is NOT touched at all, mirroring handle_rol_l_dn's own
 * finding.
 */
static am_status_t handle_ror_l_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t data;
    uint32_t a;
    uint32_t result;
    int is_carry;

    (void)memory;

    reg_dst = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    a = cpu->d[reg_dst];
    result = (a >> data) | (a << (32u - data));

    is_carry = ((a >> (data - 1u)) & 0x01u) != 0u;

    cpu->d[reg_dst] = result;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C)); /* X deliberately left untouched */
    if (is_carry) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 2u; /* opcode word only; the quick-immediate-count register form has no extension word */
    return AM_OK;
}

/*
 * ROXL.L #<data>,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0248, re-derived from Musashi's own
 * `roxl,32,s` handler. The OLD X flag is consumed as an INPUT to the
 * rotation (rotated into the register), and the bit rotated out of
 * the top becomes the NEW X - which is also written to C.
 */
static am_status_t handle_roxl_l_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t data;
    uint32_t a;
    uint32_t old_x;
    uint32_t lower_value;
    uint32_t result;
    int is_carry;

    (void)memory;

    reg_dst = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    a = cpu->d[reg_dst];
    old_x = ((cpu->sr & AM_CPU_SR_X) != 0u) ? 1u : 0u;

    lower_value = (old_x << (data - 1u)) | ((a >> (32u - data)) >> 1u);
    result = (a << data) | lower_value;

    is_carry = ((a >> (32u - data)) & 0x01u) != 0u;

    cpu->d[reg_dst] = result;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; the quick-immediate-count register form has no extension word */
    return AM_OK;
}

/*
 * ROXR.L #<data>,Dn handler (Motorola MC68000 Family Programmer's
 * Reference Manual): R0248, mirrors handle_roxl_l_dn's own shape,
 * re-derived from Musashi's own `roxr,32,s` handler.
 */
static am_status_t handle_roxr_l_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t data;
    uint32_t a;
    uint32_t old_x;
    uint32_t upper_value;
    uint32_t result;
    int is_carry;

    (void)memory;

    reg_dst = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    a = cpu->d[reg_dst];
    old_x = ((cpu->sr & AM_CPU_SR_X) != 0u) ? 1u : 0u;

    upper_value = ((a & ((1u << (data - 1u)) - 1u)) << 1) | old_x;
    result = (a >> data) | (upper_value << (32u - data));

    is_carry = ((a >> (data - 1u)) & 0x01u) != 0u;

    cpu->d[reg_dst] = result;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; the quick-immediate-count register form has no extension word */
    return AM_OK;
}

/*
 * ASL Dx,Dy handler (register-count form) (Motorola MC68000 Family
 * Programmer's Reference Manual): R0249, re-derived from Musashi's
 * own `asl,32,r` handler. Unlike the quick-count form (whose field is
 * always 1-8), the register-count form's `count = Dx & 0x3F` spans
 * 0-63 and branches three ways: `count == 0` leaves the destination
 * COMPLETELY UNCHANGED with C cleared and X left UNTOUCHED (the only
 * case in this whole Shift/Rotate family where a Shift instruction
 * does not set X = C together); `1 <= count < 32` reuses the
 * quick-count form's own proven formulas unchanged; `count >= 32`
 * collapses the result to 0, with C/X reduced to a single-bit test on
 * the ORIGINAL value and V reduced to a simple "original value was
 * nonzero" test. All inputs (the count register and the destination
 * register) are read before any write, so `ASL.L Dn,Dn` (same
 * register in both roles) is handled correctly with no extra code.
 */
static am_status_t handle_asl_l_dn_r(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_count;
    uint8_t reg_dst;
    uint32_t count;
    uint32_t a;
    uint32_t result;
    uint32_t top_bits_mask;
    uint32_t top_bits;
    int is_carry;
    int is_overflow;

    (void)memory;

    reg_count = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst = (uint8_t)(opcode & 0x07u);

    count = cpu->d[reg_count] & 0x0000003Fu;
    a = cpu->d[reg_dst];

    if (count == 0u) {
        set_nz_flags(cpu, a);
        cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
        cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
        return AM_OK;
    }

    if (count < 32u) {
        result = a << count;
        is_carry = ((a >> (32u - count)) & 0x01u) != 0u;
        top_bits_mask = 0xFFFFFFFFu << (32u - (count + 1u));
        top_bits = a & top_bits_mask;
        is_overflow = !(top_bits == 0u || top_bits == top_bits_mask);
    } else {
        result = 0u;
        is_carry = (count == 32u) && ((a & 0x01u) != 0u);
        is_overflow = (a != 0u);
    }

    cpu->d[reg_dst] = result;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
    return AM_OK;
}

/*
 * ASR Dx,Dy handler (register-count form) (Motorola MC68000 Family
 * Programmer's Reference Manual): R0249, mirrors handle_asl_l_dn_r's
 * own shape, re-derived from Musashi's own `asr,32,r` handler. V is
 * ALWAYS CLEAR in every branch (arithmetic right shift can never
 * overflow). For `count >= 32`, the result collapses to either
 * `0xFFFFFFFF` (original value negative - the sign bit has propagated
 * all the way through) or `0` (original value non-negative), with
 * C/X taking that same sign bit's own value in both cases.
 */
static am_status_t handle_asr_l_dn_r(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_count;
    uint8_t reg_dst;
    uint32_t count;
    uint32_t a;
    uint32_t result;
    int is_negative;
    int is_carry;

    (void)memory;

    reg_count = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst = (uint8_t)(opcode & 0x07u);

    count = cpu->d[reg_count] & 0x0000003Fu;
    a = cpu->d[reg_dst];
    is_negative = (a & 0x80000000u) != 0u;

    if (count == 0u) {
        set_nz_flags(cpu, a);
        cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
        cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
        return AM_OK;
    }

    if (count < 32u) {
        result = a >> count;
        if (is_negative) {
            result |= 0xFFFFFFFFu << (32u - count);
        }
        is_carry = ((a >> (count - 1u)) & 0x01u) != 0u;
    } else if (is_negative) {
        result = 0xFFFFFFFFu;
        is_carry = 1;
    } else {
        result = 0u;
        is_carry = 0;
    }

    cpu->d[reg_dst] = result;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
    return AM_OK;
}

/*
 * LSL Dx,Dy handler (register-count form) (Motorola MC68000 Family
 * Programmer's Reference Manual): R0250, mirrors
 * handle_asl_l_dn_r's own three-way branch shape (re-confirmed, not
 * assumed, against Musashi's own `lsl,32,r` handler), except `V` is
 * ALWAYS CLEAR in every branch - LSL never performs ASL's own
 * "top bits identical" overflow check at all.
 */
static am_status_t handle_lsl_l_dn_r(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_count;
    uint8_t reg_dst;
    uint32_t count;
    uint32_t a;
    uint32_t result;
    int is_carry;

    (void)memory;

    reg_count = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst = (uint8_t)(opcode & 0x07u);

    count = cpu->d[reg_count] & 0x0000003Fu;
    a = cpu->d[reg_dst];

    if (count == 0u) {
        set_nz_flags(cpu, a);
        cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
        cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
        return AM_OK;
    }

    if (count < 32u) {
        result = a << count;
        is_carry = ((a >> (32u - count)) & 0x01u) != 0u;
    } else {
        result = 0u;
        is_carry = (count == 32u) && ((a & 0x01u) != 0u);
    }

    cpu->d[reg_dst] = result;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
    return AM_OK;
}

/*
 * LSR Dx,Dy handler (register-count form) (Motorola MC68000 Family
 * Programmer's Reference Manual): R0250, mirrors
 * handle_lsl_l_dn_r's own shape, re-derived from Musashi's own
 * `lsr,32,r` handler. `V` is ALWAYS CLEAR. Every nonzero-count branch
 * produces a plain UNSIGNED right shift with ZERO fill, so `N` is
 * ALWAYS CLEAR whenever `count != 0` (re-confirmed via
 * `set_nz_flags` naturally yielding N=0 for any zero-filled-from-the-
 * top result, not a separate special case in this handler's own code).
 * For `count >= 32`, `C`/`X` read bit 31 (not bit 0, unlike LSL) of
 * the ORIGINAL value only when `count == 32` EXACTLY.
 */
static am_status_t handle_lsr_l_dn_r(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_count;
    uint8_t reg_dst;
    uint32_t count;
    uint32_t a;
    uint32_t result;
    int is_carry;

    (void)memory;

    reg_count = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst = (uint8_t)(opcode & 0x07u);

    count = cpu->d[reg_count] & 0x0000003Fu;
    a = cpu->d[reg_dst];

    if (count == 0u) {
        set_nz_flags(cpu, a);
        cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
        cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
        return AM_OK;
    }

    if (count < 32u) {
        result = a >> count;
        is_carry = ((a >> (count - 1u)) & 0x01u) != 0u;
    } else {
        result = 0u;
        is_carry = (count == 32u) && ((a & 0x80000000u) != 0u);
    }

    cpu->d[reg_dst] = result;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
    return AM_OK;
}

/*
 * ROL Dx,Dy handler (register-count form) (Motorola MC68000 Family
 * Programmer's Reference Manual): R0251, re-derived from Musashi's
 * own `rol,32,r` handler. Only a TWO-way branch: `orig_shift == 0` is
 * a true no-op (C cleared, X untouched); any other `orig_shift`
 * rotates by `orig_shift & 0x1F` (periodicity means a full multiple
 * of 32 collapses to a value no-op, but C is still FRESHLY
 * RECOMPUTED from a single bit of the ORIGINAL value in that case,
 * unlike the true no-op branch). X is NOT TOUCHED AT ALL, in either
 * branch.
 */
static am_status_t handle_rol_l_dn_r(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_count;
    uint8_t reg_dst;
    uint32_t orig_shift;
    uint32_t effective_shift;
    uint32_t a;
    uint32_t result;
    int is_carry;

    (void)memory;

    reg_count = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst = (uint8_t)(opcode & 0x07u);

    orig_shift = cpu->d[reg_count] & 0x0000003Fu;
    a = cpu->d[reg_dst];

    if (orig_shift == 0u) {
        set_nz_flags(cpu, a);
        cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
        cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
        return AM_OK;
    }

    effective_shift = orig_shift & 0x0000001Fu;
    if (effective_shift == 0u) {
        result = a;
        is_carry = (a & 0x01u) != 0u;
    } else {
        result = (a << effective_shift) | (a >> (32u - effective_shift));
        is_carry = ((a >> (32u - effective_shift)) & 0x01u) != 0u;
    }

    cpu->d[reg_dst] = result;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_carry) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
    return AM_OK;
}

/*
 * ROR Dx,Dy handler (register-count form) (Motorola MC68000 Family
 * Programmer's Reference Manual): R0251, mirrors handle_rol_l_dn_r's
 * own shape, re-derived from Musashi's own `ror,32,r` handler. At
 * `effective_shift == 0` (a full-multiple-of-32 rotation), C is read
 * from bit 31 of the ORIGINAL value (not bit 0, unlike ROL).
 */
static am_status_t handle_ror_l_dn_r(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_count;
    uint8_t reg_dst;
    uint32_t orig_shift;
    uint32_t effective_shift;
    uint32_t a;
    uint32_t result;
    int is_carry;

    (void)memory;

    reg_count = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst = (uint8_t)(opcode & 0x07u);

    orig_shift = cpu->d[reg_count] & 0x0000003Fu;
    a = cpu->d[reg_dst];

    if (orig_shift == 0u) {
        set_nz_flags(cpu, a);
        cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
        cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
        return AM_OK;
    }

    effective_shift = orig_shift & 0x0000001Fu;
    if (effective_shift == 0u) {
        result = a;
        is_carry = (a & 0x80000000u) != 0u;
    } else {
        result = (a >> effective_shift) | (a << (32u - effective_shift));
        is_carry = ((a >> (effective_shift - 1u)) & 0x01u) != 0u;
    }

    cpu->d[reg_dst] = result;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_carry) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
    return AM_OK;
}

/*
 * ROXL Dx,Dy handler (register-count form) (Motorola MC68000 Family
 * Programmer's Reference Manual): R0252, re-derived from Musashi's
 * own `roxl,32,r` handler (non-64-bit fallback branch). The rotation
 * is 33-bit (32 data bits plus X), so its own period is 33:
 * `effective_shift = orig_shift % 33`. When `effective_shift == 0`
 * (which happens for BOTH `orig_shift == 0` and `orig_shift == 33`,
 * unlike ROL/ROR where those two cases diverged), the destination is
 * unchanged and C simply mirrors X's own current value. Otherwise the
 * same "old X rotates in, new C/X set together from the bit rotated
 * out" mechanic the quick-count form's own R0248 established applies,
 * generalized to any effective_shift of 1-32.
 */
static am_status_t handle_roxl_l_dn_r(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_count;
    uint8_t reg_dst;
    uint32_t orig_shift;
    uint32_t shift;
    uint32_t a;
    uint32_t old_x;
    uint32_t lower_value;
    uint32_t result;
    int new_x;

    (void)memory;

    reg_count = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst = (uint8_t)(opcode & 0x07u);

    orig_shift = cpu->d[reg_count] & 0x0000003Fu;
    shift = orig_shift % 33u;
    a = cpu->d[reg_dst];
    old_x = ((cpu->sr & AM_CPU_SR_X) != 0u) ? 1u : 0u;

    if (shift == 0u) {
        set_nz_flags(cpu, a);
        cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
        if (old_x != 0u) {
            cpu->sr |= AM_CPU_SR_C;
        }
        cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
        return AM_OK;
    }

    lower_value = (old_x << (shift - 1u)) | ((a >> (32u - shift)) >> 1u);
    result = (shift == 32u) ? lower_value : ((a << shift) | lower_value);
    new_x = ((a >> (32u - shift)) & 0x01u) != 0u;

    cpu->d[reg_dst] = result;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (new_x) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
    return AM_OK;
}

/*
 * ROXR Dx,Dy handler (register-count form) (Motorola MC68000 Family
 * Programmer's Reference Manual): R0252, mirrors handle_roxl_l_dn_r's
 * own shape, re-derived from Musashi's own `roxr,32,r` handler.
 */
static am_status_t handle_roxr_l_dn_r(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_count;
    uint8_t reg_dst;
    uint32_t orig_shift;
    uint32_t shift;
    uint32_t a;
    uint32_t old_x;
    uint32_t upper_mask;
    uint32_t upper_value;
    uint32_t result;
    int new_x;

    (void)memory;

    reg_count = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst = (uint8_t)(opcode & 0x07u);

    orig_shift = cpu->d[reg_count] & 0x0000003Fu;
    shift = orig_shift % 33u;
    a = cpu->d[reg_dst];
    old_x = ((cpu->sr & AM_CPU_SR_X) != 0u) ? 1u : 0u;

    if (shift == 0u) {
        set_nz_flags(cpu, a);
        cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
        if (old_x != 0u) {
            cpu->sr |= AM_CPU_SR_C;
        }
        cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
        return AM_OK;
    }

    upper_mask = (shift == 32u) ? 0xFFFFFFFFu : ((1u << (shift - 1u)) - 1u);
    upper_value = ((a & upper_mask) << 1) | old_x;
    result = (shift == 32u) ? upper_value : ((a >> shift) | (upper_value << (32u - shift)));
    new_x = ((a >> (shift - 1u)) & 0x01u) != 0u;

    cpu->d[reg_dst] = result;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (new_x) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
    return AM_OK;
}

/*
 * ASL/ASR/LSL/LSR/ROL/ROR/ROXL/ROXR .B/.W #<data>,Dn handlers
 * (Motorola MC68000 Family Programmer's Reference Manual): R0258, the
 * quick-count form's own byte/word "second wave". See the doc
 * comment above AM_CPU_OPCODE_ASL_B_DN_MASK for the full derivation,
 * including the ASL.B-specific width==data==8 boundary.
 */

static am_status_t handle_asl_b_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t data;
    uint32_t a;
    uint32_t result;
    int is_carry;
    int is_overflow;

    (void)memory;

    reg_dst = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    a = cpu->d[reg_dst] & 0x000000FFu;
    result = (a << data) & 0x000000FFu;

    is_carry = ((a >> (8u - data)) & 0x01u) != 0u;

    if (data < 8u) {
        uint32_t top_bits_mask = (0xFFu << (8u - (data + 1u))) & 0xFFu;
        uint32_t top_bits = a & top_bits_mask;
        is_overflow = !(top_bits == 0u || top_bits == top_bits_mask);
    } else {
        /* data == 8: Musashi's own asl,8,s,. carries an explicit
         * `shift < 8` guard here - overflow is set whenever the
         * ORIGINAL value is nonzero at all, matching that guard. */
        is_overflow = (a != 0u);
    }

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | result;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; the quick-immediate-count form has no extension word */
    return AM_OK;
}

static am_status_t handle_asl_w_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t data;
    uint32_t a;
    uint32_t result;
    uint32_t top_bits_mask;
    uint32_t top_bits;
    int is_carry;
    int is_overflow;

    (void)memory;

    reg_dst = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    a = cpu->d[reg_dst] & 0x0000FFFFu;
    result = (a << data) & 0x0000FFFFu;

    is_carry = ((a >> (16u - data)) & 0x01u) != 0u;
    top_bits_mask = (0xFFFFu << (16u - (data + 1u))) & 0xFFFFu;
    top_bits = a & top_bits_mask;
    is_overflow = !(top_bits == 0u || top_bits == top_bits_mask);

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | result;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; the quick-immediate-count form has no extension word */
    return AM_OK;
}

static am_status_t handle_asr_b_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t data;
    uint32_t a;
    uint32_t result;
    int is_negative;
    int is_carry;

    (void)memory;

    reg_dst = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    a = cpu->d[reg_dst] & 0x000000FFu;
    is_negative = (a & 0x00000080u) != 0u;
    result = a >> data;
    if (is_negative) {
        result |= (0xFFu << (8u - data)) & 0xFFu;
    }

    is_carry = ((a >> (data - 1u)) & 0x01u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | (result & 0xFFu);

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; the quick-immediate-count form has no extension word */
    return AM_OK;
}

static am_status_t handle_asr_w_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t data;
    uint32_t a;
    uint32_t result;
    int is_negative;
    int is_carry;

    (void)memory;

    reg_dst = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    a = cpu->d[reg_dst] & 0x0000FFFFu;
    is_negative = (a & 0x00008000u) != 0u;
    result = a >> data;
    if (is_negative) {
        result |= (0xFFFFu << (16u - data)) & 0xFFFFu;
    }

    is_carry = ((a >> (data - 1u)) & 0x01u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | (result & 0xFFFFu);

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; the quick-immediate-count form has no extension word */
    return AM_OK;
}

static am_status_t handle_lsl_b_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t data;
    uint32_t a;
    uint32_t result;
    int is_carry;

    (void)memory;

    reg_dst = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    a = cpu->d[reg_dst] & 0x000000FFu;
    result = (a << data) & 0x000000FFu;

    is_carry = ((a >> (8u - data)) & 0x01u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | result;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; the quick-immediate-count form has no extension word */
    return AM_OK;
}

static am_status_t handle_lsl_w_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t data;
    uint32_t a;
    uint32_t result;
    int is_carry;

    (void)memory;

    reg_dst = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    a = cpu->d[reg_dst] & 0x0000FFFFu;
    result = (a << data) & 0x0000FFFFu;

    is_carry = ((a >> (16u - data)) & 0x01u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | result;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; the quick-immediate-count form has no extension word */
    return AM_OK;
}

static am_status_t handle_lsr_b_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t data;
    uint32_t a;
    uint32_t result;
    int is_carry;

    (void)memory;

    reg_dst = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    a = cpu->d[reg_dst] & 0x000000FFu;
    result = a >> data;

    is_carry = ((a >> (data - 1u)) & 0x01u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | (result & 0xFFu);

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; the quick-immediate-count form has no extension word */
    return AM_OK;
}

static am_status_t handle_lsr_w_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t data;
    uint32_t a;
    uint32_t result;
    int is_carry;

    (void)memory;

    reg_dst = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    a = cpu->d[reg_dst] & 0x0000FFFFu;
    result = a >> data;

    is_carry = ((a >> (data - 1u)) & 0x01u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | (result & 0xFFFFu);

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; the quick-immediate-count form has no extension word */
    return AM_OK;
}

static am_status_t handle_rol_b_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t data;
    uint32_t a;
    uint32_t result;
    int is_carry;

    (void)memory;

    reg_dst = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    a = cpu->d[reg_dst] & 0x000000FFu;
    result = ((a << data) | (a >> (8u - data))) & 0x000000FFu;

    is_carry = ((a >> (8u - data)) & 0x01u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | result;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C)); /* X deliberately left untouched */
    if (is_carry) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 2u; /* opcode word only; the quick-immediate-count form has no extension word */
    return AM_OK;
}

static am_status_t handle_rol_w_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t data;
    uint32_t a;
    uint32_t result;
    int is_carry;

    (void)memory;

    reg_dst = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    a = cpu->d[reg_dst] & 0x0000FFFFu;
    result = ((a << data) | (a >> (16u - data))) & 0x0000FFFFu;

    is_carry = ((a >> (16u - data)) & 0x01u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | result;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C)); /* X deliberately left untouched */
    if (is_carry) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 2u; /* opcode word only; the quick-immediate-count form has no extension word */
    return AM_OK;
}

static am_status_t handle_ror_b_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t data;
    uint32_t a;
    uint32_t result;
    int is_carry;

    (void)memory;

    reg_dst = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    a = cpu->d[reg_dst] & 0x000000FFu;
    result = ((a >> data) | (a << (8u - data))) & 0x000000FFu;

    is_carry = ((a >> (data - 1u)) & 0x01u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | result;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C)); /* X deliberately left untouched */
    if (is_carry) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 2u; /* opcode word only; the quick-immediate-count form has no extension word */
    return AM_OK;
}

static am_status_t handle_ror_w_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t data;
    uint32_t a;
    uint32_t result;
    int is_carry;

    (void)memory;

    reg_dst = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    a = cpu->d[reg_dst] & 0x0000FFFFu;
    result = ((a >> data) | (a << (16u - data))) & 0x0000FFFFu;

    is_carry = ((a >> (data - 1u)) & 0x01u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | result;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C)); /* X deliberately left untouched */
    if (is_carry) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 2u; /* opcode word only; the quick-immediate-count form has no extension word */
    return AM_OK;
}

static am_status_t handle_roxl_b_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t data;
    uint32_t a;
    uint32_t old_x;
    uint32_t lower_value;
    uint32_t result;
    int is_carry;

    (void)memory;

    reg_dst = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    a = cpu->d[reg_dst] & 0x000000FFu;
    old_x = ((cpu->sr & AM_CPU_SR_X) != 0u) ? 1u : 0u;

    lower_value = (old_x << (data - 1u)) | ((a >> (8u - data)) >> 1u);
    result = ((a << data) | lower_value) & 0x000000FFu;

    is_carry = ((a >> (8u - data)) & 0x01u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | result;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; the quick-immediate-count form has no extension word */
    return AM_OK;
}

static am_status_t handle_roxl_w_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t data;
    uint32_t a;
    uint32_t old_x;
    uint32_t lower_value;
    uint32_t result;
    int is_carry;

    (void)memory;

    reg_dst = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    a = cpu->d[reg_dst] & 0x0000FFFFu;
    old_x = ((cpu->sr & AM_CPU_SR_X) != 0u) ? 1u : 0u;

    lower_value = (old_x << (data - 1u)) | ((a >> (16u - data)) >> 1u);
    result = ((a << data) | lower_value) & 0x0000FFFFu;

    is_carry = ((a >> (16u - data)) & 0x01u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | result;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; the quick-immediate-count form has no extension word */
    return AM_OK;
}

static am_status_t handle_roxr_b_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t data;
    uint32_t a;
    uint32_t old_x;
    uint32_t upper_value;
    uint32_t result;
    int is_carry;

    (void)memory;

    reg_dst = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    a = cpu->d[reg_dst] & 0x000000FFu;
    old_x = ((cpu->sr & AM_CPU_SR_X) != 0u) ? 1u : 0u;

    upper_value = ((a & ((1u << (data - 1u)) - 1u)) << 1) | old_x;
    result = ((a >> data) | (upper_value << (8u - data))) & 0x000000FFu;

    is_carry = ((a >> (data - 1u)) & 0x01u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | result;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; the quick-immediate-count form has no extension word */
    return AM_OK;
}

static am_status_t handle_roxr_w_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t data;
    uint32_t a;
    uint32_t old_x;
    uint32_t upper_value;
    uint32_t result;
    int is_carry;

    (void)memory;

    reg_dst = (uint8_t)(opcode & 0x07u);
    data = (uint32_t)((((opcode >> 9) - 1u) & 0x07u) + 1u);

    a = cpu->d[reg_dst] & 0x0000FFFFu;
    old_x = ((cpu->sr & AM_CPU_SR_X) != 0u) ? 1u : 0u;

    upper_value = ((a & ((1u << (data - 1u)) - 1u)) << 1) | old_x;
    result = ((a >> data) | (upper_value << (16u - data))) & 0x0000FFFFu;

    is_carry = ((a >> (data - 1u)) & 0x01u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | result;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; the quick-immediate-count form has no extension word */
    return AM_OK;
}

/*
 * ASL/ASR/LSL/LSR/ROL/ROR/ROXL/ROXR .B/.W Dx,Dy handlers (Motorola
 * MC68000 Family Programmer's Reference Manual): R0259, the
 * register-count form's own byte/word "second wave". See the doc
 * comment above AM_CPU_OPCODE_ASL_B_DN_R_MASK for the full
 * derivation, including every mnemonic's own width-boundary shape.
 */

static am_status_t handle_asl_b_dn_r(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_count;
    uint8_t reg_dst;
    uint32_t count;
    uint32_t a;
    uint32_t result;
    uint32_t top_bits_mask;
    uint32_t top_bits;
    int is_carry;
    int is_overflow;

    (void)memory;

    reg_count = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst = (uint8_t)(opcode & 0x07u);

    count = cpu->d[reg_count] & 0x0000003Fu;
    a = cpu->d[reg_dst] & 0x000000FFu;

    if (count == 0u) {
        set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)a);
        cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
        cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
        return AM_OK;
    }

    if (count < 8u) {
        result = (a << count) & 0x000000FFu;
        is_carry = ((a >> (8u - count)) & 0x01u) != 0u;
        top_bits_mask = (0xFFu << (8u - (count + 1u))) & 0xFFu;
        top_bits = a & top_bits_mask;
        is_overflow = !(top_bits == 0u || top_bits == top_bits_mask);
    } else {
        result = 0u;
        is_carry = (count == 8u) && ((a & 0x01u) != 0u);
        is_overflow = (a != 0u);
    }

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | result;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
    return AM_OK;
}

static am_status_t handle_asl_w_dn_r(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_count;
    uint8_t reg_dst;
    uint32_t count;
    uint32_t a;
    uint32_t result;
    uint32_t top_bits_mask;
    uint32_t top_bits;
    int is_carry;
    int is_overflow;

    (void)memory;

    reg_count = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst = (uint8_t)(opcode & 0x07u);

    count = cpu->d[reg_count] & 0x0000003Fu;
    a = cpu->d[reg_dst] & 0x0000FFFFu;

    if (count == 0u) {
        set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)a);
        cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
        cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
        return AM_OK;
    }

    if (count < 16u) {
        result = (a << count) & 0x0000FFFFu;
        is_carry = ((a >> (16u - count)) & 0x01u) != 0u;
        top_bits_mask = (0xFFFFu << (16u - (count + 1u))) & 0xFFFFu;
        top_bits = a & top_bits_mask;
        is_overflow = !(top_bits == 0u || top_bits == top_bits_mask);
    } else {
        result = 0u;
        is_carry = (count == 16u) && ((a & 0x01u) != 0u);
        is_overflow = (a != 0u);
    }

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | result;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
    return AM_OK;
}

static am_status_t handle_asr_b_dn_r(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_count;
    uint8_t reg_dst;
    uint32_t count;
    uint32_t a;
    uint32_t result;
    int is_negative;
    int is_carry;

    (void)memory;

    reg_count = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst = (uint8_t)(opcode & 0x07u);

    count = cpu->d[reg_count] & 0x0000003Fu;
    a = cpu->d[reg_dst] & 0x000000FFu;
    is_negative = (a & 0x00000080u) != 0u;

    if (count == 0u) {
        set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)a);
        cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
        cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
        return AM_OK;
    }

    if (count < 8u) {
        result = a >> count;
        if (is_negative) {
            result |= (0xFFu << (8u - count)) & 0xFFu;
        }
        is_carry = ((a >> (count - 1u)) & 0x01u) != 0u;
    } else if (is_negative) {
        result = 0xFFu;
        is_carry = 1;
    } else {
        result = 0u;
        is_carry = 0;
    }

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | (result & 0xFFu);

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
    return AM_OK;
}

static am_status_t handle_asr_w_dn_r(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_count;
    uint8_t reg_dst;
    uint32_t count;
    uint32_t a;
    uint32_t result;
    int is_negative;
    int is_carry;

    (void)memory;

    reg_count = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst = (uint8_t)(opcode & 0x07u);

    count = cpu->d[reg_count] & 0x0000003Fu;
    a = cpu->d[reg_dst] & 0x0000FFFFu;
    is_negative = (a & 0x00008000u) != 0u;

    if (count == 0u) {
        set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)a);
        cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
        cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
        return AM_OK;
    }

    if (count < 16u) {
        result = a >> count;
        if (is_negative) {
            result |= (0xFFFFu << (16u - count)) & 0xFFFFu;
        }
        is_carry = ((a >> (count - 1u)) & 0x01u) != 0u;
    } else if (is_negative) {
        result = 0xFFFFu;
        is_carry = 1;
    } else {
        result = 0u;
        is_carry = 0;
    }

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | (result & 0xFFFFu);

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
    return AM_OK;
}

static am_status_t handle_lsl_b_dn_r(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_count;
    uint8_t reg_dst;
    uint32_t count;
    uint32_t a;
    uint32_t result;
    int is_carry;

    (void)memory;

    reg_count = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst = (uint8_t)(opcode & 0x07u);

    count = cpu->d[reg_count] & 0x0000003Fu;
    a = cpu->d[reg_dst] & 0x000000FFu;

    if (count == 0u) {
        set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)a);
        cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
        cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
        return AM_OK;
    }

    if (count < 8u) {
        result = (a << count) & 0x000000FFu;
        is_carry = ((a >> (8u - count)) & 0x01u) != 0u;
    } else {
        result = 0u;
        is_carry = (count == 8u) && ((a & 0x01u) != 0u);
    }

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | result;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
    return AM_OK;
}

static am_status_t handle_lsl_w_dn_r(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_count;
    uint8_t reg_dst;
    uint32_t count;
    uint32_t a;
    uint32_t result;
    int is_carry;

    (void)memory;

    reg_count = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst = (uint8_t)(opcode & 0x07u);

    count = cpu->d[reg_count] & 0x0000003Fu;
    a = cpu->d[reg_dst] & 0x0000FFFFu;

    if (count == 0u) {
        set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)a);
        cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
        cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
        return AM_OK;
    }

    if (count < 16u) {
        result = (a << count) & 0x0000FFFFu;
        is_carry = ((a >> (16u - count)) & 0x01u) != 0u;
    } else {
        result = 0u;
        is_carry = (count == 16u) && ((a & 0x01u) != 0u);
    }

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | result;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
    return AM_OK;
}

static am_status_t handle_lsr_b_dn_r(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_count;
    uint8_t reg_dst;
    uint32_t count;
    uint32_t a;
    uint32_t result;
    int is_carry;

    (void)memory;

    reg_count = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst = (uint8_t)(opcode & 0x07u);

    count = cpu->d[reg_count] & 0x0000003Fu;
    a = cpu->d[reg_dst] & 0x000000FFu;

    if (count == 0u) {
        set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)a);
        cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
        cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
        return AM_OK;
    }

    if (count < 8u) {
        result = a >> count;
        is_carry = ((a >> (count - 1u)) & 0x01u) != 0u;
    } else {
        result = 0u;
        is_carry = (count == 8u) && ((a & 0x00000080u) != 0u);
    }

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | (result & 0xFFu);

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
    return AM_OK;
}

static am_status_t handle_lsr_w_dn_r(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_count;
    uint8_t reg_dst;
    uint32_t count;
    uint32_t a;
    uint32_t result;
    int is_carry;

    (void)memory;

    reg_count = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst = (uint8_t)(opcode & 0x07u);

    count = cpu->d[reg_count] & 0x0000003Fu;
    a = cpu->d[reg_dst] & 0x0000FFFFu;

    if (count == 0u) {
        set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)a);
        cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
        cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
        return AM_OK;
    }

    if (count < 16u) {
        result = a >> count;
        is_carry = ((a >> (count - 1u)) & 0x01u) != 0u;
    } else {
        result = 0u;
        is_carry = (count == 16u) && ((a & 0x00008000u) != 0u);
    }

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | (result & 0xFFFFu);

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (is_carry) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
    return AM_OK;
}

static am_status_t handle_rol_b_dn_r(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_count;
    uint8_t reg_dst;
    uint32_t orig_shift;
    uint32_t effective_shift;
    uint32_t a;
    uint32_t result;
    int is_carry;

    (void)memory;

    reg_count = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst = (uint8_t)(opcode & 0x07u);

    orig_shift = cpu->d[reg_count] & 0x0000003Fu;
    a = cpu->d[reg_dst] & 0x000000FFu;

    if (orig_shift == 0u) {
        set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)a);
        cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
        cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
        return AM_OK;
    }

    effective_shift = orig_shift & 0x00000007u;
    if (effective_shift == 0u) {
        result = a;
        is_carry = (a & 0x01u) != 0u;
    } else {
        result = ((a << effective_shift) | (a >> (8u - effective_shift))) & 0xFFu;
        is_carry = ((a >> (8u - effective_shift)) & 0x01u) != 0u;
    }

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | result;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_carry) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
    return AM_OK;
}

static am_status_t handle_rol_w_dn_r(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_count;
    uint8_t reg_dst;
    uint32_t orig_shift;
    uint32_t effective_shift;
    uint32_t a;
    uint32_t result;
    int is_carry;

    (void)memory;

    reg_count = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst = (uint8_t)(opcode & 0x07u);

    orig_shift = cpu->d[reg_count] & 0x0000003Fu;
    a = cpu->d[reg_dst] & 0x0000FFFFu;

    if (orig_shift == 0u) {
        set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)a);
        cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
        cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
        return AM_OK;
    }

    effective_shift = orig_shift & 0x0000000Fu;
    if (effective_shift == 0u) {
        result = a;
        is_carry = (a & 0x01u) != 0u;
    } else {
        result = ((a << effective_shift) | (a >> (16u - effective_shift))) & 0xFFFFu;
        is_carry = ((a >> (16u - effective_shift)) & 0x01u) != 0u;
    }

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | result;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_carry) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
    return AM_OK;
}

static am_status_t handle_ror_b_dn_r(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_count;
    uint8_t reg_dst;
    uint32_t orig_shift;
    uint32_t effective_shift;
    uint32_t a;
    uint32_t result;
    int is_carry;

    (void)memory;

    reg_count = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst = (uint8_t)(opcode & 0x07u);

    orig_shift = cpu->d[reg_count] & 0x0000003Fu;
    a = cpu->d[reg_dst] & 0x000000FFu;

    if (orig_shift == 0u) {
        set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)a);
        cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
        cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
        return AM_OK;
    }

    effective_shift = orig_shift & 0x00000007u;
    if (effective_shift == 0u) {
        result = a;
        is_carry = (a & 0x00000080u) != 0u;
    } else {
        result = ((a >> effective_shift) | (a << (8u - effective_shift))) & 0xFFu;
        is_carry = ((a >> (effective_shift - 1u)) & 0x01u) != 0u;
    }

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | result;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_carry) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
    return AM_OK;
}

static am_status_t handle_ror_w_dn_r(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_count;
    uint8_t reg_dst;
    uint32_t orig_shift;
    uint32_t effective_shift;
    uint32_t a;
    uint32_t result;
    int is_carry;

    (void)memory;

    reg_count = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst = (uint8_t)(opcode & 0x07u);

    orig_shift = cpu->d[reg_count] & 0x0000003Fu;
    a = cpu->d[reg_dst] & 0x0000FFFFu;

    if (orig_shift == 0u) {
        set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)a);
        cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
        cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
        return AM_OK;
    }

    effective_shift = orig_shift & 0x0000000Fu;
    if (effective_shift == 0u) {
        result = a;
        is_carry = (a & 0x00008000u) != 0u;
    } else {
        result = ((a >> effective_shift) | (a << (16u - effective_shift))) & 0xFFFFu;
        is_carry = ((a >> (effective_shift - 1u)) & 0x01u) != 0u;
    }

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | result;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_carry) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
    return AM_OK;
}

static am_status_t handle_roxl_b_dn_r(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_count;
    uint8_t reg_dst;
    uint32_t orig_shift;
    uint32_t shift;
    uint32_t a;
    uint32_t old_x;
    uint32_t lower_value;
    uint32_t result;
    int new_x;

    (void)memory;

    reg_count = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst = (uint8_t)(opcode & 0x07u);

    orig_shift = cpu->d[reg_count] & 0x0000003Fu;
    shift = orig_shift % 9u;
    a = cpu->d[reg_dst] & 0x000000FFu;
    old_x = ((cpu->sr & AM_CPU_SR_X) != 0u) ? 1u : 0u;

    if (shift == 0u) {
        set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)a);
        cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
        if (old_x != 0u) {
            cpu->sr |= AM_CPU_SR_C;
        }
        cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
        return AM_OK;
    }

    lower_value = (old_x << (shift - 1u)) | ((a >> (8u - shift)) >> 1u);
    result = ((a << shift) | lower_value) & 0xFFu;
    new_x = ((a >> (8u - shift)) & 0x01u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | result;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (new_x) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
    return AM_OK;
}

static am_status_t handle_roxl_w_dn_r(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_count;
    uint8_t reg_dst;
    uint32_t orig_shift;
    uint32_t shift;
    uint32_t a;
    uint32_t old_x;
    uint32_t lower_value;
    uint32_t result;
    int new_x;

    (void)memory;

    reg_count = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst = (uint8_t)(opcode & 0x07u);

    orig_shift = cpu->d[reg_count] & 0x0000003Fu;
    shift = orig_shift % 17u;
    a = cpu->d[reg_dst] & 0x0000FFFFu;
    old_x = ((cpu->sr & AM_CPU_SR_X) != 0u) ? 1u : 0u;

    if (shift == 0u) {
        set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)a);
        cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
        if (old_x != 0u) {
            cpu->sr |= AM_CPU_SR_C;
        }
        cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
        return AM_OK;
    }

    lower_value = (old_x << (shift - 1u)) | ((a >> (16u - shift)) >> 1u);
    result = ((a << shift) | lower_value) & 0xFFFFu;
    new_x = ((a >> (16u - shift)) & 0x01u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | result;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (new_x) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
    return AM_OK;
}

static am_status_t handle_roxr_b_dn_r(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_count;
    uint8_t reg_dst;
    uint32_t orig_shift;
    uint32_t shift;
    uint32_t a;
    uint32_t old_x;
    uint32_t upper_value;
    uint32_t result;
    int new_x;

    (void)memory;

    reg_count = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst = (uint8_t)(opcode & 0x07u);

    orig_shift = cpu->d[reg_count] & 0x0000003Fu;
    shift = orig_shift % 9u;
    a = cpu->d[reg_dst] & 0x000000FFu;
    old_x = ((cpu->sr & AM_CPU_SR_X) != 0u) ? 1u : 0u;

    if (shift == 0u) {
        set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)a);
        cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
        if (old_x != 0u) {
            cpu->sr |= AM_CPU_SR_C;
        }
        cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
        return AM_OK;
    }

    upper_value = ((a & ((1u << (shift - 1u)) - 1u)) << 1) | old_x;
    result = ((a >> shift) | (upper_value << (8u - shift))) & 0xFFu;
    new_x = ((a >> (shift - 1u)) & 0x01u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFFFF00u) | result;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (new_x) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
    return AM_OK;
}

static am_status_t handle_roxr_w_dn_r(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_count;
    uint8_t reg_dst;
    uint32_t orig_shift;
    uint32_t shift;
    uint32_t a;
    uint32_t old_x;
    uint32_t upper_value;
    uint32_t result;
    int new_x;

    (void)memory;

    reg_count = (uint8_t)((opcode >> 9) & 0x07u);
    reg_dst = (uint8_t)(opcode & 0x07u);

    orig_shift = cpu->d[reg_count] & 0x0000003Fu;
    shift = orig_shift % 17u;
    a = cpu->d[reg_dst] & 0x0000FFFFu;
    old_x = ((cpu->sr & AM_CPU_SR_X) != 0u) ? 1u : 0u;

    if (shift == 0u) {
        set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)a);
        cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
        if (old_x != 0u) {
            cpu->sr |= AM_CPU_SR_C;
        }
        cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
        return AM_OK;
    }

    upper_value = ((a & ((1u << (shift - 1u)) - 1u)) << 1) | old_x;
    result = ((a >> shift) | (upper_value << (16u - shift))) & 0xFFFFu;
    new_x = ((a >> (shift - 1u)) & 0x01u) != 0u;

    cpu->d[reg_dst] = (cpu->d[reg_dst] & 0xFFFF0000u) | result;

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X));
    if (new_x) {
        cpu->sr |= (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X);
    }
    cpu->pc += 2u; /* opcode word only; the register-count form has no extension word */
    return AM_OK;
}

/*
 * TST.B/.W/.L Dn handlers (Motorola MC68000 Family Programmer's
 * Reference Manual): R0260, a new mnemonic. TST reads its own
 * destination and sets N/Z from it, unconditionally clearing V/C -
 * it never writes back, unlike every other single-operand mnemonic
 * in this codebase (CLR/NOT/NEG all modify their own destination;
 * TST alone does not).
 */

static am_status_t handle_tst_b(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg;
    uint8_t value;

    (void)memory;

    reg = (uint8_t)(opcode & 0x0007u);
    value = (uint8_t)(cpu->d[reg] & 0x000000FFu);

    set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; TST.B Dn has no extension words */
    return AM_OK;
}

static am_status_t handle_tst_w(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg;
    uint16_t value;

    (void)memory;

    reg = (uint8_t)(opcode & 0x0007u);
    value = (uint16_t)(cpu->d[reg] & 0x0000FFFFu);

    set_nz_flags(cpu, (uint32_t)(int32_t)(int16_t)value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; TST.W Dn has no extension words */
    return AM_OK;
}

static am_status_t handle_tst_l(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg;
    uint32_t value;

    (void)memory;

    reg = (uint8_t)(opcode & 0x0007u);
    value = cpu->d[reg];

    set_nz_flags(cpu, value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; TST.L Dn has no extension words */
    return AM_OK;
}

/*
 * MOVEA.W/.L <ea>,An handlers (Motorola MC68000 Family Programmer's
 * Reference Manual): R0261. Each handler reuses its own MOVE sibling's
 * addressing computation verbatim (R0025-R0058), writing the result
 * into An via write_address_register (correctly resolving the A7/USP-
 * SSP alias) instead of cpu->d[reg_dst], with word-form sign-extension
 * into the full 32-bit register. No CCR flags are touched at all -
 * confirmed against Musashi's own movea handlers, which contain zero
 * FLAG_* writes.
 */

static am_status_t handle_movea_w_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint16_t value;

    (void)memory;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    value = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);
    write_address_register(cpu, reg_dst, (uint32_t)(int32_t)(int16_t)value);
    cpu->pc += 2u; /* opcode word only; MOVEA.W Dn,An has no extension words */
    return AM_OK;
}

static am_status_t handle_movea_w_an(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint16_t value;

    (void)memory;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    value = (uint16_t)(read_address_register(cpu, reg_src) & 0x0000FFFFu);
    write_address_register(cpu, reg_dst, (uint32_t)(int32_t)(int16_t)value);
    cpu->pc += 2u; /* opcode word only; MOVEA.W An,An has no extension words */
    return AM_OK;
}

static am_status_t handle_movea_w_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint32_t address;
    uint16_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_src);

    status = am_memory_read16(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change */
    }

    write_address_register(cpu, reg_dst, (uint32_t)(int32_t)(int16_t)value);
    cpu->pc += 2u; /* opcode word only; MOVEA.W (An),An has no extension words */
    return AM_OK;
}

static am_status_t handle_movea_w_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t address;
    uint16_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_src_an);

    status = am_memory_read16(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change - the address register is NOT incremented */
    }

    write_address_register(cpu, reg_src_an, address + 2u);
    write_address_register(cpu, reg_dst, (uint32_t)(int32_t)(int16_t)value);
    cpu->pc += 2u; /* opcode word only; MOVEA.W (An)+,An has no extension words */
    return AM_OK;
}

static am_status_t handle_movea_w_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t new_address;
    uint16_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_src_an) - 2u;

    status = am_memory_read16(memory, new_address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change - the address register is NOT decremented */
    }

    write_address_register(cpu, reg_src_an, new_address);
    write_address_register(cpu, reg_dst, (uint32_t)(int32_t)(int16_t)value);
    cpu->pc += 2u; /* opcode word only; MOVEA.W -(An),An has no extension words */
    return AM_OK;
}

static am_status_t handle_movea_w_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint16_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read16(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    write_address_register(cpu, reg_dst, (uint32_t)(int32_t)(int16_t)value);
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_movea_w_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint16_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read16(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    write_address_register(cpu, reg_dst, (uint32_t)(int32_t)(int16_t)value);
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

static am_status_t handle_movea_w_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint32_t address;
    uint16_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;

    status = am_memory_read16(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    write_address_register(cpu, reg_dst, (uint32_t)(int32_t)(int16_t)value);
    cpu->pc += 4u; /* opcode word + one 16-bit absolute-address extension word */
    return AM_OK;
}

static am_status_t handle_movea_w_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t address;
    uint16_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }

    status = am_memory_read16(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the address word was already read */
    }

    write_address_register(cpu, reg_dst, (uint32_t)(int32_t)(int16_t)value);
    cpu->pc += 6u; /* opcode word + four bytes forming the 32-bit absolute address */
    return AM_OK;
}

static am_status_t handle_movea_w_pcdi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint16_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read16(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    write_address_register(cpu, reg_dst, (uint32_t)(int32_t)(int16_t)value);
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_movea_w_pcix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint16_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read16(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    write_address_register(cpu, reg_dst, (uint32_t)(int32_t)(int16_t)value);
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

static am_status_t handle_movea_w_imm(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the immediate read failed */
    }

    write_address_register(cpu, reg_dst, (uint32_t)(int32_t)(int16_t)value);
    cpu->pc += 4u; /* opcode word + one 16-bit immediate extension word */
    return AM_OK;
}

static am_status_t handle_movea_l_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint32_t value;

    (void)memory;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    value = cpu->d[reg_src];
    write_address_register(cpu, reg_dst, value);
    cpu->pc += 2u; /* opcode word only; MOVEA.L Dn,An has no extension words */
    return AM_OK;
}

static am_status_t handle_movea_l_an(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint32_t value;

    (void)memory;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    value = read_address_register(cpu, reg_src);
    write_address_register(cpu, reg_dst, value);
    cpu->pc += 2u; /* opcode word only; MOVEA.L An,An has no extension words */
    return AM_OK;
}

static am_status_t handle_movea_l_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint32_t address;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_src);

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change */
    }

    write_address_register(cpu, reg_dst, value);
    cpu->pc += 2u; /* opcode word only; MOVEA.L (An),An has no extension words */
    return AM_OK;
}

static am_status_t handle_movea_l_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t address;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_src_an);

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change - the address register is NOT incremented */
    }

    write_address_register(cpu, reg_src_an, address + 4u);
    write_address_register(cpu, reg_dst, value);
    cpu->pc += 2u; /* opcode word only; MOVEA.L (An)+,An has no extension words */
    return AM_OK;
}

static am_status_t handle_movea_l_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t new_address;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_src_an) - 4u;

    status = am_memory_read32(memory, new_address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change - the address register is NOT decremented */
    }

    write_address_register(cpu, reg_src_an, new_address);
    write_address_register(cpu, reg_dst, value);
    cpu->pc += 2u; /* opcode word only; MOVEA.L -(An),An has no extension words */
    return AM_OK;
}

static am_status_t handle_movea_l_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    write_address_register(cpu, reg_dst, value);
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_movea_l_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    write_address_register(cpu, reg_dst, value);
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

static am_status_t handle_movea_l_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint32_t address;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    write_address_register(cpu, reg_dst, value);
    cpu->pc += 4u; /* opcode word + one 16-bit absolute-address extension word */
    return AM_OK;
}

static am_status_t handle_movea_l_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t address;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the address word was already read */
    }

    write_address_register(cpu, reg_dst, value);
    cpu->pc += 6u; /* opcode word + four bytes forming the 32-bit absolute address */
    return AM_OK;
}

static am_status_t handle_movea_l_pcdi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    write_address_register(cpu, reg_dst, value);
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_movea_l_pcix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    write_address_register(cpu, reg_dst, value);
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

static am_status_t handle_movea_l_imm(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the immediate read failed */
    }

    write_address_register(cpu, reg_dst, value);
    cpu->pc += 6u; /* opcode word + two 16-bit immediate extension words */
    return AM_OK;
}

/*
 * ADDA.W/.L <ea>,An and SUBA.W/.L <ea>,An handlers (Motorola MC68000
 * Family Programmer's Reference Manual): R0262. Each handler reuses
 * its own MOVEA sibling's addressing computation verbatim (R0261),
 * accumulating onto An's own EXISTING value (An +/- sign-extended
 * source for .W, An +/- source for .L) rather than overwriting it.
 * No CCR flags are touched at all - confirmed against Musashi's own
 * adda/suba handlers, which contain zero FLAG_* writes.
 */

static am_status_t handle_adda_w_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint16_t value;

    (void)memory;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    value = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);
    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) + (uint32_t)(int32_t)(int16_t)value);
    cpu->pc += 2u; /* opcode word only; ADDA.W Dn,An has no extension words */
    return AM_OK;
}

static am_status_t handle_adda_w_an(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint16_t value;

    (void)memory;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    value = (uint16_t)(read_address_register(cpu, reg_src) & 0x0000FFFFu);
    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) + (uint32_t)(int32_t)(int16_t)value);
    cpu->pc += 2u; /* opcode word only; ADDA.W An,An has no extension words */
    return AM_OK;
}

static am_status_t handle_adda_w_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint32_t address;
    uint16_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_src);

    status = am_memory_read16(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change */
    }

    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) + (uint32_t)(int32_t)(int16_t)value);
    cpu->pc += 2u; /* opcode word only; ADDA.W (An),An has no extension words */
    return AM_OK;
}

static am_status_t handle_adda_w_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t address;
    uint16_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_src_an);

    status = am_memory_read16(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change - the address register is NOT incremented */
    }

    write_address_register(cpu, reg_src_an, address + 2u);
    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) + (uint32_t)(int32_t)(int16_t)value);
    cpu->pc += 2u; /* opcode word only; ADDA.W (An)+,An has no extension words */
    return AM_OK;
}

static am_status_t handle_adda_w_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t new_address;
    uint16_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_src_an) - 2u;

    status = am_memory_read16(memory, new_address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change - the address register is NOT decremented */
    }

    write_address_register(cpu, reg_src_an, new_address);
    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) + (uint32_t)(int32_t)(int16_t)value);
    cpu->pc += 2u; /* opcode word only; ADDA.W -(An),An has no extension words */
    return AM_OK;
}

static am_status_t handle_adda_w_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint16_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read16(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) + (uint32_t)(int32_t)(int16_t)value);
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_adda_w_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint16_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read16(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) + (uint32_t)(int32_t)(int16_t)value);
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

static am_status_t handle_adda_w_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint32_t address;
    uint16_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;

    status = am_memory_read16(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) + (uint32_t)(int32_t)(int16_t)value);
    cpu->pc += 4u; /* opcode word + one 16-bit absolute-address extension word */
    return AM_OK;
}

static am_status_t handle_adda_w_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t address;
    uint16_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }

    status = am_memory_read16(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the address word was already read */
    }

    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) + (uint32_t)(int32_t)(int16_t)value);
    cpu->pc += 6u; /* opcode word + four bytes forming the 32-bit absolute address */
    return AM_OK;
}

static am_status_t handle_adda_w_pcdi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint16_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read16(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) + (uint32_t)(int32_t)(int16_t)value);
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_adda_w_pcix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint16_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read16(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) + (uint32_t)(int32_t)(int16_t)value);
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

static am_status_t handle_adda_w_imm(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the immediate read failed */
    }

    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) + (uint32_t)(int32_t)(int16_t)value);
    cpu->pc += 4u; /* opcode word + one 16-bit immediate extension word */
    return AM_OK;
}

static am_status_t handle_adda_l_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint32_t value;

    (void)memory;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    value = cpu->d[reg_src];
    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) + value);
    cpu->pc += 2u; /* opcode word only; ADDA.L Dn,An has no extension words */
    return AM_OK;
}

static am_status_t handle_adda_l_an(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint32_t value;

    (void)memory;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    value = read_address_register(cpu, reg_src);
    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) + value);
    cpu->pc += 2u; /* opcode word only; ADDA.L An,An has no extension words */
    return AM_OK;
}

static am_status_t handle_adda_l_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint32_t address;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_src);

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change */
    }

    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) + value);
    cpu->pc += 2u; /* opcode word only; ADDA.L (An),An has no extension words */
    return AM_OK;
}

static am_status_t handle_adda_l_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t address;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_src_an);

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change - the address register is NOT incremented */
    }

    write_address_register(cpu, reg_src_an, address + 4u);
    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) + value);
    cpu->pc += 2u; /* opcode word only; ADDA.L (An)+,An has no extension words */
    return AM_OK;
}

static am_status_t handle_adda_l_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t new_address;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_src_an) - 4u;

    status = am_memory_read32(memory, new_address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change - the address register is NOT decremented */
    }

    write_address_register(cpu, reg_src_an, new_address);
    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) + value);
    cpu->pc += 2u; /* opcode word only; ADDA.L -(An),An has no extension words */
    return AM_OK;
}

static am_status_t handle_adda_l_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) + value);
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_adda_l_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) + value);
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

static am_status_t handle_adda_l_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint32_t address;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) + value);
    cpu->pc += 4u; /* opcode word + one 16-bit absolute-address extension word */
    return AM_OK;
}

static am_status_t handle_adda_l_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t address;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the address word was already read */
    }

    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) + value);
    cpu->pc += 6u; /* opcode word + four bytes forming the 32-bit absolute address */
    return AM_OK;
}

static am_status_t handle_adda_l_pcdi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) + value);
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_adda_l_pcix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) + value);
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

static am_status_t handle_adda_l_imm(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the immediate read failed */
    }

    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) + value);
    cpu->pc += 6u; /* opcode word + two 16-bit immediate extension words */
    return AM_OK;
}

static am_status_t handle_suba_w_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint16_t value;

    (void)memory;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    value = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);
    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) - (uint32_t)(int32_t)(int16_t)value);
    cpu->pc += 2u; /* opcode word only; SUBA.W Dn,An has no extension words */
    return AM_OK;
}

static am_status_t handle_suba_w_an(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint16_t value;

    (void)memory;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    value = (uint16_t)(read_address_register(cpu, reg_src) & 0x0000FFFFu);
    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) - (uint32_t)(int32_t)(int16_t)value);
    cpu->pc += 2u; /* opcode word only; SUBA.W An,An has no extension words */
    return AM_OK;
}

static am_status_t handle_suba_w_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint32_t address;
    uint16_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_src);

    status = am_memory_read16(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change */
    }

    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) - (uint32_t)(int32_t)(int16_t)value);
    cpu->pc += 2u; /* opcode word only; SUBA.W (An),An has no extension words */
    return AM_OK;
}

static am_status_t handle_suba_w_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t address;
    uint16_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_src_an);

    status = am_memory_read16(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change - the address register is NOT incremented */
    }

    write_address_register(cpu, reg_src_an, address + 2u);
    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) - (uint32_t)(int32_t)(int16_t)value);
    cpu->pc += 2u; /* opcode word only; SUBA.W (An)+,An has no extension words */
    return AM_OK;
}

static am_status_t handle_suba_w_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t new_address;
    uint16_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_src_an) - 2u;

    status = am_memory_read16(memory, new_address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change - the address register is NOT decremented */
    }

    write_address_register(cpu, reg_src_an, new_address);
    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) - (uint32_t)(int32_t)(int16_t)value);
    cpu->pc += 2u; /* opcode word only; SUBA.W -(An),An has no extension words */
    return AM_OK;
}

static am_status_t handle_suba_w_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint16_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read16(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) - (uint32_t)(int32_t)(int16_t)value);
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_suba_w_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint16_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read16(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) - (uint32_t)(int32_t)(int16_t)value);
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

static am_status_t handle_suba_w_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint32_t address;
    uint16_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;

    status = am_memory_read16(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) - (uint32_t)(int32_t)(int16_t)value);
    cpu->pc += 4u; /* opcode word + one 16-bit absolute-address extension word */
    return AM_OK;
}

static am_status_t handle_suba_w_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t address;
    uint16_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }

    status = am_memory_read16(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the address word was already read */
    }

    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) - (uint32_t)(int32_t)(int16_t)value);
    cpu->pc += 6u; /* opcode word + four bytes forming the 32-bit absolute address */
    return AM_OK;
}

static am_status_t handle_suba_w_pcdi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint16_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read16(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) - (uint32_t)(int32_t)(int16_t)value);
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_suba_w_pcix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint16_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read16(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) - (uint32_t)(int32_t)(int16_t)value);
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

static am_status_t handle_suba_w_imm(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the immediate read failed */
    }

    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) - (uint32_t)(int32_t)(int16_t)value);
    cpu->pc += 4u; /* opcode word + one 16-bit immediate extension word */
    return AM_OK;
}

static am_status_t handle_suba_l_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint32_t value;

    (void)memory;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    value = cpu->d[reg_src];
    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) - value);
    cpu->pc += 2u; /* opcode word only; SUBA.L Dn,An has no extension words */
    return AM_OK;
}

static am_status_t handle_suba_l_an(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint32_t value;

    (void)memory;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    value = read_address_register(cpu, reg_src);
    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) - value);
    cpu->pc += 2u; /* opcode word only; SUBA.L An,An has no extension words */
    return AM_OK;
}

static am_status_t handle_suba_l_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint32_t address;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_src);

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change */
    }

    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) - value);
    cpu->pc += 2u; /* opcode word only; SUBA.L (An),An has no extension words */
    return AM_OK;
}

static am_status_t handle_suba_l_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t address;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_src_an);

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change - the address register is NOT incremented */
    }

    write_address_register(cpu, reg_src_an, address + 4u);
    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) - value);
    cpu->pc += 2u; /* opcode word only; SUBA.L (An)+,An has no extension words */
    return AM_OK;
}

static am_status_t handle_suba_l_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t new_address;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_src_an) - 4u;

    status = am_memory_read32(memory, new_address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change - the address register is NOT decremented */
    }

    write_address_register(cpu, reg_src_an, new_address);
    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) - value);
    cpu->pc += 2u; /* opcode word only; SUBA.L -(An),An has no extension words */
    return AM_OK;
}

static am_status_t handle_suba_l_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) - value);
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_suba_l_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) - value);
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

static am_status_t handle_suba_l_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint32_t address;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) - value);
    cpu->pc += 4u; /* opcode word + one 16-bit absolute-address extension word */
    return AM_OK;
}

static am_status_t handle_suba_l_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t address;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the address word was already read */
    }

    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) - value);
    cpu->pc += 6u; /* opcode word + four bytes forming the 32-bit absolute address */
    return AM_OK;
}

static am_status_t handle_suba_l_pcdi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) - value);
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_suba_l_pcix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) - value);
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

static am_status_t handle_suba_l_imm(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t value;
    am_status_t status;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the immediate read failed */
    }

    write_address_register(cpu, reg_dst, read_address_register(cpu, reg_dst) - value);
    cpu->pc += 6u; /* opcode word + two 16-bit immediate extension words */
    return AM_OK;
}

/*
 * CMPA.W/.L <ea>,An handlers (Motorola MC68000 Family Programmer's
 * Reference Manual): R0263. Each handler reuses its own ADDA sibling's
 * addressing/fetch computation verbatim (R0262), but instead of
 * accumulating onto An, computes `An - sign-extended-source` (.W) or
 * `An - source` (.L) purely for CCR flags - reusing handle_cmp_l_dn_dn's
 * own flag formula (R0015) verbatim. An itself is NEVER written back;
 * the difference exists only long enough to derive N/Z/V/C. X is left
 * untouched, matching every CMP handler's own convention.
 */

static am_status_t handle_cmpa_w_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint16_t value;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;

    (void)memory;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    value = (uint16_t)(cpu->d[reg_src] & 0x0000FFFFu);
    a = read_address_register(cpu, reg_dst);
    b = (uint32_t)(int32_t)(int16_t)value;
    result = a - b; /* computed for flags only - never stored */
    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 2u; /* opcode word only; CMPA.W Dn,An has no extension words */
    return AM_OK;
}

static am_status_t handle_cmpa_w_an(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint16_t value;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;

    (void)memory;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    value = (uint16_t)(read_address_register(cpu, reg_src) & 0x0000FFFFu);
    a = read_address_register(cpu, reg_dst);
    b = (uint32_t)(int32_t)(int16_t)value;
    result = a - b; /* computed for flags only - never stored */
    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 2u; /* opcode word only; CMPA.W An,An has no extension words */
    return AM_OK;
}

static am_status_t handle_cmpa_w_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint32_t address;
    uint16_t value;
    am_status_t status;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_src);

    status = am_memory_read16(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change */
    }

    a = read_address_register(cpu, reg_dst);
    b = (uint32_t)(int32_t)(int16_t)value;
    result = a - b; /* computed for flags only - never stored */
    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 2u; /* opcode word only; CMPA.W (An),An has no extension words */
    return AM_OK;
}

static am_status_t handle_cmpa_w_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t address;
    uint16_t value;
    am_status_t status;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_src_an);

    status = am_memory_read16(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change - the address register is NOT incremented */
    }

    write_address_register(cpu, reg_src_an, address + 2u);
    a = read_address_register(cpu, reg_dst);
    b = (uint32_t)(int32_t)(int16_t)value;
    result = a - b; /* computed for flags only - never stored */
    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 2u; /* opcode word only; CMPA.W (An)+,An has no extension words */
    return AM_OK;
}

static am_status_t handle_cmpa_w_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t new_address;
    uint16_t value;
    am_status_t status;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_src_an) - 2u;

    status = am_memory_read16(memory, new_address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change - the address register is NOT decremented */
    }

    write_address_register(cpu, reg_src_an, new_address);
    a = read_address_register(cpu, reg_dst);
    b = (uint32_t)(int32_t)(int16_t)value;
    result = a - b; /* computed for flags only - never stored */
    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 2u; /* opcode word only; CMPA.W -(An),An has no extension words */
    return AM_OK;
}

static am_status_t handle_cmpa_w_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint16_t value;
    am_status_t status;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read16(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = read_address_register(cpu, reg_dst);
    b = (uint32_t)(int32_t)(int16_t)value;
    result = a - b; /* computed for flags only - never stored */
    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_cmpa_w_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint16_t value;
    am_status_t status;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read16(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = read_address_register(cpu, reg_dst);
    b = (uint32_t)(int32_t)(int16_t)value;
    result = a - b; /* computed for flags only - never stored */
    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

static am_status_t handle_cmpa_w_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint32_t address;
    uint16_t value;
    am_status_t status;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;

    status = am_memory_read16(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = read_address_register(cpu, reg_dst);
    b = (uint32_t)(int32_t)(int16_t)value;
    result = a - b; /* computed for flags only - never stored */
    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 4u; /* opcode word + one 16-bit absolute-address extension word */
    return AM_OK;
}

static am_status_t handle_cmpa_w_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t address;
    uint16_t value;
    am_status_t status;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }

    status = am_memory_read16(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the address word was already read */
    }

    a = read_address_register(cpu, reg_dst);
    b = (uint32_t)(int32_t)(int16_t)value;
    result = a - b; /* computed for flags only - never stored */
    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 6u; /* opcode word + four bytes forming the 32-bit absolute address */
    return AM_OK;
}

static am_status_t handle_cmpa_w_pcdi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint16_t value;
    am_status_t status;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read16(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = read_address_register(cpu, reg_dst);
    b = (uint32_t)(int32_t)(int16_t)value;
    result = a - b; /* computed for flags only - never stored */
    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_cmpa_w_pcix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint16_t value;
    am_status_t status;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read16(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = read_address_register(cpu, reg_dst);
    b = (uint32_t)(int32_t)(int16_t)value;
    result = a - b; /* computed for flags only - never stored */
    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

static am_status_t handle_cmpa_w_imm(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t value;
    am_status_t status;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the immediate read failed */
    }

    a = read_address_register(cpu, reg_dst);
    b = (uint32_t)(int32_t)(int16_t)value;
    result = a - b; /* computed for flags only - never stored */
    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 4u; /* opcode word + one 16-bit immediate extension word */
    return AM_OK;
}

static am_status_t handle_cmpa_l_dn(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint32_t value;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;

    (void)memory;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    value = cpu->d[reg_src];
    a = read_address_register(cpu, reg_dst);
    b = value;
    result = a - b; /* computed for flags only - never stored */
    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 2u; /* opcode word only; CMPA.L Dn,An has no extension words */
    return AM_OK;
}

static am_status_t handle_cmpa_l_an(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint32_t value;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;

    (void)memory;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    value = read_address_register(cpu, reg_src);
    a = read_address_register(cpu, reg_dst);
    b = value;
    result = a - b; /* computed for flags only - never stored */
    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 2u; /* opcode word only; CMPA.L An,An has no extension words */
    return AM_OK;
}

static am_status_t handle_cmpa_l_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src;
    uint32_t address;
    uint32_t value;
    am_status_t status;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_src);

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change */
    }

    a = read_address_register(cpu, reg_dst);
    b = value;
    result = a - b; /* computed for flags only - never stored */
    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 2u; /* opcode word only; CMPA.L (An),An has no extension words */
    return AM_OK;
}

static am_status_t handle_cmpa_l_pi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t address;
    uint32_t value;
    am_status_t status;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    address = read_address_register(cpu, reg_src_an);

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change - the address register is NOT incremented */
    }

    write_address_register(cpu, reg_src_an, address + 4u);
    a = read_address_register(cpu, reg_dst);
    b = value;
    result = a - b; /* computed for flags only - never stored */
    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 2u; /* opcode word only; CMPA.L (An)+,An has no extension words */
    return AM_OK;
}

static am_status_t handle_cmpa_l_pd(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint32_t new_address;
    uint32_t value;
    am_status_t status;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    new_address = read_address_register(cpu, reg_src_an) - 4u;

    status = am_memory_read32(memory, new_address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change - the address register is NOT decremented */
    }

    write_address_register(cpu, reg_src_an, new_address);
    a = read_address_register(cpu, reg_dst);
    b = value;
    result = a - b; /* computed for flags only - never stored */
    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 2u; /* opcode word only; CMPA.L -(An),An has no extension words */
    return AM_OK;
}

static am_status_t handle_cmpa_l_di(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint32_t value;
    am_status_t status;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = read_address_register(cpu, reg_dst);
    b = value;
    result = a - b; /* computed for flags only - never stored */
    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_cmpa_l_ix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint8_t reg_src_an;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint32_t value;
    am_status_t status;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);
    reg_src_an = (uint8_t)(opcode & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = read_address_register(cpu, reg_src_an);
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = read_address_register(cpu, reg_dst);
    b = value;
    result = a - b; /* computed for flags only - never stored */
    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

static am_status_t handle_cmpa_l_aw(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint32_t address;
    uint32_t value;
    am_status_t status;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    address = (uint32_t)(int32_t)(int16_t)ext_word;

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = read_address_register(cpu, reg_dst);
    b = value;
    result = a - b; /* computed for flags only - never stored */
    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 4u; /* opcode word + one 16-bit absolute-address extension word */
    return AM_OK;
}

static am_status_t handle_cmpa_l_al(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t address;
    uint32_t value;
    am_status_t status;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &address);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the address-word read failed first */
    }

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the address word was already read */
    }

    a = read_address_register(cpu, reg_dst);
    b = value;
    result = a - b; /* computed for flags only - never stored */
    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 6u; /* opcode word + four bytes forming the 32-bit absolute address */
    return AM_OK;
}

static am_status_t handle_cmpa_l_pcdi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    int32_t displacement;
    uint32_t base;
    uint32_t address;
    uint32_t value;
    am_status_t status;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }
    displacement = (int32_t)(int16_t)ext_word;

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = read_address_register(cpu, reg_dst);
    b = value;
    result = a - b; /* computed for flags only - never stored */
    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 4u; /* opcode word + one 16-bit displacement extension word */
    return AM_OK;
}

static am_status_t handle_cmpa_l_pcix(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint16_t ext_word;
    uint8_t index_is_an;
    uint8_t index_reg;
    uint8_t index_is_long;
    int8_t disp8;
    uint32_t base;
    int32_t index_value;
    uint32_t address;
    uint32_t value;
    am_status_t status;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the extension-word read failed first */
    }

    index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
    index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
    index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
    disp8 = (int8_t)(ext_word & 0x00FFu);

    if (index_is_an != 0u) {
        index_value = (int32_t)read_address_register(cpu, index_reg);
    } else {
        index_value = (int32_t)cpu->d[index_reg];
    }
    if (index_is_long == 0u) {
        index_value = (int32_t)(int16_t)(uint16_t)index_value;
    }

    base = cpu->pc + 2u; /* PC-relative base = the address of the extension word itself */
    address = (uint32_t)((int64_t)base + (int64_t)index_value + (int64_t)disp8);

    status = am_memory_read32(memory, address, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: pc is NOT advanced even though the extension word was already read */
    }

    a = read_address_register(cpu, reg_dst);
    b = value;
    result = a - b; /* computed for flags only - never stored */
    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 4u; /* opcode word + one 16-bit brief extension word */
    return AM_OK;
}

static am_status_t handle_cmpa_l_imm(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg_dst;
    uint32_t value;
    am_status_t status;
    uint32_t a;
    uint32_t b;
    uint32_t result;
    int is_borrow;
    int is_overflow;

    reg_dst = (uint8_t)((opcode >> 9) & 0x07u);

    status = am_memory_read32(memory, cpu->pc + 2u, &value);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the immediate read failed */
    }

    a = read_address_register(cpu, reg_dst);
    b = value;
    result = a - b; /* computed for flags only - never stored */
    is_borrow = a < b;
    is_overflow = (((a ^ b) & (a ^ result)) & 0x80000000u) != 0u;

    set_nz_flags(cpu, result);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    if (is_overflow) {
        cpu->sr |= AM_CPU_SR_V;
    }
    if (is_borrow) {
        cpu->sr |= AM_CPU_SR_C;
    }
    cpu->pc += 6u; /* opcode word + two 16-bit immediate extension words */
    return AM_OK;
}

/*
 * BRA (Branch Always) handler (Motorola MC68000 Family Programmer's
 * Reference Manual): the first Program Control instruction, and the
 * first handler whose new cpu->pc is a computed branch target rather
 * than pc plus a fixed constant. base is always (opcode address) + 2,
 * regardless of which displacement form is used. If the opcode's own
 * low byte is nonzero, it IS the signed 8-bit displacement (no
 * extension word read at all). If it is exactly 0x00, a 16-bit signed
 * extension word at base is read and used as the displacement
 * instead - base itself does not shift to account for the extension
 * word's own 2 bytes, since BRA is unconditional and never falls
 * through to whatever instruction would otherwise follow it. See
 * releases/R0020_CPU_Program_Control_Bra/specs/bra_semantics.md.
 */
static am_status_t handle_bra(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t disp_byte;
    uint32_t base;
    int32_t displacement;

    disp_byte = (uint8_t)(opcode & 0x00FFu);
    base = cpu->pc + 2u;

    if (disp_byte != 0u) {
        displacement = (int32_t)(int8_t)disp_byte;
    } else {
        am_status_t status;
        uint16_t ext_word;

        status = am_memory_read16(memory, base, &ext_word);
        if (status != AM_OK) {
            return status; /* cpu->pc untouched: the read failed before any state change */
        }
        displacement = (int32_t)(int16_t)ext_word;
    }

    cpu->pc = (uint32_t)((int64_t)base + (int64_t)displacement);
    return AM_OK;
}

/*
 * Shared branch/no-branch pc computation for the fourteen real Bcc
 * conditions (Motorola MC68000 Family Programmer's Reference Manual):
 * the same base-address and displacement-form rules handle_bra
 * already established (R0020), plus the one fact BRA never needed -
 * a NOT-taken path, which must still advance pc past the FULL
 * instruction (including any extension word), never leave it at the
 * opcode's own address.
 *
 * The extension word (when disp_byte == 0) is always read, whether or
 * not the branch will end up taken - matching real hardware's own
 * unconditional instruction-word fetch: a bus fault reading that word
 * would occur regardless of the CCR condition's outcome. Its VALUE is
 * only used when condition_true.
 *
 * This is the "extract a shared helper once N>=2 callers exist" idiom
 * set_nz_flags already established (R0005), applied here to a
 * non-CCR-computation helper for the first time - deliberately NOT
 * shared with handle_bra itself (R0020's own frozen code is left
 * untouched; a few duplicated lines here are preferred over modifying
 * an already-frozen Release's handler). See
 * releases/R0021_CPU_Program_Control_Bcc/specs/bcc_semantics.md.
 */
static am_status_t resolve_conditional_branch(am_cpu_t *cpu, const am_memory_t *memory,
                                               uint16_t opcode, int condition_true)
{
    uint8_t disp_byte;
    uint32_t base;
    int32_t displacement = 0;
    int word_form;

    disp_byte = (uint8_t)(opcode & 0x00FFu);
    base = cpu->pc + 2u;
    word_form = (disp_byte == 0u);

    if (word_form) {
        am_status_t status;
        uint16_t ext_word;

        status = am_memory_read16(memory, base, &ext_word);
        if (status != AM_OK) {
            return status; /* cpu->pc untouched: the read failed before any state change */
        }
        displacement = (int32_t)(int16_t)ext_word;
    } else {
        displacement = (int32_t)(int8_t)disp_byte;
    }

    if (condition_true) {
        cpu->pc = (uint32_t)((int64_t)base + (int64_t)displacement);
    } else {
        cpu->pc = word_form ? (base + 2u) : base;
    }
    return AM_OK;
}

/*
 * The fourteen Bcc condition handlers (Motorola MC68000 Family
 * Programmer's Reference Manual). Each supplies only its own
 * one-line boolean condition test, read from the CCR bits already
 * defined (AM_CPU_SR_N/Z/V/C) - no handler branches on the opcode's
 * own condition field at runtime (ADR-0007's "no shared/branching
 * handlers" - which of these fourteen functions runs is decided
 * purely by the dispatch table's own mask/match, never by this code).
 * See releases/R0021_CPU_Program_Control_Bcc/specs/bcc_semantics.md
 * for each formula's own direct-fetch verification.
 */
static am_status_t handle_bhi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int condition_true = ((cpu->sr & AM_CPU_SR_C) == 0u) && ((cpu->sr & AM_CPU_SR_Z) == 0u);
    return resolve_conditional_branch(cpu, memory, opcode, condition_true);
}

static am_status_t handle_bls(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int condition_true = ((cpu->sr & AM_CPU_SR_C) != 0u) || ((cpu->sr & AM_CPU_SR_Z) != 0u);
    return resolve_conditional_branch(cpu, memory, opcode, condition_true);
}

static am_status_t handle_bcc(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int condition_true = ((cpu->sr & AM_CPU_SR_C) == 0u);
    return resolve_conditional_branch(cpu, memory, opcode, condition_true);
}

static am_status_t handle_bcs(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int condition_true = ((cpu->sr & AM_CPU_SR_C) != 0u);
    return resolve_conditional_branch(cpu, memory, opcode, condition_true);
}

static am_status_t handle_bne(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int condition_true = ((cpu->sr & AM_CPU_SR_Z) == 0u);
    return resolve_conditional_branch(cpu, memory, opcode, condition_true);
}

static am_status_t handle_beq(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int condition_true = ((cpu->sr & AM_CPU_SR_Z) != 0u);
    return resolve_conditional_branch(cpu, memory, opcode, condition_true);
}

static am_status_t handle_bvc(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int condition_true = ((cpu->sr & AM_CPU_SR_V) == 0u);
    return resolve_conditional_branch(cpu, memory, opcode, condition_true);
}

static am_status_t handle_bvs(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int condition_true = ((cpu->sr & AM_CPU_SR_V) != 0u);
    return resolve_conditional_branch(cpu, memory, opcode, condition_true);
}

static am_status_t handle_bpl(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int condition_true = ((cpu->sr & AM_CPU_SR_N) == 0u);
    return resolve_conditional_branch(cpu, memory, opcode, condition_true);
}

static am_status_t handle_bmi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int condition_true = ((cpu->sr & AM_CPU_SR_N) != 0u);
    return resolve_conditional_branch(cpu, memory, opcode, condition_true);
}

static am_status_t handle_bge(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int n = (cpu->sr & AM_CPU_SR_N) != 0u;
    int v = (cpu->sr & AM_CPU_SR_V) != 0u;
    int condition_true = (n == v);
    return resolve_conditional_branch(cpu, memory, opcode, condition_true);
}

static am_status_t handle_blt(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int n = (cpu->sr & AM_CPU_SR_N) != 0u;
    int v = (cpu->sr & AM_CPU_SR_V) != 0u;
    int condition_true = (n != v);
    return resolve_conditional_branch(cpu, memory, opcode, condition_true);
}

static am_status_t handle_bgt(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int n = (cpu->sr & AM_CPU_SR_N) != 0u;
    int v = (cpu->sr & AM_CPU_SR_V) != 0u;
    int z = (cpu->sr & AM_CPU_SR_Z) != 0u;
    int condition_true = (n == v) && !z;
    return resolve_conditional_branch(cpu, memory, opcode, condition_true);
}

static am_status_t handle_ble(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int n = (cpu->sr & AM_CPU_SR_N) != 0u;
    int v = (cpu->sr & AM_CPU_SR_V) != 0u;
    int z = (cpu->sr & AM_CPU_SR_Z) != 0u;
    int condition_true = z || (n != v);
    return resolve_conditional_branch(cpu, memory, opcode, condition_true);
}

/*
 * BSR (Branch to Subroutine) handler (Motorola MC68000 Family
 * Programmer's Reference Manual): reuses BRA's own PC-relative
 * mechanism (base = opcode address + 2, byte-vs-word-extension
 * displacement rule) - deliberately duplicated here rather than
 * shared with handle_bra or resolve_conditional_branch, the same
 * "prefer a few duplicated lines over coupling unrelated mnemonics'
 * futures together" judgment R0021 already applied to handle_bra
 * itself. The return address (the address of whatever instruction
 * follows this one - base for byte form, base+2 for word form,
 * identical to resolve_conditional_branch's own not-taken formula) is
 * pushed onto the CURRENT stack (A7) as a 32-bit value, A7 is
 * pre-decremented by 4 first, and pc is set to the branch target.
 *
 * The push is attempted BEFORE any cpu field is touched: if it fails
 * (out-of-range Memory access), cpu is left completely unmodified and
 * the failure status is propagated - the same non-partial-update
 * discipline every prior failure path has honored, applied here to
 * the project's first handler-initiated Memory WRITE. See
 * releases/R0022_CPU_Program_Control_Bsr_Rts/specs/bsr_rts_semantics.md.
 */
static am_status_t handle_bsr(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint8_t disp_byte;
    uint32_t base;
    uint32_t return_address;
    uint32_t branch_target;
    uint32_t old_a7;
    uint32_t new_a7;
    int32_t displacement;
    am_status_t status;

    disp_byte = (uint8_t)(opcode & 0x00FFu);
    base = cpu->pc + 2u;

    if (disp_byte != 0u) {
        displacement = (int32_t)(int8_t)disp_byte;
        return_address = base;
    } else {
        uint16_t ext_word;

        status = am_memory_read16(memory, base, &ext_word);
        if (status != AM_OK) {
            return status; /* cpu untouched: the extension-word read failed first */
        }
        displacement = (int32_t)(int16_t)ext_word;
        return_address = base + 2u;
    }
    branch_target = (uint32_t)((int64_t)base + (int64_t)displacement);

    status = am_cpu_get_a7(cpu, &old_a7);
    if (status != AM_OK) {
        return status;
    }
    new_a7 = old_a7 - 4u;

    status = am_memory_write32(memory, new_a7, return_address);
    if (status != AM_OK) {
        return status; /* cpu untouched: the push failed before any state change */
    }

    (void)am_cpu_set_a7(cpu, new_a7); /* cannot fail: cpu already validated above */
    cpu->pc = branch_target;
    return AM_OK;
}

/*
 * RTS (Return from Subroutine) handler (Motorola MC68000 Family
 * Programmer's Reference Manual): pops a 32-bit return address from
 * the current stack (A7) into pc, post-incrementing A7 by 4 -
 * undoing exactly one BSR's own pre-decrement. Fixed single-word
 * opcode (0x4E75, mask 0xFFFF, the same "exact match, no operand
 * fields" shape NOP already established, R0004) - no displacement, no
 * extension word. On a failed pop, cpu is left completely unmodified,
 * the same discipline handle_bsr's own failure path honors. See
 * releases/R0022_CPU_Program_Control_Bsr_Rts/specs/bsr_rts_semantics.md.
 */
static am_status_t handle_rts(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    uint32_t old_a7;
    uint32_t return_address;
    am_status_t status;

    (void)opcode; /* RTS has no operand fields at all */

    status = am_cpu_get_a7(cpu, &old_a7);
    if (status != AM_OK) {
        return status;
    }

    status = am_memory_read32(memory, old_a7, &return_address);
    if (status != AM_OK) {
        return status; /* cpu untouched: the pop failed before any state change */
    }

    (void)am_cpu_set_a7(cpu, old_a7 + 4u); /* cannot fail: cpu already validated above */
    cpu->pc = return_address;
    return AM_OK;
}

/*
 * Shared byte-set computation for Scc (Motorola MC68000 Family
 * Programmer's Reference Manual): sets the destination Dn's own low
 * byte to 0xFF (condition_true) or 0x00 (otherwise), preserving the
 * upper three bytes - the same masked-preserve partial-width idiom
 * MOVE.B/EXT.W established (R0007/R0009). No Memory access at all
 * (Dn-direct only, single fixed-length instruction), so unlike
 * resolve_conditional_branch this helper cannot fail. The same
 * "extract a shared non-branching helper once N>=2 callers exist"
 * idiom set_nz_flags and resolve_conditional_branch both already
 * established - each of the sixteen dispatch-table-facing handlers
 * below supplies only its own one-line condition test, per ADR-0007.
 * See releases/R0023_CPU_Program_Control_Scc/specs/scc_semantics.md.
 */
static am_status_t resolve_scc(am_cpu_t *cpu, uint16_t opcode, int condition_true)
{
    uint8_t reg;
    uint8_t byte_result;

    reg = (uint8_t)(opcode & 0x07u);
    byte_result = condition_true ? 0xFFu : 0x00u;
    cpu->d[reg] = (cpu->d[reg] & 0xFFFFFF00u) | byte_result;
    cpu->pc += 2u; /* opcode word only; Scc Dn has no extension words */
    return AM_OK;
}

static am_status_t handle_st(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    (void)memory;
    return resolve_scc(cpu, opcode, 1);
}

static am_status_t handle_sf(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    (void)memory;
    return resolve_scc(cpu, opcode, 0);
}

static am_status_t handle_shi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int condition_true = ((cpu->sr & AM_CPU_SR_C) == 0u) && ((cpu->sr & AM_CPU_SR_Z) == 0u);
    (void)memory;
    return resolve_scc(cpu, opcode, condition_true);
}

static am_status_t handle_sls(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int condition_true = ((cpu->sr & AM_CPU_SR_C) != 0u) || ((cpu->sr & AM_CPU_SR_Z) != 0u);
    (void)memory;
    return resolve_scc(cpu, opcode, condition_true);
}

static am_status_t handle_scc(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int condition_true = ((cpu->sr & AM_CPU_SR_C) == 0u);
    (void)memory;
    return resolve_scc(cpu, opcode, condition_true);
}

static am_status_t handle_scs(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int condition_true = ((cpu->sr & AM_CPU_SR_C) != 0u);
    (void)memory;
    return resolve_scc(cpu, opcode, condition_true);
}

static am_status_t handle_sne(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int condition_true = ((cpu->sr & AM_CPU_SR_Z) == 0u);
    (void)memory;
    return resolve_scc(cpu, opcode, condition_true);
}

static am_status_t handle_seq(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int condition_true = ((cpu->sr & AM_CPU_SR_Z) != 0u);
    (void)memory;
    return resolve_scc(cpu, opcode, condition_true);
}

static am_status_t handle_svc(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int condition_true = ((cpu->sr & AM_CPU_SR_V) == 0u);
    (void)memory;
    return resolve_scc(cpu, opcode, condition_true);
}

static am_status_t handle_svs(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int condition_true = ((cpu->sr & AM_CPU_SR_V) != 0u);
    (void)memory;
    return resolve_scc(cpu, opcode, condition_true);
}

static am_status_t handle_spl(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int condition_true = ((cpu->sr & AM_CPU_SR_N) == 0u);
    (void)memory;
    return resolve_scc(cpu, opcode, condition_true);
}

static am_status_t handle_smi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int condition_true = ((cpu->sr & AM_CPU_SR_N) != 0u);
    (void)memory;
    return resolve_scc(cpu, opcode, condition_true);
}

static am_status_t handle_sge(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int n = (cpu->sr & AM_CPU_SR_N) != 0u;
    int v = (cpu->sr & AM_CPU_SR_V) != 0u;
    int condition_true = (n == v);
    (void)memory;
    return resolve_scc(cpu, opcode, condition_true);
}

static am_status_t handle_slt(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int n = (cpu->sr & AM_CPU_SR_N) != 0u;
    int v = (cpu->sr & AM_CPU_SR_V) != 0u;
    int condition_true = (n != v);
    (void)memory;
    return resolve_scc(cpu, opcode, condition_true);
}

static am_status_t handle_sgt(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int n = (cpu->sr & AM_CPU_SR_N) != 0u;
    int v = (cpu->sr & AM_CPU_SR_V) != 0u;
    int z = (cpu->sr & AM_CPU_SR_Z) != 0u;
    int condition_true = (n == v) && !z;
    (void)memory;
    return resolve_scc(cpu, opcode, condition_true);
}

static am_status_t handle_sle(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int n = (cpu->sr & AM_CPU_SR_N) != 0u;
    int v = (cpu->sr & AM_CPU_SR_V) != 0u;
    int z = (cpu->sr & AM_CPU_SR_Z) != 0u;
    int condition_true = z || (n != v);
    (void)memory;
    return resolve_scc(cpu, opcode, condition_true);
}

/*
 * Shared test/decrement/branch computation for DBcc (Motorola MC68000
 * Family Programmer's Reference Manual): the extension word is always
 * read first, regardless of condition_true or the eventual decrement
 * outcome - matching real hardware's own unconditional instruction
 * fetch, the same discipline resolve_conditional_branch's own
 * word-extension form established (R0021). Only after that read
 * succeeds does this helper touch cpu->d[reg] or cpu->pc.
 *
 * If condition_true: the register is left untouched, pc advances past
 * the extension word (base+2). Otherwise: the register's own low word
 * is decremented (masked-preserve, upper word untouched) UNCONDITIONALLY
 * - even on the exiting iteration - and pc either branches (low word
 * != 0xFFFF) or falls through to base+2 (low word == 0xFFFF).
 *
 * The same "extract a shared non-branching helper once N>=2 callers
 * exist" idiom set_nz_flags, resolve_conditional_branch, and
 * resolve_scc all already established - each of the sixteen dispatch-
 * table-facing handlers below supplies only its own one-line
 * condition test, per ADR-0007. See
 * releases/R0024_CPU_Program_Control_Dbcc/specs/dbcc_semantics.md.
 */
static am_status_t resolve_dbcc(am_cpu_t *cpu, const am_memory_t *memory, uint16_t opcode, int condition_true)
{
    uint8_t reg;
    uint32_t base;
    uint16_t ext_word;
    am_status_t status;

    base = cpu->pc + 2u;

    status = am_memory_read16(memory, base, &ext_word);
    if (status != AM_OK) {
        return status; /* cpu completely untouched: the read failed before any state change */
    }

    if (condition_true) {
        cpu->pc = base + 2u;
        return AM_OK;
    }

    reg = (uint8_t)(opcode & 0x07u);
    {
        uint16_t low = (uint16_t)(cpu->d[reg] & 0x0000FFFFu);
        uint16_t new_low = (uint16_t)(low - 1u);

        cpu->d[reg] = (cpu->d[reg] & 0xFFFF0000u) | new_low;
        if (new_low != 0xFFFFu) {
            int32_t displacement = (int32_t)(int16_t)ext_word;
            cpu->pc = (uint32_t)((int64_t)base + (int64_t)displacement);
        } else {
            cpu->pc = base + 2u;
        }
    }
    return AM_OK;
}

static am_status_t handle_dbt(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    return resolve_dbcc(cpu, memory, opcode, 1);
}

static am_status_t handle_dbra(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    return resolve_dbcc(cpu, memory, opcode, 0);
}

static am_status_t handle_dbhi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int condition_true = ((cpu->sr & AM_CPU_SR_C) == 0u) && ((cpu->sr & AM_CPU_SR_Z) == 0u);
    return resolve_dbcc(cpu, memory, opcode, condition_true);
}

static am_status_t handle_dbls(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int condition_true = ((cpu->sr & AM_CPU_SR_C) != 0u) || ((cpu->sr & AM_CPU_SR_Z) != 0u);
    return resolve_dbcc(cpu, memory, opcode, condition_true);
}

static am_status_t handle_dbcc(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int condition_true = ((cpu->sr & AM_CPU_SR_C) == 0u);
    return resolve_dbcc(cpu, memory, opcode, condition_true);
}

static am_status_t handle_dbcs(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int condition_true = ((cpu->sr & AM_CPU_SR_C) != 0u);
    return resolve_dbcc(cpu, memory, opcode, condition_true);
}

static am_status_t handle_dbne(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int condition_true = ((cpu->sr & AM_CPU_SR_Z) == 0u);
    return resolve_dbcc(cpu, memory, opcode, condition_true);
}

static am_status_t handle_dbeq(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int condition_true = ((cpu->sr & AM_CPU_SR_Z) != 0u);
    return resolve_dbcc(cpu, memory, opcode, condition_true);
}

static am_status_t handle_dbvc(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int condition_true = ((cpu->sr & AM_CPU_SR_V) == 0u);
    return resolve_dbcc(cpu, memory, opcode, condition_true);
}

static am_status_t handle_dbvs(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int condition_true = ((cpu->sr & AM_CPU_SR_V) != 0u);
    return resolve_dbcc(cpu, memory, opcode, condition_true);
}

static am_status_t handle_dbpl(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int condition_true = ((cpu->sr & AM_CPU_SR_N) == 0u);
    return resolve_dbcc(cpu, memory, opcode, condition_true);
}

static am_status_t handle_dbmi(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int condition_true = ((cpu->sr & AM_CPU_SR_N) != 0u);
    return resolve_dbcc(cpu, memory, opcode, condition_true);
}

static am_status_t handle_dbge(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int n = (cpu->sr & AM_CPU_SR_N) != 0u;
    int v = (cpu->sr & AM_CPU_SR_V) != 0u;
    int condition_true = (n == v);
    return resolve_dbcc(cpu, memory, opcode, condition_true);
}

static am_status_t handle_dblt(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int n = (cpu->sr & AM_CPU_SR_N) != 0u;
    int v = (cpu->sr & AM_CPU_SR_V) != 0u;
    int condition_true = (n != v);
    return resolve_dbcc(cpu, memory, opcode, condition_true);
}

static am_status_t handle_dbgt(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int n = (cpu->sr & AM_CPU_SR_N) != 0u;
    int v = (cpu->sr & AM_CPU_SR_V) != 0u;
    int z = (cpu->sr & AM_CPU_SR_Z) != 0u;
    int condition_true = (n == v) && !z;
    return resolve_dbcc(cpu, memory, opcode, condition_true);
}

static am_status_t handle_dble(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    int n = (cpu->sr & AM_CPU_SR_N) != 0u;
    int v = (cpu->sr & AM_CPU_SR_V) != 0u;
    int z = (cpu->sr & AM_CPU_SR_Z) != 0u;
    int condition_true = z || (n != v);
    return resolve_dbcc(cpu, memory, opcode, condition_true);
}

/*
 * Opcode dispatch table (ADR-0007). Private to this file: no caller
 * outside am_cpu_execute_instruction needs to inspect it. Linearly
 * scanned - six hundred and sixty-six entries do not justify a heavier
 * mechanism (Manifest Sec 4.6); revisit only if table size or a new decode
 * dimension makes linear scan a genuine constraint.
 */
typedef am_status_t (*am_cpu_opcode_handler_t)(am_cpu_t *cpu,
                                                am_memory_t *memory,
                                                uint16_t opcode);

typedef struct am_cpu_opcode_entry {
    uint16_t mask;
    uint16_t match;
    am_cpu_opcode_handler_t handler;
} am_cpu_opcode_entry_t;

static const am_cpu_opcode_entry_t k_opcode_table[] = {
    { 0xFFFFu,                          AM_CPU_OPCODE_NOP,                 handle_nop          },
    { AM_CPU_OPCODE_MOVEQ_MASK,         AM_CPU_OPCODE_MOVEQ_MATCH,         handle_moveq        },
    { AM_CPU_OPCODE_CLR_L_MASK,         AM_CPU_OPCODE_CLR_L_MATCH,         handle_clr_l        },
    { AM_CPU_OPCODE_NOT_L_MASK,         AM_CPU_OPCODE_NOT_L_MATCH,         handle_not_l        },
    { AM_CPU_OPCODE_CLR_B_MASK,         AM_CPU_OPCODE_CLR_B_MATCH,         handle_clr_b        },
    { AM_CPU_OPCODE_CLR_W_MASK,         AM_CPU_OPCODE_CLR_W_MATCH,         handle_clr_w        },
    { AM_CPU_OPCODE_NOT_B_MASK,         AM_CPU_OPCODE_NOT_B_MATCH,         handle_not_b        },
    { AM_CPU_OPCODE_NOT_W_MASK,         AM_CPU_OPCODE_NOT_W_MATCH,         handle_not_w        },
    { AM_CPU_OPCODE_SWAP_MASK,          AM_CPU_OPCODE_SWAP_MATCH,          handle_swap         },
    { AM_CPU_OPCODE_EXT_W_MASK,         AM_CPU_OPCODE_EXT_W_MATCH,         handle_ext_w        },
    { AM_CPU_OPCODE_EXT_L_MASK,         AM_CPU_OPCODE_EXT_L_MATCH,         handle_ext_l        },
    { AM_CPU_OPCODE_MOVE_L_DN_DN_MASK,  AM_CPU_OPCODE_MOVE_L_DN_DN_MATCH,  handle_move_l_dn_dn },
    { AM_CPU_OPCODE_MOVE_B_DN_DN_MASK,  AM_CPU_OPCODE_MOVE_B_DN_DN_MATCH,  handle_move_b_dn_dn },
    { AM_CPU_OPCODE_MOVE_W_DN_DN_MASK,  AM_CPU_OPCODE_MOVE_W_DN_DN_MATCH,  handle_move_w_dn_dn },
    { AM_CPU_OPCODE_MOVE_L_AI_DN_MASK,  AM_CPU_OPCODE_MOVE_L_AI_DN_MATCH,  handle_move_l_ai_dn },
    { AM_CPU_OPCODE_MOVE_L_DN_AI_MASK,  AM_CPU_OPCODE_MOVE_L_DN_AI_MATCH,  handle_move_l_dn_ai },
    { AM_CPU_OPCODE_MOVE_B_AI_DN_MASK,  AM_CPU_OPCODE_MOVE_B_AI_DN_MATCH,  handle_move_b_ai_dn },
    { AM_CPU_OPCODE_MOVE_W_AI_DN_MASK,  AM_CPU_OPCODE_MOVE_W_AI_DN_MATCH,  handle_move_w_ai_dn },
    { AM_CPU_OPCODE_MOVE_B_DN_AI_MASK,  AM_CPU_OPCODE_MOVE_B_DN_AI_MATCH,  handle_move_b_dn_ai },
    { AM_CPU_OPCODE_MOVE_W_DN_AI_MASK,  AM_CPU_OPCODE_MOVE_W_DN_AI_MATCH,  handle_move_w_dn_ai },
    { AM_CPU_OPCODE_MOVE_L_PI_DN_MASK,  AM_CPU_OPCODE_MOVE_L_PI_DN_MATCH,  handle_move_l_pi_dn },
    { AM_CPU_OPCODE_MOVE_L_DN_PI_MASK,  AM_CPU_OPCODE_MOVE_L_DN_PI_MATCH,  handle_move_l_dn_pi },
    { AM_CPU_OPCODE_MOVE_B_PI_DN_MASK,  AM_CPU_OPCODE_MOVE_B_PI_DN_MATCH,  handle_move_b_pi_dn },
    { AM_CPU_OPCODE_MOVE_W_PI_DN_MASK,  AM_CPU_OPCODE_MOVE_W_PI_DN_MATCH,  handle_move_w_pi_dn },
    { AM_CPU_OPCODE_MOVE_B_DN_PI_MASK,  AM_CPU_OPCODE_MOVE_B_DN_PI_MATCH,  handle_move_b_dn_pi },
    { AM_CPU_OPCODE_MOVE_W_DN_PI_MASK,  AM_CPU_OPCODE_MOVE_W_DN_PI_MATCH,  handle_move_w_dn_pi },
    { AM_CPU_OPCODE_MOVE_L_PD_DN_MASK,  AM_CPU_OPCODE_MOVE_L_PD_DN_MATCH,  handle_move_l_pd_dn },
    { AM_CPU_OPCODE_MOVE_L_DN_PD_MASK,  AM_CPU_OPCODE_MOVE_L_DN_PD_MATCH,  handle_move_l_dn_pd },
    { AM_CPU_OPCODE_MOVE_B_PD_DN_MASK,  AM_CPU_OPCODE_MOVE_B_PD_DN_MATCH,  handle_move_b_pd_dn },
    { AM_CPU_OPCODE_MOVE_W_PD_DN_MASK,  AM_CPU_OPCODE_MOVE_W_PD_DN_MATCH,  handle_move_w_pd_dn },
    { AM_CPU_OPCODE_MOVE_B_DN_PD_MASK,  AM_CPU_OPCODE_MOVE_B_DN_PD_MATCH,  handle_move_b_dn_pd },
    { AM_CPU_OPCODE_MOVE_W_DN_PD_MASK,  AM_CPU_OPCODE_MOVE_W_DN_PD_MATCH,  handle_move_w_dn_pd },
    { AM_CPU_OPCODE_MOVE_L_DI_DN_MASK,  AM_CPU_OPCODE_MOVE_L_DI_DN_MATCH,  handle_move_l_di_dn },
    { AM_CPU_OPCODE_MOVE_L_DN_DI_MASK,  AM_CPU_OPCODE_MOVE_L_DN_DI_MATCH,  handle_move_l_dn_di },
    { AM_CPU_OPCODE_MOVE_B_DI_DN_MASK,  AM_CPU_OPCODE_MOVE_B_DI_DN_MATCH,  handle_move_b_di_dn },
    { AM_CPU_OPCODE_MOVE_W_DI_DN_MASK,  AM_CPU_OPCODE_MOVE_W_DI_DN_MATCH,  handle_move_w_di_dn },
    { AM_CPU_OPCODE_MOVE_B_DN_DI_MASK,  AM_CPU_OPCODE_MOVE_B_DN_DI_MATCH,  handle_move_b_dn_di },
    { AM_CPU_OPCODE_MOVE_W_DN_DI_MASK,  AM_CPU_OPCODE_MOVE_W_DN_DI_MATCH,  handle_move_w_dn_di },
    { AM_CPU_OPCODE_MOVE_L_IX_DN_MASK,  AM_CPU_OPCODE_MOVE_L_IX_DN_MATCH,  handle_move_l_ix_dn },
    { AM_CPU_OPCODE_MOVE_L_DN_IX_MASK,  AM_CPU_OPCODE_MOVE_L_DN_IX_MATCH,  handle_move_l_dn_ix },
    { AM_CPU_OPCODE_MOVE_B_IX_DN_MASK,  AM_CPU_OPCODE_MOVE_B_IX_DN_MATCH,  handle_move_b_ix_dn },
    { AM_CPU_OPCODE_MOVE_W_IX_DN_MASK,  AM_CPU_OPCODE_MOVE_W_IX_DN_MATCH,  handle_move_w_ix_dn },
    { AM_CPU_OPCODE_MOVE_B_DN_IX_MASK,  AM_CPU_OPCODE_MOVE_B_DN_IX_MATCH,  handle_move_b_dn_ix },
    { AM_CPU_OPCODE_MOVE_W_DN_IX_MASK,  AM_CPU_OPCODE_MOVE_W_DN_IX_MATCH,  handle_move_w_dn_ix },
    { AM_CPU_OPCODE_MOVE_L_AW_DN_MASK,  AM_CPU_OPCODE_MOVE_L_AW_DN_MATCH,  handle_move_l_aw_dn },
    { AM_CPU_OPCODE_MOVE_L_DN_AW_MASK,  AM_CPU_OPCODE_MOVE_L_DN_AW_MATCH,  handle_move_l_dn_aw },
    { AM_CPU_OPCODE_MOVE_B_AW_DN_MASK,  AM_CPU_OPCODE_MOVE_B_AW_DN_MATCH,  handle_move_b_aw_dn },
    { AM_CPU_OPCODE_MOVE_W_AW_DN_MASK,  AM_CPU_OPCODE_MOVE_W_AW_DN_MATCH,  handle_move_w_aw_dn },
    { AM_CPU_OPCODE_MOVE_B_DN_AW_MASK,  AM_CPU_OPCODE_MOVE_B_DN_AW_MATCH,  handle_move_b_dn_aw },
    { AM_CPU_OPCODE_MOVE_W_DN_AW_MASK,  AM_CPU_OPCODE_MOVE_W_DN_AW_MATCH,  handle_move_w_dn_aw },
    { AM_CPU_OPCODE_MOVE_L_AL_DN_MASK,  AM_CPU_OPCODE_MOVE_L_AL_DN_MATCH,  handle_move_l_al_dn },
    { AM_CPU_OPCODE_MOVE_L_DN_AL_MASK,  AM_CPU_OPCODE_MOVE_L_DN_AL_MATCH,  handle_move_l_dn_al },
    { AM_CPU_OPCODE_MOVE_B_AL_DN_MASK,  AM_CPU_OPCODE_MOVE_B_AL_DN_MATCH,  handle_move_b_al_dn },
    { AM_CPU_OPCODE_MOVE_W_AL_DN_MASK,  AM_CPU_OPCODE_MOVE_W_AL_DN_MATCH,  handle_move_w_al_dn },
    { AM_CPU_OPCODE_MOVE_B_DN_AL_MASK,  AM_CPU_OPCODE_MOVE_B_DN_AL_MATCH,  handle_move_b_dn_al },
    { AM_CPU_OPCODE_MOVE_W_DN_AL_MASK,  AM_CPU_OPCODE_MOVE_W_DN_AL_MATCH,  handle_move_w_dn_al },
    { AM_CPU_OPCODE_MOVE_L_PCDI_DN_MASK, AM_CPU_OPCODE_MOVE_L_PCDI_DN_MATCH, handle_move_l_pcdi_dn },
    { AM_CPU_OPCODE_MOVE_B_PCDI_DN_MASK, AM_CPU_OPCODE_MOVE_B_PCDI_DN_MATCH, handle_move_b_pcdi_dn },
    { AM_CPU_OPCODE_MOVE_W_PCDI_DN_MASK, AM_CPU_OPCODE_MOVE_W_PCDI_DN_MATCH, handle_move_w_pcdi_dn },
    { AM_CPU_OPCODE_MOVE_L_PCIX_DN_MASK, AM_CPU_OPCODE_MOVE_L_PCIX_DN_MATCH, handle_move_l_pcix_dn },
    { AM_CPU_OPCODE_MOVE_B_PCIX_DN_MASK, AM_CPU_OPCODE_MOVE_B_PCIX_DN_MATCH, handle_move_b_pcix_dn },
    { AM_CPU_OPCODE_MOVE_W_PCIX_DN_MASK, AM_CPU_OPCODE_MOVE_W_PCIX_DN_MATCH, handle_move_w_pcix_dn },
    { AM_CPU_OPCODE_MOVE_L_IMM_DN_MASK,  AM_CPU_OPCODE_MOVE_L_IMM_DN_MATCH,  handle_move_l_imm_dn },
    { AM_CPU_OPCODE_MOVE_B_IMM_DN_MASK,  AM_CPU_OPCODE_MOVE_B_IMM_DN_MATCH,  handle_move_b_imm_dn },
    { AM_CPU_OPCODE_MOVE_W_IMM_DN_MASK,  AM_CPU_OPCODE_MOVE_W_IMM_DN_MATCH,  handle_move_w_imm_dn },
    { AM_CPU_OPCODE_ADD_L_DN_DN_MASK,   AM_CPU_OPCODE_ADD_L_DN_DN_MATCH,   handle_add_l_dn_dn  },
    { AM_CPU_OPCODE_ADD_B_DN_DN_MASK,   AM_CPU_OPCODE_ADD_B_DN_DN_MATCH,   handle_add_b_dn_dn  },
    { AM_CPU_OPCODE_ADD_W_DN_DN_MASK,   AM_CPU_OPCODE_ADD_W_DN_DN_MATCH,   handle_add_w_dn_dn  },
    { AM_CPU_OPCODE_ADD_L_AI_DN_MASK,   AM_CPU_OPCODE_ADD_L_AI_DN_MATCH,   handle_add_l_ai_dn  },
    { AM_CPU_OPCODE_ADD_L_DN_AI_MASK,   AM_CPU_OPCODE_ADD_L_DN_AI_MATCH,   handle_add_l_dn_ai  },
    { AM_CPU_OPCODE_ADD_B_AI_DN_MASK,   AM_CPU_OPCODE_ADD_B_AI_DN_MATCH,   handle_add_b_ai_dn  },
    { AM_CPU_OPCODE_ADD_W_AI_DN_MASK,   AM_CPU_OPCODE_ADD_W_AI_DN_MATCH,   handle_add_w_ai_dn  },
    { AM_CPU_OPCODE_ADD_B_DN_AI_MASK,   AM_CPU_OPCODE_ADD_B_DN_AI_MATCH,   handle_add_b_dn_ai  },
    { AM_CPU_OPCODE_ADD_W_DN_AI_MASK,   AM_CPU_OPCODE_ADD_W_DN_AI_MATCH,   handle_add_w_dn_ai  },
    { AM_CPU_OPCODE_ADD_L_PI_DN_MASK,   AM_CPU_OPCODE_ADD_L_PI_DN_MATCH,   handle_add_l_pi_dn  },
    { AM_CPU_OPCODE_ADD_L_DN_PI_MASK,   AM_CPU_OPCODE_ADD_L_DN_PI_MATCH,   handle_add_l_dn_pi  },
    { AM_CPU_OPCODE_ADD_B_PI_DN_MASK,   AM_CPU_OPCODE_ADD_B_PI_DN_MATCH,   handle_add_b_pi_dn  },
    { AM_CPU_OPCODE_ADD_W_PI_DN_MASK,   AM_CPU_OPCODE_ADD_W_PI_DN_MATCH,   handle_add_w_pi_dn  },
    { AM_CPU_OPCODE_ADD_B_DN_PI_MASK,   AM_CPU_OPCODE_ADD_B_DN_PI_MATCH,   handle_add_b_dn_pi  },
    { AM_CPU_OPCODE_ADD_W_DN_PI_MASK,   AM_CPU_OPCODE_ADD_W_DN_PI_MATCH,   handle_add_w_dn_pi  },
    { AM_CPU_OPCODE_ADD_L_PD_DN_MASK,   AM_CPU_OPCODE_ADD_L_PD_DN_MATCH,   handle_add_l_pd_dn  },
    { AM_CPU_OPCODE_ADD_L_DN_PD_MASK,   AM_CPU_OPCODE_ADD_L_DN_PD_MATCH,   handle_add_l_dn_pd  },
    { AM_CPU_OPCODE_ADD_B_PD_DN_MASK,   AM_CPU_OPCODE_ADD_B_PD_DN_MATCH,   handle_add_b_pd_dn  },
    { AM_CPU_OPCODE_ADD_W_PD_DN_MASK,   AM_CPU_OPCODE_ADD_W_PD_DN_MATCH,   handle_add_w_pd_dn  },
    { AM_CPU_OPCODE_ADD_B_DN_PD_MASK,   AM_CPU_OPCODE_ADD_B_DN_PD_MATCH,   handle_add_b_dn_pd  },
    { AM_CPU_OPCODE_ADD_W_DN_PD_MASK,   AM_CPU_OPCODE_ADD_W_DN_PD_MATCH,   handle_add_w_dn_pd  },
    { AM_CPU_OPCODE_ADD_L_DI_DN_MASK,   AM_CPU_OPCODE_ADD_L_DI_DN_MATCH,   handle_add_l_di_dn  },
    { AM_CPU_OPCODE_ADD_L_DN_DI_MASK,   AM_CPU_OPCODE_ADD_L_DN_DI_MATCH,   handle_add_l_dn_di  },
    { AM_CPU_OPCODE_ADD_B_DI_DN_MASK,   AM_CPU_OPCODE_ADD_B_DI_DN_MATCH,   handle_add_b_di_dn  },
    { AM_CPU_OPCODE_ADD_W_DI_DN_MASK,   AM_CPU_OPCODE_ADD_W_DI_DN_MATCH,   handle_add_w_di_dn  },
    { AM_CPU_OPCODE_ADD_B_DN_DI_MASK,   AM_CPU_OPCODE_ADD_B_DN_DI_MATCH,   handle_add_b_dn_di  },
    { AM_CPU_OPCODE_ADD_W_DN_DI_MASK,   AM_CPU_OPCODE_ADD_W_DN_DI_MATCH,   handle_add_w_dn_di  },
    { AM_CPU_OPCODE_ADD_L_IX_DN_MASK,   AM_CPU_OPCODE_ADD_L_IX_DN_MATCH,   handle_add_l_ix_dn  },
    { AM_CPU_OPCODE_ADD_L_DN_IX_MASK,   AM_CPU_OPCODE_ADD_L_DN_IX_MATCH,   handle_add_l_dn_ix  },
    { AM_CPU_OPCODE_ADD_B_IX_DN_MASK,   AM_CPU_OPCODE_ADD_B_IX_DN_MATCH,   handle_add_b_ix_dn  },
    { AM_CPU_OPCODE_ADD_W_IX_DN_MASK,   AM_CPU_OPCODE_ADD_W_IX_DN_MATCH,   handle_add_w_ix_dn  },
    { AM_CPU_OPCODE_ADD_B_DN_IX_MASK,   AM_CPU_OPCODE_ADD_B_DN_IX_MATCH,   handle_add_b_dn_ix  },
    { AM_CPU_OPCODE_ADD_W_DN_IX_MASK,   AM_CPU_OPCODE_ADD_W_DN_IX_MATCH,   handle_add_w_dn_ix  },
    { AM_CPU_OPCODE_ADD_L_AW_DN_MASK,   AM_CPU_OPCODE_ADD_L_AW_DN_MATCH,   handle_add_l_aw_dn  },
    { AM_CPU_OPCODE_ADD_L_DN_AW_MASK,   AM_CPU_OPCODE_ADD_L_DN_AW_MATCH,   handle_add_l_dn_aw  },
    { AM_CPU_OPCODE_ADD_B_AW_DN_MASK,   AM_CPU_OPCODE_ADD_B_AW_DN_MATCH,   handle_add_b_aw_dn  },
    { AM_CPU_OPCODE_ADD_W_AW_DN_MASK,   AM_CPU_OPCODE_ADD_W_AW_DN_MATCH,   handle_add_w_aw_dn  },
    { AM_CPU_OPCODE_ADD_B_DN_AW_MASK,   AM_CPU_OPCODE_ADD_B_DN_AW_MATCH,   handle_add_b_dn_aw  },
    { AM_CPU_OPCODE_ADD_W_DN_AW_MASK,   AM_CPU_OPCODE_ADD_W_DN_AW_MATCH,   handle_add_w_dn_aw  },
    { AM_CPU_OPCODE_ADD_L_AL_DN_MASK,   AM_CPU_OPCODE_ADD_L_AL_DN_MATCH,   handle_add_l_al_dn  },
    { AM_CPU_OPCODE_ADD_L_DN_AL_MASK,   AM_CPU_OPCODE_ADD_L_DN_AL_MATCH,   handle_add_l_dn_al  },
    { AM_CPU_OPCODE_ADD_B_AL_DN_MASK,   AM_CPU_OPCODE_ADD_B_AL_DN_MATCH,   handle_add_b_al_dn  },
    { AM_CPU_OPCODE_ADD_W_AL_DN_MASK,   AM_CPU_OPCODE_ADD_W_AL_DN_MATCH,   handle_add_w_al_dn  },
    { AM_CPU_OPCODE_ADD_B_DN_AL_MASK,   AM_CPU_OPCODE_ADD_B_DN_AL_MATCH,   handle_add_b_dn_al  },
    { AM_CPU_OPCODE_ADD_W_DN_AL_MASK,   AM_CPU_OPCODE_ADD_W_DN_AL_MATCH,   handle_add_w_dn_al  },
    { AM_CPU_OPCODE_ADD_L_PCDI_DN_MASK, AM_CPU_OPCODE_ADD_L_PCDI_DN_MATCH, handle_add_l_pcdi_dn },
    { AM_CPU_OPCODE_ADD_B_PCDI_DN_MASK, AM_CPU_OPCODE_ADD_B_PCDI_DN_MATCH, handle_add_b_pcdi_dn },
    { AM_CPU_OPCODE_ADD_W_PCDI_DN_MASK, AM_CPU_OPCODE_ADD_W_PCDI_DN_MATCH, handle_add_w_pcdi_dn },
    { AM_CPU_OPCODE_ADD_L_PCIX_DN_MASK, AM_CPU_OPCODE_ADD_L_PCIX_DN_MATCH, handle_add_l_pcix_dn },
    { AM_CPU_OPCODE_ADD_B_PCIX_DN_MASK, AM_CPU_OPCODE_ADD_B_PCIX_DN_MATCH, handle_add_b_pcix_dn },
    { AM_CPU_OPCODE_ADD_W_PCIX_DN_MASK, AM_CPU_OPCODE_ADD_W_PCIX_DN_MATCH, handle_add_w_pcix_dn },
    { AM_CPU_OPCODE_ADD_L_IMM_DN_MASK,  AM_CPU_OPCODE_ADD_L_IMM_DN_MATCH,  handle_add_l_imm_dn },
    { AM_CPU_OPCODE_ADD_B_IMM_DN_MASK,  AM_CPU_OPCODE_ADD_B_IMM_DN_MATCH,  handle_add_b_imm_dn },
    { AM_CPU_OPCODE_ADD_W_IMM_DN_MASK,  AM_CPU_OPCODE_ADD_W_IMM_DN_MATCH,  handle_add_w_imm_dn },
    { AM_CPU_OPCODE_SUB_L_DN_DN_MASK,   AM_CPU_OPCODE_SUB_L_DN_DN_MATCH,   handle_sub_l_dn_dn  },
    { AM_CPU_OPCODE_SUB_B_DN_DN_MASK,   AM_CPU_OPCODE_SUB_B_DN_DN_MATCH,   handle_sub_b_dn_dn  },
    { AM_CPU_OPCODE_SUB_W_DN_DN_MASK,   AM_CPU_OPCODE_SUB_W_DN_DN_MATCH,   handle_sub_w_dn_dn  },
    { AM_CPU_OPCODE_SUB_L_AI_DN_MASK,   AM_CPU_OPCODE_SUB_L_AI_DN_MATCH,   handle_sub_l_ai_dn  },
    { AM_CPU_OPCODE_SUB_L_DN_AI_MASK,   AM_CPU_OPCODE_SUB_L_DN_AI_MATCH,   handle_sub_l_dn_ai  },
    { AM_CPU_OPCODE_SUB_B_AI_DN_MASK,   AM_CPU_OPCODE_SUB_B_AI_DN_MATCH,   handle_sub_b_ai_dn  },
    { AM_CPU_OPCODE_SUB_W_AI_DN_MASK,   AM_CPU_OPCODE_SUB_W_AI_DN_MATCH,   handle_sub_w_ai_dn  },
    { AM_CPU_OPCODE_SUB_B_DN_AI_MASK,   AM_CPU_OPCODE_SUB_B_DN_AI_MATCH,   handle_sub_b_dn_ai  },
    { AM_CPU_OPCODE_SUB_W_DN_AI_MASK,   AM_CPU_OPCODE_SUB_W_DN_AI_MATCH,   handle_sub_w_dn_ai  },
    { AM_CPU_OPCODE_SUB_L_PI_DN_MASK,   AM_CPU_OPCODE_SUB_L_PI_DN_MATCH,   handle_sub_l_pi_dn  },
    { AM_CPU_OPCODE_SUB_B_PI_DN_MASK,   AM_CPU_OPCODE_SUB_B_PI_DN_MATCH,   handle_sub_b_pi_dn  },
    { AM_CPU_OPCODE_SUB_W_PI_DN_MASK,   AM_CPU_OPCODE_SUB_W_PI_DN_MATCH,   handle_sub_w_pi_dn  },
    { AM_CPU_OPCODE_SUB_L_DN_PI_MASK,   AM_CPU_OPCODE_SUB_L_DN_PI_MATCH,   handle_sub_l_dn_pi  },
    { AM_CPU_OPCODE_SUB_B_DN_PI_MASK,   AM_CPU_OPCODE_SUB_B_DN_PI_MATCH,   handle_sub_b_dn_pi  },
    { AM_CPU_OPCODE_SUB_W_DN_PI_MASK,   AM_CPU_OPCODE_SUB_W_DN_PI_MATCH,   handle_sub_w_dn_pi  },
    { AM_CPU_OPCODE_SUB_L_PD_DN_MASK,   AM_CPU_OPCODE_SUB_L_PD_DN_MATCH,   handle_sub_l_pd_dn  },
    { AM_CPU_OPCODE_SUB_L_DN_PD_MASK,   AM_CPU_OPCODE_SUB_L_DN_PD_MATCH,   handle_sub_l_dn_pd  },
    { AM_CPU_OPCODE_SUB_B_PD_DN_MASK,   AM_CPU_OPCODE_SUB_B_PD_DN_MATCH,   handle_sub_b_pd_dn  },
    { AM_CPU_OPCODE_SUB_W_PD_DN_MASK,   AM_CPU_OPCODE_SUB_W_PD_DN_MATCH,   handle_sub_w_pd_dn  },
    { AM_CPU_OPCODE_SUB_B_DN_PD_MASK,   AM_CPU_OPCODE_SUB_B_DN_PD_MATCH,   handle_sub_b_dn_pd  },
    { AM_CPU_OPCODE_SUB_W_DN_PD_MASK,   AM_CPU_OPCODE_SUB_W_DN_PD_MATCH,   handle_sub_w_dn_pd  },
    { AM_CPU_OPCODE_SUB_L_DI_DN_MASK,   AM_CPU_OPCODE_SUB_L_DI_DN_MATCH,   handle_sub_l_di_dn  },
    { AM_CPU_OPCODE_SUB_L_DN_DI_MASK,   AM_CPU_OPCODE_SUB_L_DN_DI_MATCH,   handle_sub_l_dn_di  },
    { AM_CPU_OPCODE_SUB_B_DI_DN_MASK,   AM_CPU_OPCODE_SUB_B_DI_DN_MATCH,   handle_sub_b_di_dn  },
    { AM_CPU_OPCODE_SUB_W_DI_DN_MASK,   AM_CPU_OPCODE_SUB_W_DI_DN_MATCH,   handle_sub_w_di_dn  },
    { AM_CPU_OPCODE_SUB_B_DN_DI_MASK,   AM_CPU_OPCODE_SUB_B_DN_DI_MATCH,   handle_sub_b_dn_di  },
    { AM_CPU_OPCODE_SUB_W_DN_DI_MASK,   AM_CPU_OPCODE_SUB_W_DN_DI_MATCH,   handle_sub_w_dn_di  },
    { AM_CPU_OPCODE_SUB_L_IX_DN_MASK,   AM_CPU_OPCODE_SUB_L_IX_DN_MATCH,   handle_sub_l_ix_dn  },
    { AM_CPU_OPCODE_SUB_L_DN_IX_MASK,   AM_CPU_OPCODE_SUB_L_DN_IX_MATCH,   handle_sub_l_dn_ix  },
    { AM_CPU_OPCODE_SUB_B_IX_DN_MASK,   AM_CPU_OPCODE_SUB_B_IX_DN_MATCH,   handle_sub_b_ix_dn  },
    { AM_CPU_OPCODE_SUB_W_IX_DN_MASK,   AM_CPU_OPCODE_SUB_W_IX_DN_MATCH,   handle_sub_w_ix_dn  },
    { AM_CPU_OPCODE_SUB_B_DN_IX_MASK,   AM_CPU_OPCODE_SUB_B_DN_IX_MATCH,   handle_sub_b_dn_ix  },
    { AM_CPU_OPCODE_SUB_W_DN_IX_MASK,   AM_CPU_OPCODE_SUB_W_DN_IX_MATCH,   handle_sub_w_dn_ix  },
    { AM_CPU_OPCODE_SUB_L_AW_DN_MASK,   AM_CPU_OPCODE_SUB_L_AW_DN_MATCH,   handle_sub_l_aw_dn  },
    { AM_CPU_OPCODE_SUB_L_DN_AW_MASK,   AM_CPU_OPCODE_SUB_L_DN_AW_MATCH,   handle_sub_l_dn_aw  },
    { AM_CPU_OPCODE_SUB_B_AW_DN_MASK,   AM_CPU_OPCODE_SUB_B_AW_DN_MATCH,   handle_sub_b_aw_dn  },
    { AM_CPU_OPCODE_SUB_W_AW_DN_MASK,   AM_CPU_OPCODE_SUB_W_AW_DN_MATCH,   handle_sub_w_aw_dn  },
    { AM_CPU_OPCODE_SUB_B_DN_AW_MASK,   AM_CPU_OPCODE_SUB_B_DN_AW_MATCH,   handle_sub_b_dn_aw  },
    { AM_CPU_OPCODE_SUB_W_DN_AW_MASK,   AM_CPU_OPCODE_SUB_W_DN_AW_MATCH,   handle_sub_w_dn_aw  },
    { AM_CPU_OPCODE_SUB_L_AL_DN_MASK,   AM_CPU_OPCODE_SUB_L_AL_DN_MATCH,   handle_sub_l_al_dn  },
    { AM_CPU_OPCODE_SUB_L_DN_AL_MASK,   AM_CPU_OPCODE_SUB_L_DN_AL_MATCH,   handle_sub_l_dn_al  },
    { AM_CPU_OPCODE_SUB_B_AL_DN_MASK,   AM_CPU_OPCODE_SUB_B_AL_DN_MATCH,   handle_sub_b_al_dn  },
    { AM_CPU_OPCODE_SUB_W_AL_DN_MASK,   AM_CPU_OPCODE_SUB_W_AL_DN_MATCH,   handle_sub_w_al_dn  },
    { AM_CPU_OPCODE_SUB_B_DN_AL_MASK,   AM_CPU_OPCODE_SUB_B_DN_AL_MATCH,   handle_sub_b_dn_al  },
    { AM_CPU_OPCODE_SUB_W_DN_AL_MASK,   AM_CPU_OPCODE_SUB_W_DN_AL_MATCH,   handle_sub_w_dn_al  },
    { AM_CPU_OPCODE_SUB_L_PCDI_DN_MASK, AM_CPU_OPCODE_SUB_L_PCDI_DN_MATCH, handle_sub_l_pcdi_dn },
    { AM_CPU_OPCODE_SUB_B_PCDI_DN_MASK, AM_CPU_OPCODE_SUB_B_PCDI_DN_MATCH, handle_sub_b_pcdi_dn },
    { AM_CPU_OPCODE_SUB_W_PCDI_DN_MASK, AM_CPU_OPCODE_SUB_W_PCDI_DN_MATCH, handle_sub_w_pcdi_dn },
    { AM_CPU_OPCODE_SUB_L_PCIX_DN_MASK, AM_CPU_OPCODE_SUB_L_PCIX_DN_MATCH, handle_sub_l_pcix_dn },
    { AM_CPU_OPCODE_SUB_B_PCIX_DN_MASK, AM_CPU_OPCODE_SUB_B_PCIX_DN_MATCH, handle_sub_b_pcix_dn },
    { AM_CPU_OPCODE_SUB_W_PCIX_DN_MASK, AM_CPU_OPCODE_SUB_W_PCIX_DN_MATCH, handle_sub_w_pcix_dn },
    { AM_CPU_OPCODE_SUB_L_IMM_DN_MASK,  AM_CPU_OPCODE_SUB_L_IMM_DN_MATCH,  handle_sub_l_imm_dn },
    { AM_CPU_OPCODE_SUB_B_IMM_DN_MASK,  AM_CPU_OPCODE_SUB_B_IMM_DN_MATCH,  handle_sub_b_imm_dn },
    { AM_CPU_OPCODE_SUB_W_IMM_DN_MASK,  AM_CPU_OPCODE_SUB_W_IMM_DN_MATCH,  handle_sub_w_imm_dn },
    { AM_CPU_OPCODE_CMP_L_DN_DN_MASK,   AM_CPU_OPCODE_CMP_L_DN_DN_MATCH,   handle_cmp_l_dn_dn  },
    { AM_CPU_OPCODE_CMP_B_DN_DN_MASK,   AM_CPU_OPCODE_CMP_B_DN_DN_MATCH,   handle_cmp_b_dn_dn  },
    { AM_CPU_OPCODE_CMP_W_DN_DN_MASK,   AM_CPU_OPCODE_CMP_W_DN_DN_MATCH,   handle_cmp_w_dn_dn  },
    { AM_CPU_OPCODE_CMP_L_AI_DN_MASK,   AM_CPU_OPCODE_CMP_L_AI_DN_MATCH,   handle_cmp_l_ai_dn  },
    { AM_CPU_OPCODE_CMP_B_AI_DN_MASK,   AM_CPU_OPCODE_CMP_B_AI_DN_MATCH,   handle_cmp_b_ai_dn  },
    { AM_CPU_OPCODE_CMP_W_AI_DN_MASK,   AM_CPU_OPCODE_CMP_W_AI_DN_MATCH,   handle_cmp_w_ai_dn  },
    { AM_CPU_OPCODE_CMP_L_PI_DN_MASK,   AM_CPU_OPCODE_CMP_L_PI_DN_MATCH,   handle_cmp_l_pi_dn  },
    { AM_CPU_OPCODE_CMP_B_PI_DN_MASK,   AM_CPU_OPCODE_CMP_B_PI_DN_MATCH,   handle_cmp_b_pi_dn  },
    { AM_CPU_OPCODE_CMP_W_PI_DN_MASK,   AM_CPU_OPCODE_CMP_W_PI_DN_MATCH,   handle_cmp_w_pi_dn  },
    { AM_CPU_OPCODE_CMP_L_PD_DN_MASK,   AM_CPU_OPCODE_CMP_L_PD_DN_MATCH,   handle_cmp_l_pd_dn  },
    { AM_CPU_OPCODE_CMP_B_PD_DN_MASK,   AM_CPU_OPCODE_CMP_B_PD_DN_MATCH,   handle_cmp_b_pd_dn  },
    { AM_CPU_OPCODE_CMP_W_PD_DN_MASK,   AM_CPU_OPCODE_CMP_W_PD_DN_MATCH,   handle_cmp_w_pd_dn  },
    { AM_CPU_OPCODE_CMP_L_DI_DN_MASK,   AM_CPU_OPCODE_CMP_L_DI_DN_MATCH,   handle_cmp_l_di_dn  },
    { AM_CPU_OPCODE_CMP_B_DI_DN_MASK,   AM_CPU_OPCODE_CMP_B_DI_DN_MATCH,   handle_cmp_b_di_dn  },
    { AM_CPU_OPCODE_CMP_W_DI_DN_MASK,   AM_CPU_OPCODE_CMP_W_DI_DN_MATCH,   handle_cmp_w_di_dn  },
    { AM_CPU_OPCODE_CMP_L_IX_DN_MASK,   AM_CPU_OPCODE_CMP_L_IX_DN_MATCH,   handle_cmp_l_ix_dn  },
    { AM_CPU_OPCODE_CMP_B_IX_DN_MASK,   AM_CPU_OPCODE_CMP_B_IX_DN_MATCH,   handle_cmp_b_ix_dn  },
    { AM_CPU_OPCODE_CMP_W_IX_DN_MASK,   AM_CPU_OPCODE_CMP_W_IX_DN_MATCH,   handle_cmp_w_ix_dn  },
    { AM_CPU_OPCODE_CMP_L_AW_DN_MASK,   AM_CPU_OPCODE_CMP_L_AW_DN_MATCH,   handle_cmp_l_aw_dn  },
    { AM_CPU_OPCODE_CMP_B_AW_DN_MASK,   AM_CPU_OPCODE_CMP_B_AW_DN_MATCH,   handle_cmp_b_aw_dn  },
    { AM_CPU_OPCODE_CMP_W_AW_DN_MASK,   AM_CPU_OPCODE_CMP_W_AW_DN_MATCH,   handle_cmp_w_aw_dn  },
    { AM_CPU_OPCODE_CMP_L_AL_DN_MASK,   AM_CPU_OPCODE_CMP_L_AL_DN_MATCH,   handle_cmp_l_al_dn  },
    { AM_CPU_OPCODE_CMP_B_AL_DN_MASK,   AM_CPU_OPCODE_CMP_B_AL_DN_MATCH,   handle_cmp_b_al_dn  },
    { AM_CPU_OPCODE_CMP_W_AL_DN_MASK,   AM_CPU_OPCODE_CMP_W_AL_DN_MATCH,   handle_cmp_w_al_dn  },
    { AM_CPU_OPCODE_CMP_L_PCDI_DN_MASK, AM_CPU_OPCODE_CMP_L_PCDI_DN_MATCH, handle_cmp_l_pcdi_dn },
    { AM_CPU_OPCODE_CMP_B_PCDI_DN_MASK, AM_CPU_OPCODE_CMP_B_PCDI_DN_MATCH, handle_cmp_b_pcdi_dn },
    { AM_CPU_OPCODE_CMP_W_PCDI_DN_MASK, AM_CPU_OPCODE_CMP_W_PCDI_DN_MATCH, handle_cmp_w_pcdi_dn },
    { AM_CPU_OPCODE_CMP_L_PCIX_DN_MASK, AM_CPU_OPCODE_CMP_L_PCIX_DN_MATCH, handle_cmp_l_pcix_dn },
    { AM_CPU_OPCODE_CMP_B_PCIX_DN_MASK, AM_CPU_OPCODE_CMP_B_PCIX_DN_MATCH, handle_cmp_b_pcix_dn },
    { AM_CPU_OPCODE_CMP_W_PCIX_DN_MASK, AM_CPU_OPCODE_CMP_W_PCIX_DN_MATCH, handle_cmp_w_pcix_dn },
    { AM_CPU_OPCODE_CMP_L_IMM_DN_MASK,  AM_CPU_OPCODE_CMP_L_IMM_DN_MATCH,  handle_cmp_l_imm_dn },
    { AM_CPU_OPCODE_CMP_B_IMM_DN_MASK,  AM_CPU_OPCODE_CMP_B_IMM_DN_MATCH,  handle_cmp_b_imm_dn },
    { AM_CPU_OPCODE_CMP_W_IMM_DN_MASK,  AM_CPU_OPCODE_CMP_W_IMM_DN_MATCH,  handle_cmp_w_imm_dn },
    { AM_CPU_OPCODE_AND_L_DN_DN_MASK,   AM_CPU_OPCODE_AND_L_DN_DN_MATCH,   handle_and_l_dn_dn  },
    { AM_CPU_OPCODE_AND_B_DN_DN_MASK,   AM_CPU_OPCODE_AND_B_DN_DN_MATCH,   handle_and_b_dn_dn  },
    { AM_CPU_OPCODE_AND_W_DN_DN_MASK,   AM_CPU_OPCODE_AND_W_DN_DN_MATCH,   handle_and_w_dn_dn  },
    { AM_CPU_OPCODE_OR_L_DN_DN_MASK,    AM_CPU_OPCODE_OR_L_DN_DN_MATCH,    handle_or_l_dn_dn   },
    { AM_CPU_OPCODE_OR_B_DN_DN_MASK,    AM_CPU_OPCODE_OR_B_DN_DN_MATCH,    handle_or_b_dn_dn   },
    { AM_CPU_OPCODE_OR_W_DN_DN_MASK,    AM_CPU_OPCODE_OR_W_DN_DN_MATCH,    handle_or_w_dn_dn   },
    { AM_CPU_OPCODE_AND_L_AI_DN_MASK,   AM_CPU_OPCODE_AND_L_AI_DN_MATCH,   handle_and_l_ai_dn  },
    { AM_CPU_OPCODE_AND_L_DN_AI_MASK,   AM_CPU_OPCODE_AND_L_DN_AI_MATCH,   handle_and_l_dn_ai  },
    { AM_CPU_OPCODE_AND_B_AI_DN_MASK,   AM_CPU_OPCODE_AND_B_AI_DN_MATCH,   handle_and_b_ai_dn  },
    { AM_CPU_OPCODE_AND_W_AI_DN_MASK,   AM_CPU_OPCODE_AND_W_AI_DN_MATCH,   handle_and_w_ai_dn  },
    { AM_CPU_OPCODE_AND_B_DN_AI_MASK,   AM_CPU_OPCODE_AND_B_DN_AI_MATCH,   handle_and_b_dn_ai  },
    { AM_CPU_OPCODE_AND_W_DN_AI_MASK,   AM_CPU_OPCODE_AND_W_DN_AI_MATCH,   handle_and_w_dn_ai  },
    { AM_CPU_OPCODE_AND_L_PI_DN_MASK,   AM_CPU_OPCODE_AND_L_PI_DN_MATCH,   handle_and_l_pi_dn  },
    { AM_CPU_OPCODE_AND_L_DN_PI_MASK,   AM_CPU_OPCODE_AND_L_DN_PI_MATCH,   handle_and_l_dn_pi  },
    { AM_CPU_OPCODE_AND_B_PI_DN_MASK,   AM_CPU_OPCODE_AND_B_PI_DN_MATCH,   handle_and_b_pi_dn  },
    { AM_CPU_OPCODE_AND_W_PI_DN_MASK,   AM_CPU_OPCODE_AND_W_PI_DN_MATCH,   handle_and_w_pi_dn  },
    { AM_CPU_OPCODE_AND_B_DN_PI_MASK,   AM_CPU_OPCODE_AND_B_DN_PI_MATCH,   handle_and_b_dn_pi  },
    { AM_CPU_OPCODE_AND_W_DN_PI_MASK,   AM_CPU_OPCODE_AND_W_DN_PI_MATCH,   handle_and_w_dn_pi  },
    { AM_CPU_OPCODE_AND_L_PD_DN_MASK,   AM_CPU_OPCODE_AND_L_PD_DN_MATCH,   handle_and_l_pd_dn  },
    { AM_CPU_OPCODE_AND_L_DN_PD_MASK,   AM_CPU_OPCODE_AND_L_DN_PD_MATCH,   handle_and_l_dn_pd  },
    { AM_CPU_OPCODE_AND_B_PD_DN_MASK,   AM_CPU_OPCODE_AND_B_PD_DN_MATCH,   handle_and_b_pd_dn  },
    { AM_CPU_OPCODE_AND_W_PD_DN_MASK,   AM_CPU_OPCODE_AND_W_PD_DN_MATCH,   handle_and_w_pd_dn  },
    { AM_CPU_OPCODE_AND_B_DN_PD_MASK,   AM_CPU_OPCODE_AND_B_DN_PD_MATCH,   handle_and_b_dn_pd  },
    { AM_CPU_OPCODE_AND_W_DN_PD_MASK,   AM_CPU_OPCODE_AND_W_DN_PD_MATCH,   handle_and_w_dn_pd  },
    { AM_CPU_OPCODE_AND_L_DI_DN_MASK,   AM_CPU_OPCODE_AND_L_DI_DN_MATCH,   handle_and_l_di_dn  },
    { AM_CPU_OPCODE_AND_L_DN_DI_MASK,   AM_CPU_OPCODE_AND_L_DN_DI_MATCH,   handle_and_l_dn_di  },
    { AM_CPU_OPCODE_AND_B_DI_DN_MASK,   AM_CPU_OPCODE_AND_B_DI_DN_MATCH,   handle_and_b_di_dn  },
    { AM_CPU_OPCODE_AND_W_DI_DN_MASK,   AM_CPU_OPCODE_AND_W_DI_DN_MATCH,   handle_and_w_di_dn  },
    { AM_CPU_OPCODE_AND_B_DN_DI_MASK,   AM_CPU_OPCODE_AND_B_DN_DI_MATCH,   handle_and_b_dn_di  },
    { AM_CPU_OPCODE_AND_W_DN_DI_MASK,   AM_CPU_OPCODE_AND_W_DN_DI_MATCH,   handle_and_w_dn_di  },
    { AM_CPU_OPCODE_AND_L_IX_DN_MASK,   AM_CPU_OPCODE_AND_L_IX_DN_MATCH,   handle_and_l_ix_dn  },
    { AM_CPU_OPCODE_AND_L_DN_IX_MASK,   AM_CPU_OPCODE_AND_L_DN_IX_MATCH,   handle_and_l_dn_ix  },
    { AM_CPU_OPCODE_AND_B_IX_DN_MASK,   AM_CPU_OPCODE_AND_B_IX_DN_MATCH,   handle_and_b_ix_dn  },
    { AM_CPU_OPCODE_AND_W_IX_DN_MASK,   AM_CPU_OPCODE_AND_W_IX_DN_MATCH,   handle_and_w_ix_dn  },
    { AM_CPU_OPCODE_AND_B_DN_IX_MASK,   AM_CPU_OPCODE_AND_B_DN_IX_MATCH,   handle_and_b_dn_ix  },
    { AM_CPU_OPCODE_AND_W_DN_IX_MASK,   AM_CPU_OPCODE_AND_W_DN_IX_MATCH,   handle_and_w_dn_ix  },
    { AM_CPU_OPCODE_AND_L_AW_DN_MASK,   AM_CPU_OPCODE_AND_L_AW_DN_MATCH,   handle_and_l_aw_dn  },
    { AM_CPU_OPCODE_AND_L_DN_AW_MASK,   AM_CPU_OPCODE_AND_L_DN_AW_MATCH,   handle_and_l_dn_aw  },
    { AM_CPU_OPCODE_AND_B_AW_DN_MASK,   AM_CPU_OPCODE_AND_B_AW_DN_MATCH,   handle_and_b_aw_dn  },
    { AM_CPU_OPCODE_AND_W_AW_DN_MASK,   AM_CPU_OPCODE_AND_W_AW_DN_MATCH,   handle_and_w_aw_dn  },
    { AM_CPU_OPCODE_AND_B_DN_AW_MASK,   AM_CPU_OPCODE_AND_B_DN_AW_MATCH,   handle_and_b_dn_aw  },
    { AM_CPU_OPCODE_AND_W_DN_AW_MASK,   AM_CPU_OPCODE_AND_W_DN_AW_MATCH,   handle_and_w_dn_aw  },
    { AM_CPU_OPCODE_AND_L_AL_DN_MASK,   AM_CPU_OPCODE_AND_L_AL_DN_MATCH,   handle_and_l_al_dn  },
    { AM_CPU_OPCODE_AND_L_DN_AL_MASK,   AM_CPU_OPCODE_AND_L_DN_AL_MATCH,   handle_and_l_dn_al  },
    { AM_CPU_OPCODE_AND_B_AL_DN_MASK,   AM_CPU_OPCODE_AND_B_AL_DN_MATCH,   handle_and_b_al_dn  },
    { AM_CPU_OPCODE_AND_W_AL_DN_MASK,   AM_CPU_OPCODE_AND_W_AL_DN_MATCH,   handle_and_w_al_dn  },
    { AM_CPU_OPCODE_AND_B_DN_AL_MASK,   AM_CPU_OPCODE_AND_B_DN_AL_MATCH,   handle_and_b_dn_al  },
    { AM_CPU_OPCODE_AND_W_DN_AL_MASK,   AM_CPU_OPCODE_AND_W_DN_AL_MATCH,   handle_and_w_dn_al  },
    { AM_CPU_OPCODE_AND_L_PCDI_DN_MASK, AM_CPU_OPCODE_AND_L_PCDI_DN_MATCH, handle_and_l_pcdi_dn },
    { AM_CPU_OPCODE_AND_L_PCIX_DN_MASK, AM_CPU_OPCODE_AND_L_PCIX_DN_MATCH, handle_and_l_pcix_dn },
    { AM_CPU_OPCODE_AND_B_PCIX_DN_MASK, AM_CPU_OPCODE_AND_B_PCIX_DN_MATCH, handle_and_b_pcix_dn },
    { AM_CPU_OPCODE_AND_W_PCIX_DN_MASK, AM_CPU_OPCODE_AND_W_PCIX_DN_MATCH, handle_and_w_pcix_dn },
    { AM_CPU_OPCODE_AND_L_IMM_DN_MASK,  AM_CPU_OPCODE_AND_L_IMM_DN_MATCH,  handle_and_l_imm_dn  },
    { AM_CPU_OPCODE_AND_B_IMM_DN_MASK,  AM_CPU_OPCODE_AND_B_IMM_DN_MATCH,  handle_and_b_imm_dn  },
    { AM_CPU_OPCODE_AND_W_IMM_DN_MASK,  AM_CPU_OPCODE_AND_W_IMM_DN_MATCH,  handle_and_w_imm_dn  },
    { AM_CPU_OPCODE_OR_L_AI_DN_MASK,    AM_CPU_OPCODE_OR_L_AI_DN_MATCH,    handle_or_l_ai_dn    },
    { AM_CPU_OPCODE_OR_L_DN_AI_MASK,    AM_CPU_OPCODE_OR_L_DN_AI_MATCH,    handle_or_l_dn_ai    },
    { AM_CPU_OPCODE_OR_B_AI_DN_MASK,    AM_CPU_OPCODE_OR_B_AI_DN_MATCH,    handle_or_b_ai_dn    },
    { AM_CPU_OPCODE_OR_W_AI_DN_MASK,    AM_CPU_OPCODE_OR_W_AI_DN_MATCH,    handle_or_w_ai_dn    },
    { AM_CPU_OPCODE_OR_B_DN_AI_MASK,    AM_CPU_OPCODE_OR_B_DN_AI_MATCH,    handle_or_b_dn_ai    },
    { AM_CPU_OPCODE_OR_W_DN_AI_MASK,    AM_CPU_OPCODE_OR_W_DN_AI_MATCH,    handle_or_w_dn_ai    },
    { AM_CPU_OPCODE_OR_L_PI_DN_MASK,    AM_CPU_OPCODE_OR_L_PI_DN_MATCH,    handle_or_l_pi_dn    },
    { AM_CPU_OPCODE_OR_L_DN_PI_MASK,    AM_CPU_OPCODE_OR_L_DN_PI_MATCH,    handle_or_l_dn_pi    },
    { AM_CPU_OPCODE_OR_B_PI_DN_MASK,    AM_CPU_OPCODE_OR_B_PI_DN_MATCH,    handle_or_b_pi_dn    },
    { AM_CPU_OPCODE_OR_W_PI_DN_MASK,    AM_CPU_OPCODE_OR_W_PI_DN_MATCH,    handle_or_w_pi_dn    },
    { AM_CPU_OPCODE_OR_B_DN_PI_MASK,    AM_CPU_OPCODE_OR_B_DN_PI_MATCH,    handle_or_b_dn_pi    },
    { AM_CPU_OPCODE_OR_W_DN_PI_MASK,    AM_CPU_OPCODE_OR_W_DN_PI_MATCH,    handle_or_w_dn_pi    },
    { AM_CPU_OPCODE_OR_L_PD_DN_MASK,    AM_CPU_OPCODE_OR_L_PD_DN_MATCH,    handle_or_l_pd_dn    },
    { AM_CPU_OPCODE_OR_L_DN_PD_MASK,    AM_CPU_OPCODE_OR_L_DN_PD_MATCH,    handle_or_l_dn_pd    },
    { AM_CPU_OPCODE_OR_B_PD_DN_MASK,    AM_CPU_OPCODE_OR_B_PD_DN_MATCH,    handle_or_b_pd_dn    },
    { AM_CPU_OPCODE_OR_W_PD_DN_MASK,    AM_CPU_OPCODE_OR_W_PD_DN_MATCH,    handle_or_w_pd_dn    },
    { AM_CPU_OPCODE_OR_B_DN_PD_MASK,    AM_CPU_OPCODE_OR_B_DN_PD_MATCH,    handle_or_b_dn_pd    },
    { AM_CPU_OPCODE_OR_W_DN_PD_MASK,    AM_CPU_OPCODE_OR_W_DN_PD_MATCH,    handle_or_w_dn_pd    },
    { AM_CPU_OPCODE_OR_L_DI_DN_MASK,    AM_CPU_OPCODE_OR_L_DI_DN_MATCH,    handle_or_l_di_dn    },
    { AM_CPU_OPCODE_OR_L_DN_DI_MASK,    AM_CPU_OPCODE_OR_L_DN_DI_MATCH,    handle_or_l_dn_di    },
    { AM_CPU_OPCODE_OR_B_DI_DN_MASK,    AM_CPU_OPCODE_OR_B_DI_DN_MATCH,    handle_or_b_di_dn    },
    { AM_CPU_OPCODE_OR_W_DI_DN_MASK,    AM_CPU_OPCODE_OR_W_DI_DN_MATCH,    handle_or_w_di_dn    },
    { AM_CPU_OPCODE_OR_B_DN_DI_MASK,    AM_CPU_OPCODE_OR_B_DN_DI_MATCH,    handle_or_b_dn_di    },
    { AM_CPU_OPCODE_OR_W_DN_DI_MASK,    AM_CPU_OPCODE_OR_W_DN_DI_MATCH,    handle_or_w_dn_di    },
    { AM_CPU_OPCODE_OR_L_IX_DN_MASK,    AM_CPU_OPCODE_OR_L_IX_DN_MATCH,    handle_or_l_ix_dn    },
    { AM_CPU_OPCODE_OR_L_DN_IX_MASK,    AM_CPU_OPCODE_OR_L_DN_IX_MATCH,    handle_or_l_dn_ix    },
    { AM_CPU_OPCODE_OR_B_IX_DN_MASK,    AM_CPU_OPCODE_OR_B_IX_DN_MATCH,    handle_or_b_ix_dn    },
    { AM_CPU_OPCODE_OR_W_IX_DN_MASK,    AM_CPU_OPCODE_OR_W_IX_DN_MATCH,    handle_or_w_ix_dn    },
    { AM_CPU_OPCODE_OR_B_DN_IX_MASK,    AM_CPU_OPCODE_OR_B_DN_IX_MATCH,    handle_or_b_dn_ix    },
    { AM_CPU_OPCODE_OR_W_DN_IX_MASK,    AM_CPU_OPCODE_OR_W_DN_IX_MATCH,    handle_or_w_dn_ix    },
    { AM_CPU_OPCODE_OR_L_AW_DN_MASK,    AM_CPU_OPCODE_OR_L_AW_DN_MATCH,    handle_or_l_aw_dn    },
    { AM_CPU_OPCODE_OR_L_DN_AW_MASK,    AM_CPU_OPCODE_OR_L_DN_AW_MATCH,    handle_or_l_dn_aw    },
    { AM_CPU_OPCODE_OR_B_AW_DN_MASK,    AM_CPU_OPCODE_OR_B_AW_DN_MATCH,    handle_or_b_aw_dn    },
    { AM_CPU_OPCODE_OR_W_AW_DN_MASK,    AM_CPU_OPCODE_OR_W_AW_DN_MATCH,    handle_or_w_aw_dn    },
    { AM_CPU_OPCODE_OR_B_DN_AW_MASK,    AM_CPU_OPCODE_OR_B_DN_AW_MATCH,    handle_or_b_dn_aw    },
    { AM_CPU_OPCODE_OR_W_DN_AW_MASK,    AM_CPU_OPCODE_OR_W_DN_AW_MATCH,    handle_or_w_dn_aw    },
    { AM_CPU_OPCODE_OR_L_AL_DN_MASK,    AM_CPU_OPCODE_OR_L_AL_DN_MATCH,    handle_or_l_al_dn    },
    { AM_CPU_OPCODE_OR_L_DN_AL_MASK,    AM_CPU_OPCODE_OR_L_DN_AL_MATCH,    handle_or_l_dn_al    },
    { AM_CPU_OPCODE_OR_B_AL_DN_MASK,    AM_CPU_OPCODE_OR_B_AL_DN_MATCH,    handle_or_b_al_dn    },
    { AM_CPU_OPCODE_OR_W_AL_DN_MASK,    AM_CPU_OPCODE_OR_W_AL_DN_MATCH,    handle_or_w_al_dn    },
    { AM_CPU_OPCODE_OR_B_DN_AL_MASK,    AM_CPU_OPCODE_OR_B_DN_AL_MATCH,    handle_or_b_dn_al    },
    { AM_CPU_OPCODE_OR_W_DN_AL_MASK,    AM_CPU_OPCODE_OR_W_DN_AL_MATCH,    handle_or_w_dn_al    },
    { AM_CPU_OPCODE_OR_L_PCDI_DN_MASK,  AM_CPU_OPCODE_OR_L_PCDI_DN_MATCH,  handle_or_l_pcdi_dn  },
    { AM_CPU_OPCODE_OR_B_PCDI_DN_MASK,  AM_CPU_OPCODE_OR_B_PCDI_DN_MATCH,  handle_or_b_pcdi_dn  },
    { AM_CPU_OPCODE_OR_W_PCDI_DN_MASK,  AM_CPU_OPCODE_OR_W_PCDI_DN_MATCH,  handle_or_w_pcdi_dn  },
    { AM_CPU_OPCODE_OR_L_PCIX_DN_MASK,  AM_CPU_OPCODE_OR_L_PCIX_DN_MATCH,  handle_or_l_pcix_dn  },
    { AM_CPU_OPCODE_OR_B_PCIX_DN_MASK,  AM_CPU_OPCODE_OR_B_PCIX_DN_MATCH,  handle_or_b_pcix_dn  },
    { AM_CPU_OPCODE_OR_W_PCIX_DN_MASK,  AM_CPU_OPCODE_OR_W_PCIX_DN_MATCH,  handle_or_w_pcix_dn  },
    { AM_CPU_OPCODE_OR_L_IMM_DN_MASK,   AM_CPU_OPCODE_OR_L_IMM_DN_MATCH,   handle_or_l_imm_dn   },
    { AM_CPU_OPCODE_OR_B_IMM_DN_MASK,   AM_CPU_OPCODE_OR_B_IMM_DN_MATCH,   handle_or_b_imm_dn   },
    { AM_CPU_OPCODE_OR_W_IMM_DN_MASK,   AM_CPU_OPCODE_OR_W_IMM_DN_MATCH,   handle_or_w_imm_dn   },
    { AM_CPU_OPCODE_EOR_L_DN_DN_MASK,   AM_CPU_OPCODE_EOR_L_DN_DN_MATCH,   handle_eor_l_dn_dn  },
    { AM_CPU_OPCODE_EOR_B_DN_DN_MASK,   AM_CPU_OPCODE_EOR_B_DN_DN_MATCH,   handle_eor_b_dn_dn  },
    { AM_CPU_OPCODE_EOR_W_DN_DN_MASK,   AM_CPU_OPCODE_EOR_W_DN_DN_MATCH,   handle_eor_w_dn_dn  },
    { AM_CPU_OPCODE_EOR_L_DN_AI_MASK,   AM_CPU_OPCODE_EOR_L_DN_AI_MATCH,   handle_eor_l_dn_ai  },
    { AM_CPU_OPCODE_EOR_B_DN_AI_MASK,   AM_CPU_OPCODE_EOR_B_DN_AI_MATCH,   handle_eor_b_dn_ai  },
    { AM_CPU_OPCODE_EOR_W_DN_AI_MASK,   AM_CPU_OPCODE_EOR_W_DN_AI_MATCH,   handle_eor_w_dn_ai  },
    { AM_CPU_OPCODE_EOR_L_DN_PI_MASK,   AM_CPU_OPCODE_EOR_L_DN_PI_MATCH,   handle_eor_l_dn_pi  },
    { AM_CPU_OPCODE_EOR_B_DN_PI_MASK,   AM_CPU_OPCODE_EOR_B_DN_PI_MATCH,   handle_eor_b_dn_pi  },
    { AM_CPU_OPCODE_EOR_W_DN_PI_MASK,   AM_CPU_OPCODE_EOR_W_DN_PI_MATCH,   handle_eor_w_dn_pi  },
    { AM_CPU_OPCODE_EOR_L_DN_PD_MASK,   AM_CPU_OPCODE_EOR_L_DN_PD_MATCH,   handle_eor_l_dn_pd  },
    { AM_CPU_OPCODE_EOR_B_DN_PD_MASK,   AM_CPU_OPCODE_EOR_B_DN_PD_MATCH,   handle_eor_b_dn_pd  },
    { AM_CPU_OPCODE_EOR_W_DN_PD_MASK,   AM_CPU_OPCODE_EOR_W_DN_PD_MATCH,   handle_eor_w_dn_pd  },
    { AM_CPU_OPCODE_EOR_L_DN_DI_MASK,   AM_CPU_OPCODE_EOR_L_DN_DI_MATCH,   handle_eor_l_dn_di  },
    { AM_CPU_OPCODE_EOR_B_DN_DI_MASK,   AM_CPU_OPCODE_EOR_B_DN_DI_MATCH,   handle_eor_b_dn_di  },
    { AM_CPU_OPCODE_EOR_W_DN_DI_MASK,   AM_CPU_OPCODE_EOR_W_DN_DI_MATCH,   handle_eor_w_dn_di  },
    { AM_CPU_OPCODE_EOR_L_DN_IX_MASK,   AM_CPU_OPCODE_EOR_L_DN_IX_MATCH,   handle_eor_l_dn_ix  },
    { AM_CPU_OPCODE_EOR_B_DN_IX_MASK,   AM_CPU_OPCODE_EOR_B_DN_IX_MATCH,   handle_eor_b_dn_ix  },
    { AM_CPU_OPCODE_EOR_W_DN_IX_MASK,   AM_CPU_OPCODE_EOR_W_DN_IX_MATCH,   handle_eor_w_dn_ix  },
    { AM_CPU_OPCODE_EOR_L_DN_AW_MASK,   AM_CPU_OPCODE_EOR_L_DN_AW_MATCH,   handle_eor_l_dn_aw  },
    { AM_CPU_OPCODE_EOR_B_DN_AW_MASK,   AM_CPU_OPCODE_EOR_B_DN_AW_MATCH,   handle_eor_b_dn_aw  },
    { AM_CPU_OPCODE_EOR_W_DN_AW_MASK,   AM_CPU_OPCODE_EOR_W_DN_AW_MATCH,   handle_eor_w_dn_aw  },
    { AM_CPU_OPCODE_EOR_L_DN_AL_MASK,   AM_CPU_OPCODE_EOR_L_DN_AL_MATCH,   handle_eor_l_dn_al  },
    { AM_CPU_OPCODE_EOR_B_DN_AL_MASK,   AM_CPU_OPCODE_EOR_B_DN_AL_MATCH,   handle_eor_b_dn_al  },
    { AM_CPU_OPCODE_EOR_W_DN_AL_MASK,   AM_CPU_OPCODE_EOR_W_DN_AL_MATCH,   handle_eor_w_dn_al  },
    { AM_CPU_OPCODE_ADDQ_L_DN_MASK,     AM_CPU_OPCODE_ADDQ_L_DN_MATCH,     handle_addq_l_dn    },
    { AM_CPU_OPCODE_ADDQ_B_DN_MASK,     AM_CPU_OPCODE_ADDQ_B_DN_MATCH,     handle_addq_b_dn    },
    { AM_CPU_OPCODE_ADDQ_W_DN_MASK,     AM_CPU_OPCODE_ADDQ_W_DN_MATCH,     handle_addq_w_dn    },
    { AM_CPU_OPCODE_SUBQ_L_DN_MASK,     AM_CPU_OPCODE_SUBQ_L_DN_MATCH,     handle_subq_l_dn    },
    { AM_CPU_OPCODE_SUBQ_B_DN_MASK,     AM_CPU_OPCODE_SUBQ_B_DN_MATCH,     handle_subq_b_dn    },
    { AM_CPU_OPCODE_SUBQ_W_DN_MASK,     AM_CPU_OPCODE_SUBQ_W_DN_MATCH,     handle_subq_w_dn    },
    { AM_CPU_OPCODE_ADDQ_W_AN_MASK,     AM_CPU_OPCODE_ADDQ_W_AN_MATCH,     handle_addq_w_an    },
    { AM_CPU_OPCODE_ADDQ_L_AN_MASK,     AM_CPU_OPCODE_ADDQ_L_AN_MATCH,     handle_addq_l_an    },
    { AM_CPU_OPCODE_SUBQ_W_AN_MASK,     AM_CPU_OPCODE_SUBQ_W_AN_MATCH,     handle_subq_w_an    },
    { AM_CPU_OPCODE_SUBQ_L_AN_MASK,     AM_CPU_OPCODE_SUBQ_L_AN_MATCH,     handle_subq_l_an    },
    { AM_CPU_OPCODE_ADDQ_L_AI_MASK,     AM_CPU_OPCODE_ADDQ_L_AI_MATCH,     handle_addq_l_ai    },
    { AM_CPU_OPCODE_SUBQ_L_AI_MASK,     AM_CPU_OPCODE_SUBQ_L_AI_MATCH,     handle_subq_l_ai    },
    { AM_CPU_OPCODE_ADDQ_B_AI_MASK,     AM_CPU_OPCODE_ADDQ_B_AI_MATCH,     handle_addq_b_ai    },
    { AM_CPU_OPCODE_ADDQ_W_AI_MASK,     AM_CPU_OPCODE_ADDQ_W_AI_MATCH,     handle_addq_w_ai    },
    { AM_CPU_OPCODE_SUBQ_B_AI_MASK,     AM_CPU_OPCODE_SUBQ_B_AI_MATCH,     handle_subq_b_ai    },
    { AM_CPU_OPCODE_SUBQ_W_AI_MASK,     AM_CPU_OPCODE_SUBQ_W_AI_MATCH,     handle_subq_w_ai    },
    { AM_CPU_OPCODE_ADDQ_L_PI_MASK,     AM_CPU_OPCODE_ADDQ_L_PI_MATCH,     handle_addq_l_pi    },
    { AM_CPU_OPCODE_SUBQ_L_PI_MASK,     AM_CPU_OPCODE_SUBQ_L_PI_MATCH,     handle_subq_l_pi    },
    { AM_CPU_OPCODE_ADDQ_B_PI_MASK,     AM_CPU_OPCODE_ADDQ_B_PI_MATCH,     handle_addq_b_pi    },
    { AM_CPU_OPCODE_ADDQ_W_PI_MASK,     AM_CPU_OPCODE_ADDQ_W_PI_MATCH,     handle_addq_w_pi    },
    { AM_CPU_OPCODE_SUBQ_B_PI_MASK,     AM_CPU_OPCODE_SUBQ_B_PI_MATCH,     handle_subq_b_pi    },
    { AM_CPU_OPCODE_SUBQ_W_PI_MASK,     AM_CPU_OPCODE_SUBQ_W_PI_MATCH,     handle_subq_w_pi    },
    { AM_CPU_OPCODE_ADDQ_L_PD_MASK,     AM_CPU_OPCODE_ADDQ_L_PD_MATCH,     handle_addq_l_pd    },
    { AM_CPU_OPCODE_SUBQ_L_PD_MASK,     AM_CPU_OPCODE_SUBQ_L_PD_MATCH,     handle_subq_l_pd    },
    { AM_CPU_OPCODE_ADDQ_B_PD_MASK,     AM_CPU_OPCODE_ADDQ_B_PD_MATCH,     handle_addq_b_pd    },
    { AM_CPU_OPCODE_ADDQ_W_PD_MASK,     AM_CPU_OPCODE_ADDQ_W_PD_MATCH,     handle_addq_w_pd    },
    { AM_CPU_OPCODE_SUBQ_B_PD_MASK,     AM_CPU_OPCODE_SUBQ_B_PD_MATCH,     handle_subq_b_pd    },
    { AM_CPU_OPCODE_SUBQ_W_PD_MASK,     AM_CPU_OPCODE_SUBQ_W_PD_MATCH,     handle_subq_w_pd    },
    { AM_CPU_OPCODE_ADDQ_L_DI_MASK,     AM_CPU_OPCODE_ADDQ_L_DI_MATCH,     handle_addq_l_di    },
    { AM_CPU_OPCODE_SUBQ_L_DI_MASK,     AM_CPU_OPCODE_SUBQ_L_DI_MATCH,     handle_subq_l_di    },
    { AM_CPU_OPCODE_ADDQ_B_DI_MASK,     AM_CPU_OPCODE_ADDQ_B_DI_MATCH,     handle_addq_b_di    },
    { AM_CPU_OPCODE_ADDQ_W_DI_MASK,     AM_CPU_OPCODE_ADDQ_W_DI_MATCH,     handle_addq_w_di    },
    { AM_CPU_OPCODE_SUBQ_B_DI_MASK,     AM_CPU_OPCODE_SUBQ_B_DI_MATCH,     handle_subq_b_di    },
    { AM_CPU_OPCODE_SUBQ_W_DI_MASK,     AM_CPU_OPCODE_SUBQ_W_DI_MATCH,     handle_subq_w_di    },
    { AM_CPU_OPCODE_ADDQ_L_IX_MASK,     AM_CPU_OPCODE_ADDQ_L_IX_MATCH,     handle_addq_l_ix    },
    { AM_CPU_OPCODE_SUBQ_L_IX_MASK,     AM_CPU_OPCODE_SUBQ_L_IX_MATCH,     handle_subq_l_ix    },
    { AM_CPU_OPCODE_ADDQ_B_IX_MASK,     AM_CPU_OPCODE_ADDQ_B_IX_MATCH,     handle_addq_b_ix    },
    { AM_CPU_OPCODE_ADDQ_W_IX_MASK,     AM_CPU_OPCODE_ADDQ_W_IX_MATCH,     handle_addq_w_ix    },
    { AM_CPU_OPCODE_SUBQ_B_IX_MASK,     AM_CPU_OPCODE_SUBQ_B_IX_MATCH,     handle_subq_b_ix    },
    { AM_CPU_OPCODE_SUBQ_W_IX_MASK,     AM_CPU_OPCODE_SUBQ_W_IX_MATCH,     handle_subq_w_ix    },
    { AM_CPU_OPCODE_ADDQ_B_AW_MASK,     AM_CPU_OPCODE_ADDQ_B_AW_MATCH,     handle_addq_b_aw    },
    { AM_CPU_OPCODE_ADDQ_W_AW_MASK,     AM_CPU_OPCODE_ADDQ_W_AW_MATCH,     handle_addq_w_aw    },
    { AM_CPU_OPCODE_ADDQ_L_AW_MASK,     AM_CPU_OPCODE_ADDQ_L_AW_MATCH,     handle_addq_l_aw    },
    { AM_CPU_OPCODE_SUBQ_B_AW_MASK,     AM_CPU_OPCODE_SUBQ_B_AW_MATCH,     handle_subq_b_aw    },
    { AM_CPU_OPCODE_SUBQ_W_AW_MASK,     AM_CPU_OPCODE_SUBQ_W_AW_MATCH,     handle_subq_w_aw    },
    { AM_CPU_OPCODE_SUBQ_L_AW_MASK,     AM_CPU_OPCODE_SUBQ_L_AW_MATCH,     handle_subq_l_aw    },
    { AM_CPU_OPCODE_ADDQ_B_AL_MASK,     AM_CPU_OPCODE_ADDQ_B_AL_MATCH,     handle_addq_b_al    },
    { AM_CPU_OPCODE_ADDQ_W_AL_MASK,     AM_CPU_OPCODE_ADDQ_W_AL_MATCH,     handle_addq_w_al    },
    { AM_CPU_OPCODE_ADDQ_L_AL_MASK,     AM_CPU_OPCODE_ADDQ_L_AL_MATCH,     handle_addq_l_al    },
    { AM_CPU_OPCODE_SUBQ_B_AL_MASK,     AM_CPU_OPCODE_SUBQ_B_AL_MATCH,     handle_subq_b_al    },
    { AM_CPU_OPCODE_SUBQ_W_AL_MASK,     AM_CPU_OPCODE_SUBQ_W_AL_MATCH,     handle_subq_w_al    },
    { AM_CPU_OPCODE_SUBQ_L_AL_MASK,     AM_CPU_OPCODE_SUBQ_L_AL_MATCH,     handle_subq_l_al    },
    { AM_CPU_OPCODE_LEA_AI_MASK,        AM_CPU_OPCODE_LEA_AI_MATCH,        handle_lea_ai       },
    { AM_CPU_OPCODE_LEA_DI_MASK,        AM_CPU_OPCODE_LEA_DI_MATCH,        handle_lea_di       },
    { AM_CPU_OPCODE_LEA_IX_MASK,        AM_CPU_OPCODE_LEA_IX_MATCH,        handle_lea_ix       },
    { AM_CPU_OPCODE_LEA_AW_MASK,        AM_CPU_OPCODE_LEA_AW_MATCH,        handle_lea_aw       },
    { AM_CPU_OPCODE_LEA_AL_MASK,        AM_CPU_OPCODE_LEA_AL_MATCH,        handle_lea_al       },
    { AM_CPU_OPCODE_LEA_PCDI_MASK,      AM_CPU_OPCODE_LEA_PCDI_MATCH,      handle_lea_pcdi     },
    { AM_CPU_OPCODE_LEA_PCIX_MASK,      AM_CPU_OPCODE_LEA_PCIX_MATCH,      handle_lea_pcix     },
    { AM_CPU_OPCODE_PEA_AI_MASK,        AM_CPU_OPCODE_PEA_AI_MATCH,        handle_pea_ai       },
    { AM_CPU_OPCODE_PEA_DI_MASK,        AM_CPU_OPCODE_PEA_DI_MATCH,        handle_pea_di       },
    { AM_CPU_OPCODE_PEA_IX_MASK,        AM_CPU_OPCODE_PEA_IX_MATCH,        handle_pea_ix       },
    { AM_CPU_OPCODE_PEA_AW_MASK,        AM_CPU_OPCODE_PEA_AW_MATCH,        handle_pea_aw       },
    { AM_CPU_OPCODE_PEA_AL_MASK,        AM_CPU_OPCODE_PEA_AL_MATCH,        handle_pea_al       },
    { AM_CPU_OPCODE_PEA_PCDI_MASK,      AM_CPU_OPCODE_PEA_PCDI_MATCH,      handle_pea_pcdi     },
    { AM_CPU_OPCODE_PEA_PCIX_MASK,      AM_CPU_OPCODE_PEA_PCIX_MATCH,      handle_pea_pcix     },
    { AM_CPU_OPCODE_BTST_DN_DN_MASK,    AM_CPU_OPCODE_BTST_DN_DN_MATCH,    handle_btst_dn_dn   },
    { AM_CPU_OPCODE_BCHG_DN_DN_MASK,    AM_CPU_OPCODE_BCHG_DN_DN_MATCH,    handle_bchg_dn_dn   },
    { AM_CPU_OPCODE_BCLR_DN_DN_MASK,    AM_CPU_OPCODE_BCLR_DN_DN_MATCH,    handle_bclr_dn_dn   },
    { AM_CPU_OPCODE_BSET_DN_DN_MASK,    AM_CPU_OPCODE_BSET_DN_DN_MATCH,    handle_bset_dn_dn   },
    { AM_CPU_OPCODE_BTST_IMM_DN_MASK,   AM_CPU_OPCODE_BTST_IMM_DN_MATCH,   handle_btst_imm_dn  },
    { AM_CPU_OPCODE_BCHG_IMM_DN_MASK,   AM_CPU_OPCODE_BCHG_IMM_DN_MATCH,   handle_bchg_imm_dn  },
    { AM_CPU_OPCODE_BCLR_IMM_DN_MASK,   AM_CPU_OPCODE_BCLR_IMM_DN_MATCH,   handle_bclr_imm_dn  },
    { AM_CPU_OPCODE_BSET_IMM_DN_MASK,   AM_CPU_OPCODE_BSET_IMM_DN_MATCH,   handle_bset_imm_dn  },
    { AM_CPU_OPCODE_BTST_AI_MASK,       AM_CPU_OPCODE_BTST_AI_MATCH,       handle_btst_ai      },
    { AM_CPU_OPCODE_BCHG_AI_MASK,       AM_CPU_OPCODE_BCHG_AI_MATCH,       handle_bchg_ai      },
    { AM_CPU_OPCODE_BCLR_AI_MASK,       AM_CPU_OPCODE_BCLR_AI_MATCH,       handle_bclr_ai      },
    { AM_CPU_OPCODE_BSET_AI_MASK,       AM_CPU_OPCODE_BSET_AI_MATCH,       handle_bset_ai      },
    { AM_CPU_OPCODE_BTST_PI_MASK,       AM_CPU_OPCODE_BTST_PI_MATCH,       handle_btst_pi      },
    { AM_CPU_OPCODE_BTST_PD_MASK,       AM_CPU_OPCODE_BTST_PD_MATCH,       handle_btst_pd      },
    { AM_CPU_OPCODE_BTST_DI_MASK,       AM_CPU_OPCODE_BTST_DI_MATCH,       handle_btst_di      },
    { AM_CPU_OPCODE_BTST_IX_MASK,       AM_CPU_OPCODE_BTST_IX_MATCH,       handle_btst_ix      },
    { AM_CPU_OPCODE_BTST_AW_MASK,       AM_CPU_OPCODE_BTST_AW_MATCH,       handle_btst_aw      },
    { AM_CPU_OPCODE_BTST_AL_MASK,       AM_CPU_OPCODE_BTST_AL_MATCH,       handle_btst_al      },
    { AM_CPU_OPCODE_BCHG_PI_MASK,       AM_CPU_OPCODE_BCHG_PI_MATCH,       handle_bchg_pi      },
    { AM_CPU_OPCODE_BCHG_PD_MASK,       AM_CPU_OPCODE_BCHG_PD_MATCH,       handle_bchg_pd      },
    { AM_CPU_OPCODE_BCHG_DI_MASK,       AM_CPU_OPCODE_BCHG_DI_MATCH,       handle_bchg_di      },
    { AM_CPU_OPCODE_BCHG_IX_MASK,       AM_CPU_OPCODE_BCHG_IX_MATCH,       handle_bchg_ix      },
    { AM_CPU_OPCODE_BCHG_AW_MASK,       AM_CPU_OPCODE_BCHG_AW_MATCH,       handle_bchg_aw      },
    { AM_CPU_OPCODE_BCHG_AL_MASK,       AM_CPU_OPCODE_BCHG_AL_MATCH,       handle_bchg_al      },
    { AM_CPU_OPCODE_BCLR_PI_MASK,       AM_CPU_OPCODE_BCLR_PI_MATCH,       handle_bclr_pi      },
    { AM_CPU_OPCODE_BCLR_PD_MASK,       AM_CPU_OPCODE_BCLR_PD_MATCH,       handle_bclr_pd      },
    { AM_CPU_OPCODE_BCLR_DI_MASK,       AM_CPU_OPCODE_BCLR_DI_MATCH,       handle_bclr_di      },
    { AM_CPU_OPCODE_BCLR_IX_MASK,       AM_CPU_OPCODE_BCLR_IX_MATCH,       handle_bclr_ix      },
    { AM_CPU_OPCODE_BCLR_AW_MASK,       AM_CPU_OPCODE_BCLR_AW_MATCH,       handle_bclr_aw      },
    { AM_CPU_OPCODE_BCLR_AL_MASK,       AM_CPU_OPCODE_BCLR_AL_MATCH,       handle_bclr_al      },
    { AM_CPU_OPCODE_BSET_PI_MASK,       AM_CPU_OPCODE_BSET_PI_MATCH,       handle_bset_pi      },
    { AM_CPU_OPCODE_BSET_PD_MASK,       AM_CPU_OPCODE_BSET_PD_MATCH,       handle_bset_pd      },
    { AM_CPU_OPCODE_BSET_DI_MASK,       AM_CPU_OPCODE_BSET_DI_MATCH,       handle_bset_di      },
    { AM_CPU_OPCODE_BSET_IX_MASK,       AM_CPU_OPCODE_BSET_IX_MATCH,       handle_bset_ix      },
    { AM_CPU_OPCODE_BSET_AW_MASK,       AM_CPU_OPCODE_BSET_AW_MATCH,       handle_bset_aw      },
    { AM_CPU_OPCODE_BSET_AL_MASK,       AM_CPU_OPCODE_BSET_AL_MATCH,       handle_bset_al      },
    { AM_CPU_OPCODE_BTST_IMM_AI_MASK,   AM_CPU_OPCODE_BTST_IMM_AI_MATCH,   handle_btst_imm_ai  },
    { AM_CPU_OPCODE_BCHG_IMM_AI_MASK,   AM_CPU_OPCODE_BCHG_IMM_AI_MATCH,   handle_bchg_imm_ai  },
    { AM_CPU_OPCODE_BCLR_IMM_AI_MASK,   AM_CPU_OPCODE_BCLR_IMM_AI_MATCH,   handle_bclr_imm_ai  },
    { AM_CPU_OPCODE_BSET_IMM_AI_MASK,   AM_CPU_OPCODE_BSET_IMM_AI_MATCH,   handle_bset_imm_ai  },
    { AM_CPU_OPCODE_BTST_IMM_PI_MASK,   AM_CPU_OPCODE_BTST_IMM_PI_MATCH,   handle_btst_imm_pi  },
    { AM_CPU_OPCODE_BTST_IMM_PD_MASK,   AM_CPU_OPCODE_BTST_IMM_PD_MATCH,   handle_btst_imm_pd  },
    { AM_CPU_OPCODE_BTST_IMM_DI_MASK,   AM_CPU_OPCODE_BTST_IMM_DI_MATCH,   handle_btst_imm_di  },
    { AM_CPU_OPCODE_BTST_IMM_IX_MASK,   AM_CPU_OPCODE_BTST_IMM_IX_MATCH,   handle_btst_imm_ix  },
    { AM_CPU_OPCODE_BTST_IMM_AW_MASK,   AM_CPU_OPCODE_BTST_IMM_AW_MATCH,   handle_btst_imm_aw  },
    { AM_CPU_OPCODE_BTST_IMM_AL_MASK,   AM_CPU_OPCODE_BTST_IMM_AL_MATCH,   handle_btst_imm_al  },
    { AM_CPU_OPCODE_BCHG_IMM_PI_MASK,   AM_CPU_OPCODE_BCHG_IMM_PI_MATCH,   handle_bchg_imm_pi  },
    { AM_CPU_OPCODE_BCHG_IMM_PD_MASK,   AM_CPU_OPCODE_BCHG_IMM_PD_MATCH,   handle_bchg_imm_pd  },
    { AM_CPU_OPCODE_BCHG_IMM_DI_MASK,   AM_CPU_OPCODE_BCHG_IMM_DI_MATCH,   handle_bchg_imm_di  },
    { AM_CPU_OPCODE_BCHG_IMM_IX_MASK,   AM_CPU_OPCODE_BCHG_IMM_IX_MATCH,   handle_bchg_imm_ix  },
    { AM_CPU_OPCODE_BCHG_IMM_AW_MASK,   AM_CPU_OPCODE_BCHG_IMM_AW_MATCH,   handle_bchg_imm_aw  },
    { AM_CPU_OPCODE_BCHG_IMM_AL_MASK,   AM_CPU_OPCODE_BCHG_IMM_AL_MATCH,   handle_bchg_imm_al  },
    { AM_CPU_OPCODE_BCLR_IMM_PI_MASK,   AM_CPU_OPCODE_BCLR_IMM_PI_MATCH,   handle_bclr_imm_pi  },
    { AM_CPU_OPCODE_BCLR_IMM_PD_MASK,   AM_CPU_OPCODE_BCLR_IMM_PD_MATCH,   handle_bclr_imm_pd  },
    { AM_CPU_OPCODE_BCLR_IMM_DI_MASK,   AM_CPU_OPCODE_BCLR_IMM_DI_MATCH,   handle_bclr_imm_di  },
    { AM_CPU_OPCODE_BCLR_IMM_IX_MASK,   AM_CPU_OPCODE_BCLR_IMM_IX_MATCH,   handle_bclr_imm_ix  },
    { AM_CPU_OPCODE_BCLR_IMM_AW_MASK,   AM_CPU_OPCODE_BCLR_IMM_AW_MATCH,   handle_bclr_imm_aw  },
    { AM_CPU_OPCODE_BCLR_IMM_AL_MASK,   AM_CPU_OPCODE_BCLR_IMM_AL_MATCH,   handle_bclr_imm_al  },
    { AM_CPU_OPCODE_BSET_IMM_PI_MASK,   AM_CPU_OPCODE_BSET_IMM_PI_MATCH,   handle_bset_imm_pi  },
    { AM_CPU_OPCODE_BSET_IMM_PD_MASK,   AM_CPU_OPCODE_BSET_IMM_PD_MATCH,   handle_bset_imm_pd  },
    { AM_CPU_OPCODE_BSET_IMM_DI_MASK,   AM_CPU_OPCODE_BSET_IMM_DI_MATCH,   handle_bset_imm_di  },
    { AM_CPU_OPCODE_BSET_IMM_IX_MASK,   AM_CPU_OPCODE_BSET_IMM_IX_MATCH,   handle_bset_imm_ix  },
    { AM_CPU_OPCODE_BSET_IMM_AW_MASK,   AM_CPU_OPCODE_BSET_IMM_AW_MATCH,   handle_bset_imm_aw  },
    { AM_CPU_OPCODE_BSET_IMM_AL_MASK,   AM_CPU_OPCODE_BSET_IMM_AL_MATCH,   handle_bset_imm_al  },
    { AM_CPU_OPCODE_BTST_PCDI_MASK,     AM_CPU_OPCODE_BTST_PCDI_MATCH,     handle_btst_pcdi     },
    { AM_CPU_OPCODE_BTST_PCIX_MASK,     AM_CPU_OPCODE_BTST_PCIX_MATCH,     handle_btst_pcix     },
    { AM_CPU_OPCODE_BTST_IMM_PCDI_MASK, AM_CPU_OPCODE_BTST_IMM_PCDI_MATCH, handle_btst_imm_pcdi },
    { AM_CPU_OPCODE_BTST_IMM_PCIX_MASK, AM_CPU_OPCODE_BTST_IMM_PCIX_MATCH, handle_btst_imm_pcix },
    { AM_CPU_OPCODE_ASL_L_DN_MASK,      AM_CPU_OPCODE_ASL_L_DN_MATCH,      handle_asl_l_dn     },
    { AM_CPU_OPCODE_ASR_L_DN_MASK,      AM_CPU_OPCODE_ASR_L_DN_MATCH,      handle_asr_l_dn     },
    { AM_CPU_OPCODE_LSL_L_DN_MASK,      AM_CPU_OPCODE_LSL_L_DN_MATCH,      handle_lsl_l_dn     },
    { AM_CPU_OPCODE_LSR_L_DN_MASK,      AM_CPU_OPCODE_LSR_L_DN_MATCH,      handle_lsr_l_dn     },
    { AM_CPU_OPCODE_ROL_L_DN_MASK,      AM_CPU_OPCODE_ROL_L_DN_MATCH,      handle_rol_l_dn     },
    { AM_CPU_OPCODE_ROR_L_DN_MASK,      AM_CPU_OPCODE_ROR_L_DN_MATCH,      handle_ror_l_dn     },
    { AM_CPU_OPCODE_ROXL_L_DN_MASK,     AM_CPU_OPCODE_ROXL_L_DN_MATCH,     handle_roxl_l_dn    },
    { AM_CPU_OPCODE_ROXR_L_DN_MASK,     AM_CPU_OPCODE_ROXR_L_DN_MATCH,     handle_roxr_l_dn    },
    { AM_CPU_OPCODE_ASL_L_DN_R_MASK,    AM_CPU_OPCODE_ASL_L_DN_R_MATCH,    handle_asl_l_dn_r   },
    { AM_CPU_OPCODE_ASR_L_DN_R_MASK,    AM_CPU_OPCODE_ASR_L_DN_R_MATCH,    handle_asr_l_dn_r   },
    { AM_CPU_OPCODE_LSL_L_DN_R_MASK,    AM_CPU_OPCODE_LSL_L_DN_R_MATCH,    handle_lsl_l_dn_r   },
    { AM_CPU_OPCODE_LSR_L_DN_R_MASK,    AM_CPU_OPCODE_LSR_L_DN_R_MATCH,    handle_lsr_l_dn_r   },
    { AM_CPU_OPCODE_ROL_L_DN_R_MASK,    AM_CPU_OPCODE_ROL_L_DN_R_MATCH,    handle_rol_l_dn_r   },
    { AM_CPU_OPCODE_ROR_L_DN_R_MASK,    AM_CPU_OPCODE_ROR_L_DN_R_MATCH,    handle_ror_l_dn_r   },
    { AM_CPU_OPCODE_ROXL_L_DN_R_MASK,   AM_CPU_OPCODE_ROXL_L_DN_R_MATCH,   handle_roxl_l_dn_r  },
    { AM_CPU_OPCODE_ROXR_L_DN_R_MASK,   AM_CPU_OPCODE_ROXR_L_DN_R_MATCH,   handle_roxr_l_dn_r  },
    { AM_CPU_OPCODE_ASL_B_DN_MASK,      AM_CPU_OPCODE_ASL_B_DN_MATCH,      handle_asl_b_dn      },
    { AM_CPU_OPCODE_ASL_W_DN_MASK,      AM_CPU_OPCODE_ASL_W_DN_MATCH,      handle_asl_w_dn      },
    { AM_CPU_OPCODE_ASR_B_DN_MASK,      AM_CPU_OPCODE_ASR_B_DN_MATCH,      handle_asr_b_dn      },
    { AM_CPU_OPCODE_ASR_W_DN_MASK,      AM_CPU_OPCODE_ASR_W_DN_MATCH,      handle_asr_w_dn      },
    { AM_CPU_OPCODE_LSL_B_DN_MASK,      AM_CPU_OPCODE_LSL_B_DN_MATCH,      handle_lsl_b_dn      },
    { AM_CPU_OPCODE_LSL_W_DN_MASK,      AM_CPU_OPCODE_LSL_W_DN_MATCH,      handle_lsl_w_dn      },
    { AM_CPU_OPCODE_LSR_B_DN_MASK,      AM_CPU_OPCODE_LSR_B_DN_MATCH,      handle_lsr_b_dn      },
    { AM_CPU_OPCODE_LSR_W_DN_MASK,      AM_CPU_OPCODE_LSR_W_DN_MATCH,      handle_lsr_w_dn      },
    { AM_CPU_OPCODE_ROL_B_DN_MASK,      AM_CPU_OPCODE_ROL_B_DN_MATCH,      handle_rol_b_dn      },
    { AM_CPU_OPCODE_ROL_W_DN_MASK,      AM_CPU_OPCODE_ROL_W_DN_MATCH,      handle_rol_w_dn      },
    { AM_CPU_OPCODE_ROR_B_DN_MASK,      AM_CPU_OPCODE_ROR_B_DN_MATCH,      handle_ror_b_dn      },
    { AM_CPU_OPCODE_ROR_W_DN_MASK,      AM_CPU_OPCODE_ROR_W_DN_MATCH,      handle_ror_w_dn      },
    { AM_CPU_OPCODE_ROXL_B_DN_MASK,     AM_CPU_OPCODE_ROXL_B_DN_MATCH,     handle_roxl_b_dn     },
    { AM_CPU_OPCODE_ROXL_W_DN_MASK,     AM_CPU_OPCODE_ROXL_W_DN_MATCH,     handle_roxl_w_dn     },
    { AM_CPU_OPCODE_ROXR_B_DN_MASK,     AM_CPU_OPCODE_ROXR_B_DN_MATCH,     handle_roxr_b_dn     },
    { AM_CPU_OPCODE_ROXR_W_DN_MASK,     AM_CPU_OPCODE_ROXR_W_DN_MATCH,     handle_roxr_w_dn     },
    { AM_CPU_OPCODE_ASL_B_DN_R_MASK,    AM_CPU_OPCODE_ASL_B_DN_R_MATCH,    handle_asl_b_dn_r    },
    { AM_CPU_OPCODE_ASL_W_DN_R_MASK,    AM_CPU_OPCODE_ASL_W_DN_R_MATCH,    handle_asl_w_dn_r    },
    { AM_CPU_OPCODE_ASR_B_DN_R_MASK,    AM_CPU_OPCODE_ASR_B_DN_R_MATCH,    handle_asr_b_dn_r    },
    { AM_CPU_OPCODE_ASR_W_DN_R_MASK,    AM_CPU_OPCODE_ASR_W_DN_R_MATCH,    handle_asr_w_dn_r    },
    { AM_CPU_OPCODE_LSL_B_DN_R_MASK,    AM_CPU_OPCODE_LSL_B_DN_R_MATCH,    handle_lsl_b_dn_r    },
    { AM_CPU_OPCODE_LSL_W_DN_R_MASK,    AM_CPU_OPCODE_LSL_W_DN_R_MATCH,    handle_lsl_w_dn_r    },
    { AM_CPU_OPCODE_LSR_B_DN_R_MASK,    AM_CPU_OPCODE_LSR_B_DN_R_MATCH,    handle_lsr_b_dn_r    },
    { AM_CPU_OPCODE_LSR_W_DN_R_MASK,    AM_CPU_OPCODE_LSR_W_DN_R_MATCH,    handle_lsr_w_dn_r    },
    { AM_CPU_OPCODE_ROL_B_DN_R_MASK,    AM_CPU_OPCODE_ROL_B_DN_R_MATCH,    handle_rol_b_dn_r    },
    { AM_CPU_OPCODE_ROL_W_DN_R_MASK,    AM_CPU_OPCODE_ROL_W_DN_R_MATCH,    handle_rol_w_dn_r    },
    { AM_CPU_OPCODE_ROR_B_DN_R_MASK,    AM_CPU_OPCODE_ROR_B_DN_R_MATCH,    handle_ror_b_dn_r    },
    { AM_CPU_OPCODE_ROR_W_DN_R_MASK,    AM_CPU_OPCODE_ROR_W_DN_R_MATCH,    handle_ror_w_dn_r    },
    { AM_CPU_OPCODE_ROXL_B_DN_R_MASK,   AM_CPU_OPCODE_ROXL_B_DN_R_MATCH,   handle_roxl_b_dn_r   },
    { AM_CPU_OPCODE_ROXL_W_DN_R_MASK,   AM_CPU_OPCODE_ROXL_W_DN_R_MATCH,   handle_roxl_w_dn_r   },
    { AM_CPU_OPCODE_ROXR_B_DN_R_MASK,   AM_CPU_OPCODE_ROXR_B_DN_R_MATCH,   handle_roxr_b_dn_r   },
    { AM_CPU_OPCODE_ROXR_W_DN_R_MASK,   AM_CPU_OPCODE_ROXR_W_DN_R_MATCH,   handle_roxr_w_dn_r   },
    { AM_CPU_OPCODE_TST_B_MASK,         AM_CPU_OPCODE_TST_B_MATCH,         handle_tst_b         },
    { AM_CPU_OPCODE_TST_W_MASK,         AM_CPU_OPCODE_TST_W_MATCH,         handle_tst_w         },
    { AM_CPU_OPCODE_TST_L_MASK,         AM_CPU_OPCODE_TST_L_MATCH,         handle_tst_l         },
    { AM_CPU_OPCODE_MOVEA_W_DN_MASK,    AM_CPU_OPCODE_MOVEA_W_DN_MATCH,    handle_movea_w_dn    },
    { AM_CPU_OPCODE_MOVEA_W_AN_MASK,    AM_CPU_OPCODE_MOVEA_W_AN_MATCH,    handle_movea_w_an    },
    { AM_CPU_OPCODE_MOVEA_W_AI_MASK,    AM_CPU_OPCODE_MOVEA_W_AI_MATCH,    handle_movea_w_ai    },
    { AM_CPU_OPCODE_MOVEA_W_PI_MASK,    AM_CPU_OPCODE_MOVEA_W_PI_MATCH,    handle_movea_w_pi    },
    { AM_CPU_OPCODE_MOVEA_W_PD_MASK,    AM_CPU_OPCODE_MOVEA_W_PD_MATCH,    handle_movea_w_pd    },
    { AM_CPU_OPCODE_MOVEA_W_DI_MASK,    AM_CPU_OPCODE_MOVEA_W_DI_MATCH,    handle_movea_w_di    },
    { AM_CPU_OPCODE_MOVEA_W_IX_MASK,    AM_CPU_OPCODE_MOVEA_W_IX_MATCH,    handle_movea_w_ix    },
    { AM_CPU_OPCODE_MOVEA_W_AW_MASK,    AM_CPU_OPCODE_MOVEA_W_AW_MATCH,    handle_movea_w_aw    },
    { AM_CPU_OPCODE_MOVEA_W_AL_MASK,    AM_CPU_OPCODE_MOVEA_W_AL_MATCH,    handle_movea_w_al    },
    { AM_CPU_OPCODE_MOVEA_W_PCDI_MASK,  AM_CPU_OPCODE_MOVEA_W_PCDI_MATCH,  handle_movea_w_pcdi  },
    { AM_CPU_OPCODE_MOVEA_W_PCIX_MASK,  AM_CPU_OPCODE_MOVEA_W_PCIX_MATCH,  handle_movea_w_pcix  },
    { AM_CPU_OPCODE_MOVEA_W_IMM_MASK,   AM_CPU_OPCODE_MOVEA_W_IMM_MATCH,   handle_movea_w_imm   },
    { AM_CPU_OPCODE_MOVEA_L_DN_MASK,    AM_CPU_OPCODE_MOVEA_L_DN_MATCH,    handle_movea_l_dn    },
    { AM_CPU_OPCODE_MOVEA_L_AN_MASK,    AM_CPU_OPCODE_MOVEA_L_AN_MATCH,    handle_movea_l_an    },
    { AM_CPU_OPCODE_MOVEA_L_AI_MASK,    AM_CPU_OPCODE_MOVEA_L_AI_MATCH,    handle_movea_l_ai    },
    { AM_CPU_OPCODE_MOVEA_L_PI_MASK,    AM_CPU_OPCODE_MOVEA_L_PI_MATCH,    handle_movea_l_pi    },
    { AM_CPU_OPCODE_MOVEA_L_PD_MASK,    AM_CPU_OPCODE_MOVEA_L_PD_MATCH,    handle_movea_l_pd    },
    { AM_CPU_OPCODE_MOVEA_L_DI_MASK,    AM_CPU_OPCODE_MOVEA_L_DI_MATCH,    handle_movea_l_di    },
    { AM_CPU_OPCODE_MOVEA_L_IX_MASK,    AM_CPU_OPCODE_MOVEA_L_IX_MATCH,    handle_movea_l_ix    },
    { AM_CPU_OPCODE_MOVEA_L_AW_MASK,    AM_CPU_OPCODE_MOVEA_L_AW_MATCH,    handle_movea_l_aw    },
    { AM_CPU_OPCODE_MOVEA_L_AL_MASK,    AM_CPU_OPCODE_MOVEA_L_AL_MATCH,    handle_movea_l_al    },
    { AM_CPU_OPCODE_MOVEA_L_PCDI_MASK,  AM_CPU_OPCODE_MOVEA_L_PCDI_MATCH,  handle_movea_l_pcdi  },
    { AM_CPU_OPCODE_MOVEA_L_PCIX_MASK,  AM_CPU_OPCODE_MOVEA_L_PCIX_MATCH,  handle_movea_l_pcix  },
    { AM_CPU_OPCODE_MOVEA_L_IMM_MASK,   AM_CPU_OPCODE_MOVEA_L_IMM_MATCH,   handle_movea_l_imm   },
    { AM_CPU_OPCODE_ADDA_W_DN_MASK, AM_CPU_OPCODE_ADDA_W_DN_MATCH, handle_adda_w_dn },
    { AM_CPU_OPCODE_ADDA_W_AN_MASK, AM_CPU_OPCODE_ADDA_W_AN_MATCH, handle_adda_w_an },
    { AM_CPU_OPCODE_ADDA_W_AI_MASK, AM_CPU_OPCODE_ADDA_W_AI_MATCH, handle_adda_w_ai },
    { AM_CPU_OPCODE_ADDA_W_PI_MASK, AM_CPU_OPCODE_ADDA_W_PI_MATCH, handle_adda_w_pi },
    { AM_CPU_OPCODE_ADDA_W_PD_MASK, AM_CPU_OPCODE_ADDA_W_PD_MATCH, handle_adda_w_pd },
    { AM_CPU_OPCODE_ADDA_W_DI_MASK, AM_CPU_OPCODE_ADDA_W_DI_MATCH, handle_adda_w_di },
    { AM_CPU_OPCODE_ADDA_W_IX_MASK, AM_CPU_OPCODE_ADDA_W_IX_MATCH, handle_adda_w_ix },
    { AM_CPU_OPCODE_ADDA_W_AW_MASK, AM_CPU_OPCODE_ADDA_W_AW_MATCH, handle_adda_w_aw },
    { AM_CPU_OPCODE_ADDA_W_AL_MASK, AM_CPU_OPCODE_ADDA_W_AL_MATCH, handle_adda_w_al },
    { AM_CPU_OPCODE_ADDA_W_PCDI_MASK, AM_CPU_OPCODE_ADDA_W_PCDI_MATCH, handle_adda_w_pcdi },
    { AM_CPU_OPCODE_ADDA_W_PCIX_MASK, AM_CPU_OPCODE_ADDA_W_PCIX_MATCH, handle_adda_w_pcix },
    { AM_CPU_OPCODE_ADDA_W_IMM_MASK, AM_CPU_OPCODE_ADDA_W_IMM_MATCH, handle_adda_w_imm },
    { AM_CPU_OPCODE_ADDA_L_DN_MASK, AM_CPU_OPCODE_ADDA_L_DN_MATCH, handle_adda_l_dn },
    { AM_CPU_OPCODE_ADDA_L_AN_MASK, AM_CPU_OPCODE_ADDA_L_AN_MATCH, handle_adda_l_an },
    { AM_CPU_OPCODE_ADDA_L_AI_MASK, AM_CPU_OPCODE_ADDA_L_AI_MATCH, handle_adda_l_ai },
    { AM_CPU_OPCODE_ADDA_L_PI_MASK, AM_CPU_OPCODE_ADDA_L_PI_MATCH, handle_adda_l_pi },
    { AM_CPU_OPCODE_ADDA_L_PD_MASK, AM_CPU_OPCODE_ADDA_L_PD_MATCH, handle_adda_l_pd },
    { AM_CPU_OPCODE_ADDA_L_DI_MASK, AM_CPU_OPCODE_ADDA_L_DI_MATCH, handle_adda_l_di },
    { AM_CPU_OPCODE_ADDA_L_IX_MASK, AM_CPU_OPCODE_ADDA_L_IX_MATCH, handle_adda_l_ix },
    { AM_CPU_OPCODE_ADDA_L_AW_MASK, AM_CPU_OPCODE_ADDA_L_AW_MATCH, handle_adda_l_aw },
    { AM_CPU_OPCODE_ADDA_L_AL_MASK, AM_CPU_OPCODE_ADDA_L_AL_MATCH, handle_adda_l_al },
    { AM_CPU_OPCODE_ADDA_L_PCDI_MASK, AM_CPU_OPCODE_ADDA_L_PCDI_MATCH, handle_adda_l_pcdi },
    { AM_CPU_OPCODE_ADDA_L_PCIX_MASK, AM_CPU_OPCODE_ADDA_L_PCIX_MATCH, handle_adda_l_pcix },
    { AM_CPU_OPCODE_ADDA_L_IMM_MASK, AM_CPU_OPCODE_ADDA_L_IMM_MATCH, handle_adda_l_imm },
    { AM_CPU_OPCODE_SUBA_W_DN_MASK, AM_CPU_OPCODE_SUBA_W_DN_MATCH, handle_suba_w_dn },
    { AM_CPU_OPCODE_SUBA_W_AN_MASK, AM_CPU_OPCODE_SUBA_W_AN_MATCH, handle_suba_w_an },
    { AM_CPU_OPCODE_SUBA_W_AI_MASK, AM_CPU_OPCODE_SUBA_W_AI_MATCH, handle_suba_w_ai },
    { AM_CPU_OPCODE_SUBA_W_PI_MASK, AM_CPU_OPCODE_SUBA_W_PI_MATCH, handle_suba_w_pi },
    { AM_CPU_OPCODE_SUBA_W_PD_MASK, AM_CPU_OPCODE_SUBA_W_PD_MATCH, handle_suba_w_pd },
    { AM_CPU_OPCODE_SUBA_W_DI_MASK, AM_CPU_OPCODE_SUBA_W_DI_MATCH, handle_suba_w_di },
    { AM_CPU_OPCODE_SUBA_W_IX_MASK, AM_CPU_OPCODE_SUBA_W_IX_MATCH, handle_suba_w_ix },
    { AM_CPU_OPCODE_SUBA_W_AW_MASK, AM_CPU_OPCODE_SUBA_W_AW_MATCH, handle_suba_w_aw },
    { AM_CPU_OPCODE_SUBA_W_AL_MASK, AM_CPU_OPCODE_SUBA_W_AL_MATCH, handle_suba_w_al },
    { AM_CPU_OPCODE_SUBA_W_PCDI_MASK, AM_CPU_OPCODE_SUBA_W_PCDI_MATCH, handle_suba_w_pcdi },
    { AM_CPU_OPCODE_SUBA_W_PCIX_MASK, AM_CPU_OPCODE_SUBA_W_PCIX_MATCH, handle_suba_w_pcix },
    { AM_CPU_OPCODE_SUBA_W_IMM_MASK, AM_CPU_OPCODE_SUBA_W_IMM_MATCH, handle_suba_w_imm },
    { AM_CPU_OPCODE_SUBA_L_DN_MASK, AM_CPU_OPCODE_SUBA_L_DN_MATCH, handle_suba_l_dn },
    { AM_CPU_OPCODE_SUBA_L_AN_MASK, AM_CPU_OPCODE_SUBA_L_AN_MATCH, handle_suba_l_an },
    { AM_CPU_OPCODE_SUBA_L_AI_MASK, AM_CPU_OPCODE_SUBA_L_AI_MATCH, handle_suba_l_ai },
    { AM_CPU_OPCODE_SUBA_L_PI_MASK, AM_CPU_OPCODE_SUBA_L_PI_MATCH, handle_suba_l_pi },
    { AM_CPU_OPCODE_SUBA_L_PD_MASK, AM_CPU_OPCODE_SUBA_L_PD_MATCH, handle_suba_l_pd },
    { AM_CPU_OPCODE_SUBA_L_DI_MASK, AM_CPU_OPCODE_SUBA_L_DI_MATCH, handle_suba_l_di },
    { AM_CPU_OPCODE_SUBA_L_IX_MASK, AM_CPU_OPCODE_SUBA_L_IX_MATCH, handle_suba_l_ix },
    { AM_CPU_OPCODE_SUBA_L_AW_MASK, AM_CPU_OPCODE_SUBA_L_AW_MATCH, handle_suba_l_aw },
    { AM_CPU_OPCODE_SUBA_L_AL_MASK, AM_CPU_OPCODE_SUBA_L_AL_MATCH, handle_suba_l_al },
    { AM_CPU_OPCODE_SUBA_L_PCDI_MASK, AM_CPU_OPCODE_SUBA_L_PCDI_MATCH, handle_suba_l_pcdi },
    { AM_CPU_OPCODE_SUBA_L_PCIX_MASK, AM_CPU_OPCODE_SUBA_L_PCIX_MATCH, handle_suba_l_pcix },
    { AM_CPU_OPCODE_SUBA_L_IMM_MASK, AM_CPU_OPCODE_SUBA_L_IMM_MATCH, handle_suba_l_imm },
    { AM_CPU_OPCODE_CMPA_W_DN_MASK, AM_CPU_OPCODE_CMPA_W_DN_MATCH, handle_cmpa_w_dn },
    { AM_CPU_OPCODE_CMPA_W_AN_MASK, AM_CPU_OPCODE_CMPA_W_AN_MATCH, handle_cmpa_w_an },
    { AM_CPU_OPCODE_CMPA_W_AI_MASK, AM_CPU_OPCODE_CMPA_W_AI_MATCH, handle_cmpa_w_ai },
    { AM_CPU_OPCODE_CMPA_W_PI_MASK, AM_CPU_OPCODE_CMPA_W_PI_MATCH, handle_cmpa_w_pi },
    { AM_CPU_OPCODE_CMPA_W_PD_MASK, AM_CPU_OPCODE_CMPA_W_PD_MATCH, handle_cmpa_w_pd },
    { AM_CPU_OPCODE_CMPA_W_DI_MASK, AM_CPU_OPCODE_CMPA_W_DI_MATCH, handle_cmpa_w_di },
    { AM_CPU_OPCODE_CMPA_W_IX_MASK, AM_CPU_OPCODE_CMPA_W_IX_MATCH, handle_cmpa_w_ix },
    { AM_CPU_OPCODE_CMPA_W_AW_MASK, AM_CPU_OPCODE_CMPA_W_AW_MATCH, handle_cmpa_w_aw },
    { AM_CPU_OPCODE_CMPA_W_AL_MASK, AM_CPU_OPCODE_CMPA_W_AL_MATCH, handle_cmpa_w_al },
    { AM_CPU_OPCODE_CMPA_W_PCDI_MASK, AM_CPU_OPCODE_CMPA_W_PCDI_MATCH, handle_cmpa_w_pcdi },
    { AM_CPU_OPCODE_CMPA_W_PCIX_MASK, AM_CPU_OPCODE_CMPA_W_PCIX_MATCH, handle_cmpa_w_pcix },
    { AM_CPU_OPCODE_CMPA_W_IMM_MASK, AM_CPU_OPCODE_CMPA_W_IMM_MATCH, handle_cmpa_w_imm },
    { AM_CPU_OPCODE_CMPA_L_DN_MASK, AM_CPU_OPCODE_CMPA_L_DN_MATCH, handle_cmpa_l_dn },
    { AM_CPU_OPCODE_CMPA_L_AN_MASK, AM_CPU_OPCODE_CMPA_L_AN_MATCH, handle_cmpa_l_an },
    { AM_CPU_OPCODE_CMPA_L_AI_MASK, AM_CPU_OPCODE_CMPA_L_AI_MATCH, handle_cmpa_l_ai },
    { AM_CPU_OPCODE_CMPA_L_PI_MASK, AM_CPU_OPCODE_CMPA_L_PI_MATCH, handle_cmpa_l_pi },
    { AM_CPU_OPCODE_CMPA_L_PD_MASK, AM_CPU_OPCODE_CMPA_L_PD_MATCH, handle_cmpa_l_pd },
    { AM_CPU_OPCODE_CMPA_L_DI_MASK, AM_CPU_OPCODE_CMPA_L_DI_MATCH, handle_cmpa_l_di },
    { AM_CPU_OPCODE_CMPA_L_IX_MASK, AM_CPU_OPCODE_CMPA_L_IX_MATCH, handle_cmpa_l_ix },
    { AM_CPU_OPCODE_CMPA_L_AW_MASK, AM_CPU_OPCODE_CMPA_L_AW_MATCH, handle_cmpa_l_aw },
    { AM_CPU_OPCODE_CMPA_L_AL_MASK, AM_CPU_OPCODE_CMPA_L_AL_MATCH, handle_cmpa_l_al },
    { AM_CPU_OPCODE_CMPA_L_PCDI_MASK, AM_CPU_OPCODE_CMPA_L_PCDI_MATCH, handle_cmpa_l_pcdi },
    { AM_CPU_OPCODE_CMPA_L_PCIX_MASK, AM_CPU_OPCODE_CMPA_L_PCIX_MATCH, handle_cmpa_l_pcix },
    { AM_CPU_OPCODE_CMPA_L_IMM_MASK, AM_CPU_OPCODE_CMPA_L_IMM_MATCH, handle_cmpa_l_imm },
    { AM_CPU_OPCODE_BRA_MASK,           AM_CPU_OPCODE_BRA_MATCH,           handle_bra          },
    { AM_CPU_OPCODE_BHI_MASK,           AM_CPU_OPCODE_BHI_MATCH,           handle_bhi          },
    { AM_CPU_OPCODE_BLS_MASK,           AM_CPU_OPCODE_BLS_MATCH,           handle_bls          },
    { AM_CPU_OPCODE_BCC_MASK,           AM_CPU_OPCODE_BCC_MATCH,           handle_bcc          },
    { AM_CPU_OPCODE_BCS_MASK,           AM_CPU_OPCODE_BCS_MATCH,           handle_bcs          },
    { AM_CPU_OPCODE_BNE_MASK,           AM_CPU_OPCODE_BNE_MATCH,           handle_bne          },
    { AM_CPU_OPCODE_BEQ_MASK,           AM_CPU_OPCODE_BEQ_MATCH,           handle_beq          },
    { AM_CPU_OPCODE_BVC_MASK,           AM_CPU_OPCODE_BVC_MATCH,           handle_bvc          },
    { AM_CPU_OPCODE_BVS_MASK,           AM_CPU_OPCODE_BVS_MATCH,           handle_bvs          },
    { AM_CPU_OPCODE_BPL_MASK,           AM_CPU_OPCODE_BPL_MATCH,           handle_bpl          },
    { AM_CPU_OPCODE_BMI_MASK,           AM_CPU_OPCODE_BMI_MATCH,           handle_bmi          },
    { AM_CPU_OPCODE_BGE_MASK,           AM_CPU_OPCODE_BGE_MATCH,           handle_bge          },
    { AM_CPU_OPCODE_BLT_MASK,           AM_CPU_OPCODE_BLT_MATCH,           handle_blt          },
    { AM_CPU_OPCODE_BGT_MASK,           AM_CPU_OPCODE_BGT_MATCH,           handle_bgt          },
    { AM_CPU_OPCODE_BLE_MASK,           AM_CPU_OPCODE_BLE_MATCH,           handle_ble          },
    { AM_CPU_OPCODE_BSR_MASK,           AM_CPU_OPCODE_BSR_MATCH,           handle_bsr          },
    { AM_CPU_OPCODE_RTS_MASK,           AM_CPU_OPCODE_RTS_MATCH,           handle_rts          },
    { AM_CPU_OPCODE_ST_MASK,            AM_CPU_OPCODE_ST_MATCH,            handle_st           },
    { AM_CPU_OPCODE_SF_MASK,            AM_CPU_OPCODE_SF_MATCH,            handle_sf           },
    { AM_CPU_OPCODE_SHI_MASK,           AM_CPU_OPCODE_SHI_MATCH,           handle_shi          },
    { AM_CPU_OPCODE_SLS_MASK,           AM_CPU_OPCODE_SLS_MATCH,           handle_sls          },
    { AM_CPU_OPCODE_SCC_MASK,           AM_CPU_OPCODE_SCC_MATCH,           handle_scc          },
    { AM_CPU_OPCODE_SCS_MASK,           AM_CPU_OPCODE_SCS_MATCH,           handle_scs          },
    { AM_CPU_OPCODE_SNE_MASK,           AM_CPU_OPCODE_SNE_MATCH,           handle_sne          },
    { AM_CPU_OPCODE_SEQ_MASK,           AM_CPU_OPCODE_SEQ_MATCH,           handle_seq          },
    { AM_CPU_OPCODE_SVC_MASK,           AM_CPU_OPCODE_SVC_MATCH,           handle_svc          },
    { AM_CPU_OPCODE_SVS_MASK,           AM_CPU_OPCODE_SVS_MATCH,           handle_svs          },
    { AM_CPU_OPCODE_SPL_MASK,           AM_CPU_OPCODE_SPL_MATCH,           handle_spl          },
    { AM_CPU_OPCODE_SMI_MASK,           AM_CPU_OPCODE_SMI_MATCH,           handle_smi          },
    { AM_CPU_OPCODE_SGE_MASK,           AM_CPU_OPCODE_SGE_MATCH,           handle_sge          },
    { AM_CPU_OPCODE_SLT_MASK,           AM_CPU_OPCODE_SLT_MATCH,           handle_slt          },
    { AM_CPU_OPCODE_SGT_MASK,           AM_CPU_OPCODE_SGT_MATCH,           handle_sgt          },
    { AM_CPU_OPCODE_SLE_MASK,           AM_CPU_OPCODE_SLE_MATCH,           handle_sle          },
    { AM_CPU_OPCODE_DBT_MASK,           AM_CPU_OPCODE_DBT_MATCH,           handle_dbt          },
    { AM_CPU_OPCODE_DBRA_MASK,          AM_CPU_OPCODE_DBRA_MATCH,          handle_dbra         },
    { AM_CPU_OPCODE_DBHI_MASK,          AM_CPU_OPCODE_DBHI_MATCH,          handle_dbhi         },
    { AM_CPU_OPCODE_DBLS_MASK,          AM_CPU_OPCODE_DBLS_MATCH,          handle_dbls         },
    { AM_CPU_OPCODE_DBCC_MASK,          AM_CPU_OPCODE_DBCC_MATCH,          handle_dbcc         },
    { AM_CPU_OPCODE_DBCS_MASK,          AM_CPU_OPCODE_DBCS_MATCH,          handle_dbcs         },
    { AM_CPU_OPCODE_DBNE_MASK,          AM_CPU_OPCODE_DBNE_MATCH,          handle_dbne         },
    { AM_CPU_OPCODE_DBEQ_MASK,          AM_CPU_OPCODE_DBEQ_MATCH,          handle_dbeq         },
    { AM_CPU_OPCODE_DBVC_MASK,          AM_CPU_OPCODE_DBVC_MATCH,          handle_dbvc         },
    { AM_CPU_OPCODE_DBVS_MASK,          AM_CPU_OPCODE_DBVS_MATCH,          handle_dbvs         },
    { AM_CPU_OPCODE_DBPL_MASK,          AM_CPU_OPCODE_DBPL_MATCH,          handle_dbpl         },
    { AM_CPU_OPCODE_DBMI_MASK,          AM_CPU_OPCODE_DBMI_MATCH,          handle_dbmi         },
    { AM_CPU_OPCODE_DBGE_MASK,          AM_CPU_OPCODE_DBGE_MATCH,          handle_dbge         },
    { AM_CPU_OPCODE_DBLT_MASK,          AM_CPU_OPCODE_DBLT_MATCH,          handle_dblt         },
    { AM_CPU_OPCODE_DBGT_MASK,          AM_CPU_OPCODE_DBGT_MATCH,          handle_dbgt         },
    { AM_CPU_OPCODE_DBLE_MASK,          AM_CPU_OPCODE_DBLE_MATCH,          handle_dble         },
};

am_status_t am_cpu_execute_instruction(am_cpu_t *cpu, am_memory_t *memory)
{
    am_status_t status;
    uint16_t opcode;
    size_t i;

    if (cpu == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!cpu->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    status = am_memory_read16(memory, cpu->pc, &opcode);
    if (status != AM_OK) {
        return status; /* cpu untouched */
    }

    for (i = 0; i < sizeof(k_opcode_table) / sizeof(k_opcode_table[0]); i++) {
        if ((uint16_t)(opcode & k_opcode_table[i].mask) == k_opcode_table[i].match) {
            return k_opcode_table[i].handler(cpu, memory, opcode);
        }
    }

    return AM_ERROR_OPCODE_NOT_IMPLEMENTED; /* cpu untouched, pc not advanced */
}
